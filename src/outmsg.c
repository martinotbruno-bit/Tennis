/* Royal Martinot — (3.25) balle dehors : longue ou large, et de combien (banque 2). */
#include "gfx.h"
#include "game.h"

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

/* (3.27) bandeau du changement de côté, page 8 (après les 6 statistiques) :
   graphique de la vitesse moyenne des premières balles. Une ligne par
   équipe : nom, barre (tuile $FD, une case par 8 km/h au-delà de
   120, de 1 à 12), « 182 KM/H ». t : équipe (ligne). */
extern char bb[28];
extern u16 st_vsum[2];
#pragma zpsym("st_vsum")
extern u8 st_first_tot[2];
void team_label(u8 a, u8 b, char *out);   /* banque fixe */
#pragma static-locals(push, off)
u16 __fastcall__ band_graph_f(u16 t)
{
    char b[6];
    u8 k = (u8)t, i, n;
    u16 v;
    for (i = 0; i < 28; ++i) bb[i] = ' ';
    team_label(cfg.chr[k], cfg.doubles ? cfg.chr[k + 2] : 255, b);
    for (n = 0; b[n] && n < 5; ++n) bb[n] = b[n];
    if (!st_first_tot[k]) { bb[19] = bb[20] = bb[21] = '-'; return 0; }
    v = (u16)(st_vsum[k] / st_first_tot[k] + 80);
    n = (u8)(v > 128 ? (v - 120) >> 3 : 1);
    if (n > 12) n = 12;
    for (i = 0; i < n; ++i) bb[6 + i] = (char)0xFD;   /* (barre : tuile $FD, highlight.c band_init) */
    bb[19] = (char)('0' + v / 100); bb[20] = (char)('0' + v / 10 % 10); bb[21] = (char)('0' + v % 10);
    bb[23] = 'K'; bb[24] = 'M'; bb[25] = '/'; bb[26] = 'H';
    return 0;
}
#pragma static-locals(pop)

/* (3.29) répliques du mode naturiste (venues d'extras.c, banque 3 pleine) :
   seconde ligne de l'annonce, appelée par hud_update via far_call */
extern char msg2[16];
void center14(char *dst, const char *s);   /* banque fixe */
static u8 starts(const char *a, const char *b)
{
    while (*a == ' ') ++a;          /* annonces centrées */
    while (*b) if (*a++ != *b++) return 0;
    return 1;
}
/* (3.29) en table : début de l'annonce, puis la réplique (la première qui
   convient ; « JEU, SET » avant « JEU ! » n'y figure pas : « JEU ! » ne
   commence pas par « JEU, SET ») */
static const char * const nq_tab[] = {
    "JEU !", "TENUE : AUCUNE", "FAUTE", "PAS DE POCHE !", "ACE", "ACE AU NATUREL",
    "COUP GAGNANT", "BRONZAGE TOTAL", "SMASH", "PLEIN SOLEIL !", "AMORTIE", "EN DOUCEUR...",
    "LOB", "VERS LE SOLEIL", "PASSING", "RIEN A CACHER", "VOLEE", "AIR FRAIS !",
    "EGALITE", "NU A NU", "FILET", "ATTENTION...", "DEHORS", "COMME NOUS",
    "QUEL ECHANGE", "TOUT EN NUDITE", "JEU, SET", "ET SERVIETTE !", "BALLE DE MATCH", "SANS FILET",
    "LET", "CHATOUILLE", "CHANGEMENT", "ET DE CREME !"
};
u16 __fastcall__ nude_quip_f(u16 u)
{
    u8 i, empty = 1;
    (void)u;
    for (i = 0; i < 14; ++i) if (msg2[i] != ' ') empty = 0;
    if (!empty && !starts(msg1, "JEU, SET") && !starts(msg1, "CHANGEMENT")) return 0;
    for (i = 0; i < sizeof nq_tab / sizeof nq_tab[0]; i += 2)
        if (starts(msg1, nq_tab[i])) { center14(msg2, nq_tab[i + 1]); break; }
    return 0;
}
