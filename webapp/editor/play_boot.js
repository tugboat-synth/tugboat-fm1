// SPDX-License-Identifier: GPL-3.0-only
// The demo's bootloader: tugboat-bootloader as WebAssembly (mboot.wasm: its rust/web.rs) on a simulated chip.
// A run there goes from power-on in simulated time, much faster than real time, and can't be paused. So it is run a few
// seconds ahead and its screens are shown when their time comes; a key pressed meanwhile runs it again from power-on,
// the same up to that moment, now with the key. A menu that only waits is shown in a loop.
const BOOT_KEYS = { prev: 1, next: 2, play: 4, rec: 8 };
const BOOT_AHEAD = 4000;

function bootAnswer(addr, data, fl) {                // the host's answer to a read (fm1ota.js: response)
  const n = data.length + 8, b = [0, 0x59, 0x30, n & 255, n >> 8, 0, fl, addr & 255, addr >>> 8 & 255, addr >>> 16 & 255, addr >>> 24, data.length & 255, data.length >> 8, 0, ...data];
  let s = 0, acc = 0, nb = 0;
  for (let i = 6; i < b.length; i++) s += b[i];
  b.push(~s & 255);
  const out = [0xF0];
  for (const v of b) { acc |= v << nb; nb += 8; while (nb >= 7) { out.push(acc & 127); acc >>>= 7; nb -= 7; } }
  if (nb) out.push(acc & 127);
  out.push(0xF7);
  return out;
}
function bootUnpack(m) {
  const out = []; let acc = 0, nb = 0;
  for (let i = 1; i < m.length - 1; i++) { acc |= (m[i] & 127) << nb; nb += 7; while (nb >= 8) { out.push(acc & 255); acc >>>= 8; nb -= 8; } }
  return out;
}
const bootCrc = (d) => { let c = ~0; for (const v of d) { c ^= v; for (let k = 0; k < 8; k++) c = c >>> 1 ^ (c & 1 ? 0xEDB88320 : 0); } return ~c >>> 0; };

/* what Tugboat's first start leaves in the flash: its list of the wavetables (firmware/src/wt_store.h, a storage record) */
function bootWaveList(flash) {
  const l = new Uint8Array(336), h = new Uint8Array(32), L = new DataView(l.buffer), H = new DataView(h.buffer);
  l.set([0x4C, 0x53, 0x54, 0x31, 20]);
  for (let t = 0; t < 16; t++) L.setUint32(8 + t * 16 + 8, bootCrc(flash.subarray(0xB3000 + t * 8192, 0xB5000 + t * 8192)), true);
  h.set([0x46, 0x45, 0x4C, 0x55, 9]);
  H.setUint32(8, 1, true); H.setUint32(12, l.length, true); H.setUint32(16, bootCrc(l), true); h.fill(255, 20, 28); H.setUint32(28, bootCrc(h.subarray(0, 28)), true);
  flash.set(h, 0xEC000); flash.set(l, 0xEC100);
}

