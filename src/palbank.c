/* Royal Martinot — palettes du court (3.12 : déplacées de la banque fixe,
   pleine, dans la banque 29 (3.14) ; relais pal_set_court, gfx.c) */
#include "gfx.h"
#include "game.h"
#include "app.h"
extern u8 pc_env;
static const u8 surf_pal[NSURF + 1][4] = {
    /* couleurs choisies pour se distinguer des 5 teintes de peau, des tenues
       et des cheveux, de jour, de nuit et sous la pluie (tools/contrast.py) */
    { 0x05, 0x26, 0x30, 0x0F },   /* terre battue : brique clair, abords lie-de-vin */
    { 0x0A, 0x1A, 0x30, 0x0F },   /* gazon : vert franc, abords vert foncé (3.35 ; avant vert citron $2A, trop fluo) */
    { 0x02, 0x12, 0x30, 0x0F },   /* dur : bleu, abords bleu nuit */
    { 0x03, 0x13, 0x30, 0x0F },   /* moquette : violet, abords violet sombre */
    { 0x26, 0x28, 0x16, 0x0F },   /* plage : sable jaune, abords de sable orangé (3.35 : le sable pâle $38 se confondait avec les tenues claires et les peaux, et de nuit, assombri, avec le court) */
    { 0x12, 0x21, 0x16, 0x0F },   /* glace : bleu ciel, abords bleu, lignes rouges de patinoire (3.35 : plus lisibles que les blanches, et la glace ne ressemble plus au dur) */
    { 0x14, 0x25, 0x30, 0x0F },   /* court Margaux : rose bonbon, abords prune */
};
/* palette 2 (bords du court) selon le lieu */
/* couleur de la balle par court (vérifiée par tools/contrast.py) : jaune de
   vraie balle de tennis ($28, la teinte NES la plus proche) partout où elle
   se voit bien ; sur le sable jaune de la plage, couleur approchante la plus
   lisible : vert-jaune vif ($2A) */
static const u8 ball_col[NSURF + 1] = { 0x28, 0x28, 0x28, 0x28, 0x2A, 0x28, 0x28 };

static const u8 env_pal[NENV][3] = {
    { 0x37, 0x16, 0x0F },     /* stade : peau, gradins rouges, cheveux et rambarde noirs */
    { 0x1A, 0x09, 0x07 },     /* club : haies, arbres, troncs */
    { 0x00, 0x2A, 0x0F },     /* salle : murs, panneaux, projecteurs */
    { 0x1A, 0x27, 0x07 },     /* club nudiste : herbe, peau, cheveux/chapeaux/serviettes */
    { 0x35, 0x24, 0x30 },     /* court Margaux : rose pâle, coeurs, fleurs et étoiles */
    { 0x10, 0x00, 0x16 },     /* château : pierre, joints, bannières et flammes */
    { 0x19, 0x27, 0x07 },     /* parc (décor du club) : herbe, feuilles d'automne, troncs */
    { 0x07, 0x00, 0x1A },     /* (3.87) Ratodrome : briques, joints et pierre, eau verte et flammes du gaz */
};

static u8 darken(u8 c)
{
    /* un cran plus sombre, sans jamais tomber au noir : le noir est la couleur
       des cheveux et des raquettes, qui doivent rester visibles */
    if (c == 0x0F || c == 0x30) return c;
    return (c >= 0x10) ? (u8)(c - 0x10) : c;
}

