/* Londres 1903 — moteur : sprites (ordre fixe, sprite 0 de la coupure), textes,
   fondus, bruitages (écrits ici, la musique cède la voie : sfx_lock). */
#include "lib.h"
#include "gfx.h"

#define APU(r) (*(volatile u8 *)(0x4000 + (r)))

u8 skip;
u8 oi;                                  /* prochain sprite (aussi pour spr_x, en assembleur) */
u8 rot;                                 /* départ tournant (8 sprites par ligne) */
/* légendes : cartouche fixe du décor, texte tapé lettre par lettre */
static const char *cap_want[2];         /* texte demandé (2 lignes) */
static const char *cap_have[2];         /* texte affiché */
static u8 cap_len[2], cap_shown[2], cap_x[2], cap_t;
static void cap_step(void);
static void patch_flush(void);
static const u8 *pend;

/* --- sprites -------------------------------------------------------- */
static void spr_put(u8 y, u8 t, u8 a, u8 x)
{
    u8 k;
    if (oi == 64) return;
    k = (u8)((oi + rot) & 63);
    k <<= 2;
    oam[k] = (u8)(y - 1);
    oam[k + 1] = t;
    oam[k + 2] = a;
    oam[k + 3] = x;
    ++oi;
}

/* spr_x : dans sprx.s (assembleur) */

/* nombre de sprites déjà posés, et ceux qui touchent la rangée de 8 lignes
   commençant en y (la NES efface la 9e tuile d'une ligne) */
u8 spr_n(void)
{
    return oi;
}

/* row_load : dans sprx.s (assembleur, un seul passage) */

/* comme spr_x, mais derrière le décor seulement pour les tuiles qui
   touchent les colonnes [zl0, zr0] ou [zl1, zr1] (les personnages des gros
   plans) : ailleurs, devant le décor (les joints du trottoir) */
u8 zl0, zr0, zl1, zr1;
void spr_zone(const u8 *m, s16 x, u8 y, u8 flip)
{
    u8 n = *m++, dx, dy, t, a, t2;
    s16 px;
    while (n--) {
        dx = *m++; dy = *m++; t = *m++; a = *m++;
        if (flip & 1) { px = x - (s8)dx - 8; a ^= 0x40; }
        else px = x + (s8)dx;
        if (px < 0 || px > 248) continue;
        t2 = (u8)((u8)px + 4);              /* (milieu de la tuile : une tuile à cheval sur le bord reste devant,
                                               les joints voisins ne la coupent pas) */
        if ((t2 >= zl0 && t2 <= zr0) || (t2 >= zl1 && t2 <= zr1)) a |= 0x20;
        spr_put((u8)(y + (s8)dy), t, a, (u8)px);
    }
}

void spr(const u8 *m, u8 x, u8 y, u8 flip)
{
    spr_x(m, x, y, flip);
}

/* --- sons ----------------------------------------------------------- */
static u8 sfx_n, sfx_t;
static u16 sfx_p;

extern u8 snd_mode;                     /* (crt0.s) réglage SON du jeu : 2, aucun son */
void sfx(u8 n)
{
    if (snd_mode == 2) return;
    sfx_n = n; sfx_t = 0;
}

/* bruitages : sur le carré 2 (accompagnement) et le bruit, jamais sur le carré 1
   qui porte la mélodie : la musique reste stable même avec beaucoup de bruitages */
