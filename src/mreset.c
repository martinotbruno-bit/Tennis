/* Royal Martinot — (3.43) remises à zéro au début du match (match_start,
 * game.c), en banque 16 pour libérer la banque du moteur. */
#include "game_int.h"
#include "app.h"
#include "rules.h"
#pragma static-locals(off)   /* (RAM pleine : variables locales sur la pile) */
extern u8 st_points[2], st_aces[2], st_winners[2], st_errors[2], st_forced[2], crowd_timer, rp_pending;

/* (3.43) remises à zéro au début du match (match_start, game.c) */
extern u8 st_dfaults[2], st_canon[2], st_ctry[2], st_perf[2], st_ptry[2];
extern u8 st_first_in[2], st_first_tot[2], st_vmax[2], st_vmaxp[2], st_longest;
extern u16 st_vsum[2];
#pragma zpsym("st_vsum")
extern u8 srv_slot[2], pl_flip[4], pose_cache[4], st_lim[2], st_close;
extern s16 plx[4], ply[4];
extern u8 tr_score, tr_total, tr_best, tr_streak, tr_done, tr_human_serves, feed_px_set, tgt_x;
extern u8 faults, paused, pause_cur, match_quit, msg_timer, recap_pend, brk_pend, nb_pend;
void cds_reset(void);
void ump_reset(void);
void rain_reset(void);
void chal_reset(void);
void train_start(void);
#pragma bss-name(push, "SAVEDATA")    /* (zone de sauvegarde libre, hors des blocs sauvegardés) */
u8 st_run, st_brun;                    /* (3.47) série de points gagnés de suite par l'équipe 1 : en cours, la plus longue du match */
u8 plc_on;                             /* (3.47) option REPERE : marque au sol où se placer (extras.c) ; gardée dans sw_view (stats.c) */
u8 pm_x, pm_y, pm_t;                   /* (3.47) repère de placement : point, équipe à qui il est montré + 1 */
u8 wk_err[4];                          /* (3.47) fautes d'échange des humains par aile : [équipe * 2 + revers] (point faible, play2.c) */
#pragma bss-name(pop)
#pragma bss-name(push, "WBSS")         /* (SAVEDATA pleine) */
u8 st_fast, st_fastp;                  /* (3.98) coup le plus rapide du match (vitesse, hors service ; joueur) : hl_hit, dq.s */
#pragma bss-name(pop)
void match_reset(void)
{
    u8 i;
    for (i = 0; i < 2; ++i) {
        st_points[i] = st_aces[i] = st_dfaults[i] = st_winners[i] = st_errors[i] = st_forced[i] = 0;
        st_canon[i] = st_ctry[i] = st_perf[i] = st_ptry[i] = 0;
        st_first_in[i] = st_first_tot[i] = st_vmax[i] = 0; st_vsum[i] = 0;
        st_vmaxp[i] = i;
        srv_slot[i] = 0;
    }
    for (i = 0; i < 4; ++i) { pl_flip[i] = 0; plx[i] = 128 * FP; ply[i] = 0; pose_cache[i] = 0; }
    st_longest = 0;
    st_run = st_brun = st_fast = 0;                  /* (3.47) */
    wk_err[0] = wk_err[1] = wk_err[2] = wk_err[3] = 0;
    st_lim[0] = st_lim[1] = st_close = 0;   /* (3.18c, palbank.c) */
    tr_score = tr_total = tr_best = tr_streak = 0;
    tr_done = 0;
    tr_human_serves = 0;
    feed_px_set = 0;
    tgt_x = 0;
    faults = 0;
    paused = 0;
    pause_cur = 0;
    match_quit = 0;
    msg_timer = 0;
    crowd_timer = 0;
    rp_pending = 0;
    recap_pend = brk_pend = nb_pend = 0;
    bank_call(BANK_CDS, cds_reset);
    bank_call(BANK_UMP, ump_reset);   /* (3.37) */
    bank_call(BANK_RAIN, rain_reset);   /* (3.39) */
    bank_call(BANK_CHAL, chal_reset);   /* (3.41) */   /* (3.34) coup du set : rien encore */
    if (cfg.mode == GM_TRAIN) {
        bank_call(BANK_TRAIN, train_start);
        sc_server = (u8)(tr_human_serves ? 0 : 1);
    }
}

extern u8 ump_side, ump_pend, npl;
extern s16 cer_sx[4], cer_wx[4];
extern u8 hl_mode;
/* (3.47) CAMERA FIXE (variables : gamefix.c) : la caméra change de coin (si c'est annoncé, ump_pend). f bit 0 : joueurs
   assis et chaises en miroir (cer.c, fin de la pause) ; bit 1 : plan de
   coupe (hl_mode 6, highlight.c ; sauf plan de la ramasseuse ou du soleil
   déjà prévu), l'écran refait derrière. Sans bit 1 : derrière l'écran du
   set (match_resume, game.c) */
u16 __fastcall__ cam_swap_f(u16 f)
{
    u8 p;
    if (!ump_pend) return 0;
    ump_pend = 0;
    ump_side ^= 1;
    if (f & 1)
        for (p = 0; p < npl; ++p) {
            plx[p] = (s16)(256 * FP - plx[p]);
            cer_sx[p] = (s16)(256 * FP - cer_sx[p]);
            cer_wx[p] = (s16)(256 * FP - cer_wx[p]);
        }
    if ((f & 2) && !hl_mode) hl_mode = 6;
    return 0;
}
