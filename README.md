<p align="center"><img src="assets/brand/family/tugboat-fm1-banner.svg" alt="Tugboat FM-1" width="640"></p>

<p align="center"><b>Free synthesizer firmware for the M-VAVE FM-1.</b><br>
23 synths, 423 sounds, a web editor. Install it from your browser, and go back any time.</p>

<p align="center">
<a href="https://tugboat-synth.github.io/tugboat-fm1/"><b>Website</b></a> ·
<a href="https://tugboat-synth.github.io/tugboat-fm1/webapp/editor/#install">Install</a> ·
<a href="https://tugboat-synth.github.io/tugboat-fm1/webapp/editor/">Editor</a> ·
<a href="docs/guide.md">Guide</a> ·
<a href="CHANGELOG.md">Changelog</a>
</p>

---

## Install

**Alpha:** Tugboat is in heavy development and not fully tested. Install it at your own risk, with zero guarantees.

1. Back up your sounds with the [editor](https://tugboat-synth.github.io/tugboat-fm1/webapp/editor/) (Backup tab), if
   the FM-1 already runs Tugboat, Clipper or SLOOP.
2. Plug the FM-1 into your computer with a USB data cable.
3. Open the [installer](https://tugboat-synth.github.io/tugboat-fm1/webapp/editor/#install) in Chrome or Edge and press
   **Install**.

To go back to the official firmware, use "Go back to the official firmware" on the same page.

## What you get

- **23 synths**: analog (with a hybrid of 3 oscillators and 2 filters, a Juno, a 303), FM (DX7 patches, free routing), wavetables, wave
  sequencing, vector and phase synthesis, strings, a tonewheel organ, a singing voice, samples, grains. 15 of them are modules: choose which are on
  yours.
- **Shaping**: a modulation matrix, three LFOs, two envelopes, four macros, eight filter models.
- **Effects**: four slots per sound in ten layouts (in a row, side by side, loops): drives, filter, phaser, flanger, choruses,
  delays, reverbs. EQ, compressor and limiter at the end.
- **Playing**: 8 voices (12 or 16 as a build option), mono / legato / unison, layer and split, an arpeggiator, a
  looper with layers, scales and chords on the keys, many tunings.
- **MIDI** over USB and TRS, with MPE. The FM-1 also works as a USB audio interface.
- **Web editor**: every parameter live, full patch editing, DX7 banks, your own wavetables, backups.

The [guide](docs/guide.md) explains the buttons and menus.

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
DaisySP and Mutable Instruments Rings. Full details: [LICENSING.md](LICENSING.md).

GPL-3.0. No warranty: installing custom firmware is at your own risk. M-VAVE and FM-1 are trademarks of their owners;
Tugboat is not affiliated with them.
