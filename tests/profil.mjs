import fs from 'fs';
const ROM = process.argv[2], SURF = +(process.argv[3] ?? 0), TOP = +(process.argv[4] ?? 25);
const T = await import(process.env.BENCH_HEAD);
const { boot, toMenu, setOpts, MODE, scr, SS, app, AS, runUntil, allCpu } = T;
const dbg = fs.readFileSync(ROM.replace(/\.nes$/, '.dbg'), 'utf8').split('\n');
const segBank = {};
for (const l of dbg) if (l.startsWith('seg\t')) { const id = +l.match(/id=(\d+)/)[1], n = l.match(/name="([^"]+)"/)[1]; const m = n.match(/(\d+)$/); segBank[id] = /^(CODE|RODATA|STARTUP|DPCM|BOOT|LOWCODE|ONCE)$/.test(n) ? 'F' : (m ? m[1] : n); }
const byBank = {};
for (const l of dbg) if (l.startsWith('sym\t') && l.includes('type=lab')) { const v = l.match(/val=0x([0-9A-F]+)/); const sg = l.match(/seg=(\d+)/); if (!v || !sg) continue; const b = segBank[+sg[1]], a = parseInt(v[1], 16); if (a < 0x8000) continue; const nm = l.match(/name="([^"]+)"/)[1]; if (nm.startsWith('@') || /^L[0-9A-F]{4}$/.test(nm) || nm.startsWith('__')) continue; (byBank[b] ||= []).push([a, nm]); }
for (const l of fs.readFileSync(ROM.replace(/\.nes$/, '.lbl'), 'utf8').split('\n')) { const m = l.match(/^al ([0-9A-F]+) \.(\S+)/); if (m && parseInt(m[1], 16) >= 0xC000 && !m[2].startsWith('@') && !m[2].startsWith('__')) (byBank.F ||= []).push([parseInt(m[1], 16), m[2]]); }
for (const b in byBank) byBank[b].sort((x, y) => x[0] - y[0]);
const look = (b, pc) => { const L = byBank[b]; if (!L) return b + ':?'; let lo = 0, hi = L.length - 1, r = null; while (lo <= hi) { const m = (lo + hi) >> 1; if (L[m][0] <= pc) { r = L[m]; lo = m + 1; } else hi = m - 1; } return b + ':' + (r ? r[1] : '?'); };
const g = boot(); toMenu(g); setOpts(g, { MODE: MODE.P2, TYPE: 1, VIEW: 1, SURF, FMT: 3, REPLAY: 0 }); g.tap('START');
runUntil(g, () => scr(g) === SS.PRESENT, 120); g.run(40); g.tap('A');
runUntil(g, () => app(g) === AS.MATCH, 300); allCpu(g);
const cpu = g.nes.cpu, emu0 = cpu.emulate.bind(cpu), cb = g.addr('cur_bank'), wf = g.addr('wait_frame');
let cur = {}, on = false;
cpu.emulate = function () { const pc = cpu.REG_PC + 1; const c = emu0(); if (on) { const k = pc >= 0xC000 ? 'F' : String(cpu.mem[cb]); const key = k + ':' + pc; cur[key] = (cur[key] || 0) + c; } return c; };
const tot = {}, heavy = {}; let rf = 0, late = 0, nh = 0, n1 = 0;
for (let f = 0; f < 6000 && app(g) === AS.MATCH; f++) {
  cur = {}; on = g.peek('ms') === 2; const t0 = g.peek('ai_tick');
  g.run(1);
  if (g.peek('ms') !== 2 || !on) continue;
  rf++; const pc = cpu.REG_PC + 1; if (pc < wf || pc > wf + 16) late++;
  let w = 0, wt = 0; for (const k in cur) { w += cur[k]; if (k.startsWith('F:') && +k.slice(2) >= wf && +k.slice(2) <= wf + 16) wt += cur[k]; }
  for (const k in cur) tot[k] = (tot[k] || 0) + cur[k];
  if (((g.peek('ai_tick') - t0) & 255) === 1) { n1++; if (w - wt > 25000) { nh++; for (const k in cur) heavy[k] = (heavy[k] || 0) + cur[k]; } }
}
const agg = (o) => { const r = {}; for (const k in o) { const [b, pc] = k.split(':'); const n = look(b, +pc); r[n] = (r[n] || 0) + o[k]; } return r; };
const A = agg(tot), H = agg(heavy);
console.log(`frames ${rf} late ${late} (${(100 * late / rf).toFixed(2)} %), images lourdes ${nh}/${n1}`);
console.log('fonction'.padEnd(28), 'moy/image', 'image lourde', 'écart');
for (const [n, c] of Object.entries(A).sort((a, b) => b[1] - a[1]).slice(0, TOP)) console.log(n.padEnd(28), String((c / rf).toFixed(0)).padStart(8), String(((H[n] || 0) / Math.max(nh, 1)).toFixed(0)).padStart(10), String(((H[n] || 0) / Math.max(nh, 1) - c / rf).toFixed(0)).padStart(7));
process.exit(0);
