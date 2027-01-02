/* Royal Martinot — compétitions : tournoi, poules, championnat, saison,
 * tournoi personnalisé (CDC 4.2) et le Grand Martinot (4
 * tournois de 16 joueurs, ou 8 équipes en double, à la manière des tournois
 * du Grand Chelem).
 *
 * Tout ce qui ne dépend pas du joueur est déterminé par une graine de 8 bits :
 * le tirage des adversaires, leur niveau et les résultats des matchs simulés
 * entre joueurs contrôlés par l'ordinateur. Un code de reprise n'a donc besoin
 * que de la graine, de l'étape et des résultats du joueur. */
#include "comp.h"
#include "password.h"
#include "gfx.h"
#include "app.h"
#include "game.h"
#include "stats.h"

#pragma static-locals(on)

/* comp_name[] est dans la banque fixe (gfx.c) : lu depuis plusieurs banques */

u8 c_active, c_type, c_stage, c_seed, c_results, c_trophies, c_opts, c_lvl, c_over, c_rank;
u8 c_surf, c_env, c_cond, c_fmt, c_n, c_dbl, c_hum2, c_slam;
#pragma bss-name(push, "WBSS")
u8 c_pl[16], c_rt[16];
u8 c_pl2[16];                 /* double : partenaire de chaque inscrit */
u16 c_gres;
/* compétition à plusieurs joueurs humains (en simple ; jusqu'à 4, c_nh). Le joueur k est l'inscrit hum_e[k] (le joueur 1 :
   l'inscrit 0), répartis dans le tableau (les autres moitiés, quarts,
   poules) ; ils jouent à tour de rôle ; c_me : celui dont c'est le tour, HM
   son inscrit. Ses résultats sont dans c_stage, c_results, c_gres, c_over,
   c_rank ; ceux des autres dans os_*[k]. */
#pragma bss-name(pop)
#pragma bss-name(push, "ZEROPAGE")       /* (RAM de travail pleine : page zéro) */
u8 c_nh, c_me, HM;
u8 hum_e[4], c_hc[4];                     /* inscrit et personnage de chaque joueur humain */
u8 os_st[4], os_res[4], os_ov[4], os_rk[4];
u16 os_gr[4];
#pragma bss-name(pop)
#pragma zpsym("c_nh")
#pragma zpsym("c_me")
#pragma zpsym("HM")
#pragma zpsym("hum_e")
#pragma zpsym("c_hc")
#pragma zpsym("os_st")
#pragma zpsym("os_res")
#pragma zpsym("os_ov")
#pragma zpsym("os_rk")
#pragma zpsym("os_gr")
#pragma static-locals(push, off)
static void hum_save(void)
{
    u8 k = c_me;
    os_st[k] = c_stage; os_res[k] = c_results; os_ov[k] = c_over; os_rk[k] = c_rank; os_gr[k] = c_gres;
}
static void hum_load(u8 k)
{
    c_stage = os_st[k]; c_results = os_res[k]; c_over = os_ov[k]; c_rank = os_rk[k]; c_gres = os_gr[k];
    c_me = k; HM = hum_e[k];
}
void __fastcall__ comp_switch(u8 k) { hum_save(); hum_load(k); }   /* (3.82 : aussi pour comp_susp, susp.s) */
/* l'inscrit e est-il un autre joueur humain que celui dont c'est le tour ?
   (son numéro, sinon $FF) */
static u8 hum_of(u8 e)
{
    u8 k;
    for (k = 0; k < c_nh; ++k) if (k != c_me && hum_e[k] == e) return k;
    return 0xFF;
}
#pragma static-locals(pop)
char comp_l1[32], comp_l2[32];
static u8 c_shown;            /* étape dont le tournoi a été annoncé (Grand Martinot) */

static u16 rs;
static void rs_seed(u8 a, u8 b) { rs = (u16)(((u16)a << 8) | b) ^ 0xACE1; if (!rs) rs = 1; }
static u8 rn(void)
{
    rs ^= rs << 7;
    rs ^= rs >> 9;
    rs ^= rs << 8;
    return (u8)rs;
}

/* a (index d'inscrit, jamais le joueur) bat-il b ? Probabilité selon le niveau */
static u8 sim_win(u8 a, u8 b, u8 salt)
{
    s16 p = 128 + ((s16)c_rt[a] - (s16)c_rt[b]) * 50;
    rs_seed((u8)(c_seed ^ (a << 4) ^ b), (u8)(salt * 29 + 7));
    rn();
    return (u8)((s16)rn() < p);
}

static u8 nrounds(void) { return (u8)(c_n == 16 ? 4 : c_n == 8 ? 3 : c_n == 4 ? 2 : 0); }
/* nombre de tournois (saison, Grand Martinot : 4 ; Martinworld Tour : 8, 3.87) */
static u8 nev(void) { return (u8)(c_type == CT_WORLD ? 8 : 4); }

