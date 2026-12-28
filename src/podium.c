/* Royal Martinot — podium d'une compétition gagnée (banque BANK_PODIUM).
 *
 * Les 3 premiers montent sur un podium centré, posé sur le court de la
 * compétition, en taille double (32 x 48 px). La NES ne sait pas agrandir les
 * sprites : chaque personnage (6 tuiles de 8 x 8) est agrandi à l'écran
 * construit (rendu coupé) en 24 tuiles, chaque pixel devenant 2 x 2.
 *  - joueurs : tuiles du DÉCOR (à partir de $60, à la place des tuiles du
 *    court, du logo, etc., inutiles ici), une palette du décor chacun ;
 *  - coupe agrandie (et, en double, le 3e) : tuiles de SPRITES, à la place des
 *    personnages vus de dos (inutiles ici).
 * Toute la CHR-RAM est rechargée depuis la banque 2 en quittant l'écran
 * (chr_reload).
 *
 * Palettes du décor : 0 = court (fond), haut des marches, marches, blanc ;
 * 1 à 3 = un joueur chacune. En double, il faudrait 6 palettes : les deux
 * vainqueurs et le capitaine finaliste sont dans le décor, le capitaine
 * classé 3e est en sprites (24 sprites, palette de sprites 0) ; le nom des
 * équipes complètes est écrit sous chaque marche. */
#include "app.h"
#include "gfx.h"
#include "audio.h"
#include "assets.h"
#include "game.h"
#include "comp.h"
void pod_extra_build(void);
void pod_decor(void);                  /* (poddecor.s, banque 26) */
#define BANK_DECOR 26
u16 __fastcall__ pod_extra_tick(u16 t);
u16 __fastcall__ sea_cal_f(u16 op);   /* (3.94b, seasend.c) */
u16 __fastcall__ sea_stage_f(u16 op);   /* (4.00, seastage.c, banque 24) */
void news_build(void);
extern u8 opt_val[];

#define BANK_CLAP 12                   /* (3.18c) clap.s, assets_clap.c */
u16 __fastcall__ clap_build_f(u16 u);   /* (3.18c, clap.s) */
u16 __fastcall__ troph_ram_f(u16 w);    /* (3.59, clap.s) */
u16 __fastcall__ idle_fix(u16 t);       /* (3.61, s2x.s) */
u16 __fastcall__ armtop_f(u16 t);
u16 __fastcall__ clap_tick_f(u16 clap);
void pod_fx(void);              /* (3.52) podfx.s, même banque */
/* (3.53) gment.s, gmz.s ; (3.54) en banque 27 */
#define BANK_GM 27
void gm_enter_build(void);      /* entrée de nuit du Grand Martinot */
void gm_enter_tick(void);
void __fastcall__ gm_banner(u8 type);   /* bandeau en grandes lettres d'or */
void gm_fx(void);
void gm_stage(void);   /* (3.57) gmshow.c */
void gm_beams(void);
#pragma static-locals(on)

#define PPU_DATA (*(volatile u8 *)0x2007)

#define T_PLAYER 0x60          /* 3 joueurs x 24 tuiles du décor : $60..$A7 */
#define T_TOP    0xA8          /* haut de marche */
#define T_FACE   0xA9          /* marche */
#define T_DIGIT  0xAA          /* chiffres 1, 2, 3 sur les marches ($AA..$AC) */
#define T_HL     0xAD          /* ligne blanche horizontale */
#define T_VL     0xAE          /* ligne blanche verticale */
#define T_CTL    0xAF          /* coin haut-gauche */
#define T_CTR    0xB0          /* coin haut-droite */
#define T_ALT    0xB3          /* (3.17) poses de rechange du ou des vainqueurs : $B3..$E2 (48 tuiles) */
#define S_CUP    0x10          /* coupe agrandie : 16 tuiles de sprites */
#define S_THIRD  0x20          /* 3e (double) : 24 tuiles de sprites */

/* remise des médailles (compétitions classiques) : RAM de
   cartouche libre (bloc SAVEDATA, non sauvegardé) */
#define S_HAND   0x3C          /* (3.61) poing du vainqueur qui tient le socle (s2x.s, idle_fix) */
#define S_MED    0x38          /* ruban, médailles or, argent, bronze : 4 tuiles de sprites */
#ifndef CUP_R
#define CUP_R    66            /* (3.61) coupe tenue par le socle, posé sur le haut de la tête (avant : 65) */
#endif
#define MED_T0   210           /* trames de la remise, avant la coupe */
#pragma bss-name(push, "SAVEDATA")
u8 pod_busy;                   /* 1 : la cérémonie retient A (screens.c) */
u8 gm_st;                      /* 1 entrée de nuit, 3 gros plan du Grand Martinot (podfx.s, clap.s) ; (3.55) 4 tour d'honneur, 5 parade, 6 une du journal */
u16 pod_t;                     /* (3.52 : lus par podfx.s, sauts et applaudissements) */
u8 pal_sv[16], fl_t, medals;
static u8 med_x[4], med_y[4], med_ty[4], med_c[4], n_med;
#pragma bss-name(pop)
#pragma bss-name(push, "SAVEDATA")    /* (zone de sauvegarde libre, hors du bloc sauvegardé ; libère la RAM de travail) */
u8 pod_new;
/* src (16), out (64), at (64) : un seul bloc, pod_buf ; hors du
   podium, il garde la sauvegarde du match en cours (career.c) */
