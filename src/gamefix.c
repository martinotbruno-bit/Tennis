/* Royal Martinot — fonctions du moteur de match placées dans la banque fixe
 * (la banque du moteur est pleine) : utilitaires et calcul de trajectoire.
 * Elles ne lisent et n'écrivent que l'état partagé de game_int.h. */
#include "game_int.h"
#include "rules.h"
#include "court.h"
#include "gfx.h"
#include "audio.h"
#include "assets.h"

#pragma static-locals(on)

u8 ump_arm;              /* 1 : faute ou balle dehors, l'arbitre tend le bras */

/* (3.47) option CAMERA FIXE (cam_on, gardée dans sw_view, stats.c) : en
   match contre l'ordinateur (un seul camp humain, cam_fix), l'équipe humaine
   reste en bas ; au changement de côté, sc_swap ne change pas (game.c), la
   « caméra » passe dans l'autre coin : l'arbitre et sa chaise changent de
   côté (ump_side : décor, load_court, extras.c ; arbitre, ump_draw, poses.s ;
   chaises et accessoires, cer.c) */
u8 cam_on, cam_fix;
#pragma bss-name(push, "SAVEDATA")
u8 ump_side, ump_pend;
#pragma bss-name(pop)
extern s16 cer_sx[4], cer_wx[4];
extern u8 pose_force[4], view_x[4], pl_walk[4], pl_moving[4];
/* (cer.c, déplacé ici en 3.47 : banque 13 pleine) séquences : course */
static const u8 run4[4] = { 1, 19, 2, 20 };   /* P_RUN1, P_RUN3, P_RUN2, P_RUN4 */
/* un pas vers (gx, gy) : 2 px par trame au plus sur chaque axe ; 1 si arrivé */
u8 __fastcall__ cer_step(u8 p, s16 gx, s16 gy)
{
    s16 dx = gx - plx[p], dy = gy - ply[p];
    u8 f = 0;
    if (dx > 128) dx = 128; else if (dx < -128) dx = -128;
    if (dy > 128) dy = 128; else if (dy < -128) dy = -128;
    plx[p] += dx; ply[p] += dy;
    if (!dx && !dy) { pl_moving[p] = 0; view_x[p] = 0; return 1; }
    pl_moving[p] = 1;
    /* vu de dos quand il s'éloigne (vers le haut), de face quand il vient
       vers nous (sinon le joueur qui monte au fond marchait à reculons) ;
       en marche latérale, la vue ne change pas */
    if (dy) view_x[p] = (u8)((dy > 0) ^ (((p & 1) ^ sc_swap) != 0));
    ++pl_walk[p];
    if (dx < 0) f = 0x80;   /* (miroir) */
    pose_force[p] = (u8)(run4[(pl_walk[p] >> 3) & 3] | f);
    return 0;
}


extern u8 b_netcord;

/* mulfrac : en assembleur (src/fastmath.s, 3.14) */

/* iabs : en assembleur (src/fastmath.s, 3.12) */

/* rnd_spread, launch : en assembleur (src/fastmath.s, 3.12) */

/* Ligne d'annonce de 14 caractères, texte centré */
void center14(char *dst, const char *s)
{
    u8 i, n = 0, o;
    while (s[n] && n < 14) ++n;
    o = (u8)((14 - n) >> 1);
    for (i = 0; i < 14; ++i) dst[i] = (char)((i >= o && i < o + n) ? s[i - o] : ' ');
}

void set_msg(const char *a, const char *b, u8 t)
{
    center14(msg1, a);
    center14(msg2, b);
    msg_timer = t;
    hud_dirty = 1;
}


/* (win_label : highlight.c, banque 15) */

