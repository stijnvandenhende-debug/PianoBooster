"""Melodies and exercises written out in docs/leerschema.md.

Notation of a note token:  PITCH:BEATS   e.g. "E4:1", "C4:2", "R:1" (rest).
Beats are quarter notes. Fingers are NOT written here: they are derived from the
hand position (see positions.py) and checked against the finger strings of the
document in tests/test_songs.py. Every melody is flagged for human review
(docs/te-controleren.md); rhythms were not spelled out for all of them in the doc.
"""
from . import notes as N
from .positions import finger_for

# Finger strings exactly as printed in the document (used by the tests).
DOC_FINGERS = {
    ("hot-cross-buns", "RH"): "3 2 1 3 2 1 1 1 1 1 2 2 2 2 3 2 1",
    ("au-clair-de-la-lune", "RH"): "1 1 1 2 3 2 1 3 2 2 1",
    ("mary-had-a-little-lamb", "RH"): "3 2 1 2 3 3 3 2 2 2 3 5 5 3 2 1 2 3 3 3 3 2 2 3 2 1",
    ("jingle-bells-refrein", "RH"): "3 3 3 3 3 3 3 5 1 2 3",
    ("ode-to-joy", "RH"): "3 3 4 5 5 4 3 2 1 1 2 3 3 2 2 3 3 4 5 5 4 3 2 1 1 2 3 2 1 1",
    ("lightly-row", "RH"): "5 3 3 4 2 2 1 2 3 4 5 5 5 5 3 3 4 2 2 1 3 5 5 1",
    ("frere-jacques-deel-1", "RH"): "1 2 3 1 1 2 3 1 3 4 5 3 4 5",
    ("twinkle-twinkle", "RH"): "1 1 5 5 5 5 5 4 4 3 3 2 2 1 5 5 4 4 3 3 2 5 5 4 4 3 3 2 1 1 5 5 5 5 5 4 4 3 3 2 2 1",
    ("happy-birthday", "RH-G"): "1 1 2 1 4 3 1 1 2 1 5 4",
    ("mary-had-a-little-lamb", "RH-G"): "3 2 1 2 3 3 3 2 2 2 3 5 5 3 2 1 2 3 3 3 3 2 2 3 2 1",
    ("fur-elise-thema", "RH-A"): "5 4 5 4 5 2 4 3 1",
    ("hot-cross-buns", "LH"): "3 4 5 3 4 5 5 5 5 5 4 4 4 4 3 4 5",
    ("au-clair-de-la-lune", "LH"): "5 5 5 4 3 4 5 3 4 4 5",
    ("ode-to-joy", "LH"): "3 3 2 1 1 2 3 4 5 5 4 3 3 4 4",
    ("twinkle-twinkle", "LH"): "5 5 1 1 1 1 1 2 2 3 3 4 4 5 1 1 2 2 3 3 4 1 1 2 2 3 3 4 5 5 1 1 1 1 1 2 2 3 3 4 4 5",
}


def _parse(text):
    out = []
    for tok in text.split():
        if tok.startswith("|"):
            continue
        pitch, beats = tok.split(":")
        out.append((None if pitch == "R" else N.midi(pitch), float(beats)))
    return out


def _clean(text):
    return " ".join(t for t in text.split() if t != "|")


