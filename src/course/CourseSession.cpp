/*!
    @file           CourseSession.cpp

    @brief          See CourseSession.h

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application (GPL v3 or later, see CourseSession.h).
*/

#include "CourseSession.h"

#include <QFileInfo>
#include <QStandardPaths>

#include "ExerciseMusic.h"

#include <algorithm>

namespace pbcourse {

bool CourseSession::open(const QString& curriculumPath, const QString& databasePath, QString* error)
{
    if (!m_curriculum.load(curriculumPath, error))
        return false;
    m_store.reset(new ProfileStore(databasePath));
    if (!m_store->open(error)) {
        m_store.reset();
        return false;
    }
    QList<Profile> profiles = m_store->profiles();
    if (profiles.isEmpty()) {
        m_store->createProfile(QStringLiteral("Student"), QStringLiteral("volwassene"));
        profiles = m_store->profiles();
    }
    m_profile = profiles.first().id;
    return true;
}

bool CourseSession::levelDone(const QString& levelId) const
{
    const Level* lv = m_curriculum.level(levelId);
    if (!lv || !m_store)
        return false;
    if (lv->phase == 0)  // preparation levels have one sublevel
        return m_store->sublevelProgress(m_profile, levelId, QStringLiteral("A")).stars >= 1;
    return m_store->levelComplete(m_profile, levelId);
}

bool CourseSession::isGating(const Exercise& e) const
{
    const QList<Exercise> list = m_curriculum.exercisesFor(e.level, e.track, e.sublevel);
    return !list.isEmpty() && list.last().id == e.id;
}

const Exercise* CourseSession::firstOf(const QString& levelId, Track track) const
{
    for (const Exercise& e : m_curriculum.exercises())
        if (e.level == levelId && e.track == track)
            return &e;
    // phase 0 has a fast track only
    if (track == Track::Supported)
        return firstOf(levelId, Track::Fast);
    return nullptr;
}

const Exercise* CourseSession::following(const Exercise& e, Track track) const
{
    const QList<Exercise>& all = m_curriculum.exercises();
    const bool trackExists = !m_curriculum.exercisesFor(e.level, track).isEmpty();
    const Track want = trackExists ? track : Track::Fast;
    if (want != e.track) {
        // the route switched track: continue at the start of the same sublevel on the other track
        const QList<Exercise> sub = m_curriculum.exercisesFor(e.level, want, e.sublevel);
        for (const Exercise& x : all)
            if (!sub.isEmpty() && x.id == sub.first().id)
                return &x;
    }
    bool seen = false;
    for (const Exercise& x : all) {
        if (seen && x.level == e.level && x.track == want)
            return &x;
        if (x.id == e.id)
            seen = true;
    }
    // end of the level: first exercise of the next level
    const Level* next = m_curriculum.nextLevel(e.level);
    return next ? firstOf(next->id, track) : nullptr;
}

QString CourseSession::musicPath(const Exercise& e, MusicProblem* problem, bool allowUnchecked) const
{
    Q_UNUSED(allowUnchecked);
    MusicProblem dummy;
    MusicProblem& prob = problem ? *problem : dummy;
    prob = MusicProblem::None;
    const Level* lv = m_curriculum.level(e.level);
    if (!lv) {
        prob = MusicProblem::NoMusic;
        return QString();
    }
    // 1. a song with a file (only songs whose rights status is "vrij" are shipped)
    if (!e.songId.isEmpty()) {
        const Song* song = m_curriculum.song(e.songId);
        const SongVersion* v = m_curriculum.versionFor(e.songId, lv->hand, lv->number());
        if (song && v && song->ships) {
            const QString path = m_curriculum.absolutePath(v->midi);
            if (QFileInfo::exists(path))
                return path;
        }
    }
    // 2. every other exercise (and songs that are not shipped, or have no file yet) gets music made from the
    //    notes of the level, so that no exercise is ever without music
    const double bpm = e.tempo > 0 ? e.tempo : (e.track == Track::Supported ? lv->startTempoSupported : lv->startTempo);
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/generated");
    const QString path = writeExerciseMusic(m_curriculum, e, bpm, folder);
    if (path.isEmpty())
        prob = MusicProblem::NoMusic;
    return path;
}

namespace {
const Exercise* findExercise(const Curriculum& c, const QString& id)
{
    for (const Exercise& e : c.exercises())
        if (e.id == id)
            return &e;
    return nullptr;
}

// A short warm-up for one level: a reading exercise, a song and the repetition mix (2 to 3 minutes).
QStringList warmupSet(const Curriculum& c, const QString& levelId, bool levelTest)
{
    QStringList ids;
    const QList<Exercise> list = c.exercisesFor(levelId, Track::Fast);
    if (levelTest) {
        for (const Exercise& e : list)
            if (e.type == QLatin1String("K"))
                ids << e.id;
        return ids;
    }
    QString reading, song, mix;
    for (const Exercise& e : list) {
        if (reading.isEmpty() && e.type == QLatin1String("F") && e.sublevel == QLatin1String("C"))
            reading = e.id;
        if (song.isEmpty() && e.type == QLatin1String("I") && !e.songId.isEmpty())
            song = e.id;
        if (mix.isEmpty() && e.type == QLatin1String("J"))
            mix = e.id;
    }
    for (const QString& id : {reading, song, mix})
        if (!id.isEmpty())
            ids << id;
    return ids;
}
} // namespace

bool CourseSession::prepareWarmup(const QDateTime& now)
{
    m_warmupActive = false;
    m_warmupQueue.clear();
    m_warmupScores.clear();
    if (!m_store)
        return false;
    const ResumePoint rp = m_store->resume(m_profile);
    if (!rp.valid() || !rp.lastSession.isValid())
        return false;  // first start of this profile: no warm-up
    if (!needsWarmup(rp.lastSession.secsTo(now), false))
        return false;
    const int daysAway = static_cast<int>(rp.lastSession.daysTo(now));
    // the levels before the current one that are real levels (not the preparation phase)
    QStringList previous;
    const Level* cur = m_curriculum.level(rp.level);
    const Level* p = cur ? m_curriculum.previousLevel(cur->id) : nullptr;
    const int count = (daysAway > 7) ? 2 : 1;
    while (p && previous.size() < count && p->phase >= 1) {
        previous << p->id;
        p = m_curriculum.previousLevel(p->id);
    }
    if (previous.isEmpty())
        return false;
    const bool levelTest = daysAway > 30;
    for (const QString& id : previous)
        m_warmupQueue << warmupSet(m_curriculum, id, levelTest);
    if (m_warmupQueue.isEmpty())
        return false;
    m_warmupLevels = previous;
    m_warmupResumeLevel = rp.level;
    m_warmupActive = true;
    return true;
}

const Exercise* CourseSession::warmupNext() const
{
    if (!m_warmupActive || m_warmupQueue.isEmpty())
        return nullptr;
    return findExercise(m_curriculum, m_warmupQueue.first());
}

void CourseSession::skipWarmup()
{
    m_warmupActive = false;
    m_warmupQueue.clear();
    m_warmupScores.clear();
}

void CourseSession::begin(const Exercise& e, int tempo)
{
    m_current = e;
    m_tempo = tempo > 0 ? tempo : (e.tempo > 0 ? e.tempo : 60);
    m_active = true;
    if (m_store && !m_warmupActive) {  // a warm-up never moves the resume point
        ResumePoint rp;
        rp.level = e.level;
        rp.sublevel = e.sublevel;
        rp.track = e.track;
        rp.exercise = e.id;
        rp.lastSession = QDateTime::currentDateTimeUtc();
        m_store->saveResume(m_profile, rp);
    }
}

const Exercise* CourseSession::resumeExercise() const
{
    if (!m_store)
        return nullptr;
    const ResumePoint rp = m_store->resume(m_profile);
    if (rp.valid())
        for (const Exercise& e : m_curriculum.exercises())
            if (e.id == rp.exercise)
                return &e;
    // first level that is not done yet, on the fast track
    for (const Level& l : m_curriculum.levels())
        if (!levelDone(l.id))
            return firstOf(l.id, Track::Fast);
    return nullptr;
}

Outcome CourseSession::finish(double scorePercent)
{
    Outcome out;
    out.score = scorePercent;
    out.stars = stars(scorePercent);
    out.passed = passed(scorePercent);
    out.track = m_current.track;
    if (!m_active || !m_store)
        return out;
    m_active = false;

    if (m_warmupActive) {
        // The warm-up gives no stars and no progress, but it is recorded (item statistics, daily goal).
        m_store->recordAttempt(m_profile, m_current.id, m_tempo, scorePercent, out.stars);
        out.warmup = true;
        m_warmupScores.append(scorePercent);
        if (!m_warmupQueue.isEmpty() && m_warmupQueue.first() == m_current.id)
            m_warmupQueue.removeFirst();
        if (!m_warmupQueue.isEmpty()) {
            out.nextExerciseId = m_warmupQueue.first();
            return out;
        }
        double sum = 0;
        for (double v : m_warmupScores)
            sum += v;
        out.warmupDone = true;
        out.warmupScore = m_warmupScores.isEmpty() ? 100 : sum / m_warmupScores.size();
        out.warmupResult = warmupDecision(out.warmupScore);
        m_warmupActive = false;
        ++m_warmupRound;
        // what comes next: continue, a short remedy, or the previous level again (at most two rounds)
        const bool again = out.warmupResult == WarmupResult::RepeatPreviousLevel && m_warmupRound < maxWarmupRounds();
        QString next;
        if (again && !m_warmupLevels.isEmpty()) {
            const Exercise* first = firstOf(m_warmupLevels.first(), Track::Fast);
            if (first)
                next = first->id;
        } else if (out.warmupResult == WarmupResult::ShortRemedy && !m_warmupLevels.isEmpty()) {
            for (const Exercise& e : m_curriculum.exercisesFor(m_warmupLevels.first(), Track::Fast))
                if (e.type == QLatin1String("J")) {
                    next = e.id;
                    break;
                }
        }
        if (next.isEmpty()) {
            const Exercise* resume = resumeExercise();
            if (resume)
                next = resume->id;
        }
        out.nextExerciseId = next;
        out.repeat = false;
        m_warmupScores.clear();
        return out;
    }

    const Exercise ex = m_current;
    const QString k = key(ex);
    m_store->recordAttempt(m_profile, ex.id, m_tempo, scorePercent, out.stars);
    QList<double>& history = m_history[k];
    history.append(scorePercent);

    SublevelProgress prog = m_store->sublevelProgress(m_profile, ex.level, ex.sublevel);
    if (prog.attempts == 0) {
        prog.track = ex.track;
        prog.helpLevel = ex.helpLevel;
    }
    prog.attempts += 1;
    prog.lastScore = scorePercent;
    const std::vector<double> scores(history.begin(), history.end());
    prog.helpLevel = nextHelpLevel(prog.helpLevel, scores);
    out.helpLevel = prog.helpLevel;
    out.nextTempo = nextTempo(m_tempo, scores);

    out.gating = isGating(ex);
    if (out.gating) {
        if (out.passed) {
            if (prog.stars == 0)
                out.sublevelStarEarned = true;
            prog.stars = std::max(prog.stars, std::max(1, out.stars));
            m_failedGating[k] = 0;
        } else {
            m_failedGating[k] += 1;
            out.offerSkipSublevel = offerSkipSublevel(m_failedGating[k]);
        }
    }

    // Track switching: the rules decide, the student can always choose (see GuiCourseDialog).
    SublevelState st;
    st.track = prog.track;
    st.scores = scores;
    st.attempts = prog.attempts;
    if (out.gating && ex.sublevel == QLatin1String("C")) {
        st.hasLevelTest = true;
        st.levelTestScore = scorePercent;
    }
    st.goodLevelsInSupported = m_goodLevelsSupported.value(ex.level, 0);
    const std::pair<Track, SwitchReason> sw = switchTrack(st);
    out.switchReason = sw.second;
    if (sw.first != prog.track) {
        prog.track = sw.first;
        out.trackChanged = true;
    }
    out.track = prog.track;
    if (out.gating && ex.sublevel == QLatin1String("C") && out.passed && ex.track == Track::Supported)
        m_goodLevelsSupported[ex.level] = m_goodLevelsSupported.value(ex.level, 0) + 1;

    m_store->saveSublevelProgress(m_profile, prog);
    out.levelComplete = levelDone(ex.level);

    // What comes next: never stuck. Below 60 repeat the same exercise (slower), a gating exercise that
    // is not passed is repeated too; otherwise move on.
    if (scorePercent < 60 || (out.gating && !out.passed)) {
        out.repeat = true;
        out.nextExerciseId = ex.id;
    } else {
        const Exercise* next = following(ex, out.track);
        if (next)
            out.nextExerciseId = next->id;
    }
    ResumePoint rp;
    rp.level = ex.level;
    rp.sublevel = ex.sublevel;
    rp.track = out.track;
    rp.exercise = out.nextExerciseId.isEmpty() ? ex.id : out.nextExerciseId;
    rp.lastSession = QDateTime::currentDateTimeUtc();
    m_store->saveResume(m_profile, rp);
    return out;
}

} // namespace pbcourse
