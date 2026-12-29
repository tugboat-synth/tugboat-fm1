/* SPDX-License-Identifier: GPL-3.0-only */
/* The FM-1 in 3D: put into the overview (web/site/index.html) and the editor's demo (web/editor.html) by web/make_site.py,
 * at their FM1-MODEL marks. It needs the page's SEA (the logo's sea). */
/* ---- what each control does (from the firmware: panel.c, ui_input.c, params.c) ---- */
const CONTROLS = {
  MASTER:    { turn: "Volume." },
  SELECT:    { turn: "Next or previous page. In the sound list, it changes how sounds are grouped. Hold a button and turn it to set the tempo." },
  ALGORITHM: { turn: "Next synth or group of sounds. On an effect page, it chooses the effect." },
  PRESETS:   { turn: "Next sound." },
  "KNOB 1":  { turn: "Changes the first setting on the screen." },
  "KNOB 2":  { turn: "Changes the second setting on the screen." },
  "KNOB 3":  { turn: "Changes the third setting on the screen." },
  "KNOB 4":  { turn: "Changes the fourth setting on the screen." },
  FX:   { tap: "Effects.", hold: "Shows its pages on the keys." },
  SEL:  { tap: "Scales and chords.", hold: "Press a key to choose the root note." },
  ENV:  { tap: "Envelopes.", hold: "Shows its pages on the keys." },
  LFO:  { tap: "LFOs and modulation.", hold: "Shows its pages on the keys." },
  EDIT: { tap: "Synth settings, voices, macros and layer.",
          hold: "Shows its pages on the keys. Press OCT− to undo or OCT+ to redo." },
  GLO:  { tap: "Tempo, tuning, MIDI and other settings.", hold: "Shows its pages on the keys. Tap key 12 to set the tempo." },
  HOME: { tap: "Main screen.", hold: "Shows its groups on the keys. Turn a knob to put the value you turned last on it." },
  SAVE: { tap: "Find and save sounds.", hold: "Shows your 16 favourites on the keys." },
  ARP:  { tap: "Arpeggiator.", hold: "Choose a mode with the keys." },
  SEQ:  { tap: "Looper.", hold: "Press OCT− to remove the last layer or OCT+ to bring it back." },
  "PLAY/STOP": { tap: "Start or stop the loop." },
  REC:  { tap: "Record a loop. Press again to start looping, and once more to add a layer.", hold: "Clears the loop." },
  "OCT−": { tap: "Moves the keys down an octave. Press both OCT buttons to reset." },
  "OCT+": { tap: "Moves the keys up an octave." },
  KEYS: { tap: "Play notes. While you hold a button, the keys are shortcuts." },
};
/* M-VAVE's logo as printed on the FM-1's back (assets/brand/third-party/m-vave.svg, put here by tools/gen_brand.py) */
const MVAVE = /*MVAVE*/{ box: "0 0 1051 221", d: "M1051.0 219.5 L1049.5 221.0 L944.5 221.0 L929.5 219.0 L911.5 212.0 L902.0 203.5 L895.0 190.5 L892.0 177.5 L892.0 42.5 L895.0 30.5 L903.0 16.5 L913.5 7.0 L930.5 1.0 L1039.5 1.0 L1051.0 1.5 L1050.5 33.0 L944.5 33.0 L935.5 36.0 L929.0 42.5 L928.0 45.5 L928.0 84.5 L953.5 85.0 L954.0 89.5 L946.0 117.5 L928.0 118.5 L928.0 176.5 L931.0 182.5 L939.5 188.0 L1049.5 188.0 L1051.0 189.5ZM728.0 219.5 L726.5 221.0 L692.0 220.5 L672.5 159.0 L603.5 159.0 L602.0 157.5 L610.0 130.5 L613.5 123.0 L662.0 122.5 L641.0 50.5 L636.0 41.5 L630.5 36.0 L625.5 34.0 L619.5 34.0 L610.0 39.5 L603.0 51.5 L553.0 218.5 L551.5 221.0 L544.5 221.0 L518.5 221.0 L517.0 219.5 L544.0 131.5 L567.0 50.5 L572.0 36.5 L584.0 16.5 L590.5 10.0 L599.5 4.0 L612.5 0.0 L631.5 0.0 L645.5 4.0 L652.5 8.0 L662.0 17.5 L668.0 26.5 L674.0 41.5 L687.0 87.5ZM213.0 220.5 L178.5 221.0 L177.0 219.5 L177.0 43.5 L174.5 42.0 L171.0 46.5 L144.0 173.5 L137.0 188.5 L125.5 200.0 L120.5 203.0 L110.5 206.0 L98.5 205.0 L85.5 199.0 L76.0 188.5 L72.0 180.5 L65.0 156.5 L44.0 52.5 L40.5 44.0 L37.5 44.0 L36.0 45.5 L36.0 219.5 L34.5 221.0 L0.0 220.5 L0.0 171.5 L0.0 33.5 L4.0 20.5 L14.5 8.0 L21.5 4.0 L28.5 2.0 L43.5 2.0 L56.5 7.0 L67.0 17.5 L70.0 23.5 L76.0 44.5 L100.0 165.5 L104.5 173.0 L108.5 173.0 L111.0 171.5 L113.0 166.5 L135.0 55.5 L142.0 27.5 L148.0 16.5 L159.5 6.0 L165.5 3.0 L174.5 1.0 L185.5 2.0 L198.5 8.0 L207.0 16.5 L210.0 21.5 L213.0 31.5ZM884.0 2.5 L832.0 187.5 L825.0 200.5 L814.5 211.0 L803.5 217.0 L790.5 220.0 L773.5 219.0 L762.5 215.0 L750.0 204.5 L742.0 192.5 L695.0 27.5 L688.5 2.0 L722.0 2.5 L767.0 163.5 L775.0 180.5 L782.5 187.0 L789.5 187.0 L798.0 180.5 L805.0 167.5 L851.0 2.5ZM560.0 4.5 L509.0 186.5 L500.0 202.5 L492.5 210.0 L482.5 216.0 L466.5 220.0 L450.5 219.0 L437.5 214.0 L424.0 201.5 L417.0 188.5 L371.0 25.5 L365.0 5.5 L365.5 2.0 L397.5 2.0 L399.0 3.5 L400.0 10.5 L445.0 167.5 L453.0 182.5 L459.5 188.0 L465.5 188.0 L474.0 181.5 L482.0 166.5 L527.0 3.5 L528.5 2.0 L559.5 2.0ZM363.0 97.5 L350.5 130.0 L244.5 130.0 L244.5 129.0 L256.5 96.0 L362.5 96.0ZM1051.0 116.5 L1049.5 118.0 L974.5 118.0 L974.0 113.5 L980.0 92.5 L980.0 89.5 L982.5 85.0 L1049.5 85.0 L1051.0 86.5Z" }/*MVAVE-END*/;
/* ---- the FM-1's layout, measured on M-VAVE's top-down photo (panel units: the body is 900 x 530) ---- */
const LAYOUT = {
  knobs: [["MASTER", 74, 79], ["SELECT", 170, 79], ["PRESETS", 74, 173], ["ALGORITHM", 170, 173],
          ["KNOB 1", 507, 79, "KNOB1"], ["KNOB 2", 608, 79, "KNOB2"], ["KNOB 3", 708, 79, "KNOB3"], ["KNOB 4", 810, 79, "KNOB4"]],
  knobR: 17, holeR: 21.5,
  bezel: [232, 34, 214, 213, 22], display: [262, 64, 155, 155],
  octMat: [50, 223, 142, 46, 12], btnMat: [480, 143, 361, 125, 20], keyMat: [32, 300, 836, 195, 34],
  // buttons: name, centre x, y, width, height, legend
  buttons: [["OCT−", 86.5, 245.5, 53, 31, "OCT-"], ["OCT+", 157, 245.5, 53, 31, "OCT+"],
            ...["FX", "SEL", "ENV", "LFO", "EDIT", "GLO"].map((n, i) => [n, 519 + i * 56.7, 177, 48, 46, n]),
            ...["HOME", "SAVE", "ARP", "SEQ", "PLAY/STOP", "REC"].map((n, i) => [n, 519 + i * 56.7, 234.5, 48, 46, n])],
  // keys: centre x, centre y, width, height, light bar top and length, label
  keys: [...[[94.5, "OP1"], [146, "OP2"], [197, "OP3"], [299.5, "OP4"], [349, "OP5"], [451, "OP6"], [501, "PIT"], [552, "GLO"],
             [653, "MONO"], [704, "POLY"]].map(([x, l]) => [x, 354.5, 40, 79, 333, 25, l]),
         [806, 354.5, 40, 79, 333, 45, ""],
         ...Array.from({ length: 16 }, (_, i) => [69 + i * 50.87, 441, 40, 80, 418, 47, ""])],
  keyn: [1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25, 0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26],   /* which key of the FM-1 each is: 0 = F3 */
  pocket: 3,                                    /* the groove around each key and button */
  dots: [[247, 399.5], [400, 399.5], [603, 399.5], [660, 206]],
};
/* the legend lettering: strokes on an 8-high grid, corners rounded (the FM-1's legends are a rounded, squared face) */
const FONT = (() => {
  const O = [[3, 0], [6, 0], [6, 8], [0, 8], [0, 0], [3, 0]], P = [[0, 8], [0, 0, 0], [6, 0], [6, 4], [0, 4, 0]];
  return {
    A: [6, [[[0, 8], [3, 0, 0], [6, 8]], [[1.1, 5], [4.9, 5]]]], B: [6, [[[0, 8], [0, 0, 0], [6, 0], [6, 4], [0, 4]], [[0, 4], [6, 4], [6, 8], [0, 8, 0], [0, 4]]]],
    C: [6, [[[6, 0], [0, 0], [0, 8], [6, 8]]]], D: [6, [[[0, 0, 0], [6, 0], [6, 8], [0, 8, 0], [0, 0]]]],
    E: [6, [[[6, 0], [0, 0], [0, 8], [6, 8]], [[0, 4], [4.6, 4]]]], F: [5.5, [[[5.5, 0], [0, 0, 0], [0, 8]], [[0, 4], [4.5, 4]]]],
    G: [6, [[[6, 0], [0, 0], [0, 8], [6, 8], [6, 4, 0], [3.4, 4]]]], H: [6, [[[0, 0], [0, 8]], [[6, 0], [6, 8]], [[0, 4], [6, 4]]]],
    I: [0, [[[0, 0], [0, 8]]]], K: [6, [[[0, 0], [0, 8]], [[6, 0], [0, 5]], [[2.2, 3.2], [6, 8]]]],
    L: [5.5, [[[0, 0], [0, 8, 0], [5.5, 8]]]], M: [7, [[[0, 8], [0, 0, 0], [3.5, 5, 0], [7, 0, 0], [7, 8]]]], N: [6, [[[0, 8], [0, 0, 0], [6, 8, 0], [6, 0]]]],
    O: [6, [O]], P: [6, [P]], Q: [6, [O, [[3.8, 6], [6.4, 8.6]]]], R: [6, [P, [[3.2, 4], [6, 8]]]],
    S: [6, [[[6, 0], [0, 0], [0, 4], [6, 4], [6, 8], [0, 8]]]], T: [6, [[[0, 0], [6, 0]], [[3, 0], [3, 8]]]],
    U: [6, [[[0, 0], [0, 8], [6, 8], [6, 0]]]], W: [8, [[[0, 0], [1.9, 8, 0], [4, 2, 0], [6.1, 8, 0], [8, 0]]]], Z: [6, [[[0, 0], [6, 0, 0], [0, 8, 0], [6, 8]]]],
    V: [6, [[[0, 0], [3, 8, 0], [6, 0]]]], X: [6, [[[0, 0], [6, 8]], [[6, 0], [0, 8]]]], Y: [6, [[[0, 0], [3, 4, 0], [6, 0]], [[3, 4], [3, 8]]]],
    5: [6, [[[6, 0], [0, 0, 0], [0, 4], [6, 4], [6, 8], [0, 8]]]], 6: [6, [[[6, 0], [0, 0], [0, 8], [6, 8], [6, 4], [0, 4]]]],
    1: [1.8, [[[0, 1.6], [1.8, 0, 0], [1.8, 8]]]], 2: [6, [[[0, 0], [6, 0], [6, 4], [0, 4], [0, 8, 0], [6, 8]]]],
    3: [6, [[[0, 0], [6, 0], [6, 8], [0, 8]], [[1.6, 4], [6, 4]]]], 4: [6, [[[4.6, 8], [4.6, 0, 0], [0, 5.5, 0], [6, 5.5]]]],
    "-": [4, [[[0, 4.2], [4, 4.2]]]], "+": [5, [[[0, 4.2], [5, 4.2]], [[2.5, 1.7], [2.5, 6.7]]]],
  };
})();
/* draw text in that lettering, centred on (cx, cy): cap height, stroke weight, corner radius, letter spacing; returns its width */
function strokeText(c, s, cx, cy, cap, wt, rad, track) {
  const k = cap / 8; let w = -track;
  for (const ch of s) w += (FONT[ch] ? FONT[ch][0] : 3) + track;
  c.save(); c.translate(cx - (w * k) / 2, cy - cap / 2); c.scale(k, k);
  c.lineWidth = wt / k; c.lineCap = rad ? "round" : "square"; c.lineJoin = rad ? "round" : "miter";
  let x = 0;
  for (const ch of s) {
    const g = FONT[ch];
    if (g) for (const st of g[1]) {
      c.beginPath();
      st.forEach((p, i) => {
        const X = x + p[0], Y = p[1];
        if (!i) c.moveTo(X, Y);
        else if (i === st.length - 1 || p[2] === 0) c.lineTo(X, Y);
        else c.arcTo(X, Y, x + st[i + 1][0], st[i + 1][1], rad);
      });
      c.stroke();
    }
    x += (g ? g[0] : 3) + track;
  }
  c.restore();
  return w * k;
}

