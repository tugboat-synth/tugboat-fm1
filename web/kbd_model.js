/* SPDX-License-Identifier: GPL-3.0-only */
/* The keyboards of the editor's Controllers page, all drawn by this one file from their data (assets/controllers/, measured on photos and
 * manuals): put into web/editor.html by web/make_site.py. In 3D with the FM-1's light and materials (fm1_model.js); without WebGL 2, flat.
 * Units: 0.25 mm. The names on them are trademarks (docs/controllers.md), drawn only to show which keyboard it is. */
const KBF = { condensed: "'DIN Alternate', 'Bahnschrift', 'DIN Condensed', 'Arial Narrow', 'Helvetica Neue', Arial, sans-serif", helvetica: "'Helvetica Neue', Helvetica, Arial, sans-serif", humanist: "'Avenir Next', 'Segoe UI', 'Helvetica Neue', Arial, sans-serif" };
const KBWIDE = "'Avenir Next', 'Century Gothic', 'Helvetica Neue', Arial, sans-serif";
const kbLum = (h) => { const [r, g, b] = [1, 3, 5].map((i) => parseInt(h.slice(i, i + 2), 16) / 255); return .3 * r + .59 * g + .11 * b; };
const kbMix = (a, b, k) => "#" + [1, 3, 5].map((i) => Math.round(parseInt(a.slice(i, i + 2), 16) * (1 - k) + parseInt(b.slice(i, i + 2), 16) * k).toString(16).padStart(2, "0")).join("");

/* the names, drawn after photos of the real ones */
const KBN = {
  akai(c, x, y, w, col, bar) {                           /* "AKAI PROFESSIONAL", w wide, 0.284 w high; bar: the ground's colour, PROFESSIONAL in it on a bar of col */
    c.save(); c.translate(x, y); c.scale(w / 1371, w / 1371); c.translate(-97, -130); c.fillStyle = c.strokeStyle = col;
    for (const d of [0, 808]) c.fill(new Path2D(`M${100 + d},395 L${255 + d},130 H${385 + d} L${545 + d},395 H${437 + d} L${412 + d},350 H${238 + d} L${213 + d},395Z M${322 + d},205 L${274 + d},287 H${372 + d}Z`), "evenodd");
    c.fill(new Path2D("M555,130H660V228H690L795,130H910L782,265L960,395H820L690,295H660V395H555Z M1368,130H1468V395H1368Z"));
    if (bar) { c.beginPath(); c.roundRect(88, 416, 1392, 118, [0, 0, 26, 26]); c.fill(); c.strokeStyle = bar; }
    c.lineWidth = bar ? 17 : 23; c.lineJoin = "round"; c.lineCap = "butt";
    const S = (l) => `M${l + 90},443H${l + 12}V474H${l + 82}V504H${l + 3}`, O = (l) => `M${l + 12},443H${l + 90}V504H${l + 12}Z`;
    c.stroke(new Path2D(`M109,515V443H181V482H109 M230,515V443H306V480H230 M278,480L310,515 ${O(340)} M480,515V443H560 M480,478H548 M683,443H602V504H683 M602,474H676 ${S(708)} ${S(828)} M959,432V515 ${O(998)} M1140,515V446L1210,501V432 M1250,515L1295,440L1340,515 M1270,494H1320 M1382,432V504H1462`));
    c.restore();
  },
  /* "MPK" in outline and what follows it, h its capitals' height: words [text, from, width, base, px, weight, colour], in 90ths of h */
  mpk(c, x, y, h, bg, col, words) {
    c.save(); c.translate(x, y); c.scale(h / 90, h / 90); c.translate(-405, -228);
    c.save(); c.beginPath(); c.rect(400, 228, 340, 90); c.clip(); c.lineCap = "butt"; c.lineJoin = "miter"; c.miterLimit = 9;
    for (const d of ["M415,330V244L458.5,302L502,244V330", "M530,330V238H594Q612,238 612,261.5T594,285H533", "M728,216L664,275L728,334", "M642,220V330"])
      for (const [w, k] of [[22, col], [2.8, bg]]) { c.strokeStyle = k; c.lineWidth = w; c.stroke(new Path2D(d)); }
    c.fillStyle = col; c.fillRect(404.5, 228, 27, 4); c.fillRect(485.5, 228, 27, 4); c.fillRect(449, 314, 19, 4); c.restore();
    c.textAlign = "left"; c.textBaseline = "alphabetic";
    for (const [t, a, w, base, px, wt, k] of words) { c.save(); c.fillStyle = k || col; c.font = `${wt} ${px}px ${KBF.helvetica}`; c.translate(a, base); c.scale(w / c.measureText(t).width, 1); c.fillText(t, 0, 0); c.restore(); }
    c.restore();
  },
  /* the MPK2s' numbers, squared, h high: three of them 3.86 h wide */
  num(c, s, x, y, h, col) {
    c.save(); c.translate(x, y); c.scale(h, h); c.strokeStyle = col; c.lineWidth = .285; c.lineCap = "butt"; c.lineJoin = "round"; const a = .143, b = .5, e = .857, l = .143, r = 1.05;
    const D = { 2: `M0,${a}H${r}V${b}H${l}V${e}H1.2`, 5: `M1.2,${a}H${l}V${b}H${r}V${e}H0`, 4: `M${l},0V${b}H${r}M${r},0V1`, 9: `M${r},${b}H${l}V${a}H${r}V${e}H0`, 6: `M1.2,${a}H${l}V${e}H${r}V${b}H${l}`, 1: `M0,${a}H.36V1` };
    for (const q of s) { c.stroke(new Path2D(D[q])); c.translate(q === "1" ? .6 : 1.31, 0); } c.restore();
  },
  novation(c, x, y, w, col) { c.save(); c.fillStyle = col; c.font = `800 100px ${KBF.humanist}`; c.textAlign = "left"; c.textBaseline = "alphabetic"; c.translate(x, y); c.scale(w / c.measureText("novation").width, w / 610); c.fillText("novation", 0, 0); c.restore(); },
  sign_a(c, x, y, h, col) {                              /* Arturia's: an A between brackets, h high */
    c.save(); c.translate(x, y); c.scale(h / 100, h / 100); c.strokeStyle = col; c.lineWidth = 11; c.lineCap = "butt"; c.lineJoin = "round"; c.stroke(new Path2D("M-40,-48Q-84,0 -40,48M40,-48Q84,0 40,48M-36,34L-5,-36Q0,-44 5,-36L36,34M-44,14Q0,24 44,8")); c.restore();
  },
  arturia(c, x, y, w, col) {                             /* "ARTURIA", w wide, 0.134 w high */
    c.save(); c.translate(x, y); c.scale(w / 213, w / 213); c.strokeStyle = col; c.lineWidth = 5.7; c.lineCap = "butt"; c.lineJoin = "round";
    const A = (a) => `M${a + 1},30 L${a + 13.5},2.4 H${a + 17.5} L${a + 30},30 M${a + 6},21.5 H${a + 25}`, R = (a) => `M${a + 2.4},30 V2.4 H${a + 17} Q${a + 24.5},2.4 ${a + 24.5},10.4 T${a + 17},18.4 H${a + 2.4} M${a + 14},18.4 L${a + 24},30`;
    c.stroke(new Path2D(`${A(0)} ${R(37)} M68,2.4H94M81,2.4V30 M102.4,0V17Q102.4,27.6 113.5,27.6T124.6,17V0 ${R(135)} M170.4,0V30 ${A(182)}`)); c.restore();
  },
  /* light and bold words in a row, fitted into w x h; a last one [n] stands in a filled box */
  row(c, x, y, w, h, col, bg, l) {
    const px = h / .716, f = (wt) => { c.font = `${wt} ${px}px ${KBWIDE}`; }; let W = 0; const m = l.map(([t, wt, box]) => { f(wt); const q = c.measureText(t).width * 1.12 + (box ? h * .5 : 0); W += q + (box ? h * .25 : 0); return q; });
    c.save(); c.translate(x, y); c.scale(w / W, 1); c.textBaseline = "alphabetic"; c.textAlign = "left"; let a = 0;
    l.forEach(([t, wt, box], i) => { f(wt); if (box) { a += h * .25; c.fillStyle = col; c.fillRect(a, -h * .12, m[i], h * 1.24); } c.save(); c.translate(a + (box ? h * .25 : 0), h); c.scale(1.12, 1); c.fillStyle = box ? bg : col; c.fillText(t, 0, 0); c.restore(); a += m[i]; }); c.restore();
  },
  emblem(c, x, y, w, h, col) {                           /* Novation's, pressed into the plastic */
    c.save(); c.translate(x, y); c.scale(w, h); c.lineJoin = "round"; c.lineCap = "round"; const hi = kbMix(col, "#ffffff", .12), lo = "#00000066", l = (d, k, t) => { c.strokeStyle = k; c.lineWidth = t; c.stroke(new Path2D(d)); };
    l("M0,.96V.04Q0,0 .04,0H1", lo, .02); l("M.04,1H1", hi, .03); l("M.54,.03L.09,.48L.57,.97L.9,.64Q.97,.53 .9,.4Z", lo, .022); l("M.8,.29L.33,.72", lo, .05); l("M.54,.03L.09,.47", hi, .034); l("M.82,.3L.35,.74", hi, .034); c.restore();
  },
  /* the prints on transport buttons, 24 wide around 0, 0 */
  sign: { stop: "M-6,-6H6V6H-6Z", play: "M-6,-7L8,0L-6,7Z", rec: "M-7,0A7,7 0 1 0 7,0A7,7 0 1 0 -7,0Z",
    loop: ["M-3,6H-6Q-10,6 -10,1T-6,-4H6Q10,-4 10,1T6,6H2", "M5,2L1,6L5,10"], back: ["M-1,-6L-8,0L-1,6", "M8,-6L1,0L8,6"], fwd: ["M1,-6L8,0L1,6", "M-8,-6L-1,0L-8,6"], metro: ["M-6,7L-3,-7H3L6,7Z", "M0,3L7,-6"],
    loopa: ["M-11,1V-1Q-11,-5 -7,-5H8M11,-1V1Q11,5 7,5H-8", "M5,-9L9.5,-5L5,-1M-5,1L-9.5,5L-5,9"], loopn: ["M-7,-3V7H8V-3H-4", "M0,-7.5L-4.5,-3L0,1.5"],
    rew: "M0,-6V6L-10,0ZM11,-6V6L1,0Z", ff: "M0,-6V6L10,0ZM-11,-6V6L-1,0Z", playstop: "M-13,-5H-3V5H-13ZM1,7L3,7L5,-7L3,-7ZM7,-6L16,0L7,6Z",
    up: ["M-6,3L0,-3L6,3"], down: ["M-6,-3L0,3L6,-3"], left: ["M3,-6L-3,0L3,6"], right: ["M-3,-6L3,0L-3,6"] },
  print(c, n, x, y, col, z = 1) { const d = KBN.sign[n]; if (!d) return; c.save(); c.translate(x, y); c.scale(z, z); if (Array.isArray(d)) { c.strokeStyle = col; c.lineWidth = 2; c.lineJoin = c.lineCap = "round"; for (const q of d) c.stroke(new Path2D(q)); } else { c.fillStyle = col; c.fill(new Path2D(d)); } c.restore(); },
};
function kbLogo(c, L, p, size, bg, ink) {                /* p: { logo, x, y, w }, x and y its middle, in units */
  const w = p.w * 4, x = p.x * 4 - w / 2, y = p.y * 4, col = ink(!L.light && p.color || "#f2f2f4"), id = L.id;
  if (p.logo === "maker") { if (/^mpk/.test(id)) KBN.akai(c, x, y - w * .142, w, col, /^mpk2/.test(id) ? bg : ""); else if (/^launch/.test(id)) KBN.emblem(c, x, y - p.h * 2, w, p.h * 4, kbMix(bg, "#ffffff", .16)); else KBN.arturia(c, x, y - w * .07, w, col); return; }
  if (/^mpk2/.test(id)) { const h = w / 7.45, n = size === "61" ? "261" : id === "mpk225" ? "225" : "249"; KBN.mpk(c, x, y - h / 2, h, bg, col, []); KBN.num(c, n, x + h * 3.66, y - h / 2, h, p.rear ? col : "#b3141a"); return; }
  if (/^mpk/.test(id)) { const two = { mpkplus: ["plus", col, 400], mpkplay3: ["play", "#d8303a", 400] }[id], h = w / (two ? 8.74 : 6.2); KBN.mpk(c, x, y - h / 2, h, bg, col, [["mini", 740, 223, 317, 117, 500], ...(two ? [[two[0], 983, 208, 311, 106, two[2], two[1]]] : [])]); return; }
  const l = /^launch/.test(id) ? [["LAUNCH", 700], ["KEY", 400]] : id === "minilab3" ? [["MINI", 700], ["LAB", 400], ["3", 700]] : id === "keylabess3" ? [["KEY", 300], ["LAB", 700], [" ESSENTIAL", 300], [size, 700, 1]] : [["KEY", 300], ["LAB", 700], [size, 700, 1]];
  const h = p.h ? p.h * 4 : id === "keylabess3" ? 12 : w / 6.2; KBN.row(c, x, y - h / 2, w, h, col, bg, l);
}

