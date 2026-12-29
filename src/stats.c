/* Royal Martinot — palmarès (CDC 12.1-12.2) dans la RAM de cartouche ($7800). */
#include "stats.h"
#include "rules.h"
#include "comp.h"
#include "audio.h"

extern u8 inc_off;   /* (3.40, ump.c) */
extern u8 shk_off;   /* (3.71, shake.c) */
extern u8 cam_on, plc_on;    /* (3.47, cer.c) */
#pragma static-locals(on)
#pragma bss-name(push, "SAVEHL")
CompHL chl;
#pragma bss-name(pop)
#pragma bss-name(push, "SAVEDATA")
SaveData sv;
SaveOpts so;
SaveCanon sx;
/* vue (option VUE), bloc à part : les réglages déjà mémorisés restent valables */
u8 sw_view[3];          /* 'V', valeur, contrôle */
/* meilleur rang du Grand Martinot et du Martinworld Tour (types 5 et 6), bloc à
   part : SaveData n'a de place que pour les types 0 à 4 */
u8 sw_best[4];          /* 'B', type 5, type 6, contrôle */
/* record du service le plus rapide, bloc à part : 'S', km/h - 80, personnage, contrôle */
u8 sw_spd[4];
/* face-à-face : 'H', puis pour chaque personnage adverse vos victoires
   (4 bits hauts) et défaites (4 bits bas) contre lui, en simple, contrôle */
u8 sw_h2h[NCHARS + 2];
/* carrière : 'C', points (2 octets), compétitions, titres, meilleur
   classement, derniers points gagnés (2 octets), option CARRIERE, -, -, contrôle */
u8 sw_car[12];
#pragma bss-name(pop)
/* (3.38) album des trophées, bloc à part en fin de zone sauvegardée
   (SAVETAIL) : 'A', nombre, 10 titres (les plus récents en tête) de 3
   octets : type | surface << 4, numéro de la compétition, adversaire en
   finale ou dauphin (personnage, 255 : aucun), contrôle */
#pragma bss-name(push, "SAVETAIL")
u8 sw_alb[33];
u8 ump_side, ump_pend;  /* (3.47) CAMERA FIXE : arbitre à droite, changement en attente (gamefix.c, cer.c ; sauvegarde du match) ; après l'album : les blocs sauvegardés gardent leurs adresses */
#pragma bss-name(pop)
/* (3.47) records détaillés, bloc à part après tous les autres (SAVEREC) :
   'R', puis plus long échange, plus d'aces en un match, plus longue série
   de points gagnés, chacun : valeur, adversaire (personnage, 255 : inconnu),
   lieu ; contrôle. Créé depuis les anciens records (sans adversaire ni lieu). */
#pragma bss-name(push, "SAVEREC")
u8 sw_rec[12];   /* (3.47) [10] : record de l'exercice PLACEMENT ; [11] : contrôle */
#pragma bss-name(pop)
extern u8 st_brun;
u8 sp_new;              /* 1 : record battu au dernier match (écran des résultats) */
extern u8 st_vmax[2], st_vmaxp[2];

static u8 sx_sum(void)
{
    return (u8)(0x3C ^ (u8)sx.ok ^ (u8)(sx.ok >> 8) ^ (u8)(sx.tried << 1) ^ (u8)(sx.tried >> 8)
                ^ (u8)(sx.pok << 2) ^ (u8)(sx.pok >> 8) ^ (u8)(sx.ptry << 3) ^ (u8)(sx.ptry >> 8));
}

void sx_check(void)
{
    if (sx.sig[0] != 'P' || sx.sig[1] != 'D' || sx.sum != sx_sum()) {
        sx.sig[0] = 'P'; sx.sig[1] = 'D'; sx.ok = sx.tried = sx.pok = sx.ptry = 0; sx.sum = sx_sum();
    }
}

