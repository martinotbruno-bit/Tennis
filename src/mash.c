/* Royal Martinot — (4.00) après l'échange (MS_DEAD), chaque frappe d'un joueur
 * humain passe ici (human_update, game.c ; banque 24) avant dead_act (dq.s) :
 *  - martèlement : 4 appuis (A ou B) du même camp, chacun moins de 20 trames
 *    après le précédent, c'est un abus de raquette : la scène de colère
 *    (angry.s : la raquette fracassée au sol, puis l'avertissement, ensuite
 *    le point de pénalité), comme après des fautes directes (ump.c) ;
 *  - coup de raquette à l'adversaire (dq.s) : seulement un appui neuf, fait
 *    20 trames ou plus après la fin du point (le point mort dure 80 trames,
 *    ms_timer), pas le relâché d'un coup armé avant ; sinon le geste
 *    ne fait que renvoyer la balle (dead_hit) : la fin d'un échange de volées
 *    au filet n'est plus prise pour une agression. */
#include "gfx.h"
#include "game.h"
#include "game_int.h"
#include "rules.h"

extern u8 pad1_new, pad2_new, ang_t, ang_p, ang_w, ch_st, band_vis;
u16 __fastcall__ dead_act(u16 p);   /* dq.s, banque 27 */
u16 __fastcall__ dead_hit(u16 p);   /* extra2.c, banque 30 */

u8 mash_n, mash_f0;                 /* appuis rapprochés (bit 7 : le camp), trame du dernier (2 octets : la RAM est pleine) */

#define MASH_N     4
#define MASH_GAP   20
#define DQ_GRACE   60               /* ms_timer : agression possible à partir de 80 - 20 */

#pragma static-locals(push, off)   /* (la RAM est pleine) */
u16 __fastcall__ dead_f(u16 p)
{
    u8 k = (u8)p, t = (u8)(p & 1), nw;
    nw = (u8)((cfg.ctrl[k] == CTRL_PAD1 ? pad1_new : pad2_new) & (PAD_A | PAD_B));   /* appui neuf à cette trame */
    if (cfg.mode == GM_MATCH && !cfg.demo && !band_vis && nw) {   /* (bandeau du score à l'écran : A le ferme, ce n'est pas un martèlement ; avant qu'il monte, 48 trames après le point, les appuis comptent : sans les ralentis, band_hold est posé dès la fin du point) */
        if ((u8)(frame_cnt - mash_f0) > MASH_GAP || (u8)(mash_n >> 7) != t) mash_n = (u8)(t << 7);
        mash_f0 = frame_cnt;
        if ((u8)(++mash_n & 0x7F) >= MASH_N && !(ang_t | ang_w | ch_st | sc_over)) {
            mash_n = 0;
            ang_p = k; ang_t = 1; ms_timer = 140; rp_pending = 0;   /* (comme ump_point_f / point_tail_f : la scène plutôt que le ralenti) */
            return 0;
        }
    }
    if (!(p >> 8)) return 0;                                   /* (pas de geste en cours : seulement le compte des appuis) */
    /* coup de raquette à l'adversaire : seulement un appui fait après le
       délai ; le relâché d'un coup armé avant (pendant l'échange ou juste
       après) ne fait que renvoyer la balle */
    if (ang_t || ms_timer > DQ_GRACE || !nw) return far_call(30, (void *)dead_hit, k);
    return far_call(27, (void *)dead_act, k);
}
#pragma static-locals(pop)
