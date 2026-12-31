#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
"""Make the site (GitHub Pages):

  index.html                  the overview (web/site/index.html): what Tugboat is, the controls, the menus
  firmware/tugboat-VER.fwsc   the package
  webapp/editor/index.html    editor.html, the editor and the installer (its Install tab: fm1pkg.js, fm1ota.js and the
                              package's metadata inlined); its demo (fm1_model.js and play/play_page.js inlined,
                              play_worker.js and fm1.wasm next to it: tools/gen_play.py); wavetables.bin, the shipped ones
  webapp/installer/index.html a redirect to editor/#install (the old address)
  webapp/editor/tugboat-editor.html  the editor in one file, for offline use: its links online, without the demo
  webapp/sw.js, webapp/tugboat.webmanifest, webapp/icon-*.png  the site without internet: an installable app; the
                              icons are rasterized here from assets/brand (tools/gen_logo.py)

  web/make_site.py build/tugboat.fwsc X.Y OUT_DIR [--beta]
  (--beta: web/beta_banner.html at the top of the Install tab)

The package identity (FM-1_9xx) is read from the package; the device reports it after the install.
"""
import hashlib
import json
import re
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "tools"))
import gen_logo  # noqa: E402  (the icons and the logo, from assets/brand)
from check_controllers import pack  # noqa: E402
ONLINE = "https://tugboat-synth.github.io/tugboat-fm1/"               # (the offline editor's links)


def offline_editor(html):
    """editor.html as one file for the disk: the download link out, the relative links online"""
    if 'href="../../' not in html:
        raise SystemExit('editor.html must link to the overview (href="../../"); update make_site.py')
    if html.count('WT_ORIG = "wavetables.bin"') != 1:
        raise SystemExit("editor.html must set WT_ORIG once; update make_site.py")
    if html.count('MOD_CAT = "modules/"') != 1:
        raise SystemExit("editor.html must set MOD_CAT once; update make_site.py")
    html = html.replace('WT_ORIG = "', f'WT_ORIG = "{ONLINE}webapp/editor/').replace('MOD_CAT = "', f'MOD_CAT = "{ONLINE}webapp/editor/')
    html = html.replace('href="../../', 'href="' + ONLINE).replace("/*FM1-MODEL*/", "").replace("/*FM1-PLAY*/", "")
    for pat, what in ((r"<!--DL-->.*?<!--/DL-->", "<!--DL-->...<!--/DL-->"),       # (the file has no site
                      (r"<!--PWA-->.*?<!--/PWA-->", "<!--PWA-->...<!--/PWA-->"),    # around it: no app to
                      (r"/\*PWA\*/.*?/\*/PWA\*/", "/*PWA*/.../*/PWA*/"),           # install, no copy kept)
                      (r'<button id="install"[^>]*></button>\s*', '<button id="install">')):
        html, n = re.subn(pat, "", html, flags=re.S)
        if n != 1:
            raise SystemExit(f"editor.html must contain {what} once; update make_site.py")
    return html


DEMO = ("fm1.wasm", "play_worker.js", "play_boot.js", "mboot.wasm")
ICONS = ("icon-192.png", "icon-512.png", "icon-maskable-512.png")


