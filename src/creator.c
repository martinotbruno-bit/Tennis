/* Royal Martinot — (3.90) banque 25 : le créateur de joueur.
 *
 * Écran titre, CRÉER UN JOUEUR : l'atelier des 8 joueurs créés (la
 * bibliothèque sauvegardée cl_p, career.c : SAVELIB). Pour chacun : nom
 * (6 lettres), genre, peau, cheveux, tenue, accessoire et jeu (le
 * personnage dont il reprend le style de jeu et les qualités). Toute
 * modification est rangée aussitôt ; NOUVEAU crée un joueur à la
 * première modification ; SELECT supprime le joueur affiché.
 *
 * Les joueurs créés se choisissent ensuite comme les autres, sur les pages
 * de choix (pick.c) et en compétition (career.c) : un joueur créé habille
 * son personnage de jeu (cu_map, chr_nm, pal_set_player, char_female).
 *
 * Profil (12 octets) : 0-6 nom (6 lettres et une espace), 7 personnage de
 * jeu + 1, 8 drapeaux (bit 0 occupé, bit 1 femme, bits 2-3 accessoire),
 * 9 peau, 10 tenue, 11 cheveux. */
#include <string.h>
#include "app.h"
#include "gfx.h"
#include "game.h"
#include "audio.h"

#pragma static-locals(off)

#define CL_N 8
extern u8 cl_magic[2], cl_selA[2], cl_selB[2];
extern u8 cl_p[CL_N][12];
extern u8 cu_st[6];
extern u8 cu_x[24];
extern u8 opt_val[];
u16 __fastcall__ cl_init_f(u16 unused);       /* career.c (banque 19) */
extern char deco_str[24];
extern u8 deco_kind, deco_row;
void deco_title(void); void deco_frame(void);   /* banque 8 */

#define cr_row cu_st[0]
#define cr_ed  cu_st[1]
#define cr_pos cu_st[2]
#define cr_sel cu_st[3]                        /* 0 à 7 : un joueur ; 8 : NOUVEAU */
#define cr_new cu_st[4]                        /* (NOUVEAU : rien de rangé encore) */
#define CR_W   (cu_x + 12)                      /* profil affiché (12 octets ; cu_x : aperçu, profil 2) */

#define CR_ROWS 8
#define CR_VX   14
#define CR_Y(r) (u8)(6 + (r) * 2)   /* (3.95 : deux rangées plus bas, sous le titre et son filet dorés) */

static const u8 cu_skin[5] = { 0x36, 0x26, 0x27, 0x17, 0x07 };
static const char * const cu_skin_n[5] = { "CLAIRE", "HÂLÉE", "MATE", "BRUNE", "ÉBÈNE" };
static const u8 cu_hair[6] = { 0x0F, 0x07, 0x17, 0x37, 0x10, 0x30 };
static const char * const cu_hair_n[6] = { "NOIRS", "BRUNS", "ROUX", "BLONDS", "GRIS", "BLANCS" };
static const u8 cu_out[15] = { 0x30, 0x10, 0x00, 0x37, 0x35, 0x24, 0x27, 0x07, 0x2B, 0x3B, 0x39, 0x2C, 0x31, 0x1C, 0x0C };
static const char * const cu_out_n[15] = { "BLANC", "GRIS", "ANTHRACITE", "CRÈME", "ROSE", "MAGENTA", "ORANGE",
                                           "CHOCOLAT", "VERT", "MENTHE", "ANIS", "CYAN", "CIEL", "CANARD", "PÉTROLE" };
