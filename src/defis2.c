/* Royal Martinot — (3.62) défis : médailles du palmarès et défis réussis
   par un match (banque 23 ; la page DEFIS : defis.c, banque 25). */
#include "gfx.h"
#include "game.h"
#include "rules.h"

#pragma static-locals(off)

extern u8 sw_car[12];
/* médailles devant les défis réussis (palmares_sprites, train.c) : or
   (difficiles), argent ou bronze ; même médaille que la page des résultats */
extern u8 ball_base;
void defis_spr(void)
{
    u8 i;
    u16 m = sw_car[0] == 'C' ? (u16)(sw_car[9] | (sw_car[10] << 8)) : 0, b = 1;
    for (i = 0; i < 16; ++i, b <<= 1)
        if (m & b) spr1(9, (u8)((7 + i) * 8 - 1), (u8)(ball_base + 8), (u8)((0x5404 & b) ? 0 : (0xAA92 & b) ? 1 : 2));
}

/* défis réussis par le match qui s'achève (sv_after_match, stats.c ; d :
   double) : battre l'ordinateur (EXPERT, CHAMPION, sans double faute, en
   double, en 5 sets ; 3.62 : sans céder un set, après avoir perdu le
   premier) ; 3 aces, échange de 25 frappes, service canon, 5 coups
   parfaits ; (3.62) 10 aces, série de 10 points. Bits de sw_car[9] (bas)
   et sw_car[10] (haut). */
extern u8 st_brun;
void lm_rec(void);                       /* (3.86) derniers matchs (lastm.c, banque 25) */
u16 __fastcall__ defi_bits_f(u16 d)
{
    u8 lo = 0, hi = 0;
    bank_call(25, lm_rec);
    if (sc_winner == 0 && cfg.ctrl[1] == CTRL_CPU) {
        lo = (u8)(1 | (cfg.level[1] >= 2 ? 2 : 0) | (cfg.level[1] >= 3 ? 4 : 0) | (st_dfaults[0] ? 0 : 32));
        hi = (u8)((d ? 1 : 0) | (cfg.sets_to_win == 3 ? 8 : 0)
                  | (cfg.sets_to_win >= 2 && !sc_sets[1] ? 0x20 : 0)
                  | (sc_hist[0][1] > sc_hist[0][0] ? 0x40 : 0));
    }
    lo |= (u8)((st_aces[0] >= 3 ? 8 : 0) | (st_longest >= 25 ? 16 : 0) | (st_canon[0] ? 64 : 0) | (st_perf[0] >= 5 ? 128 : 0));
    hi |= (u8)((st_aces[0] >= 10 ? 0x10 : 0) | (st_brun >= 10 ? 0x80 : 0));
    return (u16)(lo | (hi << 8));
}
