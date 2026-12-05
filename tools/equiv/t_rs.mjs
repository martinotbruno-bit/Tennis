import { bootMatch, fcall } from './fcall.mjs';
const a = bootMatch(process.argv[2]), b = bootMatch(process.argv[3]); let bad = 0, n = 0;
for (let sp = 0; sp < 256; sp++) for (let s = 0; s < 64; s++) {
  const r = [a, b].map(e => { e.poke('rand_seed', (s * 97 + sp) & 255); e.poke('rand_seed', (s * 31 + 7) & 255, 1); const o = fcall(e, 'rnd_spread', { a: sp }); return o.ax + ':' + e.peek('rand_seed') + ',' + e.peek('rand_seed', 1); });
  n++; if (r[0] !== r[1]) { if (bad++ < 3) console.log('écart', sp, s, r); }
}
console.log('rnd_spread exhaustif :', n, 'cas,', bad, 'écart(s)');
