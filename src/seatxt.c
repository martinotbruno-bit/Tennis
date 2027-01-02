/* Royal Martinot — (3.94) saison mondiale, texte de l'écran de fin de
 * compétition (banque 24 depuis la 4.00 ; appelé par career.c, car_end_text). Un format pour
 * un ou deux joueurs (3.94b) :
 *   « MONDIAL : +1600 PTS, 28E » (à deux, le nom à la place de MONDIAL) ;
 *   « MONDIAL : +1600, RECORD 17E » quand le meilleur classement est battu ;
 *   « MONDIAL : SAISON FINIE, 8E » à la fin de l'année ;
 *   puis, hors du podium, « RIVAL : LOLA (17E) » (le personnage, ou l'autre
 *   joueur, juste devant).
 * y : rangée ; + $100 : podium (une ligne par joueur : y seul, ou à deux
 * les rangées 5 et 7, autour de « VAINQUEUR ! ») ; ailleurs, deux lignes par
 * joueur (seul : y et y + 1 ; à deux : y - 1 à y + 2). */
#include <string.h>
#include "app.h"
#include "gfx.h"
#include "game.h"
#include "comp.h"
#include "stats.h"

#pragma static-locals(on)
#pragma bss-name(push, "MENUBUF")

extern u8 sw_car[12], os_rk[4];
#pragma zpsym("os_rk")
u16 __fastcall__ sea_f(u16 op);
u16 __fastcall__ sea_cal_f(u16 op);
u16 __fastcall__ sea_gain_f(u16 a);
#define SEA(op) far_call(6, (void *)sea_f, (op))
#define CAL(op) far_call(4, (void *)sea_cal_f, (op))
#define fb comp_l1
static u8 x_;
static void put(const char *s) { while (*s && x_ < 28) fb[x_++] = *s++; }
static void num(u16 v)
{
    char d[6];
    u8 n = 0;
    do { d[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) fb[x_++] = d[--n];
}
static void ord(u16 v) { num(v); fb[x_++] = 'E'; if (v == 1) fb[x_++] = 'R'; }
static void clr(void) { for (x_ = 0; x_ < 28; ++x_) fb[x_] = ' '; fb[28] = 0; x_ = 0; }

u16 __fastcall__ sea_end_f(u16 y)
{
    u16 e, v;
    u8 k, n, r, rv;
    if (!(u8)(sw_car[6] | (sw_car[7] & 0x3F))) return 0;   /* (pas une étape de la saison mondiale ; bits 7, 6 : records ; 3.94c : (u8), sinon cc65 teste aussi X, l'octet haut de y) */
    n = (u8)(c_nh > 1 ? 2 : 1);
    for (k = 0; k < n; ++k) {
        clr();
        put(n > 1 ? chr_nm(c_hc[k]) : (const char *)"MONDIAL"); put(" : ");
        e = SEA(4 | (k << 8));
        if (e) { put("SAISON FINIE, "); v = e; }
        else {
            fb[x_++] = '+';
            v = CAL(10) << 8;   /* (pas d'appel de banque dans les arguments d'un autre) */
            num(far_call(4, (void *)sea_gain_f, (u16)((n > 1 ? os_rk[k] : c_rank) | v)));
            put((sw_car[7] & (0x80 >> k)) ? (const char *)", RECORD " : (const char *)" PTS, ");   /* (3.94b) meilleur classement battu */
            v = SEA(2 | (k << 8));
        }
        ord(v);
        r = (u8)y;
        if (n > 1) r = (u8)((y >> 8) ? 5 + k + k : r - 1 + k + k);
        if (y >> 8) { fb[x_] = 0; txt_at((u8)((32 - x_) >> 1), r, fb); continue; }   /* (4.00) podium : centrée, comme les autres lignes */
        txt_at(2, r, fb);
        if (e) continue;
        clr();   /* le rival */
        rv = (u8)SEA(3 | (k << 8));
        if (rv == 0xFE) { put(chr_nm(c_hc[k ^ 1])); v = SEA(2 | ((k ^ 1) << 8)); }
        else { put(chr_nm(rv)); v = SEA(0x80 | rv); }
        if (fb[x_ - 1] == ' ') --x_;   /* (noms complétés à 4 signes : « MAX ») */
        memmove(fb + 8, fb, x_); memcpy(fb, "RIVAL : ", 8); x_ += 10; fb[x_ - 1] = '(';
        ord(v); fb[x_] = ')';
        txt_at(2, (u8)(r + 1), fb);
    }
    return 0;
}
