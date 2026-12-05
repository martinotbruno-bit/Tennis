// banc : match de l'ordinateur ; cycles par image (hors attente), images sautées, profil
import { Emu } from '../../tests/emu.mjs';
import { O } from './lib.mjs';
import fs from 'fs';
const A = Object.fromEntries(process.argv.slice(2).map(a => a.split('=')));
const rom = A.rom || '../../build/royal_martinot.nes', dbl = +(A.dbl || 0), view = +(A.view || 0), surf = +(A.surf || 3), env = +(A.env || 0), cond = +(A.cond || 0), N = +(A.n || 6000), prof = !!A.prof;
const e = new Emu(rom); e.run(40); e.tap('START',1,1,0); e.run(4); e.tap('START',1,1,0); e.run(40);
e.cerSkip = true; e.pickSkip = true; e.tossSkip = true;
for (let i=0;i<30&&e.peek('scr_state')!==0;i++) e.run(1); e.tap('START'); for (let k=0;k<60&&e.peek('scr_state')!==1;k++) e.run(1); e.run(10);
const set = { FMT: 3, REPLAY: 0, SURF: surf, VIEW: view, ENV: env, COND: cond }; if (dbl) { set.MODE = 1; set.TYPE = 1; }
for (const [k, v] of Object.entries(set)) e.poke('opt_val', v, O[k]);
e.tap('START'); for (let k=0;k<900 && e.peek('app_state')!==1;k++){ e.run(1); if(k%20==0) e.tap('A'); }
const c = e.addr('cfg'), wf = e.addr('wait_frame'), cb = e.addr('cur_bank'), cpu = e.nes.cpu, emu0 = cpu.emulate.bind(cpu);
let entry = new Map(), TR = new Set(['_bank_call', '_far_call', '_bank_call1', '_far_call1']);
if (prof) { const SY = JSON.parse(fs.readFileSync(A.syms || 'syms.json', 'utf8')); for (const [b,v,n] of SY) entry.set(b + ':' + v, n); }
let cyc = 0, stk = ['main'], acc = new Map(); const NMI = e.labels['nmi'], IRQ = e.labels['irq']; let inN = false; const SB = e.labels['_set_bank'], sbc = new Map();
cpu.emulate = function () {
  const pc = cpu.REG_PC + 1;
  if (prof) { const b = pc >= 0xC000 ? 'F' : String(cpu.mem[cb]); const en = entry.get(b + ':' + pc); if (en && TR.has(stk[stk.length-1])) stk[stk.length-1] = en; }
  const op = prof ? e.nes.mmap.load(pc) : 0, r = emu0();
  if (globalThis.PCH && !inN && stk[stk.length-1]===A.pcf) { const b = pc >= 0xC000 ? 'F' : String(cpu.mem[cb]); const k=b+':'+pc; PCH.set(k,(PCH.get(k)||0)+r); }
  if (prof && (pc === NMI || pc === IRQ)) inN = true;
  if (prof && pc === SB && !inN) { const k = (stk[stk.length-1]==='_bank_call1'||stk[stk.length-1]==='_far_call1'||stk[stk.length-1]==='_set_bank' ? '' : stk[stk.length-1]) + '<' + (stk.slice(0,-1).reverse().find(n=>n!=='_bank_call1'&&n!=='_far_call1'&&n!=='_set_bank')||'?'); sbc.set(k, (sbc.get(k)||0) + 1); }
  if (!(pc >= wf && pc <= wf + 16)) { cyc += r; if (prof) { const t = inN ? 'NMI' : stk[stk.length-1]; acc.set(t, (acc.get(t)||0) + r); } }
  if (prof && inN) { if (op === 0x40) inN = false; }
  else if (prof) { if (op === 0x20) { const t = e.nes.mmap.load(pc+1) | (e.nes.mmap.load(pc+2)<<8); const b = t >= 0xC000 ? 'F' : String(cpu.mem[cb]); stk.push(entry.get(b + ':' + t) || stk[stk.length-1]); if (stk.length > 200) stk.splice(1, 100); } else if ((op === 0x60 || op === 0x40) && stk.length > 1) stk.pop(); }
  return r;
};
const cat = { hit: [], rally: [], other: [] }; let late = 0, rf = 0, prh = 0, since = 99, hist = new Map(), bnc = 0, hb = new Map(); const tot = { hit: new Map(), rally: new Map(), late: new Map() }; let nl=0, prevAcc=null;
for (let f = 0; f < N && e.peek('app_state') === 1; f++) {
  for (let i = 0; i < 4; i++) cpu.mem[c + 2 + i] = 2;
  globalThis.PCH = (A.pcf && f>=+A.f0 && f<=+A.f1) ? (globalThis.PCH0 ||= new Map()) : null;
  cyc = 0; acc = new Map(); e.run(1);
  const ms = e.peek('ms'), rh = e.peek('rally_hits'), pc = cpu.REG_PC + 1, lt = pc < wf || pc > wf + 16;
  const k = ms === 2 ? (rh !== prh ? 'hit' : 'rally') : 'other'; prh = rh;
  if (k==='hit') since=0; else since++; const bo=e.peek('bounces'); if (bo!==bnc){bnc=bo;} cat[k].push(cyc); if (A.hist && ms===2) { if (lt) { globalThis.RUN=(globalThis.RUN||0)+cyc; } else if (globalThis.RUN) { const ov=globalThis.RUN+cyc-29240; (globalThis.OV||=[]).push(ov); globalThis.RUN=0; } } if (ms === 2) { rf++; if (lt) { late++; if (A.lst2) console.log("late", f, "since", since, "rh", rh, "bo", e.peek("bounces"), "cyc", cyc); const s2=Math.min(since,40); hist.set(s2,(hist.get(s2)||0)+1); hb.set(bo,(hb.get(bo)||0)+1);} }
  if (prof && lt && ms===2 && k!=='hit' && (globalThis.SHOWN=(globalThis.SHOWN||0)+1) <= +(A.show||0)) console.log('trame', f, 'cyc', cyc, [...acc].sort((a,b)=>b[1]-a[1]).slice(0,12).map(([a,v])=>a+' '+v).join(' | '));
  if (prof && lt && ms===2) { nl++; for (const [n, v] of acc) tot.late.set(n, (tot.late.get(n) || 0) + v); }
  prevAcc = acc;
  if (prof && tot[k]) for (const [n, v] of acc) tot[k].set(n, (tot[k].get(n) || 0) + v);
}
const st = (a) => { if (!a.length) return '-'; const s = [...a].sort((x, y) => x - y); return `n ${a.length} moy ${(a.reduce((x, y) => x + y, 0) / a.length).toFixed(0)} méd ${s[s.length >> 1]} p90 ${s[Math.floor(s.length * .9)]} max ${s[s.length - 1]}`; };
if (A.hist) { const H=new Map(); for (const v of cat.rally.concat(cat.hit)) { const b=Math.floor(v/500)*500; if (b>=24000) H.set(b,(H.get(b)||0)+1);} const OV=(globalThis.OV||[]).sort((a,b)=>a-b); console.log("dépassements", OV.length, OV.filter((_,i)=>i%Math.max(1,OV.length>>4)===0).join(" ")); console.log("histo", [...H].sort((a,b)=>a[0]-b[0]).map(([a,b])=>a+":"+b).join(" ")); }
console.log(`dbl ${dbl} vue ${view} surf ${surf} env ${env} | sautées ${(100 * late / rf).toFixed(2)}% (${late}/${rf}) | frappe: ${st(cat.hit)} | échange: ${st(cat.rally)} | autre: ${st(cat.other)}`);
if (prof) for (const k of ['hit', 'rally', 'late']) { const n = k==='late'? nl : cat[k].length; console.log(k, [...tot[k].entries()].sort((a, b) => b[1] - a[1]).slice(0, 22).map(([a, v]) => a + ' ' + (v / n).toFixed(0)).join(' | ')); }