u8 pod_buf[144];
#define src pod_buf
#define out (pod_buf + 16)
#define at (pod_buf + 80)
u8 cup_t;
static u8 fw_c, third_c;
#pragma bss-name(push, "VRAMBUF")       /* (3.38 : en RAM interne ; SAVETAIL garde l'album) */
u8 win_x, win_p;                       /* (3.17) colonne du vainqueur (agrandi) ; pose affichée : 0 repos, 1 poing, 2 bras levés */
#pragma bss-name(pop)
#pragma bss-name(pop)

/* variante de bras de la tête de Margaux par pose (comme sprp.s) */
/* couleur de la surface (fond universel) ; Margaux : rose */
static const u8 surf_col[7] = { 0x26, 0x1A, 0x12, 0x13, 0x28, 0x21, 0x25 };   /* (3.35 : gazon $1A, comme le court) */

/* une tuile source (adresse PPU sa) -> 4 tuiles agrandies (haut-gauche,
   haut-droite, bas-gauche, bas-droite) à partir de l'adresse PPU da
   (3.52 : en assembleur, podfx.s) */
/* personnage c, vu de face, dans la pose donnée : 24 tuiles à partir de la
   tuile dst de la table base ($0000 décor, $1000 sprites). Tuile source k
   (rangée k/2, colonne k&1) -> tuiles dst + 4k .. dst + 4k + 3 */
/* (3.59) agrandissement adouci (Scale2x, s2x.s) : paramètres à la fin de
   zb_nt (tuiles sources, hauteur, table et tuile de destination) */
extern u8 zb_nt[240];
void s2x_go(void);
u16 __fastcall__ outline_f(u16 t);  /* (3.60, s2x.s, banque 26) : contour sombre */
u16 __fastcall__ sleeve_f(u16 t);   /* (3.60, s2x.s, banque 26) : manches de polo */
#define BANK_FIX 26
static void s2x(u8 h, u16 base, u8 dst)
{
    zb_nt[236] = (u8)(h * 8); zb_nt[237] = (u8)((base >> 8) | (zb_nt[237] & 0x80)); zb_nt[238] = dst;   /* (3.93 : bit 7, source déjà en RAM, big_acc) */
    s2x_go();
}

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
/* (3.93) joueur créé avec un accessoire : les 6 tuiles sources copiées en
   RAM (SRC de s2x.s), le sprite de l'accessoire vu de face (sprp.s : $FA
   casquette, $FD lunettes, $FE bandeau) collé sur la tête (x + 4, y 0 : à
   cheval sur les 2 tuiles du haut), puis agrandi depuis la RAM (BH bit 7) */
u8 * __fastcall__ cu_find(u8 c);
#pragma static-locals(push, off)   /* (variables sur la pile : la RAM cartouche est pleine) */
#define PPUA (*(volatile u8 *)0x2006)
#define PPUD (*(volatile u8 *)0x2007)
static void ppu_rd(u8 t, u8 *d)
{
    u8 i;
    PPUA = (u8)(0x10 | (t >> 4)); PPUA = (u8)(t << 4);
    i = PPUD;
    for (i = 0; i < 16; ++i) d[i] = PPUD;
}
static void big_acc(u8 c)
{
    u8 *pf = cu_find(c), *src = zb_nt + 40, a, t, i, k, m, *acc = zb_nt + 200;
    if (!pf || cfg.env == ENV_NUDE) return;
    a = (u8)((pf[8] >> 2) & 3);
    t = (u8)(a == 1 ? 0xFA : a == 2 ? 0xFD : a == 3 && (pf[8] & 2) ? 0xFE : 0);
    if (!t) return;
    for (k = 0; k < 6; ++k) ppu_rd(zb_nt[(u8)(230 + k)], src + k * 16);
    ppu_rd(t, acc);
    for (i = 0; i < 8; ++i)
        for (k = 0; k < 2; ++k) {
            u8 p0 = k ? (u8)(acc[i] << 4) : (u8)(acc[i] >> 4), p1 = k ? (u8)(acc[i + 8] << 4) : (u8)(acc[i + 8] >> 4);
            m = (u8)~(p0 | p1);
            src[k * 16 + i] = (u8)((src[k * 16 + i] & m) | p0);
            src[k * 16 + i + 8] = (u8)((src[k * 16 + i + 8] & m) | p1);
        }
    zb_nt[237] = 0x80;          /* (s2x : la table de destination y est ajoutée) */
}
#pragma static-locals(pop)
void big_person(u8 c, u8 pose, u16 base, u8 dst)   /* (3.58 : aussi pour la photo du journal, gmnews.c ; 3.59 : adouci, s2x) */
{
    u8 k, m = (u8)(person_row[1] + pose * 3);
    u8 *tl = zb_nt + 230;
    const u8 *map = char_female[c] ? person_map_f : person_map_m;
    zb_nt[237] = 0;
    for (k = 0; k < 6; ++k) {
        tl[k] = row_tile(map[m + (k >> 1)] | ((u16)(k & 1) << 8));   /* (3.22) rangée -> tuile */
        if (c == 16 && k < 2) bank_read(19, tl + k, (k ? marg_mapr : marg_map) + NPOSE + pose, 1);   /* Margaux (de face ; tables en banque 19) */
    }
    big_acc(c);                                   /* (3.93) accessoire du joueur créé */
    s2x(3, base, dst);
    far_call(BANK_FIX, (void *)outline_f, dst);   /* (3.60) contour sombre, comme l'affiche */
}
/* (3.59) journal : le vainqueur w bras levés vers la coupe, adouci, avec
   son contour sombre (3.60), en tuiles dst de la table $1000 ; 0 pour Margaux */