u8 __fastcall__ comp_build(u8 unused)
{
    static const u8 rt8[7] = { 2, 2, 1, 1, 1, 0, 0 };
    static const u8 rt6[5] = { 2, 1, 1, 0, 0 };
    static const u8 rt4[3] = { 2, 1, 0 };
    static const u8 rt16[15] = { 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0 };
    u8 pool[NCHARS], np = 0, i, j, t, h2c = c_pl2[0];
    c_n = 8;
    if (c_type == CT_LEAGUE) c_n = 6;
    if (c_type == CT_GRAND && !c_dbl) c_n = 16;   /* en double : 8 équipes (16 joueurs) */
    if (c_type == CT_CUSTOM && !(c_opts & CO_SIZE8)) c_n = 4;
    /* adversaires tirés parmi les 16 personnages d'origine : Margaux (16) est
       la joueuse que l'on choisit, jamais une adversaire tirée au sort ; les
       anciens codes redonnent ainsi exactement les mêmes tableaux */
    for (i = 0; i < 16; ++i) {
        if (i == c_pl[0] || (c_dbl && i == h2c)) continue;
        for (j = 1; j < c_nh && c_hc[j] != i; ++j) ;     /* (les autres joueurs humains) */
        if (j == c_nh) pool[np++] = i;
    }
    rs_seed(c_seed, 0x33);
    for (i = np - 1; i > 0; --i) { j = (u8)(rn() % (u8)(i + 1)); t = pool[i]; pool[i] = pool[j]; pool[j] = t; }
    c_rt[0] = 1;
    if (!c_dbl) c_pl2[0] = 255;
    for (i = 1; i < c_n; ++i) {
        if (c_dbl) { c_pl[i] = pool[(i - 1) * 2]; c_pl2[i] = pool[(i - 1) * 2 + 1]; }
        else { c_pl[i] = pool[i - 1]; c_pl2[i] = 255; }
        c_rt[i] = c_n == 16 ? rt16[i - 1] : c_n == 8 ? rt8[i - 1] : c_n == 6 ? rt6[i - 1] : rt4[i - 1];
    }
    /* mélange des niveaux pour que les têtes de série ne soient pas toujours au même endroit */
    for (i = (u8)(c_n - 1); i > 1; --i) { j = (u8)(1 + rn() % i); t = c_rt[i]; c_rt[i] = c_rt[j]; c_rt[j] = t; }
    /* second joueur humain : dans l'autre moitié du tableau (l'autre
       poule) ; ils ne se rencontrent qu'à la fin, ou au gré des tableaux */
    /* joueurs humains 2 à 4 : dans l'autre moitié, puis les autres
       quarts (poules : deux par poule) ; ils ne se rencontrent qu'à la fin,
       ou au gré des tableaux */
    if (c_dbl || !c_nh) c_nh = 1;
    c_me = 0; HM = 0; hum_e[0] = 0; c_hc[0] = c_pl[0];   /* (3.94b : c_hc, le personnage de chaque joueur humain dans la compétition : seatxt.c, pod_fix) */
    for (i = 0; i < 4; ++i) { os_st[i] = os_res[i] = os_ov[i] = os_rk[i] = 0; os_gr[i] = 0; }
    for (i = 1; i < c_nh; ++i) {
        j = (u8)(i == 1 ? c_n >> 1 : i == 2 ? c_n >> 2 : (c_n >> 1) + (c_n >> 2));
        hum_e[i] = j;
        c_hc[i] = c_pl[j] = c_hc[i] == c_pl[0] ? pool[np - i] : c_hc[i];
        c_rt[j] = 1;
    }
    (void)unused;
    c_active = 1;
    c_over = 0;
    c_rank = 0;
    c_shown = 0xFF;
    return 0;
}

u8 __fastcall__ comp_new(u8 unused)
{
    c_stage = 0;
    c_results = 0;
    c_gres = 0;
    c_slam = 0;
    chl.aces = chl.winners = 0; chl.rally = chl.sets_lost = chl.won = 0;   /* (3.65) meilleurs moments (générique) */
    /* c_trophies : cumulé sur la session (et transmis par les codes) */
    return comp_build(unused);
}

/* ---------------------------------------------------------------------- */
/* Tableau à élimination directe : joueurs encore en lice au tour « upto »
 * de l'épreuve ev ; hr = nombre de tours gagnés par le joueur (index 0). */
#pragma bss-name(push, "WBSS")
static u8 ko_cur[16];
#pragma bss-name(pop)
static u8 o_reach(u8 k, u8 e);
static void ko_run(u8 ev, u8 hr, u8 upto)
{
    u8 m = c_n, r, i, a, b, w, t, j;
    for (i = 0; i < c_n; ++i) ko_cur[i] = i;
    if (ev) {
        /* saison : un tableau différent pour chaque tournoi */
        rs_seed(c_seed, (u8)(0x40 + ev));
        for (i = (u8)(c_n - 1); i > 1; --i) { j = (u8)(1 + rn() % i); t = ko_cur[i]; ko_cur[i] = ko_cur[j]; ko_cur[j] = t; }
    }
    for (r = 0; r < upto && m > 1; ++r) {
        for (i = 0; i < (u8)(m >> 1); ++i) {
            a = ko_cur[i * 2]; b = ko_cur[i * 2 + 1];
            if (a == HM || b == HM) w = (u8)((r < hr) == (a == HM) ? a : b);
            else if ((t = hum_of(a)) != 0xFF) w = (u8)(r < o_reach(t, ev) ? a : b);   /* (un autre joueur humain) */
            else if ((t = hum_of(b)) != 0xFF) w = (u8)(r < o_reach(t, ev) ? b : a);
            else w = sim_win(a, b, (u8)(c_type == CT_GRAND ? ev * 64 + r * 8 + i : ev * 16 + r * 4 + i)) ? a : b;
            ko_cur[i] = w;
        }
        m >>= 1;
    }
}
/* index du tour atteint par chaque inscrit dans l'épreuve ev (saison, Grand
   Martinot) : 0 perdu au premier tour .. nrounds vainqueur */
static u8 reach[16];
static void ko_reach(u8 ev, u8 hr)
{
    u8 r, i, k, nr = nrounds();
    for (i = 0; i < c_n; ++i) reach[i] = 0;
    for (r = 1; r <= nr; ++r) {
        ko_run(ev, hr, r);
        for (k = 0; k < (u8)(c_n >> r); ++k) reach[ko_cur[k]] = r;
    }
}

