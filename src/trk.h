/* Royal Martinot — (3.48) caméra x 2 des balles limites (trk.s : image en
   banque 22, animation en banque 19). État rangé au début de zb_nt (tampon du zoom,
   highlight.c : inutile pendant la caméra). */
extern u8 zb_nt[240];
#define T_K   zb_nt[0]     /* trame montrée (indice dans rp_buf) */
#define T_S   zb_nt[1]     /* compteur de ralenti */
#define T_H   zb_nt[2]     /* trames tenues après le rebond */
#define T_X0  zb_nt[3]     /* bord gauche de la bande (px du court) */
#define T_CAM zb_nt[4]     /* caméra : haut de l'écran dans l'image (0 à 240) */
#define T_BK  zb_nt[5]     /* couleur de fond */
#define T_N   zb_nt[6]     /* trames montrées depuis le départ */
#define TRK_BANKB 22
#define TRK_BANKT 19
u16 __fastcall__ trk_build_f(u16 unused);
u16 __fastcall__ trk_tick_f(u16 unused);
