/* Royal Martinot — (3.54) entrée du Grand Martinot et du Martinworld Tour,
   avant le gros plan du podium (podium.c, gm_st = 1). Banque 27.

   Scène haute de deux écrans (miroir horizontal : écran 0 en haut, écran 2
   en bas) ; un bandeau fixe en haut (rangées 0 à 7 de l'écran 0 : tribune
   du fond, nom de la compétition en lettres d'or, message), puis la scène
   défilée verticalement (interruption de ligne, crt0.s, split_on 6).
   Coordonnées du monde : y de 0 à 479 (écran 0 puis écran 2) ; la caméra
   (cam) est le y du monde montré à la ligne 64 de l'écran.
    - 0-39 : noir et silence (le public retient son souffle) ;
    - 40-99 : les tribunes s'allument bloc par bloc, de haut en bas (« boum »
      des projecteurs) ; la marche dorée et la coupe sur son socle ;
    - 110-261 : le tapis rouge se déroule de la marche jusqu'au tunnel, la
      caméra le suit vers le bas ;
    - 280 : le vainqueur (en double : les deux) sort du tunnel et monte le
      tapis, la caméra le suit ; la haie d'honneur des ramasseurs lève les
      bras en arche à son passage, puis applaudit ; ola qui fait le tour
      des tribunes (3.70 : 5 rangées de large), flashs des photographes ;
    - au pied de la marche, il saute dessus, se retourne, lève les bras :
      éclair blanc, gerbes d'étincelles, confettis dorés, feu d'artifice,
      clameur et fanfare ;
    - (3.64) marche triomphale (MUS_GLORY) dès la sortie du tunnel ; sur la
      marche, 6 s (seconde salve de feu d'artifice) ;
    - fin (ou A après 60 trames) : le gros plan (podium_build, gm_st = 3),
      sur God Save the Queen (3.67), qui joue jusqu'au générique de fin. */
#include "app.h"
#include "gfx.h"
#include "audio.h"
#include "assets.h"
#include "game.h"
#include "comp.h"
#include "gmshow_chr.h"


#pragma static-locals(off)   /* (la RAM de travail est pleine : variables locales sur la pile) */

extern u16 pod_t;
extern u8 gm_st, pod_new, fl_t;
extern u8 zb_nt[240];
extern u8 view_x[4];
extern u8 fly_x[2], fly_n[2];
#pragma zpsym("fly_x")
#pragma zpsym("fly_n")
extern u8 split_on, split_l;
void split_stop(void);
void podium_build(void);
void __fastcall__ gm_banner(u8 type);

/* état (zb_nt, libre pendant le podium) */
typedef struct {
    u16 cam;        /* y du monde en haut de la scène */
    u16 wy;         /* pieds du vainqueur (0 : pas encore sorti) */
    u16 fy;         /* bout du tapis */
    u8 crow;        /* prochaine rangée du tapis à poser */
    u8 lit;         /* blocs de tribunes allumés */
    u8 ola;         /* rangée du monde en haut de la vague */
    u8 fl;          /* éclair blanc */
    u8 top;         /* sur la marche */
    u8 k, n;
    u8 oc;          /* ola : trames jusqu'au pas suivant */
    u8 kc;          /* sprites des ramasseurs mis de côté */
    u8 buf[8];
    u8 kn[2];       /* (ramasseurs, tous dans la même tenue : sprites d'une
                       pose relevés une fois, puis recopiés : spr_person_v
                       pour chacun faisait tomber l'image à 30 Hz) */
    u8 kd[2][32];   /* dy, tuile, attribut, dx */
} GS;
#define G ((GS *)zb_nt)

#define T_LIGHT 40
#define T_CARP  110
#define T_WALK  280
#define T_HOP   496
#define T_TOP   512
#define T_END   880     /* (3.64 : 700 ; 6 s sur la marche au lieu de 3) */
#define WY0     470     /* pieds au sortir du tunnel */
#define WY_FOOT 146     /* au pied de la marche */
#define WY_TOP  112     /* sur la marche (rangée 14) */
#define CAM_MIN 64
#define CAM_MAX 304
#define SCR_Y   64      /* première ligne de la scène */