/* ---------------------------------------------------------------------- */
/* Poules et championnat : calendriers toutes rondes */
static const u8 g4[3][4] = { { 0, 1, 2, 3 }, { 0, 2, 1, 3 }, { 0, 3, 1, 2 } };
static u8 lg_pair(u8 d, u8 k, u8 *a, u8 *b)
{
    /* méthode du cercle à 6 : 0 fixe, 1..5 tournent */
    u8 arr[5], i;
    for (i = 0; i < 5; ++i) arr[i] = (u8)(1 + (i + d) % 5);
    if (k == 0) { *a = 0; *b = arr[0]; }
    else if (k == 1) { *a = arr[1]; *b = arr[4]; }
    else { *a = arr[2]; *b = arr[3]; }
    return 0;
}
static u8 wins[8];
/* résultat de a contre b ; joueur : bit du jour dans c_results */
#pragma static-locals(push, off)
static u8 rr_win(u8 a, u8 b, u8 day, u8 salt)
{
    if (a == HM) return (u8)((c_results >> day) & 1);
    if (b == HM) return (u8)(!((c_results >> day) & 1));
    { u8 k = hum_of(a); if (k != 0xFF) return (u8)((os_res[k] >> day) & 1);
      k = hum_of(b); if (k != 0xFF) return (u8)(!((os_res[k] >> day) & 1)); }
    return sim_win(a, b, salt);
}
#pragma static-locals(pop)
static void groups_wins(u8 days)
{
    u8 d, g, k, a, b, base;
    for (k = 0; k < 8; ++k) wins[k] = 0;
    for (d = 0; d < days; ++d)
        for (g = 0; g < 2; ++g) {
            base = (u8)(g * 4);
            for (k = 0; k < 2; ++k) {
                a = (u8)(base + g4[d][k * 2]); b = (u8)(base + g4[d][k * 2 + 1]);
                if (rr_win(a, b, d, (u8)(d * 8 + g * 2 + k))) ++wins[a]; else ++wins[b];
            }
        }
}
static void league_wins(u8 days)
{
    u8 d, k, a, b;
    for (k = 0; k < 8; ++k) wins[k] = 0;
    for (d = 0; d < days; ++d)
        for (k = 0; k < 3; ++k) {
            lg_pair(d, k, &a, &b);
            if (rr_win(a, b, d, (u8)(d * 8 + k))) ++wins[a]; else ++wins[b];
        }
}
/* confrontation directe dans le championnat : a a-t-il battu b ? */
static u8 lg_h2h(u8 a, u8 b)
{
    u8 d, k, x, y;
    for (d = 0; d < 5; ++d)
        for (k = 0; k < 3; ++k) {
            lg_pair(d, k, &x, &y);
            if (x == a && y == b) return rr_win(a, b, d, (u8)(d * 8 + k));
            if (x == b && y == a) return (u8)!rr_win(b, a, d, (u8)(d * 8 + k));
        }
    return 0;
}
/* classement : victoires (ou points), puis confrontation directe, puis niveau */
static u8 order[16];
static u16 pts[16];
static void rank_by(u8 from, u8 n, u8 use_pts)
{
    u8 i, j, k, a, better;
    for (i = 0; i < n; ++i) order[i] = (u8)(from + i);
    for (i = 1; i < n; ++i) {
        k = order[i];
        for (j = i; j > 0; --j) {
            a = order[j - 1];
            if (use_pts) better = (u8)(pts[k] > pts[a] || (pts[k] == pts[a] && c_rt[k] > c_rt[a]));
            else better = (u8)(wins[k] > wins[a] ||
                (wins[k] == wins[a] && (c_type == CT_LEAGUE ? lg_h2h(k, a) : c_rt[k] > c_rt[a])));
            if (!better) break;
            order[j] = a;
        }
        order[j] = k;
    }
}
static u8 group_rank_of_human(void)
{
    u8 i;
    groups_wins(3);
    rank_by((u8)(HM & 4), 4, 0);
    for (i = 0; i < 4; ++i) if (order[i] == HM) return i;
    return 3;
}
/* demi-finales des poules : A1-B2 et B1-A2 */
static u8 sf_a[2], sf_b[2];
static void groups_semis(void)
{
    u8 a1, a2, b1, b2;
    groups_wins(3);
    rank_by(0, 4, 0); a1 = order[0]; a2 = order[1];
    rank_by(4, 4, 0); b1 = order[0]; b2 = order[1];
    sf_a[0] = a1; sf_b[0] = b2;
    sf_a[1] = b1; sf_b[1] = a2;
}

/* points de saison selon le tour atteint (0 : perdu en quart .. 3 : vainqueur) ;
   Grand Martinot, comme les vrais tournois du Grand Chelem : 180 (huitième),
   360 (quart), 720 (demi), 1 200 (finale), 2 000 (vainqueur) ; en double
   (8 équipes), on commence aux quarts */
static const u8 season_pts[4] = { 45, 90, 150, 250 };
static const u16 grand_pts[5] = { 180, 360, 720, 1200, 2000 };
/* tours gagnés par le joueur au tournoi e */
/* (décalages par boucle : un décalage d'un nombre variable de bits ferait
   entrer une routine de cc65 dans la banque fixe, pleine) */
static u8 gres_w(void) { return (u8)(c_type == CT_GRAND ? 3 : 2); }   /* bits par tournoi */
static u8 gres_getv(u16 v, u8 e)
{
    u8 w = gres_w(), s = 0;
    while (e) { s += w; --e; }
    while (s) { v >>= 1; --s; }
    return (u8)(v & (w == 3 ? 7 : 3));
}
#define gres_get(e) gres_getv(c_gres, e)
static u8 human_reach(u8 e)
{
    if (c_type >= CT_GRAND) return gres_get(e);
    return (u8)((c_results >> (e * 2)) & 3);
}
static void season_points(u8 events)
{
    u8 e, i, hr, k;
    for (i = 0; i < c_n; ++i) pts[i] = 0;
    for (e = 0; e < events; ++e) {
        hr = human_reach(e);
        ko_reach(e, hr);
        reach[HM] = hr;
        for (k = 0; k < c_nh; ++k) if (k != c_me) reach[hum_e[k]] = o_reach(k, e);
        for (i = 0; i < c_n; ++i) {
            k = reach[i];
            if (c_type >= CT_GRAND) pts[i] += grand_pts[c_n == 16 ? k : k + 1];
            else pts[i] += season_pts[k > 3 ? 3 : k];
        }
    }
}
/* étape : tournoi (0..3) et tour dans ce tournoi */
/* (sans division : les routines de division de cc65 iraient dans la banque fixe) */
static u8 ev_of(void) { u8 s = c_stage, n = nrounds(), e = 0; while (s >= n) { s -= n; ++e; } return e; }
static u8 rd_of(void) { u8 s = c_stage, n = nrounds(); while (s >= n) s -= n; return s; }
/* les 8 tournois (et leurs images d'annonce) : ceux du Grand Martinot (dur,
   terre battue, gazon, dur), puis ceux que le Martinworld Tour ajoute pour
   jouer sur toutes les surfaces (glace, plage, moquette) ; (3.87) le London
   Rat Open, sur dur, au Ratodrome */
