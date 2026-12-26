#ifndef AUDIO_H
#define AUDIO_H
#include "runtime.h"
void music_play(u8 id);           /* 0 = arrêt */
u8 music_none(void);              /* 1 si aucune musique */
void sfx_hit(u8 power);           /* impact raquette, power 0..3 */
void sfx_bounce(void);
void sfx_net(void);
void sfx_fault(void);
void sfx_whistle(void);
void sfx_crowd(u8 strength);      /* réaction du public */
void sfx_menu_move(void);
void sfx_menu_ok(void);
void sfx_menu_val(u8 right);
void sfx_menu_back(void);
void sfx_menu_no(void);     /* (3.94e) action impossible */
void sfx_toss(void);
void sfx_step(void);               /* bruit de pas discret */
void sfx_perfect(void);            /* « tchak » sec de la frappe parfaite */
void sfx_canon(void);               /* « boum » du service canon */
void sfx_clap(void);                /* un seul « clap » timide */
extern u8 noise_hold;          /* canal de bruit réservé (trames), audio.c */
void sfx_ooh(void);                 /* public : balle dehors de peu */
void sfx_groan(void);               /* public : double faute */
void sfx_hush(void);                /* public : silence au lancer */
/* (3.24) sfx_point : game.c (banque 0) */                /* bip du juge électronique (balle dehors) */
void sfx_out(void);                 /* bip et voix « Out! » */
void sfx_svfault(void);             /* bip et voix « Fault! » (service faux) */
void sfx_let(void);
void sfx_umpire(u8 k);              /* annonce du score : 4 « Deuce! », 5 « Game! », 6 « Advantage! » */                 /* sifflet et voix « Let! » */
void sfx_swing(void);               /* souffle du geste de raquette */
void sfx_fw_launch(void);           /* feu d'artifice : la fusée monte */
void sfx_fw_pop(void);              /* feu d'artifice : « pop » */
#define MUS_NONE    0
/* (3.67) numéros 2 et 9 libres (jingle de point, fanfare du générique de lancement : retirés) */
#define MUS_TITLE   1   /* (3.67) Marche pour la cérémonie des Turcs (Lully) : écran titre et menu */
#define MUS_GAME    3
#define MUS_VICTORY 4
#define MUS_DEFEAT  5
#define MUS_FINAL   6   /* avant la finale d'une compétition : (3.67) Sarabande de Haendel */
#define MUS_MARGAUX 7   /* court Margaux (menus et présentation) */
#define MUS_BREAK   8   /* interlude de l'écran de fin de set */
#define MUS_GMRAT   9   /* (3.87) fanfare du London Rat Open (Ratodrome) : tango sur la pointe des pattes */
#define MUS_CREDITS 10  /* générique de fin : (3.66) Canon de Pachelbel */
#define MUS_MEDAL   18  /* remise des médailles (compétitions classiques) */
#define MUS_ROCK    19  /* bande-annonce du Grand Martinot et du Martinworld Tour */
#define MUS_GLORY   20  /* (3.64) marche triomphale de l'entrée du Grand Martinot (tapis rouge) */
#define MUS_ANTHEM  21  /* (3.64) hymne de la parade (bus londonien) */
#define MUS_GM1     11  /* le Grand Martinot : fanfare de l'Open d'Augustralie (12 à 14 : les 3 autres tournois ; 15 à 17 : glace, plage, moquette du Martinworld Tour) */
extern u8 music_cur;
extern u8 snd_mode;
void snd_set(u8 m);                /* 0 tout, 1 bruitages seuls, 2 aucun son */
#endif
