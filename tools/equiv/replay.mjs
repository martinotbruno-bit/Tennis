// rejeu d'entrées capturées (cap.mjs) sur deux ROM ; mémoire transposée par symboles ; comparaison des variables
import { bootMatch, addrOf } from './fcall.mjs';
import fs from 'fs';
const A = Object.fromEntries(process.argv.slice(2).map(a => a.split('=')));
const caps = JSON.parse(fs.readFileSync(A.cap, 'utf8'));
const ra = bootMatch(A.ref), rb = bootMatch(A.new);
const isRam = (v) => v < 0x800 || (v >= 0x6000 && v < 0x8000);
const labs = (e) => Object.entries(e.labels).filter(([n, v]) => isRam(v) && !n.startsWith('__'));
// plages de la ROM de référence : [nom, adresse, taille] (tailles du fichier de débogage, sinon jusqu'au symbole suivant, 2 au plus)
const dbgSize = new Map();
for (const l of fs.readFileSync(A.ref.replace(/\.nes$/, '.dbg'), 'utf8').split('\n')) {
  if (!l.startsWith('sym\t') || !l.includes('type=lab')) continue;
  const nm = /name="([^"]+)"/.exec(l), sz = /,size=(\d+)/.exec(l); if (nm && sz) dbgSize.set(nm[1], +sz[1]);
}
const la = labs(ra).sort((x, y) => x[1] - y[1]), ranges = [];
const lb = labs(rb).sort((x, y) => x[1] - y[1]), gapB = new Map();
for (let i = 0; i < lb.length; i++) { const nx = lb.slice(i + 1).find(z => z[1] > lb[i][1]); gapB.set(lb[i][0], nx ? nx[1] - lb[i][1] : 1); }
for (let i = 0; i < la.length; i++) { const [n, v] = la[i]; const nx = la.slice(i + 1).find(z => z[1] > v); const gap = nx ? nx[1] - v : 1; let sz = Math.min(gap, gapB.get(n) ?? gap, 64); ranges.push([n, v, sz]); }
const skip = new Set(['sp', '.sp', '.sreg', '.ptr1', '.ptr2', '.ptr3', '.ptr4', '.tmp1', '.tmp2', '.tmp3', '.tmp4', '.regsave', 'sreg', 'ptr1', 'ptr2', 'ptr3', 'ptr4', 'tmp1', 'tmp2', 'tmp3', 'tmp4', 'regsave', ...(A.skip || '').split(',').filter(Boolean)]);
const SENT = 0xFFF0;
function run(e, cap, map) {
  const cpu = e.nes.cpu, m = cpu.mem, ram = Buffer.from(cap.ram, 'base64'), wram = Buffer.from(cap.wram, 'base64');
  const src = (a) => a < 0x800 ? ram[a] : wram[a - 0x6000];
  // octets non nommés tels quels (piles, OAM, tampons), puis variables nommées transposées
  for (let a = 0; a < 0x800; a++) m[a] = ram[a];
  for (let a = 0x6000; a < 0x8000; a++) m[a] = wram[a - 0x6000];
  if (map) for (const [n, v, sz] of ranges) { const d = e.labels[n]; if (d === undefined || d === v) continue; for (let k = 0; k < sz; k++) { const t = d + k; if (isRam(t)) m[t] = src(v + k); } }
  // pile du C : le pointeur sp (page zéro) pointe dans $0700-$07FF (même place)
  const spR = Object.entries(ra.labels).find(([n]) => n === 'sp')[1], spN = e.labels['sp'];
  m[spN] = ram[spR]; m[spN + 1] = ram[spR + 1];
  // banque
  const cb = e.labels['_cur_bank']; e.nes.mmap.write(0x8000, 6); e.nes.mmap.write(0x8001, cap.bank * 2); e.nes.mmap.write(0x8000, 7); e.nes.mmap.write(0x8001, cap.bank * 2 + 1); m[cb] = cap.bank;
  e.nes.ppu.f_nmiOnVblank = 0; cpu.nmiPending = false; cpu.nmiRaised = false; cpu.nmiImmediate = false;
  if (map && A.pre) { const pb = +A.prebank; e.nes.mmap.write(0x8000, 6); e.nes.mmap.write(0x8001, pb * 2); e.nes.mmap.write(0x8000, 7); e.nes.mmap.write(0x8001, pb * 2 + 1); m[cb] = pb;
    cpu.REG_SP = 0xF0; const r0 = SENT - 1; m[0x100 | cpu.REG_SP] = r0 >> 8; cpu.REG_SP--; m[0x100 | cpu.REG_SP] = r0 & 255; cpu.REG_SP--; cpu.REG_PC = addrOf(e, A.pre) - 1; let k = 0; while (cpu.REG_PC + 1 !== SENT) { cpu.emulate(); if (++k > 3e6) throw new Error('boucle pre'); }
    e.nes.mmap.write(0x8000, 6); e.nes.mmap.write(0x8001, cap.bank * 2); e.nes.mmap.write(0x8000, 7); e.nes.mmap.write(0x8001, cap.bank * 2 + 1); m[cb] = cap.bank; }
  cpu.REG_SP = 0xF0; const ret = SENT - 1; m[0x100 | cpu.REG_SP] = ret >> 8; cpu.REG_SP--; m[0x100 | cpu.REG_SP] = ret & 255; cpu.REG_SP--;
  cpu.REG_ACC = cap.a; cpu.REG_X = cap.x; cpu.REG_Y = cap.y; cpu.REG_PC = addrOf(e, A.f) - 1;
  let n = 0, cyc = 0; while (cpu.REG_PC + 1 !== SENT) { cyc += cpu.emulate(); if (++n > 3e6) throw new Error('boucle'); }
  // sortie dans la disposition de référence
  const out = {}; for (const [nm, v, sz] of ranges) { if (skip.has(nm)) continue; const d = e.labels[nm]; if (d === undefined) continue; const b = []; for (let k = 0; k < sz; k++) b.push(m[d + k]); out[nm] = b.join(','); }
  { const o = e.labels['_oam_buf'], b = []; for (let k = 0; k < 256; k++) b.push(m[o + k]); out.__oam = b.join(','); }
  if (!A.void) out.__ret = cpu.REG_ACC + ',' + cpu.REG_X; out.__sp = m[spN] + ',' + m[spN + 1];
  return { out, cyc };
}
let bad = 0, ca = 0, cb2 = 0, LA = [], LB = []; const diffNames = new Map();
for (const cap of caps) {
  const x = run(ra, cap, false), y = run(rb, cap, true); ca += x.cyc; cb2 += y.cyc; if (A.cnt && String(x.out[A.cnt]).startsWith(A.cv || "1")) globalThis.NC = (globalThis.NC||0)+1; LA.push(x.cyc); LB.push(y.cyc);
  const d = Object.keys(x.out).filter(k => x.out[k] !== y.out[k] && !/^\.?M[0-9A-F]{4}$|^\.?L[0-9A-F]{4}$/.test(k));
  if (d.length) { bad++; for (const k of d) diffNames.set(k, (diffNames.get(k) || 0) + 1); if (bad <= 3) console.log('écart', d.slice(0, 8).map(k => `${k}: ${x.out[k]} / ${y.out[k]}`).join(' ; '), 'A=' + cap.a, (A.show || '').split(',').filter(Boolean).map(k => k + '=' + x.out[k]).join(' ')); }
}
console.log(`${A.f} : ${caps.length} rejeux, ${bad} écart(s) ; cycles moyens ${(ca / caps.length).toFixed(0)} -> ${(cb2 / caps.length).toFixed(0)}` + (bad ? ' ; variables : ' + [...diffNames].slice(0, 12).map(([k, v]) => k + '×' + v).join(' ') : ''));

{ const q=(L)=>{const s=[...L].sort((a,b)=>a-b);return `méd ${s[s.length>>1]} p90 ${s[Math.floor(s.length*.9)]} max ${s[s.length-1]}`}; console.log('réf', q(LA), '| nouv', q(LB)); }
if (A.cnt) console.log(A.cnt, "=", A.cv||1, ":", globalThis.NC||0);