u16 __fastcall__ pal_court_f(u16 sc)
{
    u8 s = (u8)sc, cond = (u8)(sc >> 8), env = pc_env;
    /* court Margaux : toujours rose, quelle que soit la surface (qui garde
       son rebond) */
    const u8 *p = surf_pal[env == ENV_MARGAUX ? NSURF : s];
    const u8 *e = env_pal[env];
    u8 i;
    pal_buf[0] = p[0]; pal_buf[1] = p[1]; pal_buf[2] = p[2]; pal_buf[3] = p[3];
    pal_buf[4] = p[0]; pal_buf[5] = 0x0F; pal_buf[6] = 0x00; pal_buf[7] = 0x30;  /* score */
    pal_buf[8] = p[0]; pal_buf[9] = e[0]; pal_buf[10] = e[1]; pal_buf[11] = e[2]; /* bords */
    /* palette 3 du décor : chaise d'arbitre et spectateurs du club, de la
       salle, du château et du parc ; peau beige $37 (le jaune $28 tirait sur
       le vert, surtout avec certaines palettes d'émulateur) */
    pal_buf[12] = p[0]; pal_buf[13] = env == ENV_RAT ? 0x07 : 0x0F; pal_buf[14] = env == ENV_RAT ? 0x10 : 0x37; pal_buf[15] = 0x30;   /* (3.87 : au Ratodrome, briques et pelage gris) */
    /* sprites : 0/1 joueurs (définis à part), 2 balle, 3 effets */
    pal_buf[16 + 8] = p[0];
    /* balle jaune pâle, sauf sur le sable jaune de la plage : blanche */
    /* sprites, palette 2 : arbitre (peau beige $37 : le jaune pâle $38 tirait
       sur le vert), ombres, poussière */
    pal_buf[16 + 9] = 0x37; pal_buf[16 + 10] = 0x0F; pal_buf[16 + 11] = 0x30;
    /* effets : 1 couleur de la balle (selon le court), 2 bleu (pluie,
       sueur), 3 blanc (couture de la balle, étoiles) */
    pal_buf[16 + 12] = p[0]; pal_buf[16 + 13] = ball_col[env == ENV_MARGAUX ? NSURF : s]; pal_buf[16 + 14] = 0x21; pal_buf[16 + 15] = 0x30;
    if (env == ENV_MARGAUX) pal_buf[16 + 11] = 0x25;   /* robe rose de la princesse arbitre (et reflet de la balle, cœurs du décor : 2.80) */
    if (env == ENV_NUDE) pal_buf[16 + 11] = 0x37;      /* club nudiste : l'arbitre aussi est nu (chemise couleur peau) */
    if (cond == 2) {
        /* pluie : ciel couvert, couleurs ternies */
        pal_buf[0] = darken(pal_buf[0]);
        for (i = 4; i < 16; i += 4) pal_buf[i] = pal_buf[0];
        pal_buf[1] = darken(pal_buf[1]);
        if (pal_buf[1] == pal_buf[0]) pal_buf[1] = p[1];   /* (3.35) court assombri de la couleur des abords (gazon) : il garde la sienne */
        pal_buf[16 + 8] = pal_buf[16 + 12] = pal_buf[0];
        pal_buf[16 + 14] = 0x31;   /* gouttes et éclaboussures bleu clair */
    }
    if (cond == 1) {
        /* match de nuit : décors assombris (sans noir), court éclairé */
        pal_buf[0] = darken(pal_buf[0]);
        for (i = 4; i < 16; i += 4) pal_buf[i] = pal_buf[0];
        pal_buf[10] = darken(pal_buf[10]); pal_buf[11] = darken(pal_buf[11]); pal_buf[9] = darken(pal_buf[9]);
        if (env == ENV_CASTLE) pal_buf[10] = 0x0F;   /* joints noirs : la pierre ($00) garde son relief */
        pal_buf[16 + 8] = pal_buf[16 + 12] = pal_buf[0];
    }
    if (persp && env == ENV_STADIUM) {
        /* (3.77b) stade en perspective : la moitié du public (en damier)
           en maillots bleu clair, même de nuit (la palette 3 n'est pas assombrie) */
        pal_buf[9] = 0x0F; pal_buf[10] = 0x37; pal_buf[11] = 0x21;   /* (maillots bleu clair ; cheveux noirs) */
    }
    pal_buf[16] = pal_buf[20] = pal_buf[0];
    pal_dirty = 1;
    return 0;
}

