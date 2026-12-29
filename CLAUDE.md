# Tugboat (FM-1 firmware)

Synthesizer firmware for the M-VAVE FM-1, a fork of Clipper / SLOOP, based on Felucca. Repo:
github.com/tugboat-synth/tugboat-fm1, site: https://tugboat-synth.github.io/tugboat-fm1/

- Skills: `/build` (firmware), `/test` (host tests), `/site` (website preview), `/release` (Pages + GitHub release),
  `/logo` (graphics). One-time setup: `tools/setup.sh`.
- Layout: `firmware/src` synth, `firmware/hal` hardware, `firmware/loader` update loader, `web/` editor and
  installer (`editor.html`), overview (`site/index.html`), `app/` the editor as a desktop app
  (`tools/app.sh --install`), `tools/` generators and scripts,
  `tests/`, `docs/`.
- English only, plain language, short. No other languages in docs, UI or pages.
- Graphics are SVG only (`assets/brand`, `assets/icons.svg`); rasterized at build time. Never commit PNGs.
- macOS / Linux only: shell and Python scripts, no .bat / .ps1. Python is build-time only, standard library only.
- Versions are YY.N (26.1 = the first release of 2026): `./build.sh --release 26.1`.
- The manual (`web/manual/`, Astro Starlight, on the website under `manual/`) is kept up to date in the same change: a changed or new
  page, knob, synth, effect or behaviour gets its words there (`words.json`, `src/content/docs/`). Plain, short, no jargon. Menu, synth,
  effect, sound, MIDI and keyboard pages are generated (`generate.mjs`), with the firmware's real screens; the tests fail when
  `words.json` lacks something. Node.js is used only for this.
- User-facing changes go at the top of `CHANGELOG.md`. The README stays short: no changelog in it.
- Internal names `FELUCCA_*`, `SLOOP_*`, `felucca.c` are the upstream code's: leave them.
- Sound changes show up as golden-hash changes (`tests/golden.txt`); only update them when the change is intended.
