/* Royal Martinot — (3.71) frappe parfaite, suite de shot_select (banque 27,
 * les banques du moteur et des coups sont pleines) : plus profonde (près de
 * la ligne de fond, sans la passer) et, dirigée, plus près de la ligne de
 * côté. Le lob parfait (déjà plus profond) et le croisé court (son angle
 * propre) ne changent pas. Appelée par do_hit (game.c) après shot_select. */
#include "game_int.h"
extern u8 hit_perf, hit_margin;
void perf_adj(void)
{
    if (!hit_perf || last_shot == SH_LOB || last_shot == SH_SHORT) return;
    sh_depth = sh_depth < 74 ? sh_depth + 6 : 80;
    if ((sh_pad & (PAD_LEFT | PAD_RIGHT)) && hit_margin > 7) hit_margin -= 4;
}
