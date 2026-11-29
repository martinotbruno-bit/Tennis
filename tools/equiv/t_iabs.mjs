import { bootMatch, fcall } from './fcall.mjs';
const a = bootMatch(process.argv[2]), b = bootMatch(process.argv[3]); let bad = 0, ca = 0, cb = 0;
for (let v = 0; v < 65536; v++) { const r = [a, b].map(e => { const o = fcall(e, 'iabs', { a: v & 255, x: v >> 8 }); if (e === a) ca += o.cyc; else cb += o.cyc; return o.ax; }); if (r[0] !== r[1]) { if (bad++ < 3) console.log('écart', v, r); } }
console.log('iabs : 65536 valeurs,', bad, 'écart(s) ; cycles', (ca / 65536).toFixed(0), '->', (cb / 65536).toFixed(0));
