/* Royal Martinot — fonctions annexes du match (banque BANK_EXTRAS) :
 * chargement du court, public animé, ralentis, exercices d'entraînement
 * et tutoriel. Appelées par le moteur via bank_call ; elles ne peuvent
 * appeler que la banque fixe et échangent leurs données par game_int.h. */
#include <string.h>
#include "game_int.h"
#include "app.h"
#include "rules.h"
#include "court.h"
#include "gfx.h"
#include "audio.h"
#include "assets.h"

#define side_of(t) ((u8)(((t) & 1) ^ sc_swap))

#pragma static-locals(on)

/* ---------------------------------------------------------------------- */
/* Score : deux panneaux dans les coins supérieurs, au-dessus des tribunes
 * (les joueurs n'y vont jamais) ; annonces au centre du bandeau. */
/* nom d'équipe sur 4 lettres : banque fixe (gamefix.c) */
void team_name(u8 t, char *out);

static const char * const ex_short[NEX] = {
    "FRAP", "DÉPL", "SÉRI", "PRÉC", "VOLÉ", "SERV", "ÉCHG", "PERS", "TUTO", "PLAC" };

/* Club nudiste : l'arbitre ajoute son grain de sel aux annonces. */
/* (3.29) répliques du mode naturiste : nude_quip_f, banque 2 (outmsg.c) */
u16 __fastcall__ nude_quip_f(u16 u);

#pragma bss-name(push, "WBSS")
static char line[7];                    /* (3.90 : noms de 6 lettres ; en RAM de cartouche, l'interne est pleine) */
#pragma bss-name(pop)
extern u8 sign_nt;                      /* (3.94e, rato.c) panneau du club : 0 aucun, 1 Margaux, 2 club */
extern const unsigned char sign_nt3[16]; /* (3.94e, assets_court.c) leurs tuiles : Margaux, puis club */
/* (3.94e) octets de palette des colonnes 4 à 11, lignes 0 à 3 ($23C1, $23C2) :
   panneau Margaux (palette 2), panneau du club (3), texte (1, pendant la pause) */
static const u8 sign_at[6] = { 0x95, 0xA5, 0xD5, 0xF5, 0x55, 0x55 };
#pragma static-locals(push, off)        /* (tampon sur la pile, la RAM interne est pleine) */
static const char * const rp_lbl[3] = { "RALENTI NON", "RALENTI OUI", "RALENTI SIMPLE" };
void hud_update(void)
{
    u8 t, x;
    /* (3.12) la file des écritures du VBlank n'est plus vidée : après une
       image sautée, elle contient celles de la trame de rattrapage (filet en
       perspective, public, décor), qui étaient perdues (tuiles du filet
       restées « secouées »). Le panneau, mis à jour en premier dans la
       trame, attend simplement la suivante (hud_dirty reste à 1). */
    if (vram_len) return;
    if (!paused && pause_cur == 4) {                /* (2.98) reprise : lignes de la pause effacées d'abord (tampon du VBlank limité), le HUD normal à la trame suivante */
        vbuf_text(1, 2, "", 30); vbuf_text(1, 3, "", 30);
        if (sign_nt) {                              /* (3.94e) panneau du club redessiné (la pause l'effaçait), avec sa palette */
            const u8 *g = sign_nt3 + (sign_nt == 2 ? 8 : 0);
            vbuf_raw(NTADR(7, 2), g, 4);
            vbuf_raw(NTADR(7, 3), g + 4, 4);
            vbuf_raw(0x23C1, sign_at + (sign_nt == 2 ? 2 : 0), 2);
        }
        pause_cur = 0;
        return;                                     /* (hud_dirty reste à 1) */
    }
    if (paused) {
        /* (3.94e) menu de pause en grille sur les lignes 2 et 3 (la mini NES
           rogne le haut de l'image ; la ligne 4 est le décor), à la place
           des noms et du score, rétablis à la reprise :
               > JOUER       RALENTI OUI
                 QUITTER     VUE À PLAT
           curseur : 0 JOUER, 1 QUITTER, 2 RALENTI, 3 VUE (pause_input) */
        char b[31];
        u8 r, i;
        const char *q;
        for (r = 0; r < 2; ++r) {
            for (i = 0; i < 30; ++i) b[i] = ' ';
            b[30] = 0;
            q = r ? "QUITTER" : "JOUER";
            for (i = 0; q[i]; ++i) b[3 + i] = q[i];
            if (r) q = cfg.view ? "VUE PERSPECTIVE" : "VUE À PLAT";
            else q = rp_lbl[cfg.replays < 3 ? cfg.replays : 1];
            for (i = 0; q[i]; ++i) b[15 + i] = q[i];
            if ((pause_cur & 1) == r) b[pause_cur & 2 ? 13 : 1] = '>';
            vbuf_text(1, (u8)(2 + r), b, 30);
        }
        if (sign_nt) vbuf_raw(0x23C1, sign_at + 4, 2);   /* (palette du texte sur la place du panneau) */
        hud_dirty = 0;
        return;
    }
    if (cfg.mode == GM_MATCH) {
        for (t = 0; t < 2; ++t) {
            /* (3.75) panneau de l'équipe 1 toujours à gauche, de l'équipe 2
               à droite, même après les changements de côté (avant : l'équipe
               du bas à gauche) */
            x = (u8)(t == 0 ? 1 : 27);          /* colonne 0 : zone de débordement TV */
            line[3] = line[4] = line[5] = 0;    /* (3.94e : la ligne des points remplit maintenant ces cases ; le calage à droite les veut vides) */
            team_name(t, line);                 /* (2.98 : 5 lettres ; 3.90 : 6 ; à droite, calé sur le bord) */
            if (x == 27) { u8 k; while (!line[5]) { for (k = 5; k; --k) line[k] = line[k - 1]; line[0] = ' '; } }   /* (nom plus court : calé à droite, les cases de gauche effacées) */
            /* (3.94e) une rangée plus bas : la mini NES rogne le haut de
               l'image, les noms de la ligne 1 étaient coupés. Ligne 2 : le
               nom ; ligne 3 : points du jeu, serveur (*), un rond (@ = balle)
               par set gagné. (Les jeux sont dans le bandeau du bas.) */
            vbuf_text((u8)(x == 27 ? 25 : 1), 2, line, 6);
            rules_point_label(t, line);
            line[2] = ' ';                      /* (6 cases : le menu de pause occupe les colonnes 7 à 24) */
            line[3] = (char)(sc_server == t ? '*' : ' ');
            line[4] = (char)(sc_sets[t] >= 1 ? '@' : ' ');
            line[5] = (char)(sc_sets[t] >= 2 ? '@' : ' ');
            vbuf_text((u8)(x == 27 ? 25 : 1), 3, line, 6);
        }
    } else {
        vbuf_text(1, 2, ex_short[cfg.ex], 4);       /* (3.94e : une rangée plus bas, voir plus haut) */
        num2(line, tr_score); line[2] = 'P';
        if (cfg.ex == EX_STREAK) { line[3] = 'X'; num2(line + 4, tr_streak); }
        else { line[3] = '/'; num2(line + 4, tr_total); }
        vbuf_text(1, 3, line, 6);
    }
    x = (u8)(sign_nt ? 11 : 9);                  /* (3.94e) annonces à droite du panneau du club (colonnes 7 à 10), s'il y en a un */
    if (paused) {
    } else if (msg_timer) {
        if (cfg.env == ENV_NUDE) far_call(2, nude_quip_f, 0);   /* (3.29 : en banque 2, place pour les revers en banque 3) */
        vbuf_text(x, 2, msg1, 14);                  /* (3.94e : lignes 2 et 3, la ligne 1 est rognée) */
        vbuf_text(x, 3, msg2, 14);
    } else {
        vbuf_text(x, 2, "", 14);
        vbuf_text(x, 3, sc_tiebreak ? " JEU DÉCISIF" : "", 14);
    }
    /* panneau du club (masqué pendant la pause par la crème solaire) */
    /* (le nom du club est sur le panneau à côté du score) ; ligne 3 libérée
       après la pause */
    hud_dirty = 0;
}
#pragma static-locals(pop)