static void sfx_tick(void)
{
    u8 t = sfx_t++;
    switch (sfx_n) {
    case SFX_SQUEAK:                    /* couinement : aigu qui monte */
        if (t == 0) { sfx_lock[1] = 10; APU(0x05) = 0x08; APU(0x07) = 0; sfx_p = 0x70; }
        if (t < 9) { APU(0x04) = 0x96; sfx_p -= 6; APU(0x06) = (u8)sfx_p; }
        else sfx_n = 0;
        break;
    case SFX_SMASH:                     /* « tchac ! » : bruit sec puis sifflement */
        if (t == 0) { sfx_lock[3] = 12; APU(0x0C) = 0x3F; APU(0x0E) = 0x03; APU(0x0F) = 0x18;
                      sfx_lock[1] = 22; APU(0x04) = 0x5C; APU(0x05) = 0x8A; APU(0x06) = 0x40; APU(0x07) = 0x08; }
        if (t == 4) APU(0x0C) = 0x38;
        if (t == 10) APU(0x0C) = 0x30;
        if (t > 21) sfx_n = 0;
        break;
    case SFX_SCREAM:                    /* cri : aigu qui tremble et descend */
        if (t == 0) { sfx_lock[1] = 40; APU(0x05) = 0x08; APU(0x07) = 0; sfx_p = 0x60; }
        if (t < 39) { APU(0x04) = (u8)(0x50 | (t < 30 ? 8 : (39 - t))); sfx_p += (t & 4) ? 3 : 0; APU(0x06) = (u8)(sfx_p + ((t & 2) ? 4 : 0)); }
        else sfx_n = 0;
        break;
    case SFX_DING:                      /* étoile : « ting » */
        if (t == 0) { sfx_lock[1] = 30; APU(0x05) = 0x08; APU(0x04) = 0x16; APU(0x06) = 0x2A; APU(0x07) = 0xE0; }   /* (4.02f : cristallin, plus aigu, son fin (rapport cyclique 12,5 %), moins fort, 16 trames ; avant, la note finissait tout bas pendant 4 s) */
        if (t < 15) APU(0x04) = (u8)(0x10 | (6 - (t / 3)));
        else sfx_n = 0;
        break;
    case SFX_THUNDER:                   /* tonnerre : grondement grave qui s'éteint */
        if (t == 0) { sfx_lock[3] = 70; APU(0x0E) = 0x0F; APU(0x0F) = 0x18; }
        if (t < 69) APU(0x0C) = (u8)(0x30 | (15 - (t / 5)));
        else sfx_n = 0;
        break;
    case SFX_LAUGH:                     /* « ha ! ha ! ha ! » */
        if (t == 0) { sfx_lock[1] = 48; APU(0x05) = 0x08; APU(0x07) = 0; }
        if (t < 48) { u8 k = (u8)(t & 15); APU(0x04) = (u8)(k < 8 ? 0x58 - k : 0x50); APU(0x06) = (u8)(0xA0 - (t >> 1)); }
        else sfx_n = 0;
        break;
    case SFX_CHEER:                     /* clameur */
        if (t == 0) { sfx_lock[3] = 60; APU(0x0E) = 0x05; APU(0x0F) = 0x18; }
        if (t < 59) APU(0x0C) = (u8)(0x30 | (t < 40 ? 6 + (t & 3) : (59 - t) / 3));
        else sfx_n = 0;
        break;
    case SFX_STEP:
        if (t == 0) { sfx_lock[3] = 3; APU(0x0C) = 0x34; APU(0x0E) = 0x0C; APU(0x0F) = 0x18; }
        else sfx_n = 0;
        break;
    case SFX_SWORD:                     /* épée sur l'épaule : « ting » grave */
        if (t == 0) { sfx_lock[1] = 40; APU(0x05) = 0x08; APU(0x04) = 0x9C; APU(0x06) = 0x80; APU(0x07) = 0x08; }
        if (t < 39) APU(0x04) = (u8)(0x90 | (12 - (t / 4)));
        else sfx_n = 0;
        break;
    }
}

/* --- image ---------------------------------------------------------- */
void frame(void)
{
    u8 k;
    for (k = oi; k < 64; ++k) oam[(u8)((k + rot) & 63) << 2] = 0xF8;
    if (split_y) {                      /* sprite 0 : 2 points sur la dernière ligne du haut, derrière le cadre */
        oam[0] = (u8)(split_y * 8 - 9); oam[1] = TILE_S0; oam[2] = 0x20; oam[3] = 247;
    }
    patch_flush();
    cap_step();
    wait_frame();
    oi = split_y ? 1 : 0;
    /* (ordre fixe : tourner l'ordre faisait clignoter les personnages superposés) */
    if (sfx_n) sfx_tick();
    if (pad_new & PAD_START) bail();     /* (manette lue par la NMI) : retour au jeu tout de suite */
    pad_new = 0;
}

