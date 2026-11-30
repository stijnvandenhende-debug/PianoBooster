"""Technique pieces for the two-hand, chord and scale phases (levels 25-48).

Continuation of technique.py (kept in a separate module for size). Everything here is written out in
docs/leerschema.md as note names and fingerings, so these exercises are our own work (CC BY 4.0).
"""
from . import notes as N
from . import songs as S
from .positions import finger_for
from .technique import MAJOR, _chord, _lh, _n, _piece, _rh, _scale_pitches, rest


def _melody(melody_id, position):
    return [(p, b, None if p is None else finger_for(position, p)) for p, b in S.melody_notes(melody_id)]


def two_hand(out):
    """Levels 27-32: melody with bourdon, canon, bass patterns, swapped hands."""
    c3, g3 = "C3", "G3"
    ode = _melody("ode-to-joy", "C-RH")
    # LH bourdon: C in bars 1-3, G in bar 4 (document), the same again for the second phrase
    bourdon = [_n(g3 if bar % 4 == 3 else c3, 4, 1 if bar % 4 == 3 else 5) for bar in range(8)]
    out.append(_piece("ode-to-joy-bourdon", "Ode to Joy met bourdon", 27, "beide", (4, 4), [_rh(ode), _lh(bourdon)]))
    au = _melody("au-clair-de-la-lune", "C-RH")
    out.append(_piece("au-clair-bourdon", "Au clair de la lune met bourdon", 27, "beide", (4, 4),
                      [_rh(au), _lh([_n(c3, 4, 5)] * 4)]))
    mary = _melody("mary-had-a-little-lamb", "C-RH")
    out.append(_piece("mary-bourdon", "Mary Had a Little Lamb met bourdon", 27, "beide", (4, 4),
                      [_rh(mary), _lh([_n(c3, 4, 5)] * 8)]))

    # canon: the left hand starts two bars later, an octave lower
    canon = "C4:1 D4:1 E4:1 C4:1 C4:1 D4:1 E4:1 C4:1 E4:1 F4:1 G4:2 E4:1 F4:1 G4:2".split()
    rh_c, lh_c = [], []
    for tok in canon:
        name, beats = tok.split(":")
        pitch = N.midi(name)
        rh_c.append((pitch, float(beats), finger_for("C-RH", pitch)))
        lh_c.append((pitch - 12, float(beats), finger_for("C-LH", pitch - 12)))
    out.append(_piece("canon-frere-jacques", "Frere Jacques als ronde", 28, "beide", (4, 4),
                      [_rh(rh_c + [rest(8)]), _lh([rest(8)] + lh_c)]))

    jingle = _melody("jingle-bells-refrein", "C-RH")
    lh_bass = [_n(x, 1, f) for x, f in ((c3, 5), (g3, 1), (c3, 5), (g3, 1))] * 4
    out.append(_piece("jingle-bells-kwartbas", "Jingle Bells (refrein) met kwartnoot-bas", 29, "beide", (4, 4),
                      [_rh(jingle), _lh(lh_bass)]))

    out.append(_piece("wals-bas-oefening", "3/4-bas: LH tel 1, RH tikt 1-2-3", 30, "beide", (3, 4), [
        _rh([_n("C4", 1, 1)] * 12),
        _lh([x for _ in range(4) for x in (_n(c3, 1, 5), rest(2))])]))

    ode_lh = [(p - 12, b, finger_for("C-LH", p - 12)) for p, b, _f in ode]
    out.append(_piece("ode-to-joy-melodie-links", "Ode to Joy: melodie links, bourdon rechts", 31, "beide", (4, 4),
                      [_rh([_n("C4", 4, 1)] * 8), _lh(ode_lh)]))