static u8 sb_sum(void) { return (u8)(0xA5 ^ sw_best[1] ^ (u8)(sw_best[2] << 1)); }
static u8 sp_sum(void) { return (u8)(0x5C ^ sw_spd[1] ^ (u8)(sw_spd[2] << 3)); }
static void sp_check(void)
{
    if (sw_spd[0] != 'S' || sw_spd[3] != sp_sum()) { sw_spd[0] = 'S'; sw_spd[1] = sw_spd[2] = 0; sw_spd[3] = sp_sum(); }
}
static u8 blk_sum(const u8 *b, u8 n) { u8 s = 0x3B; while (n--) s = (u8)(((s << 1) | (s >> 7)) ^ *b++); return s; }
static void hc_check(void)
{
    u8 i;
    if (sw_h2h[0] != 'H' || sw_h2h[NCHARS + 1] != blk_sum(sw_h2h, NCHARS + 1)) {
        sw_h2h[0] = 'H'; for (i = 1; i <= NCHARS; ++i) sw_h2h[i] = 0; sw_h2h[NCHARS + 1] = blk_sum(sw_h2h, NCHARS + 1);
    }
    if (sw_car[0] != 'C' || sw_car[11] != blk_sum(sw_car, 11)) {
        for (i = 1; i < 11; ++i) sw_car[i] = 0;
        sw_car[0] = 'C'; sw_car[11] = blk_sum(sw_car, 11);
    }
}
static void car_commit(void) { sw_car[11] = blk_sum(sw_car, 11); }
/* (3.16) défis réussis (palmarès, page DEFIS) : sw_car[9] et sw_car[10],
   les deux octets libres du bloc de la carrière (sauvegardé, contrôlé ;
   remis à zéro avec tout le palmarès), un bit par défi */
u16 __fastcall__ defi_bits_f(u16 d);   /* (3.62) defis2.c */
u16 __fastcall__ suc_match_f(u16 unused);   /* (3.95) succes.s, banque 10 */
extern u8 sa[], bp[];
u16 __fastcall__ bp_or(u16 sp_new);          /* (3.96) best.s, banque 16 */
u16 __fastcall__ best_f(u16 rank_chr);
u16 __fastcall__ d3_eval(u16 after);       /* (3.97) best.s, banque 16 */
extern u8 d3;
/* (3.62) sp_new bit 1 : un défi de plus réussi (écran des résultats, train.c) */
#pragma static-locals(push, off)
static void __fastcall__ defi(u16 m)
{
    hc_check();
    if ((u8)(((u8)m & ~sw_car[9]) | ((u8)(m >> 8) & ~sw_car[10]))) sp_new |= 10;   /* (3.96 : 8, défis 1 à 16 : NOUVEAU en page 3, best.s) */   /* (tout le test en octet : cc65 y mêlait l'octet haut d'une promotion en entier) */
    sw_car[9] |= (u8)m; sw_car[10] |= (u8)(m >> 8); car_commit();
}
#pragma static-locals(pop)
#pragma static-locals(push, off)      /* (3.47 : RAM de cartouche de travail pleine) */
static void rc_check(void)
{
    u8 i;
    if (sw_rec[0] != 'R' || sw_rec[11] != blk_sum(sw_rec, 11)) {
        sw_rec[0] = 'R';
        for (i = 1; i < 10; ++i) sw_rec[i] = 255;
        sw_rec[10] = 0;
        sw_rec[1] = sv.best_rally;
        sw_rec[4] = sv.best_aces;
        sw_rec[7] = 0;
        sw_rec[11] = blk_sum(sw_rec, 11);
    }
}
static void __fastcall__ rc_put(u8 k, u8 v)   /* (3.47) record k battu : valeur, adversaire, lieu */
{
    k = (u8)(1 + k * 3);
    if (v > sw_rec[k]) { sw_rec[k] = v; sw_rec[k + 1] = cfg.chr[1]; sw_rec[k + 2] = cfg.env; }
}
#pragma static-locals(pop)
static void rc_update(void)
{
    rc_check();
    rc_put(0, st_longest); rc_put(1, st_aces[0]); rc_put(2, st_brun);
    sw_rec[11] = blk_sum(sw_rec, 11);
}
static void sb_check(void)
{
    if (sw_best[0] != 'B' || sw_best[3] != sb_sum()) { sw_best[0] = 'B'; sw_best[1] = sw_best[2] = 0; sw_best[3] = sb_sum(); }
}

