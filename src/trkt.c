/* Royal Martinot — (3.48) caméra x 2 des balles limites : animation
 * (banque 19 ; l'image : trkb.c, banque 22). Rejoue les trames du ralenti
 * jusqu'au rebond, au ralenti (deux fois plus lent dans les 6 dernières
 * trames) : balle, son ombre au sol et une traînée de 5 points ; la caméra
 * suit l'ombre par le défilement vertical. Rebond : son (public ou « Out »),
 * image tenue, puis rend 1 (vue à l'échelle, zoom4_build). */
#include "game_int.h"
#include "app.h"
#include "court.h"
#include "audio.h"
#include "trk.h"

#pragma static-locals(off)
extern u8 rp_buf[160][16], hl_sbi, hl_sbin;
/* variables : emplacements fixes de zb_nt */
#define tJ  zb_nt[8]
#define tK  zb_nt[9]
#define tO  zb_nt[10]
#define tX  zb_nt[11]
#define tL  zb_nt[12]
#define ty  (*(s16 *)(zb_nt + 14))

/* sprite tO (balle 0, ombre 1, traînée 2 à 6) : x tX, y ty (dans l'image) */
static void put(u8 t)
{
    register u8 *o = oam_buf + (tO << 2);
    ty -= T_CAM + 5;                /* (y de l'OAM : une ligne plus haut ; sprite de 8, centré) */
    o[0] = (u8)(ty >= 0 && ty < 232 ? (u8)ty : 0xFF);
    o[1] = t; o[2] = 3; o[3] = tX;
}

u16 __fastcall__ trk_tick_f(u16 unused)
{
    register u8 *e = rp_buf[T_K];
    s16 t;
    (void)unused;
    /* caméra : l'ombre au milieu de l'écran, 4 px par trame au plus */
    t = (s16)e[1] * 2 - 120;
    if (t < 0) t = 0; else if (t > 240) t = 240;
    if (t > T_CAM + 4) T_CAM += 4; else if (t < T_CAM - 4) T_CAM -= 4; else T_CAM = (u8)t;
    if (T_CAM < 240) { scroll_nt = 0; scroll_y = T_CAM; } else { scroll_nt = 2; scroll_y = 0; }
    tX = (u8)(((e[0] - T_X0) << 1) - 4);
    tO = 0; ty = (s16)(e[1] - e[2]) * 2; put(0);
    tO = 1; ty = (s16)e[1] * 2; put(1);
    for (tJ = 1; tJ < 6; ++tJ) {
        tO = (u8)(1 + tJ);
        tK = (u8)(tJ * 3);
        if (tK > T_N) { ty = -100; put(2); continue; }
        tK = (u8)(T_K >= tK ? T_K - tK : T_K + 160 - tK);
        e = rp_buf[tK];
        tX = (u8)(((e[0] - T_X0) << 1) - 4);
        ty = (s16)(e[1] - e[2]) * 2; put(2);
    }
    if (T_K == hl_sbi) {
        if (!T_H) { if (hl_sbin) sfx_crowd(7); else sfx_out(); }
        return (u16)(++T_H >= 50);
    }
    tL = (u8)(hl_sbi >= T_K ? hl_sbi - T_K : hl_sbi + 160 - T_K);
    if (++T_S >= (tL <= 6 ? 4 : 2)) {
        T_S = 0; ++T_N;
        if (++T_K == 160) T_K = 0;
    }
    return 0;
}
