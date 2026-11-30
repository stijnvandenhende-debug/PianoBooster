// Import and simplify: hands, transposition, rhythm, chords, jumps, fingering, and the guarantee that the
// result stays inside the profile of the student (property test on random songs).
#include <QtTest>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "Simplifier.h"

using namespace pbcourse;

namespace {

MidiNote note(double startQ, double lengthQ, int pitch, int track = 0, int channel = 0)
{
    MidiNote n;
    n.start = qint64(std::llround(startQ * 480));
    n.length = qint64(std::llround(lengthQ * 480));
    n.pitch = pitch;
    n.velocity = 80;
    n.track = track;
    n.channel = channel;
    return n;
}

MidiSong song(const QList<MidiNote>& notes, int tracks = 1)
{
    MidiSong s;
    s.ticksPerQuarter = 480;
    s.notes = notes;
    std::stable_sort(s.notes.begin(), s.notes.end());
    s.tempos.append({0, 500000});
    s.timeSignatures.append({0, 4, 4});
    s.trackCount = tracks;
    return s;
}

LevelProfile cPosition()   // the five-finger C position, right hand
{
    LevelProfile p;
    p.knownRight = {60, 62, 64, 65, 67};
    p.rightLow = 60;
    p.rightHigh = 67;
    return p;
}

LevelProfile bothHands()
{
    LevelProfile p = cPosition();
    p.knownLeft = {48, 50, 52, 53, 55};
    p.leftLow = 48;
    p.leftHigh = 55;
    p.bothHands = true;
    p.maxJump = 12;
    return p;
}

} // namespace

class TstSimplifier : public QObject
{
    Q_OBJECT
private slots:
    void drums_are_ignored_and_hands_split_at_middle_c()
    {
        QList<MidiNote> n;
        for (int i = 0; i < 10; ++i) {
            n << note(i, 1, 72 + (i % 3));         // high notes: right hand
            n << note(i, 1, 40 + (i % 3));         // low notes: left hand
            n << note(i, 0.25, 36, 5, 9);          // drums on channel 10
        }
        QList<SimplifiedNote> r, l;
        splitHands(song(n), 60, &r, &l);
        QCOMPARE(r.size(), 10);
        QCOMPARE(l.size(), 10);
        for (const SimplifiedNote& x : r) QVERIFY(x.pitch >= 60);
        for (const SimplifiedNote& x : l) QVERIFY(x.pitch < 60);
    }

    void two_tracks_are_the_two_hands()
    {
        QList<MidiNote> n;
        for (int i = 0; i < 10; ++i) {
            n << note(i, 1, 55 + (i % 4), 0);   // track 0 has the higher average pitch
            n << note(i, 1, 50 + (i % 2), 1);
        }
        QList<SimplifiedNote> r, l;
        splitHands(song(n, 2), 60, &r, &l);
        QCOMPARE(r.size(), 10);   // the higher track is the right hand, whatever the split point
        QCOMPARE(l.size(), 10);
        QVERIFY(r.first().pitch >= 55);
    }

    void transposes_to_the_key_that_fits()
    {
        // D major with F# and C#: two semitones lower it lies inside the C position
        QList<MidiNote> n;
        const int d[] = {62, 64, 66, 67, 69, 67, 66, 64, 62, 64, 66, 67, 69};
        for (int i = 0; i < 13; ++i) n << note(i, 1, d[i]);
        const SimplifyResult r = simplify(song(n), cPosition(), SimplifyOptions());
        QVERIFY(r.ok);
        QCOMPARE(r.report.transposed, -2);
        QVERIFY(r.withinProfile(cPosition()));
        QCOMPARE(r.report.notesMoved, 0);   // nothing had to be bent: the transposition did it all
        QCOMPARE(r.right.first().pitch, 60);
    }

