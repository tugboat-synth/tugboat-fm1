---
name: controller
description: Add a MIDI keyboard or pad controller to Tugboat (Akai, Arturia, Novation ...) or improve one - research from photos and manuals, layout and MIDI map as data, 3D picture, touch and lights, tests. Use when asked to support, add, draw, map or check a controller, another size of one, or its pads, knobs, faders, screen or pedals.
---

# A keyboard or pad controller

One file a model, `assets/controllers/<id>.json` ([format](format.md)): what it looks like, what it sends, where each fact comes from. The
editor draws the 3D picture and maps the controls from it. What the controls *do*, synth by synth, is `assets/controls.json`, shared by all.

## 1. Research, before any drawing

Every number has a source. What two sources disagree on, or nobody says, goes into `open`: never fill a gap with a guess.

1. **Which one exactly.** Maker's product page: full name, generation, sizes, colours. Look-alikes it must not be mistaken for (KeyLab / KeyLab
   Essential, MPK mini mk3 / Plus / IV). Its USB product and port names on macOS and Windows: DAW scripts, forum posts, Linux `snd-usb` lists.
2. **Papers.** The maker's manual (every page on hardware, MIDI, factory programs), data sheet (size in mm, weight, keys, jacks), quick start,
   DAW integration guide, programmer's guide, firmware notes. Read them, do not rely on a shop's summary.
3. **Pictures from every angle**: straight from above (the one to measure), three-quarter, each side, front edge, back, a close-up of the pads,
   knobs, screen and buttons, one switched on in the dark (which parts light, what colours). Look for a photo, not a rendering, to check it.
4. **What it sends** out of the box, control by control: channel, message, value kind (0..127, two's complement, offset 64), what a touch sends,
   what a button sends when let go, which program or bank that is, what shift does. Best sources in this order: the maker's document, DAW
   scripts and open source drivers, someone's MIDI log.
5. **What it understands**: pad and button lights, screen text and pictures, motor or ring positions, how to enter and leave that mode, program
   dump and write. Who worked it out, under which licence.
6. **What is special**: touch-sensitive knobs or faders, aftertouch (keys? pads? each or all), pedals (switch, continuous, which CC), strips,
   joystick axes, arpeggiator and scale modes that stay inside, whether it runs without a computer and has a MIDI OUT (5-pin or 3.5 mm, A or B).

## 2. Measure

- Use the photo from above. Correct tilt and perspective first (four corners of the body to a rectangle of its size in mm).
- Measure centres and sizes in pixels, then mm by the body's width. Check: 7 white keys of a full-size octave are 164 mm; the depth by the same
  scale agrees with the data sheet within 1 %; rows and columns are straight and evenly spaced.
- Lay the layout over the photo and look at it. Nothing may be off by more than 1 mm.
- Note colours and materials as they are: which parts are painted, rubber, metal, wood, translucent; how caps are shaped (sides, dome, line).
- Lettering: which words, where, how tall, the nearest typeface. Names and logos are drawn after photos as paths.

## 3. Write the file

Follow [format.md](format.md). `python3 tools/check_controllers.py` checks it (overlaps, outside the body, ids, notes, missing sources).

## 4. The picture

`web/kbd_model.js` builds it from the file. Rules the user set:

- The colours it really has, also the accents: which buttons light in which colour, which words are red. Real wood stays wood. Finishes it is sold in are a choice.
- Its own look: its fonts, its logo, its pad and knob shapes. Knob names in the maker's print, never as stickers.
- **It must match the real one**: every material, colour, translucent part, word and logo. Section 5 says how that is checked; a model is not done before it.
- Pads light in the theme's first and second colour. No numbers of ours on the pads, no kit bar above.
- Everything on the picture works with the mouse and touch: keys, pads (press in: pressure), wheels, stick, strips, knobs, faders, buttons, screen.
  Hovering over a knob or fader that feels a finger is the finger on it: its screen shows the name and value.

## 5. Match it with the photos (required, for every model, size and finish)

Render the model from straight above, 2000 px wide, and put it under the photo cropped to the body, at the same mm scale. Go through both, region by
region, then again from an angle and from behind. Write the differences down, fix them all, render again. Done is when the list is empty.

- **Materials.** What each part is made of: rubber, satin or glossy plastic, paint, spun or painted metal, wood, felt, glass. A highlight as wide as in the photo;
  ribs, scallops, flat faces, hollows and domes as they are; a knob from the side, not only from above.
- **Light going in (subsurface).** Silicone pads, frosted rims and lit caps let light in: soft edges, a pale bright middle, deeper colour at the walls. Look at a
  photo with its lights on and one with them off. Hard plastic and paint do not do this.
- **Colours.** Sample the photo (panel, caps, pads, knobs, keys, wheels, ends, prints) and the render at the same places: within about 8 of 255 a channel. The
  photo's own light varies: use several, and the maker's. Every finish has its own caps, knobs, faders and ends. The page shows the model tilted, where light
  panels look lighter: judge the tones there as well.
- **Lettering.** Every word that is there and none that is not; typeface, weight, height within 0.2 mm, place, line breaks, boxes, lines that stop at a word, brackets,
  arrows, signs in the maker's own shape. White words on black are nearly white, not grey.
- **Logos.** Zoom in on both, side by side: thickness of the strokes, inline and outline, spacing, slant, width. Also on the back.
- **Shapes.** Outline of the body, its edges, gaps around buttons, which buttons are one part, strips, wells, wheel's hollow, fader caps, the gap over the keys.
- **Ours on theirs.** Names of knobs and faders in the maker's typeface and size, not under a knob or a cap at either end of its travel.

A difference is fixed in the file (`make`, `finishes`, `prints`, `rear`), never with the model's id in the code. What stays different goes into `open`.

## 6. What it does

- Keys, pads on the drum channel, sustain and expression work with no setup. Transport is the looper. Previous and next change the sound.
- The first four knobs are HOME's. Nine faders are the organ's drawbars. All of it through `assets/controls.json`, no exceptions in code.
- No sound level on a controller's knob. OCT buttons are the keyboard's own.
- Writing programs or settings into someone's keyboard: only after a backup and a yes. Say what will change.

## 7. Check

- `python3 tools/check_controllers.py`, `node web/test_web.mjs`. Then in the page: send every message of the file through `kbOf` and see that it is that control;
  ask `ct.m3.at(x, y)` all over the picture and see that every control and key is found, in every size.
- With the simulator on, hover, drag and scroll each control with a real mouse: its name and value must show, and nothing on the page may move.
- Its screen: find which display it has (type, pixels, size in mm). Same proportions, its own kind of lettering at the size it has there, smooth, never stretched.
- Section 5 again, on the finished page; and the picture at 1440 and 390 wide, dark; press, turn and hover everything.
- Say in `docs/controllers.md` whether a real one was tried. A simulated one is not a real one.
- Photos, manuals and dumps stay out of the repository: only numbers and facts go in. Names and logos are their owners' trademarks: say so.
