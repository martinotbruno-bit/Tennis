/* Royal Martinot — (3.19) lettres du zoom détourées (banque 18, place libre). */
#include "gfx.h"

/* (3.19) lettres du zoom : un contour noir d'un pixel autour de chaque
   lettre (pixels transparents voisins de la lettre -> couleur 1, noire dans
   la palette du titre), lisible sur les lignes blanches du court, la glace
   ou le sable, sans pavé. Tuiles
   relues dans le PPU (rendu coupé : construction du zoom). a : première
   tuile | table ($1000 : bit 8) | nombre << 9 (les seules tuiles des
   lettres : les voisines servent à d'autres sprites du match) */
#pragma static-locals(push, off)
u16 __fastcall__ box_tiles_f(u16 a)
{
    u8 b[16], mk[8], i, n = (u8)(a >> 9), t;
    u16 ad = ((u16)(u8)a << 4) | ((a & 0x100) ? 0x1000 : 0);
    for (; n; --n, ad += 16) {
        vram_adr(ad);
        i = *(volatile u8 *)0x2007;      /* (lecture à vide : tampon du PPU) */
        for (i = 0; i < 16; ++i) b[i] = *(volatile u8 *)0x2007;
        for (t = 0, i = 0; i < 16; ++i) t |= b[i];
        if (!t) continue;                 /* (tuile vide : pas une lettre) */
        /* contour : pixels voisins (8 directions) de la lettre, en couleur 1 */
        for (i = 0; i < 8; ++i) mk[i] = (u8)(b[i] | b[i + 8]);   /* (forme de la lettre) */
        for (i = 0; i < 8; ++i) {
            t = mk[i];
            if (i) t |= mk[i - 1];
            if (i < 7) t |= mk[i + 1];
            t |= (u8)((t << 1) | (t >> 1));
            b[i] |= (u8)(t & (u8)~mk[i]);  /* (plan 0 seul : couleur 1) */
        }
        vram_adr(ad);
        for (i = 0; i < 16; ++i) vram_put(b[i]);
    }
    return 0;
}
#pragma static-locals(pop)

