/* Royal Martinot — palettes de la parade (gmpar.c, banque 27 ; ici banque
   23, 3.64 : place en banque 27, lues par bank_read). */
typedef unsigned char u8;

/* palettes : bus et rue ; (3.57) trois palettes gaies pour les immeubles,
   le public et les fanions (1 rose, turquoise ou jaune : mur, maillot,
   (3.71 : tons plus sourds, rose profond, bleu canard, or orangé)
   fanion ; 2 noir : cadres, cheveux ; 3 pêche : fenêtre allumée, peau) ;
   (3.71 : palette 0, la couleur 3 passe du blanc au jaune doré $27, celui du
   public : vitres du bus éclairées de l'intérieur, nom, marquages ; le bas
   du public qui passe dans la rangée 18 au rebond du bus) ;
   sprites : champion, partenaire, coupe dorée, confettis (3.71 : en 3,
   couleur 2 noire : ficelles, mâts et pneus du bus ; couleur 3 rouge : ballons,
   avant couvert de l'impériale ; couleur 1 jaune doré : ses vitres) */
const u8 par_pal[32] = {
    0x01, 0x16, 0x00, 0x27, 0x01, 0x15, 0x0F, 0x37, 0x01, 0x1C, 0x0F, 0x37, 0x01, 0x27, 0x0F, 0x37,
    0x01, 0x0F, 0x0F, 0x0F, 0x01, 0x0F, 0x0F, 0x0F, 0x01, 0x28, 0x17, 0x38, 0x01, 0x27, 0x0F, 0x16,
};
