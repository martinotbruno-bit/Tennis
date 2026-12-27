/* Royal Martinot — séquences animées du match (banque 13).
 *  - entrée des joueurs : ils sortent du tunnel (en bas à droite), longent
 *    le court et gagnent leur place, saluent le public, puis l'arbitre lance
 *    une pièce : « PILE ! » ou « FACE ! », et l'équipe qui sert est annoncée ;
 *  - changement de côté : les joueurs vont s'asseoir sur leur chaise, près
 *    de l'arbitre (serviette sur les épaules, gourde), puis rejoignent leur
 *    nouvelle place en passant à côté du poteau du filet ;
 *  - fin du match : les vainqueurs tombent à genoux, poings levés, puis
 *    s'allongent sur le dos, raquette lâchée ; tous vont au filet se serrer
 *    la main, puis saluent l'arbitre.
 * A ou START passe la séquence. Les poses viennent du jeu de tuiles F (zone
 * partagée, chargé pendant les séquences : extras.c) ; les accessoires
 * (chaise, gourde, serviette, raquette au sol) aussi ; la pièce est la
 * tuile de la balle. cer_skip (mis à 1 par les tests à chaque trame) passe
 * toutes les séquences.
 * Variables : RAM de cartouche libre (bloc SAVEDATA, non sauvegardé ; la RAM
 * interne est pleine). */
#include "game_int.h"
#include "rules.h"
#include "court.h"
#include "gfx.h"
#include "audio.h"
#include "assets.h"
#include "assets_swap.h"
extern u8 hl_mode;                 /* plan de la ramasseuse (highlight.c) */
extern u8 sun_pend;
extern u8 st_t;                     /* bandeau du set : 8 = affiché (train.c) */
extern u8 brk_pend;                 /* fin de set en attente (game.c) */
extern u8 toss_q, cer_req, toss_c;  /* tirage au sort (plus bas) */

#pragma static-locals(off)

extern const unsigned char prop_tile13, chair_tile13;   /* assets_swap.c (cette banque) : gourde, serviette, raquette ; chaise */

extern u8 hl_flags, band_t;
#pragma zpsym("hl_flags")
#define PXU(v) ((u8)(((u16)(v) << 2) >> 8))      /* pixels, valeur positive */
#define chair_d ((u8)((4 - npl) << 2))   /* (3.72) chaises : + 8 px en simple (npl 2), 0 en double (cer_draw) */

#define CER_ENTRY  1    /* marche depuis le tunnel */
#define CER_WAVE   2    /* salut au public */
#define CER_TOSS   3    /* pièce lancée par l'arbitre */
#define CER_CHAIR  4    /* changement de côté : vers les chaises */
#define CER_SEAT   5    /* assis */
#define CER_BACK   6    /* vers la nouvelle place */
#define CER_JOY    7    /* fin du match : à genoux, puis allongé */
#define CER_NET    8    /* vers le filet */
#define CER_SHAKE  9    /* poignée de main */
#define CER_SALUTE 10   /* salut à l'arbitre */
#define CER_CHOOSE 11   /* tirage gagné : choix du service ou du côté, sur le bandeau */
#define CER_GOSRV  12   /* du filet à la place du service */
#define CER_RECAP  13   /* récapitulatif sur le bandeau, à valider avant le service */
#define CER_PEND   0xFE /* changement de côté annoncé (positions retenues) */
#define CER_CHAIRS 0xFD /* fin de l'échange qui amène un changement de côté : les chaises apparaissent */

#define P_IDLE 0
#define P_RUN1 1
#define P_RUN2 2
#define P_SERVE 5
#define P_RUN3 19
#define P_RUN4 20
#define FLIP 0x80

#define TUNNEL_X  216   /* tunnel et couloir : à droite du court */
#define CHAIR_X   46    /* chaises : à côté de l'arbitre */
#define TOSS_X    72    /* tirage au sort : devant l'arbitre, au filet */

/* (3.47) option CAMERA FIXE (cam_on, gardée dans sw_view, stats.c) : en
   match contre l'ordinateur (un seul camp humain), l'équipe humaine reste en
   bas ; au changement de côté, sc_swap ne change pas, la « caméra » passe
   dans l'autre coin : l'arbitre et sa chaise changent de côté (ump_side,
   décor : load_court, extras.c ; arbitre : ump_draw, poses.s), pendant un
   plan de coupe (cam_swap, puis hl_mode 6, highlight.c) */
