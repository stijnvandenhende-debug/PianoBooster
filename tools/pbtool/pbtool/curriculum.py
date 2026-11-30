"""Builds the curriculum (phases, levels, sublevels, exercises, songs) from docs/leerschema.md.

Level data below is a transcription of the tables of the document. Levels 1-24 are
'volledig' (melodies, fingers, MIDI). Levels 25-60 have their structure, new concepts,
tempo and songs, but their melodies are still to be written ('skelet'); see
docs/te-controleren.md.
"""
from . import notes as N
from . import rules
from . import songs as S
from .library import build_library
from .positions import POSITIONS

CURRICULUM_VERSION = 1

PHASES = [
    dict(id=0, naam="Voorbereiding", beschrijving="Zithouding, handvorm, toetsenbord, vingernummers, ritme en tellen",
         levels=["0.1", "0.2", "0.3", "0.4", "0.5", "0.6", "0.7", "0.8"], starttempo=60),
    dict(id=1, naam="Rechterhand in de C-positie", beschrijving="Rechterhand: C D E G F A",
         levels=[str(i) for i in range(1, 7)], starttempo=60),
    dict(id=2, naam="Rechterhand uitbreiden", beschrijving="G-positie, positiewissel, toonladder, zwarte toetsen, dynamiek",
         levels=[str(i) for i in range(7, 17)], starttempo=60),
    dict(id=3, naam="Linkerhand alleen", beschrijving="F-sleutel, basnoten, linkerhandpatronen",
         levels=[str(i) for i in range(17, 25)], starttempo=66),
    dict(id=4, naam="Beide handen samen", beschrijving="Unisono, bourdon, spiegelbeweging, melodie met bas",
         levels=[str(i) for i in range(25, 33)], starttempo=66),
    dict(id=5, naam="Akkoorden en begeleiding", beschrijving="Drieklanken, omkeringen, begeleidingspatronen",
         levels=[str(i) for i in range(33, 41)], starttempo=66),
    dict(id=6, naam="Toonladders en toonsoorten", beschrijving="Toonladders, kleine toonladders, arpeggio's",
         levels=[str(i) for i in range(41, 49)], starttempo=72),
    dict(id=7, naam="Gevorderd", beschrijving="Frasering, pedaal, 7e-akkoorden, leadsheets, repertoire, blad lezen, improvisatie",
         levels=[str(i) for i in range(49, 61)], starttempo=72),
]

# Phase 0: one exercise per level (document table "Oefeningen van fase 0").
PHASE0 = [
    ("0.1", "Zithouding", "Neemt de houding aan volgens de checklist", "zelfrapportage", False),
    ("0.2", "Handvorm", "Legt beide handen op de toetsen zonder iets in te drukken", "zelfrapportage", False),
    ("0.3", "Vingernummers", "Tikt de getoonde vingernummers op een willekeurige toets", "aanslagen_en_tempo", False),
    ("0.4", "Zwarte toetsen", "Speelt alle groepen van twee, dan alle groepen van drie zwarte toetsen", "juiste_groep", True),
    ("0.5", "Zoek de C", "Speelt alle C's van laag naar hoog", "juiste_c", True),
    ("0.6", "Middelste C en buren", "Speelt C4, D4, E4 terwijl de toetsen oplichten", "juiste_noot", True),
    ("0.7", "Hoog en laag", "Speelt een hogere of lagere noot dan de voorbeeldnoot", "juiste_richting", True),
    ("0.8", "Eerste ritme", "Speelt C4 in kwart-, halve en hele noten op 60 BPM", "timing_150ms", True),
]

# Phases 1-3 and the later levels: (id, phase, name, hand, position, new notes, concepts, tempo, songs, status)
# new notes are note names; concepts are free text (Dutch, as in the document).
L = []


def _lv(id_, phase, name, hand, position, new_notes, concepts, tempo, songs, status="volledig", hint=None):
    L.append(dict(id=str(id_), fase=phase, naam=name, hand=hand, positie=position, nieuw_noten=new_notes,
                  begrippen=concepts, starttempo=tempo, liedjes=songs, inhoud_status=status, hint=hint))