/* ---- the FM-1 in 3D, drawn with WebGL. Every solid (body, mats, keys, buttons, knobs, feet) is a rounded outline
   swept up a profile: a quarter circle at the bottom edge, a straight wall, a quarter circle at the top edge, then a
   domed top, with smooth normals; the knob skirts are knurled. The print, the legends, the rubber mats with the groove
   around each key, the back edge and the side are painted into one texture. z is up from the panel, the body 94 thick.
   makeFM1(canvas, the page's logo, how many places show it) -> what the pages use, or null without WebGL 2. ---- */
/* dev: another device in the same light, instead of the FM-1 (web/kbd_model.js); paint: more print on the panel */
function makeFM1(cv, logo, sets = 1, dev = null, paint = null) {
const gl = cv.getContext("webgl2", { antialias: true, premultipliedAlpha: true, preserveDrawingBuffer: false });
if (!gl) return null;
const fx = { fade: [0, 0], plug: 0, glow: true };   /* fade: canvas pixels over which it gives way to the text; plug: the USB plug, 0..1 in */
const H = 94, S = 3, CS = 5, AW = 4096, AH = 4096;   /* S, CS: texture pixels per panel unit (panel and mats; legends) */
const KEYDIR = dev && dev.sun || [-.12, .74, .66], KEYLIGHT = KEYDIR.map((v) => v.toFixed(3)).join(", ");   /* where the key light stands */
const KH = 36, MAT = 1.2, KEY = 10, BTN = 9;     /* heights (photos): knob above the panel, the rubber mat, key and button above the mat */
const BODY = "#18191c", PRINT = "#ececf0", RUB = "#ffc618", INK = "#3a3a3e", SLOT = "#55555c";   /* dark grey print on the rubber, grey light windows */
const L = LAYOUT;

/* ---- the texture ---- */
const AT = document.createElement("canvas"); AT.width = AW; AT.height = AH;
const A = AT.getContext("2d");
const nr = (x, y, w, h) => [x / AW, y / AH, w / AW, h / AH];
const surface = (x, y, w, h, col) => { A.fillStyle = col; A.fillRect(x, y, w, h); };
const rrect = (c, x, y, w, h, r) => { c.beginPath(); c.roundRect(x, y, w, h, Math.min(r, w / 2, h / 2)); };
let R_PANEL, R_BTNMAT, R_OCTMAT, R_BACK, matTex;
if (!dev) {
// the panel: print, the holes the knobs sit in, the gap around each rubber mat
surface(0, 0, 900 * S, 530 * S, BODY);
A.save(); A.scale(S, S);
for (const [n, x, y, l] of L.knobs) {
  A.strokeStyle = PRINT; strokeText(A, l || n, x, y - 41, 9, 1.05, .5, 2.6);
}
for (const [x, y, w, h, r] of [L.octMat, L.btnMat, L.keyMat]) {
  rrect(A, x - 1.2, y - 1.2, w + 2.4, h + 2.4, r + 1.2); A.fillStyle = "#060607"; A.fill();
}
rrect(A, L.bezel[0] - .8, L.bezel[1] - .8, L.bezel[2] + 1.6, L.bezel[3] + 1.6, L.bezel[4] + .8); A.fillStyle = "#08080a"; A.fill();
if (paint) { A.strokeStyle = PRINT; paint(A); }
A.restore();
R_PANEL = nr(0, 0, 900 * S, 530 * S);
// the rubber mats: the pocket around each key and button, shadowed, and the small dots
matTex = (ox, oy, [mx, my, mw, mh]) => {
  surface(ox, oy, mw * S, mh * S, RUB);
  A.save(); A.beginPath(); A.rect(ox, oy, mw * S, mh * S); A.clip(); A.translate(ox, oy); A.scale(S, S); A.translate(-mx, -my);
  const pk = L.pocket;
  const pocket = (x, y, w, h, r) => {
    A.save(); A.filter = `blur(${1.8 * S}px)`; rrect(A, x - w / 2 - pk * .4, y - h / 2 - pk * .4, w + pk * .8, h + pk * .8, r + pk * .4);
    A.fillStyle = "#6b4d00"; A.globalAlpha = .5; A.fill(); A.restore();
  };
  for (const [n, x, y, w, h] of L.buttons) pocket(x, y, w, h, n.startsWith("OCT") ? 6 : 7);
  for (const [x, y, w, h] of L.keys) pocket(x, y, w, h, w / 2);
  A.fillStyle = INK;
  for (const [x, y] of L.dots) { A.beginPath(); A.arc(x, y, 1.9, 0, 7); A.fill(); }
  A.restore();
  return nr(ox, oy, mw * S, mh * S);
};
R_BTNMAT = matTex(2720, 0, L.btnMat); R_OCTMAT = matTex(2720, 400, L.octMat);
// the back edge, as seen from behind (u from the viewer's left, 792 x 62): M-VAVE's logo, the recessed connector panel
R_BACK = nr(0, 1600, 792 * S, 80 * S);   /* as tall as the back face (z -4 to -84): not stretched */
{
  surface(0, 1600, 792 * S, 80 * S, BODY);
  A.save(); A.translate(0, 1600); A.scale(S, S); A.translate(-54, 0);
  const m = MVAVE.box.split(" ").map(Number), sc = 150 / m[2];
  A.save(); A.translate(96, 40 - (m[3] * sc) / 2); A.scale(sc, sc); A.fillStyle = "#f4f4f6"; A.fill(new Path2D(MVAVE.d)); A.restore();
  const v = 40, rr = (x, y, w, h, r) => rrect(A, x - w / 2, y - h / 2, w, h, r);
  rr(598, v, 306, 40, 9); A.fillStyle = "#26272b"; A.fill();
  let g = A.createLinearGradient(0, v - 20, 0, v + 20);
  g.addColorStop(0, "#000000b0"); g.addColorStop(.2, "#00000030"); g.addColorStop(.8, "#00000000"); g.addColorStop(1, "#ffffff18");
  A.fillStyle = g; A.fill(); A.strokeStyle = "#5a5b62"; A.lineWidth = .7; A.stroke();
  rr(476, v, 34, 32, 7); A.fillStyle = "#2c2d31"; A.fill(); A.strokeStyle = "#6a6b72"; A.lineWidth = .7; A.stroke();   /* the headphone jack's frame */
  const jack = (x, r) => { A.fillStyle = "#8a8a92"; A.beginPath(); A.arc(x, v, r + 1.6, 0, 7); A.fill();
    g = A.createRadialGradient(x, v - 1, .5, x, v, r); g.addColorStop(0, "#000"); g.addColorStop(1, "#141416");
    A.fillStyle = g; A.beginPath(); A.arc(x, v, r, 0, 7); A.fill(); };
  jack(476, 6); jack(540, 5.2);
  A.strokeStyle = "#9a9aa2"; A.lineWidth = .9; A.lineCap = "round";
  A.beginPath(); A.arc(503, v - 1, 4, Math.PI, 0); A.stroke(); A.fillStyle = "#9a9aa2"; A.fillRect(498.4, v - 1, 1.6, 3.2); A.fillRect(506, v - 1, 1.6, 3.2);
  A.strokeStyle = "#a4a4ac"; strokeText(A, "MIDI", 561, v, 5.6, .8, 0, 2.2);
  rr(600, v, 29, 11.5, 5.75); A.fillStyle = "#9a9aa2"; A.fill();
  rr(600, v, 26, 8.5, 4.25); A.fillStyle = "#050506"; A.fill();
  rr(600, v, 16, 2.4, 1.2); A.fillStyle = "#3a3a40"; A.fill();
  rr(672, v, 30, 15, 7.5); A.fillStyle = "#0b0b0d"; A.fill();
  g = A.createRadialGradient(664, v - 2, 1, 666, v, 7); g.addColorStop(0, "#4a4b50"); g.addColorStop(1, "#1a1a1d");
  A.fillStyle = g; A.beginPath(); A.arc(666, v, 6.5, 0, 7); A.fill();
  A.fillStyle = "#0a0a0b"; A.beginPath(); A.arc(728, v, 1.6, 0, 7); A.fill();
  A.restore();
}
}
// the legends: per key or button two cells. The first: red the printed legend, green its core that lights up (a thin
// rim of print stays around it, so a lit legend reads on the yellow), blue print that never lights. The second: the
// core blurred, the light that bleeds into the silicone.
let ax = 0, ay = dev ? dev.cellY : 1860, rowH = 0;   /* another device says where its own begin: cellY() */
function cell(w, h, paint) {
  const W = Math.ceil(w * CS), Hh = Math.ceil(h * CS), G = 1.5, W2 = Math.ceil(w * G), H2 = Math.ceil(h * G);
  if (ax + W + W2 + 24 > AW) { ax = 0; ay += rowH + 12; rowH = 0; }
  const x1 = ax + 6, x2 = x1 + W + 12; ax = x2 + W2 + 6; rowH = Math.max(rowH, Hh);
  A.fillStyle = "#000"; A.fillRect(x1 - 6, ay - 6, W + W2 + 24, Hh + 12);
  A.save(); A.translate(x1, ay); A.scale(CS, CS); paint(false, "#f00"); A.globalCompositeOperation = "lighter"; paint(false, "#0f0"); A.restore();
  A.save(); A.beginPath(); A.rect(x2, ay, W2, H2); A.clip(); A.filter = `blur(${2.4 * G}px)`; A.translate(x2, ay); A.scale(G, G); paint(true, "#f00"); A.restore();
  return [nr(x1, ay, W, Hh), nr(x2, ay, W2, H2)];
}
// the screen: its own small texture, redrawn for each view
const SC = document.createElement("canvas"); SC.width = SC.height = 480;
const SX = SC.getContext("2d");
/* the boot screen, as the FM-1 draws it: the page's logo, its sea at t (0..1) of the wavetable (SEA) */
const LOGO = [...logo.querySelectorAll("rect, circle, path")].filter((e) => !e.matches("svg:not(svg svg) > rect")).map((e) => {
  const n = (k) => +e.getAttribute(k) || 0, p = new Path2D(e.tagName === "path" ? e.getAttribute("d") : undefined);
  if (e.tagName === "rect") p.roundRect(n("x"), n("y"), n("width"), n("height"), n("rx")); if (e.tagName === "circle") p.arc(n("cx"), n("cy"), n("r"), 0, 7);
  return { p, fill: e.getAttribute("fill"), boat: !!e.closest(".boat"), sea: e.matches(".sea, .gap") }; });
const WORD_W = +logo.querySelector(":scope > svg:last-of-type").getAttribute("viewBox").split(" ")[2];
function drawBoot(t) {
  const c = SX, [dy, r] = SEA.ride(t, 1), line = SEA.line(t), sea = new Path2D(line), under = new Path2D(line + " V214 H17 Z");
  c.fillStyle = "#000"; c.fillRect(0, 0, 480, 480); c.save(); c.scale(2, 2);   /* the FM-1's 240 x 240 pixels */
  c.save(); c.translate(45, -5); c.scale(150 / 240, 150 / 240);
  c.save(); c.translate(120, 176 + dy); c.rotate(r * Math.PI / 180); c.translate(-120, -176); for (const e of LOGO) if (e.boat) { c.fillStyle = e.fill; c.fill(e.p); } c.restore();
  c.lineCap = c.lineJoin = "round"; c.fillStyle = c.strokeStyle = "#000"; c.lineWidth = 26; c.fill(under); c.stroke(sea); c.strokeStyle = "#287CFF"; c.lineWidth = 11; c.stroke(sea); c.restore();
  c.save(); c.translate(36, 134 + 114 * 168 / WORD_W); c.scale(168 / WORD_W, 168 / WORD_W); const w = LOGO.at(-1); c.fillStyle = w.fill; c.fill(w.p); c.restore();
  c.textAlign = "center"; c.font = "500 14px ui-monospace, Menlo, monospace"; c.fillStyle = "#c4c4cc"; c.fillText("26.1", 120, 212); c.restore();
}
const upScreen = (tx) => { gl.bindTexture(gl.TEXTURE_2D, tx); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, SC); gl.generateMipmap(gl.TEXTURE_2D); };

