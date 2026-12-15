/* Londres 1903 — l'adoubement par la reine et la naissance du tournoi
   « Royal Martinot ». */
#include "lib.h"
#include "gfx.h"
#include "story.h"

#pragma code-name("BANK2")
#pragma rodata-name("BANK2D")

/* étincelles autour d'un point */
static void sparkles(u8 cx, u8 cy, u8 t)
{
    static const s8 dx[6] = { -30, 26, -18, 34, -4, 14 };
    static const s8 dy[6] = { -10, -22, 18, 8, -34, 26 };
    u8 k;
    for (k = 0; k < 6; ++k)
        if (((t >> 3) + k) % 3)
            spr((((t >> 2) + k) & 1) ? m_star1 : m_star2, (u8)(cx + dx[k]), (u8)(cy + dy[k]), 0);
}

static void hold(u16 n, u8 cx, u8 cy)
{
    u8 t = 0;
    while (n-- && !skip) {
        if (cx) sparkles(cx, cy, t);
        ++t;
        frame();
    }
}

/* l'épée de la reine (sprite) : 0 levée, 1 en diagonale, 2 posée sur l'épaule */
static u8 sword;
static void hold_sw(u16 n)
{
    static const u8 *const sw[3] = { m_swu, m_swd, m_swf };
    while (n-- && !skip) {
        spr_x(sw[sword], HAND_X, HAND_Y, 0);
        frame();
    }
}

/* lever l'épée puis la poser sur l'épaule de Bruno, « ting » */
static void dub(void)
{
    sword = 1; hold_sw(8);
    sword = 0; hold_sw(30);
    sword = 1; hold_sw(8);
    sword = 2; sfx(SFX_SWORD); hold_sw(70);
}

void knight(void)
{
    fade_out();
    scene_split(throne_chr2, THRONE_SPLIT);
    load_scene(THRONE_BANK, throne_chr, throne_nt0, 0, throne_pal);
    ppu_on();
    music_play(5);
    sword = 0;
    fade_in();
    caption("LA REINE ELISABETH II RECOIT", "LE HEROS DE LONDRES...");
    hold_sw(300);
    caption("PAR CETTE EPEE, JE VOUS FAIS", "CHEVALIER DU ROYAUME !");
    dub();
    dub();
    sword = 1; hold_sw(8);
    sword = 0; hold_sw(60);
    caption("RELEVEZ-VOUS,", "SIR BRUNO MARTINOT !");
    sfx(SFX_DING);
    {
        u8 t = 0;
        u16 n = 330;
        while (n-- && !skip) {
            spr_x(m_swu, HAND_X, HAND_Y, 0);
            sparkles(104, 130, t++);
            frame();
        }
    }
}

void finale(void)
{
    u8 k;
    fade_out();
    load_scene(LOGO_BANK, logo_chr, logo_nt0, 0, logo_pal);
    ppu_on();
    music_play(6);
    fade_in();
    hold(60, 128, 30);
    vb_text(6, 22, "EN L'HONNEUR DE SON");
    vb_text(8, 23, "EXPLOIT EST CREE");
    hold(60, 128, 30);
    vb_text(4, 25, "LE TOURNOI DE TENNIS DU");
    vb_text(9, 26, "ROYAL MARTINOT");
    hold(240, 128, 30);
    for (k = 0; k < 8 && !skip; ++k) {      /* « appuie sur START » qui clignote */
        vb_text(8, 28, (k & 1) ? "                " : "APPUIE SUR START");
        hold(30, 128, 30);
    }
    fade_out();
}
