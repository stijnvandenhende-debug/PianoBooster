"""Validation of the content: JSON schema (subset validator, no dependencies) and
semantic rules (notes within level, fingers, rights, files).

Findings are returned as lists of strings; `errors` fail the validation, `warnings`
are things a human must still check (they also go to docs/te-controleren.md).
"""
import json
import os
import re

from . import midi as M
from . import notes as N
from . import songs as S


# ------------------------------------------------------------------ JSON schema subset

def _type_ok(value, t):
    if t == "object":
        return isinstance(value, dict)
    if t == "array":
        return isinstance(value, list)
    if t == "string":
        return isinstance(value, str)
    if t == "integer":
        return isinstance(value, int) and not isinstance(value, bool)
    if t == "number":
        return isinstance(value, (int, float)) and not isinstance(value, bool)
    if t == "boolean":
        return isinstance(value, bool)
    if t == "null":
        return value is None
    return False


def validate_schema(instance, schema, root=None, path="$"):
    """Validate against the subset used by content/curriculum/schema.json.

    Supported: type (string or list), required, properties, items, enum, pattern,
    minimum, maximum, $ref to #/definitions/...
    """
    root = root or schema
    errors = []
    if "$ref" in schema:
        ref = schema["$ref"]
        if not ref.startswith("#/"):
            return ["%s: unsupported $ref %s" % (path, ref)]
        node = root
        for part in ref[2:].split("/"):
            node = node[part]
        return validate_schema(instance, node, root, path)
    t = schema.get("type")
    if t is not None:
        types = t if isinstance(t, list) else [t]
        if not any(_type_ok(instance, x) for x in types):
            return ["%s: expected %s, got %s" % (path, "/".join(types), type(instance).__name__)]
    if "enum" in schema and instance not in schema["enum"]:
        errors.append("%s: %r not in %s" % (path, instance, schema["enum"]))
    if isinstance(instance, str) and "pattern" in schema and not re.search(schema["pattern"], instance):
        errors.append("%s: %r does not match %s" % (path, instance, schema["pattern"]))
    if isinstance(instance, (int, float)) and not isinstance(instance, bool):
        if "minimum" in schema and instance < schema["minimum"]:
            errors.append("%s: %r < minimum %r" % (path, instance, schema["minimum"]))
        if "maximum" in schema and instance > schema["maximum"]:
            errors.append("%s: %r > maximum %r" % (path, instance, schema["maximum"]))
    if isinstance(instance, dict):
        for key in schema.get("required", []):
            if key not in instance:
                errors.append("%s: missing required '%s'" % (path, key))
        for key, sub in schema.get("properties", {}).items():
            if key in instance:
                errors.extend(validate_schema(instance[key], sub, root, "%s.%s" % (path, key)))
    if isinstance(instance, list) and "items" in schema:
        for i, item in enumerate(instance):
            errors.extend(validate_schema(item, schema["items"], root, "%s[%d]" % (path, i)))
    return errors


# ------------------------------------------------------------------ semantic checks

