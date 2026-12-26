/* Royal Martinot — partitions des musiques (source de tools/gen_music.py).
 * Ce fichier n'est pas compilé : gen_music.py le lit, ajoute l'harmonie
 * (carré 1) et les percussions (bruit) de chaque morceau et écrit
 * src/music_data.c (banque 10). Toutes les mélodies sont originales, sauf le générique
 * de fin (3.66 : Canon de Pachelbel), l'écran titre (3.67 : Marche pour
 * la cérémonie des Turcs de Lully), l'avant-finale (3.67 : Sarabande de
 * Haendel) et l'hymne de la parade (air traditionnel anglais), du domaine
 * public. */
/* notes : index 0..47 (Do2..Si5) ; 0xFE = silence ; 0xFF = fin/boucle.
 * Chaque entrée : note, durée en trames. */
#define R 0xFE
#define END 0xFF
#define F2 5
#define G2 7
#define C3 12
#define D3 14
#define E3 16
#define F3 17
#define G3 19
#define A3 21
#define B3 23
#define C4 24
#define D4 26
#define E4 28
#define F4 29
#define G4 31
#define A4 33
#define B4 35
#define C5 36
#define D5 38
#define DS5 39
#define E5 40
#define F5 41
#define FS5 42
#define G5 43
#define A5 45
#define B5 47
#define A2 9
#define B2 11
#define AS4 34
#define FS3 18
#define E2 4
#define FS4 30
#define D2 2
#define FS2 6
#define CS4 25
#define CS5 37


/* (3.67) Écran titre et menu : la Marche pour la cérémonie des Turcs de
 * Jean-Baptiste Lully (Le Bourgeois gentilhomme, 1670, domaine public), en sol
 * mineur, 2/2. Notes reprises de la partition à cinq parties (MuseScore,
 * dépôt vlavasa/lute-music-scores, Marche_Turcs_orig.mscx ; notes identiques
 * à l'édition de Nicolas Sceaux, dépôt nsceaux/nenuvar) par un script :
 * 1er violon (mélodie, carré 2), 2e violon (harmonie, carré 1), basse
 * (triangle) ; l'alto et la quinte n'ont pas de canal. Les deux sections sont
 * jouées une fois avec leur fin définitive (mesures 1 à 5, 7, 8 à 15, 17) :
 * la boucle fait les reprises (le tampon MUS_BUF ne tient pas les reprises
 * écrites). Noire = 28 trames : 15 mesures, 1680 trames (28 s). Sans
 * percussions ; volume constant, jeu « non legato » des cordes baroques :
 * un court silence après chaque note d'au moins une croche aux violons (2
 * trames après une croche, 4 après une noire, 5 au-delà), et entre deux
 * notes répétées à la basse (la place manque pour détacher toute la basse).
 * Notes en index (0 = do 2), durées en trames ; liaisons fusionnées. */
static const u8 mus_title_mel[] = {
 38,51, 254,5, 38,51, 254,5, 34,37, 254,5, 33,12, 254,2,
 31,24, 254,4, 43,24, 254,4, 38,37, 254,5, 40,12, 254,2,
 41,24, 254,4, 41,24, 254,4, 41,51, 254,5, 38,37, 254,5,
 36,7, 38,7, 39,37, 254,5, 38,12, 254,2, 36,37, 254,5,
 34,12, 254,2, 34,107, 254,5, 41,51, 254,5, 42,37, 254,5,
 40,7, 42,7, 43,37, 254,5, 45,12, 254,2, 46,24, 254,4,
 45,12, 254,2, 43,12, 254,2, 45,51, 254,5, 38,24, 254,4,
 38,24, 254,4, 38,37, 254,5, 43,12, 254,2, 40,37, 254,5,
 45,12, 254,2, 42,24, 254,4, 38,24, 254,4, 43,24, 254,4,
 43,24, 254,4, 43,37, 254,5, 45,12, 254,2, 45,37, 254,5,
 43,7, 45,7, 46,37, 254,5, 45,12, 254,2, 43,12, 254,2,
 41,12, 254,2, 39,12, 254,2, 38,12, 254,2, 36,12, 254,2,
 38,12, 254,2, 33,12, 254,2, 34,12, 254,2, 33,37, 254,5,
 31,12, 254,2, 31,107, 254,5,
 END,0 };