/* palettes : or (lettres, filets, marche, tapis), public allumé, public
   dans le noir, gris (tunnel, message) ; sprites : vainqueur, ramasseurs,
   (vainqueur 2), effets (or, rouge, blanc) */
static const u8 g_pal[16] = { 0x01, 0x38, 0x28, 0x16, 0x01, 0x21, 0x06, 0x37, 0x01, 0x01, 0x0F, 0x0C, 0x01, 0x00, 0x0F, 0x30 };
static const u8 g_spr3[4] = { 0x01, 0x28, 0x16, 0x30 };

/* attributs dans le noir (tribunes en palette 2) : écran 0 puis écran 2 */
static const u8 g_at[128] = {
    0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA, 0xF0,0xF0,0xF0,0xF0,0xF0,0xF0,0xF0,0xF0,
    0xAA,0x0A,0x0A,0x0A,0x0A,0x0A,0x0A,0xAA, 0xAA,0,0,0,0,0,0,0xAA,
    0xAA,0,0,0,0,0,0,0xAA, 0xAA,0,0,0,0,0,0,0xAA, 0xAA,0,0,0,0,0,0,0xAA, 0xAA,0,0,0,0,0,0,0xAA,
    0xAA,0,0,0,0,0,0,0xAA, 0xAA,0,0,0,0,0,0,0xAA, 0xAA,0,0,0,0,0,0,0xAA, 0xAA,0,0,0,0,0,0,0xAA,
    0xAA,0,0,0,0,0,0,0xAA, 0xAA,0,0,0,0,0,0,0xAA, 0xAA,0,0,0xF0,0xF0,0,0,0xAA, 0xAA,0,0,0xFF,0xFF,0,0,0xAA,
};
/* ordre d'allumage : rangées d'attributs (écran 0 : 0, 2..7 ; écran 2 : 8..15) */
static const u8 g_lo[15] = { 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };

/* haie d'honneur : 7 de chaque côté, en quinconce, tous dans la même tenue */
#define KID_C 3
/* gerbes d'étincelles : hauteur k (32 - k) / 8 */
static const u8 g_arc[32] = { 0,3,7,10,14,16,19,22,24,26,27,29,30,31,31,32,32,32,31,31,30,29,27,26,24,22,19,16,14,10,7,3 };

/* adresse PPU de la rangée du monde r (0 à 59), colonne c */
static u16 adr(u8 r, u8 c)
{
    return r < 30 ? (u16)(0x2000 + (u16)r * 32 + c) : (u16)(0x2800 + (u16)(r - 30) * 32 + c);
}

/* quart de valeur 2 (dans le noir) -> 1 (allumé) */
static u8 lit_b(u8 b)
{
    u8 m = (u8)((b & 0xAA) & (u8)~((b & 0x55) << 1));
    return (u8)(b ^ (m | (m >> 1)));
}

static void put_pal(void)
{
    u8 i;
    for (i = 0; i < 16; ++i) pal_buf[i] = g_pal[i];
    pal_buf[25] = 0x28; pal_buf[26] = 0x10; pal_buf[27] = 0x17;   /* la coupe (comme au gros plan) */
    for (i = 0; i < 4; ++i) pal_buf[28 + i] = g_spr3[i];
    pal_buf[16] = pal_buf[0];
    pal_dirty = 1;
}

/* (3.70) ola : une vague de OLA_W tranches qui fait le tour du stade,
   OLA_N tranches : la tribune de gauche vers le bas (rangées 10 à 59), celle
   de droite vers le haut, puis la tribune du haut (rangées 8-9) de droite à
   gauche, une colonne par tranche. Tranche w : normale ou bras levés. */
