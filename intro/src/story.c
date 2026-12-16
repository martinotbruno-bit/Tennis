/* Londres 1903 — l'histoire : la promenade, l'invasion des rats, Bruno
   Martinot et sa raquette, la grande chasse, le triomphe, l'adoubement par
   la reine et la naissance du tournoi « Royal Martinot ». */
#include "lib.h"
#include "gfx.h"
#include "story.h"

#pragma code-name("BANK2")
#pragma rodata-name("BANK2D")

/* --- acteurs -------------------------------------------------------- */
#define NA 24
enum { K_NONE, K_GENT, K_LADY, K_RAT, K_FLY, K_BRUNO, K_STAR, K_EXCL, K_CONF, K_CARRY, K_FW };
enum { S_WALK, S_RUN, S_CLIMB, S_PERCH, S_IDLE, S_HIT, S_SHOP, S_GONE, S_DOOR, S_OUT };

static u8 a_k[NA], a_s[NA], a_t[NA], a_f[NA], a_y[NA], a_p[NA], a_r[NA];
static s16 a_x[NA];
static s8 a_vx[NA], a_vy[NA];
static u8 a_fx[NA], a_fy[NA];           /* sous-pixels des projectiles */
static u8 smashing;                     /* tout le monde a une raquette */
static u8 rat_rate;                     /* rats qui arrivent (0 : plus aucun) */
static u8 tick;

/* la porte de la boutique s'ouvre au passage puis se referme seule */
static u8 door_t;
static void door_open(void)
{
    if (!door_t) nt_patch(street_a1);
    door_t = 18;
}

/* places : 0-7 personnages, 8-19 rats et projectiles, 20-23 effets */
static u8 spawn(u8 k, s16 x, u8 y)
{
    u8 i = 0, e = NA;
    if (k == K_RAT) { i = 8; e = smashing ? 11 : 13; }   /* (5 rats au plus, 3 pendant la chasse) */
    else if (k == K_STAR || k == K_EXCL || k == K_CONF || k == K_FW) i = 8;   /* (effets : après les personnes) */
    for (; i < e; ++i)
        if (!a_k[i]) {
            a_k[i] = k; a_x[i] = x; a_y[i] = y; a_s[i] = 0; a_t[i] = 0;
            a_f[i] = 0; a_vx[i] = 0; a_vy[i] = 0; a_p[i] = 0; a_r[i] = 0;
            a_fx[i] = 0; a_fy[i] = 0;
            return i;
        }
    return 0xFF;
}

static void clear_all(void)
{
    u8 i;
    for (i = 0; i < NA; ++i) a_k[i] = 0;
    smashing = rat_rate = 0;
}

/* refuges (un par personne), jamais sur la façade : la poubelle, le banc,
   le pied des deux réverbères */
#define NP 4
/* trottoir (176-204), par bandes de lignes pour tenir 8 sprites par ligne :
   dames au fond (164-187, ou 156-179 armées), messieurs devant les réverbères
   (180-203), poubelle sur le trottoir (188-203), Bruno au milieu (160-191) */
#define LANE_L 188                      /* dames qui flânent entre les réverbères (jamais derrière) */
#define LANE_LS 180                     /* dames armées : au-dessus de la poubelle et des raquettes */
#define LANE_G 204
#define BIN_Y 204                       /* poubelle au bord du trottoir (188-203) */
static const u8 perch_x[NP] = { BIN_X + 7, BENCH_X + 24, LAMP1_X + 6, LAMP2_X - 3 };   /* (messieurs : le fût entre leurs mains, le corps à côté) */
static const u8 perch_y[NP] = { BIN_Y - 16, 168, 144, 144 };   /* (couvercle, assise, haut des réverbères : chaque perché sur ses lignes) */

static const u8 *const walk_g[2] = { m_gent1, m_gent2 };
static const u8 *const walk_l[2] = { m_lady1, m_lady2 };
static const u8 *const walk_n[2] = { m_gentn1, m_gentn2 };   /* (armé : sans canne) */

static u8 pole0, pole1;                 /* sprites des bouts de réverbère (posés en premier) */

