const T = await import(process.env.BENCH_HEAD);
const { boot, toMenu, setOpts, MODE, scr, SS, app, AS, runUntil } = T;
const OUT = process.env.OUT, VIEW = +(process.env.VIEW || 0), DBL = +(process.env.DBL || 0);
const g = boot(true); toMenu(g); setOpts(g, { MODE: DBL ? MODE.TEAM : MODE.P1, TYPE: DBL, VIEW, FMT: 1, REPLAY: 0, SURF: 1 });
g.poke('plc_on', 1);
g.tap('START');
runUntil(g, () => scr(g) === SS.PRESENT, 120); g.run(40); g.tap('A');
runUntil(g, () => app(g) === AS.MATCH, 300);
g.cerSkip = true;
let shots = 0, seen = 0;
for (let f = 0; f < 20000 && shots < 4; f++) {
  const ms = g.peek('ms');
  if ((ms === 0 || ms === 1) && g.peek('sc_server') === 0) { if (f % 30 === 0) g.tap('A'); }
  g.run(1);
  if (g.peek('pm_t') && ms === 2 && g.peek('hitter') === 1) {
    seen++;
    if (seen % 25 === 12) { g.screenshot(`${OUT}_${shots}.png`); console.log('shot', shots, 'pm', g.peek('pm_x'), g.peek('pm_y'), 'pl', g.peekS16 ? g.peekS16('plx') >> 6 : '', g.peek('pm_t')); shots++; }
  }
}
console.log('seen', seen);
