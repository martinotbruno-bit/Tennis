/* Royal Martinot — affichage : palettes, sprites, texte. (3.45) Les
   fonctions sont en assembleur (gfx_a.s, banque fixe) ; restent ici les
   tables et les variables. */
#include "gfx.h"
#include <string.h>
#include "assets.h"
#include "app.h"
#include "audio.h"

const char * const char_name[NCHARS] = {
    "ALEX", "MAYA", "LEON", "NINA", "OMAR", "ZOE ", "HUGO", "EMMA",
    "IVAN", "LINA", "TOM ", "JADE", "LUCA", "SARA", "NOAH", "INES", "MARGAUX",
    "MAX ", "LOLA", "PAPI", "TITOU" };
/* peau, tenue, sombre (cheveux/short/raquette) */
const u8 char_pal_rom[NCHARS][3] = {
    /* tenues choisies pour ressortir sur toutes les surfaces et se distinguer
       de la peau ; cheveux / short / raquette en noir ou brun foncé */
    { 0x27, 0x30, 0x0F },   /* ALEX : blanc (tenue classique) */
    { 0x37, 0x1C, 0x0F },   /* MAYA : bleu canard */
    { 0x17, 0x3B, 0x0F },   /* LEON : vert menthe */
    { 0x27, 0x24, 0x0F },   /* NINA : magenta */
    { 0x07, 0x3C, 0x0F },   /* OMAR : cyan clair */
    { 0x36, 0x0C, 0x0F },   /* ZOE  : canard foncé */
    { 0x37, 0x1C, 0x07 },   /* HUGO : bleu canard */
    { 0x27, 0x2C, 0x0F },   /* EMMA : cyan */
    { 0x36, 0x10, 0x0F },   /* IVAN : gris (le lilas était trop proche du rose de Margaux) */
    { 0x17, 0x3A, 0x0F },   /* LINA : vert pâle */
    { 0x27, 0x37, 0x0F },   /* TOM  : crème (le lavande était trop proche du rose de Margaux) */
    { 0x36, 0x2B, 0x0F },   /* JADE : vert */
    { 0x37, 0x39, 0x0F },   /* LUCA : vert anis */
    { 0x17, 0x31, 0x0F },   /* SARA : bleu clair */
    { 0x07, 0x2C, 0x0F },   /* NOAH : cyan */
    { 0x27, 0x07, 0x0F },   /* INES : chocolat (idem) */
    { 0x27, 0x35, 0x37 },   /* MARGAUX : rose clair, cheveux blonds ($37 : le $28 de la palette NES tire sur le vert olive) */
    { 0x07, 0x27, 0x0F },   /* MAX : orange */
    { 0x37, 0x00, 0x07 },   /* LOLA : anthracite, cheveux châtains */
    { 0x36, 0x30, 0x10 },   /* PAPI : blanc, cheveux gris */
    { 0x27, 0x0C, 0x07 },   /* TITOU : canard foncé, cheveux châtains */
};
u8 char_female[NCHARS];
#pragma bss-name(push, "ZEROPAGE")       /* (4 joueurs humains ; RAM interne pleine) */
u8 cu_map[4], cu_c[4];
#pragma bss-name(pop)
u8 cu_st[6];
u16 tm_set[5];                          /* durée de chaque set, en secondes (train.c) */
u8 tm_last, tm_sub;                            /* écran du joueur personnalisé (career.c) : rangée, saisie du nom, lettre, joueur, nombre, (libre) */
#pragma bss-name(push, "SAVECU")      /* (fin de la zone sauvegardée, adresse fixe : les sauvegardes des versions précédentes ne bougent pas) */
u8 cu_sav[25];
#pragma bss-name(pop)
/* profils de travail des joueurs 3 et 4 (compétition à 4) : RAM de
   cartouche, refaits depuis la bibliothèque à chaque compétition */
#pragma bss-name(push, "VRAMBUF")       /* (3.38 : en RAM interne ; SAVETAIL garde l'album) */
u8 cu_x[24];
char *tl_out;                           /* (3.15) relais de team_label */
#pragma bss-name(pop)
const char * const style_name[NSTYLES] = {
    "EQUILIBRE", "FOND DE COURT", "PUISSANCE", "FILET",
    "DEFENSIF", "OFFENSIF", "TACTIQUE", "PLACEMENT", "FANTAISIE" };
const u8 char_style[NCHARS] = { 0, 1, 2, 3, 4, 5, 6, 7, 2, 3, 5, 4, 1, 7, 6, 0, 8, 2, 5, 4, 8 };

const char * const surf_name[NSURF] = {
    "TERRE BATTUE", "GAZON       ", "DUR         ", "MOQUETTE    ", "PLAGE       ", "GLACE       " };
const char * const env_name[NENV] = { "STADE", "CLUB ", "SALLE", "CLUB NUDISTE", "COURT MARGAUX", "CHATEAU", "PARC " };
/* fond universel, surface, lignes, filet */
/* (3.12) palettes du court : corps et tables dans la banque 22
   (palbank.c) ; la banque fixe, pleine, garde ce relais */
u8 pc_env;
u16 __fastcall__ pal_court_f(u16 sc);

