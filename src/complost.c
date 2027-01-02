/* Royal Martinot — (3.87) écran d'une compétition perdue : trophées,
 * consigne et points de la carrière (venu de comp.c, banque 5, pleine ;
 * banque 15, puis 6 en 3.98). Appelé par far_call depuis screens.c. */
#include "app.h"
#include "gfx.h"
#include "comp.h"

u16 __fastcall__ car_end_text(u16 row);   /* career.c */
void parc_lost(void);
u8 __fastcall__ comp_lost(u8 a)
{
    bank_call(13, parc_lost);   /* (3.97) le parcours, rangées 11 à 16, et « A : RETOUR AU TITRE » (palm3.s) */
    txt_at(5, 21, "TROPHÉES :");
    num2(comp_l2, c_trophies); comp_l2[2] = 0;
    txt_at(16, 21, comp_l2);
    far_call(BANK_CAR, (void *)car_end_text, 23);
    return a;
}
