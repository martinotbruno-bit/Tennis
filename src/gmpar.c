/* Royal Martinot — (3.55) parade en ville du Grand Martinot et du
   Martinworld Tour, après le tour d'honneur (gmtour.c, gm_st = 5). Banque 27.

   De nuit : le bus rouge à impériale ouverte (3.64 : bus londonien à deux
   ponts, le nom de la compétition sur le panneau entre les ponts, au son
   de l'hymne, MUS_ANTHEM), traverse la ville ; le champion (en double : les deux), debout
   sur l'impériale, brandit la coupe ; confettis tombés des fenêtres.
   L'écran est fait de trois bandes (miroir vertical : deux écrans de large ;
   crt0.s, split_on 4, deux interruptions de ligne) :
    - rangées 0-16 : le ciel et les immeubles (fenêtres allumées, gens qui
      saluent, auvents, boutiques, public du fond), défilés à 1 px par trame
      (NMI : scroll_x) ; (3.64) le ciel de Londres derrière les toits : Big
      Ben, le dôme de St Paul, Tower Bridge, la London Eye (nacelles qui
      tournent), la lune, des étoiles qui scintillent (gen_gmfin.py : sky_*),
      feux d'artifice ; façades variées (b_sty), cheminées et antennes ;
    - rangées 17-22 : le bus, fixe (écran 0, défilement 0 ; rangée 17 : sa
      rambarde, en palette 3 comme le public) ; de chaque côté,
      la rangée du public (17) a un motif de 8 px : sa tuile est redessinée à
      chaque trame, décalée comme les immeubles (elle semble défiler avec
      eux) ; roues qui tournent (2 dessins) ;
    - rangées 23-29 : la rue (tirets, bordure) et le public du premier plan,
      qui agite les bras, défilés à 2 px par trame.
   Fin (ou A après 30 trames) : la une du journal (gmnews.c, banque 22). */
#include "app.h"
#include "gfx.h"
u16 __fastcall__ swap_sync13(u16 set_n);   /* swap13.s */
#include "audio.h"
#include "assets.h"
#include "game.h"
#include "comp.h"
#include "assets_swap.h"
#include "gmpar_chr.h"

#pragma static-locals(off)   /* (la RAM de travail est pleine : variables locales sur la pile) */

extern u16 pod_t;
extern u8 gm_st, pod_busy;
extern u8 fw_red;
extern u8 zb_nt[240];
extern u8 fly_x[2], fly_n[2];
#pragma zpsym("fly_x")
#pragma zpsym("fly_n")
extern u8 split_on, split_l, split_l2;
#pragma zpsym("split_l2")
extern u8 swap_nude;
void split_stop(void);
void news_build(void);

#define BANK_NEWS 8
#define T_END   1528    /* (3.64 : 540 ; la durée de l'hymne, 1512 trames depuis la 3.67, 924 avant ; il joue en boucle depuis le gros plan du podium) */
#define P_C_UNDER 0x7F          /* (3.68) rangée 18 à côté du bus : le bas du public quand le bus monte (tuile de la police, rechargée ensuite) ; 3.71 : jaune doré (couleur 3, comme le bas du public), puis la chaussée grise */
#define BUS_C   6               /* bus : colonnes 6 à 25, rangées 17 à 22 (3.64 : 18 à 22) */
#define BUS_R   17
#define FEET    148             /* (3.64 : 158 ; 3.71 : 151) sur l'impériale : buste au-dessus de la rambarde, le reste derrière (une limite de rangée de sprites sur la main courante) */

typedef struct {
    u8 sh;          /* décalage du motif du public (rangée 17) */
    u8 wh;          /* dessin des roues */
    u8 hs;          /* bras levés, un groupe de têtes par bit (3.59 : 8 groupes) */
    u8 cnt[8];      /* (3.59) trames avant le prochain geste de chaque groupe */
    u8 buf[4];
    u8 at[64];
    u8 rot[16];     /* (3.64) tuile du public de la rangée 17, décalée */
    u8 dy;          /* (3.68) hauteur du bus pour laquelle les tuiles du public sont dessinées */
} PS;
#define G ((PS *)zb_nt)
#define PPU_DATA (*(volatile u8 *)0x2007)
/* (3.59) coiffure de chaque groupe de têtes : les colonnes voisines sont
   aux groupes g et g + 5 (mod 8), de coiffures toujours différentes */
