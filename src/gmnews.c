/* Royal Martinot — (3.55) la une du journal, après la parade (gmpar.c,
   gm_st = 6). Page : banque 8 ; animation : gmnews2.c, banque 22.

   Sur fond noir, le journal arrive en tournoyant (sprites : 3 dessins, 0°,
   45° et 90°, les autres angles par miroirs ; tuiles à la place du jeu de
   poses C) en spirale vers le centre, puis s'écrase plein écran (éclair,
   secousse, « boum », clameur) : LA GAZETTE MARTINOT, gros titre (SACRE
   HISTORIQUE ! / GRAND CHELEM ! / ROI DU MONDE !), lettres de double
   hauteur (tirées de la police, une fois par lettre) ; la photo du champion
   brandissant la coupe (sprites, jeu de poses F), son nom, la finale (score
   des sets, aces, coups gagnants) et des colonnes d'articles.
   La page est dessinée dès le début, palettes noires jusqu'au choc.
   Rend la main à 120 trames (pod_busy = 0, « A : CONTINUER ») : A passe au
   champion (HD, screens.c). */
#include "app.h"
#include "gfx.h"
#include "audio.h"
#include "assets.h"
#include "game.h"
#include "comp.h"
#include "rules.h"
#include "assets_swap.h"
#define GMNEWS_BUILD
#include "gmnews_chr.h"

#pragma static-locals(off)   /* (la RAM de travail est pleine : variables locales sur la pile) */

extern u16 pod_t;
extern u8 gm_st, pod_busy;
extern u8 zb_nt[240];
extern u8 swap_nude;
void split_stop(void);

#define PPUSTATUS (*(volatile u8 *)0x2002)
#define PPUADDR   (*(volatile u8 *)0x2006)
#define PPUDATA   (*(volatile u8 *)0x2007)

#define BANK_NEWS2 22
#define T_SLAM  72
#define T_FREE  150
#define SPIN_T  (SWAP_BASE + 29)    /* (après le jeu F : 29 tuiles) */
#define PH_X    48                  /* photo : pieds du champion */
#define PH_Y    164

typedef struct {
    u8 nl;          /* lettres doublées posées */
    u8 lc[40];      /* leurs caractères */
    u8 d[16];
    char b[24];
} NS;
#define G ((NS *)zb_nt)

/* page : blanc, gris clair, gris, noir (texte) ; sprites : champion,
   partenaire, coupe, journal */
static void fin_reset(void)
{
    ppu_off();
    split_stop();
    mirror_h(0);
    scroll_x = 0; scroll_y = 0; scroll_nt = 0;
    chr_reload();
    vram_adr(0x2000); vram_fill(0, 0x800);
    spr_begin(); spr_end();
    vbuf_reset();
    pod_busy = 1; pod_t = 0;
}

static u8 slen(const char *s)
{
    u8 n = 0;
    while (s[n]) ++n;
    return n;
}

/* lettre de double hauteur : tuiles N_LET + 2 i (haut, bas), tirées de la
   police (rendu coupé) */
static u8 big_ch(u8 ch)
{
    u8 i, j;
    u16 a;
    for (i = 0; i < G->nl; ++i) if (G->lc[i] == ch) return (u8)(N_LET + i * 2);
    if (G->nl >= 40) return 0;
    G->lc[i] = ch; ++G->nl;
    a = (u16)ch << 4;
    (void)PPUSTATUS;
    PPUADDR = (u8)(a >> 8); PPUADDR = (u8)a;
    (void)PPUDATA;
    for (j = 0; j < 16; ++j) G->d[j] = PPUDATA;
    a = (u16)(N_LET + i * 2) << 4;
    vram_adr(a);
    for (j = 0; j < 8; ++j) vram_put(G->d[j >> 1]);          /* haut : rangées 0-3 doublées */
    for (j = 0; j < 8; ++j) vram_put(G->d[8 + (j >> 1)]);
    for (j = 0; j < 8; ++j) vram_put(G->d[4 + (j >> 1)]);    /* bas : rangées 4-7 */
    for (j = 0; j < 8; ++j) vram_put(G->d[12 + (j >> 1)]);
    return (u8)(N_LET + i * 2);
}
static void big_txt(u8 r, const char *s)
{
    u8 n = slen(s), x = (u8)((32 - n) >> 1), i, t;
    for (i = 0; i < n; ++i) {
        t = s[i] == ' ' ? 0 : big_ch((u8)s[i]);
        vram_adr(NTADR(x + i, r)); vram_put(t);
        vram_adr(NTADR(x + i, r + 1)); vram_put((u8)(t ? t + 1 : 0));
    }
}
static void row_fill(u8 r, u8 x, u8 n, u8 t)
{
    vram_adr(NTADR(x, r)); vram_fill(t, n);
}
/* nombre (0-255) suivi de rien : dans b à partir de k ; renvoie la fin */
static u8 num(char *b, u8 k, u8 v)
{
    if (v >= 100) { b[k++] = (char)('0' + v / 100); v %= 100; b[k++] = (char)('0' + v / 10); }
    else if (v >= 10) b[k++] = (char)('0' + v / 10);
    b[k++] = (char)('0' + v % 10);
    b[k] = 0;
    return k;
}
static void lab(u8 x, u8 y, const char *s, u8 v)
{
    u8 k = slen(s);
    char *b = G->b;
    for (k = 0; s[k]; ++k) b[k] = s[k];
    num(b, k, v);
    txt_at(x, y, b);
}