static u8 so_sum(void)
{
    u8 i, s = 0x5A;
    for (i = 0; i < NOPT_SAVE; ++i) s = (u8)(((s << 1) | (s >> 7)) ^ so.opt[i]);
    return s;
}

void car_comp_end(void);
u8 __fastcall__ so_save(u8 unused)
{
    u8 i;
    hc_check(); sw_car[8] = (u8)((sw_car[8] & 0xFE) | opt_val[NOPT_SAVE + 1]);   /* (3.94 : bits 1-7, étape et année de la saison mondiale) */ car_commit();   /* option CARRIERE */
    for (i = 0; i < NOPT_SAVE; ++i) so.opt[i] = opt_val[i];
    so.sig[0] = 'P'; so.sig[1] = 'O';
    sw_view[0] = 'V'; sw_view[1] = (u8)(opt_val[NOPT_SAVE] | (opt_val[NOPT_SAVE + 2] ? 0 : 2) | (inc_off ? 4 : 0) | (cam_on ? 8 : 0) | (plc_on ? 16 : 0) | (shk_off ? 32 : 0) | (sw_view[1] & 64)); sw_view[2] = (u8)(0x5A ^ sw_view[1]);   /* (3.05 : bit 1, marque refusée ; les anciennes sauvegardes la gardent) */
    so.sum = so_sum();
    return unused;
}

u8 __fastcall__ so_load(u8 unused)
{
    u8 i;
    (void)unused;
    inc_off = 0;   /* (3.40 : sans réglage gardé, les incidents sont permis) */
    cam_on = plc_on = shk_off = 0;
    if (so.sig[0] != 'P' || so.sig[1] != 'O' || so.sum != so_sum()) return 0;
    for (i = 0; i < NOPT_SAVE; ++i) opt_val[i] = so.opt[i];
    if (sw_view[0] == 'V' && sw_view[1] < 128 && sw_view[2] == (u8)(0x5A ^ sw_view[1])) { opt_val[NOPT_SAVE] = (u8)(sw_view[1] & 1); opt_val[NOPT_SAVE + 2] = (u8)!(sw_view[1] & 2); inc_off = (u8)((sw_view[1] >> 2) & 1); cam_on = (u8)((sw_view[1] >> 3) & 1); plc_on = (u8)((sw_view[1] >> 4) & 1); shk_off = (u8)((sw_view[1] >> 5) & 1); }   /* (4.00 : bit 6, ENCHAÎNEMENT RAPIDE, lu sur place : blink.s, pick.c) */   /* (3.40 : bit 2, incidents refusés ; 3.47 : bit 3, côté fixe ; 3.71 : bit 5, tremblement refusé) */
    hc_check(); opt_val[NOPT_SAVE + 1] = (u8)(sw_car[8] & 1);
    return 1;
}

static u8 compute_sum(void)
{
    const u8 *p = (const u8 *)&sv;
    u8 s = 0x6B;
    u16 i;
    for (i = 0; i < sizeof(SaveData) - 1; ++i) s = (u8)(((s << 1) | (s >> 7)) ^ p[i]);
    return s;
}

static void commit(void) { sv.sum = compute_sum(); }

