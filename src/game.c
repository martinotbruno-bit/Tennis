/* Royal Martinot — moteur de match : déplacements, frappes, service,
 * physique de la balle, arbitrage et intelligence artificielle.
 * Gère le simple (joueurs 0 et 1) et le double (joueurs 0..3,
 * équipe = index & 1).
 *
 * Unités : positions et vitesses en virgule fixe 1/64 de pixel (FP).
 * La hauteur de balle (z) utilise la même unité ; elle est dessinée en
 * décalant la balle vers le haut par rapport à son ombre. */
#include "game_int.h"
#include "app.h"
#include "rules.h"
#include "court.h"
#include "gfx.h"
#include "audio.h"
/* (3.14) PX en appel d'une routine rapide (fastmath.s), même résultat */
s16 __fastcall__ px6(s16 v);
#undef PX
#define PX(v) px6((s16)(v))

#pragma static-locals(on)

MatchCfg cfg;
u8 match_quit;
u8 st_points[2], st_aces[2], st_dfaults[2], st_winners[2], st_errors[2];
u8 st_first_in[2], st_first_tot[2], st_longest;
#pragma bss-name(push, "ZEROPAGE")   /* (3.27 : la RAM est pleine) */
u8 bnc_pend;                     /* (3.33) son du rebond à jouer (force + 1), à la trame logique suivante */
u16 st_vsum[2];                  /* somme des vitesses des premières balles (km/h - 80), par équipe */
#pragma bss-name(pop)
u8 st_canon[2], st_ctry[2];      /* services canon réussis, services A tentés (humains) */
u8 srv_canon;                    /* le dernier service est un service canon */
u8 tr_score, tr_total, tr_best;
u8 tr_ev, tr_done, tr_human_serves, tr_step, tr_target, tr_streak;
s16 ev_x, ev_y;
s16 feed_x, feed_y, feed_z, feed_tx, feed_ty, feed_px, feed_py;
u8 feed_T, feed_g, feed_spin, feed_px_set;
u8 crowd_timer, rp_pending, rp_done;
u8 last_shot, last_aim;
u8 pose_cache[4], flip_cache[4];
u8 tr_wait;   /* ((4.03b) non statique : mstart.c) */
u8 b_netcord;
u8 pause_cur;
u16 __fastcall__ pause_input(u16 unused);
u8 tgt_x, tgt_y;
/* IA adaptative : tendances observées des joueurs humains, par équipe */
u8 ad_l[2], ad_r[2], ad_net[2];   /* ((4.03b) non statiques : mstart.c) */
u8 ad_n[2];                      /* (3.47 : lu par home_a, aifast.s) */

/* ---------------- joueurs (non statiques : lus par les tests) ---------- */
u8 npl;                         /* 2 en simple, 4 en double */
s16 plx[4], ply[4];
u8 pl_state[4], pl_timer[4];        /* lus par poses_all (banque 3) */
static u8 pl_charge[4];
u8 pl_hit[4];
#pragma bss-name(push, "VRAMBUF")      /* (WRAM pleine) */
u8 pl_run[4];                   /* (3.45) frappe en course : vitesse récente (shots.c) */
u8 st_forced[2], hit_hard[2];   /* (3.47) fautes provoquées ; dernière frappe de l'équipe faite en difficulté (shots.c) */
u8 pl_ox[4], pl_oy[4];          /* (3.45) position de la trame précédente, unités de 4/64 px, octet bas (run_tick, aifast.s) */
static u8 ai_wait[4];           /* (3.46) l'ordinateur laisse passer une trame quand la balle arrive collée au corps */
#pragma bss-name(pop)
#pragma bss-name(push, "WBSS")
u8 pl_btn[4];                   /* bouton armé (lu par poses.s : revers coupé) */
#pragma bss-name(pop)
u8 pl_walk[4], pl_moving[4], pl_flip[4];
u8 ai_delay[4];                  /* lu par les tests */
/* compteur des trames logiques du match : les IA alternent sur lui, et
   non sur frame_cnt (trames affichées) ; en double, la logique tourne souvent
   une trame affichée sur deux : frame_cnt y avait toujours la même parité, et
   les joueurs d'indice pair (l'équipier CPU d'un joueur humain !) n'étaient
   jamais mis à jour pendant l'échange */
#pragma bss-name(push, "ZEROPAGE")
u8 ai_tick;
#pragma bss-name(pop)
#pragma zpsym("ai_tick")
u8 ai_net[4];                    /* (3.47 : lu par home_a, aifast.s) */
/* Fonctions utilitaires et calcul de trajectoire : banque fixe (gamefix.c),
   pour libérer la banque du moteur */
s16 mulfrac(s16 v, u8 k);
s16 iabs(s16 v);
s8 rnd_spread(u8 spread);
void set_msg(const char *a, const char *b, u8 t);
u16 __fastcall__ pt_msg_f(u16 unused);   /* ptmsg.c, banque 23 */
void launch(s16 tx, s16 ty, u8 T, u8 grav);
u16 __fastcall__ dead_hit(u16 p);   /* extra2.c */
void win_msg(void);
void hl_out(void);
void lob_cap(void);                /* banque fixe (gamefix.c) */
extern u8 band_hold;
#pragma zpsym("band_hold")
void match_fx(void);
void cer_watch(void);   /* cer.c, banque 13 */
u8 hit_margin;          /* (lu et réglé aussi par shot_select : angle du croisé court) */
s16 pcache_x[4], pcache_y[4];   /* prédictions IA en cache (3.32 : lues par predict_a, aifast.s) */
s8 ai_err[4];                          /* erreur d'anticipation tirée à chaque frappe */
static s16 ai_gx[4], ai_gy[4];         /* destination courante de l'IA (FP) */
u8 ai_x2;   /* (3.47 : lu par home_a, aifast.s) */                       /* 1 : pas de déplacement doublé */
u8 hit_stop;                           /* (3.65) gel de quelques trames après une frappe parfaite */
u8 hs_col;   /* (3.96 : aussi posée par cer_end, photo du point gagnant) */
#pragma bss-name(push, "WBSS")   /* (RAM interne pleine) */
u8 dr_p;                         /* (3.70) phase des rebonds avant le service (poses.s) */
static u8 dr_t, dr_n;
#pragma bss-name(pop)                      /* (3.69) couleur de la balle pendant le gel (rendue à la fin) */
/* (3.69) fin de l'effet du gel : écran à sa place, balle de sa couleur */
/* (3.71) tremblement de tout l'écran, court et sprites : mdraw.c (shk_t) */
extern u8 shk_t;
u16 __fastcall__ dq_party(u16 u);   /* (3.98) fête de victoire (dq.s, banque 12 depuis la 4.01) ; et la victime d'une disqualification tenue au sol */
#define win_party() ((u8)far_call(12, (void *)dq_party, 0))
static void hs_end(void) { hit_stop = 0; pal_buf[29] = hs_col; pal_dirty = 1; ppu_mask &= 0xFE; }   /* (3.96 : fin de la photo du point gagnant, en noir et blanc) */
u8 hit_now;                            /* une frappe a eu lieu dans cette trame (lu par mdraw.c) */
u8 pl_jump[4];                         /* smash sauté : trames de saut restantes */
static u8 rel_pad(u8 p, u8 pad);
extern u8 pose_now[4];                 /* poses de la trame (poses_all, banque 3) */
extern u8 dive_t[4], dive_f[4];        /* plongeon en cours (poses.s) */
/* séquences animées (banque 13, cer.c) */
extern u8 cer, pose_force[4];
void cer_entry(void); void cer_save(void); void cer_change(void); void cer_end(void);
void cer_tick(void); void cer_draw(void); void cer_front(void); void slot_tick(void);
void cer_pre(void); void cer_post(void); extern u8 cer_req;   /* tirage au sort (cer.c) */
void poses_all(void);
u8 hit_pass, hit_jump;                 /* dernière frappe : adversaire au filet, smash sauté */
u8 tired;                              /* fatigue de l'échange en cours, 0..10 */
u8 srv_slot[2];                 /* double : quel partenaire sert pour l'équipe */
#define ST_IDLE   0
#define ST_CHARGE 1
#define ST_SWING  2
#pragma bss-name(push, "VRAMBUF")       /* (3.38 : en RAM interne ; SAVETAIL garde l'album) */
u8 srv_stp;                          /* (3.18) trames du pas dans le court après le service */
#pragma bss-name(pop)
#define SRV_STEP_T 20                  /* (3.18) pas après le service : 10 trames en avant, 10 en arrière, */
#define SRV_STEP_V 32                  /* 32/64 px par trame (5 px, 70 cm), retour au point de départ */
#define ST_TOSS   3

/* ---------------- balle ----------------------------------------------- */
s16 bx, by, bz, bvx, bvy, bvz;
u8 bgrav, bspin, bounces, hitter, hitter_p, b_serve, b_vis, b_live;
s16 land_x, land_y;
u8 rally_hits;

/* ---------------- état du match ----------------------------------------- */
u8 ms, ms_timer, faults, paused;
u8 end_reason, pending_winner;
u8 hud_dirty, msg_timer;
char msg1[16], msg2[16];


/* surfaces : restitution et adhérence au rebond (sur 256) */
/* (4.00) écarts accentués : terre plus haute et plus lente, gazon plus bas et
   plus rapide, moquette entre le dur et le gazon (avant : presque un gazon) */
static const u8 surf_rest[6] = { 204, 142, 176, 166, 214, 116 };
static const u8 surf_fric[6] = { 192, 248, 226, 238, 170, 253 };
/* IA : vitesse (FP/trame), délai de réaction, dispersion, marge visée */
/* vitesses (FP/trame) ; ≤ 127 car doublées en double (ai_x2) */
/* réglages v2.3 : Normal rendu plus abordable (retour de test joueur) */
/* (3.16) 4e niveau, CHAMPION : plus rapide, plus précis, quasiment sans faute directe */
const u8 ai_speed[4]  = { 74, 86, 110, 132 };
static const u8 ai_react[4]  = { 22, 16, 6, 2 };
static const u8 ai_spread[4] = { 38, 26, 19, 12 };   /* (3.71 : Normal 30 -> 26, mieux séparé de Facile) */
static const u8 ai_margin[4] = { 28, 22, 11, 8 };
static const u8 ai_power[4]  = { 0, 4, 14, 20 };
/* (3.32) ai_guess : imprécision d'anticipation, dans aifast.s (ai_guess_t) */
#define AI_SAFE_M 8                     /* (3.46) marge ajoutée en difficulté */
#define AI_ATK_M 5                      /* marge retirée, bien placé */
#define AI_ATK_P 8                      /* puissance ajoutée, bien placé */
static const u8 ai_fault[4]  = { 3, 15, 31, 63 };   /* faute directe : 1 frappe sur 4 / 16 / 32 / 64 (3.46 : deux fois moins, sauf en Facile ; avant 4 / 8 / 16 / 32) */
#define HUMAN_SPEED 140