static const u8 p_hair[8] = { 0, 2, 2, 1, 1, 1, 0, 0 };

/* palettes : gmparpal.c (banque 23, 3.64 : place) */
extern const u8 par_pal[32];
/* immeubles : 8 sur 64 colonnes (b_x, b_top, b_pal : gmpar_chr.h, généré
   avec le ciel, qu'ils cachent en partie) */
extern u8 fw_o2;
u16 __fastcall__ eye_draw(u16 t);
u16 __fastcall__ par_x_f(u16 a);
u16 __fastcall__ par_cab_f(u16 d);   /* (3.71) parx.c */   /* (3.65) tuiles du ballon et du drapeau (parx.c, banque 23 ; par_cab_f : parxs.s, banque 26) */
u16 __fastcall__ par_sway(u16 t);   /* (3.65) balancement du bus ; confettis, drapeaux, ballons (parxs.s, banque 9) */
u16 __fastcall__ par_spr(u16 t);

static void fin_reset(void)
{
    ppu_off();
    split_stop();
    mirror_h(0);
    scroll_x = 0; scroll_y = 0; scroll_nt = 0;
    chr_reload();
    vram_adr(0x2000); vram_fill(0, 0x800);
    spr_begin(); spr_end();
    vbuf_reset();
    pod_busy = 1; pod_t = 0;
}

static u8 bld(u8 c)
{
    u8 i = 0;
    while (c >= b_x[i + 1]) ++i;
    return i;
}

/* tuile du décor défilé, colonne c (0-63), rangée r (0-16, 23-29) */
static u8 city(u8 c, u8 r)
{
    u8 i, x, h, s;
    if (r >= 23) {
        if (r == 24) return (u8)((c & 3) < 2 ? P_R_DASH : P_R_ROAD);
        if (r == 25) return (u8)((c & 2) ? P_R_KW : P_R_KR);
        if (r >= 26) return (u8)(r & 1 ? P_N_BODY : P_N_H1 + (u8)((u8)(c * 5 + r * 3) & 7));   /* (3.59 : huit groupes ; voisins : +5, coiffures toujours différentes, p_hair) */
        return P_R_ROAD;              /* (3.71) rangée 23 : chaussée grise */
    }
    if (r == 16) return P_C_BACK;
    i = bld(c);
    x = (u8)(c - b_x[i]);
    h = (u8)((c * 7 + r * 13) & 15);
    if (r < b_top[i]) return 0xFF;      /* (3.64) le ciel, déjà écrit (sky_nt0/1) */
    if (r == b_top[i]) return P_B_TOP;
    if (r == 14) return P_B_AWN;
    if (r == 15) return (u8)(x == 2 ? P_B_DOOR : P_B_SHOP);
    /* (3.64) façades variées, selon le style de l'immeuble (b_sty) */
    s = b_sty[i];
    if ((s & 2) && !((u8)(r - b_top[i]) & 3)) return P_F_BAND;                  /* bandeau d'étage */
    if (!x || x == (u8)(b_x[i + 1] - b_x[i] - 1) || (!(s & 16) && !(x & 1)))    /* trumeaux (sauf fenêtres serrées) */
        return (u8)(s & 1 ? P_F_BRICK : P_B_WALL);
    if (h < 2) return P_B_WAVE;
    if (s & 4) return (u8)(h < 5 ? P_F_ARCHD : P_F_ARCH);                        /* fenêtres cintrées */
    if (h < 5) return P_B_WIND;
    return (u8)((s & 8) && (r & 1) ? P_F_BALC : P_B_WIN);                        /* balcons */
}

static u8 pal_of(u8 c, u8 r)
{
    if (r >= 26) return (u8)(1 + (u8)((c >> 1) + (r >> 1)) % 3);   /* (3.57) maillots de trois couleurs, par bloc de 16 px */
    if (r == 16 || r == 17) return 3;
    if (r >= 17) return 0;
    c = bld(c);
    return (u8)(r < b_top[c] ? 3 : b_pal[c]);   /* (3.64) ciel et monuments : palette 3 (or, noir, lumière) */
}