/* palette des menus (3.14 : déplacée de la banque fixe ; relais pal_set_menu, gfx.c) */
extern u8 pal_buf[32], menu_bk;
void pal_menu_f(void)
{
    /* fond vert sombre (gazon) ; ombre du texte noire (couleur 1), texte surligné
       (couleur 2), texte (couleur 3) : 0 blanc, 1 libellés bleu pâle (surlignés
       en or), 2 valeurs jaunes (surlignées en blanc), 3 or (titres, filets) */
    static const u8 mp[16] = { 0x0A, 0x0F, 0x28, 0x30,  0x0A, 0x0F, 0x28, 0x3C,
                               0x0A, 0x0F, 0x30, 0x28,  0x0A, 0x07, 0x38, 0x28 };
    u8 i;
    for (i = 0; i < 16; ++i) pal_buf[i] = (i & 3) ? mp[i] : menu_bk;
    pal_buf[16 + 8] = 0x0F; pal_buf[16 + 9] = 0x28;   /* (3.76 : balle des menus jaune) */
    pal_buf[16 + 10] = 0x00; pal_buf[16 + 11] = 0x30;
    pal_buf[16 + 12] = 0x0F; pal_buf[16 + 13] = 0x30; pal_buf[16 + 14] = 0x21; pal_buf[16 + 15] = 0x28;
    pal_buf[16] = pal_buf[20] = menu_bk;
    pal_dirty = 1;
}


/* ---------------------------------------------------------------------- */
/* (3.15) déplacés de la banque fixe (gfx.c, relais du même nom) : nom
   d'équipe, tuiles des personnages, tuiles prêtées au match */
#include "assets.h"
extern char *tl_out;
extern u8 chr_nude, bg_dirty;
extern const u8 nude_people[];
void swap_restore(void);
#pragma static-locals(push, off)   /* (variables sur la pile du C : RAM de cartouche pleine) */
/* Nom d'équipe : « ALEX » en simple, « AL/MA » en double (b = 255 : simple) */
u16 __fastcall__ team_label_f(u16 ab)
{
    u8 a = (u8)ab, b = (u8)(ab >> 8);
    char *out = tl_out;
    const char *n = chr_nm(a);
    u8 k;
    if (b == 255) { for (k = 0; k < 6 && n[k] > ' '; ++k) out[k] = n[k]; out[k] = 0; return 0; }   /* (2.98 : 5 lettres ; 3.90 : 6, joueurs créés) */
    /* 2 lettres par joueur ; nom long (MARGAUX) : première et dernière
       lettres (« MX »), pour ne pas se confondre avec MAYA (« MA ») */
    for (k = 3; n[k + 1] > ' '; ++k) ;
    out[0] = n[0]; out[1] = k > 3 ? n[k] : n[1]; out[2] = '/';
    n = chr_nm(b);
    for (k = 3; n[k + 1] > ' '; ++k) ;
    out[3] = n[0]; out[4] = k > 3 ? n[k] : n[1]; out[5] = 0;
    return 0;
}


u16 __fastcall__ people_tiles_f(u16 nv)
{
    u8 nude = (u8)nv;
    if (nude == chr_nude) return 0;
    if (!nude && chr_nude == 0xFE) {          /* seulement les tuiles des portraits et vignettes */
        chr_copy(BANK_CHR, chr_data + 0x1100, 0x1100, 1024);   /* (3.87 : 1024, avec les 2 tuiles de la vignette du Ratodrome, rato.c) */
    } else if (nude) {
        chr_copy(BANK_NUDE, nude_people, 0x1100, people_bytes);
    } else {
        chr_copy(BANK_CHR, chr_data + 0x1100, 0x1100, people_bytes);
    }
    chr_nude = nude;
    return 0;
}

void chr_borrow_f(void)
{
    persp = 0;
    bank_call(BANK_EXTRAS, swap_restore);   /* célébrations, tenues normales (si besoin) */
    /* 2 : seules les tuiles des menus ont changé ($60-$FB) : il suffit de
       rétablir le logo ($CE-$FB), le reste est réécrit par chaque menu */
    if (bg_dirty == 2) chr_copy(BANK_CHR, chr_data + 0xCE0, 0x0CE0, 0x320);
    else if (bg_dirty) chr_copy(BANK_CHR, chr_data, 0x0000, 4096);
    bg_dirty = 0;
    chr_copy(BANK_CHR, chr_data + 0x1000 + ((u16)trophy_tile << 4), 0x1000 + ((u16)trophy_tile << 4), 64);
    chr_copy(BANK_CHR, chr_data + 0x1000 + (11 << 4), 0x1000 + (11 << 4), 48);   /* arbitre (princesse au court Margaux) */
    chr_copy(BANK_CHR, chr_data + 0x1000 + (4 << 4), 0x1000 + (4 << 4), 80);     /* goutte et éclaboussure (animations des lieux, extra2.c) */
}

