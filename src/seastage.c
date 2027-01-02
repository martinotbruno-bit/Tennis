/* Royal Martinot — (3.99) saison mondiale : l'étape du calendrier (banque 24).
 * Compétition, surface et lieu imposés : le parcours est établi d'avance
 * (plus de page CHOIX DU TOURNOI, dont les tournois sur d'autres surfaces
 * étaient ensuite corrigés), ni page du court : la météo aussi est
 * imposée (de jour ; pluie d'avril et canicule d'août : sea_wx_f, seanews.s ;
 * finales en nocturne : ptmsg.c). Au stade, la moquette en salle.
 * (4.00) chaque étape a son tournoi : son nom (tableau, affiche, podium,
 * aide du menu), et pour les cinq qui en ont une, l'image et la musique
 * des tournois du Grand Ratinot et du Martinworld Rat Tour (gmintro.c). */
#include "app.h"
#include "gfx.h"
#include "game.h"
#include "comp.h"
#include "stats.h"

#pragma bss-name(push, "WBSS")   /* (variables et locales en RAM de cartouche : la RAM interne est pleine) */


extern u8 opt_val[];
extern u8 sw_car[12];
extern u8 pk_cev;
u16 __fastcall__ sea_f(u16 op);   /* (season.c, banque 6) */
#define O_SURF   6
#define O_ENV    7
#define O_COND   8
#define O_COMP   11
/* calendrier (déplacé de seasend.c, banque 4 pleine) : compétition, surface,
   catégorie (1 OPEN, 2 MASTERS, 4 CHELEM ; aussi dans seasend.c) */
static const u8 cal_t[8] = { CT_KO, CT_KO, CT_GROUPS, CT_KO, CT_KO, CT_KO, CT_LEAGUE, CT_KO };
static const u8 cal_s[8] = { 2, 3, 2, 0, 0, 1, 2, 2 };
static const u8 cal_c[8] = { 4, 1, 2, 1, 4, 4, 2, 4 };
/* (4.00) le tournoi de chaque étape ; image et musique ($FF : aucune) */
static const char * const cal_nm[8] = { "OPEN D'AUGUSTRALIE", "OPEN DE DEBORCY", "MIAMARTIN MASTERS", "OPEN DE MONTE-RATLO",
                                        "DEBOGARROS", "MARTINBLEDON", "RATINATI MASTERS", "US OPAUL" };
static const u8 cal_ev[8] = { 0, 6, 0xFF, 0xFF, 1, 2, 0xFF, 3 };
static const char * const cal_mo[8] = { "JANVIER", "FÉVRIER", "MARS", "AVRIL", "MAI", "JUIN", "AOÛT", "SEPTEMBRE" };
static const char * const cat_n[5] = { "", "OPEN", "MASTERS", "", "CHELEM" };
static const char * const srf_n[4] = { "TERRE BATTUE", "GAZON", "DUR", "MOQUETTE" };
static const char * const fmt_n[3] = { "8 JOUEURS, ÉLIMINATION", "2 POULES DE 4, PUIS DEMIS", "6 JOUEURS, TOUS CONTRE TOUS" };
static const char * const pts_n[5] = { "", "POINTS X 1", "POINTS X 2", "", "POINTS X 4" };

static char *d_;
static void put(const char *s) { while (*s) *d_++ = *s++; *d_ = 0; }
static void center(u8 y, const char *s)
{
    u8 n = 0;
    while (s[n]) ++n;
    vram_adr(NTADR(0, y)); vram_fill(0, 32);
    txt_at((u8)((32 - n) >> 1), y, s);
}

/* op 0 : l'étape impose compétition, surface, lieu, météo (et le tournoi
   pour l'image et la musique : pk_cev) ; 1 : nom de l'étape (comp_l1 : le
   tournoi, comp_l2 : le tour) ; 2 : catégorie (comp_l2, titre des pages) ;
   3 à 6 : aide du menu (comp_l1, 28 signes) ; 7 : textes de l'image du
   tournoi ; 8 : nom du tournoi qui vient de finir (comp_l1, podium) ;
   9 : rang vivant d'un personnage (comp_l1, tableau) */
