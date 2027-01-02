# Royal Martinot — Cahier des charges du jeu (version 3.34)

*Grand Slam Prestige Platinum Diamond Edition*

| | |
|---|---|
| Objet | Spécification fonctionnelle et technique du jeu **tel qu'il est livré** |
| Version du jeu | 3.34 (ROM `dist/royal_martinot.nes`) |
| Date | 2 décembre 2026 |
| Auteur du projet | Bruno Martinot |
| Document d'origine | [`CAHIER_DES_CHARGES_ORIGINE.md`](CAHIER_DES_CHARGES_ORIGINE.md) : cahier des charges initial (novembre 2026), conservé tel quel |

Ce document décrit ce que le jeu doit faire et fait : il sert de référence pour les évolutions, les tests et la vérification sur console. Les détails de réalisation sont dans la [documentation technique](TECHNIQUE.md), le mode d'emploi complet dans le [manuel](MANUEL.md), l'historique dans le [rapport](RAPPORT.md).

## Sommaire

1. [Vision](#1-vision)
2. [Plateforme et contraintes](#2-plateforme-et-contraintes)
3. [Parcours et écrans](#3-parcours-et-écrans)
4. [Modes de jeu](#4-modes-de-jeu)
5. [Règles du tennis](#5-règles-du-tennis)
6. [Commandes](#6-commandes)
7. [Coups et physique de la balle](#7-coups-et-physique-de-la-balle)
8. [Déplacements des joueurs](#8-déplacements-des-joueurs)
9. [Personnages et joueurs](#9-personnages-et-joueurs)
10. [Intelligence artificielle](#10-intelligence-artificielle)
11. [Surfaces, lieux et conditions](#11-surfaces-lieux-et-conditions)
12. [Réalisation télévisée](#12-réalisation-télévisée)
13. [Graphismes et animations](#13-graphismes-et-animations)
14. [Audio](#14-audio)
15. [Compétitions et carrière](#15-compétitions-et-carrière)
16. [Entraînement](#16-entraînement)
17. [Sauvegardes, palmarès et codes](#17-sauvegardes-palmarès-et-codes)
18. [Exigences de qualité et de performance](#18-exigences-de-qualité-et-de-performance)
19. [Limites connues et hors périmètre](#19-limites-connues-et-hors-périmètre)
20. [Livrables et validation](#20-livrables-et-validation)

---

## 1. Vision

Un jeu de tennis 8 bits original pour NES et Famicom, dans l'esprit des jeux de tennis de la console, mais beaucoup plus riche : simple et double, jusqu'à 4 joueurs humains en compétition, 21 personnages, 7 lieux, 6 surfaces, 4 conditions, une réalisation façon retransmission télévisée (bandeau du score, ralentis, gros plans, arbitrage vidéo) et un ton humoristique familial (générique « prestigieux », club nudiste, court Margaux).

Principes, par ordre de priorité :
1. fonctionner sur une vraie console NES / Famicom (NTSC et PAL) ;
2. un jeu précis et réactif : les commandes ne se dégradent jamais au profit de l'affichage ;
3. une logique de jeu indépendante de l'affichage (une image sautée ne change pas la partie) ;
4. la fluidité la plus grande possible ;
5. la richesse du contenu et de la mise en scène.

Tout le contenu est disponible dès le départ, sauf le club nudiste (à débloquer, § 11.2).

## 2. Plateforme et contraintes

| Élément | Exigence |
|---|---|
| Consoles | NES et Famicom ; NTSC (60 Hz) et PAL (50 Hz, compensé : la partie va à la même vitesse ; Dendy traité comme PAL) |
| Cartouche | MMC3 (mapper 4, carte TGROM) : 512 Ko de PRG en 32 banques de 16 Ko (la dernière fixe en $C000), 8 Ko de CHR-RAM, 8 Ko de PRG-RAM (pile facultative pour les sauvegardes) |
| Format | iNES, `dist/royal_martinot.nes` (524 304 octets) |
| Outils | cc65 2.19 (C et assembleur 6502), Python 3 (génération des graphismes, des musiques), make |
| Son | 5 voies de la console (2 carrés, triangle, bruit, DPCM) ; aucune puce son de cartouche |
| Contraintes respectées | 8 sprites par ligne au plus, 3 couleurs par sprite, aucune écriture vidéo pendant le dessin de l'image, budget de copie vidéo par image (VBlank), lecture des manettes sûre avec les échantillons DPCM |

Le jeu doit se construire de façon reproductible : deux constructions successives donnent la même ROM (même empreinte SHA-256, notée dans le rapport).

## 3. Parcours et écrans

| Écran | Rôle |
|---|---|
| Générique de lancement | ~30 s, fanfare qui déraille, « LOADING PRESTIGE… 117 % », critiques élogieuses, logo dont un N tombe ; passable (deux appuis, le jeu se vexe au premier) |
| Écran titre | JOUER, MODE D'EMPLOI, PALMARÈS, CODE DE REPRISE ; court en perspective, balle géante ; démonstration après 20 s sans appui ; reprise d'un match interrompu (B) s'il y en a un |
| Réglages | Liste centrée devant une balle en relief, libellés en bleu, valeurs en jaune, aide de deux lignes sur la ligne choisie, accolades par groupe ; page OPTIONS à part ; réglages mémorisés |
| TON JOUEUR | En compétition : nom, genre, peau, cheveux, tenue ; profils rangés (8 au plus) ; une page par joueur humain |
| Pages illustrées | Tournoi (image d'annonce), joueurs (affiche), court (lieu, surface, météo avec aperçu réel du court) |
| Affiche VS | Bustes en grand qui glissent l'un vers l'autre, « CONTRE », fiche des joueurs (taille, main, classement, face-à-face), conditions et format, rappel des touches |
| Match | Court à plat ou en perspective, panneaux de score, bandeau télé, cérémonies |
| Coup du set | Avant l'écran de fin de set : gros plan HD du plus beau coup du set (§ 12.6) |
| Fin de set | Tableau des sets, durées, statistiques, joueur au service ; un bouton reprend, sinon 10 s |
| Vainqueur, résultats | Portrait HD du vainqueur, puis statistiques complètes ; revanche ou menu |
| Compétition | Écran d'étape (adversaire, code de reprise), tableau ou classement, arborescence du tournoi |
| Podium, trophée, champion | Cérémonies de fin de compétition (§ 15.3) |
| Palmarès | Statistiques, résultats, records et carrière, défis |
| Mode d'emploi | 8 pages illustrées dans le jeu |
| Générique de fin | Après une saison gagnée, au kazoo |

Transitions : fondus et glissements entre écrans ; sons de navigation (monter, descendre, valider, revenir).

## 4. Modes de jeu

| Mode | Contenu |
|---|---|
| Joueur contre CPU | Simple, ou double avec un partenaire CPU |
| 2 joueurs | CONTRE : face à face (en double, chacun a un partenaire CPU) ; ENSEMBLE : même équipe en double contre 2 CPU |
| Compétition | 7 types (§ 15), simple ou double ; jusqu'à 4 humains en simple, 2 en double |
| Carrière | Les compétitions (sauf personnalisée) en simple, comptées pour un classement et des qualités qui progressent |
| Entraînement | 9 exercices dont un tutoriel (§ 16) |
| Démo | L'ordinateur joue seul (aussi lancée par l'écran titre) |

Réglages d'une partie : niveau CPU (FACILE, NORMAL, EXPERT, CHAMPION), surface, lieu, météo, format (1, 3 ou 5 sets ; RAPIDE : sets de 4 jeux). Options : ralentis (NON, OUI TÉLÉ, OUI SIMPLE), vitesse du jeu (lent 75 %, normal, rapide 125 %), fatigue, vue (à plat, perspective), marque au sol, son (musique et sons, sons seuls, aucun).

## 5. Règles du tennis

- Points 0, 15, 30, 40, égalité, avantage ; jeu à deux points d'écart.
- Sets de 6 jeux à deux jeux d'écart ; jeu décisif en 7 points à 6-6 (à 4-4 en format rapide).
- Service alterné à chaque jeu, du côté droit puis gauche ; deux fautes : double faute ; let au service (bande puis bon carré) à remettre.
- Une balle qui touche la ligne est bonne (le jugement tient compte du rayon de la balle) ; une bande en cours d'échange reste en jeu.
- Changement de côté après chaque jeu impair, tous les 6 points du jeu décisif, en fin de set si le total de jeux est impair.
- Double : couloirs en jeu sauf au service, service alterné entre partenaires, chacun reçoit de son côté.
- Une balle faute peut être renvoyée hors jeu, comme sur un vrai court (le point reste joué).
- Tirage au sort au début du match : le gagnant choisit servir ou le côté.

## 6. Commandes

**Échange** (HAUT et BAS sont relatifs au joueur : HAUT = vers l'adversaire) :

| Commande | Coup |
|---|---|
| A, maintenu puis relâché | Lifté ; plus armé = plus fort, plus bombé, plus risqué |
| B | Coupé ; armé : plus long, plus vif, fuse bas |
| A + HAUT | À plat : tendu et rapide, moins précis |
| A + BAS | Croisé court, angle réglé par l'armé |
| B + HAUT | Lob (court si relâché vite, long si tenu ; défensif du fond, d'attaque de l'intérieur) |
| B + BAS | Amortie |
| GAUCHE / DROITE à l'impact | Viser une ligne de côté (croisé ou le long de la ligne selon la position) ; sans direction : vers le centre |
| START | Pause : JOUER / QUITTER, RALENTI, VUE ; SELECT quitte |

**Service** : GAUCHE/DROITE pour se placer, A ou B lance, A (puissant) ou B (coupé) au sommet ; GAUCHE/DROITE vise l'extérieur ou le T, HAUT long, BAS court ; balle non frappée : lancer à refaire sans pénalité.

**Manettes** : manette 1 et manette 2 ; en compétition à 4, les joueurs 1 et 3 jouent avec la manette 1, 2 et 4 avec la manette 2.

## 7. Coups et physique de la balle

### 7.1 Balle

- Trajectoire en 3 dimensions (position au sol et hauteur), gravité, effet (lifté, coupé, à plat, amorti) qui modifie la courbe et le rebond.
- Rebond selon la surface (restitution et frottement) et la météo (pluie : plus bas, plus glissant).
- La balle grossit en montant, s'aplatit au rebond ; son ombre la situe toujours ; sa couture tourne selon l'effet ; elle se voit à travers les mailles du filet.

### 7.2 Frappe

- Zone de frappe de ±22 px de chaque côté du joueur ; balle loin du corps : frappe en extension, moins précise.
- **Pas vers la balle** : balle venant vers le joueur, dans sa moitié, à sa hauteur (de 40 px devant à 31 px derrière), passant entre 17 et 27 px sur le côté : le joueur se rapproche automatiquement de 2 px par trame (4 px une trame sur deux pour l'ordinateur en double).
- **Frappe parfaite** : balle à côté du corps et bouton relâché dans les 3 images avant l'impact : environ +40 % de vitesse, presque sans écart, « tchak » et éclat ; le lob parfait tombe plus loin et pile où il est visé.
- **Volée** avant le rebond (tous les coups, en plus court) ; **smash** au-dessus de 24 px (à plat, long, en angle, coupé, amorti) ; **smash sauté** sur une balle très haute dans les deux tiers avant du court, aussi après le rebond d'un lob.
- **Plongeon** : décidé au lâcher du bouton quand la balle passera trop loin (jusqu'à ~40 px au-delà de la portée) ; lob de sauvetage en vol, puis relevé un genou à terre (~0,5 s immobile). Plongeon élargi sur un service canon.

### 7.3 Service

- Précision selon la proximité du sommet du lancer ; trois profondeurs (milieu, ligne, court) ; angle selon la place du serveur.
- **Service canon** : A pile au sommet (fenêtre de 2 images), ~50 % plus rapide, presque sans écart, toujours dans le carré, bandeau avec la vitesse.
- Vitesse affichée façon télévision (environ 140 km/h coupé, 170 à plat, 210 canon).
- Après le service, le serveur fait un pas d'environ 70 cm dans le court.

### 7.4 Fatigue (option)

Au-delà de 10 frappes, tous les joueurs ralentissent jusqu'à environ 20 % et frappent plus fort mais moins précisément (sauf la frappe parfaite) ; goutte de sueur ; tout revient au point suivant ; pas à l'entraînement.

## 8. Déplacements des joueurs

| Exigence | Valeur |
|---|---|
| Vitesse latérale (humain) | 140/64 px par trame (2,2 px) |
| Vers le filet et en reculant | 11/16 de la vitesse latérale (le court logique est tassé en longueur : 13,1 px par mètre en largeur, 7,1 en longueur) ; idem pour l'ordinateur |
| Diagonale | 3/4 sur chaque axe (pas plus rapide qu'en ligne droite) |
| Ordinateur | 74 à 132 (selon le niveau) au lieu de 140 |
| Pendant l'armé | Moitié de la vitesse ; un tiers pendant le geste |
| Terre battue | Départ progressif (+16/64 px par trame, ~9 trames jusqu'à la pleine vitesse) ; glissade à l'arrêt (~15 px de côté, ~8 px vers le filet) et au demi-tour ; poussière, trace |
| Glace | Inertie : départ progressif, longue glissade (~23 px de côté, ~10 px vers le filet), éclats |
| Plage | Départ lourd, arrêt net, gerbe de sable |
| Autres surfaces | Arrêt net |
| Ordinateur pendant l'échange | S'arrête toujours net pour bien se placer (il glisse en fin de point) |

**Placement au service** : serveur les pieds contre sa ligne ; receveur environ 1 m derrière sa ligne en première balle (6 px sur terre et sable, 8 sur dur, 10 sur gazon, moquette et glace), contre la ligne en seconde balle ; en double, partenaire du serveur au filet, partenaire du receveur vers la ligne de service.

## 9. Personnages et joueurs

21 personnages (11 hommes, 10 femmes), chacun avec ses couleurs, sa silhouette et ses gestes de fête. Le style ne compte que pour l'ordinateur : à la manette, tous ont les mêmes qualités (sauf qualités de carrière).

| Style | Personnages |
|---|---|
| Équilibré | Alex, Ines |
| Fond de court | Maya, Luca |
| Puissance | Leon, Ivan, Max |
| Filet (service-volée) | Nina, Lina |
| Défensif | Omar, Jade, Papi |
| Offensif | Zoé, Tom, Lola |
| Tactique (lobs, amorties) | Hugo, Noah |
| Placement | Emma, Sara |
| Fantaisie | Margaux, Titou |

Margaux, Max, Lola, Papi et Titou sont réservés aux joueurs : jamais tirés au sort comme adversaires en compétition. Margaux ne joue pas au club nudiste.

**Joueur personnalisé** (compétition) : nom de 5 lettres, genre, peau, cheveux, tenue ; jusqu'à 8 profils gardés par la cartouche. En match, contour, raquette, short et cheveux sont noirs (3 couleurs par sprite) ; la couleur des cheveux se voit sur les images HD et l'affiche.

## 10. Intelligence artificielle

- **Niveaux** : FACILE, NORMAL, EXPERT, CHAMPION (vitesse, temps de réaction, imprécision d'anticipation, fautes directes, puissance, marge).
- **Prévision** du point de frappe, mise à jour une trame sur quatre ou à chaque frappe adverse ; erreur d'anticipation tirée à chaque frappe adverse.
- **Styles** : puissance, marge, imprécision, montée au filet, goût du lob, de l'amortie, du coupé, recul au replacement (9 profils).
- **Adaptation** : se décale vers le côté où l'humain joue le plus ; lobe davantage contre un joueur qui monte souvent ; tactique selon le score (mené : risques et filet ; devant : jeu placé ; balle de set ou de match : presque plus de fautes ; balle de break contre lui : première balle assurée).
- **Service varié** (à plat ou coupé selon le style, extérieur, corps ou T, long ou court) ; change parfois de place avant de servir ; délai au hasard avant le lancer (0,5 à 1,5 s).
- **Coups variés** (à partir de NORMAL) : croisé court, volée croisée, amortie de volée, smash en angle ou amorti ; EXPERT : smash sauté, recul sur le lob ; EXPERT et CHAMPION réussissent parfois un service canon.
- **Plongeon** quand il n'arrivera pas à temps en courant (souvent en Expert, rarement en Facile), jamais sur une balle qui sort.
- **Double** : un seul partenaire prend la balle (celui de la moitié concernée, ou le plus proche ; avec un équipier humain, l'ordinateur prend toute sa moitié), l'autre couvre ; décisions alternées entre équipiers.

## 11. Surfaces, lieux et conditions

### 11.1 Surfaces

| Surface | Balle | Joueurs |
|---|---|---|
| Terre battue | Rebond haut, balle ralentie | Glissade, départ progressif |
| Gazon | Rebond bas, balle qui fuse | — |
| Dur | Équilibrée | — |
| Moquette | Rapide et assez basse | — |
| Plage (fantaisie) | Très lente, rebond très haut ; balle vert-jaune | Départ lourd |
| Glace (fantaisie) | File au ras du sol | Inertie, longues glissades |

### 11.2 Lieux

Stade (tribunes pleines), Club (arbres, bancs), Salle (gradins, panneaux lumineux), Château (murailles, bannières, torches, fanfare), Parc (automne, feuilles, écureuil), Court Margaux (rose, cœurs et étoiles, arbitre princesse), Club nudiste « Les Bronzés » (à débloquer en gagnant une compétition ; joueurs et public au naturel sans détail, censure en mosaïque sur les images HD, annonces adaptées). Le lieu ne change pas le jeu ; ses animations n'ont lieu qu'entre les points.

### 11.3 Conditions

Jour, Nuit (en salle : soirée), Pluie (gouttes, rebonds plus bas ; pas en salle), Crépuscule (lumière qui change au fil des jeux jusqu'aux projecteurs, plans plein écran du soleil couchant ; hors compétition, en plein air).

## 12. Réalisation télévisée

### 12.1 Score et annonces

- Panneaux de score dans les coins (nom, points, serveur, sets) ; bandeau détaillé en bas après chaque point (noms, jeux de chaque set, points), qui monte du bas et reste jusqu'à un appui humain ; l'ordinateur attend cet appui pour servir.
- Annonces au centre : faute, let, égalité, avantage, balle de set ou de match, jeu décisif, changement de côté, ACE et sa vitesse, coups gagnants nommés (SMASH SAUTÉ, PASSING, LOB GAGNANT…), BALLE LONGUE / BALLE LARGE avec la distance.
- Arbitre de chaise animé (regard, bras), voix échantillonnées : « Out! », « Fault! », « Let! », « Deuce! », « Advantage! », « Game! ».

### 12.2 Ralentis (option)

- Après un ace, un coup gagnant, une frappe parfaite gagnante ou un long échange : ralenti à demi-vitesse (140 trames), passable.
- OUI TÉLÉ : gros plan HD de la frappe décisive (travelling, balle sur le tamis, titre lettre par lettre), puis joie en gros plan ; OUI SIMPLE : ralenti seul, rejoué seulement pour les balles limites.
- Smash sauté gagnant toujours rejoué ; plongeon gagnant sur un canon : gros plan.

### 12.3 Arbitrage vidéo

Balle dehors de 30 cm au plus, ou bonne sur la ligne ou à moins de 10 cm : zoom x 2 (croix de visée sur le rebond), puis vue à l'échelle (ligne de 5 cm, balle de 6,7 cm), verdict et distance (« DEHORS ! / DE 23 CM », « LIGNE / TOUCHÉE ! », « DEDANS / DE 12 CM », en millimètres sous 1 cm). Marque au sol (option) à l'endroit de l'impact jusqu'au service suivant.

### 12.4 Statistiques au changement de côté

Pendant que les joueurs sont assis : score, premières balles, aces, coups gagnants, service le plus rapide, balles limites, vitesse moyenne des premières balles en barres ; un appui passe à la page suivante.

### 12.5 Public

Suit la balle du regard, ola après les beaux points, standing ovation (long échange, smash sauté, fin de match), « OOOH » sur une balle dehors de peu, soupir sur une double faute, applaudissements rythmés avant une balle de match, silence au lancer ; drapeaux des supporters ; photographes (stade, salle).

### 12.6 Le coup du set

Chaque point gagné sur un coup est noté : plongeon gagnant 90, smash sauté 85, passing et lob gagnants 75, amortie et coup parfait 70, volée et retour gagnants 60, smash 50, coup gagnant 40, ace 40 à 75 selon la vitesse, long échange (12 frappes ou plus) 50 + le nombre de frappes ; balle de set jouée : + 15. À la fin de chaque set (sauf le dernier), avant l'écran du set : gros plan HD du joueur, « COUP DU SET » et le coup (deux lignes de 8 lettres au plus), confettis ; un bouton passe après 1 s, sinon 4 s.

### 12.7 Cérémonies et plans

Entrée des joueurs par le tunnel et salut ; tirage au sort à pile ou face ; changement de côté sur les chaises (serviette, gourde) ; fin de set annoncée ; balle de match (à genoux, allongé, poignée de main, salut à l'arbitre) ; fête du vainqueur (sautillements, confettis, feux d'artifice) ; ramasseuse de balles ; survol du stade avant les finales ; portrait HD du vainqueur. A ou START passe chaque séquence.

## 13. Graphismes et animations

- Deux vues : à plat (d'origine) et perspective (court et tribunes resserrés de 15 % vers le fond, lignes au pixel près) ; même jeu dans les deux.
- Joueurs de 16 × 24 px, 42 poses : attente, course en 4 temps et de profil, pas chassés, coups (préparation, armé, impact, accompagnement propres à chaque coup), volée, smash au sol et sauté, plongeon, glissades, service (rebonds de la balle, flexion, extension), réception, fêtes et dépits propres au personnage.
- Côté revers, la raquette reste dans la main droite : revers à une main, fente à gauche, smash, service sans miroir ; seul le revers à deux mains est dessiné en miroir (les deux mains tiennent le manche).
- Ombres, poussière, éclaboussures, traînée du service canon, éclat de la frappe parfaite.
- Images haute définition plein écran : gros plans des coups, vainqueur, champion à la coupe, ramasseuse, public debout, soleil couchant, images des tournois.
- Menus habillés : fond selon une surface au hasard, titres en lettres dorées, filets dorés, balles animées.

## 14. Audio

- Musiques à 4 voix : générique (fanfare qui déraille), polka de cirque des menus, interlude de fin de set, victoire, défaite, hymne du podium, riff de la bande-annonce, kazoo du générique de fin, fanfares des tournois et du château.
- Pas de musique pendant le match.
- Échantillons : voix de l'arbitre, impacts de raquette selon le coup (« tac », « ploc », « poc »).
- Bruitages : souffle du geste, rebond selon la surface et la force, pas, bip du juge électronique (grave dehors, aigu point marqué), public (clameur, ola, applaudissements, « OOOH »), sons de navigation.
- Réglage SON appliqué dès le générique.

## 15. Compétitions et carrière

### 15.1 Types

| Compétition | Format |
|---|---|
| Tournoi | 8 joueurs, élimination directe |
| Poules | 2 poules de 4, demi-finales croisées, finale |
| Championnat | 6 joueurs, toutes rondes |
| Saison | 4 tournois (terre, gazon, dur, moquette), points et classement général |
| Personnalisé | 4 ou 8 joueurs, niveau fixe ou progressif, surfaces variées ou non |
| Le Grand Martinot | 4 tournois de 16 (Open d'Augustralie, Debogarros, Martinbledon, US Opaul), au stade, de jour, 3 sets, finales en 5 ; Grand Chelem |
| Le Martinworld Tour | 7 tournois de 8 sur toutes les surfaces, 3 sets, finales en 5 ; Grand Chelem |

### 15.2 Déroulement

Écran d'étape (adversaire, niveau, surface, lieu, code), tableau doré, classement, arborescence ; matchs entre ordinateurs simulés selon leur niveau ; joueurs humains à tour de rôle (le moins avancé d'abord) ; bande-annonce et images des tournois pour le Grand Martinot et le Martinworld Tour.

### 15.3 Fin de compétition

Podium sur le court de la compétition (médailles, hymne, coupe, feux d'artifice), puis image HD du champion ; Grand Martinot ou Martinworld Tour : tapis rouge, trophée, conférence de presse ; saison gagnée : générique de fin.

### 15.4 Carrière

Départ 100e ; points selon le rang, le type et le niveau ; classement de 100e à 1er ; tous les 400 points, une qualité progresse à tour de rôle (service, vitesse, précision), 5 crans chacune, actives seulement en carrière.

## 16. Entraînement

Exercices : frappes et cibles, déplacements, régularité, précision, volée, service, joueur fixe, personnalisé (côté, vitesse, effet, nombre de balles), tutoriel guidé. Meilleur score gardé. Retour sur le timing à chaque coup (« SERVICE CANON », « TROP TÔT DE 3 IMAGES », « COUP PARFAIT ! », « RELÂCHEZ LE BOUTON AVANT », « BALLE TROP PRÈS DU CORPS »).

## 17. Sauvegardes, palmarès et codes

| Élément | Exigence |
|---|---|
| Palmarès | Statistiques (simple, double), résultats et historique (8 dernières), records (échange, aces, service le plus rapide), carrière, 12 défis ; seuls comptent les matchs de la manette 1 ; effacement par deux SELECT |
| Réglages | Mémorisés au lancement de chaque partie |
| Profils de joueur | 8 au plus |
| Reprise de match | Match hors compétition sauvegardé à chaque point (score, statistiques, vitesse moyenne des services) ; proposé au rallumage ; effacé à la fin du match |
| Codes de reprise | 13 signes pour une compétition (étape, résultats, personnages, réglages, trophées), contrôle sur 12 bits |
| Persistance | Tant que la console est allumée ; après extinction avec une cartouche à pile |

## 18. Exigences de qualité et de performance

- **Logique indépendante de l'affichage** : la partie avance à 60 trames logiques par seconde ; une image en retard est rattrapée par une trame logique sans dessin, sans changer la partie.
- **Fluidité** (images rattrapées pendant l'échange, mesurées par la suite de tests) :

  | Situation | Exigence | Mesure 3.34 |
  |---|---|---|
  | Simple, à plat et en perspective | ≤ 2,5 % | 0,7 % sur terre battue en perspective |
  | Double à plat (moquette) | ≤ 1 % | 0,3 % |
  | Double en perspective (moquette) | ≤ 1,5 % | 0,5 % |
  | Double en perspective (terre battue) | ≤ 4 % (objectif 1 %) | environ 2 % |
  | Vitesse du jeu en double | ≥ 0,97 | 1,000 |

- **Matériel** : aucune écriture vidéo ni copie de sprites pendant le dessin de l'image, pile contrôlée, aucune pose affichée sans ses tuiles.
- **Tests automatiques** : 518 vérifications sur émulateur (règles, codes, physique, IA, écrans, animations, mémoire), toutes réussies avant chaque livraison ; banc d'équivalence (`tests/bench.sh`) : une optimisation doit laisser la partie identique au bit près.
- **Textes** : contrôle automatique des textes affichés (longueur, caractères disponibles).

## 19. Limites connues et hors périmètre

- Double en perspective sur terre battue : environ 2 % d'images rattrapées (objectif 1 % non atteint sans modifier le comportement de l'IA ou du public).
- Ralenti de l'échange le plus long en fin de set : impossible faute de mémoire (2,5 Ko) ; remplacé par le coup du set (§ 12.6).
- Plongeon vers la gauche dessiné en miroir (sans main visible : juste dans les deux sens).
- Joueur du haut, vu de face, dessiné comme celui du bas (main de la raquette du côté droit de l'écran).
- 3 couleurs par sprite : contour, raquette, short et cheveux noirs en match.
- Place restante limitée : environ 17 tuiles de sprites, 42 poses au plus (index sur un octet), quelques dizaines d'octets dans la banque fixe.
- Tests sur vraie console : liste à cocher fournie, à faire par le propriétaire.

## 20. Livrables et validation

| Livrable | Emplacement |
|---|---|
| ROM | `dist/royal_martinot.nes` |
| Sources | `src/` (C et assembleur), `tools/` (générateurs), `cfg/` (carte mémoire), `Makefile` |
| Tests | `tests/` : suite sur émulateur, banc d'équivalence et profil |
| Documentation | `docs/MANUEL.md`, `docs/TECHNIQUE.md`, `docs/RAPPORT.md` (version, empreinte, résultats des tests), `docs/VERIFICATION_CONSOLE.md`, ce cahier des charges |

**Procédure de livraison d'une version** : contrôle des textes ; deux constructions identiques (même SHA-256) ; suite complète de tests sans échec ; mise à jour du rapport, du manuel, de la documentation technique et de la liste de vérification sur console ; ROM copiée dans `dist/` ; commit et publication.

**Validation finale** : chaque ligne de la liste de vérification sur console (NTSC et PAL si possible, cartouche avec pile) cochée par le propriétaire.