u16 __fastcall__ cam_swap_f(u16 f);   /* (mreset.c, banque 16) */
#define cam_swap(f) far_call(16, (void *)cam_swap_f, f)

#pragma bss-name(push, "SAVEDATA")
u8 cer, cer_skip, pose_force[4];
u16 cer_t;
s16 cer_sx[4], cer_wx[4];           /* (3.47 : lues par cam_swap, gamefix.c) */
#define sx cer_sx
#define wx cer_wx
static s16 tx[4], ty[4], sy[4];
static u8 stage[4], toss_res, qx, qy;
static char nm[6], who[14], who2[14];
#pragma bss-name(pop)

extern u8 pl_walk[4], pl_moving[4], npl, msg_timer;
extern u8 hit_stop, hs_col;   /* (3.96, game.c) */
void set_msg(const char *a, const char *b, u8 t);
void team_name(u8 t, char *out);
void __fastcall__ proj2(u8 x, u8 y);
extern u8 proj_x, proj_y;
#pragma zpsym("proj_x")
#pragma zpsym("proj_y")


extern u8 view_x[4];              /* extras.c : vue (face / dos) inversée par sprp.s */
static void all_free(void)
{
    u8 p;
    for (p = 0; p < 4; ++p) { pose_force[p] = 0xFF; pl_moving[p] = 0; view_x[p] = 0; }
}

/* un pas vers (gx, gy) : cer_step (gamefix.c, banque fixe ; 3.47, la banque est pleine) */
u8 __fastcall__ cer_step(u8 p, s16 gx, s16 gy);
#define step_to cer_step
/* trajet en 2 temps : jusqu'au couloir (wx, ty), puis jusqu'à (tx, ty) */
static u8 walk(u8 p)
{
    if (stage[p] == 0) {
        if (step_to(p, wx[p], ty[p])) stage[p] = 1;
        return 0;
    }
    if (stage[p] == 1 && step_to(p, tx[p], ty[p])) { stage[p] = 2; pose_force[p] = P_IDLE; }
    return (u8)(stage[p] == 2);
}

/* fin de séquence : chacun à sa place */
static void finish(void)
{
    u8 p;
    if (cer >= CER_ENTRY && cer <= CER_BACK)
        for (p = 0; p < npl; ++p) { plx[p] = tx[p]; ply[p] = ty[p]; }
    if (sun_pend && (cer == CER_CHAIR || cer == CER_SEAT)) hl_mode = 5;   /* (changement de côté passé : le soleil quand même) */
    if (cer == CER_CHAIR || cer == CER_SEAT) cam_swap(2);   /* (3.47 : chacun déjà à sa place) */
    if (cer >= CER_ENTRY && cer <= CER_TOSS || cer == CER_CHOOSE) { toss_q = 0; cer_req = 2; }   /* (tirage passé : le gagnant sert, places du service) */
    if (cer == CER_GOSRV) for (p = 0; p < npl; ++p) { plx[p] = tx[p]; ply[p] = ty[p]; }
    if (cer == CER_RECAP || cer == CER_GOSRV) toss_q = 0;
    all_free();
    cer = 0;
}

/* ---------------------------------------------------------------------- */
/* Entrée des joueurs (début du match) */
#define BANK_CAR 19                  /* (app.h) */
extern u8 mresume, pod_buf[];
u16 __fastcall__ mres_f(u16 unused);   /* (susp.s, banque 3 depuis la 3.95) */
extern u16 tm_set[5];
extern u8 tm_last, tm_sub;
void pad_use(void);   /* (3.77b) padblk.s */
void cer_entry(void)
{
    u8 p;
    pad_use();   /* (3.77b) en match, seules les manettes des joueurs humains (padblk.s) */
    cer_skip = 0;
    for (p = 0; p < 5; ++p) tm_set[p] = 0;   /* chronomètre du match */
    tm_last = frame_cnt; tm_sub = 0;
    sun_pend = 0;
    all_free();
    cer = 0;
    /* reprise d'un match sauvegardé : score et statistiques, pas
       d'entrée des joueurs ni de tirage au sort ; sinon, la sauvegarde
       d'un autre match est effacée */
    if (mresume && far_call(3, (void *)mres_f, 0)) return;   /* (3.82 : ou le match de compétition suspendu à la fin d'un set, susp.s) */
    pod_buf[0] = 0;
    if (cfg.mode != GM_MATCH || cfg.demo) return;
    /* les joueurs entrent et se présentent devant l'arbitre, de part
       et d'autre du filet, pour le tirage au sort */
    for (p = 0; p < npl; ++p) {
        tx[p] = (s16)((TOSS_X + (p >= 2 ? 16 : 0)) * FP);
        ty[p] = (s16)((((p & 1) ^ sc_swap) ? NET_Y - 12 : NET_Y + 14) * FP);
        wx[p] = TUNNEL_X * FP;
        plx[p] = TUNNEL_X * FP; ply[p] = 236 * FP;
        stage[p] = 0;
        pose_force[p] = P_IDLE;
    }
    cer = CER_ENTRY;
    cer_t = 0;
    msg_timer = 0;
}

