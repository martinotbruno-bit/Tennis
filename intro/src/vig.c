/* Londres 1903 — les gros plans et le titre (page haute de la banque 7 :
   appelés depuis le récit par des relais en RAM de cartouche, res.s). */
#include "lib.h"
#include "gfx.h"
#include "story.h"

#pragma code-name("S2CODE")
#pragma rodata-name("S2DATA")

/* gros plan : n images, petite animation en sprites selon la scène */
static const u8 * const panic_fr[PANIC_FRAMES] = { panic_a0, panic_a1, panic_a2 };
static const u8 * const mock_fr[4] = { mock_a0, mock_a1, mock_a0, mock_a2 };      /* « ha-ha » */
static const u8 * const stun_fr[4] = { stun_a0, stun_a1, stun_a0, stun_a2 };      /* balancier */
static const u8 * const eager_fr[4] = { eager_a0, eager_a1, eager_a0, eager_a2 };  /* regards, sourires */
static s8 ex, ey, gx, gy;
static const u8 * const ratmad_fr[RATMAD_FRAMES] = { ratmad_a0, ratmad_a1, ratmad_a2 };
static const s8 circ[16] = { 0, 3, 5, 6, 7, 6, 5, 3, 0, -3, -5, -6, -7, -6, -5, -3 };

void vig_run(u16 n, u8 mode)
{
    u8 k, t;
    while (n-- && !skip) {
        t = (u8)++tick;
        switch (mode) {
        case V_PANIC:                       /* rats à l'échelle sur le trottoir, regards affolés, cris */
            if ((t & 7) == 0) nt_patch(panic_fr[rand8() % PANIC_FRAMES]);
            if ((t & 3) == 0) { ex = (s8)((rand8() & 7) - 3); ey = (s8)((rand8() & 3) - 1); }
            if ((t & 3) == 2) { gx = (s8)((rand8() & 7) - 3); gy = (s8)((rand8() & 3) - 1); }
            spr_x(m_pups, (u8)(EYE_LX + ex), (u8)(EYE_LY + ey), 0);
            spr_x(m_pups, (u8)(EYE_LX + 24 + ex), (u8)(EYE_LY + ey), 0);
            spr_x(m_pupl, (u8)(EYE_GX + gx), (u8)(EYE_GY + gy), 0);
            spr_x(m_pupl, (u8)(EYE_GX + 24 + gx), (u8)(EYE_GY + gy), 0);
            k = (u8)((t >> 2) & 1);
            /* sur le trottoir, derrière les personnages : toute tuile qui touche un
               buste (dame x 32-99, monsieur x 144-219 à hauteur des rats) passe derrière,
               plus aucune ne recouvre un bord du costume */
            zl0 = 29; zr0 = 103; zl1 = 141; zr1 = 223;
            spr_zone(k ? m_ratg1 : m_ratg2, (u8)(t * 3), 226, 0);
            spr_zone(k ? m_ratg2 : m_ratg1, (u8)(200 - t * 2), 226, 1);
            k = (u8)(t & 31);
            if (k < 20) {
                spr_x(m_sweat, 30 - (k >> 1), (u8)(92 + k), 0);
                spr_x(m_sweat, 236 - (k >> 1), (u8)(100 + k), 0);
            }
            break;
        case V_RAT:                         /* le rat fou : yeux qui tournent, gueule, bave */
            if ((t & 3) == 0) nt_patch(ratmad_fr[rand8() % RATMAD_FRAMES]);
            k = (u8)(t >> 1);
            spr_x(m_pupl, (u8)(RM_EX1 + circ[k & 15]), (u8)(RM_EY + circ[(k + 4) & 15]), 0);
            k = (u8)(t * 3 >> 1);
            spr_x(m_pups, (u8)(RM_EX2 - circ[k & 15]), (u8)(RM_EY + 2 + circ[(k + 4) & 15]), 0);
            k = (u8)(t & 31);
            if (k < 24) {
                spr_x(m_sweat, 104, (u8)(186 + k), 0);
                spr_x(m_sweat, 152, (u8)(190 + (k >> 1)), 0);
            }
            break;
        case V_HERO:                        /* éclats sur le cadre de la raquette */
            spr_x((t >> 2) & 1 ? m_star1 : m_star2, 40 + ((t >> 4) & 3) * 12, (u8)(42 + ((t >> 5) & 1) * 40), 0);
            spr_x((t >> 3) & 1 ? m_star2 : m_star1, 84, 56, 0);
            break;
        case V_LAUGH:                       /* larmes de rire */
            k = (u8)(t & 15);
            if ((t & 7) == 0) nt_patch(mock_fr[(t >> 3) & 3]);
            spr_x(m_sweat, 32, (u8)(160 + k), 0);
            spr_x(m_sweat, 82, (u8)(152 + k), 0);
            break;
        case V_EAGER:                       /* « il nous faut des raquettes ! » : regards décidés */
            if ((t & 15) == 0) nt_patch(eager_fr[(t >> 4) & 3]);
            break;
        case V_STUN:                        /* « ! » au-dessus des têtes */
            if ((t & 7) == 0) nt_patch(stun_fr[(t >> 3) & 3]);
            if ((t & 16) == 0) {
                spr_x(m_excl, 36, 88, 0); spr_x(m_excl, 98, 84, 0);
                spr_x(m_excl, 160, 86, 0); spr_x(m_excl, 228, 84, 0);
            }
            break;
        }
        frame();
    }
}

void vignette(u8 bank, const u8 *chr, const u8 *nt, const u8 *pal,
                     const char *a, const char *b, u16 n, u8 mode)
{
    fade_out();
    load_scene(bank, chr, nt, 0, pal);
    ppu_on();
    fade_in();
    caption(a, b);
    vig_run(n, mode);
}

/* --- titre -------------------------------------------------------- */
void title(void)
{
    u16 n;
    u8 t, k;
    static const u8 bx[3] = { 0, 90, 170 }, by[3] = { 84, 100, 70 };
    load_scene(TITLE_BANK, title_chr, title_nt0, 0, title_pal);
    ppu_on();
    music_play(1);
    fade_in();
    for (n = 0; n < 330 && !skip; ++n) {
        t = (u8)n;
        if ((n % 24) == 0) {                /* la Tamise scintille doucement (deux bleus voisins) */
            pal_buf[10] ^= (0x11 ^ 0x12); pal_dirty = 1;
        }
        for (k = 0; k < 3; ++k)             /* mouettes qui longent le ciel */
            spr_x(((t >> 3) + k) & 1 ? m_bird1 : m_bird2, (u8)(bx[k] + (u8)((n * 3) >> 2)),   /* (n : jamais remis à zéro) */
                  (u8)(by[k] + (((t >> 4) + k) & 1)), 0);
        frame();
    }
    fade_out();
}