/* (3.16) palmarès, page DEFIS : defis.c depuis la 3.62 */
#pragma static-locals(pop)

/* ---------------------------------------------------------------------- */
/* (3.17) balles limites (déplacées de extra2.c, banque 30 pleine) */
#include "game_int.h"
#include "court.h"
extern u8 hl_bx, hl_by, hl_bin, hl_bok, hl_sok, hl_sbok, hl_sbi, hl_sbx, hl_sby, hl_sbin, hl_bi, hl_quick, rp_pending;
extern u16 hl_bf, hl_sbf, hl_bd, hl_sbd;
extern u8 b_serve, hitter, ch_bad;
#pragma bss-name(push, "VRAMBUF")       /* (3.38 : en RAM interne ; SAVETAIL garde l'album) */
u8 st_lim[2], st_close;              /* balles limites par équipe ; balle dehors la plus serrée */
#pragma bss-name(pop)
/* balle limite : le point s'arrête, ralenti court (12 trames avant le
   rebond, rp_start), sans gros plan, droit au zoom x 2 puis x 4 sur
   l'impact, puis fin du ralenti. Appelé par point_over. (3.18 : selon la
   distance exacte du rebond à la ligne, hl_bd, celle qui s'affiche ; avant,
   au pixel près : 3 px dehors, 4 px dedans, et la ligne de fond, plus
   épaisse, n'était pas toujours prise.) Échanges et services pareil :
   dehors de 30 cm au plus ; bonne si elle touche la ligne ou tombe à
   moins de 10 cm. */
#define LIM_OUT 30
#define LIM_IN  10
#pragma static-locals(push, off)
void hl_out(void)
{
    u8 k = (u8)(hl_bd >> 14), mm = (u8)((hl_bd & 0x400) != 0), c, lim = 1;
    u16 v = hl_bd & 0x3FF;
    if (!hl_bok) return;
    if (k == 1) { if (!mm && v > LIM_OUT) return; }
    else if (k == 3) { if (!mm && v >= LIM_IN) { if (!ch_bad) return; lim = 0; } }   /* (3.46) balle bonne annoncée DEHORS à tort par le juge de ligne (jusqu'à 2 px de la ligne, environ 28 cm) : le zoom est gardé pour la vidéo, sans compter une balle limite ; avant, de 10 à 28 cm, la contestation n'avait pas d'image et le verdict tombait après une attente */
    else if (k != 2) return;
    /* (3.18c) statistiques : balles limites du frappeur ; la balle dehors
       la plus serrée du match (st_close : bit 7 l'équipe, puis 2 à 9 mm,
       ou 10 + cm, 30 cm au plus ; plus petit = plus serré, 0 aucune) */
    if (lim && st_lim[hitter] < 255) ++st_lim[hitter];
    if (k == 1) {
        c = (u8)(mm ? v : 10 + v);   /* (jusqu'à 40 : 7 bits) */
        if (!st_close || c < (u8)(st_close & 0x7F)) st_close = (u8)(c | (hitter << 7));
    }
    if (cfg.demo) return;
    hl_sok = 0;                         /* pas de gros plan */
    hl_sbok = 1; hl_sbi = hl_bi; hl_sbx = hl_bx; hl_sby = hl_by; hl_sbin = hl_bin; hl_sbf = hl_bf; hl_sbd = hl_bd;
    /* (3.43) sans ralentis : le zoom est gardé pour la vidéo d'une
       contestation (hl_quick = 2, chal.c), sans ralenti */
    if (!cfg.replays) { hl_quick = 2; return; }   /* (prioritaire sur le ralenti complet) */
    hl_quick = 1; rp_pending = 1;
}
#pragma static-locals(pop)

/* (3.18) distance du rebond à la ligne, montrée au zoom x 2 et x 4.
   Position exacte (1/64 px, après bounce_fix) ; 1 px = 14,15 cm. La balle
   est jugée au pixel (game.c) : une balle dehors l'est d'au moins 1/64 px,
   la distance est donc toujours d'au moins 2 mm, et une balle bonne garde
   toujours sa trace sur la ligne ou à l'intérieur.
   hl_bd : 0 rien à dire ; bits 14-15 : 1 dehors, 2 ligne touchée, 3 dedans
   (à moins de 1 m de la ligne) ; bits 0-9 : centimètres, ou millimètres
   si le bit 10 est mis (moins de 1 cm : 1/64 px = 2,2 mm).
   a : bit 0 carré gauche (service), 1 service, 2 bonne, 3 filet passé. */