/* ---------------------------------------------------------------------- */
/* Pluie : gouttes animées ; une sur deux par trame (8 sprites par ligne) */
#define NRAIN 10
#pragma bss-name(push, "WBSS")       /* (la RAM interne est pleine) */
static u8 rain_x[NRAIN], rain_y[NRAIN];
#pragma bss-name(pop)
void rain_tick(void)
{
    u8 p;
    for (p = 0; p < NRAIN; ++p) {
        rain_y[p] += 5;
        rain_x[p] -= 1;
        if (rain_y[p] > 230 || rain_y[p] < 24) { rain_y[p] = (u8)(32 + (rand8() & 127)); rain_x[p] = (u8)(40 + (rand8() % 180)); }
    }
}
void rain_draw(void)
{
    u8 i;
    for (i = (u8)(frame_cnt & 1); i < NRAIN; i += 2) spr1(rain_x[i], rain_y[i], 4, 3);
}

/* ---------------------------------------------------------------------- */
extern u8 net_state;
void court_tiles(void);              /* (3.87) rato.c, banque 26 */
/* copie n tuiles (16 octets chacune) en CHR-RAM, écran coupé */
static void tiles_load(const u8 *idx, u8 n, const u8 *src)
{
    u8 i, j;
    for (i = 0; i < n; ++i) {
        vram_adr((u16)idx[i] << 4);
        for (j = 0; j < 16; ++j) vram_put(*src++);
    }
}
static void crowd_load(void);
/* (3.47) CAMERA FIXE : chaise d'arbitre à droite (banque b) : changements
   de l'écran (nombre, puis adresse haute, basse et valeur), puis dessins
   (nombre, puis place et 16 octets) ; lus dans proj_ram (tables de la
   perspective, lues ensuite), écran coupé */
#pragma static-locals(push, off)
static void __fastcall__ ump_load(u8 b, const u8 *src)
{
    u8 n, j, *p;
    u16 l;
    bank_read(b, proj_ram, src, 1);
    l = (u16)(2 + proj_ram[0] * 3);
    bank_read(b, proj_ram, src, l);
    bank_read(b, proj_ram, src, (u16)(l + proj_ram[l - 1] * 17));
    p = proj_ram;
    for (n = *p++; n; --n, p += 3) { vram_adr((u16)(0x2000 + ((u16)p[0] << 8) + p[1])); vram_put(p[2]); }
    for (n = *p++; n; --n, p += 17) { vram_adr((u16)p[0] << 4); for (j = 1; j < 17; ++j) vram_put(p[j]); }
    bg_dirty = 1;                       /* (dessins rétablis hors du match) */
}
#pragma static-locals(pop)
u8 ump_princess;                 /* 1 : arbitre princesse (court Margaux), lu par ump_draw */

/* ---------------------------------------------------------------------- */
/* Jeu de tuiles par phase. Une zone de tuiles de sprites
 * (swap_base, 34 tuiles) contient soit les célébrations (déception, rebond
 * avant le service, poing serré, colère, fatigue : jeu 1), soit le revers
 * (préparation, impact et fin à deux mains, revers coupé, volée : jeu 2).
 * Pendant le lancer, l'échange et les ralentis, le jeu 2 est chargé, une ou
 * deux tuiles par trame (budget VBlank : trois au plus) ; le reste du temps, le jeu 1. Tant
 * qu'un jeu n'est pas entièrement chargé (swap_on), poses_all et rp_play
 * montrent la pose de secours (pose_fb : l'ancienne pose). Les
 * écrans montrent le jeu 1 (pose déçue des résultats) : swap_restore. */
/* ---------------------------------------------------------------------- */
#pragma bss-name(push, "WBSS")
u8 swap_on, swap_nude;              /* jeu chargé et complet (0 : en cours) ; tenues au naturel */
u8 row1_ovr[4];                     /* buste « bras caché » du joueur vu de dos (slot_tick, cer.c), 0 : aucun */
u8 view_x[4];                       /* 1 : vue de face et de dos inversée (séquences : marche, cer.c) */
u8 swap_want; static u8 swap_pos;   /* (4.00 : swap_want lu par slot_tick, cer.c) */
u16 swp_dst;                        /* destination de swap_put (crt0.s) */
#pragma bss-name(pop)
extern u8 cer;                              /* séquence animée en cours (cer.c) */
extern u8 sc_crit;
extern u8 hl_quick;
extern u16 hl_sbf, rp_seq;                          /* balles de set et de match (rules_far.c) */
extern u16 cer_t;
extern u8 pose_now[4];
void slot_tick(void);                       /* banque 13 (cer.c) */
void cer_watch(void);
/* (3.97) choix de la source du jeu et chargement : cer.c, banque 13 (jeu 1
   habillé lu en banque 2, les tuiles d'origine) */