/* ---- the silicone. A pad is one piece: its keys grow out of a thin web, the mat. A press moves the key down and the web
   around it follows, stretched, less and less away from it (web). The key itself gives: a dent under the finger, the top
   leaning towards it, and, as rubber keeps its volume, the sides swelling out between a foot held by the web and the top.
   Points go through deform(); the normals come from the deformed surface itself, so light and shadow follow the bend.
   uP0..: the pad's pressed keys: centre and half size; uP1: how far down, the corner radius, how soft (0..1), - ;
   uP2: where the finger is, from the centre. uPart: 0 rigid, 1 a mat, 2 a key (uKey: its place in the list) ---- */
/* can the shadow map be read? A depth texture of .5 is asked, the usual way (the chip compares) and by hand: some browsers answer the first one
   wrong, and all of the FM-1 would stand in the dark. Neither: no shadows */
const SHADE = (() => {
  const T = gl.TEXTURE_2D, d = gl.createTexture(), c = gl.createTexture(), f = gl.createFramebuffer(), out = new Uint8Array(4), p = gl.createProgram();
  const set = (m) => { for (const k of ["TEXTURE_MIN_FILTER", "TEXTURE_MAG_FILTER"]) gl.texParameteri(T, gl[k], gl.NEAREST); if (m) { gl.texParameteri(T, gl.TEXTURE_COMPARE_MODE, gl.COMPARE_REF_TO_TEXTURE); gl.texParameteri(T, gl.TEXTURE_COMPARE_FUNC, gl.LEQUAL); } };
  gl.bindTexture(T, c); gl.texStorage2D(T, 1, gl.RGBA8, 1, 1); set(false); gl.bindFramebuffer(gl.FRAMEBUFFER, f); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, T, c, 0);
  const both = [d, gl.createTexture()].map((x, i) => { gl.bindTexture(T, x); gl.texStorage2D(T, 1, gl.DEPTH_COMPONENT24, 1, 1); set(!i); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, T, x, 0); gl.clearBufferfv(gl.DEPTH, 0, [.5]); return x; });
  gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, T, null, 0);
  for (const [k, s] of [[gl.VERTEX_SHADER, "void main() { gl_Position = vec4(0., 0., 0., 1.); gl_PointSize = 1.; }"],
    [gl.FRAGMENT_SHADER, "precision highp float; precision highp sampler2DShadow; uniform sampler2DShadow a; uniform highp sampler2D b; out vec4 o; void main() { o = vec4(textureLod(a, vec3(.5, .5, .3), 0.), textureLod(a, vec3(.5, .5, .7), 0.), textureLod(b, vec2(.5), 0.).r, 1.); }"]]) {
    const x = gl.createShader(k); gl.shaderSource(x, "#version 300 es\n" + s); gl.compileShader(x); gl.attachShader(p, x);
  }
  gl.linkProgram(p); gl.useProgram(p); gl.viewport(0, 0, 1, 1); gl.disable(gl.DEPTH_TEST);
  both.forEach((x, i) => { gl.activeTexture(gl.TEXTURE0 + i); gl.bindTexture(T, x); gl.uniform1i(gl.getUniformLocation(p, "ab"[i]), i); });
  gl.drawArrays(gl.POINTS, 0, 1); gl.readPixels(0, 0, 1, 1, gl.RGBA, gl.UNSIGNED_BYTE, out);
  both.forEach((x, i) => { gl.activeTexture(gl.TEXTURE1 - i); gl.bindTexture(T, null); }); gl.bindFramebuffer(gl.FRAMEBUFFER, null);
  for (const x of [...both, c]) gl.deleteTexture(x); gl.deleteFramebuffer(f); gl.deleteProgram(p);
  const how = out[0] > 250 && out[1] < 5 ? "textureLod(uSh, q, 0.)" : Math.abs(out[2] - 128) < 4 ? "step(q.z, textureLod(uDep, q.xy, 0.).r)" : "1.";
  return `float shade(vec3 q) { return ${how}; }`;
})();
const NP = 8, DEFORM = `
uniform int uPart, uKey, uNP; uniform vec4 uP0[${NP}], uP1[${NP}]; uniform vec2 uP2[${NP}]; uniform vec4 uPad; uniform float uPadR;
float rbox(vec2 p, vec2 h, float r) { vec2 q = abs(p) - h + r; return min(max(q.x, q.y), 0.) + length(max(q, 0.)) - r; }
float web(vec2 p) {   /* how far the mat is pulled down here */
  float z = 0., edge = smoothstep(0., 7., -rbox(p - uPad.xy, uPad.zw, uPadR) - 2.6);   /* held by the case along its rim */
  for (int i = 0; i < uNP; i++) { float d = max(rbox(p - uP0[i].xy, uP0[i].zw, uP1[i].y), 0.); z = max(z, uP1[i].x * exp(-d * d / 26. - d / 5.5)); }
  return z * edge; }
vec3 deform(vec3 p) {
  if (uPart == 1) return vec3(p.xy, p.z - web(p.xy));
  if (uPart != 2) return p;
  vec4 a = uP0[uKey], b = uP1[uKey]; vec2 q = p.xy - a.xy, f = uP2[uKey];
  float h = clamp((p.z - ${MAT.toFixed(2)}) / ${KEY.toFixed(2)}, 0., 1.), t = b.x / 5.5 * b.z;    /* 0 at the web, 1 at the top; how hard it is pressed */
  float r2 = dot(q - f, q - f), dent = 2.3 * exp(-r2 / 130.), lean = dot(q / a.zw, f / a.zw) * 1.1;
  q *= 1. + t * (.085 * sin(3.1416 * pow(h, .8)) + .012 * h) * vec2(1., a.z / a.w);                        /* the sides swell */
  return vec3(a.xy + q, p.z - b.x - t * h * h * (dent + lean)); }
void bend(inout vec3 P, inout vec3 N) {
  if (uPart == 0) return;
  vec3 t1 = normalize(cross(N, abs(N.z) < .8 ? vec3(0., 0., 1.) : vec3(1., 0., 0.))), t2 = cross(N, t1); const float e = .25;
  vec3 a = deform(P + t1 * e) - deform(P - t1 * e), b = deform(P + t2 * e) - deform(P - t2 * e), n = normalize(cross(a, b));
  N = dot(n, N) < 0. ? -n : n; P = deform(P); }
`;
/* the case is open where a pad sits: what is under its rim is not drawn, so a web can go below the panel */
const CUT = `
uniform vec4 uCut[3]; uniform float uCutR[3]; uniform int uCuts;
float rbx(vec2 p, vec2 h, float r) { vec2 q = abs(p) - h + r; return min(max(q.x, q.y), 0.) + length(max(q, 0.)) - r; }
bool gone(vec3 p) { if (uCuts == 0 || (uCuts > 0 && p.z < -1.6)) return false;
  if (uCuts < 0) return rbx(p.xy - uCut[0].xy, uCut[0].zw, uCutR[0]) > -2.2;   /* the web itself: up to the rim */
  for (int i = 0; i < 3; i++) if (rbx(p.xy - uCut[i].xy, uCut[i].zw, uCutR[i]) < -2.6) return true; return false; }
`;
/* ---- the shapes ---- */
const vs = `#version 300 es
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec2 aT;
uniform mat4 uMV, uP, uSM; uniform mat3 uNM; uniform vec2 uOff, uPiv; uniform vec4 uMove; uniform vec3 uRoll;${DEFORM}
centroid out vec3 vN; out vec3 vV, vO, vS; centroid out vec2 vUV;
void main() {
  float c = cos(uMove.w), s = sin(uMove.w); mat2 R = mat2(c, s, -s, c);      /* a knob turned, a key pressed, the plug pushed in */
  vec3 P = aP, N = aN; bend(P, N);
  if (uRoll.z != 0.) { float a = cos(uRoll.z), b = sin(uRoll.z); mat2 W = mat2(a, b, -b, a); P.yz = W * (P.yz - uRoll.xy) + uRoll.xy; N.yz = W * N.yz; }   /* a wheel turned */
  P = vec3(R * (P.xy - uPiv) + uPiv, P.z) + uMove.xyz; N = vec3(R * N.xy, N.z);
  vec4 p = uMV * vec4(P, 1.); vV = p.xyz; vO = P; vN = uNM * N; vUV = aT;
  vS = (uSM * vec4(P + N * .7, 1.)).xyz * .5 + .5;
  gl_Position = uP * p; gl_Position.xy += uOff * gl_Position.w; }`;
