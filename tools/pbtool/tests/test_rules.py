import os
import sys
import unittest
from datetime import date, datetime, timedelta

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))

from pbtool import rules as R


class StarsTest(unittest.TestCase):
    def test_thresholds(self):
        self.assertEqual([R.stars(s) for s in (100, 95, 94.9, 80, 79.9, 60, 59.9, 0)], [3, 3, 2, 2, 1, 1, 0, 0])
        self.assertTrue(R.passed(80))
        self.assertFalse(R.passed(79))


class TempoTest(unittest.TestCase):
    def test_start_tempo(self):
        self.assertEqual(R.start_tempo(1), 60)
        self.assertEqual(R.start_tempo(4), 66)
        self.assertEqual(R.start_tempo(7), 72)
        self.assertEqual(R.start_tempo(1, supported=True), 45)

    def test_adaptation(self):
        self.assertEqual(R.next_tempo(60, [91, 92]), 65)
        self.assertEqual(R.next_tempo(60, [95]), 60)           # only one good result
        self.assertEqual(R.next_tempo(60, [70, 91]), 60)
        self.assertEqual(R.next_tempo(60, [90, 59]), 50)       # below 60 wins
        self.assertEqual(R.next_tempo(32, [10]), 30)           # lower bound

    def test_ladder(self):
        self.assertEqual(R.tempo_ladder(60), [30, 36, 42, 51, 60])
        self.assertEqual(R.tempo_ladder(100), [50, 60, 70, 85, 100])


class HelpTest(unittest.TestCase):
    def test_fading(self):
        self.assertEqual(R.next_help_level(2, [85, 90]), 1)
        self.assertEqual(R.next_help_level(2, [84, 90]), 2)
        self.assertEqual(R.next_help_level(2, [90, 59]), 3)
        self.assertEqual(R.next_help_level(0, [99, 99]), 0)
        self.assertEqual(R.next_help_level(3, [10]), 3)

    def test_table_matches_document(self):
        self.assertEqual(R.HELP_TABLE[2]["tempo"], 0.85)
        self.assertEqual(R.HELP_TABLE[3]["tempo"], 0.70)
        self.assertEqual(R.HELP_TABLE[1]["key_light"], "next")
        self.assertFalse(R.HELP_TABLE[0]["finger_numbers"])


class SwitchTest(unittest.TestCase):
    def test_each_rule(self):
        s = R.SublevelState(scores=[69, 65])
        self.assertEqual(R.switch_track(s), (R.SUPPORTED, "two_below_70"))
        s = R.SublevelState(scores=[69, 71])
        self.assertEqual(R.switch_track(s)[1], "none")
        s = R.SublevelState(remedies=2)
        self.assertEqual(R.switch_track(s), (R.SUPPORTED, "remedies"))
        s = R.SublevelState(remedies=1)
        self.assertEqual(R.switch_track(s)[1], "none")
        s = R.SublevelState(level_test_score=59)
        self.assertEqual(R.switch_track(s), (R.SUPPORTED, "test_below_60"))
        s = R.SublevelState(track=R.SUPPORTED, good_levels_in_supported=2)
        self.assertEqual(R.switch_track(s), (R.FAST, "two_good_levels"))
        s = R.SublevelState(track=R.SUPPORTED, good_levels_in_supported=1)
        self.assertEqual(R.switch_track(s)[0], R.SUPPORTED)

    def test_user_choice_always_wins(self):
        good = R.SublevelState(scores=[99, 99, 99])
        self.assertEqual(R.switch_track(good, "meer_oefenen"), (R.SUPPORTED, "user_more"))
        bad = R.SublevelState(scores=[10, 10])
        self.assertEqual(R.switch_track(bad, "ik_ben_klaar"), (R.FAST, "user_done"))

    def test_skip_optional_and_never_stuck(self):
        self.assertTrue(R.skip_optional_exercises([50, 90, 91, 95]))
        self.assertFalse(R.skip_optional_exercises([90, 91]))
        self.assertFalse(R.offer_skip_sublevel(4))
        self.assertTrue(R.offer_skip_sublevel(5))


