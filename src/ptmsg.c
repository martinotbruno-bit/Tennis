/* Royal Martinot — (3.64) annonces entre deux points (game.c, banque 0,
   pleine ; ici banque 23, far_call) : balle de match, de set, de break,
   égalité, avantage. */
#include "app.h"
#include "rules.h"
#include "audio.h"

#pragma static-locals(off)   /* (la RAM de travail est pleine : variables locales sur la pile) */

void set_msg(const char *a, const char *b, u8 t);   /* banque fixe */
void team_name(u8 t, char *out);

u16 __fastcall__ pt_msg_f(u16 unused)
{
    char nm[6];                                        /* (set_msg recopie le texte) */
    u8 r = (u8)(sc_server ^ 1);
    (void)unused;
    if (rules_is_match_point(0) || rules_is_match_point(1)) set_msg("BALLE DE MATCH", "", 70);
    else if (rules_is_set_point(0) || rules_is_set_point(1)) set_msg("BALLE DE SET", "", 70);
    else if (sc_tiebreak) ;
    else if (sc_points[r] >= 3 && sc_points[r] > sc_points[sc_server]) { set_msg("BALLE DE BREAK", "", 70); sfx_crowd(4); }   /* le relanceur à un point du jeu */
    else if (sc_points[0] >= 3 && sc_points[0] == sc_points[1]) set_msg("EGALITE", "", 60);
    else if (sc_points[0] >= 3 && sc_points[1] >= 3) {
        team_name((u8)(sc_points[0] > sc_points[1] ? 0 : 1), nm);
        set_msg("AVANTAGE", nm, 60);
    }
    return 0;
}
