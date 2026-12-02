// Ports Unlimited Cruise 1 SDK names and rebind overrides to Unlimited Cruise 2 through tools/uc1-uc2-match.mjs.
// A row is written only when the RIUPAF side is proven by the masked-bytes match (a UC1 address alone is never
// evidence): function names need a paired function, data rows need unanimous votes from paired functions.
//   node tools/port-uc1-rows.mjs [--write]
// Without --write it prints what it would add. With --write it appends to projects/opuc2/sdk_names.tsv and
// projects/opuc2/rebind_overrides.tsv (rows already present for an address are kept).
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { execFileSync } from 'node:child_process';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const write = process.argv.includes('--write');
const rd = f => fs.readFileSync(path.join(root, f), 'utf8');
execFileSync(process.execPath, [path.join(root, 'tools/uc1-uc2-match.mjs'), '--out', 'build/uc1_uc2_map.json'], { cwd: root, stdio: 'inherit' });
const M = JSON.parse(rd('build/uc1_uc2_map.json'));
const queryAll = addrs => {
  const out = execFileSync(process.execPath, [path.join(root, 'tools/uc1-uc2-match.mjs'), '--query', addrs.join(',')], { cwd: root, maxBuffer: 1 << 26 }).toString();
  return new Map(out.trim().split('\n').filter(Boolean).map(l => { const j = JSON.parse(l); return [j.from, j]; }));
};

// ---- SDK names --------------------------------------------------------------------------------------------
const uc2Names = new Map(); const uc2ByName = new Map();
for (const l of rd('projects/opuc2/MAP.txt').split('\n')) { const [a, n] = l.trim().split(/\s+/); if (!a || a.startsWith('#') || !n) continue; uc2Names.set(a, n); uc2ByName.set(n, a); }
const manual2 = new Set(rd('projects/opuc2/sdk_names.tsv').split('\n').filter(l => l && !l.startsWith('#')).map(l => l.split('\t')[0]));
const manualNames2 = new Set(rd('projects/opuc2/sdk_names.tsv').split('\n').filter(l => l && !l.startsWith('#')).map(l => l.split('\t')[1]));
const ins = (game, a) => null;
// Ghidra names of SDK functions (g_GX__SetChanMatColor) count when their RVL spelling is an MKWii symbol the
// runtime binds: the rebind tool matches on that spelling.
const norm = n => {
  n = n.replace(/^RVL::/, '');
  const m = n.match(/^(__)?([A-Za-z0-9]+)::(.*)$/); if (!m) return n;
  const [, pre = '', lib, rest] = m; const r = rest.split('::'); const last = r.pop(); const mid = r.join('');
  if (last.startsWith('__')) return '__' + lib + mid + last.slice(2);
  return pre + lib + mid + last;
};
const mkwNames = new Set(rd('projects/mkwii-reference/MAP.txt').split('\n').map(l => l.trim().split(/\s+/)[1]).filter(n => n && !n.startsWith('0x')).map(norm));
const nameRows = [];
const seenName = new Set();
for (const l of rd('projects/opuc1/MAP.txt').split('\n')) {
  let [a, n] = l.trim().split(/\s+/); if (!a || a.startsWith('#') || !n || n.startsWith('0x')) continue;
  if (n.startsWith('g_')) { n = norm(n.slice(2).replace(/__/g, '::').replace(/^::/, '__')); if (!mkwNames.has(n)) continue; }
  if (!/^[A-Za-z_][A-Za-z0-9_]*$/.test(n)) continue;
  const b = M.funcs[a]; if (!b) continue;
  if (manual2.has(b) || manualNames2.has(n)) continue;
  const cur = uc2Names.get(b);
  if (cur === n) continue;                       // already named the same
  if (cur && !cur.startsWith('g_') && !cur.startsWith('0x')) continue; // UC2 already has another SDK name: leave it
  if (uc2ByName.has(n) && uc2ByName.get(n) !== b) continue;        // the name sits elsewhere in UC2: ambiguous
  if (seenName.has(n)) continue; seenName.add(n);
  nameRows.push([b, n, a]);
}
const qn = queryAll(nameRows.map(r => r[2]));
const nameLines = nameRows.map(([b, n, a]) => `${b}\t${n}\tmasked-bytes match (tools/uc1-uc2-match.mjs, 2026-12-01): ${qn.get(a)?.why ?? 'paired'}; UC1 name from projects/opuc1/MAP.txt`);

// ---- rebind overrides ---------------------------------------------------------------------------------------
const have2 = new Set(rd('projects/opuc2/rebind_overrides.tsv').split('\n').filter(l => l && !l.startsWith('#')).map(l => l.split('\t')[0].toUpperCase()));
const rows1 = rd('projects/opuc1/rebind_overrides.tsv').split('\n').filter(l => l.trim() && !l.startsWith('#')).map(l => l.split('\t'));
const q1 = queryAll(rows1.filter(r => /^[0-9A-Fa-f]{8}$/.test(r[1].trim())).map(r => r[1].trim().toLowerCase()));
const ovLines = [], ovMissing = [];
for (const [mk, t, note] of rows1) {
  if (have2.has(mk.toUpperCase())) continue;
  const tt = t.trim();
  // unbound = the translated SDK code runs (or the MKWii symbol has no counterpart). Keeping it unbound in UC2 is
  // the safe default: name matching cannot then bind a wrong function.
  if (tt === 'unbound') { ovLines.push(`${mk}\tunbound\tkept unbound as in UC1 (same RVL SDK build; translated code runs): ${(note ?? '').slice(0, 120)}`); continue; }
  const j = q1.get(tt.toLowerCase());
  if (j?.to && (j.kind !== 'data' || j.sure)) ovLines.push(`${mk}\t${j.to.toUpperCase()}\t${j.kind} via masked-bytes match (tools/uc1-uc2-match.mjs 2026-12-01): ${j.why}. UC1 counterpart ${tt}: ${(note ?? '').slice(0, 120)}`);
  else ovMissing.push(`${mk}\t${tt}\t${j ? j.why : 'no query'}\t${(note ?? '').slice(0, 80)}`);
}
console.log(`names: ${nameLines.length} new rows; overrides: ${ovLines.length} new rows, ${ovMissing.length} not ported`);
for (const l of ovMissing) console.log('  not ported: ' + l);
if (write) {
  fs.appendFileSync(path.join(root, 'projects/opuc2/sdk_names.tsv'), nameLines.map(l => l + '\n').join(''));
  fs.appendFileSync(path.join(root, 'projects/opuc2/rebind_overrides.tsv'), ovLines.map(l => l + '\n').join(''));
}
