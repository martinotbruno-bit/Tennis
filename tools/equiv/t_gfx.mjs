// équivalence des fonctions d'affichage (3.45 : gfx.c -> gfx_a.s) : pour
// chaque fonction et une série d'arguments et d'états tirés au hasard, ROM de
// référence / nouvelle : écritures vers le PPU et le mappeur, valeur rendue,
// variables modifiées (par leur nom : les adresses de la RAM ont pu bouger),
// zone de travail écrite (textes, copies) et pile du C rendue à l'identique.
import { bootMatch, fcall } from './fcall.mjs';
const [refRom, newRom, N = 4000] = process.argv.slice(2);
const BUF = 0x0110;            // zone de travail (bas de la page de pile matérielle)
const WR = 0x7400;             // copies de plus de 256 octets (fin de la RAM de cartouche, rendue après chaque appel)
const SKIP = new Set(['sp', 'sreg', 'regsave', 'ptr1', 'ptr2', 'ptr3', 'ptr4', 'tmp1', 'tmp2', 'tmp3', 'tmp4', '_fc_fn', '_fc_bank', '_bc_bank',
  'fc_arg', '_tz_src', 'tz_src', 'tz_m', 'tz_prev', 'pad_tmp', '_frame_cnt']);
function mk(rom) {
  const e = bootMatch(rom); const cpu = e.nes.cpu, w = cpu.write.bind(cpu); e.log = [];
  // relais vers une autre banque : on note la banque, A, X et les variables
  // passées à côté, puis on rend la main sans exécuter le corps (identique)
  const STUB = ['pal_court_f', 'pal_menu_f', 'chr_borrow_f', 'people_tiles_f', 'team_label_f'];
  const stubAt = new Map(STUB.map(k => [e.labels['_' + k], k])), em = cpu.emulate.bind(cpu);
  cpu.emulate = function () { const k = stubAt.get(cpu.REG_PC + 1); if (k) { e.log.push(k + ' b' + cpu.mem[e.labels._cur_bank] + ' a' + cpu.REG_ACC + ' x' + cpu.REG_X + ' env' + e.peek('pc_env') + (k === 'team_label_f' ? ' out' + (e.peek('tl_out') | (e.peek('tl_out', 1) << 8)).toString(16) : ''));
      const lo = cpu.pull(), hi = cpu.pull(); cpu.REG_PC = (lo | (hi << 8)); return 6; } return em(); };
  cpu.write = (a, v) => { if ((a >= 0x2000 && a < 0x4000) || a === 0x4014 || a >= 0x8000) e.log.push(a.toString(16) + '=' + v); return w(a, v); };
  e.vars = Object.entries(e.labels).filter(([k, ad]) => ((ad >= 0x10 && ad < 0x800 && !(ad >= 0x100 && ad < 0x200)) || (ad >= 0x6000 && ad < 0x8000))
    && !SKIP.has(k.replace(/^\./, '')) && !/^\.?[LM][0-9A-F]{4}$/.test(k) && !k.startsWith('__'));
  return e;
}
const A = mk(refRom), B = mk(newRom);
for (const e of [A, B]) { e.nes.ppu.f_nmiOnVblank = 0; e.run(2); }   /* (plus de NMI en attente) */
const CHR = (e) => e.labels._chr_data;
const common = A.vars.map(([k]) => k).filter(k => B.labels[k] !== undefined);
const snap = (e) => Object.fromEntries(common.map(k => [k, e.nes.cpu.mem[e.labels[k]]]));
// adresse rendue (pointeur) : nom de l'étiquette la plus proche en dessous + décalage
function sym(e, ad) { let best = null; for (const [k, a] of Object.entries(e.labels)) if (a <= ad && ad - a < 64 && !k.startsWith('__') && !/^\.?[LM][0-9A-F]{4}$/.test(k) && (!best || a > best[1])) best = [k, a]; return best ? best[0] + '+' + (ad - best[1]) : ad.toString(16); }
let seed = 4242; const rnd = () => (seed = (seed * 1103515245 + 12345) & 0x7fffffff) >> 8;
const FN = ['cu_slot', 'chr_nm', 'pal_set_court', 'pal_set_menu', 'pal_set_player', 'pal_players_match', 'spr_begin', 'txt_at', 'vbuf_reset',
  'vbuf_text', 'num2', 'clear_screen', 'chr_copy', 'bank_unrle', 'bank_read', 'chr_borrow_restore', 'chr_reload', 'people_dirty', 'people_tiles', 'team_label'];
