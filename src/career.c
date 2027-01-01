/* Royal Martinot — banque 19 : fiche des joueurs sur l'affiche
 * VS, face-à-face, mode carrière.
 *
 * Fiche façon télévision : sur l'affiche VS d'un match en simple, sous
 * chaque buste, les lignes « manette / niveau / style » alternent avec la
 * fiche du joueur (taille, main forte, classement) ; en bas, les conditions
 * du match alternent avec le face-à-face (vos matchs contre cet adversaire,
 * gardés au palmarès). Les textes d'origine de l'affiche (screens.c, banque
 * 1 pleine) sont écrits ici aussi. */
#include <string.h>
#include "app.h"
#include "gfx.h"
#include "game.h"
#include "comp.h"
#include "stats.h"
#include "game_int.h"
#include "audio.h"
STYLE_NAME_COPY;   /* (3.87) */
void set_msg(const char *a, const char *b, u8 t);   /* banque fixe */

#pragma static-locals(on)

extern u8 opt_val[];
static const char * const lvl_name[4] = { "FACILE", "NORMAL", "EXPERT", "CHAMPION" };
static const char * const cnd_name[4] = { "JOUR", "NUIT", "PLUIE", "CRÉPUSCULE" };
static const char * const fmt_nm[4] = { "1 SET", "3 SETS", "5 SETS", "RAPIDE 4 JEUX" };

/* fiche : taille (cm - 100), gaucher, classement mondial (0 : texte à part) */
static const u8 ch_h[NCHARS] = { 85, 72, 90, 68, 83, 70, 96, 75, 88, 66, 79, 74, 81, 69, 87, 71, 28, 92, 65, 76, 40 };
static const u8 ch_left[NCHARS] = { 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0 };
static const u8 ch_rank[NCHARS] = { 3, 1, 5, 2, 8, 6, 4, 7, 11, 9, 14, 10, 12, 13, 15, 16, 0, 18, 17, 0, 0 };

extern u8 sw_h2h[NCHARS + 2], sw_car[12];   /* stats.c (carrière : sw_car) : 'H', vos victoires (4 bits hauts) et défaites contre chaque personnage, contrôle */
static u16 car_rank(u8 k);             /* rang mondial du joueur humain k (0 : pas de saison) */
extern u8 sw_c2[5], c_me;               /* (3.94) saison à deux : dossier du joueur 2 (seasend.c) ; joueur dont c'est le tour (comp.c) */
#pragma zpsym("c_me")
static u8 hw(void) { return (u8)(c_nh > 1 ? c_me : 0); }

#define fb comp_l1                     /* (tampon de texte de 29 caractères de comp.c : libre sur l'affiche et les écrans de fin) */
static u8 fch_t, fch_pg, fch_row, fch_on, fch_h2h;

