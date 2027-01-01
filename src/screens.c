/* Royal Martinot — écrans hors match (banque BANK_SCREENS) : titre,
 * configuration, présentation, résultats, compétitions, codes, palmarès. */
#include "app.h"
#include "game.h"
#include "gfx.h"
#include "rules.h"
#include "audio.h"
#include "assets.h"
#include "password.h"
#include "comp.h"
#include "stats.h"

#pragma static-locals(on)

/* sous-états (lus par les tests automatiques) */
#define SS_TITLE     0
#define SS_MENU      1
#define SS_RESULTS   2
#define SS_PRESENT   3
#define SS_COMP      4
#define SS_CODE      5
#define SS_PALMARES  6
#define SS_TRAIN_RES 7
#define SS_COMP_END  8
#define SS_GMI      10   /* annonce d'un tournoi du Grand Martinot */
#define SS_TEASER   11   /* bande-annonce du Grand Martinot et du Martinworld Tour */
#define SS_FLY      12   /* survol du stade avant une finale (fly.c) */
#define SS_CUSTOM   13   /* joueur personnalisé avant une compétition (career.c) */
#define SS_CHAMP    14   /* le champion brandit la coupe (highlight.c) */
#define SS_PICK     15   /* pages de choix illustrées (pick.c) */
#define SS_CDS      16   /* (3.34) le coup du set, avant la fin de set (highlight.c) */
#define SS_SEQ      18   /* séquences (seq.s ; 3.71 : cachées, START de la manette 2 au titre) */
#define SS_SCEN     19   /* (3.88) page des scénarios (scen.c, banque 14) */
#define SS_CREATE   20   /* (3.90) l'atelier du créateur de joueur (creator.c, banque 25) */
void seq_build(void); u16 __fastcall__ seq_tick(u16 pad);
#define SS_PODW     17   /* (3.50) podium, plan large sur le court (podwide.s, banque 10) */
void podw_build(void); u16 __fastcall__ podw_tick(u16 a);
u16 __fastcall__ pick_begin(u16 first); u16 __fastcall__ pick_tick(u16 pad); u16 __fastcall__ comp_opts_f(u16 unused);
u16 __fastcall__ champ_tick(u16 a);
u16 __fastcall__ cds_tick(u16 a);      /* (3.34, highlight.c) */
extern u8 sw_rec[12];   /* (3.47) stats.c */
extern u8 cds_sc;                      /* (3.34) note du coup du set (cds.c) ; 0 : aucun */
u16 __fastcall__ cre_build(u16 unused); u16 __fastcall__ cre_tick(u16 pad);   /* (3.90) creator.c */
u16 __fastcall__ cust_build(u16 arg);   /* joueur personnalisé (career.c, banque 19) */
u16 __fastcall__ cust_tick(u16 pad);
void cust_page(void);
void cust_apply(void);
void teaser_build(void); void teaser_tick(void);
extern u8 teaser_done;
#define BANK_TEASER 21   /* bande-annonce du Grand Martinot (teaser.c) */
#define SS_SETBREAK  9
u8 scr_state;
/* (déplacées de la banque fixe, appelées seulement ici) */
extern u8 menu_bk;
void menu_bk_pick(void)
{
    /* (3.94e) 8 fonds sombres, aucun n'est une couleur de peau, de tenue ou de
       cheveux (personnages et créateur ; contrôlé par tools/contrast.py) : bleu
       nuit, bleu, violet, prune, bordeaux, vert foncé, vert, vert sapin. Avant :
       4 fonds dont le brun $07, la peau d'Omar, Noah, Max et la tenue d'Inès.
       Tiré à chaque écran titre : la trame du compteur dépend du joueur. */
    static const u8 bk[8] = { 0x01, 0x02, 0x03, 0x04, 0x05, 0x09, 0x0A, 0x0B };
    menu_bk = bk[frame_cnt & 7];
}


/* ---------------------------------------------------------------------- */
/* Options de configuration                                                */
#define O_START  0
#define O_MODE   1
#define O_TYPE   2
#define O_P1     3
#define O_P2     4
#define O_LEVEL  5
#define O_SURF   6
#define O_ENV    7
#define O_COND   8
#define O_FMT    9
#define O_REPLAY 10
#define O_COMP   11
#define O_CSIZE  12
#define O_CPROG  13
#define O_CVAR   14
#define O_EX     15
#define O_SIDE   16
#define O_SPEED  17
#define O_SPIN   18
#define O_COUNT  19
#define O_CPART  20
#define O_GSPEED 21   /* vitesse du jeu : lent, normal, rapide */
#define O_SOUND  22   /* son : tout, bruitages seuls, aucun */
#define O_FATIG  23   /* fatigue dans les très longs échanges */
#define O_VIEW   24   /* vue : à plat, perspective */
#define O_CAREER 25   /* carrière (compétitions en simple) */
#define O_MARK   26   /* (3.05) marque de la balle près des lignes : oui, non */
#define NOPT     27
/* lignes du menu sans valeur rangée (hors opt_val) */
#define O_VERSUS 27   /* 2 JOUEURS : CONTRE ou ENSEMBLE (modes internes 2 joueurs et en équipe) */
#define O_OPTS   28   /* ouvre la page des options */
#define O_BACK   29   /* page des options : retour */
#define O_INCID  30   /* (3.40) incidents de match (colère, retard au service, interruption pour la pluie) : oui, non */
#define O_CAM    31   /* (3.47) côté fixe : le joueur reste en bas, la caméra change de coin (cer.c) */
#define O_PLACE  32   /* (3.47) repère de placement (extras.c) */
#define O_SHAKE  33   /* (3.71) tremblement de l'écran au coup parfait : oui, non (shk_off, shake.c) */
#define O_FAST   35   /* (4.00) enchaînement rapide entre les matchs (pick.c, blink.s) */
#define O_ERASE  34   /* (3.94f) page des options : effacer toutes les données (double confirmation) */

#define MODE_1P      0
#define MODE_2P      1
#define MODE_2P_TEAM 2
#define MODE_COMP    3
#define MODE_TRAIN   4
#define MODE_DEMO    5
#define NMODES       6

void last_match(void);  /* (3.85, manual.c) */
u16 __fastcall__ rec_line(u16 a);
void hand_screen(void);
void opt_reset(void);   /* (3.85, susp.s : valeurs par défaut, les mêmes que ci-dessous) */
u8 opt_val[NOPT] = { 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 2, 1, 0, 1, 0, 1, 0, 1, 1, 0, 1 };   /* (3.58 : VUE en perspective par défaut) */
static const u8 opt_max[NOPT] = { 1, NMODES, 2, NCHARS, NCHARS, 4, NSURF, NENV, 4, 4, 3, NCT, 2, 2, 2, NEX, 4, 3, 3, 3, 4, 3, 3, 2, 2, 2, 2 };   /* (O_CPART : 4 joueurs en compétition en simple) */
static const char * const opt_label[NOPT] = {
    "COMMENCER", "MODE", "JEU", "JOUEUR 1", "JOUEUR 2", "NIVEAU CPU", "SURFACE", "LIEU",
    "CONDITIONS", "FORMAT", "RALENTIS", "COMPÉTITION", "JOUEURS", "ADVERSAIRES", "SURFACES",
    "EXERCICE", "CÔTÉ", "VITESSE", "EFFET", "BALLES", "JOUEUR 2", "VITESSE JEU", "SON", "FATIGUE", "VUE", "CARRIÈRE", "MARQUE" };
static const char * const cond_name[4] = { "JOUR", "NUIT", "PLUIE", "CRÉPUSCULE" };
static const char * const level_name[4] = { "FACILE", "NORMAL", "EXPERT", "CHAMPION" };
static const char * const fmt_name[4] = { "1 SET", "3 SETS", "5 SETS", "RAPIDE 4 JEUX" };
static const char * const ex_name[NEX] = {
    "FRAPPES/CIBLES", "DÉPLACEMENTS", "RÉGULARITÉ", "PRÉCISION", "VOLÉE", "SERVICE",
    "JOUEUR FIXE", "PERSONNALISÉ", "TUTORIEL", "PLACEMENT" };
static const char * const side_name[4] = { "COUP DROIT", "REVERS", "ALTERNÉ", "ALÉATOIRE" };
static const char * const speed_name[3] = { "LENTE", "MOYENNE", "RAPIDE" };
static const char * const gspeed_name[3] = { "LENT", "NORMAL", "RAPIDE" };
static const char * const sound_name[3] = { "MUSIQUE + SONS", "SONS SEULS", "AUCUN" };   /* (3.11 : « BRUITAGES SEULS », 15 lettres : la flèche « > » tombait sur le cadre) */
static const char * const spin_name[3] = { "LIFTÉ", "COUPÉ", "LOB" };
static const u8 count_val[3] = { 10, 20, 30 };

/* nom de la compétition t (liste en banque 5) : copié dans comp_l2 */
static const char *cname(u8 t) { COMP(comp_cname, t); return comp_l2; }
/* titre des pages de la compétition (4.00 : saison mondiale, la catégorie de l'étape, « CHELEM ») */
static const char *ctitle(void) { return c_type == CT_GRAND ? (const char *)"GRAND RATINOT" : c_type == CT_WORLD ? (const char *)"MW RAT TOUR" : cname((u8)(c_type | (opt_val[O_CAREER] << 6))); }
/* titre du Grand Martinot ou du Martinworld Tour */
/* écran d'étape ; au premier tour d'un tournoi du Grand Martinot, d'abord
   son annonce (banque 14 : image, nom, fanfare) */
extern u8 gm_ev;
void gm_intro_build(void);
void gm_intro_tick(void);
static void comp_screen(void);
void screen_begin(void);
/* (2.96) balle de fond des réglages (extra2.c) */
extern u8 mb_on, mb_n;
extern const char *mb_s;
#pragma zpsym("mb_on")
#pragma zpsym("mb_n")
#pragma zpsym("mb_s")
static u8 c_pg;                /* écran de la compétition : 0 le match, 1 le tableau ou le classement, 2 le tableau du tournoi en cours */
static u8 pg_max(void) { return (u8)(c_type == CT_SEASON || c_type >= CT_GRAND ? 2 : 1); }
static void comp_next(void)
{
    /* l'image du tournoi (premier tour ; gm_ev : $FF = aucune) s'affiche
       avant le tableau (3.74 ; avant : après la présentation du match) */
    gm_ev = COMP(comp_gm_intro, 0);
    c_pg = COMP(comp_open_pg, 0);       /* ouverture du tournoi : d'abord le tableau (celui du tournoi en cours) */
    if (gm_ev != 0xFF) { screen_begin(); bank_call(BANK_GMI, gm_intro_build); ppu_on(); scr_state = SS_GMI; return; }
    comp_screen();
}
u8 vis[NOPT];        /* (lu par menuart.c : accolades des groupes) */
u8 nvis, cursor;     /* non statiques : lus par les tests */
u8 last_mode; static u8 demo_dbl;   /* (last_mode : aussi seqgo.c) */
static u16 idle;
extern u8 sp_new;   /* (stats.c : bit 1, un défi de plus réussi) */
extern u8 erase_st;   /* (3.94f) EFFACER LES DONNÉES (erase.c, banque 18) */
u16 __fastcall__ erase_f(u16 pad);
static const char *t_foot;   /* (3.94e) ligne d'aide du titre, qui clignote */
static char line[32];