u16 __fastcall__ swap_sync13(u16 set);
u16 __fastcall__ swap_one13(u16 set_pos);
static void swap_sync(u8 set)
{
    far_call(BANK_SWAP, (void *)swap_sync13, set | ((u16)swap_ntile[set - 1] << 8));
    swap_on = swap_want = set;
}
void swap_restore(void)
{
    row1_ovr[0] = row1_ovr[1] = row1_ovr[2] = row1_ovr[3] = 0;   /* écrans : dessins communs */
    view_x[0] = view_x[1] = view_x[2] = view_x[3] = 0;
    if (swap_on == 1 && !swap_nude) return;
    swap_nude = 0;
    swap_sync(1);
}
/* à chaque trame du match : jeu voulu selon la phase, chargé tuile par tuile */
/* pose affichable : son jeu de tuiles est chargé, sinon pose de secours */
static u8 pose_ok(u8 k)
{
    u8 s = pose_set[k];
    return (u8)(s == 0 || s == swap_on ? k : pose_fb[k]);
}
static void swap_tick(void)
{
    u8 want = (u8)(ms == MS_TOSS || ms == MS_RALLY || ms == MS_REPLAY ? 2 : 1), k;
    /* un joueur montre encore une pose d'un jeu (revers, glissades ; rebond
       de balle avant le service, fête) : ce jeu reste chargé tant
       que la pose dure, sinon elle serait dessinée sans ses tuiles */
    for (k = 0; k < npl; ++k) {
        u8 q = pose_set[pose_now[k] & 63];   /* (3.25 : d'après la table, avec les nouvelles poses : glissades, « Allez ! », main sur la tête) */
        if (q == 1 || q == 2) want = q;
    }
    /* séquences animées (cer.c) : jeu F ; en fin de match, après la fête
       habituelle (jeu C) */
    /* (dès la 2e trame de la séquence : à la 1re, la pose d'avant est encore dessinée) */
    if ((cer && cer < 0xF0 && cer_t && (cer != 7 || cer_t >= 50)) || sc_over == 2) want = 3;   /* (3.98 : jeu F aussi pour la disqualification : la victime allongée, dq.s) */
    /* (3.42) une scène télé remet swap_on à zéro (tuiles d'origine) : le
       chargement reprend du début même si le jeu voulu n'a pas changé */
    if (want != swap_want || (!swap_on && swap_pos >= swap_ntile[want - 1])) { swap_want = want; swap_on = 0; swap_pos = 0; }
    for (k = 0; k < 3 && !swap_on; ++k) {
        swp_dst = 0x1000 + ((u16)(swap_base + swap_pos) << 4);
        if (!(u8)far_call(BANK_SWAP, (void *)swap_one13, want | ((u16)swap_pos << 8))) break;
        if (++swap_pos == swap_ntile[want - 1]) swap_on = want;
    }
}

#pragma bss-name(push, "WBSS")
static u8 ps_idx[12];
#pragma bss-name(push, "WBSS")
u8 persp_free;                      /* persp_flags du lieu (perspective), 0 à plat (3.87 : lu par court_tiles, rato.c) */
#pragma bss-name(pop)                /* perspective : places des petits spectateurs, puis bras levés */
#pragma bss-name(pop)

void load_court(void)
{
    u8 nude = (u8)(cfg.env == ENV_NUDE);
    if (bg_dirty) { chr_copy(BANK_CHR, chr_data, 0x0000, 4096); bg_dirty = 0; vram_adr(0x2000); }   /* tuiles des menus : courts d'origine */
    if (cfg.view) {
        /* vue en perspective : tuiles du court déformé (à la place de tuiles
           inutilisées sur ce lieu), puis le court, puis les tables de
           projection ; tout est rétabli par chr_borrow_restore hors du match */
        u8 i, n = persp_ntile[cfg.env], rat = (u8)(cfg.env == ENV_RAT), pb = (u8)(rat ? 22 : BANK_PERSP), pt = (u8)(rat ? 25 : BANK_PERSP);   /* (3.87 : Ratodrome, banques 22 et 25) */
        const u8 *ch = persp_chr[cfg.env];
        bank_read(pt, proj_ram, persp_slot[cfg.env], n);   /* places (tampon : tables) */
        tz_bank = pb; tz_src = ch;   /* tuiles compressées */
        for (i = 0; i < n; ++i) { vram_adr((u16)proj_ram[i] << 4); tz_n = 1; tz_unpack(tz_src); }
        vram_adr(0x2000);
        bank_unrle(pb, persp_rle[cfg.env]);
        if (ump_side) ump_load(pt, ump_persp[cfg.env]);   /* (3.47) */
        bank_read(pt, ps_idx, persp_ps[cfg.env], 12);
        persp_free = persp_flags[cfg.env];       /* tuiles prises par les lignes fines : ne pas les charger */
        bank_read(BANK_PERSP, proj_ram, proj_tab, 512 + 640);
        bg_dirty = 1;
        persp = 1;
    } else {
        u8 cb = (u8)(cfg.env == ENV_RAT ? 25 : BANK_COURTS);   /* (3.87 : Ratodrome, banque 25) */
        bank_unlz(cb, court_nt_rle[cfg.env]);   /* (4.01 : LZB, avant RLE) */
        persp = 0;
        persp_free = 0;
        if (ump_side) { ump_load(cb, ump_flat[cfg.env]); ump_load(BANK_COURTS, ump_fd); }   /* (3.47) */
    }
    people_tiles(nude);
    swap_nude = nude;
    swap_sync(1);                    /* jeu des célébrations */
    /* panneaux à côté du score, dans 8 tuiles distinctes inutilisées sur leur
       court (choisies par l'outil de génération : public d'un autre lieu) ;
       ailleurs, on rétablit leur dessin d'origine */
    /* (3.87) panneaux, arbitre de chaise, tuiles du Ratodrome : court_tiles (rato.c, banque 26) */
    bank_call(BANK_CDS, court_tiles);
    /* filet au repos (au cas où on aurait quitté un match pendant qu'il tremblait) */
    tiles_load(net_idx, 2, net_norm);
    net_state = 0;
    net_shake = 0;
    crowd_load();                    /* public : copie des tribunes, regard vers le bas */
}

/* Filet qui tremble quand la balle le touche : les tuiles des mailles
   alternent entre dessin « secoué » et « au repos » (net_shake : 14 -> 0) */
u8 net_shake, net_state;
void pnet_tick(void);              /* banque 20 : filet en perspective  */
void net_tick(void)
{
    u8 want = (u8)(net_shake > 1 && ((net_shake >> 2) & 1));
    if (persp) { bank_call(BANK_TRAIN, pnet_tick); return; }
    if (want != net_state) {
        const u8 *s = want ? net_shk : net_norm;
        if (!vbuf_raw((u16)net_idx[0] << 4, s, 16)) return;      /* budget VBlank : trame suivante */
        if (!vbuf_raw((u16)net_idx[1] << 4, s + 16, 16)) return;
        net_state = want;
    }
    --net_shake;
}