u8 big_troph(u8 w, u8 dst)
{
    if (!far_call(BANK_CLAP, (void *)troph_ram_f, w)) return 0;
    zb_nt[237] = 0;
    s2x(3, 0x9000, dst);
    far_call(BANK_FIX, (void *)sleeve_f, dst);
    far_call(BANK_FIX, (void *)outline_f, dst);
    return 1;
}
/* (3.59) la coupe adoucie (4 tuiles sources : trophy_tile + 0..3) */
void s2x_cup(u16 base, u8 dst)
{
    u8 i;
    for (i = 0; i < 4; ++i) zb_nt[(u8)(230 + i)] = (u8)(trophy_tile + i);
    zb_nt[237] = 0;
    s2x(2, base, dst);
    far_call(BANK_FIX, (void *)outline_f, 0x200 | dst);   /* (3.60) contour brun */
}

/* palette du bloc de 16 x 16 px (colonne bx, rangée by de blocs) */
static void blk(u8 bx, u8 by, u8 pal)
{
    u8 i = (u8)((by >> 1) * 8 + (bx >> 1)), sh = (u8)(((by & 1) << 2) | ((bx & 1) << 1));
    at[i] = (u8)((at[i] & (u8)~(3 << sh)) | (pal << sh));
}

/* joueur agrandi dans le décor : coin (x, y) en tuiles (pairs), palette pal */
static void put_big(u8 x, u8 y, u8 dst, u8 pal)
{
    u8 r, c;
    for (r = 0; r < 6; ++r) {
        vram_adr(NTADR(x, y + r));
        for (c = 0; c < 4; ++c)
            vram_put((u8)(dst + ((r >> 1) * 2 + (c >> 1)) * 4 + (r & 1) * 2 + (c & 1)));
    }
    for (r = 0; r < 3; ++r) { blk((u8)(x >> 1), (u8)((y >> 1) + r), pal); blk((u8)((x >> 1) + 1), (u8)((y >> 1) + r), pal); }
}

/* marche : colonnes x .. x+w-1, de la rangée top à la rangée 24 ; chiffre n */
static void step(u8 x, u8 w, u8 top, u8 n)
{
    u8 r;
    vram_adr(NTADR(x, top));
    vram_fill(T_TOP, w);
    for (r = (u8)(top + 1); r <= 24; ++r) {
        vram_adr(NTADR(x, r));
        vram_fill(T_FACE, w);
    }
    vram_adr(NTADR(x + ((w - 1) >> 1), top + 1));
    vram_put((u8)(T_DIGIT + n - 1));
}

static u8 slen(const char *s) { u8 n = 0; while (s[n]) ++n; return n; }
static void txt_c(u8 y, const char *s) { txt_at((u8)((32 - slen(s)) >> 1), y, s); }
/* nom (simple) ou équipe (double) centré sous une marche */
static void label(u8 x, u8 w, u8 i)
{
    static char b[8];
    u8 n;
    if (c_dbl) team_label(c_pl[i], c_pl2[i], b);
    else {
        /* simple : nom entier (MARGAUX déborde d'une case, toujours centré) */
        const char *p = chr_nm(c_pl[i]);
        for (n = 0; n < 7 && p[n] > ' '; ++n) b[n] = p[n];
        b[n] = 0;
    }
    txt_at((u8)(x + (w >> 1) - (slen(b) >> 1)), 26, b);
}

/* tuile unie de 8 octets répétés par plan */
static void tile8(u8 t, u8 p0, u8 p1)
{
    u8 i;
    vram_adr((u16)t << 4);
    for (i = 0; i < 8; ++i) vram_put(p0);
    for (i = 0; i < 8; ++i) vram_put(p1);
}
static void make_tiles(void)
{
    u8 i, n;
    /* haut de marche : 2 lignes claires (couleur 1), puis la marche (couleur 2) */
    vram_adr((u16)T_TOP << 4);
    for (i = 0; i < 8; ++i) vram_put((u8)(i < 2 ? 0xFF : 0x00));
    for (i = 0; i < 8; ++i) vram_put((u8)(i < 2 ? 0x00 : 0xFF));
    tile8(T_FACE, 0x00, 0xFF);
    /* chiffres blancs (couleur 3) sur la marche (couleur 2), d'après la police :
       (3.67) son 2e plan, le dessin seul (le 1er plan porte aussi l'ombre de
       la police des menus : les chiffres sortaient flous) */
    for (n = 0; n < 3; ++n) {
        vram_adr((u16)(('1' + n) << 4) | 8);
        src[0] = PPU_DATA;               /* lecture à vide (tampon du PPU) ; « (void) » serait supprimé par cc65 */
        for (i = 0; i < 8; ++i) src[i] = PPU_DATA;
        vram_adr((u16)(T_DIGIT + n) << 4);
        for (i = 0; i < 8; ++i) vram_put(src[i]);
        for (i = 0; i < 8; ++i) vram_put(0xFF);
    }
    /* lignes du court (couleur 3) */
    vram_adr((u16)T_HL << 4);
    for (n = 0; n < 2; ++n) for (i = 0; i < 8; ++i) vram_put((u8)(i == 3 || i == 4 ? 0xFF : 0x00));
    tile8(T_VL, 0x18, 0x18);
    vram_adr((u16)T_CTL << 4);
    for (n = 0; n < 2; ++n) for (i = 0; i < 8; ++i) vram_put((u8)(i < 3 ? 0x00 : i < 5 ? 0x1F : 0x18));
    vram_adr((u16)T_CTR << 4);
    for (n = 0; n < 2; ++n) for (i = 0; i < 8; ++i) vram_put((u8)(i < 3 ? 0x00 : i < 5 ? 0xF8 : 0x18));
}

/* tuiles de sprites des médailles : ruban en V (couleur 2), disques or (1),
   argent (2), bronze (3) */