/* Changement de côté : positions avant (cer_save) et après (cer_change)
   le placement pour le service */
void cer_save(void)
{
    u8 p;
    if (cfg.mode != GM_MATCH || cfg.demo) return;
    for (p = 0; p < npl; ++p) { sx[p] = plx[p]; sy[p] = ply[p]; }
    cer = CER_PEND;
}
void cer_change(void)
{
    u8 p;
    static const u8 chair_top[4] = { 99, 99, 87, 87 }, chair_bot[4] = { 159, 159, 171, 171 };   /* (comme chair_y ; + 8 en simple) */
    if (cer != CER_PEND) return;
    for (p = 0; p < npl; ++p) {
        tx[p] = plx[p]; ty[p] = ply[p];
        plx[p] = sx[p]; ply[p] = sy[p];
        /* chaise du côté où le joueur se trouve (sans traverser le filet) */
        sx[p] = (s16)((ump_side ? 256 - CHAIR_X : CHAIR_X) * FP);
        sy[p] = (s16)((u8)((PX(ply[p]) < NET_Y ? chair_top[p] : chair_bot[p]) + chair_d) * FP);
        wx[p] = sx[p];
        stage[p] = 0;
        pose_force[p] = P_IDLE;     /* (fin de fête : sa pose n'a plus ses tuiles, jeu F chargé) */
    }
    cer = CER_CHAIR;
    cer_t = 0;
}

/* Fin du match */
void cer_end(void)
{
    u8 p;
    if (cfg.mode != GM_MATCH || cfg.demo) return;
    if (!cer_skip) { hit_stop = 75; hs_col = pal_buf[29]; ppu_mask |= 1; }   /* (3.96) photo du point gagnant : l'image se fige en noir et blanc (hs_end, game.c) */
    for (p = 0; p < npl; ++p) stage[p] = 0;
    cer = CER_JOY;
    cer_t = 0;
}

/* ---------------------------------------------------------------------- */
/* Le point qui vient de finir amène-t-il un changement de côté, ou une fin
   de set (passage aux chaises) ? Mêmes règles que rules_point. */
extern u8 pending_winner, end_reason;
/* fin de set (sauf balle de match gagnée) : passage aux chaises */
extern u8 sc_crit;
static u8 set_brk(u8 w) { return (u8)!((sc_crit & 4) && ((sc_crit >> w) & 1)); }
static u8 change_next(u8 w)
{
    u8 o = (u8)(w ^ 1), pw = (u8)(sc_points[w] + 1), g, n;
    if (sc_over) return 0;
    if (sc_tiebreak) {
        if (pw >= 7 && pw >= sc_points[o] + 2) return set_brk(w);
        n = (u8)(sc_points[0] + sc_points[1] + 1);
        while (n >= 6) n -= 6;
        return (u8)(n == 0);
    }
    if (pw < 4 || pw < sc_points[o] + 2) return 0;
    g = (u8)(sc_games[w] + 1);
    if (g >= sc_games_per_set && g >= sc_games[o] + 2) return set_brk(w);
    return (u8)((g + sc_games[o]) & 1);
}
/* à chaque trame (swap_tick) : les chaises apparaissent à la fin de
   l'échange qui amène un changement de côté ; s'il y a un ralenti,
   seulement après lui (ni avant ni pendant le ralenti) */
void cer_watch(void)
{
    if (cer == CER_CHAIRS && ms != MS_DEAD) cer = 0;
    if (cer || ms != MS_DEAD || rp_pending || cfg.mode != GM_MATCH || cfg.demo || end_reason != 2) return;
    if (change_next(pending_winner)) cer = CER_CHAIRS;
}

/* tirage au sort : question posée sur le bandeau (highlight.c) ;
   cer_req : places du service à recalculer (game.c) */
