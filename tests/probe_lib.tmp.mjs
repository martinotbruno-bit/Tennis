import { Emu } from './emu.mjs';
const rom = process.argv[2];
function runUntil(e, cond, max, each) { for (let i = 0; i < max; i++) { if (cond()) return true; if (each) each(); e.run(1); } return cond(); }
const AS = { SCREENS: 0, MATCH: 1, MANUAL: 2 };
const SS = { TITLE: 0, MENU: 1, RESULTS: 2, PRESENT: 3, COMP: 4, CODE: 5, PALMARES: 6, TRAIN_RES: 7, COMP_END: 8, SETBREAK: 9, CUSTOM: 13, CHAMP: 14, PICK: 15 };
const O = { MODE: 1, TYPE: 2, P1: 3, P2: 4, LEVEL: 5, SURF: 6, ENV: 7, COND: 8, FMT: 9, REPLAY: 10, COMP: 11,
            CSIZE: 12, CPROG: 13, CVAR: 14, EX: 15, SIDE: 16, SPEED: 17, SPIN: 18, COUNT: 19, CPART: 20, GSPEED: 21, SOUND: 22, FATIG: 23, VIEW: 24, CAREER: 25, MARK: 26 };
const MODE = { P1: 0, P2: 1, TEAM: 2, COMP: 3, TRAIN: 4, DEMO: 5 };
const CFG = { CTRL: 2, LEVEL: 10, GAMES: 17, REPLAYS: 19 };

// démarrage : le générique de lancement est passé avec START, puis écran titre
function boot(render = false) { const e = new Emu(rom); e.setRender(render); seedHook(e); e.run(40); e.tap('START', 1, 1, 0); e.run(4); e.tap('START', 1, 1, 0); e.run(40); return e; }
// Le hasard du jeu (tirage au sort, trajectoires de l'ordinateur) dépend des
// trames : la moindre trame de plus dans un menu changeait les matchs des
// tests. La graine est donc fixée à l'appui qui lance le match (A sur la
// présentation ou l'image du tournoi, START sur les réglages) : chaque
// match des tests se déroule toujours de la même façon.
const SEED = Number(process.env.SEED ?? 0x5A3C);
function seedHook(e) {
  const down = e.down.bind(e), run = e.run.bind(e);
  let pending = false;
  e.down = (btn, pad = 1) => {
    const st = e.peek('scr_state');
    if (pad === 1 && e.peek('app_state') === 0 && ((btn === 'A' && (st === 3 || st === 10)) || (btn === 'START' && st === 1))) pending = true;
    down(btn, pad);
  };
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
const menuY = (e, i) => 4 + ((18 - e.peek('nvis')) >> 1) + i;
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

export { boot, startWith, allCpu, runUntil, app, scr, AS, SS };