static const u8 mus_title_harm[] = {
 34,51, 254,5, 33,51, 254,5, 31,79, 254,5, 34,24, 254,4,
 34,37, 254,5, 36,12, 254,2, 33,24, 254,4, 33,12, 254,2,
 34,12, 254,2, 36,24, 254,4, 33,24, 254,4, 34,51, 254,5,
 34,51, 254,5, 33,37, 254,5, 34,12, 254,2, 34,107, 254,5,
 38,51, 254,5, 36,51, 254,5, 34,37, 254,5, 36,12, 254,2,
 38,24, 254,4, 38,24, 254,4, 38,37, 254,5, 36,12, 254,2,
 34,24, 254,4, 34,24, 254,4, 34,51, 254,5, 33,37, 254,5,
 33,12, 254,2, 33,24, 254,4, 38,12, 254,2, 36,12, 254,2,
 34,24, 254,4, 34,24, 254,4, 34,24, 254,4, 39,51, 254,5,
 38,24, 254,4, 38,37, 254,5, 36,12, 254,2, 34,12, 254,2,
 33,12, 254,2, 31,24, 254,4, 31,24, 254,4, 33,18, 254,3,
 31,7, 30,37, 254,5, 31,12, 254,2, 31,107, 254,5,
 END,0 };
static const u8 mus_title_bass[] = {
 19,56, 14,56, 15,79, 254,5, 15,14, 17,14, 19,24, 254,4,
 19,28, 14,56, 21,28, 17,28, 22,56, 15,56, 17,28, 5,28,
 10,112, 22,56, 21,56, 19,79, 254,5, 19,28, 18,56, 19,24,
 254,4, 19,14, 21,14, 22,28, 19,28, 21,28, 9,28, 14,56,
 15,24, 254,4, 15,24, 254,4, 15,56, 12,28, 14,28, 7,42,
 9,14, 10,56, 12,56, 14,28, 2,28, 7,112,
 END,0 };


static const u8 mus_game_mel[]  = { C5,5, E5,5, G5,5, C5,4, G5,14, END,0 };
/* Victoire : fanfare joyeuse de 160 trames, exactement la durée de la fête
 * (« JEU, SET ET MATCH ! ») ; elle s'achève sur l'écran des résultats. */
static const u8 mus_vict_mel[]  = {
 G4,6, C5,6, E5,6, G5,12, E5,6, G5,18, A4,6, D5,6, F5,6, A5,12, F5,6, A5,18,
 G5,6, A5,6, B5,6, G5,6, E5,6, D5,6, C5,16, END,0 };
static const u8 mus_vict_bass[] = {
 C3,12, G3,12, E3,12, G3,12, C3,6, F3,12, C4,12, A3,12, C4,12, F3,6,
 G3,12, B3,12, G3,12, C3,16, END,0 };
static const u8 mus_def_mel[]   = { G4,10, F4,10, E4,10, D4,10, C4,30, END,0 };

/* (3.67) Avant la finale : la Sarabande de Georg Friedrich Haendel (suite en
 * ré mineur HWV 437, 1733, domaine public ; celle de Barry Lyndon), 3/2, les
 * 16 premières mesures (le thème et sa réponse jusqu'à la cadence), d'après
 * une réduction pour piano (dépôt StephaneKergall/KergallScore) : note
 * supérieure de la main droite (carré 2), note du dessous (carré 1), main
 * gauche (triangle, une octave plus haut : dans le grave il était trop
 * faible, et sa descente doit se détacher de la mélodie) ; silences après
 * les accords tenus (« da daaa-da ») ; sans percussions ; les descentes de
 * la basse sous les notes tenues (mesures 2, 4, 8, 10, 12) sont doublées à
 * l'octave par la 2e voix pour ressortir comme dans l'original.
 * Noire = 32 trames : mesure de 192 trames, 3072 trames (51 s) en boucle.
 * Légère décroissance à la fin des notes : sardyn.c. */