static void draw_actor(u8 i)
{
    u8 k = a_k[i], fl = a_f[i], y = a_y[i];
    s16 x = a_x[i];
    switch (k) {
    case K_GENT:
    case K_LADY:
        if (a_s[i] == S_SHOP) break;
        if (k == K_GENT && (a_s[i] == S_PERCH || a_s[i] == S_CLIMB || (a_s[i] == S_RUN && a_r[i] && y < LANE_G))) {
            /* (agrippé au réverbère : mains de part et d'autre du fût, qui passe devant ;
                en grimpant ou en glissant, les mains alternent tous les 6 px) */
            u8 up = (u8)(a_s[i] != S_PERCH);
            spr_x(up && (y / 6) & 1 ? m_gentc2 : m_gentc1, x, (u8)(y + (!up && ((tick + i * 5) & 16) ? 1 : 0)), (u8)(a_p[i] == 3));
        } else if (a_s[i] == S_PERCH || a_s[i] == S_CLIMB) {
            u8 sh = (u8)((tick + i * 3) & 4 ? 1 : 0);
            spr_x(m_ladyp, x + sh, y, fl);
        } else if (a_s[i] == S_HIT) {
            spr_x(k == K_GENT ? (smashing ? m_gentsn : m_gents) : m_ladyp, x, y, fl);
            if (k == K_LADY) spr_x(m_racket, x + (fl ? -8 : 8), (u8)(y - 30), 0);
            else if (smashing) {                /* (la raquette qui frappe, au bout du bras levé ; l'autre gardée en main) */
                spr_x(m_racket, x + (fl ? -6 : 5), (u8)(y - 21), 0);
                if (i == 2) spr_x(m_racket, x + (fl ? 7 : -7), (u8)(y - 13), 1);
            }
        } else if (a_s[i] == S_IDLE) {
            spr_x(k == K_GENT ? (smashing ? m_gentn1 : m_gent1) : m_lady1, x, y, fl);
            if (smashing) spr_x(m_racket, x + (fl ? -7 : 7), (u8)(y - 14), 0);
            if (a_p[i]) spr_x(m_excl, x + (fl ? -10 : 10), (u8)(y - 34), 0);
        } else {
            u8 out = (u8)(a_s[i] == S_OUT);
            u8 ph = (u8)(((a_t[i] >> (a_s[i] == S_WALK ? 3 : 2)) + i) & 1);
            u8 hop = (u8)(out ? ((a_t[i] >> 2) & 1) * 3 : 0);       /* (il sautille de joie) */
            u8 ry = (u8)(y - 14 - hop - out * 8);                   /* (raquette brandie en sortant) */
            spr_x(k == K_GENT ? (smashing ? walk_n[ph] : walk_g[ph]) : walk_l[ph], x, (u8)(y - hop), fl);
            if (smashing) {
                spr_x(m_racket, x + (fl ? -7 : 7), ry, 0);
                if (i == 2) spr_x(m_racket, x + (fl ? 7 : -7), (u8)ry, 1);   /* une dans chaque main, à la même hauteur
                                                                            (8 px d'écart : jamais deux raquettes sur une même ligne) */
            }
        }
        break;
    case K_RAT:
        spr_x(((a_t[i] >> 2) + i) & 1 ? m_rat1 : m_rat2, x, y, fl);
        break;
    case K_FLY:
        if (a_p[i]) spr_x((a_t[i] >> 2) & 1 ? m_rat1 : m_rat2, x, y, fl);   /* bond : pattes écartées */
        else {                              /* rat smashé qui vole : si sa rangée est pleine, le bout de
                                               réverbère posé sur un passant y cède sa place (le passant
                                               passe devant le poteau quelques images, le rat ne
                                               disparaît plus) */
            if (row_load((u8)(y - 4)) >= 8) {
                u8 q, d, yy = (u8)(y - 5);
                for (q = pole0; q < pole1; ++q) {
                    d = (u8)(oam[q << 2] - yy);
                    if (d < 8 || d > 248) oam[q << 2] = 0xF0;
                }
                if (row_load((u8)(y - 4)) >= 8) {   /* (pas de poteau : une rangée plus haut ou plus bas) */
                    if (row_load((u8)(y - 12)) < 8) y -= 8;
                    else if (row_load((u8)(y + 4)) < 8) y += 8;
                    else if (row_load((u8)(y - 20)) < 8) y -= 16;
                }
            }
            spr_x((a_t[i] >> 2) & 1 ? m_ratb1 : m_ratb2, x, y, 0);
        }
        break;
    case K_BRUNO:
        /* (vu de face, raquette toujours dans la main droite, à gauche de l'écran,
            comme au gros plan : jamais retourné, sauf le coup droit vers la gauche ;
            vers la droite, c'est un revers, le bras croise devant lui) */
        if (a_s[i] == S_HIT) spr_x(fl ? m_bruh : m_brub, x, y, fl);
        else spr_x(a_s[i] == S_IDLE ? (a_p[i] ? m_bruu : m_bru)
                   : ((a_t[i] >> (smashing ? 2 : 3)) & 1 ? m_bruw : m_bruw2), x, y, 1);
        break;
    case K_CARRY: {                         /* Bruno sur le pavois, porté à bout de bras */
        u8 ph = (u8)((tick >> 3) & 1);
        spr_x(m_pav0, x, (u8)(y - 32 - ph), 1);   /* (miroir : raquette dans la main droite) */   /* (une seule pose : plus de bras qui clignote) */
        spr_x(ph ? m_port1 : m_port0, x - 12, (u8)(y - ph), 0);
        spr_x(ph ? m_port0 : m_port1, x + 12, (u8)(y - (ph ^ 1)), 0);
        break; }
    case K_FW: {                            /* feu d'artifice : fusée, puis gerbe de 8 étincelles */
        static const s8 dx[8] = { 16, 11, 0, -11, -16, -11, 0, 11 };
        static const s8 dy[8] = { 0, 11, 16, 11, 0, -11, -16, -11 };
        u8 t = a_t[i], q, r, d;
        const u8 *big = a_p[i] ? m_spkb : m_spk, *sm = a_p[i] ? m_spk1b : m_spk1;
        if (t >= 128) break;                /* (en attente : l'autre gerbe éclate) */
        if (t < 24) { spr_x(sm, x, (u8)(y + (24 - t) * 2), 0); break; }   /* (la fusée part au-dessus des porteurs) */
        t -= 24;
        if (t > 40 && (tick & 1)) break;
        r = (u8)(((u16)t * (100 - t) * 3) >> 8);
        d = (u8)(((u16)t * t) >> 7);
        for (q = 0; q < 8; ++q) {
            if (r < 8 && (q & 1)) continue;     /* (gerbe encore serrée : 4 étincelles, pas 12 sur les mêmes lignes) */
            spr_x(t < 30 ? big : sm, x + ((dx[q] * (s8)r) >> 4), (u8)(y + d + ((dy[q] * (s8)r) >> 4)), 0);
            if (t > 4 && t < 34 && (q & 1) && r >= 12)     /* (anneau intérieur, en retard) */
                spr_x(sm, x + ((dy[q] * (s8)r) >> 5), (u8)(y + d + ((dx[q] * (s8)r) >> 5)), 0);
        }
        break; }
    case K_STAR:
        spr_x((a_t[i] >> 2) & 1 ? m_star1 : m_star2, x, y, 0);
        break;
    case K_EXCL:
        spr_x(m_excl, x, y, 0);
        break;
    case K_CONF:
        spr_x(m_conf, x, y, (u8)(a_t[i] & 8));
        break;
    }
}

/* un rat projeté : vitesse au hasard ou fixée */
static void launch(u8 i, s8 vx, s8 vy)
{
    a_k[i] = K_FLY; a_vx[i] = vx; a_vy[i] = vy; a_t[i] = 0; a_fx[i] = a_fy[i] = 0; a_p[i] = 0;
    sfx(SFX_SMASH);
}

static u8 near_rat(s16 x, u8 d, u8 y)
{
    u8 i;
    s16 dx;
    for (i = 0; i < NA; ++i)
        if (a_k[i] == K_RAT && (u8)(a_y[i] - y + 10) < 24) {   /* (à portée de raquette, en hauteur aussi :
                                                          jamais un rat de la chaussée frappé depuis le trottoir) */
            dx = a_x[i] - x;
            if (dx > -(s16)d && dx < (s16)d) return i;
        }
    return 0xFF;
}

