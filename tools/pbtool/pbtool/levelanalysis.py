"""Automatic level estimation of a song ("richtniveau"), after the table in the section
'Automatische niveau-indeling van liedjes' of docs/leerschema.md.

The result is a suggestion; an editor can adjust it. Only note content, range, time
signature and simultaneity are analysed (pedal, dynamics and chord symbols need more input).
"""
from . import midi as M
from . import notes as N

_C_D_E = {60, 62, 64}
_C_G = {60, 62, 64, 65, 67}
_C_A = _C_G | {69}
_G_POS = {67, 69, 71, 72, 74}


def level_of_pitches(pitches, time_sig=(4, 4), simultaneous=0, both_hands=False):
    """Return (level, reasons) for a set of MIDI pitches."""
    notes = set(pitches)
    reasons = []
    if not notes:
        return 3, ["no notes"]
    lo, hi = min(notes), max(notes)
    accidentals = {n % 12 for n in notes if not N.is_white(n)}
    level = 3

    def need(lv, why):
        nonlocal level
        if lv > level:
            level = lv
        reasons.append("%s -> level %d" % (why, lv))

    if hi < 60:  # left hand only
        lh_by_level = [(17, {55}), (18, {53, 55}), (19, {52, 53, 55}), (20, {50, 52, 53, 55}),
                       (21, {48, 50, 52, 53, 55}), (22, {48, 50, 52, 53, 55, 57})]
        lv = 23
        for cand, allowed in lh_by_level:
            if notes <= allowed:
                lv = cand
                break
        need(lv, "left hand only, lowest note %s" % N.name(lo))
    else:
        if notes <= _C_D_E:
            need(3, "only C D E")
        elif notes <= (_C_D_E | {67}):
            need(4, "C D E G")
        elif notes <= _C_G:
            need(5, "C D E F G")
        elif notes <= _C_A:
            need(6, "C to A (stretch of the little finger)")
        elif notes <= (_C_A | _G_POS):
            top = max(notes)
            need(7 if top <= 71 else 8 if top <= 72 else 9, "G position up to %s" % N.name(top))
        elif lo < 60 and hi <= 76:
            need(10, "position change, low notes (%s)" % N.name(lo))
        elif hi - lo >= 12 and not accidentals:
            need(11, "a full octave")
        if 66 in notes or 78 in notes:
            need(13, "F#")
        if 70 in notes:
            need(14, "Bb")
        if accidentals - {6, 10} and level < 15:
            need(15, "accidentals / chromatic notes")
        if hi >= 76:
            need(16, "E5 or higher (A position)")
    if len(accidentals) > 2:
        need(41, "more than two sharps or flats")
    if both_hands:  # simultaneous notes on both sides of middle C; a single line that crosses it is a position change
        need(25, "both hands")
    if simultaneous >= 3:
        need(33, "chords of three or more notes")
    if time_sig in ((6, 8), (12, 8), (9, 8)):
        need(51, "compound time signature %d/%d" % time_sig)
    return level, reasons


def analyze_midi(data):
    """Analyse MIDI bytes -> dict(level, reasons, range, time_sig, bpm, notes)."""
    mid = M.read_midi(data)
    notes = mid["notes"]
    pitches = [n[2] for n in notes]
    # maximum number of simultaneously sounding notes
    events = sorted([(n[0], 1) for n in notes] + [(n[0] + n[1], -1) for n in notes], key=lambda e: (e[0], e[1]))
    cur = peak = 0
    for _t, d in events:
        cur += d
        peak = max(peak, cur)
    tracks_hands = bool(pitches) and min(pitches) < 60 <= max(pitches)
    level, reasons = level_of_pitches(pitches, mid["time_sig"], simultaneous=peak, both_hands=tracks_hands and peak >= 2)
    return {
        "level": level, "reasons": reasons,
        "range": [N.name(min(pitches)), N.name(max(pitches))] if pitches else None,
        "time_sig": "%d/%d" % mid["time_sig"], "bpm": round(mid["bpm"], 1), "notes": len(pitches),
        "max_simultaneous": peak,
    }
