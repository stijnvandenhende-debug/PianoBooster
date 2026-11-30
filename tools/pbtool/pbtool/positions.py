"""Hand positions (five-finger positions) and finger lookup.

A position maps finger (1-5) to a MIDI note. `extras` are stretch notes that are
played without moving the hand (e.g. A4 with the little finger in the C position).
"""
from . import notes as N


def _pos(name, hand, fingers, extras=None, label=None):
    return {
        "naam": name, "hand": hand, "label": label or name,
        "vingers": {str(f): N.midi(n) for f, n in fingers.items()},
        "extra": {N.midi(n): f for n, f in (extras or {}).items()},
    }


POSITIONS = {
    # Right hand
    "C-RH": _pos("C-positie", "RH", {1: "C4", 2: "D4", 3: "E4", 4: "F4", 5: "G4"}, {"A4": 5}),
    "G-RH": _pos("G-positie", "RH", {1: "G4", 2: "A4", 3: "B4", 4: "C5", 5: "D5"}),
    "D-RH": _pos("D-positie", "RH", {1: "D4", 2: "E4", 3: "F#4", 4: "G4", 5: "A4"}),
    "F-RH": _pos("F-positie", "RH", {1: "F4", 2: "G4", 3: "A4", 4: "Bb4", 5: "C5"}),
    "A-RH": _pos("A-positie", "RH", {1: "A4", 2: "B4", 3: "C5", 4: "D5", 5: "E5"}, {"D#5": 4}),
    # Descending C major scale fingering (level 12): 5-4-3-2-1 then 3-2-1.
    "C-RH-OCT": _pos("C-toonladder dalend", "RH", {1: "C4", 2: "D4", 3: "E4", 4: "F4", 5: "G4"},
                     {"C5": 5, "B4": 4, "A4": 3, "G4": 2, "F4": 1, "E4": 3, "D4": 2, "C4": 1}),
    # Left hand (little finger left, thumb right)
    "C-LH": _pos("C-positie (laag)", "LH", {5: "C3", 4: "D3", 3: "E3", 2: "F3", 1: "G3"}, {"A3": 1}),
}


def finger_for(position_name, pitch):
    pos = POSITIONS[position_name]
    if pitch in pos["extra"]:  # explicit overrides (stretch notes, scale fingerings) win
        return pos["extra"][pitch]
    for f, note in pos["vingers"].items():
        if note == pitch:
            return int(f)
    raise ValueError("pitch %d (%s) is outside position %s" % (pitch, N.name(pitch), position_name))


def range_of(position_name):
    pos = POSITIONS[position_name]
    notes = list(pos["vingers"].values()) + list(pos["extra"].keys())
    return min(notes), max(notes)
