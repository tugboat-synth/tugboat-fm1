# assets/controllers/<id>.json

Lengths in mm, seen from above, `0, 0` at the back left corner of the body, `y` towards the player. `x`, `y` are centres, `w`, `h` sizes;
in `zones` they are the upper left corner.

```jsonc
{
  "id": "mpkmini3", "name": "Akai MPK mini mk3", "short": "MPK mini", "maker": "Akai Professional", "year": 2020,
  "ports": ["MPK mini 3"],              // USB MIDI port names, as the computer shows them
  "not": ["MPK mini Plus"],             // names that contain ours but are another model
  "body": {
    "w": 318, "d": 181, "h": 44, "back": 44, "front": 25,      // back, front: how high it is there
    "corner": 6, "color": "#1b1b1e", "cheeks": null,           // cheeks: {"w": 11, "material": "wood"}
    "panel": 95,                                               // how deep the panel is: the keys begin here
    "zones": [{ "x": 0, "y": 0, "w": 0, "h": 0, "color": "#0b0b0d", "gloss": 1 }]
  },
  "make": { "font": "helvetica", "wheel": "smooth" },          // what it is made of, see below
  "keys": { "n": 25, "low": 48, "x": 14, "y": 96, "w": 290, "h": 80, "size": "mini", "black": { "w": 7.5, "h": 50 }, "at": null },
                                        // low: the lowest note as it comes; x, w: from the first white key's left to the last one's right;
                                        // at: null, "channel" or "poly"
  "controls": [
    { "id": "pad1", "k": "pad", "x": 0, "y": 0, "w": 30, "h": 30, "r": 2, "light": "rgb", "at": "poly", "send": { "note": 36, "ch": 10 }, "sendB": { "note": 52, "ch": 10 } },
    { "id": "k1", "k": "knob", "x": 0, "y": 0, "d": 16, "hgt": 14, "cap": "round|fluted|flat", "sides": 0, "endless": true, "touch": false,
      "send": { "cc": 70, "ch": 1, "mode": "abs|twos|offset64" }, "touchSend": null },
    { "id": "f1", "k": "fader", "x": 0, "y": 0, "w": 15, "h": 10, "travel": 45, "touch": false, "send": { "cc": 73, "ch": 1, "mode": "abs" } },
    { "id": "main", "k": "jog", "x": 0, "y": 0, "d": 24, "push": true, "send": { "cc": 28, "mode": "offset64" }, "pushSend": { "cc": 118 } },
    { "id": "bend", "k": "wheel", "x": 0, "y": 0, "w": 15, "h": 55, "spring": true, "send": { "bend": 1, "ch": 1 } },
    { "id": "mod", "k": "strip|wheel", "x": 0, "y": 0, "w": 10, "h": 50, "spring": false, "send": { "cc": 1, "ch": 1 } },
    { "id": "joy", "k": "stick", "x": 0, "y": 0, "d": 20, "send": { "x": "bend", "up": { "cc": 1 }, "down": { "cc": 2 } } },
    { "id": "play", "k": "button", "x": 0, "y": 0, "w": 14, "h": 8, "r": 1, "label": "", "sign": "play", "light": "white|red|green|rgb|", "job": "play",
      "send": { "cc": 118, "ch": 1 }, "shift": "what it is with shift" },
    { "id": "lcd", "k": "screen", "x": 0, "y": 0, "w": 30, "h": 16, "px": [128, 64], "kind": "oled|lcd|tft|segment", "color": "#ffffff" }
  ],
  "prints": [ { "t": "PROG SELECT", "x": 0, "y": 0, "size": 2.2, "font": "condensed", "color": "#e9e9ee", "align": "center" }, { "logo": "maker|model", "x": 0, "y": 0, "w": 40 } ],
  "back": [ { "t": "MIDI OUT", "k": "din|trs|usb|jack|power|switch|lock", "x": 0, "d": 14 } ],   // x from the left as seen from behind
  "rear": [ { "logo": "maker|model|sign|novation", "x": 0, "w": 60 } ],                        // what is printed there; x < 0: from the right
  "jacks": { "sustain": { "cc": 64 }, "expression": null, "aux": null },
  "midiOut": "din|trsA|trsB|null", "alone": "how it is powered without a computer",
  "lights": { "how": "short text: messages to light pads and buttons, or null", "source": 3 },
  "screen": { "how": "messages to write on the screen, or null", "source": 3 },
  "how": "one short line for the page: which program or mode to choose on it; leave out when there is nothing to do",
  "mode": { "enter": [], "leave": [], "says": "how to put it there by hand" },
  "programs": { "how": "read, write, backup, or null", "slots": 8, "source": 3 },
  "sources": [ { "n": 1, "url": "", "what": "Manual v1.2, p. 14: factory MIDI map", "licence": "" } ],
  "open": [ "what is not known, or where sources disagree" ],
  "tried": false
}
```

