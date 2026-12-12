import { bootMatch } from './fcall.mjs';
const A = Object.fromEntries(process.argv.slice(2).map(a => a.split('=')));
const e = bootMatch(A.rom, { VIEW: +(A.view || 0), SURF: +(A.surf || 3) }); const c = e.addr('cfg'), cpu = e.nes.cpu;
const P = +(A.p || 0); let s = [];
for (let f = 0; f < +(A.start||300) + +(A.n||96); f++) { for (let i = 0; i < 4; i++) cpu.mem[c + 2 + i] = 2; e.run(1); if (f >= +(A.start||300)) { const p = e.peek('pose_now', P); s.push((p & 63) + (p & 64 ? '^' : '') + (p & 128 ? 'v' : '') + ((e.labels['_lean_t']!==undefined && (e.peek('lean_t',P)&127)) ? '<' : '')); } }
console.log(s.join(' '));
