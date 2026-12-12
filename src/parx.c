/* Royal Martinot — (3.65) parade (gmpar.c) : ballons, drapeaux, bus qui se
   balance. Banque 23 (place).
   - a = 0xFFFF (par_build, écran éteint) : dessine les deux tuiles de
     sprites libres pendant la parade : $FD ballon (corps de couleur 3,
     reflet 1, ficelle 2), $FE drapeau (mât 2, toile 1, bande 3) ;
   - sinon (par_tick, a = trame) : cinq ballons lâchés par le public, qui
     montent en ondulant et suivent les immeubles ; quatre supporters du
     premier plan agitent un drapeau (ils suivent la rue, 2 px par trame) ;
     le bus se balance d'un pixel (défilement de sa bande, fly_x[0]).
   Rend le décalage du bus, que gmpar.c retranche aux sprites du champion. */
#pragma static-locals(off)
#include "app.h"
#include "gfx.h"
#include "assets.h"

extern u8 fly_x[2];
#pragma zpsym("fly_x")
static const u8 t_fd[32] = {
    0x3C, 0x7E, 0xFF, 0xFF, 0x7E, 0x3C, 0x18, 0x00,  0x3C, 0x5E, 0xBF, 0xFF, 0x7E, 0x3C, 0x18, 0x08,
    0x7E, 0x7E, 0x7E, 0x7E, 0x7C, 0x00, 0x00, 0x00,  0x80, 0x80, 0xFE, 0x80, 0x80, 0x80, 0x80, 0x80,
};
static const u8 sway_t[8] = { 0, 0, 1, 1, 1, 1, 0, 0 };
u16 __fastcall__ par_x_f(u16 a)
{
    u8 i, x, y, t = (u8)a, s;
    if (a == 0xFFFF) {
        vram_adr(0x1FD0);
        for (i = 0; i < 32; ++i) vram_put(t_fd[i]);
        return 0;
    }
    /* ballons : montée de 1 px toutes les 2 trames, cycle de 256 trames,
       chacun décalé ; ondulation de 1 px */
    for (i = 0; i < 5; ++i) {
        y = (u8)(180 - (u8)((u8)(a >> 1) + i * 51));
        if (y >= 180 || y < 8) continue;
        x = (u8)(i * 53 + 20 - (u8)(a >> 1) + ((y >> 4) & 1));
        spr1(x, y, 0xFD, (u8)(2 + (i & 1)));
    }
    /* drapeaux : 4 supporters espacés de 64 px, au-dessus des têtes du
       premier plan ; le drapeau monte et descend avec le bras */
    for (i = 0; i < 4; ++i) {
        x = (u8)(i * 64 + 24 - (t << 1));
        y = (u8)(200 - (((t >> 3) + i) & 1) * 2);
        spr1(x, y, 0xFE, (u8)(i & 1 ? 3 : 2));
    }
    /* confettis tombés des fenêtres (ils suivent les immeubles ; avant la
       3.65 dans gmpar.c) */
    for (i = 0, s = t; i < 12; ++i, s += 21) {
        y = (u8)(s + (u8)(a >> (i & 1)) + i * 19);
        if (y >= 176) continue;
        x = (u8)(i * 37 + 16 - t + (((a >> 3) + i) & 3));
        spr1(x, (u8)(y + 24), confetti_tile, (u8)((i & 1 ? 3 : 2) | ((i & 6) << 5)));
    }
    s = sway_t[(t >> 3) & 7];
    fly_x[0] = s;
    return s;
}
