/* Londres 1903 — l'histoire : la promenade, l'invasion des rats, Bruno
   Martinot et sa raquette, la grande chasse, le triomphe, l'adoubement par
   la reine et la naissance du tournoi « Royal Martinot ». */
#include "lib.h"
#include "gfx.h"
#include "story.h"

#pragma code-name("BANK2")
#pragma rodata-name("BANK2D")

/* --- acteurs -------------------------------------------------------- */
#define NA 24
enum { K_NONE, K_GENT, K_LADY, K_RAT, K_FLY, K_BRUNO, K_STAR, K_EXCL, K_CONF, K_CARRY };
enum { S_WALK, S_RUN, S_CLIMB, S_PERCH, S_IDLE, S_HIT, S_SHOP, S_GONE };

static u8 a_k[NA], a_s[NA], a_t[NA], a_f[NA], a_y[NA], a_p[NA], a_r[NA];
static s16 a_x[NA];
static s8 a_vx[NA], a_vy[NA];
static u8 a_fx[NA], a_fy[NA];           /* sous-pixels des projectiles */
static u8 start;                        /* ordre de tracé tournant */
static u8 smashing;                     /* tout le monde a une raquette */
static u8 rat_rate;                     /* rats qui arrivent (0 : plus aucun) */
static u8 tick;

/* places : 0-7 personnages, 8-19 rats et projectiles, 20-23 effets */
static u8 spawn(u8 k, s16 x, u8 y)
{
    u8 i = 0, e = NA;
    if (k == K_RAT) { i = 8; e = 20; }
    else if (k == K_STAR || k == K_EXCL || k == K_CONF) i = 8;
    for (; i < e; ++i)
        if (!a_k[i]) {
            a_k[i] = k; a_x[i] = x; a_y[i] = y; a_s[i] = 0; a_t[i] = 0;
            a_f[i] = 0; a_vx[i] = 0; a_vy[i] = 0; a_p[i] = 0; a_r[i] = 0;
            a_fx[i] = 0; a_fy[i] = 0;
            return i;
        }
    return 0xFF;
}

static void clear_all(void)
{
    u8 i;
    for (i = 0; i < NA; ++i) a_k[i] = 0;
    smashing = rat_rate = 0;
}

/* perchoirs : poubelle, réverbère 1, banc, réverbère 2, rebord de vitrine */
static const u8 perch_x[5] = { 15, LAMP1_X, 196, LAMP2_X, 92 };
static const u8 perch_y[5] = { 171, 150, 177, 150, 158 };

static const u8 *const walk_g[2] = { m_gent1, m_gent2 };
static const u8 *const walk_l[2] = { m_lady1, m_lady2 };

