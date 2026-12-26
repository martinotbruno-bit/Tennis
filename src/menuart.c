/* Royal Martinot — habillage des menus (banque 8).
 *
 * Tuiles du décor libres pendant les menus (celles des courts, rétablies
 * avant le match par chr_borrow_restore, bg_dirty) :
 *   $60-$9F police surlignée (tools/gen_menu.py), $A0-$A7 ornements dorés,
 *   $A8-$AD traits du tableau des tournois, $AE-$B1 accolades des réglages,
 *   $B2-$FB lettres doublées des titres (fabriquées à chaque écran).
 * Palettes du décor (pal_set_menu) : 0 texte blanc, 1 libellés bleu pâle,
 * 2 valeurs jaunes, 3 or ; couleur 2 de chaque palette : texte surligné.
 *
 * Fonctions appelées par screens.c (rendu coupé) :
 *   menu_deco_begin  charge police surlignée et ornements ;
 *   deco_title       titre en lettres doublées (deco_str) aux rangées 2-3,
 *                    filet doré rangée 3 ;
 *   deco_frame       attributs de l'écran (deco_kind) et filet du bas
 *                    (deco_row) ;
 *   (palmares_build : banque 19 depuis la 3.93, palm.c). */
#include "app.h"
#include "gfx.h"
#include "game.h"
#include "comp.h"
#include "stats.h"
#include "assets_vs.h"
#include "audio.h"

#pragma static-locals(off)

#define PPU_DATA (*(volatile u8 *)0x2007)
#define T_FILET  0xA0
#define T_DIAM   0xA1
#define T_LEND   0xA2
#define T_REND   0xA3
#define T_STAR   0xA4
#define T_TITLE  0xB2      /* lettres doublées : 4 tuiles chacune, jusqu'à $FB (18 lettres distinctes) */

extern const u8 menu_font2[], menu_deco[], menu_attr[], menu_big[], menu_grp[], menu_brk[];
extern const char menu_bigchars[];
extern u8 bg_dirty;

#pragma bss-name(push, "MENUART")     /* (3.94c : en tête de la zone, cfg) superposé aux tampons du zoom (highlight.c) : jamais en même temps */
char deco_str[24];        /* titre à écrire (copié par screens.c) */
u8 deco_kind, deco_row;   /* type d'écran (attributs) ; rangée du filet du bas */
static u8 dt_map[24];
u8 vs_row[VS_W];                /* (lu par extra2.c : mosaïque du club nudiste) */
static u8 vs_at[64];
static const u8 *vs_map1;      /* plan du buste droit (recopié à la fin de la glissade) */
static u8 *vs_acc_p[2];        /* (3.93) rustine de l'accessoire du joueur créé (0 : aucune) */
static u8 vs_acc_n[2];         /* tuiles du buste (les rustines suivent) */
static u8 vs_acc_buf[2][1 + VS_ACC_MAX * 17 + 1 + 2 * (VS_W / 2) * (VS_H / 2)];   /* (copie de la rustine) */
u8 vs_f[2];                    /* (3.93) buste : 0 homme, 1 femme, 2 Margaux, 3 Papi ou joueur aux cheveux clairs, 4 joueuse aux cheveux clairs (lu par extra2.c) */
#pragma bss-name(push, "ZEROPAGE")
static u8 vs_bk1;              /* sa banque (club nudiste : bustes sans vêtements ailleurs) */
#pragma bss-name(pop)
#pragma zpsym("vs_bk1")
#pragma bss-name(pop)

void menu_deco_begin(void)
{
    chr_copy(27, menu_font2, 0x0600, 1024);              /* (3.29 : police en banque 27 ; le reste en banque 13) */
    chr_copy(BANK_SWAP, menu_deco, 0x0A00, 128);
    chr_copy(BANK_SWAP, menu_brk, 0x0A80, 96);        /* traits du tableau ($A8-$AD) */
    chr_copy(BANK_SWAP, menu_grp, 0x0AE0, 64);        /* accolades des groupes ($AE-$B1) */
    if (!bg_dirty) bg_dirty = 2;   /* tuiles des menus seulement : rétablies avant le match (load_court) */
}

