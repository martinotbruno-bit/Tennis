/* Royal Martinot — (3.55) tour d'honneur du Grand Martinot et du Martinworld
   Tour, après le gros plan du podium (podium.c, gm_st = 4). Banque 23.

   Le stade du survol (fly.c, banque 20 : deux écrans de large, bandeau fixe
   en haut, interruption de ligne split_on 4), avec « - TOUR D'HONNEUR - »
   dans le bandeau. Le champion (en double : les deux) fait le tour du court
   en courant, la coupe brandie au-dessus de la tête : le long du bas, vers
   la droite, remonte le virage droit, longe le haut vers la gauche, descend
   le virage gauche et revient au milieu. La caméra le suit ; (3.71) une ola
   fait le tour des tribunes (debout, bras tendus, debout, puis rassis :
   avant, le public se levait sur son passage et restait debout, à peine
   visible) ; flashs des photographes. Arrivé au milieu : bras levés, clameur, feu d'artifice.
   Fin (ou A après 30 trames) : la parade en ville (gmpar.c, banque 27). */
#include "app.h"
#include "gfx.h"
#include "audio.h"
#include "assets.h"
#include "game.h"
#include "comp.h"
#include "assets_swap.h"
#include "gmtour_chr.h"

#pragma static-locals(off)   /* (la RAM de travail est pleine : variables locales sur la pile) */

extern u16 pod_t;
extern u8 gm_st, pod_busy;
extern u8 zb_nt[240];
extern u8 fly_x[2], fly_n[2];
#pragma zpsym("fly_x")
#pragma zpsym("fly_n")
void split_stop(void);
void __fastcall__ fly_on(u8 l);
void fly_build(void);
void par_build(void);
void news_build(void);

#define BANK_FLY 20
#define BANK_PAR 27
#define BANK_NEWS 8

#define T_FANA  0xC0
#define T_UP    0xD2            /* public debout (A, B) ; (3.71 : avant $D1, devenu un coin du court du survol) */
#define T_ARM   0xD4            /* (3.71) ola : bras tendus (A, B) */
#define OLA_N   164             /* (3.71) tranches du tour des tribunes */
#define S_FLASH 0x39            /* (tuile des médailles, inutilisée ici) */

/* le parcours : 5 côtés ; départ et arrivée au milieu du bas */
#define LANE_B  204             /* pieds, le long du bas */
#define LANE_T  134             /* le long du haut */
#define LANE_L  88
#define LANE_R  424
#define X0      256
#define H1      (LANE_R - X0)   /* (3.63) couloirs écartés des tribunes */
#define VV      (LANE_B - LANE_T)
#define H2      (LANE_R - LANE_L)
#define LEN     (2 * H1 + 2 * VV + H2)   /* 168 + 70 + 336 + 70 + 168 = 812 */
#define T_RUN   30
#define SAL     48              /* (3.62) arrêt à chaque coin : salut au public */
#define T_ARR   (T_RUN + LEN / 2 + 4 * SAL)   /* arrivée au milieu */
#define T_END   (T_ARR + 160)

/* gerbes : 8 directions (x ; y = celle de deux crans plus loin) */
static const s8 g_dx[8] = { 16, 11, 0, -11, -16, -11, 0, 11 };
extern u8 fw_o2;
extern u8 swap_nude;

typedef struct {
    u16 s;          /* chemin parcouru */
    u16 x;          /* pieds du champion (monde) */
    u8 y, dir;      /* dir : 0 droite, 1 haut, 2 gauche, 3 bas */
    u16 cam;
    u8 key;         /* (3.71) ola : tranche de tête */
    u8 hold;        /* (3.62) trames d'arrêt restantes au coin */
    u8 buf[8];
} TS;
#define G ((TS *)zb_nt)

/* (communes aux trois scènes) remise à zéro de l'écran, rendu coupé */
static void fin_reset(void)
{
    ppu_off();
    split_stop();
    mirror_h(0);
    scroll_x = 0; scroll_y = 0; scroll_nt = 0;
    chr_reload();
    vram_adr(0x2000); vram_fill(0, 0x800);
    spr_begin(); spr_end();
    vbuf_reset();
    pod_busy = 1; pod_t = 0;
}

/* position sur le chemin s */
static void path(u16 s, u16 *x, u8 *y, u8 *d)
{
    if (s < H1) { *x = X0 + s; *y = LANE_B; *d = 0; return; }
    s -= H1;
    if (s < VV) { *x = LANE_R; *y = (u8)(LANE_B - s); *d = 1; return; }
    s -= VV;
    if (s < H2) { *x = LANE_R - s; *y = LANE_T; *d = 2; return; }
    s -= H2;
    if (s < VV) { *x = LANE_L; *y = (u8)(LANE_T + s); *d = 3; return; }
    s -= VV;
    if (s > H1) s = H1;
    *x = LANE_L + s; *y = LANE_B; *d = 0;
}

static u16 nt(u8 c, u8 r)
{
    return (u16)((c < 32 ? 0x2000 : 0x2400) + (u16)r * 32 + (c & 31));
}