static void medal_tiles(void)
{
    static const u8 rib[8] = { 0x81, 0x42, 0x42, 0x24, 0x24, 0x18, 0x18, 0x00 };
    static const u8 disc[8] = { 0x00, 0x3C, 0x7E, 0x7E, 0x7E, 0x7E, 0x3C, 0x00 };
    u8 i, k;
    vram_adr(0x1000 + ((u16)S_MED << 4));
    for (i = 0; i < 8; ++i) vram_put(0);
    for (i = 0; i < 8; ++i) vram_put(rib[i]);
    for (k = 1; k < 4; ++k) {
        for (i = 0; i < 8; ++i) vram_put((u8)(k & 1 ? disc[i] : 0));
        for (i = 0; i < 8; ++i) vram_put((u8)(k & 2 ? disc[i] : 0));
    }
}
static void medal_at(u8 x, u8 row, u8 c)
{
    med_x[n_med] = x; med_ty[n_med] = (u8)(row * 8 + 18); med_y[n_med] = 0; med_c[n_med] = c;
    ++n_med;
}

/* ====================================================================== */
/* Grand Martinot et Martinworld Tour : remise du trophée, puis (3.55) le   */
/* tour d'honneur, la parade en ville et la une du journal.                */
/*  - (3.53) entrée de nuit (3.54 : gmshow.c), puis le gros plan du podium  */
/*    dans sa version du Grand Martinot (gm_st = 3) ;                       */
/*  - gm_st 4 : tour d'honneur (gmtour.c, banque 23), 5 : parade (gmpar.c,  */
/*    banque 27), 6 : une du journal (gmnews.c, banque 8 ; gmnews2.c, 22) : */
/*    main (pod_busy = 0) : A passe au champion (HD).                       */
/* A avance (pod_busy : screens.c ne quitte l'écran qu'à la fin).           */
/* ====================================================================== */
#pragma static-locals(off)          /* variables locales sur la pile : RAM pleine */
#define BANK_TOUR 23
#define BANK_PAR  27
#define BANK_NEWS2 22
void tour_build(void); void tour_tick(void);
void par_tick(void); void news_tick(void);
u16 __fastcall__ gm_fin_go(u16 k);
u16 __fastcall__ gm_skip_f(u16 k);
u8 gm_jump;                         /* séquences cachées (seq.s) : scène demandée (gm_fin_seq, gmtour.c) */
static void gm_tick(void)
{
    u8 k;
    if (gm_jump) { k = gm_jump; gm_jump = 0; far_call(BANK_TOUR, gm_fin_go, k); return; }
    if (pod_t < 0xFFFF) ++pod_t;
    if (gm_st == 1) bank_call(BANK_GM, gm_enter_tick);   /* (3.53) entrée de nuit (3.54 : gmshow.c) */
    else if (gm_st == 4) bank_call(BANK_TOUR, tour_tick);
    else if (gm_st == 5) bank_call(BANK_PAR, par_tick);
    else bank_call(BANK_NEWS2, news_tick);
}
#pragma static-locals(on)