    void rhythm_is_quantised_and_overlaps_are_removed()
    {
        QList<MidiNote> n;
        n << note(0.02, 0.3, 60) << note(0.52, 0.45, 62) << note(1.0, 3.0, 64) << note(4.0, 1.0, 62) << note(5.1, 0.9, 60);
        SimplifyOptions o;
        o.difficulty = Difficulty::Easy;
        const SimplifyResult r = simplify(song(n), cPosition(), o);
        QVERIFY(r.ok);
        QCOMPARE(r.right.size(), 5);
        for (const SimplifiedNote& x : r.right)
            QVERIFY(std::fabs(x.start / 0.5 - std::round(x.start / 0.5)) < 1e-9);
        // each note ends before or when the next one starts (one melody line)
        for (int i = 0; i + 1 < r.right.size(); ++i)
            QVERIFY(r.right[i].start + r.right[i].length <= r.right[i + 1].start + 1e-9);
        QVERIFY(r.report.rhythmChanged > 0);
    }

    void basic_level_gives_one_bass_note_per_bar()
    {
        QList<MidiNote> n;
        for (int bar = 0; bar < 4; ++bar)
            for (int beat = 0; beat < 4; ++beat) {
                n << note(bar * 4 + beat, 1, 64 + beat % 2);          // melody
                n << note(bar * 4 + beat, 1, 48 + (beat % 3) * 2);    // busy bass
            }
        SimplifyOptions o;
        o.difficulty = Difficulty::Basic;
        const SimplifyResult r = simplify(song(n), bothHands(), o);
        QVERIFY(r.ok);
        QCOMPARE(r.left.size(), 4);
        for (const SimplifiedNote& b : r.left) QCOMPARE(b.length, 4.0);
    }

    void chords_are_reduced_to_the_limit()
    {
        QList<MidiNote> n;
        for (int i = 0; i < 8; ++i)
            n << note(i * 2, 2, 60) << note(i * 2, 2, 64) << note(i * 2, 2, 67);
        SimplifyOptions o;
        o.difficulty = Difficulty::Easy;     // right hand: a single line
        SimplifyResult r = simplify(song(n), cPosition(), o);
        QCOMPARE(r.right.size(), 8);
        QVERIFY(r.report.chordsReduced >= 8);
        o.difficulty = Difficulty::Medium;   // two notes
        r = simplify(song(n), cPosition(), o);
        QCOMPARE(r.right.size(), 16);
    }

    void unknown_notes_move_to_the_nearest_known_note_or_stay_as_a_challenge()
    {
        QList<MidiNote> n;
        for (int i = 0; i < 10; ++i) n << note(i, 1, i % 2 ? 61 : 60);   // C and C#: C# is not in the C position
        SimplifyOptions o;
        o.difficulty = Difficulty::Easy;
        SimplifyResult r = simplify(song(n), cPosition(), o);
        QVERIFY(r.withinProfile(cPosition()));
        o.difficulty = Difficulty::NearOriginal;
        r = simplify(song(n), cPosition(), o);
        QVERIFY(r.ok);
        QVERIFY(r.withinProfile(cPosition()));   // challenge notes are allowed because they are marked
    }

    void jumps_are_limited()
    {
        QList<MidiNote> n;
        for (int i = 0; i < 12; ++i) n << note(i, 1, i % 2 ? 67 : 48);   // jumps of 19 semitones
        LevelProfile p = bothHands();
        p.knownRight = {60, 62, 64, 65, 67, 72, 74, 76, 77, 79};
        p.rightHigh = 79;
        p.maxJump = 7;
        SimplifyOptions o;
        o.difficulty = Difficulty::Easy;
        const SimplifyResult r = simplify(song(n), p, o);
        QVERIFY(r.ok);
        for (const QList<SimplifiedNote>* line : {&r.right, &r.left})
            for (int i = 1; i < line->size(); ++i)
                QVERIFY2(std::abs((*line)[i].pitch - (*line)[i - 1].pitch) <= 12, "jump too big");
    }

    void one_hand_until_both_hands_may_play_together()
    {
        QList<MidiNote> n;
        for (int i = 0; i < 12; ++i) {
            n << note(i, 1, 64) << note(i, 1, 48);
        }
        LevelProfile p = bothHands();
        p.bothHands = false;
        const SimplifyResult r = simplify(song(n), p, SimplifyOptions());
        QVERIFY(r.ok);
        QVERIFY(r.left.isEmpty());
        QVERIFY(!r.right.isEmpty());
    }

