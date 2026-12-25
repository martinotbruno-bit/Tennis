/* Royal Martinot — (3.94) saison mondiale à deux : texte de l'écran de fin
 * de compétition, une ligne par joueur (banque 7 ; appelé par seatxt.c).
 * « ALEX : +1600 PTS, 28E » ; à la fin de l'année « ALEX : SAISON FINIE, 8E ». */
#include <string.h>
#include "app.h"
#include "gfx.h"
#include "game.h"
#include "comp.h"
#include "stats.h"

#pragma static-locals(on)
#pragma bss-name(push, "MENUBUF")

extern u8 os_rk[4];
#pragma zpsym("os_rk")
u16 __fastcall__ sea_f(u16 op);
u16 __fastcall__ sea_gain_f(u16 a);
#define SEA(op) far_call(6, (void *)sea_f, (op))
#define CAL(op) far_call(4, (void *)sea_cal_f, (op))
u16 __fastcall__ sea_cal_f(u16 op);
#define fb comp_l1
static void fb_put(u8 at, const char *s) { while (*s && at < 28) fb[at++] = *s++; }
static u8 fb_num(u8 at, u16 v)
{
    char d[6];
    u8 n = 0;
    do { d[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) fb[at++] = d[--n];
    return at;
}
u16 __fastcall__ sea_txt2_f(u16 y)
{
    u16 e, v;
    u8 k, x;
    const char *nm;
    for (k = 0; k < 2; ++k) {
        for (x = 0; x < 28; ++x) fb[x] = ' ';
        fb[28] = 0;
        nm = chr_nm(c_pl[hum_e[k]]);
        fb_put(0, nm); x = (u8)strlen(nm); fb_put(x, " : ");
        x += 3;
        e = SEA(4 | (k << 8));
        if (e) { fb_put(x, "SAISON FINIE, "); x += 14; v = e; }
        else {
            fb[x] = '+';
            v = CAL(10) << 8;   /* (pas d'appel de banque dans les arguments d'un autre) */
            v = far_call(4, (void *)sea_gain_f, (u16)(os_rk[k] | v));
            x = fb_num((u8)(x + 1), v);
            fb_put(x, " PTS, "); x += 6; v = SEA(2 | (k << 8));
        }
        x = fb_num(x, v); fb[x++] = 'E'; if (v == 1) fb[x] = 'R';
        txt_at(2, (u8)((y >> 8) ? 5 + k + k : (u8)y + k), fb);   /* (podium : rangées 5 et 7, autour de « VAINQUEUR ! ») */
    }
    return 0;
}
