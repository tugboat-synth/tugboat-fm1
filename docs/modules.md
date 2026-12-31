# Modules: engines and effects as plug-ins

**State: experimental, on by default since 26.1-beta8** (`FELUCCA_MODULES=0 ./build.sh`: without). Since
26.1-beta11 the 16 engines that exist as modules are left out of the program (`MOD_LEFT_RACK` in `core.h`); `MOD_LEFT=0 ./build.sh` keeps them in, another
number: a bit per engine. `./build.sh` builds the modules too, as they fit only the firmware they were built with. The editor puts them on
the FM-1 when it connects and finds none, or older ones (`modSync` in `web/editor.html`). Built: finding, checking and running modules, installing and removing them from the
editor's Modules tab, a restart from the editor, 10 of those engines, the 12 of the library (`eng_new.c`: only ever modules) and 37 effects (`fx_mods.h`). It runs on
an FM-1 (2026-12-26): WHEEL, VOICE and RING were added from the editor and, after a restart, both engines played from flash.
What is still open: [Not proven on hardware](#not-proven-on-hardware).

| | |
|---|---|
| `firmware/src/module.h` | the ABI: the head, what a module gets and gives |
| `firmware/src/module.c` | the base's side: scan, checks, registration |
| `firmware/src/editor_mod.c` | the SysEx commands: list, install, remove, read, wipe |
| `firmware/src/eng_common.c` | what several engines share; the base and the modules compile the same source |
| `firmware/modules/` | `module_sdk.h`, a file for each of the 28 engines (it includes `src/eng_*.c`) and for each of the 37 effects (`fx_*.c`; `src/fx_common.c` is what they share) |
| `tools/build_module.py` | builds `build/modules/NAME.tbm` and `catalog.json`, the editor's list; `place()` moves a module to another address |
| `web/editor.html` | the Modules tab; `MOD` is the protocol side with the relocation |
| `tests/module_*` | the tests; part of `tests/run_tests.sh` |

## The approach

A module is one position-dependent image with its relocations kept at its end. The installer moves it to a free place,
and from then on it runs in place, in flash, without a loading step and without RAM for its code.

If the CPU cannot run code from the plain flash, the same file is linked for a small RAM window (2.25 KB) instead and the base copies
it there at start-up (not built). Then only about 8 to 10 small engines fit at a time. The file format, checks and tests are the same.

## The file

64 bytes of head, little endian, then code and constants, then the relocations.

| at | field | |
|---|---|---|
| 0 | magic | `TMOD` |
| 4 | abi | u16, `MOD_ABI` |
| 6, 7 | kind, id | 1 engine, 2 insert, 3 send, 4 stereo; its number |
| 8 | layout | a hash of the shared structs' sizes and offsets |
| 12 | need | the size of the table it needs from the base |
| 16 | size | all of it |
| 20 | link | the CPU address it is linked at |
| 24 | desc | the address of its description |
| 28 | ram | bytes of state |
| 32, 36 | version, name | u32: the source's number in the upper half, a checksum of the contents in the lower; 11 characters and a 0 |
| 48 | nrel | relocations: the last `nrel` u16, each an offset / 2 of a 32-bit address |
| 52, 56 | crc, hcrc | CRC-32 of the body; of the head's first 56 bytes |
| 60 | state | `FFFFFFFF` being written, `FFFF0000` on, `0` removed |

The state only ever clears bits, so it changes without an erase. The build finds the relocations by linking twice at two
addresses and checks them against a third link. It refuses a module with writable static data.

## The ABI

**A module gets** `mod_host_t` at the fixed address 0x02000200: a version, a size, the shared tables (SINE, TANH, SVF_G,
PITCH_OCT, LEVEL, LFO, envelopes), `arena()` and `rng()`. Entries are only ever added at the end. The larger DSP routines the synths
share (the filters, the modal voice, the levels) live once in the base and are called through this table, a block at a time; only
small helpers are compiled into each module.

**An engine gives back** `mod_engine_t`: the `engine_t` every built-in engine has, plus what the base today knows about
engines by name: may it render on both cores, which state a retrigger keeps, UNISON's start phases, how many voices
(`eng_more_t`, the same entry a built-in engine has in `ENG_MORE[]`), and the preset levels.

**An effect gives back** `mod_fx_t`: a name, three parameters A B C, how long it rings on, and `run()`.

| kind | in | out | where |
|---|---|---|---|
| insert | the part, mono | in place | in any of the four effect slots |
| send | the send bus, mono | added to left and right | next to chorus, delay, reverb |
| stereo | left and right | in place | the master, after the sends |

All give the wet signal only; the base does MIX, the fades and the switching. The base takes inserts only so far.

A drive bends the sound at twice the sample rate: `fx_up2`, the bend, `fx_dn2` (`src/fx_common.c`, the base's own code, so a few bytes a module).
That comes 2 samples late: put 1 where the time it rings on stands (`mod_fx_t.tail`) and the base lets the dry sound wait as long.

ABI 0 is experimental: a module belongs to one firmware release, and the layout hash refuses all others. ABI 1 is to be
frozen later. Before that, `track_t` must leave the interface: the module should get its eight values, the pitch and the
modulation in a small block of its own, or every new common parameter would end all modules.

## The rack: what stays in the base

| stays | why |
|---|---|
| hardware, both cores, USB, MIDI, the update | without them a unit cannot be repaired |
| storage, the editor protocol, the module loader | they install the modules |
| voices, envelopes, LFOs, matrix, the filter, the mixer, the limiter | timing and loudness; every engine uses them |
| UI, sequencer and arp | one way to play every engine |
| one engine (ANALOG, 3.6 KB) and DIST | a unit without modules, or with modules off, still plays |

16 engines can leave, each with its bit in `MOD_LEFT`: DIGITAL, PHASE, LOFI, VOICE, TRIO, WHEEL, PHYS, NOISE, ACID, STRINGS,
MACRO, VPS, TERRAIN, JUNO, VECTOR, DRUMS. They keep their numbers. LOFI, NOISE, MACRO, VPS, TERRAIN and VECTOR are out for good
(26.1): few used them, and no module brings them back. The organ's picture and drawbar levels and the JUNO chorus stay in
the base. The other eight stay built in for now:

| engine | what holds it in the base |
|---|---|
| ANALOG | stays: a unit without modules still plays |
| FM6, FMX | the DX7 and FMX patch banks, their editor commands and pages, TYPE; WSEQ plays FMX's waves |
| HYBRID | its patches: storage, editor commands, the sequencer, the matrix in `voice.c`, TYPE |
| WAVE | the wavetables' storage and editor commands, 65 KB of RAM |
| WSEQ | needs FMX's waves (26 KB), or the base must keep them and hand them out |
| SAMPLE, GRAIN | the samples (25 KB) are the drums' too, user samples, editor commands |

The built-in INSERT types stay as well: as modules the eight would take about 5.9 KB of the area and save 2.1 KB in the base.

**Default rack.** A new FM-1 gets the most versatile set, not everything: `EXTRA` in `tools/build_module.py` names what it comes without.
The editor's other sets (`SETS` in `web/editor.html`) bring those, each with its own synths and effects. `tests/sets_test.py` checks that
every set fits, that its sounds have their effects, and that every module is in at least one set. An update never takes a module off.

## Sizes

Built-in, bytes of code and data, from the default build's ELF (JieLi). They are estimates: shared helpers are counted
where the compiler put them.

| engine | | engine | | engine | |
|---|---|---|---|---|---|
| FMX | 34506 | WAVE | 4332 | LOFI | 2454 |
| SAMPLE | 27058 | MACRO | 4034 | STRINGS | 2442 |
| VECTOR | 24182 | TRIO | 4024 | JUNO | 2316 |
| TERRAIN | 18024 | WSEQ | 3760 | PHASE | 1996 |
| HYBRID | 13992 | ANALOG | 3568 | VPS | 1860 |
| PHYS | 10631 | FORMANT | 3137 | ACID | 1816 |
| FM6 | 8373 | DIGITAL | 3098 | | |
| GRAIN | 4936 | NOISE | 3054 | **all 23** | **186309** |
| | | DRAWBAR | 2716 | | |

WSEQ uses FMX's wave tables and GRAIN uses SAMPLE's samples: as modules each needs its own copy, or the tables stay in
the base.

| effect (LLVM, `-Os`, one object) | flash | RAM |
|---|---|---|
| chorus, delay, hall reverb (`fx_buses`, taps) | 2.9 KB | 4 + 64 + 19 KB |
| plate | 2.0 KB | 37 KB |
| phaser, flanger and the other swept inserts | 0.9 KB | 512 B a part |
| drive inserts | 0.9 KB | (shared) |
| JUNO chorus | 0.9 KB | 1.6 KB |
| master EQ and compressor | 1.5 KB | small |

| as a module, bytes | LLVM | JieLi |
|---|---|---|
| VECTOR | 27052 | 27464 |
| TERRAIN | 18400 | 18396 |
| PHYS | 14792 | 11636 |
| MACRO | 9040 | 8664 |
| TRIO | 5004 | 4816 |
| DIGITAL | 3804 | 3800 |
| VOICE | 4104 | 3708 |
| JUNO | 3324 | 3648 |
| NOISE | 3624 | 3592 |
| WHEEL | 3344 | 3368 |
| LOFI | 3216 | 3216 |
| STRINGS | 2760 | 2896 |
| ACID | 2668 | 2748 |
| PHASE | 2864 | 2612 |
| VPS | 2128 | 2224 |
| DRUMS | 9600 | |
| the 12 synths of the library | | 2908 (OBIE) to 5404 (PHAT) |
| the 37 effects | | 440 (RING) to 1568 (AMP) |
| **all 17, in whole pages** | **109312** | **106240** |

| the program, bytes | LLVM | JieLi |
|---|---|---|
| every engine built in | 505400 | 513576 |
| `MOD_LEFT=rack` | 412880 | 425560 |

The window for modules in RAM is 2.25 KB (26.1: it was 20 KB; no module has needed it, and the sound's own code runs there now).

**How many fit:** 126976 bytes are usable (the first sector holds the package's mark), so all 17 fit with 17 KB to spare.

**Growing:** when engines leave the program (434 KB now, about 250 KB without any), MODULES can start lower. Its upper end
stays, so installed modules stay where they are. The border is also the one between encrypted and plain flash. It is
`FM_MODULES`, one constant which the base sets at every start, and the loader that writes a package comes with that package.
So a new layout number is enough. Two rules: move the border only in a release whose program already ends below it, and
let the loader blank the freed sectors. After going back to an old, larger program its CRC checks find the overwritten modules.

## Places, installing, removing

A module starts at any 256-byte flash page, so on average 128 bytes are lost. At start-up the base scans the area.

The commands (`firmware/src/editor_mod.c`; bytes and result codes in [editor-protocol.md](editor-protocol.md)):

| | | |
|---|---|---|
| 110 | `MOD_LIST` | ABI, layout, free pages, limits, then each module: place, size, kind, id, name, version, state, why it does not run |
| 111 | `MOD_BEGIN` | the base picks blank pages and answers the address to link for, or why not |
| 112 | `MOD_DATA` | programs the next blank page and reads it back |
| 113 | `MOD_END` | runs all the checks of the start-up; only then sets the state to on; then removes the one it replaces |
| 114 | `MOD_DEL` | sets the state to 0 |
| 115 | `MOD_GET` | reads a module back |
| 116 | `MOD_WIPE` | erases one sector, for TIDY |
| 98 | `RESTART` | saves the sound and restarts the FM-1 once nothing sounds, so that changes take effect |

**Limits of a write.** Only 0x94000 to 0xB3000: never the area's first sector, which holds the package's mark. `MOD_DATA`
takes only the pages `MOD_BEGIN` chose, in order, and only blank ones. The power may go at any write: what is unfinished never
starts, and nothing else changes. When it goes between turning on a new version and removing the old one, both are on and the
first in the flash counts, until one is removed or the replacement is repeated.

The song must be stopped, as for storing samples. A change takes effect at the next start: nothing is swapped under a
sounding voice.

**Gaps.** Removing never erases, so it cannot hurt a neighbour. The space comes back with TIDY in the editor: it reads the
modules behind the first gap, keeps them in the browser's storage, erases from there on, and writes them back without gaps,
relocated. Module engines are silent from the first erase to the next start. If it is cut off, modules are missing until the
same browser puts them back: the tab offers it. **They are only in that browser meanwhile.** The base and all sounds are
untouched. Modules that are damaged or made for another firmware are dropped, and the question before names them.

## What can go wrong

| case | what happens |
|---|---|
| damaged, or the write was cut off | a CRC or the state is wrong: not started, shown with its reason |
| another ABI or other structs | refused; the editor offers the module for this firmware |
| a wrong description (a pointer outside the module, a value out of range) | refused at start-up |
| two with one number | the first one counts; installing a second is refused, or replaces it when asked to |
| a crash in a module, or in what it called | the crash record names its address: that module stays out until power-off |
| the last start did not stay up for 30 s | no module runs this time; after two, the USB recovery as today |
| a module that writes over memory | **not contained**: there is no memory protection between it and the base |

The checks find accidents, not attacks: a module is code with full access. The editor should offer only modules from this
project, and say so for any other file. It does: its list comes with the website, and a file asks first.

## Identity

A module's number is what sounds store: the engine byte, or the effect's number (a slot's TYPE is 10 more). A number belongs to one engine for good.
Today's engines keep 0 to 22 when they become modules, and the inserts 0 to 11. New ones get the next free number, listed
here; a number is never used again. Order, place and time of installing do not matter. A base that has a number built
in refuses a module with it.

Taken: insert 12 RING, 13 VOWEL. Engine 24 to 27 are free.

A sound whose module is missing is silent and shows **NO MODULE**. It keeps all its values, so it is back when the module
is. The Modules tab names the missing module of the current sound. The FM-1's browser and the editor's engine list leave out
engines that are not installed.

## RAM

| who | may use | checked |
|---|---|---|
| engine, each voice | `voice_t.ph[]` and `.s[]` | by the layout hash |
| engine, each part | the arena, 8600 B, shared by all engines | `ram` in the head, at install and at start |
| insert | 512 B a part | the same |
| send, stereo (design) | a buffer the base owns, chosen by size; one large effect at a time in each place | the same |

No static data, no heap. `arena()` returns the part's memory, cleared when the engine changes. That a module stays within
what it declares is not checked when it runs.

## A module's own pages

**Declared, not drawn by the module.** A module can bring a list of pages: a title, a widget, which of its values the
widget shows, and what the white keys do. The base draws them and handles knobs and keys.

- Widgets: knobs, bars (drawbars), ADSR, filter curve, waveform, matrix (FM operators), meter.
- Keys while the page is open: PLAY (notes, as always), PICK (a key selects a control), SET (a key sets the picked one).
- No list: the standard two pages, as today.

So no module code runs for the screen: nothing to crash, one look for all, and a new design of the base reaches every
module. The cost: a new kind of picture needs a new base. A widget the base does not know makes it refuse the module today;
ABI 1 should show the standard page instead. The prototype checks the list and does not draw it.

A drawing callback can be added later as a new entry of the table. It would run in the main loop only, never in the audio
interrupt, and a crash in it is found by the same crash record.

## Tests

```sh
./build.sh && tests/module_test.py            # needs the pi32v2 LLVM and ~/.pi32v2-isa; some minutes
tests/module_test.py --host                   # without the simulator: seconds
tests/module_web_test.py                      # the editor's code against the firmware; needs node and wasm-ld
```

- `module_test.py`: damaged files (every single bit flipped, every cut-off length, wrong fields with right CRCs, random
  flash). Every engine module against the built-in engine, all presets, POLY, UNISON and SPREAD: the same samples, on the host.
  Seven of the pi32v2 modules, of both compilers, in the simulator, run in place, at another page and from RAM: the host's samples.
- `module_editor_test.c`: every command. The power cut at every write, wrong sizes, order and offsets, a full area, two of a
  number, and that no byte outside the area changes. Also under ASan and UBSan; the protocol's fuzzer runs with modules on too.
- `module_web_test.py`: the editor's own code installs, replaces, removes and tidies the FM-1's own module files in the
  firmware's code, compiled to WebAssembly with the flash at the FM-1's address. A TIDY is cut at each of its writes.
- `web/test_web.mjs`: the tab's code against the simulated FM-1.

**Not the same as built in**, by design: the base clears the arena when the engine changes, so WHEEL's rotor and tone
wheels, STRINGS' ensemble and MACRO's swarm start again there. With VOICE on both parts, each part has its own noise.

## Not proven on hardware

- Running a module on the second core.
- The time of a wipe and of a long install with the audio running, and the CPU cost of engines that run from plain flash.

## The hardware experiment

**Run on one FM-1 (2026-12-26): it does.** `plainexec 100` found 34 places and called 34, `wrong 0`, 1000 cached calls in about 3,200 ticks,
no crash. The question was: does the CPU run code from the plain window? A data read there gives the plain bytes; an
instruction fetch might not have.

The test writes **no flash of its own**. `rts` is the halfword `0x0080`, and the 16 shipped wavetables hold it 34 times
by chance. The console command `plainexec` (`firmware/hal/fm1_plainexec.h`) finds these places and calls them, with
interrupts off and the PC limit just behind each one. If the CPU fetches what a data read shows, the call returns its
argument. In the simulator all 34 do.

1. Save a backup in the editor. Build `FELUCCA_PLAINEXEC=1 ./build.sh` and install it as a normal update. That writes the
   program, as every update does.
2. Let it run for a minute, then open the serial console. `crash` should say there is no record.
3. `plainexec 1`, then `plainexec 5`, then `plainexec 100`. Note all numbers.
4. Install the normal build again.

| result | meaning |
|---|---|
| `called` as asked, `wrong 0` | code runs from the plain window. `warm_1000_ticks` is the time of 1000 cached calls (24 MHz) |
| `wrong` above 0, or a restart; `crash` shows a pc near 0x020AF000 to 0x020D7000 | it does not: use the RAM window |
| `found 0` | the tables were replaced: restore table 0 to 15 in the editor |

Risk: if the fetch is decrypted, up to about nine wrong instructions run before the limit stops them. They will most likely
end in a restart, which leaves the flash as it was. That one of them would hit a flash register is very unlikely but cannot
be excluded, so do it with the backup and the REC rescue at hand.

A freshly written module runs too, after the restart. The second core is the next test: add RING in the editor. It
writes sector 0x94000 only: read it first with `flr`. A leftover of older firmware there is not needed by anything.
