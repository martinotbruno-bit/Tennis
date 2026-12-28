/* Royal Martinot — (3.43) fin d'un point (suite de point_over, game.c),
 * en banque 28 pour libérer la banque du moteur : l'arbitre (public bruyant,
 * colère), statistiques, annonces (« ACE ! », « COUP GAGNANT ! », « QUEL
 * ECHANGE ! »), bip du point, ralenti, coup du set, zoom sur une balle
 * limite, contestation. Appelée une fois par point ; a = vainqueur |
 * raison << 8 (0 normal, 1 faute adverse, 2 coup gagnant). */
#include "game_int.h"
#include "app.h"
#include "gfx.h"
#include "audio.h"
#include "rules.h"
#pragma static-locals(off)   /* (RAM pleine : variables locales sur la pile) */

extern u8 st_points[2], st_aces[2], st_winners[2], st_errors[2];
extern u8 crowd_timer, rp_pending, rally_hits, hitter_p, ms_timer;
extern u8 hl_w, sc_crit, hl_quick, p1_hold, st_forced[2], hit_hard[2], st_run, st_brun, wk_err[4];
extern const char *hl_ptxt;
void hl_ace_msg(void);
void win_msg(void);
void hl_out(void);
void hl_select(void);
void set_msg(const char *a, const char *b, u8 t);
u16 __fastcall__ mk_set_f(u16 a);
u16 __fastcall__ crowd_rx_f(u16 a);
u16 __fastcall__ cds_point_f(u16 w);
u16 __fastcall__ ump_point_f(u16 r);
u16 __fastcall__ chal_open_f(u16 t);
u16 __fastcall__ chal_win_f(u16 t);    /* (3.47b) chalj.c, banque 23 */
extern u8 ch_bad, ch_st, ang_w, ang_t;
#define HL_SELECT(w, t) { hl_w = (w); hl_ptxt = (t); bank_call(BANK_HL, hl_select); }

/* coup gagnant (2.84) : un seul bip bref (le carillon montant, répété à
   chaque point, était entêtant) ; (3.24) aigu, le bip grave étant celui de
   la balle dehors (inversés à la demande) */
static void sfx_point(void)
{
    p1_hold = 12;
    APU(0x4000) = 0x9C;                 /* 50 %, volume fixe 12 */
    APU(0x4001) = 0x08;
    APU(0x4002) = 0x5C;                 /* période $05C : environ 1,2 kHz */
    APU(0x4003) = 0x00;                 /* (même durée que le bip du juge de ligne) */
}

u16 __fastcall__ point_tail_f(u16 a)
{
    u8 winner = (u8)a, reason = (u8)(a >> 8), ang, h;
    if (winner) st_run = 0; else if (++st_run > st_brun) st_brun = st_run;   /* (3.47) série de points de l'équipe 1 (record du palmarès) */
    ang = (u8)far_call(BANK_UMP, (void *)ump_point_f, (u16)((cfg.ctrl[hitter_p] == CTRL_CPU ? reason : reason & 2) | (hitter_p << 8) | (winner << 12)));   /* (4.00) faute directe d'un humain : pas de colère automatique (il s'emporte en martelant les boutons, mash.c) */   /* (3.37) public encore bruyant au service ? (3.38) coup de colère après une faute directe */
    if (reason == 2) {
        ++st_winners[winner];
        if (rally_hits == 1) { ++st_aces[winner]; bank_call(BANK_X2, hl_ace_msg); HL_SELECT(winner, msg1); }   /* « ACE ! » et la vitesse du service */
        else { bank_call(BANK_TRAIN, win_msg); HL_SELECT(winner, msg1); }   /* « COUP GAGNANT ! », « LOB GAGNANT ! »… (3.73 : plus de second tremblement au coup parfait gagnant, seulement à la frappe) */
        sfx_point();    /* bip bref et aigu (3.24 ; 2.84 : le carillon, à chaque point, était entêtant) */
        sfx_crowd(7);
        crowd_timer = 64;
        /* ralenti : aces, beaux échanges, et coups parfaits gagnants même en retour */
        rp_pending = 1;   /* (aussi le retour de service gagnant, oublié jusqu'ici : 2 frappes) */
    } else if (reason == 1) {
        ++st_errors[winner ^ 1];
        if (rally_hits >= 2) {
            h = hit_hard[winner ^ 1];
            if (h & 1) ++st_forced[winner ^ 1];
            /* (3.47) point faible : aile de la frappe fautive d'un humain */
            if (cfg.ctrl[hitter_p] != CTRL_CPU && (h = (u8)(((winner ^ 1) << 1) | (h >> 1)), wk_err[h] < 250)) ++wk_err[h];
        }   /* (3.47) faute provoquée (pas une faute de service : rally_hits 1) */
        sfx_crowd(2);
    }
    if (rally_hits >= 12) { set_msg("QUEL ÉCHANGE !", "", 70); sfx_crowd(7); crowd_timer = 64; rp_pending = 1; HL_SELECT(winner, msg1); }
    if (!cfg.demo) far_call(BANK_CDS, (void *)cds_point_f, winner);   /* (3.34) le coup du set : note du point (cds.c) */
    hl_quick = 0;                   /* (repère du point précédent oublié) */
    bank_call(BANK_PICK, hl_out);     /* balle limite (dehors de peu, bonne sur la ligne) : zoom rapide (highlight.c) */
    far_call(23, (void *)crowd_rx_f, 0);   /* (3.65) « ooh » sur une balle limite, clameur sur un point décisif (ptmsg.c) */
    far_call(20, (void *)mk_set_f, 0);   /* (3.05) marque au sol d'une balle près d'une ligne (mkset.c, banque 20 : 3.69) */
    /* ralenti SIMPLE : seulement les balles proches de la ligne,
       dedans ou dehors (hl_out les a retenues) */
    if (cfg.replays == 2 && !hl_quick) rp_pending = 0;
    /* balle de match gagnée : pas de ralenti, la fête tout de suite */
    if (!cfg.replays || cfg.demo || ((sc_crit & 4) && ((sc_crit >> winner) & 1))) rp_pending = 0;
    if (ang) { rp_pending = 0; ms_timer = 140; }   /* (3.38) la colère plutôt que le ralenti ; (3.39) point mort allongé : la scène entière, puis l'annonce */
    if (rp_pending) ms_timer = 110;
    if (reason == 1) {
        if (ch_bad) far_call(BANK_CHALJ, (void *)chal_win_f, winner ^ 1);   /* (3.47b) coup gagnant évident ? (chalj.c) */
        far_call(BANK_CHAL, (void *)chal_open_f, winner ^ 1);
        if (ang && ch_st) { ang_t = 0; ang_w = 1; }   /* (3.77b) colère retenue : après la vidéo, si l'appel reste (chal.c) */
    }   /* (3.41) DEHORS serré : contestation à la vidéo (chal.c) */
    return 0;
}