# ---- Phase 1 (C position RH)
_lv(1, 1, "C4 (do), vinger 1", "RH", "C-RH", ["C4"], ["hele noot", "halve noot", "kwartnoot", "4/4"], 60,
    ["ritme-raadspel"], hint="Niet met de nagel aanslaan, pols niet laten zakken.")
_lv(2, 1, "D4 (re), vinger 2", "RH", "C-RH", ["D4"], ["stap omhoog en omlaag", "kwartrust"], 60,
    ["regendruppels", "echo-stukje"], hint="Vinger 2 klapt niet vanuit de pols.")
_lv(3, 1, "E4 (mi), vinger 3", "RH", "C-RH", ["E4"], ["maatstreep", "herhalingsteken"], 60,
    ["hot-cross-buns", "au-clair-de-la-lune"], hint="De maat blijft doorlopen tijdens een herhaling.")
_lv(4, 1, "G4 (sol), vinger 5", "RH", "C-RH", ["G4"], ["sprong over een toets", "halve rust"], 60,
    ["mary-had-a-little-lamb", "jingle-bells-refrein"], hint="De pink mag niet plat of te stijf zijn.")
_lv(5, 1, "F4 (fa), vinger 4", "RH", "C-RH", ["F4"], ["legato"], 60,
    ["ode-to-joy", "lightly-row", "frere-jacques-deel-1"], hint="Een noot eindigt voor of op het moment dat de volgende klinkt.")
_lv(6, 1, "A4 (la), vinger 5 strekt", "RH", "C-RH", ["A4"], ["rekpositie", "achtste noten"], 60,
    ["twinkle-twinkle", "frere-jacques", "alle-eendjes"], hint="De pols blijft vrij bij het strekken.")
# ---- Phase 2
_lv(7, 2, "B4 (si), 3/4-maat, positiewissel naar de G-positie", "RH", "G-RH", ["B4"],
    ["3/4-maat", "positiewissel"], 60, [], status="volledig")
_lv(8, 2, "C5 (do), puntkwart met achtste", "RH", "G-RH", ["C5"], ["puntkwart met achtste"], 60,
    ["happy-birthday"])
_lv(9, 2, "D5 (re), punt-halve noot", "RH", "G-RH", ["D5"], ["punt-halve noot (3 tellen)"], 60,
    ["happy-birthday", "mary-had-a-little-lamb"])
_lv(10, 2, "G3 (lage sol), positiewissel tussen posities", "RH", "C-RH", ["G3"], ["positiewissel tussen posities"], 60,
    ["frere-jacques"])
_lv(11, 2, "Toonladder C groot stijgend, duimonderzetting", "RH", "C-RH", [], ["toonladder", "duimonderzetting"], 60, [])
_lv(12, 2, "Toonladder dalend, middelvinger over duim", "RH", "C-RH-OCT", [], ["toonladder dalend", "vinger over duim"], 60,
    ["joy-to-the-world-regel-1"])
_lv(13, 2, "F#4 (fa kruis), D-positie", "RH", "D-RH", ["F#4"], ["kruis", "D-positie"], 66, [])
_lv(14, 2, "Bb4 (si mol), F-positie", "RH", "F-RH", ["Bb4"], ["mol", "F-positie"], 66, [])
_lv(15, 2, "Kruis, mol, herstellingsteken, chromatische reeks", "RH", "C-RH", ["C#4", "D#4"],
    ["kruis", "mol", "herstellingsteken", "chromatisch"], 66, [])
_lv(16, 2, "E5 (mi), A-positie, dynamiek (p, mf, f), legato en staccato", "RH", "A-RH", ["E5", "D#5"],
    ["dynamiek", "legato", "staccato", "A-positie"], 66, ["fur-elise-thema"])
# ---- Phase 3 (LH)
_lv(17, 3, "G3 (sol), F-sleutel", "LH", "C-LH", ["G3"], ["F-sleutel", "hele/halve/kwartnoot"], 66, ["ritme-raadspel"])
_lv(18, 3, "F3 (fa)", "LH", "C-LH", ["F3"], [], 66, [])
_lv(19, 3, "E3 (mi)", "LH", "C-LH", ["E3"], [], 66, [])
_lv(20, 3, "D3 (re)", "LH", "C-LH", ["D3"], [], 66, [])
_lv(21, 3, "C3 (do), C-positie compleet", "LH", "C-LH", ["C3"], ["C-positie linkerhand"], 66,
    ["hot-cross-buns", "au-clair-de-la-lune", "mary-had-a-little-lamb", "jingle-bells-refrein", "ode-to-joy",
     "lightly-row", "frere-jacques-deel-1"])