const fs = `#version 300 es
precision highp float; precision highp sampler2DShadow;
centroid in vec3 vN; in vec3 vV, vO, vS; centroid in vec2 vUV; out vec4 o;
uniform sampler2D uTex; uniform sampler2DShadow uSh; uniform int uMode;
uniform vec3 uCol, uInk, uLab, uGlowCol, uEye, uHole; uniform vec4 uR, uR2;
uniform vec2 uFade; uniform float uGlow, uSpec, uRough, uAlpha, uKnobR, uGain, uMilk, uEmit; uniform int uKind; uniform vec2 uSpan; uniform vec3 uReach, uSkin; uniform mat3 uNM; uniform highp sampler2D uDep;
/* nearly from the middle: from the side, every key has one dark wall and seems to lean; its mirror image (LS) from the left, off the glass */
const vec3 L1 = normalize(vec3(${KEYLIGHT})), LS = normalize(vec3(-.42, .72, .62)), L2 = normalize(vec3(.85, .1, .5));
vec3 lin(vec3 c) { return pow(c, vec3(2.2)); }
${CUT}
float hash(vec2 p) { return fract(52.9829189 * fract(dot(p, vec2(.06711056, .00583715)))); }
vec3 show(vec3 c) {   /* a soft shoulder that keeps the hue, sRGB, a dither against banding */
  float m = max(c.r, max(c.g, c.b)); if (m > .7) c *= (.7 + .3 * (1. - exp((.7 - m) / .3))) / m;
  return pow(max(c, 0.), vec3(1. / 2.2)) + (hash(gl_FragCoord.xy) - .5) / 255.; }
${SHADE}
float lit(vec3 q) {   /* the key light's soft shadow: 16 taps on a disc, turned per pixel */
  float a = hash(gl_FragCoord.xy) * 6.2832, sum = 0.;
  for (int i = 0; i < 16; i++) { float r = sqrt((float(i) + .5) / 16.) * ${dev ? "13." : "5.67"} * uSpan.x, t = a + float(i) * 2.39996;
    sum += shade(vec3(q.xy + r * vec2(cos(t), sin(t)), q.z - 1.31 * uSpan.x)); }
  return sum / 16.; }
/* ---- what things are made of. uKind: 0 glass and the rest, 1 silicone, 2 metal, 3 moulded plastic ---- */
float ggx(vec3 N, vec3 V, vec3 L, float a) {   /* the highlight of a surface with roughness a (GGX, height-correlated shadowing) */
  vec3 h = normalize(L + V); float nl = max(dot(N, L), 0.), nv = max(dot(N, V), 1e-3), nh = max(dot(N, h), 0.), a2 = a * a, d = nh * nh * (a2 - 1.) + 1.;
  return a2 / (3.1416 * d * d) * nl * .5 / (nl * sqrt(nv * nv * (1. - a2) + a2) + nv * sqrt(nl * nl * (1. - a2) + a2) + 1e-4); }
vec3 studio(vec3 r, float a) {   /* what a surface mirrors, blurred by its roughness: a softbox above, a strip to the right, the table below */
  float w = .12 + a, box = smoothstep(.62 - w, .62 + w, r.y) * smoothstep(-.75 - w, .35 + w, r.z), side = smoothstep(.72 - w, .72 + w, r.x) * smoothstep(-.6 - w, .1 + w, r.z);
  return vec3(.035, .036, .04) + vec3(1., .98, .95) * box * .95 + vec3(.62, .74, 1.) * side * .4 + vec3(.05, .045, .04) * smoothstep(w, -w, r.y); }
/* uReach: how far red, green and blue get into it, in units (~.25 mm): the yellow silicone 11, 5.5, 1.5; uSpan: a unit in the shadow map */
vec3 soft(vec3 q, float nl, out vec3 through) {   /* light in silicone: its shadow's edge as each colour sees it, and what comes through from behind */
  float a = hash(gl_FragCoord.xy) * 6.2832; vec3 sum = vec3(0.), all = vec3(0.); through = vec3(0.);
  if (nl > .25) { float clear = 0.;   /* nothing in the light's way all around: done */
    for (int i = 0; i < 8; i++) { float t = a + float(i) * .7854; clear += shade(vec3(q.xy + (i % 2 == 0 ? 9.8 : 5.) * uSpan.x * vec2(cos(t), sin(t)), q.z - 1.31 * uSpan.x)); }
    if (clear > 7.99) return vec3(1.); }
  for (int i = 0; i < 24; i++) { float d = sqrt((float(i) + .5) / 24.) * 9.5, t = a + float(i) * 2.39996; vec2 o2 = d * vec2(cos(t), sin(t));
    vec3 w = exp(-d * d / (uReach * uReach + 14.)); sum += w * shade(vec3(q.xy + o2 * uSpan.x, q.z - 1.31 * uSpan.x)); all += w;
    if (i % 3 == 0) through += exp(-max((q.z - textureLod(uDep, q.xy + o2 * .45 * uSpan.x, 0.).r) / uSpan.y - .6, 0.) / uReach) / 8.; }
  sum /= all; return max(sum, sum.bbb); }   /* (into the shade, not out of the light: the pad stays yellow) */
vec3 room(vec3 r) {   /* what the surfaces mirror: a dark studio, a wide softbox above, a dim strip to the right */
  float up = smoothstep(.1, .95, r.y) * smoothstep(-.9, .5, r.z + .6), side = smoothstep(.55, .95, r.x) * .35;
  return vec3(.02) + vec3(1., .98, .95) * up * .8 + vec3(.7, .8, 1.) * side; }
float fade() { return uFade.y > 0. ? smoothstep(uFade.x, uFade.y, gl_FragCoord.x) : 1.; }   /* gives way to the text */
void main() {
  if (gone(vO)) discard;
  vec2 t = clamp(vUV, 0., 1.);
  if (uMode == 4) { vec2 q = abs(t - .5) * 2.; float d = length(max(q - vec2(.8, .74), 0.)) / .2;
    o = vec4(0., 0., 0., uAlpha * (1. - smoothstep(0., 1., d))) * fade(); return; }
  if (uMode == 7) { float g = 1. - min(length(t - .5) * 2., 1.); g = g * g * (3. - 2. * g);
    o = vec4(max(vec3(.085, .062, .012) * g + (hash(gl_FragCoord.xy) - .5) / 255., 0.), 0.); return; }
  if (uMode == 5) { float d = length(t - .5) * 2.; float a = uAlpha * uGlow * pow(1. - smoothstep(0., 1., d), 2.);
    o = vec4(lin(uGlowCol) * a, 0.); return; }
  vec3 N = normalize(vN), V = normalize(-vV), base = lin(uCol), emit = vec3(0.);
  if (uMode == 6) {   /* a knob's hole: the ray goes on below the panel, to the wall, the knob or the metal ring */
    vec2 p = vO.xy - uHole.xy; float R = uHole.z, w = fwidth(length(p)), cover = 1. - smoothstep(R - w, R + w, length(p));
    vec3 d = normalize(vO - uEye); vec2 q = p + d.xy * (3.4 / max(-d.z, .05));
    float r = length(q), e = fwidth(r) + .25;
    /* turned on a lathe: grooves run around it, so each point mirrors a fan of the room, spread from the centre outwards */
    vec3 up = normalize(uNM * vec3(0., 0., 1.)), out_ = normalize(uNM * vec3(q / max(r, 1e-3), 0.)), Vw = normalize(-vV), metal = vec3(0.); float all = 0.;
    float fine = 1. - smoothstep(.12, .5, fwidth(r)), groove = (.07 * sin(r * 8.3) + .045 * sin(r * 21. + 1.)) * fine;   /* (gone where a pixel is wider) */
    for (int i = -4; i <= 4; i++) { float t = float(i) * .14, w = exp(-t * t * 5.); vec3 n = normalize(up + out_ * (t + groove));
      metal += w * (studio(reflect(-Vw, n), .05) * .3 + vec3(1., .98, .95) * ggx(n, Vw, L1, .15) * 2.6 + vec3(.6, .7, 1.) * ggx(n, Vw, L2, .15) * 1.1); all += w; }
    metal *= vec3(.64, .65, .67) / all;                                                       /* steel */
    metal *= mix(.3, 1., lit(vS)) * smoothstep(R, R - 2.2, r);                               /* the wall shades its edge */
    float steps = 0.; for (int i = 1; i <= 4; i++) steps = max(steps, 1. - smoothstep(uKnobR - .6, uKnobR + .5, length(mix(p, q, float(i) / 4.))));
    vec3 c = mix(metal, vec3(.004), max(steps, smoothstep(R - e, R, r)));
    o = vec4(show(c) * cover, cover) * fade(); return; }
  if (uMode == 1) base = lin(texture(uTex, uR.xy + t * uR.zw).rgb);
  if (uMode == 3) emit = lin(texture(uTex, t).rgb);
  if (uMode == 2) {
    vec3 s = texture(uTex, uR.xy + t * uR.zw).rgb; float b = texture(uTex, uR2.xy + t * uR2.zw).r;
    vec3 gc = lin(uGlowCol);
    base = mix(base, mix(lin(uInk), vec3(0.), uGlow), s.r);        /* lit, the print shows the light's colour */
    base = mix(base, mix(lin(uLab), vec3(0.), uGlow), s.b);        /* the light window: grey, translucent */
    emit = uGlow * gc * (max(s.g, s.b) * .95 + b * .14);
    if (uMilk > 0.) {   /* frosted, lit from inside: its top the brightest and palest, its walls deeper in colour */
      float up = max(dot(N, normalize(uNM * vec3(0., 0., 1.))), 0.), hot = s.g * s.g * up;
      emit = emit * mix(.5, 1., up) + uGlow * uMilk * hot * max(gc.r, max(gc.g, gc.b)) * vec3(.34, .34, .3); }
  }
  /* highlights as wide as the pixel sees the surface curve: thin edges stay calm */
  vec3 nx = dFdx(N), ny = dFdy(N); float var = min(.5 * (dot(nx, nx) + dot(ny, ny)), .5), n = uRough / (1. + uRough * var);
  float nv = max(dot(N, V), 0.), d1 = max(dot(N, L1), 0.), d2 = pow(max(dot(N, L2) * .7 + .3, 0.), 2.), sh = uKind == 1 ? shade(vec3(vS.xy, vS.z - 1.31 * uSpan.x)) : lit(vS);
  float sink = mix(.62, 1., smoothstep(-94., -20., vO.z));                                    /* darker towards the table */
  vec3 amb = mix(vec3(.05, .05, .058), vec3(.24, .24, .26), .5 + .5 * N.y) * sink;
  vec3 c, warm = vec3(1., .975, .94) * 1.02, cold = vec3(.6, .66, .8) * .2 * sink;
  if (uKind == 0) {
    float sp = pow(max(dot(N, normalize(LS + V)), 0.), n) * (n + 2.) / 8. * sh;
    float fr = uSpec + pow(1. - nv, 5.) * min(uSpec * 12., .35);
    c = base * (amb + d1 * sh * warm + d2 * cold) + uSpec * sp * .9 + room(reflect(-V, N)) * fr * mix(.45, 1., sh);
  } else {
    float a = sqrt(uRough * uRough + var * .5), sky = mix(.45, 1., sh); vec3 R = reflect(-V, N);
    vec3 F = vec3(uSpec) + (max(vec3(1. - a), vec3(uSpec)) - uSpec) * pow(1. - nv, 5.) * (uKind == 2 ? 1. : .45);   /* mirrors more at a glance, less when rough */
    vec3 shine = (ggx(N, V, LS, a) * sh * warm * 2.4 + ggx(N, V, L2, a) * cold * 2.) + studio(R, a) * sky * sink;
    if (uKind == 2) c = base * shine;                                                         /* metal: only what it mirrors, in its colour */
    else {
      vec3 light = d1 * sh * warm + d2 * cold;
      if (uKind == 1) {   /* silicone: light goes in, spreads and comes out nearby, red the furthest */
        float nl = dot(N, L1); vec3 th, sf = soft(vS, nl, th), w = uReach * vec3(.0309, .0309, .02);
        vec3 wrap = pow(max((nl + w) / (1. + w), 0.), 1. + w);
        light = wrap * mix(sf, vec3(1.), smoothstep(.12, -.12, nl) * th) * warm + th * smoothstep(.25, -.6, nl) * .55 * warm + d2 * cold;
        amb *= uSkin; shine *= .55;
      }
      c = base * (amb + light) * (1. - F) + shine * F;
    }
  }
  c = c * uGain + emit + base * uEmit;
  o = vec4(show(c), 1.) * fade();
}`;
/* the shadow map: the FM-1 as the key light sees it */
const SHN = dev ? 4096 : 2048, svs = `#version 300 es
layout(location=0) in vec3 aP; uniform mat4 uSM; uniform vec2 uPiv; uniform vec4 uMove; out vec3 vO;${DEFORM}
void main() { float c = cos(uMove.w), s = sin(uMove.w); vec3 P = deform(aP); vO = P = vec3(mat2(c, s, -s, c) * (P.xy - uPiv) + uPiv, P.z) + uMove.xyz; gl_Position = uSM * vec4(P, 1.); }`, sfs = `#version 300 es
precision highp float; in vec3 vO;${CUT}
void main() { if (gone(vO)) discard; }`;
function program(v, f, names) {
  const pr = gl.createProgram();
  for (const [type, src] of [[gl.VERTEX_SHADER, v], [gl.FRAGMENT_SHADER, f]]) {
    const s = gl.createShader(type); gl.shaderSource(s, src); gl.compileShader(s);
    if (!gl.getShaderParameter(s, gl.COMPILE_STATUS)) console.error(gl.getShaderInfoLog(s));
    gl.attachShader(pr, s);
  }
  gl.linkProgram(pr); const u = {}; for (const n of names) u[n] = gl.getUniformLocation(pr, n);
  return [pr, u];
}
const BENDS = ["uPart", "uKey", "uNP", "uP0", "uP1", "uP2", "uPad", "uPadR", "uCut", "uCutR", "uCuts"];
const [prog, U] = program(vs, fs, ["uMV", "uP", "uSM", "uNM", "uOff", "uTex", "uSh", "uMode", "uCol", "uInk", "uLab", "uGlowCol", "uEye", "uHole",
  "uKnobR", "uMove", "uPiv", "uRoll", ...BENDS, "uFade", "uR", "uR2", "uGlow", "uSpec", "uRough", "uAlpha", "uKind", "uDep", "uGain", "uMilk", "uEmit", "uSpan", "uReach", "uSkin"]);
