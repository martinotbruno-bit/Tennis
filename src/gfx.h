#ifndef GFX_H
#define GFX_H
#include "runtime.h"

#define NCHARS 21     /* 16 + Margaux (index 16) + MAX, LOLA, PAPI, TITOU (17 à 20) */
extern const char * const char_name[NCHARS];
extern u8 char_female[NCHARS];   /* (en RAM, copie de la table d'origine ; le joueur personnalisé peut changer de sexe) */
/* Joueur personnalisé en compétition : cu_sav (sauvegardé, pile) :
   [0] contrôle CU_MAGIC, puis pour le joueur 1 et le partenaire (manette 2)
   12 octets : nom (7 lettres et 0), drapeaux (bit 0 actif, bit 1 femme),
   peau, tenue, cheveux (et short). cu_map[k] : personnage habillé + 1
   (0 : aucun), posé pendant une compétition seulement. */
#define CU_MAGIC 0xC5
#define CU_SLOT(k) (1 + (k) * 12)
extern u8 cu_sav[25], cu_map[4];
#pragma zpsym("cu_map")
u8 * __fastcall__ cu_slot(u8 k);       /* profil de travail du joueur humain k (0 à 3) */
const char * __fastcall__ chr_nm(u8 c);   /* nom du personnage (personnalisé le cas échéant) */
void cust_reset(void);                  /* personnages d'origine */
extern const u8 char_style[NCHARS];

/* styles de jeu des personnages contrôlés par l'IA (CDC 10.2) */
#define NSTYLES 9
/* (3.87) noms des styles : une copie dans chaque banque qui les lit (mode
   d'emploi, fiche des joueurs, fiches des adversaires), place en banque fixe */
#define STYLE_NAMES { "EQUILIBRE", "FOND DE COURT", "PUISSANCE", "FILET", \
    "DEFENSIF", "OFFENSIF", "TACTIQUE", "PLACEMENT", "FANTAISIE" }   /* (3.94c : sans accent, accents.py ne lit pas les en-têtes) */
#define STYLE_NAME_COPY static const char * const style_name[NSTYLES] = STYLE_NAMES

#define NSURF 6         /* 4 surfaces réelles + 2 fantaisie */
extern const char * const surf_name[NSURF];
#define NENV 8          /* stade, club, salle, club nudiste (à débloquer), court Margaux, château, parc, Ratodrome (3.87) */
#define ENV_RAT 7
#define ENV_NUDE 3
#define ENV_MARGAUX 4
#define ENV_CASTLE  5   /* (même valeur que game.h) */
extern const char * const env_name[NENV];

void pal_set_court(u8 surface, u8 cond, u8 env);   /* cond : 0 jour, 1 nuit, 2 pluie */
void pal_set_menu(void);
void pal_set_player(u8 slot, u8 character);
void pal_players_match(u8 c0, u8 c1);          /* palettes des joueurs en match : sombre = noir */
void spr_begin(void);
void spr_end(void);
void __fastcall__ spr1(u8 x, u8 y, u8 tile, u8 attr);
void __fastcall__ spr_person(s16 x, s16 y, u8 character, u8 front, u8 pose, u8 flip, u8 pal);   /* sprp.s */
/* même chose, paramètres posés d'avance (moins coûteux, match_draw) ; pj_sg :
   indice du joueur (palette = indice & 1) */
extern s16 pv_x, pv_y;
extern u8 pv_c, pv_front, pv_pose, pv_flip, pj_sg;
#pragma zpsym("pj_sg")
void spr_person_v(void);
void __fastcall__ spr_ball(u8 x, s16 sy, u8 shy, u8 zpx);   /* sprp.s */

