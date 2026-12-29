// SPDX-License-Identifier: GPL-3.0-only
// The web editor's module code against the firmware's (tests/module_web_test.py builds and calls this).
import { readFileSync } from "node:fs";
import { join } from "node:path";
import vm from "node:vm";

const [dir, ...names] = process.argv.slice(2);
let bad = 0;
const ok = (c, what) => { console.log(`   ${c ? "ok  " : "FAIL"} ${what}`); if (!c) bad++; };
const eq = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);
const html = readFileSync(new URL("../web/editor.html", import.meta.url), "utf8");
const E = vm.runInNewContext(html.slice(html.indexOf("/*PROTO-BEGIN*/"), html.indexOf("/*PROTO-END*/")) + ";({ MOD, Link, parse, req, CMD, crc32 })",
  { setTimeout, clearTimeout, setInterval, clearInterval, console, TextEncoder, TextDecoder, Blob, Response });
const { MOD } = E, file = {}, placed = {};
for (const n of names) { file[n] = new Uint8Array(readFileSync(join(dir, n + ".tbm"))); placed[n] = new Uint8Array(readFileSync(join(dir, n + ".placed"))); }

const mod = new WebAssembly.Module(readFileSync(join(dir, "fm1.wasm")));
const env = Object.fromEntries(WebAssembly.Module.imports(mod).map((i) => [i.name, (x) => Math[i.name.replace(/f$/, "")]?.(x) ?? 0]));
const w = new WebAssembly.Instance(mod, { env }).exports;
const mem = () => new Uint8Array(w.memory.buffer);
let lose = () => false, frames = 0;                    /* lose(): this reply does not arrive */
const link = new E.Link((d) => {
  mem().set(d, w.play_rx());
  w.play_sysex(d.length);
  const n = w.play_tx_take(), a = mem().slice(w.play_tx(), w.play_tx() + n);
  frames++;
  if (!lose()) setTimeout(() => link.receive(a), 0);
}, { timeout: 60 });
const rq = (r, o = {}) => link.request(r, { ...o, timeout: 60 });
const NOR = w.play_nor(), AREA = 0x93000, FIRST = AREA + 0x1000, END = 0xB3000;
const nor = (a = 0, b = 0x100000) => mem().slice(NOR + a, NOR + b);
const list = () => MOD.list(rq), info = async () => E.parse[E.CMD.INFO](await rq(E.req.info()));
const live = (l) => l.items.filter((i) => i.state === 1).map((i) => `${i.name}${i.rc ? "!" + i.rc : ""}${i.runs ? "*" : ""}`).join(" ");
const fails = async (p) => { try { await p; return null; } catch (e) { return e.rc ?? e.message; } };