static u8 bruno;                        /* n° de Bruno dans la rue */
static u8 busy, crowd;                         /* passants qui courent : le trottoir est à eux */
static void update(void)
{
    u8 i, j;
    s16 nx;
    ++tick;
    if (door_t && --door_t == 0) nt_patch(street_a0);
    busy = 0; crowd = 0;
    for (i = 0; i < 8; ++i) {
        if ((a_k[i] == K_GENT || a_k[i] == K_LADY) &&
            (smashing || a_s[i] == S_RUN || a_s[i] == S_CLIMB || a_s[i] == S_DOOR || a_s[i] == S_OUT)) busy = 1;
        if (a_k[i] == K_BRUNO || (a_s[i] == S_PERCH && a_p[i] == 0)) crowd = 1;   /* (Bruno, ou une dame sur la poubelle :
                                                                     leurs lignes croisent celles du trottoir) */
    }
    if (rat_rate && (rand8() < rat_rate)) {
        /* couloirs : le trottoir (2 rats au plus : les passants y sont) et la chaussée */
        static const u8 rat_lane[8] = { 190, 206, 216, 226, 236, 190, 216, 226 };
        u8 r = rand8(), ly = rat_lane[(r >> 1) & 7], n = 0;   /* (contre-attaque : les passants armés tiennent le trottoir, rats sur la chaussée) */
        u8 fly = 0;
        if (ly < 216 && busy) ly = 216;    /* (trottoir déjà chargé : passants qui courent, grimpent ou sortent) */
        for (i = 0; i < 8; ++i)             /* (passants à l'écran sur les lignes des têtes des messieurs et des
                                               pieds des dames : à trois ou plus, ni couloir du haut ni bond) */
            if ((a_k[i] == K_GENT || a_k[i] == K_LADY) && a_s[i] != S_SHOP &&
                a_y[i] > 182 && a_y[i] < 214 && a_x[i] > -8 && a_x[i] < 264) ++fly;
        if (fly >= 3) { if (ly == 190) ly = 206; } else fly = 0;
        for (i = 0; i < NA; ++i) {
            if (a_k[i] == K_RAT && a_y[i] == ly) { ++n; if (((r & 1) ? a_x[i] > 230 : a_x[i] < 26)) n = 9; }   /* (pas deux rats l'un sur l'autre) */
            if (a_k[i] == K_FLY && a_p[i]) { ++fly; if (a_r[i] == ly) ++n; }   /* (bondissant : compte sur son couloir) */
        }
        j = n < ((ly == 190 && crowd) || (ly == 206 && fly >= 3) ? 1 : 2) ? spawn(K_RAT, (r & 1) ? 262 : -6, ly) : 0xFF;
        if (j != 0xFF) {
            a_f[j] = (u8)(r & 1); a_vx[j] = (s8)((r & 1) ? -2 - (r >> 7) : 2 + (r >> 7));
            /* (tous les rats entrent dans l'image au sol, en courant : plus de bonds) */
        }
    }
    for (i = 0; i < NA; ++i) {
        switch (a_k[i]) {
        case K_GENT:
        case K_LADY:
            ++a_t[i];
            switch (a_s[i]) {
            case S_WALK:
                if (smashing) {
                    u8 j, slow = 0;         /* (deux passants côte à côte dans le même sens : celui de
                                               derrière ralentit, ils ne marchent plus l'un sur l'autre) */
                    for (j = 0; j < i; ++j)
                        if ((a_k[j] == K_GENT || a_k[j] == K_LADY) && a_s[j] == S_WALK && a_f[j] == a_f[i] &&
                            a_x[j] - a_x[i] > -20 && a_x[j] - a_x[i] < 20) slow = 1;
                    if (slow ? (a_t[i] & 1) == 0 : ((a_t[i] & 1) == 0 || ((i + 1) & 2))) a_x[i] += a_f[i] ? -1 : 1;
                } else {                    /* flânerie : allure propre à chacun, arrêts, demi-tours */
                    u8 sp = a_vy[i] ? (u8)a_vy[i] : 32, acc = (u8)(a_fx[i] + sp);
                    if (acc >= 64) { acc -= 64; a_x[i] += a_f[i] ? -1 : 1; }
                    a_fx[i] = acc;
                    if (a_x[i] > 24 && a_x[i] < 232 && rand8() == 0) {
                        a_s[i] = S_IDLE; a_fy[i] = (u8)(24 + (rand8() & 63));
                    }
                }
                if (a_k[i] == K_LADY && !smashing) {   /* (les dames flânent devant les boutiques, demi-tour avant les réverbères) */
                    if (a_x[i] < 64) a_f[i] = 0;
                    if (a_x[i] > 224) a_f[i] = 1;
                }
                if (a_x[i] > 272) a_x[i] = -16;
                if (a_x[i] < -16) a_x[i] = 272;
                break;
            case S_RUN: {                   /* vers le perchoir a_p ou la boutique */
                s16 tx = a_r[i] ? 168 : perch_x[a_p[i]];
                if (a_r[i]) {               /* (vers la boutique : d'abord redescendre de son perchoir) */
                    u8 gy = a_k[i] == K_GENT ? LANE_G : LANE_LS;
                    if (a_y[i] < gy && a_k[i] == K_GENT && a_t[i] < (i == 2 ? 80 : 112)) break;   /* (et l'un après l'autre) */   /* (les messieurs attendent que les dames soient entrées :
                                                                                    8 sprites par ligne) */
                    if (a_y[i] < gy) { a_y[i] += 2; if (a_y[i] > gy) a_y[i] = gy; break; }   /* (glissade le long du fût)*/
                }
                else if (a_k[i] == K_LADY && a_y[i] > LANE_LS) a_y[i] -= 2;   /* (en fuyant, les dames reculent vers la façade :
                                                                         leurs pieds quittent les lignes des têtes des messieurs) */
                if (a_r[i] && a_x[i] > tx - 18 && a_x[i] < tx + 18) {   /* (un seul à la fois dans l'entrée :
                                                                          l'autre attend à côté de la porte) */
                    u8 j, w = 0;
                    for (j = 0; j < 8; ++j) if (j != i && a_s[j] == S_DOOR) w = 1;
                    if (w) break;
                }
                if (a_x[i] < tx) { a_x[i] += 2; a_f[i] = 0; if (a_x[i] > tx) a_x[i] = tx; }
                else if (a_x[i] > tx) { a_x[i] -= 2; a_f[i] = 1; if (a_x[i] < tx) a_x[i] = tx; }
                if (a_x[i] == tx) { a_s[i] = a_r[i] ? S_DOOR : S_CLIMB; a_t[i] = 0; }
                break; }
            case S_DOOR:                    /* il monte jusqu'à la porte et entre */
                if (a_y[i] < 186) door_open();  /* (la porte s'ouvre à son approche) */
                if (a_y[i] > 178) --a_y[i];
                else { a_s[i] = S_SHOP; a_t[i] = 0; }
                break;
            case S_OUT: {                   /* il ressort, raquette(s) brandie(s), en sautillant */
                static const u8 lane[NP] = { LANE_LS, LANE_LS, LANE_G, LANE_G };   /* (dames au fond, messieurs devant : 8 sprites par ligne) */
                if (a_y[i] < lane[i]) ++a_y[i];
                a_x[i] += a_f[i] ? -1 : 1;
                if (a_y[i] >= lane[i]) { a_y[i] = lane[i]; a_s[i] = S_WALK; a_t[i] = 0; }
                break; }
            case S_IDLE:                    /* arrêt de flâneur : il repart, parfois dans l'autre sens */
                if (a_fy[i] && --a_fy[i] == 0) {
                    a_s[i] = S_WALK;
                    a_vy[i] = (s8)(20 + (rand8() & 31));
                    if (rand8() < 64) a_f[i] ^= 1;
                }
                break;
            case S_CLIMB:
                if (a_y[i] > perch_y[a_p[i]]) --a_y[i];             /* (1 px par image : montée régulière) */
                else if (a_y[i] < perch_y[a_p[i]]) ++a_y[i];
                else { a_y[i] = perch_y[a_p[i]]; a_s[i] = S_PERCH; }
                break;
            case S_PERCH:
                break;
            case S_SHOP:                    /* dans la boutique : ressort armé, l'un après l'autre */
                if (smashing && i < 3 && a_t[i] > 20 + (2 - i) * 28) {   /* (le 4e reste au comptoir ; le monsieur sort le premier :
                                                                  il traverse la bande des dames avant qu'elles y soient) */
                    a_s[i] = S_OUT; a_x[i] = 168; a_y[i] = 178; a_f[i] = (u8)(((i + 1) >> 1) & 1); a_t[i] = 0; door_open();
                }
                break;
            case S_HIT:
                if (a_t[i] > 12) { a_s[i] = smashing ? S_WALK : S_IDLE; a_t[i] = 0; }
                break;
            }
            if (smashing && a_s[i] == S_WALK && a_k[i] == K_GENT && a_k[bruno] == K_BRUNO) {
                nx = a_x[i] - a_x[bruno];         /* (il laisse Bruno chasser seul : trop près, il repart dans l'autre
                                                     sens ; Bruno, lui et ses raquettes sur les mêmes lignes, c'était trop) */
                if (nx > -40 && nx < 40 && a_x[i] > 16 && a_x[i] < 240) a_f[i] = (u8)(nx < 0);
            }
            if (smashing && a_s[i] == S_WALK && a_x[i] > 8 && a_x[i] < 248) {   /* (jamais hors de l'écran) */
                j = near_rat(a_x[i] + (a_f[i] ? -10 : 10), 9, a_y[i]);
                if (j != 0xFF) {
                    u8 r = rand8();
                    a_s[i] = S_HIT; a_t[i] = 0;
                    launch(j, (s8)((a_f[i] ? -1 : 1) * (2 + (r & 3))), (s8)(-5 - (r >> 6)));
                }
            }
            break;
        case K_RAT:
            ++a_t[i];
            a_x[i] += a_vx[i];
            if (!a_r[i] && (a_t[i] & 15) == 0 && rand8() < 60) { a_vx[i] = -a_vx[i]; a_f[i] ^= 1; }   /* (a_r : tout droit) */
            if (busy && a_y[i] >= 190 && a_y[i] < 216) {   /* (les passants courent : il file sur la chaussée, loin de leurs pieds) */
                a_y[i] += 3; if (a_y[i] > 216) a_y[i] = 216;
            }
            if (a_x[i] < -12 || a_x[i] > 268) a_k[i] = 0;
            break;
        case K_FLY:
            ++a_t[i];
            a_x[i] += a_vx[i];
            a_fy[i] += 40;                  /* gravité légère : ils vont loin */
            if (a_fy[i] < 40) ++a_vy[i];
            nx = (s16)a_y[i] + a_vy[i];
            if (a_p[i] && a_vy[i] > 0 && nx >= a_r[i]) {   /* bond fini : il retombe et court */
                a_k[i] = K_RAT; a_y[i] = a_r[i]; a_p[i] = 0; a_r[i] = 0; a_t[i] = 0;
                break;
            }
            if (nx < 36) {                  /* sorti par le haut (sous le bandeau) : une étoile */
                if (!smashing && a_x[i] > 8 && a_x[i] < 248) { spawn(K_STAR, a_x[i], 44); sfx(SFX_DING); }
                a_k[i] = 0;
            } else if (nx > 236 || a_x[i] < -8 || a_x[i] > 264) a_k[i] = 0;
            else a_y[i] = (u8)nx;
            break;
        case K_BRUNO:
            ++a_t[i];
            if (a_s[i] == S_HIT && a_t[i] > (smashing ? 8 : 14)) { a_s[i] = smashing ? S_WALK : S_IDLE; a_t[i] = 0; }
            if (smashing && a_s[i] == S_WALK) {
                /* il fonce : vers le rat le plus proche devant lui, en changeant
                   de couloir ; au bord de l'écran, demi-tour */
                u8 best = 0xFF, bd = 255, d;
                for (j = 8; j < 14; ++j)
                    if (a_k[j] == K_RAT && a_y[j] >= 222) {   /* (les rats du couloir 216 : aux messieurs) */
                        nx = a_x[j] - a_x[i];
                        if (a_f[i]) nx = -nx;
                        if (nx > 0 && nx < 200) { d = (u8)nx; if (d < bd) { bd = d; best = j; } }
                    }
                a_x[i] += a_f[i] ? -3 : 3;
                {                           /* (jamais plus haut que 228 : sa tête quitterait les lignes de la
                                               poubelle et des raquettes des messieurs, 8 sprites par ligne) */
                    u8 ty = best != 0xFF && a_y[best] > 228 ? a_y[best] : 228;
                    if (a_y[i] < ty) ++a_y[i];
                    else if (a_y[i] > ty) --a_y[i];
                }
                if (a_x[i] < 16) a_f[i] = 0;
                if (a_x[i] > 240) a_f[i] = 1;
                if (best != 0xFF && bd < 14 && (u8)(a_y[best] - a_y[i] + 6) < 12) {
                    a_s[i] = S_HIT; a_t[i] = 0;
                    launch(best, (s8)(a_f[i] ? -5 : 5), (s8)(-7 - (rand8() & 3)));
                }
            }
            break;
        case K_STAR:
            if (++a_t[i] > 48) a_k[i] = 0;
            break;
        case K_EXCL:
            if (++a_t[i] > 40) a_k[i] = 0;
            break;
        case K_FW:                          /* la gerbe retombe et s'éteint : une autre part */
            if (++a_t[i] > 74 && a_t[i] < 128) {   /* (l'une après l'autre : celle-ci éclatera quand l'autre s'éteint,
                                                       jamais deux gerbes sur les mêmes lignes) */
                a_t[i] = (u8)(a_t[a_r[i]] - 50); a_p[i] ^= 1;   /* (a_r : l'autre gerbe) */
                a_x[i] = (s16)(40 + (rand8() % 176)); a_y[i] = (u8)(60 + (rand8() & 31));
            }
            if (a_t[i] == 24) { sfx(SFX_STEP); pal_buf[2] = 0x12; pal_dirty = 1; }   /* l'éclair illumine le ciel (claquement sur le bruit : la mélodie continue) */
            if (a_t[i] == 28) { pal_buf[2] = 0x01; pal_dirty = 1; }
            break;
        case K_CONF:
            ++a_t[i];
            if (a_t[i] & 1) ++a_y[i];
            a_x[i] += ((a_t[i] >> 4) & 1) ? 1 : -1;
            if (a_y[i] > 200) { a_y[i] = 40; a_x[i] = (s16)rand8(); }
            break;
        }
    }
}