u8 toss_q, cer_req, toss_c;          /* (toss_c : l'équipe qui choisit) */
extern u8 band_rows;
/* appui de la manette d'un joueur humain de l'équipe t ($FF : ordinateur) */
static u8 toss_pad(u8 t)
{
    u8 p;
    for (p = t; p < npl; p = (u8)(p + 2))
        if (cfg.ctrl[p] != CTRL_CPU) return cfg.ctrl[p] == CTRL_PAD2 ? pad2_new : pad1_new;
    return 0xFF;
}
/* avant et après le placement pour le service (game.c) : les joueurs
   partent de là où ils sont (au filet) */
void cer_pre(void) { u8 p; for (p = 0; p < npl; ++p) { sx[p] = plx[p]; sy[p] = ply[p]; } }
void cer_post(void)
{
    u8 p;
    for (p = 0; p < npl; ++p) { tx[p] = plx[p]; ty[p] = ply[p]; if (cer_req == 1) { plx[p] = sx[p]; ply[p] = sy[p]; } }
    if (cer_req == 1) { cer = CER_GOSRV; cer_t = 0; }
}
/* « ALEX : PILE » : nom de l'équipe t et ce que l'arbitre lui attribue */
static void name_side(u8 t, char *out)
{
    u8 i;
    const char *w = (u8)(toss_res ^ t) ? "FACE" : "PILE";
    team_name(t, nm);
    for (i = 0; i < 5 && nm[i]; ++i) out[i] = nm[i];
    out[i++] = ' '; out[i++] = ':'; out[i++] = ' ';
    while (*w) out[i++] = *w++;
    out[i] = 0;
}