/* ---------------------------------------------------------------------- */
/* Public.
 *  - Il suit la balle : les 6 tuiles de spectateurs passent de « regard vers
 *    le bas » à « regard vers le haut » (CHR-RAM, une tuile par trame) quand
 *    la balle change de moitié du court.
 *  - Ola après les beaux points (stade, club, salle) : une bande de 3
 *    rangées de spectateurs bras levés (6 tuiles propres) descend les deux
 *    tribunes, une rangée toutes les 2 trames, puis chaque rangée reprend
 *    son dessin d'origine (copié à l'écran du court par crowd_load).
 *  - Réactions : « OOOH » sur une balle dehors de peu, soupir sur une
 *    double faute, applaudissements rythmés avant une balle de match,
 *    silence au lancer du service.
 *  - Court Margaux et club nudiste : leurs motifs scintillent ou se lèvent,
 *    comme avant. */
#pragma bss-name(push, "WBSS")
u8 st_map[26 * 12];                  /* tribunes : rangées 4 à 29, colonnes 0-5 et 26-31 */
static u8 cr_cur[18], rowbuf[6];
extern u8 crowd_big;
#pragma zpsym("crowd_big")
u8 ola_on;                          /* (0 rien, 1 ola, 2 à 4 standing ovation : lu par flags_draw, highlight.c) */
u8 ola_o, cr_react;                  /* (3.62 : lus par ump_bubble, ubub.c) */
extern u8 ub_st;
static u8 cr_prev_t, cr_prev_ms, cr_df, cr_mp, cr_clap, cr_all;
static u8 st_on;                     /* (3.77) stade en perspective : public fabriqué par stcrowd.s */
#pragma bss-name(pop)
/* (3.77) stade en perspective (stcrowd.s, banque 27) : st_map ne sert pas
   aux rangées (ola_row) ; il garde les groupes de chaque rangée, les poses
   affichées, l'ola et le regard (mêmes décalages que stcrowd.s) */
#define BANK_ST 27
#define BANK_STROW 21   /* (st_row_f, strow.s) */
u16 __fastcall__ st_load_f(u16 a);
u16 __fastcall__ st_tick_f(u16 v);
u16 __fastcall__ st_row_f(u16 a);

static void st_load(void)
{
    st_on = (u8)(persp && cfg.env == ENV_STADIUM);
    if (!st_on) return;
    memcpy(st_map + 26, st_rows, 52);
    if (ump_side) memcpy(st_map + 46, st_rows + 52, 8);   /* (chaise à droite : rangées 14 à 17) */
    memcpy(st_map + 140, st_grp, 157);
    far_call(BANK_ST, (void *)st_load_f, 0);
}

#define PPU_DATA (*(volatile u8 *)0x2007)
/* écran du court construit (rendu coupé) : copie des tribunes, tuiles de
   spectateurs remises « regard vers le bas » */
static void crowd_load(void)
{
    u8 r, c, s;
    for (r = 0; r < 26; ++r)
        for (s = 0; s < 2; ++s) {
            vram_adr(NTADR(s ? 26 : 0, 4 + r));
            st_map[r * 12 + s * 6] = PPU_DATA;           /* lecture à vide */
            for (c = 0; c < 6; ++c) st_map[r * 12 + s * 6 + c] = PPU_DATA;
        }
    for (c = 0; c < 6; ++c) {
        if (!(persp_free & 4)) {
            vram_adr((u16)crowd_idx[c] << 4);
            for (r = 0; r < 16; ++r) vram_put(crowd_norm[c * 16 + r]);
        }
        if (!(persp_free & 8)) {
            vram_adr((u16)crowdb_idx[c] << 4);
            for (r = 0; r < 16; ++r) vram_put((cfg.env == ENV_RAT ? rat_norm : crowdb_norm)[c * 16 + r]);
        }
        cr_cur[c] = 0;
    }
    memset(cr_cur + 6, 0, 12);
    if (!persp) ps_idx[0] = 0;
    else if (ps_idx[0])
        for (c = 0; c < 12; ++c) {
            vram_adr((u16)(ps_idx[0] + ((c >> 2) << 3) + (c & 3)) << 4);
            for (r = 0; r < 16; ++r) vram_put((cfg.env == ENV_RAT ? small_normR : small_normB)[c * 16 + r]);
        }
    st_load();
    ola_on = 0; crowd_big = 0; cr_prev_t = 0; cr_prev_ms = 0xFF; cr_mp = 0; cr_clap = 0; cr_react = 0; cr_all = 0; ub_st = 0;   /* (3.62, ub_st : bulle de l'arbitre à réécrire, ubub.c) */
    cr_df = (u8)(st_dfaults[0] + st_dfaults[1]);
}

/* rangée o des deux tribunes, debout (bras levés) ou d'origine ; en
   perspective, les tribunes s'avancent jusqu'à 6 colonnes */
static u8 ola_row(u8 o, u8 up)
{
    u8 s, c, t, n = (u8)(persp ? 6 : 4), k = ps_idx[0];
    const u8 *m = st_map + o * 12;
    if (st_on) return (u8)far_call(BANK_STROW, (void *)st_row_f, o | (up ? 256 : 0));   /* (3.77) stade en perspective : les groupes de la rangée lèvent les bras ; (3.77b) rangées 4 et 5 : case de la rambarde (stedge.s) */
    for (s = 0; s < 2; ++s) {
        for (c = 0; c < n; ++c) {
            t = m[s ? 6 + (6 - n) + c : c];
            /* bras levés = tuile + 4 : public du stade (5-8), du club et de
               la salle (13-16), spectateurs plus petits de la perspective
               (3 tailles x 8 places dès ps_idx[0] : 4 dessins, 4 bras levés) ;
               vérifié par tools/gen_assets.py ; 3.08 : pas les tuiles 5-8 ni
               13-16 quand ces spectateurs ne sont pas sur le court en
               perspective (persp_free) : elles y dessinent autre chose, par
               exemple la végétation en bas à gauche du parc) */
            if (up && (((u8)(t - 5) < 4 && !(persp_free & 4)) || ((u8)(t - 13) < 4 && !(persp_free & 8)) || (k && (u8)(t - k) < 24 && !((u8)(t - k) & 4)))) t += 4;
            rowbuf[c] = t;
        }
        if (!vbuf_raw(NTADR(s ? 32 - n : 0, 4 + o), rowbuf, n)) return 0;
    }
    return 1;
}

/* distance (px) de la balle hors du court (0 : dedans) */
static s16 out_by(void)
{
    s16 x = PX(bx), y = PX(by), d = 0;
    s16 l = cfg.doubles ? IN_DL : IN_SL, r = cfg.doubles ? IN_DR : IN_SR;   /* (ligne comprise) */
    if (x < l) d = l - x; else if (x > r) d = x - r;
    if (y < IN_TOP) d += IN_TOP - y; else if (y > IN_BOT) d += y - IN_BOT;
    return d;
}
/* balle hors du court de peu (moins de 5 px) : le public retient son souffle */
static u8 near_miss(void)
{
    s16 d = out_by();
    return (u8)(d > 0 && d < 5);
}