static const u8 ev_surf[8] = { 2, 0, 1, 2, 5, 4, 3, 2 };
static const char * const ev_name[8] = { "OPEN D'AUGUSTRALIE", "DEBOGARROS", "MARTINBLEDON", "US OPAUL",
                                         "MARGAUX-LES-NEIGES", "RIO DE BRUNEIRO", "DEBORCY MASTERS", "LONDON RAT OPEN" };
/* ordre du Martinworld Tour, comme un calendrier : Augustralie (janvier), la
   glace des Alpes (février), terre, gazon, la plage (l'été), US Opaul, puis
   la moquette de Bercy (l'automne, en salle) ; en décembre, la finale sous
   Londres, au Ratodrome (3.87) */
static const u8 world_ev[8] = { 0, 4, 1, 2, 5, 3, 6, 7 };
static u8 ev_img(u8 e) { return c_type == CT_WORLD ? world_ev[e & 7] : (u8)(e & 3); }

/* ---------------------------------------------------------------------- */
/* Podium d'une compétition gagnée : inscrits classés 1er (le joueur), 2e et
   3e. Tournoi : finaliste et demi-finaliste battu par le joueur ; poules :
   vainqueur de l'autre demi-finale et adversaire de la demi-finale du
   joueur ; championnat et saison : classement final. */
#pragma static-locals(push, off)
/* adversaire du joueur au tour upto (où qu'il soit dans le tableau) */
static u8 ko_opp(u8 ev, u8 hr, u8 upto)
{
    u8 s = 0;
    ko_run(ev, hr, upto);
    while (ko_cur[s] != HM && s < 15) ++s;
    return ko_cur[s ^ 1];
}
/* vainqueur de la demi-finale k des poules (l'autre joueur humain : son
   résultat ; il a gagné s'il est passé en finale) */
static u8 semi_w(u8 k)
{
    u8 a = sf_a[k], b = sf_b[k], h = hum_of(a);
    if (h != 0xFF) return os_st[h] > 3 ? a : b;
    h = hum_of(b);
    if (h != 0xFF) return os_st[h] > 3 ? b : a;
    return sim_win(a, b, 0x70) ? a : b;
}
/* tours gagnés par le joueur humain h (pas celui dont c'est le tour) dans l'épreuve e */
static u8 o_reach(u8 h, u8 e)
{
    u8 n = nrounds(), st = 0, k = e, os = os_st[h];
    if (c_type == CT_SEASON) n = 3;
    while (k) { st = (u8)(st + n); --k; }
    if (c_type < CT_SEASON || c_type == CT_CUSTOM) return os;          /* un seul tableau */
    if (os >= (u8)(st + n) || (os_ov[h] && os >= st)) {
        if (c_type == CT_SEASON) return (u8)((os_res[h] >> (e * 2)) & 3);
        return gres_getv(os_gr[h], e);
    }
    return os > st ? (u8)(os - st) : 0;
}
#pragma static-locals(pop)
u8 c_pod[3];
u16 __fastcall__ pod_fix(u16 u);
u8 __fastcall__ comp_podium(u8 unused)
{
    u8 nr, k;
    (void)unused;
    c_pod[0] = HM;
    switch (c_type) {
    case CT_GROUPS:
        groups_semis();
        k = (u8)(sf_a[0] == HM || sf_b[0] == HM ? 1 : 0);    /* l'autre demi-finale */
        c_pod[1] = semi_w(k);
        k ^= 1;                                               /* celle du joueur */
        c_pod[2] = sf_a[k] == HM ? sf_b[k] : sf_a[k];
        break;
    case CT_LEAGUE:
        league_wins(5); rank_by(0, 6, 0);
        c_pod[1] = order[1]; c_pod[2] = order[2];
        break;
    case CT_SEASON:
    case CT_GRAND:
    case CT_WORLD:
        season_points(nev()); rank_by(0, c_n, 1);
        c_pod[1] = order[1]; c_pod[2] = order[2];
        break;
    default:
        nr = nrounds();
        c_pod[1] = ko_opp(0, 3, (u8)(nr - 1));
        c_pod[2] = ko_opp(0, 3, (u8)(nr - 2));
        break;
    }
    /* (3.94b) un autre joueur humain que le joueur 1 a gagné : les
       cérémonies montrent l'inscrit 0 ; son personnage y passe (une fois :
       c_hc), le joueur 1 à sa place, et les places suivent */
    if (HM) far_call(9, (void *)pod_fix, 0);   /* (seanews.s) */
    return 0;
}

/* ---------------------------------------------------------------------- */
u8 __fastcall__ comp_opponent(u8 unused)
{
    u8 d, k, a, b;
    (void)unused;
    switch (c_type) {
    case CT_GROUPS:
        if (c_stage < 3) {
            d = c_stage;
            a = (u8)(HM & 4); b = (u8)(HM - a);
            for (k = 0; k < 4; ++k) if (g4[d][k] == b) return (u8)(a + g4[d][k ^ 1]);
            return 1;
        }
        groups_semis();
        if (c_stage == 3) return sf_a[0] == HM ? sf_b[0] : sf_a[1] == HM ? sf_b[1] : sf_b[1] == HM ? sf_a[1] : sf_a[0];
        /* finale : vainqueur de l'autre demi-finale */
        k = (u8)(sf_a[0] == HM || sf_b[0] == HM ? 1 : 0);
        return semi_w(k);
    case CT_LEAGUE:
        for (k = 0; k < 3; ++k) {
            lg_pair(c_stage, k, &a, &b);
            if (a == HM) return b;
            if (b == HM) return a;
        }
        return 1;
    case CT_SEASON:
    case CT_GRAND:
    case CT_WORLD:
        return ko_opp(ev_of(), nrounds(), rd_of());
    default:
        return ko_opp(0, 3, c_stage);
    }
}

