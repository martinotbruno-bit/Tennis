/* Royal Martinot — (3.67) légère décroissance à la fin de chaque note des
 * deux voix carrées, pour la Sarabande de Haendel (MUS_FINAL, avant la
 * finale) et la marche de Lully (MUS_TITLE, titre et menu). Le lecteur
 * (banque fixe, pleine) joue les notes à volume constant ; ici, appelé à
 * chaque trame des écrans (screens_tick), le volume baisse : Sarabande, d'un
 * cran pendant les 12 dernières trames d'une note et de deux pendant les 5
 * dernières ; marche (notes courtes), d'un cran pendant les 6 dernières ;
 * hymne de la parade (MUS_ANTHEM, notes liées), d'un cran pendant les 8
 * dernières trames et de deux pendant les 3 dernières. La note suivante
 * repart au volume du morceau (song_duty). */
#include "app.h"
#include "audio.h"

#pragma static-locals(off)

extern u8 *trk_ptr[4];
extern u8 trk_timer[8];
extern u8 mel_duty, harm_duty, p1_hold;

static u8 rel(u8 d, u8 t)
{
    if (music_cur == MUS_TITLE) return (u8)(t <= 6 ? d - 1 : d);
    if (music_cur == MUS_ANTHEM) return (u8)(t <= 3 ? d - 2 : t <= 8 ? d - 1 : d);
    return (u8)(t <= 5 ? d - 2 : t <= 12 ? d - 1 : d);
}

void sar_dyn(void)
{
    if (music_cur != MUS_FINAL && music_cur != MUS_TITLE && music_cur != MUS_ANTHEM) return;
    if (trk_ptr[0] && trk_ptr[0][-2] != 0xFE) *(volatile u8 *)0x4004 = rel(mel_duty, trk_timer[0]);
    if (!p1_hold && trk_ptr[2] && trk_ptr[2][-2] != 0xFE) *(volatile u8 *)0x4000 = rel(harm_duty, trk_timer[4]);
}