#define OLA_N 132
#define OLA_W 5
static void ola_unit(u8 w, u8 up)
{
    u8 i, r, t = (u8)(up ? G_UP : G_FAN);
    if (w < 100) {
        r = (u8)(w < 50 ? 10 + w : 109 - w);
        for (i = 0; i < 4; ++i) G->buf[i] = (u8)(t + ((r + i) & 1));
        vbuf_raw(adr(r, (u8)(w < 50 ? 0 : 28)), G->buf, 4);
    } else {
        i = (u8)(131 - w);                  /* colonne */
        G->buf[0] = (u8)(t + ((8 + i) & 1)); G->buf[1] = (u8)(t + ((9 + i) & 1));
        vbuf_raw(adr(8, i), G->buf, 1);
        vbuf_raw(adr(9, i), G->buf + 1, 1);
    }
}

void gm_enter_build(void)
{
    u8 r, c;
    const u8 *p;
    chr_reload();       /* (l'écran d'avant peut être une image HD : motifs d'origine) */
    mirror_h(1);
    vram_adr(0x0600);
    for (p = g_bg; p != g_bg + sizeof g_bg; ++p) vram_put(*p);
    vram_adr(0x1380);
    for (r = 0; r < sizeof g_sp; ++r) vram_put(g_sp[r]);
    vram_adr(0x2000); vram_fill(0, 0x400);
    vram_adr(0x2800); vram_fill(0, 0x400);
    /* tribunes : en haut (rangées 0-3 et 8-9), sur les côtés (10-59) */
    for (r = 0; r < 60; ++r) {
        if (r < 4 || r == 8 || r == 9) {
            vram_adr(adr(r, 0));
            for (c = 0; c < 32; ++c) vram_put((u8)(G_FAN + ((r + c) & 1)));
        } else if (r >= 10) {
            vram_adr(adr(r, 0));
            for (c = 0; c < 4; ++c) vram_put((u8)(G_FAN + ((r + c) & 1)));
            vram_adr(adr(r, 28));
            for (c = 0; c < 4; ++c) vram_put((u8)(G_FAN + ((r + c) & 1)));
        }
    }
    vram_adr(adr(7, 0)); vram_fill(G_WL, 32);          /* bas du bandeau */
    vram_adr(adr(10, 4)); vram_fill(G_HL, 24);         /* filet doré */
    /* la marche dorée (colonnes 13-18, rangées 14-17) : dessus biseauté,
       médaillon au « 1 », socle ; la colonne de la coupe (21-22) */
    {
        static const u8 st[24] = {
            G_STL, G_ST, G_ST, G_ST, G_ST, G_STR,
            G_FL, G_STF, G_M1, G_M2, G_STF, G_FR,
            G_FL, G_STF, G_M3, G_M4, G_STF, G_FR,
            G_BS, G_BS, G_BS, G_BS, G_BS, G_BS };
        static const u8 cl[8] = { G_CAPL, G_CAPR, G_SHL, G_SHR, G_SHL, G_SHR, G_BASL, G_BASR };
        for (r = 0; r < 4; ++r) {
            vram_adr(adr((u8)(14 + r), 13));
            for (c = 0; c < 6; ++c) vram_put(st[r * 6 + c]);
            vram_adr(adr((u8)(14 + r), 21));
            vram_put(cl[r * 2]); vram_put(cl[r * 2 + 1]);
        }
    }
    /* le tunnel (rangées 56-59, colonnes 12-19) */
    vram_adr(adr(56, 12)); vram_fill(G_TF, 8);
    for (r = 57; r < 60; ++r) { vram_adr(adr(r, 12)); vram_put(G_TF); vram_fill(G_TI, 6); vram_put(G_TF); }
    /* attributs (dans le noir) */
    p = g_at;
    vram_adr(0x23C0); for (r = 0; r < 64; ++r) vram_put(*p++);
    vram_adr(0x2BC0); for (r = 0; r < 64; ++r) vram_put(*p++);
    /* bandeau : le nom en lettres d'or (rangées 4-5), le message */
    gm_banner(c_type);
    {
        const char *m = pod_new ? "MODE NUDISTE DEBLOQUE !" : c_slam ? "GRAND CHELEM !" : "CHAMPION !";
        for (c = 0; m[c]; ++c) ;
        txt_at((u8)((32 - c) >> 1), 6, m);
    }
    /* noir complet ; palettes des sprites : vainqueur(s), ramasseurs */
    for (r = 0; r < 32; ++r) pal_buf[r] = 0x0F;
    pal_set_player(0, c_pl[0]);
    pal_set_player(1, 3);
    pal_dirty = 1;
    persp = 0; fl_t = 0;
    for (r = 0; r < 4; ++r) view_x[r] = 0;
    for (r = 0; r < sizeof(GS); ++r) zb_nt[r] = 0;
    G->cam = CAM_MIN; G->fy = 144; G->crow = 18; G->ola = 0;
    scroll_x = 0; scroll_y = 0; scroll_nt = 0;
    fly_x[0] = 0; fly_x[1] = CAM_MIN - 1; fly_n[0] = (u8)(((CAM_MIN - 1) & 0xF8) << 2);
    /* bandeau fixe jusqu'à la ligne 63 (crt0.s, interruption, split_on 6) */
    split_l = 63; split_on = 6;
    __asm__("cli");
}