def chords(out):
    """Levels 33-40."""
    out.append(_piece("intervallen-terts-kwint", "Intervallen: terts en kwint", 33, "beide", (4, 4), [
        _rh([_chord(("C4", "E4"), 2, (1, 3)), _chord(("C4", "G4"), 2, (1, 5))] * 2),
        _lh([_chord(("C3", "E3"), 2, (5, 3)), _chord(("C3", "G3"), 2, (5, 1))] * 2)]))
    c_r, c_l = ("C4", "E4", "G4"), ("C3", "E3", "G3")
    broken_r = [_n(x, 1, f) for x, f in (("C4", 1), ("E4", 3), ("G4", 5), ("E4", 3))]
    broken_l = [_n(x, 1, f) for x, f in (("C3", 5), ("E3", 3), ("G3", 1), ("E3", 3))]
    out.append(_piece("drieklank-c-groot", "Drieklank C groot: blok en gebroken", 34, "beide", (4, 4), [
        _rh([_chord(c_r, 4, (1, 3, 5))] * 2 + broken_r * 2), _lh([_chord(c_l, 4, (5, 3, 1))] * 2 + broken_l * 2)]))

    def cc(beats):
        return _chord(c_l, beats, (5, 3, 1))

    def fl(beats):
        return _chord(("F3", "A3", "C4"), beats, (5, 3, 1))

    def gl(beats):
        return _chord(("G2", "B2", "D3", "F3"), beats, (5, 4, 2, 1))

    out.append(_piece("c-en-g7-wisselen", "Wisselen tussen C en G7", 35, "beide", (4, 4), [
        _rh([]), _lh([cc(4), gl(4), cc(4), gl(4)] + [cc(2), gl(2)] * 2 + [cc(1), gl(1)] * 4)]))
    out.append(_piece("c-f-c-g7-c", "I-IV-V: C - F - C - G7 - C", 36, "beide", (4, 4), [
        _rh([]), _lh([cc(4)] * 2 + [fl(4)] * 2 + [cc(4)] * 2 + [gl(4)] * 2 + [cc(4)] * 2)]))
    # fingering of the left hand on B D G is not spelled out in the document: 5-2-1 is a proposal
    out.append(_piece("omkeringen-c-f-g-c", "Omkeringen: C E G - C F A - B D G - C E G", 37, "beide", (4, 4), [
        _rh([_chord(("C4", "E4", "G4"), 4, (1, 3, 5)), _chord(("C4", "F4", "A4"), 4, (1, 3, 5)),
             _chord(("B3", "D4", "G4"), 4, (1, 2, 5)), _chord(("C4", "E4", "G4"), 4, (1, 3, 5))]),
        _lh([_chord(("C3", "E3", "G3"), 4, (5, 3, 1)), _chord(("C3", "F3", "A3"), 4, (5, 3, 1)),
             _chord(("B2", "D3", "G3"), 4, (5, 2, 1)), _chord(("C3", "E3", "G3"), 4, (5, 3, 1))])]))
    out.append(_piece("kleine-drieklanken", "Kleine drieklanken Am, Dm, Em", 38, "beide", (4, 4), [
        _rh([_chord(("A4", "C5", "E5"), 4, (1, 3, 5)), _chord(("D4", "F4", "A4"), 4, (1, 3, 5)),
             _chord(("E4", "G4", "B4"), 4, (1, 3, 5)), _chord(("A4", "C5", "E5"), 4, (1, 3, 5))]),
        _lh([_chord(("A2", "C3", "E3"), 4, (5, 3, 1)), _chord(("D3", "F3", "A3"), 4, (5, 3, 1)),
             _chord(("E3", "G3", "B3"), 4, (5, 3, 1)), _chord(("A2", "C3", "E3"), 4, (5, 3, 1))])]))
    # accompaniment patterns (level 39)
    out.append(_piece("begeleiding-blok", "Begeleiding: blokakkoord op elke tel", 39, "beide", (4, 4),
                      [_rh([]), _lh([cc(1)] * 8)]))
    out.append(_piece("begeleiding-gebroken", "Begeleiding: gebroken akkoord C E G E", 39, "beide", (4, 4),
                      [_rh([]), _lh([_n(x, 1, f) for x, f in (("C3", 5), ("E3", 3), ("G3", 1), ("E3", 3))] * 2)]))
    out.append(_piece("begeleiding-alberti", "Begeleiding: Alberti-bas C G E G", 39, "beide", (4, 4),
                      [_rh([]), _lh([_n(x, 0.5, f) for x, f in (("C3", 5), ("G3", 1), ("E3", 3), ("G3", 1))] * 4)]))
    out.append(_piece("begeleiding-wals", "Begeleiding: wals (basnoot, akkoord, akkoord)", 39, "beide", (3, 4), [_rh([]), _lh(
        [x for _ in range(4) for x in (_n("C3", 1, 5), _chord(("E3", "G3"), 1, (3, 1)), _chord(("E3", "G3"), 1, (3, 1)))])]))
    out.append(_piece("leadsheet-c-f-g7-c", "Liedbegeleiding: melodie met akkoordsymbolen C - F - G7 - C", 40, "beide",
                      (4, 4), [_rh([_n("C4", 4, 1), _n("F4", 4, 4), _n("G4", 4, 5), _n("C4", 4, 1)]),
                               _lh([cc(4), fl(4), gl(4), cc(4)])]))


