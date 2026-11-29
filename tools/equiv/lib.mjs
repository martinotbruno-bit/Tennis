import { Emu } from '../../tests/emu.mjs';
export const ROM = '/home/user/Tennis/build/royal_martinot.nes';
export const O = { MODE: 1, TYPE: 2, P1: 3, P2: 4, LEVEL: 5, SURF: 6, ENV: 7, COND: 8, FMT: 9, REPLAY: 10, COMP: 11, CSIZE: 12, CPROG: 13, CVAR: 14, EX: 15, SIDE: 16, SPEED: 17, SPIN: 18, COUNT: 19, CPART: 20, GSPEED: 21, SOUND: 22, FATIG: 23, VIEW: 24, CAREER: 25 };
export function boot() { const e = new Emu(ROM); e.run(40); e.tap('START', 1, 1, 0); e.run(4); e.tap('START', 1, 1, 0); e.run(40); return e; }
export function toMenu(e) { for (let i = 0; i < 30 && e.peek('scr_state') !== 0; i++) e.run(1); e.tap('START'); for (let n = 0; n < 60 && e.peek('scr_state') !== 1; n++) e.run(1); e.run(10); }
// collecte des lignes de texte vues (tables 0 et 1)
export class Lines {
  constructor(e, tag) { this.e = e; this.tag = tag; this.seen = new Map(); this.slots = null; }
  ch(c) {
    const e = this.e;
    if (this.slots === null) { e.text(0, 0, 1); this.slots = e._mbSlots || new Set(); }
    if (e.peek('mb_on') && this.slots.has(c)) return ' ';
    if (c >= 0x61 && c < 0xA0) c -= 0x40;
    if (c === 0) return ' ';
    if (c >= 0x20 && c < 0x60) return String.fromCharCode(c);
    return '·';
  }
  grab(label) {
    const vm = this.e.nes.ppu.vramMem;
    for (const base of [0x2000, 0x2400]) for (let y = 0; y < 30; y++) {
      let r = ''; for (let x = 0; x < 32; x++) r += this.ch(vm[base + y * 32 + x]);
      if ((r.match(/[A-Z]/g) || []).length < 2) continue;
      const key = (base === 0x2000 ? 'A' : 'B') + String(y).padStart(2, '0') + ' |' + r.replace(/[0-9]/g, '9') + '|';
      if (!this.seen.has(key)) this.seen.set(key, label);
    }
  }
  dump() { const out = []; for (const [k, l] of this.seen) out.push(`[${this.tag}/${l}] ${k}`); return out; }
}