/* filet doré, des colonnes x0 à x1, losange au milieu */
static void filet(u8 y, u8 x0, u8 x1)
{
    u8 x, m = (u8)((x0 + x1) >> 1);
    vram_adr(NTADR(x0, y));
    for (x = x0; x <= x1; ++x)
        vram_put(x == x0 ? T_LEND : x == x1 ? T_REND : (x == m || x == m + 1) ? T_DIAM : T_FILET);
}

/* titre : lettres doublées (une lettre = 2 x 2 tuiles, l'espace = 1 colonne),
   centré aux rangées 2 et 3 (3.95 : tous les titres tiennent en 30 colonnes ;
   la variante en texte simple a été retirée). Les lettres doublées viennent toutes faites de la banque
   12 (menu_big, tools/gen_menu.py) : copie rapide */
void deco_title(void)
{
    u8 k, i, n = 0, w = 0, ch, x, v, r;
    for (k = 0; deco_str[k]; ++k) w = (u8)(w + (deco_str[k] == ' ' ? 1 : 2));
    /* une fois chaque lettre distincte */
    for (k = 0; deco_str[k]; ++k) {
        ch = (u8)deco_str[k];
        dt_map[k] = 0xFF;
        if (ch == ' ') continue;
        for (i = 0; i < k; ++i) if ((u8)deco_str[i] == ch) { dt_map[k] = dt_map[i]; break; }
        if (dt_map[k] != 0xFF) continue;
        for (i = 0; menu_bigchars[i] && (u8)menu_bigchars[i] != ch; ++i) ;
        if (!menu_bigchars[i]) continue;                  /* caractère absent : blanc */
        dt_map[k] = n;
        chr_copy(BANK_COURTS, menu_big + (u16)i * 64, (u16)(T_TITLE + n * 4) << 4, 64);
        ++n;
    }
    x = (u8)((32 - w) >> 1);
    for (r = 0; r < 2; ++r) {
        vram_adr(NTADR(x, 2 + r));   /* (3.95 : rangées 2-3, la mini NES rogne le haut de l'image) */
        for (k = 0; deco_str[k]; ++k) {
            if (deco_str[k] == ' ') { vram_put(0); continue; }
            if (dt_map[k] == 0xFF) { vram_put(0); vram_put(0); continue; }
            v = (u8)(T_TITLE + dt_map[k] * 4 + r * 2);
            vram_put(v); vram_put((u8)(v + 1));
        }
    }
    if (!(deco_row & 0x80)) filet(4, 1, 30);   /* (deco_row bit 7 : pas de filet sous le titre, mode d'emploi) */
    if (w > 28) return;                        /* (3.95 : « JEU SET ET MATCH », 29 colonnes : sans étoiles) */
    vram_adr(NTADR(1, 2)); vram_put(T_STAR);
    vram_adr(NTADR(30, 2)); vram_put(T_STAR);
}

/* (3.87) port_load (portraits des réglages) : rato.c, banque 26 */

/* palette du portrait (arg = emplacement x 32 + personnage) : celle du
   joueur ; cheveux clairs (Margaux, Papi) : cheveux en couleur 2, contours
   et yeux noirs */
u8 __fastcall__ port_pal(u8 a)
{
    u8 c = (u8)(a & 31), b = (u8)(16 + (a >> 5) * 4);
    pal_set_player((u8)(a >> 5), c);
    if (c == 16) pal_buf[b + 2] = 0x37;
    if (c == 16 || c == 19) pal_buf[b + 3] = 0x0F;
    return 0;
}

extern u8 opt_val[], vis[], nvis;   /* (menu_marks : extra2.c, banque 30) */