class ScoringTest(unittest.TestCase):
    def test_timing_and_duration_bands(self):
        self.assertEqual([R.timing_score(d) for d in (0, 80, 81, 150, 151, 250, 251, -300)],
                         [1.0, 1.0, 0.75, 0.75, 0.5, 0.5, 0.0, 0.0])
        self.assertEqual([R.duration_score(1000, d) for d in (1000, 1250, 1251, 1500, 1501)],
                         [1.0, 1.0, 0.5, 0.5, 0.0])

    def test_weights_sum_to_one(self):
        for phase in range(8):
            for wait in (False, True):
                self.assertAlmostEqual(sum(R.weights(phase, wait).values()), 1.0)

    def test_wait_mode_drops_timing(self):
        w = R.weights(1, wait_mode=True)
        self.assertEqual(w["timing"], 0.0)
        self.assertAlmostEqual(w["note"], 0.9)

    def test_note_score(self):
        self.assertAlmostEqual(R.note_score(True, 0, 1000, 1000, 1), 1.0)
        self.assertAlmostEqual(R.note_score(False, 0, 1000, 1000, 1), 0.0)
        self.assertAlmostEqual(R.note_score(True, 200, 1000, 1000, 1), 0.6 + 0.3 * 0.5 + 0.1)

    def test_chords_and_hands(self):
        self.assertFalse(R.chord_loose([0, 30, 50]))
        self.assertTrue(R.chord_loose([0, 30, 51]))
        self.assertTrue(R.hands_in_sync(0, 60))
        self.assertFalse(R.hands_in_sync(0, 61))

    def test_velocity_zones(self):
        self.assertEqual([R.velocity_zone(v) for v in (10, 49, 50, 85, 86)], ["p", "p", "mf", "mf", "f"])


class ItemStatTest(unittest.TestCase):
    def test_first_update_and_ema(self):
        st = R.ItemStat()
        st.update(1, 0.5, True)
        self.assertEqual((st.ema_error, st.ema_timing, st.ema_hesitation), (1.0, 0.5, 1.0))
        st.update(0, 1.0, False)
        a = R.ema_alpha()
        self.assertAlmostEqual(st.ema_error, 1.0 - a)
        self.assertEqual(st.attempts, 2)
        self.assertEqual(st.errors, 1)

    def test_difficulty_formula(self):
        st = R.ItemStat(attempts=10, ema_error=0.4, ema_timing=0.5, ema_hesitation=0.2)
        self.assertAlmostEqual(R.difficulty(st), 0.5 * 0.4 + 0.3 * 0.5 + 0.2 * 0.2)

    def test_difficult_flags(self):
        self.assertFalse(R.is_difficult(R.ItemStat(attempts=7, ema_error=0.9)))
        self.assertTrue(R.is_difficult(R.ItemStat(attempts=8, ema_error=0.26)))
        self.assertTrue(R.is_difficult(R.ItemStat(attempts=8, ema_error=0.0, ema_timing=0.59)))
        self.assertFalse(R.is_very_difficult(R.ItemStat(attempts=8, ema_error=0.40)))
        self.assertTrue(R.is_very_difficult(R.ItemStat(attempts=8, ema_error=0.41)))

    def test_recent_attempts_weigh_more(self):
        st = R.ItemStat()
        for _ in range(20):
            st.update(1, 1.0, False)
        for _ in range(20):
            st.update(0, 1.0, False)
        self.assertLess(st.ema_error, 0.25)


class LeitnerTest(unittest.TestCase):
    def test_box_moves(self):
        self.assertEqual(R.move_box(2, 85), 3)
        self.assertEqual(R.move_box(5, 99), 5)
        self.assertEqual(R.move_box(3, 59), 1)
        self.assertEqual(R.move_box(3, 70), 3)

    def test_due_dates(self):
        d = date(2026, 11, 1)
        self.assertEqual(R.due_date(3, d), d + timedelta(days=3))
        self.assertEqual(R.due_date(4, d), d + timedelta(days=7))
        self.assertEqual(R.due_date(5, d), d + timedelta(days=21))
        self.assertEqual(R.due_date(4, d, supported=True), d + timedelta(days=8))
        self.assertEqual(R.due_date(1, d, supported=True), d + timedelta(days=1))


