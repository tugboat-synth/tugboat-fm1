# Changelog

Tugboat started from [Clipper](https://github.com/isod89/clipper-fm1) by 3dSam: every release up to 1.3.1 below was
published as Clipper. From 26.1 the version is the year and the release of that year.

## 26.1: Tugboat

The first full release. There is no warranty: use it at your own risk.

**New name, new home.** [github.com/tugboat-synth/tugboat-fm1](https://github.com/tugboat-synth/tugboat-fm1). The
FM-1 shows TUGBOAT on its boot screen and in ABOUT; the HYBRID patch CLIPPER is now TUGBOAT. A new logo: a yellow tug
with a big orange funnel. At power-on its sea goes once through a wavetable (sine, triangle, saw, square) with the boat riding on
it, 2 s; any key or button skips it. The web pages show the same. ABOUT
shows just the logo, the version, the licence and the GitHub address; the credits are on the website.

**One web page for the FM-1.** The installer is now the editor's Install tab (the old address still works). The
editor shows Tugboat's logo and colours instead of Clipper's. The website walks through the FM-1 as you scroll: a 3D
drawing of the FM-1 (WebGL, made from photos of the device) follows the scroll, plugs in, updates, turns its
knobs and presses its keys. Its screens and lights are recorded from the firmware's own UI (`tools/gen_film.py`). The
control map is the same FM-1 from above: point at a control and it does its thing. Every engine has an icon of what it
is. Colours and the logo come from one place (`assets/brand`) for the pages and the device.

**The sounds, gone through one by one.** 271 now. New basses: QUAKE BASS (slides, wide), DRIVEN 808 and GRIT BASS (a click on every note; the synth PHAT has two new bodies for it, ZAP and DIRT, and its UNISON is now two voices, left and right, each with its own drive), NIGHT DRIVE, RUBBER BASS, TUBE BASS (through a tube preamp), PICK BASS,
UPRIGHT BASS, DEEP HOUSE, NEW WAVE, SLOW GROWL. New besides: ROCK GUITAR (through the amp), 80S ARP, FUTURE CHORD, FILM BRAAM. DEEP GROWL and
FM WOBBLE growl now; they were nearly plain sines. Gone, as a better one sounds the same: OMNI STR, MIN7 STAB, FM SOLID, FM BASS, ACID HOUSE,
TRANCE and one of three hoovers. Names are whole words: GLOCKENSPIEL, STEEL GUITAR, HOUSE ORGAN; FAT BASS is OCTAVE BASS.
**The factory favourites on the FM-1 are replaced once by this update**; sounds of your own among them stay.

**Every sound, made playable.** All of them were measured on every key, soft and hard, slow and fast, held over and repeated:
- A bass or lead that fades keeps its attack when you hold one key over the next. The new note came out up to 60 dB too quiet (DONK BASS,
  UPRIGHT BASS, the 808s, FINGER BASS). Leads that hold their note still slide without a new attack.
- The same key gives the same loudness each time: pianos, Rhodes, mallets, harp, koto and the DX sounds were up to 15 dB off now and then.
- Even from low to high: SOLO VIOLIN, SOLO CELLO, GLASS BOWL, the choirs, WARM PAD, the guitars.
- Slow pads and strings start sooner. Soft playing is easier to hear on the mallets and the solo strings.
- All sounds are about equally loud, with chords and single notes balanced against each other.
- The drum kits are as loud as the other sounds and stand in a little room.
- Richer: PWM LEAD, VECTOR SWEEP and WT BASIC move now; GB PAD, TERRAIN, CLUB LEAD, CZ BRASS and ORGAN ADD are fuller. NES LEAD no longer sounds like GAME LEAD.
- The acid basses stay loud while you glide: each new key opens the filter again. Played high, they went almost silent.
- New acid sounds: ACID HOUSE, ACID SQUARE, SOFT ACID, ACID LEAD.
- New 1984 synth pop sounds: FOREVER PAD, PPG CHOIR, POP STRINGS, POP BRASS, HEROIC LEAD, POP BASS.
- USER WT plays a built-in wavetable until you load your own. It was silent.
- Your favourites stay on their sounds.
- No more clicks every 20 seconds when you play from a MIDI keyboard. The FM-1 saved your sound between two notes; it now waits until you stop and the reverb has died away.
- The sound over USB is always at full level, whatever the volume knob says. The setting USB AUDIO is gone.
- Every sound brings its own effects again after you loaded a song: the song had left KEEP on. KEEP is gone; a song holds its reverb only until you clear it.
- PAN no longer clicks at full depth. STUTR no longer lets a bit of an older bar through when it ends.
- Changing the sound while notes ring no longer clicks (HOOVER, FM GROWL and others through DRIVE); CZ RESO no longer clicks when you let go.
- Effects where they were missing: a little width and room on the basses, more room on the dry keys, organs, clavs and leads.

**Effects, small fixes.** ROOM's PRE works. STUTR keeps a 1/4 a quarter down to 83 BPM (it played eighths below 165). ECHO with two or three
heads no longer howls from FDBK 84 on, only at the very end of the knob. COMB's lowest notes play an octave up instead of all the same.
OPTO's SPEED and OTT's TIME say SLOW, MEDIUM, FAST instead of a percentage.

**The desktop app to download.** The editor and installer as an app for macOS (Apple and Intel), Windows and Linux, on the website and with each
release.

**Clearer text.** The website and the editor say things in fewer and plainer words. Both have links to GitHub and for reporting a problem.

**No more smearing on the screen.** Parts of a picture could stay behind after something moved, like the boat when the FM-1 starts, or after
you turned a knob quickly and stopped. The picture no longer tears either: all of it now changes in the same refresh.

**No more clicks on repeated notes.** A key struck again while it still rang clicked on the pianos, guitars, mallets, tapes and pipes. The one
before now fades out first (1.5 ms). Also in the sounds: high notes on STEEL GUITAR and TUBULAR BELL and low ones on XYLOPHONE and GLOCKENSPIEL
were far too loud; a wide bend or glide up could turn a piano or a bass into noise; a plate or hall put in again played its old tail; COMB went
out of tune when its note was turned down.

**The looper has tracks.** Every recording keeps its synth and has a volume of its own: record piano, pick a bass, record it on top. On the LOOP page
(SEQ) ALGORITHM picks a track, KNOB 1 is its volume, KNOB 4 its synth, PRESETS its sound. Four synths play at once: three
in the loop and the one on the keys (three with drums on pads). KNOB 3 SOUND on NEW: the loop plays whatever sound you pick, as before.

**Loops as long as a song.** Up to 5 minutes (160 bars) and 1,920 notes; it was 16 bars and 512 notes. Over 8 bars, the LOOP page shows the
whole of it in a strip and the 8 bars that play below it. Hold SEQ and turn PRESETS to move through it, a bar a click, playing or stopped. Loops you have stored stay.

**More for the loop.** SEQ has two more pages (SELECT). TRACK: MUTE, SOLO and PITCH of a track. TIME: the place in the loop, BPM, CLICK, and COUNT, a bar
counted before a recording. Hold SEQ and turn ALGORITHM to pick a track from any page. Hints on the screen show the knob or button itself, not its name.
A finger on a button in the bottom line means: hold the button of this page and there is more, on the keys and knobs.

**Pages that look alike.** The last five pages of the settings were plain lines of text; now they have four columns and a picture like all others. LAYER,
MORPH and UNDO show their sounds in the same list as PRESETS. A knob that does something once always says TURN.

**Pictures instead of lists.** Below the four columns many pages repeated the values above them. They now show what the values do: the color schemes as
small screens, the lights on the buttons and keys, a metronome, each note's tuning, the arpeggio's notes, how the voices share the keys.

**Songs to load.** The editor's new page Songs has eight, electronic music and classics, all openly licensed. One click puts a song on the FM-1 as a
loop with its synths: play along, mute a part, change its sound. What was on the FM-1 is backed up first.

**Sets.** When a switch failed, the editor stopped instead of saying why.

**Playing it is safer.** Fixed:

- REC while the clock runs, with the first note a little early: the take no longer ends on that note.
- Notes that stayed on: aftertouch rolls with chord mode or QUANT, a layer or pad note held while you change its channel or mode, chords that
  overlap from a MIDI keyboard with HOLD, MIDI that got lost.
- A stick held up while you save a sound, set A / B or undo no longer becomes part of the sound.
- After an update from the editor your sound, its name, the pads' sound and the values of synths not yet put back stay as they were.
- KIND, SYNTH and the favourites skip sounds whose synth is taken off.
- After switching the FM-1 on, one of your own sounds has its own name again, and the number at the bottom left is right (it said -/16).

**The editor's undo covers everything.** The HYBRID, FMX and FM6 patches and the MOD SEQ's steps too, and your edits before you load one of your own
sounds or press Init. Undoing a sound brings its name back, here and on the FM-1, and comparing never loses an edit. The button says what it
would undo. In the sound list the arrow keys go from sound to sound. The app's window stays open while it writes to the FM-1.

**SPEAKER EQ** (GLO, MASTER) instead of SPEAKER LOWCUT: takes the lows the FM-1's small speaker can't play and adds their overtones, so
that basses are heard on it. Turn it off with headphones or an amplifier: then the sound is as it always was. USB AUDIO at FULL is recorded without it.

**The Juno's lever.** On JUNO sounds a keyboard's stick (the Akai's) works as the lever did: sideways the filter, up the vibrato. Pressing
into the keys opens the filter, as on every sound.

**Icons show where you are.** Every page of a button has an icon under the title; the one shown is lit and has its name: you see how many
there are and how far to turn SELECT. The title says which button you are in. HOME has the same row, and the editor's FM-1 menus page shows the same icons.

**The settings are pages like all others.** Tap GLO and turn SELECT: after TEMPO, TUNING and MIDI come BT+MPE, LOOK, LIGHTS, USB+CPU and SYSTEM, in the same row
of tabs. One line a setting, its value at the right, and what it does in words. Knobs 1 to 4 change the lines. OCT− and OCT+ stay the octave, everywhere.

**A manual on the website.** [All of it](https://tugboat-synth.github.io/tugboat-fm1/manual/), with search: first steps, sounds, effects, looper, Bluetooth, the editor, what
to do when something is wrong, and every page of the FM-1 with its picture and what each knob does.

**The start on the keys.** While the boat sails over the screen, a wave of light runs up over the keys to the buttons and draws back, like on a beach.

**Lights for the keys.** LIGHTS has KEY LIGHTS: none, the Cs only, the white keys or all, and WHITE+C and ALL+C, where the Cs stand out. The
screen should no longer flash white before the start screen.

**A light screen.** GLO, LOOK has THEME: DARK or LIGHT. Every color works in both, also your own. The editor's settings have it too.

**Plainer words.** The looper says when to press REC, in plain words. While it waits for your first note, HOME leaves it and the screen shows the sound you pick. LOAD, ERASE and SAVE say TURN AGAIN for as long as they wait. After a look at
MINE or KIND without picking a sound, PRESETS goes on from the sound that plays. The manual says what every knob of every synth and effect does.

**Which knob does it.** Small S, A, P and M badges stand for SELECT, ALGORITHM, PRESETS and MASTER, 1 to 4 for the four knobs. They sit where the
knobs are: SELECT at the right of the tabs, the sound (PRESETS) at the bottom left, what ALGORITHM turns on this page at the bottom right; an orange dot before the sound means you changed it. An empty effect says EMPTY. Tabs fill the whole width, however few there are.

**The pedals, all four at once.** FX shows the four effects as the pedals they are, with their knobs as they stand, in the way they are wired.

**HOME held is like every button held**: its groups of four on the white keys. Let go and you are back. The map is gone from the FM-1; the website and the
editor have it.

**ALGORITHM picks the synth, PRESETS its sounds.** On every page, with the list on the screen while you turn. A synth comes back with the
sound you last had on it. Only where a page is about something else does ALGORITHM pick that: the effect in an FX slot, the effects' layout, the
filter, an FMX sound's operator. To go through kinds of sound instead of synths, turn SELECT while the list is open.

**Aftertouch.** Every factory sound answers the pressure of a connected keyboard, and the LFO button lights up while it is at work.

**Faster.** The synths take less of the processor, some a quarter less, with exactly the same sound: more room for big chords
and effects. They also take less space, so all of them fit on the FM-1 at once.

**Instruments that are simulated, not imitated.** The grand piano, the electric pianos, the clavinet, the harpsichord, the guitars and the
electric bass now work the way the real ones do, and were set by measuring recordings of real ones:

- **Grand piano**: a felt hammer hits stiff strings, two to a note, and the soundboard and the case answer. Hit harder and the hammer
  gets harder, so the note gets brighter, not just louder. Notes that arrive at the same instant are struck a few
  milliseconds apart, as hands do, so big chords do not overload the FM-1. The soundboard answers at every pitch and rings on, the
  strings hang on as long as real ones, and when you let go the felt damps them, the bass slower than the top. The highest notes have
  no dampers, like the real ones. Soft and hard, low and high follow recordings of a real grand: the weight of the low strings, the
  crisp top, and how they change with your touch. The other keyboards, the guitars and the bass no longer stop dead when you let go either.
- **Rhodes and Wurlitzer**: a tine or reed swings in front of its pickup. Played hard it comes so close that it barks. The bell at the start and
  the knock of the harp are in it.
- **Clavinet and harpsichord**: a tip throws the string against its anvil in front of two pickups; a quill plucks it. The same string now also
  makes a nylon, a steel and a clean electric guitar and a finger bass, 8 notes at once (the old guitars had 3).
- **Mallets and bells**, a new synth: marimba, xylophone, vibraphone, glockenspiel, celesta, kalimba, music box, tubular bells and a church bell.
  A mallet, soft or hard, hits a bar where you choose; its tones, its tubes and the vibraphone's motor follow. It takes the place of the FM
  imitations of the same instruments.
- **Closer to the recordings, without samples.** How the tone, the sustain and the touch change along the keyboard are smooth curves, not a table
  for each key: small, and they hold for a longer external keyboard too. The harpsichord, the bars and the bells gained the most. Bars and bells
  are now as even along the keyboard as real ones, and a soft hit is properly soft.
- **Tuned on many more recordings.** 2,578 openly licensed recordings of real instruments were measured. The Wurlitzer, the clean electric and
  the nylon guitar and the marimba, xylophone, vibraphone and glockenspiel are closer to the real ones for it.
- **Hard notes keep their punch.** The piano, the guitars, the harpsichord, the bars and the bells no longer run into a limiter on each note.
- **No two notes the same.** As on the real ones, every strike lands a little elsewhere and a little harder or softer, every key has its own hammer
  and pickup, every pipe is a hair off. Before, the same key at the same strength was the same sound each time.
- **Tonewheel organ**: the notes of a chord share their wheels as on the real one, so chords stand still instead of beating. The contacts close one
  after another: that is the key click. The rotary speaker is duller when the horn looks away.

**No dropped notes.** Eight notes on any of the 48 synths with the four heaviest effects on: nothing is cut off and nothing crackles,
measured on the FM-1. The sound itself is the same, bit for bit. The code that makes the sound now runs from RAM, both
processor cores take the next note from one list, and the FM-1 no longer lets go of a note for a load it can carry.

**A smoother display.** The FM-1 now sends its picture twice as fast and in step with the panel, about 60 times a second. At power-on the boat sails in and out again.
Its sea stays, thins out and becomes the wave on HOME, while the rest of the screen slides into place. Pages slide into each other, lists glide, the waveform is calm, and the volume shows the moment you turn it. Curves, dials and
needles have soft edges; text and icons stay pixel for pixel. Lights fade instead of blinking, and no longer flash while the FM-1 saves.

**Keyboards like the real ones.** Every keyboard on the Controllers page was matched with photos of it, part by part: rubber, frosted and lit rims, metal,
painted and glossy plastic, the shapes of knobs, wheels and faders, colours, lettering and logos, in each finish and from behind.

**More keyboards.** Controllers in the editor knows eleven, in all their sizes: Akai MPK mini mk3, IV, Plus and Play, MPK225, 249 and 261, Arturia MiniLab 3,
KeyLab Essential and KeyLab mk3, Novation Launchkey and Launchkey Mini MK4. Each is drawn after the real one, in its own colours, and all of it works on the
picture: rest on a knob to see its value, drag it, press the pads. ([docs/controllers.md](docs/controllers.md))

**Panels like the real thing.** In the editor each synth and effect has a front of its own material, and screens that look like an LCD or a phosphor tube.

**All sound off is at once.** MIDI CC 120 now silences the FM-1 immediately; before, a sound with a long ending rang on.

**A picture for each button's pages.** At the top left of the FM-1's screen, in the style of the tug on HOME: sails for ENV, a wave for LFO, a pedal for FX, keys
for SEL, a ship's wheel for GLO, a crate for SAVE, a lifebuoy for the looper. A small keyboard shows up beside the title when an external keyboard is
connected, by MIDI cable or through the editor, and in the editor's title bar too.

**A tidy top bar.** From left to right: the page you are on, the tempo, the volume and the level, the notes and the load, the battery.
A yellow triangle before the tempo: it plays. A red dot: it records; a red ring: it waits for your first note. The two level bars show how
loud the sound is, left and right, whatever the volume: green, yellow when it is loud, red near the top. The loudspeaker before them is the
volume. The dots are the notes this sound can play and how many do. The chip fills with how busy the processor is: orange from 85 %, red
from 95 %.

**The menus are in order.** Things that belong together are on one page, under a name that says what is there:

- **SEL** is SCALE (root, scale, quantize, transpose), then CHORD (chord, strum, voice leading).
- **LFO** has its three LFOs side by side, each with its wave drawn. MOD is now TOUCH: what velocity, the wheel and aftertouch do.
- **EDIT** has the synth with its level and pan on one page, SYNTH. ENGINE and MIX are gone.
- **GLO** starts with TEMPO: BPM, click, sync, and whether MIDI in brings notes or only the clock. The fine tuning is under TUNING, what goes
  to MIDI OUT under MIDI 2, the processor load under MASTER.
- **SAVE**: TOOLS is CLEAR, and says what it clears: LOOP, SOUND or ALL.

Hold a button and the names of its pages no longer touch. The settings look like every other page. An empty effect says how to fill it. MASTER
shows its filter and what LO-FI does to a wave. Values have whole names: CHANCE, LENGTH, SOURCE, AMOUNT, SMOOTH, WHEEL, AFTER.

**Every synth and effect has its own picture on the FM-1.** A synth's pages draw what it is: the oscillators by name, the drawbars and the
rotating speaker, the FM operators as they are wired, the piano's hammer and string, the tines and their pickup, the tape, the organ's pipes, the
joystick. An effect shows its machine (pedal, rack, tape, amp) with the knobs where yours are, and next to it what it does to the sound. All
four values work on one picture, and the part you are turning is white. HOME's other groups have the pictures too, macros say what they move,
and the FX page shows for each effect if it is an insert or a send, and how much of it you hear.

**A denser editor that shows more.** Each synth's panel shows its wave, the filter with the wave's harmonics going through it, and the
volume envelope, all from the values you set. With the simulator on, the sound you play runs live over them. The scale and the
chord are also a ring of twelve notes. The lists, panels and effects take much less room, and the FM-1 menus fit in two columns.

**Sets for the occasion.** Not every synth fits on the FM-1 at once, so the editor's Sets page swaps them in one go: Live band, Church, Synth live,
House and techno, Dubstep, Hip-hop and lo-fi, Ambient and film, Rock and funk, Acoustic. Each brings its synths, its effects and 16 sounds on SAVE + key. A new FM-1
starts with Live band, the most versatile one, with room left for more. Your sounds and
settings are backed up before every switch, and one click goes back. Save your own sets, also as files. The sound picker's live set now shows the
favourites that are on the FM-1.

**A calm screen.** Pages, menus and lists no longer turn black for a moment before they appear: the new screen is drawn over the
old one, and only the lines that changed are sent. A button's keys are there in under half the time. Taps shorter than a frame count now, and the
foot of HOME says which group PRESETS goes through.

**Three knobs, three levels, for finding a sound.** Turn PRESETS or ALGORITHM and the list opens. SELECT says how the sounds are grouped: by
SYNTH, by KIND (keys, organs, strings, pads, basses…) or MINE (your favourites and your own sounds). ALGORITHM goes through those groups and
PRESETS through the sounds in one. SELECT changes no sound and stays as you set it, also after switching off. A group comes back with the
sound you last had in it. HOME, any page button or a knob closes the list; by itself it closes after 3 s.

**The pipe organ and the tapes without crackle.** Turning a stop, or changing the tape, under a full chord made the sound late, and with heavy
effects a note could drop. Their waves are now made a little at a time. The Install page keeps its long log for when something fails.

**A quieter start.** The speaker popped as the logo appeared, because the sound chip got its clock late. It now gets it first of all, and
the sound rises from silence. A faint pop can remain, and the screen's brightness can jump once as it starts.

**Effects without cracks.** Every effect can be put in, bypassed, taken out or turned while notes sound, without a crack, a thump or a piece of an
older sound: STUTTER's repeats, DIMENSION, ENSEMBLE, HARMONIZER, RESONATOR, ROTARY, the fuzzes and the delays' TIME among them. The resonator and
the stutter ring out in full, the cloud goes silent when it is done, and the guitar amp, the drives and the spring reverb need up to a fifth less
of the FM-1's time for the same sound.

**Safer updates.** In the app, an update no longer stops at "Writing" when the editor is connected. With two FM-1s on USB the installer asks for one
instead of choosing. A change of synths that was cut off on one FM-1 is not applied to another without asking, and modules saved from a
cut-off tidy are offered back at once. An update leaves every synth and effect you had where it is.

**Controllers and pedals.** The sustain pedal now also holds MONO, LEGATO and UNISON sounds. Unplugging a keyboard lets go of its pedal, bend and
wheels, not only its notes. A pad lets go of the note it began when the pads change meanwhile. With two keyboards connected, the one you chose is
used. SEND CC no longer moves an organ's drawbars when its ATTACK is recorded.

**Twelve new synths**, each after a classic: Phat bass (808s, reese, picked and sub basses), Grand piano, Electric piano (Rhodes and Wurlitzer),
Clavinet, Tape keys (strings, flute and choir on tape), Pipe organ, Five-voice poly, Eight-voice poly, Brass poly, Supersaw, Bassline mono and
Linear digital. All of it is calculated: no samples of the originals.

**29 more sounds everybody knows**, after a look at the lists of the most famous synth sounds: the 90s house organ bass and the 4-operator
dance bass, a donk, a disco sequencer bass, the trance pizzicato, an orchestra hit, a breathy shakuhachi, the choir-like 70s string, strings and
electric piano through a phaser, an 80s fanfare, a combo organ, a slow ballad organ, dubstep's yoi and tearout basses, a long gliding lead and more.
The sets use them. Three sounds that shared a name with another one got their own: TUTTI ORGAN, WIDE REESE, FIVE SYNC.

**Tube gain, crunch and distortion.** Two new effects: a tube preamp, from warm to crunchy, that follows your touch (BIAS adds the even
overtones tubes are liked for), and a chainsaw, the Swedish metal pedal. All the drives, the old ones too, now work at twice the sample rate: the
same sound and level, without the harsh out-of-tune tones on high notes. Each is drawn as its own box, with its wave and the overtones it adds,
on the FM-1 and in the editor; the tubes glow with GAIN.

**33 new effects.** Distortion: green overdrive, Rat, big fuzz, octave fuzz, guitar amp, tape machine. Dynamics: compressor, multiband,
pump, trance gate. Filter and EQ: auto wah, ladder filter, resonator, tube EQ, exciter. Modulation: tremolo, auto pan, rotary speaker, string ensemble,
dimension, vibe, frequency shifter. Pitch: octaver, harmonizer. Delay and reverb: tape echo, analog delay, reverse delay, spring, gated reverb,
grain cloud. And stutter, old record, stereo width.

**A new library of sounds, and a live set.** Every sound was gone through: more than 250 odd or doubled ones are out, the classics are in, all at the same
loudness. The 16 favourites (hold SAVE) are now a live set: grand piano, Rhodes, Wurlitzer, DX piano, clavinet, gospel organ, church organ, tape flute,
string machine, Juno pad, glass pad, jump brass, film brass, supersaw, mono lead, phat bass. **Your own favourites are replaced once by this
update**; your presets and settings stay. The first sound at power-on is VINTAGE POLY. The list is sorted keys, organ, strings, pads, brass, leads, plucks,
bass, effects, drums.

**Fewer synths, all on board.** Six synths that hardly anybody missed are gone: Game console, Noise, Macro, Vector phase, Wave terrain and
Vector. The rest now fits on the FM-1 together; only Phase distortion waits under Add or remove.

**Cleaner screens on the FM-1.** Each of the four knobs shows a small picture of what it does: the filter's curve, the
envelope's slope, the echoes, the wave, a drawbar, a list's places. The marks for a button's pages are under its name. The foot
is one row whose parts stay in place: the synth's icon, the kind of sound as an icon, then its number on HOME or its name elsewhere. The pictures
of a page work together: ATK, DEC, SUS and REL are one envelope, and RES bends the curve that CUT moves. Turning PRESETS shows the sounds before and after.

**Names for your macros.** A macro is called what it moves, with its picture. Or give it a name of your own, up to 7 letters: click its name in
the editor's HOME row. The name stays with the sound and is in the backup.

**The pads are a part of their own.** The drum machine on the pads (MIDI channel 10) no longer takes the layer's place: pads, a split and a second
keyboard work side by side, and a pad never plays your synth. EDIT, PADS on the FM-1; **Pads** on the Controllers page. A layer that was set to
drum pads moves over by itself.

**The FM-1's menus as a tree.** A new page in the editor, FM-1 menus: every button, its pages, their knobs and what each can be
set to, for the synth you pick. It comes from the firmware itself. Key 7 with GLO held is SCREEN; the guide said MIDI 2.

**Arturia KeyLab mk3.** The second keyboard with full support (49, 61 and 88 keys). Controllers shows it as the KeyLab 61. Its screen lists
your sounds: turn the main knob, press to play one. The nine knobs are HOME, the synth, the effects or the motion, the nine faders both envelopes, or the organ's drawbars. The
12 pads are drums in the colours of the theme. Loop buttons, tap, click, undo, redo, save and compare work too. Its screen can only show its own
small pictures; the editor's drawing of it has ours. Not tried on a real KeyLab yet: [docs/controllers.md](docs/controllers.md).

**Every synth has its own controls on your keyboard.** On the tonewheel organ the MPK's stick is the rotary speaker: left fast, right slow, let go and it keeps
turning, down stops it; the KeyLab's nine faders are the drawbars, and its second pedal switches the speaker. The church organ has its stops on the
faders, the vector and orbit synths take the stick as theirs, the second pedal softens the piano's hammers. The rest keep one standard. Controllers
> **What the controls do** shows it for the synth you have and changes any of it: stick, faders, knobs, pressure and all pedals (sustain, expression, aux).
A pedal can also run the looper or step through the sounds. Without a computer the standard holds, over a MIDI cable too.

**Play it from a pad keyboard.** A new page, Controllers: plug a keyboard with pads into the computer and it plays the FM-1, drums on the pads and
your sound on the keys. Play, stop and record run the looper, rewind and forward step through the sounds. Pads and keys go into the same loop. Hold a drum pad and press
it in: it rolls, louder the harder you press. For the Akai MPK mini Plus there is
a Tugboat program too: its eight knobs turn the FM-1's own, and its two pad banks are yours to set up: a kit, a second kit, percussion or effects, with
a sound and a colour for every pad. By themselves they light in the two colours of the FM-1's theme. Pick which of its 8 slots Tugboat goes in, or only try it. The editor copies
your own program to the browser before it writes anything, and puts it back when you ask. How to do it without a computer:
[docs/controllers.md](docs/controllers.md). Not tried on a real MPK mini Plus yet.

**Drum machine**, a new synth: twelve kits, from 808 and 909 to jazz, 16 presets. Tune, decay and tone, and a level each for kick, snare, hats and
percussion, and eight effects (zap, sub drop, laser ..). On the FM-1 every key is a sound of its own: the kit on the white keys, the effects on the black ones. It is a module: after updating, add it on the Synth page, or with the button on the Controllers page.

**The HOME knobs are the macros.** In the editor, **Map** puts a value on a HOME knob, and **+** adds more: one knob then moves them all, each by its
own amount. The separate Macros card is gone.

**Wheels and pressure on any value.** Turn a value, hold HOME and move the mod wheel, the pitch wheel, or press a key in: it moves that value from now
on. Once more takes it off. In the editor: **Wheels and pressure** on the Synth page. BEND is a new source in the matrix, and the pitch wheel's range
can be OFF.

**The layer explains itself.** Pick its sound from a list, say what it is for (on every key, one side of a split keyboard,
or a second keyboard). The picture shows your keyboard as it looks, its keys in
the colour of the sound they play; drag the line to split it, here or on the Controllers page. The line now stands where the sound changes; it was drawn four keys too high. A split is for MIDI keyboards: the FM-1's own keys always play your main sound, also through the arpeggiator and in the loop.

**The drum machine shows the FM-1's own keybed**, each key with its sound printed beside it, to play and to press in.

**More pictures, better use of the window.** What a page sets is drawn beside its knobs, and wide windows are filled. The effects are grouped as
musicians name them: distortion, modulation, filter, delay, reverb. An effect you drag stays under the pointer.

**Every synth and every effect can come off.** **Add or remove** at the top of the editor's Synth and Effects pages has a tick for each. The ones that
are part of the firmware go and come back at once, without a restart; that makes the lists shorter but frees no memory. The modules
do free it, and need a restart. One synth always stays. The FM-1 keeps your choice over power-off.

**Effects from a palette.** The effects are at the top of their page, like the synths. Drag one into a slot, or click it to put it in the first
free one. Drag it back, or press ×, to take it out.

**A calmer editor.** No headings that repeat the sidebar, units and the simulator stay in one place, a thin scrollbar that moves nothing, a short
Install page, less text, the backup among the settings, and Undo and Redo as buttons with names (⌘Z works everywhere in the app). The arpeggiator shows its values when it is off.

**One Install page that knows what to do.** It says what is on your FM-1 and offers the update, or says that it is up to date. In the app the flasher is
part of it: an FM-1 that does not start is noticed in download mode, and this version of Tugboat is chosen already. The flash map shows every
4 KiB block: hatched where it will be erased and written, filled in as it goes. Install, full copy, repair and the official firmware are four tabs.

**The master is in the settings**, on the FM-1 (GLO) and in the editor, where it is drawn: equalizer and DJ filter, compressor, lo-fi. DUST is now
LO-FI and FILT is DJ FLT. The global SWING is gone: the arpeggiator has its own.

**Links leave the app.** Credits, licences and everything else outside the editor open in your browser.

**Fixed:** an effect put into an empty slot while a note was held could stay silent.

**Four effects, ten layouts.** Each sound has four effect slots. Any slot takes any effect: drive, clippers, fuzz, crusher, filter, phaser,
flanger, choruses, delays, reverbs, or one you added as a module. There is one delay, one reverb, one chorus and one JUNO chorus at a time.
A layout says how the four are wired: one after another, side by side, in pairs, or in a loop that feeds back. Each effect has its own mode and
its own MIX: INSERT sends the sound through it, SEND adds it to the sound, BYPASS turns it off. The effects are saved with the sound.
Sounds you have come over by themselves. (User presets saved with this
version look empty to an older one.)

**One list of synths, with their full names.** The FM-1 (EDIT, page ENGINE) and the editor show the same 24 synths, each with its icon:
Hybrid analog, Six-operator FM, Tonewheel organ and so on. The groups with a TYPE are gone.

**Choose which synths are on the FM-1.** 16 of the synths and two extra effects (a ring modulator and a filter that talks) are modules now: the
editor's Synth and Effects pages add and remove them. The other eight are part of the firmware. The FM-1 restarts when modules change. After an update the
editor puts the same ones back by itself, made for the new version: connect the FM-1 to the editor once. Until then only the eight play.

**The editor is laid out like the FM-1.** Its pages carry the names of the buttons: Synth (EDIT), Envelopes (ENV), Modulation (LFO), Scale and
chords (SEL), Arpeggiator (ARP), Effects (FX), Settings (GLO), Backup (SAVE). HOME's four knobs are at the top of every page. The sound
is in the title bar: step through the presets there, search all synths, or open your own sounds. Your own wavetables are under the Wavetable synth.
Sets of effects can be saved and loaded apart from the sounds. Values are knobs in fours, as on the FM-1; envelopes, filters and the joystick
of the Vector synth are drawn: drag them.

**A desktop app.** The editor as an app, with the flasher inside: a backup of the whole flash, restoring it, and installing firmware when the
FM-1 does not start (`tools/app.sh`).

**HOME goes deeper: turn SELECT.** The four knobs step through what the sound is made of: HOME's own four, the engine's others, the envelope, the
effects. An organ has its drawbars there, a knob each. SELECT, ALGORITHM and PRESETS now do the same everywhere: the next four values, the
synth, its sounds. The tempo is on SELECT while any button is held.

**All sounds in one list.** The sound's name in the editor's title bar opens every sound of every synth, yours too, by kind, synth or name. ‹ and ›
step through what the list shows. Undo, redo, compare, randomize and morph are next to it, on every page.

**The simulator is part of the editor.** One press on any page, and an FM-1 with the real firmware is at the foot of the sidebar: play it,
edit it, double-click to enlarge it. It works in Safari too, also on an iPhone, with sound. The computer's keyboard works all of it: keys, buttons and knobs.

**HOME's four knobs are yours.** Put any value on them, for each engine. On the FM-1: turn the value, then hold HOME and turn the
knob it should be on. In the editor: drag its name onto the knob. A macro takes values the same way there. Kept over power-off, and in a backup.

**Bluetooth pairing from the editor.** Settings → Pair a new device. Over the cable only.

**Every engine looks like the gear it comes from.** In the editor each engine has its own panel: a silver bass box
for ACID, sliders and chorus buttons for JUNO, wood and round knobs for ANALOG, a handheld with a working pad for LOFI, a
mouth that says the vowel for VOICE, an oscilloscope for VPS and TERRAIN, a joystick for VECTOR. The FM-1 draws the same on
its EDIT pages: knobs with a scale, sliders where the real thing has them, and pictures that move with the values. Knobs and
pictures keep their size and shape at every window width.

**The patches of HYBRID, FMX and FM6 are racks too.** Knobs, drawn envelopes and one operator at a time instead of tables of
numbers. In FMX and FM6 the algorithm is drawn: click an operator to edit it. Every change plays at once: no more Read, Send and
Live. The steps of the mod sequencer are painted right in its unit, LAYER sits beside the arpeggiator, and Tuning moved to Settings.

**One name for one thing.** The same value has the same name on every page and engine of the FM-1 and in the editor: DTUNE (was DTN, DTUN), DRIVE
(DRV, DST), TRACK (KTR, KTRK), PATCH (PTCH), SCALE, QUANT, LEVEL, GLIDE, COLOR and so on. Every engine has its own icon. In the list
of a held button the keys are numbered 1 to 16, as in the guide. Files saved with the old names still load.

**Real drawbars.** WHEEL has nine drawbars in the editor, each 0 to 8 by itself. A sound, a loop and a backup keep them; on the FM-1
they are on HOME (turn SELECT), and turning REG goes back to the ready-made ones.

**Learn to rescue an FM-1, in the browser.** The demo's Play page has short lessons: the steps for a real FM-1, done by the
one on the page. It runs the real code of Tugboat's own bootloader (a separate project) on a
simulated chip and installs the real package. One lesson is for an FM-1 without that bootloader.

**All 20 wavetables are yours.** The editor's Wavetables tab lists the 16 that come with Tugboat next to USR1 to USR4.
Replace any of them; an update keeps yours, a backup includes them, and Restore puts an original back.
The list of tables has the checksums of all of them, so a damaged one can be noticed.

**Bluetooth MIDI.** GLO + white key 10 → BLUETOOTH, off by default. A computer, phone or tablet connects to "Tugboat" and four
digits: notes, knobs and clock both ways, beside USB, and the web editor (slower than over the cable). Updates stay on the
cable. Turn it ON and the FM-1 restarts by itself for a moment, once nothing plays; your sound and loop are kept. The radio is
skipped after a start that failed.
A new device can connect only within one minute after you choose PAIR there; devices it knows come back at any time. BT DEVICES, the next row, forgets them all. If you used
Bluetooth in a beta: pair once. The Bluetooth code is from Optimist, Melodee
and ChoralRoot, where it runs on real FM-1s; in Tugboat it is tried on one FM-1 with a Mac so far.

**Notes sound sooner.** Tugboat works out its sound in blocks half as long: a note, from the keys or over MIDI, sounds about
4 ms sooner on average, and more evenly. FMX, HYBRID, MACRO, PHYS, the string machine, JUNO, the supersaws, the
organ and the start of a chord take less work, with the same sound. LATE in GLO → SYSTEM no longer counts the moments Tugboat saves in silence.

**The matrix reaches further.** It moves the effects too: each slot's MIX and first two values, and the feedback of a loop. It also
reaches the attack, decay and release and the rates of LFO 1 and LFO 3. NEXT lets one slot control how much the next one
does, so the wheel can bring in a vibrato. Sounds you have play as before. The FILTER no longer clicks as its knob
passes the middle.

**A looper instead of the step sequencer.** It works like a loop pedal: REC, play, REC: it loops, and your loop sets the tempo. REC
again layers on top, up to 16 layers; REC twice in a row at the end of a take goes straight into the next one. SEQ + OCT− takes the last layer off, OCT+ brings it back; REC held clears. It plays as you
played, or on a grid (QUANT). It keeps the notes, so any sound can play the loop. The piano roll, the pattern page, the steps on the
keys, their fills and locks are gone. Stop the loop and it is saved after a few quiet seconds: at the next power-on it is back,
stopped, with its layers and tempo. The four old project slots are gone: their room is the loop's now, so the flash lasts
longer. **An update clears projects saved with older firmware**; a backup made before still holds them.

**A backup holds everything.** The loop and your own colours are in the web editor's backup too. Requests from the editor that
came right after an answer were sometimes lost (about one in 2,000); no more.

**Chords with one finger.** SEL, KNOB 4 to BUILD: hold one of the seven lowest keys for the kind (MAJ, MIN, SUS, DIM; the black ones add
7, M7, 9) and play a root anywhere above. Change the left hand and the chord changes under your finger. The screen names the chord.
On SEL 2, VLEAD keeps each chord near the last one and STRUM spreads it.

**A calmer screen.** Every page has the same frame: the button and page on top, the four knobs, the value you turn in one
place, a picture, and the pages before and after. One yellow for what you can turn, white for what you are turning, orange
for where you are; the sound is the sea. COLOR in the settings has four more colours, and one of your own: the editor's Settings tab sets
CUSTOM, one colour or two, and the FM-1 shows it while you pick. Colours too dark to read are refused.

**One way to use every button.** Tap: its first page. Hold: the white keys are its menu, named on the screen: pages (FX, ENV,
LFO, EDIT, GLO), the 16 arpeggiator modes (ARP), the root (SEL), 16 favourites (SAVE). With any button held, OCT− is undo
and OCT+ redo, of the sound or the loop, whichever changed last.

**Fewer pages, more on the keys.** With EDIT held the black keys do what is printed on them: OP1 to OP6
pick an FMX sound's operators, PIT its pitch, GLO its level and pan, MONO and POLY the voices. PRESETS now changes the sound from any page. FX → FILTER is the
filter of every sound: KNOB 1 its cutoff (or what makes it brighter), KNOB 2 its resonance. Fewer pages: INSERT 2, DLY 2, ENV 2 LOOP and VOICE 3 are part of the others now; new is MIX (level, pan). The organ shows its drawbars.
Gone: ARP + key to repeat a note (the REPEAT mode does it).

**16 new FM6 sounds**, made for Tugboat: HARBOR EP, REED KEYS, CLAV PICK, CABIN PNO, SLAP BASS, ANCHOR BASS, SAIL LEAD, FOG HORN,
SEA STRINGS, MIST PAD, BOSUN PIPE, SHIP BELL, TIN KALIMBA, DECK VIBES, DOCK ORGAN and STEAM HARP. They are also patches F9 to
F24 of PATCH, after the bank.

**Even levels.** The presets are about as loud as each other, SAMPLE's and GRAIN's too, and about 3 dB quieter than before:
plucks and keys keep their attack with MASTER all the way up. The first note after a change of sound no longer comes at the
last sound's level (it could crack). Your own saved sounds keep the level they were saved with.

**The wave on HOME stands in the middle.** It crosses zero at the centre of the screen instead of the left edge.

**A tidier flash.** Wavetables, presets, settings and the updater each have one place now, without holes between them:
about 140 KB for the program to grow, 128 KB for engine and effect modules and 28 KB for the looper. What must not
change sits at the two ends. The update moves your settings, current sound, presets, FM6 bank and wavetables by itself.
The old groovebox projects, which Tugboat could not open, are not kept. Save a backup first: going back to an earlier
beta does not bring the changes made since back. The way back to M-VAVE's firmware is V16 only, and Tugboat clears its
own data first so V16 starts clean. Tested in simulation with the power cut all through the update, not yet on an FM-1.

**Safer updates.** Switching the FM-1 off in the middle of an update could leave it dark: the half-written firmware
looked complete. Now it is marked invalid before anything is written and valid only at the very end, so M-VAVE's
bootloader should go back to update mode instead. Tested in simulation with the power cut at every step, not yet on an
FM-1: still leave it switched on.

**The 3D FM-1's keys bend like silicone.** A key sinks into the mat and takes the rubber around it along, its sides swell
and its top gives where you press. Buttons click. Light now glows softly through the rubber, the knobs sit in turned
metal and the case is satin plastic.

**23 engines are now 17, and every sound still plays the same.** Engines of one kind are one engine with a TYPE: ANALOG
(VA, HYBRID, JUNO, TRIO), FM (FM6, FMX), PHASE (CZ, VPS) and WAVE (TABLE, WSEQ). On the FM-1: EDIT, page ENGINE. TYPE
keeps your sound: envelopes, LFOs, matrix and effects stay, cutoff, resonance, wave and the like go over, and turning
it back gives the sound you came from. FM6 to FMX takes the whole DX7 patch, to edit on the FM-1 (STORE keeps it).
The PRESETS filter shows all types of an engine together. The web editor has the same two lists. Presets, projects and
favourites are not touched. Also fixed: on FMX sounds, SELECT did not reach the last EDIT page (UNDO).

**Play Tugboat without an FM-1.** The website's demo is the real firmware now, with sound, on a 3D FM-1: click its
buttons and keys, turn its knobs, or play on your computer's keyboard. The editor edits it live, as it does a real one.
MASTER stops at both ends like the real one, the keys give softly and the buttons click. On a phone the FM-1's screen is
shown a second time below it, big enough to read, and two fingers hold a button and press a key.

**A new look for the editor**: the same as the overview, with everything lined up, our own icons, and a way back to the
overview. On the overview, a click on a control stays on it, and the credits are folded away.

**The update screen has a progress bar** and names each step.

**Cleaner sound**
- No click at the end of notes (Clipper #44, #53, #11). With the track FILTER on a high-pass, the filter rounded the
  same way every sample and held a small DC offset under every note; it stopped dead when the note ended, a click on
  every preset. The filter now carries its rounding, and whatever a part still plays when its last voice ends fades
  out over 6 ms. Measured: the step at a note's end was up to 5263 (a loud click), it is now 1 or 2.
- The volume knob is read before the sound starts, and the sound rises from silence over a third of a second after
  power-on: no more full volume for the first seconds (Clipper #40).

- FMX and WSEQ: SAW, SQR and PULSE no longer turn dull above A4 (Clipper #50, #36): one band-limited table per
  octave, faded between, instead of a jump to an 8-harmonic copy.
- ROOM reverb at large sizes: no slow DC offset (Clipper #32). Every preset with reverb changes by a few LSB of
  rounding.

**Live MIDI**
- MIDI in on the TRS jack checked with a 145 kB "live rig" stream: running status, clock inside messages, SysEx and
  bursts all arrive whole. When the queue is full, a clock pulse is dropped before a note-off is.
- MMC transport (stop, play, deferred play) from USB and TRS, as sent by controllers such as the Akai MPK mini; it
  follows the SYNC port setting, like START / STOP.
- IN CH now applies under MPE too (Clipper #54).
- The arp keeps notes held by the pedal (Clipper #15).
- Overlapping chords no longer cut the notes they share (Clipper #65).
- OCT moves by the tuning's period, not always 12 notes (Clipper #4).
- Chord mode and QNT apply to notes from MIDI on Tugboat's channel (Clipper #16).

**Fixes**
- The FM-1 shows up as an audio input on macOS 15 (Clipper #41): USB audio streaming now comes right after audio
  control. The USB MIDI port is named Tugboat.
- Never a silent power-on (Clipper #39, #42): a LEVEL of 0 or a MUTE kept from before is undone at power-on and by
  every sound load; LOCAL is ON at every power-on.
- FACTORY RESET in MENU > SYS, with a confirm step (Clipper #66). Samples, wavetables and the calibration stay.
- Going back to the official firmware V16 no longer fails with error -5 on a unit last on V15 (Clipper #63).
- The scope no longer jumps part way across (Clipper #45).
- With the second core on, a bad job read is caught: the first core takes over the voices (Clipper #46).

Thanks to Stallion (John Gorman, Eberon Limited) and KuwaMashine's LinnStrument edition: the note-end, factory reset
and V16 fixes follow their work.

**The boot logo is drawn as vectors**: 1.2 KB instead of a 4.3 KB picture. The TUGBOAT visualiser and ABOUT draw the
same boat.

**The editor** says so when the FM-1 it is connected to still runs Clipper (its version and the sound names come from
the FM-1).

**Leaner to build**: Python 3 alone builds the firmware (no packages, no virtual environment); the command-line
installer and sample uploader are gone (the installer and editor pages do it). Builds on macOS and Linux only. The
web pages are English only.

## 1.3.1: The newer flash chip

FM-1 units sold recently (mostly on AliExpress) carry a UC25HQ80 flash chip (JEDEC ID 0xB36014) instead of the Puya P25Q80 (0x856014): the same size, the same commands. Tugboat only knew the old one, so on these units nothing was saved ("flash error": projects, presets and settings stayed in RAM) and the update loader refused to install. 1.3.1 knows both, in the firmware, the USB rescue and the update loader (`firmware/hal/fm1_flash_id.h`). Nothing else changes. Thanks to Sven (The Firmware Hub) for the heads-up.

## 1.3: A bug-fix release

A bug-fix release. Thanks to everyone who reported issues on GitHub: every fix below has its own test, and the whole firmware was checked again (the editor's protocol, MIDI in and a damaged flash fuzzed, every engine, sound and key measured).

**Cleaner sound**
- No more distortion at the end of notes. The mix rounded every part down to 16 steps of the 16-bit output, so a fading note carried a buzz that followed it, on the 3.5 mm output and on USB. The mix now rounds properly: about 10 times less error, the quiet tails are clean.
- UNISON no longer stacks its voices in phase. Most engines started every unison voice at the same phase, up to +18 dB louder than POLY on some sounds, and FMX and MACRO peaked far over full scale. Each voice now starts apart, as a unison should, and the level matches POLY.
- PHYS strings are in tune. They played sharp, by up to a semitone on the low notes of HARPSICH (STR PLUCK, BANJO, PLUCK BASS, the guitars). Now within 2 cents; KOTO, SITAR and TANPURA bend with their curved bridge, as designed.
- The top of the keyboard follows the keys. NOISE's NZ ARCADE, SAMPLE and GRAIN played one pitch over the upper keys (SAMPLE CHOIR from A6, VOX CLOUD from G6); they now go on rising. A GRAIN note played while the one before is fading out is no longer almost silent.
- VECTOR: changing the FILTER MODEL while a note plays no longer gives a loud click.
- FMX: a voice taken back from another note now starts clean (before, it kept the old note's state: a DC offset and a changing timbre).

**Controls**
- A firm press on a layer button (GLO, EDIT, ARP, SEQ, SEL) opens its pages. Before, a press longer than 0.45 s opened nothing; now up to one second counts as a tap.
- On REC READY, a knob changes only its own value: KNOB 3 (START) no longer moves the loop LENGTH too. The same fix covers every page: a knob turned alone changes one value.

**Your data**
- Projects loaded from SLOOP keep Tugboat's own values (SPREAD, LFO 3, ENV 2 LOOP, the macros, matrix slots 7 to 12, the delay MODE) across a power cycle.
- Editor backups now include your user wavetables (WAVE USR1..4), which a restore used to erase, and every value of your user presets.
- Safer loading: a user drum kit with an odd root note, or a project file with out-of-range velocities, plays normally.

**Install and go back**
- Return to the official firmware accepts M-VAVE's new V16 (and V15). M-VAVE now offers only V16, which the installer refused.

**Compatibility**
- Projects, presets, samples and settings are kept when you update, and the project format is unchanged.
- A few sounds change a little on purpose: the PHYS strings (now in tune), the unison sounds, NZ ARCADE.

## 1.2: SLOOP 2.8.3's fixes, a steadier second core, the EWI as one voice

- **A note held under others keeps sounding** (after SLOOP 2.8.2 and 2.8.3): a key held while you play or record over it is never restarted nor cut by the sequencer, live, in a free take or an overdub, on POLY and on UNI2 / UNI4; a hold overdubbed over a recorded melody goes on through its notes, and the notes the sustain pedal holds are left alone too. Recording a key over a held one on a MONO or LEGATO sound says **MONO: SET VOICE POLY** (once).
- **SEQ > NOTES: LEN under later notes**: a note's length can run on under the notes after it (a long bass under a melody, programmed); a chord's notes and DELETE follow.
- **No stuck notes when MIDI comes in too fast**: when a note message does not fit, the notes MIDI holds are ended once what came is read.
- **SAMPLE and GRAIN: a sample played again starts from silence with its ATK**: no click when a note is played again on MONO, LEGATO or UNISON, or the same note on POLY.
- **No crash on FMX when ALG is turned past 32** (FM KICK and the other FMX sounds: the screen read past the end of a names list and showed FELUCCA CRASH).
- **The second core, hardened**: a backup over USB could crash an FM-1 running on two cores (a red screen until a power cycle). Every job core 1 runs is now checked: a wrong one is refused and the FM-1 goes on with one core until it is switched off, and a fault beside core 1 no longer freezes it. If a unit still does it: HOME (held) → SYS → 2ND CORE OFF.
- **A quick tap no longer flashes a layer**: SEQ, EDIT, ARP and GLO held show their layer after 0.35 s (it was 0.14 s), so a tap opens the pages cleanly.
- **Room in the flash**: SLOOP 2.8.3's fixes did not fit the FM-1 any more. The screens', the editor's and the projects' code is now compiled for size (as SLOOP does since 2.7), and the drum machine Tugboat inherited from SLOOP, which it never played (no pages, silent, hidden in the editor), is left out of the FM-1 image: 16 KB. The metronome stays.
- **The editor without internet**: the installer page downloads the editor as one file (open it in Chrome or Edge, no internet needed), and the site installs as an app that keeps the installer, the editor and the firmware offline (Android too).
- **The EWI plays one voice**: with GLO > MIDI 2 > EWI on, the instrument plays one note at a time, legato, whatever its VOICE (an EWI is a monophonic instrument: a soft note no longer adds a second one at full level); the notes' velocity is fixed and the breath alone shapes the level. (Asked for by an EWI player.)

## 1.1: Ultra-compatible MIDI, the SLOOP 2.7.2 sequencer, and a clean reverb

- **Fixed: the crackle on the left channel with the reverb on** (heard by several players, not on the original firmware). **PLATE, HALL and SHIMMER** read one of their left output taps 1417 samples back on a 1334-sample line: out of the line, 83 samples old or in the line before it, a click every 60 ms on the left only (the right's taps were all inside). ROOM did not have it. A second case is fixed too: **the room reverb overflowed** with DAMP turned down (under ~35) and a loud sound (LEVEL and REV up, a chord), its loop's 32-bit products wrapped and the tail turned into a full-scale crackle that went on after the notes. 1.1 also bounds the part and master stages the same way, and moves the room reverb's lines out of the SRAM next to the second core's stacks into the main pool. Every other effect was checked the same way (`tests/fx_sweep_test.c`: a sine through every reverb type, delay MODE and TIME, the chorus, the swept INSERTs, the JUNO chorus and the master at their extremes, also under AddressSanitizer): none had the bug; two engines got a guard against reading out of their tables (LOFI's arp, WAVE's frame). If a noise remains, the tests that tell where it comes from are in [QUICKSTART.md](QUICKSTART.md) (A noise on one side?).
- **Made for MIDI controllers and DAWs** (the whole list: [docs/midi.md](docs/midi.md)): **program changes** load the sounds (with **bank select**, CC 0: program *p* of bank *b* is the list's sound *b* × 128 + *p*; GLO > MIDI 2 > PROG turns them off); **CC 11 expression** is the sound's volume; **CC 120 / 123** stop every note (a DAW's panic button), **CC 121** resets the controllers; the **pitch bend range** is GLO > MIDI > **BEND** (AUTO, or 1 to 24 semitones) and **RPN 0** sets it; **LOCAL** OFF (and CC 122) for a DAW that sends the track back; **CC 76 / 77 / 78** the LFO's rate, vibrato and fade; GLO > MIDI 2 > **SEND CC**: the knobs send their CCs, a DAW records and plays back the moves; GLO > MIDI 2 > **EWI**: a **breath controller** (CC 2) plays the volume, and with V+AT the aftertouch too (the cutoff follows the breath; asked for by an EWI player); Tugboat answers the **MIDI identity request**. The knobs no longer miss steps when turned fast (SLOOP 2.7.2's encoder).
- **A MIDI channel for the synth** (GLO > **MIDI**, a setting of the FM-1): **IN CH** OMNI as before, or 1 to 16, so a KeyStep Pro's other tracks or a DAW's other channels no longer play Tugboat; **OUT** the channel its keys, arp and sequencer send on. (Asked for in a comment.)
- **The sequencer of SLOOP 2.7.2 on the FM-1**: SEQ tapped is the **NOTES** page, a piano roll of the pattern where each note is edited (KNOB 1 the note, a chord's one by one; 2 the pitch; 3 the length; 4 the force, GHOST to HARD and ACC; PRESETS the zoom, 8 to 64 steps) and **OCT+ held** opens its sheet (SLIDE, NUDGE, FILL, MOVE, COPY, DELETE); EDIT tapped deletes the note. The keys and **a MIDI keyboard** write the step under edit (MENU > **SEQ** > **STEP ADVANCE** OFF: the cursor stays, for trying a chord again). **EDIT, ARP and GLO are layers again** when held: EDIT erases a note from the pattern (as it plays, or all of it stopped) and turns SHIFT, LENGTH x2 / half, TRANSPOSE, with undo / redo on OCT- / OCT+; ARP repeats a key on the grid (note repeat, recorded as ratchets); GLO calls a fill (key 9 held, key 10 the next bar), taps the tempo (key 16) and sets the level (KNOB 1). SEQ + a step held + KNOB 2 sets its velocity. Recording: several notes held each go on until their own key is let go, and on a MONO or LEGATO sound a note played over the one before is recorded and played back legato (no new attack). A MIDI clock master's tempo reads steady (140 stays 140). FX and SAVE held still let the keys play.
- **A pro sequencer in the web editor** (Sequencer tab, works with the FM-1's step sequencer as it is): **undo / redo** (Ctrl+Z / Ctrl+Shift+Z, 64 steps, edits by hand too); a **range** (shift-click on the grid) for every tool; **transpose** (±1, ±12), **shift** round, **reverse** (chords keep their length), **double** the length, **copy / paste** (Ctrl+C / Ctrl+V), clear; **chords** from each step's note (maj, min, 7, m7, sus, add9... or the key's own triads and sevenths), accents and slides on a range; **generators**: Euclidean rhythms, random melodies in the key (density, leaps, ties, accents, slides, chords, a seed to get one back), 22 ready-made patterns (acid, octave, offbeat and rolling basses, arpeggios, Berlin school, chord stabs and progressions, gates) and a **pattern text** to write your own (`1 3 5 8'`, `1+3+5>`, `-` tie, `.` rest), **humanize** (velocity and nudge); **lanes** to draw velocity, nudge, ratchet (x1 to x4) and level (GHOST to HARD), and ratchet / level columns in the step list; a **pattern library**: a bank in the browser, `.tugboat-pattern.json` files (notes, ties, accents, slides, velocities, ratchets, levels, nudges, fills, locks, length).
- **The PRESETS page filters by engine** (SAVE > PRESETS, KNOB 2: ALL, one engine, or USER): KNOB 1 and the PRESETS knob then go through that engine's sounds only, and the list shows only them, with their count (before, KNOB 2 only jumped to the next engine's first sound). (Asked for in a comment.)
- **The factory sounds load dry**: no delay and no reverb send (users asked for it); FX > DLY / REV, or the SPACE macro, add them, and your user presets keep what you saved.
- **A4 in Hz** (GLO → TUNING → **A4**, 400 to 480 Hz, and in the editor's Tuning card): 432, 415 (baroque), 442 / 443 (orchestras)... under every tuning system, kept with the settings. (Asked for in a comment on the launch video.)

## 1.0: A stereo voice, a deeper modulation, four macros, a hall and a shimmer

- **SPREAD** (VOICE 3 → **SPRED**, every engine): each voice gets its own place between left and right (the outer voices first, the next ones between), so a chord opens across the stereo field and the voices of UNI2 / UNI4 fan out. The middle stays what it was (left + right is the sound without SPREAD, bit for bit at 0), and the side goes through the same DIST / INSERT level and track FILTER. The pads and the unison sounds come with a little of it (48).
- **The matrix has 12 slots** (MATRIX 1 .. 12, on the FM-1 and in the editor), and new sources: **LFO 3** (LFO 3 page: RATE, WAVE, MODE FREE / KEY) and the four macros **MAC1 .. MAC4**.
- **ENV 2 LOOP** (ENV 2 LOOP page): ONE as before, or **LOOP**: past its decay it starts its attack again, as long as the note is held: an envelope that cycles, a rhythmic modulator in the matrix.
- **Four MACROS on every engine** (EDIT → **MACROS**; MIDI CC 16 .. 19; HYBRID keeps its own M1..M4): **BRITE** (the cutoff, ±2.5 octaves), **TIMBR** (the engine's shape), **MOTN** (a vibrato and LFO 3 on the cutoff: motion), **SPACE** (more reverb, delay and SPREAD). They are matrix sources too.
- **HALL and SHIMMER** (REVERB → TYPE): HALL is the plate's tank made a room of stone (a longer decay, a pre-delay, a darker top); SHIMMER feeds it an octave up, the pitched tail of the ambient records. A change of TYPE fades the old tail out (no click).
- **The delay has a MODE** (DLY 2 → **MODE**): **MONO** as before, **PING** (the first echo left at TIME, the next right at twice TIME, back and forth), **TAPE** (wow and flutter swing the echoes; the repeats saturate as they pile up). A change of MODE cross-fades.
- **Kept with the sound**: user presets keep every 1.0 value in a tail after the bank (SLOOP and older Tugboat versions read the bank as before and never see it); projects keep them in track 3's nudges while track 3 has no steps (a project whose track 3 has steps loads them at their defaults).
- **Fixed**: the arp turning itself on while browsing. Four sounds bring an arp with them (8BIT ARP, ACID ARP, ARP PLUCK, TURING JUNO), and since 0.7 a running arp went on through sound changes, so passing one of them left the arp on for every sound after it. Now an arp a sound brings goes off with the next sound; only an arp you turn on (or change) yourself runs on.
- **Fixed**: the user presets' 1.0 values (SPREAD, LFO 3, the macros, slots 7 to 12...) were not read back after the FM-1 was switched off, and the boot wrote past the end of their table (a slip in 1.0's first build).
- **Fixed**: the JUNO chorus (CHOR I / II / I+II, and the INSERT's JUNO types) cracked on a loud chord of many voices (its arithmetic wrapped round past 16 bits; now 64-bit products, and the line keeps an eighth of the sound instead of a quarter: no clipping either).
- **Simpler**: no PROJECT page on the FM-1 any more (Tugboat is one instrument: the autosave keeps what you are playing, the user presets keep your sounds); SAMPLE and GRAIN play Tugboat's four built-in sources only (USER SMP and USER GRAIN are gone: 407 sounds); in the editor the Samples tab became **Wavetables** (WAVE's USR1..USR4) and the Projects tab **Backup**.
- **Changed**: the undo history moved out of the 96 KB RAM region (the new buffers needed the room).
- **The web editor**: the new pages (VOICE 3, LFO 3, ENV 2 LOOP, MACROS, DLY 2) and the matrix's 12 slots, with Tugboat 1.0's layout (126 values, P_E0 118; still protocol 14). A 0.9 sound file loads into 1.0 with the new values left as they are.

## 0.9: Filter models, VINTAGE, microtuning, a Turing machine, and a clean sound

- **Filter models** (FILTER → **MODL**, on ANALOG, WAVE and VECTOR; HYBRID keeps its own two filters): **SVF** (12 dB, as before), **MOOG** (the 24 dB ladder), **MS20** (2-pole Sallen-Key style with the diode clipping in the feedback: it screams at high RES and stays stable), **DIODE** (the 4-pole diode ladder of the TB-303 / EMS family: rubbery, less bass loss), **SEM** (Oberheim's 12 dB state variable, gentle resonance), **NOTCH**, **BP** and **HP**. Zero-delay-feedback models, integer DSP; each costs between 0.6 and 1.4 times the old filter. A model changed under a held note dips and comes back (no click).
- **VINTAGE** (VOICE 2 → **VINTG**, every engine): the voices of an analog poly are never quite alike. Each voice gets its own small tuning error and filter offset (its "voice card", fixed), a slow random drift of its pitch, and each note a little of its own. At 127: the card ±6 cents, the drift ±5, the note ±2, the cutoff ±1.5 steps. 0: bit for bit as before.
- **TUNING** (GLO → **TUNING**, for every sound, kept with the settings): **EQUAL**, **JUST** (5-limit), **PYTHA**gorean, **MEANT**one (1/4 comma), **WERCK**meister III, **KIRNB**erger III, the maqams **RAST** and **BAYAT**i (neutral thirds), the gamelan's **SLEND**ro and **PELOG**, **19**, **24** and **31-EDO**, and **USER**: any **Scala .scl** scale (up to 48 notes per period, any period: Bohlen-Pierce's tritave too) sent from the web editor. ROOT sets the tonic. A glide moves through the scale.
- **TURNG**, a Turing machine in the arpeggiator (ARP MODE → TURNG, after Music Thing's Turing Machine): a looping shift register picks among the held notes. On the SPICE page, **MUTAT** is how often a bit flips (0 locked, 127 random), **SEED** another pattern, **LOOP** its length (1..16). **LOOP** also sets how many notes SPICE / DICE vary before repeating.
- **A clean sound, no clicks** (a new test, 46 cases, renders every change and checks that no sample jumps): the master limiter's gain now moves on an S-curve; the sends (CHOR / DLY / REV) and the INSERT's DIST glide instead of jumping; the delay's TIME cross-fades the old and new tap; the chorus DEPTH glides; the master FILT goes through the middle when it crosses from LP to HP; FLANG / CHOR in the INSERT wait for their line to fill; a WAVE table, an FMX patch or a filter model changed under a held note dips and comes back.
- **GRAIN and SAMPLE play out of the box**: four sources of Tugboat's own, synthesized (no recording, 25 KB of flash): **VOX** (a small choir, "oo" opening to "ah": GRAIN's POS scans the vowel), **GLASS** (a glass harmonica), **PAD** (seven saws, the filter opening), **AIR** (breath on the note's harmonics). Ten GRAIN sounds (VOX CLOUD, VOWEL DRIFT, ANGEL HALO, GLASS RAIN, CRYSTAL SWELL, FROZEN PAD, DARK DRONE, SCAN PAD, WIND CHOIR, BREATH GRAIN) and four SAMPLE ones (SAMPLE CHOIR, GLASS HARP, SAW ENSEMBLE, AIR FLUTE). SET / SRC 0..3 are still your slots USR1..USR4; the sources come after.
- **17 new sounds** (those, TURING JUNO, MS20 VECTOR, DIODE VS BASS), and VINTAGE on a few JUNO pads. **409 sounds, 23 engines.**
- **A sound pass over every preset** (each one rendered, measured and its spectrum looked at): DIGITAL's FM no longer folds back as noise on high notes (its index held under the Nyquist limit, and gliding through each block: no step when a mono bass retriggers); CLAV less harsh; the master EQ's shelves glide their corners too.
- **A new logo**: a tugboat under sail, in the line of SLOOP's (its one sail becomes four, one per track colour), on the boot screen, the installer, the editor and here.
- **Fixed**: a SLOOP 2.6 project loaded on Tugboat read its MOD SEQ / SPICE values from past the end of its INSERT's (now their defaults).
- **The web editor** (protocol 14): a **Tuning** card (system, root, load a .scl), and the new knobs (VINTG, LOOP, MODL's models, TURNG).

## 0.8: JUNO and its chorus, VECTOR, a modulation sequencer, SPICE / DICE

- **JUNO**, the poly synth of the Roland Juno-6 / 60 / 106 (the idea, none of Roland's code): one DCO per voice with a **saw**, a **pulse** whose width the LFO sweeps (PWM: LFO DEST SHP, the wheel, the matrix's SHAPE) or both together (**S+P**, the 106's two buttons), a **sub** square an octave down and **noise**; the **HPF** in the 106's four positions (0 a little bass boost, 1 flat, 2 and 3 thinner), the **24 dB resonant ladder** (keyboard tracking, its envelope), and the **chorus**: **I** (0.5 Hz, wide), **II** (0.8 Hz, deeper), **I+II** (8 Hz, shallow, the 60's two buttons together): a stereo BBD chorus, two taps of one line swept in opposite directions, darkened like the bucket brigade, left = dry + one, right = dry + the other. A mode changed under a held chord fades (no click). EDIT: WAVE PW SUB NOIS / HPF CUT RES CHOR. 16 sounds (pads, brass, strings, bass, keys, synthwave lead, a hoover).
- **The JUNO chorus on any sound**: the INSERT has three more types, **JUNO1**, **JUNO2**, **JUN12** (A WIDTH, B TONE, C NOISE: the BBD's hiss, MIX the wet).
- **VECTOR**, vector synthesis after the Sequential Prophet VS and the Wavestation's joystick: four waves at the corners of a square (**A B C D**, 16 of Tugboat's own: SINE TRI SAW SQR PLS25 PLS10 ORGAN VOX A VOX O BELL HOLLW BRASS RESO DIGI STRNG METAL, each in three band-limited copies), a point in it (**X**, **Y**) mixes them, and **MOVE** sends the point round a path by itself from each note's start: CIRC, 8, SWEEP (from A to the point: the VS's mix envelope), LOOP (A B D C), RND, each slow or fast (+). SHAPE moves X; the matrix moves X and Y by name. Then a 12 dB low-pass. EDIT: A B C D / X Y MOVE CUT. 16 sounds.
- **MOD SEQ**, a modulation sequencer in every sound (LFO → **MOD SEQ**, **MOD SEQ 2**): four lanes of 16 steps (-8..7) that step at **RATE** (1/32 .. 2 bars, the song's tempo), over **LEN** steps, each lane gliding (**SMTH**), from each first key (**START KEY**) or on the song's grid (**SYNC**). The matrix reads them as four more sources, **SEQ1..SEQ4**: a lane to the cutoff, another to the pitch, a rhythm to the level, any EDIT value by name. On the FM-1: LANE STEP VALUE and **SHAPE** (RAMP+ RAMP- TRI SINE SQR RND FLAT INVRT SHIFT: scroll it to audition), the lane drawn big, the step playing lit, the four lanes small below. A sound loaded brings four shapes to start from (a ramp, a triangle, a rhythm, a random line). Kept with the sound: UNDO, COMPARE, the layer's SWAP, user presets, projects.
- **SPICE / DICE** (ARP → **SPICE**, after the Arturia MicroFreak): the arpeggiator's notes and the sequencer's steps vary as much as SPICE says: some rest, some jump an octave, the velocities and the gates move; the same way each time round (16 notes, or the pattern's steps), until **DICE** is turned (another variation). What is recorded is never changed. SPICE 0: as before, note for note.
- **The web editor** (protocol 13): a **MOD SEQ** card (the four lanes as bars to drag, the shapes, LIVE), the new pages (MOD SEQ 2, SPICE, the INSERT's JUNO types), JUNO and VECTOR.
- **Both new engines run on both cores** (bit for bit, as the others). **392 sounds, 23 engines.**
- **Fixed**: a user preset sent from the web editor was written in SLOOP's layout over Tugboat's record (its LFO 2, ENV 2, matrix and INSERT lost, and a few bytes past the record).

## 0.7: Both cores, a history of the sound, and SLOOP 2.7's best

- **The FM-1's second processor core renders half the voices.** After SLOOP 2.7 (the second core's start-up is [X0X](https://github.com/charlesvestal/fm1-x0x)'s, Charles Vestal, after [Melodee](https://github.com/keremimo/melodee); the HAL came to SLOOP through Andre Rezemini's dualcore branch, 2.7.1's safe hold included). SLOOP splits by track; Tugboat plays one sound, so it splits **a sound's voices**: this core works out every voice's modulation, hands the second half of the voices to core 1, renders the first half, waits, adds. Bit for bit the same sound whoever renders what (the host tests prove it for every preset, one core or two, a slow second core, a lost job, under ThreadSanitizer). Engines that may split: HYBRID, FMX, WAVE, ANALOG, FM6, VPS, TERRAIN, WSEQ, MACRO, STRINGS, TRIO, PHASE, DIGITAL, LOFI (0.8: and ACID, JUNO, VECTOR; the others stay on one core). MENU → SYS → **2ND CORE** ON / OFF; ABOUT says **2 CORES** or **1 CORE**. This is what should make 12 or 16 voices possible: measure with GLO → SYSTEM (CPU, LATE, PEAK).
- **UNDO and COMPARE on the FM-1** (EDIT → **UNDO**): every change of the sound becomes a step once it rests (a knob sweep is one step), a sound loaded too; KNOB 1 goes back (left) and forward (right) through up to 16 steps, the page lists them ("-1 CUT RES", "-2 MOOG BASS"); FMX's patch goes with them. KNOB 2 **CMP**: ORIG plays the sound as it was loaded, EDIT your edits again. HOME says **EDITED** when the sound differs from what was loaded, and loading another sound never loses your edits: UNDO brings them back.
- **RANDOM by section**: WHAT now also offers **ENV**, **MOD** (LFOs, matrix amounts), **FX** (and the INSERT's values) and **OPS**: on FMX, the operators themselves (musical ratios, the modulators' levels, envelopes, now and then a wave, the routing's amounts), as the opsix's randomizer.
- **Favourites**: PRESETS page, KNOB 4 right puts the sound at the top of the list (up to 16), left takes it out; kept with the FM-1's settings.
- **SLOOP 2.7's gifts**: **KBD HOLD** (ARP 2 → HOLD ON with the arp OFF: the notes go on sounding, the next chord replaces them; HOME shows HOLD), **15 arp modes** (REPEAT, DNUP, UP+8, CONV, DIVG, PINKY, THUMB, WALK, CHORD after UP DN UPDN RND ORD), **ARP SWG** works stopped too (#52), a sound loaded while the arp runs keeps the arp and its notes, **CC 74** sweeps the engine's own cutoff or brightness, **REC QUANT OFF** (KNOB 4 of the REC screen: your timing kept as nudges), overdub over held notes, **knob acceleration** that grows with the speed of the turn (MENU → SCREEN → KNOB ACCEL), **LEVEL and PAN glide** (no zipper), user samples that **loop while held** (LOOP, LOOP+TAIL), **USB RATE** (AUTO, 44.1, 48 kHz: MENU → AUDIO), **MIDI CLOCK OUT** on USB (MENU → MIDI), the crash screen with the stack, 10 s.
- **The web editor**: a **Sound tools** card: **Undo / Redo** (Ctrl+Z, Ctrl+Shift+Z), **Compare with loaded**, **Store A / Store B / Toggle A / B**, a **randomizer by section** with an amount, **what changed since loaded** (a table), and the **envelope drawn** (ENV, and ENV 2 dashed). The Samples page sets each file's **loop** (ONE SHOT, LOOP, LOOP+TAIL with its points on zero crossings, a WAV's own loop read from its smpl chunk). The editor finds the FM-1 under any of its port names (a port kept from another firmware, e.g. "X0X FM-1").

## 0.6: Two parts, an insert per sound, FMX and wave sequencing

- **MULTI (bi-timbral)**: EDIT → LAYER → MODE has a fourth choice, **MULTI**: the layer's sound becomes a part of its own, on its own MIDI channel (**CH**, on the knob SPLIT has in the other modes; 2 by default), with its own pitch bend, mod wheel, pressure and sustain pedal; every other channel, the keys, the sequencer and the arpeggiator play the main sound. The voices are shared (8, or 12 / 16 with `NVOICE=12 ./build.sh` / `16`). LAYER and SPLIT as before.
- **An INSERT effect per sound** (FX → INSERT, INSERT 2), SLOOP 2.6's: TYPE OFF, SOFT, HARD, FOLD, FUZZ (DRIVE TONE LEVEL), CRUSH (BITS RATE LPF), PHASR, FLANG, CHOR (RATE DEPTH FDBK), and MIX. After the sound's drive, before its filter and the sends; the main sound and the layer each their own; kept with the sound (presets, user presets, projects). OFF or MIX 0: the sound bit for bit as before. A SLOOP 2.6 sound or project brings its INSERT along.
- **FMX**, a six-operator engine after the Korg opsix: each operator its own **wave** (SINE TRI SAW SQR HALF ABS QUART PULSE SIN8 NOISE, the bright ones band-limited) and its own **mode**: **PM** (the DX7's "FM"), **FM** (true, linear, through-zero frequency modulation) or **RING**; a ratio (x0.5 .. x31, FINE) or a fixed frequency; level, ADSR, velocity, key scaling, detune. **Any routing**: any operator into any other, each connection its own amount, an operator into itself its feedback, any operator to the output. 40 templates (ALG: the DX7's 32, then CASCADE, 2 STACKS, STAR, 2 x 2>1, RING 3, LOOP, Y, 1 > 5) to start from; change any connection after. A pitch envelope (PEG). EDIT 1 / 2: PTCH ALG MOD FB / TIME DTN VEL KTRK (macros on the patch); on FMX six more EDIT pages edit the patch itself: **OP** (OP WAVE MODE RATIO), **OP 2** (FINE LEVEL VEL KSC), **OP ENV**, **ROUTE** (TO FROM AMT OUT, with the routing drawn as a grid), **FMX** (DTN FIX PEG PTIM) and **STORE** (into the bank, B1..B27, the song stopped). The bank is FM6's: a slot holds an FMX patch or a DX7 voice, and FMX plays a DX7 voice converted. In the editor: the whole patch, the routing drawn, templates, LIVE, STORE, files (`.tugboat-fmx.json`). 16 sounds. A voice costs about what a HYBRID voice does.
- **WSEQ**, wave sequencing after the Korg Wavestation: each note plays a sequence of steps, each its own wave, pitch and level, at the song's tempo, the next one fading in over the end of the one before. SEQ (16 sequences: STEPS RHYTHM SWEEP FIFTHS MINOR MAJOR OCTAVE GATE BELLS 8BIT MORPH VOX NOISY DUB DORIAN PING), RATE (1/32 .. a bar), XFADE, LOOP (FWD BACK PING ONCE), START, PITCH (how wide the steps' intervals: 0 none, 127 twice), CUT, RES. 16 sounds; light (a third of HYBRID).
- **360 sounds, 21 engines.** The web editor knows the new pages (INSERT, and FMX's patch).

## 0.5.1: An audio timing readout (the crackle hunt)

GLO > SYSTEM, the CPU column now turns every 1.5 s: **CPU** (or the USB status), **LATE** (audio buffers rendered too late since power-on: each one a click) and **PEAK** (the slowest buffer of the last few seconds, % of the time it has; over 100 means late). If you hear crackles, note whether LATE climbs while they happen.

## 0.5: Two more engines, VPS and TERRAIN

Both suggested in the Felucca discussions ([#145](https://github.com/hugelton/Felucca/discussions/145), [#146](https://github.com/hugelton/Felucca/discussions/146)) as light ways to sounds no oscillator makes; both cost about what ANALOG costs (a third of HYBRID).

- **VPS**, vector phaseshaping (after Kleimola, Lazzarini, Timoney and Välimäki, DAFx 2011): a sine read through a bent phase. The bend is one point, **D** (where in the period) and **V** (how many cycles by then). V under 1: phase-distorted waves, CZ style; V above 1: V cycles squeezed into the first part of the period, a formant at V × the note, as a hard sync or a vowel sweep. Whole cycles only (V between two integers crossfades them): no spike, no aliasing. **VENV** sweeps V with the envelope at each note, **OSC2** adds a second one with D mirrored and detuned (**DTN**), **SUB** a sine an octave down, then CUT and RES. SHAPE modulation (LFO, envelope, wheel, matrix) moves D. EDIT: D V VENV OSC2 / CUT RES DTN SUB. 10 sounds.
- **TERRAIN**, wave terrain synthesis, lite: an orbit circles over a surface and the surface's height under it is the sound. One turn is one period, so it is pitched; where the orbit lies (**X**, **Y**) and how wide it is (**RAD**) choose the harmonics; **ORB** squeezes it flat or turns it into a figure eight; **DRIFT** moves it slowly, each note its own way, for timbres that keep evolving. Eight surfaces of 32 × 32 (**TERR**: WAVES, RIPPLE, CRYSTAL, BUMPS, SADDLE, FOLDS, TWIST, CHAOS), periodic in both directions and band-limited; the orbit narrows on high notes. EDIT: TERR RAD X Y / ORB DRIFT CUT RES. 10 sounds.
- **328 sounds, 19 engines.** Every EDIT value of both is a matrix destination (X and Y moved by LFO 2 or the keys, say).

## 0.4.1: SLOOP 2.6's fixes, and living next to SLOOP 2.6

- **A cleaner output**: the master limiter looks one block (0.7 ms) ahead, so a loud attack is already turned down when it comes instead of its first samples going through the output's soft tugboat (a crackle with MASTER up, in headphones most); a held loud bass keeps one gain (no whistle). After SLOOP 2.6.
- **No click when a filter starts to close**: the sound's FILTER and the master FILT start their low-pass where the signal is (it started from silence under the sound: a crack).
- **FM6**: a sound changed under held notes fades them out with their own patch; the new patch comes after (they took it at once: a click).
- **Arpeggiator** (#191, after Felucca 1.5): a latched arp follows TRN, ROOT, SCALE and QNT changed after its keys were pressed.
- **A project load or NEW** puts the pitch wheel back to the middle, the pressure to 0 and the sustain pedal up (its notes let go); MPE's per-note bends too.
- **Web editor**: a value set again (the same value on another sound, or after a knob moved it on the FM-1) is sent again (it was skipped for good); a sound file from another version loads by layout; a backup with projects newer than the firmware reads stops before writing anything.
- **Installer**: an FM-1 running SLOOP is found (going from SLOOP to TUGBOAT no longer stops at *FM-1 not found*); when none is, the message lists the MIDI ports it saw.
- **Going between SLOOP 2.6 and TUGBOAT on the same FM-1**: TUGBOAT reads SLOOP 2.6's projects (they were shown as empty slots, and saving there wrote over them); it keeps SLOOP 2.6's MIDI settings and MIDI LEARN in the settings, and SLOOP's SYN kits; its MPE setting no longer sits where SLOOP 2.6 keeps GLO > SYSTEM > IN. User presets are one bank again for both (192-byte records: 0.4's first build made them 232, which SLOOP read as empty; they are converted at power-on): the matrix, LFO 2 and ENV 2 ride in the record's spare values, SLOOP sees the sound as it is. A project keeps LFO 2, ENV 2 and the matrix in track 3's free lock slots, which SLOOP passes over (0.4's first build put them in tracks 3 and 4's own values; still read).

## 0.4: A modulation matrix on every engine, and MPE

- **MATRIX** (LFO → MATRIX), on every engine: six slots, each a **SOURCE** → **DESTINATION** × **AMOUNT** (±). SLOT chooses the slot the other three knobs edit; the screen lists all six. Sources: **LFO1**, **LFO2**, **ENV1** (the amplitude envelope), **ENV2**, **VEL**, **KEY** (the note, around C4), **MW**, **AT** (channel or polyphonic), **RAND** (a new random value at each note), **SLIDE** (MPE). Destinations: **PITCH** (up to ±24 semitones, finer near 0), **CUT**, **SHAPE**, **AMP**, **PAN**, **LFO2** (its rate), and any of the engine's eight EDIT values by name (ANALOG's CUT, WAVE's POS, FM6's ratios...), per note. A slot at 0 costs nothing and changes nothing, bit for bit.
- **LFO 2** (LFO → LFO 2): RATE, WAVE (SIN TRI SAW SQR S&H), MODE: **FREE** (one for the sound) or **KEY** (each note its own, restarted at the note).
- **ENV 2** (ENV → ENV 2): a second ADSR, for the matrix.
- **MPE** (HOME held → SYSTEM → MPE): OFF, or the member channels' bend range (48 ST, the MPE standard, or 2, 12, 24, 96). For Expressive E Osmose, ROLI, LinnStrument, Sensel and the rest: channel 1 is the master channel (the bend, wheel and pedal of every note), channels 2 to 16 each carry one note with **its own pitch bend**, **its own pressure** (the AT source and MOD AT>) and **its own slide** (CC 74: the SLIDE source; with no slot using it, it opens the note's filter).
- **Kept with the sound**: projects keep LFO 2, ENV 2 and the matrix of both sounds (the layer too) in room the synth never used (0.4.1: track 3's free lock slots); a project keeps its size, older ones load with the matrix empty. User presets keep them too (0.4.1: in the record SLOOP reads). RANDOM ALL also moves LFO 2, ENV 2 and the amounts of the slots in use; MORPH moves every one of them.

## 0.3: Playing it like a big synth

- **Master EQ and compressor**: FX → **EQ+COMP**: LOW (a shelf at 150 Hz), MID (a peak at 1 kHz), HIGH (a shelf at 5 kHz), each ±12 dB (MID ±10) in 1 dB steps, and **COMP**, a stereo bus compressor (the "glue": one knob lowers the threshold from -6 to -30 dB and raises the ratio from 2:1 to 4:1, with automatic make-up gain). Flat and at 0 they are bypassed, bit for bit; every change glides, no click.
- **Layer and split**: EDIT → **LAYER**: MODE (OFF / LAYER / SPLIT), SOUND (any of the 308 sounds or your presets as the second sound), SPLIT (the split note: the layer below, the main sound from it up), LEVEL; **LAYER 2**: OCT (the layer -2..+2 octaves), PAN, FILT and **SWAP** (the two sounds trade places: every page then edits the other one; SWAP again to go back). Keys, MIDI, the sequencer and the arpeggiator all play both; a note always ends where it started.
- **Poly unison on every engine**: EDIT → VOICE: **UNI2** and **UNI4** stack 2 or 4 detuned voices on each note (DTUNE on VOICE 2), in POLY. (UNI is still the 8-voice mono stack.)
- **Morph and randomizer**: EDIT → **MORPH**: SET A, SET B, then MORPH moves the whole sound between them (every continuous value; the switches change half way; MIDI CC 20). EDIT → **RANDOM**: AMT, WHAT (EDIT: the engine's 8 values, +ENV: and the envelopes, ALL: and the LFO and the sends), RAND, and BACK to undo.
- **Modulation**: LFO → **MOD**: VEL>F (velocity to the cutoff, ±), MW> and AT> (the mod wheel and aftertouch, channel or polyphonic) to VIB (a 5.5 Hz vibrato), CUT, SHP (the engine's shape), WAH (the sound's LFO on the cutoff) or TREM. Every engine (HYBRID keeps its own matrix).
- **Smooth sound changes**: a preset, an engine, a user preset, SWAP, RAND or BACK changed under ringing notes fades them out over 6 ms with their own values (no click); notes played meanwhile wait for the new sound.
- **WAVE loads 6x faster**: a table's band-limited copies come from an inverse FFT instead of additive sums (the same samples within 2 steps of 32767), four frames per pass of the main loop: a new table is ready in four passes.
- **No full-screen visualiser** (its code and 5.5 KB of RAM go to the synth); HOME keeps its scope.
- **308 sounds**: 99 new ones across every engine (Juno, OB, Taurus, Prophet, DX, CZ, SID, B3, bowed and plucked models, 303s, string machines, chords, swarms, speech...), each level-matched through the synth's own output chain.

## 0.2: The sound

- **MOOG ladder**: a 24 dB four-pole ladder with zero-delay feedback (after Vadim Zavalishin) and a tanh at its input: it drives warm, its resonance saturates softly, and it self-oscillates on pitch. A filter type in HYBRID; on ANALOG, FX → FILTER → **MODL** chooses SVF (12 dB) or MOOG (24 dB).
- **Soft resonance**: HYBRID's state-variable filters saturate softly instead of clipping.
- **Anti-aliasing**: triangles are band-limited (polyBLAMP), the hard sync gets a BLEP at each reset, and FM, sine feedback and the wavefolder are held below 20 kHz on high notes. Measured by `tests/alias_test.c`: folded partials stay under -40 dB (triangles -62 dB, the folder -66 dB), against -7 dB before for a full fold.
- **Plate reverb** (after Jon Dattorro): FX → REVERB has TYPE (ROOM / PLATE), SIZE, DAMP and PRE (pre-delay, ms). The chorus moved to its own CHORUS page.
- **WAVE, wavetables**: 16 tables of 16 frames (classic shapes, PWM, sync, FM, fold, formants, PPG-style sweeps, organ, chip, comb...), POS morphs through them (the envelope and the LFO move it through ENV DEST / LFO DEST SHP), DTN adds a second oscillator, SUB a sine an octave down, then ANALOG's filter (SVF or MOOG) and drive. The tables are stored as spectra and band-limited per octave in RAM, read with a cubic: aliasing stays below -60 dBFS at 2.4 kHz (`tests/wave_test.c`). Your own tables (a Serum-style WAV) go to a user slot from the editor's Wavetables tab; TABL = USR1..USR4 plays them.
- **ACID**: a 303-style bass line engine, one voice. Saw or square (45 %) into the ladder, a one-pole high-pass and DIST. The filter envelope (ENV, DEC), the **accent** (a note at velocity 120 and up, the sequencer's ACCENT steps: louder, the envelope shorter and deeper) and its **sweep** (SWP: a run of accents charges a capacitor that pushes the cutoff further up, the squelch), and **slides**: a SLIDE step, or legato with GLIDE in TIME mode, glides without restarting the envelopes. EDIT: WAVE CUT RES ENV / DEC ACC DIST SWP.
- **STRINGS**: a 1970s string machine (Solina, ARP, Elka). Divide-down registers 16', 8' and 4' locked on one phase, saw towards square (SHP), three ensemble lines moved by a slow sweep (~0.6 Hz) and a fast shimmer (~6 Hz) 120 degrees apart (ENS, RATE), a key-tracked 12 dB low-pass. EDIT: 16' 8' 4' ENS / CUT RATE SHP RES.
- **MACRO**: four macro-oscillator models in the spirit of Mutable Instruments Plaits (the ideas, not the code), on three knobs HARM, TIMB, MORPH: **CHORD** (OCT 5TH SUS4 m m7 m9 m11 6/9 M9 M7 M, inversions, saw to square), **SWARM** (eight oscillators spread up to a semitone, each drifting), **ADDTV** (harmonics 1..16 under a moving bump, odd to even, nothing above 0.45 FS), **SPEECH** (a glottal source through three formants gliding along a word: AI AU OI UA WOW YEAH AEIOU MAMA, held or spoken). Then a low-pass and a **low-pass gate** (DEC, LPG). EDIT: MODL HARM TIMB MRPH / CUT RES DEC LPG.
- **No built-in samples**: 300 KB of flash go to synthesis. SAMPLE and GRAIN play your own samples (the editor's Samples tab, four slots). 209 factory sounds in 0.2 (308 in 0.3): five new ones on the ladder (MOOG BASS, MOOG LEAD, LADDER PAD, MINI BASS, MINI LEAD), sixteen on WAVE, eight on ACID, eight on STRINGS, twelve on MACRO. 17 engines.
