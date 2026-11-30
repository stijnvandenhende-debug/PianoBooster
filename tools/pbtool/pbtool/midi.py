"""Minimal Standard MIDI File writer and reader (type 0/1), no dependencies.

The reader is deliberately defensive: MIDI files are untrusted input.
"""
import struct

TICKS = 480


class MidiError(Exception):
    pass


def _vlq(value):
    if value < 0:
        raise ValueError("negative delta time")
    out = [value & 0x7F]
    value >>= 7
    while value:
        out.append((value & 0x7F) | 0x80)
        value >>= 7
    return bytes(reversed(out))


def _meta(delta, kind, data):
    return _vlq(delta) + bytes([0xFF, kind]) + _vlq(len(data)) + data


def _track(events):
    body = b"".join(events) + _meta(0, 0x2F, b"")
    return b"MTrk" + struct.pack(">I", len(body)) + body


def _note_events(notes, channel, velocity, ticks, lyrics, pedal=()):
    """Track body events for [(pitch|[pitches]|None, beats, ...)]; a list of pitches is a chord.

    pedal: [(start_beat, end_beat)] sustain pedal presses (controller 64, 127 = down, 0 = up).
    Events are collected with absolute ticks, sorted (offs and pedal-up before ons at the same tick) and
    written with delta times.
    """
    events = []   # (tick, order, bytes) ; order: 0 = note off / pedal up, 1 = pedal down, 2 = lyric, 3 = note on
    t = 0
    for idx, item in enumerate(notes):
        pitch, beats = item[0], item[1]
        length = int(round(beats * ticks))
        if pitch is not None:
            pitches = list(pitch) if isinstance(pitch, (list, tuple)) else [pitch]
            if idx in lyrics:
                events.append((t, 2, bytes([0xFF, 0x05]) + _vlq(len(lyrics[idx].encode("utf-8"))) + lyrics[idx].encode("utf-8")))
            for p in pitches:
                events.append((t, 3, bytes([0x90 | channel, p, velocity])))
                events.append((t + length, 0, bytes([0x80 | channel, p, 0])))
        t += length
    for start, end in pedal:
        events.append((int(round(start * ticks)), 1, bytes([0xB0 | channel, 64, 127])))
        events.append((int(round(end * ticks)), 0, bytes([0xB0 | channel, 64, 0])))
    events.sort(key=lambda e: (e[0], e[1]))
    out, last = [], 0
    for tick, _order, data in events:
        out.append(_vlq(tick - last) + data)
        last = tick
    return out


def build_midi_tracks(tracks, bpm=60, numerator=4, denominator=4, name="", ticks=TICKS, velocity=64):
    """Type-1 file with a conductor track and one track per part.

    tracks: list of dict(notes=[(pitch|[pitches]|None, beats, ...)], channel=int, name=str, program=int,
    lyrics={index: text}). A list of pitches is a chord. Right hand first, then left hand.
    """
    tempo = int(round(60_000_000 / bpm))
    dd = {1: 0, 2: 1, 4: 2, 8: 3, 16: 4}[denominator]
    cond = [
        _meta(0, 0x03, (name or "conductor").encode("utf-8")),
        _meta(0, 0x51, tempo.to_bytes(3, "big")),
        _meta(0, 0x58, bytes([numerator, dd, 24, 8])),
    ]
    chunks = [_track(cond)]
    for tr in tracks:
        ch = tr.get("channel", 0)
        body = []
        if tr.get("name"):
            body.append(_meta(0, 0x03, tr["name"].encode("utf-8")))
        body.append(bytes([0x00, 0xC0 | ch, tr.get("program", 0)]))
        body += _note_events(tr["notes"], ch, velocity, ticks, tr.get("lyrics") or {}, tr.get("pedal") or ())
        chunks.append(_track(body))
    return b"MThd" + struct.pack(">IHHH", 6, 1, len(chunks), ticks) + b"".join(chunks)