_lv(22, 3, "A3 (la), duim strekt", "LH", "C-LH", ["A3"], ["rekpositie links"], 66,
    ["twinkle-twinkle", "frere-jacques", "alle-eendjes"])
_lv(23, 3, "Toonladder C groot met de linkerhand (B3 en C4)", "LH", "C-LH", ["B3", "C4"],
    ["toonladder links", "duimonderzetting links"], 66, [], status="skelet")
_lv(24, 3, "Basnoten en linkerhandpatronen", "LH", "C-LH", [], ["grondtoon en kwint", "bourdon", "gebroken akkoord"], 66,
    [], status="skelet")
# ---- Phase 4 (both hands)
for _i, _t in enumerate([
        ("Unisono in octaven", ["unisono"]), ("Spiegelbeweging", ["spiegelbeweging"]), ("Bourdon", ["bourdon"]),
        ("Canon of ronde", ["canon"]), ("Kwartnoot-bas", ["grondtoon en kwint"]), ("3/4-bas", ["3/4-bas"]),
        ("Wisselen van taak", ["melodie links"]), ("Volledige tweehandige arrangementen", ["melodie met begeleiding"])]):
    _lv(25 + _i, 4, _t[0], "beide", "C-RH", [], _t[1], 54 if _i < 4 else 60, [], status="skelet")
# ---- Phase 5 (chords)
for _i, _t in enumerate([
        ("Intervallen: terts en kwint", ["terts", "kwint"]), ("Drieklank C groot", ["blokakkoord", "gebroken akkoord"]),
        ("G groot en G7", ["G7"]), ("F groot en de I-IV-V", ["akkoordsymbolen", "I-IV-V"]),
        ("Omkeringen en vloeiende overgangen", ["omkering"]), ("Kleine drieklanken Am, Dm, Em", ["klein akkoord"]),
        ("Begeleidingspatronen", ["blok", "gebroken", "Alberti", "wals"]), ("Liedbegeleiding", ["leadsheet-light"])]):
    _lv(33 + _i, 5, _t[0], "beide", "C-RH", [], _t[1], 60 if _i < 4 else 66, [], status="skelet")
# ---- Phase 6 (scales)
for _i, _t in enumerate([
        ("G groot (F#), voortekens lezen", ["voorteken"]), ("F groot (Bb)", ["vinger 4 over duim"]),
        ("D groot (F#, C#)", ["zwarte toetsen"]), ("A klein (natuurlijk en harmonisch)", ["klein"]),
        ("E klein en D klein, relatieve mineur", ["relatieve mineur"]), ("Chromatische toonladder", ["chromatisch"]),
        ("Arpeggio's", ["arpeggio"]), ("Twee octaven en transponeren", ["transponeren"])]):
    _lv(41 + _i, 6, _t[0], "beide", "C-RH", [], _t[1], 66 if _i < 5 else 72, [], status="skelet")
# ---- Phase 7
for _i, _t in enumerate([
        ("Frasering, legato, portato, staccato en het sustainpedaal", ["pedaal", "frasering"]),
        ("Syncope, swingritme, punt-achtste met zestiende", ["syncope", "swing"]),
        ("Zestiende noten, triolen en 6/8-maat", ["zestiende", "triool", "6/8"]),
        ("Septimeakkoorden", ["maj7", "m7", "dom7"]), ("Leadsheet spelen", ["leadsheet"]),
        ("Klassiek repertoire I", ["instuderen"]), ("Tweestemmigheid en polyfonie", ["polyfonie"]),
        ("Octaven, grote sprongen en handpositie over twee octaven", ["octaaf spannen"]),
        ("Vom blad lezen", ["blad lezen"]), ("Spelen op gehoor", ["gehoor"]), ("Improvisatie", ["pentatoniek", "blues"]),
        ("Eindexamen", ["examen"])]):
    _lv(49 + _i, 7, _t[0], "beide", "C-RH", [], _t[1], 72, [], status="skelet")

