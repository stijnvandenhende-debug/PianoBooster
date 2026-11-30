"""Command line: python -m pbtool <command>

  build      write content/ (curriculum.json, MIDI, annotations, te-controleren.md)
  validate   check content/ against the schema and the semantic rules (--release: rights)
  report     print a short summary
  analyze    estimate the level of a MIDI file (see levelanalysis.py)
"""
import argparse
import json
import os
import sys

from . import curriculum as C
from . import generators as G
from . import levelanalysis as LA
from . import midi as M
from . import notes as N
from . import songs as S
from . import validate as V

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))


def _write_json(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(data, fh, ensure_ascii=False, indent=1, sort_keys=False)
        fh.write("\n")


def annotation_for(version):
    """Annotation sidecar (document format): fingers, start position, tips; one entry per played note."""
    pos = C.POSITIONS.get(version["position"])
    ann_notes, index = [], 0
    for hand, part in S.parts_of(version):
        for pitch, _beats, finger in part:
            if pitch is None:
                continue
            for p, f in zip(pitch if isinstance(pitch, list) else [pitch], finger if isinstance(finger, list) else [finger]):
                ann_notes.append({"index": index, "hand": hand, "midi": p, "vinger": f, "naam": N.name(p),
                                  "solfege": N.solfege(p)})
                index += 1
    tip = "Pols vlak, vingers gebogen."
    if pos and "1" in pos["vingers"]:
        tip = "Duim op %s, pols vlak, vingers gebogen." % N.name(pos["vingers"]["1"])
    return {
        "liedje": version["song"], "hand": version["hand"],
        "startpositie": pos["vingers"] if pos else {},
        "noten": ann_notes, "tips": [{"vanaf": 0, "tekst": tip}],
        "licentie": "CC BY 4.0 (eigen arrangement)",
    }


def build(content_dir):
    cur = C.build_curriculum()
    written = 0
    for v in S.all_versions():
        stem, ldir = S.file_stem(v), S.level_dir(v)
        bpm = [lv for lv in cur["levels"] if lv["id"] == str(v["level"])][0]["starttempo"]
        mid_path = os.path.join(content_dir, "midi", ldir, stem + ".mid")
        os.makedirs(os.path.dirname(mid_path), exist_ok=True)
        tracks = [dict(notes=part, channel=i, name=hand, pedal=(v["parts"][i].get("pedal") if "parts" in v else None))
                  for i, (hand, part) in enumerate(S.parts_of(v))]
        with open(mid_path, "wb") as fh:
            fh.write(M.build_midi_tracks(tracks, bpm=bpm, numerator=v["time"][0], denominator=v["time"][1],
                                         name=v["song"]))
        _write_json(os.path.join(content_dir, "annotaties", ldir, stem + ".json"), annotation_for(v))
        written += 2
    # pre-generated reading sequences (fixed seed) for levels with real content
    for ex in cur["oefeningen"]:
        gen = ex.get("generator")
        if not gen or ex["type"] != "F" or "noten" not in gen:
            continue
        seed = sum(ord(c) * (i + 1) for i, c in enumerate(ex["id"]))
        try:
            melody = G.generate_reading(gen["noten"], bars=gen["maten"], max_step=gen["max_stap"], seed=seed,
                                        start_on=gen["begin_op"], end_on=gen["einde_op"], position=gen["positie"])
        except (RuntimeError, ValueError):
            continue
        lvl = int(ex["level"])
        path = os.path.join(content_dir, "midi", "L%02d" % lvl, "oefeningen", ex["id"] + ".mid")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        M.write_midi(path, melody, bpm=ex.get("tempo", 60), name=ex["id"])
        written += 1
    _write_json(os.path.join(content_dir, "curriculum", "curriculum.json"), cur)
    with open(os.path.join(REPO, "docs", "te-controleren.md"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write(review_markdown(cur))
    print("built %d levels, %d exercises, %d songs, %d files" %
          (len(cur["levels"]), len(cur["oefeningen"]), len(cur["liedjes"]), written))
    return 0


def review_markdown(cur):
    lines = ["# Te controleren door een mens", "",
             "Gegenereerd door `python -m pbtool build`. Pas dit bestand niet met de hand aan; los de punten op in de",
             "brondata (`tools/pbtool/pbtool/`) en bouw opnieuw.", "",
             "## Algemeen", "",
             "- Elke melodie, elk ritme en elke vingerzetting in `content/` is overgenomen uit `docs/leerschema.md`",
             "  en nog niet nagekeken door een leraar (het document zegt hetzelfde).",
             "- De ritmes van de liedjes zijn waar het document ze niet uitschrijft, gekozen volgens de gangbare melodie:",
             "  controleer ze aan de hand van een betrouwbare bron.",
             "- Het document noemt 12 oefeningen in het snelle spoor en ongeveer 23 in het ondersteunde spoor; het",
             "  voorbeeld van level 3 zegt dat het snelle spoor 7 oefeningen *overslaat* (23 - 7 = 16, niet 12).",
             "  Hier staan beide sporen als eigen lijst (12 en 23); het veld `optioneel_voor_snel_spoor` markeert de 7.",
             "- Rechtenstatus is niet juridisch getoetst. Alleen `vrij` gaat mee (`levert_mee`).", "",
             "## Liedjes met melodie maar zonder status 'vrij' (worden niet meegeleverd)", ""]
    for s in cur["liedjes"]:
        if s["versies"] and s["status"] != "vrij":
            lines.append("- **%s** (`%s`): %s" % (s["titel"], s["id"], s["rechten_tekst"]))
    lines += ["", "## Levels waarvan de melodieen nog geschreven moeten worden (skelet)", ""]
    for lv in cur["levels"]:
        if lv["inhoud_status"] == "skelet":
            lines.append("- Level %s: %s" % (lv["id"], lv["naam"]))
    lines += ["", "## Liedjes uit het document zonder melodie in de bibliotheek", ""]
    pending = [s for s in cur["liedjes"] if not s["versies"]]
    lines.append("%d titels staan met metadata en rechtenstatus in `content/curriculum/curriculum.json`; de melodie ontbreekt nog." % len(pending))
    lines += ["", "## Overige punten", "",
              "- Joy to the World (level 12): vereenvoudigde dalende toonladder in kwartnoten; het echte ritme ontbreekt.",
              "- Fur Elise thema (level 16): genoteerd in 3/4 met achtste noten; in de bron staat 3/8.",
              "- Twinkle Twinkle LH-akkoordenschema (level 29): voorstel in het document, controleren bij opname.",
              "- Frere Jacques slot C G C: komt in level 10 (lage G), nog niet opgenomen.",
              "- Alle eendjes: het document vraagt zelf om controle tegen de bladmuziek.",
              "",
              "## Technische oefeningen (levels 11-48, `tools/pbtool/pbtool/technique*.py`)", "",
              "Opgebouwd uit noten en vingerzettingen die het document zelf uitschrijft (eigen werk, status `vrij`).",
              "Keuzes die het document niet vastlegt en die een leraar moet bevestigen:",
              "",
              "- Level 15, chromatisch begin: vingers 1-3-1-3-1 (document zegt alleen \"vinger 1-2-3\").",
              "- Level 37, omkeringen LH op B D G: vingers 5-2-1 (voorstel; het document geeft alleen RH 1-2-5).",
              "- Level 46, chromatische toonladder: witte toets duim, zwarte toets vinger 3, ook in de linkerhand.",
              "- Level 27, bourdon bij Ode to Joy: G in maat 4 en 8, C in de andere maten (het document noemt alleen de eerste zin).",
              "- Level 28, ronde: de linkerhand begint twee maten later, een octaaf lager; totale lengte 6 maten.",
              "- Level 30, 3/4-bas: eigen oefening (LH tel 1, RH tikt 1-2-3); *Happy Birthday* zit er niet in (rechten).",
              "- Levels 49-60 (pedaal, swing, 6/8, 7e-akkoorden, repertoire, blad lezen, gehoor, improvisatie, examen) hebben nog geen oefenmateriaal.",
              ""]
    return "\n".join(lines)


def validate(content_dir, release=False):
    schema = V.load_json(os.path.join(content_dir, "curriculum", "schema.json"))
    cur = V.load_json(os.path.join(content_dir, "curriculum", "curriculum.json"))
    errors = V.validate_schema(cur, schema)
    sem_errors, warnings = V.check_curriculum(cur, content_dir, release=release)
    errors += sem_errors
    for w in warnings:
        print("warning:", w)
    for e in errors:
        print("error:", e)
    print("%d error(s), %d warning(s)" % (len(errors), len(warnings)))
    return 1 if errors else 0


def report(content_dir):
    cur = V.load_json(os.path.join(content_dir, "curriculum", "curriculum.json"))
    print("levels:", len(cur["levels"]), "exercises:", len(cur["oefeningen"]), "songs:", len(cur["liedjes"]))
    full = [lv["id"] for lv in cur["levels"] if lv["inhoud_status"] == "volledig"]
    print("levels with full content:", ", ".join(full))
    print("songs shipped:", ", ".join(s["id"] for s in cur["liedjes"] if s["levert_mee"]))
    return 0


def analyze(path):
    with open(path, "rb") as fh:
        info = LA.analyze_midi(fh.read())
    print(json.dumps(info, indent=1, ensure_ascii=False))
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(prog="pbtool")
    ap.add_argument("command", choices=["build", "validate", "report", "analyze"])
    ap.add_argument("path", nargs="?")
    ap.add_argument("--content", default=os.path.join(REPO, "content"))
    ap.add_argument("--release", action="store_true", help="fail on songs that may not ship")
    args = ap.parse_args(argv)
    if args.command == "build":
        return build(args.content)
    if args.command == "validate":
        return validate(args.content, release=args.release)
    if args.command == "report":
        return report(args.content)
    if not args.path:
        ap.error("analyze needs a MIDI file")
    return analyze(args.path)


if __name__ == "__main__":
    sys.exit(main())
