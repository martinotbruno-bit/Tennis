/* Royal Martinot — (3.71) démarrage vers l'écran titre (banque BANK_INTRO).
 * L'ancien générique de lancement (intro.c) et la bande-annonce du Grand
 * Martinot (teaser.c) sont retirés : la séquence d'ouverture « Londres 1903 »
 * (intro/) passe à l'allumage, avant même l'initialisation du jeu (crt0.s).
 * Ici ne restent que les réglages du démarrage, puis l'écran titre. */
#include "app.h"
#include "runtime.h"
#include "audio.h"
#include "stats.h"

/* place des variables de l'ancien générique et de la bande-annonce dans la
   zone de sauvegarde (hors du bloc sauvegardé) : les blocs qui suivent
   gardent leurs adresses d'une version à l'autre */
#pragma bss-name(push, "SAVEDATA")
static u8 save_keep[1];
u8 cheat_f;                 /* (4.02) codes secrets ($78A6) : bits 0 et 1 saisis au logo par
                               l'ouverture (portée x 4 du joueur 1 ; le joueur 2 ne conclut
                               jamais), bits 7 et 6 actifs dans ce match (cheat.s) ; non sauvegardé */
u8 cht_p, cht_pad;          /* (4.02) variables de travail de cheat.s (la RAM interne est pleine) */
s16 cht_sx, cht_sy;
static u8 save_keep2[99];
#pragma bss-name(pop)

void intro_begin(void)
{
    /* réglage SON mémorisé (cartouche à pile) appliqué dès l'allumage ;
       les autres réglages sont relus et vérifiés par l'écran titre */
    if ((u8)far_call(BANK_X2, (void *)so_load, 0) && opt_val[22] < 3) snd_set(opt_val[22]);
    music_play(MUS_TITLE);           /* (3.67) Marche des Turcs dès l'écran titre */
    save_keep[0] = save_keep2[0] = 0;
    fade_lvl = 64;                   /* (3.94e) l'écran titre s'allume en fondu, comme les autres (il apparaissait d'un coup après l'ouverture) */
    go_req = GO_SCREEN;
    go_arg = SCR_TITLE;
}

void intro_tick(void)
{
}