/* Modes affichés, lignes visibles du menu : banque 29 (pick.c, menu_f) */
#define D_1P    0
#define D_2P    1
#define D_COMP  2
#define D_CAR   3
static const char * const dmode_name[NMODES] = {
    "JOUEUR VS CPU", "2 JOUEURS", "COMPÉTITION", "SAISON MONDIALE", "ENTRAÎNEMENT", "DEMO CPU" };   /* (3.11 : « 1 JOUEUR VS CPU », 15 lettres : la flèche « > » tombait sur le cadre) */
u16 __fastcall__ menu_f(u16 a);
#define MENU(op, v) far_call(BANK_PICK, (void *)menu_f, (u16)(((op) << 8) | (v)))
#define dmode() ((u8)MENU(1, 0))
#define set_dmode(d) MENU(2, d)
u8 menu_pg;                 /* 0 : réglages ; 1 : page des options */
static void build_visible(void) { MENU(0, 0); }

/* compétition en simple : la ligne JOUEURS (1 à 4 joueurs humains) */
static u8 comp_single(void) { return (u8)(opt_val[O_MODE] == MODE_COMP && !opt_val[O_TYPE]); }
static const char * const cnt_name[4] = { "1", "2", "3", "4" };
static const char *row_label(u8 o)
{
    if (o == O_VERSUS) return "FORMULE";
    if (o == O_OPTS) return "OPTIONS";
    if (o == O_BACK) return "RETOUR";
    if (o == O_INCID) return "INCIDENTS";
    if (o == O_CAM) return "CÔTÉ FIXE";
    if (o == O_PLACE) return "REPÈRE";
    if (o == O_SHAKE) return "TREMBLEMENT";
    if (o == O_ERASE) return "EFFACER";
    if (o == O_FAST) return "ENCHAÎNEMENT";
    if (o == O_CPART) return "HUMAINS";
    return opt_label[o];
}
/* valeur expliquée par l'aide (lignes sans valeur rangée, modes affichés) */
#define help_val(o) ((u8)MENU(3, o))
static const char *opt_text(u8 o)
{
    u8 v = help_val(o);
    switch (o) {
    case O_MODE:   return dmode_name[v];
    case O_VERSUS: return v ? "ENSEMBLE" : "CONTRE";
    case O_OPTS:   return "A : OUVRIR";
    case O_BACK:   return "A : RÉGLAGES";
    case O_ERASE:  return "LES DONNÉES";
    case O_FAST:   return v ? "RAPIDE" : "NORMAL";
    case O_SHAKE:
    case O_INCID:  return v ? "NON" : "OUI";
    case O_CAM:
    case O_PLACE:  return v ? "OUI" : "NON";
    case O_TYPE:   return v ? "DOUBLE" : "SIMPLE";
    case O_P1:
    case O_P2:     return chr_nm(v);
    case O_LEVEL:  return level_name[v];
    case O_SURF:   return surf_name[v];
    case O_ENV:    return env_name[v];
    case O_COND:
        /* crépuscule : en match seulement (pas en salle, ni à l'entraînement, ni en compétition) */
        if (v == COND_SUNSET && (opt_val[O_MODE] == MODE_TRAIN || opt_val[O_MODE] == MODE_COMP)) return "CRÉP. > JOUR";
        if (v == COND_NIGHT && opt_val[O_ENV] == ENV_HALL) return "SOIRÉE";
        return cond_name[v];
    case O_FMT:    return fmt_name[v];
    case O_REPLAY: return v == 0 ? "NON" : v == 1 ? "OUI, TÉLÉ" : "OUI, SIMPLE";   /* (1 avec gros plan et zoom) */
    case O_COMP:   return cname((u8)(v | (opt_val[O_CAREER] << 7)));   /* (3.94) saison mondiale : l'étape */
    case O_CSIZE:  return v ? "8" : "4";
    case O_CPROG:  return v ? "PROGRESSIFS" : "NIVEAU FIXE";
    case O_CVAR:   return v ? "VARIÉES" : "IDENTIQUES";
    case O_EX:     return ex_name[v];
    case O_SIDE:   return side_name[v];
    case O_SPEED:  return speed_name[v];
    case O_SPIN:   return spin_name[v];
    case O_COUNT:  return v == 0 ? "10" : v == 1 ? "20" : "30";
    case O_CPART:  return cnt_name[v];   /* (HUMAINS : 1 à 4) */
    case O_GSPEED: return gspeed_name[v];
    case O_SOUND:  return sound_name[v];
    case O_FATIG:
    case O_MARK:
    case O_CAREER: return v ? "OUI" : "NON";
    case O_VIEW:   return v ? "PERSPECTIVE" : "À PLAT";
    }
    return "";
}

static void pad_text(const char *s, u8 n)
{
    u8 i;
    for (i = 0; i < n; ++i) line[i] = *s ? *s++ : ' ';
    line[n] = 0;
}

/* ---------------------------------------------------------------------- */
/* Musique des menus : Marche des Turcs du titre (sans reprise depuis le titre), ou valse du court Margaux quand ce
   lieu est choisi ; finale d'une compétition : thème de la finale */
static void menu_music(void)
{
    u8 m = opt_val[O_ENV] == ENV_MARGAUX ? MUS_MARGAUX : MUS_TITLE;
    if (music_cur != m) music_play(m);
}
static u8 is_final(void)
{
    /* nom d'étape (comp_l1, ou comp_l2 en saison) exactement « FINALE » */
    return (u8)((comp_l1[0] == 'F' && comp_l1[6] == 0) || (comp_l2[0] == 'F' && comp_l2[6] == 0));
}

void port_load(void); void title_court(void); void palmares_sprites(void); void menu_marks(void); u8 __fastcall__ port_pal(u8 a);
void menu_deco_begin(void); void deco_title(void); void deco_frame(void); void deco_filet(void); void palmares_build(void);
extern char deco_str[24];
extern u8 deco_kind, deco_row;
void screen_begin(void)
{
    mb_on = 0;                       /* (balle des réglages : plus d'espaces remplacés) */
    ppu_off();
    vbuf_reset();
    people_tiles(0);
    chr_borrow_restore();            /* arbitre du match : coupe d'origine */
    clear_screen();
    pal_set_menu();
    bank_call(BANK_PODIUM, menu_deco_begin);   /* police surlignée, ornements dorés */
    spr_begin(); spr_end();
}
/* habillage : titre en lettres doublées (rangées 1-2) et filet, attributs
   de l'écran (kind : 0 texte, 1 configuration), filet du bas (rangée row) */
static void deco(const char *title, u8 kind, u8 row)
{
    u8 i = 0;
    while ((deco_str[i] = title[i]) != 0) ++i;
    deco_kind = kind; deco_row = row;
    bank_call(BANK_PODIUM, deco_title);
    bank_call(BANK_PODIUM, deco_frame);
}

static void set_attr_rows(u8 y0, u8 y1, u8 pal)
{
    u8 ay, ax, v = (u8)(pal | (pal << 2) | (pal << 4) | (pal << 6));
    for (ay = (u8)(y0 >> 2); ay <= (u8)(y1 >> 2); ++ay) {
        vram_adr((u16)(0x23C0 + ay * 8));
        for (ax = 0; ax < 8; ++ax) vram_put(v);
    }
}

/* logo géant sur deux lignes : « ROYAL » (lettres 0 à 4) puis « MARTINOT »
   (lettres 6 à 13), centrés ; chaque lettre fait 2 x 2 tuiles */
static void logo_line(u8 x, u8 y, u8 first, u8 n)
{
    u8 i;
    vram_adr(NTADR(x, y));
    for (i = first; i < first + n; ++i) { vram_put(logo_tiles[i * 4]); vram_put(logo_tiles[i * 4 + 1]); }
    vram_adr(NTADR(x, y + 1));
    for (i = first; i < first + n; ++i) { vram_put(logo_tiles[i * 4 + 2]); vram_put(logo_tiles[i * 4 + 3]); }
}
static void draw_logo(u8 y)
{
    logo_line(11, y, 0, 5);
    logo_line(8, (u8)(y + 2), 6, 8);
}

/* ---------------------------------------------------------------------- */
/* Titre                                                                   */
u8 title_cur;
static u8 seq_from;   /* (3.71) 1 : on vient des séquences cachées */
static const char * const title_items[5] = { "JOUER", "CRÉER UN JOUEUR", "SCÉNARIOS", "MODE D'EMPLOI", "PALMARÈS" };   /* (3.90 : CRÉER UN JOUEUR) */   /* (3.88 : SCÉNARIOS ; le code de reprise reste sur SELECT) */   /* (3.71 : à nouveau, à la place de l'onglet SEQUENCES ; aussi sur SELECT) */

