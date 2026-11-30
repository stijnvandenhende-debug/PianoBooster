"""Technical pieces written out in docs/leerschema.md: scales, five-finger positions, intervals,
chords, inversions and accompaniment patterns, and two-hand exercises.

These are not songs: they are exercises built from facts (note names and the fingerings printed in the
document), so they are our own work (CC BY 4.0) with rights status 'vrij'. Every piece is a version
with one track per hand: the right hand is track 1, the left hand track 2.

Piece structure: dict(song, title, level, label, time, parts=[dict(hand, notes=[(pitch|[pitches]|None, beats, finger|[fingers]|None)])]).
"""
from . import notes as N

MAJOR = (2, 2, 1, 2, 2, 2, 1)
MINOR_NAT = (2, 1, 2, 2, 1, 2, 2)
MINOR_HARM = (2, 1, 2, 2, 1, 3, 1)

# (key name, root RH, steps, RH fingers up, LH fingers up) - from the table "Vingerzettingen (een octaaf, stijgend)"
STD_RH = (1, 2, 3, 1, 2, 3, 4, 5)
STD_LH = (5, 4, 3, 2, 1, 3, 2, 1)
SCALES = [
    ("c-groot", "C groot", "C4", MAJOR, STD_RH, STD_LH),
    ("g-groot", "G groot", "G4", MAJOR, STD_RH, STD_LH),
    ("d-groot", "D groot", "D4", MAJOR, STD_RH, STD_LH),
    ("a-groot", "A groot", "A4", MAJOR, STD_RH, STD_LH),
    ("e-groot", "E groot", "E4", MAJOR, STD_RH, STD_LH),
    ("f-groot", "F groot", "F4", MAJOR, (1, 2, 3, 4, 1, 2, 3, 4), STD_LH),
    ("bes-groot", "Bb groot", "Bb4", MAJOR, (4, 1, 2, 3, 1, 2, 3, 4), (3, 2, 1, 4, 3, 2, 1, 3)),
    ("es-groot", "Eb groot", "Eb4", MAJOR, (3, 1, 2, 3, 4, 1, 2, 3), (3, 2, 1, 4, 3, 2, 1, 3)),
    ("a-klein-natuurlijk", "A klein (natuurlijk)", "A4", MINOR_NAT, STD_RH, STD_LH),
    ("a-klein-harmonisch", "A klein (harmonisch)", "A4", MINOR_HARM, STD_RH, STD_LH),
    ("e-klein-natuurlijk", "E klein (natuurlijk)", "E4", MINOR_NAT, STD_RH, STD_LH),
    ("d-klein-natuurlijk", "D klein (natuurlijk)", "D4", MINOR_NAT, STD_RH, STD_LH),
]
SCALE_LEVEL = {"c-groot": 11, "g-groot": 41, "f-groot": 42, "d-groot": 43, "a-klein-natuurlijk": 44,
               "a-klein-harmonisch": 44, "e-klein-natuurlijk": 45, "d-klein-natuurlijk": 45,
               "a-groot": 46, "e-groot": 46, "bes-groot": 47, "es-groot": 47}


def _scale_pitches(root, steps):
    out = [root]
    for st in steps:
        out.append(out[-1] + st)
    return out


def scale_notes(root, steps, fingers, beats=1.0, descending=True):
    """Up (and back down) one octave with the given ascending fingering."""
    pitches = _scale_pitches(root, steps)
    up = [(p, beats, f) for p, f in zip(pitches, fingers)]
    if not descending:
        return up
    down = [(p, beats, f) for p, f in zip(reversed(pitches[:-1]), reversed(fingers[:-1]))]
    return up + down


def _n(name, beats=1.0, finger=None):
    return (N.midi(name), beats, finger)


def _chord(names, beats, fingers):
    return ([N.midi(x) for x in names], beats, list(fingers))


def _piece(song, title, level, label, time, parts, notes=None):
    """Build a version; every part is padded with a rest to whole bars and all parts to the same length."""
    bar = time[0] * 4.0 / time[1]
    totals = [sum(n[1] for n in part["notes"]) for part in parts]
    import math
    target = max(math.ceil(t / bar - 1e-9) for t in totals) * bar
    for part, total in zip(parts, totals):
        if target - total > 1e-9:
            part["notes"] = list(part["notes"]) + [(None, target - total, None)]
    return dict(song=song, title=title, level=level, label=label, time=time, parts=parts,
                notes=parts[0]["notes"])


def _rh(notes):
    return dict(hand="RH", notes=notes)


def _lh(notes):
    return dict(hand="LH", notes=notes)


def rest(beats):
    return (None, beats, None)


