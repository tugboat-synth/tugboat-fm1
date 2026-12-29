# Keyboards and pads

A MIDI keyboard with pads can play the FM-1: drums on the pads, your sound on the keys, the looper on the transport buttons.
You can't plug a controller into the FM-1's USB port, so there are two ways:

- **Through the computer.** Connect both by USB and open **Controllers** in the editor (Chrome, Edge or the app). What you play goes to
  the FM-1 while the editor is open.
- **Without a computer.** Power the controller from a USB charger and connect its MIDI OUT to the FM-1's MIDI IN: a 5-pin to 3.5 mm
  MIDI cable. There are two cable types, A and B. If you hear nothing, try the other one.

## Which ones

| Maker | Keyboards |
|---|---|
| Akai Professional | MPK mini mk3, MPK mini IV, MPK mini Plus, MPK mini Play mk3, MPK225, MPK249, MPK261 |
| Arturia | MiniLab 3, KeyLab Essential 49, 61 and 88 mk3, KeyLab 49, 61 and 88 mk3 |
| Novation | Launchkey Mini 25 and 37 MK4, Launchkey 25, 37, 49 and 61 MK4 |

The editor recognizes them when you plug them in. You can also use the picture with the mouse: point at a knob or fader to see what it does, and drag or
scroll to change it. **Any other keyboard** works too, with its keys, pads, wheels, pedals and the CCs below.

