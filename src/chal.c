/* Royal Martinot — (3.41) le juge de ligne et la contestation à la vidéo
   (banque 24).
   ----------------------------------------------------------------------
   Seulement avec l'option RALENTIS à NON (avec les ralentis, le zoom sur la
   trace montre déjà la balle : ni erreur du juge, ni contestation).
   Le juge de ligne se trompe parfois : une balle bonne tout près d'une
   ligne (qui la touche ou tombe à moins d'un pixel, 14 cm : 3.47, judge_near,
   game.c ; avant, jusqu'à 28 cm) est annoncée DEHORS une fois sur six
   (jamais avec l'option INCIDENTS à NON). Après un DEHORS serré (balle
   limite : dehors de 30 cm au plus, ou en réalité bonne), l'équipe dont la
   balle est annoncée dehors peut contester : SELECT pendant 3,75 s
   (« SELECT : VIDEO », 3.44), ou l'ordinateur (une fois sur deux sur un appel
   faux, une fois sur huit sinon). La vidéo : le zoom sur la trace (3.43 :
   sans ralentis aussi), puis le verdict. Appel faux : « APPEL CORRIGE », le point
   est rejoué (3.47b : règle réelle ; avant, il changeait de camp), sauf
   sur un coup gagnant évident : le point change de camp ; appel juste : « APPEL CONFIRME », une contestation de
   moins. 3 contestations perdues au plus par set et par équipe.
   Mémoire : segment VRAMBUF. */
#include "game_int.h"
#include "app.h"
#include "audio.h"
#include "court.h"
#include "rules.h"

#pragma bss-name(push, "VRAMBUF")
u8 ch_bad;            /* appel DEHORS faux (balle bonne) au point en cours */
u8 ch_st;             /* 1 : fenêtre de contestation ouverte ; 2 : contestation en cours */
u8 ch_team, ch_cpu, ch_zoom, ch_set;
u8 ch_left[2];        /* contestations restantes dans le set */
u8 ang_w;             /* (3.77b) coup de colère tiré, retenu jusqu'à la fin de la contestation */
#pragma bss-name(pop)

extern u8 hl_quick, rp_pending, pending_winner, ms, ms_timer, inc_off, cer;
extern u8 st_points[2], st_errors[2];
extern u16 hl_bd;
void set_msg(const char *a, const char *b, u8 t);
u16 __fastcall__ chal_fix_f(u16 t);   /* (3.47b) chalj.c, banque 23 */
void team_name(u8 t, char *out);
const char * __fastcall__ chr_nm(u8 c);
/* (3.45) nom de l'équipe en entier : le joueur en simple (8 lettres au
   plus, nom personnalisé compris), « AL/MA » en double (contestation) */
static void who_name(u8 t, char *out)
{
    const char *p;
    u8 k;
    if (cfg.doubles) { team_name(t, out); return; }
    p = chr_nm(cfg.chr[t]);
    for (k = 0; k < 8 && p[k] > ' '; ++k) out[k] = p[k];
    out[k] = 0;
}

u8 rand8(void);
#pragma bss-name(push, "RAINBUF")   /* (variables locales statiques : code plus court ; zone de la pluie, libre pendant le point mort) */
#pragma static-locals(on)

void chal_reset(void) { ch_bad = 0; ch_st = 0; ang_w = 0; ch_left[0] = ch_left[1] = 3; ch_set = 0; }
/* (le juge de ligne, chal_judge_f : chalj.c, banque 23) */

static u8 human(u8 t)
{
    return (u8)(cfg.ctrl[t] != CTRL_CPU || (cfg.doubles && cfg.ctrl[t + 2] != CTRL_CPU));
}

/* fin d'un point sur un DEHORS (point_over) : fenêtre de contestation ?
   t : équipe dont la balle est annoncée dehors */
u16 __fastcall__ chal_open_f(u16 t)
{
    u8 k = (u8)(hl_bd >> 14), mm = (u8)((hl_bd & 0x400) != 0);
    u16 v = hl_bd & 0x3FF;
    u8 nr = (u8)(ch_bad || (k == 1 && (mm || v <= 30)));
    if (sc_set_no != ch_set) { ch_set = sc_set_no; ch_left[0] = ch_left[1] = 3; }   /* (3 par set) */
    if (!nr || !ch_left[t] || cfg.demo || cfg.replays) { ch_bad = 0; return 0; }   /* (3.41 : seulement avec RALENTIS à NON) */
    /* (3.47b) coup gagnant évident : ch_bad bit 1 (chal_win_f, chalj.c) */
    ch_st = 1; ch_team = (u8)t;
    ch_zoom = (u8)(hl_quick != 0);   /* (3.43 : le zoom sur la trace, gardé par hl_out, montré seulement si contestation) */
    hl_quick = 0;
    rp_pending = 0;
    ms_timer = 150;
    ch_cpu = 0;
    if (human((u8)t)) { ms_timer = 255; set_msg("DEHORS", "SELECT : VIDÉO", 230); }   /* (3.44 : 3,75 s pour contester ; 3.43 : 3,4 s, au lieu de 1,6 ; 3.44 : ms_timer tient sur un octet, 280 devenait 24 et fermait la fenêtre aussitôt) */
    else if (!(rand8() & (ch_bad ? 1 : 7))) ch_cpu = 35;
    return 0;
}