const [sprog, SU] = program(svs, sfs, ["uSM", "uMove", "uPiv", ...BENDS]);
const tShadow = gl.createTexture(), fbo = gl.createFramebuffer();
gl.bindTexture(gl.TEXTURE_2D, tShadow); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.DEPTH_COMPONENT24, SHN, SHN);
for (const [k, v] of [["MIN_FILTER", "LINEAR"], ["MAG_FILTER", "LINEAR"], ["WRAP_S", "CLAMP_TO_EDGE"], ["WRAP_T", "CLAMP_TO_EDGE"], ["COMPARE_MODE", "COMPARE_REF_TO_TEXTURE"], ["COMPARE_FUNC", "LEQUAL"]])
  gl.texParameteri(gl.TEXTURE_2D, gl["TEXTURE_" + k], gl[v]);
gl.bindFramebuffer(gl.FRAMEBUFFER, fbo); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, tShadow, 0);
gl.drawBuffers([gl.NONE]); gl.readBuffer(gl.NONE); gl.bindFramebuffer(gl.FRAMEBUFFER, null);
const rawDepth = gl.createSampler();   /* the shadow map again, read as distances */
for (const [k, v] of [["MIN_FILTER", "NEAREST"], ["MAG_FILTER", "NEAREST"], ["WRAP_S", "CLAMP_TO_EDGE"], ["WRAP_T", "CLAMP_TO_EDGE"], ["COMPARE_MODE", "NONE"]])
  gl.samplerParameteri(rawDepth, gl["TEXTURE_" + k], gl[v]);
let put = null;
function upload(P, N, T, I) {
  const vao = gl.createVertexArray(); gl.bindVertexArray(vao);
  [[P, 3], [N, 3], [T, 2]].forEach(([d, n], i) => { gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer());
    gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(d), gl.STATIC_DRAW); gl.enableVertexAttribArray(i); gl.vertexAttribPointer(i, n, gl.FLOAT, false, 0, 0); });
  gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, new Uint32Array(I), gl.STATIC_DRAW);
  gl.bindVertexArray(null); return { vao, n: I.length };
}
/* a rounded solid: outline w x h with corner radius r at (x, y); from z0 up by height; o.edge / o.bottom: the radius of
   the rounded top / bottom edge; o.dome: how far the top bulges; o.knurl: ridges around the side */
