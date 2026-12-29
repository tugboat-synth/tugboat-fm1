#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The Tugboat logo, from its two vector sources:

  assets/brand/mark.svg       the tugboat (240 x 240)
  assets/brand/wordmark.svg   "tugboat" (filled shapes, baseline at y = 0)

Both use filled shapes only: <path d> with absolute M L H V Q A Z, <rect> (rx), <circle>, each with a fill colour,
drawn in order with the nonzero rule. The firmware draws them as vectors (firmware/src/vg.c); the web uses the SVG.

  tools/gen_logo.py OUT.h           the firmware's vector data (VG_MARK, VG_WORD)
  tools/gen_logo.py --svg DIR       logo.svg (mark + wordmark), splash.svg, icon.svg, icon-maskable.svg
  tools/gen_logo.py --png DIR       icon-192.png, icon-512.png, icon-maskable-512.png (rsvg-convert)

The vector data (vg.c reads it), all little-endian:
  [shapes]  then per shape: [colour RGB565: 2] [contours]  then per contour: [points] [x, y: int16 each, the first
  point, on the curve], then the other points in groups of 8: a flags byte (bit k set: point k of the group is a
  quadratic control point), then dx, dy (int8 each) per point. Units: a quarter of the SVG's unit. A contour closes
  back to its first point.
