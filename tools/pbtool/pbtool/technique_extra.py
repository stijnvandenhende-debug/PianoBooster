"""Exercise material for the levels that had none: 7, 10, 18-20 and 49-60.

Everything here is our own work (CC BY 4.0), built from what docs/leerschema.md prescribes: positions and
fingerings, rhythm values, chord tables, the blues scheme, the walking bass pattern and so on. The rhythm
and melody details that the document does not spell out are marked in docs/te-controleren.md.
Real repertoire (Minuet in G, Fur Elise complete, Gymnopedie, ...) is NOT written from memory here: those
stay on the list of pieces that a human has to supply and check.
"""
from . import generators as G
from . import notes as N
from .positions import finger_for
from .technique import _chord, _lh, _n, _piece, _rh, rest


def _seq(spec, position):
    """'C4:1 D4:1 R:2' -> [(pitch|None, beats, finger)] with fingers from a position."""
    out = []
    for tok in spec.split():
        name, beats = tok.split(":")
        if name == "R":
            out.append(rest(float(beats)))
        else:
            pitch = N.midi(name)
            out.append((pitch, float(beats), finger_for(position, pitch) if position else None))
    return out


def _with_pedal(part, spans):
    part["pedal"] = spans
    return part


def early(out):
    """Levels 7, 10 and 18-20."""
    # level 7: B4, 3/4, change to the G position
    g_rh = [(N.midi(x), 1.0, f) for x, f in (("G4", 1), ("A4", 2), ("B4", 3), ("A4", 2), ("G4", 1))] + [rest(1)]
    out.append(_piece("g-positie-drie-kwart", "G-positie in 3/4: G A B", 7, "RH", (3, 4), [_rh(g_rh * 2)]))
    change = ([(N.midi(x), 1.0, f) for x, f in (("C4", 1), ("D4", 2), ("E4", 3))]
              + [(N.midi(x), 1.0, f) for x, f in (("G4", 1), ("A4", 2), ("B4", 3))])
    out.append(_piece("positiewissel-c-naar-g", "Positiewissel: C-positie naar G-positie", 7, "RH", (3, 4),
                      [_rh(change * 2)]))
    # level 10: low G, hand jumps between positions (thumb on G3 and finger 4 on C4 in the low position)
    jump = ([(N.midi(x), 1.0, f) for x, f in (("C4", 1), ("E4", 3), ("G4", 5), ("E4", 3))]
            + [(N.midi(x), 1.0, f) for x, f in (("G3", 1), ("C4", 4), ("G3", 1), ("C4", 4))])
    out.append(_piece("positiewissel-lage-g", "Positiewissel met de lage G (G3 en C4)", 10, "RH", (4, 4),
                      [_rh(jump * 2)]))
    # levels 18-20: own mini pieces for the left hand
    out.append(_piece("mini-stukje-g-f", "Mini-stukje: G en F", 18, "LH", (4, 4), [_lh(_seq(
        "G3:1 F3:1 G3:1 F3:1 G3:1 G3:1 F3:1 F3:1 F3:1 G3:1 G3:1 F3:1 G3:4", "C-LH"))]))
    out.append(_piece("mini-stukje-g-f-e", "Mini-stukje: G, F en E", 19, "LH", (4, 4), [_lh(_seq(
        "G3:1 F3:1 E3:1 F3:1 E3:1 F3:1 G3:1 G3:1 E3:1 E3:1 F3:1 F3:1 G3:4", "C-LH"))]))
    out.append(_piece("mini-stukje-g-f-e-d", "Mini-stukje: G, F, E en D", 20, "LH", (4, 4), [_lh(_seq(
        "G3:1 F3:1 E3:1 D3:1 D3:1 E3:1 F3:1 G3:1 G3:1 F3:1 E3:1 D3:1 G3:4", "C-LH"))]))


