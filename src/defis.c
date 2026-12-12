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
    "ECHANGE DE 25 FRAPPES", "GAGNER SANS DOUBLE FAUTE", "UN SERVICE CANON", "5 COUPS PARFAITS",
    "GAGNER EN DOUBLE", "GAGNER UNE COMPETITION", "LE GRAND MARTINOT", "GAGNER EN 5 SETS",
    "10 ACES DANS UN MATCH", "GAGNER SANS CEDER UN SET", "REMONTER UN SET PERDU", "SERIE DE 10 POINTS" };
void defis_build(void)
{
    u8 i, n = 0;
    u16 m = sw_car[0] == 'C' ? (u16)(sw_car[9] | (sw_car[10] << 8)) : 0;
    char b[6];
    txt_at(3, 5, "DEFIS");
    for (i = 0; i < 16; ++i) {
        txt_at(3, (u8)(7 + i), defi_txt[i]);
        if ((m >> i) & 1) { txt_at(28, (u8)(7 + i), "OK"); ++n; }
        else txt_at(29, (u8)(7 + i), "-");
    }
    b[0] = (char)(n >= 10 ? '1' : ' '); b[1] = (char)('0' + n % 10); b[2] = '/'; b[3] = '1'; b[4] = '6'; b[5] = 0;
    txt_at(17, 5, "REUSSIS :"); txt_at(26, 5, b);
}

