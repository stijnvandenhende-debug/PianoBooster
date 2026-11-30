/*!
    @file           ExerciseMusic.cpp

    @brief          See ExerciseMusic.h

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application (GPL v3 or later, see ExerciseMusic.h).
*/

#include "ExerciseMusic.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <algorithm>
#include <random>

namespace pbcourse {

namespace {

typedef QList<SimplifiedNote> Line;

// A small deterministic random generator (the same exercise gives the same music on every computer).
struct Rng
{
    explicit Rng(const QString& seed)
    {
        const QByteArray h = QCryptographicHash::hash(seed.toUtf8(), QCryptographicHash::Sha1);
        quint32 s = 0;
        for (int i = 0; i < 4; ++i) s = (s << 8) | quint8(h[i]);
        engine.seed(s);
    }
    int below(int n) { return n <= 1 ? 0 : int(engine() % quint32(n)); }
    std::mt19937 engine;
};

void put(Line* line, double* t, int pitch, double length)
{
    SimplifiedNote n;
    n.start = *t;
    n.length = length;
    n.pitch = pitch;
    line->append(n);
    *t += length;
}

void rest(double* t, double length) { *t += length; }

const QList<QList<double>>& barPatterns(bool eighths)
{
    static const QList<QList<double>> basic = {{1, 1, 2}, {2, 1, 1}, {4}, {1, 1, 1, 1}, {2, 2}};
    static const QList<QList<double>> more = {{1, 1, 2}, {2, 1, 1}, {4}, {1, 1, 1, 1}, {2, 2}, {0.5, 0.5, 1, 2}, {1, 0.5, 0.5, 2}};
    return eighths ? more : basic;
}

int indexOf(const QList<int>& notes, int pitch)
{
    const int i = notes.indexOf(pitch);
    return i < 0 ? 0 : i;
}

// A short melody from the known notes: only steps of `maxStep` positions, starts and ends on the first note.
Line reading(const QList<int>& notes, int bars, Rng& rng, int maxStep, bool eighths, int mustContain = -1, int minTimes = 0)
{
    Line out;
    double t = 0;
    QList<double> durations;
    int last = -1;
    for (int b = 0; b < bars; ++b) {
        int pick;
        do {
            pick = rng.below(barPatterns(eighths).size());
        } while (pick == last && barPatterns(eighths).size() > 1);
        last = pick;
        durations += barPatterns(eighths)[pick];
    }
    const int count = durations.size();
    QList<int> seq;
    for (int attempt = 0; attempt < 60; ++attempt) {
        seq.clear();
        int idx = 0;
        seq.append(notes[0]);
        for (int i = 1; i < count - 1; ++i) {
            const int lo = std::max(0, idx - maxStep), hi = std::min(int(notes.size()) - 1, idx + maxStep);
            idx = lo + rng.below(hi - lo + 1);
            seq.append(notes[idx]);
        }
        if (count > 1)
            seq.append(notes[0]);   // end on the first note: the melody feels finished
        if (mustContain >= 0 && int(std::count(seq.begin(), seq.end(), mustContain)) < minTimes) {
            // put the weak note in a few places (it stays within the allowed steps of its neighbours)
            for (int tries = 0; tries < 30 && int(std::count(seq.begin(), seq.end(), mustContain)) < minTimes; ++tries) {
                const int pos = 1 + rng.below(std::max(1, count - 2));
                if (pos >= count - 1) continue;
                const int a = indexOf(notes, seq[pos - 1]), c = indexOf(notes, seq[pos + 1]), m = indexOf(notes, mustContain);
                if (std::abs(a - m) <= maxStep && std::abs(c - m) <= maxStep)
                    seq[pos] = mustContain;
            }
        }
        break;
    }
    for (int i = 0; i < count; ++i)
        put(&out, &t, seq[i], durations[i]);
    return out;
}

Line bassLine(const QList<int>& leftNotes, double bars)
{
    Line out;
    if (leftNotes.isEmpty())
        return out;
    double t = 0;
    for (int b = 0; b < int(bars); ++b)
        put(&out, &t, leftNotes[(b % 2 == 1 && leftNotes.size() > 4) ? 4 : 0], 4);
    return out;
}

QList<int> sortedSet(const QSet<int>& s)
{
    QList<int> out = s.values();
    std::sort(out.begin(), out.end());
    return out;
}

// Phase 0: the preparation levels 0.1 to 0.8 (no notes to read; keys, black key groups, middle C, rhythm)
Line preparation(const QString& id)
{
    Line out;
    double t = 0;
    if (id == QLatin1String("0.4")) {
        for (int round = 0; round < 2; ++round) {
            for (int p : {61, 63}) put(&out, &t, p, 1);
            rest(&t, 2);
            for (int p : {66, 68, 70}) put(&out, &t, p, 1);
            rest(&t, 1);
        }
    } else if (id == QLatin1String("0.5")) {
        for (int p : {36, 48, 60, 72, 84}) { put(&out, &t, p, 2); rest(&t, 2); }
    } else if (id == QLatin1String("0.6")) {
        for (int round = 0; round < 2; ++round) for (int p : {60, 62, 64}) put(&out, &t, p, 1);
    } else if (id == QLatin1String("0.7")) {
        for (int p : {60, 67, 60, 53, 60, 64}) put(&out, &t, p, 1);
    } else if (id == QLatin1String("0.8")) {
        for (int i = 0; i < 4; ++i) put(&out, &t, 60, 1);
        for (int i = 0; i < 2; ++i) put(&out, &t, 60, 2);
        put(&out, &t, 60, 4);
    } else {   // 0.1 to 0.3: posture, hand shape, finger numbers: a calm middle C to count with
        for (int i = 0; i < 8; ++i) put(&out, &t, 60, 1);
    }
    return out;
}

// In the first levels the hand lies in the five-finger position: the finger follows from the place of the note
// among the known notes (C=1 D=2 E=3 F=4 G=5, A with the stretched little finger; mirrored for the left hand).
void positionFingers(Line* line, const QList<int>& known, bool rightHand)
{
    for (SimplifiedNote& n : *line) {
        const int idx = known.indexOf(n.pitch);
        if (idx < 0)
            continue;
        n.finger = rightHand ? std::min(5, idx + 1) : std::max(1, 5 - idx);
    }
}

} // namespace

SimplifyResult buildExerciseMusic(const Curriculum& c, const Exercise& e, double bpm)
{
    SimplifyResult r;
    const Level* lv = c.level(e.level);
    if (!lv) {
        r.error = QStringLiteral("Unknown level");
        return r;
    }
    r.bpm = bpm > 0 ? bpm : lv->startTempo;
    r.beatsPerBar = 4;
    r.beatUnit = 4;
    Rng rng(e.id);

    if (lv->phase == 0) {
        r.right = preparation(lv->id);
        assignFingering(&r.right, true);
        r.ok = !r.right.isEmpty();
        return r;
    }

    // the notes the student knows at this level, for the hand(s) of the level
    const LevelProfile profile = LevelProfile::forLevel(c, lv->id);
    QList<int> right = sortedSet(profile.knownRight), left = sortedSet(profile.knownLeft);
    bool useRight = lv->hand != QLatin1String("LH"), useLeft = lv->hand != QLatin1String("RH");
    if (right.isEmpty()) right = {60, 62, 64, 65, 67};
    if (left.isEmpty()) left = {48, 50, 52, 53, 55};
    if (lv->hand == QLatin1String("LH")) {
        useRight = false;
        useLeft = true;
    }
    // chromatic and advanced levels: a plain five-finger C position is always safe for reading and echo material
    const bool chromatic = profile.chromatic;
    QList<int> main = (useRight ? right : left);
    if (chromatic && main.size() > 12) {
        QList<int> reduced;
        for (int p : main) if (p % 12 == 0 || p % 12 == 2 || p % 12 == 4 || p % 12 == 5 || p % 12 == 7 || p % 12 == 9) reduced << p;
        main = reduced;
    }
    // the five notes around the new note keep every exercise small and playable for a beginner
    int newNote = main.last();
    for (int n : lv->newNotes)
        if (main.contains(n)) newNote = n;
    if (main.size() > 8 && lv->phase >= 3) {
        const int i = indexOf(main, newNote);
        main = main.mid(std::max(0, i - 4), 8);
    }
    const bool eighths = lv->number() >= 6;

    Line melody;
    double t = 0;
    const QString type = e.type;
    const int ni = indexOf(main, newNote);

    if (type == QLatin1String("A")) {                       // introduction: the new note, again and again
        for (int i = 0; i < 12; ++i) put(&melody, &t, newNote, 1);
    } else if (type == QLatin1String("B")) {                // seeing and naming: a few notes to find
        for (int i = 0; i < 8; ++i) put(&melody, &t, i % 3 == 0 ? newNote : main[rng.below(main.size())], 1);
    } else if (type == QLatin1String("C")) {                // single note in different rhythms
        for (int i = 0; i < 4; ++i) put(&melody, &t, newNote, 1);
        for (int i = 0; i < 2; ++i) put(&melody, &t, newNote, 2);
        put(&melody, &t, newNote, 4);
        put(&melody, &t, newNote, 1); put(&melody, &t, newNote, 1); put(&melody, &t, newNote, 2);
    } else if (type == QLatin1String("D")) {                // neighbours: the new note with the note next to it
        const int below = ni > 0 ? main[ni - 1] : (main.size() > 1 ? main[1] : newNote);
        const int above = ni + 1 < main.size() ? main[ni + 1] : below;
        for (int i = 0; i < 4; ++i) { put(&melody, &t, newNote, 1); put(&melody, &t, below, 1); }
        for (int i = 0; i < 4; ++i) { put(&melody, &t, newNote, 1); put(&melody, &t, above, 1); }
    } else if (type == QLatin1String("E")) {                // jumps of two or more steps
        int idx = 0;
        put(&melody, &t, main[0], 1);
        for (int i = 1; i < 16; ++i) {
            int next;
            int guard = 0;
            do {
                next = rng.below(main.size());
            } while (main.size() > 3 && std::abs(next - idx) < 2 && ++guard < 40);
            idx = next;
            put(&melody, &t, main[idx], 1);
        }
    } else if (type == QLatin1String("G")) {                // rhythm: one note, new patterns
        const QList<QList<double>>& pats = barPatterns(eighths);
        for (int b = 0; b < 4; ++b)
            for (double d : pats[(b * 2 + rng.below(2)) % pats.size()]) put(&melody, &t, newNote, d);
    } else if (type == QLatin1String("H")) {                // echo: the program plays, the student answers in the rest
        for (int len : e.name.contains(QLatin1String("3")) ? QList<int>{3, 3, 3, 3} : QList<int>{2, 2, 3, 3}) {
            double bar = t;
            int idx = rng.below(main.size());
            for (int i = 0; i < len; ++i) {
                put(&melody, &t, main[idx], 1);
                idx = std::max(0, std::min(int(main.size()) - 1, idx + rng.below(3) - 1));
            }
            rest(&t, 4 - len);   // the rest of the bar
            rest(&t, 4);         // an empty bar: the student plays it back
            Q_UNUSED(bar);
        }
    } else if (type == QLatin1String("J")) {                // repetition mix: the weakest note, often
        melody = reading(main, 4, rng, 2, eighths, newNote, 3);
    } else if (type == QLatin1String("K")) {                // level test: three melodies the student has not seen
        double offset = 0;
        for (int m = 0; m < 3; ++m) {
            Line part = reading(main, 4, rng, 2, eighths);
            for (SimplifiedNote& n : part) { n.start += offset; melody.append(n); }
            offset += 16;
        }
    } else {                                                // F (reading), I and L (songs without a file), the rest
        melody = reading(main, type == QLatin1String("F") ? 4 : 8, rng, 2, eighths);
    }

    double total = 0;
    for (const SimplifiedNote& n : melody) total = std::max(total, n.start + n.length);
    if (useRight && !useLeft) {
        r.right = melody;
    } else if (!useRight && useLeft) {
        r.left = melody;
    } else {                                                // both hands: melody right, a simple bass left
        r.right = melody;
        r.left = bassLine(left, std::ceil(total / 4.0));
    }
    assignFingering(&r.right, true);
    assignFingering(&r.left, false);
    if (lv->phase == 1 && useRight)
        positionFingers(&r.right, right, true);                // levels 1-6: C position, right hand
    if (lv->hand == QLatin1String("LH") && lv->number() <= 22)
        positionFingers(&r.left, left, false);                 // levels 17-22: C position, left hand
    r.ok = !r.right.isEmpty() || !r.left.isEmpty();
    r.report.resultNotes = r.right.size() + r.left.size();
    return r;
}

QString writeExerciseMusic(const Curriculum& c, const Exercise& e, double bpm, const QString& folder)
{
    QDir().mkpath(folder);
    const QString safe = QString(e.id).replace(QLatin1Char('.'), QLatin1Char('_'));
    const QString base = folder + QLatin1Char('/') + safe + QStringLiteral("-") + QString::number(int(bpm));
    const QString midiPath = base + QStringLiteral(".mid");
    if (QFile::exists(midiPath) && QFile::exists(base + QStringLiteral(".json")))
        return midiPath;
    const SimplifyResult r = buildExerciseMusic(c, e, bpm);
    if (!r.ok)
        return QString();
    QSaveFile mid(midiPath), ann(base + QStringLiteral(".json"));
    if (!mid.open(QIODevice::WriteOnly) || !ann.open(QIODevice::WriteOnly))
        return QString();
    mid.write(r.toMidi());
    ann.write(r.toAnnotationJson(e.name));
    if (!mid.commit() || !ann.commit())
        return QString();
    return midiPath;
}

} // namespace pbcourse
