// (3.47) point faible : wk=bh / fh / none déclare au joueur 0 un revers ou un coup droit faible ; part de ses frappes jouées en revers
import { bootMatch } from './fcall.mjs';
const A = Object.fromEntries(process.argv.slice(2).map(a => a.split('=')));
const M = +(A.m || 4), rom = A.rom || '../../build/royal_martinot.nes', wk = A.wk || 'none', lv = +(A.lv || 2);
let bh = 0, n = 0, pts = [0, 0];
for (let k = 0; k < M; k++) {
  const e = bootMatch(rom, { FMT: 3, SURF: k % 4, VIEW: 0 }); e.setRender(false);
  const c = e.addr('cfg'), cpu = e.nes.cpu;
  cpu.mem[c + 10] = lv; cpu.mem[c + 11] = lv;
  e.poke('rand_seed', (k * 97 + 13) & 255); e.poke('rand_seed', (k * 31 + 7) & 255, 1);
  let prh = 0;
  for (let f = 0; f < 60000 && e.peek('app_state') === 1; f++) {
    for (let i = 0; i < 4; i++) cpu.mem[c + 2 + i] = 2;
    if (wk === 'bh') { e.poke('wk_err', 0, 0); e.poke('wk_err', 8, 1); }
    if (wk === 'fh') { e.poke('wk_err', 8, 0); e.poke('wk_err', 0, 1); }
    e.run(1);
    const rh = e.peek('rally_hits');
    if (rh > prh && e.peek('hitter_p') === 0 && rh >= 2) { n++; if (e.peek('hit_hard', 0) & 2) bh++; }
    prh = rh;
  }
  pts[0] += e.peek('st_points', 0); pts[1] += e.peek('st_points', 1);
}
console.log(`wk=${wk} niveau ${lv} : frappes du joueur 0 en revers ${(100 * bh / n).toFixed(1)} % (${n}), points joueur 0 ${(100 * pts[0] / (pts[0] + pts[1])).toFixed(1)} %`);
