/* Royal Martinot (3.71) : tremblement de l'écran après un coup parfait.
   Tout bouge d'un bloc : le court (défilement vertical : l'écran du
   dessous, le même, en miroir) et tous les sprites (joueurs, balle, ombres,
   messages). Décalage vers le bas, en pixels, selon les trames restantes
   (shk_t) : coup parfait, 4 trames (3, 0, 3, 0, game.c) ; coup parfait
   gagnant, 8 trames plus fortes (ptover.c). Appelé à chaque image par
   match_draw (mdraw.c). Banque 27, variables en RAM de cartouche. */
#include "game_int.h"

#pragma bss-name(push, "WBSS")
u8 shk_t, shk_big, shk_cur;
u8 shk_off;                  /* option TREMBLEMENT : NON (pick.c) ; gardée dans sw_view (stats.c) */
static u8 d, k, i;
#pragma bss-name(pop)
static const u8 shk_s[5] = { 0, 0, 3, 0, 3 };
static const u8 shk_b[9] = { 0, 0, 2, 0, 3, 1, 4, 0, 4 };

static void shake(void)
{
    d = 0;
    if (shk_t) { d = (shk_big ? shk_b : shk_s)[shk_t]; --shk_t; }
    scroll_y = d ? (u8)(240 - d) : 0; scroll_nt = d ? 2 : 0;
    i = 0;
    if (k) do { if (oam_buf[i] < 0xEF) oam_buf[i] += k; i += 4; } while (i);
}

/* sprites redessinés : décalage entier */
void shake_full(void)
{
    if (shk_off) shk_t = 0;
    k = shk_t ? (shk_big ? shk_b : shk_s)[shk_t] : 0;
    shk_cur = k;
    shake();
}

/* sprites gardés de la trame précédente (trame de frappe en double, gel) :
   seulement la différence avec le décalage déjà appliqué */
void shake_keep(void)
{
    if (shk_off) shk_t = 0;
    d = shk_t ? (shk_big ? shk_b : shk_s)[shk_t] : 0;
    k = (u8)(d - shk_cur);
    shk_cur = d;
    shake();
}