static u8 show_bin;                     /* la poubelle (sprite) est dans le décor */
static u8 night_bin;                    /* triomphe : n° du pavois, porteurs derrière la poubelle du décor */
/* (BIN_Y : en tête du fichier) */

static u8 bin;
static void draw_bin(u8 *done)
{
    u8 i;
    for (i = 8; i < NA; ++i)                /* rats plus près que la poubelle : devant elle */
        if ((a_k[i] == K_RAT || a_k[i] == K_FLY) && a_y[i] > BIN_Y && a_x[i] < BIN_X + 40) { done[i] = 1; draw_actor(i); }
                                            /* (seulement ceux qui la croisent : les autres passent après elle,
                                                la poubelle n'est jamais effacée par la limite de 8 sprites) */
    spr_x(m_bin, BIN_X + 7, BIN_Y, 0);
    bin = 0;
}

static void step(void)
{
    u8 i, k, best, by, done[NA];
    bin = show_bin;
    update();
    if (night_bin && a_x[night_bin - 1] < 72)   /* (triomphe : masque derrière le décor à la forme de la poubelle :
                                               ses lattes passent devant les porteurs) */
        spr_x(m_binp, BIN_X + 7, 197, 2);
    pole0 = spr_n();
    if (show_bin || night_bin) {            /* réverbères : ceux qui passent derrière y disparaissent */
        static const u8 lamp_x[2] = { LAMP1_X, LAMP2_X };
        u8 l, top, bot, t;
        s16 dx;
        for (l = 0; l < 2; ++l) {
            top = 255; bot = 0;
            for (i = 0; i < NA; ++i) {
                k = a_k[i];
                if (!(k == K_GENT || k == K_LADY || k == K_BRUNO || k == K_RAT || k == K_CARRY || (k == K_FLY && a_p[i])) || a_y[i] >= 199) continue;   /* (rats du trottoir et porteurs aussi) */
                if ((k == K_GENT || k == K_LADY) && a_s[i] == S_SHOP) continue;
                dx = a_x[i] - lamp_x[l] - 1;
                if (k == K_CARRY) { if (dx <= -30 || dx >= 30) continue; }   /* (pavois : 40 px, porteurs de part et d'autre) */
                else if (dx <= -15 || dx >= 15) continue;
                t = (u8)(a_y[i] - (k == K_RAT || k == K_FLY ? 10 : k == K_CARRY ? 90 : 42));
                if (t < top) top = t;
                t = a_y[i];
                if (k == K_GENT && (a_s[i] == S_PERCH || a_s[i] == S_CLIMB || a_s[i] == S_RUN)) t -= a_s[i] == S_RUN ? 16 : 8;   /* (en glissant : bas du fût laissé au décor) */   /* (agrippé à côté du poteau :
                                                    ses jambes ne le touchent pas ; une ligne de 8 sprites de moins près de la poubelle) */
                if (t > bot) bot = t;
            }
            if (!bot) continue;
            if (top < 112) top = 112;
            for (t = (u8)(bot - 8); ; t -= 8) {
                spr(m_pole, lamp_x[l], t, 0);
                if (t <= (u8)(top + 8)) break;
            }
        }
    }
    pole1 = spr_n();
    for (i = 0; i < NA; ++i) done[i] = 0;
    if (bin) {                              /* personne derrière elle : la poubelle (et ses rats) après les
                                               passants, un passant n'est jamais effacé à sa place */
        u8 back = 0;
        for (i = 0; i < 8; ++i)
            if ((a_k[i] == K_GENT || a_k[i] == K_LADY || a_k[i] == K_BRUNO) && a_s[i] != S_SHOP &&
                a_y[i] < BIN_Y && a_x[i] > BIN_X - 10 && a_x[i] < BIN_X + 24) back = 1;
        if (!back) bin = 2;
    }
    if (bin == 1) {                              /* personne devant elle ne la croise : la poubelle d'abord, avant
                                               même Bruno (derrière elle quand il smashe à côté) ; la limite
                                               de 8 sprites par ligne ne l'efface plus */
        for (i = 0; i < 8; ++i)             /* (ceux qui la croisent par devant d'abord) */
            if ((a_k[i] == K_GENT || a_k[i] == K_LADY || a_k[i] == K_BRUNO) && a_s[i] != S_SHOP &&
                a_y[i] >= BIN_Y && a_x[i] > BIN_X - 10 && a_x[i] < BIN_X + 24) { done[i] = 1; draw_actor(i); }
        draw_bin(done);
    }
    for (i = 0; i < NA; ++i) {
        if (smashing && a_k[i] == K_BRUNO && !done[i]) { done[i] = 1; draw_actor(i); }   /* (jamais effacé par la limite de 8 sprites) */
    }
    /* du premier plan au fond (le plus proche passe devant) ; les personnes
       d'abord, les rats et les effets ensuite : si une ligne déborde (8
       sprites), c'est un rat qui s'efface, jamais le corps d'un passant */
    for (k = 0; k < 8; ++k) {               /* (les 8 premiers seulement : personnes ; rats et effets après) */
        best = 0xFF; by = 0;
        for (i = 0; i < 8; ++i)
            if (a_k[i] && !done[i] && a_y[i] >= by) { by = a_y[i]; best = i; }
        if (best == 0xFF) break;
        if (bin == 1 && by < BIN_Y) draw_bin(done);   /* (la poubelle et les rats plus près passent avant ceux du fond) */
        done[best] = 1;
        draw_actor(best);
    }
    if (bin) draw_bin(done);
    /* rats et effets : l'ordre tourne à chaque image, si une ligne déborde
       ce n'est jamais le même qui s'efface (bref scintillement) */
    k = (u8)(tick % (NA - 8));
    for (i = 0; i < NA - 8; ++i) {
        best = (u8)(8 + k);
        if (++k >= NA - 8) k = 0;
        if (a_k[best] && !done[best]) draw_actor(best);
    }
    frame();
}

