/* Royal Martinot — (3.65) parade (gmpar.c) : tuiles des ballons et des
   drapeaux, écrites à par_build (écran éteint) dans les deux tuiles de
   sprites libres pendant la parade : $FD ballon (corps de couleur 3, reflet
   1, ficelle 2), $FE drapeau (mât 2, toile 1, bande 3). Banque 23 (place).
   Leur dessin, les confettis et le balancement du bus : parxs.s. */
#pragma static-locals(off)
#include "app.h"
#include "gfx.h"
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


/* (3.71) sprites du bus (avant couvert, rehaussement arrière, rambarde,
   pneus noirs) : par_cab_f, en assembleur (parxs.s) : en C, la parade ne
   tenait plus dans une trame */
