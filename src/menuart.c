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
 *   deco_title       titre en lettres doublées (deco_str) aux rangées 1-2,
 *                    filet doré rangée 3 ;
 *   deco_frame       attributs de l'écran (deco_kind) et filet du bas
 *                    (deco_row) ;
 *   palmares_build   palmarès (déplacé de la banque 1, pleine). */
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

extern u8 sw_rec[12];   /* (3.47) stats.c */
extern const u8 menu_font2[], menu_deco[], menu_attr[], menu_big[], menu_grp[], menu_brk[];
extern const char menu_bigchars[];
extern u8 bg_dirty;
extern u8 pal_page;
void hl_rec_row(void);
void car_pal_text(void);

#pragma bss-name(push, "MENUBUF")     /* superposé aux tampons du zoom (highlight.c) : jamais en même temps */
char deco_str[24];        /* titre à écrire (copié par screens.c) */
u8 deco_kind, deco_row;   /* type d'écran (attributs) ; rangée du filet du bas */
static u8 dt_map[24];
u8 vs_row[VS_W];                /* (lu par extra2.c : mosaïque du club nudiste) */
static u8 vs_at[64];
static const u8 *vs_map1;      /* plan du buste droit (recopié à la fin de la glissade) */
#pragma bss-name(push, "ZEROPAGE")
static u8 vs_bk1;              /* sa banque (club nudiste : bustes sans vêtements ailleurs) */
#pragma bss-name(pop)
#pragma zpsym("vs_bk1")
static char pb[8];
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
   centré aux rangées 1 et 2 ; trop long (plus de 30 colonnes) : texte simple
   en or, rangée 2. Les lettres doublées viennent toutes faites de la banque
   12 (menu_big, tools/gen_menu.py) : copie rapide */
void deco_title(void)
{
    u8 k, i, n = 0, w = 0, ch, x, v, r;
    for (k = 0; deco_str[k]; ++k) w = (u8)(w + (deco_str[k] == ' ' ? 1 : 2));
    if (w > 30) {
        txt_at((u8)((32 - k) >> 1), 2, deco_str);
        filet(3, 1, 30);
        return;
    }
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
        vram_adr(NTADR(x, 1 + r));
        for (k = 0; deco_str[k]; ++k) {
            if (deco_str[k] == ' ') { vram_put(0); continue; }
            if (dt_map[k] == 0xFF) { vram_put(0); vram_put(0); continue; }
            v = (u8)(T_TITLE + dt_map[k] * 4 + r * 2);
            vram_put(v); vram_put((u8)(v + 1));
        }
    }
    filet(3, 1, 30);
    vram_adr(NTADR(1, 1)); vram_put(T_STAR);
    vram_adr(NTADR(30, 1)); vram_put(T_STAR);
}

/* Réglages : portraits des joueurs (homme, femme, fillette : tools/gen_port.py,
   banque 13) à la place des tuiles des personnages ($10-$3F), rechargées
   ensuite (people_dirty) */
extern const u8 port_chr[];
void port_load(void)
{
    chr_copy(BANK_PICK, port_chr, 0x1100, 992);     /* et vignettes des lieux ($40-$4D) ; (données en banque 29) */
    people_dirty();
}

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
    if (deco_row) filet(deco_row, 1, 30);
    chr_copy(BANK_SWAP, menu_attr + (deco_kind ? 64 : 0), 0x23C0, 64);
}

/* ---------------------------------------------------------------------- */
/* Palmarès (3 pages)                                                      */
static const char * const ex_name[NEX] = {
    "FRAPPES/CIBLES", "DÉPLACEMENTS", "RÉGULARITÉ", "PRÉCISION", "VOLÉE", "SERVICE",
    "JOUEUR FIXE", "PERSONNALISÉ", "PLACEMENT" };   /* (3.47 : PLACEMENT à la place du TUTORIEL, sans record utile) */
static const char * const rank_txt[6] = { "", "VAINQUEUR !", "FINALISTE", "DEMI-FINALE", "4E", "ÉLIMINÉ" };   /* (2.98 : colonne 18, après GRAND MARTINOT) */

static void u16_at(u8 x, u8 y, u16 v)
{
    u8 i = 5;
    pb[5] = 0;
    do { pb[--i] = (char)('0' + v % 10); v /= 10; } while (v && i);
    while (i) pb[--i] = ' ';
    txt_at(x, y, pb);
}
u16 __fastcall__ pct16(u16 a, u16 b);   /* (3.43) banque fixe, en assembleur (fastmath.s) : (a * 100) / b sans calcul sur 32 bits */