static void run(u16 n)
{
    while (n-- && !skip) step();
}

/* légende tapée, puis n images de lecture */
static void say(const char *a, const char *b, u16 n)
{
    caption(a, b);
    while (caption_busy() && !skip) step();
    run(n);
}

/* --- gros plans ----------------------------------------------------- */
static u8 storm;                        /* la rue revient sous l'orage */

static void street_back(void)
{
    fade_out();
    load_scene(STREET_BANK, street_chr, street_nt0, 0, storm ? street_storm : street_pal);
    show_bin = 1; night_bin = 0; door_t = 0;
    ppu_on();
    fade_in();
}

/* gros plan : n images, petite animation en sprites selon la scène */
enum { V_NONE, V_PANIC, V_HERO, V_LAUGH, V_STUN, V_RAT, V_EAGER };
static const u8 * const panic_fr[PANIC_FRAMES] = { panic_a0, panic_a1, panic_a2 };
static const u8 * const mock_fr[4] = { mock_a0, mock_a1, mock_a0, mock_a2 };      /* « ha-ha » */
static const u8 * const stun_fr[4] = { stun_a0, stun_a1, stun_a0, stun_a2 };      /* balancier */
static const u8 * const eager_fr[4] = { eager_a0, eager_a1, eager_a0, eager_a2 };  /* regards, sourires */
static s8 ex, ey, gx, gy;
static const u8 * const ratmad_fr[RATMAD_FRAMES] = { ratmad_a0, ratmad_a1, ratmad_a2 };
static const s8 circ[16] = { 0, 3, 5, 6, 7, 6, 5, 3, 0, -3, -5, -6, -7, -6, -5, -3 };