SONGS_BY_LEVEL_EXTRA = {
    # concert songs per phase (document: "Mini-concert fase N (oefening L)")
}

MINI_CONCERTS = [
    dict(fase=1, liedjes=["ode-to-joy", "twinkle-twinkle", "alle-eendjes"], tempo=66, gemiddeld=80, minimum_noot=60),
    dict(fase=2, liedjes=["happy-birthday", "joy-to-the-world-regel-1", "fur-elise-thema"], tempo=72, gemiddeld=80,
         minimum_noot=60),
    dict(fase=3, liedjes=["ode-to-joy", "twinkle-twinkle", "alle-eendjes"], tempo=66, gemiddeld=80, minimum_noot=60,
         hand="LH"),
    dict(fase=4, liedjes=["ode-to-joy", "twinkle-twinkle", "happy-birthday"], tempo=66, gemiddeld=80,
         synchroon_minimum=75, hand="beide"),
    dict(fase=5, liedjes=["twinkle-twinkle", "jingle-bells-refrein", "happy-birthday"], tempo=72, gemiddeld=80,
         begeleiding="akkoorden"),
    dict(fase=6, liedjes=[], tempo=80, gemiddeld=80, opmerking="twee toonladders en twee liedjes in een andere toonsoort"),
]

BADGES = [
    ("eerste-noot", "Eerste noot", "1"), ("hot-cross-buns", "Hot Cross Buns", "3"), ("vijf-vingers", "Vijf vingers", "5"),
    ("mini-concert-1", "Mini-concert 1", "6"), ("positiespringer", "Positiespringer", "10"),
    ("toonladder", "Toonladder", "11"), ("linkerhand", "Linkerhand", "21"), ("samen", "Samen", "25"),
    ("bandlid", "Bandlid", "32"), ("akkoorden", "Akkoorden", "40"), ("wereldreiziger", "Wereldreiziger", "48"),
    ("pianist", "Pianist", "60"),
]


# --------------------------------------------------------------------------- exercises

TEMPLATE = [  # (sublevel, nr, type, name, mode)
    ("A", 1, "A", "Kennismaking", "wacht"), ("A", 2, "B", "Zien en benoemen", "quiz"),
    ("A", 3, "C", "Eenzame noot", "wacht"), ("B", 4, "D", "Buurnoten", "wacht"),
    ("B", 5, "F", "Leesreeks 1", "wacht"), ("B", 6, "I", "Tussenliedje 1", "wacht"),
    ("B", 7, "E", "Sprongen en combinaties", "wacht"), ("C", 8, "G", "Ritme-oefening", "ritme"),
    ("C", 9, "F", "Leesreeks 2", "tempo"), ("C", 10, "J", "Herhalingsmix", "mix"),
    ("C", 11, "I", "Tussenliedje 2", "tempo"), ("C", 12, "K", "Leveltest", "test"),
]

# Supported track (about 23 exercises). (sublevel, type, name, mode, help level, optional for fast track)
SUPPORTED = [
    ("A", "A", "Luisteren", "luister", 3, True), ("A", "A", "Handzetting voelen", "voel", 3, True),
    ("A", "A", "Kennismaking", "wacht", 3, False), ("A", "B", "Zien en benoemen", "quiz", 2, False),
    ("A", "H", "Echo", "echo", 3, True), ("A", "C", "Eenzame noot", "wacht", 2, False),
    ("A", "B", "Mini-quiz A", "quiz", 1, False),
    ("B", "D", "Buurparen", "wacht", 2, False), ("B", "D", "Trap", "wacht", 2, False),
    ("B", "H", "Echo van 3 noten", "echo", 3, True), ("B", "F", "Leesreeks 1", "wacht", 2, False),
    ("B", "I", "Mini-liedje", "wacht", 2, False), ("B", "I", "Liedje in stukjes", "wacht", 2, True),
    ("B", "E", "Sprongen", "wacht", 1, False), ("B", "B", "Mini-quiz B", "quiz", 1, False),
    ("C", "G", "Ritme klappen", "ritme", 2, True), ("C", "I", "Tempotrap", "tempotrap", 2, False),
    ("C", "I", "Tweede liedje in stukjes", "wacht", 2, True), ("C", "F", "Leesreeks 2", "tempo", 1, False),
    ("C", "J", "Herhalingsmix", "mix", 1, False), ("C", "I", "Liedje met meespeelbegeleiding", "meespelen", 1, False),
    ("C", "L", "Liedjesronde", "meespelen", 0, False), ("C", "K", "Leveltest", "test", 0, False),
]