static void draw_actor(u8 i)
{
    u8 k = a_k[i], fl = a_f[i], y = a_y[i];
    s16 x = a_x[i];
    switch (k) {
    case K_GENT:
    case K_LADY:
        if (a_s[i] == S_SHOP) break;
        if (a_s[i] == S_PERCH || a_s[i] == S_CLIMB) {
            u8 sh = (u8)((tick + i * 3) & 4 ? 1 : 0);
            spr_x(k == K_GENT ? m_gentp : m_ladyp, x + sh, y, fl);
            if (((tick + i * 7) & 31) < 12) spr_x(m_sweat, x + (fl ? -9 : 9), (u8)(y - 30), 0);
        } else if (a_s[i] == S_HIT) {
            spr_x(k == K_GENT ? m_gents : m_ladyp, x, y, fl);
            if (k == K_LADY) spr_x(m_racket, x + (fl ? -8 : 8), (u8)(y - 30), 0);
        } else if (a_s[i] == S_IDLE) {
            spr_x(k == K_GENT ? m_gent1 : m_lady1, x, y, fl);
            if (smashing) spr_x(m_racket, x + (fl ? -7 : 7), (u8)(y - 14), 0);
            if (a_p[i]) spr_x(m_excl, x + (fl ? -10 : 10), (u8)(y - 34), 0);
        } else {
            u8 ph = (u8)(((a_t[i] >> (a_s[i] == S_RUN ? 2 : 3)) + i) & 1);
            spr_x(k == K_GENT ? walk_g[ph] : walk_l[ph], x, y, fl);
            if (smashing) spr_x(m_racket, x + (fl ? -7 : 7), (u8)(y - 14), 0);
        }
        break;
    case K_RAT:
        spr_x(((a_t[i] >> 2) + i) & 1 ? m_rat1 : m_rat2, x, y, fl);
        break;
    case K_FLY:
        spr_x((a_t[i] >> 2) & 1 ? m_ratb1 : m_ratb2, x, y, 0);
        break;
    case K_BRUNO:
        spr_x(a_s[i] == S_HIT ? m_bruh : a_s[i] == S_IDLE ? (a_p[i] ? m_bruu : m_bru)
              : ((a_t[i] >> 3) & 1 ? m_bruw : m_bru), x, y, fl);
        break;
    case K_CARRY: {                         /* deux porteurs et Bruno sur leurs épaules */
        u8 ph = (u8)((tick >> 3) & 1);
        spr_x(walk_g[ph], x - 9, y, 0);
        spr_x(walk_g[ph ^ 1], x + 9, y, 0);
        spr_x(m_bruc, x, (u8)(y - 24 - ph), 0);
        break; }
    case K_STAR:
        spr_x((a_t[i] >> 2) & 1 ? m_star1 : m_star2, x, y, 0);
        break;
    case K_EXCL:
        spr_x(m_excl, x, y, 0);
        break;
    case K_CONF:
        spr_x(m_conf, x, y, (u8)(a_t[i] & 8));
        break;
    }
}

/* un rat projeté : vitesse au hasard ou fixée */
static void launch(u8 i, s8 vx, s8 vy)
{
    a_k[i] = K_FLY; a_vx[i] = vx; a_vy[i] = vy; a_t[i] = 0; a_fx[i] = a_fy[i] = 0;
    sfx(SFX_SMASH);
}

static u8 near_rat(s16 x, u8 d)
{
    u8 i;
    s16 dx;
    for (i = 0; i < NA; ++i)
        if (a_k[i] == K_RAT) {
            dx = a_x[i] - x;
            if (dx > -(s16)d && dx < (s16)d) return i;
        }
    return 0xFF;
}

