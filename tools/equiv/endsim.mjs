// fins de point : l'ordinateur niveau a contre niveau b, sur m matchs. Chaque
// point gagné est classé : coup gagnant (balle non touchée), faute provoquée
// (le fautif a frappé en difficulté : plongeon, balle collée ou en extension,
// en course, balle reçue rapide) ou faute directe (bien placé) ; parmi les
// fautes directes, celles de la faute tirée au hasard de l'ordinateur
// (écart d'entrée >= 20). Frappes : sh_dx, pl_run, dive_t lus à l'entrée de
// shot_select (banque 13) ; vitesse reçue : sh_speed du coup précédent.
import { bootMatch } from './fcall.mjs';
const A = Object.fromEntries(process.argv.slice(2).map(a => a.split('=')));
const a = +A.a, b = +A.b, M = +(A.m || 6), rom = A.rom || '../../build/royal_martinot.nes', FMT = +(A.fmt || 1), FAST = +(A.fast || 60), BASE = (A.base || '35,27,15,8').split(',').map(Number);
const C = { win: 0, forced: 0, unf: 0, rnd: 0, other: 0 }, why = { plongeon: 0, colle: 0, extension: 0, course: 0, rapide: 0 }; let pts = 0, hits = 0, nr = 0;
for (let k = 0; k < M; k++) {
  const e = bootMatch(rom, { FMT, SURF: k % 4, VIEW: 0 }); e.setRender(false);
  const c = e.addr('cfg'), cpu = e.nes.cpu;
  const la = k & 1 ? b : a, lb = k & 1 ? a : b;
  cpu.mem[c + 10] = la; cpu.mem[c + 11] = lb;
  e.poke('rand_seed', (k * 97 + 13) & 255); e.poke('rand_seed', (k * 31 + 7) & 255, 1);
  const at = e.labels._shot_select, last = [null, null];
  const em = cpu.emulate.bind(cpu);
  cpu.emulate = function () {
    if (cpu.REG_PC + 1 === at && e.peek('cur_bank') === 13) {
      const p = e.peek('sh_p'); let d = e.peek('sh_dx') | (e.peek('sh_dx', 1) << 8); if (d > 32767) d -= 65536; d = Math.abs(d);
      last[p & 1] = { d, run: e.peek('pl_run', p) | 0, dive: e.peek('dive_t', p), sp: e.peek('sh_speed'), spr: e.peek('sh_spread') };
    }
    return em();
  };
  let prevE = [0, 0], prevW = [0, 0], prev = 0;
  for (let f = 0; f < 90000 && e.peek('app_state') === 1; f++) {
    for (let i = 0; i < 4; i++) cpu.mem[c + 2 + i] = 2;
    e.run(1);
    const ms = e.peek('ms'); if (ms === 3 && prev !== 3) { hits += e.peek('rally_hits'); nr++; } prev = ms;
    for (const t of [0, 1]) {
      const er = e.peek('st_errors', t), w = e.peek('st_winners', t);
      if (w > prevW[t]) C.win += w - prevW[t];
      if (er > prevE[t]) {
        const h = last[t];
        if (!h) C.other++;
        else if (h.spr >= BASE[(k & 1 ? t ^ 1 : t) ? b : a] + 15 && !h.dive) C.rnd++;   /* (écart de base du niveau + 20, style compris : faute tirée au hasard) */
        else if (h.dive || h.d > 14 || h.d < 3 || h.run > 43 || h.sp >= FAST) { C.forced++; why[h.dive ? 'plongeon' : h.d < 3 ? 'colle' : h.d > 14 ? 'extension' : h.run > 43 ? 'course' : 'rapide']++; }
        else C.unf++;
      }
      prevE[t] = er; prevW[t] = w;
    }
  }
  pts += e.peek('st_points', 0) + e.peek('st_points', 1);
}
const pc = (v) => (100 * v / pts).toFixed(0) + ' %';
console.log(`niv ${a}/${b} : ${pts} points ; gagnants ${pc(C.win)}, fautes provoquées ${pc(C.forced)}, fautes directes ${pc(C.unf + C.rnd)} (dont tirées au hasard ${pc(C.rnd)}), autres (service...) ${pc(pts - C.win - C.forced - C.unf - C.rnd)} ; frappes/échange ${(hits / Math.max(1, nr)).toFixed(2)}, fautes /100 frappes ${(100 * (C.forced + C.unf + C.rnd) / Math.max(1, hits)).toFixed(2)} ; causes des fautes provoquées ${JSON.stringify(why)}`);