#pragma bss-name(push, "VRAMBUF")       /* (3.38 : en RAM interne ; SAVETAIL garde l'album) */
u16 hl_bd, hl_sbd;
u16 hl_sfr;                             /* (3.49b) fractions de pixel du dernier rebond (bits 0-5 x, 6-11 y) : caméra x 2 au rebond (trk.s) */
#pragma bss-name(pop)
#pragma static-locals(push, off)
#define LW(w) (((w) + 2 * BALL_R) << 6)  /* bord de la balle sur le bord intérieur de la ligne (épaisseur w) */
static s16 ov(s16 v, s16 lo, s16 hi)    /* dépassement de [lo, hi] (px, ligne comprise), en 1/64 px */
{
    lo <<= 6; hi = (s16)((hi + 1) << 6);
    if (v < lo) return lo - v;
    if (v >= hi) return v - hi + 1;
    return 0;
}
static u16 cmv(s16 d)                   /* 1/64 px vers cm (14,15 cm le px), jusqu'à 999 ; */
{                                       /* moins de 1 cm : millimètres (bit 10), de 2 à 8 mm */
    u16 p = (u16)d >> 6, c = p * 14 + ((p * 5) >> 5) + ((((u16)d & 63) * 57) >> 8);
    if (!c) return 0x400 | (((u16)d * 566) >> 8);
    return c > 999 ? 999 : c;
}
static u16 bdist(s16 X, s16 Y, u8 a)
{
    s16 d, g, l, r, t, b;
    u16 f;
    u8 top = (u8)(PX(Y) < NET_Y), wy = 2;
    if (a & 2) {                        /* service : le carré visé (lignes de 1 px) */
        if (a & 1) { l = IN_SL; r = IN_CR; } else { l = IN_CL; r = IN_SR; }
        if (top) { t = IN_TSRV; b = NET_Y; } else { t = NET_Y; b = IN_BSRV; }
        wy = 1;
    } else {
        l = cfg.doubles ? IN_DL : IN_SL; r = cfg.doubles ? IN_DR : IN_SR;
        t = IN_TOP; b = IN_BOT;
    }
    if (!(a & 4)) {                     /* dehors : écart entre le bord de la balle et la ligne */
        if (!(a & 8)) return 0;         /* (filet : pas de ligne) */
        d = ov(X, l, r); g = ov(Y, t, b);
        if (g > d) return 0x4000 | 0x800 | (Y >= (t << 6) ? 0x1000 : 0) | cmv(g);   /* (3.22 : ligne horizontale ; balle en dessous) */
        return d ? 0x4000 | (X >= (l << 6) ? 0x1000 : 0) | cmv(d) : 0;          /* (ligne verticale ; balle à droite) */
    }
    /* bonne : la ligne la plus proche, touchée ou non (3.22 : bit 11 ligne
       horizontale, bit 12 balle du côté droit / bas de la ligne) */
    g = X - (l << 6) - LW(1); f = 0x1000;
    d = (s16)((r + 1) << 6) - X - LW(1); if (d < g) { g = d; f = 0; }
    if (!(a & 2) || !top) { d = (s16)((b + 1) << 6) - Y - LW(wy); if (d < g) { g = d; f = 0x800 | (wy == 2 ? 0x400 : 0); } }
    if (!(a & 2) || top) { d = Y - (t << 6) - LW(wy); if (d < g) { g = d; f = 0x1800 | (wy == 2 ? 0x400 : 0); } }
    /* touchée (bord contre bord ou plus) : bits 0-9, de combien la balle
       mord sur la ligne (1/64 px, 384 au plus), bit 10 ligne de 2 px */
    if (g <= 0) return 0x8000 | f | (u16)(-g);
    d = (s16)cmv(g);
    return (d & 0x3FF) > 99 && !(d & 0x400) ? 0 : 0xC000 | (f & 0x1800) | d;
}
u16 __fastcall__ bdist_f(u16 a) { return bdist(bx, by, (u8)a); }   /* (balle en jeu : tests) */
/* (3.19) au rebond, game.c ne garde que la position exacte (hl_bd : bits
   0-5 et 6-11 les fractions de pixel, 12-15 les drapeaux a) : le calcul,
   environ 4 000 cycles, se fait une seule fois, à la fin du point
   (point_over), au lieu de charger la trame du rebond */