void news_build(void)
{
    u8 i, r, k, n;
    char *b = G->b;
    fin_reset();
    for (i = 0; i < 32; ++i) pal_buf[i] = 0x0F;               /* noir jusqu'au choc */
    pal_buf[29] = 0x30; pal_buf[30] = 0x00;                   /* (sauf le journal qui tournoie) */
    pal_dirty = 1;
    chr_copy(BANK_NEWS2, n_chr, (u16)N_RULE << 4, sizeof n_chr);      /* (données : gmnews2.c) */
    chr_copy(BANK_SWAP, swap_nude ? swap_nudeF : swap_chrF, 0x1000 + ((u16)SWAP_BASE << 4), 29 << 4);
    chr_copy(BANK_NEWS2, n_spin, 0x1000 + ((u16)SPIN_T << 4), sizeof n_spin);
    G->nl = 0;
    /* titre du journal */
    big_txt(1, "LA GAZETTE MARTINOT");
    row_fill(3, 1, 30, N_RULE2);
    txt_at(2, 4, "EDITION SPECIALE");
    txt_at(24, 4, "1 EURO");
    row_fill(5, 1, 30, N_RULE);
    /* gros titre */
    big_txt(7, c_slam ? "GRAND CHELEM !" : c_type == CT_GRAND ? "SACRE HISTORIQUE !" : "ROI DU MONDE !");
    /* photo : cadre, public en trame, sol */
    for (r = 10; r < 22; ++r) {
        vram_adr(NTADR(1, r));
        for (i = 0; i < 13; ++i) {
            k = r < 16 ? N_HT : N_FLOOR;
            if (r == 10) k = N_FH;
            else if (r == 21) k = N_FHB;
            if (i == 0) k = N_FV;
            else if (i == 12) k = N_FVR;
            vram_put(k);
        }
    }
    /* légende : le champion */
    txt_at(2, 22, char_name[c_pl[0]]);
    if (c_dbl) { txt_at((u8)(3 + slen(char_name[c_pl[0]])), 22, "ET"); txt_at((u8)(6 + slen(char_name[c_pl[0]])), 22, char_name[c_pl2[0]]); }
    /* l'article : vainqueur, finale */
    txt_at(15, 10, char_name[c_pl[0]]);
    r = 11;
    if (c_dbl) { txt_at(15, 11, "ET"); txt_at(18, 11, char_name[c_pl2[0]]); r = 12; }
    txt_at(15, r, c_dbl ? "REMPORTENT LE" : "REMPORTE LE");
    txt_at(15, (u8)(r + 1), c_type == CT_GRAND ? "GRAND MARTINOT" : "MARTINWORLD TOUR");
    txt_at(15, 15, "LA FINALE :");
    n = (u8)(sc_sets[0] + sc_sets[1]);
    if (n > MAX_SETS) n = MAX_SETS;
    for (i = 0, k = 0; i < n; ++i) {
        k = num(b, k, sc_hist[i][0]); b[k++] = '-'; k = num(b, k, sc_hist[i][1]);
        if (i == 2 && n > 3) { txt_at(15, 16, b); k = 0; continue; }
        b[k++] = ' '; b[k] = 0;
    }
    if (k) txt_at(15, n > 3 ? 17 : 16, b);
    lab(15, 19, "ACES : ", st_aces[0]);
    lab(15, 20, "GAGNANTS : ", st_winners[0]);
    row_fill(23, 1, 30, N_RULE);
    /* colonnes d'articles */
    txt_at(2, 24, "LA FOULE EN DELIRE");
    for (r = 25; r < 29; ++r) {
        vram_adr(NTADR(2, r));
        for (i = 0; i < 28; ++i) vram_put((u8)(i == 9 || i == 18 ? 0 : N_LINES));
    }
    gm_st = 6; pod_t = 0;
    sfx_hush();
    ppu_on();
}