/* poses des personnages */
#define POSE_IDLE   0
#define POSE_RUN1   1
#define POSE_RUN2   2
#define POSE_SWING  3
#define POSE_FOLLOW 4
#define POSE_SERVE  5
#define POSE_JOY    6
#define POSE_SAD    7
#define POSE_BACK   8    /* revers à deux mains (armé) */
#define POSE_REACH  9    /* extension vers une balle lointaine */
#define POSE_SRVHIT 10   /* impact du service (et fin du lob) */
#define POSE_PREP   11   /* préparation du coup droit */
#define POSE_IMPACT 12
#define POSE_VOLLEY 13
#define POSE_DROP   14   /* amortie */
#define POSE_DRIBBLE 15  /* rebond de la balle avant le service */
#define POSE_FIST   16   /* poing serré */
#define POSE_ANGRY  17   /* colère : raquette au sol */
#define POSE_TIRED  18   /* mains sur les genoux */
#define POSE_RUN3   19   /* course, temps de passage */
#define POSE_RUN4   20
#define POSE_DIVE   21   /* plongeon */
#define POSE_BPREP  22   /* préparation du revers */
#define POSE_BIMPACT 23  /* impact du revers à deux mains */
#define POSE_BFOLLOW 24  /* fin du revers à deux mains */
#define POSE_BSLICE 25   /* revers coupé à une main (armé) */
#define POSE_SRVSTEP 26  /* (3.18) pas de réception après le service (la volée de revers reprend POSE_BIMPACT) */
#define POSE_KNEEL  27   /* un genou à terre (relevé du plongeon) : dessinée 4 px plus bas */
#define POSE_SHAKE  28   /* poignée de main (jeu F) */
#define POSE_VICTORY 29  /* victoire à genoux, poings levés (jeu F), 4 px plus bas */
#define POSE_SUPINE 30   /* allongé sur le dos (jeu F) */
#define POSE_SIT    42   /* assis (jeu F), 4 px plus bas ; (3.40) dessiné de profil, hors de la table des rangées (person_map) : son ancien numéro, 31, est la pose des bras levés */
#define POSE_CHEER  31   /* (3.40) bras levés debout, raquette brandie (jeu C) */
#define POSE_SMASHW 32  /* (3.21) smash armé, jambes écartées */
#define POSE_SMASHHW 33 /* (3.21) impact du smash, jambes écartées */
#define POSE_VRUN1  34   /* (3.21) course de victoire, poings levés (jeu F) */
#define POSE_VRUN2  35
#define POSE_SLIDE  36   /* (3.22) glissade (terre battue, glace ; jeu R) */
#define POSE_PUMP   37   /* (3.25) « Allez ! » : poing tiré vers la hanche (jeu C) */
#define POSE_HEAD   38   /* (3.25) dépit : main sur la tête (jeu C) */
#define POSE_SLIDER 39   /* (3.25) glissade vers la droite, sans miroir (jeu R) */
#define POSE_LOW(k) ((k) == POSE_KNEEL || (k) == POSE_VICTORY || (k) == POSE_SIT)   /* poses dessinées 4 px plus bas (27, 29 ; 3.40 : l'assise, 42) */
#define POSE_LIFT   64   /* drapeau : personnage relevé d'1 px (rebond, foulée) ; 3.21 : bit 6 (pose sur 6 bits) */
#define POSE_DOWN   128  /* drapeau : personnage abaissé d'1 px (genoux fléchis) ; 3.21 : bit 7 */

/* texte direct (rendu coupé) */
void txt_at(u8 x, u8 y, const char *s);
/* texte via le tampon NMI (rendu actif) ; len octets, complétés par des espaces */
void vbuf_text(u8 x, u8 y, const char *s, u8 len);
extern u8 txt_off;
extern u8 menu_bk;
void menu_bk_pick(void);
void people_dirty(void);
/* écriture brute via le tampon NMI (motifs de tuiles, etc.) ; 0 si plein */
u8 vbuf_raw(u16 adr, const u8 *data, u8 len);
void vbuf_reset(void);
void num2(char *out, u8 v);
void clear_screen(void);
/* tuiles des personnages : 0 tenue normale, 1 au naturel (rendu coupé) */
void people_tiles(u8 nude);
void chr_copy(u8 bank, const u8 *src, u16 dst, u16 len);   /* rendu coupé */
void bank_unrle(u8 bank, const u8 *rle);                   /* rendu coupé, adresse VRAM déjà fixée */
void bank_unlz(u8 bank, const u8 *lz);                     /* (3.86) même chose, format LZ (tools/lzv.py) */
void __fastcall__ vram_unlz(const u8 *lz);
void bank_read(u8 bank, void *dst, const void *src, u16 n); /* copie depuis une banque vers la RAM */
extern u8 proj_ram[512 + 640];                                    /* tables de projection (sprp.s) */
extern u8 bg_dirty;
extern u8 persp;
#pragma zpsym("persp")
void chr_reload(void);
void chr_borrow_restore(void);     /* tuiles prêtées au match (arbitre) : rendu coupé */             /* toute la CHR-RAM d'origine (rendu coupé) */
extern u8 nude_unlocked;
void team_label(u8 a, u8 b, char *out);
void score_line(u8 t, char *out);   /* « ALEX 6 3 2 » (gamefix.c, 15 octets) */
extern const u8 chr_data[];
#define VBUF_MAX 96     /* octets envoyés au PPU par trame (budget VBlank) */
#endif