/* (2.96 : accolades de groupe du menu, en marge colonne 2, supprimées) */

/* attributs de l'écran (tables de tools/gen_menu.py) : deco_kind 0 (texte,
   filet du bas rangée 24) ou 1 (configuration, filet rangée 22) */
void deco_filet(void) { filet(deco_row, 1, 30); }
void deco_frame(void)
{
    if (deco_row & 0x7F) filet(deco_row & 0x7F, 1, 30);
    chr_copy(BANK_SWAP, menu_attr + (deco_kind ? 64 : 0), 0x23C0, 64);
    if ((deco_row & 0x80) && !deco_kind) { vram_adr(0x23C8); vram_fill(0, 8); }   /* (3.95) sans filet sous le titre : rangées 4-5 dans la palette du texte */
}

/* ---------------------------------------------------------------------- */
/* Palmarès (3 pages)                                                      */

/* palmares_build : en banque 19 depuis la 3.93 (palm.c) */

/* title_court : en banque 29 depuis la 3.17 (palbank.c) */

/* (palmares_sprites : en banque 15, highlight.c) */

/* ---------------------------------------------------------------------- */
/* Affiche VS (présentation du match) : bustes face à face, bras croisés,
   joueur 1 (ou équipe 1) à gauche, joueur 2 à droite (en miroir), tournés
   l'un vers l'autre. Chaque buste a 2 palettes : A (sombre, peau, tenue :
   visage, bras croisés sur la tenue), B (sombre, tenue, blanc) ; le texte
   blanc, ombré de sombre, s'écrit dans les blocs B. Tuiles : gauche $60-$9F puis $01-$1F, droite $A0-$FF. Rendu coupé. */
static const u8 surf_bk[6] = { 0x07, 0x0A, 0x02, 0x05, 0x08, 0x0C };   /* fond : couleur de la surface */
/* Club nudiste : mosaïque sur la poitrine des joueuses (extra2.c, banque 30) :
   vs_cens_f(op << 12 | y << 8 | x << 1 | side) */
u16 __fastcall__ vs_cens_f(u16 a);
#define vs_in_cens(side, x, y) ((u8)far_call(BANK_X2, (void *)vs_cens_f, (u16)(0x1000 | ((u16)(y) << 8) | ((x) << 1) | (side))))
#define vs_cens_row(side, r) far_call(BANK_X2, (void *)vs_cens_f, (u16)(((u16)(r) << 8) | (side)))
u8 * __fastcall__ cu_find(u8 c);   /* (gfx_a.s) profil du joueur créé, 0 sinon */
static const u8 * const vs_acc_tab[30] = VS_ACC_TAB;
static const u8 vs_acc_bk[30] = VS_ACC_BK;
/* (3.93) buste d'un personnage : les joueurs créés aux cheveux blonds, gris
   ou blancs prennent les bustes « cheveux clairs » (vraie couleur des cheveux) */