void crowd_tick(void)
{
    u8 nude = (u8)(cfg.env == ENV_NUDE), girly = (u8)(cfg.env == ENV_MARGAUX), k, m;
    if (nude || girly) {
        /* court Margaux : les coeurs, fleurs et étoiles scintillent ; club
           nudiste : les spectateurs se lèvent */
        if (crowd_timer && nude) {
            /* club nudiste : les 4 tuiles du haut d'un spectateur
               (tête, bras) dans la même trame, sinon il avait un moment les
               bras levés et baissés à la fois ; les 2 du bas la trame d'après */
            u8 cheer = (u8)(crowd_timer >= 6 && ((crowd_timer >> 3) & 1)), j, n;
            k = (u8)(crowd_timer % 6);
            j = (u8)((k >> 1) * 6 + ((k & 1) ? 4 : 0));
            n = (u8)((k & 1) ? 2 : 4);
            if (vram_len + n * 19 <= VBUF_MAX) {
                for (m = 0; m < n; ++m, ++j)
                    vbuf_raw((u16)crowd_idx3[j] << 4, (cheer ? crowd_cheer3 : crowd_norm3) + (j << 4), 16);
                --crowd_timer;
            }
        } else if (crowd_timer) {
            u8 cheer = (u8)(crowd_timer >= 3 && ((crowd_timer >> 3) & 1));
            k = (u8)(crowd_timer % 3);
            if (vbuf_raw((u16)crowd_idx4[k] << 4, (cheer ? crowd_cheer4 : crowd_norm4) + (k << 4), 16))
                --crowd_timer;
        }
    } else {
        /* ola : relancée chaque fois que le jeu ranime le public */
        if (crowd_timer > cr_prev_t && ola_on < 2) { ola_on = 1; ola_o = 0; }
        if (crowd_timer) --crowd_timer;
        cr_prev_t = crowd_timer;
        /* standing ovation : sur un grand point (crowd_big) ou à la
           fin du match, toutes les rangées se lèvent (une par trame), restent
           debout 90 trames, puis se rassoient ; elle remplace l'ola */
        /* (crowd_big : bit 0 demandée, bit 7 celle de la fin du match déjà faite) */
        if (sc_over && !(crowd_big & 0x80)) crowd_big = 0x81;
        if (crowd_big & 1) { crowd_big &= 0x80; ola_on = 2; ola_o = 0; if (!noise_hold) sfx_crowd(7); }   /* (2.90 : pas de relance par-dessus une clameur en cours) */
        if (ola_on == 2) { if (ola_row(ola_o, 1) && ++ola_o == 26) { ola_on = 3; ola_o = 0; } }
        else if (ola_on == 3) { if (++ola_o >= 90) { ola_on = 4; ola_o = 0; } }
        else if (ola_on == 4) { if (ola_row(ola_o, 0) && ++ola_o == 26) ola_on = 0; }
        /* une rangée par trame (les deux la même trame
           faisaient déborder la trame) : trame paire, la rangée qui se
           lève ; impaire, celle qui se rassoit, puis on avance */
        /* (2.86 : demi-pas comptés dans ola_o (bit 0) plutôt que la parité
           de frame_cnt : une trame en retard, qui sautait toujours la même
           moitié, laissait la vague à moitié faite) */
        if (ola_on == 1) {
            k = (u8)(ola_o >> 1);
            if (!(ola_o & 1)) { if (k < 26) (void)ola_row(k, 1); ++ola_o; }
            else {
                m = 1;
                if (k >= 3) m = ola_row((u8)(k - 3), 0);
                if (m && ++ola_o == 58) ola_on = 0;
            }
        }
        /* le public suit la balle du regard */
        if (st_on) {
            if (((u8)frame_cnt & (u8)(npl - 1)) == 1 || ola_on)   /* (regard : une image sur deux ; 3.98 : sur quatre en double, temps de calcul) */
                far_call(BANK_ST, (void *)st_tick_f, (u16)((b_vis ? 1 + (by < NET_Y * FP) : 0) | (ola_on && ms != MS_RALLY ? 4 : 0)));   /* (ola : 3 tuiles par trame, une seule pendant l'échange) */
        } else if (b_vis) {
            /* jeu A au stade, jeu B au club et en salle (3.77 : au stade en
               perspective, st_tick) */
            u8 a = (u8)(cfg.env == ENV_STADIUM), n = (u8)(ps_idx[0] ? 18 : 6);
            m = (u8)(by < NET_Y * FP);
            if (cr_all != m) {
            for (k = 0; k < n; ++k)
                if (cr_cur[k] != m) {
                    u8 ok;
                    if (k < 6 && (persp_free & (a ? 4 : 8))) ok = 1;   /* (ces spectateurs ne sont pas sur ce court) */
                    else if (k < 6)
                        ok = vbuf_raw((u16)(a ? crowd_idx : crowdb_idx)[k] << 4,
                                      (a ? (m ? crowd_up : crowd_norm) : cfg.env == ENV_RAT ? (m ? rat_up : rat_norm) : (m ? crowdb_up : crowdb_norm)) + (k << 4), 16);
                    else      /* petits spectateurs (perspective) */
                        ok = vbuf_raw((u16)(ps_idx[0] + (((k - 6) >> 2) << 3) + ((k - 6) & 3)) << 4,
                                      (cfg.env == ENV_RAT ? (m ? small_upR : small_normR) : (m ? small_upB : small_normB)) + ((k - 6) << 4), 16);
                    if (ok) cr_cur[k] = m;
                    break;
                }
            if (k == n) cr_all = m;         /* tous tournés : plus rien à vérifier */
            }
        }
    }
    /* (3.14) cer_watch (chaises dès la fin de l'échange) : appelé par match_tick à chaque trame logique, juste avant le public */
    swap_tick();       /* jeu de tuiles par phase : après le public (budget VBlank restant) */
    /* réactions */
    if (cr_react && !noise_hold) { if (cr_react == 1) sfx_ooh(); else sfx_groan(); cr_react = 0; }
    m = ms;
    if (m != cr_prev_ms) {
        if (m == MS_DEAD) {
            if (end_reason == END_POINT && ump_arm && out_by()) sfx_out();    /* balle dehors : bip et « Out! » */
            /* « OOOH » et soupir : après l'annonce de l'arbitre (le public
               se tait pendant la voix ; sinon ils étaient perdus) */
            if (end_reason == END_POINT && ump_arm && near_miss()) cr_react = 1;
            k = (u8)(st_dfaults[0] + st_dfaults[1]);
            if (k != cr_df) { cr_df = k; cr_react = 2; }
        }
        if (m == MS_SERVE) { cr_mp = (u8)(cfg.mode == GM_MATCH && (sc_crit & 4)); cr_clap = 0; }
        if (m == MS_TOSS) sfx_hush();            /* silence au lancer */
        cr_prev_ms = m;
    }
    if (m == MS_SERVE && cr_mp && ++cr_clap >= 18) { cr_clap = 0; sfx_clap(); }   /* clap… clap… clap… */
}

