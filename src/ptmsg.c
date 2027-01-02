/* Royal Martinot — (3.64) annonces entre deux points (game.c, banque 0,
   pleine ; ici banque 23, far_call) : balle de match, de set, de break,
   égalité, avantage. */
#include "game_int.h"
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
    else if (sc_points[0] >= 3 && sc_points[0] == sc_points[1]) set_msg("ÉGALITÉ.", "", 60);
    else if (sc_points[0] >= 3 && sc_points[1] >= 3) {
        team_name((u8)(sc_points[0] > sc_points[1] ? 0 : 1), nm);
        set_msg("AVANTAGE", nm, 60);
    }
    return 0;
}

/* (3.65) Public selon la tension, à la fin du point (point_tail_f, ptover.c) :
   - balle tout près d'une ligne (hl_quick, retenue par hl_out) : « ooh ! »,
     rumeur grave qui enfle puis retombe lentement (bruit, enveloppe longue) ;
   - point disputé sur une balle de set ou de match (sc_crit) : clameur
     pleine et prolongée. */
extern u8 hl_quick, sc_crit, crowd_timer;
u16 __fastcall__ crowd_rx_f(u16 a)
{
    (void)a;
    if (snd_mode == 2) return 0;
    if (hl_quick) {
        APU(0x400C) = 0x0E;             /* enveloppe lente (décroissance d'une seconde environ) */
        APU(0x400E) = 0x0C;             /* bruit grave : la rumeur */
        APU(0x400F) = 0x08;
        noise_hold = 50;
        crowd_timer = 80;
    } else if (sc_crit) {
        sfx_crowd(7);
        crowd_timer = 110;
    }
    return 0;
}

/* (3.65) Écran de présentation du match (screens.c) : a = finale (bit 0),
   compétition (bit 1).
   - finale d'une compétition classique, de jour : en nocturne, sous les
     projecteurs ;
   - musique (3.67) : la Sarabande en finale ; sinon la musique des menus
     continue (Marche des Turcs, valse au court Margaux) ; plus de thème par
     lieu. Au Grand Martinot et au Martinworld Tour, rien ne change (leur
     fanfare joue à l'image du tournoi). (3.70) Tournoi choisi sur la page
     CHOIX DU TOURNOI : sa musique, à la présentation de chaque tour. */
extern u8 c_type, pk_cev;
static const u8 cev_surf[8] = { 2, 0, 1, 2, 5, 4, 3, 2 };   /* (surfaces des 8 tournois, pick.c) */
u16 __fastcall__ sea_wx_f(u16 a);
u16 __fastcall__ venue_mus_f(u16 a)
{
    u8 m;
    far_call(9, (void *)sea_wx_f, a);   /* (3.94b) compétition de la saison mondiale (bit 1) : pluie d'avril, canicule d'août (seanews.s) */
    if (a & 1) {
        if (c_type < 5 && cfg.cond == COND_DAY) cfg.cond = COND_NIGHT;
        m = MUS_FINAL;
    } else {
        if ((a & 2) && c_type >= 5) return 0;
        m = cfg.env == ENV_MARGAUX ? MUS_MARGAUX : MUS_TITLE;
        if ((a & 2) && c_type == 0 && pk_cev < 8 && cev_surf[pk_cev] == cfg.surface) m = (u8)(pk_cev == 7 ? MUS_GMRAT : MUS_GM1 + pk_cev);   /* (3.70) tournoi choisi : sa musique à chaque tour */
    }
    if (music_cur != m) music_play(m);
    return 0;
}