/* ---- a keyboard's data, of one size and in one finish, as the drawing takes it ---- */
function kbLayout(K, size = "", look = "") {
  const o = (K.sizes || {})[size] || {}, d = { ...K, ...o }, U = 4, b = d.body, k = d.keys, was = new Map(K.controls.map((c) => [c.id, c]));
  d.controls = !o.controls ? K.controls : o.controls.map((c) => { const q = { ...was.get(c.id), ...c }; for (const n in q) if (q[n] === null) delete q[n]; return q; });
  const fin = (b.finishes || {})[look] || {}, make = { ...K.make, ...fin }, body = fin.body || fin.panel || (b.colors || {})[look] || b.color, panel = fin.panel || body, light = kbLum(panel) > .5, u = (v) => v * U;
  const nat = [0, 2, 4, 5, 7, 9, 11], isW = (n) => nat.includes((n + k.low) % 12), W = [], B = []; for (let n = 0; n < k.n; n++) (isW(n) ? W : B).push(n);
  const ww = u(k.w) / W.length, bw = u((k.black || {}).w || (k.size === "mini" ? 9.4 : 12)), off = { 1: -7, 3: 7, 6: -10, 8: 0, 10: 10 }, bx = (k.black || {}).x, keyY = u(k.y), KEYS = Math.min(u(b.panel || k.y), keyY);
  const white = W.map((n, i) => ({ n, x: u(k.x) + i * ww })), black = B.map((n, i) => { const w = white.filter((q) => q.n < n).at(-1); return { n, x: (bx ? u(bx[i]) : (w ? w.x + ww : u(k.x)) + off[(n + k.low) % 12] * ww / 92) - bw / 2 }; });
  const C = d.controls.map((c) => ({ ...c, X: u(c.x), Y: u(c.y), W: u(c.w || c.d), H: u(c.h || c.d), Z: u(c.hgt || 0) })), of = (t) => C.filter((c) => c.k === t), num = (l) => l.sort((p, q) => parseInt(p.id.replace(/\D/g, ""), 10) - parseInt(q.id.replace(/\D/g, ""), 10));
  const L = { id: K.id, name: d.name, size, look, body, panel, fin, make, light, W: u(b.w), D: u(b.d), H: u(b.back || b.h * .8), front: u(b.front || (b.back || b.h * .8) * .78), KEYS, keyY, ww, wl: u(k.h), bw, bl: u((k.black || {}).h || k.h * .62), white, black, b, d, C,
    pads: num(of("pad")), knobs: num(of("knob").filter((c) => /^k\d/.test(c.id))), extra: of("knob").filter((c) => !/^k\d/.test(c.id)), faders: num(of("fader")), wheels: ["bend", "mod"].map((n) => C.find((c) => c.id === n && c.k !== "stick")).filter(Boolean), stick: of("stick")[0], jog: of("jog")[0], buttons: of("button"), lcd: of("screen")[0], prints: d.prints || [], back: d.back || [] };
  L.hull = b.outline && b.outline.flatMap((p, i, a) => { const n = a.length, to = (q) => { const l = Math.hypot(q[0] - p[0], q[1] - p[1]), k = Math.min(22, l * .48) / l; return [p[0] + (q[0] - p[0]) * k, p[1] + (q[1] - p[1]) * k]; }, A = to(a[(i + n - 1) % n]), B = to(a[(i + 1) % n]);   /* its corners, rounded */
    return Array.from({ length: 7 }, (_, j) => { const t = j / 6, f = (v) => ((1 - t) ** 2 * A[v] + 2 * t * (1 - t) * p[v] + t * t * B[v]) * U; return [f(0), f(1)]; }); });
  L.px = !L.lcd ? null : L.lcd.chars ? [L.lcd.chars[0] * 8, L.lcd.chars[1] * 13] : L.lcd.px || [480, 320];
  const ph = L.D * .927 + L.H * .375; L.span = Math.max(L.W + 58, ph / .41); L.ratio = ph / L.span + .024;
  const bs = L.back.filter((q) => q.t), x0 = Math.min(...bs.map((q) => q.x)), x1 = Math.max(...bs.map((q) => q.x)); L.rear = [L.W - u(x0 + x1) / 2, u(Math.max(150, x1 - x0 + 50))];
  /* where the names of what the knobs and faders do can stand: the print there gives way to them */
  const box = (c) => c.k === "fader" ? [c.X - c.W / 2, c.Y - u(c.slot.h) / 2 - 2, c.W, u(c.slot.h) + 4] : [c.X - c.W / 2, c.Y - c.H / 2, c.W, c.H], hit = ([x, y, w, h], [a, e, f, g]) => x < a + f && a < x + w && y < e + g && e < y + h;
  L.box = box; L.cells = [];
  for (const [t, l] of [["k", L.knobs], ["f", L.faders]]) l.forEach((c, i) => {
    if (c.name) { const q = c.name, p = L.prints.filter((r) => r.t && r.x >= q.x && r.x <= q.x + q.w && r.y >= q.y && r.y <= q.y + q.h); L.cells.push({ t, i, x: u(q.x), y: u(q.y), w: u(q.w), h: u(q.h), p, font: (p[0] || {}).font, size: (p[0] || {}).size }); return; }   /* its place is said */
    const near = Math.min(120, ...l.filter((q) => q !== c && Math.abs(q.Y - c.Y) < 20).map((q) => Math.abs(q.X - c.X))) - 5, [, y, , h] = box(c), H = 18, X = c.X - near / 2, there = L.prints.filter((p) => p.t && Math.abs(u(p.x) - c.X) < near / 2);
    const on = (Y) => there.find((p) => Math.abs(u(p.y) - Y) < 15), at = [y + h + 11, y - 11].map((Y) => { const p = on(Y); return [p ? u(p.y) : Y, p]; }).filter(([Y]) => Y > H / 2 && Y + H / 2 < KEYS && !C.some((q) => q !== c && hit([X, Y - H / 2 + 1, near, H - 2], box(q))));
    const [Y, p] = at.find((q) => q[1]) || at[0] || []; if (Y === undefined) return; const gone = p ? there.filter((q) => Math.abs(u(q.y) - Y) < H / 2) : []; L.cells.push({ t, i, x: X, y: Y - H / 2, w: near, h: H, p: gone, font: (p || {}).font || (L.prints.find((q) => q.font) || {}).font, box: !!(p && p.box), size: (p || {}).size });
  });
  return L;
}

