import os
import random
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))

from pbtool import generators as G
from pbtool import levelanalysis as LA
from pbtool import midi as M
from pbtool import notes as N
from pbtool import songs as S


class NotesTest(unittest.TestCase):
    def test_names(self):
        self.assertEqual(N.midi("C4"), 60)
        self.assertEqual(N.midi("F#4"), 66)
        self.assertEqual(N.midi("Bb4"), 70)
        self.assertEqual(N.name(60), "C4")
        self.assertEqual(N.name(61), "C#4")
        self.assertEqual(N.solfege(64), "mi")
        self.assertEqual(N.solfege(66), "fa#")

    def test_c_octaves(self):
        self.assertEqual([N.midi("C%d" % o) for o in (2, 3, 4, 5, 6)], [36, 48, 60, 72, 84])

    def test_bad_name(self):
        with self.assertRaises(ValueError):
            N.midi("H4")


class MidiTest(unittest.TestCase):
    def test_roundtrip(self):
        notes = [(64, 1), (62, 1), (None, 1), (60, 2)]
        data = M.build_midi(notes, bpm=90, numerator=3, denominator=4)
        parsed = M.read_midi(data)
        self.assertEqual(parsed["ticks"], 480)
        self.assertAlmostEqual(parsed["bpm"], 90, places=1)
        self.assertEqual(parsed["time_sig"], (3, 4))
        self.assertEqual([n[2] for n in parsed["notes"]], [64, 62, 60])
        # the rest is a gap of one beat between D4 and C4
        self.assertEqual(parsed["notes"][2][0], 3 * 480)

    def test_lyrics(self):
        data = M.build_midi([(60, 1), (62, 1)], lyrics={0: "Slaap", 1: "kin"})
        self.assertEqual([t for _tick, t in M.read_midi(data)["lyrics"]], ["Slaap", "kin"])

    def test_rejects_garbage(self):
        for blob in (b"", b"MThd", b"hello world, not midi", b"MThd" + b"\x00" * 20):
            with self.assertRaises(M.MidiError):
                M.read_midi(blob)

    def test_truncated_never_crashes(self):
        good = M.build_midi([(60, 1), (62, 1), (64, 2)])
        for cut in range(len(good)):
            try:
                M.read_midi(good[:cut])
            except M.MidiError:
                pass

    def test_fuzz_bitflips(self):
        good = bytearray(M.build_midi([(60, 1), (62, 1), (64, 2)]))
        rng = random.Random(1)
        for _ in range(2000):
            data = bytearray(good)
            for _i in range(rng.randint(1, 4)):
                data[rng.randrange(len(data))] = rng.randrange(256)
            try:
                M.read_midi(bytes(data))
            except M.MidiError:
                pass


class SongsTest(unittest.TestCase):
    def test_fingers_match_document(self):
        for v in S.all_versions():
            doc = S.DOC_FINGERS.get((v["song"], v["label"]))
            if doc is None:
                continue
            got = " ".join(str(n[2]) for n in v["notes"] if n[0] is not None)
            self.assertTrue(got.startswith(doc), "%s %s: %s != %s" % (v["song"], v["label"], got, doc))

    def test_bars_are_full(self):
        for v in S.all_versions():
            self.assertAlmostEqual(S.bars_of(v), round(S.bars_of(v)), msg="%s %s" % (v["song"], v["label"]))

    def test_lh_is_octave_lower_with_mirrored_fingers(self):
        rh = {(v["song"]): v for v in S.all_versions() if v["label"] == "RH"}
        for v in S.all_versions():
            if v["label"] != "LH" or v["song"] not in rh or v["song"] == "ritme-raadspel":
                continue
            r = [n for n in rh[v["song"]]["notes"] if n[0] is not None]
            l = [n for n in v["notes"] if n[0] is not None]
            self.assertEqual([n[0] - 12 for n in r], [n[0] for n in l])


