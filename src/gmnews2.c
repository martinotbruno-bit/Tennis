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
#define PH_X    60                  /* photo : pieds du champion */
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
static const u8 n_pal[32] = {
    0x30, 0x10, 0x00, 0x0F, 0x30, 0x10, 0x00, 0x0F, 0x30, 0x10, 0x00, 0x0F, 0x30, 0x10, 0x00, 0x0F,
    0x30, 0x0F, 0x0F, 0x0F, 0x30, 0x0F, 0x0F, 0x0F, 0x30, 0x28, 0x10, 0x17, 0x30, 0x30, 0x00, 0x0F,
};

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
        if (t == T_SLAM + 1) {
            /* poses du jeu F (la photo) à la place du journal qui tournoyait :
               rendu coupé, l'écran reste blanc (couleur de fond) */
            fade_skip = 1; ppu_off();
            chr_copy(BANK_SWAP, swap_nude ? swap_nudeF : swap_chrF, 0x1000 + ((u16)SWAP_BASE << 4), 29 << 4);
            ppu_on();
        }
        if (t == T_SLAM + 4) {
            for (i = 0; i < 32; ++i) pal_buf[i] = n_pal[i];
            pal_set_player(0, c_pl[0]);
            if (c_dbl) pal_set_player(1, c_pl2[0]);
            music_play(MUS_VICTORY);
        }
        /* secousse */
        k = (u8)(t - T_SLAM);
        scroll_x = (u8)(k < 12 && (k & 2) ? 2 : 0);
        /* la photo : le champion brandit la coupe */
        if (t >= T_SLAM + 4) {
            k = (u8)(POSE_VRUN1 + ((t >> 5) & 1));
            if (c_dbl) spr_person(PH_X + 24, PH_Y, c_pl2[0], 1, k, 1, 1);
            spr_person(PH_X, PH_Y, c_pl[0], 1, k, 0, 0);
            y = (u8)(PH_Y - 38);
            spr1(PH_X - 8, y, trophy_tile, 2); spr1(PH_X, y, (u8)(trophy_tile + 1), 2);
            spr1(PH_X - 8, (u8)(y + 8), (u8)(trophy_tile + 2), 2); spr1(PH_X, (u8)(y + 8), (u8)(trophy_tile + 3), 2);
        }
        if (t == T_FREE) { pod_busy = 0; vbuf_text(9, 29, "A : CONTINUER", 13); }
    }
    spr_end();
}
