/* Royal Martinot le soleil couchant du crépuscule (banque 22).
   Image plein écran façon jeux de course des années 80, une par phase
   (tools/gen_sun.py) ; le plan lui-même (titre, cycle de couleurs de la
   grille, retour au court) est dans highlight.c (hl_mode 5). */
#include "game_int.h"
#include "app.h"
#include "gfx.h"
#include "runtime.h"
#include "rules.h"
#include "game.h"

/* phases du crépuscule (déplacées de highlight.c, banque 15 pleine) */
extern u8 sun_st, sun_pend;
u16 __fastcall__ venue_pal_f(u16 cond);   /* extra2.c */
extern u8 ppu_emph;
#pragma zpsym("ppu_emph")

extern const u8 sun_at[64];
extern const u8 sun_pal[18][16];
extern const u8 sun_bk[18], sun_bb[18];
extern const u8 * const sun_chr[18];
extern const u8 * const sun_nt[18];
extern const u8 * const sun_bchr[18];   /* (3.99) bas de l'image, commun aux phases d'une surface */
extern const u8 * const sun_bnt[18];

/* rendu coupé : tuiles (table de fond), écran 0, attributs, palettes.
   Image ph = surface * 3 + phase : le premier plan suit la surface (et le
   lieu du tournoi Martinot qui s'y joue) ; images en banques 22 à 26 */
u16 __fastcall__ sun_build(u16 ph)
{
    u8 k = (u8)ph, i;
    /* (3.54) tuiles puis écran, compressés ; (3.86) en LZ (vram_unlz) ;
       (3.99) en deux morceaux écrits à la suite : tuiles du bas (communes
       aux trois phases de la surface) puis du haut, rangées du haut puis
       du bas (tools/gen_sun.py) */
    vram_adr(0x0000);
    bank_unlz(sun_bb[k], sun_bchr[k]);
    bank_unlz(sun_bk[k], sun_chr[k]);
    vram_adr(0x2000);
    bank_unlz(sun_bk[k], sun_nt[k]);
    bank_unlz(sun_bb[k], sun_bnt[k]);
    tz_bank = BANK_SUN;
    tz_n = 64; tz_copy(sun_at);
    for (i = 0; i < 16; ++i) pal_buf[i] = sun_pal[k][i];
    return 0;
}

/* phase de la lumière d'après les jeux joués (0 jour .. 3 nuit) */
static u8 sun_calc(void)
{
    u8 i, g, L, st;
    g = (u8)(sc_games[0] + sc_games[1]);
    for (i = 0; i < sc_set_no && i < MAX_SETS; ++i) g = (u8)(g + sc_hist[i][0] + sc_hist[i][1]);
    L = (u8)((cfg.sets_to_win * cfg.games_per_set * 6) / 5);
    st = (u8)(((u16)g * 4) / L);
    return st > 3 ? 3 : st;
}
static void sun_light(void)
{
    u8 red = is_pal ? 0x40 : 0x20;
    pal_set_court(cfg.surface, sun_st == 3 ? COND_NIGHT : COND_DAY, cfg.env);
    far_call(BANK_X2, (void *)venue_pal_f, sun_st == 3 ? COND_NIGHT : COND_DAY);
    /* château : sa pierre grise virait au rose puis au lilas sous
       l'accentuation ; pierre dorée au couchant, brun orangé au crépuscule */
    if (cfg.env == ENV_CASTLE && sun_st && sun_st < 3) {
        pal_buf[9] = sun_st == 1 ? 0x37 : 0x27;
        pal_buf[10] = sun_st == 1 ? 0x27 : 0x17;
    }
    ppu_emph = sun_st == 1 ? red : sun_st == 2 ? (u8)(red | 0x80) : (u8)(sun_st == 3 ? (cfg.env == ENV_CASTLE ? red : 0x80) : 0);   /* (3.35 : la nuit, bleutée, et non plus le plein jour) */
}
/* la lumière ne change plus en plein jeu : la nouvelle phase attend
   le changement de côté suivant, où un plan du soleil couchant la montre
   (hl_mode 5, sun_pend) ; au chargement du court (début du match, reprise),
   la phase réelle s'applique directement, sauf si un plan est en attente */
void sun_apply(void)
{
    /* (3.35) nuit : légère accentuation du bleu (« nuit bleutée ») : sur
       terre, gazon, dur et moquette, les abords sont déjà au plus sombre
       avant le noir, et la palette de nuit seule ne changeait que le public ;
       pas en salle (soirée, salle éclairée) */
    if (cfg.cond == COND_NIGHT) { ppu_emph = (u8)(cfg.env == ENV_HALL ? 0 : cfg.env == ENV_CASTLE ? (is_pal ? 0x40 : 0x20) : 0x80); return; }   /* (3.36 : château, nuit aux torches : accentuation du rouge) */
    if (cfg.cond != COND_SUNSET || cfg.mode != GM_MATCH) return;
    if (!sun_pend) sun_st = sun_calc();
    sun_light();
}
void sun_game(void)
{
    u8 st;
    if (cfg.cond != COND_SUNSET || cfg.mode != GM_MATCH) return;
    st = sun_calc();
    if (st == sun_st) return;
    if (cfg.demo) { sun_st = st; sun_light(); }
    else sun_pend = 1;
}
u16 __fastcall__ sun_calc_f(u16 unused) { (void)unused; return sun_calc(); }