static void vig_run(u16 n, u8 mode)
{
    u8 k, t;
    while (n-- && !skip) {
        t = (u8)++tick;
        switch (mode) {
        case V_PANIC:                       /* rats à l'échelle sur le trottoir, regards affolés, cris */
            if ((t & 7) == 0) nt_patch(panic_fr[rand8() % PANIC_FRAMES]);
            if ((t & 3) == 0) { ex = (s8)((rand8() & 7) - 3); ey = (s8)((rand8() & 3) - 1); }
            if ((t & 3) == 2) { gx = (s8)((rand8() & 7) - 3); gy = (s8)((rand8() & 3) - 1); }
            spr_x(m_pups, (u8)(EYE_LX + ex), (u8)(EYE_LY + ey), 0);
            spr_x(m_pups, (u8)(EYE_LX + 24 + ex), (u8)(EYE_LY + ey), 0);
            spr_x(m_pupl, (u8)(EYE_GX + gx), (u8)(EYE_GY + gy), 0);
            spr_x(m_pupl, (u8)(EYE_GX + 24 + gx), (u8)(EYE_GY + gy), 0);
            k = (u8)((t >> 2) & 1);
            /* sur le trottoir, derrière les personnages : toute tuile qui touche un
               buste (dame x 32-99, monsieur x 144-219 à hauteur des rats) passe derrière,
               plus aucune ne recouvre un bord du costume */
            zl0 = 29; zr0 = 103; zl1 = 141; zr1 = 223;
            spr_zone(k ? m_ratg1 : m_ratg2, (u8)(t * 3), 226, 0);
            spr_zone(k ? m_ratg2 : m_ratg1, (u8)(200 - t * 2), 226, 1);
            k = (u8)(t & 31);
            if (k < 20) {
                spr_x(m_sweat, 30 - (k >> 1), (u8)(92 + k), 0);
                spr_x(m_sweat, 236 - (k >> 1), (u8)(100 + k), 0);
            }
            break;
        case V_RAT:                         /* le rat fou : yeux qui tournent, gueule, bave */
            if ((t & 3) == 0) nt_patch(ratmad_fr[rand8() % RATMAD_FRAMES]);
            k = (u8)(t >> 1);
            spr_x(m_pupl, (u8)(RM_EX1 + circ[k & 15]), (u8)(RM_EY + circ[(k + 4) & 15]), 0);
            k = (u8)(t * 3 >> 1);
            spr_x(m_pups, (u8)(RM_EX2 - circ[k & 15]), (u8)(RM_EY + 2 + circ[(k + 4) & 15]), 0);
            k = (u8)(t & 31);
            if (k < 24) {
                spr_x(m_sweat, 104, (u8)(186 + k), 0);
                spr_x(m_sweat, 152, (u8)(190 + (k >> 1)), 0);
            }
            break;
        case V_HERO:                        /* éclats sur le cadre de la raquette */
            spr_x((t >> 2) & 1 ? m_star1 : m_star2, 40 + ((t >> 4) & 3) * 12, (u8)(42 + ((t >> 5) & 1) * 40), 0);
            spr_x((t >> 3) & 1 ? m_star2 : m_star1, 84, 56, 0);
            break;
        case V_LAUGH:                       /* larmes de rire */
            k = (u8)(t & 15);
            if ((t & 7) == 0) nt_patch(mock_fr[(t >> 3) & 3]);
            spr_x(m_sweat, 32, (u8)(160 + k), 0);
            spr_x(m_sweat, 82, (u8)(152 + k), 0);
            break;
        case V_EAGER:                       /* « il nous faut des raquettes ! » : regards décidés */
            if ((t & 15) == 0) nt_patch(eager_fr[(t >> 4) & 3]);
            break;
        case V_STUN:                        /* « ! » au-dessus des têtes */
            if ((t & 7) == 0) nt_patch(stun_fr[(t >> 3) & 3]);
            if ((t & 16) == 0) {
                spr_x(m_excl, 36, 88, 0); spr_x(m_excl, 98, 84, 0);
                spr_x(m_excl, 160, 86, 0); spr_x(m_excl, 228, 84, 0);
            }
            break;
        }
        frame();
    }
}

