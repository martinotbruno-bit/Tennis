/* Royal Martinot — (3.22) vue d'arbitrage à l'échelle (banque 6). */
#include "gfx.h"

/* (3.22) vue d'arbitrage à l'échelle (second temps du zoom des balles
   limites, highlight.c : zoom4_build ; banque 6, place libre). Avant, l'image du court agrandie
   4 fois : lignes de 1 ou 2 px du court (14 ou 28 cm), trace de 2 px de
   rayon (balle de 57 cm), loin des vraies tailles et de la distance
   annoncée. Ici, tout est dessiné à la même échelle, S px par cm (3, ou 2
   puis 1 quand l'écart est grand) : ligne de 5 cm, balle de 6,7 cm, écart
   entre le bord de la balle et la ligne égal à la distance annoncée (hl_sbd,
   palbank.c : bit 11 ligne horizontale, bit 12 balle à droite / en bas).
   Balle touchée : elle mord sur la ligne dans la même proportion qu'au
   jeu (de bord contre bord jusqu'à la ligne entièrement couverte).
   Fond (écran 1, tuiles 0 à 2 en $0000) : surface (couleur 1), ligne
   (couleur 2), tuile mixte du bord de la ligne. Balle : 3 x 3 tuiles en
   $1000 (40 à 48), disque à contour sombre (palette 3 des sprites).
   a : palette du fond. Rend le centre de la balle (x | y << 8). */
extern u16 hl_sbd;
#define HK_L 120                        /* bord gauche (ou haut) de la ligne */
#pragma static-locals(push, off)
u16 __fastcall__ hawk_build_f(u16 a)
{
    u8 b[16], k = (u8)(hl_sbd >> 14), ax = (u8)((hl_sbd >> 11) & 1), sd = (u8)((hl_sbd >> 12) & 1);
    u8 S, lw, m, i, j, x, y, c0, c1;
    u16 v = hl_sbd & 0x3FF, g10, r10, cen, d2, ri, ro;
    s8 dx, dy;
    /* échelle : l'écart et la balle doivent tenir à côté de la ligne */
    c0 = (u8)((hl_sbd & 0x400) || k == 2 ? 0 : (v > 250 ? 250 : v));   /* (cm entiers ; mm : 0) */
    S = c0 <= 27 ? 3 : c0 <= 45 ? 2 : 1;
    lw = (u8)(5 * S);
    r10 = (u16)(S * 67 / 2);            /* rayon (1/10 px) : 3,35 cm */
    if (k == 2) {
        /* touchée : même part de la ligne recouverte qu'au jeu. v : de
           combien le bord de la balle a passé le bord intérieur de la ligne
           (1/64 px ; ligne de w px, balle de 2 px de rayon). p : centre de
           la balle par rapport au milieu de la ligne (> 0 : vers l'extérieur).
           Bord de la balle dans la ligne : même profondeur, en part de la
           ligne ; ligne entièrement couverte : centre entre le milieu de la
           ligne et l'écart r - lw / 2, en proportion. */
        s16 p64 = (s16)v - 128 - ((hl_sbd & 0x400) ? 64 : 32), pr;
        u16 a64 = (u16)(p64 < 0 ? -p64 : p64), h64 = (hl_sbd & 0x400) ? 64 : 32, lim = 128 - h64;
        if (a64 >= lim) pr = (s16)((25 * S + r10) - ((h64 + 128 - a64) * (50 * S)) / (h64 * 2));
        else pr = (s16)((a64 * (r10 - 25 * S)) / lim);
        if (p64 < 0) pr = -pr;
        cen = (u16)(HK_L * 10 + 25 * S + (sd ? -pr : pr));
    } else {
        g10 = (u16)((hl_sbd & 0x400) ? v * S : v * 10 * S);
        cen = sd ? (u16)((HK_L + lw) * 10 + g10 + r10) : (u16)(HK_L * 10 - g10 - r10);
    }
    cen = (u16)((cen + 5) / 10);
    /* tuiles du fond : surface, ligne, bord (m px de ligne) */
    m = (u8)(lw & 7);
    vram_adr(0x0000);
    for (i = 0; i < 8; ++i) vram_put(0xFF); for (i = 0; i < 8; ++i) vram_put(0);
    for (i = 0; i < 8; ++i) vram_put(0); for (i = 0; i < 8; ++i) vram_put(0xFF);
    if (ax) { for (i = 0; i < 8; ++i) { b[i] = (u8)(i < m ? 0 : 0xFF); b[i + 8] = (u8)~b[i]; } }
    else { x = (u8)(0xFF00 >> m); for (i = 0; i < 8; ++i) { b[i] = (u8)~x; b[i + 8] = x; } }
    for (i = 0; i < 16; ++i) vram_put(b[i]);
    /* écran 1 : la ligne en colonne (ou rangée) 15 et 16 */
    c0 = (u8)(lw >= 8 ? 1 : 2); c1 = (u8)(lw >= 8 && m ? 2 : 0);
    vram_adr(0x2400);
    for (y = 0; y < 30; ++y)
        for (x = 0; x < 32; ++x) {
            j = ax ? y : x;
            vram_put(j == HK_L / 8 ? c0 : j == HK_L / 8 + 1 ? c1 : 0);
        }
    vram_fill((u8)((a & 3) * 0x55), 64);
    /* balle : disque de rayon r (pixels de 24 x 24 centrés sur 12, 12 ;
       distances en demi-pixels) */
    ri = (u16)(r10 - 10); ri = (u16)(ri * ri); ro = (u16)(r10 * r10);
    vram_adr(0x1000 + (40 << 4));
    for (j = 0; j < 9; ++j) {
        for (i = 0; i < 16; ++i) b[i] = 0;
        for (y = 0; y < 8; ++y) {
            dy = (s8)(((j / 3) * 8 + y) * 2 - 23);
            for (x = 0; x < 8; ++x) {
                dx = (s8)(((j % 3) * 8 + x) * 2 - 23);
                d2 = (u16)((s16)dx * dx + (s16)dy * dy) * 25;
                if (d2 > ro) continue;
                if (d2 > ri) b[y + 8] |= (u8)(0x80 >> x);   /* contour (couleur 2) */
                else b[y] |= (u8)(0x80 >> x);               /* balle (couleur 1) */
            }
        }
        for (i = 0; i < 16; ++i) vram_put(b[i]);
    }
    return ax ? (u16)(128 | (cen << 8)) : (u16)(cen | (120 << 8));
}
#pragma static-locals(pop)