# melody id -> dict(time=(num, den), bars=notation string, review=note)
MELODIES = {
    "hot-cross-buns": dict(
        time=(4, 4),
        notes=_clean("E4:1 D4:1 C4:2 | E4:1 D4:1 C4:2 | C4:1 C4:1 C4:1 C4:1 | "
                     "D4:1 D4:1 D4:1 D4:1 | E4:1 D4:1 C4:2")),
    "au-clair-de-la-lune": dict(
        time=(4, 4),
        notes=_clean("C4:1 C4:1 C4:1 D4:1 | E4:2 D4:2 | C4:1 E4:1 D4:1 D4:1 | C4:4")),
    "mary-had-a-little-lamb": dict(
        time=(4, 4),
        notes=_clean("E4:1 D4:1 C4:1 D4:1 | E4:1 E4:1 E4:2 | D4:1 D4:1 D4:2 | E4:1 G4:1 G4:2 | "
                     "E4:1 D4:1 C4:1 D4:1 | E4:1 E4:1 E4:1 E4:1 | D4:1 D4:1 E4:1 D4:1 | C4:4")),
    "jingle-bells-refrein": dict(
        time=(4, 4),
        notes=_clean("E4:1 E4:1 E4:2 | E4:1 E4:1 E4:2 | E4:1 G4:1 C4:1 D4:1 | E4:4")),
    "ode-to-joy": dict(
        time=(4, 4),
        notes=_clean("E4:1 E4:1 F4:1 G4:1 | G4:1 F4:1 E4:1 D4:1 | C4:1 C4:1 D4:1 E4:1 | E4:1 D4:1 D4:2 | "
                     "E4:1 E4:1 F4:1 G4:1 | G4:1 F4:1 E4:1 D4:1 | C4:1 C4:1 D4:1 E4:1 | D4:1 C4:1 C4:2")),
    "lightly-row": dict(
        time=(4, 4),
        notes=_clean("G4:1 E4:1 E4:2 | F4:1 D4:1 D4:2 | C4:1 D4:1 E4:1 F4:1 | G4:1 G4:1 G4:2 | "
                     "G4:1 E4:1 E4:2 | F4:1 D4:1 D4:2 | C4:1 E4:1 G4:1 G4:1 | C4:4")),
    "frere-jacques-deel-1": dict(
        time=(4, 4),
        notes=_clean("C4:1 D4:1 E4:1 C4:1 | C4:1 D4:1 E4:1 C4:1 | E4:1 F4:1 G4:2 | E4:1 F4:1 G4:2")),
    "frere-jacques": dict(
        time=(4, 4),
        notes=_clean("C4:1 D4:1 E4:1 C4:1 | C4:1 D4:1 E4:1 C4:1 | E4:1 F4:1 G4:2 | E4:1 F4:1 G4:2 | "
                     "G4:0.5 A4:0.5 G4:0.5 F4:0.5 E4:1 C4:1 | G4:0.5 A4:0.5 G4:0.5 F4:0.5 E4:1 C4:1")),
    "twinkle-twinkle": dict(
        time=(4, 4),
        notes=_clean("C4:1 C4:1 G4:1 G4:1 | A4:1 A4:1 G4:2 | F4:1 F4:1 E4:1 E4:1 | D4:1 D4:1 C4:2 | "
                     "G4:1 G4:1 F4:1 F4:1 | E4:1 E4:1 D4:2 | G4:1 G4:1 F4:1 F4:1 | E4:1 E4:1 D4:2 | "
                     "C4:1 C4:1 G4:1 G4:1 | A4:1 A4:1 G4:2 | F4:1 F4:1 E4:1 E4:1 | D4:1 D4:1 C4:2")),
    "alle-eendjes": dict(
        time=(4, 4),
        notes=_clean("C4:1 D4:1 E4:1 F4:1 | G4:2 G4:2 | A4:1 A4:1 A4:1 A4:1 | G4:4 | "
                     "F4:1 F4:1 F4:1 F4:1 | E4:2 E4:2 | D4:1 D4:1 D4:1 D4:1 | C4:4")),
    # Level 3-4 helper stuff
    "ritme-raadspel-jingle": dict(
        time=(4, 4),
        notes=_clean("C4:1 C4:1 C4:2 | C4:1 C4:1 C4:2")),
    "ritme-raadspel-g3": dict(
        time=(4, 4),
        notes=_clean("G3:1 G3:1 G3:2 | G3:1 G3:1 G3:2")),
    "regendruppels": dict(
        time=(4, 4),
        notes=_clean("C4:1 D4:1 C4:1 D4:1 | C4:1 D4:1 C4:1 R:1")),
    "echo": dict(
        time=(4, 4),
        notes=_clean("C4:1 C4:1 D4:1 D4:1 | C4:1 C4:1 D4:1 D4:1")),
    # Level 8-9 (G position, 3/4)
    "happy-birthday": dict(
        time=(3, 4),
        notes=_clean("G4:0.5 G4:0.5 A4:1 G4:1 | C5:2 B4:1 | G4:0.5 G4:0.5 A4:1 G4:1 | D5:2 C5:1")),
    "happy-birthday-regel-1": dict(
        time=(3, 4),
        notes=_clean("G4:0.5 G4:0.5 A4:1 G4:1 | C5:2 B4:1")),
    "mary-had-a-little-lamb-g": dict(
        time=(4, 4),
        notes=_clean("B4:1 A4:1 G4:1 A4:1 | B4:1 B4:1 B4:2 | A4:1 A4:1 A4:2 | B4:1 D5:1 D5:2 | "
                     "B4:1 A4:1 G4:1 A4:1 | B4:1 B4:1 B4:1 B4:1 | A4:1 A4:1 B4:1 A4:1 | G4:4")),
    # Level 12: descending scale, first line of Joy to the World (simplified)
    "joy-to-the-world-regel-1": dict(
        time=(4, 4),
        notes=_clean("C5:1 B4:1 A4:1 G4:1 | F4:1 E4:1 D4:1 C4:1")),
    # Level 16: Fur Elise theme, first phrase (3/4 with eighth notes)
    "fur-elise-thema": dict(
        time=(3, 4),
        notes=_clean("E5:0.5 D#5:0.5 E5:0.5 D#5:0.5 E5:0.5 B4:0.5 | D5:0.5 C5:0.5 A4:2")),
}