/* y du monde -> y de l'écran (0 : hors de la scène) */
static u8 sy(u16 wy)
{
    u16 v;
    if (wy < G->cam + 24 || wy >= G->cam + 176) return 0;
    v = (u16)(wy - G->cam + SCR_Y);
    return (u8)v;
}

static void person(u8 x, u8 y, u8 c, u8 front, u8 pose, u8 pal)
{
    pv_x = x; pv_y = y; pv_c = c; pv_front = front; pv_pose = pose; pv_flip = 0; pj_sg = pal;
    spr_person_v();
}

/* relève les sprites d'un ramasseur dans les deux poses (puis les efface) */
static void kid_cache(void)
{
    u8 p, j, o, *d;
    for (p = 0; p < 2; ++p) {
        o = oam_i;
        person(128, 160, KID_C, 1, p ? POSE_CHEER : POSE_IDLE, 1);   /* (l'arche : raquettes levées) */
        j = (u8)(oam_i - o);
        if (j > 32) j = 32;
        G->kn[p] = (u8)(j >> 2);
        d = G->kd[p];
        for (j = 0; j < G->kn[p]; ++j) {
            d[0] = (u8)(oam_buf[o] - 112);   /* (3.57 : par rapport au haut, 48 px au-dessus des pieds) */ d[1] = oam_buf[(u8)(o + 1)]; d[2] = oam_buf[(u8)(o + 2)]; d[3] = (u8)(oam_buf[(u8)(o + 3)] - 128);
            d += 4; o += 4;
        }
        oam_i = (u8)(oam_i - (G->kn[p] << 2));
    }
    G->kc = 1;
}

/* un ramasseur : x dans G->k, y dans G->n (gmz.s, gm_kid ; en C, la
   recopie par pointeurs sur la pile était trop lente) */
void __fastcall__ gm_kid(u8 pose);

static void the_end(void)
{
    /* (3.67) God Save the Queen dès le gros plan du podium, en boucle
       jusqu'au générique de fin (tour d'honneur, parade, journal) */
    music_play(MUS_ANTHEM);
    gm_st = 3;
    ppu_off();
    split_stop();
    mirror_h(0);
    scroll_y = 0; scroll_nt = 0;
    clear_screen();
    chr_borrow_restore();
    bank_call(8, podium_build);
    ppu_on();
}

