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


/* (3.47b) appel faux (ch_bad) : coup gagnant évident si aucun adversaire de
   l'équipe t n'est à moins de 28 px (environ 4 m) en largeur du rebond
   (positions au rebond : point_over est appelé à la trame du rebond) ;
   ch_bad = 3, sinon 1 (le point sera rejoué, chal.c). Appelé par
   point_tail_f (ptover.c) avant chal_open_f */
extern u8 hl_bx;
u16 __fastcall__ chal_win_f(u16 t)
{
    u8 p, d;
    ch_bad = 3;
    for (p = (u8)(t ^ 1); p < npl; p += 2) {
        d = (u8)(plx[p] >> 6);
        d = (u8)(d > hl_bx ? d - hl_bx : hl_bx - d);
        if (d <= 28) ch_bad = 1;
    }
    return 0;
}

/* (3.47b) verdict d'un appel faux (chal.c) : règle de l'arbitrage vidéo, le
   point est rejoué, à la première balle de service ; sur un coup gagnant
   évident (ch_bad bit 1), le point change de camp. t : équipe dont la
   balle avait été annoncée dehors */
extern u8 pending_winner, end_reason, faults, st_points[2], st_errors[2];
void set_msg(const char *a, const char *b, u8 t);
u16 __fastcall__ chal_fix_f(u16 t)
{
    if (st_points[t ^ 1]) --st_points[t ^ 1];
    if (st_errors[t]) --st_errors[t];
    if (ch_bad & 2) {
        pending_winner = (u8)t;
        ++st_points[t];
        set_msg("APPEL CORRIGE", "COUP GAGNANT", 150);
    } else {
        end_reason = END_LET; faults = 0;
        set_msg("APPEL CORRIGE", "POINT A REJOUER", 150);
    }
    return 0;
}
