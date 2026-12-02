// Rewrites Unlimited Cruise 1 (ROUPAF) guest addresses in runtime sources to their Unlimited Cruise 2 (RIUPAF)
// counterparts found by tools/uc1-uc2-match.mjs. Only proven mappings are written: a function start of a paired
// function, an offset inside an equal-length pair, or a data address with unanimous / bracketed votes.
//   node tools/port-uc1-literals.mjs [--write] [--report build/uc1_literals.md] <file>...
// Literals: 0x80xxxxxx (any case, optional u/U suffix) and bare 8-digit 80xxxxxx tokens, in code and comments,
// inside the UC1 DOL + bss range 0x80004000..0x806909A8. Sites already carrying a /*mkw:*/ marker are skipped.
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { execFileSync } from 'node:child_process';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const argv = process.argv.slice(2);
const write = argv.includes('--write');
const ri = argv.indexOf('--report'); const report = ri >= 0 ? argv[ri + 1] : null;
const files = argv.filter((a, i) => !a.startsWith('--') && argv[i - 1] !== '--report');
const LO = 0x80004000, HI = 0x806909A8;
const re = /(?<![0-9A-Fa-fxX_])(0[xX])?(8[0-6][0-9A-Fa-f]{6})(?![0-9A-Fa-f])/g;
const found = new Set();
const texts = files.map(f => [f, fs.readFileSync(f, 'utf8')]);
for (const [, t] of texts) for (const m of t.matchAll(re)) { const v = parseInt(m[2], 16); if (v >= LO && v < HI) found.add(m[2].toLowerCase()); }
const out = execFileSync(process.execPath, [path.join(root, 'tools/uc1-uc2-match.mjs'), '--query', [...found].join(',')], { cwd: root, maxBuffer: 1 << 26 }).toString();
const q = new Map(out.trim().split('\n').filter(Boolean).map(l => { const j = JSON.parse(l); return [j.from, j]; }));
const ok = j => j && j.to && (j.kind === 'func' || j.kind === 'code' || j.sure);
const lines = ['# UC1 -> UC2 literal port', ''];
let total = 0, mapped = 0;
for (const [f, t] of texts) {
  const unresolved = new Map();
  const nt = t.replace(re, (all, px, hex, off) => {
    const v = parseInt(hex, 16); if (v < LO || v >= HI) return all;
    if (t.slice(off + all.length, off + all.length + 7) === ' /*mkw:') return all;
    total++;
    const j = q.get(hex.toLowerCase());
    if (!ok(j)) { unresolved.set(hex.toLowerCase(), j?.why ?? 'no answer'); return all; }
    mapped++;
    const lower = hex === hex.toLowerCase() && /[a-f]/.test(hex) ? true : hex === hex.toUpperCase() && /[A-F]/.test(hex) ? false : !/[A-F]/.test(t.slice(Math.max(0, off - 40), off));
    const to = lower ? j.to.toLowerCase() : j.to.toUpperCase();
    return (px ?? '') + to;
  });
  const rel = path.relative(root, f).split(path.sep).join('/');
  lines.push(`## ${rel}`, '', `unresolved: ${unresolved.size}`, '');
  for (const [h, why] of unresolved) lines.push(`- ${h}: ${why}`);
  lines.push('');
  console.log(`${rel}: ${unresolved.size} unresolved`);
  if (write && nt !== t) fs.writeFileSync(f, nt);
}
console.log(`literal sites: ${total}, mapped ${mapped}`);
if (report) fs.writeFileSync(path.resolve(root, report), lines.join('\n'));
