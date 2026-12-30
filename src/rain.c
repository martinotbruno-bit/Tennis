/* Royal Martinot — (3.37) interruption pour la pluie (banque 9).          */
/* ---------------------------------------------------------------------- */
/* En condition PLUIE, une fois par match, à un changement de côté (après  */
/* au moins 5 jeux) : l'averse redouble, l'arbitre annonce l'interruption, */
/* les joueurs restent assis ; la bâche (toile                           */
/* grise, rouleau clair) se déroule depuis chaque fond de court jusqu'au   */
/* filet, une rangée de tuiles à la fois, en vue de dessus comme en        */
/* perspective. Puis la pluie cesse, le soleil revient (condition JOUR),   */
/* la bâche s'enroule vers les fonds de court                             */
/* le court d'origine revient rangée par rangée (gardé au début, */
/* décompressé de la ROM dans RAINBUF), sans coupure de l'écran.           */
/* Tuiles : « > » ($3E, toile) et « ? » ($3F, rouleau), absentes des       */
/* écrans de match, redessinées                                             */
/* pendant l'interruption, puis rétablies (motifs de la police).           */
/* (3.39) bâche entièrement déroulée 8 s ; rien ne l'abrège.               */
/* ---------------------------------------------------------------------- */
#include "game_int.h"
#include "app.h"
#include "audio.h"
#include "gfx.h"
#include "assets.h"

#pragma bss-name(push, "VRAMBUF")
u8 rd_st;             /* 1 : interruption en cours */
u8 rd_done;           /* interruption déjà faite dans ce match */
u16 rd_t;             /* trames depuis le début */
u8 rq_n, rq_a[12];
u8 rd_pk;             /* motifs à envoyer (2 -> 0), rd_pm : 0 ceux de la pluie, 1 ceux d'origine */
u8 rd_pm;     /* écritures en attente (index d'opération), envoyées dès que le budget VBlank le permet */
#pragma bss-name(pop)
#pragma bss-name(push, "RAINBUF")
u8 rd_nt[23 * 32];                 /* rangées 6 à 28 du court d'origine */
u8 rd_buf[64];                     /* décompression (lecture par blocs), motifs d'origine */
u8 rd_row[32];                     /* rangée à écrire */
u8 rd_at[64];                      /* (perspective) attributs d'origine de l'écran du court */
u16 rd_cov;                        /* (perspective) paires de rangées couvertes (bit p : rangées 2p et 2p + 1) */
static u8 rd_k, rd_sc, rd_back;   /* pas de la bâche, trames avant le suivant, enroulement */
#pragma bss-name(pop)

extern u8 sc_games[2], pal_buf[32], inc_off;
void set_msg(const char *a, const char *b, u8 t);
u8 rand8(void);
void rain_tick(void);        /* banque 3 (extras.c) */
/* (3.73) peau d'un joueur de la couleur du court (hâlée $26 sur la terre
   battue $26) : un ton plus claire, sinon le joueur se fond dans le court
   (après pal_players_match ; aussi appelée par game.c) */
void skin_fix(void)
{
    u8 i;
    for (i = 17; i < 25; i += 4) if (pal_buf[i] == pal_buf[1]) pal_buf[i] ^= 0x10;
}
u16 __fastcall__ venue_pal_f(u16 cw);   /* banque 30 */
#pragma bss-name(push, "RAINBUF")   /* (variables locales statiques : code plus court) */
#pragma static-locals(on)

#define T_TARP 0x3E
#define T_ROLL 0x3F
#define TARP_C 0x00          /* gris de la toile (couleur 3 du court, celle du filet, le temps de l'interruption) */
u16 __fastcall__ rd_keep_f(u16 u);    /* rain4.c, banque 12 */
u16 __fastcall__ rd_flush_f(u16 u);
u16 __fastcall__ rd_step_f(u16 a);
#define R2(f, a) far_call(BANK_RAIN2, (void *)(f), (a))
#define R3(f, a) far_call(9, (void *)(f), (a))   /* (rain3.c, banque 9 : la même, depuis la 3.71) */
#define R4(f, a) far_call(12, (void *)(f), (a))   /* (rain4.c, banque 12 ; 23 avant la 4.01) */
#define RD_COVER 50          /* début du déroulé */
#define RD_STEP  7           /* trames par rangée */
#define RD_FULL  480         /* (3.39) bâche entièrement déroulée : 8 s (NTSC) */

/* motifs : toile unie (couleur 3, passée au gris), rouleau (clair, bords
   de la couleur de la toile) */
static const u8 pat[32] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF,  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
static const u8 pat_t[5] = { T_TARP, T_ROLL, 0x27, 0x2B, 0x2C };   /* (3.41 : perspective, bouts du rouleau aux bords en biais : glyphes ? ' + ,) */
/* perspective : rouleau en $3E, dans la palette de la toile (couleur 2 : gris
   de la toile, couleur 3 : blanc) : tube clair bordé de gris */
