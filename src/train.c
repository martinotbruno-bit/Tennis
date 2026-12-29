/* Royal Martinot — entraînement (CDC 9) : déplacé de extras.c (banque 3,
 * pleine) en banque 20. */
#include <string.h>
#include "game_int.h"
#include "app.h"
#include "rules.h"
#include "court.h"
#include "gfx.h"
#include "audio.h"
#include "assets.h"
#define side_of(t) ((u8)(((t) & 1) ^ sc_swap))
#pragma static-locals(off)          /* (variables locales sur la pile, idem) */

/* Entraînement (CDC 9) */
#pragma bss-name(push, "SAVEDATA")   /* (zone libre après les blocs sauvegardés, comme fly_t : WBSS est pleine ; train_start les initialise) */
static u8 tr_count, tr_alt, tr_got;
#pragma bss-name(pop)

static void tmsg(const char *a, const char *b, u8 t)
{
    center14(msg1, a);
    center14(msg2, b);
    msg_timer = t;
    hud_dirty = 1;
}

static s8 rnd(u8 spread) { return (s8)((s16)(rand8() % (u8)(spread * 2 + 1)) - spread); }

/* tutoriel : consignes et nombre de réussites demandées par étape */
/* (4.01) étapes 5 et 6 : service à la cuillère, coup entre les jambes (sur
   un lob haut lancé derrière le joueur : train_feed) */
static const char * const tut_l1[8] = {
    "FRAPPEZ AVEC A", "AMORTIE :", "LOB :", "VISEZ :", "SERVICE : A", "CUILLÈRE :", "ENTRE JAMBES :", "BRAVO !" };
static const char * const tut_l2[8] = {
    "DANS LE COURT", "B + BAS", "B + HAUT", "CROIX + A", "LANCER+FRAPPER", "A+B AU LANCER", "A+B+BAS REBOND", "TUTORIEL FINI" };
static const u8 tut_need[7] = { 3, 2, 2, 2, 2, 1, 1 };
extern u8 hl_hk[2];   /* (4.01) genre de la dernière frappe ; 5 : entre les jambes (dq.s) */
/* consigne de départ de chaque exercice (EX_TUTORIAL : tut_show) */
static const char ex_star[] = "VISEZ L'ÉTOILE";
static const char * const ex_l1[10] = {
    ex_star, "DÉPLACEMENTS", "RÉGULARITÉ :", "PRÉCISION :", "VOLÉE : JOUEZ", "SERVICE :", "ÉCHANGEZ AVEC", "EXERCICE", "", "PLACEMENT :" };
static const char * const ex_l2[10] = {
    "ZONE : +2 PTS", "COIN À COIN", "SANS FAUTE !", "SEULE LA ZONE", "AVANT REBOND", ex_star, "LE JOUEUR FIXE", "PERSONNALISÉ", "", "BALLE À CÔTÉ" };

static void tut_show(void)
{
    tmsg(tut_l1[tr_step], tut_l2[tr_step], 250);
}

extern u8 hit_hard[2];   /* (3.47) game.c */
void train_start(void)
{
    tr_count = cfg.ex == EX_CUSTOM ? cfg.ex_count : 20;
    tr_alt = 0;
    tr_step = 0;
    tr_got = 0;
    tr_human_serves = (u8)(cfg.ex == EX_SERVE);
    if (cfg.ex == EX_VOLLEY) {
        feed_px_set = 1;
        feed_px = CENTER_X * FP;
        feed_py = (NET_Y + 30) * FP;
    }
    /* consigne de départ (3.71 : tables plutôt qu'un aiguillage, plus court) */
    if (cfg.ex == EX_TUTORIAL) tut_show();
    else tmsg(ex_l1[cfg.ex], ex_l2[cfg.ex], 120);
    tgt_x = 0;
    if (cfg.ex == EX_SERVE) { tgt_x = 92; tgt_y = 100; }
}

/* cibles : 0 fond gauche, 1 fond droit, 2 court gauche, 3 court droit */
static const u8 zone_x[4] = { 94, 154, 94, 154 };
static const u8 zone_y[4] = { 58, 58, 100, 100 };

void train_feed(void)
{
    s16 px = PX(plx[0]);
    s16 tx, ty = BOT_BASE - 28;
    u8 T = 50, side;
    feed_x = (CENTER_X + rnd(20)) * FP;
    feed_y = (TOP_BASE - 4) * FP;
    feed_z = 22 * FP;
    feed_g = 9;
    feed_spin = SPIN_TOP;
    if (cfg.ex != EX_STATIC) ++tr_total;
    tx = CENTER_X + rnd(40);
    switch (cfg.ex) {
    case EX_TARGETS:
    case EX_PRECISION:
        tr_target = (u8)(rand8() & (cfg.ex == EX_TARGETS ? 1 : 3));
        tgt_x = zone_x[tr_target]; tgt_y = zone_y[tr_target];
        break;
    case EX_MOVE:
        tr_alt ^= 1;
        tx = tr_alt ? SGL_L + 12 : SGL_R - 12;
        ty = BOT_BASE - 20;
        T = 46;
        break;
    case EX_STREAK:
        tx = CENTER_X + rnd(30);
        T = 54;
        break;
    case EX_VOLLEY:
        tx = px + rnd(26);
        ty = NET_Y + 30;
        T = 32; feed_g = 4; feed_spin = SPIN_FLAT; feed_z = 16 * FP;
        break;
    case EX_CUSTOM:
        side = cfg.ex_side;
        if (side == 2) side = tr_alt ^= 1;
        else if (side == 3) side = (u8)(rand8() & 1);
        tx = side ? px - 28 : px + 28;        /* 0 coup droit (à droite), 1 revers */
        T = (u8)(cfg.ex_speed == 0 ? 62 : cfg.ex_speed == 1 ? 50 : 38);
        if (cfg.ex_spin == 1) { feed_spin = SPIN_SLICE; feed_g = 5; }
        else if (cfg.ex_spin == 2) { feed_g = 6; T += 22; ty = BOT_BASE - 14; }
        break;
    case EX_TUTORIAL:
        T = 60;
        if (tr_step == 6) { tx = px; ty = BOT_BASE - 18; T = 96; feed_g = 6; last_shot = SH_LOB; }   /* (4.01) lob haut derrière le joueur */
        break;
    case EX_PLACE:   /* (3.47) balles variées : côté, longueur, vitesse, effet */
        tx = px + rnd(36);
        ty = BOT_BASE - 18 - (rand8() & 15);
        T = (u8)(40 + (rand8() & 15));
        if (rand8() & 1) { feed_spin = SPIN_SLICE; feed_g = 5; }
        break;
    }
    if (tx < SGL_L + 6) tx = SGL_L + 6;
    if (tx > SGL_R - 6) tx = SGL_R - 6;
    feed_tx = tx; feed_ty = ty; feed_T = T;
}

