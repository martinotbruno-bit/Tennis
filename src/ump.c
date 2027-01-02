/* Royal Martinot — (3.37) l'arbitre vivant (banque 7).                    */
/* ---------------------------------------------------------------------- */
/* SILENCE : après un grand point (long échange, coup gagnant sur balle de */
/* set ou de match), le public continue de crier au service ; l'arbitre   */
/* annonce « SILENCE / MERCI » et le service attend l'annonce.   */
/* TEMPS : un joueur humain qui tarde plus de 15 s à servir (bandeau fermé)*/
/* reçoit un avertissement, puis perd un service à chaque nouveau retard.  */
/* Mémoire : segment VRAMBUF (après le coup du set), remis à zéro par      */
/* ump_reset au début du match.                                            */
/* ---------------------------------------------------------------------- */
#include "game_int.h"
#include "app.h"
#include "audio.h"
#include "gfx.h"

#pragma bss-name(push, "VRAMBUF")
u8 ump_loud;          /* 1 : le public crie, annonce à venir ; 2 : annonce faite, le service attend */
u8 ump_t;             /* trames depuis le début de l'attente */
u16 tv_idle;          /* trames d'attente du serveur humain (remis à zéro au lancer) */
u8 tv_warn;           /* bit par équipe : avertissement déjà donné */
/* (3.38) coup de colère */
u8 ang_p, ang_t;      /* joueur en colère, trames de la scène (0 : aucune) */
u8 ang_err[2];        /* fautes directes consécutives de chaque équipe */
u8 ang_v[2];          /* abus de raquette sanctionnés (1 : avertissement donné) */
u8 pen_pend;          /* point de pénalité à jouer : 1 + équipe qui le gagne */
u8 st_warn[2], st_sanc[2];   /* (3.40) statistiques : avertissements (raquette, retard) et sanctions (point de pénalité, service perdu pour retard) par équipe */
u8 inc_off;           /* (3.40) option INCIDENTS : NON (ni colère, ni retard sanctionné, ni interruption pour la pluie) ; gardée dans sw_view (stats.c) */
#pragma bss-name(pop)

extern u8 band_hold;
#pragma zpsym("band_hold")
extern u8 pose_force[4], perf_t, perf_x, perf_y;
extern s16 plx[4], ply[4];
extern u8 cer, sc_crit, rally_hits, ms, sc_server, msg_timer;
void set_msg(const char *a, const char *b, u8 t);
u8 rand8(void);

#define TV_LIMIT 600   /* (3.38) 10 s (NTSC ; 12 s en PAL) */
#pragma static-locals(off)

void ump_reset(void) { ump_loud = 0; ump_t = 0; tv_idle = 0; tv_warn = 0; st_warn[0] = st_warn[1] = st_sanc[0] = st_sanc[1] = 0; ang_t = 0; ang_err[0] = ang_err[1] = 0; ang_v[0] = ang_v[1] = 0; pen_pend = 0; }

/* caractère : 0 calme (jamais), 1 normal, 2 soupe au lait */
static const u8 temper[21] = { 1, 0, 2, 1, 1, 1, 2, 0, 2, 0, 1, 1, 1, 0, 1, 0, 1, 2, 1, 2, 2 };

/* fin d'un point (point_over) : le public va-t-il continuer de crier ? */
/* reason : bits 0-1 raison du point (1 : faute directe), bits 8-11 dernier
   frappeur, bits 12-15 vainqueur. Retour : 1 = scène de colère (pas de ralenti) */
u16 __fastcall__ ump_point_f(u16 a)
{
    u8 reason = (u8)(a & 3), hp = (u8)((a >> 8) & 15), w = (u8)(a >> 12), l = (u8)(w ^ 1), e, tp, ch;
    tv_idle = 0;
    ump_t = 0;
    ang_err[w] = 0;
    if (reason == 1 && (hp & 1) == l && !inc_off) {
        e = ++ang_err[l];
        ch = cfg.chr[hp];
        tp = ch < 21 ? temper[ch] : 1;
        if (tp && (e >= 5 - tp || (sc_crit & 3)) && !(rand8() & (u8)(e >= 6 - tp ? 3 : 7))) {   /* (3.40 : plus rare : une colère par set environ, pas trois à cinq) */
            ang_p = hp; ang_t = 1; ang_err[l] = 0;
            ump_loud = 0;
            return 1;
        }
    }
    ump_loud = 0;
    if (rally_hits >= 12 || ((sc_crit & 3) && reason == 2)) ump_loud = (u8)(rand8() & 1);   /* (hasard tiré seulement sur un grand point) */
    return 0;
}

/* chaque trame logique en MS_SERVE (match) ; sp : serveur, bit 7 humain.
   Retour : 1 = retard sanctionné (service perdu : serve_fault « TEMPS ») */
u16 __fastcall__ ump_serve_f(u16 sp)
{
    u8 free = (u8)(!band_hold && !cer && !msg_timer);
    if (pen_pend && free) return 2;   /* (3.38) point de pénalité : game.c, point_pen */
    if (ump_loud == 1) {
        /* le public crie encore */
        ++ump_t;
        if (!noise_hold && !(ump_t & 15)) sfx_crowd(4);
        if (band_hold || cer) ump_t &= 15;          /* (l'annonce attend le bandeau fermé) */
        else if (ump_t >= 40) {
            set_msg("SILENCE,", "MERCI BIEN", 70);
            sfx_hush();
            ump_loud = 2; ump_t = 0;
        }
        return 0;
    }
    if (ump_loud == 2) {
        if (++ump_t >= 40) ump_loud = 0;   /* (le serveur attend la fin de l'annonce) */
        return 0;
    }
    if (!(sp & 0x80) || !free || inc_off) return 0;
    if (++tv_idle < TV_LIMIT) return 0;
    tv_idle = 0;
    sfx_fault();
    if (!((tv_warn >> sc_server) & 1)) {
        tv_warn |= (u8)(1 << sc_server);
        ++st_warn[sc_server];
        set_msg("AVERTISSEMENT.", "TEMPS ÉCOULÉ", 120);
        return 0;
    }
    ++st_sanc[sc_server];
    return 1;
}