static void vignette(u8 bank, const u8 *chr, const u8 *nt, const u8 *pal,
                     const char *a, const char *b, u16 n, u8 mode)
{
    fade_out();
    load_scene(bank, chr, nt, 0, pal);
    ppu_on();
    fade_in();
    caption(a, b);
    vig_run(n, mode);
}

/* --- actes ---------------------------------------------------------- */
static void title(void)
{
    u16 n;
    u8 t, k;
    static const u8 bx[3] = { 0, 90, 170 }, by[3] = { 84, 100, 70 };
    load_scene(TITLE_BANK, title_chr, title_nt0, 0, title_pal);
    ppu_on();
    music_play(1);
    fade_in();
    for (n = 0; n < 330 && !skip; ++n) {
        t = (u8)n;
        if ((n % 24) == 0) {                /* la Tamise scintille doucement (deux bleus voisins) */
            pal_buf[10] ^= (0x11 ^ 0x12); pal_dirty = 1;
        }
        for (k = 0; k < 3; ++k)             /* mouettes qui longent le ciel */
            spr_x(((t >> 3) + k) & 1 ? m_bird1 : m_bird2, (u8)(bx[k] + (u8)((n * 3) >> 2)),   /* (n : jamais remis à zéro) */
                  (u8)(by[k] + (((t >> 4) + k) & 1)), 0);
        frame();
    }
    fade_out();
}


static void street(void)
{
    u8 i, j;
    static const s16 wx[NP] = { 96, 200, 150, 240 };
    clear_all();
    load_scene(STREET_BANK, street_chr, street_nt0, 0, street_pal);
    show_bin = 1; night_bin = 0; door_t = 0;
    for (i = 0; i < NP; ++i) {               /* deux couloirs : vers la droite au fond, vers la gauche devant */
        j = spawn((i >> 1) ? K_GENT : K_LADY, wx[i], (u8)((i >> 1) ? LANE_G : LANE_L));   /* (couloirs écartés : 8 sprites par ligne au plus) */   /* (habits noirs : jamais devant la vitrine noire) */
        a_f[j] = (u8)(i >> 1);
        a_vy[j] = (s8)(20 + (rand8() & 31));
    }
    ppu_on();
    fade_in();
    say("UN BEAU MATIN DE PRINTEMPS,", "LA BONNE SOCIETE SE PROMENE...", 360);

    /* l'orage : la musique de l'invasion prend le relais sans silence */
    caption_off();
    run(30);
    music_play(2);
    run(40);                                /* (plein jour jusqu'à l'éclair : la façade change d'un coup) */
    sfx(SFX_THUNDER); flash(3);
    set_pal(street_storm); spr_pal();
    say("SOUDAIN, LE CIEL S'ASSOMBRIT", 0, 90);

    /* les rats */
    rat_rate = 40;
    run(50);
    rat_rate = 110;
    for (i = 0; i < NA; ++i)
        if (a_k[i] == K_GENT || a_k[i] == K_LADY) {
            a_s[i] = S_RUN; a_p[i] = (u8)(i % NP); a_r[i] = 0; a_fy[i] = 0;
        }
    sfx(SFX_SCREAM);
    say("DES MILLIERS DE RATS", "ENVAHISSENT LES RUES !", 200);
    storm = 1;
    scene_split(ratmad_chr2, RATMAD_SPLIT);
    sfx(SFX_SQUEAK);
    vignette(RATMAD_BANK, ratmad_chr, ratmad_nt0, ratmad_pal, "KIIIIIIK ! KIIIK !", "KIIIIIIIIIIK !!!", 150, V_RAT);
    scene_split(panic_chr2, PANIC_SPLIT);
    vignette(PANIC_BANK, panic_chr, panic_nt0, panic_pal, "AAAAAH ! AU SECOURS !", "DES RATS ! DES RATS PARTOUT !", 200, V_PANIC);
    street_back();
    say("LA PANIQUE EST TOTALE...", 0, 100);
}

