/* The editor's simulator: the 3D model (web/fm1_model.js) played by the firmware itself (play_worker.js, fm1.wasm). Put into the
 * editor by web/make_site.py. makePlay(its canvas, say(the control pointed at), where the keyboard's letters go) -> { access: a Web MIDI access with
 * this FM-1, run(on), size(big), .. }, or throws. */
async function makePlay(cv, say, keysAt) {
  const r = await fetch("fm1.wasm");
  if (!r.ok) throw new Error("no fm1.wasm");
  const wasm = await r.arrayBuffer(), w = new Worker("play_worker.js");
  const ready = new Promise((ok, bad) => { w.addEventListener("message", (e) => { if (e.data.ready) ok(); }); w.onerror = (e) => bad(new Error(e.message || "worker")); });
  w.postMessage({ wasm }, [wasm]);
  await ready;

  /* ---- MIDI: the editor's requests go to the firmware, its answers and changes come back ---- */
  const input = { id: "play-in", name: "Tugboat", type: "input", state: "connected", onmidimessage: null };
  const output = { id: "play-out", name: "Tugboat", type: "output", state: "connected", send: (d) => w.postMessage({ sysex: Uint8Array.from(d) }) };
  const access = { inputs: new Map([[input.id, input]]), outputs: new Map([[output.id, output]]), onstatechange: null };

  /* ---- the sound: from the first press on (browsers allow none before) ---- */
  let ctx = null, gain = null, tap = null, volume = .7;
  async function sound() {
    if (ctx) { if (ctx.state !== "running") ctx.resume(); return; }
    try { if (navigator.audioSession) navigator.audioSession.type = "playback"; } catch (e) { /* as it is */ }   /* (iPhone: not muted by the ring switch) */
    ctx = new AudioContext({ sampleRate: 44100, latencyHint: "interactive" });
    const src = `registerProcessor("fm1", class extends AudioWorkletProcessor {
      constructor() { super(); this.q = []; this.at = 0; this.have = 0; this.asked = 0; this.port.onmessage = (e) => { this.port2 = e.data; this.port2.onmessage = (m) => { this.q.push(m.data); this.have += m.data.length / 2; this.asked--; }; }; }
      process(_, [o]) {
        const n = o[0].length;
        if (this.port2) while (this.have + this.asked * 704 < 2112) { this.asked++; this.port2.postMessage(0); }
        for (let i = 0; i < n && this.q.length; i++) {
          const b = this.q[0]; o[0][i] = b[this.at]; o[1][i] = b[this.at + 1]; this.at += 2; this.have--;
          if (this.at >= b.length) { this.q.shift(); this.at = 0; }
        }
        return true;
      } });`;
    const url = URL.createObjectURL(new Blob([src], { type: "text/javascript" }));
    await ctx.audioWorklet.addModule(url); URL.revokeObjectURL(url);
    const node = new AudioWorkletNode(ctx, "fm1", { numberOfInputs: 0, outputChannelCount: [2] }), ch = new MessageChannel();
    gain = ctx.createGain(); gain.gain.value = volume * volume; node.connect(gain).connect(ctx.destination);
    tap = ctx.createAnalyser(); tap.fftSize = 4096; tap.smoothingTimeConstant = .6; node.connect(tap);   /* (the editor's scope) */
    node.port.postMessage(ch.port1, [ch.port1]); w.postMessage({ audio: ch.port2 }, [ch.port2]);
  }

  /* ---- the picture ---- */
  const fm1 = makeFM1(cv, document.querySelector(".brand svg"), 1), L = LAYOUT;
  fm1.fx.glow = false;
  for (const it of fm1.items) if (it.spec === .035 && !it.knob) it.spec = .008;   /* seen from here the light would mirror in the case: keep it black */
  const st = { id: -1, lo: 0, hi: 0, buttons: 0, held: 0, demo: 0, keys: 0, pos: [0, 0, 0, 0, 0, 0, 0] };
  const F2 = document.createElement("canvas"); F2.width = F2.height = 240;
  F2.className = "fm1lcd"; F2.setAttribute("aria-hidden", "true"); cv.after(F2);   /* on a phone also shown under the FM-1, big enough to read */
  const g2 = F2.getContext("2d"), img = g2.createImageData(240, 240), rgba = new Uint32Array(img.data.buffer);
  let big = false, live = false, raf = 0, view = { rx: 30, rz: 0, x: 450, y: 268 }, W = 0, H = 0, k = 1, D = 1;
  function size() {
    const box = cv.parentElement.getBoundingClientRect(), dpr = Math.min(devicePixelRatio || 1, 2);
    if (!box.width) return;
    W = cv.parentElement.clientWidth; H = big ? Math.max(Math.min(300, W * .64), Math.min(W * .62, innerHeight - 170)) : W * .62;
    cv.style.height = H + "px"; cv.width = Math.round(W * dpr); cv.height = Math.round(H * dpr);
    view.rx = big ? 26 : 0; k = Math.min(W / (big ? 985 : 940), H / (big ? 575 : 570)); D = Math.max(W, 400) * 3.4;
    kick(); labels();
  }
  function tick() {
    raf = 0; if (!fm1 || !W || !cv.isConnected) return;
    fm1.apply(0, [st.id, 0, st.lo, st.hi, st.buttons | st.held | st.demo, st.keys, ...st.pos], () => { fm1.SX.imageSmoothingEnabled = false; fm1.SX.drawImage(F2, 0, 0, 480, 480); });
    for (const it of fm1.items) if (it.knob === "MASTER") it.st[0].ta = fm1.potAngle(volume);
    const more = fm1.settle(0, false);
    fm1.draw(view, W, H, k, [.5, .5], D, [cv.width, cv.height], 0);
    if (more) kick();
  }
  /* ---- the bootloader: fetched when first asked for ---- */
  let bootSays = null, bootWait = null;
  async function power(how, pkg, damage) {
    if (!bootWait) bootWait = (async () => {
      const [a, b] = await Promise.all([fetch("mboot.wasm"), fetch(pkg.url)]);
      if (!a.ok || !b.ok) throw new Error("no bootloader here");
      const wasm = await a.arrayBuffer(), image = pkg.image(new Uint8Array(await b.arrayBuffer()));
      await new Promise((ok, bad) => {
        const l = ({ data: m }) => { if (m.bootReady === undefined) return; w.removeEventListener("message", l); if (m.bootReady) ok(); else bad(new Error(m.error)); };
        w.addEventListener("message", l); w.postMessage({ bootwasm: wasm, image }, [wasm, image.buffer]);
      });
    })().catch((e) => { bootWait = null; throw e; });
    await bootWait; w.postMessage({ power: how, damage });
  }
  const kick = () => { if (!raf) raf = requestAnimationFrame(tick); };
  w.addEventListener("message", ({ data: m }) => {
    if (m.sysex) { if (input.onmidimessage) input.onmidimessage({ data: m.sysex }); return; }
    if (m.boot !== undefined && bootSays) bootSays(m.boot);
    if (m.lo === undefined) return;
    st.lo = m.lo; st.hi = m.hi;
    if (m.screen) {
      const s = new DataView(m.screen.buffer);
      for (let i = 0; i < 57600; i++) { const p = s.getUint16(i * 2), a = p >> 11, b = p >> 5 & 63, c = p & 31;
        rgba[i] = (255 << 24 | (c << 3 | c >> 2) << 16 | (b << 2 | b >> 4) << 8 | (a << 3 | a >> 2)) >>> 0; }
      g2.putImageData(img, 0, 0); st.id = m.id;
    }
    kick();
  });

  /* ---- what is under the pointer: the ray through it, met with the plane each kind of control's top lies in ---- */
  const KEYN = [1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25, 0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26];
  function onPlane(px, py, z) {
    const u = (px - W / 2) / D, q = -(py - H / 2) / D, a = view.rx * Math.PI / 180, c = Math.cos(a), s = Math.sin(a), Z = z * k;
    const Y = (q * D - q * c * Z - s * Z) / (c - q * s);
    return [view.x + u * (D + s * Y - c * Z) / k, view.y - Y / k];
  }
  function hit(e) {
    const b = cv.getBoundingClientRect(), px = e.clientX - b.left, py = e.clientY - b.top;
    for (const z of [fm1.KH, fm1.KH / 2, 0]) { const [x, y] = onPlane(px, py, z); for (const [n, kx, ky] of L.knobs) if (Math.hypot(x - kx, y - ky) < 23) return { knob: n }; }
    const [x, y] = onPlane(px, py, 11), inside = (cx, cy, w_, h_) => Math.abs(x - cx) <= w_ / 2 + 2 && Math.abs(y - cy) <= h_ / 2 + 2;
    for (const [n, cx, cy, w_, h_] of L.buttons) if (inside(cx, cy, w_, h_)) return { button: n, at: [x - cx, y - cy] };
    for (let i = 0; i < L.keys.length; i++) { const [cx, cy, w_, h_] = L.keys[i]; if (inside(cx, cy, w_, h_)) return { key: KEYN[i], at: [x - cx, y - cy] }; }
    return null;
  }

  /* on a control, or on the silicone between two: not the case */
  function over(e) {
    if (hit(e)) return true;
    const b = cv.getBoundingClientRect(), [x, y] = onPlane(e.clientX - b.left, e.clientY - b.top, 6);
    return [...L.buttons.map((q) => q.slice(1)), ...L.keys].some(([cx, cy, w_, h_]) => Math.abs(x - cx) <= w_ / 2 + 14 && Math.abs(y - cy) <= h_ / 2 + 14);
  }

  /* ---- playing it ---- */
  const bit = (n) => 1 << fm1.BTN_N.indexOf(n);
  const sendButtons = () => { w.postMessage({ buttons: (st.buttons | st.held) >>> 0 }); kick(); };
  const sendKeys = () => { w.postMessage({ keys: st.keys >>> 0 }); kick(); };
  function turn(n, d) {
    if (!d) return;
    if (n === "MASTER") { volume = Math.min(1, Math.max(0, volume + d * .03)); if (gain) gain.gain.setTargetAtTime(volume * volume, ctx.currentTime, .02); kick(); return; }
    const e = fm1.KNOB_N.indexOf(n); st.pos[e] += d; w.postMessage({ turn: [e, d] }); kick();
  }
  const downs = new Map();                            /* pointer -> what it holds */
  const tell = (h) => say(h ? h.knob || h.button || "KEYS" : null);
  cv.addEventListener("pointerdown", (e) => {
    if (e.button) return;
    cv.focus({ preventScroll: true }); sound(); const h = hit(e); if (!h) return;
    e.preventDefault(); cv.setPointerCapture(e.pointerId); tell(h);
    if (h.at) fm1.touch(h.button || "K" + h.key, ...h.at);            /* the silicone gives where the finger is */
    if (h.button) {
      if (e.shiftKey) { st.held ^= bit(h.button); sendButtons(); return; }
      if (st.held & bit(h.button)) { st.held &= ~bit(h.button); sendButtons(); return; }
      st.buttons |= bit(h.button); sendButtons();
    } else if (h.key !== undefined) { st.keys |= 1 << h.key; sendKeys(); }
    downs.set(e.pointerId, { ...h, y: e.clientY, x: e.clientX, acc: 0 });
  });
  cv.addEventListener("pointermove", (e) => {
    const p = downs.get(e.pointerId);
    if (!p) { const h = hit(e); cv.style.cursor = !h ? big ? "" : "grab" : h.knob ? "ns-resize" : "pointer"; if (e.pointerType === "mouse" && h) tell(h); return; }
    if (p.knob) { p.acc += (p.y - e.clientY + e.clientX - p.x) / 7; p.y = e.clientY; p.x = e.clientX; const n = Math.trunc(p.acc); p.acc -= n; turn(p.knob, n); }
    else if (p.key !== undefined) { const h = hit(e); if (h && h.key !== undefined) { fm1.touch("K" + h.key, ...h.at); kick(); } if (h && h.key !== undefined && h.key !== p.key) { st.keys = st.keys & ~(1 << p.key) | 1 << h.key; p.key = h.key; sendKeys(); } }   /* a slide over the keys */
  });
  const up = (e) => {
    const p = downs.get(e.pointerId); if (!p) return; downs.delete(e.pointerId);
    if (p.button) { st.buttons &= ~bit(p.button); sendButtons(); } else if (p.key !== undefined) { st.keys &= ~(1 << p.key); sendKeys(); }
  };
  cv.addEventListener("pointerup", up); cv.addEventListener("pointercancel", up);
  let wheel = 0;
  cv.addEventListener("wheel", (e) => {
    const h = hit(e); if (!h || !h.knob) return;
    e.preventDefault(); wheel -= e.deltaMode || Math.abs(e.deltaY) >= 50 ? Math.sign(e.deltaY) : e.deltaY / 40;   /* a mouse's notch: one step; a trackpad: by the way it went */
    const n = Math.trunc(wheel); wheel -= n; turn(h.knob, n);
  }, { passive: false });
  /* the computer's keys: the row A.. the white keys from F3, the row above it the black ones */
  const PC = { KeyA: 0, KeyW: 1, KeyS: 2, KeyE: 3, KeyD: 4, KeyR: 5, KeyF: 6, KeyG: 7, KeyY: 8, KeyH: 9, KeyU: 10, KeyJ: 11, KeyK: 12, KeyO: 13, KeyL: 14, KeyP: 15, Semicolon: 16, BracketLeft: 17, Quote: 18 };
  /* its buttons: 1 .. 0 as they come, Z X the octaves; Space, Enter and the arrows only while nothing else on the page has the focus */
  const PB = { Digit1: "FX", Digit2: "SEL", Digit3: "ENV", Digit4: "LFO", Digit5: "EDIT", Digit6: "GLO", Digit7: "HOME", Digit8: "SAVE", Digit9: "ARP", Digit0: "SEQ", KeyZ: "OCT\u2212", KeyX: "OCT+", Space: "PLAY/STOP", Enter: "REC" };
  const KNOBS = ["KNOB 1", "KNOB 2", "KNOB 3", "KNOB 4", "SELECT", "ALGORITHM", "PRESETS", "MASTER"];
  let knob = 0;
  const typing = (e) => /^(INPUT|SELECT|TEXTAREA)$/.test(e.target.tagName) && !/^(range|checkbox)$/.test(e.target.type) || e.target.isContentEditable;
  const free = () => document.activeElement === cv || document.activeElement === document.body || !document.activeElement;
  addEventListener("keydown", (e) => {
    if (!live || e.ctrlKey || e.metaKey || e.altKey || typing(e)) return;
    const n = PC[e.code], b = PB[e.code], a = /^Arrow(Up|Down|Left|Right)$/.exec(e.code);
    if ((a || e.code === "Space" || e.code === "Enter") && !free()) return;
    if (n === undefined && !b && !a) return;
    e.preventDefault(); sound();
    if (a) {
      if (a[1] === "Left" || a[1] === "Right") { knob = (knob + (a[1] === "Right" ? 1 : KNOBS.length - 1)) % KNOBS.length; labels(); }
      else turn(KNOBS[knob], a[1] === "Up" ? 1 : -1);
      say(KNOBS[knob]);
    } else if (e.repeat) return;
    else if (b) { fm1.touch(b); st.buttons |= bit(b); sendButtons(); say(b); }
    else { fm1.touch("K" + n); st.keys |= 1 << n; sendKeys(); }
  });
  addEventListener("keyup", (e) => {
    const n = PC[e.code], b = PB[e.code];
    if (b && st.buttons & bit(b)) { st.buttons &= ~bit(b); sendButtons(); }
    if (n !== undefined && st.keys >> n & 1) { st.keys &= ~(1 << n); sendKeys(); }
  });
  /* the keyboard's letters, on the controls they are for */
  function labels() {
    if (!keysAt || keysAt.hidden || !W) return;
    const a = view.rx * Math.PI / 180, c = Math.cos(a), s = Math.sin(a), out = [];
    const put = (text, x, y, z, now) => {                 /* (onPlane, the other way) */
      const X = (x - view.x) * k, Y = -(y - view.y) * k, Z = z * k, d = D + s * Y - c * Z, i = document.createElement("kbd");
      i.textContent = text; i.classList.toggle("now", !!now);
      i.style.left = W / 2 + D * X / d + "px"; i.style.top = H / 2 - D * (Y * c + s * Z) / d + "px"; out.push(i);
    };
    const cap = (code) => ({ Space: big ? "Space" : "\u2423", Enter: big ? "Enter" : "\u21B5", Semicolon: ";", BracketLeft: "[", Quote: "'" })[code] || code.replace(/^(Key|Digit)/, "");
    for (const [code, n] of Object.entries(PB)) { const q = L.buttons.find((x) => x[0] === n); if (q) put(cap(code), q[1], q[2] + q[4] * .52, 11); }
    for (const [code, n] of Object.entries(PC)) { const q = L.keys[KEYN.indexOf(n)]; if (q) put(cap(code), q[0], q[1] + q[3] * .4, 11); }
    const q = L.knobs.find((x) => x[0] === KNOBS[knob]); if (q) put("\u2191\u2193", q[1], q[2], fm1.KH, true);
    keysAt.replaceChildren(...out);
  }
  const letGo = () => { st.keys = st.buttons = st.held = 0; downs.clear(); sendKeys(); sendButtons(); };
  addEventListener("blur", letGo);
  addEventListener("pointerdown", () => { if (ctx && live) sound(); });
  addEventListener("pointerup", () => { if (ctx && live) sound(); });      /* (Safari on a touch screen: a finger going down is no leave to play, going up is) */
  new ResizeObserver(() => requestAnimationFrame(() => { if (cv.parentElement.clientWidth !== W) size(); })).observe(cv.parentElement); addEventListener("resize", size);
  return { access, power, tap: () => (live && ctx && ctx.state === "running" ? tap : null), press(n) { st.demo = n ? bit(n) : 0; if (n) fm1.touch(n); kick(); }, flash: () => w.postMessage({ flash: true }), onBoot(f) { bootSays = f; }, over, labels,
    size(b) { big = b; size(); },
    run(on) {                                          /* off: it stands still, silent, and goes on from there */
      live = on; if (!on) letGo(); w.postMessage({ pause: !on });
      if (!on) { if (ctx) ctx.suspend(); } else if (ctx || navigator.userActivation && navigator.userActivation.isActive) sound();
      kick();
    } };
}
