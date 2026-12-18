/* Londres 1903 — l'adoubement par la reine et la naissance du tournoi
   « Royal Martinot ». */
#include "lib.h"
#include "gfx.h"
#include "story.h"

#pragma code-name("S2CODE")   /* (page haute de la banque 7, avec les gros plans) */
#pragma rodata-name("S2DATA")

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

/* la salle vit : flammes du candélabre, éclats sur la couronne */
static u8 at;
static void throne_anim(void)
{
    static const u8 *const fr[3] = { throne_a0, throne_a1, throne_a2 };
    static const u8 gx[4] = { 194, 210, 200, 186 };
    static const u8 gy[4] = { 50, 56, 42, 58 };
    u8 g;
    ++at;
    if ((at & 7) == 0) nt_patch(fr[(at >> 3) % 3]);
    if ((at & 63) < 14) {
        g = (at >> 6) & 3;
        spr(((at >> 2) & 1) ? m_star1 : m_star2, gx[g], gy[g], 0);
    }
}

/* l'épée de la reine (sprite) : 0 levée, 1 en diagonale, 2 posée sur l'épaule */
static u8 sword;
static void hold_sw(u16 n)
{
    static const u8 *const sw[3] = { m_swu, m_swd, m_swf };
    while (n-- && !skip) {
        spr_x(sw[sword], HAND_X, HAND_Y, 0);
        throne_anim();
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
    caption("LA REINE ÉLISABETH II REÇOIT", "LE HÉROS DE LONDRES...");
    hold_sw(300);
    caption("PAR CETTE ÉPÉE, JE VOUS FAIS", "CHEVALIER DU ROYAUME !");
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
            sparkles(110, 120, t++);
            throne_anim();
            frame();
        }
    }
}

/* une ligne centrée, tapée lettre par lettre */
static void type_line(u8 y, const char *t)
{
    static char one[2];
    u8 n = 0, x;
    while (t[n]) ++n;
    x = (u8)((32 - n) >> 1);
    one[1] = 0;
    while (*t && !skip) {
        one[0] = *t++;
        if (one[0] != ' ') vb_text(x, y, one);
        ++x;
        frame(); frame(); frame();
    }
}

static const char * const epilog[] = {
    "C'EST AINSI QUE BRUNO MARTINOT",
    "SAUVA LONDRES DE LA GRANDE",
    "INVASION DE RATS DE 1903.",
    "",
    "POUR LUI RENDRE HOMMAGE,",
    "LA REINE DÉCIDA QU'UN TOURNOI",
    "SE TIENDRAIT CHAQUE ANNÉE",
    "EN SON NOM, AFIN QUE NUL",
    "N'OUBLIE JAMAIS CET EXPLOIT.",
};

void finale(void)
{
    u8 k;
    /* l'épilogue : le récit, puis le nom du tournoi */
    fade_out();
    load_scene(EPILOG_BANK, epilog_chr, epilog_nt0, 0, epilog_pal);
    ppu_on();
    music_play(6);
    fade_in();
    for (k = 0; k < sizeof epilog / sizeof epilog[0] && !skip; ++k) {
        type_line((u8)(9 + k * 2 - (k > 3)), epilog[k]);
        wait(k == 2 ? 50 : 12);
    }
    wait(200);
    fade_out();
    load_scene(LOGO_BANK, logo_chr, logo_nt0, 0, logo_pal);
    ppu_on();
    fade_in();
    hold(60, 128, 30);
    type_line(23, "LE TOURNOI DE TENNIS");
    hold(240, 128, 30);
    for (k = 0; k < 8 && !skip; ++k) {      /* « appuie sur START » qui clignote */
        vb_text(8, 26, (k & 1) ? "                " : "APPUIE SUR START");
        hold(30, 128, 30);
    }
    fade_out();
}
