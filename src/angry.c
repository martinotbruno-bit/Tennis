/* Royal Martinot — (3.38) le coup de colère : la scène (banque 19).       */
/* La décision est prise par ump_point_f (ump.c, banque 7).                */
#include "game_int.h"
#include "app.h"
#include "audio.h"
#include "gfx.h"

extern u8 ang_p, ang_t, ang_v[2], pen_pend, ms, st_warn[2], st_sanc[2], ang_w, ch_st, ms_timer;
extern u8 pose_force[4], perf_t, perf_x, perf_y;
extern s16 plx[4], ply[4];
void set_msg(const char *a, const char *b, u8 t);
#pragma static-locals(off)

/* (3.38) chaque trame logique du point joué, pendant la scène de colère :
   trois fois la raquette levée puis fracassée au sol (« tchak » et éclat),
   puis l'arbitre : avertissement, ensuite un point de pénalité */
u16 __fastcall__ ump_dead_f(u16 unused)
{
    u8 p = ang_p, k;
    (void)unused;
    /* (3.77b) colère retenue pendant la contestation (ptover.c) : elle a lieu
       quand la fenêtre se ferme et que l'appel reste (balle bonne : chal.c
       efface ang_w) */
    if (ang_w) { if (ch_st) return 0; ang_w = 0; ang_t = 1; ms_timer = 140; }   /* (vidéo : ch_st 2 ; fermée, toujours au point mort) */
    if (ms != MS_DEAD) { pose_force[p] = 0xFF; ang_t = 0; return 0; }
    k = (u8)(ang_t - 1);
    if (k < 60) {
        /* (3.39) plus lente : 10 trames raquette levée, 10 au sol, 3 fois */
        u8 ph = (u8)(k % 20);
        pose_force[p] = ph < 10 ? POSE_SRVHIT : POSE_ANGRY;
        if (ph == 10) {
            sfx_perfect();
            perf_t = 8;
            perf_x = (u8)((u8)(plx[p] >> 6) + 8);
            perf_y = (u8)((u8)(ply[p] >> 6) - 2);
        }
    } else pose_force[p] = POSE_ANGRY;
    if (k == 70) {
        u8 t = (u8)(p & 1);
        sfx_fault();
        if (!ang_v[t]) { ang_v[t] = 1; ++st_warn[t]; set_msg("AVERTISSEMENT", "ABUS RAQUETTE", 90); }
        else { ++st_sanc[t]; set_msg("PÉNALITÉ", "UN POINT", 90); pen_pend = (u8)(1 + (t ^ 1)); }
    }
    if (ang_t < 255) ++ang_t;
    return 0;
}