if (prof) console.log('set_bank appelants (par trame)', [...sbc.entries()].sort((a,b)=>b[1]-a[1]).slice(0,14).map(([k,v])=>k+' '+(v/N).toFixed(2)).join(' | '));

console.log('sautées par trames depuis la frappe', [...hist].sort((a,b)=>a[0]-b[0]).map(([a,b])=>a+':'+b).join(' '));
console.log('par rebonds', [...hb].map(([a,b])=>a+':'+b).join(' '));

if (A.pcf) { const SY = JSON.parse(fs.readFileSync('syms.json','utf8')); const near=(k)=>{const [b,v]=k.split(':');let best=null;for(const [bb,vv,n] of SY){if(bb===b&&vv<=+v&&(!best||vv>best[0]))best=[vv,n];}return best?best[1]+'+'+(+v-best[0]):k;};
 const agg=new Map(); for(const [k,v] of globalThis.PCH0||[]){const n=near(k).replace(/\+\d+$/,'');agg.set(n,(agg.get(n)||0)+v);} console.log('PC', [...agg].sort((a,b)=>b[1]-a[1]).slice(0,15).map(([a,v])=>a+' '+v).join(' | '));
 const top=[...(globalThis.PCH0||[])].sort((a,b)=>b[1]-a[1]).slice(0,15).map(([k,v])=>near(k)+' '+v); console.log(top.join(' | ')); }
