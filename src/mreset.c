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
extern u8 faults, paused, pause_cur, match_quit, msg_timer, recap_pend, brk_pend;
void cds_reset(void);
void ump_reset(void);
void rain_reset(void);
void chal_reset(void);
void train_start(void);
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
    recap_pend = brk_pend = 0;
    bank_call(BANK_CDS, cds_reset);
    bank_call(BANK_UMP, ump_reset);   /* (3.37) */
    bank_call(BANK_RAIN, rain_reset);   /* (3.39) */
    bank_call(BANK_CHAL, chal_reset);   /* (3.41) */   /* (3.34) coup du set : rien encore */
    if (cfg.mode == GM_TRAIN) {
        bank_call(BANK_TRAIN, train_start);
        sc_server = (u8)(tr_human_serves ? 0 : 1);
    }
}
