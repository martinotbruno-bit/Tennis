/* Royal Martinot — (3.65) parade (gmpar.c) : tuiles des ballons et des
   drapeaux, écrites à par_build (écran éteint) dans les deux tuiles de
   sprites libres pendant la parade : $FD ballon (corps de couleur 3, reflet
   1, ficelle 2), $FE drapeau (mât 2, toile 1, bande 3). Banque 23 (place).
   Leur dessin, les confettis et le balancement du bus : parxs.s. */
#pragma static-locals(off)
#include "app.h"
#include "gfx.h"
#include "comp.h"
#include "gmpar_cab.h"   /* (3.71) avant couvert de l'impériale */

static const u8 t_fd[32] = {
    0x3C, 0x7E, 0xFF, 0xFF, 0x7E, 0x3C, 0x18, 0x00,  0x3C, 0x5E, 0xBF, 0xFF, 0x7E, 0x3C, 0x18, 0x08,
    0x7E, 0x7E, 0x7E, 0x7E, 0x7C, 0x00, 0x00, 0x00,  0x80, 0x80, 0xFE, 0x80, 0x80, 0x80, 0x80, 0x80,
};
u16 __fastcall__ par_x_f(u16 a)
{
    u8 i;
    (void)a;
    vram_adr(0x1FD0);
    for (i = 0; i < 32; ++i) vram_put(t_fd[i]);
    vram_adr(0x1B20);                  /* (3.71) sprites $B2-$BA : l'avant couvert de l'impériale, le rehaussement arrière, la rambarde devant le champion */
    for (i = 0; i < 144; ++i) vram_put(p_cab[i]);
    return 0;
}


/* (3.71) sprites du bus, d : son rebond. L'avant couvert de l'impériale
   ($B2-$B7, 3 x 2) et le rehaussement arrière ($B8-$B9), juste après le
   champion (au plus 8 sprites par ligne en double) ; les pneus noirs : un
   carré noir (tuile $FF) derrière le décor, visible par l'anneau de
   couleur 0 de chaque roue (placés là aussi : derrière le décor, ils ne
   cachent rien) */
u16 __fastcall__ par_cab_f(u16 d16)
{
    u8 d = (u8)d16, k, x;
    for (k = 0; k < 6; ++k) spr1((u8)(48 + 134 + (k % 3) * 8), (u8)(130 - d + (k / 3) * 8), (u8)(0xB2 + k), 3);
    spr1(48 + 2, (u8)(130 - d), 0xB8, 3); spr1(48 + 2, (u8)(138 - d), 0xB9, 3);
    if (!c_dbl) { spr1(92, (u8)(137 - d), 0xBA, 3); spr1(100, (u8)(137 - d), 0xBA, 3); }
    for (k = 0; k < 4; ++k) {
        x = (u8)((k & 1 ? 164 : 76) + (k & 2) * 4);
        spr1(x, (u8)(169 - d), 0xFF, 0x23); spr1(x, (u8)(177 - d), 0xFF, 0x23);
    }
    return 0;
}