static void update(void)
{
    u8 i, j;
    s16 nx;
    ++tick;
    if (rat_rate && (rand8() < rat_rate)) {
        static const u8 grate_x[3] = { 64, 128, 208 };
        u8 r = rand8();
        if (r < 120) j = spawn(K_RAT, (r & 1) ? 262 : -6, (u8)(196 + (r & 31)));
        else { j = spawn(K_RAT, grate_x[r % 3], 220); }
        if (j != 0xFF) { a_f[j] = (u8)(r & 1); a_vx[j] = (s8)((r & 1) ? -2 - (r >> 7) : 2 + (r >> 7)); }
    }
    for (i = 0; i < NA; ++i) {
        switch (a_k[i]) {
        case K_GENT:
        case K_LADY:
            ++a_t[i];
            switch (a_s[i]) {
            case S_WALK:
                if ((a_t[i] & 1) == 0) a_x[i] += a_f[i] ? -1 : 1;
                if (a_x[i] > 272) a_x[i] = -16;
                if (a_x[i] < -16) a_x[i] = 272;
                break;
            case S_RUN: {                   /* vers le perchoir a_p ou la boutique */
                s16 tx = a_r[i] ? 168 : perch_x[a_p[i]];
                if (a_x[i] < tx) { a_x[i] += 2; a_f[i] = 0; if (a_x[i] > tx) a_x[i] = tx; }
                else if (a_x[i] > tx) { a_x[i] -= 2; a_f[i] = 1; if (a_x[i] < tx) a_x[i] = tx; }
                if (a_y[i] < GROUND_Y) ++a_y[i];
                if (a_x[i] == tx) a_s[i] = a_r[i] ? S_SHOP : S_CLIMB;
                break; }
            case S_CLIMB:
                if (a_y[i] > perch_y[a_p[i]]) a_y[i] -= 2;
                else { a_y[i] = perch_y[a_p[i]]; a_s[i] = S_PERCH; }
                break;
            case S_PERCH:
                if (rand8() < 2) sfx(SFX_SCREAM);
                break;
            case S_SHOP:                    /* dans la boutique : ressort armé */
                if (a_t[i] > 30 + i * 22) { a_s[i] = S_WALK; a_y[i] = GROUND_Y; a_f[i] = (u8)(i & 1); a_t[i] = 0; }
                break;
            case S_HIT:
                if (a_t[i] > 12) { a_s[i] = smashing ? S_WALK : S_IDLE; a_t[i] = 0; }
                break;
            }
            if (smashing && a_s[i] == S_WALK) {
                j = near_rat(a_x[i] + (a_f[i] ? -10 : 10), 9);
                if (j != 0xFF) {
                    u8 r = rand8();
                    a_s[i] = S_HIT; a_t[i] = 0;
                    launch(j, (s8)((a_f[i] ? -1 : 1) * (2 + (r & 3))), (s8)(-5 - (r >> 6)));
                }
            }
            break;
        case K_RAT:
            ++a_t[i];
            a_x[i] += a_vx[i];
            if (a_y[i] < 196) ++a_y[i];
            if (!a_r[i] && (a_t[i] & 15) == 0 && rand8() < 60) { a_vx[i] = -a_vx[i]; a_f[i] ^= 1; }   /* (a_r : tout droit) */
            if (a_x[i] < -12 || a_x[i] > 268) a_k[i] = 0;
            break;
        case K_FLY:
            ++a_t[i];
            a_x[i] += a_vx[i];
            a_fy[i] += 40;                  /* gravité légère : ils vont loin */
            if (a_fy[i] < 40) ++a_vy[i];
            nx = (s16)a_y[i] + a_vy[i];
            if (nx < 6) {                   /* sorti par le haut : une étoile */
                if (!smashing && a_x[i] > 8 && a_x[i] < 248) { spawn(K_STAR, a_x[i], 14); sfx(SFX_DING); }
                a_k[i] = 0;
            } else if (nx > 236 || a_x[i] < -8 || a_x[i] > 264) a_k[i] = 0;
            else a_y[i] = (u8)nx;
            break;
        case K_BRUNO:
            ++a_t[i];
            if (a_s[i] == S_HIT && a_t[i] > 14) { a_s[i] = smashing ? S_WALK : S_IDLE; a_t[i] = 0; }
            if (smashing && a_s[i] == S_WALK) {
                a_x[i] += a_f[i] ? -1 : 1;
                if (a_x[i] < 16) a_f[i] = 0;
                if (a_x[i] > 240) a_f[i] = 1;
                j = near_rat(a_x[i] + (a_f[i] ? -10 : 10), 10);
                if (j != 0xFF) { a_s[i] = S_HIT; a_t[i] = 0; launch(j, (s8)(a_f[i] ? -4 : 4), -8); }
            }
            break;
        case K_STAR:
            if (++a_t[i] > 48) a_k[i] = 0;
            break;
        case K_EXCL:
            if (++a_t[i] > 40) a_k[i] = 0;
            break;
        case K_CONF:
            ++a_t[i];
            if (a_t[i] & 1) ++a_y[i];
            a_x[i] += ((a_t[i] >> 4) & 1) ? 1 : -1;
            if (a_y[i] > 200) { a_y[i] = 40; a_x[i] = (s16)rand8(); }
            break;
        }
    }
}

static void step(void)
{
    u8 i, k;
    update();
    for (k = 0; k < NA; ++k) {
        i = (u8)(start + k);
        if (i >= NA) i -= NA;
        if (a_k[i]) draw_actor(i);
    }
    start = (u8)(start + 7);
    if (start >= NA) start -= NA;
    frame();
}

static void run(u16 n)
{
    while (n-- && !skip) step();
}

static void say(const char *a, const char *b, u16 n)
{
    caption(a, b);
    run(n);
}

/* --- gros plans ----------------------------------------------------- */
static u8 storm;                        /* la rue revient sous l'orage */
static u8 vig_nt;                       /* écran du gros plan (0 ou 1) */

static void street_back(void)
{
    fade_out();
    load_scene(STREET_BANK, street_chr, street_nt0, 0, storm ? street_storm : street_pal);
    ppu_on();
    fade_in();
}

