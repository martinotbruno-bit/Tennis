/* Fichier généré par tools/gen_assets.py — ne pas modifier. */
/* Vue en perspective : places des tuiles et pointeurs vers la banque 11 (banque 3). */
#include "assets.h"

extern const unsigned char persp_rle0[], persp_chr0[], persp_slot0[], persp_ps0[];
extern const unsigned char persp_rle1[], persp_chr1[], persp_slot1[], persp_ps1[];
extern const unsigned char persp_rle2[], persp_chr2[], persp_slot2[], persp_ps2[];
extern const unsigned char persp_rle3[], persp_chr3[], persp_slot3[], persp_ps3[];
extern const unsigned char persp_rle4[], persp_chr4[], persp_slot4[], persp_ps4[];
extern const unsigned char persp_rle5[], persp_chr5[], persp_slot5[], persp_ps5[];
/* 6 : le parc reprend le court du club */
const unsigned char * const persp_rle[7] = { persp_rle0, persp_rle1, persp_rle2, persp_rle3, persp_rle4, persp_rle5, persp_rle1 };
const unsigned char * const persp_chr[7] = { persp_chr0, persp_chr1, persp_chr2, persp_chr3, persp_chr4, persp_chr5, persp_chr1 };
const unsigned char * const persp_slot[7] = { persp_slot0, persp_slot1, persp_slot2, persp_slot3, persp_slot4, persp_slot5, persp_slot1 };
const unsigned char * const persp_ps[7] = { persp_ps0, persp_ps1, persp_ps2, persp_ps3, persp_ps4, persp_ps5, persp_ps1 };
extern const unsigned char ump_persp0[], ump_persp1[], ump_persp2[], ump_persp3[], ump_persp4[], ump_persp5[];
/* (3.47) option CAMERA FIXE : chaise d'arbitre à droite, vue en perspective (banque 11) */
const unsigned char * const ump_persp[7] = { ump_persp0, ump_persp1, ump_persp2, ump_persp3, ump_persp4, ump_persp5, ump_persp1 };
const unsigned char persp_ntile[7] = { 145, 151, 159, 119, 119, 147, 151 };
/* tuiles libérées : 1 panneaux 1, 2 panneaux 2, 4 public du stade, 8 public du club et de la salle (à ne pas charger) */
const unsigned char persp_flags[7] = { 11, 5, 7, 0, 0, 15, 5 };