static void check_end(void)
{
    if (cfg.ex != EX_STREAK && cfg.ex != EX_TUTORIAL && tr_total >= tr_count) {
        tr_done = 1;
        tgt_x = 0;
        tmsg("EXERCICE", "TERMINÉ !", 200);
    }
}

void train_event(void)
{
    u8 zone;
    hud_dirty = 1;
    if (cfg.ex == EX_TUTORIAL) {
        if ((tr_ev == TEV_LAND_IN && (tr_step == 0 || (tr_step == 1 && last_shot == SH_DROP)
             || (tr_step == 2 && last_shot == SH_LOB) || (tr_step == 3 && last_aim)
             || (tr_step == 6 && hl_hk[0] == 5)))
            || (tr_ev == TEV_SERVE_IN && (tr_step == 4 || (tr_step == 5 && bspin == SPIN_DROP)))) {
            ++tr_score;
            if (++tr_got >= tut_need[tr_step]) {
                tr_got = 0;
                ++tr_step;
                if (tr_step == 4) { tr_human_serves = 1; sc_server = 0; }
                if (tr_step == 6) { tr_human_serves = 0; sc_server = 1; }
                if (tr_step == 7) { tr_done = 1; music_play(MUS_VICTORY); }
                sfx_menu_ok();
            }
            tut_show();
        } else if (tr_ev != TEV_LAND_IN && tr_ev != TEV_SERVE_IN) {
            tut_show();
        }
        if (tr_ev == TEV_SERVE_IN || tr_ev == TEV_SERVE_FAULT) ++tr_total;
        return;
    }
    /* joueur fixe : l'exercice compte les frappes du joueur, pas les balles lancées */
    if (cfg.ex == EX_STATIC && (tr_ev == TEV_LAND_IN || tr_ev == TEV_LAND_OUT || tr_ev == TEV_MISS)) ++tr_total;
    switch (tr_ev) {
    case TEV_LAND_IN:
        if (cfg.ex == EX_STREAK) {
            ++tr_streak;
            if (tr_streak > tr_score) tr_score = tr_streak;
            tmsg("SÉRIE", "", 30);
            msg1[6] = (char)(tr_streak >= 10 ? '0' + tr_streak / 10 : ' ');
            msg1[7] = (char)('0' + tr_streak % 10);
            if (tr_streak >= 50) { tr_done = 1; }
            break;
        }
        if (cfg.ex == EX_PLACE) {   /* (3.47) bien placé : pas une frappe en difficulté (hit_hard, game.c : balle à 3 à 14 px du corps, sans courir ni plonger) */
            if (hit_hard[0] & 1) tmsg("MAL PLACÉ", "", 40);
            else { ++tr_score; tmsg("BIEN PLACÉ +1", "", 40); }
            break;
        }
        if (cfg.ex == EX_TARGETS || cfg.ex == EX_PRECISION) {
            zone = (u8)((ev_x >= CENTER_X ? 1 : 0) | (ev_y >= TOP_SERV + 6 ? 2 : 0));
            if (zone == tr_target) { tr_score += 2; tmsg("CIBLE ! +2", "", 40); sfx_crowd(4); }
            else if (cfg.ex == EX_TARGETS) { ++tr_score; tmsg("BONNE +1", "", 40); }
            else tmsg("HORS ZONE", "", 40);
            break;
        }
        ++tr_score;
        tmsg("BONNE +1", "", 40);
        break;
    case TEV_LAND_OUT:
    case TEV_MISS:
        if (cfg.ex == EX_STREAK) {
            tr_done = 1;
            tmsg("FIN DE SÉRIE", "", 200);
            return;
        }
        tmsg(tr_ev == TEV_MISS ? "MANQUÉ" : "DEHORS", "", 40);
        break;
    case TEV_SERVE_IN:
        ++tr_total;
        ++tr_score;
        /* bonus si le service tombe dans le tiers visé (extérieur ou T) */
        if (ev_x < SGL_L + 18 || ev_x > SGL_R - 18 || (ev_x > CENTER_X - 18 && ev_x < CENTER_X + 18)) {
            ++tr_score; tmsg("ACE ? +2", "", 40);
        } else tmsg("BON +1", "", 40);
        break;
    case TEV_SERVE_FAULT:
        ++tr_total;
        break;
    }
    if (cfg.ex == EX_SERVE) {
        /* étoile : alterne la cible à chaque service selon le côté */
        tgt_x = (u8)(((sc_points[0] ^ 1) & 1) ? 160 : 92);   /* côté du prochain service */
    }
    check_end();
}