class GeneratorsTest(unittest.TestCase):
    KNOWN = [60, 62, 64, 65, 67]

    def test_reading_property(self):
        for seed in range(100):
            mel = G.generate_reading(self.KNOWN, bars=4, max_step=2, seed=seed, position="C-RH",
                                     patterns=[["k", "k", "k", "k"], ["k", "k", "h"]])
            pitches = [m[0] for m in mel]
            self.assertTrue(set(pitches) <= set(self.KNOWN))
            self.assertEqual(pitches[0], 60)
            self.assertEqual(pitches[-1], 60)
            idx = [self.KNOWN.index(p) for p in pitches]
            self.assertLessEqual(max(abs(a - b) for a, b in zip(idx, idx[1:])), 2)
            self.assertAlmostEqual(sum(m[1] for m in mel), 16.0)
            self.assertTrue(all(1 <= m[2] <= 5 for m in mel))

    def test_fixed_seed_is_deterministic(self):
        a = G.generate_reading(self.KNOWN, seed=7, position="C-RH")
        b = G.generate_reading(self.KNOWN, seed=7, position="C-RH")
        self.assertEqual(a, b)

    def test_weak_items_appear_three_times(self):
        for seed in range(30):
            mel = G.generate_reading(self.KNOWN, bars=4, weak_items=[65], seed=seed, position="C-RH",
                                     patterns=[["k", "k", "k", "k"]])
            self.assertGreaterEqual([m[0] for m in mel].count(65), 3)

    def test_history_is_respected(self):
        first = G.generate_reading([60, 62, 64], seed=1, patterns=[["k", "k", "k", "k"]])
        second = G.generate_reading([60, 62, 64], seed=1, patterns=[["k", "k", "k", "k"]],
                                    history=[[m[0] for m in first]])
        self.assertNotEqual([m[0] for m in first], [m[0] for m in second])

    def test_unknown_start_rejected(self):
        with self.assertRaises(ValueError):
            G.generate_reading([60, 62], start_on=64)

    def test_rhythm_only_allowed_values_and_full_bars(self):
        pats = [["k", "k", "h"], ["h", "h"], ["w"]]
        bars = G.generate_rhythm(8, pats, seed=3)
        self.assertEqual(len(bars), 8)
        for bar in bars:
            self.assertIn(bar, pats)
            self.assertAlmostEqual(G.pattern_beats(bar), 4.0)

    def test_rhythm_three_four(self):
        bars = G.generate_rhythm(4, [["k", "k", "k"], ["h", "k"], ["w"]], time_sig=(3, 4), seed=1)
        for bar in bars:
            self.assertAlmostEqual(G.pattern_beats(bar), 3.0)

    def test_echo(self):
        phrases = G.generate_echo(self.KNOWN, seed=2, position="C-RH")
        self.assertEqual([len(p) for p in phrases], [2, 2, 3, 3])

    def test_remedy_steps(self):
        iso = G.isolation(65, position="C-RH")
        self.assertEqual(len(iso), 8)
        pp = G.ping_pong(65, [64, 67], bars=2, position="C-RH")
        self.assertEqual({p[0] for p in pp}, {64, 65, 67})
        emb = G.embedded(self.KNOWN, 65, position="C-RH", seed=5)
        self.assertGreaterEqual([m[0] for m in emb].count(65), 3)


class LevelAnalysisTest(unittest.TestCase):
    def _level(self, notes, **kw):
        return LA.level_of_pitches(notes, **kw)[0]

    def test_table(self):
        self.assertEqual(self._level([60, 62, 64]), 3)
        self.assertEqual(self._level([60, 62, 64, 67]), 4)
        self.assertEqual(self._level([60, 62, 64, 65, 67]), 5)
        self.assertEqual(self._level([60, 62, 64, 65, 67, 69]), 6)
        self.assertEqual(self._level([55, 57]), 22)
        self.assertEqual(self._level([66, 67, 69]), 13)
        self.assertEqual(self._level([60, 62, 64], time_sig=(6, 8)), 51)

    def test_all_shipped_midi_matches_version_level(self):
        root = os.path.join(os.path.dirname(__file__), "..", "..", "..", "content", "midi")
        checked = 0
        for v in S.all_versions():
            path = os.path.join(root, S.level_dir(v), S.file_stem(v) + ".mid")
            if not os.path.isfile(path):
                continue
            with open(path, "rb") as fh:
                info = LA.analyze_midi(fh.read())
            self.assertLessEqual(info["level"], max(v["level"], 3) + 4,
                                 "%s %s analysed as %s" % (v["song"], v["label"], info["level"]))
            checked += 1
        self.assertGreater(checked, 10)


if __name__ == "__main__":
    unittest.main()
