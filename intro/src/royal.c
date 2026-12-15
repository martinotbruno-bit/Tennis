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

void knight(void)
{
    fade_out();
    load_scene(THRONE_BANK, throne_chr, throne_nt0, 0, throne_pal);
    ppu_on();
    music_play(5);
    fade_in();
    caption("LA REINE ELISABETH II RECOIT", "LE HEROS DE LONDRES...");
    hold(300, 0, 0);
    caption("PAR CETTE EPEE, JE VOUS FAIS", "CHEVALIER DU ROYAUME !");
    sfx(SFX_SWORD);
    hold(120, 0, 0);
    sfx(SFX_SWORD);
    hold(180, 0, 0);
    caption("RELEVEZ-VOUS,", "SIR BRUNO MARTINOT !");
    sfx(SFX_DING);
    hold(330, 56, 150);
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
