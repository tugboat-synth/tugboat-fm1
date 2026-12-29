# Tugboat: MIDI implementation

Tugboat is meant to be played from a MIDI keyboard, a controller, a sequencer or a DAW as much as from its own keys. This is everything it answers to and everything it sends, over USB, Bluetooth and the TRS jack alike.

## The settings (GLO > MIDI, GLO > MIDI 2)

They are settings of the FM-1: they stay after a power-off, whatever sound is loaded.

| Page | Knob | Values | What it does |
|---|---|---|---|
| MIDI | **IN CH** | OMNI, 1..16 | The channel Tugboat listens on. OMNI (the default): every channel. Set to a channel, only that channel plays, MPE on or not; in MULTI, the layer keeps its own channel (EDIT > LAYER > CH), and the pads always do (EDIT > PADS > CH, 10). |
| MIDI | **OUT** | 1..16 | The channel the keys, the arpeggiator, the loop and the knobs (CC OUT) send on. |
| MIDI | **BEND** | AUTO, 1..24, OFF | The pitch bend range in semitones. OFF: the wheel moves only what the matrix's BEND source is routed to. AUTO: the HYBRID patch's own range, ±2 on the other engines. RPN 0 sets it too. |
| MIDI | **LOCAL** | ON, OFF | OFF: the keys only go out on MIDI, the sound plays what comes in (a DAW sending the track back to Tugboat: no doubled notes). CC 122 sets it too. Back to ON at every power-on. |
| MIDI 2 | **PROG** | ON, OFF | Program changes load sounds (ON, the default) or are ignored. |
| MIDI 2 | **SEND** | OFF, CC | CC: turning a knob sends the CC that sets it (the CCs below), so a DAW records the moves and plays them back. OFF (the default): nothing is sent. |
| MIDI 2 | **EWI** | OFF, VOL, V+AT | For a breath controller (an EWI, a TEC, a Yamaha BC with an adapter) sending CC 2. VOL: the breath is the volume (0 silent, 127 as set). V+AT: the aftertouch too, so the TOUCH page's AFTER destination (CUT: the filter opens as you blow; VIB, WAH, TREM) and the matrix's AT source follow it. OFF (the default): CC 2 does nothing. Set the sound's VOICE to MONO or LEGATO, with a little GLIDE. |
| MIDI 2 | **NOTES** | KEYS, +LOOP | What goes out: the keys only, or the loop and the arpeggiator too. |

GLO > TEMPO has **SYNC** (the clock: internal, USB, TRS) and **MIDI** (NOTES, or CLOCK: the notes that come in are ignored). GLO + white key 10 has **CLOCK OUT**. GLO + white key 10 also has **MPE** and **BLUETOOTH**.

## Received

