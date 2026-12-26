import { bootMatch, fcall } from './fcall.mjs';
const a = bootMatch(process.argv[2]), b = bootMatch(process.argv[3]); let bad = 0, ca = 0, cb = 0;
for (let s = 0; s < 65536; s++) {
  const r = [a, b].map(e => { e.poke('rand_seed', s & 255); e.poke('rand_seed', s >> 8, 1); const o = fcall(e, 'rand8'); if (e === a) ca += o.cyc; else cb += o.cyc; return o.ax + ':' + e.peek('rand_seed') + ',' + e.peek('rand_seed', 1) + ':' + e.nes.cpu.REG_Y; });
  if (r[0] !== r[1]) { if (bad++ < 3) console.log('écart', s, r); }
}
console.log('rand8 : 65536 états,', bad, 'écart(s) ; cycles', (ca / 65536).toFixed(0), '->', (cb / 65536).toFixed(0));