/* ---- for each keyboard shown: its solids, how it moves, what is under the pointer ---- */
/* flat faces: a polygon (y, z) drawn out along x */
function kbBar(upload, poly, x0, w, uv = () => [.004, .004]) {
  const P = [], N = [], U = [], I = [], n = poly.length, v = (x, y, z, k) => { P.push(x, y, z); N.push(...k); U.push(...uv(x, y, z)); return P.length / 3 - 1; };
  poly.forEach(([y, z], i) => { const [y2, z2] = poly[(i + 1) % n], l = Math.hypot(y2 - y, z2 - z), k = [0, -(z2 - z) / l, (y2 - y) / l]; const a = v(x0, y, z, k), b = v(x0 + w, y, z, k), c = v(x0 + w, y2, z2, k), d = v(x0, y2, z2, k); I.push(a, b, c, a, c, d); });
  for (const [x, s] of [[x0, -1], [x0 + w, 1]]) { const o = poly.map(([y, z]) => v(x, y, z, [s, 0, 0])); for (let i = 1; i < n - 1; i++) I.push(o[0], o[i], o[i + 1]); }
  return upload(P, N, U, I);
}
/* a plate: a convex outline [x, y] (clockwise as seen from above) from z0 up to z1, its upper edge broken by e */
function kbPlate(upload, poly, z0, z1, e, uv = () => [.004, .004]) {
  const n = poly.length, P = [], N = [], T = [], I = [], v = (x, y, z, k, t) => { P.push(x, y, z); N.push(...k); T.push(...t); return P.length / 3 - 1; }, plain = uv(null);
  const nn = poly.map(([x, y], i) => { const [a, b] = poly[(i + 1) % n], l = Math.hypot(a - x, b - y) || 1; return [(b - y) / l, -(a - x) / l]; });
  const inn = poly.map(([x, y], i) => { const p = nn[(i + n - 1) % n], q = nn[i], k = e / Math.max(.3, 1 + p[0] * q[0] + p[1] * q[1]); return [x - (p[0] + q[0]) * k, y - (p[1] + q[1]) * k]; });
  const soft = (i, j) => { const p = nn[i], q = nn[j]; if (p[0] * q[0] + p[1] * q[1] < .8) return p; const l = Math.hypot(p[0] + q[0], p[1] + q[1]); return [(p[0] + q[0]) / l, (p[1] + q[1]) / l]; };
  poly.forEach((p, i) => { const j = (i + 1) % n, q = poly[j], a = soft(i, (i + n - 1) % n), b = soft(i, j), k = Math.SQRT1_2;
    let s = [v(...p, z0, [...a, 0], plain), v(...q, z0, [...b, 0], plain), v(...q, z1 - e, [...b, 0], plain), v(...p, z1 - e, [...a, 0], plain)]; I.push(s[0], s[1], s[2], s[0], s[2], s[3]);
    s = [v(...p, z1 - e, [...a, 0], plain), v(...q, z1 - e, [...b, 0], plain), v(...inn[j], z1, [b[0] * k, b[1] * k, k], uv(...inn[j])), v(...inn[i], z1, [a[0] * k, a[1] * k, k], uv(...inn[i]))]; I.push(s[0], s[1], s[2], s[0], s[2], s[3]); });
  const o = inn.map(([x, y]) => v(x, y, z1, [0, 0, 1], uv(x, y))); for (let i = 1; i < n - 1; i++) I.push(o[0], o[i], o[i + 1]);
  return upload(P, N, T, I);
}
/* the part of a convex outline with a x + b y <= c */
const kbClip = (poly, a, b, c) => poly.flatMap((p, i) => { const q = poly[(i + 1) % poly.length], s = a * p[0] + b * p[1] - c, t = a * q[0] + b * q[1] - c, k = s / (s - t); return [...(s <= 0 ? [p] : []), ...(s * t < 0 ? [[p[0] + (q[0] - p[0]) * k, p[1] + (q[1] - p[1]) * k]] : [])]; });
/* a prism of n sides with a round foot, as Arturia's knobs are: R wide at z0, T at z1, each face flat, its upper edge broken by e */
function kbFacet(upload, x, y, R, T, z0, z1, n, e) {
  const P = [], N = [], U = [], I = [], v = (p, k) => { P.push(...p); N.push(...k); U.push(.5, .5); return P.length / 3 - 1; }, at = (i, r, z) => { const a = (i + .5) / n * 2 * Math.PI + Math.PI / 2; return [x + r * Math.cos(a), y + r * Math.sin(a), z]; };
  const face = (l) => { const [a, b, c] = l, q = [0, 1, 2].map((i) => b[i] - a[i]), w = [0, 1, 2].map((i) => c[i] - a[i]); let k = [q[1] * w[2] - q[2] * w[1], q[2] * w[0] - q[0] * w[2], q[0] * w[1] - q[1] * w[0]]; const d = Math.hypot(...k) * (k[2] < 0 || (Math.abs(k[2]) < 1e-6 && k[0] * (a[0] - x) + k[1] * (a[1] - y) < 0) ? -1 : 1); k = k.map((t) => t / d); const o = l.map((p) => v(p, k)); for (let i = 1; i < o.length - 1; i++) I.push(o[0], o[i], o[i + 1]); };
  const zf = z0 + (z1 - z0) * .16, M = 8;
  for (let i = 0; i < n; i++) { face([at(i, R, zf), at(i + 1, R, zf), at(i + 1, T + e, z1 - e), at(i, T + e, z1 - e)]); face([at(i, T + e, z1 - e), at(i + 1, T + e, z1 - e), at(i + 1, T, z1), at(i, T, z1)]);
    for (let j = 0; j < M; j++) { const t0 = i + j / M, t1 = i + (j + 1) / M, q = (t) => { const u = t - i, A = at(i, R, zf), B = at(i + 1, R, zf); return [A[0] + (B[0] - A[0]) * u, A[1] + (B[1] - A[1]) * u, zf]; }; face([at(t0, R, z0), at(t1, R, z0), q(t1), q(t0)]); } }
  face(Array.from({ length: n }, (_, i) => at(i, T, z1))); return upload(P, N, U, I);
}
/* a wheel at x, y, its axle at height zc: ribbed (so many a radian; 0: smooth), a hollow for the finger in the middle */
function kbWheel(upload, x, y, zc, R, w, ribs, dip = [.12, 8], deep = 2.6) {
  const P = [], N = [], U = [], I = [], K = 1000, g = dip[0] * 1.3, prof = (a) => { const b = Math.abs(a); return R - dip[1] * Math.exp(-((a / dip[0]) ** 4)) - (ribs && b > g && b < 1.6 ? deep * (.5 - .5 * Math.cos((b - g) * ribs)) ** 2 : 0); };
  for (const [e, dr, nx] of [[0, 5, -.8], [3, 0, 0], [w - 3, 0, 0], [w, 5, .8]]) for (let i = 0; i <= K; i++) { const a = -1.7 + 3.4 * i / K, r = prof(a) - dr, d = (prof(a + .002) - prof(a - .002)) / .004, l = Math.hypot(r, d), s = Math.sin(a), c = Math.cos(a), f = Math.sqrt(1 - nx * nx);
    P.push(x - w / 2 + e, y + r * s, zc + r * c); N.push(nx, f * (s * r - c * d) / l, f * (c * r + s * d) / l); U.push(.5, .5); }
  for (let j = 0; j < 3; j++) for (let i = 0; i < K; i++) { const a = j * (K + 1) + i, b = a + K + 1; I.push(a, b, b + 1, a, b + 1, a + 1); }
  return upload(P, N, U, I);
}
/* m: makeFM1's; L: kbLayout's; names(p): paints the names that change. A canvas width is L.span units, its height L.ratio of that */
function kbModel(m, cv, L, names) {
  m.fx.glow = false;
  for (const it of m.items) if (it.name && it.name[0] === "B") it.st[0].g = it.st[0].tg = it.rest0 ?? .7;
  const BK = new Set(L.black.map((q) => q.n)), by = (n) => m.items.filter((it) => it.name === n || it.knob === n);
  const view = { rx: 22, rz: 0, x: L.W / 2, y: L.D / 2 + 2 };
  let W = 0, H = 0, k = 1, D = 1, raf = 0, rear = null, hot = "";
  const kick = () => { if (!raf) raf = requestAnimationFrame(tick); };
  function tick() {
    raf = 0; if (!cv.isConnected || !W) return;
    let go = m.settle(0, false);
    for (const it of m.items) { const s = it.st[0]; if (it.rolling && it.to !== undefined && Math.abs(it.to - it.roll[2]) > .002) { it.roll[2] += (it.to - it.roll[2]) * .35; go = true; }
      if (it.goal) { const d = [0, 1].map((i) => it.goal[i] - it.lean[i]); if (Math.hypot(...d) > .15) { it.lean = it.lean.map((v, i) => v + d[i] * .4); go = true; } else { it.lean = it.goal; it.goal = null; } }
      if (it.lamp !== undefined) it.glowCol = s.td ? it.on : it.off; }
    m.draw(view, W, H, k, [.5, .5], D, [cv.width, cv.height], 0); if (go) kick();
  }
  const lean = (f, x, y) => { for (const it of m.items) if (f(it)) it.goal = [x * (it.stick || 1), y * (it.stick || 1)]; kick(); };
  return {
    L, m,
    size() { const w = cv.parentElement.clientWidth, dpr = Math.min(devicePixelRatio || 1, 2); if (!w) return; W = w; H = Math.round(w * L.ratio); cv.style.height = H + "px"; cv.width = Math.round(W * dpr); cv.height = Math.round(H * dpr); k = W / L.span; D = Math.max(W, 500) * 6; if (raf) cancelAnimationFrame(raf); tick(); },   /* (drawn at once: a canvas of another size is empty) */
    free() { if (raf) cancelAnimationFrame(raf); raf = 1; W = 0; const x = m.gl.getExtension("WEBGL_lose_context"); if (x) x.loseContext(); },   /* (it is not drawn again) */
    zone(f) { for (const it of m.items) if (it.name && it.name[0] === "N") { const n = +it.name.slice(1); it.z = [f(n, BK.has(n))]; } kick(); },   /* f(key, a black one) -> a colour, or "" */
    edge(n) { const q = L.white.find((q) => q.n === n) || L.black.find((q) => q.n === n); return n <= 0 ? 0 : q ? .5 + (q.x - L.W / 2) / L.span : 1; },   /* where key n begins, 0..1 */
    near(px) { const x = view.x + (px - W / 2) / k, a = [...L.white.map((q) => [q.n, q.x + L.ww / 2]), ...L.black.map((q) => [q.n, q.x + L.bw / 2])]; return a.reduce((p, q) => (Math.abs(q[1] - x) < Math.abs(p[1] - x) ? q : p))[0]; },
    program(p) { names(p); by("Bbank").forEach((it) => { it.glowCol = p.tint; it.st[0].tg = 1; }); p.pads.forEach((x, i) => by("L" + i).forEach((it) => { it.off = x.off; it.on = x.on; it.st[0].tg = .8; })); kick(); },
    press(n, on) { for (const it of [...by(n), ...(n[0] === "P" ? by("L" + n.slice(1)) : [])]) { it.st[0].td = on ? 1 : 0; it.st[0].tg = n[0] === "B" ? on ? 1 : it.rest0 ?? .7 : it.lamp !== undefined ? on ? 1 : .8 : 0; } kick(); },
    light(n, col) { for (const it of by(n)) { it.glowCol = col && !it.amber ? col : it.glow0; it.rest0 = it.st[0].tg = col ? 1 : it.low ?? .35; } kick(); },   /* a button's print; none: dim */
    turn(i, d, v) { for (const it of by(i === "J" ? "ENC" : typeof i === "string" ? i : "K" + i)) if (it.knob) it.st[0].ta = it.pot && v !== undefined ? (v - .5) * 4.7 : it.st[0].ta + d * .26; kick(); },   /* v, 0..1: where a knob with a pointer stands */
    fade(i, v) { const c = L.faders[i]; if (c) lean((it) => it.fader === i, 0, (.5 - v) * c.travel * 4); },          /* a fader, v: 0..1 */
    wheel(i, v) { const c = L.wheels[i]; if (!c) return; if (c.k === "strip") { lean((it) => it.strip === i, 0, -v * (c.H / 2 - 12)); return; } for (const it of m.items) if (it.wheel === i) it.to = v * .34; kick(); },          /* v: -1..1; away from you is up */
    stick(x, y) { lean((it) => it.stick, x * 9, -y * 9); },
    squeeze(n, v) { for (const it of [...by(n), ...by("L" + n.slice(1))]) if (it.st[0].td) it.st[0].td = 1 + v * .7; kick(); },        /* a pad pressed in */
    oct(n) { for (const [b, on] of [["oct-", n < 0], ["oct+", n > 0]]) for (const c of L.buttons) if (c.job === b) for (const it of by("B" + c.id)) it.rest0 = it.st[0].tg = on ? 1 : it.low ?? .35; kick(); },   /* the side it is shifted to lights */
    hover(id) { if (id === hot) return; for (const it of m.items) if (it.cid) { if (it.cid === hot) it.z = null; else if (it.cid === id) it.z = [kbMix(it.col || "#1b1b1e", "#ffffff", .2)]; } hot = id; kick(); },   /* a finger on it */
    kick,
    at(px, py) {                                         /* what is under the pointer (CSS pixels in the canvas) */
      const on = (z) => { const u = (px - W / 2) / D, q = -(py - H / 2) / D, a = view.rx * m.RAD, c = Math.cos(a), s = Math.sin(a), Z = z * k, Yy = (q * D - q * c * Z - s * Z) / (c - q * s); return [view.x + u * (D + s * Yy - c * Z) / k, view.y - Yy / k]; };
      const box = (x, y, w, h, X, Y) => X >= x && X <= x + w && Y >= y && Y <= y + h, mid = (c, p, g = 0) => box(c.X - c.W / 2 - g, c.Y - c.H / 2 - g, c.W + 2 * g, c.H + 2 * g, ...p), R = (l, n, f) => { const i = l.findIndex(f); return i < 0 ? null : { [n]: i, c: l[i] }; };
      const p = (z) => on(z), top = (c) => Math.hypot(...p(c.Z).map((v, i) => v - [c.X, c.Y][i])) < c.W / 2 + 4;
      if (L.jog && top(L.jog)) return { jog: true, c: L.jog }; if (L.stick && top(L.stick)) return { stick: true, c: L.stick };
      const p3 = p(30), p2 = p(20), p1 = p(12), S = L.wheels.findIndex((c) => c.k === "strip" && mid(c, p(0), 6));
      if (S >= 0) { const c = L.wheels[S]; return { wheel: S, c, u: Math.max(0, Math.min(1, .5 - (p(0)[1] - c.Y) / (c.H - 24))) }; }   /* (a strip: where on it) */
      return R(L.knobs, "knob", top) || R(L.extra, "extra", top) || R(L.faders, "fader", (c) => box(c.X - c.W / 2 - 4, c.Y - c.slot.h * 2 - 10, c.W + 8, c.slot.h * 4 + 20, ...p3)) || R(L.wheels, "wheel", (c) => mid(c, c.k === "strip" ? p(0) : p2, 6)) || R(L.pads, "pad", (c) => mid(c, p1))
        || L.buttons.filter((c) => mid(c, p1, 3)).map((c) => ({ button: c.id, c }))[0] || (() => { if (!L.lcd || !mid(L.lcd, p(1))) return null; const [x, y] = p(1), c = L.lcd; return { lcd: [(x - c.X) / c.W + .5, (y - c.Y) / c.H + .5], c }; })()
        || (() => { let q = on(-3); const b = L.black.find((c) => box(c.x, L.keyY, L.bw, L.bl, ...q)); if (b) return { key: b.n }; q = on(-22); const w = L.white.find((c) => box(c.x, L.keyY, L.ww, L.wl, ...q)); return w ? { key: w.n } : null; })();
    },
    rear(out) {                                          /* its back, for the picture of the cable: drawn once into another canvas */
      const w = Math.round(out.getBoundingClientRect().width), dpr = Math.min(devicePixelRatio || 1, 2); if (!w || rear === w) return; rear = w;
      const h = Math.round(w * .3), kk = w / L.rear[1]; cv.width = Math.round(w * dpr); cv.height = Math.round(h * dpr); const px = [cv.width, cv.height];
      m.draw({ rx: 84, rz: 180, x: L.rear[0], y: 0 }, w, h, kk, [.5, .5 - L.H * kk / h * .5], Math.max(w, 500) * 3.2, px, 0);
      out.width = px[0]; out.height = px[1]; out.style.aspectRatio = `${w} / ${h}`; out.getContext("2d").drawImage(cv, 0, 0); this.size();
    },
    rearNew() { rear = null; },
  };
}
const kbSame = (a, b) => { const f = (s) => s.replace(/[^\w+-]/g, "").toLowerCase(); return !!f(a) && f(a) === f(b); };
/* what stands on a button itself: its sign or its word, unless that is printed beside it */
const kbCap = (L, c) => (c.sign ? { sign: c.sign } : c.label && !L.prints.some((p) => p.t && kbSame(p.t, c.label.split("|")[0]) && Math.hypot(p.x - c.x, p.y - c.y) < 14) ? { t: c.label } : c.sign ? { sign: c.sign } : null);
const KBLIT = { white: "#f2f2f6", red: "#ff3040", green: "#22ff7a", amber: "#ffae00", rgb: "#f2f2f6" };

