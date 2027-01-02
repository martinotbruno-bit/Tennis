/* (3.87) Tuiles d'un court chargées au début d'un match (banque 26) :
   panneaux à côté du score, arbitre de chaise (princesse au court Margaux,
   vieux rat à monocle au Ratodrome) et, au Ratodrome, ses rats spectateurs
   (bras levés aux places du jeu B) et les dessins des égouts (vue à plat)
   pris à des tuiles de décor des autres lieux ; tout est rétabli hors du
   match (bg_dirty, chr_borrow_restore). Écran coupé. */
#include "runtime.h"
#include "game.h"
#include "app.h"
#include "assets.h"
#include "gfx.h"

#pragma static-locals(off)

extern u8 persp_free, ump_princess, bg_dirty;

static void tiles_load(const u8 *idx, u8 n, const u8 *src)
{
    u8 i, j;
    for (i = 0; i < n; ++i) {
        vram_adr((u16)idx[i] << 4);
        for (j = 0; j < 16; ++j) vram_put(*src++);
    }
}

#pragma bss-name(push, "WBSS")
u8 sign_nt;                     /* (3.94e) panneau du club à redessiner après la pause (extras.c) : 0 aucun, 1 Margaux, 2 club */
#pragma bss-name(pop)

void court_tiles(void)
{
    u8 j, e = cfg.env;
    const u8 *u;
    /* panneaux à côté du score, dans 8 tuiles distinctes inutilisées sur leur
       court (public d'un autre lieu) ; ailleurs, leur dessin d'origine */
    if (!(persp_free & 1)) tiles_load(sign_idx, 8, e == ENV_MARGAUX ? sign_chr : sign_orig);
    if (!(persp_free & 2)) tiles_load(sign2_idx, 8, e == ENV_NUDE ? sign2_chr : sign2_orig);
    sign_nt = (u8)(e == ENV_MARGAUX && !(persp_free & 1) ? 1 : e == ENV_NUDE && !(persp_free & 2) ? 2 : 0);
    /* arbitre de chaise : têtes et buste en tuiles 11 à 13, et 4 tuiles
       prises à la coupe (inutile pendant le match) */
    u = ump_chr + (e == ENV_MARGAUX ? 112 : e == ENV_RAT ? 224 : 0);
    ump_princess = (u8)(e == ENV_MARGAUX);
    vram_adr(0x1000 + (11 << 4));
    for (j = 0; j < 48; ++j) vram_put(u[j]);
    vram_adr((u16)(0x1000 + ((u16)trophy_tile << 4)));
    for (j = 48; j < 112; ++j) vram_put(u[j]);
    if (e != ENV_RAT) return;
    cfg.cond = COND_DAY;                           /* sous terre : ni pluie, ni crépuscule, ni nuit */
    tiles_load(cheerb_idx, 6, rat_cheer);          /* rats bras levés (ola) */
    if (!cfg.view) tiles_load(rato_slot, rato_n, rato_chr);   /* égouts, vue à plat */
    bg_dirty = 1;
}

/* Réglages : portraits des joueurs (tools/gen_port.py, banque 29) à la
   place des tuiles des personnages ($10-$3F), rechargées ensuite
   (people_dirty) ; vignettes des lieux ($40-$4F) */
extern const u8 port_chr[], port_rat[];
void port_load(void)
{
    chr_copy(BANK_PICK, port_chr, 0x1100, 992);     /* (données en banque 29) */
    vram_adr(0x14E0);                               /* (3.87) vignette du Ratodrome ($4E-$4F) */
    for (persp_free = 0; persp_free < 32; ++persp_free) vram_put(port_rat[persp_free]);
    persp_free = 0;
    people_dirty();
}

