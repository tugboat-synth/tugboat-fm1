// SPDX-License-Identifier: GPL-3.0-only
// The manual's generated pages: menus, synths, effects, sounds, MIDI, keyboards and what's new, from the firmware's own
// tables (web/editor.html, where tools/gen_menu_map.py and tools/gen_brand.py put them), docs/ and CHANGELOG.md, with pictures of
// the FM-1's real screens (screens.c). Runs before every build (package.json).
//   node generate.mjs [--check]     --check: only whether words.json explains every page, knob and synth; no npm packages needed
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import zlib from 'node:zlib';

const HERE = path.dirname(fileURLToPath(import.meta.url)), ROOT = path.join(HERE, '../..');
const DOCS = path.join(HERE, 'src/content/docs'), PUBLIC = path.join(HERE, 'public'), BASE = '/tugboat-fm1/manual';
const read = (f) => fs.readFileSync(path.join(ROOT, f), 'utf8');
const html = read('web/editor.html');
const REPO = 'https://github.com/tugboat-synth/tugboat-fm1/blob/main/';

/** the value of `NAME = ...` in the editor: our own file, data only */
function data(name) {
  const m = html.match(new RegExp(`(?:const|,) ${name} = `));
  if (!m) throw new Error(`web/editor.html has no ${name}`);
  const from = m.index + m[0].length;
  for (let i = from, depth = 0, quote = ''; i < html.length; i++) {
    const c = html[i];
    if (quote) { if (c === '\\') i++; else if (c === quote) quote = ''; continue; }
    if ('"\'`'.includes(c)) quote = c;
    else if ('[{('.includes(c)) depth++;
    else if (']})'.includes(c) && !--depth) return Function(`"use strict"; return (${html.slice(from, i + 1)})`)();
  }
  throw new Error(`${name}: no end`);
}

const words = JSON.parse(read('web/manual/words.json'));
const TREE = data('MENUTREE'), ENGS = data('ENGS'), ENG_ID = data('ENG_ID'), KINDS = data('KINDS');
/* the synths no FM-1 can get any more: not in the manual, not counted */
for (const id of data('SET_GONE')) { delete TREE.synths[id]; delete KINDS[ENG_ID.indexOf(id)]; }
const RK = data('RK_ENG'), FX_NICE = data('FX_NICE'), FX_SAY = data('FX_SAY'), FX_KINDS = data('FX_KINDS'), FX_MODS = data('FX_MODS');
const KIND_NAMES = JSON.parse(html.match(/sndKinds: (\[[^\]]*\])/)[1]);
const GROUP = { rkgAnalog: 'Analog', rkgKeys: 'Keys and organs', rkgFm: 'FM and digital', rkgWaves: 'Wavetables', rkgReal: 'Real and sampled' };
const FXGROUP = { rkgDist: 'Distortion', rkgDyn: 'Dynamics', rkgMod: 'Modulation', rkgFilt: 'Filter and EQ', rkgPitch: 'Pitch', rkgDly: 'Delay', rkgRev: 'Reverb', rkgSpec: 'Character' };

/* ---- what words.json must have ---- */
const wrong = [], seen = new Set();
for (const [button, , , , pages] of TREE.menus)
  for (const [title, , knobs] of pages) {
    const key = `${button}/${title}`, w = words.pages[key];
    seen.add(key);
    if (!w) { wrong.push(`no page "${key}"`); continue; }
    for (const [k] of knobs) if (!w[1][k] && !w[1]['*']) wrong.push(`"${key}" has no knob ${k}`);
    if (!w[1]['*']) for (const k of Object.keys(w[1])) if (!knobs.some((x) => x[0] === k)) wrong.push(`"${key}": the FM-1 has no knob ${k} there`);
  }