def phase6(out):
    """Levels 46-48: chromatic scale, arpeggios, two octaves."""
    white = {0, 2, 4, 5, 7, 9, 11}
    up = list(range(60, 73))

    def chroma(shift):
        notes = [(p + shift, 1.0, 1 if p % 12 in white else 3) for p in up]
        notes += [(p + shift, 1.0, 1 if p % 12 in white else 3) for p in reversed(up[:-1])]
        return notes

    # the document: thumb on white keys, finger 3 on black keys
    out.append(_piece("toonladder-chromatisch", "Chromatische toonladder, een octaaf", 46, "beide", (4, 4),
                      [_rh(chroma(0)), _lh(chroma(-12))]))
    for key, title, rh_notes, lh_notes in (
            ("c", "C groot", ("C4", "E4", "G4", "C5"), ("C3", "E3", "G3", "C4")),
            ("g", "G groot", ("G4", "B4", "D5", "G5"), ("G2", "B2", "D3", "G3")),
            ("f", "F groot", ("F4", "A4", "C5", "F5"), ("F3", "A3", "C4", "F4")),
            ("a-klein", "A klein", ("A4", "C5", "E5", "A5"), ("A2", "C3", "E3", "A3"))):
        rh_up = [_n(x, 1, f) for x, f in zip(rh_notes, (1, 2, 3, 5))]
        lh_up = [_n(x, 1, f) for x, f in zip(lh_notes, (5, 3, 2, 1))]
        out.append(_piece("arpeggio-" + key, "Arpeggio %s" % title, 47, "beide", (4, 4), [
            _rh(rh_up + rh_up[-2::-1]), _lh(lh_up + lh_up[-2::-1])]))
    # two octaves C major (document: RH 1 2 3 1 2 3 4 1 2 3 1 2 3 4 5, LH 5 4 3 2 1 3 2 1 4 3 2 1 3 2 1)
    rh_f = (1, 2, 3, 1, 2, 3, 4, 1, 2, 3, 1, 2, 3, 4, 5)
    lh_f = (5, 4, 3, 2, 1, 3, 2, 1, 4, 3, 2, 1, 3, 2, 1)
    pitches = _scale_pitches(60, MAJOR + MAJOR)
    low = [p - 12 for p in pitches]
    rh2 = [(p, 1.0, f) for p, f in zip(pitches, rh_f)]
    rh2 += [(p, 1.0, f) for p, f in zip(reversed(pitches[:-1]), reversed(rh_f[:-1]))]
    lh2 = [(p, 1.0, f) for p, f in zip(low, lh_f)]
    lh2 += [(p, 1.0, f) for p, f in zip(reversed(low[:-1]), reversed(lh_f[:-1]))]
    out.append(_piece("toonladder-c-twee-octaven", "C groot over twee octaven", 48, "beide", (4, 4),
                      [_rh(rh2), _lh(lh2)]))
