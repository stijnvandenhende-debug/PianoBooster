"""Note names <-> MIDI numbers. Middle C = C4 = 60 (see docs/leerschema.md)."""
import re

_BASE = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
_NAMES_SHARP = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
_NAMES_FLAT = ["C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"]
# Fixed-do solfege (C = do), Dutch/Flemish usage.
SOLFEGE = {"C": "do", "D": "re", "E": "mi", "F": "fa", "G": "sol", "A": "la", "B": "si"}
WHITE_PCS = (0, 2, 4, 5, 7, 9, 11)

_RE = re.compile(r"^([A-G])([#b]?)(-?\d)$")


def midi(note_name):
    """'C4' -> 60, 'F#4' -> 66, 'Bb4' -> 70."""
    m = _RE.match(note_name)
    if not m:
        raise ValueError("bad note name: %r" % note_name)
    letter, acc, octave = m.groups()
    pc = _BASE[letter] + (1 if acc == "#" else -1 if acc == "b" else 0)
    return 12 * (int(octave) + 1) + pc


def name(number, flats=False):
    """60 -> 'C4'."""
    table = _NAMES_FLAT if flats else _NAMES_SHARP
    return "%s%d" % (table[number % 12], number // 12 - 1)


def solfege(number):
    """Fixed-do name for a MIDI number, e.g. 64 -> 'mi', 66 -> 'fa#'."""
    n = name(number)
    acc = "#" if "#" in n else ""
    return SOLFEGE[n[0]] + acc


def is_white(number):
    return number % 12 in WHITE_PCS


def white_index(number):
    """Diatonic (white-key) index so that one 'step' is the next white key."""
    pc = number % 12
    if pc not in WHITE_PCS:
        raise ValueError("not a white key: %d" % number)
    return (number // 12) * 7 + WHITE_PCS.index(pc)
