/* Royal Martinot — (3.39) interruption pour la pluie (banque 1).          */
/* ---------------------------------------------------------------------- */
/* En condition PLUIE, une fois par match, à un changement de côté (après  */
/* au moins 5 jeux) : l'averse redouble, l'arbitre annonce l'interruption, */
/* les joueurs restent assis et la bâche se déroule depuis chaque fond de  */
/* court jusqu'au filet (vue de dessus : une rangée de tuiles à la fois,   */
/* toile grise et rouleau clair ; en perspective, le court prend la      */
/* couleur de la toile). Puis la pluie cesse : court rechargé au sec       */
/* (condition JOUR), « REPRISE DU JEU », et le changement de côté reprend. */
/* A ou START (joueur humain) abrège l'attente.                            */
/* ---------------------------------------------------------------------- */
#include "game_int.h"
#include "app.h"
#include "audio.h"
#include "gfx.h"

#pragma bss-name(push, "VRAMBUF")
u8 rd_st;             /* 1 : interruption en cours */
u8 rd_done;           /* interruption déjà faite dans ce match */
u16 rd_t;             /* trames depuis le début */
u8 rd_row;            /* rangées de bâche déroulées */
u8 rq_n, rq_y[6];     /* rangées à écrire (bit 7 : rouleau), envoyées dès que le budget VBlank le permet */
#pragma bss-name(pop)

extern u8 sc_games[2], pal_buf[32];
void set_msg(const char *a, const char *b, u8 t);
u8 rand8(void);
void rain_tick(void);        /* banque 3 (extras.c) */
void court_reload(void);     /* banque 0 (game.c) */
#pragma static-locals(off)

#define RD_TOP  6            /* rangées du court (vue de dessus) : fond du haut */
#define RD_BOT  27           /* fond du bas */
#define RD_NT   14           /* dernière rangée avant le filet (haut) */
#define RD_NB   17           /* (bas) */
#define RD_X    6            /* colonnes 6 à 25 : couloirs compris */
#define RD_W    20
#define RD_STEP 10           /* trames par rangée */
#define RD_COVER 40          /* début du déroulé */
#define RD_DRY  330          /* la pluie cesse */

static const u8 tarp[RD_W] = { 3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3 };   /* tuile pleine, couleur 3 (celle du filet, toile grise pendant l'interruption) */
static const u8 roll[RD_W] = { 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2 };   /* couleur 2 (celle des lignes : rouleau clair) */

void rain_reset(void) { rd_st = 0; rd_done = 0; }

/* début du temps assis au changement de côté : interruption ? */
u16 __fastcall__ rain_go_f(u16 unused)
{
    (void)unused;
    if (rd_done || cfg.cond != COND_RAIN || cfg.mode != GM_MATCH || (u8)(sc_games[0] + sc_games[1]) < 5 || (rand8() & 1)) return 0;
    rd_st = 1; rd_done = 1; rd_t = 0; rd_row = 0; rq_n = 0;
    return 1;
}

static void row(u8 y, const u8 *src)
{
    if (rq_n < 6) rq_y[rq_n++] = (u8)(y | (src == roll ? 0x80 : 0));
}
static void flush(void)
{
    u8 i = 0, y, j;
    while (i < rq_n) {
        y = rq_y[i];
        if (!vbuf_raw((u16)(0x2000 + (u16)(y & 0x7F) * 32 + RD_X), (y & 0x80) ? roll : tarp, RD_W)) break;
        ++i;
    }
    for (j = 0; i < rq_n; ++i, ++j) rq_y[j] = rq_y[i];
    rq_n = j;
}

/* chaque trame de l'interruption ; retour 0 : terminée */
u16 __fastcall__ rain_delay_f(u16 unused)
{
    u16 t = ++rd_t;
    u8 k;
    (void)unused;
    if (t < RD_DRY) {
        bank_call(BANK_EXTRAS, rain_tick);   /* averse : les gouttes tombent deux fois plus vite */
        bank_call(BANK_EXTRAS, rain_tick);
        if (!(t & 31) && !noise_hold) sfx_crowd(1);   /* bruit de la pluie */
        if (t > 60 && ((pad1_new | pad2_new) & (PAD_A | PAD_START))) rd_t = t = RD_DRY;   /* A : abréger */
    }
    if (t == 1) { set_msg("INTERRUPTION", "AVERSE", 250); sfx_whistle(); }
    if (t >= RD_COVER && t < RD_DRY && !((t - RD_COVER) % RD_STEP)) {
        k = rd_row;
        if (persp) {
            if (k == 0) { pal_buf[1] = pal_buf[2] = 0x00; pal_dirty = 1; }   /* (perspective : le court prend la couleur de la toile) */
        } else {
            if (k == 0) { pal_buf[3] = 0x00; pal_dirty = 1; }   /* (toile grise : couleur 3 du court, celle du filet) */
        }
        if (persp) {
        } else if (k <= (u8)(RD_BOT - RD_NB)) {
            /* une rangée de chaque côté : la précédente devient toile, la nouvelle le rouleau */
            if (k) { if ((u8)(RD_TOP + k - 1) <= RD_NT) row((u8)(RD_TOP + k - 1), tarp); row((u8)(RD_BOT - k + 1), tarp); }
            if ((u8)(RD_TOP + k) <= RD_NT) row((u8)(RD_TOP + k), roll);
            row((u8)(RD_BOT - k), roll);
        } else if (k == (u8)(RD_BOT - RD_NB + 1)) row(RD_NB, tarp);
        ++rd_row;
    }
    flush();
    if (t == 250) set_msg("LA PLUIE", "A CESSE", 250);
    if (t == RD_DRY) {
        /* court sec : rechargé dans les couleurs du jour */
        cfg.cond = COND_DAY;
        ppu_off();
        bank_call(BANK_GAME, court_reload);
        ppu_on();
        set_msg("REPRISE", "DU JEU", 90);
        rd_st = 0;
        return 0;
    }
    return 1;
}