/* gros plan : n images, rats qui filent en bas (panique) */
static void vignette(u8 bank, const u8 *chr, const u8 *nt, const u8 *nt1, const u8 *pal,
                     const char *a, const char *b, u16 n, u8 rats)
{
    u8 k;
    fade_out();
    load_scene(bank, chr, nt, nt1, pal);
    scroll_nt = vig_nt;
    ppu_on();
    fade_in();
    caption(a, b);
    while (n-- && !skip) {
        ++tick;
        if (rats)
            for (k = 0; k < 7; ++k) {
                u8 x = (u8)(k * 37 + tick * (2 + (k & 1)));
                spr_x(((tick >> 2) + k) & 1 ? m_rat1 : m_rat2, x, (u8)(226 + (k & 3) * 3), 1);
            }
        frame();
    }
}

/* --- actes ---------------------------------------------------------- */
static void title(void)
{
    load_scene(TITLE_BANK, title_chr, title_nt0, 0, title_pal);
    ppu_on();
    music_play(1);
    fade_in();
    wait(200);
    fade_out();
}

static u8 bruno;

static void street(void)
{
    u8 i, j;
    static const s16 wx[6] = { -10, 60, 120, 200, 250, 30 };
    clear_all();
    load_scene(STREET_BANK, street_chr, street_nt0, 0, street_pal);
    for (i = 0; i < 6; ++i) {
        j = spawn((i & 1) ? K_LADY : K_GENT, wx[i], (u8)(GROUND_Y - (i % 3)));
        a_f[j] = (u8)((i >> 1) & 1);
    }
    ppu_on();
    fade_in();
    say("UN BEAU MATIN DE PRINTEMPS,", "LA BONNE SOCIETE SE PROMENE...", 360);

    /* l'orage */
    music_stop();
    caption_off();
    run(30);
    set_pal(street_gloom); spr_pal();
    run(40);
    sfx(SFX_THUNDER); flash(3);
    set_pal(street_storm); spr_pal();
    say("SOUDAIN, LE CIEL S'ASSOMBRIT...", 0, 90);

    /* les rats */
    music_play(2);
    rat_rate = 40;
    run(50);
    rat_rate = 110;
    for (i = 0; i < NA; ++i)
        if (a_k[i] == K_GENT || a_k[i] == K_LADY) {
            a_s[i] = S_RUN; a_p[i] = (u8)(i % 5); a_r[i] = 0;
        }
    sfx(SFX_SCREAM);
    say("DES MILLIERS DE RATS", "ENVAHISSENT LES RUES !", 200);
    storm = 1;
    sfx(SFX_SCREAM);
    vignette(PANIC_BANK, panic_chr, panic_nt0, 0, panic_pal, "AAAAAH ! AU SECOURS !", "DES RATS ! DES RATS PARTOUT !", 200, 1);
    street_back();
    say("LA PANIQUE EST TOTALE...", 0, 100);
}