def _chunks(bars):
    """Song split into pieces of one to two bars, two pieces joined, then the whole song."""
    pieces = [[i, min(i + 1, bars)] for i in range(1, bars + 1, 2)]
    joined = [[pieces[i][0], pieces[i + 1][1]] for i in range(0, len(pieces) - 1, 2)]
    return pieces + joined + [[1, bars]]


def _lid(level):
    return "L%02d" % int(level)


def known_notes_by_level():
    """Cumulative known MIDI notes per level, per learning hand.

    RH notes accumulate through levels 1-16 (the G-position levels add to the set), LH notes through 17-24;
    from level 25 on both hand sets are known.
    """
    rh, lh, out = set(), set(), {}
    for lv in L:
        notes = {N.midi(n) for n in lv["nieuw_noten"]}
        if lv["hand"] == "RH":
            rh |= notes
        elif lv["hand"] == "LH":
            lh |= notes
        out[lv["id"]] = dict(RH=sorted(rh), LH=sorted(lh))
    return out


def _exercise_generator(level, ex_type, known):
    """Generator parameters (reading, rhythm, echo, quiz) for exercises with a generator."""
    notes = known[level["id"]][level["hand"]] if level["hand"] in ("RH", "LH") else []
    pos = level["positie"]
    if level["inhoud_status"] != "volledig" or not notes:
        return None
    if ex_type in ("F", "D", "E", "J"):
        return dict(noten=notes, maten=4, maatsoort="4/4", max_stap=2 if ex_type != "E" else 4,
                    ritmes=[["k", "k", "h"], ["h", "k", "k"], ["w"], ["k", "k", "k", "k"]],
                    begin_op=notes[0], einde_op=notes[0], positie=pos)
    if ex_type == "G":
        return dict(maten=4, maatsoort="4/4", ritmes=[["k", "k", "h"], ["h", "k", "k"], ["w"], ["k", "k", "k", "k"]])
    if ex_type in ("H",):
        return dict(noten=notes, lengtes=[2, 3], positie=pos)
    if ex_type in ("A", "B", "C"):
        return dict(noten=[N.midi(n) for n in level["nieuw_noten"]] or notes, positie=pos)
    return None


def build_levels(library_ids):
    known = known_notes_by_level()
    out = []
    for lv in L:
        phase = lv["fase"]
        spec = dict(
            id=lv["id"], fase=phase, naam=lv["naam"], hand=lv["hand"],
            positie=POSITIONS[lv["positie"]] if lv["positie"] in POSITIONS else None,
            positie_sleutel=lv["positie"],
            nieuw=dict(noten=[N.midi(n) for n in lv["nieuw_noten"]], begrippen=lv["begrippen"]),
            bekende_noten=known[lv["id"]]["RH"] if lv["hand"] == "RH" else
            known[lv["id"]]["LH"] if lv["hand"] == "LH" else sorted(set(known[lv["id"]]["RH"]) | set(known[lv["id"]]["LH"])),
            starttempo=lv["starttempo"], starttempo_ondersteund=lv["starttempo"] - 15,
            drempel=80, liedjes=lv["liedjes"], inhoud_status=lv["inhoud_status"], let_op=lv["hint"],
            sublevels=["A", "B", "C"],
        )
        for sid in lv["liedjes"]:
            assert sid in library_ids, "unknown song %s in level %s" % (sid, lv["id"])
        out.append(spec)
    return out


def phase0_levels():
    out = []
    for id_, name, what, measure, scored in PHASE0:
        out.append(dict(id=id_, fase=0, naam=name, hand="RH", positie=None, positie_sleutel=None,
                        nieuw=dict(noten=[], begrippen=[name.lower()]), bekende_noten=[], starttempo=60,
                        starttempo_ondersteund=45, drempel=80 if scored else 0, liedjes=[],
                        inhoud_status="volledig", let_op=None, sublevels=["A"], meting=measure, doet=what,
                        gescoord=scored))
    return out


