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
 * À deux (HUMAINS 2) : le joueur 2 a son propre dossier (sw_c2 : points,
 * contrôle, titres, meilleur rang ; seasend.c), même étape et même année ;
 * chacun est classé parmi les personnages et l'autre joueur. Bit 8 de
 * l'opération : le joueur 2.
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

extern u8 sw_car[12], sw_c2[5];
#define O_COMP   11
#define O_SURF   6
#define O_CAREER 25

/* (calendrier : seasend.c, sea_cal_f, banque 4 ; noms des mois : seamenu.c) */
/* rang de départ des personnages (0 : hors classement) : celui de la fiche */
static const u8 ch_rank[NCHARS] = { 3, 1, 5, 2, 8, 6, 4, 7, 11, 9, 14, 10, 12, 13, 15, 16, 0, 18, 17, 0, 0 };

#define STOP() ((u8)((sw_car[8] >> 1) & 7))
#define YEAR() ((u8)(sw_car[8] >> 4))

u8 sea_sc[NCHARS];              /* (3.94b : lu par seapage.c, op 11) */
#define sc sea_sc
/* score des personnages (fill) : 4 x rang + dérive, petit = mieux ; 0 hors classement */
static u8 i_, k_, h_, riv_, ms_, om_, w_;
static s8 d_;

static void sum(void)
{
    u8 c = 0x3B;
    for (i_ = 0; i_ < 11; ++i_) c = (u8)(((c << 1) | (c >> 7)) ^ sw_car[i_]);
    sw_car[11] = c;
}
/* dossier du joueur w : J1 sw_car[1..2] points, [4] titres, [5] meilleur ;
   J2 au même décalage depuis sw_c2 - 1 ([3] : son contrôle) */
static u8 *rec(u8 w) { return w ? sw_c2 - 1 : sw_car; }
static u16 pts_w(u8 w) { u8 *b = rec(w); return (u16)(b[1] | (b[2] << 8)); }
#define pts() pts_w(w_)
static u8 c2_sum(void) { return (u8)(sw_c2[0] ^ (sw_c2[1] << 1) ^ sw_c2[3] ^ (sw_c2[4] << 2) ^ 0xA7); }
/* rang de carrière de p points : 1 + 59 400 / (600 + p) */
static u16 rank_of(u16 p) { return (u16)(1 + 59400U / (600U + (p > 64000U ? 64000U : p))); }
static u8 msv(u16 p) { u16 r = rank_of(p); return (u8)((r > 55 ? 55 : r) * 4 + 18); }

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
    ms_ = msv(p);
    k_ = (u8)(om_ < ms_); riv_ = 0;   /* (l'autre joueur, s'il est devant) */
    for (c = 0; c < NCHARS; ++c) {
        if (!(h_ = sc[c])) continue;
        if (h_ < ms_) { ++k_; if (h_ >= b) { b = h_; riv_ = c; } }
        if (h_ < lo) { lo = h_; top = c; }
    }
    if (!b) riv_ = top;
    if (c_nh > 1 && om_ < ms_ && om_ >= b) riv_ = 0xFE;   /* (à deux : l'autre joueur, s'il est juste devant) */
    if (k_ < 18) return (u16)(k_ + 1);
    return r < 19 ? 19 : r;
}

/* op 2 : rang du joueur ; 3 : son rival ; 4 : saison qui vient de
   s'achever : rang final (0 sinon) ; 7 : rang après l'étape en cours ;
   9 : contrôle des dossiers ; $80 + c : rang vivant du personnage c (0 :
   hors classement ; $C0 + c : le même sans recalculer les scores) ; + $100 :
   le joueur 2. (Calendrier, ops 0, 5, 6, 8, 10 :
   sea_cal_f, seasend.c.) */
u16 __fastcall__ sea_f(u16 op)
{
    u8 s = STOP(), y = YEAR(), o = (u8)op;
    if (o == 9) { sum(); sw_c2[2] = c2_sum(); return 0; }   /* (avant le contrôle : seasend.c vient d'écrire) */
    if (sw_c2[2] != c2_sum()) { sw_c2[0] = sw_c2[1] = sw_c2[3] = sw_c2[4] = 0; sw_c2[2] = c2_sum(); }   /* (dossier du joueur 2 neuf ou abîmé) */
    w_ = (u8)(op >> 8);
    om_ = msv(pts_w((u8)(w_ ^ 1)));
    if (o == 11) { fill(y, s); return 0; }   /* (seapage.c : sea_sc rempli) */
    if (o == 7) { fill(y, (u8)(s + 1)); return rank_p(pts()); }
    if (o == 4) { if (s || !y) return 0; om_ = msv((u16)(pts_w((u8)(w_ ^ 1)) << 1)); fill((u8)(y - 1), 8); return rank_p((u16)(pts() << 1)); }   /* (avant la division par 2) */
    if (!(o & 0x40)) fill(y, s);   /* ($C0 + c : scores déjà calculés, seapage.c) */
    if (o & 0x80) {
        o &= 0x3F;
        rank_p(pts());              /* (ms_ : score du joueur ; avant h_, que rank_p emploie) */
        if (!(h_ = sc[o])) return 0;
        for (k_ = (u8)(1 + (ms_ < h_) + (om_ < h_)), i_ = 0; i_ < NCHARS; ++i_) if (sc[i_] && sc[i_] < h_) ++k_;
        return k_;
    }
    op = rank_p(pts());
    return o == 3 ? riv_ : op;
}

