/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Matej Pevec and Tugboat contributors */
/* Tugboat Flasher's panel, in the desktop app only: flasherMount(element) builds it. app/src/flash.rs does the work and
 * sends its whole state after every change; the page only draws it. Nothing is written before the button of the
 * confirmation is pressed, and then only the plan that it showed (its id). */
(() => {
  const CSS = `
  .fl p { margin: 0 0 10px; max-width: 76ch; } .fl .now { color: var(--fg); font-size: 15px; } .fl .now b { font-weight: 600; }
  /* a square is 4 KiB, the least that is erased and written; 16 together are a 64 KiB block, erased at once where all of it changes */
  .fl .flwrap { container: flash / inline-size; margin: 16px 0 12px; } .fl .flmap { display: grid; grid-template-columns: repeat(4, minmax(0, 1fr)); gap: 8px; }
  .fl .flmap div { display: grid; grid-template-columns: repeat(16, minmax(0, 1fr)); gap: 2px; }
  .fl .flmap i { position: relative; height: 18px; border-radius: 3px; background: var(--c); transition: opacity .3s, background-color .35s; }
  .fl .flmap i::after { content: ""; position: absolute; inset: 0; border-radius: inherit; opacity: 0; transition: opacity .35s; background: linear-gradient(135deg, rgb(0 0 0 / .62) 25%, transparent 25% 50%, rgb(0 0 0 / .62) 50% 75%, transparent 75%) 0 0 / 7px 7px; }
  .fl .some .flmap i { opacity: .26; } .fl .flmap i:is(.change, .now, .written, .verified) { opacity: 1; } .fl .flmap i:is(.change, .now)::after { opacity: 1; }
  .fl .flmap i.now { background: var(--fg); } .fl .flmap i.now::after { animation: flrun .5s linear infinite; } .fl .flmap i.written { background: var(--fg2); } .fl .flmap i.verified { background: var(--green); }
  @keyframes flrun { to { background-position-x: 7px; } } @media (prefers-reduced-motion: reduce) { .fl .flmap i, .fl .flmap i::after { transition: none; animation: none !important; } }
  @container flash (max-width: 560px) { .fl .flmap { grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 6px; } .fl .flmap div { gap: 1px; } .fl .flmap i { height: 14px; border-radius: 2px; } }
  .fl .fllegend { display: flex; flex-wrap: wrap; gap: 4px 16px; margin: 0 0 18px; font-size: 13px; color: var(--fg2); }
  .fl .fllegend i { display: inline-block; width: 10px; height: 10px; border-radius: 3px; background: var(--c); margin-right: 6px; } .fl .fllegend i.hatch { background: linear-gradient(135deg, #000 25%, var(--fg2) 25% 50%, #000 50% 75%, var(--fg2) 75%) 0 0 / 5px 5px; }
  .fl .flbox { background: var(--s2); border-radius: 10px; padding: 14px 16px; margin: 14px 0; } .fl .flbox > :last-child { margin-bottom: 0; }
  .fl .flbox button:not(.pri):not(.flrisk) { background: var(--s3); }
  .fl .flbox h3 { margin: 0 0 6px; } .fl .flbox ul { margin: 0 0 10px; padding-left: 18px; } .fl .flbox li { max-width: 76ch; }
  .fl .flwarn { color: var(--orange); } .fl .flbad { color: var(--red); } .fl .flgood { color: var(--green); }
  .fl button.flrisk { background: var(--red); color: #000; font-weight: 600; } .fl progress { width: 100%; margin: 4px 0 8px; display: block; }
  .fl pre { white-space: pre-wrap; margin: 8px 0 0; font-size: 12px; line-height: 17px; color: var(--dim); max-height: 220px; overflow: auto; user-select: text; -webkit-user-select: text; }
  .fl .seg + div:not(:empty) { margin-top: 14px; }
  .fl .flkeep { white-space: normal; } .fl summary { cursor: pointer; color: var(--dim); }`;

  /* the flash's areas: tugboat-flasher's sectormap.rs */
  const AREA = {
    BOOT: ["Bootloader", "#ff621a"], FIRMWARE: ["Firmware", "#ffc618"], MODULES: ["Modules", "#b98a1a"], WAVES: ["Wavetables", "#287cff"],
    LOOPS: ["Loops", "#9e85c5"], SETTINGS: ["Settings", "#c9cbd6"], PAIRINGS: ["Bluetooth", "#6f97cf"], CALIBRATION: ["Calibration", "#f2f2f2"],
    PRESETS: ["Presets", "#e0647a"], SEQUENCES: ["Sequences", "#9e85c5"], SOUNDS: ["Sounds", "#e0647a"], UPDATER: ["Updater", "#3f8f8a"],
    MAC: ["Chip key", "#8d8d96"], free: ["Free", "#33333a"],
  };
  const MARK = { change: "will change", now: "being erased and written", written: "written", verified: "written and checked" };
  const MODES = [["backup", "Back up"], ["restore", "Restore"], ["firmware", "Install firmware"]];     /* (the bootloader: Tugboat Flasher itself) */

  const el = (tag, attrs = {}, ...kids) => {
    const e = document.createElement(tag);
    for (const [k, v] of Object.entries(attrs)) {
      if (k === "text") e.textContent = v;
      else if (k.startsWith("on")) e.addEventListener(k.slice(2), v);
      else if (v !== false && v != null) e.setAttribute(k, v === true ? "" : v);
    }
    e.append(...kids.filter(Boolean));
    return e;
  };
  const MAC = /Mac/.test(navigator.platform);
  const p = (text, cls) => el("p", { text, class: cls });

  window.flasherMount = (host) => {
    if (!window.__TAURI_INTERNALS__ || !host || host.querySelector(".fl")) return;
    let s = null, asking = 0, failed = "";
    const send = (cmd, args) => {
      failed = "";
      window.__TAURI_INTERNALS__.invoke("flash_" + cmd, args).catch((e) => { failed = String(e); draw(); });
    };
    /* the Tugboat that came with the app, as the firmware to install */
    const ours = () => window.tugPkg && "tugboat-" + window.tugPkg.replace(/[^A-Za-z0-9.-]/g, "-") + ".fwsc", bundled = () => send("bundled", { name: ours() });
    let known = false;
    const button = (text, f, cls, off) => el("button", { text, class: cls, disabled: off, onclick: f });
    const choose = (what) => () => send("choose", { what });

    const unit = el("div"), map = el("div", { class: "flmap", role: "img" }), legend = el("div", { class: "fllegend" }),
      modes = el("div", { class: "seg", role: "group", "aria-label": "What to do" }), job = el("div"),
      run = el("div", { "aria-live": "polite" }), log = el("pre"), flash = el("div", {}, el("div", { class: "flwrap" }, map), legend);
    const cells = Array.from({ length: 16 }, () => map.appendChild(el("div"))).flatMap((b) => Array.from({ length: 16 }, () => b.appendChild(el("i"))));
    const root = el("div", { class: "fl" }, el("style", { text: CSS }), unit, flash,
      modes, job, run, el("details", {}, el("summary", { text: "Log" }), log));

    /* a part is made again only when what it shows changed: a button stays the same while the progress runs */
    const part = (node, key, make) => {
      key = JSON.stringify(key);
      if (node.key === key) return;
      node.key = key;
      node.replaceChildren(...make().filter(Boolean));
    };

    function unitPart(d, still) {
      const line = (text) => el("p", { class: "now" }, el("b", { text }));
      if (d) {
        const bad = d.partial ? "A write was not finished. Keep it switched on and install again below, or restore the backup." : d.ok ? "" : "Its firmware: " + d.app;
        return [line(d.model + (s.sim ? " (simulated)" : "") + ", in download mode"),
          p(`Firmware: ${d.firmware} · Bootloader: ${d.bootloader}`, "dim"), bad && p(bad, "flwarn"),
          !d.certain && el("div", { class: "flbox" }, el("h3", { text: "Which model is this?" }),
            p("It could not be told for certain. Firmware or a bootloader for the wrong model can make the unit unusable: choose only if you are sure.", "flwarn"),
            el("ul", {}, ...d.evidence.map((e) => el("li", { text: e }))),
            el("div", { class: "bar" }, button("It is an FM-1", choose("fm1"), "", still), button("It is an SMK-37", choose("smk37"), "", still))),
          el("div", { class: "bar" }, button("Restart the unit", () => send("restart"), "", still || d.partial))];
      }
      if (s.phase === "connecting") return [line("Reading the flash"), p("Do not unplug it or switch it off.")];
      if (s.multiple) return [line("More than one unit is in download mode"), p("Connect only one.")];
      if (s.found) return [line(s.sim ? "A simulated unit is in download mode" : "A unit is in download mode"),
        p("Connecting reads its whole flash and writes nothing." + (MAC ? " macOS asks for an administrator's password, as only an administrator may use this USB mode." : "")),
        el("div", { class: "bar" }, button("Connect", () => send("connect"), "pri", still))];
      if (s.midi) return [line("The FM-1 is connected and running"),
        p("To back it up or install on it, it has to restart into download mode. The sound stops; save what you are working on first. Nothing is written, and switching it off and on brings it back." + (MAC ? " macOS then asks for an administrator's password." : "")),
        el("div", { class: "bar" }, button("Restart into download mode", () => send("download_mode"), "pri", still))];
      if (s.busy) return [line("Waiting for the unit to restart"), p("This takes up to 20 seconds." + (MAC ? " If macOS asks about a removable volume, choose Allow: that is the unit." : ""))];
      return [line("No FM-1 found"), p("Connect it with a USB data cable and switch it on. If its firmware does not start: with Tugboat's bootloader or m-bootloader, hold REC while switching it on.")];
    }

    function jobPart(plan, still) {
      const file = { restore: ["restore", "Choose a backup"], firmware: ["firmware", "Choose a package (.fwsc)"] }[s.mode];
      const boot = Object.keys(s.marks).some((at) => at < 4), kib = plan ? plan.count * 4 : 0, write = plan && plan.kind === "write";
      const name = { backup: "Save a backup", restore: "Restore", firmware: "Install" }[s.mode];
      const out = [
        s.mode === "firmware" && ours() && s.files.firmware !== ours() && el("div", { class: "bar" }, button("Use Tugboat " + window.tugPkg, bundled, "pri", still)),
        file && el("div", { class: "bar" }, button(s.files[file[0]] ? "Choose another" : file[1], () => send("file"), s.files[file[0]] || (s.mode === "firmware" && ours()) ? "" : "pri", still),
          el("span", { text: s.files[file[0]] || "" })),
        s.mode === "restore" && el("div", { class: "bar" }, el("label", { class: "flkeep" },
          el("input", { type: "checkbox", checked: s.keepBoot, disabled: still, onchange: choose("keepboot") }), "Keep the bootloader that is on the unit")),
        s.mode === "backup" && el("div", { class: "bar" }, button("Open the backups folder", () => send("folder")),
          s.last && el("span", { class: "dim", text: `Last: ${s.last.name}, ${s.last.time}` })),
      ];
      if (!plan || plan.kind === "need" || s.phase !== "ready") return out;
      if (plan.kind === "refused") return [...out, el("div", { class: "flbox" }, el("h3", { text: "This cannot be done" }), p(plan.title, "flbad"))];
      if (write && !plan.count) return [...out, p("Nothing to write: it is on the unit already.")];
      const box = el("div", { class: "flbox" }, el("h3", { text: plan.title }),
        write && p(`Changes ${kib} KiB (${plan.count} of 256 sectors): ${plan.ranges}`),
        ...plan.notes.map((n) => p(n, "dim")), ...plan.warnings.map((w) => p(w, "flwarn")));
      if (asking !== plan.id) {
        box.append(el("div", { class: "bar" }, button(name + (write ? " …" : ""), () => {
          if (write) { asking = plan.id; draw(); job.querySelector(".flask").focus(); } else send("start", { plan: plan.id });
        }, "pri", still || !plan.ready)));
        return [...out, box];
      }
      const risk = [
        s.mode === "restore" && "The unit goes back to this backup. Firmware, sounds and settings that are not in it are lost.",
        s.mode === "firmware" && "The firmware on the unit is replaced.",
        boot && "This writes the bootloader, the part that starts the unit. If the power or the cable fails while it is written, the unit may not start again, not even in download mode: repairing that needs extra hardware.",
      ].filter(Boolean);
      box.append(el("h3", { text: "Write to the unit?" }), ...risk.map((t) => p(t, boot || s.mode === "restore" ? "flbad" : "")),
        p((s.recovery ? `The backup of this session is ${s.recovery}.` : "A full backup is saved first.") + " Everything written is checked. Keep the cable in and the unit on until it is done."),
        el("div", { class: "bar" }, el("button", { text: "Cancel", class: "flask", onclick: () => { asking = 0; draw(); } }),
          button(name + " now", () => { asking = 0; send("start", { plan: plan.id }); draw(); }, boot || s.mode === "restore" ? "flrisk" : "pri", still || !plan.ready)));
      return [...out, box];
    }

    function runPart(on, text) {
      const [kind, say] = s.alert || [], shown = say && !(s.plan && s.plan.kind === "refused" && s.plan.title === say);
      const head = { done: "Done", warning: "Not finished", refused: "Not done", error: "Something went wrong" }[kind];
      return [
        on && el("progress", { max: 1, "aria-label": text }), on && p(text),
        shown && el("div", { class: "flbox" }, el("h3", { text: head, class: { done: "flgood", warning: "flwarn" }[kind] || "flbad" }),
          ...say.split("\n").map((t) => p(t)), el("div", { class: "bar" }, button("OK", () => send("dismiss"), "", s.busy))),
        failed && p(failed, "flbad"),
      ];
    }

    function draw() {
      if (!s) return;
      const d = s.device, still = s.busy || s.picking, plan = s.plan;
      if (!d) known = false;
      else if (!known && s.phase === "ready" && !still) {   /* it cannot start: what helps is chosen already (nothing is written) */
        known = true;
        if (d.certain && (d.partial || !d.ok) && ours()) bundled();
      }
      if (asking && (!plan || plan.id !== asking || s.phase !== "ready")) asking = 0;
      part(unit, [d, s.phase === "connecting", s.multiple, s.found, s.midi, still, s.busy, s.sim], () => unitPart(d, still));
      flash.hidden = modes.hidden = job.hidden = !d;
      flash.classList.toggle("some", !!plan && plan.count > 0);
      s.map.forEach((r, i) => {
        const [name, color] = AREA[r] || [r, "#33333a"], m = s.marks[i] || "", c = cells[i], hex = (n) => "0x" + n.toString(16).toUpperCase().padStart(5, "0");
        const title = `${name}, ${hex(i * 4096)}-${hex(i * 4096 + 4095)}${m && ", " + MARK[m]}`;
        if (c.title === title) return;
        c.title = title; c.className = m; c.style.setProperty("--c", color);
      });
      map.setAttribute("aria-label", "The flash: " + s.regions.map(([r]) => (AREA[r] || [r])[0]).join(", ") + (plan && plan.count ? `. ${plan.count} of 256 sectors change` : ""));
      const hatch = !!plan && plan.count > 0;
      part(legend, [s.regions, hatch], () => [...s.regions.map(([r]) => {
        const [name, color] = AREA[r] || [r, "#33333a"];
        return el("span", {}, el("i", { style: "--c:" + color }), name);
      }), hatch && el("span", {}, el("i", { class: "hatch" }), "Will be erased and written"), el("span", { class: "dim", text: "One square: 4 KiB" })].filter(Boolean));
      part(modes, [s.mode, still], () => MODES.map(([k, t]) => el("button", { text: t, "aria-pressed": String(s.mode === k), disabled: still, onclick: choose(k) })));
      part(job, [s.phase, s.mode, s.files, s.keepBoot, s.last, plan, still, asking, s.recovery], () => jobPart(plan, still));
      const on = s.phase === "connecting" || s.phase === "working";
      const text = s.phase === "connecting" ? "Reading" : s.mode === "backup" ? "Saving the backup" : s.stage[3] === "active" ? "Checking what was written"
        : s.stage[2] === "active" ? "Writing. Do not unplug the unit, switch it off or close this app." : "Saving a backup first";
      part(run, [on, text, s.alert, failed, plan && plan.kind, s.busy], () => runPart(on, text));
      if (on) run.querySelector("progress").value = s.pct;
      const lines = s.log.join("\n");
      if (log.textContent !== lines) { log.textContent = lines; log.scrollTop = log.scrollHeight; }
    }

    host.append(root);
    /* it starts looking for a unit when its page is first seen */
    new IntersectionObserver((seen, o) => {
      if (!seen.some((e) => e.isIntersecting)) return;
      o.disconnect();
      const to = new window.__TAURI__.core.Channel();
      to.onmessage = (m) => { s = m; draw(); window.dispatchEvent(new CustomEvent("flstate", { detail: m })); };
      send("watch", { to });
    }).observe(host.closest(".panel") || root);
  };
})();
