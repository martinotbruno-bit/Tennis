/* Royal Martinot — (3.99) saison mondiale : l'étape du calendrier (banque 24).
 * Compétition, surface et lieu imposés : le parcours est établi d'avance
 * (plus de page CHOIX DU TOURNOI, dont les tournois sur d'autres surfaces
 * étaient ensuite corrigés). Toujours au stade. */
#include "app.h"
#include "game.h"
#include "comp.h"

extern u8 opt_val[];
extern u8 sw_car[12];
#define O_SURF   6
#define O_ENV    7
#define O_COMP   11
/* calendrier (déplacé de seasend.c, banque 4 pleine) : compétition, surface */
static const u8 cal_t[8] = { CT_KO, CT_KO, CT_GROUPS, CT_KO, CT_KO, CT_KO, CT_LEAGUE, CT_KO };
static const u8 cal_s[8] = { 2, 1, 2, 0, 0, 1, 2, 2 };   /* (3.99 : février sur gazon, comme annoncé ; c'était la moquette) */
u16 __fastcall__ sea_stage_f(u16 unused)
{
    u8 s = (u8)((sw_car[8] >> 1) & 7);
    (void)unused;
    opt_val[O_COMP] = cal_t[s];
    opt_val[O_SURF] = cal_s[s];
    opt_val[O_ENV] = ENV_STADIUM;
    return 0;
}
