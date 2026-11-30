/*!
    @file           CourseRules.h

    @brief          Scoring, stars, tempo, help levels, track switching, item statistics, Leitner
                    boxes, remedy planning and warm-up rules of the learning route.

    C++ mirror of tools/pbtool/pbtool/rules.py; both implement docs/leerschema.md. The same
    expected values are asserted in tools/pbtool/tests/test_rules.py and tests/tst_courserules.cpp.
    No Qt and no I/O here, so the rules are deterministic and easy to test.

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

#ifndef COURSERULES_H
#define COURSERULES_H

#include <array>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace pbcourse {

// ---------------------------------------------------------------- stars and thresholds

/// Score in percent -> 0..3 stars (95 / 80 / 60).
int stars(double score);
/// An exercise counts as passed from 80 percent.
bool passed(double score);

// ---------------------------------------------------------------- tempo

/// Start tempo per phase (0..7); the supported track starts 15 BPM lower.
int startTempo(int phase, bool supported = false);
/// +5 BPM after two results >= 90, -10 BPM after a result < 60 (limits 30..200).
int nextTempo(int tempo, const std::vector<double>& recentScores);
/// 50, 60, 70, 85 and 100 percent of the target tempo ("tempotrap").
std::array<int, 5> tempoLadder(int targetBpm);

// ---------------------------------------------------------------- help levels (0..3)

enum class KeyLightHelp { None, Next, All };
enum class EchoHelp { Never, OnRequest, Always };
enum class HandHint { OnRequest, AtStart, AtStartAndOnError };

struct HelpLevel
{
    bool fingerNumbers;
    KeyLightHelp keyLight;
    bool noteNames;
    bool colorCode;
    EchoHelp echo;
    double tempoFactor;
    HandHint handHint;
};

const HelpLevel& helpLevel(int level);
/// Fade the help: two results >= 85 -> one lower; one result < 60 -> one higher.
int nextHelpLevel(int level, const std::vector<double>& scores);

// ---------------------------------------------------------------- track switching

enum class Track { Fast, Supported };
enum class SwitchReason { None, UserMore, UserDone, TwoBelow70, Remedies, TestBelow60, TwoGoodLevels };

struct SublevelState
{
    Track track = Track::Fast;
    std::vector<double> scores;       ///< exercise scores in this sublevel, newest last
    int remedies = 0;                 ///< remedy exercises needed in this sublevel
    int attempts = 0;
    bool hasLevelTest = false;
    double levelTestScore = 0;        ///< only valid if hasLevelTest
    int goodLevelsInSupported = 0;    ///< consecutive good levels on the supported track
};

enum class UserChoice { None, MoreExercise, ImDone };

std::pair<Track, SwitchReason> switchTrack(const SublevelState& state, UserChoice choice = UserChoice::None);
/// Three results in a row >= 90: optional supported exercises are skipped.
bool skipOptionalExercises(const std::vector<double>& scores);
/// After five failed attempts the program offers to skip the sublevel and come back later.
bool offerSkipSublevel(int failedAttempts);

// ---------------------------------------------------------------- note scoring

struct Weights { double note, timing, duration, velocity, performance; };
Weights weights(int phase, bool waitMode);
double timingScore(double deltaMs);
double durationScore(double expectedMs, double actualMs);
bool hesitation(double timeToNoteMs, double expectedMs);
double noteScore(bool correct, double deltaMs, double expectedDurMs, double actualDurMs, int phase,
                 bool waitMode = false, double velocity = 1.0, double performance = 1.0);
/// A chord is "loose" when its notes sound more than `toleranceMs` apart.
bool chordLoose(const std::vector<double>& onsetsMs, double toleranceMs = 50);
bool handsInSync(double leftMs, double rightMs, double toleranceMs = 60);

// ---------------------------------------------------------------- item statistics

struct ItemStat
{
    int attempts = 0;
    int errors = 0;
    double emaError = 0.0;
    double emaTiming = 1.0;
    double emaHesitation = 0.0;
    int box = 1;

    /// Newer observations weigh more (exponential moving average over about 20 attempts).
    void update(bool error, double timing, bool hesitated);
};

double emaAlpha(int window = 20);
/// 0.5 x error rate + 0.3 x (1 - timing score) + 0.2 x hesitation rate.
double difficulty(const ItemStat& s);
bool isDifficult(const ItemStat& s);      ///< >= 8 attempts and (errors > 25% or timing < 0.6)
bool isVeryDifficult(const ItemStat& s);  ///< >= 8 attempts and errors > 40%

// ---------------------------------------------------------------- Leitner boxes

/// >= 85: one box up (max 5); < 60: back to box 1; otherwise unchanged.
int moveBox(int box, double remedyScore);
/// Days until the next review of a box (fast: 0,0,3,7,21; supported: 1,2,4,8,8).
int boxDays(int box, bool supported = false);

// ---------------------------------------------------------------- remedy planning

typedef std::pair<std::string, std::string> ItemKey;  ///< (type: noot/overgang/handeling/..., key)

/// Pick the weakest items after an exercise: at most `maxItems`, at most one "handeling".
/// Deterministic (ties broken by key).
std::vector<ItemKey> planRemedies(const std::map<ItemKey, ItemStat>& stats, int maxItems = 3,
                                  int minAttempts = 8, double minDifficulty = 0.25, int maxActions = 1);

// ---------------------------------------------------------------- warm-up with the previous level

enum class WarmupResult { Continue, ShortRemedy, RepeatPreviousLevel };
WarmupResult warmupDecision(double score);

enum class WarmupMode { None, Warmup, LevelTest };
struct WarmupPlan
{
    std::vector<int> levels;
    WarmupMode mode;
};
/// daysAway < 0 means "first start of this profile" (no warm-up).
WarmupPlan warmupLevels(int currentLevel, int daysAway);
/// At every start and after a pause of more than an hour; never on the first start.
bool needsWarmup(long long secondsSinceLastSession, bool firstStart);
constexpr int maxWarmupRounds() { return 2; }

// ---------------------------------------------------------------- streak

/// Consecutive practice days up to `today` (days since 1970-01-01). Two free days per week
/// do not break the streak; today is still open. A missed day never removes stars.
int streak(const std::vector<int>& practiceDays, int today, int freeDaysPerWeek = 2);

} // namespace pbcourse

#endif // COURSERULES_H
