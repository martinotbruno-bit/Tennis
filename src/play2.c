/* Royal Martinot — (3.02) fonctions de jeu en banque 29 (BANK_PICK, place
 * libre) : messages de timing de l'entraînement, service de l'entraînement,
 * choix des coups de l'ordinateur. */
#include "game_int.h"
#include "app.h"
#include "rules.h"
#include "court.h"
#include "gfx.h"
#include "audio.h"
void set_msg(const char *a, const char *b, u8 t);   /* banque fixe */
#pragma static-locals(push, off)

/* ---------------------------------------------------------------------- */
/* (3.02, déplacés de shots.c, banque 13 pleine) Entraînement : écart au  */
/* bon moment, en images (trames) ; service frappé avec A : écart au      */
/* sommet du lancer (vz = 4 ou -2 au sommet ; -6 par trame)               */
/* ---------------------------------------------------------------------- */
#pragma bss-name(push, "WBSS")
static char timing_b[9];
#pragma bss-name(pop)
u16 __fastcall__ timing_f(u16 a)
{
    char *b = timing_b;
    u8 n = (u8)(a >> 8);
    if (n > 9) n = 9;
    b[0] = (char)('0' + n);
    b[1] = ' '; b[2] = 'I'; b[3] = 'M'; b[4] = 'A'; b[5] = 'G'; b[6] = 'E';
    b[7] = (char)(n > 1 ? 'S' : '.'); b[8] = 0;   /* (4.03c : « 1 IMAGE. », longueur paire : centré) */
    set_msg((u8)a ? "EN AVANCE DE" : "EN RETARD DE", b, 45);
    return 0;
}
u16 __fastcall__ serve_fb(u16 a)
{
    s16 vz = (s16)a;
    if (vz > 4) timing_f((u16)(1 | ((u16)((u8)(vz - 4) / 6) << 8)));
    else if (vz < -2) timing_f((u16)((u8)((u8)(-2 - vz) / 6) << 8));
    return 0;
}

/* ---------------------------------------------------------------------- */
/* (3.02) Coup de l'ordinateur : rend la croix (octet bas) et le bouton    */
/* (octet haut). a : joueur, et en octet haut sa probabilité de lob contre */
/* un volleyeur (style, IA adaptative).                                    */
/*  - direction : loin de l'adversaire (ou du trou, en double) ; parfois   */
/*    sans direction, au centre ou dans le corps (Normal, Expert) ;        */
/*  - smash : en angle court, vers la ligne de fond, ou (Normal, Expert)   */
/*    coupé, voire amorti contre un adversaire resté au fond ;             */
/*  - volée : amortie de volée contre un adversaire au fond, volée croisée */
/*    courte, ou volée à plat ;                                            */
/*  - fond de court : lob sur le volleyeur, amortie de l'intérieur du      */
/*    court, croisé court, à plat sur une balle courte (de l'intérieur),   */
/*    coupé de variation (armé : approche), à plat des styles puissants.   */
/* ---------------------------------------------------------------------- */
extern const u8 sty_lob[9], sty_drop[9], sty_slice[9];
extern const s8 sty_pow[9];
u16 __fastcall__ weak_pad(u16 a);   /* (3.47) aiweak.c, banque 22 (3.64 : 27) */
s16 iabs(s16 v);
u16 __fastcall__ ai_sig_f(u16 a);
u16 __fastcall__ ai_choose_f(u16 a)
{
    u8 p = (u8)a, lobp = (u8)(a >> 8), t = (u8)(p & 1), o = (u8)(t ^ 1);
    u8 lv = cfg.level[p], sty = char_style[cfg.chr[p]], pad, btn = PAD_A, r;
    s16 ox = PX(plx[o]), oy = PX(ply[o]), od, md;
    if (npl == 4) {
        /* viser l'adversaire du fond ou le trou entre les deux */
        ox = (PX(plx[o]) + PX(plx[o + 2])) >> 1;
        if (iabs(PX(ply[o + 2]) - NET_Y) > iabs(oy - NET_Y)) oy = PX(ply[o + 2]);
    }
    od = iabs(oy - NET_Y);                          /* adversaire : 0 au filet */
    md = iabs(PX(ply[p]) - NET_Y);                  /* ordinateur */
    if (ox > CENTER_X + 10) pad = PAD_LEFT;
    else if (ox < CENTER_X - 10) pad = PAD_RIGHT;
    else pad = (u8)(rand8() & 1 ? PAD_LEFT : PAD_RIGHT);
    if (lv && npl == 2) { r = (u8)far_call(22, (void *)weak_pad, (u16)(o | ((u16)lv << 8))); if (r) pad = r; }   /* (3.47) point faible (aiweak.c) */
    if (lv && rand8() < 32) pad = 0;                /* au centre, dans le corps : une fois sur huit */
    r = rand8();
    if (!bounces && bz > 24 * FP) {                 /* smash */
        if (lv && r < 40) { btn = PAD_B; if (od > 90 && r < 16) pad |= PAD_DOWN; }   /* coupé, ou amorti */
        else if (r < 110) pad |= PAD_DOWN;          /* en angle court */
        else if (r < 170) pad |= PAD_UP;            /* vers la ligne de fond */
        return (u16)(pad | (btn << 8));
    }
    if (!bounces && md < 50) {                      /* volée */
        if (lv && od > 90 && r < (u8)((sty_drop[sty] >> 1) + 24)) { btn = PAD_B; pad |= PAD_DOWN; }   /* amortie de volée */
        else if (r < 100) pad |= PAD_DOWN;          /* volée croisée courte */
        else if (lv && r < 180) pad |= PAD_UP;      /* volée à plat */
        return (u16)(pad | (btn << 8));
    }
    /* (3.65) coup signature de l'adversaire, en simple, une frappe sur 4 (aisig.c, banque 14 depuis la 4.00 ; le tirage ici : pas d'appel les autres fois ; en double, la trame la plus chargée, il faisait rattraper des images) */
    if (lv && npl == 2 && rand8() < 64) { u16 c = far_call(14, (void *)ai_sig_f, (u16)(p | ((od > 40) << 2) | ((od > 90) << 3) | ((u16)pad << 8))); if (c != 0xFFFF) return c; }
    if (lv && od < 50 && r < lobp) {
        btn = PAD_B; pad |= PAD_UP;                 /* lob sur le volleyeur */
    } else if (lv && od > 90 && md < 70 && rand8() < (u8)(sty_drop[sty] >> (lv >= 2 ? 0 : 2 - lv))) {
        btn = PAD_B; pad |= PAD_DOWN;               /* amortie (de l'intérieur du court) */
    } else if (lv && rand8() < (u8)(od < 50 ? 90 : 20)) {
        pad |= PAD_DOWN;                            /* croisé court : passing, ou sortir l'adversaire */
    } else if (lv && md < 70 && rand8() < 80) {
        pad |= PAD_UP;                              /* à plat sur une balle courte */
    } else if (rand8() < sty_slice[sty]) {
        btn = PAD_B;                                /* coupé de variation (armé : approche) */
    } else if (sty_pow[sty] > 4 && (rand8() & 3) == 0) {
        pad |= PAD_UP;                              /* frappe à plat */
    }
    return (u16)(pad | (btn << 8));
}

/* (3.03) pas vers la balle : step_to, dans le moteur (game.c) depuis la 3.11 */

/* (3.05) marque au sol : mk_set_f, banque 20 depuis la 3.69 (mkset.c) */
#pragma static-locals(pop)
