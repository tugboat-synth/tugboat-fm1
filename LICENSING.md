# Felucca licensing

Felucca is free software. Its **code** is licensed under the GNU General Public License,
version 3 only (`GPL-3.0-only`, full text in `LICENSE`). Its **assets** are not part of
that licence: the icon atlas `assets/icons.svg` (the same pixels as Felucca's `icons.png`, stored as SVG) and the drum sounds made by
`tools/gen_waves.py` (the Hügelton Sample Pack) are Copyright (C) 2026 Hügelton Instruments,
all rights reserved. Their licence terms will be published later. SLOOP's firmware does not contain the
Hügelton Sample Pack: its sampled drum kit is made of CC0 recordings (`assets/samples-cc0/KIT`), and
`gen_waves.py` only feeds the SLICE engine's demo loop, which SLOOP does not build.

Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments

## What is code (GPL-3.0-only)

Every file in this tree that carries an `SPDX-License-Identifier: GPL-3.0-only` header (two source
files carry another, Apache-2.0: `firmware/src/fm6_core.c`, msfa, and `firmware/hal/fm1_rf_cal.h`, below; the firmware built with it is
GPL-3.0-only as a whole):

- the firmware: `firmware/` (app, HAL, update loader)
- the build script and tools: `build.sh`, `tools/`
- the web pages (installer, editor) and their tests: `web/`
- the host tests: `tests/`

You may use, study, change and share it under the GPL. If you distribute Felucca, or
firmware derived from it, you must also give your recipients its complete corresponding
source under the same licence. That includes devices that ship with modified Felucca
inside.

## Additional permission (GPL-3.0 section 7)

As an additional permission under GPL-3.0 section 7, you may combine Felucca, or a work
based on it, with the Felucca Assets (above), and convey the combination.
This is allowed even though the Felucca Assets are not licensed under the GPL, provided
that:

- you follow the GPL for every part that is not a Felucca Asset; and
- you follow the terms published for the assets.

The Felucca Assets are data (wavetables, icons, sample data). They are not program
code. A firmware image built from the GPL sources with replacement assets, or with no
assets, is entirely governed by the GPL.

## Third-party material

| What | Licence | Where |
| --- | --- | --- |
| Instrument and drum samples (Versilian Studios VSCO-2 CE, VCSL; Sonic Pi: SCRCH) | CC0 1.0 | `assets/samples-cc0/`, provenance in `ATTRIBUTION.txt` there |
| Terminus font 8x16 (ter-u16n): the FM-1's screen | SIL OFL 1.1 | `assets/fonts/ter-u16n.bdf`, `assets/fonts/Terminus-LICENSE.txt` |
| CrispyZebra by Leo Kuroshita (<https://github.com/hugelton/CrispyZebra>): the PHASE engine's waveforms are a C port of its oscillator | GPL-3.0 | `firmware/src/eng_phase.c` |
| keylab-mk3-sysex by saxofonbrian (<https://github.com/saxofonbrian/keylab-mk3-sysex>): how the KeyLab mk3's screen, lights and controls are addressed; written anew from its notes, no code copied | MIT | credit only |
| klattsch by Tony Gies (<https://github.com/tgies/klattsch>): design reference for the VOICE (formant) engine; no code copied. Formant data from Klatt (1980) / Hillenbrand et al. (1995) | MIT (klattsch) | credit only |
| msfa by Google Inc. and Pascal Gauthier, from Dexed (<https://github.com/asb2m10/dexed>): the FM6 engine's synthesis (SLOOP 2.4), ported to integer C for Felucca 1.0 by Leo Kuroshita (Dexed itself is GPL-3.0; only msfa is used; the FM6 factory patches are Felucca's own) | Apache-2.0 | `firmware/src/fm6_core.c`, `LICENSES/Apache-2.0-msfa.txt` |
| DaisySP (Electrosmith, Emilie Gillet) and Rings' sympathetic strings (Emilie Gillet): the PHYS engine's models (SLOOP 2.5, from Felucca 1.0, ported to fixed point by Leo Kuroshita) | MIT | `firmware/src/phys_dsp.c`, `firmware/src/phys_symp.c` (the notice is in each file) |
| Recordings measured to set the simulated pianos, harpsichord, guitars, mallets and bells (numbers only, no audio in this tree): Salamander Grand Piano by Alexander Holm (CC BY 3.0), jRhodes3d by Jeff Learman (CC BY 4.0), E-Pianos by Greg Sullivan (CC BY 3.0), Clavecin by S. Christian Collins, Emilyguitar, Shinyguitar and Growlybass by Karoryfer (CC0), VSCO 2 Community Edition and VCSL by Versilian Studios (CC0; mallets and bells), the Musical Instrument Samples of the University of Iowa (free to use; mallets), Spanish Classical Guitar by FreePats (CC0) | as named | credit only: `eng_grand.c`, `eng_tines.c`, `eng_clavi.c`, `eng_mallet.c` |
| The second core's HAL (Tugboat 0.7): Charles Vestal's X0X (<https://github.com/charlesvestal/fm1-x0x>), after Kerem Kilic's Melodee; `cpu1.c`, `cpu1.h` and the host double by Andre Rezemini (<https://github.com/andrerezemini/sloop-lab>), through SLOOP 2.7 | GPL-3.0 | `firmware/hal/fm1_cpu1.h`, `firmware/hal/fm1_cpu1.S`, `firmware/src/cpu1.c`, `firmware/src/cpu1.h`, `tests/cpu1_host.c` (the notice is in each file) |
| Bluetooth LE MIDI: the stack and the radio driver by Optimist (<https://github.com/w0ts/optimist>, 498a3ae), through Kerem Kilic's Melodee (Ellic Studio, <https://github.com/keremimo/melodee>) and ChoralRoot (<https://github.com/Quixotic7/ChoralRootFM1>, 173ae22), the peripheral part; the glue and the supplies after both. The radio's start-up values were captured from M-VAVE's V15 by Optimist | GPL-3.0; `fm1_rf_cal.h` follows JieLi's AC79 SDK and is Apache-2.0 (the notice is in the file, the licence in `LICENSES/Apache-2.0-msfa.txt`) | `firmware/src/ble/`, `firmware/src/bt.c`, `firmware/hal/fm1_ble.h`, `fm1_ble_rf.h`, `fm1_rf_cal.h`, `fm1_vco_pick.h`, `ble_rf_tables.h`, `fm1_power.h`, `tests/ble_*` |
| Songs in the editor (`web/songs/`, made into loops by `tools/gen_songs.py`, some notes left out): "Krem Kaakkuja (Second Flight Remix)" by Greippi | CC BY | <https://lmms.io/lsp/>, `web/songs/src/krem.mmpz` |
| .. "Buzzer Beater" by Jousboxx; the loop made from it is under the same licence | CC BY-SA 4.0 | <https://lmms.io/lsp/>, `web/songs/src/buzzer.mmpz` |
| .. "Syntheticity" by Tanner Helland | CC BY 4.0 | <https://github.com/tannerhelland/free-music>, `web/songs/src/synthet.mid` |
| .. Bach, Beethoven, Satie, Grieg, Joplin: typeset by the Mutopia Project (Tobias Erbsland, Stelios Samelis, Evin Robertson, Coyau, Chris Sawer) | Public domain | <https://www.mutopiaproject.org> |
| JieLi AC79 SDK: `uboot.boot`, `cfg_tool.bin`, `eq_cfg_hw.bin` are read from your SDK checkout at build time and placed in the package; no SDK files are in this tree | Apache-2.0 | <https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK> |

## Contributions

Contributions are welcome under GPL-3.0-only. By submitting one, you agree that it may be
combined with the Felucca Assets under the section 7 permission above.

## Trademarks

"Felucca" and "Hügelton Instruments" are names of Hügelton Instruments.

"M-VAVE" and "FM-1" are trademarks of their respective owners. Felucca is independent
firmware that runs on FM-1 hardware. It is not affiliated with, endorsed by or supported
by those owners.

## Radio

Tugboat uses the Bluetooth radio for MIDI only, and it is off until you turn it on (GLO + white key 10). It never uses
Wi-Fi.
