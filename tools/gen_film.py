#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""What the website's 3D FM-1 shows: web/film.c plays the firmware's real UI and records its screens and lights; this
builds and runs it with the host compiler and packs the result (after ./build.sh: it needs build/gen).

  tools/gen_film.py [OUT]     -> build/film.json (web/make_site.py puts it into the overview page)

The JSON: pal (the colours, "rrggbb"), z (base64 of the zlib stream of all the screens, a byte a pixel, each XORed with
the one before), clips {name: [[screen, ms, lights low, lights high, buttons down, keys down, knobs x 7], ...]}."""
import base64
import json
import os
import shlex
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HEAD, PIX = struct.Struct("<12sHIIHI7h"), 240 * 240


def record():
    with tempfile.TemporaryDirectory() as tmp:
        exe, raw = Path(tmp) / "film", Path(tmp) / "film.bin"
        subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-O2", "-w", "-DTUGBOAT_SYNTH=1", "-Ibuild/gen", "-Ifirmware/src", "-Ifirmware/hal",
                        "-o", exe, "web/film.c", "-lm"], cwd=ROOT, check=True)
        subprocess.run([exe, raw], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
        return raw.read_bytes()


def main(out):
    raw, size = record(), HEAD.size + 2 * PIX
    clips, screens, seen = {}, [], {}
    for at in range(0, len(raw), size):
        name, ms, lo, hi, down, keys, *knobs = HEAD.unpack_from(raw, at)
        px = raw[at + HEAD.size:at + size]
        if px not in seen:
            seen[px] = len(screens)
            words = struct.unpack(f">{PIX}H", px)            # the canvas is byte-swapped, as the LCD takes it
            screens.append(words)
        clips.setdefault(name.rstrip(b"\0").decode(), []).append([seen[px], ms, lo, hi, down, keys, *knobs])
    count = {}
    for s in screens:
        for w in s:
            count[w] = count.get(w, 0) + 1
    keep = sorted(count, key=count.get, reverse=True)       # the 256 used most; a rarer one (an edge's shade) becomes the nearest of them
    keep, rest = keep[:256], keep[256:]
    near = lambda a: min(keep, key=lambda b: 4 * ((a >> 11) - (b >> 11)) ** 2 + ((a >> 5 & 63) - (b >> 5 & 63)) ** 2 + 4 * ((a & 31) - (b & 31)) ** 2)
    pal = {w: i for i, w in enumerate(keep)}
    to = {**pal, **{w: pal[near(w)] for w in rest}}
    screens = [bytes(map(to.__getitem__, s)) for s in screens]
    prev, stream = 0, bytearray()
    for s in screens:
        cur = int.from_bytes(s, "little")
        stream += (cur ^ prev).to_bytes(PIX, "little")
        prev = cur
    z = base64.b64encode(zlib.compress(bytes(stream), 9)).decode()
    rgb = [f"{(w >> 11) * 255 // 31:02x}{(w >> 5 & 63) * 255 // 63:02x}{(w & 31) * 255 // 31:02x}" for w in pal]
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps({"pal": rgb, "n": len(screens), "z": z, "clips": clips}, separators=(",", ":")), encoding="utf-8")
    print(f"film: {sum(map(len, clips.values()))} frames in {len(clips)} clips, {len(screens)} screens, {len(rgb)} colours, "
          f"{out.stat().st_size} B -> {out}")


if __name__ == "__main__":
    main(Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "build" / "film.json")
