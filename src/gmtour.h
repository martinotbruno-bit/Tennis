/* Royal Martinot — (3.71) tour d'honneur : état commun à gmtour.c (banque
   23) et gmola.s (banque 16, l'ola : la banque 23 est pleine) */
#ifndef GMTOUR_H
#define GMTOUR_H
extern u8 zb_nt[240];

#define T_FANA  0xC0
#define T_UP    0xD2            /* public debout (A, B) ; (3.71 : avant $D1, devenu un coin du court du survol) */
#define T_ARM   0xD4            /* (3.71) ola : bras tendus (A, B) */
#define OLA_N   164             /* (3.71) tranches du tour des tribunes */
#define LANE_B  204             /* pieds, le long du bas */
#define LANE_T  134             /* le long du haut */

typedef struct {
    u16 s;          /* chemin parcouru */
    u16 x;          /* pieds du champion (monde) */
    u8 y, dir;      /* dir : 0 droite, 1 haut, 2 gauche, 3 bas */
    u16 cam;
    u8 key;         /* (3.71) ola : tranche de tête */
    u8 hold;        /* (3.62) trames d'arrêt restantes au coin */
    u8 pend;        /* (3.71) ola : queue de la vague à rasseoir à la trame suivante */
    u8 buf[8];
} TS;
#define G ((TS *)zb_nt)
#endif
