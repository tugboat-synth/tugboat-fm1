#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The editor's songs (web/songs/songs.json): what tools/gen_songs.py makes now, valid loop records (firmware/src/loop_store.c), every sound a
factory sound of the firmware, an author, a licence that allows changes and a link."""
import base64
import json
import struct
import subprocess
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import gen_brand  # noqa: E402
import re  # noqa: E402

names = json.loads(re.search(r"const ENG_ID = (\[.*?\]);", (ROOT / "web/editor.html").read_text(encoding="utf-8"))[1])
bank = {f"{names[int(e)]}:{n}" for e, l in json.loads(gen_brand.kinds()).items() if int(e) < len(names) for n in l}
bad = 0


def ck(ok, what):
    global bad
    bad += not ok
    print(f"songs: {what:<100} {'ok' if ok else 'FAIL'}")


ck(subprocess.run([sys.executable, str(ROOT / "tools/gen_songs.py"), "--check"], stdout=subprocess.DEVNULL).returncode == 0, "songs.json is up to date")
songs = json.loads((ROOT / "web/songs/songs.json").read_text(encoding="utf-8"))
ck(len({s["id"] for s in songs}) == len(songs) >= 5, f"{len(songs)} songs")
for s in songs:
    b = base64.b64decode(s["loop"])
    magic, _, n, bars, layers, level, _, _, bpm, more, crc, _, hcrc = struct.unpack("<4sIHHBBBBHHIII", b[:32])
    ck(magic == b"LOP2" and more == 16 and all(k != 35 for k, _ in s["fx"]) and len(b) == 48 + 7 * n and crc == zlib.crc32(b[32:]) and hcrc == zlib.crc32(b[:28]) and 0 < n <= 1920
       and 0 < bars <= 160 and 0 < layers <= 16 and level < 128 and 40 <= bpm <= 240, f"{s['id']}: a loop of {n} notes, {bars} bars, {layers} tracks")
    parts, ok, at = set(), True, 0
    for i in range(n):
        w = struct.unpack("<I", b[48 + 7 * i:52 + 7 * i])[0]
        x = b[52 + 7 * i] | b[53 + 7 * i] << 8 | b[54 + 7 * i] << 16
        t, d = w & 0x1FFFF, w >> 17
        ok = ok and at <= t < bars * 768 and 0 < d <= bars * 768 - t and (x >> 15 & 15) < layers and x >> 8 & 127
        parts.add((x >> 7 & 1) | (x >> 19 & 1) << 1)
        at = t
    ck(ok and parts == {("keys", "second", "drums", "third").index(k) for k in s["sounds"]}, f"{s['id']}: its notes in order, a sound for every part")
    lost = [q for q in s["sounds"].values() if q not in bank]
    ck(not lost, f"{s['id']}: its sounds are factory sounds {lost or ''}")
    ck(bool(s["by"]) and s["licence"] in ("CC BY", "CC BY 4.0", "CC BY-SA 4.0", "Public domain") and s["url"].startswith("https://"), f"{s['id']}: {s['by']}, {s['licence']}")
sys.exit(1 if bad else 0)