u16 __fastcall__ bdist_fin_f(u16 u)
{
    (void)u;
    if (hl_bok) hl_bd = bdist((s16)(((u16)hl_bx << 6) | ((u8)(hl_sfr = hl_bd) & 63)), (s16)(((u16)hl_by << 6) | ((hl_bd >> 6) & 63)), (u8)(hl_bd >> 12));
    return 0;
}
/* seconde ligne du zoom : « DE 23 CM » ou « DE 4 MM » (8 lettres au plus :
   une seule ligne de sprites ; 3.19 : balle sur la ligne, « LIGNE » seul,
   sans seconde ligne) ; rend la longueur */
static u8 zrow_txt(char *s)
{
    u8 n = 3;
    u16 c = hl_sbd & 0x3FF;
    const char *p = hl_sbd & 0x400 ? " MM" : " CM";
    s[0] = 'D'; s[1] = 'E'; s[2] = ' ';
    if (c >= 100) s[n++] = (char)('0' + c / 100);
    if (c >= 10) s[n++] = (char)('0' + c / 10 % 10);
    s[n++] = (char)('0' + c % 10);
    while (*p) s[n++] = *p++;
    return n;
}
u16 __fastcall__ box_tiles_f(u16 a);   /* (3.19, zbox.c, banque 18) */
#define BANK_ZBOX 18
u16 __fastcall__ zrow_ld_f(u16 ad)      /* tuiles des lettres, à partir de l'adresse ad */
{
    char s[10];
    u8 n, i;
    u8 nb = (u8)(ad & 1);                 /* (3.22) bit 0 : sans contour */
    if (!hl_sbd || (hl_sbd >> 14) == 2) return 0;   /* (3.19 : ligne touchée : « LIGNE » seul) */
    ad &= 0xFFF0;
    n = zrow_txt(s);
    for (i = 0; i < n; ++i)
        if (s[i] != ' ') chr_copy(BANK_CHR, chr_data + ((u16)(u8)s[i] << 4), ad + ((u16)i << 4), 16);
    if (!nb) far_call(BANK_ZBOX, (void *)box_tiles_f, (u16)((u8)(ad >> 4) | ((ad & 0x1000) ? 0x100 : 0) | ((u16)n << 9)));   /* (3.19 : lettres détourées, zbox.c) */
    return 0;
}
extern u8 zr_cx;
#pragma zpsym("zr_cx")
u16 __fastcall__ zrow_dr_f(u16 a)       /* sprites 44 à 51, sous le titre : a = tuile | ligne du titre << 8 */
{
    char s[10];
    u8 n, i, k = 176, x, t = (u8)a, y = (u8)((a >> 8) + 10);
    if (!hl_sbd || (hl_sbd >> 14) == 2) return 0;
    n = zrow_txt(s);
    x = (u8)(zr_cx - n * 4);              /* (3.22 : centre choisi par highlight.c) */
    for (i = 0; i < n; ++i, x += 8) {
        if (s[i] == ' ') continue;
        oam_buf[k] = y; oam_buf[k + 1] = (u8)(t + i); oam_buf[k + 2] = 2; oam_buf[k + 3] = x;
        k += 4;
    }
    return 0;
}
#pragma static-locals(pop)

/* title_court : extras.c (banque 3) depuis la 3.87 */
#include "app.h"

/* (3.18, déplacé de highlight.c : banque 15 pleine) titres des plans :
   w = 0 coucher de soleil (selon la phase), 1 ramasseuse (deux lignes :
   8 sprites par ligne au plus), 2 champion (une ligne, sur le sol) */
