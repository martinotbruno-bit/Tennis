/* Royal Martinot — (3.62) l'arbitre de chaise parle, le public sursaute
   (banque 24). Appelé par match_draw (mdraw.c) après match_fx, à chaque
   image dessinée.
 *  - (retirée en 3.70) Bulle au-dessus de l'arbitre, le temps de son bras tendu ou levé :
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

extern u8 ola_on, ola_o, cr_react;


/* (RAM pleine : un seul octet) bits 0-1 bulle affichée (BB_T), 2-3 tuiles
   écrites, 4 baguette à rétablir, 5-6 sursaut (1 en cours, 2 fait) */
u8 ub_st;                               /* (remis à 0 par crowd_load, extras.c : après un ralenti ou un zoom, le court et ses tuiles sont rechargés) */
#define BB_J ((ub_st >> 5) & 3)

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
    /* sursaut du public (lieux à tribunes : pas le club ni le court Margaux) */
    if (ms != MS_DEAD) ub_st &= 0x9F;
    else if (cr_react == 1 && !BB_J && !ola_on && cfg.env != ENV_NUDE && cfg.env != ENV_MARGAUX) { ub_st |= 0x20; ola_on = 2; ola_o = 0; }
    if (BB_J == 1 && ola_on == 3) { ub_st ^= 0x60; ola_o = 66; }
}