extern u8 band_hold;
#pragma zpsym("band_hold")
/* un joueur à la manette (pas de démonstration) */
static u8 seat_human(void)
{
    u8 i;
    if (cfg.demo) return 0;
    for (i = 0; i < npl; ++i) if (cfg.ctrl[i] != CTRL_CPU) return 1;
    return 0;
}
extern u8 rd_st;
#define BANK_RAIN 9   /* (app.h) */
u16 __fastcall__ rain_go_f(u16 u);
u16 __fastcall__ rain_delay_f(u16 u);
void cer_tick(void)
{
    u8 p, done = 1, win, top;
    if (cer >= CER_CHAIRS) return;
    ++cer_t;
    if (rd_st) { if (!far_call(BANK_RAIN, (void *)rain_delay_f, 0)) cer_t = 200; return; }   /* (3.39) interruption pour la pluie : les joueurs restent assis (rain.c) */
    if (cer_skip || (((pad1_new | pad2_new) & (PAD_A | PAD_START)) && cer != CER_CHOOSE && !((cer == CER_SEAT || cer == CER_CHAIR) && cfg.mode == GM_MATCH && seat_human()))) {   /* (le choix du tirage se fait par A ou B) */   /* (assis, l'appui fait défiler les statistiques ; 2.97 : en allant aux chaises, il ne saute plus la pause) */
        /* passer : fin du match, il reste peu de temps (sauf pour les
           tests, qui gardent la durée d'avant) */
        if (cer >= CER_JOY && !cer_skip && ms_timer > 20) ms_timer = 20;
        finish();
        return;
    }
    switch (cer) {
    case CER_ENTRY:
        for (p = 0; p < npl; ++p)
            if (cer_t < (u16)(p * 16)) { pose_force[p] = P_IDLE; done = 0; }   /* sorties échelonnées */
            else if (!walk(p)) done = 0;
        if (done) { cer = CER_WAVE; cer_t = 0; sfx_crowd(6); }
        break;
    case CER_WAVE:
        /* salut : raquette levée, agitée */
        for (p = 0; p < npl; ++p) pose_force[p] = (u8)((cer_t >> 3) & 1 ? P_SERVE : P_IDLE);
        if (cer_t >= 48) { cer = CER_TOSS; cer_t = 0; all_free(); for (p = 0; p < npl; ++p) pose_force[p] = P_IDLE; toss_res = (u8)(rand8() & 1); }
        /* toss_res : ce que l'arbitre attribue à l'équipe 0 (0 pile, 1 face) */
        break;
    case CER_TOSS:
        /* tirage au sort : l'arbitre attribue pile ou face à chaque joueur
           (au hasard), lance la pièce, et annonce le résultat ; le gagnant
           sert (le premier serveur, tiré au hasard au début du match : la
           pièce tombe du côté qu'on lui a attribué) */
        if (cer_t == 1) {
            name_side(0, who); name_side(1, who2);
            set_msg(who, who2, 64);
        }
        if (cer_t == 104) {
            team_name(sc_server, nm);
            for (p = 0; p < 5 && nm[p]; ++p) who[p] = nm[p];
            who[p++] = ' '; who[p++] = 'G'; who[p++] = 'A'; who[p++] = 'G'; who[p++] = 'N'; who[p++] = 'E'; who[p] = 0;
            set_msg((u8)(toss_res ^ sc_server) ? "FACE !" : "PILE !", who, 70);
            sfx_clap();
        }
        if (cer_t >= 150) { cer = CER_CHOOSE; cer_t = 0; toss_q = 1; toss_c = sc_server; band_rows |= 3; band_t = 48; }
        break;
    case CER_CHOOSE:
        /* tirage au sort, comme au vrai tennis : le gagnant choisit
           de servir (A) ou le côté (B). Qui choisit le côté désigne EN HAUT
           (A) ou EN BAS (B) ; si c'est le gagnant, le perdant choisit alors
           de servir (A) ou de recevoir (B). Chacun avec sa manette ;
           l'ordinateur choisit seul (il sert ; il garde son côté).
           toss_c : l'équipe qui choisit ; toss_q : 1 service ou côté (gagnant),
           2 côté (perdant, après « servir »), 5 côté (gagnant), 4 servir ou
           recevoir (perdant) */
        top = toss_pad(toss_c);
        /* ordinateur : choix variés, servir le plus souvent (3 fois sur
           4), sinon le côté ; laissé choisir, il sert 7 fois sur 8 ; le côté :
           au hasard */
        if (top == 0xFF && cer_t == 60) {
            win = rand8();
            top = (u8)(toss_q == 1 ? (win < 192 ? PAD_A : PAD_B) : toss_q == 4 ? (win < 224 ? PAD_A : PAD_B) : (win & 1) ? PAD_A : PAD_B);
        } else if (top == 0xFF) top = 0;
        if (!(top & (PAD_A | PAD_B))) break;
        win = toss_c;
        if (toss_q == 1) {
            if (top & PAD_A) { sc_server = win; toss_c = (u8)(win ^ 1); toss_q = 2; }
            else toss_q = 5;
        } else if (toss_q == 4) {
            sc_server = (u8)((top & PAD_A) ? win : win ^ 1);
            toss_q = 0;
        } else {
            if (!cam_fix) sc_swap = (u8)((top & PAD_A) ? (win & 1) ^ 1 : win & 1);   /* (côté de l'équipe : (t ^ sc_swap), 1 en haut ; 3.47 : CAMERA FIXE, l'humain reste en bas) */
            if (toss_q == 5) { toss_c = (u8)(win ^ 1); toss_q = 4; }
            else toss_q = 0;
        }
        cer_t = 0;
        if (toss_q) { band_rows |= 3; sfx_menu_move(); }
        else { sfx_menu_ok(); cer_req = 1; }   /* (game.c : places du service, puis CER_GOSRV) */
        break;
    case CER_GOSRV:
        for (p = 0; p < npl; ++p) if (!step_to(p, tx[p], ty[p])) done = 0;
        if (done) {
            /* récapitulatif : qui sert, de quel côté ; A pour jouer */
            cer = CER_RECAP; cer_t = 0; toss_q = 3; band_rows |= 3; band_t = 48;   /* (BAND_WAIT : le bandeau monte aussitôt, en 10 trames) */
            for (p = 0; p < npl; ++p) pose_force[p] = P_IDLE;
        }
        break;
    case CER_RECAP:
        /* validé par A ou START (passage commun, plus haut) ; sans joueur
           humain, au bout de 90 trames */
        if (!seat_human() && cer_t >= 90) { toss_q = 0; all_free(); cer = 0; }
        break;
    case CER_CHAIR:
        for (p = 0; p < npl; ++p)
            if (stage[p] < 2) {
                if (step_to(p, sx[p], sy[p])) { stage[p] = 2; pose_force[p] = (u8)(POSE_SIT | (ump_side ? FLIP : 0)); }
                else done = 0;
            }
        if (done) { cer = CER_SEAT; cer_t = 0; band_t = 0; }   /* (le bandeau resté affiché repart de la 1re page) */
        break;
    case CER_SEAT:
        for (p = 0; p < npl; ++p) pose_force[p] = (u8)(POSE_SIT | (ump_side ? FLIP : 0));   /* (tourné vers le court) */
        if (cer_t == 1 && !brk_pend && cfg.cond == COND_RAIN && far_call(BANK_RAIN, (void *)rain_go_f, 0)) break;   /* (3.39) */
        /* fin de set : une fois assis, l'écran du set (game.c) */
        /* avec un joueur humain, le bandeau du set attend un appui
           (A, B ou START), une fois affiché ; sinon 40 trames */
        if (brk_pend) {
            if (!seat_human()) { if (cer_t >= 40) brk_pend = 2; }
            else if (st_t == 8 && cer_t >= 30 && ((pad1_new | pad2_new) & (PAD_A | PAD_B | PAD_START))) { sfx_menu_ok(); brk_pend = 2; }
            break;
        }
        /* en match, un peu plus long : le bandeau du bas montre le
           score puis 4 statistiques (A ou START passe) */
        /* avec un joueur humain, les statistiques du bandeau défilent
           à l'appui et restent affichées : les joueurs ne repartent qu'après
           la dernière page (band_hold = 2, highlight.c) */
        if (cfg.mode == GM_MATCH && seat_human()) { if (band_hold == 2) { band_hold = 0; cer_t = 250; } else if (cer_t > 200) cer_t = 200; }
        if (cer_t >= (cfg.mode == GM_MATCH ? 250 : 130)) {
            cer = CER_BACK; cer_t = 0;
            /* la ramasseuse de balles, plan télé : (3.71) seulement au
               changement de balles (avant : aussi un changement de côté sur deux) */
            if (cfg.mode == GM_MATCH && cfg.replays == 1 && !cfg.demo && (sc_balls & 0x30) == 0x20) hl_mode = 4;
            /* crépuscule : la lumière change, plan du soleil couchant */
            if (sun_pend) hl_mode = 5;
            for (p = 0; p < npl; ++p) stage[p] = 0;
            /* (3.47) CAMERA FIXE : la caméra passe dans l'autre coin, derrière
               le plan de la ramasseuse ou du soleil, sinon un plan de coupe */
            cam_swap(3);
        }
        break;
    case CER_BACK:
        for (p = 0; p < npl; ++p) if (!walk(p)) done = 0;
        if (done) finish();
        break;
    case CER_JOY:
        /* 0-59 : fête habituelle ; 60-89 : (3.21) course sur place, poings
           levés ; 90-129 : vainqueurs à genoux, poings levés ; 130-199 :
           allongés sur le dos, raquette lâchée */
        for (p = 0; p < npl; ++p) {
            win = (u8)((p & 1) == sc_winner);
            if (cer_t < 60) pose_force[p] = 0xFF;
            else if (!win) pose_force[p] = P_IDLE;
            else if (cer_t < 90) pose_force[p] = (u8)((cer_t >> 3) & 1 ? POSE_VRUN2 : POSE_VRUN1);
            else pose_force[p] = cer_t < 130 ? POSE_VICTORY : POSE_SUPINE;
        }
        if (cer_t >= 200) {
            /* au filet : bas à gauche du centre, haut à droite (les mains se
               rejoignent au-dessus du filet) ; en double, par paires */
            for (p = 0; p < npl; ++p) {
                top = (u8)(((p & 1) ^ sc_swap) != 0);
                tx[p] = (s16)((CENTER_X + (top ? 7 : -7) - (p >= 2 ? 26 : 0)) * FP);
                ty[p] = (s16)((top ? NET_Y - 4 - (p >= 2 ? 8 : 0) : NET_Y + 9 + (p >= 2 ? 8 : 0)) * FP);   /* (3.74) en double, la 2e paire un peu en retrait : moins de 8 sprites par ligne (sinon clignotement) */
                stage[p] = 1;
            }
            cer = CER_NET; cer_t = 0;
        }
        break;
    case CER_NET:
        for (p = 0; p < npl; ++p) if (!walk(p)) done = 0;
        if (done) { cer = CER_SHAKE; cer_t = 0; sfx_crowd(4); }
        break;
    case CER_SHAKE:
        for (p = 0; p < npl; ++p) {
            top = (u8)(((p & 1) ^ sc_swap) != 0);
            pose_force[p] = (u8)(POSE_SHAKE | (top ? FLIP : 0));
        }
        if (cer_t >= 50) { cer = CER_SALUTE; cer_t = 0; }
        break;
    case CER_SALUTE:
        /* tournés vers l'arbitre (à gauche), raquette levée */
        for (p = 0; p < npl; ++p) pose_force[p] = (u8)(((cer_t >> 3) & 1 ? P_SERVE : P_IDLE) | (ump_side ? 0 : FLIP));   /* (3.47 : arbitre à droite, CAMERA FIXE) */
        if (cer_t >= 60) { all_free(); cer = 0; }
        break;
    }
}

