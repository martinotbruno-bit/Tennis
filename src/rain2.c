/* Royal Martinot — (3.37) interruption pour la pluie : écritures du court,
   envoi des rangées (banque 18 ; la conduite de la scène : rain.c). */
#include "game_int.h"
#include "app.h"
#include "gfx.h"
#include "assets.h"

extern u8 rq_n, rq_a[8], npl;
extern s16 plx[4], ply[4];
extern u8 psh_x[4], psh_y[4];
extern u8 rd_nt[23 * 32], rd_buf[64], rd_row[32];

#define T_TARP 0x3E
#define T_ROLL 0x3F
#define T_FOLD 0x2B

#pragma bss-name(push, "RAINBUF")
#pragma static-locals(on)
/* le court d'origine (rangées 6 à 28) : décompression RLE (format de
   vram_unrle, crt0.s) lue par blocs de 64 octets dans la banque des courts */
/* opérations : bits 0-4 rangée, bits 5-6 : 0 court d'origine, 1 toile,
   2 rouleau */
static u8 send(u8 op)
{
    u8 a, n, k, f;
    u16 o;
    k = (u8)(op & 31);
    if (persp) {
        /* perspective : de la première à la dernière tuile pleine du court
           (01) de la rangée, élargies de 2 tuiles (lignes de côté en biais,
           angles) ; lignes de fond : la rangée voisine */
        f = (u8)(k == 6 ? 7 : k == 27 ? 26 : k);
        o = (u16)(f - 6) * 32;
        for (a = 0; a < 31 && rd_nt[o + a] != 1; ++a) ;
        for (n = 31; n && rd_nt[o + n] != 1; --n) ;
        a -= 2; n += 2;
        if (a < 6) a = 6;
        if (n > 25) n = 25;   /* (au-delà : palette des tribunes) */
        n = (u8)(n + 1 - a);
    } else { a = 6; n = 20; }
    o = (u16)(k - 6) * 32 + a;
    f = (u8)(k * 5 + a);               /* (plis : une tuile sur 7, décalés d'une rangée à l'autre) */
    k = (u8)(op >> 5);
    if (!k) return vbuf_raw(0x20C0 + o, rd_nt + o, n);
    for (a = 0; a < n; ++a, ++f) rd_row[a] = k == 2 ? T_ROLL : (f % 7) ? T_TARP : T_FOLD;   /* (pas de memset : il entrerait dans la banque fixe, pleine) */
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
