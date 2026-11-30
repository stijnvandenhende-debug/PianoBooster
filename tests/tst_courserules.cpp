// Same expected values as tools/pbtool/tests/test_rules.py (the Python code is the reference).
#include <QtTest>

#include "CourseRules.h"

using namespace pbcourse;

class TstCourseRules : public QObject
{
    Q_OBJECT
private slots:
    void stars_thresholds()
    {
        QCOMPARE(stars(100), 3);
        QCOMPARE(stars(95), 3);
        QCOMPARE(stars(94.9), 2);
        QCOMPARE(stars(80), 2);
        QCOMPARE(stars(79.9), 1);
        QCOMPARE(stars(60), 1);
        QCOMPARE(stars(59.9), 0);
        QVERIFY(passed(80));
        QVERIFY(!passed(79));
    }

    void tempo()
    {
        QCOMPARE(startTempo(1), 60);
        QCOMPARE(startTempo(4), 66);
        QCOMPARE(startTempo(7), 72);
        QCOMPARE(startTempo(1, true), 45);
        QCOMPARE(nextTempo(60, {91, 92}), 65);
        QCOMPARE(nextTempo(60, {95}), 60);
        QCOMPARE(nextTempo(60, {70, 91}), 60);
        QCOMPARE(nextTempo(60, {90, 59}), 50);
        QCOMPARE(nextTempo(32, {10}), 30);
        const std::array<int, 5> a = tempoLadder(60);
        QCOMPARE(a[0], 30);
        QCOMPARE(a[1], 36);
        QCOMPARE(a[2], 42);
        QCOMPARE(a[3], 51);
        QCOMPARE(a[4], 60);
        const std::array<int, 5> b = tempoLadder(100);
        QCOMPARE(b[3], 85);
    }

    void help_fading()
    {
        QCOMPARE(nextHelpLevel(2, {85, 90}), 1);
        QCOMPARE(nextHelpLevel(2, {84, 90}), 2);
        QCOMPARE(nextHelpLevel(2, {90, 59}), 3);
        QCOMPARE(nextHelpLevel(0, {99, 99}), 0);
        QCOMPARE(nextHelpLevel(3, {10}), 3);
        QCOMPARE(helpLevel(2).tempoFactor, 0.85);
        QCOMPARE(helpLevel(3).tempoFactor, 0.70);
        QVERIFY(helpLevel(1).keyLight == KeyLightHelp::Next);
        QVERIFY(!helpLevel(0).fingerNumbers);
    }

    void switching_rules()
    {
        SublevelState s;
        s.scores = {69, 65};
        QVERIFY(switchTrack(s) == std::make_pair(Track::Supported, SwitchReason::TwoBelow70));
        s = SublevelState();
        s.scores = {69, 71};
        QVERIFY(switchTrack(s).second == SwitchReason::None);
        s = SublevelState();
        s.remedies = 2;
        QVERIFY(switchTrack(s) == std::make_pair(Track::Supported, SwitchReason::Remedies));
        s = SublevelState();
        s.remedies = 1;
        QVERIFY(switchTrack(s).second == SwitchReason::None);
        s = SublevelState();
        s.hasLevelTest = true;
        s.levelTestScore = 59;
        QVERIFY(switchTrack(s) == std::make_pair(Track::Supported, SwitchReason::TestBelow60));
        s = SublevelState();
        s.track = Track::Supported;
        s.goodLevelsInSupported = 2;
        QVERIFY(switchTrack(s) == std::make_pair(Track::Fast, SwitchReason::TwoGoodLevels));
        s.goodLevelsInSupported = 1;
        QVERIFY(switchTrack(s).first == Track::Supported);
    }

    void user_choice_always_wins()
    {
        SublevelState good;
        good.scores = {99, 99, 99};
        QVERIFY(switchTrack(good, UserChoice::MoreExercise).first == Track::Supported);
        SublevelState bad;
        bad.scores = {10, 10};
        QVERIFY(switchTrack(bad, UserChoice::ImDone) == std::make_pair(Track::Fast, SwitchReason::UserDone));
        QVERIFY(skipOptionalExercises({50, 90, 91, 95}));
        QVERIFY(!skipOptionalExercises({90, 91}));
        QVERIFY(!offerSkipSublevel(4));
        QVERIFY(offerSkipSublevel(5));
    }

    void scoring()
    {
        QCOMPARE(timingScore(0), 1.0);
        QCOMPARE(timingScore(80), 1.0);
        QCOMPARE(timingScore(81), 0.75);
        QCOMPARE(timingScore(150), 0.75);
        QCOMPARE(timingScore(151), 0.5);
        QCOMPARE(timingScore(251), 0.0);
        QCOMPARE(timingScore(-300), 0.0);
        QCOMPARE(durationScore(1000, 1250), 1.0);
        QCOMPARE(durationScore(1000, 1251), 0.5);
        QCOMPARE(durationScore(1000, 1501), 0.0);
        for (int phase = 0; phase < 8; ++phase) {
            for (bool wait : {false, true}) {
                const Weights w = weights(phase, wait);
                QVERIFY(qAbs(w.note + w.timing + w.duration + w.velocity + w.performance - 1.0) < 1e-9);
            }
        }
        QCOMPARE(weights(1, true).timing, 0.0);
        QVERIFY(qAbs(weights(1, true).note - 0.9) < 1e-9);
        QVERIFY(qAbs(noteScore(true, 0, 1000, 1000, 1) - 1.0) < 1e-9);
        QVERIFY(qAbs(noteScore(false, 0, 1000, 1000, 1)) < 1e-9);
        QVERIFY(qAbs(noteScore(true, 200, 1000, 1000, 1) - (0.6 + 0.3 * 0.5 + 0.1)) < 1e-9);
        QVERIFY(!chordLoose({0, 30, 50}));
        QVERIFY(chordLoose({0, 30, 51}));
        QVERIFY(handsInSync(0, 60));
        QVERIFY(!handsInSync(0, 61));
    }