void wait(u8 n)
{
    while (n-- && !skip) frame();
}

void fade_in(void)
{
    while (fade) { --fade; pal_dirty = 1; frame(); frame(); frame(); }
}

void fade_out(void)
{
    while (fade < 4) { ++fade; pal_dirty = 1; frame(); frame(); frame(); }
}

void flash(u8 n)
{
    u8 k, s[16];
    for (k = 0; k < 16; ++k) { s[k] = pal_buf[k]; pal_buf[k] = 0x30; }
    pal_buf[0] = 0x30;
    pal_dirty = 1;
    while (n--) frame();
    for (k = 0; k < 16; ++k) pal_buf[k] = s[k];
    pal_dirty = 1;
}

void set_pal(const u8 *p)
{
    u8 k;
    for (k = 0; k < 16; ++k) pal_buf[k] = p[k];
    pal_buf[16] = p[0];
    pal_dirty = 1;
}

/* sprites : 0 messieurs, 1 dames, 2 rats, 3 Bruno et étoiles */
static const u8 spal[16] = { 0x0F, 0x0F, 0x37, 0x30, 0x0F, 0x15, 0x37, 0x30, 0x0F, 0x07, 0x17, 0x35, 0x0F, 0x30, 0x37, 0x17 };
void spr_pal(void)
{
    u8 k;
    for (k = 1; k < 16; ++k) pal_buf[16 + k] = spal[k];
    pal_dirty = 1;
}

static const u8 *nx_chr2;
static u8 nx_split;
void scene_split(const u8 *chr2, u8 row)
{
    nx_chr2 = chr2; nx_split = row;
}

/* (crt0.s) pages en place : rétablies après un chargement */
extern u8 sh6, sh7;
#pragma zpsym("sh6")
#pragma zpsym("sh7")
void __fastcall__ map_pages(u16 p);

/* suites d'un morceau coupé (gen_gfx : scene_cont), chacune dans sa
   banque, dans l'ordre de la table (3.96 : plusieurs suites possibles) */
static void more(u8 key, u8 tiles)
{
    const u8 *t;
    for (t = scene_cont; *t != 0xFF; t += 4)
        if (*t == key) {
            set_bank(t[1]);
            if (tiles) vram_tiles(*(const u8 * const *)(t + 2));
            else vram_unrle(*(const u8 * const *)(t + 2));
        }
}

void load_scene(u8 sc, const u8 *chr, const u8 *nt, const u8 *nt1, const u8 *pal)
{
    const u8 *sb = scene_bank + (sc << 2);   /* banques des tuiles, tuiles du bas, écrans */
    u16 keep = sh6 | (sh7 << 8);
    ppu_off();
    scroll_x = scroll_y = scroll_nt = 0;
    split_y = 0;
    cap_want[0] = cap_want[1] = cap_have[0] = cap_have[1] = 0;
    cap_shown[0] = cap_shown[1] = 0;
    cap_len[0] = cap_len[1] = 0;
    pend = 0;            /* (sinon l'ancienne légende se « retape » depuis un pointeur nul) */
    set_bank(sb[0]);
    vram_adr(0x0000);
    vram_tiles(chr);
    sc <<= 2;
    more(sc, 1);
    set_bank(FONT_BANK);
    vram_adr((u16)FONT_FIRST << 4);
    vram_tiles(font_chr);
    set_bank(SPR_BANK);
    vram_adr(0x1000);
    vram_tiles(spr_chr);
    if (nx_split) { set_bank(sb[1]); vram_adr(0x1000 + SPR_TILES * 16); vram_tiles(nx_chr2); more(sc + 1, 1); }
    set_bank(sb[2]);
    vram_adr(0x2000);
    vram_unrle(nt);
    more(sc + 2, 0);
    if (nt1) { set_bank(sb[3]); vram_adr(0x2400); vram_unrle(nt1); more(sc + 3, 0); }   /* (2e écran : scroll_nt = 1) */
    map_pages(keep);
    split_y = nx_split; nx_split = 0;
    oi = split_y ? 1 : 0;
    oam[0] = (u8)(split_y * 8 - 9); oam[1] = TILE_S0; oam[2] = 0x20; oam[3] = 247;   /* (prêt dès ppu_on) */
    if (!split_y) oam[0] = 0xF8;
    set_pal(pal);
    spr_pal();
}