function makeBoot(mod) {
  const END = {}, B = { on: false, state: "" };
  let flash = null, events = [], install = null, p = 0, r = null, held = 0;

  function run(until) {
    const f = { frames: [], end: 0, endMs: 0, until, loop: -1 };
    let x, last = null, midi = false, q = [], asked = false;
    const env = {
      web_end: (w) => { f.end = w; throw END; },
      web_keys: (ms) => { f.endMs = ms; let k = 0; for (const e of events) if (ms >= e.from && ms < e.to) k |= e.key; return k; },
      web_frame: (ms) => {
        f.endMs = ms;
        const s = new Uint32Array(x.memory.buffer, x.web_screen(), 28800), li = x.web_lights();
        let same = !!last && last.midi === midi;
        for (let i = 0; same && i < 28800; i++) same = s[i] === last.px[i];
        if (!same) f.frames.push(last = { ms, px: s.slice(), midi, lights: li });
        else last.lights |= li;
        midi = false;
        if (install && !asked && ms >= install.at) { asked = true; q.push(0xF0, 0x22, 0x24, 0x35, 0x7F, 0xF7); }
        if (ms > until) throw END;
      },
      web_send: (a, n) => {
        const u = bootUnpack(new Uint8Array(x.memory.buffer, a, n));
        if (!install || u[2] !== 0x30) return;
        const addr = (u[7] | u[8] << 8 | u[9] << 16 | u[10] << 24) >>> 0, len = u[11] | u[12] << 8 | u[13] << 16;
        q.push(...(addr >= 0xE0000000 ? bootAnswer(addr, [0x73, 0x75, 0x63, 0x63, 0x65, 0x73, 0x73, 0], 0) : bootAnswer(addr, install.image.subarray(addr, addr + len), u[6])));
      },
      web_receive: (a, n) => { midi = true; const t = q.splice(0, n); new Uint8Array(x.memory.buffer).set(t, a); return t.length; },
    };
    x = new WebAssembly.Instance(mod, { env }).exports;
    new Uint8Array(x.memory.buffer, x.web_flash(), 1048576).set(flash);
    try { x.web_run(); f.end = 3; } catch (e) { if (e !== END) throw e; }
    if (f.end) {
      f.flash = new Uint8Array(x.memory.buffer, x.web_flash(), 1048576).slice();
      f.usb = String.fromCharCode(...new Uint8Array(x.memory.buffer, x.web_retained(), 15)) === "usb_update_mode";
    } else if (last) {                               // the same screen again, a second or more before: from there on it repeats
      for (let i = f.frames.length - 2; i >= 0 && f.loop < 0 && (!events.length || f.frames[i].ms > Math.max(...events.map((e) => Math.min(e.to, 1e9))) + 200); i--)
        if (last.ms - f.frames[i].ms >= 1000 && f.frames[i].px.every((v, k) => v === last.px[k])) f.loop = f.frames[i].ms;
      f.last = last.ms;
    }
    return f;
  }

  /* power on with these keys down (BOOT_KEYS): the ones the page holds, and a tap of `tap` ms */
  B.power = (keys = 0, tap = 0) => {
    events = []; install = null; p = 0; held = tap ? 0 : keys; B.on = true; B.state = "";
    if (keys) for (let k = 1; k < 16; k <<= 1) if (keys & k) events.push({ key: k, from: 0, to: tap || Infinity });
    r = run(BOOT_AHEAD);
  };
  B.keys = (now) => {
    if (now === held || r && r.usb && B.state === "usb") return;
    for (let k = 1; k < 16; k <<= 1) {
      if (now & ~held & k) events.push({ key: k, from: p, to: Infinity });
      else if (held & ~now & k) for (const e of events) if (e.key === k && e.to === Infinity) e.to = Math.max(p, e.from + 90);
    }
    held = now;
    r = run(p + BOOT_AHEAD);
  };
  B.install = (image) => { install = { at: p + 300, image }; r = run(p + 60000); };
  B.damage = () => { flash.fill(0, 0x20000, 0x20100); };
  B.flash = () => flash;

  /* `dt` ms later: what to show, or null once the firmware has started */
  B.tick = (dt) => {
    p += dt;
    if (!r.end && p > r.until) {
      if (held) r = run(p + BOOT_AHEAD);
      else if (r.loop >= 0) p = r.loop + (p - r.last) % (r.last - r.loop);
      else p = r.until;
    }
    if (r.end && p >= r.endMs) {
      flash = r.flash;
      if (r.end === 1) { B.on = false; return null; }
      if (r.usb) B.state = "usb";
      else { const k = held; B.power(k); }
    }
    let f = null;
    for (const g of r.frames) { if (g.ms > p) break; f = g; }
    if (B.state !== "usb") B.state = install ? "install" : f && f.midi ? "midi" : "menu";
    return f || { ms: -1, px: null, lights: 0 };
  };

  /* a unit's flash: Tugboat's package installed by the bootloader itself on an empty one */
  B.prepare = (image) => {
    flash = new Uint8Array(1048576).fill(255);
    events = []; install = { at: 1000, image };
    const f = run(60000);
    if (f.end !== 3) throw new Error("the bootloader did not take the package");
    flash = f.flash; install = null;
    let at = -1;                                     /* the boot area is not the bootloader's to write: from the package too */
    for (let i = 0; at < 0 && i + 0x4040 < image.length; i++) { let k = 0; while (k < 64 && image[i + 0x4000 + k] === flash[0x4000 + k]) k++; if (k === 64) at = i; }
    if (at < 0) throw new Error("no boot area in the package");
    flash.set(image.subarray(at, at + 0x4000));
    bootWaveList(flash);
  };
  return B;
}