static const u8 mus_final_mel[] = {
 29,64, 29,96, 31,32, 28,64, 28,128, 33,64, 33,96, 34,32,
 31,64, 31,96, 33,32, 34,64, 34,96, 36,32, 33,64, 33,96,
 33,32, 38,64, 38,96, 40,32, 37,64, 37,128, 29,64, 29,96,
 31,32, 28,64, 28,128, 33,64, 33,96, 34,32, 31,64, 31,96,
 33,32, 34,64, 34,96, 36,32, 33,96, 33,32, 38,32, 37,32,
 38,32, 40,32, 41,64, 40,32, 38,32, 38,64, 38,128,
 END,0 };
static const u8 mus_final_harm[] = {
 26,64, 26,96, 28,32, 25,64, 25,32, 22,32, 21,32, 19,32,
 29,64, 29,96, 31,32, 28,64, 28,32, 24,32, 22,32, 21,32,
 31,64, 31,96, 33,32, 29,64, 29,128, 33,64, 31,128, 33,64,
 33,64, 29,32, 28,32, 26,64, 26,96, 28,32, 25,64, 25,32,
 22,32, 21,32, 19,32, 29,64, 29,96, 31,32, 28,64, 28,32,
 24,32, 22,32, 21,32, 31,64, 31,96, 33,32, 29,96, 29,32,
 33,64, 33,64, 33,64, 37,64, 33,64, 33,128,
 END,0 };
static const u8 mus_final_bass[] = {
 26,64, 14,128, 21,96, 22,32, 21,32, 19,32, 17,64, 17,128,
 24,96, 24,32, 22,32, 21,32, 19,64, 31,64, 19,64, 26,64,
 26,96, 24,32, 22,64, 34,128, 33,64, 21,64, 29,32, 28,32,
 26,64, 14,128, 21,96, 22,32, 21,32, 19,32, 17,64, 17,128,
 24,96, 24,32, 22,32, 21,32, 19,32, 31,32, 28,32, 31,32,
 24,32, 28,32, 29,96, 26,32, 22,64, 19,64, 21,64, 21,64,
 26,64, 14,128,
 END,0 };
/* Thème du court Margaux : petite valse façon boîte à musique, 16 mesures de 36 trames */
static const u8 mus_margaux_mel[] = {
 C5,12, E5,12, G5,12,  A5,24, G5,12,  F5,12, A5,12, F5,12,  E5,24, C5,12,
 D5,12, F5,12, A5,12,  G5,24, E5,12,  F5,12, E5,12, D5,12,  C5,24, R,12,
 E5,11, R,1, E5,6, F5,6, G5,12,  A5,12, G5,12, E5,12,  F5,11, R,1, F5,6, G5,6, A5,12,  G5,35, R,1,
 G5,12, E5,12, C5,12,  F5,12, A5,12, F5,12,  E5,12, D5,12, G4,12,  C5,24, R,12,
 END,0 };
static const u8 mus_margaux_bass[] = {
 C3,24, G3,12, F3,24, C4,12, F3,24, A3,12, C3,24, G3,12,
 D3,24, A3,12, C3,24, G3,12, G3,24, B3,12, C3,24, G3,12,
 C3,24, G3,12, A3,24, E3,12, F3,24, C4,12, G3,24, D3,12,
 C3,24, G3,12, F3,24, A3,12, G3,24, B3,12, C3,24, R,12,
 END,0 };