`send` leaves out what it does not know; the reason goes into `open`. `job`: one of play, stop, rec, loop, back, fwd, tap, metro, undo, redo, save,
quantize, prev, next, bank, bank-, oct+, oct-, tr+, tr-, shift, or left out when the keyboard keeps it to itself. `sign`: stop, play, rec, loop, back,
fwd, metro, up, down, left, right. Sizes of one family share a file with `"sizes"`: { "49": { overrides }, "61": {}, "88": { overrides } }, each
override replacing whole keys of the file and `controls` by `id`. An empty one is the size the file itself describes.

`tools/check_controllers.py` also packs what the page needs (its `KEEP`): sources, `open`, `lights` and `screen` texts stay in the repository. A control with
both `send` and `sendB` is on two banks. The black keys, caps, wheels and faders are drawn from these numbers; a look of its own (another finish) is `look`.

The name of what a knob or fader does is printed under or over it, where there is a word already or room. Where neither fits, say the place:
`"name": {"x", "y", "w", "h"}` in the control (upper left corner, mm); the words printed there give way to it.

## What it is made of

`make` holds for all finishes; a finish in `body.finishes` (`{"white": {"panel", "body", ...}}`) overrides any of it.

| Field | Says |
| --- | --- |
| `font`, `weight`, `legend`, `align` | the caps' lettering: condensed, helvetica or humanist; its weight; its height in mm; `"left"` |
| `caps`, `cap` | `black` (default), `rim` (black in a frosted, lit frame), `milk` (white and lit all over), `joined` (neighbours are one part); their colour. A button's own `cap`, `color` wins |
| `trim`, `gap` | a cap smaller than measured with its well; the well around it (units of 0.25 mm) |
| `pads`, `rim`, `pad` | the rubber's colour; the frosted frame's width in mm; `{"h": higher, "flush": true}` |
| `padMark` | what is printed on a pad itself: its label or sign, or `"pre": "PAD "`; `x`, `y`, `size` in mm, `lit` |
| `knobs`, `main`, `ribs`, `dish`, `jog` | their colour; the main knob's; ribs around a round one; a hollow top; the sides under a metal cap |
| `wheel`, `wheelColor`, `wheelSpec` | `ribbed`, `fine`, `smooth`, or `notch` (fine ribs, a smooth hollow for the finger); its colour; more gloss |
| `signs` | how big a cap's sign is against the usual: `{"loop": 0.6}` |
| `strip` | `lip`: a touch strip that ends in a light bevel |
| `fader`, `faders`, `line`, `scale` | `saddle` or `ridge`; colour; the line's colour or `none`; the colour of the marks beside the slot |
| `black` | the black keys, when they are not glossy black: `{"col", "rough", "spec"}` |
| `wood`, `gloss`, `hair`, `loop`, `cross` | the ends' wood; a glossier body; thin lines; the maker's loop sign (`loopa`, `loopn`); `daw*` arrows cut as a cross |

`body` also takes `outline` (corners, rounded when drawn), `edge` (a coloured edge around parts), `dots` (`[x, y, w, h]`: dots pressed in), `backPanel`
(`{"x", "w", "color"}`). `keys.color`: keys that are ivory. A print takes `sign`, `faint` (hardly there), `line`, `frame`, `width`; a button `bare` (its name is
printed beside it) and `bar` (a lit bar instead of a name).
