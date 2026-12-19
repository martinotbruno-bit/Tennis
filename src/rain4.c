/* Royal Martinot — (3.37) interruption pour la pluie : le court d'origine
   (rangées 6 à 28 et attributs), décompressé de la ROM (banque 23 ; la
   conduite de la scène : rain.c). */
#include "game_int.h"
#include "app.h"
#include "gfx.h"
#include "assets.h"

extern u8 rd_nt[23 * 32], rd_buf[64], rd_at[64];

#pragma bss-name(push, "RAINBUF")
static const u8 *rd_src;
static u8 rd_bank, rd_i;
#pragma static-locals(on)
/* le court d'origine : décompression RLE (format de vram_unrle, crt0.s)
   lue par blocs de 64 octets dans la banque des courts */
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
#pragma bss-name(pop)
