/* Royal Martinot — palmarès (banque 19 ; 3.93 : déplacé de la banque 8,
 * menuart.c, pleine). Appelé par screens.c (bank_call), rendu coupé. */
#include "app.h"
#include "gfx.h"
#include "game.h"
#include "comp.h"
#include "stats.h"
#include "audio.h"

#pragma static-locals(off)

extern u8 sw_rec[12];   /* (3.47) stats.c */
extern u8 pal_page;
extern char deco_str[24];
void hl_rec_row(void);
void car_pal_text(void);
void sea_page(void);
#define pb (deco_str + 16)  /* (chiffres : fin du tampon du titre, libre ici) */
static const char * const ex_name[NEX] = {
    "FRAPPES/CIBLES", "DÉPLACEMENTS", "RÉGULARITÉ", "PRÉCISION", "VOLÉE", "SERVICE",
    "JOUEUR FIXE", "PERSONNALISÉ", "PLACEMENT" };   /* (3.47 : PLACEMENT à la place du TUTORIEL, sans record utile) */
static const char * const rank_txt[6] = { "", "VAINQUEUR !", "FINALISTE", "DEMI-FINALE", "4E", "ÉLIMINÉ" };   /* (2.98 : colonne 18, après GRAND MARTINOT) */

static void u16_at(u8 x, u8 y, u16 v)
{
    u8 i = 5;
    pb[5] = 0;
    do { pb[--i] = (char)('0' + v % 10); v /= 10; } while (v && i);
    while (i) pb[--i] = ' ';
    txt_at(x, y, pb);
}
u16 __fastcall__ pct16(u16 a, u16 b);   /* (3.43) banque fixe, en assembleur (fastmath.s) : (a * 100) / b sans calcul sur 32 bits */