#pragma static-locals(push, off)   /* (3.38 : la RAM de cartouche de travail est pleine) */
static u8 alb_sum(void)
{
    u8 s = 0x5A, i;
    for (i = 0; i < 32; ++i) s = (u8)((s << 1 | s >> 7) ^ sw_alb[i]);
    return s;
}
void alb_check(void)
{
    if (sw_alb[0] != 'A' || sw_alb[1] > 10 || sw_alb[32] != alb_sum()) { sw_alb[0] = 'A'; sw_alb[1] = 0; sw_alb[32] = alb_sum(); }
}
static void alb_add(u8 type, u8 surf)
{
    u8 i, o, c = 255;
    alb_check();
    COMP(comp_podium, 0);
    o = c_pod[1];
    if (o < 16) c = c_pl[o];
    for (i = 31; i >= 5; --i) sw_alb[i] = sw_alb[i - 3];
    sw_alb[2] = (u8)(type | (surf << 4)); sw_alb[3] = sv.comps; sw_alb[4] = c;
    if (sw_alb[1] < 10) ++sw_alb[1];
    sw_alb[32] = alb_sum();
}
#pragma static-locals(pop)

u8 __fastcall__ sv_clear(u8 unused)
{
    u8 *p = (u8 *)&sv;
    u16 i;
    for (i = 0; i < sizeof(SaveData); ++i) p[i] = 0;
    sv.sig[0] = 'P'; sv.sig[1] = 'X'; sv.sig[2] = 'O'; sv.sig[3] = '1';
    commit();
    sx.sig[0] = 0; sx_check();             /* services canon remis à zéro */
    sw_best[0] = 0; sb_check();
    sw_spd[0] = 0; sp_check();
    sw_h2h[0] = sw_car[0] = 0; hc_check();
    sw_alb[0] = 0; alb_check();
    sw_rec[0] = 0; rc_check();             /* (3.47) (après sv : records à zéro) */
    sa[0] = bp[0] = d3 = 0;                     /* (3.95) défis 17-24, personnages (succes.s : refait au prochain usage) ; (3.96) meilleurs résultats (best.s) */
    return unused;
}

u8 __fastcall__ sv_check(u8 unused)
{
    if (sv.sig[0] != 'P' || sv.sig[1] != 'X' || sv.sig[2] != 'O' || sv.sig[3] != '1' || sv.sum != compute_sum())
        sv_clear(unused);
    sx_check();
    sb_check();
    sp_check();
    hc_check();
    rc_check();
    return 0;
}

static void add16(u16 *v, u8 n) { *v = (u16)(*v + n < *v ? 0xFFFF : *v + n); }

u8 __fastcall__ sv_after_match(u8 unused)
{
    u8 d = cfg.doubles;
    sp_new = 0;
    /* seules les parties où l'équipe 1 est jouée par un humain comptent */
    if (cfg.demo || cfg.ctrl[0] == CTRL_CPU || cfg.mode != GM_MATCH) return 0;
    sv_check(unused);
    add16(&sv.played[d], 1);
    if (sc_winner == 0) add16(&sv.won[d], 1);
    add16(&sv.pts_w, st_points[0]);
    add16(&sv.pts_l, st_points[1]);
    add16(&sv.aces, st_aces[0]);
    if (c_active) {                     /* (3.65) meilleurs moments de la compétition */
        add16(&chl.aces, st_aces[0]); add16(&chl.winners, st_winners[0]);
        if (st_longest > chl.rally) chl.rally = st_longest;
        chl.sets_lost += sc_sets[1]; if (sc_winner == 0) ++chl.won;
    }
    add16(&sv.dfaults, st_dfaults[0]);
    add16(&sv.winners, st_winners[0]);
    add16(&sv.errors, st_errors[0]);
    add16(&sv.fs_in, st_first_in[0]);
    add16(&sv.fs_tot, st_first_tot[0]);
    if (st_longest > sv.best_rally) sv.best_rally = st_longest;
    if (st_aces[0] > sv.best_aces) sv.best_aces = st_aces[0];
    commit();
    if (!d && cfg.ctrl[1] == CTRL_CPU) {   /* face-à-face (simple, contre l'ordinateur) */
        u8 *h = &sw_h2h[1 + cfg.chr[1]];
        if (sc_winner == 0) { if (*h < 0xF0) *h += 0x10; }
        else if ((*h & 15) < 15) ++*h;
        sw_h2h[NCHARS + 1] = blk_sum(sw_h2h, NCHARS + 1);
    }
    /* défis : battre l'ordinateur (EXPERT, CHAMPION, sans double faute, en
       double, en 5 sets) ; 3 aces, échange de 25 frappes, service canon,
       5 coups parfaits dans un match */
    defi(far_call(BANK_CHALJ, (void *)defi_bits_f, d));   /* (3.62) défis réussis par ce match (defis2.c) */
    if (far_call(10, (void *)suc_match_f, 0)) sp_new |= 6;   /* (3.95) défis 17 à 24, matchs par personnage (succes.s) ; (3.96) 4 : NOUVEAU en page 10 */
    far_call(16, (void *)d3_eval, 1);    /* (3.97) défis 25 à 32 (sp_new |= 2 : best.s) */
    if (bp[23] & 0x80) { bp[23] &= 0x7F; sp_new |= 2; }   /* (4.01) succès « entre les jambes » gagné pendant le match (twsuc.s) */
    if (sp_new & 2) music_play(MUS_GLORY);  /* (3.95) fanfare : un défi de plus réussi */
    rc_update();                           /* (3.47) records détaillés */
    if (st_vmax[0] > sw_spd[1]) {          /* service le plus rapide (joueur humain de l'équipe 1) */
        sw_spd[1] = st_vmax[0]; sw_spd[2] = cfg.chr[st_vmaxp[0]]; sw_spd[3] = sp_sum(); sp_new |= 1;
    }
    sx_check();
    add16(&sx.ok, st_canon[0]);
    add16(&sx.tried, st_ctry[0]);
    add16(&sx.pok, st_perf[0]);
    add16(&sx.ptry, st_ptry[0]);
    sx.sum = sx_sum();
    far_call(16, (void *)bp_or, sp_new);   /* (3.96) NOUVEAU au palmarès (best.s) */
    return 0;
}