u16 __fastcall__ msave_ok(u16 unused); void msave_load_cfg(void); void __fastcall__ msave_mode(u8 m);   /* career.c */
static u8 comp_saved(void); static void code_go(void);   /* (3.47) reprise rapide de la compétition */
static u8 opts_loaded;
void title_screen(void)
{
    u8 i;
    SV(sv_check);
    if (seq_from) { seq_from = 0; title_cur = 0; }   /* (3.71) retour des séquences cachées : leur curseur partageait title_cur */
    if (sv.nude) nude_unlocked = 1;
    menu_bk_pick();              /* fond des menus au hasard (3.94e : à chaque écran titre ; avant : à l'allumage) */
    if (!opts_loaded) {
        /* derniers réglages du menu (cartouche à pile), bornés par sécurité */
        opts_loaded = 1;
        if (far_call(BANK_X2, (void *)so_load, 0)) {
            for (i = 0; i < NOPT; ++i) if (opt_val[i] >= opt_max[i]) opt_val[i] = 0;
            if (opt_val[O_ENV] == ENV_NUDE && (!nude_unlocked || opt_val[O_P1] == 16 || opt_val[O_P2] == 16)) opt_val[O_ENV] = 0;
        }
        snd_set(opt_val[O_SOUND]);
    }
    screen_begin();
    set_attr_rows(0, 7, 2);
    draw_logo(2);
    bank_call(BANK_EXTRAS, title_court);    /* court en perspective (rangées 8-13), sous la balle (3.87 : extras.c, banque 3) */
    txt_at(6, 7, "GRAND SLAM PRESTIGE");
    for (i = 0; i < 4; ++i) {
        vram_adr(NTADR(14, 8 + i));
        vram_put(bigball_tiles[i * 4]); vram_put(bigball_tiles[i * 4 + 1]);
        vram_put(bigball_tiles[i * 4 + 2]); vram_put(bigball_tiles[i * 4 + 3]);
    }
    set_attr_rows(8, 11, 2);
    txt_at(4, 14, "PLATINUM DIAMOND EDITION");
    /* (3.90 : rangées 24-27 en palette normale : onglet PALMARÈS en rangée 24) */
    deco_row = 15; bank_call(BANK_PODIUM, deco_filet);
    deco_row = 25; bank_call(BANK_PODIUM, deco_filet);
    pal_buf[9] = 0x27; pal_buf[10] = 0x28; pal_buf[11] = 0x30;   /* logo et balle : couleurs d'origine */
    for (i = 0; i < 5; ++i) txt_at(9, (u8)(16 + i * 2), title_items[i]);   /* (3.90 : 5 onglets, rangées 16 à 24 ; filet du bas en 25) */
    /* match interrompu (console éteinte) : on peut le reprendre */
    t_foot = far_call(BANK_CAR, (void *)msave_ok, 0) ? "B : REPRENDRE LE MATCH" : comp_saved() ? "B : REPRENDRE LA COMPÉTITION" : "HAUT/BAS PUIS A - START";   /* (3.47 : ou la compétition) */
    txt_at(4, 26, t_foot);   /* (3.94e : clignote, screens_tick) */
    txt_at(4, 27, "(C) 2026 BRUNO MARTINOT");
    ppu_on();
    if (music_cur != MUS_TITLE) music_play(MUS_TITLE);   /* même marche qu'au menu, sans reprise */
    scr_state = SS_TITLE;
    idle = 0;
}

/* ---------------------------------------------------------------------- */
/* Configuration                                                           */
/* liste des réglages centrée verticalement entre les filets (rangées 4 à
   21) : première rangée selon le nombre de lignes */
#define MY0 ((u8)(5 + ((u8)(17 - nvis) >> 1)))   /* (3.95 : rangées 5 à 21, sous le titre et son filet ; 13 lignes au plus) */
/* (2.96) balle de tennis en fond des réglages (extra2.c) : les espaces du
   texte y laissent voir la balle */
void mb_draw_f(void); u16 __fastcall__ mb_fix_buf_f(u16 xy); u16 __fastcall__ mb_fix_txt_f(u16 xy);
static void mbt(u8 x, u8 y, const char *t, u8 n)
{
    u8 l = vram_len;
    vbuf_text(x, y, t, n);
    if (vram_len != l) { mb_n = n; far_call(BANK_X2, (void *)mb_fix_buf_f, (u16)(x | (y << 8))); }
}
static void mtx(u8 x, u8 y, const char *t)
{
    txt_at(x, y, t);
    mb_s = t; far_call(BANK_X2, (void *)mb_fix_txt_f, (u16)(x | (y << 8)));
}
static u8 rd_row, rd_n;
static u8 hl_cur;             /* ligne affichée surlignée ($FF : aucune ; mis à $FF par le dessin complet, avant tout usage : 3.98, hors de DATA, place en banque fixe) */
static void menu_draw_row(u8 i, u8 direct)
{
    txt_off = (u8)(i == cursor ? 0x40 : 0);   /* ligne choisie : police surlignée */
    if (direct) {
        pad_text(row_label(vis[i]), 13);   /* (3.83) libellé recopié en RAM : mb_fix_txt_f (banque 30) lisait le texte de la banque 1 à la même adresse dans la sienne (« NIVEAU C U ») */
        mtx(3, (u8)(MY0 + i), line);
    }
    pad_text(opt_text(vis[i]), 15);
    if (direct) {
        mtx(16, (u8)(MY0 + i), line);   /* (2.96 : plus d'accolades de groupe en colonne 2) */
        if (i == cursor) hl_cur = i;
    }
    else {
        mbt(16, (u8)(MY0 + i), line, 15);
        if (i == cursor) hl_cur = 0xFF;     /* valeur changée : flèches redessinées */
    }
    txt_off = 0;
}
/* ligne i : libellé et valeur, surlignés (on) avec des flèches autour de la
   valeur, ou normaux ; par le tampon VRAM (0 : pas de place cette trame) */
static u8 menu_hl_row(u8 i, u8 on)
{
    static const char ar[2][2] = { { ' ', ' ' }, { '<', '>' } };
    if (vram_len + 50 > VBUF_MAX) return 0;
    txt_off = (u8)(on ? 0x40 : 0);
    pad_text(row_label(vis[i]), 13);
    mbt(3, (u8)(MY0 + i), line, 13);
    pad_text(opt_text(vis[i]), 15);
    mbt(16, (u8)(MY0 + i), line, 15);
    txt_off = 0;
    if (vis[i] != O_START) {
        u8 n = 15;
        while (n && line[n - 1] == ' ') --n;             /* fin de la valeur */
        line[0] = ar[on][0]; mbt(15, (u8)(MY0 + i), line, 1);
        line[0] = ar[on][1]; mbt((u8)(16 + n), (u8)(MY0 + i), line, 1);
    }
    return 1;
}
/* le surlignage suit le curseur (après la réécriture des lignes) */
static void menu_hl_tick(void)
{
    if (rd_row < rd_n) return;
    if (hl_cur != cursor && hl_cur != 0xFF) { if (hl_cur < nvis && !menu_hl_row(hl_cur, 0)) return; hl_cur = 0xFF; }
    if (hl_cur == 0xFF && menu_hl_row(cursor, 1)) hl_cur = cursor;
}

/* Changement de mode (ou de compétition, d'exercice) : la liste des lignes
   change. Au lieu de couper l'écran pour tout reconstruire (éclair noir), on
   réécrit les lignes par le tampon VRAM, deux par trame environ. */
static void menu_soft(void)
{
    u8 o = vis[cursor], i;
    build_visible();
    hl_cur = 0xFF;              /* toutes les lignes sont réécrites : surlignage ensuite */
    /* le curseur reste sur l'option changée, même si des lignes
       apparaissent ou disparaissent au-dessus (il sautait d'une ligne) */
    for (i = 0; i < nvis; ++i) if (vis[i] == o) cursor = i;
    if (cursor >= nvis) cursor = 0;
    rd_n = 17;                  /* (la liste se recentre : toutes les rangées 5 à 21) */
    rd_row = 0;
}
static void menu_soft_tick(void)
{
    u8 i;
    while (rd_row < rd_n && vram_len + 40 <= VBUF_MAX) {
        i = (u8)(5 + rd_row++ - MY0);       /* rangée : 4 + rd_row */
        pad_text(i < nvis ? row_label(vis[i]) : (const char *)"", 13);   /* (JOUEURS aussi) */
        mbt(3, (u8)(4 + rd_row), line, 13);
        pad_text(i < nvis ? opt_text(vis[i]) : (const char *)"", 15);
        mbt(16, (u8)(4 + rd_row), line, 15);
        line[0] = ' '; mbt(15, (u8)(4 + rd_row), line, 1); mbt(31, (u8)(4 + rd_row), line, 1);
    }
}

/* Bas du menu (rangées 24 à 27) : aide de la ligne choisie (2 lignes,
   selon sa valeur ; joueurs : leur style), puis les touches ; sur la ligne
   COMPETITION : explication de la compétition en 4 lignes (comp_desc,
   banque 5). Redessiné une ligne par trame (budget VBlank) quand la ligne
   ou la valeur change. */
extern u8 help_o, help_v;
u8 __fastcall__ menu_help(u8 r);
#pragma bss-name (push, "WBSS")
static u8 info_o, info_v, info_row;
#pragma bss-name (pop)
static void info_line(u8 r)
{
    if (info_o == O_COMP) COMP(comp_desc, (u8)(info_v * 4 + r));
    else if (r < 2) { help_o = info_o; help_v = info_v; (void)far_call(BANK_GMI, (void *)menu_help, r); }
    else COMP(comp_desc, (u8)(NCT * 4 + r));          /* touches */
}
static void menu_info_tick(void)
{
    u8 o = vis[cursor];
    u8 v = help_val(o);
    if (o != info_o || v != info_v) { info_o = o; info_v = v; info_row = 0; }
    while (info_row < 4 && vram_len + 32 <= VBUF_MAX) {
        info_line(info_row);
        mbt(2, (u8)(24 + info_row), comp_l1, 28);
        ++info_row;
    }
}

/* réglages et choix faits : la suite du parcours */
static void setup_cfg(u8 mode);
static void go_match(void);
/* (3.88) scénarios (scen.c, banque 14) */
extern u8 scn_on;
u8 __fastcall__ scen_build(u8 unused); u8 __fastcall__ scen_tick(u8 pad);
u8 __fastcall__ scen_cfg(u8 unused); u8 __fastcall__ scen_done(u8 unused);
void present_screen(void);
static void scen_screen(void)
{
    scn_on = 0;
    screen_begin();
    deco("SCÉNARIOS", 0, 24 | 0x80);   /* (3.95 : pas de filet sous le titre, rangées 2-3 : la liste occupe les rangées 4 à 19) */
    far_call(BANK_GMI, (void *)scen_build, 0);
    ppu_on();
    scr_state = SS_SCEN;
}
/* le match du scénario choisi : réglages, score de départ (mresume 3 :
   mres_f, susp.s) ; d'abord l'affiche, ou directement (rejouer) */