/* (3.66) Générique de fin : le Canon en ré majeur de Johann Pachelbel (vers
 * 1680, domaine public). La basse est la ronde de huit noires (ré, la, si,
 * fa dièse, sol, ré, sol, la : 512 trames, noire = 64 trames, lent comme
 * l'original), jouée en boucle seule ; la mélodie enchaîne onze variations
 * (94 s avant de reboucler) : noires, noires, croches (deux cycles), doubles
 * croches, gammes, « fa dièse ré-mi », arpèges, montée, sommet en croches,
 * retour en noires. Pas de chute de densité avant le retour (passer des
 * doubles croches aux croches ou aux noires faisait un « vide » à deux
 * violons).
 * Entrées comme dans l'original : la basse continue seule pendant deux
 * mesures, puis le 1er violon (carré 2), le 2e (carré 1) deux mesures plus
 * tard, sur la même ligne : un vrai canon, sans recopier les notes
 * (musbank.s : la piste commence par trois cycles de silence de trois paires
 * chacun ; le 1er violon part du troisième, le 2e du deuxième, et tous deux
 * rebouclent après les silences). Le 3e violon de l'original n'a pas de
 * canal libre (partager le carré 1 avec le 2e en arpège faisait vibrer le
 * son). Nuances (volume des violons, crescendo) : canon_dyn, credits.c. */
static const u8 mus_cred_mel[] = {
 R,255, R,255, R,2,   R,255, R,255, R,2,   R,255, R,255, R,2,
 FS5,64, E5,64, D5,64, CS5,64, B4,64, A4,64, B4,64, CS5,64,
 D5,64, CS5,64, B4,64, A4,64, G4,64, FS4,64, G4,64, E4,64,
 D4,32, FS4,32, A4,32, G4,32, FS4,32, D4,32, FS4,32, E4,32,
 D4,32, B3,32, D4,32, A4,32, G4,32, B4,32, A4,32, G4,32,
 FS4,32, D4,32, E4,32, CS5,32, D5,32, FS5,32, A5,32, A4,32,
 B4,32, G4,32, A4,32, FS4,32, D4,32, D5,32, D5,48, CS5,16,
 D5,16, CS5,16, D5,16, D4,16, CS4,16, A4,16, E4,16, FS4,16,
 D4,16, D5,16, CS5,16, B4,16, CS5,16, FS5,16, A5,16, B5,16,
 G5,16, FS5,16, E5,16, G5,16, FS5,16, E5,16, D5,16, CS5,16,
 B4,16, A4,16, G4,16, FS4,16, E4,16, G4,16, FS4,16, E4,16,
 D5,16, E5,16, FS5,16, D5,16, CS5,16, D5,16, E5,16, CS5,16,
 B4,16, CS5,16, D5,16, B4,16, A4,16, B4,16, CS5,16, A4,16,
 G4,16, A4,16, B4,16, G4,16, FS4,16, G4,16, A4,16, FS4,16,
 G4,16, A4,16, B4,16, D5,16, E5,16, A4,16, CS5,16, E5,16,
 FS5,32, D5,16, E5,16, FS5,32, D5,16, E5,16,
 FS5,16, FS4,16, G4,16, A4,16, B4,16, CS5,16, D5,16, E5,16,
 D5,32, B4,16, CS5,16, D5,32, FS4,16, G4,16,
 A4,16, B4,16, A4,16, G4,16, A4,16, FS4,16, G4,16, A4,16,
 D5,16, FS5,16, A5,16, FS5,16, E5,16, A5,16, CS5,16, E5,16,
 D5,16, FS5,16, B5,16, FS5,16, CS5,16, FS5,16, A5,16, FS5,16,
 B4,16, D5,16, G5,16, D5,16, A4,16, D5,16, FS5,16, D5,16,
 B4,16, D5,16, G5,16, B5,16, A5,16, G5,16, FS5,16, E5,16,
 A5,16, FS5,16, G5,16, A5,16, FS5,16, G5,16, A5,16, A4,16,
 B4,16, CS5,16, D5,16, E5,16, FS5,16, G5,16, FS5,16, D5,16,
 D5,16, B4,16, CS5,16, D5,16, FS4,16, G4,16, A4,16, B4,16,
 G4,16, B4,16, A4,16, G4,16, A4,16, CS5,16, E5,16, A5,16,
 FS5,32, A5,32, A5,32, E5,32, FS5,32, B5,32, A5,32, FS5,32,
 G5,32, B5,32, A5,32, FS5,32, G5,32, D5,32, E5,32, CS5,32,
 D5,64, E5,64, D5,64, CS5,64, B4,64, A4,64, B4,64, CS5,64,
 END,0 };