u8 __fastcall__ comp_surface(u8 unused)
{
    (void)unused;
    if (c_type == CT_SEASON) return (u8)(c_stage / 3);
    if (c_type >= CT_GRAND) {
        /* format imposé, comme les tournois du Grand Chelem : 3 sets, et la
           finale en 5 sets */
        c_fmt = (u8)(rd_of() == nrounds() - 1 ? 2 : 1);
        c_env = ev_img(ev_of()) == 7 ? ENV_RAT : ENV_STADIUM;   /* (3.87) le London Rat Open au Ratodrome */
        return ev_surf[ev_img(ev_of())];
    }
    if (c_type == CT_CUSTOM && (c_opts & CO_VARIED)) return (u8)((c_surf + c_stage) & 3);
    return c_surf;
}

u8 __fastcall__ comp_level(u8 unused)
{
    s8 lv;
    if (c_type == CT_CUSTOM && (c_opts & CO_PROG)) lv = (s8)(c_stage + (c_n == 4 ? 1 : 0));
    else lv = (s8)(c_rt[comp_opponent(unused)] + c_lvl - 1);
    if (c_type == CT_GROUPS && c_stage >= 3) ++lv;
    if ((c_type == CT_SEASON || c_type >= CT_GRAND) && rd_of() == nrounds() - 1) ++lv;   /* finale */
    if (lv < 0) lv = 0;
    if (lv > (c_lvl >= 3 ? 3 : 2)) lv = (s8)(c_lvl >= 3 ? 3 : 2);   /* (3.16 : CHAMPION choisi, les meilleurs adversaires le sont aussi) */
    return (u8)lv;
}

static u8 record1(u8 won)
{
    u8 r, ev;
    switch (c_type) {
    case CT_GROUPS:
        if (c_stage < 3) {
            if (won) c_results |= (u8)(1 << c_stage);
            if (++c_stage == 3 && group_rank_of_human() > 1) { c_over = 1; c_rank = 5; }
        } else if (!won) { c_over = 1; c_rank = (u8)(c_stage == 3 ? 3 : 2); }
        else if (c_stage == 4) { c_over = 2; c_rank = 1; }
        else ++c_stage;
        break;
    case CT_LEAGUE:
        if (won) c_results |= (u8)(1 << c_stage);
        if (++c_stage == 5) {
            u8 i;
            league_wins(5);
            rank_by(0, 6, 0);
            for (i = 0; i < 6; ++i) if (order[i] == HM) c_rank = (u8)(i + 1);
            c_over = 2;
        }
        break;
    case CT_SEASON:
        ev = (u8)(c_stage / 3);
        r = (u8)(c_stage % 3);
        if (won) ++r;
        if (!won || r == 3) {
            c_results |= (u8)(r << (ev * 2));
            c_stage = (u8)((ev + 1) * 3);
            if (ev == 3) {
                u8 i;
                season_points(4);
                rank_by(0, 8, 1);
                for (i = 0; i < 8; ++i) if (order[i] == HM) c_rank = (u8)(i + 1);
                c_over = 2;
            }
        } else ++c_stage;
        break;
    case CT_GRAND:
    case CT_WORLD:
        ev = ev_of();
        r = rd_of();
        if (won) ++r;
        if (!won || r == nrounds()) {
            {
                u16 v = r; u8 k = ev, w = gres_w();
                while (k) { u8 j = w; while (j) { v <<= 1; --j; } --k; }
                c_gres |= v;
            }
            c_stage = (u8)((ev + 1) * nrounds());
            if (ev == nev() - 1) {
                u8 i;
                season_points(nev());
                rank_by(0, c_n, 1);
                for (i = 0; i < c_n; ++i) if (order[i] == HM) c_rank = (u8)(i + 1);
                c_slam = 1;               /* tous les tournois gagnés : Grand Chelem */
                for (i = 0; i < nev(); ++i) if (gres_get(i) != nrounds()) c_slam = 0;
                c_over = 2;
            }
        } else ++c_stage;
        break;
    default:
        if (!won) {
            /* rang : 2 finaliste, 3 demi-finaliste, 5 éliminé avant */
            r = (u8)(nrounds() - c_stage);
            c_over = 1;
            c_rank = (u8)(r == 1 ? 2 : r == 2 ? 3 : 5);
        }
        else if (++c_stage == nrounds()) { c_over = 2; c_rank = 1; }
        break;
    }
    if (c_over && c_rank == 1 && c_trophies < 15) ++c_trophies;
    return c_over;
}
/* résultat du match : pour le joueur dont c'est le tour ; s'il a
   joué contre l'autre joueur humain (à deux manettes), pour lui aussi ;
   puis le tour passe à celui qui est en retard (ou au seul encore en lice).
   Fin : quand les deux ont fini, le mieux classé est retenu (podium). */