static u8 vs_kind(u8 side)
{
    u8 c = cfg.chr[side], f = char_female[c];
    const u8 *pf;
    if (f && c == 16) return 2;                         /* Margaux : silhouette de fillette */
    if (c == 19) return 3;                              /* Papi : cheveux gris (palettes à part) */
    pf = cu_find(c);
    if (pf && cfg.env != ENV_NUDE && (pf[11] == 0x37 || pf[11] == 0x10 || pf[11] == 0x30)) return (u8)(f ? 4 : 3);
    return f;
}
/* tuile de la place v (à partir de 1) d'un buste */
static u8 vs_slot(u8 side, u8 v)
{
    return (u8)(side ? 0x9F + v : v <= 64 ? 0x5F + v : v - 64);
}
/* (3.93) cases de la rangée r couvertes par la rustine de l'accessoire */
static void vs_acc_row(u8 side, u8 r)
{
    const u8 *p = vs_acc_p[side];
    u8 n, j, c;
    if (!p) return;
    for (n = *p++, j = 0; j < n; ++j, p += 17)
        if ((c = (u8)(*p - r * VS_W)) < VS_W) vs_row[c] = vs_slot(side, (u8)(vs_acc_n[side] + 1 + j));
}
static void vs_side(u8 side)
{
    u8 c = cfg.chr[side], f = vs_f[side], r, i, v, n, bk;
    const u8 *chr, *map, *ab;
    bk = VS_BANK;
    if (f == 4) {                                       /* (3.93) joueuse aux cheveux clairs */
        if (side) { chr = vs_hr_chr; map = vs_hr_map; ab = vs_hr_ab; n = VS_HR_N; bk = VS_HR_BANK; }
        else { chr = vs_hl_chr; map = vs_hl_map; ab = vs_hl_ab; n = VS_HL_N; bk = VS_HL_BANK; }
    } else if (side == 0) {
        if (f == 3) { chr = vs_pl_chr; map = vs_pl_map; ab = vs_pl_ab; n = VS_PL_N; }
        else if (f == 2) { chr = vs_gl_chr; map = vs_gl_map; ab = vs_gl_ab; n = VS_GL_N; }
        else { chr = f ? vs_fl_chr : vs_ml_chr; map = f ? vs_fl_map : vs_ml_map; ab = f ? vs_fl_ab : vs_ml_ab; n = f ? VS_FL_N : VS_ML_N; }
    } else {
        if (f == 3) { chr = vs_pr_chr; map = vs_pr_map; ab = vs_pr_ab; n = VS_PR_N; }
        else if (f == 2) { chr = vs_gr_chr; map = vs_gr_map; ab = vs_gr_ab; n = VS_GR_N; }
        else { chr = f ? vs_fr_chr : vs_mr_chr; map = f ? vs_fr_map : vs_mr_map; ab = f ? vs_fr_ab : vs_mr_ab; n = f ? VS_FR_N : VS_MR_N; }
    }
    if (cfg.env == ENV_NUDE && f < 2) {   /* club nudiste : bustes sans vêtements */
        if (side) { chr = f ? vs_frn_chr : vs_mrn_chr; map = f ? vs_frn_map : vs_mrn_map; ab = f ? vs_frn_ab : vs_mrn_ab; n = f ? VS_FRN_N : VS_MRN_N; bk = f ? VS_FRN_BANK : VS_MRN_BANK; }
        else { chr = f ? vs_fln_chr : vs_mln_chr; map = f ? vs_fln_map : vs_mln_map; ab = f ? vs_fln_ab : vs_mln_ab; n = f ? VS_FLN_N : VS_MLN_N; bk = f ? VS_FLN_BANK : VS_MLN_BANK; }
    }
    tz_bank = bk;
    if (side) { vs_map1 = map; vs_bk1 = bk; }
    vs_acc_p[side] = 0; vs_acc_n[side] = n;
    if (cfg.env != ENV_NUDE) {              /* (3.93) accessoire d'un joueur créé : rustine copiée */
        const u8 *pf = cu_find(c);
        if (pf && (r = (u8)((pf[8] >> 2) & 3)) != 0 && vs_acc_tab[i = (u8)(f * 6 + side * 3 + r - 1)]) {
            vs_acc_p[side] = vs_acc_buf[side];
            bank_read(vs_acc_bk[i], vs_acc_buf[side], vs_acc_tab[i], sizeof vs_acc_buf[0]);
        }
    }
    if (side == 0) {
        vram_adr(0x0600); tz_n = (u8)(n > 64 ? 64 : n); tz_unpack(chr);
        if (n > 64) { vram_adr(0x0010); tz_n = (u8)(n - 64); tz_unpack(tz_src); }
    } else { vram_adr(0x0A00); tz_n = n; tz_unpack(chr); }
    if (vs_acc_p[side]) {                   /* tuiles de la rustine, après celles du buste */
        const u8 *p = vs_acc_p[side] + 1;
        for (i = 0; i < vs_acc_p[side][0]; ++i, p += 17) {
            vram_adr((u16)vs_slot(side, (u8)(n + 1 + i)) << 4);
            for (v = 1; v < 17; ++v) vram_put(p[v]);
        }
    }
    for (r = 0; r < VS_H; ++r) {
        bank_read(bk, vs_row, map + r * VS_W, VS_W);
        for (i = 0; i < VS_W; ++i) {
            v = vs_row[i];
            if (v) { --v; v = (u8)(side ? 0xA0 + v : v < 64 ? 0x60 + v : 0x01 + v - 64); }
            vs_row[i] = v;
        }
        vs_cens_row(side, r);
        vs_acc_row(side, r);
        vram_adr(NTADR(side ? 20 : 0, 4 + r) + (side ? 0x400 : 0));   /* buste droit : écran 1 (glissade) */
        for (i = 0; i < VS_W; ++i) vram_put(vs_row[i]);
    }
    /* attributs des blocs du buste (6 x 7 blocs, rangées de blocs 2 à 8) */
    for (r = 0; r < VS_H / 2; ++r) {
        bank_read(bk, vs_row, ab + r * 6, 6);
        for (i = 0; i < 6; ++i) {
            u8 bx = (u8)(side ? 10 + i : i), by = (u8)(2 + r), q = (u8)(((by & 1) << 1) | (bx & 1)), a = (u8)((by >> 1) * 8 + (bx >> 1));
            u8 p = (u8)((side ? 2 : 0) + (vs_row[i] && !vs_in_cens(side, (u8)(i * 2), (u8)(r * 2)) ? 1 : 0));   /* (club nudiste : la mosaïque en palette A) */
            vs_at[a] = (u8)((vs_at[a] & (u8)~(3 << (q * 2))) | (p << (q * 2)));
        }
    }
    if (vs_acc_p[side]) {                   /* (3.93) blocs dont la palette change avec l'accessoire */
        const u8 *p = vs_acc_p[side];
        p += 1 + p[0] * 17;
        for (i = *p++; i; --i, p += 2) {
            u8 bx = (u8)(p[0] % 6 + (side ? 10 : 0)), by = (u8)(p[0] / 6 + 2), q = (u8)(((by & 1) << 1) | (bx & 1)), a = (u8)((by >> 1) * 8 + (bx >> 1));
            vs_at[a] = (u8)((vs_at[a] & (u8)~(3 << (q * 2))) | (((side ? 2 : 0) + p[1]) << (q * 2)));
        }
    }
}
/* palettes du joueur (A et B) : vs_pal_f, extra2.c (banque 8 pleine) */
u16 __fastcall__ vs_pal_f(u16 side);
#define vs_pal(side) far_call(BANK_X2, (void *)vs_pal_f, side)
/* palettes définitives de l'affiche (les deux bustes, fond de la surface) */
static void vs_pals(void)
{
    u8 k = surf_bk[cfg.surface < 6 ? cfg.surface : 0];
    vs_pal(1);                  /* (le côté droit d'abord : vs_pal passe par la palette 1) */
    vs_pal(0);

    pal_buf[0] = pal_buf[4] = pal_buf[8] = pal_buf[12] = pal_buf[16] = k;
    pal_dirty = 1;
}
/* palettes d'un côté (b = 0 gauche, 8 droite) toutes à la couleur c */
static void vs_fill(u8 b, u8 c)
{
    pal_buf[b + 1] = pal_buf[b + 2] = pal_buf[b + 3] = c;
    pal_buf[b + 5] = pal_buf[b + 6] = pal_buf[b + 7] = c;
}
/* Entrée de l'affiche (t = 0 à 48 trames) : les deux bustes glissent depuis
   les bords (interruption par ligne de la MMC3, src/crt0.s : lignes paires
   pour le buste gauche, impaires pour le droit) et se rejoignent à t = 23 ;
   le buste droit est alors recopié dans l'écran 0 (3 appels), la séparation
   des lignes s'arrête et un éclair blanc marque la rencontre. Enfin
   « CONTRE » s'inscrit sur un flash. */
