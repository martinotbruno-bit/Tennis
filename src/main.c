/* Royal Martinot — boucle principale (banque fixe).
 * Chaque trame : attente de la NMI, lecture des manettes, son, puis la
 * logique de l'écran courant dans sa banque. Les changements d'écran entre
 * banques passent par go_req, traité ici. */
#include "app.h"
#include "gfx.h"
#include "audio.h"
#include "game.h"

#pragma static-locals(on)

u8 app_state, go_req, go_arg;
u8 is_pal, pal_acc;
static u8 spd_acc, keep1, keep2, no_draw;
extern u8 band_t, band_hold;           /* (highlight.c ; band_hold en page zéro) */
#pragma zpsym("band_hold")
#define BAND_WAIT 48                   /* (= highlight.c) */
extern u8 fc_last, ck1, ck2;            /* rattrapage des trames manquées (page zéro, crt0.s) */
#pragma zpsym("fc_last")
#pragma zpsym("ck1")
#pragma zpsym("ck2")

static void handle_go(void)
{
    u8 r;
    while (go_req) {
        r = go_req;
        go_req = GO_NONE;
        switch (r) {
        case GO_MATCH:
            set_bank(BANK_GAME);
            match_begin();
            app_state = AS_MATCH;
            break;
        case GO_SCREEN:
            set_bank(BANK_SCREENS);
            app_state = AS_SCREENS;
            screens_enter(go_arg);
            break;
        case GO_RESUME:
            set_bank(BANK_GAME);
            match_resume();
            app_state = AS_MATCH;
            break;
        case GO_INTRO:
            set_bank(BANK_INTRO);
            app_state = AS_INTRO;
            intro_begin();
            break;
        case GO_CREDITS:
            set_bank(BANK_CREDITS);
            app_state = AS_CREDITS;
            credits_begin();
            break;
        case GO_MANUAL:
            set_bank(BANK_MANUAL);
            app_state = AS_MANUAL;
            manual_begin();
            break;
        }
    }
}

static void logic_tick(void)
{
    u8 r;
    /* fondu d'ouverture : un cran plus clair à chaque trame */
    if (fade_lvl && ppu_mask) {   /* (3.80 : un cran par trame : fondu d'entrée en 4 trames au lieu de 8) */
        fade_lvl = (u8)(fade_lvl - 16); pal_dirty = 1;
        /* menus : l'écran glisse vers sa place pendant qu'il s'éclaire */
        if (app_state == AS_SCREENS) scroll_y = (u8)(fade_lvl >> 2);
    }
    /* le son avance dans la NMI (audio_tick), à chaque trame */
    switch (app_state) {
    case AS_MATCH:
        set_bank(BANK_GAME);
        r = match_tick();
        if (r) { go_req = GO_SCREEN; go_arg = (u8)(r == 2 ? SCR_SETBREAK : SCR_AFTER_MATCH); }
        else {
            bank_call(BANK_EXTRAS, anim_tick);   /* (3.14) minuteries des poses, plongeon, saut : à chaque trame logique (poses.s) */
            if (!no_draw) bank_call(BANK_MDRAW, match_draw);   /* (banque 22) */   /* trame logique ajoutée : pas de dessin */
            else if (band_hold == 1 && band_t < BAND_WAIT + 10) ++band_t;
            /* (3.19) le délai du bandeau du score (pendant lequel
               l'ordinateur attend pour servir) se compte en trames logiques,
               comme le reste du jeu : sans cela, une image sautée
               allongeait l'attente et changeait la suite du match */
        }
        break;
    case AS_INTRO:
        set_bank(BANK_INTRO);
        intro_tick();
        break;
    case AS_MANUAL:
        set_bank(BANK_MANUAL);
        manual_tick();
        break;
    case AS_CREDITS:
        set_bank(BANK_CREDITS);
        credits_tick();
        break;
    default:
        set_bank(BANK_SCREENS);
        screens_tick();
        break;
    }
    handle_go();
}

/* trame logique de rattrapage, sans dessin ; les appuis restent pour la
   trame normale */
static void catch_up(void)
{
    ck1 = pad1_new; ck2 = pad2_new; pad1_new = pad2_new = 0;
    no_draw = 1; logic_tick(); no_draw = 0;
    pad1_new = ck1; pad2_new = ck2;
}

void main(void)
{
    /* NTSC ~1860 boucles entre deux VBlank, PAL/Dendy > 2050 */
    is_pal = (u8)(region_cnt > 1970);
    bank_call(BANK_CAR, cust_reset);   /* personnages d'origine (career.c, banque 19) */
    go_req = GO_INTRO;                 /* générique, puis écran titre */
    handle_go();
    for (;;) {
        wait_frame();
        pad_poll();
        fc_last = frame_cnt;
        /* hasard : hors du match, le générateur avance à chaque trame et
           chaque appui y mêle l'instant où il a lieu ; le temps passé dans
           les menus, jamais le même, rend le tirage au sort, le premier
           serveur et les échanges imprévisibles d'une partie à l'autre */
        if (app_state != AS_MATCH) {
            rand8();
            if (pad1_new | pad2_new) rand_seed ^= frame_cnt;
        }
        /* vitesse du jeu (match) : « lent » saute une trame logique sur 4,
           « rapide » en ajoute une toutes les 4 trames ; les appuis de la
           trame sautée sont gardés pour la suivante */
        if (app_state == AS_MATCH && cfg.gspeed != 1 && ++spd_acc >= 4) {
            spd_acc = 0;
            if (cfg.gspeed == 0) {
                keep1 |= pad1_new; keep2 |= pad2_new;
                continue;
            }
            no_draw = 1;
            logic_tick();
            no_draw = 0;
            pad1_new = pad2_new = 0;
        }
        pad1_new |= keep1; pad2_new |= keep2;
        keep1 = keep2 = 0;
        logic_tick();
        if (is_pal) {
            /* 50 Hz : une trame logique supplémentaire toutes les 5 trames
               pour conserver la vitesse de jeu du 60 Hz */
            if (++pal_acc == 5) {
                pal_acc = 0;
                pad1_new = pad2_new = 0;
                logic_tick();
            }
        }
        /* rattrapage : une trame manquée (logique trop longue, double en
           perspective) est rattrapée par une trame logique sans dessin ; le
           jeu garde sa vitesse, seul l'affichage saute une image. (3.42) Elle
           se fait tout de suite, dans le temps qui reste avant le VBlank
           suivant, au lieu d'attendre celui-ci puis de faire deux trames
           logiques dans la même image (elles débordaient souvent à leur
           tour : un dépassement en entraînait deux ou trois) */
        if (app_state == AS_MATCH && frame_cnt != fc_last) catch_up();
    }
}
