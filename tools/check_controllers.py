#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""assets/controllers/*.json, the keyboards of the editor's Controllers page: checks them (.claude/skills/controller/format.md).
pack() gives web/make_site.py what the page needs of them, on one line.

  tools/check_controllers.py [id ...]"""
import json
import re
import sys
from pathlib import Path

DIR = Path(__file__).resolve().parent.parent / "assets" / "controllers"
ORDER = ["mpkplus", "mpkmini4", "mpkmini3", "mpkplay3", "mpk225", "mpk2", "keylab3", "keylabess3", "minilab3", "launchkey4", "launchmini4"]
KINDS = {"pad", "knob", "fader", "jog", "wheel", "strip", "stick", "button", "screen"}
JOBS = {"play", "stop", "rec", "loop", "back", "fwd", "tap", "metro", "undo", "redo", "save", "quantize", "prev", "next", "bank", "bank-", "oct+",
        "oct-", "tr+", "tr-", "shift", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "esc"}
SIGNS = {"stop", "play", "rec", "loop", "back", "fwd", "metro", "up", "down", "left", "right", "playstop", "rew", "ff"}
KEEP = {"id", "name", "short", "ports", "not", "body", "keys", "controls", "prints", "back", "jacks", "midiOut", "sizes", "how", "make", "rear"}
DROP = {"does", "shift", "shiftJob", "shiftLight", "led", "sign2", "daw", "touchHow", "keys", "shiftSend", "shiftPushSend"}
SENDS = ("send", "sendB", "sendUser", "sendDaw", "pushSend")


MAKE = {"font", "weight", "legend", "align", "caps", "cap", "trim", "gap", "pads", "rim", "pad", "padMark", "knobs", "main", "ribs", "signs", "dish", "jog", "wheel",
        "wheelColor", "wheelSpec", "strip", "fader", "faders", "line", "scale", "black", "wood", "gloss", "hair", "loop", "cross"}   # format.md


def sizes(d):
    """each size: (its name, the whole of its data)"""
    for n, o in (d.get("sizes") or {"": {}}).items():
        q = {**d, **o}
        if "controls" in o:
            base = {c["id"]: c for c in d["controls"]}
            q["controls"] = [{k: v for k, v in {**base.get(c["id"], {}), **c}.items() if v is not None} for c in o["controls"]]
        yield n, q


def check(d):
    bad = []
    for n, q in sizes(d):
        say = lambda s, n=n: bad.append(f"{d['id']}{' ' + n if n else ''}: {s}")
        b, k, cs = q["body"], q["keys"], q["controls"]
        ids = [c["id"] for c in cs]
        for i in {i for i in ids if ids.count(i) > 1}:
            say(f"two controls are called {i}")
        if not q.get("ports"):
            say("no port names: it is never recognized")
        if not {"w", "d", "h", "color"} <= set(b) or not {"n", "low", "x", "y", "w", "h"} <= set(k):
            say("body or keys are not complete")
            continue
        for name, m in [("make", q.get("make") or {}), *((b.get("finishes") or {}).items())]:
            if set(m) - MAKE - ({"panel", "body"} if name != "make" else set()):
                say(f"{name}: what is {', '.join(sorted(set(m) - MAKE - {'panel', 'body'}))}?")
        if not q.get("make"):
            say("make is missing: what is it made of?")
        nat = [(k["low"] + i) % 12 in (0, 2, 4, 5, 7, 9, 11) for i in range(k["n"])]
        if not nat[0] or not nat[-1]:
            say("the first or the last key is a black one")
        if len((k.get("black") or {}).get("x") or []) not in (0, nat.count(False)):
            say("black.x: not one for each black key")
        if k["x"] < 0 or k["x"] + k["w"] > b["w"] + .5 or k["y"] + k["h"] > b["d"] + 2.5:
            say("the keys stand out of the body")
        if not 10 < k["w"] / nat.count(True) < 25:
            say(f"white keys {k['w'] / nat.count(True):.1f} mm wide")
        box = []
        for c in cs:
            if c["k"] not in KINDS:
                say(f"{c['id']}: what is a {c['k']}?")
            if c.get("job", "play") not in JOBS or c.get("sign", "play") not in SIGNS:
                say(f"{c['id']}: job {c.get('job')}, sign {c.get('sign')}")
            w, h = c.get("w", c.get("d")), c.get("h", c.get("d"))
            if not w or not h:
                say(f"{c['id']}: no size")
                continue
            if c["k"] == "fader":
                h = max(c["slot"]["h"], h)
            r = (c["x"] - w / 2, c["y"] - h / 2, c["x"] + w / 2, c["y"] + h / 2)
            if r[0] < 0 or r[1] < 0 or r[2] > b["w"] or r[3] > b["d"]:
                say(f"{c['id']} stands out of the body")
            if r[3] > k["y"] + .5 and r[2] > k["x"] and r[0] < k["x"] + k["w"]:
                say(f"{c['id']} lies on the keys")
            for o, s, oc in box:
                if "d" in oc and (c.get("round") or "d" in c) and ((oc["x"] - c["x"]) ** 2 + (oc["y"] - c["y"]) ** 2) ** .5 > (oc["d"] + w) / 2:
                    continue
                if min(r[2], s[2]) - max(r[0], s[0]) > .4 and min(r[3], s[3]) - max(r[1], s[1]) > .4:
                    say(f"{c['id']} and {o} overlap")
            box.append((c["id"], r, c))
        for key in SENDS:
            seen = {}
            for c in cs:
                v = c.get(key)
                if not v or c["k"] == "stick":
                    continue
                t = json.dumps({x: v[x] for x in v if x != "mode"}, sort_keys=True)
                if ("note" in v or "cc" in v or "bend" in v) and t in seen:
                    say(f"{key}: {seen[t]} and {c['id']} send the same, {t}")
                seen[t] = c["id"]
                if not all(0 <= v[x] <= 127 for x in ("note", "cc") if x in v) or not 1 <= v.get("ch", 1) <= 16:
                    say(f"{c['id']}: {key} {v}")
        for p in q.get("prints", []):
            if "size" in p and not (0 <= p["x"] <= b["w"] and 0 <= p["y"] <= b["d"] and .8 < p["size"] < 9):
                say(f"print {p['t']!r}: place or size")
        for t in json.dumps([c for c in q["controls"]]), json.dumps(q.get("mode")):
            if re.search(r"F0 47 .. .. 7[024]|F0 47 7F 5D (74|60|79)|21 03 40 ", t.replace("Never send 21 03 40: ", "")):
                say("a message that must never be sent")
    return bad


def slim(o, top=False):
    if isinstance(o, dict):
        return {k: slim(v) for k, v in o.items() if v not in (None, "", {}) and k not in DROP or k == "midiOut" or v is None and "id" in o and k not in DROP}
    return [slim(x) for x in o] if isinstance(o, list) else o


def load():
    l = {p.stem: json.loads(p.read_text(encoding="utf-8")) for p in DIR.glob("*.json")}
    return {k: l[k] for k in sorted(l, key=lambda k: (ORDER.index(k) if k in ORDER else 99, k))}


def pack():
    out = {}
    for k, d in load().items():
        q = {n: v for n, v in d.items() if n in KEEP}
        q["body"] = d["body"]
        r = {n: slim(v) if n != "keys" else v for n, v in q.items()}
        if d.get("sizes"):                                  # (an empty one is the base's own size)
            r["sizes"] = {s: (r.get("sizes") or {}).get(s, {}) for s in d["sizes"]}
        for s, o in (r.get("sizes") or {}).items():
            if "keys" in (d["sizes"][s] or {}):
                o["keys"] = d["sizes"][s]["keys"]
        out[k] = r
    return json.dumps(out, ensure_ascii=False, separators=(",", ":")).replace("</", "<\\/")


if __name__ == "__main__":
    want, bad = sys.argv[1:], []
    for i, d in load().items():
        if not want or i in want:
            b = check(d)
            bad += b
            print(f"{i}: {d['name']}, {len(d['controls'])} controls, sizes {' '.join(d.get('sizes') or {}) or '-'}: {'ok' if not b else f'{len(b)} to mend'}")
    print("\n".join(bad))
    print(f"packed for the page: {len(pack().encode())} B")
    sys.exit(bool(bad))
