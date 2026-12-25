/* Royal Martinot — (3.94) saison mondiale, ligne de l'étape au menu
 * (banque 9 ; comp.c, comp_cname). */
#include "app.h"
#include "gfx.h"
#include "comp.h"

#pragma static-locals(on)
#pragma bss-name(push, "MENUBUF")

u16 __fastcall__ sea_f(u16 op);
#define SEA(op) far_call(6, (void *)sea_f, (op))
#define CAL(op) far_call(4, (void *)sea_cal_f, (op))
u16 __fastcall__ sea_cal_f(u16 op);
/* ligne de l'étape au menu : « MAI : CHELEM » (comp_l2) */
static const char * const cal_m[8] = { "JANV", "FÉVR", "MARS", "AVRIL", "MAI", "JUIN", "AOÛT", "SEPT" };
static const char * const cat_n[5] = { "", "OPEN", "MASTERS", "", "CHELEM" };
static u8 i_;
static void put(const char *s) { while (*s) comp_l2[i_++] = *s++; }
u16 __fastcall__ sea_txt_f(u16 unused)
{
    u8 s = (u8)CAL(6);
    (void)unused;
    i_ = 0; put(cal_m[s]); put(" : "); put(cat_n[CAL(8)]); comp_l2[i_] = 0;
    return (u16)comp_l2;
}
