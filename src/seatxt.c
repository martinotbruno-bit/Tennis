/* Royal Martinot — (3.94) saison mondiale, texte de l'écran de fin de
 * compétition (banque 2 ; appelé par career.c, car_end_text). */
#include <string.h>
#include "app.h"
#include "gfx.h"
#include "game.h"
#include "comp.h"
#include "stats.h"

#pragma static-locals(on)
#pragma bss-name(push, "MENUBUF")

extern u8 sw_car[12];
u16 __fastcall__ sea_f(u16 op);
#define SEA(op) far_call(6, (void *)sea_f, (op))
#define CAL(op) far_call(4, (void *)sea_cal_f, (op))
u16 __fastcall__ sea_cal_f(u16 op);
u16 __fastcall__ sea_txt2_f(u16 y);
#define fb comp_l1
static void fb_clear(u8 n) { u8 i; for (i = 0; i < n; ++i) fb[i] = ' '; fb[n] = 0; }
static void fb_put(u8 at, const char *s) { while (*s && at < 28) fb[at++] = *s++; }
static u8 fb_num(u8 at, u16 v)
{
    char d[6];
    u8 n = 0;
    do { d[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) fb[at++] = d[--n];
    return at;
}
static u8 fb_ord(u8 at, u16 v) { at = fb_num(at, v); fb[at++] = 'E'; if (v == 1) fb[at++] = 'R'; return at; }

/* écran de fin de compétition (rangées y et y + 1) : « MONDIAL : +400 PTS,
   57E », puis le rival (« RIVAL : TITOU (12E) ») ou, à la fin de l'année,
   le bilan (« SAISON 1 FINIE : 7E ! ») ; y + $100 : une seule ligne (podium :
   les points, ou le bilan en fin de saison) */
u16 __fastcall__ sea_end_f(u16 y)
{
    u16 g = (u16)(sw_car[6] | (sw_car[7] << 8)), e, r;
    u8 x, riv;
    const char *nm;
    if (!g) return 0;
    if (c_nh > 1) return far_call(7, (void *)sea_txt2_f, y);   /* (à deux : une ligne par joueur, seatxt2.c) */
    e = SEA(4);
    r = e ? e : SEA(2);
    fb_clear(28);
    if ((y >> 8) && e) {   /* (podium : une ligne ; fin de saison, le bilan) */
        fb_put(0, "SAISON "); x = fb_num(7, (u16)(CAL(5) - 1)); fb_put(x, " FINIE : ");
        x = fb_ord((u8)(x + 9), e); fb_put(x, " MONDIAL");
        txt_at(2, (u8)y, fb);
        return 0;
    }
    fb_put(0, "MONDIAL : +");
    x = fb_num(11, g); fb_put(x, " PTS, ");
    fb_ord((u8)(x + 6), r);
    txt_at(2, (u8)y, fb);
    if (y >> 8) return 0;
    fb_clear(28);
    if (e) {
        fb_put(0, "SAISON "); x = fb_num(7, (u16)(CAL(5) - 1)); fb_put(x, " FINIE : ");
        x = fb_ord((u8)(x + 9), e);
        if (e <= 10) fb_put(x, " !");
    } else {
        riv = (u8)SEA(3); nm = chr_nm(riv);
        fb_put(0, "RIVAL : "); fb_put(8, nm);
        x = (u8)(8 + strlen(nm)); fb[x + 1] = '(';
        x = fb_ord((u8)(x + 2), SEA(0x80 | riv)); fb[x] = ')';
    }
    txt_at(2, (u8)(y + 1), fb);
    return 0;
}
