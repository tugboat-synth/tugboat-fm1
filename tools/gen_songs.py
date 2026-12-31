#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The editor's Songs: openly licensed music as loops for the FM-1 -> web/songs/songs.json.

  tools/gen_songs.py [--check]        (--check: only say whether songs.json is what this makes)

web/songs/src has the music as it was published (LMMS projects, MIDI files); SONGS below says what plays which part,
who wrote it and under which licence. A song is a loop record (firmware/src/loop_store.c, LOP2) and the names of its
sounds: part 0 the keys, 1 a second synth, 2 the drums, 3 a third synth. At most 1920 notes and 160 bars; the four
synths share 8 voices, so chords are thinned (cap) where notes would cut each other off."""
import base64
import json
import struct
import sys
import xml.etree.ElementTree as ET
import zlib
from pathlib import Path

DIR = Path(__file__).resolve().parent.parent / "web/songs"
BAR, NOTES, BARS = 768, 1920, 160               # ticks a bar; the looper's limits
KEYS, SECOND, DRUMS, THIRD = 0, 1, 2, 3


def lmms(f):
    """an LMMS project: {track: [[(tick, length, note, level)]]} at 192 ticks a bar (a pattern's tracks: "BB name")"""
    song = ET.fromstring(zlib.decompressobj().decompress(f.read_bytes()[4:], 40_000_000).decode("utf8", "replace")).find("song")
    top, out = song.find("trackcontainer").findall("track"), {}

    def notes(p, up):
        return [(int(n.get("pos")), int(n.get("len")), int(n.get("key")) + up, float(n.get("vol", "100"))) for n in p.findall("note")]

    def up(t):                                  # LMMS counts from A4 = 57; a base note above it plays lower
        i = t.find("instrumenttrack")
        synth = i.find("instrument") is not None and i.find("instrument").get("name") == "kicker"
        return 12 - (int(float(i.get("basenote"))) - 57 if synth else 0)
    for t in top:
        if t.get("type") == "0":
            out.setdefault(t.get("name"), []).append(sorted(
                (int(p.get("pos")) + a, l, k, v) for p in t.findall("pattern") if p.get("muted", "0") != "1" for a, l, k, v in notes(p, up(t))))
    beats = [t for t in top if t.get("type") == "1"]
    inner = next((c for t in beats if (c := t.find("bbtrack/trackcontainer")) is not None and c.findall("track")), None)
    for t in inner.findall("track") if inner is not None else []:
        if t.get("type") != "0":
            continue
        ev, ps = [], t.findall("pattern")
        for p, b in zip(ps, beats):
            if b.get("muted") == "1" or p.get("muted") == "1":
                continue
            ns = notes(p, up(t))
            n = max(1, -(-max([a + 1 for a, *_ in ns] + [int(p.get("steps", "16")) * 12]) // 192)) * 192
            for c in b.findall("bbtco"):
                if c.get("muted") != "1":
                    ev += [(int(c.get("pos")) + r + a, l, k, v) for r in range(0, int(c.get("len")), n) for a, l, k, v in ns if r + a < int(c.get("len"))]
        out.setdefault("BB " + t.get("name"), []).append(sorted(ev))
    return out


def midi(f):
    """a MIDI file: {channel: [[(tick, length, note, level)]]} at 192 ticks a bar"""
    d, out = f.read_bytes(), {}
    div, i = struct.unpack(">H", d[12:14])[0], 14
    while i + 8 <= len(d):
        e, i, p, t, st, on = d[i + 8:i + 8 + struct.unpack(">I", d[i + 4:i + 8])[0]], i + 8 + struct.unpack(">I", d[i + 4:i + 8])[0], 0, 0, 0, {}

        def num():
            nonlocal p
            v = 0
            while True:
                p += 1
                v = v << 7 | e[p - 1] & 127
                if e[p - 1] < 128:
                    return v
        while p < len(e):
            t += num()
            if e[p] & 128:
                st, p = e[p], p + 1
            if st == 255:
                p += 1
                n = num()
                p += n
            elif st in (240, 247):
                n = num()
                p += n
            else:
                a, b, h, c = e[p], e[p + 1] if st >> 4 not in (12, 13) else 0, st >> 4, st & 15
                p += 1 if h in (12, 13) else 2
                if h == 9 and b:
                    on.setdefault((c, a), []).append((t, b))
                elif h in (8, 9) and on.get((c, a)):
                    s, v = on[(c, a)].pop(0)
                    out.setdefault(c, []).append((s * 48 / div, (t - s) * 48 / div, a, v))
    return {c: [sorted(v)] for c, v in out.items()}


def mono(ev):                                   # one note at a time: the lowest
    r = {}
    for e in ev:
        if e[0] not in r or e[2] < r[e[0]][2]:
            r[e[0]] = e
    return [r[t] for t in sorted(r)]


def cap(ev, n):                                 # at most n that start together: the lowest go first (the bass has them)
    r = {}
    for e in ev:
        r.setdefault(round(e[0]), {})[e[2]] = e
    return [e for t in sorted(r) for e in sorted(r[t].values(), key=lambda e: -e[2])[:n]]


def drum(ev, n):
    return [(t, 24, n, v) for t, _, _, v in ev]


def up(ev, n):
    return [(t, l, k + n, v) for t, l, k, v in ev]


def hall(mix):                                  # the last effect of the four: a hall, this wet (G_FXT ..)
    return [[52, 20], [53, mix], [54, 90], [55, 60], [56, 0], [60, 1]]


CC = {"by": ("CC BY", "https://creativecommons.org/licenses/by/3.0/"), "by4": ("CC BY 4.0", "https://creativecommons.org/licenses/by/4.0/"),
      "bysa4": ("CC BY-SA 4.0", "https://creativecommons.org/licenses/by-sa/4.0/"), "pd": ("Public domain", "https://creativecommons.org/publicdomain/mark/1.0/")}
MUT = "https://www.mutopiaproject.org/ftp/"


def krem(d):
    g = lambda n, k=0: d[n][k]
    return [(DRUMS, 105, drum(g("kick01.ogg"), 36) + drum(g("clap04.ogg"), 39) + drum(g("crash01.ogg") + g("Cymbal.ds"), 49)),
            (DRUMS, 110, drum(g("Hat_c.ds"), 42)), (SECOND, 95, mono(g("Saw Bass") + g("Saw Bass (Crushed)"))),
            (THIRD, 72, cap(g("Triangle chords var 2"), 2)), (THIRD, 62, cap(g("Sawish Chords") + g("Sawish Hit") + g("TripleOscillator"), 2)),
            (KEYS, 72, g("Triangle chords")), (KEYS, 78, g("Triangle arp")), (KEYS, 85, cap(g("8-bit pluck"), 1)), (KEYS, 100, g("Talking llama"))]


def buzzer(d):
    g = lambda n, k=0: d[n][k]
    return [(DRUMS, 105, drum(g("BB Kick"), 36) + drum(g("BB snareclap left"), 39)), (DRUMS, 85, drum(g("build snare main"), 38)),
            (DRUMS, 80, drum(g("BB hats2"), 46)), (SECOND, 84, mono(g("Bass High"))),
            (THIRD, 64, cap(g("build chords 1") + g("build chords 3"), 2)), (THIRD, 66, cap(g("Chords hi") + g("Chords low"), 2)),
            (KEYS, 74, g("intro arp")), (KEYS, 96, mono(g("Lead low")))]


def synthet(d):
    k = lambda *n: [e for e in d[9][0] if e[2] in n]
    return [(DRUMS, 105, k(36, 38, 40)), (DRUMS, 80, k(46, 42)), (DRUMS, 85, k(41, 45, 48)), (SECOND, 84, d[0][0]),
            (THIRD, 76, cap(d[6][0], 2)), (KEYS, 98, d[4][0]), (KEYS, 74, d[5][0])]


def piano(right, left, a=98, b=88):             # two hands: the right on the keys, the left on the second synth
    return lambda d: [(KEYS, a, cap(d[right][0], 4)), (SECOND, b, cap(d[left][0], 3))]


# id, title, by, licence, link, tempo, (first bar, bars), what plays, the sounds, effects. A bar is four quarters here, whatever the
# music counts in.
SONGS = [
    ("krem", "Krem Kaakkuja (Second Flight Remix)", "Greippi", "by", "https://lmms.io/lsp/", 132, (0, 64), krem,
     {"keys": "JUNO:ARP PLUCK", "second": "PHAT:TUBE BASS", "drums": "DRUMS:KIT 909", "third": "SUPER:FUTURE CHORD"}, hall(40)),
    ("buzzer", "Buzzer Beater", "Jousboxx", "bysa4", "https://lmms.io/lsp/", 128, (8, 48), buzzer,
     {"keys": "JUNO:SYNTHWAVE", "second": "PHAT:NIGHT DRIVE", "drums": "DRUMS:KIT 909", "third": "SUPER:SUPERSAW"}, hall(36)),
    ("synthet", "Syntheticity", "Tanner Helland", "by4", "https://github.com/tannerhelland/free-music", 94, (0, 29), synthet,
     {"keys": "TINES:DYNO RHODES", "second": "PHAT:PHAT BASS", "drums": "DRUMS:KIT TRAP", "third": "STRINGS:ENSEMBLE"}, hall(40)),
    ("prelude", "Prelude in C, BWV 846", "J. S. Bach", "pd", MUT + "BachJS/BWV846/wtk1-prelude1/", 60, (0, 0), piano(1, 0, 104, 92),
     {"keys": "JUNO:POLY KEYS", "second": "OBIE:OBIE STRINGS"}, hall(50)),
    ("elise", "Für Elise", "L. van Beethoven", "pd", MUT + "BeethovenLv/WoO59/fur_Elise_WoO59/", 72, (0, 0), piano(0, 1, 127, 118),
     {"keys": "TINES:RHODES", "second": "OBIE:OBIE PAD"}, hall(46)),
    ("gymnopedie", "Gymnopédie No. 1", "E. Satie", "pd", MUT + "SatieE/gymnopedie_1/", 66, (0, 0), piano(0, 1),
     {"keys": "GRAND:FELT PIANO", "second": "JUNO:JUNO 106 PAD"}, hall(60)),
    ("mountain", "In the Hall of the Mountain King", "E. Grieg", "pd", MUT + "GriegE/O46/Dans_l_antre_du_roi_de_la_montagne/", 138, (0, 0), piano(0, 1, 104, 100),
     {"keys": "TRIO:PIZZICATO", "second": "STRINGS:CELLOS"}, hall(36)),
    ("entertainer", "The Entertainer", "S. Joplin", "pd", MUT + "JoplinS/entertainer/", 72, (0, 34), piano(0, 1),
     {"keys": "GRAND:HONKY TONK", "second": "GRAND:UPRIGHT"}, hall(20)),
]


def record(layers, first, bars, bpm):
    rows, end = [], 0
    for i, (part, _, ev) in enumerate(layers):
        seen = set()
        for t, l, k, v in ev:
            t = round((t - first * 192) * 4)
            if t < 0 or bars and t >= bars * BAR or (t, k) in seen:
                continue
            seen.add((t, k))
            while k > 108:
                k -= 12
            l = max(24, round((l if l > 0 else 24) * 4) - 4)
            end = max(end, t + l)
            rows.append((t, i, part, l, k, max(1, min(127, round(v)))))
    bars = bars or -(-end // BAR)
    rows.sort()
    assert 0 < len(rows) <= NOTES and bars <= BARS and len(layers) <= 16, (len(rows), bars)
    body = bytes([lv for _, lv, _ in layers] + [127] * (16 - len(layers)))
    for t, i, part, l, k, v in rows:
        l = min(l, bars * BAR - t, 32767)
        body += struct.pack("<I", t | l << 17) + struct.pack("<I", k | (part & 1) << 7 | v << 8 | i << 15 | (part >> 1) << 19)[:3]
    h = struct.pack("<4sIHHBBBBHHII", b"LOP2", 0, len(rows), bars, len(layers), 127, 0, 0, bpm, 16, zlib.crc32(body), 0)
    return h + struct.pack("<I", zlib.crc32(h)) + body, len(rows), bars


def main():
    out = []
    for sid, title, by, lic, url, bpm, (first, bars), parts, sounds, fx in SONGS:
        f = next((DIR / "src").glob(sid + ".*"))
        layers = parts((lmms if f.suffix == ".mmpz" else midi)(f))
        rec, n, bars = record([x for x in layers if x[2]], first, bars, bpm)
        out.append({"id": sid, "title": title, "by": by, "licence": CC[lic][0], "licenceUrl": CC[lic][1], "url": url, "bpm": bpm, "bars": bars,
                    "notes": n, "sounds": sounds, "fx": fx, "loop": base64.b64encode(rec).decode()})
    s = "[\n" + ",\n".join(json.dumps(x, ensure_ascii=False) for x in out) + "\n]\n"
    f = DIR / "songs.json"
    if "--check" in sys.argv:
        same = f.exists() and f.read_text(encoding="utf8") == s
        print("songs.json " + ("matches" if same else "is NOT what tools/gen_songs.py makes: run it"))
        return 0 if same else 1
    f.write_text(s, encoding="utf8")
    for x in out:
        print(f'{x["id"]:12} {x["notes"]:5} notes {x["bars"]:4} bars {x["bars"] * 240 / x["bpm"]:5.0f} s')
    return 0


if __name__ == "__main__":
    sys.exit(main())