for (const key of Object.keys(words.pages)) if (!seen.has(key)) wrong.push(`"${key}" is not on the FM-1 any more`);
const about = Object.fromEntries(RK.flatMap((g) => g.slice(1).map((e) => [e[0], e[1]])));
for (const id of Object.keys(TREE.synths)) if (!about[id] && !words.synths[id]) wrong.push(`synth ${id} has no description (words.json, synths)`);
/* what a synth's or an effect's knob does: its own words, else the ones for every knob of that name */
const knobSay = (id, k) => words.knobs[`${id}/${k}`] || words.knobs[k];
const used = new Set();
for (const [id, s] of Object.entries(TREE.synths)) for (const [, list] of s[1]) for (const [k] of list) { if (!knobSay(id, k)) wrong.push(`synth ${id}, knob ${k}: no words (words.json, knobs)`); used.add(`${id}/${k}`).add(k); }
for (const k of Object.keys(words.knobs)) if (!used.has(k)) wrong.push(`knobs, ${k}: no synth has it`);
const fxNames = new Set(TREE.effects.flatMap(([, list]) => list.map((k) => k[0])));
for (const k of fxNames) if (!words.fxKnobs[k]) wrong.push(`effect knob ${k}: no words (words.json, fxKnobs)`);
for (const k of Object.keys(words.fxKnobs)) if (!fxNames.has(k)) wrong.push(`fxKnobs, ${k}: no effect has it`);
/* the counts and the sets as the website and the README say them */
{
  const nice = (n, what) => `${n} ${what}`, site = read('web/site/index.html'), readme = read('README.md');
  const synths = nice(Object.keys(TREE.synths).length, 'synths'), sounds = nice(Object.values(KINDS).reduce((n, l) => n + Object.keys(l).length, 0), 'sounds');
  const effects = nice(FX_NICE.length - 1 + FX_MODS.length, 'effects');
  for (const [file, text] of [['web/site/index.html', site], ['README.md', readme]])
    for (const n of [synths, sounds, effects]) for (const m of text.matchAll(new RegExp(`\\b\\d+ ${n.split(' ')[1]}\\b`, 'g'))) if (m[0] !== n) wrong.push(`${file} says ${m[0]}: ${n}`);
  for (const m of html.matchAll(/\{ id: "\w+", name: "([^"]+)", say: "([^"]+)", face/g)) if (!site.includes(`<b>${m[1]}</b><span>${m[2]}</span>`)) wrong.push(`web/site/index.html has no set ${m[1]} as the editor describes it`);
}
if (wrong.length) { console.error(`web/manual/words.json is out of step with the firmware:\n  ${wrong.join('\n  ')}`); process.exit(1); }
if (process.argv.includes('--check')) { console.log(`manual: words.json explains all ${seen.size} pages and ${Object.keys(TREE.synths).length} synths`); process.exit(0); }

/* ---- the FM-1's screens, as PNG ---- */
const crc = (b) => { let c = ~0; for (const x of b) { c ^= x; for (let k = 0; k < 8; k++) c = (c >>> 1) ^ (c & 1 ? 0xEDB88320 : 0); } return ~c >>> 0; };
function png(ppm) {
  const px = ppm.subarray(ppm.length - 240 * 240 * 3), rows = Buffer.alloc(240 * 721);
  for (let y = 0; y < 240; y++) px.copy(rows, y * 721 + 1, y * 720, y * 720 + 720);
  const chunk = (type, body) => {
    const b = Buffer.concat([Buffer.from(type), body]), out = Buffer.alloc(b.length + 8);
    out.writeUInt32BE(body.length, 0); b.copy(out, 4); out.writeUInt32BE(crc(b), b.length + 4);
    return out;
  };
  const head = Buffer.alloc(13); head.writeUInt32BE(240, 0); head.writeUInt32BE(240, 4); head.set([8, 2, 0, 0, 0], 8);
  return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', head), chunk('IDAT', zlib.deflateSync(rows, { level: 9 })), chunk('IEND', Buffer.alloc(0))]);
}
fs.rmSync(PUBLIC, { recursive: true, force: true });
fs.mkdirSync(path.join(PUBLIC, 'screens'), { recursive: true });
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'manual-'));
try {
  const cc = (process.env.CC || 'cc').split(' '), exe = path.join(tmp, 'screens');
  execFileSync(cc[0], [...cc.slice(1), '-O1', '-w', '-DTUGBOAT_SYNTH=1', '-Ibuild/gen', '-Ifirmware/src', '-Ifirmware/hal', '-o', exe, 'web/manual/screens.c', '-lm'], { cwd: ROOT, stdio: 'inherit' });
  execFileSync(exe, [tmp], { stdio: ['ignore', 'ignore', 'inherit'], timeout: 120000 });
  for (const f of fs.readdirSync(tmp)) if (f.endsWith('.ppm')) fs.writeFileSync(path.join(PUBLIC, 'screens', f.replace('.ppm', '.png')), png(fs.readFileSync(path.join(tmp, f))));
} finally { fs.rmSync(tmp, { recursive: true, force: true }); }
fs.copyFileSync(path.join(ROOT, 'assets/brand/icon.svg'), path.join(PUBLIC, 'icon.svg'));
/* the logo on a white page: the gap round its sea is cut out of the boat, so that the page shows there, not black */
const mark = fs.readFileSync(path.join(ROOT, 'assets/brand/mark.svg'), 'utf8'), gap = mark.match(/<path class="gap" d="([^"]*)"[^>]*\/>/);
if (!gap || !mark.includes('<g class="boat">')) throw new Error('mark.svg has no boat or no gap round its sea');
const onWhite = mark.replace(gap[0], '').replace('<g class="boat">',
  `<mask id="sea-gap" maskUnits="userSpaceOnUse" x="0" y="0" width="240" height="240"><path d="M0 0H240V240H0Z" fill="#fff"/><path d="${gap[1]}" fill="#000"/></mask>\n  <g class="boat" mask="url(#sea-gap)">`);
