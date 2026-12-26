/* (3.87) Réglages : pastille de la surface et vignette du lieu (banque 1 depuis la 3.88, avec screens.c) */
#include "runtime.h"
#include "game.h"
#include "app.h"
#include "gfx.h"

#pragma static-locals(off)

/* (déplacé de menuart.c puis d'extra2.c : place) */
/* Réglages : pastille de la couleur de la surface et vignette du lieu
   (16 x 8, palette de sprite 3 : blanc, couleur du lieu, or), devant leur
   valeur */
extern u8 opt_val[], vis[], nvis;
extern const unsigned char ball_base;
void menu_marks(void)
{
    static const u8 sc[6][3] = { { 0x27, 0x17, 0x37 }, { 0x1A, 0x0A, 0x2A }, { 0x21, 0x11, 0x31 },
                                 { 0x24, 0x14, 0x34 }, { 0x38, 0x28, 0x30 }, { 0x31, 0x21, 0x30 } };
    static const u8 ec[8] = { 0x2A, 0x2A, 0x10, 0x16, 0x35, 0x10, 0x27, 0x00 };
    u8 k, y, e;
    const u8 *c;
    for (k = 0; k < nvis; ++k) {
        y = (u8)((5 + ((u8)(17 - nvis) >> 1)) * 8 + k * 8 - 1);   /* (liste centrée, comme screens.c ; 3.95 : rangées 5 à 21) */
        if (vis[k] == 6) {              /* SURFACE */
            c = sc[opt_val[6] < 6 ? opt_val[6] : 0];
            if (pal_buf[25] != c[0]) { pal_buf[25] = c[0]; pal_buf[26] = c[1]; pal_buf[27] = c[2]; pal_dirty = 1; }
            spr1(110, y, (u8)(ball_base + 8), 2);
        }
        if (vis[k] == 7) {              /* LIEU */
            e = (u8)(opt_val[7] < 8 ? opt_val[7] : 0);
            if (pal_buf[30] != ec[e]) { pal_buf[30] = ec[e]; pal_dirty = 1; }
            spr1(104, y, (u8)(0x40 + e * 2), 3);
            spr1(112, y, (u8)(0x41 + e * 2), 3);
        }
    }
}