void podium_build(void)
{
    static char b[32];
    u8 i, sc, w, x1, x2, x3, wc, light, gm;
    COMP(comp_podium, 0);
    /* (3.53) Grand Martinot : l'entrée de nuit d'abord (3.54 : gmshow.c), qui
       revient ici avec gm_st = 3 pour le gros plan */
    gm = (u8)(c_type >= CT_GRAND);
    if (gm && gm_st != 3) {
        gm_st = 1; pod_busy = 1; pod_t = 0;
        bank_call(BANK_GM, gm_enter_build);   /* (3.54 : gmshow.c, avec son bandeau) */
        return;
    }
    pod_busy = (u8)(gm || (opt_val[25] && far_call(4, (void *)sea_cal_f, 10) == 4)); gm_st = (u8)(gm ? 3 : 0);   /* (3.94b) saison mondiale, Chelem gagné : la une du journal ensuite */
    for (i = 0; i < 64; ++i) at[i] = 0;
    make_tiles();

    /* palettes : court, marches grises, blanc (noir sur les surfaces claires) */
    sc = c_env == ENV_MARGAUX ? 6 : c_surf;
    light = (u8)(!gm && (sc == 4 || sc == 5));
    pal_buf[0] = pal_buf[16] = gm ? 0x01 : surf_col[sc];   /* (Grand Martinot : de nuit) */
    pal_buf[1] = 0x10; pal_buf[2] = 0x06;   /* (marches, tapis et sièges rouge foncé) */
    pal_buf[3] = light ? 0x0F : 0x30;
    /* joueurs du décor : pal_set_player(61..63) écrit les palettes 1..3 du
       décor (16 + 4 x slot reboucle sur 8 bits) */
    pal_set_player(61, c_pl[0]);
    pal_set_player(62, c_dbl ? c_pl2[0] : c_pl[c_pod[1]]);
    pal_set_player(63, c_dbl ? c_pl[c_pod[1]] : c_pl[c_pod[2]]);
    hd_glass(7, c_pl[0]); hd_glass(11, c_dbl ? c_pl2[0] : c_pl[c_pod[1]]); hd_glass(15, c_dbl ? c_pl[c_pod[1]] : c_pl[c_pod[2]]);
    third_c = c_pl[c_pod[gm ? 1 : 2]];       /* (Grand Martinot en double : le finaliste en sprites) */
    /* sprites : 0 le 3e en double (sinon le vainqueur), 1 le 2e ; confettis */
    pal_set_player(0, c_dbl ? third_c : c_pl[0]);
    pal_set_player(1, c_pl[c_pod[1]]);
    hd_glass(19, c_dbl ? third_c : c_pl[0]); hd_glass(23, c_pl[c_pod[1]]);

    /* (le court : lignes, filet, chaise, tribunes du haut, ramasseurs, tapis :
       pod_decor, poddecor.s, banque 26) */

    /* podium centré : 2e à gauche, 1er au milieu (plus haut), 3e à droite */
    wc = c_dbl ? 10 : 6;
    w = (u8)(6 + wc + 6);
    x2 = (u8)((32 - w) >> 1); x1 = (u8)(x2 + 6); x3 = (u8)(x1 + wc);
    step(x1, wc, 18, 1);
    if (gm) {
        /* (3.53) une seule marche, dorée (palette 3 : or clair, or, brun),
           et le socle de la coupe à sa droite (colonnes 21-22) */
        step((u8)(21 + c_dbl), (u8)(2 - c_dbl), 20, 0);   /* (en double, la marche est plus large : une colonne, espacée) */
        for (i = 0; i < 16; ++i) {
            blk(i, 2, 3);                               /* bandeau en lettres d'or (gmz.s) */
            if (i >= (x1 >> 1) && i < (x1 >> 1) + 6 + c_dbl) for (w = 9; w < 12; ++w) blk(i, w, 3);   /* ((3.54) rangées 24-25 : le tapis rouge, palette 0) */
        }
        pal_buf[13] = 0x38; pal_buf[14] = 0x28; pal_buf[15] = 0x17;
        pal_buf[1] = 0x11;                              /* (3.54) faisceaux des projecteurs (3.57 : gm_beams, gm_fx, gmshow.c) */
    } else {
        step(x2, 6, 20, 2);
        step(x3, 6, 22, 3);
    }

    /* joueurs agrandis : vainqueur(s) bras levés, les autres au repos */
    if (c_dbl) {
        /* (3.17) les deux vainqueurs : au repos, puis bras levés avec la coupe */
        big_person(c_pl[0], POSE_IDLE, 0x0000, T_PLAYER);
        big_person(c_pl2[0], POSE_IDLE, 0x0000, T_PLAYER + 24);
        /* (3.60) la pose de joie, remplacée par les bras levés vers la coupe
           (troph_ram_f), seulement pour Margaux */
        if (c_pl[0] == 16) big_person(c_pl[0], POSE_JOY, 0x0000, T_ALT);
        if (c_pl2[0] == 16) big_person(c_pl2[0], POSE_JOY, 0x0000, T_ALT + 24);
        big_person(third_c, POSE_IDLE, 0x1000, S_THIRD);
        put_big((u8)(x1 + 1), 12, T_PLAYER, 1);
        put_big((u8)(x1 + 5), 12, T_PLAYER + 24, 2);
        if (!gm) {
            big_person(c_pl[c_pod[1]], POSE_IDLE, 0x0000, T_PLAYER + 48);
            put_big((u8)(x2 + 1), 14, T_PLAYER + 48, 3);
        }
    } else {
        /* (3.17) le vainqueur : au repos d'abord, puis le poing serré quand
           la médaille d'or arrive, les bras levés avec la coupe (poses de
           rechange en T_ALT, échangées dans le plan pendant le VBlank) */
        big_person(c_pl[0], POSE_IDLE, 0x0000, T_PLAYER);
        if (c_pl[0] == 16) big_person(c_pl[0], POSE_JOY, 0x0000, T_ALT + 24);   /* (3.60 : sinon remplacée par les bras levés) */
        big_person(c_pl[c_pod[1]], POSE_IDLE, 0x0000, T_PLAYER + 24);
        put_big((u8)(x1 + 1), 12, T_PLAYER, 1);
        put_big((u8)(x2 + 1), (u8)(gm ? 18 : 14), T_PLAYER + 24, 2);   /* (Grand Martinot : au pied de la marche) */
        if (!gm) {
            big_person(c_pl[c_pod[2]], POSE_IDLE, 0x0000, T_PLAYER + 48);
            put_big((u8)(x3 + 1), 16, T_PLAYER + 48, 3);
        }
    }
    far_call(BANK_FIX, (void *)idle_fix, 0);   /* (3.61) vainqueur(s) au repos sans raquette, main droite entière (s2x.s) */
    far_call(BANK_CLAP, (void *)clap_build_f, 0);   /* (3.18c) applaudissements des finalistes, vainqueur bras levés (clap.s) */
    /* (3.60) contour sombre des tuiles « mains jointes » ($E3, 12 par
       finaliste : buste 32 x 16, puis jambe droite 16 x 16), comme le reste
       du personnage (sinon il clignoterait à chaque battement) */
    for (i = 0; i < (u8)(c_dbl ? 1 : 2); ++i) {
        sc = (u8)(0xE3 + i * 12);
        zb_nt[236] = 8; zb_nt[237] = 0;
        far_call(BANK_FIX, (void *)outline_f, sc);
        zb_nt[236] = 8;
        far_call(BANK_FIX, (void *)outline_f, 0x400 | (u8)(sc + 8));
    }
    /* (3.59) le vainqueur bras levés vers la coupe, adouci (s2x en mode RAM) */
    for (i = 0; i < (u8)(c_dbl ? 2 : 1); ++i) {
        sc = (u8)far_call(BANK_CLAP, (void *)troph_ram_f, i);
        if (sc) { s2x(3, 0x8000, sc); far_call(BANK_FIX, (void *)sleeve_f, sc); far_call(BANK_FIX, (void *)outline_f, sc); if (!c_dbl) far_call(BANK_FIX, (void *)armtop_f, sc); }   /* (3.60 : contour sombre ; 3.61 : avant-bras droits jusqu'aux poings) */
    }
    /* coupe agrandie (sprites) */
    s2x_cup(0x1000, S_CUP);   /* (3.59 : adoucie) */

    win_x = (u8)(x1 + 1); win_p = 0;
    label(x2, 6, c_pod[1]);
    label(x1, wc, 0);
    if (!gm) label(x3, 6, c_pod[2]);

    /* textes centrés */
    for (i = 0; i < 15; ++i) b[i] = "ROYAL MARTINOT "[i];
    {
        static const char * const pod_name[NCT] = { "TOURNOI", "POULES", "CHAMPIONNAT", "", "PERSONNALISÉ", "GRAND RATINOT", "MW RAT TOUR" };
        const char *n = pod_name[c_type];
        u8 k = 15;
        if (opt_val[25]) { far_call(24, (void *)sea_stage_f, 8); n = comp_l1; k = 0; }   /* (4.00) saison mondiale : le nom du tournoi seul */
        while (*n && k < 15 + 12) b[k++] = *n++;
        b[k] = 0;
    }
    if (gm) far_call(BANK_GM, gm_banner, c_type);   /* (3.53) en grandes lettres d'or (gmz.s) */
    else txt_c(4, b);                /* bandeau (filets : pod_decor) */
    for (i = 0; i < 11; ++i) b[i] = "TROPHÉES : "[i];
    num2(b + 11, c_trophies); b[13] = 0;
    if (b[11] == ' ') { b[11] = b[12]; b[12] = 0; }   /* (2.98 : « TROPHEES : 3 », sans double espace) */
    /* (3.17 : une rangée d'écart, les lignes ne se touchent plus ; le
       premier titre débloque le club nudiste : ce message à la place du
       nombre de trophées, qui vaut 1) */
    /* « VAINQUEUR ! TROPHEES : 3 » sur une ligne, centrée (le premier titre
       débloque le club nudiste : ce message à la place du nombre) */
    {
        const char *p = gm ? (c_slam ? "GRAND CHELEM !" : "CHAMPION !") : c_type == CT_LEAGUE ? "CHAMPION !" : "VAINQUEUR !";
        if (pod_new) for (i = 0; i < 19; ++i) b[i] = "NUDISTE DÉBLOQUÉ !"[i];
        sc = (u8)(slen(p) + 1);
        if (gm || sc + slen(b) > 32) b[0] = 0;   /* (« GRAND CHELEM ! » : pas la place pour la suite ; (3.54) Grand Martinot : le titre seul, le déblocage est annoncé à l'entrée) */
        w = (u8)((32 - sc - slen(b)) >> 1);
        txt_at(w, 6, p);
        txt_at((u8)(w + sc), 6, b);
    }
    txt_c(27, gm ? "A : TOUR D'HONNEUR" : "A : RETOUR AU TITRE");   /* (3.98 : rangée 27, la 28 est coupée sur mini NES) */

    vram_adr(0x23C0);
    for (i = 0; i < 64; ++i) vram_put(at[i]);
    /* remise des médailles (compétitions classiques) : les joueurs
       apparaissent un à un (palettes du décor 1 à 3 masquées), puis les
       médailles descendent ; la coupe vient ensuite */
    medals = 1;                      /* (Grand Martinot : le même temps avant la coupe, sans médailles) */
    pod_t = 0;
    n_med = 0; fl_t = 0;
    for (i = 0; i < 16; ++i) pal_sv[i] = pal_buf[i];
    if (gm) {
        pal_buf[16 + 12] = pal_buf[0]; pal_buf[16 + 13] = 0x28; pal_buf[16 + 14] = 0x10; pal_buf[16 + 15] = 0x17;
    } else {
        medal_tiles();
        for (i = 5; i < 16; ++i) if (i & 3) pal_buf[i] = pal_buf[0];
        pal_buf[16 + 9] = 0x28; pal_buf[16 + 10] = 0x17; pal_buf[16 + 11] = 0x38;   /* (3.57) coupe dorée : or, ombre brune, reflet (avant : jaune pâle et gris, palette des menus) */
        pal_buf[16 + 12] = pal_buf[0]; pal_buf[16 + 13] = 0x28; pal_buf[16 + 14] = 0x10; pal_buf[16 + 15] = 0x17;
        if (c_dbl) {
            medal_at((u8)((x1 + 1) * 8 + 12), 12, 1); medal_at((u8)((x1 + 5) * 8 + 12), 12, 1);
            medal_at((u8)((x2 + 1) * 8 + 12), 14, 2); medal_at((u8)((((32 - 22) >> 1) + 16 + 1) * 8 + 12), 16, 3);
        } else {
            medal_at((u8)((x1 + 1) * 8 + 12), 12, 1); medal_at((u8)((x2 + 1) * 8 + 12), 14, 2); medal_at((u8)((x3 + 1) * 8 + 12), 16, 3);
        }
    }
    bank_call(BANK_TRAIN, pod_extra_build);     /* tribunes, plaque du finaliste (highlight.c) */
    bank_call(BANK_DECOR, pod_decor);           /* le court autour du podium (poddecor.s) */
    if (gm) {
        /* (3.54) la marche et le socle posés sur le bout du tapis rouge de
           l'entrée (rangée 24, comme la 25), puis les cônes de lumière des
           projecteurs sur les cases vides du court (gmz.s) */
        vram_adr(NTADR(x1 >> 1 << 1, 24));
        vram_fill(0x06, 12 + (c_dbl << 1));
        bank_call(BANK_GM, gm_stage);   /* (3.57 : scène de nuit, rampe et projecteurs ; avant, cônes fixes, gm_cones) */
    }
    pal_dirty = 1;
    cup_t = 0;
}