/* ---------------------------------------------------------------------- */
/* Accessoires : derrière les joueurs (cer_draw, après eux dans l'OAM) ou
   devant (cer_front, avant eux) */
static void at(u8 p)
{
    qx = PXU(plx[p]); qy = PXU(ply[p]);
    if (persp) { proj2(qx, qy); qx = proj_x; qy = proj_y; }
}
/* accessoire à qx + d, en miroir quand l'arbitre est à droite (3.47) */
static void __fastcall__ prop(s8 d, u8 y, u8 t)
{
    spr1((u8)(ump_side ? qx - 7 - d : qx + d), y, t, (u8)(ump_side ? 0x42 : 2));
}
void cer_front(void)
{
    u8 p;
    if (cer != CER_SEAT) return;
    for (p = 0; p < npl; ++p) {
        at(p);
        /* assis de profil, tourné vers le court (à droite ; 3.47 : à gauche,
           arbitre à droite, accessoires en miroir) */
        prop(-4, (u8)(qy - 14), (u8)(prop_tile13 + 1));        /* serviette autour du cou */
        if ((u8)(cer_t + p * 40) % 80 < 30)
            prop(2, (u8)(qy - 21), prop_tile13);               /* il boit à la gourde */
    }
}
/* chaises des changements de côté : à côté de l'arbitre, une par joueur
   (dès la fin de l'échange, puis pendant la marche et la pause) */
