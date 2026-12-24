/* Royal Martinot — (3.87) écran d'une compétition perdue : trophées,
 * consigne et points de la carrière (venu de comp.c, banque 5, pleine ;
 * banque 15). Appelé par far_call depuis screens.c. */
#include "app.h"
#include "gfx.h"
#include "comp.h"

u16 __fastcall__ car_end_text(u16 row);   /* career.c */
u8 __fastcall__ comp_lost(u8 a)
{
    txt_at(5, 21, "TROPHÉES :");
    num2(comp_l2, c_trophies); comp_l2[2] = 0;
    txt_at(16, 21, comp_l2);
    txt_at(6, 26, "A : RETOUR AU TITRE");   /* (3.71 : centré) */
    far_call(BANK_CAR, (void *)car_end_text, 23);
    return a;
}
