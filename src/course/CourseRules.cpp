/*!
    @file           CourseRules.cpp

    @brief          See CourseRules.h

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application (GPL v3 or later, see CourseRules.h).
*/

#include "CourseRules.h"

#include <algorithm>
#include <cmath>
#include <set>

namespace pbcourse {

int stars(double score)
{
    if (score >= 95) return 3;
    if (score >= 80) return 2;
    if (score >= 60) return 1;
    return 0;
}

bool passed(double score) { return score >= 80; }

int startTempo(int phase, bool supported)
{
    static const int base[8] = {60, 60, 60, 66, 66, 66, 72, 72};
    phase = std::max(0, std::min(7, phase));
    return base[phase] - (supported ? 15 : 0);
}

int nextTempo(int tempo, const std::vector<double>& s)
{
    if (!s.empty() && s.back() < 60)
        tempo -= 10;
    else if (s.size() >= 2 && s[s.size() - 1] >= 90 && s[s.size() - 2] >= 90)
        tempo += 5;
    return std::max(30, std::min(200, tempo));
}

std::array<int, 5> tempoLadder(int targetBpm)
{
    static const double f[5] = {0.50, 0.60, 0.70, 0.85, 1.00};
    std::array<int, 5> out{};
    for (int i = 0; i < 5; ++i)
        out[i] = std::max(20, static_cast<int>(std::floor(targetBpm * f[i] + 0.5)));
    return out;
}

const HelpLevel& helpLevel(int level)
{
    static const HelpLevel table[4] = {
        {false, KeyLightHelp::None, false, false, EchoHelp::Never,     1.00, HandHint::OnRequest},
        {true,  KeyLightHelp::Next, false, false, EchoHelp::Never,     1.00, HandHint::AtStart},
        {true,  KeyLightHelp::All,  true,  true,  EchoHelp::OnRequest, 0.85, HandHint::AtStart},
        {true,  KeyLightHelp::All,  true,  true,  EchoHelp::Always,    0.70, HandHint::AtStartAndOnError},
    };
    return table[std::max(0, std::min(3, level))];
}

int nextHelpLevel(int level, const std::vector<double>& s)
{
    if (!s.empty() && s.back() < 60)
        return std::min(3, level + 1);
    if (s.size() >= 2 && s[s.size() - 1] >= 85 && s[s.size() - 2] >= 85)
        return std::max(0, level - 1);
    return level;
}

std::pair<Track, SwitchReason> switchTrack(const SublevelState& st, UserChoice choice)
{
    if (choice == UserChoice::MoreExercise)
        return {Track::Supported, SwitchReason::UserMore};
    if (choice == UserChoice::ImDone)
        return {Track::Fast, SwitchReason::UserDone};
    const std::vector<double>& s = st.scores;
    if (st.hasLevelTest && st.levelTestScore < 60)
        return {Track::Supported, SwitchReason::TestBelow60};
    if (s.size() >= 2 && s[s.size() - 1] < 70 && s[s.size() - 2] < 70)
        return {Track::Supported, SwitchReason::TwoBelow70};
    if (st.remedies > 1)
        return {Track::Supported, SwitchReason::Remedies};
    if (st.track == Track::Supported && st.goodLevelsInSupported >= 2)
        return {Track::Fast, SwitchReason::TwoGoodLevels};
    return {st.track, SwitchReason::None};
}

bool skipOptionalExercises(const std::vector<double>& s)
{
    if (s.size() < 3) return false;
    for (size_t i = s.size() - 3; i < s.size(); ++i)
        if (s[i] < 90) return false;
    return true;
}

bool offerSkipSublevel(int failedAttempts) { return failedAttempts >= 5; }

Weights weights(int phase, bool waitMode)
{
    Weights w;
    if (phase <= 2)      w = {0.60, 0.30, 0.10, 0.0, 0.0};
    else if (phase <= 6) w = {0.50, 0.25, 0.15, 0.10, 0.0};
    else                 w = {0.40, 0.25, 0.15, 0.0, 0.20};
    if (waitMode) {
        w.note += w.timing;
        w.timing = 0.0;
    }
    return w;
}

double timingScore(double deltaMs)
{
    double d = std::fabs(deltaMs);
    if (d <= 80) return 1.0;
    if (d <= 150) return 0.75;
    if (d <= 250) return 0.5;
    return 0.0;
}

double durationScore(double expectedMs, double actualMs)
{
    if (expectedMs <= 0) return 1.0;
    double err = std::fabs(actualMs - expectedMs) / expectedMs;
    if (err <= 0.25) return 1.0;
    if (err <= 0.50) return 0.5;
    return 0.0;
}

bool hesitation(double timeToNoteMs, double expectedMs)
{
    return expectedMs > 0 && timeToNoteMs > 2 * expectedMs;
}

double noteScore(bool correct, double deltaMs, double expectedDurMs, double actualDurMs, int phase,
                 bool waitMode, double velocity, double performance)
{
    Weights w = weights(phase, waitMode);
    double total = w.note * (correct ? 1.0 : 0.0);
    if (correct) {
        total += w.timing * timingScore(deltaMs);
        total += w.duration * durationScore(expectedDurMs, actualDurMs);
        total += w.velocity * velocity;
        total += w.performance * performance;
    }
    return total;
}

bool chordLoose(const std::vector<double>& onsets, double tol)
{
    if (onsets.empty()) return false;
    auto mm = std::minmax_element(onsets.begin(), onsets.end());
    return (*mm.second - *mm.first) > tol;
}

bool handsInSync(double l, double r, double tol) { return std::fabs(l - r) <= tol; }

double emaAlpha(int window) { return 2.0 / (window + 1); }

void ItemStat::update(bool error, double timing, bool hesitated)
{
    const double a = emaAlpha();
    if (attempts == 0) {
        emaError = error ? 1.0 : 0.0;
        emaTiming = timing;
        emaHesitation = hesitated ? 1.0 : 0.0;
    } else {
        emaError += a * ((error ? 1.0 : 0.0) - emaError);
        emaTiming += a * (timing - emaTiming);
        emaHesitation += a * ((hesitated ? 1.0 : 0.0) - emaHesitation);
    }
    ++attempts;
    if (error) ++errors;
}

double difficulty(const ItemStat& s)
{
    return 0.5 * s.emaError + 0.3 * (1.0 - s.emaTiming) + 0.2 * s.emaHesitation;
}

bool isDifficult(const ItemStat& s) { return s.attempts >= 8 && (s.emaError > 0.25 || s.emaTiming < 0.6); }
bool isVeryDifficult(const ItemStat& s) { return s.attempts >= 8 && s.emaError > 0.40; }

int moveBox(int box, double remedyScore)
{
    if (remedyScore >= 85) return std::min(5, box + 1);
    if (remedyScore < 60) return 1;
    return box;
}

int boxDays(int box, bool supported)
{
    static const int fast[6] = {0, 0, 0, 3, 7, 21};
    static const int supp[6] = {0, 1, 2, 4, 8, 8};
    box = std::max(1, std::min(5, box));
    return supported ? supp[box] : fast[box];
}

std::vector<ItemKey> planRemedies(const std::map<ItemKey, ItemStat>& stats, int maxItems, int minAttempts,
                                  double minDifficulty, int maxActions)
{
    std::vector<std::pair<const ItemKey*, const ItemStat*>> ranked;
    for (const auto& kv : stats)
        ranked.emplace_back(&kv.first, &kv.second);
    std::stable_sort(ranked.begin(), ranked.end(), [](const auto& a, const auto& b) {
        double da = difficulty(*a.second), db = difficulty(*b.second);
        if (da != db) return da > db;
        return *a.first < *b.first;
    });
    std::vector<ItemKey> chosen;
    int actions = 0;
    for (const auto& r : ranked) {
        const ItemStat& st = *r.second;
        // The document selects on difficulty > 0.25 but defines "moeilijk" as > 25 percent errors;
        // an item is chosen when it is difficult OR its score exceeds the threshold (see rules.py).
        if (st.attempts < minAttempts || !(isDifficult(st) || difficulty(st) > minDifficulty))
            continue;
        if (r.first->first == "handeling") {
            if (actions >= maxActions) continue;
            ++actions;
        }
        chosen.push_back(*r.first);
        if (static_cast<int>(chosen.size()) == maxItems) break;
    }
    return chosen;
}

WarmupResult warmupDecision(double score)
{
    if (score >= 80) return WarmupResult::Continue;
    if (score >= 60) return WarmupResult::ShortRemedy;
    return WarmupResult::RepeatPreviousLevel;
}

WarmupPlan warmupLevels(int currentLevel, int daysAway)
{
    WarmupPlan plan{{}, WarmupMode::None};
    if (daysAway < 0)
        return plan;
    auto add = [&](int lv) { if (lv >= 1) plan.levels.push_back(lv); };
    if (daysAway > 30) {
        add(currentLevel - 1); add(currentLevel - 2);
        plan.mode = WarmupMode::LevelTest;
    } else if (daysAway > 7) {
        add(currentLevel - 1); add(currentLevel - 2);
        plan.mode = WarmupMode::Warmup;
    } else {
        add(currentLevel - 1);
        plan.mode = WarmupMode::Warmup;
    }
    return plan;
}

bool needsWarmup(long long secondsSinceLastSession, bool firstStart)
{
    if (firstStart || secondsSinceLastSession < 0)
        return false;
    return secondsSinceLastSession > 3600;
}

int streak(const std::vector<int>& practiceDays, int today, int freeDaysPerWeek)
{
    std::set<int> days;
    for (int d : practiceDays)
        if (d <= today) days.insert(d);
    if (days.empty()) return 0;
    const int oldest = *days.begin();
    int count = 0;
    std::map<int, int> freeUsed;
    for (int cursor = today; cursor >= oldest; --cursor) {
        if (days.count(cursor)) {
            ++count;
        } else if (cursor != today) {
            const int week = (cursor + 3) / 7;  // day 0 (1970-01-01) is a Thursday; weeks start on Monday
            if (freeUsed[week] >= freeDaysPerWeek) break;
            ++freeUsed[week];
        }
    }
    return count;
}

} // namespace pbcourse