w.play_start();
const was = nor();
const outside = () => { const n = nor(); return eq(n.subarray(0, FIRST), was.subarray(0, FIRST)) && eq(n.subarray(END), was.subarray(END)); };
const i0 = await info();
ok((i0.caps & 5) === 5 && i0.engines[5] === "MISSING" && i0.engines[7] === "MISSING", "web: INFO says that modules can be installed; VOICE and WHEEL are not built in");
const l0 = await list();
ok(l0.items.length === 0 && l0.free === 496 && l0.run === 496 && l0.first === 16 && l0.pages === 512, "web: an empty area, 124 KB free");
const rack = names.filter((n) => !["phase", "drums", "juno", "phys"].includes(n));   /* (what fits, with room left to replace a few) */
ok(names.every((n) => MOD.check(file[n]) && MOD.unfit(MOD.head(file[n]), l0) === null), `web: ${names.length} module files belong to this firmware (the struct hash of the FM-1's compiler is the same)`);
ok(names.every((n) => eq(MOD.place(file[n], 0x02090000 + 0x4300), placed[n])), "web: relocated by the page as by tools/build_module.py");
{
  let miss = 0;
  for (let i = 0; i < file.fx_ring.length * 8; i++) { const b = file.fx_ring.slice(); b[i >> 3] ^= 1 << (i & 7); if (i >> 3 < 60 && MOD.check(b)) miss++; else if (i >> 3 >= 64 && MOD.check(b)) miss++; }
  for (let n = 0; n < file.fx_ring.length; n++) if (MOD.check(file.fx_ring.slice(0, n))) miss++;
  ok(miss === 0, "web: a damaged or shortened file is refused before anything is sent");
}
for (const n of rack) await MOD.install(rq, file[n]);
let l = await list();
ok(l.items.length === rack.length && l.items.every((i) => i.state === 1 && !i.rc && !i.runs), `web: installed: ${live(l)}`);
ok(l.items.every((i, k) => i.page === (k ? l.items[k - 1].page + MOD.pages(l.items[k - 1].size) : 16)), "web: one behind the other");
ok(l.items.every((i, k) => eq(nor(AREA + i.page * 256, AREA + i.page * 256 + i.size), MOD.place(file[rack[k]], MOD.AREA + i.page * 256, MOD.ON))), "web: in the flash: the file, relocated, on");
ok(outside(), "web: nothing else in the flash changed");
w.play_restart();
l = await list();
const i1 = await info();
ok(l.items.every((i) => i.runs) && i1.engines[5] === "VOICE" && i1.engines[7] === "WHEEL", "web: after a restart all run: VOICE and WHEEL are back under their numbers");
ok(await fails(MOD.install(rq, file.fx_ring)) === MOD.RC.USED, "web: the same again is refused without 'replace'");
await MOD.install(rq, file.fx_ring, { replace: true });
l = await list();
ok(l.items.filter((i) => i.name === "RING" && i.state === 1).length === 1, "web: replaced: one RING is on");
ok(eq(await MOD.read(rq, l.items.find((i) => i.name === "WHEEL")), nor(...(() => { const i = l.items.find((x) => x.name === "WHEEL"), a = AREA + i.page * 256; return [a, a + i.size]; })())), "web: read back");
w.play_song(1);
ok(await fails(MOD.install(rq, file.phase, { replace: true })) === MOD.RC.BUSY && await fails(MOD.remove(rq, 16)) === MOD.RC.BUSY, "web: refused while the song plays");
w.play_song(0);
{                                                     /* replies that get lost: the page asks again, the FM-1 takes it as done */
  let k = 0;
  lose = () => ++k % 5 === 0;
  await MOD.install(rq, file.formant, { replace: true });
  lose = () => false;
  l = await list();
  ok(l.items.filter((i) => i.name === "VOICE" && i.state === 1 && !i.rc).length === 1, "web: every fifth reply lost: installed once");
}
/* TIDY, with a few of them (a cut at each write) */
const few = ["drawbar", "formant", "fx_ring", "fx_vowel", "phase"];
const text = (x) => x.items.map((i) => i.name).sort().join();
const order = (x) => x.items.reduce((at, i) => (i.page === at ? at + MOD.pages(i.size) : -1), 16) > 0;
async function mess() {                               /* gaps in front, in the middle and at the end */
  w.play_start();
  for (const n of few) await MOD.install(rq, file[n]);
  await MOD.install(rq, file.drawbar, { replace: true });
  await MOD.install(rq, file.phase, { replace: true });
  await MOD.install(rq, file.fx_ring, { replace: true });
  w.play_restart();
  return list();
}
const want = "PHASE,RING,VOICE,VOWEL,WHEEL";
l = await mess();
const p = MOD.plan(l);
let kept = null, sawKept = 0;
const keep = async (f) => { kept = f ? f.map((b) => b.slice()) : null; if (f) sawKept = f.length; };
await MOD.tidy(rq, { keep });
let l2 = await list();
ok(p && l.free < l2.free && l2.free === l2.run && order(l2) && text(l2) === want && kept === null && sawKept === p.move.length, `web: tidied: ${l.free} pages free before, ${l2.free} after, in one piece`);
ok(MOD.plan(l2) === null, "web: tidied: nothing left to do");
ok(l2.items.every((i) => !i.runs) || p.stay.length > 0, "web: tidied: the modules start with the next restart");
w.play_restart();
ok((await list()).items.every((i) => i.runs) && outside(), "web: tidied: all run after it, nothing else changed");
{                                                     /* the power goes at every write and erase of a TIDY */
  let k = 1, lost = 0, whole = 0, again = 0;
  for (; k < 500; k++) {
    await mess();
    kept = null;
    w.play_cut(k, (k * 37) % 256);
    const err = await fails(MOD.tidy(rq, { keep }));
    if (!w.play_dead()) { w.play_cut(-1, 0); if (err !== null) lost++; break; }
    if (err === null) lost++;
    w.play_restart();
    for (const b of kept || []) {                     /* as "Put them back" */
      const h = MOD.head(b), x = await list();
      if (!x.items.some((i) => i.state === 1 && !i.rc && i.kind === h.kind && i.id === h.id)) { await MOD.install(rq, b, { replace: true }); again++; }
    }
    w.play_restart();
    const x = (await list()).items.filter((i) => i.state === 1 && !i.rc && i.runs).map((i) => i.name).sort().join();
    if (x === want && outside()) whole++;
  }
  ok(k > 20 && lost === 0 && whole === k - 1 && again > 0, `web: TIDY cut at each of its ${k - 1} writes: all modules back every time`);
}
console.log(`modules, web to firmware: ${bad ? bad + " WRONG" : "all as expected"} (${frames} frames)`);
process.exit(bad ? 1 : 0);