def build_exercises(levels, songs_by_id):
    """Exercises for both tracks of every level (phase 0: one per level)."""
    known = known_notes_by_level()
    exercises = []
    for lv in phase0_levels():
        exercises.append(dict(id="L%s-0A-01" % lv["id"].replace(".", ""), level=lv["id"], sublevel="A", spoor="snel",
                              type="A", naam=lv["naam"], modus="wacht" if lv["gescoord"] else "afvinken",
                              hulpniveau_standaard=3, generator=None, liedje=None, meting=lv["meting"],
                              beschrijving=lv["doet"], optioneel_voor_snel_spoor=False))
    by_id = {lv["id"]: lv for lv in L}
    for lv in levels:
        base = by_id[lv["id"]]
        songs = lv["liedjes"]
        # --- fast track: the 12 template exercises
        song_i = 0
        for sub, nr, ex_type, name, mode in TEMPLATE:
            ex = dict(id="%s-%s%s-S%02d" % (_lid(lv["id"]), lv["id"], sub, nr), level=lv["id"], sublevel=sub,
                      spoor="snel", type=ex_type, naam=name, modus=mode,
                      hulpniveau_standaard=2 if sub != "C" else 1,
                      generator=_exercise_generator(base, ex_type, known), liedje=None, tempo=lv["starttempo"],
                      optioneel_voor_snel_spoor=False)
            if ex_type == "I":
                if songs:
                    ex["liedje"] = songs[min(song_i, len(songs) - 1)]
                    song_i += 1
                else:
                    ex["liedje"] = None
                    ex["opmerking"] = "geen liedje beschikbaar: eigen mini-stukje of nog te schrijven"
            if ex_type == "K":
                ex["drempel"] = 80
                ex["melodieen"] = 3
            exercises.append(ex)
        # --- supported track
        counter = {"A": 0, "B": 0, "C": 0}
        song_i = 0
        for sub, ex_type, name, mode, help_level, optional in SUPPORTED:
            counter[sub] += 1
            ex = dict(id="%s-%s%s-%02d" % (_lid(lv["id"]), lv["id"], sub, counter[sub]), level=lv["id"], sublevel=sub,
                      spoor="ondersteund", type=ex_type, naam=name, modus=mode, hulpniveau_standaard=help_level,
                      generator=_exercise_generator(base, ex_type, known), liedje=None,
                      tempo=lv["starttempo_ondersteund"], optioneel_voor_snel_spoor=optional)
            if ex_type in ("I", "L") and songs:
                idx = min(song_i if name != "Liedjesronde" else 0, len(songs) - 1)
                ex["liedje"] = songs[idx]
                if name in ("Liedje in stukjes", "Tweede liedje in stukjes"):
                    sid = songs[idx]
                    vers = [v for v in songs_by_id.get(sid, []) if v["hand"] == lv["hand"]]
                    if vers:
                        ex["stukjes"] = _chunks(int(round(vers[0]["maten"])))
                    song_i += 1
            if name == "Tempotrap" and songs:
                ex["tempotrap"] = [round(f * 100) for f in rules.TEMPO_LADDER]
            if name == "Mini-liedje" and songs:
                ex["stukjes"] = [[1, 1]]
            if name == "Herhalingsmix":
                ex["items"] = 6
            if name in ("Mini-quiz A", "Mini-quiz B"):
                ex["vragen"] = 5
                ex["drempel"] = 80
            if name == "Leveltest":
                ex["drempel"] = 80
                ex["melodieen"] = 3
                ex["structuur"] = [2, 1]  # two unknown melodies in one block, then a third
            if name == "Kennismaking":
                ex["herhalingen"] = 10
            if name == "Echo" or name == "Echo van 3 noten":
                ex["lengtes"] = [2, 3] if name == "Echo" else [3]
            exercises.append(ex)
    return exercises