#pragma static-locals(push, off)
u8 __fastcall__ comp_record(u8 won)
{
    u8 k = hum_of(comp_opponent(0)), me = c_me, best;
    u8 duo = (u8)(k != 0xFF && !os_ov[k] && os_st[k] == c_stage);
    record1(won);
    if (c_nh < 2) return c_over;
    if (duo) { comp_switch(k); record1((u8)!won); comp_switch(me); }
    /* le tour passe au moins avancé encore en lice (à égalité, au
       plus petit numéro) ; quand tous ont fini, le mieux classé est retenu
       (podium ; le plus petit numéro à égalité) */
    hum_save();
    best = 0xFF;
    for (k = 0; k < c_nh; ++k) if (!os_ov[k] && (best == 0xFF || os_st[k] < os_st[best])) best = k;
    if (best != 0xFF) { hum_load(best); return 0; }
    best = 0;
    for (k = 1; k < c_nh; ++k) if (os_rk[k] < os_rk[best]) best = k;
    hum_load(best);
    return c_over;
}
/* à deux en simple : à qui de jouer (écran de l'étape) */
u8 __fastcall__ comp_who(u8 y)
{
    char b[28];
    u8 i;
    const char *q = "À TOI, JOUEUR 1 (MANETTE 1)";
    if (c_nh < 2) return 0;
    for (i = 0; (b[i] = q[i]) != 0; ++i) ;
    b[14] = (char)('1' + c_me);
    b[25] = (char)((c_me & 1) ? '2' : '1');   /* (joueurs 1 et 3 : manette 1 ; 2 et 4 : manette 2) */
    txt_at(3, y, b);
    return 0;
}
/* pour screens.c : le joueur dont c'est le tour ; commandes du match */
u8 __fastcall__ comp_me(u8 unused) { (void)unused; return HM; }
u8 __fastcall__ comp_ctrl(u8 o)
{
    if (c_nh < 2) return 0;
    cfg.chr[0] = c_pl[HM];
    cfg.ctrl[0] = (c_me & 1) ? CTRL_PAD2 : CTRL_PAD1;
    if (hum_of(o) != 0xFF) cfg.ctrl[1] = (c_me & 1) ? CTRL_PAD1 : CTRL_PAD2;   /* deux joueurs humains : deux manettes */
    return 0;
}
#pragma static-locals(pop)

static char ctl[20];                    /* (tampon des lignes du tableau, comp_draw_table) */
#define nb (ctl + 13)                   /* (3.90 : noms de 6 lettres, au bout du tampon des lignes : RAM pleine) */
/* nombre sur 5 chiffres (jusqu'à 65 535 ; le Martinworld Tour va jusqu'à
   14 000 points), sans zéros de tête */
static void num5(char *o, u16 v)
{
    u8 k, d, lead = 1;
    static const u16 p10[5] = { 10000, 1000, 100, 10, 1 };
    for (k = 0; k < 5; ++k) {
        d = 0;
        while (v >= p10[k]) { v -= p10[k]; ++d; }
        if (d || k == 4) lead = 0;
        o[k] = (char)(lead ? ' ' : '0' + d);
    }
    o[5] = 0;
}
#pragma static-locals(push, off)
#pragma bss-name(push, "ZEROPAGE")
static u8 ent_w;                    /* largeur maximale des noms (0 : entière) */
#pragma bss-name(pop)
#pragma zpsym("ent_w")
static void ent_at(u8 i, u8 x, u8 y)
{
    team_label(c_pl[i], c_pl2[i], nb);
    if (ent_w) nb[ent_w] = 0;           /* (tableau à 16, noms de 5 lettres) */
    { u8 k; txt_off = 0; for (k = 0; k < c_nh; ++k) if (hum_e[k] == i) txt_off = 0x40; }   /* les joueurs : surlignés (or) */
    txt_at(x, y, nb);
    txt_off = 0;
}
#pragma static-locals(pop)
/* en-tête de tableau, en or */
static void head_at(u8 x, u8 y, const char *s) { txt_off = 0x40; txt_at(x, y, s); txt_off = 0; }

static const char * const ko_round_name[4] = { "FINALE", "DEMI-FINALE", "QUART DE FINALE", "HUITIÈME DE FINALE" };
static void copy_txt(char *d, const char *s) { while (*s) *d++ = *s++; *d = 0; }

u16 __fastcall__ sea_stage_f(u16 op);   /* (4.00, seastage.c, banque 24) */
extern u8 pk_cev;
u8 __fastcall__ comp_stage_name(u8 unused)
{
    char *l1 = comp_l1, *l2 = comp_l2;
    u8 left;
    (void)unused;
    l2[0] = 0;
    switch (c_type) {
    case CT_GROUPS:
        if (c_stage < 3) { copy_txt(l1, "POULE A - JOURNÉE"); l1[6] = (char)('A' + (HM >> 2)); l1[17] = ' '; l1[18] = (char)('1' + c_stage); l1[19] = '/'; l1[20] = '3'; l1[21] = 0; }
        else copy_txt(l1, c_stage == 3 ? "DEMI-FINALE" : "FINALE");
        break;
    case CT_LEAGUE:
        copy_txt(l1, "JOURNÉE  /5");
        l1[8] = (char)('1' + c_stage);
        break;
    case CT_GRAND:
    case CT_WORLD:
        copy_txt(l1, ev_name[ev_img(ev_of())]);
        copy_txt(l2, ko_round_name[nrounds() - 1 - rd_of()]);
        break;
    default:
        left = (u8)(nrounds() - c_stage);   /* (4.00 : & 3, le type SAISON des séquences et des tests lisait hors du tableau et plantait) */
        copy_txt(l1, ko_round_name[(u8)(left - 1) & 3]);
        break;
    }
    if (opt_val[25]) far_call(24, (void *)sea_stage_f, 1);   /* (4.00) saison mondiale : le tournoi de l'étape, puis le tour (le type SAISON, retiré en 3.94, n'a plus de nom d'étape) */
    return 0;
}

/* tableau à élimination (aéré et centré ; aussi le tournoi en cours de la saison, du Grand Martinot et du
   Martinworld, 16 inscrits) : les inscrits à gauche ; chaque match relie
   deux noms par un trait doré jusqu'au milieu de la paire, où s'écrit le
   vainqueur (tours joués jusqu'à cur) ; tous les tours sont tracés, jusqu'à
   la colonne du vainqueur. rw[] : rangée de chaque nom du tour en cours ;
   colonnes de 7 (noms de 6), de 6 à 16 inscrits (noms de 5) ; ev, hr :
   épreuve et tours gagnés par le joueur (ko_run) */