static void scen_go(u8 poster)
{
    extern u8 mresume;
    setup_cfg(MODE_1P);
    far_call(BANK_GMI, (void *)scen_cfg, 0);
    mresume = 3;
    if (poster) present_screen(); else go_match();
}
static void cust_screen(u8 first);
void present_screen(void);
static void menu_go(void)
{
    u8 v = opt_val[O_MODE];
    (void)far_call(BANK_X2, (void *)so_save, 0);   /* mémorise les réglages */
    if (v == MODE_COMP) { cust_screen(1); return; }  /* (joueur personnalisé, puis la compétition) */
    setup_cfg(v);
    if (v == MODE_TRAIN || v == MODE_DEMO) go_match();
    else present_screen();
}
static void cust_screen(u8 first)
{
    screen_begin();
    deco("TON JOUEUR", 0, 24);
    far_call(BANK_CAR, (void *)cust_build, first);   /* (lit opt_val) */
    ppu_on();
    scr_state = SS_CUSTOM;
}
static void menu_screen(void)
{
    u8 i;
    scn_on = 0;
    bank_call(BANK_CAR, cust_reset);    /* (personnages d'origine hors compétition) */
    menu_pg = 0;
    build_visible();
    rd_row = rd_n = 0;
    screen_begin();
    deco("RÉGLAGES", 1, 0x80);                   /* (2.96 : sans filet du bas ; 3.95 : ni sous le titre, la balle de fond y passe) */
    bank_call(BANK_X2, mb_draw_f);               /* balle en fond, filet du haut effacé (extra2.c) */
    bank_call(BANK_CDS, port_load);   /* (3.87 : rato.c) */
    for (i = 0; i < nvis; ++i) menu_draw_row(i, 1);
    info_o = vis[cursor]; info_v = opt_val[info_o];
    for (info_row = 0; info_row < 4; ++info_row) { info_line(info_row); mtx(2, (u8)(24 + info_row), comp_l1); }
    far_call(BANK_PODIUM, (void *)port_pal, opt_val[O_P1]);
    far_call(BANK_PODIUM, (void *)port_pal, (u8)(32 + opt_val[O_P2]));
    ppu_on();
    scr_state = SS_MENU;
    menu_music();
}

static void menu_sprites(void)
{
    static const u8 bounce[8] = { 0, 1, 2, 3, 3, 2, 1, 0 };
    menu_hl_tick();
    spr_begin();
    /* balle qui rebondit (sur la première ligne, sans monter : elle
       croiserait le bas des portraits, 9 sprites sur une même ligne) */
    spr1(9, (u8)(MY0 * 8 + cursor * 8 - 1 - (cursor || MY0 > 5 ? bounce[(frame_cnt >> 2) & 7] : 0)), (u8)(ball_base + 8), 2);   /* (3.76 : balle jaune, palette 2) */
    bank_call(27, menu_marks);              /* pastille de la surface, vignette du lieu (menumk.c ; 3.94e : banque 27, place pour le titre) */
    /* plus de portraits des joueurs de part et d'autre du titre : les
       joueurs se choisissent sur l'affiche VS, après les réglages (pick.c) */
    spr_end();
}

static u8 unused_char(u8 a, u8 b, u8 c)
{
    u8 i;
    for (i = 0; i < NCHARS; ++i) if (i != a && i != b && i != c) return i;
    return 0;
}

static void base_cfg(void)
{
    u8 f = opt_val[O_FMT], i;
    cfg.surface = opt_val[O_SURF];
    cfg.env = opt_val[O_ENV];
    cfg.cond = opt_val[O_COND];
    /* cohérence météo / lieu (CDC 6.3) : pas de pluie en salle */
    if (cfg.env == ENV_HALL && cfg.cond >= COND_RAIN) cfg.cond = COND_DAY;
    cfg.sets_to_win = (u8)(f == 1 ? 2 : f == 2 ? 3 : 1);
    cfg.games_per_set = (u8)(f == 3 ? 4 : 6);
    cfg.replays = opt_val[O_REPLAY];
    cfg.gspeed = opt_val[O_GSPEED];
    cfg.fatigue = (u8)(opt_val[O_FATIG] ? 10 : 0);   /* (3.94b : le seuil, game.c) */
    cfg.view = opt_val[O_VIEW];
    cfg.demo = 0;
    cfg.mode = GM_MATCH;
    cfg.doubles = 0;
    for (i = 0; i < 4; ++i) { cfg.level[i] = opt_val[O_LEVEL]; cfg.ctrl[i] = CTRL_CPU; }
    cfg.ctrl[0] = CTRL_PAD1;
}

static void setup_cfg(u8 mode)
{
    base_cfg();
    cfg.doubles = opt_val[O_TYPE];
    cfg.chr[0] = opt_val[O_P1];
    cfg.chr[1] = opt_val[O_P2];
    if (cfg.chr[1] == cfg.chr[0]) cfg.chr[1] = unused_char(cfg.chr[0], 255, 255);
    cfg.chr[2] = unused_char(cfg.chr[0], cfg.chr[1], 255);
    cfg.chr[3] = unused_char(cfg.chr[0], cfg.chr[1], cfg.chr[2]);
    switch (mode) {
    case MODE_1P: cfg.doubles = 0; break;     /* le double avec partenaire CPU : mode en équipe */
    case MODE_2P: cfg.ctrl[1] = CTRL_PAD2; break;
    case MODE_2P_TEAM:
        /* deux joueurs dans la même équipe : toujours un double ; JOUEUR 2 est
           le personnage de la manette 2, les adversaires CPU sont tirés à part */
        cfg.doubles = 1;
        /* partenaire joué par la manette 2 ou par l'ordinateur */
        cfg.ctrl[2] = opt_val[O_CPART] ? CTRL_PAD2 : CTRL_CPU;
        if (!cfg.level[2]) cfg.level[2] = 1;   /* équipier CPU : au moins NORMAL, réactif même contre des adversaires faciles */
        cfg.chr[2] = opt_val[O_P2] == cfg.chr[0] ? unused_char(cfg.chr[0], 255, 255) : opt_val[O_P2];
        cfg.chr[1] = unused_char(cfg.chr[0], cfg.chr[2], 255);
        cfg.chr[3] = unused_char(cfg.chr[0], cfg.chr[1], cfg.chr[2]);
        break;
    case MODE_TRAIN:
        cfg.mode = GM_TRAIN;
        cfg.doubles = 0;
        cfg.fatigue = 0;               /* pas de fatigue à l'entraînement */
        cfg.ex = opt_val[O_EX];
        cfg.ex_side = opt_val[O_SIDE];
        cfg.ex_speed = opt_val[O_SPEED];
        cfg.ex_spin = opt_val[O_SPIN];
        cfg.ex_count = count_val[opt_val[O_COUNT]];
        cfg.chr[1] = unused_char(cfg.chr[0], 255, 255);
        break;
    case MODE_DEMO:
        cfg.ctrl[0] = CTRL_CPU;
        cfg.demo = 1;
        cfg.gspeed = 1;
        /* (3.71) niveau choisi au menu pour les deux équipes (avant : toujours Expert contre Normal, la ligne NIVEAU CPU ne servait à rien) */
        break;
    }
    last_mode = mode;
}

/* (3.81) rang mondial : world_rank_f, world_txt_f (3.88 : wrank.c, banque 14) */
u16 __fastcall__ world_rank_f(u16 c_lv);
u16 __fastcall__ sea_stage_f(u16 op);   /* (4.00, seastage.c, banque 24) */

/* ---------------------------------------------------------------------- */
/* (3.82) Compétition à plusieurs joueurs humains, matchs en plusieurs     */
/* sets contre l'ordinateur : à la fin d'un set, le match est suspendu     */
/* (score, statistiques, durées, avertissements gardés dans un            */
/* emplacement par joueur humain) et le tour passe au joueur suivant ;     */
/* chacun reprend son match au set suivant, à son tour. Entre joueurs      */
/* humains, le match se joue d'une traite (comp_susp, comp.c).             */
extern u8 mresume, c_me;
#pragma zpsym("c_me")
#define c_susp (*(u8 *)0x017F)        /* bit k : match du joueur humain k suspendu (emplacements : susp.s) */
u16 __fastcall__ slot_io_f(u16 wr);    /* (susp.s, même banque) */
void susp_page(void);                  /* page du prochain match : son match en cours */
u8 susp_mine(void);                    /* son match est-il suspendu ? */
void susp_go(void);                    /* (banque 20) fin du set : match rangé, au joueur suivant */
extern u8 pod_buf[];

void comp_cfg(void)
{
    u8 o = COMP(comp_opponent, 0);
    base_cfg();
    cfg.chr[0] = c_pl[0];
    cfg.chr[1] = c_pl[o];
    cfg.level[1] = COMP(comp_level, 0);
    if (c_dbl) {
        /* double : partenaire du joueur (CPU) et partenaire de l'adversaire */
        cfg.doubles = 1;
        cfg.chr[2] = c_pl2[0];
        cfg.chr[3] = c_pl2[o];
        cfg.level[3] = cfg.level[1];
        cfg.level[2] = (u8)(c_lvl ? c_lvl : 1);
        if (c_hum2) cfg.ctrl[2] = CTRL_PAD2;    /* partenaire joué par la manette 2 */
    }
    cfg.surface = COMP(comp_surface, 0);
    cfg.env = c_env;
    cfg.view = opt_val[O_VIEW];
    cfg.cond = c_cond;
    if (cfg.env == ENV_HALL && cfg.cond == COND_RAIN) cfg.cond = COND_DAY;
    cfg.sets_to_win = (u8)(c_fmt == 1 ? 2 : c_fmt == 2 ? 3 : 1);
    cfg.games_per_set = (u8)(c_fmt == 3 ? 4 : 6);
    COMP(comp_ctrl, o);                 /* à deux joueurs humains : le joueur du tour, les manettes */
    last_mode = MODE_COMP;
    if (susp_mine()) mresume = 2;   /* (3.82) son match suspendu reprend (mres_f, susp.s) */
}

/* ---------------------------------------------------------------------- */
/* Présentation avant le match (CDC 7.5)                                   */
void vs_build(void);
u16 __fastcall__ venue_mus_f(u16 a);
void fly_build(void); u16 __fastcall__ fly_tick(u16 pad);   /* fly.c, banque 20 */
void vs_texts(void); void fiche_tick(void); u16 __fastcall__ car_end_text(u16 y);   /* career.c, banque 19 */
static u16 brk_t;            /* (aussi : temps de l'entrée de l'affiche VS) */
#define brk_alt (pod_buf[127])    /* (3.82) fin de set : 1 + le joueur humain suivant (match suspendu), 0 : reprise ; (après les emplacements, susp.s) */
u8 __fastcall__ vs_anim(u8 t);
u16 __fastcall__ tip_pick(u16 hum);   /* (3.94f) astuce ou rappel des touches (tippick.c) */
void present_screen(void)
{
    u8 fin;
    screen_begin();
    people_tiles((u8)(cfg.env == ENV_NUDE));
    pal_set_player(0, cfg.chr[0]);
    pal_set_player(1, cfg.chr[1]);
    bank_call(BANK_PODIUM, vs_build);   /* (club nudiste : les bustes en silhouettes, menuart.c) */
    if (last_mode == MODE_COMP) {
        COMP(comp_stage_name, 0);   /* (3.95 : rangées 2 et 3, la mini NES rogne le haut : l'étape et le tour, sinon le nom de la compétition et l'étape) */
        if (comp_l2[0]) { txt_at(3, 2, comp_l1); txt_at(3, 3, comp_l2); }
        else { txt_at(3, 3, comp_l1); COMP(comp_cname, c_type); txt_at(3, 2, comp_l2); }
    } else txt_at(3, 2, scn_on ? "SCÉNARIO" : cfg.doubles ? "MATCH DE DOUBLE" : "MATCH AMICAL");
    fin = (u8)(last_mode == MODE_COMP && is_final());   /* (avant vs_texts : la fiche écrit dans comp_l1) */
    far_call(23, (void *)venue_mus_f, (u16)(fin | ((last_mode == MODE_COMP) << 1)));   /* (3.65) finale en nocturne ; musique : Sarabande en finale, sinon celle des menus (3.67, ptmsg.c) */
    bank_call(BANK_CAR, vs_texts);   /* noms, manette ou niveau, style, conditions ; fiche des joueurs (career.c) */
    brk_t = 0; far_call(BANK_PODIUM, (void *)vs_anim, 0);   /* (« CONTRE » : écrit par l'entrée animée) */
    txt_at(5, 27, "A : JOUER   B : RETOUR");   /* (3.71 : centré ; une rangée plus bas, détachée du rappel des touches)*/
    /* (3.16) rappel des touches quand un joueur humain joue ; (3.94f) en
       alternance avec une astuce (tippick.c, banque 29 depuis la 4.00) */
    far_call(29, (void *)tip_pick, (u16)(cfg.ctrl[0] != CTRL_CPU || cfg.ctrl[1] != CTRL_CPU));
    ppu_on();
    scr_state = SS_PRESENT;
}