"""
import math
import re
import shutil
import subprocess
import sys
from pathlib import Path

BRAND = Path(__file__).resolve().parents[1] / "assets" / "brand"
Q = 4                                   # data units per SVG unit


def inner(name):
    """the drawing of a source file: everything inside its <svg> element"""
    s = (BRAND / name).read_text(encoding="utf-8")
    return re.search(r"<svg[^>]*>(.*)</svg>", s, re.S)[1].strip()


def viewbox(name):
    return re.search(r'viewBox="([^"]+)"', (BRAND / name).read_text(encoding="utf-8"))[1]


# ---- SVG (the subset above) -> shapes: (rgb, [contour]), a contour = [(x, y, on_curve)]

def attrs(tag):
    return dict(re.findall(r'([\w-]+)="([^"]*)"', tag))


def arc_quads(cx, cy, r, a0, a1):
    """a circular arc a0 -> a1 (radians) as quadratics of at most 45 degrees: [(ctrl, end)]"""
    n = max(1, math.ceil(abs(a1 - a0) / (math.pi / 4) - 1e-9))
    d, out = (a1 - a0) / n, []
    for k in range(n):
        m, e = a0 + d * (k + 0.5), a0 + d * (k + 1)
        k_ = r / math.cos(d / 2)
        out.append(((cx + k_ * math.cos(m), cy + k_ * math.sin(m)), (cx + r * math.cos(e), cy + r * math.sin(e))))
    return out


def svg_arc(p0, r, large, sweep, p1):
    """the SVG endpoint arc (rx = ry = r, no rotation) -> quadratics"""
    (x0, y0), (x1, y1) = p0, p1
    dx, dy = (x0 - x1) / 2, (y0 - y1) / 2
    d2 = dx * dx + dy * dy
    r = max(r, math.sqrt(d2))
    f = math.sqrt(max(0.0, r * r - d2) / d2) * (1 if large != sweep else -1)
    cx, cy = (x0 + x1) / 2 + f * dy, (y0 + y1) / 2 - f * dx
    a0, a1 = math.atan2(y0 - cy, x0 - cx), math.atan2(y1 - cy, x1 - cx)
    if sweep and a1 < a0:
        a1 += 2 * math.pi
    if not sweep and a1 > a0:
        a1 -= 2 * math.pi
    return arc_quads(cx, cy, r, a0, a1)


def path_contours(d):
    toks = re.findall(r"[MLHVQAZ]|-?\d*\.?\d+(?:e-?\d+)?", d)
    if re.search(r"[mlhvqazcstCST]", d):
        raise SystemExit(f"gen_logo: path {d[:40]!r}: only absolute M L H V Q A Z")
    out, cur, i, cmd, pos = [], None, 0, None, (0.0, 0.0)

    def num():
        nonlocal i
        i += 1
        return float(toks[i - 1])
    while i < len(toks):
        if re.fullmatch(r"[A-Z]", toks[i]):
            cmd = toks[i]
            i += 1
        if cmd == "M":
            pos = (num(), num())
            cur = [(pos[0], pos[1], True)]
            out.append(cur)
            cmd = "L"
        elif cmd == "L":
            pos = (num(), num())
            cur.append((pos[0], pos[1], True))
        elif cmd == "H":
            pos = (num(), pos[1])
            cur.append((pos[0], pos[1], True))
        elif cmd == "V":
            pos = (pos[0], num())
            cur.append((pos[0], pos[1], True))
        elif cmd == "Q":
            c, pos = (num(), num()), (num(), num())
            cur += [(c[0], c[1], False), (pos[0], pos[1], True)]
        elif cmd == "A":
            r, _r2, _rot, large, sweep = num(), num(), num(), num(), num()
            end = (num(), num())
            for c, e in svg_arc(pos, r, int(large), int(sweep), end):
                cur += [(c[0], c[1], False), (e[0], e[1], True)]
            pos = end
        elif cmd == "Z":
            pos = cur[0][:2]
            cmd = None
        else:
            raise SystemExit(f"gen_logo: path {d[:40]!r}: unexpected {toks[i]!r}")
    for c in out:                       # a closing point equal to the first: dropped (the contour closes itself)
        if len(c) > 1 and c[-1][2] and abs(c[-1][0] - c[0][0]) < 1e-6 and abs(c[-1][1] - c[0][1]) < 1e-6:
            c.pop()
    return out


def rect_contour(x, y, w, h, rx):
    if rx <= 0:
        return [(x, y, True), (x + w, y, True), (x + w, y + h, True), (x, y + h, True)]
    c, pi = [], math.pi
    for cx, cy, a in ((x + w - rx, y + rx, -pi / 2), (x + w - rx, y + h - rx, 0), (x + rx, y + h - rx, pi / 2),
                      (x + rx, y + rx, pi)):
        c.append((cx + rx * math.cos(a), cy + rx * math.sin(a), True))
        for ctl, e in arc_quads(cx, cy, rx, a, a + pi / 2):
            c += [(ctl[0], ctl[1], False), (e[0], e[1], True)]
    return c


def shapes(name, src=None):
    out = []
    for tag in re.findall(r"<(?:path|rect|circle)\b[^>]*>", inner(name) if src is None else src):
        a = attrs(tag)
        fill = a.get("fill", "")
        if not re.fullmatch(r"#[0-9A-Fa-f]{3}|#[0-9A-Fa-f]{6}", fill):
            raise SystemExit(f"gen_logo: {name}: {tag[:50]}: a fill colour #rgb or #rrggbb is needed")
        h = fill[1:] if len(fill) == 7 else "".join(ch * 2 for ch in fill[1:])
        rgb = tuple(int(h[k:k + 2], 16) for k in (0, 2, 4))
        if tag.startswith("<path"):
            cs = path_contours(a["d"])
        elif tag.startswith("<rect"):
            cs = [rect_contour(float(a.get("x", 0)), float(a.get("y", 0)), float(a["width"]), float(a["height"]),
                               float(a.get("rx", 0)))]
        else:
            cx, cy, r = float(a["cx"]), float(a["cy"]), float(a["r"])
            c = [(cx + r, cy, True)]
            for ctl, e in arc_quads(cx, cy, r, 0, 2 * math.pi)[:-1]:
                c += [(ctl[0], ctl[1], False), (e[0], e[1], True)]
            c.append((*arc_quads(cx, cy, r, 0, 2 * math.pi)[-1][0], False))
            cs = [c]
        out += [(rgb, g) for g in side_by_side(cs)]
    return out


def side_by_side(cs):
    """contours that share no column are shapes of their own (letters): fewer edges at a time for vg.c"""
    groups = []
    for c in sorted(cs, key=lambda c: min(p[0] for p in c)):
        lo, hi = min(p[0] for p in c) - 1, max(p[0] for p in c) + 1
        if groups and lo <= groups[-1][0]:
            groups[-1] = (max(hi, groups[-1][0]), groups[-1][1] + [c])
        else:
            groups.append((hi, [c]))
    return [g for _, g in groups]


# ---- shapes -> bytes

def fit(contour):
    """quantise to data units; split lines and quadratics until every step fits in an int8"""
    pts = [(round(x * Q), round(y * Q), on) for x, y, on in contour]
    out, n = [pts[0]], len(pts)
    i = 1
    while i <= n:
        p = pts[i % n]
        if p[2]:                                        # a line from the last point
            a = out[-1] if i < n else out[-1]
            if i == n:
                p = pts[0]
            steps = max(1, math.ceil(max(abs(p[0] - a[0]), abs(p[1] - a[1])) / 120))
            for k in range(1, steps + 1):
                if i == n and k == steps:
                    break                               # (the first point again: implicit)
                out.append((a[0] + round((p[0] - a[0]) * k / steps), a[1] + round((p[1] - a[1]) * k / steps), True))
            i += 1
        else:                                           # a quadratic: control p, end the next point
            a, e = out[-1], pts[(i + 1) % n]
            if not e[2]:
                raise SystemExit("gen_logo: two control points in a row")
            todo = [(a, p, e)]
            while todo:
                q0, c, q1 = todo.pop(0)
                if max(abs(c[0] - q0[0]), abs(c[1] - q0[1]), abs(q1[0] - c[0]), abs(q1[1] - c[1])) <= 120:
                    out.append((c[0], c[1], False))
                    if not (i + 1 == n and q1 is e):
                        out.append((q1[0], q1[1], True))
                    continue
                m0 = ((q0[0] + c[0]) / 2, (q0[1] + c[1]) / 2)
                m1 = ((c[0] + q1[0]) / 2, (c[1] + q1[1]) / 2)
                mid = (round((m0[0] + m1[0]) / 2), round((m0[1] + m1[1]) / 2), True)
                todo[0:0] = [(q0, (round(m0[0]), round(m0[1]), False), mid), (mid, (round(m1[0]), round(m1[1]), False), q1)]
            i += 2
    return out


def encode(name, src=None):
    sh = shapes(name, src)
    b = bytearray([len(sh)])
    for (r, g, bl), cs in sh:
        c565 = ((r >> 3) << 11) | ((g >> 2) << 5) | (bl >> 3)
        b += c565.to_bytes(2, "little") + bytes([len(cs)])
        for c in cs:
            pts = fit(c)
            if len(pts) > 255:
                raise SystemExit(f"gen_logo: {name}: a contour of {len(pts)} points (at most 255)")
            b.append(len(pts))
            b += pts[0][0].to_bytes(2, "little", signed=True) + pts[0][1].to_bytes(2, "little", signed=True)
            rest = pts[1:]
            for k in range(0, len(rest), 8):
                grp = rest[k:k + 8]
                b.append(sum(1 << j for j, p in enumerate(grp) if not p[2]))
                prev = pts[k]
                for p in grp:
                    b += bytes([(p[0] - prev[0]) & 255, (p[1] - prev[1]) & 255])
                    prev = p
    return bytes(b)


PAGES, PAGE_STEP = ["ENV", "LFO", "FX", "SEL", "EDIT", "GLO", "SAVE", "ARP", "LOOP"], 50


def header(path):
    L = ["/* generated by tools/gen_logo.py from assets/brand (the format: there) */", "#pragma once", "#include <stdint.h>"]
    total = 0
    for sym, name in (("VG_MARK", "mark.svg"), ("VG_WORD", "wordmark.svg")):
        d = encode(name)
        total += len(d)
        vb = [float(v) for v in viewbox(name).split()]
        L.append(f"#define {sym}_VB {{{int(vb[0] * Q)}, {int(vb[1] * Q)}, {int(vb[2] * Q)}, {int(vb[3] * Q)}}}")
        L.append(f"static const uint8_t {sym}[{len(d)}] = {{")
        for k in range(0, len(d), 24):
            L.append("    " + ", ".join(str(x) for x in d[k:k + 24]) + ",")
        L.append("};")
    body = inner("pages.svg")                   # the pages' pictures: one after the other, x from 0
    L.append(f"/* the pictures of the pages (assets/brand/pages.svg), {len(PAGES)}: {' '.join(PAGES)}; every {PAGE_STEP}, 48 x 30 */")
    data = [encode("pages.svg", re.search(rf'<g id="{n}">(.*?)</g>', body, re.S)[1]) for n in PAGES]
    total += sum(map(len, data))
    for n, d in zip(PAGES, data):
        L.append(f"static const uint8_t VG_P_{n}[{len(d)}] = {{" + ", ".join(map(str, d)) + "};")
    L.append(f"static const struct {{ const char *name; const uint8_t *d; }} VG_PAGE[{len(PAGES)}] = {{" + ", ".join(f'{{"{n}", VG_P_{n}}}' for n in PAGES) + "};")
    L.append(f"#define VG_PAGE_STEP {PAGE_STEP}")
    boat = len(re.findall(r"<(?:path|rect|circle)\b", re.search(r'<g class="boat">(.*?)</g>', inner("mark.svg"), re.S)[1]))
    L.append(f"#define VG_MARK_BOAT {boat}u   /* the mark's first shapes: the boat without the sea */")
    (mx, my, ms), (wx, wy, ww) = SPLASH["mark"], SPLASH["word"]
    L.append(f"#define VG_SPLASH_MARK {{{mx}, {my}, {ms}}}   /* x, y, size (pixels) */")
    L.append(f"#define VG_SPLASH_WORD {{{wx}, {wy}, {ww}}}   /* x, y, width */")
    L.append(f"#define VG_SPLASH_H {SPLASH_H}")
    Path(path).write_text("\n".join(L) + "\n")
    print(f"logo: vectors {total} B -> {path}")


# ---- the composed SVGs and the web's PNGs

def place(name, x, y, w, h):
    return f'<svg x="{x:g}" y="{y:g}" width="{w:g}" height="{h:g}" viewBox="{viewbox(name)}">{inner(name)}</svg>'


def doc(W, H, body, bg=None, rx=0):
    back = f'<rect width="{W}" height="{H}" rx="{rx}" fill="{bg}"/>' if bg else ""
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W}" height="{H}" role="img" '
            f'aria-label="Tugboat">\n<!-- generated by tools/gen_logo.py from mark.svg and wordmark.svg -->\n{back}{body}\n</svg>\n')


def word_wh():
    vb = [float(v) for v in viewbox("wordmark.svg").split()]
    return vb[2], vb[3]


def mark(x, y, s):
    return place("mark.svg", x, y, s, s)


def word(x, y, w):
    ww, wh = word_wh()
    return place("wordmark.svg", x, y, w, w * wh / ww)


# where the boot splash puts them (splash.c draws the same from the vector data)
SPLASH = {"mark": (45, -11, 150), "word": (36, 134, 168)}
SPLASH_H = 188


def logo():          # side by side, for the README and the web page
    return doc(900, 300, mark(20, 16, 268) + word(318, 80, 546), "#000", 36)


def splash():
    (mx, my, ms), (wx, wy, ww) = SPLASH["mark"], SPLASH["word"]
    return doc(240, SPLASH_H, mark(mx, my, ms) + word(wx, wy, ww), "#000")


def icon(maskable=False):   # the app icon: the mark on black (full-bleed and smaller when maskable)
    s = 400 if maskable else 470
    return doc(512, 512, mark((512 - s) / 2, (512 - s) / 2, s), "#000", 0 if maskable else 96)


def svgs():
    return {"logo.svg": logo(), "splash.svg": splash(), "icon.svg": icon(), "icon-maskable.svg": icon(True)}


def write_svg(out):
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    for name, s in svgs().items():
        (out / name).write_text(s, encoding="utf-8")
    print(f"logo: {', '.join(svgs())} -> {out}")


def write_png(out):
    exe = shutil.which("rsvg-convert")
    if not exe:
        raise SystemExit("gen_logo: the web icons need rsvg-convert (brew install librsvg / apt install librsvg2-bin)")
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    for name, s, w in (("icon-192.png", icon(), 192), ("icon-512.png", icon(), 512),
                       ("icon-maskable-512.png", icon(True), 512)):
        subprocess.run([exe, "-w", str(w), "-h", str(w), "-o", str(out / name)], input=s.encode(), check=True)
    print(f"logo: PNGs -> {out}")


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] in ("--svg", "--png"):
        (write_svg if sys.argv[1] == "--svg" else write_png)(sys.argv[2])
    elif len(sys.argv) == 2 and not sys.argv[1].startswith("-"):
        header(sys.argv[1])
    else:
        sys.exit(__doc__)
