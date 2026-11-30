import json
import os
import sys
import tempfile
import unittest

HERE = os.path.dirname(__file__)
sys.path.insert(0, os.path.join(HERE, ".."))

from pbtool import cli
from pbtool import curriculum as C
from pbtool import library as Lib
from pbtool import validate as V

REPO = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
CONTENT = os.path.join(REPO, "content")


class SchemaValidatorTest(unittest.TestCase):
    def test_subset(self):
        schema = {"definitions": {"n": {"type": "integer", "minimum": 1}},
                  "type": "object", "required": ["a"],
                  "properties": {"a": {"$ref": "#/definitions/n"}, "b": {"type": "string", "pattern": "^x"}}}
        self.assertEqual(V.validate_schema({"a": 1, "b": "xy"}, schema), [])
        self.assertTrue(V.validate_schema({"b": "xy"}, schema))
        self.assertTrue(V.validate_schema({"a": 0}, schema))
        self.assertTrue(V.validate_schema({"a": True}, schema))
        self.assertTrue(V.validate_schema({"a": 1, "b": "y"}, schema))


class CurriculumTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cur = C.build_curriculum()

    def test_counts(self):
        self.assertEqual(len([lv for lv in self.cur["levels"] if lv["fase"] == 0]), 8)
        self.assertEqual(len([lv for lv in self.cur["levels"] if lv["fase"] >= 1]), 60)
        self.assertEqual([p["id"] for p in self.cur["fases"]], list(range(8)))

    def test_ids_unique_and_both_tracks_complete(self):
        ids = [e["id"] for e in self.cur["oefeningen"]]
        self.assertEqual(len(ids), len(set(ids)))
        for lv in range(1, 61):
            fast = [e for e in self.cur["oefeningen"] if e["level"] == str(lv) and e["spoor"] == "snel"]
            sup = [e for e in self.cur["oefeningen"] if e["level"] == str(lv) and e["spoor"] == "ondersteund"]
            self.assertEqual(len(fast), 12, lv)
            self.assertEqual(len(sup), 23, lv)

    def test_level3_supported_example_matches_document(self):
        sup = {e["id"]: e for e in self.cur["oefeningen"] if e["level"] == "3" and e["spoor"] == "ondersteund"}
        self.assertEqual(sup["L03-3A-01"]["naam"], "Luisteren")
        self.assertEqual(sup["L03-3A-03"]["herhalingen"], 10)
        self.assertEqual(sup["L03-3B-06"]["naam"], "Liedje in stukjes")
        self.assertEqual(sup["L03-3B-06"]["liedje"], "hot-cross-buns")
        self.assertTrue(sup["L03-3B-06"]["optioneel_voor_snel_spoor"])
        self.assertEqual(sup["L03-3C-02"]["tempotrap"], [50, 60, 70, 85, 100])
        self.assertEqual(sup["L03-3C-05"]["items"], 6)
        self.assertEqual(sup["L03-3C-08"]["drempel"], 80)
        self.assertEqual(sup["L03-3C-07"]["hulpniveau_standaard"], 0)
        skipped = sorted(i for i, e in sup.items() if e["optioneel_voor_snel_spoor"] and i.startswith("L03-3"))
        for must in ("L03-3A-01", "L03-3A-02", "L03-3A-05", "L03-3B-03", "L03-3B-06", "L03-3C-01", "L03-3C-03"):
            self.assertIn(must, skipped)

    def test_known_notes_grow(self):
        lv = {x["id"]: x for x in self.cur["levels"]}
        self.assertEqual(lv["3"]["bekende_noten"], [60, 62, 64])
        self.assertEqual(lv["6"]["bekende_noten"], [60, 62, 64, 65, 67, 69])
        self.assertEqual(lv["21"]["bekende_noten"], [48, 50, 52, 53, 55])

    def test_phase_start_tempos_and_support_tempo(self):
        lv = {x["id"]: x for x in self.cur["levels"]}
        self.assertEqual(lv["3"]["starttempo"], 60)
        self.assertEqual(lv["3"]["starttempo_ondersteund"], 45)
        self.assertEqual(lv["30"]["starttempo"], 60)
        self.assertEqual(lv["25"]["starttempo"], 54)

    def test_rules_block_matches_document(self):
        r = self.cur["regels"]
        self.assertEqual(r["sterren"], {"3": 95, "2": 80, "1": 60})
        self.assertEqual(len(r["schakelregels"]), 5)
        self.assertEqual(r["hulp"]["afbouw_na"], {"aantal": 2, "drempel": 85})

    def test_only_free_songs_ship(self):
        for s in self.cur["liedjes"]:
            if s["levert_mee"]:
                self.assertEqual(s["status"], "vrij")
        by_id = {s["id"]: s for s in self.cur["liedjes"]}
        self.assertFalse(by_id["happy-birthday"]["levert_mee"])
        self.assertFalse(by_id["alle-eendjes"]["levert_mee"])
        self.assertTrue(by_id["twinkle-twinkle"]["levert_mee"])

    def test_pop_songs_are_protected(self):
        pop = [s for s in self.cur["liedjes"] if s["lijst"] == "G"]
        self.assertEqual(len(pop), 5)
        self.assertTrue(all(s["status"] == "beschermd" and not s["levert_mee"] for s in pop))

    def test_rights_mapping(self):
        d = Lib.derive_status
        self.assertEqual(d("Traditioneel"), "vrij")
        self.assertEqual(d("Vrij (Beethoven)"), "vrij")
        self.assertEqual(d("Traditioneel, controleren"), "onzeker")
        self.assertEqual(d("Onzeker"), "onzeker")
        self.assertEqual(d("Waarschijnlijk vrij (x), controleren"), "onzeker")
        self.assertEqual(d("Beschermd, licentie nodig"), "beschermd")


