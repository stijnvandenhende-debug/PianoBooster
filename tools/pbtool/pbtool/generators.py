"""Exercise generators: reading sequences, rhythm patterns, echo, remedy exercises.

All generators take an explicit seed (random.Random) so that a fixed seed gives a
fixed result (property tests, golden files). They only use notes passed in.
"""
import random

from . import notes as N
from .positions import POSITIONS, finger_for

# duration codes -> beats (quarter note = 1)
DUR = {"w": 4.0, "h": 2.0, "k": 1.0, "e": 0.5, "dh": 3.0, "dk": 1.5}
REST_PREFIX = "r"  # "rk" = quarter rest

DEFAULT_PATTERNS = [["k", "k", "h"], ["h", "k", "k"], ["w"], ["k", "k", "k", "k"], ["h", "h"]]


def pattern_beats(pattern):
    total = 0.0
    for tok in pattern:
        total += DUR[tok[1:] if tok.startswith(REST_PREFIX) else tok]
    return total


def bar_length(time_sig=(4, 4)):
    return time_sig[0] * 4.0 / time_sig[1]


def allowed_patterns(patterns, time_sig=(4, 4)):
    """Keep only patterns that fill exactly one bar."""
    need = bar_length(time_sig)
    return [p for p in patterns if abs(pattern_beats(p) - need) < 1e-9]


def generate_rhythm(bars, patterns=None, time_sig=(4, 4), seed=0, avoid_repeats=True):
    """List of bar patterns (each a list of duration tokens). Only allowed values are used."""
    rng = random.Random(seed)
    pool = allowed_patterns(patterns or DEFAULT_PATTERNS, time_sig)
    if not pool:
        raise ValueError("no pattern fills a bar of %s" % (time_sig,))
    out, last = [], None
    for _ in range(bars):
        choices = [p for p in pool if not (avoid_repeats and p == last)] or pool
        last = rng.choice(choices)
        out.append(list(last))
    return out


def generate_reading(known_notes, bars=4, time_sig=(4, 4), max_step=2, patterns=None, start_on=None,
                     end_on=None, weak_items=(), min_weak=3, seed=0, history=(), position=None,
                     max_tries=200):
    """Generate a short melody that only uses `known_notes`.

    Algorithm (docs/leerschema.md):
    1. choose notes of the level and a rhythm pattern per bar
    2. start on `start_on` and walk randomly, each next note at most `max_step`
       positions away in the (sorted) list of known notes
    3. weak items must appear at least `min_weak` times
    4. end on `end_on` (usually the tonic)
    5. check range / jump / not identical to an earlier melody (`history`)
    6. fingers follow the position

    Returns list of (pitch|None, beats, finger|None). Raises RuntimeError if no valid
    melody is found in `max_tries` tries.
    """
    scale = sorted(set(known_notes))
    if not scale:
        raise ValueError("known_notes is empty")
    start = scale[0] if start_on is None else start_on
    end = start if end_on is None else end_on
    for pitch in (start, end, *weak_items):
        if pitch not in scale:
            raise ValueError("%s is not a known note" % N.name(pitch))
    rng = random.Random(seed)
    bar_patterns = generate_rhythm(bars, patterns, time_sig, seed=rng.randrange(1 << 30))
    durations = [DUR[t] for pattern in bar_patterns for t in pattern]
    count = len(durations)
    hist = {tuple(h) for h in history}
    if count < 2:
        raise ValueError("rhythm too short")
    needed = len(weak_items) * min_weak
    if needed > count - 2 and weak_items:
        raise ValueError("not enough notes for the weak items")

    for _ in range(max_tries):
        idx = scale.index(start)
        seq = [start]
        for _i in range(count - 2):
            lo, hi = max(0, idx - max_step), min(len(scale) - 1, idx + max_step)
            idx = rng.randint(lo, hi)
            seq.append(scale[idx])
        # last note: end_on, but only if reachable within max_step
        if abs(scale.index(seq[-1]) - scale.index(end)) > max_step:
            continue
        seq.append(end)
        if any(seq.count(w) < min_weak for w in weak_items):
            # try to repair: replace random inner notes by weak items (keeps step limit)
            for w in weak_items:
                spots = [i for i in range(1, count - 1) if seq[i] != w]
                rng.shuffle(spots)
                for i in spots:
                    if seq.count(w) >= min_weak:
                        break
                    trial = seq[:i] + [w] + seq[i + 1:]
                    if _steps_ok(trial, scale, max_step):
                        seq = trial
            if any(seq.count(w) < min_weak for w in weak_items):
                continue
        if tuple(seq) in hist:
            continue
        if not _steps_ok(seq, scale, max_step):
            continue
        melody = []
        for pitch, beats in zip(seq, durations):
            finger = finger_for(position, pitch) if position else None
            melody.append((pitch, beats, finger))
        return melody
    raise RuntimeError("could not generate a reading sequence")


def _steps_ok(seq, scale, max_step):
    return all(abs(scale.index(a) - scale.index(b)) <= max_step for a, b in zip(seq, seq[1:]))


def generate_echo(known_notes, lengths=(2, 3), seed=0, per_length=2, position=None):
    """Short phrases the program plays first and the student plays back (2 then 3 notes).

    Returns a list of phrases; each phrase is a list of (pitch, beats, finger).
    """
    rng = random.Random(seed)
    scale = sorted(set(known_notes))
    phrases = []
    for length in lengths:
        for _ in range(per_length):
            idx = rng.randrange(len(scale))
            seq = [scale[idx]]
            while len(seq) < length:
                nxt = rng.randint(max(0, idx - 2), min(len(scale) - 1, idx + 2))
                if nxt == idx and len(set(seq)) == 1 and length > 1 and rng.random() < 0.5:
                    continue
                idx = nxt
                seq.append(scale[idx])
            phrases.append([(p, 1.0, finger_for(position, p) if position else None) for p in seq])
    return phrases


def ping_pong(center, neighbours, bars=2, time_sig=(4, 4), position=None):
    """Transition step of a remedy: alternate the weak note with its neighbour(s)."""
    notes = []
    per_bar = int(bar_length(time_sig))
    for nb in neighbours:
        for _ in range(bars):
            for i in range(per_bar):
                pitch = center if i % 2 == 0 else nb
                notes.append((pitch, 1.0, finger_for(position, pitch) if position else None))
    return notes


def isolation(pitch, repetitions=8, position=None):
    return [(pitch, 1.0, finger_for(position, pitch) if position else None)] * repetitions


def embedded(known_notes, weak, position=None, bars=4, seed=0, min_occurrences=3, history=()):
    """Remedy step 3: a new melody (4 bars) where the weak item occurs at least 3 times."""
    scale = sorted(set(known_notes))
    return generate_reading(scale, bars=bars, weak_items=[weak], min_weak=min_occurrences, seed=seed,
                            position=position, start_on=scale[0], end_on=scale[0], history=history)


def transpose(notes, semitones):
    return [((p + semitones) if p is not None else None, *rest) for p, *rest in notes]
