/* Royal Martinot — (3.71) frappe parfaite, suite de shot_select (banque 15 depuis la 3.75,
 * les banques du moteur et des coups sont pleines) : plus profonde (près de
 * la ligne de fond, sans la passer) et, dirigée, plus près de la ligne de
 * côté. Le lob parfait (déjà plus profond) et le croisé court (son angle
 * propre) ne changent pas. Appelée par do_hit (game.c) après shot_select. */
#include "game_int.h"
extern u8 hit_perf, hit_margin, rally_hits;
/* (3.75) balle lourde : le coup qui suit un coup parfait est moins précis,
   moins rapide et plus court, sauf s'il est lui-même parfait ; l'ordinateur
   la subit moins aux niveaux Expert et Champion. perf_heavy : numéro de la frappe
   qui reçoit la balle lourde (rally_hits vaut 1 au service, 0 : aucune) */
#pragma bss-name(push, "BSS")   /* (3.94) */
u8 perf_heavy;
#pragma bss-name(pop)
void perf_adj(void)
{
    u8 h = (u8)(perf_heavy == rally_hits && !hit_perf);
    perf_heavy = hit_perf ? (u8)(rally_hits + 1) : 0;
    if (h) {
        sh_spread += (cfg.ctrl[sh_p] == CTRL_CPU && cfg.level[sh_p] >= 2) ? 5 : 9;
        sh_speed -= (u8)(sh_speed >> 3);
        if (sh_depth > 40) sh_depth -= 8;
        return;
    }
    if (!hit_perf || last_shot == SH_LOB || last_shot == SH_SHORT) return;
    sh_depth = sh_depth < 74 ? sh_depth + 6 : 80;
    if ((sh_pad & (PAD_LEFT | PAD_RIGHT)) && hit_margin > 7) hit_margin -= 4;
}