function solid(x, y, w, h, z0, height, o = {}) {
  const tp = o.taper ?? 0, r = Math.min(o.r ?? 0, w / 2, h / 2), te = o.edge ?? 0, be = o.bottom ?? 0, seg = o.seg ?? 8, k = o.k ?? 6, dome = o.dome ?? 0;
  const out = [];
  for (const [cx, cy, a0] of [[w - r, r, -90], [w - r, h - r, 0], [r, h - r, 90], [r, r, 180]])
    for (let i = 0; i <= seg; i++) {
      const a = ((a0 + (90 * i) / seg) * Math.PI) / 180, q = out[out.length - 1], z0_ = (v) => (Math.abs(v) < 1e-9 ? 0 : v), c = z0_(Math.cos(a)), s = z0_(Math.sin(a));
      const e = 2 / (o.n ?? 2), pc = Math.sign(c) * Math.abs(c) ** e, ps = Math.sign(s) * Math.abs(s) ** e;
      const gx = Math.sign(c) * Math.abs(c) ** (2 - e), gy = Math.sign(s) * Math.abs(s) ** (2 - e), gl_ = Math.hypot(gx, gy);
      const p = [cx + r * pc, cy + r * ps, gx / gl_, gy / gl_];
      if (!q || Math.hypot(p[0] - q[0], p[1] - q[1]) > 1e-4) out.push(p);
    }
  if (Math.hypot(out[0][0] - out.at(-1)[0], out[0][1] - out.at(-1)[1]) < 1e-4) out.pop();
  const rings = [];
  if (be) for (let i = 0; i <= k; i++) { const f = -Math.PI / 2 + (Math.PI / 2) * i / k; rings.push([be * (1 - Math.cos(f)), be * (1 + Math.sin(f)), Math.cos(f), Math.sin(f)]); }
  else rings.push([0, 0, 1, 0]);
  for (let i = 1; i < (o.sides ?? 1); i++) rings.push([0, be + (height - te - be) * i / o.sides, 1, 0]);   /* (rings for what bends) */
  if (te) for (let i = 0; i <= k; i++) { const f = (Math.PI / 2) * i / k; rings.push([te * (1 - Math.cos(f)), height - te + te * Math.sin(f), Math.cos(f), Math.sin(f)]); }
  else rings.push([0, height, 1, 0]);
  if (tp) for (const g of rings) g[0] += tp * g[1] / height;   /* taper: narrower at the top */
  const P = [], N = [], T = [], I = [], m = out.length;
  let side = true;   /* the sides take the texture's corner (plain colour); the top takes the texture */
  const vert = (px_, py_, z, nx, ny, nz) => { if (o.slope && ny > .01) { const l = Math.hypot(1, o.slope / height * ny); nz = (nz + o.slope / height * ny) / l; nx /= l; ny /= l; } P.push(x + px_, y + py_ - (o.slope && py_ > h / 2 ? o.slope * z / height : 0), z0 + z); N.push(nx, ny, nz);   /* slope: the front leans back */ T.push(side ? .004 : px_ / w, side ? .004 : py_ / h); return P.length / 3 - 1; };
  const band = (a0, b0) => { for (let i = 0; i < m; i++) { const j = (i + 1) % m; I.push(a0 + i, a0 + j, b0 + j, a0 + i, b0 + j, b0 + i); } };
  rings.forEach(([d, z, nh, nz], ri) => {
    const s0 = P.length / 3;
    for (let i = 0; i < m; i++) {
      const [px_, py_, nx, ny] = out[i]; let hx = nx * nh, hy = ny * nh, dd = d;
      if (o.ribs) { const th = Math.atan2(ny, nx), dr = o.depth * .5 * o.ribs * Math.sin(o.ribs * th) / r;
        dd += o.depth * (.5 - .5 * Math.cos(o.ribs * th)); const t = -dr * nh, l = Math.hypot(1, t); hx = (hx - ny * t * nh) / l; hy = (hy + nx * t * nh) / l; }
      vert(px_ - nx * dd, py_ - ny * dd, z, hx, hy, nz);
    }
    if (ri) band(s0 - m, s0);
  });
  const dT = rings.at(-1)[0], zT = rings.at(-1)[1], cx = w / 2, cy = h / 2, RN = o.rings ?? (dome ? 7 : 1);
  let prev = -1; side = false;
  for (let s = 0; s < RN; s++) {
    const rho = 1 - s / RN, s0 = P.length / 3;
    for (let i = 0; i < m; i++) {
      const [px_, py_, nx, ny] = out[i], rb = o.ribs ? o.depth * (.5 - .5 * Math.cos(o.ribs * Math.atan2(ny, nx))) : 0;
      const dx = px_ - nx * (dT + rb) - cx, dy = py_ - ny * (dT + rb) - cy, Ld = Math.hypot(dx, dy) || 1;
      const sl = (2 * dome * rho) / Ld, nn = Math.hypot(sl, 1);
      vert(cx + dx * rho, cy + dy * rho, zT + dome * (1 - rho * rho), (dx / Ld) * sl / nn, (dy / Ld) * sl / nn, 1 / nn);
    }
    if (prev >= 0) band(prev, s0);
    prev = s0;
  }
  const c0 = vert(cx, cy, zT + dome, 0, 0, 1);
  for (let i = 0; i < m; i++) I.push(prev + i, prev + (i + 1) % m, c0);
  return (put || upload)(P, N, T, I);
}
function rod(x, z, y0, len, w, h, o) {   /* a solid laid down: its height runs away from the back edge */
  const keep = upload; let m; const lay = (P, N, T, I) => { for (const A of [P, N]) for (let i = 0; i < A.length; i += 3) { const a = A[i], b = A[i + 1], c = A[i + 2]; A[i] = a; A[i + 1] = -c; A[i + 2] = b; } return keep(P, N, T, I); };
  put = lay; try { m = solid(x - w / 2, z - h / 2, w, h, y0, len, o); } finally { put = keep; } return m;
}
function quad(p0, p1, p3, n) {   /* corner p0 (uv 0,0), p1 (1,0), p3 (0,1) */
  const p2 = p0.map((v, i) => p1[i] + p3[i] - v);
  return upload([...p0, ...p1, ...p2, ...p3], [...n, ...n, ...n, ...n], [0, 0, 1, 0, 1, 1, 0, 1], [0, 1, 2, 0, 2, 3]);
}

function sheet(x, y, w, h, z, step) {   /* a flat sheet of small cells, to bend */
  const P = [], N = [], T = [], I = [], nx = Math.ceil(w / step), ny = Math.ceil(h / step);
  for (let j = 0; j <= ny; j++) for (let i = 0; i <= nx; i++) { P.push(x + w * i / nx, y + h * j / ny, z); N.push(0, 0, 1); T.push(i / nx, j / ny); }
  for (let j = 0; j < ny; j++) for (let i = 0; i < nx; i++) { const a = j * (nx + 1) + i, b = a + nx + 1; I.push(a, a + 1, b + 1, a, b + 1, b); }
  return upload(P, N, T, I);
}

/* ---- the FM-1 ---- */
/* MASTER is a potentiometer: 270 degrees between its stops, the quarter at the bottom out of reach (drawn at its lower
   stop); the other knobs are encoders and go round */
const potAngle = (v) => Math.min(1, Math.max(0, v)) * 1.5 * Math.PI;
const items = [];
/* st: what a part does, one for each place it is shown in (sets): g lit, d pressed, a turned (radians); each follows its target */
const add = (mesh, m = {}) => { const it = { mesh, mode: 0, col: BODY, spec: .1, rough: 12, ...m, st: Array.from({ length: sets }, () => ({ g: 0, d: 0, a: 0, tg: 0, td: 0, ta: 0, v: 0, age: 0, last: 0, at: null })) }; items.push(it); return it; };
/* how a press moves: a spring's speed (rad/s) and damping, down and up; how much the silicone gives. A key is soft foam-like
   rubber all the way; a button is a stiff cap on a dome that resists, then snaps over (click: seconds it holds at first) */
const SQUISH = { down: [34, .8], up: [24, .62], soft: 1, click: 0 }, CLICK = { down: [120, .7], up: [105, .65], soft: .2, click: .035 };
/* spec: what it mirrors head on; rough: 0 a mirror, 1 chalk */
const SILICONE = { col: RUB, kind: 1, spec: .025, rough: .6 }, PLASTIC = { kind: 3, spec: .04, rough: .4 }, STEEL = { kind: 2, col: "#c9cbd0", rough: .22 };
const [BW, BD, BH] = dev ? dev.size : [900, 530, H];
const shadow = { mesh: quad([-50, -40, -BH - 6.5], [BW + 50, -40, -BH - 6.5], [-50, BD + 40, -BH - 6.5], [0, 0, 1]), mode: 4, alpha: .8 };
/* the case: the top shell and the bottom pan, flush, each edge slightly rounded where they meet: the seam */
if (!dev) {
add(solid(0, 0, 900, 530, -H + 10, H - 10, { r: 70, n: 2.6, edge: 4, bottom: .9, seg: 40, k: 8 }), { ...PLASTIC, mode: 1, r: R_PANEL, cut: 3 });
add(solid(0, 0, 900, 530, -H, 10, { r: 70, n: 2.6, edge: .9, bottom: 4, seg: 40, k: 6 }), { ...PLASTIC });
for (const [x, y] of [[62, 62], [838, 62], [62, 468], [838, 468]]) add(solid(x - 18, y - 18, 36, 36, -H - 8, 8, { r: 18, seg: 14, edge: 3, k: 3 }), { col: "#0e0e10", spec: .01 });
add(quad([846, -0.2, -6], [54, -0.2, -6], [846, -0.2, -H + 12], [0, -1, 0]), { ...PLASTIC, mode: 1, r: R_BACK });
{ const [x, y, w, h, r] = L.bezel; add(solid(x, y, w, h, -.5, 1.3, { r, n: 2.3, edge: .6, seg: 20, k: 4 }), { col: "#040405", spec: .009, rough: 300 }); }   /* glass, almost flush */
{ const [x, y, w, h] = L.display; add(quad([x, y, .9], [x + w, y, .9], [x, y + h, .9], [0, 0, 1]), { mode: 3, col: "#000000", spec: .006, rough: 300 }); }
for (const [n, x, y] of L.knobs) {
  const R = L.knobR;
  add(quad([x - 24, y - 24, .06], [x + 24, y - 24, .06], [x - 24, y + 24, .06], [0, 0, 1]), { mode: 6, hole: [x, y, L.holeR], cast: false });
  add(solid(x - R, y - R, 2 * R, 2 * R, -1, KH + 1, { r: R, edge: 1.3, seg: 54, k: 5, ribs: 18, depth: 2 }), { ...PLASTIC, col: "#0f0f11", spec: .012, rough: .34, knob: n, piv: [x, y] });
  add(solid(x - R + 3, y - R + 3, 2 * R - 6, 2 * R - 6, KH - .6, .9, { r: R - 3, edge: .5, seg: 20, k: 3 }), { ...PLASTIC, col: "#4b4c54", spec: .06, rough: .5, knob: n, piv: [x, y] });   /* the grey cap */
  if (n === "MASTER") { const a = (225 * Math.PI) / 180, px_ = x + Math.sin(a) * 9, py_ = y - Math.cos(a) * 9;
    add(solid(px_ - 1.5, py_ - 1.5, 3, 3, KH + .2, .3, { r: 1.5, seg: 10 }), { col: "#f4f4f4", spec: .02, rough: 10, knob: n, piv: [x, y] }); }
}
for (const [n, x, y, w, h, l] of L.buttons) {
  const two = l.includes("/"), oct = n.startsWith("OCT");
  const [r1, r2] = cell(w, h, (blur, col, rim) => {
    A.strokeStyle = A.fillStyle = col;   /* bold, squared with round corners; the gaps wider than the strokes */
    if (two) { const [a, b] = l.split("/"), tw = strokeText(A, a, w / 2, h / 2 - 6, 6.8, 1.6, 1.8, 3.4);
      strokeText(A, b, w / 2, h / 2 + 6, 6.8, 1.6, 1.8, 3.4); A.fillRect(w / 2 - tw / 2 - .8, h / 2 - .5, tw + 1.6, 1); }
    else strokeText(A, l, w / 2, h / 2, oct ? 7 : 8.4, oct ? 1.6 : 1.95, 1.8, oct ? 3 : 3.2);
  });
  const led = { "PLAY/STOP": "#22ff7a", REC: "#ff2418" }[n];   /* PLAY/STOP is two-colour: green playing, red recording */
  add(solid(x - w / 2, y - h / 2, w, h, MAT - 2, BTN + 2, { r: oct ? 6.5 : 8, n: 2.2, edge: 2.8, seg: 14, k: 8, dome: .4, sides: 3, rings: 9 }),
      { ...SILICONE, mode: 2, r: r1, r2, ink: INK, glowCol: led || "#6f7dff", name: n, press: 2.8, feel: CLICK, pad: oct ? 1 : 2, box: [x, y, w / 2, h / 2], br: oct ? 6.5 : 8 });
}
L.keys.forEach(([x, y, w, h, bt, bl, l], ki) => {
  const top = y - h / 2;
  const [r1, r2] = cell(w, h, (blur, col) => {
    A.fillStyle = !blur && col === "#f00" ? "#00f" : col; rrect(A, w / 2 - 2.6, bt - top, 5.2, bl, 2.6); A.fill();
    A.strokeStyle = col; if (l) strokeText(A, l, w / 2, 372 - top, 5.8, 1.05, 2, 2.9);
  });
  add(solid(x - w / 2, top, w, h, MAT - 2, KEY + 2, { r: w / 2, edge: 3.6, seg: 24, k: 9, dome: .5, sides: 7, rings: 14 }),
      { ...SILICONE, mode: 2, r: r1, r2, ink: INK, glowCol: "#ffffff", name: "K" + L.keyn[ki], press: 5.5, feel: SQUISH, pad: 0, box: [x, y, w / 2, h / 2], br: w / 2, rest: [0, h * .2] });
});

for (const it of items) if (it.knob === "MASTER") for (const s of it.st) s.a = s.ta = potAngle(.7);

{ const R_KEYMAT = matTex(0, ay + rowH + 12, L.keyMat);
  if (ay + rowH + 12 + L.keyMat[3] * S > AH) console.warn("fm1: the texture is too small");
  for (const [[x, y, w, h, r], rect] of [[L.keyMat, R_KEYMAT], [L.btnMat, R_BTNMAT], [L.octMat, R_OCTMAT]])
    add(solid(x, y, w, h, -1, 1 + MAT, { r, edge: 1, seg: 20, k: 4 }), { ...SILICONE, mode: 1, r: rect, cut: 3 }),
    add(sheet(x, y, w, h, MAT, 1.7), { ...SILICONE, mode: 1, r: rect, cut: -1, sheet: [L.keyMat, L.octMat, L.btnMat].findIndex((m) => m[0] === x) }); }

/* the USB-C cable: a plug, its grip and the cable, lying along -y behind the port (x 300, z -44) */
for (const [y0, len, w, h, o, c] of [[-14, 18, 25, 8, { r: 4, seg: 10 }, STEEL],
  [4, 50, 36, 17, { r: 7, seg: 12, edge: 3, bottom: 2 }, SILICONE], [50, 1500, 10, 10, { r: 5, seg: 12 }, SILICONE]])
  add(rod(300, -44, y0, len, w, h, o), { ...c, plug: 1, cast: false });
}