/* --- textes --------------------------------------------------------- */
static u8 vb_open(u16 adr, u8 n)
{
    u8 i;
    while (vbuf_n + n + 3 > 72) frame();     /* (retour vertical : 2 rangées au plus) */
    i = vbuf_n;
    vbuf[i] = (u8)(adr >> 8); vbuf[i + 1] = (u8)adr; vbuf[i + 2] = n;
    vbuf_n = (u8)(i + 3 + n);
    vbuf[vbuf_n] = 0xFF;
    return (u8)(i + 3);
}

void vb_text(u8 x, u8 y, const char *s)
{
    u8 n = 0, i;
    while (s[n]) ++n;
    if (!n) return;
    i = vb_open((u16)(0x2000 + (u16)y * 32 + x), n);
    while (*s) vbuf[i++] = font_map[(u8)(*s++ - 0x20)];
}

/* image d'animation d'un décor : suites [adresse, n, tuiles], $FF à la fin */
/* patch du décor : envoyé par morceaux à chaque image, dans la place libre
   du tampon (jamais d'image vide de sprites au milieu d'un dessin) */
static void patch_flush(void)
{
    u8 n, i;
    while (pend) {
        if (*pend == 0xFF) { pend = 0; break; }
        n = pend[2];
        if (vbuf_n + n + 3 > 72) break;
        i = vb_open((u16)(((u16)pend[0] << 8) | pend[1]), n);
        pend += 3;
        while (n--) vbuf[i++] = *pend++;
    }
}

void nt_patch(const u8 *p)
{
    pend = p;
    patch_flush();
}

void vb_row(u8 y, const u8 *p)
{
    u8 i = vb_open((u16)(0x2000 + (u16)y * 32), 32), k;
    for (k = 0; k < 32; ++k) vbuf[i++] = p[k];
}

static u8 slen(const char *t)
{
    u8 n = 0;
    if (t) while (t[n]) ++n;
    return n;
}

void caption(const char *l1, const char *l2)
{
    cap_want[0] = l1; cap_want[1] = l2;
}

void caption_off(void)
{
    cap_want[0] = cap_want[1] = 0;
}

u8 caption_busy(void)
{
    return (u8)(cap_have[0] != cap_want[0] || cap_have[1] != cap_want[1]
                || cap_shown[0] < cap_len[0] || cap_shown[1] < cap_len[1]);
}

/* une étape par image : effacer l'ancien texte (2 lettres), puis taper le
   nouveau (1 lettre toutes les 2 images) */
static void cap_put(u8 l, u8 k, u8 t)
{
    u8 i = vb_open((u16)(0x2000 + (u16)(CAP_Y + l) * 32 + cap_x[l] + k), 1);
    vbuf[i] = t;
}

static void cap_step(void)
{
    u8 l, n;
    if (vbuf_n > 60) return;
    if (cap_have[0] != cap_want[0] || cap_have[1] != cap_want[1]) {
        for (n = 0; n < 2; ++n) {
            l = cap_shown[1] ? 1 : 0;
            if (!cap_shown[l]) {               /* tout est effacé : nouveau texte */
                for (l = 0; l < 2; ++l) {
                    cap_have[l] = cap_want[l];
                    cap_len[l] = slen(cap_have[l]);
                    cap_x[l] = (u8)((32 - cap_len[l]) >> 1);
                    cap_shown[l] = 0;
                }
                cap_t = 0;
                return;
            }
            --cap_shown[l];
            cap_put(l, cap_shown[l], FONT_FIRST);
        }
        return;
    }
    if (++cap_t & 1) return;
    l = cap_shown[0] < cap_len[0] ? 0 : 1;
    if (cap_shown[l] < cap_len[l]) {
        cap_put(l, cap_shown[l], font_map[(u8)(cap_have[l][cap_shown[l]] - 0x20)]);
        ++cap_shown[l];
    }
}

