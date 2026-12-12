/* Royal Martinot — (3.67) Sarabande de Haendel (MUS_FINAL, avant la finale) :
 * légère décroissance à la fin de chaque note des deux voix. Le lecteur
 * (banque fixe, pleine) joue les notes à volume constant ; ici, appelé à
 * chaque trame des écrans (screens_tick), le volume baisse d'un cran
 * pendant les 12 dernières trames d'une note et de deux pendant les 5
 * dernières ; la note suivante repart au volume du morceau (song_duty). */
#include "app.h"
#include "audio.h"

#pragma static-locals(off)

extern u8 *trk_ptr[4];
extern u8 trk_timer[8];
extern u8 mel_duty, harm_duty, p1_hold;

static u8 rel(u8 d, u8 t)
{
    return (u8)(t <= 5 ? d - 2 : t <= 12 ? d - 1 : d);
}

void sar_dyn(void)
{
    if (music_cur != MUS_FINAL) return;
    if (trk_ptr[0] && trk_ptr[0][-2] != 0xFE) *(volatile u8 *)0x4004 = rel(mel_duty, trk_timer[0]);
    if (!p1_hold && trk_ptr[2] && trk_ptr[2][-2] != 0xFE) *(volatile u8 *)0x4000 = rel(harm_duty, trk_timer[4]);
}
