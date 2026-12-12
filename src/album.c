/* Royal Martinot — (3.38) vitrine des trophées (banque 4).                */
#include "game_int.h"
#include "app.h"
#include "gfx.h"
#include "stats.h"
#include "comp.h"
extern u8 sw_alb[33], pal_page;
#pragma static-locals(off)

/* (3.38) vitrine des trophées : page 5 du palmarès, les 8 derniers titres
   (album sw_alb, stats.c) : coupe, compétition, surface, adversaire battu
   en finale (ou dauphin, compétitions aux points), numéro de la compétition */
void alb_check(void);   /* stats.c (code en banque 30) */
static const char * const alb_surf[6] = { "TERRE", "GAZON", "DUR", "MOQUETTE", "PLAGE", "GLACE" };
static void alb_num(char *b, u8 v)
{
    u8 i = 0;
    b[i++] = '#';
    if (v >= 100) b[i++] = (char)('0' + v / 100);
    if (v >= 10) b[i++] = (char)('0' + (v / 10) % 10);
    b[i++] = (char)('0' + v % 10); b[i] = 0;
}
void album_build(void)
{
    u8 i, n, y, ty, o, *e;
    char b[16];
    bank_call(BANK_X2, alb_check);   /* (stats.c : code en banque 30) */
    n = sw_alb[1];
    o = (u8)(pal_page == 5 ? 8 : 0);   /* (3.40) seconde page : titres 9 et 10 */
    txt_at(3, 5, "VITRINE DES TROPHEES");
    if (n > 8) txt_at(24, 5, o ? "2/2" : "1/2");
    if (!n) { txt_at(3, 9, "PAS ENCORE DE TITRE."); txt_at(3, 11, "GAGNEZ UNE COMPETITION :"); txt_at(3, 12, "SA COUPE VIENDRA ICI."); return; }
    for (i = 0; (u8)(o + i) < n && i < 8; ++i) {
        e = sw_alb + 2 + (o + i) * 3; y = (u8)(7 + i * 2); ty = (u8)(e[0] & 15);
        COMP(comp_cname, ty); txt_off = 0x40; txt_at(5, y, comp_l2); txt_off = 0;   /* (nom de la compétition en police surlignée) */
        txt_at(22, y, alb_surf[(e[0] >> 4) < 6 ? (e[0] >> 4) : 0]);
        if (e[2] != 255) {
            txt_at(5, (u8)(y + 1), (ty == CT_LEAGUE || ty == CT_SEASON || ty >= CT_GRAND) ? "DEVANT" : "FINALE");
            if (e[2] < NCHARS) txt_at(12, (u8)(y + 1), char_name[e[2]]); else { team_label(e[2], 255, b); txt_at(12, (u8)(y + 1), b); }
        }
        alb_num(b, e[1]); txt_at(22, (u8)(y + 1), b);
    }
    alb_num(b, sv.titles); b[0] = ' ';
    txt_at(3, 23, sv.titles > 10 ? "TITRES :     (LES 10 DERNIERS)" : "TITRES :");
    txt_at(11, 23, b);
}