/* ---------------------------------------------------------------------- */
/* Filet qui tremble en perspective (déplacé de highlight.c) */
/* ---------------------------------------------------------------------- */
#define BANK_PNET 16
extern const unsigned char * const persp_net[8];
extern u8 net_shake, net_state;
#pragma bss-name(push, "WBSS")
static u8 pn_pos;
u8 pn_buf[17];                  /* (3.97 : aussi tampon de passage du jeu de tuiles 1, extras.c) */
#pragma bss-name(pop)
void pnet_tick(void)
{
    const u8 *p;
    u8 n, k, want = (u8)(net_shake > 6);
    /* (2.98) copie en cours (bit 7 : état copié) et état voulu changé : les
       premières tuiles avaient déjà l'autre dessin ; on recommence toute la
       copie (avant, elles restaient « secouées » pour de bon) */
    if (pn_pos && (u8)(pn_pos >> 7) != want) { pn_pos = 0; net_state = 2; }
    if (want != net_state) {
        u8 b = (u8)(cfg.env == ENV_RAT ? 24 : BANK_PNET);   /* (3.87 : Ratodrome, banque 24) */
        bank_read(BANK_PNET, &p, &persp_net[cfg.env], 2);
        bank_read(b, &n, p, 1);
        k = (u8)(pn_pos & 0x7F);
        while (k < n) {
            const u8 *q = p + 1 + (u16)k * 33;
            bank_read(b, pn_buf, q, 1);
            bank_read(b, pn_buf + 1, q + 1 + (want ? 16 : 0), 16);
            if (!vbuf_raw((u16)pn_buf[0] << 4, pn_buf + 1, 16)) break;   /* budget de la trame : la suite à la suivante */
            ++k;
        }
        if (k >= n) { net_state = want; pn_pos = 0; }
        else pn_pos = (u8)(k | (want << 7));
    }
    /* (le filet revient au repos avant la fin du tremblement) */
    if (net_shake > 1 || net_state == 0) --net_shake;
}

/* ---------------------------------------------------------------------- */
/* Drapeaux des supporters                                  */
/* ---------------------------------------------------------------------- */
extern u8 ola_on, oam_i, hl_mode, cer;
#pragma zpsym("oam_i")
/* (2.79a) selon le lieu, toujours dans le public : stade et salle (public
   partout), club et parc (bancs : rangées 6-7, 12-13, 20-21, 26-27),
   château (balcons : rangées 12-13 et 20-21) */
void __fastcall__ flags_a(u8 k);   /* (3.79) dessin des drapeaux, 16 x 16 px (flaga.s) */
/* chronomètre du match : temps réel (trames de l'écran), hors pause,
   par set ; remis à zéro à l'entrée des joueurs (cer.c) */
extern u16 tm_set[5];
extern u8 tm_last, tm_sub;
static void tm_tick(void)
{
    u8 d = (u8)(frame_cnt - tm_last), fps = (u8)(is_pal ? 50 : 60);
    tm_last = frame_cnt;
    if (paused || cfg.mode != GM_MATCH || sc_over) return;
    tm_sub = (u8)(tm_sub + d);
    while (tm_sub >= fps) { tm_sub = (u8)(tm_sub - fps); ++tm_set[sc_set_no < 5 ? sc_set_no : 4]; }
}
void flags_draw(void)
{
    tm_tick();
    if (cfg.mode != GM_MATCH || cfg.env == ENV_NUDE || cfg.env == ENV_MARGAUX || cfg.env == ENV_RAT || hl_mode) return;   /* (3.87 : pas de drapeaux chez les rats) */
    if (!((u8)(cer - 4) < 7 || ola_on >= 2)) return;     /* (cer 4 à 10 : chaises, assis, retour ; fin du match) */
    flags_a((u8)(cfg.env == ENV_CASTLE ? 2 : (cfg.env == ENV_CLUB || cfg.env == ENV_PARK) ? 1 : 0));
}

/* ---------------------------------------------------------------------- */
/* Médailles du palmarès (déplacé de highlight.c)            */
/* ---------------------------------------------------------------------- */
/* (déplacée de la banque 8, pleine ; appelée par screens.c) */
extern u8 pal_page;
#include "stats.h"
#include "comp.h"
/* page des résultats : une médaille devant chaque meilleur résultat et
   chaque compétition de l'historique terminée sur le podium (1er, 2e, 3e) */
/* (3.38) vitrine des trophées : album.c (banque 4) ; ici, les coupes */
extern u8 sw_alb[33];
void defis_spr(void);
void palmares_sprites(void)
{
    u8 i, t;
    spr_begin();
    if ((u8)(pal_page - 4) < 2) {
        /* une coupe (2 x 2 tuiles, or) devant chaque titre (3.40 : seconde page, titres 9 et 10) */
        for (i = (u8)(pal_page == 5 ? 8 : 0); i < sw_alb[1] && i < (u8)(pal_page == 5 ? 10 : 8); ++i) {
            t = (u8)((7 + (i & 7) * 2) * 8 - 1);
            spr1(18, t, trophy_tile, 0); spr1(26, t, (u8)(trophy_tile + 1), 0);
            spr1(18, (u8)(t + 8), (u8)(trophy_tile + 2), 0); spr1(26, (u8)(t + 8), (u8)(trophy_tile + 3), 0);
        }
    }
    if (pal_page == 3) bank_call(BANK_CHALJ, defis_spr);   /* (3.62) médailles des défis réussis (defis2.c) */
    if (pal_page == 1) {
        for (i = 0; i < NCT; ++i) {
            t = (u8)(i < 5 ? sv.comp_best[i] : sw_best[i - 4]);
            if (t >= 1 && t <= 3) spr1(9, (u8)((6 + i) * 8 - 1), (u8)(ball_base + 8), (u8)(t - 1));
        }
        for (i = 0; i < sv.hist_n && i < 8; ++i) {
            t = sv.hist[i][1];
            if (t >= 1 && t <= 3) spr1(9, (u8)((15 + i) * 8 - 1), (u8)(ball_base + 8), (u8)(t - 1));
        }
    }
    spr_end();
}