    void item_statistics()
    {
        ItemStat st;
        st.update(true, 0.5, true);
        QCOMPARE(st.emaError, 1.0);
        QCOMPARE(st.emaTiming, 0.5);
        st.update(false, 1.0, false);
        QVERIFY(qAbs(st.emaError - (1.0 - emaAlpha())) < 1e-12);
        QCOMPARE(st.attempts, 2);
        QCOMPARE(st.errors, 1);

        ItemStat d;
        d.attempts = 10;
        d.emaError = 0.4;
        d.emaTiming = 0.5;
        d.emaHesitation = 0.2;
        QVERIFY(qAbs(difficulty(d) - (0.5 * 0.4 + 0.3 * 0.5 + 0.2 * 0.2)) < 1e-12);

        ItemStat few;
        few.attempts = 7;
        few.emaError = 0.9;
        QVERIFY(!isDifficult(few));
        ItemStat hard;
        hard.attempts = 8;
        hard.emaError = 0.26;
        QVERIFY(isDifficult(hard));
        ItemStat slow;
        slow.attempts = 8;
        slow.emaTiming = 0.59;
        QVERIFY(isDifficult(slow));
        ItemStat vh;
        vh.attempts = 8;
        vh.emaError = 0.40;
        QVERIFY(!isVeryDifficult(vh));
        vh.emaError = 0.41;
        QVERIFY(isVeryDifficult(vh));
    }

    void recent_attempts_weigh_more()
    {
        ItemStat st;
        for (int i = 0; i < 20; ++i)
            st.update(true, 1.0, false);
        for (int i = 0; i < 20; ++i)
            st.update(false, 1.0, false);
        QVERIFY(st.emaError < 0.25);
    }

    void leitner()
    {
        QCOMPARE(moveBox(2, 85), 3);
        QCOMPARE(moveBox(5, 99), 5);
        QCOMPARE(moveBox(3, 59), 1);
        QCOMPARE(moveBox(3, 70), 3);
        QCOMPARE(boxDays(3), 3);
        QCOMPARE(boxDays(4), 7);
        QCOMPARE(boxDays(5), 21);
        QCOMPARE(boxDays(4, true), 8);
        QCOMPARE(boxDays(1, true), 1);
    }

    void remedy_planning()
    {
        auto st = [](double err, int n = 10, double timing = 1.0) {
            ItemStat s;
            s.attempts = n;
            s.emaError = err;
            s.emaTiming = timing;
            return s;
        };
        std::map<ItemKey, ItemStat> stats;
        stats[{"noot", "F4"}] = st(0.45);
        stats[{"noot", "G4"}] = st(0.30);
        stats[{"overgang", "E4-G4"}] = st(0.35);
        stats[{"handeling", "positiewissel"}] = st(0.50);
        stats[{"handeling", "rek"}] = st(0.48);
        stats[{"noot", "C4"}] = st(0.01);
        stats[{"noot", "D4"}] = st(0.9, 3);
        const std::vector<ItemKey> chosen = planRemedies(stats);
        QCOMPARE(int(chosen.size()), 3);
        int actions = 0;
        for (const ItemKey& k : chosen) {
            if (k.first == "handeling")
                ++actions;
            QVERIFY(k != (ItemKey{"noot", "D4"}));
            QVERIFY(k != (ItemKey{"noot", "C4"}));
        }
        QCOMPARE(actions, 1);
        QVERIFY(chosen == planRemedies(stats));  // deterministic
    }

    void warmup()
    {
        QVERIFY(warmupDecision(100) == WarmupResult::Continue);
        QVERIFY(warmupDecision(80) == WarmupResult::Continue);
        QVERIFY(warmupDecision(79) == WarmupResult::ShortRemedy);
        QVERIFY(warmupDecision(60) == WarmupResult::ShortRemedy);
        QVERIFY(warmupDecision(59) == WarmupResult::RepeatPreviousLevel);

        QVERIFY(warmupLevels(10, -1).mode == WarmupMode::None);
        QVERIFY((warmupLevels(10, 2).levels == std::vector<int>{9}));
        QVERIFY((warmupLevels(10, 8).levels == std::vector<int>{9, 8}));
        QVERIFY(warmupLevels(10, 31).mode == WarmupMode::LevelTest);
        QVERIFY(warmupLevels(1, 3).levels.empty());

        QVERIFY(!needsWarmup(1800, false));
        QVERIFY(needsWarmup(7200, false));
        QVERIFY(!needsWarmup(7200, true));
        QCOMPARE(maxWarmupRounds(), 2);
    }

    void streak_free_days()
    {
        const int today = 20458;  // a Monday: (20458 + 3) % 7 == 0
        QCOMPARE(streak({today, today - 1, today - 4, today - 5, today - 6}, today), 5);
        QCOMPARE(streak({today, today - 5}, today), 1);
        QCOMPARE(streak({today - 1, today - 2}, today), 2);  // today is still open
        QCOMPARE(streak({}, today), 0);
    }
};

QTEST_APPLESS_MAIN(TstCourseRules)
#include "tst_courserules.moc"