/* ---------------------------------------------------------------------- */
/* Compétitions : écran d'étape avec tableau ou classement et code         */
static PwData pw;
static char code_buf[PW_LEN + 1];
/* (3.47) reprise rapide : le code de l'étape en cours, gardé par la pile
   après la sauvegarde du match (« C » puis le code ; pod_buf est en RAM de
   cartouche) ; effacé à la fin de la compétition */
extern u8 pod_buf[];
#define CSV (pod_buf + 128)
#pragma static-locals(push, off)
static u8 comp_saved(void)
{
    u8 i;
    if (CSV[0] != 'C') return 0;
    for (i = 0; i < PW_LEN; ++i) code_buf[i] = (char)CSV[1 + i];
    pw_s = code_buf; pw_p = &pw;
    return (u8)far_call(BANK_COMP, (void *)pw_dec_far, 0);
}
#pragma static-locals(pop)

#pragma static-locals(push, off)
static void make_code(void)
{
    u8 o;
    pw.type = c_type; pw.stage = c_stage; pw.seed = c_seed; pw.chr = c_pl[0];
    pw.surf = c_surf; pw.fmt = c_fmt; pw.cond = c_cond; pw.env = c_env; pw.lvl = c_lvl;
    pw.results = c_results; pw.opts = c_opts; pw.trophies = c_trophies; pw.gres = c_gres;
    pw.doubles = c_dbl; pw.partner = (u8)(c_dbl ? c_pl2[0] : 0); pw.hum2 = (u8)(c_hum2 & c_dbl);   /* (à 2 en simple : le code reprend le joueur 1 seul) */
    pw_s = code_buf; pw_p = &pw;
    (void)far_call(BANK_COMP, (void *)pw_enc_far, 0);
    code_buf[PW_LEN] = 0;
    CSV[0] = (u8)'C'; for (o = 0; o < PW_LEN; ++o) CSV[1 + o] = (u8)code_buf[o];   /* (3.47) */
}
#pragma static-locals(pop)

static void comp_screen(void)
{
    u8 o;
    screen_begin();
    deco(ctitle(), 0, 24);
    COMP(comp_stage_name, 0);
    txt_off = 0x40; txt_at(3, 5, comp_l1); txt_off = 0;   /* en or */
    txt_at(3, 6, comp_l2);
    COMP(comp_path, 7);
    if (c_pg) {
        /* page 2 : le tableau ou le classement, sous le titre ; saison, Grand Martinot : page 3, le tableau du tournoi */
        if (c_pg == 2) COMP(comp_draw_ko, 10); else COMP(comp_draw_table, 10);
        txt_at(3, 25, "A : JOUER   B : RETOUR");
        txt_at(3, 26, c_pg == 2 ? "GAUCHE : LE CLASSEMENT" : pg_max() == 2 ? "< LE MATCH    LE TABLEAU >" : "GAUCHE : LE MATCH");
        goto done;
    }
    /* page 1 : le prochain match (lignes espacées) */
    o = COMP(comp_opponent, 0);
    team_label(c_pl[COMP(comp_me, 0)], c_pl2[0], line);
    txt_off = 0x40; txt_at(3, 11, line); txt_off = 0;
    txt_at(10, 11, "CONTRE");   /* (3.90 : noms de 6 lettres) */
    team_label(c_pl[o], c_pl2[o], line);
    txt_at(17, 11, line);
    txt_at(3, 13, "ADVERSAIRE :");
    { u8 lv = COMP(comp_level, 0);   /* (4.00 : pas d'appel de banque dans les arguments d'un autre : le rang n'était jamais écrit, la ligne montrait le tour) */
      far_call(BANK_GMI, (void *)world_rank_f, c_pl[o] | ((u16)lv << 8)); }   /* (3.81) niveau de l'adversaire : son rang mondial (dans comp_l1) */
    far_call(24, (void *)sea_stage_f, 9 | ((u16)c_pl[o] << 8));   /* (4.00) écrit le rang (en saison mondiale, son rang vivant, comme sur l'affiche), puis rétablit le nom du tour (is_final) */
    txt_at(3, 15, surf_name[COMP(comp_surface, 0)]);
    txt_at(16, 15, env_name[c_env]);   /* (2.98 : un seul espace après TERRE BATTUE) */
    make_code();
    txt_at(3, 22, "CODE :");
    vram_adr(NTADR(10, 22));
    for (o = 0; o < PW_LEN; ++o) { vram_put((u8)code_buf[o]); if (o == 3 || o == 7) vram_put(' '); }
    if (c_dbl) txt_at(3, 23, c_hum2 ? "DOUBLE À 2 JOUEURS" : "COMPÉTITION EN DOUBLE");
    susp_page();   /* (3.82) match suspendu à la fin d'un set : « MATCH EN COURS : 1-0 » (susp.s) */
    txt_at(3, 25, "A : JOUER   B : RETOUR");
    txt_at(3, 26, pg_max() == 2 ? "DROITE : LE CLASSEMENT" : "DROITE : LE TABLEAU");
done:
    {   /* médailles des 3 premiers (classements) : or, argent, bronze */
        static const u8 med[9] = { 0x28, 0x18, 0x38,  0x10, 0x00, 0x30,  0x17, 0x07, 0x27 };   /* (couleur 1 : disque, 3 : reflet) */
        for (o = 0; o < 9; ++o) pal_buf[17 + (o / 3) * 4 + o % 3] = med[o];
    }
    ppu_on();
    if (is_final()) { if (music_cur != MUS_FINAL) music_play(MUS_FINAL); }
    else if (music_cur == MUS_FINAL) music_play(MUS_NONE);
    scr_state = SS_COMP;
}

static u8 was_unlocked;
extern u8 pod_busy;             /* podium.c : cérémonie du Grand Martinot en cours */
/* Fin de compétition : victoire = podium (banque BANK_PODIUM) ; sinon,
   classement et joueur déçu */
static const char * const rank_txt[6] = { "", "VAINQUEUR !", "FINALISTE", "DEMI-FINALISTE", "4E", "ÉLIMINÉ" };
void comp_end_screen(void)
{
    char b[6];
    if (scr_state != SS_PODW) SV(sv_comp_end);   /* (avant l'écran : les points de la carrière ; 3.50 : pas une 2e fois après le plan large) */
    screen_begin();
    /* (3.50) compétition classique gagnée : d'abord le podium sur le vrai
       court, à la taille du match (podwide.s : court, joueurs, fanfare), puis le gros plan */
    if (scr_state != SS_PODW && c_rank == 1 && c_type < CT_GRAND) { bank_call(23, podw_build); scr_state = SS_PODW; return; }
    was_unlocked = nude_unlocked;
    if (c_rank == 1) {
        nude_unlocked = 1;
        pod_new = (u8)!was_unlocked;
        bank_call(BANK_PODIUM, podium_build);
        far_call(BANK_CAR, (void *)car_end_text, pod_new ? 0x105 : 0x107);   /* (sous le titre ; 3.94 : une seule ligne, $100 ; rangée 5 quand « VAINQUEUR ! NUDISTE DEBLOQUE ! » occupe la 6) */
    } else {
        pal_set_player(0, c_pl[0]);
        deco(ctitle(), 0, 24);   /* (3.83) titre doré et cadre, comme la page du tableau (avant : texte nu en haut) */
        if (c_dbl) { team_label(c_pl[0], c_pl2[0], b); txt_at(5, 5, b); txt_at(11, 5, "(DOUBLE)"); }
        if (c_type == CT_LEAGUE || c_type == CT_SEASON || c_type >= CT_GRAND) {
            txt_at(5, 6, "CLASSEMENT FINAL :");
            num2(b, c_rank); b[2] = 'E'; b[3] = 0;
            txt_at(24, 6, b);   /* (3.83 : « :15E » collé) */
            c_stage = (u8)(c_type == CT_LEAGUE ? 5 : 99);   /* toutes les étapes (tableau limité au dernier tournoi) */
            COMP(comp_draw_table, 11);
        } else {
            txt_at(5, 6, rank_txt[c_rank > 5 ? 5 : c_rank]);
            if (c_type == CT_GROUPS && c_rank == 5) txt_at(5, 7, "EN PHASE DE POULES");
        }
        bank_call(4, last_match);       /* (3.85) le dernier match : vainqueur et score (manual.c) */
        far_call(6, (void *)comp_lost, 0);   /* (3.50 : rang, trophées, carrière ; 3.87 : complost.c, banque 15) */
    }
    ppu_on();
    if (scr_state != SS_PODW) music_play(c_rank == 1 ? MUS_VICTORY : MUS_DEFEAT);   /* (3.50 : après le plan large, la fanfare continue) */
    if (c_rank == 1) sfx_crowd(7);
    c_active = 0;
    CSV[0] = 0;                         /* (3.47) plus de reprise rapide */
    scr_state = SS_COMP_END;
}

static void comp_end_sprites(void)
{
    if (c_rank == 1) { bank_call(BANK_PODIUM, podium_sprites); return; }
    spr_begin();
    spr_person(200, 195, c_pl[0], 1, POSE_SAD, 0, 0);   /* (3.83 : debout sur le filet du cadre) */
    spr_end();
}