/* ---------------------------------------------------------------------- */
/* Ralentis : tampon circulaire de 160 trames dans la RAM de cartouche.
 * Une trame = balle (x, y, z, visible) + 4 joueurs (x, y, pose). */
#pragma bss-name(push, "WBSS")
#define RP_LEN 154   /* (3.95 : 160 -> 156 : place des variables de hawk.c, sorties de SAVEWK pour les défis 17-24, et de succes.s ; 3.96 : 154, celles de hawkbg.s, pour le meilleur résultat par personnage) */
#define RP_SHOW 140
u8 rp_buf[RP_LEN][16];
#pragma bss-name(pop)
u8 rp_head, rp_count;
static u8 rp_pos;
u8 rp_slow;                          /* (3.21 : lu par sprp.s : 1 = seconde présentation de l'image du ralenti) */
u8 rp_left;                     /* (lu par hl_check, banque 15) */
void hl_check(void);
extern u8 hl_mode, hl_sok, hl_si, hl_sbok, hl_sbi;   /* repères du ralenti (game.c, highlight.c) */

/* rp_record : en assembleur dans la banque fixe (crt0.s), appelée à chaque trame */
u16 __fastcall__ rp_mark_f(u16 e);   /* (3.49b) trace au sol du ralenti (ptover.c, banque 28) */

void rp_start(void)
{
    rp_left = rp_count < RP_SHOW ? rp_count : RP_SHOW;
    if (hl_quick) {                  /* dehors de peu : 12 trames avant le rebond seulement */
        u16 k = (u16)(rp_seq - hl_sbf) + 12;
        if (k < rp_left) rp_left = (u8)k;
    }
    rp_pos = (u8)(rp_head >= rp_left ? rp_head - rp_left : rp_head + RP_LEN - rp_left);
    rp_slow = 0;
    far_call(29, (void *)rp_mark_f, 0);
    rp_done = (u8)(rp_left == 0);
    bank_call(BANK_HL, hl_check);   /* repères dans les trames rejouées (banque 15) */
}

/* bustes « bras caché » des joueurs vus de dos (poses du ralenti) */
/* (3.21) octet de pose : pose sur 6 bits, miroir en bit 6 ; pendant un
   saut, bit 7, saut en bits 4-5 et pose sur 4 bits (mdrawa.s) */
#define RP_POSE(a) ((u8)((a) & 0x80 ? (a) & 15 : (a) & 63))
/* joueur p de la trame e (aussi pour la caméra x 2, trk.s : rp_person_f) */
static void rp_person(const u8 *e, u8 p)
{
    static const u8 rp_jh[4] = { 0, 2, 6, 13 };   /* (3.49b) hauteur du saut selon le code k (mdrawa.s jump_h) */
    u8 a = e[6 + p * 3], k = (u8)(a & 0x80 ? (a >> 4) & 3 : 0);   /* saut enregistré : code k */
    spr_person(e[4 + p * 3], (s16)e[5 + p * 3] - rp_jh[k] + (POSE_LOW(RP_POSE(a)) ? 4 : 0), cfg.chr[p], side_of(p), pose_ok(RP_POSE(a)), (u8)((a >> 6) & 1), p);
}
u16 __fastcall__ rp_person_f(u16 a) { rp_person(rp_buf[(u8)a], (u8)(a >> 8)); return 0; }   /* (3.49b) a : trame | joueur << 8 */

void rp_play(void)
{
    u8 *e = rp_buf[rp_pos];
    u8 ord[4], i, j, k, p;
    if ((pad1_new | pad2_new) & (PAD_A | PAD_B | PAD_START)) { rp_done = 1; rp_count = 0; return; }   /* (3.77b : manettes des joueurs humains, match_tick) */
    swap_tick();                     /* jeu des revers pendant le ralenti */
    spr_begin();
    if (e[3]) spr_ball(e[0], (s16)e[1] - e[2] - 3, e[1], e[2]);
    for (i = 0; i < npl; ++i) ord[i] = i;
    for (i = 1; i < npl; ++i) {
        k = ord[i];
        for (j = i; j > 0 && e[5 + ord[j - 1] * 3] < e[5 + k * 3]; --j) ord[j] = ord[j - 1];
        ord[j] = k;
    }
    for (p = 0; p < npl; ++p) pose_now[p] = pose_ok(RP_POSE(e[6 + p * 3]));
    bank_call(BANK_SWAP, slot_tick);
    for (i = 0; i < npl; ++i) rp_person(e, ord[i]);
    ump_draw();                      /* l'arbitre reste sur sa chaise pendant le ralenti */
    far_call(29, (void *)rp_mark_f, (u16)e);   /* (3.49b) trace au sol */
    spr_end();
    /* demi-vitesse : chaque trame enregistrée est montrée deux fois */
    rp_slow ^= 1;
    if (!rp_slow) {
        /* mise en valeur : à la trame de la frappe décisive,
           gros plan ; à celle du rebond, arrêt sur image zoomé (banque 15) */
        if (hl_sok && rp_pos == hl_si) { hl_sok = 0; hl_mode = 1; }
        else if (hl_sbok && rp_pos == hl_sbi) { hl_sbok = 0; hl_mode = 2; }
        if (++rp_pos == RP_LEN) rp_pos = 0;
        if (--rp_left == 0) { rp_done = 1; rp_count = 0; }
    }
}

/* ---------------------------------------------------------------------- */
/* (entraînement : train.c, banque 20, banque 3 pleine) */

/* ---------------------------------------------------------------------- */
/* Poses des joueurs (appelé par match_draw avant de dessiner les joueurs) */
/*  - attente : rebond d'1 px ; split-step quand l'adversaire frappe ;      */
/*  - préparation : coup droit ou revers armé pendant que la balle arrive ; */
/*  - frappe : armé (coup droit, revers, extension, plongeon, volée, smash),*/
/*    impact, puis accompagnement propre au coup (lob, amortie, volée) ;    */
/*  - course en 4 temps, pas chassés près de la balle, glissade sur terre   */
/*    et sur glace ;                                                        */
/*  - service : rebonds de la balle avant de servir ; receveur genoux       */
/*    fléchis qui se balance ;                                              */
/*  - après le point : joie propre au personnage (pirouette de Margaux),    */
/*    colère après une faute, mains sur les genoux après un long échange.   */
/* ---------------------------------------------------------------------- */
/* calcul des poses : poses_all, en assembleur (src/poses.s) */