/* le public (tuiles b : T_FANA assis, T_UP debout, T_ARM bras tendus) :
   colonne c des tribunes du haut (rangées 6-9) ou du bas (28-29), ou
   rangée r d'un virage (colonnes 0-5 ou 58-63) */
static void stand_col(u8 c, u8 r0, u8 r1, u8 b)
{
    u8 r;
    for (r = r0; r <= r1; ++r) {
        G->buf[0] = (u8)(b + ((c ^ r) & 1));
        vbuf_raw(nt(c, r), G->buf, 1);
    }
}
static void stand_row(u8 r, u8 c0, u8 f, u8 b)
{
    u8 c;
    for (c = 0; c < 6; ++c) G->buf[c] = (u8)(b + (((c0 + c) ^ r ^ f) & 1));
    vbuf_raw(nt(c0, r), G->buf, 6);
}
/* (3.71) ola : tranche u du tour des tribunes, dans le sens du champion :
   0-63 le bas de gauche à droite, 64-81 le virage droit vers le haut,
   82-145 le haut de droite à gauche, 146-163 le virage gauche vers le bas */
static void ola_set(u8 u, u8 b)
{
    if (u >= OLA_N) u = (u8)(u + OLA_N);      /* (u - 1, u - 3... sous 0 : modulo) */
    if (u < 64) stand_col(u, 28, 29, b);
    else if (u < 82) stand_row((u8)(91 - u), 58, 0, b);
    else if (u < 146) stand_col((u8)(145 - u), 6, 9, b);
    else stand_row((u8)(u - 136), 0, 0, b);
}

static void txt_mid(u8 y, const char *s)
{
    u8 n = 0;
    while (s[n]) ++n;
    txt_at((u8)((32 - n) >> 1), y, s);
}

void tour_build(void)
{
    fin_reset();
    bank_call(BANK_FLY, fly_build);     /* le stade (rendu rallumé, interruptions) */
    fade_skip = 1; ppu_off();           /* (sans fondu ; coupe aussi l'interruption) */
    /* (3.55) public redessiné : têtes, maillots ; (3.71) tuiles en banque 16 */
    chr_copy(TOUR_BANK, t_tiles, (u16)T_FANA << 4, 32);
    chr_copy(TOUR_BANK, t_tiles + 32, (u16)T_UP << 4, 64);
    chr_copy(TOUR_BANK, t_tiles + 96, 0x1000 + ((u16)S_FLASH << 4), 16);
    /* poses du jeu F (course de victoire poings levés, victoire à genoux) à
       la place du jeu C : rechargé par la scène suivante (chr_reload) */
    chr_copy(BANK_SWAP, swap_nude ? swap_nudeF : swap_chrF, 0x1000 + ((u16)SWAP_BASE << 4), 29 << 4);
    vram_adr(NTADR(0, 3)); vram_fill(0, 32);
    txt_mid(3, "- TOUR D'HONNEUR -");
    /* sprites : champion, partenaire, coupe (or), éclats (blanc) */
    pal_set_player(0, c_pl[0]);
    if (c_dbl) pal_set_player(1, c_pl2[0]);
    pal_buf[25] = 0x28; pal_buf[26] = 0x10; pal_buf[27] = 0x17;
    pal_buf[29] = 0x30; pal_buf[30] = 0x38; pal_buf[31] = 0x28;
    pal_dirty = 1;
    G->s = 0; G->key = 24; G->hold = 0;   /* (3.71 : la vague part près du champion) */
    fw_o2 = 0;
    gm_st = 4; pod_t = 0;
    if (music_cur != MUS_ANTHEM) music_play(MUS_ANTHEM);   /* (3.67 : l'hymne du gros plan continue ; avant, MUS_VICTORY) */
    ppu_on();
    fly_on(39);                         /* (comme fly_build : bandes du stade) */
}

/* le champion court poings levés (jeu F), la coupe tenue au-dessus de la
   tête ; à l'arrivée, à genoux, la coupe brandie */
#define CUP_DY 38
static void runner(u16 s, u8 who, u8 t)
{
    u16 x; u8 y, d, pose, front, lift;
    s16 sx;
    path(s, &x, &y, &d);
    sx = (s16)(x - G->cam);
    lift = 0;
    if (G->s >= LEN) { pose = POSE_VICTORY; front = 1; d = 0; }
    else {
        pose = (u8)(POSE_VRUN1 + ((t >> 3) & 1));
        lift = (u8)((t >> 2) & 1);          /* (foulée) */
        if (G->hold) { pose = POSE_VRUN1; lift = (u8)((G->hold & 8) ? 5 : 0); }   /* (3.62) salut : il saute, la coupe brandie */
        front = 1;
    }
    spr_person(sx, (u8)(y - lift), who ? c_pl2[0] : c_pl[0], front, pose, (u8)(d == 2), who);
    /* la coupe dans les mains (le premier seulement) */
    if (!who && sx > 8 && sx < 240) {
        y = (u8)(y - lift - CUP_DY + (pose == POSE_VICTORY ? 6 : 0));
        spr1((u8)(sx - 8), y, trophy_tile, 2);
        spr1((u8)sx, y, (u8)(trophy_tile + 1), 2);
        spr1((u8)(sx - 8), (u8)(y + 8), (u8)(trophy_tile + 2), 2);
        spr1((u8)sx, (u8)(y + 8), (u8)(trophy_tile + 3), 2);
    }
}

