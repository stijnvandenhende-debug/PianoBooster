// Every exercise of the learning route has music (the "There is no music for this exercise" message must
// never appear), the music only uses notes the student knows, and it is the same every time.
#include <QtTest>

#include "CourseSession.h"
#include "ExerciseMusic.h"

using namespace pbcourse;

class TstExerciseMusic : public QObject
{
    Q_OBJECT
    CourseSession session;

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);   // generated files go to a test folder, not the real profile
        QVERIFY(session.open(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json"), QStringLiteral(":memory:")));
    }

    void every_single_exercise_has_playable_music()
    {
        int checked = 0;
        for (const Exercise& e : session.curriculum().exercises()) {
            CourseSession::MusicProblem problem;
            const QString path = session.musicPath(e, &problem);
            QVERIFY2(!path.isEmpty(), qPrintable("no music for " + e.id));
            QVERIFY2(problem == CourseSession::MusicProblem::None, qPrintable(e.id));
            QVERIFY2(QFileInfo::exists(path), qPrintable(path));
            MidiSong song;
            QString error;
            QVERIFY2(readSmfFile(path, &song, &error), qPrintable(e.id + ": " + error));
            QVERIFY2(song.notes.size() >= 2, qPrintable("too few notes in " + e.id));
            ++checked;
        }
        QVERIFY(checked > 2000);   // 8 preparation levels plus 60 levels with 12 + 23 exercises
    }

    void generated_music_only_uses_notes_of_the_level()
    {
        // levels 1-40: the student's known notes; later levels allow chromatic notes and are skipped
        for (const Exercise& e : session.curriculum().exercises()) {
            const Level* lv = session.curriculum().level(e.level);
            if (lv->phase == 0 || lv->number() > 40)
                continue;
            const LevelProfile p = LevelProfile::forLevel(session.curriculum(), lv->id);
            const SimplifyResult r = buildExerciseMusic(session.curriculum(), e, 60);
            QVERIFY2(r.ok, qPrintable(e.id));
            for (const SimplifiedNote& n : r.right)
                if (lv->hand != QLatin1String("LH"))
                    QVERIFY2(p.knownRight.isEmpty() || p.knownRight.contains(n.pitch) || n.pitch == 0,
                             qPrintable(e.id + " uses an unknown right-hand note " + QString::number(n.pitch)));
            for (const SimplifiedNote& n : r.left)
                QVERIFY2(p.knownLeft.isEmpty() || p.knownLeft.contains(n.pitch),
                         qPrintable(e.id + " uses an unknown left-hand note " + QString::number(n.pitch)));
        }
    }

    void same_exercise_same_music()
    {
        const Exercise& e = session.curriculum().exercises().at(500);
        const SimplifyResult a = buildExerciseMusic(session.curriculum(), e, 60);
        const SimplifyResult b = buildExerciseMusic(session.curriculum(), e, 60);
        QCOMPARE(a.toMidi(), b.toMidi());
    }

    void different_exercises_differ()
    {
        const QList<Exercise> list = session.curriculum().exercisesFor(QStringLiteral("5"), Track::Fast);
        QSet<QByteArray> seen;
        for (const Exercise& e : list)
            seen.insert(buildExerciseMusic(session.curriculum(), e, 60).toMidi());
        QVERIFY(seen.size() >= 8);   // introduction, naming, neighbours, jumps, reading ... are not all the same
    }

    void new_note_exercise_repeats_the_new_note()
    {
        const Exercise* e = nullptr;
        for (const Exercise& x : session.curriculum().exercises())
            if (x.id == QLatin1String("L03-3A-S01")) e = &x;
        QVERIFY(e);
        const SimplifyResult r = buildExerciseMusic(session.curriculum(), *e, 60);
        QCOMPARE(r.right.size(), 12);
        for (const SimplifiedNote& n : r.right) QCOMPARE(n.pitch, 64);      // E4 is the new note of level 3
        QCOMPARE(r.right.first().finger, 3);                                  // played with finger 3
    }

    void echo_leaves_room_for_the_answer()
    {
        const Exercise* e = nullptr;
        for (const Exercise& x : session.curriculum().exercises())
            if (x.level == QLatin1String("4") && x.type == QLatin1String("H")) e = &x;
        QVERIFY(e);
        const SimplifyResult r = buildExerciseMusic(session.curriculum(), *e, 60);
        // each phrase is followed by an empty bar: the second phrase starts at beat 8 at the earliest
        QVERIFY(r.right.size() >= 8);
        QVERIFY(r.right[2].start >= 8.0 - 1e-9 || r.right[3].start >= 8.0 - 1e-9);
    }

    void left_hand_levels_use_the_left_hand_and_two_hand_levels_both()
    {
        auto first = [&](const QString& level, const QString& type) -> const Exercise* {
            for (const Exercise& x : session.curriculum().exercises())
                if (x.level == level && x.type == type && x.track == Track::Fast) return &x;
            return nullptr;
        };
        const SimplifyResult lh = buildExerciseMusic(session.curriculum(), *first(QStringLiteral("19"), QStringLiteral("F")), 66);
        QVERIFY(lh.right.isEmpty());
        QVERIFY(!lh.left.isEmpty());
        const SimplifyResult both = buildExerciseMusic(session.curriculum(), *first(QStringLiteral("27"), QStringLiteral("F")), 54);
        QVERIFY(!both.right.isEmpty());
        QVERIFY(!both.left.isEmpty());
    }

    void preparation_levels_have_music_too()
    {
        for (const char* id : {"0.1", "0.4", "0.5", "0.8"}) {
            const Exercise* e = nullptr;
            for (const Exercise& x : session.curriculum().exercises())
                if (x.level == QLatin1String(id)) e = &x;
            QVERIFY2(e, id);
            QVERIFY(buildExerciseMusic(session.curriculum(), *e, 60).ok);
        }
    }

    void files_are_reused()
    {
        const Exercise& e = session.curriculum().exercises().at(100);
        const QString a = session.musicPath(e, nullptr);
        const QDateTime t = QFileInfo(a).lastModified();
        QTest::qWait(1100);
        QCOMPARE(session.musicPath(e, nullptr), a);
        QCOMPARE(QFileInfo(a).lastModified(), t);
    }

    void songs_that_cannot_ship_are_replaced_by_generated_music()
    {
        // Happy Birthday has rights status "onzeker": the exercise still gets music
        for (const Exercise& e : session.curriculum().exercises())
            if (e.songId == QLatin1String("happy-birthday")) {
                CourseSession::MusicProblem problem;
                QVERIFY(!session.musicPath(e, &problem).isEmpty());
                QVERIFY(problem == CourseSession::MusicProblem::None);
                return;
            }
        QFAIL("no exercise uses happy-birthday");
    }
};

QTEST_MAIN(TstExerciseMusic)
#include "tst_exercisemusic.moc"
