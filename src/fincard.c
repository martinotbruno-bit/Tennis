/* Royal Martinot — (3.95) fin de match : « JEU SET ET MATCH » en grandes
 * lettres dorées, sous le titre le nom du vainqueur, au milieu d'un écran
 * noir, avant le tableau des résultats ; un « boum » et l'ovation du public
 * (la fanfare de la victoire continue). START ou A passe. Banque 11.
 *
 * Les lettres doublées (deco_title, menuart.c, banque 8) se posent aux
 * rangées 2-3, filet en 4 : le défilement vertical (scroll_y 160, la
 * rangée 0 en rangée 10 de l'écran) les amène au milieu de l'image. Appelé
 * par results_screen (screens.c) juste après screen_begin : le tableau est
 * ensuite dessiné par-dessus (rangées 0 à 6 effacées ici). */
#include "game_int.h"
#include "app.h"
#include "gfx.h"
#include "audio.h"
#include "runtime.h"

extern char deco_str[24];
extern u8 deco_kind, deco_row;
void deco_title(void); void deco_frame(void);

static const char t_jsm[] = "JEU SET ET MATCH";
extern char comp_l1[];
extern u8 cer_skip;            /* (cer.c) : le banc d'essai passe les séquences, celle-ci aussi */
#define fc_i (*(u8 *)comp_l1)          /* (compteur : tampon de texte libre ici ; la RAM interne est pleine) */
#define fc_n (*(const char **)(comp_l1 + 2))
static void fc_name(u8 y)
{
    for (fc_i = 0; fc_n[fc_i]; ++fc_i) ;
    txt_at((u8)((33 - fc_i) >> 1), y, fc_n);   /* (3.98 : centré ; avant, toujours en colonne 13 : 8 px à gauche pour 4 lettres) */
}
u16 __fastcall__ fin_card_f(u16 w)
{
    if (cer_skip) return 0;
    for (fc_i = 0; (deco_str[fc_i] = t_jsm[fc_i]) != 0; ++fc_i) ;
    deco_kind = deco_row = 0;
    bank_call(BANK_PODIUM, deco_title);
    bank_call(BANK_PODIUM, deco_frame);           /* (attributs : rangées 0-5 dorées) */
    txt_off = 0x40;
    fc_n = chr_nm(cfg.chr[(u8)w]); fc_name(6);
    if (cfg.doubles) { fc_n = chr_nm(cfg.chr[(u8)w + 2]); fc_name(7); }
    txt_off = 0;
    scroll_y = 160; fade_lvl = 0;                /* (apparition d'un coup, avec le « boum ») */
    ppu_on();
    sfx_canon(); sfx_crowd(7);
    for (fc_i = 150; fc_i; --fc_i) {
        wait_frame(); pad_poll();
        if ((pad1_new | pad2_new) & (PAD_A | PAD_START)) break;
    }
    ppu_off();
    scroll_y = 0;
    vram_adr(0x2000); vram_fill(0, 10 * 32);   /* (3.96 : rangées 0 à 9, avec le commentaire de fquote.s) */
    return 0;
}

