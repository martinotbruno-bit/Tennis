/* Royal Martinot — choix du coup (banque 13), appelé par do_hit (banque 0)
 * via bank_call. Voir le commentaire de shot_select. */
#include "game_int.h"
#include "app.h"
#include "rules.h"
#include "court.h"
#include "gfx.h"
#include "audio.h"

extern u8 tired, pl_jump[4];
/* ---------------------------------------------------------------------- */
/* Choix du coup (déplacé de do_hit, banque 0).
 * Entrées : sh_p (joueur), sh_pad (directions, HAUT/BAS relatifs au joueur),
 * sh_btn (PAD_A / PAD_B), sh_power (charge 0..32), sh_spread, sh_dx (balle -
 * joueur, px). Sorties : sh_depth, sh_speed, sh_grav, sh_spread, sh_short
 * (viser l'angle court comme le croisé court), bspin, last_shot, hit_jump,
 * hit_perf.
 *  - smash : balle prise avant le rebond à plus de 24 px de haut (au-dessus
 *    de la tête) ; sauté au-delà de 40 px. A : smash à plat, HAUT vers la
 *    ligne de fond, BAS dans l'angle court ; B : smash coupé, B + BAS smash
 *    amorti. La charge ajoute de la vitesse (jusqu'à + 16) et de l'écart ;
 *  - volée : les choix du joueur sont gardés, raccourcis (profondeur - 10)
 *    et bridés (vitesse 42 au plus) ; la volée à plat bien chargée passe
 *    jusqu'à 52 ; l'amortie volée meurt encore plus près du filet. */
/* ---------------------------------------------------------------------- */
#pragma bss-name(push, "WBSS")
u8 sh_p, sh_pad, sh_btn, sh_power, sh_spread, sh_speed, sh_grav, sh_short;
s16 sh_depth, sh_dx;
#pragma bss-name(pop)
extern u8 hit_jump;
s16 iabs(s16 v);

/* ---------------------------------------------------------------------- */
/* Frappe parfaite et messages de timing de l'entraînement (déplacés de la */
/* banque fixe, gamefix.c, place pour les nouvelles poses)  */
/* ---------------------------------------------------------------------- */
#define PXU(v) ((u8)(((u16)(v) << 2) >> 8))      /* pixels, valeur positive */
extern u8 st_perf[2], st_ptry[2], swing_early, perf_t, perf_x, perf_y;
void set_msg(const char *a, const char *b, u8 t);   /* banque fixe */
extern u8 car_acc;            /* carrière : précision (career.c) */
/* (3.02) timing_msg et serve_fb : banque 29 (play2.c), place pour les coups */
u16 __fastcall__ timing_f(u16 a);   /* early | (n << 8) */
#define timing_msg(e, n) far_call(BANK_PICK, (void *)timing_f, (u16)((e) | ((u16)(n) << 8)))
extern u8 dive_t[4];   /* (3.72) frappe en plongeon : un sauvetage, jamais parfaite */
u8 perfect_hit(u8 p, s16 dx)
{
    u8 t = (u8)(p & 1), r = 0;
    if (bounces == 0 || dive_t[p] || (last_shot != SH_DRIVE && last_shot != SH_FLAT && last_shot != SH_SLICE && last_shot != SH_SHORT && last_shot != SH_LOB)) return 0;
    if (cfg.ctrl[p] != CTRL_CPU) ++st_ptry[t];
    /* balle à côté du corps : ni collée (< 5 px), ni en extension (> 14 px) ;
       la frappe part dès que la balle entre dans la zone, sa position en
       profondeur n'est donc pas un critère */
    if (dx < 0) dx = -dx;
    if (dx < 6 || dx > 13) return 0;     /* (3.45 : message dans shot_select ; 3.71 : 6 à 13 px, avant 5 à 14 : un peu moins fréquente) */
    if (cfg.ctrl[p] == CTRL_CPU) {
        /* CPU : Expert de temps en temps, Normal rarement, Facile jamais */
        if (cfg.level[p] >= 2) r = (u8)(rand8() < 32);   /* (3.71 : 40 -> 32, 10 -> 8, comme la zone plus étroite) */
        else if (cfg.level[p] == 1) r = (u8)(rand8() < 8);
    } else {
        /* bouton relâché 0 à 2 trames avant l'arrivée : 3 premières trames du
           geste (pl_timer 14, 13, 12) */
        r = (u8)(swing_early >= 12);
        if (cfg.mode == GM_TRAIN) {
            if (r) set_msg("COUP PARFAIT !", "", 45);
            else if (!swing_early) set_msg("DÉCLENCHEZ LE", "COUP AVANT", 45);   /* (3.72 : « RELÂCHEZ » : pas de Â en match) */
            else timing_msg(1, (u8)(12 - swing_early));
        }
    }
    if (r) {
        ++st_perf[t];
        /* éclat au bout de la raquette, hors du sprite du joueur (sinon il
           passe derrière lui) : à droite ou à gauche selon le côté de la balle */
        perf_t = 12;
        perf_x = (u8)(PXU(plx[p]) + (PX(bx) < PX(plx[p]) ? -16 : 8));
        perf_y = (u8)(PXU(ply[p]) - 22);
    }
    return r;
}