class RemedyTest(unittest.TestCase):
    def _stats(self):
        def s(err, n=10, timing=1.0):
            return R.ItemStat(attempts=n, ema_error=err, ema_timing=timing)
        return {("noot", "F4"): s(0.45), ("noot", "G4"): s(0.30), ("overgang", "E4-G4"): s(0.35),
                ("handeling", "positiewissel"): s(0.50), ("handeling", "rek"): s(0.48),
                ("noot", "C4"): s(0.01), ("noot", "D4"): s(0.9, n=3)}

    def test_selection_is_deterministic_and_limited(self):
        a = R.plan_remedies(self._stats())
        b = R.plan_remedies(dict(reversed(list(self._stats().items()))))
        self.assertEqual(a, b)
        self.assertEqual(len(a), 3)
        self.assertEqual(sum(1 for k in a if k[0] == "handeling"), 1)
        self.assertNotIn(("noot", "D4"), a)      # too few attempts
        self.assertNotIn(("noot", "C4"), a)      # not difficult

    def test_four_steps(self):
        steps = R.remedy_steps(("noot", "F4"))
        self.assertEqual([s["stap"] for s in steps], ["isolatie", "overgang", "ingebed", "terug_in_lied"])
        self.assertEqual(steps[0]["herhalingen"], 8)

    def test_insertion_never_more_than_two_in_a_row(self):
        out = R.insert_remedies(["a", "b", "c"], ["r1", "r2", "r3", "r4"], after_index=0)
        self.assertEqual(out, ["a", "r1", "r2", "b", "c"])
        self.assertTrue(R.remedy_failed_three_times(3))


class WarmupTest(unittest.TestCase):
    def test_decisions(self):
        self.assertEqual([R.warmup_decision(s) for s in (100, 80, 79, 60, 59)],
                         ["verder", "verder", "korte_remedie", "korte_remedie", "vorig_level_herhalen"])

    def test_absence(self):
        self.assertEqual(R.warmup_levels(10, None), ([], "geen"))
        self.assertEqual(R.warmup_levels(10, 2), ([9], "opwarming"))
        self.assertEqual(R.warmup_levels(10, 8), ([9, 8], "opwarming"))
        self.assertEqual(R.warmup_levels(10, 31), ([9, 8], "leveltest"))
        self.assertEqual(R.warmup_levels(1, 3), ([], "opwarming"))

    def test_when(self):
        now = datetime(2026, 11, 30, 12, 0)
        self.assertFalse(R.needs_warmup(None, now, first_start=True))
        self.assertFalse(R.needs_warmup(now - timedelta(minutes=30), now))
        self.assertTrue(R.needs_warmup(now - timedelta(hours=2), now))
        self.assertEqual(R.max_warmup_rounds(), 2)


class StreakTest(unittest.TestCase):
    def test_free_days(self):
        today = date(2026, 11, 30)  # Monday
        days = [today - timedelta(days=i) for i in (0, 1, 4, 5, 6)]
        self.assertEqual(R.streak(days, today), 5)

    def test_break_after_too_many_missed_days(self):
        today = date(2026, 11, 30)
        days = [today, today - timedelta(days=5)]
        self.assertEqual(R.streak(days, today), 1)

    def test_today_open(self):
        today = date(2026, 11, 30)
        self.assertEqual(R.streak([today - timedelta(days=1), today - timedelta(days=2)], today), 2)
        self.assertEqual(R.streak([], today), 0)

    def test_badge_needs_three_stars(self):
        self.assertTrue(R.sublevel_complete({"A": 1, "B": 2, "C": 3}))
        self.assertFalse(R.sublevel_complete({"A": 1, "B": 2}))


if __name__ == "__main__":
    unittest.main()