class BuiltContentTest(unittest.TestCase):
    def test_checked_in_content_validates(self):
        schema = V.load_json(os.path.join(CONTENT, "curriculum", "schema.json"))
        cur = V.load_json(os.path.join(CONTENT, "curriculum", "curriculum.json"))
        self.assertEqual(V.validate_schema(cur, schema), [])
        errors, _warnings = V.check_curriculum(cur, CONTENT)
        self.assertEqual(errors, [])

    def test_build_is_reproducible(self):
        with tempfile.TemporaryDirectory() as tmp:
            os.makedirs(os.path.join(tmp, "curriculum"))
            saved = cli.REPO
            try:
                # build writes docs/te-controleren.md relative to REPO; point REPO at a scratch dir
                os.makedirs(os.path.join(tmp, "docs"))
                cli.REPO = tmp
                cli.build(tmp)
            finally:
                cli.REPO = saved
            with open(os.path.join(tmp, "curriculum", "curriculum.json"), encoding="utf-8") as a, \
                    open(os.path.join(CONTENT, "curriculum", "curriculum.json"), encoding="utf-8") as b:
                self.assertEqual(json.load(a), json.load(b), "content/ is stale: run python -m pbtool build")

    def test_release_flags_unsafe_songs(self):
        cur = V.load_json(os.path.join(CONTENT, "curriculum", "curriculum.json"))
        errors, _ = V.check_curriculum(cur, CONTENT, release=True)
        self.assertTrue(any("happy-birthday" in e for e in errors))

    def test_annotation_format(self):
        path = os.path.join(CONTENT, "annotaties", "L03", "hot_cross_buns_rh.json")
        ann = V.load_json(path)
        self.assertEqual(ann["startpositie"], {"1": 60, "2": 62, "3": 64, "4": 65, "5": 67})
        self.assertEqual([(n["midi"], n["vinger"]) for n in ann["noten"][:3]], [(64, 3), (62, 2), (60, 1)])


if __name__ == "__main__":
    unittest.main()