/* (3.67) écrite une octave plus haut : le triangle sonne une octave sous la
   note écrite ; on entend ainsi ré 3, la 2... comme le violoncelle de
   l'original (avant : ré 1 à 37 Hz, inaudible sur un téléviseur) */
static const u8 mus_cred_bass[] = {
 D4,64, A3,64, B3,64, FS3,64, G3,64, D3,64, G3,64, A3,64,
 END,0 };

/* Interlude de fin de set (2.76) : musique d'ambiance discrète, notes
 * longues et douces sur des accords tenus (Do, La mineur, Fa, Sol), sans
 * percussions. 8 mesures de 96 trames (4 temps de 24), en boucle. */
static const u8 mus_break_mel[] = {
 E5,48, G5,48,   C5,72, B4,24,   A4,48, C5,24, E5,24,   D5,96,
 G5,48, E5,48,   A5,48, G5,24, E5,24,   F5,48, E5,24, C5,24,   D5,72, R,24,
 END,0 };
static const u8 mus_break_bass[] = {
 C3,96, A2,96, F3,96, G2,96,  C3,96, A2,96, F3,96, G2,96,
 END,0 };

/* Le Grand Martinot et le Martinworld Tour : airs originaux des écrans
   d'annonce des tournois, un par tournoi, sans boucle. (3.68) Réécrits :
   chacun dans le style de son lieu, rigolo mais calme (temps de 16 à 18
   trames au lieu de 12, 8 mesures, 9 à 10 secondes, percussions légères). */
/* Open d'Augustralie : ballade du bush, nonchalante, basse en bourdon comme
   un didgeridoo, bâtons frappés sur 2 et 4 ; le kookaburra rit à la fin
   (4 temps de 18) */
static const u8 mus_gm1_mel[] = {
 E5,18, G5,18, A5,27, G5,9,      E5,36, C5,36,
 D5,18, E5,18, F5,27, E5,9,      D5,54, R,18,
 G5,18, A5,18, G5,18, E5,18,     D5,18, C5,18, A4,36,
 A5,4, G5,4, A5,4, G5,4, E5,4, G5,4, E5,4, D5,4, C5,6, R,6, G4,14, B4,14,
 C5,54, R,18,
 END,0 };
static const u8 mus_gm1_bass[] = {
 C3,54, C3,18,  A2,54, A2,18,  F2,54, F2,18,  G2,54, G2,18,
 C3,54, C3,18,  F2,54, F2,18,  G2,54, G2,18,  C3,72,
 END,0 };
/* Debogarros : valse musette à l'accordéon, tranquille, petites broderies
   chromatiques « ooh là là » (3 temps de 16) */
static const u8 mus_gm2_mel[] = {
 E5,16, DS5,8, E5,8, G5,16,      F5,16, E5,8, F5,8, A5,16,
 G5,24, F5,8, E5,8, D5,8,        C5,32, R,16,
 A4,16, C5,8, E5,8, A5,16,       G5,16, E5,8, C5,8, D5,16,
 E5,8, D5,8, C5,8, B4,8, D5,8, G4,8,   C5,32, R,16,
 END,0 };
static const u8 mus_gm2_bass[] = {
 C3,16, G3,16, G3,16,  F2,16, C3,16, C3,16,  G2,16, D3,16, D3,16,  C3,16, G3,16, G3,16,
 A2,16, E3,16, E3,16,  C3,16, G3,16, G3,16,  G2,16, D3,16, D3,16,  C3,48,
 END,0 };
/* Martinbledon : le carillon de Westminster (air traditionnel), puis un
   petit menuet de l'heure du thé, pompeux ; tic-tac de Big Ben ; deux
   tintements de tasse avant la fin (4 temps de 18) */