def build_midi(notes, bpm=60, numerator=4, denominator=4, name="", lyrics=None,
               program=0, channel=0, ticks=TICKS, velocity=64):
    """Return the bytes of a one-melody type-1 file (conductor track + note track).

    notes: list of (pitch or None for rest, beats[, ...]); beats are quarter notes; a list of pitches
    is a chord. lyrics: optional dict {note_index: text}, written as lyric meta events (0x05).
    """
    return build_midi_tracks([dict(notes=notes, channel=channel, name=name, program=program, lyrics=lyrics)],
                             bpm=bpm, numerator=numerator, denominator=denominator, name="", ticks=ticks,
                             velocity=velocity)


def write_midi(path, notes, **kwargs):
    data = build_midi(notes, **kwargs)
    with open(path, "wb") as fh:
        fh.write(data)
    return data


def _read_vlq(data, p, end):
    value = 0
    for _ in range(4):
        if p >= end:
            raise MidiError("truncated variable-length value")
        b = data[p]
        p += 1
        value = (value << 7) | (b & 0x7F)
        if not b & 0x80:
            return value, p
    raise MidiError("variable-length value too long")


def read_midi(data):
    """Parse bytes -> dict(ticks, bpm, time_sig, notes, lyrics).

    notes: sorted list of (start_tick, duration_ticks, pitch, velocity, channel).
    Raises MidiError on malformed input and never reads past the buffer.
    """
    if len(data) < 14 or data[:4] != b"MThd":
        raise MidiError("not a MIDI file")
    hlen, fmt, ntrk, div = struct.unpack(">IHHH", data[4:14])
    if hlen != 6 or fmt not in (0, 1) or div & 0x8000 or div == 0:
        raise MidiError("unsupported header")
    pos = 14
    out = {"ticks": div, "bpm": 120.0, "time_sig": (4, 4), "notes": [], "lyrics": [], "pedal": []}
    for _ in range(ntrk):
        if pos + 8 > len(data) or data[pos:pos + 4] != b"MTrk":
            raise MidiError("missing track")
        (size,) = struct.unpack(">I", data[pos + 4:pos + 8])
        pos += 8
        end = pos + size
        if end > len(data):
            raise MidiError("truncated track")
        t, running, p = 0, None, pos
        active = {}
        while p < end:
            delta, p = _read_vlq(data, p, end)
            t += delta
            if p >= end:
                raise MidiError("truncated event")
            status = data[p]
            if status == 0xFF:
                if p + 2 > end:
                    raise MidiError("truncated meta event")
                kind = data[p + 1]
                ln, q = _read_vlq(data, p + 2, end)
                if q + ln > end:
                    raise MidiError("meta event overruns track")
                body = data[q:q + ln]
                p = q + ln
                if kind == 0x51 and ln == 3:
                    micros = int.from_bytes(body, "big")
                    if micros:
                        out["bpm"] = 60_000_000 / micros
                elif kind == 0x58 and ln >= 2:
                    out["time_sig"] = (body[0], 2 ** min(body[1], 6))
                elif kind in (0x05, 0x01) and ln:
                    out["lyrics"].append((t, body.decode("utf-8", "replace")))
                elif kind == 0x2F:
                    break
                continue
            if status in (0xF0, 0xF7):
                ln, q = _read_vlq(data, p + 1, end)
                p = q + ln
                if p > end:
                    raise MidiError("sysex overruns track")
                continue
            if status & 0x80:
                running = status
                p += 1
            elif running is None:
                raise MidiError("data byte without status")
            kind = running & 0xF0
            n = 1 if kind in (0xC0, 0xD0) else 2
            if p + n > end:
                raise MidiError("truncated channel event")
            d1 = data[p]
            d2 = data[p + 1] if n == 2 else 0
            p += n
            ch = running & 0x0F
            if kind == 0xB0 and d1 == 64:
                out["pedal"].append((t, d2))
            if kind == 0x90 and d2 > 0:
                active[(ch, d1)] = (t, d2)
            elif kind == 0x80 or (kind == 0x90 and d2 == 0):
                st = active.pop((ch, d1), None)
                if st:
                    out["notes"].append((st[0], t - st[0], d1, st[1], ch))
        pos = end
    out["notes"].sort()
    return out
