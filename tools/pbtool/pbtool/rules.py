"""Scoring, stars, tempo, help levels, track switching, item statistics, Leitner boxes,
remedy planning and warm-up rules from docs/leerschema.md.

Pure functions, no I/O. The C++ implementation (src/course) mirrors these and the
JSON test vectors in tools/pbtool/tests produce the same values on both sides.
"""
from dataclasses import dataclass, field
from datetime import date, timedelta

# ---------------------------------------------------------------- stars / thresholds

def stars(score):
    """Score in percent -> 0..3 stars (95 / 80 / 60)."""
    if score >= 95:
        return 3
    if score >= 80:
        return 2
    if score >= 60:
        return 1
    return 0


def passed(score):
    """An exercise counts as passed from 80 percent."""
    return score >= 80


def level_passed(score):
    return score >= 80


# ---------------------------------------------------------------- tempo

START_TEMPO = {0: 60, 1: 60, 2: 60, 3: 66, 4: 66, 5: 66, 6: 72, 7: 72}
SUPPORT_TEMPO_REDUCTION = (10, 15)  # BPM lower on the supported track


def start_tempo(phase, supported=False):
    base = START_TEMPO[phase]
    return base - (SUPPORT_TEMPO_REDUCTION[1] if supported else 0)


def next_tempo(tempo, recent_scores, min_tempo=30, max_tempo=200):
    """Tempo adaptation after an exercise.

    - two exercises in a row with >= 90 percent: +5 BPM
    - an exercise below 60 percent: -10 BPM
    recent_scores: scores of the exercises so far, newest last.
    """
    if recent_scores and recent_scores[-1] < 60:
        tempo -= 10
    elif len(recent_scores) >= 2 and recent_scores[-1] >= 90 and recent_scores[-2] >= 90:
        tempo += 5
    return max(min_tempo, min(max_tempo, tempo))


TEMPO_LADDER = (0.50, 0.60, 0.70, 0.85, 1.00)


def tempo_ladder(target_bpm):
    """Tempo steps (50, 60, 70, 85, 100 percent) for the 'tempotrap'."""
    return [max(20, int(target_bpm * f + 0.5)) for f in TEMPO_LADDER]  # half up, same as the C++ code


# ---------------------------------------------------------------- help levels

HELP_TABLE = {
    0: dict(staff=True, finger_numbers=False, key_light="none", note_names=False, color_code=False,
            echo="never", tempo=1.00, hand_hint="on_request"),
    1: dict(staff=True, finger_numbers=True, key_light="next", note_names=False, color_code=False,
            echo="never", tempo=1.00, hand_hint="at_start"),
    2: dict(staff=True, finger_numbers=True, key_light="all", note_names=True, color_code=True,
            echo="on_request", tempo=0.85, hand_hint="at_start"),
    3: dict(staff=True, finger_numbers=True, key_light="all", note_names=True, color_code=True,
            echo="always", tempo=0.70, hand_hint="at_start_and_on_error"),
}
# Table in the document says level 0 shows "Nee" for the key light, level 1 only the next note.


def next_help_level(level, scores):
    """Fade the help: two exercises in a row >= 85 -> one lower; one below 60 -> one higher."""
    if scores and scores[-1] < 60:
        return min(3, level + 1)
    if len(scores) >= 2 and scores[-1] >= 85 and scores[-2] >= 85:
        return max(0, level - 1)
    return level


# ---------------------------------------------------------------- track switching

FAST, SUPPORTED = "snel", "ondersteund"


@dataclass
class SublevelState:
    track: str = FAST
    scores: list = field(default_factory=list)      # exercise scores in this sublevel, newest last
    remedies: int = 0                                # remedy exercises needed in this sublevel
    attempts: int = 0
    level_test_score: float = None                   # set for sublevel C
    good_levels_in_supported: int = 0                # consecutive good levels on the supported track


def switch_track(state, user_choice=None):
    """Apply the switching rules; returns (new_track, reason_code).

    reason codes are stable identifiers used by tests and the UI:
    user_more, user_done, two_below_70, remedies, test_below_60, two_good_levels, none
    """
    if user_choice == "meer_oefenen":
        return SUPPORTED, "user_more"
    if user_choice == "ik_ben_klaar":
        return FAST, "user_done"
    s = state.scores
    if state.level_test_score is not None and state.level_test_score < 60:
        return SUPPORTED, "test_below_60"
    if len(s) >= 2 and s[-1] < 70 and s[-2] < 70:
        return SUPPORTED, "two_below_70"
    if state.remedies > 1:
        return SUPPORTED, "remedies"
    if state.track == SUPPORTED and state.good_levels_in_supported >= 2:
        return FAST, "two_good_levels"
    return state.track, "none"


def skip_optional_exercises(scores):
    """Three consecutive exercises >= 90 percent: optional supported exercises are skipped."""
    return len(scores) >= 3 and all(x >= 90 for x in scores[-3:])