/* ---------------------------------------------------------------------- */
/* Petits effets du court (banque 3, appelés à la fin de match_draw) :     */
/* ombres des joueurs, poussière ou éclaboussures au rebond, arbitre de    */
/* chaise, repère d'atterrissage en vitesse « lent », éclat de la frappe   */
/* parfaite, traînée du service canon, goutte de sueur. Les sprites sont   */
/* ajoutés après les joueurs : ils passent derrière eux. (Déplacés de la    */
/* banque fixe pour faire la place des échantillons DPCM.)                  */
/* ---------------------------------------------------------------------- */
#define PXU(v) ((u8)(((u16)(v) << 2) >> 8))      /* pixels, valeur positive */
extern u8 dr_xs[4], dr_ys[4];                   /* match_draw (draw_order, fastmove.s) */
extern u8 perf_t, perf_x, perf_y, tired, pl_jump[4];
#pragma bss-name(push, "WBSS")
static u8 fx_t, fx_x, fx_y, fx_kind, fx_bounces, fx_hits, mk_t;
#pragma bss-name(pop)
/* point du court à plat -> écran (vue en perspective) : résultat dans qx, qy */

extern u8 proj_x, proj_y;
#pragma zpsym("proj_x")
#pragma zpsym("proj_y")
void __fastcall__ proj2(u8 x, u8 y);           /* sprp.s */
static u8 qx, qy;
extern u8 psh_x[4], psh_y[4];   /* sprp.s */
static void pj(u8 x, u8 y)
{
    if (persp) { proj2(x, y); qx = proj_x; qy = proj_y; }
    else { qx = x; qy = y; }
}

extern u8 mk_on, mk_x, mk_y;              /* (3.05) marque au sol (mkset.c) */
extern u8 plc_on, pm_x, pm_y, pm_t;       /* (3.47) repère de placement, point d'écran (mreset.c) */
u16 __fastcall__ pm_calc(u16 a);          /* (3.47) pmark.c, banque 30 (4.00) */
extern u8 band_vis;                       /* (highlight.c) */
void fx_shadows(void);
void match_fx(void)
{
    u8 i, j;
    /* (3.05) marque d'une balle près d'une ligne : jusqu'au lancer suivant,
       pas pendant le ralenti ni les gros plans */
    if (mk_on) {
        if (band_vis == 3) mk_on = 2;               /* (3.06) effacée avec le bandeau du score */
        if (ms == MS_TOSS || ms == MS_RALLY || cer || (mk_on == 2 && !band_vis)) mk_on = 0;
        else if (ms != MS_REPLAY && !hl_mode && (frame_cnt & 0x18)) { pj(mk_x, mk_y); spr1((u8)(qx - 3), (u8)(qy - 4), 2, 2); }   /* (3.06 : petite marque de 4 x 2 px ; clignote, trois trames sur quatre) */
    }
    /* rebond : poussière sur terre et sable, éclaboussure sous la pluie */
    /* (3.33) une image après le rebond (bit 7 de fx_bounces : rebond vu,
       effet à l'image suivante) : l'image du rebond est la plus chargée ;
       la poussière est posée au point de rebond (balle moins sa vitesse) */
    if (bounces != (u8)(fx_bounces & 0x7F)) {
        if (!(fx_bounces & 0x80)) fx_bounces |= 0x80;
        else {
            fx_bounces = bounces;
            if (bounces && bounces < 3 && b_vis) {
                fx_kind = 0;
                if (cfg.cond == COND_RAIN) fx_kind = 8;
                else if ((cfg.surface == 0 || cfg.surface == 4) && cfg.env != ENV_MARGAUX) fx_kind = 6;
                if (fx_kind) { fx_t = 12; fx_x = PXU(bx - bvx); fx_y = PXU(by - bvy); }
            }
        }
    }
    if (fx_t) {
        --fx_t;
        pj(fx_x, fx_y);
        spr1((u8)(qx - 4), (u8)(qy - 6), (u8)(fx_kind + (fx_t < 6)), (u8)(fx_kind == 8 ? 3 : 2));
    }
    /* ombres de tous les joueurs ; en double, quand trop de sprites
       partagent une ligne, la rotation de l'ordre des sprites (match_draw)
       évite qu'un sprite disparaisse */
    fx_shadows();   /* (3.14) assembleur (poses.s) */
    /* repère d'atterrissage (lent) : 30 trames après chaque frappe vers un
       joueur humain */
    if (rally_hits != fx_hits) {
        fx_hits = rally_hits;
        j = (u8)(hitter ^ 1);
        mk_t = 0;
        if (cfg.gspeed == 0 && rally_hits &&
            (cfg.ctrl[j] != CTRL_CPU || (npl == 4 && cfg.ctrl[j + 2] != CTRL_CPU))) mk_t = 30;
        /* (3.47) repère de placement (option REPERE) : où se placer pour la
           balle qui arrive vers une équipe humaine, au fond du court (pas au
           filet, pas sur un lob) : même calcul que le point de frappe prévu
           de l'ordinateur (predict : point de chute + 12 trames ; 16 sur le
           lift, 9 sur le coupé, comme spin_adj) */
        pm_t = 0;
        if (plc_on && cfg.mode == GM_MATCH && rally_hits) far_call(30, (void *)pm_calc, j);   /* (pmark.c, banque 30 depuis la 4.00) */
    }
    /* repère : balle en jeu, pas encore frappée par le joueur (pm_calc) */
    if (pm_t && b_live && rally_hits == fx_hits && ms == MS_RALLY && !hl_mode) {
        spr1((u8)(pm_x - 4), (u8)(pm_y - 4), 10, 1);
    }
    if (mk_t) {
        --mk_t;
        if (b_live && bounces == 0) { pj((u8)land_x, (u8)land_y); spr1((u8)(qx - 4), (u8)(qy - 4), 10, 3); }
    }
    /* fatigue : goutte de sueur au-dessus des joueurs (clignote) ; en double,
       seulement pour les joueurs humains (limite de sprites par ligne) */
    if (tired >= 4 && (frame_cnt & 16) && !cer) {   /* (3.08 : pas pendant le changement de côté ni les cérémonies) */
        for (i = 0; i < npl; ++i) {
            if (npl == 4 && cfg.ctrl[i] == CTRL_CPU) continue;
            if (persp) { qx = psh_x[i]; qy = psh_y[i]; } else { qx = PXU(plx[i]); qy = PXU(ply[i]); }
            spr1((u8)(qx + 6), (u8)(qy - 30), 14, 3);
        }
    }
    /* frappe parfaite : petit éclat près de la raquette */
    if (perf_t) { --perf_t; pj(perf_x, perf_y); spr1(qx, qy, 3, 2); }
    /* cible d'entraînement (projetée en perspective : centre du sprite) */
    if (tgt_x) { pj((u8)(tgt_x + 4), (u8)(tgt_y + 4)); spr1((u8)(qx - 4), (u8)(qy - 4), 3, 3); }   /* blanc : visible sur tous les courts */
    /* service canon : traînée de deux points derrière la balle */
    if (srv_canon && b_serve && b_live && bounces == 0) {
        for (j = 2; j < 6; j += 3) {
            s16 z = bz - bvz * j;
            if (z < 0) z = 0;
            pj(PXU(bx - bvx * j), PXU(by - bvy * j));
            spr1((u8)(qx - 2), (u8)(qy - PXU(z) - 2), 1, 3);
        }
    }
    /* arbitre de chaise (tous les lieux), assis de profil sur sa chaise
       (décor, x 16-31), tourné vers le court : bras tendu sur une faute ou
       une balle dehors ; bras levé qui s'agite sur un let ; bras levé en
       grand à la fin du match. Tuiles : 11 tête, 12 buste, 13 bras tendu ;
       coupe + 0 main, + 1 bras levé, + 2 buste bras levé */
    ump_draw();      /* assembleur (src/sprp.s) : 3 sprites au plus, sans appel coûteux */
}