extern u8 hit_margin;              /* game.c : angle des coups le long des lignes */
#define RESC_R 16                   /* sauvetage : écart de longueur, de base */
#define RESC_W 6                    /* et de largeur */
extern u8 dive_t[4], pl_run[4];
#pragma bss-name(push, "ZEROPAGE")
static s8 de;                       /* sauvetage : longueur mal dosée, plutôt trop longue */
#pragma bss-name(pop)
#pragma zpsym("de")
void shot_select(void)
{
    u8 p = sh_p, pad = sh_pad, power = sh_power, spread = sh_spread, speed, grav, T, fb, jam;
    /* coup selon la hauteur de la balle : avant le rebond, smash
       au-dessus de 24 px (sauté au-dessus de 40), volée en dessous ; après
       le rebond, une balle haute (lob qui retombe, au-dessus de 30 px) se
       smashe aussi, sans sauter, avec A (avec B, le lob ou l'amortie demandés
       restent possibles) */
    u8 smash = (u8)(bounces ? (bz > 30 * FP && sh_btn != PAD_B && last_shot == SH_LOB) : bz > 24 * FP);   /* (après le rebond, seulement un lob qui retombe ; last_shot : coup reçu) */
    u8 volley = (u8)(bounces == 0), flat = 0;
    s16 depth;
    /* (3.45) placement : la balle passe à côté du corps, de 5 à 14 px :
       aucune pénalité. Collée au corps (moins de 5 px), frappe étriquée :
       + 2, ou + 4 et un huitième de vitesse en moins sous 3 px. En
       extension (au-delà de 14 px, portée 22), l'écart croît avec la
       distance : + 3 à + 10 (+ 8 partout avant). Frappe en course
       (pl_run, vitesse récente, game.c : le joueur courait encore vite
       juste avant ; armer ralentit, armer tôt l'évite) : + 1 à + 3. Mêmes règles pour l'ordinateur ; la frappe parfaite
       reste précise. */
    T = (u8)iabs(sh_dx); fb = 0; jam = 0;
    if (smash) T = 9;                                    /* (3.46) smash : balle au-dessus de la tête, ni collée ni en extension */
    if (T < 5) { fb = 1; jam = (u8)(T < 3); spread += jam ? 4 : 2; }
    else if (T > 14) { fb = 2; spread += T > 22 ? 10 : (u8)(T - 12); }
    if (!dive_t[p] && !smash && pl_run[p] > 43) { T = (u8)((pl_run[p] - 36) >> 3); if (T > 2) T = 2; spread += T; if (!fb && T >= 2) fb = 3; }
    /* lob de sauvetage (frappe en plongeon) : risqué, d'autant plus
       que le joueur est loin du filet ; souvent trop long, parfois large
       (le lob décidé, lui, ne change pas) */
    de = 0;
    if (dive_t[p]) {
        T = (u8)(iabs(PX(ply[p]) - NET_Y) >> 2);          /* 0 au filet, 21 du fond */
        spread = (u8)(spread + RESC_W + T);
        T = (u8)(RESC_R + (T << 2));                      /* écart de longueur : de -1/4 à +3/4 */
        de = (s8)(rand8() % T - (T >> 2));
    }
    sh_short = 0;
    bspin = SPIN_FLAT;
    hit_jump = (u8)(!bounces && bz > 40 * FP);   /* (balle haute après le rebond : frappée sans sauter) */
    if (hit_jump) pl_jump[p] = 22;          /* le joueur saute, frappe en l'air et retombe (3.49b : 22 trames, montée, sommet, retombée ; mdrawa.s jump_h) */
    if (smash) {
        last_shot = SH_SMASH;
        if (sh_btn == PAD_B) {
            if (pad & PAD_DOWN) { depth = 24; speed = 44; grav = 8; bspin = SPIN_DROP; spread += 6; }   /* smash amorti */
            else { depth = 52; speed = 58; grav = 8; bspin = SPIN_SLICE; spread += 4; }                 /* smash coupé */
        } else {
            depth = 62; speed = 80; grav = 10; spread += 4;
            if (hit_jump) { depth = 56; speed = 96; grav = 12; spread += 4; }
            /* (3.94e) smash de loin (au-delà de 52 px du filet, la ligne de service
               est à 45) : le lob a obligé à reculer, le smash est moins appuyé
               et plus risqué (le lob se smashait trop facilement du milieu du court) */
            else if ((u8)iabs(PX(ply[p]) - NET_Y) > 52) { speed = 58; spread += 6; }
            if (pad & PAD_UP) { depth += 12; spread += 2; }          /* vers la ligne de fond */
            else if (pad & PAD_DOWN) { depth = 34; sh_short = 1; spread += 2; hit_margin = 8; }   /* angle court */
            speed = (u8)(speed + (power >> 1));                      /* armé : plus fort... */
            spread = (u8)(spread + (power >> 2));                    /* ...et plus risqué */
        }
        /* (2.90 : plus de clameur à l'impact du smash : une seule, au point gagné) */
    } else if (sh_btn == PAD_B && (pad & PAD_UP)) {        /* lob */
        /* longueur selon l'armé (relâché vite : lob court,
           smashable ; bouton tenu : près de la ligne de fond, risque de
           faute) ; trajectoire selon la position : du fond, lob défensif
           très haut et lent ; de l'intérieur du court, lob d'attaque plus
           bas et plus vif */
        T = (u8)(power > 22 ? 22 : power);
        depth = (s16)(60 + T);
        T = (u8)iabs(PX(ply[p]) - NET_Y);
        speed = (u8)(T >= 80 ? 19 : T < 60 ? 31 : 24);
        grav = 6; bspin = SPIN_TOP; last_shot = SH_LOB;   /* (rebond plafonné : lob_cap, gamefix.c) */
    } else if (sh_btn == PAD_B && (pad & PAD_DOWN)) {      /* amortie */
        /* amortie : trajectoire basse et vive juste au-dessus du filet, puis la
           balle « meurt » au rebond (effet SPIN_DROP) ; plus elle est jouée
           loin du filet, plus elle est imprécise et risque de rester trop
           courte (filet) : jamais un point garanti */
        T = (u8)(iabs(PX(by) - NET_Y) >> 3);
        depth = (s16)(22 - T); speed = 40; grav = 5; bspin = SPIN_DROP; spread += T; last_shot = SH_DROP;
    } else if (sh_btn == PAD_B) {                          /* coupé */
        /* (3.02) armé : plus long et plus vif, il fuse bas (rebond coupé) ;
           l'armé ajoute deux fois moins d'imprécision */
        T = (u8)(power > 24 ? 24 : power);
        depth = (s16)(66 + (T >> 1)); speed = (u8)(36 + (T / 3)); grav = 5; bspin = SPIN_SLICE; last_shot = SH_SLICE;   /* (gravité 5, 4 avant la passe plus haut au-dessus du filet) */
        power = (u8)(T >> 1);
    } else if (pad & PAD_UP) {                             /* à plat : tendue, rapide, risquée */
        depth = 78; speed = (u8)(54 + power); grav = 4; spread += 7; last_shot = SH_FLAT; flat = 1;
    } else if (pad & PAD_DOWN) {                           /* croisé court : en angle, carré de service */
        /* l'armé ferme l'angle (relâché vite : 14 px de la
           ligne de côté, prudent ; bouton tenu : 6 px, dur à rattraper mais
           risqué) plutôt que d'accélérer ; il ajoute peu d'imprécision */
        T = (u8)(power > 24 ? 24 : power);
        depth = 30; speed = (u8)(34 + (T >> 2)); grav = 9; bspin = SPIN_TOP; spread += 3; last_shot = SH_SHORT;
        hit_margin = (u8)(14 - T / 3);
        power = (u8)(T >> 1);
    } else {                                               /* lifté */
        /* relâché aussitôt, lifté plus court et sûr ; armé,
           plus de lift (trajectoire plus bombée, rebond plus haut) */
        depth = power < 4 ? 62 : 70; speed = (u8)(40 + power); grav = (u8)(7 + (power >> 3)); bspin = SPIN_TOP; last_shot = SH_DRIVE;
    }
    if (volley && !smash) {
        if (last_shot == SH_DROP) depth = (s16)(depth - 6);      /* volée de toucher : meurt près du filet */
        else if (last_shot == SH_SHORT) depth = (s16)(depth - 2); /* volée croisée courte : franche, en angle */
        else depth = (s16)(depth - 10);
        T = (u8)(flat && power >= 16 ? 56 : last_shot == SH_SHORT ? 48 : 42 + (power >> 1));   /* volée à plat appuyée, volée croisée, (3.02) volée armée : plus vives */
        if (speed > T) speed = T;
        if (power >= 12 && (pad & (PAD_LEFT | PAD_RIGHT))) { depth = (s16)(depth - 8); hit_margin = 6; }   /* (3.02) volée armée dirigée : courte et en angle */
        if (last_shot == SH_DRIVE || last_shot == SH_FLAT) last_shot = SH_VOLLEY;
    }
    /* frappe parfaite (lifté, à plat, coupé, croisé court, lob ; banque fixe) :
       +37,5 % de vitesse, presque sans écart */
    if (jam) speed = (u8)(speed - (speed >> 3));   /* frappe étriquée : moins de vitesse */
    hit_perf = perfect_hit(p, sh_dx);
    /* entraînement : ce qui a coûté de la précision (le placement passe
       avant le message de timing) */
    if (fb && !hit_perf && cfg.mode == GM_TRAIN && cfg.ctrl[p] != CTRL_CPU)
        set_msg(fb == 3 ? "EN COURSE" : "BALLE TROP", fb == 1 ? "PRÈS DU CORPS" : fb == 2 ? "LOIN DU CORPS" : "ARMEZ PLUS TÔT", 45);
    if (hit_perf && last_shot == SH_LOB) { depth += 4; spread = 1; power = 0; }   /* lob parfait : précis, profond */
    else if (hit_perf) { speed = (u8)(speed + (speed >> 2) + (speed >> 3) + (speed >> 4)); spread = 1; power = 0; }   /* (3.71 : +44 %, avant +37,5 % ; profondeur et angle : do_hit, game.c) */
    /* fatigue (long échange) : faute de jambes, on frappe plus fort pour
       conclure, mais moins précis : jusqu'à +23 % de vitesse et + 5 d'écart
       (tired 0..10) ; la frappe parfaite reste précise */
    else if (tired) { speed = (u8)(speed + (u8)(((u16)speed * (u8)(tired * 3)) >> 7)); spread = (u8)(spread + (tired >> 1)); }
    sh_power = power;
    if (p == 0 && car_acc) spread = spread > car_acc ? (u8)(spread - car_acc) : 0;   /* carrière : précision */
    sh_depth = depth + de; sh_speed = speed; sh_grav = grav; sh_spread = spread;
}

