/* Royal Martinot — (3.55) la une du journal : animation (gmnews.c :
   la page, banque 8). Banque 22.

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
#define GMNEWS_TICK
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

#define T_SLAM  72
#define T_FREE  150
#define SPIN_T  SWAP_BASE           /* (zone du jeu de poses C ; le jeu F au choc) */
#define PH_X    60                  /* photo : milieu du champion (3.58 : agrandi), pieds */
#define PH_Y    172

typedef struct {
    u8 nl;          /* lettres doublées posées */
    u8 lc[40];      /* leurs caractères */
    u8 d[16];
    char b[24];
    u8 ar;          /* (3.58) rangée de l'article */
} NS;
#define G ((NS *)zb_nt)

/* (3.94) lunettes de soleil toujours sombres : sur les images en grand, elles
   prennent la couleur des cheveux (couleur 3) ; un joueur créé qui les porte
   a des cheveux clairs assombris (même famille) */
u8 * __fastcall__ cu_find(u8 c);
#pragma static-locals(push, off)
static void hd_glass(u8 i, u8 c)
{
    const u8 *pf = cu_find(c);
    u8 h;
    if (!pf || ((pf[8] >> 2) & 3) != 2) return;
    h = pal_buf[i];
    pal_buf[i] = (u8)(h == 0x37 ? 0x08 : (h == 0x30 || h == 0x10) ? 0x00 : h == 0x17 ? 0x07 : h);
}
#pragma static-locals(pop)
/* page : blanc, gris clair, gris, noir (texte) ; sprites : champion,
   partenaire, coupe, journal */
static const u8 n_pal[32] = {
    0x30, 0x10, 0x00, 0x0F, 0x30, 0x30, 0x00, 0x0F, 0x30, 0x10, 0x00, 0x0F, 0x30, 0x10, 0x00, 0x0F,
    0x30, 0x0F, 0x0F, 0x0F, 0x30, 0x0F, 0x0F, 0x0F, 0x30, 0x28, 0x17, 0x38, 0x30, 0x30, 0x00, 0x0F,
};
/* (3.58) attributs : palette 1 (l'ombre de la police en blanc : lettres
   nettes) partout, palette 0 (gris) dans la photo (colonnes 0-13, rangées
   10-21) */
static const u8 n_at[64] = {
    0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55,
    0x05, 0x05, 0x05, 0x45, 0x55, 0x55, 0x55, 0x55, 0x00, 0x00, 0x00, 0x44, 0x55, 0x55, 0x55, 0x55,
    0x00, 0x00, 0x00, 0x44, 0x55, 0x55, 0x55, 0x55, 0x50, 0x50, 0x50, 0x54, 0x55, 0x55, 0x55, 0x55,
    0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05,
};
u16 __fastcall__ news_art_f(u16 i);   /* (3.62) article du bas : newsart.c, banque 23 (3.65 ; avant : gmnews3.c, banque 25) */
u16 __fastcall__ news_col_f(u16 j);   /* (3.58) gmnews3.c, banque 25 */
#define BANK_NEWS3 25

/* champion agrandi (x 2) : 4 x 6 sprites depuis la tuile t (ordre de
   big_person, podium.c) ; coupe : 4 x 4 */
static void big_spr(u8 x, u8 y, u8 t, u8 rows, u8 pal)
{
    u8 r, c;
    for (r = 0; r < rows; ++r)
        for (c = 0; c < 4; ++c)
            spr1((u8)(x + c * 8), (u8)(y + r * 8), (u8)(t + ((r >> 1) * 2 + (c >> 1)) * 4 + (r & 1) * 2 + (c & 1)), pal);
}

/* le journal qui tournoie et grandit : taille z (0 à 3 : 8, 16, 24, 32
   px ; dessins : n_fofs), pas st 0-7 (45° chacun ; 0°, 45° et 90° dessinés,
   les autres par miroirs ; la plus petite n'a pas de 90°, la plus grande que
   0°), centre (x, y) */
static const u8 sz_f[4] = { 0, 2, 5, 8 }, sz_na[4] = { 2, 3, 3, 1 };
static void spin(u8 x, u8 y, u8 z, u8 st)
{
    u8 ang, h, v, ty, tx, m, a, n, o, hx;
    n = (u8)(z + 1); hx = (u8)(n << 2);
    ang = (u8)((st & 1) ? 1 : (st & 2) ? 2 : 0);
    h = v = (u8)(st >= 4);
    if (st == 3) { v = 1; h = 0; }
    else if (st == 7) { h = 1; v = 0; }
    if (ang >= sz_na[z]) ang = 0;
    o = n_fofs[(u8)(sz_f[z] + ang)];
    a = (u8)(3 | (h ? 0x40 : 0) | (v ? 0x80 : 0));
    for (ty = 0; ty < n; ++ty)
        for (tx = 0; tx < n; ++tx, ++o) {
            m = n_smap[o];
            if (m == 0xFF) continue;
            spr1((u8)(x - hx + (h ? n - 1 - tx : tx) * 8), (u8)(y - hx + (v ? n - 1 - ty : ty) * 8), (u8)(SPIN_T + m), a);
        }
}

