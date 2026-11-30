/*!
    @file           CourseSession.h

    @brief          Runs the learning route: which exercise is active, what happens when it ends
                    (score, stars, help level, track switching, next exercise, resume point).

    No GUI and no MIDI here: the main window passes the score at the end of an exercise. The rules
    come from CourseRules (the same as tools/pbtool/pbtool/rules.py); progress is stored in the
    ProfileStore. See docs/leerschema.md, chapters "Evaluatie" and "Sublevels en ondersteund spoor".

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application

    PianoBooster is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    PianoBooster is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with PianoBooster.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef COURSESESSION_H
#define COURSESESSION_H

#include <QHash>
#include <QList>
#include <QString>
#include <memory>

#include "Curriculum.h"
#include "ProfileStore.h"

namespace pbcourse {

/// What the student sees after an exercise. Texts are chosen by the GUI from these facts.
struct Outcome
{
    double score = 0;
    int stars = 0;                 ///< 0..3 for this exercise
    bool passed = false;           ///< 80 percent or more
    bool gating = false;           ///< last exercise of the sublevel (mini-quiz / level test)
    bool sublevelStarEarned = false;
    bool levelComplete = false;
    bool trackChanged = false;
    SwitchReason switchReason = SwitchReason::None;
    bool offerSkipSublevel = false;  ///< five failed attempts: offer to skip and come back later
    int helpLevel = 2;
    int nextTempo = 0;             ///< suggested tempo for the next attempt (0 = unchanged)
    bool warmup = false;           ///< this was a warm-up exercise (no stars, no progress)
    bool warmupDone = false;       ///< the last warm-up exercise: warmupResult is valid
    WarmupResult warmupResult = WarmupResult::Continue;
    double warmupScore = 0;        ///< average of the warm-up
    QString nextExerciseId;        ///< empty at the end of the route
    bool repeat = false;           ///< the next exercise is the same one again
    Track track = Track::Fast;
};

class CourseSession
{
public:
    /// Open the curriculum and the profile database. A profile is created on first use.
    bool open(const QString& curriculumPath, const QString& databasePath, QString* error = nullptr);
    bool isOpen() const { return m_store && m_curriculum.isLoaded(); }

    Curriculum& curriculum() { return m_curriculum; }
    const Curriculum& curriculum() const { return m_curriculum; }
    ProfileStore& store() { return *m_store; }

    void setProfile(int profileId) { m_profile = profileId; }
    int profile() const { return m_profile; }

    /// A level is done when all its sublevels have a star (phase 0 has only sublevel A).
    bool levelDone(const QString& levelId) const;

    /// Start an exercise (also saves the resume point). `tempo` is the tempo it is played at.
    void begin(const Exercise& e, int tempo = 0);
    bool active() const { return m_active; }
    const Exercise& current() const { return m_current; }
    /// The exercise to continue with for this profile ("Speel verder").
    const Exercise* resumeExercise() const;

    /// Record the end of the active exercise. `scorePercent` is 0..100. Returns what happens next.
    Outcome finish(double scorePercent);
    void cancel() { m_active = false; }

    /// The exercise after `e` on `track` (next sublevel or level at the end); nullptr at the end of the route.
    const Exercise* following(const Exercise& e, Track track) const;
    enum class MusicProblem { None, NoMusic, NotAvailable };
    /// Path of the MIDI file to play for an exercise. Only songs whose rights status is "vrij" are
    /// available, unless `allowUnchecked` (developers: environment variable PB_COURSE_DEV).
    QString musicPath(const Exercise& e, MusicProblem* problem, bool allowUnchecked = false) const;
    /// Warm-up with the previous level at the start of a session (docs/leerschema.md, "Starten met het
    /// vorige level"). Returns true if a warm-up was prepared; then play warmupNext() until it is empty.
    /// Not on the first start, only after a pause of more than an hour; the student may skip it.
    bool prepareWarmup(const QDateTime& now);
    bool warmupActive() const { return m_warmupActive; }
    const Exercise* warmupNext() const;     ///< the exercise to play now (nullptr when the warm-up is over)
    void skipWarmup();
    int warmupRounds() const { return m_warmupRound; }
    /// First exercise of a level on a track.
    const Exercise* firstOf(const QString& levelId, Track track) const;

private:
    bool isGating(const Exercise& e) const;
    static QString key(const Exercise& e) { return e.level + QLatin1Char('/') + e.sublevel; }

    Curriculum m_curriculum;
    std::unique_ptr<ProfileStore> m_store;
    int m_profile = 0;
    bool m_active = false;
    Exercise m_current;
    int m_tempo = 0;
    // warm-up state
    bool m_warmupActive = false;
    int m_warmupRound = 0;
    QStringList m_warmupQueue;
    QList<double> m_warmupScores;
    QStringList m_warmupLevels;
    QString m_warmupResumeLevel;
    QHash<QString, QList<double>> m_history;   ///< recent exercise scores per level/sublevel
    QHash<QString, int> m_failedGating;
    QHash<QString, int> m_goodLevelsSupported;
};

} // namespace pbcourse

#endif // COURSESESSION_H
