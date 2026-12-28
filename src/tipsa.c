/* Royal Martinot — astuces de l'écran de présentation du match (3.94f),
   banque 24 (4.00 ; banque 8 avant) : 5 astuces de 2 lignes (28 signes au plus), à la suite ;
   affichées par tip_show (gfx_a.s, banque fixe) depuis present_screen
   (screens.c). Les 15 astuces sont réparties sur 3 banques (tipsa.c,
   tipsb.c, tipsc.c) faute de place. */
const char tips_a[] =
    "ASTUCE : UN LOB PROFOND\0" "FAIT RECULER L'ADVERSAIRE.\0"
    "ASTUCE : CONTRE UN JOUEUR\0" "AU FILET, TENTEZ LE LOB.\0"
    "ASTUCE : B + BAS : AMORTIE,\0" "PIÈGE POUR JOUEUR DU FOND.\0"
    "ASTUCE : SERVICE FRAPPÉ PILE\0" "AU SOMMET : SERVICE CANON !\0"
    "ASTUCE : PLACEZ-VOUS À CÔTÉ\0" "DE LA BALLE, PAS DESSUS.\0"
;