/* ---------------------------------------------------------------------- */
/* Tactique du CPU selon le score (appelée une fois par point, au moment   */
/* de se placer pour servir). Pour chaque équipe :                        */
/*  - l'adversaire a une balle de set ou de match : défendre (marge de    */
/*    sécurité, frappe un peu moins forte, deux fois moins de fautes) ;   */
/*  - balle de set ou de match pour soi : conclure (plus fort, au filet) ; */
/*  - mené de 2 jeux ou plus (un set compte pour 3 jeux) : prendre des    */
/*    risques (plus fort, moins de marge, montées au filet) ;            */
/*  - devant de 2 jeux ou plus : jouer placé (marge, moins de fautes) ;   */
/*  - balle de break contre soi au service : première balle assurée,      */
/*    échange prudent ; balle de break pour soi en retour : attaquer.     */
/* ---------------------------------------------------------------------- */
#pragma bss-name(push, "WBSS")
s8 tac_pow[2], tac_margin[2];
u8 tac_net[2], tac_err[2], tac_safe[2];
#pragma bss-name(pop)
static u8 game_pt(u8 t)
{
    u8 a = sc_points[t], b = sc_points[t ^ 1];
    return (u8)(sc_tiebreak ? (a >= 6 && a > b) : (a >= 3 && a > b));
}
void ai_tactic(void)
{
    u8 t, o;
    s8 d, pw, mg;
    u8 net, err, safe;
    for (t = 0; t < 2; ++t) {
        o = (u8)(t ^ 1);
        pw = 0; mg = 0; net = 0; err = 0; safe = 0;
        d = (s8)(sc_games[t] - sc_games[o]) + (s8)(3 * ((s8)sc_sets[t] - (s8)sc_sets[o]));
        if ((sc_crit >> o) & 1) { mg = 6; pw = -2; err = 0x10; }          /* balle de set ou de match (sc_crit) */
        else if ((sc_crit >> t) & 1) { pw = 4; net = 60; }
        else if (d <= -2) { pw = 5; mg = -3; net = 50; }
        else if (d >= 2) { mg = 3; err = 0x10; }
        if (game_pt(o) && sc_server == t) { safe = 1; mg += 4; err = 0x10; }   /* balle de break à sauver */
        else if (game_pt(t) && sc_server == o) { pw += 3; net += 30; }          /* balle de break */
        tac_pow[t] = pw; tac_margin[t] = mg; tac_net[t] = net; tac_err[t] = err; tac_safe[t] = safe;
    }
}


/* touches du menu de pause (game.c) : JOUER, QUITTER, RALENTI, VUE (2.98 : rend 2)
   (NON, OUI, SIMPLE ; A), retenu pour les matchs suivants
   (opt_val). Rend 1 pour quitter le match. */
extern u8 opt_val[];                     /* (screens.c ; 10 : RALENTIS) */
u16 __fastcall__ pause_input(u16 unused)
{
    u8 pd = paused == 2 ? pad2_new : pad1_new;   /* (4.00) seule la manette qui a mis la pause (paused 1 ou 2, game.c) */
    (void)unused;
    /* (3.94e) grille : JOUER et QUITTER à gauche, RALENTI et VUE à droite ;
       HAUT/BAS dans la colonne, GAUCHE/DROITE d'une colonne à l'autre,
       A choisit (RALENTI : NON, OUI, SIMPLE ; VUE : à plat, perspective) */
    if (pd & (PAD_UP | PAD_DOWN)) { pause_cur ^= 1; hud_dirty = 1; sfx_menu_move(); }
    if (pd & (PAD_LEFT | PAD_RIGHT)) { pause_cur ^= 2; hud_dirty = 1; sfx_menu_move(); }
    if (pause_cur == 2 && (pd & PAD_A)) {
        cfg.replays = (u8)((cfg.replays + 1) % 3);
        opt_val[10] = cfg.replays; hud_dirty = 1; sfx_menu_val(1);
    }
    else if (pause_cur == 3 && (pd & PAD_A)) {
        cfg.view ^= 1; opt_val[24] = cfg.view; hud_dirty = 1; sfx_menu_val(1);
        return 2;                                   /* court rechargé dans l'autre vue (game.c) */
    }
    else if ((pd & PAD_SELECT) || ((pd & PAD_A) && pause_cur == 1)) return 1;
    else if (pd & (PAD_START | PAD_B) || ((pd & PAD_A) && !pause_cur)) { paused = 0; pause_cur = 4; hud_dirty = 1; }
    return 0;
}

/* (3.17) déplacé de menuart.c (banque 8 pleine) ; (3.87) de palbank.c (banque 29 pleine) */
/* écran titre : court en perspective (lignes blanches) aux
   rangées 8 à 13, autour de la grosse balle ; rangées 12-13 en palette 2
   (blanc), 14-15 en palette 3 (or : l'édition, rangée 14) */
extern const u8 menu_court_chr[], menu_court_map[];
#include "assets_menu.h"            /* (3.19 : MENU_COURT_LEN, constante : menu_court_len est en banque 8) */
#pragma static-locals(push, off)   /* (3.87 : la RAM interne est pleine) */
void pn_title(void);
void title_court(void)
{
    u8 i;
    chr_copy(BANK_SWAP, menu_court_chr, 0x0600, MENU_COURT_LEN);
    chr_copy(BANK_SWAP, menu_court_map, NTADR(0, 8), 192);
    vram_adr(0x23C0 + 3 * 8);
    for (i = 0; i < 8; ++i) vram_put(0xFA);
    bank_call(16, pn_title);           /* (3.96) NOUVEAU ! à droite de PALMARÈS (best.s) */
}
#pragma static-locals(pop)
