# Checking a build on a real FM-1

The host tests cover the code; these checks need the hardware. Note the step number and what the screen shows (a
photo helps), and [report it](https://github.com/tugboat-synth/tugboat-fm1/issues).

## 26.1: sound, USB and MIDI

1. Power on with the volume knob low, then half up, on the speaker and on headphones: no loud start, no pop; the sound rises over a third of a
   second. The same after a restart from the editor.
2. Pick 808 BOOM and RHODES, turn FILTER (EDIT, the track filter) to a high-pass, play short notes: no click at the
   end of each note. Same with the filter off.
3. FMX EP and a WSEQ sound with SAW: play from A3 up to C7: no sudden dull step above A4. Note the CPU on a 6-note
   chord high up (the new tables cost up to 20 % more there).
4. Reverb ROOM, SIZE 127: play, stop, wait 10 s: the scope settles on the centre line.
5. macOS 15: the FM-1 is an audio input in Audio MIDI Setup and records. The MIDI port reads Tugboat. Windows,
   iPad and the installer / editor pages still connect.
6. Turn LEVEL to 0 (EDIT → SYNTH), power-cycle: the sound is back.
7. GLO + white key 10 > FACTORY RESET: KNOB 4 right, then KNOB 1 right: it restarts as new; samples stay.
8. MIDI into the TRS jack from a keyboard (an Akai MPK mini): notes, pedal, bend; with SYNC on TRS, the clock sets
   the tempo and the transport buttons start and stop the arp / loop (MMC too). Hold a chord through a burst
   of CCs: no stuck notes.
9. A unit last on stock V15: the installer's "Return to the official firmware" with V16 succeeds.
10. Updating from 26.1-beta3 or older (save a backup first): settings, the current sound, user presets, the FM6 bank and
    USR1 to USR4 are all there after it.
11. Editor, Wavetables: replace table 3, play it, power-cycle (still yours), Restore. Install the same package again:
    a replaced table stays.
12. After "Return to the official firmware": V16 starts with its own sounds, no strange presets or sequences.

## 26.1: Bluetooth

Steps 2 and 3 and notes from a Mac: done on one FM-1 (2026-12-22). Do these last, with a backup saved. If the FM-1 freezes at power-on it restarts by itself, without Bluetooth.

1. BLUETOOTH OFF: power on and off three times: all as before.
2. GLO + white key 7 → BLUETOOTH ON with a loop recorded and playing: STARTS WHEN YOU STOP. Stop: the FM-1 restarts by itself, with no
   pop, and shows this page with TUGBOAT, four digits and PAIR counting down. The sound and the loop are still there. Do it five times
   (OFF, power off and on, ON), then check it also starts with a normal power-on. Let the minute run out.
3. Without PAIR, connect from a phone or Mac: no CONNECTED in the menu, no notes, and it is put out after about 10 s.
   KNOB 3 right to **PAIR**, connect again within the minute (say yes to pairing): CONNECTED. Do it with a Mac, an iPhone and an Android phone.
   Then switch the FM-1 off and on and connect without PAIR: it works. Let the minute run out with a second, new device: it cannot connect.
4. Play the FM-1 from it, and it from the FM-1, for five minutes. Listen for crackle; note LATE in GLO → MASTER.
5. Hold a chord from the computer and switch its Bluetooth off: the notes end.
6. Switch both off and on: it connects again. Leave it connected for an hour.
7. The web editor over Bluetooth, without the cable: Connect, turn some knobs, save a backup.
8. Save a sound while connected: the link holds.
9. **BT DEVICES**, turn right twice: ALL FORGOTTEN, the link ends. The device cannot come back without PAIR (remove it on the computer or phone too).

10. In the web editor over the cable: Settings → **Pair a new device**. With Bluetooth OFF the FM-1 restarts, the page connects
    again by itself and PAIR counts down. Over Bluetooth the page offers no such button.

## HOME's knobs

1. FX → REVERB, turn SIZE. Hold **HOME**, turn KNOB 3 two steps right: "KNOB 3: SIZE". Let go: still on the page. On HOME, KNOB 3 turns it.
2. Another engine: its own four. Back: as you put them. The same after power off and on.
3. Hold **HOME**, turn KNOB 3 left: the engine's own. **HOME** held alone: its groups on the keys; let go: back.

`tools/bench.py home` does this over USB, on a build with `FELUCCA_BENCH=1`.

## The screen and the lights

1. Switch on: dark, then the start screen. No white blink before it. One wave of light runs up over the keys to the buttons, a bright crest with dim water behind, then draws back down and leaves them dark, smoothly.
2. GLO → LIGHTS: KEY LIGHTS WHITE+C, BUTTON LIGHTS at LOW, MID and HIGH: the Cs stand out.

## CPU load and both cores

A build with `FELUCCA_BENCH=1` measures where the time goes (`editor_bench.c`): `BENCH 6` the time of each stage since it was last
asked, and the longest single one; `BENCH 7` each of the last 64 halves up to the first late one or the first note let go.
Eight notes on every synth with FLANG, CRUSH, SHIMR and TAPE: `late`, `kills` and `shed` stay where they were.

The FM-1 must be connected by USB, otherwise the CPU box shows the USB state.

1. GLO + white key 9 → **2ND CORE**: it should read **ON**, without **NOT RUNNING**.
2. Pick the **VINTAGE POLY** sound, go to **GLO → MASTER**: the fourth box cycles **CPU**, **LATE** and **PEAK**.
3. Hold 8 notes and note CPU and PEAK. Then GLO + white key 9 → **2ND CORE OFF** and measure again. Set it back **ON**.
4. Repeat with **POLY PAD**, **SUPERSAW**, an FMX sound (**FMX PAD**) and **ENSEMBLE**.
5. Turn SPREAD to 127 (EDIT → VOICE 3), the reverb to SHIMMER, the delay to TAPE; play 8 notes. Turn BRITE and SPACE
   (EDIT → MACROS) while a chord is held: no clicks.
6. Save a user preset, power-cycle, load it: everything should be there.
7. If PEAK stays under ~70 % and LATE does not climb, try a 12-voice build (`NVOICE=12 ./build.sh`), then 16.

## The looper

1. **REC** (its light breathes, the screen says READY), play a bar in your own time, **REC** on the next "one": it goes on without a gap,
   the message says how many bars and the tempo.
2. **REC**, play over it, **REC**: a second layer. What you just played is not heard twice at once.
3. **SEQ** + **OCT-**: the layer is off. **SEQ** + **OCT+**: back.
4. **SEQ** tapped: the layers and the place it plays. KNOB 1 LEVEL to 0 silences the loop, not the keys. KNOB 2 QUANT 1/16: tighter; OFF: as played.
5. **PLAY** stops with no note left; **PLAY** starts from the top. **REC** held: cleared.
6. With the arp on: REC, hold a chord, REC. Turn the arp off: its notes go on.
7. Change the sound while it loops: the loop plays the new one.
8. Record two layers, **PLAY** to stop, wait 5 s without touching anything, switch off and on: **SEQ** shows both layers, **PLAY** plays them.
9. The same with a long reverb: no gap or click in its tail while you wait.
10. **REC** held to clear, wait 5 s, switch off and on: no loop.
11. **REC** twice quickly at the end of a take: it loops and the next layer records at once.

`tools/bench.py loop` and `bluetooth` do most of this by themselves over USB, on a build with `FELUCCA_BENCH=1` (never publish one).

## Chords: BUILD

1. **SEL**, KNOB 4 to BUILD: the seven lowest keys glow. Hold the 2nd white key (MIN), play roots with the other hand: minor chords.
2. Keep the root, change the left hand: the chord changes, no click, nothing left sounding. Let go of the left: the root alone.
3. With the arp on: it plays the chord's notes.

## Nothing broken

The arpeggiator, SEL held (key and chords), the sound pages, user presets.
