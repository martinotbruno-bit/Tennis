import { bootMatch, fcall, s16, w16 } from './fcall.mjs';
const a = bootMatch(process.argv[2]), b = bootMatch(process.argv[3]); let bad = 0, n = 0, ca = 0, cb = 0;
const spv = (e) => e.peek('sp') | (e.peek('sp', 1) << 8);
const test = (v, k) => { n++; const r = [a, b].map(e => { const s0 = spv(e); const o = fcall(e, 'mulfrac', { a: k, args: [v >> 8, v & 255] }); if (e === a) ca += o.cyc; else cb += o.cyc; return o.ax + ':' + (spv(e) - s0); }); if (r[0] !== r[1] && bad++ < 3) console.log('écart', v, k, r); };
for (const k of [0, 1, 6, 12, 128, 200, 246, 255]) for (let v = 0; v < 65536; v += 1) test(v, k);
let s = 12345; const R = () => (s = (s * 1103515245 + 12345) & 0x7fffffff) >> 8;
for (let i = 0; i < 100000; i++) test(R() & 65535, R() & 255);
console.log('mulfrac :', n, 'cas,', bad, 'écart(s) ; cycles', (ca / n).toFixed(0), '->', (cb / n).toFixed(0));
let bad2 = 0, c2a = 0, c2b = 0; const N2 = 60000;
for (let i = 0; i < N2; i++) {
  const vals = { bz: (R() % 4000) - 3000, bvz: (R() % 1200) - 1000, bvx: (R() % 1600) - 800, bvy: (R() % 1600) - 800, bx: R() % 20000, by: R() % 20000 };
  if (i % 7 == 0) vals.bvz = -(R() % 4) - 1; if (i % 11 == 0) vals.bz = -32768 + (R() % 50);
  const r = [a, b].map(e => { for (const [k, v] of Object.entries(vals)) w16(e, k, v); const o = fcall(e, 'bounce_fix', { bank: 20 }); if (e === a) c2a += o.cyc; else c2b += o.cyc; return s16(e, 'bx') + ',' + s16(e, 'by'); });
  if (r[0] !== r[1] && bad2++ < 3) console.log('écart bounce_fix', vals, r);
}
console.log('bounce_fix :', N2, 'cas,', bad2, 'écart(s) ; cycles', (c2a / N2).toFixed(0), '->', (c2b / N2).toFixed(0));
