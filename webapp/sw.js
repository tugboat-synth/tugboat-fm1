// SPDX-License-Identifier: GPL-3.0-only
// Tugboat 1.1 (after SLOOP 2.6): the site without internet (webapp/sw.js, made by web/make_site.py). Opened once online, the
// installer, the editor and the firmware they install are kept here; offline they come from this copy, still on
// https, so Web MIDI asks as usual (a downloaded file on Android opens as content://, where Chrome refuses MIDI).
// Online the network always wins (the page as published, never an old one); the copy is only the fallback.
// A new site (any file changed) is a new sw.js: the new copy replaces the old one.
const STAMP = "26.1-c31c21c277dc";                          // version + a hash of the files
const CACHE = "tugboat-site-" + STAMP;
const FILES = ["../firmware/tugboat-26.1.fwsc", "editor/", "editor/fm1.wasm", "editor/mboot.wasm", "editor/modules/acid.tbm", "editor/modules/blade.tbm", "editor/modules/catalog.json", "editor/modules/clavi.tbm", "editor/modules/digital.tbm", "editor/modules/drawbar.tbm", "editor/modules/drums.tbm", "editor/modules/five.tbm", "editor/modules/formant.tbm", "editor/modules/fx_air.tbm", "editor/modules/fx_amp.tbm", "editor/modules/fx_bbd.tbm", "editor/modules/fx_chain.tbm", "editor/modules/fx_cloud.tbm", "editor/modules/fx_comb.tbm", "editor/modules/fx_dimen.tbm", "editor/modules/fx_echo.tbm", "editor/modules/fx_ensem.tbm", "editor/modules/fx_gate.tbm", "editor/modules/fx_gated.tbm", "editor/modules/fx_harmo.tbm", "editor/modules/fx_laddr.tbm", "editor/modules/fx_lofi.tbm", "editor/modules/fx_muff.tbm", "editor/modules/fx_octav.tbm", "editor/modules/fx_octfz.tbm", "editor/modules/fx_opto.tbm", "editor/modules/fx_ott.tbm", "editor/modules/fx_pan.tbm", "editor/modules/fx_pultc.tbm", "editor/modules/fx_pump.tbm", "editor/modules/fx_rat.tbm", "editor/modules/fx_reel.tbm", "editor/modules/fx_revrs.tbm", "editor/modules/fx_ring.tbm", "editor/modules/fx_rotor.tbm", "editor/modules/fx_shift.tbm", "editor/modules/fx_sprng.tbm", "editor/modules/fx_stutr.tbm", "editor/modules/fx_trem.tbm", "editor/modules/fx_tubes.tbm", "editor/modules/fx_valve.tbm", "editor/modules/fx_vibe.tbm", "editor/modules/fx_vowel.tbm", "editor/modules/fx_wah.tbm", "editor/modules/fx_wide.tbm", "editor/modules/grand.tbm", "editor/modules/juno.tbm", "editor/modules/linear.tbm", "editor/modules/mallet.tbm", "editor/modules/mono1.tbm", "editor/modules/obie.tbm", "editor/modules/phase.tbm", "editor/modules/phat.tbm", "editor/modules/phys.tbm", "editor/modules/pipes.tbm", "editor/modules/strings.tbm", "editor/modules/super.tbm", "editor/modules/tapes.tbm", "editor/modules/tines.tbm", "editor/modules/trio.tbm", "editor/play_boot.js", "editor/play_worker.js", "editor/songs/songs.json", "editor/wavetables.bin", "icon-192.png", "icon-512.png", "icon-maskable-512.png", "installer/", "tugboat.webmanifest"];                          // relative to this file
const KEEP = new Set(FILES.map((f) => new URL(f, self.location).href));

const key = (url) => {                              // the copy's name of a request: no query, index.html = the folder
  const u = new URL(url);
  u.search = "";
  u.hash = "";
  if (u.pathname.endsWith("/index.html")) u.pathname = u.pathname.slice(0, -10);
  return u.href;
};

self.addEventListener("install", (e) => {
  e.waitUntil((async () => {
    const c = await caches.open(CACHE);
    await c.addAll(FILES.map((f) => new Request(f, { cache: "reload" })));   // all or nothing: never half a site
    await self.skipWaiting();
  })());
});

self.addEventListener("activate", (e) => {
  e.waitUntil((async () => {
    for (const k of await caches.keys())
      if (k.startsWith("tugboat-site-") && k !== CACHE) await caches.delete(k);
    await self.clients.claim();
  })());
});

self.addEventListener("fetch", (e) => {
  const req = e.request;
  if (req.method !== "GET") return;
  const k = key(req.url);
  if (!KEEP.has(k)) return;                         // not ours: the browser as usual
  e.respondWith((async () => {
    try {
      const r = await fetch(req.url, { cache: "no-cache" });   // online: what is published now (by its URL: a
                                                    // page's own request, mode navigate, takes no options)
      if (r.ok) {
        const copy = r.clone();
        e.waitUntil(caches.open(CACHE).then((c) => c.put(k, copy)).catch(() => {}));
      }
      return r;
    } catch (err) {                                 // offline: the copy
      const hit = await caches.match(k, { cacheName: CACHE });
      if (hit) return hit;
      throw err;
    }
  })());
});