extern u8 oam_buf[256];
extern u8 oam_i;
#pragma zpsym("oam_i")
static const u8 conf_x[10] = { 20, 52, 84, 116, 148, 180, 212, 236, 36, 132 };
static const u8 conf_v[10] = { 1, 2, 1, 3, 2, 1, 2, 3, 2, 1 };
static const u8 conf_y0[10] = { 16, 39, 62, 85, 108, 131, 154, 177, 200, 23 };
#pragma bss-name(push, "SAVEDATA")    /* (RAM de cartouche libre, non sauvegardée : remis à zéro à chaque levée de coupe) */
static u8 conf_y[10];
#pragma bss-name(pop)
/* 4 x 4 sprites (coupe) ou 4 x 6 (joueur) à partir de l'entrée o de l'OAM */
static void big_spr(u8 o, u8 x, u8 y, u8 t, u8 rows, u8 pal)
{
    u8 r, c;
    for (r = 0; r < rows; ++r)
        for (c = 0; c < 4; ++c) {
            oam_buf[o] = (u8)(y + r * 8 - 1);
            oam_buf[o + 1] = (u8)(t + ((r >> 1) * 2 + (c >> 1)) * 4 + (r & 1) * 2 + (c & 1));
            oam_buf[o + 2] = pal;
            oam_buf[o + 3] = (u8)(x + c * 8);
            o += 4;
        }
}
/* remise des médailles : apparitions, flashs des photographes, médailles
   (entrées 54 à 61 de l'OAM, réécrites à chaque trame) */