/* ---------------------------------------------------------------------- */
/* (déplacé de la banque fixe) message du coup gagnant (game.c) */
extern u8 hit_perf, hit_pass, hit_jump;   /* (last_shot : game_int.h) */
void set_msg(const char *a, const char *b, u8 t);
static /* Nom du coup gagnant affiché au centre du bandeau (15 caractères au plus) */
const char *win_label(u8 shot, u8 pass, u8 jump)
{
    if (hit_perf) return "COUP PARFAIT !";
    if (shot == SH_SMASH) return bspin == SPIN_DROP ? "AMORTIE HAUTE" : jump ? "SMASH SAUTÉ !" : "SMASH !";   /* (smash amorti) */
    if (shot == SH_DROP) return "AMORTIE !";
    if (shot == SH_LOB) return "LOB GAGNANT !";
    if (shot == SH_VOLLEY) return "VOLÉE GAGNANTE";
    if (rally_hits == 2) return "RETOUR GAGNANT";   /* */
    if (pass) return "PASSING !";
    return "COUP GAGNANT !";
}
void win_msg(void) { set_msg(win_label(last_shot, hit_pass, hit_jump), "", 70); }

/* ---------------------------------------------------------------------- */
/* Lignes des statistiques et du palmarès (déplacées de highlight.c) */
/* ---------------------------------------------------------------------- */
extern u8 sp_new;      /* nouveau record de vitesse (stats.c) */
extern u8 st_vmax[2];  /* (highlight.c) */
/* palmarès, rangée 22 (menuart.c) : « RECORD SERVICE  212 KM/H ALEX » */
extern u8 sw_spd[4];
void hl_rec_row(void)
{
    u16 k = (u16)sw_spd[1] + 80;
    char n[7];
    txt_at(3, 22, "RECORD SERVICE");
    if (!sw_spd[1]) { txt_at(22, 22, "---"); return; }
    n[0] = (char)('0' + k / 100); n[1] = (char)('0' + (k / 10) % 10); n[2] = (char)('0' + k % 10); n[3] = 0;
    txt_at(18, 22, n); txt_at(22, 22, "KM/H");
    txt_at(18, 23, "PAR"); team_label(sw_spd[2], 255, n); txt_at(22, 23, n);   /* (2.98 : nom de 5 lettres sur la ligne suivante, plus de débordement en colonne 31) */
}

/* ====================================================================== */
/* Remise du trophée (podium.c, banque 8 pleine) : tribunes de chaque  */
/* côté du court (colonnes 0-1 et 30-31, rangées 8 à 27) ; le public est    */
/* assis pendant les médailles, se lève quand la coupe est brandie et agite */
/* les bras (3.52 : plus de plaque d'argent pour le finaliste) ; confettis aux couleurs du vainqueur et or (podium.c).   */
/* ====================================================================== */
#define T_FAN 0xB1                 /* 2 tuiles du décor ($B1, $B2), libres au podium */
void pod_noracket(void);          /* (podfx.s) : vainqueur sans raquette, copies des joueurs pour leurs sauts */
static const u8 fan_sit[32] = {   /* (sièges rouges : couleur 2 en fond) */
    0x00,0x18,0x18,0x3C,0x7E,0x7E,0x7E,0xFF, 0xFF,0xE7,0xE7,0xFF,0xFF,0xFF,0xFF,0x00,
    0x00,0x0C,0x0C,0x1E,0x3F,0x3F,0x3F,0xFF, 0xFF,0xF3,0xF3,0xFF,0xFF,0xFF,0xFF,0x00 };
static const u8 fan_up[32] = {    /* debout : bras écartés, puis mains jointes */
    0x42,0x24,0x3C,0x18,0x3C,0x3C,0x24,0x24, 0xBD,0xDB,0xC3,0xFF,0xFF,0xFF,0xFF,0xFF,
    0x18,0x24,0x3C,0x18,0x3C,0x3C,0x24,0x24, 0xE7,0xDB,0xC3,0xFF,0xFF,0xFF,0xFF,0xFF };
/* écran du podium (rendu coupé) */
void pod_extra_build(void)
{
    u8 r, i;
    vram_adr((u16)T_FAN << 4);
    for (i = 0; i < 32; ++i) vram_put(fan_sit[i]);
    for (r = 8; r < 28; ++r) {
        i = (u8)(T_FAN + (r & 1));
        vram_adr(NTADR(0, r)); vram_put(i); vram_put((u8)(i ^ 3));     /* ($B1 <-> $B2) */
        vram_adr(NTADR(30, r)); vram_put((u8)(i ^ 3)); vram_put(i);
    }
    pod_noracket();                    /* (3.52) copies des joueurs pour leurs sauts (podfx.s) */
}
/* à chaque trame : t = 0 avant la coupe, puis l'âge de la coupe (cup_t) */
u16 __fastcall__ pod_extra_tick(u16 t)
{
    oam_buf[248] = oam_buf[252] = 0xFF;
    if (t < 24) return 0;
    if (t == 24) sfx_crowd(7);                         /* le public se lève */
    if (t == 24 || (t & 15) == 8)                      /* et agite les bras */
        if (vbuf_raw((u16)T_FAN << 4, fan_up + (((t >> 4) & 1) << 4), 16))
            vbuf_raw((u16)(T_FAN + 1) << 4, fan_up + ((((t >> 4) & 1) ^ 1) << 4), 16);
    return 0;
}