extern char hl_txt[16];
u16 __fastcall__ sun_calc_f(u16 u);
u16 __fastcall__ hl_name_f(u16 w)
{
    static const char * const nm[6] = { "SOLEIL COUCHANT", "SOLEIL ROUGE", "LA NUIT TOMBE", "LES BALLES", "CHAMPION", "BALLES NEUVES" };
    const char *t;
    u8 k;
    if (w) k = (u8)(w + 2);
    else { k = (u8)far_call(BANK_SUN, (void *)sun_calc_f, 0); if (k) --k; }
    t = nm[k];
    for (k = 0; (hl_txt[k] = t[k]) != 0; ++k) ;
    return 0;
}

/* (3.18c) écran des résultats : le bloc doré du centre (rangées 20 à 22)
   alterne, toutes les 2 secondes, l'échange le plus long et la balle dehors
   la plus serrée du match (« PLUS SERREE / DEHORS 4 MM / PAR ALEX »), par
   le tampon du VBlank (3 x 19 octets). ph : 0 échange, 1 balle serrée */
u16 __fastcall__ fast_txt_f(u16 l);
extern u8 st_longest, st_fast, st_fastp;   /* (3.98 : coup le plus rapide, mreset.c) */
extern u8 st_spc[2];   /* (4.01) spc.s */
u16 __fastcall__ spc_txt_f(u16 d);
#pragma bss-name(push, "WBSS")
static u8 ra_ph;                          /* (3.98) ligne affichée (res_alt_f) */
#pragma bss-name(pop)
#pragma static-locals(push, off)
static u8 cat(char *d, u8 n, const char *s) { while (*s) d[n++] = *s++; return n; }
static u8 num(char *d, u8 n, u8 v) { if (v >= 10) d[n++] = (char)('0' + v / 10); d[n++] = (char)('0' + v % 10); return n; }
/* (3.77b) une seule ligne, rangée 25, centrée sur 30 colonnes ; a bit 1 :
   écrite directement (écran en construction, rendu coupé) */
u16 __fastcall__ res_alt_f(u16 a)
{
    char l[31];
    u8 n, i, o, c = (u8)(st_close & 0x7F), t = (u8)(st_close >> 7);
    txt_off = 0x40;
    if ((a & 2) || ++ra_ph > 3 || (ra_ph == 3 && !(st_spc[0] | st_spc[1]))) ra_ph = 0;   /* (3.98) lignes tour à tour (une ligne vide : l'échange) : échange, balle serrée, coup le plus rapide ; (4.01) cuillères et entre-jambes gagnants, s'il y en a eu */
    i = 1;
    if (ra_ph == 3) { n = (u8)far_call(12, (void *)spc_txt_f, (u16)l); i = 0; }   /* (spc.s) */
    else if (ra_ph == 2 && st_fast) {
        n = (u8)far_call(15, (void *)fast_txt_f, (u16)l);   /* « COUP MAX 198 KM/H PAR » (dq.s, banque 15) */
        c = cfg.chr[st_fastp]; t = 255;
    } else if (ra_ph != 1 || !st_close) {
        n = num(l, cat(l, 0, "PLUS LONG ÉCHANGE : "), st_longest);
        n = cat(l, n, st_longest > 1 ? " FRAPPES" : " FRAPPE");
        i = 0;
    } else {
        n = num(l, cat(l, 0, "BALLE DEHORS DE "), (u8)(c >= 10 ? c - 10 : c));
        n = cat(l, n, c >= 10 ? " CM PAR " : " MM PAR ");
        c = cfg.chr[t]; t = cfg.doubles ? cfg.chr[t + 2] : 255;
    }
    if (i) {                              /* (le joueur, ou l'équipe) */
        team_label(c, t, l + n);
        while (l[n] && n < 30) ++n;
        while (l[n - 1] == ' ') --n;
    }
    o = (u8)((30 - n) >> 1);
    for (i = 30; i > n; --i) l[i] = ' ';
    l[n] = ' '; l[30] = 0;
    if (a & 2) txt_at((u8)(1 + o), 25, l);       /* (écran vide : rien à effacer à gauche) */
    else {
        char b[30];
        for (i = 0; i < 30; ++i) b[i] = (char)(i < o ? ' ' : l[i - o]);
        vbuf_text(1, 25, b, 30);
    }
    txt_off = 0;
    return 0;
}
#pragma static-locals(pop)


