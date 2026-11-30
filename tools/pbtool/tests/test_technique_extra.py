import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))

from pbtool import curriculum as C
from pbtool import midi as M
from pbtool import notes as N
from pbtool import technique as T

PIECES = {p["song"]: p for p in T.pieces()}


def pitches(part):
    return [p for p, _b, _f in part if p is not None]


class EarlyLevelsTest(unittest.TestCase):
    def test_g_position_and_change(self):
        p = PIECES["positiewissel-c-naar-g"]
        notes = p["parts"][0]["notes"]
        self.assertEqual(p["time"], (3, 4))
        self.assertEqual([n[2] for n in notes[:6]], [1, 2, 3, 1, 2, 3])   # thumb on C, then thumb on G
        self.assertEqual(pitches(notes)[:6], [60, 62, 64, 67, 69, 71])

    def test_low_g_uses_thumb_and_finger_four(self):
        notes = PIECES["positiewissel-lage-g"]["parts"][0]["notes"]
        self.assertEqual([(n[0], n[2]) for n in notes[4:8]], [(55, 1), (60, 4), (55, 1), (60, 4)])

    def test_left_hand_minis_only_use_known_notes(self):
        known = {18: {55, 53}, 19: {55, 53, 52}, 20: {55, 53, 52, 50}}
        for song, level in (("mini-stukje-g-f", 18), ("mini-stukje-g-f-e", 19), ("mini-stukje-g-f-e-d", 20)):
            self.assertTrue(set(pitches(PIECES[song]["parts"][0]["notes"])) <= known[level], song)


class AdvancedLevelsTest(unittest.TestCase):
    def test_pedal_events_are_in_the_midi_file(self):
        p = PIECES["pedaal-akkoordwissel"]
        tracks = [dict(notes=part["notes"], channel=i, pedal=part.get("pedal")) for i, part in enumerate(p["parts"])]
        parsed = M.read_midi(M.build_midi_tracks(tracks))
        downs = [t for t, v in parsed["pedal"] if v == 127]
        ups = [t for t, v in parsed["pedal"] if v == 0]
        self.assertEqual(len(downs), 4)
        self.assertEqual(len(ups), 4)
        # the pedal goes down just after each chord (not before) and up again before the next chord
        for i, (d, u) in enumerate(zip(downs, ups)):
            self.assertGreater(d, i * 4 * 480)
            self.assertLess(u, (i + 1) * 4 * 480)

    def test_articulation_lengths(self):
        notes = PIECES["legato-portato-staccato"]["parts"][0]["notes"]
        sounding = [n for n in notes if n[0] is not None]
        self.assertAlmostEqual(sounding[0][1], 1.0)          # legato
        self.assertAlmostEqual(sounding[8][1], 0.75)         # portato
        self.assertAlmostEqual(sounding[16][1], 0.4)         # staccato: under half of its nominal duration

    def test_swing_and_dotted_values(self):
        swing = [n[1] for n in PIECES["swing-achtsten"]["parts"][0]["notes"]]
        self.assertAlmostEqual(swing[0] + swing[1], 1.0)
        self.assertAlmostEqual(swing[0], 2 / 3)
        dotted = [n[1] for n in PIECES["punt-achtste-zestiende"]["parts"][0]["notes"]]
        self.assertEqual(dotted[:2], [0.75, 0.25])

    def test_six_eight_has_two_dotted_quarters_per_bar_of_beats(self):
        p = PIECES["zes-achtste-maat"]
        self.assertEqual(p["time"], (6, 8))
        self.assertAlmostEqual(sum(n[1] for n in p["parts"][0]["notes"]) % 3.0, 0.0)

    def test_triplets_fill_the_beat(self):
        notes = PIECES["triolen"]["parts"][0]["notes"]
        self.assertAlmostEqual(sum(n[1] for n in notes[:3]), 1.0)

    def test_seventh_chords_from_the_document(self):
        rh = PIECES["septiemakkoorden"]["parts"][0]["notes"]
        self.assertEqual(rh[0][0], [60, 64, 67, 71])
        self.assertEqual(rh[0][2], [1, 2, 3, 5])
        self.assertEqual(rh[2][0], [67, 71, 74, 77])
        self.assertEqual(rh[2][2], [1, 2, 4, 5])
        lh = PIECES["septiemakkoorden"]["parts"][1]["notes"]
        self.assertEqual(lh[0][2], [5, 3, 2, 1])

    def test_blues_scheme_and_walking_bass(self):
        lh = PIECES["blues-in-c"]["parts"][1]["notes"]
        self.assertEqual(len(lh), 48)                         # 12 bars of quarter notes
        self.assertEqual(pitches(lh)[:4], [48, 52, 55, 57])           # C3 E3 G3 A3: start of the document pattern
        roots = [lh[i * 4][0] for i in range(12)]
        names = [N.name(r)[0] for r in roots]
        self.assertEqual(names, list("CCCCFFCCGFCG"))         # I I I I | IV IV I I | V IV I V

    def test_sight_reading_is_deterministic_and_uses_known_notes(self):
        for i in (1, 2, 3):
            rh = pitches(PIECES["blad-lezen-%d" % i]["parts"][0]["notes"])
            self.assertTrue(set(rh) <= {60, 62, 64, 65, 67, 69})
            self.assertEqual(rh[0], 60)
            self.assertEqual(rh[-1], 60)
        self.assertNotEqual(pitches(PIECES["blad-lezen-1"]["parts"][0]["notes"]),
                            pitches(PIECES["blad-lezen-2"]["parts"][0]["notes"]))

    def test_octaves(self):
        rh = PIECES["octaven-en-sprongen"]["parts"][0]["notes"]
        self.assertEqual(rh[0][0], [60, 72])
        self.assertEqual(rh[0][2], [1, 5])


class CoverageTest(unittest.TestCase):
    def test_every_level_now_has_material(self):
        cur = C.build_curriculum()
        for lv in cur["levels"]:
            if int(lv["fase"]) == 0:
                continue
            self.assertTrue(lv["liedjes"], "level %s has no material" % lv["id"])
            self.assertEqual(lv["inhoud_status"], "volledig", lv["id"])
        for lv in cur["levels"]:
            for sid in lv["liedjes"]:
                song = [s for s in cur["liedjes"] if s["id"] == sid][0]
                self.assertTrue(song["versies"], sid)

    def test_each_level_has_a_version_for_its_hand(self):
        cur = C.build_curriculum()
        songs = {s["id"]: s for s in cur["liedjes"]}
        for lv in cur["levels"]:
            if int(lv["fase"]) == 0:
                continue
            ok = any(v["hand"] == lv["hand"] and v["level"] <= int(lv["id"]) for sid in lv["liedjes"]
                     for v in songs[sid]["versies"])
            self.assertTrue(ok, "level %s (%s) has no playable version" % (lv["id"], lv["hand"]))


if __name__ == "__main__":
    unittest.main()
