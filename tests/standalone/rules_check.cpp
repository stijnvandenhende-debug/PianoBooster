// Qt-free check of the learning route rules and the key light planner.
// Build with any C++17 compiler, no Qt needed:
//   c++ -std=c++17 -I src/course tests/standalone/rules_check.cpp src/course/CourseRules.cpp -o rules_check
// It asserts the same values as tools/pbtool/tests/test_rules.py and tests/tst_courserules.cpp.
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "CourseRules.h"
#include "KeyLightPlanner.h"

using namespace pbcourse;

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond)                                                                \
    do {                                                                           \
        ++g_checks;                                                                \
        if (!(cond)) {                                                             \
            ++g_failures;                                                          \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);                  \
        }                                                                          \
    } while (0)

static bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

int main()
{
    // stars
    CHECK(stars(100) == 3 && stars(95) == 3 && stars(94.9) == 2 && stars(80) == 2);
    CHECK(stars(79.9) == 1 && stars(60) == 1 && stars(59.9) == 0);
    CHECK(passed(80) && !passed(79));

    // tempo
    CHECK(startTempo(1) == 60 && startTempo(4) == 66 && startTempo(7) == 72 && startTempo(1, true) == 45);
    CHECK(nextTempo(60, {91, 92}) == 65);
    CHECK(nextTempo(60, {95}) == 60);
    CHECK(nextTempo(60, {70, 91}) == 60);
    CHECK(nextTempo(60, {90, 59}) == 50);
    CHECK(nextTempo(32, {10}) == 30);
    {
        auto a = tempoLadder(60);
        CHECK(a[0] == 30 && a[1] == 36 && a[2] == 42 && a[3] == 51 && a[4] == 60);
        auto b = tempoLadder(100);
        CHECK(b[0] == 50 && b[1] == 60 && b[2] == 70 && b[3] == 85 && b[4] == 100);
    }

    // help levels
    CHECK(nextHelpLevel(2, {85, 90}) == 1);
    CHECK(nextHelpLevel(2, {84, 90}) == 2);
    CHECK(nextHelpLevel(2, {90, 59}) == 3);
    CHECK(nextHelpLevel(0, {99, 99}) == 0);
    CHECK(nextHelpLevel(3, {10}) == 3);
    CHECK(near(helpLevel(2).tempoFactor, 0.85) && near(helpLevel(3).tempoFactor, 0.70));
    CHECK(helpLevel(1).keyLight == KeyLightHelp::Next && !helpLevel(0).fingerNumbers);

    // switching
    {
        SublevelState s;
        s.scores = {69, 65};
        CHECK(switchTrack(s) == std::make_pair(Track::Supported, SwitchReason::TwoBelow70));
        s = SublevelState();
        s.scores = {69, 71};
        CHECK(switchTrack(s).second == SwitchReason::None);
        s = SublevelState();
        s.remedies = 2;
        CHECK(switchTrack(s) == std::make_pair(Track::Supported, SwitchReason::Remedies));
        s = SublevelState();
        s.remedies = 1;
        CHECK(switchTrack(s).second == SwitchReason::None);
        s = SublevelState();
        s.hasLevelTest = true;
        s.levelTestScore = 59;
        CHECK(switchTrack(s) == std::make_pair(Track::Supported, SwitchReason::TestBelow60));
        s = SublevelState();
        s.track = Track::Supported;
        s.goodLevelsInSupported = 2;
        CHECK(switchTrack(s) == std::make_pair(Track::Fast, SwitchReason::TwoGoodLevels));
        s.goodLevelsInSupported = 1;
        CHECK(switchTrack(s).first == Track::Supported);
        SublevelState good;
        good.scores = {99, 99, 99};
        CHECK(switchTrack(good, UserChoice::MoreExercise).first == Track::Supported);
        SublevelState bad;
        bad.scores = {10, 10};
        CHECK(switchTrack(bad, UserChoice::ImDone) == std::make_pair(Track::Fast, SwitchReason::UserDone));
        CHECK(skipOptionalExercises({50, 90, 91, 95}) && !skipOptionalExercises({90, 91}));
        CHECK(!offerSkipSublevel(4) && offerSkipSublevel(5));
    }

    // scoring
    CHECK(near(timingScore(0), 1.0) && near(timingScore(80), 1.0) && near(timingScore(81), 0.75));
    CHECK(near(timingScore(150), 0.75) && near(timingScore(151), 0.5) && near(timingScore(251), 0.0));
    CHECK(near(timingScore(-300), 0.0));
    CHECK(near(durationScore(1000, 1250), 1.0) && near(durationScore(1000, 1251), 0.5) &&
          near(durationScore(1000, 1501), 0.0));
    for (int phase = 0; phase < 8; ++phase)
        for (int wait = 0; wait < 2; ++wait) {
            Weights w = weights(phase, wait != 0);
            CHECK(near(w.note + w.timing + w.duration + w.velocity + w.performance, 1.0));
        }
    CHECK(near(weights(1, true).timing, 0.0) && near(weights(1, true).note, 0.9));
    CHECK(near(noteScore(true, 0, 1000, 1000, 1), 1.0));
    CHECK(near(noteScore(false, 0, 1000, 1000, 1), 0.0));
    CHECK(near(noteScore(true, 200, 1000, 1000, 1), 0.6 + 0.3 * 0.5 + 0.1));
    CHECK(!chordLoose({0, 30, 50}) && chordLoose({0, 30, 51}));
    CHECK(handsInSync(0, 60) && !handsInSync(0, 61));

    // item statistics
    {
        ItemStat st;
        st.update(true, 0.5, true);
        CHECK(near(st.emaError, 1.0) && near(st.emaTiming, 0.5) && near(st.emaHesitation, 1.0));
        st.update(false, 1.0, false);
        CHECK(near(st.emaError, 1.0 - emaAlpha()));
        CHECK(st.attempts == 2 && st.errors == 1);
        ItemStat d;
        d.attempts = 10; d.emaError = 0.4; d.emaTiming = 0.5; d.emaHesitation = 0.2;
        CHECK(near(difficulty(d), 0.5 * 0.4 + 0.3 * 0.5 + 0.2 * 0.2));
        ItemStat few; few.attempts = 7; few.emaError = 0.9;
        CHECK(!isDifficult(few));
        ItemStat hard; hard.attempts = 8; hard.emaError = 0.26;
        CHECK(isDifficult(hard));
        ItemStat slow; slow.attempts = 8; slow.emaTiming = 0.59;
        CHECK(isDifficult(slow));
        ItemStat vh; vh.attempts = 8; vh.emaError = 0.40;
        CHECK(!isVeryDifficult(vh));
        vh.emaError = 0.41;
        CHECK(isVeryDifficult(vh));
        ItemStat rec;
        for (int i = 0; i < 20; ++i) rec.update(true, 1.0, false);
        for (int i = 0; i < 20; ++i) rec.update(false, 1.0, false);
        CHECK(rec.emaError < 0.25);
    }

    // Leitner
    CHECK(moveBox(2, 85) == 3 && moveBox(5, 99) == 5 && moveBox(3, 59) == 1 && moveBox(3, 70) == 3);
    CHECK(boxDays(3) == 3 && boxDays(4) == 7 && boxDays(5) == 21 && boxDays(4, true) == 8 && boxDays(1, true) == 1);

    // remedy planning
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
        auto chosen = planRemedies(stats);
        CHECK(chosen.size() == 3);
        int actions = 0;
        for (auto& k : chosen) {
            if (k.first == "handeling") ++actions;
            CHECK(k != ItemKey("noot", "D4") && k != ItemKey("noot", "C4"));
        }
        CHECK(actions == 1);
        CHECK(chosen == planRemedies(stats));
        // same selection as the Python reference (test_rules.py): hardest first, one action
        CHECK(chosen[0] == ItemKey("handeling", "positiewissel"));
        CHECK(chosen[1] == ItemKey("noot", "F4"));
        CHECK(chosen[2] == ItemKey("overgang", "E4-G4"));
    }

    // warm-up
    CHECK(warmupDecision(100) == WarmupResult::Continue && warmupDecision(80) == WarmupResult::Continue);
    CHECK(warmupDecision(79) == WarmupResult::ShortRemedy && warmupDecision(60) == WarmupResult::ShortRemedy);
    CHECK(warmupDecision(59) == WarmupResult::RepeatPreviousLevel);
    CHECK(warmupLevels(10, -1).mode == WarmupMode::None);
    CHECK((warmupLevels(10, 2).levels == std::vector<int>{9}));
    CHECK((warmupLevels(10, 8).levels == std::vector<int>{9, 8}));
    CHECK(warmupLevels(10, 31).mode == WarmupMode::LevelTest);
    CHECK(warmupLevels(1, 3).levels.empty());
    CHECK(!needsWarmup(1800, false) && needsWarmup(7200, false) && !needsWarmup(7200, true));
    CHECK(maxWarmupRounds() == 2);

    // streak (20458 is a Monday)
    {
        const int today = 20458;
        CHECK(streak({today, today - 1, today - 4, today - 5, today - 6}, today) == 5);
        CHECK(streak({today, today - 5}, today) == 1);
        CHECK(streak({today - 1, today - 2}, today) == 2);
        CHECK(streak({}, today) == 0);
    }

    // key light planner
    {
        KeyLightPlanner p;
        auto c = p.show({{60, LightHand::Right}, {48, LightHand::Left}});
        CHECK(c.on.size() == 2 && c.off.empty());
        p.clear();
        p.setActiveHand(LightHand::Right);
        c = p.show({{60, LightHand::Right}, {48, LightHand::Left}, {64, LightHand::Right}});
        CHECK((c.on == std::vector<int>{60, 64}));
        CHECK(p.show({{60, LightHand::Right}, {64, LightHand::Right}}).empty());
        c = p.show({{64, LightHand::Right}, {67, LightHand::Right}});
        CHECK((c.off == std::vector<int>{60}) && (c.on == std::vector<int>{67}));
        auto off = p.clear();
        CHECK(off.off.size() == 2 && !p.anyLit());
        CHECK(p.clear().empty());
        p.setActiveHand(LightHand::Left);
        c = p.show({{60, LightHand::Right}, {48, LightHand::Left}});
        CHECK((c.on == std::vector<int>{48}));
        p.clear();
        p.setActiveHand(LightHand::Both);
        c = p.show({{60, LightHand::Right}, {60, LightHand::Left}});
        CHECK(c.on.size() == 1);
    }

    std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
