#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The editor's sets (web/editor.html SETS): every synth and effect is a module, every favourite a factory sound of a synth that the set has
or the firmware always has, 16 of them, with the effects it plays through; the first set is what a new FM-1 gets (tools/build_module.py EXTRA);
each fits on the FM-1 (web catalogue, when it is built), and no module is in none of them."""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import gen_brand  # noqa: E402

html = (ROOT / "web" / "editor.html").read_text(encoding="utf-8")
names = json.loads(re.search(r"const ENG_ID = (\[.*?\]);", html)[1])
core, gone = (set(json.loads(re.search(k + r" = (\[.*?\])", html)[1])) for k in ("SET_CORE", "SET_GONE"))
fxmods = set(re.findall(r'\["([A-Z]+)", "[^"]+", "[^"]+", "\w+", "rkg', html[html.index("const FX_MODS"):html.index("const fxModOf")]))
bank = {(names[int(e)], n) for e, l in json.loads(gen_brand.kinds()).items() if int(e) < len(names) for n in l}
NEEDS = {("PHAT", "TUBE BASS"): "VALVE", ("PHAT", "QUAKE BASS"): "DIMEN", ("CLAVI", "ROCK GUITAR"): "AMP"}     # factory sounds that play through an effect module
sets = [(i, e.split(), x.split(), f and f.split("|")) for i, e, x, f in
        re.findall(r'\{ id: "(\w+)",[^\n]*? eng: "([^"]+)",\s*fx: "([^"]+)",\s*favs: (?:"([^"]+)"|null)', html)]
cat = ROOT / "build" / "site" / "webapp" / "editor" / "modules" / "catalog.json"
mods = [m for m in json.loads(cat.read_text())["modules"] if not m["test"]] if cat.exists() else []
pages = lambda l: sum(-(-m["size"] // 256) for m in l)
bad = 0


def ck(ok, what):
    global bad
    bad += not ok
    print(f"sets: {what:<100} {'ok' if ok else 'FAIL'}")


ck(len(sets) == 9 and sets[0][0] == "band", f"{len(sets)} sets")
for i, eng, fx, favs in sets:
    ck(len(set(eng)) == len(eng) and all(n in names and n not in core | gone for n in eng), f"{i}: its {len(eng)} synths come as modules")
    ck(len(set(fx)) == len(fx) and set(fx) <= fxmods, f"{i}: its {len(fx)} effects come as modules {set(fx) - fxmods or ''}")
    lost = [f"{e}:{n}" for (e, n), x in NEEDS.items() if e in eng and x not in fx]
    ck(not lost, f"{i}: the effects its sounds play through {lost or ''}")
    if favs:
        lost = [f for f in favs if tuple(f.split(":")) not in bank or f.split(":")[0] not in core | set(eng)]
        ck(len(favs) == 16 == len(set(favs)) and not lost, f"{i}: 16 favourites that play with it {lost or ''}")
    if mods:
        n = pages([m for m in mods if m["name"] in (eng if m["kind"] == 1 else fx)])
        ck(n <= 496, f"{i}: fits, {n} of 496 pages")
        ck(set(eng) | set(fx) <= {m["name"] for m in mods}, f"{i}: all of it in the catalogue")
if mods:
    first = {m["name"] for m in mods if not m.get("extra")}
    ck(first == set(sets[0][1]) | set(sets[0][2]), f"a new FM-1 gets the first set {first ^ (set(sets[0][1]) | set(sets[0][2])) or ''}")
    none = {m["name"] for m in mods} - {n for q in sets for n in q[1] + q[2]}
    ck(not none, f"every module is in a set {none or ''}")
sys.exit(bad > 0)