/* ---- textures ---- */
const tex = (src, mip) => {
  const t = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D, t);
  gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, src);
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, mip ? gl.LINEAR_MIPMAP_LINEAR : gl.LINEAR);
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
  const an = gl.getExtension("EXT_texture_filter_anisotropic");
  if (an && mip) gl.texParameterf(gl.TEXTURE_2D, an.TEXTURE_MAX_ANISOTROPY_EXT, Math.min(8, gl.getParameter(an.MAX_TEXTURE_MAX_ANISOTROPY_EXT)));
  if (mip) gl.generateMipmap(gl.TEXTURE_2D);
  return t;
};
let tMore = null;                                    /* a texture of the other device's own, painted again when it changes */
if (dev) dev.build({ A, AW, AH, nr, surface, rrect, cell, solid, quad, rod, upload, add, SQUISH, CLICK, SILICONE, PLASTIC, STEEL, BODY, PRINT, strokeText, LOGO, cellY: (y) => { ay = y; } });
const tAtlas = tex(AT, true);
const more = (c) => { if (tMore) gl.deleteTexture(tMore); tMore = tex(c, true); };
SX.fillStyle = "#000"; SX.fillRect(0, 0, 480, 480);
const tScreens = Array.from({ length: sets }, () => tex(SC, true));
const glowQ = quad([-1, -1, 0], [1, -1, 0], [-1, 1, 0], [0, 0, 1]);
const RAD = Math.PI / 180;
/* ---- a frame's lights, presses and turns become targets of set k: [screen, ms, lights low, high, buttons down, keys down, knobs x 7] ---- */
const BTN_N = ["FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY/STOP", "REC", "OCT−", "OCT+"];
const KNOB_N = ["SELECT", "ALGORITHM", "PRESETS", "KNOB 1", "KNOB 2", "KNOB 3", "KNOB 4"];
const shown = Array(sets).fill(-1);   /* the screen in each texture; -2: the boot screen */
function apply(k, f, show) {
  const [scr, , lo, hi, down, keys, ...pos] = f;
  for (const it of items) { const s = it.st[k];
    if (it.knob) s.ta = it.knob === "MASTER" ? s.ta : (pos[KNOB_N.indexOf(it.knob)] || 0) * 15 * RAD;   /* 24 clicks a turn */
    else if (it.name) { const key = it.name[0] === "K" ? +it.name.slice(1) : -1, b = key < 0 ? BTN_N.indexOf(it.name) : -1, id = key < 0 ? b : 14 + key;
      s.tg = id < 32 ? lo >>> id & 1 : hi >>> (id - 32) & 1; s.td = key < 0 ? down >>> b & 1 : keys >>> key & 1; } }
  if (show && shown[k] !== scr) { show(scr); upScreen(tScreens[k]); shown[k] = scr; }
}
const boot = (k, t) => { drawBoot(t); upScreen(tScreens[k]); shown[k] = -2; };
/* move set k towards its targets; true while something still moves */
const clock = Array(sets).fill(0);
function press(f, s, dt, now) {   /* s.d follows s.td as a damped spring; true while it moves */
  if (now) { s.d = s.td; s.v = 0; return false; }
  if (s.last !== s.td) { s.last = s.td; s.age = 0; } else s.age += dt;
  const [w, z] = s.td ? f.down : f.up, goal = f.click && s.age < f.click ? (s.td ? .28 : .8) : s.td;
  if (goal === s.td && Math.abs(s.d - s.td) < 2e-3 && Math.abs(s.v) < .05) { s.d = s.td; s.v = 0; return false; }
  for (let i = 0, n = Math.max(1, Math.ceil(dt / .002)), e = dt / n; i < n; i++) { s.v += (w * w * (goal - s.d) - 2 * z * w * s.v) * e; s.d += s.v * e; }
  return true;
}
function settle(k, now) {
  const t_ = performance.now(), dt = Math.min(.034, Math.max(.001, (t_ - clock[k]) / 1000)); clock[k] = t_;
  let m = false;
  for (const it of items) { if (!it.name && !it.knob) continue; const s = it.st[k];
    if (it.feel && press(it.feel, s, dt, now)) m = true;
    for (const [v, t, r] of [["g", "tg", .3], ["a", "ta", .3]]) { const d = s[t] - s[v]; if (Math.abs(d) > 2e-3) { s[v] += d * (now ? 1 : r); m = true; } else s[v] = s[t]; } }
  return m;
}
const rgb = (h) => [1, 3, 5].map((i) => parseInt(h.slice(i, i + 2), 16) / 255);
const M = {
  mul(a, b) { const o = new Float32Array(16); for (let c = 0; c < 4; c++) for (let r = 0; r < 4; r++) { let s = 0; for (let k = 0; k < 4; k++) s += a[k * 4 + r] * b[c * 4 + k]; o[c * 4 + r] = s; } return o; },
  id() { const o = new Float32Array(16); o[0] = o[5] = o[10] = o[15] = 1; return o; },
  rx(a) { const o = M.id(), c = Math.cos(a), s = Math.sin(a); o[5] = c; o[6] = s; o[9] = -s; o[10] = c; return o; },
  rz(a) { const o = M.id(), c = Math.cos(a), s = Math.sin(a); o[0] = c; o[1] = s; o[4] = -s; o[5] = c; return o; },
  sc(x, y, z) { const o = M.id(); o[0] = x; o[5] = y; o[10] = z; return o; },
  tr(x, y, z) { const o = M.id(); o[12] = x; o[13] = y; o[14] = z; return o; },
};
/* draw a view into the canvas, w x h CSS pixels; k: CSS pixels per panel unit; off: where the panel's point lands (0..1);
   D: the camera's distance in CSS pixels (far: little perspective, as the eye sees a small object) */
