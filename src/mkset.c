/* Royal Martinot — (3.05) marque au sol (option MARQUE), en banque 20
 * depuis la 3.69 (banque 29 pleine).
 *
 * À la fin d'un point dont le rebond décisif (premier rebond de la dernière
 * balle, dans le camp du receveur) est près d'une ligne - bonne à 10 px ou
 * moins de la ligne la plus proche, dehors à 6 px ou moins -, sa marque
 * reste au sol (dessinée par match_fx, extras.c) jusqu'à ce que le bandeau
 * du score disparaisse (3.06 ; au plus tard au lancer du service suivant).
 *
 * (3.69) La marque suit le verdict et la distance des zooms x 2 et x 4
 * (hl_bd : position exacte au 1/64 px, calculée à la fin du point) : son
 * bord est à la distance du bord de la balle à la ligne (au moins un pixel
 * d'écart pour une balle dehors ou bonne), et elle mord sur la ligne quand
 * la balle la touche. Avant, recalée sur des pixels entiers, une balle
 * dehors de 4 à 31 cm tombait au même endroit (deux pixels plus loin en
 * perspective), et une balle touchée glissait jusqu'à 3 px. */
#include "game_int.h"
#include "app.h"
#include "rules.h"
#include "court.h"
#include "gfx.h"
#pragma static-locals(push, off)

extern u8 opt_val[];
extern u8 hl_bx, hl_by, hl_bin, hl_bok;
extern u16 hl_bd;
extern u8 proj_x, proj_y;
#pragma zpsym("proj_x")
#pragma zpsym("proj_y")
void __fastcall__ proj2(u8 x, u8 y);           /* sprp.s */
u8 mk_on, mk_x, mk_y;                     /* (mk_on : 1 marque montrée, 2 et le bandeau du score déjà vu) */

/* marque : colonnes x - 2 à x + 1, rangées y - 1 à y (du point projeté) ;
   lignes : de fond, rangées TOP_BASE - 1 et TOP_BASE, BOT_BASE et
   BOT_BASE + 1 ; de côté, une colonne */
static u8 sx(u8 x, u8 y) { if (!persp) return x; proj2(x, y); return proj_x; }
static u8 sy(u8 x, u8 y) { if (!persp) return y; proj2(x, y); return proj_y; }

u16 __fastcall__ mk_set_f(u16 a)
{
    s16 x = hl_bx, y = hl_by, d, l = cfg.doubles ? IN_DL : IN_SL, r = cfg.doubles ? IN_DR : IN_SR;
    u16 bd = hl_bd;
    u8 k = (u8)(bd >> 14), g, lc, n, q, p, t;
    u8 recv = (u8)(hitter ^ 1);
    (void)a;
    mk_on = 0;
    if (!opt_val[26] || !hl_bok || cfg.demo) return 0;
    if ((u8)(y < NET_Y ? 1 : 0) != (u8)((recv ^ sc_swap) & 1)) return 0;   /* (balle restée dans le camp du frappeur : filet) */
    if (hl_bin) {
        d = x - l; if (r - x < d) d = r - x;
        if (y - IN_TOP < d) d = y - IN_TOP;
        if (IN_BOT - y < d) d = IN_BOT - y;
        if (b_serve) return 0;                      /* (service bon : les lignes du carré ne sont pas vérifiées ici) */
        if (d > 10) return 0;                       /* (3.07 : 10 px au lieu de 4 pour une balle bonne) */
    } else {
        d = 0;
        if (x < l) d = l - x; else if (x > r) d = x - r;
        if (y < IN_TOP) d += IN_TOP - y; else if (y > IN_BOT) d += y - IN_BOT;
        if (b_serve || d == 0 || d > 6) return 0;
    }
    l += BALL_R; r -= BALL_R;                       /* (colonnes des lignes de côté) */
    /* balle bonne qui touche une ligne (son disque la recouvre ; aussi
       celle qui n'est pas la plus proche, dans un coin) : la marque mord
       sur la ligne, sans bouger plus qu'il ne faut */
    if (hl_bin) {
        if (y < TOP_BASE - 1) y = TOP_BASE - 1; else if (y > TOP_BASE + 1 && y <= TOP_BASE + 3) y = TOP_BASE + 1;
        if (y > BOT_BASE + 2) y = BOT_BASE + 2; else if (y < BOT_BASE && y >= BOT_BASE - 2) y = BOT_BASE;
        if (x < l - 1) x = l - 1; else if (x > l + 2 && x <= l + 3) x = l + 2;
        if (x > r + 2) x = r + 2; else if (x < r - 1 && x >= r - 2) x = r - 1;
    }
    if (k) {
        /* écart du bord de la balle à la ligne, en pixels (1 px = 14,15 cm) ;
           au moins un pixel pour une balle dehors ou bonne. Visé à l'écran :
           la perspective resserre les colonnes et décale un peu les rangées
           hors des lignes de fond (ces lignes, elles, restent en place) */
        g = (u8)((bd & 0x400) ? 0 : (u8)(((bd & 0x3FF) * 9 + 64) >> 7));
        if (!g) g = 1;
        if (bd & 0x800) {
            /* ligne de fond : rangées lc et lc + 1 ; marque : q - 1 à q */
            lc = (u8)(y < NET_Y ? TOP_BASE - 1 : BOT_BASE);
            if (k == 2) { if (y < lc) y = lc; else if (y > lc + 2) y = lc + 2; p = lc; t = lc + 2; }
            else { p = t = (u8)((bd & 0x1000) ? lc + 3 + g : lc - 1 - g); y = p; }
            for (n = 0; n < 4; ++n) { q = sy((u8)x, (u8)y); if (q < p) ++y; else if (q > t) --y; else break; }
        } else {
            /* ligne de côté (une colonne, oblique en perspective) ; marque :
               colonnes q - 2 à q + 1 */
            lc = (u8)(x - l < r - x ? l : r);
            q = sx(lc, (u8)y);
            if (k == 2) { if (x < lc - 1) x = lc - 1; else if (x > lc + 2) x = lc + 2; p = q; t = q + 1; }   /* (colonnes de la ligne et ses voisines couvertes) */
            else { x = (bd & 0x1000) ? lc + 3 + g : lc - 2 - g; p = t = (u8)((bd & 0x1000) ? q + 3 + g : q - 2 - g); }
            for (n = 0; n < 4; ++n) { q = sx((u8)x, (u8)y); if (q < p) ++x; else if (q > t) --x; else break; }
        }
    }
    mk_x = (u8)x; mk_y = (u8)y; mk_on = 1;
    return 0;
}
#pragma static-locals(pop)
