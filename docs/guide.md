# Tugboat guide

Tugboat turns the FM-1 into one deep synthesizer: one sound at a time (two with LAYER, SPLIT or MULTI), like the
original firmware. The [website](https://tugboat-synth.github.io/tugboat-fm1/#controls) has the same map, interactive.

## The basics

| To… | Do this |
| --- | --- |
| Pick a synth | Turn **ALGORITHM** |
| Pick one of its sounds | Turn **PRESETS** |
| Find a bass, a pad, a favourite | Turn **PRESETS** to open the list, then **SELECT** to choose how it is grouped: SYNTH, KIND or MINE. **ALGORITHM** goes to the next group, **PRESETS** to the next sound in it. The sound only changes when you turn **ALGORITHM** or **PRESETS** |
| Pick the effect in a slot | On **FX** 1 to 4, turn **ALGORITHM** |
| Change the sound quickly | On **HOME**, the four knobs change the most useful settings. Turn **SELECT** for the next four |
| Change the tempo | Hold any button (**GLO**, say) and turn **SELECT** |
| Put any value on a HOME knob | Turn the setting on its page, then hold **HOME** and turn the knob you want it on to the right. Turn it left to reset the knob |
| Open a menu | Tap its button (FX, EDIT, ENV, LFO, SEL, ARP, SEQ, GLO, SAVE) |
| Next page of a menu | Tap the same button again, or turn **SELECT** |
| Go straight to a page | Hold the button and press a white key. The screen shows which is which |
| Undo | Hold a button and press **OCT−**. Press **OCT+** to redo |
| Change a value | The four knobs change the four values on the screen |
| Keep a sound | **SAVE**, then USER. To make it a favourite, hold **SAVE** and press an empty white key |
| See the volume and the output | Look at the top right: output level left and right, volume, notes playing and processor load |
| Change octave | **OCT−** and **OCT+**. Press both to reset. With a tuning of 2 to 26 notes per period, they move by that many notes |
| See what every button does | Hold **HOME** for the map |
| System settings | Hold **GLO** and press white key 7 to 11. **KNOB 1-4** change the lines, **SELECT** goes to the next section |

What you play is saved automatically and comes back after a power cycle.

## Controls

| Control | Tap / turn | Hold |
| --- | --- | --- |
| **SELECT** | Next or previous page. On HOME, the next four settings. In the sound list, how sounds are grouped | With any button held, sets the tempo |
| **ALGORITHM** | Next synth or group of sounds. On FX, it chooses the effect, layout or filter |  |
| **PRESETS** | Next sound |  |
| **KNOB 1–4** | The four settings on the screen |  |
| **HOME** | Main screen | Shows what every button does |
| **FX** **EDIT** **ENV** **LFO** | Its pages | Its pages on the keys |
| **GLO** | Tempo, master, tuning, MIDI, system | Its pages, the settings, tap tempo (key 12) |
| **SEL** | Scale and chord pages | The root on the keys |
| **ARP** | Arpeggiator pages | The 16 modes on the keys |
| **SEQ** | The loop | With OCT− / OCT+: the last layer off / back on |
| **SAVE** | Presets, your presets, tools | 16 favourites on the keys |
| **PLAY** | Start / stop the loop | |
| **REC** | Record a loop, then layer on it | Clear the loop |

## Menus

Every button works the same way:

- **Tap** it for its first page. Tap again, or turn **SELECT**, for the next.
- **Hold** it and the white keys are its menu. The screen shows which key does what. Let go: a page you picked stays,
  else you are back where you were. Tap **HOME** too and the keys stay a menu until you press another button.
- With any of them held, **OCT−** is undo and **OCT+** redo.

Under the four values is one picture of all of them: the synth's own, or the effect as a machine and what it does to the sound. What you turn is white.

Hold **HOME** for the map: all of this on the FM-1's own screen. Press a button there to see what it does.

<!--MENU MAP-->
| Button | Tap: its pages, in order | Held + a white key |
| --- | --- | --- |
| **FX** | FX › FX 1 › FX 2 › FX 3 › FX 4 › FX MODE › FX MORE › FILTER | 1 FX, 2 FX 1, 3 FX 2, 4 FX 3, 5 FX 4, 6 FX MODE, 7 FX MORE, 8 FILTER |
| **SEL** | SCALE › CHORD | Press a key to choose the root note. |
| **ENV** | ENV › ENV DEST › ENV 2 | 1 ENV, 2 ENV DEST, 3 ENV 2 |
| **LFO** | LFO › LFO DEST › LFO 2 › LFO 3 › TOUCH › MATRIX › MOD SEQ › MOD SEQ 2 | 1 LFO, 2 LFO DEST, 3 LFO 2, 4 LFO 3, 5 TOUCH, 6 MATRIX, 7 MOD SEQ, 8 MOD SEQ 2 |
| **EDIT** | EDIT 1 › EDIT 2 › SYNTH › VOICE › VOICE 2 › MACROS › LAYER › LAYER 2 › PADS › MORPH › RANDOM › UNDO. FMX sounds: OP, OP 2, OP ENV, ROUTE, FMX, STORE | 1 EDIT 1, 2 EDIT 2, 3 SYNTH, 4 VOICE, 5 VOICE 2, 6 MACROS, 7 LAYER, 8 LAYER 2, 9 PADS, 10 MORPH, 11 RANDOM, 12 UNDO. The black keys are shortcuts for what is printed on them. OP1 to OP6 are the operators of FMX sounds, PIT is pitch, GLO is synth, level and pan, MONO and POLY are the voices. |
| **GLO** | TEMPO › EQ+COMP › MASTER › TUNING › MIDI › MIDI 2 | 1 TEMPO, 2 EQ+COMP, 3 MASTER, 4 TUNING, 5 MIDI, 6 MIDI 2, 7 SCREEN, 8 LIGHTS, 9 AUDIO, 10 BT+MPE, 11 SYSTEM, 12 TAP |
| **SAVE** | PRESETS › USER › CLEAR | The 16 white keys are your favourites. Press an empty one to save the current sound there. |
| **ARP** | ARP › ARP 2 › SPICE | 1 OFF, 2 UP, 3 DN, 4 UPDN, 5 RND, 6 ORD, 7 REPEAT, 8 DNUP, 9 UP+8, 10 CONV, 11 DIVG, 12 PINKY, 13 THUMB, 14 WALK, 15 CHORD, 16 TURNG |
| **SEQ** | LOOP | OCT− removes the last layer, OCT+ brings it back. |
<!--MENU MAP END-->

## The looper

It works like a loop pedal. It keeps the notes, not the sound: change the sound and the loop plays it.

1. **REC**. Nothing runs yet. Play when you like: the first note starts the loop.
2. **REC** again on the next "one". It loops, and the loop sets the tempo (1, 2, 4 or 8 bars).
3. **REC** to layer on top, **REC** when you have enough. Each time is a layer, up to 16.

- Wrong layer? Hold **SEQ** and press **OCT−**: the last one is off. **OCT+** brings it back.
- **PLAY** stops, and starts from the top. In the first take it drops the take.
- Hold **REC** to clear the loop. **SEQ** + **OCT+** brings a cleared loop back, until you record a new one.
- **PLAY** first, or a MIDI clock running: the take keeps that tempo and is cut to whole bars.
- **SEQ** shows the loop. KNOB 1 is its LEVEL. KNOB 2 is QUANT: OFF plays it as you did, the others move the notes to
  the grid as it plays. What you recorded does not change.
- Stop the loop and it is saved after a few quiet seconds. It is back at the next power-on, stopped: **PLAY** starts it.
  A layer you took off and a loop you cleared do not come back. The loop is not in the editor's backup.

## Chords

**SEL**, page **CHORD**, KNOB 1:

- **TRIAD** to **POWER**: the white keys play the chords of the key you chose. Black keys change them while held.
- **BUILD**: the seven lowest keys pick the kind, every other key is a root. White: MAJ, MIN, SUS, DIM. Black: 7, M7, 9 (7 and M7
  together: the 6th). With none held, a key plays its plain note. The roots can come from a MIDI keyboard too.
- **STRUM** and **VLEAD**: STRUM spreads the notes, VLEAD keeps each chord near the last one.

## HYBRID, the flagship engine

Three oscillators (saw, pulse, triangle, sine, morph, supersaw, FM, sync, fold, noise), two filters in series, parallel
or split, two extra envelopes and LFOs per voice, and a 16-slot matrix. On the FM-1, EDIT gives CUT, RES, FENV, the
patch, and four macros M1–M4. Everything else is in the editor's **Synth** page, live while you play.

## MIDI

Pitch bend, mod wheel (CC 1), expression (CC 11), sustain (CC 64), aftertouch and MPE work on every engine. CC 16–19
play the four macros; program changes pick sounds. GLO → MIDI sets the input channel (OMNI by default), output channel,
bend range and local control. The full list: [midi.md](midi.md).

**Bluetooth** (new, tried on one FM-1 with a Mac): hold GLO, press white key 10 (BT+MPE) → BLUETOOTH ON. The FM-1
restarts by itself once nothing plays (your sound and loop are kept) and comes back to this page with its name, TUGBOAT and four
digits, and **PAIR** open for one minute: connect to it now. For another new device later, turn KNOB 3 right to **PAIR** again, or press **Pair a new device** in the web editor's Settings. Say yes when the device asks to pair. After that it connects at any time, without PAIR:

- **Mac**: Audio MIDI Setup → Window → Show MIDI Studio → Bluetooth → Connect.
- **iPhone, iPad**: in the music app's own Bluetooth MIDI list, not in Settings.
- **Android, Windows**: in the music app, or with a Bluetooth MIDI helper app.

The web editor works over it too, slower than over the cable. Updates always need the cable. If the FM-1 does not start
well with Bluetooth on, it starts the next time without it. A computer that refuses to connect again: remove the FM-1
there, then use PAIR again. One device at a time. FACTORY RESET makes the FM-1 forget all of them.

## The editor

[Open it](https://tugboat-synth.github.io/tugboat-fm1/webapp/editor/) in Chrome or Edge, press **Connect**. Tabs:
Synth, Envelopes, Modulation, Scale and chords, Arpeggiator, Effects, Settings (also the screen's colours: the five themes, and CUSTOM,
your own, and the backup), Controllers, Install, Modules. The small label on a tab is the FM-1's button for the same thing.

**The sound** is in the title bar, on every page. A click on its name opens all sounds of all synths, yours too: by kind (keys, pads, bass...),
synth or name, or type to search. **Live set** is 16 classics to start from; they are also the FM-1's favourites (hold **SAVE**) until you put your own there. ‹ and › step through that list as you left it. Next to it: undo, redo, compare with the sound as it was loaded, and under
**…** randomize, two versions to morph between, and what changed. **My sounds** are
your own: kept on this computer, or in the FM-1's user slots.

**Synth**: pick one, then play its panel, made after the instrument it comes from (the Tonewheel organ with nine drawbars to drag, Vector with
its joystick, Juno with sliders). Hybrid analog, Free-routed FM and Six-operator FM have their whole patch below: every change plays at once.
Store it or export it to keep it. The Wavetable synth has your own wavetables at the bottom.

**Sets** (its own page in the editor) swap what is on the FM-1 for an occasion: Live band, Church, Synth live, House and techno, Dubstep,
Hip-hop and lo-fi, Ambient and film, Rock and funk, Acoustic. A set brings its synths, its effects and 16 sounds for SAVE + key. Live band is the
most versatile one: a new FM-1 comes with it, and it leaves room to add more. **Switch** first shows what comes and
goes, then saves a backup of your sounds and settings and changes the FM-1; it restarts by itself. Under **Backups**, **Go back** undoes a switch.
**Save what is on it now** makes a set of your own, with its sounds and settings inside; **File** saves it to the computer. Sets and backups are
kept in this browser or app only.

**Add or remove** (under the synths and the effects) chooses which synths and effects are on the FM-1. Nothing changes until **Apply**.
Eight synths and 21 effects are part of the firmware: they go and come back at once, but free no memory. The others are modules: they take
memory, and the FM-1 restarts. A new FM-1 comes with all of them. One synth always stays. After a firmware update the editor puts your modules back, made for the new version,
when you connect.

**Effects**: a sound has four effects. This page says what goes where:

- **The effects** are at the top. Drag one into a slot, or click it: it goes into the first free one. × takes it out, or drag it back up.
- **Layout** is how the four are wired: one after another, side by side, in pairs, or with a loop. The drawing shows it with your
  effects. Drag one onto another and the two change places.
- Each of the four has a list to pick the effect from, its knobs, its own MIX and its own mode. **Insert**: the sound goes through it.
  **Send**: the sound stays as it is and the effect is added. **Bypass**: off. There is one delay, one reverb, one chorus and one
  JUNO chorus; the list says where it is used already.
- The two loops send the sound round again: FDBK is how much. They can sing, but not run away.
- **Effect sets** are effects apart from a sound: a few to start from, and your own (**Save as**), kept in this browser.
- **Keep when the synth changes** leaves the effects as they are when you pick another sound or synth.

The effects are saved with the sound. The master, in Settings, is for all sounds. On the FM-1 the same is under **FX**: ALGORITHM
picks the layout on the first page, and the effect on FX 1 to FX 4. An empty slot comes on when you turn up its MIX.

Turn a knob by dragging it up or down, with Shift for small steps; a double click puts it back.

**HOME**: the bar at the top has the four knobs of the FM-1's main screen. Drag the name of any value onto one, or press
**Map** and click the value. Every engine has its own four; ↺ brings back the ones it came with. **+** puts more values
on the same knob: it moves them all, each as far as you say (the number beside Map opens the list). On the FM-1: turn a value, then hold HOME
and turn the knob, or move a controller's wheel, to put it there.

**Settings** has the master (equalizer, DJ filter, compressor, lo-fi: each drawn as it works), the tempo, MIDI, Bluetooth (**Pair a new device**, over the cable), the tuning and the colours of the screen.

**Modules** shows what is stored on the FM-1, and installs module files from other people. Those are programs: only from someone you trust.

**Simulator**: no FM-1 at hand? Press **Simulator** at the top, on any page
([or here](https://tugboat-synth.github.io/tugboat-fm1/webapp/editor/?mock=1#fm1)). The real firmware runs on a small FM-1 at the
foot of the sidebar, with sound, and the editor edits it. Double-click its case or screen to enlarge it. It works in Safari too, also on an iPhone; a real FM-1 needs Chrome or Edge. From the keyboard: A to ' and the row
above are the keys, 1 to 0 the buttons FX to SEQ (hold one, as on the FM-1), Z and X the octaves, Space plays, Enter records,
the arrows choose and turn a knob. **Keys** shows them on the FM-1. What you change on it is gone when you close the page: save sounds to My sounds.

## More voices

8 voices by default. A 12 or 16 voice build uses both processor cores: `NVOICE=12 ./build.sh`. GLO → MASTER shows the
CPU load (CPU, LATE, PEAK). If a unit misbehaves on two cores: hold GLO, press white key 11 (ABOUT) → 2ND CORE OFF.

## Troubleshooting

- **Install fails**: leave the FM-1 switched on, replug the cable, press Install again. If it was switched off in the
  middle, switch it on and try the same: the update loader should start again (tested in simulation only). Dark
  screen? See the next line.
- **The FM-1 won't start**: hold OCT− while switching on for USB rescue. If that fails too, recovery needs
  [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter).
- **No sound**: turn up the volume knob, then pick another sound: a sound load (and every power-on) undoes a level
  turned to 0 (EDIT → SYNTH → LEVEL, or CC 7 from a controller). GLO → MIDI → LOCAL must be ON. Still nothing: a factory
  reset.
- **Factory reset**: hold GLO, press white key 11 (ABOUT) → FACTORY RESET, OCT+, then OCT+ again to confirm (OCT− cancels). It erases your
  settings, loop, user presets and FM6 patch bank, then restarts. Your samples, wavetables and the hardware
  calibration stay. Back up first in the editor: Settings, Backup.
- **A crash screen (FELUCCA CRASH)**: it stays 10 seconds. Take a photo and
  [report it](https://github.com/tugboat-synth/tugboat-fm1/issues).
- **Crackle or noise**: tell us the sound, whether it stops with the effects off (FX → FX MODE: all four BYPASS), and what GLO → MASTER
  shows (LATE climbing means the CPU is overloaded).

## Going back

- **Official firmware**: on the [installer page](https://tugboat-synth.github.io/tugboat-fm1/webapp/editor/#install),
  "Go back to the official firmware", with M-VAVE's FM-1.fwsc (V16 only: V15 does not bring
  its factory sounds along). Back up first: the official firmware can't open Tugboat's sounds, and Tugboat erases its
  own data just before the official firmware goes in. M-VAVE's M-UPGRADE works too.
- **"FAILED -5" (M-UPGRADE: "error -5")**: the official package would replace the FM-1's boot area with a different
  one, which Tugboat allows only from V15's to V16's. Use the V16 file (or the official version the FM-1 had before
  Tugboat). If it still fails, the boot area is from another version: use the official web flasher at
  [The Firmware Hub](https://thefirmwarehub.com/) or [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter),
  and [report it](https://github.com/tugboat-synth/tugboat-fm1/issues) with the version the FM-1 shipped with.
- **SLOOP**: install it with its own installer. Your presets and settings stay; HYBRID sounds play another engine there.

## Checking a build on a real FM-1

See [hardware-tests.md](hardware-tests.md).