def offer_skip_sublevel(failed_attempts):
    """After five failed attempts the program offers to skip the sublevel and come back later."""
    return failed_attempts >= 5


# ---------------------------------------------------------------- scoring weights

def weights(phase, wait_mode=False):
    """Weights (note, timing, duration, velocity, performance) per phase.

    In wait mode timing does not count: its weight moves to the correct-note weight.
    """
    if phase <= 2:
        w = dict(note=0.60, timing=0.30, duration=0.10, velocity=0.0, performance=0.0)
    elif phase <= 6:
        w = dict(note=0.50, timing=0.25, duration=0.15, velocity=0.10, performance=0.0)
    else:
        w = dict(note=0.40, timing=0.25, duration=0.15, velocity=0.0, performance=0.20)
    if wait_mode:
        w["note"] += w["timing"]
        w["timing"] = 0.0
    return w


def timing_score(delta_ms):
    d = abs(delta_ms)
    if d <= 80:
        return 1.0
    if d <= 150:
        return 0.75
    if d <= 250:
        return 0.5
    return 0.0


def duration_score(expected_ms, actual_ms):
    if expected_ms <= 0:
        return 1.0
    err = abs(actual_ms - expected_ms) / expected_ms
    if err <= 0.25:
        return 1.0
    if err <= 0.50:
        return 0.5
    return 0.0


def hesitation(time_to_note_ms, expected_ms):
    """In wait mode: more than twice the expected time counts as hesitation."""
    return expected_ms > 0 and time_to_note_ms > 2 * expected_ms


def note_score(correct, delta_ms, expected_dur_ms, actual_dur_ms, phase,
               wait_mode=False, velocity=1.0, performance=1.0):
    """Weighted score of one note in 0..1."""
    w = weights(phase, wait_mode)
    total = (w["note"] * (1.0 if correct else 0.0)
             + w["timing"] * (timing_score(delta_ms) if correct else 0.0)
             + w["duration"] * (duration_score(expected_dur_ms, actual_dur_ms) if correct else 0.0)
             + w["velocity"] * (velocity if correct else 0.0)
             + w["performance"] * (performance if correct else 0.0))
    return total


def chord_loose(onsets_ms, tolerance_ms=50):
    """A chord is 'loose' when its notes sound more than 50 ms apart."""
    return (max(onsets_ms) - min(onsets_ms)) > tolerance_ms if onsets_ms else False


def hands_in_sync(left_ms, right_ms, tolerance_ms=60):
    return abs(left_ms - right_ms) <= tolerance_ms


def velocity_zone(velocity, p_max=50, mf_max=85):
    """p / mf / f by velocity (document defaults, adjustable per keyboard)."""
    if velocity < p_max:
        return "p"
    if velocity <= mf_max:
        return "mf"
    return "f"


# ---------------------------------------------------------------- item statistics

EMA_WINDOW = 20


def ema_alpha(window=EMA_WINDOW):
    return 2.0 / (window + 1)


@dataclass
class ItemStat:
    attempts: int = 0
    errors: int = 0
    ema_error: float = 0.0
    ema_timing: float = 1.0
    ema_hesitation: float = 0.0
    box: int = 1
    next_review: str = None

    def update(self, error, timing, hesitated):
        """Update with one observation (error 0/1, timing 0..1, hesitated bool).

        Newer observations weigh more (exponential moving average over ~20 attempts).
        """
        a = ema_alpha()
        if self.attempts == 0:
            self.ema_error, self.ema_timing, self.ema_hesitation = float(error), float(timing), float(hesitated)
        else:
            self.ema_error += a * (float(error) - self.ema_error)
            self.ema_timing += a * (float(timing) - self.ema_timing)
            self.ema_hesitation += a * (float(hesitated) - self.ema_hesitation)
        self.attempts += 1
        self.errors += int(error)


def difficulty(stat):
    """0.5 x error rate + 0.3 x (1 - timing score) + 0.2 x hesitation rate."""
    return 0.5 * stat.ema_error + 0.3 * (1.0 - stat.ema_timing) + 0.2 * stat.ema_hesitation


def is_difficult(stat):
    return stat.attempts >= 8 and (stat.ema_error > 0.25 or stat.ema_timing < 0.6)


def is_very_difficult(stat):
    return stat.attempts >= 8 and stat.ema_error > 0.40


# ---------------------------------------------------------------- Leitner boxes

# box -> days until next review; box 1 = next exercise, box 2 = next session
BOX_DAYS_FAST = {1: 0, 2: 0, 3: 3, 4: 7, 5: 21}
# The supported track uses boxes 1, 2, 4 and 8 days (document: "Dozen 1, 2, 4 en 8 dagen").
BOX_DAYS_SUPPORTED = {1: 1, 2: 2, 3: 4, 4: 8, 5: 8}
BOX_LABEL = {1: "volgende oefening", 2: "volgende sessie", 3: "na 3 dagen", 4: "na 7 dagen", 5: "na 21 dagen"}