/* styles de jeu (CDC 10.2), indexés par char_style[] :
   équilibré, fond de court, puissance, filet, défensif, offensif, tactique, placement */
/* tables des styles : banque fixe (gfx.c), pour libérer la banque du moteur */
extern const s8 sty_pow[9], sty_margin[9], sty_spread[9];
extern const u8 sty_net[9], sty_lob[9], sty_drop[9], sty_slice[9], sty_deep[9];
/* tactique selon le score (ai_tactic, banque 3, une fois par point) */
extern s8 tac_pow[2], tac_margin[2];
extern u8 tac_net[2], tac_err[2], tac_safe[2];
void ai_tactic(void);


#define side_of(t) ((u8)(((t) & 1) ^ sc_swap))   /* 0 = bas, 1 = haut */

/* v * k / 256 en 16 bits (|v| < 2600) : évite la multiplication 32 bits */



/* joueur au service et receveur (simple : index = équipe) */
static u8 server_p(void)
{
    u8 t = sc_server;
    return (u8)(cfg.doubles ? t + 2 * srv_slot[t] : t);
}
static u8 receiver_p(void)
{
    u8 t = (u8)(sc_server ^ 1);
    /* double : le partenaire 0 reçoit côté égalité, le 2 côté avantage */
    return (u8)(cfg.doubles ? t + 2 * rules_ad_side() : t);
}

/* ====================================================================== */
/* Lancement de la balle : atteindre (tx, ty) en T trames                  */
/* ====================================================================== */

/* ====================================================================== */
/* Fin d'échange                                                           */
/* ====================================================================== */
/* Repères du ralenti : fonctions et données en banque 15
   (highlight.c) ; le premier rebond de chaque balle est noté ici */
extern u16 hl_bf, rp_seq;
extern u8 hl_bi, hl_bx, hl_by, hl_bin, hl_bok, hl_w, hl_sok, hl_sbok;
extern const char *hl_ptxt;
extern u8 hl_spd, hl_srv, st_vmax[2], st_vmaxp[2];
extern u8 car_srv, car_spd;   /* carrière (career.c) */
void hl_ace_msg(void);
/* coup gagnant (2.84) : un seul bip bref (le carillon montant, répété à
   chaque point, était entêtant) ; (3.24) aigu, le bip grave étant celui de
   la balle dehors (inversés à la demande) ; ici, en banque 0 (banque fixe
   pleine) */
/* sfx_point : avec la fin de point_over, banque 28 (ptover.c, 3.43) */
void hl_canon_msg(void);   /* (3.22) extra2.c : « SERVICE CANON » et sa vitesse */
void hl_serve(void);
void court_post(void);
void band_draw(void);
u16 __fastcall__ hl_point_ev(u16 ev);
extern u8 rp_head;
u16 __fastcall__ hl_hit(u16 pk);
void hl_select(void);
#define HL_HIT(p, k) far_call(BANK_HL, (void *)hl_hit, (u16)((p) | ((k) << 8)))
#define HL_SELECT(w, t) { hl_w = (w); hl_ptxt = (t); bank_call(BANK_HL, hl_select); }   /* (t en RAM : msg1) */
extern u8 sc_crit;               /* balles de set et de match (rules_far.c) */
extern u8 hl_quick;              /* balle proche de la ligne (highlight.c) */
u16 __fastcall__ mk_set_f(u16 a);     /* (3.05, mkset.c) */
u16 __fastcall__ bdist_fin_f(u16 u);   /* (3.19, palbank.c) */
u16 __fastcall__ cds_point_f(u16 w);   /* (3.34, cds.c, banque 26) */
void cds_reset(void);
u16 __fastcall__ ump_point_f(u16 r);   /* (3.37, ump.c, banque 7) l'arbitre vivant */
u16 __fastcall__ ump_serve_f(u16 sp);
void ump_reset(void);
void rain_reset(void);
void skin_fix(void);   /* (3.73) banque 9 (rain.c) */
void chal_reset(void);                 /* (3.41, chal.c, banque 24) juge de ligne, contestation */
u16 __fastcall__ chal_judge_f(u16 xy);
u16 __fastcall__ chal_open_f(u16 t);
u16 __fastcall__ chal_tick_f(u16 a);
extern u8 ch_st, ch_bad, ang_w;
u16 __fastcall__ bdist_f(u16 a);        /* (palbank.c) distance de la balle à la ligne, position exacte */
/* (3.47) le juge de ligne ne se trompe que sur une balle bonne qui touche la
   ligne ou tombe à moins de 14 cm (un pixel) : chal_judge_f (pixels entiers)
   la retenait jusqu'à 2 px, 28 cm ; distance exacte calculée seulement
   quand il a décidé de se tromper (rare : une balle près de la ligne sur six) */
static u8 judge_near(void)
{
    u16 d = (u16)far_call(BANK_PICK, (void *)bdist_f, 12);   /* (échange : balle dedans, camp du receveur) */
    u8 k = (u8)(d >> 14);
    if (k == 2 || (k == 3 && ((d & 0x400) || (d & 0x3FF) < 14))) return 1;
    ch_bad = 0;
    return 0;
}
u16 __fastcall__ dead_f(u16 pp);   /* (4.00 : par mash.c, banque 24 : martèlement, délai) (3.98) coup de raquette à l'adversaire, sinon balle faute renvoyée (dq.s) */
u16 __fastcall__ ump_dead_f(u16 u);   /* (3.38) coup de colère */
extern u8 ump_loud, ang_t, ang_p, pen_pend;
extern u16 tv_idle;
u16 __fastcall__ point_tail_f(u16 a);
u16 __fastcall__ rcv_free_f(u16 a);   /* (3.56) chal.c */   /* (3.43, ptover.c, banque 28) */
void point_over(u8 winner, u8 reason)   /* (3.43 : aussi appelé par ball_update, aifast.s) */
{
    /* reason : 0 normal, 1 faute adverse (filet/dehors), 2 coup gagnant */
    if (ms != MS_RALLY && ms != MS_TOSS) return;
    ms = MS_DEAD;
    ms_timer = 80;
    b_live = 0;
    end_reason = END_POINT;
    ump_arm = (u8)(reason == 1);     /* faute adverse (dehors, filet) : bras tendu */
    pending_winner = winner;
    ++st_points[winner];
    if (rally_hits > st_longest) st_longest = rally_hits;
    far_call(BANK_PICK, (void *)bdist_fin_f, 0);   /* (3.19) distance du dernier rebond à la ligne (hl_bd) */
    /* (3.43 : plus de « BALLE LONGUE / DE 23 CM » : l'annonce reste DEHORS ;
       la distance n'est montrée qu'au zoom des ralentis) */
    if (cfg.mode != GM_MATCH) {
        if (winner == 1) { tr_ev = TEV_MISS; bank_call(BANK_TRAIN, train_event); }
        end_reason = END_FAULT;
        ms_timer = 40;
        return;
    }
    /* (3.43) la suite (arbitre, statistiques, annonces, ralenti, contestation) :
       banque 28 (ptover.c), pour libérer la banque du moteur */
    far_call(29, (void *)point_tail_f, (u16)(winner | ((u16)reason << 8)));
}

/* (3.38) point de pénalité : pen.c (banque 22 depuis la 4.00 : jeu de pénalité, disqualification) */
u16 __fastcall__ pen_apply_f(u16 f);

extern const char s_filet[];   /* (4.03c) « AU FILET », aifast.s (même banque) */
void serve_fault(const char *why)
{
    ms = MS_DEAD;
    ms_timer = 60;
    b_live = 0;
    ump_arm = 1;
    sfx_svfault();       /* service faux : bip du juge électronique et « Fault! » */
    if (faults == 0) {   /* (à l'entraînement, toujours : faults ne passe à 1 qu'en match) */
        end_reason = END_FAULT;
        set_msg("FAUTE.", why, 55);
        if (cfg.mode == GM_TRAIN) { tr_ev = TEV_SERVE_FAULT; bank_call(BANK_TRAIN, train_event); }
    } else {
        ++st_dfaults[sc_server];
        set_msg("DOUBLE FAUTE", "", 70);
        end_reason = END_POINT;
        pending_winner = (u8)(sc_server ^ 1);
        ++st_points[pending_winner];
    }
}

/* ====================================================================== */
/* Rebond et arbitrage                                                     */
/* ====================================================================== */
/* carré de service et point de contact du rebond : banque 20 (train.c ;
   place en banque 0) */
u16 __fastcall__ srv_box(u16 unused);
u16 __fastcall__ srv_pick_f(u16 a);   /* (2.97, extra2.c) */
u16 __fastcall__ srv_walk_f(u16 p);
u16 __fastcall__ srv_choose_f(u16 p);   /* (3.00, extra2.c) */
void bounce_fix(void);
void perf_adj(void);
u16 __fastcall__ bounce_f(u16 f);   /* rebond : son (extra2.c) */
u16 __fastcall__ hit_snd_f(u16 w);  /* impact : son (extra2.c) */
static u8 in_service_box(void) { return (u8)far_call(BANK_TRAIN, (void *)srv_box, 0); }