static const u8 mus_gm3_mel[] = {
 E5,18, C5,18, D5,18, G4,18,     G4,18, D5,18, E5,18, C5,18,
 C5,9, C5,9, E5,18, G5,18, E5,18,   F5,18, D5,18, B4,36,
 A5,18, G5,9, F5,9, E5,18, C5,18,   D5,12, E5,12, F5,12, D5,36,
 G5,6, R,12, E5,6, R,12, C5,36,     G4,18, B4,18, C5,36,
 END,0 };
static const u8 mus_gm3_bass[] = {
 C3,36, G2,36,  G2,36, C3,36,  C3,36, E3,36,  G2,72,
 F2,36, C3,36,  D3,36, G2,36,  C3,72,         G2,36, C3,36,
 END,0 };
/* US Opaul : blues paresseux, basse qui marche, notes « bleues » ; le
   trombone glisse « wah-wah-wah-waaah » et « ba-dum » final (4 temps de 18) */
static const u8 mus_gm4_mel[] = {
 C5,12, DS5,6, E5,18, G5,18, R,18,    A5,12, G5,6, E5,18, C5,36,
 F5,12, A5,6, G5,18, F5,12, DS5,6, D5,18,   C5,12, A4,6, C5,54,
 G5,12, G5,6, A5,18, G5,12, E5,6, DS5,18,   D5,18, C5,18, A4,36,
 E5,9, DS5,9, D5,9, CS5,9, C5,36,     C5,36, G4,12, C5,6, R,18,
 END,0 };
static const u8 mus_gm4_bass[] = {
 C3,18, E3,18, G3,18, A3,18,  C3,18, E3,18, G3,18, E3,18,
 F2,18, A2,18, C3,18, A2,18,  C3,18, E3,18, G3,18, E3,18,
 G2,18, B2,18, D3,18, B2,18,  F2,18, A2,18, C3,18, A2,18,
 C3,18, B2,18, A2,18, G2,18,  C3,36, G2,12, C3,6, R,18,
 END,0 };

/* Le Martinworld Tour (version 2.47) : les 3 tournois ajoutés */
/* Margaux-les-Neiges (glace, les Alpes) : ländler qui yodle (sauts
   d'octave « yo-dl-yo-dl »), sonnailles des vaches (3 temps de 16) */
static const u8 mus_gm5_mel[] = {
 G4,16, C5,8, E5,8, G5,16,       A5,16, G5,8, E5,8, C5,16,
 D5,16, G4,8, B4,8, D5,16,       F5,8, E5,8, D5,8, B4,8, G4,16,
 G4,16, C5,8, E5,8, G5,16,       G5,8, G4,8, G5,8, G4,8, E5,16,
 F5,16, D5,8, B4,8, G4,16,       C5,32, R,16,
 END,0 };
static const u8 mus_gm5_bass[] = {
 C3,16, G3,16, G3,16,  C3,16, G3,16, G3,16,  G2,16, D3,16, D3,16,  G2,16, D3,16, D3,16,
 C3,16, G3,16, G3,16,  C3,16, G3,16, G3,16,  G2,16, D3,16, D3,16,  C3,48,
 END,0 };
/* Rio de Bruneiro (plage) : bossa-nova au bord de l'eau, syncopes douces,
   basse « fondamentale, quinte », rimshot léger (4 temps de 16) */
static const u8 mus_gm6_mel[] = {
 E5,24, D5,8, E5,16, G5,16,      A5,24, G5,8, E5,32,
 D5,24, C5,8, D5,16, F5,16,      E5,40, R,24,
 C5,8, E5,16, G5,8, A5,16, G5,16,   F5,24, E5,8, D5,16, C5,16,
 D5,8, E5,16, D5,8, B4,16, G4,16,   C5,40, R,24,
 END,0 };
static const u8 mus_gm6_bass[] = {
 C3,24, G3,8, G3,16, C3,16,  A2,24, E3,8, E3,16, A2,16,
 D3,24, A3,8, A3,16, D3,16,  G2,24, D3,8, D3,16, G2,16,
 C3,24, G3,8, G3,16, C3,16,  F2,24, C3,8, C3,16, F2,16,
 G2,24, D3,8, D3,16, G2,16,  C3,64,
 END,0 };