const hl = (v) => [(v >> 8) & 255, v & 255];   // pointeur poussé : octet haut d'abord (il finit au-dessus)
let n = 0, bad = 0; const per = {};
for (let it = 0; it < +N; it++) {
  const f = FN[it % FN.length];
  // état commun tiré au hasard
  const st = { map: [0, 1, 2, 3].map(() => rnd() % 3 ? 0 : 1 + rnd() % 21), off: rnd() & 1 ? 0x40 : 0, vl: rnd() % 100, rot: rnd() & 255,
    prof: [...Array(48)].map(() => 0x20 + rnd() % 60) };
  let call = { a: 0, x: 0, args: [] }, buf = null, wr = 0;
  const str = (len) => [...Array(len)].map(() => [0x20, 0x41, 0x5f, 0x60, 0x7e, 0x30, 0x21][rnd() % 7]).concat([0]);
  switch (f) {
    case 'cu_slot': call.a = rnd() % 4; break;
    case 'chr_nm': call.a = rnd() % 21; break;
    case 'pal_set_court': call.args = [rnd() % 6, rnd() % 4]; call.a = rnd() % 7; break;
    case 'pal_set_player': call.args = [rnd() % 4]; call.a = rnd() % 21; break;
    case 'pal_players_match': call.args = [rnd() % 21]; call.a = rnd() % 21; break;
    case 'txt_at': buf = str(rnd() % 24); call.args = [rnd() % 32, rnd() % 30]; call.a = BUF & 255; call.x = BUF >> 8; break;
    case 'vbuf_text': buf = str(rnd() % 20); call.args = [rnd() % 32, rnd() % 30, ...hl(BUF)]; call.a = rnd() % 40; break;
    case 'num2': buf = [0, 0, 0]; call.args = hl(BUF); call.a = rnd() & 255; break;
    case 'chr_copy': { const len = rnd() % 3 ? rnd() % 300 : rnd() % 1200; call.src = rnd() % 0x1800; call.args = [2, 0, 0, ...hl(rnd() % 0x1800)]; call.a = len & 255; call.x = len >> 8; break; }
    case 'bank_unrle': { // [marque] octets ; marque, v, n : v répété n fois ; marque, x, 0 : fin
      const mk_ = 0xFE; buf = [mk_]; for (let k = rnd() % 6; k-- > 0;) { if (rnd() & 1) buf.push(mk_, rnd() & 255, 1 + rnd() % 40); else buf.push(rnd() % 0xFE); } buf.push(mk_, 0, 0);
      call.args = [rnd() % 30]; call.a = BUF & 255; call.x = BUF >> 8; break; }
    case 'bank_read': { const big = rnd() % 3 === 0, len = big ? 256 + rnd() % 400 : rnd() % 0x40; wr = big ? len : 0;
      call.src = rnd() % 0x1800; call.args = [2, ...hl(big ? WR : BUF), 0, 0]; call.a = len & 255; call.x = len >> 8; buf = big ? null : [...Array(0x40)].fill(0xAA); break; }
    case 'people_tiles': call.a = rnd() % 3 ? rnd() & 1 : 0xFE; break;
    case 'team_label': buf = [...Array(12)].fill(0x55); call.args = [rnd() % 21, rnd() % 4 ? 255 : rnd() % 21]; call.a = BUF & 255; call.x = BUF >> 8; break;
  }
  const out = [];
  for (const e of [A, B]) {
    const m = e.nes.cpu.mem;
    for (let k = 0; k < 4; k++) e.poke('cu_map', st.map[k], k);
    for (let k = 0; k < 24; k++) { e.poke('cu_sav', st.prof[k], 1 + k); e.poke('cu_x', st.prof[24 + k], k); }
    e.poke('txt_off', st.off); e.poke('vram_len', st.vl); e.poke('spr_rot', st.rot);
    if (buf) buf.forEach((v, k) => { m[BUF + k] = v; });
    const wsave = wr ? m.slice(WR, WR + wr) : null;
    e.nes.ppu.f_nmiOnVblank = 0; e.log = [];
    const before = snap(e), sp0 = m[e.labels.sp] | (m[e.labels.sp + 1] << 8), s0 = e.nes.cpu.REG_SP;
    const c2 = { ...call, args: [...call.args] };
    if (call.src !== undefined) { const ad = CHR(e) + call.src, i = f === 'chr_copy' ? 1 : 3; c2.args[i] = ad >> 8; c2.args[i + 1] = ad & 255; }
    const r = fcall(e, f, c2);
    const sp1 = m[e.labels.sp] | (m[e.labels.sp + 1] << 8), after = snap(e);
    const ch = common.filter(k => before[k] !== after[k]).map(k => k + '=' + after[k]);
    let ret = f === 'cu_slot' ? sym(e, r.ax) : '';
    if (f === 'chr_nm') { ret = ''; for (let k = 0; k < 16 && e.nes.cpu.load(r.ax + k); k++) ret += String.fromCharCode(e.nes.cpu.load(r.ax + k)); }
    out.push(JSON.stringify({ log: e.log, ch, ret, buf: [...m.slice(BUF, BUF + 0x40)], wr: wr ? [...m.slice(WR, WR + wr)] : 0, dsp: sp1 - sp0, ds: e.nes.cpu.REG_SP - s0 }));
    if (wsave) m.set(wsave, WR);
  }
  n++; per[f] = (per[f] || 0) + 1;
  if (out[0] !== out[1]) {
    if (++bad <= 6) {
      const [p, q] = out.map(o => JSON.parse(o));
      for (const k of Object.keys(p)) if (JSON.stringify(p[k]) !== JSON.stringify(q[k])) console.log('DIFF', f, JSON.stringify(call), k, '\n  ref', JSON.stringify(p[k]).slice(0, 500), '\n  new', JSON.stringify(q[k]).slice(0, 500));
    }
  }
}
console.log(`${n} appels (${Object.entries(per).map(([k, v]) => k + ' ' + v).join(', ')}), ${bad} différence(s)`);