/* what a keyboard is made of is said in its file ("make", and a finish's own): see .claude/skills/controller/format.md */
/* ---- in 3D ---- */
function makeKbd(cv, logo, L) {
  const MK = L.make, CLEAR = [6, 6, 6.4];                /* white, frosted silicone: how far light gets into it */
  const T = document.createElement("canvas"); T.width = 1024; T.height = 1280;   /* what changes: the pads', knobs' and faders' names */
  const c2 = T.getContext("2d"), panel = L.panel, YEL = "#ffc618", vivid = (c) => { const v = [1, 3, 5].map((i) => parseInt(c.slice(i, i + 2), 16)); return Math.max(...v) - Math.min(...v) > 80; }, ink = (c) => (Math.abs(kbLum(c) - kbLum(panel)) < .28 && !vivid(c) ? L.light ? "#26262a" : "#f4f4f6" : c);
  const words = (c, s, x, y, px, gap = px, w = 600, f = KBF.condensed) => { const l = s.split("|"); c.font = `${w} ${px}px ${f}`; c.textAlign = "center"; c.textBaseline = "middle"; l.forEach((q, i) => c.fillText(q, x, y + (i - (l.length - 1) / 2) * gap)); };
  const boxed = (c, s, x, y, px, f, col) => { c.font = `500 ${px}px ${f}`; const w = c.measureText(s).width + px * 1.1; c.strokeStyle = col; c.lineWidth = 1; c.beginPath(); c.roundRect(x - w / 2, y - px * .62, w, px * 1.24, px * .22); c.stroke(); c.fillStyle = col; words(c, s, x, y + px * .06, px, px, 500, f); };
  const FN = KBF[MK.font] || KBF.condensed, padW = 240, padAt = (i) => { const c = L.pads[i]; return [(i & 3) * 250, (i >> 2) * 250, padW, Math.min(240, padW * c.H / c.W)]; }, cellAt = (i) => [(i & 3) * 256 + 4, 1006 + (i >> 2) * 52, 248, 46];
  const print = (c, p, col = ink(p.color || "#f4f4f6")) => {                     /* one of its own prints, in units */
    const f = KBF[p.font] || KBF.condensed, px = p.size * 4 / .74, x = p.x * 4, y = p.y * 4; c.fillStyle = c.strokeStyle = col;
    if (p.box) { boxed(c, p.t, x, y, px, f, col); return; }
    c.font = `500 ${px}px ${f}`; c.textAlign = p.align || "center"; c.textBaseline = "middle"; if (p.t) c.fillText(p.t, x, y + px * .05); if (p.sign) KBN.print(c, p.sign, x, y, col, p.size / 3);
  };
  let shown = null, grit = null;
  const noise = () => { if (grit) return grit; const n = grit = document.createElement("canvas"); n.width = n.height = 128; const c = n.getContext("2d"), d = c.createImageData(128, 128); let v = 7; for (let i = 0; i < d.data.length; i += 4) { v = v * 16807 % 2147483647; d.data[i] = d.data[i + 1] = d.data[i + 2] = v & 1 ? 255 : 0; d.data[i + 3] = (v >> 8) % (L.light ? 4 : 7); } c.putImageData(d, 0, 0); return n; };   /* a panel's fine grain */
  function names(p) {                                    /* p: { pads: [{ name, off }], knobs: [name], faders: [name], bank, tint, sel } */
    shown = p; c2.fillStyle = panel; c2.fillRect(0, 0, 1024, 1280); c2.fillStyle = c2.createPattern(noise(), "repeat"); c2.fillRect(0, 1000, 1024, 280); const rubber = MK.pads || "#1b1b1e";
    p.pads.forEach((q, i) => { if (!L.pads[i]) return; const [x, y, w, h] = padAt(i), s = q.name, face = L.pads[i].lit === "face", bg = face ? kbMix(q.off, "#ffffff", .25) : rubber, dark = kbLum(bg) > .45; c2.fillStyle = p.sel === i ? kbMix(bg, dark ? "#000000" : "#ffffff", .16) : bg; c2.fillRect(x, y, w, h);
      if (face) { const g = c2.createRadialGradient(x + w / 2, y + h / 2, 0, x + w / 2, y + h / 2, w * .72); g.addColorStop(0, "#ffffff59"); g.addColorStop(.6, "#ffffff26"); g.addColorStop(1, "#ffffff00"); c2.fillStyle = g; c2.fillRect(x, y, w, h); }   /* lit from below, brightest in the middle */
      const mk = MK.padMark && (MK.padMark.pre ? MK.padMark.pre + (i + 1) : L.pads[i].label || L.pads[i].sign), z1 = w / L.pads[i].W;   /* what is printed on the pad itself */
      if (mk) { const m = MK.padMark, px = m.size * 4 / .74 * z1, cx = x + m.x * 4 * z1, cy = y + m.y * 4 * z1; c2.fillStyle = c2.strokeStyle = m.lit ? q.off : "#ededf0"; if (KBN.sign[mk]) KBN.print(c2, mk === "loop" && MK.loop || mk, cx, cy, c2.fillStyle, px / 15); else { c2.font = `600 ${px}px ${FN}`; c2.textAlign = m.align || "left"; c2.textBaseline = "middle"; c2.fillText(mk, cx, cy); } }
      const px = s.length > 8 && !s.includes(" ") ? 42 : 50; c2.fillStyle = dark ? "#1b1b1e" : "#ededf0"; if (p.bank && !dark) { c2.fillStyle = p.tint; words(c2, s.replace(" ", "|"), x + w / 2, y + h / 2, px, 52, 600, FN); c2.fillStyle = "#ffffff8c"; } words(c2, s.replace(" ", "|"), x + w / 2, y + h / 2, px, 52, 600, FN); });   /* bank B: its names tinted */
    L.cells.forEach((q, j) => { const [x, y, w, h] = cellAt(j), z = w / q.w, s = ((q.t === "k" ? p.knobs : p.faders) || [])[q.i]; c2.save(); c2.beginPath(); c2.rect(x, y, w, h); c2.clip(); c2.translate(x, y); c2.scale(z, h / q.h); const col = L.light ? "#26262a" : "#f4f4f6";
      if (!s || s === "-") { c2.translate(-q.x, -q.y); for (const r of q.p) print(c2, r); } else { const f = KBF[q.font] || FN, px = Math.min(14, Math.max(10.5, (q.size || 2.3) * 5.7)); c2.font = `600 ${px}px ${f}`; const k = Math.min(1, (q.w - (q.box ? 18 : 3)) / c2.measureText(s).width); c2.translate(q.w / 2, q.h / 2 + .5); c2.scale(k, 1); if (q.box) boxed(c2, s, 0, 0, px, f, col); else { c2.fillStyle = col; words(c2, s, 0, .5, px, px, 600, f); } }
      c2.restore(); });
    m.more(T);
  }
  const m = makeFM1(cv, logo, 1, {
    gain: .87, sun: [-.1, .5, .86],                     /* a big, high lamp, as in the makers' photographs: short, soft shadows */
    size: [L.W, L.D, L.H], cellY: 0,                     /* (set in build) */
    build(g) {
      const { A, AW, nr, surface, rrect, solid, quad, upload, add, SQUISH, CLICK, SILICONE, PLASTIC, STEEL } = g, H = L.H, b = L.b, cw = (b.cheeks && !b.cheeks.inset && !b.cheeks.y ? b.cheeks.w : 0) * 4, wood = b.cheeks && b.cheeks.material === "wood" && !b.cheeks.inset;
      const x0 = L.white[0].x - 1, x1 = L.white.at(-1).x + L.ww + 1, side = x0 - cw > 110, PD = side ? L.D : L.KEYS, S = Math.min(2.4, (AW - 4) / L.W, 1750 / PD);
      /* ---- the panel's print */
      surface(0, 0, L.W * S, PD * S, panel);
      A.fillStyle = A.createPattern(noise(), "repeat"); A.fillRect(0, 0, L.W * S, PD * S);
      A.save(); A.beginPath(); A.rect(0, 0, L.W * S, PD * S); A.clip(); A.scale(S, S);
      const inkAt = (p) => { const z = (b.zones || []).find((z) => p.x > z.x && p.x < z.x + z.w && p.y > z.y && p.y < z.y + z.h && z.w < b.w * .9); return z && !(L.light && z.colorWhite) ? p.color || "#f4f4f6" : ink(p.color || "#f4f4f6"); };
      for (const z of b.zones || []) if (z.w < b.w * .9) { A.fillStyle = L.light && z.colorWhite || z.color; const deep = z.h * 4 > L.KEYS * .95; rrect(A, z.x * 4, z.y * 4, z.w * 4, z.h * 4, deep ? 0 : 5); A.fill(); if (deep) { A.fillStyle = L.light ? "#00000030" : "#0009"; A.fillRect(z.x * 4 - 2, 0, 2.6, L.KEYS); A.fillRect((z.x + z.w) * 4 - .6, 0, 2.6, L.KEYS); } }
      for (const [x, y, w, h] of b.dots || []) for (let j = 0; j * 2 < h; j++) for (let i = 0; i * 2 < w; i++) { const X = (x + i * 2) * 4, Y = (y + j * 2) * 4; if ((b.zones || []).some((z) => X > z.x * 4 && X < (z.x + z.w) * 4 && Y > z.y * 4 && Y < (z.y + z.h) * 4 && z.w < b.w * .9)) continue; A.fillStyle = "#00000085"; A.beginPath(); A.arc(X, Y, 1.55, 0, 7); A.fill(); A.fillStyle = "#ffffff12"; A.beginPath(); A.arc(X, Y + 1.5, 1.2, 0, 7); A.fill(); }   /* dots pressed into it, 2 mm apart */
      for (const l of b.lines || []) { if (Array.isArray(l)) { A.strokeStyle = MK.hair || (L.light ? "#0000002e" : "#ffffff2a"); A.lineWidth = 1.2; A.beginPath(); A.moveTo(l[0] * 4, l[1] * 4); A.lineTo(l[2] * 4, l[3] * 4); A.stroke(); } else { rrect(A, l.x * 4, l.y * 4, l.w * 4, l.h * 4, l.r * 4); if (l.color) { A.fillStyle = l.color; A.fill(); } if (l.line) { A.strokeStyle = l.line; A.lineWidth = l.lw * 4; A.stroke(); } } }
      for (const l of b.leds || []) { A.fillStyle = kbMix(l.color, "#000000", .5); A.beginPath(); A.arc(l.x * 4, l.y * 4, l.d * 2, 0, 7); A.fill(); }
      const dark = (x, y, w, h, r) => { rrect(A, x - w / 2, y - h / 2, w, h, r); A.fillStyle = "#030304"; A.fill(); };
      for (const c of L.wheels) if (c.k === "wheel") { if (b.edge) { A.strokeStyle = b.edge; A.lineWidth = 5; rrect(A, c.X - c.W / 2 - 1, c.Y - c.H / 2 - 1, c.W + 2, c.H + 2, 5); A.stroke(); } dark(c.X, c.Y, c.W, c.H, 6); }
        else { const x = c.X - c.W / 2, y = c.Y - c.H / 2; A.save(); rrect(A, x, y, c.W, c.H, 5); A.fillStyle = kbMix(panel, "#000000", L.light ? .02 : .14); A.fill(); A.clip();   /* a strip: a shallow trough of the panel's own plastic */
          let g = A.createLinearGradient(0, y, 0, y + 14); g.addColorStop(0, L.light ? "#0000001c" : "#00000080"); g.addColorStop(1, "#0000"); A.fillStyle = g; A.fillRect(x, y, c.W, 14); for (const [a, b_] of [[x, x + 7], [x + c.W, x + c.W - 7]]) { g = A.createLinearGradient(a, 0, b_, 0); g.addColorStop(0, L.light ? "#00000014" : "#00000058"); g.addColorStop(1, "#0000"); A.fillStyle = g; A.fillRect(x, y, c.W, c.H); }
          if (MK.strip === "lip") { A.fillStyle = kbMix(panel, "#ffffff", .42); A.beginPath(); A.moveTo(x + 5, y + c.H - 15); A.lineTo(x + c.W - 5, y + c.H - 15); A.lineTo(x + c.W, y + c.H); A.lineTo(x, y + c.H); A.fill(); } else { A.fillStyle = L.light ? "#ffffffb0" : "#ffffff3a"; A.fillRect(x + 4, y + c.H - 1.6, c.W - 8, 1.6); } A.restore(); }
      if (L.stick) { A.fillStyle = "#050506"; A.beginPath(); A.arc(L.stick.X, L.stick.Y, (L.stick.well || 24) * 2, 0, 7); A.fill(); A.strokeStyle = "#ffffff14"; A.lineWidth = 1.4; A.stroke(); }
      for (const c of L.faders) { dark(c.X, c.Y, c.slot.w * 4, c.slot.h * 4, c.slot.w * 2); if (MK.scale) { A.fillStyle = MK.scale; for (let i = 0; i <= 10; i++) for (const s of [-1, 1]) A.fillRect(c.X + s * 24 - 13, c.Y - c.travel * 2 + i * c.travel * .4, 26, 1.4); } }
      for (const c of L.C) if (c.ring && !Array.isArray(c.ring) && b.edge) { A.strokeStyle = b.edge; A.fillStyle = b.edge; A.beginPath(); if (c.k === "pad") A.roundRect(c.X - c.ring * 2, c.Y - c.ring * 2, c.ring * 4, c.ring * 4, 8); else A.arc(c.X, c.Y, c.ring * 2, 0, 7); A.fill(); }
      if (b.speaker) { const s = b.speaker, X = s.x * 4, Y = s.y * 4; A.fillStyle = s.color; A.beginPath(); A.arc(X, Y, s.d * 2, 0, 7); A.fill(); A.fillStyle = "#050506"; const q = 7.6; for (let j = -20; j <= 20; j++) for (let i = -20; i <= 20; i++) { const x = (i + (j & 1) / 2) * q, y = j * q * .866; if (Math.hypot(x, y) < s.grille * 2 - 3) { A.beginPath(); A.arc(X + x, Y + y, 2.5, 0, 7); A.fill(); } } }
      const gone = new Set(L.cells.flatMap((c) => c.p)), rims = [...L.prints.filter((p) => p.frame).map((p) => p.frame.map((v) => v * 4)), ...(b.lines || []).filter((l) => l.line).map((l) => [l.x * 4, l.y * 4, l.w * 4, l.h * 4])];
      if (L.pads[0] && MK.padMark) for (const p of L.prints) if (p.t && L.pads.some((c) => Math.abs(p.x * 4 - c.X) < c.W / 2 && Math.abs(p.y * 4 - c.Y) < c.H / 2)) gone.add(p);
      for (const p of [...L.prints].sort((p, q) => !!p.t - !!q.t)) {
        if (p.t && !p.box && !p.logo) { const x = p.x * 4, y = p.y * 4; if (rims.some(([a, e, w, h]) => x > a && x < a + w && (Math.abs(y - e) < p.size * 2 || Math.abs(y - e - h) < p.size * 2))) { A.font = `500 ${p.size * 4 / .74}px ${KBF[p.font] || KBF.condensed}`; const w = A.measureText(p.t).width + 10; A.fillStyle = panel; A.fillRect(x - w / 2, y - 4, w, 8); } }   /* a word on a frame's line: the line stops for it */
        if (p.logo) { const z = (b.zones || []).find((z) => p.x > z.x && p.x < z.x + z.w && p.y > z.y && p.y < z.y + z.h && z.w < b.w * .9); kbLogo(A, L, p, L.size, z ? L.light && z.colorWhite || z.color : panel, (c) => (p.color && !L.light ? p.color : inkAt({ ...p, color: L.light && c === p.color ? undefined : c }))); continue; }
        if (gone.has(p)) continue; const col = p.faint && L.light ? kbMix(panel, inkAt(p), .34) : inkAt(p);
        if (p.t || p.sign) print(A, p, col); A.strokeStyle = A.fillStyle = col; A.lineWidth = (p.width || (p.line || p.frame || p.wedge ? p.w > 5 ? .3 : p.w : 0) || .3) * 4; if (p.wedge) A.lineWidth = 1;
        if (p.line) { A.beginPath(); A.moveTo(p.line[0] * 4, p.line[1] * 4); A.lineTo(p.line[2] * 4, p.line[3] * 4); A.stroke(); }
        if (p.frame) { A.beginPath(); A.roundRect(...p.frame.map((v) => v * 4), (p.r || 1) * 4); A.stroke(); }
        if (p.wedge) { const x = p.x * 4, y = p.y * 4, w = p.w * 2, h = p.h * 2; A.beginPath(); if (p.wedge === "both") { A.moveTo(x - w, y - h); A.lineTo(x + w, y - h); A.lineTo(x - w, y + h); A.lineTo(x + w, y + h); } else { A.moveTo(x - w, y - h); A.lineTo(x + w, y - h); A.lineTo(x, y + h); } A.closePath(); A.stroke(); }
      }
      A.restore();
      /* ---- behind, as seen from there */
      const by = PD * S + 12, W = L.W, X = (x) => x * 4, Y = H * .52; surface(0, by, W * S, H * S, L.body); A.save(); A.beginPath(); A.rect(0, by, W * S, H * S); A.clip(); A.translate(0, by); A.scale(S, S);
      const ring = (x, y, r, c = "#08080a") => { A.beginPath(); A.arc(x, y, r, 0, 7); A.fillStyle = c; A.fill(); }, BI = kbLum(L.body) > .5 ? "#26262a" : "#e9e9ee";
      if (b.backPanel) { const q = b.backPanel; A.fillStyle = q.color; rrect(A, X(q.x), H * .2, q.w * 4, H * .8, 4); A.fill(); }
      for (const q of L.d.rear || []) { const x = (q.x < 0 ? b.w + q.x : q.x) * 4, y = H * .5, w = q.w * 4, ground = L.body; if (q.t) { A.fillStyle = BI; words(A, q.t, x, y + q.y * 4, q.size * 5.4, 0, 500, FN); } else if (q.logo === "sign") KBN.sign_a(A, x, y, q.h * 4, BI); else if (q.logo === "novation") KBN.novation(A, x - w / 2, y + w * .06, w, "#c9c9ce"); else kbLogo(A, L, { ...q, rear: true, x: x / 4, y: y / 4, color: BI }, L.size, ground, (c) => c); }
      const out = L.d.midiOut ? L.back.find((q) => /midi out/i.test(q.t || "")) : L.back.find((q) => q.k === "usb");
      for (const q of L.back) { const x = X(q.x), r = q.d * 2; if (q === out) ring(x, Y, q.k === "usb" ? 24 : r + 6, YEL);
        if (q.k === "din") { ring(x, Y, r, "#2e2f34"); ring(x, Y, r * .84); for (let i = 0; i < 5; i++) { const a = Math.PI * (i / 4); ring(x + r * .5 * Math.cos(a), Y - r * .5 * Math.sin(a) + 3, r * .09, "#a4a4ac"); } }
        else if (q.k === "usb") { const w = q.d > 10 ? [44, 40, 3] : [36, 13, 6.5]; rrect(A, x - w[0] / 2, Y - w[1] / 2, w[0], w[1], w[2]); A.fillStyle = "#9a9aa2"; A.fill(); rrect(A, x - w[0] / 2 + 3, Y - w[1] / 2 + 3, w[0] - 6, w[1] - 6, w[2] / 2); A.fillStyle = "#040405"; A.fill(); }
        else if (q.k === "lock") { rrect(A, x - 6, Y - 13, 12, 26, 2); A.fillStyle = "#030304"; A.fill(); }
        else if (q.k === "switch") { rrect(A, x - r * .7, Y - r, r * 1.4, r * 2, 4); A.fillStyle = "#040405"; A.fill(); rrect(A, x - r * .5, Y - r * .8, r, r * 1.6, 3); A.fillStyle = "#26262b"; A.fill(); }
        else if (q.k === "power") { ring(x, Y, r, "#1b1b1f"); ring(x, Y, r * .75); ring(x, Y, r * .25, "#a4a4ac"); } else { ring(x, Y, r + 2, "#8d8d95"); ring(x, Y, r); }
        if (q.t) { const room = Math.min(400, ...L.back.filter((p) => p !== q && p.t).map((p) => Math.abs(X(p.x) - x))) - 6; A.font = `600 12px ${FN}`; const l = []; for (const t of q.t.toUpperCase().split(" ")) { const a = l.length && l.at(-1) + " " + t; if (a && A.measureText(a).width < room) l[l.length - 1] = a; else l.push(t); }   /* as many lines as it takes to stay clear of the next one */
          const px = Math.min(12, 12 * room / Math.max(...l.map((t) => A.measureText(t).width))); A.fillStyle = BI; words(A, l.join("|"), x, Math.max(l.length * px / 2 + 2, Y - (q.k === "usb" ? 16 : r) - 5 - l.length * px / 2), px, px, 600, FN); } }
      A.restore(); const R_TOP = nr(0, 0, W * S, PD * S), R_BACK = nr(0, by, W * S, H * S);
      /* ---- spun metal, wood, moulded plastic */
      const ty = Math.ceil(by + H * S + 10), spin = (x, stops, base) => { const w = 300; surface(x, ty, w, w, base); const c = A.createConicGradient(-.35, x + w / 2, ty + w / 2); stops.forEach(([p, k]) => c.addColorStop(p, k)); A.fillStyle = c; A.beginPath(); A.arc(x + w / 2, ty + w / 2, w / 2, 0, 7); A.fill();
        for (let r = 6; r < w / 2; r += 3) { A.strokeStyle = r % 2 ? "#00000022" : "#ffffff12"; A.lineWidth = 1; A.beginPath(); A.arc(x + w / 2, ty + w / 2, r, 0, 7); A.stroke(); } return nr(x, ty, w, w); };
      const dim = spin(0, [[0, "#77777e"], [.07, "#2a2a2e"], [.2, "#161619"], [.36, "#26262a"], [.45, "#4c4c52"], [.53, "#8a8a92"], [.6, "#2c2c30"], [.72, "#151517"], [.88, "#232327"], [1, "#77777e"]], "#0d0d0f");
      const steel = spin(310, [[0, "#ffffff"], [.09, "#9a9aa0"], [.2, "#d6d6da"], [.3, "#8c8c92"], [.42, "#b4b4ba"], [.5, "#ffffff"], [.6, "#96969c"], [.72, "#cfcfd4"], [.85, "#88888e"], [1, "#ffffff"]], "#8a8a90");
      const TX = 640, TW = 1000, WT = 60, WH = 230, sideCol = (b.cheeks && b.cheeks.color) || "#8f5a2c";
      const board = wood && (() => { const x = TX, y = ty; let v = 11; const r = () => (v = v * 16807 % 2147483647) / 2147483647; surface(x, y, TW, WT + WH, MK.wood || "#8f5a2c"); A.save(); A.beginPath(); A.rect(x, y, TW, WT + WH); A.clip();   /* oiled: above, the board's narrow face; below, its side, where the pores run in long arches */
        const vein = (yy, k, c, w) => { A.strokeStyle = c; A.lineWidth = w; A.beginPath(); for (let i = 0; i <= 50; i++) { const u = i / 50, d = (u - .42) * 2.1, q = y + (yy < WT ? yy + Math.sin(u * 5 + k) * 2.2 : WT + (yy - WT) + 74 * k * (1 - Math.exp(-d * d * 1.7)) + Math.sin(u * 9 + yy) * 1.6); A[i ? "lineTo" : "moveTo"](x + u * TW, q); } A.stroke(); };
        for (let i = 0; i < 70; i++) { const c = r() < .55 ? `rgba(74,38,12,${(.1 + r() * .22).toFixed(2)})` : `rgba(214,150,84,${(.07 + r() * .16).toFixed(2)})`; vein(r() * WT, r() * 6, c, .8 + r() * 3); }
        for (let i = -26; i < 74; i++) { const yy = WT + (i + r() * .7) * (WH / 48), k = 1 - Math.abs(i - 24) / 70; for (const [c, w] of [["rgba(82,42,14,.34)", 2.6], ["rgba(220,156,90,.16)", 1.4]]) if (yy > WT - 90) vein(Math.max(WT + .1, yy), k, c, w * (.6 + r() * .8)); }
        A.lineCap = "round"; for (let i = 0; i < 2600; i++) { const px = x + r() * TW, py = y + r() * (WT + WH), l = 4 + r() * 15; A.strokeStyle = `rgba(48,22,6,${(.14 + r() * .32).toFixed(2)})`; A.lineWidth = .5 + r() * .8; A.beginPath(); A.moveTo(px, py); A.lineTo(px + l, py + (r() - .5) * 1.4); A.stroke(); }
        A.save(); A.translate(x + TW * .845, y + WT + 62); A.globalAlpha = .78; KBN.arturia(A, 0, 0, 150, "#2a1405"); A.restore(); A.restore(); return nr(x, y, TW, WT + WH); })();
      const grain = (() => { const x = TX, y = ty, w = TW, h = 160; if (wood || !cw) return null; surface(x, y, w, h, sideCol); let v = 5; const r = () => (v = v * 16807 % 2147483647) / 2147483647; A.save(); A.beginPath(); A.rect(x, y, w, h); A.clip();   /* spark-eroded: a fine, even grain */
        for (let i = 0; i < 26000; i++) { A.fillStyle = r() < .55 ? `rgba(40,0,0,${(.02 + r() * .08).toFixed(3)})` : `rgba(255,190,180,${(.02 + r() * .07).toFixed(3)})`; A.beginPath(); A.arc(x + r() * w, y + r() * h, .5 + r() * 1.1, 0, 7); A.fill(); } A.restore(); return nr(x, y, w, h); })(), GR = (x, y, z) => [Math.min(.99, Math.max(.01, y / L.D)), .02 + .96 * Math.abs((x * 1.7 - z) % 150) / 150];
      g.cellY(ty + 312); const cell = g.cell;
      /* ---- the case: the panel, the tray the keys lie in, the ends beside them */
      const BLK = { ...PLASTIC, col: L.body, ...(kbLum(L.body) > .6 ? { emit: .3 } : {}), spec: MK.gloss ? .03 : .016, rough: MK.gloss || .55 }, r0 = (b.corner || 1) * 4, f0 = -H + L.front, below = b.under || kbMix(L.body, "#000000", .25), uv = (x, y) => (x === null ? [.0015, .003] : [x / W, y / PD]);
      const arc = (x, y, a) => Array.from({ length: 9 }, (_, i) => { const q = (a + i * 11.25) * Math.PI / 180; return [x + r0 * Math.cos(q), y + r0 * Math.sin(q)]; });
      let hull = L.hull ? L.hull : [...arc(r0, r0, 180), ...arc(W - r0, r0, 270), ...arc(W - r0, L.D - r0, 0), ...arc(r0, L.D - r0, 90)];
      if (cw) hull = kbClip(kbClip(hull, 1, 0, W - cw), -1, 0, -cw);
      const top = { ...BLK, emit: 0, mode: 1, r: R_TOP, col: panel }, E = side ? .8 : Math.min(4, r0);
      add(kbPlate(upload, side ? kbClip(kbClip(hull, 0, 1, L.KEYS), -1, 0, 1 - x0) : kbClip(hull, 0, 1, L.KEYS), -H, 0, E, uv), top);
      add(kbPlate(upload, kbClip(hull, 0, -1, -L.KEYS + 6), -H, Math.max(-H + 8, -78), 1), { ...BLK, col: below });
      if (side) { add(kbPlate(upload, kbClip(hull, 1, 0, x0 + 1), -H, 0, E, uv), top); if (!b.outline) add(quad([cw + r0, L.D + .3, -E], [x0 + 1, L.D + .3, -E], [cw + r0, L.D + .3, -H], [0, 1, 0]), BLK); }
      const slope = (x, w) => { const ye = L.D - (b.outline ? 14 : 3), yf = L.KEYS + 4; add(kbBar(upload, [[L.KEYS - 2, -H + 2], [L.KEYS - 2, -.6], [yf, -.6], [ye, Math.min(-.6, f0)], [ye, -H + 2]], x, w), BLK); };
      const hw = (y) => { const q = kbClip(kbClip(hull, 0, 1, y + 1), 0, -1, -y).map((p) => p[0]); return [Math.max(cw, Math.min(...q)), Math.min(W - cw, Math.max(...q))]; }, [ha, hb] = L.hull ? hw(L.D - 24) : [cw, W - cw];
      if (b.outline) { const end = kbClip(hull, 0, -1, -L.KEYS + 1); if (!side) add(kbPlate(upload, kbClip(end, 1, 0, x0), -H + 1, -.6, E), BLK); add(kbPlate(upload, kbClip(end, -1, 0, -x1), -H + 1, -.6, E), BLK); } else { if (!side && x0 - ha > 3) slope(ha, x0 - ha); if (hb - x1 > 3) slope(x1, hb - x1); }
      { const y = L.keyY + L.wl; if (L.D - y > 7) add(kbBar(upload, [[y + 1, -H + 2], [y + 1, -30], [L.D - 2, -34], [L.D - 2, -H + 2]], x0, x1 - x0), BLK); }
      if (L.id === "keylab3") add(quad([x0, L.KEYS + .4, -.8], [x1, L.KEYS + .4, -.8], [x0, L.KEYS + 9, -4], [0, 0, 1]), { col: "#7a5630", spec: .01, rough: 4, cast: false });   /* a strip of felt */
      const flat = L.hull ? L.hull.filter((p) => p[1] < 1).map((p) => p[0]) : [r0, W - r0], [ba, bb] = [Math.max(cw, r0, Math.min(...flat)), Math.min(W - cw, W - r0, Math.max(...flat))]; add(quad([bb, -.3, -E], [ba, -.3, -E], [bb, -.3, -H + 1], [0, -1, 0]), { ...BLK, mode: 1, r: [R_BACK[0] + R_BACK[2] * (W - bb) / W, R_BACK[1], R_BACK[2] * (bb - ba) / W, R_BACK[3]] });
      if (L.id !== "keylab3") add(quad([x0, L.KEYS - 1, -19], [x1, L.KEYS - 1, -19], [x0, L.keyY + 14, -19], [0, 0, 1]), { col: "#060607", spec: .004, rough: 4, cast: false });   /* the dark behind the keys */
      for (const x of [.12, .88]) for (const y of [.12, .88]) add(solid(W * x - 26, L.D * y - 26, 52, 52, -H - 8, 10, { r: 26, seg: 12, edge: 2, k: 3 }), { col: "#0c0c0e", spec: .01 });
      const inlay = b.cheeks && b.cheeks.inset ? b.cheeks : b.sideInserts ? { y: 14, d: b.d - 28, h: b.back * .55, color: "#8a4a30" } : null;
      if (inlay) for (const x of [-1.4, W - .6]) add(kbBar(upload, [[inlay.y * 4, -H * .5 - inlay.h * 2], [inlay.y * 4, -H * .5 + inlay.h * 2], [(inlay.y + inlay.d) * 4, -H * .5 + inlay.h * 2], [(inlay.y + inlay.d) * 4, -H * .5 - inlay.h * 2]], x, 2), { ...PLASTIC, col: inlay.color, spec: .03, rough: .5 });
      if (wood) for (const [x, out] of [[0, -1], [W - cw, 1]]) {   /* a cheek: one board, its top bending down to the front, its edges rounded; out: the side one sees */
        const w = cw - 1, a0 = L.D * .54, a1 = L.D * .647, lip = (y) => (y < a0 ? 3 : y < a1 ? 3 - (y - a0) * 13 / (a1 - a0) : -10 - (y - a1) * (-10 - Math.min(-30, f0 + 4)) / (L.D + 1 - a1)), topZ = (y) => { let z = 0; for (let k = -6; k <= 6; k++) z += lip(y + k * 9); return z / 13; };
        const low = (y) => (y < L.D * .575 ? -H - 3 : y < a1 ? -H - 3 + (y - L.D * .575) * (H * .26) / (a1 - L.D * .575) : -H - 3 + H * .26 + (y - a1) * 22 / (L.D + 1 - a1));
        const P = [], N = [], U = [], I = [], e = 4, n = 66, y0 = -2, y1 = L.D + 1, ut = (y) => (y - y0) / (y1 - y0), us = (y, sd) => (sd > 0 ? 1 - ut(y) : ut(y) * .7), T0 = WT / (WT + WH), rows = [];
        const v = (x, y, z, k, u, q) => { const l = Math.hypot(...k); P.push(x, y, z); N.push(k[0] / l, k[1] / l, k[2] / l); U.push(Math.min(.998, Math.max(.002, u)), q); return P.length / 3 - 1; };
        for (let i = 0; i <= n; i++) { const y = y0 + (y1 - y0) * i / n, z = topZ(y), s1 = -(topZ(y + 2) - topZ(y - 2)) / 4, q0 = low(y), u = ut(y), row = [];
          for (const sd of [-1, 1]) { const xo = sd < 0 ? x : x + w, sv = (q) => T0 + .01 + (z - q) / (H + 8) * (.985 - T0), uu = us(y, sd); row.push(v(xo, y, q0, [sd, 0, 0], uu, sv(q0)), v(xo, y, z - e, [sd, 0, 0], uu, sv(z - e)));
            for (const a of [0, .33, .67, 1]) { const f = a * Math.PI / 2; row.push(v(xo - sd * e * (1 - Math.cos(f)), y, z - e + e * Math.sin(f), [sd * Math.cos(f), s1 * Math.sin(f), Math.sin(f)], u, T0 * (sd < 0 ? .03 + .1 * a : .97 - .1 * a))); } }
          rows.push(row); }
        const q4 = (a, b, c, d) => I.push(a, b, c, b, d, c);
        for (let i = 0; i < n; i++) { const a = rows[i], b = rows[i + 1]; for (const o of [0, 6]) { q4(a[o], a[o + 1], b[o], b[o + 1]); for (let k = 2; k < 5; k++) q4(a[o + k], a[o + k + 1], b[o + k], b[o + k + 1]); } q4(a[5], a[11], b[5], b[11]); }
        for (const [y, s] of [[y0, -1], [y1, 1]]) { const z = topZ(y), b = low(y); q4(v(x, y, b, [0, s, 0], .002, .02), v(x + w, y, b, [0, s, 0], .002, T0 * .9), v(x + e, y, z, [0, s, 0], .1, .02), v(x + w - e, y, z, [0, s, 0], .1, T0 * .9)); }
        add(upload(P, N, U, I), { ...PLASTIC, col: MK.wood || "#8f5a2c", mode: 1, r: board, spec: .03, rough: .5 });
      } else if (cw) for (const x of [-.5, W - cw + .5]) {   /* moulded sides: proud of the panel, sloping to the front, their edges broken */
        const SIDE = { ...PLASTIC, col: sideCol, mode: 1, r: grain, spec: .035, rough: .42 }, B = 2, yk = L.KEYS + (L.D - L.KEYS) * .32, shape = (d) => [[-3 + d, -H], [-3 + d, 3 - d], [yk, 3 - d], [L.D + 2 - d, f0 + 3 - d], [L.D + 2 - d, -H]], P = [], N = [], U = [], I = [];
        add(kbBar(upload, shape(0), x + B, cw - 2 * B, GR), SIDE);
        for (const [xa, xb, sx] of [[x, x + B, -1], [x + cw, x + cw - B, 1]]) { const o = shape(B), n = shape(0); for (let i = 0; i < 4; i++) { const j = i + 1, dy = n[j][0] - n[i][0], dz = n[j][1] - n[i][1], l = Math.hypot(dy, dz), k = [sx * .7, -dz / l * .7, dy / l * .7], s = P.length / 3; for (const [q, X] of [[n[i], xb], [n[j], xb], [o[j], xa], [o[i], xa]]) { P.push(X, q[0], q[1]); N.push(...k); U.push(...GR(X, q[0], q[1])); } I.push(s, s + 1, s + 2, s, s + 2, s + 3); } const s = P.length / 3; o.forEach((q) => { P.push(xa, ...q); N.push(sx, 0, 0); U.push(...GR(xa, ...q)); }); for (let i = 1; i < 4; i++) I.push(s, s + i, s + i + 1); }
        add(upload(P, N, U, I), SIDE);
      }
      /* ---- the keys */
      const dip = Math.min(H - 10, 90), mini = L.ww < 85;
      for (const k of L.white) add(solid(k.x + .9, L.keyY + 1, L.ww - 1.8, L.wl - 1, -dip, dip - 22, { r: 4, edge: 2.2, seg: 5, k: 4 }), { ...PLASTIC, col: (L.d.keys.color || "#f3f2f2"), spec: .045, rough: .26, emit: .12, name: "N" + k.n, press: mini ? 11 : 14, feel: CLICK, tint: YEL });
      for (const k of L.black) add(solid(k.x, L.keyY - 7, L.bw, L.bl + 9, -26, mini ? 23 : 31, { r: 2.6, edge: mini ? 1.4 : 2.4, seg: 4, k: 4, taper: 5.6, slope: mini ? 17 : 26 }), { ...PLASTIC, col: "#08080a", spec: .018, rough: .22, ...MK.black, name: "N" + k.n, press: mini ? 9 : 11, feel: CLICK, tint: YEL });
      /* ---- the wheels; strips of glass with a light where the finger was */
      L.wheels.forEach((c, i) => {
        if (c.k === "strip") { add(solid(c.X - c.W / 2 + 13, c.Y - 1.6, c.W - 26, 3.2, .1, .5, { r: 1.6 }), { col: L.light ? "#3a3a40" : "#f2f2f6", spec: .02, rough: 20, strip: i, cid: c.id, cast: false, lean: [0, c.spring ? 0 : c.H / 2 - 20] }); return; }
        const R = c.H * .86, zc = c.H * .16 - R, w = (c.wheel || c.w * .77) * 4, metal = c.color && kbLum(c.color) > .5, kind = { ribbed: [66, [.2, 9], 1.9], fine: [150, [.13, 8], 1.5], smooth: [0, [.19, 11]], notch: [205, [.17, 10], .8] }[MK.wheel || "ribbed"];   /* rubber, or metallic paint */
        add(kbWheel(upload, c.X, c.Y, zc, R, w, ...kind), { ...(metal ? STEEL : PLASTIC), col: metal ? "#d3d5da" : MK.wheelColor || c.color || "#1a1a1d", ...(metal ? { rough: .36 } : { spec: MK.wheelSpec || .035, rough: MK.wheelSpec ? .24 : MK.wheel === "smooth" ? .34 : .4 }), wheel: i, roll: [c.Y, zc, c.spring ? 0 : -.34], rolling: true, cid: c.id }); });
      if (L.stick) { const c = L.stick, x = c.X, y = c.Y, R = c.W / 2, o = { ...SILICONE, reach: [7, 1.2, 1.2], col: c.color || "#17171a", spec: .045, rough: .36, cid: c.id, lean: [0, 0] }; add(solid(x - 15, y - 15, 30, 30, -4, 24, { r: 15, seg: 14, taper: 4 }), { ...o, stick: .5 }); add(solid(x - R, y - R, 2 * R, 2 * R, 15, 12, { r: R, seg: 20, edge: 5, bottom: 6, k: 7, dome: 1, rings: 9 }), { ...o, stick: 1 }); add(solid(x - R * .78, y - R * .78, R * 1.56, R * 1.56, 26.5, 1.6, { r: R * .78, seg: 20, edge: 1.2, k: 3, dome: -2, rings: 9 }), { ...o, stick: 1 }); }
      /* ---- the pads: a rim of light around black rubber, or all of their face */
      const [lamp] = cell(4, 4, (blur) => { A.fillStyle = blur ? "#000" : "#0f0"; A.fillRect(-2, -2, 8, 8); }), [none] = cell(4, 4, () => {}), lampR = [lamp[0] + lamp[2] / 2, lamp[1] + lamp[3] / 2, 0, 0], noneR = [none[0] + none[2] / 2, none[1] + none[3] / 2, 0, 0];
      L.pads.forEach((c, i) => {
        const x = c.X - c.W / 2, y = c.Y - c.H / 2, r = Math.max(3, (c.r || 1.5) * 4), [a, e, w, h] = padAt(i), rim = c.lit === "face" ? 1.2 : (MK.rim || .75) * 4, wall = MK.pad || {}, up = wall.h || 0;
        add(solid(x, y, c.W, c.H, -1, 7 + up, { r, edge: 1.5, seg: 6, k: 3 }), { ...SILICONE, reach: CLEAR, mode: 2, r: lampR, r2: noneR, col: c.lit === "face" ? "#77777c" : "#55575e", spec: .035, rough: .5, milk: c.lit === "face" ? 1 : .35, name: "L" + i, lamp: i, cid: c.id });   /* the frosted light guide */
        add(solid(x + rim, y + rim, c.W - 2 * rim, c.H - 2 * rim, 5, 9 + up - (wall.flush ? 6 : 0), { r: Math.max(2, r - 1.5), edge: wall.flush ? .8 : 2.2, seg: 6, k: 4 }), { ...PLASTIC, mode: 1, own: 1, ...(c.lit === "face" ? { kind: SILICONE.kind, reach: CLEAR, emit: .42 } : {}), r: [a / 1024, e / 1280, w / 1024, h / 1280], spec: .03, rough: .78, name: "P" + i, press: 4, feel: SQUISH, cid: c.id });
        if (!wall.dull) add(quad([x - 40, y - 40, .4], [x + c.W + 40, y - 40, .4], [x - 40, y + c.H + 40, .4], [0, 0, 1]), { mode: 5, alpha: c.lit === "face" ? .16 : L.light ? .1 : .3, name: "L" + i, lamp: i, cast: false });
      });
      /* ---- the knobs, the main one */
      const knob = (c, n) => {
        const x = c.X, y = c.Y, R = c.W / 2, z = c.Z || 44, piv = [x, y], col = (n === "ENC" && MK.main) || MK.knobs || "#0e0e10", o = { ...PLASTIC, col, spec: .025, rough: .5, ...(kbLum(col) > .8 ? { emit: .3, col: kbMix(col, "#808084", .14) } : {}), knob: n, piv, cid: c.id }, disc = (r, z0, h, q, more) => add(solid(x - r, y - r, 2 * r, 2 * r, z0, h, { r, seg: 28, ...q }), more);
        const push = { name: "J", press: 3, feel: CLICK, cid: c.id };
        if (c.material === "aluminium") { disc(R, 0, z - 2, { edge: 1.4, seg: 40, k: 4 }, { ...PLASTIC, col: MK.jog || "#17171a", spec: .04, rough: .35 }); disc(R - 1, z - 3, 3, { edge: 1.4, seg: 40, k: 4 }, { ...PLASTIC, mode: 1, r: steel, spec: .06, rough: .28, ...push, press: 4 }); return; }   /* a spun cap on a plain side */
        if (c.sides === 7) { const T = ((c.top || c.d * .8) / 2) * 4 * .94; add(kbFacet(upload, x, y, R, T, -1, z, 7, 2), { ...o, ...(n === "ENC" ? push : {}) }); return; }
        if (c.cap === "round") { disc(R, -1, z, { edge: 3, seg: 60, k: 5, taper: 2.4, ribs: MK.ribs || 0, depth: MK.ribs ? .8 : 0 }, o); disc(R - 5, z - 1.2, 1, { edge: .6, k: 2 }, { ...o, col: kbMix(col, "#ffffff", MK.ribs ? .1 : .05), knob: undefined, ...(n === "ENC" ? push : {}) }); return; }
        const flat = /^mpk2/.test(L.id), f = flat ? .56 : .76;      /* a dark skirt, a scalloped cone, a spun disc on top */
        disc((c.ring || c.d) * 2, -1, flat ? 9 : 6, { edge: 3, seg: 20, k: 4 }, { ...o, spec: .018, rough: .5, knob: undefined });
        disc(R - (c.ring ? 0 : 2), 3, z - 4, { edge: 2.4, seg: 50, k: 4, ribs: flat ? 24 : 18, depth: flat ? 1.2 : 1.3, taper: R * (1 - f) - 4 }, { ...o, spec: .02, rough: .42 });
        if (n === "ENC" && MK.dish) disc(R * .7, z - 1.6, 1.8, { edge: 1.2, seg: 30, k: 3, dome: -3, rings: 9 }, { ...o, col: "#26272b", spec: .03, rough: .55, ...push });   /* a hollow for the finger */
        else disc(R * f, z - 1.4, 1.2, { edge: .6, seg: 30, k: 3 }, { ...PLASTIC, mode: c.pointer ? 0 : 1, col: "#131315", r: dim, spec: .035, rough: .36, ...(n === "ENC" ? push : { cid: c.id }) });
        if (c.pointer) add(solid(x - 2, y - R + 3, 4, R * .86, z, .7, { r: 1.4, seg: 5 }), { col: "#f6f6f8", spec: .02, rough: 10, knob: n, piv, pot: true });
      };
      L.knobs.forEach((c, i) => knob(c, "K" + i)); L.extra.forEach((c, i) => knob(c, "X" + i)); if (L.jog) knob(L.jog, "ENC");
      L.faders.forEach((c, i) => { const col = MK.faders || "#141416", o = { ...PLASTIC, col, spec: .04, rough: .34, ...(kbLum(col) > .8 ? { emit: .3, col: kbMix(col, "#808084", .14) } : {}), fader: i, lean: [0, c.travel * 2], cid: c.id }, w = c.W, h = c.H, y = c.Y, line = MK.line === undefined ? "#f0f0f3" : MK.line;
        add(solid(c.X - 5, y - 12, 10, 24, -8, 20, { r: 2 }), { ...o, col: "#0c0c0e" });
        const prof = MK.fader === "ridge" ? [[-h * .42, 8], [-h * .27, 25], [-h * .18, 28], [h * .18, 28], [h * .27, 25], [h * .48, 8]] : [[-h * .5, 9], [-h * .47, 28], [-h * .38, 32], [-h * .26, 31], [-h * .08, 26], [h * .08, 26], [h * .26, 31], [h * .38, 32], [h * .47, 28], [h * .5, 9]], top = MK.fader === "ridge" ? 28 : 26;   /* a ridge to push, or a saddle for the finger */
        if (MK.fader === "ridge") add(kbBar(upload, prof.map(([a, b]) => [y + a, b]), c.X - w / 2, w), o); else for (let q = 0; q < prof.length - 1; q++) { const [a, b] = [prof[q], prof[q + 1]]; add(kbBar(upload, [[y + a[0], 8], [y + a[0], a[1]], [y + b[0], b[1]], [y + b[0], 8]], c.X - w / 2, w), o); }
        if (line && line !== "none") add(solid(c.X - w / 2 + .5, y - 1.7, w - 1, 3.4, top - .2, .8, { r: .6 }), { ...o, col: line, spec: .02 }); });
      L.cells.forEach((q, j) => { const [a, e, w, h] = cellAt(j); add(quad([q.x, q.y, .3], [q.x + q.w, q.y, .3], [q.x, q.y + q.h, .3], [0, 0, 1]), { ...BLK, emit: 0, mode: 1, own: 1, r: [a / 1024, e / 1280, w / 1024, h / 1280], cast: false }); });
      /* ---- the buttons, their print lit from below; or all of the cap */
      const kindOf = (c) => c.cap || MK.caps || "black", near = (p, q) => { const dx = Math.abs(p.X - q.X) - (p.W + q.W) / 2, dy = Math.abs(p.Y - q.Y) - (p.H + q.H) / 2; return dx < 5 && dy < 5 && Math.max(dx, dy) > -5 && Math.min(dx, dy) < -6; };
      const joined = L.buttons.filter((c) => kindOf(c) === "joined"), seen = new Set();   /* what lies side by side is one part, ribs between its places */
      for (const c of joined) { if (seen.has(c)) continue; const l = [c]; seen.add(c); for (const p of l) for (const q of joined) if (!seen.has(q) && near(p, q)) { seen.add(q); l.push(q); }
        const a = [Math.min(...l.map((p) => p.X - p.W / 2)), Math.min(...l.map((p) => p.Y - p.H / 2)), Math.max(...l.map((p) => p.X + p.W / 2)), Math.max(...l.map((p) => p.Y + p.H / 2))], bw = a[2] - a[0], bh = a[3] - a[1], col = MK.cap || "#1d1d21";
        add(solid(a[0] - 2, a[1] - 2, bw + 4, bh + 4, -.6, .9, { r: 6, seg: 10 }), { col: "#050506", spec: .004, cast: false }); add(solid(a[0], a[1], bw, bh, -1, 8.6, { r: 5, edge: 1.4, seg: 8, k: 4 }), { ...PLASTIC, col, spec: .02, rough: .5 });
        for (const p of l) for (const q of l) if (p !== q && near(p, q)) { const side = Math.abs(p.X - q.X) > Math.abs(p.Y - q.Y); if (side ? q.X < p.X : q.Y < p.Y) continue; const n = (side ? Math.min(p.H, q.H) : Math.min(p.W, q.W)) * (side ? .62 : l.length > 2 ? .82 : .42), x = side ? (p.X + p.W / 2 + q.X - q.W / 2) / 2 : p.X, y = side ? p.Y : (p.Y + p.H / 2 + q.Y - q.H / 2) / 2;
          add(side ? solid(x - 1.7, y - n / 2, 3.4, n, 7, 4, { r: 1.7, edge: 1.2, seg: 5, k: 3 }) : solid(x - n / 2, y - 1.7, n, 3.4, 7, 4, { r: 1.7, edge: 1.2, seg: 5, k: 3 }), { ...PLASTIC, col: kbMix(col, "#ffffff", .1), spec: .02, rough: .5 }); } }
      for (const c of L.buttons) {
        const cross = MK.cross && c.id.match(/^daw(up|down|left|right)$/), w = c.W - 2 * (MK.trim || 0), h = c.H - 2 * (MK.trim || 0), kind = kindOf(c), one = kind === "joined", rim = kind === "rim" ? Math.min(5, h * .12) : 0, r = c.round ? w / 2 : Math.max(2, (c.r || 1) * 4), cap = c.bare ? null : kbCap(L, c), lit = KBLIT[c.light] || "#f2f2f6", bar = c.bar || !cap && !c.bare && /^s\d$/.test(c.id) && L.lcd && Math.abs(c.x - L.lcd.x) < 60, face = !cap && !bar;
        const milk = kind === "milk", own = c.color || (face ? c.light ? "#8b979f" : "#d9d9da" : milk ? "#f4f4f8" : MK.cap || "#161618"), pale = !face && kbLum(own) > .5;
        const [r1, r2] = cell(w, h, (blur, col) => { A.fillStyle = col;
          if (face) { if (c.light) { A.save(); A.globalAlpha *= .62; A.fillRect(0, 0, w, h); const g = A.createRadialGradient(w * .56, h * .42, 0, w * .56, h * .42, Math.max(w, h) * .5); g.addColorStop(0, col); g.addColorStop(1, col + "0"); A.globalAlpha = 1; A.fillStyle = g; A.fillRect(0, 0, w, h); A.restore(); } return; }
          if (milk && !blur && col === "#0f0") { A.globalAlpha = .8; A.fillRect(0, 0, w, h); A.globalAlpha = 1; A.globalCompositeOperation = "multiply"; A.fillStyle = col = "#f00"; }   /* all of it lit but the letters */
          if (bar) { rrect(A, w * .16, h / 2 - 2.6, w * .68, 5.2, 1.5); A.fill(); } else if (cap.sign) KBN.print(A, cap.sign === "loop" && MK.loop || cap.sign, w / 2, h / 2, col, Math.min(1.1, h / 26, w / 28) * ((MK.signs || {})[cap.sign] || 1));
          else { const l = cap.t.split("|"), want = (MK.legend || 1.8) * (cap.t.length < 2 ? 2 : 1) * 4 / .73, px0 = Math.min(want, h / l.length * .8), wt = MK.weight || 500; A.font = `${wt} ${px0}px ${FN}`; const wide = Math.max(...l.map((s) => A.measureText(s).width)), px = Math.min(px0, px0 * (w - 2 * rim) * .88 / wide), left = MK.align === "left" && w > h * 1.6; words(A, cap.t, left ? rim + 5 + wide * px / px0 / 2 : w / 2, left ? h - rim - px * .62 : h / 2 + .5, px, px * 1.02, wt, FN); }
          if (c.id === "shift" && /^mpk/.test(L.id)) { A.strokeStyle = col; A.lineWidth = 1; rrect(A, 7, h * .3, w - 14, h * .4, 2); A.stroke(); } });
        const glow = c.light === "rgb" && c.sign === "rec" ? KBLIT.red : c.light === "rgb" && c.sign === "play" ? KBLIT.green : kind === "rim" && c.sign === "loop" ? "#ffd23a" : pale && !milk ? "#8c8c96" : lit, ways = { press: 3, feel: CLICK, name: "B" + c.id, glowCol: glow, glow0: glow, cid: c.id };
        if (b.edge) add(solid(c.X - w / 2 - 5, c.Y - h / 2 - 5, w + 10, h + 10, -.6, .8, { r: r + 3 }), { col: b.edge, spec: .01, cast: false });
        if (!one && !cross) add(solid(c.X - w / 2 - (MK.gap || 1.5), c.Y - h / 2 - (MK.gap || 1.5), w + 2 * (MK.gap || 1.5), h + 2 * (MK.gap || 1.5), -.6, .9, { r: r + 1.2, seg: 10 }), { col: L.light && !b.edge ? "#6d6d72" : "#050506", spec: .004, cast: false });
        if (rim) add(solid(c.X - w / 2, c.Y - h / 2, w, h, -1, 9, { r, edge: 1.6, seg: 6, k: 4, taper: 1.4 }), { ...SILICONE, reach: CLEAR, mode: 2, r: lampR, r2: noneR, col: "#e9ebf4", spec: .04, rough: .4, milk: .5, ...ways, rest0: .5, low: .38 });   /* a black face in a frosted white cap */
        const top = { ...PLASTIC, mode: 2, r: r1, r2, col: rim ? "#0d0d0f" : own, ink: face ? own : pale ? milk ? "#83838c" : "#2c2c31" : c.light === "red" ? "#6b1a22" : c.light === "amber" ? "#6b4a1c" : "#5a5a61", spec: .025, rough: .48, ...ways, ...(face ? { ...SILICONE, col: own, reach: CLEAR, spec: .035, rough: .42, rest0: 0, low: 0, whole: true, milk: 1, amber: c.light === "amber" } : milk ? { ...SILICONE, col: own, reach: CLEAR, spec: .035, rough: .42, rest0: .24, low: .16 } : pale ? (/^(play|rec)$/.test(c.sign) ? { rest0: .85, low: .75 } : { rest0: 0, low: 0 }) : {}) };
        if (one) add(solid(c.X - w / 2 + 2.5, c.Y - h / 2 + 2.5, w - 5, h - 5, 4, 5, { r: 4, edge: .4, seg: 5, k: 2 }), top);
        else if (cross) {                                /* a blade of the cross: wide outside, narrow at its middle key */
          const g = L.buttons.filter((q) => /^daw(up|down|left|right)$/.test(q.id)), m = L.buttons.find((q) => q.id === "dawenter"), X0 = Math.min(...g.map((q) => q.X - q.W / 2)), X1 = Math.max(...g.map((q) => q.X + q.W / 2)), Y0 = Math.min(...g.map((q) => q.Y - q.H / 2)), Y1 = Math.max(...g.map((q) => q.Y + q.H / 2)), a = m.X - m.W / 2 - 3, b_ = m.X + m.W / 2 + 3, e = m.Y - m.H / 2 - 3, f = m.Y + m.H / 2 + 3, k = 15;
          const P = { up: [[X0 + k, Y0], [X1 - k, Y0], [b_ - 1, e], [a + 1, e]], down: [[a + 1, f], [b_ - 1, f], [X1 - k, Y1], [X0 + k, Y1]], left: [[X0, Y0 + k - 4], [a, e + 1], [a, f - 1], [X0, Y1 - k + 4]], right: [[b_, e + 1], [X1, Y0 + k - 4], [X1, Y1 - k + 4], [b_, f - 1]] }[cross[1]];
          add(kbPlate(upload, P, -1, 8, 1.4, (x, y) => (x === null ? [.01, .01] : [Math.min(.99, Math.max(.01, (x - c.X) / w + .5)), Math.min(.99, Math.max(.01, (y - c.Y) / h + .5))])), { ...top, milk: 0 }); }
        else add(solid(c.X - w / 2 + rim, c.Y - h / 2 + rim, w - 2 * rim, h - 2 * rim, -1, rim ? 9.6 : 9, { r: Math.max(2, r - rim), edge: rim ? .5 : 1.2, seg: c.round ? 12 : 6, k: 4, taper: rim ? .4 : 1.2 }), top);
      }
      if (L.lcd) { const c = L.lcd, z = (b.zones || []).find((z) => c.x > z.x && c.x < z.x + z.w && c.y > z.y && c.y < z.y + z.h && z.h * 4 < L.KEYS * .9 && z.w < b.w * .9), p = z ? [z.x * 4, z.y * 4, z.w * 4, z.h * 4] : [c.X - c.W / 2 - 3, c.Y - c.H / 2 - 3, c.W + 6, c.H + 6];
        add(solid(...p, -.5, 1.4, { r: 4, edge: .5, seg: 6, k: 3 }), { col: "#040405", spec: .014, rough: 260, ...(z ? { mode: 1, r: [R_TOP[0] + p[0] / W * R_TOP[2], R_TOP[1] + p[1] / PD * R_TOP[3], p[2] / W * R_TOP[2], p[3] / PD * R_TOP[3]] } : {}) }); const [pw, ph] = L.px, s = Math.min(c.W / pw, c.H / ph), w = L.id === "keylab3" ? c.W : pw * s, h = L.id === "keylab3" ? c.H : ph * s; add(quad([c.X - w / 2, c.Y - h / 2, 1.1], [c.X + w / 2, c.Y - h / 2, 1.1], [c.X - w / 2, c.Y + h / 2, 1.1], [0, 0, 1]), { mode: 3, col: "#000000", spec: .004, rough: 300 }); }
    },
  });
  if (!m) return null;
  const kb = kbModel(m, cv, L, names); let last = "";
  if (L.lcd && L.lcd.kind === "tft" && L.px[0] === 480) kb.paint = (fn) => { const c = m.SX; c.save(); c.scale(1, 480 / 320); fn(c); c.restore(); m.upScreen(m.tScreens[0]); kb.kick(); };   /* its screen: 480 x 320 */
  /* what a small one shows: a line, a value under it and, with v (0..1), a bar. In its own dots' measure, as sharp as the eye sees the real one */
  kb.show = (a, t, v, col = "#ffc618") => {
    const q = [a, t, v, col].join("|"); if (!L.lcd || kb.paint || q === last) return; last = q; const c = m.SX, [w, h] = L.px, s = L.lcd, blue = s.chars, fg = s.color && s.color[0] === "#" ? s.color : "#fff", tft = s.kind === "tft", f = blue ? "ui-monospace, Menlo, Consolas, monospace" : KBF.helvetica;
    c.save(); c.scale(480 / w, 480 / h); c.fillStyle = s.back || "#000"; c.fillRect(0, 0, w, h); c.fillStyle = tft ? col : fg; c.textAlign = "left"; c.textBaseline = "alphabetic"; const bar = v !== undefined, y1 = h * (h < 40 ? .36 : .33), p2 = h * (h < 40 ? .5 : .42);
    c.font = `${blue ? 400 : 600} ${h * (h < 40 ? .4 : .32)}px ${f}`; c.fillText(a, w * .03, y1, w * .94); c.fillStyle = tft ? "#fff" : fg; c.font = `${blue ? 400 : 700} ${p2}px ${f}`; c.fillText(t, w * .03, h * .8, w * .94);
    if (bar) { c.globalAlpha = .28; c.fillRect(w * .03, h * .88, w * .94, h * .07); c.globalAlpha = 1; if (tft) c.fillStyle = col; c.fillRect(w * .03, h * .88, w * .94 * Math.max(0, Math.min(1, v)), h * .07); }
    if (tft) { c.fillStyle = "#000"; c.fillRect(0, 0, w, h); c.fillStyle = "#2b2b2e"; c.fillRect(0, h * .36, w, h * .64); c.fillStyle = col; c.fillRect(0, 0, w, h * .36); c.textAlign = "center"; c.fillStyle = kbLum(col) > .4 ? "#101012" : "#fff"; c.font = `600 ${h * .25}px ${f}`; c.fillText(a, w / 2, h * .27, w * .94); c.fillStyle = "#fff"; c.font = `700 ${h * .33}px ${f}`; c.fillText(t, w / 2, h * .74, w * .94); if (bar) { c.globalAlpha = .25; c.fillRect(w * .06, h * .85, w * .88, h * .05); c.globalAlpha = 1; c.fillRect(w * .06, h * .85, w * .88 * Math.max(0, Math.min(1, v)), h * .05); } }
    c.restore(); m.upScreen(m.tScreens[0]); kb.kick();
  };
  kb.names = () => shown && names(shown);
  return kb;
}

