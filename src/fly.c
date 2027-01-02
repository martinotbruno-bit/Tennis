/* Royal Martinot — survol du stade avant une finale (banque 20).
 *
 * (3.51) Plan large : le stade entier vu d'en haut, sur deux écrans de
 * large (512 px, miroir vertical) : tribunes tout autour (côtés et
 * virages), panneaux, et au centre le court en perspective (lignes de
 * double et de simple, carrés de service, filet et poteaux). La caméra
 * balaie le stade du virage gauche jusqu'au court centré en 128 trames,
 * en ralentissant, puis le tient 1 s (3.73 ; 3.71 : 256 trames ; avant,
 * d'un virage à l'autre, 1 px par trame).
 * Le bandeau du haut (rangées 0 à 4 : nom du tournoi, « LA FINALE », filet
 * doré) reste fixe : défilement 0 par la NMI ; le stade défile par
 * l'interruption de ligne du MMC3 (crt0.s, split_on 4, lignes 40 et 80,
 * même décalage aux deux). Les tuiles ($C0-$D0) sont dessinées ici ; la
 * CHR-RAM est rechargée à la fin (chr_reload). A ou START passe. */
#include "app.h"
#include "gfx.h"
#include "audio.h"
#include "game.h"
#include "comp.h"

extern u8 opt_val[];
u16 __fastcall__ sea_stage_f(u16 op);   /* (4.00, seastage.c, banque 24) */
#pragma static-locals(off)          /* (variables locales sur la pile : la RAM de travail est pleine) */


#define T_FANA  0xC0
#define T_FANB  0xC1
#define T_ROOF  0xC2
#define T_ADT   0xC3
#define T_RULE  0xC4
#define T_GRND  0xC5            /* surface ; puis les lignes (1 px, blanches) : */
#define T_H     0xC6            /* en haut de la tuile */
#define T_V     0xC7            /* à gauche */
#define T_HV    0xC8
#define T_M     0xC9            /* au milieu (ligne médiane de service) */
#define T_MV    0xCA
#define T_N     0xCB            /* filet (2 px sombres à gauche), croisant les lignes : */
#define T_NH    0xCC
#define T_NM    0xCD
#define T_CU    0xCE            /* (3.71) coin droit : ligne de fond seule, du haut jusqu'au milieu (avant : T_D, coin en point) */
#define T_MVD   0xCF            /* ligne médiane et ligne verticale vers le bas */
#define T_MVU   0xD0            /* ... vers le haut */
#define T_CD    0xD1            /* (3.71) coin droit : ligne de fond seule, du milieu vers le bas */

