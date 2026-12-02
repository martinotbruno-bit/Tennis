/* Royal Martinot — (3.37) interruption pour la pluie : écritures du court,
   bâche et parapluies (banque 17 : court d'origine, déroulé ; rain2.c, banque 18 : envoi des rangées). */
#include "game_int.h"
#include "app.h"
#include "gfx.h"
#include "assets.h"

extern u8 rq_n, rq_a[12], npl;


extern u8 rd_nt[23 * 32], rd_buf[64], rd_row[32], rd_at[64];
extern u16 rd_cov;

#define T_TARP 0x3E
#define T_ROLL 0x3F
/* rangées couvertes, du fond de court vers le filet, et colonnes */
static const u8 top_f[9]  = { 6, 7, 8, 9, 10, 11, 12, 13, 14 };
static const u8 bot_f[11] = { 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17 };
/* perspective : paires de rangées (p : rangées 2p et 2p + 1) qui passent sur
   la palette de la toile, du fond de court vers le filet */
static const u8 top_p[5] = { 2, 3, 4, 5, 6 };
static const u8 bot_p[7] = { 14, 13, 12, 11, 10, 9, 8 };

#pragma bss-name(push, "RAINBUF")
#pragma static-locals(on)
static void push(u8 op) { if (rq_n < 12) rq_a[rq_n++] = op; }

/* un pas de déroulé (s croissant) ou d'enroulement (s décroissant) sur les
   deux moitiés : rangée s en rouleau, la précédente (vers le fond) en toile
   ou rendue au court */
static void cov(u8 p, u8 back)
{
    u16 m = 1u << p;
    if (back) rd_cov &= ~m; else rd_cov |= m;
    push((u8)(0x80 | (p >> 1)));
}
/* perspective : rouleau sur la rangée de tête de la paire (vers le filet),
   en tuiles, entre les tuiles pleines du court de la rangée */
static void row(u8 y, u8 op) { if (y >= 6 && y <= 28) push((u8)(y | op)); }
static void half(const u8 *l, u8 m, u8 top, u8 s, u8 back)
{
    if (!back) {
        if (s < m) { cov(l[s], 0); row((u8)(l[s] * 2 + top), 0x40); }
        if (s && s <= m) row((u8)(l[s - 1] * 2 + top), 0);
    } else {
        if (s < m) { row((u8)(l[s] * 2 + top), 0); cov(l[s], 1); }
        if (s && s <= m) row((u8)(l[s - 1] * 2 + top), 0x40);
    }
}
u16 __fastcall__ rd_step_f(u16 a)
{
    u8 s = (u8)(a & 0x7F), back = (u8)(a & 0x80);
    const u8 *t = top_f, *b = bot_f;
    u8 nt = 9, nb = 11;
    if (persp) {
        /* (3.38) perspective : la toile se propage par la couleur (palette des
           zones du court), elle en suit exactement la forme */
        half(top_p, 5, 1, s, back);
        half(bot_p, 7, 0, s, back);
        return 0;
    }
    if (!back) {
        if (s && s <= nt) push((u8)(t[s - 1] | 0x20));
        if (s < nt) push((u8)(t[s] | 0x40));
        if (s && s <= nb) push((u8)(b[s - 1] | 0x20));
        if (s < nb) push((u8)(b[s] | 0x40));
    } else {
        if (s < nt) push(t[s]);
        if (s && s <= nt) push((u8)(t[s - 1] | 0x40));
        if (s < nb) push(b[s]);
        if (s && s <= nb) push((u8)(b[s - 1] | 0x40));
    }
    return 0;
}

#pragma bss-name(pop)
