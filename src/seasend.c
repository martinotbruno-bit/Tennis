/* Royal Martinot — (3.94) saison mondiale, fin d'une compétition (banque 7).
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
#define O_CAREER 25
u16 __fastcall__ sea_f(u16 op);
#define SEA(op) far_call(6, (void *)sea_f, (op))

void sea_comp_end(void)
{
    static const u8 base[9] = { 25, 100, 60, 35, 35, 18, 18, 18, 18 };   /* x 4 : 400 au vainqueur d'un OPEN */
    static const u8 tm[NCT] = { 4, 4, 6, 8, 4, 12, 12 };
    static const u8 lm[3] = { 2, 4, 6 };
    u16 g, p;
    u8 r, s = (u8)((sw_car[8] >> 1) & 7), y = (u8)(sw_car[8] >> 4);
    sw_car[6] = sw_car[7] = 0;
    if (!opt_val[O_CAREER] || c_dbl || c_type == CT_CUSTOM || sw_car[0] != 'C') { SEA(9); return; }
    g = (u16)((u16)(((u16)base[c_rank < 9 ? c_rank : 0] * 4 * tm[c_type] * lm[c_lvl < 3 ? c_lvl : 1]) >> 4) * (u8)SEA(8));
    p = (u16)(sw_car[1] | (sw_car[2] << 8));
    p = (u16)(p + g < p ? 0xFFFF : p + g);
    sw_car[1] = (u8)p; sw_car[2] = (u8)(p >> 8);
    sw_car[6] = (u8)g; sw_car[7] = (u8)(g >> 8);
    if (sw_car[3] < 255) ++sw_car[3];
    if (c_rank == 1 && sw_car[4] < 255) ++sw_car[4];
    r = (u8)SEA(7);
    if (!sw_car[5] || r < sw_car[5]) sw_car[5] = r;
    if (++s == 8) { s = 0; if (y < 15) ++y; p >>= 1; }
    sw_car[1] = (u8)p; sw_car[2] = (u8)(p >> 8);
    sw_car[8] = (u8)((sw_car[8] & 1) | (s << 1) | (y << 4));
    SEA(9);
}