/* (3.72) symétriques autour du filet dessiné (environ 12 px de chaque
   côté, mesuré sur l'image) ; en simple, le court est 8 px plus bas sous
   les sprites (défilement) : chair_d = 8. Avant : 100 et 158 (88 et 170) */
static const u8 chair_y[4] = { 99, 159, 87, 171 };
void cer_draw(void)
{
    u8 p, h, t;
    if (cer == CER_TOSS && cer_t >= 60 && cer_t < 104) {
        /* pièce lancée par l'arbitre : monte, retombe, tourne */
        t = (u8)(cer_t - 60);
        h = (u8)((t * (u8)(44 - t)) >> 4);
        spr1((u8)(ump_side ? 205 : 44), (u8)(110 - h), (u8)(ball_base + ((t >> 2) & 1 ? 12 : 8)), 2);   /* pile (grande balle) / tranche (balle écrasée) */
    }
    /* fin de l'échange : les chaises n'apparaissent qu'une fois le
       bandeau du score entièrement à l'écran (hl_flags bit 2, highlight.c) */
    if ((cer == CER_CHAIRS && (hl_flags & 4)) || cer == CER_CHAIR || cer == CER_SEAT) {
        for (p = 0; p < (u8)(npl == 4 ? 4 : 2); ++p) {
            qx = (u8)(ump_side ? 256 - CHAIR_X : CHAIR_X); qy = (u8)(chair_y[p] + chair_d);
            if (persp) { proj2(qx, qy); qx = proj_x; qy = proj_y; }
            prop(-5, (u8)(qy - 8), chair_tile13);              /* chaise (de profil, derrière) */
        }
        if (cer == CER_SEAT)
            for (p = 0; p < npl; ++p)
                if ((u8)(cer_t + p * 40) % 80 >= 30) { at(p); prop(8, (u8)(qy - 7), prop_tile13); }   /* gourde posée */
    }
    if (cer == CER_JOY && cer_t >= 130)
        for (p = 0; p < npl; ++p)
            if ((p & 1) == sc_winner) { at(p); spr1((u8)(qx + 10), (u8)(qy - 6), (u8)(prop_tile13 + 2), 2); }   /* raquette lâchée */
}

