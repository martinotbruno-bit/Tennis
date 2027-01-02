/* Londres 1903 — moteur : types, matériel, sprites, textes, sons. */
#ifndef LIB_H
#define LIB_H

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;

#define PAD_A      0x80
#define PAD_B      0x40
#define PAD_SELECT 0x20
#define PAD_START  0x10
#define PAD_UP     0x08
#define PAD_DOWN   0x04
#define PAD_LEFT   0x02
#define PAD_RIGHT  0x01

extern u8 frame_cnt, pal_dirty, fade, scroll_x, scroll_y, scroll_nt, vbuf_n, pad, pad_new, split_y;
#pragma zpsym("frame_cnt")
#pragma zpsym("pal_dirty")
#pragma zpsym("fade")
#pragma zpsym("scroll_x")
#pragma zpsym("scroll_y")
#pragma zpsym("scroll_nt")
#pragma zpsym("vbuf_n")
#pragma zpsym("pad")
#pragma zpsym("pad_new")
#pragma zpsym("split_y")
extern u8 pal_buf[32];
extern u8 vbuf[192];
extern u8 oam[256];

void wait_frame(void);
void ppu_off(void);
void ppu_on(void);
void __fastcall__ vram_adr(u16 a);
void __fastcall__ vram_put(u8 v);
void __fastcall__ vram_fill(u8 v, u16 n);
void __fastcall__ set_bank(u8 b);
void __fastcall__ vram_unrle(const u8 *p);
void __fastcall__ vram_tiles(const u8 *p);
u8 rand8(void);
void bail(void);                        /* START : fin immédiate de la séquence (crt0.s) */

void __fastcall__ music_play(u8 n);
void music_stop(void);
extern u8 sfx_lock[4];
extern u8 music_cur;


/* moteur (lib.c) */
extern u8 skip;                         /* START : la séquence est passée */
void frame(void);                       /* fin d'image : sprites, sons, manette */
void wait(u8 n);
void fade_in(void);
void fade_out(void);
void scene_split(const u8 *chr2, u8 row);   /* (avant load_scene : fond coupé à la rangée row) */
void load_scene(u8 sc, const u8 *chr, const u8 *nt, const u8 *nt1, const u8 *pal);
void set_pal(const u8 *p);              /* 16 couleurs du fond */
void spr_pal(void);
extern u8 zl0, zr0, zl1, zr1;
u8 spr_n(void);
u8 row_load(u8 y);
void spr_zone(const u8 *m, s16 x, u8 y, u8 flip);
void spr(const u8 *meta, u8 x, u8 y, u8 flip);
void spr_x(const u8 *meta, s16 x, u8 y, u8 flip);   /* x hors de l'écran : morceaux coupés */
void vb_text(u8 x, u8 y, const char *s);
void vb_row(u8 y, const u8 *p);         /* 32 tuiles */
#define CAP_Y 1                         /* lignes du cartouche : rangées 1 et 2 */
void caption(const char *l1, const char *l2);   /* cartouche fixe : tapé lettre par lettre */
void nt_patch(const u8 *p);              /* image d'animation d'un décor (gen_gfx) */
u8 caption_busy(void);                  /* texte encore en cours d'effacement ou de frappe */
void caption_off(void);
void sfx(u8 n);
void flash(u8 n);                       /* éclair blanc n images */
#define SFX_SQUEAK 1
#define SFX_SMASH  2
#define SFX_SCREAM 3
#define SFX_DING   4
#define SFX_THUNDER 5
#define SFX_LAUGH  6
#define SFX_CHEER  7
#define SFX_STEP   8
#define SFX_SWORD  9

#endif