static void verdict(void)
{
    u8 t = ch_team;
    ch_st = 0;
    if (ch_bad) {
        ang_w = 0;   /* (3.77b) balle bonne : pas de colère (sinon elle a lieu à la fermeture : game.c) */
        far_call(BANK_CHALJ, (void *)chal_fix_f, t);   /* (3.47b) appel faux : point rejoué ou coup gagnant (chalj.c) */
        sfx_crowd(6);
    } else {
        if (ch_left[t]) --ch_left[t];
        set_msg("APPEL CONFIRMÉ", ch_left[t] ? (ch_left[t] == 2 ? "PLUS QUE 2" : "PLUS QUE 1") : "PLUS DE VIDÉO", 150);
        sfx_fault();
    }
    ch_bad = 0;
    ms_timer = 150;   /* (3.44 : verdict lisible 2,5 s avant l'annonce du score, au lieu de 1,3) */
}

/* chaque trame logique du point mort, fenêtre ou contestation en cours ;
   a = 1 : fin de la vidéo (zoom terminé) */
u16 __fastcall__ chal_tick_f(u16 a)
{
    u8 t = ch_team, go, pd = 0;
    char nm[12];
    if (a) { if (ch_st == 2) verdict(); return 0; }
    if (ms != MS_DEAD) return 0;
    if (ch_st == 1) {
        go = (u8)(ch_cpu && !--ch_cpu);
        /* (3.77b) seules les manettes de l'équipe dont la balle est annoncée dehors */
        if (cfg.ctrl[t] != CTRL_CPU) pd = cfg.ctrl[t] == CTRL_PAD1 ? pad1_new : pad2_new;
        if (cfg.doubles && cfg.ctrl[t + 2] != CTRL_CPU) pd |= cfg.ctrl[t + 2] == CTRL_PAD1 ? pad1_new : pad2_new;
        if (pd & PAD_SELECT) go = 1;
        /* (3.75) START : pas de vidéo, l'appel reste et le jeu reprend aussitôt */
        if (pd & PAD_START) { ch_st = 0; ch_bad = 0; msg_timer = 1; ms_timer = 30; return 0; }
        if (go) {
            ch_st = 2;
            /* (3.45) qui conteste : le nom du joueur (en double, l'équipe,
               « AL/MA ») ; une contestation de l'ordinateur ne se confond
               plus avec un appui sur SELECT */
            who_name(t, nm);
            set_msg("CONTESTATION", nm, 70);
            sfx_whistle();
            /* (3.43) la vidéo : le zoom sur la trace (et la distance), aussitôt ;
               sans trace à montrer, un temps d'attente avant le verdict */
            if (ch_zoom) { rp_pending = 1; hl_quick = 1; ms_timer = 110; }   /* (3.44 : « CONTESTATION » 1 s avant la vidéo, au lieu de 0,2) */
            else ms_timer = 110;
        } else if (ms_timer <= 30) {   /* (3.44 : fenêtre de 225 trames, 3,75 s ; puis une demi-seconde avant le point suivant) */
            ch_st = 0;                          /* pas de contestation : l'appel reste */
            ch_bad = 0;
        }
    } else if (ch_st == 2 && !rp_pending && ms_timer <= 52) verdict();   /* (sans ralentis : verdict sans le zoom) */
    return 0;
}
#pragma bss-name(pop)

/* ---------------------------------------------------------------------- */
/* (3.56) Relanceur libre : avant le service (attente et lancer), le      */
/* joueur humain qui ne sert pas se place où il veut dans son camp, dans   */
/* les quatre directions (clamp_player : de son côté du filet). Règle :    */
/* le service doit rebondir avant le retour ; une balle de service qui     */
/* touche un joueur de l'équipe qui reçoit, ou qu'il reprend de volée      */
/* (raquette armée ou en plein geste, balle à portée), donne le point au   */
/* serveur. Appelé par human_update (banque 0) ; 1 : rien d'autre à faire ; */
/* 2 : point au serveur (point_over, banque 0 : appelé au retour).         */
/* ---------------------------------------------------------------------- */
extern u8 pl_state[4], pl_moving[4];
void __fastcall__ clamp_player(u8 p);
#pragma static-locals(off)   /* (pas de place en RAM pour des locales statiques) */
u16 __fastcall__ cht_f(u16 a);
u16 __fastcall__ cht_glide(u16 a);
u16 __fastcall__ rcv_free_f(u16 a)
{
    u8 p = (u8)a, pad = (u8)(a >> 8);
    s16 dx, dy;
    far_call(23, (void *)cht_f, a);         /* (4.02) codes secrets (cheat.s, banque 23) */
    far_call(25, (void *)cht_glide, 0);     /* (4.02f) code de la portée : le joueur 1 glisse vers la balle (cheat.s) */
    if (ms < MS_RALLY) {
        if (pad & PAD_LEFT) plx[p] -= 64;
        if (pad & PAD_RIGHT) plx[p] += 64;
        if (pad & PAD_UP) ply[p] -= 44;      /* (en profondeur : 11/16, comme pendant l'échange) */
        if (pad & PAD_DOWN) ply[p] += 44;
        pl_moving[p] = (u8)((pad & (PAD_LEFT | PAD_RIGHT | PAD_UP | PAD_DOWN)) != 0);
        clamp_player(p);
        return 1;
    }
    if (ms == MS_RALLY && b_serve && b_live && !bounces && hitter != (u8)(p & 1)) {
        dx = bx - plx[p]; if (dx < 0) dx = -dx;
        dy = by - ply[p]; if (dy < 0) dy = -dy;
        if (dx < 6 * FP && dy < 4 * FP && bz < 26 * FP) {
            set_msg("BALLE TOUCHÉE", "POINT SERVEUR", 60);
            return 2;
        } else if ((pl_state[p] == 1 || pl_state[p] == 2) && dx < 22 * FP && dy < 8 * FP && bz < 36 * FP) {
            set_msg("VOLÉE", "POINT SERVEUR", 60);   /* (14 caractères par ligne) */
            return 2;
        }
    }
    return 0;
}