void tour_tick(void)
{
    u16 t = pod_t, x, w;
    u8 y, d, k, i, a;
    if (t >= T_END || (t > 30 && (pad1_new & (PAD_A | PAD_START)))) { bank_call(BANK_PAR, par_build); return; }

    /* le champion avance (2 px par trame) */
    if (t >= T_RUN && G->s < LEN) {
        /* (3.62) à chaque coin, il s'arrête et salue le virage : clameur */
        if (G->hold) --G->hold;
        else {
            G->s += 2;
            if (G->s == H1 || G->s == H1 + VV || G->s == H1 + VV + H2 || G->s == H1 + 2 * VV + H2) { G->hold = SAL; sfx_crowd(7); }
            if (G->s >= LEN) { G->s = LEN; sfx_crowd(7); }
        }
    }
    path(G->s, &x, &y, &d);
    G->x = x; G->y = y; G->dir = d;
    if ((u8)t == 0 && t) sfx_crowd(5);

    /* caméra */
    w = x > 128 ? (u16)(x - 128) : 0;
    if (w > 256) w = 256;
    G->cam = w;
    fly_x[0] = fly_x[1] = (u8)w;
    fly_n[0] = fly_n[1] = (u8)(w >> 8);

    /* (3.71) ola : une tranche par 2 trames (un tour en 328 trames, plus
       vite que le champion) ; trame paire : la tête se lève, la suivante
       tend les bras ; trame impaire : la queue baisse les bras, la dernière
       se rassoit. Vague : debout, bras tendus (3 tranches), debout */
    if (t >= 2) {
        k = G->key;
        if (!((u8)t & 1)) {
            if (++k >= OLA_N) k = 0;
            G->key = k;
            ola_set(k, T_UP);
            ola_set((u8)(k - 1), T_ARM);
        } else {
            ola_set((u8)(k - 4), T_UP);
            ola_set((u8)(k - 5), T_FANA);
        }
    }

    /* (3.62) le virage salué répond : ses rangées debout ondulent (une
       rangée toutes les 2 trames, motif inversé toutes les 8 trames) */
    k = (u8)(G->hold >> 1);
    if ((G->hold & 1) && k < 18) stand_row((u8)(10 + k), (u8)(x > 256 ? 58 : 0), (u8)((G->hold >> 3) & 1), T_UP);

    spr_begin();
    a = (u8)t;
    if (c_dbl) runner(G->s > 20 ? (u16)(G->s - 20) : 0, 1, (u8)(a + 4));
    runner(G->s, 0, a);
    /* flashs des photographes, dans les tribunes visibles */
    for (i = 0; i < 2; ++i) {
        a = rand8();
        if (a & 3) continue;
        k = rand8();
        y = (u8)((a & 4) ? 48 + (k & 31) : 222 + (k & 7));
        spr1(k, y, S_FLASH, 3);
    }
    /* arrivée : feu d'artifice (gerbes de 8 étoiles qui s'ouvrent) */
    if (G->s >= LEN) {
        w = (u16)(t - T_ARR);
        if (w < 130) fw_sound((u8)(130 - w));
        if (w < 200) {
            for (i = 0; i < 2; ++i) {
                k = (u8)((u8)w + i * 16);           /* âge de la gerbe (32 trames) */
                a = (u8)(((u8)w + i * 16) >> 5);    /* numéro de la gerbe */
                k &= 31;
                if (k == 0) sfx_canon();
                x = (u16)(48 + ((a * 89) & 127) + (i << 5));
                y = (u8)(60 + ((a * 37) & 63));
                d = (u8)(k < 24 ? k : 24);
                for (a = 0; a < 8; ++a)
                    spr1((u8)(x + (((s8)g_dx[a] * d) >> 4)), (u8)(y + (((s8)g_dx[(u8)(a + 2) & 7] * d) >> 4)),
                         S_FLASH, (u8)(k < 24 ? 3 : 1));
            }
        }
    }
    spr_end();
}

/* (temporaire) onglet SEQUENCES (seq.s) : HONNEUR, PARADE, JOURNAL après le
   podium du Grand Martinot (k : curseur du menu, 6 à 8). La compétition
   passe d'abord par un écran de transition : la scène est notée (gm_jump)
   et lancée au premier tick du podium (podium.c, gm_tick, gm_fin_go). */
extern u8 gm_jump;
u8 __fastcall__ gm_fin_seq(u8 k)
{
    if (k >= 6 && k <= 8) gm_jump = k;
    return 0;
}
u16 __fastcall__ gm_fin_go(u16 k)
{
    if (music_cur != MUS_ANTHEM) music_play(MUS_ANTHEM);   /* (3.67) comme après le gros plan */
    if (k == 6) tour_build();
    else if (k == 7) bank_call(BANK_PAR, par_build);
    else bank_call(BANK_NEWS, news_build);
    return 0;
}