extern u8 st_lim[2], st_close;
extern u16 hl_bd;
void ball_bounce(void)
{
    u8 half, recv = (u8)(hitter ^ 1);
    u8 rest = surf_rest[cfg.surface], fric = surf_fric[cfg.surface];
    s16 x, y;
    s16 l = cfg.doubles ? IN_DL : IN_SL, r = cfg.doubles ? IN_DR : IN_SR;   /* (ligne comprise) */
    bank_call(BANK_TRAIN, bounce_fix);   /* balle ramenée au point de contact : jugée là où elle touche le sol */
    half = (u8)(PX(by) < NET_Y ? 1 : 0);
    x = PX(bx); y = PX(by);

    if (bspin == SPIN_TOP)   { rest = (u8)(rest + 32); if (fric < 240) fric += 12; }   /* (3.47 : +24 -> +32, rebond plus haut) */
    if (bspin == SPIN_SLICE) { rest = (u8)(rest - 52); if (fric < 248) fric += 6; }  /* (3.47 : -46 -> -52, et la balle fuse : moins freinée) */
    if (bspin == SPIN_DROP) { rest >>= 1; fric >>= 1; }   /* amortie : rebond bas, balle freinée */
    if (cfg.cond == COND_RAIN) { rest = (u8)(rest - 20); if (fric < 248) fric += 6; }  /* court glissant */
    bvz = mulfrac(-bvz, rest);
    lob_cap();                        /* (lob : rebond plafonné, gamefix.c) */
    bvx = mulfrac(bvx, fric);
    bvy = mulfrac(bvy, fric);
    bz = 0;
    if (b_vis) bnc_pend = (u8)(bvz < 64 ? 1 : bvz < 128 ? 2 : bvz < 160 ? 3 : 4);   /* rebond : poc et volume selon sa force (extra2.c) ; (3.33) joué à la trame logique suivante : la trame du rebond est la plus chargée (calcul du rebond, poussière, public) */

    if (!b_live) { ++bounces; return; }

    if (bounces == 0) {
        /* repère du ralenti : premier rebond de cette balle */
        hl_bi = rp_head; hl_bf = rp_seq; hl_bx = (u8)x; hl_by = (u8)y; hl_bok = 1;
        hl_bin = (u8)(half == side_of(recv) && (b_serve ? in_service_box() : !(x < l || x > r || y < IN_TOP || y > IN_BOT)));
        /* (3.18) distance à la ligne, pour le zoom (3.19 : position exacte
           et drapeaux seulement ; calcul à la fin du point, bdist_fin_f) */
        hl_bd = (u16)(((u8)bx & 63) | ((u16)((u8)by & 63) << 6) | ((u16)((b_serve ? 2 | ((side_of(hitter) == 0) == (rules_ad_side() == 0)) : 0) | (hl_bin << 2) | ((half == side_of(recv)) << 3)) << 12));
        if (half != side_of(recv)) {
            /* la balle n'a pas passé le filet */
            if (b_serve) { serve_fault(s_filet); return; }
            point_over(recv, 1);
            ++bounces;
            return;
        }
        if (b_serve) {
            if (!in_service_box()) { serve_fault(""); ++bounces; return; }
            if (b_netcord) {
                /* service qui touche le filet et tombe dans le carré : à remettre */
                ms = MS_DEAD; ms_timer = 50; b_live = 0; end_reason = END_LET;
                set_msg("LET.", "À REMETTRE", 50);
                sfx_let();
                ++bounces;
                return;
            }
            if (faults == 0) ++st_first_in[hitter];
            if (cfg.mode == GM_TRAIN) {
                ev_x = x; ev_y = y;
                tr_ev = TEV_SERVE_IN; bank_call(BANK_TRAIN, train_event);
                ms = MS_DEAD; ms_timer = 50; b_live = 0; end_reason = END_FAULT;
                ++bounces;
                return;
            }
        } else if (!hl_bin) {   /* (3.32 : ici, camp du receveur et pas un service : hl_bin = balle dedans, déjà calculé ; les comparaisons 16 bits coûtaient cher à chaque rebond) */
            set_msg("DEHORS", "", 50);
            if (cfg.mode == GM_TRAIN && hitter == 0) {
                tr_ev = TEV_LAND_OUT; bank_call(BANK_TRAIN, train_event);
                ms = MS_DEAD; ms_timer = 40; b_live = 0; end_reason = END_FAULT;
                ++bounces;
                return;
            }
            point_over(recv, 1);
            ++bounces;
            return;
        } else if (cfg.mode == GM_MATCH && far_call(BANK_CHALJ, (void *)chal_judge_f, (u16)((u8)x | ((u16)(u8)y << 8))) && judge_near()) {
            /* (3.41) le juge de ligne se trompe : balle bonne annoncée dehors */
            set_msg("DEHORS", "", 50);
            point_over(recv, 1);
            ++bounces;
            return;
        } else if (cfg.mode == GM_TRAIN && hitter == 0) {
            /* entraînement : balle bonne ; l'exercice attribue les points */
            ev_x = x; ev_y = y;
            tr_ev = TEV_LAND_IN; bank_call(BANK_TRAIN, train_event);
            if (cfg.ex != EX_STATIC) {
                ms = MS_DEAD; ms_timer = 40; b_live = 0; end_reason = END_FAULT;
                ++bounces;
                return;
            }
        }
        ++bounces;
        return;
    }
    /* deuxième rebond : le frappeur gagne le point */
    point_over(hitter, (u8)(rally_hits >= 1 ? 2 : 0));
    ++bounces;
}

/* ball_update : en assembleur (aifast.s, banque 0 ; 3.43) */
void ball_update(void);

/* ====================================================================== */
/* Frappes                                                                 */
/* ====================================================================== */
/* can_hit : banque fixe (gamefix.c) */
u8 can_hit(u8 p);
/* nom d'équipe sur 4 lettres : banque fixe (gamefix.c) */
void team_name(u8 t, char *out);
u8 recap_pend, brk_pend;          /* récapitulatif du score à afficher / fin de set */
/* récapitulatif du score (score_line, score_recap) : banque 30 (extra2.c) */
void score_recap(void);
extern u8 hl_mode;                 /* 1 : gros plan, 2 : zoom en cours (highlight.c) */
void hl_tick(void);
#define score_recap() bank_call(BANK_X2, score_recap)   /* (extra2.c) */

u16 __fastcall__ serve_fb(u16 vz);   /* (play2.c, banque 29) */
u16 __fastcall__ ai_choose_f(u16 a);  /* (3.02, play2.c) */
/* (3.03) Pas vers la balle : la frappe part jusqu'à 22 px du centre du
   joueur, mais la raquette n'atteint qu'environ 14 px. Quand la balle arrive
   vers lui (moins de 40 px en profondeur) et passera entre 17 et 26 px sur le
   côté, le joueur glisse de 2 px par trame vers elle (s'arrêtant à 15 ou 16 px
   d'écart). Ni pendant un plongeon ni en l'air. (3.11 : dans le moteur, sans
   changement de banque : appelé à chaque trame, il coûtait cher en double ;
   x2 : IA de double, une trame sur deux, pas de 4 px.) */
void __fastcall__ step_to_a(u8 a);   /* (3.32) pas vers la balle : aifast.s (banque 0), a = p | (x2 << 7) */
u16 __fastcall__ venue_pal_f(u16 cond); void decor_tick(void);   /* extra2.c */             /* banque 13 (shots.c) */

/* pad : directions maintenues ; btn : PAD_A ou PAD_B ; power 0..32 */
static void do_hit(u8 p, u8 pad, u8 btn, u8 power, u8 spread)
{
    u8 t = (u8)(p & 1);
    u8 side = side_of(t);
    s8 dir = side ? 1 : -1;          /* vers l'adversaire en y */
    s16 depth, tx, ty, dist, dx;
    u8 speed, grav, T;
    s16 l = cfg.doubles ? DBL_L : SGL_L, r = cfg.doubles ? DBL_R : SGL_R;

    dx = PX(bx) - PX(plx[p]);

    /* choix du coup (smash, lob, amortie, coupé, à plat, croisé court,
       lifté, volée), frappe parfaite et fatigue : banque 3 (shot_select) */
    /* (3.47) frappe en difficulté (statistique des fautes provoquées, même
       classement que tools/equiv/endsim.mjs) : plongeon, balle collée (moins
       de 3 px) ou en extension (plus de 14), en course, ou balle reçue rapide
       (sh_speed : encore la vitesse du coup précédent) */
    T = (u8)(dx < 0 ? -dx : dx);
    hit_hard[t] = (u8)((dive_t[p] || T < 3 || T > 14 || pl_run[p] > 43 || sh_speed >= 60) | (dx < 0 ? 2 : 0));   /* (bit 1 : revers, pour le point faible) */
    sh_p = p; sh_pad = pad; sh_btn = btn; sh_power = power; sh_spread = spread; sh_dx = dx;
    bank_call(BANK_SWAP, shot_select);
    bank_call(15, perf_adj);   /* (3.71) frappe parfaite : profondeur et angle ; (3.75) balle lourde (dq.s, banque 15 ; 3.98 : en assembleur) */
    depth = sh_depth; speed = sh_speed; grav = sh_grav; spread = sh_spread; power = sh_power;
    last_aim = (u8)(pad & (PAD_LEFT | PAD_RIGHT));

    /* direction : croix gauche/droite, sinon croisé naturel */
    if (pad & PAD_LEFT) tx = l + hit_margin;
    else if (pad & PAD_RIGHT) tx = r - hit_margin;
    else tx = CENTER_X + ((CENTER_X - PX(plx[p])) >> 1);
    if (depth < 30 && !(pad & (PAD_LEFT | PAD_RIGHT))) tx = PX(plx[p]);
    /* croisé court : près de la ligne de côté (croisé, sauf direction) */
    if (last_shot == SH_SHORT || sh_short)
        tx = ((pad & PAD_LEFT) || (!(pad & PAD_RIGHT) && PX(plx[p]) > CENTER_X)) ? l + hit_margin : r - hit_margin;   /* angle : shot_select */
    spread = (u8)(spread + (power >> 2));
    if (spread > 100) spread = 100;
    tx += rnd_spread(spread);
    ty = NET_Y + dir * (depth + (rnd_spread((u8)(spread >> 1))));

    dist = iabs(ty - PX(by)) + (iabs(tx - PX(bx)) >> 2);
    dist = (dist * 16) / speed;
    if (dist > 200) dist = 200;
    T = (u8)dist;
    if (T < 14) T = 14;

    /* passing : un adversaire est au filet au moment de la frappe */
    hit_pass = (u8)(iabs(PX(ply[t ^ 1]) - NET_Y) < 40 || (npl == 4 && iabs(PX(ply[(t ^ 1) + 2]) - NET_Y) < 40));
    hitter = t;
    hitter_p = p;
    hit_now = 1;
    b_serve = 0;
    HL_HIT(p, (u8)(dive_t[p] ? 4 : last_shot == SH_SMASH ? 1 : dx < 0 ? 3 : 0));   /* 4 plongeon, 1 smash, 3 revers (balle à gauche du joueur), 0 coup droit */
    ++rally_hits;
    pl_hit[p] = 1;
    pl_flip[p] = (u8)(dx < 0);
    launch(tx, ty, T, grav);
    if (hit_perf) { sfx_perfect(); hit_stop = 3; hs_col = pal_buf[29]; pal_buf[29] = 0x30; pal_dirty = 1; shk_t = 4; }   /* (3.69) gel avec effet : balle blanche, écran qui tremble (3.71 : tout l'écran, 4 trames, mdraw.c) */ else far_call(BANK_X2, (void *)hit_snd_f, (u16)((power >> 3) | ((u16)(bspin == SPIN_DROP ? SH_DROP : last_shot) << 8)));   /* impact selon le coup et sa puissance (extra2.c ; 3.71 : l'amortie haute, smash amorti, sonne comme l'amortie) */
    /* IA adaptative : on note les habitudes des joueurs humains */
    if (cfg.ctrl[p] != CTRL_CPU && ad_n[t] < 250) {
        ++ad_n[t];
        if (tx < CENTER_X - 18) ++ad_l[t];
        else if (tx > CENTER_X + 18) ++ad_r[t];
        if (iabs(PX(ply[p]) - NET_Y) < 50) ++ad_net[t];
    }
    /* les adversaires IA réagissent après un délai */
    ai_delay[t ^ 1] = ai_react[cfg.level[t ^ 1]];
    /* partenaire : 2 trames de plus, pour que les deux IA ne calculent pas
       leur trajectoire dans la même trame */
    if (npl == 4) ai_delay[(t ^ 1) + 2] = (u8)(ai_react[cfg.level[(t ^ 1) + 2]] + 2);
    pcache_y[0] = pcache_y[1] = pcache_y[2] = pcache_y[3] = 0x7FFF;
    ai_gy[0] = ai_gy[1] = ai_gy[2] = ai_gy[3] = 0x7FFF;
}