void gm_enter_tick(void)
{
    u16 t = pod_t, w;
    u8 i, x, y, k, a;
    if (t >= T_END || (t > 60 && (pad1_new & (PAD_A | PAD_START)))) { the_end(); return; }
    scroll_y = 0; scroll_nt = 0;   /* (le fondu des menus le décale) */

    /* sons, lumière */
    if (t == 1) { music_play(0); sfx_hush(); }
    if (t == T_LIGHT) put_pal();
    if (t >= T_LIGHT && G->lit < 15 && !((u8)t & 3)) {
        k = g_lo[G->lit];
        a = (u8)((k & 7) << 3);
        for (i = 0; i < 8; ++i) G->buf[i] = lit_b(g_at[(u8)(k * 8 + i)]);
        vbuf_raw((u16)((k < 8 ? 0x23C0 : 0x2BC0) + a), G->buf, 8);
        if (G->lit < 8 && !(G->lit & 1)) sfx_canon();
        ++G->lit;
        if (G->lit == 15) sfx_crowd(4);
    }

    /* tapis rouge */
    if (t >= T_CARP && G->fy < 448) {
        G->fy += 2;
        if ((u8)(G->fy >> 3) > G->crow && G->crow < 56) {
            G->buf[0] = G_EL; G->buf[1] = G_CC; G->buf[2] = G_CC; G->buf[3] = G_ER;
            vbuf_raw(adr(G->crow, 14), G->buf, 4);
            ++G->crow;
        }
    }

    /* le vainqueur */
    if (t >= T_WALK) {
        if (t == T_WALK) { sfx_crowd(5); music_play(MUS_GLORY); }   /* (3.64) marche triomphale sur le tapis */
        if (t < T_HOP) {
            w = (u16)(WY0 - (((t - T_WALK) * 3) >> 1));
            if (w < WY_FOOT) w = WY_FOOT;
        } else if (t < T_TOP) {
            k = (u8)(t - T_HOP);            /* 0 .. 15 : saut sur la marche */
            w = (u16)(WY_FOOT - (((WY_FOOT - WY_TOP) * k) >> 4) - ((k * (16 - k)) >> 2));
        } else {
            w = WY_TOP;
            if (t == T_TOP) {
                music_play(MUS_VICTORY); sfx_crowd(7);
                G->fl = 4; G->top = 1;
            }
        }
        G->wy = w;
    }

    /* caméra */
    if (t >= T_WALK) w = G->wy > 140 + CAM_MIN ? (u16)(G->wy - 140) : CAM_MIN;
    else if (t >= T_CARP) w = G->fy > 100 + CAM_MIN ? (u16)(G->fy - 100) : CAM_MIN;
    else w = CAM_MIN;
    if (w > CAM_MAX) w = CAM_MAX;
    G->cam = w;
    w = (u16)(w - 1);   /* (posé pendant la ligne 63 : vaut pour la 64) */
    if (w >= 240) { a = 8; w = (u16)(w - 240); } else a = 0;
    fly_x[0] = (u8)(a | ((u8)w >> 6)); fly_x[1] = (u8)w; fly_n[0] = (u8)(((u8)w & 0xF8) << 2);

    /* ola (une fois le vainqueur sorti) */
    if (t >= T_WALK && !G->oc--) {
        G->oc = 2;
        ola_unit(G->ola, 0);                /* (la queue de la vague se rassoit) */
        if (++G->ola >= OLA_N) G->ola = 0;
        ola_unit((u8)(G->ola + OLA_W - 1 >= OLA_N ? G->ola + OLA_W - 1 - OLA_N : G->ola + OLA_W - 1), 1);   /* (la tête se lève) */
    }

    /* éclair blanc */
    if (G->fl) {
        --G->fl;
        if (G->fl) { for (i = 0; i < 32; ++i) pal_buf[i] = 0x30; pal_dirty = 1; }
        else { put_pal(); pal_set_player(0, c_pl[0]); pal_set_player(1, 3); }
    }

    /* sprites */
    spr_begin();
    if (G->wy) {
        y = sy(G->wy);
        if (y) {
            a = (u8)(G->top ? 1 : 0);
            k = G->top ? (((u8)t & 16) ? POSE_CHEER : POSE_JOY) : (u8)(POSE_RUN1 + (((u8)t >> 3) & 1));
            if (G->top && t < T_TOP + 60) k = POSE_CHEER;   /* bras levés, raquette brandie */
            if (c_dbl) { person(120, y, c_pl[0], a, k, 0); person(136, y, c_pl2[0], a, k, 2); }
            else person(128, y, c_pl[0], a, k, 0);
        }
    }
    /* haie d'honneur (dans la lumière) */
    if (t >= T_LIGHT && !G->kc) kid_cache();
    for (i = 0, w = 176, a = (u8)t; i < 14 && t >= T_LIGHT; ++i, w += 20, a += 4) {
        if (w < G->cam || w >= G->cam + 224 || !G->kn[0]) continue;   /* (3.57) pieds de la ligne 64 à 287 : coupé sprite par sprite (gm_kid) */
        y = (u8)(w - G->cam + 16);
        k = 0;
        if (G->wy) {
            if (G->wy + 20 > w && G->wy < w + 20) k = 1;                    /* l'arche */
            else if (G->wy < w && (a & 8)) k = 1;                          /* il est passé : applaudit */
        }
        G->k = (u8)((i & 1) ? 156 : 100); G->n = y;
        gm_kid(k);
    }
    /* la coupe sur son socle */
    y = sy(120);
    if (y && t >= T_LIGHT) {   /* (la vraie coupe, 16 x 16, couleurs du gros plan : palette 2) */
        spr1(168, (u8)(y - 24), trophy_tile, 2);
        spr1(176, (u8)(y - 24), (u8)(trophy_tile + 1), 2);
        spr1(168, (u8)(y - 16), (u8)(trophy_tile + 2), 2);
        spr1(176, (u8)(y - 16), (u8)(trophy_tile + 3), 2);
    }
    /* le rouleau du tapis */
    if (t >= T_CARP && G->fy < 448) {
        y = sy(G->fy);
        if (y) for (i = 0; i < 4; ++i) spr1((u8)(112 + i * 8), (u8)(y - 4), GS_ROLL, 3);
    }
    /* final : gerbes d'étincelles, confettis, feu d'artifice */
    if (G->top) {
        w = (u16)(t - T_TOP);
        if (w < 160) {
            for (i = 0, a = (u8)((u8)w << 1); i < 8; ++i, a += 9) {
                k = (u8)(a & 31);                            /* phase */
                x = (u8)(k >> 1);
                if (i & 2) x = (u8)(x << 1);
                x = (u8)((i & 1) ? 100 + x : 100 - x);
                if (i >= 4) x = (u8)(x + 56);
                spr1(x, (u8)(SCR_Y + 48 - g_arc[k]), (u8)((i & 1) ? GS_FLASH : GS_SPARK), 3);
            }
            for (i = 0, a = (u8)w, x = 8; i < 8; ++i, a += 23, x += 31) {
                y = (u8)(a + ((i & 1) ? (u8)w << 1 : (u8)w));
                if (y >= 168) y = (u8)(y - 88);
                spr1((u8)(x + ((((u8)w >> 2) + i) & 7)), (u8)(SCR_Y + y), confetti_tile, (u8)(3 | ((i & 3) << 6)));
            }
        }
        if (w < 130) {
            fw_sound((u8)(130 - w));
            far_call(20, fw_draw, 130 - w);
        } else if (w >= 190 && w < 320) {   /* (3.64) seconde salve */
            fw_sound((u8)(320 - w));
            far_call(20, fw_draw, 320 - w);
        }
    }
    /* flashs des photographes dans les tribunes */
    if (t >= T_WALK) {
        for (i = 0; i < 2; ++i) {
            a = rand8();
            if (a & 1) continue;
            x = (u8)((a & 2) ? 228 + (a & 15) : (a & 15) + 4);
            y = (u8)(SCR_Y + 16 + (rand8() & 127));
            spr1(x, y, GS_FLASH, 3);
        }
    }
    spr_end();
}