void par_build(void)
{
    u8 c, r, n, q;
    const u8 *p;
    const char *s;
    fin_reset();
    /* (3.64) tuiles compressées : le décor, puis le ciel (monuments, lune,
       étoiles) et les façades variées, en flux répartis dans les banques
       où il restait de la place (gen_gmfin.py) : de $C6 à $FF (les lettres
       de la banderole, à zéro, sont écrites plus loin), puis à la place de
       la police $01-$1F (les lettres de la banderole sont lues de $20 à
       $5A ; tout est rechargé à la scène suivante, chr_reload) */
    vram_adr((u16)P_B_TOP << 4);
    vram_unlz(p_chr);   /* (3.86) LZ */
    for (n = 0; n < SKY_NS; ++n) { vram_adr((u16)sky_t0[n] << 4); bank_unlz(sky_bk[n], sky_ptr[n]); }
    /* le ciel des deux écrans, rangées 0 à 9 (banques 26 et 23) ; les
       immeubles y sont écrits ensuite, par-dessus */
    vram_adr(0x2000); bank_unlz(26, sky_nt0);
    vram_adr(0x2400); bank_unlz(23, sky_nt1);
    /* poses du jeu F (poings levés), comme au tour d'honneur */
    far_call(BANK_SWAP, (void *)swap_sync13, 3 | (29 << 8));   /* (3.97) jeu F, 29 tuiles (nu : jeu raccourci, swap13.s) */
    /* les deux écrans : immeubles et rue ; l'écran 0 porte aussi le bus */
    for (r = 0; r < 30; ++r) {
        if (r >= 17 && r < 23) {
            vram_adr((u16)(0x2000 + (u16)r * 32));
            for (c = 0; c < 32; ++c) {
                n = 0;
                if (c >= BUS_C && c < BUS_C + 20) n = p_bus[(u8)((r - BUS_R) * 20 + c - BUS_C)];
                if (r == 17 && !n) n = P_C_FRONT;
                if (r == 18 && !n) n = P_C_UNDER;
                if (r > 18 && !n) n = P_R_ROAD;   /* (3.71) chaussée grise */
                vram_put(n);
            }
            continue;
        }
        vram_adr((u16)(0x2000 + (u16)r * 32));
        for (c = 0; c < 64; ++c) {
            if (c == 32) vram_adr((u16)(0x2400 + (u16)r * 32));
            n = city(c, r);
            if (n == 0xFF) n = PPU_DATA;    /* (ciel : case sautée, la lecture avance l'adresse) */
            else vram_put(n);
        }
    }
    /* attributs des deux écrans */
    for (q = 0; q < 2; ++q) {
        for (n = 0; n < 64; ++n) {
            c = (u8)(q * 32 + ((n & 7) << 2)); r = (u8)((n >> 3) << 2);
            G->at[n] = (u8)(pal_of(c, r) | pal_of((u8)(c + 2), r) << 2 | pal_of(c, (u8)(r + 2)) << 4 | pal_of((u8)(c + 2), (u8)(r + 2)) << 6);
        }
        vram_adr((u16)(q ? 0x27C0 : 0x23C0));
        for (n = 0; n < 64; ++n) vram_put(G->at[n]);
    }
    /* le nom sur le flanc du bus */
    s = c_type == CT_GRAND ? "LE GRAND RATINOT" : "MW RAT TOUR";
    for (n = 0; s[n]; ++n) ;
    /* (3.61) banderole blanche à lettres rouges (avant : lettres blanches
       sur le fond, de la couleur du ciel) : chaque lettre de la police
       relue dans la VRAM, recopiée en tuile $E0 + i (3.71 : fond 1 rouge, lettre 3 jaune pâle, ombre retirée) */
    q = (u8)(17 - n);
    for (r = 0; r < 17; ++r) {
        c = (u8)(r < q ? ' ' : s[(u8)(r - q)]);
        vram_adr((u16)c << 4);
        c = PPU_DATA;                       /* (lecture retardée) */
        for (c = 0; c < 16; ++c) zb_nt[(u8)(200 + c)] = PPU_DATA;
        vram_adr((u16)(0xE00 + ((u16)r << 4)));
        for (c = 0; c < 8; ++c) vram_put(0xFF);
        for (c = 0; c < 8; ++c) vram_put((u8)(zb_nt[(u8)(200 + c)] & zb_nt[(u8)(208 + c)]));   /* (lettre seule, sans son ombre ; 3.71 : jaune pâle sur la caisse rouge) */
    }
    vram_adr(0x2000 + (BUS_R + 2) * 32 + BUS_C + 1);   /* (3.64 : le panneau entre les deux ponts) */
    for (r = 0; r < 17; ++r) vram_put((u8)(0xE0 + r));
    bank_read(23, pal_buf, par_pal, 32);
    pal_set_player(0, c_pl[0]);
    if (c_dbl) pal_set_player(1, c_pl2[0]);
    pal_dirty = 1;
    G->sh = 0xFF; G->wh = 0; G->hs = 0;
    for (n = 0; n < 8; ++n) G->cnt[n] = (u8)(rand8() & 31);
    /* (3.59) les huit têtes, bras baissés, chacune avec sa coiffure */
    for (n = 0; n < 8; ++n) { vram_adr((u16)(P_N_H1 + n) << 4); for (p = p_nh + (u8)(p_hair[n] << 5), q = 0; q < 16; ++q) vram_put(p[q]); }
    gm_st = 5; pod_t = 0;
    scroll_x = 0; scroll_nt = 0;
    fly_x[0] = 0; fly_n[0] = 0; fly_x[1] = 0; fly_n[1] = 0;
    fw_o2 = 0;
    far_call(23, (void *)par_x_f, 0xFFFF);
    vram_adr(0x1FF0); vram_fill(0, 8); vram_fill(0xFF, 8);   /* (3.71) tuile $FF : carré noir (couleur 2), derrière les roues */   /* (3.65) tuiles du ballon et du drapeau */
    if (music_cur != MUS_ANTHEM) music_play(MUS_ANTHEM);   /* (3.64 : avant, MUS_VICTORY ; 3.67 : l'hymne joue depuis le gros plan, sans reprise) */
    sfx_crowd(7);
    ppu_on();
    /* bandes : bus à partir de la ligne 136, rue à partir de la ligne 184 */
    split_l = 135; split_l2 = 47; split_on = 7;   /* (3.65 : mode 7, la caisse du bus rebondit ; avant, mode 4) */
    __asm__("cli");
}