void start_comp(void)
{
    far_call(BANK_PICK, (void *)comp_opts_f, 0);   /* (réglages -> compétition : pick.c, banque 29, banque 1 pleine) */
    COMP(comp_new, 0);
    bank_call(BANK_CAR, cust_apply);    /* joueur personnalisé (après comp_new, qui place les joueurs humains) */
    if (c_type >= CT_GRAND) {
        /* Grand Martinot, Martinworld Tour : bande-annonce (banque 21) */
        screen_begin();
        bank_call(BANK_TEASER, teaser_build);
        scr_state = SS_TEASER;
        return;
    }
    comp_next();
}

/* ---------------------------------------------------------------------- */
/* Saisie d'un code                                                        */
static u8 code_pos;
static void code_screen(void)
{
    u8 i;
    screen_begin();
    deco("REPRISE", 0, 24);
    txt_at(8, 5, "CODE DE REPRISE");   /* (3.71 : centré) */
    for (i = 0; i < PW_LEN; ++i) code_buf[i] = 'A';
    code_buf[PW_LEN] = 0;
    code_pos = 0;
    txt_at(9, 10, code_buf);
    txt_at(3, 19, "HAUT/BAS : CARACTÈRE");
    txt_at(3, 20, "GAUCHE/DROITE : POSITION");
    txt_at(3, 21, "START : VALIDER");
    txt_at(3, 22, "B : RETOUR");
    ppu_on();
    scr_state = SS_CODE;
}

static void code_tick(void)
{
    static const char al[] = PW_ALPHA;
    u8 i, idx = 0;
    for (i = 0; i < 32; ++i) if (al[i] == code_buf[code_pos]) idx = i;
    if (pad1_new & PAD_UP)    { idx = (u8)((idx + 1) & 31); sfx_menu_move(); }
    if (pad1_new & PAD_DOWN)  { idx = (u8)((idx + 31) & 31); sfx_menu_move(); }
    code_buf[code_pos] = al[idx];
    if ((pad1_new & PAD_RIGHT) && code_pos < PW_LEN - 1) ++code_pos;
    if ((pad1_new & PAD_LEFT) && code_pos > 0) --code_pos;
    vbuf_reset();
    vbuf_text(9, 10, code_buf, PW_LEN);
    if (pad1_new & PAD_B) { sfx_menu_back(); title_screen(); return; }
    if (pad1_new & PAD_START) {
        pw_s = code_buf; pw_p = &pw;
        if ((u8)far_call(BANK_COMP, (void *)pw_dec_far, 0)) { code_go(); return; }
        sfx_menu_no();   /* (3.94e : le son « impossible » des menus ; avant : la faute du match) */
        vbuf_text(9, 13, "CODE INVALIDE", 13);
    }
    spr_begin();
    spr1((u8)(9 * 8 + code_pos * 8), 90, 3, 3);
    spr_end();
}
/* code valable (pw) : la compétition reprend à son étape */
static void code_go(void)
{
    c_type = pw.type; c_stage = pw.stage; c_seed = pw.seed; c_pl[0] = pw.chr;
    c_surf = pw.surf; c_fmt = pw.fmt; c_cond = pw.cond; c_env = pw.env; c_lvl = pw.lvl;
    c_results = pw.results; c_opts = pw.opts; c_trophies = pw.trophies; c_gres = pw.gres; c_slam = 0;
    c_dbl = pw.doubles; c_pl2[0] = pw.partner; c_hum2 = pw.hum2; c_nh = 1; c_susp = 0;   /* (le code reprend le joueur 1 seul ; 3.82 : sans match suspendu) */
    if (c_trophies) nude_unlocked = 1;     /* un trophée débloque le club nudiste */
    COMP(comp_build, 0);
    bank_call(BANK_CAR, cust_apply);
    opt_val[O_P1] = c_pl[0];
    sfx_menu_ok();
    comp_next();
}

/* ---------------------------------------------------------------------- */
/* Résultats                                                               */
u16 __fastcall__ stats_page_f(u16 mode);   /* (3.77b) tableau des sets et statistiques (train.c, banque 20) */
extern u8 st_close;
u16 __fastcall__ res_alt_f(u16 ph);   /* (3.18c, palbank.c) */                /* (train.c, banque 20) */


static u8 sets_done(void)
{
    u8 n = 0;
    while (n < 5 && (sc_hist[n][0] | sc_hist[n][1])) ++n;
    return n;
}
/* Fin d'un set : récapitulatif, puis reprise du match (A, ou après 10 s) */
u16 __fastcall__ setb_title_f(u16 nm);   /* (4.00, setbt.c, banque 24) */
static void setbreak_screen(void)
{
    u8 n;
    char b[6];
    cds_sc = 0;                         /* (3.34) un nouveau set commence : nouveau coup du set */
    screen_begin();
    deco("FIN DE SET", 0, 26);          /* (titre et cadre comme les autres écrans ; 3.77b : filet rangée 26) */
    n = sets_done();
    /* vainqueur du set : celui qui a le plus de jeux dans le dernier set */
    n = (u8)(sc_hist[n - 1][1] > sc_hist[n - 1][0]);
    if (cfg.doubles) team_label(cfg.chr[n], cfg.chr[n + 2], line); else team_label(cfg.chr[n], 255, line);
    far_call(24, (void *)setb_title_f, (u16)line);   /* (4.00) « 1ER SET POUR ALEX », en or, centré (setbt.c ; avant : places fixes) */
    far_call(BANK_TRAIN, (void *)stats_page_f, 0);   /* (3.77b) tableau des sets et statistiques (train.c) */
    txt_at(2, 25, "AU SERVICE :");
    if (cfg.doubles) team_label(cfg.chr[sc_server], cfg.chr[sc_server + 2], line); else team_label(cfg.chr[sc_server], 255, line);
    txt_at(15, 25, line);
    /* (3.82) compétition à plusieurs : le match est suspendu, au tour du joueur suivant */
    brk_alt = (u8)(last_mode == MODE_COMP && cfg.ctrl[1] == CTRL_CPU ? COMP(comp_susp, 0) : 0);   /* (contre un autre joueur humain : d'une traite) */
    if (brk_alt) {
        txt_at(2, 27, "UN BOUTON : JOUEUR  , À TOI");
        b[0] = (char)('0' + brk_alt);
        txt_at(21, 27, b);
    } else txt_at(5, 27, "UN BOUTON : REPRENDRE");   /* (3.71 : centré ; 3.77b : sous le filet, rangée 26) */
    ppu_on();
    music_play(MUS_BREAK);              /* petit interlude, coupé à la reprise */
    brk_t = 0;
    scr_state = SS_SETBREAK;
}

u16 __fastcall__ res_hide_f(u16 a);   /* (3.70, train.c) */
u16 __fastcall__ res_show_f(u16 a);
u16 __fastcall__ fin_card_f(u16 w);
u16 __fastcall__ fin_quote_f(u16 w);   /* (3.96, fquote.s, banque 20) */
static void results_screen(void)
{
    u8 w = sc_winner;
    screen_begin();
    far_call(20, (void *)fin_quote_f, w);        /* (3.96) commentaire selon le score, rangée 9 (fquote.s) */
    far_call(11, (void *)fin_card_f, w);         /* (3.95) « JEU SET ET MATCH » en grand, avant le tableau (fincard.c) */
    people_tiles((u8)(cfg.env == ENV_NUDE));
    pal_set_player(0, cfg.chr[0]);
    pal_set_player(1, cfg.chr[1]);
    deco("RÉSULTAT", 0, 26);
    txt_off = 0x40;                              /* en or */
    txt_at(8, 5, "VICTOIRE DE");
    if (cfg.doubles) { team_label(cfg.chr[w], cfg.chr[w + 2], line); txt_at(20, 5, line); }   /* (3.11 : en double, l'équipe) */
    else txt_at(20, 5, chr_nm(cfg.chr[w]));
    txt_off = 0;
    far_call(BANK_TRAIN, (void *)stats_page_f, 1);   /* (3.77b) tableau des sets et statistiques (train.c) */
    far_call(BANK_PICK, (void *)res_alt_f, 2);   /* plus long échange, rangée 25 (palbank.c) */
    if (!(sp_new & 2)) txt_at(7, 26, " NE PAS ÉTEINDRE ");   /* (3.94f) palmarès enregistré (sv_after_match) : SAUVEGARDÉ une fois le tableau rempli (res_show_f) ; la rangée sert sinon à « NOUVEAU DÉFI RÉUSSI ! » */
    if (last_mode == MODE_COMP) txt_at(4, 27, "A : CONTINUER");
    else txt_at(4, 27, "A : REVANCHE   B : MENU");
    far_call(BANK_TRAIN, (void *)res_hide_f, 0);   /* (3.70) le tableau se remplit ligne par ligne (train.c) */
    ppu_on();
    scr_state = SS_RESULTS;
}

/* vainqueur(s) en joie, perdant(s) déçu(s) (CDC 7.5) */
static void results_sprites(void)
{
    u8 w = sc_winner, joy = (u8)((frame_cnt >> 4) & 1 ? POSE_JOY : POSE_SERVE);
    u8 sad = (u8)(cfg.env == ENV_NUDE ? POSE_IDLE : POSE_SAD);   /* (pas de pose triste au naturel : le perdant était rhabillé) */
    (void)sad;
    spr_begin();
    /* (3.77b) le vainqueur à gauche du tableau des sets (et son partenaire
       à droite, en double) */
    spr_person(16, 78, cfg.chr[w], 1, joy, 0, w);
    if (cfg.doubles) spr_person(242, 78, cfg.chr[w + 2], 1, joy, 1, w);
    spr_end();
}

static void training_results(void)
{
    char b[4];
    screen_begin();
    deco("ENTRAÎNEMENT", 0, 24);
    txt_at(8, 5, "FIN DE L'EXERCICE");
    txt_at(6, 7, ex_name[cfg.ex]);
    txt_at(6, 10, cfg.ex == EX_STREAK ? "MEILLEURE SÉRIE :" : "POINTS :");
    num2(b, tr_score); b[2] = 0; txt_at(24, 10, b);
    if (cfg.ex != EX_STREAK) { txt_at(6, 12, "BALLES :"); num2(b, tr_total); txt_at(24, 12, b); }
    b[3] = (char)far_call(4, (void *)rec_line, 0x100);   /* (3.85) record d'avant l'exercice (manual.c) */
    SV(sv_after_train);
    far_call(4, (void *)rec_line, (u8)b[3]);            /* ligne RECORD, « NOUVEAU RECORD ! » s'il est battu */
    if (cfg.ex == EX_PLACE && tr_total) {   /* (3.47) part des balles bien placées */
        txt_at(6, 16, "BIEN PLACÉES :");
        if (tr_score >= tr_total) txt_at(24, 16, "100 %"); else { num2(b, (u8)((u16)tr_score * 100 / tr_total)); b[2] = 0; txt_at(24, 16, b); txt_at(27, 16, "%"); }
    }
    txt_at(3, 25, "A : RECOMMENCER   B : MENU");
    txt_at(8, 27, "NE PAS ÉTEINDRE");             /* (3.94f) record enregistré (sv_after_train) : SAUVEGARDÉ après 40 trames (res_show_f) */
    far_call(BANK_TRAIN, (void *)res_hide_f, 1);
    ppu_on();
    scr_state = SS_TRAIN_RES;
}

