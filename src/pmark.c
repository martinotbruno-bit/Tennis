/* pmark.c (3.47, banque 25 ; 29 depuis la 3.62, 30 depuis la 4.00) : repère de placement (option REPERE) */
#include "app.h"
#include "gfx.h"
#include "game.h"
#include "court.h"
#pragma static-locals(push, off)
/* (3.47) repère de placement (option REPERE, dessiné par match_fx,
   extras.c). a < 0x100 : à la frappe, a = équipe qui reçoit : où se
   placer pour la balle, si un humain la reçoit au fond du court (pas au
   filet, pas sur un lob) : même calcul que le point de frappe prévu de
   l'ordinateur (predict : point de chute + 12 trames ; 16 sur le lift, 9
   sur le coupé, comme spin_adj). */
extern u8 plc_on, pm_x, pm_y, pm_t, bspin, last_shot, npl;
extern s16 land_x, land_y, bvx, bvy, plx[4], ply[4];
extern u8 proj_x, proj_y;
#pragma zpsym("proj_x")
#pragma zpsym("proj_y")
void __fastcall__ proj2(u8 x, u8 y);           /* sprp.s */
u16 __fastcall__ pm_calc(u16 a)
{
    u8 j = (u8)a, n, x;
    s16 d;
    if (last_shot == 2) return 0;                  /* lob */
    if (cfg.ctrl[j] == CTRL_CPU) j += 2;
    if (j >= npl || cfg.ctrl[j] == CTRL_CPU) return 0;
    d = (s16)((ply[j] >> 6) - NET_Y);
    if (d > -46 && d < 46) return 0;               /* au filet */
    n = (u8)(bspin == 1 ? 16 : bspin == 2 ? 9 : 12);
    x = (u8)(land_x + ((bvx * n) >> 6));
    d = land_y + ((bvy * n) >> 6);
    if (d > 228) d = 228;                          /* (dans le court : là où le joueur peut aller) */
    if (d < 20) d = 20;
    /* à 10 px à côté du point de frappe, du côté où se trouve le joueur
       (balle à côté du corps) ; point d'écran calculé ici, une fois par
       frappe (match_fx ne fait que poser le sprite : fluidité du double) */
    x = (u8)((u8)(plx[j] >> 6) < x ? x - 10 : x + 10);
    if (persp) { proj2(x, (u8)d); pm_x = proj_x; pm_y = proj_y; }
    else { pm_x = x; pm_y = (u8)d; }
    pm_t = (u8)(j + 1);
    return 0;
}
#pragma static-locals(pop)
