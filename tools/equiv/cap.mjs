// capture des entrées réelles d'une fonction en match : RAM complète + registres à l'entrée
import { bootMatch, addrOf } from './fcall.mjs';
import fs from 'fs';
const A = Object.fromEntries(process.argv.slice(2).map(a => a.split('=')));
const opts = { VIEW: +(A.view || 0), SURF: +(A.surf || 3) }; if (A.dbl === '1') { opts.MODE = 1; opts.TYPE = 1; }
const e = bootMatch(A.rom, opts);
const cpu = e.nes.cpu, emu0 = cpu.emulate.bind(cpu), c = e.addr('cfg'), cb = e.addr('cur_bank');
const target = addrOf(e, A.f), max = +(A.max || 300), out = [];
cpu.emulate = function () {
  const pc = cpu.REG_PC + 1;
  if (pc === target && out.length < max && (A.bank === undefined || cpu.mem[cb] === +A.bank)) out.push({ a: cpu.REG_ACC, x: cpu.REG_X, y: cpu.REG_Y, ram: Buffer.from(cpu.mem.slice(0, 0x800)).toString('base64'), wram: Buffer.from(cpu.mem.slice(0x6000, 0x8000)).toString('base64'), bank: cpu.mem[cb] });
  return emu0();
};
for (let f = 0; f < +(A.n || 30000) && out.length < max && e.peek('app_state') === 1; f++) { for (let i = 0; i < 4; i++) cpu.mem[c + 2 + i] = 2; e.run(1); }
fs.writeFileSync(A.out, JSON.stringify(out)); console.log(A.f, out.length, 'entrées capturées');
