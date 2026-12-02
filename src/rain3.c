/* Royal Martinot — (3.37) interruption pour la pluie : écritures du court,
   bâche et parapluies (banque 1 : court d'origine, déroulé ; rain2.c, banque 18 : envoi des rangées). */
#include "game_int.h"
#include "app.h"
#include "gfx.h"
#include "assets.h"

extern u8 rq_n, rq_a[12], npl;


extern u8 rd_nt[23 * 32], rd_buf[64], rd_row[32], rd_at[64];
extern u16 rd_cov;

#define T_TARP 0x3E
#define T_ROLL 0x3F
#define T_UL   0x2B
#define T_UR   0x2C
/* rangées couvertes, du fond de court vers le filet, et colonnes */
static const u8 top_f[9]  = { 6, 7, 8, 9, 10, 11, 12, 13, 14 };
static const u8 bot_f[11] = { 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17 };
/* perspective : paires de rangées (p : rangées 2p et 2p + 1) qui passent sur
   la palette de la toile, du fond de court vers le filet */
static const u8 top_p[5] = { 2, 3, 4, 5, 6 };
static const u8 bot_p[7] = { 14, 13, 12, 11, 10, 9, 8 };

#pragma bss-name(push, "RAINBUF")
static const u8 *rd_src;
static u8 rd_bank, rd_i;
#pragma static-locals(on)
static void push(u8 op) { if (rq_n < 12) rq_a[rq_n++] = op; }
static u8 get(void)
{
    if (rd_i == 64) { bank_read(rd_bank, rd_buf, rd_src, 64); rd_src += 64; rd_i = 0; }
    return rd_buf[rd_i++];
}
u16 __fastcall__ rd_keep_f(u16 u)
{
    u8 tag, v, n;
    u16 pos = 0;
    (void)u;
    rd_bank = persp ? BANK_PERSP : BANK_COURTS; rd_i = 64;
    bank_read(BANK_EXTRAS, &rd_src, persp ? &persp_rle[cfg.env] : &court_nt_rle[cfg.env], 2);
    tag = get();
    while (pos < 1024) {
        v = get(); n = 1;
        if (v == tag) { v = get(); n = get(); if (!n) break; }
        do {
            if (pos >= 192 && pos < 29 * 32) rd_nt[pos - 192] = v;
            else if (pos >= 960 && pos < 1024) rd_at[pos - 960] = v;   /* (attributs) */
            ++pos;
        } while (--n);
    }
    return 0;
}

/* un pas de déroulé (s croissant) ou d'enroulement (s décroissant) sur les
   deux moitiés : rangée s en rouleau, la précédente (vers le fond) en toile
   ou rendue au court */
static void cov(u8 p, u8 back)
{
    u16 m = 1u << p;
    if (back) rd_cov &= ~m; else rd_cov |= m;
    push((u8)(0x80 | (p >> 1)));
    /* plis (rangées 6 à 28) : posés, ou rendus au court */
    p <<= 1;
    if (p >= 6 && p <= 28) push((u8)(p | (back ? 0 : 0x60)));
    if (++p >= 6 && p <= 28) push((u8)(p | (back ? 0 : 0x60)));
}
u16 __fastcall__ rd_step_f(u16 a)
{
    u8 s = (u8)(a & 0x7F), back = (u8)(a & 0x80);
    const u8 *t = top_f, *b = bot_f;
    u8 nt = 9, nb = 11;
    if (persp) {
        /* (3.38) perspective : la toile se propage par la couleur (palette des
           zones du court), elle en suit exactement la forme */
        if (s < 5) cov(top_p[s], back);
        if (s < 7) cov(bot_p[s], back);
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
