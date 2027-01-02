// appel direct d'une fonction de la ROM dans l'émulateur (sans PPU ni interruptions)
import { Emu } from '../../tests/emu.mjs';
import { O } from './lib.mjs';
export function bootMatch(rom, opts = {}, hook) {
  const e = new Emu(rom); if (hook) hook(e); e.run(40); e.tap('START',1,1,0); e.run(4); e.tap('START',1,1,0); e.run(40);
  e.cerSkip = true; e.pickSkip = true; e.tossSkip = true;
  for (let i=0;i<30&&e.peek('scr_state')!==0;i++) e.run(1); e.tap('START'); for (let k=0;k<60&&e.peek('scr_state')!==1;k++) e.run(1); e.run(10);
  for (const [k, v] of Object.entries({ FMT: 3, REPLAY: 0, ...opts })) e.poke('opt_val', v, O[k]);
  e.tap('START'); for (let k=0;k<900 && e.peek('app_state')!==1;k++){ e.run(1); if(k%20==0) e.tap('A'); }
  e.run(60);
  return e;
}
const SENT = 0xFFF0;   // adresse de retour sentinelle
export function addrOf(e, n) { const v = e.labels['_' + n] ?? e.labels[n]; if (v === undefined) throw new Error('symbole ' + n); return v; }
export function fcall(e, name, { a = 0, x = 0, args = [], bank } = {}) {
  const cpu = e.nes.cpu, m = cpu.mem;
  if (bank !== undefined) fcall(e, 'set_bank', { a: bank });
  // pile du C : octets poussés dans l'ordre (args : liste d'octets, premier poussé en premier)
  const spA = e.labels['sp'];
  let sp = m[spA] | (m[spA + 1] << 8);
  for (const b of args) { sp = (sp - 1) & 0xFFFF; cpu.write(sp, b & 255); }
  m[spA] = sp & 255; m[spA + 1] = sp >> 8;
  const ret = SENT - 1;
  cpu.push((ret >> 8) & 255); cpu.push(ret & 255);
  cpu.REG_ACC = a & 255; cpu.REG_X = x & 255;
  cpu.REG_PC = addrOf(e, name) - 1;
  let n = 0, cyc = 0;
  while (cpu.REG_PC + 1 !== SENT) { cyc += cpu.emulate(); if (++n > 2e6) throw new Error('boucle ' + name); }
  return { a: cpu.REG_ACC, x: cpu.REG_X, ax: cpu.REG_ACC | (cpu.REG_X << 8), cyc };
}
export const s16 = (e, n, o = 0) => { const v = e.peek(n, o) | (e.peek(n, o + 1) << 8); return v >= 0x8000 ? v - 0x10000 : v; };
export const w16 = (e, n, v, o = 0) => { e.poke(n, v & 255, o); e.poke(n, (v >> 8) & 255, o + 1); };