/* ---------------------------------------------------------------------- */
/* Bustes « bras caché » pour le joueur vu de dos. Dans les
 * gestes où un bras passe devant le buste (préparations, revers, volée,
 * impact du service), le dessin commun aux deux vues montre le bras : juste
 * de face, mais de dos il barrerait le dos. Pour chaque joueur vu de dos
 * dans un de ces gestes, les 2 tuiles de son buste « bras caché » sont
 * chargées dans une case (2 cases à la fin de la zone partagée, libres
 * pendant l'échange : jeu R complet) ; row1_ovr dit à spr_person (sprp.s)
 * d'utiliser la case pour la rangée du buste. Le chargement passe par le
 * tampon VRAM (swap_put) : tuiles et sprites changent dans la même image.
 * Appelé après le calcul des poses (match_draw) et pendant les ralentis. */
extern const unsigned char xrow1[], xpose_idx[], slot_tile13;
extern u8 pose_now[4], swap_on, swap_nude, row1_ovr[4];
extern u16 swp_dst;

u8 __fastcall__ swap_put(const u8 *src);
/* (3.97) jeux de tuiles par phase (extras.c) : source du jeu (le jeu 1
   habillé est fait des tuiles d'origine, lues en banque 2 : plus de 2e
   exemplaire ici), chargement complet (rendu coupé) ou d'une tuile */
extern u8 swap_nude, pn_buf[17];
extern u16 swp_dst;
#pragma bss-name(push, "WBSS")
static u8 sw_bk;
#pragma bss-name(pop)
static const u8 *swap_src(u8 set)
{
    sw_bk = 0;
    if (set == 1) { if (swap_nude) return swap_nudeC; sw_bk = 2; return chr_data + 0x1000 + ((u16)SWAP_BASE << 4); }
    if (set == 3) return swap_nude ? swap_nudeF : swap_chrF;
    return swap_nude ? swap_nudeR : swap_chrR;
}
u16 __fastcall__ swap_sync13(u16 set_n)   /* jeu | nombre de tuiles << 8 (swap_base, swap_ntile : banque 3) */
{
    const u8 *p = swap_src((u8)set_n);
    chr_copy(sw_bk ? 2 : 13, p, 0x1000 + ((u16)SWAP_BASE << 4), (set_n >> 8) << 4);
    return 0;
}
u16 __fastcall__ swap_one13(u16 set_pos)
{
    const u8 *p = swap_src((u8)set_pos) + ((set_pos >> 8) << 4);
    if (sw_bk) { bank_read(2, pn_buf, p, 16); p = pn_buf; }   /* (swap_put lit aussi la RAM) */
    return swap_put(p);
}
void dive_tick(void);
extern u8 dive_p, dive_t[4];
#pragma bss-name(push, "SAVEDATA")
static u8 slot_have[2];
#pragma bss-name(pop)
void slot_tick(void)
{
    u8 p, k, s, want, t;
    const u8 *d;
    /* (3.75) étapes du plongeon (divet.s, banque 30 : BANK_X2) ; pendant
       l'échange, seulement si quelqu'un plonge (temps de calcul du double) */
    if (ms != MS_RALLY || swap_on != 2 || dive_p < 4 || (dive_t[0] | dive_t[1] | dive_t[2] | dive_t[3]))
        bank_call(30, dive_tick);
    if (swap_on != 2 || swap_nude) {
        slot_have[0] = slot_have[1] = 0xFF;
        row1_ovr[0] = row1_ovr[1] = row1_ovr[2] = row1_ovr[3] = 0;
        return;
    }
    for (p = 0; p < 4; ++p) {
        row1_ovr[p] = 0;
        if (p >= npl || ((p & 1) ^ sc_swap)) continue;         /* vu de face (en haut) */
        k = xpose_idx[pose_now[p] & 63];
        if (k == 0xFF) continue;
        want = (u8)(k * 2 + (char_female[cfg.chr[p]] ? 1 : 0));
        s = (u8)(p >> 1);
        t = (u8)(slot_tile13 + s * 2);
        if (slot_have[s] != want) {
            d = xrow1 + (u16)want * 32;
            swp_dst = 0x1000 + ((u16)t << 4);
            if (!swap_put(d)) continue;                         /* tampon plein : l'image suivante */
            swp_dst += 16;
            if (!swap_put(d + 16)) { slot_have[s] = 0xFF; continue; }
            slot_have[s] = want;
        }
        row1_ovr[p] = t;
    }
}

/* reprise après l'écran du set (match_resume) : assis aux chaises, les
   joueurs repartent sur le court, comme après le bandeau */
void cer_back(void)
{
    u8 p;
    if (cer != CER_SEAT) return;
    cer = CER_BACK; cer_t = 0;
    for (p = 0; p < npl; ++p) stage[p] = 0;
}