We made these from manuals and photos and haven't tried real ones yet, so
[tell us](https://github.com/tugboat-synth/tugboat-fm1/issues) if something is wrong. The first four knobs do the same as the knobs on HOME. What the faders do
depends on the synth. If the page asks you to choose a program or mode on the keyboard, you only do that once.

**Pads** play the Drum machine on channel 10. Choose the kit and its level in the editor, or on the FM-1 under EDIT, PADS. **Keys** adds a second
sound: on every key, on one side of a split (drag the line on the picture), or on its own MIDI channel. A split only affects the controller. The FM-1's
own keys always play your main sound. These settings stay when you turn the FM-1 off.

## What the FM-1 answers to

| Control | Message | Does |
|---|---|---|
| Keys | notes, any channel but the pads' and the layer's | your sound |
| Pads | notes 35 to 81 on channel 10 | General MIDI drums: 36 kick, 38 snare, 42 closed hat, 46 open hat .. |
| | notes 27 to 34 | effects: zap, sub drop, laser, fall, noise hit, blip, siren, gong |
| | pressure, per pad or for all | hold a pad and press harder for a louder roll; a tap is one hit |
| Pitch wheel, mod wheel, pressure | bend, CC 1, aftertouch | bend, vibrato and brightness, or what you map |
| Stop, play, record | CC 117, 118, 119, or MMC | the looper; record as the REC button. Pads and keys go into the same loop |
| | CC 113, 114 | removes the loop's last layer, or brings it back |
| Rewind, forward | CC 115, 116 | previous sound, next sound |
| Endless knobs | CC 105 to 108 | the FM-1's KNOB 1 to 4 |
| | CC 102, 103, 104 | its SELECT, ALGO and PRESETS |
| | CC 109 | the tempo |
| Stick | CC 12, 13 | what the synth has for it (below) |
| Sustain pedal | CC 64 | sustain |
| Expression pedal | CC 11 | the volume |
| Second pedal | CC 4, 66, 67 | what the synth has for it (below) |
| Other knobs | CC 16 to 19 | the macros BRITE, TIMBR, MOVE, SPACE |
| | CC 74, 71 | cutoff, resonance |
| Faders | CC 73, 75, 79, 72 | attack, decay, sustain, release |
| | CC 80, 81, 82, 83 | the same for the second envelope |
| | CC 85 | how far the second envelope moves the filter |

### Each synth its own

| Synth | Stick | Second pedal | Faders |
|---|---|---|---|
| all others | BRITE up and down, TIMBR left and right | the mod wheel | both envelopes, the filter amount |
| Juno | like the Juno's lever: filter sideways, vibrato up | the mod wheel | as above |
| Tonewheel organ | rotary speaker: left fast, right slow, down stop | slow, fast | the nine drawbars, out towards you |
| Church organ | as the others | | its eight stops, the release |
| Strings | as the others | | 16', 8', 4', ensemble, cutoff, resonance, attack, sustain, release |
| Piano, electric piano, clavinet, mallets | as the others | softer hammers, tremolo, cutoff or motor | |
| Voice, Wavetable | left and right: the vowel, the position | | |

In the editor, **Controllers > Controls** shows this for the current synth. You can change what any control or pedal does. Your changes are saved in
the browser and work while the editor is open. (The defaults are in `assets/controls.json`.)

Rolls follow the tempo. Set their speed under GLO > ROLL. Pressing harder rolls when the sound's AT is set to ROLL.

**Use a wheel for any setting:** on the FM-1, turn the setting, then hold HOME and move the wheel (or press a key harder). Do it again to remove
it. In the editor: Synth, **Wheels and pressure**, **Map**. To stop the pitch wheel from bending: GLO > MIDI > BEND: OFF.

CC 102 to 109 take steps, not values: 1 to 63 right, 127 down to 65 left (often called relative, two's complement). Nothing jumps.
All CCs: [midi.md](midi.md).

## Akai MPK mini Plus

The page can write a program for this keyboard. It makes the eight knobs the FM-1's own (KNOB 1 to 4, SELECT, ALGO, PRESETS, tempo), and changes their names, the notes and colours of the 16 pads,
the pads' and keys' channels, the pads' pressure (each its own) and the joystick (CC 12 and 13: what each synth has for it; the wheels bend and modulate). Everything else in the program stays.

- **My keyboard** says which one you have, one at a time. The editor then shows that keyboard, here and in the Layer on the Synth page.
- Hit a pad, on the picture or on the keyboard, to pick it and change it.
- **Drum pads** sets up the two banks. Bank A is a whole kit. Bank B is a second one with the same layout, or percussion, or effects. Each bank and
  each pad can have its own colour, each pad its own sound. The browser keeps it; send the program again to have it on the keyboard.
- OCT − and OCT + shift the keys as always. They send nothing, so the picture follows with the next key.
- **What it changes** lists every change, before and after.
- **Slot on the MPK**: pick one of its 8 slots, then **Use slot**. It asks first, and the keyboard plays it at once.
- **Only try it** changes what the keyboard plays now, not a slot. It is gone when you switch the keyboard off.
- The page first copies your own program to the browser. If it cannot, it writes nothing. **Put mine back** writes it back.
- **Save all 8** makes a backup file. **Restore** writes it back.

Akai does not publish how the keyboard stores programs. This follows
[yojuna/mpk-mini-web-midi-editor](https://github.com/yojuna/mpk-mini-web-midi-editor) (MIT) and
[MrManlu/hackai-mpk](https://github.com/MrManlu/hackai-mpk), who checked it on firmware 1.1.3. We have not tried it on a real one yet: use
**Save all 8** first.

Akai Professional, MPK and the AKAI logo are trademarks of inMusic Brands, Inc. The editor draws the keyboard, with its names,
only to show which one is meant. Tugboat is not affiliated with, or endorsed by, Akai Professional or inMusic.

## Arturia KeyLab mk3

The KeyLab 49, 61 and 88 mk3 (the KeyLab Essential is another keyboard, above). With the editor open it is a control surface for the FM-1:

1. Connect the KeyLab and the FM-1 to the computer and open **Controllers**.
2. On the KeyLab, hold **Prog** and press the screen button that says **DAW**. The sounds appear on its screen.

| On the KeyLab | Does |
|---|---|
| Main knob | turn: go through the sounds; press: play it; hold: the kinds of sound |
| Buttons below the screen | kinds, live set, compare with the original, pads A or B |
| Buttons above the screen | what the nine knobs are: Play (HOME's four, cutoff, resonance, effects), Synth, Effects, Motion |
| Faders, the nine knobs on page Play | what the synth has for them (above) |
| Keys | pressed in: aftertouch. What it does is the sound's **Key pressure** |
| Sustain, Expression, Aux | all three jacks: sustain, volume, the second pedal. Each takes a switch or a pedal |
| Pads | the drums, lit in the colours of the theme; pressing in rolls |
| Stop, play, record, loop | the looper; the loop button takes the last layer off and puts it back |
| << and >> | the sound before, the next one |
| Tap, metronome | the tempo, the click |
| Save, undo, redo, quantize | save the sound to My sounds, undo, redo, keep the keys to the scale |

Its screen can show our lists, names and values, but only its own small pictures. The synth's picture is on the screen in the editor.
Hold, Chord, Scale, Arp, Trans, Oct and Bank are the keyboard's own.

**Without a computer:** MIDI Out to the FM-1's MIDI IN, the KeyLab on its power supply, **Prog** and the button that says **Arturia**. Keys, wheels and
pads play, the faders are the envelopes and some knobs work; the screen shows the KeyLab's own names.

Arturia does not publish how the screen and the lights work. This follows [saxofonbrian/keylab-mk3-sysex](https://github.com/saxofonbrian/keylab-mk3-sysex) (MIT).
We have not tried it on a real one yet. The page changes no setting and no program of the keyboard.

Arturia, KeyLab and the Arturia logo are trademarks of Arturia. The editor draws the keyboard, with its names, only to show which one is meant. Tugboat
is not affiliated with, or endorsed by, Arturia.

## The others

The page changes nothing on them: it only listens. Novation and Launchkey are trademarks of Focusrite Audio Engineering Ltd. The other names are their owners',
as above. The pictures only show which keyboard is meant; Tugboat is not affiliated with any of them.