def app_files(out, version, fw_name):
    """webapp/: the manifest, the icons and sw.js with the list of what it keeps (relative to webapp/) and a
    stamp of their contents, so any change makes a new sw.js and the browser takes the new site"""
    app = out / "webapp"
    gen_logo.write_png(app)                       # icon-192.png, icon-512.png, icon-maskable-512.png (+ logo, splash)
    for f in ("logo.png", "splash.png"):
        (app / f).unlink(missing_ok=True)
    manifest = {
        "name": "Tugboat", "short_name": "Tugboat", "id": "editor/", "start_url": "editor/", "scope": "./",
        "display": "standalone", "background_color": "#000000", "theme_color": "#000000",
        "description": "Tugboat for the M-VAVE FM-1: the editor and the installer, also offline",
        "icons": [{"src": "icon-192.png", "sizes": "192x192", "type": "image/png", "purpose": "any"},
                  {"src": "icon-512.png", "sizes": "512x512", "type": "image/png", "purpose": "any"},
                  {"src": "icon-maskable-512.png", "sizes": "512x512", "type": "image/png", "purpose": "maskable"}],
    }
    (app / "tugboat.webmanifest").write_text(json.dumps(manifest, indent=1) + "\n", encoding="utf-8")
    keep = {"installer/": app / "installer" / "index.html", "editor/": app / "editor" / "index.html",
            "../firmware/" + fw_name: out / "firmware" / fw_name, "tugboat.webmanifest": app / "tugboat.webmanifest"}
    for f in DEMO:
        if (app / "editor" / f).exists():
            keep["editor/" + f] = app / "editor" / f
    keep["editor/wavetables.bin"] = app / "editor" / "wavetables.bin"
    keep["editor/songs/songs.json"] = app / "editor" / "songs" / "songs.json"
    for f in sorted((app / "editor" / "modules").glob("*")):
        keep["editor/modules/" + f.name] = f
    for f in ICONS:
        keep[f] = app / f
    h = hashlib.sha256()
    for k in sorted(keep):
        h.update(k.encode() + b"\0" + keep[k].read_bytes())
    sw = (HERE / "sw.js").read_text(encoding="utf-8")
    for mark in ("/*STAMP*/", "/*FILES*/[]"):
        if sw.count(mark) != 1:
            raise SystemExit(f"sw.js must contain {mark} once; update make_site.py")
    sw = sw.replace("/*STAMP*/", f"{version}-{h.hexdigest()[:12]}").replace("/*FILES*/[]", json.dumps(sorted(keep)))
    (app / "sw.js").write_text(sw, encoding="utf-8")
    return sorted(keep)


def modules(to):
    """the catalogue for the editor's Modules tab, when tools/build_module.py has made one (docs/modules.md)"""
    shutil.rmtree(to, ignore_errors=True)
    src = HERE.parent / "build" / "modules"
    if (src / "catalog.json").exists():
        to.mkdir()
        shutil.copy(src / "catalog.json", to)
        for m in json.loads((src / "catalog.json").read_text())["modules"]:
            shutil.copy(src / m["file"], to)


REDIRECT = """<!doctype html>
<meta charset="utf-8"><title>Install Tugboat</title>
<meta http-equiv="refresh" content="0; url=../editor/#install">
<script>location.replace("../editor/" + location.search + "#install");</script>
<a href="../editor/#install">Install Tugboat</a>
"""

BLOCKS, BLK, KEEP = 20, 0x30, 0x2F


def strip_module(src):
    src = re.sub(r"^export\s+", "", src, flags=re.M)
    return re.sub(r"^import .*?;\n", "", src, flags=re.M)


def product_of(raw):
    """the package identity: one marker byte after each of the first 20 blocks (fm1pkg.js productOf)"""
    return "".join(chr((m - i - 1) & 0xFF) for i in range(BLOCKS) if (m := raw[i * BLK + KEEP]) != 0x7D)


