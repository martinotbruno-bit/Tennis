// Royal Martinot — tests de validation sur émulateur (jsnes).
// Usage : node emu_test.mjs ../build/royal_martinot.nes
import fs from 'fs';
import { Emu } from './emu.mjs';
import { fcall } from '../tools/equiv/fcall.mjs';

const ARGS = process.argv.slice(2);
// (3.15) contrôle des règles du vrai matériel pendant toute la suite (emu.mjs) :
// aucune écriture VRAM, copie ou accès aux sprites pendant le dessin de l'image
process.env.AUDIT ||= '/dev/null';
const rom = ARGS.find(a => !a.startsWith('--')) ?? '../build/royal_martinot.nes';
// Sélection des sections (voir tests/run_tests.mjs) :
//   --only=bande,plongeon   sections dont le nom contient l'un de ces mots
//   --sections=0,4,7        sections par numéro (exécution en parallèle)
//   --list                  liste des sections, sans rien exécuter
const opt = (k) => { const a = ARGS.find(x => x.startsWith('--' + k + '=')); return a ? a.slice(k.length + 3) : null; };
const ONLY = (opt('only') ?? '').toLowerCase().split(',').map(t => t.trim()).filter(Boolean);
const SECTIONS = opt('sections') !== null ? new Set(opt('sections').split(',').filter(Boolean).map(Number)) : null;
const LIST = ARGS.includes('--list');
const MARK = !!process.env.TEST_MARKS;              // repères pour run_tests.mjs
let secIdx = -1, secT0 = 0;
function secEnd() { if (MARK && secT0) console.log(`\u00a7T ${secIdx} ${((Date.now() - secT0) / 1000).toFixed(1)}`); secT0 = 0; }
function sec(name) {
  secEnd();
  ++secIdx;
  if (LIST) { console.log(`${secIdx}\t${name}`); return false; }
  const n = name.toLowerCase();
  const run = (!SECTIONS || SECTIONS.has(secIdx)) && (!ONLY.length || ONLY.some(t => n.includes(t)));
  if (run) { if (MARK) console.log(`\u00a7S ${secIdx}`); secT0 = Date.now(); }
  return run;
}
let fails = 0, passes = 0;
function check(cond, msg) {
  if (cond) { passes++; console.log('  ok   ' + msg); }
  else { fails++; console.log('  ECHEC ' + msg); }
}
const AS = { SCREENS: 0, MATCH: 1, MANUAL: 2 };
const SS = { TITLE: 0, MENU: 1, RESULTS: 2, PRESENT: 3, COMP: 4, CODE: 5, PALMARES: 6, TRAIN_RES: 7, COMP_END: 8, SETBREAK: 9, CUSTOM: 13, CHAMP: 14, PICK: 15, PODW: 17 };
const O = { MODE: 1, TYPE: 2, P1: 3, P2: 4, LEVEL: 5, SURF: 6, ENV: 7, COND: 8, FMT: 9, REPLAY: 10, COMP: 11,
            CSIZE: 12, CPROG: 13, CVAR: 14, EX: 15, SIDE: 16, SPEED: 17, SPIN: 18, COUNT: 19, CPART: 20, GSPEED: 21, SOUND: 22, FATIG: 23, VIEW: 24, CAREER: 25, MARK: 26 };
const MODE = { P1: 0, P2: 1, TEAM: 2, COMP: 3, TRAIN: 4, DEMO: 5 };
const CFG = { CTRL: 2, LEVEL: 10, GAMES: 17, REPLAYS: 19 };

// démarrage : la séquence d'ouverture est passée avec START, puis écran titre
function boot(render = false) { const e = new Emu(rom); e.setRender(render); seedHook(e); e.run(40); e.tap('START', 1, 1, 0); e.run(45); e.poke('opt_val', 0, 24); return e; }   /* (3.58 : perspective par défaut ; les tests fixent VUE eux-mêmes, à plat sauf mention) */
// Le hasard du jeu (tirage au sort, trajectoires de l'ordinateur) dépend des
// trames : la moindre trame de plus dans un menu changeait les matchs des
// tests. La graine est donc fixée à l'appui qui lance le match (A sur la
// présentation ou l'image du tournoi, START sur les réglages) : chaque
// match des tests se déroule toujours de la même façon.
const SEED = Number(process.env.SEED) || 0x5A3C;   /* (3.42 : 0 bloquerait le générateur ; vide : graine par défaut) */
function seedHook(e) {
  const down = e.down.bind(e), run = e.run.bind(e);
  let pending = false;
  // (4.00) compétition à plusieurs humains : l'étape, le survol, la
  // présentation et les résultats n'écoutent que la manette du joueur dont
  // c'est le tour (joueurs 2 et 4 : manette 2) ; le banc appuie avec elle
  const up = e.up.bind(e), redir = {};
  const turnPad = (pad) => pad === 1 && e.peek('app_state') === 0 && [2, 3, 4, 12].includes(e.peek('scr_state')) && e.peek('opt_val', 1) === 3 && e.peek('c_nh') > 1 && (e.peek('c_me') & 1) && !e.rawPads ? 2 : pad;
  e.down = (btn, pad = 1) => {
    const st = e.peek('scr_state');
    if (pad === 1 && e.peek('app_state') === 0 && ((btn === 'A' && (st === 3 || st === 10)) || (btn === 'START' && st === 1))) pending = true;
    redir[btn] = turnPad(pad);
    down(btn, redir[btn]);
  };
  e.up = (btn, pad = 1) => { up(btn, pad === 1 && redir[btn] ? redir[btn] : pad); delete redir[btn]; };
  // (après la trame où l'appui est lu : il y mêle l'instant de l'appui)
  e.run = (n = 1, each) => {
    if (!pending) return run(n, each);
    run(1, each); e.poke('rand_seed', SEED & 255, 0); e.poke('rand_seed', SEED >> 8, 1); pending = false;
    if (n > 1) return run(n - 1, each);
  };
}
const scr = (e) => e.peek('scr_state');
const app = (e) => e.peek('app_state');
// (attend le titre, puis l'écran des réglages : la durée des transitions varie)
function toMenu(e) {
  for (let i = 0; i < 30 && e.peek('scr_state') !== 0; i++) e.run(1);
  e.tap('START');
  // (10 trames comme avant si l'écran est prêt : le hasard du tirage au sort dépend des trames)
  let n = 0;
  for (; n < 60 && e.peek('scr_state') !== 1; n++) e.run(1);
  e.run(Math.max(10 - n, 2));
}
// ligne du menu où se trouve une option (la liste dépend du mode)
// rangée de la ligne i des réglages (liste centrée, version 2.60)
const menuY = (e, i) => 5 + ((17 - e.peek('nvis')) >> 1) + i;   /* (3.95 : rangées 5 à 21) */
function rowOf(e, o) { for (let i = 0; i < e.peek('nvis'); i++) if (e.peek('vis', i) === o) return i; return -1; }
function setOpts(e, opts) { for (const [k, v] of Object.entries(opts)) e.poke('opt_val', v, O[k]); }
// depuis le titre : configure et lance (présentation -> A si nécessaire)
function startWith(e, opts) {
  toMenu(e); setOpts(e, opts); e.tap('START');
  // certains écrans (classements) se construisent en plusieurs trames
  for (let n = 0; n < 90 && app(e) === AS.SCREENS && scr(e) === SS.MENU; n++) e.run(1);
  // (2.75) compétition : écran du joueur personnalisé, passé avec START ;
  // (2.76) pages de choix (joueurs, lieu, surface), passées avec START
  passCustom(e);
  // bande-annonce du Grand Martinot (passée par le banc d'essai), puis l'annonce
  if (app(e) === AS.SCREENS && scr(e) === 11) runUntil(e, () => scr(e) !== 11, 120);
  e.run(10);
  // le court se charge sur quelques trames (fondu, décor, copie des tribunes)
  if (app(e) === AS.SCREENS && scr(e) === SS.PRESENT) { e.tap('A'); runUntil(e, () => app(e) === AS.MATCH, 60); e.run(2); }
}
function passCustom(e) {
  // (Emu.customSkip appuie sur START à chaque page : on attend la fin)
  // (2.76) puis les pages de choix illustrées (Emu.pickSkip : START aussi)
  for (let n = 0; n < 300 && app(e) === AS.SCREENS && (scr(e) === SS.CUSTOM || scr(e) === SS.MENU || scr(e) === SS.PICK); n++) e.run(1);
}
// (2.76) pages de choix : depuis les réglages, START puis A jusqu'à la page
// dont le titre (rangées 0 à 2) contient « mot » ; START du banc coupé
function toPick(e, mot) {
  e.pickSkip = false; e.run(1);   /* (pk_off remis à 0 avant l'appui) */
  e.tap('START');
  runUntil(e, () => scr(e) === SS.PICK, 120); e.run(40);
  for (let k = 0; k < 6; k++) {
    if ([0, 1, 2].some(y => e.text(0, y, 32).includes(mot))) return true;
    e.tap('A'); e.run(40);
  }
  return false;
}
function openOpts(e) { e.poke('cursor', rowOf(e, 28)); e.tap('A'); e.run(30); }   /* (3.05 : OPTIONS = 28, après MARQUE) */
// (3.02) jeu décisif forcé : tant que le 3e jeu n'est pas joué, 40-0 remis à
// chaque service (sans quoi le hasard des échanges peut mener à de longues
// égalités et le changement de côté attendu n'arrive pas)
function rePoke(e) { return () => { if (e.peek('ms') === 0 && !e.peek('cer') && e.peek('sc_games', 0) + e.peek('sc_games', 1) === 2) { e.poke('sc_points', 3, 0); e.poke('sc_points', 0, 1); } }; }
function allCpu(e) { const c = e.addr('cfg'); for (let i = 0; i < 4; i++) e.nes.cpu.mem[c + CFG.CTRL + i] = 2; }
// Attentes à plafond adaptatif : chaque appel (repéré par sa ligne) retient
// le nombre de trames qu'il a pris quand il a abouti (until_frames.json) ; son
// plafond devient le double de ce maximum habituel (600 trames au moins, et
// jamais plus que le plafond écrit dans le test). Une attente qui ne vient pas
// échoue donc en quelques secondes au lieu de dérouler 10 à 30 minutes de jeu.
// UNTIL_FULL=1 : plafonds écrits dans le test (après un changement du jeu qui
// allonge une séquence, pour réapprendre les durées).
const UNTIL_FILE = new URL('./until_frames.json', import.meta.url);
let untilKnown = {};
try { untilKnown = JSON.parse(fs.readFileSync(UNTIL_FILE, 'utf8')); } catch { untilKnown = {}; }
const untilSeen = {};
// (clé : le texte de la ligne de l'appel, et non son numéro, qui change dès
// qu'on ajoute un test plus haut)
const SRC_LINES = fs.readFileSync(new URL(import.meta.url), 'utf8').split('\n');
function callSite() {
  const l = (new Error().stack || '').split('\n').find(s => s.includes('emu_test.mjs') && !s.includes('runUntil') && !s.includes('callSite'));
  const m = l && l.match(/emu_test\.mjs:(\d+)/);
  return m ? SRC_LINES[Number(m[1]) - 1].trim().slice(0, 160) : '?';
}
function runUntil(e, pred, max, each) {
  const site = callSite(), known = untilKnown[site];
  const cap = (!process.env.UNTIL_FULL && known !== undefined) ? Math.min(max, Math.max(600, known * 2)) : max;
  let n = 0;
  while (!pred() && n < cap) { if (each) each(); e.run(1); n++; }
  if (n < cap) { if (!(untilSeen[site] >= n)) untilSeen[site] = n; return true; }
  if (cap < max) console.log(`  (attente arrêtée à ${cap} trames, d'habitude ${known} au plus : ${site.slice(0, 70)})`);
  return false;
}
function untilSave() {
  if (!Object.keys(untilSeen).length) return;
  let cur = {};
  try { cur = JSON.parse(fs.readFileSync(UNTIL_FILE, 'utf8')); } catch { cur = {}; }
  for (const [k, v] of Object.entries(untilSeen)) if (!(cur[k] >= v)) cur[k] = v;
  const tmp = UNTIL_FILE.pathname + '.' + process.pid;
  fs.writeFileSync(tmp, JSON.stringify(cur, null, 0)); fs.renameSync(tmp, UNTIL_FILE.pathname);
}
let spChecks = 0;
function spOk(e) {
  const wf = e.addr('wait_frame'), pc = e.nes.cpu.REG_PC + 1;
  if (pc < wf || pc > wf + 16) return true;
  spChecks++;
  return e.peek16('sp') === 0x0800;
}
const P = (e, n, i = 0) => e.peekS16(n, i * 2) / 64;
// joueur robot de l'équipe 1 (manette 1) : se place à côté de la balle et frappe
function botStep(e, btns = ['A']) {
  e.releaseAll();
  const ms = e.peek('ms');
  if (e.peek('sc_server') === 0 && e.peek('cfg', 0) === 0) {
    // service du joueur : lancer puis frappe au sommet
    if (ms === 0 && (e.frames % 16) === 0) { e.down('A'); return; }
    if (ms === 1) { if (e.peekS16('bvz') <= 0) e.down('B'); return; }
  }
  if (ms !== 2 || e.peek('hitter') !== 1) return;
  // en match, le robot laisse filer les échanges trop longs (sinon matchs interminables)
  if (e.peek('cfg', 0) === 0 && e.peek('rally_hits') >= 9) return;
  const px = P(e, 'plx'), py = P(e, 'ply'), b = e.peek('bounces');
  const tx = b === 0 ? e.peekS16('land_x') + e.peekS16('bvx') * 12 / 64 : P(e, 'bx') + e.peekS16('bvx') * 6 / 64;
  const ty = b === 0 ? e.peekS16('land_y') + e.peekS16('bvy') * 12 / 64 : P(e, 'by') + e.peekS16('bvy') * 6 / 64;
  const gx = tx + (px < tx ? -10 : 10);
  const near = Math.abs(P(e, 'by') - py) < 40;
  if (!near) {
    if (gx < px - 2) e.down('LEFT'); else if (gx > px + 2) e.down('RIGHT');
    if (ty < py - 2) e.down('UP'); else if (ty > py + 2) e.down('DOWN');
  }
  if (near && (b >= 1 || e.peek('cfg', 21) === 4)) {
    // bouton d'abord ; la direction seulement au dernier moment (sinon on s'éloigne)
    e.down(btns[0]);
    if (btns[1] && Math.abs(P(e, 'by') - py) < 22) e.down(btns[1]);
  }
}

// utilitaires partagés par plusieurs sections
function fullMatch(label, opts, maxFrames, extra) {
  const e = boot(); startWith(e, opts); allCpu(e);
  if (extra) extra(e);
  let lastMs = '', prevMs = -1, same = 0, worst = 0, spGood = true, replays = 0;
  const ok = runUntil(e, () => {
    const m = e.peek('ms');
    if (m === 5 && prevMs !== 5) replays++;
    prevMs = m;
    // blocage = ni l'état du match, ni la balle, ni les joueurs ne changent
    // (pendant le ralenti et sa mise en valeur, l'image bouge : sprites et temps de la séquence)
    const sig = m + ',' + e.peek16('bx') + ',' + e.peek16('by') + ',' + e.peek16('plx') + ',' + e.peek16('plx', 2)
      + (m === 5 ? ',' + e.peek('hl_t') + ',' + e.nes.cpu.mem[0x200] + ',' + e.nes.cpu.mem[0x203] + ',' + e.nes.cpu.mem[0x204] : '');
    if (sig === lastMs) { same++; worst = Math.max(worst, same); } else { same = 0; lastMs = sig; }
    // (pendant la construction d'un écran, la pile C contient l'argument de
    // screens_enter : contrôle seulement pendant le match)
    // (ni pendant un gros plan ou un zoom du ralenti : leurs constructions durent plusieurs trames)
    if ((e.frames & 255) === 0 && app(e) === AS.MATCH && !e.peek('hl_mode') && !spOk(e)) spGood = false;
    return app(e) === AS.SCREENS;
  }, maxFrames);
  e.run(60);   // l'écran de résultats se construit sur quelques trames
  const pts = e.peek('st_points', 0) + e.peek('st_points', 1);
  check(ok && scr(e) === SS.RESULTS, `${label} : match terminé en ${(e.frames / 3600).toFixed(1)} min (${pts} points)`);
  const g = [e.peek('sc_hist', 0), e.peek('sc_hist', 1)];
  check(e.peek('sc_over') === 1 && Math.max(...g) >= e.peek('cfg', CFG.GAMES) && Math.abs(g[0] - g[1]) >= 1,
    `${label} : score final valide (${g[0]}-${g[1]})`);
  check(worst < 600 && spGood && spOk(e), `${label} : ni blocage (immobilité max ${worst} trames) ni pile corrompue`);
  return { e, replays };
}

const SURF = ['terre', 'gazon', 'dur', 'moquette', 'plage', 'glace'];

const ENV = ['stade', 'club', 'salle'];

const COND = ['jour', 'nuit', 'pluie'];

let totalReplays = 0;

const EXN = ['frappes', 'déplacements', 'régularité', 'précision', 'volée', 'service', 'joueur fixe', 'personnalisé', 'tutoriel', 'placement'];

const litScr = (e) => e.peek('ppu_mask') !== 0 && e.peek('fade_lvl') === 0;

const skipIntro = (e) => {
  runUntil(e, () => litScr(e), 90);
  if (scr(e) === 10) { e.tap('A'); runUntil(e, () => scr(e) !== 10 && litScr(e), 120); }
};

// de l'écran d'étape au match : présentation, A, puis (premier tour d'un
// tournoi du Grand Martinot) l'image du tournoi, juste avant le match, A.
// Renvoie la fanfare et les textes de l'image (0 / '' sans image).
// jusqu'à l'affiche VS ; avant une finale, le survol du stade (2.73) est passé avec A
function toPresent(e, max) {
  runUntil(e, () => scr(e) === SS.PRESENT || scr(e) === 12, max);
  if (scr(e) === 12) { e.run(10); e.tap('A'); runUntil(e, () => scr(e) === SS.PRESENT, 120); }
}
// (3.74) image du tournoi (premier tour d'un tournoi du Grand Martinot),
// avant le tableau : relève fanfare et textes, puis A (0 / '' sans image)
function gmImage(e) {
  const row = (y) => e.text(0, y, 32).replace(/\0/g, ' ').trim();
  runUntil(e, () => litScr(e), 120);
  const ann = { mus: 0, name: '', rank: '', head: '', tiles: 0 };
  if (app(e) === AS.SCREENS && scr(e) === 10) {
    const rom2 = e.nes.rom.rom[2];
    for (let i = 0x600; i < 0x1000; i++) if (e.nes.ppu.vramMem[i] !== rom2[i]) ann.tiles++;
    Object.assign(ann, { mus: e.peek('music_cur'), name: row(4), rank: row(23), head: row(2) });
    e.run(20); ann.pal = [e.nes.ppu.vramMem[0x3F01], e.nes.ppu.vramMem[0x3F03]];   /* (3.68) texte, après le fondu : ombre, lettre */
    e.tap('A'); runUntil(e, () => scr(e) !== 10 && litScr(e), 120);
  }
  return ann;
}
function toMatch(e) {
  const row = (y) => e.text(0, y, 32).replace(/\0/g, ' ').trim();
  e.tap('A'); runUntil(e, () => scr(e) === SS.PRESENT || scr(e) === 12, 60);
  if (scr(e) === 12) { e.run(10); e.tap('A'); runUntil(e, () => scr(e) === SS.PRESENT, 120); }   /* finale : survol du stade (2.73), A passe */
  e.run(3); e.tap('A');
  runUntil(e, () => app(e) === AS.MATCH || (scr(e) === 10 && litScr(e)), 120);
  const ann = { mus: 0, name: '', rank: '', head: '', tiles: 0 };
  if (app(e) !== AS.MATCH && scr(e) === 10) {
    const rom2 = e.nes.rom.rom[2];
    for (let i = 0x600; i < 0x1000; i++) if (e.nes.ppu.vramMem[i] !== rom2[i]) ann.tiles++;
    Object.assign(ann, { mus: e.peek('music_cur'), name: row(4), rank: row(23), head: row(2) });
    e.run(20); ann.pal = [e.nes.ppu.vramMem[0x3F01], e.nes.ppu.vramMem[0x3F03]];   /* (3.68) texte, après le fondu : ombre, lettre */
    e.tap('A'); runUntil(e, () => app(e) === AS.MATCH, 120);
  }
  e.run(30);
  return ann;
}
// (3.50) laisse passer le plan large de la remise des prix, puis n trames du gros plan
function skipWide(e, n = 0) { if (scr(e) === SS.PODW) { runUntil(e, () => scr(e) !== SS.PODW, 400); e.run(n); } }
// (3.53) podium du Grand Martinot / Martinworld Tour : textes de l'entrée de nuit
// (rangée 6 : GRAND CHELEM ou déblocage), puis ceux du gros plan (A) ; (3.54)
// le nom de la compétition est en lettres d'or (tuiles) : « BANDEAU »
function gmPodTxt(e) {
  const txt = () => [...Array(30).keys()].map((y) => e.text(0, y, 32)).join('|');
  let t = txt();
  runUntil(e, () => e.peek('pod_t') > 60, 200); e.tap('A');
  runUntil(e, () => e.peek('gm_st') === 3 && e.peek('pod_t') >= 3 && e.peek('pod_t') < 60, 200);
  const b = e.nes.ppu.vramMem[0x2000 + 4 * 32 + 8];   // (3.54) le nom en lettres d'or (tuiles), au gros plan
  return t + '|' + txt() + (b >= 0x90 && b < 0xA8 ? '|BANDEAU' : '');
}
function playComp(type, opts, wins, wide) {
  const e = boot(); startWith(e, Object.assign({ MODE: MODE.COMP, COMP: type, FMT: 3 }, opts));
  skipIntro(e);
  let matches = 0, code = '';
  const CN = ['TOURNOI', 'POULES', 'CHAMPIONNAT', 'SAISON', 'PERSONNALISE', 'GRAND RATINOT', 'MW RAT TOUR'][type];
  check(scr(e) === SS.COMP && e.peek('c_type') === type && e.text(3, 5, 3).trim() !== '' && e.nes.ppu.vramMem[0x2000 + 64 + 16] !== 0, `${CN} : écran d'étape (titre lisible)`);
  while (scr(e) === SS.COMP && matches < 24) {
    if (matches === 1) code = e.text(10, 22, 15).replace(/ /g, '');
    toMatch(e);
    if (app(e) !== AS.MATCH) break;
    e.chr1 = e.nes.ppu.vramMem.slice(0x1000, 0x2000);   // (3.52) motifs des sprites avant la copie des joueurs agrandis (S_JUMP)
    // victoire forcée du joueur pour parcourir la compétition
    e.poke('sc_winner', wins(matches) ? 0 : 1); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 2);
    runUntil(e, () => app(e) === AS.SCREENS, 60); e.run(20);
    runUntil(e, () => e.peek('ppu_mask') !== 0, 30);   // (3.16 : écran affiché avant l'appui ; sa construction prend une image de plus)
    matches++;
    e.tap('A'); e.run(40);
    skipIntro(e);
  }
  // (3.50) remise des prix : d'abord le plan large sur le court (~250 trames)
  if (!wide) skipWide(e, 40);
  return { e, matches, code };
}

const oamTiles = (e) => { const t = new Set(); for (let i = 0; i < 64; i++) { const y = e.peek('oam_buf', i * 4); if (y < 0xEF) t.add(e.peek('oam_buf', i * 4 + 1)); } return t; };

const msgText = (e) => { let t = ''; for (let i = 0; i < 14; i++) t += String.fromCharCode(e.peek('msg1', i)); return t.trim(); };

if (sec("Séquence d'ouverture (Londres 1903)")) {
console.log("Séquence d'ouverture (Londres 1903)");
{
  // à l'allumage, l'amorce MMC3 appelle la séquence (page haute de la banque 7) :
  // moteur copié en RAM de cartouche (sa NMI en $6000, la nôtre y est
  // aiguillée tant que $0100 bit 7 est levé)
  const e = new Emu(rom), m = e.nes.cpu.mem; e.run(100);
  check((m[0x100] & 0x80) !== 0 && m[0x6000] === 0x48 && e.nes.ppu.f_nmiOnVblank, "à l'allumage : la séquence d'ouverture tourne (moteur en RAM de cartouche, NMI aiguillée)");
  // sans appui : jusqu'au bout, puis le jeu démarre (RAM remise à zéro) et l'écran titre
  let fr = 100; while ((m[0x100] & 0x80) && fr < 13000) { e.run(1); fr++; }
  let z = 0; for (let i = 0x7B00; i < 0x7F80; i++) z |= m[i];   /* (à la sortie : le menu du titre s'en sert ensuite) */
  runUntil(e, () => app(e) === AS.SCREENS && scr(e) === SS.TITLE && e.text(9, 16, 5) === 'JOUER', 300);
  check(fr > 3000 && fr < 13000 && e.text(9, 16, 5) === 'JOUER' && m[0x100] === 0 && z === 0, `séquence complète (${fr} trames) puis écran titre, rien ne reste (tampons $7B00-$7F7F à zéro)`);
}
{
  // START : sortie immédiate, à tout moment (manette lue par la NMI : un appui d'une trame suffit)
  let worst = 0, title = true;
  for (const at of [40, 700, 1600, 2700, 4200, 6000]) {
    const e = new Emu(rom), m = e.nes.cpu.mem; e.run(at); e.tap('START', 1, 1, 0);
    let n = 0; while ((m[0x100] & 0x80) && n < 30) { e.run(1); n++; }
    worst = Math.max(worst, n);
    title = title && runUntil(e, () => app(e) === AS.SCREENS && scr(e) === SS.TITLE && e.text(9, 16, 5) === 'JOUER', 120);
  }
  check(worst < 8 && title, `START : la séquence s'arrête tout de suite (${worst} trames au plus) et le titre arrive`);
}

{
  // aucune écriture de palette pendant que l'image se dessine (rendu coupé,
  // la NES afficherait la couleur écrite : traits de couleur aux transitions)
  const e = new Emu(rom), ppu = e.nes.ppu, mm = e.nes.mmap, w = mm.regWrite.bind(mm), ld = mm.load.bind(mm);
  let latch = 0, hi = 0, adr = 0, bad = 0;
  mm.load = (a) => { if (a === 0x2002) latch = 0; return ld(a); };
  mm.regWrite = (a, v) => {
    if (a === 0x2006) { if (!latch) { hi = v; latch = 1; } else { adr = ((hi & 0x3F) << 8) | v; latch = 0; } }
    if (a === 0x2007) { if (adr >= 0x3F00 && ppu.scanline >= 21 && ppu.scanline <= 260) bad++; adr = (adr + 1) & 0x3FFF; }
    return w(a, v);
  };
  e.run(1300); e.tap('START'); e.run(60); e.tap('START'); e.run(40); e.tap('DOWN'); e.run(3);
  for (let i = 0; i < 6; i++) { e.tap('RIGHT'); e.run(12); }
  e.tap('UP'); e.run(3); e.tap('START'); e.run(100); e.tap('A'); e.run(200);
  check(bad === 0, `séquence d'ouverture, menus, transitions : palette toujours écrite hors de l'affichage (${bad} écriture(s) fautive(s))`);
}

}
if (sec('Démarrage et cartouche MMC3')) {
console.log('Démarrage et cartouche MMC3');
{
  const e = boot();
  check(app(e) === AS.SCREENS && scr(e) === SS.TITLE, 'écran titre affiché');
  const r = e.peek16('region_cnt');
  check(r > 1700 && r < 1970 && e.peek('is_pal') === 0, `détection NTSC (compteur ${r})`);
  const f = e.peek('frame_cnt'); e.run(10);
  check(((e.peek('frame_cnt') - f) & 255) === 10, 'NMI à chaque trame');
  check(e.peek('cur_bank') === 1, 'banque des écrans active sur le titre');
  // motifs copiés en CHR-RAM : la tuile 'A' de la police n'est pas vide
  const v = e.nes.ppu.vramMem; let nz = 0; for (let i = 0; i < 16; i++) nz += v[0x41 * 16 + i];
  check(nz > 0, 'police chargée en CHR-RAM depuis la banque 2');
  check(e.text(9, 16, 5) === 'JOUER', 'menu du titre affiché');
  // cartouche MMC3 (version 2.62) : en-tête, et banque de 16 Ko n = blocs de 8 Ko 2n ($8000) et 2n + 1 ($A000)
  const fs = await import('fs'); const hdr = fs.readFileSync(rom).subarray(0, 8);
  check(hdr[4] === 32 && hdr[5] === 0 && ((hdr[6] >> 4) | (hdr[7] & 0xF0)) === 4 && (hdr[6] & 2) === 2, `en-tête : MMC3 (mapper 4), 512 Ko, CHR-RAM, sauvegarde (${[...hdr].map(b => b.toString(16)).join(' ')})`);
  let okb = true;
  for (const b of [1, 4, 9, 13, 20, 30]) {
    e.nes.cpu.mem[e.addr('cur_bank')] = 0;
    // set_bank(b) appelé comme par le jeu : on écrit les registres comme lui
    e.nes.mmap.write(0x8000, 6); e.nes.mmap.write(0x8001, b * 2); e.nes.mmap.write(0x8000, 7); e.nes.mmap.write(0x8001, b * 2 + 1);
    const bank = e.nes.rom.rom[b];
    for (const off of [0x0000, 0x1FF0, 0x2000, 0x3F00]) if (e.nes.mmap.load(0x8000 + off) !== bank[off]) okb = false;
  }
  check(okb, 'banques de 16 Ko en deux blocs de 8 Ko ($8000, $A000)');
}

}
if (sec("Mode d'emploi")) {
console.log("Mode d'emploi");
{
  const e = boot();
  e.tap('UP'); e.tap('UP'); e.tap('A'); e.run(10);   /* (3.90 : MODE D'EMPLOI, 4e onglet) */
  check(app(e) === AS.MANUAL && e.peek('cur_bank') === 4, "le mode d'emploi s'ouvre (banque 4)");
  check(e.text(2, 4, 9) === 'COMMANDES' && e.text(25, 25, 5) === ' 1/13' && e.nes.ppu.vramMem[0x2000 + 2 * 32 + 1] === 0xA4 && e.nes.ppu.vramMem[0x2000 + 24 * 32 + 1] === 0xA2, 'page 1 : commandes ; (3.84) titre doré aux rangées 2-3 (3.95 : étoile, pas de filet dessous), filet du bas, numéro de page en bas');
  for (let i = 0; i < 12; i++) { e.tap('RIGHT'); e.run(5); }
  check(e.peek('page') === 12 && e.text(2, 4, 8) === 'CONSEILS', '13 pages consultables');
  e.tap('RIGHT'); e.run(5);
  check(e.peek('page') === 0, 'navigation circulaire');
  e.tap('B'); e.run(10);
  check(app(e) === AS.SCREENS && scr(e) === SS.TITLE, 'B revient au titre');
}

}
if (sec('Menu de configuration')) {
console.log('Menu de configuration');
{
  const e = boot(); toMenu(e);
  check(scr(e) === SS.MENU && e.peek('nvis') === 6, 'configuration match : 6 lignes (COMMENCER, MODE, JEU, NIVEAU, FORMAT, OPTIONS ; joueurs, lieu, surface et météo sur des pages)');
  e.tap('DOWN'); e.tap('RIGHT'); e.tap('RIGHT'); e.run(5);
  check(e.peek('opt_val', O.MODE) === MODE.COMP && e.peek('opt_val', O.CAREER) === 0 && e.peek('nvis') === 8, 'mode compétition : lignes adaptées (COMPETITION, JEU, HUMAINS)');
  e.tap('RIGHT'); e.run(5);
  check(e.peek('opt_val', O.MODE) === MODE.COMP && e.peek('opt_val', O.CAREER) === 1 && e.peek('nvis') === 7 && e.text(16, menuY(e, 1), 15) === 'SAISON MONDIALE' && e.text(16, menuY(e, 2), 12) === 'JANV : CHELE', 'mode SAISON MONDIALE (3.94, à la place de la carrière) : en simple, sans JEU, HUMAINS 1 ou 2 ; l\'étape du calendrier (« JANV : CHELEM »)');
  e.tap('RIGHT'); e.run(5);
  check(e.peek('opt_val', O.MODE) === MODE.TRAIN && e.peek('nvis') === 4, 'mode entraînement : lignes adaptées');
  openOpts(e);
  const ov = [...Array(e.peek('nvis')).keys()].map(i => e.peek('vis', i)).join(',');
  e.tap('B'); e.run(30);
  check(ov === '0,21,24,33,22,34,29' &&   /* (3.71 : TREMBLEMENT, 33 ; 3.94f : EFFACER LES DONNÉES, 34) */  e.peek('menu_pg') === 0 && e.peek('vis', e.peek('cursor')) === 28 && scr(e) === SS.MENU,
    `page OPTIONS (${ov}) : B revient aux réglages, curseur sur OPTIONS`);
  e.tap('B'); e.run(10);   // (les tuiles des personnages, remplacées par les portraits, sont rechargées)
  check(scr(e) === SS.TITLE, 'B revient au titre');
}

}
if (sec('Mode en équipe (double)')) {
console.log('Mode en équipe (double)');
{
  const e = boot(); toMenu(e); setOpts(e, { MODE: MODE.TEAM, TYPE: 0, CPART: 1 }); e.tap('B'); e.run(5); toMenu(e);
  check(e.peek('nvis') === 6 && rowOf(e, O.TYPE) < 0 && e.text(3, menuY(e, 2), 7) === 'FORMULE' && e.text(16, menuY(e, 2), 8) === 'ENSEMBLE', '2 JOUEURS ENSEMBLE : pas de ligne JEU ; ligne FORMULE (le partenaire : sur la page des joueurs)');
  e.tap('START'); runUntil(e, () => scr(e) === SS.PRESENT && litScr(e), 90);
  check(e.text(3, 2, 15) === 'MATCH DE DOUBLE' && e.text(2, 21, 11) === '+ MANETTE 2', 'toujours un double, manette 2 partenaire');
  e.tap('A'); e.run(30);
  const c = e.addr('cfg');
  check(e.nes.cpu.mem[c + 1] === 1 && e.nes.cpu.mem[c + 2] === 0 && e.nes.cpu.mem[c + 4] === 1 && e.nes.cpu.mem[c + 3] === 2,
    'manettes 1 et 2 dans la même équipe face à deux joueurs CPU');
  check(e.nes.cpu.mem[c + 8] === e.peek('opt_val', O.P2), 'PARTENAIRE = personnage de la manette 2');
}
{
  const e = boot(); toMenu(e); setOpts(e, { MODE: MODE.TEAM, CPART: 0 }); e.tap('START'); runUntil(e, () => scr(e) === SS.PRESENT && litScr(e), 90); e.tap('A'); e.run(30);
  const c = e.addr('cfg');
  check(e.nes.cpu.mem[c + 1] === 1 && e.nes.cpu.mem[c + 2] === 0 && e.nes.cpu.mem[c + 4] === 2,
    'partenaire joué par l\'ordinateur (JOUE PAR : CPU)');
}

}
if (sec('Court Margaux')) {
console.log('Court Margaux');
{
  const e = boot(); toMenu(e); setOpts(e, { ENV: 0 });
  toPick(e, 'LIEU');
  const seen = new Set(); for (let i = 0; i < 6; i++) { e.tap('RIGHT'); e.run(30); seen.add(e.peek('opt_val', O.ENV)); }
  check(seen.has(4) && !seen.has(3), 'court Margaux proposé d\'emblée (club nudiste toujours verrouillé)');
  for (let k = 0; k < 10 && e.peek('opt_val', O.ENV) !== 4; k++) { e.tap('RIGHT'); e.run(30); }   /* (borné : jamais de boucle sans fin) */
  e.tap('START'); runUntil(e, () => scr(e) === SS.PRESENT && litScr(e), 120);
  check(e.text(2, 3, 26) === 'BIENVENUE AU COURT MARGAUX', 'présentation du court Margaux');
  e.tap('A'); e.run(30);
  // petit panneau dans le bandeau, à droite du score de gauche (rangées 2-3, colonnes 7 à 10 ; 3.94e, avant 5 à 8) :
  // ses 8 tuiles, chargées en CHR-RAM à la place du public du club nudiste ; zone des annonces libre
  const nt = (x, y) => e.nes.ppu.vramMem[0x2000 + y * 32 + x];
  // données en banque 26 (3.87 ; avant : banque 3) : lues directement dans la ROM (16 Ko par banque)
  const rb = (sym, off) => e.nes.rom.rom[26][e.addr(sym) - 0x8000 + off];
  const idx = [...Array(8).keys()].map((k) => rb('sign_idx', k));
  const placed = idx.every((t, k) => nt(7 + (k % 4), 2 + (k >> 2)) === t);   /* (3.94e : colonnes 7 à 10) */
  let same = true; for (let b = 0; b < 128; b++) if (e.nes.ppu.vramMem[idx[b >> 4] * 16 + (b & 15)] !== rb('sign_chr', b)) same = false;
  check(placed && same && !/[A-Z]/.test(e.text(11, 3, 14)) && e.nes.cpu.mem[e.addr('pal_buf') + 1] === [0x15, 0x24, 0x25, 0x05, 0x35, 0x34][e.nes.cpu.mem[e.addr('cfg') + 14] % 6],
    'court rose (teinte selon la surface, 2.79) avec le petit panneau MARGAUX à côté du score');
  allCpu(e); e.poke('crowd_timer', 60); e.run(70);
  check(e.peek('crowd_timer') === 0, 'coeurs, fleurs et étoiles scintillent puis se reposent');
}

}
if (sec('Version 2.71 : bandeau du score, crépuscule, voix, record')) {
console.log('Version 2.71 : bandeau du score, crépuscule, voix, record');
{
  // bandeau du score (MMC3 : bas de l'écran 1 dès la ligne 200) et voix de
  // l'arbitre ; crépuscule (accentuation des couleurs au fil des jeux)
  const e = boot(); startWith(e, { FMT: 0, COND: 3 }); allCpu(e);
  const apu = e.nes.papu, orig = apu.writeReg.bind(apu), said = [];
  let la = -1;
  apu.writeReg = (a, v) => { if (a === 0x4012) la = v; if (a === 0x4015 && (v & 0x10) && la >= 0) said.push(la); return orig(a, v); };
  const names = {}; ['out', 'fault', 'let', 'pok', 'deuce', 'game', 'adv'].forEach((n, i) => names[e.peek('dpcm_addr', i)] = n);
  const vm = e.nes.ppu.vramMem;
  let prevRdy = false, shown = 0, okText = 0, okSpr = 0, badServe = 0, pm = -1, forced = 0, prevBv = false, vis1 = 0;
  const emph = new Set(), stages = new Set();
  for (let f = 0; f < 60 * 60 * 20 && app(e) === AS.MATCH; f++) {
    if (e.peek('cer') >= 1 && e.peek('cer') <= 3) e.poke('cer_skip', 1);
    // égalité forcée de temps en temps (annonces « Deuce! », « Advantage! »)
    const m = e.peek('ms');
    if (m === 0 && pm !== 0 && !e.peek('sc_tiebreak') && forced < 16 && (f & 1)) { e.poke('sc_points', [2, 3, 3, 3][forced & 3], 0); e.poke('sc_points', [3, 3, 2, 3][forced & 3], 1); forced++; }   /* (2.98 : 3-3, 2-3 ; 3.19 : aussi 3-2 : égalité, avantage et jeu quel que soit le vainqueur des points) */
    pm = m;
    e.run(1);
    if (!e.peek('hl_mode') && e.peek('ppu_mask')) { stages.add(e.peek('sun_st')); emph.add(e.peek('sun_st') * 256 + e.peek('ppu_emph')); }   /* (gros plan : sans accentuation) */
    const bv = e.peek('band_vis') === 3 && !e.peek('hl_mode') && e.peek('ms') !== 5;   /* (gros plan : band_vis n'est plus tenu à jour) */
    const pvis = vis1; vis1 = e.peek('band_vis');   /* (3.45) état du bandeau à la trame d'avant, celle de l'OAM affichée : 2 (texte écrit), coupe à 232 ; 3 au premier cran (band_t 49), coupe à 236 (highlight.c, band_cut) */
    const steady = bv && prevBv; prevBv = bv;
    if (steady) {   /* (l'OAM envoyée au PPU est celle de la trame précédente) */
      shown++;
      const row = String.fromCharCode(...vm.slice(0x2400 + 26 * 32 + 4, 0x2400 + 26 * 32 + 8));
      if (/^[A-Z][A-Z ]{3}$/.test(row)) okText++;
      /* (3.08 : pendant la montée, seuls les sprites sous le bord du bandeau
         sont cachés : celui de la trame d'avant, 199 + 4 x reste - 7) */
      const cut = e.peek('band_t') >= 60 ? 196 : Math.min(200 + (60 - e.peek('band_t')) * 4, pvis === 2 ? 232 : 236);   /* (3.28 : coupe au bord du bandeau tel qu'il est à l'écran, celle de la trame d'avant : 200 + 4 x (59 - (band_t - 1)) ; 3.45 : au plus 236, ou 232 si le bandeau venait d'être écrit) */
      let low = 0; for (let i = 0; i < 64; i++) { const y = e.nes.ppu.spriteMem[i * 4]; if (y >= cut && y < 240) low++; }   /* (OAM envoyée au PPU)*/
      if (!low) okSpr++; else if (process.env.DBG) { const l = []; for (let i = 0; i < 64; i++) { const y = e.nes.ppu.spriteMem[i * 4]; if (y >= 192 && y < 240) l.push(y + ':' + e.nes.ppu.spriteMem[i * 4 + 1].toString(16)); } console.log('spr', f, e.peek('cer'), e.peek('ms'), e.peek('ms_timer'), 'band_t', e.peek('band_t'), 'vis', e.peek('band_vis'), 'fl', e.peek('hl_flags'), 'cut', cut, l.join(' ')); }
      /* (3.69) deux trames de suite : place_for_serve écrit ms puis ms_timer (30 au moins) ; une trame
         chargée (after_point) peut s'arrêter entre les deux : ms 0 et minuterie 0 lus une seule trame */
      const rdy = e.peek('ms') === 0 && e.peek('ms_timer') === 0 && e.peek('cer') === 0;
      if (rdy && prevRdy) badServe++;
      prevRdy = rdy;
    } else prevRdy = false;
  }
  check(shown > 100 && okText === shown && okSpr === shown, `bandeau du score entre les points (${shown} trames, texte ${okText}, sprites ${okSpr}) : noms et score dans l'écran 1, aucun sprite dessous`);
  check(badServe === 0, `bandeau caché quand le serveur est prêt (${badServe})`);
  const seq = said.map(a => names[a] ?? '?').filter(n => n !== 'pok');
  check(['deuce', 'adv', 'game'].every(n => seq.includes(n)), `annonces de l'arbitre : ${['deuce', 'adv', 'game'].map(n => n + ' ' + seq.filter(x => x === n).length).join(', ')}`);
  const red = 0x20;
  const okEmph = [...emph].every(v => { const st = v >> 8, em = v & 255; return em === (st === 1 ? red : st === 2 ? (red | 0x80) : st === 3 ? 0x80 : 0); });   /* (3.35 : étape 3, la nuit bleutée) */
  check(stages.has(1) && stages.has(2) && okEmph, `crépuscule : paliers ${[...stages].sort().join(',')}, accentuation rouge puis rouge et bleu, projecteurs (${[...emph].map(v => (v >> 8) + ':' + (v & 255).toString(16)).join(' ')})`);
  runUntil(e, () => scr(e) === SS.RESULTS, 60 * 60 * 10, () => e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 3 ? 1 : 0));   /* (3.24 : jusqu'à la fin du match, même s'il dure plus longtemps) */
  check(e.peek('ppu_emph') === 0 && e.peek('band_vis') === 0 || scr(e) === SS.RESULTS && e.peek('ppu_emph') === 0, `hors du court : pas d'accentuation (${e.peek('ppu_emph')})`);
  if (scr(e) === SS.RESULTS) {   /* (3.47) fautes directes / provoquées à l'écran des résultats */
    e.run(100);   /* (3.70 : lignes qui apparaissent une à une) */
    /* (3.78 : deux lignes, FAUTES DIRECTES rangée 20 et FAUTES PROVOQ. rangée 21) */
    const r20 = e.text(0, 20, 32).replace(/\0/g, ' '), r21 = e.text(0, 21, 32).replace(/\0/g, ' '), row = r20.trim() + ' / ' + r21.trim(), er = [0, 1].map(t => e.peek('st_errors', t)), fo = [0, 1].map(t => e.peek('st_forced', t));
    const m1 = r20.match(/^  FAUTES DIRECTES +(\d+) +(\d+) *$/), m2 = r21.match(/^  FAUTES PROVOQ\. +(\d+) +(\d+) *$/), got = m1 && m2 ? [m1[1], m2[1], m1[2], m2[2]].map(Number) : [];
    check(fo.every((f, t) => f <= er[t]) && fo[0] + fo[1] > 0 && fo[0] + fo[1] < er[0] + er[1] && JSON.stringify(got) === JSON.stringify([er[0] - fo[0], fo[0], er[1] - fo[1], fo[1]]), `résultats : fautes directes / provoquées (« ${row.trim()} » ; fautes ${er.join('-')}, dont provoquées ${fo.join('-')})`);
  }
}
for (const view of [0, 1]) {
  // (2.72) aucune écriture dans la VRAM pendant l'affichage : en 2.71, la fin
  // de chaque jeu réécrivait le bandeau et la tuile de son filet écran
  // allumé, et abîmait des tuiles de la police et du court
  const e = boot(); startWith(e, { FMT: 0, COND: 3, VIEW: view, REPLAY: 0 }); allCpu(e);
  const vm = e.nes.ppu.vramMem, font = () => Array.from(vm.slice(0x300, 0x3A0)).join(',');   /* chiffres 0 à 9 */
  let ref = null, bad = 0, games = 0, pg = 0;
  for (let f = 0; f < 60 * 60 * 14 && app(e) === AS.MATCH && games < 4; f++) {   /* (2.77i : échanges plus longs, l'ordinateur ne fait plus de fautes de puissance débordée) */
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 3 ? 1 : 0);
    e.run(1);
    const g = e.peek('sc_games', 0) + e.peek('sc_games', 1); if (g !== pg) { games++; pg = g; }
    if (e.peek('hl_mode')) continue;
    const s = font();
    if (ref === null) ref = s; else if (s !== ref) bad++;
  }
  check(games >= 4 && bad === 0, `${view ? 'perspective' : 'à plat'} : chiffres de la police intacts pendant tout le match (${games} jeux, ${bad} trames abîmées)`);
}
{
  // record du service le plus rapide (palmarès), « KM/H : RECORD ! »
  const e = boot(); startWith(e, { FMT: 3 });
  for (let f = 0; f < 60 * 60 * 15 && app(e) === AS.MATCH; f++) {
    if (e.peek('ms') === 0 && e.peek('sc_server') === 0) { e.tap('A'); e.run(14); e.tap('A'); }
    if (e.peek('cer') >= 4) e.poke('cer_skip', 1);
    if (e.peek('hl_mode') === 3) e.tap('A');
    e.run(1);
  }
  runUntil(e, () => scr(e) === SS.RESULTS, 600); e.run(100);
  const v = e.peek('st_vmax', 0) + 80, rec = e.peek('sw_spd', 1) + 80;
  check(e.peek('sp_new') === 1 && rec === v && e.text(2, 16, 16).startsWith('RECORD KM/H !'), `record de vitesse au palmarès (${rec} km/h), annoncé aux résultats (« ${e.text(2, 16, 16).trim()} »)`);   /* (3.78 : rangée 16, bloc SERVICE) */
  // (3.47) records détaillés (échange, aces, série de points), avec l'adversaire et le lieu ; palmarès, page 2
  {
    const R = [1, 4, 7].map(i => e.peek('sw_rec', i)), want = [e.peek('st_longest'), e.peek('st_aces', 0), e.peek('st_brun')];
    const ctx = [2, 3, 5, 6, 8, 9].map(i => e.peek('sw_rec', i));
    const sram = e.nes.cpu.mem.slice(0x6000, 0x8000);
    const h = new Emu(rom); for (let i = 0; i < 0x2000; i++) h.nes.cpu.mem[0x6000 + i] = sram[i];
    h.run(40); h.tap('START', 1, 1, 0); h.run(4); h.tap('START', 1, 1, 0); h.run(40);
    runUntil(h, () => scr(h) === SS.TITLE, 200); h.run(30);
    h.tap('UP'); h.tap('A'); runUntil(h, () => scr(h) === SS.PALMARES, 120);   /* (3.90 : PALMARÈS, dernier onglet) */ h.run(10);
    h.tap('RIGHT'); h.run(20); h.tap('RIGHT'); h.run(20);
    const rows = [15, 16, 17, 18].map(r => h.text(3, r, 28).replace(/\0/g, ' ').replace(/ +/g, ' ').trim());
    check(e.peek('sw_rec', 0) === 0x52 && JSON.stringify(R) === JSON.stringify(want) && ctx[0] < 21 && ctx[1] === 0 && rows[0] === 'RECORDS DE MATCH' && rows[1].startsWith('ECHANGE ' + want[0]) && rows[1].endsWith('STADE') && (want[2] ? rows[3].startsWith('SERIE ' + want[2]) && ctx[4] === ctx[0] : rows[3] === 'SERIE -'),   /* (série : 0 si le joueur, qui ne fait que servir, ne gagne aucun point) */
      `records détaillés : échange ${R[0]}, aces ${R[1]}, série ${R[2]} ; palmarès : « ${rows.join(' / ')} »`);
  }
  // (2.75) échange le plus long : ligne à part, sous le tableau (3.78 : rangée 25, au-dessus des touches)
  runUntil(e, () => e.text(1, 25, 30).includes('PLUS LONG'), 400);   /* (en alternance avec la balle la plus serrée, s'il y en a une : voir plus loin) */
  const L = e.peek('st_longest'), lg = e.text(1, 25, 30).replace(/\0/g, ' ').trim();
  check(lg === `PLUS LONG ECHANGE : ${L} FRAPPE${L > 1 ? 'S' : ''}`, `résultats : « ${lg} », sous les statistiques`);
}
}
if (sec('Version 2.72 : carrière, fiche, reprise, cérémonie')) {
console.log('Version 2.72 : carrière, fiche, reprise, cérémonie');
{
  // blocs sauvegardés : mêmes adresses qu'en 2.71 (sinon les palmarès et
  // réglages des cartouches existantes seraient perdus)
  const e = boot();
  const want = { sv: 0x7800, sw_best: 0x7851, so: 0x7855, sw_view: 0x787B, sw_spd: 0x787E, sw_h2h: 0x7882, sw_car: 0x7899, sw_alb: 0x7ADC, cu_sav: 0x7FE7 };   /* (3.47 : aussi face-à-face, carrière, album, joueur personnalisé ; sx : nom aussi pris par une variable statique ; entre so et sw_view) */
  const bad = Object.entries(want).filter(([k, a]) => e.addr(k) !== a).map(([k]) => k);
  check(bad.length === 0 && e.addr('sw_h2h') > 0x787E && e.addr('sw_car') > 0x787E, `sauvegardes : adresses des versions précédentes conservées${bad.length ? ' (' + bad.join(', ') + ')' : ''}`);
}
{
  // fiche des joueurs sur l'affiche VS (alterne avec les textes d'origine)
  const e = boot(); toMenu(e); setOpts(e, { MODE: 0 }); e.tap('START');
  runUntil(e, () => scr(e) === SS.PRESENT, 120); e.run(100);
  const a = e.text(2, 20, 9), b0 = e.text(2, 23, 12);
  e.run(160);
  const h = e.text(2, 19, 6), m = e.text(2, 20, 8), f = e.text(2, 23, 19);
  check(a === 'MANETTE 1' && /^\d,\d\d M$/.test(h) && /^(DROITIERE?|GAUCHERE?)/.test(m.trim()) && (f.startsWith('FACE A FACE') || f === 'PREMIER FACE A FACE'),
    `fiche : « ${a} » puis « ${h} / ${m.trim()} », « ${f.trim()} »`);
}
{
  // carrière : tournoi gagné = points, classement, ligne au palmarès ; bonus en match
  const { e } = playComp(0, { CAREER: 1 }, () => true);
  const pts = e.peek('sw_car', 1) | (e.peek('sw_car', 2) << 8);
  check(pts === 1600 && e.peek('c_surf') === 2 && e.peek('sw_car', 3) === 1 && e.peek('sw_car', 4) === 1 && e.peek('sw_car', 5) === 28 && ((e.peek('sw_car', 8) >> 1) & 7) === 1,
    `saison mondiale : 1re étape (CHELEM sur dur) gagnée, ${pts} points (x 4), ${e.peek('sw_car', 5)}e, étape suivante (${e.peek('sw_car', 8)})`);
  const f = boot(); toMenu(f); setOpts(f, { MODE: MODE.COMP, COMP: 0, CAREER: 1 }); f.tap('B'); f.run(30); toMenu(f); f.run(10);
  check(rowOf(f, 25) < 0 && f.text(16, menuY(f, 1), 15) === 'SAISON MONDIALE' && f.text(16, menuY(f, 2), 12) === 'JANV : CHELE', 'saison mondiale : le mode dans les réglages, 1re étape sur une console neuve');
  f.poke('sw_car', 0x43, 0); f.poke('sw_car', 2000 & 255, 1); f.poke('sw_car', 2000 >> 8, 2);
  let c = 0x3B; for (let i = 0; i < 11; i++) c = (((c << 1) | (c >> 7)) & 255) ^ f.peek('sw_car', i); f.poke('sw_car', c, 11);
  f.tap('START'); f.run(60); skipIntro(f); toMatch(f);
  check(f.peek('car_srv') === 4 && f.peek('car_spd') === 4 && f.peek('car_acc') === 1, `carrière : 2 000 points, service +${f.peek('car_srv')}, vitesse +${f.peek('car_spd')}, précision ${f.peek('car_acc')}`);
}
{
  // (3.94) saison mondiale : étape perdue (le rival, juste devant) ; dernière
  // étape gagnée : bilan de la saison, saison suivante, points divisés par 2
  const run = (stop, win, p0, nh = 1) => {
    const e = boot(); e.poke('nude_unlocked', 1);
    e.poke('sw_car', 0x43, 0); e.poke('sw_car', p0 & 255, 1); e.poke('sw_car', p0 >> 8, 2); e.poke('sw_car', 1 | (stop << 1), 8);
    let c = 0x3B; for (let i = 0; i < 11; i++) c = (((c << 1) | (c >> 7)) & 255) ^ e.peek('sw_car', i); e.poke('sw_car', c, 11);
    startWith(e, { MODE: MODE.COMP, COMP: 0, FMT: 3, CAREER: 1, CPART: nh - 1 }); skipIntro(e);
    const ty = e.peek('c_type'), sf = e.peek('c_surf');
    let m = 0;
    while (scr(e) === SS.COMP && m < 8) {
      toMatch(e); if (app(e) !== AS.MATCH) break;
      const w = typeof win === 'string' ? win[e.peek('c_me')] === '1' : win;
      e.poke('sc_winner', w ? 0 : 1); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 2);
      runUntil(e, () => app(e) === AS.SCREENS, 60); e.run(20); runUntil(e, () => e.peek('ppu_mask') !== 0, 30);
      m++; e.tap('A'); e.run(40); skipIntro(e);
    }
    for (let k = 0; k < 900 && !(scr(e) === SS.COMP_END && e.peek('ppu_mask')); k++) { e.run(1); if (k % 60 === 59) e.tap('A'); }
    e.run(30);
    const txt = (y) => e.text(0, y, 32).replace(/[^ -Z]/g, ' ').trim();
    return { e, ty, sf, txt, pts: e.peek('sw_car', 1) | (e.peek('sw_car', 2) << 8) };
  };
  const a = run(3, false, 3000);
  check(a.ty === 0 && a.sf === 0 && a.pts === 3072 && a.txt(23) === 'MONDIAL : +72 PTS, 18E' && a.txt(24) === 'RIVAL : LOLA (17E)' && ((a.e.peek('sw_car', 8) >> 1) & 7) === 4,
    `saison mondiale : étape perdue (AVRIL, tournoi sur terre) : « ${a.txt(23)} », « ${a.txt(24)} »`);
  // (3.94) à deux (HUMAINS 2) : chacun ses points, son rang, sa ligne
  const d = run(3, '10', 3000, 2), c2 = (i) => d.e.peek('sw_c2', i);
  check(d.e.peek('c_nh') === 2 && d.pts === 3400 && (c2(0) | (c2(1) << 8)) === 72 && c2(3) === 0 && c2(4) === 89 && /^[A-Z]+ : \+400 PTS, 17E$/.test(d.txt(5)) && /^[A-Z]+ : \+72 PTS, 89E$/.test(d.txt(7)),
    `saison mondiale à deux : « ${d.txt(5)} » / « ${d.txt(7)} » (podium : rangées 5 et 7)`);
  const b = run(7, true, 9000);
  check(b.pts === 5300 && b.e.peek('sw_car', 8) === 17 && b.txt(7) === 'MONDIAL : SAISON FINIE, 8E',
    `saison mondiale : dernière étape gagnée, bilan « ${b.txt(7)} », saison 2 à ${b.pts} points (${b.e.peek('sw_car', 8)})`);
  // (3.94c) à deux : le joueur 2 gagne, c'est son personnage au podium
  const g = run(3, '01', 3000, 2);
  check(g.e.peek('c_hc', 0) !== g.e.peek('c_hc', 1) && g.e.peek('c_pl', 0) === g.e.peek('c_hc', 1) && /^[A-Z]+ : \+400 PTS, \d+E$/.test(g.txt(7)) && g.txt(6).includes('VAINQUEUR'),
    `(3.94c) à deux, le joueur 2 gagne : son personnage au podium (« ${g.txt(7)} », « ${g.txt(6)} »)`);
  // (3.94c) à deux, tous deux battus : le rival de chacun
  const l = run(3, '00', 3000, 2), riv = [...Array(30).keys()].map(l.txt).filter(t => /^RIVAL : [A-Z]+ \(\d+E\)$/.test(t));
  check(riv.length === 2, `(3.94c) à deux, étape perdue : un rival pour chacun (« ${riv.join(' », « ')} »)`);
  // (3.94c) Chelem gagné : la une du journal, puis le champion
  const j = run(4, true, 3000), rows = (x) => [...Array(30).keys()].map(x.txt).join('|');
  const podT = rows(j);
  j.e.run(60); j.e.tap('A'); j.e.run(400);
  const news = rows(j);
  j.e.tap('A'); j.e.run(200);
  check(podT.includes('MONDIAL : +1600') && news.includes('CHELEM MAI') && news.includes('+1600 PTS MONDIAL') && news.includes('RANG MONDIAL : ') && news.includes('ETAPE 5 SUR 8.') && scr(j.e) !== SS.COMP_END,
    `(3.94c) Chelem de la saison gagné : la une du journal (« ${news.split('|').filter(t => /CHELEM|MONDIAL|ETAPE/.test(t)).join(' / ')} »), puis la suite (${scr(j.e)})`);
}
{
  // (3.94c) météo de la saison : averses d'avril (sur terre), canicule d'août (fatigue après 5 frappes)
  const poster = (stage, delay) => {
    const e = boot();
    e.poke('sw_car', 0x43, 0); e.poke('sw_car', 3000 & 255, 1); e.poke('sw_car', 3000 >> 8, 2); e.poke('sw_car', 1 | (stage << 1) | (1 << 4), 8); e.poke('sw_car', 2, 3); e.poke('sw_car', 1, 4); e.poke('sw_car', 15, 5);
    let c = 0x3B; for (let i = 0; i < 11; i++) c = (((c << 1) | (c >> 7)) & 255) ^ e.peek('sw_car', i); e.poke('sw_car', c, 11);
    e.run(delay); toMenu(e); setOpts(e, { MODE: MODE.COMP, COMP: 0, FMT: 3, CAREER: 1 }); e.tap('START');
    for (let n = 0; n < 90 && scr(e) === SS.MENU; n++) e.run(1);
    passCustom(e); e.run(10);
    for (let n = 0; n < 600 && scr(e) !== SS.PRESENT; n++) { e.run(1); if (scr(e) === SS.COMP && n % 40 === 39) e.tap('A'); }
    let t = ''; for (let n = 0; n < 300; n++) { e.run(1); if (n % 30 === 29) for (let y = 19; y < 26; y++) t += e.text(0, y, 32) + '|'; }
    return { t, cond: e.peek('cfg', 15), fat: e.peek('cfg', 27) };
  };
  const ap = [0, 1, 2, 3].map(d => poster(3, d)), au = poster(6, 0);
  check(ap.some(r => r.cond === 2) && ap.every(r => r.fat === 10 && (r.cond === 0 || r.cond === 2)) && au.t.includes('CANICULE') && au.fat === 5,
    `(3.94c) météo : avril ${ap.map(r => r.cond === 2 ? 'pluie' : 'sec').join('/')}, fatigue ${ap[0].fat} ; août : CANICULE ${au.t.includes('CANICULE')}, fatigue après ${au.fat} frappes`);
}
{
  // (3.94c) palmarès, page 9 : le classement mondial (10 premiers, puis le joueur)
  const e = boot();
  [0x43, 0xF8, 0x11, 2, 1, 13, 0x40, 0x86, 11, 0x23, 2].forEach((v, i) => e.poke('sw_car', v, i));
  let c = 0x3B; for (let i = 0; i < 11; i++) c = (((c << 1) | (c >> 7)) & 255) ^ e.peek('sw_car', i); e.poke('sw_car', c, 11);
  skipIntro(e); runUntil(e, () => scr(e) === SS.TITLE, 600); e.run(60);
  e.tap('UP'); e.run(10); e.tap('A'); runUntil(e, () => scr(e) === SS.PALMARES, 120); e.run(30);
  e.tap('LEFT'); e.run(40); e.tap('LEFT'); e.run(40); e.tap('LEFT'); e.run(40);   /* (3.95 : page 11 avant ; 3.98 : les DÉFIS 2/3 et 3/3 après la 3 ; 4.00 : le CALENDRIER, 14, entre 11 et 9) */
  const t = (y) => e.text(0, y, 32).replace(/[^ -Z]/g, ' ').trim();
  const top = [...Array(10).keys()].map(i => t(7 + i));
  check(e.peek('pal_page') === 9 && t(5) === 'CLASSEMENT MONDIAL' && /^1ER +[A-Z]+$/.test(top[0]) && /^10E +[A-Z]+$/.test(top[9]) && t(18) === 'JOUEUR 1 : 13E MONDIAL',
    `(3.94c) palmarès, page 9 : « ${t(5)} », « ${top[0]} » … « ${top[9]} », « ${t(18)} »`);
}
{
  // reprise d'un match après extinction (RAM de cartouche gardée par la pile)
  const e = boot(); startWith(e, { FMT: 1, REPLAY: 0 }); allCpu(e);
  runUntil(e, () => e.peek('sc_games', 0) + e.peek('sc_games', 1) >= 3 && e.peek('ms') === 0, 60 * 60 * 10, () => e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 3 ? 1 : 0));
  e.run(30);
  const snap = (x) => ['sc_points', 'sc_games', 'sc_sets', 'st_points'].map(n => x.peek(n, 0) + '-' + x.peek(n, 1)).join(' ') + ' ' + x.peek('sc_server') + x.peek('sc_swap') + ' v' + x.peek16('st_vsum', 0) + '-' + x.peek16('st_vsum', 2);   /* (3.30 : et la somme des vitesses des premières balles) */
  const before = snap(e), sram = e.nes.cpu.mem.slice(0x6000, 0x8000);
  const f = new Emu(rom); for (let i = 0; i < 0x2000; i++) f.nes.cpu.mem[0x6000 + i] = sram[i];
  f.run(40); f.tap('START', 1, 1, 0); f.run(4); f.tap('START', 1, 1, 0); f.run(40);
  runUntil(f, () => scr(f) === SS.TITLE, 200); f.run(30);
  runUntil(f, () => f.text(4, 26, 4).trim() !== '', 70);   /* (3.94e : la ligne d'aide du titre clignote) */
  const t = f.text(4, 26, 22);
  f.tap('B'); f.run(60); const pr = scr(f);
  f.tap('A'); runUntil(f, () => app(f) === AS.MATCH, 300); f.run(20);
  check(t === 'B : REPRENDRE LE MATCH' && pr === SS.PRESENT && snap(f) === before && !f.peek('cer'), `reprise du match : « ${t} », même score (${snap(f)})`);
  // match fini : plus de reprise
  f.poke('sc_winner', 0); f.poke('sc_over', 1); f.poke('ms', 4); f.poke('hl_fin', 1); f.poke('ms_timer', 2);
  runUntil(f, () => app(f) === AS.SCREENS, 120); f.run(30);
  check(f.peek('pod_buf', 0) !== 0x4D, 'match terminé : la sauvegarde est effacée');
}
{
  // changement de côté : le bandeau montre le score puis 5 statistiques (FAUTES : 2.76)
  const e = boot(); startWith(e, { FMT: 0, REPLAY: 0 }); allCpu(e);
  const want = { 1: '1ERE', 2: 'ACES', 3: 'COUP', 4: 'FAUT', 6: 'BALL' }, seen = new Set();   // (3.18c : BALLES LIMITES ; 3.43 : plus de page SERVICE MAX, le graphique des vitesses suffit)
  let graph = '';
  const rowTxt = (r, c, n) => String.fromCharCode(...e.nes.ppu.vramMem.slice(0x2400 + r * 32 + c, 0x2400 + r * 32 + c + n));
  for (let f = 0; f < 60 * 60 * 10 && (seen.size < 5 || !graph) && app(e) === AS.MATCH; f++) {
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 3 ? 1 : 0);
    e.run(1);
    const pg = e.peek('band_pg');
    if (e.peek('cer') === 5 && e.peek('band_vis') === 3 && pg && pg < 7 && rowTxt(27, 2, 4) === want[pg]) seen.add(pg);
    /* (3.27) page 8 : une barre (tuile $FD) et « 182 KM/H » par équipe */
    if (e.peek('cer') === 5 && e.peek('band_vis') === 3 && pg === 8 && [26, 27].every(r => rowTxt(r, 25, 4) === 'KM/H' && /^\d{3}$/.test(rowTxt(r, 21, 3)) && e.nes.ppu.vramMem[0x2400 + r * 32 + 8] === 0xFD)) graph = rowTxt(26, 2, 27).replace(/\xfd/g, '=') + ' | ' + rowTxt(27, 2, 27).replace(/\xfd/g, '=');
  }
  check(seen.size === 5 && !seen.has(5), `changement de côté : le bandeau montre les 5 statistiques, sans SERVICE MAX (la vitesse est dans le graphique) (${[...seen].sort().join(',')})`);
  check(!!graph, `(3.27) changement de côté : graphique de la vitesse moyenne des premières balles (« ${graph} »)`);
  // (2.75) avec un joueur humain : elles restent affichées et défilent à l'appui ;
  // les joueurs ne repartent qu'après la dernière page
  const h = boot(); h.bandSkip = false; startWith(h, { FMT: 3, REPLAY: 0 }); allCpu(h);
  h.cerSkip = false; h.poke('cer_skip', 0); h.poke('sc_games', 2); h.poke('sc_points', 3); h.poke('sc_points', 0, 1);
  runUntil(h, () => h.peek('cer') === 5, 60 * 60 * 3, rePoke(h));
  h.poke('cfg', 0, CFG.CTRL);                      /* (un joueur prend la manette) */
  h.run(400);
  const stay = h.peek('cer') === 5 && h.peek('band_pg') === 0;
  const pages = [];
  for (let k = 0; k < 6; k++) { h.tap('A'); pages.push(h.peek('band_pg')); }   /* (3.27 : + le graphique, page 8) */
  const still = h.peek('cer') === 5;
  h.tap('A'); h.run(4);
  check(stay && pages.join() === '1,2,3,4,6,8' && still && h.peek('cer') === 6, `changement de côté : statistiques affichées jusqu'à l'appui, une page par appui (${pages}), puis retour des joueurs (${h.peek('cer')})`);
}
{
  // (2.97) A appuyé tout de suite après le dernier échange (vers les chaises) :
  // la pause assise et les statistiques ne sont plus sautées
  const h = boot(); h.bandSkip = false; startWith(h, { FMT: 3, REPLAY: 0 }); allCpu(h);
  h.cerSkip = false; h.poke('cer_skip', 0); h.poke('sc_games', 2); h.poke('sc_points', 3); h.poke('sc_points', 0, 1);
  runUntil(h, () => h.peek('cer') === 4, 60 * 60 * 3, rePoke(h));
  h.poke('cfg', 0, CFG.CTRL);
  for (let k = 0; k < 6; k++) { h.tap('A'); h.run(3); }
  const seat = runUntil(h, () => h.peek('cer') === 5, 300);
  check(seat, `changement de côté : A sur le chemin des chaises ne saute plus la pause assise (cer ${h.peek('cer')})`);
}
{
  // (2.97) serveur ordinateur : place variée sur la ligne de fond avant le lancer
  const e = boot(); startWith(e, { FMT: 0, REPLAY: 0 }); allCpu(e);
  const xs = new Set(); let walk = 0;
  for (let f = 0; f < 60 * 60 * 8 && xs.size < 4 && app(e) === AS.MATCH; f++) {
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 6 ? 1 : 0);
    const was = e.peek('ms');
    e.run(1);
    if (e.peek('ms') === 0 && e.peek('pl_moving', e.peek('sc_server'))) walk++;
    if (was === 0 && e.peek('ms') === 1) { const p = e.peek('sc_server'); xs.add(Math.abs((e.peek16('plx', p * 2) >> 6) - 128)); }
  }
  check(xs.size >= 4 && walk > 0, `serveur ordinateur : places variées sur la ligne de fond (écarts au centre ${[...xs].sort((a, b) => a - b).join(', ')}), en pas chassés`);
}
{
  // plongeon de dernière chance sur un service canon
  const e = boot(); startWith(e, { FMT: 2, REPLAY: 1 });
  const cfga = e.addr('cfg'); for (let i = 1; i < 4; i++) { e.nes.cpu.mem[cfga + 2 + i] = 2; e.nes.cpu.mem[cfga + 10 + i] = 2; }
  let dives = 0, pd = 0, close = 0;
  for (let f = 0; f < 60 * 60 * 20 && !close && app(e) === AS.MATCH; f++) {
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 3 ? 1 : 0);
    const ms = e.peek('ms');
    if (e.peek('sc_server') === 0 && ms === 0 && !e.peek('cer')) { e.down('A'); e.run(1); e.up('A'); }
    if (e.peek('sc_server') === 0 && ms === 1) { const v = e.peekS16('bvz'); if (v < 8 && v > -8) { e.down('A'); e.down(f & 2 ? 'LEFT' : 'RIGHT'); } else { e.up('A'); e.up('LEFT'); e.up('RIGHT'); } } else if (ms !== 0) { e.up('A'); e.up('LEFT'); e.up('RIGHT'); }
    if (e.peek('srv_canon') && ms === 2 && e.peek('bounces') === 0 && e.peek('b_serve')) {
      const bxp = e.peek16('bx') >> 6, x = Math.max(20, Math.min(230, bxp + (bxp < 128 ? 34 : -34)));   /* (34 px : il faut plonger, avec une marge pour la dérive de la balle) */
      e.poke('plx', (x << 6) & 255, 2); e.poke('plx', (x << 6) >> 8, 3);
    }
    /* (3.11) pendant le vol du plongeon, le plongeur reste à 12 px de la
       balle (portée de frappe) : la réussite du plongeon ne dépend plus de
       l'enchaînement des échanges, que la moindre différence de temps de
       calcul change */
    if (e.peek('dive_canon') && ms === 2 && e.peek('hitter') === 0 && e.peek('b_serve') && e.peek('dive_t', 1) >= 30) {
      const bxp = e.peek16('bx') >> 6, px = e.peek16('plx', 2) >> 6, x = bxp + (px < bxp ? -12 : 12);
      e.poke('plx', (x << 6) & 255, 2); e.poke('plx', (x << 6) >> 8, 3);
    }
    /* (2.74) retour en plongeon réussi : le joueur 1 est écarté, le plongeon
       gagne le point (sans dépendre du hasard du match) */
    if (e.peek('dive_canon') && ms === 2 && e.peek('hitter') === 1 && !e.peek('b_serve')) { e.poke('plx', 0, 0); e.poke('plx', (20 << 6) >> 8, 1); }
    e.run(1);
    const d = e.peek('dive_canon'); if (d && !pd) dives++; pd = d;
    if ((e.peek('hl_mode') === 1 || e.peek('hl_mode') === 2) && e.peek('hl_sk') === 4) close = e.peek('hl_mode');   /* (gros plan, ou zoom quand la balle tombe près d'une ligne) */
  }
  check(dives > 0 && close, `service canon : plongeons de dernière chance (${dives}), plongeon gagnant mis en valeur au ralenti (${close === 1 ? 'gros plan' : 'zoom'})`);
}
{
  // remise du trophée : tribunes, public debout (3.52 : plus de plaque du finaliste)
  const { e } = playComp(0, {}, () => true);
  while (e.peek16('pod_t') < 330) e.run(1);
  const nt = e.nes.ppu.vramMem;
  const fans = nt[0x2000 + 12 * 32] >= 0xB1 && nt[0x2000 + 12 * 32] <= 0xB2 && nt[0x2000 + 12 * 32 + 31] >= 0xB1;
  check(fans && e.peek('oam_buf', 248) >= 0xF0 && e.peek('oam_buf', 252) >= 0xF0, `podium : tribunes, plus de plaque du finaliste (${fans}, ${e.peek('oam_buf', 248)}, coupe ${e.peek('cup_t')}, t ${e.peek16('pod_t')}, écran ${scr(e)})`);
}
{
  // mode d'emploi illustré
  const e = boot(); runUntil(e, () => scr(e) === SS.TITLE, 100); e.run(30);
  e.tap('UP'); e.tap('UP'); e.tap('A'); e.run(60);   /* (3.90 : MODE D'EMPLOI, 4e onglet) */
  let ok = 0;
  for (let p = 0; p < 13; p++) { e.run(20); let n = 0; for (let i = 0; i < 64; i++) if (e.peek('oam_buf', i * 4) < 0xF0) n++; if (n >= 12) ok++; e.tap('RIGHT'); e.run(10); }
  check(ok === 13, `mode d'emploi : deux joueurs animés sur le mini-court de chaque page (${ok}/13)`);
}
}
if (sec('Version 2.73 : bandes du ralenti, survol, bandeau, dehors de peu')) {
console.log('Version 2.73 : bandes du ralenti, survol, bandeau, dehors de peu');
{
  // bandes « cinéma » du ralenti (écran 1, rangées 0-1 et 28-29) ; bandeau
  // du score jusqu'à l'appui ; haut de l'écran sans les jeux ; zoom rapide
  // sur une balle dehors de peu
  const e = boot(); startWith(e, { FMT: 2, REPLAY: 1 }); allCpu(e);
  const vm = e.nes.ppu.vramMem;
  let endF = -1, minDelay = 999, rise = new Set(), q4 = 0, q4ok = 0, rpF = 0, bars = 0, quick = 0, quickIn = 0, quickLen = 0, pm = 0, start = 0, modes = '', bandServe = 0, hud = '', early = 0;
  for (let f = 0; f < 60 * 60 * 12 && app(e) === AS.MATCH; f++) {
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 3 ? 1 : 0);
    e.run(1);
    const m = e.peek('ms'), hm = e.peek('hl_mode');
    if (m === 5 && !hm) { rpF++; if (e.peek('split_on') === 3 || e.peek('lb_st')) bars++; }   /* (2.74 : plus de bandes noires) */
    if (m === 3 && e.peek('rp_pending') && e.peek('band_vis')) early++;                      /* (2.74 : bandeau après le ralenti) */
    if (hm === 2 && e.peek('hl_quick') && e.peek('hl_t') === 1 && e.peek('hl_sbin')) quickIn++;
    if (hm === 2 && e.peek('hl_quick') && e.peek('hl_c') === 36) { q4++; if (e.peek('ctrl_swap') === 0 && e.peek('scroll_nt') === 1 && e.peek('hl_n') === 0) q4ok++; }   /* (2.74 : second temps x 4) */
    if (m === 5 && pm !== 5) { start = f; modes = ''; }
    if (m === 5 && hm && !modes.endsWith(String(hm))) modes += hm;
    if (m !== 5 && pm === 5 && modes === '2') { quick++; quickLen = Math.max(quickLen, f - start); }
    if (m === 0 && !e.peek('cer') && e.peek('band_vis') === 3) bandServe++;
    if (m === 3 && pm !== 3 && pm !== 5 && pm !== 0 && !e.peek('rp_pending')) endF = f;   /* (3.37 : pas les points joués depuis le service : pénalité, retard, bandeau déjà là) */   /* (2.76 : après un ralenti, le bandeau vient sans délai : non compté)                        /* (2.74 : délai, puis montée) */
    if (endF >= 0 && (e.peek('hl_mode') || e.peek('rp_pending'))) endF = -1;           /* (2.76 : après un ralenti ou un zoom, pas de délai) */
    if (endF >= 0 && e.peek('band_vis') === 3 && !e.peek('cer')) { minDelay = Math.min(minDelay, f - endF); endF = -1; }
    if (e.peek('band_vis') === 3 && !e.peek('cer')) rise.add(e.peek('split_l'));
    if (!hud && m === 0 && f > 600 && !e.peek('cer') && e.peek('ms_timer') < 30) hud = e.text(1, 3, 4).replace(/\0/g, ' ');   /* (3.02 : hors cérémonie, HUD posé) */
    pm = m;
  }
  check(rpF > 50 && bars === 0, `ralenti sans bandes noires (${rpF} trames, ${bars} avec bandes)`);
  check(early === 0, `bandeau du score après le ralenti seulement (${early} trames avant)`);
  check(quick > 0 && quickLen < 420, `balle limite : zoom seul, rapide (${quick} fois dont ${quickIn} bonnes sur la ligne, ${quickLen} trames au plus ; 3.18b : x 4 tenu plus longtemps ; 3.48 : caméra x 2 jusqu'au rebond, environ 2,5 s de plus)`);
  check(q4 > 0 && q4ok === q4, `balle limite : second temps x 4 sur l'impact (${q4ok}/${q4})`);
  check(bandServe > 0, `bandeau du score pendant la mise en place du service (${bandServe} trames)`);
  check(minDelay >= 48 && minDelay < 120 && rise.size >= 8 && Math.max(...rise) > 230 && Math.min(...rise) === 199, `bandeau : apparaît ${minDelay} trames après le point, en montant (lignes ${Math.max(...rise)} à ${Math.min(...rise)})`);
  check(!hud.startsWith('J') && /^( 0|15|30|40|AV| -)/.test(hud), `haut de l'écran : les points, sans les jeux (« ${hud} »)`);
  // (2.74) le bandeau ne part qu'à l'appui d'un joueur humain : l'ordinateur
  // attend pour servir ; l'appui ferme le bandeau sans lancer la balle
  const g = boot(); g.bandSkip = false; startWith(g, { FMT: 3 });
  let humOk = null, cpuWait = null, cpuGo = null;
  for (let f = 0; f < 60 * 60 * 6 && (humOk === null || cpuWait === null) && app(g) === AS.MATCH; f++) {
    g.poke('cer_skip', g.peek('cer') >= 1 && g.peek('cer') <= 3 ? 1 : 0);
    g.run(1);
    if (g.peek('cer') === 5) { g.tap('A'); continue; }   /* (2.75 : assis, les statistiques défilent à l'appui) */
    if (g.peek('ms') === 0 && !g.peek('cer') && (g.peek('band_dis') || !(g.peek('st_first_tot', 0) | g.peek('st_first_tot', 1))) && g.peek('sc_server') === 0) { g.tap('A'); g.run(14); g.tap('A'); continue; }   /* (bandeau fermé, ou premier service du match, sans bandeau depuis la 2.98 : le joueur sert) */
    if (g.peek('ms') !== 0 || g.peek('cer') || !(g.peek('hl_flags') & 4)) continue;   /* (2.82 : bandeau entièrement monté, sinon l'appui ne le ferme pas) */
    if (g.peek('sc_server') === 1) {           /* l'ordinateur sert */
      if (cpuWait !== null) { g.tap('B'); continue; }
      g.run(300); cpuWait = g.peek('ms') === 0 && g.peek('band_vis') === 3;
      g.tap('B'); g.run(4); const gone = g.peek('band_vis') === 0;
      cpuGo = gone && runUntil(g, () => g.peek('ms') !== 0, 200);
    } else {                                   /* le joueur sert */
      g.tap('A'); g.run(4);
      if (humOk === null) humOk = g.peek('ms') === 0 && g.peek('band_vis') === 0;
    }
  }
  check(cpuWait === true && cpuGo === true, `bandeau : l'ordinateur attend l'appui pour servir (attente ${cpuWait}, service après l'appui ${cpuGo})`);
  check(humOk === true, `bandeau : l'appui du serveur ferme le bandeau sans lancer la balle (${humOk})`);
}
{
  // (2.74) public : drapeaux aux couleurs des joueurs au changement de côté ;
  // standing ovation (toutes les tribunes debout) après un très long échange
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0 }); allCpu(e);
  e.cerSkip = false; e.poke('cer_skip', 0); e.poke('sc_games', 2); e.poke('sc_points', 3); e.poke('sc_points', 0, 1);
  const ft = 0xFB;   /* (3.98 : flag_tile retirée de la ROM ; tuile fixe, flaga.s) */
  let flags = 0;
  const rpE = rePoke(e);
  for (let f = 0; f < 60 * 60 * 3 && !flags; f++) {
    rpE(); e.run(1);
    if (e.peek('cer') === 5 && e.peek('cer_t') === 60) { for (let i = 0; i < 64; i++) if (e.peek('oam_buf', i * 4 + 1) === ft && e.peek('oam_buf', i * 4) < 0xEF) flags++; }
  }
  check(flags === 6, `changement de côté : 6 drapeaux des supporters dans les tribunes (${flags})`);
  const o = boot(); startWith(o, { FMT: 2, REPLAY: 0 }); allCpu(o);
  let seq = '', up = 0;
  for (let f = 0; f < 60 * 60 * 6 && !seq.endsWith('2340'); f++) {
    if (f === 600) o.poke('rally_hits', 12);
    o.run(1);
    const v = o.peek('ola_on'); if (!seq.endsWith(String(v))) seq += v;
    if (v === 3 && !up) { const vm = o.nes.ppu.vramMem; for (let r = 4; r < 30; r++) for (const c of [0, 1, 2, 3, 28, 29, 30, 31]) { const t = vm[0x2000 + r * 32 + c]; if (t >= 9 && t <= 12) up++; } }
  }
  check(seq.includes('2340') && up > 100, `standing ovation : les tribunes se lèvent, restent debout, se rassoient (${seq}, ${up} spectateurs debout)`);
}
{
  // (2.75) coup selon la hauteur de la balle : avant le rebond, smash au-dessus
  // de 24 px, volée en dessous ; après le rebond, smash au-dessus de 30 px
  const e = boot(); startWith(e, { FMT: 2, REPLAY: 0 }); allCpu(e);
  let bad = [], hi = 0;
  for (let f = 0; f < 60 * 60 * 15 && hi < 3; f++) {   /* (balles hautes plus rares depuis la 2.77i : jusqu'à 3 smashs, 15 min au plus) */
    const z = e.peekS16('bz') >> 6, b = e.peek('bounces'), h0 = e.peek('hitter'), inc = e.peek('last_shot');
    e.run(1);
    if (e.peek('hitter') !== h0 && e.peek('ms') === 2 && !e.peek('b_serve')) {
      // (après le rebond, B garde le lob ou l'amortie demandés ; 2.76 : smash
      // après le rebond seulement sur un lob reçu)
      const ls = e.peek('last_shot'), smash = ls === 7, want = z > (b ? 30 : 24) && !(b && (ls === 2 || ls === 3)) && !(b && inc !== 2);
      if (want) hi++;
      if (smash !== want && Math.abs(z - (b ? 30 : 24)) > 2) bad.push(`${b ? 'après' : 'avant'} rebond ${z} px : ${e.peek('last_shot')}`);
    }
  }
  check(hi > 0 && bad.length === 0, `coup selon la hauteur : smash sur balle haute avant ou après le rebond (${hi}), volée ou coup normal plus bas${bad.length ? ' — ' + bad.slice(0, 3).join(', ') : ''}`);
}
{
  // (2.74) lob : après son rebond, il reste frappable (62 px de haut au plus)
  // jusqu'à ce qu'il quitte l'écran : il se reprend aussi juste avant le
  // second rebond (avant : 90 à 110 px, hors d'atteinte et hors de l'écran)
  const e = boot(); startWith(e, { FMT: 2, REPLAY: 0 }); allCpu(e);
  let n = 0, zmax = 0, seen = false;
  for (let f = 0; f < 60 * 60 * 12 && n < 4 && app(e) === AS.MATCH; f++) {
    e.run(1);
    if (e.peek('ms') === 2 && e.peek('last_shot') === 2 && e.peek('bounces') <= 1) {
      for (let q = 0; q < e.peek('npl'); q++) if ((q & 1) !== e.peek('hitter')) e.poke('plx', 0, q * 2), e.poke('plx', 48 >> 2, q * 2 + 1);   /* (receveur écarté : la balle va au bout de sa course) */
      const y = e.peekS16('by') >> 6;
      if (e.peek('bounces') === 1 && y > 8 && y < 240) { zmax = Math.max(zmax, e.peekS16('bz') >> 6); seen = true; }
    } else if (seen) { n++; seen = false; }
  }
  check(n >= 2 && zmax <= 62, `lob : après le rebond, toujours à portée (${n} lobs, ${zmax} px de haut au plus)`);
}
{
  // perspective : la tuile $5F (vide, bord du court) n'est plus prise par le
  // filet du bandeau (traits horizontaux entre le public et le court, 2.71-2.72)
  const e = boot(); startWith(e, { FMT: 3, VIEW: 1 }); allCpu(e); e.run(600);
  runUntil(e, () => e.peek('band_vis') === 3, 60 * 60 * 3);   /* (3.00 : bandeau monté au moins une fois, plus au premier service) */
  const vm = e.nes.ppu.vramMem;
  check(vm.slice(0x5F0, 0x600).every(v => v === 0) && vm.slice(0xFF0, 0xFF8).some(v => v), 'perspective : tuile $5F vide (bord du court), filet du bandeau sur $FF');
}
{
  // survol du stade avant une finale : plan large du stade, bandeau du tournoi fixe
  const e = boot(); startWith(e, { MODE: MODE.COMP, COMP: 0, FMT: 3 }); skipIntro(e);
  let m = 0;
  while (scr(e) === SS.COMP && m < 2) {
    toMatch(e);
    e.poke('sc_winner', 0); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 2);
    runUntil(e, () => app(e) === AS.SCREENS, 60); e.run(20); m++;
    e.tap('A'); e.run(40); skipIntro(e);
  }
  e.tap('A');
  let fb = 0; while (scr(e) !== 12 && fb < 120) { e.run(1); fb++; }
  const fly = scr(e) === 12;
  console.log('  (survol : construit en ' + fb + ' trames)');
  runUntil(e, () => e.peek16('fly_t') >= 120, 300);
  /* (3.51) bandeau du tournoi fixe, le stade entier défile d'un bloc ;
     court aux vraies proportions (224 x 104 px) */
  const sky = e.peek('scroll_x') | e.peek('scroll_nt'), st = e.peek('fly_x', 0), ct = e.peek('fly_x', 1), t = e.peek16('fly_t');
  const v = (a) => e.nes.ppu.vramMem[a];
  const title = e.text(9, 2, 14) === 'ROYAL MARTINOT' && e.text(9, 3, 13) === '- LA FINALE -';   /* (3.98 : rangées 2 et 3, mini NES) */
  /* (3.71) court descendu de 4 px (coins $CF/$D0 à gauche, $D1/$CE à droite),
     filet rangées 12 à 25 ; caméra qui ralentit jusqu'au court centré (128) */
  const court = v(0x2000 + 12 * 32 + 18) === 0xCF && v(0x2400 + 12 * 32 + 14) === 0xD1 && v(0x2000 + 25 * 32 + 18) === 0xD0
    && v(0x2400 + 25 * 32 + 14) === 0xCE && v(0x2400 + 11 * 32) < 0xCB
    && [12, 13, 19, 25].every(y => [0xCB, 0xCC, 0xCD].includes(v(0x2400 + y * 32)));
  runUntil(e, () => scr(e) === SS.PRESENT, 400);
  check(fly && sky === 0 && st === ct && st === 128 - (((128 - t) * (128 - t)) >> 7)   /* (3.73 : balayage en 128 trames, puis le court tenu) */ && st > 0 && title && court && scr(e) === SS.PRESENT,
    `finale : survol du stade (bandeau fixe ${sky}, stade ${st}/${ct}, titre ${title}, court ${court}), puis l'affiche`);
}
}
if (sec('Ralenti : gros plan et zoom')) {
console.log('Ralenti : gros plan et zoom');
{
  // version 2.67 : pendant le ralenti, gros plan de la frappe décisive puis
  // arrêt sur image zoomé (x 2) au rebond ; retour au court à l'identique
  const court = (e) => { const vm = e.nes.ppu.vramMem, o = []; for (let ty = 4; ty < 30; ty++) for (let tx = 6; tx < 26; tx++) { const t = vm[0x2000 + ty * 32 + tx]; o.push(t, ...vm.slice(t * 16, t * 16 + 16)); } return o.join(','); };
  for (const view of [0, 1]) {
    const e = boot(); startWith(e, { FMT: 3, VIEW: view }); allCpu(e);
    let ref = null, seq = [], zoomOk = true, closeOk = false, back = [], f, slow = 0;
    for (f = 0; f < 60 * 60 * 10 && (back.length < 2 || !seq.includes(1) || e.peek('hl_mode') === 1); f++) {   /* (3.71 : gros plan suivi jusqu'au bout, même s'il vient après deux zooms) */   // (3.49 : gros plan d'un coup gagnant, sans zoom si la balle n'est pas limite)   // (2.77 : la séquence gros plan + zoom, où qu'elle soit ; un zoom rapide peut venir avant)
      const m0 = e.peek('hl_mode');
      e.run(1);
      const m = e.peek('hl_mode');
      if (e.peek('ms') === 5 && !m && !m0 && ref === null) ref = court(e);
      if (m && !m0) { seq.push(m); if (m === 2 && !e.peek('hl_quick')) slow++; }
      if (m === 1 && e.peek('hl_t') === 40) closeOk = e.nes.ppu.vramMem[0x2000 + 15 * 32 + 16] !== 0 && e.peek('ctrl_swap') === 0;
      if (m === 2 && e.peek('hl_t') === 40 && !e.peek('hl_quick')) {   /* (3.49 : les balles limites passent par la caméra x 2 et la vue x 4) */
        const used = new Set(e.nes.ppu.vramMem.slice(0x2000, 0x23C0));
        zoomOk = zoomOk && e.peek('ctrl_swap') === 0x18 && used.size > 4 && used.size < 256;
      }
      if (!m && m0) { e.run(1); back.push(court(e) === ref && e.peek('ctrl_swap') === 0); }
      if (e.peek('ms') !== 5) ref = null;
    }
    check(seq.includes(1) && closeOk && zoomOk && slow === 0, `${view ? 'perspective' : 'à plat'} : gros plan de la frappe décisive ; zoom seulement sur les balles limites (3.49 : ${slow} zoom(s) d'une balle non limite ; ${seq.join(',')})`);
    check(back.length >= 2 && back.every(Boolean), `${view ? 'perspective' : 'à plat'} : retour au court à l'identique après chaque séquence (${back.join(',')})`);
  }
  // A pendant le gros plan : la séquence et le ralenti s'arrêtent
  const g = boot(); startWith(g, { FMT: 3 }); allCpu(g);
  runUntil(g, () => g.peek('hl_mode') === 1 && g.peek('hl_t') === 30, 60 * 60 * 6);
  g.tap('A'); runUntil(g, () => g.peek('hl_mode') === 0, 120); g.run(10);   /* (retour au court : une quinzaine de trames de rechargement) */
  check(g.peek('hl_mode') === 0 && g.peek('ctrl_swap') === 0 && g.peek('ms') !== 5, `A pendant le gros plan : retour au court, fin du ralenti (ms ${g.peek('ms')}, mode ${g.peek('hl_mode')}, t ${g.peek('hl_t')})`);
  // fin d'un vrai double (2.69) : portrait du vainqueur en pied, puis gros plan
  // de son partenaire, « VICTOIRE ! », puis les résultats
  {
    const d = boot(); startWith(d, { MODE: 1, TYPE: 1, FMT: 3, REPLAY: 0 }); allCpu(d);
    runUntil(d, () => d.peek('hl_mode') === 3, 60 * 60 * 30, () => { if (d.peek('cer') >= 4) d.poke('cer_skip', 1); });
    const w = d.peek('sc_winner'), np = d.peek('npl');
    runUntil(d, () => d.peek('hl_t') === 40, 100); const a = d.peek('hl_sp');
    const tx = []; for (let i = 0; i < 15 && d.peek('hl_txt', i); i++) tx.push(d.peek('hl_txt', i));
    runUntil(d, () => d.peek('hl_t') === 180, 200); const b = d.peek('hl_sp');
    runUntil(d, () => scr(d) === SS.RESULTS, 400);
    check(np === 4 && a === w && b === w + 2 && String.fromCharCode(...tx) === 'VICTOIRE !' && scr(d) === SS.RESULTS,
      `double : portrait du vainqueur, puis gros plan de son partenaire (« ${String.fromCharCode(...tx)} »), puis les résultats`);
  }
  // (2.80) joueur humain battu par l'ordinateur : poignée de main au
  // visage triste (cases du visage réécrites, extra2.c shake_sad_f)
  {
    const d = boot(); startWith(d, { FMT: 3, REPLAY: 0, P1: 0 });
    const c = d.addr('cfg'); d.nes.cpu.mem[c + CFG.CTRL] = 0; d.nes.cpu.mem[c + CFG.CTRL + 1] = 2;
    let f = 0; runUntil(d, () => d.peek('hl_mode') === 3, 60 * 60 * 10, () => { if (d.peek('cer') >= 4) d.poke('cer_skip', 1); if ((++f & 31) === 0) d.tap('A'); });
    runUntil(d, () => d.peek('hl_t') === 110, 300);
    const r = d.nes.rom.rom[30], o = d.addr('sad_p0') - 0x8000, v = d.nes.ppu.vramMem, n = r[o];
    let ok = n > 3;
    for (let k = 0; k < n; k++) {
      const q = o + 1 + k * 19, ad = r[q] | (r[q + 1] << 8), t = r[q + 2];
      if (v[ad] !== t) ok = false;
      for (let b = 0; b < 16; b++) if (v[t * 16 + b] !== r[q + 3 + b]) ok = false;
    }
    check(ok && d.peek('sc_winner') === 1 && d.peek('hl_sp') === 0, `défaite : poignée de main au visage triste (${n} cases, vainqueur ${d.peek('sc_winner')})`);
  }
  // (2.82) ralenti passé par A, puis A de nouveau avant que le bandeau du
  // score soit monté : cet appui ne le ferme plus d'avance (il n'apparaissait pas)
  {
    const d = boot(); d.bandSkip = false; startWith(d, { FMT: 3 });
    const c = d.addr('cfg'); d.nes.cpu.mem[c + CFG.CTRL] = 0; d.nes.cpu.mem[c + CFG.CTRL + 1] = 2;
    let f = 0, res = [];
    for (let k = 0; k < 2; k++) {
      runUntil(d, () => d.peek('ms') === 3 && d.peek('rp_pending') === 1, 20000, () => { if ((d.peek('ms') === 0 || d.peek('band_hold')) && (++f % 40) === 0) d.tap('A', 1, 2, 0); else if (d.peek('ms') === 1 && d.peek('sc_server') === 0 && d.peekS16('bvz') <= 0) d.tap('A', 1, 2, 0); });   /* (2.98 : premier service sans bandeau ; le joueur frappe le lancer) */
      runUntil(d, () => d.peek('ms') === 5, 600); d.run(20);   /* (3.01 : appui pendant le ralenti, quelle que soit sa durée) */
      d.down('A'); d.run(2); d.up('A'); d.run(4); d.down('A'); d.run(2); d.up('A');
      runUntil(d, () => !(d.peek('ms') === 5 || (d.peek('ms') === 3 && d.peek('rp_pending'))), 3000);
      let seen = 0; for (let i = 0; i < 150; i++) { d.run(1); if (d.peek('band_vis') === 3) seen++; }
      res.push(seen); d.tap('A', 1, 2, 0);
    }
    check(res.every(v => v > 20), `ralenti passé puis A trop tôt : le bandeau du score apparaît quand même (${res.join(', ')} trames)`);
  }
  // club nudiste (2.79) : gros plans comme ailleurs, censurés : mosaïque
  // ($F9/$FA) sur le corps, tenue couleur de peau
  const n = boot(); n.poke('nude_unlocked', 1); startWith(n, { FMT: 3, ENV: 3 }); allCpu(n);
  let rep = 0, hl = 0, pm = 0, mos = 0, skin = false;
  for (let f = 0; f < 60 * 60 * 4 && !mos; f++) {
    n.run(1); const m = n.peek('ms'); if (m === 5 && pm !== 5) rep++; pm = m;
    if (n.peek('hl_mode') === 1 && n.peek('hl_t') === 30) {
      hl++; const vm = n.nes.ppu.vramMem; for (let a = 0x2000; a < 0x23C0; a++) if (vm[a] === 0xF9 || vm[a] === 0xFA) mos++;
      skin = n.peek('pal_buf', 9) === n.peek('pal_buf', 5);
    }
  }
  check(rep > 0 && hl > 0 && mos > 4 && skin, `club nudiste : ralentis (${rep}) avec gros plan censuré (${mos} tuiles de mosaïque, tenue couleur de peau ${skin})`);
  // réglage RALENTIS « OUI, SIMPLE » (2.69) : ralentis sans gros plan ni zoom
  const q = boot(); startWith(q, { FMT: 3, REPLAY: 2 }); allCpu(q);
  let rq = 0, hq = 0, zq = 0, zn = 0, pq = 0;
  for (let f = 0; f < 60 * 60 * 4; f++) { q.run(1); const m = q.peek('ms'); if (m === 5 && pq !== 5) rq++; if (q.peek('hl_mode') === 1) hq++; if (q.peek('hl_mode') === 2) { zq++; if (!q.peek('hl_quick')) zn++; } pq = m; }
  check(rq > 0 && hq === 0 && zn === 0, `RALENTIS « OUI, SIMPLE » : ralentis (${rq}) sans gros plan ; zoom seulement sur les balles limites (${zq} trames, dont ${zn} hors balle limite ; 3.49)`);
  // plans télé HD (2.73) : ramasseuse au changement de côté, public après un long échange
  // (3.71 : la ramasseuse seulement quand il y a des balles neuves ; un
  // changement de côté sans balles neuves n'a plus son plan)
  for (const nb of [5, 1]) {
    const k = boot(); startWith(k, { FMT: 3, REPLAY: 1 }); allCpu(k);
    k.cerSkip = false; k.poke('cer_skip', 0); k.poke('sc_games', 2); k.poke('sc_points', 3); k.poke('sc_points', 0, 1); k.poke('sc_balls', nb);
    if (nb === 5) {
      let seen = false, sat = false; const rp5 = rePoke(k);
      for (let f = 0; f < 60 * 60 * 3; f++) { rp5(); k.run(1); const c5 = k.peek('cer'); if (c5 === 5) { sat = true; if (k.peek('cer_t') < 240) k.poke('cer_t', 245); } if (k.peek('hl_mode') === 4) seen = true; if (sat && c5 === 0) break; }
      check(sat && !seen, `changement de côté sans balles neuves : pas de plan de la ramasseuse (assis ${sat}, ramasseuse ${seen})`);
      continue;
    }
    let kid = false, pal = false, txt = '', back = false;
    const rpK = rePoke(k);
    for (let f = 0; f < 60 * 60 * 3 && !back; f++) {
      rpK(); k.run(1);
      if (k.peek('cer') === 5 && k.peek('cer_t') < 240) k.poke('cer_t', 245);
      if (k.peek('hl_mode') === 4) {
        kid = true;
        if (k.peek('hl_t') === 60) { pal = k.peek('pal_buf', 5) === 0x36 && k.peek('pal_buf', 9) === 0x2B; const a = []; for (let i = 0; i < 15 && k.peek('hl_txt', i); i++) a.push(k.peek('hl_txt', i)); txt = String.fromCharCode(...a); }
      } else if (kid) { k.run(20); back = k.peek('cer') === 6 && k.peek('ctrl_swap') === 0 && k.peek('scroll_x') === 0 && app(k) === AS.MATCH; }
    }
    check(kid && pal && txt === 'BALLES NEUVES' && back, `ramasseuse au changement de côté avec balles neuves (« ${txt} », tenue verte ${pal}), puis retour au court (${back})`);
  }
  {
    const c = boot(); startWith(c, { FMT: 3, REPLAY: 1 }); allCpu(c);
    runUntil(c, () => c.peek('hl_mode') === 1, 60 * 60 * 15); c.poke('rally_hits', 22);   /* (20 frappes au moins depuis la 2.75) */
    runUntil(c, () => c.peek('hl_t') === 90, 200);
    const cp = c.peek('pal_buf', 5) === 0x36 && c.peek('pal_buf', 9) === 0x2B;
    runUntil(c, () => c.peek('hl_mode') === 0, 200);
    check(cp && c.peek('ctrl_swap') === 0, `long échange : le public debout à la place du gros plan de joie (${cp})`);
  }
  // ace (2.70) : vitesse du service affichée façon télé, « ACE ! / xxx KM/H »
  {
    const a = boot(); startWith(a, { FMT: 3 });
    const tx = (s) => String.fromCharCode(...Array.from({ length: 14 }, (_, i) => a.peek(s, i)).filter(v => v)).trim();
    let m2 = '';
    for (let f = 0; f < 60 * 60 * 3 && !m2; f++) {
      if (a.peek('ms') === 0 && a.peek('sc_server') === 0) { a.tap('A'); a.run(14); a.tap('A'); }
      if (a.peek('ms') === 2) { a.poke('plx', 0, 2); a.poke('plx', 5, 3); }   /* receveur tenu loin de la balle */
      a.run(1);
      if (tx('msg1') === 'UN ACE !') m2 = tx('msg2');
    }
    const k = parseInt(m2, 10), vm = a.peek('st_vmax', 0) + 80;
    check(/^\d{3} KM\/H$/.test(m2) && k >= 100 && k <= 260, `ace : vitesse du service affichée (« ${m2} »)`);
    check(vm >= k && vm <= 260, `service le plus rapide du match retenu pour les statistiques (${vm} km/h)`);
  }
}
}
if (sec('Présentation et pause')) {
console.log('Présentation et pause');
{
  const e = boot(); toMenu(e); e.tap('START'); runUntil(e, () => scr(e) === SS.PRESENT && e.text(3, 2, 12) === 'MATCH AMICAL', 40);
  check(scr(e) === SS.PRESENT && e.text(3, 2, 12) === 'MATCH AMICAL', "présentation avant le match");
  e.tap('A'); e.run(30);
  check(app(e) === AS.MATCH && e.peek('cur_bank') === 0, 'A lance le match (banque 0)');
  e.tap('START');
  check(e.peek('paused') === 1, 'START ouvre le menu de pause');
  const x = e.peek16('plx'); e.run(30);
  check(e.peek16('plx') === x, 'le jeu est figé en pause');
  e.tap('DOWN'); e.tap('A'); runUntil(e, () => app(e) === AS.SCREENS && scr(e) === SS.MENU, 40);   /* (3.94e : QUITTER sous JOUER ; 2.98 : à droite) */
  check(app(e) === AS.SCREENS && scr(e) === SS.MENU, 'QUITTER ramène au menu');
}
{
  // (3.77b) en match, seules les manettes des joueurs humains : à 1 joueur,
  // START de la manette 2 ne fait rien ; à 2 joueurs, la manette 2 met la
  // pause et la règle ; après le match, les deux manettes de nouveau
  const e = boot(); toMenu(e); e.tap('START'); runUntil(e, () => scr(e) === SS.PRESENT, 40); e.tap('A'); e.run(30);
  const blk = [e.peek('pad_blk'), e.peek('pad_blk', 1)];
  e.tap('START', 2); const a = e.peek('paused');
  e.tap('START'); const b = e.peek('paused');
  e.tap('DOWN'); e.tap('A'); runUntil(e, () => app(e) === AS.SCREENS && scr(e) === SS.MENU, 40);
  const after = [e.peek('pad_blk'), e.peek('pad_blk', 1)];
  const e2 = boot(); startWith(e2, { MODE: MODE.P2, FMT: 3 }); e2.run(30);
  e2.tap('START', 2); const c = e2.peek('paused'); e2.tap('DOWN', 2); const cur = e2.peek('pause_cur'); e2.tap('START', 2); e2.run(5); const d = e2.peek('paused');
  check(blk[0] === 0 && blk[1] === 255 && a === 0 && b === 1 && after[0] === 0 && after[1] === 0 && c === 2 && cur === 1 && d === 0,   /* (4.00 : paused = 2, la manette qui l'a mise) */
    `manettes en match : 1 joueur, manette 2 bloquée (${blk}), START manette 2 ${a}, manette 1 ${b} ; après le match ${after} ; 2 joueurs, pause par la manette 2 (${c}, curseur ${cur}, reprise ${d})`);
}
{
  // (3.86) pause : le bandeau fait défiler le score puis les statistiques du match
  // (rangées 14 et 15 de l'écran 1, $2400 : lues comme les rangées 46 et 47)
  const e = boot(); startWith(e, { FMT: 0 }); allCpu(e); e.run(2400);
  e.tap('START'); e.run(30);
  const rd = () => { let t = ''; for (let y = 46; y < 48; y++) t += e.text(0, y, 32).replace(/\0/g, ' ') + '|'; return t.replace(/ +/g, ' '); };
  const t0 = rd(); e.run(200); const t1 = rd(); e.run(192); const t2 = rd();
  e.tap('START'); e.run(30); const p = e.peek('paused');
  check(t1.includes('1ERES BALLES') && t2.includes('ACES') && !t0.includes('ACES') && p === 0,
    `pause : pages du bandeau « ${t0} » puis « ${t1} » puis « ${t2} », reprise ${p}`);
}
{
  // (2.98) pause : VUE change la vue du court (à plat / perspective), retenue
  const e = boot(); e.bandSkip = false; startWith(e, { FMT: 3, VIEW: 0, REPLAY: 0 }); allCpu(e); e.run(200);
  e.tap('START'); e.tap('RIGHT'); e.tap('DOWN');   /* (3.94e : grille, VUE en bas à droite) */
  const lbl = e.text(14, 3, 17).trim();
  e.tap('A'); e.run(30);   /* (3.77 : 22 trames, le stade fabrique les tuiles de son public) */
  const p1 = e.peek('persp'), lbl2 = e.text(14, 3, 17).trim(), saved = e.peek('opt_val', 24);
  e.tap('START'); e.run(10);
  const clear = e.text(7, 3, 18).trim() === '' && e.peek('paused') === 0;
  const rh = e.peek('rally_hits'); runUntil(e, () => e.peek('rally_hits') !== rh || e.peek('ms') === 0, 600);
  e.tap('START'); e.tap('RIGHT'); e.tap('DOWN'); e.tap('A'); e.run(20); const p2 = e.peek('persp'); e.tap('START'); e.run(5);
  check(lbl === '> VUE A PLAT' && p1 === 1 && lbl2 === '> VUE PERSPECTIVE' && saved === 1 && clear && p2 === 0 && app(e) === AS.MATCH,
    `pause : VUE passe à la perspective (« ${lbl} » > « ${lbl2} », réglage ${saved}), lignes effacées à la reprise (${clear}), puis retour à plat (${p2})`);
}
{
  // affiche VS (2.63) : glissade des bustes par l'interruption par ligne de la MMC3
  const e = boot(true); toMenu(e); e.tap('START');   /* (cette vérification lit l'image) */
  for (let i = 0; i < 80 && !(e.peek('split_on') && e.peek('split_o') > 20 && e.peek('split_o') < 60); i++) e.run(1);
  e.run(1);
  const fb = e.frameBuf, bg = fb[100 * 256 + 128];
  const cnt = (y, x0, x1) => { let n = 0; for (let x = x0; x < x1; x++) if (fb[y * 256 + x] !== bg) n++; return n; };
  let ev = 0, od = 0, evR = 0, odR = 0;
  for (let y = 32; y < 144; y += 2) { ev += cnt(y, 8, 100); od += cnt(y + 1, 8, 100); evR += cnt(y, 156, 248); odR += cnt(y + 1, 156, 248); }
  check(e.peek('split_on') === 1 && ev > 300 && od === 0 && odR > 300 && evR === 0,   // (bustes en cours d'entrée : couleurs sombres proches du fond selon le personnage)
    `glissade : buste gauche sur les lignes paires, droit sur les impaires (${ev}/${od}, ${odR}/${evR})`);
  const os = new Set(); for (let i = 0; i < 40; i++) { e.run(1); if (e.peek('split_on')) os.add(e.peek('split_o')); }
  check([...os].every((o) => o % 8 === 0) && os.size >= 4, `glissade par pas de 8 px (décalage fin toujours nul : rien ne bouge en cours de ligne) : ${[...os].join(' ')}`);
  let gap = 0; for (let y = 40; y < 140; y++) if (cnt(y, 0, 100) === 0 && cnt(y + 1, 0, 100) > 0 && cnt(y - 1, 0, 100) > 0) gap++;
  check(e.peek('split_on') === 0 && e.nes.cpu.F_INTERRUPT === 1 && gap === 0, `fin de l'entrée : interruption coupée, bustes pleins (${gap} lignes vides)`);
  const f = boot(); toMenu(f); f.tap('START'); f.run(12); f.tap('B'); f.run(40);
  check(scr(f) === SS.MENU && f.peek('split_on') === 0 && f.nes.cpu.F_INTERRUPT === 1, 'B pendant la glissade : retour au menu, interruption coupée');
}

}
if (sec('Service : lancer visible pour le joueur du haut')) {
console.log('Service : lancer visible pour le joueur du haut');
{
  const e = boot(); startWith(e, { MODE: MODE.P2 });
  runUntil(e, () => e.peek('ms') === 0, 300);
  e.poke('sc_server', 1); { const a = e.addr('ply') + 2, v = (48 - 2) * 64; e.nes.cpu.mem[a] = v & 255; e.nes.cpu.mem[a + 1] = v >> 8; } e.run(2);   /* (3.31 : placé en serveur, 2 px derrière sa ligne : en receveur, il est désormais 8 px plus loin) */
  e.tap('A', 2, 2, 1);
  check(e.peek('ms') === 1, 'la manette 2 lance la balle (serveur du haut)');
  const ys = []; for (let i = 0; i < 40 && e.peek('ms') === 1; i++) { e.run(1); ys.push(e.nes.cpu.mem[0x200]); }
  const mn = Math.min(...ys), mx = Math.max(...ys);
  check(mn > 9 && mx - mn >= 8, `la balle monte et descend à l'écran (y ${mn}..${mx})`);
  runUntil(e, () => e.peekS16('bvz') <= 0, 40);
  e.tap('A', 2, 2, 1);
  check(e.peek('ms') === 2 || e.peek('ms') === 3, 'A (manette 2) frappe le service');
  check(e.peek('hitter') === 1, 'le serveur du haut est bien le frappeur');
}

}
if (sec('Balle ratée : elle sort de l\'écran')) {
console.log('Balle ratée : elle sort de l\'écran');
{
  const e = boot(); startWith(e, {});
  runUntil(e, () => e.peek('ms') === 0, 300);
  e.poke('sc_server', 1);            // l'ordinateur sert, le joueur ne bouge pas
  runUntil(e, () => e.peek('ms') === 2, 300);
  let maxY = 0, gone = false, stuckFrames = 0, lastY = -1;
  for (let i = 0; i < 400 && !gone; i++) {
    e.run(1);
    const y = e.peekS16('by') / 64;
    if (e.peek('b_vis') === 0) gone = true;
    else { maxY = Math.max(maxY, y); stuckFrames = (y === lastY && e.peekS16('bvy') === 0 && e.peek('ms') === 3) ? stuckFrames + 1 : 0; lastY = y; }
    if (stuckFrames > 30) break;
  }
  check(gone && maxY > 236, `la balle ratée continue jusqu'au bas de l'écran puis disparaît (y max ${maxY.toFixed(0)})`);
}

}
if (sec('Filet effleuré au service (let)')) {
console.log('Filet effleuré au service (let)');
{
  const e = boot(); startWith(e, {});
  runUntil(e, () => e.peek('ms') === 0, 300);
  e.poke('sc_server', 0); e.run(1);
  // balle de service juste avant le filet, à hauteur de bande, vers le carré gauche
  const set16 = (n, v) => { e.poke(n, v & 255); e.poke(n, (v >> 8) & 255, 1); };
  e.poke('ms', 2); e.poke('b_vis', 1); e.poke('b_live', 1); e.poke('b_serve', 1); e.poke('hitter', 0);
  e.poke('bounces', 0); e.poke('faults', 0); e.poke('bgrav', 6);
  set16('bx', 110 * 64); set16('by', 134 * 64); set16('bz', 6 * 64);
  set16('bvx', 0); set16('bvy', -3 * 64); set16('bvz', 0);
  e.run(1);
  check(e.peek('b_netcord') === 1, 'la balle touche la bande et passe');
  runUntil(e, () => e.peek('ms') !== 2, 120);
  check(e.peek('end_reason') === 3 && e.peek('faults') === 0, 'service à remettre (LET), pas de faute');
}


}
if (sec('Matchs complets CPU contre CPU (format rapide)')) {
console.log('Matchs complets CPU contre CPU (format rapide)');
for (let s = 0; s < 6; s++) {
  const r = fullMatch(`simple ${SURF[s]}/${ENV[s % 3]}/${COND[(s + 1) % 3]}`,
    { FMT: 3, SURF: s, ENV: s % 3, COND: (s + 1) % 3, LEVEL: s % 3, P2: (s + 4) % 10 }, 60 * 60 * 25);
  totalReplays += r.replays;
}
{
  const r = fullMatch('double dur/salle', { MODE: MODE.P2, FMT: 3, TYPE: 1, SURF: 2, ENV: 2 }, 60 * 60 * 25);
  totalReplays += r.replays;
}
check(totalReplays > 0, `ralentis déclenchés sur les beaux points (${totalReplays})`);

}
if (sec('Revanche et palmarès')) {
console.log('Revanche et palmarès');
{
  const e = boot(); startWith(e, { FMT: 3 });
  runUntil(e, () => app(e) === AS.SCREENS, 60 * 60 * 25, () => botStep(e));
  e.releaseAll(); e.run(20);
  check(scr(e) === SS.RESULTS, 'match humain (robot) terminé');
  const pl = e.peek16('sv', 4);
  check(pl === 1, 'palmarès : 1 match joué enregistré');
  e.tap('A'); runUntil(e, () => app(e) === AS.MATCH, 60);
  check(app(e) === AS.MATCH, 'A : revanche immédiate');
  allCpu(e);
  runUntil(e, () => app(e) === AS.SCREENS, 60 * 60 * 25); e.run(20);
  check(scr(e) === SS.RESULTS && spOk(e), 'second match enchaîné terminé');
  // chaque écran : attendre qu'il soit allumé avant d'appuyer (pendant un
  // fondu, la boucle principale ne lit pas les manettes)
  const lit = (st) => runUntil(e, () => scr(e) === st && e.peek('ppu_mask') !== 0 && e.peek('fade_lvl') === 0, 120);
  e.tap('B'); lit(SS.MENU); e.tap('B'); lit(SS.TITLE);
  e.tap('UP'); e.tap('A'); lit(SS.PALMARES);   /* (3.90 : dernier onglet) */ e.run(2);
  check(scr(e) === SS.PALMARES && e.text(3, 6, 6) === 'SIMPLE' && e.text(11, 5, 5) === 'JOUES', 'écran palmarès');
  e.tap('RIGHT'); e.run(8); e.tap('RIGHT'); e.run(8);
  check(e.text(3, 5, 12) === "RECORDS D'EN", "page des records d'entraînement");
}

}
if (sec('Entraînement : 10 exercices')) {
console.log('Entraînement : 10 exercices');
for (let ex = 0; ex < 10; ex++) {
  const e = boot(); startWith(e, { MODE: MODE.TRAIN, EX: ex, COUNT: 0 });
  let tut = [ ['A'], ['B', 'DOWN'], ['B', 'UP'], ['A', 'LEFT'] ];
  let twb = -1;   /* (4.01) tutoriel, étape 6 : balle déjà tentée */
  const ok = runUntil(e, () => app(e) === AS.SCREENS, 60 * 60 * 8, () => {
    const ms = e.peek('ms'), st = e.peek('tr_step');
    if ((ex === 5 || (ex === 8 && (st === 4 || st === 5))) && e.peek('sc_server') === 0 && (ms === 0 || ms === 1)) {
      e.releaseAll();
      if (ms === 0 && (e.frames % 20) === 0) e.down('A');
      if (ms === 1 && st === 5) { e.down('A'); e.down('B'); }   /* (4.01) service à la cuillère : A + B au lancer */
      else if (ms === 1 && e.peekS16('bvz') <= 0) e.down('B');
      return;
    }
    if (ex === 8) botStep(e, tut[Math.min(e.peek('tr_step'), 3)]);
    else botStep(e);
  });
  e.releaseAll(); e.run(20);
  check(ok && scr(e) === SS.TRAIN_RES && e.peek('tr_score') > 0,
    `${EXN[ex]} : exercice terminé (${e.peek('tr_score')} pts / ${e.peek('tr_total')})`);
  if (ex === 9) {
    // (3.47) placement : part des balles bien placées sur l'écran des
    // résultats, record gardé dans le bloc des records (sw_rec[10])
    const sc = e.peek('tr_score'), tot = e.peek('tr_total');
    const pct = sc >= tot ? '100 %' : `${String(Math.floor(sc * 100 / tot)).padStart(2, '0')} %`;
    const row = e.text(6, 16, 14), val = e.text(24, 16, 5).replace(/\0/g, ' ').replace(/ +/g, ' ').trim();
    check(row === 'BIEN PLACEES :' && val === pct.replace(/^0/, ' ').trim() && e.peek('sw_rec', 10) === sc,
      `placement : « ${row} ${val} » (${sc} / ${tot}, attendu ${pct}), record ${e.peek('sw_rec', 10)}`);
  }
}

}
if (sec('Compétitions')) {
console.log('Compétitions');
// Grand Martinot : écran d'annonce d'un tournoi (état 10) avant son écran d'étape
{
  // le Grand Martinot : 4 tournois de 16 (huitièmes, quarts, demis, finale),
  // dur, terre battue, gazon, dur ; les 16 matchs gagnés : Grand Chelem
  const g = boot(); startWith(g, { MODE: MODE.COMP, COMP: 5, FMT: 3, ENV: 2, COND: 2 });
  // (3.74) l'image du tournoi (fanfare) d'abord, puis l'écran d'étape (le tableau)
  const ga = gmImage(g);
  check(ga.mus === 11 && ga.name === "OPEN D'AUGUSTRALIE" && ga.tiles > 500 && scr(g) === SS.COMP && g.text(3, 5, 18) === "OPEN D'AUGUSTRALIE",
    `Grand Martinot : image de l'Open d'Augustralie (fanfare ${ga.mus}, ${ga.tiles} octets d'image) après la bande-annonce, puis le tableau`);
  check(g.peek('c_env') === 0 && g.peek('c_cond') === 0, 'Grand Martinot : toujours au stade, de jour (lieu et conditions imposés)');
  check(scr(g) === SS.COMP && g.peek('c_n') === 16 && g.text(3, 5, 18) === "OPEN D'AUGUSTRALIE" && g.text(3, 6, 18) === 'HUITIEME DE FINALE',
    `Grand Martinot : 16 joueurs, « ${g.text(3, 5, 18)} », ${g.text(3, 6, 18)}`);
  const names = new Set(); for (let i = 0; i < 16; i++) names.add(g.peek('c_pl', i));
  check(names.size === 16, `Grand Martinot : 16 joueurs différents`);
  // présentation du match, puis le match (sans image : déjà montrée)
  const gb = toMatch(g);
  check(gb.mus === 0 && app(g) === AS.MATCH, `Grand Martinot : du tableau au match sans repasser par l'image (${gb.mus})`);
  {
    const h = boot(); startWith(h, { MODE: MODE.COMP, COMP: 5, FMT: 3 });
    const seen = [];
    for (let m = 0; m < 5; m++) {
      seen.push(gmImage(h).mus); toMatch(h);
      h.poke('sc_winner', 0); h.poke('sc_over', 1); h.poke('ms', 4); h.poke('hl_fin', 1); h.poke('ms_timer', 2);
      runUntil(h, () => app(h) === AS.SCREENS, 60); runUntil(h, () => scr(h) === SS.RESULTS && litScr(h), 120);
      h.tap('A'); runUntil(h, () => scr(h) !== SS.RESULTS && litScr(h), 120);
    }
    check(seen.join(',') === '11,0,0,0,12', `image avant le tableau du premier tour de chaque tournoi seulement (Debogarros au 5e : ${seen})`);
  }
  const { e, matches } = playComp(5, {}, () => true);
  for (let k = 0; k < 5 && scr(e) !== SS.COMP_END; k++) { e.tap('A'); e.run(60); }
  e.run(30);
  const podTxt = gmPodTxt(e);
  check(matches === 16 && scr(e) === SS.COMP_END && e.peek('c_rank') === 1 && e.peek('c_slam') === 1 && podTxt.includes('GRAND CHELEM !') && podTxt.includes('BANDEAU'),
    `Grand Martinot : 16 matchs gagnés, Grand Chelem et podium (${matches} matchs)`);
  // en double : 8 équipes ; une défaite ne termine que le tournoi en cours
  const r = playComp(5, { TYPE: 1, P2: 3 }, (m) => m !== 1);
  for (let k = 0; k < 5 && scr(r.e) !== SS.COMP_END; k++) { r.e.tap('A'); r.e.run(60); }   // (comme en simple : jusqu'à l'écran de fin)
  check(r.e.peek('c_n') === 8 && r.matches === 11 && r.e.peek('c_slam') === 0 && scr(r.e) === SS.COMP_END,
    `Grand Martinot en double : 8 équipes, défaite en demi au 1er tournoi puis 3 tournois (${r.matches} matchs), pas de Grand Chelem [c_n ${r.e.peek('c_n')}, slam ${r.e.peek('c_slam')}, écran ${scr(r.e)}, rang ${r.e.peek('c_rank')}]`);
  // menu : explication de la compétition sous le curseur
  const m = boot(); toMenu(m); setOpts(m, { MODE: MODE.COMP, COMP: 5 }); m.tap('B'); m.run(30); toMenu(m); m.run(10);
  m.poke('cursor', rowOf(m, O.COMP)); m.run(8);
  const h = m.text(2, 24, 28).trim(), h4 = m.text(2, 27, 28).trim();
  m.poke('cursor', rowOf(m, O.LEVEL)); m.run(8);
  check(rowOf(m, O.ENV) < 0 && rowOf(m, O.COND) < 0 && rowOf(m, O.SURF) < 0, 'menu du Grand Martinot : ni lieu, ni conditions, ni surface (imposés)');
  check(h.startsWith('4 TOURNOIS DE 16') && h4.includes('CHELEM') && m.text(2, 24, 28).trim() !== h && m.text(0, 26, 32).includes('HAUT/BAS : LIGNE <> : VALEUR'),
    `menu : explication de la compétition (« ${h} »), puis aide de la ligne et touches`);
}
{
  // le Martinworld Tour : 8 tournois de 8 (quarts, demis, finale), un par surface, et le Ratodrome (3.87)
  const g = boot(); startWith(g, { MODE: MODE.COMP, COMP: 6, FMT: 3, ENV: 3, COND: 2, SURF: 4 });
  const row = (e, y) => e.text(0, y, 32).replace(/\0/g, ' ').trim();
  runUntil(g, () => litScr(g), 90);
  check(g.peek('c_env') === 0 && g.peek('c_cond') === 0 && g.peek('c_n') === 8 && g.peek('c_type') === 6,
    'Martinworld Tour : 8 joueurs, au stade, de jour');
  {
    const ga = gmImage(g);
    check(ga.mus === 11 && ga.name === "OPEN D'AUGUSTRALIE" && ga.head === 'MARTINWORLD RAT TOUR' && ga.rank === 'TOURNOI 1/8 : DUR' && scr(g) === SS.COMP,
      `Martinworld Tour : image du 1er tournoi avant le tableau (« ${ga.rank} »)`);
  }
  // chaque tournoi : annonce (image, fanfare, rang), surface, nom ; une défaite au 1er tour à chaque fois
  const h = boot(); startWith(h, { MODE: MODE.COMP, COMP: 6, FMT: 3 });
  const seen = [], surfs = [], names = [], ranks = [], pals = [], envs = [];
  for (let m = 0; m < 8; m++) {
    const an = gmImage(h); toMatch(h);
    seen.push(an.mus); if (an.mus) { ranks.push(an.rank); names.push(an.name); pals.push(an.pal); }
    surfs.push(h.peek('cfg', 14)); envs.push(h.peek('c_env'));
    h.poke('sc_winner', 1); h.poke('sc_over', 1); h.poke('ms', 4); h.poke('hl_fin', 1); h.poke('ms_timer', 2);
    runUntil(h, () => app(h) === AS.SCREENS, 60); runUntil(h, () => scr(h) === SS.RESULTS && litScr(h), 120);
    h.tap('A'); runUntil(h, () => scr(h) !== SS.RESULTS && litScr(h), 120);
  }
  check(seen.join(',') === '11,15,12,13,16,14,17,9', `Martinworld Tour : 8 annonces et 8 fanfares (${seen.join(',')})`);
  // (3.68) texte des annonces net : lettre claire (couleur 3), ombre sombre
  // (couleur 1) ; à Rio, brun ombré de vert foncé, et aux Alpes, gris ombré
  // de blanc, il paraissait flou
  check(pals.length === 8 && pals.every(([o, l]) => (l >> 4) >= 2 && (o >> 4) === 0 && (o & 15) !== 0 || (l >> 4) >= 2 && o === 0x0F),
    `Martinworld Tour : texte des 8 annonces lisible (ombre, lettre : ${pals.map(([o, l]) => o.toString(16) + '/' + l.toString(16)).join(' ')})`);
  check(names.join('/') === "OPEN D'AUGUSTRALIE/MARGAUX-LES-NEIGES/DEBOGARROS/MARTINBLEDON/RIO DE BRUNEIRO/US OPAUL/DEBORCY MASTERS/LONDON RAT OPEN",
    `Martinworld Tour : ${names.join(', ')}`);
  check(ranks.join(',') === 'TOURNOI 1/8 : DUR,TOURNOI 2/8 : GLACE,TOURNOI 3/8 : TERRE BATTUE,TOURNOI 4/8 : GAZON,TOURNOI 5/8 : PLAGE,TOURNOI 6/8 : DUR,TOURNOI 7/8 : MOQUETTE,TOURNOI 8/8 : DUR',
    `rangs et surfaces annoncés (${ranks.join(', ')})`);
  check(surfs.join(',') === '2,5,0,1,4,2,3,2', `Martinworld Tour : toutes les surfaces (${surfs.join(',')})`);
  check(envs.join(',') === '0,0,0,0,0,0,0,7', `Martinworld Tour : au stade, puis le London Rat Open au Ratodrome (${envs.join(',')})`);
  check(scr(h) === SS.COMP_END && h.peek('c_rank') > 1 && h.peek('c_slam') === 0, `8 défaites au 1er tour : fin, ${h.peek('c_rank')}e`);
  check(h.peek('sw_best', 0) === 66 && h.peek('sw_best', 2) === h.peek('c_rank'),
    `palmarès : meilleur rang au Martinworld Tour (${h.peek('sw_best', 2)}e), rangé à part`);
  // les 24 matchs gagnés : Grand Chelem, podium, 16 000 points
  const { e, matches, code } = playComp(6, {}, () => true);
  for (let k = 0; k < 5 && scr(e) !== SS.COMP_END; k++) { e.tap('A'); e.run(60); }
  e.run(30);
  const podTxt = gmPodTxt(e);
  check(matches === 24 && scr(e) === SS.COMP_END && e.peek('c_rank') === 1 && e.peek('c_slam') === 1 && podTxt.includes('GRAND CHELEM !') && podTxt.includes('BANDEAU'),
    `Martinworld Tour : 24 matchs gagnés, Grand Chelem et podium (${matches} matchs)`);
  check(/^[A-Z2-9]{13}$/.test(code), `Martinworld Tour : code de reprise (${code})`);
  // reprise par le code : 4 matchs gagnés (Margaux-les-Neiges, demi-finale)
  {
    const r = boot(); startWith(r, { MODE: MODE.COMP, COMP: 6, FMT: 3, P1: 16 }); skipIntro(r);
    for (let m = 0; m < 4; m++) {
      toMatch(r);
      r.poke('sc_winner', 0); r.poke('sc_over', 1); r.poke('ms', 4); r.poke('hl_fin', 1); r.poke('ms_timer', 2);
      runUntil(r, () => app(r) === AS.SCREENS, 60); r.run(20); r.tap('A'); r.run(40); skipIntro(r);
    }
    const rc = r.text(10, 22, 15).replace(/ /g, '');
    const want = ['c_type', 'c_stage', 'c_seed', 'c_n'].map(n => r.peek(n)).concat([r.peek16('c_gres')]);
    const f = boot(); f.tap('SELECT'); f.run(10);
    const AL = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
    for (let i = 0; i < 13; i++) {
      const n = AL.indexOf(rc[i]);
      for (let k = 0; k < n; k++) f.tap('UP', 1, 1, 1);
      if (i < 12) f.tap('RIGHT', 1, 1, 1);
    }
    f.tap('START'); f.run(40); skipIntro(f);
    const got = ['c_type', 'c_stage', 'c_seed', 'c_n'].map(n => f.peek(n)).concat([f.peek16('c_gres')]);
    check(scr(f) === SS.COMP && JSON.stringify(got) === JSON.stringify(want) && want[1] === 4 && want[4] === 3
      && f.text(3, 5, 18) === 'MARGAUX-LES-NEIGES' && f.peek('c_pl', 0) === 16,
      `Martinworld Tour : code ${rc} relu (Margaux-les-Neiges, demi-finale, ${JSON.stringify(got)})`);
  }
  // menu : explication ; ni lieu, ni conditions, ni surface
  const m = boot(); toMenu(m); setOpts(m, { MODE: MODE.COMP, COMP: 6 }); m.tap('B'); m.run(30); toMenu(m); m.run(10);
  m.poke('cursor', rowOf(m, O.COMP)); m.run(8);
  const t1 = m.text(2, 24, 28).trim(), t4 = m.text(2, 27, 28).trim();
  check(rowOf(m, O.ENV) < 0 && rowOf(m, O.COND) < 0 && rowOf(m, O.SURF) < 0 && t1.startsWith('8 TOURNOIS DE 8') && t4.includes('CHELEM'),
    `menu du Martinworld Tour : explication (« ${t1} ») ; lieu, conditions, surface imposés`);
}
{
  const { e, matches, code } = playComp(0, {}, () => true);
  check(matches === 3 && scr(e) === SS.COMP_END && e.peek('c_rank') === 1, `tournoi gagné en 3 matchs`);
  check(/^[A-Z2-9]{13}$/.test(code), `code de reprise affiché : ${code}`);
  check(e.peek('sv', 0x14 + 0) >= 0, 'palmarès mis à jour');
  // podium : 3 joueurs agrandis dans le décor, marches, noms, textes centrés
  const nt = (x, y) => e.nes.ppu.vramMem[0x2000 + y * 32 + x];
  const pod = [0, 1, 2].map((k) => e.peek('c_pod', k));
  check(pod[0] === 0 && pod[1] > 0 && pod[2] > 0 && pod[1] !== pod[2], `podium : 1er le joueur, 2e et 3e distincts (${pod})`);
  check(nt(14, 12) === 0x60 && nt(17, 17) === 0x60 + 23 && nt(8, 14) === 0x60 + 24 && nt(20, 16) === 0x60 + 48,
    'podium : 3 joueurs en taille double (24 tuiles chacun), 1er au centre, 2e à gauche, 3e à droite');
  check(nt(13, 18) === 0xA8 && nt(7, 20) === 0xA8 && nt(19, 22) === 0xA8 && nt(15, 19) === 0xAA && nt(9, 21) === 0xAB && nt(21, 23) === 0xAC,
    'podium : marches 1 (milieu, la plus haute), 2 (gauche) et 3 (droite), centrées');
  const nm = (c) => { const p = e.peek16('char_name', c * 2); let t = ''; for (let k = 0; k < 4; k++) t += String.fromCharCode(e.nes.cpu.mem[p + k]); return t; };
  const under = (x0) => e.text(x0, 26, 6).replace(/[\0 ]/g, '');   // nom sous une marche de 6 cases
  check(under(13) === nm(e.peek('c_pl', 0)).trim() && under(7) === nm(e.peek('c_pl', pod[1])).trim() && under(19) === nm(e.peek('c_pl', pod[2])).trim(),
    `podium : noms sous les marches (${e.text(7, 26, 18)})`);
  check(e.text(1, 6, 30).replace(/\0/g, ' ') === 'VAINQUEUR ! NUDISTE DEBLOQUE !', `podium : « VAINQUEUR ! » et déblocage centrés sur une ligne (« ${JSON.stringify(e.text(1, 6, 30))} »)`);
  // big player : chaque tuile agrandie = tuile du personnage dont chaque pixel est doublé
  const chr = e.nes.ppu.vramMem, f0 = e.nes.cpu.mem;
  let okz = true;
  { const c = e.peek('c_pl', 0), fem = e.peek('char_female', c), base = e.peek('row_l', e.peek(fem ? 'person_map_f' : 'person_map_m', e.peek('person_row', 1) + 6 * 3 + 2));   /* (3.22 : rangée -> tuile de gauche ; 3.75 : rangée des jambes, droites, que l'adoucissement ne touche pas — la tête redessinée a des coins adoucis) */
    for (let y = 0; y < 8; y++) { const s0 = e.chr1[base * 16 + (y >> 1)], d0 = chr[0x70 * 16 + y];
      let exp = 0; for (let b = 0; b < 4; b++) if (s0 & (0x80 >> b)) exp |= 0xC0 >> (b * 2);
      if (d0 !== exp) okz = false; } }
  check(okz, 'podium : agrandissement exact (pixel doublé, sans décalage de lecture)');
  // (2.76 : l'écran du champion, puis la conférence de presse, entre le podium et le titre)
  for (let k = 0; k < 8 && !(scr(e) === SS.TITLE && e.peek('ppu_mask') !== 0); k++) { e.tap('A'); runUntil(e, () => scr(e) === SS.TITLE && e.peek('ppu_mask') !== 0, 200); }
  e.run(10);
  const rom2 = e.nes.rom.rom[2]; let diff = 0; for (let i = 0; i < 8192; i++) if (chr[i] !== rom2[i] && !(i >= 0x600 && i < 0xCE0)) diff++;   // ($60-$CD : tuiles des menus)
  check(scr(e) === SS.TITLE && diff === 0, `retour au titre : motifs d'origine rétablis (${diff} octet(s) différent(s))`);
}
{
  // Margaux vainqueur : sa chevelure agrandie, son nom en entier
  const { e } = playComp(0, { P1: 16 }, () => true);
  check(e.text(13, 26, 7) === 'MARGAUX' && e.nes.ppu.vramMem[0x2000 + 12 * 32 + 14] === 0x60, 'podium : Margaux vainqueur, « MARGAUX » en entier sous la marche');
}
{
  const { e, matches } = playComp(0, {}, (m) => m < 1);
  check(matches === 2 && e.peek('c_rank') === 3, 'tournoi : élimination en demi-finale');
}
{
  const { e, matches } = playComp(1, {}, () => true);
  check(matches === 5 && e.peek('c_rank') === 1, 'poules : 3 journées + demi + finale gagnées');
}
{
  const { e, matches } = playComp(1, {}, () => false);
  check(matches === 3 && e.peek('c_rank') === 5, 'poules : élimination en phase de groupes');
}
{
  const { e, matches } = playComp(2, {}, () => true);
  check(matches === 5 && e.peek('c_rank') === 1, 'championnat : 5 journées, champion');
}
{
  const { e, matches } = playComp(3, {}, () => true);
  check(matches === 12 && e.peek('c_rank') === 1, 'saison : 4 tournois sur 4 surfaces, n°1');
  // saison gagnée : après le podium, le générique de fin défile
  e.run(60); e.tap('A');
  runUntil(e, () => app(e) === 4 && e.peek('ppu_mask') !== 0, 200);
  const both = () => { let t = ''; for (const b of [0x2000, 0x2800]) for (let i = 0; i < 960; i++) t += String.fromCharCode(e.nes.ppu.vramMem[b + i]); return t; };
  let seen = new Set(), scr0 = new Set();
  const want = ['SEASON CHAMPION', 'TOURNAMENT HIGHLIGHTS', 'MATCHES WON : ', 'LONGEST RALLY : ', 'BRUNO MARTINOT', 'AUGUSTIN MARTINOT', 'THE INTERN', 'THE END', '(PROBABLY NOT)'];   // (3.65 : meilleurs moments de la compétition)
  runUntil(e, () => { if ((e.peek('frame_cnt') & 15) === 0) { const t = both(); for (const w of want) if (t.includes(w)) seen.add(w); scr0.add(e.peek('scroll_nt')); } return e.peek('halt') === 1; }, 4000);
  check(app(e) === 4 && seen.size === want.length && scr0.has(0) && scr0.has(2),
    `générique de fin : défilement sur 2 écrans empilés, ${seen.size}/${want.length} textes vus (${[...seen].join(', ')}) ; meilleurs moments : ${e.peek('chl', 6)} matchs gagnés, échange le plus long ${e.peek('chl', 4)}`);
  e.run(80); e.tap('A'); runUntil(e, () => scr(e) === SS.TITLE && app(e) === 0 && e.peek('ppu_mask') !== 0, 200); e.run(10);
  check(scr(e) === SS.TITLE && e.peek('scroll_y') === 0 && e.peek('scroll_nt') === 0 && e.text(4, 14, 24) === 'PLATINUM DIAMOND EDITION',
    'fin du générique : A ramène à l\'écran titre, défilement et miroir rétablis');
}
{
  const { e, matches } = playComp(3, {}, (m) => m % 3 === 0);
  check(matches === 6 && e.peek('c_over') === 2, `saison avec défaites : classement final ${e.peek('c_rank')}e`);
}
{
  const { e, matches } = playComp(4, { CSIZE: 0, CPROG: 1, CVAR: 1 }, () => true);
  check(matches === 2 && e.peek('c_rank') === 1, 'personnalisé (4 joueurs, progressif, surfaces variées)');
}

}
if (sec('Scénarios')) {
console.log('Scénarios');
{
  // (3.88) page des scénarios depuis le titre : liste, verrous, niveau, départ au score imposé, étoiles
  const e = boot();
  e.tap('DOWN'); e.tap('DOWN'); e.run(10); e.tap('A'); e.run(30);   /* (3.90 : SCÉNARIOS, 3e onglet) */
  check(scr(e) === 19, 'page des scénarios depuis le titre (SCÉNARIOS)');
  check(/01 --- BALLE DE BREAK/.test(e.text(0, 4, 32)) && /02 --- \?/.test(e.text(0, 5, 32)), 'scénario 1 ouvert, 2 fermé : ' + e.text(0, 5, 32).trim());
  check(/CONTRE LEON, CLUB/.test(e.text(0, 20, 32)) && /DUR, 1 SET/.test(e.text(0, 21, 32)), 'détails : ' + e.text(0, 21, 32).trim());
  check(/SETS 0-0  JEUX 4-4  30-40/.test(e.text(0, 22, 32)) && /SERVICE : ADVERSAIRE/.test(e.text(0, 23, 32)), 'score de départ affiché');
  e.tap('DOWN'); e.run(12); e.tap('A'); e.run(20);
  check(scr(e) === 19, 'scénario fermé : A refusé');
  e.tap('UP'); e.run(12); e.tap('RIGHT'); e.run(12); e.tap('RIGHT'); e.run(12);
  check(/NIVEAU : < EXPERT/.test(e.text(0, 25, 32)), 'niveau choisi : ' + e.text(0, 25, 32).trim());
  e.tap('A'); e.run(60);
  check(scr(e) === SS.PRESENT && /SCENARIO/.test(e.text(0, 2, 32)), 'présentation du scénario');
  e.tap('A');
  runUntil(e, () => app(e) === AS.MATCH, 600); e.run(5);
  const P = (n, c) => Array.from({ length: c }, (_, i) => e.peek(n, i)).join(',');
  check(P('sc_games', 2) === '4,4' && P('sc_points', 2) === '2,3' && e.peek('sc_server') === 1, 'départ au score imposé : ' + P('sc_games', 2) + ' ' + P('sc_points', 2));
  check(e.peek('cfg', 11) === 2 && e.peek('scn_on') === 1, 'adversaire au niveau EXPERT');
  e.poke('sc_winner', 0); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 2);
  runUntil(e, () => app(e) === AS.SCREENS, 600); e.run(60);
  e.tap('B'); e.run(40);
  check(scr(e) === 19 && /01 \*\*- BALLE DE BREAK/.test(e.text(0, 4, 32)), 'victoire en EXPERT : 2 étoiles : ' + e.text(0, 4, 32).trim());
  check(/02 --- SAUVER LE SET/.test(e.text(0, 5, 32)) && e.peek('scn_cur') === 1, 'scénario suivant ouvert et choisi');
  // tout ouvert : sets déjà joués et sets de 4 jeux (12, MATCH EXPRESS)
  const f = boot();
  for (const a of [0x7AD9, 0x7ADA, 0x7ADB, 0x7AFF]) f.nes.cpu.mem[a] = 0x55;
  f.nes.cpu.mem[0x7FE6] = 0x5C;
  f.tap('DOWN'); f.tap('DOWN'); f.run(10); f.tap('A'); f.run(30);   /* (3.90 : SCÉNARIOS) */
  for (let i = 0; i < 11; i++) { f.tap('DOWN'); f.run(8); }
  f.run(10);
  check(/MATCH EXPRESS/.test(f.text(0, 15, 32)) && /SETS DE 4 JEUX/.test(f.text(0, 21, 32)), 'scénario 12 choisi en 11 appuis : ' + f.text(0, 21, 32).trim());
  f.tap('A'); f.run(60); f.tap('A');
  runUntil(f, () => app(f) === AS.MATCH, 600); f.run(5);
  const Q = (n, c) => Array.from({ length: c }, (_, i) => f.peek(n, i)).join(',');
  check(Q('sc_sets', 2) === '0,1' && Q('sc_hist', 2) === '2,4' && Q('sc_games', 2) === '1,3' && f.peek('cfg', 17) === 4 && f.peek('sc_swap') === 1, 'sets joués : ' + Q('sc_hist', 2) + ', jeux ' + Q('sc_games', 2) + ', côtés changés');
  // sauvegarde abîmée : étoiles remises à zéro
  const g = boot();
  g.nes.cpu.mem[0x7AD9] = 0xFF; g.nes.cpu.mem[0x7FE6] = 0;
  g.tap('DOWN'); g.tap('DOWN'); g.run(10); g.tap('A'); g.run(30);   /* (3.90 : SCÉNARIOS) */
  check(/01 --- BALLE DE BREAK/.test(g.text(0, 4, 32)) && /02 --- \?/.test(g.text(0, 5, 32)), 'étoiles contrôlées (sauvegarde abîmée : remises à zéro)');
}
}

if (sec('IA adaptative')) {
console.log('IA adaptative');
{
  // (3.88) lecture du service : l'humain sert toujours à droite ; le relanceur ordinateur se décale (EXPERT : 2 px par cran), pas en FACILE
  const run = (lv) => {
    const e = boot(); startWith(e, { MODE: MODE.P1, LEVEL: lv });
    const w16 = (n, i) => { const v = e.peek(n, 2 * i) | (e.peek(n, 2 * i + 1) << 8); return v > 32767 ? v - 65536 : v; };
    const rx = []; let msg = false;
    for (let f = 0; f < 20000 && rx.length < 9; f++) {
      if (app(e) === AS.MATCH && e.peek('ms') === 0 && e.peek('sc_server') === 0 && e.peek('band_hold') === 0) {
        e.run(20);
        rx.push(Math.round(w16('plx', 1) / 64));
        if (/SERVICE LU/.test(e.text(0, 1, 32) + e.text(0, 2, 32) + e.text(0, 3, 32))) msg = true;
        e.down('RIGHT'); e.tap('A', 1, 2, 0);
        runUntil(e, () => e.peek('ms') === 1, 30);
        for (let k = 0; k < 40 && e.peek('ms') === 1; k++) { let vz = e.peek('bvz') | (e.peek('bvz', 1) << 8); if (vz > 32767) vz -= 65536; if (vz < 8) break; e.run(1); }
        e.tap('A', 1, 2, 0); e.up('RIGHT');
        e.run(3); runUntil(e, () => e.peek('ms') !== 2, 600);
      }
      e.run(1);
    }
    return { rx, msg };
  };
  const x = run(2), y = run(0);
  const L = x.rx.filter(v => v < 128), R = x.rx.filter(v => v > 128);
  check(L.length >= 3 && R.length >= 3 && L[L.length - 1] - L[0] >= 4 && R[R.length - 1] - R[0] >= 4, 'EXPERT : relanceur décalé vers la droite à chaque service : ' + x.rx.join(','));
  check(!x.msg, 'pas de message « SERVICE LU ! » (3.88b)');
  check(y.rx.length >= 6 && y.rx.every(v => v === 82 || v === 174), 'FACILE : relanceur toujours à sa place : ' + y.rx.join(','));
}
}

if (sec('Code de reprise')) {
console.log('Code de reprise');
{
  const e = boot(); startWith(e, { MODE: MODE.COMP, COMP: 2, P1: 6, SURF: 4, ENV: 1, COND: 2 });
  toMatch(e);
  e.poke('sc_winner', 0); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 2);
  runUntil(e, () => app(e) === AS.SCREENS, 60); e.run(20); e.tap('A'); e.run(40);
  const code = e.text(10, 22, 15).replace(/ /g, '');
  const want = ['c_type', 'c_stage', 'c_seed', 'c_results', 'c_surf', 'c_env', 'c_cond'].map(n => e.peek(n));
  const f = boot(); f.tap('SELECT'); f.run(10);
  check(scr(f) === SS.CODE, 'saisie du code depuis le titre');
  const AL = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
  for (let i = 0; i < 13; i++) {
    const n = AL.indexOf(code[i]);
    for (let k = 0; k < n; k++) f.tap('UP', 1, 1, 1);
    if (i < 12) f.tap('RIGHT', 1, 1, 1);
  }
  f.tap('START'); f.run(40);
  const got = ['c_type', 'c_stage', 'c_seed', 'c_results', 'c_surf', 'c_env', 'c_cond'].map(n => f.peek(n));
  check(scr(f) === SS.COMP && JSON.stringify(got) === JSON.stringify(want), `code ${code} : championnat restauré (journée 2)`);
  check(f.text(16, 11, 5) === e.text(16, 11, 5), "même adversaire après reprise");
  // (3.47) reprise rapide : console éteinte sur l'écran de l'étape, B au titre
  {
    const sram = e.nes.cpu.mem.slice(0x6000, 0x8000);
    const h = new Emu(rom); for (let i = 0; i < 0x2000; i++) h.nes.cpu.mem[0x6000 + i] = sram[i];
    h.run(40); h.tap('START', 1, 1, 0); h.run(4); h.tap('START', 1, 1, 0); h.run(40);
    runUntil(h, () => scr(h) === SS.TITLE, 200); h.run(30);
    runUntil(h, () => h.text(4, 26, 4).trim() !== '', 70);   /* (3.94e : la ligne d'aide du titre clignote) */
    const t = h.text(4, 26, 28);
    h.tap('B'); h.run(40);
    const got2 = ['c_type', 'c_stage', 'c_seed', 'c_results', 'c_surf', 'c_env', 'c_cond'].map(n => h.peek(n));
    check(t === 'B : REPRENDRE LA COMPETITION' && scr(h) === SS.COMP && JSON.stringify(got2) === JSON.stringify(want) && h.text(10, 22, 15).replace(/ /g, '') === code,
      `reprise rapide : « ${t} », B : la compétition reprend à son étape (${scr(h)})`);
  }
  const g = boot(); g.tap('SELECT'); g.run(10); g.tap('START'); g.run(10);
  check(scr(g) === SS.CODE, 'code invalide refusé');
}

}
if (sec('Compétition en double, levée de coupe et club nudiste')) {
console.log('Compétition en double, levée de coupe et club nudiste');
{
  const e = boot();
  check(e.peek('nude_unlocked') === 0, 'club nudiste verrouillé au départ');
  toMenu(e); toPick(e, 'LIEU');
  let envs = new Set();
  const names = new Set();
  for (let i = 0; i < 8; i++) { e.tap('RIGHT'); e.run(30); envs.add(e.peek('opt_val', O.ENV)); const t = e.text(0, 1, 32); names.add(t.slice(t.indexOf('<') + 1, t.lastIndexOf('>')).trim()); }
  check(!envs.has(3) && envs.size === 7, `lieu « club nudiste » absent avant déblocage (7 lieux proposés : ${[...names].join(', ')})`);
  check(envs.has(5) && envs.has(6) && names.has('CHATEAU') && names.has('PARC'), 'nouveaux lieux : CHATEAU et PARC');
}
{
  const { e, matches, code } = playComp(0, { TYPE: 1, P2: 5 }, () => true);
  check(e.peek('c_dbl') === 1 && matches === 3 && e.peek('c_rank') === 1, 'tournoi en double gagné (3 matchs)');
  check(e.peek('c_pl2', 0) === 5, 'partenaire choisi (ZOE) conservé');
  const pl = new Set(); for (let i = 0; i < 8; i++) { pl.add(e.peek('c_pl', i)); pl.add(e.peek('c_pl2', i)); }
  check(pl.size === 16, '8 équipes de 2 : 16 personnages différents');
  // levée de coupe : la coupe agrandie (16 sprites) au-dessus des vainqueurs
  // (après la remise des médailles, version 2.52)
  runUntil(e, () => e.peek16('pod_t') >= 290, 400);
  const ct = e.peek('confetti_tile'); let cup = 0, conf = 0, third = 0;
  for (let i = 0; i < 64; i++) { const t = e.nes.cpu.mem[0x201 + i * 4], y = e.nes.cpu.mem[0x200 + i * 4]; if (y < 0xEF) { if (t >= 0x10 && t < 0x20) cup++; if (t >= 0x20 && t < 0x38) third++; if (t === ct) conf++; } }
  check(third === 24, `double : le capitaine 3e en sprites agrandis (${third}/24)`);
  const ntd = (x, y) => e.nes.ppu.vramMem[0x2000 + y * 32 + x];
  check(ntd(12, 12) === 0xB3 && ntd(16, 12) === 0xB3 + 24 &&   /* (3.18 : bras levés, coupe en main) */ ntd(6, 14) === 0x60 + 48 && e.text(11, 26, 10).replace(/[\0 ]/g, '') === 'AL/ZO',
    'double : les 2 vainqueurs côte à côte au centre, finaliste à gauche, équipe « AL/ZO » sous la marche');
  check(cup === 16 && conf >= 8, `levée de coupe affichée (coupe agrandie ${cup}/16 sprites, ${conf} confettis)`);
  // feux d'artifice pendant la levée de coupe : 5 gerbes, puis plus rien
  e.poke('cup_t', 0);                       // on rejoue la levée de coupe depuis le début
  let bursts = 0, prev = 0, late = 0;
  for (let n = 0; n < 260; n++) {
    e.run(1);
    let st = 0; for (let i = 0; i < 64; i++) if (e.nes.cpu.mem[0x200 + i * 4] < 0xEF && e.nes.cpu.mem[0x201 + i * 4] === 3) st++;
    if (st >= 4 && prev < 4) bursts++;
    if (n > 230 && st) late++;
    prev = st;
  }
  check(bursts === 5 && late === 0, `levée de coupe : ${bursts} feux d'artifice, puis le calme`);
  check(e.peek('nude_unlocked') === 1 && e.text(0, 6, 32).includes('NUDISTE DEBLOQUE !'), 'victoire : club nudiste débloqué');
  check(/^[A-Z2-9]{13}$/.test(code), `code de reprise en double : ${code}`);
  // le lieu « club nudiste » est maintenant proposé
  // retour au titre après le podium (CHR-RAM rechargée : ~47 trames)
  e.tap('A'); runUntil(e, () => scr(e) === SS.CHAMP, 60); e.run(70); e.tap('A');   /* (2.76 : le champion brandit la coupe) */
  runUntil(e, () => e.peek('pc_on') === 1 || scr(e) === SS.TITLE, 200); if (e.peek('pc_on')) { e.run(20); e.tap('A'); }   /* (3.97 : écran PARCOURS) */
  runUntil(e, () => scr(e) === SS.TITLE && e.peek('ppu_mask') !== 0, 200); e.run(10); toMenu(e);
  setOpts(e, { MODE: MODE.P1, TYPE: 0, ENV: 2 }); e.tap('B'); e.run(5); toMenu(e); toPick(e, 'LIEU');
  let seen = false; for (let i = 0; i < 4; i++) { e.tap('RIGHT'); e.run(30); if (e.peek('opt_val', O.ENV) === 3) { seen = true; break; } }
  check(seen, 'lieu « club nudiste » proposé après déblocage');
  // (chargement des tuiles au naturel + fondu : écran construit en ~25 trames)
  e.tap('START'); runUntil(e, () => scr(e) === SS.PRESENT, 120); e.run(40);
  {
    const pb = (i) => e.nes.cpu.mem[e.addr('pal_buf') + i];
    const club = [...Array(30).keys()].some(r => e.text(0, r, 32).includes('CLUB NUDISTE'));
    check(club && pb(3) === pb(6) && pb(7) === 0x30, 'présentation du club nudiste : affiche VS, tenue couleur de peau (mosaïque sur la poitrine des joueuses, 2.79)');
  }
  e.tap('A'); e.run(70); allCpu(e);
  const v = e.nes.ppu.vramMem;
  {
    // panneau « BRONZES » à côté du score : tuiles du panneau en CHR-RAM et placées (rangées 2-3, col. 7-10 ; 3.94e, avant 5-8)
    const rb = (sym, off) => e.nes.rom.rom[26][e.addr(sym) - 0x8000 + off];
    const idx = [...Array(8).keys()].map((k) => rb('sign2_idx', k));
    const placed = idx.every((t, k) => e.nes.ppu.vramMem[0x2000 + (2 + (k >> 2)) * 32 + 7 + (k % 4)] === t);
    let same = true; for (let b = 0; b < 128; b++) if (e.nes.ppu.vramMem[idx[b >> 4] * 16 + (b & 15)] !== rb('sign2_chr', b)) same = false;
    check(e.peek('cur_bank') === 0 && placed && same, 'match au club nudiste (panneau BRONZES à côté du score)');
  }
  // tuiles des personnages remplacées en CHR-RAM, puis restaurées au retour aux menus
  const nudeTile = [...v.slice(0x1100 + 2 * 16, 0x1100 + 3 * 16)].join(',');   // torse
  runUntil(e, () => app(e) === AS.SCREENS, 60 * 60 * 25); e.run(80);
  e.tap('B'); e.run(40);
  const normTile = [...e.nes.ppu.vramMem.slice(0x1100 + 2 * 16, 0x1100 + 3 * 16)].join(',');
  check(nudeTile !== normTile, 'tenues remplacées au club nudiste puis restaurées dans les menus');
  check(e.peek16('sv', 6) >= 1, 'palmarès : match de double compté');
}
{
  // un code portant un trophée débloque aussi le club nudiste sur une autre console
  const { e } = playComp(4, { CSIZE: 0 }, () => true);
  // retour au titre après le podium (CHR-RAM rechargée : ~47 trames)
  e.tap('A'); runUntil(e, () => scr(e) === SS.CHAMP, 60); e.run(70); e.tap('A');   /* (2.76 : le champion brandit la coupe) */
  for (let n = 0; n < 900 && scr(e) !== SS.TITLE; n++) { e.run(1); if (n % 40 === 39) e.tap('A'); }   /* (3.97 : puis l'écran PARCOURS) */
  runUntil(e, () => scr(e) === SS.TITLE && e.peek('ppu_mask') !== 0, 200); e.run(10); toMenu(e); setOpts(e, { MODE: MODE.COMP, COMP: 0 }); e.tap('START'); passCustom(e); e.run(40);
  e.tap('LEFT'); e.run(20);   // (2.77 : ouverture sur le tableau ; le code est sur la page du match)
  const code = e.text(10, 22, 15).replace(/ /g, '');
  check(e.peek('c_trophies') === 1, 'les trophées se cumulent d\'une compétition à l\'autre');
  const f = boot(); f.tap('SELECT'); f.run(10);
  const AL = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
  for (let i = 0; i < 13; i++) {
    const n = AL.indexOf(code[i]);
    for (let k = 0; k < n; k++) f.tap('UP', 1, 1, 1);
    if (i < 12) f.tap('RIGHT', 1, 1, 1);
  }
  f.tap('START'); f.run(40);
  check(scr(f) === SS.COMP && f.peek('nude_unlocked') === 1, `code ${code} (1 trophée) : club nudiste débloqué`);
}

}
if (sec('Compétition en double à deux joueurs humains')) {
console.log('Compétition en double à deux joueurs humains');
{
  const e = boot(); startWith(e, { MODE: MODE.COMP, COMP: 2, TYPE: 1, P2: 3, CPART: 1 });
  const opening = e.peek('c_pg') === 1; e.tap('LEFT'); e.run(20);   // (2.77 : ouverture sur le tableau)
  check(opening && scr(e) === SS.COMP && e.text(3, 23, 18) === 'DOUBLE A 2 JOUEURS', 'championnat en double à 2 joueurs : ouverture sur le tableau, puis la page du match');
  e.tap('A'); runUntil(e, () => scr(e) === SS.PRESENT && litScr(e), 90);
  check(e.text(2, 21, 11) === '+ MANETTE 2', 'présentation : partenaire à la manette 2');
  e.tap('A'); e.run(40);
  const c = e.addr('cfg');
  check(app(e) === AS.MATCH && e.nes.cpu.mem[c + 2] === 0 && e.nes.cpu.mem[c + 4] === 1 && e.nes.cpu.mem[c + 3] === 2 && e.nes.cpu.mem[c + 5] === 2,
    'manette 1 et manette 2 dans la même équipe, adversaires CPU');
  runUntil(e, () => e.peek('ms') === 2 || e.peek('ms') === 0, 300);
  const x0 = e.peekS16('plx', 4); e.down('RIGHT', 2); e.run(20); e.up('RIGHT', 2);
  check(e.peekS16('plx', 4) !== x0, 'la manette 2 déplace le partenaire');
  // victoire forcée puis reprise par code sur une autre console
  e.poke('sc_winner', 0); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 2);
  runUntil(e, () => app(e) === AS.SCREENS, 60); e.run(20); e.tap('A'); e.run(40);
  const code = e.text(10, 22, 15).replace(/ /g, '');
  const f = boot(); f.tap('SELECT'); f.run(10);
  const AL = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
  for (let i = 0; i < 13; i++) {
    const n = AL.indexOf(code[i]);
    for (let k = 0; k < n; k++) f.tap('UP', 1, 1, 1);
    if (i < 12) f.tap('RIGHT', 1, 1, 1);
  }
  f.tap('START'); f.run(40);
  check(scr(f) === SS.COMP && f.peek('c_hum2') === 1 && f.peek('c_dbl') === 1 && f.peek('c_pl2', 0) === 3,
    `code ${code} : double à 2 joueurs restauré`);
}

}
if (sec('Vitesse du jeu, coups gagnants, smash sauté, musiques')) {
console.log('Vitesse du jeu, coups gagnants, smash sauté, musiques');
{
  // vitesse : nombre de trames logiques du match pour 120 trames affichées
  const rate = (gs) => {
    const e = boot(); startWith(e, { FMT: 3, GSPEED: gs }); allCpu(e);
    runUntil(e, () => e.peek('ms') === 0, 200);
    // fin de match : ms_timer décompte chaque trame logique ; le CPU (équipe 0)
    // bat un humain (équipe 1) : pas de fête, qui fausserait la mesure
    e.nes.cpu.mem[e.addr('cfg') + CFG.CTRL + 1] = 0; e.poke('sc_winner', 0);
    e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 250); e.run(120);
    return 250 - e.peek('ms_timer');
  };
  const r0 = rate(0), r1 = rate(1), r2 = rate(2);
  check(Math.abs(r0 - 90) <= 1 && Math.abs(r1 - 120) <= 1 && Math.abs(r2 - 150) <= 1, `vitesse du jeu : lent ${r0}, normal ${r1}, rapide ${r2} trames logiques / 120`);
  const e = boot(); startWith(e, { FMT: 3, GSPEED: 0 });
  check(e.peek('cfg', 26) === 0, 'option VITESSE JEU transmise au match');
  runUntil(e, () => e.peek('ms') === 0, 200);
  // un appui pendant une trame sautée n'est pas perdu (lent) : START ouvre la pause
  // appui d'une seule trame, à chacune des 4 phases (dont la trame sautée)
  let paused = 0;
  for (let k = 0; k < 4; k++) {
    e.run(k + 1); e.tap('START', 1, 1, 4); paused += e.peek('paused');
    e.tap('B', 1, 1, 6);
  }
  check(paused === 4, `mode lent : un appui bref n'est jamais perdu (${paused}/4)`);
}
{
  // coups gagnants nommés : on simule une balle gagnante qui sort après rebond
  const name = (shot, pass, jump) => {
    const e = boot(); startWith(e, { FMT: 3 }); allCpu(e);
    runUntil(e, () => e.peek('ms') === 0, 200);
    const set16 = (n, v) => { e.poke(n, v & 255); e.poke(n, (v >> 8) & 255, 1); };
    e.poke('ms', 2); e.poke('b_live', 1); e.poke('b_vis', 1); e.poke('b_serve', 0); e.poke('bounces', 1);
    e.poke('hitter', 0); e.poke('rally_hits', 4); e.poke('last_shot', shot); e.poke('hit_pass', pass); e.poke('hit_jump', jump);
    set16('bx', 128 * 64); set16('by', 236 * 64); set16('bz', 4 * 64); set16('bvx', 0); set16('bvy', 3 * 64); set16('bvz', 0);
    e.run(3);
    let t = ''; for (let i = 0; i < 14; i++) t += String.fromCharCode(e.peek('msg1', i));
    return t.trim();
  };
  const got = [name(7, 0, 1), name(7, 0, 0), name(3, 0, 0), name(2, 1, 0), name(6, 0, 0), name(0, 1, 0), name(0, 0, 0)];
  check(got.join('|') === 'SMASH AERIEN|QUEL SMASH !|QUELLE AMORTIE|QUEL LOB !|VOLEE GAGNANTE|PASSING-SHOT|COUP GAGNANT !',
    `coups gagnants nommés : ${got.join(', ')}`);
}
{
  // smash sauté : balle très haute (50 px) au-dessus d'un joueur humain près du filet
  const e = boot(); startWith(e, { FMT: 3 });
  runUntil(e, () => e.peek('ms') === 0, 200);
  const set16 = (n, v, o = 0) => { e.poke(n, v & 255, o); e.poke(n, (v >> 8) & 255, o + 1); };
  e.poke('ms', 2); e.poke('b_live', 1); e.poke('b_vis', 1); e.poke('b_serve', 0); e.poke('bounces', 0);
  e.poke('hitter', 1); e.poke('hitter_p', 1); e.poke('rally_hits', 3); e.poke('bgrav', 6);
  set16('plx', 128 * 64, 0); set16('ply', 168 * 64, 0);
  set16('bx', 132 * 64); set16('by', 165 * 64); set16('bz', 52 * 64); set16('bvx', 0); set16('bvy', 0); set16('bvz', 0);
  e.down('A'); e.run(3); e.up('A');
  check(e.peek('hit_jump') === 1 && e.peek('last_shot') === 7 && e.peek('hitter') === 0 && e.peekS16('bvy') < 0,
    'smash sauté sur une balle à 52 px de haut');
  check(e.peek('pl_jump', 0) > 0, 'le joueur saute (sprite décalé vers le haut)');
  // (3.49b) saut lisible : montée en 2 trames, 6 trames au sommet (14 px, jump_d de 15 à 20), puis la retombée
  let top = 0, air = 0;
  for (let i = 0; i < 40; i++) { e.run(1); const d = e.peek('jump_d', 0); if (d >= 15 && d <= 20) top++; if (d >= 6) air++; }
  check(top === 6 && air >= 15, `saut du smash : ${top} trames au sommet (6 attendues), ${air} trames à 2 px ou plus`);
  check(e.peek('pl_jump', 0) === 0, 'puis retombe');
  // une balle à 52 px reste hors de portée d'un CPU de niveau normal
  const f = boot(); startWith(f, { FMT: 0, LEVEL: 1 }); allCpu(f);   // (un set : assez de services)
  runUntil(f, () => f.peek('ms') === 0, 200);
  const g16 = (n, v, o = 0) => { f.poke(n, v & 255, o); f.poke(n, (v >> 8) & 255, o + 1); };
  f.poke('ms', 2); f.poke('b_live', 1); f.poke('b_vis', 1); f.poke('b_serve', 0); f.poke('bounces', 0);
  f.poke('hitter', 1); f.poke('hitter_p', 1); f.poke('rally_hits', 3); f.poke('bgrav', 0); f.poke('ai_delay', 0, 0);
  g16('plx', 128 * 64, 0); g16('ply', 168 * 64, 0);
  g16('bx', 132 * 64); g16('by', 165 * 64); g16('bz', 52 * 64); g16('bvx', 0); g16('bvy', 0); g16('bvz', 0);
  f.run(4);
  check(f.peek('hitter') === 1, 'le smash sauté est réservé aux humains et au CPU expert');
}
{
  // smash dirigé, charge, volée haute : balle immobile au-dessus d'un joueur
  // humain près du filet ; la charge se fait balle hors de portée
  const hit = (z, btn, dirs = [], charge = 0, bnc = 0) => {
    const e = boot(); startWith(e, { FMT: 3 });
    runUntil(e, () => e.peek('ms') === 0, 200);
    const set16 = (n, v, o = 0) => { e.poke(n, v & 255, o); e.poke(n, (v >> 8) & 255, o + 1); };
    e.poke('ms', 2); e.poke('b_live', 1); e.poke('b_vis', 1); e.poke('b_serve', 0); e.poke('bounces', bnc);
    e.poke('hitter', 1); e.poke('hitter_p', 1); e.poke('rally_hits', 3); e.poke('bgrav', 0);
    set16('plx', 128 * 64, 0); set16('ply', 168 * 64, 0);
    set16('bx', (charge ? 180 : 132) * 64); set16('by', 165 * 64); set16('bz', z * 64); set16('bvx', 0); set16('bvy', 0); set16('bvz', 0);
    e.down(btn); for (const d of dirs) e.down(d);
    if (charge) { e.run(charge); set16('plx', 128 * 64, 0); set16('ply', 168 * 64, 0); set16('bx', 132 * 64); set16('by', 165 * 64); }
    e.run(3); e.releaseAll(); e.run(1);
    return { shot: e.peek('last_shot'), spin: e.peek('bspin'), vy: -e.peekS16('bvy'), land: e.peekS16('land_y'), hitter: e.peek('hitter') };
  };
  const plain = hit(30, 'A'), deep = hit(30, 'A', ['UP']), short = hit(30, 'A', ['DOWN']);
  check(plain.shot === 7 && plain.hitter === 0 && deep.land < plain.land - 6 && short.land > plain.land + 10,
    `smash dirigé : HAUT vers la ligne de fond (y ${deep.land} contre ${plain.land}), BAS dans l'angle court (y ${short.land})`);
  const sl = hit(30, 'B'), dr = hit(30, 'B', ['DOWN']);
  check(sl.shot === 7 && sl.spin === 2 && dr.shot === 7 && dr.spin === 3 && dr.land > plain.land + 20,
    `smash coupé (B) et smash amorti (B + BAS, y ${dr.land})`);
  const armed = hit(30, 'A', [], 30);
  check(armed.shot === 7 && armed.vy > plain.vy, `smash armé plus rapide (vitesse ${armed.vy} contre ${plain.vy})`);
  const high = hit(22, 'A');
  check(high.shot !== 7, 'balle à 22 px (hauteur d\'épaule) avant le rebond : volée haute, pas un smash');
  const vf = hit(12, 'A', ['UP']), vfa = hit(12, 'A', ['UP'], 30), vd = hit(12, 'B', ['DOWN']);
  check(vf.shot === 6 && vfa.vy > vf.vy && vd.shot === 3 && vd.land > 110,
    `volée à plat appuyée plus vive (${vfa.vy} contre ${vf.vy}), volée amortie près du filet (y ${vd.land})`);
  const after = hit(30, 'A', [], 0, 1);
  check(after.shot !== 7, 'balle haute après le rebond : coup normal, pas de smash');
}
{
  // musiques hors match : valse Margaux au menu, thème de la finale avant la finale
  const e = boot();
  check(e.peek('music_cur') === 1, 'écran titre : marche de Lully');
  e.run(30);
  toMenu(e);
  check(e.peek('music_cur') === 1 && e.peek16('mel_ptr') !== e.peek16('mel_start'), 'menu : même marche, qui continue sans repartir du début');
  { let back = false, last = e.peek16('mel_ptr');   // (3.67) boucle de 1920 trames
    for (let f = 0; f < 2000; f++) { e.run(1); const p = e.peek16('mel_ptr'); if (p < last) back = true; last = p; }
    check(e.peek('music_cur') === 1 && back, 'menu : la marche reboucle'); }
  e.poke('opt_val', 2, O.ENV); toPick(e, 'LIEU'); e.tap('RIGHT'); e.run(30);
  check(e.peek('opt_val', O.ENV) === 4 && e.peek('music_cur') === 7, 'page du lieu : court Margaux choisi, sa musique démarre');
  { const mm = e.nes.mmap, w = mm.write.bind(mm), vol = new Set();
    mm.write = (a, v) => { if (a === 0x4004) vol.add(v); return w(a, v); };
    e.run(600); mm.write = w;
    check([...vol].every((v) => v === 0x30 || (v & 0x30) === 0x30), `valse Margaux : notes tenues à volume constant (${[...vol].map((v) => v.toString(16))})`); }
  e.tap('LEFT'); e.run(30);
  check(e.peek('music_cur') === 1, 'autre lieu : retour à la marche');
  e.tap('RIGHT'); e.run(30); e.tap('START'); runUntil(e, () => scr(e) === SS.PRESENT, 120); e.run(5);
  check(scr(e) === SS.PRESENT && e.peek('music_cur') === 7, 'présentation au court Margaux : valse');
  e.tap('A'); runUntil(e, () => app(e) === AS.MATCH, 60);
  check(app(e) === AS.MATCH && e.peek('music_cur') === 0, 'aucune musique pendant le match');
}
{
  const e = boot(); startWith(e, { MODE: MODE.COMP, COMP: 0, FMT: 3 });
  check(scr(e) === SS.COMP && e.peek('music_cur') !== 6, 'quart de finale : pas de thème de finale');
  for (let m = 0; m < 2; m++) {   // tournoi à 8 : quart puis demi gagnés
    toMatch(e);
    e.poke('sc_winner', 0); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 2);
    runUntil(e, () => app(e) === AS.SCREENS, 60); e.run(20); e.tap('A'); e.run(40);
  }
  check(scr(e) === SS.COMP && e.text(3, 5, 6) === 'FINALE' && e.peek('music_cur') === 6, 'écran de la finale : thème de la finale');
  e.tap('A'); toPresent(e, 90); runUntil(e, () => litScr(e), 90);
  check(scr(e) === SS.PRESENT && e.peek('music_cur') === 6, 'présentation de la finale : le thème continue');
  e.tap('A'); runUntil(e, () => app(e) === AS.MATCH, 60);
  check(app(e) === AS.MATCH && e.peek('music_cur') === 0, 'finale : silence pendant le match');
}

}
if (sec('Finitions : ralentis, IA, effets, son, réglages mémorisés')) {
console.log('Finitions : ralentis, IA, effets, son, réglages mémorisés');
{
  // annonces du club nudiste : jamais plus de 14 caractères (bandeau)
  const fs = await import('fs');
  const rd = (f) => fs.readFileSync(new URL('../src/' + f, import.meta.url), 'utf8');
  const src = rd('extras.c') + rd('game.c') + rd('gamefix.c');
  const lits = [...src.matchAll(/(?:set2|set_msg|return)\s*\(?\s*(?:[a-z]+\s*\?\s*)?"([^"]*)"/g)].map((m) => m[1]);
  const lits2 = [...src.matchAll(/:\s*"([^"]*)";/g)].map((m) => m[1]);
  const long = [...lits, ...lits2].filter((t) => t.length > 14);
  check(long.length === 0, `annonces du bandeau ≤ 14 caractères${long.length ? ' : ' + long.join(', ') : ''}`);
}
{
  // CPU expert : smash sauté sur un lob pas trop profond (graines aléatoires variées)
  const lobTrial = (lv, seed, t) => {
    const e = boot(); startWith(e, { FMT: 3, LEVEL: lv });
    runUntil(e, () => e.peek('ms') === 0, 300);
    const s16 = (n, v, o = 0) => { e.poke(n, v & 255, o); e.poke(n, (v >> 8) & 255, o + 1); };
    e.poke('ms', 2); e.poke('b_live', 1); e.poke('b_vis', 1); e.poke('b_serve', 0); e.poke('bounces', 1);
    e.poke('hitter', 1); e.poke('hitter_p', 1); e.poke('rally_hits', 3); e.poke('bgrav', 6);
    s16('plx', (100 + t * 5) * 64, 0); s16('ply', 200 * 64, 0); s16('plx', (110 + t * 3) * 64, 2); s16('ply', 104 * 64, 2);
    s16('bx', (104 + t * 5) * 64); s16('by', 197 * 64); s16('bz', 10 * 64); s16('bvx', 0); s16('bvy', 0); s16('bvz', 0);
    e.poke('rand_seed', seed); e.down('B'); e.down('UP'); e.run(3); e.releaseAll();
    for (let i = 0; i < 200; i++) { e.run(1); if (e.peek('hitter') === 1) return e.peek('hit_jump'); if (e.peek('ms') !== 2) return 0; }
    return 0;
  };
  let j2 = 0, j1 = 0;
  for (let t = 0; t < 8; t++) { j2 += lobTrial(2, t * 37 + 11, t); j1 += lobTrial(1, t * 37 + 11, t); }
  // (version 2.59 : un lob relâché aussitôt est court ; l'Expert peut le smasher à chaque fois)
  check(j2 >= 2 && j1 === 0, `lob court contre un CPU au filet : smash sauté ${j2}/8 en Expert, ${j1}/8 en Normal`);
}
{
  // le saut est enregistré pour les ralentis (bits 6-7 de pose_cache)
  const e = boot(); startWith(e, { FMT: 3 });
  runUntil(e, () => e.peek('ms') === 0, 200);
  const s16 = (n, v, o = 0) => { e.poke(n, v & 255, o); e.poke(n, (v >> 8) & 255, o + 1); };
  e.poke('ms', 2); e.poke('b_live', 1); e.poke('b_vis', 1); e.poke('b_serve', 0); e.poke('bounces', 0);
  e.poke('hitter', 1); e.poke('hitter_p', 1); e.poke('rally_hits', 3); e.poke('bgrav', 6);
  s16('plx', 128 * 64, 0); s16('ply', 168 * 64, 0);
  s16('bx', 132 * 64); s16('by', 165 * 64); s16('bz', 52 * 64); s16('bvx', 0); s16('bvy', 0); s16('bvz', 0);
  e.down('A'); e.run(4); e.up('A');
  check((e.peek('pose_cache', 0) >> 6) > 0, 'saut enregistré pour le ralenti');
}
{
  // effets : ombres (simple), arbitre (tous les lieux), poussière (terre), repère (lent)
  const e = boot(); startWith(e, { FMT: 3, SURF: 0, ENV: 0, GSPEED: 0 }); allCpu(e);
  e.run(60);
  let t = oamTiles(e);
  check(t.has(5) && t.has(13) && (t.has(11) || t.has(12)), 'ombres des joueurs et arbitre de chaise (tête, buste)');
  let dust = false, pb = 0;
  runUntil(e, () => { const b = e.peek('bounces'); if (b === 1 && pb === 0) { e.run(2); dust = dust || [...oamTiles(e)].some((x) => x === 6 || x === 7); } pb = b; return dust; }, 3000);
  check(dust, 'poussière au rebond sur la terre battue');
  const f = boot(); startWith(f, { FMT: 3, ENV: 1, GSPEED: 0 });
  let mark = false;   // joueur humain (robot) contre le CPU
  runUntil(f, () => { if (f.peek('hitter') === 1 && f.peek('ms') === 2 && f.peek('bounces') === 0) mark = mark || oamTiles(f).has(10); return mark; }, 6000, () => botStep(f));
  f.releaseAll();
  check(mark, 'mode lent : repère d\'atterrissage des balles adverses');
  const g = boot(); startWith(g, { FMT: 3, ENV: 1, GSPEED: 1 });
  let mark2 = false;
  runUntil(g, () => { mark2 = mark2 || oamTiles(g).has(10); return false; }, 1500);
  check(!mark2 && oamTiles(g).has(13), 'vitesse normale : pas de repère ; arbitre aussi au club');
}
{
  // chaise d'arbitre de profil, au bord du court contre le poteau du filet
  // (x 32-47), dans le décor de chaque lieu (palette 3 :
  // mêmes couleurs de jour, de nuit et sous la pluie) ; gestes de l'arbitre
  const nt = (e, x, y) => e.nes.ppu.vramMem[0x2000 + y * 32 + x];
  const at = (e, a) => e.nes.ppu.vramMem[a];
  let tiles = null, okall = true;
  for (const env of [0, 1, 2, 4]) for (const cond of [0, 1, 2]) {
    const e = boot(); startWith(e, { ENV: env, COND: cond, SURF: 0 }); e.run(30);
    const t = []; for (let r = 14; r < 18; r++) t.push(nt(e, 4, r), nt(e, 5, r));
    if (!tiles) tiles = t.join(); else if (tiles !== t.join()) okall = false;
    if (((at(e, 0x23D9) >> 4) & 3) !== 3 || (at(e, 0x23E1) & 3) !== 3) okall = false;
    if (cond === 0 && env === 0) { const p = e.addr('pal_buf'); if (e.nes.cpu.mem[p + 13] !== 0x0F || e.nes.cpu.mem[p + 15] !== 0x30) okall = false; }
    { const p = e.addr('pal_buf'); if (e.nes.cpu.mem[p + 14] !== 0x37 || e.nes.cpu.mem[p + 16 + 9] !== 0x37) okall = false; }   // peau beige (arbitre, spectateurs)
  }
  check(okall, 'chaise d\'arbitre identique dans les 4 lieux, de jour, de nuit et sous la pluie (palette 3 noir/blanc) ; peau beige de l\'arbitre et des spectateurs');
  const g = boot(); startWith(g, { ENV: 0, SURF: 0 }); g.run(100);
  const tt = g.peek('trophy_tile');
  g.poke('ump_arm', 1); g.poke('end_reason', 1); g.poke('ms', 3); g.poke('ms_timer', 60); g.run(2);
  const out = oamTiles(g).has(tt) && oamTiles(g).has(tt + 1);
  g.poke('end_reason', 3); g.poke('ms_timer', 60); g.run(2);
  const let_ = oamTiles(g).has(13) && oamTiles(g).has(tt + 2);
  g.poke('ms', 2); g.poke('ump_arm', 0); g.run(2);
  const rest = oamTiles(g).has(13) && !oamTiles(g).has(tt) && !oamTiles(g).has(tt + 2);
  // la tête suit la balle : vers le haut ou vers le bas du court
  const by = g.addr('by'); g.nes.cpu.mem[by] = 0; g.nes.cpu.mem[by + 1] = 0x10; g.run(1); const up = oamTiles(g).has(12);
  g.nes.cpu.mem[by + 1] = 0x30; g.run(1); const dn = oamTiles(g).has(11);
  check(out && let_ && rest && up && dn, 'arbitre : tête qui suit la balle, bras tendu sur une faute, bras levé sur un let, au repos sinon');
  g.tap('START'); g.run(5); g.tap('DOWN'); g.tap('A'); runUntil(g, () => scr(g) === SS.RESULTS || scr(g) === SS.MENU || scr(g) === SS.TITLE, 200); g.run(30);
  const rom2 = g.nes.rom.rom[2]; let diff = 0; for (let i = 0; i < 48; i++) if (g.nes.ppu.vramMem[0x1000 + tt * 16 + i] !== rom2[0x1000 + tt * 16 + i]) diff++;
  check(app(g) === AS.SCREENS && diff === 0, `hors du match : tuiles de la coupe rétablies (${diff} octet(s) différent(s))`);
}
{
  // court Margaux : l'arbitre est une princesse (couronne, robe rose, baguette à étoile)
  const g = boot(); startWith(g, { ENV: 4 }); g.run(60);
  const rom2 = g.nes.rom.rom[2], v = g.nes.ppu.vramMem, tt = g.peek('trophy_tile');
  const tileIs = (t, src) => { for (let i = 0; i < 16; i++) if (v[0x1000 + t * 16 + i] !== src[i]) return false; return true; };
  const rb = (sym, off) => g.nes.rom.rom[26][g.addr(sym) - 0x8000 + off];
  const prin = [...Array(112).keys()].map((k) => rb('ump_chr', 112 + k));
  const loaded = tileIs(11, prin.slice(0, 16)) && tileIs(13, prin.slice(32, 48)) && tileIs(tt + 3, prin.slice(96, 112));
  g.poke('ms', 2); g.poke('ump_arm', 0); g.run(2);
  const wand = oamTiles(g).has(tt + 3) && oamTiles(g).has(13);
  const pink = g.peek('pal_buf', 16 + 11) === 0x25;   /* (2.80 : rose plus soutenu, aussi celui des cœurs du décor) */
  // ailleurs : l'arbitre habituel, sans baguette
  const n = boot(); startWith(n, { ENV: 0 }); n.run(60); n.poke('ms', 2); n.poke('ump_arm', 0); n.run(2);
  let same = true; for (let i = 0; i < 48; i++) if (n.nes.ppu.vramMem[0x1000 + 11 * 16 + i] !== rom2[0x1000 + 11 * 16 + i]) same = false;
  const nowand = !oamTiles(n).has(n.peek('trophy_tile') + 3) && n.peek('pal_buf', 16 + 11) === 0x30;
  check(loaded && wand && pink && same && nowand, `court Margaux : arbitre princesse (couronne, robe rose, baguette) ; ailleurs l'arbitre habituel`);
}
{
  // l'arbitre reste sur sa chaise pendant les ralentis
  const e = boot(); startWith(e, { FMT: 3 }); allCpu(e);
  let seen = false, rep = 0;
  runUntil(e, () => { if (e.peek('ms') === 5 && ++rep === 6) seen = oamTiles(e).has(13); return rep >= 6; }, 60 * 60 * 6);
  check(rep && seen, 'ralenti : l\'arbitre reste visible');
}
{
  // réglage SON et réglages mémorisés dans la cartouche
  const e = boot(); toMenu(e); openOpts(e);
  const row = (o) => { for (let i = 0; i < e.peek('nvis'); i++) if (e.peek('vis', i) === o) return i; return -1; };
  e.poke('cursor', row(O.SOUND)); e.tap('RIGHT'); e.run(5);
  check(e.peek('snd_mode') === 1 && e.peek16('mel_ptr') === 0, 'SON : bruitages seuls, musique arrêtée');
  e.tap('RIGHT'); e.run(5);
  check(e.peek('snd_mode') === 2 && e.text(16, menuY(e, row(O.SOUND)), 5) === 'AUCUN', 'SON : aucun');
  e.tap('LEFT'); e.tap('LEFT'); e.run(5);
  check(e.peek('snd_mode') === 0 && e.peek16('mel_ptr') !== 0, 'SON : musique relancée');
  setOpts(e, { P1: 5, SURF: 3, GSPEED: 2, SOUND: 1, ENV: 4 }); e.tap('START'); e.run(30);
  // « rallumage » : une console neuve qui garde la RAM de cartouche
  const f = new Emu(rom);
  for (let a = 0x6000; a < 0x8000; a++) f.nes.cpu.mem[a] = e.nes.cpu.mem[a];
  // réglage SON (bruitages seuls) appliqué dès la séquence d'ouverture : elle
  // le lit dans les réglages sauvegardés (intro/tools/layout.py : GAME_SO)
  let mel = 0; { const mm = f.nes.mmap, w = mm.write.bind(mm); mm.write = (a, v) => { if (a === 0x4003) mel++; return w(a, v); }; }
  f.run(600);
  const sndIntro = mel === 0 && f.addr('so') === 0x7855 ? 1 : 0;
  f.tap('START', 1, 1, 0); f.run(45);
  check(f.peek('opt_val', O.P1) === 5 && f.peek('opt_val', O.SURF) === 3 && f.peek('opt_val', O.GSPEED) === 2
    && f.peek('opt_val', O.ENV) === 4 && f.peek('snd_mode') === 1 && sndIntro === 1, 'derniers réglages retrouvés au démarrage (cartouche à pile), SON dès la séquence d\'ouverture (pas de mélodie)');
  check(f.peek16('sv', 4) === e.peek16('sv', 4), 'palmarès conservé à côté des réglages');
}

}
if (sec('Margaux jouable et fatigue')) {
console.log('Margaux jouable et fatigue');
{
  // 1 joueur contre CPU : toujours en simple (le double avec partenaire CPU
  // est le mode en équipe) ; la ligne JEU n'existe qu'à 2 joueurs adversaires
  const t = boot(); toMenu(t);
  check(t.peek('opt_val', O.MODE) === MODE.P1 && t.text(3, menuY(t, 2), 3) === 'JEU' && t.text(16, menuY(t, 2), 6) === 'SIMPLE', '1 joueur contre CPU : ligne JEU (simple ; double avec un partenaire CPU)');
  t.poke('cursor', 2); t.tap('RIGHT'); t.run(20);
  const dbl = t.peek('opt_val', O.MODE) === MODE.TEAM && t.peek('opt_val', O.CPART) === 0 && t.text(16, menuY(t, 2), 6) === 'DOUBLE';
  t.tap('RIGHT'); t.run(20);
  t.poke('cursor', 1); t.tap('RIGHT');
  let dark = 0; for (let n = 0; n < 20; n++) { t.run(1); if (!t.nes.ppu.f_bgVisibility) dark++; }
  check(dbl && t.peek('opt_val', O.MODE) === MODE.P2 && t.text(3, menuY(t, 2), 7) === 'FORMULE' && dark === 0, `1 joueur en double (partenaire CPU), puis 2 JOUEURS : ligne FORMULE ; menu redessiné sans couper l'écran (${dark} trame(s) noire(s))`);
  t.tap('LEFT'); t.run(20);
  check(t.text(3, menuY(t, 2), 3) === 'JEU' && t.text(3, menuY(t, t.peek('nvis')), 13).replace(/[\0 ]/g, '') === '' && t.text(3, menuY(t, -1), 13).replace(/[\0 ]/g, '') === '', 'retour à 1 joueur : lignes réécrites et recentrées, anciennes lignes effacées');
  const u = boot(); startWith(u, { MODE: MODE.P1, TYPE: 1 });
  check(app(u) === AS.MATCH && u.peek('npl') === 2, `1 joueur contre CPU avec un ancien réglage « double » : match en simple (${u.peek('npl')} joueurs)`);
  // Margaux (personnage 16) : menu, présentation, code de reprise
  const e = boot(); toMenu(e); setOpts(e, { P1: 15, P2: 1 }); toPick(e, 'TON JOUEUR');
  const nm19 = () => e.text(2, 18, 8).replace(/[\0<> ]/g, '');
  e.tap('RIGHT'); e.run(30);
  check(e.peek('opt_val', O.P1) === 16 && nm19() === 'MARGAUX', 'MARGAUX sélectionnable (17e personnage)');
  const nn = [];
  for (let k = 0; k < 4; k++) { e.tap('RIGHT'); e.run(30); nn.push(nm19()); }
  check(nn.join(',') === 'MAX,LOLA,PAPI,TITOU', `nouveaux personnages après Margaux : ${nn.join(', ')}`);
  e.tap('RIGHT'); e.run(30);
  check(e.peek('opt_val', O.P1) === 0, 'retour au premier personnage après TITOU');
  const g = boot(); toMenu(g); setOpts(g, { MODE: MODE.P2, P1: 16, TYPE: 1, P2: 3 }); g.tap('START'); passCustom(g); runUntil(g, () => scr(g) === SS.PRESENT, 120); g.run(30);
  check(scr(g) === SS.PRESENT && g.text(2, 18, 7) === 'MARGAUX' && g.text(2, 19, 1) === '+' && g.text(4, 19, 3) !== '   ',
    `présentation en double : MARGAUX, partenaire sur la ligne suivante (${g.text(2, 19, 6).replace(/\0/g, " ")})`);
  const c = boot(); startWith(c, { MODE: MODE.COMP, COMP: 0, FMT: 3, P1: 16, TYPE: 1, P2: 7 });
  c.tap('LEFT'); c.run(20);   // (2.77 : ouverture sur le tableau ; le code est sur la page du match)
  const code = c.text(10, 22, 15).replace(/ /g, '');
  check(scr(c) === SS.COMP && c.text(3, 11, 5) === 'MX/EM', `équipe abrégée « MX/EM » (pas de confusion avec MAYA « MA ») ; code ${code}`);
  const h = boot(); h.tap('SELECT'); h.run(10);
  const AL = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
  for (let i = 0; i < 13; i++) { const n = AL.indexOf(code[i]); for (let k = 0; k < n; k++) h.tap('UP', 1, 1, 1); if (i < 12) h.tap('RIGHT', 1, 1, 1); }
  h.tap('START'); h.run(40);
  check(scr(h) === SS.COMP && h.peek('c_pl', 0) === 16 && h.peek('c_pl2', 0) === 7, 'code de reprise avec Margaux relu');
  // tête propre à Margaux (cheveux longs, blonds, bouclés) en match
  const m = boot(); startWith(m, { FMT: 3, P1: 16 }); allCpu(m); m.run(60);
  const mt = new Set(); for (let i = 0; i < 44; i++) { mt.add(m.peek('marg_map', i)); mt.add(m.peek('marg_map', i) + 1); }
  mt.add(m.peek('marg_prof_l')); mt.add(m.peek('marg_prof_r'));
  const tl = oamTiles(m);
  check([...tl].some((x) => mt.has(x)), 'Margaux affichée avec sa propre chevelure');
  // jamais au club nudiste : lieu sauté au menu
  const n = boot(); n.poke('nude_unlocked', 1); toMenu(n);
  n.poke('opt_val', 16, O.P1); n.poke('opt_val', 2, O.ENV);
  toPick(n, 'LIEU'); n.tap('RIGHT'); n.run(30);
  check(n.peek('opt_val', O.ENV) === 4, 'avec Margaux, le club nudiste est sauté (lieu suivant : court Margaux)');
}
{
  // fatigue : déplacement d'un joueur humain en début d'échange et après 20 frappes
  const dist = (fat, hits) => {
    const e = boot(); startWith(e, { FMT: 3, FATIG: fat, SURF: 1 });   // gazon : sans glissade
    runUntil(e, () => e.peek('ms') === 0, 300);
    const s16 = (n, v, o = 0) => { e.poke(n, v & 255, o); e.poke(n, (v >> 8) & 255, o + 1); };
    e.poke('ms', 2); e.poke('b_live', 1); e.poke('b_vis', 0); e.poke('hitter', 0); e.poke('hitter_p', 2); e.poke('rally_hits', hits);
    s16('plx', 80 * 64, 0); s16('ply', 200 * 64, 0);
    // la goutte clignote (16 trames allumée, 16 éteinte) : on la cherche sur toute la course
    const x0 = e.peekS16('plx', 0); let t = false;
    e.down('RIGHT'); for (let f = 0; f < 20; f++) { e.run(1); t = t || oamTiles(e).has(14); } e.up('RIGHT');
    for (let f = 0; f < 16 && !t; f++) { e.run(1); t = oamTiles(e).has(14); }
    return [e.peekS16('plx', 0) - x0, t];
  };
  const [d0] = dist(1, 2), [d1, sweat] = dist(1, 20), [d2] = dist(0, 20);
  check(d1 < d0 && d1 > d0 * 0.7 && d2 === d0, `fatigue : ${d0} -> ${d1} (option activée), ${d2} (désactivée)`);
  check(sweat, 'goutte de sueur au-dessus des joueurs fatigués');
}

{
  // A + HAUT : à plat nettement plus rapide que le lifté ; A + BAS : croisé
  // court en angle, dans le carré de service près de la ligne de côté (sur
  // gazon : le robot se place sans glissade)
  const play = (dir) => {
    const e = boot(); startWith(e, { MODE: MODE.TRAIN, EX: 2, COUNT: 0, SURF: 1 });
    const shots = []; let cur = null, pr = 0, pb = 0;
    for (let n = 0; n < 60 * 90 && shots.length < 16; n++) {
      botStep(e, dir ? ['A', dir] : ['A']); e.run(1);
      const r = e.peek('rally_hits'), h = e.peek('hitter'), b = e.peek('bounces');
      if (r !== pr && h === 0) { if (cur) shots.push(cur); cur = { v: Math.hypot(e.peekS16('bvx'), e.peekS16('bvy')), x: null, y: null }; }
      if (cur && b === 1 && pb === 0 && h === 0 && cur.x === null) { cur.x = e.peekS16('bx') >> 6; cur.y = e.peekS16('by') >> 6; }
      pr = r; pb = b;
    }
    e.releaseAll();
    return shots;
  };
  const avg = (s) => s.reduce((a, x) => a + x.v, 0) / (s.length || 1);
  const lift = play(''), flat = play('UP'), short = play('DOWN');
  const landed = short.filter((s) => s.x !== null), angle = landed.filter((s) => s.y >= 87 && s.y <= 132 && (s.x < 92 || s.x > 164));
  check(avg(flat) > avg(lift) * 1.15, `à plat nettement plus rapide que le lifté (${avg(flat).toFixed(0)} contre ${avg(lift).toFixed(0)})`);
  check(landed.length >= 5 && angle.length >= landed.length * 0.7, `croisé court : ${angle.length}/${landed.length} balles en angle dans le carré de service`);
}

{
  // public : suit la balle du regard (tuiles en CHR-RAM), ola (tribunes
  // réécrites puis rétablies), gradins en salle et bancs au club (palette 3)
  const e = boot(); startWith(e, { ENV: 0, SURF: 2, REPLAY: 0 }); allCpu(e); e.run(200);   /* (sans ralentis : un zoom en plein écran masquerait les tribunes) */
  runUntil(e, () => e.peek('ms') === 2, 600);   // un échange en cours (le public suit la balle)
  const r3 = (sym, off) => e.nes.rom.rom[3][e.addr(sym) - 0x8000 + off];
  const ci = [...Array(6).keys()].map((k) => r3('crowd_idx', k)), chi = ci.map((t) => t + 4);   /* (tuiles « bras levés » : 4 après celles du public, gen_assets.py ; cheer_idx retiré en 3.67) */
  const tileIs = (k, sym) => { for (let b = 0; b < 16; b++) if (e.nes.ppu.vramMem[ci[k] * 16 + b] !== r3(sym, k * 16 + b)) return false; return true; };
  const by = e.addr('by'), hold = (hi) => { for (let n = 0; n < 12; n++) { e.nes.cpu.mem[by + 1] = hi; e.poke('b_vis', 1); e.run(1); } };
  hold(0x10); const up = [0, 1, 2, 3, 4, 5].every((k) => tileIs(k, 'crowd_up'));
  hold(0x30); const dn = [0, 1, 2, 3, 4, 5].every((k) => tileIs(k, 'crowd_norm'));
  check(up && dn, 'public : regarde vers le haut puis vers le bas selon la balle');
  const stands = () => { const t = []; for (let r = 4; r < 30; r++) for (const c of [0, 1, 2, 3, 28, 29, 30, 31]) t.push(e.nes.ppu.vramMem[0x2000 + r * 32 + c]); return t; };
  const before = stands().join();
  e.poke('crowd_timer', 64); let seen = 0;
  for (let n = 0; n < 40; n++) { e.run(1); if (stands().some((t) => chi.includes(t))) seen++; }
  e.run(60);
  check(seen > 20 && stands().join() === before, `ola : la vague descend les tribunes (${seen} trames) puis tout est rétabli (état ${e.peek('ola_on')}, échange ${e.peek('rally_hits')})`);
  const g = boot(); startWith(g, { ENV: 2, SURF: 2 });
  const h = boot(); startWith(h, { ENV: 1, SURF: 1 });
  const cb = [...Array(6).keys()].map((k) => r3('crowdb_idx', k));   // jeu B : club et salle
  const crowdIn = (x) => { let n = 0; for (let r = 4; r < 30; r++) for (const c of [0, 1, 30, 31]) if (cb.includes(x.nes.ppu.vramMem[0x2000 + r * 32 + c])) n++; return n; };
  check(crowdIn(g) >= 80 && crowdIn(h) >= 24 && (g.nes.ppu.vramMem[0x23C0 + 2 * 8] & 3) === 3,
    `spectateurs en salle (${crowdIn(g)} tuiles) et au club (${crowdIn(h)}), bien visibles (palette 3)`);
}
{
  // réactions du public (canal de bruit) : applaudissements rythmés avant une
  // balle de match, silence au lancer, « OOOH » sur une balle dehors de peu,
  // soupir sur une double faute
  const e = boot(); startWith(e, { FMT: 3 }); e.run(60);
  const mm = e.nes.mmap, w = mm.write.bind(mm); let env = 0; const log = [];
  mm.write = (a, v) => { if (a === 0x400C) { env = v; if (v === 0x30) log.push('silence'); } if (a === 0x400E) log.push(env.toString(16) + '/' + v.toString(16)); return w(a, v); };
  const s16 = (n, v) => { e.poke(n, v & 255); e.poke(n, (v >> 8) & 255, 1); };
  e.poke('sc_games', 3, 0); e.poke('sc_points', 3, 0); e.poke('sc_points', 0, 1); e.poke('sc_server', 0);
  e.poke('sc_crit', 4 | 1);   /* (2.71 : calculé à la fin de chaque point ; ici le score est posé à la main) */
  e.poke('ms', 2); e.run(1); e.poke('ms', 0); e.poke('ms_timer', 250); log.length = 0; e.run(60);
  const claps = log.filter((x) => x === '1/5').length;
  log.length = 0; e.tap('A', 1, 1, 0); e.run(3);
  const hush = log.includes('silence');
  // balle dehors de 2 px (couloir gauche du simple)
  e.poke('ms', 2); e.run(1); log.length = 0;
  s16('bx', 70 * 64); s16('by', 100 * 64); e.poke('end_reason', 2); e.poke('ump_arm', 1); e.poke('ms', 3); e.poke('ms_timer', 80); e.run(40);   // (2 px dehors : ligne et rayon de la balle compris, 2.76)
  const ooh = log.includes('b/5');
  e.poke('ms', 2); e.run(1); log.length = 0; e.poke('st_dfaults', e.peek('st_dfaults', 0) + 1, 0); e.poke('ump_arm', 0); e.poke('ms', 3); e.run(40);
  const groan = log.includes('9/9');
  check(claps >= 2 && hush && ooh && groan, `réactions : ${claps} applaudissements sur balle de match, silence au lancer${hush ? '' : ' (absent)'}, « OOOH »${ooh ? '' : ' (absent)'}, soupir${groan ? '' : ' (absent)'}`);
}

{
  // bruitages : « pok » de la frappe avec un corps au triangle, souffle du geste,
  // bip du juge électronique sur une balle dehors, crissement sur dur, et
  // priorités du canal de bruit (un rebond ne coupe plus l'ovation)
  const e = boot(); startWith(e, { FMT: 3, SURF: 2 }); e.run(60);
  const mm = e.nes.mmap, w = mm.write.bind(mm); const log = [];
  mm.write = (a, v) => { if (a >= 0x4000 && a <= 0x4013) log.push([a, v]); return w(a, v); };   /* (2.93 : avec le DMC, échantillons d'impact) */
  const has = (a, v) => log.some(([x, y]) => x === a && (v === undefined || y === v));
  const s16 = (n, v, o = 0) => { e.poke(n, v & 255, o); e.poke(n, (v >> 8) & 255, o + 1); };
  // frappe du joueur : geste (souffle) puis frappe (triangle)
  e.poke('ms', 2); e.poke('b_live', 1); e.poke('b_vis', 1); e.poke('b_serve', 0); e.poke('bounces', 1);
  e.poke('hitter', 1); e.poke('hitter_p', 1); e.poke('rally_hits', 3); e.poke('bgrav', 0);
  s16('plx', 128 * 64, 0); s16('ply', 200 * 64, 0);
  s16('bx', 138 * 64); s16('by', 155 * 64); s16('bz', 6 * 64); s16('bvx', 0); s16('bvy', 128); s16('bvz', 0);
  log.length = 0; e.down('A'); e.run(8); e.up('A');
  for (let i = 0; i < 40 && e.peek('hitter') !== 0; i++) e.run(1);
  const whoosh = has(0x400E, 0x07) && has(0x400C, 0x14);   /* (2.89 : souffle sourd et discret) */
  const pok = has(0x4013) && has(0x4012);   /* (2.93 : échantillon d'impact « tac » ou « ploc ») */
  // balle dehors pendant l'échange : bip
  e.poke('ms', 2); e.run(1); log.length = 0;
  s16('bx', 40 * 64); s16('by', 100 * 64); e.poke('end_reason', 2); e.poke('ump_arm', 1); e.poke('ms', 3); e.poke('ms_timer', 80); e.run(2);
  const beep = has(0x4002, 0x50) && has(0x4003, 0x01);   /* (3.24 : bip dehors grave, $150) */
  // ovation (priorité 2) puis rebond (priorité 1) : le rebond ne la coupe pas
  e.poke('ms', 2); e.run(1); log.length = 0;
  e.poke('crowd_timer', 0); e.poke('ms', 3); e.run(1);
  e.poke('noise_hold', 40); e.poke('noise_pri', 2); log.length = 0;
  s16('bz', 1 * 64); s16('bvz', -64); e.poke('b_live', 0); e.run(3);
  const kept = !has(0x400E, 0x0A);       // rebond sur dur : période $0A
  // plus de crissement (supprimé à la demande) : un demi-tour en pleine course sur dur reste muet sur le carré 2
  e.poke('ms', 2); e.poke('b_live', 1); e.poke('hitter', 0); log.length = 0;
  e.down('RIGHT'); e.run(10); e.up('RIGHT'); e.down('LEFT'); e.run(10); e.up('LEFT');
  const quiet = !has(0x4007) && !has(0x4005);
  check(whoosh && pok && beep && kept && quiet, `bruitages : souffle${whoosh ? '' : ' (absent)'}, impact échantillonné${pok ? '' : ' (absent)'}, bip dehors${beep ? '' : ' (absent)'}, ovation non coupée${kept ? '' : ' (coupée)'}, pas de crissement${quiet ? '' : ' (présent)'}`);
}

{
  // service faux : bip du juge électronique, comme une balle dehors
  // (un set complet : en format rapide, il arrive qu'aucun service ne soit faux)
  const e = boot(); startWith(e, { FMT: 0 }); allCpu(e);
  const mm = e.nes.mmap, w = mm.write.bind(mm); let beep = false;
  mm.write = (a, v) => { if (a === 0x4002 && v === 0x50) beep = true; return w(a, v); };   /* (3.24 : bip grave, comme la balle dehors) */
  let faults = 0, beeps = 0, prev = e.peek('ms');
  for (let f = 0; f < 60 * 60 * 12 && faults < 3 && app(e) === AS.MATCH; f++) {
    beep = false; const srv = e.peek('b_serve'); e.run(1);
    const ms = e.peek('ms');
    if (prev !== 3 && ms === 3 && srv && e.peek('rally_hits') <= 1 && e.peek('ump_arm')) { faults++; if (beep) beeps++; }
    prev = ms;
  }
  check(faults > 0 && beeps === faults, `service faux : bip (${beeps}/${faults})`);
}
}
if (sec('Service canon')) {
console.log('Service canon');
{
  // frappe A k trames après le lancer : seules 2 trames consécutives (le sommet) donnent un service canon
  const trial = (k, lv = 1) => {
    const e = boot(); startWith(e, { FMT: 3, LEVEL: lv });
    runUntil(e, () => e.peek('ms') === 0 && e.peek('sc_server') === 0, 600);
    // la première trame d'un point (mise en place du service) déborde : un
    // appui d'une seule trame peut y être perdu ; un joueur appuie plus longtemps
    e.run(6);
    e.poke('ms_timer', 200);
    e.tap('A', 1, 1, 0);
    runUntil(e, () => e.peek('ms') === 1, 30);
    e.run(k - 1); e.tap('A', 1, 1, 0); e.run(3);
    return { canon: e.peek('srv_canon'), vy: Math.abs(e.peekS16('bvy')), msg: msgText(e), msg2: (() => { let t = ''; for (let i = 0; i < 14; i++) t += String.fromCharCode(e.peek('msg2', i)); return t.trim(); })(), ok: e.peek('st_canon', 0), tried: e.peek('st_ctry', 0) };
  };
  const res = []; for (let k = 22; k <= 34; k++) res.push([k, trial(k)]);
  const hits = res.filter(([, r]) => r.canon).map(([k]) => k);
  check(hits.length === 2 && hits[1] === hits[0] + 1, `fenêtre du service canon : 2 trames consécutives (${hits.join(', ')})`);
  const c = res.find(([, r]) => r.canon)[1], n = res.find(([k, r]) => !r.canon && k === hits[0] - 3)[1];
  check(c.vy > n.vy * 1.4 && c.msg === '' && /^\d{3} KM\/H/.test(c.msg2) && c.ok === 1 && c.tried === 1, `service canon plus rapide (${c.vy} contre ${n.vy}), annoncé par sa vitesse seule (« ${c.msg2} », 3.22 ; 3.97 : sans « SERVICE CANON ») et compté`);
  // le CPU Normal ne le réussit jamais
  const f = boot(); startWith(f, { FMT: 0, LEVEL: 1 }); allCpu(f);   // (un set : assez de services)
  let cpu = 0, serves = 0, prev = 0;
  runUntil(f, () => { const m = f.peek('ms'); if (m === 2 && prev === 1) { serves++; cpu += f.peek('srv_canon'); } prev = m; return serves >= 40 || app(f) !== AS.MATCH; }, 60 * 60 * 10);
  check(serves >= 20 && cpu === 0, `CPU Normal : aucun service canon sur ${serves} services`);
}

}
if (sec('Frappe parfaite')) {
console.log('Frappe parfaite');
{
  // balle qui arrive sur le joueur du bas après rebond ; A maintenu puis relâché k trames avant
  // son entrée dans la zone de frappe : seules 3 trames consécutives donnent une frappe parfaite
  const trial = (k, x = 138, dive = 0) => {
    const e = boot(); startWith(e, { FMT: 3, SURF: 1 });   // gazon : le joueur ne glisse pas après sa mise en place
    runUntil(e, () => e.peek('ms') === 0, 300);
    const s16 = (n, v, o = 0) => { e.poke(n, v & 255, o); e.poke(n, (v >> 8) & 255, o + 1); };
    e.poke('ms', 2); e.poke('b_live', 1); e.poke('b_vis', 1); e.poke('b_serve', 0); e.poke('bounces', 1);
    e.poke('hitter', 1); e.poke('hitter_p', 1); e.poke('rally_hits', 3); e.poke('bgrav', 0);
    s16('plx', 128 * 64, 0); s16('ply', 200 * 64, 0);
    s16('bx', x * 64); s16('by', 155 * 64); s16('bz', 6 * 64); s16('bvx', 0); s16('bvy', 128); s16('bvz', 0);
    // la balle entre dans la zone (dy >= -15) quand by >= 185 : 15 trames
    e.down('A'); e.run(Math.max(1, 15 - k)); e.up('A');
    for (let i = 0; i < 40 && e.peek('hitter') !== 0; i++) { if (dive) e.poke('dive_t', dive, 0); e.run(1); }   /* (3.72) dive : joueur en plongeon à la frappe */
    return { hit: e.peek('hitter') === 0, perf: e.peek('hit_perf'), vy: Math.abs(e.peekS16('bvy')), n: e.peek('st_perf', 0), tries: e.peek('st_ptry', 0) };
  };
  const res = []; for (let k = 0; k <= 8; k++) res.push([k, trial(k)]);
  const ks = res.filter(([, r]) => r.perf).map(([k]) => k);
  check(ks.length === 3 && ks[2] === ks[0] + 2 && res.every(([, r]) => r.hit), `fenêtre de la frappe parfaite : 3 trames consécutives (relâché ${ks.join(', ')} trames avant)`);
  const p = res.find(([, r]) => r.perf)[1];
  check(p.n === 1 && p.tries === 1, 'frappe parfaite comptée');
  // (3.72) la même frappe, joueur en plongeon (sauvetage) : jamais parfaite
  const dv = ks.map(k => trial(k, 138, 2));   /* (fin du plongeon, au sol : le joueur ne bouge plus) */
  check(dv.every(r => r.hit && !r.perf && r.n === 0), `en plongeon, même lâcher : frappe jamais parfaite (${dv.map(r => (r.hit ? 'frappée' : 'ratée') + (r.perf ? ' PARFAITE' : '')).join(', ')})`);
  // nettement plus rapide qu'une frappe normale relâchée une trame plus tôt
  const nrm = res.find(([k]) => k === ks[2] + 1)[1];
  check(p.vy > nrm.vy * 1.3, `frappe parfaite plus puissante (${p.vy} contre ${nrm.vy}, +${Math.round((p.vy / nrm.vy - 1) * 100)} %)`);
  // fatigue (échange de plus de 20 frappes) : frappe normale plus rapide
  const tiredHit = (rh) => {
    const e = boot(); startWith(e, { FMT: 3 });
    runUntil(e, () => e.peek('ms') === 0, 300);
    const s16 = (n, v, o = 0) => { e.poke(n, v & 255, o); e.poke(n, (v >> 8) & 255, o + 1); };
    e.poke('ms', 2); e.poke('b_live', 1); e.poke('b_vis', 1); e.poke('b_serve', 0); e.poke('bounces', 1);
    e.poke('hitter', 1); e.poke('hitter_p', 1); e.poke('rally_hits', rh); e.poke('bgrav', 0);
    s16('plx', 128 * 64, 0); s16('ply', 200 * 64, 0);
    s16('bx', 138 * 64); s16('by', 155 * 64); s16('bz', 6 * 64); s16('bvx', 0); s16('bvy', 128); s16('bvz', 0);
    e.down('A'); e.run(14);
    for (let i = 0; i < 40 && e.peek('hitter') !== 0; i++) e.run(1);
    e.up('A');
    return { vy: Math.abs(e.peekS16('bvy')), perf: e.peek('hit_perf') };
  };
  const fresh = tiredHit(3), worn = tiredHit(25);
  check(!fresh.perf && !worn.perf && worn.vy > fresh.vy * 1.15, `fatigue : frappe plus rapide en fin de long échange (${worn.vy} contre ${fresh.vy})`);
  // HAUT / BAS relatifs au joueur : « vers l'adversaire » = coup long, « vers
  // soi » = coup court, que le joueur soit en bas ou en haut de l'écran
  const shot = (top, dir, btn = 'A') => {
    const e = boot(); startWith(e, { FMT: 3 });
    runUntil(e, () => e.peek('ms') === 0, 300);
    const s16 = (n, v, o = 0) => { e.poke(n, v & 255, o); e.poke(n, (v >> 8) & 255, o + 1); };
    e.poke('sc_swap', top ? 1 : 0);
    e.poke('ms', 2); e.poke('b_live', 1); e.poke('b_vis', 1); e.poke('b_serve', 0); e.poke('bounces', 1);
    e.poke('hitter', 1); e.poke('hitter_p', 1); e.poke('rally_hits', 3); e.poke('bgrav', 0);
    s16('plx', 128 * 64, 0); s16('ply', (top ? 40 : 200) * 64, 0);
    s16('bx', 138 * 64); s16('by', (top ? 90 : 155) * 64); s16('bz', 6 * 64); s16('bvx', 0); s16('bvy', top ? -128 : 128); s16('bvz', 0);
    e.down(btn); e.run(top ? 17 : 12); e.down(dir);
    for (let i = 0; i < 40 && e.peek('hitter') !== 0; i++) e.run(1);
    e.releaseAll();
    return e.peek('last_shot');
  };
  const sb = [shot(0, 'UP'), shot(0, 'DOWN'), shot(1, 'UP'), shot(1, 'DOWN')];
  check(sb[0] === 4 && sb[1] === 5 && sb[2] === 5 && sb[3] === 4,
    `commandes relatives : en bas, HAUT à plat / BAS croisé court ; en haut, HAUT croisé court / BAS à plat (${sb.join(',')})`);
  const bb = [shot(0, 'UP', 'B'), shot(0, 'DOWN', 'B'), shot(1, 'UP', 'B'), shot(1, 'DOWN', 'B')];
  check(bb[0] === 2 && bb[1] === 3 && bb[2] === 3 && bb[3] === 2,
    `commandes relatives avec B : en bas, HAUT lob / BAS amortie ; en haut, l'inverse (${bb.join(',')})`);
  const collee = trial(ks[1], 130), ext = trial(ks[1], 148);
  check(!collee.perf && !ext.perf && collee.hit && ext.hit, 'balle collée au corps ou en extension : frappe normale');
}

}
if (sec('Entraînement : retour sur le timing')) {
console.log('Entraînement : retour sur le timing');
{
  const msg2 = (e) => { let t = ''; for (let i = 0; i < 14; i++) t += String.fromCharCode(e.peek('msg2', i)); return t.replace(/\0/g, ' ').trim(); };
  // service (exercice SERVICE) : frappe A k trames après le lancer
  const serve = (k) => {
    const e = boot(); startWith(e, { MODE: MODE.TRAIN, EX: 5 });
    runUntil(e, () => e.peek('ms') === 0 && e.peek('sc_server') === 0, 600);
    e.tap('A', 1, 1, 0); runUntil(e, () => e.peek('ms') === 1, 30);
    e.run(k - 1); e.tap('A', 1, 1, 0); e.run(2);
    return msgText(e) + ' / ' + msg2(e);
  };
  const s1 = serve(25), s2 = serve(31), s3 = serve(28);
  check(s1 === 'EN AVANCE DE / 3 IMAGES' && s2 === 'EN RETARD DE / 2 IMAGES' && /^\/ \d{3} KM\/H$/.test(s3.trim()), `service : « ${s1} », « ${s2} », « ${s3} »`);
  // coup droit : relâché 5 trames avant l'arrivée, ou bouton gardé enfoncé, ou balle collée
  const stroke = (k, x = 138) => {
    const e = boot(); startWith(e, { MODE: MODE.TRAIN, EX: 6 });
    runUntil(e, () => e.peek('ms') === 2 || e.peek('ms') === 0, 300);
    const s16 = (n, v, o = 0) => { e.poke(n, v & 255, o); e.poke(n, (v >> 8) & 255, o + 1); };
    e.poke('ms', 2); e.poke('b_live', 1); e.poke('b_vis', 1); e.poke('b_serve', 0); e.poke('bounces', 1);
    e.poke('hitter', 1); e.poke('hitter_p', 1); e.poke('rally_hits', 3); e.poke('bgrav', 0);
    s16('plx', 128 * 64, 0); s16('ply', 200 * 64, 0);
    s16('bx', x * 64); s16('by', 155 * 64); s16('bz', 6 * 64); s16('bvx', 0); s16('bvy', 128); s16('bvz', 0);
    e.down('A'); e.run(Math.max(1, 15 - k)); if (k >= 0) e.up('A');
    for (let i = 0; i < 40 && e.peek('hitter') !== 0; i++) e.run(1);
    e.releaseAll(); e.run(1);
    return msgText(e) + ' / ' + msg2(e);
  };
  const a = stroke(5), b = stroke(-1), c = stroke(1, 131), d = stroke(1);
  check(a === 'EN AVANCE DE / 3 IMAGES' && b === 'DECLENCHEZ / PLUS TOT' && c === 'BALLE TROP / PRES DE VOUS' && d.startsWith('COUP PARFAIT'),
    `coup droit : « ${a} », « ${b} », « ${c} », « ${d} »`);
}

}
if (sec('Fondus entre les écrans')) {
console.log('Fondus entre les écrans');
{
  const e = boot(); e.run(20);
  const seen = [];
  e.down('START'); e.run(1); e.up('START');
  for (let i = 0; i < 40; i++) { e.run(1); seen.push(e.peek('fade_lvl')); }
  const max = Math.max(...seen), last = seen[seen.length - 1];
  const down = seen.indexOf(max), steps = new Set(seen.slice(down));
  check(max === 64 && last === 0 && steps.size >= 4 && scr(e) === SS.MENU, `fondu au noir puis retour progressif (${[...new Set(seen)].join(' > ')})`);
}

}
if (sec('Récapitulatif du score')) {
console.log('Récapitulatif du score');
{
  // match en 3 sets ; on avance le score à 5-0 pour atteindre vite la fin du 1er set
  const e = boot(); startWith(e, { FMT: 1 }); allCpu(e);
  runUntil(e, () => e.peek('ms') === 0, 300);
  // balle de set (5-0, 40-0) remise à chaque service jusqu'à la fin du 1er set
  runUntil(e, () => {
    if (app(e) === AS.MATCH && e.peek('ms') === 0 && e.peek('sc_set_no') === 0) {
      e.poke('sc_games', 5, 0); e.poke('sc_games', 0, 1); e.poke('sc_points', 3, 0); e.poke('sc_points', 0, 1);
    }
    return scr(e) === SS.SETBREAK && app(e) === AS.SCREENS;
  }, 60 * 60 * 4);
  e.run(30);
  const tx = (x, y, n) => e.text(x, y, n).replace(/\0/g, ' ');
  const t5 = tx(0, 5, 32), t5t = t5.trim(), t5x = t5.indexOf(t5t[0]);   // (4.00) titre centré
  check(scr(e) === SS.SETBREAK && t5t.startsWith('1ER SET POUR') && t5x === (32 - t5t.length) >> 1 && tx(4, 6, 3) === 'SET' && tx(25, 6, 5) === 'MATCH' && tx(4, 9, 3) === 'MIN', 'fin du 1er set : écran récapitulatif (titre, tableau des sets, statistiques)');
  const l0 = tx(4, 7, 24), l1 = tx(4, 8, 24);   /* (3.78 : nom, jeux du set, sets gagnés) */
  check(/^[A-Z]{4}\s+\d\s+[01]$/.test(l0.trim()) && /^[A-Z]{4}\s+\d\s+[01]$/.test(l1.trim()), `tableau des sets : « ${l0.trim()} » / « ${l1.trim()} »`);
  check(tx(2, 23, 14) === 'BALLES LIMITES' && /\d/.test(tx(19, 23, 9)), `(3.18c) fin de set : ligne des balles limites (« ${tx(2, 23, 28).trim()} »)`);
  check(tx(2, 25, 12) === 'AU SERVICE :' && tx(5, 27, 21) === 'UN BOUTON : REPRENDRE', `(3.78) fin de set : serveur du set suivant (« ${tx(2, 25, 28).trim()} »), touche sous le filet`);
  check(e.peek('music_cur') === 8, 'petite musique sur l\'écran de fin de set');
  // n'importe quel bouton (ici B) ferme l'écran aussitôt, sans fondu
  e.tap('B', 1, 1, 0); let n = 0;
  while (app(e) !== AS.MATCH && n < 30) { e.run(1); n++; }
  check(app(e) === AS.MATCH && n <= 20 && e.peek('music_cur') === 0, `B : retour au court en ${n + 1} trames, musique coupée`);
  e.run(30);
  check(app(e) === AS.MATCH && /^[A-Z]{4} \d \d/.test(msgText(e)), `reprise du match, score des sets dans le bandeau : « ${msgText(e)} »`);
  // un jeu plus tard : (2.76) plus de rappel des jeux en haut (le bandeau les donne)
  let after = '', played = false;
  runUntil(e, () => {
    if (e.peek('ms') === 0 && e.peek('sc_games', 0) + e.peek('sc_games', 1) === 0) { const sv = e.peek('sc_server'); e.poke('sc_points', 3, sv); e.poke('sc_points', 0, sv ^ 1); }   /* (3.31 : 40-0 pour le serveur, quel qu'il soit : le joueur humain ne joue pas) */
    if (e.peek('ms') <= 1 && e.peek('sc_server') === 0 && (e.frames & 15) === 0) e.tap('A', 1, 1, 0);   /* (le joueur humain sert, s'il le faut : lancer puis frappe) */
    const t = msgText(e); if (/^[A-Z]{4} \d \d/.test(t) && e.peek('sc_games', 0) + e.peek('sc_games', 1) > 0) after = t;
    if (e.peek('sc_games', 0) + e.peek('sc_games', 1) > 0 && e.peek('ms') === 2) played = true;
    return played;
  }, 60 * 60 * 3);
  check(played && after === '', `après un jeu : pas de rappel des jeux en haut (« ${after} »)`);
}

}
if (sec('Bandeau devant le joueur du haut')) {
console.log('Bandeau devant le joueur du haut');
{
  const e = boot(); startWith(e, { FMT: 3 }); allCpu(e);
  let ok = false, bad = false;
  runUntil(e, () => {
    if (e.peek('ms') === 0 && e.peekS16('ply', 2) / 64 < 50) {
      e.run(2);
      for (let i = 0; i < 64; i++) {
        const y = e.peek('oam_buf', i * 4) + 1, a = e.peek('oam_buf', i * 4 + 2);
        if (y >= 0xF0) continue;
        if (y + 7 <= 31 && (e.peek('oam_buf', i * 4 + 1) >= 0x10) && (a & 0x20)) ok = true;   // tête dans le bandeau : derrière le texte
        if (y >= 32 && (a & 0x20)) bad = true;                                               // jamais derrière le court
      }
      return ok;
    }
    return false;
  }, 60 * 60 * 3);
  check(ok && !bad, 'joueur du haut au service : sa tête passe derrière le texte du bandeau, le reste du sprite devant le court');
}

}
if (sec('Panneaux : tuiles empruntées rétablies')) {
console.log('Panneaux : tuiles empruntées rétablies');
{
  // club nudiste, puis stade dans la même partie : les tuiles du panneau retrouvent leur dessin
  const e = boot(); e.poke('nude_unlocked', 1);
  startWith(e, { FMT: 3, ENV: 3 }); allCpu(e); e.run(60);
  const rb = (sym, off) => e.nes.rom.rom[26][e.addr(sym) - 0x8000 + off];
  const idx = [...Array(8).keys()].map((k) => rb('sign2_idx', k));
  const chr = (src) => { for (let b = 0; b < 128; b++) if (e.nes.ppu.vramMem[idx[b >> 4] * 16 + (b & 15)] !== rb(src, b)) return false; return true; };
  const atNude = chr('sign2_chr');
  e.tap('START', 1, 1, 2); e.tap('SELECT', 1, 1, 2);
  runUntil(e, () => app(e) === AS.SCREENS, 120); e.run(30);
  setOpts(e, { ENV: 0 }); e.tap('START'); e.run(40);
  if (scr(e) === SS.PRESENT) { e.tap('A'); e.run(70); }
  check(atNude && app(e) === AS.MATCH && chr('sign2_orig'), 'club nudiste puis stade : décor d\'origine rétabli');
}

}
if (sec('Filet qui tremble')) {
console.log('Filet qui tremble');
{
  const e = boot(); startWith(e, { FMT: 3 }); allCpu(e);
  runUntil(e, () => e.peek('ms') === 0, 300);
  const s16 = (n, v, o = 0) => { e.poke(n, v & 255, o); e.poke(n, (v >> 8) & 255, o + 1); };
  // balle basse qui arrive dans le filet
  e.poke('ms', 2); e.poke('b_live', 1); e.poke('b_vis', 1); e.poke('b_serve', 0); e.poke('bounces', 0);
  e.poke('hitter', 0); e.poke('rally_hits', 3); e.poke('bgrav', 0);
  s16('bx', 100 * 64); s16('by', 140 * 64); s16('bz', 2 * 64); s16('bvx', 0); s16('bvy', -128); s16('bvz', 0);
  runUntil(e, () => e.peek('net_shake') > 0, 30);
  const rb = (sym, off) => e.nes.rom.rom[3][e.addr(sym) - 0x8000 + off];
  const ni = rb('net_idx', 0);
  let shaken = false;
  for (let f = 0; f < 16; f++) {
    e.run(1);
    let same = true; for (let b = 0; b < 16; b++) if (e.nes.ppu.vramMem[ni * 16 + b] !== rb('net_shk', b)) same = false;
    if (same) shaken = true;
  }
  e.run(10);
  let rest = true; for (let b = 0; b < 16; b++) if (e.nes.ppu.vramMem[ni * 16 + b] !== rb('net_norm', b)) rest = false;
  check(shaken && rest && e.peek('net_shake') === 0, 'balle dans le filet : les mailles tremblent puis reviennent au repos');
}
{
  // perspective (2.68) : les tuiles du filet listées par le générateur (banque
  // 16) prennent leur dessin secoué, puis reviennent au repos, dans 5 lieux
  let bad = [];
  for (const env of [0, 1, 2, 4, 5]) {
    const e = boot(); startWith(e, { FMT: 3, VIEW: 1, ENV: env }); allCpu(e);
    runUntil(e, () => e.peek('ms') === 0, 300);
    const rb = (off) => e.nes.rom.rom[16][off];
    const tab = e.addr('persp_net') - 0x8000, ptr = rb(tab + env * 2) | (rb(tab + env * 2 + 1) << 8);
    const base = ptr - 0x8000, n = rb(base), vm = e.nes.ppu.vramMem;
    const state = (k) => { let ok = 0; for (let i = 0; i < n; i++) { const t = rb(base + 1 + i * 33); let same = true; for (let b = 0; b < 16; b++) if (vm[t * 16 + b] !== rb(base + 2 + i * 33 + k * 16 + b)) same = false; if (same) ok++; } return ok; };
    const rest0 = state(0);
    e.poke('net_shake', 14);
    let shaken = 0; for (let f = 0; f < 16; f++) { e.run(1); shaken = Math.max(shaken, state(1)); }
    e.run(4);
    if (rest0 !== n || shaken !== n || state(0) !== n || e.peek('net_shake') !== 0) bad.push(`${env}:${rest0}/${shaken}/${state(0)}/${n}`);
  }
  check(bad.length === 0, `perspective : le filet tremble (toutes ses tuiles secouées), puis revient au repos, dans 5 lieux ${bad.join(' ')}`);
}

}
if (sec('Rotation des sprites (double)')) {
console.log('Rotation des sprites (double)');
{
  // 4 joueurs près du filet : jusqu'à 12 sprites sur une ligne. Avec la rotation, chaque
  // sprite est parmi les 8 premiers de ses lignes au moins une trame sur deux
  const e = boot(); startWith(e, { MODE: MODE.P2, FMT: 3, TYPE: 1 }); allCpu(e);
  runUntil(e, () => e.peek('ms') === 0, 300);
  e.tap('START', 1, 1, 2);
  const s16 = (n, v, o = 0) => { e.poke(n, v & 255, o); e.poke(n, (v >> 8) & 255, o + 1); };
  // (2.75 : sous le bandeau de pause, rangées 12 à 17, les sprites sont cachés : joueurs plus bas)
  [[96, 186], [104, 176], [150, 184], [158, 178]].forEach(([x, y], i) => { s16('plx', x * 64, i * 2); s16('ply', y * 64, i * 2); });
  const seen = new Map(); let rot = new Set(), maxLine = 0, frames = 0;
  for (let f = 0; f < 8; f++) {
    e.run(1); frames++;
    rot.add(e.peek('spr_rot'));
    const spr = []; for (let i = 0; i < 64; i++) { const y = e.peek('oam_buf', i * 4); if (y < 0xEF) spr.push({ y: y + 1, key: e.peek('oam_buf', i * 4 + 1) + ',' + e.peek('oam_buf', i * 4 + 3) }); }
    const count = new Array(256).fill(0), vis = new Set();
    for (const sp of spr) { let ok = true; for (let l = sp.y; l < sp.y + 8 && l < 256; l++) { if (count[l] >= 8) ok = false; count[l]++; } if (ok) vis.add(sp.key); seen.set(sp.key, (seen.get(sp.key) || 0) + (ok ? 1 : 0)); }
    maxLine = Math.max(maxLine, ...count);
  }
  const never = [...seen].filter(([, n]) => n === 0).length;
  check(rot.size > 4 && maxLine > 8 && never === 0, `rotation active (${rot.size} départs différents), jusqu'à ${maxLine} sprites par ligne, aucun sprite masqué en permanence`);
  // en simple : pas de rotation
  const g = boot(); startWith(g, { FMT: 3 }); allCpu(g); g.run(200);
  check(g.peek('spr_rot') === 0, 'simple : ordre des sprites fixe (pas de rotation inutile)');
}

}
if (sec('Victoire : sauts de joie et confettis')) {
console.log('Victoire : sauts de joie et confettis');
{
  const confetti = boot().peek('confetti_tile');
  // le joueur humain (équipe 0) gagne : confettis et bonds du vainqueur
  const e = boot(); startWith(e, { MODE: MODE.P1 }); e.run(60);
  e.poke('sc_winner', 0); e.poke('ms_timer', 160); e.poke('ms', 4); e.poke('hl_fin', 1); e.run(2);
  let conf = 0, ys = new Set();
  for (let n = 0; n < 40; n++) {
    e.run(1);
    const t = oamTiles(e); if (t.has(confetti) && t.has(3)) conf++;
    let top = 255; for (let i = 0; i < 64; i++) { const y = e.peek('oam_buf', i * 4), tl = e.peek('oam_buf', i * 4 + 1); if (y < 0xEF && tl !== confetti && tl !== 3 && y > 120 && e.peek('oam_buf', i * 4 + 3) >= 40) top = Math.min(top, y); /* hors arbitre (x < 40) */ }
    ys.add(top);
  }
  check(conf >= 38, `victoire d'un humain : pluie d'étoiles et de confettis (${conf}/40 trames)`);
  check(ys.size >= 4, `le vainqueur (en bas) sautille de joie (${ys.size} hauteurs différentes)`);
  check(e.peek('app_state') === AS.MATCH, 'la fête ne bloque pas la fin du match');
  runUntil(e, () => e.peek('app_state') !== AS.MATCH, 300);
  check(e.peek('app_state') === AS.SCREENS, 'puis écran des résultats');
  // fanfare de victoire : exactement la durée de la fête (160 trames), mélodie et basse
  const dur = (sym) => { const b10 = e.nes.rom.rom[10]; let a = e.addr(sym) - 0x8000, n = 0; while (b10[a] !== 0xFF) { n += b10[a + 1]; a += 2; } return n; };
  check(dur('mus_vict_mel') === 160 && dur('mus_vict_bass') === 160, `fanfare de victoire : ${dur('mus_vict_mel')}/${dur('mus_vict_bass')} trames (durée de la fête)`);
  // feux d'artifice : 3 gerbes de 4 étoiles qui s'écartent
  const g = boot(); startWith(g, { MODE: MODE.P1 }); g.run(60);
  g.poke('sc_winner', 0); g.poke('ms_timer', 160); g.poke('ms', 4); g.poke('hl_fin', 1);
  let bursts = 0, prev = 0;
  for (let n = 0; n < 158; n++) {
    g.run(1);
    let st = 0; for (let i = 0; i < 64; i++) if (g.peek('oam_buf', i * 4) < 0xEF && g.peek('oam_buf', i * 4 + 1) === 3) st++;
    if (st >= 9 && prev < 9) bursts++;
    prev = st;
  }
  check(bursts === 3, `3 feux d'artifice pendant la fête (${bursts})`);
  // double à 4 joueurs (cas le plus chargé) : aucune trame perdue pendant la fête
  const d = boot(); startWith(d, { MODE: MODE.P2, TYPE: 1, FMT: 3 }); allCpu(d);
  runUntil(d, () => d.peek('ms') === 0, 200);
  d.poke('sc_winner', 0); d.poke('ms', 4); d.poke('hl_fin', 1); d.poke('ms_timer', 250); d.run(120);
  check(250 - d.peek('ms_timer') >= 118, `fête en double : ${250 - d.peek('ms_timer')} trames logiques sur 120 (au plus 1 perdue, invisible)`);
  // le CPU bat le joueur humain : pas de fête
  const f = boot(); startWith(f, { MODE: MODE.P1 }); f.run(60);
  f.poke('sc_winner', 1); f.poke('ms_timer', 160); f.poke('ms', 4); f.poke('hl_fin', 1); f.run(10);
  check(!oamTiles(f).has(confetti), 'défaite contre le CPU : pas de confettis');
}
}
if (sec('Balle : couleur, ombre, rebond, effet, filet')) {
console.log('Balle : couleur, ombre, rebond, effet, filet');
{
  const ballSpr = (e) => { const r = []; for (let i = 0; i < 64; i++) { const y = e.peek('oam_buf', i * 4); if (y < 0xEF) r.push({ t: e.peek('oam_buf', i * 4 + 1), a: e.peek('oam_buf', i * 4 + 2) & 3, x: e.peek('oam_buf', i * 4 + 3), y: y + 1 }); } return r; };
  const setBall = (e, x, y, z, vz, vy, spin) => {
    const s16 = (n, v) => { e.poke(n, v & 255); e.poke(n, (v >> 8) & 255, 1); };
    e.poke('ms', 2); e.poke('b_live', 0); e.poke('b_vis', 1); e.poke('bounces', 1); e.poke('bgrav', 0); e.poke('bspin', spin);
    s16('bx', x * 64); s16('by', y * 64); s16('bz', z * 64); s16('bvx', 0); s16('bvy', vy); s16('bvz', vz);
  };
  // couleur selon le court : jaune de balle de tennis, vert-jaune sur le sable
  const cols = [];
  for (const surf of [0, 1, 2, 3, 4, 5]) { const e = boot(); startWith(e, { SURF: surf, ENV: 0, FMT: 3 }); cols.push(e.peek('pal_buf', 16 + 13)); }
  const m = boot(); startWith(m, { ENV: 4, FMT: 3 }); cols.push(m.peek('pal_buf', 16 + 13));
  check(cols.join() === [0x28, 0x28, 0x28, 0x28, 0x2A, 0x28, 0x28].join(), `couleur de la balle par court : ${cols.map((c) => c.toString(16))}`);
  // ombre de plus en plus petite avec la hauteur ; balle sur la palette des effets
  const e = boot(); startWith(e, { SURF: 2, FMT: 3 });
  runUntil(e, () => e.peek('ms') === 0, 300); e.run(10);
  const base = e.peek('ball_base');
  const sh = []; let pal3 = true;
  for (const z of [4, 20, 45]) { setBall(e, 150, 190, z, 0, 0, 0); e.run(3); const sp = ballSpr(e);
    const b = sp.find((q) => q.a === 3); if (!b || b.a !== 3) pal3 = false;
    sh.push(sp.some((q) => q.t === 2 && q.a === 2) ? 'G' : sp.some((q) => q.t === base + 15) ? 'M' : sp.some((q) => q.t === base + 16) ? 'P' : '?'); }
  check(sh.join('') === 'GMP' && pal3, `ombre qui rétrécit quand la balle monte (${sh.join(' ')}), balle sur la palette des effets`);
  // 3 tailles : 4, 5 et 6 px (grossit en douceur ; 3.73 : un cran plus petite en l'air, 4 px jusqu'à 20 de haut, plus de balle de 7 px)
  const sz = [];
  for (const z of [4, 15, 25, 45]) { setBall(e, 150, 190, z, 0, 0, 0); e.run(3); const b = ballSpr(e).find((q) => q.a === 3);
    const t = b ? b.t - base : -1; sz.push(t < 4 ? 4 : t < 8 ? 5 : t >= 17 && t < 21 ? 6 : t < 12 ? 7 : 0); }
  check(sz.join() === '4,4,5,6', `balle de ${sz.join(', ')} px selon la hauteur (4, 15, 25, 45 px)`);
  // rebond : balle écrasée
  setBall(e, 150, 190, 8, -40, 0, 0); e.poke('bgrav', 4);
  let sq = 0; for (let f = 0; f < 20; f++) { e.run(1); if (ballSpr(e).some((q) => q.t === base + 12)) sq++; }
  check(sq >= 2 && sq <= 4, `balle écrasée au rebond (${sq} trames)`);
  // effet : la couture tourne avec le lifté, pas avec la balle à plat
  const turn = (spin) => { setBall(e, 150, 190, 25, 0, -64, spin);   /* (3.73 : 25, balle de 5 px) */ const seen = new Set();
    for (let f = 0; f < 16; f++) { e.run(1); for (const q of ballSpr(e)) if (q.t >= base + 4 && q.t < base + 8) seen.add(q.t); } return seen.size; };
  const top = turn(1), flat = turn(0);
  check(top === 4 && flat === 1, `couture qui tourne selon l'effet (lifté : ${top} positions, à plat : ${flat})`);
  // camp du haut, à hauteur du filet : balle vue à travers les mailles ; dans le camp du bas : devant
  setBall(e, 140, 129, 2, 0, 0, 0); e.run(3); const behind = ballSpr(e).some((q) => q.t === base + 13);
  setBall(e, 140, 136, 4, 0, 0, 0); e.run(3); const front = ballSpr(e).some((q) => q.t >= base && q.t < base + 4);
  check(behind && front, 'balle derrière le filet vue à travers les mailles (camp du haut), devant dans le camp du bas');
}
}
if (sec('Animation des joueurs')) {
console.log('Animation des joueurs');
{
  // tuiles : réserve commune (rangées partagées), versions normale et au naturel de même taille
  const e = boot();
  const pb = e.addr('people_bytes') - 0x8000, nb = e.nes.rom.rom[29][pb] | (e.nes.rom.rom[29][pb + 1] << 8);   /* (3.75 : en banque 29, lue par palbank.c) */
  let okm = true;
  // (version 2.43 : rangées des célébrations et du revers dans la zone partagée, swap_base)
  const rb3 = (sym, off = 0) => e.nes.rom.rom[3][e.addr(sym) - 0x8000 + off];
  const sb = rb3('swap_base'), nz = Math.max(rb3('swap_ntile', 0), rb3('swap_ntile', 1), rb3('swap_ntile', 2));
  const dt = e.nes.rom.rom[2][e.addr('dive_tl') - 0x8000];   /* (3.75) jeux A et B du plongeon, chargés pendant l'échange (divet.s ; 4.00 : banque 2) */
  const in1 = (t) => (t >= 0x10 && t < 0x10 + nb / 16) || (t >= sb && t < sb + nz) || (t >= dt && t < dt + 12);
  // (3.22) person_map / prof_map donnent des rangées ; row_l / row_r, leurs tuiles (une par une)
  const inPool = (r) => in1(e.peek('row_l', r)) && in1(e.peek('row_r', r));
  const NP = 40;   /* (3.25 : « Allez ! », main sur la tête, glissade vers la droite) */
  for (const mp of ['person_map_m', 'person_map_f']) for (let i = 0; i < 2 * NP * 3; i++) { if (!inPool(e.peek(mp, i))) okm = false; }
  for (let i = 0; i < 30; i++) { if (!inPool(e.peek('prof_map', i))) okm = false; }
  check(okm && nb % 16 === 0, `poses dans la réserve de tuiles des joueurs (${nb / 16} tuiles permanentes et ${nz} partagées pour ${NP} poses x 4 vues + 5 images de profil, rangées vers tuiles)`);
  // match CPU : poses jouées, ordre du service, split-step, rebond d'attente
  startWith(e, { FMT: 3 }); allCpu(e);
  const poses = new Set(), seq = [[], []];
  let split = 0, bob = [new Set(), new Set()];
  const headY = (p) => {
    const px = e.peekS16('plx', p * 2) >> 6, py = e.peekS16('ply', p * 2) >> 6;
    let m = 999;
    for (let i = 0; i < 64; i++) {
      const y = e.peek('oam_buf', i * 4), x = e.peek('oam_buf', i * 4 + 3);
      if (y < 0xEF && x >= px - 9 && x <= px + 1 && y + 1 > py - 30 && y + 1 < py) m = Math.min(m, y + 1);
    }
    return m === 999 ? null : m - py;
  };
  let last = [-1, -1], still = [0, 0], prev = [0, 0];
  // (jusqu'à 6 min si aucune volée ni amortie : depuis la 2.61, le CPU ne joue l'amortie que de l'intérieur du court)
  for (let f = 0; f < 60 * 60 * 3 || (f < 60 * 60 * 10 && !poses.has(13) && !poses.has(14)); f++) {
    /* (2.74) volée et amortie sont rares (selon le hasard du match) : après
       3 minutes sans elles, le joueur 0 monte au filet */
    if (f > 60 * 30 && e.peek('ms') === 2 && !poses.has(13) && !poses.has(14)) { e.poke('ai_net', 1, 0); e.poke('ai_net', 1, 1); }   /* (2.93 : dès 30 s, le match de 4 jeux pouvait finir avant ; 3.46 : les deux joueurs, selon le match tiré, un seul ne suffisait pas) */
    e.run(1);
    for (let p = 0; p < 2; p++) {
      const pc0 = e.peek('pose_cache', p), k = pc0 & 0x80 ? pc0 & 15 : pc0 & 63;   /* (3.21 : pendant un saut, pose sur 4 bits) */
      poses.add(k);
      if (k !== last[p]) { seq[p].push(k); last[p] = k; }
      const j = e.peek('pl_jump', p);
      if (j === 6 && (k === 0 || k === 6) && e.peek('ms') === 2) split++;
      const pos = e.peekS16('plx', p * 2) * 65536 + e.peekS16('ply', p * 2);
      still[p] = pos === prev[p] ? still[p] + 1 : 0; prev[p] = pos;
      if (still[p] > 2 && k === 0 && j === 0 && e.peek('ms') === 3 && e.peek('ms_timer') > 62) { const h = headY(p); if (h !== null) bob[p].add(h); }
    }
  }
  const has = (a, b) => a.join(',').includes(b);
  check((poses.has(8) || poses.has(22)) && poses.has(23) && poses.has(24) && poses.has(10), `revers à deux mains (préparation, impact, fin) et impact du service joués (${[...poses].sort((a, b) => a - b)})`);
  check([11, 12, 15, 19, 20].every((k) => poses.has(k)) && [14, 13].some((k) => poses.has(k)), `préparation, impact, volée ou amortie, rebonds avant le service, course en 4 temps (manque : ${[11, 12, 15, 19, 20, 13, 14].filter((k) => !poses.has(k))})`);
  check([16, 17, 18, 37, 38].filter((k) => poses.has(k)).length >= 2 && poses.has(7),   /* (3.37 : avec les poses de la 3.25, « Allez ! » 37 et main sur la tête 38) */ `après le point : joie, déception, colère ou fatigue (${[6, 7, 16, 17, 18, 37, 38].filter((k) => poses.has(k))})`);
  check(['5,10,4', '5,10,26'].some((q) => has(seq[0], q) || has(seq[1], q)), 'service en 3 temps : lancer, impact bras tendu, accompagnement');
  check(split > 3, `split-step quand l'adversaire frappe (${split})`);
  const okb = [0, 1].some((p) => { const v = [...bob[p]]; return v.length <= 3 && v.some((a) => v.includes(a + 1)) && v.filter((a) => !v.includes(a + 1) && !v.includes(a - 1)).length <= 1; });   /* (3.37 : une hauteur isolée tolérée, autre pose saisie au changement) */
  check(okb, `rebond d'attente de 1 px (${[...bob[0]]} / ${[...bob[1]]})`);
  // course en 4 temps : deux foulées, chacune basse puis relevée d'1 px
  const r = boot(); startWith(r, { FMT: 3 });
  runUntil(r, () => r.peek('ms') === 0, 300);
  r.poke('ms', 2); r.poke('b_live', 1); r.poke('b_vis', 0); r.poke('hitter', 0);
  const hs = new Set(), rp = new Set();
  r.down('RIGHT');
  for (let f = 0; f < 32; f++) { r.run(1); rp.add(r.peek('pose_cache', 0) & 31);
    const px = r.peekS16('plx', 0) >> 6, py = r.peekS16('ply', 0) >> 6;
    let m = 999; for (let i = 0; i < 64; i++) { const y = r.peek('oam_buf', i * 4), x = r.peek('oam_buf', i * 4 + 3);
      if (y < 0xEF && x >= px - 9 && x <= px + 1 && y + 1 > py - 30 && y + 1 < py) m = Math.min(m, y + 1); }
    if (m !== 999) hs.add(m - py); }
  r.up('RIGHT');
  check(rp.has(1) && rp.has(2) && rp.has(19) && rp.has(20) && hs.size === 2, `course en 4 images (${[...rp].sort((a, b) => a - b)}) et 2 hauteurs (${[...hs]})`);
}
{
  // service : la balle rebondit à côté du serveur ; le receveur fléchit les genoux
  const e = boot(); startWith(e, { FMT: 3 }); runUntil(e, () => e.peek('ms') === 0, 300);
  const srv = e.peek('sc_server'), base = e.peek('ball_base');
  const hs = new Set(); let crouch = 0;
  for (let f = 0; f < 64; f++) { e.run(1);
    for (let i = 0; i < 64; i++) { const y = e.peek('oam_buf', i * 4), t = e.peek('oam_buf', i * 4 + 1); if (y < 0xEF && t === base && (e.peek('oam_buf', i * 4 + 2) & 3) === 3) hs.add(y); }
    if (e.peek('pose_now', srv ^ 1) === (6 | 128)) crouch++; }   /* (3.21 : DOWN = 128) */
  check(e.peek('pose_now', srv) === 15 && hs.size >= 6 && crouch > 10, `avant le service : balle qui rebondit (${hs.size} hauteurs), receveur genoux fléchis`);
  // ralenti : la pose est gardée sur 6 bits (3.21 ; avant : 5)
  e.poke('pose_cache', 21, 0); e.poke('flip_cache', 1, 0);
  const rb = e.addr('rp_buf'), h = e.peek('rp_head'); e.nes.cpu.mem[0x4000]; 
  e.poke('ms', 2); e.run(2);
  let found = false; for (let i = 0; i < 160 * 16; i += 16) if ((e.nes.cpu.mem[rb + i + 6] & 63) <= 21) found = true;
  check(found, 'ralentis : poses sur 6 bits');
}
}
if (sec('IA : tactique selon le score')) {
console.log('IA : tactique selon le score');
{
  // mené de 3 jeux : le CPU prend des risques ; devant : il joue placé ;
  // balle de break contre lui au service : première balle assurée
  const e = boot(); startWith(e, { FMT: 0 }); allCpu(e);
  runUntil(e, () => e.peek('ms') === 2, 600);
  e.poke('sc_games', 1, 0); e.poke('sc_games', 4, 1);
  runUntil(e, () => e.peek('ms') === 3, 3000); runUntil(e, () => e.peek('ms') === 0, 1500);   /* (ralenti mis en valeur : plus long, 2.67) */
  const g0 = e.peek('sc_games', 0), g1 = e.peek('sc_games', 1);
  const pw = (t) => { const v = e.peek('tac_pow', t); return v > 127 ? v - 256 : v; };
  const mg = (t) => { const v = e.peek('tac_margin', t); return v > 127 ? v - 256 : v; };
  const trailing = g1 - g0 >= 2;
  check(trailing && pw(0) >= 5 && mg(0) < 0 && e.peek('tac_net', 0) >= 50 && mg(1) >= 3 && e.peek('tac_err', 1) === 0x10,
    `mené ${g0}-${g1} : le CPU attaque (force +${pw(0)}, marge ${mg(0)}, filet ${e.peek('tac_net', 0)}) ; le meneur joue placé (marge +${mg(1)})`);
  // balle de break contre le serveur
  const srv = e.peek('sc_server');
  e.poke('sc_points', 3, srv ^ 1); e.poke('sc_points', 1, srv); e.poke('sc_games', 2, 0); e.poke('sc_games', 2, 1);
  runUntil(e, () => e.peek('ms') === 2, 600); runUntil(e, () => e.peek('ms') === 3, 3000); runUntil(e, () => e.peek('ms') === 0, 1500);   /* (bandeau du score et ralenti : plus de 400 trames) */
  const s2 = e.peek('sc_server'), bp = e.peek('sc_points', s2 ^ 1) >= 3 && e.peek('sc_points', s2 ^ 1) > e.peek('sc_points', s2);
  check(!bp || e.peek('tac_safe', s2) === 1, `balle de break contre le serveur : première balle assurée (${bp ? 'balle de break' : 'situation passée'})`);
}
}
if (sec('Son sur console réelle : balayage des carrés')) {
console.log('Son sur console réelle : balayage des carrés');
{
  // Sur la vraie NES, l'unité de balayage d'un canal carré coupe la note si
  // sa période cible (période + période >> décalage, sens montant) dépasse
  // $7FF, même désactivée. jsnes ne le fait pas : on le vérifie ici sur toutes
  // les notes jouées (générique passé, menus, match, fête et feux d'artifice).
  const watch = (e) => { const mm = e.nes.mmap, w = mm.write.bind(mm), reg = {}, bad = [];
    mm.write = (a, v) => { if (a >= 0x4000 && a <= 0x4007) { reg[a] = v;
        if (a === 0x4003 || a === 0x4007) { const b = a - 3, per = reg[b + 2] | ((v & 7) << 8), sw = reg[b + 1] ?? 0;
          const tgt = (sw & 8) ? 0 : per + (per >> (sw & 7));
          if (per >= 8 && tgt > 0x7FF) bad.push(per); } }
      return w(a, v); };
    return bad; };
  const e = new Emu(rom); const bad = watch(e);
  e.run(1200); e.tap('START', 1, 1, 0); e.run(65);   // (séquence d'ouverture : 1200 trames de sa musique)
  toMenu(e); e.tap('START'); e.run(30); e.tap('A');
  runUntil(e, () => app(e) === AS.MATCH, 300); allCpu(e); e.run(1500);
  e.poke('sc_winner', 0); e.poke('ms_timer', 160); e.poke('ms', 4); e.poke('hl_fin', 1); e.run(170);   // feux d'artifice
  check(bad.length === 0, `aucune note coupée par l'unité de balayage sur console réelle${bad.length ? ' (périodes ' + [...new Set(bad)].join(', ') + ')' : ''}`);
}
}
if (sec('Vue en perspective (option VUE)')) {
console.log('Vue en perspective (option VUE)');
{
  // ralentissements (2.66) : double en perspective, 4 joueurs de l'ordinateur ;
  // une trame est en retard si le programme n'attend pas déjà la suivante
  // (1 056 sur 15 000 mesurées en 2.66, 2 942 en 2.63)
  const g = boot(); toMenu(g); setOpts(g, { MODE: 1, TYPE: 1, VIEW: 1, FMT: 3, REPLAY: 0 }); g.tap('START');   /* (sans ralentis : le jeu seul) */
  runUntil(g, () => scr(g) === SS.PRESENT, 120); g.run(40); g.tap('A');
  runUntil(g, () => app(g) === AS.MATCH, 300); allCpu(g);
  // (2.76) depuis le rattrapage (main.c : une trame perdue est rattrapée par
  // une trame logique sans dessin), ce qui compte est la vitesse du jeu :
  // trames logiques (match_tick) par trame affichée pendant les échanges
  const wf = g.addr('wait_frame'), mt = g.addr('match_tick'), cb = g.addr('cur_bank');
  let late = 0, n = 0, ticks = 0, rf = 0, rt = 0;
  const cpu = g.nes.cpu, emu0 = cpu.emulate.bind(cpu);
  cpu.emulate = function () { if (cpu.REG_PC + 1 === mt && cpu.mem[cb] === 0) ticks++; return emu0(); };
  for (let f = 0; f < 3000 && app(g) === AS.MATCH; f++) {
    const t0 = ticks; g.run(1); n++;
    const pc = g.nes.cpu.REG_PC + 1; if (pc < wf || pc > wf + 16) late++;
    if (g.peek('ms') === 2) { rf++; rt += ticks - t0; }
  }
  cpu.emulate = emu0;
  check(n === 3000 && g.peek('npl') === 4 && g.peek('persp') === 1 && rf > 300 && rt * 100 >= rf * 97,
    `double en perspective : vitesse du jeu ${(rt / rf).toFixed(3)} (${rt} trames logiques pour ${rf} trames d'échange, 0,97 au moins ; ${late} trames rattrapées sur ${n})`);
}
{
  // lignes fines (2.64) : les tuiles des lignes prennent la place des panneaux et
  // du public de la vue à plat absents du court ; le jeu ne doit jamais les
  // réécrire (regard du public, ola, panneaux) pendant le match
  let bad = [];
  for (const env of [0, 1, 2, 5, 6]) {
    const g = boot(); toMenu(g); setOpts(g, { VIEW: 1, ENV: env, FMT: 3 }); g.tap('START');
    runUntil(g, () => scr(g) === SS.PRESENT, 120); g.run(40); g.tap('A');
    runUntil(g, () => app(g) === AS.MATCH, 300); allCpu(g); g.run(20);
    for (let k = 0; k < 6; k++) { g.poke('crowd_timer', 60); g.run(150); }
    runUntil(g, () => !g.peek('net_shake'), 60);   /* (filet au repos : en tremblant, ses tuiles sont secouées, 2.68) */
    // tuiles attendues : données de la ROM (banque 11, compressées pour tz_unpack)
    const v = env === 6 ? 1 : env, rb = (b, sym, off) => g.nes.rom.rom[b][g.addr(sym) - 0x8000 + off];
    const nt = rb(3, 'persp_ntile', env), vm = g.nes.ppu.vramMem, ps = rb(11, 'persp_ps' + v, 0);
    let p = 0, n = 0;
    for (let i = 0; i < nt; i++) {
      const slot = rb(11, 'persp_slot' + v, i), m = rb(11, 'persp_chr' + v, p) | (rb(11, 'persp_chr' + v, p + 1) << 8);
      p += 2; let prev = 0, ok = true;
      for (let j = 0; j < 16; j++) {
        if (!((m >> j) & 1)) prev = rb(11, 'persp_chr' + v, p++);
        if (vm[slot * 16 + j] !== prev) ok = false;
      }
      if (!ok && !(ps && slot >= ps && slot < ps + 24)) n++;     /* (petits spectateurs : animés, regard vers le haut) */
    }
    if (n || app(g) !== AS.MATCH || !g.peek('persp')) bad.push(env + ':' + n + '/' + nt + (g.peek('persp') ? '' : ' (pas en perspective)'));
  }
  check(bad.length === 0, `perspective, 5 lieux : tuiles du court jamais réécrites pendant le match (ola, public, panneaux) ${bad.join(' ')}`);
}
{
  // menu : ligne VUE, à plat par défaut
  const m = boot(); toMenu(m); openOpts(m);
  const r = rowOf(m, 24);
  check(r > 0 && m.text(3, menuY(m, r), 3) === 'VUE' && m.text(16, menuY(m, r), 6) === 'A PLAT', 'menu : ligne VUE (à plat par défaut)');
  m.poke('cursor', r); m.tap('RIGHT'); m.run(5);
  check(m.peek('opt_val', 24) === 1 && m.text(16, menuY(m, r), 11) === 'PERSPECTIVE', 'menu : VUE PERSPECTIVE');
  // match en perspective : court déformé, tuiles chargées, projection
  const e = boot(); startWith(e, { FMT: 3, ENV: 0 }); e.poke('opt_val', 1, 24);
  const f = boot(); toMenu(f); f.poke('opt_val', 1, 24); f.poke('opt_val', 3, O.FMT); f.tap('START'); f.run(30); f.tap('A');
  runUntil(f, () => app(f) === AS.MATCH, 300); f.run(30);
  const nt = (g, x, y) => g.nes.ppu.vramMem[0x2000 + y * 32 + x];
  const flat = boot(); startWith(flat, { FMT: 3, ENV: 0 }); flat.run(30);
  let diff = 0; for (let y = 4; y < 30; y++) for (let x = 4; x < 28; x++) if (nt(f, x, y) !== nt(flat, x, y)) diff++;
  check(f.peek('persp') === 1 && flat.peek('persp') === 0 && diff > 100,
    `court en perspective (${diff} tuiles du court changées) ; vue à plat inchangée`);
  // tribunes en perspective (3.77, stade) : public fabriqué par le jeu
  // (stcrowd.s), groupes (taille, décalage) en st_map + 140 : nombre, puis
  // taille, décalage, 4 places ; pose affichée de chaque groupe en st_map + 78
  // (0 regard vers le bas, 1 vers le haut, 2 bras levés) ; 5 tailles, plus
  // petites vers le fond ; tribunes avancées ; ola jusqu'aux colonnes ajoutées
  const sm = f.addr('st_map'), mem = f.nes.cpu.mem, ng = mem[sm + 140];
  const tierOf = {};
  for (let g = 0; g < ng; g++) for (let r = 0; r < 4; r++) { const k = mem[sm + 141 + g * 6 + 2 + r]; if (k) tierOf[k] = mem[sm + 141 + g * 6]; }
  const sizes = [0, 0, 0, 0, 0]; let wide = 0, order = true;
  for (let y = 4; y < 30; y++) for (let x = 0; x < 32; x++) { const k = tierOf[nt(f, x, y)]; if (k !== undefined) sizes[k]++; }
  for (let y = 5; y < 30; y++) { const a = tierOf[nt(f, 0, y)], b = tierOf[nt(f, 0, y - 1)]; if (a !== undefined && b !== undefined && a < b) order = false; }
  for (let y = 4; y < 8; y++) for (const x of [4, 27]) if (nt(f, x, y) !== nt(flat, x, y)) wide++;
  const posed = (v) => { let n = 0; for (let g = 0; g < ng; g++) if (mem[sm + 78 + g] === v) n++; return n; };
  f.poke('crowd_timer', 60); f.run(40);
  const cheer = posed(2);
  runUntil(f, () => posed(2) === 0, 400);
  const rest = posed(2);
  check(ng >= 20 && sizes.every((n) => n > 10) && order && wide === 8 && cheer > 3 && rest === 0,
    `tribunes en perspective : spectateurs de 5 tailles, plus petits vers le fond (${sizes.join(', ')}), tribunes avancées, ola (${cheer} groupes debout) puis rétablie`);
  // projection : un joueur placé au fond, près du couloir, apparaît plus près du centre qu'à plat
  const s16 = (g, n, v, o = 0) => { g.poke(n, v & 255, o); g.poke(n, (v >> 8) & 255, o + 1); };
  for (const g of [f, flat]) { g.poke('ms', 2); g.poke('b_live', 0); g.poke('b_vis', 0); s16(g, 'plx', 70 * 64, 2); s16(g, 'ply', 50 * 64, 2); g.run(3); }
  const xOf = (g) => { let best = 999; for (let i = 0; i < 64; i++) { const y = g.peek('oam_buf', i * 4), t = g.peek('oam_buf', i * 4 + 1);
    if (y < 0xEF && y < 60 && (g.peek('oam_buf', i * 4 + 2) & 3) === 1) best = Math.min(best, g.peek('oam_buf', i * 4 + 3)); } return best; };
  const xp = xOf(f), xf = xOf(flat);
  check(xp > xf + 5, `projection : joueur du fond plus près du centre en perspective (x ${xp} contre ${xf} à plat)`);
  // retour aux menus : motifs d'origine rétablis, projection coupée
  f.tap('START'); f.run(5); f.tap('DOWN'); f.tap('A'); runUntil(f, () => app(f) === AS.SCREENS, 200); f.run(40);   /* (3.94e : QUITTER sous JOUER) */
  f.text(0, 0, 1); const mbt = f.peek('mb_on') ? f._mbSlots : new Set();   // (2.96 : tuiles de la balle de fond des réglages)
  const rom2 = f.nes.rom.rom[2]; let d2 = 0; for (let i = 0; i < 4096; i++) if (f.nes.ppu.vramMem[i] !== rom2[i] && !(i >= 0x600 && i < 0xCE0) && !mbt.has(i >> 4)) d2++;   // ($60-$CD : tuiles des menus)
  check(f.peek('persp') === 0 && d2 === 0, `hors du match : tuiles de décor d'origine rétablies (${d2} octet(s) différent(s)), projection coupée`);
  // match complet en perspective (double, château)
  const d = boot(); toMenu(d); setOpts(d, { MODE: MODE.P2, TYPE: 1, ENV: 5, FMT: 3 }); d.poke('opt_val', 1, 24); d.tap('START'); d.run(30); d.tap('A');
  runUntil(d, () => app(d) === AS.MATCH, 300); allCpu(d);
  const done = runUntil(d, () => app(d) === AS.SCREENS, 60 * 60 * 25); d.run(30);
  check(done && d.peek('persp') === 0, 'match complet en perspective (double, château), projection coupée ensuite');
}
}
if (sec('Plongeon')) {
console.log('Plongeon');
{
  // Le plongeon part AVANT la frappe ; il se décide au lâcher du bouton :
  // joueur bien placé, frappe normale ; balle trop loin sur le côté,
  // plongeon, et la frappe part en vol (lob de sauvetage). Joueur humain
  // (bas) : la balle de l'ordinateur arrive à OFF px sur sa gauche ; il
  // appuie sur A puis le lâche à N trames de l'arrivée (direction : facultative).
  const humanDive = (view, OFF, N, dir, trials = 3) => {
    const e = boot(); toMenu(e); e.poke('opt_val', view, 24); setOpts(e, { FMT: 3, SURF: 1, REPLAY: 0 }); e.tap('START'); e.run(10); e.tap('A');   /* (3.23 : sans ralentis : le zoom entre deux essais décalait le hasard des suivants) */
    runUntil(e, () => app(e) === AS.MATCH, 300);
    const out = [];
    for (let trial = 0; trial < trials; trial++) {
      let ok = false;
      for (let f = 0; f < 3000 && !ok; f++) {
        if (e.peek('ms') === 0 && e.peek('sc_server') === 0) { e.tap('A'); e.run(20); e.tap('A'); }
        e.run(1);
        ok = e.peek('ms') === 2 && e.peek('hitter') === 1 && e.peek('b_live') === 1 && e.peekS16('by') / 64 < 150 && e.peekS16('bvy') > 0;
      }
      if (!ok) continue;
      const pred = () => { let x = e.peekS16('bx'), y = e.peekS16('by'); const vx = e.peekS16('bvx'), vy = e.peekS16('bvy'), py = e.peekS16('ply', 0);
        for (let n = 0; n < 60; n++) { const d = y - py; if (d > -14 * 64 && d < 9 * 64) return { n, x: x / 64 }; x += vx; y += vy; } return null; };
      let placed = false, pressed = false, r = { dove: false, hit: false, hitAt: 0, before: false, shot: -1, kneel: false, still: true, startX: 0, rel: -1, perf: false, bnc: 0 };
      const sp0 = e.peek('st_perf', 0);
      const rh0 = e.peek('rally_hits');
      for (let f = 0; f < 150; f++) {
        const p = pred();
        if (p && !placed) { const v = (Math.round(p.x) - OFF) * 64; e.poke('plx', v & 255, 0); e.poke('plx', (v >> 8) & 255, 1); placed = true; }
        if (p && placed && !pressed && p.n <= N) { e.releaseAll(); e.down('A'); if (dir) e.down('RIGHT'); pressed = true; }
        else if (pressed) {
          // distance réelle de la balle au lâcher (la joueuse peut être
          // arrêtée par le bord du court et se retrouver plus près)
          if (r.rel < 0) { const q = pred(); r.rel = q ? Math.round(Math.abs(q.x - e.peekS16('plx', 0) / 64)) : 0; }
          e.releaseAll();
        }
        e.run(1);
        const t = e.peek('dive_t', 0);
        if (t > 0 && !r.dove) { r.dove = true; r.before = e.peek('rally_hits') === rh0; r.bnc = e.peek('bounces'); }
        if (t > 0 && e.peek('st_perf', 0) !== sp0) r.perf = true;   /* (3.72) frappe parfaite en plongeon */
        if (r.dove && t === 33) r.startX = e.peekS16('plx', 0);
        if (r.dove && t < 33 && t >= 8 && e.peekS16('plx', 0) !== r.startX) r.still = false;
        if ((e.peek('pose_now', 0) & 31) === 27) r.kneel = true;
        if (!r.hit && e.peek('rally_hits') !== rh0 && e.peek('hitter') === 0) { r.hit = true; r.hitAt = t; r.shot = e.peek('last_shot'); }
        if (r.dove && t === 0) break;
        if (!r.dove && (r.hit || e.peek('ms') !== 2)) break;
      }
      e.releaseAll();
      out.push(r);
      for (let f = 0; f < 400 && e.peek('ms') === 2; f++) e.run(1);
      for (let f = 0; f < 300 && e.peek('ms') !== 0; f++) e.run(1);
    }
    return out;
  };
  for (const view of [0, 1]) {
    const v = view ? 'perspective' : 'à plat';
    const a = humanDive(view, 34, 7, 0, 5);
    // (au moins 2 essais sur 5 : selon la trajectoire, un lâcher fixe à 7 trames peut rater, comme pour un joueur)
    const okDive = (r) => r.dove && r.before && r.hit && r.hitAt >= 30 && r.shot === 2;
    check(a.filter(okDive).length >= 2 && a.every(r => !r.hit || okDive(r) || !r.dove),   /* (3.02 : une balle venue plus près se frappe sans plonger) */
      `${v} : balle à 34 px, bouton lâché : plongeon avant la frappe, balle touchée en vol (lob) [${a.map(r => r.hit ? 't=' + r.hitAt : 'raté').join(', ')}]`);
    check(a.filter(r => r.dove).every(r => r.kneel && r.still), `${v} : au sol puis un genou à terre, immobile jusqu'au relevé`);
    if (view) continue;
    const b = humanDive(view, 12, 7, 0);
    check(b.length >= 2 && b.every(r => !r.dove) && b.filter(r => r.hit && r.shot !== 2).length >= 2, `joueur bien placé (balle à 12 px) : pas de plongeon, frappe normale (${b.map(r => (r.dove ? 'plongeon' : 'debout') + '/' + (r.hit ? 'frappe ' + r.shot : 'ratée')).join(', ')})`);
    const c = humanDive(view, 48, 7, 1, 10).filter(r => r.rel >= 46);   /* (3.42 : 10 essais : selon le match tiré, peu tombaient à 46 px ou plus) */
    check(c.length >= 2 && c.filter(r => r.hit).length * 4 <= c.length, `balle à 46 px ou plus au lâcher : hors de portée, même en plongeant, 3 fois sur 4 au moins (3.46 : la balle peut se rapprocher pendant le plongeon, qui l'atteint alors) (${c.length} essai(s) : ${c.map(r => r.rel + ' px' + (r.hit ? ' touchée' : '')).join(', ')})`);
  }
  // ordinateur contre ordinateur : il plonge, touche la balle, jamais sur une balle qui sort
  let dives = 0, touched = 0, outDive = 0, perfDive = 0;
  for (const surf of [0, 1, 5]) {
  const e = boot(); startWith(e, { FMT: 3, SURF: surf }); allCpu(e);
  for (let i = 0; i < 4; i++) e.poke('cfg', 2, CFG.LEVEL + i);
  let prev = [0, 0], rh = 0, cur = -1;
  for (let f = 0; f < 30000 && app(e) === AS.MATCH; f++) {
    const sp = [e.peek('st_perf', 0), e.peek('st_perf', 1)];
    e.run(1);
    for (let p = 0; p < 2; p++) {
      const t = e.peek('dive_t', p);
      if (t > 0 && e.peek('st_perf', p) !== sp[p]) perfDive++;   /* (3.72) frappe parfaite en plongeon */
      if (t > prev[p]) {
        dives++; cur = p; rh = e.peek('rally_hits');
        const lx = e.peekS16('land_x'), ly = e.peekS16('land_y');
        if (e.peek('bounces') === 0 && e.peek('ms') === 2 && (lx < 72 || lx > 184 || ly < 45 || ly > 219)) outDive++;   /* (limites des règles, 2.76 : ligne et rayon de la balle compris) */
      }
      if (p === cur && t >= 30 && e.peek('rally_hits') !== rh && e.peek('hitter') === (p & 1)) { touched++; cur = -1; }
      prev[p] = t;
    }
  }
  }
  check(perfDive === 0, `ordinateur : aucune frappe parfaite en plongeon (${perfDive} ; 3.72)`);
  check(dives >= 5 && touched * 5 >= dives * 3 && outDive === 0,   /* (3.42 : 60 % au moins ; de 62 à 80 % selon les matchs tirés, sur une vingtaine de plongeons) */ `ordinateur : ${dives} plongeons, ${touched} balles touchées, ${outDive} sur une balle qui sort`);
}
{
  // (3.75) plongeon en 4 étapes : envol (39-37), vol (36-34), réception au
  // sol (33-18), appui sur la main (17-13) ; chaque étape est chargée dans
  // le jeu de tuiles qui n'est pas affiché (A de dos, B de face) avant
  // d'être montrée : à chaque image, la pose 21 montre une étape complète
  const e = boot(); toMenu(e); e.poke('opt_val', 1, 24); setOpts(e, { FMT: 3, SURF: 1, REPLAY: 0 }); e.tap('START'); e.run(10); e.tap('A');
  runUntil(e, () => app(e) === AS.MATCH, 300);
  let ok = false;
  for (let f = 0; f < 3000 && !ok; f++) {
    if (e.peek('ms') === 0 && e.peek('sc_server') === 0) { e.tap('A'); e.run(20); e.tap('A'); }
    e.run(1);
    ok = e.peek('ms') === 2 && e.peek('b_live') === 1 && e.peek('rally_hits') >= 1;
  }
  const base = fs.readFileSync(rom)[16 + 2 * 0x4000 + e.addr('dive_tl') - 0x8000];
  e.poke('dive_t', 42, 0);
  const seen = {}; let bad = 0, kneel = false;
  for (let f = 0; f < 45; f++) {
    e.run(1);
    const t = e.peek('dive_t', 0);
    if (t >= 10 && t <= 12 && (e.peek('pose_now', 0) & 63) === 27) kneel = true;
    if (t < 13 || t > 39) continue;
    const b = e.peek('view_x', 0) ^ (e.peek('sc_swap') & 1), v = e.nes.ppu.vramMem;
    let h = '';
    for (let k = 0; k < 96; k++) h += v[0x1000 + (base + b * 6) * 16 + k].toString(16);
    const st = t >= 37 ? 'envol' : t >= 34 ? 'vol' : t >= 18 ? 'réception' : 'appui';
    (seen[st] ??= new Set()).add(h);
    if ((e.peek('pose_now', 0) & 63) !== 21 || /^0+$/.test(h)) bad++;
  }
  const st = Object.keys(seen), dist = new Set(st.map(k => [...seen[k]][0]));
  check(ok && st.length === 4 && st.every(k => seen[k].size === 1) && dist.size === 4 && !bad && kneel,
    `plongeon en 4 étapes (3.75) : ${st.map(k => k + (seen[k].size === 1 ? '' : ' (' + seen[k].size + ' images différentes)')).join(', ')}, ${dist.size} images distinctes, chacune complète${bad ? ' — ' + bad + ' image(s) fausse(s)' : ''}, puis un genou à terre${kneel ? '' : ' (absent)'}`);
}
}
if (sec('Séquences animées du match')) {
console.log('Séquences animées du match');
{
  // entrée des joueurs (tunnel, salut, tirage au sort), changement de côté
  // (chaises), fin du match (à genoux, allongé, poignée de main, salut à
  // l'arbitre). Le banc d'essai les passe d'habitude (cerSkip) ; ici, non.
  const msg = (e) => { let t = ''; for (let i = 0; i < 14; i++) t += String.fromCharCode(e.peek('msg1', i)); return t.trim(); };
  const pos = (e, p) => [Math.round(e.peekS16('plx', p * 2) / 64), Math.round(e.peekS16('ply', p * 2) / 64)];
  const oamHas = (e, t) => { const o = e.addr('oam_buf'); for (let i = 0; i < 64; i++) if (e.nes.cpu.mem[o + i * 4] < 240 && e.nes.cpu.mem[o + i * 4 + 1] === t) return true; return false; };
  // tuile des accessoires : constante de la banque 13 (pas toujours visible
  // par le processeur), lue dans le fichier généré
  const SWAPC = (await import('fs')).readFileSync(new URL('../src/assets_swap.c', import.meta.url), 'utf8');
  const PROP = parseInt(SWAPC.match(/prop_tile13 = 0x([0-9A-F]+)/)[1], 16);      // gourde, serviette, raquette
  const CHAIR = parseInt(SWAPC.match(/chair_tile13 = 0x([0-9A-F]+)/)[1], 16);
  const prop = () => PROP;
  for (const view of [0, 1]) {
    const v = view ? 'perspective' : 'à plat';
    // la même partie, séquence passée : places attendues
    const r = boot(); toMenu(r); r.poke('opt_val', view, 24); setOpts(r, { FMT: 3, SURF: 1 }); r.tap('START'); r.run(10); r.tap('A');
    runUntil(r, () => app(r) === AS.MATCH, 300); r.run(5);
    const want = [pos(r, 0), pos(r, 1)];
    const e = boot(); e.cerSkip = false; toMenu(e); e.poke('opt_val', view, 24); setOpts(e, { FMT: 3, SURF: 1 }); e.tap('START'); e.run(10); e.tap('A');
    runUntil(e, () => app(e) === AS.MATCH, 300); e.run(2);
    const start = pos(e, 0);
    let wave = false, toss = '', coin = false, calls = '', upBack = false;
    const msg2 = () => { let t = ''; for (let i = 0; i < 14; i++) t += String.fromCharCode(e.peek('msg2', i)); return t.trim(); };
    for (let f = 0; f < 600 && e.peek('cer'); f++) {
      const y0 = e.peekS16('ply', 2);
      e.run(1);
      // le joueur du haut qui s'éloigne (vers le haut) est vu de dos
      if (e.peek('cer') === 1 && e.peekS16('ply', 2) < y0 && e.peek('view_x', 1) === 1) upBack = true;
      if (/ : (PILE|FACE)$/.test(msg(e)) && / : (PILE|FACE)$/.test(msg2())) calls = msg(e) + ' / ' + msg2();
      if (e.peek('pose_force', 0) === 5) wave = true;
      if (e.peek('cer') === 3 && (oamHas(e, e.peek('ball_base') + 8) || oamHas(e, e.peek('ball_base') + 12))) coin = true;
      if (/^(PILE|FACE) !$/.test(msg(e))) toss = msg(e);
    }
    // (2.77 : l'ordinateur qui gagne le tirage ne sert plus toujours : les
    // places dépendent de son choix ; chacun sur sa ligne de fond, de part et
    // d'autre du filet, comme dans une partie sans séquence)
    const got = [pos(e, 0), pos(e, 1)], base = (p) => p[1] >= 216 || p[1] <= 50;
    const placed = (JSON.stringify(got) === JSON.stringify(want)) || (base(got[0]) && base(got[1]) && (got[0][1] > 132) !== (got[1][1] > 132));
    check(e.peek('cer') === 0 && start[0] === 216 && start[1] >= 230 && wave && upBack && placed && e.peek('ms') === 0,
      `${v} : entrée depuis le tunnel ${JSON.stringify(start)}, le joueur du fond vu de dos en s'éloignant, salut, puis chacun à sa place ${JSON.stringify(got)}`);
    // tirage au sort : pile ou face attribués aux deux joueurs, la pièce, puis
    // le résultat ; le gagnant (celui à qui on a attribué le côté sorti) sert
    const srvName = calls.split(' / ')[e.peek('sc_server')] ?? '';
    check(coin && calls !== '' && toss !== '' && srvName.endsWith(toss.replace(' !', '')),
      `${v} : tirage au sort (« ${calls} », puis « ${toss} ») : le gagnant sert`);
  }
  {
    // A passe l'entrée : chacun à sa place tout de suite
    const e = boot(); e.cerSkip = false; startWith(e, { FMT: 3, SURF: 1 }); e.run(30);
    const was = e.peek('cer'); e.tap('A', 1, 2, 2);
    check(was === 1 && e.peek('cer') === 0 && pos(e, 0)[0] !== 216, 'A passe l\'entrée des joueurs');
  }
  {
    // changement de côté (ordinateur contre ordinateur) : chaises, puis l'autre côté
    // (sans ralentis : avec un ralenti, les chaises n'arrivent qu'après lui)
    const e = boot(); startWith(e, { FMT: 3, SURF: 1, REPLAY: 0 }); allCpu(e); e.run(20); e.cerSkip = false;
    // (2.76) les chaises apparaissent dès que le bandeau du score est entièrement monté, pas avant
    runUntil(e, () => e.peek('cer') === 0xFD || e.peek('cer') === 4, 60 * 240);   /* (2.74 : bandeau entre les points, jeux plus longs) */
    let noChairBefore = true;
    runUntil(e, () => { if (!(e.peek('hl_flags') & 4) && oamHas(e, CHAIR)) noChairBefore = false; return (e.peek('hl_flags') & 4) !== 0 || e.peek('cer') === 4; }, 200);
    e.run(2);
    const early = noChairBefore && oamHas(e, CHAIR);
    runUntil(e, () => e.peek('cer') === 4, 1500);
    const before = [pos(e, 0)[1] < 132, pos(e, 1)[1] < 132];
    let seated = false, chair = false, bottle = false, towel = false;
    for (let f = 0; f < 600 && e.peek('cer'); f++) {
      e.run(1);
      if (e.peek('cer') === 5) {
        seated = seated || (e.peek('pose_force', 0) === 42 && e.peek('pose_force', 1) === 42 && pos(e, 0)[0] === 46);
        chair = chair || oamHas(e, CHAIR); bottle = bottle || oamHas(e, prop(e)); towel = towel || oamHas(e, prop(e) + 1);
      }
    }
    const after = [pos(e, 0)[1] < 132, pos(e, 1)[1] < 132];
    check(early, 'changement de côté : les chaises apparaissent avec le bandeau entièrement monté, pas avant');
    check(seated && chair && bottle && towel, 'changement de côté : assis de profil sur leur chaise, près de l\'arbitre (chaise, gourde, serviette)');
    check(e.peek('cer') === 0 && before[0] !== after[0] && before[1] !== after[1], 'changement de côté : chacun rejoint l\'autre côté du court');
  }
  {
    // (3.72) double : les 4 joueurs assis pendant la pause (dessin une trame
    // sur deux : un joueur sur deux n'était plus recalculé et restait figé en
    // pleine course, tourné vers le public) ; chaises symétriques autour du filet
    const e = boot(true); e.cerSkip = false; toMenu(e);
    setOpts(e, { MODE: MODE.TEAM, TYPE: 1, VIEW: 0, FMT: 1, REPLAY: 0, SURF: 1 });
    e.tap('START'); e.run(10); e.tap('A');
    runUntil(e, () => app(e) === AS.MATCH, 600); allCpu(e);
    runUntil(e, () => e.peek('cer') === 5, 60 * 60 * 3, () => { if (e.peek('ms') === 0 && !e.peek('cer') && e.peek('sc_games', 0) + e.peek('sc_games', 1) === 0) { e.poke('sc_points', 3, 0); e.poke('sc_points', 0, 1); } });
    let all = 0, n = 0;
    for (let f = 0; f < 120 && e.peek('cer') === 5; f++) { e.run(1); if (f >= 30) { n++; if ([0, 1, 2, 3].every(p => (e.peek('pose_now', p) & 63) === 42)) all++; } }
    const ys = [0, 1, 2, 3].map(p => e.peekS16('ply', p * 2) / 64);
    check(n > 60 && all === n && ['99,159,87,171', '159,99,171,87'].includes(ys.join()),   /* (3.93 : selon le tirage au sort, les équipes échangent leurs chaises) */
      `double : les 4 joueurs assis pendant toute la pause (${all}/${n} trames), chaises symétriques autour du filet dessiné (${ys.join(', ')})`);
  }
  {
    // (3.72) simple : le court est 8 px plus bas à l'écran qu'en double, les
    // chaises aussi (107/167 : environ 12 px de chaque côté du filet dessiné)
    const e = boot(true); e.cerSkip = false; toMenu(e);
    setOpts(e, { MODE: MODE.P1, TYPE: 0, VIEW: 0, FMT: 1, REPLAY: 0, SURF: 1 });
    e.tap('START'); e.run(10); e.tap('A');
    runUntil(e, () => app(e) === AS.MATCH, 600); allCpu(e);
    runUntil(e, () => e.peek('cer') === 5, 60 * 60 * 20, () => { if (e.peek('ms') === 0 && !e.peek('cer') && e.peek('sc_games', 0) + e.peek('sc_games', 1) === 0) { e.poke('sc_points', 3, 0); e.poke('sc_points', 0, 1); } });
    e.run(40);
    const ys = [0, 1].map(p => e.peekS16('ply', p * 2) / 64).sort((a, b) => a - b);
    check(e.peek('cer') === 5 && ys.join() === '107,167', `simple : chaises symétriques autour du filet dessiné (${ys.join(', ')})`);
  }
  for (const dbl of [0, 1]) {
    // fin du match : à genoux, allongé (raquette au sol), poignée de main, salut
    const e = boot(); startWith(e, { FMT: 3, SURF: 1, TYPE: dbl }); allCpu(e); e.run(20);
    runUntil(e, () => e.peek('ms') === 4, 60 * 60 * 40, /* (match de 20 min environ : marge) */ () => { if (e.peek('cer') >= 4 && e.peek('cer') <= 6) e.poke('cer_skip', 1); });
    e.cerSkip = false; e.poke('cer_skip', 0);
    const w = e.peek('sc_winner'), n = e.peek('npl');
    let kneel = false, supine = false, racket = false, shake = false, close = false, salute = false, frames = 0, vrun = 0;
    let portrait = false, txt = '', first = -1, second = -1;
    for (let f = 0; f < 1100 && app(e) === AS.MATCH; f++) {
      e.run(1); frames++;
      const c = e.peek('cer');
      if (c === 7) {
        if ((e.peek('pose_force', w) & 31) === 29) kneel = true;
        { const q = e.peek('pose_now', w) & 63; if (q === 34 || q === 35) vrun |= q === 34 ? 1 : 2; }   /* (3.21) course de victoire, ses tuiles chargées (pas la pose de secours) */
        if ((e.peek('pose_force', w) & 31) === 30) { supine = true; racket = racket || oamHas(e, prop(e) + 2); }
      }
      if (c === 9) {
        shake = [...Array(n).keys()].every(p => (e.peek('pose_force', p) & 31) === 28);
        close = Math.abs(pos(e, 0)[0] - pos(e, 1)[0]) <= 16 && Math.abs(pos(e, 0)[1] - 132) <= 12 && Math.abs(pos(e, 1)[1] - 132) <= 12;
      }
      if (c === 10 && (e.peek('pose_force', 0) & 0x80)) salute = true;
      // portrait du vainqueur (2.69) : en pied puis gros plan, son nom
      if (e.peek('hl_mode') === 3) {
        portrait = true;
        const t = e.peek('hl_t');
        if (t >= 40 && first < 0) { const a = []; for (let i = 0; i < 15 && e.peek('hl_txt', i); i++) a.push(e.peek('hl_txt', i)); txt = String.fromCharCode(...a); first = e.peek('hl_sp'); }
        if (t >= 180 && second < 0) second = e.peek('hl_sp');   // (hl_t avance de 2 en 2 : valeurs impaires)
      }
    }
    check(kneel && supine && racket && vrun === 3, `${dbl ? 'double' : 'simple'} : balle de match, vainqueur qui court sur place poings levés (3.21), puis à genoux, puis allongé, raquette lâchée`);
    check(shake && close && salute && app(e) !== AS.MATCH && frames < 1010, `${dbl ? 'double' : 'simple'} : poignée de main au filet, salut à l'arbitre, portrait du vainqueur, puis les résultats (${frames} trames)`);
    runUntil(e, () => scr(e) === SS.RESULTS, 300); e.run(10);   /* (3.95 : après « JEU SET ET MATCH ») */
    const four = n === 4, want = four ? 'VICTOIRE !' : (e.text(20, 5, 8).match(/^[A-Z]+/) || [''])[0] + ' GAGNE!';
    check(portrait && first === w && second === (four ? w + 2 : w) && txt === want && scr(e) === SS.RESULTS && e.peek('ctrl_swap') === 0,
      `${dbl ? 'double' : 'simple'} : portrait du vainqueur (« ${txt} »), en pied puis gros plan${four ? ' du partenaire' : ''}, puis les résultats [${portrait},${first},${second},${w},« ${want} »,${scr(e)},${e.peek('ctrl_swap')}]`);
  }
}
}
if (sec('Bras devant le buste : vue de dos')) {
console.log('Bras devant le buste : vue de dos');
{
  // gestes où un bras passe devant le buste : de face, le bras est visible ;
  // de dos, le buste « bras caché » est chargé à la volée (case de la zone
  // partagée) et utilisé pour ce joueur seulement
  const X = new Set([8, 10, 11, 13, 22, 23, 24, 25]);   // (3.18 : la 26 est le pas après le service, bras dégagés)
  const e = boot(); startWith(e, { FMT: 3, SURF: 1 }); allCpu(e);
  let back = 0, backOk = 0, front = 0, frontOk = 0;
  const o = e.addr('oam_buf');
  for (let f = 0; f < 20000 && (back < 5 || front < 5); f++) {
    e.run(1);
    if (e.peek('swap_on') !== 2) continue;
    for (let p = 0; p < 2; p++) {
      const k = e.peek('pose_now', p) & 31;
      if (!X.has(k)) continue;
      const isBack = ((p & 1) ^ e.peek('sc_swap')) === 0, ovr = e.peek('row1_ovr', p);
      if (isBack) {
        back++;
        // la case est utilisée dans l'OAM (rangée du buste du joueur)
        let used = false;
        for (let i = 0; i < 64; i++) if (e.nes.cpu.mem[o + i * 4 + 1] === ovr || e.nes.cpu.mem[o + i * 4 + 1] === ovr + 1) used = true;
        if (ovr && used) backOk++;
      } else { front++; if (ovr === 0) frontOk++; }
    }
  }
  check(back >= 5 && backOk === back && front >= 5 && frontOk === front,
    `vu de dos : buste « bras caché » chargé à la volée (${backOk}/${back}) ; vu de face : bras visible (${frontOk}/${front})`);
}
}
if (sec('Format du Grand Martinot et du Martinworld Tour')) {
console.log('Format du Grand Martinot et du Martinworld Tour');
for (const type of [5, 6]) {
  // 3 sets, et la finale de chaque tournoi en 5 sets ; ligne FORMAT absente du menu
  const e = boot(); startWith(e, { MODE: MODE.COMP, COMP: type, FMT: 0 }); skipIntro(e);
  const seen = [];
  for (let m = 0; m < 8 && scr(e) === SS.COMP; m++) {
    const fin = e.text(0, 6, 32).replace(/\0/g, ' ').trim() === 'FINALE';
    e.tap('A'); toPresent(e, 60); e.run(3);
    seen.push(`${fin ? 'F' : '-'}${e.peek('cfg', 16)}:${e.text(18, 24, 6).trim()}`);
    e.tap('A'); runUntil(e, () => app(e) === AS.MATCH || (scr(e) === 10 && litScr(e)), 120);
    if (app(e) !== AS.MATCH) { e.tap('A'); runUntil(e, () => app(e) === AS.MATCH, 120); }   /* image du tournoi */
    e.run(30);
    e.poke('sc_winner', 0); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 2);
    runUntil(e, () => app(e) === AS.SCREENS, 60); e.run(20); e.tap('A'); e.run(40); skipIntro(e);
  }
  const ok = seen.length >= 4 && seen.every(x => x[0] === 'F' ? x.endsWith('3:5 SETS') : x.endsWith('2:3 SETS'));
  const m = boot(); toMenu(m); setOpts(m, { MODE: MODE.COMP, COMP: type }); m.tap('B'); m.run(30); toMenu(m); m.run(10);
  check(ok && rowOf(m, O.FMT) < 0, `${type === 5 ? 'Grand Martinot' : 'Martinworld Tour'} : 3 sets, finales en 5 sets, FORMAT imposé (${seen.join(' ')})`);
}
}
if (sec('Bande-annonce du Grand Martinot et du Martinworld Tour')) {
console.log('Bande-annonce du Grand Martinot et du Martinworld Tour');
for (const type of [5, 6]) {
  // au lancement : 4 plans en gros plan, puis le titre, sur le riff de rock ;
  // (3.71 : version courte) environ 5,5 secondes (titre tenu une seconde de
  // plus) ; puis l'écran de la compétition
  const e = boot(); e.cerSkip = false; toMenu(e); setOpts(e, { MODE: MODE.COMP, COMP: type, FMT: 3 }); e.tap('START'); passCustom(e);
  runUntil(e, () => scr(e) === 11, 120);
  const t0 = e.frames, cuts = new Set(); let rock = false, big = 0, cam = false, title = '', dur = 0;
  runUntil(e, () => {
    if (scr(e) !== 11) return true;
    const c = e.peek('ts_cut');
    cuts.add(c);
    if (e.peek('music_cur') === 19) rock = true;
    if (e.peek('scroll_x') !== 0) cam = true;                                // travellings
    if (c < 4 && e.peek('ts_t') === 12) {                                    // image en haute définition
      const t = new Set(); for (let i = 0; i < 28 * 32; i++) t.add(e.nes.ppu.vramMem[0x2000 + i]);
      big = Math.max(big, t.size);
    }
    if (!title && c === 4 && e.peek('ts_t') > 120) title = e.text(0, 21, 32).trim();
    if (!dur && e.peek('teaser_done')) dur = (e.frames - t0) / 60;
    return false;
  }, 700);
  gmImage(e);   /* (3.74) l'image du tournoi, puis le tableau */
  runUntil(e, () => scr(e) === SS.COMP && litScr(e), 120);
  const name = type === 5 ? 'Grand Martinot' : 'Martinworld Tour';
  check(cuts.size === 5 && rock && big > 140 && cam && dur > 5 && dur < 6.5 && title.includes('TOURNOIS') && scr(e) === SS.COMP,
    `${name} : bande-annonce courte (4 plans en haute définition jusqu'à ${big} tuiles, travellings, riff de rock, ${dur.toFixed(1)} s, titre tenu une seconde de plus, « ${title} »), puis l'écran de la compétition`);
  const a = boot(); a.cerSkip = false; toMenu(a); setOpts(a, { MODE: MODE.COMP, COMP: type, FMT: 3 }); a.tap('START'); passCustom(a);
  runUntil(a, () => scr(a) === 11, 120); a.run(20); a.tap('A'); runUntil(a, () => scr(a) === SS.COMP || scr(a) === 10, 60);
  check(scr(a) === 10, `${name} : A passe la bande-annonce (puis l'image du tournoi)`);
}
}
if (sec('Cérémonies de fin de compétition')) {
console.log('Cérémonies de fin de compétition');
{
  // compétition classique gagnée : remise des médailles (3e, 2e, puis 1er
  // apparaissent ; médailles bronze, argent, or ; hymne), puis la coupe
  const { e } = playComp(0, {}, () => true);
  for (let k = 0; k < 5 && scr(e) !== SS.COMP_END; k++) { e.tap('A'); e.run(30); }
  const pal = (i) => e.nes.ppu.vramMem[0x3F00 + i] ?? 0;
  const t0 = e.peek16('pod_t');
  // (3.52 : le 3e saute sur sa marche de la trame 20 à 43 ; à la trame 50,
  // il est en place, pas le vainqueur)
  runUntil(e, () => e.peek16('pod_t') >= 50, 100);
  const hidden = e.peek('pal_buf', 5) === e.peek('pal_buf', 0) && e.peek('pal_buf', 13) !== e.peek('pal_buf', 0);
  runUntil(e, () => e.peek16('pod_t') >= 205, 400);
  const shown = e.peek('pal_buf', 5) !== e.peek('pal_buf', 0) && e.peek('pal_buf', 9) !== e.peek('pal_buf', 0) && e.peek('pal_buf', 13) !== e.peek('pal_buf', 0);
  const o = e.addr('oam_buf'); const tiles = new Set();
  for (let i = 0; i < 64; i++) if (e.nes.cpu.mem[o + i * 4] < 240 && (e.nes.cpu.mem[o + i * 4 + 2] & 3) === 3) tiles.add(e.nes.cpu.mem[o + i * 4 + 1]);
  check(t0 < 100 && hidden && shown && [0x39, 0x3A, 0x3B].every(t => tiles.has(t)) && e.peek('music_cur') === 18,
    `remise des médailles : joueurs qui apparaissent un à un, médailles or, argent, bronze, hymne (${e.peek('music_cur')})`);
  runUntil(e, () => e.peek('cup_t') > 60, 200);
  check(e.peek('cup_t') > 60, 'puis la coupe est brandie');
}
for (const type of [5, 6]) {
  // Grand Martinot, Martinworld Tour : remise du trophée, puis (3.55) tour
  // d'honneur, parade en ville et une du journal
  const { e } = playComp(type, {}, () => true);
  for (let k = 0; k < 5 && scr(e) !== SS.COMP_END; k++) { e.tap('A'); e.run(30); }
  const name = type === 5 ? 'Grand Martinot' : 'Martinworld Tour';
  const st = e.peek('gm_st'), busy = e.peek('pod_busy');
  // (3.54) entrée : noir, tribunes allumées bloc par bloc, tapis rouge
  // déroulé jusqu'au tunnel (caméra qui descend), vainqueur qui monte entre
  // la haie d'honneur (ola, flashs), saut sur la marche et final
  const vm = e.nes.ppu.vramMem, G = e.addr('zb_nt');
  const g16 = (o) => e.nes.cpu.mem[G + o] | (e.nes.cpu.mem[G + o + 1] << 8);
  const sprN = () => { let n = 0; for (let i = 0; i < 64; i++) if (e.peek('oam_buf', i * 4) < 240) n++; return n; };
  runUntil(e, () => e.peek16('pod_t') >= 20, 100);
  const dark = [...Array(16).keys()].every(i => e.peek('pal_buf', i) === 0x0F);
  const hud = vm[0x2000 + 4 * 32 + 8] >= 0x90 && vm[0x2000 + 4 * 32 + 8] < 0xA8 && e.text(0, 6, 32).trim().length > 5;
  check(st === 1 && busy === 1 && dark && hud && e.peek('split_on') === 6,
    `${name} : entrée, d'abord le noir ; bandeau fixe en lettres d'or (« ${e.text(0, 6, 32).trim()} »), coupure d'écran`);
  runUntil(e, () => e.peek16('pod_t') >= 105, 200);
  check(vm[0x23C0] === 0x55 && vm[0x23C0 + 16] === 0x55 && vm[0x2BC0 + 56] === 0x55 && vm[0x2BC0 + 63] === 0x55 && vm[0x2BC0 + 59] === 0xFF && e.peek('pal_buf', 5) === 0x21,
    `${name} : les tribunes s'allument bloc par bloc (attributs ${vm[0x23C0].toString(16)}, ${vm[0x2BC0 + 56].toString(16)})`);
  const cam0 = g16(0);
  runUntil(e, () => e.peek16('pod_t') >= 275, 300);
  check(cam0 === 64 && g16(0) === 304 && vm[0x2800 + 25 * 32 + 14] === 0x65 && vm[0x2800 + 25 * 32 + 17] === 0x67 && vm[0x2000 + 18 * 32 + 15] === 0x66,
    `${name} : le tapis rouge se déroule de la marche au tunnel, la caméra le suit (${cam0} -> ${g16(0)})`);
  let ola = false, arch = false;
  runUntil(e, () => {
    for (let r = 10; r < 30; r++) if (vm[0x2000 + r * 32] === 0x62 || vm[0x2000 + r * 32] === 0x63) ola = true;
    for (let r = 0; r < 30; r++) if (vm[0x2800 + r * 32] === 0x62 || vm[0x2800 + r * 32] === 0x63) ola = true;
    return e.peek16('pod_t') >= 400;
  }, 300);
  const wy = g16(2), cam = g16(0), n = sprN();
  check(wy > 146 && wy < 300 && cam === wy - 140 && n >= 30 && ola,
    `${name} : le vainqueur monte le tapis, la caméra le suit (pieds ${wy}, caméra ${cam}), haie d'honneur, ola (${n} sprites)`);
  runUntil(e, () => e.peek16('pod_t') >= 530, 300);
  check(e.peek('zb_nt', 10) === 1 && g16(2) === 112 && g16(0) === 64 && e.peek('music_cur') === 4 && sprN() >= 20,
    `${name} : sur la marche, bras levés : fanfare, étincelles, confettis, feu d'artifice`);
  e.tap('A'); runUntil(e, () => e.peek('gm_st') === 3 && e.peek16('pod_t') < 100 && e.peek16('pod_t') > 2, 120);
  const ban = e.nes.ppu.vramMem[0x2000 + 4 * 32 + 8], ban2 = e.nes.ppu.vramMem[0x2000 + 5 * 32 + 8];
  check(scr(e) === SS.COMP_END && e.peek('pod_busy') === 1 && e.peek('gm_st') === 3 && ban >= 0x90 && ban < 0xA8 && ban2 === ban + 1 && e.peek('pal_buf', 14) === 0x28 && e.text(0, 27, 32).includes("A : TOUR D'HONNEUR"),   /* (3.98 : rangée 27, mini NES) */
    `${name} : A passe au gros plan doré (bandeau en grandes lettres, marche d'or), sans quitter la cérémonie`);
  runUntil(e, () => e.peek16('pod_t') > 70, 100);
  e.tap('A'); runUntil(e, () => e.peek('cup_t') > 40, 100);
  const cx = e.peek('oam_buf', 3), cy = e.peek('oam_buf', 0);
  check(e.peek('gm_st') === 3 && cx === 112 && cy >= 64 && cy <= 66, `${name} : A amène la coupe, du socle aux mains du vainqueur (${cx}, ${cy} ; 3.61 : tenue par le socle)`);
  // (3.55) tour d'honneur : le stade du survol, le champion court autour du
  // court (jeu de poses F), la caméra le suit, le public se lève
  e.tap('A'); runUntil(e, () => e.peek('gm_st') === 4 && e.peek16('pod_t') > 5, 120);
  const banT = e.text(0, 3, 32).trim(), fanUp = () => { let n = 0; for (let c = 0; c < 32; c++) for (const r of [6, 7, 8, 9, 28, 29]) { const t = vm[0x2000 + r * 32 + c], u = vm[0x2400 + r * 32 + c]; if (t >= 0xD2 && t <= 0xD5) n++; if (u >= 0xD2 && u <= 0xD5) n++;   /* (3.71 : ola, tuiles $D2-$D5) */ } return n; };
  check(e.peek('split_on') === 4 && banT.includes("- TOUR D'HONNEUR -") && e.peek('pod_busy') === 1,
    `${name} : A (coupe brandie) : tour d'honneur dans le stade (« ${banT} », coupure ${e.peek('split_on')}, ${e.peek('pod_busy')})`);
  const camA = e.peek('fly_x', 0) | (e.peek('fly_n', 0) << 8);
  runUntil(e, () => e.peek16('pod_t') >= 250, 300);
  const camB = e.peek('fly_x', 0) | (e.peek('fly_n', 0) << 8), up = fanUp();
  const nT = sprN();
  check(camB > camA && up >= 8 && nT >= 8, `${name} : le champion court, coupe brandie, la caméra le suit (${camA} -> ${camB}), une ola fait le tour des tribunes (${up} tuiles debout, ${nT} sprites)`);
  // parade : trois bandes (immeubles, bus fixe, rue), nom sur le bus
  // (3.61 : en tuiles de banderole $E0-$F0, lettres rouges sur fond blanc)
  e.tap('A'); runUntil(e, () => e.peek('gm_st') === 5 && e.peek16('pod_t') > 40, 160);
  const bus = Array.from({ length: 17 }, (_, i) => vm[0x2000 + 19 * 32 + 7 + i] === 0xE0 + i).every(Boolean), sx1 = e.peek('scroll_x'), rx1 = e.peek('fly_x', 1);
  e.run(30);
  const sx2 = e.peek('scroll_x'), rx2 = e.peek('fly_x', 1);
  check(e.peek('split_on') === 7 && e.peek('fly_x', 0) === 0 && e.peek('bus_dy') <= 3 && bus &&   /* (3.65 : bandes du mode 7, le bus rebondit de 0 à 3 px) */ ((sx2 - sx1) & 255) === 30 && ((rx2 - rx1) & 255) === 60 && sprN() >= 12,
    `${name} : parade en ville, bus fixe, immeubles à 1 px, rue à 2 px par trame (${(sx2 - sx1) & 255}, ${(rx2 - rx1) & 255}, coupure ${e.peek('split_on')}, ${sprN()} sprites)`);
  // une du journal : arrivée en tournoyant, puis la page
  e.tap('A'); runUntil(e, () => e.peek('gm_st') === 6 && e.peek16('pod_t') > 20, 160);
  const spinN = sprN();
  runUntil(e, () => e.peek('pod_busy') === 0, 200); e.run(3);
  const head = vm[0x2000 + 64 + 7], art = e.text(15, 10, 16).trim();   /* (3.95 : titre du journal en rangées 2-3, « A : CONTINUER » à droite de la légende) */
  check(spinN >= 3 && e.peek('split_on') === 0 && head >= 0x89 && e.peek('pal_buf', 0) === 0x30 && e.text(18, 22, 13) === 'A : CONTINUER' && art.length > 1 && e.text(0, 5, 32).includes('EDITION SPECIALE'),
    `${name} : la une du journal arrive en tournoyant (${spinN} sprites), puis la page (« ${art} », titre ${head.toString(16)}, fond ${e.peek('pal_buf', 0).toString(16)}, coupure ${e.peek('split_on')}, « ${e.text(18, 22, 13)} »), A pour continuer`);
  // (3.68) puis directement le générique de fin (plus d'écran du champion,
  // qui brandissait la coupe en image HD depuis la 2.76)
  e.tap('A'); let ch = false; for (let n = 0; n < 180 && app(e) !== 4; n++) { e.run(1); if (scr(e) === 14) ch = true; }
  check(app(e) === 4 && !ch, `${name} : la une du journal mène directement au générique de fin (écran du champion ${ch ? 'encore là' : 'retiré'})`);
}
}
if (sec('Revers et jeu de tuiles par phase')) {
console.log('Revers et jeu de tuiles par phase');
{
  // match CPU : préparation, impact et fin du revers à deux mains ; le jeu
  // « revers » est chargé pendant l'échange, le jeu « célébrations » ensuite ;
  // une pose n'est jamais montrée sans ses tuiles ; aux écrans, célébrations
  const e = boot(); startWith(e, { FMT: 3 }); allCpu(e);
  // (pendant un ralenti et la trame qui le suit, pose_now n'est pas dessinée :
  // le ralenti dessine ses poses enregistrées, elles aussi vérifiées)
  const seen = new Set(); let bad = 0, onR = 0, onC = 0, prevMs = 0;
  const set = (k) => (k === 7 || (k >= 15 && k <= 18) || k === 37 || k === 38) ? 1 : ((k >= 22 && k <= 26) || k === 36 || k === 39) ? 2 : 0;   /* (3.25 : poses sur 6 bits, « Allez ! » et main sur la tête en C, glissades en R) */
  for (let f = 0; f < 20000 && app(e) === AS.MATCH; f++) {
    e.run(1);
    const sw = e.peek('swap_on'), ms = e.peek('ms');
    if (sw === 2) onR++; if (sw === 1) onC++;
    if (ms !== 5 && prevMs !== 5 && app(e) === AS.MATCH)   /* (l'image où le match se termine montre déjà l'écran suivant) */
      for (let p = 0; p < 2; p++) { const k = e.peek('pose_now', p) & 63; seen.add(k); if (set(k) && set(k) !== sw) { bad++; } }
    prevMs = ms;
  }
  check([22, 23, 24].every((k) => seen.has(k)) && bad === 0 && onR > 0 && onC > 0,
    `revers à deux mains (préparation, impact, fin) ; jamais une pose sans ses tuiles (${bad}) ; jeux chargés selon la phase`);
  // double en perspective (4 joueurs) : jamais une pose sans ses tuiles, y
  // compris le rebond de balle avant le service (version 2.62)
  {
    const d = boot(); startWith(d, { FMT: 3, TYPE: 1, MODE: MODE.P2, VIEW: 1 }); allCpu(d);
    let bad4 = 0, pm = 0;
    for (let f = 0; f < 12000 && app(d) === AS.MATCH; f++) {
      d.run(1);
      const sw = d.peek('swap_on'), ms = d.peek('ms');
      if (ms !== 5 && pm !== 5) for (let p = 0; p < 4; p++) { const k = d.peek('pose_now', p) & 63; if (set(k) && set(k) !== sw) bad4++; }
      pm = ms;
    }
    check(bad4 === 0, `double en perspective : jamais une pose sans ses tuiles (${bad4})`);
  }
  runUntil(e, () => app(e) === AS.SCREENS, 60 * 60 * 25); e.run(60);
  const base = 0x1000 + e.peek('swap_base') * 16, rom2 = e.nes.rom.rom[2];
  let d = 0; for (let i = 0; i < 34 * 16; i++) if (e.nes.ppu.vramMem[base + i] !== rom2[base + i]) d++;
  check(d === 0, `écrans : tuiles des célébrations rétablies (${d} octet(s) différent(s))`);
}
}
if (sec('Dérapages selon la surface')) {
console.log('Dérapages selon la surface');
{
  // le joueur court 12 trames vers la droite puis lâche la croix
  const run = (surf, vert) => {
    const e = boot(); toMenu(e); setOpts(e, { FMT: 3, SURF: surf }); e.tap('START'); e.run(10); e.tap('A');
    runUntil(e, () => app(e) === AS.MATCH, 300); e.run(30);
    e.poke('ms', 2); e.poke('b_live', 0); e.poke('b_vis', 0);
    if (!vert) { e.poke('plx', 0, 0); e.poke('plx', 112 * 64 >> 8, 1); }   /* (3.42 : départ à 112 px, quel que soit le côté du service tiré : sinon la glissade butait sur le bord, x 208) */
    const key = vert ? 'UP' : 'RIGHT', x = () => e.peekS16(vert ? 'ply' : 'plx', 0) / 64 * (vert ? -1 : 1), xs = [x()];
    let fx = 0;
    e.down(key); for (let i = 0; i < 12; i++) { e.run(1); xs.push(x()); }
    e.up(key); for (let i = 0; i < 40; i++) { e.run(1); xs.push(x()); if (e.peek('slide_t')) fx++; }   /* (3.27 : glissades plus longues) */
    return { start: xs[2] - xs[0], glide: xs[52] - xs[12], fx };
  };
  const g = run(1), c = run(0), s = run(4), i = run(5);
  check(g.glide === 0 && g.fx === 0, `gazon : arrêt net (${g.glide.toFixed(1)} px), aucun effet`);
  check(c.glide > 10 && c.glide < 18 && c.fx > 0 && c.start < g.start - 1, `terre battue : glissade de ${c.glide.toFixed(1)} px à l'arrêt, poussière ; départ progressif (3.31 : ${c.start.toFixed(1)} px en 2 trames contre ${g.start.toFixed(1)})`);
  check(s.glide === 0 && s.start < g.start - 1 && s.fx > 0, `sable : départ lourd (${s.start.toFixed(1)} px en 2 trames contre ${g.start.toFixed(1)}), arrêt net, gerbe`);
  check(i.glide > 16 && i.glide < 26 && i.start < g.start - 1 && i.fx > 0, `glace : départ progressif, glissade de ${i.glide.toFixed(1)} px, éclats`);
  // (3.28) montée au filet et descente : un peu moins de glissade
  // (vers le filet, le joueur va moins vite : en 3.27, 12,8 px sur terre et
  // 15,8 sur glace ; ici environ 20 % de moins)
  const cv = run(0, 1), iv = run(5, 1);
  check(cv.glide > 7 && cv.glide < 9.5 && iv.glide > 8.5 && iv.glide < 11, `montée au filet : glissade plus courte (3.31 : la vitesse en longueur, 11/16, la raccourcit d'elle-même ; 3.28 : 10,0 et 12,5) (terre ${cv.glide.toFixed(1)} px contre ${c.glide.toFixed(1)}, glace ${iv.glide.toFixed(1)} contre ${i.glide.toFixed(1)})`);
}
}
if (sec('Bandeau de pause et balle de match (2.75)')) {
console.log('Bandeau de pause et balle de match (2.75)');
for (const view of [0, 1]) {
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0, VIEW: view }); allCpu(e);
  e.run(900);
  const nt = () => Array.from(e.nes.ppu.vramMem.slice(0x2000 + 12 * 32, 0x2000 + 18 * 32)).filter((_, i) => (i & 31) >= 5 && (i & 31) < 27).join();   /* (3.42 : le court seul ; le public sur les côtés suit la balle du regard, selon le match tiré) */
  const before = nt();
  e.tap('START'); e.run(10);
  const t = [14, 15].map(r => String.fromCharCode(...Array.from(e.nes.ppu.vramMem.slice(0x2400 + r * 32, 0x2400 + r * 32 + 32)))).join('');
  const paused = e.peek('paused');
  e.tap('START'); e.run(10);
  check(paused && /ALEX|MAYA/.test(t) && nt() === before, `pause (vue ${view}) : score au centre de l'écran, court rétabli à la reprise`);
}
{
  const m = boot(); startWith(m, { FMT: 3, REPLAY: 0 }); allCpu(m);
  m.poke('sc_games', 5); m.poke('sc_points', 2);
  const nt1 = (r) => String.fromCharCode(...Array.from(m.nes.ppu.vramMem.slice(0x2400 + r * 32, 0x2400 + r * 32 + 32)).map(c => c < 32 ? 32 : c));
  const said = runUntil(m, () => m.peek('mp_t') >= 20, 60 * 60 * 3);
  const txt = nt1(14) + '|' + nt1(15), served = m.peek('ms');
  const gone = runUntil(m, () => m.peek('mp_t') === 0, 200);
  check(said && (m.peek('sc_crit') & 4) && txt.includes('BALLE DE MATCH') && txt.includes('POUR ALEX') && served === 0 && gone,
        `balle de match : bandeau au centre avant le service (« ${txt.replace(/ +/g, ' ').trim()} »), disparu seul`);
}
}
if (sec('Créateur de joueur (3.90)')) {
console.log('Créateur de joueur (3.90)');
{
  // (2.77, 3.90) compétition à deux humains : page TON JOUEUR du joueur 1 puis du
  // joueur 2 (manette 2 seule), puis la page du court, puis le tableau
  const e = boot(); e.customSkip = false; e.pickSkip = false; toMenu(e);
  setOpts(e, { MODE: MODE.COMP, COMP: 1, TYPE: 0, CPART: 1, P1: 0, P2: 1, FMT: 3 }); e.poke('pk_off', 0); e.run(1);
  e.tap('START'); e.run(20);
  const first = scr(e), t1 = e.text(4, 5, 20);
  e.tap('START'); e.run(20);
  const second = scr(e), t2 = e.text(4, 5, 20);
  e.tap('START'); e.run(20); const still = scr(e);
  e.tap('START', 2); runUntil(e, () => scr(e) === SS.PICK, 120); e.run(40);
  const poster = scr(e), t3 = e.text(0, 0, 32) + e.text(0, 1, 32) + e.text(0, 2, 32);
  e.tap('A'); e.tap('A'); e.tap('A'); runUntil(e, () => scr(e) === SS.COMP, 200);
  check(first === SS.CUSTOM && t1.startsWith('JOUEUR 1') && second === SS.CUSTOM && t2.startsWith('JOUEUR 2') && still === SS.CUSTOM && poster === SS.PICK && t3.includes('LIEU') && scr(e) === SS.COMP,
    `compétition : TON JOUEUR (« ${t1.trim()} », « ${t2.trim()} », le joueur 2 à la manette 2 seule : ${still === SS.CUSTOM}), puis la page du court (${poster}), puis le tableau (${scr(e)})`);
}
{
  // atelier du titre : un joueur de 6 lettres, joueuse, couleurs, casquette ;
  // il revient en compétition (TON JOUEUR) et en match (nom entier, couleurs, casquette)
  const e = boot(); e.customSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 100); e.run(30);
  e.tap('DOWN'); e.tap('A'); e.run(30);
  check(scr(e) === 20 && e.text(3, 6, 6) === 'JOUEUR' && e.text(14, 6, 7) === 'NOUVEAU', `titre : onglet CRÉER UN JOUEUR, atelier ouvert sur NOUVEAU (« ${e.text(14, 6, 12).trim()} »)`);
  const W = (i) => e.peek('cu_x', 12 + i);
  e.tap('DOWN'); e.tap('A');
  for (const [k, L] of [...'BRUNOX'].entries()) { let n = 0; while (W(k) !== L.charCodeAt(0) && n++ < 40) e.tap('UP', 1, 1, 2); e.tap('RIGHT', 1, 1, 2); }
  e.tap('A');
  e.tap('DOWN'); e.tap('RIGHT');                                  // FEMME
  e.tap('DOWN'); e.tap('RIGHT'); e.tap('RIGHT');                  // peau
  e.tap('DOWN'); e.tap('RIGHT'); e.tap('RIGHT'); e.tap('RIGHT');  // cheveux
  e.tap('DOWN'); e.tap('RIGHT'); e.tap('RIGHT'); e.tap('RIGHT'); e.tap('RIGHT');   // tenue
  e.tap('DOWN'); e.tap('RIGHT');                                  // CASQUETTE
  e.run(4);
  const p = Array.from({ length: 12 }, (_, i) => e.peek('cl_p', i));
  const acc = e.text(14, 18, 9), oam = [...Array(64).keys()].some(i => e.peek('oam_buf', i * 4 + 1) === 0xFA);
  check(String.fromCharCode(...p.slice(0, 6)) === 'BRUNOX' && p[7] === 1 && (p[8] & 0x0F) === 7 && e.text(14, 8, 6) === 'BRUNOX' && acc === 'CASQUETTE' && oam,
    `atelier : BRUNOX, joueuse, casquette (profil ${p.map(v => v.toString(16)).join(' ')}, « ${acc} », casquette sur l'aperçu : ${oam})`);
  e.tap('B'); e.run(30);
  check(scr(e) === SS.TITLE, 'B : retour au titre');
  toMenu(e); setOpts(e, { MODE: MODE.COMP, COMP: 0, P1: 0, FMT: 3 }); e.tap('START'); e.run(20);
  const r0 = e.text(13, 9, 11).replace(/\0/g, ' ');
  e.tap('LEFT'); e.run(4);                                        // (les joueurs créés après TITOU : à gauche d'ALEX)
  const r1 = e.text(13, 9, 11).replace(/\0/g, ' ');
  e.tap('RIGHT'); e.run(4); const r2 = e.text(13, 9, 11).replace(/\0/g, ' '); e.tap('LEFT'); e.run(4);
  check(scr(e) === SS.CUSTOM && r0.startsWith('ALEX') && r1 === 'BRUNOX  (*)' && r2.startsWith('ALEX'), `TON JOUEUR : ALEX, puis le joueur créé (« ${r0} », « ${r1} », « ${r2} »)`);
  e.tap('START'); e.run(40);
  check(scr(e) === SS.COMP && e.peek('cu_map', 0) === 1 && e.peek('char_female', 0) === 1 && [...Array(30).keys()].some(r => e.text(0, r, 32).includes('BRUNOX')),
    'tableau de la compétition : BRUNOX à la place d\'ALEX, nom entier');
  e.tap('A'); runUntil(e, () => scr(e) === SS.PRESENT, 300); e.run(90);
  {
    // (3.93) affiche : joueuse blonde, buste « cheveux clairs » et casquette (rustine de cases)
    const rd = (f) => fs.readFileSync(new URL('../src/' + f, import.meta.url), 'utf8');
    const N = +rd('assets_vs.h').match(/VS_HL_N (\d+)/)[1];
    const accs = fs.readdirSync(new URL('../src/', import.meta.url)).filter(f => /^assets_vsacc\d+\.c$/.test(f)).map(rd).join('');
    const m = accs.match(/vs_acc_hl_cap\[\d+\] = \{\s*0x[0-9A-F]{2},0x([0-9A-F]{2})/), cell = parseInt(m[1], 16), v = N + 1, t = v <= 64 ? 0x5F + v : v - 64;
    const got = e.nes.ppu.vramMem[0x2000 + (4 + Math.floor(cell / 12)) * 32 + cell % 12];
    check(scr(e) === SS.PRESENT && e.peek('vs_f', 0) === 4 && got === t, `(3.93) affiche : buste de joueuse aux cheveux clairs, casquette dessinée (buste ${e.peek('vs_f', 0)}, case ${cell} : ${got} / ${t})`);
  }
  for (let n = 0; n < 400 && app(e) !== AS.MATCH; n++) { e.run(1); if (scr(e) === SS.PRESENT && n % 30 === 0) e.tap('A'); }
  e.run(60);
  let cap = false; for (let n = 0; n < 300 && !cap; n++) { e.run(1); cap = [...Array(64).keys()].some(i => e.peek('oam_buf', i * 4) < 0xEF && [0xFA, 0xEF].includes(e.peek('oam_buf', i * 4 + 1))); }   /* (3.94c : de dos, tuile 0xEF) */
  const tl = e.text(0, 0, 32) + e.text(0, 1, 32) + e.text(0, 2, 32);   /* (3.94e : noms en ligne 2) */
  check(app(e) === AS.MATCH && e.peek('pal_buf', 17) === p[9] && e.peek('pal_buf', 18) === p[10] && tl.includes('BRUNOX') && cap,
    `en match : couleurs du profil, nom « BRUNOX » en entier en haut, casquette dessinée (${cap})`);
  // (3.91) l'accessoire dans toutes les situations : allongée de joie en fin de match
  const supT = parseInt(fs.readFileSync(new URL('../src/assets_data.c', import.meta.url), 'utf8').match(/acc_sup\[4\] = \{\s*0x00,0x([0-9A-F]{2})/)[1], 16);   /* (tuile de la casquette allongée, gen_assets.py) */
  e.cerSkip = false; e.poke('cer_skip', 0); e.poke('sc_winner', 0); e.poke('cer', 7); e.poke('cer_t', 120);
  let sup = false; for (let n = 0; n < 120 && !sup; n++) { e.run(1); sup = (e.peek('pose_now', 0) & 63) === 30 && [...Array(64).keys()].some(i => e.peek('oam_buf', i * 4) < 0xEF && e.peek('oam_buf', i * 4 + 1) === supT && (e.peek('oam_buf', i * 4 + 2) & 3) === 0); }
  check(sup, `(3.91) allongée à la fin du match : la casquette reste dessinée (${sup})`);
  // retour au menu : personnages d'origine ; le joueur créé reste rangé
  e.tap('START', 1, 1, 2); e.tap('SELECT', 1, 1, 2);
  runUntil(e, () => app(e) === AS.SCREENS, 400); e.run(30);
  if (scr(e) !== SS.MENU) { e.tap('B'); runUntil(e, () => scr(e) === SS.MENU, 200); e.run(20); }
  check(e.peek('cu_map', 0) === 0 && e.peek('char_female', 0) === 0 && e.peek('cl_p', 8) & 1, 'hors compétition : ALEX d\'origine, le joueur créé reste rangé');
}
{
  // (3.90) exhibition : le joueur créé parmi les joueurs (page des joueurs),
  // puis suppression par SELECT dans l'atelier
  const e = boot(); e.pickSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 100); e.run(30);
  e.tap('DOWN'); e.tap('A'); e.run(30);
  e.tap('DOWN'); e.tap('DOWN'); e.tap('RIGHT'); e.run(4);       // NOUVEAU -> créé dès le premier changement
  e.tap('B'); e.run(30);
  e.tap('UP'); e.tap('A'); e.run(30); e.tap('START'); e.run(40);
  const names = []; for (let i = 0; i < 2; i++) { e.tap(i ? 'RIGHT' : 'LEFT'); e.run(30); names.push(e.peek('cl_selA', 0) + ':' + e.text(2, 18, 10).replace(/[\0>]/g, ' ').trim()); }
  e.tap('LEFT'); e.run(30);
  const ok = scr(e) === SS.PICK && names[0] === '1:JOUEUR' && names[1] === '0:ALEX' && e.peek('cl_selA', 0) === 1 && e.peek('cu_map', 2) === 1;
  check(ok, `page des joueurs : le joueur créé après TITOU, à gauche d'ALEX (${names.join(', ')})`);
  e.tap('B'); runUntil(e, () => scr(e) === SS.MENU, 100); e.run(20); e.tap('B'); runUntil(e, () => scr(e) === SS.TITLE, 100); e.run(60);
  e.tap('DOWN'); e.tap('A'); e.run(30);
  const before = e.text(14, 6, 7).trim();
  e.tap('SELECT'); e.run(4);
  check(before === '1/1' && e.text(14, 6, 7) === 'NOUVEAU' && !(e.peek('cl_p', 8) & 1) && e.peek('cl_selA', 0) === 0, `atelier : SELECT supprime le joueur affiché (« ${before} » puis « ${e.text(14, 4, 7)} »)`);
}
}
if (sec('Version 2.76 : lignes, bandeau, smash')) {
console.log('Version 2.76 : lignes, bandeau, smash');
{
  // balle qui touche la ligne de fond en milieu de trame : jugée au point de
  // contact (sur la ligne, bonne), et non là où elle est en fin de trame (2 px plus loin)
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0 }); allCpu(e);
  runUntil(e, () => e.peek('ms') === 2 && e.peek('bounces') === 0 && !e.peek('b_serve') && e.peek('hitter') === 1 && e.peek('sc_swap') === 0 && !e.peek('hit_now') && e.peekS16('bz') < 400, 60 * 60 * 3);   /* (3.22 : pas sur la trame de la frappe, où la balle repart) */
  const s16 = (n, v) => { e.poke(n, v & 255, 0); e.poke(n, (v >> 8) & 255, 1); };
  s16('bx', 128 * 64); s16('by', 13773); s16('bvx', 0); s16('bvy', 256); s16('bz', 30); s16('bvz', -40);
  e.run(1);
  const endY = (13773 + 256) >> 6;
  check(e.peek('bounces') === 1 && e.peek('hl_bin') === 1 && e.peek('hl_by') === 217 && endY === 219 && e.peek('ms') === 2,
    `balle sur la ligne de fond : jugée au point de contact (y ${e.peek('hl_by')}, bonne) et non en fin de trame (y ${endY}, dehors)`);
}
{
  // après un ralenti, le bandeau du score monte aussitôt (pas de délai de lecture)
  const e = boot(); e.bandSkip = false; startWith(e, { FMT: 3, REPLAY: 1 }); allCpu(e);
  runUntil(e, () => e.peek('hl_mode') !== 0, 60 * 60 * 15);
  runUntil(e, () => e.peek('hl_mode') === 0 && !e.peek('rp_pending'), 60 * 30);
  const t0 = e.frames;
  runUntil(e, () => e.peek('band_vis') === 3, 200);
  check(e.frames - t0 < 30, `après le ralenti : bandeau du score en ${e.frames - t0} trames (avant : environ 60)`);
}
}
if (sec('Version 2.76 : pause')) {
console.log('Version 2.76 : pause');
{
  // pause : ligne RALENTI (NON / OUI / SIMPLE), retenue pour les matchs suivants
  // (2.98 : 2e ligne, sous CONTINUER / QUITTER)
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0 }); allCpu(e); e.run(200);
  e.tap('START'); e.run(6); e.tap('RIGHT'); e.tap('A'); e.tap('A'); e.run(4);   /* (3.94e : RALENTI en haut à droite, A change la valeur) */
  const r = e.peek('cfg', CFG.REPLAYS), o = e.peek('opt_val', O.REPLAY), still = e.peek('paused');
  e.tap('LEFT'); e.tap('A'); e.run(4);
  check(r === 2 && o === 2 && still && !e.peek('paused'), `pause : RALENTI réglé à SIMPLE (${r}, réglage ${o}), puis CONTINUER`);
}
{
  // (2.77) reprise : la ligne RALENTI est effacée ; pause juste après une
  // frappe : le bandeau se pose quand même, bords compris, sans sprite dessus
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0, VIEW: 1 }); allCpu(e); e.run(200);
  e.tap('START'); e.run(6); e.tap('START'); e.run(6);
  const l3 = e.text(1, 2, 30) + e.text(1, 3, 30);   /* (3.94e : lignes 2 et 3) */
  check(!e.peek('paused') && !l3.includes('RALENTI') && !l3.includes('VUE') && !l3.includes('QUITTER'), `pause : lignes RALENTI, VUE, QUITTER effacées à la reprise (« ${l3.replace(/\0/g, ' ')} »)`);
  runUntil(e, () => e.peek('hit_now') === 1, 60 * 60);
  // (3.14) START tenu 3 images, comme un vrai appui : en simple, la trame de
  // frappe est dessinée et peut déborder ; la manette est lue à l'image suivante
  e.down('START'); e.run(3); e.up('START'); e.run(18);
  const v = e.nes.ppu.vramMem, edge = [14, 15].flatMap(y => [0, 1, 30, 31].map(x => v[0x2400 + y * 32 + x]));
  let over = 0;
  for (let i = 0; i < 64; i++) { const y = e.peek('oam_buf', i * 4); if (y >= 88 && y < 144) over++; }
  check(e.peek('paused') && (e.peek('hl_flags') & 1) && e.peek('mp_t') >= 8 && edge.every(t => t === 0) && over === 0,
    `pause sur une trame de frappe : bandeau posé (${e.peek('hl_flags') & 1}, ${e.peek('mp_t')}), bords vides [${edge}], ${over} sprite(s) dessus`);
}
}
if (sec('Version 2.76 : balle de match et changement de côté')) {
console.log('Version 2.76 : balle de match et changement de côté');
{
  // ralentis désactivés : le bandeau reste affiché de la fin du point aux
  // statistiques ; les chaises n'apparaissent qu'avec le bandeau entièrement monté
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0 }); allCpu(e);
  e.cerSkip = false; e.poke('cer_skip', 0);
  e.poke('sc_games', 0); e.poke('sc_points', 3); e.poke('sc_points', 0, 1);
  let started = false, shown = false, gaps = 0, chairEarly = 0;
  const chair = e.addr('chair_tile13') !== undefined ? null : null;
  for (let f = 0; f < 60 * 60 * 6; f++) {   /* (échanges parfois longs entre deux ordinateurs : jusqu'à 30 s) */
    e.run(1);
    const cer = e.peek('cer'), bv = e.peek('band_vis');
    if (cer === 0xFD || cer === 4 || cer === 5) started = true;
    if (!started) continue;
    if (bv === 3) shown = true; else if (shown && cer !== 6) gaps++;
    if (cer === 0xFD && !(e.peek('hl_flags') & 4)) { for (let i = 0; i < 64; i++) { const y = e.peek('oam_buf', i * 4), x = e.peek('oam_buf', i * 4 + 3); if (y < 0xF0 && x >= 36 && x <= 46 && (y === 91 || y === 149 || y === 79 || y === 161) && ((e.peek('oam_buf', i * 4 + 1) - e.peek('chair_tile13')) & 255) < 4) chairEarly++; } }   /* (3.31 : la tuile de la chaise, pas un joueur passé là) */
    if (cer === 6) break;
  }
  check(shown && gaps === 0 && chairEarly === 0, `changement de côté sans ralenti : bandeau continu jusqu'aux statistiques (${gaps} trames sans), chaises après le bandeau (${chairEarly})`);
}
{
  // START assis : toutes les statistiques passées, reprise, sans pause
  const h = boot(); h.bandSkip = false; startWith(h, { FMT: 3, REPLAY: 0 }); allCpu(h);
  h.cerSkip = false; h.poke('cer_skip', 0); h.poke('sc_games', 2); h.poke('sc_points', 3); h.poke('sc_points', 0, 1);
  runUntil(h, () => h.peek('cer') === 5, 60 * 60 * 3, rePoke(h));
  h.poke('cfg', 0, CFG.CTRL);
  h.run(60);
  h.tap('START'); h.run(4);
  check(h.peek('cer') === 6 && !h.peek('paused'), `assis : START reprend aussitôt (cer ${h.peek('cer')}), sans pause (${h.peek('paused')})`);
}
{
  // balle de match gagnée : pas de ralenti, la fête tout de suite
  const m = boot(); startWith(m, { FMT: 3, REPLAY: 1 }); allCpu(m);
  m.poke('sc_games', 5); m.poke('sc_points', 2);
  let rpAfterMp = 0, over = false, rp = 0;
  for (let f = 0; f < 60 * 60 * 20 && app(m) === AS.MATCH && !over; f++) {
    m.run(1);
    const ms = m.peek('ms');
    if (ms === 2) rp = 0;                       /* (nouveau point) */
    if (ms === 5) rp++;
    if (ms === 4) { over = true; rpAfterMp = rp; }
  }
  check(over && rpAfterMp === 0, `balle de match gagnée : fin du match sans ralenti (${rpAfterMp} trames de ralenti, fin ${over})`);
}
}
if (sec('Version 2.76 : crépuscule et balle faute renvoyée')) {
console.log('Version 2.76 : crépuscule et balle faute renvoyée');
{
  // balle faute (dehors, service faux) : le joueur humain armé et à portée
  // la renvoie quand même ; l'échange reste terminé (b_live = 0)
  const e = boot(); startWith(e, { FMT: 0 }); allCpu(e);
  const c = e.addr('cfg');
  const rd16 = (n) => { const v = e.peek(n) | (e.peek(n, 1) << 8); return v > 32767 ? v - 65536 : v; };
  const s16 = (n, v) => { e.poke(n, v & 255); e.poke(n, (v >> 8) & 255, 1); };
  let tries = 0, hits = 0, live = 0, scoreOk = 0;
  for (let f = 0; f < 60 * 60 * 15 && app(e) === AS.MATCH && tries < 12 && hits < 3; f++) {   // (placement au jugé : un essai peut tomber hors de portée ; 3.42 : 12 essais au plus, selon le match tiré il en fallait plus de 5)
    e.run(1);
    if (e.peek('ms') !== 3 || !e.peek('b_vis')) continue;
    const by = rd16('by'), bvy = rd16('bvy'), top = (rd16('ply') >> 6) < 110;
    if (!((top && bvy < 0) || (!top && bvy > 0))) continue;
    const pts = e.peek('sc_points', 0) + e.peek('sc_points', 1) + e.peek('sc_games', 0) + e.peek('sc_games', 1);
    s16('plx', rd16('bx')); s16('ply', by + bvy * 8 + (top ? -192 : 192));
    e.nes.cpu.mem[c + CFG.CTRL] = 0; e.down('A'); e.run(4); e.up('A');
    let hit = false;
    for (let k = 0; k < 20 && !hit; k++) { e.run(1); const v = rd16('bvy'); hit = (top && v > 0) || (!top && v < 0); }
    tries++; if (hit) hits++; if (e.peek('b_live')) live++;
    runUntil(e, () => e.peek('ms') !== 3, 200);
    const pts2 = e.peek('sc_points', 0) + e.peek('sc_points', 1) + e.peek('sc_games', 0) + e.peek('sc_games', 1);
    if (pts2 !== pts || e.peek('ms') === 0) scoreOk++;   /* (point déjà compté : rien de plus) */
    e.nes.cpu.mem[c + CFG.CTRL] = 2;
  }
  check(hits === 3 && live === 0, `balle faute renvoyée par le joueur armé (${hits}/${tries}), hors jeu (b_live ${live})`);
}
{
  // crépuscule : la lumière change au changement de côté, après un plan du
  // soleil couchant (hl_mode 5, image selon la surface)
  const e = boot(); startWith(e, { FMT: 0, COND: 3, SURF: 1 }); allCpu(e);
  let shown = 0, okNt = 0, stBefore = -1, stAfter = -1, prev = 0;
  for (let f = 0; f < 60 * 60 * 20 && app(e) === AS.MATCH && !shown; f++) {
    e.run(1);
    const h = e.peek('hl_mode');
    if (h === 5 && prev !== 5) {
      stBefore = e.peek('sun_st');
      e.run(40);
      const vm = e.nes.ppu.vramMem;
      let used = new Set(); for (let i = 0; i < 960; i++) used.add(vm[0x2000 + i]);
      if (used.size > 100) okNt = 1;
      runUntil(e, () => e.peek('hl_mode') === 0, 300);
      stAfter = e.peek('sun_st'); shown = 1;
    }
    prev = h;
  }
  check(shown && okNt && stAfter === stBefore + 1, `crépuscule : plan du soleil couchant au changement de côté (image ${okNt ? 'chargée' : 'absente'}), lumière ${stBefore} -> ${stAfter}`);
}
}
if (sec('Version 2.77 : château au crépuscule, victoire sans bandeau')) {
console.log('Version 2.77 : château au crépuscule, victoire sans bandeau');
{
  // château au couchant : pierre dorée ($37/$27), plus la pierre grise qui
  // virait au rose sous l'accentuation rouge
  const e = boot(); startWith(e, { FMT: 0, ENV: 5, COND: 3 }); allCpu(e); e.run(20);
  e.poke('sc_games', 2, 0); e.poke('sc_games', 0, 1);   // (1 set de 6 jeux : 3e jeu, phase 1)
  let sun = false;
  runUntil(e, () => { if (e.peek('hl_mode') === 5) sun = true; return sun && e.peek('hl_mode') === 0; }, 60 * 60 * 6, () => { if (e.peek('cer') >= 4 && e.peek('cer') <= 6) e.poke('cer_skip', 1); });
  e.run(60);   /* (fondu du retour au court terminé) */
  runUntil(e, () => e.peek('hl_mode') === 0 && e.peek('fade_lvl') === 0, 60 * 60 * 3, () => { if (e.peek('cer') >= 4 && e.peek('cer') <= 6) e.poke('cer_skip', 1); });   /* (phase suivante du soleil éventuellement lancée entre-temps) */
  e.run(10);
  const st = e.peek('sun_st'), c = [e.peek('pal_buf', 9), e.peek('pal_buf', 10)];
  check((st === 1 && c[0] === 0x37 && c[1] === 0x27) || (st === 2 && c[0] === 0x27 && c[1] === 0x17), `château au couchant : pierre dorée puis brun orangé (phase ${st}, couleurs ${c.map(x => x.toString(16))})`);
}
{
  // balle de match gagnée : aucun bandeau du score entre le point et la fête
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 1 }); allCpu(e); e.run(20);
  e.poke('sc_sets', 1, 0); e.poke('sc_sets', 0, 1); e.poke('sc_games', 5, 0); e.poke('sc_games', 0, 1);
  let band = 0, done = false, cur = 0;
  for (let f = 0; f < 60 * 60 * 6 && !done; f++) {
    if (e.peek('ms') === 0 && e.peek('sc_points', 0) < 3) { e.poke('sc_points', 3, 0); e.poke('sc_points', 0, 1); }
    if (e.peek('ms') === 0) e.poke('sc_crit', 5);   /* (3.71) balle de match de l'équipe 1, comme le jeu la calcule à la fin de chaque point (score forcé : sinon périmée au premier point) */
    e.run(1);
    /* (3.42 : bandeau à l'écran compté sur le point en cours, retenu seulement si ce point finit le match ; sc_crit décrit déjà le point suivant : un avantage gagné passait pour la balle de match) */
    if (e.peek('ms') === 3 && e.peek('band_vis') === 3) cur++;   /* (à l'écran : état 3 ; 1 et 2 préparent ses rangées hors de l'image) */
    if (e.peek('ms') !== 3 && !e.peek('sc_over')) cur = 0;
    if (e.peek('sc_over')) band = cur;
    if (e.peek('sc_over')) done = true;
  }
  check(done && band === 0, `balle de match gagnée : pas de bandeau du score avant la fête (${band} trame(s), fin ${done})`);
}
{
  // (2.77) second temps du zoom des balles limites : la balle jugée touche
  // la ligne si elle est bonne de justesse, pas si elle est dehors de
  // justesse ; (3.22) vue à l'échelle : ligne de 5 cm et balle de 6,7 cm
  // (15 et 20 px à 3 px par cm), écart entre le bord de la balle et la
  // ligne égal à la distance annoncée (à plat et en perspective)
  const res = [];
  for (const view of [0, 1]) for (const [x, y, want] of [[72, 160, 1], [71, 160, 0], [128, 219, 1], [128, 220, 0], [69, 160, 0]]) {
    const e = boot(); startWith(e, { FMT: 3, REPLAY: 1, VIEW: view }); allCpu(e);
    runUntil(e, () => e.peek('ms') === 0 && e.peek('cer') === 0, 3000); e.run(30);
    const cpu = e.nes.cpu;
    const call = (fn, bank, a = 0) => {
      const st = cpu.toJSON(), b0 = cpu.mem[e.addr('cur_bank')];
      e.nes.mmap.write(0x8000, 6); e.nes.mmap.write(0x8001, bank * 2); e.nes.mmap.write(0x8000, 7); e.nes.mmap.write(0x8001, bank * 2 + 1); cpu.mem[e.addr('cur_bank')] = bank;
      const ret = 0xFFEF; cpu.push(ret >> 8); cpu.push(ret & 255); cpu.REG_ACC = a & 255; cpu.REG_X = a >> 8; cpu.REG_PC = e.addr(fn) - 1;
      for (let n = 0; n < 2e6 && cpu.REG_PC + 1 !== 0xFFF0; n++) cpu.emulate();
      const ax = cpu.REG_ACC | (cpu.REG_X << 8);
      const mem = cpu.mem.slice(); cpu.fromJSON(st); cpu.mem.set(mem);
      e.nes.mmap.write(0x8000, 6); e.nes.mmap.write(0x8001, b0 * 2); e.nes.mmap.write(0x8000, 7); e.nes.mmap.write(0x8001, b0 * 2 + 1); cpu.mem[e.addr('cur_bank')] = b0;
      return ax;
    };
    const X = x * 64 + 32, Y = y * 64 + 32;
    e.poke('bx', X & 255); e.poke('bx', X >> 8, 1); e.poke('by', Y & 255); e.poke('by', Y >> 8, 1);
    const bd = call('bdist_f', 29, (want ? 4 : 0) | 8);
    e.poke('hl_sbd', bd & 255); e.poke('hl_sbd', bd >> 8, 1);
    e.poke('hl_sbx', x); e.poke('hl_sby', y); e.poke('hl_sbin', want); e.poke('hl_quick', 1); e.poke('hl_t', 0); e.poke('rp_done', 0);
    e.poke('hl_mode', 2); e.poke('ms', 5);
    runUntil(e, () => e.peek('hl_c') === 40, 300); e.run(1);
    const vm = e.nes.ppu.vramMem;
    const white = (px, py) => { const t = vm[0x2400 + (py >> 3) * 32 + (px >> 3)], a = t * 16 + (py & 7); const c = ((vm[a] >> (7 - (px & 7))) & 1) | (((vm[a + 8] >> (7 - (px & 7))) & 1) << 1); const at = vm[0x27C0 + (py >> 5) * 8 + (px >> 5)], pal = (at >> ((((py >> 4) & 1) << 2) | (((px >> 4) & 1) << 1))) & 3; const col = c ? vm[0x3F00 + pal * 4 + c] : vm[0x3F00]; return col === 0x30 || col === 0x20; };
    const hor = (bd >> 11) & 1;
    let touch = 0, spr = 0, bmin = 999, bmax = -1;
    for (let k = 32; k < 41; k++) { const sy = e.peek('oam_buf', k * 4) + 1, t = e.peek('oam_buf', k * 4 + 1), sx = e.peek('oam_buf', k * 4 + 3);
      for (let j = 0; j < 8; j++) for (let i = 0; i < 8; i++) { const a = 0x1000 + t * 16 + j; if (((vm[a] >> (7 - i)) & 1) | ((vm[a + 8] >> (7 - i)) & 1)) { spr++; const q = hor ? sy + j : sx + i; bmin = Math.min(bmin, q); bmax = Math.max(bmax, q); if (white(sx + i, sy + j)) touch++; } } }
    let lmin = 999, lmax = -1;
    for (let q = 0; q < 240; q++) if (hor ? white(200, q) : white(q, 60)) { lmin = Math.min(lmin, q); lmax = Math.max(lmax, q); }
    const cm = (bd >> 14) === 2 || (bd & 0x400) ? 0 : bd & 0x3FF, S = cm <= 27 ? 3 : cm <= 45 ? 2 : 1;   /* (touchée : bits 0-9, la part recouverte, pas des cm) */
    const gap = want ? 0 : (bmin > lmax ? bmin - lmax - 1 : lmin - bmax - 1);
    const okGap = want || Math.abs(gap - cm * S) <= 1;
    res.push({ view, x, y, want, touch, spr, gap, cm, lw: lmax - lmin + 1, bw: bmax - bmin + 1, ok: spr > 40 && lmax - lmin + 1 === 5 * S && bmax - bmin + 1 >= Math.floor(6.7 * S) - 1 && (want ? touch > 0 : touch === 0) && okGap });
  }
  check(res.every(r => r.ok), `balles limites, vue à l'échelle : bonne = la balle touche la ligne, dehors = écart égal à la distance annoncée (${res.map(r => `${r.view ? 'persp' : 'plat'} ${r.x},${r.y} ${r.want ? 'bonne' : `dehors ${r.cm} cm, ${r.gap} px`}${r.ok ? '' : ` (ÉCHEC : ligne ${r.lw} px, balle ${r.bw} px, ${r.spr} pixels, contact ${r.touch})`}`).join(' ; ')})`);
}
}
if (sec('Version 2.77 : compétition à 4 joueurs')) {
console.log('Version 2.77 : compétition à 4 joueurs');
{
  // (2.79) lieux : château (bannières et flammes qui vacillent), parc
  // (feuilles qui tombent), court Margaux (rose selon la surface), salle (la
  // nuit devient une soirée, panneaux allumés)
  const run = (opts, frames) => { const e = boot(); startWith(e, Object.assign({ FMT: 3, REPLAY: 0 }, opts)); allCpu(e); return e; };
  const c = run({ ENV: 5 }); const fl = new Set(); let inRally = new Set(); for (let f = 0; f < 3000 && fl.size < 2; f++) { c.run(1); if (c.peek('hl_mode')) continue; if (c.peek('ms') === 2) inRally.add(c.peek('pal_buf', 11)); else fl.add(c.peek('pal_buf', 11)); }   /* (2.79a : entre les échanges seulement) */
  const pk = run({ ENV: 6 }); let leaves = 0;
  for (let f = 0; f < 3000 && !leaves; f++) { pk.run(1); if (pk.peek('hl_mode') || pk.peek('ms') === 2) continue; const o = pk.addr('oam_buf'); for (let i = 0; i < 64; i++) { const y = pk.nes.cpu.mem[o + i * 4], t = pk.nes.cpu.mem[o + i * 4 + 1], x = pk.nes.cpu.mem[o + i * 4 + 3]; if (t === 5 && y < 240 && (x < 40 || x > 216)) leaves++; } }
  const mg = [0, 3].map(s => run({ ENV: 4, SURF: s }).peek('pal_buf', 1));
  const h = run({ ENV: 2, COND: 1 });
  check(fl.has(0x16) && fl.has(0x26) && inRally.size <= 1 && leaves >= 3 && mg[0] === 0x15 && mg[1] === 0x05 && h.peek('pal_buf', 10) === 0x3A && h.peek('pal_buf', 9) === 0x2D,
    `lieux : château ${[...fl].map(v => v.toString(16))}, feuilles du parc ${leaves}, court Margaux ${mg.map(v => v.toString(16))}, salle en soirée ${h.peek('pal_buf', 10).toString(16)}`);
}
{
  // (2.80) petites animations des lieux : flashs (stade, salle), papillons
  // (club nudiste), cœurs (court Margaux), oiseaux (château), écureuil
  // (parc) ; tuiles 4 et 8 propres au lieu, jamais pendant l'échange ; sous
  // la pluie, la goutte reste la goutte
  const res = [];
  for (const env of [0, 1, 2, 3, 4, 5, 6]) {   /* (2.83 : club, vol de petits oiseaux) */
    const e = boot(); if (env === 3) e.poke('nude_unlocked', 1);
    startWith(e, { ENV: env, FMT: 3, REPLAY: 0 }); allCpu(e);
    const o = e.addr('oam_buf'), m = e.nes.cpu.mem; let seen = 0, inRally = 0;
    for (let f = 0; f < 4000 && seen < 3; f++) {
      e.run(1); if (e.peek('hl_mode')) continue;
      let c = 0; for (let i = 0; i < 64; i++) { const t = m[o + i * 4 + 1]; if ((t === 4 || t === 8) && m[o + i * 4] < 239) c++; }
      if (e.peek('ms') === 2) inRally += c; else if (c) seen++;
    }
    const v = e.nes.ppu.vramMem, r = e.nes.rom.rom[2]; let diff = 0; for (let i = 0; i < 16; i++) if (v[0x1040 + i] !== r[0x1040 + i]) diff++;
    res.push({ env, seen, inRally, diff });
  }
  const w = boot(); startWith(w, { ENV: 0, COND: 2, FMT: 3 }); w.run(30);
  let rainOk = true; for (let i = 0; i < 16; i++) if (w.nes.ppu.vramMem[0x1040 + i] !== w.nes.rom.rom[2][0x1040 + i]) rainOk = false;
  check(res.every(r => r.seen >= 3 && r.inRally === 0 && r.diff > 0) && rainOk,
    `petites animations des lieux, hors échange seulement : ${res.map(r => `${r.env}:${r.seen}/${r.inRally}/${r.diff}`).join(' ')} ; pluie : goutte intacte ${rainOk}`);
}
{
  // (2.77i) FACILE : puissance de l'ordinateur bornée à 0 (une tactique ou un
  // style négatifs donnaient 254 : balles très hautes et rapides, dehors ou
  // dans le filet, plusieurs fois de suite)
  const e = boot(); startWith(e, { FMT: 3, LEVEL: 0 }); allCpu(e);
  const c = e.addr('cfg'); for (let i = 0; i < 2; i++) e.nes.cpu.mem[c + CFG.LEVEL + i] = 0;
  let hits = 0, bad = 0, ph = e.peek('hitter_p');
  for (let f = 0; f < 60 * 60 * 4 && app(e) === AS.MATCH; f++) {
    e.run(1);
    const hp = e.peek('hitter_p');
    if (e.peek('b_live') && hp !== ph && !e.peek('b_serve')) { hits++; if (e.peek('sh_power') > 100 || e.peek('sh_grav') > 20) bad++; }
    ph = hp;
  }
  check(hits > 50 && bad === 0, `FACILE : aucune frappe à puissance débordée (${bad} sur ${hits})`);
}
{
  // (2.77i) saison, Grand Martinot : page 3, l'arborescence du tournoi en
  // cours ; ouverture du tournoi sur cette page ; GAUCHE/DROITE entre les 3 pages
  const brk = (e, y0, y1) => { const vm = e.nes.ppu.vramMem; let n = 0; for (let y = y0; y <= y1; y++) for (let x = 0; x < 32; x++) if (vm[0x2000 + y * 32 + x] === 0xA9) n++; return n; };
  const out = [];
  for (const [ct, want] of [[5, 15], [3, 7]]) {
    const e = boot(); toMenu(e); setOpts(e, { MODE: MODE.COMP, COMP: ct, TYPE: 0, CPART: 0, P1: 0, FMT: 3 }); e.tap('START');
    runUntil(e, () => scr(e) === SS.COMP || scr(e) === 10, 1500); skipIntro(e); e.run(30);   /* (3.74 : l'image du tournoi d'abord) */
    const pg0 = e.peek('c_pg'), n0 = brk(e, 8, 23);
    e.tap('LEFT'); e.run(30); const t1 = e.text(3, 10, 10);
    e.tap('LEFT'); e.run(30); const pg2 = e.peek('c_pg');
    e.tap('RIGHT'); e.run(30); e.tap('RIGHT'); e.run(30); const n3 = brk(e, 8, 23);
    out.push({ ct, ok: pg0 === 2 && n0 === want && t1 === 'CLASSEMENT' && pg2 === 0 && n3 === want, pg0, n0, t1, pg2, n3 });
  }
  check(out.every(o => o.ok), `saison et Grand Martinot : tableau du tournoi en cours à l'ouverture, 3 pages (${JSON.stringify(out)})`);
}
{
  // (2.77h) en passant le mode à COMPETITION, la ligne s'appelle tout de suite JOUEURS
  const e = boot(); toMenu(e); setOpts(e, { MODE: MODE.TEAM, TYPE: 0, CPART: 0 }); e.tap('B'); e.run(5); toMenu(e);
  e.tap('DOWN'); e.run(5); e.tap('RIGHT'); e.run(10); e.tap('RIGHT'); e.run(60);
  const r = rowOf(e, O.CPART), lbl = r >= 0 ? e.text(3, menuY(e, r), 7) : '';
  check(e.peek('opt_val', O.MODE) === MODE.COMP && lbl === 'HUMAINS', `réglages : passage en compétition, ligne « ${lbl} » aussitôt`);
}
{
  // réglages : ligne JOUEURS (1 à 4) en compétition en simple ; TON JOUEUR pour
  // chacun ; tableau : les 4 joueurs répartis dans les quarts ; à tour de rôle
  // (manettes 1, 2, 1, 2), matchs entre joueurs humains à deux manettes,
  // enregistrés pour les deux ; à la fin, le mieux classé (podium)
  const e = boot(); e.customSkip = false; toMenu(e);
  setOpts(e, { MODE: MODE.COMP, COMP: 0, TYPE: 0, CPART: 3, P1: 0, P2: 1, FMT: 3 }); e.tap('B'); e.run(5); toMenu(e);   // (lignes refaites)
  const lbl = rowOf(e, O.CPART) >= 0 ? e.text(3, menuY(e, rowOf(e, O.CPART)), 7) : '';
  e.tap('START'); e.run(30);
  const pages = [];
  for (let k = 0; k < 5 && scr(e) === SS.CUSTOM; k++) { pages.push(e.text(4, 5, 20).replace(/\0/g, ' ').trim()); e.tap('START', (k & 1) ? 2 : 1); e.run(30); }   // (3.75 : joueurs 2 et 4 à la manette 2)
  runUntil(e, () => scr(e) === SS.COMP, 600); skipIntro(e);
  const hum = [0, 1, 2, 3].map(k => e.peek('hum_e', k));
  const log = [];
  for (let m = 0; m < 12 && scr(e) === SS.COMP; m++) {
    const me = e.peek('c_me'), st = e.peek('c_stage');
    toMatch(e);
    if (app(e) !== AS.MATCH) break;
    const c = e.addr('cfg');
    log.push(`J${me + 1}t${st}:${e.nes.cpu.mem[c + 2]}${e.nes.cpu.mem[c + 3]}`);
    e.poke('sc_winner', 0); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 2);
    runUntil(e, () => app(e) === AS.SCREENS, 120); e.run(20); e.tap('A'); e.run(40); skipIntro(e);
  }
  skipWide(e);
  const want = 'J1t0:02 J2t0:12 J3t0:02 J4t0:12 J1t1:01 J2t1:10 J1t2:01';
  const ranks = [0, 1, 2, 3].map(k => e.peek('os_rk', k)).join('');
  check(lbl === 'HUMAINS' && pages.length === 4 && pages[3].startsWith('JOUEUR 4 : MANETTE 2') && hum.join() === '0,4,2,6' &&
        log.join(' ') === want && scr(e) === SS.COMP_END && e.peek('c_rank') === 1 && ranks === '1233',
    `4 joueurs : ligne ${lbl}, ${pages.length} pages TON JOUEUR, inscrits ${hum}, tours ${log.join(' ')}, rangs ${ranks}, écran ${scr(e)}`);
}
}
if (sec('Version 2.76 : parcours, tirage, fin de set, compétition à deux')) {
console.log('Version 2.76 : parcours, tirage, fin de set, compétition à deux');
{
  // pages de choix après les réglages : joueurs (affiche VS), puis le court :
  // lieu, surface et météo sur la même page (2.77), HAUT/BAS pour la ligne
  const e = boot(); e.pickSkip = false; toMenu(e); setOpts(e, { MODE: MODE.P1, P1: 0, P2: 1, ENV: 0, SURF: 0, COND: 0 });
  check(rowOf(e, O.P1) < 0 && rowOf(e, O.SURF) < 0 && rowOf(e, O.ENV) < 0 && rowOf(e, O.COND) < 0, 'réglages : plus de lignes joueurs, lieu, surface, météo');
  e.tap('START'); runUntil(e, () => scr(e) === SS.PICK, 60); e.run(40);
  const t1 = e.text(3, 2, 10);
  e.tap('RIGHT'); e.run(40);
  const p1 = e.peek('opt_val', O.P1);
  e.tap('A'); e.run(40); const t2 = e.text(3, 2, 14);
  e.tap('A'); e.run(30); const rows = [1, 2, 3].map(y => e.text(2, y, 28));
  e.tap('RIGHT'); e.run(30); const env = e.peek('opt_val', O.ENV);
  e.tap('DOWN'); e.run(4); const cur = e.text(2, 2, 2);
  e.tap('RIGHT'); e.run(30); const surf = e.peek('opt_val', O.SURF);
  e.tap('DOWN'); e.tap('RIGHT'); e.run(30); const cond = e.peek('opt_val', O.COND), emph = e.peek('ppu_emph');
  e.tap('RIGHT'); e.run(30); const cond2 = e.peek('opt_val', O.COND), rain = e.peek('cfg', 0) >= 0 && [...Array(64).keys()].filter(i => e.peek('oam_buf', i * 4 + 1) === 4 && e.peek('oam_buf', i * 4) < 0xF0).length;
  e.tap('B'); e.run(40); const back = e.text(3, 2, 14);
  e.tap('A'); e.run(30);
  e.tap('START'); runUntil(e, () => scr(e) === SS.PRESENT, 120);
  check(t1 === 'TON JOUEUR' && p1 !== 0 && p1 !== 1 && t2.startsWith('TON ADVERSAIRE') && rows[0].includes('LIEU') && rows[1].includes('SURFACE') && rows[2].includes('METEO') &&
    env === 1 && cur.includes('>') && surf === 1 && cond === 1 && cond2 === 2 && rain >= 5 && back.startsWith('TON ADVERSAIRE') && scr(e) === SS.PRESENT && e.peek('cfg', 0) >= 0,
    `pages : joueur (${p1}), adversaire, puis le court : lieu (${env}), surface (${surf}), météo (nuit ${cond}, pluie ${cond2} : ${rain} gouttes) sur la même page ; B revient, START valide (« ${rows.map(r => r.trim()).join(' / ')} »)`);
  void emph;
}
{
  // tirage au sort : devant l'arbitre, le gagnant (humain) choisit sur le bandeau
  const e = boot(); e.cerSkip = false; e.tossSkip = false; toMenu(e); setOpts(e, { MODE: MODE.P1, FMT: 0 }); e.tap('START');
  passCustom(e); runUntil(e, () => scr(e) === SS.PRESENT, 120); e.run(10); e.tap('A'); runUntil(e, () => app(e) === AS.MATCH, 100);
  const c = e.addr('cfg'); e.nes.cpu.mem[c + CFG.CTRL + 1] = 0;   // (les deux joueurs à la manette 1 : le gagnant est humain)
  let atNet = false, band = false;
  runUntil(e, () => { if (e.peek('cer') === 3 && Math.abs((e.peek('ply', 0) | (e.peek('ply', 1) << 8)) / 64 - 132) < 20) atNet = true; return e.peek('cer') === 11 && e.peek('band_vis') === 3; }, 900);
  const nt1 = (y) => String.fromCharCode(...e.nes.ppu.vramMem.slice(0x2400 + y * 32 + 2, 0x2400 + y * 32 + 30));
  band = e.peek('band_vis') === 3 && nt1(26).includes('GAGNE LE TIRAGE');
  const w = e.peek('sc_server');
  e.tap('B'); e.run(20); const q2 = nt1(27);                       // le gagnant choisit le côté
  e.tap('A'); e.run(20); const q4 = nt1(27);                       // EN HAUT
  const topOk = (((w & 1) ^ e.peek('sc_swap')) === 1);
  e.tap('A');                                                      // le perdant sert
  runUntil(e, () => e.peek('cer') === 13 && e.peek('band_vis') === 3, 400); e.run(10);
  const rc = nt1(26), rc2 = nt1(27); e.run(120); const waits = e.peek('cer') === 13;
  e.tap('A'); runUntil(e, () => e.peek('cer') === 0, 60);
  check(atNet && band && q2.includes('EN HAUT') && q4.includes('RECEVOIR') && topOk && e.peek('sc_server') === (w ^ 1) && e.peek('ms') === 0,
    `tirage : au filet, « GAGNE LE TIRAGE » ; le gagnant choisit le côté (EN HAUT), le perdant sert (« ${q2.trim()} », « ${q4.trim()} »)`);
  check(rc.includes('SERT EN') && rc2.includes('RECEVRA') && rc2.includes('A : JOUER') && waits, `récapitulatif avant le service (« ${rc.trim()} », « ${rc2.trim()} »), attend A`);
}
{
  // fin de set : les joueurs s'assoient, bandeau du set, puis l'écran du set ;
  // au retour, ils repartent des chaises
  const e = boot(); e.cerSkip = false; startWith(e, { FMT: 1, REPLAY: 0 }); allCpu(e);
  e.poke('sc_games', 5, 0); e.poke('sc_points', 3, 0); e.poke('sc_points', 0, 1);   /* (5 jeux à 0 et balle de set : la fin du set vient vite ; les échanges sont longs) */
  let st = 0, seated = false, toScreen = false;
  runUntil(e, () => { if (e.peek('brk_pend') && e.peek('st_t') === 8) st = 1; if (e.peek('cer') === 5 && e.peek('brk_pend')) seated = true; return app(e) === AS.SCREENS && scr(e) === SS.SETBREAK; }, 60 * 60 * 15,
    () => { if (e.peek('cer') === 1 || e.peek('cer') === 2 || e.peek('cer') === 3 || e.peek('cer') === 11) e.poke('cer_skip', 1); });
  toScreen = scr(e) === SS.SETBREAK && e.text(25, 6, 5) === 'MATCH';   /* (3.78 : en-tête du tableau des sets) */
  e.run(30); e.tap('A'); runUntil(e, () => app(e) === AS.MATCH, 60); e.run(2);
  check(st && seated && toScreen && e.peek('cer') === 6, `fin de set : bandeau du set (${st}), assis (${seated}), écran du set (${toScreen}), retour aux places depuis les chaises (cer ${e.peek('cer')})`);
}
{
  // (2.77) avec un joueur humain, le bandeau du set attend un appui avant
  // l'écran du set
  const e = boot(); e.cerSkip = false; e.bandSkip = false; startWith(e, { FMT: 1, REPLAY: 0 }); allCpu(e);
  runUntil(e, () => e.peek('ms') === 2, 3000, () => { if ([1, 2, 3, 11, 13].includes(e.peek('cer'))) e.poke('cer_skip', 1); });
  e.poke('cer_skip', 0); e.poke('sc_games', 5, 0); e.poke('sc_games', 0, 1); e.poke('sc_points', 3, 0); e.poke('sc_points', 0, 1);
  const shown = runUntil(e, () => e.peek('cer') === 5 && e.peek('brk_pend') === 1 && e.peek('st_t') === 8, 60 * 60 * 6,
    () => { if (e.peek('ms') === 0 && !e.peek('cer') && e.peek('sc_set_no') === 0) { e.poke('sc_games', 5, 0); e.poke('sc_games', 0, 1); e.poke('sc_points', 3, 0); e.poke('sc_points', 0, 1); } });   /* (2.98 : balle de set remise à chaque service, quel que soit le tirage) */
  // (4.00) les deux lignes du bandeau centrées : autant de cases vides de chaque côté (à une près)
  const cen = [14, 15].map(r => { const a = Array.from(e.nes.ppu.vramMem.slice(0x2400 + r * 32, 0x2400 + r * 32 + 32)); let i = 0, j = 31; while (i < 32 && !a[i]) i++; while (j > 0 && !a[j]) j--; return { t: String.fromCharCode(...a.slice(i, j + 1)), d: i - (31 - j) }; });
  check(cen.every(c => c.d >= -1 && c.d <= 1) && /SET/.test(cen[0].t) && /^POUR /.test(cen[1].t), `bandeau du set centré : « ${cen[0].t} » (écart ${cen[0].d}), « ${cen[1].t} » (écart ${cen[1].d})`);
  e.poke('cfg', 0, CFG.CTRL);                     /* (un joueur prend la manette) */
  e.run(300);
  const waits = e.peek('cer') === 5 && e.peek('brk_pend') === 1 && app(e) === AS.MATCH;
  e.tap('A'); runUntil(e, () => app(e) === AS.SCREENS && scr(e) === SS.SETBREAK, 300);
  check(shown && waits && scr(e) === SS.SETBREAK, `fin de set avec un joueur : le bandeau du set attend l'appui (${shown}, ${waits}), puis l'écran du set (${scr(e)})`);
}
{
  // compétition à deux joueurs humains : chacun ses matchs, puis la finale à deux manettes
  const e = boot(); startWith(e, { MODE: MODE.COMP, COMP: 0, TYPE: 0, CPART: 1, P1: 0, P2: 5, FMT: 3 });
  skipIntro(e);
  const seq = []; let duo = 0;
  for (let m = 0; m < 8 && scr(e) === SS.COMP; m++) {
    seq.push(e.peek('c_me'));
    toMatch(e);
    if (app(e) !== AS.MATCH) break;
    const c = e.addr('cfg');
    if (e.nes.cpu.mem[c + CFG.CTRL] !== 2 && e.nes.cpu.mem[c + CFG.CTRL + 1] !== 2) duo++;
    e.poke('sc_winner', 0); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 2);
    runUntil(e, () => app(e) === AS.SCREENS, 60); e.run(20);
    e.tap('A'); e.run(40); skipIntro(e);
  }
  skipWide(e);
  check(e.peek('hum_e', 1) === 4 && seq.join('') === '01010' && duo === 1 && scr(e) === SS.COMP_END && e.peek('c_rank') === 1,
    `compétition à deux : tours ${seq.join('')} (0 joueur 1, 1 joueur 2), finale à deux manettes (${duo}), podium`);
}
}
if (sec('Version 2.98 : filet et salle en perspective')) {
console.log('Version 2.98 : filet et salle en perspective');
{
  // filet en perspective : un tremblement interrompu pendant la copie de ses
  // tuiles ne laisse plus de tuile « secouée » jusqu'au contact suivant
  const e = boot(); startWith(e, { FMT: 3, VIEW: 1, ENV: 0, REPLAY: 0 }); allCpu(e); e.run(60);
  const vm = e.nes.ppu.vramMem, nt = (x, y) => vm[0x2000 + y * 32 + x];
  const all = new Set(); for (let y = 14; y < 18; y++) for (let x = 6; x < 26; x++) all.add(nt(x, y));
  const ref = {}; for (const t of all) ref[t] = vm.slice(t * 16, t * 16 + 16).join();
  /* (3.12) seulement les tuiles que le filet redessine (repérées en le
     secouant une fois) : les petits spectateurs voisins, qui suivent la
     balle du regard, changeaient aussi et faisaient échouer le test au gré
     du déroulé du match */
  const set = new Set(), rb = e.nes.rom.rom[16], pa = e.addr('persp_net') - 0x8000, pn = (rb[pa] | (rb[pa + 1] << 8)) - 0x8000;   /* (lieu 0 : stade ; banque 16) */
  for (let k = 0; k < rb[pn]; k++) { const t = rb[pn + 1 + k * 33]; if (all.has(t)) set.add(t); }
  let seed = 7, run = 0, worst = 0, natc = 0;
  for (let f = 0; f < 60 * 60 * 2 && app(e) === AS.MATCH && !e.peek('sc_over') && e.peek('ms') !== 4; f++) {   /* (3.12 : jusqu'à la fin du match ; la fête redessine aussi ces tuiles) */
    seed = (seed * 1103515245 + 12345) & 0x7fffffff;
    if (seed % 97 === 0) { e.poke('net_shake', 14); run = 0; }   /* (durée comptée depuis le dernier contact) */
    const ns0 = e.peek('net_shake'), bt0 = e.peek('band_t');
    e.run(1);
    if (e.peek('net_shake') > ns0) { run = 0; ++natc; }   /* (3.46 : contact réel de la balle avec le filet pendant le tremblement : la durée repart aussi de là ; 43 trames sinon) */
    const d = [...set].some(t => vm.slice(t * 16, t * 16 + 16).join() !== ref[t]);
    run = d && !e.peek('hl_mode') && !e.peek('rp_pending') ? run + (e.peek('band_t') !== bt0 ? 0 : 1) : 0;   /* (3.46 : pas les trames où le bandeau du score monte : il prend le tampon du VBlank, le filet ne recopie alors qu'une tuile toutes les deux trames et finit après lui ; 43 trames en tout, dont 30 de bandeau, quand un contact tombait à la fin du point) */ worst = Math.max(worst, run);   /* (3.43 : la vidéo de contestation, zoom sur la trace, existe aussi sans ralentis : hors du compte) */
  }
  check(set.size >= 4 && worst > 0 && worst <= 40, `filet en perspective : ${set.size} tuiles du filet, revenues au repos en ${worst} trames au plus (${natc} contact(s) de la balle)`);
}
{
  // (3.04) salle en perspective : tribune pleine jusqu'à la rambarde, comme
  // au stade (plus le modèle à plat), traversée de bandeaux lumineux
  const e = boot(); startWith(e, { FMT: 3, VIEW: 1, ENV: 2, REPLAY: 0 }); allCpu(e); e.run(30);
  const vm = e.nes.ppu.vramMem, nt = (x, y) => vm[0x2000 + y * 32 + x];
  const band = [0, 1, 2].every(x => nt(x, 4) === nt(0, 4)) && [29, 30, 31].every(x => nt(x, 4) === nt(31, 4));
  const crowd = new Set(); for (let y = 6; y < 10; y++) for (let x = 0; x < 4; x++) crowd.add(nt(x, y));
  check(band && crowd.size >= 4, `salle en perspective : bandeau lumineux en haut de tribune (${band}), public sur toute la tribune (${crowd.size} dessins)`);
}
}
if (sec('Version 3.00 : service varié')) {
console.log('Version 3.00 : service varié');
{
  // l'ordinateur varie l'effet (à plat, coupé), la cible (extérieur, corps,
  // T) et la profondeur (courts près du filet)
  const e = boot(); startWith(e, { FMT: 1, REPLAY: 0 }); allCpu(e);
  const spin = new Set(), side = new Set(); let short = 0, n = 0, pms = 0, wait = 0;
  runUntil(e, () => n >= 40 || app(e) !== AS.MATCH, 60 * 60 * 20, () => {
    if (e.peek('cer') >= 1 && e.peek('cer') <= 13) e.poke('cer_skip', 1);
    const ms = e.peek('ms');
    if (pms === 1 && ms === 2) { wait = 1; spin.add(e.peek('bspin')); }
    if (wait && e.peek('bounces') >= 1) {
      const by = e.peekS16('by') >> 6, bx = e.peekS16('bx') >> 6, d = Math.abs(by - 132), x = Math.abs(bx - 128);
      if (d < 30) short++; side.add(x < 14 ? 'T' : x < 34 ? 'corps' : 'ext'); wait = 0; n++;
    }
    pms = ms;
  });
  check(n >= 30 && spin.has(0) && spin.has(2) && side.size === 3 && short >= 2,   /* (3.46 : 30 services au moins, le match pouvant finir avant le 40e) */ `ordinateur : ${n} services, effets [${[...spin]}], cibles [${[...side]}], ${short} courts`);
}
{
  // le joueur : BAS au moment de frapper = service court, rien = milieu du carré, HAUT = long
  const land = {};
  for (const dirn of ['DOWN', '', 'UP']) {
    const e = boot(); e.bandSkip = false; startWith(e, { FMT: 3, REPLAY: 0 });
    const c = e.addr('cfg'); e.nes.cpu.mem[c + CFG.CTRL + 1] = 2;
    const ds = [];
    for (let k = 0; k < 4; k++) {
      runUntil(e, () => e.peek('ms') === 0 && e.peek('sc_server') === 0 && !e.peek('cer') && !e.peek('band_hold'), 60 * 60 * 3, () => { if (e.peek('band_hold') && e.peek('band_vis')) e.tap('A', 1, 1, 0);   /* (4.00 : seulement le bandeau à l'écran ; avant, des appuis répétés sont un martèlement) */ if (e.peek('sc_server') !== 0) e.poke('sc_server', 0); });
      if (dirn) e.down(dirn); e.tap('A', 1, 3, 0);   /* (3.10 : appui de 3 trames, comme un joueur ; un appui d'une seule trame peut tomber entre deux lectures de la manette quand une trame est rattrapée) */
      runUntil(e, () => e.peek('ms') === 1 && e.peekS16('bvz') <= 0, 200);
      e.tap('A', 1, 1, 0); if (dirn) e.up(dirn);
      if (runUntil(e, () => e.peek('bounces') >= 1 || e.peek('ms') === 3, 200)) ds.push(Math.abs((e.peekS16('by') >> 6) - 132));
      runUntil(e, () => e.peek('ms') === 0, 2000, () => { if (e.peek('band_hold') && e.peek('band_vis')) e.tap('A', 1, 1, 0);   /* (4.00 : seulement le bandeau à l'écran ; avant, des appuis répétés sont un martèlement) */ });
    }
    land[dirn] = ds;
  }
  const avg = (a) => a.reduce((x, y) => x + y, 0) / Math.max(1, a.length);
  check(land.DOWN.length >= 3 && land[''].length >= 3 && land.UP.length >= 3 && avg(land.DOWN) + 5 < avg(land['']) && avg(land['']) + 5 < avg(land.UP),
    `joueur : service court avec BAS (${land.DOWN.join(', ')} px du filet), milieu sans direction (${land[''].join(', ')}), long avec HAUT (${land.UP.join(', ')})`);
}
}
if (sec('Version 3.02 : entraînement sans adversaire')) {
console.log('Version 3.02 : entraînement sans adversaire');
{
  // exercice sans adversaire : la page TON JOUEUR ne montre plus d'adversaire,
  // et aucune page TON ADVERSAIRE ; joueur fixe : on peut le choisir
  const seen = {};
  for (const ex of [0, 6]) {
    const e = boot(); toMenu(e); setOpts(e, { MODE: MODE.TRAIN, EX: ex }); e.tap('DOWN'); e.tap('UP'); e.run(10);
    e.pickSkip = false; e.run(1); e.tap('START'); runUntil(e, () => scr(e) === SS.PICK, 120); e.run(40);
    const tx = (x, y, n) => e.text(x, y, n).replace(/\0/g, ' ').trim();
    /* (4.02) sans adversaire, le joueur et le titre sont centrés : lus sur toute la rangée */
    const contre = tx(0, 11, 32).includes('CONTRE') ? 'CONTRE' : '', right = tx(22, 18, 10);
    const titles = [tx(3, 2, 24)];
    for (let k = 0; k < 4 && app(e) === AS.SCREENS; k++) { e.tap('A'); e.run(40); if (app(e) === AS.SCREENS && scr(e) === SS.PICK) titles.push(tx(3, 2, 24)); }
    seen[ex] = { contre, right, titles };
  }
  check(seen[0].contre === '' && seen[0].right === '' && !seen[0].titles.includes('TON ADVERSAIRE') && seen[6].contre === 'CONTRE' && seen[6].titles.includes('TON ADVERSAIRE'),
    `entraînement : sans adversaire, page sans « CONTRE » ni adversaire (${JSON.stringify(seen[0])}) ; joueur fixe, adversaire à choisir (${JSON.stringify(seen[6].titles)})`);
}
}
if (sec('Version 3.02 : coups')) {
console.log('Version 3.02 : coups');
{
  // coupé armé : plus long et plus vif que le coupé lâché aussitôt
  // (entraînement, balles lancées par la machine)
  const aim = {};
  for (const lead of [20, 140]) {
    const e = boot(); e.pickSkip = true; e.customSkip = true; toMenu(e);
    setOpts(e, { MODE: MODE.TRAIN, EX: 0 }); e.tap('DOWN'); e.tap('UP'); e.run(10); e.tap('START');
    runUntil(e, () => app(e) === AS.MATCH, 900);
    let st = 0, ph = e.peek('hitter');
    runUntil(e, () => aim[lead] !== undefined, 60 * 60, () => {
      const dy = Math.abs((e.peekS16('by') >> 6) - (e.peekS16('ply') >> 6));
      if (st === 0 && e.peek('ms') === 2 && e.peek('hitter') === 1 && dy < lead) { e.down('B'); st = 1; }
      if (st === 1 && dy < 12) { e.up('B'); st = 2; }
      const h = e.peek('hitter');
      if (h === 0 && ph === 1 && e.peek('last_shot') === 1 && !e.peek('hit_perf')) aim[lead] = [Math.abs(e.peekS16('land_y') - 132), e.peek('sh_speed')];
      if (e.peek('ms') !== 2) st = 0;
      ph = h;
    });
  }
  check(aim[20] && aim[140] && aim[140][0] >= aim[20][0] + 8 && aim[140][1] > aim[20][1], `coupé armé plus long et plus vif (lâché aussitôt : ${aim[20]}, armé : ${aim[140]} ; profondeur visée, vitesse)`);
}
{
  // ordinateur : frappes à plat et coups sans direction (au centre)
  const e = boot(); startWith(e, { FMT: 1, REPLAY: 0 }); allCpu(e);
  let flat = 0, centre = 0, n = 0, prh = 0;
  runUntil(e, () => n >= 150 || app(e) !== AS.MATCH, 60 * 60 * 25, () => {
    if (e.peek('cer') >= 1 && e.peek('cer') <= 13) e.poke('cer_skip', 1);
    const rh = e.peek('rally_hits');
    if (rh > prh && rh >= 2) { n++; if (e.peek('last_shot') === 4) flat++; if (!e.peek('last_aim')) centre++; }
    prh = rh;
  });
  check(n >= 150 && flat > 0 && centre > 0, `ordinateur : ${n} frappes, dont ${flat} à plat et ${centre} sans direction`);
}
}
if (sec('Version 3.03 : pas vers la balle')) {
console.log('Version 3.03 : pas vers la balle');
{
  // portée ±22 px ; au-delà de 15 px, le joueur glisse vers la balle : presque
  // plus de frappe avec la balle loin de la raquette
  const e = boot(); startWith(e, { FMT: 1, REPLAY: 0 }); allCpu(e);
  let n = 0, far = 0, max = 0, prh = 0, bx = 0;
  runUntil(e, () => n >= 200 || app(e) !== AS.MATCH, 60 * 60 * 25, () => {
    if (e.peek('cer') >= 1 && e.peek('cer') <= 13) e.poke('cer_skip', 1);
    const rh = e.peek('rally_hits');
    if (rh > prh && rh >= 2) { const p = e.peek('hitter_p'), d = Math.abs(bx - (e.peekS16('plx', p * 2) >> 6)); n++; if (d >= 18) far++; if (d > max) max = d; }
    prh = rh; bx = e.peekS16('bx') >> 6;
  });
  /* (3.28 : 8 % au plus ; mesuré sur 4 tirages : 4,5 à 7 %, selon le hasard de l'échange ; la portée, 22 px, reste la vraie limite) */
  check(n >= 200 && far * 100 <= n * 8 && max <= 23, `${n} frappes : ${far} avec la balle à 18 px ou plus du joueur (au plus ${max} px)`);
}
}
if (sec('Version 3.05 : marque au sol')) {
console.log('Version 3.05 : marque au sol');
{
  // option MARQUE : une balle décisive près d'une ligne laisse sa marque au
  // sol jusqu'au service suivant ; option NON : jamais
  const res = {};
  for (const mk of [1, 0]) {
    const e = boot(); startWith(e, { FMT: 1, REPLAY: 0, MARK: mk }); allCpu(e);
    let shown = 0, near = 0, cleared = true, pts = 0, pms = 0;
    runUntil(e, () => pts >= 40 || app(e) !== AS.MATCH, 60 * 60 * 20, () => {
      if (e.peek('cer') >= 1 && e.peek('cer') <= 13) e.poke('cer_skip', 1);
      const ms = e.peek('ms');
      if (pms === 2 && ms === 3) pts++;
      if (e.peek('mk_on') && ms === 3) shown++;
      if (e.peek('mk_on') && ms === 2) cleared = false;
      pms = ms;
    });
    res[mk] = { shown, cleared, pts };
  }
  check(res[1].shown > 0 && res[1].cleared && res[0].shown === 0, `marque au sol : affichée près des lignes avec l'option (${res[1].shown} trames sur ${res[1].pts} points), effacée au service suivant (${res[1].cleared}), jamais sans l'option (${res[0].shown})`);
}
}
if (sec('Version 3.07 : lancer non frappé')) {
console.log('Version 3.07 : lancer non frappé');
{
  // le joueur ferme le bandeau, lance la balle sans la frapper : elle retombe,
  // le bandeau ne revient pas
  const e = boot(); e.bandSkip = false; startWith(e, { FMT: 3, REPLAY: 0 });
  const c = e.addr('cfg'); e.nes.cpu.mem[c + CFG.CTRL + 1] = 2;
  e.poke('st_first_tot', 1, 0);                               /* (pas le premier service du match : bandeau attendu) */
  let ok = runUntil(e, () => e.peek('ms') === 0 && !e.peek('cer') && e.peek('sc_server') === 0 && (e.peek('hl_flags') & 4), 60 * 60 * 3, () => { if (e.peek('sc_server') !== 0) e.poke('sc_server', 0); });
  e.tap('A', 1, 1, 0); e.run(10);                              /* ferme le bandeau */
  const closed = e.peek('band_vis') === 0;
  e.tap('A', 1, 1, 0);                                         /* lance la balle, sans frapper */
  const tossed = runUntil(e, () => e.peek('ms') === 1, 30);
  runUntil(e, () => e.peek('ms') === 0, 200);
  let back = 0; for (let i = 0; i < 120; i++) { e.run(1); if (e.peek('band_vis')) back++; }
  check(ok && closed && tossed && back === 0, `lancer non frappé : le bandeau fermé ne revient pas (${back} trame(s) affiché)`);
}
}
if (sec('Version 3.08 : parc, mode d\'emploi, marque, bandeau, goutte')) {
console.log('Version 3.08 : parc, mode d\'emploi, marque, bandeau, goutte');
{
  // parc en perspective : la standing ovation ne lève pas les tuiles 5-8
  // (spectateurs du stade absents de ce court : la végétation en bas à gauche)
  const e = boot(); startWith(e, { FMT: 1, REPLAY: 0, ENV: 6, VIEW: 1 }); allCpu(e);
  runUntil(e, () => e.peek('ms') === 3, 60 * 60);
  const nt = e.nes.ppu.vramMem, cells = [];
  for (let r = 4; r < 30; r++) for (const c of [0, 1, 2, 3, 4, 5, 26, 27, 28, 29, 30, 31]) cells.push([0x2000 + r * 32 + c, nt[0x2000 + r * 32 + c]]);
  e.poke('crowd_big', e.peek('crowd_big') | 1);
  let up = 0, bad = 0;
  for (let f = 0; f < 260; f++) { e.run(1); if (e.peek('ola_on') >= 2) up++; for (const [a, t] of cells) if (t >= 5 && t <= 8 && nt[a] !== t) bad++; }
  check(up > 100 && bad === 0 && cells.some(([, t]) => t >= 5 && t <= 8), `parc en perspective : ovation (${up} trames) sans toucher les tuiles de la végétation (${bad} changement(s))`);
}
{
  // mode d'emploi : la ligne médiane s'arrête à la ligne de service du bas
  const e = boot(); runUntil(e, () => scr(e) === SS.TITLE, 100); e.run(30);
  e.tap('UP'); e.tap('UP'); e.tap('A'); e.run(30);   /* (3.90 : MODE D'EMPLOI) */
  const nt = e.nes.ppu.vramMem, at = (r, c) => nt[0x2000 + r * 32 + c];
  check(at(10, 25) === 0xE5 && at(18, 25) === 0xE2 && at(17, 25) === 0xE3,   /* (3.84 : tuiles en $E0) */ `mini-court : croisement en haut, simple ligne de service en bas (${at(10, 25).toString(16)} ${at(18, 25).toString(16)} ${at(17, 25).toString(16)})`);
}
{
  // marque au sol : balle dehors, au moins un pixel d'écart avec la ligne ;
  // balle bonne qui touche une ligne : la marque la recouvre (à plat :
  // marque de x - 2 à x + 1, de y - 1 à y)
  const e = boot(); startWith(e, { FMT: 1, REPLAY: 0, MARK: 1 }); allCpu(e);
  const L0 = 74, R0 = 182, linePx = (x, y) => ((x === L0 || x === R0) && y >= 47 && y <= 217) || ((y === 47 || y === 48 || y === 216 || y === 217) && x >= L0 && x <= R0);
  const hit = (x0, x1, y0, y1) => { for (let x = x0; x <= x1; x++) for (let y = y0; y <= y1; y++) if (linePx(x, y)) return true; return false; };
  let n = 0, nin = 0, nout = 0, bad = [], pm = 0, pms = 0, pts = 0;
  runUntil(e, () => pts >= 60 || app(e) !== AS.MATCH, 60 * 60 * 30, () => {
    if (e.peek('cer') >= 1 && e.peek('cer') <= 13) e.poke('cer_skip', 1);
    const m = e.peek('mk_on'), ms = e.peek('ms');
    if (pms !== 2 && ms === 2) pts++;
    pms = ms;
    if (m && !pm) {
      const x = e.peek('mk_x'), y = e.peek('mk_y'), bx = e.peek('hl_bx'), by = e.peek('hl_by'), bin = e.peek('hl_bin');
      const r = [x - 2, x + 1, y - 1, y]; n++;
      if (!bin) { nout++; if (hit(r[0] - 1, r[1] + 1, r[2] - 1, r[3] + 1)) bad.push(`dehors ${bx},${by}`); }
      else {
        const touch = (bx >= L0 - 2 && bx <= L0 + 2) || (bx >= R0 - 2 && bx <= R0 + 2) || (by >= 45 && by <= 50) || (by >= 214 && by <= 219);
        if (touch) { nin++; if (!hit(...r)) bad.push(`bonne ${bx},${by}`); }
      }
    }
    pm = m;
  });
  check(n >= 3 && bad.length === 0, `marque au sol fidèle au jugement : ${n} marque(s), ${nout} dehors (écart visible), ${nin} bonne(s) sur la ligne (la recouvrent) ${bad.join(' ')}`);
}
{
  // bandeau qui monte : les sprites ne sont cachés que sous son bord (le bas
  // du joueur du bas restait effacé avant d'être recouvert)
  const e = boot(); e.bandSkip = false; startWith(e, { FMT: 3, REPLAY: 0 }); allCpu(e);
  e.poke('st_first_tot', 1, 0);
  let seen = 0, kept = 0, rises = 0, pb = 0;
  const low = () => { let k = 0; for (let i = 0; i < 64; i++) { const y = e.peek('oam_buf', i * 4); if (y >= 192 && y < 0xEF) k++; } return k; };
  runUntil(e, () => rises >= 6 || app(e) !== AS.MATCH, 60 * 60 * 10, () => {
    const b = e.peek('band_vis');
    if (b === 2 || (b === 3 && !(e.peek('hl_flags') & 4))) { const k = low(); if (k) kept++; seen++; }
    if (b === 3 && pb !== 3) rises++;
    pb = b;
  });
  check(rises >= 3 && kept > 0, `bandeau qui monte : sprites encore visibles sous l'écran pendant la montée (${kept} trame(s) sur ${seen}, ${rises} montées)`);
}
{
  // goutte de sueur : pas pendant le changement de côté (ni les cérémonies) ;
  // chaque échange est rendu long (fatigue au maximum)
  const e = boot(); startWith(e, { FMT: 2, REPLAY: 0, FATIG: 1 }); allCpu(e);
  e.cerSkip = false; e.poke('cer_skip', 0); e.poke('sc_games', 2); e.poke('sc_points', 3); e.poke('sc_points', 0, 1);   /* (jeu suivant : changement de côté) */
  let on = 0, nc = 0, bad = 0, cf = 0;
  runUntil(e, () => nc >= 150 || app(e) !== AS.MATCH, 60 * 60 * 20, () => {
    if (e.peek('ms') === 2) e.poke('rally_hits', 20);
    const c = e.peek('cer'), t = oamTiles(e).has(14);
    cf = c ? cf + 1 : 0;
    if (!c && t) on++;
    if (c >= 4 && c <= 10 && cf > 2) { nc++; if (t) bad++; }
  });
  check(on > 0 && nc >= 150 && bad === 0, `goutte de sueur pendant les échanges (${on} trames), jamais pendant le changement de côté (${bad} sur ${nc} trames)`);
}
}
if (sec('Version 3.09 : drapeaux des supporters')) {
console.log('Version 3.09 : drapeaux des supporters');
{
  // drapeaux pendant l'ovation : dans le public, plus sur la colonne de
  // gauche que le fond laisse noire (x < 8), ni au bord droit
  const res = [];
  for (const [env, view] of [[0, 0], [0, 1], [6, 1]]) {
    const e = boot(); startWith(e, { FMT: 1, REPLAY: 0, ENV: env, VIEW: view }); allCpu(e);
    runUntil(e, () => e.peek('ms') === 3, 60 * 60);
    e.poke('crowd_big', e.peek('crowd_big') | 1);
    const ft = 0xFB;   /* (3.98 : flag_tile retirée de la ROM ; tuile fixe, flaga.s) */ let n = 0, bad = 0;
    /* (3.47 : sprites envoyés au PPU, et non oam_buf, lu parfois en cours d'écriture
       quand l'image est en retard : x encore celui d'un sprite caché, 255) */
    const M = e.nes.ppu.spriteMem;
    for (let f = 0; f < 120; f++) { e.run(1); for (let i = 0; i < 64; i++) if (M[i * 4 + 1] === ft && M[i * 4] < 0xEF) { n++; const x = M[i * 4 + 3]; if (x < 8 || x > 240) bad++; } }
    res.push(`${env}/${view}:${n}/${bad}`);
  }
  check(res.every(r => { const [n, b] = r.split(':')[1].split('/').map(Number); return n > 0 && b === 0; }), `drapeaux des supporters dans le public, hors des bords (lieu/vue : affichés/au bord) ${res.join(' ')}`);
}
}
if (sec('Version 3.10 : fluidité sur terre battue')) {
console.log('Version 3.10 : fluidité sur terre battue');
{
  // terre battue en perspective : glissade (slip.s) et pas vers la balle
  // (play2.c) allégés ; images rattrapées pendant l'échange (3,0 % avant,
  // 2,1 % après ; 0,7 % sur gazon)
  const g = boot(); toMenu(g); setOpts(g, { VIEW: 1, SURF: 0, FMT: 3, REPLAY: 0 }); g.tap('START');
  runUntil(g, () => scr(g) === SS.PRESENT, 120); g.run(40); g.tap('A');
  runUntil(g, () => app(g) === AS.MATCH, 300); allCpu(g);
  const wf = g.addr('wait_frame'), mt = g.addr('match_tick'), cb = g.addr('cur_bank');
  let late = 0, rf = 0, ticks = 0, rt = 0;
  const cpu = g.nes.cpu, emu0 = cpu.emulate.bind(cpu);
  cpu.emulate = function () { if (cpu.REG_PC + 1 === mt && cpu.mem[cb] === 0) ticks++; return emu0(); };
  for (let f = 0; f < 6000 && app(g) === AS.MATCH; f++) {
    const t0 = ticks; g.run(1);
    if (g.peek('ms') !== 2) continue;
    rf++; rt += ticks - t0;
    const pc = cpu.REG_PC + 1; if (pc < wf || pc > wf + 16) late++;
  }
  cpu.emulate = emu0;
  check(rf > 2000 && late * 1000 <= rf * 25 && rt * 100 >= rf * 99, `terre battue en perspective : ${late} image(s) rattrapée(s) sur ${rf} pendant l'échange (2,5 % au plus), vitesse ${(rt / rf).toFixed(3)}`);
}
}
if (sec('Version 3.11 : revue complète')) {
console.log('Version 3.11 : revue complète');
{
  // réglages : valeurs de 14 lettres au plus (la flèche « > » tombait sur le cadre à 15)
  const e = boot(); toMenu(e);
  const r = rowOf(e, O.MODE); e.poke('cursor', r); e.tap('DOWN'); e.tap('UP'); e.run(10);
  const y = menuY(e, r), row = e.text(15, y, 17);
  check(row.trim() === '<JOUEUR VS CPU>', `réglages : valeur entre ses flèches (« ${row.trim()} »)`);
}
{
  // double : résultats aux noms des équipes ; « - » pour les premières balles d'un joueur qui n'a pas servi
  const e = boot(); startWith(e, { MODE: MODE.P2, TYPE: 1, FMT: 3, REPLAY: 0 }); allCpu(e);
  runUntil(e, () => app(e) !== AS.MATCH, 60 * 60 * 30);
  runUntil(e, () => scr(e) === SS.RESULTS, 600); e.run(30);
  const head = e.text(8, 5, 20), cols = e.text(15, 11, 14);   /* (3.78 : noms au-dessus des colonnes, rangée 11) */
  check(head.includes('VICTOIRE') && /(AL\/LE|MA\/NI)/.test(head) && cols.includes('/'), `double : résultats par équipe (« ${head.trim()} », colonnes « ${cols.trim()} »)`);
}
{
  // bandeau des statistiques au changement de côté : un tiret pour le joueur qui n'a pas encore servi
  const e = boot(); e.cerSkip = false; startWith(e, { FMT: 3, REPLAY: 0 }); allCpu(e);
  let seen = '';
  runUntil(e, () => seen !== '' || app(e) !== AS.MATCH, 60 * 60 * 10, () => {
    if (e.peek('cer') === 5 && e.peek('band_pg') === 1) { const n = e.nes.ppu.vramMem, t = []; for (let c = 2; c < 30; c++) t.push(String.fromCharCode(n[0x2400 + 27 * 32 + c])); const s = t.join(''); if (s.includes('BALLES')) seen = s; }
  });
  const ok0 = e.peek('st_first_tot', 0) === 0 || e.peek('st_first_tot', 1) === 0;
  check(seen && (!ok0 || seen.includes('-')) && !/ 0\x25| 0%/.test(seen), `changement de côté : premières balles sans « 0% » pour qui n'a pas servi (« ${seen.trim()} »)`);
}
}
if (sec('Version 3.12 : fluidité du double')) {
console.log('Version 3.12 : fluidité du double');
{
  // double en perspective : calculs chauds en assembleur (trajectoire,
  // portée de frappe, hasard, bornes), appels entre banques allégés ;
  // images rattrapées pendant l'échange (réglages par défaut : terre battue,
  // glissades) : 26 % en 3.11, 18 % en 3.12, 4 % en 3.14
  const g = boot(); toMenu(g); setOpts(g, { MODE: MODE.P2, TYPE: 1, VIEW: 1, FMT: 3, REPLAY: 0 }); g.tap('START');
  runUntil(g, () => scr(g) === SS.PRESENT, 120); g.run(40); g.tap('A');
  runUntil(g, () => app(g) === AS.MATCH, 300); allCpu(g);
  const wf = g.addr('wait_frame'), cpu = g.nes.cpu;
  let late = 0, rf = 0;
  for (let f = 0; f < 6000 && app(g) === AS.MATCH; f++) {
    g.run(1);
    if (g.peek('ms') !== 2) continue;
    rf++; const pc = cpu.REG_PC + 1; if (pc < wf || pc > wf + 16) late++;
  }
  check(g.peek('npl') === 4 && rf > 2000 && late * 100 <= rf * 4, `double en perspective : ${late} image(s) rattrapée(s) sur ${rf} pendant l'échange (4 % au plus ; 22 % en 3.12, 5,1 % en 3.31, environ 2 % en 3.33)`);
}
}
if (sec('Version 3.14 : double fluide, animations, logique indépendante')) {
console.log('Version 3.14 : double fluide, animations, logique indépendante');
{
  // double à plat et en perspective sur moquette : presque plus d'image sautée
  for (const [view, surf, lim] of [[0, 3, 1], [1, 3, 1.5], [1, 0, 1.7]]) {   /* (3.94e : 1,7 % sur terre : 501 à 522 images sur 31 207 à 32 185 selon les échanges, déjà 506 avant le bandeau descendu d'une rangée) */   /* (3.77b : 1,6 % sur terre : public redessiné, chemises au hasard et ola jusqu'à la rambarde, 488 à 492 images sur 31 206) */   /* (3.77 : 1,5 % : le public du stade suit la balle du regard en refaisant ses tuiles, 0,15 % de plus ; 304 images sur 31 212 sans aucune animation du public, 424 sur 31 661 avec) */   /* (3.75 : 1,3 % : le plongeon en 4 étapes charge ses tuiles pendant l'échange ; 354 images sur 30 544 en 3.75 sans lui, 377 sur 30 150 avec) */   /* (3.33 : 1,5 % : 0,3 à 0,7 % mesuré ; 3.31 : 2,0 à 2,4 % ; 3.42 : terre battue en perspective, 3,5 % en moyenne sur 8 matchs avant le rattrapage immédiat, 0,78 % après, de 0,5 à 1,1 % selon le match) */
    /* (3.50) terre battue en perspective : 4 matchs (graine d'origine, puis 3
       graines fixes) : sur un seul match, la mesure variait de 76 à 106 images
       d'une graine à l'autre, pour la même ROM */
    let late = 0, rf = 0;
    for (const seed of surf ? [-1] : [-1, 1111, 22222, 33333]) {
    const g = boot(); toMenu(g); setOpts(g, { MODE: MODE.P2, TYPE: 1, VIEW: view, SURF: surf, FMT: 3, REPLAY: 0 }); g.tap('START');
    runUntil(g, () => scr(g) === SS.PRESENT, 120); g.run(40); g.tap('A');
    runUntil(g, () => app(g) === AS.MATCH, 300); allCpu(g);
    if (seed >= 0) { g.poke('rand_seed', seed & 255, 0); g.poke('rand_seed', seed >> 8, 1); }
    const wf = g.addr('wait_frame'), cpu = g.nes.cpu;
    for (let f = 0; f < (surf ? 5000 : 14000) && app(g) === AS.MATCH; f++) {   /* (terre battue : plus long, mesure stable) */
      g.run(1);
      if (g.peek('ms') !== 2) continue;
      rf++; const pc = cpu.REG_PC + 1; if (pc < wf || pc > wf + 16) late++;
    }
    }
    check(rf > 1500 && late * 100 <= rf * lim, `double ${view ? 'en perspective' : 'à plat'} (${SURF[surf]}) : ${late} image(s) rattrapée(s) sur ${rf} (${lim} % au plus)`);
  }
}
{
  // trame de rattrapage (sans dessin) : les minuteries des poses avancent
  // quand même (anim_tick) : saut et plongeon durent le même nombre de
  // trames logiques qu'une image soit sautée ou non (avant : la trame sans
  // dessin ne les décomptait pas, et la partie changeait)
  const e = boot(); startWith(e, { FMT: 3 }); allCpu(e);
  runUntil(e, () => e.peek('ms') === 2 && !e.peek('hit_now'), 3000);
  let ok = 0, n = 0, lateNext = false; const AT = [];
  {
    const cpu = e.nes.cpu, emu0 = cpu.emulate.bind(cpu), mt = e.labels['_match_tick'], cb = e.addr('cur_bank'), fc = e.addr('frame_cnt');
    const at = e.addr('anim_tick');
    cpu.emulate = function () { if (cpu.REG_PC + 1 === at && cpu.mem[cb] === 3) AT.push(e.peek('hit_now') || e.peek('ms') !== 2 ? -1 : e.peek('pl_jump', 1)); if (lateNext && cpu.REG_PC + 1 === mt && cpu.mem[cb] === 0) { cpu.mem[fc] = (cpu.mem[fc] + 1) & 255; lateNext = false; } return emu0(); };
  }
  for (let k = 0; k < 150 && app(e) === AS.MATCH; k++) {
    e.run(3);
    { const pc = e.nes.cpu.REG_PC + 1, wf = e.addr('wait_frame'); if (pc < wf || pc > wf + 16 || Math.abs((e.peekS16('by') >> 6) - (e.peekS16('ply', 1) >> 6)) < 100) continue; }   /* (balle loin du joueur 1 : il ne lance pas lui-même un saut pendant l'essai, qui le relançait) */   /* (3.42 : seulement quand le jeu attend l'image : une image déjà en retard laissait une trame logique à moitié faite) */
    if (e.peek('ms') !== 2 || e.peek('hl_mode') || e.peek('pl_jump', 1) || e.peek('dive_t', 1) || e.peek('srv_stp')) continue;   // (3.18c : pas pendant le petit pas du serveur, où il ne peut pas sauter)
    e.poke('pl_jump', 9, 1);
    lateNext = true;   // (3.42) la trame logique suivante finit après le VBlank : rattrapage aussitôt, une trame logique de plus, sans dessin
    AT.length = 0; const t0 = e.peek('ai_tick'), rh0 = e.peek('rally_hits'); e.run(2); const dt = (e.peek('ai_tick') - t0) & 255;
    /* (3.42) valeurs relevées à l'entrée de chaque anim_tick (rattrapage compris) : 9, 8, 7 ; une image finit parfois au milieu d'une trame logique */
    if (dt < 3 || AT.length < 3 || AT.slice(0, 3).includes(-1) || e.peek('rally_hits') !== rh0) continue;   /* (3.28 : ni une frappe : trame de frappe, sans décompte voulu) */
    n++; if (AT[0] === 9 && AT[1] === 8 && AT[2] === 7) ok++;
  }
  check(n >= 3 && ok === n, `saut décompté à chaque trame logique, rattrapage compris (${ok}/${n})`);
  // (3.19) délai du bandeau du score (l'ordinateur attend pour servir) :
  // compté en trames logiques. Deux parties identiques, l'une avec des
  // images sautées (rattrapage) pendant l'attente : le service suivant vient
  // après le même nombre de trames logiques
  const waitTicks = (skip) => {
    const g = boot(); startWith(g, { FMT: 3, REPLAY: 0 }); allCpu(g);   /* (3.71 : sans ralenti, dont le retour repasse par la fin du point) */
    const cpu = g.nes.cpu, em0 = cpu.emulate.bind(cpu), lt = g.addr('logic_tick'); let ticks = 0;
    cpu.emulate = function () { if (cpu.REG_PC + 1 === lt) ticks++; return em0(); };
    for (let k = 0; k < 2; k++) { runUntil(g, () => g.peek('ms') === 3, 6000); runUntil(g, () => g.peek('ms') !== 3, 6000); }
    runUntil(g, () => g.peek('ms') === 3, 6000);
    while (g.peek('end_reason') !== 2 && app(g) === AS.MATCH) { runUntil(g, () => g.peek('ms') !== 3, 6000); runUntil(g, () => g.peek('ms') === 3, 6000); }   /* (3.71) un vrai point, pas une première balle faute (pas de bandeau : second service en attente) */
    // fin du 3e point (bandeau du score affiché ; 3.27 : jamais un changement de côté, qui ne vient qu'après un jeu d'au moins 4 points)
    const t0 = ticks; let n = 0, held = 0;
    while (g.peek('ms') !== 1 && n < 2000 && app(g) === AS.MATCH) {   // jusqu'au lancer du service suivant (MS_TOSS)
      if (g.peek('band_hold') === 1) { held++; if (skip && (n % 2) === 0) g.poke('fc_last', (g.peek('frame_cnt') - 1) & 255); }
      g.run(1); n++;
    }
    return [ticks - t0, held];
  };
  const [wa, ha] = waitTicks(false), [wb] = waitTicks(true);
  check(wa > 60 && ha > 20 && Math.abs(wa - wb) <= 10, `délai du bandeau compté en trames logiques, images sautées comprises (${wa} et ${wb} trames, bandeau ${ha} images ; 3.27 : quelques trames d'écart, celles de l'écriture du texte, qui ne se fait qu'aux images dessinées ; 3.40 : 10 au plus, le jeu des célébrations, passé à 58 tuiles, se charge pendant le même temps et partage le budget du VBlank ; avant 3.19, une image sautée allongeait l'attente de dizaines de trames)`);
}
{
  // animations : service (genoux fléchis puis extension), retour en garde
  // après un coup, impact dessiné à la trame même de la frappe en simple
  // (3.25 : sur gazon : sur terre battue, la glissade, plus longue, prend
  // souvent la place du retour en garde)
  const e = boot(); startWith(e, { FMT: 3, SURF: 1 }); allCpu(e);
  let srvDown = 0, srvLift = 0, rec = 0, imp = 0, impN = 0, run = new Set();
  const IMP = new Set([12, 23, 13, 26, 14, 10, 21, 33, 40]);   // (21 : frappe en plongeon, le corps tendu ; 3.29 : 40, revers à une main, et 33, impact du smash au sol)
  for (let f = 0; f < 9000 && app(e) === AS.MATCH; f++) {
    e.run(1);
    for (let p = 0; p < 2; p++) {
      const q = e.peek('pose_now', p);
      if ((q & 63) === 5 && (q & 128) && e.peek('pl_state', p) === 3) srvDown++;   /* (3.21 : DOWN = 128, LIFT = 64) */
      if ((q & 63) === 5 && (q & 64) && e.peek('pl_state', p) === 3) srvLift++;
      if (q === (6 | 128) && e.peek('ms') === 2) rec++;   /* (3.21 : DOWN = 128) */
      if ([1, 2, 19, 20].includes(q & 31)) run.add(q & 31);
    }
    if (e.peek('hit_now') && !e.peek('b_serve') && e.peek('ms') === 2) { impN++; if (IMP.has(e.peek('pose_now', e.peek('hitter_p')) & 63)) imp++; }
  }
  check(srvDown > 10 && srvLift > 10, `service : genoux fléchis au lancer (${srvDown}), extension près du sommet (${srvLift})`);
  check(rec > 20, `retour en garde après un coup (${rec} images)`);
  check(impN > 10 && imp === impN, `simple : impact dessiné à la trame de la frappe (${imp}/${impN})`);
  check(run.size === 4, `course : les 4 images de la foulée (${[...run].join(', ')})`);
}
}
if (sec('Version 3.16 : niveau CHAMPION, défis, rappel des touches')) {
console.log('Version 3.16 : niveau CHAMPION, défis, rappel des touches');
{
  // 4e niveau de l'ordinateur ; affiche VS : niveau et rappel des touches
  const e = boot(); toMenu(e); setOpts(e, { LEVEL: 3, FMT: 3, REPLAY: 0 }); e.tap('START');
  runUntil(e, () => scr(e) === SS.PRESENT, 200); e.run(60);   // (avant l'alternance avec la fiche des joueurs, toutes les 150 images)
  let t = ''; for (let y = 18; y < 28; y++) t += e.text(0, y, 32) + '|';
  check(e.peek('cfg', CFG.LEVEL + 1) === 3 && t.includes('CHAMPION') && (t.includes('EN JEU : A LIFTE, B COUPE') || t.includes('ASTUCE : ')), `affiche VS : niveau CHAMPION et rappel des touches ou astuce (3.94f : en alternance) (« ${t.replace(/\0/g, ' ').replace(/ +/g, ' ').slice(0, 120)} »)`);
  e.tap('A'); runUntil(e, () => app(e) === AS.MATCH, 120); allCpu(e);
  if (process.env.DBG) { for (let k = 0; k < 120 && app(e) === AS.MATCH; k++) { e.run(300); console.log('DBG', k, 'ms', e.peek('ms'), 'cer', e.peek('cer'), 'hm', e.peek('hl_mode'), 'g', e.peek('sc_games',0), e.peek('sc_games',1), 's', e.peek('sc_sets',0), e.peek('sc_sets',1), 'p', e.peek('sc_points',0), e.peek('sc_points',1), 'balls', e.peek('sc_balls').toString(16), 'msg', msgText(e)); } }
  check(runUntil(e, () => app(e) === AS.SCREENS, 60 * 60 * 12), 'match complet contre CHAMPION (ordinateur contre ordinateur)');
}
{
  // défis : enregistrés à la fin d'un match gagné par l'équipe du joueur 1
  // (appel direct de sv_after_match, banque 30, sur un état préparé)
  const e = boot(); for (let i = 0; i < 30 && scr(e) !== SS.TITLE; i++) e.run(1);
  const cpu = e.nes.cpu, c = e.addr('cfg');
  const call = (fn, bank) => {
    e.nes.mmap.write(0x8000, 6); e.nes.mmap.write(0x8001, bank * 2); e.nes.mmap.write(0x8000, 7); e.nes.mmap.write(0x8001, bank * 2 + 1); cpu.mem[e.addr('cur_bank')] = bank;
    const st = cpu.toJSON(), b0 = cpu.mem[e.addr('cur_bank')];
    const ret = 0xFFEF; cpu.push(ret >> 8); cpu.push(ret & 255); cpu.REG_ACC = 0; cpu.REG_PC = e.addr(fn) - 1;
    for (let n = 0; n < 2e6 && cpu.REG_PC + 1 !== 0xFFF0; n++) cpu.emulate();
    const mem = cpu.mem.slice(); cpu.fromJSON(st); cpu.mem.set(mem);   // registres et pile rendus, mémoire gardée
    e.nes.mmap.write(0x8000, 6); e.nes.mmap.write(0x8001, b0 * 2); e.nes.mmap.write(0x8000, 7); e.nes.mmap.write(0x8001, b0 * 2 + 1); cpu.mem[e.addr('cur_bank')] = b0;
  };
  e.poke('sw_car', 0, 0);                       // bloc invalide : remis à zéro par le premier défi
  cpu.mem[c + 0] = 0; cpu.mem[c + 1] = 0; cpu.mem[c + CFG.CTRL] = 0; cpu.mem[c + CFG.CTRL + 1] = 2; cpu.mem[c + CFG.LEVEL + 1] = 3;
  cpu.mem[c + 16] = 1; e.poke('sc_winner', 0); e.poke('st_aces', 3, 0); e.poke('st_dfaults', 0, 0); e.poke('st_longest', 26);
  e.poke('st_canon', 1, 0); e.poke('st_perf', 5, 0);
  call('sv_after_match', 30);
  const m = e.peek('sw_car', 9) | (e.peek('sw_car', 10) << 8);
  check(m === 0xFF, `défis après une victoire contre le CHAMPION : 8 réussis (${m.toString(2)})`);
  check(e.peek('sw_lm', 0) === 0x4C && (e.peek('sw_lm', 1) & 0x80) && (e.peek('sw_lm', 1) & 0x7F) === e.peek('cfg', 7), `(3.86) derniers matchs : victoire enregistrée (${[0, 1, 2, 3, 4].map((k) => e.peek('sw_lm', k))})`);
  e.poke('cfg', 0, CFG.LEVEL + 1); e.poke('st_aces', 0, 0); e.poke('st_longest', 3); e.poke('st_canon', 0, 0); e.poke('st_perf', 0, 0);
  cpu.mem[c + 1] = 1; cpu.mem[c + 16] = 3;     // double, 5 sets
  call('sv_after_match', 30);
  const m2 = e.peek('sw_car', 9) | (e.peek('sw_car', 10) << 8);
  check(m2 === (0xFF | 0x100 | 0x800 | 0x2000), `défis cumulés : double, 5 sets et (3.62) sans céder un set en plus (${m2.toString(2)})`);
  // page DEFIS du palmarès
  e.tap('UP'); e.run(4); e.tap('A'); e.run(40);   /* (3.90 : PALMARÈS, dernier onglet) */
  for (let k = 0; k < 3; k++) { e.tap('RIGHT'); e.run(30); }
  let t = ''; for (let y = 5; y < 21; y++) t += e.text(0, y, 32) + '|';
  check(e.peek('pal_page') === 3 && t.includes('DEFIS') && t.includes('BATTRE LE CHAMPION') && t.includes('11/16'), `palmarès : page DEFIS, 11 réussis sur 16 (« ${t.replace(/\0/g, ' ').replace(/ +/g, ' ').slice(0, 100)} »)`);
}
}
if (sec('Version 3.17 : ralenti des services limites, palmarès, podium')) {
console.log('Version 3.17 : ralenti des services limites, palmarès, podium');
{
  // service près d'une ligne du carré : le zoom rapide (x 2 puis x 4), comme
  // les balles d'échange ; loin des lignes : rien (appel direct de hl_out)
  const e = boot(); for (let i = 0; i < 30 && scr(e) !== SS.TITLE; i++) e.run(1);
  const cpu = e.nes.cpu, c = e.addr('cfg');
  const call = (fn, bank, a = 0) => {
    const st = cpu.toJSON(), b0 = cpu.mem[e.addr('cur_bank')];
    e.nes.mmap.write(0x8000, 6); e.nes.mmap.write(0x8001, bank * 2); e.nes.mmap.write(0x8000, 7); e.nes.mmap.write(0x8001, bank * 2 + 1); cpu.mem[e.addr('cur_bank')] = bank;
    const ret = 0xFFEF; cpu.push(ret >> 8); cpu.push(ret & 255); cpu.REG_ACC = a & 255; cpu.REG_X = a >> 8; cpu.REG_PC = e.addr(fn) - 1;
    for (let n = 0; n < 2e6 && cpu.REG_PC + 1 !== 0xFFF0; n++) cpu.emulate();
    const ax = cpu.REG_ACC | (cpu.REG_X << 8);
    const mem = cpu.mem.slice(); cpu.fromJSON(st); cpu.mem.set(mem);
    e.nes.mmap.write(0x8000, 6); e.nes.mmap.write(0x8001, b0 * 2); e.nes.mmap.write(0x8000, 7); e.nes.mmap.write(0x8001, b0 * 2 + 1); cpu.mem[e.addr('cur_bank')] = b0;
    return ax;
  };
  // (3.18) le déclenchement suit la distance calculée au rebond (bdist_f) :
  // balle au centre du pixel, service du bas vers le carré gauche
  const tryServe = (x, y, inn, rep) => {
    cpu.mem[c + 1] = 0; cpu.mem[c + CFG.REPLAYS] = rep; cpu.mem[c + 20] = 0;   // simple, ralenti, pas de démonstration
    const X = x * 64 + 32, Y = y * 64 + 32;
    e.poke('bx', X & 255); e.poke('bx', X >> 8, 1); e.poke('by', Y & 255); e.poke('by', Y >> 8, 1);
    const bd = call('bdist_f', 29, 1 | 2 | (inn ? 4 : 0) | 8);
    e.poke('hl_bd', bd & 255); e.poke('hl_bd', bd >> 8, 1);
    e.poke('hl_bok', 1); e.poke('b_serve', 1); e.poke('hl_bx', x); e.poke('hl_by', y); e.poke('hl_bin', inn);
    e.poke('hl_quick', 0); e.poke('hl_sok', 1); e.poke('hl_sbok', 0);
    call('hl_out', 29);
    return e.peek('hl_quick') === 1 && e.peek('hl_sok') === 0 && e.peek('hl_sbok') === 1;
  };
  check(tryServe(100, 177, 1, 1) && tryServe(100, 177, 1, 2), 'service bon à 2 px de la ligne de service : zoom rapide (ralenti complet et simple)');
  check(!tryServe(100, 150, 1, 1), 'service bon loin des lignes : pas de zoom rapide');
  check(tryServe(100, 181, 0, 1) && tryServe(131, 160, 0, 1), 'service dehors de peu (ligne de service, ligne médiane) : zoom rapide');
  check(!tryServe(100, 190, 0, 1), 'service nettement dehors : pas de zoom rapide');
  check(tryServe(100, 181, 0, 1) && !tryServe(100, 182, 0, 1), '(3.18) service dehors : zoom jusqu\'à 30 cm (21 cm : oui ; 35 cm : non)');
  check(tryServe(100, 174, 1, 1) && !tryServe(100, 173, 1, 1), '(3.18) service bon sans toucher la ligne : zoom à moins de 10 cm (7 cm : oui ; 21 cm : non)');
}
{
  // palmarès : simple et double en lignes, les totaux sous leur titre
  const e = boot(); for (let i = 0; i < 30 && scr(e) !== SS.TITLE; i++) e.run(1);
  e.tap('UP'); e.run(4); e.tap('A'); e.run(40);   /* (3.90 : PALMARÈS, dernier onglet) */
  const t = [5, 6, 7, 8].map(y => e.text(0, y, 32).replace(/\0/g, ' ').trim());
  check(t[0].startsWith('MATCHS  JOUES GAGNES PERDUS') && t[1].startsWith('SIMPLE') && t[2].startsWith('DOUBLE') && t[3] === 'TOUS LES MATCHS :', `palmarès : tableau simple / double, totaux titrés (« ${t.join(' | ')} »)`);
}
{
  // podium : textes du haut espacés (une rangée vide entre eux ; 3.50 : bandeau,
  // « VAINQUEUR ! » et les trophées sur une ligne)
  const { e } = playComp(0, {}, () => true);
  const r = [4, 5, 6].map(y => e.text(0, y, 32).replace(/\0/g, ' ').trim());
  check(r[0] === 'ROYAL MARTINOT TOURNOI' && r[1] === '' && /^VAINQUEUR ! (TROPHEES : \d+|NUDISTE DEBLOQUE !)$/.test(r[2]), `podium : titre, VAINQUEUR et TROPHEES sur des rangées espacées (« ${r.join(' | ')} »)`);
}
}
if (sec('Version 3.18 : podium animé, pas de réception du service, distance à la ligne')) {
console.log('Version 3.18 : podium animé, pas de réception du service, distance à la ligne');
{
  // (3.19) écran titre : le court (tuiles $60.. chargées par title_court,
  // banque 29) ; la longueur lue dans une autre banque l'avait effacé en
  // 3.18 (lettres de la police à la place)
  const t = boot(); for (let k = 0; k < 60 && scr(t) !== SS.TITLE; k++) t.run(1); t.run(30);
  const vt = t.nes.ppu.vramMem, ids = new Set();
  for (let y = 8; y < 14; y++) for (let x = 0; x < 32; x++) { const v = vt[0x2000 + y * 32 + x]; if (v >= 0x60 && v < 0xA0) ids.add(v); }
  let same = 0; for (let k = 0; k < 784; k++) if (vt[0x0600 + k] === vt[0x0200 + k]) same++;
  check(ids.size >= 10 && same < 300, `écran titre : court dessiné (${ids.size} tuiles du court, ${same}/784 octets comme la police)`);
}
{
  // podium : le vainqueur agrandi change de pose (tuiles du plan) : repos,
  // puis bras levés avec la coupe (3.61 : plus de poing serré, main coupée)
  const { e } = playComp(0, {}, () => true);
  const wx = e.peek('win_x'), nt = () => e.nes.ppu.vramMem[0x2000 + 12 * 32 + wx];
  const seen = new Set();
  for (let f = 0; f < 600; f++) { e.run(1); seen.add(e.peek('win_p') * 1000 + nt()); }
  const poses = new Set([...seen].map(v => Math.floor(v / 1000)));
  check(poses.has(0) && !poses.has(1) && poses.has(2) && e.peek('win_p') === 2 && nt() >= 0xB3, `podium : vainqueur au repos, puis bras levés avec la coupe (3.61 : plus de poing serré) (poses ${[...poses].join(', ')}, tuile ${nt().toString(16)})`);
  // (3.18c) finalistes qui applaudissent (2e : colonne 8, rangée 16 du
  // plan, tuiles $E3.. agrandies « mains jointes »), vainqueur bras levés
  // (tuiles agrandies à part en $CB) ; (3.50) plus de guirlande : le filet
  const vm = e.nes.ppu.vramMem, seen2 = new Set();
  for (let f = 0; f < 300; f++) { e.run(1); seen2.add(vm[0x2000 + 16 * 32 + 8]); }
  check(seen2.has(0x78 + 8) && seen2.has(0xE3) && vm[0x2000 + 11 * 32 + 10] === 0x01, `podium : le 2e applaudit (tuiles ${[...seen2].map((t) => t.toString(16)).join(', ')}), filet derrière le podium`);
}
{
  // service : après la frappe, un pas dans le court (pose 26)
  const e = boot(); startWith(e, { FMT: 3 }); allCpu(e);
  // (3.18b) et le serveur avance vraiment vers le filet (environ 8 px, 1,2 m)
  let step = 0, srv = 0, prev = [0, 0], st0 = 0, y0 = 0, sp = 0, moved = 0, fw = 0; const dys = [];
  for (let f = 0; f < 9000 && app(e) === AS.MATCH; f++) {   /* (3.47 : 9000 trames, échanges plus longs avec les effets) */
    e.run(1);
    for (let p = 0; p < 2; p++) { const q = e.peek('pose_now', p) & 31; if (q === 10 && prev[p] !== 10) srv++; if (q === 26 && prev[p] !== 26) step++; prev[p] = q; }
    // (3.18c) pas discret (environ 5 px), puis retour à la place de départ
    const st = e.peek('srv_stp');
    if (st && !st0) { sp = e.peek('hitter_p'); y0 = e.peekS16('ply', sp * 2); fw = 0; }
    if (st) { const d = (e.peekS16('ply', sp * 2) - y0) * (y0 < 132 * 64 ? 1 : -1) / 64; if (d > fw) fw = d; }
    if (!st && st0) { const back = Math.abs(e.peekS16('ply', sp * 2) - y0) / 64; dys.push(`${fw.toFixed(1)}/${back.toFixed(1)}`); if (fw >= 3.5 && fw <= 6 && back <= 1) moved++; }
    st0 = st;
  }
  check(srv >= 5 && step >= srv - 1 && moved >= dys.length - 1 && dys.length >= 5, `service : petit pas dans le court après la frappe, puis retour en place (${step} poses de pas pour ${srv} services ; ${moved}/${dys.length} : avancée/écart final ${dys.join(', ')} px)`);
}
{
  // (3.18) zoom x 2 / x 4 : distance à la ligne, seconde ligne du titre
  // (« DE 23 CM » ; « LIGNE » seul (3.19) ; « DE 12 CM » sous « DEDANS »)
  let z = 0, ok = 0, outs = 0, ins = 0, last = -1, x2n = 0, x2txt = 0, lastTk = 0; const info = [];
  // (3.63b) un match fini sans balle bonne (selon le déroulé, que la place
  // du code change) : un autre match, autre graine, jusqu'à 3
  let e, z0 = 0;
  for (let att = 0; att < 3 && !(ins && z >= 4); att++) {
  e = boot(); startWith(e, { FMT: 2, REPLAY: 2 }); allCpu(e); z0 = z;
  if (att) { e.poke('rand_seed', 0x31 * att + 7, 0); e.poke('rand_seed', 0x5B + att, 1); }
  last = -1; lastTk = 0;
  for (let f = 0; f < 60 * 60 * 12 && app(e) === AS.MATCH && z < 16 && (z < 8 || !ins); f++) {   /* (3.47 : jusqu'à une balle bonne) */
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 3 ? 1 : 0);
    e.run(1);
    const c = e.peek('hl_mode') === 2 && e.peek('hl_quick') ? e.peek('hl_c') : -1;
    /* (3.48 : balle à l'échelle : caméra x 2 à la place de l'image figée, sans texte non plus) */
    const tk = e.peek('hl_mode') === 2 && e.peek('hl_quick') && e.peek('hl_trk');
    if (tk && !lastTk) x2n++;
    if (tk) for (let i = 7; i < 64; i++) if (e.nes.cpu.mem[0x200 + i * 4] < 0xEF && (e.nes.cpu.mem[0x202 + i * 4] & 3) >= 2) { x2txt++; break; }   /* (3.49b : joueurs agrandis en palettes 0 et 1, sprites 7 à 57) */
    lastTk = tk;
    if (c === 20 && last !== c) { x2n++; for (let i = 44; i < 64; i++) if (i >= 44 && (i < 52 || i >= 56) && e.nes.cpu.mem[0x200 + i * 4] < 0xEF) { x2txt++; break; } }   /* (3.18b : x 2 sans texte) */
    if (c === 26 + 40 && last !== c) {
      const bd = e.peek16('hl_sbd'), k = bd >> 14, cm = bd & 1023, mm = bd & 1024, inn = e.peek('hl_sbin'), t0 = e.peek('hl_n') + 20;
      let vis = 0, ty = -1, tl = true;
      for (let i = 44; i < 52; i++) if (e.nes.cpu.mem[0x200 + i * 4] < 0xEF) { vis++; ty = e.nes.cpu.mem[0x200 + i * 4]; if (e.nes.cpu.mem[0x201 + i * 4] < t0) tl = false; }
      const want = k === 2 ? 0 : 4 + String(cm).length;   /* (3.19 : « LIGNE » seul, pas de seconde ligne) */
      const good = (inn ? k === 2 || (k === 3 && (mm || cm < 10)) : k === 1 && cm >= 1 && (mm || cm <= 30))   /* (3.18 : règles du déclenchement) */ && vis === want && tl && (want === 0 || ty === 50 || ty === 186)   /* (3.22 : vue à l'échelle, titre à 40 ou 176) */;
      z++; if (good) ok++; if (inn) ins++; else outs++;
      info.push(`${inn ? 'bonne' : 'dehors'} ${k === 2 ? 'ligne' : cm + (mm ? ' mm' : ' cm')}`);
    }
    last = c;
  }
  }
  check(z >= 4 && ok === z && outs > 0 && ins > 0, `zoom : distance à la ligne sous le titre (${ok}/${z} : ${info.join(', ')})`);
  check(x2n >= 4 && x2txt === 0, `zoom rapide : texte seulement sur l'image x 4 (${x2txt} image(s) x 2 avec texte sur ${x2n})`);
  // (3.18c) statistiques : chaque zoom rapide compte une balle limite pour le
  // frappeur ; la balle dehors la plus serrée est retenue (la plus petite)
  const lim = e.peek('st_lim', 0) + e.peek('st_lim', 1), sc = e.peek('st_close');
  check(lim >= z - z0 && sc !== 0 && (sc & 0x7F) >= 2 && (sc & 0x7F) <= 40, `balles limites comptées (${e.peek('st_lim', 0)} + ${e.peek('st_lim', 1)} pour ${z - z0} zooms), la plus serrée retenue (code ${sc & 0x7F}, équipe ${sc >> 7})`);
}
{
  // (3.18c) écran des résultats : le bloc doré alterne l'échange le plus long
  // et la balle la plus serrée ; fin de set : ligne BALLES LIMITES
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0 }); allCpu(e);
  runUntil(e, () => app(e) !== AS.MATCH, 60 * 60 * 20, () => e.poke('cer_skip', 1));
  runUntil(e, () => scr(e) === SS.RESULTS, 600); e.run(10);
  if (!e.peek('st_close')) e.poke('st_close', 0x84);
  const row = (y) => e.text(1, y, 30).replace(/[\0 ]/g, ' ').trim();
  const faces = new Set();
  for (let f = 0; f < 600; f++) { e.run(1); faces.add(row(25)); }   /* (3.78 : une seule ligne, rangée 25) */
  const fs2 = [...faces];
  check(fs2.some((t) => t.startsWith('PLUS LONG ECHANGE : ')) && fs2.some((t) => /^BALLE DEHORS DE \d+ [CM]M PAR /.test(t)), `résultats : échange le plus long et balle la plus serrée en alternance (${fs2.join(' / ')})`);
  // calcul (palbank.c, bdist_f) : position exacte au 1/64 px, comparée au
  // jugement au pixel (game.c, srv_box) ; échanges et services, carrés
  // visés gauche et droit
  const BR = 2, TOP = 45, BOT = 219, TS = 87 - BR, BS = 177 + BR, SL = 74 - BR, SR = 182 + BR, CL = 128 - BR, CR = 128 + BR, NET = 132;
  const cmv = (d) => { const p = d >> 6, c = p * 14 + ((p * 5) >> 5) + (((d & 63) * 57) >> 8); return c ? Math.min(999, c) : 0x400 | ((d * 566) >> 8); };
  let seed = 12345; const rnd = (m) => { seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF; return seed % m; };
  let bad = 0, n = 0; const kinds = [0, 0, 0, 0];
  for (let it = 0; it < 600; it++) {
    const serve = it & 1, left = (it >> 1) & 1, X = 40 * 64 + rnd(180 * 64), Y = 30 * 64 + rnd(200 * 64), px = X >> 6, py = Y >> 6, top = py < NET;
    let l = SL, r = SR, t = TOP, b = BOT, wy = 2;
    if (serve) { if (left) { r = CR; } else { l = CL; } if (top) { t = TS; b = NET; } else { t = NET; b = BS; } wy = 1; }
    const inn = px >= l && px <= r && py >= t && py <= b;
    const a = (serve ? 2 | left : 0) | (inn ? 4 : 0) | 8;
    e.poke('bx', X & 255); e.poke('bx', X >> 8, 1); e.poke('by', Y & 255); e.poke('by', Y >> 8, 1);
    const v = fcall(e, 'bdist_f', { a, x: 0, bank: 29 }).ax, k = v >> 14; kinds[k]++;
    let good;
    if (!inn) good = k === 1 && (v & 1023) >= 1 && (!(v & 1024) || (v & 1023) <= 9);
    else {
      let g = Math.min(X - l * 64 - 5 * 64, (r + 1) * 64 - X - 5 * 64);
      if (!serve || !top) g = Math.min(g, (b + 1) * 64 - Y - (wy + 4) * 64);
      if (!serve || top) g = Math.min(g, Y - t * 64 - (wy + 4) * 64);
      good = g <= 0 ? k === 2 && (v & 0x3FF) === -g : (v & ~0x1800) === (cmv(g) > 99 && cmv(g) < 0x400 ? 0 : 0xC000 | cmv(g));   /* (3.22 : bits 11-12 ligne et côté ; touchée : de combien elle mord) */
    }
    n++; if (!good) bad++;
  }
  check(bad === 0 && kinds.every((q) => q > 0), `distance à la ligne : ${n} rebonds calculés, ${bad} écart(s) (rien ${kinds[0]}, dehors ${kinds[1]}, ligne touchée ${kinds[2]}, dedans ${kinds[3]})`);
}
}
if (sec('Version 3.20 : frappes en course')) {
console.log('Version 3.20 : frappes en course');
{
  // coup droit, revers, volée : si le joueur a couru juste avant (3.21 :
  // compteur de course), jambes de la course
  // (rangée du bas de la pose 26) sous le haut du corps de la frappe ; sinon,
  // jambes écartées. En direct et au ralenti (même règle au dessin).
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 1 }); allCpu(e);
  const HIT = new Set([3, 4, 8, 12, 13, 22, 23, 24, 25]);
  const row = e.peek('person_row', 1), runLeg = e.peek('row_l', e.peek('person_map_m', row + 26 * 3 + 2)), wideLeg = e.peek('row_l', e.peek('person_map_m', row + 12 * 3 + 2));   /* (3.22) person_map donne des rangées */
  let hitF = 0, runF = 0, okT = 0, rep = 0, repRun = 0;
  const oamHas = (t) => { for (let i = 0; i < 64; i++) if (e.nes.cpu.mem[0x200 + i * 4] < 0xEF && e.nes.cpu.mem[0x201 + i * 4] === t) return true; return false; };
  for (let f = 0; (f < 60 * 60 * 4 || (rep > 0 && repRun === 0 && f < 60 * 60 * 10)) && app(e) === AS.MATCH; f++) {   /* (3.37 : le drapeau lu est celui du dernier coup en direct : on prolonge jusqu'à un ralenti d'une frappe en course) */
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 3 ? 1 : 0);
    e.run(1);
    const inRep = e.peek('ms') === 5;
    for (let p = 0; p < 2; p++) {
      const ch = e.peek('cfg', 6 + p);
      if (e.peek('char_female', ch) || ch === 16) continue;   // (tuiles du garçon : person_map_m)
      const q = e.peek('pose_now', p) & 63; if (!HIT.has(q) || e.peek('swap_on') !== 2) continue;   /* (3.22 : & 63, la glissade 36 n'est pas une frappe) */
      const run = (e.peek('run_dir', ch) & 4) !== 0;   /* (3.21 : choix fait au début du geste, bit 2) */
      if (inRep) { rep++; if (run) repRun++; continue; }
      hitF++; if (run) { runF++; if (oamHas(runLeg)) okT++; }
    }
  }
  check(hitF > 100 && runF > hitF * 0.15 && runF < hitF * 0.75 && okT >= runF * 0.9 && runLeg !== wideLeg, `frappes en course : ${runF} images sur ${hitF} avec les jambes de la course, les autres jambes écartées (tuile ${runLeg.toString(16)} affichée ${okT} fois)`);
  check(rep === 0 || repRun > 0, `ralenti : frappes en course aussi (${repRun} images sur ${rep})`);
}
}
if (sec('Version 3.21 : poses sur 6 bits, smash jambes écartées')) {
console.log('Version 3.21 : poses sur 6 bits, smash jambes écartées');
{
  // poses 32 à 35 (numéro sur 6 bits, drapeaux en bits 6-7) : smash au sol
  // jambes écartées (pas pendant un saut) ; au ralenti, la pose est gardée
  // (pose_cache sur 6 bits)
  let sm = 0, bad = 0, cache = 0;
  for (let m = 0; m < 3 && sm === 0; m++) {   /* (3.42 : jusqu'à trois matchs : selon le hasard tiré, un match peut n'avoir aucun smash au sol) */
  const e = boot(); startWith(e, { FMT: 2, REPLAY: 0, SURF: [2, 1, 3][m] }); allCpu(e);
  for (let f = 0; f < 60 * 60 * 6 && app(e) === AS.MATCH; f++) {
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 3 ? 1 : 0);
    e.run(1);
    for (let p = 0; p < 2; p++) {
      const q = e.peek('pose_now', p) & 63;
      if (q === 32 || q === 33) { sm++; if (e.peek('pl_jump', p)) bad++; if ((e.peek('pose_cache', p) & 0x80) === 0 && (e.peek('pose_cache', p) & 63) === q) cache++; }
    }
  }
  }
  check(sm > 0 && bad === 0 && cache >= sm - 2, `smash au sol jambes écartées (${sm} images, ${bad} pendant un saut, ${cache} gardées pour le ralenti)`);
}
}
if (sec('Version 3.22 : glissade sur terre battue')) {
console.log('Version 3.22 : glissade sur terre battue');
{
  // arrêt brusque ou demi-tour sur terre battue : jambe tendue dans le sens
  // de la glissade (pose 36, miroir vers la droite), sa tuile à l'écran ;
  // sur gazon, jamais
  for (const surf of [0, 1]) {
    const e = boot(); startWith(e, { FMT: 3, SURF: surf, REPLAY: 0 }); allCpu(e);
    const row = e.peek('person_row', 1), leg = (q, side) => e.peek(side ? 'row_r' : 'row_l', e.peek('person_map_m', row + q * 3 + 2));
    const oamHas = (t) => { for (let i = 0; i < 64; i++) if (e.nes.cpu.mem[0x200 + i * 4] < 0xEF && e.nes.cpu.mem[0x201 + i * 4] === t) return true; return false; };
    let sl = 0, dirOk = 0, shown = 0, shot = 0;
    const px = (p) => e.peek16('plx', 2 * p) >> 6;
    for (let f = 0; f < 60 * 60 * 3 && app(e) === AS.MATCH; f++) {
      e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 3 ? 1 : 0);
      e.run(1);
      for (let p = 0; p < 2; p++) {
        const q = e.peek('pose_now', p) & 63;
        if ((q !== 36 && q !== 39) || e.peek('ms') === 5) continue;   /* (3.47 : pas le ralenti vidéo d'une contestation, qui rejoue les poses) */
        sl++;
        /* (3.25) vers la droite : pose 39 (jambe droite tendue), vers la
           gauche : 36 ; jamais de miroir (la raquette reste à droite) */
        const dx = px(p) - e.peek('sl_ox', p);
        if ((dx === 0 || (dx > 0) === (q === 39)) && e.peek('flip_cache', p) === 0) dirOk++;
        if (oamHas(leg(q, 0)) || oamHas(leg(q, 1))) shown++;
        if (process.env.SHOT && surf === 0 && shot < 3 && sl % 5 === 3) { e.setRender(true); e.run(1); e.screenshot(`${process.env.SHOT}_glissade${shot++}.png`); e.setRender(false); }
      }
    }
    if (surf === 0) check(sl > 20 && dirOk === sl && shown >= sl * 0.8, `terre battue : glissade ${sl} images, ${dirOk} dans le sens du mouvement sans miroir (3.25), tuile à l'écran ${shown} fois`);
    else check(sl === 0, `gazon : pas de glissade (${sl} images)`);
  }
}
}
if (sec('Version 3.25 : balles dehors nommées')) {
console.log('Version 3.25 : balles dehors nommées');
{
  // (3.43) balle dehors pendant l'échange : l'annonce reste « DEHORS », sans
  // « BALLE LONGUE / LARGE » ni la distance (« DE 23 CM ») : la distance
  // n'est montrée qu'au zoom des ralentis (lu 4 images après la fin du
  // point : le texte est entier)
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0 }); allCpu(e);
  const txt = (s) => { let t = ''; for (let i = 0; i < 14; i++) t += String.fromCharCode(e.peek(s, i)); return t.trim(); };
  let pm = 0, wait = -1, named = 0, dist = 0, plain = 0; const ex = [];
  for (let f = 0; f < 60 * 60 * 10 && app(e) === AS.MATCH && plain < 12; f++) {
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 3 ? 1 : 0);
    e.run(1); const ms = e.peek('ms');
    if (ms === 3 && pm !== 3) wait = 4;
    if (wait > 0 && --wait === 0) {
      const a = txt('msg1'), b = txt('msg2');
      if (a === 'DEHORS') { plain++; if (/^DE \d/.test(b)) dist++; }
      if (a.startsWith('BALLE L')) { named++; if (ex.length < 4) ex.push(a + ' ' + b); }
    }
    pm = ms;
  }
  check(plain >= 5 && named === 0 && dist === 0, `balles dehors : annonce DEHORS (${plain} balles), jamais « BALLE LONGUE / LARGE » (${named}${ex.length ? ' : ' + ex.join(' ; ') : ''}) ni la distance (${dist}) hors des ralentis`);
}
}
if (sec('Version 3.28 : délai du service de l\'ordinateur au hasard')) {
console.log('Version 3.28 : délai du service de l\'ordinateur au hasard');
{
  // l'ordinateur au service : entre sa mise en place et le lancer de balle,
  // un délai tiré au hasard (0,5 à 1,5 s), et non toujours le même
  // (avec un joueur humain : l'ordinateur attend qu'il ferme le bandeau du
  // score, puis jusqu'à 3.27 toujours 40 trames)
  const e = boot(); e.bandSkip = false; startWith(e, { FMT: 3, REPLAY: 0 });
  const waits = []; let t = -1, pm = -1;
  for (let f = 0; f < 60 * 60 * 15 && app(e) === AS.MATCH && waits.length < 12; f++) {
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 13 ? 1 : 0);
    const ms = e.peek('ms');
    if (ms === 0 && e.peek('sc_server') === 0 && e.peek('band_hold') && (e.peek('hl_flags') & 4)) { e.tap('A'); e.run(4); continue; }   /* (il ferme le bandeau avant de servir) */
    if (ms === 0 && e.peek('sc_server') === 0 && !e.peek('band_hold')) { e.tap('A'); e.run(20); e.tap('A'); continue; }   /* (le joueur sert) */
    if (ms === 0 && e.peek('sc_server') === 1 && e.peek('band_hold') === 1 && (e.peek('hl_flags') & 4)) { e.tap('A'); t = 0; continue; }   /* (il ferme le bandeau : l'ordinateur peut servir) */
    e.run(1);
    if (t >= 0 && e.peek('ms') === 0) t++;
    if (e.peek('ms') === 1 && pm === 0 && t > 0) { waits.push(t); t = -1; }
    pm = e.peek('ms');
  }
  const lo = Math.min(...waits), hi = Math.max(...waits), n = new Set(waits).size;
  check(waits.length >= 6 && n >= 4 && hi - lo >= 20, `délai avant le lancer, bandeau fermé par le joueur : au hasard (${waits.length} services, ${n} durées différentes, de ${lo} à ${hi} trames : ${waits.join(' ')})`);
}
}
if (sec('Version 3.29 : revers sans miroir')) {
console.log('Version 3.29 : revers sans miroir');
{
  // côté revers (balle à gauche), la raquette reste dans la main droite :
  // seuls le revers à deux mains (préparation, armé, impact, fin : les deux
  // mains sur le manche) et le plongeon sont encore dessinés en miroir ;
  // coupé, amortie, volée de revers (pose 40), balle lointaine à gauche
  // (pose 41), smash, service et relevé du plongeon : sans miroir
  const okMir = new Set([8, 21, 22, 23, 24]), bad = {}, seen = {};
  let mir = 0, shown = 0, n40 = 0;
  for (let mt = 0; mt < 3 && (mt === 0 || shown < 10 || !(seen[41] > 0)); mt++) {   /* (3.45 : jusqu'à trois matchs : selon le hasard, les revers d'un match peuvent tous être joués en course) */
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0, SURF: [0, 2, 1][mt] }); allCpu(e);
  const row = e.peek('person_row', 1), tl = (q) => [e.peek('row_l', e.peek('person_map_m', row + q * 3 + 1)), e.peek('row_l', e.peek('person_map_f', row + q * 3 + 1))];   /* (silhouette d'homme ou de femme ; joueur du haut, vu de face : le joueur du bas vu de dos a son buste « bras caché » dans une case à part) */
  const oamHas = (t) => { for (let i = 0; i < 64; i++) if (e.nes.cpu.mem[0x200 + i * 4] < 0xEF && e.nes.cpu.mem[0x201 + i * 4] === t) return true; return false; };
  for (let f = 0; f < 60 * 60 * 6 && app(e) === AS.MATCH; f++) {
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 13 ? 1 : 0);
    e.run(1);
    if (e.peek('ms') !== 2 && e.peek('ms') !== 0) continue;
    for (let p = 0; p < 2; p++) {
      const q = e.peek('pose_now', p) & 63;
      seen[q] = (seen[q] || 0) + 1;
      if (e.peek('flip_cache', p)) { mir++; if (!okMir.has(q)) bad[q] = (bad[q] || 0) + 1; }
      if (q === 40 && p === 1) { n40++; if (tl(40).some(oamHas)) shown++; }
    }
  }
  }
  const nb = Object.values(bad).reduce((a, b) => a + b, 0);
  check(nb === 0 && mir > 100, `revers : en miroir seulement les poses à deux mains et le plongeon (${mir} images en miroir ; autres : ${JSON.stringify(bad)})`);
  check((seen[40] || 0) > 20 && (seen[41] || 0) > 0 && shown >= 10, `revers à une main (pose 40 : ${seen[40] || 0} images, tuile à l'écran ${shown}/${n40} ; 3.31 : le joueur qui se déplace pendant le coup est dessiné en course de profil, comme pour les autres coups) et balle lointaine à gauche (pose 41 : ${seen[41] || 0}), sans miroir`);
}
}
if (sec('Version 3.31 : placement au service, vitesse vers le filet')) {
console.log('Version 3.31 : placement au service, vitesse vers le filet');
{
  // receveur : première balle, 8 px derrière la ligne sur dur (environ
  // 1 m) ; seconde balle, 2 px ; serveur du bas : 3 px (avant 8), du haut 2
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0, SURF: 2 }); allCpu(e);
  const seen = {}, bad = [];
  for (let f = 0; f < 60 * 60 * 15 && app(e) === AS.MATCH && Object.keys(seen).length < 6; f++) {   /* (3.41 : 15 min au plus, un premier jeu à rallonge peut durer 4 min ; arrêt dès les 6 cas vus) */
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 13 ? 1 : 0);
    e.run(1);
    if (e.peek('ms') !== 0 || e.peek('cer')) continue;
    const s = e.peek('sc_server'), fl = e.peek('faults');
    for (const p of [s, s ^ 1]) {
      const y = e.peekS16('ply', p * 2) >> 6, top = y < 132, d = top ? 48 - y : y - 216;
      const want = p === s ? (top ? 2 : 3) : (fl ? 2 : 8);
      const k = (p === s ? 'serveur ' : 'receveur ') + (top ? 'haut' : 'bas') + (p === s ? '' : fl ? ' 2e' : ' 1re');
      seen[k] = d; if (d !== want) bad.push(k + ' ' + d);
    }
  }
  check(Object.keys(seen).length >= 5 && bad.length === 0, `service : recul derrière la ligne (${Object.entries(seen).map(([k, v]) => k + ' ' + v + ' px').join(', ')})${bad.length ? ' ; écarts : ' + bad.slice(0, 4).join(', ') : ''}`);
}
{
  // joueur humain : vers le filet, 11/16 de la vitesse latérale ; en
  // diagonale, 3/4 sur chaque axe ; sur terre battue, départ progressif
  const run = (surf) => {
    const e = boot(); startWith(e, { FMT: 3, REPLAY: 0, SURF: surf });
    runUntil(e, () => e.peek('ms') === 2 && e.peek('rally_hits') >= 1 && e.peek('hitter') === 0 || app(e) !== AS.MATCH, 60 * 60 * 2, () => {
      if (e.peek('ms') === 0 && e.peek('sc_server') === 0) { e.tap('A'); e.run(20); e.tap('A'); }
    });
    const d = (btns, n) => { const bot = e.peekS16('ply', 0) > 132 * 64; e.poke('b_live', 0); e.poke('b_vis', 0); e.poke('plx', 0, 0); e.poke('plx', 128 * 64 >> 8, 1); e.poke('ply', 0, 0); e.poke('ply', (bot ? 208 : 56) * 64 >> 8, 1); e.run(12);   /* (3.42 : au centre de sa moitié, balle hors jeu : selon le match tiré, il butait sur une limite ou frappait pendant la mesure) */
      btns.forEach(b => e.down(b)); const r = []; let x = e.peekS16('plx', 0), y = e.peekS16('ply', 0); for (let i = 0; i < n; i++) { e.run(1); const x2 = e.peekS16('plx', 0), y2 = e.peekS16('ply', 0); r.push([Math.abs(x2 - x), Math.abs(y2 - y)]); x = x2; y = y2; } btns.forEach(b => e.up(b)); e.run(12); return r; };
    e.run(16);   /* (fin du geste et du pas après le service) */
    const up = e.peekS16('ply', 0) > 132 * 64 ? 'UP' : 'DOWN', side = e.peekS16('plx', 0) > 128 * 64 ? 'LEFT' : 'RIGHT';
    return { lat: d([side], 12), vert: d([up], 12), diag: d([side === 'LEFT' ? 'RIGHT' : 'LEFT', up], 6) };
  };
  const g = run(1), c = run(0);
  const L = g.lat[5][0], V = g.vert[5][1], DX = g.diag[3][0], DY = g.diag[3][1];
  check(L >= 120 && Math.abs(V * 16 - L * 11) <= 32 && Math.abs(DX * 4 - L * 3) <= 8 && Math.abs(DY * 4 - V * 3) <= 8,
    `gazon : latéral ${L}, vers le filet ${V} (11/16 : ${(V / L).toFixed(3)}), diagonale ${DX} et ${DY} (/64 px par trame)`);
  const c0 = c.lat[0][0], c11 = c.lat[11][0];
  check(c0 <= 20 && c11 >= L - 4 && g.lat[0][0] >= L - 4, `terre battue : départ progressif (${c.lat.map(v => v[0]).join(' ')} ; gazon : ${g.lat[0][0]} dès la première trame)`);
}
}
if (sec('Version 3.34 : le coup du set')) {
console.log('Version 3.34 : le coup du set');
{
  // chaque point gagné sur un coup est noté (cds.c) ; à la fin du set, avant
  // l'écran du set, le gros plan HD du joueur avec « COUP DU SET » et le coup
  const e = boot(); startWith(e, { FMT: 1, REPLAY: 0, SURF: 1 }); allCpu(e);
  let card = 0, txt = '', title = '', after = '', sc = 0, sp = -1;
  for (let f = 0; f < 60 * 60 * 10; f++) {
    if (app(e) === AS.MATCH) {
      e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 13 ? 1 : 0);
      if (e.peek('ms') === 0 && e.peek('sc_set_no') === 0 && e.peek('cds_sc') > 0) { e.poke('sc_games', 5, 0); e.poke('sc_games', 0, 1); }   /* (un coup noté : fin du set rapprochée) */
    }
    e.run(1);
    if (app(e) !== AS.MATCH && scr(e) === 16) {
      if (!card) { sc = e.peek('cds_sc'); sp = e.peek('cds_p'); for (let i = 0; i < 16 && e.peek('cds_txt', i); i++) txt += String.fromCharCode(e.peek('cds_txt', i)); }
      if (++card === 60) { for (let i = 0; i < 11; i++) title += String.fromCharCode(e.peek('hl_txt', i)); }
    }
    if (app(e) !== AS.MATCH && scr(e) === SS.SETBREAK) { e.run(40); after = e.text(0, 5, 32).replace(/\0/g, ' ').trim().slice(0, 12); break; }
  }
  check(card > 30 && sc > 0 && sp >= 0 && sp < 2 && title === 'COUP DU SET' && txt.length > 3 && after === '1ER SET POUR' && e.peek('cds_sc') === 0,
    `coup du set : carte ${card} images (note ${sc}, joueur ${sp}, « ${title} », « ${txt} »), puis l'écran du set (« ${after} ») ; note remise à zéro (${e.peek('cds_sc')})`);
}
}
if (sec('Version 3.37 : arbitre vivant')) {
console.log('Version 3.37 : arbitre vivant');
{
  // SILENCE : après un grand point, le public crie encore au service ;
  // l'arbitre l'annonce (bandeau fermé) et le service attend la fin
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0, SURF: 1 }); allCpu(e);
  let natural = 0, forced = 0, shown = '', tossEarly = 0, served = 0, prevMs = -1, pts = 0;
  for (let f = 0; f < 60 * 60 * 6 && app(e) === AS.MATCH && served < 3; f++) {
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 13 ? 1 : 0);
    const ms = e.peek('ms');
    if (ms === 3 && prevMs !== 3) { pts++; if (e.peek('ump_loud') === 1) natural++; else if (pts % 4 === 0 && e.peek('end_reason') !== 1) { e.poke('ump_loud', 1); e.poke('ump_t', 0); forced++; } }
    prevMs = ms;
    const loud = e.peek('ump_loud');
    e.run(1);
    if (loud && e.peek('ms') === 1) tossEarly++;
    if (loud === 1 && e.peek('ump_loud') === 2) { e.run(2); shown = e.text(9, 2, 14).replace(/\0/g, ' ').trim() + ' / ' + e.text(9, 3, 14).replace(/\0/g, ' ').trim(); }
    if (loud === 2 && e.peek('ump_loud') === 0) served++;
  }
  check(served >= 3 && shown === 'SILENCE, / MERCI BIEN' && tossEarly === 0,
    `silence : annonce « ${shown} » (${served} fois ; ${natural} après un grand point, ${forced} provoquées), aucun lancer pendant l'annonce (${tossEarly})`);
}
{
  // retard au service : le joueur humain qui ne sert pas pendant 10 s (3.38)
  // reçoit un avertissement ; au retard suivant, il perd un service
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0, SURF: 1 }); e.tvSkip = false;
  const ready = () => e.peek('ms') === 0 && e.peek('sc_server') === 0 && !e.peek('band_hold') && !e.peek('cer') && !e.peek('msg_timer') && !e.peek('ump_loud');
  runUntil(e, () => ready() || app(e) !== AS.MATCH, 60 * 60 * 6, () => {
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 13 ? 1 : 0);
    if (e.peek('band_hold')) e.tap('A');
  });
  const f0 = e.peek('faults');
  let warnAt = -1, warn = '', faultAt = -1, msg = '';
  for (let f = 0; f < 2000; f++) {
    e.run(1);
    const hud = () => e.text(9, 2, 14).replace(/\0/g, ' ').trim() + ' / ' + e.text(9, 3, 14).replace(/\0/g, ' ').trim();
    if (warnAt < 0 && e.peek('msg_timer')) { warnAt = f; e.run(3); f += 3; warn = hud(); }
    if (e.peek('ms') === 3) { faultAt = f; e.run(3); msg = hud(); break; }
  }
  check(ready && warnAt >= 590 && warnAt <= 605 && warn === 'AVERTISSEMENT. / TEMPS ECOULE' && faultAt > warnAt + 590 && msg === 'FAUTE. / TEMPS ECOULE' && f0 === 0,
    `retard au service : avertissement après ${warnAt} images (« ${warn} »), puis service perdu après ${faultAt} (« ${msg} »)`);
}
}
if (sec('Version 3.37 : coup de colère')) {
console.log('Version 3.37 : coup de colère');
{
  // après des fautes directes, un joueur (selon son caractère) fracasse sa
  // raquette : trois fois levée puis au sol ; l'arbitre donne un
  // avertissement, puis un point de pénalité (joué avant le service)
  let scenes = 0, seq = '', slams = 0, warn = '', pen = '', penOk = 0, tossDuringPen = 0, msgs = [], bandIn = 0;
  for (let mt = 0; mt < 3 && penOk < 1; mt++) {   /* (3.45 : jusqu'à trois matchs : selon le hasard, un match peut finir après une seule scène) */
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0, SURF: [2, 1, 3][mt], P1: 2, P2: 1 }); allCpu(e);   /* (3.42 : joueur 0 au caractère le plus emporté, joueur 1 jamais en colère : avertissement puis pénalité pour le même joueur, quel que soit le match tiré) */
  const hud = () => e.text(9, 2, 14).replace(/\0/g, ' ').trim() + ' / ' + e.text(9, 3, 14).replace(/\0/g, ' ').trim();
  for (let f = 0; f < 60 * 60 * 20 && app(e) === AS.MATCH && penOk < 1; f++) {
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 13 ? 1 : 0);
    e.poke('ang_err', 8, 0);   /* (3.41 : colères plus rares, une vers la fin du match au mieux ; ici, longue série de fautes maintenue pour en provoquer deux, tirage au sort du jeu compris : le test porte sur la scène, pas sur sa fréquence) */
    const a0 = e.peek('ang_t');
    e.run(1);
    if (a0 || !e.peek('ang_t')) continue;
    scenes++; const p = e.peek('ang_p');
    let s = '', sl = 0, m = '';
    for (let k = 0; k < 110 && !m; k++) {
      const q = e.peek('pose_force', p); s += q === 10 ? 'H' : q === 17 ? 'A' : '?';
      if (e.peek('band_vis') && e.peek('ang_t')) bandIn++;   /* (3.38 : le bandeau attend la fin de la scène) */
      if (e.peek('perf_t') === 8) sl++;
      if (process.env.SHOT && scenes === 1 && [5, 11, 22, 60].includes(k)) { e.setRender(true); e.run(1); e.screenshot(process.env.SHOT + '_colere' + k + '.png'); k++; }
      e.run(1);
      const h = hud(); if (/^(AVERTISSEMENT|PENALITE)/.test(h)) m = h;
    }
    for (let g = 0; g < 200 && e.peek('ang_t'); g++) { if (e.peek('band_vis')) bandIn++; e.run(1); }   /* (3.39 : ni pendant la pose gardée, jusqu'à la fin du point mort) */
    if (!seq) { seq = s; slams = (s.match(/HA/g) || []).length; }
    msgs.push(m);
    if (m.startsWith('AVERTISSEMENT')) warn = m;
    else if (m.startsWith('PENALITE')) {
      pen = m; const w = (p & 1) ^ 1, pts = e.peek('st_points', w);
      for (let g = 0; g < 900 && !(e.peek('ms') === 3 && e.peek('pending_winner') === w && e.peek('st_points', w) === pts + 1); g++) { if (e.peek('ms') === 1) tossDuringPen++; e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 13 ? 1 : 0); e.run(1); }
      if (e.peek('st_points', w) === pts + 1 && e.peek('pen_pend') === 0) penOk++;
    }
  }
  }
  check(scenes >= 2 && /^\?{0,3}H{8,11}A{9,12}H{9,12}A{9,12}H{9,12}A+$/.test(seq) && slams === 3 && warn === 'AVERTISSEMENT. / RAQUETTE JETEE' && pen === 'PENALITE / UN POINT' && penOk === 1 && tossDuringPen === 0 && bandIn === 0,
    `colère : ${scenes} scènes (${seq}, ${slams} chocs au sol ; annonces : ${msgs.join(', ')}), « ${warn} », puis « ${pen} » et le point donné à l'adversaire sans service (${penOk}, lancers ${tossDuringPen}) ; bandeau pendant la scène : ${bandIn} trames`);
}
}
if (sec('Version 3.37 : interruption pour la pluie')) {
console.log('Version 3.37 : interruption pour la pluie');
for (const view of [0, 1]) {
  // pluie : à un changement de côté (au moins 5 jeux joués), l'averse
  // interrompt le match ; la bâche couvre le court, puis la pluie cesse et
  // le match reprend au sec
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0, SURF: 1, COND: 2, VIEW: view }); allCpu(e); e.cerSkip = false;
  const hud = () => e.text(9, 2, 14).replace(/\0/g, ' ').trim() + ' / ' + e.text(9, 3, 14).replace(/\0/g, ' ').trim();
  let poked = false, before = '';
  const glyphs = (vm) => [0x270, 0x2B0, 0x2C0, 0x3E0, 0x3F0].map(a => Array.from(vm.slice(a, a + 16)).join()).join('|');   /* (motifs « ' + , > ? ») */
  const chStart = glyphs(e.nes.ppu.vramMem);   /* (au début du match) */
  const ends = new Set();   /* (3.41) perspective : bouts du rouleau aux bords en biais (glyphes ? ' + ,) */
  let walk = 0, moved = 0, ry = -1;
  runUntil(e, () => e.peek('rd_st') === 1 || app(e) !== AS.MATCH, 60 * 60 * 12, () => {
    /* (3.41) la pluie ne tombe qu'une fois sur deux au changement de côté : tant qu'elle n'est pas tombée, retour à 2-2 (5 jeux au changement suivant ; le format court finit à 4 jeux) */
    { const gg = e.peek('sc_games', 0) + e.peek('sc_games', 1); if (e.peek('ms') === 0 && !e.peek('cer') && !e.peek('rd_done') && gg !== 4) { e.poke('sc_games', 2, 0); e.poke('sc_games', 2, 1); e.poke('sc_points', 3, 0); e.poke('sc_points', 3, 1); poked = true; walk = moved = 0; } }
    if (e.peek('cer') === 4) { walk++; if (e.peek('rain_y') !== ry) moved++; }   /* (3.39 : la pluie tombe pendant la marche vers les chaises ; figée : 0 ; 3.41 : seuil 40 %, en perspective les images rattrapées ne bougent pas les gouttes, environ une sur deux sur une marche courte) */
    ry = e.peek('rain_y');
  });
  const g = e.peek('sc_games', 0) + e.peek('sc_games', 1), started = e.peek('rd_st') === 1;
  e.run(12); before = hud();
  let cover = 0, umb = 0, after = '', cond = -1, same = -1, seated = 1, glyph = -1;
  const vm = e.nes.ppu.vramMem, nt0 = Array.from(vm.slice(0x2000, 0x2400));
  /* vue de dessus : rangées de tuiles de la toile ; (3.38) perspective : la
     toile se propage par la palette, zones de la palette du court (0) des
     paires de rangées 2 à 6 et 8 à 14 passées sur la palette 1 */
  const rows = [[6, 6, 25], [10, 6, 25], [14, 6, 25], [17, 6, 25], [22, 6, 25], [27, 6, 25]];
  const pairs = [2, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, 14], quad = (at, p, x) => (at[0x3C0 + (p >> 1) * 8 + (x >> 1)] >> ((p & 1) * 4 + (x & 1) * 2)) & 3;
  let total = 0;
  if (view) { for (const p of pairs) for (let x = 0; x < 16; x++) if (quad(nt0, p, x) === 0) total++; }
  else for (const [, x0, x1] of rows) total += x1 - x0 + 1;
  let presses = 0, endT = 0;
  for (let f = 0; f < 1200 && e.peek('rd_st'); f++) {
    if (e.peek16('rd_t') > 70 && e.peek16('rd_t') < 500 && f % 25 === 0) { e.tap(f % 50 ? 'START' : 'A', 1, 2, 0); presses++; }   /* (3.39 : ni accélérée ni passée) */
    e.run(1); endT = Math.max(endT, e.peek16('rd_t'));
    if (e.peek('cer') !== 5) seated = 0;
    if (view && e.peek16('rd_t') < 140) for (let i = 6 * 32; i < 29 * 32; i++) { const t = vm[0x2000 + i]; if (t === 0x3F || t === 0x27 || t === 0x2B || t === 0x2C) ends.add(t.toString(16) + ((i & 31) < 16 ? 'g' : 'd')); }
    if (e.peek16('rd_t') >= 20 && !before.startsWith('INTER')) before = hud();   /* (perspective : images rattrapées, le compteur peut sauter de 2) */
    if (e.peek16('rd_t') >= 450 && e.peek16('rd_t') < 460 && cover === 0) {
      if (view) { const at = Array.from(vm.slice(0x2000, 0x2400)); for (const p of pairs) for (let x = 0; x < 16; x++) if (quad(nt0, p, x) === 0 && quad(at, p, x) === 1) cover++; }
      else for (const [y, x0, x1] of rows) for (let x = x0; x <= x1; x++) if (vm[0x2000 + y * 32 + x] === 0x3E) cover++;   /* (3.38 : toile unie) */
      umb = e.peek('pal_buf', view ? 5 : 3);   /* (gris de la toile) */
    }
  }
  e.run(4); after = hud(); cond = e.peek('cfg', 15);
  /* court rendu tuile pour tuile (rangées 6 à 28, colonnes 5 à 26 ; 3.42 : les colonnes 4 et 27 sont au public, qui se lève ou suit la balle selon le match tiré), motifs « > » et « ? » d'origine */
  same = 0; const dif = []; for (let i = 0x3C0; i < 0x400; i++) if (vm[0x2000 + i] !== nt0[i]) same++;   /* (attributs rendus) */
  for (let i = 6 * 32; i < 29 * 32; i++) if ((i & 31) >= 5 && (i & 31) < 27 && vm[0x2000 + i] !== nt0[i]) { same++; if (dif.length < 12) dif.push((i >> 5) + ',' + (i & 31) + ':' + nt0[i].toString(16) + '>' + vm[0x2000 + i].toString(16)); }
  if (same && process.env.DBG) console.log(dif.join(' '));
  glyph = glyphs(vm) === chStart ? 1 : 0;
  check(started && endT >= (view ? 600 : 650) && presses > 10 && g >= 5 && walk > 10 && moved >= walk * 0.4 && before === 'INTERRUPTION / AVERSE' && cover === total && total > 0 && umb === 0x00 && e.peek('pal_buf', view ? 5 : 3) !== 0x00 && seated && after === 'ON REPREND / LE JEU' && cond === 0 && e.peek('rd_done') === 1 && same === 0 && glyph === 1 && (!view || [...ends].sort().join() === '27d,2bg,2cd,3fg'),
    `pluie (${view ? 'perspective' : 'vue de dessus'}) : durée ${endT} trames malgré ${presses} appuis, gouttes en mouvement vers les chaises (${moved}/${walk} images), après ${g} jeux, « ${before} », joueurs assis (${seated}), toile grise (${umb.toString(16)}, couleur rendue : ${e.peek('pal_buf', view ? 5 : 3).toString(16)}), bâche déroulée (${cover}/${total} ${view ? 'zones' : 'tuiles'}), puis « ${after} », condition ${cond}, bâche enroulée (${same} tuiles différentes du court d'origine, motifs rétablis ${glyph})${view ? `, bouts du rouleau aux bords en biais : ${[...ends].sort().join(' ')}` : ''}`);
}
}
if (sec('Version 3.37 : vitrine des trophées')) {
console.log('Version 3.37 : vitrine des trophées');
{
  // un tournoi gagné : une coupe de plus dans l'album (sauvegardé), avec le
  // numéro de la compétition et l'adversaire battu en finale ; page 5 du
  // palmarès, VITRINE DES TROPHEES
  const { e } = playComp(0, {}, () => true);
  const a = (k) => e.peek('sw_alb', k), opp = e.peek('c_pl', e.peek('c_pod', 1));
  const okA = a(0) === 65 && a(1) === 1 && (a(2) & 15) === 0 && a(3) === e.peek('sv', 29) && a(3) > 0 && a(4) === opp;
  for (let k = 0; k < 40 && !(app(e) === AS.SCREENS && scr(e) === SS.TITLE); k++) { e.tap(k & 1 ? 'B' : 'A'); e.run(20); }   /* (retour à l'écran titre) */
  e.run(30); e.tap('UP'); e.run(4); e.tap('A'); e.run(40);   /* (3.90 : PALMARÈS, dernier onglet) */
  for (let k = 0; k < 6; k++) { e.tap('RIGHT'); e.run(30); }   /* (3.98 : par les DÉFIS 2/3 et 3/3) */
  const tx = (y) => e.text(0, y, 32).replace(/\0/g, ' ');
  let t = ''; for (let y = 5; y < 24; y++) t += tx(y) + '|';
  let cups = 0; for (let i = 0; i < 64; i++) { const y = e.nes.cpu.mem[0x200 + i * 4], x = e.nes.cpu.mem[0x203 + i * 4]; if ((x === 18 || x === 26) && (y === 54 || y === 62)) cups++; }
  const l7 = tx(7).trim(), l8 = tx(8).trim();
  check(okA && e.peek('pal_page') === 4 && t.includes('VITRINE DES TROPHEES') && l7.startsWith('TOURNOI') && l8.startsWith('FINALE') && l8.endsWith('#' + a(3)) && cups === 4,
    `vitrine : album ${okA ? 'à jour' : 'faux'} (${[0, 1, 2, 3, 4].map(a)}), page ${e.peek('pal_page')} : « ${l7.replace(/ +/g, ' ')} » / « ${l8.replace(/ +/g, ' ')} », coupe ${cups}/4 sprites`);
  // effacement du palmarès : l'album aussi
  e.tap('SELECT'); e.run(4); e.tap('SELECT'); e.run(40);
  let t2 = ''; for (let y = 5; y < 14; y++) t2 += tx(y) + '|';
  check(a(1) === 0 && t2.includes('PAS ENCORE DE TITRE'), `vitrine vidée avec le palmarès (« ${t2.replace(/ +/g, ' ').slice(0, 60)} »)`);
}
{
  // (3.40) au-delà de 8 titres : seconde page (titres 9 et 10)
  const e = boot();
  e.poke('sw_alb', 65, 0); e.poke('sw_alb', 10, 1);
  for (let i = 0; i < 10; i++) { e.poke('sw_alb', i % 7, 2 + i * 3); e.poke('sw_alb', 20 - i, 3 + i * 3); e.poke('sw_alb', i, 4 + i * 3); }
  let s = 0x5A; for (let i = 0; i < 32; i++) s = (((s << 1) | (s >> 7)) & 255) ^ e.peek('sw_alb', i); e.poke('sw_alb', s, 32);
  e.run(30); e.tap('UP'); e.run(4); e.tap('A'); e.run(40);   /* (3.90 : PALMARÈS, dernier onglet) */
  for (let k = 0; k < 7; k++) { e.tap('RIGHT'); e.run(30); }   /* (3.98 : par les DÉFIS 2/3 et 3/3) */
  const tx = (y) => e.text(0, y, 32).replace(/\0/g, ' ');
  const pg = e.peek('pal_page'), head = tx(5).trim().replace(/ +/g, ' '), l7 = tx(7).trim().replace(/ +/g, ' '), l9 = tx(9).trim().replace(/ +/g, ' '), l11 = tx(11).trim();
  let cups = 0; for (let i = 0; i < 64; i++) { const x = e.nes.cpu.mem[0x203 + i * 4], y = e.nes.cpu.mem[0x200 + i * 4]; if ((x === 18 || x === 26) && y < 0xEF) cups++; }
  e.tap('RIGHT'); e.run(30); const back = e.peek('pal_page');
  check(pg === 5 && head === 'VITRINE DES TROPHEES 2/2' && l7.startsWith('POULES') && l9.startsWith('CHAMPIONNAT') && l11 === '' && cups === 8 && back === 6,
    `vitrine, seconde page (${pg}) : « ${head} », « ${l7} », « ${l9} », ${cups / 4} coupes, puis retour à la page ${back}`);
}
}
if (sec('Version 3.40 : bras levés')) {
console.log('Version 3.40 : bras levés');
{
  // nouvelle pose 31 (jeu C) : bras levés debout, raquette brandie, après un
  // très long échange (tout le monde) ou selon le personnage ; ses tuiles à
  // l'écran ; l'assise (42) toujours de profil au changement de côté
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0, SURF: 2, P1: 1, P2: 4 }); allCpu(e); e.cerSkip = false;
  const oamHas = (t) => { for (let i = 0; i < 64; i++) if (e.nes.cpu.mem[0x200 + i * 4] < 0xEF && e.nes.cpu.mem[0x201 + i * 4] === t) return true; return false; };
  const top = (ch, r) => e.peek('row_l', e.peek(e.peek('char_female', ch) ? 'person_map_f' : 'person_map_m', e.peek('person_row', r) + 31 * 3));   /* (3.42 : de face ou de dos selon la moitié du court) */
  let cheer = 0, shown = 0, sit = 0, sitProf = 0, longR = 0, vis = 0;
  for (let f = 0; f < 60 * 60 * 6 && app(e) === AS.MATCH && (cheer < 40 || sit < 30); f++) {
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 3 ? 1 : 0);
    e.run(1);
    for (let p = 0; p < 2; p++) {
      const q = e.peek('pose_now', p) & 63;
      if (q === 31) { cheer++; if (e.peek('rally_hits') >= 12) longR++; if (!e.peek('band_vis') || e.peekS16('ply', p * 2) < 132 * 64) { vis++; const ch = e.peek('cfg', 6 + p); if (e.peek('swap_on') === 1 && (oamHas(top(ch, 0)) || oamHas(top(ch, 1)))) shown++; } }   /* (3.42 : sauf le joueur du bas sous le bandeau du score, qui le cache) */
      if (e.peek('pose_force', p) === 42) { sit++; if ((e.peek('pose_now', p) & 63) === 42) sitProf++; }
    }
  }
  check(cheer >= 20 && vis >= 10 && shown >= vis * 0.9 && sit > 20 && sitProf > 0,
    `bras levés : ${cheer} images (${longR} après un long échange), tuile du haut à l'écran ${shown} fois sur ${vis} hors du bandeau ; assise (42) au changement de côté : ${sit} images`);
}
}
if (sec('Version 3.41 : option INCIDENTS')) {
console.log('Version 3.41 : option INCIDENTS');
{
  // page des options : INCIDENTS OUI / NON (inc_off) ; NON : ni colère, ni
  // retard au service sanctionné, ni interruption pour la pluie
  const e = boot(); toMenu(e); openOpts(e);
  const r = rowOf(e, 30), y = menuY(e, r);
  const before = e.text(2, y, 28).replace(/\0/g, ' ').replace(/ +/g, ' ').trim();
  e.poke('cursor', r); e.run(4); e.tap('RIGHT'); e.run(10);
  const after = e.text(2, y, 28).replace(/\0/g, ' ').replace(/ +/g, ' ').trim(), off = e.peek('inc_off');
  e.tap('B'); e.run(20);
  setOpts(e, { FMT: 3, REPLAY: 0, SURF: 2, COND: 2, VIEW: 0 }); e.tap('START');
  for (let n = 0; n < 90 && app(e) === AS.SCREENS && scr(e) === SS.MENU; n++) e.run(1);
  passCustom(e); e.run(10);
  if (app(e) === AS.SCREENS && scr(e) === SS.PRESENT) { e.tap('A'); runUntil(e, () => app(e) === AS.MATCH, 60); e.run(2); }
  e.cerSkip = false; e.tvSkip = false;
  let ang = 0, warn = 0, rain = 0, f = 0, idle = 0, cpu = false, chg = 0;
  for (; f < 60 * 60 * 8 && app(e) === AS.MATCH && !(rain || chg >= 2); f++) {
    if (e.peek('ms') === 0 && !e.peek('cer') && e.peek('sc_games', 0) + e.peek('sc_games', 1) < 6) { e.poke('sc_games', 3, 0); e.poke('sc_games', 3, 1); }
    if (e.peek('band_hold')) e.tap('A');
    /* d'abord, le joueur humain ne sert pas pendant plus de 11 s ; ensuite l'ordinateur joue pour lui (changements de côté sous la pluie) */
    if (!cpu && e.peek('ms') === 0 && e.peek('sc_server') === 0 && !e.peek('band_hold') && !e.peek('cer')) { if (++idle > 700) { allCpu(e); cpu = true; } }
    if (e.peek('cer') === 5 && e.peek16('cer_t') === 2) chg++;
    e.run(1);
    if (e.peek('ang_t')) ang++;
    if (e.peek('tv_warn')) warn++;
    if (e.peek('rd_st') || e.peek('rd_done')) rain++;
  }
  const sv = e.peek('sw_view', 1);
  check(r >= 0 && before.endsWith('OUI') && after.endsWith('NON') && off === 1 && idle > 700 && chg >= 1 && ang === 0 && warn === 0 && rain === 0 && (sv & 4) === 4,
    `option INCIDENTS : « ${before} » puis « ${after} » ; en match (${f} images ; humain ${idle} images sans servir ; ${chg} changements de côté sous la pluie après 7 jeux) : colère ${ang}, avertissement ${warn}, interruption ${rain} ; gardée (${sv})`);
}
{
  // (3.41) écran des résultats : avertissements et sanctions, rangée 23 (3.78 : 24)
  const e = boot(); startWith(e, { FMT: 0, REPLAY: 0, SURF: 2 }); allCpu(e);
  e.run(30); e.poke('st_warn', 1, 0); e.poke('st_sanc', 2, 1); e.poke('st_spc', 0x12, 0); e.poke('st_spc', 0xA3, 1);   /* (4.01) + coups spéciaux gagnants, rangée 25 */
  runUntil(e, () => app(e) === AS.SCREENS && scr(e) === SS.RESULTS, 60 * 60 * 40);   /* (4.00 : jusqu'à 40 min, un set au jeu décisif dure plus de 20 min) */
  e.run(100);
  const row = e.text(2, 24, 28).replace(/\0/g, ' ').replace(/ +/g, ' ').trim();
  const want = `AVERT./SANCTIONS ${e.peek('st_warn', 0)}/${e.peek('st_sanc', 0)} ${e.peek('st_warn', 1)}/${e.peek('st_sanc', 1)}`;
  check(row === want && e.peek('st_warn', 0) >= 1 && e.peek('st_sanc', 1) >= 2, `résultats : « ${row} » (compteurs : ${want.slice(17)})`);
  // (4.01) la ligne qui alterne en bas (rangée 25) : 4e tour, cuillères gagnantes (4.03 : l'entre-jambes est retiré)
  const d = (n) => n > 9 ? '+' : String(n), c0 = e.peek('st_spc', 0), c1 = e.peek('st_spc', 1);
  const want2 = `CUILLERES ${d(c0 & 15)}-${d(c1 & 15)}`;
  let row2 = ''; runUntil(e, () => { row2 = e.text(1, 25, 30).replace(/\0/g, ' ').trim(); return row2.startsWith('CUILLERES'); }, 60 * 30);
  check(row2 === want2, `résultats, ligne du bas : « ${row2} » (cuillères gagnantes, équipe 1-équipe 2 ; plus de 9 : « + »)`);
}
}
if (sec('Version 3.41 : contestation')) {
console.log('Version 3.41 : contestation');
for (const rep of [0, 1]) {
  // le juge de ligne se trompe parfois sur une balle bonne au ras d'une ligne ;
  // après un DEHORS serré, l'équipe peut contester (SELECT, ou l'ordinateur) ;
  // verdict après la vidéo : APPEL CORRIGE (3.47b : point rejoué, ou rendu
  // au frappeur sur un coup gagnant évident) ou
  // APPEL CONFIRME (une contestation de moins, 3 par set) ; (3.41) seulement
  // avec RALENTIS à NON : avec les ralentis, ni erreur du juge ni contestation
  let bad = 0, win = 0, chal = 0, pts = 0, okWin = 0, flip = 0, corr = 0, human = -1, sel = 0, vid = 0, vidOn = 0, farBad = 0;
  const msgs = {}; let lmin = 9, lmax = 0;
  for (let mt = 0; mt < (rep ? 2 : 6) && (mt === 0 || (rep ? pts <= 30 : chal < 2 || bad < 1)); mt++) {   /* (3.47 : jusqu'à six matchs sans ralentis : avec certaines graines, trois matchs ne donnaient qu'une contestation) */   /* (3.45 : avec les ralentis, un 2e match si le premier, court, a moins de 31 points) */   /* (3.42 : jusqu'à trois matchs : selon le hasard tiré, un match peut n'avoir qu'un appel faux et une contestation) */
  const e = boot(); startWith(e, { FMT: 3, REPLAY: rep, SURF: [2, 1, 3, 0, 4, 5][mt] }); allCpu(e);
  let pb = 0, ps = 0, pm = 0;
  const hud = () => e.text(9, 2, 14).replace(/\0/g, ' ').trim() + '/' + e.text(9, 3, 14).replace(/\0/g, ' ').trim();
  for (let f = 0; f < 60 * 60 * 25 && app(e) === AS.MATCH; f++) {
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 13 ? 1 : 0);
    e.run(1);
    const b = e.peek('ch_bad'), s = e.peek('ch_st'), ms = e.peek('ms');
    if (b && !pb) { bad++; const d = e.peek('hl_bd') | (e.peek('hl_bd', 1) << 8), k = d >> 14; if (!(k === 2 || (k === 3 && ((d & 0x400) || (d & 0x3FF) < 14)))) farBad++; }   /* (3.47) le juge ne se trompe qu'à moins de 14 cm de la ligne */
    if (s === 1 && ps !== 1) {
      win++; if (ms === 3) okWin++;
      /* première fenêtre sans décision de l'ordinateur : un humain appuie sur SELECT */
      if (!rep && human < 0 && !e.peek('ch_cpu')) {
        const t = e.peek('ch_team'), c = e.addr('cfg') + CFG.CTRL + t;
        human = t; e.nes.cpu.mem[c] = 0; e.down('SELECT'); for (let q = 0; q < 30 && e.peek('ch_st') === 1; q++) e.run(1); e.up('SELECT'); sel = e.peek('ch_st');   /* (3.42 : tenu jusqu'à la contestation, 0,5 s au plus : la boucle du jeu peut être occupée quelques images au point mort) */ if (sel === 2) chal++; e.nes.cpu.mem[c] = 2;
      }
    }
    if (s === 2 && ps !== 2) chal++;
    if (s === 2 && ms === 5 && e.peek('hl_mode') === 2 && !vidOn) { vid++; vidOn = 1; } if (s !== 2) vidOn = 0;   /* (3.43) la vidéo : le zoom sur la trace */
    if (ms === 3 && pm !== 3) pts++; pm = ms;
    if (ps === 2 && s === 0) {
      /* (3.47b) appel faux corrigé : point rejoué (END_LET, première balle),
         ou rendu au frappeur sur un coup gagnant évident */
      const ew = e.peek('pending_winner') === e.peek('ch_team'), el = e.peek('end_reason') === 3 && e.peek('faults') === 0;
      e.run(30); const m = hud(); msgs[m] = (msgs[m] || 0) + 1;
      if (m.startsWith('APPEL RECTIFIE')) { corr++; if (m.endsWith('COUP GAGNANT') ? ew : el) flip++; }
    }
    for (const t of [0, 1]) { const v = e.peek('ch_left', t); lmin = Math.min(lmin, v); lmax = Math.max(lmax, v); }
    pb = b; ps = e.peek('ch_st');
  }
  }
  const verd = Object.entries(msgs).filter(([m]) => /^APPEL (CORRIGE\/(COUP GAGNANT|POINT REJOUE)|CONFIRME\/PLUS (QUE [12]|DE VIDEO))$/.test(m)).reduce((a, [, n]) => a + n, 0);
  if (rep) check(pts > 30 && bad === 0 && win === 0 && chal === 0,
    `contestation seulement sans ralentis : avec les ralentis (${pts} points), ni appel faux du juge de ligne (${bad}), ni fenêtre de contestation (${win})`);
  else check(pts > 20 && bad >= 1 && win >= 1 && okWin === win && chal >= 2 && sel === 2 && verd === chal && flip === corr && lmax <= 3 && lmin >= 0 && vid === chal && farBad === 0,   /* (3.46 : chaque contestation a sa vidéo ; avant, un appel faux sur une balle bonne à plus de 10 cm de la ligne n'en avait pas) */
    `contestation (ralentis non, ${pts} points) : ${bad} appel(s) faux du juge de ligne (${farBad} à 14 cm ou plus de la ligne), ${win} fenêtre(s) au point mort, ${chal} contestation(s), dont une par SELECT de l'équipe ${human} (état ${sel}), ${vid} avec la vidéo (zoom sur la trace ; 3.43) ; verdicts : ${Object.entries(msgs).map(([m, n]) => n + ' × « ' + m + ' »').join(', ')} ; point rejoué ou rendu (coup gagnant) comme annoncé ${flip} fois sur ${corr} appel(s) corrigé(s)`);
}
{
  // (3.44) fenêtre d'un joueur humain : 3,4 s ; un appui bref (5 images) au
  // bout de 2,5 s est pris (en 3.43, ms_timer, sur un octet, valait 24 au
  // lieu de 280 : la fenêtre se fermait aussitôt)
  let len = -1, msg = '', st = -1;
  for (const surf of [2, 0, 1, 3]) {   /* (3.71 : le match dépend du hasard ; si aucune fenêtre ne s'ouvre, une autre surface) */
  if (st >= 0) break;
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0, SURF: surf }); allCpu(e);
  for (let f = 0; f < 60 * 60 * 25 && app(e) === AS.MATCH && st < 0; f++) {
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 13 ? 1 : 0);
    e.run(1);
    if (e.peek('ch_st') === 1 && !e.peek('ch_cpu') && (e.nes.cpu.REG_PC + 1 - e.addr('wait_frame') & 0xFFFF) <= 16) {   /* (3.46 : seulement quand le jeu attend l'image ; au milieu d'une trame en retard, dans hud_update, la mise à jour du panneau qui suivait effaçait hud_dirty et le message n'était jamais affiché) */
      const t = e.peek('ch_team'), c = e.addr('cfg') + CFG.CTRL + t, ob = e.peek('cur_bank');
      e.nes.cpu.mem[c] = 0; e.poke('ch_st', 0); const cpu = e.nes.cpu, rg = ['REG_PC', 'REG_ACC', 'REG_X', 'REG_Y', 'REG_SP', 'REG_STATUS'].map(k => [k, cpu[k]]), fl = ['F_CARRY', 'F_ZERO', 'F_INTERRUPT', 'F_DECIMAL', 'F_OVERFLOW', 'F_SIGN'].map(k => [k, cpu[k]]); fcall(e, 'chal_open_f', { a: t, x: 0, bank: 24 }); fcall(e, 'set_bank', { a: ob }); for (const [k, v] of [...rg, ...fl]) cpu[k] = v;   /* (registres rendus : la boucle du jeu reprend où elle était) */   /* (la même fenêtre, ouverte pour un humain) */
      len = e.peek('ms_timer'); e.run(150); msg = e.text(9, 3, 14).replace(/\0/g, ' ').trim();
      e.down('SELECT'); e.run(5); e.up('SELECT'); e.run(2); st = e.peek('ch_st'); e.nes.cpu.mem[c] = 2;
    }
  }
  }
  check(len >= 200 && st === 2 && msg === 'SELECT : VIDEO', `contestation d'un humain : fenêtre de ${len} trames, « ${msg} » encore affiché après 2,5 s, appui bref sur SELECT pris (état ${st})`);
}
{
  // (3.75) START pendant « SELECT : VIDÉO » : pas de vidéo ni de pause,
  // l'appel reste et le jeu reprend aussitôt (au lieu d'attendre 3,75 s)
  let st = -1, pz = -1, tm = -1, back = -1;
  for (const surf of [2, 0, 1, 3]) {
  if (st >= 0) break;
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0, SURF: surf }); allCpu(e);
  for (let f = 0; f < 60 * 60 * 25 && app(e) === AS.MATCH && st < 0; f++) {
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 13 ? 1 : 0);
    e.run(1);
    if (e.peek('ch_st') === 1 && !e.peek('ch_cpu') && (e.nes.cpu.REG_PC + 1 - e.addr('wait_frame') & 0xFFFF) <= 16) {
      const t = e.peek('ch_team'), c = e.addr('cfg') + CFG.CTRL + t, ob = e.peek('cur_bank');
      e.nes.cpu.mem[c] = 0; e.poke('ch_st', 0); const cpu = e.nes.cpu, rg = ['REG_PC', 'REG_ACC', 'REG_X', 'REG_Y', 'REG_SP', 'REG_STATUS'].map(k => [k, cpu[k]]), fl = ['F_CARRY', 'F_ZERO', 'F_INTERRUPT', 'F_DECIMAL', 'F_OVERFLOW', 'F_SIGN'].map(k => [k, cpu[k]]); fcall(e, 'chal_open_f', { a: t, x: 0, bank: 24 }); fcall(e, 'set_bank', { a: ob }); for (const [k, v] of [...rg, ...fl]) cpu[k] = v;
      e.run(30); e.down('START'); e.run(3); e.up('START'); e.run(1);
      st = e.peek('ch_st'); pz = e.peek('paused'); tm = e.peek('ms_timer');
      back = 0; for (let q = 0; q < 120 && !back; q++) { e.run(1); if (e.peek('ms') !== 3) back = q + 1; }
      e.nes.cpu.mem[c] = 2;
    }
  }
  }
  check(st === 0 && pz === 0 && tm <= 30 && back > 0 && back <= 60, `START pendant « SELECT : VIDEO » : fenêtre fermée (état ${st}), pas de pause (${pz}), jeu repris en ${back} trame(s)`);
}
{
  // (3.77b) coup de colère tiré sur une faute avec contestation possible :
  // retenu (ang_w) pendant la fenêtre et la vidéo ; il a lieu si l'appel
  // reste (START, ou vidéo qui confirme la faute), pas si la balle était
  // bonne. Seule la manette de l'équipe concernée agit dans la fenêtre.
  const res = {};
  for (const mode of ['start', 'faute', 'bonne']) {
  for (const surf of [2, 0, 1, 3]) {
  if (res[mode]) break;
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0, SURF: surf }); allCpu(e);
  for (let f = 0; f < 60 * 60 * 25 && app(e) === AS.MATCH && !res[mode]; f++) {
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 13 ? 1 : 0);
    e.run(1);
    if (e.peek('ch_st') === 1 && !e.peek('ch_cpu') && (e.nes.cpu.REG_PC + 1 - e.addr('wait_frame') & 0xFFFF) <= 16) {
      const t = e.peek('ch_team'), c = e.addr('cfg') + CFG.CTRL + t, ob = e.peek('cur_bank');
      e.nes.cpu.mem[c] = 0; e.poke('ch_st', 0); const cpu = e.nes.cpu, rg = ['REG_PC', 'REG_ACC', 'REG_X', 'REG_Y', 'REG_SP', 'REG_STATUS'].map(k => [k, cpu[k]]), fl = ['F_CARRY', 'F_ZERO', 'F_INTERRUPT', 'F_DECIMAL', 'F_OVERFLOW', 'F_SIGN'].map(k => [k, cpu[k]]); fcall(e, 'chal_open_f', { a: t, x: 0, bank: 24 }); fcall(e, 'set_bank', { a: ob }); for (const [k, v] of [...rg, ...fl]) cpu[k] = v;
      e.poke('ang_w', 1); e.poke('ang_t', 0); e.poke('ch_bad', mode === 'bonne' ? 1 : 0);
      e.run(20); const held = e.peek('ang_t');
      const key = mode === 'start' ? 'START' : 'SELECT';
      e.down(key, 2); e.run(5); e.up(key, 2); e.run(2); const p2 = e.peek('ch_st');   /* (manette 2 : pas la sienne) */
      e.down(key); e.run(5); e.up(key); e.run(1);
      let ang = 0, early = 0, gone = 0;
      for (let q = 0; q < 700 && !ang && !gone; q++) { e.run(1); if (e.peek('ang_t')) { ang = 1; early = e.peek('ch_st'); } else if (!e.peek('ch_st') && e.peek('ms') !== 3 && e.peek('ms') !== 5) gone = 1; }
      res[mode] = { held, p2, ang, early, w: e.peek('ang_w') };
      e.nes.cpu.mem[c] = 2;
    }
  }
  }
  }
  const r = res, ok = r.start && r.faute && r.bonne && r.start.held === 0 && r.start.p2 === 1 && r.start.ang === 1 && r.faute.p2 === 1 && r.faute.ang === 1 && !r.faute.early && r.bonne.ang === 0 && r.bonne.w === 0;
  check(ok, `colère retenue pendant la contestation : ${JSON.stringify(r)}`);
}
{
  // (3.46) appel faux du juge de ligne sur une balle bonne à plus de 10 cm
  // de la ligne (il se trompe jusqu'à 2 px, environ 28 cm) : la vidéo a son
  // zoom (hl_quick = 2) ; avant, seulement à moins de 10 cm, et la
  // contestation restait sur les joueurs avant le verdict. Sans appel faux,
  // une balle bonne à 20 cm n'est pas une balle limite.
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 0 }); allCpu(e);
  runUntil(e, () => e.peek('ms') === 2 && (e.nes.cpu.REG_PC + 1 - e.addr('wait_frame') & 0xFFFF) <= 16, 600);
  const cpu = e.nes.cpu, ob = e.peek('cur_bank'), rg = ['REG_PC', 'REG_ACC', 'REG_X', 'REG_Y', 'REG_SP', 'REG_STATUS'].map(k => [k, cpu[k]]), fl = ['F_CARRY', 'F_ZERO', 'F_INTERRUPT', 'F_DECIMAL', 'F_OVERFLOW', 'F_SIGN'].map(k => [k, cpu[k]]);
  const sv = ['hl_bok', 'hl_quick', 'ch_bad', 'rp_pending'].map(k => [k, e.peek(k)]), bd0 = [e.peek('hl_bd'), e.peek('hl_bd', 1)];
  const res = [];
  for (const [cm, bad] of [[20, 1], [27, 1], [20, 0], [5, 0]]) {
    const hb = e.peek('hitter'), l0 = e.peek('st_lim', hb);
    e.poke('hl_bok', 1); e.poke('hl_quick', 0); e.poke('ch_bad', bad); e.poke('hl_bd', cm & 255); e.poke('hl_bd', 0xC0 | (cm >> 8), 1);
    fcall(e, 'hl_out', { bank: 29 });
    res.push([cm, bad, e.peek('hl_quick'), e.peek('st_lim', hb) - l0]);
    e.poke('st_lim', l0, hb);
  }
  fcall(e, 'set_bank', { a: ob }); for (const [k, v] of [...rg, ...fl]) cpu[k] = v; for (const [k, v] of sv) e.poke(k, v); e.poke('hl_bd', bd0[0]); e.poke('hl_bd', bd0[1], 1);
  const want = [[20, 1, 2, 0], [27, 1, 2, 0], [20, 0, 0, 0], [5, 0, 2, 1]];
  check(JSON.stringify(res) === JSON.stringify(want), `contestation d'un appel faux : zoom de la vidéo pour une balle bonne à 20 et 27 cm de la ligne, pas de balle limite comptée ; sans appel faux, rien à 20 cm, balle limite à 5 cm (${res.map(r => r.join('/')).join(' ')})`);
}
{
  // (3.47b) SELECT appuyé tard (3,3 s après le DEHORS) : la vidéo montre
  // encore le zoom (le tampon des ralentis, 160 trames, ne tourne plus
  // pendant la contestation ; avant, le rebond était perdu, verdict sans
  // image) ; un appel faux corrigé fait rejouer le point (score inchangé)
  // ou, sur un coup gagnant évident, le rend au frappeur
  let done = 0, vid = 0, okSc = 0, info = '';
  for (let mt = 0; mt < 4 && done < 2; mt++) {
    const e = boot(); startWith(e, { FMT: 3, REPLAY: 0, SURF: [2, 1, 3, 0][mt] }); allCpu(e);
    for (let f = 0; f < 60 * 60 * 25 && app(e) === AS.MATCH && done < 2; f++) {
      e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 13 ? 1 : 0);
      e.run(1);
      if (e.peek('ch_st') !== 1 || e.peek('ch_cpu') || !e.peek('ch_zoom')) continue;
      const t = e.peek('ch_team'), c = e.addr('cfg') + CFG.CTRL + t, bad = e.peek('ch_bad');
      const sc0 = [0, 1].map(i => e.peek('sc_points', i)).join('-') + '/' + [0, 1].map(i => e.peek('sc_games', i)).join('-');
      e.nes.cpu.mem[c] = 0; e.poke('ms_timer', 255); e.run(200);   /* (fenêtre d'un humain : 255 trames ; appui au bout de 200) */
      e.down('SELECT'); for (let q = 0; q < 20 && e.peek('ch_st') === 1; q++) e.run(1); e.up('SELECT');
      if (e.peek('ch_st') !== 2) { e.nes.cpu.mem[c] = 2; continue; }
      let z = 0; for (let q = 0; q < 600 && e.peek('ch_st'); q++) { e.run(1); if (e.peek('hl_mode') === 2) z = 1; }
      e.run(30); const m = e.text(9, 3, 14).replace(/\0/g, ' ').trim();
      e.nes.cpu.mem[c] = 2;
      runUntil(e, () => e.peek('ms') === 0 || app(e) !== AS.MATCH, 900);
      const sc1 = [0, 1].map(i => e.peek('sc_points', i)).join('-') + '/' + [0, 1].map(i => e.peek('sc_games', i)).join('-');
      done++; vid += z;
      if (!bad || m === 'COUP GAGNANT' || (m === 'POINT REJOUE' && sc1 === sc0 && e.peek('faults') === 0)) okSc++;
      info += ` [${bad ? 'appel faux' : 'appel juste'} : « ${m} », zoom ${z}, score ${sc0} -> ${sc1}]`;
    }
  }
  check(done >= 1 && vid === done && okSc === done, `contestation tardive (SELECT après 3,3 s) : vidéo avec le zoom ${vid}/${done} ; point rejoué au même score sur un appel faux${info}`);
}
{
  // option INCIDENTS à NON : le juge de ligne ne se trompe jamais
  const e = boot(); startWith(e, { FMT: 0, REPLAY: 0, SURF: 2 }); allCpu(e); e.poke('inc_off', 1);
  let bad = 0, win = 0;
  for (let f = 0; f < 60 * 60 * 25 && app(e) === AS.MATCH; f++) {   /* (3.42 : 25 min au plus ; un set tiré peut dépasser 12 min) */
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 13 ? 1 : 0);
    e.run(1); if (e.peek('ch_bad')) bad++; if (e.peek('ch_st')) win++;
  }
  check(bad === 0 && app(e) !== AS.MATCH, `INCIDENTS à NON : aucun appel faux (${bad}) sur un match entier ; fenêtres de contestation ${win} trames (seulement sur les vraies balles dehors de peu)`);
}
}
if (sec('Compensation 50 Hz (PAL)')) {
console.log('Compensation 50 Hz (PAL)');
{
  const e = boot(); e.poke('is_pal', 1); startWith(e, { FMT: 3 }); allCpu(e);
  check(runUntil(e, () => app(e) === AS.SCREENS, 60 * 60 * 40), 'match complet en mode 50 Hz');   /* (3.41b : 40 min au plus ; un match allé au jeu décisif à 4-4 dure près de 26 min) */
}

}
if (sec('Version 3.47 : repère de placement')) {
console.log('Version 3.47 : repère de placement');
for (const on of [1, 0]) {
  // option REPERE : quand l'ordinateur renvoie vers le joueur humain (qui ne
  // bouge pas), une croix au sol montre où se placer, dans le court
  const g = boot(true); toMenu(g); setOpts(g, { MODE: MODE.P1, FMT: 1, REPLAY: 0, SURF: 1 });
  g.poke('plc_on', on);
  g.tap('START');
  runUntil(g, () => scr(g) === SS.PRESENT, 120); g.run(40); g.tap('A');
  runUntil(g, () => app(g) === AS.MATCH, 300);
  g.cerSkip = true;
  let rally = 0, shown = 0, ys = [];
  for (let f = 0; f < 8000 && rally < 40; f++) {
    const ms = g.peek('ms');
    if ((ms === 0 || ms === 1) && g.peek('sc_server') === 0 && f % 30 === 0) g.tap('A');
    g.run(1);
    if (ms === 2 && g.peek('hitter') === 1 && g.peek('b_live')) { rally++; if (g.peek('pm_t') === 1) { shown++; ys.push(g.peek('pm_y')); } }
  }
  if (on) check(rally > 0 && shown > rally / 2 && ys.every(y => y >= 140 && y <= 228),
    `repère de placement : montré ${shown} trames sur ${rally} de balle vers le joueur, y ${Math.min(...ys)} à ${Math.max(...ys)} (sa moitié du court)`);
  else check(rally > 0 && shown === 0, `repère de placement : jamais montré sans l'option (${shown} / ${rally})`);
}
}
if (sec('Version 3.47 : option COTE FIXE')) {
console.log('Version 3.47 : option COTE FIXE');
{
  // le joueur humain reste en bas ; à chaque changement de côté, l'arbitre
  // et sa chaise passent de l'autre côté du filet ; reprise d'un match sauvegardé
  const e = boot(); e.poke('cam_on', 1); startWith(e, { FMT: 1, REPLAY: 0, VIEW: 0 }); const hum = e.peek('cfg', 2); allCpu(e);
  const nt = (c) => [14, 15, 16, 17].map(r => [0, 1].map(k => e.nes.ppu.vramMem[0x2000 + r * 32 + c + k])).flat().join(',');
  const fix0 = e.peek('cam_fix'), l0 = nt(4), r0 = nt(26);
  let swaps = 0, moved = 0, side = 0, ok = true;
  const watch = () => {
    if (e.peek('sc_swap') !== 0) moved++;
    if (e.peek('ump_side') !== side) { side ^= 1; swaps++; }
  };
  runUntil(e, () => e.peek('ump_side') === 1 && e.peek('ms') === 1 && !e.peek('hl_mode'), 60 * 60 * 12, watch);
  e.run(30);
  const l1 = nt(4), r1 = nt(26);
  check(fix0 === 1 && moved === 0 && swaps === 1 && e.peek('ump_side') === 1 && l1 !== l0 && r1 !== r0 && e.peek16('ply', 0) > 120 * 64,
    `COTE FIXE : l'humain toujours en bas (sc_swap changé ${moved} trames), arbitre passé à droite (${swaps} changement), chaise redessinée (${l0 !== l1}/${r0 !== r1})`);
  // reprise après extinction : arbitre et chaise à droite
  // (sauvegarde : le joueur 1 humain, comme au lancement ; tout le reste à l'ordinateur)
  const sram = e.nes.cpu.mem.slice(0x6000, 0x8000), pb = e.addr('pod_buf') - 0x6000;
  const sum = (L) => { let c = 0x4D; for (let i = 0; i < L; i++) c = (((c << 1) | (c >> 7)) & 255) ^ sram[pb + i]; return c; };
  let L = 2; while (L < 900 && sum(L) !== sram[pb + L]) L++;
  sram[pb + 2 + 2] = hum; sram[pb + L] = sum(L);
  const f = new Emu(rom); for (let i = 0; i < 0x2000; i++) f.nes.cpu.mem[0x6000 + i] = sram[i];
  f.run(40); f.tap('START', 1, 1, 0); f.run(4); f.tap('START', 1, 1, 0); f.run(40);
  runUntil(f, () => scr(f) === SS.TITLE, 200); f.run(30);
  f.tap('B'); f.run(60); f.tap('A'); runUntil(f, () => app(f) === AS.MATCH, 300);
  runUntil(f, () => !f.peek('hl_mode') && f.peek('ms') === 1, 600); f.run(30);
  const r2 = [14, 15, 16, 17].map(r => [0, 1].map(k => f.nes.ppu.vramMem[0x2000 + r * 32 + 26 + k])).flat().join(',');
  check(f.peek('cam_fix') === 1 && f.peek('ump_side') === 1 && f.peek('sc_swap') === 0 && r2 === r1, `COTE FIXE : reprise du match, arbitre à droite (${f.peek('ump_side')}), chaise redessinée (${r2 === r1})`);
  // changement suivant : retour à gauche, court d'origine
  runUntil(e, () => e.peek('ump_side') === 0 && e.peek('ms') === 1 && !e.peek('hl_mode'), 60 * 60 * 12, watch);
  e.run(30);
  { // (3.47) série de points de l'équipe 1 : la plus longue du match, au moins celle en cours
    const run = e.peek('st_run'), br = e.peek('st_brun');
    check(br >= 1 && br >= run && br <= e.peek('st_points', 0), `série de points gagnés de suite (record) : ${br} (en cours ${run}, ${e.peek('st_points', 0)} points gagnés)`);
  }
  check(moved === 0 && swaps === 2 && nt(4) === l0 && nt(26) === r0, `COTE FIXE : changement suivant, arbitre de retour à gauche, court d'origine (${nt(4) === l0}/${nt(26) === r0})`);
}
{
  // (3.47b) match suivant : l'arbitre du match précédent était à droite ;
  // le court est chargé avant la remise à zéro : chaise à gauche quand même
  // (à plat et en perspective), comme sans match avant
  let same = 0; const info = [];
  for (const VIEW of [0, 1]) {
    const scr2 = (stale) => {
      const e = boot(); e.poke('cam_on', 1); if (stale) { e.poke('ump_side', 1); e.poke('ump_pend', 1); }
      startWith(e, { FMT: 1, REPLAY: 0, VIEW }); e.run(30);
      const vm = e.nes.ppu.vramMem; let h = 0;
      for (let i = 0x2000; i < 0x23C0; i++) h = (h * 31 + vm[i]) >>> 0;
      for (let i = 0; i < 0x2000; i++) h = (h * 31 + vm[i]) >>> 0;
      return [h, e.peek('ump_side')];
    };
    const a = scr2(false), b = scr2(true);
    if (a[0] === b[0] && b[1] === 0) same++;
    info.push(`${VIEW ? 'perspective' : 'à plat'} ${a[0] === b[0] ? 'identique' : 'différent'}, arbitre ${b[1] ? 'à droite' : 'à gauche'}`);
  }
  check(same === 2, `COTE FIXE : match suivant après un arbitre à droite : court et arbitre à gauche (${info.join(' ; ')})`);
}
{
  // deux camps humains : option sans effet
  const e = boot(); e.poke('cam_on', 1); startWith(e, { MODE: MODE.P2, FMT: 1, REPLAY: 0 });
  check(e.peek('cam_fix') === 0 && e.peek('ump_side') === 0, 'COTE FIXE : sans effet entre deux humains');
}
}
if (sec('Version 3.48 : caméra x 2 des balles limites')) {
console.log('Version 3.48 : caméra x 2 des balles limites');
{
  // balle limite (zoom rapide, distance connue) : bande du court à plat
  // agrandie deux fois sur deux écrans empilés, balle suivie jusqu'au
  // rebond (trames du ralenti), puis la vue à l'échelle x 4 ; retour au
  // court avec les écrans côte à côte
  const info = []; let ok = 0;
  for (const VIEW of [0, 1]) {
    const e = boot(); startWith(e, { FMT: 2, REPLAY: 1, VIEW }); allCpu(e);
    const zb = e.addr('zb_nt'), mem = e.nes.cpu.mem;
    let seen = 0, frames = 0, mirr = 1, cs = 1, ballOn = 0, near = 0, hit = 0, x4 = 0, back = -1, sbi = -1, x0 = 0, cam = 0, wasTrk = 0;
    for (let f = 0; f < 60 * 60 * 15 && app(e) === AS.MATCH && back < 0; f++) {
      e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 3 ? 1 : 0);
      e.run(1);
      const trk = e.peek('hl_mode') === 2 && e.peek('hl_trk');
      if (trk) {
        if (!wasTrk) seen++;
        frames++; sbi = e.peek('hl_sbi');
        if (e.nes.ppu.currentMirroring !== 1) mirr = 0;   /* (jsnes : 1 horizontal, écrans empilés) */
        if (e.peek('ctrl_swap') !== 0x18) cs = 0;
        const y = e.peek('oam_buf', 0);
        if (y < 0xEF) {
          ballOn++;
          // la balle à l'écran : sur sa trame du ralenti (x 2, moins la caméra)
          // (trame dessinée : la courante, ou la précédente si le ralenti vient d'avancer)
          x0 = mem[zb + 3]; cam = mem[zb + 4];
          // (3.73 : plus de recalage, la balle est à sa place exacte pendant tout le vol)
          const dx = 0, dy = 0;
          /* (3.80) entre deux trames du ralenti, la balle est interpolée (q quarts
             vers la suivante) : elle doit être sur l'une de ces positions */
          const at = (k) => { const A = e.addr('rp_buf') + k * 16, B = e.addr('rp_buf') + ((k + 1) % 154) * 16;
            const lerp = (i, q) => { let d = (mem[B + i] - mem[A + i] + 256) & 255; if (d > 127) d -= 256; return (mem[A + i] + ((d * q) >> 2) + 256) & 255; };
            for (let q = 0; q < 4; q++) if (e.peek('oam_buf', 3) === ((((lerp(0, q) - x0) * 2 - 3) + dx) & 255) && y === (lerp(1, q) - lerp(2, q)) * 2 - 4 - cam + dy) return true;
            return false; };
          if (at(mem[zb]) || at((mem[zb] + 153) % 154)) near++;
        }
        if (mem[zb] === sbi) hit = 1;
      } else if (wasTrk) {
        // ensuite : vue à l'échelle (écran $2400, tables normales)
        for (let k = 0; k < 120 && !x4; k++) { e.run(1); if (e.peek('hl_c') >= 36 && e.peek('scroll_nt') === 1 && e.peek('ctrl_swap') === 0 && e.nes.ppu.currentMirroring !== 1) x4 = 1; }
        for (let k = 0; k < 400 && e.peek('hl_mode'); k++) e.run(1);
        back = e.nes.ppu.currentMirroring !== 1 && e.peek('ctrl_swap') === 0 ? 1 : 0;
      }
      wasTrk = trk;
    }
    const good = seen > 0 && mirr && cs && frames > 30 && ballOn > frames * 0.9 && near === ballOn && hit && x4 && back === 1;
    if (good) ok++;
    info.push(`${VIEW ? "perspective" : "à plat"} : ${frames} trames (vue ${seen}, miroir ${mirr}, tables ${cs}), balle ${near}/${ballOn} à sa place, rebond ${hit ? 'atteint' : 'non'}, x 4 ${x4 ? 'oui' : 'non'}, retour ${back === 1 ? 'oui' : 'non'}`);
  }
  check(ok === 2, `balle limite : caméra x 2 qui suit la balle jusqu'au rebond, puis vue x 4 (${info.join(' ; ')})`);
}
}
if (sec('Version 3.49b : balle au même endroit en x 2 et en x 4')) {
console.log('Version 3.49b : balle au même endroit en x 2 et en x 4');
{
  // (3.49b) sur l'image : écart en pixels entre le bord de la balle et le
  // bord de la ligne, à l'arrêt du rebond de la caméra x 2 (7,07 cm le
  // pixel ; balle de 2 px du court de rayon, celle que jugent les règles) et
  // dans la vue x 4 (S px par cm). Même verdict (dehors : écart ; touchée :
  // contact ; bonne : écart à l'intérieur) et même distance, à un pixel près
  const out = []; let bad = 0, n = 0, small3 = 0, jumps = 0, devN = 0;
  const kinds = [0, 0, 0, 0];
  for (const [VIEW, SURF] of [[0, 1], [1, 0], [0, 3], [1, 2]]) {
    const e = boot(true); startWith(e, { FMT: 2, REPLAY: 1, VIEW, SURF }); allCpu(e);
    const zb = e.addr('zb_nt'), mem = e.nes.cpu.mem, n0 = n;
    let got2 = 0, got4 = 0, devs = new Set();
    const px = (x, y) => e.frameBuf[y * 256 + x] & 0xFFFFFF;
    // (3.49b) écart entre la balle dessinée (sprite 0) et sa place brute dans la trame
    // montrée (rp_buf : x = (bx - T_X0) * 2 - 3, y = (by - bz) * 2 - T_CAM - 4) : le même
    // pendant tout le vol et à l'arrêt, sinon la balle est recalée d'un coup au rebond
    const rb = e.addr('rp_buf');
    const dev = () => {
      const t = rb + mem[zb] * 16, oy = e.peek('oam_buf', 0);
      if (oy === 0xFF) return null;
      const rx = ((((mem[t] - mem[zb + 3]) & 255) << 1) - 3) & 255, ry = (mem[t + 1] - mem[t + 2]) * 2 - mem[zb + 4] - 4;
      if (ry < 0 || ry > 231) return null;
      /* (3.80) entre deux trames, la balle est interpolée (q quarts vers la
         suivante, trk.s rpi) : une position interpolée exacte compte pour 0,0 */
      for (const k0 of [mem[zb], (mem[zb] + 153) % 154]) {
        const A = rb + k0 * 16, B = rb + ((k0 + 1) % 154) * 16;
        const lerp = (i, q) => { let d = (mem[B + i] - mem[A + i] + 256) & 255; if (d > 127) d -= 256; return (mem[A + i] + ((d * q) >> 2) + 256) & 255; };
        for (let q = 1; q < 4; q++) if (e.peek('oam_buf', 3) === (((((lerp(0, q) - mem[zb + 3]) & 255) << 1) - 3) & 255) && oy === (lerp(1, q) - lerp(2, q)) * 2 - mem[zb + 4] - 4) return '0,0';
      }
      return `${(e.peek('oam_buf', 3) - rx + 256) & 255},${(oy - ry + 256) & 255}`;
    };
    // pixels de la ligne autour de la balle : rangées (ou colonnes) à l'écart
    // de la balle, où la ligne fait une bande étroite d'une autre couleur que la surface
    /* (3.73) une bande n'est retenue que si deux rangées (ou colonnes)
       la trouvent : une seule peut traverser un joueur ou sa raquette */
    const band = (ax, a0, a1, cAt) => {
      const seen = new Map(); let first = null;
      for (const o of [-16, 18, -20, 22, -24, 26, -12, 14]) {
        const r = band1(a0, a1, cAt, o); if (!r) continue;
        const key = r.join(','); first = first || r;
        if (seen.has(key)) return r; seen.set(key, 1);
      }
      return first;
    };
    const band1 = (a0, a1, cAt, o) => {
      {   /* (à l'écart de la balle et de sa traînée) */
        const cols = []; const cnt = new Map();
        for (let a = a0; a <= a1; a++) { const c = cAt(a, o); cnt.set(c, (cnt.get(c) || 0) + 1); }
        const surf = [...cnt.entries()].sort((p, q) => q[1] - p[1])[0][0];
        for (let a = a0; a <= a1; a++) if (cAt(a, o) !== surf) cols.push(a);
        if (cols.length && cols.length <= 24 && cols[cols.length - 1] - cols[0] === cols.length - 1) return [cols[0], cols[cols.length - 1]];
        /* (sinon : la bande la plus claire, la ligne blanche, si le bord du court entre aussi dans la fenêtre) */
        const lum = c => (c & 255) + ((c >> 8) & 255) + ((c >> 16) & 255), runs = [];
        for (let a = a0; a <= a1; a++) { const c = cAt(a, o); if (c === surf) continue; const r = runs[runs.length - 1]; if (r && r[1] === a - 1 && r[2] === c) r[1] = a; else runs.push([a, a, c]); }
        const w = runs.filter(r => r[1] - r[0] < 12).sort((p, q) => lum(q[2]) - lum(p[2]));
        if (w.length && lum(w[0][2]) > 600 && (w.length === 1 || lum(w[1][2]) < lum(w[0][2]))) return [w[0][0], w[0][1]];
      }
      return null;
    };
    const gapOf = (b0, b1, l) => b0 > l[1] ? b0 - l[1] - 1 : b1 < l[0] ? l[0] - b1 - 1 : -1;
    const want = (k, g, cm, perPx) => k === 2 ? g <= 0 : g >= 1 && Math.abs(g - cm / perPx) <= 1.3;
    for (let f = 0; f < 60 * 60 * 20 && app(e) === AS.MATCH && n < n0 + 6; f++) {
      e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 3 ? 1 : 0);
      e.run(1);
      if (e.peek('hl_mode') !== 2) { got2 = got4 = 0; devs = new Set(); continue; }
      if (e.peek('hl_trk') && !got2 && mem[zb + 2] === 0 && mem[zb + 1] !== 0) { const d = dev(); if (d) devs.add(d); }
      const bd = e.peek16('hl_sbd'), k = bd >> 14, ax = (bd >> 11) & 1, cm = bd & 0x400 ? 0.5 : bd & 0x3FF;
      if (e.peek('hl_trk') && !got2 && mem[zb] === e.peek('hl_sbi') && mem[zb + 2] === 8) {
        got2 = 1;
        { const d = dev(); if (d) devs.add(d); devN++; if (devs.size !== 1) jumps++; }
        const ox = e.peek('oam_buf', 3), oy = e.peek('oam_buf', 0) + 1;   /* (3.73) balle tenue : disque de 8 px (tuile 3), la balle jugée x 2 : ox à ox + 7, oy à oy + 7 */
        if (e.peek('oam_buf', 1) !== 3) small3++;
        const l = ax ? band(1, Math.max(0, oy - 22), Math.min(239, oy + 24), (a, o) => px(Math.min(255, Math.max(0, ox + 1 + o)), a))
                     : band(0, Math.max(0, ox - 22), Math.min(255, ox + 24), (a, o) => px(a, Math.min(239, Math.max(0, oy + 1 + o))));
        const g = l ? (ax ? gapOf(oy, oy + 7, l) : gapOf(ox, ox + 7, l)) : NaN;
        const ok = l && (k === 2 ? g < 0 : g >= 1);   /* (3.73 : l'image tenue est la trame du rebond agrandie, à sa place exacte : touchée, la balle mord sur la ligne ; sinon un écart ; la distance en cm est donnée par la vue x 4) */
        if (!ok) { bad++; if (process.env.SHOT) e.screenshot(`${process.env.SHOT}_x2_${n}.png`); }
        out.push(`x2 ${['', 'dehors', 'ligne', 'bonne'][k]} ${cm} cm : ${g} px${ok ? '' : ' (FAUX)'}`);
      }
      if (!e.peek('hl_trk') && !got4 && e.peek('hl_c') === 60 && e.peek('scroll_nt') === 1) {
        got4 = 1; n++; kinds[k]++;
        // vue x 4 : ligne de 5 S px de large ; balle : sprites 32 à 40
        const zx = e.peek('oam_buf', 128 + 4 * 4 + 3) + 4, zy = e.peek('oam_buf', 128 + 4 * 4) + 5;
        const lineC = ax ? px(30, 122) : px(122, 90), surfC = px(30, 90);
        let l0 = -1, l1 = -1, b0 = -1, b1 = -1;
        for (let a = 8; a < (ax ? 232 : 248); a++) {
          const c = ax ? px(zx, a) : px(a, zy), cl = ax ? px(zx > 128 ? 30 : 226, a) : px(a, 90);
          if (cl === lineC) { if (l0 < 0) l0 = a; l1 = a; }
          if (c !== lineC && c !== surfC && Math.abs(a - (ax ? zy : zx)) < 40) { if (b0 < 0) b0 = a; b1 = a; }   /* (la balle seule, pas les textes) */
        }
        const S = (l1 - l0 + 1) / 5, g = gapOf(b0, b1, [l0, l1]);
        if (S > 12) { n--; kinds[k]--; out.push(`x4 ${cm} cm : au croisement en T, non mesurée`); continue; }   /* (4.00 : balle au pied du T, la bande trouvée est la ligne perpendiculaire, toute la largeur de l'écran : mesure impossible, pas une erreur du jeu) */
        const ok = S >= 1 && (k === 2 ? g <= 0 : g >= 0 && Math.abs(g / S - cm) <= 1 / S + 0.6);
        if (!ok) { bad++; if (process.env.SHOT) e.screenshot(`${process.env.SHOT}_x4_${n}.png`); }
        out.push(`x4 ${cm} cm : ${g} px à ${S} px/cm${ok ? '' : ' (FAUX)'}`);
      }
    }
  }
  // (3.49b) trace au sol pendant le ralenti : seulement celle du coup
  // gagnant (premier rebond de la dernière balle, hl_sbx / hl_sby), à partir
  // de la trame de ce rebond (ou dès le début s'il précède le ralenti), et
  // aucune autre. Marque : empreinte au sol (tuile 0xFC, MARK_TILE : cœur
  // crème de 4 x 2 px, la largeur de la balle jugée, bord blanc ; palette 2 ;
  // ni la petite balle ni l'ombre noire), à sa place à chaque image.
  for (const VIEW of [0, 1]) {
    const e = boot(); startWith(e, { FMT: 3, REPLAY: 1, VIEW }); allCpu(e);
    const mem = e.nes.cpu.mem, rb = e.addr('rp_buf');
    let tIn = 0, tOk = 0, tMax = 0; const tset = new Set(); let reps = 0, withMark = 0, noBounce = 0, srvSeq = 0, srvPrev = 0, before = 0, ahead = 0, frames0 = 0, frames = 0, okF = 0, inRep = 0, marked = 0, wrong = 0, early = 0, other = 0, stale = 0; const info = [];
    for (let f = 0; f < 60 * 60 * 7 && (reps < 6 || inRep); f++) {
      e.run(1);
      const rep = e.peek('ms') === 5;   /* (un ralenti, gros plan et zoom compris) */
      if (e.peek('ms') === 2 && srvPrev !== 2) srvSeq = e.peek16('rp_seq') - 1; srvPrev = e.peek('ms');   /* (frappe du service) */
      if (rep && !inRep) { const d = (srvSeq - (e.peek16('rp_seq') - e.peek('rp_left'))) & 0xFFFF; if (d > 0 && d < 0x8000) before++; }   /* (ralenti commencé avant la frappe du service du point) */
      if (rep && !inRep) { reps++; marked = 0; ahead = e.peek('rp_mz'); frames0 = frames; if (!e.peek('hl_bok')) noBounce++; inRep = rep; continue; }   /* (1re image : rp_start, rien n'est encore dessiné) */
      if (!rep && inRep) { if (marked) withMark++; info.push(marked ? `trace (${e.peek('hl_sbx')}, ${e.peek('hl_sby')})` : 'sans'); }
      inRep = rep;
      if (rep && e.peek('hl_trk') && e.peek('ms') === 5) {
        /* (3.49b) caméra x 2 : joueurs dans la bande agrandis (sprites 7 à
           57) autour de leur place doublée, palette du joueur ; poses animées */
        const zn = e.addr('zb_nt'), k = mem[zn], x0 = mem[zn + 3], cam = mem[zn + 4], fr = rb + k * 16;
        const sig = []; for (let i = 7; i < 58; i++) if (mem[e.addr('oam_buf') + i * 4] < 0xEF) sig.push(mem[e.addr('oam_buf') + i * 4 + 1]);
        if (sig.length) tset.add(sig.join(','));
        for (let p = 0; p < e.peek('npl'); p++) {
          const d = mem[fr + 4 + p * 3] - x0, cy = (mem[fr + 5 + p * 3] - 12) * 2 - cam;
          if (d < 16 || d > 112 || cy < 32 || cy > 192) continue;
          tIn++;
          let hit = 0;
          for (let i = 7; i < 58; i++) { const o = e.addr('oam_buf') + i * 4; if (mem[o] < 0xEF && (mem[o + 2] & 3) === (p & 1) && Math.abs(mem[o + 3] + 4 - d * 2) <= 20 && Math.abs(mem[o] + 5 - cy) <= 28) hit++; }
          if (hit >= 6) tOk++;
        }
        tMax = Math.max(tMax, mem[zn + 7]);
      }
      if (!rep) for (let i = 0; i < 64; i++) if (e.peek('oam_buf', i * 4 + 1) === 0xFC && e.peek('oam_buf', i * 4) < 0xEF) { stale++; break; }   /* (hors du ralenti : plus de trace) */
      if (!rep || e.peek('hl_mode') || e.peek('rp_done')) continue;   /* (ralenti fini : image tenue sans la trace, vérifié plus bas) */
      const mx = e.peek('rp_mx'), my = e.peek('rp_my'), sbi = e.peek('hl_sbi'), pos = e.peek('rp_pos');
      const fr = rb + pos * 16;
      /* un autre rebond rejoué (au sol, pas celui du coup gagnant) : pas de trace là */
      if (mem[fr + 3] && mem[fr + 2] === 0 && pos !== sbi && mx === mem[fr] && my === mem[fr + 1] && (mx !== e.peek('hl_sbx') || my !== e.peek('hl_sby'))) other++;
      if (!mx) continue;
      if (!marked) {
        /* première image avec la trace : la trame du rebond gagnant (rebond
           dans le ralenti), ou le début du ralenti (rebond avant) */
        if (ahead && (pos - sbi + 154) % 154 > 1) early++;   /* (rp_pos avance après la 2e présentation de la trame) */
        if (!ahead && frames0 !== frames) early++;            /* (rebond avant le ralenti : trace dès la 1re image) */
      }
      if (mx !== e.peek('hl_sbx') || my !== e.peek('hl_sby')) wrong++;
      marked = 1;
      /* (3.86) trame de retard (le jeu n'a pas fini l'image : sprites en cours
         d'écriture, l'écran garde l'image précédente) : pas vérifiée */
      const pc = e.nes.cpu.REG_PC;
      if (pc < e.addr('wait_frame') || pc >= e.addr('ppu_off')) continue;
      frames++;
      // (à plat : à sa place exacte ; en perspective : la marque est là, projetée)
      for (let i = 0; i < 64; i++) if (e.peek('oam_buf', i * 4 + 1) === 0xFC && e.peek('oam_buf', i * 4 + 2) === 2 && (VIEW || (e.peek('oam_buf', i * 4 + 3) === ((mx - 3) & 255) && e.peek('oam_buf', i * 4) === ((my - 4) & 255)))) { okF++; break; }
    }
    if (inRep && marked) withMark++;   /* (ralenti encore en cours à la fin) */
    check(tIn >= 10 && tOk === tIn && tset.size >= 3, `${VIEW ? 'perspective' : 'à plat'} : caméra x 2, joueurs agrandis et animés (${tOk}/${tIn} images avec le joueur à sa place, ${tset.size} poses différentes, ${tMax} tuiles agrandies au plus)`);
    check(reps >= 3 && withMark + noBounce >= reps && withMark >= 3 && frames > 30 && okF === frames && !wrong && !early && !other && !before && !stale, `${VIEW ? 'perspective' : 'à plat'} : au ralenti, seule la trace du coup gagnant, ralenti commencé au service du point (${before} ralenti(s) commencé(s) avant ; ${withMark}/${reps} ralentis avec trace, ${noBounce} sans rebond ; ailleurs ${wrong} image(s), avant le rebond ${early}, autre rebond ${other}, après le ralenti ${stale} ; à sa place ${okF}/${frames} images ; ${info.join(', ')})`);
  }
  // (3.49b) ralenti d'un ace : il commence au lancer de ce service, pas à
  // la fin du point précédent (le tampon gardait tout depuis le dernier ralenti)
  {
    const a = boot(); startWith(a, { FMT: 3, REPLAY: 1 }); allCpu(a);
    let reps = 0, before = 0, aces = 0, srvSeq = 0, srvPrev = 0, inRep = 0, worst = 0;
    for (let f = 0; f < 60 * 60 * 8 && reps < 4; f++) {
      if (a.peek('ms') === 2 && a.peek('b_serve')) { const r = 1 - a.peek('hitter_p'); a.poke('plx', 0, r * 2); a.poke('plx', 5, r * 2 + 1); }   /* receveur tenu loin de la balle : ace */
      a.run(1);
      if (a.peek('ms') === 2 && srvPrev !== 2) srvSeq = a.peek16('rp_seq') - 1; srvPrev = a.peek('ms');   /* (frappe du service : passage en MS_RALLY ; la trame de la frappe est déjà enregistrée) */
      const rep = a.peek('ms') === 5;
      if (rep && !inRep && a.peek('rally_hits') === 1) {
        reps++;
        const d = (srvSeq - (a.peek16('rp_seq') - a.peek('rp_left'))) & 0xFFFF;
        if (d > 0 && d < 0x8000) before++;
        if (d < 0x8000) worst = Math.max(worst, d);
      }
      inRep = rep;
    }
    check(reps >= 2 && before === 0, `ace : le ralenti commence à la frappe de ce service, pas à la fin du point précédent (${reps} ralentis d'un point sans retour, ${before} commencé(s) plus tôt ; au plus ${worst} trame(s) avant la frappe)`);
  }
  check(n >= 16 && kinds[1] && kinds[2] && bad === 0 && !small3 && !jumps, `balles limites : même verdict et même distance en x 2 et en x 4, balle tenue en x 2 à sa place exacte, sans recalage au rebond (${jumps} balle(s) sur ${devN} déplacées d'un coup à l'arrêt ; ${small3} fois une autre tuile ; ${n} balles : ${kinds[1]} dehors, ${kinds[2]} touchées, ${kinds[3]} bonnes ; ${bad} différence(s) ; ${out.join(' ; ')})`);
}
}
if (sec('Version 3.49 : balles neuves')) {
console.log('Version 3.49 : balles neuves');
{
  // (3.49) changement de balles (7/9, rules.c, vérifié en détail par
  // rules_test.c) : ici avancé au premier jeu (sc_balls = 1). Annonce
  // « BALLES NEUVES » après celle du jeu, plan de la ramasseuse titré
  // « BALLES NEUVES » au changement de côté, service un peu plus rapide
  // pendant les 2 jeux suivants (même type de service, km/h comparés)
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 1 }); allCpu(e);
  e.poke('sc_balls', 1); e.cerSkip = false; e.poke('cer_skip', 0);   /* (changements de côté joués : le plan de la ramasseuse) */
  let msg = 0, kid = '', prevRh = 0, games = 0, fresh2 = 0;
  const spd = {};
  for (let f = 0; f < 60 * 60 * 25 && games < 6 && app(e) === AS.MATCH; f++) {
    e.run(1);
    if (e.peek('cer') === 5 && e.peek('cer_t') < 240) e.poke('cer_t', 245);
    if (msgText(e) === 'BALLES NEUVES' || (e.peek('mp_t') && e.peek('mp_nb'))) msg = 1;   /* (3.73 : plus d'annonce en haut ; le bandeau du centre, mais pas en double du plan de la ramasseuse) */
    if (e.peek('hl_mode') === 4 && e.peek('hl_t') === 30) { let t = ''; for (let i = 0; i < 15 && e.peek('hl_txt', i); i++) t += String.fromCharCode(e.peek('hl_txt', i)); kid += (kid ? ', ' : '') + t + ' (' + games + ')'; }
    const b = e.peek('sc_balls'); if ((b & 0x30) === 0x20 && b === 0x29) fresh2 = 1;
    games = e.peek('sc_games', 0) + e.peek('sc_games', 1) + 6 * (e.peek('sc_sets', 0) + e.peek('sc_sets', 1));
    const rh = e.peek('rally_hits');
    if (rh === 1 && prevRh !== 1 && e.peek('b_serve')) {
      const k = e.peek('bspin') * 2 + e.peek('srv_canon'), fr = (b & 0x30) ? 1 : 0;
      ((spd[k] ||= [[], []])[fr]).push(e.peek('hl_spd'));
    }
    prevRh = rh;
  }
  // km/h affichés (highlight.c hl_serve) : v + v/4 + v/8 + 0 à 7, v = 44 (B),
  // 64 (A), 96 (canon), plus v/16 avec des balles neuves (game.c serve_hit)
  const f = (v) => v + (v >> 2) + (v >> 3);
  const base = (k) => (k & 1) ? 96 : (k >> 1) === 2 ? 44 : 64;
  const fits = (k, fr, x) => { let v = base(k); if (fr) v += v >> 4; return x - f(v) >= 0 && x - f(v) <= 7; };
  const cmp = Object.entries(spd).filter(([, v]) => v[0].length && v[1].length).map(([k, v]) => [k, v[1].every(x => fits(+k, 1, x)) && v[0].every(x => fits(+k, 0, x)), v[1].length, v[0].length]);
  check(fresh2 && !msg && kid.startsWith('BALLES NEUVES (1)') && !kid.includes('NEUVES', 20), `balles neuves après le 1er jeu : plan de la ramasseuse seul, sans annonce en double (${msg ? 'annonce' : 'aucune'}), plan de la ramasseuse (« ${kid} »)`);
  // balle cassée (1 rebond sur 2048 en plein échange) : chance forcée à 1
  // (brk_odds, extra2.c, banque 30) ; le point est rejoué, au même score, en
  // premier service
  {
    const g = boot(); startWith(g, { FMT: 3, REPLAY: 0 }); allCpu(g);
    const o = g.addr('brk_odds') - 0x8000, rb = g.nes.rom.rom[30]; rb[o] = 0; rb[o + 1] = 0;
    let seen = 0, sc0 = '', sc1 = '', f1 = -1, lets = 0;
    for (let f = 0; f < 60 * 60 * 3 && !seen; f++) {
      const sc = [0, 1].map(i => g.peek('sc_points', i) + '-' + g.peek('sc_games', i)).join(' ');
      g.run(1);
      if (msgText(g) === 'BALLE CASSEE' && g.peek('end_reason') === 3) { seen = 1; sc0 = sc; }
    }
    runUntil(g, () => g.peek('ms') === 0, 900);   /* (prochain service) */
    sc1 = [0, 1].map(i => g.peek('sc_points', i) + '-' + g.peek('sc_games', i)).join(' '); f1 = g.peek('faults');
    rb[o] = 0xFF; rb[o + 1] = 7;
    check(seen && sc0 === sc1 && f1 === 0, `balle cassée en plein échange : « BALLE CASSEE / POINT REJOUE », point rejoué au même score (${sc0} -> ${sc1}), premier service (${f1})`);
  }
  check(cmp.length > 0 && cmp.every(([, d]) => d), `balles neuves : service plus rapide (+6 %) pendant 2 jeux (${cmp.map(([k, d, n1, n0]) => `type ${k} : ${d ? 'vitesses justes' : 'ÉCART'}, ${n1} / ${n0} services`).join(' ; ')})`);
}
}
if (sec('Version 3.50 : remise des prix sur le court')) {
console.log('Version 3.50 : remise des prix sur le court');
{
  // plan large : le court du match (lieu, surface, vue), le podium posé
  // dessus, les joueurs à leur taille de match ; puis le gros plan
  for (const [view, dbl] of [[0, 0], [1, 0], [0, 1]]) {
    const { e } = playComp(0, Object.assign({ VIEW: view }, dbl ? { TYPE: 1 } : {}), () => true, true);
    const ok0 = scr(e) === SS.PODW && e.text(8, 2, 15) === 'REMISE DES PRIX';   /* (3.98 : rangée 2, mini NES) */
    // (3.52) pas de glissement au fondu (les marches sont des sprites) ; le 3e
    // entre en courant, devant le podium, avant de sauter sur sa marche
    let slide = 0; for (let i = 0; i < 8; i++) { e.run(1); slide |= e.peek('scroll_y'); }
    e.run(42);
    let low = 0; for (let i = 0; i < 64; i++) { const y = e.peek('oam_buf', i * 4), a = e.peek('oam_buf', i * 4 + 2) & 3; if (a < 3 && y >= 0xB0 && y < 0xEF) low++; }
    check(slide === 0 && low >= 4, `remise des prix (${['à plat', 'perspective'][view]}${dbl ? ', double' : ''}) : le court ne glisse pas au fondu, le 3e arrive en courant devant le podium (${low} sprites)`);
    e.run(100);
    const tt = e.peek('trophy_tile'), tiles = new Set(), stepT = new Set(); let pers = 0;
    for (let i = 0; i < 64; i++) {
      const y = e.peek('oam_buf', i * 4), t = e.peek('oam_buf', i * 4 + 1), a = e.peek('oam_buf', i * 4 + 2) & 3;
      if (y >= 0xEF) continue;
      if (a === 3) stepT.add(t); else pers++;
    }
    const stepsOk = stepT.has(0x0B) && stepT.has(0x0C) && stepT.has(tt) && stepT.has(tt + 2) && [...stepT].every(t => t === 0x0B || t === 0x0C || t === 0x0D || (t >= tt && t < tt + 4));
    const nt = e.nes.ppu.vramMem; let court = 0; for (let k = 32 * 4; k < 960; k++) if (nt[0x2000 + k]) court++;
    const p3 = e.peek('pal_buf', 16 + 13);
    const persp = e.peek('persp'), d = e.peek('zb_nt', 8);
    runUntil(e, () => scr(e) !== SS.PODW, 200); e.run(2);
    const close = scr(e) === SS.COMP_END && e.nes.ppu.vramMem[0x2000 + 12 * 32 + 14] >= 0x60 && e.peek('persp') === 0;
    check(ok0 && stepsOk && court > 500 && pers >= (dbl ? 16 : 12) && p3 === 0x06 && persp === view && d === (dbl ? 4 : 0) && close,
      `remise des prix (${['à plat', 'perspective'][view]}${dbl ? ', double' : ''}) : plan large sur le court du match (${court} tuiles), marches rouges en tuiles libres (${[...stepT].map(t => t.toString(16))}), ${pers} sprites de joueurs, puis le gros plan`);
  }
  // A abrège le plan large
  const { e } = playComp(0, {}, () => true, true);
  e.run(30); e.tap('A');
  check(runUntil(e, () => scr(e) !== SS.PODW, 60), 'remise des prix : A passe au gros plan');
  // gros plan : le court redessiné autour du podium
  runUntil(e, () => scr(e) === SS.COMP_END, 60); e.run(2);
  const v = (x, y) => e.nes.ppu.vramMem[0x2000 + y * 32 + x];
  const row = (y, x0, x1, t) => { for (let x = x0; x <= x1; x++) if (v(x, y) !== t) return false; return true; };
  let stands = true; for (let y = 0; y < 3; y++) for (let x = 0; x < 32; x++) if (v(x, y) !== 0xB1 + ((x ^ y) & 1)) stands = false;
  const parts = {
    tribunes: stands, bandeau: row(3, 0, 31, 0xAD) && row(7, 0, 31, 0xAD) && e.text(5, 4, 22) === 'ROYAL MARTINOT TOURNOI',
    /* (3.50b) ni ramasseurs ni lignes derrière le filet ; (3.52) la bâche à
       panneaux ROYAL / MARTINOT (lettres blanches sur rouge foncé : plan 1 du
       fond plein), son ombre sur la surface */
    derriere: row(8, 2, 29, 9) && [9, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E].every((t, i) => v(4 + i, 9) === t) &&
      [0x0F, 0x0D, 0x0A, 0x10, 0x11, 0x12, 0x0B, 0x10, 9].every((t, i) => v(20 + i, 9) === t) && row(10, 3, 28, 8) &&
      e.nes.ppu.vramMem[0x9F] === 0xFF && e.nes.ppu.vramMem[0x98] === 0xFF && e.nes.ppu.vramMem[0x90] === 0 &&
      e.nes.ppu.vramMem[0xA0] === 0x78 && e.nes.ppu.vramMem[0xA8] === 0xFF,
    lignes: [2, 4, 27, 29].every(x => v(x, 12) === 0xAE && v(x, 20) === 0xAE),
    filet: row(11, 3, 28, 1) && v(2, 11) === 2 && v(29, 11) === 2,
    chaise: v(30, 8) === 3 && v(30, 9) === 4 && v(30, 10) === 5 && v(30, 11) === 5,
    tapis: row(25, 5, 26, 6), rouge: e.peek('pal_buf', 2) === 0x06 };
  const bad = Object.keys(parts).filter(k => !parts[k]);
  check(bad.length === 0, `gros plan : tribunes pleines, bandeau, bâche ROYAL / MARTINOT derrière le filet, couloirs devant, filet et poteaux, chaise d'arbitre, tapis rouge${bad.length ? ' (manque : ' + bad.join(', ') + ')' : ''}`);
}
}
if (sec('Version 3.51 : onglet SEQUENCES (temporaire)')) {
console.log('Version 3.51 : séquences (3.71 : cachées, START de la manette 2)');
{
  // (3.71) START de la manette 2 au titre (avant : 4e choix du titre) : la
  // liste des séquences ; chacune s'ouvre sur son écran
  const open = (k) => {
    const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
    e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30);
    const font = Array.from(e.nes.ppu.vramMem.slice(0x410, 0x5B0));
    if (k >= 0) { for (let d = 0; d < k; d++) { e.tap('DOWN'); e.run(4); } e.tap('A'); }
    const seen = new Set(), mus = new Set(); for (let f = 0; f < 450; f++) { e.run(1); seen.add(scr(e)); if (f > 20) mus.add(e.peek('music_cur')); }
    return { e, seen, font, mus };
  };
  const { e } = open(-1);
  const names = ['SURVOL', 'AFFICHE', 'PODIUM', 'CHAMPION', 'TEASER GM', 'PODIUM GM', 'HONNEUR', 'PARADE', 'JOURNAL', 'GENERIQUE'];
  check(scr(e) === 18 && e.text(8, 5, 9) === 'SEQUENCES' && names.every((n, i) => e.text(8, 7 + 2 * i, n.length) === n), 'titre : SEQUENCES liste les 10 séquences');
  const want = [12, SS.PRESENT, SS.PODW, SS.CHAMP, 11, SS.COMP_END];
  const ops = want.map((w, k) => open(k)), got = ops.map((o, k) => o.seen.has(want[k]));
  // (3.67) musique de chaque séquence comme dans le jeu : le survol précède la
  // finale (Sarabande, affiche « FINALE ») ; le champion, la remise des médailles
  { const sv = ops[0], ch = ops[3];
    check([...sv.mus].every((m) => m === 6) && sv.e.peek('c_stage') === 2 && [...ch.mus].includes(18) && ops[1].mus.has(1) && !ops[1].mus.has(0),
      `séquences : survol puis affiche de la finale sur la Sarabande (${[...sv.mus].join(',')}), champion sur la musique des médailles, puis le titre (${[...ch.mus].join(',')}), affiche sur la Marche des Turcs (${[...ops[1].mus].join(',')})`); }
  // (3.67) podium classique : chiffres des marches nets (le dessin seul de la
  // police, sans son ombre : ils sortaient flous)
  { const v = ops[2].e.nes.ppu.vramMem, sc8 = scr(ops[2].e) === SS.COMP_END;
    const ok = [0, 1, 2].every((n) => { for (let i = 0; i < 8; i++) if (v[(0xAA + n) * 16 + i] !== v[(0x31 + n) * 16 + 8 + i] && v[(0xAA + n) * 16 + i] !== v[(0x31 + n) * 16 + i]) return false; return true; });
    const noShadow = [0, 1, 2].every((n) => v[(0xAA + n) * 16 + 7] === 0);
    check(sc8 && ok && noShadow, `podium : chiffres 1, 2, 3 des marches nets (gros plan ${sc8}, dessin de la police ${ok}, sans ombre ${noShadow})`); }
  // (3.67) Grand Martinot : God Save the Queen du gros plan du podium au
  // générique de fin (tour d'honneur, parade, journal ; 3.68 : plus d'écran du
  // champion), sans reprise
  { const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
    e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30);
    for (let d = 0; d < 5; d++) { e.tap('DOWN'); e.run(4); } e.tap('A');
    const mus = new Set(), sts = new Set(); let on = false, f = 0;
    for (; f < 9000 && e.peek('music_cur') !== 10; f++) {
      e.run(1); if (f % 700 === 699) e.tap('A');
      if (e.peek('gm_st') === 3) on = true;
      if (on && e.peek('music_cur') !== 10) { mus.add(e.peek('music_cur')); sts.add(`${e.peek('scr_state')}/${e.peek('gm_st')}`); }
    }
    check(e.peek('music_cur') === 10 && mus.size === 1 && mus.has(21) && sts.has('8/4') && sts.has('8/5') && sts.has('8/6') && ![...sts].some((x) => x.startsWith('14/')),
      `Grand Martinot : l'hymne du gros plan au générique (musiques ${[...mus].join(',')} sur ${[...sts].join(' ')} ; 3.68 : du journal au générique, sans l'écran du champion), puis le Canon (${e.peek('music_cur')})`); }
  // (3.67) survol : la Sarabande seule, plus de bruits de foule (canal de bruit muet)
  { const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
    e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30); e.tap('A');
    runUntil(e, () => scr(e) === 12, 200);
    const p = e.nes.papu, ow = p.writeReg.bind(p); let nz = 0; p.writeReg = (a, v) => { if (a >= 0x400C && a <= 0x400F) nz++; return ow(a, v); };
    let f = 0; while (scr(e) === 12 && f < 400) { e.run(1); f++; }
    p.writeReg = ow;
    check(nz === 0 && f > 200, `survol : Sarabande seule, aucun bruit de foule (${nz} écriture(s) du canal de bruit en ${f} trames)`); }
  check(got.every(x => x), `chaque séquence ouvre son écran (survol, affiche, podium, champion, bande-annonce, podium GM)${got.every(x => x) ? '' : ' : ' + got.join(',')}`);
  // (3.55) HONNEUR, PARADE, JOURNAL : après le podium du Grand Martinot
  const sq = [6, 7, 8].map(k => { const o = open(k), x = o.e; return { st: x.peek('gm_st'), fontOk: Array.from(x.nes.ppu.vramMem.slice(0x410, 0x5B0)).every((b, i) => b === o.font[i]), t3: x.text(0, 3, 32).trim(), t4: x.text(0, 5, 32) }; });
  check(sq[0].st === 4 && sq[0].t3.includes("- TOUR D'HONNEUR -") && sq[1].st === 5 && sq[2].st === 6 && sq[2].t4.includes('EDITION SPECIALE') && sq.every(q => q.fontOk),
    `HONNEUR, PARADE, JOURNAL : tour d'honneur, parade, une du journal (états ${sq.map(q => q.st).join(', ')}), lettres intactes après la bande-annonce`);
}
}
if (sec('Version 3.52 : podium, sauts sur les marches')) {
console.log('Version 3.52 : podium, sauts sur les marches');
{
  // gros plan : vainqueur sans raquette ; les joueurs surgissent de derrière
  // le podium en sautant sur leur marche (3e, 2e, vainqueur) ; les finalistes
  // applaudissent ensemble, mais pas au même instant
  const { e } = playComp(0, {}, () => true);
  for (let k = 0; k < 5 && scr(e) !== SS.COMP_END; k++) { e.tap('A'); e.run(30); }
  const m = e.nes.ppu.vramMem, o = e.addr('oam_buf'), M = e.nes.cpu.mem;
  // raquette : couleur 3 à droite du corps (colonnes 25-31, rangées 28-47
  // du joueur agrandi au repos, tuiles $60.. ; 3.75 : la chaussure droite
  // redessinée atteint la colonne 24)
  let racket = 0;
  for (let y = 28; y < 48; y++) for (let x = 25; x < 32; x++) {
    const t = 0x60 + ((y >> 4) * 2 + (x >> 4)) * 4 + ((y >> 3) & 1) * 2 + ((x >> 3) & 1);
    const a = m[t * 16 + (y & 7)], b = m[t * 16 + 8 + (y & 7)], bit = 7 - (x & 7);
    if (((a >> bit) & 1) && ((b >> bit) & 1)) racket++;
  }
  // sauts : à chaque trame, la hauteur du joueur en sprites (entrées 0 à 23)
  const tops = [], behind = [];
  runUntil(e, () => e.peek16('pod_t') >= 18, 100);
  while (e.peek16('pod_t') < 130) {
    e.run(1);
    let top = 255, bh = 0;
    for (let i = 0; i < 24; i++) { const y = M[o + i * 4]; if (y < 240) { top = Math.min(top, y + 1); if (M[o + i * 4 + 2] & 0x20) bh++; } }
    tops.push(top); behind.push(bh);
  }
  const apex = Math.min(...tops), hid = behind.some(b => b > 0), seen = tops.filter(t => t < 255).length;
  check(racket === 0 && seen > 40 && apex < 96 && hid && e.peek('pal_buf', 5) !== e.peek('pal_buf', 0),
    `podium : vainqueur sans raquette (${racket} px), sauts sur les marches (${seen} trames, sommet ${apex}, derrière la marche ${hid})`);
  // applaudissements : 2e (colonne 8, rangée 16), 3e (colonne 20, rangée 18)
  runUntil(e, () => e.peek('cup_t') > 60, 400);
  let c2 = 0, c3 = 0, diff = 0, t2 = 0, t3 = 0, p2 = false, p3 = false;
  for (let f = 0; f < 256; f++) {
    e.run(1);
    const a2 = m[0x2000 + 16 * 32 + 8] >= 0xE3, a3 = m[0x2000 + 18 * 32 + 20] >= 0xE3;
    c2 += a2; c3 += a3; diff += a2 !== a3; t2 += a2 !== p2; t3 += a3 !== p3; p2 = a2; p3 = a3;
  }
  check(c2 > 0 && c3 > 0 && diff >= 48 && t2 > t3 + 4, `podium : 2e et 3e applaudissent chacun à son rythme (3.57 : mains jointes ${c2} et ${c3} trames, ${diff} trames différentes ; frappes ${t2} et ${t3})`);
}
}
if (sec('Version 3.56 : relanceur libre, service à laisser rebondir')) {
console.log('Version 3.56 : relanceur libre, service à laisser rebondir');
{
  // le joueur qui reçoit se place où il veut dans son camp (quatre
  // directions) pendant l'attente et le lancer ; le service qui le touche,
  // ou qu'il reprend de volée, donne le point au serveur
  const toRecv = () => {
    const e = boot(); startWith(e, { FMT: 3, REPLAY: 0, SURF: 2 });
    runUntil(e, () => (e.peek('ms') === 0 && e.peek('sc_server') === 1 && !e.peek('cer') && !e.peek('band_hold')) || app(e) !== AS.MATCH, 60 * 60 * 3, () => {
      e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 13 ? 1 : 0);
      if (e.peek('ms') === 0 && e.peek('sc_server') === 0) { e.tap('A'); e.run(20); e.tap('A'); }
      if (e.peek('band_hold')) e.tap('A');
    });
    return e;
  };
  const e = toRecv();
  const bot = e.peekS16('ply', 0) > 132 * 64, fwd = bot ? 'UP' : 'DOWN';
  const y0 = e.peekS16('ply', 0) >> 6, x0 = e.peekS16('plx', 0) >> 6;
  e.down(fwd); e.down('LEFT'); let tossSeen = 0, n = 0;
  for (; n < 140 && e.peek('ms') < 2; n++) { e.run(1); if (e.peek('ms') === 1) tossSeen++; }
  e.up(fwd); e.up('LEFT');
  const y1 = e.peekS16('ply', 0) >> 6, x1 = e.peekS16('plx', 0) >> 6;
  const dy = bot ? y0 - y1 : y1 - y0, side = bot ? y1 > 132 : y1 < 132;
  check(e.peek('ms') >= 1 && dy >= 20 && x1 < x0 - 10 && side, `avant le service : relanceur avancé de ${dy} px vers le filet et décalé de ${x0 - x1} px (${n} trames, lancer vu ${tossSeen} trames), resté dans son camp (y ${y1})`);
  // balle de service touchée : le relanceur est mis sur sa trajectoire
  const hit = (volley) => {
    const e = toRecv(); let msg = '', w = -1;
    let armed = 0;
    for (let f = 0; f < 600 && e.peek('ms') !== 3; f++) {
      if (volley && !armed && e.peek('ms') === 2 && e.peek('b_serve')) { e.down('A'); armed = 1; }   /* (armer pendant le vol : avant le service, l'appui ne fait rien) */
      if (e.peek('ms') === 2 && e.peek('b_serve') && !e.peek('bounces') && ((e.peekS16('by') >> 6) < 132) === ((e.peekS16('ply', 0) >> 6) < 132)) {   /* (balle passée dans le camp du relanceur) */
        const bx = e.peekS16('bx') + (volley ? 12 * 64 : 0), by = e.peekS16('by');
        e.poke('plx', bx & 255, 0); e.poke('plx', (bx >> 8) & 255, 1); e.poke('ply', by & 255, 0); e.poke('ply', (by >> 8) & 255, 1);
      }
      e.run(1);
      if (e.peek('ms') === 3) { msg = msgText(e); w = e.peek('pending_winner'); }
    }
    if (volley) e.up('A');
    return { msg, w, b: e.peek('bounces') };
  };
  const t = hit(false), v = hit(true);
  check(t.msg === 'TOUCHE !' && t.w === 1, `service qui touche le relanceur avant le rebond : « ${t.msg} », point au serveur (gagnant ${t.w})`);
  check(v.msg === 'EN VOLEE' && v.w === 1, `service repris de volée (raquette armée) : « ${v.msg} », point au serveur (gagnant ${v.w})`);
}
}
if (sec('Version 3.57 : coupe dorée, ramasseurs, scène du Grand Martinot, parade gaie')) {
console.log('Version 3.57 : coupe dorée, ramasseurs, scène du Grand Martinot, parade gaie');
{
  const open = (k) => {
    const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
    e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30);
    for (let d = 0; d < k; d++) { e.tap('DOWN'); e.run(4); }
    e.tap('A'); return e;
  };
  // podium : la coupe en or (palette 2 des sprites : or, ombre brune, reflet)
  { const e = open(2); runUntil(e, () => e.peek('cup_t') > 10, 2000);
    const p = [25, 26, 27].map(i => e.peek('pal_buf', i));
    check(p[0] === 0x28 && p[1] === 0x17 && p[2] === 0x38, `podium : coupe dorée (palette ${p.map(v => v.toString(16)).join(' ')}, avant 38 00 30)`); }
  // entrée du Grand Martinot : les ramasseurs entrent et sortent de l'écran
  // sprite par sprite, sans trame vide (OAM pleine : oam_i repartait à 0)
  { const e = open(5); const m = e.nes.cpu.mem, o = e.addr('oam_buf');
    runUntil(e, () => e.peek('gm_st') === 1 && e.peek('pod_t') > 44, 1200);
    let prev = -1, jump = 0, empty = 0, part = 0, n0 = 0;
    for (let f = 0; f < 700 && e.peek('gm_st') === 1; f++) {
      e.run(1); n0++;
      let n = 0, tot = 0; for (let i = 0; i < 64; i++) { const y = m[o + i * 4]; if (y < 239) { tot++; if ((m[o + i * 4 + 2] & 3) === 1) { n++; if (y >= 62 && y < 70) part++; } } }
      if (tot < 8) empty++;
      if (prev >= 0) jump = Math.max(jump, Math.abs(n - prev)); prev = n;
    }
    check(n0 > 300 && empty === 0 && jump <= 8 && part > 20, `entrée : ramasseurs sans apparition brusque (écart max ${jump} sprites d'une trame à l'autre, ${empty} trames presque vides sur ${n0}, ${part} sprites coupés sous le titre)`); }
  // gros plan du Grand Martinot : rampe et projecteurs à la place du filet,
  // plus de lignes de côté, faisceaux qui balayent, tuiles d'applaudissement
  // ($E3...) intactes
  { const e = open(5); const vm = e.nes.ppu.vramMem, at = (c, r) => vm[0x2000 + r * 32 + c];
    runUntil(e, () => e.peek('gm_st') === 3, 2500); runUntil(e, () => at(2, 10) === 0xF0, 400); e.run(10);   /* (gm_st passe à 3 avant la construction du gros plan, rendu coupé quelques dizaines de trames) */
    let truss = 0, lines = 0; for (let c = 2; c < 30; c++) { truss += at(c, 10) === 0xF0; for (let r = 12; r < 30; r++) lines += at(c, r) === 0xAE; }
    const lamps = at(7, 11) === 0xF1 && at(8, 11) === 0xF2 && at(23, 11) === 0xF1;
    const clap0 = Array.from(vm.slice(0xE30, 0xEF0)); const rows = new Set(); let clapSeen = 0;
    for (let f = 0; f < 300; f++) { if (f === 70) e.tap('A');   /* (A : la coupe, puis les applaudissements) */
      e.run(1); let s = ''; for (let c = 2; c < 14; c++) s += at(c, 15).toString(16); rows.add(s);
      for (let r = 18; r < 24; r++) for (let c = 8; c < 12; c++) if (at(c, r) >= 0xE3 && at(c, r) <= 0xEE) clapSeen++; }
    const clapOk = Array.from(vm.slice(0xE30, 0xEF0)).every((b, i) => b === clap0[i]);
    check(truss === 28 && lamps && lines === 0 && rows.size >= 4 && clapSeen > 0 && clapOk,
      `gros plan GM : rampe (${truss}/28) et projecteurs ${lamps}, lignes de côté ${lines}, faisceaux qui balayent (${rows.size} dessins d'une rangée), applaudissements (${clapSeen} cases, tuiles intactes ${clapOk})`); }
  // parade : fanions, trois palettes gaies, trois coiffures qui agitent les
  // bras chacune à son rythme
  { const e = open(7); runUntil(e, () => e.peek('gm_st') === 5 && e.peek('pod_t') > 10, 2500);
    const vm = e.nes.ppu.vramMem;
    let flags = 0; for (let c = 0; c < 32; c++) flags += (vm[0x2000 + c] >= 0xC6) + (vm[0x2400 + c] >= 0xC6);   // (3.64 : à la place des fanions, le haut du ciel tramé)
    const heads = new Set(); for (let c = 0; c < 32; c++) heads.add(vm[0x2000 + 26 * 32 + c]);
    const pals = new Set(); for (let i = 0; i < 8; i++) { const a = vm[0x23C0 + 6 * 8 + i]; pals.add((a >> 4) & 3); pals.add(a >> 6); }
    const walls = [5, 9, 13].map(i => e.peek('pal_buf', i)), gay = walls.every(v => (v & 0x30) >= 0x10 &&   /* (3.71 : tons plus sourds, $1x) */ (v & 15) >= 1 && (v & 15) <= 12) && new Set(walls).size === 3;
    const zb = e.addr('zb_nt'), M = e.nes.cpu.mem; let diff = 0, tog = [0, 0, 0], last = M[zb + 2];
    for (let f = 0; f < 300; f++) { e.run(1); const h = M[zb + 2]; for (let i = 0; i < 3; i++) tog[i] += ((h ^ last) >> i) & 1; last = h; if ((h & 7) !== 0 && (h & 7) !== 7) diff++; }
    check(flags >= 40 && heads.size >= 3 && pals.size >= 3 && gay && Math.min(...tog) >= 8 && new Set(tog).size >= 2 && diff > 120,
      `parade : ${flags} tuiles de ciel tramé, ${heads.size} tuiles de tête, ${pals.size} palettes au premier plan, murs ${walls.map(v => v.toString(16)).join(' ')}, bras levés ${tog.join('/')} fois en 300 trames, désaccordés ${diff} trames`); }
}
}
if (sec('Version 3.58 : vue en perspective par défaut')) {
console.log('Version 3.58 : vue en perspective par défaut');
{
  // cartouche neuve (sans réglages retenus) : la VUE vaut PERSPECTIVE et le
  // premier match se joue en perspective, sans rien toucher au menu
  const e = new Emu(rom); seedHook(e); e.run(40); e.tap('START', 1, 1, 0); e.run(45);
  const v0 = e.peek('opt_val', O.VIEW);
  startWith(e, { FMT: 3 }); allCpu(e); e.run(60);
  check(v0 === 1 && e.peek('persp') === 1 && app(e) === AS.MATCH, `perspective par défaut : réglage VUE ${v0}, match lancé en perspective (${e.peek('persp')})`);
}
}
if (sec('Version 3.59 : journal, parade désynchronisée, images adoucies')) {
console.log('Version 3.59 : journal, parade désynchronisée, images adoucies');
{
  const open = (k) => {
    const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
    e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30);
    for (let d = 0; d < k; d++) { e.tap('DOWN'); e.run(4); }
    e.tap('A'); return e;
  };
  // image 32 x 48 (ordre de pod_dbl) à partir de la tuile t de la table tb
  const img = (vm, tb, t, h = 48) => { const p = [];
    for (let y = 0; y < h; y++) { const row = [];
      for (let x = 0; x < 32; x++) { const r = y >> 3, c = x >> 3, n = t + ((r >> 1) * 2 + (c >> 1)) * 4 + (r & 1) * 2 + (c & 1), a = tb + n * 16 + (y & 7), b = 7 - (x & 7);
        row.push(((vm[a] >> b) & 1) | (((vm[a + 8] >> b) & 1) << 1)); }
      p.push(row); }
    return p; };
  // cases de 2 x 2 px non unies : l'agrandissement adoucit (un simple doublement n'en a aucune)
  const soft = (p) => { let n = 0; for (let y = 0; y < p.length; y += 2) for (let x = 0; x < 32; x += 2) { const v = p[y][x]; if (p[y][x + 1] !== v || p[y + 1][x] !== v || p[y + 1][x + 1] !== v) n++; } return n; };
  // (3.60) bras symétriques (x 0-9 / 31-x) ; contour sombre : aucun pixel
  // de peau ou de tenue (1, 2) ne touche un pixel vide (haut, bas, côtés)
  const arms = (p) => { let sym = 0, bare = 0, ol = 0;
    for (let y = 0; y < 20; y++) for (let x = 0; x < 10; x++) sym += p[y][x] !== p[y][31 - x];
    for (let y = 0; y < p.length; y++) for (let x = 0; x < 32; x++) { const v = p[y][x]; if (v === 3) ol++; if (v !== 1 && v !== 2) continue;
      for (const [dx, dy] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const X = x + dx, Y = y + dy; if (X >= 0 && X < 32 && Y >= 0 && Y < p.length && p[Y][X] === 0) bare++; } }
    return [sym, bare === 0, ol > 150]; };
  // journal : photo agrandie et adoucie, la pose du podium, deux bras levés ;
  // colonne de l'article dans la page
  { const e = open(8); runUntil(e, () => e.peek('gm_st') === 6, 2500); e.run(300);
    const vm = e.nes.ppu.vramMem, p = img(vm, 0x1000, 0x90), [sym, fist, slv] = arms(p);
    const sv = soft(p), cup = soft(img(vm, 0x1000, 0x00, 16));
    const oam = e.nes.cpu.mem.slice(0x200, 0x300); let s90 = 0, s00 = 0, sh = 0, line = 0; for (let i = 0; i < 256; i += 4) if (oam[i] < 0xEF) { s90 += oam[i + 1] >= 0x90 && oam[i + 1] < 0xA8; s00 += oam[i + 1] < 0x10; sh += oam[i + 1] === 0x3C; }
    for (let y = 0; y < 240; y++) { let n = 0; for (let i = 0; i < 256; i += 4) if (oam[i] < 0xEF && y >= oam[i] + 1 && y < oam[i] + 9) n++; line = Math.max(line, n); }   /* (3.61 : 8 sprites par ligne au plus) */
    let over = 0; for (let r = 10; r < 22; r++) over += vm[0x2000 + r * 32 + 31] !== vm[0x2000 + 9 * 32 + 31];
    const col = [10, 11, 12, 13, 14, 15, 16, 17].map(r => e.text(15, r, 16)).join('|');
    check(sym === 0 && fist && slv && sv > 20 && cup > 4 && s90 === 24 && s00 === 14 && sh === 2 && line <= 8 && over === 0 && col.includes('FINALE CONTRE'),
      `journal : pose du podium, bras levés symétriques (${sym} écarts), contour ${fist}, sombre ${slv}, adoucie (${sv} cases, coupe ${cup}), sprites ${s90} + ${s00} + ${sh} poings (3.61 : coupe tenue par le socle ; ${line} par ligne au plus), article dans la page (${over})`); }
  // parade : huit groupes de têtes, gestes à des durées tirées au hasard
  { const e = open(7); runUntil(e, () => e.peek('gm_st') === 5 && e.peek('pod_t') > 10, 2500);
    const vm = e.nes.ppu.vramMem, heads = new Set(); for (let c = 0; c < 32; c++) heads.add(vm[0x2000 + 26 * 32 + c]);
    let nb = 0; for (let c = 0; c < 31; c++) nb += vm[0x2000 + 26 * 32 + c] === vm[0x2000 + 26 * 32 + c + 1];
    const zb = e.addr('zb_nt'), M = e.nes.cpu.mem, tog = Array(8).fill(0); let last = M[zb + 2];
    for (let f = 0; f < 300; f++) { e.run(1); const h = M[zb + 2]; for (let i = 0; i < 8; i++) tog[i] += ((h ^ last) >> i) & 1; last = h; }
    check(heads.size === 8 && nb === 0 && Math.min(...tog) >= 4 && new Set(tog).size >= 4,
      `parade : ${heads.size} groupes de têtes, voisins tous différents (${nb} pareils), gestes par groupe en 300 trames ${tog.join('/')}`); }
  // podium : vainqueurs, finalistes et coupe agrandis adoucis
  { const e = open(2); e.run(900);
    const vm = e.nes.ppu.vramMem, wp = img(vm, 0x0000, 0xCB), win = soft(wp), idle = soft(img(vm, 0x0000, 0x60)), [sym, fist, slv] = arms(wp);
    check(win > 20 && idle > 20 && sym === 0 && fist && slv, `podium : vainqueur bras levés (${win} cases adoucies) et au repos (${idle}) adoucis ; bras symétriques (${sym} écarts), contour ${fist}, sombre ${slv}`); }
}
}
if (sec('Version 3.60 : contours, manches de polo, coupe')) {
console.log('Version 3.60 : contours, manches de polo, coupe');
{
  const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
  e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30); e.tap('DOWN'); e.run(4); e.tap('DOWN'); e.run(4); e.tap('A'); e.run(900);
  const vm = e.nes.ppu.vramMem;
  // image w x h (ordre de pod_dbl) à partir de la tuile t de la table tb
  const img = (tb, t, w, h) => { const p = [];
    for (let y = 0; y < h; y++) { const row = [];
      for (let x = 0; x < w; x++) { const r = y >> 3, c = x >> 3, n = t + ((r >> 1) * 2 + (c >> 1)) * 4 + (r & 1) * 2 + (c & 1), a = tb + n * 16 + (y & 7), b = 7 - (x & 7);
        row.push(((vm[a] >> b) & 1) | (((vm[a + 8] >> b) & 1) << 1)); }
      p.push(row); }
    return p; };
  // pixels de couleur 1 ou 2 au contact d'un pixel vide (dans l'image)
  const bare = (p) => { let n = 0; for (let y = 0; y < p.length; y++) for (let x = 0; x < p[0].length; x++) { const v = p[y][x]; if (v !== 1 && v !== 2) continue;
    for (const [dx, dy] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const X = x + dx, Y = y + dy; if (X >= 0 && X < p[0].length && Y >= 0 && Y < p.length && p[Y][X] === 0) n++; } } return n; };
  const b1 = bare(img(0x0000, 0xE3, 32, 16)), b2 = bare(img(0x0000, 0xEB, 16, 16)), b3 = bare(img(0x0000, 0xEF, 32, 16));
  // coupe : contour brun (couleur 2) ; aucun pixel doré (1) au contact du vide
  const cup = img(0x1000, 0x10, 32, 32); let cb = 0, c2 = 0;
  for (let y = 0; y < 32; y++) for (let x = 0; x < 32; x++) { const v = cup[y][x]; if (!v) continue;
    const edge = [[1, 0], [-1, 0], [0, 1], [0, -1]].some(([dx, dy]) => { const X = x + dx, Y = y + dy; return X >= 0 && X < 32 && Y >= 0 && Y < 32 && cup[Y][X] === 0; });
    if (edge) { if (v === 2) c2++; else if (v === 1) cb++; } }   /* (bords de l'image et reflets clairs : sans contour) */
  // manches de polo : rangée 14 du vainqueur bras levés (3.75 : bras
  // redessinés, manches aux rangées 14-15), haut des bras couleur 2
  const w = img(0x0000, 0xCB, 32, 48), polo = [6, 7, 8, 9].every(x => w[14][x] === 2) && [22, 23, 24, 25].every(x => w[14][x] === 2);
  check(b1 === 0 && b2 === 0 && b3 === 0 && cb === 0 && c2 > 40 && polo,
    `contours : applaudissements (buste ${b1}, jambe ${b2}, 3e ${b3} pixels sans contour), coupe brune (${c2} pixels de bord, ${cb} autres), manches de polo ${polo}`);
}
}
if (sec('Version 3.61 : coupe dans les mains, médaille, banderole du bus')) {
console.log('Version 3.61 : coupe dans les mains, médaille, banderole du bus');
{
  // podium (SEQUENCES) : ruban et médaille qui descend derrière la tête,
  // pas de poing serré, coupe tenue par le socle (poings en sprites $3C)
  const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
  e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30); e.tap('DOWN'); e.run(4); e.tap('DOWN'); e.run(4); e.tap('A');
  const m = e.nes.cpu.mem, rib = new Set(), wp = new Set(); let held = 0, hid = 0, back = 0, ys = new Set();
  for (let f = 0; f < 700; f++) {
    e.run(1); wp.add(e.peek('win_p'));
    for (let i = 0; i < 3; i++) if (m[0x200 + 216 + i * 8] < 0xEF) rib.add(m[0x202 + 216 + i * 8]);
    if (e.peek('cup_t') > 60) { held++; ys.add(m[0x200]);
      if (m[0x201 + 120] === 0x3C && m[0x201 + 124] === 0x3C && m[0x200 + 120] === m[0x200] + 25 && m[0x200 + 124] === m[0x200] + 25 && m[0x203 + 120] === 112 && m[0x203 + 124] === 136) hid++;
      if ((m[0x202 + 32] & 0x20) === 0 && m[0x200 + 48] < 0xEF) back++; }
  }
  const okY = [...ys].every(y => y >= 65 && y <= 66);
  // vainqueur au repos (T_PLAYER $60, table $0000) : bas du corps symétrique (la main de la raquette entière)
  const vm = e.nes.ppu.vramMem, px = (x, y) => { const r = y >> 3, c = x >> 3, t = 0x60 + ((r >> 1) * 2 + (c >> 1)) * 4 + (r & 1) * 2 + (c & 1), a = t * 16 + (y & 7), b = 7 - (x & 7); return ((vm[a] >> b) & 1) | (((vm[a + 8] >> b) & 1) << 1); };
  let asym = 0, hand = 0; for (let y = 16; y < 48; y++) for (let x = 0; x < 16; x++) if (px(x, y) !== px(31 - x, y)) asym++;
  for (let y = 26; y < 31; y++) for (let x = 22; x < 28; x++) if (px(x, y)) hand++;   /* (3.75 : bras redessinés, main en rangées 26-27 ; la symétrie avec la main gauche prouve qu'elle est entière) */
  check(asym === 0 && hand > 5, `podium : vainqueur au repos, bas du corps symétrique (${asym} écarts), main droite entière (${hand} pixels)`);
  check(!wp.has(1) && rib.size === 1 && rib.has(0x23) && held > 50 && hid === held && back === held && okY,
    `podium : ruban derrière la tête (${[...rib].map(v => v.toString(16))}), pas de poing serré (poses ${[...wp].join(', ')}), coupe tenue par le socle (y ${[...ys].join('/')}, poings ${hid}/${held}, coupe entière devant ${back}/${held})`);
  // avant-bras droits jusqu'aux poings (vainqueur bras levés $CB, rangées 0-3)
  const vb = e.nes.ppu.vramMem; let arm = true;
  for (const t of [0xCB, 0xCB + 5]) for (let y = 0; y < 4; y++) if (vb[t * 16 + y] !== 0x7E || vb[t * 16 + 8 + y] !== 0x42) arm = false;
  check(arm, `podium : avant-bras droits jusqu'aux poings qui tiennent le socle (${arm})`);
}
{
  // parade : banderole blanche à lettres rouges sur le flanc du bus
  const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
  e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30); for (let d = 0; d < 7; d++) { e.tap('DOWN'); e.run(4); } e.tap('A'); e.run(400);
  const vm = e.nes.ppu.vramMem; let seq = true, white = 0, red = 0;
  for (let i = 0; i < 17; i++) if (vm[0x2000 + 19 * 32 + 7 + i] !== 0xE0 + i) seq = false;   // (3.64 : rangée 19, le panneau entre les ponts)
  for (let a = 0xE00; a < 0xF10; a += 16) for (let y = 0; y < 8; y++) for (let b = 0; b < 8; b++) {
    const v = ((vm[a + y] >> b) & 1) | (((vm[a + 8 + y] >> b) & 1) << 1); if (v === 3) white++; else if (v === 1) red++; }
  // (3.71 : bus d'après un vrai bus de tournée : le nom est peint en jaune pâle (couleur 3) à même la carrosserie rouge (couleur 1), plus de bandeau blanc)
  check(seq && white > 150 && red > white * 2 && red + white === 17 * 64, `parade : nom du bus en tuiles $E0-$F0 (${seq}), peint sur la carrosserie rouge (${red} pixels), lettres ${white} pixels`);
}
{
  // gazette : titres en double hauteur sans pixel gris (lettre seule, noire)
  const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
  e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30); for (let d = 0; d < 8; d++) { e.tap('DOWN'); e.run(4); } e.tap('A'); e.run(400);
  const vm = e.nes.ppu.vramMem, pc = (v) => { let n = 0; for (; v; v >>= 1) n += v & 1; return n; }; let grey = 0, black = 0;
  for (const r of [1, 2, 7, 8]) for (let c = 0; c < 32; c++) { const t = vm[0x2000 + r * 32 + c];
    for (let y = 0; y < 8; y++) { const a = vm[t * 16 + y], b = vm[t * 16 + 8 + y]; if (t) { grey += pc(a ^ b); black += pc(a & b); } } }
  check(grey === 0 && black > 200, `gazette : titres nets (${grey} pixels gris, ${black} noirs)`);
}
}
if (sec('Version 3.62 : arbitre qui parle, public qui sursaute, larmes et baiser, salut aux coins, défis')) {
console.log('Version 3.62 : arbitre qui parle, public qui sursaute, larmes et baiser, salut aux coins, défis');
{
  // arbitre de chaise : (3.70) plus de bulle au-dessus de sa tête (tuiles
  // $FD/$FE à y 105 près de la chaise) ; « OOOH » : le public se lève d'un
  // bond (standing ovation tenue 24 trames au lieu de 90)
  const e = boot(); startWith(e, { FMT: 3, ENV: 0, REPLAY: 0 }); allCpu(e);
  const m = e.nes.cpu.mem, kinds = new Set();
  let bub = 0, dead = 0, react = 0, hold = 0, jolt = 0;
  runUntil(e, () => kinds.size >= 2 && jolt, 60 * 60 * 20, () => {
    if (e.peek('ms') === 3 && e.peek('ms_timer') >= 16) { dead++; kinds.add(e.peek('end_reason') === 3 ? 'LET' : e.peek('b_serve') ? 'FAUTE' : 'OUT'); }
    for (let i = 0; i < 64; i++) { const t = m[0x201 + i * 4]; if (m[0x200 + i * 4] === 105 && (t === 0xFD || t === 0xFE) && [26, 34, 198, 206].includes(m[0x203 + i * 4])) bub++; }
    if (!react && e.peek('cr_react') === 1 && e.peek('ola_on') === 2) react = 1;
    if (react && e.peek('ola_on') === 3) hold++;
    if (react && hold && e.peek('ola_on') === 4) { jolt = hold; react = 0; hold = 0; }
  });
  check(dead > 20 && bub === 0 && kinds.size >= 2, `arbitre : aucune bulle au-dessus de la tête (3.70 ; ${[...kinds].join(', ')} ; ${dead} images de fin de point, ${bub} tuiles de bulle)`);
  check(jolt > 0 && jolt <= 30, `public : « OOOH » sur une balle dehors de peu, les tribunes se lèvent d'un bond (debout ${jolt} trames)`);
}
{
  // podium (SEQUENCES) : larmes de joie (goutte $FD sous chaque œil) et
  // baiser de la coupe (coupe ramenée de 3 px, cœur $FE qui s'envole)
  const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
  e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30); e.tap('DOWN'); e.run(4); e.tap('DOWN'); e.run(4); e.tap('A');
  const m = e.nes.cpu.mem, vm = e.nes.ppu.vramMem; let tears = 0, heart = 0, kiss = 0, rest = 0, n = 0;
  runUntil(e, () => e.peek('cup_t') >= 60, 2000);
  for (let f = 0; f < 600; f++) {
    e.run(1); const p = e.peek('pod_t') & 255; n++;
    if ((m[0x200 + 176] < 0xEF && m[0x201 + 176] === 0xFD && m[0x203 + 176] === 125) || (m[0x200 + 180] < 0xEF && m[0x201 + 180] === 0xFD && m[0x203 + 180] === 129)) tears++;
    if (m[0x200 + 184] < 0xEF && m[0x201 + 184] === 0xFE) heart++;
    if (p >= 132 && p < 168 && m[0x200] === 66 + 3 - 1) kiss++;
    if (p < 120 && (m[0x200] === 65 || m[0x200] === 66)) rest++;
  }
  const tile = vm[0x1FD8] === 0x40 && vm[0x1FD9] === 0xC0 && vm[0x1FE0] === 0x6C && vm[0x1FE9] === 0xFE;
  check(tile && tears > 250 && heart >= 80 && kiss >= 60 && rest > 200, `podium : larmes de joie (${tears}/${n} images), baiser (coupe ramenée ${kiss} images, cœur ${heart} images, tuiles ${tile})`);
}
{
  // tour d'honneur (SEQUENCES) : arrêt de 48 trames à chacun des 4 coins,
  // le virage salué ondule (public debout $D1/$D2, motif inversé)
  const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
  e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30); for (let d = 0; d < 6; d++) { e.tap('DOWN'); e.run(4); } e.tap('A');
  runUntil(e, () => e.peek('gm_st') === 4, 3000);
  const stops = {}, vm = e.nes.ppu.vramMem, pat = new Set(); let prev = -1, wave = 0;
  for (let f = 0; f < 900 && e.peek('gm_st') === 4; f++) {
    e.run(1); const s = e.peek('zb_nt', 0) | (e.peek('zb_nt', 1) << 8), h = e.peek('zb_nt', 9);
    if (h && s === prev) stops[s] = (stops[s] || 0) + 1;
    prev = s;
    if (s === 168 && h > 0 && h < 30) pat.add(vm[0x2400 + 20 * 32 + 26] + '/' + vm[0x2400 + 20 * 32 + 27]);
  }
  const ks = Object.keys(stops).map(Number);
  check(ks.length === 4 && [168, 238, 574, 644].every(k => stops[k] >= 46) && pat.size >= 2, `tour d'honneur : salut aux 4 coins (${ks.map(k => k + ':' + stops[k]).join(' ')}), le virage ondule (${[...pat].join(' ')})`);
}
{
  // défis (3.62) : 16 défis ; 10 aces, sans céder un set, set perdu remonté,
  // série de 10 points ; « NOUVEAU DEFI REUSSI ! » à l'écran des résultats (sp_new bit 1)
  const e = boot(); for (let i = 0; i < 30 && scr(e) !== SS.TITLE; i++) e.run(1);
  const cpu = e.nes.cpu, c = e.addr('cfg');
  const call = (fn, bank) => {
    e.nes.mmap.write(0x8000, 6); e.nes.mmap.write(0x8001, bank * 2); e.nes.mmap.write(0x8000, 7); e.nes.mmap.write(0x8001, bank * 2 + 1); cpu.mem[e.addr('cur_bank')] = bank;
    const st = cpu.toJSON(), b0 = cpu.mem[e.addr('cur_bank')];
    const ret = 0xFFEF; cpu.push(ret >> 8); cpu.push(ret & 255); cpu.REG_ACC = 0; cpu.REG_PC = e.addr(fn) - 1;
    for (let n = 0; n < 2e6 && cpu.REG_PC + 1 !== 0xFFF0; n++) cpu.emulate();
    const mem = cpu.mem.slice(); cpu.fromJSON(st); cpu.mem.set(mem);
    e.nes.mmap.write(0x8000, 6); e.nes.mmap.write(0x8001, b0 * 2); e.nes.mmap.write(0x8000, 7); e.nes.mmap.write(0x8001, b0 * 2 + 1); cpu.mem[e.addr('cur_bank')] = b0;
  };
  e.poke('sw_car', 0, 0);
  cpu.mem[c + 0] = 0; cpu.mem[c + 1] = 0; cpu.mem[c + CFG.CTRL] = 0; cpu.mem[c + CFG.CTRL + 1] = 2; cpu.mem[c + CFG.LEVEL + 1] = 0;
  cpu.mem[c + 16] = 2; e.poke('sc_winner', 0); e.poke('sc_sets', 0, 1); e.poke('st_aces', 10, 0); e.poke('st_dfaults', 1, 0); e.poke('st_longest', 3);
  e.poke('st_canon', 0, 0); e.poke('st_perf', 0, 0); e.poke('st_brun', 10); e.poke('sc_hist', 3, 0); e.poke('sc_hist', 6, 1);
  call('sv_after_match', 30);
  const m = e.peek('sw_car', 9) | (e.peek('sw_car', 10) << 8), n1 = e.peek('sp_new');
  call('sv_after_match', 30);
  const n2 = e.peek('sp_new');
  check(m === (1 | 8 | 0x1000 | 0x2000 | 0x4000 | 0x8000) && (n1 & 2) && !(n2 & 2), `défis : 10 aces, sans céder un set, set perdu remonté, série de 10 points (${m.toString(2)}) ; annonce d'un nouveau défi (${n1}), pas au match suivant (${n2})`);
  // page DEFIS : 16 lignes et une médaille devant chaque défi réussi
  e.tap('UP'); e.run(4); e.tap('A'); e.run(40);   /* (3.90 : PALMARÈS, dernier onglet) */
  for (let k = 0; k < 3; k++) { e.tap('RIGHT'); e.run(30); }
  let t = ''; for (let y = 5; y < 23; y++) t += e.text(0, y, 32) + '|';
  const med = []; for (let i = 0; i < 64; i++) { const y = e.peek('oam_buf', i * 4); if (y < 0xEF && e.peek('oam_buf', i * 4 + 3) === 9) med.push(((y + 2) >> 3) - 7 + ':' + (e.peek('oam_buf', i * 4 + 2) & 3)); }
  check(t.includes('6/16') && t.includes('SERIE DE 10 POINTS') && t.includes('REMONTER UN SET PERDU') && med.join(' ') === '0:2 3:2 12:0 13:1 14:0 15:1', `palmarès : page DEFIS, 6 sur 16, médailles or, argent, bronze (${med.join(' ')})`);
}
}
if (sec('Version 3.63 : tour d\'honneur loin des tribunes, marches du podium soudées, texte net et sourires')) {
console.log('Version 3.63 : tour d\'honneur loin des tribunes, marches du podium soudées, texte net et sourires');
{
  // tour d'honneur : la coupe (sprites 6-9) reste sous la barrière des
  // tribunes du haut (y 88) et les pieds au-dessus de celles du bas (y 216)
  const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
  e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30); for (let d = 0; d < 6; d++) { e.tap('DOWN'); e.run(4); } e.tap('A');
  runUntil(e, () => e.peek('gm_st') === 4, 3000);
  let top = 255, bot = 0, n = 0;
  for (let f = 0; f < 1400 && e.peek('gm_st') === 4; f++) {
    e.run(1); const s = e.peek('zb_nt', 0) | (e.peek('zb_nt', 1) << 8);
    if (s >= 812) break;
    for (let i = 0; i < 10; i++) { const y = e.peek('oam_buf', i * 4); if (y >= 0xEF) continue; top = Math.min(top, y + 1); bot = Math.max(bot, y + 9); }
    n++;
  }
  check(n > 400 && top >= 89 && bot <= 214, `tour d'honneur : coupe sous la barrière du haut (y ${top} ≥ 89), pieds au-dessus du bas (y ${bot} ≤ 214) sur ${n} images`);
}
{
  // podium vu de loin : chaque colonne de marche, sans fente (rangées de 8 en 8)
  const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
  e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30); e.tap('DOWN'); e.run(4); e.tap('DOWN'); e.run(4); e.tap('A');
  e.run(260);
  const col = {}; for (let i = 0; i < 64; i++) { const y = e.peek('oam_buf', i * 4), a = e.peek('oam_buf', i * 4 + 2); if (y < 0xEF && (a & 3) === 3) (col[e.peek('oam_buf', i * 4 + 3)] ||= []).push(y); }
  const xs = Object.keys(col); let gaps = 0, rows = 0;
  for (const x of xs) { const ys = col[x].sort((a, b) => a - b); rows += ys.length; for (let k = 1; k < ys.length; k++) if (ys[k] - ys[k - 1] !== 8) gaps++; }
  // podium gros plan : police sans ombre (tuile 'A' : plan 0 = plan 1), sourire du 2e
  runUntil(e, () => e.peek('pod_t') >= 600 || false, 900);
  const vm = e.nes.ppu.vramMem; let flat = true;
  for (let y = 0; y < 8; y++) if (vm[0x41 * 16 + y] !== vm[0x41 * 16 + 8 + y]) flat = false;
  const smile = [0x78, 0x90].filter(d => { const a = (d + 4 + 2) * 16 + 2; return (vm[a] & 0xC0) === 0xC0 && (vm[a + 8] & 0xC0) === 0xC0; }).length;
  check(xs.length >= 6 && rows >= 12 && gaps === 0, `podium vu de loin : marches d'un seul tenant (${xs.length} colonnes, ${rows} tuiles, ${gaps} fente)`);
  check(flat && smile === 2, `podium agrandi : texte net (lettres sans ombre claire : ${flat}), sourire sur les visages (${smile}/2)`);
}
}
if (sec('Version 3.64 : marche triomphale, arrivée prolongée, bus londonien, hymne et ciel de Londres')) {
console.log('Version 3.64 : marche triomphale, arrivée prolongée, bus londonien, hymne et ciel de Londres');
{
  // entrée du Grand Martinot (SEQUENCES, PODIUM GM) : marche triomphale à la
  // sortie du tunnel, fanfare sur la marche, environ 6 s avant le gros plan
  const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
  e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30); for (let d = 0; d < 5; d++) { e.tap('DOWN'); e.run(4); } e.tap('A');
  runUntil(e, () => e.peek('gm_st') === 1, 300);
  let glory = -1, vict = -1, end = -1;
  for (let f = 0; f < 1200; f++) {
    e.run(1); const t = e.peek16('pod_t'), m = e.peek('music_cur');
    if (m === 20 && glory < 0) glory = t;
    if (m === 4 && glory >= 0 && vict < 0) vict = t;
    if (e.peek('gm_st') === 3) { end = t; break; }
    end = t;
  }
  check(glory >= 278 && glory <= 284 && vict >= 510 && vict <= 516 && e.peek('gm_st') === 3, `entrée : marche triomphale à la sortie du tunnel (trame ${glory}), fanfare sur la marche (${vict}), gros plan ensuite`);
}
{
  // parade : hymne, bus à deux ponts (rambarde rangée 17, nom rangée 19)
  const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
  e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30); for (let d = 0; d < 7; d++) { e.tap('DOWN'); e.run(4); } e.tap('A');
  runUntil(e, () => e.peek('gm_st') === 5, 600); e.run(30);
  const vm = e.nes.ppu.vramMem, row = (r) => Array.from(vm.slice(0x2000 + r * 32 + 6, 0x2000 + r * 32 + 26));
  const front = vm[0x2000 + 17 * 32 + 2], rail = row(17).filter(t => t !== front && t >= 0x80).length;
  const name = row(19).slice(1, 18).every((t, i) => t === 0xE0 + i);
  // ciel de Londres : monuments (tuiles à partir de $C6, hors lettres), haut
  // du ciel en palette 3, étoile qui scintille, feux d'artifice (tuile 3)
  const skyT = new Set(); for (const b of [0x2000, 0x2400]) for (let r = 2; r < 10; r++) for (let c = 0; c < 32; c++) { const t = vm[b + r * 32 + c]; if (t >= 0xC6 && (t < 0xE0 || t > 0xF0)) skyT.add(t); }
  let eye = 0; for (let r = 4; r < 10; r++) for (let c = 24; c < 29; c++) { const t = vm[0x2400 + r * 32 + c]; if (t >= 1 && t < 0x20) eye++; }   // (London Eye : tuiles $01-$1F, à la place de la police)
  const skyPal = [0x23C0, 0x27C0].every(a => Array.from(vm.slice(a, a + 8)).every(v => v === 0xFF));
  const chrA = Array.from(vm.slice(0xC60, 0x1000)).join();
  const facT = new Set(); for (const b of [0x2000, 0x2400]) for (let r = 10; r < 14; r++) for (let c = 0; c < 32; c++) facT.add(vm[b + r * 32 + c]);   // (façades variées)
  let left = 0, twk = 0, fw = 0, chrP = chrA, cab = 0; const caps = []; const oam = e.addr('oam_buf'), M = e.nes.cpu.mem;
  for (let f = 0; f < 860 && e.peek('gm_st') === 5; f++) {
    e.run(1); left++;
    const c = Array.from(vm.slice(0xC60, 0x1000)).join(); if (c !== chrP) { twk++; chrP = c; }
    for (let i = 0; i < 256; i += 4) if (M[oam + i + 1] === 3 && M[oam + i] < 0xF0) { fw++; break; }
    if (f === 270 || f === 286) { const l = []; for (let i = 0; i < 256; i += 4) if (M[oam + i + 1] === e.peek('confetti_tile') && M[oam + i + 2] === 2 && M[oam + i] < 80) l.push(M[oam + i + 3] * 256 + M[oam + i]); caps.push(l.sort().join()); if (l.length >= 6) cab++; }
  }
  check(skyT.size >= 30 && eye >= 15 && skyPal && twk >= 40 && fw >= 60, `parade : ciel de Londres (${skyT.size} tuiles de monuments, lune et étoiles, London Eye ${eye} cases ; palette du ciel ${skyPal}), étoiles qui scintillent (${twk} fois), feux d'artifice (${fw} trames)`);
  check(cab === 2 && caps[0] !== caps[1] && facT.size >= 9, `parade : nacelles de la London Eye qui tournent (${caps.map(c => c.split(',').length).join('/')} sprites, positions changées ${caps[0] !== caps[1]}), façades variées (${facT.size} tuiles différentes)`);
  check(e.peek('music_cur') === 21 || left >= 860, 'parade : hymne');
  { const o = e.nes.ppu.spriteMem; let top = 255; for (let i = 0; i < 256; i += 4) if (o[i + 3] >= 96 && o[i + 3] < 120 && o[i] > 100 && o[i] < 160 && (o[i + 2] & 3) === 0) top = Math.min(top, o[i]);
    check(top <= 127, `parade : le champion debout sur l'impériale, le buste au-dessus de la rambarde (haut du corps à la ligne ${top + 1})`); }
  check(rail >= 18 && name && left >= 860, `parade : bus à deux ponts (rambarde ${rail}/20 tuiles, nom entre les ponts ${name}), le temps de l'hymne (${left + 30} trames et plus)`);
}
{
  // journal : cadre de la photo fermé, traits contre la photo (pas contre le bord de l'écran)
  const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
  e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30); for (let d = 0; d < 8; d++) { e.tap('DOWN'); e.run(4); } e.tap('A'); e.run(400);
  const vm = e.nes.ppu.vramMem, px = (t, y, b) => ((vm[t * 16 + y] >> (7 - b)) & 1) | (((vm[t * 16 + 8 + y] >> (7 - b)) & 1) << 1);
  const tl = vm[0x2000 + 12 * 32 + 1], tr = vm[0x2000 + 12 * 32 + 13];
  check(px(tl, 3, 7) !== 0 && px(tl, 3, 0) === 0 && px(tr, 3, 0) !== 0 && px(tr, 3, 7) === 0, `journal : cadre de la photo, traits contre la photo (gauche ${px(tl, 3, 0)}${px(tl, 3, 7)}, droite ${px(tr, 3, 0)}${px(tr, 3, 7)})`);
}
}
secEnd();
if (sec('Version 3.65 : gel sur frappe parfaite, balle de break, thème du lieu, ballons et drapeaux, journal selon le score')) {
console.log('Version 3.65 : gel sur frappe parfaite, balle de break, thème du lieu, ballons et drapeaux, journal selon le score');
{
  // frappe parfaite : la balle et le jeu s'arrêtent 3 trames (hit_stop), puis repartent
  let got = null;
  for (let k = 0; k <= 8 && !got; k++) {
    const e = boot(); startWith(e, { FMT: 3, SURF: 1 });
    runUntil(e, () => e.peek('ms') === 0, 300);
    const s16 = (n, v, o = 0) => { e.poke(n, v & 255, o); e.poke(n, (v >> 8) & 255, o + 1); };
    e.poke('ms', 2); e.poke('b_live', 1); e.poke('b_vis', 1); e.poke('b_serve', 0); e.poke('bounces', 1);
    e.poke('hitter', 1); e.poke('hitter_p', 1); e.poke('rally_hits', 3); e.poke('bgrav', 0);
    s16('plx', 128 * 64, 0); s16('ply', 200 * 64, 0);
    s16('bx', 138 * 64); s16('by', 155 * 64); s16('bz', 6 * 64); s16('bvx', 0); s16('bvy', 128); s16('bvz', 0);
    e.down('A'); e.run(Math.max(1, 15 - k)); e.up('A');
    for (let i = 0; i < 40 && e.peek('hitter') !== 0; i++) e.run(1);
    if (!e.peek('hit_perf')) continue;
    const st = e.peek('hit_stop'), b0 = e.peek16('by'); e.run(1); const b1 = e.peek16('by'); e.run(3); const b2 = e.peek16('by');
    got = { st, frozen: b0 === b1, moved: b2 !== b1 };
  }
  check(got && got.st >= 2 && got.frozen && got.moved, `frappe parfaite : arrêt sur image (${got ? got.st : '-'} trames restantes, balle figée ${got && got.frozen}, puis repart ${got && got.moved})`);
}
{
  // (3.75) balle lourde : renvoyer un coup parfait (frappe 3 de l'échange)
  // sans frappe parfaite coûte de la précision, de la vitesse et de la
  // longueur ; rien si le coup reçu n'était pas parfait
  const res = [];
  for (const hv of [0, 3]) {
    const e = boot(); startWith(e, { FMT: 3, SURF: 1 });
    runUntil(e, () => e.peek('ms') === 0, 300);
    const s16 = (n, v, o = 0) => { e.poke(n, v & 255, o); e.poke(n, (v >> 8) & 255, o + 1); };
    e.poke('ms', 2); e.poke('b_live', 1); e.poke('b_vis', 1); e.poke('b_serve', 0); e.poke('bounces', 1);
    e.poke('hitter', 1); e.poke('hitter_p', 1); e.poke('rally_hits', 3); e.poke('bgrav', 0); e.poke('perf_heavy', hv);
    s16('plx', 128 * 64, 0); s16('ply', 200 * 64, 0);
    s16('bx', 138 * 64); s16('by', 155 * 64); s16('bz', 6 * 64); s16('bvx', 0); s16('bvy', 128); s16('bvz', 0);
    e.down('A'); for (let i = 0; i < 60 && e.peek('hitter') !== 0; i++) e.run(1); e.up('A');
    res.push({ hit: e.peek('hitter') === 0, perf: e.peek('hit_perf'), sp: e.peek('sh_spread'), v: e.peek('sh_speed'), d: e.peekS16('sh_depth'), next: e.peek('perf_heavy') });
  }
  const [a, b] = res;
  check(a.hit && b.hit && !a.perf && !b.perf && b.sp === a.sp + 9 && b.v === a.v - (a.v >> 3) && b.d === a.d - 8 && a.next === 0 && b.next === 0,
    `balle lourde (3.75) : retour d'un coup parfait moins précis (écart ${a.sp} -> ${b.sp}), moins vif (${a.v} -> ${b.v}), plus court (${a.d} -> ${b.d})`);
}
{
  // (3.75) 2 joueurs : page de choix du joueur 2 à la manette 2 (elle
  // change le personnage et valide, la manette 1 n'y fait rien)
  const e = boot(); toMenu(e);
  for (let k = 0; k < 20 && e.peek('cursor') !== rowOf(e, O.MODE); k++) e.tap('DOWN');
  for (let k = 0; k < 8 && e.peek('opt_val', O.MODE) !== MODE.P2; k++) { e.tap('RIGHT'); e.run(10); }
  e.run(20);
  e.pickSkip = false; e.run(1);                       /* (pages de choix sans saut automatique) */
  e.tap('START'); runUntil(e, () => scr(e) === SS.PICK, 120); e.run(40);
  e.tap('A'); e.run(40);                              /* (page du joueur 1 validée à la manette 1) */
  const st = e.peek('pk_i'), q0 = e.peek('opt_val', O.P2);
  e.tap('RIGHT'); e.run(10); const q1 = e.peek('opt_val', O.P2);
  e.tap('A'); e.run(40); const st1 = e.peek('pk_i');
  e.tap('RIGHT', 2); e.run(10); const q2 = e.peek('opt_val', O.P2);
  e.tap('A', 2); e.run(40); const st2 = e.peek('pk_i');
  check(e.peek('opt_val', O.MODE) === MODE.P2 && st === 1 && q1 === q0 && st1 === 1 && q2 !== q0 && st2 === 2,
    `2 joueurs : page du joueur 2 à la manette 2 (manette 1 : ${q0} -> ${q1}, page ${st} -> ${st1} ; manette 2 : -> ${q2}, page -> ${st2})`);
}
{
  // (3.75) noms des joueurs toujours à la même place : l'équipe 1 à gauche,
  // l'équipe 2 à droite, avant et après les changements de côté
  const e = boot(); startWith(e, { FMT: 3 }); allCpu(e);
  const nt = (x, n) => { let t = ''; for (let i = 0; i < n; i++) t += String.fromCharCode(e.nes.ppu.vramMem[0x2000 + 32 + x + i]); return t; };
  const seen = new Map();
  runUntil(e, () => {
    if (e.peek('ms') === 2 && !e.peek('hud_dirty')) seen.set(e.peek('sc_swap'), nt(1, 5) + '|' + nt(26, 5));
    return seen.size >= 2 || app(e) !== AS.MATCH;
  }, 60000);
  const v = [...seen.values()];
  check(seen.size === 2 && v[0] === v[1], `noms des joueurs à la même place des deux côtés du court (${[...seen].map(([k, t]) => k + ' : ' + t).join(' ; ')})`);
}
{
  // (3.75) annonces centrées en demi-cases : un « ! » final compte pour une
  // demi-case (« AMORTIE ! », 9 caractères, commence en case 3 et non 2)
  const e = boot(); startWith(e, { FMT: 3 }); allCpu(e);
  const seen = new Map();
  runUntil(e, () => {
    let raw = ''; for (let i = 0; i < 14; i++) raw += String.fromCharCode(e.peek('msg1', i));
    const t = raw.trim();
    if (t && e.peek('msg_timer')) seen.set(t, raw.indexOf(t[0]));
    return seen.size >= 6 && [...seen.keys()].some((k) => k.endsWith('!')) || app(e) !== AS.MATCH;   /* (4.03c : plus d'annonce impaire terminée par « ! ») */
  }, 30000);
  const bad = [...seen].filter(([t, o]) => o !== (29 - 2 * t.length + (t.endsWith('!') ? 1 : 0)) >> 2);
  check(seen.size >= 3 && [...seen.keys()].some((k) => k.endsWith('!')) && !bad.length,
    `annonces centrées, « ! » final compté pour une demi-case (${[...seen].map(([t, o]) => o + ':' + t).join(', ')})`);
}
{
  // annonce « BALLE DE BREAK » : l'équipe 1 mène 40-0 sur le service adverse
  const e = boot(); startWith(e, { FMT: 3 }); allCpu(e);
  let seen = false, first = 1;
  runUntil(e, () => {
    /* (4.00) dès le premier point, service adverse : sinon, selon les échanges, les jeux de service
       adverse tombaient tous sur un changement de côté, dont le message passe avant l'annonce */
    if (first && e.peek('ms') === 0) { e.poke('sc_server', 1); first = 0; }
    if (e.peek('ms') === 0 && !e.peek('cer') && e.peek('sc_points', 0) < 3) { e.poke('sc_points', 3, 0); e.poke('sc_points', 0, 1); }
    if (msgText(e) === 'BALLE DE BREAK') seen = true;
    return seen || app(e) !== AS.MATCH;
  }, 8000);
  check(seen, 'annonce « BALLE DE BREAK » entre les points');
}
{
  // (3.67) présentation : plus de thème par lieu, la musique des menus
  // continue (Marche des Turcs ; valse au court Margaux)
  const res = [];
  for (const [env, want] of [[5, 1], [2, 1], [0, 1], [4, 7]]) {
    const e = boot(); toMenu(e); setOpts(e, { ENV: env }); e.tap('START');
    for (let n = 0; n < 90 && app(e) === AS.SCREENS && scr(e) === SS.MENU; n++) e.run(1);
    passCustom(e); runUntil(e, () => scr(e) === SS.PRESENT, 200); e.run(40);
    res.push([env, e.peek('music_cur'), want]);
  }
  check(res.every(([, m, w]) => m === w), `présentation : la musique des menus continue, valse au court Margaux (${res.map(([v, m]) => v + ' -> ' + m).join(', ')})`);
}
{
  // parade : ballons ($FD) et drapeaux ($FE), bus qui se balance (fly_x[0] 0 et 1)
  const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
  e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30); for (let d = 0; d < 7; d++) { e.tap('DOWN'); e.run(4); } e.tap('A');
  runUntil(e, () => e.peek('gm_st') === 5, 600); e.run(30);
  let bal = 0, flg = 0; const sw = new Set(); let lineOk = true;
  for (let f = 0; f < 300; f++) { e.run(1); const t = oamTiles(e); if (t.has(0xFD)) bal++; if (t.has(0xFE)) flg++; const d = e.peek('bus_dy'); sw.add(d); if (e.peek('split_l') !== 135 - d || e.peek('split_on') !== 7) lineOk = false; }
  const chr = Array.from(e.nes.ppu.vramMem.slice(0x1FD0, 0x1FE0));
  check(bal >= 250 && flg >= 250 && sw.has(0) && sw.has(3) && lineOk && chr[0] === 0x3C, `parade : ballons (${bal} trames), drapeaux (${flg} trames), bus qui rebondit (${[...sw].sort().join('/')} px, bande avancée d'autant ${lineOk})`);
}
{
  // (3.67) seul le bus rebondit : la rue reprend toujours à la rangée 23
  // (adresse du PPU posée par l'interruption : Y = 184, quelle que soit la
  // hauteur du bus ; avant, elle montait avec lui)
  const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
  e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30); for (let d = 0; d < 7; d++) { e.tap('DOWN'); e.run(4); } e.tap('A');
  runUntil(e, () => e.peek('gm_st') === 5, 600); e.run(30);
  const mm = e.nes.mmap, w = mm.write.bind(mm); let wr = [];
  mm.write = (a, v) => { if (a === 0x2005 || a === 0x2006) wr.push([a, v, e.nes.ppu.scanline]); return w(a, v); };
  const dys = new Set(), rows = new Set(), lines = new Set();
  for (let f = 0; f < 200; f++) {
    wr = []; e.run(1); dys.add(e.peek('bus_dy'));
    const s6 = wr.filter(x => x[0] === 0x2006), s5 = wr.filter(x => x[0] === 0x2005);
    const lo = s6[s6.length - 1], y = s5[s5.length - 2];
    rows.add(`${y && y[1]}/${lo && (lo[1] & 0xE0).toString(16)}`); lines.add(lo && lo[2]);   // (3.68 : ligne exacte ; à 4 lignes près, l'écart d'une trame sur deux changements de hauteur passait)
  }
  mm.write = w;
  check(dys.size === 4 && rows.size === 1 && rows.has('184/e0') && lines.size === 1, `parade : le bus rebondit (${[...dys].sort().join('/')} px) mais la rue reste en place (rangée ${[...rows].join(', ')}, ligne de l'interruption ${[...lines].join('/')})`);
  // (3.68) le public à côté du bus (rangée 17, dans la bande du bus, qui
  // commence bus_dy lignes plus haut) ne monte plus avec lui : son dessin
  // (P_C_FRONT, $89) est descendu d'autant, son bas passe dans la rangée 18
  // ($7F ; 3.71 : la chaussée grise, son bas est caché) ; colonne affichée des lignes 136 à 140, à une rotation près (le
  // motif suit les immeubles), identique quelle que soit la hauteur
  { const vm = e.nes.ppu.vramMem, rot = (v) => Math.min(...[0, 1, 2, 3, 4, 5, 6, 7].map((k) => ((v >> k) | (v << (8 - k))) & 255));
    const sigs = new Set(), hs = new Set(); let top = true;
    for (let f = 0; f < 200; f++) {
      e.run(1); const d = 135 - e.peek('split_lk'); hs.add(d);
      const ln = (t, l) => [rot(vm[t * 16 + l]), rot(vm[t * 16 + 8 + l])].join('.');
      for (let l = 0; l < d; l++) if (vm[0x89 * 16 + l] !== 0xFF || vm[0x89 * 16 + 8 + l] !== 0) top = false;   // (le haut : jaune plein, comme le bas de la rangée 16)
      const col = []; for (let L = 0; L < 5; L++) { const q = L + d; col.push(ln(0x89, q)); }   // (3.71 : en dessous, la chaussée grise : les 5 lignes du haut, d de 0 à 3)
      sigs.add(col.join(' '));
    }
    check(hs.size === 4 && sigs.size === 1 && top, `parade : le public à côté du bus reste en place quand il rebondit (${hs.size} hauteurs, ${sigs.size} dessin(s) de la colonne, haut jaune ${top})`); }
}
{
  // journal : première ligne de l'article selon le score de la finale, date à la fin
  const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
  e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30); for (let d = 0; d < 8; d++) { e.tap('DOWN'); e.run(4); } e.tap('A'); e.run(400);
  const l0 = e.text(2, 24, 28).trim(), l4 = e.text(2, 27, 28).trim();   /* (3.98 : date en rangée 27, mini NES) */
  check(/DEMONSTRATION|SANS PERDRE|SUSPENSE|JEU DECISIF|FOULE EN DELIRE/.test(l0) && /SEPTEMBRE|NOVEMBRE/.test(l4), `journal : « ${l0} » … « ${l4} »`);
}
}
secEnd();
if (sec('Version 3.66 : Canon de Pachelbel au générique de fin')) {
console.log('Version 3.66 : Canon de Pachelbel au générique de fin');
{
  // générique de fin : basse seule, puis les deux violons entrent à deux mesures
  // d'intervalle (512 trames) sur la même piste ; le 3e violon n'est pas lancé
  // (l'alternance sur le carré 1 vibrait) ; $4003 réécrit seulement s'il
  // change ; crescendo : volume du 1er violon plus fort au 3e cycle qu'au 1er
  const e = boot(); e.cerSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 200); e.run(10);
  e.tap('START', 2);   /* (3.71 : séquences cachées, START de la manette 2) */ e.run(30); for (let d = 0; d < 9; d++) { e.tap('DOWN'); e.run(4); } e.tap('A');
  runUntil(e, () => e.peek('music_cur') === 10, 600);
  const m = e.nes.cpu.mem, mb = e.addr('mus_buf'), tp = e.addr('trk_ptr'), cv = e.addr('cn_v');
  const p = e.nes.papu, ow = p.writeReg.bind(p); let w4003 = 0, v1 = 0, v3 = 0;
  p.writeReg = (a, v) => { if (a === 0x4003) w4003++; if (a === 0x4004 && (v & 15)) { if (frame < 1010) v1 = Math.max(v1, v & 15); else if (frame >= 1545) v3 = Math.max(v3, v & 15); } return ow(a, v); };
  const on = [-1, -1]; let third = 0, frame = 0;
  for (; frame < 1850; frame++) {
    e.run(1);
    if (on[0] < 0 && m[tp] !== 0 && ((m[tp] | m[tp + 1] << 8) - mb) > 18) on[0] = frame;
    if (on[1] < 0 && m[cv] !== 0xFE) on[1] = frame;
    if (m[cv + 2] !== 0xFE) third++;
  }
  p.writeReg = ow;
  check(e.peek('canon3') === 1 && on[0] >= 507 && on[0] <= 527 && on[1] >= 1019 && on[1] <= 1039 && third === 0 && w4003 < 200 && v1 >= 1 && v3 > v1,
    `générique : Canon de Pachelbel, entrées des violons aux trames ${on.join(', ')} (512, 1024 attendues), 3e violon muet (${third}), ${w4003} écritures de $4003, crescendo (volume ${v1} puis ${v3})`);
}
}
if (sec('Version 3.69 : marque au sol fidèle aux zooms')) {
console.log('Version 3.69 : marque au sol fidèle aux zooms');
{
  // (3.69) marque au sol (option MARQUE) d'un rebond poussé près d'une ligne
  // de fond ou de côté, à plat et en perspective : à l'écran, la marque (4 x 2
  // px) mord sur la ligne quand la balle la touche, sinon son bord en est à la
  // distance du bord de la balle montrée par les zooms x 2 et x 4 (hl_bd ;
  // au moins un pixel, à un pixel près ; en perspective, colonnes resserrées)
  let seed = 12345; const rnd = n => { seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF; return (seed >> 8) % n; };
  let n = 0, bad = 0; const kinds = [0, 0, 0, 0], axes = [0, 0], views = [0, 0], fx = [];
  for (const [VIEW, SIDE] of [[0, 0], [1, 0], [0, 1], [1, 1]]) {
    const e = boot(true); startWith(e, { FMT: 1, REPLAY: 0, MARK: 1, VIEW }); allCpu(e);
    const mem = e.nes.cpu.mem, oam = e.addr('oam_buf');
    const lum = c => (c & 255) + ((c >> 8) & 255) + ((c >> 16) & 255);
    const px = (x, y) => e.frameBuf[y * 256 + x] & 0xFFFFFF;
    const s16 = nm => { const v = e.peek16(nm); return v >= 32768 ? v - 65536 : v; };
    let pinned = 0, pts = 0, pms = 0, pm = 0, rec = null, mk0 = 0, got = 0, mkp = null;
    for (let f = 0; f < 60 * 60 * 25 && got < 14 && pts < 60 && app(e) === AS.MATCH; f++) {
      e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 13 ? 1 : 0);
      const bz = s16('bz'), bvz = s16('bvz'), bvy = s16('bvy'), bvx = s16('bvx');
      if (e.peek('ms') === 2 && e.peek('b_live') && !e.peek('b_serve') && !e.peek('bounces') && bz > 0 && bvz < 0 && bz < -bvz * 2 && !pinned) {
        /* rebond poussé : près d'une ligne de fond, ou d'une ligne de côté au milieu du camp */
        const nf = Math.ceil(bz / -bvz), top = bvy < 0;
        const ty = SIDE ? (top ? 70 : 190) * 64 : (top ? 41 + rnd(13) : 211 + rnd(13)) * 64 + rnd(64);
        if (SIDE) { const tx = (rnd(2) ? 70 + rnd(10) : 178 + rnd(10)) * 64 + rnd(64), nx = tx - bvx * nf; e.poke('bx', nx & 255); e.poke('bx', (nx >> 8) & 255, 1); }
        const ny = ty - bvy * nf; e.poke('by', ny & 255); e.poke('by', (ny >> 8) & 255, 1); pinned = 1;
      }
      if (e.peek('bounces')) pinned = 0;
      e.run(1);
      const ms = e.peek('ms'), m = e.peek('mk_on');
      if (pms !== 2 && ms === 2) pts++;
      pms = ms;
      if (m && !pm) { mk0 = f; const bd = e.peek16('hl_bd'); rec = (bd >> 14) && ((bd >> 11) & 1) === (SIDE ? 0 : 1) ? { k: bd >> 14, v: bd & 0x7FF } : null; }
      pm = m;
      /* (4.00) positions de la tuile 2 peu après le rebond : la marque, immobile, et l'ombre de la balle, qui
         s'en va ; ensuite seule une position déjà vue compte (la balle arrêtée près de la ligne, marque éteinte
         par son clignotement, ne passe plus pour elle) */
      const t2 = () => { const r = []; for (let i = 0; i < 64; i++) { const o = oam + i * 4; if (mem[o] < 0xEF && mem[o + 1] === 2 && (mem[o + 2] & 3) === 2) r.push(mem[o + 3] * 256 + mem[o]); } return r; };
      if (m && f - mk0 >= 2 && f - mk0 <= 12) { const r = t2(); if (r.length) mkp = mkp && f - mk0 > 2 ? mkp.concat(r) : r; }
      if (!rec || !m || f - mk0 < 40 || !(e.peek('frame_cnt') & 0x18)) continue;   /* (après la poussière du rebond, même tuile ; marque montrée) */
      let s = null, ns = 0;
      for (const p of t2()) if (mkp && mkp.includes(p)) { ns++; s = [p >> 8, p & 255]; }
      if (ns !== 1) continue;
      const x0 = s[0] + 1, x1 = s[0] + 4, y0 = s[1] + 4, y1 = s[1] + 5;   /* (pixels de la tuile 2 : colonnes 1 à 4, rangées 3 et 4) */
      let l0 = null, l1 = null;
      if (SIDE) {   /* ligne de côté : une colonne claire, relevée au-dessus et au-dessous de la marque (oblique en perspective) */
        const colAt = dy => { const c = []; for (let x = x0 - 14; x <= x1 + 14; x++) if (lum(px(x, y0 + dy)) > 600) c.push(x); return c.length === 1 && c[0] >= x0 - 9 && c[0] <= x1 + 9 ? c[0] : null; };
        for (const d of [4, 6, 8]) { const a = colAt(-d), b = colAt(d + 1); if (a !== null && b !== null && Math.abs(a - b) <= 2) { l0 = l1 = (a + b) / 2; break; } }
      } else {      /* ligne de fond : deux rangées claires, à côté de la marque */
        for (const dx of [-12, 12, -16, 16]) { const r = []; for (let y = y0 - 14; y <= y1 + 14; y++) if (lum(px(((x0 + x1) >> 1) + dx, y)) > 600) r.push(y); if (r.length === 2 && r[1] === r[0] + 1) { [l0, l1] = r; break; } }
      }
      if (l0 === null) { rec = null; continue; }
      const a0 = SIDE ? x0 : y0, a1 = SIDE ? x1 : y1;
      const gap = a0 > l1 ? Math.floor(a0 - l1 - 0.5) : a1 < l0 ? Math.floor(l0 - a1 - 0.5) : -1;
      const cm = rec.v & 0x400 ? 0.5 : rec.v & 0x3FF, d = cm / 14.15, tol = VIEW && SIDE ? 2 : 1;
      const ok = rec.k === 2 ? gap < 0 : gap >= 1 && gap - d <= tol && d - gap <= tol;
      n++; got++; kinds[rec.k]++; axes[SIDE]++; views[VIEW]++;
      if (!ok) { bad++; fx.push(`${VIEW ? 'perspective' : 'à plat'} ${SIDE ? 'côté' : 'fond'} ${['', 'dehors', 'touchée', 'bonne'][rec.k]} ${rec.k === 2 ? '' : cm + ' cm'} : écart ${gap}`); }
      rec = null;
    }
  }
  check(n >= 40 && kinds[1] >= 6 && kinds[2] >= 6 && axes[0] >= 15 && axes[1] >= 15 && views[1] >= 15 && bad === 0,
    `marque au sol comme les zooms : ${n} marques (${kinds[1]} dehors, ${kinds[2]} touchées, ${kinds[3]} bonnes ; ${axes[0]} lignes de fond, ${axes[1]} de côté ; ${views[1]} en perspective), ${bad} différente(s) ${fx.join(' ; ')}`);
}
}
if (sec('Version 3.82 : compétition à plusieurs, chacun un set de son match à tour de rôle')) {
console.log('Version 3.82 : compétition à plusieurs, chacun un set de son match à tour de rôle');
{
  // deux joueurs humains, matchs en 3 sets contre l'ordinateur : à la fin
  // d'un set, le match est suspendu et le tour passe à l'autre ; chacun
  // reprend son match au même score, avec ses statistiques
  const e = boot(); startWith(e, { MODE: MODE.COMP, COMP: 0, TYPE: 0, CPART: 1, P1: 0, P2: 5, FMT: 1 });
  skipIntro(e);
  const row = (y) => e.text(0, y, 32).replace(/\0/g, ' ').trim();
  const toSet = (w) => {
    const n0 = e.peek('sc_set_no');
    return runUntil(e, () => app(e) === AS.SCREENS && scr(e) === SS.SETBREAK, 60 * 60 * 10, () => {
      if ([1, 2, 3, 11, 13].includes(e.peek('cer'))) e.poke('cer_skip', 1);
      if (e.peek('sc_set_no') === n0 && e.peek('ms') === 0 && !e.peek('cer')) { e.poke('sc_games', w ? 0 : 5, 0); e.poke('sc_games', w ? 5 : 0, 1); e.poke('sc_points', w ? 0 : 3, 0); e.poke('sc_points', w ? 3 : 0, 1); }
    });
  };
  const st = () => [0, 1].map(k => e.peek('st_points', k)).concat([0, 1].map(k => e.peek('sc_sets', k)), [e.peek('sc_set_no'), e.peek('tm_set'), e.peek('sc_hist', 0), e.peek('sc_hist', 1)]).join(',');
  const me0 = e.peek('c_me');
  toMatch(e); allCpu(e);
  const b1 = toSet(0) && row(27), s1 = st();
  e.tap('A'); e.run(60);
  const h2 = [scr(e), row(6), row(12), row(17), row(25)];   /* (3.85) écran du joueur suivant, puis un bouton : l'étape */
  e.tap('A'); e.run(60);
  const p2 = [scr(e), e.peek('c_me'), e.nes.cpu.mem[0x17F], row(17)];
  toMatch(e); allCpu(e);
  const fresh = e.peek('sc_set_no') === 0 && e.peek('st_points', 0) + e.peek('st_points', 1) === 0;   /* (son match à lui : du début) */
  const b2 = toSet(1) && row(27), s2 = st();
  e.tap('A', 2); e.run(60);                                     /* (pendant son match, seule sa manette agit) */
  const h1 = [scr(e), row(6), row(12), row(17), row(25)];
  e.tap('A'); e.run(60);
  const p1 = [scr(e), e.peek('c_me'), e.nes.cpu.mem[0x17F], row(17)];
  toMatch(e);
  const r1 = st(), cer1 = e.peek('cer');
  allCpu(e);
  e.poke('sc_winner', 0); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 2);
  runUntil(e, () => app(e) === AS.SCREENS, 60); e.run(20);
  e.tap('A'); e.run(40); skipIntro(e);
  const me2 = e.peek('c_me');
  toMatch(e);
  const r2 = st();
  check(me0 === 0 && b1 === 'UN BOUTON : JOUEUR 2, A TOI' && p2[0] === SS.COMP && p2[1] === 1 && p2[2] === 1 && p2[3] === '' && fresh,
    `fin du 1er set du joueur 1 : « ${b1} », puis l'étape du joueur 2 (écran ${p2[0]}, joueur ${p2[1]}, suspendus ${p2[2]}), son match depuis le début (${fresh})`);
  check(b2 === 'UN BOUTON : JOUEUR 1, A TOI' && p1[0] === SS.COMP && p1[1] === 0 && p1[2] === 3 && p1[3] === 'MATCH EN COURS : 1-0',
    `fin du 1er set du joueur 2 : « ${b2} », puis l'étape du joueur 1 (joueur ${p1[1]}, suspendus ${p1[2]}, « ${p1[3]} »)`);
  check(h2[0] === SS.SETBREAK && h2[1].startsWith('A TOI, JOUEUR 2') && h2[2].includes('CONTRE') && h2[3] === 'PREMIER SET' && h2[4] === "UN BOUTON : C'EST PARTI !"
    && h1[0] === SS.SETBREAK && h1[1].startsWith('A TOI, JOUEUR 1') && h1[3] === 'MATCH EN COURS : 1-0',
    `(3.85) écran du joueur suivant : « ${h2[1]} », « ${h2[2]} », « ${h2[3]} » ; puis « ${h1[1]} », « ${h1[3]} »`);
  check(r1 === s1 && cer1 === 0 && me2 === 1 && r2 === s2,
    `reprises : joueur 1 au même score et mêmes statistiques (${r1} ; avant ${s1}), sans entrée des joueurs (cer ${cer1}) ; son match fini, le joueur 2 reprend le sien (${me2} : ${r2} ; avant ${s2})`);
}
}
if (sec('Version 3.83 : contrôle intégral (menu, entraînement, fin de compétition)')) {
console.log('Version 3.83 : contrôle intégral (menu, entraînement, fin de compétition)');
{
  // libellés des réglages entiers dès l'affichage (« NIVEAU C U » : la
  // retouche de la balle de fond lisait le texte dans une autre banque)
  const e = boot(); toMenu(e);
  const rows = []; for (let y = 3; y < 23; y++) { const t = e.text(3, y, 13).replace(/\0/g, ' ').trim(); if (t) rows.push(t); }
  check(rows.includes('NIVEAU CPU') && rows.includes('FORMAT') && rows.includes('OPTIONS'), `réglages : libellés entiers à l'ouverture (${rows.join(' / ')})`);
}
{
  // entraînement : pas de décalage vertical hérité du fondu du menu, le
  // bandeau du haut reste entier sous le bord de l'écran
  const e = boot(); startWith(e, { MODE: MODE.TRAIN }); runUntil(e, () => app(e) === AS.MATCH, 600); e.run(60);
  check(e.peek('scroll_y') === 0 && e.nes.ppu.regFV === 0, `entraînement : défilement vertical nul (${e.peek('scroll_y')}, ${e.nes.ppu.regFV})`);
}
{
  // fin de compétition perdue : titre doré (nom de la compétition), rang
  // séparé des deux-points
  const e = boot(); startWith(e, { MODE: MODE.COMP, COMP: 5, FMT: 3 }); skipIntro(e); e.run(30);
  for (let k = 0; k < 8 && scr(e) !== SS.COMP_END; k++) {
    toMatch(e); allCpu(e); e.poke('sc_winner', 1); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 2);
    runUntil(e, () => app(e) === AS.SCREENS, 120); e.run(90); e.tap('A'); e.run(90); skipIntro(e); e.run(60);
  }
  const r6 = e.text(0, 6, 32).replace(/\0/g, ' ');
  check(scr(e) === SS.COMP_END && /: +\d+E/.test(r6) && !e.text(0, 2, 32).includes('LE GRAND RATINOT'), `fin de compétition : « ${r6.trim()} », plus de texte nu en haut`);
}
}
if (sec('Version 3.85 : réglages par défaut, dernier match, nouveau record')) {
console.log('Version 3.85 : réglages par défaut, dernier match, nouveau record');
{
  // mode d'emploi : texte codé sur 6 bits (tools/gen_mantext.py), page 11 COMPÉTITIONS
  const e = boot(); e.tap('UP'); e.tap('UP'); e.tap('A'); e.run(10);   /* (3.90 : MODE D'EMPLOI) */
  for (let i = 0; i < 10; i++) { e.tap('RIGHT'); e.run(5); }
  const L = (i) => e.text(2, 5 + i, 18).replace(/\0/g, ' ').trimEnd();
  check(e.peek('page') === 10 && L(0) === 'TOURNOI, POULES,' && L(2) === 'PERSONNALISE,' && L(9) === 'RANG MONDIAL :' && L(12) === 'A PLUSIEURS : UN' && L(16) === 'REPRIS AU RETOUR.' && L(8) === '',   /* (3.94d : plus de ligne SAISON) */
    `mode d'emploi, page 11 : « ${L(9)} », « ${L(12)} », « ${L(16)} »`);
}
{
  // SELECT dans les réglages : toutes les valeurs par défaut
  const e = boot(); toMenu(e);
  const def = [...Array(27)].map((_, k) => e.peek('opt_val', k)); def[24] = 1;   /* (boot : vue à plat ; défaut : perspective) */
  setOpts(e, { MODE: MODE.COMP, FMT: 2, LEVEL: 3, SURF: 2 }); e.run(5);
  const chg = def.some((v, k) => e.peek('opt_val', k) !== v);
  e.tap('SELECT'); e.run(30);
  const back = def.every((v, k) => e.peek('opt_val', k) === v);
  let lvl = ''; for (let y = 3; y < 23; y++) if (e.text(3, y, 13).startsWith('NIVEAU CPU')) lvl = e.text(16, y, 10).replace(/\0/g, ' ').trim();
  check(chg && back && e.peek('cursor') === 0 && lvl === 'NORMAL', `réglages : SELECT remet les valeurs par défaut (changées ${chg}, revenues ${back}, niveau « ${lvl} »)`);
}
{
  // compétition perdue : le dernier match, vainqueur et score des sets (3.87 : nom de l'adversaire quelconque, le tirage dépend du moment du lancement)
  const e = boot(); startWith(e, { MODE: MODE.COMP, COMP: 0, FMT: 1 }); skipIntro(e); e.run(30);
  toMatch(e); allCpu(e);
  e.poke('sc_sets', 0, 0); e.poke('sc_sets', 2, 1); e.poke('sc_hist', 4, 0); e.poke('sc_hist', 6, 1); e.poke('sc_hist', 5, 2); e.poke('sc_hist', 7, 3);
  e.poke('sc_winner', 1); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 2);
  runUntil(e, () => app(e) === AS.SCREENS, 120); e.run(90); e.tap('A'); e.run(90); skipIntro(e); e.run(60);
  const r8 = e.text(0, 8, 32).replace(/\0/g, ' ').trim(), r9 = e.text(0, 9, 32).replace(/\0/g, ' ').trim();
  check(scr(e) === SS.COMP_END && /^BATTU PAR : [A-Z]+$/.test(r8) && r9 === 'SCORE : 6-4 7-5', `fin de compétition : « ${r8} », « ${r9} »`);
}
{
  // entraînement : record battu, « NOUVEAU RECORD ! »
  const e = boot(); startWith(e, { MODE: MODE.TRAIN, EX: 0, COUNT: 0 });
  const ok = runUntil(e, () => app(e) === AS.SCREENS, 60 * 60 * 8, () => botStep(e));
  e.releaseAll(); e.run(20);
  const r19 = e.text(0, 19, 32).replace(/\0/g, ' ').trim(), rec = e.text(24, 14, 2);
  check(ok && scr(e) === SS.TRAIN_RES && e.peek('tr_score') > 0 && r19 === 'NOUVEAU RECORD !' && +rec === e.peek('tr_score'),
    `fin d'exercice : « ${r19} » (record ${rec}, ${e.peek('tr_score')} points)`);
}
}
if (sec('Version 3.94f : logo, astuces, sauvegarde, effacement des données')) {
console.log('Version 3.94f : logo, astuces, sauvegarde, effacement des données');
{
  // logo de l'éditeur avant l'ouverture (intro/src/story.c)
  // (police de l'ouverture : ses propres tuiles ; vide = celle de l'espace, lettre = autre tuile)
  const e = new Emu(rom); e.run(90);
  const v = e.nes.ppu.vramMem, sp = v[0x2000], row = (y) => { let m = ''; for (let x = 0; x < 32; x++) m += v[0x2000 + y * 32 + x] === sp ? '.' : '#'; return m; };
  const a = row(13), b = row(16), c = row(10);
  check(a === '..........########.####.........' && b === '............########............' && c === '.'.repeat(32), `logo au démarrage (MARTINOT SOFT : ${a}, PRÉSENTE : ${b})`);
}
{
  // astuce (ou rappel des touches) sur la présentation du match, tirée au hasard
  const seen = new Set(); let ok = true;
  for (let k = 0; k < 6; k++) {
    const e = boot(); toMenu(e); e.run(1 + k * 13); e.tap('START');
    runUntil(e, () => scr(e) === SS.PRESENT && litScr(e), 120); e.run(30);
    const t = e.text(0, 25, 32).replace(/\0/g, ' ').trim();
    if (!t.startsWith('ASTUCE : ') && !t.startsWith('EN JEU : ')) ok = false;
    seen.add(t);
  }
  check(ok && seen.size >= 3, `présentation : astuces variées (${[...seen].join(' / ')})`);
}
{
  // entraînement : NE PAS ÉTEINDRE, puis SAUVEGARDÉ
  const e = boot(); startWith(e, { MODE: MODE.TRAIN, EX: 0, COUNT: 0 });
  runUntil(e, () => app(e) === AS.SCREENS, 60 * 60 * 8, () => botStep(e)); e.releaseAll();
  runUntil(e, () => scr(e) === SS.TRAIN_RES && litScr(e), 200); e.run(2);
  const a = e.text(8, 27, 15); e.run(60); const b = e.text(8, 27, 15).trim();
  check(a === 'NE PAS ETEINDRE' && b === 'SAUVEGARDE', `fin d'exercice : « ${a} » puis « ${b} »`);
}
{
  // options : EFFACER LES DONNÉES, deux confirmations (B renonce), puis tout est remis à zéro et la console redémarre
  const e = boot(); toMenu(e); e.run(20);
  const sv = e.addr('sv'); e.nes.cpu.mem[sv + 4] = 7; e.nes.cpu.mem[0x7FF0] = 0x55;
  openOpts(e); e.run(20);
  let idx = -1; for (let i = 0; i < e.peek('nvis'); i++) if (e.peek('vis', i) === 34) idx = i;
  e.poke('cursor', idx); e.run(10);
  const h = () => (e.text(2, 24, 28) + '|' + e.text(2, 25, 28)).replace(/\0/g, ' ').replace(/ +/g, ' ').trim();
  const r0 = h(); e.tap('A'); const r1 = h(); e.tap('B'); e.run(10); const r2 = h();
  e.tap('A'); e.tap('A'); const r3 = h();
  check(idx > 0 && r0.startsWith('PALMARES, RECORDS') && r1.startsWith('EFFACER TOUTES LES DONNEES ?') && r2 === r0 && r3.startsWith('SUR ? TOUT SERA PERDU.'),
    `options : EFFACER LES DONNÉES (« ${r1} », B, « ${r3} »)`);
  // (le banc écrit d'office dans la RAM de cartouche hors de l'ouverture : coupé pendant le redémarrage)
  const sk = [e.pickSkip, e.customSkip, e.cerAddr]; e.pickSkip = e.customSkip = false; e.cerAddr = undefined;
  e.tap('A'); e.run(40); const intro = (e.nes.cpu.mem[0x100] & 0x80) !== 0;
  e.tap('START', 1, 1, 0); e.run(45); [e.pickSkip, e.customSkip, e.cerAddr] = sk;
  check(intro && scr(e) === 0 && e.nes.cpu.mem[sv + 4] === 0 && e.nes.cpu.mem[0x7FF0] === 0, `données effacées, redémarrage par l'ouverture (palmarès ${e.nes.cpu.mem[sv + 4]}, joueur créé ${e.nes.cpu.mem[0x7FF0]})`);
  toMenu(e); e.run(30);
  check(scr(e) === SS.MENU && e.text(3, 10, 9) === 'COMMENCER', 'menu de nouveau utilisable après l\'effacement');
}
}
if (sec('Version 3.95 : JEU SET ET MATCH, défis 17 à 24, joueurs au palmarès')) {
console.log('Version 3.95 : JEU SET ET MATCH, défis 17 à 24, joueurs au palmarès');
{
  // fin de match : « JEU SET ET MATCH » en grand et en or, le vainqueur, puis les résultats (A abrège) ;
  // joueur 1 vainqueur 6-0 6-0 : défis « set » et « match sans céder un jeu », fanfare ; palmarès : joueurs et défis
  const e = boot(); toMenu(e); e.tap('START'); toMatch(e); e.run(60);   /* (cer_skip passe l'écran de fin : coupé ci-dessous) */
  e.poke('sc_sets', 2, 0); e.poke('sc_sets', 0, 1); e.poke('sc_hist', 6, 0); e.poke('sc_hist', 0, 1); e.poke('sc_hist', 6, 2); e.poke('sc_hist', 0, 3);   /* (poke : symbole, valeur, décalage) */
  e.poke('sc_winner', 0); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('ms_timer', 2);
  e.cerSkip = false;
  const card = () => String.fromCharCode(...Array.from({ length: 16 }, (_, i) => e.peek('deco_str', i))) === 'JEU SET ET MATCH' && e.peek('scroll_y') === 160 && litScr(e);
  runUntil(e, card, 3000); const on = card(), nm = e.text(14, 6, 4).replace(/\0/g, ' ').trim(), quote = e.text(0, 9, 32).replace(/\0/g, ' ').trim(), q5 = e.text(5, 9, 1);
  let gold = 0; for (let x = 0; x < 32; x++) if (e.nes.ppu.vramMem[0x2000 + 2 * 32 + x] > 0x80) gold++;
  e.run(60); const still = card();
  e.tap('A'); runUntil(e, () => scr(e) === SS.RESULTS && litScr(e), 200); e.run(10);
  check(on && still && gold >= 20 && nm === 'ALEX' && scr(e) === SS.RESULTS && e.peek('scroll_y') === 0,
    `fin de match : « JEU SET ET MATCH » en or (${gold} cases), vainqueur « ${nm} », puis les résultats après A (écran ${scr(e)})`);
  check(quote === 'QUELLE DEMONSTRATION !' && q5 === 'Q', `(3.96) commentaire sous le vainqueur, 6-0 6-0 (3.98 : centré au pixel près, nom aussi) : « ${quote} »`);
  const sa = (i) => e.peek('sa', i);
  check(sa(0) === 0x53 && sa(1) === 0x55 && sa(2) === 0xC0 && sa(3) === 1 && sa(24) === 1 && e.peek('music_cur') === 20 && (e.peek('sp_new') & 2),
    `défis 17 à 24 : 6-0 6-0, set et match sans céder un jeu (bits ${sa(2)}), ALEX 1 match 1 victoire (${sa(3)}/${sa(24)}), fanfare (${e.peek('music_cur')})`);
  runUntil(e, () => scr(e) === SS.RESULTS && e.text(0, 26, 32).includes('SAUVEGARDE'), 600);
  const lit = (st) => runUntil(e, () => scr(e) === st && litScr(e), 200);
  e.tap('B'); lit(SS.MENU); e.tap('B'); lit(SS.TITLE);
  e.tap('UP'); e.tap('A'); lit(SS.PALMARES); e.run(5);
  e.tap('LEFT'); e.run(30);
  const p11 = e.peek('pal_page'), t11 = e.text(2, 5, 28).replace(/\0/g, ' ').trim(), most = e.text(2, 7, 28).replace(/\0/g, ' ').trim(), l11 = e.text(1, 9, 15).replace(/\0/g, ' ').trim();
  for (let k = 0; k < 10 && e.peek('pal_page') !== 10; k++) { e.tap('LEFT'); e.run(30); }   /* (3.98 : DÉFIS 2/3 après la 3, avant la 3/3) */
  const p10 = e.peek('pal_page'), t10 = e.text(2, 5, 28).replace(/\0/g, ' ').replace(/ +/g, ' ').trim(), ok7 = e.text(28, 13, 2), ok8 = e.text(28, 14, 2), no1 = e.text(29, 7, 1);
  for (let k = 0; k < 4; k++) { e.tap('LEFT'); e.run(30); } const p0 = e.peek('pal_page');   /* (3.98 : 3, 2, 1, puis 0) */
  check(p11 === 11 && t11.startsWith('JOUEURS : MATCHS') && most === 'LE PLUS JOUE : ALEX' && /^ALEX +1 100%$/.test(l11),
    `palmarès, page des joueurs (gauche depuis la 1re page) : « ${t11} », « ${most} », « ${l11} »`);
  check(p10 === 10 && t10 === 'DEFIS 2/3 REUSSIS : 2/8' && ok7 === 'OK' && ok8 === 'OK' && no1 === '-' && p0 === 0,
    `palmarès, défis 17 à 24 : « ${t10} », set ${ok7}, match ${ok8}, 10 victoires « ${no1} » ; la gauche revient à la 1re page par DÉFIS 1/3 (${p0})`);
}
}
secEnd();
if (sec('Version 3.96 : commentaire de fin, NOUVEAU au palmarès, meilleurs résultats, titre honorifique')) {
console.log('Version 3.96 : commentaire de fin, NOUVEAU au palmarès, meilleurs résultats, titre honorifique');
{
  // commentaire sous le vainqueur : 7-6 6-3, « AU BOUT DU JEU DECISIF ! »
  const e = boot(); toMenu(e); e.tap('START'); toMatch(e); e.run(60);
  e.poke('sc_sets', 2, 0); e.poke('sc_sets', 0, 1); e.poke('sc_hist', 7, 0); e.poke('sc_hist', 6, 1); e.poke('sc_hist', 6, 2); e.poke('sc_hist', 3, 3);
  e.poke('sc_winner', 0); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('ms_timer', 2);
  e.cerSkip = false;
  const card = () => String.fromCharCode(...Array.from({ length: 16 }, (_, i) => e.peek('deco_str', i))) === 'JEU SET ET MATCH' && e.peek('scroll_y') === 160 && litScr(e);
  runUntil(e, card, 3000); const quote = e.text(0, 9, 32).replace(/\0/g, ' ').trim();
  check(card() && quote === 'AU BOUT DU JEU DECISIF !', `commentaire de fin, 7-6 6-3 : « ${quote} »`);
}
{
  // 6-0 6-0 : défis 17 à 24 (page 10), NOUVEAU au titre et sur la page, effacé une fois la page vue ;
  // meilleur résultat (page 11) : F pour ALEX finaliste ; titre honorifique en page 10
  const e = boot(); toMenu(e); e.tap('START'); toMatch(e); e.run(60);
  e.poke('sc_sets', 2, 0); e.poke('sc_sets', 0, 1); e.poke('sc_hist', 6, 0); e.poke('sc_hist', 0, 1); e.poke('sc_hist', 6, 2); e.poke('sc_hist', 0, 3);
  e.poke('sc_winner', 0); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('ms_timer', 2);
  runUntil(e, () => scr(e) === SS.RESULTS && e.text(0, 26, 32).includes('SAUVEGARDE'), 4000);
  const fl = e.peek('bp', 23);
  check(e.peek('bp', 0) === 0x42 && e.peek('bp', 1) === 0x52 && (fl & 4) && (fl & 8),
    `drapeaux NOUVEAU après le match : défis 1-16 et 17-24 (${fl})`);
  e.poke('bp', 2, 2);   /* (ALEX finaliste en compétition) */
  const lit = (st) => runUntil(e, () => scr(e) === st && litScr(e), 300);
  const T = (x, y, n) => e.text(x, y, n).replace(/\0/g, ' ');
  e.tap('B'); lit(SS.MENU); e.tap('B'); lit(SS.TITLE); e.run(20);
  const tNew = T(18, 24, 9);
  e.tap('UP'); e.tap('A'); lit(SS.PALMARES); e.run(5);
  e.tap('LEFT'); e.run(30);
  const p11 = e.peek('pal_page'), l11 = T(2, 9, 15), leg = T(2, 21, 29).trim();
  for (let k = 0; k < 10 && e.peek('pal_page') !== 10; k++) { e.tap('LEFT'); e.run(30); }   /* (3.98 : par DÉFIS 3/3, sans voir la page 3) */
  const p10 = e.peek('pal_page'), n10 = T(23, 25, 9), tit = T(3, 17, 26).replace(/ +/g, ' ').trim();
  e.tap('RIGHT'); e.run(30); e.tap('LEFT'); e.run(30);
  const n10b = T(23, 25, 9).trim();
  check(tNew === 'NOUVEAU !' && p10 === 10 && n10 === 'NOUVEAU !' && n10b === '' && !(e.peek('bp', 23) & 4),
    `NOUVEAU ! au titre (« ${tNew} ») et en page 10 (« ${n10} »), disparu une fois la page vue (« ${n10b} »)`);
  check(p11 === 11 && /^ALEX +1 100%F$/.test(l11) && leg === 'V VAINQUEUR  F FINALE  D DEMI',
    `meilleur résultat en page 11 : « ${l11} », légende « ${leg} »`);
  check(tit === 'TITRE : DEBUTANT 5/32', `titre honorifique en page 10 (3.97 : sur 32, avec GAGNER SUR TERRE BATTUE) : « ${tit} »`);
  e.tap('B'); lit(SS.TITLE); e.run(20);
  check(T(18, 24, 9) === 'NOUVEAU !', `NOUVEAU ! reste au titre tant que la page 3 (défis 1 à 16) n'est pas vue`);
  // sauvegarde : gardée d'un allumage à l'autre ; celle d'une version précédente (sans la marque 3.96) effacée au 1er allumage
  const sram = e.nes.cpu.mem.slice(0x6000, 0x8000), sv = e.addr('sv_v') - 0x6000;
  const reb = (old) => { const h = new Emu(rom); for (let i = 0; i < 0x2000; i++) h.nes.cpu.mem[0x6000 + i] = sram[i]; if (old) { h.nes.cpu.mem[0x6000 + sv] = 0; h.nes.cpu.mem[0x6001 + sv] = 0; } h.run(40); h.tap('START', 1, 1, 0); h.run(4); h.tap('START', 1, 1, 0); h.run(40); runUntil(h, () => scr(h) === SS.TITLE, 300); return h; };
  const k = reb(false), w = reb(true);
  check(sram[sv] === 0x56 && sram[sv + 1] === 96 && k.peek('sa', 0) === 0x53 && k.peek('bp', 0) === 0x42,
    `sauvegarde gardée au redémarrage (défis ${k.peek('sa', 0)}, palmarès ${k.peek('bp', 0)})`);
  check(w.peek('sa', 0) === 0 && w.peek('bp', 0) === 0 && w.peek('sv_v', 0) === 0x56 && w.peek('sv_v', 1) === 96,
    `sauvegarde d'une version précédente effacée au premier allumage, marque 3.96 posée (${w.peek('sa', 0)}, ${w.peek('sv_v', 1)})`);
}
}
secEnd();
if (sec('Version 3.97 : préféré et bête noire, défis 3/3, parcours, jeux de tuiles nus')) {
console.log('Version 3.97 : préféré et bête noire, défis 3/3, parcours, jeux de tuiles nus');
{
  // un match gagné 6-0 6-0 sur terre battue : face-à-face, défi GAGNER SUR TERRE BATTUE
  const e = boot(); toMenu(e); e.tap('START'); toMatch(e); e.run(60);
  const surf = e.peek('cfg', 14), opp = e.peek('cfg', 7);
  e.poke('sc_sets', 2, 0); e.poke('sc_sets', 0, 1); e.poke('sc_hist', 6, 0); e.poke('sc_hist', 0, 1); e.poke('sc_hist', 6, 2); e.poke('sc_hist', 0, 3);
  e.poke('sc_winner', 0); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('ms_timer', 2);
  runUntil(e, () => scr(e) === SS.RESULTS && e.text(0, 26, 32).includes('SAUVEGARDE'), 4000);
  check(surf === 0 && e.peek('d3') === 1 && (e.peek('bp', 23) & 32) && (e.peek('sp_new') & 2),
    `défi GAGNER SUR TERRE BATTUE réussi (d3 ${e.peek('d3')}), NOUVEAU pour la page 12 (${e.peek('bp', 23)}), fanfare (${e.peek('sp_new')})`);
  const lit = (st) => runUntil(e, () => scr(e) === st && litScr(e), 300);
  const T = (x, y, n) => e.text(x, y, n).replace(/\0/g, ' ');
  e.tap('B'); lit(SS.MENU); e.tap('B'); lit(SS.TITLE); e.run(20);
  e.tap('UP'); e.tap('A'); lit(SS.PALMARES); e.run(5);
  const pg = (k) => { const r = []; for (let i = 0; i < 4; i++) { e.tap(k); e.run(25); r.push(e.peek('pal_page')); } return r.join(','); };
  for (let i = 0; i < 4; i++) { e.tap('RIGHT'); e.run(25); }
  const right = pg('RIGHT'), left = pg('LEFT');
  check(right === '12,4,6,7' && left === '6,4,12,10', `(3.98) les trois DÉFIS à la suite (3, 10, 12), puis la vitrine : droite ${right}, gauche ${left}`);
  e.tap('RIGHT'); e.run(25);
  const t12 = T(3, 5, 28).replace(/ +/g, ' ').trim(), r7 = T(3, 7, 28).replace(/ +/g, ' ').trim(), r14 = T(3, 14, 28).replace(/ +/g, ' ').trim(), tit = T(3, 17, 26).replace(/ +/g, ' ').trim();
  check(e.peek('pal_page') === 12 && t12 === 'DEFIS 3/3 REUSSIS : 1/8' && r7 === 'GAGNER SUR TERRE BATTUE OK' && r14 === 'TOP 10 MONDIAL -' && tit === 'TITRE : DEBUTANT 5/32' && !(e.peek('bp', 23) & 32),
    `page DÉFIS 3/3 : « ${t12} », « ${r7} », « ${r14} », « ${tit} », NOUVEAU baissé (${e.peek('bp', 23)})`);
  for (let i = 0; i < 4; i++) { e.tap('RIGHT'); e.run(25); }   /* (3.98 : 4, 6, 7, 8) */
  const p8 = e.peek('pal_page'), pref = T(2, 18, 28).replace(/ +/g, ' ').trim(), bete = T(2, 19, 28).replace(/ +/g, ' ').trim();
  check(p8 === 8 && /^PREFERE : [A-Z]+ \(1-0\)$/.test(pref) && bete === 'BETE NOIRE : -' && opp < 21,
    `ADVERSAIRES 2/2 : « ${pref} », « ${bete} »`);
}

{
  // parcours d'un tournoi perdu en finale, avec les scores des 3 matchs
  const e = boot(); startWith(e, { MODE: MODE.COMP, COMP: 0, FMT: 3 }); skipIntro(e);
  const H = [[6, 3, 4, 6, 7, 5], [6, 2, 7, 6, 0, 0], [3, 6, 6, 4, 5, 7]];
  let k = 0;
  while (scr(e) === SS.COMP && k < 3) {
    toMatch(e); if (app(e) !== AS.MATCH) break;
    const h = H[k], w = k < 2;
    e.poke('sc_sets', w ? 2 : 1, 0); e.poke('sc_sets', w ? (k === 0 ? 1 : 0) : 2, 1);
    for (let i = 0; i < 6; i++) e.poke('sc_hist', h[i], i);
    e.poke('sc_winner', w ? 0 : 1); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 2);
    runUntil(e, () => app(e) === AS.SCREENS, 60); e.run(20); runUntil(e, () => e.peek('ppu_mask') !== 0, 30);
    k++; e.tap('A'); e.run(40); skipIntro(e);
  }
  for (let j = 0; j < 8 && scr(e) !== SS.COMP_END; j++) { e.tap('A'); e.run(60); }
  runUntil(e, () => litScr(e), 100); e.run(30);
  const R = (y) => e.text(5, y, 26).replace(/\0/g, ' ').replace(/ +$/, '');
  const rows = [11, 12, 13, 14, 15].map(R);
  check(scr(e) === SS.COMP_END && rows[0] === 'PARCOURS :' && /^1\. +[A-Z]+ +V 6-3 4-6 7-5$/.test(rows[1]) && /^2\. +[A-Z]+ +V 6-2 7-6$/.test(rows[2]) && /^3\. +[A-Z]+ +D 3-6 6-4 5-7$/.test(rows[3]) && rows[4] === '',
    `parcours du tournoi perdu en finale : ${rows.slice(0, 4).map(r => '« ' + r.replace(/ +/g, ' ') + ' »').join(' ')}`);
  check(e.text(6, 26, 19) === 'A : RETOUR AU TITRE', `consigne en bas de l'écran de défaite`);
}
{
  // tournoi gagné : écran PARCOURS après le champion, A ramène au titre
  const r = playComp(0, {}, () => true), e = r.e;
  for (let j = 0; j < 12 && scr(e) !== SS.COMP_END; j++) { e.tap('A'); e.run(60); }
  runUntil(e, () => litScr(e), 100); e.run(30);
  e.tap('A'); runUntil(e, () => scr(e) === SS.CHAMP, 200); e.run(90); e.tap('A'); e.run(40);
  const R = (y) => e.text(5, y, 26).replace(/\0/g, ' ').replace(/ +/g, ' ').trim();
  const win = R(6), rows = [9, 10, 11, 12].map(R);
  check(scr(e) === SS.CHAMP && e.peek('pc_on') === 1 && win === 'VAINQUEUR !' && /^1\. [A-Z]+ V$/.test(rows[0]) && /^3\. [A-Z]+ V$/.test(rows[2]) && rows[3] === '',
    `écran PARCOURS du vainqueur : « ${win} », ${rows.slice(0, 3).map(x => '« ' + x + ' »').join(' ')}`);
  e.tap('A'); runUntil(e, () => scr(e) === SS.TITLE, 200);
  check(scr(e) === SS.TITLE && e.peek('pc_on') === 0, `A : retour au titre (écran ${scr(e)})`);
}
{
  // jeux de tuiles nus : les NUDE_CUT premières tuiles du jeu nu, la suite celle du jeu habillé
  const inc = fs.readFileSync(new URL('../src/assets_swap.inc', import.meta.url), 'utf8');
  const cut = (c) => +inc.match(new RegExp('NUDE_CUT_' + c + ' = (\\d+)'))[1];
  const e = boot(); toMenu(e); e.tap('START'); toMatch(e); allCpu(e);
  const R = fs.readFileSync(rom).subarray(16 + 13 * 0x4000);
  const g = (sym, n) => R.subarray(e.addr(sym) - 0x8000, e.addr(sym) - 0x8000 + n);
  const nt = 41, want = Buffer.concat([g('swap_nudeR', cut('R') * 16), g('swap_chrR', nt * 16).subarray(cut('R') * 16)]);
  const sbase = e.nes.rom.rom[3][e.addr('swap_base') - 0x8000];   /* (4.00 : $B5, une tuile permanente de moins avec la raquette corrigée ; avant $B6) */
  const o = 0x1000 + sbase * 16; let ok = 0, bad = 0;
  for (let k = 0; k < 3000 && ok < 50; k++) {
    e.poke('swap_nude', 1); e.run(2);
    if (e.peek('swap_on') !== 2 || e.peek('swap_want') !== 2) continue;
    const v = e.nes.ppu.vramMem; let same = true;
    for (let i = 0; i < nt * 16; i++) { const t = (o + i) >> 4; if (t !== 0x1ec && t !== 0x1ed && v[o + i] !== want[i]) { same = false; break; } }
    same ? ok++ : bad++;
  }
  check(cut('C') > 0 && cut('R') < nt && cut('F') < 32 && ok >= 20 && bad < ok,
    `jeux nus raccourcis (C ${cut('C')}, R ${cut('R')}, F ${cut('F')} tuiles) : jeu R nu reconstitué en mémoire vidéo (${ok} images conformes, ${bad} en cours de chargement)`);
}
}
if (sec('Version 3.99 : vue x 2 figée exacte')) {
console.log('Version 3.99 : vue x 2 figée exacte');
{
  // (3.99) vue x 2 figée (zoom_build, ralenti complet ou caméra impossible) :
  // chaque quart affiché est la tuile source du court agrandie deux fois,
  // pixel pour pixel (la lecture à vide du PPU avait disparu à la
  // compilation depuis la 3.90 : tout était décalé d'un octet, rayures,
  // jambes et lignes faussées). Zoom forcé en vue figée (hl_quick à 0).
  const e = boot(); startWith(e, { FMT: 3, REPLAY: 1, VIEW: 0 }); allCpu(e);
  const mem = e.nes.cpu.mem, vr = e.nes.ppu.vramMem, zb = e.addr('zb_nt');
  let snap = null, tot = 0, bad = 0, seen = 0;
  for (let f = 0; f < 60 * 60 * 20 && seen < 2; f++) {
    if (e.peek('hl_mode') === 2 && e.peek('hl_t') < 14) e.poke('hl_quick', 0);
    if (!(e.peek('hl_mode') === 2 && e.peek('hl_t') >= 15)) snap = Uint8Array.from(vr.slice(0, 0x1000));
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 3 ? 1 : 0);
    e.run(1);
    if (!(e.peek('hl_mode') === 2 && e.peek('hl_t') >= 15 && e.peek('hl_c') === 3 && !e.peek('hl_trk'))) continue;
    seen++;
    const pix = (m, b, t, x, y) => ((m[b + t * 16 + y] >> (7 - x)) & 1) | (((m[b + t * 16 + 8 + y] >> (7 - x)) & 1) << 1);
    for (let r = 0; r < 15; r++) for (let c = 0; c < 16; c++) {
      const s = mem[zb + r * 16 + c];
      for (let q = 0; q < 4; q++) {
        const t = vr[0x2000 + (2 * r + (q >> 1)) * 32 + 2 * c + (q & 1)];
        let ok = true;
        for (let y = 0; y < 8 && ok; y++) for (let x = 0; x < 8; x++)
          if (pix(snap, 0, s, (q & 1) * 4 + (x >> 1), (q >> 1) * 4 + (y >> 1)) !== pix(vr, 0x1000, t, x, y)) { ok = false; break; }
        tot++; if (!ok) bad++;
      }
    }
  }
  check(seen === 2 && tot === 1920 && bad === 0, `vue x 2 figée : ${tot} quarts sur ${seen} zooms, ${bad} différents de leur tuile source agrandie`);
}
}
if (sec('Version 3.99 : saison mondiale, parcours imposé')) {
console.log('Version 3.99 : saison mondiale, parcours imposé');
{
  // (3.99) saison mondiale : le tournoi de chaque étape est imposé (plus de
  // page CHOIX DU TOURNOI, qui proposait des tournois sur d'autres surfaces
  // ensuite corrigés), ni page du court : lieu (moquette en salle en
  // février, sinon le stade) et météo (de jour) imposés aussi
  const T = [0, 0, 1, 0, 0, 0, 2, 0], S = [2, 3, 2, 0, 0, 1, 2, 2];
  const got = [];
  for (let st = 0; st < 8; st++) {
    const e = boot(); toMenu(e);
    e.poke('sw_car', 0x43, 0); e.poke('sw_car', st << 1, 8);
    let c = 0x3B; for (let i = 0; i < 11; i++) c = (((c << 1) | (c >> 7)) & 255) ^ e.peek('sw_car', i); e.poke('sw_car', c, 11);
    setOpts(e, { MODE: MODE.COMP, CAREER: 1, SURF: 4, ENV: 6, COND: 2 }); e.tap('B'); e.run(30); toMenu(e); e.run(10);
    e.pickSkip = false; e.customSkip = false; e.run(1); e.poke('pk_off', 0);
    e.tap('START'); e.run(60);
    let ev = 0, pages = 0;
    for (let k = 0; k < 10 && app(e) === AS.SCREENS && scr(e) !== SS.COMP; k++) {
      if (scr(e) === SS.PICK) { pages++; if (e.text(0, 2, 32).includes('TOURNOI')) ev++; e.tap('A'); }
      else { e.tap('DOWN'); e.run(10); e.tap('A'); }
      e.run(60);
    }
    got.push(`${st}:${ev}/${pages}/${e.peek('c_type')}/${e.peek('c_surf')}/${e.peek('c_env')}/${e.peek('c_cond')}`);
    if (!(scr(e) === SS.COMP && ev === 0 && pages === 0 && e.peek('c_type') === T[st] && e.peek('c_surf') === S[st] && e.peek('c_env') === (st === 1 ? 2 : 0) && e.peek('c_cond') === 0)) { check(false, `saison mondiale, étape ${st + 1} : ${got[st]}`); break; }
  }
  check(got.length === 8 && got.every(g => g.split(':')[1].startsWith('0/0/')), `saison mondiale : 8 étapes, tournoi, surface, lieu et météo imposés, aucune page de choix : ${got.join(' ')}`);
}
}
if (sec('Version 4.00 : manette du joueur 2 dans les menus')) {
console.log('Version 4.00 : manette du joueur 2 dans les menus');
{
  // compétition à deux humains : au tour du joueur 2, l'étape n'écoute que
  // la manette 2 (la 1 ne fait rien) ; au tour du joueur 1, que la manette 1
  const e = boot(); startWith(e, { MODE: MODE.COMP, COMP: 0, TYPE: 0, CPART: 1, P1: 0, P2: 5, FMT: 1 });
  skipIntro(e);
  const at = scr(e), nh = e.peek('c_nh');
  e.rawPads = true;
  e.poke('c_me', 1); e.run(2);
  e.tap('A', 1); e.run(30);
  const p1ign = scr(e) === SS.COMP;
  e.tap('A', 2); e.run(30);
  const p2ok = scr(e) !== SS.COMP;
  e.rawPads = false;
  const e2 = boot(); startWith(e2, { MODE: MODE.COMP, COMP: 0, TYPE: 0, CPART: 1, P1: 0, P2: 5, FMT: 1 });
  skipIntro(e2); e2.rawPads = true;
  e2.tap('A', 2); e2.run(30);
  const q2ign = scr(e2) === SS.COMP;
  e2.tap('A', 1); e2.run(30);
  const q1ok = scr(e2) !== SS.COMP;
  check(at === SS.COMP && nh === 2 && p1ign && p2ok && q2ign && q1ok, `compétition à deux : l'étape n'écoute que la manette du joueur dont c'est le tour (tour du 2 : manette 1 ${p1ign ? 'ignorée' : 'ACTIVE'}, manette 2 ${p2ok ? 'ok' : 'SANS EFFET'} ; tour du 1 : manette 2 ${q2ign ? 'ignorée' : 'ACTIVE'}, manette 1 ${q1ok ? 'ok' : 'SANS EFFET'})`);
  // à deux en équipe (partenaire humain) : sa page se règle à la manette 2
  const f = boot(); toMenu(f); setOpts(f, { MODE: MODE.TEAM, CPART: 1 });
  const found = toPick(f, 'PARTENAIRE');
  f.rawPads = true;
  const v0 = f.peek('opt_val', O.P2);
  f.tap('RIGHT', 1); f.run(20);
  const v1 = f.peek('opt_val', O.P2);
  f.tap('RIGHT', 2); f.run(20);
  const v2 = f.peek('opt_val', O.P2);
  check(found && v1 === v0 && v2 !== v1, `à deux en équipe : la page du partenaire se règle à la manette 2 seule (${found ? 'page trouvée' : 'PAGE ABSENTE'}, manette 1 ${v1 === v0 ? 'ignorée' : 'ACTIVE'}, manette 2 ${v2 !== v1 ? 'ok' : 'SANS EFFET'})`);
}
}
if (sec('Version 4.00 : martèlement, délai d’agression, pause par manette')) {
console.log('Version 4.00 : martèlement, délai d’agression, pause par manette');
{
  // après le point (l'ordinateur joue l'échange, puis la manette 1 reprend
  // le joueur 1) : face à face au filet, un coup de raquette dans le premier
  // tiers de seconde ne compte pas (ms_timer > 60), ensuite il disqualifie
  const toDead = (e) => { allCpu(e); runUntil(e, () => e.peek('ms') === 3, 20000); e.nes.cpu.mem[e.addr('cfg') + CFG.CTRL] = 0; };
  const place = (e) => { const s = (n, i, v) => { e.poke(n, v & 255, 2 * i); e.poke(n, v >> 8, 2 * i + 1); }; s('plx', 0, 128 << 6); s('plx', 1, 130 << 6); s('ply', 0, 142 << 6); s('ply', 1, 122 << 6); };
  const hit = (tm) => {
    const e = boot(); startWith(e, { MODE: MODE.P1, FMT: 3 }); toDead(e);
    place(e); e.poke('ms_timer', tm); e.run(1); place(e);
    e.down('A'); e.run(1); place(e); e.run(2); e.up('A'); e.run(5);
    return e.peek('sc_over');
  };
  const early = hit(75), late = hit(50);
  check(early === 0 && late === 2, `coup de raquette au filet : ignoré juste après le point (sc_over ${early}), disqualification ensuite (${late})`);
  // (4.00) coup armé avant (bouton enfoncé à 75), relâché après le délai (à 50) :
  // seul un appui complet fait après le délai compte, pas ce relâché
  const held = (() => {
    const e = boot(); startWith(e, { MODE: MODE.P1, FMT: 3 }); toDead(e);
    place(e); e.poke('ms_timer', 75); e.down('A'); e.run(1);
    for (let k = 0; k < 30; k++) { place(e); e.run(1); }
    e.up('A'); for (let k = 0; k < 6; k++) { place(e); e.run(1); }
    return e.peek('sc_over') + (e.peek('ms_timer') < 60 ? 0 : 10);
  })();
  check(held === 0, `coup armé avant la fin du délai et relâché après : pas d'agression (sc_over ${held})`);
  // martèlement : 8 appuis à 6 trames d'écart déclenchent la scène d'abus de
  // raquette ; 8 appuis à 32 trames d'écart, rien
  const mash = (gap) => {
    const e = boot(); startWith(e, { MODE: MODE.P1, FMT: 3 }); toDead(e);
    let ang = 0; for (let k = 0; k < 8 && !ang; k++) { e.poke('ms_timer', 79); e.tap('A', 1, 2, gap); if (e.peek('ang_t')) ang = 1; }
    return ang ? e.peek('ang_p') + 1 : 0;
  };
  const fast = mash(4), slow = mash(30);
  // (4.00) sans les ralentis, le bandeau du score est annoncé dès la fin du
  // point : les appuis comptent tant qu'il n'est pas à l'écran
  const noRp = (() => {
    const e = boot(); e.bandSkip = false; startWith(e, { MODE: MODE.P1, FMT: 3, REPLAY: 0 }); e.run(60);
    const c = e.addr('cfg'), save = [...e.nes.cpu.mem.slice(c, c + 40)]; let sc = 0;
    for (let pt = 0; pt < 4; pt++) {
      allCpu(e); runUntil(e, () => e.peek('ms') === 3, 40000);
      for (let i = 0; i < 40; i++) e.nes.cpu.mem[c + i] = save[i];
      let ang = 0; for (let k = 0; k < 10 && !ang && e.peek('ms') === 3; k++) { e.tap('A', 1, 3, 5); if (e.peek('ang_t')) ang = 1; }
      sc += ang;
      for (let q = 0; q < 3000 && e.peek('ms') !== 0; q++) e.run(1);
      for (let q = 0; q < 600 && (e.peek('band_vis') || e.peek('band_hold')); q++) e.tap('A', 1, 2, 4);
    }
    return sc;
  })();
  // (4.00) escalade : avertissement, point, point, jeu, disqualification (pen.c)
  {
    const e = boot(); startWith(e, { MODE: MODE.P1, FMT: 3, REPLAY: 0 }); e.run(60);
    const c = e.addr('cfg'), save = [...e.nes.cpu.mem.slice(c, c + 40)], msgs = [];
    let games = -1;
    for (let n = 0; n < 6 && !e.peek('sc_over'); n++) {
      if (e.peek('ms') !== 3) { allCpu(e); runUntil(e, () => e.peek('ms') === 3, 40000); }
      for (let i = 0; i < 40; i++) e.nes.cpu.mem[c + i] = save[i];
      let ang = 0; for (let k = 0; k < 10 && !ang && e.peek('ms') === 3; k++) { e.tap('A', 1, 3, 5); if (e.peek('ang_t')) ang = 1; }
      let m = '';
      for (let q = 0; q < 400 && e.peek('ms') === 3; q++) { e.run(1); const t = e.text(9, 2, 14).replace(/\0/g, ' ').trim() + '/' + e.text(9, 3, 14).replace(/\0/g, ' ').trim(); if (/PEN|AVERT|DISQ/.test(t)) m = t; }
      msgs.push(m);
      if (n === 3) { let g0 = e.peek('sc_games', 1); for (let q = 0; q < 3000 && e.peek('pen_pend'); q++) { allCpu(e); g0 = e.peek('sc_games', 1); e.run(1); } for (let q = 0; q < 200 && e.peek('ms') === 3; q++) e.run(1); games = e.peek('sc_games', 1) - g0; continue; }   /* (4.02g) jeux comptés depuis la dernière trame avant la pénalité : un jeu gagné à l'échange juste avant ne compte pas */
      for (let q = 0; q < 3000 && e.peek('ms') !== 3 && e.peek('ms') !== 4 && !(e.peek('ms') === 0 && !e.peek('pen_pend')); q++) { allCpu(e); e.run(1); }
    }
    { /* (4.02g) point de pénalité à 40/40 : avantage, pas le jeu ; puis à l'avantage du fautif : retour à égalité */
      const pe = (p0, p1, f) => {
        const e2 = boot(); startWith(e2, { MODE: MODE.P1, FMT: 3, REPLAY: 0 }); allCpu(e2);
        runUntil(e2, () => e2.peek('ms') === 1, 40000);
        e2.poke('sc_points', p0, 0); e2.poke('sc_points', p1, 1); e2.poke('sc_tiebreak', 0); const g = [e2.peek('sc_games', 0), e2.peek('sc_games', 1)];
        e2.poke('pen_pend', f);
        runUntil(e2, () => !e2.peek('pen_pend') && e2.peek('ms') <= 1 && (e2.peek('sc_points', 0) !== p0 || e2.peek('sc_points', 1) !== p1 || e2.peek('sc_games', 0) !== g[0] || e2.peek('sc_games', 1) !== g[1]), 4000, () => allCpu(e2));
        return `${e2.peek('sc_points', 0)}/${e2.peek('sc_points', 1)} jeux +${e2.peek('sc_games', 0) - g[0]}/+${e2.peek('sc_games', 1) - g[1]}`;
      };
      const d = pe(3, 3, 2), a = pe(3, 4, 1), v = pe(3, 4, 2), j = pe(3, 3, 2 | 4);
      check(d === '3/4 jeux +0/+0' && a === '3/3 jeux +0/+0' && v === '0/0 jeux +0/+1' && j === '0/0 jeux +0/+1',
        `pénalité à 40/40 : un point donne l'avantage, pas le jeu (${d}) ; à l'avantage du fautif, retour à égalité (${a}) ; à l'avantage de l'adversaire, le jeu (${v}) ; un jeu de pénalité donne le jeu (${j})`);
    }
    const want = ['AVERTISSEMENT./RAQUETTE JETEE', 'PENALITE/UN POINT', 'PENALITE/UN POINT', 'PENALITE/UN JEU', 'DISQUALIFIE./RAQUETTE JETEE'];
    check(msgs.join('|') === want.join('|') && games === 1 && e.peek('sc_over') === 3 && e.peek('sc_winner') === 1,
      `abus de raquette répétés : ${msgs.join(', ')} ; jeu de pénalité (${games} jeu), disqualification (sc_over ${e.peek('sc_over')}, vainqueur ${e.peek('sc_winner')})`);
  }  {
    // (4.00) commentaire de fin de match après une disqualification : tiré au hasard, centré (dqquote.s)
    const Q = { 3: ['CARTON ROUGE AU FAUTIF !', 'LES NERFS ONT CRAQUE !', 'VICTOIRE SUR LE TAPIS VERT !', "TROP D'ECARTS DE TENUE !"],
      2: ['UN SCANDALE SANS PRECEDENT !', 'LE FAIR-PLAY A PERDU !', 'HONTE SUR LE COURT !'] };
    const got = [];
    for (const ov of [3, 2]) {
      const e = boot(); startWith(e, { MODE: MODE.P1, FMT: 3, REPLAY: 0 }); allCpu(e);
      if (ov === 3) { e.run(200); e.poke('sc_winner', 1); e.poke('sc_over', 3); e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 2); }
      else {   /* (la vraie agression au filet : la scène de dq.s) */
        runUntil(e, () => e.peek('ms') === 3, 20000); e.nes.cpu.mem[e.addr('cfg') + CFG.CTRL] = 0;
        const place = () => { const s = (n, i, v) => { e.poke(n, v & 255, 2 * i); e.poke(n, v >> 8, 2 * i + 1); }; s('plx', 0, 128 << 6); s('plx', 1, 130 << 6); s('ply', 0, 142 << 6); s('ply', 1, 122 << 6); };
        place(); e.poke('ms_timer', 50); e.run(1); place(); e.down('A'); e.run(1); place(); e.run(2); e.up('A'); e.run(5);
      }
      e.cerSkip = false;
      let r = '';
      for (let f = 0; f < 6000 && !/!/.test(r); f++) { e.run(1); r = e.text(0, 9, 32).replace(/\0/g, ' '); }
      const t = r.trim(), l = r.length - r.trimStart().length;
      got.push(`${ov}:${t}:${Q[ov].includes(t) && l === (32 - t.length) / 2 ? 'ok' : 'NON'}`);
    }
    check(got.every((g) => g.endsWith(':ok')), `commentaire de disqualification (abus, agression) : ${got.join(' ; ')}`);
  }

  check(noRp >= 3, `martèlement sans les ralentis : scène d'abus de raquette avant la montée du bandeau (${noRp} points sur 4)`);
  check(fast === 1 && slow === 0, `martèlement des boutons après le point : abus de raquette du joueur 1 (${fast ? 'scène' : 'RIEN'}) ; appuis espacés : rien (${slow ? 'SCÈNE' : 'rien'})`);
  // pause à 2 joueurs : seule la manette qui l'a mise la règle et la lève
  const f = boot(); startWith(f, { MODE: MODE.P2, FMT: 3 }); f.run(30);
  f.tap('START', 1); const p1 = f.peek('paused'), c0 = f.peek('pause_cur');
  f.tap('DOWN', 2); const c1 = f.peek('pause_cur'); f.tap('START', 2); f.run(5); const still = f.peek('paused');
  f.tap('START', 1); f.run(5); const off = f.peek('paused');
  f.tap('START', 2); const p2 = f.peek('paused'); f.tap('START', 1); f.run(5); const still2 = f.peek('paused');
  check(p1 && c1 === c0 && still && !off && p2 && still2, `pause : mise par la manette 1, la manette 2 n'y fait rien (curseur ${c0}→${c1}, ${still ? 'toujours en pause' : 'LEVÉE'}), la 1 la lève (${off}) ; mise par la 2, la 1 ne la lève pas (${still2 ? 'ok' : 'LEVÉE'})`);
}
}
if (sec('Version 4.00 : endurance, compétitions et saison enchaînées')) {
console.log('Version 4.00 : endurance, compétitions et saison enchaînées');
{
  // une seule console : tournoi gagné, poules perdues, championnat gagné,
  // Grand Ratinot gagné, MW Rat Tour arrêté au 4e match, puis 9 étapes de
  // la saison mondiale (une année entière et la 1re de la suivante) ;
  // chaque fois retour au titre, palmarès cohérent ; puis rallumage : les
  // blocs sauvegardés ($7800-$7A9C, $7AB6-$7AFF, $7F80-$7FFF) sont intacts
  const e = boot();
  const comp = (opts, wins) => {
    toMenu(e); setOpts(e, Object.assign({ MODE: MODE.COMP, FMT: 3 }, opts)); e.tap('START');
    for (let n = 0; n < 90 && app(e) === AS.SCREENS && scr(e) === SS.MENU; n++) e.run(1);
    passCustom(e); if (app(e) === AS.SCREENS && scr(e) === 11) runUntil(e, () => scr(e) !== 11, 120); e.run(10);
    skipIntro(e);
    let m = 0;
    while (scr(e) === SS.COMP && m < 24) {
      toMatch(e); if (app(e) !== AS.MATCH) break;
      e.poke('sc_winner', wins(m) ? 0 : 1); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 2);
      runUntil(e, () => app(e) === AS.SCREENS, 60); e.run(20); runUntil(e, () => e.peek('ppu_mask') !== 0, 30);
      m++; e.tap('A'); e.run(40); skipIntro(e);
    }
    for (let k = 0; k < 5 && scr(e) !== SS.COMP_END && scr(e) !== SS.PODW; k++) { e.tap('A'); e.run(60); }
    const rank = e.peek('c_rank');
    skipWide(e, 40);
    for (let k = 0; k < 40 && !(scr(e) === SS.TITLE && e.peek('ppu_mask') !== 0); k++) { e.tap('A'); runUntil(e, () => scr(e) === SS.TITLE && e.peek('ppu_mask') !== 0, 300); }
    return { m, rank, title: scr(e) === SS.TITLE };
  };
  const plan = [[{ COMP: 0 }, () => true, 3, 1], [{ COMP: 1 }, () => false, 3, 5], [{ COMP: 2 }, () => true, 5, 1], [{ COMP: 5 }, () => true, 16, 1], [{ COMP: 6 }, (m) => m < 3, 10, 0]];   /* (MW Rat Tour arrêté : place selon le tirage des tableaux, c_seed = rand8 ^ frame_cnt ; 0 = pas 1er) */
  let played = 0, comps = 0, bad = [];
  for (const [o, w, nm, rk] of plan) {
    const r = comp(o, w); played += r.m; comps++;
    if (r.m !== nm || (rk ? r.rank !== rk : r.rank < 2) || !r.title || e.peek16('sv', 4) !== played || e.peek('sv', 29) !== comps) bad.push(`type ${o.COMP} : ${r.m} matchs, rang ${r.rank}, titre ${r.title}, palmarès ${e.peek16('sv', 4)}/${e.peek('sv', 29)}`);
  }
  const steps = [];
  for (let st = 0; st < 9; st++) {
    const r = comp({ COMP: 0, CAREER: 1 }, (m) => (m + st) % 4 !== 3); played += r.m; comps++;
    steps.push(e.peek('sw_car', 8));
    if (!r.m || !r.title || e.peek16('sv', 4) !== played || e.peek('sv', 29) !== comps) bad.push(`étape ${st + 1} : ${r.m} matchs, titre ${r.title}, palmarès ${e.peek16('sv', 4)}/${e.peek('sv', 29)}`);
  }
  const stepOk = steps.every((v, i) => ((v >> 1) & 7) === ((i + 1) & 7)) && (steps[6] >> 4) === 0 && (steps[7] >> 4) === 1;
  check(!bad.length && stepOk, `14 compétitions enchaînées (${played} matchs) : retour au titre et palmarès justes chaque fois, saison : 8 étapes puis l'année suivante (${steps.join(',')})${bad.length ? ' — ' + bad.join(' ; ') : ''}`);
  const before = e.nes.cpu.mem.slice(0x6000, 0x8000);
  const f = new Emu(rom); for (let i = 0; i < 0x2000; i++) f.nes.cpu.mem[0x6000 + i] = before[i];
  f.run(40); f.tap('START', 1, 1, 0); f.run(4); f.tap('START', 1, 1, 0); f.run(40);
  runUntil(f, () => scr(f) === SS.TITLE, 300); f.run(30); toMenu(f); f.run(20);
  const diff = [];
  for (const [a0, a1] of [[0x7800, 0x7A9D], [0x7AB6, 0x7B00], [0x7F80, 0x8000]]) for (let a = a0; a < a1; a++) if (before[a - 0x6000] !== f.nes.cpu.mem[a]) diff.push('$' + a.toString(16));
  check(!diff.length && f.peek16('sv', 4) === played, `rallumage après l'endurance : sauvegarde intacte, ${f.peek16('sv', 4)} matchs au palmarès${diff.length ? ' — octets changés : ' + diff.slice(0, 8).join(' ') : ''} (avant la 4.00, le démarrage écrivait en $7FFF : cheveux du profil du joueur 2)`);
}
}
if (sec('Version 4.00 : enchaînement rapide')) {
console.log('Version 4.00 : enchaînement rapide');
{
  // option ENCHAÎNEMENT (page des options) : RAPIDE passe l'entrée des
  // joueurs, le tirage et la fin du match (bit 6 de sw_view[1], gardé par la
  // sauvegarde sans changer sa place) ; les changements de côté restent
  const e = boot(); toMenu(e); openOpts(e);
  const r = rowOf(e, 35);
  let txt = ''; for (let y = 2; y < 28; y++) txt += e.text(0, y, 32) + '|';
  e.poke('cursor', r); e.run(2); e.tap('RIGHT'); e.run(10);
  let txt2 = ''; for (let y = 2; y < 28; y++) txt2 += e.text(0, y, 32) + '|';
  const v = e.peek('sw_view', 1);
  check(r >= 0 && /ENCHA.NEMENT/.test(txt) && /NORMAL/.test(txt) && /RAPIDE/.test(txt2) && (v & 64) && e.peek('sw_view', 2) === (0x5A ^ v), `ligne ENCHAÎNEMENT aux options, NORMAL puis RAPIDE à droite (ligne ${r}, valeur ${v})`);
  // effet : le match commence directement au service, l'option survit à la sauvegarde
  const run = (fast) => {
    const f = boot(); f.cerSkip = false; f.cerAddr = undefined; toMenu(f);
    if (fast) { f.poke('sw_view', 0x56, 0); f.poke('sw_view', 0x40, 1); f.poke('sw_view', 0x5A ^ 0x40, 2); }
    startWith(f, { MODE: MODE.P1, FMT: 3 });
    let seen = 0; for (let i = 0; i < 120; i++) { if (f.peek('cer') >= 1 && f.peek('cer') <= 3) seen++; f.run(1); }
    return { seen, v: f.peek('sw_view', 1), c: f.peek('sw_view', 2) };
  };
  const a = run(0), b = run(1);
  check(a.seen > 0 && b.seen === 0 && (b.v & 64) && b.c === (0x5A ^ b.v), `RAPIDE : entrée et tirage passés (normal : ${a.seen} trames de séquence, rapide : ${b.seen}), option gardée après la sauvegarde du lancement`);
}
}
if (sec('Version 4.00 : saison mondiale, tournois des étapes')) {
console.log('Version 4.00 : saison mondiale, tournois des étapes');
{
  // (4.00) chaque étape a son tournoi : aide du menu, image et musique (les
  // cinq qui en ont une), titre des pages, nom sur le tableau, l'affiche et le
  // podium ; au tableau, le rang de l'adversaire est son rang vivant de la
  // saison (comme sur l'affiche ; le rang n'était jamais écrit : appel de
  // banque dans les arguments d'un autre)
  const NM = ["OPEN D'AUGUSTRALIE", 'OPEN DE DEBORCY', 'MIAMARTIN MASTERS', 'OPEN DE MONTE-RATLO', 'DEBOGARROS', 'MARTINBLEDON', 'RATINATI MASTERS', 'US OPAUL'];
  const CAT = ['CHELEM', 'OPEN', 'MASTERS', 'OPEN', 'CHELEM', 'CHELEM', 'MASTERS', 'CHELEM'], EV = [0, 6, -1, -1, 1, 2, -1, 3];
  const row = (e, y) => e.text(0, y, 32).replace(/\0/g, ' ').trim();
  const stage = (st) => {
    const e = boot(); e.poke('nude_unlocked', 1);
    e.poke('sw_car', 0x43, 0); e.poke('sw_car', 1 | (st << 1), 8); e.poke('sw_car', 3000 & 255, 1); e.poke('sw_car', 3000 >> 8, 2);
    let c = 0x3B; for (let i = 0; i < 11; i++) c = (((c << 1) | (c >> 7)) & 255) ^ e.peek('sw_car', i); e.poke('sw_car', c, 11);
    toMenu(e); setOpts(e, { MODE: MODE.COMP, COMP: 0, FMT: 3, CAREER: 1 }); e.tap('B'); e.run(30); toMenu(e); e.run(10);
    e.poke('cursor', rowOf(e, 11)); e.run(20);
    return e;
  };
  const help = [];
  for (let st = 0; st < 8; st++) { const e = stage(st); help.push([24, 25, 26, 27].map(y => row(e, y))); }
  check(help.every((h, st) => h[0] === NM[st] && h[3].startsWith(CAT[st] + ' : POINTS X ')) && help[1][1] === 'FEVRIER, MOQUETTE EN SALLE' && help[6][2] === '6 JOUEURS, TOUS CONTRE TOUS',
    `aide du menu, étape par étape : ${help.map(h => h[0] + ' / ' + h[1]).join(' ; ')}`);
  for (const st of [0, 1, 2]) {
    const e = stage(st);
    e.tap('START'); for (let n = 0; n < 90 && app(e) === AS.SCREENS && scr(e) === SS.MENU; n++) e.run(1);
    passCustom(e); e.run(30);
    const img = scr(e) === 10 ? { name: row(e, 4), head: row(e, 2), sub: row(e, 23), mus: e.peek('music_cur') } : null;
    if (img) { e.tap('A'); runUntil(e, () => scr(e) !== 10, 200); e.run(30); }
    const tab = { title: row(e, 5), round: row(e, 6) };
    e.tap('A'); runUntil(e, () => scr(e) === SS.PRESENT, 120); e.run(40);
    const vs = { l2: row(e, 2), l3: row(e, 3), mus: e.peek('music_cur') };
    // 2e match : le rang de l'adversaire, page du prochain match, puis l'affiche
    e.tap('A'); runUntil(e, () => app(e) === AS.MATCH, 200);
    e.poke('sc_winner', 0); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 2);
    runUntil(e, () => app(e) === AS.SCREENS, 60); e.run(20); runUntil(e, () => e.peek('ppu_mask') !== 0, 30);
    e.tap('A'); e.run(40); skipIntro(e); e.run(20);
    tab.opp = e.text(16, 13, 16).replace(/\0/g, ' ').trim();
    e.tap('A'); runUntil(e, () => scr(e) === SS.PRESENT, 120); e.run(40);
    vs.all = [...Array(30).keys()].map(y => row(e, y)).join('|');
    const okImg = EV[st] < 0 ? img === null : img && img.name === NM[st] && img.head === 'SAISON MONDIALE' && img.mus === 11 + (EV[st] === 6 ? 6 : EV[st]);
    const okMus = EV[st] < 0 ? vs.mus === 1 : vs.mus === 11 + (EV[st] === 6 ? 6 : EV[st]);
    check(okImg && okMus && tab.title === NM[st] && vs.l2 === NM[st] && /^\d+E(R)? MONDIAL$/.test(tab.opp) && vs.all.includes(tab.opp),
      `étape ${st + 1} : image ${img ? '« ' + img.name + ' », « ' + img.sub + ' »' : 'aucune'}, tableau « ${tab.title} / ${tab.round} », adversaire ${tab.opp} (aussi sur l'affiche), musique ${vs.mus}`);
  }
  {
    // tournoi ordinaire : le rang fictif de l'adversaire (selon le niveau) est enfin écrit
    const e = boot(); startWith(e, { MODE: MODE.COMP, COMP: 0, FMT: 3, CAREER: 0 }); skipIntro(e);
    toMatch(e);
    e.poke('sc_winner', 0); e.poke('sc_over', 1); e.poke('ms', 4); e.poke('hl_fin', 1); e.poke('ms_timer', 2);
    runUntil(e, () => app(e) === AS.SCREENS, 60); e.run(20); runUntil(e, () => e.peek('ppu_mask') !== 0, 30);
    e.tap('A'); e.run(40); skipIntro(e); e.run(20);
    const o = e.text(16, 13, 16).replace(/\0/g, ' ').trim();
    check(scr(e) === SS.COMP && /^\d+E(R)? MONDIAL$/.test(o), `tournoi : « ADVERSAIRE : ${o} » (avant : le nom du tour)`);
  }
  {
    // palmarès, page 14 : le CALENDRIER (saison 9, avril ; janvier 1er, février 2e, mars 4e)
    const e = boot();
    [0x43, 0xF8, 0x11, 2, 1, 13, 0x40, 0x86, 0x86, 0x23, 2].forEach((v, i) => e.poke('sw_car', v, i));
    let c = 0x3B; for (let i = 0; i < 11; i++) c = (((c << 1) | (c >> 7)) & 255) ^ e.peek('sw_car', i); e.poke('sw_car', c, 11);
    skipIntro(e); runUntil(e, () => scr(e) === SS.TITLE, 600); e.run(60);
    const H = [[2 | 0x08 | (2 << 4), 4], [0x08 | (1 << 4), 2], [0x08, 1], [0x08 | 0x80, 3]];   /* (la dernière : janvier d'une autre année) */
    e.poke('sv', H.length, 41);
    H.forEach((h, i) => { e.poke('sv', h[0], 42 + i * 4); e.poke('sv', h[1], 43 + i * 4); e.poke('sv', 1, 44 + i * 4); e.poke('sv', 2, 45 + i * 4); });
    let s = 0x6B; for (let i = 0; i < 80; i++) s = (((s << 1) | (s >> 7)) & 255) ^ e.peek('sv', i); e.poke('sv', s, 80);
    e.tap('UP'); e.run(10); e.tap('A'); runUntil(e, () => scr(e) === SS.PALMARES, 120); e.run(30);
    e.tap('LEFT'); e.run(40); e.tap('LEFT'); e.run(40);
    const t = (y) => e.text(0, y, 32).replace(/\0/g, ' ').replace(/ +/g, ' ').trim();
    const L = [5, 7, 8, 10, 12, 13, 14, 15, 22, 23].map(t);
    check(e.peek('pal_page') === 14 && L[0] === 'CALENDRIER : SAISON 9' && L[1] === 'JANV CHELEM DUR' && L[2] === "OPEN D'AUGUSTRALIE 1ER" && L[3] === 'OPEN DE DEBORCY 2E'
      && L[4] === 'MIAMARTIN MASTERS 4E' && L[5] === '> AVRIL OPEN TERRE' && L[6] === 'OPEN DE MONTE-RATLO' && L[7] === 'MAI CHELEM TERRE' && L[8] === 'US OPAUL' && L[9] === '3 ETAPES, 1 TITRE, 1 FINALE',
      `palmarès, CALENDRIER (page ${e.peek('pal_page')}) : ${L.map(x => '« ' + x + ' »').join(', ')}`);
    e.tap('LEFT'); e.run(40); const l = e.peek('pal_page'); e.tap('RIGHT'); e.run(40); e.tap('RIGHT'); e.run(40);
    check(l === 9 && e.peek('pal_page') === 11, `calendrier entre le CLASSEMENT MONDIAL (${l}) et les PERSONNAGES (${e.peek('pal_page')})`);
  }
  {
    const { e } = playComp(0, { CAREER: 1 }, () => true);
    const t = [...Array(30).keys()].map(y => row(e, y)).join('|');
    check(t.includes("OPEN D'AUGUSTRALIE") && !t.includes('ROYAL MARTINOT TOURNOI'), `podium de la 1re étape : le nom du tournoi (« ${row(e, 4)} »)`);
    { const m = [4, 5, 6, 7, 8].map(y => e.text(0, y, 32).replace(/\0/g, ' ')).find(x => x.includes('MONDIAL')) || '', l = m.length - m.trimStart().length, r = m.length - m.trimEnd().length;
      check(/MONDIAL : \+\d+ PTS, \d+E/.test(m) && Math.abs(l - r) <= 1, `podium : « ${m.trim()} » centrée (${l} / ${r})`); }
    let s = 0x6B; for (let i = 0; i < 80; i++) s = (((s << 1) | (s >> 7)) & 255) ^ e.peek('sv', i);
    check(e.peek('sv', 42) === 0x08 && e.peek('sv', 41) >= 1 && e.peek('sv', 80) === s && e.peek('sv', 0) === 0x50,
      `historique : 1re étape marquée (${e.peek('sv', 42).toString(16)}), somme du palmarès valide (${e.peek('sv', 80)} / ${s})`);
  }
}
}
if (sec('Version 4.00 : service à la cuillère')) {
console.log('Version 4.00 : service à la cuillère');
{
  // (4.00) A + B au lancer : service à la cuillère (balle amortie, sans
  // annonce) ; A seul : service normal
  const toss = (both) => {
    const e = boot(); startWith(e, { MODE: MODE.P2, FMT: 0, REPLAY: 0 });
    let f = 0;
    runUntil(e, () => e.peek('ms') === 0 && !e.peek('band_hold') && !e.peek('cer'), 3000, () => { if (e.peek('band_hold') && e.peek('band_vis') && (++f % 4) === 0) e.tap('A', 1, 1, 0); });
    const pd = (e.peek('sc_server') & 1) + 1;
    e.run(20); e.tap('A', pd, 1, 0);
    runUntil(e, () => e.peek('ms') === 1, 120);
    e.run(2);
    if (both) { e.down('A', pd); e.down('B', pd); e.run(3); e.up('A', pd); e.up('B', pd); }
    else runUntil(e, () => e.peek('ms') !== 1, 400, () => { if (e.peekS16('bvz') <= 0) e.tap('A', pd, 1, 0); });
    runUntil(e, () => e.peek('ms') === 2, 120);
    const r = { ms: e.peek('ms'), spin: e.peek('bspin'), hitter: e.peek('hitter'), srv: e.peek('sc_server') & 1, msg: e.text(0, 3, 32).replace(/\0/g, ' ').trim() };
    runUntil(e, () => e.peek('ms') !== 2, 600); runUntil(e, () => e.peek('ms') === 0, 1500);   /* (4.01) receveur immobile : point gagné, compté (st_spc) */
    r.spc = e.peek('st_spc', r.srv);
    return r;
  };
  const u = toss(true), n = toss(false);
  check(u.ms === 2 && u.spin === 3 && n.ms === 2 && n.spin !== 3 && !/CUILL/.test(u.msg),
    `service à la cuillère : A + B au lancer, balle amortie (effet ${u.spin}, état ${u.ms}, sans annonce « ${u.msg} ») ; A seul : service normal (effet ${n.spin})`);
  check(u.spc === 1 && n.spc === 0, `points gagnés à la cuillère comptés pour les statistiques : ${u.spc} (service normal : ${n.spc})`);
}
{
  // (4.00) coup entre les jambes : seulement sur un lob haut, du fond du
  // court, croix vers le fond + A + B ; il repart en lob ; sinon, rien de
  // spécial ; (4.01b) balle derrière le joueur, hors de portée d'un coup
  // classique mais à la même portée (22 px de côté, 25 px derrière)
  const w16 = (e, n, i, v) => { e.poke(n, v & 255, 2 * i); e.poke(n, (v >> 8) & 255, 2 * i + 1); };
  const tw = (o = {}) => {
    const e = boot(); startWith(e, { MODE: MODE.P2, FMT: 0, REPLAY: 0 });
    let f = 0;
    runUntil(e, () => e.peek('ms') === 2 && e.peek('b_live') && e.peek('bounces') === 0, 6000, () => { f++; if (e.peek('band_hold') && e.peek('band_vis') && f % 4 === 0) e.tap('A', 1, 1, 0); else if (e.peek('ms') <= 1 && f % 40 === 0) e.tap('A', (e.peek('sc_server') & 1) + 1, 1, 0); });
    const bot = !(e.peek('sc_swap') & 1), s = bot ? 1 : -1;
    const ly = bot ? 200 : 64, lx = 100, py = o.py !== undefined ? (bot ? o.py : 264 - o.py) : ly - 2 * s, px = lx + (o.dx || 0);
    w16(e, 'land_x', 0, lx); w16(e, 'land_y', 0, o.py !== undefined ? py + 2 * s : ly);
    w16(e, 'plx', 0, px * 64); w16(e, 'ply', 0, py * 64);
    w16(e, 'bx', 0, (lx) * 64); w16(e, 'by', 0, (py + s * (o.dy !== undefined ? o.dy : 14)) * 64); w16(e, 'bz', 0, 3 * 64);   /* (4.01b) balle 14 px derrière : hors de portée d'un coup classique (10 px derrière au plus) */
    w16(e, 'bvx', 0, 0); w16(e, 'bvy', 0, s * (o.bvy || 64)); w16(e, 'bvz', 0, 150);
    e.poke('hitter', 1); e.poke('hitter_p', 1); e.poke('srv_stp', 0); e.poke('bounces', 1); e.poke('b_serve', 0); e.poke('last_shot', o.shot !== undefined ? o.shot : 2); e.poke('pl_state', 0, 0);
    if (o.cpu !== undefined) { e.poke('cfg', 2, 2); e.poke('cfg', o.cpu, 10); }   /* (4.01) le joueur 1 à l'ordinateur, niveau o.cpu */
    else { if (o.back !== false) e.down(bot ? 'DOWN' : 'UP', 1); e.down('A', 1); e.down('B', 1); }
    e.run(2);
    const r = { pf: e.peek('pose_force', 0), hitter: e.peek('hitter'), shot: e.peek('last_shot') };
    e.releaseAll(); const ps = new Set(); for (let i = 0; i < 30; i++) { e.run(1); ps.add(e.peek('pose_force', 0)); } r.pf2 = ps.has(21) ? 21 : [...ps].join('/');
    if (o.win) {   /* (4.01) point gagné par le coup entre les jambes : COUP DE GÉNIE !, succès au palmarès */
      r.msg = ''; runUntil(e, () => { const m = e.text(0, 2, 32).replace(/\0/g, ' ').trim() + '/' + e.text(0, 3, 32).replace(/\0/g, ' ').trim(); if (/GENIE/.test(m)) r.msg = m; return r.msg !== ''; }, 900);
      r.bp = e.peek('bp', 23); r.spc = e.peek('st_spc', 0);
    }
    return r;
  };
  /* (4.03) coup entre les jambes retiré : dans la situation où il partait (lob haut, fond du court, croix vers le fond + A + B), plus de geste, ni pour un humain ni pour l'ordinateur Expert */
  const ok = tw(), x = tw({ cpu: 2 });
  check(ok.pf2 !== 21 && x.pf2 !== 21, `coup entre les jambes retiré : humain (poses ${ok.pf}/${ok.pf2}), ordinateur Expert (${x.pf}/${x.pf2})`);
}
}
if (sec('Version 4.02 : logo et page d\'entraînement')) {
  { /* (4.02e) le « ting » du logo s'entend vraiment (voies sonores allumées dès le logo) : son produit, pas seulement écrit */
    const e = new Emu(rom); seedHook(e); const au = []; e.nes.opts.onAudioSample = (l, r) => au.push(Math.abs(l + r));
    const mx = () => { const m = au.reduce((a, b) => Math.max(a, b), 0); au.length = 0; return m; };
    e.run(35); mx(); e.run(30); const lo = mx();
    check(lo > 0.05, `« ting » audible au logo MARTINOT SOFT (${lo.toFixed(3)})`);
  }
  // entraînement sans adversaire : le joueur et ses textes au centre
  const e = boot(); toMenu(e); setOpts(e, { MODE: MODE.TRAIN, EX: 2 }); toPick(e, 'JOUEUR'); e.run(30);
  const nm = e.text(0, 18, 32), t = e.text(0, 2, 32);
  check(nm.indexOf('<') === 11 && t.indexOf('TON JOUEUR') === 11, `entraînement : joueur seul centré (« ${nm.trim()} » colonne ${nm.indexOf('<')}, titre colonne ${t.indexOf('TON JOUEUR')})`);
}
if (sec('Version 4.03c : annonces centrées au pixel')) {
console.log('Version 4.03c : annonces centrées au pixel');
{
  // (4.03c) chaque annonce du haut (hors noms et scores) tombe au centre de
  // l'écran à 1,5 pixel près : textes de longueur paire, ou point final
  const e = boot(); startWith(e, { FMT: 0, REPLAY: 0 }); allCpu(e);
  const seen = new Map();
  const vm = e.nes.ppu.vramMem;
  const ext = (c) => { const pt = e.nes.ppu.f_bgPatternTable ? 0x1000 : 0; let b = 0; for (let y = 0; y < 8; y++) b |= vm[pt + c * 16 + y] | vm[pt + c * 16 + 8 + y]; let a = -1, z = -1; for (let x = 0; x < 8; x++) if (b & (0x80 >> x)) { if (a < 0) a = x; z = x; } return a < 0 ? null : [a, z]; };
  const ctr = (n) => { const raw = [...Array(14).keys()].map(i => e.peek(n, i)); const k = raw.map((c, i) => c > 32 ? i : -1).filter(i => i >= 0); if (!k.length) return null;
    const a = ext(raw[k[0]]), z = ext(raw[k[k.length - 1]]); if (!a || !z) return null;
    return [String.fromCharCode(...raw).trim(), ((9 + k[0]) * 8 + a[0] + (9 + k[k.length - 1]) * 8 + z[1] + 1) / 2 - 128]; };
  runUntil(e, () => app(e) !== AS.MATCH, 60 * 60 * 12, () => { if (e.peek('msg_timer') > 1) for (const n of ['msg1', 'msg2']) { const r = ctr(n); if (r && !/[0-9]/.test(r[0])) seen.set(r[0], r[1]); } });
  const off = [...seen].filter(([, c]) => Math.abs(c) > 1.5);
  check(seen.size >= 6 && !off.length, `annonces au centre à 1,5 pixel près : ${seen.size} textes vus${off.length ? ' ; décalées : ' + off.map(([t, c]) => t + ' ' + c).join(', ') : ''}`);
}
}
if (sec('Version 4.03 : cuillère limitée et bulle de dignité')) {
console.log('Version 4.03 : cuillère limitée et bulle de dignité');
{
  // (4.03) une cuillère par jeu de service : la 2e tentative ne sert pas, le
  // serveur garde la balle, une bulle en grosses lettres (bandeau sur toute
  // la largeur) ; phrases qui changent en insistant ; tuiles de sprites
  // empruntées remises ; tout repart au jeu de service suivant
  const fs = await import('fs'); const R = fs.readFileSync(rom);
  const e = boot(); startWith(e, { MODE: MODE.P2, FMT: 0, REPLAY: 0 });
  const chr = 16 + 2 * 0x4000 + e.addr('chr_data') - 0x8000 + 0x1000;
  const T = [0x93,0x94,0x95,0x96,0x99,0x9D,0x9E,0x9F,0xA0,0xA1,0xA2,0xA3,0xA4,0xA5,0xA6,0xA7,0xA8,0xA9,0xAA,0xAB,0xAC,0xAD,0xAE,0xAF,0xB0,0xB1,0xB2,0xB3,0x36,0x37,0x40,0x44,0x4A,0x4B,0x4C,0x66,0x6A,0x8A,0x27,0x0A,0x0F,0xFD,0xFE,0x01];
  let f = 0;
  const wait = () => runUntil(e, () => e.peek('ms') === 0 && !e.peek('band_hold') && !e.peek('cer') && !(e.peek('spn') & 0x40), 6000, () => { if (e.peek('band_hold') && e.peek('band_vis') && (++f % 4) === 0) e.tap('A', 1, 1, 0); });
  const ab = (pd) => { e.run(20); e.down('A', pd); e.down('B', pd); e.run(4); e.up('A', pd); e.up('B', pd); };
  wait(); const srv = e.peek('sc_server'), pd = (srv & 1) + 1;
  const sq = [], add = () => { const q = e.peek('pose_now', srv & 1) & 63; if (sq[sq.length - 1] !== q) sq.push(q); };
  ab(pd); let wf = 0, wb = 0; while (e.peek('ms') === 1 && wf < 40) { if (e.peek('spn') & 0x3C) { wb++; add(); } e.run(1); wf++; }   /* (4.03c) armé en 15 trames : balle rattrapée, raquette derrière, jambes fléchies */
  const first = { ms: e.peek('ms'), spin: e.peek('bspin'), spn: e.peek('spn') };
  for (let i = 0; i < 14; i++) { add(); e.run(1); }   /* frappe par en dessous, puis accompagnement vers le haut */
  check(wb >= 13 && wb <= 16, `cuillère armée avant de partir : ${wb} trames (le signe que le receveur peut voir)`);
  check(/^(5,)?0,14,9,26,12,4(,|$)/.test(sq.join()), `préparation détaillée de la cuillère (poses ${sq.join(' > ')}) : balle rattrapée (0), raquette derrière (14), jambes fléchies (9), frappe basse (26), impact (12), accompagnement (4)`);
  runUntil(e, () => e.peek('ms') !== 2, 900);
  const seen = [];
  for (let t = 0; t < 4; t++) {
    wait(); if (e.peek('sc_server') !== srv) break;
    ab(pd);
    const r = { ms: e.peek('ms'), spn: e.peek('spn'), band: 0, txt: '' };
    for (let i = 0; i < 400 && (e.peek('spn') & 0x40); i++) {
      e.run(1);
      if (e.peek('split_c') === 0x18 && !r.band) { r.band = 1; r.txt = [...Array(44).keys()].map(k => e.peek('txt', k)).map(c => String.fromCharCode(c)).join('').split('\0')[0]; r.sp = e.peek('split_on'); }
    }
    r.after = e.peek('spn'); r.split = e.peek('split_c'); e.run(2);
    const v = e.nes.ppu.vramMem; r.bad = T.filter(t => { for (let k = 0; k < 16; k++) if (v[0x1000 + t * 16 + k] !== R[chr + t * 16 + k]) return true; return false; }).length;
    seen.push(r);
  }
  check(first.ms === 2 && first.spin === 3 && (first.spn & 0x80), `1re cuillère du jeu de service : jouée (état ${first.ms}, effet ${first.spin}, marque ${first.spn.toString(16)})`);
  check(seen.length >= 3 && seen.every(r => r.ms === 0 && r.band && r.sp === 5 && !(r.after & 0x40) && r.split === 0 && r.bad === 0),
    `nouvelles tentatives : pas de service, bulle en bandeau puis tuiles de sprites remises (${seen.map(r => `état ${r.ms} bandeau ${r.band} tuiles fausses ${r.bad}`).join(' ; ')})`);
  const tx = seen.map(r => r.txt);
  check(/DIGNITE|FIERTE|TENUE/.test(tx[0]) && /NON|VENDRE/.test(tx[1]) && /LACHE|MERE/.test(tx[2]), `phrases qui montent en insistant : ${tx.map(t => '« ' + t.replace(/\//g, ' ') + ' »').join(', ')}`);
  e.run(20); e.tap('A', pd, 1, 0); runUntil(e, () => e.peek('ms') === 1, 120); e.run(2);
  runUntil(e, () => e.peek('ms') !== 1, 400, () => { if (e.peekS16('bvz') <= 0) e.tap('A', pd, 1, 0); }); const nspin = e.peek('bspin');
  check(e.peek('ms') === 2 && nspin !== 3, `après la bulle, A sert normalement (effet ${nspin})`);
  runUntil(e, () => e.peek('sc_server') !== srv, 20000, () => { if (e.peek('band_hold') && e.peek('band_vis') && (++f % 4) === 0) e.tap('A', 1, 1, 0); else if (e.peek('ms') <= 1 && (f++ % 40) === 0) e.tap('A', (e.peek('sc_server') & 1) + 1, 1, 0); });
  check(e.peek('sc_server') !== srv && (e.peek('spn') & 0xC0) === 0, `jeu de service suivant : cuillère de nouveau permise (marque ${e.peek('spn').toString(16)})`);
}
{
  // (4.03) l'ordinateur respecte la limite : cuillère déjà jouée, il n'en sert plus et n'a jamais de bulle
  const e = boot(); startWith(e, { MODE: MODE.P2, FMT: 0, REPLAY: 0 }); allCpu(e); e.poke('cfg', 2, CFG.LEVEL);
  let sp = 0, sv = 0, bub = 0, pm = 0;
  for (let i = 0; i < 60 * 240 && app(e) === AS.MATCH; i++) {
    if (e.peek('ms') === 0) e.poke('spn', e.peek('spn') | 0x80);
    e.run(1); const m = e.peek('ms');
    if (m === 2 && pm === 1) { sv++; if (e.peek('bspin') === 3) sp++; }
    if (e.peek('spn') & 0x40) bub++;
    pm = m;
  }
  check(sv >= 10 && sp === 0 && bub === 0, `ordinateur, cuillère déjà jouée : ${sp} cuillère(s) sur ${sv} services, bulle ${bub}`);
}
{
  // (4.03b) l'ordinateur sur sa ligne reprend la cuillère selon son niveau : FACILE se fait souvent surprendre, EXPERT presque jamais
  const rate = (lv) => {
    const e = boot(); startWith(e, { MODE: MODE.P1, LEVEL: lv, FMT: 2, REPLAY: 0 }); let f = 0, n = 0, rt = 0;
    while (n < 12 && app(e) === AS.MATCH) {
      if (!runUntil(e, () => e.peek('ms') === 0 && !e.peek('band_hold') && !e.peek('cer') && app(e) === AS.MATCH, 8000, () => { f++; if (e.peek('band_hold') && e.peek('band_vis') && f % 4 === 0) e.tap('A', 1, 1, 0); })) break;
      if (e.peek('sc_server') & 1) { runUntil(e, () => e.peek('ms') === 2, 600); runUntil(e, () => e.peek('ms') !== 2, 3000); continue; }
      e.poke('spn', 0); e.run(20); e.tap('A', 1, 1, 0); runUntil(e, () => e.peek('ms') === 1, 120); e.run(2);
      e.down('A'); e.down('B'); e.run(3); e.up('A'); e.up('B'); runUntil(e, () => e.peek('ms') !== 1, 40);
      if (e.peek('ms') !== 2) continue;
      n++; let r = 0; runUntil(e, () => { if (e.peek('hitter') === 1) r = 1; return e.peek('ms') !== 2; }, 3000); rt += r;
    }
    return `${rt}/${n}`;
  };
  const fa = rate(0), ex = rate(2), v = (x) => +x.split('/')[0];
  check(v(ex) >= 10 && v(fa) <= 8 && v(fa) >= 2, `ordinateur sur sa ligne : cuillères reprises en FACILE ${fa}, en EXPERT ${ex}`);
}
}
if (sec('Version 4.03 : caméra x 2 et atelier')) {
console.log('Version 4.03 : caméra x 2 et atelier');
{ /* (4.03) caméra x 2 des balles limites : un joueur créé avec une casquette (7 sprites) était dessiné dans les 6 derniers
     emplacements, le 7e écrasait une tuile du bas : une jambe disparaissait. Joueur créé à l'atelier avec les deux manettes
     (nom à la manette 2, casquette à la manette 1), puis en compétition jusqu'à une caméra x 2 */
  const e = boot(); e.customSkip = false; runUntil(e, () => scr(e) === SS.TITLE, 100); e.run(30);
  e.tap('DOWN'); e.tap('A'); e.run(30);
  const W = (i) => e.peek('cu_x', 12 + i);
  e.tap('DOWN', 2); e.tap('A', 2);
  for (const [k, L] of [...'BRUNOX'].entries()) { let n = 0; while (W(k) !== L.charCodeAt(0) && n++ < 40) e.tap('UP', 2, 1, 2); e.tap('RIGHT', 2, 1, 2); }
  e.tap('A', 2); const nm = e.text(14, 8, 6);
  for (let i = 0; i < 5; i++) e.tap('DOWN'); e.tap('RIGHT'); e.run(4); const acc = e.text(14, 18, 9);
  e.tap('B'); e.run(30);
  check(nm === 'BRUNOX' && acc === 'CASQUETTE', `atelier aux deux manettes : nom « ${nm} » écrit à la manette 2, « ${acc} » choisie à la manette 1`);
  toMenu(e); setOpts(e, { MODE: MODE.COMP, COMP: 0, P1: 0, FMT: 2, REPLAY: 1, VIEW: 0 }); e.tap('START'); e.run(20);
  e.tap('LEFT'); e.run(4); e.tap('START'); e.run(40);
  for (let i = 0; i < 40 && app(e) !== AS.MATCH; i++) { e.tap('A'); e.run(30); }
  allCpu(e);
  let frames = 0, maxn = 0;
  for (let f = 0; f < 60 * 60 * 25 && app(e) === AS.MATCH; f++) {
    e.poke('cer_skip', e.peek('cer') >= 1 && e.peek('cer') <= 3 ? 1 : 0);
    e.run(1);
    if (!(e.peek('hl_mode') === 2 && e.peek('hl_trk'))) { if (frames) break; continue; }
    frames++; let n = 0; for (let i = 7; i < 64; i++) if (e.peek('oam_buf', i * 4) < 0xEF) n++;
    maxn = Math.max(maxn, n);
  }
  check(e.peek('cu_map', 0) === 1 && frames > 30 && maxn >= 24, `caméra x 2 : joueur à casquette entier (${maxn} quarts agrandis au plus sur ${frames} trames ; 19 avant la 4.03, une jambe en moins)`);
}
}
secEnd();
if (LIST) process.exit(0);
if (globalThis.__AUDIT && passes + fails > 0) {
  const bad = [...globalThis.__AUDIT.v].filter(([k]) => !k.startsWith('>8'));
  check(bad.length === 0, `matériel : aucune écriture vidéo ni copie de sprites pendant le dessin de l'image (${globalThis.__AUDIT.frames} images contrôlées)` + (bad.length ? ' : ' + bad.slice(0, 3).map(([k, n]) => n + ' × ' + k).join(' ; ') : ''));
}
console.log(`\n${passes} vérifications réussies, ${fails} échec(s) ; pile contrôlée ${spChecks} fois`);
untilSave();
process.exit(fails ? 1 : 0);
