import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))

from pbtool import midi as M
from pbtool import notes as N
from pbtool import songs as S
from pbtool import technique as T

PIECES = {(p["song"], p["label"]): p for p in T.pieces()}


def fingers(part):
    return [f for p, _b, f in part if p is not None]


def pitches(part):
    return [p for p, _b, _f in part if p is not None]


class ScalesTest(unittest.TestCase):
    def test_c_major_fingering_from_the_document(self):
        rh = PIECES[("toonladder-c-groot", "RH")]["parts"][0]["notes"]
        self.assertEqual(fingers(rh)[:8], [1, 2, 3, 1, 2, 3, 4, 5])
        self.assertEqual(fingers(rh)[8:], [4, 3, 2, 1, 3, 2, 1])     # descending: 5-4-3-2-1-3-2-1
        self.assertEqual(pitches(rh)[:8], [60, 62, 64, 65, 67, 69, 71, 72])
        lh = PIECES[("toonladder-c-groot", "LH")]["parts"][0]["notes"]
        self.assertEqual(fingers(lh)[:8], [5, 4, 3, 2, 1, 3, 2, 1])
        self.assertEqual(pitches(lh)[0], 48)

    def test_key_signatures(self):
        g = PIECES[("toonladder-g-groot", "beide")]["parts"][0]["notes"]
        self.assertIn(N.midi("F#5"), pitches(g))
        self.assertNotIn(N.midi("F5"), pitches(g))
        f = PIECES[("toonladder-f-groot", "beide")]["parts"][0]["notes"]
        self.assertIn(N.midi("Bb4"), pitches(f))
        self.assertEqual(fingers(f)[:8], [1, 2, 3, 4, 1, 2, 3, 4])
        bb = PIECES[("toonladder-bes-groot", "beide")]
        self.assertEqual(fingers(bb["parts"][0]["notes"])[:8], [4, 1, 2, 3, 1, 2, 3, 4])
        self.assertEqual(fingers(bb["parts"][1]["notes"])[:8], [3, 2, 1, 4, 3, 2, 1, 3])
        a_harm = pitches(PIECES[("toonladder-a-klein-harmonisch", "beide")]["parts"][0]["notes"])[:8]
        self.assertEqual(a_harm[6], N.midi("G#5"))

    def test_scales_have_the_right_step_pattern(self):
        for key, _title, root, steps, _rh, _lh in T.SCALES:
            piece = PIECES[("toonladder-" + key, "beide" if key != "c-groot" else "beide")]
            up = pitches(piece["parts"][0]["notes"])[:8]
            self.assertEqual([b - a for a, b in zip(up, up[1:])], list(steps), key)
            self.assertEqual(up[0], N.midi(root))

    def test_two_octaves(self):
        piece = PIECES[("toonladder-c-twee-octaven", "beide")]
        rh = piece["parts"][0]["notes"]
        self.assertEqual(fingers(rh)[:15], [1, 2, 3, 1, 2, 3, 4, 1, 2, 3, 1, 2, 3, 4, 5])
        self.assertEqual(pitches(rh)[14], 84)
        self.assertEqual(fingers(piece["parts"][1]["notes"])[:15], [5, 4, 3, 2, 1, 3, 2, 1, 4, 3, 2, 1, 3, 2, 1])

    def test_chromatic_thumb_on_white_and_three_on_black(self):
        rh = PIECES[("toonladder-chromatisch", "beide")]["parts"][0]["notes"]
        for p, _b, f in rh:
            if p is not None:
                self.assertEqual(f, 1 if N.is_white(p) else 3)