/* ====================================================================== */
/* Service                                                                 */
/* ====================================================================== */
static const u8 rcv_deep[6] = { 6, 10, 8, 10, 6, 10 };   /* (3.31) recul du receveur en première balle : terre, gazon, dur, moquette, sable, glace */
static s16 base_y(u8 side, s8 off) { return (side == 0 ? BOT_BASE + off : TOP_BASE - off) * FP; }
static s16 net_y(u8 side) { return (side == 0 ? NET_Y + 34 : NET_Y - 30) * FP; }

static void place_for_serve(void)
{
    u8 srv = sc_server, rcv = (u8)(srv ^ 1);
    u8 sp = server_p(), rp = receiver_p();
    u8 ss = side_of(srv), rs = side_of(rcv);
    u8 ad = rules_ad_side();
    u8 left = (u8)((ss == 0) == (ad == 0));     /* carré visé à gauche ? */
    u8 i;
    dr_t = 0; dr_n = (u8)(1 + (frame_cnt & 3));   /* (3.70) nombre de rebonds avant ce service */
    srv_stp = 0;
    bank_call(BANK_EXTRAS, ai_tactic);          /* tactique du CPU selon le score */
    plx[sp] = (left ? CENTER_X + 22 : CENTER_X - 22) * FP;
    /* serveur juste derrière la ligne de fond ; en haut, le sprite se dessine
       au-dessus des pieds : 2 px de recul suffisent (8 px en bas) */
    ply[sp] = ss ? (TOP_BASE - 2) * FP : base_y(0, 3);   /* (3.31 : en bas, 3 px et non plus 8 : les pieds contre la ligne, comme en haut) */
    plx[rp] = (left ? CENTER_X - 46 : CENTER_X + 46) * FP;
    far_call(BANK_X2, (void *)srv_pick_f, (u16)(sp | (left << 8)));   /* (2.97) place variée du serveur ordinateur ; (3.88) relanceur qui a lu le service (extra2.c) */
    /* (3.31) receveur : sur première balle, environ 1 m derrière la ligne
       (8 px ; 10 sur surface rapide, 6 sur terre battue et sable) ; sur
       seconde balle, il avance contre la ligne (2 px ; avant : toujours 2) */
    ply[rp] = base_y(rs, (s8)(faults ? 2 : rcv_deep[cfg.surface]));
    if (npl == 4) {
        /* partenaire du serveur au filet, partenaire du receveur à la ligne de service */
        u8 sm = (u8)(sp ^ 2), rm = (u8)(rp ^ 2);
        plx[sm] = (left ? CENTER_X - 34 : CENTER_X + 34) * FP;
        ply[sm] = net_y(ss);
        plx[rm] = (left ? CENTER_X + 40 : CENTER_X - 40) * FP;
        ply[rm] = (rs == 0 ? BOT_SERV + 4 : TOP_SERV - 4) * FP;
    }
    for (i = 0; i < 4; ++i) {
        pl_state[i] = ST_IDLE;
        pl_charge[i] = 0;
        ai_net[i] = 0;
        pl_jump[i] = 0;
        dive_t[i] = 0;
    }
    if (npl == 4) { ai_net[sp ^ 2] = 1; }
    /* style « filet » : montée systématique derrière le service */
    for (i = 0; i < npl; ++i)
        if (cfg.ctrl[i] == CTRL_CPU && i == sp && rand8() < sty_net[char_style[cfg.chr[i]]] && sty_net[char_style[cfg.chr[i]]] > 150)
            ai_net[i] = 1;
    if (cfg.mode == GM_TRAIN) {
        /* le lanceur de balles est invisible, en haut ; volée : joueur au filet */
        plx[1] = CENTER_X * FP; ply[1] = (TOP_BASE - 4) * FP;
        if (feed_px_set) { plx[0] = feed_px; ply[0] = feed_py; }
    }
    b_vis = 0;
    b_live = 0;
    b_netcord = 0;
    rally_hits = 0;
    ms = MS_SERVE;
    ms_timer = (u8)(30 + (rand8() & 63));   /* (3.28) ordinateur au service : délai au hasard, 0,5 à 1,5 s (avant : 40 à 71 trames) */
    if (cfg.mode == GM_TRAIN) ms_timer = 45;
    hud_dirty = 1;
}

extern u8 spn, split_c; u16 __fastcall__ dign_go(u16 p);
u16 __fastcall__ spoon_f(u16 a);   /* (4.03b) armé de la cuillère (spoon.s, banque 2) */   /* (4.03) dign.s, banque 24 */
static void toss(u8 p)
{
    tv_idle = 0;   /* (3.37) */
    bx = plx[p] + 5 * FP;
    by = ply[p];
    bz = 18 * FP;
    bvx = bvy = 0;
    bvz = 172;          /* lancer plus haut : sommet ~56 px */
    bgrav = 6;
    b_vis = 1;
    b_live = 0;
    pl_state[p] = ST_TOSS;
    ms = MS_TOSS;
    sfx_toss();
}

/* frappe de service ; quality : 0 parfait .. grand = mauvais */
static void serve_hit(u8 p, u8 pad, u8 btn, u8 quality, u8 spread)
{
    u8 t = (u8)(p & 1);
    u8 ss = side_of(t);
    u8 ad = rules_ad_side();
    u8 left = (u8)((ss == 0) == (ad == 0));
    s16 tx, ty, dist;
    u8 speed, grav, T;
    s8 dir = ss ? 1 : -1;

    srv_canon = 0;
    if (btn == PAD_B) { speed = 44; grav = 7; bspin = SPIN_SLICE; }
    else if (btn & PAD_B) { speed = 34; grav = 5; bspin = SPIN_DROP; quality = 0; bz = 10 * FP; if (cfg.mode == GM_MATCH) spn |= 0x80; }   /* ((4.03) une par jeu de service : spn, dign.c) */   /* (4.00) A + B : service à la cuillère, par en dessous, court et lent */
    else {
        speed = 64; grav = 9; bspin = SPIN_FLAT; spread += 4;
        if (cfg.ctrl[p] != CTRL_CPU) ++st_ctry[t];
        /* SERVICE CANON : frappe A pile au sommet du lancer (quality 0 : les
           2 trames où |vz| < 8). Le CPU Expert le réussit une fois sur deux
           quand il frappe au sommet ; Facile et Normal jamais */
        if (!quality && (cfg.ctrl[p] != CTRL_CPU || (cfg.level[p] >= 2 && (rand8() & 1)))) {
            srv_canon = 1; speed = 96; grav = 12;     /* +50 % */
            spread = (u8)(faults ? 6 : 1);    /* 2e balle : un peu plus risqué */
            ++st_canon[t];
        }
    }
    if (sc_balls & 0x30) speed += speed >> 4;   /* (3.49) balles neuves, 2 jeux : service un peu plus rapide (+6 %) */
    spread = (u8)(spread + quality);
    /* croix : extérieur / au T */
    if (left) tx = (pad & PAD_LEFT) ? SGL_L + 8 : (pad & PAD_RIGHT) ? CENTER_X - 6 : CENTER_X - 26;
    else      tx = (pad & PAD_RIGHT) ? SGL_R - 8 : (pad & PAD_LEFT) ? CENTER_X + 6 : CENTER_X + 26;
    tx += rnd_spread(spread);
    /* (3.00) profondeur (ligne de service à 45 px du filet) : HAUT (vers
       l'adversaire) long, sur la ligne, risqué ; rien : milieu du carré ;
       BAS : court, près du filet */
    t = rel_pad(p, pad);
    ty = NET_Y + dir * ((bspin == SPIN_DROP ? 12 : t & PAD_UP ? 42 : t & PAD_DOWN ? 24 : 33) + rnd_spread((u8)(spread >> 1)) + (quality >> 1));
    t = (u8)(p & 1);
    dist = iabs(ty - PX(by)) + (iabs(tx - PX(bx)) >> 2);
    T = (u8)((dist * 16) / speed);
    if (T < 14) T = 14;
    hitter = t;
    hitter_p = p;
    b_serve = 1;
    rally_hits = 1;
    HL_HIT(p, 2 | 0x80);            /* (service : début du point, bit 7) */
    if (faults == 0) ++st_first_tot[t];
    launch(tx, ty, T, grav);
    if (!p) speed += car_srv;          /* carrière : service */
    hl_spd = speed; hl_srv = p;     /* vitesse du service : km/h (annoncés sur un ace) et record du match, highlight.c */
    ai_delay[t ^ 1] = ai_react[cfg.level[t ^ 1]];   /* (4.01 : avant hl_serve, qui l'allonge sur une cuillère surprise : svread.s) */
    if (npl == 4) ai_delay[(t ^ 1) + 2] = ai_react[cfg.level[(t ^ 1) + 2]];
    bank_call(BANK_HL, hl_serve);
    if (faults == 0) st_vsum[t] += hl_spd;   /* (3.27) vitesse moyenne des premières balles (graphique du bandeau) */
    ms = MS_RALLY;
    pl_state[p] = ST_SWING;
    pl_timer[p] = 12;
    srv_stp = SRV_STEP_T;            /* (3.18) puis un pas dans le court */
    if (srv_canon) { sfx_canon(); bank_call(BANK_X2, hl_canon_msg); }   /* (3.22 : avec sa vitesse) */
    else far_call(BANK_X2, (void *)hit_snd_f, (u16)((btn == PAD_A ? 3 : 1) | (8 << 8)));   /* service */
    pcache_y[0] = pcache_y[1] = pcache_y[2] = pcache_y[3] = 0x7FFF;
    ai_gy[0] = ai_gy[1] = ai_gy[2] = ai_gy[3] = 0x7FFF;
}

/* ====================================================================== */
/* Déplacements                                                            */
/* ====================================================================== */
/* déplacement vers (tx, ty) : en assembleur, banque fixe (src/fastmove.s) */
void move_toward(u8 p, s16 tx, s16 ty, u8 speed);

/* clamp_player : bornes du joueur (x de 48 à 208 px, y de son côté du
   filet, serveur derrière sa ligne de fond pendant la mise en place) ; en
   assembleur depuis la 3.12 (fastmath.s) */
