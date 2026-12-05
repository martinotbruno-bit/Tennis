/* Royal Martinot — (3.48) balles limites : caméra x 2 qui suit la balle
 * jusqu'au rebond (banque 22 : l'image ; l'animation : trkt.c, banque 19).
 *
 * Image : une bande de 16 tuiles de large du court à plat (toute sa
 * hauteur) agrandie deux fois : 32 x 60 tuiles, sur deux écrans empilés
 * (miroir horizontal du MMC3 : $2000 puis $2800) ; la caméra descend ou
 * monte avec la balle par le défilement vertical. Tuiles agrandies dans
 * la table $1000 (fond lu là pendant le zoom, comme zoom_build) ; balle,
 * ombre et traînée en sprites (table $0000). Sans les joueurs (agrandir
 * leurs poses à chaque trame dépasserait la mémoire vidéo d'un VBlank).
 * Les tampons sont ceux du zoom (highlight.c, ZOOMBUF) ; l'état de
 * l'animation est rangé au début de zb_nt (inutile dans ce cas). */
#include "game_int.h"
#include "app.h"
#include "court.h"
#include "gfx.h"
#include "trk.h"
extern u8 ctrl_swap;

#pragma static-locals(off)
#define PPU_DATA (*(volatile u8 *)0x2007)

extern u8 zb_at[64], zb_map[256], zb_q[80][4], zb_src[16], zb_out[16];
extern u8 rp_buf[160][16], rp_head, rp_count, hl_sbi, hl_sbx;
void load_court(void);

static const u8 dbl2[16] = { 0x00, 0x03, 0x0C, 0x0F, 0x30, 0x33, 0x3C, 0x3F,
                             0xC0, 0xC3, 0xCC, 0xCF, 0xF0, 0xF3, 0xFC, 0xFF };
/* sprites (couleurs de la palette de la balle) : balle (1, contour 2),
   ombre (2), point de la traînée (1) */