def version_index():
    """{song id: [ {level, hand, positie, maten, ...} ]} for the melodies that exist."""
    idx = {}
    for v in S.all_versions():
        idx.setdefault(v["song"], []).append(dict(
            label=v["label"], level=v["level"], hand=v["hand"], positie=v["position"], maten=S.bars_of(v),
            midi="midi/%s/%s.mid" % (S.level_dir(v), S.file_stem(v)),
            annotatie="annotaties/%s/%s.json" % (S.level_dir(v), S.file_stem(v)),
            maatsoort="%d/%d" % v["time"], toonsoort="C", noten=sum(1 for _h, part in S.parts_of(v) for n in part if n[0] is not None)))
    return idx


def _assign_technique_songs(pieces):
    """Attach the technique pieces to their levels (and give levels with pieces full content)."""
    by_id = {lv["id"]: lv for lv in L}
    extra = {"32": ["ode-to-joy-bourdon", "jingle-bells-kwartbas"],
             # level 60: the final exam combines pieces that exist (document: five pieces, scales, reading, ear, blues)
             "60": ["blues-in-c", "toonladder-c-twee-octaven", "blad-lezen-1", "naspelen-op-gehoor", "call-en-response"]}
    for pc in pieces:
        extra.setdefault(str(pc["level"]), [])
        if pc["song"] not in extra[str(pc["level"])]:
            extra[str(pc["level"])].append(pc["song"])
    for lid, songs in extra.items():
        lv = by_id[lid]
        for sid in songs:
            if sid not in lv["liedjes"]:
                lv["liedjes"].append(sid)
        lv["inhoud_status"] = "volledig"


def build_curriculum():
    vidx = version_index()
    from . import technique
    pieces = technique.pieces()
    seen, tech = set(), []
    for pc in pieces:
        if pc["song"] not in seen:
            seen.add(pc["song"])
            tech.append((pc["song"], pc["title"].split(",")[0] if pc["label"] != "beide" else pc["title"], pc["level"]))
    library = build_library(vidx, tech)
    _assign_technique_songs(pieces)
    library_ids = {s["id"] for s in library}
    songs_by_id = {sid: vers for sid, vers in vidx.items()}
    levels = phase0_levels() + build_levels(library_ids)
    exercises = build_exercises([lv for lv in levels if lv["fase"] >= 1], songs_by_id)
    return {
        "versie": CURRICULUM_VERSION,
        "taal": "nl",
        "fases": PHASES,
        "levels": levels,
        "oefeningen": exercises,
        "liedjes": library,
        "mini_concerten": MINI_CONCERTS,
        "badges": [dict(id=i, naam=n, level=lv) for i, n, lv in BADGES],
        "regels": rules_block(),
        "posities": POSITIONS,
    }


def rules_block():
    """Switching rules, help fading and thresholds exactly as in the document's JSON extension."""
    return {
        "sterren": {"3": 95, "2": 80, "1": 60},
        "tempo": {"verhoog_na": {"aantal": 2, "drempel": 90, "bpm": 5}, "verlaag_onder": {"drempel": 60, "bpm": 10}},
        "tempotrap": [int(f * 100) for f in rules.TEMPO_LADDER],
        "schakelregels": [
            {"als": "twee_opeenvolgend_onder", "drempel": 70, "dan": "ondersteund"},
            {"als": "remedies_in_sublevel_meer_dan", "aantal": 1, "dan": "ondersteund"},
            {"als": "drie_opeenvolgend_boven", "drempel": 90, "dan": "sla_optioneel_over"},
            {"als": "leveltest_onder", "drempel": 60, "dan": "herhaal_c_ondersteund"},
            {"als": "twee_goede_levels_ondersteund", "dan": "stel_snel_spoor_voor"},
        ],
        "hulp": {
            "afbouw_na": {"aantal": 2, "drempel": 85}, "opbouw_na": {"drempel": 60},
            "niveaus": {str(k): v for k, v in rules.HELP_TABLE.items()},
        },
        "herhalingsdozen": {"snel": {str(k): v for k, v in rules.BOX_DAYS_FAST.items()},
                            "ondersteund": {str(k): v for k, v in rules.BOX_DAYS_SUPPORTED.items()}},
        "opwarming": {"doorgaan": 80, "korte_remedie": 60, "max_rondes": 2},
    }