def move_box(box, remedy_score):
    """>= 85 percent: up one box; < 60 percent: back to box 1; otherwise unchanged."""
    if remedy_score >= 85:
        return min(5, box + 1)
    if remedy_score < 60:
        return 1
    return box


def due_date(box, today, supported=False):
    days = (BOX_DAYS_SUPPORTED if supported else BOX_DAYS_FAST)[box]
    return today + timedelta(days=days)


# ---------------------------------------------------------------- remedy planning

def plan_remedies(stats, max_items=3, min_attempts=8, min_difficulty=0.25, max_actions=1):
    """Pick the weakest items after an exercise.

    stats: dict {(item_type, key): ItemStat}. At most `max_actions` items of type
    'handeling' (action) are chosen. Returns a list of keys, hardest first.
    Deterministic: ties are broken by the key.

    The document's pseudocode selects on difficulty > 0.25, but its own example (F4 with 45 percent
    errors scores only 0.225) and the 'moeilijk' definition (more than 25 percent errors) disagree;
    an item is selected when it is 'moeilijk' OR its difficulty exceeds the threshold.
    """
    ranked = sorted(stats.items(), key=lambda kv: (-difficulty(kv[1]), kv[0]))
    chosen, actions = [], 0
    for key, st in ranked:
        if st.attempts < min_attempts or not (is_difficult(st) or difficulty(st) > min_difficulty):
            continue
        if key[0] == "handeling":
            if actions >= max_actions:
                continue
            actions += 1
        chosen.append(key)
        if len(chosen) == max_items:
            break
    return chosen


def remedy_steps(item_key, repetitions=8, bars_transition=2, bars_embedded=4, min_occurrences=3):
    """The four-step remedy for one weak item (all shorter than 3 minutes in total)."""
    return [
        {"stap": "isolatie", "item": item_key, "herhalingen": repetitions, "modus": "wacht"},
        {"stap": "overgang", "item": item_key, "maten": bars_transition, "vorm": "ping-pong"},
        {"stap": "ingebed", "item": item_key, "maten": bars_embedded, "minimum_voorkomen": min_occurrences},
        {"stap": "terug_in_lied", "item": item_key},
    ]


def insert_remedies(session, remedy_exercises, after_index, max_in_row=2):
    """Insert remedy exercises after position `after_index`, never more than two in a row."""
    out = list(session[:after_index + 1])
    out.extend(remedy_exercises[:max_in_row])
    out.extend(session[after_index + 1:])
    return out


def remedy_failed_three_times(failures):
    """After three failed remedies: tempo -15 BPM, show the hand hint again, offer a refresher."""
    return failures >= 3


# ---------------------------------------------------------------- warm-up (previous level)

def warmup_decision(score):
    """Result of the warm-up with the previous level."""
    if score >= 80:
        return "verder"
    if score >= 60:
        return "korte_remedie"
    return "vorig_level_herhalen"


def warmup_levels(current_level, days_away):
    """Which earlier levels the warm-up draws from.

    first start -> none; >30 days -> a short level test over the last two levels;
    >7 days -> n-1 and n-2; otherwise n-1.
    Returns (levels, mode) with mode 'opwarming' or 'leveltest'.
    """
    if days_away is None:  # first start of a profile
        return [], "geen"
    if days_away > 30:
        return [lv for lv in (current_level - 1, current_level - 2) if lv >= 1], "leveltest"
    if days_away > 7:
        return [lv for lv in (current_level - 1, current_level - 2) if lv >= 1], "opwarming"
    return [lv for lv in (current_level - 1,) if lv >= 1], "opwarming"


def needs_warmup(last_session_end, now, first_start=False):
    """At every start and after a pause of more than an hour. Not on the first start."""
    if first_start or last_session_end is None:
        return False
    return (now - last_session_end) > timedelta(hours=1)


def max_warmup_rounds():
    return 2


# ---------------------------------------------------------------- streak / daily goal

def streak(practice_days, today, free_days_per_week=2):
    """Number of practice days in the current streak.

    Two free days per (ISO) week do not break the streak; a missed day never removes
    stars. Today is still open: if not practised yet it neither counts nor breaks.
    """
    days = {d for d in practice_days if d <= today}
    if not days:
        return 0
    oldest = min(days)
    count, free_used = 0, {}
    cursor = today
    while cursor >= oldest:
        if cursor in days:
            count += 1
        elif cursor != today:
            week = cursor.isocalendar()[:2]
            if free_used.get(week, 0) >= free_days_per_week:
                break
            free_used[week] = free_used.get(week, 0) + 1
        cursor -= timedelta(days=1)
    return count


# ---------------------------------------------------------------- level / badge status

def sublevel_complete(stars_per_sublevel):
    """The level badge counts only when all three sublevel stars are earned."""
    return all(stars_per_sublevel.get(s, 0) >= 1 for s in "ABC")