static void hero(void)
{
    u8 i, r;
    /* Bruno sort de la boutique */
    rat_rate = 50;
    music_play(3);
    bruno = spawn(K_BRUNO, 168, 176);
    a_s[bruno] = S_WALK;
    door_open(); door_t = 40;
    caption("UN BEL HOMME SORT", "DE SA BOUTIQUE...");
    for (i = 0; i < 24 && !skip; ++i) { if (i & 1) ++a_y[bruno]; step(); }
    a_y[bruno] = GROUND_Y;
    for (i = 0; i < 40 && !skip; ++i) { a_x[bruno] -= 1; a_f[bruno] = 0; step(); }   /* (vu de face : pas de miroir,
                                                                                    la raquette reste dans la même main) */
    a_s[bruno] = S_IDLE; a_p[bruno] = 1;
    while (caption_busy() && !skip) step();
    run(40);
    say("... C'EST BRUNO MARTINOT !", 0, 80);
    scene_split(hero_chr2, HERO_SPLIT);
    vignette(HERO_BANK, hero_chr, hero_nt0, hero_pal, "IL VA FALLOIR", "TOUS LES SMASHER !", 200, V_HERO);
    scene_split(mock_chr2, MOCK_SPLIT);
    vignette(MOCK_BANK, mock_chr, mock_nt0, mock_pal, "HA ! HA ! HA ! AVEC UNE", "RAQUETTE DE TENNIS ?", 170, V_LAUGH);
    caption("QUEL PETIT RIGOLO !", 0);
    vig_run(110, V_LAUGH);
    a_p[bruno] = 0;
    street_back();

    /* trois smashs, chacun différent, et rapprochés */
    rat_rate = 0;
    for (r = 0; r < 3 && !skip; ++r) {
        u8 k, rat;
        for (k = 0; k < NA; ++k) if (a_k[k] == K_RAT) a_k[k] = 0;
        caption_off();
        a_s[bruno] = S_WALK; a_t[bruno] = 0;    /* il trottine sur place, aux aguets */
        if (r == 0) {                           /* de droite : revers, dans la lune */
            rat = spawn(K_RAT, 262, 196);
            a_f[rat] = 1; a_vx[rat] = -3; a_r[rat] = 1; a_f[bruno] = 0;
            while (!skip && a_k[rat] == K_RAT && a_x[rat] > a_x[bruno] + 12) step();
            a_x[rat] = a_x[bruno] + 10; a_y[rat] = 176;
            launch(rat, 2, -9);
        } else if (r == 1) {                    /* de gauche (sa main droite) : coup droit, il file hors de l'écran */
            rat = spawn(K_RAT, -6, 196);
            a_f[rat] = 0; a_vx[rat] = 4; a_r[rat] = 1; a_f[bruno] = 1;
            while (!skip && a_k[rat] == K_RAT && a_x[rat] < a_x[bruno] - 12) step();
            a_x[rat] = a_x[bruno] - 10; a_y[rat] = 178;
            launch(rat, -7, -4);
        } else {                                /* il lui saute dessus : smash de volée, coup droit */
            rat = spawn(K_RAT, -6, 196);
            a_f[rat] = 0; a_vx[rat] = 3; a_r[rat] = 1; a_f[bruno] = 1;
            while (!skip && a_k[rat] == K_RAT && a_x[rat] < a_x[bruno] - 70) step();
            a_k[rat] = K_FLY; a_p[rat] = 1; a_r[rat] = 250; a_vy[rat] = -3; a_fy[rat] = 0;
            sfx(SFX_SQUEAK);
            while (!skip && a_k[rat] == K_FLY && a_x[rat] < a_x[bruno] - 14) step();
            a_x[rat] = a_x[bruno] - 8;
            launch(rat, -1, -11);
        }
        a_s[bruno] = S_HIT; a_t[bruno] = 0;
        flash(2);
        run(r ? 36 : 70);
        for (k = 0; k < NA; ++k)
            if ((a_k[k] == K_GENT || a_k[k] == K_LADY) && rand8() < 160)
                spawn(K_EXCL, a_x[k], (u8)(a_y[k] - 36));
        if (r == 0) {
            scene_split(stun_chr2, STUN_SPLIT);
            vignette(STUN_BANK, stun_chr, stun_nt0, stun_pal, "...!!!", "IL L'A ENVOYE DANS LA LUNE !", 170, V_STUN);
            street_back();
        }
        else if (r == 1) say("ET D'UN COUP DROIT !", 0, 50);
        else say("ET D'UNE VOLEE !", 0, 50);
        if (r < 2) {                            /* il guette le suivant, à droite, à gauche */
            a_s[bruno] = S_WALK;
            for (k = 0; k < 40 && !skip; ++k) {
                a_y[bruno] = (u8)(GROUND_Y - ((k >> 2) & 1) * 2);
                if ((k & 15) == 15) a_f[bruno] ^= 1;
                step();
            }
            a_y[bruno] = GROUND_Y;
        }
    }
    sfx(SFX_CHEER);
    scene_split(eager_chr2, EAGER_SPLIT);
    vignette(EAGER_BANK, eager_chr, eager_nt0, eager_pal, "CA MARCHE !", "IL NOUS FAUT DES RAQUETTES !", 190, V_EAGER);
    street_back();
}

static void hunt(void)
{
    u8 i;
    /* tout le monde se rue dans la boutique */
    for (i = 0; i < NA; ++i)
        if (a_k[i] == K_GENT || a_k[i] == K_LADY) { a_s[i] = S_RUN; a_r[i] = 1; a_t[i] = 0; }
    say("ILS DEVALISENT LA BOUTIQUE", "DE RAQUETTES !", 120);
    while (!skip) {                         /* tous entrés ? */
        u8 n = 0;
        for (i = 0; i < NA; ++i) if ((a_k[i] == K_GENT || a_k[i] == K_LADY) && (a_s[i] == S_RUN || a_s[i] == S_DOOR)) ++n;
        if (!n) break;
        step();
    }
    for (i = 0; i < NA; ++i) if ((a_k[i] == K_GENT || a_k[i] == K_LADY)) { a_t[i] = 0; a_x[i] = 168; a_s[i] = S_SHOP; }
    smashing = 1;
    rat_rate = 140;
    music_play(4);
    a_s[bruno] = S_WALK;
    run(60);
    say("ET TOUT LONDRES", "SE MET A SMASHER !", 330);
    rat_rate = 0;
    run(120);
}

static const u8 * const parade_fr[4] = { parade_a0, parade_a1, parade_a0, parade_a2 };

static void triumph(void)
{
    u8 i, c, f;
    clear_all();
    storm = 0;
    fade_out();
    load_scene(PARADE_BANK, parade_chr, parade_nt0, 0, parade_pal);
    show_bin = 0; door_t = 0;
    /* sprites : gerbes rouge-or (palette 1) et bleu-blanc (palette 2) */
    pal_buf[16 + 5] = 0x16; pal_buf[16 + 6] = 0x27; pal_buf[16 + 7] = 0x38;
    pal_buf[16 + 9] = 0x11; pal_buf[16 + 10] = 0x2C; pal_buf[16 + 11] = 0x30;
    ppu_on();
    fade_in();
    c = spawn(K_CARRY, -24, GROUND_Y);
    night_bin = (u8)(c + 1);
    for (i = 0; i < 2; ++i) {
        f = spawn(K_FW, (s16)(64 + i * 120), (u8)(70 + i * 16));
        a_p[f] = i; a_t[f] = (u8)(i ? 256 - 50 : 0);   /* (la 2e éclate quand la 1re s'éteint) */
        if (i) { a_r[f] = c; a_r[c] = f; } else c = f;   /* (chacune connaît l'autre ; c : le pavois, repris après) */
    }
    c = (u8)(night_bin - 1);
    music_play(3);
    sfx(SFX_CHEER);
    caption("BRUNO EST PORTE EN TRIOMPHE !", "LONDRES FETE SON HEROS !");
    f = 0;
    while (!skip && a_x[c] < 284) {
        ++a_x[c];
        if ((tick & 7) == 0) nt_patch(parade_fr[f++ & 3]);
        step();
    }
    night_bin = 0;
    fade_out();
}

void story(void)
{
    skip = 0;
    storm = 0;
    title();
    if (!skip) street();
    if (!skip) hero();
    if (!skip) hunt();
    if (!skip) triumph();
    if (!skip) knight();
    if (!skip) finale();
}