static const u8 t_spr[48] = {
    0x00, 0x38, 0x7C, 0x7C, 0x7C, 0x38, 0x00, 0x00,  0x38, 0x44, 0x82, 0x82, 0x82, 0x44, 0x38, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  0x00, 0x00, 0x00, 0x38, 0x7C, 0x38, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x18, 0x18, 0x00, 0x00, 0x00,  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

/* variables : emplacements fixes de zb_nt (plus court que la pile du C) */
#define bR   zb_nt[8]
#define bC   zb_nt[9]
#define bK   zb_nt[10]
#define bQ   zb_nt[11]
#define bN   zb_nt[12]
#define b0   zb_nt[13]
#define b1   zb_nt[14]
#define bNx  zb_nt[15]
#define bNq  zb_nt[16]
#define bX0  zb_nt[17]
#define bAv  zb_nt[18]
#define bSo  zb_nt[19]
#define bV   zb_nt[20]
#define bP   zb_nt[21]
#define bSx  zb_nt[22]
#define bSy  zb_nt[23]
#define bJ   zb_nt[24]
#define ROW  (zb_nt + 32)

static void vrd(u16 a, u8 *d)          /* 16 octets de la mémoire du PPU */
{
    register u8 i;
    vram_adr(a);
    i = PPU_DATA;                  /* (lecture différée : la première rend l'ancien tampon) */
    for (i = 0; i < 16; ++i) d[i] = PPU_DATA;
}

/* rend 1 si une caméra est possible (au moins 6 trames visibles avant le
   rebond, dans la bande) et construit l'image ; 0 sinon (rien n'est
   touché : le zoom ordinaire prend le relais) */
u16 __fastcall__ trk_build_f(u16 unused)
{
    register u8 i;
    s16 cx;
    (void)unused;
    bAv = (u8)(rp_count - (u8)(rp_head >= hl_sbi ? rp_head - hl_sbi : rp_head + 160 - hl_sbi));
    /* départ : jusqu'à 40 trames avant le rebond, balle visible ; bande
       centrée entre le rebond et ce départ (plus près du rebond) */
    bK = hl_sbi;
    for (bN = 0; bN < 40 && (u8)(bN + 2) < bAv; ++bN) {
        bR = (u8)(bK ? bK - 1 : 159);
        if (!rp_buf[bR][3]) break;
        bK = bR;
    }
    cx = hl_sbx + (((s16)rp_buf[bK][0] - hl_sbx) >> 2);
    bX0 = (u8)(cx < 64 ? 0 : cx > 192 ? 16 : (u8)((cx - 64) >> 3));
    T_X0 = (u8)(bX0 << 3);
    /* puis on ne garde que les trames dans la bande (balle entière) */
    bK = hl_sbi;
    for (i = 0; i < bN; ++i) {
        bR = (u8)(bK ? bK - 1 : 159);
        if ((u8)(rp_buf[bR][0] - T_X0) >= 124) break;
        bK = bR;
    }
    if (i < 6 || (u8)(hl_sbx - T_X0) >= 124) return 0;
    T_K = bK; T_S = 0; T_H = 0; T_N = 0;
    bR = rp_buf[bK][1];
    T_CAM = (u8)(bR < 60 ? 0 : bR > 180 ? 240 : (u8)((bR - 60) << 1));

    T_BK = pal_buf[0];
    pal_buf[0] = pal_buf[4] = pal_buf[8] = pal_buf[12] = pal_buf[16] = 0x30; pal_dirty = 1;
    fade_skip = 1; fade_lvl = 0;
    ppu_off();
    if (persp) {                        /* (image du court à plat : voir zoom_build) */
        bK = cfg.view; cfg.view = 0;
        vram_adr(0x2000); bank_call(BANK_EXTRAS, load_court);
        cfg.view = bK;
    }
    vram_adr(0x23C0);
    i = PPU_DATA;
    for (i = 0; i < 64; ++i) zb_at[i] = PPU_DATA;
    i = 0; do zb_map[i] = 0xFF; while (++i);
    bNx = 4; bNq = 0;
    /* rangées du court (4 à 29) d'abord : le public n'a que les places restantes */
    for (bR = 4; ; ) {
        vram_adr(NTADR(bX0, bR));
        i = PPU_DATA;
        for (i = 0; i < 16; ++i) ROW[i] = PPU_DATA;
        for (bC = 0; bC < 16; ++bC) {
            bK = ROW[bC];
            if (zb_map[bK] != 0xFF) continue;
            if (bNq >= 80) { zb_map[bK] = 0xFE; continue; }
            vrd((u16)bK << 4, zb_src);
            for (bQ = 0; bQ < 4; ++bQ) {
                bSo = 1;
                for (i = 0; i < 8; ++i) {
                    bN = (u8)(((bQ >> 1) << 2) + (i >> 1));
                    b0 = zb_src[bN]; b1 = zb_src[8 + bN];
                    if (bQ & 1) { b0 &= 15; b1 &= 15; } else { b0 >>= 4; b1 >>= 4; }
                    zb_out[i] = b0 = dbl2[b0]; zb_out[8 + i] = b1 = dbl2[b1];
                    if ((u8)(b0 + 1) > 1 || (u8)(b1 + 1) > 1 || b0 != zb_out[0] || b1 != zb_out[8]) bSo = 0;
                }
                if (bSo) bN = (u8)((zb_out[0] & 1) | (zb_out[8] & 2));
                else if (!bNx) bN = 0;
                else { bN = bNx; vram_adr(0x1000 + ((u16)bNx << 4)); for (i = 0; i < 16; ++i) vram_put(zb_out[i]); ++bNx; }
                zb_q[bNq][bQ] = bN;
            }
            zb_map[bK] = bNq++;
        }
        /* deux rangées agrandies : écran du haut (rangées 0 à 14) ou du bas */
        for (bQ = 0; bQ < 4; bQ += 2) {
            vram_adr((bR < 15 ? 0x2000 : 0x2800 - 15 * 64) + (u16)bR * 64 + (bQ << 4));
            for (bC = 0; bC < 16; ++bC) {
                bK = zb_map[ROW[bC]];
                if (bK >= 80) { vram_put(0); vram_put(0); }
                else { vram_put(zb_q[bK][bQ]); vram_put(zb_q[bK][bQ + 1]); }
            }
        }
        if (bR == 3) break;
        if (++bR == 30) bR = 0;
    }
    /* tuiles unies 0 à 3 */
    vram_adr(0x1000);
    for (bC = 0; bC < 4; ++bC)
        for (i = 0; i < 16; ++i) vram_put((u8)(((i < 8 ? bC & 1 : bC & 2)) ? 0xFF : 0));
    /* attributs : chaque tuile source devient un bloc de 16 x 16 */
    for (bN = 0; bN < 2; ++bN) {
        vram_adr(bN ? 0x2BC0 : 0x23C0);
        for (bR = 0; bR < 8; ++bR)
            for (bC = 0; bC < 8; ++bC) {
                bV = 0;
                for (bJ = 0; bJ < 4; ++bJ) {
                    bSx = (u8)(bX0 + bC * 2 + (bJ & 1)); bSy = (u8)(bN * 15 + bR * 2 + (bJ >> 1));
                    if (bSy > 29) bSy = 29;
                    bP = (u8)((zb_at[(bSy >> 2) * 8 + (bSx >> 2)] >> (((bSy & 2) << 1) | (bSx & 2))) & 3);
                    bV |= (u8)(bP << (bJ * 2));
                }
                vram_put(bV);
            }
    }
    /* sprites : tuiles 0 à 2 en $0000 */
    vram_adr(0x0000);
    for (i = 0; i < 48; ++i) vram_put(t_spr[i]);
    i = 0; do oam_buf[i] = 0xFF; while (i += 4);
    mirror_h(1);
    ctrl_swap = 0x18;
    scroll_x = 0;
    pal_buf[16 + 13] = 0x38; pal_buf[16 + 14] = 0x0F;   /* balle jaune, contour et ombre sombres */
    pal_buf[0] = pal_buf[4] = pal_buf[8] = pal_buf[12] = pal_buf[16] = T_BK; pal_dirty = 1;
    far_call(TRK_BANKT, (void *)trk_tick_f, 0);   /* (première position, défilement) */
    ppu_on();
    return 1;
}
