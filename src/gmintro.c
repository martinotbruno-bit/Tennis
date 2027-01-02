/* Royal Martinot — écrans d'annonce des tournois du Grand Martinot et du
 * Martinworld Tour (banque 14) : au premier tour de chaque tournoi, une image (images de
 * tools/gen_gm.py), le nom du tournoi, sa surface, le tour, et sa fanfare.
 *  - Open d'Augustralie : l'Opéra de Sydney, l'eau de la baie scintille ;
 *  - Debogarros : la tour Eiffel qui scintille, au-dessus d'un court de terre ;
 *  - Martinbledon : Big Ben, dont la grande aiguille tourne (sprite) ;
 *  - US Opaul : la statue de la Liberté, raquette au poing ; les fenêtres
 *    de New York s'allument et s'éteignent ;
 *  - Margaux-les-Neiges (glace) : les Alpes, un chalet, une patinoire ; il neige ;
 *  - Rio de Bruneiro (plage) : Rio, le Pain de Sucre, la mer qui scintille ;
 *  - Deborcy Masters (moquette) : Bercy la nuit, les projecteurs balaient le ciel.
 * Les images 4 à 6 sont dans la banque 6 (gm_bank).
 * Les tuiles de l'image prennent la place des tuiles de décor $60 à $FF
 * (rétablies par chr_borrow_restore, bg_dirty) ; l'aiguille, celle des 3
 * premières tuiles de la coupe (rétablies elles aussi). Les animations de
 * l'eau, de la tour et des fenêtres font tourner des couleurs de palette. */
#include "app.h"
#include "gfx.h"
#include "audio.h"
#include "game.h"
#include "comp.h"
#include "assets.h"

#pragma static-locals(off)
/* (3.88) variables locales à des adresses fixes (code bien plus court qu'avec
   la pile, place pour les scénarios) mais ni en RAM interne ni en RAM de
   cartouche, pleines : dans le tampon comp_l2, libre ici (gm_intro_build
   n'en a plus besoin quand comp_stage_name le remplit ; le numéro du tournoi
   est gm_ev lui-même) */
#define L8(o) (*(u8 *)(comp_l2 + (o)))
#define LP(o) (*(const u8 **)(comp_l2 + (o)))

extern const unsigned char gm_ntiles[8], gm_hand[64], gm_bank[8];
extern const unsigned char * const gm_chr[8];
extern const unsigned char * const gm_nt[8];
extern const unsigned char * const gm_at[8];
extern const unsigned char * const gm_pal[8];
extern const unsigned char * const gm_anim[8];
extern u8 bg_dirty;

#pragma bss-name(push, "WBSS")
u8 gm_ev;                       /* image du tournoi annoncé (0 à 6), réglé par screens.c */
static u8 gm_t;
#pragma bss-name(pop)

static const char * const gmi_name[8] = { "OPEN D'AUGUSTRALIE", "DEBOGARROS", "MARTINBLEDON", "US OPAUL",
                                          "MARGAUX-LES-NEIGES", "RIO DE BRUNEIRO", "DEBORCY MASTERS", "LONDON RAT OPEN" };
/* surface de chaque tournoi (image), et son rang dans le Martinworld Tour */
static const u8 gmi_surf[8] = { 2, 0, 1, 2, 5, 4, 3, 2 };
static const u8 gmi_rank[8] = { 0, 2, 3, 5, 1, 4, 6, 7 };   /* (3.87) 8 : le London Rat Open, au Ratodrome */
static const char * const sname[6] = { "TERRE BATTUE", "GAZON", "DUR", "MOQUETTE", "PLAGE", "GLACE" };

static void center(u8 y, const char *s)
{
#define n (*(u8 *)(comp_l1 + 31))   /* (comp_l2 peut être le texte à centrer ; la ligne du tournoi tient en 28) */
    n = 0;
    while (s[n]) ++n;
    txt_at((u8)((32 - n) >> 1), y, s);
#undef n
}

