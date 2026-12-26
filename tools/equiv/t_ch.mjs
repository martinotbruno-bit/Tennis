import { bootMatch, fcall, w16 } from './fcall.mjs';
const a = bootMatch(process.argv[2]), b = bootMatch(process.argv[3]); let bad = 0, n = +(process.argv[4] || 20000);
let seed = 7; const rnd = (k) => { seed = (seed * 1103515245 + 12345) & 0x7fffffff; return seed % k; };
for (let i = 0; i < n; i++) {
  const p = rnd(4), v = { ms: rnd(5) ? 2 : rnd(6), b_live: rnd(8) ? 1 : 0, hitter: rnd(2), bounces: rnd(4), sc_swap: rnd(2), b_serve: rnd(4) ? 0 : 1,
    bx: rnd(16000) - 1000, by: rnd(17000) - 1000, bz: rnd(5000) - 300, plx: 0, ply: 0, ctrl: rnd(3), level: rnd(3) };
  v.plx = v.bx + (rnd(70) - 35) * 64 + rnd(64); v.ply = v.by + (rnd(50) - 25) * 64 + rnd(64); if (rnd(3)) { v.ms = 2; v.b_live = 1; v.hitter = (p & 1) ^ 1; }
  const r = [a, b].map(e => { e.poke('ms', v.ms); e.poke('b_live', v.b_live); e.poke('hitter', v.hitter); e.poke('bounces', v.bounces); e.poke('sc_swap', v.sc_swap); e.poke('b_serve', v.b_serve);
    w16(e, 'bx', v.bx); w16(e, 'by', v.by); w16(e, 'bz', v.bz); w16(e, 'plx', v.plx, p * 2); w16(e, 'ply', v.ply, p * 2); e.poke('cfg', v.ctrl, 2 + p); e.poke('cfg', v.level, 10 + p);
    return fcall(e, 'can_hit', { a: p }).ax; });
  if (r[0] !== r[1]) { if (bad++ < 6) console.log('écart', p, JSON.stringify(v), r, 'dy', (v.by >> 6) - (v.ply >> 6), 'dx', (v.bx >> 6) - (v.plx >> 6)); }
}
console.log('can_hit aléatoire :', n, 'cas,', bad, 'écart(s)');