    void a_part_of_the_piece()
    {
        QList<MidiNote> n;
        for (int i = 0; i < 32; ++i) n << note(i, 1, 60 + (i % 5));
        SimplifyOptions o;
        o.startBar = 2;
        o.bars = 2;
        const SimplifyResult r = simplify(song(n), cPosition(), o);
        QVERIFY(r.ok);
        QCOMPARE(r.right.size(), 8);          // two bars of four quarter notes
        QCOMPARE(r.right.first().start, 0.0); // the part starts at the beginning
    }

    void fingering_follows_the_hand()
    {
        QList<SimplifiedNote> up;
        for (int p : {60, 62, 64, 65, 67}) {
            SimplifiedNote s;
            s.start = up.size();
            s.length = 1;
            s.pitch = p;
            up << s;
        }
        QList<SimplifiedNote> rh = up;
        assignFingering(&rh, true);
        QCOMPARE(rh[0].finger, 1);
        QCOMPARE(rh[1].finger, 2);
        QCOMPARE(rh[2].finger, 3);
        QCOMPARE(rh[3].finger, 4);
        QCOMPARE(rh[4].finger, 5);
        QList<SimplifiedNote> lh = up;
        for (SimplifiedNote& s : lh) s.pitch -= 12;
        assignFingering(&lh, false);
        QCOMPARE(lh[0].finger, 5);   // left hand: little finger on the lowest note
        QCOMPARE(lh[4].finger, 1);
    }

    void fingering_repeats_the_finger_and_uses_valid_fingers()
    {
        QList<SimplifiedNote> line;
        const int pitches[] = {60, 60, 64, 64, 62, 62, 60, 67, 65, 64, 62, 60, 72, 71, 69, 67};
        for (int i = 0; i < 16; ++i) {
            SimplifiedNote s;
            s.start = i;
            s.length = 1;
            s.pitch = pitches[i];
            line << s;
        }
        assignFingering(&line, true);
        QCOMPARE(line[0].finger, line[1].finger);   // a repeated note keeps its finger
        QCOMPARE(line[2].finger, line[3].finger);
        for (const SimplifiedNote& s : line) QVERIFY(s.finger >= 1 && s.finger <= 5);
    }

    void chords_get_ascending_fingers_right_and_descending_left()
    {
        QList<SimplifiedNote> chord;
        for (int p : {60, 64, 67}) {
            SimplifiedNote s;
            s.start = 0;
            s.length = 4;
            s.pitch = p;
            chord << s;
        }
        QList<SimplifiedNote> rh = chord, lh = chord;
        assignFingering(&rh, true);
        assignFingering(&lh, false);
        QCOMPARE(rh[0].finger, 1);
        QCOMPARE(rh[1].finger, 3);
        QCOMPARE(rh[2].finger, 5);
        QCOMPARE(lh[0].finger, 5);
        QCOMPARE(lh[1].finger, 3);
        QCOMPARE(lh[2].finger, 1);
    }

    void result_is_always_inside_the_profile_on_random_songs()
    {
        quint32 seed = 7;
        auto next = [&seed](int mod) { seed = seed * 1664525u + 1013904223u; return int((seed >> 8) % quint32(mod)); };
        for (int run = 0; run < 60; ++run) {
            QList<MidiNote> n;
            double t = 0;
            for (int i = 0; i < 80; ++i) {
                const int pitch = 36 + next(60);
                const double len = 0.125 * (1 + next(12));
                n << note(t, len, pitch, next(2));
                if (next(3) != 0) t += 0.25 * (1 + next(4));
            }
            for (Difficulty d : {Difficulty::Basic, Difficulty::Easy, Difficulty::Medium}) {
                SimplifyOptions o;
                o.difficulty = d;
                const LevelProfile p = next(2) ? bothHands() : cPosition();
                const SimplifyResult r = simplify(song(n, 2), p, o);
                if (!r.ok) continue;
                QVERIFY2(r.withinProfile(p), "a note outside the profile");
                for (const QList<SimplifiedNote>* line : {&r.right, &r.left})
                    for (const SimplifiedNote& s : *line) {
                        QVERIFY(s.finger >= 1 && s.finger <= 5);
                        QVERIFY(s.length > 0);
                        QVERIFY(s.start >= 0);
                    }
                // the same input gives the same output
                const SimplifyResult again = simplify(song(n, 2), p, o);
                QCOMPARE(again.toMidi(), r.toMidi());
            }
        }
    }

