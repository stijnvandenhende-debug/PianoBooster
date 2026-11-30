// End-of-exercise handling on the real curriculum: stars, gating, level completion, switching, never stuck.
#include <QtTest>

#include "CourseSession.h"

using namespace pbcourse;

class TstCourseSession : public QObject
{
    Q_OBJECT

    static const Exercise* byId(CourseSession& s, const QString& id)
    {
        for (const Exercise& e : s.curriculum().exercises())
            if (e.id == id)
                return &e;
        return nullptr;
    }

    // play a whole sublevel with the given score for every exercise
    static Outcome playAll(CourseSession& s, const QString& level, Track track, const QString& sub, double score)
    {
        Outcome last;
        for (const Exercise& e : s.curriculum().exercisesFor(level, track, sub)) {
            s.begin(e);
            last = s.finish(score);
        }
        return last;
    }

private slots:
    void opens()
    {
        CourseSession s;
        QString error;
        QVERIFY2(s.open(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json"), QStringLiteral(":memory:"), &error),
                 qPrintable(error));
        QVERIFY(s.isOpen());
        QVERIFY(s.profile() > 0);
        QVERIFY(!s.levelDone(QStringLiteral("3")));
    }

    void stars_and_first_attempt()
    {
        CourseSession s;
        QVERIFY(s.open(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json"), QStringLiteral(":memory:")));
        const Exercise* e = byId(s, QStringLiteral("L03-3A-S01"));
        QVERIFY(e);
        s.begin(*e);
        QVERIFY(s.active());
        const Outcome o = s.finish(96);
        QCOMPARE(o.stars, 3);
        QVERIFY(o.passed);
        QVERIFY(!s.active());
        QVERIFY(!o.gating);  // first of three, not the last
        QCOMPARE(o.nextExerciseId, QStringLiteral("L03-3A-S02"));
        QCOMPARE(s.store().attemptCount(s.profile()), 1);
    }

    void level_done_after_three_sublevels_on_the_fast_track()
    {
        CourseSession s;
        QVERIFY(s.open(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json"), QStringLiteral(":memory:")));
        Outcome a = playAll(s, QStringLiteral("3"), Track::Fast, QStringLiteral("A"), 90);
        QVERIFY(a.gating && a.sublevelStarEarned);
        QVERIFY(!s.levelDone(QStringLiteral("3")));
        playAll(s, QStringLiteral("3"), Track::Fast, QStringLiteral("B"), 90);
        QVERIFY(!s.levelDone(QStringLiteral("3")));
        const Outcome c = playAll(s, QStringLiteral("3"), Track::Fast, QStringLiteral("C"), 90);
        QVERIFY(c.levelComplete);
        QVERIFY(s.levelDone(QStringLiteral("3")));
        QCOMPARE(c.nextExerciseId, QStringLiteral("L04-4A-S01"));  // on to level 4
        QCOMPARE(s.store().levelStars(s.profile(), QStringLiteral("3")), 6);
    }

    void failing_the_test_repeats_and_moves_to_the_practice_route()
    {
        CourseSession s;
        QVERIFY(s.open(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json"), QStringLiteral(":memory:")));
        const Exercise* test = byId(s, QStringLiteral("L03-3C-S12"));
        QVERIFY(test);
        s.begin(*test);
        const Outcome o = s.finish(50);
        QVERIFY(!o.passed);
        QVERIFY(o.gating);
        QVERIFY(o.repeat);                                  // never stuck, never punished: try again
        QCOMPARE(o.nextExerciseId, test->id);
        QVERIFY(o.switchReason == SwitchReason::TestBelow60);
        QVERIFY(o.trackChanged);
        QVERIFY(o.track == Track::Supported);               // level test below 60: practice route
        QVERIFY(o.nextTempo < 60 || o.nextTempo == 50);     // -10 BPM
        QVERIFY(!s.levelDone(QStringLiteral("3")));
    }

    void five_failures_offer_to_skip()
    {
        CourseSession s;
        QVERIFY(s.open(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json"), QStringLiteral(":memory:")));
        const Exercise* test = byId(s, QStringLiteral("L03-3C-S12"));
        Outcome o;
        for (int i = 0; i < 5; ++i) {
            s.begin(*test);
            o = s.finish(40);
        }
        QVERIFY(o.offerSkipSublevel);
    }

    void help_level_fades_with_good_results()
    {
        CourseSession s;
        QVERIFY(s.open(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json"), QStringLiteral(":memory:")));
        const Exercise* e = byId(s, QStringLiteral("L03-3A-S01"));
        QVERIFY(e);
        s.begin(*e);
        s.finish(90);
        s.begin(*e);
        const Outcome o = s.finish(90);
        QCOMPARE(o.helpLevel, e->helpLevel - 1);
    }

    void resume_point_is_saved()
    {
        CourseSession s;
        QVERIFY(s.open(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json"), QStringLiteral(":memory:")));
        const Exercise* first = s.resumeExercise();
        QVERIFY(first);
        QCOMPARE(first->level, QStringLiteral("0.1"));  // a new profile starts at the beginning
        const Exercise* e = byId(s, QStringLiteral("L04-4B-S04"));
        s.begin(*e);
        QCOMPARE(s.resumeExercise()->id, e->id);
        s.finish(85);
        QCOMPARE(s.resumeExercise()->id, QStringLiteral("L04-4B-S05"));
    }

    void phase_zero_has_one_sublevel()
    {
        CourseSession s;
        QVERIFY(s.open(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json"), QStringLiteral(":memory:")));
        const Exercise* e = s.firstOf(QStringLiteral("0.4"), Track::Fast);
        QVERIFY(e);
        s.begin(*e);
        const Outcome o = s.finish(85);
        QVERIFY(o.levelComplete);
        QVERIFY(s.levelDone(QStringLiteral("0.4")));
        QCOMPARE(o.nextExerciseId.left(3), QStringLiteral("L05"));
    }

    void the_route_ends()
    {
        CourseSession s;
        QVERIFY(s.open(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json"), QStringLiteral(":memory:")));
        const QList<Exercise> last = s.curriculum().exercisesFor(QStringLiteral("60"), Track::Fast);
        QVERIFY(!last.isEmpty());
        QVERIFY(s.following(last.last(), Track::Fast) == nullptr);
    }
};

QTEST_MAIN(TstCourseSession)
#include "tst_coursesession.moc"
