// équilibrage de la précision : l'ordinateur niveau a contre niveau b, sur m
// matchs (surfaces alternées) : fautes directes, coups gagnants, frappes,
// fautes directes pour 100 frappes
import { bootMatch } from './fcall.mjs';
const A = Object.fromEntries(process.argv.slice(2).map(a => a.split('=')));
const a = +A.a, b = +A.b, M = +(A.m || 6), rom = A.rom || '../../build/royal_martinot.nes', FMT = +(A.fmt || 1);
let pts = [0, 0], err = [0, 0], win = [0, 0], hits = 0, nr = 0;
for (let k = 0; k < M; k++) {
  const e = bootMatch(rom, { FMT, SURF: k % 4, VIEW: 0 }); e.setRender(false);
  const c = e.addr('cfg'), cpu = e.nes.cpu;
  const la = k & 1 ? b : a, lb = k & 1 ? a : b;
  cpu.mem[c + 10] = la; cpu.mem[c + 11] = lb;
  e.poke('rand_seed', (k * 97 + 13) & 255); e.poke('rand_seed', (k * 31 + 7) & 255, 1);
  let prev = 0;
  for (let f = 0; f < 90000 && e.peek('app_state') === 1; f++) {
    for (let i = 0; i < 4; i++) cpu.mem[c + 2 + i] = 2;
    e.run(1);
    const ms = e.peek('ms');
    if (ms === 3 && prev !== 3) { hits += e.peek('rally_hits'); nr++; }
    prev = ms;
  }
  const ia = k & 1 ? 1 : 0;
  for (const [j, s] of [[0, ia], [1, 1 - ia]]) { pts[j] += e.peek('st_points', s); err[j] += e.peek('st_errors', s); win[j] += e.peek('st_winners', s); }
}
const T = pts[0] + pts[1];
console.log(`niv ${a}/${b} : points ${pts[0]}-${pts[1]}, fautes directes ${err[0]}/${err[1]} (${(100 * (err[0] + err[1]) / T).toFixed(1)} % des points), gagnants ${win[0]}/${win[1]}, frappes/échange ${(hits / Math.max(1, nr)).toFixed(2)}, fautes /100 frappes ${(100 * (err[0] + err[1]) / Math.max(1, hits)).toFixed(2)}`);