void __fastcall__ clamp_player(u8 p);

/* ====================================================================== */
/* Plongeon : une balle qui arrive trop loin sur le côté     */
/* (24 à 40 px environ) peut être rattrapée en plongeant. Le plongeon part  */
/* AVANT la frappe ; la frappe part en vol, dès que la raquette atteint la  */
/* balle : un sauvetage, plus lent, plus haut et moins précis. Le vol, la   */
/* chute et le relevé sont animés par poses.s (dive_t de 42 à 0).           */
/* ====================================================================== */
/* décision et départ du plongeon : dive_try (banque 13, shots.c) ;
   entrées sh_p, sh_pad (0 : joueur humain, au lâcher du bouton ; $FF : IA),
   sortie sh_short = 1 si le plongeon part */
void dive_try(void);
extern u8 sh_p, sh_pad, sh_short;
/* frappe en vol : lob de sauvetage, sans puissance, peu précis */
static void dive_hit(u8 p)
{
    hit_margin = 16;
    do_hit(p, PAD_UP, PAD_B, 0, 24);
}

/* ====================================================================== */
/* Contrôle humain                                                         */
/* ====================================================================== */
static void human_update(u8 p, u8 pad, u8 pressed)
{
    s16 sp = HUMAN_SPEED + car_spd - (s16)((tired << 1) + tired);   /* fatigue : jusqu'à -21 % ; carrière : +2 par cran (car_spd ne vaut que pour le joueur 1) */
    s16 nx = plx[p], ny = ply[p];
    u8 st = pl_state[p];

    if (ms == MS_SERVE && p == server_p()) {
        if (spn & 0x40) return;   /* (4.03) bulle de la cuillère affichée */
        if (pressed & (PAD_A | PAD_B)) { if (!band_hold && !ump_loud) toss(p); return; }   /* (3.37 : pas pendant l'annonce SILENCE) */   /* (bandeau affiché : l'appui le ferme seulement) */
        if (pad & PAD_LEFT) plx[p] -= 64;
        if (pad & PAD_RIGHT) plx[p] += 64;
        {
            /* rester du bon côté du centre */
            u8 left = (u8)((side_of(p) == 0) == (rules_ad_side() == 0));
            if (left && plx[p] < (CENTER_X + 4) * FP) plx[p] = (CENTER_X + 4) * FP;
            if (left && plx[p] > (SGL_R + 10) * FP) plx[p] = (SGL_R + 10) * FP;
            if (!left && plx[p] > (CENTER_X - 4) * FP) plx[p] = (CENTER_X - 4) * FP;
            if (!left && plx[p] < (SGL_L - 10) * FP) plx[p] = (SGL_L - 10) * FP;
        }
        pl_moving[p] = (u8)((pad & (PAD_LEFT | PAD_RIGHT)) != 0);
        return;
    }
    if (ms == MS_TOSS && p == server_p()) {
        if ((pad & (PAD_A | PAD_B)) == (PAD_A | PAD_B) && bvz > 148) {
            if (spn & 0x80) { b_vis = 0; ms = MS_SERVE; pl_state[p] = ST_IDLE; far_call(24, (void *)dign_go, p); return; }   /* (4.03) déjà jouée dans ce jeu : pas de service, la bulle (dign.s) */
            far_call(2, (void *)spoon_f, p | 0x200); return;   /* (4.03b) il rattrape la balle, raquette basse : la cuillère part une dizaine de trames plus tard (spoon.s, boucle des joueurs) */
        }   /* (4.00) A + B au lancer (à 4 trames près) : service à la cuillère */
        if (pressed & (PAD_A | PAD_B)) {
            s16 q = iabs(bvz) >> 3;          /* 0 au sommet du lancer */
            if (cfg.mode == GM_TRAIN && (pressed & PAD_A)) far_call(BANK_PICK, (void *)serve_fb, (u16)bvz);   /* entraînement : timing */
            serve_hit(p, pad, (u8)(pressed & PAD_A ? PAD_A : PAD_B), (u8)(q > 20 ? 20 : q), 3);
        }
        return;
    }
    /* (3.56) avant le service, placement libre dans son camp ; service
       touché ou repris de volée par l'équipe qui reçoit : point au serveur
       (rcv_free_f, chal.c, banque 24) */
    {
        u8 r = (u8)far_call(BANK_CHAL, (void *)rcv_free_f, (u16)(p | (pad << 8)));
        if (r == 1) return;
        if (r) { point_over(hitter, 1); return; }
    }

    /* plongeon, décidé au lâcher du bouton : joueur bien placé, frappe
       normale ; balle trop loin sur le côté, plongeon (dive_try) */
    if (st == ST_CHARGE && !(pad & pl_btn[p])) {
        sh_p = p; sh_pad = 0;
        bank_call(BANK_SWAP, dive_try);
        if (sh_short) return;
    }
    /* frappe : appui = armer (la puissance monte), relâcher = frapper */
    if (st == ST_IDLE && (pressed & (PAD_A | PAD_B))) {
        pl_state[p] = st = ST_CHARGE;
        pl_btn[p] = (u8)(pressed & PAD_A ? PAD_A : PAD_B);
        pl_charge[p] = 0;
        pl_hit[p] = 0;
    }
    if (st == ST_CHARGE) {
        if (pad & pl_btn[p]) { if (pl_charge[p] < 32) ++pl_charge[p]; }
        else { pl_state[p] = st = ST_SWING; pl_timer[p] = 14; sfx_swing(); }
        sp = HUMAN_SPEED / 2;
    }
    if ((st == ST_CHARGE || (st == ST_SWING && pl_timer[p] > 4)) && !pl_hit[p] && can_hit(p)) {
        /* frappe partie dans les 3 premières trames du geste : bouton relâché
           juste avant l'arrivée de la balle (condition de la frappe parfaite) */
        swing_early = (u8)(st == ST_SWING ? pl_timer[p] : 0);   /* 0 : encore armé */
        do_hit(p, rel_pad(p, pad), pl_btn[p], pl_charge[p], 3);   /* HAUT/BAS relatifs au joueur */
        pl_state[p] = ST_SWING;
        pl_timer[p] = 10;
    }
    /* balle faute renvoyée quand même, hors jeu (train.c) */
    /* (4.00) à chaque trame du point mort : chaque appui compte pour le
       martèlement, quel que soit le geste en cours (mash.c) */
    if (ms == MS_DEAD && far_call(24, (void *)dead_f, (u16)(p | ((st == ST_CHARGE || (st == ST_SWING && pl_timer[p] > 4)) && !pl_hit[p] ? 0x100 : 0)))) {
        pl_hit[p] = 1; pl_state[p] = st = ST_SWING; pl_timer[p] = 10;
    }
    if (st == ST_SWING) {
        sp = HUMAN_SPEED / 3;
        if (--pl_timer[p] == 0) pl_state[p] = ST_IDLE;
    }
    if (ms == MS_DEAD || ms == MS_OVER) sp = HUMAN_SPEED / 2;

    /* (3.31) vers le filet et en reculant : 11/16 de la vitesse latérale
       (le court est tassé en longueur : 7 px par mètre contre 13 en
       largeur ; à vitesse égale à l'écran, la montée au filet était presque
       deux fois trop rapide) ; en diagonale, 3/4 sur chaque axe, comme
       l'ordinateur (move_toward) */
    {
        s16 sy = sp - (sp >> 2) - (sp >> 4);
        if ((pad & (PAD_LEFT | PAD_RIGHT)) && (pad & (PAD_UP | PAD_DOWN))) { sp -= sp >> 2; sy -= sy >> 2; }
        if (pad & PAD_LEFT) nx -= sp;
        if (pad & PAD_RIGHT) nx += sp;
        if (pad & PAD_UP) ny -= sy;
        if (pad & PAD_DOWN) ny += sy;
    }
    pl_moving[p] = (u8)(nx != plx[p] || ny != ply[p]);
    plx[p] = nx; ply[p] = ny;
    clamp_player(p);
}

/* ====================================================================== */
/* Intelligence artificielle                                               */
/* ====================================================================== */
/* Point de frappe prévu pour le joueur p (pixels). Recalculé une trame
 * sur quatre par joueur (calcul en 32 bits coûteux sur 6502). */
s16 pred_x, pred_y;   /* (3.32 : lus par resp_a, aifast.s) */
void __fastcall__ spin_adj_a(u8 p);   /* (3.47) aifast.s, banque fixe */
void __fastcall__ predict_a(u8 p);   /* (3.32) aifast.s : même calcul que l'ancienne version C */
void __fastcall__ run_tick(u8 p);   /* (3.45) aifast.s */
void __fastcall__ home_a(u8 a);     /* (3.47) aifast.s : replacement (p | côté << 7) */
#define predict(p) predict_a(p)

/* En double, un seul partenaire joue la balle : celui dont la moitié
 * (gauche/droite) contient le point de frappe, ou le plus proche si les
 * deux sont du même côté. Évite que les deux partenaires se gênent. */
u8 __fastcall__ resp_a(u8 p);   /* (3.32) aifast.s : équipier humain, puis le plus proche du point de frappe */
static u8 responsible(u8 p)
{
    if (npl != 4) return 1;
    if (ms == MS_RALLY && b_serve) return (u8)(p == receiver_p());
    return resp_a(p);
}