/* Balle de match : bandeau au centre de l'écran (rangées 12 à 17, les
   mêmes que le bandeau de la pause), dessiné d'avance sur l'écran 1 à raison
   d'une rangée par trame, puis montré par deux interruptions de ligne
   (cband_on, crt0.s) : pas d'écran coupé. Il disparaît seul après 1 s, au
   lancer de la balle ou à un appui. Appelé par band_draw (highlight.c) ;
   mp_t : 0 rien, 1 à 7 écriture, puis 8 à 8 + MP_SHOW affiché.
   (3.73) Le même bandeau annonce les balles neuves (nb_pend, extra2.c)
   quand le plan de la ramasseuse n'est pas montré (ralentis coupés ou
   simples) : « BALLES NEUVES », « SERVICE PLUS VIF », jusqu'au service. */
extern u8 band_vis, band_dis, band_hold, hl_flags, mp_t, sc_crit;
#pragma zpsym("band_hold")
#pragma zpsym("hl_flags")
#pragma zpsym("mp_t")
#define MP_ROW  12
#define T_RULE  0xFF            /* (filet du bandeau, highlight.c) */
#define MP_SHOW 60    /* (2.98 : 1 s au lieu de 2) */
u8 nb_pend;           /* (3.73) balles neuves à annoncer au centre */
static u8 mp_nb;      /* bandeau en cours : 1 balles neuves, 0 balle de match */
void mp_tick(void)
{
    static const char t_mp[] = "BALLE DE MATCH";
    u8 i, r;
    char b[32];
    if (!mp_t) {
        if (ms != MS_SERVE || cer || paused || rp_pending) return;
        mp_nb = nb_pend;
        if (!mp_nb && (!(sc_crit & 4) || (hl_flags & 2))) return;
        if (band_hold && !band_dis) return;          /* (bandeau du score attendu ou en attente d'un appui) */
        if (band_vis) { split_stop(); band_vis = 0; }
        band_dis = 1;
        mp_t = 1;
        if (mp_nb) nb_pend = 0;
        else {
            hl_flags |= 2;
            if (msg_timer) { for (r = 0; r < 14 && msg1[r] == t_mp[r]; ++r) ; if (r == 14) msg_timer = 1; }   /* (l'annonce du haut s'efface : le bandeau la remplace ; 3.90 : sans memcmp, place en banque fixe) */
            sfx_hush(); sfx_fw_launch();   /* (3.96) jingle de tension : le public se tait, une note monte (blink.s pour la balle de set) */
        }
    }
    if (mp_t < 8) {
        r = (u8)(mp_t - 1);
        memset(b, 0, 32);
        if (r == 1 || r == 4) { memset(b + 1, T_RULE, 30); }
        else if (mp_nb) { if ((u8)(r - 2) < 2) memcpy(b + 8, r == 2 ? " BALLES NEUVES  " : "SERVICE PLUS VIF", 16); }
        else if (r == 2) memcpy(b + 9, t_mp, 14);
        else if (r == 3) {
            i = (u8)((sc_crit & 1) ? 0 : 1);
            memcpy(b + 11, "POUR ", 5);
            team_label(cfg.chr[i], cfg.doubles ? cfg.chr[i + 2] : 255, b + 16);
        }
        if (r == 6) {                                /* attributs : palette 1 */
            memset(b, 0x55, 16);
            if (!vbuf_raw(0x27C0 + 24, (const u8 *)b, 16)) return;
        } else {
            if (vram_len + 40 > VBUF_MAX) return;
            vbuf_raw((u16)(0x2400 + (MP_ROW + r) * 32), (const u8 *)b, 16);
            vbuf_raw((u16)(0x2400 + (MP_ROW + r) * 32 + 16), (const u8 *)b + 16, 16);
        }
        if (++mp_t == 8) cband_on(47);
        return;
    }
    if (paused || ms != MS_SERVE || ++mp_t >= 8 + MP_SHOW || (pad1_new | pad2_new)) {
        split_stop();
        mp_t = 0;
        return;
    }
    /* rien par-dessus le bandeau (l'arbitre de chaise s'y incrustait) */
    for (i = 0; i < 64; ++i) { r = oam_buf[i * 4]; if (r >= MP_ROW * 8 - 1 && r < (MP_ROW + 6) * 8) oam_buf[i * 4] = 0xFF; }
}

