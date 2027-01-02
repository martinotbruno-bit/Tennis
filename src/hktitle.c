/* Royal Martinot — (4.00) vue d'arbitrage à l'échelle : place du titre
 * (BONNE / DEHORS / LIGNE) et de la distance (banque 24, appelée par
 * zoom4_build, highlight.c, après hawk_build_f). Dans la moitié de l'écran sans la balle, comme
 * avant, mais aussi à l'écart de la seconde ligne d'un angle (hawkbg.s) :
 * avant, dans un angle, le titre pouvait s'écrire sur la ligne. */
#include "gfx.h"

extern u8 hk_ax, hk_lw, hk_k2, hk_tx, hk_ty;
#pragma static-locals(push, off)        /* (pile : la RAM de cartouche est pleine) */
u16 __fastcall__ hk_title_f(u16 cen)
{
    u8 cx = (u8)cen, cy = (u8)(cen >> 8), l2 = (u8)(hk_k2 << 3), ty = (u8)(cy > 100 ? 40 : 176), tx = 128;
    if (!hk_ax) {
        /* ligne principale verticale : le titre du côté sans la balle ; la
           seconde ligne (horizontale) : au-dessus ou au-dessous */
        tx = (u8)(cx < 128 ? 192 : 64);
        if (hk_k2 < 32 && (u8)(l2 + hk_lw + 4) > ty && l2 < (u8)(ty + 24))
            ty = (u8)(l2 < 120 ? l2 + hk_lw + 8 : l2 - 28);
    } else if (hk_k2 < 32 && (u8)(l2 + hk_lw + 4) > 96 && l2 < 164)
        tx = (u8)(l2 < 128 ? 192 : 64);   /* (seconde ligne verticale au milieu : le titre à côté) */
    hk_tx = tx; hk_ty = ty;
    return 0;
}
#pragma static-locals(pop)
