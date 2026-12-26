# Building Tugboat

macOS or Linux. Two compilers build it: JieLi's (the default; on macOS and any non x86-64 Linux it runs in Docker)
and the [pi32v2 LLVM](https://github.com/jvitkauskas/pi32v2-llvm) (`TOOLCHAIN=llvm`, native, no Docker).

## Set up once

Install Python 3 (no packages needed), Docker Desktop (macOS) and, for the website's icons, librsvg
(`brew install librsvg`, or `apt install librsvg2-bin`). Then:

```sh
tools/setup.sh
```

It adds only what is missing: the JieLi toolchain in `~/.jieli/toolchain`, the pi32v2 LLVM in `~/.pi32v2-llvm`
(`tools/get_llvm.sh`, checked against a pinned SHA-256), and JieLi's AC79 SDK
(Apache-2.0, three of its files go into the package) in `~/fw-AC79_AIoT_SDK`. `JIELI_TOOLCHAIN`, `PI32V2_LLVM` and
`AC79_SDK` override these paths.

## Build

```sh
./build.sh                    # build/tugboat.fwsc  (+ build/felucca.bin, the app; build/loader/ota.bin, the loader)
NVOICE=12 ./build.sh          # 12 voices (or 16), on both cores
./build.sh --release 26.1     # release build: version YY.N (year, release that year), identity FM-1_961, build/tugboat-26.1.fwsc
```

The version shown on the FM-1 is `FELUCCA_VERSION` in `firmware/src/ui.c`. Build switches (environment, `0` or `1`,
defaults in `firmware/src/felucca.c`): `FELUCCA_FLASH` (storage), `FELUCCA_OTA` (update entry), `FELUCCA_CDC` (USB serial
console), `FELUCCA_UAC` (USB audio), `FELUCCA_UART` (TRS MIDI in), `FELUCCA_MODULES` (engine and effect
modules: [modules.md](modules.md)). Off by default: `FELUCCA_PLAINEXEC` (their hardware experiment). `MOD_LEFT=0` keeps the 15 engines that
exist as modules in the program.

### The LLVM build

```sh
TOOLCHAIN=llvm ./build.sh     # clang and ld.lld, about 5 s, no Docker
```

It builds the sound code (engines, voices, FX, the mix) for speed (`-O2 -fno-unroll-loops`) and the rest (screen, UI,
USB, storage, the sequencer: `COLD_BEGIN` in `firmware/src/felucca.c`) for size. In the simulator test below its sound
is the same sample for sample, in about 13 % fewer cycles than JieLi's build; the app is 565 KB of its 582 KB slot.
`OPT` sets other flags (`OPT=-Oz`: 528 KB; `OPT=-O2`: 20 % fewer cycles, 5 KB free). It has not yet been run on an
FM-1: JieLi's compiler stays the default until it has.

## Graphics

Every graphic is SVG. The FM-1 draws the logo as vectors (`firmware/src/vg.c`, from data that `tools/gen_logo.py`
makes: about 1.2 KB for the mark and the wordmark). The mark and wordmark use filled shapes only: `<path>` with
absolute `M L H V Q A Z`, `<rect>` and `<circle>`, each with a fill colour, drawn in order with the nonzero rule.

| Source | Becomes |
| --- | --- |
| `assets/brand/mark.svg`, `wordmark.svg` | the boot splash and the TUGBOAT visualiser (vectors), the web icons and logo |
| `assets/brand/logo.svg`, `splash.svg`, `icon*.svg` | generated from the two above: `tools/gen_logo.py --svg assets/brand` |
| `assets/icons.svg` | the 12 x 12 UI icons, pixel rectangles read as they are (`tools/gen_icons.py`) |

Edit `mark.svg` or `wordmark.svg`, run `python3 tools/gen_logo.py --svg assets/brand`, rebuild. Only the web's PNG
icons need `rsvg-convert`.

## What the Python is for

Build time only, standard library only: `tools/build.py` runs the compiler and checks the image; `tools/gen_*.py`
make the tables, samples, font, icons and logo data the firmware compiles in; `tools/fm1pkg_make.py` and `lz4blk.py`
make the installable package; `web/make_site.py` makes the website. Nothing in Python runs on the FM-1 or in the
browser. The installer and the editor (web pages) are the way to talk to a FM-1.

## Test

```sh
tests/run_tests.sh            # everything, after ./build.sh
HOST_ONLY=1 tests/run_tests.sh   # without the JieLi toolchain
tests/simrender.py            # the sound built by each pi32v2 compiler, in a simulator, against the host's
tests/rust_abi.py             # Rust and C (both compilers) calling each other on pi32v2
SOAK_MIN=1 tests/run_tests.sh    # shorter soak runs (default 10 minutes each)
```

Host tests cover storage, MIDI, the update entry and loader, every engine and page, the modulation, both cores, a
click test of the mix, project formats, golden renders of every sound (`tests/golden.txt`), CPU cost budgets, and, with Node.js, the web pages. After an intended change of the sound,
`GOLDEN_UPDATE=1 tests/run_tests.sh` rewrites the hashes; `BUDGET_UPDATE=1` the cost files.

`simrender.py` and `rust_abi.py` need the pi32v2 LLVM, a checkout of
[pi32v2-isa](https://github.com/jvitkauskas/pi32v2-isa) (its simulator, built from the FM-1's measured behaviour) in
`~/.pi32v2-isa`, and for the Rust test the [pi32v2 Rust](https://github.com/jvitkauskas/pi32v2-rust) toolchain in
`~/.pi32v2-rust/toolchain`. The target cost budget is `tests/target_budget.txt` for JieLi's build and
`tests/target_budget_llvm.txt` for the LLVM one.

The groovebox Tugboat grew from (`TUGBOAT_SYNTH=0`: four tracks, drums, the CC0 samples in `assets/samples-cc0/`) is
still in the code: the regression tests build it.

## Install your build

```sh
tools/site.sh --serve         # the website with your build: http://localhost:8767/webapp/editor/#install
```

Web MIDI needs `localhost` or `https`. If an install fails and the FM-1 no longer starts, hold OCT− while switching on
(USB rescue); failing that, recovery needs [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter).

## Publish

```sh
tools/site.sh && tools/publish_pages.sh   # the website, to the gh-pages branch (GitHub Pages)
```

A release: tag `vYY.N`, `gh release create vYY.N build/tugboat-YY.N.fwsc` with the version's section of
[CHANGELOG.md](../CHANGELOG.md) as notes, then publish the site. The `/release` skill does all of it.