/* Deborcy Masters (moquette, en salle, la nuit) : on avance sur la pointe
   des pieds sous les projecteurs, staccato et chromatique, petit air de
   cabaret ; balais sur la caisse claire (4 temps de 16) */
static const u8 mus_gm7_mel[] = {
 E5,8, R,8, F5,8, R,8, FS5,8, R,8, G5,16,     R,8, C5,8, E5,8, G5,8, A5,16, G5,16,
 F5,8, R,8, E5,8, R,8, DS5,8, R,8, D5,16,     R,8, G4,8, B4,8, D5,8, F5,32,
 E5,8, R,8, F5,8, R,8, FS5,8, R,8, G5,16,     A5,16, G5,8, E5,8, C5,16, A4,16,
 D5,8, R,8, D5,8, E5,8, F5,8, D5,8, B4,16,    C5,8, R,8, G4,8, R,8, C5,16, R,16,
 END,0 };
static const u8 mus_gm7_bass[] = {
 C3,8, R,8, G2,8, R,8, C3,8, R,8, G2,8, R,8,  A2,8, R,8, E3,8, R,8, A2,8, R,8, E3,8, R,8,
 D3,8, R,8, A2,8, R,8, D3,8, R,8, A2,8, R,8,  G2,8, R,8, D3,8, R,8, G2,8, R,8, D3,8, R,8,
 C3,8, R,8, G2,8, R,8, C3,8, R,8, G2,8, R,8,  F2,8, R,8, C3,8, R,8, F2,8, R,8, C3,8, R,8,
 G2,8, R,8, D3,8, R,8, G2,8, R,8, D3,8, R,8,  C3,8, R,8, G2,8, R,8, C3,16, R,16,
 END,0 };

/* (3.87) London Rat Open, au Ratodrome : tango sur la pointe des pattes,
   en la mineur, dans l'égout (chromatisme qui rôde, basse pincée) */
static const u8 mus_gmrat_mel[] = {
 A4,8, R,8, C5,8, R,8, E5,8, R,8, DS5,8, E5,8,  F5,16, E5,8, R,8, D5,8, R,8, C5,16,
 B4,8, R,8, D5,8, R,8, F5,8, R,8, E5,8, F5,8,   E5,16, D5,8, R,8, B4,8, R,8, G4,16,
 A4,8, R,8, C5,8, R,8, E5,8, R,8, A5,8, G5,8,   F5,8, E5,8, F5,8, E5,8, D5,16, C5,16,
 B4,8, C5,8, D5,8, B4,8, G4,16, E4,16,          A4,8, R,8, E4,8, R,8, A4,16, R,16,
 END,0 };
static const u8 mus_gmrat_bass[] = {
 A2,8, R,8, E3,8, R,8, A2,8, R,8, E3,8, R,8,  D3,8, R,8, A2,8, R,8, D3,8, R,8, A2,8, R,8,
 G2,8, R,8, D3,8, R,8, G2,8, R,8, D3,8, R,8,  C3,8, R,8, G2,8, R,8, E2,8, R,8, B2,8, R,8,
 A2,8, R,8, E3,8, R,8, A2,8, R,8, E3,8, R,8,  F2,8, R,8, C3,8, R,8, F2,8, R,8, C3,8, R,8,
 G2,8, R,8, D3,8, R,8, E2,8, R,8, B2,8, R,8,  A2,8, R,8, E2,8, R,8, A2,16, R,16,
 END,0 };

/* Remise des médailles (version 2.53) : hymne solennel et original, 4 temps
   de 16 trames, une mesure d'introduction en accords puis la mélodie */
static const u8 mus_medal_mel[] = {
 G4,16, C5,16, E5,16, G5,16,   A5,24, G5,8, E5,16, C5,16,
 F5,24, E5,8, D5,16, B4,16,    C5,32, G4,32,
 E5,16, G5,16, C5,16, E5,16,   F5,24, A5,8, G5,32,
 E5,16, D5,16, B4,16, D5,16,   C5,64,
 END,0 };