/* décalage par pas de 8 px : sur la vraie NES, le décalage
   fin (0 à 7 px) écrit par l'interruption s'applique aussitôt, au milieu de
   la ligne en cours ; s'il différait d'une ligne à l'autre, la moitié droite
   de chaque ligne (le buste droit) tremblait. Avec un multiple de 8, il reste
   à 0 : seule la colonne de départ change, et elle n'est prise qu'à la fin
   de la ligne. Freinage : les derniers pas durent plusieurs trames. */
static const u8 vs_slide[24] = {
    96, 88, 80, 72, 64, 56, 48, 40, 40, 32, 32, 24,
    24, 24, 16, 16, 16, 16,  8,  8,  8,  8,  8,  0 };
u8 __fastcall__ vs_anim(u8 t)
{
    u8 r;
    vs_pals();
    if (t < 24) split_start(vs_slide[t]);
    else if (t < 27) {
        split_start(0);
        for (r = (u8)((t - 24) * 6); r < VS_H && r < (u8)((t - 23) * 6); ++r) {
            u8 i, v;
            bank_read(vs_bk1, vs_row, vs_map1 + r * VS_W, VS_W);
            for (i = 0; i < VS_W; ++i) { v = vs_row[i]; if (v) vs_row[i] = (u8)(0x9F + v); }
            vs_cens_row(1, r);
            vs_acc_row(1, r);
            vbuf_raw(NTADR(20, 4 + r), vs_row, VS_W);
        }
    } else if (t == 27) split_stop();
    if (t == 27 || t == 28) { vs_fill(0, 0x30); vs_fill(8, 0x30); }   /* éclair blanc : les deux bustes réunis */
    if (t == 27) sfx_hit(3);
    if (t == 32) { vbuf_text(13, 11, "CONTRE", 6); sfx_menu_ok(); }
    if (t >= 32 && t < 35) pal_buf[0] = 0x30;          /* flash */
    return 0;
}

