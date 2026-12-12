/* Royal Martinot — palettes de la parade (gmpar.c, banque 27 ; ici banque
   23, 3.64 : place en banque 27, lues par bank_read). */
typedef unsigned char u8;

/* palettes : bus et rue ; (3.57) trois palettes gaies pour les immeubles,
   le public et les fanions (1 rose, turquoise ou jaune : mur, maillot,
   fanion ; 2 noir : cadres, cheveux ; 3 pêche : fenêtre allumée, peau) ;
   sprites : champion, partenaire, coupe dorée, confettis */
const u8 par_pal[32] = {
    0x01, 0x16, 0x00, 0x30, 0x01, 0x25, 0x0F, 0x37, 0x01, 0x2C, 0x0F, 0x37, 0x01, 0x28, 0x0F, 0x37,
    0x01, 0x0F, 0x0F, 0x0F, 0x01, 0x0F, 0x0F, 0x0F, 0x01, 0x28, 0x17, 0x38, 0x01, 0x30, 0x2A, 0x25,
};
