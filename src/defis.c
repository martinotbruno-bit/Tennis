/* Royal Martinot — (3.16) palmarès, page DEFIS (menuart.c, palmares_build) ;
   banque 25 depuis la 3.62 (banque 29 pleine). Les 16 défis (3.62 : 4 de
   plus), réussis (OK) ou non, et leur nombre (bits de sw_car[9], sw_car[10],
   validés par sv_after_match et la fin des compétitions, stats.c). Une
   médaille (sprite, palmares_sprites, train.c) devant chaque défi réussi :
   or, argent ou bronze selon sa difficulté. */
#include "gfx.h"

#pragma static-locals(off)

extern u8 sw_car[12];
static const char * const defi_txt[16] = {
    "GAGNER UN MATCH", "BATTRE L'EXPERT", "BATTRE LE CHAMPION", "3 ACES DANS UN MATCH",
    "ÉCHANGE DE 25 FRAPPES", "GAGNER SANS DOUBLE FAUTE", "UN SERVICE CANON", "5 COUPS PARFAITS",
    "GAGNER EN DOUBLE", "GAGNER UNE COMPÉTITION", "LE GRAND RATINOT", "GAGNER EN 5 SETS",
    "10 ACES DANS UN MATCH", "GAGNER SANS CÉDER UN SET", "REMONTER UN SET PERDU", "SÉRIE DE 10 POINTS" };
extern u8 pal_page;
void lm_build(void);                 /* (3.86) pages 6 à 8 (lastm.c) */
void suc_page(void);
void pers_page(void);
void cal_page(void);   /* (4.00, seastage.c, banque 24) */
void defis_build(void)
{
    u8 i, n = 0;
    u16 m = sw_car[0] == 'C' ? (u16)(sw_car[9] | (sw_car[10] << 8)) : 0;
    char b[6];
    if (pal_page == 10) { bank_call(29, suc_page); return; }   /* (3.95) DÉFIS 2/2 (succes2.s) */
    if (pal_page == 11) { bank_call(10, pers_page); return; }  /* (3.95) PERSONNAGES (succes.s) */
    if (pal_page == 14) { bank_call(24, cal_page); return; }   /* (4.00) CALENDRIER de la saison mondiale (seastage.c) */
    if (pal_page >= 6) { lm_build(); return; }
    txt_at(3, 5, "DÉFIS 1/3");
    for (i = 0; i < 16; ++i) {
        txt_at(3, (u8)(7 + i), defi_txt[i]);
        if ((m >> i) & 1) { txt_at(28, (u8)(7 + i), "OK"); ++n; }
        else txt_at(29, (u8)(7 + i), "-");
    }
    b[0] = (char)(n >= 10 ? '1' : ' '); b[1] = (char)('0' + n % 10); b[2] = '/'; b[3] = '1'; b[4] = '6'; b[5] = 0;
    txt_at(17, 5, "RÉUSSIS :"); txt_at(26, 5, b);
}