/* ---------------------------------------------------------------------- */
/* (3.57) gros plan : la scène de nuit. Le décor du court (filet, poteaux,  */
/* lignes, chaise d'arbitre) laisse place à une rampe de projecteurs        */
/* (rangée 10) et à deux projecteurs (rangée 11), dont les faisceaux         */
/* balayent la scène (rangées 12 à 17, de part et d'autre du vainqueur) ;   */
/* l'estrade dorée prend du relief (rebord, cannelures, médaillon du 1).     */
/* Tuiles $F0-$F8 de la table du décor (libres à cet écran : les            */
/* applaudissements du finaliste occupent $E3-$EE ; avant, les cônes y      */
/* étaient posés et le finaliste devenait un motif de cône en applaudissant).*/
/* ---------------------------------------------------------------------- */
#define ST_T   0xF0             /* rampe, projecteur (2), plein, moitié gauche, moitié droite ; les mêmes atténués ($F6-$F8) */
#define BR0    12               /* première rangée des faisceaux */
#define BRN    6
#define B_ROW  zb_nt[0]
#define B_L1   zb_nt[1]         /* dernière colonne à gauche du vainqueur */
#define B_R0   zb_nt[2]         /* première colonne à droite */
#define B_BUF  (zb_nt + 16)
extern u8 c_dbl;
void gm_fx(void);
static const u8 st_chr[12 * 16] = {
    /* TRUSS */ 0xFF, 0x81, 0x42, 0x24, 0x18, 0x24, 0x42, 0xFF, 0xFF, 0x81, 0x42, 0x24, 0x18, 0x24, 0x42, 0xFF,
    /* LAMPL */ 0x1F, 0x3F, 0x7F, 0x7F, 0x3F, 0x1F, 0x3F, 0x00, 0x1F, 0x3F, 0x7F, 0x7F, 0x3F, 0x00, 0x00, 0x00,
    /* LAMPR */ 0xF8, 0xFC, 0xFE, 0xFE, 0xFC, 0xF8, 0xFC, 0x00, 0xF8, 0xFC, 0xFE, 0xFE, 0xFC, 0x00, 0x00, 0x00,
    /* FULL  */ 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    /* LH    */ 0xA0, 0x50, 0xA0, 0x50, 0xA0, 0x50, 0xA0, 0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    /* RH    */ 0x0A, 0x05, 0x0A, 0x05, 0x0A, 0x05, 0x0A, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    /* FULL atténué, moitiés (bas des faisceaux) */ 0x88, 0x22, 0x88, 0x22, 0x88, 0x22, 0x88, 0x22, 0, 0, 0, 0, 0, 0, 0, 0,
    0x80, 0x20, 0x80, 0x20, 0x80, 0x20, 0x80, 0x20, 0, 0, 0, 0, 0, 0, 0, 0,
    0x08, 0x02, 0x08, 0x02, 0x08, 0x02, 0x08, 0x02, 0, 0, 0, 0, 0, 0, 0, 0,
    /* TOP   */ 0xFF, 0xFF, 0x00, 0xFF, 0x00, 0x55, 0x00, 0xFF, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xAA, 0xFF, 0xFF,
    /* FACE  */ 0x8C, 0x8C, 0x8C, 0x8C, 0x8C, 0x8C, 0x8C, 0x8C, 0x7B, 0x7B, 0x7B, 0x7B, 0x7B, 0x7B, 0x7B, 0x7B,
    /* MED   */ 0xBC, 0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFE, 0xBC, 0x7F, 0x67, 0xC7, 0xE7, 0xE7, 0xE7, 0x43, 0x7F,
};
static const s8 st_sin[32] = { 0, 2, 5, 7, 8, 10, 11, 12, 12, 12, 11, 10, 8, 7, 5, 2, 0, -2, -5, -7, -8, -10, -11, -12, -12, -12, -11, -10, -8, -7, -5, -2 };

