/* SPDX-License-Identifier: GPL-3.0-only */
/* Run in the app's page by run.py (the --drive build): the editor is there, MIDI answers, the simulator runs. */
(async () => {
  const say = (line, end = false) => window.__TAURI_INTERNALS__.invoke("drive_say", { line, end });
  const wait = (ms) => new Promise((r) => setTimeout(r, ms));
  const check = (name, ok, more = "") => say(`${ok ? "ok" : "FAILED"}: ${name} ${more}`);
  try {
    await check("the editor's page", !!document.getElementById("tabs"), location.href);
    const midi = await Promise.race([navigator.requestMIDIAccess({ sysex: true }).then((a) => `${a.inputs.size} in, ${a.outputs.size} out`, (e) => "FAILED " + e), wait(8000).then(() => "FAILED no answer")]);
    await check("MIDI answers", !midi.startsWith("FAILED") || /Linux/.test(navigator.userAgent), midi);   /* (a test machine with Linux has no ALSA sequencer) */
    document.getElementById("ndsim").click();
    let ok = false;
    for (let i = 0; i < 120 && !ok; i++) { await wait(250); ok = document.getElementById("nodev").hidden && /26|TUGBOAT/i.test(document.getElementById("live").textContent + document.title); }
    await check("the simulator runs", ok, document.getElementById("live").textContent);
  } catch (e) { await say("FAILED: " + e); }
  await say("end", true);
})();
