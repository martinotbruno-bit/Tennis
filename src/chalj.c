/* Royal Martinot — (3.41) le juge de ligne (banque 23 ; la contestation :
   chal.c, banque 24). */
#include "game_int.h"
#include "app.h"
#include "court.h"

extern u8 ch_bad, inc_off;
u8 rand8(void);
#pragma static-locals(off)

/* rebond d'une balle bonne (x, y en pixels) dans le camp du receveur :
   1 = le juge de ligne l'annonce DEHORS (à tort). Premier tri au pixel
   entier (jusqu'à 2 px de la ligne) ; (3.47) judge_near (game.c) ne garde
   ensuite que les balles à moins de 14 cm, à la position exacte */
u16 __fastcall__ chal_judge_f(u16 xy)
{
    u8 x = (u8)xy, y = (u8)(xy >> 8), nr;
    s16 l = cfg.doubles ? IN_DL : IN_SL, r = cfg.doubles ? IN_DR : IN_SR;
    if (inc_off || cfg.mode != GM_MATCH || cfg.replays) return 0;   /* (pas d'erreur du juge avec les ralentis : la contestation n'existe que sans eux) */
    nr = (u8)((s16)x - l <= 1 || r - (s16)x <= 1 || (s16)y - IN_TOP <= 1 || IN_BOT - (s16)y <= 1);
    if (!nr || rand8() >= 43) return 0;
    ch_bad = 1;
    return 1;
}