void gm_stage(void)
{
    u8 r, c;
    const u8 *p;
    /* tuiles : rampe, projecteurs, faisceaux ($F0-$F5), puis l'estrade
       ($A8 dessus, $A9 face, $AA médaillon du 1) */
    vram_adr((u16)ST_T << 4);
    for (p = st_chr; p != st_chr + 9 * 16; ++p) vram_put(*p);
    vram_adr(0x0A80);
    for (; p != st_chr + 12 * 16; ++p) vram_put(*p);
    /* rampe et projecteurs à la place des poteaux et du filet */
    vram_adr(NTADR(2, 10)); vram_fill(ST_T, 28);
    vram_adr(NTADR(2, 11)); vram_fill(0, 28);
    vram_adr(NTADR(7, 11)); vram_put(ST_T + 1); vram_put(ST_T + 2);
    vram_adr(NTADR(23, 11)); vram_put(ST_T + 1); vram_put(ST_T + 2);
    /* chaise d'arbitre : la tribune de côté continue */
    for (r = 8; r < 12; ++r) { vram_adr(NTADR(30, r)); vram_put((u8)(r & 1 ? 0xB1 : 0xB2)); }
    /* lignes de côté (couloirs, colonnes 2, 4, 27 et 29 : poddecor.s)
       effacées ; les rangées des faisceaux sont redessinées par gm_beams
       (sans relire le plan : la NMI peut couper une lecture du PPU) */
    for (r = BR0; r < 30; ++r)
        for (c = 2; c < 30; c += (c == 4 ? 23 : 2)) { vram_adr(NTADR(c, r)); vram_put(0); }
    B_ROW = 0;
    B_L1 = (u8)(c_dbl ? 11 : 13);
    B_R0 = (u8)(c_dbl ? 21 : 19);
}

