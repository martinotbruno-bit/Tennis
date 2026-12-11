/* Royal Martinot — (3.58) la une du journal : la colonne de l'article
   (vainqueur, compétition, adversaire de la finale, score des sets s'il est
   connu, aces, coups gagnants), une ligne par trame avant le choc, appelée
   par news_tick (gmnews2.c, banque 22). Banque 25 (place). */
#include "app.h"
#include "gfx.h"
#include "game.h"
#include "comp.h"
#include "rules.h"

#pragma static-locals(off)   /* (la RAM de travail est pleine : variables locales sur la pile) */

extern u8 zb_nt[240];
typedef struct {
    u8 nl;          /* (comme gmnews.c et gmnews2.c) */
    u8 lc[40];
    u8 d[16];
    char b[24];
    u8 ar;          /* rangée de l'article */
} NS;
#define G ((NS *)zb_nt)

/* ajoute s à b (à partir de k) ; renvoie la fin */
static u8 cat(u8 k, const char *s)
{
    char *b = G->b;
    while (*s) b[k++] = *s++;
    b[k] = 0;
    return k;
}
static u8 num(u8 k, u8 v)
{
    char *b = G->b;
    if (v >= 100) { b[k++] = (char)('0' + v / 100); v %= 100; b[k++] = (char)('0' + v / 10); }
    else if (v >= 10) b[k++] = (char)('0' + v / 10);
    b[k++] = (char)('0' + v % 10);
    b[k] = 0;
    return k;
}
/* (3.58) la colonne de l'article, une ligne par trame avant le choc (page
   noire) : le vainqueur, la compétition, l'adversaire de la finale, le
   score des sets s'il est connu, aces et coups gagnants ; lignes aérées */
u16 __fastcall__ news_col_f(u16 a)
{
    u8 j = (u8)a;
    u8 k = 0, i, n, o = c_pod[1];
    if (j == 0) G->ar = 10;
    switch (j) {
    case 0: k = cat(0, char_name[c_pl[0]]); break;
    case 1: if (c_dbl) { ++G->ar; k = cat(cat(0, "ET "), char_name[c_pl2[0]]); } break;
    case 2: ++G->ar; k = cat(0, c_dbl ? "REMPORTENT LE" : "REMPORTE LE"); break;
    case 3: ++G->ar; k = cat(0, c_type == CT_GRAND ? "GRAND MARTINOT" : "MARTINWORLD TOUR"); break;
    case 4: G->ar += 2; k = cat(0, "FINALE CONTRE"); break;
    case 5: ++G->ar; k = cat(0, char_name[c_pl[o]]); break;
    case 6: if (c_dbl) { ++G->ar; k = cat(cat(0, "ET "), char_name[c_pl2[o]]); } ++G->ar; break;
    case 7: case 8:
        n = (u8)(sc_sets[0] + sc_sets[1]);
        if (n > MAX_SETS) n = MAX_SETS;
        for (i = (u8)(j == 7 ? 0 : 3); i < n && i < (u8)(j == 7 ? 3 : MAX_SETS); ++i) {
            if (k) G->b[k++] = ' ';
            k = num(cat(num(k, sc_hist[i][0]), "-"), sc_hist[i][1]);
        }
        if (k) ++G->ar;
        break;
    case 9: if (G->ar < 19) G->ar = 19; ++G->ar; k = num(cat(0, "ACES : "), st_aces[0]); break;
    default: ++G->ar; k = num(cat(0, "GAGNANTS : "), st_winners[0]); break;
    }
    if (k) vbuf_text(15, G->ar, G->b, k);
    return 0;
}

/* (3.62, déplacé de gmnews2.c : place dans la banque 22) */
/* (3.58) l'article du bas de la page, posé avant le choc (page encore noire) */
static const char * const n_art[5] = {
    "LA FOULE EN DELIRE",
    "DES MILLIERS DE SUPPORTERS",
    "ONT ACCLAME LE CHAMPION LORS",
    "DE LA PARADE EN VILLE. UNE",
    "JOURNEE QUI RESTERA GRAVEE.",
};
static u8 slen(const char *s)
{
    u8 n = 0;
    while (s[n]) ++n;
    return n;
}
u16 __fastcall__ news_art_f(u16 i)
{
    vbuf_text(2, (u8)(24 + i), n_art[i], slen(n_art[i]));
    return 0;
}