static void medal_tick(void)
{
    u8 i, o, k;
    /* (3.52) les joueurs surgissent de derrière le podium en sautant sur leur
       marche, l'un après l'autre (podfx.s, pod_fx : flash, public, musique) */
    /* flashs des photographes : le fond blanchit 2 trames, de temps en temps */
    if (pod_t > 100 && pod_t < 420 && (u8)(pod_t * 37) < 6) fl_t = 2;
    if (fl_t) { --fl_t; pal_buf[0] = fl_t ? 0x30 : pal_sv[0]; pal_dirty = 1; }
    /* médailles : bronze, argent, puis or, du haut de l'écran au cou */
    for (i = 0; i < n_med; ++i) {
        k = (u8)(med_c[i] == 3 ? 120 : med_c[i] == 2 ? 145 : 170);
        if (pod_t >= k && med_y[i] < med_ty[i]) { med_y[i] += 3; if (med_y[i] > med_ty[i]) med_y[i] = med_ty[i]; }
        o = (u8)(216 + i * 8);
        if (pod_t < k) { oam_buf[o] = oam_buf[o + 4] = 0xFF; continue; }
        oam_buf[o] = (u8)(med_y[i] - 9); oam_buf[o + 1] = S_MED; oam_buf[o + 2] = 0x23; oam_buf[o + 3] = med_x[i];   /* (3.61) ruban derrière la tête */
        oam_buf[o + 4] = (u8)(med_y[i] - 1); oam_buf[o + 5] = (u8)(S_MED + med_c[i]); oam_buf[o + 6] = (u8)(med_y[i] < med_ty[i] ? 0x23 : 3);   /* (la médaille aussi, tant qu'elle descend) */ oam_buf[o + 7] = med_x[i];
    }
}

/* Coupe brandie au-dessus du ou des vainqueurs, feux d'artifice, confettis ;
   en double, le 3e en sprites agrandis. Pour tenir dans une image, seuls les
   éléments qui bougent sont réécrits à chaque trame, directement dans la
   copie de l'OAM : entrées 0-15 la coupe (hauteur), 16-19 et 60-61 les
   feux d'artifice (blancs, jaunes ; 62-63 la plaque du finaliste), 20-29 les confettis (hauteur, par addition), 30-53 le 3e
   (écrit une seule fois). */
u16 __fastcall__ joy_f(u16 a);   /* (3.62) joy.c */
extern u8 fw_o2;                /* train.c */
/* (3.17) pose du vainqueur agrandi : ses 24 tuiles du plan remplacées par
   celles d'une autre pose (6 rangées de 4 tuiles, par le tampon du VBlank :
   42 octets) ; en double, les deux vainqueurs côte à côte (2 x 4 tuiles par
   rangée). k : 0 repos, 1 poing serré (simple), 2 bras levés ; 3.53 : en
   assembleur, gmz.s) */
