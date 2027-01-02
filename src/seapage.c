/* Royal Martinot — (3.94b) palmarès, page CLASSEMENT MONDIAL (banque 7) :
 * les 10 premiers (personnages classés, joueur 1, joueur 2 s'il a joué),
 * d'après leurs rangs vivants (season.c), puis le rang des joueurs hors
 * des 10. */
#include "app.h"
#include "gfx.h"
#include "game.h"
#include "comp.h"

#pragma static-locals(on)
#pragma bss-name(push, "MENUBUF")

extern u8 sw_car[12], sw_c2[5];
u16 __fastcall__ sea_f(u16 op);
#define N (NCHARS + 2)
/* (tout dans les tampons de texte de comp.c, libres au palmarès : MENUBUF
   est plein, et le tampon de menuart.c ne doit pas glisser sur les variables
   du générique ; comp_l2 : rangs 0 à 22, variables 24 à 31 ; comp_l1 :
   texte 0 à 23, chiffres 24 à 29) */
#define e_ (*(u8 *)(comp_l2 + 24))
#define x_ (*(u8 *)(comp_l2 + 25))
#define p_ (*(u8 *)(comp_l2 + 26))
#define row_ (*(u8 *)(comp_l2 + 27))
#define pt_ ((u16 *)(comp_l2 + 28))
#define rk ((u8 *)comp_l2)
#define b_ comp_l1
#define d_ (comp_l1 + 24)
static void num(u16 v)
{
    u8 n = 0;
    do { d_[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) b_[x_++] = d_[--n];
}
static void put(const char *s) { while (*s) b_[x_++] = *s++; }
static void show(void)
{
    while (x_ < 23) b_[x_++] = ' ';
    b_[23] = 0;
    txt_at(3, row_++, b_);
}
static const char * const jn[2] = { "JOUEUR 1", "JOUEUR 2" };
void sea_page(void)
{
    txt_at(3, 5, "CLASSEMENT MONDIAL");
    if (sw_car[0] != 'C' || !sw_car[3]) { txt_at(3, 7, "SAISON MONDIALE : PAS ENCORE"); return; }
    pt_[0] = (u16)(sw_car[1] | (sw_car[2] << 8));
    pt_[1] = (u16)(sw_c2[0] | (sw_c2[1] << 8));
    for (e_ = 0; e_ < N; ++e_)   /* (rangs vivants : season.c ; le joueur 2 s'il a joué) */
        rk[e_] = (u8)far_call(6, (void *)sea_f, e_ < NCHARS ? (u16)((e_ ? 0xC0 : 0x80) | e_) : (e_ == NCHARS || sw_c2[4]) ? (u16)(2 | ((e_ - NCHARS) << 8)) : 0x80 | 19);
    row_ = 7;
    for (p_ = 1; p_ <= 10; ++p_)
        for (e_ = 0; e_ < N; ++e_) {
            if (rk[e_] != p_ || row_ > 16) continue;
            rk[e_] = 0;   /* (montré) */
            x_ = 0; if (p_ < 10) b_[x_++] = ' ';
            num(p_); put(p_ == 1 ? "ER  " : "E   ");
            if (e_ < NCHARS) put(chr_nm(e_));
            else { put(jn[e_ - NCHARS]); put("  "); num(pt_[e_ - NCHARS]); put(" PTS"); }
            show();
        }
    row_ = 18;
    for (e_ = 0; e_ < 2; ++e_) {   /* les joueurs hors des 10 */
        if (!rk[NCHARS + e_]) continue;
        x_ = 0; put(jn[e_]); put(" : ");
        num(far_call(6, (void *)sea_f, (u16)(2 | (e_ << 8)))); put("E MONDIAL");
        show();
    }
}
