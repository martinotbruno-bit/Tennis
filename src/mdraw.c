/* Royal Martinot : dessin du match (sprites des joueurs, de la balle, des
   effets), appelé à chaque trame par la boucle principale. En banque 22
   (la banque 0, celle du moteur, était pleine). */
#include "game_int.h"
void decor_draw(void);   /* extra2.c */
#include "app.h"
#include "rules.h"
#include "court.h"
#include "gfx.h"
#include "game.h"

#define side_of(t) ((u8)(((t) & 1) ^ sc_swap))   /* 0 = bas, 1 = haut */
extern u8 hit_now, hl_mode, cer, pose_force[4], pose_now[4], pl_jump[4];
extern u8 band_hold, ola_on;
#pragma zpsym("band_hold")
extern u8 pose_cache[4], flip_cache[4];
void poses_all(void); void slot_tick(void); void cer_front(void); void cer_draw(void);
void match_fx(void); void dq_blood(void); void band_draw(void); void ump_bubble(void); extern u8 ub_st;

/* fête de victoire : quand un humain gagne (ou en démonstration), comme
   pour la musique de victoire (copie de celle de game.c) */
static u8 win_party(void)
{
    return (u8)(ms == MS_OVER && sc_over < 2 && !(cfg.ctrl[sc_winner] == CTRL_CPU && cfg.ctrl[sc_winner ^ 1] != CTRL_CPU));
}

void shake_keep(void); void shake_full(void);   /* (3.71) tremblement de l'écran (shake.c, banque 27) */
extern u8 shk_t, shk_cur;   /* (appel seulement pendant un tremblement : fluidité du double) */

extern u8 dr_ord[4], dr_xs[4], dr_ys[4];
void draw_order(void);   /* fastmove.s */
void __fastcall__ draw_players(u8 party);
void draw_head(void);   /* mdrawa.s (banque 22) */
extern u8 spn; void dign_tick(void);
void match_draw(void)
{
    u8 party;
#define ord dr_ord
#define ys dr_ys
#define xs dr_xs
    /* trame de frappe (calcul de trajectoire coûteux) : on garde les sprites
       de la trame précédente, ce qui évite tout ralentissement ; pendant un
       ralenti, c'est rp_play qui dessine */
    if ((hit_now && npl == 4) || ms == MS_REPLAY || hl_mode) { if (shk_t | shk_cur) bank_call(27, shake_keep); return; }   /* (3.14 : en simple, la trame de frappe est dessinée : l'impact se voit au contact) */   /* (portrait du vainqueur : la banque 15 dessine) */
    party = win_party();
    /* tri par profondeur : le joueur le plus bas à l'écran passe devant ;
       positions à l'écran en octets (draw_order, assembleur) */
    draw_order();
    /* au moins 3 joueurs sur une même bande de 24 px (double) : plus de 8
       sprites par ligne possibles ; on fait tourner l'ordre des sprites pour
       qu'aucun ne disparaisse (rotation seulement quand c'est nécessaire) */
    draw_head();   /* rotation des sprites, spr_begin, balle et ombre (mdrawa.s) */
    bank_call(BANK_EXTRAS, poses_all);     /* poses et miroirs, balle du dribble, glissades */
    bank_call(BANK_SWAP, slot_tick);            /* bustes « bras caché » (joueur vu de dos) */
    if (cer) bank_call(BANK_SWAP, cer_front);   /* serviette, gourde (devant les joueurs) */
    if (sc_over == 2) bank_call(13, dq_blood);   /* (3.98) disqualification : du sang au visage de la victime allongée, devant elle, et sa raquette par terre (dq.s) */
    draw_players(party);   /* joueurs : boucle en assembleur (mdrawa.s) */
    /* (3.11) message en haut de l'écran (fin du point, du match) : les
       sprites des joueurs du fond entièrement dans ses rangées passent
       derrière le fond ; les lettres restent lisibles, le joueur se voit
       entre elles (fond des rangées du message : couleur transparente) */
    /* (3.97) systématique : dans draw_players (mdrawa.s, rapide) */
    if (cer) bank_call(BANK_SWAP, cer_draw);    /* pièce, chaises, raquette lâchée */
    bank_call(BANK_EXTRAS, match_fx);   /* ombres, poussière, arbitre, repère */
    if (ms == MS_DEAD || ub_st) bank_call(BANK_CHAL, ump_bubble);   /* (3.62) bulle de l'arbitre, sursaut du public (ubub.c ; pas de saut de banque à chaque image : fluidité du double) */
    if (party) { win_fx(); far_call(BANK_TRAIN, (void *)fw_draw, ms_timer); }
    if (cfg.cond == COND_RAIN) bank_call(23, rain_draw);
    else if (!(ola_on && (cfg.env == ENV_STADIUM || cfg.env == ENV_HALL)) && (ms == MS_DEAD || ms == MS_OVER || cer || band_hold)) bank_call(BANK_X2, decor_draw);   /* feuilles, écureuil, cœurs, flashs, papillons, oiseaux (château, club) : fin du point, bandeau du score, pauses (extra2.c) */
    spr_end();
    if (shk_t | shk_cur) bank_call(27, shake_full);
    bank_call(BANK_HL, band_draw);      /* bandeau du score entre les points (highlight.c) */
    if (spn & 0x40) bank_call(25, dign_tick);   /* (4.03) bulle de la cuillère refusée (dign.s) */
}
#undef ord
#undef ys
#undef xs