void defis_build(void);
void rec_rows(void);                     /* (3.47, records.c) */
void album_build(void);
void palmares_build(void)
{
    u8 i;
    u16 t;
    char *ln = deco_str;
    if (pal_page == 0) {
        /* (3.17) simple et double en lignes, colonnes alignées sur leurs
           titres ; les totaux qui suivent (tous les matchs) ont leur titre :
           ils ne se lisent plus comme la colonne DOUBLE */
        txt_at(3, 5, "MATCHS  JOUÉS GAGNÉS PERDUS");
        for (i = 0; i < 2; ++i) {
            txt_at(3, (u8)(6 + i), i ? "DOUBLE" : "SIMPLE");
            u16_at(11, (u8)(6 + i), sv.played[i]); u16_at(18, (u8)(6 + i), sv.won[i]); u16_at(25, (u8)(6 + i), (u16)(sv.played[i] - sv.won[i]));
        }
        txt_at(3, 8, "TOUS LES MATCHS :");
        txt_at(3, 9, "POINTS GAGNÉS"); u16_at(22, 9, sv.pts_w);
        txt_at(3, 10, "POINTS PERDUS"); u16_at(22, 10, sv.pts_l);
        txt_at(3, 11, "ACES"); u16_at(22, 11, sv.aces);
        txt_at(3, 12, "DOUBLES FAUTES"); u16_at(22, 12, sv.dfaults);
        txt_at(3, 13, "COUPS GAGNANTS"); u16_at(22, 13, sv.winners);
        txt_at(3, 14, "FAUTES"); u16_at(22, 14, sv.errors);
        txt_at(3, 15, "1ÈRES BALLES"); if (sv.fs_tot) { u16_at(22, 15, pct16(sv.fs_in, sv.fs_tot)); txt_at(27, 15, "%"); } else txt_at(26, 15, "-");   /* (3.11 : aucun service : un tiret, pas « 0% ») */
        txt_at(3, 16, "TITRES"); u16_at(22, 16, sv.titles);
        txt_at(3, 17, "COMPÉTITIONS"); u16_at(22, 17, sv.comps);
        txt_at(3, 18, "RECORD ÉCHANGE"); u16_at(22, 18, sv.best_rally);
        txt_at(3, 19, "RECORD ACES/MATCH"); u16_at(22, 19, sv.best_aces);
        /* nombre, puis pourcentage suivi de « % » (sans ligne d'en-tête, place du record) */
        txt_at(3, 20, "SERVICES CANON"); u16_at(17, 20, sx.ok); if (sx.tried) { u16_at(22, 20, pct16(sx.ok, sx.tried)); txt_at(27, 20, "%"); } else txt_at(26, 20, "-");
        txt_at(3, 21, "COUPS PARFAITS"); u16_at(17, 21, sx.pok); u16_at(22, 21, pct16(sx.pok, sx.ptry)); txt_at(27, 21, "%");
        bank_call(BANK_TRAIN, hl_rec_row);           /* RECORD SERVICE (highlight.c) */
    } else if (pal_page == 1) {
        txt_at(3, 5, "MEILLEURS RÉSULTATS");
        for (i = 0; i < NCT; ++i) {
            COMP(comp_cname, i); txt_at(3, (u8)(6 + i), comp_l2);
            t = i < 5 ? sv.comp_best[i] : sw_best[i - 4];
            txt_at(18, (u8)(6 + i), t ? rank_txt[t > 5 ? 5 : t] : (const char *)"-");
        }
        txt_at(3, 14, "HISTORIQUE");
        for (i = 0; i < sv.hist_n && i < 8; ++i) {
            COMP(comp_cname, sv.hist[i][0]); txt_at(3, (u8)(15 + i), comp_l2);
            team_label(sv.hist[i][2], 255, ln); txt_at(18, (u8)(15 + i), ln);   /* (2.98 : noms de 5 lettres, après GRAND MARTINOT) */
            ln[0] = (char)('0' + sv.hist[i][1]); ln[1] = 'E'; ln[2] = 0;
            txt_at(24, (u8)(15 + i), sv.hist[i][1] == 1 ? "1ER" : ln);
        }
    } else if ((u8)(pal_page - 4) < 2) {
        bank_call(4, album_build);                /* (3.38) vitrine des trophées (album.c, banque 4) */
    } else if (pal_page >= 3) {
        bank_call(25, defis_build);                /* (3.16) défis (defis.c, banque 25 depuis la 3.62) ; (3.86) derniers matchs, adversaires (pages 6 à 8) */
    } else {
        txt_at(3, 5, "RECORDS D'ENTRAÎNEMENT");
        for (i = 0; i < NEX_SV; ++i) {          /* (3.47 : rangées 6 à 14, puis les records de match) */
            txt_at(3, (u8)(6 + i), ex_name[i]);
            u16_at(20, (u8)(6 + i), i == 8 ? sw_rec[10] : sv.best_train[i]);
        }
        bank_call(18, rec_rows);                 /* (3.47) records de match (records.c, banque 18 depuis la 3.71) */
        bank_call(BANK_CAR, car_pal_text);       /* carrière (career.c) */
    }
    {   /* médailles (sprites, palmares_sprites) : or, argent, bronze */
        static const u8 med[9] = { 0x28, 0x18, 0x38,  0x10, 0x00, 0x30,  0x17, 0x07, 0x27 };
        for (i = 0; i < 9; ++i) pal_buf[17 + (i / 3) * 4 + i % 3] = med[i];
    }
    txt_at(2, 25, "GAUCHE/DROITE : PAGE");
    txt_at(2, 26, "B : RETOUR");
    txt_at(2, 27, "SELECT X2 : TOUT EFFACER");
}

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
static void vs_side(u8 side)
{
    u8 c = cfg.chr[side], f = char_female[c], r, i, v, n, bk;
    const u8 *chr, *map, *ab;
    if (f && c == 16) f = 2;                            /* Margaux : silhouette de fillette */
    if (c == 19) f = 3;                                 /* Papi : cheveux gris (palettes à part) */
    if (side == 0) {
        if (f == 3) { chr = vs_pl_chr; map = vs_pl_map; ab = vs_pl_ab; n = VS_PL_N; }
        else if (f == 2) { chr = vs_gl_chr; map = vs_gl_map; ab = vs_gl_ab; n = VS_GL_N; }
        else { chr = f ? vs_fl_chr : vs_ml_chr; map = f ? vs_fl_map : vs_ml_map; ab = f ? vs_fl_ab : vs_ml_ab; n = f ? VS_FL_N : VS_ML_N; }
    } else {
        if (f == 3) { chr = vs_pr_chr; map = vs_pr_map; ab = vs_pr_ab; n = VS_PR_N; }
        else if (f == 2) { chr = vs_gr_chr; map = vs_gr_map; ab = vs_gr_ab; n = VS_GR_N; }
        else { chr = f ? vs_fr_chr : vs_mr_chr; map = f ? vs_fr_map : vs_mr_map; ab = f ? vs_fr_ab : vs_mr_ab; n = f ? VS_FR_N : VS_MR_N; }
    }
    bk = VS_BANK;
    if (cfg.env == ENV_NUDE && f < 2) {   /* club nudiste : bustes sans vêtements */
        if (side) { chr = f ? vs_frn_chr : vs_mrn_chr; map = f ? vs_frn_map : vs_mrn_map; ab = f ? vs_frn_ab : vs_mrn_ab; n = f ? VS_FRN_N : VS_MRN_N; bk = f ? VS_FRN_BANK : VS_MRN_BANK; }
        else { chr = f ? vs_fln_chr : vs_mln_chr; map = f ? vs_fln_map : vs_mln_map; ab = f ? vs_fln_ab : vs_mln_ab; n = f ? VS_FLN_N : VS_MLN_N; bk = f ? VS_FLN_BANK : VS_MLN_BANK; }
    }
    tz_bank = bk;
    if (side) { vs_map1 = map; vs_bk1 = bk; }
    if (side == 0) {
        vram_adr(0x0600); tz_n = (u8)(n > 64 ? 64 : n); tz_unpack(chr);
        if (n > 64) { vram_adr(0x0010); tz_n = (u8)(n - 64); tz_unpack(tz_src); }
    } else { vram_adr(0x0A00); tz_n = n; tz_unpack(chr); }
    for (r = 0; r < VS_H; ++r) {
        bank_read(bk, vs_row, map + r * VS_W, VS_W);
        for (i = 0; i < VS_W; ++i) {
            v = vs_row[i];
            if (v) { --v; v = (u8)(side ? 0xA0 + v : v < 64 ? 0x60 + v : 0x01 + v - 64); }
            vs_row[i] = v;
        }
        vs_cens_row(side, r);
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
    u8 l0 = (u8)(cfg.chr[0] == 16 || cfg.chr[0] == 19), l1 = (u8)(cfg.chr[1] == 16 || cfg.chr[1] == 19);
    u8 tl = (u8)(l0 && !l1 ? 0xFF : 0x55);
    u8 tr = (u8)(l1 && !l0 ? 0x55 : 0xFF);
    if (l0 && l1) tl = tr = (u8)(cfg.chr[0] == 19 ? 0x55 : 0xFF);     /* Papi contre Margaux : la tenue blanche de Papi */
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
