// équilibrage : l'ordinateur niveau a (joueur 0) contre niveau b (joueur 1), points gagnés, échanges
import { bootMatch } from './fcall.mjs';
const A = Object.fromEntries(process.argv.slice(2).map(a => a.split('=')));
const a = +A.a, b = +A.b, M = +(A.m || 6), rom = A.rom || '../../build/royal_martinot.nes';
let pts = [0, 0], wins = [0, 0], rally = 0, nr = 0, faults = [0, 0];
for (let k = 0; k < M; k++) {
  const e = bootMatch(rom, { FMT: 3, SURF: k % 4, VIEW: 0 }); e.setRender(false);
  const c = e.addr('cfg'), cpu = e.nes.cpu;
  // côté alterné : a joue tantôt joueur 0, tantôt joueur 1
  const la = k & 1 ? b : a, lb = k & 1 ? a : b;
  cpu.mem[c + 10] = la; cpu.mem[c + 11] = lb;
  e.poke('rand_seed', (k * 97 + 13) & 255); e.poke('rand_seed', (k * 31 + 7) & 255, 1);
  let prev = -1;
  for (let f = 0; f < 60000 && e.peek('app_state') === 1; f++) {
    for (let i = 0; i < 4; i++) cpu.mem[c + 2 + i] = 2;
    e.run(1);
    const rh = e.peek('rally_hits'); if (e.peek('ms') === 3 && prev !== -2) { rally += rh; nr++; prev = -2; } else if (e.peek('ms') === 2) prev = 0;
  }
  const sp = [e.peek('st_points', 0), e.peek('st_points', 1)], w = e.peek('sc_winner');
  const ia = k & 1 ? 1 : 0;           // index de « a »
  pts[0] += sp[ia]; pts[1] += sp[1 - ia]; wins[w === ia ? 0 : 1]++;
}
console.log(`niveau ${a} contre ${b} : matchs ${wins[0]}-${wins[1]}, points ${pts[0]}-${pts[1]} (${(100 * pts[0] / (pts[0] + pts[1])).toFixed(0)} % pour ${a}), échange moyen ${(rally / Math.max(1, nr)).toFixed(1)} frappes`);
