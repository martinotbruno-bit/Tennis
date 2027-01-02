/* Royal Martinot — (3.34) le coup du set : note de chaque point (banque 26). */
#include "game_int.h"
#include "app.h"

extern u8 hl_spd;
/* ---------------------------------------------------------------------- */
/* (3.34) Le coup du set : chaque point gagné sur un coup est noté ; le    */
/* meilleur du set est montré en gros plan HD avant l'écran de fin de set */
/* (cds_tick, highlight.c). Mémoire : zone libre après le tampon vidéo    */
/* ($0380, segment VRAMBUF ; non remise à zéro au démarrage : cds_reset).  */
/* Barème : (4.01) coup entre les jambes gagnant 95, plongeon gagnant 90, smash sauté 85, passing et lob gagnants   */
/* 75, amortie et coup parfait 70, volée et retour gagnants 60, smash 50, */
/* coup gagnant 40, ace 40 à 75 selon la vitesse, long échange 50 + le    */
/* nombre de frappes ; balle de set jouée : + 15. Le premier à la meilleure */
/* note reste.                                                             */
/* ---------------------------------------------------------------------- */
#pragma bss-name(push, "VRAMBUF")
u8 cds_sc, cds_p, cds_k;            /* note, joueur, coup (comme hl_sk) */
char cds_txt[16];                    /* « ACE 198 KM/H », « PASSING GAGNANT »… */
u8 cds_n, cds_brk;                   /* (lettres du titre, highlight.c) */
#pragma bss-name(pop)
extern u8 hl_sok, hl_sp, hl_sk, sc_crit, rally_hits, hit_jump;
void cds_reset(void) { cds_sc = 0; }
static u8 pre(const char *a, const char *b)
{
    while (*b) if (*a++ != *b++) return 0;
    return 1;
}
#pragma static-locals(push, off)
u16 __fastcall__ cds_point_f(u16 w)
{
    static const char *const nm[] = {
        "PLONGEON", "PLONGEON GAGNANT", "SMASH A", "SMASH SAUTÉ", "PASSING", "PASSING GAGNANT",
        "QUEL L", "LOB GAGNANT", "QUELLE", "AMORTIE GAGNANTE", "COUP PARFAIT", "COUP PARFAIT",
        "VOLÉE", "VOLÉE GAGNANTE", "RETOUR", "RETOUR GAGNANT", "QUEL S", "SMASH GAGNANT", "COUP GAGNANT", "COUP GAGNANT" };
    static const u8 sc[] = { 90, 85, 75, 75, 70, 70, 60, 60, 50, 40 };
    const char *a = msg1, *d = 0;
    char b[16];
    u8 s = 0, i;
    u16 k;
    (void)w;
    if (!hl_sok) return 0;
    while (*a == ' ') ++a;
    if (pre(a, "UN A")) {
        k = (u16)hl_spd + 80;
        s = (u8)(40 + (hl_spd > 70 ? (hl_spd - 70) >> 1 : 0));
        if (s > 75) s = 75;
        b[0] = 'A'; b[1] = 'C'; b[2] = 'E'; b[3] = ' ';
        b[4] = (char)('0' + k / 100); b[5] = (char)('0' + k / 10 % 10); b[6] = (char)('0' + k % 10);
        b[7] = ' '; b[8] = 'K'; b[9] = 'M'; b[10] = '/'; b[11] = 'H'; b[12] = 0;
        d = b;
    } else if (pre(a, "QUEL ÉCHANGE")) {
        s = (u8)(50 + rally_hits);
        b[0] = 'E'; b[1] = 'C'; b[2] = 'H'; b[3] = 'A'; b[4] = 'N'; b[5] = 'G'; b[6] = 'E'; b[7] = ' ';
        b[8] = 'D'; b[9] = 'E'; b[10] = ' '; i = 11;   /* « ECHANGE / DE 26 » (8 lettres au plus par ligne de sprites) */
        if (rally_hits >= 10) b[i++] = (char)('0' + rally_hits / 10);
        b[i++] = (char)('0' + rally_hits % 10);
        b[i] = 0;
        d = b;
    } else {
        for (i = 0; i < 10; ++i)   /* (4.03c : « COUP DE GÉNIE » retiré avec le coup entre les jambes) */
            if (pre(a, nm[i * 2])) { s = sc[i]; d = nm[i * 2 + 1]; break; }
    }
    if (!d) return 0;
    if (sc_crit & 3) s += 15;        /* balle de set jouée (gagnée ou sauvée) */
    if (s > cds_sc) {
        cds_sc = s; cds_p = hl_sp; cds_k = hl_sk;
        for (i = 0; i < 15 && d[i]; ++i) cds_txt[i] = d[i];
        cds_txt[i] = 0;
    }
    return 0;
}
#pragma static-locals(pop)