def advanced(out):
    """Levels 49-60."""
    c, f, g = ("C", 4), ("F", 4), ("G", 4)

    # 49: phrasing and the sustain pedal. Pedal down just after the chord, up and down again at the change.
    chords = [(("C4", "E4", "G4"), (1, 3, 5)), (("C4", "F4", "A4"), (1, 3, 5)), (("B3", "D4", "G4"), (1, 2, 5)),
              (("C4", "E4", "G4"), (1, 3, 5))]
    rh = [_chord(n, 4, fi) for n, fi in chords]
    spans = [(i * 4 + 0.1, i * 4 + 3.9) for i in range(4)]
    out.append(_piece("pedaal-akkoordwissel", "Sustainpedaal: pedaal wisselen bij elk akkoord", 49, "beide", (4, 4), [
        _with_pedal(_rh(rh), spans), _lh([_n(x, 4, f_) for x, f_ in (("C3", 5), ("F3", 5), ("G2", 5), ("C3", 5))])]))
    legato = [(N.midi(x), 1.0, fi) for x, fi in (("C4", 1), ("D4", 2), ("E4", 3), ("F4", 4), ("G4", 5), ("F4", 4),
                                                ("E4", 3), ("D4", 2))]
    staccato = []
    for pitch, _b, fi in legato:
        staccato += [(pitch, 0.4, fi), rest(0.6)]
    portato = []
    for pitch, _b, fi in legato:
        portato += [(pitch, 0.75, fi), rest(0.25)]
    out.append(_piece("legato-portato-staccato", "Legato, portato en staccato (C D E F G)", 49, "beide", (4, 4), [
        _rh(legato + portato + staccato + legato), _lh([rest(32)])]))

    # 50: syncopation, swing, dotted eighth + sixteenth
    sync = []
    for _ in range(4):
        sync += [rest(0.5), (N.midi("C4"), 1.0, 1), (N.midi("C4"), 1.0, 1), (N.midi("C4"), 1.0, 1),
                 (N.midi("C4"), 0.5, 1)]
    out.append(_piece("syncope-ritme", "Syncope: de tel voelen in de linkerhand", 50, "beide", (4, 4), [
        _rh(sync), _lh([_n(x, 1, fi) for x, fi in (("C3", 5), ("G3", 1), ("C3", 5), ("G3", 1))] * 4)]))
    scale = ("C4", "D4", "E4", "F4", "G4", "F4", "E4", "D4")
    swing = []
    for _ in range(2):
        for i in range(0, 8, 2):
            for name, beats in ((scale[i], 2 / 3), (scale[i + 1], 1 / 3)):
                swing.append((N.midi(name), beats, finger_for("C-RH", N.midi(name))))
    out.append(_piece("swing-achtsten", "Swing: lang-kort achtsten", 50, "beide", (4, 4), [
        _rh(swing), _lh([_n("C3", 1, 5), _n("G3", 1, 1), _n("C3", 1, 5), _n("G3", 1, 1)] * 2)]))
    dotted = []
    for _ in range(4):
        dotted += [(N.midi("E4"), 0.75, 3), (N.midi("D4"), 0.25, 2), (N.midi("C4"), 0.75, 1), (N.midi("D4"), 0.25, 2),
                   (N.midi("E4"), 1.0, 3), (N.midi("C4"), 1.0, 1)]
    out.append(_piece("punt-achtste-zestiende", "Punt-achtste met zestiende", 50, "beide", (4, 4), [
        _rh(dotted), _lh([_n("C3", 4, 5)] * 4)]))

    # 51: sixteenths, triplets, 6/8
    six = _seq("C4:0.5 D4:0.5 E4:0.5 G4:0.5 E4:0.5 C4:0.5", "C-RH") * 2 + _seq("C4:1.5 R:1.5", "C-RH")
    out.append(_piece("zes-achtste-maat", "6/8: tellen 1-2-3-4-5-6", 51, "beide", (6, 8), [
        _rh(six), _lh([_n("C3", 1.5, 5), _n("G3", 1.5, 1)] * 2 + [_n("C3", 3, 5)])]))
    trip = []
    for pitch in ("C4", "D4", "E4", "D4"):
        trip += [(N.midi(pitch), 1 / 3, finger_for("C-RH", N.midi(pitch)))] * 3
    out.append(_piece("triolen", "Triolen: drie even noten per tel", 51, "beide", (4, 4), [
        _rh(trip), _lh([_n("C3", 4, 5)])]))
    sixteenths = []
    for pitch in ("C4", "D4", "E4", "F4"):
        sixteenths += [(N.midi(p), 0.25, finger_for("C-RH", N.midi(p))) for p in ("C4", "D4", "E4", "F4")]
    out.append(_piece("zestiende-noten", "Zestiende noten: C D E F", 51, "beide", (4, 4), [
        _rh(sixteenths), _lh([_n("C3", 4, 5)])]))

    # 52: seventh chords (document: RH 1-2-3-5 / LH 5-3-2-1 for Cmaj7; G7 as in level 35)
    rh7 = [_chord(("C4", "E4", "G4", "B4"), 4, (1, 2, 3, 5)), _chord(("A4", "C5", "E5", "G5"), 4, (1, 2, 3, 5)),
           _chord(("G4", "B4", "D5", "F5"), 4, (1, 2, 4, 5)), _chord(("C4", "E4", "G4", "B4"), 4, (1, 2, 3, 5))]
    lh7 = [_chord(("C3", "E3", "G3", "B3"), 4, (5, 3, 2, 1)), _chord(("A2", "C3", "E3", "G3"), 4, (5, 3, 2, 1)),
           _chord(("G2", "B2", "D3", "F3"), 4, (5, 4, 2, 1)), _chord(("C3", "E3", "G3", "B3"), 4, (5, 3, 2, 1))]
    out.append(_piece("septiemakkoorden", "Septimeakkoorden: Cmaj7, Am7, G7, Cmaj7", 52, "beide", (4, 4),
                      [_rh(rh7), _lh(lh7)]))

    # 53: lead sheet: own melody (C pentatonic) over C - Am - F - G7
    mel = _seq("E4:1 G4:1 A4:1 G4:1 E4:2 D4:2 C4:1 D4:1 E4:1 D4:1 C4:4", "C-RH")
    chords_l = [_chord(("C3", "E3", "G3"), 4, (5, 3, 1)), _chord(("A2", "C3", "E3"), 4, (5, 3, 1)),
                _chord(("F3", "A3", "C4"), 4, (5, 3, 1)), _chord(("G2", "B2", "D3", "F3"), 4, (5, 4, 2, 1))]
    out.append(_piece("leadsheet-eigen-melodie", "Leadsheet: eigen melodie met C - Am - F - G7", 53, "beide", (4, 4),
                      [_rh(mel + [rest(4)]), _lh(chords_l)]))

    # 54: own study in classical style, to practise in small pieces (the real Minuet in G still has to be supplied)
    study = _seq("C4:1 E4:1 G4:1 E4:1 D4:1 F4:1 A4:1 F4:1 E4:1 G4:1 E4:1 C4:1 D4:2 G3:2 C4:4", None)
    study = [(p, b, None if p is None else (finger_for("C-RH", p) if p >= 60 else 1)) for p, b, _f in study]
    alberti = []
    for root, third, fifth in (("C3", "E3", "G3"), ("D3", "F3", "A3"), ("C3", "E3", "G3"), ("G2", "B2", "D3")):
        alberti += [(N.midi(root), 0.5, 5), (N.midi(fifth), 0.5, 1), (N.midi(third), 0.5, 3), (N.midi(fifth), 0.5, 1)] * 2
    out.append(_piece("etude-c-groot", "Etude in C groot, in zinnen te leren", 54, "beide", (4, 4),
                      [_rh(study), _lh(alberti[:32] + [_n("C3", 4, 5)])]))

    # 55: two independent voices
    rh_v = _seq("C4:2 E4:2 D4:2 F4:2 E4:2 G4:2 F4:2 D4:2 C4:4", "C-RH")
    lh_v = [(N.midi(x), 1.0, fi) for x, fi in (("G3", 1), ("F3", 2), ("E3", 3), ("D3", 4), ("C3", 5), ("D3", 4),
                                               ("E3", 3), ("F3", 2), ("G3", 1), ("E3", 3), ("C3", 5), ("G3", 1),
                                               ("C3", 5), ("D3", 4), ("E3", 3), ("D3", 4))] + [_n("C3", 4, 5)]
    out.append(_piece("twee-stemmen", "Twee stemmen: elke hand zingt zijn eigen lijn", 55, "beide", (4, 4),
                      [_rh(rh_v), _lh(lh_v)]))

    # 56: octaves and larger jumps
    octs = [(_chord(("C4", "C5"), 2, (1, 5))), _chord(("G4", "G5"), 2, (1, 5)), _chord(("A4", "A5"), 2, (1, 5)),
            _chord(("F4", "F5"), 2, (1, 5)), _chord(("C4", "C5"), 4, (1, 5))]
    octs_l = [_chord(("C3", "C4"), 2, (5, 1)), _chord(("G2", "G3"), 2, (5, 1)), _chord(("A2", "A3"), 2, (5, 1)),
              _chord(("F2", "F3"), 2, (5, 1)), _chord(("C3", "C4"), 4, (5, 1))]
    out.append(_piece("octaven-en-sprongen", "Octaven en grote sprongen", 56, "beide", (4, 4), [_rh(octs), _lh(octs_l)]))

    # 57: sight reading: generated, only notes of the earlier levels, same seeds every build
    known = [60, 62, 64, 65, 67, 69]
    for i, seed in enumerate((101, 102, 103), start=1):
        mel = G.generate_reading(known, bars=8, max_step=2, seed=seed, position="C-RH", start_on=60, end_on=60,
                                 patterns=[["k", "k", "k", "k"], ["k", "k", "h"], ["h", "k", "k"], ["h", "h"]])
        bass = [_n("C3", 4, 5) if bar % 2 == 0 else _n("G3", 4, 1) for bar in range(8)]
        bass[-1] = _n("C3", 4, 5)
        out.append(_piece("blad-lezen-%d" % i, "Blad lezen %d: onbekend stukje van 8 maten" % i, 57, "beide", (4, 4),
                          [_rh(list(mel)), _lh(bass)]))

    # 58: play by ear: the program plays a phrase, the student answers in the rest
    phrases = G.generate_echo([60, 62, 64, 65, 67], lengths=(3, 4), per_length=3, seed=58, position="C-RH")
    ear_rh = []
    for phrase in phrases:
        ear_rh += [(p, 1.0, fi) for p, _b, fi in phrase] + [rest(4 - len(phrase) + 4)]
    out.append(_piece("naspelen-op-gehoor", "Op gehoor: luister, speel na", 58, "beide", (4, 4),
                      [_rh(ear_rh), _lh([rest(sum(n[1] for n in ear_rh))])]))

    # 59: C pentatonic, 12-bar blues scheme (I I I I | IV IV I I | V IV I V) with walking bass, call and response
    penta = [(N.midi(x), 1.0, fi) for x, fi in (("C4", 1), ("D4", 2), ("E4", 3), ("G4", 5), ("A4", 5), ("G4", 5),
                                                ("E4", 3), ("D4", 2), ("C4", 1))] + [rest(3)]
    out.append(_piece("c-pentatoniek", "C-pentatoniek: C D E G A", 59, "beide", (4, 4), [_rh(penta), _lh([rest(12)])]))
    scheme = ("C", "C", "C", "C", "F", "F", "C", "C", "G", "F", "C", "G")
    roots = {"C": 48, "F": 53, "G": 55}
    pattern = (0, 4, 7, 9, 7, 4)   # root, third, fifth, sixth, fifth, third (document: C3 E3 G3 A3 G3 E3)
    walk = []
    for chord in scheme:   # per bar: root, third, fifth, sixth (the first four notes of the document's pattern)
        for interval in pattern[:4]:
            walk.append((roots[chord] + interval, 1.0, 5 if interval == 0 else 3 if interval == 4 else 1))
    out.append(_piece("blues-in-c", "Blues in C: 12 maten met walking bass", 59, "beide", (4, 4),
                      [_rh([rest(48)]), _lh(walk)]))
    call = []
    for _ in range(3):
        call += [(N.midi(x), 1.0, fi) for x, fi in (("E4", 3), ("G4", 5), ("A4", 5), ("G4", 5))] + [rest(4)]
        call += [(N.midi(x), 1.0, fi) for x, fi in (("C4", 1), ("D4", 2), ("E4", 3), ("D4", 2))] + [rest(4)]
    out.append(_piece("call-en-response", "Call en response: twee maten voor, twee maten antwoord", 59, "beide", (4, 4),
                      [_rh(call), _lh([rest(sum(n[1] for n in call))])]))

    # 60: final exam: nothing new; it combines pieces that exist (see the exam component list in the curriculum)
