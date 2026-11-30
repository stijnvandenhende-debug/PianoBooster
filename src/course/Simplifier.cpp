/*!
    @file           Simplifier.cpp

    @brief          See Simplifier.h

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application (GPL v3 or later, see Simplifier.h).
*/

#include "Simplifier.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>

namespace pbcourse {

namespace {

const char* const kNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
bool isBlack(int pitch)
{
    const int pc = pitch % 12;
    return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
}

struct Params
{
    double grid;
    QList<double> durations;
    int chordRight;
    int chordLeft;
    bool leftOnePerBar;
    bool keepUnknown;
};

Params paramsFor(Difficulty d)
{
    switch (d) {
    case Difficulty::Basic: return {1.0, {1, 2, 4}, 1, 1, true, false};
    case Difficulty::Easy: return {0.5, {0.5, 1, 2, 3, 4}, 1, 1, false, false};
    case Difficulty::Medium: return {0.5, {0.5, 1, 1.5, 2, 3, 4}, 2, 2, false, false};
    case Difficulty::NearOriginal: break;
    }
    return {0.25, {0.25, 0.5, 0.75, 1, 1.5, 2, 3, 4, 6, 8}, 4, 3, false, true};
}

double snapDuration(double length, const QList<double>& allowed)
{
    double best = allowed.first();
    double bestDist = std::fabs(length - best);
    for (double a : allowed) {
        const double dist = std::fabs(length - a);
        if (dist < bestDist - 1e-9) {
            best = a;
            bestDist = dist;
        }
    }
    return best;
}

qint64 cell(double start) { return std::llround(start * 1000.0); }

} // namespace

// ------------------------------------------------------------------ profile

LevelProfile LevelProfile::forLevel(const Curriculum& c, const QString& levelId)
{
    LevelProfile p;
    int number = 0;
    for (const Level& lv : c.levels()) {
        for (int pitch : lv.newNotes) {
            if (lv.hand == QLatin1String("RH"))
                p.knownRight.insert(pitch);
            else if (lv.hand == QLatin1String("LH"))
                p.knownLeft.insert(pitch);
        }
        number = lv.number();
        if (lv.id == levelId)
            break;
    }
    p.bothHands = number >= 25;
    p.chromatic = number >= 41;
    p.maxJump = number < 10 ? 7 : (number < 25 ? 12 : 19);
    if (!p.knownRight.isEmpty()) {
        p.rightLow = *std::min_element(p.knownRight.begin(), p.knownRight.end());
        p.rightHigh = *std::max_element(p.knownRight.begin(), p.knownRight.end());
    }
    if (!p.knownLeft.isEmpty()) {
        p.leftLow = *std::min_element(p.knownLeft.begin(), p.knownLeft.end());
        p.leftHigh = *std::max_element(p.knownLeft.begin(), p.knownLeft.end());
    }
    if (p.chromatic) {
        p.rightLow = 55;
        p.rightHigh = 84;
        p.leftLow = 36;
        p.leftHigh = 67;
    }
    return p;
}

LevelProfile LevelProfile::whiteKeys(int low, int high, bool leftHand)
{
    LevelProfile p;
    for (int pitch = low; pitch <= high; ++pitch)
        if (!isBlack(pitch))
            (leftHand ? p.knownLeft : p.knownRight).insert(pitch);
    if (leftHand) {
        p.leftLow = low;
        p.leftHigh = high;
    } else {
        p.rightLow = low;
        p.rightHigh = high;
    }
    return p;
}

// ------------------------------------------------------------------ report

QString ChangeReport::summary() const
{
    QStringList parts;
    if (transposed != 0)
        parts << QStringLiteral("moved %1 semitones %2").arg(std::abs(transposed)).arg(transposed > 0 ? "up" : "down");
    if (notesMoved)
        parts << QStringLiteral("%1 notes moved").arg(notesMoved);
    if (chordsReduced)
        parts << QStringLiteral("%1 chords made simpler").arg(chordsReduced);
    if (rhythmChanged)
        parts << QStringLiteral("%1 notes with a simpler rhythm").arg(rhythmChanged);
    if (jumpsFixed)
        parts << QStringLiteral("%1 big jumps reduced").arg(jumpsFixed);
    if (notesDropped)
        parts << QStringLiteral("%1 notes left out").arg(notesDropped);
    if (challengeNotes)
        parts << QStringLiteral("%1 new notes as a challenge").arg(challengeNotes);
    return parts.isEmpty() ? QStringLiteral("no changes") : parts.join(QStringLiteral(", "));
}

// ------------------------------------------------------------------ hands

void splitHands(const MidiSong& song, int splitPoint, QList<SimplifiedNote>* right, QList<SimplifiedNote>* left)
{
    right->clear();
    left->clear();
    QMap<int, QList<const MidiNote*>> byTrack;
    for (const MidiNote& n : song.notes)
        if (n.channel != 9)   // channel 10 is percussion
            byTrack[n.track].append(&n);
    QList<int> usable;
    for (auto it = byTrack.begin(); it != byTrack.end(); ++it)
        if (it.value().size() >= 8)
            usable << it.key();
    auto add = [&](const MidiNote* n, bool toRight) {
        SimplifiedNote s;
        s.start = song.startQuarters(*n);
        s.length = song.lengthQuarters(*n);
        s.pitch = n->pitch;
        (toRight ? right : left)->append(s);
    };
    if (usable.size() >= 2) {
        // two or more tracks: the track with the highest average pitch is the right hand, the lowest the left hand;
        // other tracks join the nearest one
        auto mean = [&](int t) {
            double sum = 0;
            for (const MidiNote* n : byTrack[t]) sum += n->pitch;
            return sum / byTrack[t].size();
        };
        std::sort(usable.begin(), usable.end(), [&](int a, int b) { return mean(a) > mean(b); });
        const double rm = mean(usable.first()), lm = mean(usable.last());
        for (auto it = byTrack.begin(); it != byTrack.end(); ++it) {
            const double m = mean(it.key());
            const bool toRight = std::fabs(m - rm) <= std::fabs(m - lm);
            for (const MidiNote* n : it.value())
                add(n, toRight);
        }
    } else {
        for (auto it = byTrack.begin(); it != byTrack.end(); ++it)
            for (const MidiNote* n : it.value())
                add(n, n->pitch >= splitPoint);
    }
    auto order = [](const SimplifiedNote& a, const SimplifiedNote& b) {
        return a.start != b.start ? a.start < b.start : a.pitch < b.pitch;
    };
    std::sort(right->begin(), right->end(), order);
    std::sort(left->begin(), left->end(), order);
}

// ------------------------------------------------------------------ fingering

namespace {

double fingerCost(int pa, int pb, int fa, int fb, bool rightHand)
{
    double d = pb - pa;
    if (!rightHand)
        d = -d;   // the left hand mirrors the right hand
    double cost = 0;
    if (isBlack(pb) && fb == 1) cost += 1.5;
    if (isBlack(pb) && fb == 5) cost += 1.0;
    if (pa == pb)
        return cost + (fa == fb ? 0.0 : 1.0);
    if (std::fabs(d) > 7)   // a leap: the hand moves, any change of finger will do
        return cost + 1.0 + 0.1 * std::fabs(d);
    if (fa == fb)
        return cost + 5.0;   // the same finger on two different notes
    const int travel = fb - fa;
    const bool sameDirection = (d > 0) == (travel > 0);
    if (sameDirection) {
        const double span = std::abs(travel) * 2.0;
        cost += std::max(0.0, std::fabs(d) - span - 1.0) * 0.8;     // a stretch
        cost += std::max(0.0, std::abs(travel) - std::fabs(d)) * 0.7;  // too much finger travel for the distance
        return cost;
    }
    // against the direction: the thumb passes under (ascending) or a finger passes over the thumb (descending)
    const bool thumbUnder = (d > 0 && fb == 1) || (d < 0 && fa == 1);
    return cost + (thumbUnder ? 3.0 + std::fabs(d) * 0.15 : 8.0);
}

QList<int> chordFingers(int size, bool rightHand)
{
    QList<int> f;
    switch (size) {
    case 1: f = {1}; break;
    case 2: f = {1, 5}; break;
    case 3: f = {1, 3, 5}; break;
    case 4: f = {1, 2, 3, 5}; break;
    default: f = {1, 2, 3, 4, 5}; break;
    }
    if (!rightHand)
        std::reverse(f.begin(), f.end());   // the left hand has the little finger on the lowest note
    return f;
}

} // namespace

void assignFingering(QList<SimplifiedNote>* line, bool rightHand)
{
    if (line->isEmpty())
        return;
    // group by start: chords get a fixed fingering, the "melody" note (highest for the right hand, lowest for the
    // left hand) takes part in the dynamic programming
    struct Event { QList<int> idx; int melody; int fixedFinger; };
    QList<Event> events;
    qint64 lastCell = std::numeric_limits<qint64>::min();
    for (int i = 0; i < line->size(); ++i) {
        const qint64 c = cell((*line)[i].start);
        if (events.isEmpty() || c != lastCell) {
            events.append({{i}, i, 0});
            lastCell = c;
        } else {
            events.last().idx.append(i);
        }
    }
    for (Event& e : events) {
        std::sort(e.idx.begin(), e.idx.end(), [&](int a, int b) { return (*line)[a].pitch < (*line)[b].pitch; });
        e.melody = rightHand ? e.idx.last() : e.idx.first();
        if (e.idx.size() > 1) {
            const QList<int> f = chordFingers(e.idx.size(), rightHand);
            for (int k = 0; k < e.idx.size(); ++k)
                (*line)[e.idx[k]].finger = f[k];
            e.fixedFinger = (*line)[e.melody].finger;
        }
    }
    const int n = events.size();
    const double inf = 1e18;
    QList<QList<double>> cost(n, QList<double>(6, inf));
    QList<QList<int>> from(n, QList<int>(6, 0));
    for (int f = 1; f <= 5; ++f) {
        if (events[0].fixedFinger && events[0].fixedFinger != f)
            continue;
        cost[0][f] = 0.05 * (rightHand ? f - 1 : 5 - f);   // a tie-breaker: start near the thumb (right) or the little finger (left)
    }
    for (int i = 1; i < n; ++i) {
        const int pa = (*line)[events[i - 1].melody].pitch, pb = (*line)[events[i].melody].pitch;
        for (int fb = 1; fb <= 5; ++fb) {
            if (events[i].fixedFinger && events[i].fixedFinger != fb)
                continue;
            for (int fa = 1; fa <= 5; ++fa) {
                if (cost[i - 1][fa] >= inf)
                    continue;
                const double c = cost[i - 1][fa] + fingerCost(pa, pb, fa, fb, rightHand);
                if (c < cost[i][fb] - 1e-12) {
                    cost[i][fb] = c;
                    from[i][fb] = fa;
                }
            }
        }
    }
    int best = 1;
    for (int f = 2; f <= 5; ++f)
        if (cost[n - 1][f] < cost[n - 1][best] - 1e-12)
            best = f;
    for (int i = n - 1; i >= 0; --i) {
        if (events[i].idx.size() == 1)
            (*line)[events[i].melody].finger = best;
        else
            (*line)[events[i].melody].finger = (*line)[events[i].melody].finger;   // chords keep their fixed fingering
        best = from[i][best];
    }
}

// ------------------------------------------------------------------ the simplification

namespace {

int bestShift(const QList<SimplifiedNote>& right, const QList<SimplifiedNote>& left, const LevelProfile& profile)
{
    int bestScore = -1, best = 0;
    for (int shift = -6; shift <= 6; ++shift) {
        int score = 0;
        for (const SimplifiedNote& n : right)
            if (profile.allowsRight(n.pitch + shift) || profile.allowsRight(n.pitch + shift + 12) || profile.allowsRight(n.pitch + shift - 12))
                ++score;
        for (const SimplifiedNote& n : left)
            if (profile.allowsLeft(n.pitch + shift) || profile.allowsLeft(n.pitch + shift + 12) || profile.allowsLeft(n.pitch + shift - 12))
                ++score;
        score = score * 100 - std::abs(shift);   // the smallest move wins a tie
        if (score > bestScore) {
            bestScore = score;
            best = shift;
        }
    }
    return best;
}

int bestOctave(const QList<SimplifiedNote>& notes, int low, int high, const std::function<bool(int)>& allowed)
{
    int best = 0;
    long bestScore = -1;
    for (int octave : {0, -12, 12, -24, 24}) {
        long score = 0;
        for (const SimplifiedNote& n : notes) {
            const int p = n.pitch + octave;
            if (allowed(p))
                score += 3;
            else if (p >= low && p <= high)
                score += 1;
        }
        score = score * 100 - std::abs(octave);
        if (score > bestScore) {
            bestScore = score;
            best = octave;
        }
    }
    return best;
}

// nearest allowed pitch to `pitch` (ties go down); -1 if there is none within an octave
int nearestAllowed(int pitch, const std::function<bool(int)>& allowed)
{
    if (allowed(pitch))
        return pitch;
    for (int d = 1; d <= 12; ++d) {
        if (allowed(pitch - d)) return pitch - d;
        if (allowed(pitch + d)) return pitch + d;
    }
    return -1;
}

void reduceHand(QList<SimplifiedNote>* notes, const Params& prm, bool rightHand, double quartersPerBar, const LevelProfile& profile,
                int octaveShift, ChangeReport* report)
{
    if (notes->isEmpty())
        return;
    auto allowed = [&](int p) { return rightHand ? profile.allowsRight(p) : profile.allowsLeft(p); };
    const int low = rightHand ? profile.rightLow : profile.leftLow;
    const int high = rightHand ? profile.rightHigh : profile.leftHigh;
    const int maxChord = rightHand ? prm.chordRight : prm.chordLeft;

    // octave placement (document step 3)
    for (SimplifiedNote& n : *notes)
        n.pitch += octaveShift;

    // 1. quantise the starts and group notes that now start together
    QMap<qint64, QList<SimplifiedNote>> groups;
    for (const SimplifiedNote& n : *notes) {
        SimplifiedNote q = n;
        q.start = std::round(n.start / prm.grid) * prm.grid;
        if (std::fabs(q.start - n.start) > 1e-6)
            ++report->rhythmChanged;
        groups[cell(q.start)].append(q);
    }
    QList<SimplifiedNote> out;
    for (auto it = groups.begin(); it != groups.end(); ++it) {
        QList<SimplifiedNote> chord = it.value();
        std::sort(chord.begin(), chord.end(), [](const SimplifiedNote& a, const SimplifiedNote& b) { return a.pitch < b.pitch; });
        // remove doubled pitches
        chord.erase(std::unique(chord.begin(), chord.end(), [](const SimplifiedNote& a, const SimplifiedNote& b) { return a.pitch == b.pitch; }),
                    chord.end());
        if (chord.size() > maxChord) {
            report->notesDropped += chord.size() - maxChord;
            ++report->chordsReduced;
            // right hand keeps the top notes (the melody), left hand keeps the bottom notes (the bass)
            chord = rightHand ? chord.mid(chord.size() - maxChord) : chord.mid(0, maxChord);
        }
        out += chord;
    }

    // 2. left hand on the easiest level: one bass note per bar
    if (!rightHand && prm.leftOnePerBar) {
        QMap<qint64, SimplifiedNote> perBar;
        for (const SimplifiedNote& n : out) {
            const double barStart = std::floor(n.start / quartersPerBar + 1e-9) * quartersPerBar;
            const qint64 key = cell(barStart);
            if (!perBar.contains(key) || n.pitch < perBar[key].pitch) {
                SimplifiedNote b = n;
                b.start = barStart;
                b.length = quartersPerBar;
                perBar[key] = b;
            }
        }
        const int before = out.size();
        out = perBar.values();
        report->notesDropped += std::max(0, int(before - out.size()));
    }

    // 3. durations: snap to allowed values, never longer than the time to the next onset of this hand
    std::sort(out.begin(), out.end(), [](const SimplifiedNote& a, const SimplifiedNote& b) {
        return a.start != b.start ? a.start < b.start : a.pitch < b.pitch;
    });
    for (int i = 0; i < out.size(); ++i) {
        double nextStart = std::numeric_limits<double>::max();
        for (int j = i + 1; j < out.size(); ++j)
            if (out[j].start > out[i].start + 1e-9) {
                nextStart = out[j].start;
                break;
            }
        const double original = out[i].length;
        double len = snapDuration(std::max(original, prm.grid), prm.durations);
        if (nextStart - out[i].start < len)
            len = std::max(prm.grid, snapDuration(nextStart - out[i].start, prm.durations));
        if (nextStart - out[i].start < len - 1e-9)
            len = nextStart - out[i].start;
        if (std::fabs(len - original) > prm.grid * 0.5)
            ++report->rhythmChanged;
        out[i].length = len;
    }

    // 4. pitches: known notes stay, other notes move to the nearest known note (or stay as a challenge)
    QList<SimplifiedNote> mapped;
    for (SimplifiedNote n : out) {
        const int original = n.pitch;
        if (!allowed(n.pitch)) {
            if (prm.keepUnknown) {
                n.pitch = std::max(low - 5, std::min(high + 5, n.pitch));
                n.challenge = !allowed(n.pitch);
                if (n.challenge)
                    ++report->challengeNotes;
            } else {
                const int near = nearestAllowed(n.pitch, allowed);
                if (near < 0) {
                    ++report->notesDropped;
                    continue;
                }
                n.pitch = near;
            }
        }
        if (n.pitch != original)
            ++report->notesMoved;
        mapped.append(n);
    }

    // 5. hand position: no jumps bigger than the profile allows
    int previous = -1;
    for (SimplifiedNote& n : mapped) {
        if (previous >= 0 && std::abs(n.pitch - previous) > profile.maxJump) {
            int best = n.pitch;
            int bestDist = std::abs(n.pitch - previous);
            for (int octave : {-12, 12, -24, 24}) {
                const int p = n.pitch + octave;
                if ((allowed(p) || prm.keepUnknown) && std::abs(p - previous) < bestDist) {
                    best = p;
                    bestDist = std::abs(p - previous);
                }
            }
            if (best != n.pitch) {
                n.pitch = best;
                ++report->jumpsFixed;
            }
        }
        previous = n.pitch;
    }
    // doubled pitches that appeared at the same start after the moves
    QList<SimplifiedNote> unique;
    for (const SimplifiedNote& n : mapped) {
        bool duplicate = false;
        for (int k = unique.size() - 1; k >= 0 && std::fabs(unique[k].start - n.start) < 1e-9; --k)
            if (unique[k].pitch == n.pitch)
                duplicate = true;
        if (!duplicate)
            unique.append(n);
        else
            ++report->notesDropped;
    }
    *notes = unique;
}

} // namespace

SimplifyResult simplify(const MidiSong& original, const LevelProfile& profile, const SimplifyOptions& options)
{
    SimplifyResult result;
    if (original.notes.isEmpty()) {
        result.error = QStringLiteral("The file contains no notes");
        return result;
    }
    const double qpb = original.quartersPerBar();
    const Params prm = paramsFor(options.difficulty);

    // 8. a part of the piece
    MidiSong song = original;
    if (options.startBar > 0 || options.bars > 0) {
        const double from = options.startBar * qpb;
        const double to = options.bars > 0 ? (options.startBar + options.bars) * qpb : 1e18;
        QList<MidiNote> kept;
        for (MidiNote n : song.notes) {
            const double s = song.startQuarters(n);
            if (s >= from - 1e-9 && s < to - 1e-9) {
                n.start -= qint64(std::llround(from * song.ticksPerQuarter));
                kept.append(n);
            }
        }
        song.notes = kept;
    }

    // 1. melody and hands
    QList<SimplifiedNote> right, left;
    splitHands(song, options.splitPoint, &right, &left);
    result.report.originalNotes = right.size() + left.size();
    if (!options.leftHand || !profile.bothHands)
        left.clear();   // one hand until the profile says both hands may play together
    if (profile.knownRight.isEmpty() && !profile.chromatic)
        right.clear();
    if (profile.knownLeft.isEmpty() && !profile.chromatic)
        left.clear();
    if (right.isEmpty() && left.isEmpty()) {
        result.error = QStringLiteral("There is nothing to play with the notes you know yet");
        return result;
    }

    // 2. transpose to the key that fits best
    const int shift = bestShift(right, left, profile);
    result.report.transposed = shift;
    for (SimplifiedNote& n : right) n.pitch += shift;
    for (SimplifiedNote& n : left) n.pitch += shift;

    const int octRight = bestOctave(right, profile.rightLow, profile.rightHigh, [&](int p) { return profile.allowsRight(p); });
    const int octLeft = bestOctave(left, profile.leftLow, profile.leftHigh, [&](int p) { return profile.allowsLeft(p); });
    reduceHand(&right, prm, true, qpb, profile, octRight, &result.report);
    reduceHand(&left, prm, false, qpb, profile, octLeft, &result.report);

    // 7. fingering
    assignFingering(&right, true);
    assignFingering(&left, false);

    result.right = right;
    result.left = left;
    result.report.resultNotes = right.size() + left.size();
    result.bpm = std::max(40.0, std::min(original.bpm(), options.difficulty == Difficulty::Basic ? 80.0 : 120.0));
    result.beatsPerBar = original.beatsPerBar();
    result.beatUnit = original.beatUnit();
    result.ok = !right.isEmpty() || !left.isEmpty();
    if (!result.ok)
        result.error = QStringLiteral("Nothing was left after simplifying");
    return result;
}

bool SimplifyResult::withinProfile(const LevelProfile& profile) const
{
    for (const SimplifiedNote& n : right)
        if (!n.challenge && !profile.allowsRight(n.pitch))
            return false;
    for (const SimplifiedNote& n : left)
        if (!n.challenge && !profile.allowsLeft(n.pitch))
            return false;
    return true;
}

QByteArray SimplifyResult::toMidi() const
{
    const int ppq = 480;
    auto make = [&](const QList<SimplifiedNote>& notes, int channel, const QString& name) {
        SmfTrack t;
        t.name = name;
        t.channel = channel;
        for (const SimplifiedNote& n : notes) {
            MidiNote m;
            m.start = std::llround(n.start * ppq);
            m.length = std::max<qint64>(1, std::llround(n.length * ppq));
            m.pitch = n.pitch;
            m.velocity = 80;
            m.channel = channel;
            t.notes.append(m);
        }
        return t;
    };
    QList<SmfTrack> tracks;
    if (!right.isEmpty())
        tracks.append(make(right, 0, QStringLiteral("RH")));
    if (!left.isEmpty())
        tracks.append(make(left, left.isEmpty() || right.isEmpty() ? 0 : 1, QStringLiteral("LH")));
    return writeSmf(tracks, ppq, bpm, beatsPerBar, beatUnit, QStringLiteral("simplified"));
}

QByteArray SimplifyResult::toAnnotationJson(const QString& title) const
{
    QJsonArray notes;
    int index = 0;
    auto add = [&](const QList<SimplifiedNote>& list, const char* hand) {
        for (const SimplifiedNote& n : list) {
            QJsonObject o;
            o[QStringLiteral("index")] = index++;
            o[QStringLiteral("hand")] = QLatin1String(hand);
            o[QStringLiteral("midi")] = n.pitch;
            o[QStringLiteral("vinger")] = n.finger;
            o[QStringLiteral("naam")] = QStringLiteral("%1%2").arg(QLatin1String(kNames[n.pitch % 12])).arg(n.pitch / 12 - 1);
            if (n.challenge)
                o[QStringLiteral("uitdaging")] = true;
            notes.append(o);
        }
    };
    add(right, "RH");
    add(left, "LH");
    QJsonObject root;
    root[QStringLiteral("liedje")] = title;
    root[QStringLiteral("hand")] = QStringLiteral("beide");
    root[QStringLiteral("startpositie")] = QJsonObject();
    root[QStringLiteral("noten")] = notes;
    root[QStringLiteral("bewerkt")] = true;
    root[QStringLiteral("opmerking")] = QStringLiteral("Vereenvoudigde versie voor persoonlijk gebruik; het origineel blijft ongewijzigd.");
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

Analysis analyze(const MidiSong& song, const LevelProfile& profile, int splitPoint)
{
    Analysis a;
    QList<SimplifiedNote> right, left;
    splitHands(song, splitPoint, &right, &left);
    a.notes = right.size() + left.size();
    a.tracks = song.trackCount;
    a.low = 127;
    a.high = 0;
    for (const MidiNote& n : song.notes) {
        if (n.channel == 9) continue;
        a.low = std::min(a.low, n.pitch);
        a.high = std::max(a.high, n.pitch);
    }
    a.bars = song.totalQuarters() / song.quartersPerBar();
    a.bpm = song.bpm();
    a.beatsPerBar = song.beatsPerBar();
    a.bestTransposition = bestShift(right, left, profile);
    for (const SimplifiedNote& n : right)
        if (!profile.allowsRight(n.pitch + a.bestTransposition) && !profile.allowsRight(n.pitch + a.bestTransposition + 12) &&
            !profile.allowsRight(n.pitch + a.bestTransposition - 12))
            ++a.unknownForProfile;
    for (const SimplifiedNote& n : left)
        if (!profile.allowsLeft(n.pitch + a.bestTransposition) && !profile.allowsLeft(n.pitch + a.bestTransposition + 12) &&
            !profile.allowsLeft(n.pitch + a.bestTransposition - 12))
            ++a.unknownForProfile;
    return a;
}

} // namespace pbcourse