u16 __fastcall__ sea_stage_f(u16 op)
{
    u8 s = (u8)((sw_car[8] >> 1) & 7), o = (u8)op, i, k;
    char n[4];
    switch (o) {
    case 0:
        opt_val[O_COMP] = cal_t[s];
        opt_val[O_SURF] = cal_s[s];
        opt_val[O_ENV] = (u8)(cal_s[s] == 3 ? ENV_HALL : ENV_STADIUM);
        opt_val[O_COND] = COND_DAY;
        pk_cev = cal_ev[s];
        break;
    case 8:   /* (podium : l'étape est déjà passée à la suivante, sea_comp_end) */
        s = (u8)((s + 7) & 7);
        /* (suite : le nom) */
    case 10:  /* le nom du tournoi de l'étape (survol avant la finale, fly.c) */
        d_ = comp_l1; put(cal_nm[s]);
        break;
    case 9:   /* tableau, ligne ADVERSAIRE : rang vivant du personnage op >> 8 en saison mondiale (« 14E MONDIAL », comme
                 l'affiche ; sinon celui de world_rank_f, déjà dans comp_l1), écrit, puis le nom du tour rétabli dans
                 comp_l1 (le survol et la musique de la finale le relisent) */
        if (opt_val[25] && (k = (u8)far_call(6, (void *)sea_f, 0x80 | (op >> 8))) != 0) {
            d_ = comp_l1; i = 0;
            do { n[i++] = (char)('0' + k % 10); k /= 10; } while (k);
            while (i) *d_++ = n[--i];
            *d_ = 0;
            put(comp_l1[1] == 0 && comp_l1[0] == '1' ? "ER MONDIAL" : "E MONDIAL");
        }
        txt_at(16, 13, comp_l1);
        COMP(comp_stage_name, 0);
        break;
    case 1:
        d_ = comp_l2; put(comp_l1);
        d_ = comp_l1; put(cal_nm[s]);
        break;
    case 2:
        d_ = comp_l2; put(cat_n[cal_c[s]]);
        break;
    case 7:
        center(2, "SAISON MONDIALE");
        center(4, cal_nm[s]);
        d_ = comp_l1; put(cal_mo[s]); put(" : "); put(cat_n[cal_c[s]]); put(", "); put(srf_n[cal_s[s]]);
        center(23, comp_l1);
        break;
    default:   /* 3 à 6 */
        d_ = comp_l1;
        o -= 3;
        if (o == 0) put(cal_nm[s]);
        else if (o == 1) { put(cal_mo[s]); put(", "); put(srf_n[cal_s[s]]); if (cal_s[s] == 3) put(" EN SALLE"); }
        else if (o == 2) put(fmt_n[cal_t[s]]);
        else { put(cat_n[cal_c[s]]); put(" : "); put(pts_n[cal_c[s]]); }
        for (i = (u8)(d_ - comp_l1); i < 28; ++i) comp_l1[i] = ' ';
        comp_l1[28] = 0;
        break;
    }
    return 0;
}

/* (4.00) palmarès, page CALENDRIER (14) : les 8 étapes de l'année, deux
   rangées chacune (mois, catégorie, surface, puis le tournoi) ; l'étape en
   cours en or (« > »), le rang obtenu aux étapes jouées (historique : sv.hist,
   bits 3-7 marqués par sea_comp_end ; « JOUÉ » si l'historique, 8
   compétitions, ne l'a plus) */
static const char * const cal_m3[8] = { "JANV", "FÉVR", "MARS", "AVRIL", "MAI", "JUIN", "AOÛT", "SEPT" };
#pragma static-locals(push, off)   /* (locales sur la pile C : la RAM cartouche est pleine) */
void cal_page(void)
{
    u8 cur = (u8)((sw_car[8] >> 1) & 7), y = (u8)(sw_car[8] >> 4), j, h, r, row = 7, np = 0, nt = 0, nf = 0;
    if (sw_car[0] != 'C') cur = y = 0;
    d_ = comp_l1; put("CALENDRIER : SAISON ");
    if (y >= 9) *d_++ = (char)('0' + (y + 1) / 10);
    *d_++ = (char)('0' + (y + 1) % 10); *d_ = 0;
    txt_at(3, 5, comp_l1);
    for (j = 0; j < 8; ++j, row += 2) {
        for (h = 0; h < 32; ++h) comp_l1[h] = ' ';
        d_ = comp_l1; put(j == cur ? "> " : "  "); put(cal_m3[j]); *d_ = ' ';
        d_ = comp_l1 + 8; put(cat_n[cal_c[j]]); *d_ = ' ';
        d_ = comp_l1 + 16; if (cal_s[j]) put(srf_n[cal_s[j]]); else put("TERRE");   /* (TERRE BATTUE : jusqu'au bord de l'écran) */
        txt_off = (u8)(j == cur ? 0x40 : 0);
        txt_at(3, row, comp_l1);
        d_ = comp_l1; put("    "); put(cal_nm[j]); *d_++ = ' '; *d_ = 0;
        r = 0;
        if (j < cur) {
            r = 0xFF;
            for (h = 0; h < sv.hist_n && h < 8; ++h)
                if ((sv.hist[h][0] & 0xF8) == (u8)(0x08 | (j << 4) | (y << 7))) { r = sv.hist[h][1]; break; }
        }
        for (h = (u8)(d_ - comp_l1); h < 28; ++h) comp_l1[h] = ' ';
        comp_l1[28] = 0;
        if (r) { ++np; if (r == 1) ++nt; else if (r == 2) ++nf; }
        if (r == 0xFF) { comp_l1[23] = 'J'; comp_l1[24] = 'O'; comp_l1[25] = 'U'; comp_l1[26] = 'É'; }
        else if (r) {
            comp_l1[24] = (char)('0' + r);
            comp_l1[25] = 'E';
            if (r == 1) comp_l1[26] = 'R';
        }
        txt_at(3, (u8)(row + 1), comp_l1);
        txt_off = 0;
    }
    /* bilan de l'année : étapes jouées, titres, finales */
    if (np) {
        d_ = comp_l1; *d_++ = (char)('0' + np); put(np > 1 ? " ÉTAPES, " : " ÉTAPE, ");
        *d_++ = (char)('0' + nt); put(nt > 1 ? " TITRES, " : " TITRE, ");
        *d_++ = (char)('0' + nf); put(nf > 1 ? " FINALES" : " FINALE");
        txt_off = 0x40; txt_at(3, 23, comp_l1); txt_off = 0;
    }
}
#pragma static-locals(pop)