#pragma bss-name(push, "WBSS")
s8 ai_bias[2];                 /* (3.47 : lu par home_a, aifast.s) */          /* décalage vers le côté où l'adversaire joue le plus */
u8 ai_bias_n[2];        /* ((4.03b) non statique : mstart.c) nombre de frappes observées lors du calcul */
#pragma bss-name(pop)
static void ai_update(u8 p)
{
    u8 t = (u8)(p & 1);
    u8 lv = cfg.level[p];
    u8 side = side_of(t);
    s16 tx, ty;
    u8 pad = 0, btn = PAD_A;

    if (ms == MS_SERVE) {
        if (p == server_p()) {
            if (cfg.mode == GM_TRAIN) {
                if (tr_done || --ms_timer != 0) { pl_moving[p] = 0; return; }
                /* lanceur de balles : l'exercice choisit la balle, le moteur la lance */
                bank_call(BANK_TRAIN, train_feed);
                bx = feed_x; by = feed_y; bz = feed_z;
                b_vis = 1; hitter = t; hitter_p = p; b_serve = 0; rally_hits = 0;
                hud_dirty = 1;
                bspin = feed_spin;
                launch(feed_tx, feed_ty, feed_T, feed_g);
                ms = MS_RALLY;
                sfx_hit(1);
                return;
            }
            if (band_hold || ump_loud) { if (ms_timer < 30) ms_timer = (u8)(30 + (rand8() & 63)); pl_moving[p] = 0; return; }   /* (bandeau affiché : l'ordinateur attend l'appui du joueur ; 3.28 : puis un délai au hasard, 0,5 à 1,5 s, tiré une fois) */
            if (far_call(BANK_X2, (void *)srv_walk_f, p)) return;   /* (2.97) pas chassés jusqu'à sa place */
            if (--ms_timer == 0) toss(p);
        }
        pl_moving[p] = 0;
        return;
    }
    if (ms == MS_TOSS) {
        if (p == server_p() && bvz > 160 && far_call(2, (void *)spoon_f, p | 0x100)) return;   /* (4.03b) cuillère : décidée au départ du lancer, armée comme celle d'un humain (spoon.s) */
        if (p == server_p() && bvz <= 0) {
            u8 q = (u8)(lv >= 3 ? 0 : rand8() % (u8)(10 - lv * 3));   /* (CHAMPION : comme le reste de la division par 1, sans tirage) */
            /* balle de break à sauver : première balle assurée (coupée) */
            /* (3.00) service choisi par srv_choose_f (extra2.c) : effet, cible, profondeur */
            u16 c = far_call(BANK_X2, (void *)srv_choose_f, p);
            if (faults == 0 && !tac_safe[t]) serve_hit(p, rel_pad(p, (u8)c), (u8)(c >> 8), q, (u8)(ai_spread[lv] >> 2));
            else serve_hit(p, rel_pad(p, (u8)c), (u8)(c >> 8), (u8)(q >> 1), (u8)(ai_spread[lv] >> 3));
        }
        return;
    }
    if (cfg.mode == GM_TRAIN) {
        /* adversaire immobile : renvoie au centre si la balle arrive sur lui */
        pl_moving[p] = 0;
        if (cfg.ex == EX_STATIC && ms == MS_RALLY && hitter != t && can_hit(p) && bounces == 1) {
            hit_margin = 30;
            do_hit(p, 0, PAD_A, 4, 10);
            pl_state[p] = ST_SWING;
            pl_timer[p] = 12;
        }
        if (pl_state[p] == ST_SWING && --pl_timer[p] == 0) pl_state[p] = ST_IDLE;
        return;
    }

    if (ms == MS_RALLY && b_live && hitter != t) {
        if (ai_delay[p]) {
            --ai_delay[p];
            if (ai_x2 && ai_delay[p]) --ai_delay[p];
            pl_moving[p] = 0;
            return;
        }
        if (can_hit(p) && (bounces == 1 || bz > 14 * FP || iabs(PX(ply[p]) - NET_Y) < 50)) {
            /* (3.46) balle collée au corps (moins de 5 px) après le rebond :
               l'ordinateur, Normal et Expert, attend jusqu'à 3 trames qu'elle
               s'écarte, tant qu'elle restera à portée à la trame suivante
               (il continue de se placer) */
            s16 hx = PX(bx) - PX(plx[p]);
            u8 ha = (u8)iabs(hx), pres;
            if (ha < 5 && bounces == 1 && lv >= 2 && ai_wait[p] < 3) {
                s16 ny = PX(by + bvy) - PX(ply[p]);
                if (ny > -13 && ny < 8 && iabs(PX(bx + bvx) - PX(plx[p])) < 20) { ++ai_wait[p]; goto ai_go; }   /* destination gardée : pas de nouvelle prédiction */
            }
            ai_wait[p] = 0;
            /* (3.46) en difficulté (balle collée, en extension, frappe en
               course) : il joue la sécurité, loin des lignes et moins fort
               (moins d'écart) ; bien placé, il attaque : plus près des lignes
               et plus fort (Facile : jamais) */
            pres = (u8)(ha < 5 || ha > 14 || pl_run[p] > 43);
            {
            u8 sty = char_style[cfg.chr[p]];
            u8 spread = (u8)(ai_spread[lv] + sty_spread[sty]);
            u8 o = (u8)(t ^ 1);
            u8 lobp = sty_lob[sty];
            /* IA adaptative : contre un adversaire qui monte souvent au filet, plus de lobs */
            if (lv >= 1 && ad_n[o] >= 6 && ad_net[o] * 3 > ad_n[o]) lobp = (u8)(lobp > 175 ? 255 : lobp + 80);
            /* (3.02) coup et direction : ai_choose_f (play2.c, banque 29) */
            {
                u16 c = far_call(BANK_PICK, (void *)ai_choose_f, (u16)(p | ((u16)lobp << 8)));
                pad = (u8)c; btn = (u8)(c >> 8);
            }
            /* faute directe ; (3.47) sous la pression (tac_err : balle de set
               ou de break à sauver, avance au score) : 2 fois moins, 4 fois moins
               en Expert et Champion (avant, ai_fault | 0x10 ne changeait rien
               au-delà de Normal) */
            lobp = ai_fault[lv];                /* (lobp : libre ici, sans RAM de plus) */
            if (tac_err[t]) { lobp = (u8)((lobp << 1) | 1); if (lv >= 2) lobp = (u8)((lobp << 1) | 1); }
            if (lv == 2 && rally_hits >= 8) lobp = (u8)((lobp << 1) | 1);   /* (3.71) Expert : 2 fois moins de fautes directes dans les longs échanges */
            if (lv == 2 && rally_hits >= 6) spread -= 7;   /* (3.71) Expert : plus précis dans les longs échanges (ses fautes étaient des balles trop croisées) */
            if ((rand8() & lobp) == 0) spread += 20;
            /* puissance et marge bornées à 0 : en FACILE (puissance 0),
               un style ou une tactique négatifs (balle de set à sauver : -2)
               donnaient 254, soit un coup à la gravité 38 : balle très haute et
               très rapide, dehors ou dans le filet, à chaque frappe du point */
            {
                s8 v = (s8)((s8)ai_margin[lv] + sty_margin[sty] + tac_margin[t]);
                if (pres) v += AI_SAFE_M; else if (lv) v -= AI_ATK_M;
                if (lv == 2 && rally_hits >= 6) v += 6;   /* (3.71) Expert : patient dans les longs échanges, il ne force plus la faute */
                hit_margin = (u8)(v < 0 ? 0 : v);
                v = (s8)((s8)ai_power[lv] + sty_pow[sty] + tac_pow[t]);
                if (pres) v >>= 1; else if (lv) v += AI_ATK_P;
                do_hit(p, pad, btn, (u8)(v < 0 ? 0 : v), spread);
            }
            pl_state[p] = ST_SWING;
            pl_timer[p] = 12;
            /* montée au filet après une frappe à l'intérieur du court */
            if (npl == 2 && lv >= 1) {
                lobp = (u8)(sty_net[sty] >> (lv >= 2 ? 0 : 2 - lv));
                if (iabs(PX(ply[p]) - NET_Y) < 66) { if (rand8() < lobp || rand8() < tac_net[t]) ai_net[p] = 1; }
                /* (3.47) derrière un bon coup (rapide ou profond) du fond du
                   court : il suit au filet ; plus souvent en Expert et pour
                   les attaquants (sty_net) */
                else if ((sh_speed >= 58 || sh_depth >= 76) && rand8() < (u8)((lobp >> 1) + (lv >= 2 ? 40 : 12))) ai_net[p] = 1;
            }
            return;   /* trame de frappe : pas de calcul de déplacement */
            }
        }
        /* plongeon : la balle passera trop loin pour l'atteindre en courant,
           mais assez près pour la toucher en plongeant (dive_try) */
        ai_wait[p] = 0;
        if (bz < 36 * FP && (!ai_x2 || !((u8)((ai_tick >> 1) ^ (p >> 1)) & 1)) && iabs(PX(bx) - PX(plx[p])) > 16) {   /* (3.30 : en double, une décision sur deux, en alternance avec l'équipier, comme la destination : les deux recherches ne tombent plus la même trame) */
            sh_p = p; sh_pad = 0xFF;
            bank_call(BANK_SWAP, dive_try);
            if (sh_short) return;
        }
        /* en simple, la décision (coûteuse) est prise une trame sur deux ;
           le déplacement vers la dernière destination a lieu à chaque trame */
        /* double (ai_x2) : les deux IA d'une équipe sont mises à jour la même
           trame ; elles décident en alternance (une décision par trame) */
        if (((u8)((ai_x2 ? (ai_tick >> 1) ^ (p >> 1) : ai_tick ^ p)) & 1) == 0 || ai_gy[p] == 0x7FFF) {
            predict(p);
            if (responsible(p)) {
                tx = pred_x; ty = pred_y;
                /* (3.47) avant le rebond : recule sur le lift (la balle
                   rebondit haut et loin : 4 trames de plus), avance sur le
                   slice (balle basse qui fuse : 3 trames de moins) */
                if (!bounces && lv && bspin) { spin_adj_a(p); tx = pred_x; ty = pred_y; }   /* (aifast.s) */
                /* se placer pour avoir la balle sur le côté */
                tx += (PX(plx[p]) < tx) ? -10 : 10;
            } else {
                /* partenaire : couvre sa moitié du court */
                tx = (PX(plx[p ^ 2]) < CENTER_X) ? CENTER_X + 34 : CENTER_X - 34;
                ty = PX(ply[p]);
            }
            if (side == 0 && ty < NET_Y + 12) ty = NET_Y + 12;
            if (side == 1 && ty > NET_Y - 8) ty = NET_Y - 8;
            ai_gx[p] = tx * FP; ai_gy[p] = ty * FP;
        }
ai_go:
        move_toward(p, ai_gx[p], ai_gy[p], (u8)((ai_speed[lv] - (tired << 1)) << ai_x2));
        clamp_player(p);

    } else {
        /* replacement : centre (ou sa moitié en double), au fond ou au filet ;
           (3.47) en assembleur : home_a (aifast.s) ; ici, seulement le
           décalage vers le côté où l'humain joue le plus (IA adaptative,
           ±16 px), recalculé quand le nombre de frappes observées change */
        u8 o = (u8)(t ^ 1);
        if (lv >= 1 && ad_n[o] >= 6 && ai_bias_n[o] != ad_n[o]) {
            s16 bias = (s16)(((s16)ad_r[o] - (s16)ad_l[o]) * 24) / (s16)ad_n[o];
            if (bias > 16) bias = 16;
            if (bias < -16) bias = -16;
            ai_bias[o] = (s8)bias; ai_bias_n[o] = ad_n[o];
        }
        home_a((u8)(p | (side << 7)));
    }
    if (pl_state[p] == ST_SWING) {
        if (ai_x2 && pl_timer[p] > 1) --pl_timer[p];
        if (--pl_timer[p] == 0) pl_state[p] = ST_IDLE;
    }
}

/* ====================================================================== */
/* Score : deux panneaux dans les coins supérieurs, au-dessus des tribunes */
/* (les joueurs n'y vont jamais) ; messages au centre du bandeau.          */
/* ====================================================================== */

