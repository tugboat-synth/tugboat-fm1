#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 3dSam (Tugboat)
"""The menus, from the firmware's own tables (tools/menu_map.c), into the pages that show them:

  docs/guide.md         the table between <!--MENU MAP--> and <!--MENU MAP END-->
  web/site/index.html   the map between /*MENUS*/ and /*MENUS-END*/
  web/editor.html       the whole tree, down to every knob's values, between /*MENUTREE*/ and /*MENUTREE-END*/

gen_menu_map.py [--check]     (needs build/gen: ./build.sh makes it)
--check only compares: exit 1 when a page is out of date.
"""
import json
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TEXT = {
    "FX": ("Effects.", ""),
    "SEL": ("Scales and chords.", "Press a key to choose the root note."),
    "ENV": ("Two envelopes. The second one can loop.", ""),
    "LFO": ("Three LFOs, a modulation matrix with 12 slots, and a modulation sequencer.", ""),
    "EDIT": ("Synth settings, level, pan and voices.", "The black keys are shortcuts for what is printed on them. OP1 to OP6 are the operators of FMX sounds, PIT is pitch, GLO is synth, level and pan, MONO and POLY are the voices."),
    "GLO": ("Settings like tempo, tuning, MIDI, screen and Bluetooth.", ""),
    "SAVE": ("Find and save sounds.", "The 16 white keys are your favourites. Press an empty one to save the current sound there."),
    "ARP": ("Arpeggiator.", ""),
    "SEQ": ("Looper. Press REC, play, and press REC again to loop. Press REC once more to add a layer.", "OCT− removes the last layer, OCT+ brings it back."),
}
KEY_TEXT = {"ARP": "The white keys choose the mode."}
# the two pages whose knobs the firmware draws itself (ui_draw.c draw_columns)
FIXED = {"PRESETS": [["No.", "1", "the last"], ["ENG", "all", "one synth"], ["KIND", ["KEYS", "ORGN", "STRG", "PAD", "BRAS", "LEAD", "PLCK", "BASS", "FX", "DRUM"]], ["FAV", ["--", "ON"]]],
         "USER": [["SLOT", "1", "the last"], ["LOAD", ["--", "GO"]], ["ERASE", ["--", "GO"]], ["SAVE", ["--", "GO"]]]}


def read():
    cc = os.environ.get("CC", "cc").split()
    with tempfile.TemporaryDirectory() as d:
        exe = Path(d) / "menu_map"
        subprocess.run([*cc, "-O1", "-w", "-DTUGBOAT_SYNTH=1", "-Ibuild/gen", "-Ifirmware/src", "-Ifirmware/hal", "-o", str(exe),
                        "tools/menu_map.c", "-lm"], cwd=ROOT, check=True)
        return json.loads(subprocess.run([str(exe)], cwd=ROOT, check=True, capture_output=True, text=True).stdout)


def table(menus):
    rows = ["| Button | Tap: its pages, in order | Held + a white key |", "| --- | --- | --- |"]
    for m in menus:
        b = m["button"]
        pages = " › ".join(p["title"] for p in m["pages"] if not p["fmx"])
        extra = [p["title"] for p in m["pages"] if p["fmx"]]
        if extra:
            pages += ". FMX sounds: " + ", ".join(extra)
        keyed = sorted([[p["key"], p["title"]] for p in m["pages"] if p["key"] and not p["fmx"]] + m["keys"])
        keys = ", ".join(f"{k} {n}" for k, n in keyed) if keyed else ""
        note = TEXT[b][1]
        rows.append(f"| **{b}** | {pages} | {' '.join(x for x in (keys + ('.' if keys and note else ''), note) if x)} |")
    return "\n".join(rows)


def web(menus):
    out = []
    for m in menus:
        b = m["button"]
        out.append({"b": b, "t": TEXT[b][0], "h": TEXT[b][1] or KEY_TEXT.get(b, ""),
                    "p": [[p["title"], p["key"], p["knobs"], [x for x in p.get("algorithm", []) if x != "-"], int(p["fmx"])] for p in m["pages"]],
                    "k": m["keys"]})
    return "const MENUS = [\n" + ",\n".join("  " + json.dumps(x, ensure_ascii=False) for x in out) + "\n];"


def tree(data):
    """[button, about, [key, what] .., pages [title, key, knobs, ALGORITHM, kind]]; kind: 1 FMX only, 2 the synth's own (its n-th)"""
    out = []
    for m in data["menus"]:
        pages = []
        for p in m["pages"]:
            kind = 1 if p["fmx"] else 0
            if m["button"] == "EDIT" and p["title"] in ("EDIT 1", "EDIT 2"):
                kind = 2
            pages.append([p["title"], p["key"], p["full"] or FIXED.get(p["title"], []), [x for x in p.get("algorithm", []) if x != "-"], kind])
        out.append([m["button"], TEXT[m["button"]][0], TEXT[m["button"]][1] or KEY_TEXT.get(m["button"], ""), m["keys"], pages])
    d = {"menus": out, "synths": {x["name"]: [x["home"], x["edit"], x["filter"]] for x in data["synths"]}, "effects": data["effects"], "settings": data["settings"]}
    return "const MENUTREE = " + json.dumps(d, ensure_ascii=False, separators=(",", ":")) + ";"


def main():
    data, stale = read(), []
    menus = data["menus"]
    for path, a, z, new in ((ROOT / "docs" / "guide.md", "<!--MENU MAP-->", "<!--MENU MAP END-->", table(menus)),
                            (ROOT / "web" / "site" / "index.html", "/*MENUS*/", "/*MENUS-END*/", web(menus)),
                            (ROOT / "web" / "editor.html", "/*MENUTREE*/", "/*MENUTREE-END*/", tree(data))):
        old = path.read_text(encoding="utf-8")
        text, n = re.subn(re.escape(a) + ".*?" + re.escape(z), lambda m: f"{a}\n{new}\n{z}", old, flags=re.S)
        if n != 1:
            sys.exit(f"{path}: needs one {a} ... {z}")
        if text != old:
            stale.append(str(path.relative_to(ROOT)))
            if "--check" not in sys.argv:
                path.write_text(text, encoding="utf-8")
    if stale and "--check" in sys.argv:
        sys.exit("menu map out of date (run tools/gen_menu_map.py): " + ", ".join(stale))
    print("menu map: " + ("updated " + ", ".join(stale) if stale else "up to date"))


if __name__ == "__main__":
    main()
