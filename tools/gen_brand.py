#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Copy the shared brand into the web pages, in place (so each page also works opened as a file):

  assets/brand/theme.css  -> between /*THEME*/ and /*THEME-END*/ in each page's <style>
  the logo (gen_logo.py)  -> between <!--LOGO--> and <!--LOGO-END-->
  assets/brand/sea.js     -> between /*SEA*/ and /*SEA-END*/ (the logo's moving sea)
  the synths' names and icons (firmware/src/icons.c ENG_FACE, assets/icons.svg) -> /*ENGS*/{...}/*ENGS-END*/ in the editor
  the presets' kinds and the live set (firmware/src/bank.h) -> /*KINDS*/{...}/*KINDS-END*/ in the editor
  assets/controls.json -> /*CTLS*/{...}/*CTLS-END*/ in the editor
  assets/brand/third-party/m-vave.svg -> /*MVAVE*/"path"/*MVAVE-END*/ in web/fm1_model.js (the back of the 3D FM-1)

  tools/gen_brand.py           rewrite the pages
  tools/gen_brand.py --check   exit 1 if a page is out of date (tests/run_tests.sh)
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import gen_logo  # noqa: E402

PAGES = [ROOT / "web" / "editor.html", ROOT / "web" / "site" / "index.html"]


def theme():
    css = (ROOT / "assets" / "brand" / "theme.css").read_text(encoding="utf-8")
    return re.sub(r"/\*.*?\*/\s*", "", css, flags=re.S).strip()


def mvave():
    svg = (ROOT / "assets" / "brand" / "third-party" / "m-vave.svg").read_text(encoding="utf-8")
    return re.search(r'viewBox="([^"]+)"', svg).group(1), re.search(r' d="([^"]+)"', svg).group(1)


def icon_paths(k, names, dots):
    """icon k of the atlas as the paths of its three inks"""
    x0, y0, n = k % names["cols"] * names["cell"], k // names["cols"] * names["cell"], names["cell"]
    paths = ["", "", ""]
    for x, y, w, h, c in dots:
        if x0 <= x < x0 + n and y0 <= y < y0 + n:
            paths[c] += f"M{x - x0} {y - y0}h{w}v{h}h-{w}z"
    return paths


def atlas():
    names = json.loads((ROOT / "assets" / "icons.json").read_text())
    ink = {"#555": 0, "#AAA": 1, "#FFF": 2}
    return names, [(int(x), int(y), int(w), int(h), ink[c]) for x, y, w, h, c in re.findall(
        r'<rect x="(\d+)" y="(\d+)" width="(\d+)" height="(\d+)" fill="(#\w+)"/>', (ROOT / "assets" / "icons.svg").read_text())]


def tabs():
    """{"ENV 2": [paths of its icon or [], "2"] ...}: the icons of the FM-1's pages (firmware/src/icons.c tab_icon)"""
    names, dots = atlas()
    src = (ROOT / "firmware" / "src" / "icons.c").read_text(encoding="utf-8")
    src = src[src.index("static uint32_t tab_icon"):]
    out = {}
    for name, ic, tab, digit in re.findall(r"""\{"([^"]+)", (?:ICON_(\w+)|TAB\((\w+), '(\d)'\))\}""", src[:src.index("};")]):
        ic = ic or tab.replace("ICON_", "")
        out[name] = [[] if ic == "255u" else icon_paths(names["names"].index(ic.lower()), names, dots), digit]
    return json.dumps(out, separators=(",", ":"))


def engines():
    """{"TRIO": ["Three oscillators", [path of the weak ink, the middle one, the full one]] ...}: as the FM-1 shows them"""
    names, dots = atlas()
    src = (ROOT / "firmware" / "src" / "icons.c").read_text(encoding="utf-8")
    out = {}
    for name, ic, title in re.findall(r'\{"(\w+)", ICON_(\w+), "([^"]+)"\},', src[src.index("ENG_FACE[]"):]):
        out[name] = [re.sub(r"\bfm\b", "FM", title.capitalize()), icon_paths(names["names"].index(ic.lower()), names, dots)]
    return json.dumps(out, separators=(",", ":"))


def kinds():
    """{engine number: {preset: 0 keys .. 9 drums}} (firmware/src/bank.h): the order and the kinds of the FM-1's PRESETS list"""
    src = (ROOT / "firmware" / "src" / "ui.c").read_text(encoding="utf-8")
    bank = (ROOT / "firmware" / "src" / "bank.h").read_text(encoding="utf-8")
    num = {n: int(v) for n, v in re.findall(r"#define (ENGI_\w+) (\d+)u", (ROOT / "firmware" / "src" / "core.h").read_text(encoding="utf-8"))}
    order = re.search(r"enum \{ (BK_KEYS[^}]*?) \}", src).group(1).split(", ")
    out = {}
    bank = bank[bank.index("} BANK[] = {"):bank.index("#if FELUCCA_SLICE")]
    for k, e, n in re.findall(r'(?:\{|BK_SYN\(|BK_SET\()(BK_\w+), (\w+), "([^"]+)"', bank):
        e = "ENGI_" + e if "ENGI_" + e in num else e
        out.setdefault(num[e] if e in num else int(e), {})[n] = order.index(k)
    return json.dumps(out, separators=(",", ":"))


def live():
    """the live set, in its order (firmware/src/bank.h LIVE_SET)"""
    src = (ROOT / "firmware" / "src" / "bank.h").read_text(encoding="utf-8")
    src = src[src.index("LIVE_SET[] = {"):]
    return json.dumps(re.findall(r'"([^"]+)"', src[:src.index("};")]), separators=(",", ":"))


def controls():
    """what a keyboard's controls do, synth by synth (assets/controls.json)"""
    t = json.loads((ROOT / "assets" / "controls.json").read_text(encoding="utf-8"))
    return json.dumps({k: v for k, v in t.items() if k != "about"}, separators=(",", ":"))


def update(text):
    out, n1 = re.subn(r"/\*THEME\*/.*?/\*THEME-END\*/", lambda m: "/*THEME*/\n" + theme() + "\n/*THEME-END*/", text, flags=re.S)
    out, n2 = re.subn(r"<!--LOGO-->.*?<!--LOGO-END-->", lambda m: "<!--LOGO-->" + gen_logo.logo().strip() + "<!--LOGO-END-->",
                      out, flags=re.S)
    sea = (ROOT / "assets" / "brand" / "sea.js").read_text(encoding="utf-8").strip()
    out = re.sub(r"/\*SEA\*/.*?/\*SEA-END\*/", lambda m: "/*SEA*/\n" + sea + "\n/*SEA-END*/", out, flags=re.S)
    out = re.sub(r"/\*KINDS\*/.*?/\*KINDS-END\*/", lambda m: "/*KINDS*/" + kinds() + "/*KINDS-END*/", out, flags=re.S)
    out = re.sub(r"/\*LIVE\*/.*?/\*LIVE-END\*/", lambda m: "/*LIVE*/" + live() + "/*LIVE-END*/", out, flags=re.S)
    out = re.sub(r"/\*ENGS\*/.*?/\*ENGS-END\*/", lambda m: "/*ENGS*/" + engines() + "/*ENGS-END*/", out, flags=re.S)
    out = re.sub(r"/\*TABI\*/.*?/\*TABI-END\*/", lambda m: "/*TABI*/" + tabs() + "/*TABI-END*/", out, flags=re.S)
    out = re.sub(r"/\*CTLS\*/.*?/\*CTLS-END\*/", lambda m: "/*CTLS*/" + controls() + "/*CTLS-END*/", out, flags=re.S)
    vb, d = mvave()
    out = re.sub(r"/\*MVAVE\*/.*?/\*MVAVE-END\*/", lambda m: f'/*MVAVE*/{{ box: "{vb}", d: "{d}" }}/*MVAVE-END*/', out, flags=re.S)
    return out, n1, n2


def main():
    check, stale = "--check" in sys.argv, []
    for p in [*PAGES, ROOT / "web" / "fm1_model.js"]:
        old = p.read_text(encoding="utf-8")
        new, n1, n2 = update(old)
        if p in PAGES and (n1 != 1 or n2 < 1):
            sys.exit(f"{p}: needs one /*THEME*/ ... /*THEME-END*/ and a <!--LOGO--> ... <!--LOGO-END-->")
        if new != old:
            stale.append(p.relative_to(ROOT))
            if not check:
                p.write_text(new, encoding="utf-8")
    if check and stale:
        sys.exit("brand out of date (run tools/gen_brand.py): " + ", ".join(map(str, stale)))
    print("brand: " + ("up to date" if not stale else "updated " + ", ".join(map(str, stale))))


if __name__ == "__main__":
    main()