def pieces():
    """All technique pieces as version dicts (same keys the songs module returns)."""
    out = []

    # ---- level 11 / 12 .. 15: right hand technique
    for key, title, root, steps, rhf, lhf in SCALES:
        lvl = SCALE_LEVEL[key]
        root_n = N.midi(root)
        rh = scale_notes(root_n, steps, rhf)
        lh = scale_notes(root_n - 12, steps, lhf)
        if key == "c-groot":
            out.append(_piece("toonladder-" + key, "Toonladder %s, rechterhand" % title, 11, "RH", (4, 4), [_rh(rh)]))
            out.append(_piece("toonladder-" + key, "Toonladder %s, linkerhand" % title, 23, "LH", (4, 4), [_lh(lh)]))
            out.append(_piece("toonladder-" + key, "Toonladder %s, beide handen" % title, 25, "beide", (4, 4),
                              [_rh(rh), _lh(lh)]))
        else:
            out.append(_piece("toonladder-" + key, "Toonladder %s, beide handen" % title, lvl, "beide", (4, 4),
                              [_rh(rh), _lh(lh)]))
    out.append(_piece("vijfvingerpositie-d", "D-positie met F#", 13, "RH", (4, 4), [_rh(
        [_n(x, 1, f) for x, f in (("D4", 1), ("E4", 2), ("F#4", 3), ("G4", 4), ("A4", 5), ("G4", 4), ("F#4", 3),
                                  ("E4", 2), ("D4", 1))] + [rest(3)])]))
    out.append(_piece("vijfvingerpositie-f", "F-positie met Bb", 14, "RH", (4, 4), [_rh(
        [_n(x, 1, f) for x, f in (("F4", 1), ("G4", 2), ("A4", 3), ("Bb4", 4), ("C5", 5), ("Bb4", 4), ("A4", 3),
                                  ("G4", 2), ("F4", 1))] + [rest(3)])]))
    # chromatic start (level 15). The fingering "1-2-3" in the document is ambiguous: marked for review.
    out.append(_piece("chromatisch-begin", "Chromatisch: C C# D D# E", 15, "RH", (4, 4), [_rh(
        [_n(x, 1, f) for x, f in (("C4", 1), ("C#4", 3), ("D4", 1), ("D#4", 3), ("E4", 1), ("D#4", 3), ("D4", 1),
                                  ("C#4", 3), ("C4", 1))] + [rest(3)])]))

    # ---- level 24: left-hand bass patterns
    c3, g3, e3 = "C3", "G3", "E3"
    out.append(_piece("basnoten-grondtoon-kwint", "Grondtoon en kwint", 24, "LH", (4, 4), [_lh(
        [_n(c3, 4, 5), _n(g3, 4, 1), _n(c3, 4, 5), _n(g3, 4, 1)]
        + [_n(c3, 2, 5), _n(g3, 2, 1), _n(c3, 2, 5), _n(g3, 2, 1)]
        + [_n(x, 1, f) for x, f in ((c3, 5), (g3, 1), (c3, 5), (g3, 1))] * 2)]))
    out.append(_piece("bourdon-c3", "Bourdon op C", 24, "LH", (4, 4), [_lh([_n(c3, 4, 5)] * 4)]))
    out.append(_piece("gebroken-akkoord-c-links", "Gebroken akkoord C, linkerhand", 24, "LH", (4, 4), [_lh(
        [_n(x, 1, f) for x, f in ((c3, 5), (e3, 3), (g3, 1), (e3, 3))] * 4)]))

    # ---- phase 4: both hands (from the table of levels 25-32)
    five_up = ["C4", "D4", "E4", "F4", "G4"]
    five_down = ["C3", "D3", "E3", "F3", "G3"]
    rh_f = (1, 2, 3, 4, 5)
    lh_f = (5, 4, 3, 2, 1)
    out.append(_piece("octaven-samen", "Octaven samen: C D E F G", 25, "beide", (4, 4), [
        _rh([_n(x, 1, f) for x, f in zip(five_up + five_up[-2::-1], rh_f + rh_f[-2::-1])] + [rest(3)]),
        _lh([_n(x, 1, f) for x, f in zip(five_down + five_down[-2::-1], lh_f + lh_f[-2::-1])] + [rest(3)])]))
    out.append(_piece("spiegelbeweging", "Spiegelbeweging: RH omhoog, LH omlaag", 26, "beide", (4, 4), [
        _rh([_n(x, 1, f) for x, f in zip(five_up + five_up[-2::-1], rh_f + rh_f[-2::-1])] + [rest(3)]),
        _lh([_n(x, 1, f) for x, f in zip(list(reversed(five_down)) + list(reversed(five_down))[-2::-1],
                                         rh_f + rh_f[-2::-1])] + [rest(3)])]))
    from . import technique_more as more  # local import: that module uses helpers defined here
    more.two_hand(out)
    more.chords(out)
    more.phase6(out)
    from . import technique_extra as extra
    extra.early(out)
    extra.advanced(out)
    return out