const LD = (() => { const l = Math.hypot(...KEYDIR); return KEYDIR.map((v) => v / l); })();   /* the key light (L1 in the shader) */
const LR = Math.hypot(BW, BD) / 2 + 23;   /* the light's reach: the whole device */
const LV = (() => {   /* view directions to the light's: z towards it */
  const z = LD, xl = Math.hypot(z[2], z[0]), x = [z[2] / xl, 0, -z[0] / xl], y = [z[1] * x[2], z[2] * x[0] - z[0] * x[2], -z[1] * x[0]];
  return new Float32Array([x[0], y[0], z[0], 0, x[1], y[1], z[1], 0, x[2], y[2], z[2], 0, 0, 0, 0, 1]);
})();
const moveOf = (it, set) => { const s = it.st[set]; return it.lean ? [it.lean[0], it.lean[1], 0, 0] : it.plug ? [0, -(1 - fx.plug) * 420, 0, 0] : [0, 0, it.slot >= 0 ? 0 : -(it.press || 0) * s.d, s.a]; };
/* where a finger is on a key or button, from its centre (none: where one usually is) */
function touch(name, x, y, set = 0) {
  const it = items.find((i) => i.name === name); if (!it || !it.box) return;
  const [, , w, h] = it.box, c = (v, m) => Math.min(m, Math.max(-m, v)); it.st[set].at = x === undefined ? null : [c(x, w * .7), c(y, h * .85)];
}
/* the pressed keys of each pad, as the shaders take them; it.slot: a key's place in its pad's list */
const PADS = [L.keyMat, L.octMat, L.btnMat].map(([x, y, w, h, r]) => ({ pad: [x + w / 2, y + h / 2, w / 2, h / 2], r }));
const CUTS = [new Float32Array(PADS.flatMap((p) => p.pad)), new Float32Array(PADS.map((p) => p.r))];
function gather(set) {
  for (const p of PADS) { p.n = 0; p.a = new Float32Array(NP * 4); p.b = new Float32Array(NP * 4); p.c = new Float32Array(NP * 2); }
  for (const it of items) { if (!it.box) continue; it.slot = -1; const s = it.st[set], p = PADS[it.pad]; if (s.d < 2e-3 || p.n >= NP) continue;
    it.slot = p.n; p.a.set(it.box, p.n * 4); p.b.set([it.press * s.d, it.br, it.feel.soft, 0], p.n * 4); p.c.set(s.at || it.rest || [0, 0], p.n * 2); p.n++; }
}
function bendOf(u, it) {
  const part = it.sheet >= 0 ? 1 : it.slot >= 0 ? 2 : 0, cut = it.cut || 0; gl.uniform1i(u.uPart, part); gl.uniform1i(u.uCuts, cut);
  if (cut > 0) { gl.uniform4fv(u.uCut, CUTS[0]); gl.uniform1fv(u.uCutR, CUTS[1]); }
  if (!part) return;
  const p = PADS[part === 1 ? it.sheet : it.pad]; gl.uniform1i(u.uNP, p.n); gl.uniform1i(u.uKey, Math.max(0, it.slot));
  gl.uniform4fv(u.uP0, p.a); gl.uniform4fv(u.uP1, p.b); gl.uniform2fv(u.uP2, p.c); gl.uniform4fv(u.uPad, p.pad); gl.uniform1f(u.uPadR, p.r);
  if (cut < 0) { gl.uniform4fv(u.uCut, p.pad); gl.uniform1fv(u.uCutR, [p.r]); }
}
/* px: the size in canvas pixels, from its bottom left corner; set: whose lights and presses (0 the page's, 1 the map's) */
function draw(v, w, h, k, off, D, px, set) {
  const rad = RAD, rx = v.rx, rz = v.rz;
  const mv = [M.tr(0, 0, -D), M.rx(-rx * rad), M.rz(-rz * rad), M.sc(k, -k, k), M.tr(-v.x, -v.y, 0)].reduce(M.mul);
  const turn = M.mul(M.rx(-rx * rad), M.rz(-rz * rad)), sm = [M.sc(1 / LR, 1 / LR, -1 / (LR + 15)), LV, turn, M.sc(1, -1, 1), M.tr(-BW / 2, -BD / 2, 40)].reduce(M.mul);
  gather(set);
  gl.bindFramebuffer(gl.FRAMEBUFFER, fbo); gl.viewport(0, 0, SHN, SHN); gl.useProgram(sprog); gl.uniformMatrix4fv(SU.uSM, false, sm);
  gl.enable(gl.DEPTH_TEST); gl.depthMask(true); gl.disable(gl.BLEND); gl.clear(gl.DEPTH_BUFFER_BIT); gl.enable(gl.POLYGON_OFFSET_FILL); gl.polygonOffset(1.5, 2);
  for (const it of items) if (it.cast !== false) { bendOf(SU, it); gl.uniform4fv(SU.uMove, moveOf(it, set)); gl.uniform2fv(SU.uPiv, it.piv || [0, 0]); gl.bindVertexArray(it.mesh.vao); gl.drawElements(gl.TRIANGLES, it.mesh.n, gl.UNSIGNED_INT, 0); }
  gl.disable(gl.POLYGON_OFFSET_FILL); gl.bindFramebuffer(gl.FRAMEBUFFER, null); gl.useProgram(prog);
  gl.viewport(0, 0, ...px); gl.clearColor(0, 0, 0, 0); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
  gl.activeTexture(gl.TEXTURE1); gl.bindTexture(gl.TEXTURE_2D, tShadow); gl.uniform1i(U.uSh, 1); gl.activeTexture(gl.TEXTURE2); gl.bindTexture(gl.TEXTURE_2D, tShadow); gl.bindSampler(2, rawDepth); gl.uniform1i(U.uDep, 2); gl.uniformMatrix4fv(U.uSM, false, sm);
  /* the eye in panel units: undo the view (turn is a rotation: its inverse is its transpose) */
  const ez = D / k, ex = [turn[2] * ez, turn[6] * ez, turn[10] * ez]; gl.uniform3f(U.uEye, v.x + ex[0], v.y - ex[1], ex[2]); gl.uniform1f(U.uKnobR, L.knobR - 1);
  const f = D / (h / 2), n = D * .4, fa = D * 1.8, P = new Float32Array(16);
  P[0] = f / (w / h); P[5] = f; P[10] = (fa + n) / (n - fa); P[11] = -1; P[14] = (2 * fa * n) / (n - fa);
  gl.uniformMatrix4fv(U.uMV, false, mv); gl.uniformMatrix4fv(U.uP, false, P);
  gl.uniformMatrix3fv(U.uNM, false, [mv[0], mv[1], mv[2], mv[4], mv[5], mv[6], mv[8], mv[9], mv[10]]);
  gl.uniform1f(U.uGain, dev ? dev.gain || 1 : 1); gl.uniform2f(U.uSpan, .5 / LR, .5 / (LR + 15)); gl.uniform2f(U.uOff, off[0] * 2 - 1, 1 - off[1] * 2);
  gl.uniform1i(U.uTex, 0); gl.activeTexture(gl.TEXTURE0);
  const one = (it) => {
    gl.bindTexture(gl.TEXTURE_2D, it.mode === 3 ? tScreens[set] : it.own ? tMore : tAtlas);
    gl.uniform1i(U.uMode, it.mode); { const c = rgb(it.z && it.z[set] || it.col || BODY), d = it.tint ? Math.min(1, Math.max(0, it.st[set].d)) * .85 : 0; if (d) rgb(it.tint).forEach((v, i) => { c[i] += (v - c[i]) * d; }); gl.uniform3fv(U.uCol, c); } gl.uniform3fv(U.uInk, rgb(it.ink || INK)); gl.uniform3fv(U.uLab, rgb(SLOT));
    gl.uniform3fv(U.uGlowCol, rgb(it.glowCol || "#ffffff")); gl.uniform4fv(U.uR, it.r || [0, 0, 1, 1]); gl.uniform4fv(U.uR2, it.r2 || [0, 0, 1, 1]);
    gl.uniform1f(U.uGlow, it.st ? it.st[set].g : 0); gl.uniform4fv(U.uMove, it.st ? moveOf(it, set) : [0, 0, 0, 0]); gl.uniform2fv(U.uPiv, it.piv || [0, 0]); gl.uniform3fv(U.uRoll, it.roll || [0, 0, 0]); bendOf(U, it); gl.uniform3fv(U.uHole, it.hole || [0, 0, 1]); gl.uniform1f(U.uSpec, it.spec || 0);
    gl.uniform1f(U.uRough, it.rough || 8); gl.uniform1f(U.uMilk, it.milk || 0); gl.uniform1f(U.uEmit, it.emit || 0); if (it.kind === 1) { gl.uniform3fv(U.uReach, it.reach || [11, 5.5, 1.5]); gl.uniform3fv(U.uSkin, it.reach ? [1, 1, 1] : [1.08, 1, .85]); } gl.uniform1f(U.uAlpha, it.alpha ?? 1); gl.uniform1i(U.uKind, it.kind || 0);
    gl.bindVertexArray(it.mesh.vao); gl.drawElements(gl.TRIANGLES, it.mesh.n, gl.UNSIGNED_INT, 0);
  };
  gl.uniform2fv(U.uFade, set ? [0, 0] : fx.fade);
  if (!set && fx.glow) {   /* a warm glow behind it */
    const g = 700 * k; gl.uniformMatrix4fv(U.uMV, false, [M.tr(0, 0, -D), M.sc(g, g * .8, 1)].reduce(M.mul)); gl.disable(gl.DEPTH_TEST); gl.depthMask(false); gl.disable(gl.BLEND);
    one({ mesh: glowQ, mode: 7 }); gl.uniformMatrix4fv(U.uMV, false, mv); }
  gl.enable(gl.DEPTH_TEST); gl.depthMask(true); gl.disable(gl.BLEND);
  items.forEach((it) => { if (it.mode !== 6 && it.mode !== 5 && !(it.plug && (set || fx.plug <= 0))) one(it); });
  gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE_MINUS_SRC_ALPHA); gl.depthMask(false);
  one(shadow); items.forEach((it) => { if (it.mode === 6 || it.mode === 5) one(it); });
}
return { more, gl, items, L, KH, H, MAT, KEY, RAD, SC, SX, tScreens, upScreen, shown, apply, boot, settle, draw, fx, BTN_N, KNOB_N, potAngle, touch };
}
/* only its keybed, close up. names[k]: what key k (0 = F3) does, printed above the black keys and below the white ones ("|": two lines).
   size() fits its parent, press(k, on), squeeze(k, 0..1), at(x, y): the key there or -1 */
function makeFM1Keys(cv, logo, names) {
  const m = makeFM1(cv, logo, 1, null, (A) => {
    LAYOUT.keys.forEach(([x], i) => { const up = i < 11, l = names[LAYOUT.keyn[i]].split("|"), y = up ? 291 - (l.length - 1) * 8.6 : 504.5; l.forEach((s, n) => strokeText(A, s, x, y + n * 8.6, 5.2, .85, 1.6, 2.5)); });
  });
  if (!m) return null;
  m.fx.glow = false;
  const X0 = 24, X1 = 876, Y0 = 276, Y1 = 524, keys = m.items.filter((it) => it.box && it.name[0] === "K"), key = (n) => keys.find((it) => it.name === "K" + n), view = { rx: 20, rz: 0, x: 450, y: (Y0 + Y1) / 2 };
  let W = 0, H = 0, k = 1, D = 1, raf = 0;
  const kick = () => { if (!raf) raf = requestAnimationFrame(tick); };
  function tick() { raf = 0; if (!cv.isConnected || !W) return; const go = m.settle(0, false); m.draw(view, W, H, k, [.5, .5], D, [cv.width, cv.height], 0); if (go) kick(); }
  return {
    size() { const p = cv.parentElement.clientWidth, dpr = Math.min(devicePixelRatio || 1, 2); if (!p) return; W = Math.max(p, 760); k = W / (X1 - X0); H = Math.round((Y1 - Y0) * k * Math.cos(view.rx * m.RAD)); cv.style.width = W + "px"; cv.style.height = H + "px"; cv.width = Math.round(W * dpr); cv.height = Math.round(H * dpr); D = W * 6; kick(); },
    press(n, on) { const it = key(n); if (it) { it.st[0].td = it.st[0].tg = on ? 1 : 0; kick(); } },
    squeeze(n, v) { const it = key(n); if (it && it.st[0].td) { it.st[0].td = 1 + v * .35; kick(); } },
    at(px, py) { const a = view.rx * m.RAD, x = view.x + (px - W / 2) / k, y = view.y + ((py - H / 2) / k + m.KEY * Math.sin(a)) / Math.cos(a), it = keys.find(({ box: [cx, cy, w, h] }) => Math.abs(x - cx) < w + 3 && Math.abs(y - cy) < h + 3); return it ? +it.name.slice(1) : -1; },
  };
}
