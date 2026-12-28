/* Royal Martinot — (4.00) titre de l'écran de fin de set, « 1ER SET POUR
 * ALEX » (« 2E SET POUR MAYA/LOLA » en double), en or, centré sur la
 * longueur réelle du nom (setbreak_screen, screens.c ; avant : à places
 * fixes, décalé à droite avec un nom court). Banque 24. */
#include "gfx.h"
#include "game.h"
#include "rules.h"
#include "comp.h"

#pragma static-locals(push, off)
u16 __fastcall__ setb_title_f(u16 nm)
{
    const char *s = (const char *)nm;
    char *d = comp_l1;
    u8 n = 0;
    while (n < 5 && (sc_hist[n][0] | sc_hist[n][1])) ++n;
    *d++ = (char)('0' + n);
    *d++ = 'E';
    if (n == 1) *d++ = 'R';
    for (nm = 0; " SET POUR "[nm]; ++nm) *d++ = " SET POUR "[nm];
    while (*s) *d++ = *s++;
    *d = 0;
    txt_off = 0x40;
    txt_at((u8)((32 - (u8)(d - comp_l1)) >> 1), 5, comp_l1);
    txt_off = 0;
    return 0;
}
#pragma static-locals(pop)