/* une moitié de rangée : colonnes c0 à c1, faisceau de centre x (demi-
   colonnes) et de demi-largeur w */
static void st_half(u8 r, u8 c0, u8 c1, s8 x, u8 w)
{
    u8 c, *d = B_BUF, a, b, f = (u8)(r >= BR0 + 4 ? ST_T + 3 + 3 : ST_T + 3);   /* (deux dernières rangées : lumière atténuée) */
    s8 l = (s8)(x - w), h = (s8)(x + w);
    for (c = c0; c <= c1; ++c) {
        a = (u8)((s8)(c << 1) >= l && (s8)(c << 1) < h);
        b = (u8)((s8)((c << 1) + 1) >= l && (s8)((c << 1) + 1) < h);
        *d++ = (u8)(a ? (b ? f : f + 1) : (b ? f + 2 : 0));
    }
    vbuf_raw(NTADR(c0, r), B_BUF, (u8)(c1 - c0 + 1));
}

/* à chaque trame du gros plan (après les autres écritures du tampon) : la
   lumière respire (gm_fx) ; une trame sur deux, une rangée des faisceaux
   redessinée (les deux côtés) ; les faisceaux se croisent et s'écartent en
   2 s environ */
void gm_beams(void)
{
    u8 k;
    s8 o;
    gm_fx();
    if ((u8)pod_t & 1) return;
    k = (u8)(B_ROW + 1);                              /* 1 à 6 rangées sous le projecteur */
    o = (s8)(st_sin[(u8)(pod_t >> 2) & 31] * (s8)k / 6);
    st_half((u8)(BR0 + B_ROW), 2, B_L1, (s8)(16 + o), (u8)(k + 1));
    st_half((u8)(BR0 + B_ROW), B_R0, 29, (s8)(48 - o), (u8)(k + 1));
    if (++B_ROW == BRN) B_ROW = 0;
}
