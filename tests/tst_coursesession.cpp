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

public:
    static void resumeAt(CourseSession& s, const QString& exercise, const QDateTime& when)
    {
        const Exercise* e = byId(s, exercise);
        ResumePoint rp;
        rp.level = e->level;
        rp.sublevel = e->sublevel;
        rp.track = e->track;
        rp.exercise = e->id;
        rp.lastSession = when;
        s.store().saveResume(s.profile(), rp);
    }

    static Outcome playWarmup(CourseSession& s, double score)
    {
        Outcome last;
        while (const Exercise* e = s.warmupNext()) {
            s.begin(*e);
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

    void no_warmup_on_the_first_start()
    {
        CourseSession s;
        QVERIFY(s.open(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json"), QStringLiteral(":memory:")));
        QVERIFY(!s.prepareWarmup(QDateTime::currentDateTimeUtc()));
    }

    void no_warmup_within_an_hour()
    {
        CourseSession s;
        QVERIFY(s.open(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json"), QStringLiteral(":memory:")));
        const QDateTime now = QDateTime::currentDateTimeUtc();
        resumeAt(s, QStringLiteral("L04-4B-S04"), now.addSecs(-1800));
        QVERIFY(!s.prepareWarmup(now));
    }

    void warmup_uses_the_previous_level_and_continues_when_good()
    {
        CourseSession s;
        QVERIFY(s.open(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json"), QStringLiteral(":memory:")));
        const QDateTime now = QDateTime::currentDateTimeUtc();
        resumeAt(s, QStringLiteral("L04-4B-S04"), now.addSecs(-7200));
        QVERIFY(s.prepareWarmup(now));
        QVERIFY(s.warmupActive());
        const Exercise* first = s.warmupNext();
        QVERIFY(first);
        QCOMPARE(first->level, QStringLiteral("3"));  // the level before level 4
        int steps = 0;
        Outcome o;
        while (const Exercise* e = s.warmupNext()) {
            s.begin(*e);
            QCOMPARE(e->level, QStringLiteral("3"));
            o = s.finish(90);
            QVERIFY(o.warmup);
            ++steps;
        }
        QVERIFY(steps >= 2 && steps <= 3);       // 2 to 3 short exercises
        QVERIFY(o.warmupDone);
        QVERIFY(o.warmupResult == WarmupResult::Continue);
        QCOMPARE(o.nextExerciseId, QStringLiteral("L04-4B-S04"));  // straight on where we stopped
        QCOMPARE(s.store().totalStars(s.profile()), 0);            // a warm-up gives no stars
        QVERIFY(!s.warmupActive());
        // the resume point did not move during the warm-up
        QCOMPARE(s.store().resume(s.profile()).exercise, QStringLiteral("L04-4B-S04"));
    }

    void warmup_between_60_and_80_adds_a_short_remedy()
    {
        CourseSession s;
        QVERIFY(s.open(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json"), QStringLiteral(":memory:")));
        const QDateTime now = QDateTime::currentDateTimeUtc();
        resumeAt(s, QStringLiteral("L04-4B-S04"), now.addSecs(-7200));
        QVERIFY(s.prepareWarmup(now));
        const Outcome o = playWarmup(s, 70);
        QVERIFY(o.warmupDone);
        QVERIFY(o.warmupResult == WarmupResult::ShortRemedy);
        QVERIFY(o.nextExerciseId.startsWith(QStringLiteral("L03-")));
    }

    void warmup_below_60_repeats_the_previous_level_at_most_twice()
    {
        CourseSession s;
        QVERIFY(s.open(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json"), QStringLiteral(":memory:")));
        const QDateTime now = QDateTime::currentDateTimeUtc();
        resumeAt(s, QStringLiteral("L04-4B-S04"), now.addSecs(-7200));
        QVERIFY(s.prepareWarmup(now));
        Outcome o = playWarmup(s, 40);
        QVERIFY(o.warmupResult == WarmupResult::RepeatPreviousLevel);
        QCOMPARE(o.nextExerciseId, QStringLiteral("L03-3A-S01"));   // previous level from the start
        QCOMPARE(s.warmupRounds(), 1);
        // second round, again poor: now it moves on instead of looping (limit of two rounds)
        resumeAt(s, QStringLiteral("L04-4B-S04"), now.addSecs(-7200));
        QVERIFY(s.prepareWarmup(now));
        o = playWarmup(s, 40);
        QCOMPARE(s.warmupRounds(), 2);
        QCOMPARE(o.nextExerciseId, QStringLiteral("L04-4B-S04"));
    }

    void longer_absence_uses_two_levels_and_a_level_test_after_30_days()
    {
        CourseSession s;
        QVERIFY(s.open(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json"), QStringLiteral(":memory:")));
        const QDateTime now = QDateTime::currentDateTimeUtc();
        resumeAt(s, QStringLiteral("L06-6A-S01"), now.addDays(-10));
        QVERIFY(s.prepareWarmup(now));
        QSet<QString> levels;
        QStringList types;
        while (const Exercise* e = s.warmupNext()) {
            levels.insert(e->level);
            s.begin(*e);
            s.finish(95);
        }
        QVERIFY(levels.contains(QStringLiteral("5")) && levels.contains(QStringLiteral("4")));

        resumeAt(s, QStringLiteral("L06-6A-S01"), now.addDays(-40));
        QVERIFY(s.prepareWarmup(now));
        while (const Exercise* e = s.warmupNext()) {
            QCOMPARE(e->type, QStringLiteral("K"));   // a short level test over the last two levels
            s.begin(*e);
            s.finish(95);
        }
    }

    void the_student_can_skip_the_warmup()
    {
        CourseSession s;
        QVERIFY(s.open(QStringLiteral(PB_CONTENT_DIR "/curriculum/curriculum.json"), QStringLiteral(":memory:")));
        const QDateTime now = QDateTime::currentDateTimeUtc();
        resumeAt(s, QStringLiteral("L04-4B-S04"), now.addSecs(-7200));
        QVERIFY(s.prepareWarmup(now));
        s.skipWarmup();
        QVERIFY(!s.warmupActive());
        QVERIFY(s.warmupNext() == nullptr);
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
