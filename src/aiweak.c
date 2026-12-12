/* aiweak.c (3.47, banque 27 ; 3.64 : banque 22) : l'ordinateur vise le point faible du joueur */
#include "app.h"
#include "gfx.h"
#include "game.h"
#include "court.h"
#pragma static-locals(push, off)
/* (3.47) point faible : en simple, contre un humain qui a fait au moins
   3 fautes d'échange et 2 fois plus d'un côté (coup droit ou revers), il
   joue sur cette aile (balle à gauche du joueur : revers), quand
   l'adversaire est à moins de 30 px du centre : 3 fois sur 8 en Normal,
   5 sur 8 en Expert et Champion. a = équipe adverse | niveau << 8 ;
   rend la direction (PAD_LEFT / PAD_RIGHT) ou 0 */
extern u8 wk_err[4];
extern s16 plx[4];
u16 __fastcall__ weak_pad(u16 a)
{
    u8 o = (u8)a, f = wk_err[o << 1], b = wk_err[(o << 1) | 1];
    s16 d = (s16)((plx[o] >> 6) - CENTER_X);
    if (d < 0) d = -d;
    if (d >= 30 || (u8)(f + b) < 3 || rand8() >= (u8)((a >> 8) >= 2 ? 160 : 96)) return 0;
    if (b >= (u8)(f << 1)) return PAD_LEFT;
    if (f >= (u8)(b << 1)) return PAD_RIGHT;
    return 0;
}

#pragma static-locals(pop)
