/* Royal Martinot (3.65) : coup signature de chaque adversaire (banque 23).
   Une frappe de fond sur 4 (hors Facile), l'ordinateur joue « son » coup :
   1 croisé court, 2 à plat, 3 coupé, 4 lob, 5 amortie, 6 dans le corps.
   Appelé par ai_choose_f (play2.c) : a = joueur | adversaire à plus de 40 px
   du filet (bit 2) | à plus de 90 px (bit 3) | croix proposée (octet haut).
   Rend la croix et le bouton, ou 0xFFFF pour laisser le choix ordinaire. */
#pragma static-locals(off)
#include "game_int.h"
#include "app.h"
#include "gfx.h"

static const u8 char_sig[NCHARS] = { 2, 3, 2, 0, 4, 1, 5, 6, 1, 3, 4, 2, 6, 1, 5, 0, 5, 1, 3, 4, 5 };

u16 __fastcall__ ai_sig_f(u16 a)
{
    u8 pad = (u8)(a >> 8);
    if (rand8() >= 64) return 0xFFFF;
    switch (char_sig[cfg.chr[a & 3]]) {
    case 1: return (u16)(pad | PAD_DOWN | (PAD_A << 8));
    case 2: return (u16)(pad | PAD_UP | (PAD_A << 8));
    case 3: return (u16)(pad | (PAD_B << 8));
    case 4: if (a & 4) return (u16)(pad | PAD_UP | (PAD_B << 8)); break;
    case 5: if (a & 8) return (u16)(pad | PAD_DOWN | (PAD_B << 8)); break;
    case 6: return (u16)(PAD_A << 8);
    }
    return 0xFFFF;
}