/* spirale : rayon décroissant, 8 directions */
static const s8 n_dx[8] = { 0, 11, 16, 11, 0, -11, -16, -11 };

void news_tick(void)
{
    u16 t = pod_t;
    u8 i, k, y, r;
    spr_begin();
    if ((u8)t == 1) vbuf_raw(0x23C0, n_at, 64);
    else if (t >= 2 && t < 7) far_call(23, (void *)news_art_f, (u16)(t - 2));
    else if (t >= 8 && t < 19) far_call(BANK_NEWS3, (void *)news_col_f, (u16)(t - 8));
    if (t < T_SLAM) {
        if ((u8)t == 1) sfx_canon();
        /* arrivée en spirale vers le centre, en grandissant ; à la fin, à plat */
        k = (u8)(t >> 1);
        r = (u8)(T_SLAM - t);
        i = (u8)((t >> 2) & 7);
        y = (u8)(t < 16 ? 0 : t < 36 ? 1 : t < 58 ? 2 : 3);
        spin((u8)(128 + ((n_dx[i] * (s8)(r >> 1)) >> 4)), (u8)(116 + ((n_dx[(u8)(i + 6) & 7] * (s8)(r >> 1)) >> 4)), y, (u8)(y == 3 ? 0 : k & 7));
        if (((u8)t & 15) == 8) sfx_menu_move();
    } else {
        if (t == T_SLAM) {
            for (i = 0; i < 32; ++i) pal_buf[i] = 0x30;      /* éclair */
            pal_dirty = 1;
            sfx_canon(); sfx_crowd(7);
        }
        if (t == T_SLAM + 4) {
            for (i = 0; i < 32; ++i) pal_buf[i] = n_pal[i];
            pal_set_player(0, c_pl[0]);
            if (c_dbl) pal_set_player(1, c_pl2[0]);
            hd_glass(19, c_pl[0]); if (c_dbl) hd_glass(23, c_pl2[0]);
            /* (3.67) plus de fanfare : l'hymne continue */
        }
        /* secousse */
        k = (u8)(t - T_SLAM);
        scroll_x = (u8)(k < 12 && (k & 2) ? 2 : 0);
        /* (3.58) la photo : le champion agrandi brandit la coupe (en double,
           les deux, la coupe au-dessus d'eux : 8 sprites par ligne au plus) */
        if (t >= T_SLAM + 4) {
            k = (u8)(((u8)t >> 4) & 1);                  /* (la coupe monte et descend d'un pixel) */
            if (c_dbl) {
                big_spr(PH_X - 40, PH_Y - 48, 0x90, 6, 0);
                big_spr(PH_X + 8, PH_Y - 48, 0xA8, 6, 1);
                big_spr(PH_X - 16, (u8)(PH_Y - 80 - k), 0x00, 4, 2);
            } else {
                big_spr(PH_X - 16, PH_Y - 48, 0x90, 6, 0);
                if (c_pl[0] == 16) big_spr(PH_X - 16, (u8)(PH_Y - 81 - k), 0x00, 4, 2);   /* (Margaux : sa pose de joie) */
                else {
                    /* (3.61) comme au podium : la coupe tenue par le socle,
                       les poings de part et d'autre (les deux coins de la
                       rangée du socle, à 1 pixel de socle chacun, laissés
                       aux poings : 8 sprites par ligne) */
                    big_spr(PH_X - 16, (u8)(PH_Y - 78 - k), 0x00, 3, 2);
                    spr1(PH_X - 8, (u8)(PH_Y - 54 - k), 0x0B, 2);
                    spr1(PH_X, (u8)(PH_Y - 54 - k), 0x0E, 2);
                    spr1(PH_X - 16, (u8)(PH_Y - 53 - k), 0x3C, 0);
                    spr1(PH_X + 8, (u8)(PH_Y - 53 - k), 0x3C, 0x40);
                }
            }
        }
        if (t == T_FREE) { pod_busy = 0; vbuf_text(18, 22, "A : CONTINUER", 13);   /* (3.95 : à droite de la légende ; la rangée 29 est rognée sur mini NES) */ }
    }
    spr_end();
}
