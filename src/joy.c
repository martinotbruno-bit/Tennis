/* Royal Martinot — (3.62) larmes de joie et baiser de la coupe (banque 26).
   Appelé par podium_sprites (podium.c) à chaque trame, la coupe brandie
   (cup_t 54 et plus), au podium et au gros plan du Grand Martinot ; renvoie
   le décalage de la coupe (pixels vers le bas).
 *  - Les petits mouvements de la coupe (1 px toutes les 8 trames) et la
 *    clameur du public toutes les 128 trames (avant dans podium.c).
 *  - Larmes de joie : une goutte blanche (tuile de sprites $FD) coule de
 *    chaque oeil, chacune à son tour, toutes les 64 trames.
 *  - Baiser : toutes les 256 trames (~4 s), le vainqueur ramène la coupe
 *    vers lui (3 px, 48 trames), le public fait « Oooh » et un petit coeur
 *    (tuile $FE, blanc cerclé de noir) s'envole de son visage.
 *  Pas en double (deux vainqueurs) ni pour le personnage 16 (sans poings).
 *  Sprites 44 à 46 (libres au podium) ; tuiles écrites par idle_fix (s2x.s,
 *  à la construction du podium : $FD et $FE y sont libres). */
#include "gfx.h"
#include "audio.h"
#include "comp.h"
#include "runtime.h"

extern u16 pod_t;
extern u8 oam_buf[256];
#define S_TEAR 0xFD
#define S_HEART 0xFE

#pragma static-locals(off)
u16 __fastcall__ joy_f(u16 a)
{
    u8 p = (u8)pod_t, q, dy;
    (void)a;
    if (!(p & 127)) sfx_crowd(4);
    dy = (u8)((frame_cnt >> 3) & 1);
    if (c_dbl || c_pl[0] == 16) return dy;          /* (double : sprites 44-46 pris par le 3e agrandi) */
    oam_buf[176] = oam_buf[180] = oam_buf[184] = 0xFF;
    /* larmes (yeux : x 126-127 et 130-131, y 102-103) */
    q = (u8)(p & 63);
    if (q < 32) { oam_buf[176] = (u8)(103 + (q >> 2)); oam_buf[177] = S_TEAR; oam_buf[178] = 0; oam_buf[179] = 125; }
    q = (u8)((p + 32) & 63);
    if (q < 32) { oam_buf[180] = (u8)(103 + (q >> 2)); oam_buf[181] = S_TEAR; oam_buf[182] = 0; oam_buf[183] = 129; }
    /* baiser */
    q = (u8)(p - 128);
    if (q < 48) { dy = (u8)(q < 4 || q >= 44 ? 1 : 3); if (q == 4) sfx_ooh(); }
    q = (u8)(p - 136);
    if (q < 48) { oam_buf[184] = (u8)(102 - (q >> 1)); oam_buf[185] = S_HEART; oam_buf[186] = 0; oam_buf[187] = (u8)(133 + (q >> 3)); }
    return dy;
}
