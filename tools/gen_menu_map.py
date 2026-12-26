#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 3dSam (Tugboat)
"""The menus, from the firmware's own tables (tools/menu_map.c), into the pages that show them:

  docs/guide.md         the table between <!--MENU MAP--> and <!--MENU MAP END-->
  web/site/index.html   the map between /*MENUS*/ and /*MENUS-END*/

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
    "FX": ("Effects for the sound and the whole mix.", ""),
    "SEL": ("Play in a key: scales and chords on the keys.", "Any key is the root."),
    "ENV": ("How the sound rises and falls, and a second envelope that can loop.", ""),
    "LFO": ("Movement: three LFOs, the 12-slot matrix and a modulation sequencer.", ""),
    "EDIT": ("The sound: its engine's values, then how it plays.", "The black keys do what is printed on them: OP1 to OP6 an FMX sound's operators, PIT its pitch, GLO its level and pan, MONO and POLY the voices."),
    "GLO": ("Settings for everything: tempo, tuning, MIDI, the screen, Bluetooth.", ""),
    "SAVE": ("Find and keep sounds.", "The 16 white keys are 16 favourites. An empty one keeps the sound you have now."),
    "ARP": ("The arpeggiator, and variations of it.", ""),
    "SEQ": ("The looper, as a loop pedal: REC, play, REC. It loops; REC again layers on top.", "OCT− takes the last layer off, OCT+ brings it back."),
}
KEY_TEXT = {"ARP": "Each white key is a mode."}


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


def main():
    menus, stale = read(), []
    for path, a, z, new in ((ROOT / "docs" / "guide.md", "<!--MENU MAP-->", "<!--MENU MAP END-->", table(menus)),
                            (ROOT / "web" / "site" / "index.html", "/*MENUS*/", "/*MENUS-END*/", web(menus))):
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
