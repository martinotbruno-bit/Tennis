/* Royal Martinot — (3.25) balle dehors : longue ou large, et de combien (banque 2). */
#include "gfx.h"

/* (3.25) balle dehors pendant l'échange : « BALLE LONGUE » (ligne de fond,
   ligne de service) ou « BALLE LARGE » (ligne de côté), puis la distance
   au bord de la ligne (« DE 23 CM », « DE 4 MM » ; au-delà de 99 cm, rien),
   comme à la télévision. Appelé par point_over après bdist_fin_f (banque 2 : banques 29 et 6 pleines) ; seulement
   si le message affiché est « DEHORS » (pas un service faux : « FAUTE »). */
extern char msg1[16];
extern u8 hl_bok;
extern u16 hl_bd;
void set_msg(const char *a, const char *b, u8 t);   /* banque fixe */
#pragma static-locals(push, off)        /* (la RAM est pleine) */
u16 __fastcall__ out_msg_f(u16 u)
{
    char s[12];
    u8 n = 0;
    u16 v = hl_bd & 0x3FF;
    (void)u;
    if (!hl_bok || (hl_bd >> 14) != 1 || msg1[4] != 'D' || msg1[6] != 'H') return 0;
    if ((hl_bd & 0x400) || v <= 99) {
        s[0] = 'D'; s[1] = 'E'; s[2] = ' '; n = 3;
        if (v >= 10) s[n++] = (char)('0' + v / 10);
        s[n++] = (char)('0' + v % 10);
        s[n++] = ' '; s[n++] = (hl_bd & 0x400) ? 'M' : 'C'; s[n++] = 'M';
    }
    s[n] = 0;
    set_msg((hl_bd & 0x800) ? "BALLE LONGUE" : "BALLE LARGE", s, 50);
    return 0;
}
#pragma static-locals(pop)
