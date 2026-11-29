import { bootMatch, fcall, s16, w16 } from './fcall.mjs';
const REF = process.argv[2], NEW = process.argv[3], N = +(process.argv[4] || 3000);
const a = bootMatch(REF), b = bootMatch(NEW);
let seed = 12345; const rnd = (n) => { seed = (seed * 1103515245 + 12345) & 0x7fffffff; return seed % n; };
let bad = 0, ca = 0, cb = 0;
const outs = ['bvx', 'bvy', 'bvz'], outs8 = ['bgrav', 'bounces', 'b_live', 'b_netcord'];
for (let i = 0; i < N; i++) {
  const bx = (20 + rnd(216)) * 64 + rnd(64), by = (30 + rnd(200)) * 64 + rnd(64), bz = rnd(i % 5 ? 90 : 300) * 64 + rnd(64);
  const tx = 20 + rnd(220) - (i % 7 === 0 ? 40 : 0), ty = 20 + rnd(220) - (i % 11 === 0 ? 30 : 0), T = 1 + rnd(i % 3 ? 90 : 250), g = rnd(i % 4 ? 16 : 256);
  const res = [];
  for (const e of [a, b]) {
    w16(e, 'bx', bx); w16(e, 'by', by); w16(e, 'bz', bz); e.poke('bounces', 7); e.poke('b_live', 0); e.poke('b_netcord', 1);
    const r = fcall(e, 'launch', { a: g, args: [(tx >> 8) & 255, tx & 255, (ty >> 8) & 255, ty & 255, T] });
    if (e === a) ca += r.cyc; else cb += r.cyc;
    res.push(JSON.stringify([...outs.map(n => s16(e, n)), ...outs8.map(n => e.peek(n)), s16(e, 'land_x'), s16(e, 'land_y'), e.peek('sp'), e.peek('sp', 1)]));
  }
  if (res[0] !== res[1]) { if (bad < 5) console.log('ÉCART', { bx, by, bz, tx, ty, T, g }, res[0], res[1]); bad++; }
}
console.log(`launch : ${N} appels, ${bad} écart(s) ; cycles moyens ${(ca / N).toFixed(0)} -> ${(cb / N).toFixed(0)}`);