/* ---------------------------------------------------------------------- */
/* Fin de set : pendant que les joueurs vont s'asseoir, le bandeau   */
/* central (comme celui de la balle de match) annonce « 1ER SET » et       */
/* « POUR ALEX 6-4 » ; puis l'écran du set en fondu (cer.c, game.c).       */
/* st_t : 0 rien, 1 à 7 écriture, 8 affiché (remis à 0 par match_resume).   */
/* ---------------------------------------------------------------------- */
u8 st_t;
void st_tick(void)
{
    u8 i, r, n, w, k;
    char b[32];
    if (!st_t) {
        if (band_vis) { split_stop(); band_vis = 0; }
        band_dis = 1;
        st_t = 1;
    }
    if (st_t < 8) {
        r = (u8)(st_t - 1);
        n = 0; while (n < 5 && (sc_hist[n][0] | sc_hist[n][1])) ++n;
        if (!n) n = 1;
        w = (u8)(sc_hist[n - 1][1] > sc_hist[n - 1][0]);
        memset(b, 0, 32);
        if (r == 1 || r == 4) { memset(b + 1, T_RULE, 30); }
        else if (r == 2) {
            b[12] = (char)('0' + n);
            if (n == 1) memcpy(b + 13, "ER SET", 6); else memcpy(b + 13, "E SET", 5);
        } else if (r == 3) {
            memcpy(b, "POUR ", 5);
            team_label(cfg.chr[w], cfg.doubles ? cfg.chr[w + 2] : 255, b + 5);
            for (k = 5; b[k]; ++k) ;
            ++k;
            b[k] = (char)('0' + sc_hist[n - 1][w]); b[k + 1] = '-'; b[k + 2] = (char)('0' + sc_hist[n - 1][w ^ 1]);
            k = (u8)(k + 3); w = (u8)((32 - k) >> 1);   /* (4.00) ligne centrée : « POUR ALEX 4-5 » écrite dès la colonne 0, puis décalée */
            while (k) { --k; b[k + w] = b[k]; b[k] = 0; }
        }
        if (r == 6) {
            memset(b, 0x55, 16);
            if (!vbuf_raw(0x27C0 + 24, (const u8 *)b, 16)) return;
        } else {
            if (vram_len + 40 > VBUF_MAX) return;
            vbuf_raw((u16)(0x2400 + (MP_ROW + r) * 32), (const u8 *)b, 16);
            vbuf_raw((u16)(0x2400 + (MP_ROW + r) * 32 + 16), (const u8 *)b + 16, 16);
        }
        if (++st_t == 8) { cband_on(47); sfx_crowd(4); }
        return;
    }
    /* rien par-dessus le bandeau (comme pour la balle de match) */
    for (i = 0; i < 64; ++i) { r = oam_buf[i * 4]; if (r >= MP_ROW * 8 - 1 && r < (MP_ROW + 6) * 8) oam_buf[i * 4] = 0xFF; }
}

/* ---------------------------------------------------------------------- */
/* Rebond (appelés par ball_bounce, game.c)                          */
extern u8 sc_swap;
#define side_of(t) ((u8)(((t) & 1) ^ sc_swap))
/* Point de contact : le rebond est vu à la fin de la trame, la balle déjà
   passée sous le sol ; elle a touché le sol une fraction t = bz / bvz de
   trame plus tôt (jusqu'à 3-4 px plus loin à pleine vitesse : une balle sur
   la ligne était jugée dehors). Elle y est ramenée avant d'être jugée. */
/* bounce_fix : en assembleur depuis la 3.14 (src/fastmath.s, banque 20) */
/* service dans le bon carré (ligne touchée : bonne) */
u16 __fastcall__ srv_box(u16 unused)
{
    u8 srv_side = side_of(hitter);
    u8 ad = rules_ad_side();
    /* bas+égalité -> carré gauche ; bas+avantage -> droit ; inversé en haut */
    u8 left = (u8)((srv_side == 0) == (ad == 0));
    s16 x = PX(bx), y = PX(by);
    (void)unused;
    if (left) { if (x < IN_SL || x > IN_CR) return 0; }    /* (ligne médiane comprise, rayon de la balle) */
    else      { if (x < IN_CL || x > IN_SR) return 0; }
    if (srv_side == 0) return (u16)(y >= IN_TSRV && y <= NET_Y);
    return (u16)(y >= NET_Y && y <= IN_BSRV);
}

/* (3.77b) statistiques de la fin de set (mode 0) et des résultats (1) :
   tableau des sets (rangées 6 à 9 : en-tête, une ligne par équipe, minutes),
   blocs SERVICE (11 à 16) et JEU (17 à 23), avertissements (24) ; chiffres
   à droite sous chaque nom (colonnes 21 et 27), en or pour l'équipe en tête
   (vainqueur du match, ou du plus de sets) */
extern u8 st_lim[2], st_warn[2], st_sanc[2], st_errors[2], st_forced[2];
#pragma bss-name(push, "BSS")   /* (3.94) */
static u8 sp_g;
#pragma bss-name(pop)
static void sp_num(u8 x, u8 y, u16 v)          /* nombre, dernier chiffre en colonne x */
{
    char n[7];
    u8 i = 5;
    n[5] = 0;
    do { n[--i] = (char)('0' + v % 10); v /= 10; } while (v && i);
    txt_at((u8)(x + i - 4), y, n + i);
}
/* « % » par son code : l'écran des statistiques recharge la police, mais
   gen_assets.py interdit ce signe dans les textes des modules du match */