/* (3.49b) trace au sol pendant le ralenti (rp_play, extras.c) : à chaque
   rebond rejoué (hauteur qui arrive à 0), la marque de la balle reste au
   point d'impact jusqu'au rebond suivant ou la fin du ralenti ; même dessin
   que la marque des balles près des lignes (match_fx). e : trame rejouée
   (rp_buf : x, y, hauteur, visible) ; 0 au début du ralenti */
#pragma bss-name(push, "VRAMBUF")
static u8 rp_mx, rp_my, rp_mz;
#pragma bss-name(pop)
extern u8 proj_x, proj_y;
#pragma zpsym("proj_x")
#pragma zpsym("proj_y")
void __fastcall__ proj2(u8 x, u8 y);
#pragma static-locals(push, off)
#define RP_LEN 154   /* (3.95 : 160 -> 156 : place des variables de hawk.c, sorties de SAVEWK pour les défis 17-24, et de succes.s ; 3.96 : 154, celles de hawkbg.s, pour le meilleur résultat par personnage) */
extern u8 rp_buf[RP_LEN][16];
extern u8 rp_left, hl_bok, hl_sbi, hl_sbx, hl_sby;
extern u16 rp_seq, hl_sbf;
extern u8 rp_done;
/* (3.49b) trace au sol du ralenti : seulement celle du coup gagnant (le
   premier rebond de la dernière balle : hl_sbi, hl_sbx, hl_sby, choisis
   par hl_select), à partir de la trame de ce rebond, ou dès le début si le
   rebond précède les trames rejouées. Aucune trace si la dernière balle
   n'a pas rebondi. rp_mz : 1 = rebond encore à venir dans le ralenti. */
u16 __fastcall__ rp_mark_f(u16 a)
{
    u8 x, y;
    if (!a) {
        rp_mx = rp_mz = 0;
        if (hl_bok) {
            if ((u16)(rp_seq - hl_sbf) <= rp_left) rp_mz = 1;
            else { rp_mx = hl_sbx; rp_my = hl_sby; }
        }
        return 0;
    }
    if (rp_mz && (const u8 *)a == rp_buf[hl_sbi]) { rp_mz = 0; rp_mx = hl_sbx; rp_my = hl_sby; }
    if (rp_mx && !rp_done) {   /* (ralenti arrêté par le zoom ou une touche : la dernière image, tenue pendant le retour au court, sans la trace) */
        x = rp_mx; y = rp_my;
        if (persp) { proj2(x, y); x = proj_x; y = proj_y; }
        spr1((u8)(x - 3), (u8)(y - 3), 0xFC, 2);   /* (trace au sol, tuile 0xFC de gen_assets.py, MARK_TILE : point crème de 2 x 2 px, environ 28 cm, centré au point de rebond ; palette 2) */
    }
    return 0;
}
#pragma static-locals(pop)
