/* Royal Martinot — (3.37) interruption pour la pluie : écritures du court,
   envoi des rangées (banque 18 ; la conduite de la scène : rain.c). */
#include "game_int.h"
#include "app.h"
#include "gfx.h"
#include "assets.h"

extern u8 rq_n, rq_a[12], npl;


extern u8 rd_nt[23 * 32], rd_buf[64], rd_row[32], rd_at[64];
extern u16 rd_cov;

#define T_TARP 0x3E
#define T_ROLL 0x3F

#pragma bss-name(push, "RAINBUF")
#pragma static-locals(on)
/* le court d'origine (rangées 6 à 28) : décompression RLE (format de
   vram_unrle, crt0.s) lue par blocs de 64 octets dans la banque des courts */
/* opérations : bits 0-4 rangée, bits 5-6 : 0 court d'origine, 1 toile,
   2 rouleau */
static u8 send(u8 op)
{
    u8 a, n, k, v, q;
    u16 o;
    if (op & 0x80) {
        /* rangée d'attributs : chaque zone de la palette du court (0), dans
           une paire de rangées couverte, passe sur la palette 1 (la toile) */
        k = (u8)((op & 7) << 3);
        for (a = 0; a < 8; ++a) {
            v = rd_at[k + a];
            for (q = 0; q < 8; q += 2)
                if (!((v >> q) & 3) && ((rd_cov >> ((op & 7) * 2 + (q >> 2))) & 1)) v |= (u8)(1 << q);
            rd_row[a] = v;
        }
        return vbuf_raw(0x23C0 + k, rd_row, 8);
    }
    k = (u8)(op & 31);
    a = 6; n = 20;
    if (persp) {
        /* perspective (rouleau) : entre la première et la dernière tuile
           pleine du court (01) de la rangée */
        o = (u16)(k - 6) * 32;
        for (a = 0; a < 32 && rd_nt[o + a] != 1; ++a) ;
        if (a == 32) return 1;
        for (n = 31; rd_nt[o + n] != 1; --n) ;
        n = (u8)(n + 1 - a);
    }
    o = (u16)(k - 6) * 32 + a;
    k = (u8)(op >> 5);
    if (!k) return vbuf_raw(0x20C0 + o, rd_nt + o, n);
    k = (k == 2 && !persp) ? T_ROLL : T_TARP;   /* (perspective : $3E porte le rouleau, la toile est une couleur) */
    for (a = 0; a < n; ++a) rd_row[a] = k;   /* (pas de memset : il entrerait dans la banque fixe, pleine) */
    return vbuf_raw(0x20C0 + o, rd_row, n);
}
u16 __fastcall__ rd_flush_f(u16 u)
{
    u8 i = 0, j;
    while (i < rq_n && send(rq_a[i])) ++i;
    (void)u;
    for (j = 0; i < rq_n; ++i, ++j) rq_a[j] = rq_a[i];
    rq_n = j;
    return rq_n;
}

#pragma bss-name(pop)
