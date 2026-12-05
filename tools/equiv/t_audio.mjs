// équivalence des bruitages (3.44 : audio.c -> audio_a.s) : écritures APU et
// variables, pour chaque fonction et une série d'états, ROM de référence / nouvelle
import { bootMatch, fcall } from './fcall.mjs';
const [refRom, newRom] = process.argv.slice(2);
const FN = ['music_stop','music_none','sfx_hit','sfx_bounce','sfx_net','sfx_fault','sfx_whistle','sfx_crowd','sfx_menu_move','sfx_menu_ok','sfx_menu_val','sfx_menu_back','sfx_toss','sfx_step','snd_set','sfx_canon','sfx_perfect','sfx_clap','sfx_ooh','sfx_groan','sfx_hush','sfx_out','sfx_svfault','sfx_let','sfx_umpire','sfx_swing','sfx_fw_launch','sfx_fw_pop'];
const VARS = ['noise_hold','noise_pri','snd_mode','audio_lock','p1_hold','step_t'];
function mk(rom) {
  const e = bootMatch(rom); const cpu = e.nes.cpu, w = cpu.write.bind(cpu); e.log = [];
  cpu.write = (a, v) => { if (a >= 0x4000 && a <= 0x4017) e.log.push(a.toString(16) + '=' + (a === 0x4012 ? 'smp' + [...Array(8)].findIndex((_, k) => e.nes.cpu.mem[e.addr('dpcm_addr') + k] === v) : v)); return w(a, v); };
  const r = cpu.load.bind(cpu); e.st = 0;
  cpu.load = (a) => a === 0x4015 ? e.st : r(a);   // statut APU imposé (annonce en cours ou non)
  return e;
}
const A = mk(refRom), B = mk(newRom);
let seed = 12345, n = 0, bad = 0;
const rnd = () => (seed = (seed * 1103515245 + 12345) & 0x7fffffff) >> 8;
const cfgA = (e) => e.addr('cfg');
for (let it = 0; it < 6000; it++) {
  const st = { nh: rnd() % 3 ? 0 : rnd() % 50, np: rnd() % 7, sm: rnd() % 3, env: rnd() % 6, surf: rnd() % 8, trk: rnd() % 2, fc: rnd() & 255, stt: rnd() & 255, ph: rnd() % 3 ? 0 : 5, s15: rnd() & 1 ? 0x10 : 0 };
  const f = FN[rnd() % FN.length]; let a = rnd() % 4 === 0 ? rnd() & 255 : rnd() % 8; if (f === 'sfx_umpire') a %= 7;   /* (annonces 0 à 6) */
  const out = [];
  for (const e of [A, B]) {
    e.poke('noise_hold', st.nh); e.poke('noise_pri', st.np); e.poke('snd_mode', st.sm); e.poke('p1_hold', st.ph); e.poke('step_t', st.stt); e.poke('frame_cnt', st.fc);
    e.nes.cpu.mem[cfgA(e) + 18] = st.env; e.nes.cpu.mem[cfgA(e) + 14] = st.surf;
    const tp = e.addr('trk_ptr'); for (let k = 0; k < 8; k++) e.nes.cpu.mem[tp + k] = st.trk && (k === 2 || k === 1) ? 0x60 : 0;
    e.st = st.s15; e.log = []; e.nes.ppu.f_nmiOnVblank = 0;   /* (pas de NMI pendant l'appel) */
    const r = fcall(e, f, { a });
    out.push(JSON.stringify([e.log, VARS.map(v => e.peek(v)), f === 'music_none' ? r.a : 0, [...Array(8)].map((_, k) => e.nes.cpu.mem[tp + k])]));
  }
  n++; const P = out.map(o => JSON.parse(o)), tol = (x, y) => x.every((v, i) => v === y[i] || ((i === 0 || i === 4) && Math.abs(v - y[i]) === 1));   /* (noise_hold, p1_hold : la NMI peut tomber pendant l'appel) */
  if (JSON.stringify([P[0][0], P[0][2], P[0][3]]) !== JSON.stringify([P[1][0], P[1][2], P[1][3]]) || !tol(P[0][1], P[1][1])) { if (++bad < 8) console.log('DIFF', f, a, JSON.stringify(st), '\n ', out[0], '\n ', out[1]); }
}
console.log(`${n} appels, ${bad} différence(s)`);
