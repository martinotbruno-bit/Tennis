// planche : images successives d'un joueur (recadrées autour de lui), en grille
import { bootMatch } from './fcall.mjs';
import pngjs from "../../tests/node_modules/pngjs/lib/png.js";
import fs from 'fs';
const PNG = pngjs.PNG || pngjs;
const A = Object.fromEntries(process.argv.slice(2).map(a => a.split('=')));
const e = bootMatch(A.rom, { VIEW: +(A.view || 0), SURF: +(A.surf || 3) }); const c = e.addr('cfg'), cpu = e.nes.cpu;
const P = +(A.p || 0), W = +(A.w || 48), H = +(A.h || 56), COLS = +(A.cols || 12), N = +(A.n || 48), S = +(A.s || 2);
e.setRender(true);
let f = 0; const start = +(A.start || 600);
for (; f < start; f++) { for (let i = 0; i < 4; i++) cpu.mem[c + 2 + i] = 2; e.run(1); }
const out = new PNG({ width: COLS * W * S, height: Math.ceil(N / COLS) * (H + 10) * S });
const step = +(A.step || 1);
for (let k = 0; k < N; k++) {
  for (let s = 0; s < step; s++) { for (let i = 0; i < 4; i++) cpu.mem[c + 2 + i] = 2; e.run(1); }
  const x0 = Math.max(0, Math.min(256 - W, e.peek('dr_xs', P) - W / 2)), y0 = Math.max(0, Math.min(240 - H, e.peek('dr_ys', P) - H + 8));
  const fb = e.frameBuf;
  const gx = (k % COLS) * W * S, gy = Math.floor(k / COLS) * (H + 10) * S;
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
    const col = fb[(y0 + y) * 256 + x0 + x];
    for (let dy = 0; dy < S; dy++) for (let dx = 0; dx < S; dx++) { const o = ((gy + y * S + dy) * out.width + gx + x * S + dx) * 4; out.data[o] = col & 255; out.data[o + 1] = (col >> 8) & 255; out.data[o + 2] = (col >> 16) & 255; out.data[o + 3] = 255; }
  }
  const pose = e.peek('pose_now', P), lab = pose & 31;
  // petite barre de couleur : pose (largeur = n° de pose)
  for (let x = 0; x < lab * 3 && x < W * S; x++) for (let y = 0; y < 6; y++) { const o = ((gy + H * S + 4 + y) * out.width + gx + x) * 4; out.data[o] = (pose & 64) ? 255 : 80; out.data[o + 1] = (pose & 32) ? 255 : 80; out.data[o + 2] = 200; out.data[o + 3] = 255; }
}
fs.writeFileSync(A.out, PNG.sync.write(out)); console.log('ok', A.out);