#define rw reach          /* rangées des noms du tableau à élimination (reach : inutilisé ici) */
#pragma static-locals(push, off)
static void ko_draw(u8 y, u8 ev, u8 hr, u8 cur)
{
    u8 sp = (u8)(c_n > 8 ? 1 : 2), nr = 0, x0, y0, h, st, i, a, b, n;
    for (n = c_n; n > 1; n >>= 1) ++nr;
    st = (u8)(nr * 7 + 5 <= 32 ? 7 : 6);
    ent_w = (u8)(st - 1);
    x0 = (u8)((32 - (nr * st + 5)) >> 1);
    h = (u8)((c_n - 1) * sp + 1);
    y0 = (u8)(h > 15 ? y - 2 : h == 15 ? y - 1 : y + ((15 - h) >> 1));
    for (i = 0; i < c_n; ++i) rw[i] = (u8)(i * sp);
    n = c_n;
    for (b = 0; ; ++b, n >>= 1) {                 /* tour b : n inscrits */
        ko_run(ev, hr, b);
        a = (u8)(x0 + b * st);                    /* colonne des noms du tour */
        for (i = 0; i < n; ++i) {
            /* le nom (tour joué), puis un trait jusqu'au crochet ; tour
               à jouer : la place, en trait */
            h = 0;                        /* (h : longueur du nom ; RAM pleine) */
            if (b <= cur) { ent_at(ko_cur[i], a, (u8)(y0 + rw[i])); while (nb[h]) ++h; }
            vram_adr(NTADR(a + h, y0 + rw[i]));
            for (; h < (u8)(n == 1 ? 5 : st - 1); ++h) vram_put(0xA8);
        }
        if (n == 1) break;
        for (i = 0; i < n; i += 2) {
            u8 r0 = rw[i], r1 = rw[i + 1], m = (u8)((r0 + r1 + 1) >> 1), r;
            for (r = r0; r <= r1; ++r) {
                vram_adr(NTADR(a + st - 1, y0 + r));
                vram_put(r == r0 ? 0xA9 : r == r1 ? (r == m ? 0xAB : 0xAC) : r == m ? 0xAD : 0xAA);
            }
            rw[i >> 1] = m;
        }
    }
    ent_w = 0;
}
#pragma static-locals(pop)
/* page 3 de la saison, du Grand Martinot et du Martinworld : le
   tableau du tournoi en cours */
u8 __fastcall__ comp_draw_ko(u8 y)
{
    ko_draw(y, ev_of(), rd_of(), rd_of());
    return 0;
}
/* page de l'écran de la compétition à l'ouverture d'un tournoi : le
   tableau (2 : celui du tournoi en cours, saison et Grand Martinot) */
u8 __fastcall__ comp_open_pg(u8 unused)
{
    (void)unused;
    if (c_type == CT_SEASON || c_type >= CT_GRAND) return (u8)(rd_of() == 0 ? 2 : 0);
    return (u8)(c_stage == 0);
}

/* tableau ou classement à partir de la ligne y (rendu coupé) */
#define line ctl
u8 __fastcall__ comp_draw_table(u8 y)
{
    u8 i, a, b, n;
    switch (c_type) {
    case CT_GROUPS:
        if (c_stage < 3) {
            groups_wins(c_stage);
            head_at(3, y, "POULE A      POULE B");
            for (i = 0; i < 4; ++i) {
                ent_at(i, 3, (u8)(y + 1 + i));
                num2(line, wins[i]); line[2] = 'V'; line[3] = 0; txt_at(10, (u8)(y + 1 + i), line);
                ent_at((u8)(i + 4), 16, (u8)(y + 1 + i));
                num2(line, wins[i + 4]); txt_at(23, (u8)(y + 1 + i), line);
            }
        } else {
            groups_semis();
            head_at(3, y, "DEMI-FINALES");
            for (i = 0; i < 2; ++i) {
                ent_at(sf_a[i], 3, (u8)(y + 1 + i));
                txt_at(10, (u8)(y + 1 + i), "-");
                ent_at(sf_b[i], 12, (u8)(y + 1 + i));
            }
        }
        break;
    case CT_LEAGUE:
        league_wins(c_stage);
        rank_by(0, 6, 0);
        head_at(3, y, "CLASSEMENT   VICTOIRES");
        for (i = 0; i < 6; ++i) {
            line[0] = (char)('1' + i); line[1] = '.'; line[2] = 0;
            txt_at(3, (u8)(y + 1 + i), line);
            ent_at(order[i], 6, (u8)(y + 1 + i));
            num2(line, wins[order[i]]); line[2] = 0;
            txt_at(17, (u8)(y + 1 + i), line);
        }
        break;
    case CT_SEASON:
    case CT_GRAND:
    case CT_WORLD:
        /* classement aux points ; au Grand Martinot (16 inscrits), les 7
           premiers puis le joueur s'il est plus loin */
        a = ev_of(); if (a > nev()) a = nev();
        season_points(a);
        rank_by(0, c_n, 1);
        head_at(3, y, "CLASSEMENT   POINTS");
        for (i = 0; i < 8; ++i) {
            b = i;
            if (i == 7 && c_n == 16) for (n = 7; n < 16; ++n) if (order[n] == HM) b = n;
            num2(line, (u8)(b + 1)); line[2] = '.'; line[3] = 0;
            txt_at(2, (u8)(y + 1 + i), line);
            ent_at(order[b], 6, (u8)(y + 1 + i));
            num5(line, pts[order[b]]);
            txt_at(15, (u8)(y + 1 + i), line);
        }
        break;
    default:
        ko_draw(y, 0, 3, c_stage);
        break;
    }
    return 0;
}
#undef line

u8 __fastcall__ comp_who(u8 y);
/* parcours : les tours du tournoi en cours, celui à jouer surligné (rien
   en poules ni en championnat) */