/* ---------------------------------------------------------------------- */
/* Palmarès (CDC 12.1-12.2)                                                */
u8 pal_page;                 /* (lu par menuart.c) */
u16 __fastcall__ pal_nav(u16 a);   /* (3.98) fete.s, banque 10 */
extern u8 sw_alb[33];        /* (3.40) album des trophées (stats.c) */
static u8 pal_confirm;
static void palmares_screen(void)
{
    SV(sv_check);
    screen_begin();
    deco("PALMARÈS", 0, 24);
    bank_call(19, palmares_build);   /* (3.93 : banque 19, palm.c) */
    ppu_on();
    scr_state = SS_PALMARES;
}

/* ---------------------------------------------------------------------- */
extern u8 pad_blk[2];
static void after_match(void)
{
    pod_buf[0] = 0;                     /* match fini ou abandonné : plus de reprise */
    pad_blk[0] = pad_blk[1] = 0;        /* (3.77b) les deux manettes de nouveau (cer_entry) */
    if (match_quit == 2) { title_screen(); return; }        /* démonstration */
    if (match_quit) {
        music_play(MUS_NONE);
        if (last_mode == MODE_COMP) comp_screen(); else menu_screen();
        return;
    }
    if (cfg.mode == GM_TRAIN) { training_results(); return; }
    SV(sv_after_match);
    if (last_mode == MODE_COMP) COMP(comp_record, sc_winner == 0);
    results_screen();
}

void screens_enter(u8 scr)
{
    switch (scr) {
    case SCR_MENU: menu_screen(); break;
    case SCR_AFTER_MATCH: after_match(); break;
    case SCR_SETBREAK:                 /* (3.34) d'abord le coup du set, s'il y en a un */
        if (cds_sc) { far_call(BANK_HL, (void *)cds_tick, 0x100); scr_state = SS_CDS; }
        else setbreak_screen();
        break;
    default: title_screen(); break;
    }
}

static void go_match(void) { far_call(BANK_CAR, (void *)msave_mode, last_mode); go_req = GO_MATCH; }   /* (mode du menu : rangé avec la sauvegarde du match) */

void sar_dyn(void);   /* (3.67) banque 23, sardyn.c */
/* (4.00) compétition à plusieurs humains : seule la manette du joueur dont
   c'est le tour (joueurs 1 et 3 : manette 1 ; 2 et 4 : manette 2, comp_who)
   commande l'étape, le survol, la présentation et les résultats */