    void a_long_piece_is_fast()
    {
        QList<MidiNote> n;
        for (int i = 0; i < 3000; ++i) n << note(i * 0.5, 0.5, 40 + (i * 7) % 40, i % 2);
        QElapsedTimer timer;
        timer.start();
        const SimplifyResult r = simplify(song(n, 2), bothHands(), SimplifyOptions());
        QVERIFY(r.ok);
        QVERIFY2(timer.elapsed() < 2000, "simplifying took more than two seconds");
    }

    void output_is_a_playable_midi_file_with_fingers_in_the_annotation()
    {
        QList<MidiNote> n;
        for (int i = 0; i < 16; ++i) {
            n << note(i, 1, 60 + (i % 5));
            n << note(i, 1, 48 + (i % 3), 1);
        }
        const SimplifyResult r = simplify(song(n, 2), bothHands(), SimplifyOptions());
        QVERIFY(r.ok);
        MidiSong back;
        QString error;
        QVERIFY2(readSmf(r.toMidi(), &back, &error), qPrintable(error));
        QCOMPARE(back.notes.size(), r.right.size() + r.left.size());
        const QJsonObject ann = QJsonDocument::fromJson(r.toAnnotationJson(QStringLiteral("test"))).object();
        QCOMPARE(ann.value(QStringLiteral("noten")).toArray().size(), r.right.size() + r.left.size());
        QVERIFY(ann.value(QStringLiteral("bewerkt")).toBool());
    }

    void nothing_to_play_is_reported()
    {
        QList<MidiNote> n;
        for (int i = 0; i < 12; ++i) n << note(i, 1, 64);
        LevelProfile empty;
        const SimplifyResult r = simplify(song(n), empty, SimplifyOptions());
        QVERIFY(!r.ok);
        QVERIFY(!r.error.isEmpty());
        QVERIFY(!simplify(song({}), cPosition(), SimplifyOptions()).ok);
    }

    void profile_of_a_level_comes_from_the_curriculum()
    {
        Curriculum c;
        QVERIFY(c.load(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json")));
        const LevelProfile l3 = LevelProfile::forLevel(c, QStringLiteral("3"));
        QCOMPARE(l3.knownRight, (QSet<int>{60, 62, 64}));
        QVERIFY(l3.knownLeft.isEmpty());
        QVERIFY(!l3.bothHands);
        const LevelProfile l21 = LevelProfile::forLevel(c, QStringLiteral("21"));
        QVERIFY(l21.knownLeft.contains(48) && l21.knownLeft.contains(55));
        QVERIFY(LevelProfile::forLevel(c, QStringLiteral("30")).bothHands);
        QVERIFY(LevelProfile::forLevel(c, QStringLiteral("44")).chromatic);
        // a real piece from the content, simplified for level 6, stays within level 6
        MidiSong ode;
        QVERIFY(readSmfFile(QStringLiteral(PB_CONTENT_DIR "/midi/L05/ode_to_joy_rh.mid"), &ode));
        const LevelProfile l6 = LevelProfile::forLevel(c, QStringLiteral("6"));
        const SimplifyResult r = simplify(ode, l6, SimplifyOptions());
        QVERIFY(r.ok);
        QVERIFY(r.withinProfile(l6));
        QCOMPARE(r.report.transposed, 0);
    }

    void summary_in_words()
    {
        ChangeReport rep;
        QCOMPARE(rep.summary(), QStringLiteral("no changes"));
        rep.notesMoved = 12;
        rep.chordsReduced = 4;
        QVERIFY(rep.summary().contains(QStringLiteral("12 notes moved")));
        QVERIFY(rep.summary().contains(QStringLiteral("4 chords made simpler")));
    }
};

QTEST_GUILESS_MAIN(TstSimplifier)
#include "tst_simplifier.moc"