static const char * const acc_n[4] = { "BANDEAU", "CASQUETTE", "LUNETTES", "BANDEAU" };   /* (joueuse : 0 AUCUN, sprp.s acc_tile) */
static const char * const cr_lbl[CR_ROWS] = { "JOUEUR", "NOM", "GENRE", "PEAU", "CHEVEUX", "TENUE", "ACCESSOIRE", "JEU" };
static const char cu_abc[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ-";
extern const u8 char_pal_rom[NCHARS][3];       /* (gfx.c, banque fixe) */
static const u8 cr_fem0[NCHARS] = { 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0, 0 };

static u8 cu_find(const u8 *t, u8 n, u8 v) { u8 i; for (i = 0; i < n; ++i) if (t[i] == v) return i; return 0; }

/* personnages d'origine (copie de cust_reset, banque 19) */
static void cr_reset(void)
{
    memcpy(char_female, cr_fem0, NCHARS);
    cu_map[0] = cu_map[1] = cu_map[2] = cu_map[3] = 0;
}

/* le joueur créé p (0 à 7) habille son personnage de jeu, profil de
   travail j (2 ou 3 : cu_x ; 0 et 1 restent ceux de la compétition) ;
   rend le personnage, ou 255 */
static u8 cr_dress(u8 j, u8 p, u8 c)
{
    u8 *s = cu_slot(j);
    if (p >= CL_N || !(cl_p[p][8] & 1)) return 255;
    if (c == 255) c = (u8)(cl_p[p][7] - 1);   /* (4.00 : sinon le personnage de remplacement, voir pk_cyc_f) */
    if (c >= NCHARS) return 255;
    memcpy(s, cl_p[p], 12);
    s[6] = ' '; s[7] = 0;                       /* (6 lettres, puis la fin du nom) */
    cu_map[j] = (u8)(c + 1);
    char_female[c] = (u8)((cl_p[p][8] >> 1) & 1);
    return c;
}

/* ---------------------------------------------------------------------- */
/* L'atelier                                                               */

static void cr_load(void)                       /* joueur cr_sel -> CR_W */
{
    u8 i;
    const char *n;
    if (cr_sel < CL_N) { memcpy(CR_W, cl_p[cr_sel], 12); cr_new = 0; return; }
    /* NOUVEAU : d'après le premier personnage, sans nom */
    for (i = 0; i < 7; ++i) CR_W[i] = ' ';
    n = "JOUEUR";
    for (i = 0; n[i]; ++i) CR_W[i] = (u8)n[i];
    CR_W[7] = 1;
    CR_W[8] = 1;
    CR_W[9] = char_pal_rom[0][0]; CR_W[10] = char_pal_rom[0][1]; CR_W[11] = char_pal_rom[0][2];
    cr_new = 1;
}
static void cr_store(void)                      /* CR_W -> la bibliothèque (NOUVEAU : un emplacement libre) */
{
    u8 j;
    if (cr_sel >= CL_N) {
        for (j = 0; j < CL_N && (cl_p[j][8] & 1); ++j) ;
        if (j == CL_N) return;
        cr_sel = j;
    }
    CR_W[8] |= 1;
    memcpy(cl_p[cr_sel], CR_W, 12);
    cr_new = 0;
}
static u8 cr_count(u8 upto)                    /* joueurs créés avant upto (et upto compris) */
{
    u8 j, n = 0;
    for (j = 0; j < CL_N && j <= upto; ++j) if (cl_p[j][8] & 1) ++n;
    return n;
}

/* aperçu : le joueur affiché, sur son personnage de jeu */
static void cr_live(void)
{
    u8 c = (u8)(CR_W[7] - 1), *s = cu_slot(2);
    cr_reset();
    memcpy(s, CR_W, 12); s[6] = ' '; s[7] = 0;
    cu_map[2] = (u8)(c + 1);
    char_female[c] = (u8)((CR_W[8] >> 1) & 1);
    pal_set_player(0, c);
}

static void cr_value(u8 r, u8 now)
{
    char b[16];
    const char *v = 0;
    u8 i, k;
    for (i = 0; i < 15; ++i) b[i] = ' ';
    b[15] = 0;
    switch (r) {
    case 0:
        if (cr_new) v = "NOUVEAU";
        else { k = cr_count(CL_N); i = cr_count(cr_sel); b[0] = (char)('0' + i); b[1] = '/'; b[2] = (char)('0' + k); }
        break;
    case 1:
        for (i = 0; i < 6; ++i) b[i] = (char)CR_W[i];
        if (cr_ed) b[cr_pos] = (char)(b[cr_pos] + 0x40);   /* lettre en cours : en or */
        break;
    case 2: v = (CR_W[8] & 2) ? "FEMME" : "HOMME"; break;
    case 3: v = cu_skin_n[cu_find(cu_skin, 5, CR_W[9])]; break;
    case 4: v = cu_hair_n[cu_find(cu_hair, 6, CR_W[11])]; break;
    case 5: v = cu_out_n[cu_find(cu_out, 15, CR_W[10])]; break;
    case 6: v = acc_n[(CR_W[8] >> 2) & 3]; if ((CR_W[8] & 0x0E) == 2) v = "AUCUN"; break;   /* (joueur : le bandeau est dessiné ; joueuse : sans, sauf choix 3) */
    default:                                    /* JEU : comme un personnage */
        b[0] = 'C'; b[1] = 'O'; b[2] = 'M'; b[3] = 'M'; b[4] = 'E';
        v = char_name[(u8)(CR_W[7] - 1)];
        for (i = 6; *v && i < 15; ++i) b[i] = *v++;
        v = 0;
        break;
    }
    if (v) for (i = 0; *v; ++i) b[i] = *v++;
    if (now) vbuf_text(CR_VX, CR_Y(r), b, 15); else txt_at(CR_VX, CR_Y(r), b);
}
static void cr_all(void) { u8 r; for (r = 0; r < CR_ROWS; ++r) cr_value(r, 1); }

/* l'écran (appelé après screen_begin, screens.c) */
u16 __fastcall__ cre_build(u16 unused)
{
    u8 r;
    (void)unused;
    strcpy(deco_str, "CRÉER UN JOUEUR");   /* habillage des écrans (podium.c) : titre, filet du bas en rangée 24 */
    deco_kind = 0; deco_row = 24;
    bank_call(BANK_PODIUM, deco_title);
    bank_call(BANK_PODIUM, deco_frame);
    far_call(BANK_CAR, (void *)cl_init_f, 0);
    cr_row = 0; cr_ed = 0; cr_pos = 0;
    for (cr_sel = 0; cr_sel < CL_N && !(cl_p[cr_sel][8] & 1); ++cr_sel) ;   /* (le premier joueur créé, ou NOUVEAU) */
    cr_load();
    for (r = 0; r < CR_ROWS; ++r) { txt_at(3, CR_Y(r), cr_lbl[r]); cr_value(r, 0); }
    txt_at(1, CR_Y(0), ">");
    txt_at(2, 22, "<> : CHANGER   A : LE NOM");   /* (3.95 : aide sur 2 lignes, sous la liste descendue d'une rangée) */
    txt_at(2, 23, "SELECT : SUPPRIMER LE JOUEUR");
    txt_at(2, 25, "B : RETOUR (TOUT EST RANGÉ)");
    cr_live();
    return 0;
}

/* chaque trame : 0 continuer, 1 retour au titre */
u16 __fastcall__ cre_tick(u16 pad16)
{
    u8 pad = (u8)pad16, r = cr_row, i, ch;
    s8 d;
    spr_begin();
    spr_person(224, 64, (u8)(CR_W[7] - 1), 1, (frame_cnt & 64) ? POSE_JOY : POSE_IDLE, 0, 0);
    spr_end();
    if (cr_ed) {                                /* saisie du nom */
        if (pad & (PAD_A | PAD_B | PAD_START)) { cr_ed = 0; sfx_menu_ok(); }
        else if ((pad & PAD_LEFT) && cr_pos) { --cr_pos; sfx_menu_move(); }
        else if ((pad & PAD_RIGHT) && cr_pos < 5) { ++cr_pos; sfx_menu_move(); }
        else if (pad & (PAD_UP | PAD_DOWN)) {
            ch = CR_W[cr_pos];
            for (i = 0; cu_abc[i] && cu_abc[i] != (char)ch; ++i) ;
            if (!cu_abc[i]) i = 0;
            if (pad & PAD_UP) { if (!cu_abc[++i]) i = 0; } else i = (u8)(i ? i - 1 : sizeof(cu_abc) - 2);
            CR_W[cr_pos] = (u8)cu_abc[i];
            sfx_menu_val(1);
            cr_store();
            cr_value(0, 1);
        } else return 0;
        cr_value(1, 1);
        return 0;
    }
    if (pad & PAD_B) {                          /* retour : nom vide, celui du personnage de jeu */
        if (!cr_new) {
            for (i = 0; i < 6 && CR_W[i] == ' '; ++i) ;
            if (i == 6) { const char *n = char_name[(u8)(CR_W[7] - 1)]; for (i = 0; i < 6 && n[i] > ' '; ++i) CR_W[i] = (u8)n[i]; cr_store(); }
        }
        sfx_menu_back(); cr_reset(); return 1;
    }
    if (pad & (PAD_UP | PAD_DOWN)) {
        vbuf_text(1, CR_Y(r), " ", 1);
        r = (u8)((pad & PAD_UP) ? (r ? r - 1 : CR_ROWS - 1) : (r + 1 < CR_ROWS ? r + 1 : 0));
        cr_row = r;
        vbuf_text(1, CR_Y(r), ">", 1);
        sfx_menu_move();
        return 0;
    }
    if ((pad & PAD_A) && r == 1) { cr_ed = 1; cr_pos = 0; cr_store(); sfx_menu_ok(); cr_value(0, 1); cr_value(1, 1); return 0; }
    if ((pad & PAD_SELECT) && !cr_new) {        /* supprimer le joueur affiché */
        cl_p[cr_sel][8] = 0;
        for (i = 0; i < 2; ++i) { if (cl_selA[i] == cr_sel + 1) cl_selA[i] = 0; if (cl_selB[i] == cr_sel + 1) cl_selB[i] = 0; }
        cr_sel = CL_N; cr_load();
        sfx_menu_back();
        cr_all(); cr_live();
        return 0;
    }
    if (!(pad & (PAD_LEFT | PAD_RIGHT | PAD_A))) return 0;
    d = (s8)((pad & PAD_LEFT) ? -1 : 1);
    switch (r) {
    case 0:                                     /* joueur suivant (les créés, puis NOUVEAU s'il reste de la place) */
        for (i = 0; i < CL_N + 1; ++i) {
            cr_sel = (u8)((cr_sel + CL_N + 1 + d) % (CL_N + 1));
            if (cr_sel == CL_N) { if (cr_count(CL_N) < CL_N) break; }
            else if (cl_p[cr_sel][8] & 1) break;
        }
        cr_load();
        sfx_menu_val((u8)(d > 0));
        cr_all(); cr_live();
        return 0;
    case 2: CR_W[8] ^= 2; if ((CR_W[8] & 0x0E) == 0x0C) CR_W[8] &= 0xF3; cr_value(6, 1); break;   /* (joueur : 3 choix, le bandeau des joueuses repasse au premier) */
    case 3: i = cu_find(cu_skin, 5, CR_W[9]); CR_W[9] = cu_skin[(u8)(i + 5 + d) % 5]; break;
    case 4: i = cu_find(cu_hair, 6, CR_W[11]); CR_W[11] = cu_hair[(u8)(i + 6 + d) % 6]; break;
    case 5: i = cu_find(cu_out, 15, CR_W[10]); CR_W[10] = cu_out[(u8)(i + 15 + d) % 15]; break;
    case 6: i = (u8)((CR_W[8] & 2) ? 4 : 3); CR_W[8] = (u8)((CR_W[8] & 0xF3) | ((u8)(((CR_W[8] >> 2) & 3) + i + d) % i << 2)); break;
    case 7: CR_W[7] = (u8)((CR_W[7] - 1 + NCHARS + d) % NCHARS + 1); break;
    default: return 0;
    }
    sfx_menu_val((u8)(d > 0));
    cr_store();
    cr_value(0, 1); cr_value(r, 1);
    cr_live();
    return 0;
}

/* ---------------------------------------------------------------------- */
/* Pages de choix (pick.c) : les joueurs créés après les personnages       */
#define O_P1 3
#define O_ENV 7
/* le joueur créé choisi pour le côté k (0 : joueur 1, 1 : joueur 2), s'il
   est bien sur son personnage de jeu : 0 à 7, ou 255 */
static u8 pk_prof(u8 k)
{
    u8 p = (u8)((cl_selA[k] & 0x7F) - 1);
    if (p >= CL_N || !(cl_p[p][8] & 1) || (!(cl_selA[k] & 0x80) && cl_p[p][7] != (u8)(opt_val[O_P1 + k] + 1))) return 255;
    return p;
}
/* les joueurs créés des deux côtés habillent leur personnage */
u16 __fastcall__ pk_dress_f(u16 unused)
{
    u8 k, p;
    (void)unused;
    far_call(BANK_CAR, (void *)cl_init_f, 0);
    cr_reset();
    for (k = 0; k < 2; ++k) if ((p = pk_prof(k)) != 255) cr_dress((u8)(2 + k), p, opt_val[O_P1 + k]);
    return 0;
}
/* GAUCHE/DROITE sur la page du côté k (arg & 1 ; arg >> 8 : vers la
   droite) : les personnages, puis les joueurs créés ; jamais le personnage
   de l'autre côté (ni Margaux au club nudiste). (4.00) Un joueur créé sur le
   personnage de l'autre côté reste choisissable : il joue sous un autre
   personnage libre (cl_selA bit 7), avec son allure, son nom et son sexe */
u16 __fastcall__ pk_cyc_f(u16 arg)
{
    u8 k = (u8)(arg & 1), n = NCHARS + CL_N, pos, i, c, oth = opt_val[O_P1 + (k ^ 1)], f = 0;
    pos = pk_prof(k);
    pos = pos != 255 ? (u8)(NCHARS + pos) : opt_val[O_P1 + k];
    for (i = 0; i < n; ++i) {
        pos = (arg >> 8) ? (u8)((pos + 1) % n) : (u8)((pos + n - 1) % n);
        if (pos < NCHARS) c = pos;
        else if (cl_p[pos - NCHARS][8] & 1) {
            c = (u8)(cl_p[pos - NCHARS][7] - 1);
            if (c < NCHARS && (c == oth || (c == 16 && opt_val[O_ENV] == ENV_NUDE))) {
                f = 0x80;                       /* personnage pris : le suivant libre */
                do c = (u8)((c + 1) % NCHARS); while (c == oth || c == 16);
            }
        }
        else continue;
        if (c < NCHARS && c != oth && !(c == 16 && opt_val[O_ENV] == ENV_NUDE)) break;
        f = 0;
    }
    opt_val[O_P1 + k] = c;
    i = 0;                                      /* (pas d'expression conditionnelle ici : cc65 y relisait k au lieu de pos) */
    if (pos >= NCHARS) i = (u8)((pos - (NCHARS - 1)) | f);
    cl_selA[k] = i;
    return pk_dress_f(0);
}
/* fin des pages : hors compétition, les joueurs créés restent habillés
   pour le match (arg 1) ; sinon personnages d'origine */
u16 __fastcall__ pk_leave_f(u16 arg)
{
    if (arg) return pk_dress_f(0);
    cr_reset();
    return 0;
}
