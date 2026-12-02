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

#pragma bss-name(push, "VRAMBUF")
u8 ump_loud;          /* 1 : le public crie, annonce à venir ; 2 : annonce faite, le service attend */
u8 ump_t;             /* trames depuis le début de l'attente */
u16 tv_idle;          /* trames d'attente du serveur humain (remis à zéro au lancer) */
u8 tv_warn;           /* bit par équipe : avertissement déjà donné */
#pragma bss-name(pop)

extern u8 band_hold;
#pragma zpsym("band_hold")
extern u8 cer, sc_crit, rally_hits, ms, sc_server, msg_timer;
void set_msg(const char *a, const char *b, u8 t);
u8 rand8(void);

#define TV_LIMIT 900   /* 15 s (NTSC ; 18 s en PAL) */
#pragma static-locals(off)

void ump_reset(void) { ump_loud = 0; ump_t = 0; tv_idle = 0; tv_warn = 0; }

/* fin d'un point (point_over) : le public va-t-il continuer de crier ? */
u16 __fastcall__ ump_point_f(u16 reason)
{
    tv_idle = 0;
    ump_t = 0;
    ump_loud = (u8)((rally_hits >= 12 || ((sc_crit & 3) && reason == 2)) && (rand8() & 1));
    return 0;
}

/* chaque trame logique en MS_SERVE (match) ; sp : serveur, bit 7 humain.
   Retour : 1 = retard sanctionné (service perdu : serve_fault « TEMPS ») */
u16 __fastcall__ ump_serve_f(u16 sp)
{
    u8 free = (u8)(!band_hold && !cer && !msg_timer);
    if (ump_loud == 1) {
        /* le public crie encore */
        ++ump_t;
        if (!noise_hold && !(ump_t & 15)) sfx_crowd(4);
        if (band_hold || cer) ump_t &= 15;          /* (l'annonce attend le bandeau fermé) */
        else if (ump_t >= 40) {
            set_msg("SILENCE", "MERCI", 70);
            sfx_hush();
            ump_loud = 2; ump_t = 0;
        }
        return 0;
    }
    if (ump_loud == 2) {
        if (++ump_t >= 40) ump_loud = 0;   /* (le serveur attend la fin de l'annonce) */
        return 0;
    }
    if (!(sp & 0x80) || !free) return 0;
    if (++tv_idle < TV_LIMIT) return 0;
    tv_idle = 0;
    sfx_fault();
    if (!((tv_warn >> sc_server) & 1)) {
        tv_warn |= (u8)(1 << sc_server);
        set_msg("AVERTISSEMENT", "TEMPS DEPASSE", 120);
        return 0;
    }
    return 1;
}