static u8 me_pad(void)
{
    return (u8)(opt_val[O_MODE] == MODE_COMP && c_nh > 1 && (c_me & 1) ? pad2_new : pad1_new);
}
void screens_tick(void)
{
    u8 o, v, i;
    bank_call(23, sar_dyn);   /* (3.67) fin des notes de la Sarabande et de la marche */
    switch (scr_state) {
    case SS_TITLE:
        if (pad1_new & PAD_UP)   { title_cur = (u8)(title_cur ? title_cur - 1 : 4); sfx_menu_move(); idle = 0; }
        if (pad1_new & PAD_DOWN) { title_cur = (u8)(title_cur < 4 ? title_cur + 1 : 0); sfx_menu_move(); idle = 0; }
        if (pad1_new & PAD_SELECT) { sfx_menu_ok(); code_screen(); break; }
        if ((pad1_new & PAD_B) && (v = (u8)far_call(BANK_CAR, (void *)msave_ok, 0)) != 0) {
            sfx_menu_ok(); last_mode = (u8)(v - 1); bank_call(BANK_CAR, msave_load_cfg); present_screen(); break;
        }
        if ((pad1_new & PAD_B) && comp_saved()) { code_go(); break; }   /* (3.47) reprise rapide de la compétition */
        if (pad1_new & PAD_B) sfx_menu_no();   /* (3.94e) rien à reprendre */
        if (pad1_new & (PAD_START | PAD_A)) {
            sfx_menu_ok();
            menu_bk_pick();      /* (3.94e) nouveau fond au hasard : l'instant de l'appui dépend du joueur */
            if ((pad1_new & PAD_START) || title_cur == 0) menu_screen();
            else if (title_cur == 1) { screen_begin(); far_call(BANK_CRE, (void *)cre_build, 0); ppu_on(); scr_state = SS_CREATE; }   /* (en-tête dessiné par creator.c) */
            else if (title_cur == 2) scen_screen();
            else if (title_cur == 3) go_req = GO_MANUAL;
            else { pal_page = 0; pal_confirm = 0; palmares_screen(); }
            break;
        }
        /* (3.71) revoir les séquences (seq.s) : START de la manette 2, caché
           (contrôle des cérémonies sans jouer une compétition entière) */
        if (pad2_new & PAD_START) { seq_from = 1; sfx_menu_ok(); screen_begin(); bank_call(26, seq_build); break; }
        spr_begin();
        spr1(56, (u8)((16 + title_cur * 2) * 8 - 1 - ((frame_cnt >> 3) & 1)), (u8)(ball_base + 8), 2);   /* balle qui sautille (3.76 : jaune, palette 2) */
        spr_end();
        {   /* reflet qui passe sur le logo et la balle ; scintillement de l'édition */
            static const u8 glint[8] = { 0x28, 0x38, 0x30, 0x30, 0x38, 0x28, 0x28, 0x28 };
            u8 t = (u8)(frame_cnt & 127);
            if ((t & 3) == 0) {
                pal_buf[10] = t < 32 ? glint[t >> 2] : 0x28;
                pal_buf[15] = (u8)((frame_cnt & 32) ? 0x38 : 0x28);
                pal_dirty = 1;
            }
        }
        {   /* (3.94e) la ligne d'aide clignote : allumée 3/4 du temps */
            static const char blank[] = "                            ";
            u8 t = (u8)(frame_cnt & 63), n = 0;
            while (t_foot[n]) ++n;
            if (t == 0) vbuf_text(4, 26, t_foot, n);
            else if (t == 48) vbuf_text(4, 26, blank, n);
        }
        if ((frame_cnt & 3) == 0 && ++idle > 450) {    /* démo automatique après 30 s (3.94e ; avant : 20 s) */
            idle = 0;
            setup_cfg(MODE_DEMO);
            cfg.doubles = demo_dbl;    /* alterne simple et double d'une démo à l'autre */
            demo_dbl ^= 1;
            go_match();
        }
        break;
    case SS_MENU:
        /* (3.70) la ligne choisie pulse doucement : couleur 2 des palettes
           0 à 2, celle du seul texte surligné (pal_menu_f, palbank.c) */
        if (!(frame_cnt & 15)) { o = (u8)(frame_cnt & 32); pal_buf[2] = pal_buf[6] = (u8)(o ? 0x38 : 0x28); pal_buf[10] = (u8)(o ? 0x38 : 0x30); pal_dirty = 1; }
        if (pad1_new & PAD_UP)   { cursor = (u8)(cursor ? cursor - 1 : nvis - 1); sfx_menu_move(); }
        if (pad1_new & PAD_DOWN) { cursor = (u8)(cursor + 1 == nvis ? 0 : cursor + 1); sfx_menu_move(); }
        if (pad1_new & PAD_SELECT) { bank_call(4, opt_reset); sfx_menu_ok(); cursor = 0; menu_soft(); break; }   /* (3.85) réglages par défaut (susp.s, banque 4) */
        o = vis[cursor];
        /* (3.94f) EFFACER LES DONNÉES : deux confirmations (A), B renonce ;
           puis tout est effacé et la console redémarre (wipe_all, tippick.c) */
        if (erase_st || ((pad1_new & PAD_A) && o == O_ERASE)) {
            if (far_call(18, (void *)erase_f, pad1_new)) info_o = 0xFF;   /* (B : renonce ; l'aide de la ligne est redessinée, menu_info_tick) */
            break;
        }
        /* page des options, mode affiché, 1 JOUEUR en simple ou en double,
           2 JOUEURS contre ou ensemble : pick.c (menu_f) */
        if ((v = (u8)MENU(4, pad1_new)) != 0) {
            vbuf_reset();
            menu_soft();
            if (v == 2) for (i = 0; i < nvis; ++i) if (vis[i] == O_OPTS) cursor = i;
            break;
        }
        if (o == O_OPTS || o == O_BACK || o >= O_INCID) o = O_START;
        if (o != O_START && (pad1_new & (PAD_LEFT | PAD_RIGHT))) {
            v = opt_val[o];
            i = opt_max[o];
            if (o == O_CPART && !comp_single()) i = 2;   /* (CPU ou MANETTE 2) */
            if (pad1_new & PAD_RIGHT) v = (u8)(v + 1 == i ? 0 : v + 1);
            else v = (u8)(v ? v - 1 : i - 1);
            if (o == O_COMP && v == CT_SEASON) v = (u8)((pad1_new & PAD_RIGHT) ? v + 1 : v - 1);   /* (3.94 : plus de type SAISON ; saison mondiale : l'étape est imposée, pick.c) */
            /* le club nudiste n'apparaît qu'une fois débloqué */
            /* Margaux ne va jamais au club nudiste : ni ce lieu avec elle, ni
               elle dans ce lieu */
            if (o == O_ENV && v == ENV_NUDE && (!nude_unlocked || opt_val[O_P1] == 16 || opt_val[O_P2] == 16))
                v = (u8)((pad1_new & PAD_RIGHT) ? ENV_NUDE + 1 : ENV_NUDE - 1);
            if ((o == O_P1 || o == O_P2) && v == 16 && opt_val[O_ENV] == ENV_NUDE)
                v = (u8)((pad1_new & PAD_RIGHT) ? 0 : 15);
            if (o == O_COND && opt_val[O_ENV] == ENV_HALL && v >= COND_RAIN) v = (u8)((pad1_new & PAD_RIGHT) ? COND_DAY : COND_NIGHT);   /* (salle : ni pluie ni crépuscule) */
            opt_val[o] = v;
            if (!comp_single() && opt_val[O_CPART] > 1) opt_val[O_CPART] = 1;
            sfx_menu_val((u8)(pad1_new & PAD_RIGHT));
            if (o == O_MODE || o == O_COMP || o == O_EX || (o == O_TYPE && (opt_val[O_MODE] == MODE_COMP || opt_val[O_MODE] == MODE_2P))) {   /* (3.71 : 2 joueurs contre, JEU : la ligne NIVEAU CPU apparaît ou disparaît) */
                vbuf_reset();
                menu_soft();
                break;
            }
            vbuf_reset();
            menu_draw_row(cursor, 0);
            if (o == O_ENV) menu_music();
            if (o == O_SOUND) { snd_set(v); if (!v) { music_cur = 0xFF; menu_music(); } }
            if (o == O_ENV || o == O_COND) {
                for (i = 0; i < nvis; ++i) if (vis[i] == O_COND) menu_draw_row(i, 0);
            }
            if (o == O_P1) far_call(BANK_PODIUM, (void *)port_pal, v);
            if (o == O_P2) far_call(BANK_PODIUM, (void *)port_pal, (u8)(32 + v));
        }
        if (pad1_new & PAD_B) { sfx_menu_back(); title_screen(); break; }
        if ((pad1_new & PAD_START) || ((pad1_new & PAD_A) && vis[cursor] == O_START)) {
            sfx_menu_ok();
            /* compétition : d'abord TON JOUEUR, puis les pages de choix */
            if (opt_val[O_MODE] == MODE_COMP) { (void)far_call(BANK_X2, (void *)so_save, 0); cust_screen(1); break; }
            /* pages de choix illustrées (joueurs, tournoi, lieu, surface) */
            if (far_call(BANK_PICK, (void *)pick_begin, 1)) { scr_state = SS_PICK; break; }
            menu_go();
            break;
        }
        menu_soft_tick();
        menu_info_tick();
        menu_sprites();
        break;
    case SS_PICK:
        v = (u8)far_call(BANK_PICK, (void *)pick_tick, pad1_new);
        if (opt_val[O_MODE] == MODE_COMP) { if (v == 1) start_comp(); else if (v == 2) cust_screen(1); break; }   /* (retour à TON JOUEUR) */
        if (v == 1) menu_go();
        else if (v == 2) menu_screen();
        break;
    case SS_TEASER:
        bank_call(BANK_TEASER, teaser_tick);
        if (teaser_done) { ppu_off(); chr_reload(); comp_next(); }   /* tuiles d'origine, puis l'écran de la compétition */
        break;
    case SS_GMI:
        bank_call(BANK_GMI, gm_intro_tick);
        if (pad1_new & (PAD_A | PAD_START)) { sfx_menu_ok(); gm_ev = 0xFF; ppu_off(); chr_reload(); comp_screen(); }   /* (3.74) puis le tableau */
        break;
    case SS_PRESENT:
        if (me_pad() & (PAD_A | PAD_START)) {
            go_match(); break;
        }
        if (me_pad() & PAD_B) { sfx_menu_back(); if (last_mode == MODE_COMP) comp_screen(); else menu_screen(); break; }
        if (brk_t < 48 && !fade_lvl) far_call(BANK_PODIUM, (void *)vs_anim, (u8)++brk_t);   /* (après le fondu) */
        bank_call(BANK_CAR, fiche_tick);       /* fiche des joueurs, en alternance */
        break;
    case SS_COMP:
        if (c_pg == 1 && (c_type == CT_LEAGUE || c_type == CT_SEASON || c_type >= CT_GRAND)) {
            spr_begin();
            for (i = 0; i < 3; ++i) spr1(c_type == CT_LEAGUE ? 12 : 8, (u8)((11 + i) * 8 - 1), (u8)(ball_base + 8), i);
            spr_end();
        }
        if (me_pad() & (PAD_LEFT | PAD_RIGHT)) {   /* deux pages ; trois */
            i = c_pg;
            if (me_pad() & PAD_RIGHT) { if (c_pg < pg_max()) ++c_pg; } else if (c_pg) --c_pg;
            if (c_pg != i) { sfx_menu_move(); fade_skip = 1; comp_screen(); }
            break;
        }
        if (me_pad() & (PAD_A | PAD_START)) {
            comp_cfg();
            if (is_final()) { bank_call(BANK_FLY, fly_build); scr_state = SS_FLY; break; }   /* survol du stade */
            present_screen(); break;
        }
        if (me_pad() & PAD_B) { sfx_menu_back(); menu_screen(); }
        break;
    case SS_FLY:
        if (far_call(BANK_FLY, (void *)fly_tick, me_pad())) present_screen();
        break;
    case SS_CDS:
        if (far_call(BANK_HL, (void *)cds_tick, (u16)(pad1_new | pad2_new))) setbreak_screen();
        break;
    case SS_SETBREAK:
        /* n'importe quel bouton (manette 1 ou 2) ferme l'écran aussitôt,
           sans fondu ; sinon reprise automatique au bout de 10 s */
        if (((pad1_new | pad2_new) & (PAD_A | PAD_B | PAD_START | PAD_SELECT)) || ++brk_t > 600) {
            music_play(MUS_NONE); sfx_menu_ok();
            if (brk_alt == 0xFF) { brk_alt = 0; c_pg = 0; comp_screen(); break; }   /* (3.85) après l'écran du joueur suivant : l'étape */
            if (brk_alt) {   /* (3.82) match rangé, le tour passe ; (3.85) écran du joueur suivant (manual.c) */
                bank_call(20, susp_go);
                pad_blk[0] = pad_blk[1] = 0;
                screen_begin(); bank_call(4, hand_screen); ppu_on();
                brk_alt = 0xFF; brk_t = 0;
                break;
            }
            fade_skip = 1; go_req = GO_RESUME;
        }
        break;
    case SS_SEQ:
        far_call(19, (void *)seq_tick, pad1_new);
        break;
    case SS_SCEN:
        v = (u8)far_call(BANK_GMI, (void *)scen_tick, pad1_new);
        if (v == 1) { sfx_menu_back(); title_screen(); }
        else if (v == 2) { sfx_menu_ok(); scen_go(1); }
        break;
    case SS_PODW:
        if (far_call(23, (void *)podw_tick, pad1_new)) { ppu_off(); chr_reload(); comp_end_screen(); }   /* (tuiles du court : motifs d'origine) */
        break;
    case SS_COMP_END:
        if ((pad1_new & (PAD_A | PAD_START)) && !pod_busy) {   /* (cérémonie en cours : A la fait avancer) */
            /* compétition gagnée : le champion brandit la coupe (HD) */
            /* (3.68) Grand Martinot et Martinworld Tour : directement le générique
               après la une du journal (plus d'écran du champion) */
            if (c_rank == 1 && c_type >= CT_GRAND) { ppu_off(); chr_reload(); scroll_x = 0; scroll_nt = 0; go_req = GO_CREDITS; break; }
            if (c_rank == 1) { far_call(BANK_HL, (void *)champ_tick, 0x100); scr_state = SS_CHAMP; break; }
            title_screen();
            break;
        }
        comp_end_sprites();
        break;
    case SS_CHAMP:
        if (far_call(BANK_HL, (void *)champ_tick, pad1_new)) {
            ppu_off(); chr_reload();    /* tuiles du podium et de l'image : motifs d'origine */
            scroll_x = 0; scroll_nt = 0;
            /* saison gagnée : générique de fin, puis l'écran titre */
            if (c_type == CT_SEASON) { go_req = GO_CREDITS; break; }
            title_screen();
        }
        break;
    case SS_RESULTS:
        if (scn_on && (pad1_new & (PAD_A | PAD_B))) {   /* (3.88) scénario : étoiles ; A le rejoue, B la liste */
            far_call(BANK_GMI, (void *)scen_done, 0);
            if (pad1_new & PAD_A) scen_go(0); else { sfx_menu_back(); scen_screen(); }
            break;
        }
        if ((last_mode == MODE_COMP ? me_pad() : pad1_new) & PAD_A) {
            if (last_mode == MODE_COMP) { if (c_over) comp_end_screen(); else comp_next(); }
            else { setup_cfg(last_mode); go_match(); }
            break;
        }
        if ((pad1_new & PAD_B) && last_mode != MODE_COMP) { sfx_menu_back(); menu_screen(); break; }
        results_sprites();
        far_call(BANK_TRAIN, (void *)res_show_f, (u16)(~sp_new & 2));   /* (3.94f : 2, SAUVEGARDÉ rangée 28 à la fin) */
        if (((u8)frame_cnt & 127) == 0) far_call(BANK_PICK, (void *)res_alt_f, 0);   /* (3.18c) échange le plus long / balle la plus serrée ; (3.98) coup le plus rapide (palbank.c choisit) */
        break;
    case SS_TRAIN_RES:
        if (pad1_new & PAD_A) { setup_cfg(MODE_TRAIN); go_match(); }
        if (pad1_new & PAD_B) { sfx_menu_back(); menu_screen(); }
        far_call(BANK_TRAIN, (void *)res_show_f, 1);
        break;
    case SS_CODE:
        code_tick();
        break;
    case SS_CREATE:
        if (far_call(BANK_CRE, (void *)cre_tick, pad1_new | pad2_new)) title_screen();   /* (4.03) atelier : les deux manettes */
        break;
    case SS_CUSTOM:
        v = (u8)far_call(BANK_CAR, (void *)cust_tick, pad1_new);   /* (3.77b : manette 1 seule ; manette 2 pour ses pages, career.c) */
        if (v == 1) { if (far_call(BANK_PICK, (void *)pick_begin, 1)) scr_state = SS_PICK; else start_comp(); }   /* (puis l'affiche) */
        else if (v == 2) { fade_skip = 1; cust_screen(0); }
        else if (v == 3) menu_screen();
        break;
    case SS_PALMARES:
        if (pad1_new & (PAD_RIGHT | PAD_LEFT)) {
#define LASTP ((u8)(sw_alb[0] == 'A' && sw_alb[1] > 8 ? 5 : 4))   /* (3.40) vitrine sur deux pages au-delà de 8 titres */
            /* (3.86) ... puis derniers matchs et adversaires (pages 6 à 8) */
            pal_page = (u8)far_call(10, (void *)pal_nav, pal_page | ((pad1_new & PAD_RIGHT) ? 0x100 : 0));   /* (3.98) page suivante ou précédente, les trois DÉFIS à la suite (fete.s) */
            fade_skip = 1; palmares_screen(); break;
        }
        if (pad1_new & PAD_SELECT) {
            if (++pal_confirm == 2) { SV(sv_clear); pal_confirm = 0; fade_skip = 1; palmares_screen(); sfx_fault(); }
            else { vbuf_reset(); vbuf_text(2, 22, "SELECT ENCORE : EFFACER", 24); }
        }
        if (pad1_new & PAD_B) { sfx_menu_back(); title_screen(); break; }
        bank_call(BANK_TRAIN, palmares_sprites);   /* (train.c, banque 20) */
        break;
    }
}
