<p align="center"><img src="assets/brand/family/tugboat-fm1-banner.svg" alt="Tugboat FM-1" width="640"></p>

<p align="center"><b>Free synthesizer firmware for the M-VAVE FM-1.</b><br>
31 synths, 258 sounds, a web editor. Install it from your browser, and go back any time.</p>

<p align="center">
<a href="https://tugboat-synth.github.io/tugboat-fm1/"><b>Website</b></a> ·
<a href="https://tugboat-synth.github.io/tugboat-fm1/webapp/editor/#install">Install</a> ·
<a href="https://tugboat-synth.github.io/tugboat-fm1/webapp/editor/">Editor</a> ·
<a href="https://tugboat-synth.github.io/tugboat-fm1/#app">Desktop app</a> ·
<a href="https://tugboat-synth.github.io/tugboat-fm1/manual/">Manual</a> ·
<a href="CHANGELOG.md">Changelog</a>
</p>

---

## Install

**This is a beta.** It has bugs and there is no warranty, so install it at your own risk.

1. Back up your sounds with the [editor](https://tugboat-synth.github.io/tugboat-fm1/webapp/editor/) (Settings, Backup), if
   the FM-1 already runs Tugboat, Clipper or SLOOP.
2. Plug the FM-1 into your computer with a USB data cable.
3. Open the [installer](https://tugboat-synth.github.io/tugboat-fm1/webapp/editor/#install) in Chrome or Edge and press
   **Install**.

To go back to the official firmware, use "Go back to the official firmware" on the same page.

## What you get

- **31 synths**, like grand piano, Rhodes, organs, Juno, supersaw, 303, FM (plays DX7 patches), wavetables, strings and drums.
- **58 effects**, up to four per sound: distortion, compressors, filters, modulation, pitch, delays and reverbs.
- **Modular**: the synths and effects don't all fit at once, so you choose which ones are on your FM-1. Fewer synths leave room for more
  effects, and the other way round. There are nine ready-made sets, like Live band, Church or Dubstep, and you can save your own.
- **Modulation**: a matrix, three LFOs, two envelopes and four macro knobs.
- **Playing**: 8 voices, mono, legato, unison, layer and split, an arpeggiator, a looper, scales, chords and tunings.
- **MIDI** over USB, TRS and Bluetooth, with MPE. The FM-1 also works as a USB audio interface.
- **Editor**: change sounds on your computer, load DX7 banks, add your own wavetables and make backups. It runs in your browser or as a
  [desktop app](https://tugboat-synth.github.io/tugboat-fm1/#app).

The [manual](https://tugboat-synth.github.io/tugboat-fm1/manual/) explains the buttons and menus. Found a bug? [Tell us](https://github.com/tugboat-synth/tugboat-fm1/issues).

## Build it yourself

macOS or Linux. You need Python 3, Docker (on macOS) and `rsvg-convert` (`brew install librsvg`).

```sh
tools/get_toolchain.sh                 # the JieLi compiler, once
./build.sh                             # build/tugboat.fwsc
tests/run_tests.sh                     # the tests
```

Details: [docs/building.md](docs/building.md). Working with Claude Code? The project skills in
[`.claude/skills`](.claude/skills) do all of this: `/build`, `/test`, `/site`, `/release`.

## Repository

| Folder | What's in it |
| --- | --- |
| `firmware/` | The firmware: `src/` the synth, `hal/` the hardware layer, `loader/` the update loader |
| `web/` | The installer, the editor and the website (`site/`) |
| `tools/` | Build scripts and generators (sounds, tables, fonts, logo) |
| `tests/` | Host tests: every engine, the UI, MIDI, storage, the web pages |
| `assets/` | Vector graphics (`brand/`, `icons.svg`), the font, sample sources |
| `docs/` | Guide, building, MIDI, the editor protocol |

## Credits

Tugboat is a fork of [Clipper](https://github.com/isod89/clipper-fm1) and [SLOOP](https://github.com/isod89/sloop-fm1)
by 3dSam, based on [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita / Hügelton Instruments. The second
core's HAL is Charles Vestal's ([X0X](https://github.com/charlesvestal/fm1-x0x)), after Kerem Kilic's
[Melodee](https://github.com/keremimo/melodee), brought over by Andre Rezemini. Bluetooth is
[Optimist](https://github.com/w0ts/optimist)'s, through Melodee and [ChoralRoot](https://github.com/Quixotic7/ChoralRootFM1). FM6 is msfa (Dexed); PHYS comes from
DaisySP and Mutable Instruments Rings. The pianos, clavinet, harpsichord and guitars were set by measuring free recordings. Full details: [LICENSING.md](LICENSING.md).

GPL-3.0. No warranty: installing custom firmware is at your own risk. M-VAVE and FM-1 are trademarks of M-VAVE;
Akai Professional, MPK and the AKAI logo are trademarks of inMusic Brands, Inc.; Arturia, KeyLab and the Arturia logo are trademarks of Arturia.
Tugboat is not affiliated with any of them.
