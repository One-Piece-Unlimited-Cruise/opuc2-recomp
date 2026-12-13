// Contact sheet of the PC PlayGuide pictures in every game language: dumps the game pictures 0xA00498-0xA0049E of
// Menu/{En,Fr,De,It,Es}/PlayDispContent.aar (decoded with the Play app's readers), builds guide_preview.cpp with the
// runtime's fishing_guide_image.h and fishing_glyphs.inc (clang++ from PATH or $CXX), runs it and writes
// build/logs/guide_preview.png: one row per picture, per language the game picture then the PC one (2x).
// Run: node programs/Recomp/tools/guide_preview/preview.mjs
import fs from 'node:fs'; import path from 'node:path'; import { execFileSync } from 'node:child_process';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { sheet } from './png.mjs';
const here = path.dirname(fileURLToPath(import.meta.url)), recomp = path.resolve(here, '..', '..');
const web = path.resolve(recomp, '..', 'apps', 'shared', 'web'), files = path.join(recomp, 'data', 'extract', 'DATA', 'files');
const work = path.join(recomp, 'build', 'guide_preview'); fs.mkdirSync(work, { recursive: true });
const { parseAlar } = await import(pathToFileURL(path.join(web, 'formats/alar.js')));
const { inflateGclz } = await import(pathToFileURL(path.join(web, 'formats/gclz.js')));
const { parseAlig } = await import(pathToFileURL(path.join(web, 'formats/alig.js')));
const L = ['En', 'Fr', 'De', 'It', 'Es'], IDS = [0xa00498, 0xa00499, 0xa0049a, 0xa0049b, 0xa0049c, 0xa0049d, 0xa0049e];
const save = (p, w, h, rgba) => { const hd = Buffer.alloc(8); hd.writeUInt32LE(w, 0); hd.writeUInt32LE(h, 4); fs.writeFileSync(p, Buffer.concat([hd, Buffer.from(rgba)])); };
const load = p => { const b = fs.readFileSync(p); return { w: b.readUInt32LE(0), h: b.readUInt32LE(4), rgba: new Uint8Array(b.subarray(8)) }; };
const src = {};
for (const l of L) {
  const m = new Map(); for (const e of parseAlar(new Uint8Array(fs.readFileSync(path.join(files, `Menu/${l}/PlayDispContent.aar`)))).entries) m.set(e.fileId >>> 0, e);
  for (const id of IDS) { const a = parseAlig(inflateGclz(m.get(((0x42 << 24) | id) >>> 0).data)); src[l + id] = { w: a.width, h: a.height, rgba: a.rgba }; save(path.join(work, `${l.toLowerCase()}_${id.toString(16).toUpperCase().padStart(6, '0')}.rgba`), a.width, a.height, a.rgba); }
}
const exe = path.join(work, process.platform === 'win32' ? 'guide_preview.exe' : 'guide_preview');
execFileSync(process.env.CXX || 'clang++', ['-std=c++20', '-O1', '-I', path.join(recomp, 'runtime', 'src', 'hle', 'opuc'), path.join(here, 'guide_preview.cpp'), '-o', exe], { stdio: 'inherit' });
execFileSync(exe, [work], { stdio: 'inherit' });
const rows = IDS.map(id => L.flatMap(l => { const o = path.join(work, `out_${l.toLowerCase()}_${id.toString(16).toUpperCase().padStart(6, '0')}.rgba`); return [src[l + id], fs.existsSync(o) ? load(o) : null]; }));
const out = path.join(recomp, 'build', 'logs', 'guide_preview.png'); fs.writeFileSync(out, sheet(rows, 2)); console.log('wrote', out);