/* fond des menus : tiré au hasard à l'allumage parmi les
   couleurs des surfaces (terre battue, gazon, dur, moquette), comme le fond
   de l'affiche VS */
#pragma bss-name (push, "WBSS")
u8 menu_bk;
#pragma bss-name (pop)
/* (menu_bk_pick : screens.c) */
/* (3.14) corps en banque 29 (palbank.c) : banque fixe pleine */
void pal_menu_f(void);


/* (x, y) = position des pieds ; sprite 16x24 dessiné par spr_meta (asm) */
/* Direction de course mémorisée par personnage (16 personnages distincts
 * dans un match) : 0 face/dos, 1 profil vers la droite, 2 profil vers la
 * gauche. Elle n'est mise à jour que si le joueur s'est déplacé, pour éviter
 * le clignotement quand l'IA ne bouge qu'une trame sur deux. */
/* spr_person : en assembleur (src/sprp.s), c'était la fonction la plus
   coûteuse de chaque trame. Les tableaux de course y sont définis. */
extern u8 run_dir[NCHARS];

u8 txt_off;     /* 0, ou $40 : variante surlignée de la police ($60-$9F, menus) */

/* ---------------------------------------------------------------------- */
/* Tuiles des personnages en CHR-RAM : tenue normale (copie de la banque 2)
 * ou « au naturel » (banque 6). Rendu coupé uniquement. */
u8 nude_unlocked;       /* mode nudiste débloqué (victoire en compétition) */
u8 chr_nude;                     /* (3.15 : lu par palbank.c) */


/* vue en perspective : décompression d'un court et copie des tables de
   projection depuis la banque 11 (appelées par load_court, banque 3) */
extern u8 persp;
#pragma zpsym("persp")
/* proj_ram : déclaré dans gfx.h */
u8 bg_dirty;                    /* tuiles de décor remplacées pour le match */

/* tuiles prêtées au match (arbitre : tuiles de la coupe ; en perspective,
   tuiles du court) : dessin d'origine, rendu coupé */
void swap_restore(void);           /* banque 3 (extras.c) */
/* (3.15) corps en banque 29 (palbank.c, chr_borrow_f) */
void chr_borrow_f(void);

/* motifs d'origine (banque 2) dans toute la CHR-RAM, rendu coupé : après le
   podium, qui fabrique ses tuiles agrandies à la place d'autres */

/* les tuiles des personnages ont été remplacées (portraits des réglages) :
   rechargées au prochain people_tiles */


/* (3.15) corps en banque 29 (palbank.c, people_tiles_f) */
u16 __fastcall__ people_tiles_f(u16 nude);

/* Nom d'équipe : « ALEX » en simple, « AL/MA » en double (b = 255 :
   simple). (3.15) corps en banque 29 (palbank.c, team_label_f) : banque
   fixe libérée ; a et b passent dans l'argument, out par tl_out */
u16 __fastcall__ team_label_f(u16 ab);

/* Noms des compétitions (banque fixe : lus par les écrans et le palmarès) */
/* comp_name : banque des écrans (screens.c) ; le podium a sa copie */

/* spr_ball (balle et ombre) : en assembleur, src/sprp.s */

/* Styles de jeu de l'IA (CDC 10.2), indexés par char_style[] : équilibré,
 * fond de court, puissance, filet, défensif, offensif, tactique, placement.
 * Utilisés par le moteur de match (banque 0). */
/* 9e style, FANTAISIE (Margaux) : varie tout, adore l'amortie et le lob,
   monte volontiers au filet */
const s8 sty_pow[9]    = { 0, -2, 16, 0, -6, 6, 0, -2, 2 };          /* (3.47 : puissance 10 -> 16, défensif -4 -> -6) */
const s8 sty_margin[9] = { 0, 2, 2, 0, 7, -3, 0, -4, 0 };           /* (3.47 : puissance 0 -> 2, défensif 8 -> 7 : plus de lobs et de profondeur mais moins infaillible) */
const s8 sty_spread[9] = { 0, -1, 4, 0, -5, 2, 0, -5, 0 };   /* (3.71 : régulier -3 -> -1, marge 4 -> 2 : il dominait à niveau égal) */
const u8 sty_net[9]    = { 40, 0, 8, 255, 0, 110, 60, 40, 120 };   /* montée au filet /256 (3.47 : puissance 30 -> 8, reste au fond ; filet 220 -> 255, service-volée à chaque première balle) */
const u8 sty_lob[9]    = { 64, 48, 16, 32, 176, 32, 144, 48, 160 }; /* lob contre volleyeur (3.47 : défensif 128 -> 176) */
const u8 sty_drop[9]   = { 24, 16, 0, 16, 0, 40, 96, 40, 128 };     /* amortie */
const u8 sty_slice[9]  = { 64, 48, 16, 64, 128, 16, 96, 64, 112 };   /* coupé (3.47 : défensif 96 -> 128) */
const u8 sty_deep[9]   = { 8, 14, 14, 8, 22, 4, 8, 8, 6 };          /* recul au replacement (3.47 : puissance 10 -> 14, défensif 18 -> 22) */
