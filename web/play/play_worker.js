// SPDX-License-Identifier: GPL-3.0-only
// Runs the firmware (fm1.wasm, web/play/play.c) for the editor's demo: takes the controls and SysEx, gives the screen,
// the lights, SysEx and the sound. The audio thread asks for sound over its own port, a UI pass (22 blocks) at a time;
// while it does not (no click yet, so no sound allowed), a timer keeps the FM-1 going.
let x = null, paused = false, audio = null, asked = 0, id = 0, lastLights = "", lastScreen = null;
const todo = [];                                   // button and key changes, one a pass: a short tap is not lost
const mem = () => x.memory.buffer;

/* ---- the bootloader (play_boot.js, mboot.wasm), while it is what runs ---- */
let boot = null, bootOff = false, bootAt = 0, bootShown = "", bootButtons = 0;
const bootKeys = (b) => (b >> 12 & 1) | (b >> 13 & 1) << 1 | (b >> 10 & 1) << 2 | (b >> 11 & 1) << 3;   /* OCT-, OCT+, PLAY, REC */
function bootShow() {
  if (bootOff) { if (bootShown !== "off") { bootShown = "off"; const px = new Uint32Array(28800); postMessage({ lo: 0, hi: 0, id: ++id, screen: px }, [px.buffer]); } return; }
  const now = performance.now(), f = boot.tick(Math.min(now - bootAt, 250)); bootAt = now;
  if (!f) { bootShown = ""; lastScreen = null; lastLights = ""; postMessage({ boot: "" }); return; }
  const k = f.ms + " " + boot.state; if (k === bootShown) return;
  if (boot.state !== bootShown.split(" ")[1]) postMessage({ boot: boot.state });
  bootShown = k;
  const px = new Uint32Array(28800);
  if (f.px) for (let i = 0; i < 28800; i++) px[i] = (f.px[i] & 0xFF00FF) << 8 | f.px[i] >>> 8 & 0xFF00FF;   /* (the page takes big endian) */
  postMessage({ lo: (f.lights & 1) << 12 | (f.lights >> 1 & 1) << 13 | (f.lights >> 2 & 1) << 10, hi: 0, id: ++id, screen: px }, [px.buffer]);
}

function pass(wantSound) {
  const t = todo.shift();
  if (t) x[t[0]](t[1]);
  x.play_frame();
  if (wantSound) {
    const n = x.play_pcm_frames(), p = new Int16Array(mem(), x.play_pcm(), n * 2), f = new Float32Array(n * 2);
    if (!boot || !boot.on) for (let i = 0; i < f.length; i++) f[i] = p[i] / 32768;
    audio.postMessage(f, [f.buffer]);
  }
  sysex();
  if (boot && boot.on) bootShow(); else show();
}
function sysex() {
  const n = x.play_tx_take(), b = new Uint8Array(mem(), x.play_tx(), n);
  for (let i = 0, a = 0; i < n; i++) if (b[i] === 0xF7) { postMessage({ sysex: b.slice(a, i + 1) }); a = i + 1; }
}
function show() {
  const s = new Uint32Array(mem(), x.play_screen(), 28800), [lo, hi] = new Uint32Array(mem(), x.play_lights(), 2);
  let same = !!lastScreen;
  for (let i = 0; same && i < 28800; i++) same = s[i] === lastScreen[i];
  const l = lo + " " + hi;
  if (same && l === lastLights) return;
  lastLights = l;
  let px;
  if (!same) { lastScreen = s.slice(); px = s.slice(); id++; }
  postMessage({ lo, hi, id, screen: px }, px ? [px.buffer] : []);
}
onmessage = async ({ data: m }) => {
  if (m.wasm) {
    const mod = await WebAssembly.compile(m.wasm), env = {};
    for (const i of WebAssembly.Module.imports(mod)) env[i.name] = Math[i.name];
    x = (await WebAssembly.instantiate(mod, { env })).exports;
    x.play_init();
    setInterval(() => { if (!paused && performance.now() - asked > 150) pass(false); }, 16);
    postMessage({ ready: true });
  } else if (m.audio) {
    audio = m.audio;
    audio.onmessage = () => { asked = performance.now(); if (x) pass(true); };
  } else if (!x) return;
  else if (m.pause !== undefined) { if (m.pause) for (let i = 0; i < 3; i++) pass(false); paused = m.pause; }   /* (what was let go is taken first) */
  else if (m.bootwasm) {
    try { importScripts("play_boot.js"); const b = makeBoot(new WebAssembly.Module(m.bootwasm)); b.prepare(m.image); b.image = m.image; boot = b; postMessage({ bootReady: true }); }
    catch (e) { postMessage({ bootReady: false, error: String(e) }); }
  } else if (m.power) {                              /* "off", then on: "start" (with the keys held on the page), "menu" (PLAY held), "download" (REC held) */
    todo.length = 0; x.play_buttons(0); x.play_keys(0); bootShown = ""; bootAt = performance.now();
    bootOff = m.power === "off";
    if (m.damage) boot.damage();
    if (bootOff) { boot.on = true; postMessage({ boot: "off" }); }
    else if (m.power === "menu") boot.power(BOOT_KEYS.play, 1300); else if (m.power === "download") boot.power(BOOT_KEYS.rec, 1300); else boot.power(bootKeys(bootButtons));
  } else if (m.flash) { if (boot && boot.on && !bootOff) boot.install(boot.image); }
  else if (m.buttons !== undefined && (bootButtons = m.buttons, boot && boot.on)) bootOff || boot.keys(bootKeys(m.buttons));
  else if (boot && boot.on && (m.keys !== undefined || m.turn)) return;
  else if (m.buttons !== undefined) todo.push(["play_buttons", m.buttons]);
  else if (m.keys !== undefined) todo.push(["play_keys", m.keys]);
  else if (m.turn) x.play_turn(...m.turn);
  else if (m.sysex) { new Uint8Array(mem()).set(m.sysex, x.play_rx()); x.play_sysex(m.sysex.length); sysex(); }
};