# (song id, label, melody id, hand, position name, octave shift, level first available)
VERSIONS = [
    ("hot-cross-buns", "RH", "hot-cross-buns", "RH", "C-RH", 0, 3),
    ("au-clair-de-la-lune", "RH", "au-clair-de-la-lune", "RH", "C-RH", 0, 3),
    ("mary-had-a-little-lamb", "RH", "mary-had-a-little-lamb", "RH", "C-RH", 0, 4),
    ("jingle-bells-refrein", "RH", "jingle-bells-refrein", "RH", "C-RH", 0, 4),
    ("ode-to-joy", "RH", "ode-to-joy", "RH", "C-RH", 0, 5),
    ("lightly-row", "RH", "lightly-row", "RH", "C-RH", 0, 5),
    ("frere-jacques-deel-1", "RH", "frere-jacques-deel-1", "RH", "C-RH", 0, 5),
    ("frere-jacques", "RH", "frere-jacques", "RH", "C-RH", 0, 6),
    ("twinkle-twinkle", "RH", "twinkle-twinkle", "RH", "C-RH", 0, 6),
    ("alle-eendjes", "RH", "alle-eendjes", "RH", "C-RH", 0, 6),
    ("ritme-raadspel", "RH", "ritme-raadspel-jingle", "RH", "C-RH", 0, 1),
    ("regendruppels", "RH", "regendruppels", "RH", "C-RH", 0, 2),
    ("echo-stukje", "RH", "echo", "RH", "C-RH", 0, 2),
    ("happy-birthday", "RH-G-regel-1", "happy-birthday-regel-1", "RH", "G-RH", 0, 8),
    ("happy-birthday", "RH-G", "happy-birthday", "RH", "G-RH", 0, 9),
    ("mary-had-a-little-lamb", "RH-G", "mary-had-a-little-lamb-g", "RH", "G-RH", 0, 9),
    ("joy-to-the-world-regel-1", "RH", "joy-to-the-world-regel-1", "RH", "C-RH-OCT", 0, 12),
    ("fur-elise-thema", "RH-A", "fur-elise-thema", "RH", "A-RH", 0, 16),
    ("ritme-raadspel", "LH", "ritme-raadspel-g3", "LH", "C-LH", 0, 17),
    ("hot-cross-buns", "LH", "hot-cross-buns", "LH", "C-LH", -12, 21),
    ("au-clair-de-la-lune", "LH", "au-clair-de-la-lune", "LH", "C-LH", -12, 21),
    ("mary-had-a-little-lamb", "LH", "mary-had-a-little-lamb", "LH", "C-LH", -12, 21),
    ("jingle-bells-refrein", "LH", "jingle-bells-refrein", "LH", "C-LH", -12, 21),
    ("ode-to-joy", "LH", "ode-to-joy", "LH", "C-LH", -12, 21),
    ("lightly-row", "LH", "lightly-row", "LH", "C-LH", -12, 21),
    ("frere-jacques-deel-1", "LH", "frere-jacques-deel-1", "LH", "C-LH", -12, 21),
    ("twinkle-twinkle", "LH", "twinkle-twinkle", "LH", "C-LH", -12, 22),
    ("frere-jacques", "LH", "frere-jacques", "LH", "C-LH", -12, 22),
    ("alle-eendjes", "LH", "alle-eendjes", "LH", "C-LH", -12, 22),
]


def file_stem(version):
    """File name stem, e.g. hot_cross_buns_rh or happy_birthday_rh_g_regel_1."""
    label = version["label"].lower().replace("-", "_")
    return "%s_%s" % (version["song"].replace("-", "_"), label)


def level_dir(version):
    return "L%02d" % version["level"]


def melody_notes(melody_id, shift=0):
    """Return [(pitch|None, beats)] for a melody, shifted by `shift` semitones."""
    raw = _parse(MELODIES[melody_id]["notes"])
    return [(p + shift if p is not None else None, b) for p, b in raw]


def build_version(song_id, label, melody_id, hand, position, shift, level):
    """Return a fully specified version: notes with fingers, time signature."""
    seq = melody_notes(melody_id, shift)
    annotated = []
    for pitch, beats in seq:
        finger = None if pitch is None else finger_for(position, pitch)
        annotated.append((pitch, beats, finger))
    return {
        "song": song_id, "label": label, "melody": melody_id, "hand": hand,
        "position": position, "level": level,
        "time": MELODIES[melody_id]["time"], "notes": annotated,
    }


def all_versions():
    """Melody versions of the document plus the technique pieces (scales, chords, patterns)."""
    from . import technique
    out = [build_version(*v) for v in VERSIONS]
    for piece in technique.pieces():
        hand = piece["label"] if piece["label"] in ("RH", "LH") else "beide"
        out.append(dict(song=piece["song"], label=piece["label"], melody=None, hand=hand, position="",
                        level=piece["level"], time=piece["time"], notes=piece["notes"], parts=piece["parts"],
                        title=piece["title"]))
    return out


def parts_of(version):
    """[(hand, notes)] for a version; melody versions have a single part."""
    if "parts" in version:
        return [(p["hand"], p["notes"]) for p in version["parts"]]
    return [(version["hand"], version["notes"])]


def bars_of(version):
    num, den = version["time"]
    return max(sum(n[1] for n in notes) for _h, notes in parts_of(version)) / (num * 4 / den)
