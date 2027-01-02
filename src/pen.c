/* Royal Martinot — (4.00) escalade des sanctions pour abus de raquette
 * (banque 22) : 1er abus, avertissement (angry.s) ; 2e et 3e, un point de
 * pénalité ; 4e, un jeu de pénalité ; 5e, disqualification (match perdu,
 * sc_over 3 : titre « DISQUALIFIÉ POUR ABUS DE RAQUETTE », dqtitle.s). Compte
 * par équipe (ang_v, remis à zéro à chaque match : ump_reset). La sanction
 * est appliquée à la mise en place du service suivant (ump_serve_f, game.c). */
#include "gfx.h"
#include "game.h"
#include "game_int.h"
#include "rules.h"
#include "audio.h"
#pragma static-locals(off)   /* (la RAM est pleine) */

extern u8 ang_v[2], pen_pend, pending_winner;
void set_msg(const char *a, const char *b, u8 t);

/* t : l'équipe fautive ; pen_pend : le vainqueur + 1, bit 2 jeu, bit 3 disqualification */
u16 __fastcall__ pen_set_f(u16 t)
{
    u8 v = ++ang_v[(u8)t], f = (u8)((t ^ 1) + 1);
    const char *a = "PENALITE", *b = "UN POINT";
    if (v == 4) { f |= 4; b = "UN JEU"; }
    else if (v >= 5) { f |= 8; a = "DISQUALIFIÉ."; b = "RAQUETTE JETÉE"; }
    pen_pend = f;
    set_msg(a, b, 90);
    return 0;
}

/* au service suivant : le point (ou le jeu) pour l'adversaire, ou la fin du match */
u16 __fastcall__ pen_apply_f(u16 ff)
{
    u8 f = (u8)ff, w = (u8)((f & 3) - 1), o = sc_points[w ^ 1], b = sc_tiebreak ? 6 : 3;
    b_live = 0; b_vis = 0;
    if (f & 8) { sc_over = 3; sc_winner = w; ms = MS_OVER; ms_timer = 160; sfx_whistle(); music_play(MUS_DEFEAT); return 0; }
    if (f & 4) sc_points[w] = (u8)(o >= b ? o + 1 : b);   /* jeu de pénalité : ce point gagne le jeu (ou le jeu décisif) */
    ms = MS_DEAD; ms_timer = 60;
    end_reason = END_POINT; ump_arm = 0;
    pending_winner = w;
    ++st_points[w];
    return 0;
}