| Message | What it does |
|---|---|
| Note on / off | Plays the sound, with velocity. On the NOTES page, writes the step under edit. |
| Pitch bend | Over the BEND range (above). |
| Channel pressure, polyphonic pressure | Every factory sound answers it, and LFO lights up while it does. The FM-1's own keys only know on and off, so it takes a keyboard that sends it. Aftertouch: the TOUCH page's AFTER destination, and the matrix's AT source. AT = ROLL (the DRUMS sounds): a note held and pressed in repeats on the grid at GLO > ROLL. |
| **Program change** | Loads the sound at that place of the PRESETS list: program 0 is the first factory sound. The favourites are not counted; the factory sounds come in the list's order (as SAVE > PRESETS shows them with the filter on ALL), then your user presets. With a bank (CC 0), program *p* of bank *b* is place *b* × 128 + *p*. |
| CC 0 | Bank select (MSB) for the next program change. CC 32 (LSB) is ignored. |
| CC 1 | Mod wheel: the TOUCH page's WHEEL destination, and the matrix's MW source. |
| CC 2 | Breath: with MIDI 2 > EWI, the volume (VOL) and the aftertouch (V+AT). |
| **CC 4, 66, 67** | A second pedal: what the synth has for it (the organ's rotor slow and fast, softer hammers on the piano), else the mod wheel. |
| CC 5 | GLIDE. |
| CC 6 | Data entry: with RPN 0 selected, the pitch bend range (1..24 semitones). |
| CC 7 | LEVEL. |
| CC 10 | PAN (64 the centre). |
| **CC 11** | Expression: the sound's volume (127 as set, 0 silent), on top of LEVEL; also the matrix's EXPR source. |
| **CC 12, 13** | A stick, left to right and down to up, 64 the middle: what the synth has for it (the organ's rotor, VECTOR's X and Y), else TIMBR and BRITE; let go, the value is back where it was. Which synth has what: `assets/controls.json`. |
| CC 16..19 | The four MACROS (BRITE, TIMBR, MOVE, SPACE); HYBRID: M1..M4. |
| CC 20 | MORPH. |
| CC 64 | Sustain pedal. With the arp on, it keeps the arp's notes going after their keys come up. |
| CC 71 | Resonance (the engine's RES or Q). |
| CC 72, 73, 75 | Release, attack, decay. |
| CC 74 | The engine's cutoff or brightness, else the FILTER. |
| CC 76, 77, 78 | The LFO's rate, its pitch depth (vibrato: 64 none), its FADE (the delay before it comes in). |
| **CC 79** | The envelope's sustain. |
| **CC 80, 81, 82, 83** | The second envelope's attack, decay, sustain, release. |
| **CC 85** | How far the second envelope moves the filter. |
| CC 91, 93, 94 | Reverb, chorus, delay sends. |
| CC 98, 99 | NRPN: not used (a data entry after them changes nothing). |
| CC 100, 101 | RPN select (RPN 0: the bend range). |
| **CC 102..109** | Endless knobs of a controller, on any channel, in steps (1..63 right, 127..65 left): the FM-1's SELECT, ALGO, PRESETS, KNOB 1..4, and the tempo. |
| **CC 113, 114** | The loop's last layer off, and back on. |
| **CC 115..119** | The transport buttons of a controller (an MPK mini Plus sends these), on any channel: `<<` the sound before, `>>` the next one, STOP, PLAY, REC as the FM-1's REC. 64 and up is a press. They work whatever SYNC is. |
| **CC 120** | All sound off: silent at once. CC 123 lets the notes ring out as when you let go. |
| **CC 121** | Reset all controllers: bend centred, mod wheel and pressure 0, expression full, pedal up. |
| **CC 122** | Local control (0 off, 127 on): as LOCAL. |
| **CC 123** | All notes off (124..127, the mode messages, too). |
| Clock, start, continue, stop | With GLO > TEMPO > SYNC = USB (Bluetooth too) or TRS: the loop, the arpeggiator and the delay follow the master's tempo, start and stop. |
| MMC stop, play | `F0 7F <id> 06 01 F7` stops, `... 02 ...` and `... 03 ...` (deferred play) start, `... 06 ...` is REC: the transport buttons of controllers. With SYNC on INT from any port; with SYNC on USB or TRS, stop and start only from that port. |
| Notes | SEL's chord mode and QUANT apply to MIDI notes on Tugboat's channel too (a note snapped down to the scale, then its chord). Not with MPE on, not on the MULTI layer's channel. |
| MPE | GLO + white key 10 > MPE: each note's own bend, pressure and CC 74 on channels 2..16. |
| **Identity request** | `F0 7E 7F 06 01 F7` (any device ID): Tugboat answers `F0 7E 7F 06 02 7D 43 4C 46 31 01 01 00 00 F7` (7D, non-commercial; family "CL", model "F1", version 1.1). |
| SysEx | The web editor's and the updater's own commands. |

A CC sets its value as the knob would: 0..127 over the whole range, 64 the middle of a bipolar one.

## Sent

| Message | When |
|---|---|
| Note on / off | The keys (always, on OUT), and the loop and the arpeggiator with GLO > MIDI 2 > NOTES = +LOOP. |
| Control change | With MIDI 2 > SEND = CC: a knob turned on a value the CCs above set (EDIT, ENV, FX..., and the HOME knobs), when the value it stands for changes. A sound loaded sends nothing, and a CC received is never sent back. |
| Clock, start, stop | GLO + white key 10 > CLOCK OUT. |
| Identity reply | To an identity request. |

## Bluetooth

GLO + white key 10 > **BLUETOOTH**: ON. The FM-1 restarts by itself and shows its name (TUGBOAT and four digits), then
CONNECTED. A new device connects within a minute after **PAIR** (KNOB 3 right). **BT DEVICES**: OCT+ forgets every device. What goes over USB goes over Bluetooth, both ways, both at once: notes, controls, clock, the web editor. Never
a firmware update. How it works: [bluetooth.md](bluetooth.md).

## Not there (yet)

Song position pointer, CC 65 (portamento on / off), sostenuto, NRPNs, MIDI 2.0.

## Checking it on an FM-1

1. GLO pressed until **MIDI**: IN CH, OUT, BEND, LOCAL. GLO again: **MIDI 2**: PROG, SEND, EWI.
2. From a DAW or a controller, send program changes 0, 1, 2: the sounds of the list, in order; CC 0 = 1 then program 0: the 129th sound. PROG OFF: nothing changes.
3. Hold a chord and move CC 11 down: the sound fades out; back up: as before.
4. Hold a chord and send CC 123 (or press the DAW's panic button, often CC 120 / 123): the notes stop.
5. RPN 0 = 12 (CC 101 0, CC 100 0, CC 6 12): the bend goes an octave. GLO > MIDI > BEND shows 12; set it back to AUTO.
6. LOCAL OFF with the DAW's track sending back to Tugboat: each key plays once, through the DAW.
7. SEND = CC, record a DAW track's CCs, turn ENV's RELEASE and FX's sends: the DAW gets CC 72, 91, 94; play it back: the knobs' moves come back.
8. With an EWI or a breath controller: MIDI 2 > EWI = VOL, VOICE LEGATO: blow softly, then hard: the note swells; EWI = V+AT and the TOUCH page's AFTER = CUT: the sound brightens as you blow.
9. A DAW or a tool that asks for the identity (MIDI-OX, Bome SendSX, `amidi`) gets the reply above.