static const char sp_pc[2] = { 0x25, 0 };
static void sp_gold(u8 t) { txt_off = (u8)(t == sp_g ? 0x40 : 0); }
static void sp_val(u8 y, u8 t, u16 v)
{
    sp_gold(t);
    sp_num((u8)(21 + t * 6), y, v);
    txt_off = 0;
}
static void sp_row(u8 y, const char *l, u8 a, u8 b)
{
    txt_at(2, y, l);
    sp_val(y, 0, a); sp_val(y, 1, b);
}
static void sp_name(u8 x, u8 y, u8 t, u8 right)  /* nom de l'équipe (« AL/MA » en double) */
{
    char b[7];
    team_label(cfg.chr[t], cfg.doubles ? cfg.chr[t + 2] : 255, b);
    sp_gold(t);
    txt_at(right ? (u8)(x + 1 - strlen(b)) : x, y, b);
    txt_off = 0;
}
static void sp_min(u8 x, u8 y, u16 sec)         /* minutes, dernier chiffre en colonne x (« 1H05 » à partir d'une heure) */
{
    u16 m = (sec + 30) / 60;
    char b[5];
    if (m < 60) { sp_num(x, y, m); return; }
    b[0] = (char)('0' + (m / 60) % 10); b[1] = 'H'; m %= 60;
    b[2] = (char)('0' + m / 10); b[3] = (char)('0' + m % 10); b[4] = 0;
    txt_at((u8)(x - 3), y, b);
}
u16 __fastcall__ stats_page_f(u16 mode)
{
    u8 n = 0, i, t, w[2];
    u16 tot = 0, k;
    char b[4];
    while (n < 5 && (sc_hist[n][0] | sc_hist[n][1])) ++n;
    w[0] = w[1] = 0;
    for (i = 0; i < n; ++i) ++w[sc_hist[i][1] > sc_hist[i][0]];
    sp_g = (u8)(mode ? sc_winner : (w[0] != w[1] ? w[1] > w[0] : sc_hist[n - 1][1] > sc_hist[n - 1][0]));
    /* tableau des sets */
    txt_off = 0x40;
    txt_at(4, 6, "SET");
    for (i = 0; i < n; ++i) sp_num((u8)(12 + i * 3), 6, (u16)(i + 1));
    txt_at(25, 6, "MATCH");
    txt_off = 0;
    for (t = 0; t < 2; ++t) {
        sp_name(4, (u8)(7 + t), t, 0);
        sp_gold(t);
        for (i = 0; i < n; ++i) sp_num((u8)(12 + i * 3), (u8)(7 + t), sc_hist[i][t]);
        sp_num(27, (u8)(7 + t), w[t]);
        txt_off = 0;
    }
    txt_at(4, 9, "MIN");
    for (i = 0; i < 5; ++i) { tot += tm_set[i]; if (i < n) sp_min((u8)(12 + i * 3), 9, tm_set[i]); }
    sp_min(28, 9, tot);
    /* SERVICE */
    txt_off = 0x40;
    txt_at(2, 11, "SERVICE");
    txt_at(2, 17, "JEU");
    txt_off = 0;
    sp_name(21, 11, 0, 1); sp_name(27, 11, 1, 1);
    sp_row(12, "ACES", st_aces[0], st_aces[1]);
    sp_row(13, "DOUBLES FAUTES", st_dfaults[0], st_dfaults[1]);
    txt_at(2, 14, "1ÈRES BALLES");
    sp_row(15, "SERVICES CANON", st_canon[0], st_canon[1]);
    if (sp_new & 1) { txt_off = 0x40; txt_at(2, 16, "RECORD KM/H !"); txt_off = 0; }
    else txt_at(2, 16, "SERVICE MAX");
    for (t = 0; t < 2; ++t) {
        if (st_first_tot[t]) { k = (u16)(((u16)st_first_in[t] * 100) / st_first_tot[t]); sp_gold(t); sp_num((u8)(20 + t * 6), 14, k); txt_at((u8)(21 + t * 6), 14, sp_pc); }
        else txt_at((u8)(21 + t * 6), 14, "-");
        if (st_vmax[t]) sp_val(16, t, (u16)st_vmax[t] + 80); else txt_at((u8)(21 + t * 6), 16, "-");
        txt_off = 0;
    }
    /* JEU */
    sp_row(18, "POINTS GAGNÉS", st_points[0], st_points[1]);
    sp_row(19, "COUPS GAGNANTS", st_winners[0], st_winners[1]);
    sp_row(20, "FAUTES DIRECTES", (u8)(st_errors[0] - st_forced[0]), (u8)(st_errors[1] - st_forced[1]));
    sp_row(21, "FAUTES PROVOQ.", st_forced[0], st_forced[1]);
    sp_row(22, "COUPS PARFAITS", st_perf[0], st_perf[1]);
    sp_row(23, "BALLES LIMITES", st_lim[0], st_lim[1]);
    /* (3.40) avertissements et sanctions de l'arbitre, s'il y en a eu */
    if (st_warn[0] | st_warn[1] | st_sanc[0] | st_sanc[1]) {
        txt_at(2, 24, "AVERT./SANCTIONS");
        b[1] = '/'; b[3] = 0;
        for (t = 0; t < 2; ++t) {
            b[0] = (char)('0' + (st_warn[t] > 9 ? 9 : st_warn[t]));
            b[2] = (char)('0' + (st_sanc[t] > 9 ? 9 : st_sanc[t]));
            sp_gold(t); txt_at((u8)(19 + t * 6), 24, b); txt_off = 0;
        }
    }
    if (mode && (sp_new & 2)) { txt_off = 0x40; txt_at(4, 26, " NOUVEAU DÉFI RÉUSSI ! "); txt_off = 0; }   /* (3.95 : au milieu du filet, rangée 26) */   /* (3.62) palmarès, page DEFIS (stats.c) */
    /* filet descendu de la rangée 24 à la 26 : la palette du filet et des
       touches passe aux rangées 26-27, celle du texte aux rangées 24-25
       (moitiés haute et basse des attributs $23F0-$23F7 échangées) */
    for (i = 0; i < 8; ++i) {
        vram_adr(0x23F0 + i);
        t = *(volatile u8 *)0x2007;
        t = *(volatile u8 *)0x2007;
        vram_adr(0x23F0 + i);
        *(volatile u8 *)0x2007 = (u8)((t >> 4) | (t << 4));
    }
    return 0;
}

