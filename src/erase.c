/* Royal Martinot — (3.94f) EFFACER LES DONNÉES, page des options (ligne
   O_ERASE, screens.c), banque 18 : A sur la ligne, puis A à chacune des deux
   questions (rangées 24-25, celles de l'aide) ; B renonce. Puis toute la zone
   sauvegardée de la RAM cartouche est remise à zéro ($7800-$7AFF : palmarès,
   records, saison, compétition et match en cours, scénarios... ;
   $7F80-$7FFF : profils, joueur créé), comme une cartouche neuve, et la
   console redémarre (vecteur RESET) : chaque bloc, invalide, reprend ses
   valeurs de départ. */
#include "app.h"
#include "gfx.h"
#include "audio.h"

#pragma bss-name(push, "WBSS")
u8 erase_st;   /* 0 ; 1, 2 : question posée */
#pragma bss-name(pop)

static void wipe_all(void)
{
    __asm__("sei");
    __asm__("lda #$00");
    __asm__("sta $2000");   /* plus de NMI */
    __asm__("sta $2001");
    __asm__("tax");
lp:
    __asm__("sta $7800,x");
    __asm__("sta $7900,x");
    __asm__("sta $7A00,x");
    __asm__("sta $7F00,x");   /* ($7F00-$7F7F : tampons de travail, sans effet) */
    __asm__("sta $0000,x");   /* RAM interne aussi, comme à l'allumage : l'ouverture */
    __asm__("sta $0100,x");   /* (lancée par le RESET) teste $0100 dans sa NMI et */
    __asm__("sta $0200,x");   /* suppose une RAM neutre ; pile comprise : on ne */
    __asm__("sta $0300,x");   /* revient pas */
    __asm__("sta $0400,x");
    __asm__("sta $0500,x");
    __asm__("sta $0600,x");
    __asm__("sta $0700,x");
    __asm__("inx");
    __asm__("bne %g", lp);
    __asm__("jmp ($FFFC)");
}

/* touches (pad) : 1 si le menu est à redessiner (B : renonce) */
u16 __fastcall__ erase_f(u16 pad)
{
    if (pad & PAD_B) { erase_st = 0; sfx_menu_back(); vbuf_reset(); return 1; }
    if (pad & PAD_A) {
        if (++erase_st == 3) wipe_all();
        sfx_menu_no();
        vbuf_reset();
        vbuf_text(2, 24, erase_st == 1 ? "EFFACER TOUTES LES DONNÉES ?" : "SÛR ? TOUT SERA PERDU.      ", 28);
        vbuf_text(2, 25, "A : OUI   B : NON           ", 28);
    }
    return 0;
}
