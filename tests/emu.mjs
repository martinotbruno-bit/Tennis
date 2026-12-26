// Petit banc d'essai autour de jsnes : chargement de ROM, manettes,
// lecture de la RAM par symbole (fichier .lbl de ld65) et captures PNG.
import fs from 'fs';
import path from 'path';
import * as jsnes from 'jsnes';
import pngjs from 'pngjs';
const { PNG } = pngjs;

const BTN = {
  A: jsnes.Controller.BUTTON_A, B: jsnes.Controller.BUTTON_B,
  SELECT: jsnes.Controller.BUTTON_SELECT, START: jsnes.Controller.BUTTON_START,
  UP: jsnes.Controller.BUTTON_UP, DOWN: jsnes.Controller.BUTTON_DOWN,
  LEFT: jsnes.Controller.BUTTON_LEFT, RIGHT: jsnes.Controller.BUTTON_RIGHT,
};

class Emu {
  constructor(romPath) {
    this.frameBuf = null;
    this.nes = new jsnes.NES({
      onFrame: (b) => { this.frameBuf = b; },
      onAudioSample: () => {},
    });
    this.nes.loadROM(fs.readFileSync(romPath).toString('binary'));
    this.labels = {};
    const lbl = romPath.replace(/\.nes$/, '.lbl');
    for (const line of fs.readFileSync(lbl, 'utf8').split('\n')) {
      const m = line.match(/^al ([0-9A-F]+) \.(\S+)/);
      if (m) this.labels[m[2]] = parseInt(m[1], 16);
    }
    this.frames = 0;
    this.held = [new Set(), new Set()];
    // séquences animées du match (entrée, changement de côté, fin) : passées
    // à chaque trame, sauf pour les tests qui les regardent (cerSkip = false)
    this.cerSkip = true;
    this.cerAddr = this.labels['_cer_skip'];
    // bandeau du score (2.74) : il attend l'appui d'un joueur humain et
    // l'ordinateur ne sert pas avant ; il est fermé d'office à chaque trame,
    // sauf pour les tests qui regardent ce comportement (bandSkip = false)
    this.bandSkip = true;
    // (2.75) écran du joueur personnalisé avant une compétition : passé
    // d'office avec START (customSkip = false pour le tester)
    this.customSkip = true; this._cuPress = false;
    // (2.76) pages de choix illustrées (joueurs, tournoi, lieu, surface) :
    // validées d'office avec START (pickSkip = false pour les tester)
    this.pickSkip = true;
    // (3.37) retard au service : le chronomètre de l'arbitre (tv_idle) est
    // remis à zéro à chaque trame (les tests laissent souvent le joueur
    // humain sans servir), sauf pour les tests qui le regardent (tvSkip = false)
    this.tvSkip = true; this.tvAddr = this.labels['_tv_idle'];
    this.tossSkip = true; this._tsPress = false;
    this.cardSkip = true; this._fcPress = false;   /* (3.95) écran « JEU SET ET MATCH » passé d'office (A), sauf pour les tests qui le regardent */
    this.scrAddr = this.labels['_scr_state']; this.appAddr = this.labels['_app_state'];
    this.bandDis = this.labels['_band_dis']; this.bandHold = this.labels['_band_hold'];
    // dessin de l'image (fonctions d'origine de jsnes, gardées pour setRender)
    const ppu = this.nes.ppu;
    this._rbg = ppu.renderBgScanline; this._rfp = ppu.renderFramePartially;
    this.rendering = true;
    if (process.env.AUDIT) this._audit();
  }
  // Contrôle des règles du vrai matériel (AUDIT=1) : pendant le dessin de
  // l'image (lignes 20 à 260 de jsnes, affichage allumé), le port VRAM
  // ($2007), la copie des sprites ($4014) et l'accès direct aux sprites
  // ($2003/$2004) corrompent l'image ou la mémoire vidéo sur une vraie NES
  // (un émulateur tolérant ne montre rien). Relevés : adresse du code, état
  // du jeu ; plus de 8 sprites sur une ligne (le 9e disparaît : rotation
  // voulue en double, compté à part). Résumé écrit à la fin du processus.
  _audit() {
    const nes = this.nes, ppu = nes.ppu, mm = nes.mmap, cpu = nes.cpu, self = this;
    const AU = (globalThis.__AUDIT ||= { v: new Map(), frames: 0, over8: 0, over8f: 0 });
    const render = () => (ppu.f_bgVisibility || ppu.f_spVisibility) && ppu.scanline >= 20 && ppu.scanline <= 260;
    const note = (k) => { const pc = cpu.REG_PC + 1; const sp = cpu.REG_SP & 255; const ret = ((cpu.mem[0x100 | ((sp + 2) & 255)] << 8) | cpu.mem[0x100 | ((sp + 1) & 255)]) + 1; const key = k + ' pc=' + pc.toString(16) + ' appel=' + ret.toString(16) + ' bank=' + (self.labels['_cur_bank'] !== undefined ? cpu.mem[self.labels['_cur_bank']] : '?') + ' app=' + cpu.mem[self.appAddr] + ' scr=' + cpu.mem[self.scrAddr] + (process.env.AUDIT_LINES ? ' ligne=' + ppu.scanline : ''); AU.v.set(key, (AU.v.get(key) || 0) + 1); };
    const w0 = mm.regWrite.bind(mm), l0 = mm.load.bind(mm);
    mm.regWrite = function (a, v) {
      if ((a === 0x2007 || a === 0x4014 || a === 0x2003 || a === 0x2004) && render()) note('écriture $' + a.toString(16) + ' pendant le dessin');
      return w0(a, v);
    };
    mm.load = function (a) {
      if (a >= 0x2000 && a < 0x4000 && (a & 7) === 7 && render()) note('lecture $2007 pendant le dessin');
      return l0(a);
    };
    const f0 = nes.frame.bind(nes);
    nes.frame = function () {
      const r = f0(); AU.frames++;
      if (ppu.f_spVisibility) {
        const cnt = new Uint8Array(240), m = ppu.spriteMem, tall = ppu.f_spriteSize ? 16 : 8;
        for (let i = 0; i < 64; i++) { const y = m[i * 4] + 1; if (y >= 240) continue; for (let k = 0; k < tall && y + k < 240; k++) cnt[y + k]++; }
        let o = 0; for (let y = 0; y < 240; y++) if (cnt[y] > 8) o++;
        if (o) { AU.over8f++; AU.over8 += o; const k = '>8 sprites : app=' + cpu.mem[self.appAddr] + ' scr=' + cpu.mem[self.scrAddr] + (self.labels['_cer'] !== undefined ? ' cer=' + cpu.mem[self.labels['_cer']] : '') + (self.labels['_npl'] !== undefined ? ' npl=' + cpu.mem[self.labels['_npl']] : '') + ' rot=' + (self.labels['_spr_rot'] !== undefined ? (cpu.mem[self.labels['_spr_rot']] ? 1 : 0) : '?'); if (!AU.v.has(k)) { let ex = ''; for (let y = 0; y < 240 && !ex; y++) if (cnt[y] > 8) { const l = []; for (let i = 0; i < 64; i++) { const yy = m[i * 4] + 1; if (yy <= y && y < yy + tall) l.push(m[i * 4 + 3] + ':' + m[i * 4 + 1].toString(16)); } ex = ' | ligne ' + y + ' : ' + l.join(' '); } AU.ex = AU.ex || new Map(); AU.ex.set(k, ex); } AU.v.set(k, (AU.v.get(k) || 0) + 1); }
      }
      return r;
    };
    if (!globalThis.__AUDIT_HOOK) {
      globalThis.__AUDIT_HOOK = true;
      process.on('exit', () => {
        const fs2 = fs, out = process.env.AUDIT;
        const lines = [`trames ${AU.frames} ; images avec plus de 8 sprites sur une ligne : ${AU.over8f} (${AU.over8} lignes)`];
        for (const [k, n] of [...AU.v].sort((a, b) => b[1] - a[1])) lines.push(n + '\t' + k + ((AU.ex && AU.ex.get(k)) || ''));
        fs2.appendFileSync(out === '1' ? 'audit.txt' : out, lines.join('\n') + '\n');
      });
    }
  }
  // Dessin de l'image : coupé, l'émulation va ~1,5 fois plus vite (le décor
  // n'est plus dessiné pixel par pixel). Le jeu n'en dépend pas : il ne lit
  // jamais le « sprite 0 » (seul le bit de fin d'image de PPUSTATUS) ; la RAM
  // reste identique à l'octet près (vérifié sur 4000 trames de match).
  // frameBuf et screenshot() demandent le dessin : setRender(true) d'abord.
  setRender(on) {
    const ppu = this.nes.ppu;
    ppu.renderBgScanline = on ? this._rbg : function () {};
    ppu.renderFramePartially = on ? this._rfp : function () {};
    this.rendering = on;
  }
  addr(sym) {
    const a = this.labels['_' + sym] ?? this.labels[sym];
    if (a === undefined) throw new Error('symbole inconnu : ' + sym);
    return a;
  }
  peek(sym, off = 0) { return this.nes.cpu.mem[this.addr(sym) + off]; }
  peek16(sym, off = 0) { return this.peek(sym, off) | (this.peek(sym, off + 1) << 8); }
  peekS16(sym, off = 0) { const v = this.peek16(sym, off); return v >= 0x8000 ? v - 0x10000 : v; }
  poke(sym, v, off = 0) { this.nes.cpu.mem[this.addr(sym) + off] = v & 0xFF; }
  down(btn, pad = 1) { this.nes.buttonDown(pad, BTN[btn]); this.held[pad - 1].add(btn); }
  up(btn, pad = 1) { this.nes.buttonUp(pad, BTN[btn]); this.held[pad - 1].delete(btn); }
  releaseAll() { for (const p of [1, 2]) for (const b of [...this.held[p - 1]]) this.up(b, p); }
  run(n = 1, each) {
    for (let i = 0; i < n; i++) {
      this.nes.frame(); this.frames++;
      // (intro « Londres 1903 » en cours, $0100 bit 7) : aucune écriture d'office,
      // les variables du jeu en RAM de cartouche y recouvrent le code de l'intro
      if (this.nes.cpu.mem[0x100] & 0x80) { if (each) each(this); continue; }
      if (this.cerAddr !== undefined) this.nes.cpu.mem[this.cerAddr] = this.cerSkip ? 1 : 0;
      if (this.tvSkip && this.tvAddr !== undefined) { this.nes.cpu.mem[this.tvAddr] = 0; this.nes.cpu.mem[this.tvAddr + 1] = 0; }
      if (this.bandSkip && this.bandHold !== undefined && this.human()) {
        const m = this.nes.cpu.mem;
        if (m[this.bandHold] === 1) { m[this.bandDis] = 1; m[this.bandHold] = 0; }
        if (m[this.labels['_cer']] === 5) m[this.bandHold] = 2;   /* (2.75 : assis, statistiques passées d'office) */
        if (m[this.labels['_cer']] === 5 && m[this.labels['_brk_pend']] === 1 && m[this.labels['_st_t']] === 8) m[this.labels['_brk_pend']] = 2;   /* (2.77 : bandeau du set validé d'office) */
      }
      if ((this.customSkip || this.pickSkip) && this.scrAddr !== undefined) {
        const m = this.nes.cpu.mem;
        /* (3.75 : START sur les deux manettes : la page TON JOUEUR du joueur 2 ne lit que la manette 2) */
        if (this._cuPress) { this.nes.buttonUp(1, BTN.START); if (!this.held[1].has('START')) this.nes.buttonUp(2, BTN.START); this._cuPress = false; }
        else if (((this.customSkip && m[this.scrAddr] === 13) || (this.pickSkip && m[this.scrAddr] === 15)) && m[this.appAddr] === 0 && !this.held[0].has('START')) { this.nes.buttonDown(1, BTN.START); this.nes.buttonDown(2, BTN.START); this._cuPress = true; }
        if (this.labels['_pk_off'] !== undefined) m[this.labels['_pk_off']] = this.pickSkip ? 1 : 0;   /* (2.76 : pages de choix sautées, comme avant) */
      }
      // (2.76) tirage au sort : le gagnant humain choisit de servir (A, sur
      // ses deux manettes possibles), sauf pour les tests qui le regardent
      if (this.tossSkip && this.cerAddr !== undefined && this.appAddr !== undefined) {
        const m = this.nes.cpu.mem;
        if (this._tsPress) { this.nes.buttonUp(1, BTN.A); this.nes.buttonUp(2, BTN.A); this._tsPress = false; }
        else if (m[this.appAddr] === 1 && (m[this.labels['_cer']] === 11 || m[this.labels['_cer']] === 13) && !this.held[0].has('A')) { this.nes.buttonDown(1, BTN.A); this.nes.buttonDown(2, BTN.A); this._tsPress = true; }
      }
      // (3.95) écran « JEU SET ET MATCH » (fincard.c) : titre dans deco_str, défilement vertical 160
      if (this.cardSkip && this.labels['_deco_str'] !== undefined) {
        const m = this.nes.cpu.mem, d = this.labels['_deco_str'];
        if (this._fcPress) { this.nes.buttonUp(1, BTN.A); this._fcPress = false; }
        else if (m[d] === 0x4A && m[d + 1] === 0x45 && m[d + 2] === 0x55 && m[d + 4] === 0x53 && m[this.labels['_scroll_y']] === 160 && !this.held[0].has('A')) { this.nes.buttonDown(1, BTN.A); this._fcPress = true; }
      }
      if (each) each(this);
    }
  }
  // un joueur à la manette (seul cas où le bandeau attend indéfiniment)
  human() { const c = this.labels['_cfg'], n = this.nes.cpu.mem[this.labels['_npl']]; for (let i = 0; i < n; i++) if (this.nes.cpu.mem[c + 2 + i] !== 2) return true; return false; }
  tap(btn, pad = 1, hold = 3, after = 6) { this.down(btn, pad); this.run(hold); this.up(btn, pad); this.run(after); }
  // texte affiché à l'écran (table des noms $2000)
  text(x, y, len) {
    let t = '';
    // police surlignée des menus ($60-$9F) : lue comme le texte normal
    // (2.96) écran des réglages : les tuiles de la balle de fond (extra2.c,
    // mb_on) sont lues comme des espaces
    if (this._mbSlots === undefined) {
      this._mbSlots = new Set();
      const a = this.labels['_mb_id'];
      // (mb_id est en banque 30 : lu dans la ROM)
      const b = this.labels['_mb_chr'];
      if (a !== undefined && b !== undefined && b > a && b - a <= 128) { const r = this.nes.rom.rom[30]; for (let i = 0; i < b - a; i++) this._mbSlots.add(r[a - 0x8000 + i]); this._mbSlots.add(1); }   // (3.71 : $01, intérieur de la tête de rat)
    }
    const mbOn = this.labels['_mb_on'] !== undefined && this.nes.cpu.mem[this.labels['_mb_on']];
    for (let i = 0; i < len; i++) {
      let c = this.nes.ppu.vramMem[0x2000 + y * 32 + x + i];
      if (mbOn && this._mbSlots.has(c)) c = 0x20;
      t += String.fromCharCode(c >= 0x61 && c < 0xA0 ? c - 0x40 : c);
    }
    return t;
  }
  screenshot(file) {
    if (!this.rendering) throw new Error('screenshot : dessin coupé (setRender(true) avant de jouer les trames)');
    const png = new PNG({ width: 256, height: 240 });
    for (let i = 0; i < 256 * 240; i++) {
      const c = this.frameBuf[i];
      png.data[i * 4] = c & 0xFF; png.data[i * 4 + 1] = (c >> 8) & 0xFF;
      png.data[i * 4 + 2] = (c >> 16) & 0xFF; png.data[i * 4 + 3] = 255;
    }
    fs.mkdirSync(path.dirname(file), { recursive: true });
    fs.writeFileSync(file, PNG.sync.write(png));
  }
}
export { Emu, BTN };