fs.mkdirSync(path.join(HERE, 'src/assets'), { recursive: true });
fs.writeFileSync(path.join(HERE, 'src/assets/mark-light.svg'), onWhite);

/* ---- the pages ---- */
const esc = (s) => String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
const slug = (s) => s.replace(/[ +/]/g, '-').replace(/[A-Z]/g, (c) => c.toLowerCase());
const screen = (name, alt) => {
  if (!fs.existsSync(path.join(PUBLIC, 'screens', `${name}.png`))) throw new Error(`no picture ${name}`);
  return `<img class="screen" src="${BASE}/screens/${name}.png" width="240" height="240" loading="lazy" alt="${esc(alt)}">`;
};
const icon = (layers) => `<svg class="ico" viewBox="0 0 12 12" aria-hidden="true">${layers.map((d, i) => (d ? `<path opacity="${[.35, .65, 1][i] ?? 1}" d="${d}"/>` : '')).join('')}</svg>`;
const range = (v) => (Array.isArray(v[0]) ? (v[0].length > 1 ? (v[0].length > 16 ? `${v[0].slice(0, 12).join(', ')} … ${v[0].at(-1)}` : v[0].join(', ')) : '') : v[0] === v[1] || (v[0] === '0 %' && v[1] === '100 %') ? '' : `${v[0]} to ${v[1]}`);      /* (0 to 100 % goes without saying) */
const knobs = (list, w = {}) => (list.length ? `<dl>${list.map(([n, ...v]) => `<dt>${esc(n)}</dt><dd>${esc(w[n] || w['*'] || '')}${range(v) ? `<small>${esc(range(v))}</small>` : ''}</dd>`).join('')}</dl>` : '');
const page = (name, title, description, body, source) => fs.writeFileSync(path.join(DOCS, `${name}.md`),
  `---\ntitle: ${JSON.stringify(title)}\ndescription: ${JSON.stringify(description)}\neditUrl: ${JSON.stringify(REPO.replace('/blob/', '/edit/') + source)}\n---\n\n${body}\n`);

/* menus */
page('menus', 'Every menu page', 'All pages of the FM-1 with Tugboat, and what each knob does.',
  `Tap a button for its first page. Tap again or turn **SELECT** for the next. Or hold the button and press the white key given here.\n\nThe pictures are the FM-1's own screens.\n\n` +
  TREE.menus.map(([button, text, hint, keys, pages]) => `## ${button}\n\n${text}${hint ? ` ${hint}` : ''}\n` +
    (keys.length ? `\nHeld, the white keys also do: ${keys.map(([k, n]) => `${k} ${n}`).join(', ')}.\n` : '') +
    pages.map(([title, key, list, alg]) => {
      if (title === 'FILTER') list = TREE.synths.HYBRID[2];     /* (by the synth; the picture's) */
      const [say, w] = words.pages[`${button}/${title}`], pic = `${slug(button)}_${slug(title)}`;
      return `\n### ${title === button ? `${title} (first page)` : title}\n\n<div class="with-screen">${screen(pic, `The ${title} page`)}<div><p>${esc(say)}${key ? ` <b>${button} + white key ${key}</b>` : ''}</p>${knobs(list, w)}` +
        `${alg.length && button === 'FX' && !/^FX [1-4]$/.test(title) ? `<p>ALGORITHM: ${esc(alg.join(', '))}</p>` : ''}</div></div>\n`;
    }).join('')).join('\n'), 'web/manual/words.json');

/* sounds of every synth: {engine name: [[sound, kind]]} */
const sounds = {};
for (const [e, list] of Object.entries(KINDS)) sounds[ENG_ID[e]] = Object.entries(list);