static const u8 pat_pr[16] = { 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00,  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
static u8 rd_net;                  /* couleur du filet (ou du contour des textes), rendue à la fin */

extern u8 st_spc[2];   /* (4.01) spc.s : coups spéciaux gagnants, remis à zéro avec le match */
extern u8 cheat_f;
void rain_reset(void) { rd_st = 0; rd_done = 0; st_spc[0] = st_spc[1] = 0; cheat_f &= 3; }   /* (4.02) codes secrets : inactifs jusqu'à cht_f (cheat.s) */

/* début du temps assis au changement de côté : interruption ? */
u16 __fastcall__ rain_go_f(u16 unused)
{
    (void)unused;
    if (inc_off || rd_done || cfg.cond != COND_RAIN || cfg.mode != GM_MATCH || (u8)(sc_games[0] + sc_games[1]) < 5 || (rand8() & 1)) return 0;
    rd_st = 1; rd_done = 1; rd_t = 0; rq_n = 0;
    return 1;
}

/* chaque trame de l'interruption ; retour 0 : terminée */
u16 __fastcall__ rain_delay_f(u16 unused)
{
    u16 t = ++rd_t;
    u16 dry;
    u8 n = (u8)(persp ? 7 : 11), k, pi = (u8)(persp ? 5 : 3);   /* (pas ; couleur de la toile : perspective, couleur 1 de la palette 1, vue de dessus, couleur 3 du court) */
    (void)unused;
    dry = (u16)(RD_COVER + n * RD_STEP + RD_FULL);   /* la pluie cesse : retrait */
    if (t < dry) {
        bank_call(BANK_EXTRAS, rain_tick);   /* averse : les gouttes tombent deux fois plus vite (l'autre pas : game.c, comme pendant toutes les séquences) ; (3.39) ni accélérée ni passée */
        if (!(t & 31) && !noise_hold) sfx_crowd(1);   /* bruit de la pluie */
    }
    if (t == 1) { set_msg("INTERRUPTION", "AVERSE", 250); sfx_whistle(); R4(rd_keep_f, 0); rd_pk = 2; rd_pm = 0; rd_k = 0; rd_back = 0; }
    /* motifs : un par trame, renvoyé tant que le budget VBlank est plein */
    if (rd_pk) {
        k = (u8)((rd_pm && persp ? 5 : 2) - rd_pk);
        if (rd_pm) bank_read(BANK_CHR, rd_buf, chr_data + ((u16)pat_t[k] << 4), 16);
        if (vbuf_raw((u16)pat_t[k] << 4, rd_pm ? (const u8 *)rd_buf : (persp && !k) ? pat_pr : pat + k * 16, 16)) --rd_pk;
    }
    if (t == RD_COVER) { rd_sc = 1; rd_cov = 0; rd_net = pal_buf[pi]; pal_buf[pi] = TARP_C; pal_dirty = 1; }   /* (la toile grise ; vue de dessus : le filet aussi ; perspective : le contour des textes du score, le temps de l'interruption) */
    if (t == 240) set_msg("INTERRUPTION", "AVERSE", 250);   /* (l'annonce reste affichée) */
    if (t == dry - 60) set_msg("LA PLUIE", "A CESSÉ", 250);
    if (t == dry) {
        /* le soleil revient : couleurs du jour (sans recharger le court) */
        cfg.cond = COND_DAY;
        pal_set_court(cfg.surface, COND_DAY, cfg.env);
        far_call(BANK_X2, (void *)venue_pal_f, COND_DAY);
        pal_players_match(cfg.chr[0], cfg.chr[1]);
        skin_fix();
        rd_net = pal_buf[pi]; pal_buf[pi] = TARP_C;   /* (la toile reste grise jusqu'à la fin de l'enroulement) */
        rd_back = 1; rd_k = n; rd_sc = 1;
    }
    /* un pas de la bâche toutes les RD_STEP trames : déroulée (0 à n), puis
       enroulée (n à 0) ; ensuite les motifs
       d'origine reviennent, et le jeu reprend */
    if (t >= RD_COVER && rd_k != 255 && (rd_back || rd_k <= n) && !--rd_sc) {
        rd_sc = RD_STEP;
        R3(rd_step_f, (u8)(rd_k | (rd_back << 7)));
        if (rd_back) { if (!rd_k--) { rd_pk = (u8)(persp ? 5 : 2); rd_pm = 1; pal_buf[pi] = rd_net; pal_dirty = 1; } }
        else if (++rd_k > n) { pal_buf[1] = TARP_C; pal_dirty = 1; }   /* (3.44) bâche entièrement déroulée : le court qui reste visible (rangée du filet, abords des fonds de court) passe au gris de la toile ; couleurs du court rendues au retour du soleil */
    }
    k = (u8)R2(rd_flush_f, 0);
    if (rd_back && rd_k == 255 && !k && !rd_pk) {
        set_msg("REPRISE", "DU JEU", 90);
        rd_st = 0;
        return 0;
    }
    return 1;
}
#pragma bss-name(pop)