/* ---------------------------------------------------------------------- */
/* Petits effets du court (banque fixe, appelés à la fin de match_draw) :  */
/* ombres des joueurs, poussière ou éclaboussures au rebond, arbitre de    */
/* chaise animé au stade et repère d'atterrissage en vitesse « lent ».     */
/* Les sprites sont ajoutés après les joueurs : ils passent derrière eux.  */
/* ---------------------------------------------------------------------- */
#include "gfx.h"
#define PXU(v) ((u8)(((u16)(v) << 2) >> 8))      /* pixels, valeur positive */
extern u8 pl_jump[4], tired;
u8 st_perf[2], st_ptry[2], hit_perf, swing_early;
u8 perf_t, perf_x, perf_y;       /* éclat de la frappe parfaite (dessiné par match_fx, banque 3) */


/* Nom d'équipe sur 4 lettres (panneaux de score, annonces) : « ALEX » en
   simple, « MXAL » en double. Abréviations de team_label : MARGAUX donne
   « MX », pour ne pas se confondre avec MAYA (« MA »). */
void team_name(u8 t, char *out)
{
    team_label(cfg.chr[t], cfg.doubles ? cfg.chr[t + 2] : 255, out);   /* (2.98 : 5 lettres, « AL/MA » en double) */
}

/* (3.45) nom de l'équipe en entier : le joueur en simple (8 lettres au
   plus, nom personnalisé compris), « AL/MA » en double (contestation) */
void who_name(u8 t, char *out)
{
    const char *p;
    u8 k;
    if (cfg.doubles) { team_name(t, out); return; }
    p = chr_nm(cfg.chr[t]);
    for (k = 0; k < 8 && p[k] > ' '; ++k) out[k] = p[k];
    out[k] = 0;
}

/* lob : au rebond, il garde son élan lifté vers le fond, mais sa
   remontée est plafonnée (environ 56 px au sommet au lieu de 90 à 110) : il
   retombe dans le court, frappable jusqu'à son second rebond (can_hit :
   62 px après le rebond), au lieu de partir hors de l'écran */
#define LOB_VZ 210
void lob_cap(void)
{
    if (last_shot == SH_LOB && bvz > LOB_VZ) bvz = LOB_VZ;
}

/* le joueur p peut-il frapper la balle ? (déplacé du moteur, banque 0) */
/* can_hit : en assembleur (src/fastmath.s, 3.12) */

/* ---------------------------------------------------------------------- */
/* Frappe parfaite : coup lifté, à plat ou coupé après le rebond, balle à  */
/* côté du corps (ni collée, ni en extension) et, pour un humain, bouton   */
/* relâché juste avant l'arrivée de la balle (3 premières trames du geste) */
/* ---------------------------------------------------------------------- */

/* perfect_hit : banque 13 (shots.c) ; timing_msg, serve_fb : banque 29 (play2.c, 3.02) */

/* Récapitulatif du score (score_line, score_recap) : banque 0 (game.c) (place en banque fixe) */

/* Feux d'artifice (fête de victoire sur le court, levée de coupe). t est un
   compte à rebours (ms_timer sur le court) : chaque fusée siffle en montant
   à t = éclatement + 15, puis éclate (« pop ») à t = 115, 75 ou 35 en 4
   étoiles qui s'écartent pendant 14 trames ; dy décale les gerbes vers le
   bas. Sons déclenchés par la logique (fw_sound), gerbes dessinées avec le
   reste (fw_draw). */
static const u8 fw_pop_t[3] = { 115, 75, 35 };
void fw_sound(u8 t)
{
    u8 k;
    for (k = 0; k < 3; ++k) {
        if (t == (u8)(fw_pop_t[k] + 15)) sfx_fw_launch();
        else if (t == fw_pop_t[k]) sfx_fw_pop();
    }
}

/* Fête de victoire : quand un humain gagne (ou en démonstration), comme pour
   la musique de victoire. Hauteur du bond de joie : t·(16−t)/8, en table.
   (Déplacées depuis la banque du moteur, qui était pleine.) */

/* poses des joueurs : poses_all (banque 3, extras.c) */

