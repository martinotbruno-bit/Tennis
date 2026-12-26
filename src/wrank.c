/* Royal Martinot — (3.81) rang mondial des adversaires de compétition
   (3.88 : sorti de screens.c, banque 1 pleine ; banque 14). Texte dans comp_l1. */
#include "runtime.h"
#include "app.h"
#include "game.h"
#include "gfx.h"
#include "comp.h"
#pragma static-locals(push, on)
#pragma bss-name(push, "WBSS")   /* (variables locales en RAM de cartouche : la RAM interne est pleine) */
#define line comp_l1
#define MODE_COMP 3
extern u8 last_mode;

/* (3.81) rang mondial d'un adversaire de compétition (c_lv : personnage,
   niveau << 8) : CHAMPION du 1er au 18e, EXPERT du 19e au 60e, NORMAL du
   61e au 150e, FACILE du 151e au 400e ; dans chaque tranche, à sa place
   selon son classement (career.c ch_rank : les meilleurs devant) */
static const u8 wr_rank[21] = { 3, 1, 5, 2, 8, 6, 4, 7, 11, 9, 14, 10, 12, 13, 15, 16, 0, 18, 17, 0, 0 };
static const u16 wr0[4] = { 151, 61, 19, 1 };
static const u8 wrw[4] = { 250, 90, 42, 18 };
static void wr_put(char **p, const char *s) { while (*s) *(*p)++ = *s++; }
/* texte dans line : « 61E MONDIAL » ou (bit 15) « CLASSÉ 61E » */
u16 __fastcall__ world_rank_f(u16 c_lv)
{
    u8 lv = (u8)(c_lv >> 8) & 3, r = wr_rank[(u8)c_lv];
    u16 k;
    char d[4], *p = line;   /* (line : comp_l1) */
    r = (u8)(r ? r - 1 : 9);
    k = (u16)(wr0[lv] + (u16)r * wrw[lv] / 18);
    if (c_lv & 0x8000) wr_put(&p, "CLASSÉ ");
    r = 0;
    c_lv = k;
    do { d[r++] = (char)('0' + c_lv % 10); c_lv /= 10; } while (c_lv);
    while (r) *p++ = d[--r];
    *p++ = 'E';
    if (k == 1) *p++ = 'R';
    if (line[0] != 'C') wr_put(&p, " MONDIAL");
    *p = 0;
    return 0;
}
/* affiche VS (career.c) : t = côté (bit 15 : fiche), texte dans comp_l1 ; 0 hors de l'adversaire
   de l'ordinateur en compétition */
u16 __fastcall__ world_txt_f(u16 t_form)
{
    if (last_mode != MODE_COMP) return 0;
    if (!(u8)t_form) {   /* le joueur, sur la fiche (hors carrière : son classement fictif n'a pas cours ici) */
        if (!(t_form & 0x8000) || cfg.ctrl[0] == CTRL_CPU) return 0;
        { char *p = line; wr_put(&p, "CHALLENGER"); *p = 0; }
    } else if (cfg.ctrl[1] != CTRL_CPU) return 0;
    else world_rank_f(cfg.chr[1] | ((u16)cfg.level[1] << 8) | (t_form & 0x8000));
    for (t_form = 0; line[t_form]; ++t_form) ;
    line[t_form] = ' ';   /* (comme avant : texte posé sur le tampon de career.c, déjà effacé sur 14) */
    return 1;
}

#pragma bss-name(pop)
#pragma static-locals(pop)
