import { bootMatch } from './fcall.mjs';
const A = Object.fromEntries(process.argv.slice(2).map(a => a.split('=')));
const TS = A.t.split(',').map(Number), TM = Math.max(...TS);
function run(rom) {
  /* pin=1 : graine du hasard fixée hors du match (le hasard des menus suit le
     nombre de trames, qui change avec la vitesse du code : 3.44, sons en assembleur) */
  const pin = (e) => { const cpu = e.nes.cpu, em = cpu.emulate.bind(cpu), rs = e.labels['_rand_seed'], as = e.labels['_app_state'];
    cpu.emulate = function () { if (cpu.mem[as] !== 1) { cpu.mem[rs] = 0xA5; cpu.mem[rs + 1] = 0x3C; } return em(); }; };
  const e = bootMatch(rom, { VIEW: +(A.view || 0), SURF: +(A.surf || 3) }, A.pin ? pin : undefined), c = e.addr('cfg'), cpu = e.nes.cpu;
  const mt = e.labels['_match_tick'], cbk = e.labels['_cur_bank'], emu0 = cpu.emulate.bind(cpu); let n = 0; const snaps = new Map();
  cpu.emulate = function () { if (cpu.REG_PC + 1 === mt && cpu.mem[cbk] === 0) { n++; if (TS.includes(n)) snaps.set(n, Uint8Array.from(cpu.mem.slice(0, 0x8000))); } return emu0(); };
  while (n <= TM) { for (let i = 0; i < 4; i++) cpu.mem[c + 2 + i] = 2; e.run(1); }
  return { e, snaps };
}
const a = run(A.ref), b = run(A.new);
const skip = new Set(['sp','sreg','regsave','ptr1','ptr2','ptr3','ptr4','tmp1','tmp2','tmp3','tmp4','_fc_fn','_fc_bank','_bc_bank','q16','m16','p16','_hl_ptxt','_hl_w','_cur_bank','__BANK18_SIZE__']);
for (const t of TS) {
  const x = a.snaps.get(t), y = b.snaps.get(t); const d = [];
  for (const [k, ad] of Object.entries(a.e.labels)) { if (!((ad < 0x800 && ad >= 0x10) || (ad >= 0x6000 && ad < 0x8000)) || skip.has(k.replace(/^\./, '')) || /^\.?[LM][0-9A-F]{4}$/.test(k)) continue; const bd = b.e.labels[k]; if (bd === undefined) continue; if (x[ad] !== y[bd]) d.push(k + ' ' + x[ad] + '/' + y[bd]); }
  console.log('entrée trame', t, d.length ? d.slice(0, 40).join(' | ') : 'identique');
}