void defis_build(void);
void rec_rows(void);                     /* (3.47, records.c) */
void album_build(void);
void pn_page(void);
void pal_remap(void);
void palmares_build(void)
{
    u8 i, u;
    u16 t;
    char *ln = deco_str;
    bank_call(30, pal_remap);   /* (3.97 ; 4.03c : banque 30) page 12, DÉFIS 3/3, entre 10 et 11 (palm3.s) */
    if (pal_page == 0) {
        /* (3.17) simple et double en lignes, colonnes alignées sur leurs
           titres ; les totaux qui suivent (tous les matchs) ont leur titre :
           ils ne se lisent plus comme la colonne DOUBLE */
        txt_at(3, 5, "MATCHS  JOUÉS GAGNÉS PERDUS");
        for (i = 0; i < 2; ++i) {
            txt_at(3, (u8)(6 + i), i ? "DOUBLE" : "SIMPLE");
            u16_at(11, (u8)(6 + i), sv.played[i]); u16_at(18, (u8)(6 + i), sv.won[i]); u16_at(25, (u8)(6 + i), (u16)(sv.played[i] - sv.won[i]));
        }
        txt_at(3, 8, "TOUS LES MATCHS :");
        txt_at(3, 9, "POINTS GAGNÉS"); u16_at(22, 9, sv.pts_w);
        txt_at(3, 10, "POINTS PERDUS"); u16_at(22, 10, sv.pts_l);
        txt_at(3, 11, "ACES"); u16_at(22, 11, sv.aces);
        txt_at(3, 12, "DOUBLES FAUTES"); u16_at(22, 12, sv.dfaults);
        txt_at(3, 13, "COUPS GAGNANTS"); u16_at(22, 13, sv.winners);
        txt_at(3, 14, "FAUTES"); u16_at(22, 14, sv.errors);
        txt_at(3, 15, "1ÈRES BALLES"); if (sv.fs_tot) { u16_at(22, 15, pct16(sv.fs_in, sv.fs_tot)); txt_at(27, 15, "%"); } else txt_at(26, 15, "-");   /* (3.11 : aucun service : un tiret, pas « 0% ») */
        txt_at(3, 16, "TITRES"); u16_at(22, 16, sv.titles);
        txt_at(3, 17, "COMPÉTITIONS"); u16_at(22, 17, sv.comps);
        txt_at(3, 18, "RECORD ÉCHANGE"); u16_at(22, 18, sv.best_rally);
        txt_at(3, 19, "RECORD ACES/MATCH"); u16_at(22, 19, sv.best_aces);
        /* nombre, puis pourcentage suivi de « % » (sans ligne d'en-tête, place du record) */
        txt_at(3, 20, "SERVICES CANON"); u16_at(17, 20, sx.ok); if (sx.tried) { u16_at(22, 20, pct16(sx.ok, sx.tried)); txt_at(27, 20, "%"); } else txt_at(26, 20, "-");
        txt_at(3, 21, "COUPS PARFAITS"); u16_at(17, 21, sx.pok); u16_at(22, 21, pct16(sx.pok, sx.ptry)); txt_at(27, 21, "%");
        bank_call(BANK_TRAIN, hl_rec_row);           /* RECORD SERVICE (highlight.c) */
    } else if (pal_page == 1) {
        txt_at(3, 5, "MEILLEURS RÉSULTATS");
        for (u = 6, i = 0; i < NCT; ++i) {
            if (i == CT_SEASON) continue;   /* (3.94c : plus de type SAISON depuis la 3.94) */
            COMP(comp_cname, i); txt_at(3, u, comp_l2);
            t = i < 5 ? sv.comp_best[i] : sw_best[i - 4];
            txt_at(18, u++, t ? rank_txt[t > 5 ? 5 : t] : (const char *)"-");
        }
        txt_at(3, 14, "HISTORIQUE");
        for (i = 0; i < sv.hist_n && i < 8; ++i) {
            COMP(comp_cname, sv.hist[i][0] & 7); txt_at(3, (u8)(15 + i), comp_l2);   /* (4.00 : bits 3-7, l'étape de la saison) */
            team_label(sv.hist[i][2], 255, ln); txt_at(18, (u8)(15 + i), ln);   /* (2.98 : noms de 5 lettres, après GRAND MARTINOT) */
            ln[0] = (char)('0' + sv.hist[i][1]); ln[1] = 'E'; ln[2] = 0;
            txt_at(25, (u8)(15 + i), sv.hist[i][1] == 1 ? "1ER" : ln);   /* (3.90 : après un nom de 6 lettres) */
        }
    } else if (pal_page == 9) {
        bank_call(7, sea_page);                  /* (3.94b) CLASSEMENT MONDIAL (seapage.c, banque 7) */
    } else if ((u8)(pal_page - 4) < 2) {
        bank_call(4, album_build);                /* (3.38) vitrine des trophées (album.c, banque 4) */
    } else if (pal_page >= 3) {
        bank_call(25, defis_build);                /* (3.16) défis (defis.c, banque 25 depuis la 3.62) ; (3.86) derniers matchs, adversaires (pages 6 à 8) */
    } else {
        txt_at(3, 5, "RECORDS D'ENTRAÎNEMENT");
        for (i = 0; i < NEX_SV; ++i) {          /* (3.47 : rangées 6 à 14, puis les records de match) */
            txt_at(3, (u8)(6 + i), ex_name[i]);
            u16_at(20, (u8)(6 + i), i == 8 ? sw_rec[10] : sv.best_train[i]);
        }
        bank_call(18, rec_rows);                 /* (3.47) records de match (records.c, banque 18 depuis la 3.71) */
        bank_call(BANK_CAR, car_pal_text);       /* saison mondiale (career.c) */
    }
    {   /* médailles (sprites, palmares_sprites) : or, argent, bronze */
        static const u8 med[9] = { 0x28, 0x18, 0x38,  0x10, 0x00, 0x30,  0x17, 0x07, 0x27 };
        for (i = 0; i < 9; ++i) pal_buf[17 + (i / 3) * 4 + i % 3] = med[i];
    }
    txt_at(2, 25, "GAUCHE/DROITE : PAGE");
    txt_at(2, 26, "B : RETOUR");
    txt_at(2, 27, "SELECT X2 : TOUT EFFACER");
    bank_call(16, pn_page);                      /* (3.96) NOUVEAU ! sur une page changée (best.s) */
}