/* ====================================================================== */
/* fin du match : portrait du vainqueur (highlight.c, hl_mode 3)
   avant l'écran des résultats ; 1 : passer aux résultats */
u8 hl_fin;                       /* portrait du vainqueur déjà montré (les tests le posent pour passer) */
static u8 match_end(void)
{
    if (!hl_fin) {
        hl_fin = 1;
        if (cfg.mode == GM_MATCH && !cfg.demo) { hl_mode = 3; return 0; }   /* (club nudiste aussi, avec la censure) */
    }
    return 1;
}

void match_reset(void);   /* (3.43) remises à zéro du match : banque 16 (mreset.c) */
void match_init(void);   /* (4.03b) mstart.s, banque 15 : début du match (la banque 0 est pleine) */
void match_start(void)
{
    bank_call(15, match_init);
    bank_call(16, match_reset);
    place_for_serve();
    if (cfg.mode == GM_MATCH) set_msg("PLACE AU JEU !", "", 60);
}

/* Écran du court et palettes */
void court_load_f(void);   /* (4.00) courtld.c, banque 26 */
static void court_load(void) { bank_call(26, court_load_f); }

/* Retour au court après un gros plan ou un zoom du ralenti (highlight.c,
   banque 15) : écran du court reconstruit, rendu coupé */
void court_reload(void)
{
    court_load();
    hud_dirty = 1;
}

/* Reprise après l'écran de fin de set : le score des sets dans le bandeau */
void cer_back(void);                   /* cer.c */
extern u8 st_t;                        /* train.c */
u16 __fastcall__ cam_swap_f(u16 f);    /* (mreset.c, banque 16) */
void match_resume(void)
{
    music_play(MUS_NONE);              /* jamais de musique pendant le match */
    far_call(16, (void *)cam_swap_f, 1);   /* (3.47) CAMERA FIXE : l'autre coin, derrière l'écran du set */
    court_load();
    bank_call(BANK_SWAP, cer_back);    /* assis aux chaises : ils repartent sur le court */
    st_t = 0;                          /* (bandeau du set : écrit à nouveau au prochain set) */
    score_recap();
    bank_call(BANK_EXTRAS, anim_tick);   /* (3.14 : comme avant, avec le dessin) */
    bank_call(BANK_MDRAW, match_draw);
    ppu_on();
}

/* Début du match (appelé par la boucle principale) */
void match_begin(void)
{
    ump_side = ump_pend = 0;   /* (3.47b) avant le court : sinon chaise du match précédent (à droite) */
    court_load();
    music_play(MUS_NONE);
    match_start();
    bank_call(BANK_SWAP, cer_entry);   /* entrée des joueurs, tirage au sort */
    bank_call(BANK_EXTRAS, anim_tick);   /* (3.14 : comme avant, avec le dessin) */
    bank_call(BANK_MDRAW, match_draw);
    ppu_on();
    sfx_whistle();
}

static void after_point(void)
{
    u8 ev, w = pending_winner, prev, blank;
    if (end_reason == END_LET) { place_for_serve(); return; }
    if (end_reason == END_FAULT) {
        if (cfg.mode == GM_MATCH) faults = 1;
        if (cfg.mode == GM_TRAIN && tr_human_serves) sc_points[0] ^= 1;   /* alterne les côtés */
        place_for_serve();
        return;
    }
    faults = 0;
    if (cfg.mode != GM_MATCH) { place_for_serve(); return; }
    prev = sc_server;
    blank = (u8)(!sc_tiebreak && sc_points[w ^ 1] == 0);   /* jeu blanc si ce point gagne le jeu */
    ev = rules_point(w);
    if (cam_fix && (ev & EV_CHANGE)) { sc_swap ^= 1; ump_pend ^= 1; }   /* (3.47) CAMERA FIXE : chacun garde sa moitié, la caméra change de coin (cer.c) */
    /* double : quand une équipe perd le service, son autre joueur servira */
    if (sc_server != prev) { srv_slot[prev] ^= 1; spn = 0; }   /* ((4.03) nouveau jeu de service : cuillère permise) */
    if (ev & EV_MATCH) {
        ms = MS_OVER;
        ms_timer = 160;
        set_msg("JEU, SET", "ET MATCH !", 160);
        sfx_whistle();
        music_play(cfg.ctrl[w] == CTRL_CPU && cfg.ctrl[w ^ 1] != CTRL_CPU ? MUS_DEFEAT : MUS_VICTORY);
        sfx_crowd(7);
        crowd_timer = 120;
        bank_call(BANK_SWAP, cer_end);   /* à genoux, au filet, salut */
        return;
    }
    {
        static char nm[6];
        team_name(w, nm);
        far_call(BANK_HL, (void *)hl_point_ev, ev);   /* crépuscule (la lumière baisse) ; annonce du score par l'arbitre */
        /* récapitulatif : écran de fin de set (sauf démonstration), score des
           sets dans le bandeau après chaque jeu */
        if (ev & EV_SET) { set_msg("JEU ET SET", nm, 90); music_play(MUS_GAME); crowd_timer = 64; if (!cfg.demo) brk_pend = 1; }
        else if (ev & EV_TIEBREAK) { set_msg("6 JEUX PARTOUT", "JEU DÉCISIF.", 90); music_play(MUS_GAME); }   /* (plus de rappel des jeux en haut : le bandeau les donne) */
        else if (ev & EV_GAME) { set_msg(blank ? "JEU BLANC POUR" : "JEU POUR", nm, 70); music_play(MUS_GAME); if (blank) sfx_crowd(7); }
        else {
            far_call(23, (void *)pt_msg_f, 0);   /* (3.64) balle de match, de set, de break, égalité, avantage (ptmsg.c, banque 23) */
            /* plus de jingle bi-ton après chaque point (avant le 1er service) */
        }
    }
    /* fin de set : les joueurs vont s'asseoir (changement de côté ou
       non), le set est annoncé au centre, puis l'écran du set en fondu */
    if (ev & EV_SET) bank_call(BANK_SWAP, cer_save);
    else if (ev & EV_CHANGE) {
        set_msg("CHANGEMENT", "DE CÔTÉS", 90);
        bank_call(BANK_SWAP, cer_save);
    }
    place_for_serve();
    if (cer) bank_call(BANK_SWAP, cer_change);   /* les joueurs vont s'asseoir */
}

