/* Royal Martinot — (3.65) la une du journal : l'article du bas (gmnews2.c,
   news_tick). Banque 23 (avant : gmnews3.c, banque 25). */
#include "app.h"
#include "gfx.h"
#include "game.h"
#include "comp.h"
#include "rules.h"

#pragma static-locals(off)

/* (3.62, déplacé de gmnews2.c : place dans la banque 22) */
/* (3.58) l'article du bas de la page, posé avant le choc (page encore noire).
   (3.65) Sa première ligne dépend du score réel de la finale, la dernière
   donne la date : démonstration (aucun set perdu, 2 jeux au plus concédés
   par set), sans perdre un set, au bout du suspense (set décisif), au jeu
   décisif (un set à 7-6), sinon la foule en délire. */
static const char * const n_art[4] = {   /* (3.98) 4 lignes, rangées 24 à 27 : la 28 est coupée sur mini NES */
    "LA FOULE EN DÉLIRE !",
    "DES MILLIERS DE SUPPORTERS",
    "ONT FÊTÉ LE CHAMPION, CE",
    "LUNDI 8 SEPTEMBRE.",
};
static const char * const n_head[4] = {
    "UNE DÉMONSTRATION !", "SANS PERDRE UN SET !", "AU BOUT DU SUSPENSE !", "AU BOUT DU JEU DÉCISIF !",
};
static u8 slen(const char *s)
{
    u8 n = 0;
    while (s[n]) ++n;
    return n;
}
static const char *head(void)
{
    u8 w = (u8)(sc_sets[0] >= sc_sets[1] ? 0 : 1), n = (u8)(sc_sets[0] + sc_sets[1]), i, big = 1, tb = 0;
    if (!n) return n_art[0];
    if (n > MAX_SETS) n = MAX_SETS;
    for (i = 0; i < n; ++i) {
        if (sc_hist[i][w ^ 1] > 2) big = 0;
        if (sc_hist[i][0] + sc_hist[i][1] == 13) tb = 1;
    }
    if (!sc_sets[w ^ 1]) return n_head[big ? 0 : 1];
    if (sc_sets[w ^ 1] + 1 == sc_sets[w]) return n_head[2];
    return tb ? n_head[3] : n_art[0];
}
u16 __fastcall__ sea_news_f(u16 i);
u16 __fastcall__ news_art_f(u16 i)
{
    const char *s;
    if (i && far_call(25, (void *)sea_news_f, i)) return 0;
    if (i == 4) return 0;   /* (3.98 : 4 lignes) */
    s = n_art[i];   /* (3.94b) saison mondiale : points, rang, étape (seanews.s) */
    if (i == 0) s = head();
    else if (i == 3 && c_type != CT_GRAND) s = "DIMANCHE 23 NOVEMBRE.";
    vbuf_text(2, (u8)(24 + i), s, slen(s));
    return 0;
}
