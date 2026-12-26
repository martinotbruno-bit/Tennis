import crypto from 'crypto';
const ROM = process.argv[2];
const T = await import(process.env.BENCH_HEAD);
const { boot, toMenu, setOpts, MODE, scr, SS, app, AS, runUntil, allCpu } = T;
const res = [];
for (const [name, o] of [['simple terre', { MODE: MODE.P1, SURF: 0, VIEW: 0 }], ['double persp terre', { MODE: MODE.P2, TYPE: 1, VIEW: 1, SURF: 0 }], ['double persp moquette', { MODE: MODE.P2, TYPE: 1, VIEW: 1, SURF: 3 }], ['simple glace', { MODE: MODE.P1, SURF: 5, VIEW: 1 }], ['simple expert gazon', { MODE: MODE.P1, SURF: 1, VIEW: 0, LEVEL: 3 }], ['double expert dur', { MODE: MODE.P2, TYPE: 1, VIEW: 1, SURF: 2, LEVEL: 2 }]]) {
  const g = boot(); toMenu(g); setOpts(g, { ...o, FMT: 3, REPLAY: 0 }); g.tap('START');
  runUntil(g, () => scr(g) === SS.PRESENT, 120); g.run(40); g.tap('A');
  runUntil(g, () => app(g) === AS.MATCH, 300); allCpu(g);
  const h = crypto.createHash('sha1'); let n = 0;
  const cpu = g.nes.cpu, emu0 = cpu.emulate.bind(cpu), mt = g.addr('match_tick'), cb = g.addr('cur_bank');
  const snap = () => {
    const st = []; for (const s of ['plx', 'ply']) for (let i = 0; i < 8; i++) st.push(g.peek(s, i));
    for (const s of ['bx', 'by', 'bz']) { st.push(g.peek(s, 0), g.peek(s, 1)); }
    st.push(g.peek('sc_points', 0), g.peek('sc_points', 1), g.peek('sc_games', 0), g.peek('sc_games', 1), g.peek('rally_hits'), g.peek('ms'), g.peek('ai_tick'));

    h.update(Buffer.from(st)); n++;
  };
  cpu.emulate = function () { if (cpu.REG_PC + 1 === mt && cpu.mem[cb] === 0 && n < 7000) snap(); return emu0(); };
  while (n < 7000 && app(g) === AS.MATCH) g.run(1);
  cpu.emulate = emu0;
  res.push(`${name}: ${h.digest('hex').slice(0, 16)} (${n} trames logiques, jeux ${g.peek('sc_games', 0)}-${g.peek('sc_games', 1)})`);
}
console.log(res.join('\n'));
process.exit(0);