static void hero(void)
{
    u8 i, r;
    /* Bruno sort de la boutique */
    rat_rate = 50;
    music_play(3);
    bruno = spawn(K_BRUNO, 168, 176);
    a_s[bruno] = S_WALK;
    caption_off();
    for (i = 0; i < 24 && !skip; ++i) { if (i & 1) ++a_y[bruno]; step(); }
    a_y[bruno] = GROUND_Y;
    for (i = 0; i < 40 && !skip; ++i) { a_x[bruno] -= 1; a_f[bruno] = 1; step(); }
    a_s[bruno] = S_IDLE; a_p[bruno] = 1;
    say("UN JEUNE HOMME SORT", "DE LA BOUTIQUE...", 90);
    vignette(HERO_BANK, hero_chr, hero_nt0, 0, hero_pal, "BRUNO MARTINOT : IL VA FALLOIR", "TOUS LES SMASHER !", 200, 0);
    music_stop();
    sfx(SFX_LAUGH);
    vignette(MOCK_BANK, mock_chr, mock_nt0, mock_nt1, mock_pal, "HA ! HA ! HA ! AVEC UNE", "RAQUETTE DE TENNIS ?", 170, 0);
    sfx(SFX_LAUGH);
    caption("QUEL PETIT RIGOLO !", 0);
    wait(90);
    a_p[bruno] = 0;
    street_back();

    /* trois smashs */
    rat_rate = 0;
    for (r = 0; r < 3 && !skip; ++r) {
        u8 k, rat;
        for (k = 0; k < NA; ++k) if (a_k[k] == K_RAT) a_k[k] = 0;
        rat = spawn(K_RAT, 262, 196);
        a_f[rat] = 1; a_vx[rat] = (s8)(-2 - r); a_r[rat] = 1;
        caption_off();
        while (!skip && a_k[rat] == K_RAT && a_x[rat] > a_x[bruno] + 12) step();
        a_s[bruno] = S_HIT; a_t[bruno] = 0; a_f[bruno] = 0;
        a_x[rat] = a_x[bruno] + 10; a_y[rat] = 176;
        launch(rat, (s8)(2 + r), -9);
        flash(2);
        run(90);
        for (k = 0; k < NA; ++k)
            if ((a_k[k] == K_GENT || a_k[k] == K_LADY) && rand8() < 160)
                spawn(K_EXCL, a_x[k], (u8)(a_y[k] - 36));
        if (r == 0) {
            vig_nt = 1;                     /* (2e écran : bouche bée) */
            vignette(MOCK_BANK, mock_chr, mock_nt0, mock_nt1, mock_pal, "...!!!", "IL L'A ENVOYE DANS LA LUNE !", 170, 0);
            vig_nt = 0;
            street_back();
        }
        else if (r == 1) say("UN DEUXIEME !", 0, 60);
        else say("ET DE TROIS !!!", 0, 60);
    }
    sfx(SFX_CHEER);
    say("CA MARCHE !", "IL NOUS FAUT DES RAQUETTES !", 150);
}

static void hunt(void)
{
    u8 i;
    /* tout le monde se rue dans la boutique */
    for (i = 0; i < NA; ++i)
        if (a_k[i] == K_GENT || a_k[i] == K_LADY) { a_s[i] = S_RUN; a_r[i] = 1; a_t[i] = 0; }
    say("ILS DEVALISENT LA BOUTIQUE", "DE RAQUETTES !", 120);
    while (!skip) {                         /* tous entrés ? */
        u8 n = 0;
        for (i = 0; i < NA; ++i) if ((a_k[i] == K_GENT || a_k[i] == K_LADY) && a_s[i] == S_RUN) ++n;
        if (!n) break;
        step();
    }
    for (i = 0; i < NA; ++i) if ((a_k[i] == K_GENT || a_k[i] == K_LADY)) { a_t[i] = 0; a_x[i] = 168; }
    smashing = 1;
    rat_rate = 140;
    music_play(4);
    a_s[bruno] = S_WALK;
    run(60);
    say("ET TOUT LONDRES", "SE MET A SMASHER !", 600);
    rat_rate = 0;
    run(240);
}

static void triumph(void)
{
    u8 i, c;
    clear_all();
    storm = 0;
    fade_out();
    street_back();
    c = spawn(K_CARRY, -24, GROUND_Y);
    for (i = 0; i < 12; ++i) spawn(K_CONF, (s16)rand8(), (u8)(40 + (rand8() & 127)));
    for (i = 0; i < 2; ++i) {                /* (peu de monde : 8 sprites par ligne) */
        u8 j = spawn((i & 1) ? K_LADY : K_GENT, (s16)(60 + i * 140), (u8)(GROUND_Y - (i & 1)));
        a_s[j] = S_IDLE;
    }
    music_play(3);
    sfx(SFX_CHEER);
    caption("BRUNO EST PORTE EN TRIOMPHE !", 0);
    while (!skip && a_x[c] < 290) {
        if (tick & 1) a_x[c] += 1;
        if ((tick & 31) == 0) sfx(SFX_CHEER);
        step();
    }
    fade_out();
}

void story(void)
{
    skip = 0;
    storm = 0;
    title();
    if (!skip) street();
    if (!skip) hero();
    if (!skip) hunt();
    if (!skip) triumph();
    if (!skip) knight();
    if (!skip) finale();
}