u16 __fastcall__ sea_stage_f(u16 op);   /* (4.00, seastage.c, banque 24) */
extern u8 opt_val[];
void gm_intro_build(void)
{
#define k gm_ev
#define i L8(0)
#define b L8(1)
#define p LP(2)
#define q (*(const char **)(comp_l2 + 4))
    b = gm_bank[k];
#define line comp_l1        /* (3.88 : tampon commun en RAM de cartouche, plus 28 octets de RAM interne) */
    vram_adr(0x0600); tz_bank = b; tz_n = gm_ntiles[k]; tz_unpack(gm_chr[k]);   /* tuiles $60 et suivantes (3.69 : empaquetées) */
    bg_dirty = 1;
    vram_adr(NTADR(0, 6)); bank_unlz(b, gm_nt[k]);   /* (3.69) rangées 6 à 21 complètes ; (3.86) en LZ */
    vram_adr(0x23C0); bank_unlz(b, gm_at[k]);
    p = gm_pal[k];
    for (i = 0; i < 16; ++i) pal_buf[i] = p[i];
    pal_buf[16] = p[0]; pal_buf[17] = (u8)(k == 4 ? 0x30 : 0x0F);   /* sprites : aiguille noire, flocons blancs */
    pal_dirty = 1;
    center(2, c_type == CT_WORLD ? "MARTINWORLD RAT TOUR" : "LE GRAND RATINOT");
    center(4, gmi_name[k]);
    /* « TOURNOI 2/8 : GLACE » */
    q = "TOURNOI";
    for (i = 0; *q; ++i) line[i] = *q++;
    line[i++] = ' ';
    line[i++] = (char)('1' + (c_type == CT_WORLD ? gmi_rank[k] : k));
    line[i++] = '/';
    line[i++] = (char)(c_type == CT_WORLD ? '8' : '4');
    line[i++] = ' '; line[i++] = ':'; line[i++] = ' ';
    for (q = sname[gmi_surf[k]]; *q; ) line[i++] = *q++;
    line[i] = 0;
    center(23, line);
#undef line
    COMP(comp_stage_name, 0);
    center(25, comp_l2);
    center(27, "A : CONTINUER");
    if (opt_val[25]) far_call(24, (void *)sea_stage_f, 7);   /* (4.00) saison mondiale : SAISON MONDIALE, le tournoi de l'étape, mois, catégorie et surface */
    if (k == 2 || k == 4) chr_copy(BANK_GMI, gm_hand, 0x1000 + ((u16)trophy_tile << 4), 64);
    music_play((u8)(k == 7 ? MUS_GMRAT : MUS_GM1 + k));   /* (3.87) le Ratodrome : son tango */
    gm_t = 0;
#undef b
#undef p
#undef q
}

/* à chaque trame : couleurs qui tournent, aiguille de Big Ben, neige des Alpes */
void gm_intro_tick(void)
{
    static const u8 dx[8] = { 126, 130, 130, 130, 126, 122, 122, 122 };
    static const u8 dy[8] = { 82, 82, 86, 90, 90, 90, 86, 82 };
    static const u8 tl[8] = { 0, 1, 2, 1, 0, 1, 2, 1 };
    static const u8 fl[8] = { 0, 0, 0, 0x80, 0x80, 0xC0, 0x40, 0x40 };
    /* flocons : colonne, hauteur de départ, vitesse (1 ou 2 px toutes les 2 trames) */
    static const u8 sx[12] = { 22, 48, 71, 95, 118, 140, 163, 186, 210, 35, 130, 200 };
    static const u8 sy[12] = { 0, 70, 30, 100, 15, 85, 45, 110, 60, 20, 95, 5 };
    static const u8 sw[8] = { 0, 1, 2, 2, 2, 1, 0, 0 };
#define pal L8(1)
#define n L8(2)
#define j L8(3)
#define s L8(4)
#define q L8(5)
#define d L8(6)
#define a LP(7)
#define p LP(9)
    a = gm_anim[k]; p = gm_pal[k];
    ++gm_t;
    pal = a[0]; n = a[1];
    if (n && (gm_t & 7) == 0) {
        s = (u8)(gm_t >> 3);
        for (j = 1; j < 4; ++j)
            for (i = 0; i < n; ++i)
                if (p[pal * 4 + j] == a[2 + i]) {
                    q = (u8)(i + s);
                    while (q >= n) q -= n;
                    pal_buf[pal * 4 + j] = a[2 + q];
                }
        pal_dirty = 1;
    }
    spr_begin();
    if (k == 2) {
        /* centre du cadran : image (114, 42), soit l'écran (130, 90) ; une
           direction toutes les 16 trames (8 directions, tuiles retournées) */
        d = (u8)((gm_t >> 4) & 7);
        spr1(dx[d], dy[d], (u8)(trophy_tile + tl[d]), fl[d]);
    }
    if (k == 4) {
        /* neige sur l'image (écran : y 48 à 175), balancement de gauche à droite */
        for (i = 0; i < 12; ++i) {
            d = (u8)(gm_t >> 1);
            if (i & 1) d = (u8)(d + (d >> 1));          /* flocons plus rapides */
            q = (u8)((sy[i] + d) & 127);
            if (q > 119) continue;                       /* (3.69) le flocon (8 lignes) sortirait de l'image, sur le texte */
            spr1((u8)(16 + sx[i] + sw[(u8)((gm_t >> 4) + i) & 7]), (u8)(48 + q), (u8)(trophy_tile + 3), 0);
        }
    }
    spr_end();
#undef k
#undef i
#undef pal
#undef n
#undef j
#undef s
#undef q
#undef d
#undef a
#undef p
}
