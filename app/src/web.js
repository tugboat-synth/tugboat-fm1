/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* What the editor needs and the system's web view does not have: Web MIDI (main.rs does the MIDI), confirm() and
 * prompt() (native windows; the page waits for them, as in a browser). Runs before the page's own scripts. */
(() => {
  if (window.top !== window || !window.__TAURI_INTERNALS__) return;
  const invoke = (c, a, o) => window.__TAURI_INTERNALS__.invoke(c, a, o);
  const ask = (kind, text, def = "") => {
    const x = new XMLHttpRequest();
    x.open("POST", "tugask://localhost/" + kind, false);
    x.send(JSON.stringify([String(text ?? ""), String(def ?? "")]));
    return JSON.parse(x.responseText);
  };
  if (!/Windows/.test(navigator.userAgent)) {           /* (Windows' web view has all three) */
    window.confirm = (m) => ask("confirm", m);
    window.prompt = (m, d) => ask("prompt", m, d);
    window.alert = (m) => { ask("alert", m); };
  }

  let access = null, started = null;
  const ports = new Map();                              /* by kind + id: the same object when a device comes back */
  const box = [];                                       /* messages out, in order, all that wait in one call */
  let sending = false;
  async function pump() {
    if (sending) return;
    sending = true;
    while (box.length) {
      const now = box.splice(0), body = new Uint8Array(now.reduce((n, [i, d]) => n + 6 + i.length + d.length, 0));
      const v = new DataView(body.buffer);
      let at = 0;
      for (const [i, d] of now) {
        v.setUint16(at, i.length, true); v.setUint32(at + 2, d.length, true);
        body.set(i, at + 6); body.set(d, at + 6 + i.length);
        at += 6 + i.length + d.length;
      }
      try { await invoke("midi_send", body); } catch (e) { console.warn("MIDI out:", e); }
    }
    sending = false;
  }
  class Port extends EventTarget {
    constructor(type, id, name) {
      super();
      Object.assign(this, { type, id, name, manufacturer: "", version: "", state: "connected", connection: "closed", onstatechange: null });
      this.raw = new TextEncoder().encode(id);
      this.on = null;
    }
    get onmidimessage() { return this.on; }
    set onmidimessage(f) { this.on = f; if (f) this.open().catch(() => {}); }
    async open() {
      if (this.connection === "open") return this;
      await invoke("midi_open", { input: this.type === "input", id: this.id });
      this.connection = "open";
      return this;
    }
    async close() {
      if (this.connection === "open") { this.connection = "closed"; await invoke("midi_close", { input: this.type === "input", id: this.id }); }
      return this;
    }
    send(data) {
      if (this.state !== "connected") throw new DOMException("the port is gone", "InvalidStateError");
      if (this.connection !== "open") this.open().catch(() => {});
      box.push([this.raw, Uint8Array.from(data)]);
      pump();
    }
  }
  const tell = (p) => {
    const e = new Event("statechange");
    Object.defineProperty(e, "port", { value: p });
    if (p.onstatechange) p.onstatechange(e);
    if (access.onstatechange) access.onstatechange(e);
    access.dispatchEvent(e);
  };
  async function look(quiet) {
    const now = await invoke("midi_ports"), seen = new Set();
    for (const [input, id, name] of now) {
      const k = (input ? "i" : "o") + id, map = input ? access.inputs : access.outputs;
      seen.add(k);
      let p = ports.get(k);
      if (!p) ports.set(k, p = new Port(input ? "input" : "output", id, name));
      if (map.has(id)) continue;
      const again = p.connection === "pending" || !!p.on;
      p.name = name; p.state = "connected"; p.connection = "closed";
      map.set(id, p);
      if (again) await p.open().catch(() => {});
      if (!quiet) tell(p);
    }
    for (const [k, p] of ports) {
      const map = p.type === "input" ? access.inputs : access.outputs;
      if (seen.has(k) || !map.has(p.id)) continue;
      map.delete(p.id);
      p.state = "disconnected";
      if (p.connection === "open") { p.connection = "pending"; invoke("midi_close", { input: p.type === "input", id: p.id }).catch(() => {}); }
      tell(p);
    }
  }
  async function start() {
    access = Object.assign(new EventTarget(), { inputs: new Map(), outputs: new Map(), sysexEnabled: true, onstatechange: null });
    const ch = new window.__TAURI__.core.Channel();
    ch.onmessage = (m) => {                             /* the id's length, the id, the bytes */
      const u = new Uint8Array(m), n = u[0], p = ports.get("i" + new TextDecoder().decode(u.subarray(1, 1 + n)));
      if (!p) return;
      const e = new Event("midimessage");
      Object.defineProperty(e, "data", { value: u.slice(1 + n) });
      if (p.on) p.on(e);
      p.dispatchEvent(e);
    };
    await invoke("midi_start", { to: ch });
    await look(true);
    (async function again() { await look(false).catch(() => {}); setTimeout(again, 500); })();
    return access;
  }
  Object.defineProperty(navigator, "requestMIDIAccess", { value: () => (started = started || start()) });
})();