void par_tick(void)
{
    u16 t = pod_t;
    u8 i, x, y, k, a, d;
    if (t >= T_END || (t > 30 && (pad1_new & (PAD_A | PAD_START)))) { bank_call(BANK_NEWS, news_build); return; }

    /* défilement : immeubles 1 px, rue 2 px par trame */
    scroll_x = (u8)t; scroll_nt = (u8)((t >> 8) & 1);
    fly_x[1] = (u8)(t << 1); fly_n[1] = (u8)((t >> 7) & 1);

    /* (3.65) d : rebond de la caisse du bus (bus_dy de la trame suivante,
       armé au même retour de trame que ces tuiles) */
    x = split_l;
    d = (u8)far_call(9, (void *)par_sway, t);
    split_l = x;   /* (3.71) la nouvelle hauteur n'est armée qu'avec ses tuiles (plus bas) : même retour de trame, même si la trame déborde */
    /* le public de la rangée 17 suit les immeubles ; (3.68) il est dans la
       bande du bus, qui commence d lignes plus haut quand le bus monte : son
       dessin est descendu d'autant (le haut : le jaune plein du bas de la
       rangée 16) et son bas passe dans P_C_UNDER (rangée 18, palette du bus :
       3.71, le même jaune doré) ; il ne bouge
       plus avec le bus */
    k = (u8)(-(u8)t & 7);
    if (k != G->sh || d != G->dy) {
        G->sh = k;
        for (y = 0; y < 16; ++y) {
            a = (u8)((y & 7) < d ? (y < 8 ? 0xFF : 0) : p_front[(u8)(y - d)]);
            G->rot[y] = (u8)((a >> k) | (a << (8 - k)));   /* (3.64 : calculé, au lieu de 8 versions) */
        }
        vbuf_raw((u16)P_C_FRONT << 4, G->rot, 16);
    }
    if (d != G->dy) {
        G->dy = d;
        for (y = 0; y < 16; ++y) G->rot[y] = (u8)(y < 8 && y >= d ? 0 : 0xFF);   /* (le bas du public : d lignes jaune doré, couleur 3 ; dessous, la chaussée, couleur 2) */
        vbuf_raw((u16)P_C_UNDER << 4, G->rot, 16);
        k = 0xFF;   /* (3.71) cette trame-là, ni étoile ni public : place du tampon vidéo, les deux tuiles partent ensemble */
    }
    /* roues */
    if (((u8)t & 3) == 1) {
        G->wh ^= 1;
        for (i = 0; i < P_NWH; ++i) {
            a = (u8)(i << 2);
            G->buf[0] = p_wheel[(u8)(a + 2 + G->wh)];
            vbuf_raw((u16)(0x2000 + (u16)(BUS_R + p_wheel[a]) * 32 + BUS_C + p_wheel[(u8)(a + 1)]), G->buf, 1);
        }
    }
    /* (3.59) le public du premier plan agite les bras : huit groupes, chacun
       avec ses propres durées tirées au hasard (bras levés 6 à 13 trames,
       baissés 10 à 41) ; deux tuiles par trame au plus (une les trames des
       roues : place du tampon vidéo), les autres attendent la suivante */
    a = (u8)(k == 0xFF ? 0 : ((u8)t & 3) == 1 ? 1 : 2);
    /* (3.64) une étoile sur trois scintille : éclat, puis simple point (3.71 : t & 7 == 6, jamais une trame où le bus change de hauteur) */
    if (k != 0xFF && ((u8)t & 7) == 6) { vbuf_raw((u16)P_TWINKLE << 4, p_twk + ((u8)t & 8) * 2, 16); a = 1; }
    for (i = 0; i < 8; ++i) {
        if (G->cnt[i]) { --G->cnt[i]; continue; }
        if (!a) continue;
        --a;
        G->hs ^= (u8)(1 << i);
        k = (u8)(G->hs >> i & 1);
        G->cnt[i] = (u8)(k ? 6 + (rand8() & 7) : 10 + (rand8() & 31));
        vbuf_raw((u16)(P_N_H1 + i) << 4, p_nh + (u8)((p_hair[i] * 2 + k) << 4), 16);
    }
    if (((u8)t & 63) == 0 && t) sfx_crowd(5);

    spr_begin();
    /* (3.65) i : rebond de la caisse du bus, suivi par le champion et la coupe */
    i = d;
    a = (u8)((((u8)t >> 3) & 1) + i);
    /* le champion sur l'impériale, la coupe brandie (comme au tour d'honneur) */
    k = (u8)(POSE_VRUN1 + (((u8)t >> 4) & 1));
    /* (3.71) avant couvert, rehaussement arrière, pneus noirs et, en
       simple, morceau de rambarde devant le champion (parx.c) : avant lui
       dans l'OAM, pour passer devant son buste (descendu de 3 pixels) */
    far_call(26, (void *)par_cab_f, i);   /* (4.00 : banque 26) */
    x = oam_i; y = 3;
    if (c_dbl) { spr_person(124, FEET - a, c_pl2[0], 1, k, 1, 1); y = 0; }
    spr_person(100, FEET + y - a, c_pl[0], 1, k, 0, 0);
    /* le bas du corps derrière le panneau de l'impériale (priorité du décor) */
    for (; x != oam_i; x += 4) if (oam_buf[x] >= FEET - 13 - i) oam_buf[(u8)(x + 2)] |= 0x20;   /* (3.64 : rangée des jambes, derrière la rambarde et la caisse ; 3.71 : le buste devant, au-dessus de la main courante) */
    y = (u8)(FEET + y - a - 38);
    spr1(92, y, trophy_tile, 2); spr1(100, y, (u8)(trophy_tile + 1), 2);
    spr1(92, (u8)(y + 8), (u8)(trophy_tile + 2), 2); spr1(100, (u8)(y + 8), (u8)(trophy_tile + 3), 2);
    /* (3.64) les nacelles de la London Eye tournent (gmeye.s) */
    far_call(9, (void *)eye_draw, t);   /* (3.68 : banque 9) */
    /* (3.64) feux d'artifice dans le ciel : trois gerbes toutes les 128 trames */
    fw_red = 1;   /* (3.71 : étincelles rouges, la couleur de l'avant couvert du bus) */
    far_call(20, fw_draw, (u8)(127 - ((u8)t & 127)));
    fw_red = 0;
    /* (3.65) confettis tombés des fenêtres, drapeaux, ballons : en dernier (parxs.s) */
    far_call(9, (void *)par_spr, t);
    spr_end();
    split_l = (u8)(135 - d);   /* (3.71) armée en dernier : si la trame déborde, la hauteur attend ses tuiles (même retour de trame) */
}
