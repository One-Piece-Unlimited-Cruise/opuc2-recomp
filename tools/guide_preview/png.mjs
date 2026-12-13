// Minimal RGBA PNG writer and a contact-sheet composer (straight RGBA buffers).
import zlib from 'node:zlib';
const crcT = new Int32Array(256).map((_, n) => { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; return c; });
const crc = b => { let c = -1; for (const x of b) c = crcT[(c ^ x) & 255] ^ (c >>> 8); return (c ^ -1) >>> 0; };
const chunk = (t, d) => { const l = Buffer.alloc(4); l.writeUInt32BE(d.length); const td = Buffer.concat([Buffer.from(t), d]); const c = Buffer.alloc(4); c.writeUInt32BE(crc(td)); return Buffer.concat([l, td, c]); };
export function png(w, h, rgba) {
  const raw = Buffer.alloc((w * 4 + 1) * h);
  for (let y = 0; y < h; y++) { raw[y * (w * 4 + 1)] = 0; Buffer.from(rgba.buffer, rgba.byteOffset + y * w * 4, w * 4).copy(raw, y * (w * 4 + 1) + 1); }
  const ih = Buffer.alloc(13); ih.writeUInt32BE(w, 0); ih.writeUInt32BE(h, 4); ih[8] = 8; ih[9] = 6;
  return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', ih), chunk('IDAT', zlib.deflateSync(raw)), chunk('IEND', Buffer.alloc(0))]);
}
// Sheet: cells [{w,h,rgba}] placed in rows; background a dark checker so alpha shows; scale s (nearest).
export function sheet(rows, s = 2, pad = 6) {
  const rw = rows.map(r => r.reduce((a, c) => a + (c ? c.w * s : 40) + pad, pad)), W = Math.max(...rw);
  const rh = rows.map(r => Math.max(20, ...r.map(c => (c ? c.h * s : 20))) + pad), H = rh.reduce((a, b) => a + b, pad);
  const out = new Uint8Array(W * H * 4);
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) { const v = ((x >> 3) + (y >> 3)) & 1 ? 70 : 90, i = (y * W + x) * 4; out[i] = v; out[i + 1] = v; out[i + 2] = v + 20; out[i + 3] = 255; }
  let oy = pad;
  rows.forEach((r, ri) => { let ox = pad; for (const c of r) { if (c) { for (let y = 0; y < c.h * s; y++) for (let x = 0; x < c.w * s; x++) { const si = ((y / s | 0) * c.w + (x / s | 0)) * 4, di = ((oy + y) * W + ox + x) * 4, a = c.rgba[si + 3] / 255; for (let k = 0; k < 3; k++) out[di + k] = Math.round(c.rgba[si + k] * a + out[di + k] * (1 - a)); } ox += c.w * s + pad; } else ox += 40 + pad; } oy += rh[ri]; });
  return png(W, H, out);
}
