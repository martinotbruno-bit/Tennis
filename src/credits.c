/* Royal Martinot — générique de fin (banque BANK_CREDITS : 23 depuis la 3.65), après une saison
 * gagnée. Il défile de bas en haut, comme au cinéma, et se prend toujours
 * aussi au sérieux : équipe de production, postes absurdes, mentions
 * légales, puis « THE END »… et l'annonce d'une suite très improbable.
 *
 * Défilement : la NES n'a que 30 rangées par écran. Pour écrire les
 * nouvelles lignes hors de la vue, le MMC1 passe en miroir horizontal : les
 * deux écrans ($2000 puis $2800) sont empilés, soit 60 rangées. Une ligne du
 * générique occupe 2 rangées (texte + interligne, 16 px) : 30 emplacements,
 * dont environ 15 visibles. L'emplacement 16 lignes plus bas que le haut de
 * l'écran est réécrit (texte, interligne, attributs) chaque fois que le
 * défilement avance de 16 px. */
#include "app.h"
#include "gfx.h"
#include "audio.h"
#include "game.h"
#include "comp.h"
#include "stats.h"

#pragma static-locals(on)

/* une ligne : texte (« @ » : nom du champion) et couleur (0 blanc, 1 or) */
typedef struct { const char *s; u8 pal; } Line;
static const Line lines[] = {
    { "ROYAL MARTINOT", 1 },
    { "GRAND SLAM PRESTIGE", 0 },
    { "PLATINUM DIAMOND EDITION", 0 },
    { "", 0 }, { "", 0 },
    { "#", 0 },          /* SEASON CHAMPION, ou le titre du Grand Martinot */
    { "@", 1 },
    { "", 0 }, { "", 0 },
    { "TOURNAMENT HIGHLIGHTS", 0 },     /* (3.65) meilleurs moments de la compétition (chl, stats.c) */
    { "%0", 1 }, { "%1", 1 }, { "%2", 1 }, { "%3", 1 }, { "%4", 1 },
    { "", 0 }, { "", 0 },
    { "EXECUTIVE PRODUCER", 0 },
    { "BRUNO MARTINOT", 1 },
    { "", 0 },
    { "CHIEF EXECUTIVE SON", 0 },
    { "AUGUSTIN MARTINOT", 1 },
    { "", 0 },
    { "SPECIAL GUEST STAR", 0 },
    { "MARGAUX", 1 },
    { "", 0 },
    { "HEAD OF BALL PHYSICS", 0 },
    { "ISAAC NEWTON (UNPAID)", 1 },
    { "", 0 },
    { "INTERN", 0 },
    { "THE INTERN", 1 },
    { "(STILL SORRY ABOUT THE N)", 0 },
    { "", 0 },
    { "PIXELS HAND-PLACED BY", 0 },
    { "VERY SMALL TWEEZERS", 1 },
    { "", 0 },
    { "COLOUR CONSULTANT", 0 },
    { "DELTA E 25", 1 },
    { "", 0 },
    { "MUSIC", 0 },
    { "A FANFARE THAT DERAILED", 1 },
    { "", 0 },
    { "CATERING", 0 },
    { "THE FAMILY FRIDGE", 1 },
    { "", 0 },
    { "LEGAL DEPARTMENT", 0 },
    { "NOBODY. GOOD LUCK.", 1 },
    { "", 0 },
    { "FILMED ON LOCATION IN", 0 },
    { "THE LIVING ROOM", 1 },
    { "", 0 }, { "", 0 },
    { "NO TENNIS BALLS WERE HARMED", 0 },
    { "(ONE WAS SLIGHTLY BOUNCED)", 0 },
    { "", 0 },
    { "ANY RESEMBLANCE TO REAL", 0 },
    { "CHAMPIONS IS ENTIRELY", 0 },
    { "DESERVED.", 0 },
    { "", 0 }, { "", 0 }, { "", 0 },
    { "THANK YOU FOR PLAYING", 0 },
    { "", 0 },
    { "THE END", 1 },
    { "", 0 }, { "", 0 }, { "", 0 }, { "", 0 }, { "", 0 }, { "", 0 },
    { "...", 0 },
    { "", 0 }, { "", 0 }, { "", 0 },
    { "WAIT.", 0 },
    { "", 0 },
    { "ROYAL MARTINOT 2", 1 },
    { "COMING SOON", 0 },
    { "(PROBABLY NOT)", 0 },
};
#define NLINES (sizeof(lines) / sizeof(lines[0]))
#define FIRST 16                         /* lignes vides au départ (écran vide) */
/* arrêt quand la dernière ligne est au milieu de l'écran */
#define T_STOP ((u16)(NLINES - 1 + FIRST - 7) * 16)