/* tuiles : plan 0 puis plan 1 ; court : 1 surface, 2 lignes, 3 filet */
static const u8 fly_chr[18 * 16] = {
    0x99,0x99,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x66,0x66,0xF7,0xF7,0x94,0xFF,0x00,0x00,   /* fanA */
    0x33,0x33,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xCC,0xCC,0xEF,0xEF,0x91,0xFF,0x00,0x00,   /* fanB */
    0xFF,0xFF,0x00,0xFF,0xFF,0xFF,0x00,0xFF,0x00,0x00,0xFF,0x00,0x00,0x00,0xFF,0x00,   /* roof */
    0xFF,0x91,0xAB,0x91,0xAB,0x91,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,   /* adt */
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0x00,0x00,0xFF,0x00,0x00,   /* rule */
    0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,   /* ground */
    0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00,0x00,0x00,0x00,0x00,0x00,0x00,   /* h */
    0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,   /* v */
    0x00,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0xFF,0x80,0x80,0x80,0x80,0x80,0x80,0x80,   /* hv */
    0xFF,0xFF,0xFF,0xFF,0x00,0xFF,0xFF,0xFF,0x00,0x00,0x00,0x00,0xFF,0x00,0x00,0x00,   /* m */
    0x7F,0x7F,0x7F,0x7F,0x00,0x7F,0x7F,0x7F,0x80,0x80,0x80,0x80,0xFF,0x80,0x80,0x80,   /* mv */
    0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xC0,0xC0,0xC0,0xC0,0xC0,0xC0,0xC0,0xC0,   /* n */
    0xC0,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xC0,0xC0,0xC0,0xC0,0xC0,0xC0,0xC0,   /* nh */
    0xFF,0xFF,0xFF,0xFF,0xC0,0xFF,0xFF,0xFF,0xC0,0xC0,0xC0,0xC0,0xFF,0xC0,0xC0,0xC0,   /* nm */
    0x7F,0x7F,0x7F,0x7F,0x7F,0xFF,0xFF,0xFF,0x80,0x80,0x80,0x80,0x80,0x00,0x00,0x00,   /* cu */
    0xFF,0xFF,0xFF,0xFF,0x00,0x7F,0x7F,0x7F,0x00,0x00,0x00,0x00,0xFF,0x80,0x80,0x80,   /* mvd */
    0x7F,0x7F,0x7F,0x7F,0x00,0xFF,0xFF,0xFF,0x80,0x80,0x80,0x80,0xFF,0x00,0x00,0x00,   /* mvu */
    0xFF,0xFF,0xFF,0xFF,0x7F,0x7F,0x7F,0x7F,0x00,0x00,0x00,0x00,0x80,0x80,0x80,0x80,   /* cd */
};

#pragma bss-name(push, "SAVEDATA")   /* (zone libre, après les blocs sauvegardés : fly.c est lié en dernier) */
static u16 fly_t;
#pragma bss-name(pop)
static u8 surf_col(void)
{
    static const u8 sc[7] = { 0x17, 0x1A, 0x12, 0x14, 0x28, 0x31, 0x24 };   /* terre, gazon, dur, moquette, plage, glace, Margaux */
    return sc[cfg.env == ENV_MARGAUX ? 6 : (cfg.surface < 6 ? cfg.surface : 2)];
}
/* le stade, colonne c (0 à 63, deux écrans), rangée y (4 à 29) ; dessiné
   par fly_draw (flya.s, en assembleur) : tribunes autour (côtés : rangées
   6-9 et 28-29 ; virages : colonnes 0-5 et 58-63), panneaux (rangées 10 et
   27, colonnes 6 et 57), puis la surface. Court aux vraies proportions, vu
   de dessus (224 x 104 px, 2,15 pour 1 ; réel 23,77 x 10,97 m) : lignes de
   fond au bord gauche des colonnes 18 et 46, de double au milieu des rangées
   12 et 25, de simple en haut des rangées 14 et 24 (couloirs de 12 px),
   de service colonnes 24 et 40 (64 px du filet sur 112), médiane en haut
   de la rangée 19, filet colonne 32 (rangées 12 à 25). (3.71) Court centré
   dans la surface (y 100 à 204 dans 88 à 215 ; avant 96 à 200), filet de
   y 96 à 207 */