u8 __fastcall__ comp_path(u8 y)
{
    static const char * const rn[4] = { "FINALE", "DEMI", "QUART", "8E" };
    u8 n, r, i, x = 3, k;
    const char *t;
    comp_who(c_n > 8 ? 4 : comp_l2[0] ? 23 : 6);   /* (16 inscrits : le tableau descend jusqu'à la rangée 23) */      /* à plusieurs en simple : à qui de jouer (sous le titre, si la rangée est libre) */
    switch (c_type) {
    case CT_GROUPS: case CT_LEAGUE: return 0;
    case CT_SEASON: n = 3; r = (u8)(c_stage % 3); break;
    case CT_GRAND: case CT_WORLD: n = nrounds(); r = rd_of(); break;
    default: n = nrounds(); r = c_stage; break;
    }
    if (n > 4) return 0;
    for (i = 0; i < n; ++i) {
        t = rn[n - 1 - i];
        txt_off = (u8)(i == r ? 0x40 : 0);
        txt_at(x, y, t);
        txt_off = 0;
        for (k = 0; t[k]; ++k) ;
        x = (u8)(x + k);
        if (i + 1 < n) { txt_at((u8)(x + 1), y, ">"); x = (u8)(x + 3); }
    }
    return 0;
}

/* nom de chaque compétition (menu, écrans, palmarès), copié dans comp_l2 */
static const char * const comp_name[NCT] = { "TOURNOI", "POULES", "CHAMPIONNAT", "SAISON", "PERSONNALISÉ", "GRAND RATINOT", "MW RAT TOUR" };
u16 __fastcall__ sea_txt_f(u16 unused);   /* (3.94, seamenu.c, banque 9) */
u8 __fastcall__ comp_cname(u8 t)
{
    if (t & 0x80) { far_call(9, (void *)sea_txt_f, 0); return 0; }   /* (3.94) saison mondiale : l'étape (« MAI : CHELEM ») */
    if (t & 0x40) { far_call(24, (void *)sea_stage_f, 2); return 0; }   /* (4.00) titre des pages : la catégorie (« CHELEM ») */
    copy_txt(comp_l2, comp_name[t < NCT ? t : 0]);   /* (tampon de l'étape : lu aussitôt ; 3.87 : par copy_txt, place de la banque 5) */
    return 0;
}

/* Explication de chaque compétition, montrée en bas du menu quand le
   curseur est sur la ligne COMPETITION : 4 lignes de 28 signes au plus */
static const char * const comp_help[NCT * 4 + 4] = {
    /* tournoi */      "8 JOUEURS EN ÉLIMINATION", "DIRECTE : QUART, DEMI, PUIS", "FINALE. UNE DÉFAITE ET", "C'EST FINI.",
    /* poules */       "2 POULES DE 4 : 3 MATCHS.", "LES 2 PREMIERS DE CHAQUE", "POULE EN DEMI-FINALES", "CROISÉES, PUIS LA FINALE.",
    /* championnat */  "6 JOUEURS, CHACUN CONTRE", "TOUS (5 JOURNÉES).", "LE PLUS DE VICTOIRES GAGNE,", "ÉGALITÉ : MATCH ENTRE EUX.",
    /* saison */       "4 TOURNOIS DE 8 : TERRE,", "GAZON, DUR, MOQUETTE. UNE", "DÉFAITE ARRÊTE LE TOURNOI.", "POINTS PAR TOUR, CLASSEMENT.",
    /* personnalisé */ "VOTRE TOURNOI : 4 OU 8", "JOUEURS, ADVERSAIRES DE", "NIVEAU FIXE OU PROGRESSIF,", "SURFACE FIXE OU VARIÉE.",
    /* Grand Martinot */ "4 TOURNOIS DE 16 JOUEURS :", "AUGUSTRALIE, DEBOGARROS,", "MARTINBLEDON, US OPAUL.", "POINTS. 4 TITRES : CHELEM !",
    /* Martinworld Tour */ "8 TOURNOIS DE 8 : DUR, GLACE,", "TERRE, GAZON, PLAGE, DUR,", "MOQUETTE, RATODROME (DUR).", "POINTS. 8 TITRES : CHELEM !",
    /* aide des touches du menu (k = NCT x 4 + 2 et 3) */ "", "", "HAUT/BAS : LIGNE <> : VALEUR", "START : JOUER   B : RETOUR",
};
/* Grand Martinot : tournoi à annoncer (premier tour, pas encore annoncé à
   cette étape), sinon $FF */
u8 __fastcall__ comp_gm_intro(u8 unused)
{
    (void)unused;
    if (opt_val[25]) { if (c_stage || c_shown == 0 || pk_cev > 7) return 0xFF; c_shown = 0; return pk_cev; }   /* (4.00) saison mondiale : l'image du tournoi de l'étape, au premier tour */
    if (c_type < CT_GRAND || rd_of() != 0 || c_shown == c_stage) return 0xFF;
    c_shown = c_stage;
    return ev_img(ev_of());       /* image (0 à 7) ; gmintro.c retrouve le rang du tournoi */
}

u8 __fastcall__ comp_desc(u8 k)
{
    char *d = comp_l1;
    u8 i;
    if (opt_val[25] && k < NCT * 4) { far_call(24, (void *)sea_stage_f, 3 + (k & 3)); return 0; }   /* (4.00) saison mondiale : l'étape */
    copy_txt(d, comp_help[k]);
    for (i = 0; d[i]; ++i) ;
    while (i < 28) d[i++] = ' ';
    d[28] = 0;
    return 0;
}

/* Codes de reprise : password.c est dans cette banque (banque 5) pour
   libérer la banque fixe. Appels depuis les écrans par far_call, avec le
   texte et les données désignés par pw_s et pw_p. */
char *pw_s;
void *pw_p;
u8 __fastcall__ pw_enc_far(u8 unused) { pw_encode(pw_s, (const PwData *)pw_p); return unused; }
u8 __fastcall__ pw_dec_far(u8 unused) { (void)unused; return pw_decode(pw_s, (PwData *)pw_p); }

/* (3.87) comp_lost : dans complost.c (banque 15), place de la banque 5 */