#pragma bss-name(push, "RAINBUF")     /* (3.47 : tampons de la pluie, libres hors du match ; avant, en zone de sauvegarde) */
static u16 tpos;                         /* défilement total, en pixels */
static u8 at[2][64];                     /* attributs des deux écrans */
static u8 halt, wait_t;
static char row[33];
#pragma bss-name(pop)

/* emplacement s (0..29) : rangées 2s et 2s+1 de l'ensemble des 60 rangées */
/* (3.65) une ligne des meilleurs moments, composée dans zb_nt (libre
   pendant le générique) : intitulé, nombre, suite */
extern u8 zb_nt[240];
static const char * const hl_lab[5] = { "MATCHES WON : ", "ACES : ", "WINNERS : ", "LONGEST RALLY : ", "SETS DROPPED : " };
#pragma static-locals(push, off)
static const char *hl_line(u8 k)
{
    char *b = (char *)zb_nt + 200;
    const char *p = hl_lab[k];
    u16 v = k == 0 ? chl.won : k == 1 ? chl.aces : k == 2 ? chl.winners : k == 3 ? chl.rally : chl.sets_lost;
    u8 n = 0, d;
    if (k == 4 && !v) return "NOT A SINGLE SET DROPPED";
    while (*p) b[n++] = *p++;
    if (v >= 100) { d = (u8)(v / 100); b[n++] = (char)('0' + d); v -= (u16)d * 100; b[n++] = (char)('0' + v / 10); }
    else if (v >= 10) b[n++] = (char)('0' + v / 10);
    b[n++] = (char)('0' + v % 10);
    if (k == 3) { p = " SHOTS"; while (*p) b[n++] = *p++; }
    b[n] = 0;
    return b;
}
#pragma static-locals(pop)

static void write_slot(u8 s, u8 i)
{
    u8 n, k, x, nt = (u8)(s >= 15), ls = (u8)(s % 15), pal = 0, b, v, sh;
    const char *t = "";
    u16 base = nt ? 0x2800 : 0x2000;
    static char name[8];
    if (i < NLINES) {
        t = lines[i].s; pal = lines[i].pal;
        if (t[0] == '#')
            t = c_type < CT_GRAND ? "SEASON CHAMPION" : c_slam ? "GRAND SLAM CHAMPION" :
                c_type == CT_GRAND ? "LE GRAND RATINOT CHAMPION" : "MARTINWORLD RAT TOUR CHAMPION";
        if (t[0] == '%') t = hl_line((u8)(t[1] - '0'));
        if (t[0] == '@') {
            /* le champion de la saison (ou l'équipe, en double) */
            if (c_dbl) team_label(c_pl[0], c_pl2[0], name);
            else { const char *p = chr_nm(c_pl[0]); for (k = 0; k < 7 && p[k] > ' '; ++k) name[k] = p[k]; name[k] = 0; }
            t = name;
        }
    }
    for (n = 0; t[n]; ++n) ;
    x = (u8)((32 - n) >> 1);
    for (k = 0; k < 32; ++k) row[k] = (char)(k >= x && k < x + n ? t[k - x] : ' ');
    vbuf_raw((u16)(base + (u16)(ls * 2) * 32), (const u8 *)row, 32);
    for (k = 0; k < 32; ++k) row[k] = ' ';
    vbuf_raw((u16)(base + (u16)(ls * 2 + 1) * 32), (const u8 *)row, 32);
    /* attributs : moitié haute ou basse de la rangée de blocs ls/2 */
    b = (u8)(ls >> 1);
    sh = (u8)((ls & 1) << 2);
    v = (u8)((pal | (pal << 2)) << sh);
    for (k = 0; k < 8; ++k) at[nt][b * 8 + k] = (u8)((at[nt][b * 8 + k] & (u8)~(0x0F << sh)) | v);
    vbuf_raw((u16)(base + 0x3C0 + b * 8), &at[nt][b * 8], 8);
}

/* (3.66) Nuances du Canon de Pachelbel : le lecteur (banque fixe, pleine) joue
 * les notes ; ici, à chaque trame, le volume des violons : crescendo selon la
 * variation du 1er violon (piano au début, sommet au 10e cycle, puis
 * decrescendo avant de reboucler), attaque douce et note qui se pose, 2e
 * violon (carré 1) un cran en dessous. La basse (triangle) n'a pas de
 * volume. Sur A à la fin du générique, fondu (cd_fade : un cran toutes les 8
 * trames) jusqu'au silence des violons (72 trames au plus), puis le titre. cd_st : 0 cycles de basse, 1 position de la basse, 2 à 4
 * octet bas des pointeurs des violons, 5 à 7 âge de leur note. */
