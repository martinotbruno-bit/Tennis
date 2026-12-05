/* Royal Martinot — (3.41) interruption pour la pluie, perspective : bouts
   du rouleau aux bords en biais du court (banque 25 ; appelée par send,
   rain2.c, banque 18). */
#include "game_int.h"
#include "app.h"
#include "gfx.h"

extern u8 rd_buf[64];
extern const u8 redge[198];   /* (assets_redge.c, généré par gen_assets.py) */

#pragma bss-name(push, "RAINBUF")
u8 e_x, e_n, e_l, e_r;
#pragma static-locals(on)
/* a : rangée y (bits 0-4 : 7, 9, 11, 13, 16 à 28), rangée du rouleau (bit
   11). Étendue de la rangée (table redge, calculée à la génération : tuiles
   du court depuis le milieu, jusqu'à la tuile du bord en biais) : e_x
   (première colonne), e_n (nombre de tuiles). Rangée du rouleau : chaque
   tuile de bord en partie hors du court reçoit un bout de rouleau à sa forme
   exacte (motif du tube là où la tuile a des pixels), dessiné dans un glyphe
   jamais affiché pendant la pluie (? ' en haut, + , en bas), rétabli à la
   reprise ; e_l / e_r : glyphe à poser aux bouts (0 : tuile pleine).
   Renvoie 0 si le tampon vidéo est plein (nouvel essai à la trame suivante). */
static const u8 tube0[8] = { 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00 };
u16 __fastcall__ rd_edge_f(u16 a)
{
    u8 y = (u8)(a & 31), s, r, m, g;
    const u8 *p = redge + (u8)(((y < 15 ? y - 7 : y - 8) >> 1) * 18), *q;
    e_x = p[0]; e_n = (u8)(p[1] + 1 - p[0]);
    e_l = e_r = 0;
    if (!(a & 0x800)) return 1;
    for (s = 0; s < 2; ++s) {
        q = p + 2 + (s << 3);
        g = 0;
        for (r = 0; r < 8; ++r) { m = q[r]; g |= m; rd_buf[r] = (u8)(tube0[r] & m); rd_buf[r + 8] = m; }
        if (!g) continue;
        g = (u8)(y < 15 ? (s ? 0x27 : 0x3F) : (s ? 0x2C : 0x2B));
        if (!vbuf_raw((u16)g << 4, rd_buf, 16)) return 0;
        if (s) e_r = g; else e_l = g;
    }
    return 1;
}
#pragma bss-name(pop)
