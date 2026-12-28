/* Royal Martinot — (3.99) saison mondiale : l'étape du calendrier (banque 24).
 * Compétition, surface et lieu imposés : le parcours est établi d'avance
 * (plus de page CHOIX DU TOURNOI, dont les tournois sur d'autres surfaces
 * étaient ensuite corrigés), ni page du court : la météo aussi est
 * imposée (de jour ; pluie d'avril et canicule d'août : sea_wx_f, seanews.s ;
 * finales en nocturne : ptmsg.c). Au stade, la moquette en salle. */
#include "app.h"
#include "game.h"
#include "comp.h"

extern u8 opt_val[];
extern u8 sw_car[12];
#define O_SURF   6
#define O_ENV    7
#define O_COND   8
#define O_COMP   11
/* calendrier (déplacé de seasend.c, banque 4 pleine) : compétition, surface */
static const u8 cal_t[8] = { CT_KO, CT_KO, CT_GROUPS, CT_KO, CT_KO, CT_KO, CT_LEAGUE, CT_KO };
static const u8 cal_s[8] = { 2, 3, 2, 0, 0, 1, 2, 2 };
u16 __fastcall__ sea_stage_f(u16 unused)
{
    u8 s = (u8)((sw_car[8] >> 1) & 7);
    (void)unused;
    opt_val[O_COMP] = cal_t[s];
    opt_val[O_SURF] = cal_s[s];
    opt_val[O_ENV] = (u8)(cal_s[s] == 3 ? ENV_HALL : ENV_STADIUM);
    opt_val[O_COND] = COND_DAY;
    return 0;
}