u8 match_tick(void)
{
    u8 p, ctrl, pad, pressed;

    /* (3.33) son du rebond de la trame précédente */
    if (bnc_pend) { far_call(BANK_X2, (void *)bounce_f, (u16)(bnc_pend - 1)); bnc_pend = 0; }

    /* portrait du vainqueur (fin du match, banque 15), puis les résultats */
    /* ramasseuse au changement de côté (hl_mode 4) */
    if (hl_mode >= 3) { pad = hl_mode; bank_call(BANK_HL, hl_tick); return (u8)(pad == 3 && !hl_mode); }

    /* démonstration : un bouton rend la main */
    if (cfg.demo && (pad1_new & (PAD_A | PAD_START))) { match_quit = 2; return 1; }

    /* menu de pause (START) : JOUER / QUITTER ; SELECT = quitter directement */
    if (((pad1_new | pad2_new) & PAD_START) && ms != MS_OVER && ms != MS_REPLAY && !paused && cer != 5 && ch_st != 1) {   /* (3.75 : pendant « SELECT : VIDÉO », START refuse la vidéo, chal.c) */
      /* (assis au changement de côté, START passe les statistiques) */
        paused = (u8)(((pad1_new & PAD_START) == 0) + 1); pause_cur = 0; hud_dirty = 1; pad1_new = pad2_new = 0;   /* (3.77b : START d'une manette de joueur humain, pad_use ; 4.00 : paused 1 ou 2, la manette qui a mis la pause, seule à la commander) */
        if (hit_stop) hs_end();               /* (3.69) pause pendant le gel : effet terminé */
        hit_now = 0;                          /* pause sur une trame de frappe : le dessin (et le bandeau) reprend */
    }
    if (paused) {
        pad = (u8)far_call(BANK_EXTRAS, (void *)pause_input, 0);   /* (touches de la pause : extras.c) */
        if (pad == 1) { match_quit = 1; return 1; }
        if (pad == 2) { court_reload(); ppu_on(); }  /* (2.98) vue changée pendant la pause : le court rechargé */
        if (hud_dirty) bank_call(BANK_EXTRAS, hud_update);
        return 0;
    }

    /* ralenti : la banque des extras rejoue les dernières trames enregistrées */
    if (ms == MS_REPLAY) {
        /* mise en valeur du point (gros plan, zoom) : banque 15 */
        if (hl_mode) { bank_call(BANK_HL, hl_tick); return 0; }
        bank_call(BANK_EXTRAS, rp_play);
        if (rp_done) { ms = MS_DEAD; ms_timer = 1; msg_timer = 1; rp_pending = 0; hl_sok = hl_sbok = 0; if (ch_st == 2) far_call(BANK_CHAL, (void *)chal_tick_f, 1); }   /* (repères non atteints : oubliés ; 3.41 : verdict de la vidéo) */
        if (msg_timer && --msg_timer == 0) hud_dirty = 1;
        if (hud_dirty) bank_call(BANK_EXTRAS, hud_update);
        return 0;
    }

    if (hit_stop) { if (!--hit_stop) hs_end(); return 0; }   /* (3.65) arrêt sur image : la frappe parfaite « claque » ; (3.96) avant les séquences : la photo du point gagnant */
    /* séquence animée (entrée, changement de côté, fin du match) */
    if (cer && cer < 0xF0) {
        bank_call(BANK_SWAP, cer_tick);
        if (cer_req) {                            /* tirage au sort : places du service */
            bank_call(BANK_SWAP, cer_pre); place_for_serve(); bank_call(BANK_SWAP, cer_post); cer_req = 0;
        }
        if (brk_pend == 2 || (brk_pend && !cer)) { brk_pend = 0; return 2; }   /* fin de set : assis, puis l'écran du set */
        if (ms == MS_OVER) {
            if (ms_timer > 1) --ms_timer;
            if (win_party()) fw_sound(ms_timer);
            if (!cer) return match_end();
        } else if (!cer) ms_timer = 30;          /* le serveur prend son temps */
        if (msg_timer) { if (--msg_timer == 0) { hud_dirty = 1; if (recap_pend) score_recap(); } }
        if (hud_dirty) bank_call(BANK_EXTRAS, hud_update);
        bank_call(BANK_EXTRAS, crowd_tick);
        bank_call(BANK_X2, decor_tick);
        if (cfg.cond == COND_RAIN) bank_call(23, rain_tick);   /* (3.39) la pluie tombe aussi pendant les séquences (chaises, retour au court) */
        return 0;
    }

    /* (3.70) rebonds de la balle avant le service : 1 à 4 selon le point,
       puis la balle reste en main une seconde, et il recommence (poses.s :
       dr_p < 32 rebond, hauteur dr_p & 15, bruit à 8 et 24 ; 40 balle en main) */
    if (ms == MS_SERVE) {
        if (++dr_t >= (u8)((dr_n << 4) + 60)) { dr_t = 0; dr_n = (u8)(1 + (frame_cnt & 3)); }
        dr_p = dr_t < (u8)(dr_n << 4) ? (u8)(dr_t & 31) : 40;
    }
    hit_now = 0;
    ++ai_tick;
    /* fatigue (option) : au-delà de 10 frappes dans l'échange, tous les
       joueurs ralentissent peu à peu (niveau 0..10), puis récupèrent au point suivant */
    /* (3.94b) cfg.fatigue : le seuil (10 frappes ; 5 dans la canicule d'août
       de la saison mondiale ; 0 : pas de fatigue). En assembleur (banque
       pleine) : tired = min(rally_hits - seuil, 10) au-delà du seuil */
    __asm__("lda #0");
    __asm__("sta _tired");
    __asm__("ldx _cfg+27");
    __asm__("beq %g", nofat);
    __asm__("lda _rally_hits");
    __asm__("sec");
    __asm__("sbc _cfg+27");
    __asm__("bcc %g", nofat);
    __asm__("cmp #11");
    __asm__("bcc %g", fat);
    __asm__("lda #10");
fat:
    __asm__("sta _tired");
nofat:
    for (p = 0; p < npl; ++p) {
        ctrl = cfg.ctrl[p];
        if (dive_t[p] >= 8) {
            /* en plongeon : immobile ; frappe dès que la balle est à portée
               (élan, vol, puis 3 trames au sol, raquette tendue) */
            if (dive_t[p] >= 30 && can_hit(p)) dive_hit(p);
            pl_moving[p] = 0;
            continue;
        }
        if (srv_stp && p == hitter_p) {
            /* (3.18) après le service : un pas vers le filet (70 cm), comme
               les joueurs qui entrent dans le court en retombant, puis retour
               à la place de départ dans la foulée (3.18c) ; ni IA ni manette
               pendant ce temps (la balle s'éloigne), le geste se termine */
            --srv_stp;
            ply[p] += (side_of(p & 1) ? 1 : -1) * (srv_stp >= SRV_STEP_T / 2 ? SRV_STEP_V : -SRV_STEP_V);
            if (pl_state[p] == ST_SWING && --pl_timer[p] == 0) pl_state[p] = ST_IDLE;
            pl_moving[p] = 1; ++pl_walk[p];
            continue;
        }
        if (ms == MS_TOSS && (spn & 0x3C) && p == server_p()) {   /* (4.03b) cuillère armée, raquette basse : le signe que le receveur peut voir (spoon.s) */
            u16 c = far_call(2, (void *)spoon_f, p);
            if (c > 1) serve_hit(p, (u8)c, PAD_A | PAD_B, 0, 3);
            continue;
        }
        if (ctrl == CTRL_CPU) {
            /* double : chaque IA est mise à jour une trame sur deux (vitesse
               doublée), pour tenir dans le budget CPU d'une trame (aussi
               pendant la fête de fin de match) */
            if (npl == 4 && (u8)(ms - MS_RALLY) < 3) {   /* échange, point joué, fin du match */
                /* trame de frappe (calcul de trajectoire) : les IA restantes
                   attendent la trame suivante */
                if (hit_now) continue;
                if (((u8)(ai_tick ^ p) & 1) == 0) { ai_x2 = 1; ai_update(p); ai_x2 = 0; }
            } else ai_update(p);
        }
        else {
            pad = ctrl == CTRL_PAD1 ? pad1 : pad2;
            pressed = ctrl == CTRL_PAD1 ? pad1_new : pad2_new;
            hit_margin = 8;
            human_update(p, pad, pressed);
        }
        if (ms == MS_RALLY && b_live) {   /* (3.14 : comparaisons sur des octets ; en C, les deux premières passaient par tosicmp) */
            u8 tp = (u8)(p & 1);
            if (hitter != tp && bounces < 2) {
                u8 bh = (u8)(by < NET_Y * FP), sd = (u8)(tp ^ sc_swap);
                if (bh == sd && (npl != 4 || ctrl != CTRL_CPU || !((u8)(ai_tick ^ p) & 1))) step_to_a((u8)(p | (npl == 4 && ctrl == CTRL_CPU ? 0x80 : 0)));
            }
        }
        /* (3.11 : ici, sans changement de banque, IA de double une trame sur deux, pas doublé, comme ses déplacements ; 3.10 : balle déjà dans son camp ; 3.03) pas vers une balle un peu loin (play2.c) */
        if (pl_moving[p]) ++pl_walk[p];
    }
    /* (3.46 : un seul appel par trame, hors de la boucle des joueurs, pour le joueur qui va recevoir ; en double, une trame sur deux, l'un puis l'autre : chaque joueur toutes les 4 trames) */
    if (ms == MS_RALLY) { if (npl != 4) run_tick((u8)(hitter ^ 1)); else if (!(ai_tick & 1)) run_tick((u8)((hitter ^ 1) | (ai_tick & 2) | 0x80)); }   /* (3.46 : en double, écart mesuré sur quatre trames, moyenne glissante run - run/2 + d, même régime établi ; seulement pendant l'échange, pour l'équipe qui va recevoir : la seule qui puisse frapper ; au premier calcul, l'écart à l'ancienne position est borné à 40, oublié en quelques trames) (3.45) vitesse récente (frappe en course) : moyenne glissante du déplacement par trame, 4 x la vitesse en régime établi ; course à fond 68 (Expert 64, Normal 52, Facile 36 et 40), joueur qui arme 32 (aifast.s) */
    if (ms == MS_SERVE && cfg.mode == GM_MATCH) {   /* (3.37) arbitre : SILENCE, retard au service (ump.c) */
        p = server_p();
        p = (u8)far_call(BANK_UMP, (void *)ump_serve_f, (u16)(p | (cfg.ctrl[p] != CTRL_CPU ? 0x80 : 0)));
        if (p == 1) serve_fault("TEMPS ÉCOULÉ");
        else if (p == 2) { far_call(22, (void *)pen_apply_f, pen_pend); pen_pend = 0; }
    }
    if (ang_t | ang_w) far_call(BANK_ANGRY, (void *)ump_dead_f, 0);   /* (3.38) scène de colère ; (3.77b) ou colère retenue pendant la vidéo */
    bank_call(BANK_EXTRAS, slip_tick);   /* dérapages : glace, terre battue, sable (src/slip.s) */

    if (ms == MS_TOSS) {
        bvz -= bgrav;
        bz += bvz;
        if (bz < 14 * FP && bvz < 0) {
            /* lancer raté : on recommence sans pénalité */
            b_vis = 0;
            ms = MS_SERVE;
            ms_timer = 30;
            pl_state[server_p()] = ST_IDLE;
        }
    } else {
        ball_update();
    }

    if (ms == MS_DEAD) {
        if (ch_st) far_call(BANK_CHAL, (void *)chal_tick_f, 0);   /* (3.41) fenêtre de contestation (chal.c) */
        if (rp_pending && ms_timer == 50) {
            bank_call(BANK_EXTRAS, rp_start);
            ms = MS_REPLAY;
            set_msg(ch_st == 2 ? "LA VIDÉO" : "AU RALENTI", "A : PASSER", 255);   /* (3.43 : la vidéo d'une contestation) */
        } else if (--ms_timer == 0) {
            if (ang_t) { pose_force[ang_p] = 0xFF; ang_t = 0; }   /* (3.38) */
            after_point();
            if (brk_pend && !cer) { brk_pend = 0; return 2; }   /* fin de set sans passage aux chaises : écran du set */
        }
    } else if (ms == MS_OVER) {
        if (--ms_timer == 0) return match_end();
        if (win_party()) fw_sound(ms_timer);
    }

    /* enregistrement pour les ralentis (match uniquement ; 3.43 : aussi sans
       ralentis, pour la vidéo d'une contestation ; 3.47c : pendant la
       contestation, 40 trames après le rebond puis plus rien : le tampon de
       160 trames perdait le rebond quand SELECT venait tard, la vidéo
       n'avait plus d'image) */
    if (cfg.mode == GM_MATCH && !cfg.demo && (ms == MS_RALLY || (ms == MS_DEAD && (!ch_st || (u16)(rp_seq - hl_bf) < 40))))
        rp_record();

    /* fin de l'exercice d'entraînement */
    if (cfg.mode == GM_TRAIN && tr_done && (ms == MS_SERVE || ms == MS_RALLY) && ++tr_wait > 90) return 1;

    if (cfg.cond == COND_RAIN) bank_call(23, rain_tick);

    if (msg_timer) { if (--msg_timer == 0) { hud_dirty = 1; if (recap_pend) score_recap(); } }
    if (hud_dirty) bank_call(BANK_EXTRAS, hud_update);
    /* public animé (après le score : le tampon VRAM est partagé) */
    /* (3.14) chaises du changement de côté (cer.c) : décision de la logique,
       à chaque trame (avant, dans crowd_tick, une image affichée sur deux en
       double) ; appel seulement quand il peut changer quelque chose (cer_watch
       ne fait rien d'autre) */
    if (cer == 0xFD || (cer == 0 && ms == MS_DEAD)) bank_call(BANK_SWAP, cer_watch);
    if (npl < 4 || (frame_cnt & 1)) bank_call(BANK_EXTRAS, crowd_tick);      /* public : suit la balle, ola, réactions (double : une image sur deux ; affichage et sons seulement depuis la 3.14) */
    if (ms != MS_RALLY) bank_call(BANK_X2, decor_tick);     /* décor animé et ambiance du lieu, entre les échanges seulement (extra2.c) */
    /* filet qui tremble (après le score : le tampon VRAM est partagé) */
    if (net_shake) bank_call(BANK_EXTRAS, net_tick);
    return 0;
}

/* Commandes des coups : HAUT et BAS par rapport au joueur. « Vers
   l'adversaire » = coup long (à plat, lob), « vers soi » = coup court
   (croisé court, amortie) : en haut du court, HAUT et BAS sont inversés.
   GAUCHE et DROITE restent ceux de l'écran. */
static u8 rel_pad(u8 p, u8 pad)
{
    u8 v = (u8)(pad & (PAD_UP | PAD_DOWN));
    if (((p & 1) ^ sc_swap) && (v == PAD_UP || v == PAD_DOWN)) pad ^= PAD_UP | PAD_DOWN;
    return pad;
}



/* dessin du court (sprites) : mdraw.c, banque 22 (place en banque 0) */
