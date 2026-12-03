import { boot, startWith, allCpu, runUntil, app, AS, scr, SS } from './probe_lib.tmp.mjs';
const pairs = [[0, 2], [6, 8], [1, 3], [17, 19], [10, 12]];
let tot = { sc: 0, pen: 0, pts: 0 };
for (const [a, b] of pairs) {
  const e = boot(); startWith(e, { FMT: 0, REPLAY: 0, SURF: 2, P1: a, P2: b }); allCpu(e);
  let sc = 0, prev = 0, pts = 0, pm = 0;
  for (let f = 0; f < 60 * 60 * 20 && app(e) === AS.MATCH; f++) {
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 13 ? 1 : 0);
    e.run(1);
    const t = e.peek('ang_t'); if (t && !prev) sc++; prev = t;
    const ms = e.peek('ms'); if (ms === 3 && pm !== 3) pts++; pm = ms;
  }
  const pen = e.peek('st_sanc', 0) + e.peek('st_sanc', 1);
  console.log(`${a}/${b} : ${sc} colères, ${pen} sanctions, ${pts} points`);
  tot.sc += sc; tot.pen += pen; tot.pts += pts;
}
console.log('total', JSON.stringify(tot));
