/* Royal Martinot — (3.94f) astuce de l'écran de présentation du match,
   banque 14 : rangées 25 et 26 (3.95), sous les conditions. Quand un humain joue,
   une fois sur 4, le rappel des touches à la place. Tirage : rand8 + compteur
   d'images (rand8 seul donnerait la même astuce à chaque allumage). Les 15
   astuces : tipsa.c, tipsb.c, tipsc.c (banques 8, 12, 9), écrites par
   tip_show (gfx_a.s, banque fixe). Appel : present_screen (screens.c). */
#include "app.h"
#include "game.h"
#include "gfx.h"

extern const char tips_a[], tips_b[], tips_c[];
void __fastcall__ tip_show(u8 code, const char *s);   /* (code : banque, numéro << 5) */

#pragma static-locals(push, off)   /* (4.00 : banque 29, WRAM pleine : variable sur la pile) */
u16 __fastcall__ tip_pick(u16 hum)
{
    u8 r = (u8)(rand8() + frame_cnt);
    if (hum && !(r & 3)) {
        txt_at(4, 25, "EN JEU : A LIFTÉ, B COUPÉ");
        txt_at(3, 26, "MAINTENIR : COUP PLUS FORT");
        return 0;
    }
    r >>= 2;
    while (r >= 15) r -= 15;   /* (sans « % » : la division de la bibliothèque irait en banque fixe, pleine) */
    if (r < 5) tip_show((u8)(24 | (r << 5)), tips_a);   /* (4.00 : tipsa.c en banque 24) */
    else if (r < 10) tip_show((u8)(12 | ((r - 5) << 5)), tips_b);
    else tip_show((u8)(9 | ((r - 10) << 5)), tips_c);
    return 0;
}
#pragma static-locals(pop)