def main(pkg, version, out):
    pkg, out = Path(pkg), Path(out)
    raw = pkg.read_bytes()
    product = product_of(raw)
    if not re.fullmatch(r"FM-1_9\d\d", product):
        raise SystemExit(f"{pkg}: identity {product!r} is not a Felucca package (FM-1_9xx)")
    if b"FELUCCA-LOADER-1" not in raw:              # marker of firmware/loader
        raise SystemExit(f"{pkg}: no Felucca update loader in it")
    lib = strip_module((HERE / "fm1pkg.js").read_text(encoding="utf-8")) + "\n" + \
        strip_module((HERE / "fm1ota.js").read_text(encoding="utf-8"))
    name = f"tugboat-{re.sub(r'[^A-Za-z0-9.-]', '-', version)}.fwsc"
    meta = json.dumps({"version": version, "product": product, "pkg": "../../firmware/" + name,
                       "sha256": hashlib.sha256(raw).hexdigest()})   # the page checks the download against it
    inst, ed, fw = out / "webapp" / "installer", out / "webapp" / "editor", out / "firmware"
    for d in (inst, ed, fw):
        d.mkdir(parents=True, exist_ok=True)
    banner = ""
    if "--beta" in sys.argv:                       # the beta channel (docs/beta): what it is, what it implies
        notes = HERE / "beta_banner.html"
        banner = notes.read_text(encoding="utf-8") if notes.exists() else "<p><b>BETA</b></p>"
    for old in list(fw.glob("felucca-*.fwsc")) + list(fw.glob("sloop-*.fwsc")) + list(fw.glob("tugboat-*.fwsc")):   # one package: the current one
        old.unlink()
    shutil.copy(pkg, fw / name)
    waves = (HERE.parent / "build" / "gen" / "wavetables.bin").read_bytes()   # the originals, for the editor's Restore
    if waves not in raw:
        raise SystemExit("build/gen/wavetables.bin is not what the package holds: build again")
    (ed / "wavetables.bin").write_bytes(waves)
    modules(ed / "modules")
    shutil.copy(HERE / "flasher.js", ed / "flasher.js")        # (the desktop app only: the page loads it there)
    ed_html = (HERE / "editor.html").read_text(encoding="utf-8")
    for mark in ("/*LIB*/", "/*META*/null", "<!--BANNER-->", "/*FM1-MODEL*/", "/*KBD-MODEL*/", "/*KBDS*/{}/*KBDS-END*/", "/*FM1-PLAY*/", 'download="tugboat-editor.html"'):
        if ed_html.count(mark) != 1:
            raise SystemExit(f"editor.html must contain {mark} once; update make_site.py")
    ed_html = ed_html.replace("/*KBD-MODEL*/", (HERE / "kbd_model.js").read_text(encoding="utf-8")).replace("/*KBDS*/{}/*KBDS-END*/", "/*KBDS*/" + pack() + "/*KBDS-END*/")   # its keyboards: assets/controllers
    dl = f'download="tugboat-editor-{re.sub(r"[^A-Za-z0-9.-]", "-", version)}.html"'
    online = ed_html.replace("/*LIB*/", lib).replace("/*META*/null", meta).replace("<!--BANNER-->", banner)
    model = (HERE / "fm1_model.js").read_text(encoding="utf-8")
    wasm = HERE.parent / "build" / "fm1.wasm"      # the demo's firmware (tools/gen_play.py); without it: the simulated FM-1
    if wasm.exists():
        shutil.copy(wasm, ed / "fm1.wasm")
        shutil.copy(HERE / "play" / "play_worker.js", ed / "play_worker.js")
        shutil.copy(HERE / "play" / "play_boot.js", ed / "play_boot.js")
        mboot = wasm.with_name("mboot.wasm")       # its bootloader (tools/get_bootloader.sh); without it: no bootloader buttons
        if mboot.exists():
            shutil.copy(mboot, ed / "mboot.wasm")
        else:
            online = online.replace("/*BOOT*/bootPanel();", "")
        online = online.replace("/*FM1-MODEL*/", model).replace("/*FM1-PLAY*/", (HERE / "play" / "play_page.js").read_text(encoding="utf-8"))
    (ed / "index.html").write_text(online.replace('download="tugboat-editor.html"', dl), encoding="utf-8")
    (ed / "tugboat-editor.html").write_text(offline_editor(ed_html.replace("<!--BANNER-->", "")), encoding="utf-8")
    (inst / "index.html").write_text(REDIRECT, encoding="utf-8")
    (ed / "songs").mkdir(exist_ok=True)
    shutil.copy(HERE / "songs" / "songs.json", ed / "songs")   # (tools/gen_songs.py)
    app_files(out, version, name)
    page = (HERE / "site" / "index.html").read_text(encoding="utf-8")
    for mark in ("/*FILM*/null/*FILM-END*/", "/*FM1-MODEL*/"):
        if page.count(mark) != 1:
            raise SystemExit(f"site/index.html must contain {mark} once; update make_site.py")
    page = page.replace("/*FM1-MODEL*/", model)
    if re.fullmatch(r"\d\d\.\d+(-beta\d+)?", version):  # the desktop app, in this version's release (.github/workflows/app.yml)
        page = page.replace("{APP}", f"https://github.com/tugboat-synth/tugboat-fm1/releases/download/v{version}/tugboat-editor-").replace("{VERSION}", version)
    else:
        page = re.sub(r"<!--APP-->.*?<!--APP-END-->", "", page, flags=re.S)
    film = HERE.parent / "build" / "film.json"     # what its 3D FM-1 shows (tools/gen_film.py); without it: the boot screen
    page = page.replace("/*FILM*/null/*FILM-END*/", film.read_text(encoding="utf-8") if film.exists() else "null")
    (out / "index.html").write_text(page, encoding="utf-8")
    html = online
    print(f"site: {out}: webapp/editor ({len(html)} B, with the installer), firmware/{name} ({len(raw)} B, {product})")


if __name__ == "__main__":
    args = [a for a in sys.argv[1:] if a != "--beta"]
    if len(args) != 3:
        sys.exit(__doc__)
    main(*args)
