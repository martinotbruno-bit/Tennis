/* Royal Martinot — (3.62) l'arbitre de chaise parle, le public sursaute
   (banque 24). Appelé par match_draw (mdraw.c) après match_fx, à chaque
   image dessinée.
 *  - Bulle au-dessus de l'arbitre, le temps de son bras tendu ou levé :
 *    « OUT » (balle dehors dans l'échange), « FAUTE » (service), « LET ».
 *    3 tuiles de sprites libres pendant le match : $FD, $FE (jamais
 *    chargées au match) et coupe + 3 (baguette de la princesse, rétablie
 *    après la bulle ; toute la coupe l'est hors du match par
 *    chr_borrow_restore). Écrites par le tampon VBlank à chaque nouvelle
 *    bulle, dessinées une fois les trois écrites.
 *  - « OOOH » (balle dehors de peu, cr_react 1, extras.c) : les tribunes se
 *    lèvent d'un bond, rangée par rangée, puis se rassoient vite (l'état
 *    debout de la standing ovation, tenu 24 trames au lieu de 90). */
#include "game_int.h"
#include "app.h"
#include "gfx.h"

extern u8 ola_on, ola_o, cr_react, ump_princess, oam_i;
extern const u8 trophy_tile;

static const u8 bub_chr[160] = {
  0x00,0x7E,0x7D,0x7D,0x7D,0x7E,0x00,0x00,0x7F,0xFF,0xFF,0xFF,0xFF,0xFF,0x7F,0x00,
  0x00,0xD4,0x56,0x56,0x56,0xC6,0x18,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x18,
  0x00,0x7E,0xFE,0xFE,0xFE,0xFE,0x00,0x00,0xFE,0xFF,0xFF,0xFF,0xFF,0xFF,0xFE,0x00,
  0x00,0x46,0x5D,0x4C,0x5D,0x5D,0x00,0x00,0x7F,0xFF,0xFF,0xFF,0xFF,0xFF,0x7F,0x00,
  0x00,0xD4,0x56,0x56,0x56,0x46,0x18,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x18,
  0x00,0x46,0xDE,0xCE,0xDE,0xC6,0x00,0x00,0xFE,0xFF,0xFF,0xFF,0xFF,0xFF,0xFE,0x00,
  0x00,0x7D,0x7D,0x7D,0x7D,0x7C,0x00,0x00,0x7F,0xFF,0xFF,0xFF,0xFF,0xFF,0x7F,0x00,
  0x00,0xC4,0xDE,0xCE,0xDE,0x46,0x18,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x18,
  0x00,0x7E,0xFE,0xFE,0xFE,0xFE,0x00,0x00,0xFE,0xFF,0xFF,0xFF,0xFF,0xFF,0xFE,0x00,
  0x10,0x38,0x10,0x20,0x20,0x20,0x60,0x60,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
};

/* (RAM pleine : un seul octet) bits 0-1 bulle affichée (BB_T), 2-3 tuiles
   écrites, 4 baguette à rétablir, 5-6 sursaut (1 en cours, 2 fait) */
u8 ub_st;                               /* (remis à 0 par crowd_load, extras.c : après un ralenti ou un zoom, le court et ses tuiles sont rechargés) */
#define BB_T (ub_st & 3)
#define BB_N ((ub_st >> 2) & 3)
#define BB_WAND 0x10
#define BB_J ((ub_st >> 5) & 3)

#define BUB_Y 106
#pragma static-locals(off)

/* (entrée en assembleur : rien à faire hors de la fin du point, bulle et
   sursaut finis ; la fonction C, ses variables sur la pile, n'est pas
   appelée : fluidité du double) */
static void ub_run(void);
void ump_bubble(void)
{
    __asm__("lda %v", ub_st);
    __asm__("bne %g", go);
    __asm__("lda %v", ms);
    __asm__("cmp #%b", MS_DEAD);
    __asm__("beq %g", go);
    __asm__("rts");
go:
    ub_run();
}
static void ub_run(void)
{
    u8 t = 0, x, n;
    /* sursaut du public (lieux à tribunes : pas le club ni le court Margaux) */
    if (ms != MS_DEAD) ub_st &= 0x9F;
    else if (cr_react == 1 && !BB_J && !ola_on && cfg.env != ENV_NUDE && cfg.env != ENV_MARGAUX) { ub_st |= 0x20; ola_on = 2; ola_o = 0; }
    if (BB_J == 1 && ola_on == 3) { ub_st ^= 0x60; ola_o = 66; }
    /* bulle */
    if (ms == MS_DEAD && ms_timer >= 16) {
        if (end_reason == END_LET) t = 3;
        else if (ump_arm) t = (u8)(b_serve ? 2 : 1);
    }
    if (t != BB_T) ub_st = (u8)((ub_st & 0xF0) | t);
    if (!t) {
        /* baguette de la princesse rétablie */
        if ((ub_st & BB_WAND) && vbuf_raw((u16)(0x1000 + ((u16)(trophy_tile + 3) << 4)), bub_chr + 144, 16)) ub_st &= (u8)~BB_WAND;
        return;
    }
    for (n = BB_N; n < 3; ++n) {
        x = (u8)(n == 2 ? trophy_tile + 3 : 0xFD + n);
        if (!vbuf_raw((u16)(0x1000 + ((u16)x << 4)), bub_chr + (t - 1) * 48 + n * 16, 16)) { ub_st = (u8)((ub_st & 0xF3) | (n << 2)); return; }
        ub_st |= BB_WAND;
    }
    ub_st |= 0x0C;
    /* au-dessus de la tête (x 34-41), à plat ou en miroir (chaise à droite) */
    x = (u8)(ump_side ? 248 - 38 - 12 : 38 - 12);
    spr1(x, BUB_Y, 0xFD, 2);
    spr1((u8)(x + 8), BUB_Y, 0xFE, 2);
    spr1((u8)(x + 16), BUB_Y, (u8)(trophy_tile + 3), 2);
}