/* (déplacé de la banque fixe, pleine) feux d'artifice : game.c, podium.c */
static const u8 fw_pop_t2[3] = { 115 + 8, 75 + 8, 35 + 8 };   /* (3.98 : + 8, gerbe déjà ouverte) */
static const u8 fw_px2[3] = { 72, 176, 124 };
static const u8 fw_py2[3] = { 64, 80, 52 };
u8 fw_o2;                                         /* podium : où écrire les étincelles jaunes (0 : à la suite) */
u8 fw_red;                                        /* (3.71) parade : couleur 3 laissée au rouge (avant couvert du bus) */
u16 __fastcall__ fw_draw(u16 t16)
{
    u8 t = (u8)t16, k, d, x, y;
    if (t > 115) return 0;                         /* rien avant le 1er éclatement */
    k = (u8)(t > 75 ? 0 : (t > 35 ? 1 : 2));     /* dernier feu éclaté */
    d = (u8)(fw_pop_t2[k] - t);                   /* trames depuis l'éclatement */
    if (d >= 14 + 8) return 0;
    x = fw_px2[k]; y = (u8)(fw_py2[k]);
    /* étincelles blanches (palette 2) en croix, jaunes (palette 3,
       couleur 3 passée au jaune pendant la fête) en diagonale */
    if (!fw_red && pal_buf[31] != 0x28) { pal_buf[31] = 0x28; pal_dirty = 1; }
    /* (3.98) la gerbe s'ouvre déjà large (d de 8 à 21, éclatement daté
       8 trames plus tôt) : les 8 étincelles ne sont jamais sur la même
       ligne (au plus 5, au lieu de 8 à l'éclatement : plus de 8 sprites
       par ligne avec le reste, d'où le clignotement) */
    spr1((u8)(x - d), y, 3, 2);
    spr1((u8)(x + d), y, 3, 2);
    spr1(x, (u8)(y - d), 3, 2);
    spr1(x, (u8)(y + d), 3, 2);
    if (fw_o2) oam_i = fw_o2;                     /* (podium : entrées libres en fin d'OAM) */
    d = (u8)((d * 3) >> 2);
    spr1((u8)(x - d), (u8)(y - d), 3, 3);
    spr1((u8)(x + d), (u8)(y - d), 3, 3);
    if (fw_o2) return 0;                          /* (podium, 2 seulement, 62-63 sont la plaque du finaliste) */
    spr1((u8)(x - d), (u8)(y + d), 3, 3);
    spr1((u8)(x + d), (u8)(y + d), 3, 3);
    return 0;
}


/* ---------------------------------------------------------------------- */
/* (3.70) Résultats : le tableau se remplit ligne par ligne. res_hide_f,   */
/* rendu coupé, juste avant ppu_on : relit les rangées 5 à 23 de l'écran  */
/* (dans proj_ram, libre hors du match : les tables de perspective sont   */
/* recopiées au début de chaque match) et les efface ; res_show_f, à      */
/* chaque trame : en réécrit une toutes les 4 trames, avec un petit clic   */
/* pour chaque rangée de texte. (3.94f) Puis « NE PAS ÉTEINDRE » devient  */
/* « SAUVEGARDÉ » (a : 2, rangée 28 ; 1, rangée 27, entraînement, où      */
/* res_hide_f(1) ne cache rien : 40 trames d'attente).                    */
/* ---------------------------------------------------------------------- */
#define RS_R0 5
#define RS_R1 26   /* (3.77b : tableau des sets, statistiques, ligne d'information 25) */
#pragma bss-name(push, "BSS")     /* (3.94 : en RAM interne) */
static u8 rs_row, rs_t;
#pragma bss-name(pop)
u16 __fastcall__ res_hide_f(u16 a)
{
    u8 r, c, *p = proj_ram;
    rs_t = 0;
    if (a) { rs_row = RS_R1; return 0; }   /* (3.94f) entraînement : seulement le message de la sauvegarde */
    for (r = RS_R0; r < RS_R1; ++r) {
        vram_adr(NTADR(0, r));
        c = *(volatile u8 *)0x2007;                 /* (première lecture : tampon du PPU ; « (void) » serait supprimé par cc65) */
        for (c = 0; c < 32; ++c) *p++ = *(volatile u8 *)0x2007;
    }
    for (r = RS_R0; r < RS_R1; ++r) { vram_adr(NTADR(0, r)); for (c = 0; c < 32; ++c) *(volatile u8 *)0x2007 = 0; }
    rs_row = RS_R0;
    return 0;
}
u16 __fastcall__ res_show_f(u16 a)
{
    const u8 *p;
    u8 c;
    if (rs_row == RS_R1) {   /* (3.94f) tableau rempli : la sauvegarde est faite */
        if (++rs_t < 40) return 0;
        if (a) vbuf_text(7, (u8)(a == 1 ? 27 : 26), "   SAUVEGARDÉ    ", 17);   /* (3.95 : match, au milieu du filet de la rangée 26 ; la 28 est rognée sur mini NES) */
        ++rs_row;
        return 0;
    }
    if (rs_row > RS_R1 || (++rs_t & 3)) return 0;
    p = proj_ram + (u16)(rs_row - RS_R0) * 32;
    if (!vbuf_raw(NTADR(0, rs_row), p, 32)) { --rs_t; return 0; }   /* (tampon plein : à la trame suivante) */
    for (c = 0; c < 32; ++c) if (p[c]) { sfx_menu_move(); break; }
    ++rs_row;
    return 0;
}