u8 __fastcall__ sv_after_train(u8 unused)
{
    sv_check(unused);
    if (cfg.ex == EX_PLACE) { rc_check(); if (tr_score > sw_rec[10]) { sw_rec[10] = tr_score; sw_rec[11] = blk_sum(sw_rec, 11); } }   /* (3.47) */
    else if (tr_score > sv.best_train[cfg.ex]) sv.best_train[cfg.ex] = tr_score;
    commit();
    return 0;
}

u8 __fastcall__ sv_comp_end(u8 unused)
{
    u8 i, type = c_type, rank = c_rank, chr = c_pl[0], surf = c_surf;
    sv_check(unused);
    if (sv.comps < 255) ++sv.comps;
    if (rank == 1 && sv.titles < 255) ++sv.titles;
    if (rank == 1) sv.nude = 1;
    {
        u8 *b = type < 5 ? &sv.comp_best[type] : &sw_best[type - 4];
        if (!*b || rank < *b) *b = rank;
        sw_best[3] = sb_sum();
    }
    far_call(16, (void *)best_f, rank | (chr << 8));   /* (3.96) meilleur résultat du personnage (best.s) */
    /* historique : les 8 dernières compétitions, la plus récente en tête */
    for (i = 7; i > 0; --i) {
        sv.hist[i][0] = sv.hist[i - 1][0]; sv.hist[i][1] = sv.hist[i - 1][1];
        sv.hist[i][2] = sv.hist[i - 1][2]; sv.hist[i][3] = sv.hist[i - 1][3];
    }
    sv.hist[0][0] = type; sv.hist[0][1] = rank; sv.hist[0][2] = chr; sv.hist[0][3] = surf;
    if (sv.hist_n < 8) ++sv.hist_n;
    bank_call(BANK_CAR, car_comp_end);   /* carrière : points et classement (career.c) ; (4.00) avant commit : l'étape de la saison marquée dans l'historique (seasend.c) */
    commit();
    if (rank == 1) alb_add(type, surf);   /* (3.38) album des trophées */
    if (rank == 1) defi((u16)(2 | (type == CT_GRAND ? 4 : 0)) << 8);   /* (3.16) défis : un titre ; le Grand Martinot */
    return 0;
}