/* synths */
const groups = RK.map((g) => [GROUP[g[0]] || g[0], g.slice(1).map((e) => e[0])]), placed = new Set(groups.flatMap((g) => g[1]));
const rest = Object.keys(TREE.synths).filter((id) => !placed.has(id));
if (rest.length) groups.push(['More', rest]);
page('synths', 'Synths', 'Every synth in Tugboat, its knobs and its sounds.',
  `Turn **ALGORITHM** to pick a synth and **PRESETS** for its sounds. The four knobs on HOME are the ones the synth needs most. **EDIT** has all of them.\n\nNot every synth fits on the FM-1 at once. The [editor](../editor/) adds and removes them.\n` +
  groups.map(([g, ids]) => `\n## ${g}\n` + ids.filter((id) => TREE.synths[id]).map((id) => {
    const [home, edit] = TREE.synths[id];
    return `\n### ${ENGS[id][0]}\n\n<div class="with-screen">${screen(`synth_${slug(id)}`, ENGS[id][0])}<div><p>${icon(ENGS[id][1])}<b>${id}</b> on the FM-1: ${esc(about[id] || words.synths[id])}.</p>` +
      `<dl class="knobs">${home.map(([n, k]) => `<dt>${esc(n)}</dt><dd>${esc(k.join(', '))}</dd>`).join('')}</dl></div></div>\n\n` +
      `<details><summary>All its settings (EDIT)</summary>\n\n${edit.map(([n, list]) => `**${n}**\n\n<dl class="knobs">${list.map(([k, ...v]) => `<dt>${esc(k)}</dt><dd>${esc(knobSay(id, k))}${range(v) ? ` <small>${esc(range(v))}</small>` : ''}</dd>`).join('')}</dl>\n`).join('\n')}\n</details>\n\n` +
      (sounds[id]?.length ? `<ul class="chips">${sounds[id].map(([n]) => `<li>${esc(n)}</li>`).join('')}</ul>\n` : '');
  }).join('')).join(''), 'web/manual/words.json');

/* effects */
const FT = TREE.menus.find((m) => m[0] === 'FX')[4].find((p) => p[0] === 'FX 1')[3];
const fx = FX_NICE.map((n, i) => ({ id: FT[i], name: n, say: FX_SAY[i][1], group: FX_KINDS.find((g) => g.slice(1).includes(i))?.[0] }))
  .slice(1).concat(FX_MODS.map((m) => ({ id: m[0], name: m[1], say: m[2], group: m[4] })));
const fxKnobs = Object.fromEntries(TREE.effects);
page('effect-list', 'Effect list', 'Every effect in Tugboat and its knobs.',
  `Every sound has four effects. On **FX 1** to **FX 4**, turn **ALGORITHM** to pick one. How to wire them: [Effects](../effects/).\n` +
  Object.entries(FXGROUP).map(([g, name]) => `\n## ${name}\n\n| Effect | On the FM-1 | What it does | Knobs |\n| --- | --- | --- | --- |\n` +
    fx.filter((e) => e.group === g).map((e) => `| ${e.name} | ${e.id} | ${e.say} | ${(fxKnobs[e.id] || []).map((k) => k[0]).join(', ')} |`).join('\n') + '\n').join('') +
  `\n## What the knobs do\n\n<dl class="knobs">${[...fxNames].sort().map((k) => `<dt>${esc(k)}</dt><dd>${esc(words.fxKnobs[k])}</dd>`).join('')}</dl>\n`, 'web/manual/words.json');

/* sounds */
const by = KIND_NAMES.slice(0, 10).map(() => []);
for (const [id, list] of Object.entries(sounds)) for (const [n, k] of list) by[k].push([n, id]);
const total = by.reduce((n, l) => n + l.length, 0);
page('sound-list', 'Sound list', 'Every factory sound, by kind.',
  `${total} sounds. The small name is the synth, as the FM-1 shows it. How to find them: [Sounds](../sounds/).\n` +
  by.map((list, k) => (list.length ? `\n## ${KIND_NAMES[k]}\n\n<ul class="chips">${list.map(([n, id]) => `<li>${esc(n)} <small>${id}</small></li>`).join('')}</ul>\n` : '')).join(''), 'web/editor.html');

/* docs/ as pages: without their heading, their links to other files of the repository absolute */
const doc = (file) => read(file).replace(/^# .*\n+/, '').replace(/\]\((?!https?:|#)([^)#]+)(#[^)]*)?\)/g, (m, f, h = '') =>
  (f === 'midi.md' ? `](../midi/${h})` : f === 'guide.md' ? '](../)' : `](${REPO}${path.posix.join(path.posix.dirname(file), f)}${h})`));
page('midi', 'MIDI list', 'Every MIDI message Tugboat answers to and sends.', doc('docs/midi.md'), 'docs/midi.md');
page('keyboards', 'Keyboards and pads', 'Play the FM-1 from a MIDI keyboard with pads.', doc('docs/controllers.md'), 'docs/controllers.md');
const log = read('CHANGELOG.md'), at = log.indexOf('\n## ') + 1, to = log.indexOf('\n## ', at);
page('whats-new', "What's new", 'The changes in this version of Tugboat.',
  `${log.slice(at, to).trim().replaceAll('](docs/controllers.md)', '](../keyboards/)').replaceAll('](docs/', `](${REPO}docs/`).replaceAll('[docs/controllers.md]', '[Keyboards and pads]')}\n\nOlder versions: [changelog](${REPO}CHANGELOG.md).`, 'CHANGELOG.md');
console.log(`manual: ${seen.size} menu pages, ${Object.keys(TREE.synths).length} synths, ${fx.length} effects, ${total} sounds, ${fs.readdirSync(path.join(PUBLIC, 'screens')).length} screens`);