void fly_draw(void);
static u8 fan(u8 c, u8 y)
{
    return (u8)((y >= 6 && y < 10) || y >= 28 || c < 6 || c >= 58);
}
static u8 st_pal(u8 qc, u8 qr)
{
    if (qr < 3) return 0;
    if (fan((u8)(qc * 2), (u8)(qr * 2))) return (u8)(1 + ((qc ^ qr) & 1));
    return 3;
}
static void txt_mid(u8 y, const char *s)
{
    u8 n = 0;
    while (s[n]) ++n;
    txt_at((u8)((32 - n) >> 1), y, s);
}
void fly_build(void)
{
    u8 c, y, i, qc, qr;
    const u8 *p;
    ppu_off();
    vbuf_reset();
    vram_adr((u16)T_FANA << 4);
    for (p = fly_chr; p < fly_chr + sizeof fly_chr; ++p) vram_put(*p);
    vram_adr(0x2000); vram_fill(0, 32 * 4);              /* bandeau : fond */
    bank_call(2, fly_draw);                              /* le stade (flya.s, banque 2 depuis la 4.00) */
    /* attributs : un octet = 2 x 2 carrés */
    for (c = 0; c < 16; ++c) {
        qc = (u8)(c * 2);
        for (y = 0; y < 8; ++y) {
            qr = (u8)(y * 2);
            vram_adr((u16)((c < 8 ? 0x23C0 : 0x27C0) + y * 8 + (c & 7)));
            vram_put((u8)(st_pal(qc, qr) | st_pal((u8)(qc + 1), qr) << 2 | st_pal(qc, (u8)(qr + 1)) << 4 | st_pal((u8)(qc + 1), (u8)(qr + 1)) << 6));
        }
    }
    /* bandeau fixe : le tournoi, puis « LA FINALE » */
    /* (3.98) rangées 2 et 3 (la 1 est coupée sur mini NES) : le tournoi, puis
       « - LA FINALE - » (plus le type de compétition : pas la place) */
    if (opt_val[25]) { far_call(24, (void *)sea_stage_f, 10); txt_mid(2, comp_l1); }   /* (4.00) saison mondiale : le tournoi de l'étape (seastage.c) */
    else txt_mid(2, c_type == CT_GRAND ? "LE GRAND RATINOT" : c_type == CT_WORLD ? "MARTINWORLD RAT TOUR" : "ROYAL MARTINOT");
    txt_mid(3, "- LA FINALE -");
    /* palettes : bandeau (fond nuit, toit gris, filet doré, texte blanc),
       tribunes (deux couleurs de maillots), court (surface, lignes, filet) */
    pal_buf[0] = 0x01;
    pal_buf[1] = 0x00; pal_buf[2] = 0x28; pal_buf[3] = 0x30;
    pal_buf[5] = 0x00; pal_buf[6] = 0x37; pal_buf[7] = 0x16;
    pal_buf[9] = 0x00; pal_buf[10] = 0x37; pal_buf[11] = 0x12;
    pal_buf[13] = surf_col(); pal_buf[14] = 0x30; pal_buf[15] = 0x0F;
    for (i = 4; i < 32; i += 4) pal_buf[i] = 0x01;
    pal_buf[16] = 0x01;
    spr_begin(); spr_end();
    fly_t = 0;
    scroll_x = 0; scroll_nt = 0; fly_x[0] = fly_x[1] = 0; fly_n[0] = fly_n[1] = 0;
    ppu_on();
    fly_on(39);                         /* stade : lignes 40 (et 80, même décalage) */
    /* (3.67) plus de bruits de foule : la Sarabande seule */
}
/* à chaque trame ; 1 quand le survol est fini (A ou START, ou FLY_END trames) */
#define FLY_GO  128                     /* (3.73) trames du balayage */
#define FLY_END (FLY_GO + 60)           /* puis le court centré, tenu 1 s */
u16 __fastcall__ fly_tick(u16 pad)
{
    if ((pad & (PAD_A | PAD_START)) || fly_t >= FLY_END) {
        ppu_off();                      /* (fondu d'abord, bandes actives : le stade reste où il est) */
        split_stop();
        scroll_x = 0; scroll_nt = 0;
        chr_reload();
        return 1;
    }
    if (fade_lvl) return 0;             /* (le balayage attend la fin du fondu : virage gauche visible) */
    ++fly_t;
    /* (3.71) le stade glisse du virage gauche jusqu'au court centré (filet
       au milieu de l'écran, défilement 128), en ralentissant ; le bandeau
       reste. (3.73) Deux fois plus vif : 2 px par trame au départ, arrivée
       en 128 trames (avant : 1 px par trame au plus, 255 trames, la fin
       au pas), puis le court tenu 1 s */
    if (fly_t <= FLY_GO) { u8 r = (u8)(FLY_GO - fly_t); fly_x[0] = fly_x[1] = (u8)(128 - (u8)(((u16)r * r) >> 7)); }
    return 0;
}
