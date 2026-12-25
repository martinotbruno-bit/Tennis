/* Royal Martinot — (3.86) palmarès : les 5 derniers matchs (page 6) et les
   fiches des adversaires (pages 7 et 8 : style, rang mondial, votre bilan
   contre chacun) ; banque 25, comme la page DEFIS (defis.c).
   Les derniers matchs, bloc à part après tous les autres (SAVEH5, rien ne
   bouge) : 'L', 5 matchs de 6 octets (le plus récent en tête) :
   adversaire | victoire << 7, second adversaire (double ; 255 : simple),
   lieu | sets joués << 4, puis les 3 premiers sets (vos jeux << 4 | les
   siens) ; contrôle. Enregistrés par lm_rec (defi_bits_f, defis2.c), pour
   chaque match fini où l'équipe 1 est jouée par un humain. */
#include "gfx.h"
#include "game.h"
#include "rules.h"
STYLE_NAME_COPY;   /* (3.87) */

#pragma static-locals(off)

#define LM_N   5
#define LM_SZ  6
#pragma bss-name(push, "SAVEH5")
u8 sw_lm[2 + LM_N * LM_SZ];
#pragma bss-name(pop)
extern u8 sw_h2h[NCHARS + 2], pal_page;

static u8 lm_sum(void)
{
    u8 i, s = 0x6B;
    for (i = 0; i < 1 + LM_N * LM_SZ; ++i) s = (u8)(((s << 1) | (s >> 7)) ^ sw_lm[i]);
    return s;
}
static void lm_check(void)
{
    u8 i;
    if (sw_lm[0] != 'L' || sw_lm[1 + LM_N * LM_SZ] != lm_sum()) {
        for (i = 1; i < 1 + LM_N * LM_SZ; ++i) sw_lm[i] = 0xFF;   /* (255 : pas de match) */
        sw_lm[0] = 'L';
    }
}
void lm_rec(void)
{
    u8 i, n;
    lm_check();
    for (i = LM_N * LM_SZ; i > LM_SZ; --i) sw_lm[i] = sw_lm[i - LM_SZ];   /* (décalage d'un match) */
    n = (u8)(sc_sets[0] + sc_sets[1]);
    sw_lm[1] = (u8)(cfg.chr[1] | (sc_winner == 0 ? 0x80 : 0));
    sw_lm[2] = cfg.doubles ? cfg.chr[3] : 255;
    sw_lm[3] = (u8)(cfg.env | (n << 4));
    for (i = 0; i < 3; ++i) sw_lm[4 + i] = (u8)(i < n ? (sc_hist[i][0] << 4) | sc_hist[i][1] : 0);
    sw_lm[1 + LM_N * LM_SZ] = lm_sum();
}

/* rang mondial au niveau CHAMPION (screens.c, world_rank_f) */
static const u8 lm_rank[NCHARS] = { 3, 1, 5, 2, 8, 6, 4, 7, 11, 9, 14, 10, 12, 13, 15, 16, 0, 18, 17, 0, 0 };
#define lb comp_l1                        /* (RAM interne pleine : tampon des libellés de compétition) */
extern char comp_l1[32];
static void lm_num(u8 x, u8 y, u8 v, char suf)   /* (v < 100)*/
{
    u8 k = 0, t = 0;
    while (v >= 10) { v -= 10; ++t; }      /* (sans division : rien de plus en banque fixe) */
    if (t) lb[k++] = (char)('0' + t);
    lb[k++] = (char)('0' + v);
    lb[k++] = suf;
    lb[k] = 0;
    txt_at(x, y, lb);
}
void lm_build(void)
{
    u8 i, k, y, v, *e;   /* (i : aussi les victoires) */
    if (pal_page == 6) {
        txt_at(3, 5, "DERNIERS MATCHS");
        lm_check();
        for (i = 0, y = 7, e = &sw_lm[1]; i < LM_N; ++i, y += 3, e += LM_SZ) {
            if (e[0] == 0xFF) { if (!i) txt_at(3, 7, "AUCUN MATCH JOUÉ"); break; }
            txt_at(3, y, (e[0] & 0x80) ? "VICTOIRE CONTRE" : "DÉFAITE CONTRE");
            team_label((u8)(e[0] & 0x7F), e[1], lb); txt_at(19, y, lb);
            v = (u8)(e[2] >> 4);
            if (v > 3) {              /* (4 ou 5 sets, en 3 sets gagnants : les sets gagnés) */
                const char *q = "0 SETS À 0";
                v = (u8)('0' + v - 3);
                for (k = 0; q[k]; ++k) lb[k] = q[k];
                lb[k] = 0;
                lb[0] = (char)((e[0] & 0x80) ? '3' : v);
                lb[k - 1] = (char)((e[0] & 0x80) ? v : '3');
            } else {
                for (k = 0; k < v; ++k) {
                    lb[k * 4] = (char)('0' + (e[3 + k] >> 4)); lb[k * 4 + 1] = '-';
                    lb[k * 4 + 2] = (char)('0' + (e[3 + k] & 15)); lb[k * 4 + 3] = ' ';
                }
                lb[k * 4] = 0;
            }
            txt_at(5, (u8)(y + 1), lb);
            v = (u8)(e[2] & 15);
            if (v < NENV) txt_at(17, (u8)(y + 1), env_name[v]);
        }
        return;
    }
    k = (u8)(pal_page == 7 ? 0 : 11);
    txt_at(3, 5, pal_page == 7 ? "ADVERSAIRES 1/2" : "ADVERSAIRES 2/2");
    txt_at(2, 7, "NOM    STYLE         RANG V-D");   /* (3.90 : noms de 6 lettres ; 3.94c : colonnes séparées, « FOND DE COURT » ne touche plus le rang) */
    for (y = 8; k < (u8)(pal_page == 7 ? 11 : NCHARS); ++k, ++y) {
        team_label(k, 255, lb); txt_at(2, y, lb);
        txt_at(9, y, style_name[char_style[k]]);
        v = lm_rank[k];
        if (!v) txt_at(24, y, "-");        /* (3.94c : pas classé, Margaux, Papi, Titou ; avant : 10E) */
        else if (v == 1) txt_at(23, y, "1ER"); else lm_num(23, y, v, 'E');
        v = sw_h2h[0] == 'H' ? sw_h2h[1 + k] : 0;
        if (!v) { txt_at(29, y, "-"); continue; }
        i = (u8)(v >> 4);                  /* victoires-défaites */
        lm_num(27, y, i, '-');
        lm_num((u8)(i >= 10 ? 30 : 29), y, (u8)(v & 15), 0);
    }
    txt_at(2, 21, "V-D : VOS VICTOIRES-DÉFAITES");
    txt_at(2, 22, "EN SIMPLE CONTRE LA CONSOLE");
}