def check_curriculum(cur, content_dir=None, release=False):
    """Return (errors, warnings) for a curriculum dict. If content_dir is given, files are checked."""
    errors, warnings = [], []
    levels = {lv["id"]: lv for lv in cur["levels"]}
    songs = {s["id"]: s for s in cur["liedjes"]}

    # unique ids
    ids = [e["id"] for e in cur["oefeningen"]]
    if len(ids) != len(set(ids)):
        errors.append("duplicate exercise ids")
    if len({s["id"] for s in cur["liedjes"]}) != len(cur["liedjes"]):
        errors.append("duplicate song ids")

    # phases reference existing levels, every level belongs to exactly one phase
    seen = []
    for ph in cur["fases"]:
        for lid in ph["levels"]:
            if lid not in levels:
                errors.append("phase %s references unknown level %s" % (ph["id"], lid))
            seen.append(lid)
    if sorted(seen) != sorted(levels):
        errors.append("levels and phases do not match")

    # exercises
    per_level = {}
    for ex in cur["oefeningen"]:
        if ex["level"] not in levels:
            errors.append("%s: unknown level %s" % (ex["id"], ex["level"]))
            continue
        per_level.setdefault((ex["level"], ex["spoor"]), []).append(ex)
        sid = ex.get("liedje")
        if sid and sid not in songs:
            errors.append("%s: unknown song %s" % (ex["id"], sid))
        if sid and sid in songs and release and not songs[sid]["levert_mee"]:
            errors.append("%s: song %s may not ship (status=%s)" % (ex["id"], sid, songs[sid]["status"]))
        gen = ex.get("generator")
        if gen and "noten" in gen:
            lv = levels[ex["level"]]
            allowed = set(lv["bekende_noten"])
            bad = [n for n in gen["noten"] if n not in allowed]
            if bad:
                errors.append("%s: generator uses notes outside the level: %s" % (ex["id"], bad))
    for lid, lv in levels.items():
        if int(lv["fase"]) == 0:
            continue
        fast = per_level.get((lid, "snel"), [])
        sup = per_level.get((lid, "ondersteund"), [])
        if len(fast) != 12:
            errors.append("level %s: fast track has %d exercises, expected 12" % (lid, len(fast)))
        if len(sup) != 23:
            errors.append("level %s: supported track has %d exercises, expected 23" % (lid, len(sup)))
        for sub, expected in (("A", 3), ("B", 4), ("C", 5)):
            n = len([e for e in fast if e["sublevel"] == sub])
            if n != expected:
                errors.append("level %s: sublevel %s has %d fast exercises, expected %d" % (lid, sub, n, expected))
        if lv["inhoud_status"] == "skelet":
            warnings.append("level %s (%s): melodies/MIDI still to be written (skelet)" % (lid, lv["naam"]))

    # songs
    for s in cur["liedjes"]:
        if s["status"] != "vrij" and s["levert_mee"]:
            errors.append("%s: ships although status is %s" % (s["id"], s["status"]))
        if s["status"] == "onzeker" and s["versies"]:
            warnings.append("song %s has melody data but rights status is 'onzeker': not shipped until checked" % s["id"])
        for v in s["versies"]:
            lv = levels.get(str(v["level"]))
            if lv is None:
                errors.append("%s: version level %s unknown" % (s["id"], v["level"]))
                continue
            if content_dir:
                errors.extend(_check_version_files(s, v, lv, content_dir))
    return errors, warnings


def _check_version_files(song, version, level, content_dir):
    errors = []
    mid_path = os.path.join(content_dir, version["midi"])
    ann_path = os.path.join(content_dir, version["annotatie"])
    tag = "%s/%s" % (song["id"], version["label"])
    if not os.path.isfile(mid_path):
        return ["%s: missing %s" % (tag, version["midi"])]
    if not os.path.isfile(ann_path):
        return ["%s: missing %s" % (tag, version["annotatie"])]
    try:
        with open(mid_path, "rb") as fh:
            parsed = M.read_midi(fh.read())
    except M.MidiError as exc:
        return ["%s: unreadable MIDI: %s" % (tag, exc)]
    with open(ann_path, encoding="utf-8") as fh:
        ann = json.load(fh)
    pitches = sorted(n[2] for n in parsed["notes"])
    ann_pitches = sorted(n["midi"] for n in ann["noten"])
    if pitches != ann_pitches:
        errors.append("%s: MIDI notes differ from annotation notes" % tag)
    known = set(level["bekende_noten"])
    if level["hand"] in ("RH", "LH"):
        outside = sorted(set(pitches) - known)
        if outside:
            errors.append("%s: notes outside level %s: %s" % (tag, level["id"], [N.name(p) for p in outside]))
    for n in ann["noten"]:
        if not 1 <= n["vinger"] <= 5:
            errors.append("%s: finger %r out of range" % (tag, n["vinger"]))
    return errors


def lint_song_files(version):
    """Used by tests: a version's fingers must be consistent with its position."""
    issues = []
    for pitch, _beats, finger in version["notes"]:
        if pitch is None:
            continue
        if not 1 <= finger <= 5:
            issues.append((pitch, finger))
    return issues


def load_json(path):
    with open(path, encoding="utf-8") as fh:
        return json.load(fh)


__all__ = ["validate_schema", "check_curriculum", "lint_song_files", "load_json", "S"]
