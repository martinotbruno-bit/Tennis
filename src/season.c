/* Royal Martinot — (3.94) saison mondiale, banque 2.
 *
 * Le mode SAISON MONDIALE remplace la carrière (même bloc sauvegardé,
 * sw_car : points, compétitions, titres, meilleur classement) et le type de
 * compétition SAISON. Une année de 8 étapes, de janvier à septembre : le
 * calendrier impose la compétition et la surface ; un OPEN rapporte les
 * points d'origine, un MASTERS le double, un CHELEM le quadruple.
 *
 * Classement mondial vivant : les 18 personnages classés partent de points
 * fixés par leur rang (même échelle que la carrière : 1 + 59 400 / (600 +
 * points)) et en gagnent ou en perdent à chaque étape jouée (tirage
 * déterministe : année, étape, personnage — rien à sauvegarder). Le joueur
 * se place parmi eux selon ses points ; le rival est le personnage classé
 * juste devant lui (ou juste derrière s'il est 1er). À la fin de l'année,
 * bilan, puis saison suivante : les points sont divisés par 2.
 *
 * Étape et année : sw_car[8], bit 0 l'option (mode), bits 1-3 l'étape,
 * bits 4-7 l'année (saison 1 à 16). Variables locales dans la zone des
 * menus (MENUBUF : la RAM cartouche est pleine ; jamais pendant un match). */
#include "app.h"
#include "gfx.h"
#include "game.h"
#include "comp.h"
#include "stats.h"
#include "game_int.h"

#pragma static-locals(on)
#pragma bss-name(push, "MENUBUF")   /* (variables locales : zone des menus, libre hors du match) */

extern u8 sw_car[12];
#define O_COMP   11
#define O_SURF   6
#define O_CAREER 25

/* calendrier : compétition, surface, catégorie (1 OPEN, 2 MASTERS, 4 CHELEM) */
static const u8 cal_t[8] = { CT_KO, CT_KO, CT_GROUPS, CT_KO, CT_KO, CT_KO, CT_LEAGUE, CT_KO };
static const u8 cal_s[8] = { 2, 3, 2, 0, 0, 1, 2, 2 };
static const u8 cal_c[8] = { 4, 1, 2, 1, 4, 4, 2, 4 };
/* (noms des mois et des catégories : seatxt.c, banque 2) */
/* rang de départ des personnages (0 : hors classement) : celui de la fiche */
static const u8 ch_rank[NCHARS] = { 3, 1, 5, 2, 8, 6, 4, 7, 11, 9, 14, 10, 12, 13, 15, 16, 0, 18, 17, 0, 0 };

#define STOP() ((u8)((sw_car[8] >> 1) & 7))
#define YEAR() ((u8)(sw_car[8] >> 4))

static u8 sc[NCHARS];           /* score des personnages (fill) : 4 x rang + dérive, petit = mieux ; 0 hors classement */
static u8 i_, k_, h_, riv_, ms_;
static s8 d_;

static void sum(void)
{
    u8 c = 0x3B;
    for (i_ = 0; i_ < 11; ++i_) c = (u8)(((c << 1) | (c >> 7)) ^ sw_car[i_]);
    sw_car[11] = c;
}
static u16 pts(void) { return (u16)(sw_car[1] | (sw_car[2] << 8)); }
/* rang de carrière de p points : 1 + 59 400 / (600 + p) */
static u16 rank_of(u16 p) { return (u16)(1 + 59400U / (600U + (p > 64000U ? 64000U : p))); }

/* scores des personnages après les étapes 0 .. n-1 de l'année y : chaque
   étape, -2 à +2 (au plus 8 dans un sens : deux rangs) */
static void fill(u8 y, u8 n)
{
    u8 c, s;
    for (c = 0; c < NCHARS; ++c) {
        sc[c] = 0;
        if (!ch_rank[c]) continue;
        d_ = 0;
        for (s = 0; s < n; ++s) {
            h_ = (u8)(y * 37 + s * 11 + c * 29 + 0x5A);
            h_ ^= (u8)(h_ << 3); h_ ^= (u8)(h_ >> 5); h_ = (u8)(h_ * 13 + c);
            d_ = (s8)(d_ + (s8)(h_ % 5) - 2);
        }
        if (d_ > 8) d_ = 8;
        if (d_ < -8) d_ = -8;
        sc[c] = (u8)(ch_rank[c] * 4 + 16 + d_);
    }
}
/* rang de p points parmi les personnages (après fill) ; riv_ : le rival
   (juste devant ; le 2e si le joueur est 1er) */
static u16 rank_p(u16 p)
{
    u8 c, b = 0, lo = 0xFF, top = 0;
    u16 r = rank_of(p);
    ms_ = (u8)((r > 55 ? 55 : r) * 4 + 18);
    k_ = 0; riv_ = 0;
    for (c = 0; c < NCHARS; ++c) {
        if (!(h_ = sc[c])) continue;
        if (h_ < ms_) { ++k_; if (h_ >= b) { b = h_; riv_ = c; } }
        if (h_ < lo) { lo = h_; top = c; }
    }
    if (!k_) riv_ = top;
    if (k_ < 18) return (u16)(k_ + 1);
    return r < 19 ? 19 : r;
}

/* op 0 : l'étape impose compétition et surface ; 1 : texte de la ligne
   (« MAI : CHELEM », comp_l2) ; 2 : rang du joueur ; 3 : son rival ;
   4 : saison qui vient de s'achever : rang final (0 sinon), rival dans
   riv ; 5 : numéro de la saison ; 6 : étape ; 7 : rang après l'étape en
   cours ; 8 : sa catégorie ; 9 : contrôle du bloc ; $80 + c : rang vivant du
   personnage c (0 : hors classement) */
u16 __fastcall__ sea_f(u16 op)
{
    u8 s = STOP(), y = YEAR(), o = (u8)op;
    if (o == 0) { opt_val[O_COMP] = cal_t[s]; opt_val[O_SURF] = cal_s[s]; return 0; }
    if (o == 5) return (u16)(y + 1);
    if (o == 8) return cal_c[s];
    if (o == 9) { sum(); return 0; }
    if (o == 7) { fill(y, (u8)(s + 1)); return rank_p(pts()); }
    if (o == 6) return s;
    if (o == 4) { if (s || !y) return 0; fill((u8)(y - 1), 8); return rank_p((u16)(pts() << 1)); }   /* (avant la division par 2) */
    fill(y, s);
    if (o & 0x80) {
        o &= 0x7F;
        rank_p(pts());              /* (ms_ : score du joueur ; avant h_, que rank_p emploie) */
        if (!(h_ = sc[o])) return 0;
        for (k_ = 1, i_ = 0; i_ < NCHARS; ++i_) if (sc[i_] && sc[i_] < h_) ++k_;
        return ms_ < h_ ? k_ + 1 : k_;
    }
    op = rank_p(pts());
    return o == 3 ? riv_ : op;
}