static const u8 mus_medal_bass[] = {
 C3,32, E3,32,  F3,32, C3,32,  D3,32, G2,32,  C3,32, E3,32,
 C3,32, A2,32,  F3,32, C3,32,  G2,32, G3,32,  C3,64,
 END,0 };

/* Bande-annonce du Grand Martinot et du Martinworld Tour (version 2.56) :
   riff de rock original, 4 temps de 16 trames, basse en croches, accords de
   quinte, batterie (grosse caisse, caisse claire, charleston) */
static const u8 mus_rock_mel[] = {
 E4,8, E4,8, G4,8, E4,8, A4,8, E4,8, B4,16,
 D5,8, B4,8, A4,8, G4,8, A4,16, E4,16,
 E4,8, E4,8, G4,8, E4,8, A4,8, E4,8, B4,16,
 G4,8, A4,8, B4,8, D5,8, E5,32,
 E5,8, D5,8, B4,8, D5,8, E5,8, G5,8, E5,16,
 B4,16, E5,48,
 END,0 };
static const u8 mus_rock_bass[] = {
 E2,8, E2,8, E2,8, E2,8, E2,8, E2,8, E2,8, E2,8,
 G2,8, G2,8, G2,8, G2,8, A2,8, A2,8, A2,8, A2,8,
 E2,8, E2,8, E2,8, E2,8, E2,8, E2,8, E2,8, E2,8,
 G2,8, G2,8, G2,8, G2,8, B2,8, B2,8, B2,8, B2,8,
 E2,8, E3,8, E2,8, E3,8, E2,8, E3,8, E2,8, E3,8,
 B2,8, B2,8, E2,48,
 END,0 };

/* (3.64) Marche triomphale de l'entrée du Grand Martinot (le champion sort
   du tunnel et monte le tapis rouge) : 8 mesures de 64 trames, appel de
   cuivres en arpège, rythmes pointés, montée vers le si aigu, en boucle */
static const u8 mus_glory_mel[] = {
 C5,24, G4,8, C5,16, E5,16,   G5,48, E5,16,
 F5,24, E5,8, D5,16, C5,16,   D5,48, G4,16,
 C5,24, G4,8, C5,16, E5,16,   G5,32, A5,16, B5,16,
 A5,24, G5,8, F5,16, D5,16,   C5,32, G4,16, G4,16,
 END,0 };
static const u8 mus_glory_bass[] = {
 C3,32, C3,16, G2,16,  E3,32, C3,32,  F3,32, A2,32,  G2,32, G3,32,
 C3,32, C3,16, G2,16,  E3,32, G3,32,  F3,32, G3,32,  C3,32, G2,32,
 END,0 };

/* (3.64) Hymne de la parade (bus londonien) : air traditionnel anglais du
   XVIIIe siècle (domaine public), en do majeur, 3 temps de 36 trames
   (3.67 : 22, trop rapide), 14 mesures (1512 trames) */
static const u8 mus_anthem_mel[] = {
 C5,36, C5,36, D5,36,   B4,54, C5,18, D5,36,   E5,36, E5,36, F5,36,
 E5,54, D5,18, C5,36,   D5,36, C5,36, B4,36,   C5,108,
 G5,36, G5,36, G5,36,   G5,54, F5,18, E5,36,   F5,36, F5,36, F5,36,
 F5,54, E5,18, D5,36,   E5,36, F5,18, E5,18, D5,18, C5,18,
 E5,54, F5,18, G5,36,   A5,18, F5,18, E5,36, D5,36,   C5,108,
 END,0 };
static const u8 mus_anthem_bass[] = {
 C3,72, A2,36,  G2,72, B2,36,  C3,72, F3,36,  C3,54, G2,54,  G2,108,  C3,108,
 E3,108,  C3,72, C3,36,  D3,108,  G2,108,  C3,72, G2,36,  C3,72, E3,36,  F3,72, G2,36,  C3,108,
 END,0 };