/* ---------------------------------------------------------------------- */
/* Plongeon, appelé par le moteur (banque 0) via bank_call.
 * Entrées : sh_p (joueur), sh_pad (0 : joueur humain, au lâcher du bouton ;
 * $FF : joueur de l'ordinateur). Sortie : sh_short = 1 si le plongeon part.
 * La balle est suivie trame par trame jusqu'à ce qu'elle soit frappable en
 * profondeur (comme can_hit) : écart d (px) et nombre de trames n. La
 * frappe est possible pendant l'élan, le vol et 3 trames au sol (12 trames). Le plongeon (poses.s) avance de 3 px par
 * trame après 2 trames d'élan, jusqu'à 18 px : la raquette atteint alors
 * 24 + 3 (n - 2) px, 42 au plus.
 *  - humain : au lâcher du bouton (la frappe), sans direction à tenir :
 *    s'il est bien placé, frappe normale ; si la balle passera trop loin
 *    sur le côté (au-delà de sa portée, 45 px au plus) et arrive dans 12
 *    trames au plus, il plonge ;
 *  - ordinateur : jamais sur une balle qui va sortir ; il plonge quand il
 *    n'arriverait pas à temps en courant
 *    (course en diagonale, partie en retard : 3/4 de sa vitesse), mais
 *    assez tôt pour toucher la balle ; souvent en Expert, parfois en
 *    Normal, rarement en Facile. */
/* ---------------------------------------------------------------------- */
extern u8 dive_t[4], dive_f[4], pl_state[4], pl_moving[4];
#pragma static-locals(off)          /* RAM interne pleine : variables sur la pile */
extern u8 srv_canon, dive_canon;
extern u8 ai_tick;
#pragma zpsym("ai_tick")
/* void dive_try(void) : en assembleur depuis la 3.14 (src/fastmath.s,
   banque 13), même comportement au bit près */
#pragma static-locals(on)