static void fb_clear(u8 n) { u8 i; for (i = 0; i < n; ++i) fb[i] = ' '; fb[n] = 0; }
static void fb_put(u8 at, const char *s) { while (*s && at < 28) fb[at++] = *s++; }
static u8 fb_num(u8 at, u16 v)          /* nombre à partir de at ; rend la colonne suivante */
{
    char d[6];
    u8 n = 0;
    do { d[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) fb[at++] = d[--n];
    return at;
}
/* (3.71) rang ordinal : « 1ER », « 3E » ; rend la colonne suivante */
static u8 fb_ord(u8 at, u16 v)
{
    at = fb_num(at, v);
    fb[at++] = 'E';
    if (v == 1) fb[at++] = 'R';
    return at;
}

/* (3.81) en compétition, le niveau de l'adversaire se lit dans son rang
   mondial (world_txt_f, wrank.c, banque 14 : écrit dans fb ; 0 sinon) */
u16 __fastcall__ world_txt_f(u16 t_form);
u16 __fastcall__ sea_f(u16 op);   /* (3.94, season.c) */
/* ligne r (0 à 2 : rangées 19 à 21 ; 3.95 : une rangée plus haut, la mini NES rogne le bas) sous le buste t, page 0 (affiche) ou 1 (fiche) */
u16 __fastcall__ sea_cal_f(u16 op);
#define CAL(op) far_call(4, (void *)sea_cal_f, (op))
u16 __fastcall__ honor_fb(u16 unused);   /* (3.96, honor.s, banque 20) */
static void side_text(u8 t, u8 r, u8 pg)
{
    u8 c = cfg.chr[t];
    u16 k;
    fb_clear(14);
    if (!pg) {
        if (r == 0) { if (cfg.doubles) { fb[0] = '+'; fb_put(2, chr_nm(cfg.chr[t + 2])); } }
        else if (r == 1) {
            if (opt_val[25] && c_active && cfg.ctrl[t] == CTRL_CPU && (k = far_call(6, (void *)sea_f, 0x80 | c)) != 0) { fb_put(fb_ord(0, k), " MONDIAL"); return; }   /* (3.94) saison mondiale : rang vivant */
            if (far_call(14, (void *)world_txt_f, t)) return;   /* (3.81) compétition : rang mondial */
            fb_put(0, cfg.ctrl[t] == CTRL_CPU ? lvl_name[cfg.level[t]] : cfg.ctrl[t] == CTRL_PAD1 ? (const char *)"MANETTE 1" : (const char *)"MANETTE 2");
        }
        else if (cfg.doubles && cfg.ctrl[t + 2] == CTRL_PAD2) fb_put(0, "+ MANETTE 2");
        else if (cfg.ctrl[t] == CTRL_CPU) fb_put(0, style_name[char_style[c]]);
        else if (!cfg.doubles) far_call(20, (void *)honor_fb, 0);   /* (3.96) joueur humain : titre honorifique, copié dans fb (honor.s) */
        return;
    }
    if (r == 0) { fb[0] = (char)('0' + (ch_h[c] + 100) / 100); fb[1] = ','; fb[2] = (char)('0' + ch_h[c] / 10 % 10); fb[3] = (char)('0' + ch_h[c] % 10); fb_put(5, "M"); }
    else if (r == 1) fb_put(0, ch_left[c] ? (char_female[c] ? (const char *)"GAUCHÈRE" : (const char *)"GAUCHER") : (char_female[c] ? (const char *)"DROITIÈRE" : (const char *)"DROITIER"));
    else {
        k = cfg.ctrl[t] != CTRL_CPU ? car_rank((u8)(t ? hw() ^ 1 : hw())) : 0;   /* (3.94 : à deux, chacun son rang) */
        if (k) { fb_put(0, "MONDIAL "); fb_ord(8, k); }
        else if (opt_val[25] && c_active && (k = far_call(6, (void *)sea_f, 0x80 | c)) != 0) { fb_put(0, "CLASSEMENT "); fb_ord(11, k); }   /* (3.94) saison mondiale : rang vivant */
        else if (far_call(14, (void *)world_txt_f, t | 0x8000)) ;   /* (3.81 : « CLASSÉ 61E », le même rang que sur l'affiche) */
        else if (ch_rank[c]) { fb_put(0, "CLASSEMENT "); fb_ord(11, ch_rank[c]); }
        else fb_put(0, c == 16 ? (const char *)"NO 1 DU COEUR" : c == 19 ? (const char *)"LÉGENDE" : (const char *)"JUNIOR");
    }
}
/* rangée 23 + r (28 caractères, colonnes 2 à 29) */
static void foot_text(u8 r, u8 pg)
{
    u8 v;
    fb_clear(28);
    if (!pg || !fch_h2h) {
        if (r == 0) { fb_put(0, surf_name[cfg.surface]); fb_put(cfg.env == ENV_MARGAUX ? 15 : 16, env_name[cfg.env]); }   /* (3.71 : « COURT MARGAUX », 13 lettres, une colonne plus à gauche : le X était coupé) */
        else { fb_put(0, cfg.cond == COND_NIGHT && cfg.env == ENV_HALL ? (const char *)"SOIRÉE" : (opt_val[25] && cfg.cond == COND_DAY && CAL(6) == 6) ? (const char *)"CANICULE" : cnd_name[cfg.cond]);   /* (en salle, la nuit est une soirée ; 3.94b : saison mondiale, août, la canicule) */ fb_put(cfg.games_per_set == 4 ? 15 : 16, fmt_nm[cfg.games_per_set == 4 ? 3 : cfg.sets_to_win - 1]); }   /* (3.11 : « RAPIDE 4 JEUX », 13 lettres, une colonne plus à gauche : le X était coupé) */
        return;
    }
    v = sw_h2h[1 + cfg.chr[1]];
    if (r == 0) {
        if (!v) { fb_put(0, "PREMIER FACE À FACE"); return; }
        fb_put(0, "FACE À FACE : ");
        r = fb_num(14, v >> 4); fb_put(r, " V - "); r = fb_num((u8)(r + 5), v & 15); fb_put(r, " D");
    } else { fb_put(0, "VOS MATCHS CONTRE "); fb_put(18, chr_nm(cfg.chr[1])); }
}

/* affiche VS : textes (rendu coupé), puis la fiche alterne (fiche_tick) */
void vs_texts(void)
{
    u8 t, r;
    for (t = 0; t < 2; ++t) {
        txt_at((u8)(t ? 18 : 2), 18, chr_nm(cfg.chr[t]));
        for (r = 0; r < 3; ++r) { side_text(t, r, 0); txt_at((u8)(t ? 18 : 2), (u8)(19 + r), fb); }
    }
    if (cfg.env == ENV_MARGAUX) txt_at(2, 3, "BIENVENUE AU COURT MARGAUX !");
    for (r = 0; r < 2; ++r) { foot_text(r, 0); txt_at(2, (u8)(23 + r), fb); }
    /* fiche : en simple ; face-à-face : manette 1 contre l'ordinateur */
    fch_on = (u8)(!cfg.doubles);
    fch_h2h = (u8)(fch_on && cfg.ctrl[0] != CTRL_CPU && cfg.ctrl[1] == CTRL_CPU && sw_h2h[0] == 'H');
    fch_t = 0; fch_pg = 0; fch_row = 0xFF;
}
/* à chaque trame de l'affiche VS : page suivante toutes les 150 trames
   (la première après 2,5 s, la glissade finie) ; une rangée par trame */
void fiche_tick(void)
{
    u8 r;
    if (!fch_on) return;
    if (++fch_t >= 150) { fch_t = 0; fch_pg ^= 1; fch_row = 0; }
    if (fch_row >= 8) return;
    r = fch_row;
    if (vram_len + 32 > VBUF_MAX) return;      /* (budget de la trame : la suivante) */
    if (r < 6) { side_text((u8)(r / 3), (u8)(r % 3), fch_pg); vbuf_text((u8)(r < 3 ? 2 : 18), (u8)(19 + r % 3), fb, 14); }
    else { foot_text((u8)(r - 6), fch_pg); vbuf_text(2, (u8)(23 + r - 6), fb, 28); }
    ++fch_row;
}

/* ====================================================================== */
/* Mode carrière (option CARRIERE, compétitions en simple, sauf la         */
/* compétition personnalisée) : chaque compétition jouée rapporte des      */
/* points selon le rang final, le type et le niveau ; le classement va du */
/* 100e (0 point) au 1er ; tous les 400 points, une qualité progresse, à  */
/* tour de rôle : service (+2 de vitesse de balle), vitesse de course     */
/* (+2), précision (dispersion -1), jusqu'à 5 crans chacune. Les qualités */
/* ne jouent que dans les matchs d'une compétition en carrière.            */
/* ====================================================================== */
#define O_CAREER 25
#pragma bss-name(push, "WBSS")
u8 car_srv, car_spd, car_acc;          /* bonus du joueur 1 pour ce match (game.c, shots.c) */
#pragma bss-name(pop)

static u16 car_pts(void) { u8 *b = hw() ? sw_c2 - 1 : sw_car; return (u16)(b[1] | (b[2] << 8)); }   /* (3.94 : du joueur dont c'est le tour) */
/* 1 + 99 x 600 / (600 + points) : 100e à 0 point, 50e à 600, 10e vers 5 400,
   1er au-delà de 58 800 (calcul sur 16 bits : pas de routine 32 bits dans la
   banque fixe) */
static u16 car_rank(u8 k)
{
    if (sw_car[0] != 'C' || !opt_val[O_CAREER]) return 0;
    return far_call(6, (void *)sea_f, 2 | (k << 8));   /* (3.94) parmi les personnages classés et l'autre joueur */
}
static u8 lvl_of(u8 k, u16 p)           /* crans de la qualité k (0 service, 1 vitesse, 2 précision) pour p points */
{
    u16 n = p / 400;
    if (n > 15) n = 15;
    n = (n + 2 - k) / 3;
    return (u8)(n > 5 ? 5 : n);
}
#define car_lvl(k) lvl_of((k), car_pts())
/* début d'un match : bonus si la carrière est en jeu */
void car_match_setup(void)
{
    u8 on = (u8)(opt_val[O_CAREER] && c_active && !c_dbl && c_type != CT_CUSTOM && cfg.mode == GM_MATCH &&
                 cfg.ctrl[0] != CTRL_CPU && cfg.ctrl[1] == CTRL_CPU && sw_car[0] == 'C');   /* (3.94 : pas entre deux joueurs humains) */
    car_srv = on ? (u8)(car_lvl(0) * 2) : 0;
    car_spd = on ? (u8)(car_lvl(1) * 2) : 0;
    car_acc = on ? car_lvl(2) : 0;
}
/* (3.94) fin d'une compétition, écran de fin : la saison mondiale (season.c, banque 2) */
void sea_comp_end(void);
void car_comp_end(void) { bank_call(4, sea_comp_end); }   /* (seasend.c, banque 4) */
#define SEA(op) far_call(6, (void *)sea_f, (op))
u16 __fastcall__ sea_end_f(u16 y);
u16 __fastcall__ car_end_text(u16 y) { return far_call(24, (void *)sea_end_f, y); }   /* (seatxt.c, banque 24 depuis la 4.00) */
/* palmarès, page des records (rangées 19 à 24) */
static const char * const sk_name[3] = { "SERVICE", "VITESSE", "PRÉCISION" };
void car_pal_text(void)
{
    u8 k, x, n;
    if (sw_car[0] != 'C' || !sw_car[3]) { txt_at(3, 19, "SAISON MONDIALE : PAS ENCORE"); return; }
    fb_clear(28);
    fb_put(0, "MONDIAL "); x = fb_ord(8, SEA(2));
    fb_put((u8)(x + 2), "MEILLEUR "); fb_ord((u8)(x + 11), sw_car[5]);
    txt_at(3, 19, fb);
    fb_clear(28);   /* « SAISON 2 ÉTAPE 3/8  5 TITRES » */
    fb_put(0, "SAISON "); x = fb_num(7, CAL(5)); fb_put(x, " ÉTAPE ");
    x = fb_num((u8)(x + 7), (u16)(CAL(6) + 1)); fb_put(x, "/8  ");
    x = fb_num((u8)(x + 4), sw_car[4]); fb_put(x, sw_car[4] > 1 ? " TITRES" : " TITRE");
    txt_at(3, 20, fb);
    if (sw_c2[4]) {   /* le joueur 2 de la saison à deux */
        fb_clear(28);
        fb_put(0, "J2 MONDIAL "); x = fb_ord(11, SEA(0x102));
        fb_put((u8)(x + 2), "MEILLEUR "); fb_ord((u8)(x + 11), sw_c2[4]);
        txt_at(3, 24, fb);
    }
    for (k = 0; k < 3; ++k) {
        fb_clear(26);
        fb_put(0, sk_name[k]);
        for (n = lvl_of(k, (u16)(sw_car[1] | (sw_car[2] << 8))), x = 10; n; --n) fb[x++] = '@';
        while (x < 15) fb[x++] = '-';
        if (sw_c2[4]) {   /* (3.94b) les qualités du joueur 2 */
            fb_put(17, "J2 ");
            for (n = lvl_of(k, (u16)(sw_c2[0] | (sw_c2[1] << 8))), x = 20; n; --n) fb[x++] = '@';
            while (x < 25) fb[x++] = '-';
        }
        txt_at(3, (u8)(21 + k), fb);
    }
}


/* ====================================================================== */
/* Sauvegarde du match en cours (cartouche à pile) : à la fin de     */
/* chaque point d'un match hors compétition (hl_point_ev), réglages,      */
/* score et statistiques sont copiés dans pod_buf (RAM sauvegardée ; le    */
/* podium, seul autre utilisateur, ne vient qu'en fin de compétition).    */
/* Au démarrage, l'écran titre propose « B : REPRENDRE LE MATCH » : le     */
/* match repart au même score, au service (cer_entry -> msave_restore).   */
/* La sauvegarde est effacée au début d'un autre match et à la fin du     */
/* match (gagné, perdu ou abandonné).                                     */
/* ====================================================================== */
extern u8 pod_buf[144], sc_crit;
extern u8 st_points[2], st_aces[2], st_dfaults[2], st_winners[2], st_errors[2], st_first_in[2], st_first_tot[2], st_forced[2];
extern u8 ump_side, ump_pend, cam_fix, st_run, st_brun;   /* (3.47, cer.c, mreset.c) */
u16 __fastcall__ cam_swap_f(u16 f);     /* (mreset.c, banque 16) */
extern u16 st_vsum[2];
#pragma zpsym("st_vsum")
extern u8 st_longest, st_canon[2], st_ctry[2], st_perf[2], st_ptry[2], st_vmax[2], st_vmaxp[2], srv_slot[2], st_lim[2], st_close;
#include "rules.h"
#pragma bss-name(push, "WBSS")
u8 mresume;                             /* 1 : le prochain match reprend la sauvegarde */
#pragma bss-name(pop)
typedef struct { u8 *p; u8 n; } MsvPart;
static const MsvPart msv_tab[] = {
    { (u8 *)&cfg, sizeof(MatchCfg) },
    { sc_points, 2 }, { sc_games, 2 }, { sc_sets, 2 }, { (u8 *)sc_hist, MAX_SETS * 2 },
    { &sc_set_no, 1 }, { &sc_tiebreak, 1 }, { &sc_server, 1 }, { &sc_swap, 1 }, { &sc_tb_first, 1 },
    { &sc_set_first_server, 1 }, { &sc_sets_to_win, 1 }, { &sc_games_per_set, 1 },
    { st_points, 2 }, { st_aces, 2 }, { st_dfaults, 2 }, { st_winners, 2 }, { st_errors, 2 },
    { st_first_in, 2 }, { st_first_tot, 2 }, { &st_longest, 1 }, { st_canon, 2 }, { st_ctry, 2 },
    { st_perf, 2 }, { st_ptry, 2 }, { st_vmax, 2 }, { st_vmaxp, 2 }, { srv_slot, 2 },
    { st_lim, 2 }, { &st_close, 1 },     /* (3.18c) */
    { (u8 *)st_vsum, 4 },                 /* (3.30) somme des vitesses des premières balles : moyenne du bandeau juste après une reprise */
    { st_forced, 2 },                     /* (3.47) fautes provoquées */
    { &ump_side, 1 }, { &ump_pend, 1 },   /* (3.47) CAMERA FIXE : coin de la caméra */
    { &st_run, 1 }, { &st_brun, 1 },   /* (3.47) série de points (record) */
    { &sc_balls, 1 } };                 /* (3.49) changement de balles */
#define MSV_N (sizeof(msv_tab) / sizeof(msv_tab[0]))
static u8 msv_len, msv_sum;
static void msv_check(void)             /* longueur et contrôle de pod_buf[0 .. msv_len - 1] */
{
    u8 i = 0, c = 0x4D;
    msv_len = 2;
    for (msv_sum = 0; msv_sum < MSV_N; ++msv_sum) msv_len = (u8)(msv_len + msv_tab[msv_sum].n);
    while (i < msv_len) { c = (u8)(((c << 1) | (c >> 7)) ^ pod_buf[i]); ++i; }
    msv_sum = c;
}
/* fin d'un point (hl_point_ev) : last_mode connu de screens.c, rangé par msave_mode */
static u8 msv_mode;
void __fastcall__ msave_mode(u8 m) { msv_mode = m; }
void msave_write(void)
{
    u8 k, i, n = 2;
    const u8 *q;
    if (cfg.mode != GM_MATCH || cfg.demo || c_active || sc_over) return;
    pod_buf[0] = 'M'; pod_buf[1] = msv_mode;
    for (k = 0; k < MSV_N; ++k)
        for (q = msv_tab[k].p, i = msv_tab[k].n; i; --i) pod_buf[n++] = *q++;
    msv_check();
    pod_buf[msv_len] = msv_sum;
}
/* écran titre : 1 + le mode du menu si une sauvegarde est valable, 0 sinon */
u16 __fastcall__ msave_ok(u16 unused)
{
    (void)unused;
    if (pod_buf[0] != 'M') return 0;
    msv_check();
    if (pod_buf[msv_len] != msv_sum) return 0;
    return (u16)(1 + pod_buf[1]);
}
/* reprise demandée : les réglages tout de suite (écran de présentation) */
static void cust_resume(void);
void msave_load_cfg(void)
{
    u8 i;
    u8 *d = (u8 *)&cfg;
    for (i = 0; i < sizeof(MatchCfg); ++i) d[i] = pod_buf[2 + i];
    if (cfg.fatigue == 1) cfg.fatigue = 10;   /* (3.94b : match suspendu avant : 1 voulait dire « oui », c'est le seuil) */
    mresume = 1;
    cust_resume();                      /* joueur personnalisé d'un match de compétition */
}
/* début du match (cer_entry, après match_start) : score et statistiques ;
   un « let » d'une trame replace les joueurs pour le service (after_point) */
void sun_apply(void);                   /* sunset.c, banque 22 */
void msave_tail(void);
void msave_restore(void)
{
    u8 k, i, n = 2;
    u8 *q;
    mresume = 0;
    /* (seulement si le match lancé est bien celui de la sauvegarde) */
    for (q = (u8 *)&cfg, i = 0; i < sizeof(MatchCfg); ++i) if (q[i] != pod_buf[2 + i]) { pod_buf[0] = 0; return; }
    for (k = 0; k < MSV_N; ++k)
        for (q = msv_tab[k].p, i = msv_tab[k].n; i; --i) *q++ = pod_buf[n++];
    msave_tail();
}
/* (3.82) après la copie du score (aussi : match de compétition suspendu à
   la fin d'un set, screens.c) : reprise au service */
void msave_tail(void)
{
    u8 k;
    /* balles de set et de match (lues par l'IA) : comme à la fin d'un point */
    sc_crit = 0;
    for (k = 0; k < 2; ++k) {
        if (rules_is_match_point(k)) sc_crit |= (u8)(4 | (1 << k));
        else if (rules_is_set_point(k)) sc_crit |= (u8)(1 << k);
    }
    ms = MS_DEAD; ms_timer = 1; end_reason = 3;     /* END_LET : after_point replace les joueurs */
    set_msg("REPRISE", "DU MATCH", 90);
    /* (3.47) CAMERA FIXE : court chargé avant la reprise, l'arbitre à gauche ;
       arbitre à droite (changement en attente compris : sauvegarde de la fin
       du point, avant les chaises) : l'éclair de la caméra recharge le court */
    k = (u8)(cam_fix && (ump_side ^ ump_pend));
    ump_side = 0; ump_pend = k;
    if (k) far_call(16, (void *)cam_swap_f, 2);
    bank_call(BANK_SUN, sun_apply);                 /* crépuscule : la lumière du moment (banque 22) */
}

/* ---------------------------------------------------------------------- */
/* Joueur personnalisé en compétition : les joueurs humains peuvent  */
/* habiller le personnage choisi (nom, sexe, peau, cheveux, tenue), sans    */
/* obligation. Le profil est gardé dans la sauvegarde (cu_sav, gfx.c) et   */
/* appliqué pendant la compétition seulement (cu_map, char_female).        */
/* Les cheveux partagent leur couleur avec le short et la raquette          */
/* (« sombre » des personnages).                                            */
#pragma static-locals(off)              /* (variables locales sur la pile : WBSS est pleine) */
extern u8 cu_st[6];
#define cu_row cu_st[0]
#define cu_ed  cu_st[1]
#define cu_pos cu_st[2]
#define cu_k   cu_st[3]
#define cu_n   cu_st[4]
extern u8 cu_c[4];
#pragma zpsym("cu_c")
#define CU_ROWS 2
#define CU_VX   13
#define CU_Y(r) (u8)(9 + (r) * 4)
static const char * const cu_lbl[CU_ROWS] = { "JOUEUR", "VALIDER" };   /* (3.90 : l'habillage se fait dans l'atelier, CRÉER UN JOUEUR) */
extern const u8 char_pal_rom[NCHARS][3];        /* (gfx.c) */
/* (déplacés de la banque fixe) sexe d'origine des personnages ;
   personnages d'origine (au démarrage, aux réglages, hors compétition) */
const u8 char_female0[NCHARS] = { 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0, 0 };
void sv_ver(void);   /* (3.96) best.s, banque 16 : sauvegarde d'une version précédente effacée */
extern u8 cheat_f;   /* (4.02, boot.c) */
#pragma static-locals(push, off)   /* (pile : la RAM est pleine) */
void cust_reset(void)
{
    u8 c = cheat_f;   /* (4.02h) code secret saisi au logo : gardé si la sauvegarde est effacée (cartouche neuve, version précédente) */
    bank_call(16, sv_ver);
    cheat_f = c;
    memcpy(char_female, char_female0, NCHARS);
    cu_map[0] = cu_map[1] = cu_map[2] = cu_map[3] = 0;
}
#pragma static-locals(pop)


/* profil k d'après le personnage c (nom, sexe, couleurs d'origine) ; inactif */
static void cu_from_char(u8 k, u8 c)
{
    u8 *s = cu_slot(k), i;
    const char *n = char_name[c];
    for (i = 0; i < 7; ++i) s[i] = (u8)(*n > ' ' ? *n++ : ' ');
    s[7] = 0;
    s[8] = (u8)(char_female0[c] << 1);
    s[9] = char_pal_rom[c][0]; s[10] = char_pal_rom[c][1]; s[11] = char_pal_rom[c][2];
}

/* bibliothèque des profils, sauvegardée (SAVELIB, $7F80) : sur
   TON JOUEUR, la ligne PROFIL fait défiler D'ORIGINE, les profils rangés
   et NOUVEAU. Toute modification (nom, genre, peau, cheveux, tenue) est
   rangée aussitôt dans le profil choisi ; depuis D'ORIGINE ou NOUVEAU, elle
   crée un profil (8 au plus). SELECT sur PROFIL supprime le profil choisi.
   cl_sel(k) : 0 d'origine, 1 à 8 un profil, 9 nouveau (pas encore rangé). */
#define CL_N 8
#pragma bss-name(push, "SAVELIB")
u8 cl_magic[2], cl_selA[2];
u8 cl_p[CL_N][12];                      /* octet 7 : personnage de base + 1 ; octet 8 : bit 0 emplacement occupé, bit 1 femme */
u8 cl_selB[2];                          /* (joueurs 3 et 4, après les profils : bibliothèque d'avant inchangée) */
#pragma bss-name(pop)
#define cl_sel(k) (*((k) < 2 ? &cl_selA[k] : &cl_selB[(k) - 2]))
static void cl_init(void)
{
    u8 k, j = 0, *s;
    if (cl_magic[0] == 0x52 && cl_magic[1] == 0x4D) {
        if (cl_magic[1] == 0x4D && (cl_selB[0] > 9 || cl_selB[1] > 9)) cl_selB[0] = cl_selB[1] = 0;   /* (zone ajoutée) */
        return;
    }
    memset(cl_p, 0, sizeof(cl_p));
    cl_selA[0] = cl_selA[1] = cl_selB[0] = cl_selB[1] = 0;
    /* profils des versions précédentes (un par joueur) : rangés */
    if (cu_sav[0] == CU_MAGIC)
        for (k = 0; k < 2; ++k) {
            s = cu_slot(k);
            if (s[8] & 1) { memcpy(cl_p[j], s, 12); cl_p[j][8] = (u8)(1 | (s[8] & 2)); cl_sel(k) = (u8)(++j); }
        }
    cl_magic[0] = 0x52; cl_magic[1] = 0x4D;
}
u16 __fastcall__ cl_init_f(u16 unused) { (void)unused; cl_init(); return 0; }   /* (3.90 : pour l'atelier, creator.c) */
static void cl_load(u8 k)               /* profil choisi -> page du joueur k */
{
    u8 *s = cu_slot(k), v = cl_sel(k);
    if (v >= 1 && v <= CL_N && (cl_p[v - 1][8] & 1)) {
        memcpy(s, cl_p[v - 1], 12); s[8] |= 1;   /* (3.90 : accessoire gardé, bits 2-3) */
        /* octet 7 : son personnage de base + 1 (style de jeu), 0 : inconnu ; dans la page, la fin du nom */
        if (s[7] && s[7] <= NCHARS) { cu_c[k] = (u8)(s[7] - 1); if (k < 2) opt_val[k ? 4 : 3] = cu_c[k]; }
        s[7] = 0;
        return;
    }
    if (v != 9) cl_sel(k) = 0;
    cu_from_char(k, cu_c[k]);
    if (v == 9) s[8] |= 1;
}
/* NOM : GAUCHE/DROITE fait défiler les personnages (le joueur
   d'origine change : opt_val), puis les profils rangés */
static void cl_pick(u8 k, u8 d)
{
    u8 n = NCHARS + CL_N, pos, i, j;
    pos = (cl_sel(k) >= 1 && cl_sel(k) <= CL_N) ? (u8)(NCHARS + cl_sel(k) - 1) : cu_c[k];
    for (i = 0; i < n; ++i) {
        pos = d ? (u8)((pos + 1) % n) : (u8)((pos + n - 1) % n);
        if (pos < NCHARS) {
            for (j = 0; j < cu_n && (j == k || cu_c[j] != pos); ++j) ;   /* (les autres joueurs : jamais le même) */
            if (j == cu_n) break;
        }
        else if (cl_p[pos - NCHARS][8] & 1) break;
    }
    if (pos < NCHARS) { cu_c[k] = pos; if (k < 2) opt_val[k ? 4 : 3] = pos; cl_sel(k) = 0; }
    else cl_sel(k) = (u8)(pos - NCHARS + 1);
    cl_load(k);
}

/* appliqué au début de la compétition (et à sa reprise) */
void cust_apply(void)
{
    u8 k, c, *s;
    cust_reset();
    if (cu_sav[0] != CU_MAGIC) return;
    for (k = 0; k < 4; ++k) {
        /* le joueur k : son inscrit (après comp_new) */
        c = k == 0 ? c_pl[0] : c_dbl ? (k == 1 && c_hum2 ? c_pl2[0] : 255) : (k < c_nh ? c_pl[hum_e[k]] : 255);
        s = cu_slot(k);
        if (c < NCHARS && (s[8] & 1)) { cu_map[k] = (u8)(c + 1); char_female[c] = (u8)((s[8] >> 1) & 1); }
    }
}

static void cu_live(void)                       /* aperçu : profil en cours appliqué */
{
    u8 *s = cu_slot(cu_k), c = cu_c[cu_k];
    cust_reset();
    if (s[8] & 1) { cu_map[cu_k] = (u8)(c + 1); char_female[c] = (u8)((s[8] >> 1) & 1); }
    pal_set_player(0, c);
}

static void cu_value(u8 r, u8 now)              /* valeur de la rangée r (now : pendant l'affichage) */
{
    u8 *s = cu_slot(cu_k), i;
    char b[12];
    for (i = 0; i < 11; ++i) b[i] = ' ';
    b[11] = 0;
    if (r) return;
    for (i = 0; i < 7; ++i) b[i] = (char)s[i];   /* le nom (6 lettres ; MARGAUX : 7) */
    if (cl_sel(cu_k) >= 1 && cl_sel(cu_k) <= CL_N) { b[8] = '('; b[9] = '*'; b[10] = ')'; }   /* (joueur créé) */
    if (now) vbuf_text(CU_VX, CU_Y(0), b, 11); else txt_at(CU_VX, CU_Y(0), b);
}

/* page du joueur cu_k (écran coupé : appelée après screen_begin, screens.c) */
void cust_page(void)
{
    u8 r;
    txt_off = 0x40;
    {
        char *b = fb;   /* (tampon de la fiche, libre ici) */
        const char *q = "CHOISIS TON JOUEUR";
        if (cu_k && opt_val[2]) q = "PARTENAIRE : MANETTE 2";
        else if (cu_n > 1) {
            q = "JOUEUR 1 : MANETTE 1";
            for (r = 0; (b[r] = q[r]) != 0; ++r) ;
            b[7] = (char)('1' + cu_k); b[19] = (char)((cu_k & 1) ? '2' : '1');   /* (joueurs 1 et 3 : manette 1 ; 2 et 4 : manette 2) */
            q = b;
        }
        txt_at(4, 5, q);   /* (3.95 : rangée 5, sous le filet du titre) */
    }
    txt_off = 0;
    for (r = 0; r < CU_ROWS; ++r) txt_at(3, CU_Y(r), cu_lbl[r]);
    cu_value(0, 0);
    txt_at(1, CU_Y(cu_row), ">");
    txt_at(2, 19, "GAUCHE/DROITE : CHOISIR");
    txt_at(2, 20, "(*) : UN JOUEUR CRÉÉ");
    txt_at(2, 22, "CRÉER UN JOUEUR :");
    txt_at(4, 23, "À L'ÉCRAN TITRE");
    txt_at(2, 25, "START : JOUER   B : RETOUR");
    cu_live();
}

/* first : 1 au début (réglages lus dans opt_val : joueur 1, partenaire
   humain en double), 0 : page du partenaire */
extern u8 opt_val[];
u16 __fastcall__ cust_build(u16 first)
{
    u8 k;
    if (!first) { cust_page(); return 0; }
    cu_c[0] = opt_val[3];                       /* (O_P1 ; O_P2 4, O_TYPE 2, O_CPART 20 : screens.c) */
    cu_c[1] = opt_val[4] == cu_c[0] ? (u8)((cu_c[0] + 1) % NCHARS) : opt_val[4];
    /* joueurs humains : en double, le partenaire à la manette 2 ;
       en simple, 1 à 4 (O_CPART : joueurs en plus) */
    cu_n = (u8)(opt_val[2] ? (opt_val[20] ? 2 : 1) : 1 + opt_val[20]);
    for (k = 2; k < 4; ++k) {                   /* joueurs 3 et 4 : un personnage libre */
        u8 c = cu_c[k], j, t;
        for (t = 0; t < NCHARS; ++t, c = (u8)((c + 1) % NCHARS)) {
            for (j = 0; j < k && cu_c[j] != c; ++j) ;
            if (j == k) break;
        }
        cu_c[k] = c;
    }
    cl_init();                                  /* (bibliothèque des profils) */
    if (cu_sav[0] != CU_MAGIC) { cu_from_char(0, cu_c[0]); cu_from_char(1, cu_n > 1 ? cu_c[1] : 0); cu_sav[0] = CU_MAGIC; }
    for (k = 0; k < cu_n; ++k) cl_load(k);       /* le joueur choisi la dernière fois */
    cu_k = 0; cu_row = 0; cu_ed = 0;
    cust_page();
    return 0;
}

/* à chaque trame : 0 continuer, 1 terminé, 2 page suivante (partenaire),
   3 retour au menu */
u16 __fastcall__ cust_tick(u16 pad16)
{
    u8 r = cu_row;
    /* (3.75) les pages « MANETTE 2 » (joueurs 2 et 4, partenaire) se règlent
       à la manette 2 seule ; (3.77b) les autres à la manette 1 seule (pad16) */
    u8 pad = (u8)((cu_k & 1) ? pad2_new : (u8)pad16);
    spr_begin();
    spr_person(212, 150, cu_c[cu_k], 1, (frame_cnt & 64) ? POSE_JOY : POSE_IDLE, 0, 0);
    spr_end();
    if (pad & PAD_B) { sfx_menu_back(); cust_reset(); return 3; }
    if ((pad & PAD_START) || ((pad & PAD_A) && r == CU_ROWS - 1)) {
        sfx_menu_ok();
        cust_reset();
        if (cu_k + 1 < cu_n) { ++cu_k; cu_row = 0; return 2; }
        return 1;
    }
    if (pad & (PAD_UP | PAD_DOWN)) {
        vbuf_text(1, CU_Y(r), " ", 1);
        cu_row = r = (u8)(r ^ 1);
        vbuf_text(1, CU_Y(r), ">", 1);
        sfx_menu_move();
        return 0;
    }
    if ((pad & (PAD_LEFT | PAD_RIGHT | PAD_A)) && !r) {   /* les personnages, puis les joueurs créés */
        u8 d = (u8)((pad & PAD_LEFT) ? 0 : 1);
        cl_pick(cu_k, d);
        sfx_menu_val(d);
        cu_value(0, 1);
        cu_live();
    }
    return 0;
}

/* aperçu sur l'affiche VS des pages de choix (pick.c), après la page
   TON JOUEUR : les profils actifs appliqués aux personnages choisis */
u16 __fastcall__ cust_preview_f(u16 unused)
{
    u8 k, c, *s;
    (void)unused;
    cust_reset();
    if (cu_sav[0] != CU_MAGIC) return 0;
    for (k = 0; k < 2; ++k) {
        c = k ? (opt_val[20] ? opt_val[4] : 255) : opt_val[3];
        s = cu_slot(k);
        if (c < NCHARS && (s[8] & 1)) { cu_map[k] = (u8)(c + 1); char_female[c] = (u8)((s[8] >> 1) & 1); }
    }
    return 0;
}

/* reprise d'un match de compétition sauvegardé : profil d'après cfg */
static void cust_resume(void)
{
    u8 k, c, *t;
    cust_reset();
    if (pod_buf[1] != 3 || cu_sav[0] != CU_MAGIC) return;   /* (3 : MODE_COMP, screens.c) */
    for (k = 0; k < 2; ++k) {
        c = k ? (cfg.doubles ? (cfg.ctrl[2] == CTRL_PAD2 ? cfg.chr[2] : 255) : (cfg.ctrl[1] == CTRL_PAD2 ? cfg.chr[1] : 255)) : cfg.chr[0];   /* (rival humain en simple) */
        t = cu_slot(k);
        if (c < NCHARS && (t[8] & 1)) { cu_map[k] = (u8)(c + 1); char_female[c] = (u8)((t[8] >> 1) & 1); }
    }
}
