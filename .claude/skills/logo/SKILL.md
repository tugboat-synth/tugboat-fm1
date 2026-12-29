---
name: logo
description: Change Tugboat's logo, icons or other graphics. Use when asked to edit the logo, mark, wordmark, app icon, boot splash, or the UI icon atlas.
---

# Graphics

All graphics are SVG in the repo. The FM-1 draws the logo as vectors (`firmware/src/vg.c`; `tools/gen_logo.py`
turns the SVG into ~1.2 KB of shapes); the web's PNG icons are made by `rsvg-convert`. Never commit a PNG.

| Edit this | To change |
| --- | --- |
| `assets/brand/mark.svg` (240 x 240) | the tugboat: every logo, the app icons, the boot splash |
| `assets/brand/wordmark.svg` | "tugboat" in filled shapes (x-height 74, stroke 17, baseline y = 0) |
| `assets/brand/pages.svg` | the small pictures at the top left of the FM-1's pages (48 x 30 each, drawn at half) |
| `tools/gen_logo.py` | how they are combined: `logo()`, `SPLASH` / `splash()` (240 x 188 on the device), `icon()` |
| `assets/brand/sea.js` | the moving sea on the web pages (the device: `firmware/src/splash.c`) |
| `tools/gen_family.py` | icons, README banners and link previews of the organization's repositories (`assets/brand/family`); copy them to the other repositories, upload the previews as PNG |
| `assets/icons.svg` + `icons.json` | the 12 x 12 UI icons (one rect a pixel run; 3 ink levels: #555, #AAA, #FFF) |

After editing:

```sh
python3 tools/gen_logo.py --svg assets/brand     # regenerate logo.svg, splash.svg, icon*.svg
python3 tools/gen_logo.py build/gen/vg_logo.h    # the firmware's vectors (the build does this too)
cc -Ibuild/gen -o build/host/vg_test tests/vg_test.c && build/host/vg_test /tmp/vg   # the device's rendering, .ppm
```

- mark.svg and wordmark.svg: filled shapes only (`<path>` with absolute M L H V Q A Z, `<rect>` with rx,
  `<circle>`), each with its own `fill`, drawn in order, nonzero rule (a hole: its contour the other way round).
  Any colour works. tests/vg_test.c checks colours at points of the mark: update them when the drawing moves.
- Show the result (montage of the icon, logo and splash) before committing.
- The firmware's ABOUT page and the TUGBOAT visualiser draw the same mark with `vg_place` / `vg_draw`.