extern u8 *trk_ptr[4], *trk_start[4];
extern u8 mel_duty, harm_duty;
#define cd_st (zb_nt + 0)     /* tampon du zoom, libre pendant le générique (hl_line : zb_nt + 200) */
#define cd_fade zb_nt[8]      /* fondu de fin (trames depuis A, 0 : aucun) */
static const u8 cd_lv[11] = { 3, 3, 4, 4, 5, 5, 6, 6, 7, 8, 5 };
#pragma static-locals(push, off)
static u8 cd_vol(u8 l, u8 a)
{
    if (a < 1) l -= 2;
    else if (a < 3 || a >= 30) --l;
    return (u8)(0xB0 | ((s8)l < 1 ? 1 : l));
}
static u8 cd_fd(u8 d)       /* volume baissé d'un cran toutes les 8 trames du fondu */
{
    u8 v = (u8)(d & 15), f = (u8)(cd_fade >> 3);
    return (u8)((d & 0xF0) | (v > f ? v - f : 0));
}
static void canon_dyn(void)
{
    u8 i, l, b;
    if (music_cur != MUS_CREDITS) return;
    b = (u8)(trk_ptr[1] - trk_start[1]);
    if (b < cd_st[1]) ++cd_st[0];
    cd_st[1] = b;
    l = cd_st[0] ? cd_lv[(u8)(cd_st[0] - 1) % 11] : 3;
    for (i = 0; i < 3; ++i) {
        b = (u8)(u16)trk_ptr[i ? i + 1 : 0];
        if (b != cd_st[2 + i]) { cd_st[2 + i] = b; cd_st[5 + i] = 0; }
        else if (cd_st[5 + i] != 255) ++cd_st[5 + i];
    }
    mel_duty = cd_fd(cd_vol(l, cd_st[5]));
    if (trk_ptr[0][-2] != 0xFE) *(volatile u8 *)0x4004 = mel_duty;
    harm_duty = cd_fd(cd_vol((u8)(l - 1), cd_st[6]));
}
#pragma static-locals(pop)

void credits_begin(void)
{
    u8 k;
    ppu_off();
    mirror_h(1);
    vram_adr(0x2000); vram_fill(' ', 960); vram_fill(0, 64);
    vram_adr(0x2800); vram_fill(' ', 960); vram_fill(0, 64);
    for (k = 0; k < 64; ++k) at[0][k] = at[1][k] = 0;
    pal_set_menu();
    pal_buf[7] = 0x28;                 /* palette 1 du décor : texte or */
    spr_begin(); spr_end();
    scroll_y = scroll_nt = 0;
    tpos = 0; halt = 0; wait_t = 0;
    vbuf_reset();
    ppu_on();
    for (k = 0; k < 9; ++k) cd_st[k] = 0;   /* (et cd_fade) */
    music_play(MUS_CREDITS);
}

static void finish(void)
{
    music_play(MUS_NONE);
    ppu_off();
    scroll_y = scroll_nt = 0;
    mirror_h(0);
    go_req = GO_SCREEN;
    go_arg = SCR_TITLE;
}

void credits_tick(void)
{
    u8 step, p;
    u16 pp;
    vbuf_reset();
    canon_dyn();
    if (cd_fade) {   /* (3.66) fondu : retour au titre dès que les violons se taisent */
        if (++cd_fade >= 72 || !((mel_duty | harm_duty) & 15)) finish();
        return;
    }
    if (pad1_new & PAD_START) { cd_fade = 1; return; }   /* (3.72) START : fin du générique à tout moment */
    if (halt) {
        /* fin : A pour revenir (3.66 : sans l'applaudissement timide, qui
         * coupait le Canon de Pachelbel) */
        ++wait_t;
        if (wait_t > 60 && (pad1_new & PAD_A)) cd_fade = 1;
        if (wait_t == 255) wait_t = 254;
        return;
    }
    /* 1 px toutes les 2 trames ; A maintenu : 2 px par trame */
    step = (u8)((pad1 & PAD_A) ? 2 : ((frame_cnt & 1) ? 1 : 0));
    for (; step; --step) {
        if ((tpos & 15) == 0) {
            p = (u8)(tpos >> 4);                    /* emplacement en haut de l'écran */
            write_slot((u8)((p + FIRST) % 30), p);   /* ligne p du générique */
        }
        if (tpos >= T_STOP) { halt = 1; break; }
        ++tpos;
    }
    pp = tpos % 480;
    scroll_nt = (u8)(pp >= 240 ? 2 : 0);
    scroll_y = (u8)(pp >= 240 ? pp - 240 : pp);
}
