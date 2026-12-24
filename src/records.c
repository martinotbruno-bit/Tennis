/* Royal Martinot — (3.47) records détaillés du palmarès (banque 21).
   Page 2 du palmarès, rangées 15 à 18 (menuart.c) : plus long échange,
   plus d'aces en un match, plus longue série de points gagnés, avec
   l'adversaire et le lieu du match (sw_rec, stats.c). */
#include "app.h"
#include "gfx.h"
#include "game.h"
#pragma static-locals(off)              /* (pile : pas de RAM fixe) */

/* « ECHANGE  25 MAYA  CHATEAU » : valeur, adversaire, lieu */
extern u8 sw_rec[12];
static const char * const rec_lbl[3] = { "ÉCHANGE", "ACES", "SÉRIE" };
static const char * const env_short[8] = { "STADE", "CLUB", "SALLE", "NUDISTE", "MARGAUX", "CHÂTEAU", "PARC", "RATODROME" };
void rec_rows(void)
{
    u8 k, v, y;
    char n[6];
    txt_at(3, 15, "RECORDS DE MATCH");
    for (k = 0; k < 3; ++k) {
        y = (u8)(16 + k);
        txt_at(3, y, rec_lbl[k]);
        v = sw_rec[1 + k * 3];
        n[0] = (char)(v >= 100 ? '0' + v / 100 : ' ');
        n[1] = (char)(v >= 10 ? '0' + (v / 10) % 10 : ' ');
        n[2] = (char)('0' + v % 10); n[3] = 0;
        if (v) txt_at(11, y, n); else txt_at(11, y, "  -");
        if (!v) continue;
        if (sw_rec[2 + k * 3] < NCHARS) { team_label(sw_rec[2 + k * 3], 255, n); txt_at(15, y, n); }
        if (sw_rec[3 + k * 3] < 8) txt_at(21, y, env_short[sw_rec[3 + k * 3]]);
    }
}

/* (3.47) spin_adj : passé en assembleur, spin_adj_a (aifast.s, banque fixe) */