void __fastcall__ win_pose(u8 k);
void podium_sprites(void)
{
    u8 i, o, cy, y;
    if (gm_st && c_type >= CT_GRAND && (pad1_new & PAD_START)) { far_call(30, (void *)gm_skip_f, 0); return; }   /* (3.72) START : tout de suite le générique (extra2.c) */
    if (gm_st && gm_st != 3) { gm_tick(); return; }
    if (pod_busy && !gm_st && (pad1_new & (PAD_A | PAD_START)) && pod_t > 60) { news_build(); return; }   /* (3.94b) Chelem de la saison mondiale : la une (gmnews.c) */
    scroll_y = 0;                    /* (3.61) pas de glissement au fondu : le décor sous les sprites */
    /* (3.53) gros plan du Grand Martinot : A amène la coupe, puis (3.55) le tour d'honneur */
    if (gm_st == 3 && (pad1_new & PAD_A) && pod_t > 60) {
        if (pod_t < MED_T0) pod_t = MED_T0;
        else if (cup_t > 30) { bank_call(BANK_TOUR, tour_build); return; }
    }
    far_call(BANK_TRAIN, (void *)pod_extra_tick, cup_t);   /* public debout */
    pod_fx();                        /* (3.52) sauts sur le podium, applaudissements (podfx.s) */
    if (gm_st == 3) bank_call(BANK_GM, gm_beams);      /* (3.53) faisceaux des projecteurs (3.57 : qui balayent, gmshow.c) */
    if (pod_t < 0xFFFF) ++pod_t;
    if (medals) {
        if (pod_t == 1) {
            for (i = 0; i < 64; ++i) oam_buf[i * 4] = 0xFF;
            if (gm_st == 3 && c_dbl) big_spr(120, 48, 144, S_THIRD, 6, 0);   /* (Grand Martinot en double : le finaliste, au pied de la marche) */
        }
        medal_tick();
        if (gm_st == 3 && pod_t < MED_T0) big_spr(0, 160, 128, S_CUP, 4, 2);   /* la coupe sur son socle */
        /* (3.61) plus de poing serré à la médaille d'or : la main de la raquette
           sortait de l'image agrandie, coupée */
        if (pod_t < MED_T0) return;
    }
    /* (3.17) la coupe dans les mains : bras levés */
    if (cup_t) far_call(BANK_GM, win_pose, 2);
    /* (3.18c) les finalistes applaudissent, par salves (3.52 : chacun à son rythme, podfx.s) */
    if (cup_t == 0) {
        /* première trame : tout masqué, puis coupe, confettis et 3e en place */
        for (i = 0; i < (u8)(medals ? 30 : 64); ++i) oam_buf[i * 4] = 0xFF;   /* (le 3e et les médailles restent) */
        big_spr(0, 112, 80, S_CUP, 4, 2);
        for (i = 0; i < 10; ++i) {
            o = (u8)(80 + i * 4);
            conf_y[i] = conf_y0[i];
            oam_buf[o + 1] = confetti_tile; oam_buf[o + 2] = (u8)((i & 1) || c_dbl || gm_st == 3 ? 2 : 0); oam_buf[o + 3] = conf_x[i];   /* or, et couleurs du vainqueur */
        }
    }
    if (cup_t < 255) ++cup_t;
    /* la coupe monte des mains au-dessus de la tête, puis oscille */
    if (cup_t < 25) {
        /* (3.53) Grand Martinot : la coupe vole du socle aux mains */
        y = (u8)(gm_st == 3 ? (24 - cup_t) * 2 : 0);
        cy = (u8)(80 + y);
        for (i = 0; i < 16; ++i) oam_buf[i * 4 + 3] = (u8)(112 + y + (i & 3) * 8);
    }
    else if (cup_t < 54) cy = (u8)(c_dbl ? 80 - ((cup_t - 24) >> 1) : CUP_R);   /* (double : au-dessus des deux têtes) */
    else {
        /* (3.17) la coupe est brandie à nouveau toutes les 2 secondes :
           elle monte de 6 px et redescend en 24 trames, le public répond */
        /* (3.62) larmes de joie, baiser de la coupe (joy.c) : décalage de la coupe */
        cy = (u8)((c_dbl ? 65 : CUP_R) + (u8)far_call(BANK_FIX, (void *)joy_f, 0));   /* (3.61) sans quitter les mains */
    }
    for (i = 0; i < 16; ++i) oam_buf[i * 4] = (u8)(cy + (i >> 2) * 8 - 1);
    if (cup_t >= 24 && !c_dbl && c_pl[0] != 16) {
        /* (3.61) les poings (tuile S_HAND, palette du vainqueur) prolongent
           les avant-bras de 8 px et tiennent le socle, au-dessus de la tête */
        oam_buf[120] = oam_buf[124] = (u8)(cy + 24);
        oam_buf[121] = oam_buf[125] = S_HAND;
        oam_buf[122] = 0; oam_buf[126] = 0x40;
        oam_buf[123] = 112; oam_buf[127] = 136;
    }
    /* feux d'artifice pendant que la coupe est brandie (5 fusées, ~4 s) */
    oam_buf[64] = oam_buf[68] = oam_buf[72] = oam_buf[76] = 0xFF;
    oam_buf[240] = oam_buf[244] = 0xFF;   /* (étincelles jaunes ; 62-63 : la plaque du finaliste) */
    if (cup_t == 24) fw_c = 131;
    /* (3.17) puis une salve toutes les 512 trames (~8,5 s), tant que la
       cérémonie dure ; flashs des photographes pendant toute la fête */
    if (cup_t == 255 && (pod_t & 511) == 0) fw_c = 131;
    if (cup_t > 30 && (u8)(pod_t * 37) < 5) fl_t = 2;
    if (fl_t) { --fl_t; pal_buf[0] = fl_t ? 0x30 : pal_sv[0]; pal_dirty = 1; }
    if ((cup_t >= 24 && cup_t < 233) || (cup_t == 255 && (pod_t & 511) < 209)) {   /* arrêt après la 5e gerbe, avant une 6e fusée */
        if (--fw_c == 0) fw_c = 130;
        fw_sound(fw_c);
        oam_i = 64; fw_o2 = 240;
        far_call(BANK_TRAIN, (void *)fw_draw, fw_c);
        fw_o2 = 0;
    }
    /* confettis : chute à 3 vitesses, retour en haut */
    for (i = 0; i < 10; ++i) {
        o = (u8)(80 + i * 4);
        if (cup_t < 24) { oam_buf[o] = 0xFF; continue; }
        y = (u8)(conf_y[i] + conf_v[i]);
        if (y > 215) y = (u8)(y - 200);
        conf_y[i] = y;
        oam_buf[o] = (u8)(y - 1);
    }
}