void vs_build(void)
{
    u8 i;
    /* texte : moitié gauche palette 1, moitié droite palette 3 (blanc) */
    /* (Margaux n'a pas de blanc : son texte prend la palette blanche de l'autre côté) */
    u8 l0, l1, tl, tr;
    vs_f[0] = vs_kind(0); vs_f[1] = vs_kind(1);         /* (3.93) */
    l0 = (u8)(vs_f[0] >= 2); l1 = (u8)(vs_f[1] >= 2);
    tl = (u8)(l0 && !l1 ? 0xFF : 0x55);
    tr = (u8)(l1 && !l0 ? 0x55 : 0xFF);
    if (l0 && l1) tl = tr = (u8)(vs_f[0] != 2 ? 0x55 : 0xFF);     /* Papi contre Margaux : la tenue blanche de Papi */
    for (i = 0; i < 64; ++i) vs_at[i] = (i & 7) < 4 ? tl : tr;
    vram_adr(0x2400); vram_fill(0, 0x3C0);     /* écran 1 : le buste droit seul (glissade) */
    vs_side(0);
    vs_side(1);
    if (cfg.env == ENV_NUDE) far_call(BANK_X2, (void *)vs_cens_f, 0x2000);   /* tuiles de la mosaïque */
    vram_adr(0x23C0);
    for (i = 0; i < 64; ++i) vram_put(vs_at[i]);
    vram_adr(0x27C0);                           /* attributs de l'écran 1 */
    for (i = 0; i < 64; ++i) vram_put(vs_at[i]);
    vs_pals();
    bg_dirty = 1;               /* tuiles du décor remplacées : rétablies ensuite */
}