/* ---- flat ---- */
function flatKbd(L, p) {                                 /* p: { pads: [{ i, name, on, off }], knobs: [name], faders: [name], fade: [0..1] } */
  const o = [], esc = (s) => String(s).replace(/&/g, "&amp;").replace(/</g, "&lt;"), tx = (x, y, s, c = "", z = 24) => `<text x="${x.toFixed(1)}" y="${y.toFixed(1)}" class="${c}" style="font-size:${z}px">${esc(s)}</text>`, at = (c) => `x="${(c.X - c.W / 2).toFixed(1)}" y="${(c.Y - c.H / 2).toFixed(1)}" width="${c.W}" height="${c.H}"`;
  o.push(`<rect class="edge" x="0" y="0" width="${L.W}" height="${L.D}" rx="10"/><rect class="body" x="${(L.b.cheeks || {}).w * 4 || 2}" y="2" width="${L.W - 2 * ((L.b.cheeks || {}).w * 4 || 2)}" height="${L.D - 4}" rx="4"/>`);
  L.wheels.forEach((c, i) => o.push(`<g data-wh="${i}"><rect class="hole" ${at(c)} rx="5"/><rect class="grip" x="${c.X - c.W * .38}" y="${c.Y - c.H / 2 + 6}" width="${c.W * .76}" height="${c.H - 12}" rx="4"/><rect class="tr" x="${c.X - c.W * .38}" y="${c.Y - 9}" width="${c.W * .76}" height="18"/></g>`));
  if (L.stick) o.push(`<g data-wh="2"><circle class="hole" cx="${L.stick.X}" cy="${L.stick.Y}" r="${L.stick.W * .66}"/><circle class="stick" cx="${L.stick.X}" cy="${L.stick.Y}" r="${L.stick.W / 2}"/></g>`);
  p.pads.forEach((q, j) => { const c = L.pads[j]; if (!c) return; const l = q.name.split(" "), z = Math.min(27, c.W * .24); o.push(`<g data-pad="${q.i}" style="--c:${q.off};--h:${q.on}"><rect class="cpad" ${at(c)} rx="6"/>${l.map((s, i) => tx(c.X, c.Y + z * .35 + (i - (l.length - 1) / 2) * z * 1.05, s, "pt" + (p.bank ? " b" : ""), z)).join("")}</g>`); });
  [...L.knobs, ...L.extra, ...(L.jog ? [L.jog] : [])].forEach((c, i) => o.push(`<g ${c === L.jog ? 'data-bt="J"' : `data-kn="${i}"`}><circle class="ctl" cx="${c.X}" cy="${c.Y}" r="${c.W / 2}"/><path class="nee" d="M${c.X},${c.Y - c.W * .16}V${c.Y - c.W * .42}" style="transform-origin:${c.X}px ${c.Y}px"/></g>`));
  L.faders.forEach((c, i) => o.push(`<rect class="hole" x="${c.X - 6}" y="${c.Y - c.slot.h * 2}" width="12" height="${c.slot.h * 4}" rx="6"/><g data-fd="${i}" data-y="${c.Y + c.travel * 2 - c.H / 2}" data-h="${c.travel * 4}"><rect class="ctl" x="${c.X - c.W / 2}" y="${c.Y + c.travel * 2 - c.H / 2 - ((p.fade || [])[i] || 0) * c.travel * 4}" width="${c.W}" height="${c.H}" rx="8"/></g>`));
  L.cells.forEach((q) => o.push(tx(q.x + q.w / 2, q.y + 16, ((q.t === "k" ? p.knobs : p.faders) || [])[q.i] || "", "kt", 17)));
  if (L.lcd) o.push(`<rect class="hole" ${at(L.lcd)} rx="4"/>`);
  L.buttons.forEach((c) => { const l = (kbCap(L, c) || {}).t; o.push(`<g data-bt="${c.id}"><rect class="ctl" ${at(c)} rx="${c.round ? c.W / 2 : 4}"/>${l ? l.split("|").map((s, i, a) => tx(c.X, c.Y + 4 + (i - (a.length - 1) / 2) * 11, s, "bt", a.length > 1 ? 10 : Math.min(15, c.W * 1.6 / s.length))).join("") : c.sign ? tx(c.X, c.Y + 6, { stop: "■", play: "▶", rec: "●", back: "‹‹", fwd: "››", loop: "↺", metro: "♩", up: "▴", down: "▾", left: "◂", right: "▸" }[c.sign], "bt", 16) : ""}</g>`); });
  L.white.forEach((q) => o.push(`<rect class="kw" data-n="${q.n}" x="${(q.x + 1).toFixed(1)}" y="${L.keyY}" width="${(L.ww - 2).toFixed(1)}" height="${L.wl}" rx="4"/>`)); L.black.forEach((q) => o.push(`<rect class="kb" data-n="${q.n}" x="${q.x.toFixed(1)}" y="${L.keyY}" width="${L.bw}" height="${L.bl}" rx="3"/>`));
  return `<svg viewBox="0 0 ${L.W} ${L.D}" class="ctsvg vpic" role="img" aria-label="${esc(L.name)}">${o.join("")}</svg>`;
}
