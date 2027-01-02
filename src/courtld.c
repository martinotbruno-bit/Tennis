/* Royal Martinot — (4.00) chargement de l'écran du court et de ses palettes
 * (banque 26 ; déplacé de game.c, banque 0 pleine : service à la cuillère). */
#include "game_int.h"
#include "app.h"
#include "rules.h"
#include "court.h"
#include "gfx.h"
#include "audio.h"

void court_post(void);
void skin_fix(void);
u16 __fastcall__ venue_pal_f(u16 cond);

void court_load_f(void)
{
    ppu_off();
    scroll_y = 0;   /* (3.83) le fondu des menus laissait 4 pixels : en entraînement (sans l'affiche), le bandeau du haut remontait sous le bord de l'écran */
    vbuf_reset();
    vram_adr(0x2000);
    bank_call(BANK_EXTRAS, load_court);
    pal_set_court(cfg.surface, cfg.cond, cfg.env);
    far_call(BANK_X2, (void *)venue_pal_f, (u16)(0x100 | cfg.cond));   /* (tuiles des animations du lieu ; court Margaux selon la surface, soirée en salle : extra2.c) */
    bank_call(BANK_HL, court_post);    /* bandeau du score (écran 1) ; crépuscule : lumière selon les jeux joués (highlight.c) */
    pal_players_match(cfg.chr[0], cfg.chr[1]);               /* (contour, raquette et cheveux noirs) */
    bank_call(BANK_RAIN, skin_fix);   /* (3.73, rain.c) peau de la couleur du court : un ton plus claire */
}