class ChordsTest(unittest.TestCase):
    def test_chord_tables_from_the_document(self):
        c = PIECES[("drieklank-c-groot", "beide")]["parts"]
        self.assertEqual(c[0]["notes"][0][0], [60, 64, 67])
        self.assertEqual(c[0]["notes"][0][2], [1, 3, 5])
        self.assertEqual(c[1]["notes"][0][0], [48, 52, 55])
        self.assertEqual(c[1]["notes"][0][2], [5, 3, 1])
        g7 = PIECES[("c-en-g7-wisselen", "beide")]["parts"][1]["notes"][1]
        self.assertEqual(g7[0], [43, 47, 50, 53])
        self.assertEqual(g7[2], [5, 4, 2, 1])

    def test_inversions(self):
        rh = PIECES[("omkeringen-c-f-g-c", "beide")]["parts"][0]["notes"]
        self.assertEqual([n[0] for n in rh], [[60, 64, 67], [60, 65, 69], [59, 62, 67], [60, 64, 67]])
        self.assertEqual([n[2] for n in rh], [[1, 3, 5], [1, 3, 5], [1, 2, 5], [1, 3, 5]])

    def test_minor_chords(self):
        rh = PIECES[("kleine-drieklanken", "beide")]["parts"][0]["notes"]
        self.assertEqual(rh[0][0], [69, 72, 76])     # A C E
        self.assertEqual(rh[1][0], [62, 65, 69])     # D F A

    def test_patterns(self):
        alberti = PIECES[("begeleiding-alberti", "beide")]["parts"][1]["notes"]
        self.assertEqual(pitches(alberti)[:4], [48, 55, 52, 55])
        self.assertEqual(fingers(alberti)[:4], [5, 1, 3, 1])
        self.assertAlmostEqual(alberti[0][1], 0.5)
        self.assertEqual(PIECES[("begeleiding-wals", "beide")]["time"], (3, 4))

    def test_chords_are_simultaneous_in_the_midi_file(self):
        piece = PIECES[("drieklank-c-groot", "beide")]
        tracks = [dict(notes=p["notes"], channel=i, name=p["hand"]) for i, p in enumerate(piece["parts"])]
        parsed = M.read_midi(M.build_midi_tracks(tracks))
        starts = {}
        for start, _d, pitch, _v, ch in parsed["notes"]:
            starts.setdefault((ch, start), []).append(pitch)
        self.assertEqual(sorted(starts[(0, 0)]), [60, 64, 67])
        self.assertEqual(sorted(starts[(1, 0)]), [48, 52, 55])


class TwoHandsTest(unittest.TestCase):
    def test_canon_left_hand_starts_two_bars_later(self):
        piece = PIECES[("canon-frere-jacques", "beide")]
        rh, lh = (p["notes"] for p in piece["parts"])
        self.assertEqual(pitches(rh)[:4], [60, 62, 64, 60])
        self.assertEqual(pitches(lh)[:4], [48, 50, 52, 48])
        self.assertIsNone(lh[0][0])
        self.assertEqual(lh[0][1], 8)               # two bars of rest first
        self.assertEqual(fingers(lh)[:3], [5, 4, 3])

    def test_bourdon_pieces(self):
        piece = PIECES[("ode-to-joy-bourdon", "beide")]
        lh = piece["parts"][1]["notes"]
        self.assertEqual([n[0] for n in lh[:4]], [48, 48, 48, 55])   # C C C G (document)

    def test_mirror_motion_fingers(self):
        piece = PIECES[("spiegelbeweging", "beide")]
        rh, lh = (pitches(p["notes"]) for p in piece["parts"])
        self.assertEqual(rh[:5], [60, 62, 64, 65, 67])
        self.assertEqual(lh[:5], [55, 53, 52, 50, 48])
        self.assertEqual(fingers(piece["parts"][0]["notes"])[:5], fingers(piece["parts"][1]["notes"])[:5])

    def test_swapped_hands(self):
        piece = PIECES[("ode-to-joy-melodie-links", "beide")]
        lh = piece["parts"][1]["notes"]
        self.assertEqual(fingers(lh)[:4], [3, 3, 2, 1])               # document: LH Ode to Joy


class AllPiecesTest(unittest.TestCase):
    def test_whole_bars_and_equal_length_parts(self):
        for p in T.pieces():
            bar = p["time"][0] * 4.0 / p["time"][1]
            lengths = [sum(n[1] for n in part["notes"]) for part in p["parts"]]
            for length in lengths:
                self.assertAlmostEqual(length / bar, round(length / bar), msg=p["song"])
            self.assertEqual(len(set(round(x, 6) for x in lengths)), 1, p["song"])

    def test_fingers_are_valid_everywhere(self):
        for p in T.pieces():
            for part in p["parts"]:
                for pitch, _b, finger in part["notes"]:
                    if pitch is None:
                        continue
                    fs = finger if isinstance(finger, list) else [finger]
                    ps = pitch if isinstance(pitch, list) else [pitch]
                    self.assertEqual(len(fs), len(ps), p["song"])
                    self.assertTrue(all(1 <= f <= 5 for f in fs), p["song"])
                    self.assertTrue(all(0 <= x <= 127 for x in ps))

    def test_chord_fingers_ascend_for_the_right_hand(self):
        for p in T.pieces():
            for part in p["parts"]:
                for pitch, _b, finger in part["notes"]:
                    if isinstance(pitch, list):
                        order = sorted(range(len(pitch)), key=lambda i: pitch[i])
                        f = [finger[i] for i in order]
                        expected = sorted(f) if part["hand"] == "RH" else sorted(f, reverse=True)
                        self.assertEqual(f, expected, "%s %s" % (p["song"], pitch))

    def test_versions_appear_in_the_song_list(self):
        ids = {v["song"] for v in S.all_versions()}
        for key in ("toonladder-c-groot", "canon-frere-jacques", "begeleiding-alberti"):
            self.assertIn(key, ids)


if __name__ == "__main__":
    unittest.main()
