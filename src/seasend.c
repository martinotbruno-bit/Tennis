/* Royal Martinot — (3.94) saison mondiale, fin d'une compétition (banque 4).
 * Points de l'étape (catégorie : OPEN x 1, MASTERS x 2, CHELEM x 4), étape
 * suivante ; après la 8e, saison suivante, points divisés par 2. Le
 * classement : season.c (banque 6). */
#include "app.h"
#include "gfx.h"
#include "game.h"
#include "comp.h"
#include "stats.h"
#include "game_int.h"

#pragma static-locals(on)
#pragma bss-name(push, "MENUBUF")   /* (variables locales : zone des menus, libre hors du match) */

extern u8 sw_car[12];
extern u8 os_rk[4];
#pragma zpsym("os_rk")
#pragma bss-name(push, "SAVEP2")
u8 sw_c2[5];        /* (saison mondiale à deux) joueur 2 : points (2), contrôle, titres, meilleur rang */
#pragma bss-name(pop)
#define O_CAREER 25
u16 __fastcall__ sea_f(u16 op);
#define SEA(op) far_call(6, (void *)sea_f, (op))
#define O_COMP   11
#define O_SURF   6
/* calendrier : catégorie (1 OPEN, 2 MASTERS, 4 CHELEM) ; compétition,
   surface et lieu : sea_stage_f (seastage.c, banque 24, 3.99) */
static const u8 cal_c[8] = { 4, 1, 2, 1, 4, 4, 2, 4 };
/* 5 : numéro de la saison ;
   6 : étape ; 8 : sa catégorie ; 10 : catégorie de l'étape qui vient de finir */
u16 __fastcall__ sea_cal_f(u16 op)
{
    u8 s = (u8)((sw_car[8] >> 1) & 7);
    switch ((u8)op) {
    case 5: return (u16)((sw_car[8] >> 4) + 1);
    case 6: return s;
    case 8: return cal_c[s];
    }
    return cal_c[(s + 7) & 7];
}

/* points d'une étape : rang r (octet bas), catégorie (octet haut) */
u16 __fastcall__ sea_gain_f(u16 a)
{
    static const u8 base[9] = { 25, 100, 60, 35, 35, 18, 18, 18, 18 };   /* x 4 : 400 au vainqueur d'un OPEN */
    static const u8 tm[NCT] = { 4, 4, 6, 8, 4, 12, 12 };
    static const u8 lm[3] = { 2, 4, 6 };
    u8 r = (u8)a;
    return (u16)((u16)(((u16)base[r < 9 ? r : 0] * 4 * tm[c_type] * lm[c_lvl < 3 ? c_lvl : 1]) >> 4) * (u8)(a >> 8));
}
void sea_comp_end(void)
{
    u16 g, p;
    u8 r, k, n, *b, s = (u8)((sw_car[8] >> 1) & 7), y = (u8)(sw_car[8] >> 4);
    sw_car[6] = sw_car[7] = 0;
    if (!opt_val[O_CAREER] || c_dbl || c_type == CT_CUSTOM || sw_car[0] != 'C') { SEA(9); return; }
    SEA(9);   /* (contrôle du dossier du joueur 2) */
    sv.hist[0][0] |= (u8)(0x08 | (s << 4) | (y << 7));   /* (4.00) historique : étape de la saison (bit 3), son numéro (bits 4-6), parité de l'année (bit 7) ; calendrier, seastage.c ; sv_comp_end calcule la somme ensuite */
    if (++s == 8) { s = 0; if (y < 15) ++y; }
    n = (u8)(c_nh > 1 ? 2 : 1);
    for (k = 0; k < n; ++k) {
        b = k ? sw_c2 - 1 : sw_car;
        r = n > 1 ? os_rk[k] : c_rank;   /* (à deux : le rang de chacun) */
        g = sea_gain_f((u16)(r | (cal_c[s ? s - 1 : 7] << 8)));   /* (s : déjà l'étape suivante) */
        if (!k) { sw_car[6] = (u8)g; sw_car[7] = (u8)(g >> 8); if (sw_car[3] < 255) ++sw_car[3]; }
        p = (u16)(b[1] | (b[2] << 8));
        p = (u16)(p + g < p ? 0xFFFF : p + g);
        b[1] = (u8)p; b[2] = (u8)(p >> 8);
        if (r == 1 && b[4] < 255) ++b[4];
        SEA(9);
    }
    for (k = 0; k < n; ++k) {   /* (meilleur rang : les deux joueurs ont leurs points) */
        b = k ? sw_c2 - 1 : sw_car;
        r = (u8)SEA(7 | (k << 8));
        if (b[5] && r < b[5]) sw_car[7] |= (u8)(0x80 >> k);   /* (3.94b) meilleur classement battu (bit 7 : J1, bit 6 : J2 ; les points de l'étape tiennent sur 14 bits) */
        if (!b[5] || r < b[5]) b[5] = r;
    }
    for (k = 0; k < 2; ++k) {   /* (fin de l'année : points divisés par 2, pour les deux) */
        b = k ? sw_c2 - 1 : sw_car;
        if (!s) { p = (u16)((b[1] | (b[2] << 8)) >> 1); b[1] = (u8)p; b[2] = (u8)(p >> 8); }
    }
    sw_car[8] = (u8)((sw_car[8] & 1) | (s << 1) | (y << 4));
    SEA(9);
}
