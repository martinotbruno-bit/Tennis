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
   générique de fin (3.68 : plus d'écran du champion, screens.c). */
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
void big_person(u8 c, u8 pose, u16 base, u8 dst);
void s2x_cup(u16 base, u8 dst);
u8 big_troph(u8 w, u8 dst);       /* (3.59, podium.c) */   /* (3.59, podium.c) */   /* (podium.c, même banque) */

#define PPUSTATUS (*(volatile u8 *)0x2002)
#define PPUADDR   (*(volatile u8 *)0x2006)
#define PPUDATA   (*(volatile u8 *)0x2007)

#define BANK_NEWS2 22
#define T_SLAM  72
#define T_FREE  150
#define SPIN_T  SWAP_BASE           /* (zone du jeu de poses C ; le jeu F au choc : gmnews2.c) */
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
    u8 i, j, k;
    u16 a;
    for (i = 0; i < G->nl; ++i) if (G->lc[i] == ch) return (u8)(N_LET + i * 2);
    if (G->nl >= 40) return 0;
    G->lc[i] = ch; ++G->nl;
    a = (u16)ch << 4;
    __asm__("bit $2002");   /* (3.65 : « (void)PPUSTATUS » et « (void)PPUDATA » étaient supprimés par cc65 : sans la lecture à vide, la première lettre du titre recevait un octet périmé du tampon du PPU, un trait noir sur une console ou un émulateur fidèle) */
    PPUADDR = (u8)(a >> 8); PPUADDR = (u8)a;
    G->d[0] = PPUDATA;   /* lecture à vide : tampon du PPU (stockée, sinon cc65 la supprime) */
    for (j = 0; j < 16; ++j) G->d[j] = PPUDATA;
    a = (u16)(N_LET + i * 2) << 4;
    vram_adr(a);
    /* (3.61) la lettre seule (sans son ombre, qui faisait des rangées
       grises), épaissie d'un pixel, en noir sur les deux plans : nette */
    /* (3.65) une rangée vide en haut, puis les rangées 0 à 6 de la police : la marge du titre sous le bord de l'image (la rangée 7 n'a que l'ombre) */
    for (j = 7; j; --j) { k = G->d[j - 1] & G->d[7 + j]; G->d[j] = k | (u8)(k >> 1); }
    G->d[0] = 0;
    for (j = 0; j < 32; ++j) vram_put(G->d[((j >> 2) & 4) | ((j & 7) >> 1)]);   /* haut : rangées 0-3 doublées, puis bas : 4-7 */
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
u16 __fastcall__ news_fix(u16 t);
u16 __fastcall__ armtop_f(u16 t);
u16 __fastcall__ hand_f(u16 t);
u16 __fastcall__ outline_f(u16 t);   /* (3.60, s2x.s) */   /* (3.59, s2x.s) : la photo sans raquette, bras droit en miroir */

u16 __fastcall__ sea_news_f(u16 i);
extern u8 opt_val[];
void news_build(void)
{
    u8 i, r, k;
    fin_reset();
    for (i = 0; i < 32; ++i) pal_buf[i] = 0x0F;               /* noir jusqu'au choc */
    pal_buf[29] = 0x30; pal_buf[30] = 0x00;                   /* (sauf le journal qui tournoie) */
    pal_dirty = 1;
    chr_copy(BANK_NEWS2, n_chr, (u16)N_RULE << 4, sizeof n_chr);      /* (données : gmnews2.c) */
    G->nl = 0;
    /* titre du journal */
    big_txt(2, "LA GAZETTE MARTINOT");   /* (3.95 : une rangée plus bas, la mini NES rogne le haut de l'image) */
    row_fill(4, 1, 30, N_RULE2);
    txt_at(2, 5, "ÉDITION SPÉCIALE");
    txt_at(24, 5, "1 EURO");
    row_fill(6, 1, 30, N_RULE);
    /* gros titre */
    big_txt(7, opt_val[25] ? (const char *)far_call(25, (void *)sea_news_f, 0) : c_slam ? (const char *)"GRAND CHELEM !" : c_type == CT_GRAND ? (const char *)"SACRE HISTORIQUE !" : (const char *)"ROI DU MONDE !");   /* (3.94b) saison mondiale : « CHELEM DE MAI ! » (seanews.c) */
    /* photo : cadre, public en trame, sol */
    for (r = 10; r < 22; ++r) {
        vram_adr(NTADR(1, r));
        for (i = 0; i < 13; ++i) {
            k = r < 16 ? N_HT : N_FLOOR;
            if (r == 10) k = N_FH;
            else if (r == 21) k = N_FHB;
            if (i == 0) k = N_FVR;        /* (3.64 : traits contre la photo, raccordés aux lignes du haut et du bas ; */
            else if (i == 12) k = N_FV;   /*  avant, le trait gauche touchait le bord noir de l'écran) */
            vram_put(k);
        }
    }
    /* légende : le champion */
    txt_at(2, 22, char_name[c_pl[0]]);
    if (c_dbl) { txt_at((u8)(3 + slen(char_name[c_pl[0]])), 22, "ET"); txt_at((u8)(6 + slen(char_name[c_pl[0]])), 22, char_name[c_pl2[0]]); }
    /* (3.58) l'article : écrit ligne par ligne avant le choc (gmnews2.c) */
    row_fill(23, 1, 30, N_RULE);
    /* (3.58) la photo : le champion agrandi (x 2, sprites $90-$A7, en double
       le partenaire en $A8-$BF) et la coupe (sprites $00-$0F), comme au
       podium ; hors des tuiles sources des poses ($10-$89, $C1 et plus),
       qu'une copie en $20 écrasait en cours de route ; avant que le
       journal qui tournoie n'occupe le jeu de poses ; l'article du bas : gmnews2.c (texte en banque 22) */
    /* (3.59) la pose du podium (bras levés vers la coupe) ;
       Margaux : bras levés du jeu C, sans raquette */
    if (!big_troph(0, 0x90)) { big_person(c_pl[0], POSE_CHEER, 0x1000, 0x90); far_call(26, (void *)news_fix, 0x90); far_call(26, (void *)outline_f, 0x90); }
    else if (!c_dbl) far_call(26, (void *)armtop_f, 0x1090);   /* (3.61) comme au podium : avant-bras droits jusqu'aux poings */
    if (c_dbl && !big_troph(1, 0xA8)) { big_person(c_pl2[0], POSE_CHEER, 0x1000, 0xA8); far_call(26, (void *)news_fix, 0xA8); far_call(26, (void *)outline_f, 0xA8); }
    s2x_cup(0x1000, 0x00);   /* (3.59 : adoucie, podium.c) */
    far_call(26, (void *)hand_f, 0);   /* (3.61) le poing ($3C), après les agrandissements (tuiles sources) */
    chr_copy(26, n_spin, 0x1000 + ((u16)SPIN_T << 4), sizeof n_spin);   /* (gmspin.c, banque 26) */
    gm_st = 6; pod_t = 0;
    sfx_hush();
    ppu_on();
}

