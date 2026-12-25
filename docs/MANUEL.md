# Royal Martinot — Manuel du joueur

Royal Martinot est un jeu de tennis 8 bits original pour NES et Famicom. Il se joue seul contre l'ordinateur ou à deux, en simple comme en double, en match, en compétition ou à l'entraînement.

Ce manuel est aussi intégré au jeu : à l'écran titre, choisissez **MODE D'EMPLOI** (8 pages ; GAUCHE/DROITE pour changer de page, B pour revenir).

![Aperçu](img/apercu.png)

## 0. Générique de lancement

À l'allumage, un générique d'une trentaine de secondes rappelle à tous l'importance de l'événement… et tourne un peu mal. La fanfare commence majestueuse, puis déraille : fausses notes, accélération, arpèges affolés, glissade jusqu'au grave, silence gêné et « pouet » final.
1. « BRUNO MARTINOT PRESENTS » ;
2. « IN ASSOCIATION WITH AUGUSTIN MARTINOT — CHIEF EXECUTIVE SON » ;
3. « A ROYAL MARTINOT PRODUCTION — FILMED IN GLORIOUS 8-BIT TECHNICOLOR » ;
4. « LOADING PRESTIGE… » : la barre de chargement monte à 99 %, hésite, puis grimpe à **117 %** et déborde de son cadre (« OVERLOAD ! ») ;
5. la critique : cinq étoiles, « MAGNIFIQUE. » (Bruno Martinot), « THE GREATEST TENNIS GAME EVER MADE IN THIS HOUSE. » (Augustin Martinot), « WINNER - BEST GAME 2026 (CATEGORY: OUR LIVING ROOM) » ;
6. les mentions légales : « NO TENNIS BALLS WERE HARMED DURING PRODUCTION », « RATED A FOR AUGUSTIN », « POWERED BY 1.79 MHZ OF PURE LUXURY », « OFFICIAL SPONSOR : THE FAMILY FRIDGE », « 0 % CALORIES » ;
7. la révélation du logo : chaque lettre géante tombe avec un « boum », l'or scintille, confettis… et l'ovation se réduit à un seul « *CLAP* ». Puis une balle de tennis fait tomber le N de MARTINOT ; le stagiaire arrive, s'excuse (« OOPS. SORRY. ») et le remet en place : « (PRESTIGE RESTORED) ».

**Passer le générique** : au premier bouton, le jeu se vexe (« ARE YOU SURE? THIS IS VERY PRESTIGIOUS. ») ; au second, il cède (« FINE. ») et l'écran titre apparaît. Le réglage SON mémorisé s'applique dès le générique.

## 1. Écran titre

**HAUT/BAS** choisit une entrée et **A** la valide. **START** ouvre directement la configuration. La grosse balle du titre est posée sur un court en perspective (lignes blanches).

| Entrée | Rôle |
|---|---|
| JOUER | Configuration de la partie |
| CRÉER UN JOUEUR | L'atelier des joueurs créés (voir 7 ter) |
| SCÉNARIOS | 16 situations de match à renverser (voir 8 quater) |
| MODE D'EMPLOI | Les commandes et les règles, dans le jeu |
| PALMARÈS | Statistiques cumulées, titres, historique, records |

**SELECT** ouvre la saisie du **code de reprise** d'une compétition.

Sans action pendant 20 secondes, une démonstration démarre (alternativement en simple et en double). **A** ou **START** rend la main.

Depuis la version 2.57, les menus sont habillés : fond vert gazon, titres en grandes lettres dorées entre des filets dorés, reflet qui passe sur le logo et la balle, petite balle qui sautille devant l'entrée choisie ; chaque écran glisse vers sa place en s'ouvrant.

## 2. Configuration (écran RÉGLAGES)

La liste est centrée sur l'écran, devant une grande balle de tennis en relief (version 2.96). Les libellés sont en bleu pâle, les valeurs en jaune ; la ligne choisie s'allume (libellé en or, valeur en blanc, flèches **<** **>** autour de la valeur) et une balle rebondit devant elle. Une pastille de la couleur de la surface accompagne la ligne SURFACE ; les deux joueurs choisis encadrent le titre.

Depuis la version 2.59, le fond des menus change à chaque allumage : terre battue, gazon, dur ou moquette. Depuis la version 2.58 : en bas de l'écran, deux lignes expliquent la **ligne choisie** et sa valeur (pour un joueur : son style de jeu) ; une **accolade dorée** dans la marge réunit les lignes de chaque groupe (partie, joueurs, match, options) ; (jusqu'à la version 2.76, les portraits des joueurs encadraient le titre ; depuis la 2.77, les joueurs, le lieu et la surface se choisissent sur les pages illustrées qui suivent). Un petit son monte ou descend quand une valeur change, et une note descend quand on revient avec B.

**HAUT/BAS** choisit une ligne, **GAUCHE/DROITE** change la valeur. **START** lance la partie, **B** revient au titre. Les lignes affichées dépendent du mode. Tout le contenu est disponible dès le départ.

**Page OPTIONS (version 2.78)** : ce qui se règle une fois pour toutes (RALENTIS, VITESSE JEU, FATIGUE, VUE, SON) est sur une page à part. La dernière ligne des réglages, **OPTIONS**, l'ouvre (A ou DROITE) ; **RETOUR** (A ou GAUCHE) ou **B** ramène aux réglages. START lance la partie depuis les deux pages.

**Depuis la version 2.76**, les choix qui se voient ne sont plus dans cette liste : après **START**, des **pages illustrées** se suivent, dans l'ordre :
1. **le tournoi** (compétition TOURNOI : un des 8 tournois Martinot, sur son image d'annonce ; il impose la surface et le lieu ; le London Rat Open se joue au Ratodrome) ;
2. **les joueurs** : l'affiche du match, avec les bustes, les noms et les styles ; le joueur que l'on choisit est entre flèches (en compétition, il se choisit donc après le type de compétition) ;
3. **le court** (version 2.77) : **lieu, surface et météo sur le même écran**, le vrai court en aperçu qui change à chaque choix : ses couleurs, son décor et la lumière (nuit, pluie qui tombe, teinte du couchant). **HAUT/BAS** choisit la ligne (repérée par « > »), **GAUCHE/DROITE** change la valeur. En compétition, seules les lignes libres s'affichent (la météo seule pour un tournoi Martinot, sans surface en saison) ; au Grand Ratinot et au MartinWorld Rat Tour, tout est imposé et la page n'apparaît pas.

**GAUCHE/DROITE** change le choix, **A** passe à la page suivante, **B** revient à la précédente (ou aux réglages), **START** valide tout d'un coup. En compétition, la ligne **HUMAINS** (version 2.78) dit combien de joueurs humains jouent ; autrefois, la ligne **JOUEUR 2** (CPU ou MANETTE 2) choisissait qui joue le partenaire en double ; en compétition en simple, elle devenait **JOUEURS** (1 à 4, version 2.77) : le nombre de joueurs humains inscrits (voir § 7).

| Ligne | Choix |
|---|---|
| MODE | 1 joueur VS CPU · 2 joueurs · Compétition · Saison mondiale · Entraînement · Démo (version 2.78 ; Saison mondiale, à la place de Carrière, depuis la 3.94) |
| JEU | Simple · Double. À 1 joueur, le double se joue avec un partenaire CPU ; à 2 joueurs CONTRE, chacun a un partenaire CPU |
| FORMULE (2 joueurs) | CONTRE : face à face, en simple ou en double · ENSEMBLE : dans la même équipe, en double contre 2 CPU (version 2.78) |
| HUMAINS (compétition) | Nombre de joueurs humains : 1 à 4 en simple, 1 ou 2 en double ; les joueurs 1 et 3 jouent avec la manette 1, les joueurs 2 et 4 avec la manette 2 (version 2.78, au lieu de JOUEUR 2 / JOUEURS) |
| JOUEUR 1 / JOUEUR 2 | 21 personnages (11 hommes, 10 femmes, dont **Margaux**, et les nouveaux **MAX**, **LOLA**, **PAPI** et **TITOU**), chacun avec son style de jeu. En compétition de double, JOUEUR 2 devient PARTENAIRE |
| NIVEAU CPU | Facile · Normal · Expert |
| SURFACE | Terre battue · Gazon · Dur · Moquette · Plage · Glace (les deux dernières sont des terrains fantaisie) |
| LIEU | Stade (tribunes pleines) · Club (extérieur, arbres) · Salle (intérieur) · Club nudiste (bonus à débloquer, voir § 9 bis ; panneau « BRONZES » à côté du score) · Court Margaux (court rose, décor de cœurs, fleurs et étoiles, petit panneau « MARGAUX » à côté du score) · **Château** (murs de pierre, bannières royales, torches, spectateurs aux balcons) · **Parc** (arbres aux couleurs de l'automne) · **Ratodrome** (version 3.87 : le court des égouts de Londres, entre deux quais de briques où les rats font le public, le long d'un canal vert éclairé par des lanternes à gaz) |
| MÉTÉO (page du court) | Jour · Nuit (en salle : SOIREE, court éclairé, version 2.79) · Pluie · Crépuscule (depuis la version 2.71). Depuis la version 2.77, elle se choisit sur la page du court, avec l'aperçu, et non plus dans les réglages (sauf en démo, ligne CONDITIONS). Il ne pleut pas en salle, et le crépuscule est réservé aux matchs hors compétition, en plein air : ces choix ne sont alors pas proposés |
| FORMAT | 1 set · 3 sets · 5 sets · Rapide (sets de 4 jeux) |
| RALENTIS (page OPTIONS) | Ralenti automatique après les plus beaux points : NON ; OUI, TELE (avec gros plan du coup et zoom sur le rebond, depuis la version 2.67) ; OUI, SIMPLE (le ralenti seul, plus court, version 2.69) |
| VITESSE JEU (page OPTIONS) | Lent (75 %, idéal pour débuter ou pour les enfants) · Normal · Rapide (125 %). Aussi en compétition et à l'entraînement. En Lent, une petite croix montre une demi-seconde où va tomber la balle adverse |
| FATIGUE (page OPTIONS) | Oui/Non. Au-delà de 10 frappes dans un échange, tous les joueurs (humains et CPU) ralentissent peu à peu, jusqu'à environ 20 %, et une goutte de sueur clignote au-dessus d'eux. Faute de jambes, ils frappent plus fort pour conclure (jusqu'à +23 %), mais moins précisément. Seule la frappe parfaite reste précise : c'est la meilleure façon de finir un long échange. Tout redevient normal au point suivant. Pas de fatigue à l'entraînement |
| VUE (page OPTIONS) | Perspective (par défaut depuis la version 3.58) · À plat (vue d'origine). Perspective : le court et les tribunes se resserrent de 15 % vers le fond, comme vus depuis le haut des gradins ; au fond, les spectateurs sont plus petits. Depuis la version 2.64, les lignes obliques du court sont tracées au pixel près. Le jeu est exactement le même (règles, vitesse, commandes) ; seul l'affichage change |
| COTE FIXE (page OPTIONS, version 3.47) | NON (par défaut) · OUI. Avec OUI, en match contre l'ordinateur (en simple ou en double), votre équipe reste en bas de l'écran pendant tout le match : aux changements de côté, chacun garde sa moitié et c'est la « caméra » qui change de coin : l'arbitre, sa chaise et les chaises des joueurs passent de l'autre côté du filet (un éclair blanc marque le changement de caméra). Aussi en compétition ; sans effet entre deux humains et à l'entraînement |
| REPERE (page OPTIONS, version 3.47) | NON (par défaut) · OUI. Avec OUI, en match, quand la balle vient vers vous au fond du court, une petite croix au sol montre où vous placer pour la frapper à côté du corps (le point de frappe prévu, comme le calcule l'ordinateur). Pas au filet ni sur un lob ; gardée avec les autres réglages |
| MARQUE (page OPTIONS, version 3.05) | OUI (par défaut) · NON. Avec OUI, quand un point se termine sur une balle tombée près d'une ligne (bonne à 10 px ou moins de la ligne depuis la version 3.07, 4 avant ; dehors à 6 px ou moins), une petite marque (4 × 2 px, version 3.06) reste au sol à l'endroit de l'impact, en clignotant, et disparaît en même temps que le bandeau du score. Pas en entraînement |
| TREMBLEMENT (page OPTIONS, version 3.71) | OUI (par défaut) · NON. Avec OUI, l'écran tremble d'un bloc à chaque coup parfait, au moment de la frappe (version 3.73 : plus de second tremblement quand il est gagnant) ; avec NON, l'impact se fige toujours un instant (balle blanche, « tchak »), mais l'écran reste immobile. Gardée avec les autres réglages |
| SON (page OPTIONS) | Musique + sons · Bruitages seuls · Aucun. L'écran titre et le menu partagent la Marche pour la cérémonie des Turcs de Lully (depuis la 3.67 ; avant, une polka de cirque) : « Bruitages seuls » la fait taire |

**Ce qui distingue les lieux (version 2.79)** : au château, les flammes et les bannières vacillent et une fanfare sonne au changement de côté et à la fin du match ; au club, un vol de petits oiseaux passe en chantant entre les points et le public applaudit poliment après les beaux points (ace, long échange) ; au parc, les oiseaux chantent et le public applaudit aussi ; au parc, des feuilles d'automne tombent ; au stade, la clameur dure plus longtemps ; en salle, les panneaux s'allument (en silence) quand le public réagit, et la nuit devient une soirée ; au court Margaux, le court prend un rose différent selon la surface, des petits cœurs montent sur les côtés et les étoiles scintillent ; au stade et en salle, les photographes mitraillent après les beaux points ; au château, un vol d'oiseaux passe de temps en temps ; au parc, un écureuil descend parfois le long du court ; au club nudiste, l'affiche du match, les gros plans des ralentis, le portrait du vainqueur et la ramasseuse montrent les joueurs nus, avec une mosaïque de censure sur le bassin et la poitrine des joueuses, comme à la télévision. Des papillons y volettent, les oiseaux chantent et le public applaudit. Ces animations et ces sons n'ont lieu qu'à la fin des points, tant que le bandeau du score est affiché, et pendant les pauses (changement de côté, cérémonies), jamais pendant le lancer du service ni l'échange. Au **Ratodrome** (version 3.87), les flammes vertes des lanternes à gaz vacillent et l'eau du canal ondule, des gouttes tombent de la voûte, un rat court parfois le long du quai ; l'arbitre est un rat noir à monocle, et ce sont des rats qui applaudissent (ils lèvent les pattes à l'ola). Sous terre, il fait toujours le même temps : ni nuit, ni pluie, ni crépuscule. Le lieu ne change rien au jeu lui-même (seules la surface et la météo comptent). En salle, ni pluie ni crépuscule.

Les réglages du menu sont **mémorisés** au lancement de chaque partie. Sur une cartouche à pile, ils sont retrouvés au prochain allumage ; le palmarès n'est pas touché.

Selon le mode, d'autres lignes apparaissent :
- **Compétition** : type de compétition et, pour le tournoi personnalisé, le nombre de joueurs, la progression des adversaires et la variété des surfaces ;
- **Entraînement** : l'exercice et, pour l'exercice personnalisé, le côté, la vitesse, l'effet et le nombre de balles.

Le style de jeu ne concerne que les personnages joués par l'ordinateur. Pour un joueur à la manette, le personnage ne change que l'apparence (couleurs, silhouette, gestes de fête) : vitesse, puissance et coups sont les mêmes pour tous.

| Personnage | Style |
|---|---|
| Alex, Ines | Équilibré |
| Maya, Luca | Fond de court |
| Leon, Ivan | Puissance |
| Nina, Lina | Filet (service-volée) |
| Omar, Jade | Défensif |
| Zoé, Tom | Offensif |
| Hugo, Noah | Tactique (lobs, amorties) |
| Emma, Sara | Placement (précision) |
| **Margaux** | Fantaisie : varie tout, adore l'amortie et le lob, monte volontiers au filet. Cheveux longs, blonds et bouclés ; tenue rose clair, la seule de cette couleur, choisie pour rester visible sur tous les courts, y compris le sien. Elle ne joue jamais au club nudiste, et c'est toujours vous qui la choisissez : elle n'est jamais tirée au sort comme adversaire |

Avant chaque match, un **écran de présentation** rappelle l'épreuve, les joueurs, leur niveau et leur style, la surface, le lieu, les conditions et le format. **A** lance le match.

## 3. Commandes

### Pendant l'échange

| Commande | Action |
|---|---|
| Croix | Se déplacer sur toute sa moitié de court |
| **A** (maintenir puis relâcher) | Frappe liftée. Plus vous armez longtemps avant l'impact, plus la frappe est forte, bombée et liftée (rebond plus haut), et plus elle est risquée ; relâchée aussitôt, elle tombe un peu plus court, plus sûre |
| **B** | Coup coupé (slice) : balle basse et lente. Armé (version 3.02) : plus long et plus vif, il fuse bas après le rebond, idéal pour monter au filet ; l'armé y ajoute deux fois moins d'imprécision qu'au lifté |
| **A** + HAUT | Frappe à plat : tendue, longue et très rapide, mais moins précise. Mal placé, elle part dans le filet ou dehors |
| **A** + BAS | Croisé court : en angle, dans le carré de service, avec du lift. Idéal pour sortir l'adversaire du court ou passer un joueur au filet. L'armé ferme l'angle : relâché vite, la balle passe à bonne distance de la ligne de côté (prudent) ; bouton tenu, elle rase la ligne, plus dure à rattraper mais plus risquée. L'ordinateur (à partir de Normal) le joue aussi |
| **B** + HAUT | Lob. Relâché vite : **lob court**, plus sûr mais smashable ; bouton tenu : **lob long**, près de la ligne de fond (risque de faute). Depuis le fond du court, le lob part très haut et lent (défensif) ; depuis l'intérieur du court, plus bas et plus vif (lob d'attaque) |
| **B** + BAS | Amortie |
| GAUCHE / DROITE à l'impact | Viser la ligne de côté de gauche ou de droite de l'écran (à 8 px de la ligne) : c'est un coup croisé si la ligne choisie est du côté opposé à votre position, un coup le long de la ligne si elle est de votre côté. Sans direction : la balle part vers le centre du court, à peine croisée (coup sûr, peu dangereux) |
| **START** | Pause, avec le score dans un bandeau au milieu de l'écran (depuis la version 3.86, le bandeau fait défiler toutes les 3 secondes les statistiques du match en cours). Ligne 1 : JOUER (reprendre) ou QUITTER (GAUCHE/DROITE puis A) ; ligne 2 : RALENTI ; ligne 3 (version 2.98) : VUE, À PLAT ou PERSPECTIVE, qui change l'affichage du court tout de suite et reste retenue pour les matchs suivants (HAUT/BAS pour changer de ligne, A ou GAUCHE/DROITE pour changer le réglage). SELECT quitte directement |

**HAUT et BAS sont relatifs à votre joueur** : HAUT veut dire « vers l'adversaire » (coup long : frappe à plat, lob), BAS « vers soi » (coup court : croisé court, amortie). Quand votre joueur est en haut de l'écran, après un changement de côté par exemple, c'est donc BAS qui frappe à plat. GAUCHE et DROITE restent ceux de l'écran.

La frappe part toute seule quand la balle entre dans votre zone de frappe pendant que vous armez, ou juste après avoir relâché le bouton.

Le type de coup dépend aussi de la situation :
- balle prise avant le rebond : **volée**. Vos choix de coup restent valables (lob, amortie, coupé, à plat, croisé court, lifté), en plus court et moins appuyé ; une volée à plat bien armée part plus vite ; l'amortie volée meurt tout près du filet ;
- balle avant le rebond, au-dessus de la tête (plus de 24 px de haut) : **smash**. A : smash à plat ; A + HAUT : vers la ligne de fond ; A + BAS : dans l'angle court. B : smash coupé, plus lent ; B + BAS : smash amorti, qui surprend l'adversaire resté au fond. Plus vous armez (bouton tenu), plus le smash est fort, mais moins il est précis ;
- balle très haute (lob un peu court), si vous êtes dans les deux tiers avant de votre moitié de court : **smash sauté**, le joueur saute et frappe plus fort et plus à plat (le CPU Expert sait aussi le faire) ;
- **placement** (3.45) : la précision dépend de la position de la balle par rapport à votre corps au moment de la frappe. Balle **à côté du corps** (5 à 14 px) : aucune pénalité. Balle **collée au corps** : frappe étriquée, un peu moins précise, et un peu moins rapide quand elle est vraiment collée. Balle **en extension** : d'autant moins précise qu'elle est loin (jusqu'à la limite de portée, 22 px). Frappe **en course** (vous couriez encore à pleine vitesse juste avant l'impact) : un peu moins précise. Armer le bouton ralentit le joueur : **armez tôt**, vous serez placé. L'ordinateur suit exactement les mêmes règles ;
- **frappe parfaite** (lifté, à plat, coupé, croisé court ou lob, après le rebond) : la balle passe **à côté du corps**, ni collée ni en extension, et vous avez **relâché le bouton juste avant** qu'elle n'arrive (fenêtre de 3 images, 1/20 de seconde). Une frappe en plongeon n'est jamais parfaite. La balle part environ 45 % plus vite, tombe plus près de la ligne de fond et, si vous dirigez le coup (GAUCHE ou DROITE), plus près de la ligne de côté (le lob parfait, lui, part aussi lent mais tombe plus loin et pile où vous visez), presque sans écart, avec un « tchak » sec et un petit éclat blanc près de la raquette. Si ce coup est gagnant, le bandeau annonce « COUP PARFAIT ! ». Si vous gardez le bouton enfoncé jusqu'à l'impact, la frappe reste normale. Ordre de grandeur pour un adulte : 10 à 15 % de vos coups au début, 25 à 35 % avec l'habitude. Le palmarès donne votre pourcentage.

### Au service

1. Placez-vous derrière la ligne de fond avec GAUCHE/DROITE.
2. **A** ou **B** lance la balle.
3. Au sommet du lancer, **A** frappe un service puissant, **B** un service coupé plus sûr.
   - Plus la frappe est proche du sommet, plus le service est précis.
   - GAUCHE/DROITE à l'impact vise l'extérieur ou le T.
   - Profondeur (version 3.01) : sans HAUT ni BAS, le service tombe au milieu du carré (le plus sûr) ; HAUT à l'impact (vers l'adversaire) : service long, sur la ligne de service, plus dur à retourner mais plus risqué ; BAS : service court, près du filet, qui surprend.
   - Si vous ne frappez pas, la balle retombe et le lancer est à refaire, sans pénalité.
   - Votre place sur la ligne change l'angle : la balle part de l'endroit où vous êtes vers la zone visée (extérieur, T ou corps). Écarté vers le couloir, le service vers l'extérieur est plus croisé et sort davantage l'adversaire du court ; près du centre, le service au T est plus direct. L'ordinateur, lui, change parfois de place avant de servir (version 2.97).
4. **Service canon** : **A** frappé **pile au sommet** du lancer, dans une fenêtre de 2 images (1/30 de seconde). La balle part environ 50 % plus vite et presque sans écart, toujours dans le carré, avec le bandeau « SERVICE CANON », un « boum » et une petite traînée. Près du sommet, la balle ne bouge presque plus à l'écran : le canon se trouve au **rythme**, environ une demi-seconde après le lancer. En deuxième balle, il est un peu moins précis. Le CPU Expert en réussit parfois ; Facile et Normal jamais.
   - Ordre de grandeur pour un adulte : environ un service canon sur quatre au début, un sur trois à un sur deux avec l'entraînement.
   - Le palmarès compte vos services canon et leur pourcentage parmi vos services frappés avec A ; l'écran de résultats donne le nombre par match.

Le lancer reste visible quelle que soit votre position, y compris quand vous servez du haut de l'écran.

## 4. Règles

- Points 0, 15, 30, 40, égalité, avantage ; il faut deux points d'écart pour gagner le jeu.
- Sets de 6 jeux avec deux jeux d'écart ; **jeu décisif** en 7 points à 6-6 (à 4-4 en format rapide).
- Le service alterne à chaque jeu, du côté droit puis gauche.
- **Fautes** : deux fautes de service font une **double faute**. Un service qui touche la bande du filet puis tombe dans le bon carré est un **let** : il est à remettre, sans faute. Depuis la version 2.76, une balle faute (service faux, balle dehors) peut être renvoyée si votre coup est armé et qu'elle est à portée, comme on le fait sur un vrai court : le point reste joué. Une balle qui touche la ligne, même du bord, est bonne. En ralenti SIMPLE, seules les balles proches de la ligne sont rejouées.
- Une balle qui touche la bande pendant l'échange et passe reste en jeu.
- **Changement de côté** après chaque jeu impair, tous les 6 points du jeu décisif, et en fin de set si le total de jeux est impair.
- **En double** :
  - les couloirs sont en jeu, sauf au service ;
  - les partenaires servent à tour de rôle ;
  - chacun reçoit de son côté (égalité ou avantage).

## 5. Affichage

- Les deux **panneaux de score** occupent les coins supérieurs, au-dessus des tribunes ; les joueurs ne peuvent pas les masquer.
  - Coin gauche : l'équipe qui joue en bas de l'écran ; coin droit : celle du haut.
  - Chaque panneau ne concerne qu'un joueur (ou une équipe) :
    - ligne 1 : le nom ;
    - ligne 2 : les jeux gagnés dans le set en cours (« J 3 »), suivis de `*` si ce joueur sert ;
    - ligne 3 : les points du jeu en cours (0, 15, 30, 40, AV), suivis d'un rond plein par set gagné.
- **L'arbitre parle** : « Out! » sur une balle dehors, « Fault! » sur un service faux, « Let! » sur un let, et depuis la version 2.71 il annonce le score : « Deuce! » (égalité), « Advantage! » (avantage) et « Game! » (fin d'un jeu), juste après l'annonce de la faute, sans la couper. Au court Margaux, la princesse annonce d'une voix plus aiguë.
- **Statistiques au changement de côté** (version 2.72) : pendant que les joueurs sont assis, le bandeau du bas montre le score, puis les premières balles, les aces, les coups gagnants et le service le plus rapide de chacun (A ou START passe).
- **Plongeon de dernière chance** (version 2.72) : sur un service canon, le receveur peut plonger un peu plus loin que d'habitude (l'ordinateur le tente presque toujours) ; un retour réussi est salué (« PLONGEON ! SUR LE CANON »), et s'il gagne le point, le ralenti montre le gros plan du plongeon.
- **Bandeau du score façon télévision** (version 2.71) : après chaque point, et pendant que les joueurs sont assis au changement de côté, un bandeau s'affiche en bas de l'écran avec le score détaillé : une balle devant le serveur, les noms, les jeux de chaque set (le set en cours compris) et les points du jeu. Depuis la version 2.74, il reste jusqu'à ce que vous appuyiez sur un bouton (voir plus bas). Les coins du haut de l'écran ne montrent plus que le nom, les points, le serveur (*) et les sets gagnés (@).
- **Ralentis** (version 2.73) : un smash sauté gagnant est toujours rejoué. Une balle dehors de très peu (3 pixels ou moins) a droit à un contrôle rapide : zoom sur l'impact, « DEHORS ! », en deux ou trois secondes.
- **Bandeau du score** (version 2.74) : un peu moins d'une seconde après un point (après le ralenti s'il y en a un), il monte du bas de l'écran et reste jusqu'à ce que vous appuyiez sur un bouton ; l'ordinateur attend cet appui pour servir. L'appui ferme seulement le bandeau : appuyez à nouveau pour servir.
- **Ralentis** (version 2.74) : plus de bandes noires. Une balle qui finit le point juste dehors, ou bonne sur la ligne, a toujours droit à un zoom rapide sur son impact, en deux temps : x 2, puis x 4 sur la ligne (« DEHORS ! » ou « BONNE ! »). En « OUI, SIMPLE », le ralenti garde le zoom sur le rebond, sans les gros plans.
- **Public** (version 2.74) : standing ovation après un très long échange, un smash sauté gagnant et à la fin du match ; drapeaux aux couleurs des joueurs dans les tribunes pendant les changements de côté et la fin du match.
- **Changement de côté** (version 2.75) : les statistiques restent affichées ; appuyez sur un bouton pour passer à la suivante, puis pour reprendre le jeu.
- **Smash** (version 2.75) : une balle haute se smashe aussi après son rebond (un lob qui retombe) ; avant le rebond, smash au-dessus de la tête, smash sauté si elle est très haute, volée plus bas.
- **Lob** (version 2.74) : après son rebond, le lob retombe dans le court ; on peut le reprendre juste après le rebond, au sommet ou en redescendant, avant le second rebond.
- **Balle sur la ligne** (version 2.73) : comme au vrai tennis, une balle qui touche la ligne est bonne (le zoom montre sa trace sur la ligne).
- **Plans télé** (version 2.73) : la ramasseuse de balles au changement de côté (un sur deux, ralentis activés), la poignée de main au filet dans le portrait du vainqueur (si vous perdez contre l'ordinateur, vous la donnez le visage triste), le public debout après un long échange (12 frappes ou plus). A passe.
- **Survol du stade** (version 2.73 ; plan large depuis la 3.51) : avant chaque finale, la caméra balaie le stade entier vu d'en haut, sous un bandeau fixe avec le nom du tournoi ; A passe.
- Les **annonces** de l'arbitre s'affichent au centre du bandeau : faute, let, égalité, avantage, balle de set ou de match, jeu décisif, changement de côté, ace, coup gagnant… Sur un ace, la **vitesse du service** s'affiche sous « ACE ! », comme à la télévision (par exemple « 174 KM/H » ; depuis la version 2.70).
- Les **coups gagnants** sont nommés : SMASH SAUTÉ, SMASH, AMORTIE, LOB GAGNANT, VOLÉE GAGNANTE, PASSING (adversaire au filet) ou COUP GAGNANT, avec un bref « ting » ; sans autre son ajouté et toujours sans musique pendant le match.
- **Bruitages** : le geste de raquette fait un souffle, la frappe un « pok » avec du corps (plus grave quand elle est forte), une balle dehors ou un service faux déclenche le « bip » du juge électronique. Le public n'est plus coupé par un simple rebond.
- **Son** : les musiques jouent à 4 voix (mélodie, basse, harmonie et percussions). L'arbitre annonce de vive voix « **Out!** » sur une balle dehors, « **Fault!** » sur un service faux et « **Let!** » sur un let ; au court Margaux, la princesse arbitre a une petite voix aiguë. Chaque frappe fait un vrai bruit d'impact échantillonné (version 2.93) : un « tac » claquant pour la frappe à plat et le smash, un « ploc » plus rond pour le lifté, un « poc » mat pour l'amortie et le lob, plus fort quand le coup est puissant. Chaque rebond a son petit « poc » (version 2.86, glace et sable revus en 2.87) : sourd sur terre et gazon, plus clair sur dur, sec et claquant sur glace, grave et étouffé sur le sable ; une amortie rebondit doucement, une frappe forte claque. Un coup gagnant se termine par un bip grave.
- **L'ordinateur adapte sa tactique au score** : mené, il prend des risques (frappe plus fort, monte au filet) ; devant, il joue placé ; face à une balle de set ou de match, il ne fait presque plus de fautes ; sur une balle de break contre lui, il assure sa première balle de service.
- Les joueurs sont **animés** : ils arment leur coup pendant que la balle arrive (revers à deux mains, ou à une main pour le revers coupé), frappent bras tendus, accompagnent le geste (volée sèche, amortie retenue, lob vers le ciel), plongent sur les balles trop lointaines (voir **Le plongeon** ci-dessous) et glissent sur la terre battue et la glace. Avant de servir, le serveur fait rebondir la balle ; le receveur attend genoux fléchis. Après le point, le gagnant fête à sa façon (Margaux fait une pirouette) ; le perdant tape le sol de sa raquette après une faute, ou souffle mains sur les genoux après un long échange.
- **Le plongeon** : il se décide **au lâcher du bouton** (A ou B), sans rien faire de plus. Si vous êtes bien placé, la frappe est normale ; si la balle va passer **trop loin sur le côté** (jusqu'à environ 40 px au-delà de votre portée habituelle), votre joueur **plonge vers elle**, frappe **en vol** et renvoie un **lob de sauvetage**, plus lent et moins précis. Lâchez le bouton au bon moment : un plongeon trop tôt ou trop tard rate la balle, et une balle vraiment trop loin reste hors de portée. Le prix à payer : le joueur retombe, reste au sol, se relève **un genou à terre**, et ne peut pas bouger pendant environ une demi-seconde. L'ordinateur plonge aussi quand il n'arrivera pas à temps en courant (souvent en Expert, rarement en Facile), jamais sur une balle qui sort.
- Sur le court : chaque joueur a une **ombre** (en double, seulement pendant un saut, car la NES n'affiche que 8 sprites par ligne). La balle soulève un peu de **poussière** en rebondissant sur la terre battue et le sable, et fait une **éclaboussure** sous la pluie. Dans tous les lieux, l'**arbitre de chaise** est assis de profil sur sa petite chaise blanche, au bord du court, contre le poteau gauche du filet, tourné vers le court. Il suit la balle du regard, tend le bras sur une faute ou une balle dehors, agite le bras sur un let et lève le bras pour saluer à la fin du match. Il reste sur sa chaise pendant les ralentis. Au **court Margaux**, l'arbitre est une **princesse** : couronne, robe rose et baguette magique à étoile, qu'elle pointe sur les fautes et lève sur les lets. Le bruit du rebond change selon la surface : sourd sur la terre, sec sur le dur, feutré sur le sable…
- **Récapitulatif du score** :
  - après chaque jeu, le bandeau affiche pendant 2 secondes le score set par set, une ligne par équipe : « ALEX 6 3 » / « MAYA 4 1 » (sets terminés, puis jeux du set en cours) ;
  - à la fin de chaque set, un écran fait le point : tableau des sets, vainqueur du set, statistiques du match jusque-là, joueur au service pour la suite, sur une petite musique d'interlude. **N'importe quel bouton** (manette 1 ou 2) ferme l'écran aussitôt et reprend le match, sans fondu ; sinon, reprise automatique au bout de 10 secondes. La musique s'arrête dès la reprise ;
  - en fin de match, l'écran des résultats commence par le tableau complet des sets.
- **Victoire** : quand vous gagnez le match, pendant « JEU, SET ET MATCH ! », votre joueur (et votre partenaire en double) **sautille de joie**, raquette levée, sous une **pluie d'étoiles et de confettis**, sur une **fanfare de victoire** qui dure toute la fête. Trois **feux d'artifice** partent : la fusée siffle en montant, fait « pop » et éclate en étoiles. Pas de fête quand c'est le CPU qui vous bat (petite mélodie triste à la place).
- Le **public** suit la balle du regard : toute la tribune tourne la tête vers le haut ou vers le bas du court. Après les beaux points, il fait la **ola** : une vague de bras levés descend les tribunes. Il retient son souffle (« OOOH ») quand une balle sort de peu, soupire sur une double faute, applaudit en rythme avant une balle de match (annoncée par un bandeau au milieu de l'écran), et se tait au lancer du service. En salle, des gradins bordent le court ; au club, des bancs de spectateurs ponctuent les haies. Après un ace, un coup gagnant, une frappe parfaite gagnante ou un long échange, un **ralenti** rejoue le point (A pour le passer). Depuis la version 2.67, il met le point en valeur, comme à la télévision :
  - **gros plan de la frappe décisive** : l'image se fige, flash, puis le joueur qui a gagné le point apparaît en grand, à ses couleurs, en pleine frappe (coup droit, revers à deux mains, ou raquette au-dessus de la tête sur un service ou un smash, depuis la version 2.68) (la caméra arrive en travelling, la balle frappe le tamis et repart en traînée, le nom du coup s'inscrit lettre par lettre : ACE, COUP GAGNANT, SMASH, LOB GAGNANT…), puis en gros plan, bras levés, sous les confettis ;
  - **arrêt sur image zoomé au rebond** : de retour au ralenti, au moment où la balle touche le sol, un viseur se resserre sur le point d'impact, puis l'image est agrandie deux fois (court, lignes, joueurs proches), avec la trace de la balle au point jugé par l'arbitre : on voit si elle est sur la ligne, avec BONNE ! ou DEHORS !. Depuis la version 2.77, la trace est l'**empreinte exacte de la balle jugée** (son rayon compris, comme la règle) : bonne de justesse, elle mord sur la ligne ; dehors de justesse, un écart se voit. En perspective, l'image agrandie montre le court vu de dessus, où lignes et trace sont exactes ;
  - si la frappe décisive est plus ancienne que les trames rejouées (long lob, long échange conclu par une faute), le gros plan ouvre le ralenti. Au club nudiste, le ralenti reste simple.
- À la fin du match, avant les résultats, le **vainqueur** apparaît en grand, à ses couleurs : en pied, bras levés sous les confettis, avec son nom (« MAYA GAGNE ! » ; en double « VICTOIRE ! »), puis en gros plan (en double, son partenaire). A ou START passe.
- **En fin de match** :
  - le vainqueur célèbre et le perdant baisse la tête ;
  - l'écran de résultats donne les statistiques : points gagnés, aces, doubles fautes, coups gagnants, fautes, pourcentage de premières balles, plus long échange, services canon, coups parfaits et, depuis la version 2.70, le service le plus rapide de chacun (SERVICE MAX KM/H ; « KM/H : RECORD ! » en or quand vous battez votre record, version 2.71) ;
  - **A** relance une revanche, **B** revient au menu.

### Les moments du match (version 2.52)

- **Entrée des joueurs** : au début de chaque match, les joueurs sortent du tunnel (en bas à droite), longent le court jusqu'à leur place et saluent le public, raquette levée. Puis vient le **tirage au sort** : l'arbitre attribue pile ou face à chaque joueur (par exemple « ALEX : FACE », « MAYA : PILE »), lance la pièce et annonce le résultat (« FACE ! ALEX SERT ») : le gagnant sert le premier jeu. En marchant, un joueur qui s'éloigne vers le fond est vu de dos.
- **Changement de côté** : dès la fin de l'échange, les chaises apparaissent près de l'arbitre ; les joueurs s'y rendent (depuis la version 2.97, un appui pendant ce trajet ne saute plus la pause) et s'assoient, de profil, tournés vers le court, serviette autour du cou, et boivent à la gourde pendant que le score s'affiche ; puis ils rejoignent l'autre côté du court en passant à côté du poteau du filet. À la fin d'un set (version 2.76), les joueurs vont aussi s'asseoir, un bandeau au milieu de l'écran annonce le set (« 1ER SET / POUR ALEX 6-4 ») ; avec un joueur humain, il reste affiché jusqu'à un appui sur **A**, **B** ou **START** (version 2.77), puis l'écran de fin de set arrive en fondu, sur une musique d'ambiance douce ; à sa fermeture, les joueurs repartent des chaises vers le court.
- **Balle de match** : le vainqueur fête d'abord le point comme d'habitude, puis tombe à genoux, poings levés, et s'allonge sur le dos, raquette lâchée près de lui. Ensuite, tous vont au filet se serrer la main, puis se tournent vers l'arbitre pour le saluer.
- **A** ou **START** passe chacune de ces séquences.

### L'affiche du match (version 2.57)

**Fiche des joueurs** (version 2.72) : en simple, sous chaque buste, les lignes manette, niveau et style alternent avec la fiche du joueur : taille, main forte, classement (ou celui de votre carrière) ; en bas, les conditions du match alternent avec votre face-à-face contre cet adversaire (victoires et défaites, gardées au palmarès, quand la manette 1 joue contre l'ordinateur).

Avant chaque match, une affiche **VS** (depuis la version 2.63, les deux bustes glissent depuis les bords de l'écran, en lignes entrelacées, se rejoignent sur un éclair blanc, puis « CONTRE » s'inscrit sur un flash) : les deux joueurs en buste, bras croisés, face à face (dessinés en grand, à leurs couleurs), « CONTRE » au centre, sur un fond de la couleur de la surface (les femmes avec une ombre douce sous la poitrine, Margaux en fillette) ; sous chaque buste, le nom, la manette ou le niveau et le style ; en bas, la surface, le lieu, les conditions et le format. Au club nudiste, la présentation reste celle d'origine.

### La bande-annonce (version 2.56)

Au lancement d'un **Grand Ratinot** ou d'un **MartinWorld Rat Tour**, une bande-annonce d'environ 7 secondes, sur un riff de rock, avec vos joueurs dessinés en grand et en détail (polo et short pour les hommes, robe de tennis pour les femmes) : la frappe en gros plan (flash à l'impact), la glissade sur terre battue dans une gerbe de poussière, en pied puis zoomée, les bras levés au ciel sous les confettis, puis zoom sur le buste, la raquette fracassée au sol, puis zoom brutal sur le visage qui crie ; la caméra passe d'un plan à l'autre en travellings éclair. Puis le nom de la compétition qui apparaît lettre par lettre, entre deux filets dorés, avant son sous-titre ; le titre reste affiché encore une seconde. **A** ou **START** la passe. Vient ensuite l'écran de la compétition.

### Les cérémonies (version 2.52)

- **Compétition classique gagnée** (tournoi, poules, championnat, saison, personnalisé) : remise des médailles. Les trois premiers apparaissent un à un sur le podium, les médailles de bronze, d'argent et d'or descendent sur leur ruban, l'hymne retentit sous les flashs des photographes, puis le vainqueur brandit la coupe.
- **Grand Ratinot ou MartinWorld Rat Tour gagné** : remise du trophée sur un tapis rouge, entre deux rangées de ramasseurs de balles. Le finaliste reçoit sa plaque, puis le vainqueur reçoit la coupe, l'embrasse et la soulève sous les confettis. **A** passe au **tour d'honneur** (le champion fait le tour du stade, la coupe à la main, suivi par la ola), puis à la **parade** en bus dans Londres et à la **une du journal**, puis au générique de fin.

## 6. Surfaces, lieux et conditions

| Surface | Comportement |
|---|---|
| Terre battue (brique) | Rebond haut, balle ralentie : échanges longs. Les joueurs glissent à l'arrêt et quand ils font demi-tour (environ 6 px), dans un nuage de poussière : on glisse jusqu'à la balle, mais il faut anticiper ses arrêts |
| Gazon | Rebond bas, balle qui fuse : avantage au service-volée |
| Dur | Compromis équilibré |
| Moquette | Rapide et assez bas |
| Plage (fantaisie) | Sable : balle très lente, rebond très haut. Départ un peu lourd (on s'enfonce), arrêt net, gerbe de sable |
| Glace (fantaisie) | Balle qui file au ras du sol. Les joueurs démarrent doucement et glissent sur leur lancée quand ils s'arrêtent ou font demi-tour (environ 5 px) : anticipez ! Éclats de glace et rayure au départ de la glissade |

L'effet modifie aussi le rebond : le lifté rebondit plus haut, le coupé reste bas.

La balle grossit quand elle monte et rapetisse près du sol ; son ombre indique toujours où elle se trouve sur le court, et rétrécit quand la balle est haute (lob, chandelle). La balle s'aplatit en rebondissant. Regardez sa **couture blanche** : elle tourne dans le sens du déplacement sur un lifté, en sens inverse sur un coupé (et vite sur une amortie), et reste immobile sur une balle à plat. Dans le camp d'en face, une balle basse près du filet se voit à travers les mailles. La balle est jaune comme une vraie balle de tennis ; sur le sable de la plage, elle est vert-jaune pour rester visible.

Les joueurs courent de profil quand ils se déplacent sur le côté, et l'on entend discrètement leurs pas.

Conditions :
- **Nuit** : décor assombri.
- **Pluie** : gouttes à l'écran, rebonds plus bas et balle qui glisse.
- **Crépuscule** (version 2.71) : le soleil se couche pendant le match. Au fil des jeux, la lumière passe du plein jour à une lumière chaude de fin d'après-midi, puis rose-violette au coucher du soleil, plus sombre ; enfin les projecteurs s'allument (la lumière d'un match de nuit). Toute l'image change de teinte, joueurs compris, comme sous un vrai éclairage. Depuis la version 2.76, à chaque changement de lumière, au changement de côté suivant, un plan plein écran montre le soleil couchant façon jeux de course des années 80 (soleil rayé, ciel en dégradé) : SOLEIL COUCHANT, SOLEIL ROUGE, LA NUIT TOMBE ; le premier plan dépend de la surface et du lieu Martinot (tour Eiffel, Big Ben, gratte-ciel, montagnes enneigées, ou la mer et le Pain de Sucre de Rio). A, B ou START le passe.

## 7. Modes

- **Match** : simple ou double, contre l'ordinateur ou à deux.
  - **En équipe** : toujours en double (la ligne JEU n'est pas proposée), contre deux joueurs CPU. PARTENAIRE choisit le personnage de votre coéquipier, et JOUE PAR décide qui le contrôle : l'ordinateur ou la manette 2.
  - **2 joueurs adversaires** : en double, chacun a un partenaire CPU.
- **Démo** : l'ordinateur joue seul.
- **Saison mondiale** (version 3.94, à la place du mode Carrière ; le type de compétition SAISON a disparu) : MODE SAISON MONDIALE suit un calendrier de 8 étapes, toujours en simple, à un joueur : JANV : CHELEM (dur), FÉVR : OPEN (gazon), MARS : MASTERS en poules (dur), AVRIL : OPEN (terre battue), MAI : CHELEM (terre battue), JUIN : CHELEM (gazon), AOÛT : MASTERS en championnat (dur), SEPT : CHELEM (dur). La ligne COMPETITION montre l'étape en cours ; compétition et surface sont imposées. Chaque étape rapporte des points selon votre rang final, le niveau et la catégorie (OPEN x 1, MASTERS x 2, CHELEM x 4 ; 1 600 points pour un Chelem gagné en Normal). Les 16 personnages ont eux aussi leurs points, qui bougent d'une étape à l'autre : vous êtes classé parmi eux (au-delà, d'après vos points, 19e et plus). À la fin d'une étape : « MONDIAL : +1600 PTS, 28E » et votre rival, le joueur juste devant vous (« RIVAL : LOLA (17E) ») ; après la 8e étape, le bilan (« SAISON 1 FINIE : 8E MONDIAL »), puis une nouvelle saison commence avec vos points divisés par deux. Sur l'affiche du match, chaque adversaire montre son rang mondial du moment. Comme avant, tous les 400 points une qualité progresse (service, vitesse, précision ; 5 crans chacune, seulement dans les matchs de la saison). Le palmarès montre le rang mondial, le meilleur rang, la saison, l'étape et les titres.

### Compétitions

**Ton joueur (version 2.75, simplifié en 3.90)** : au lancement d'une compétition, l'écran « TON JOUEUR » choisit son joueur : sur la ligne JOUEUR, GAUCHE/DROITE fait défiler les personnages, puis les joueurs créés à l'atelier (marqués « (*) » ; voir 7 ter). START valide (ou A sur VALIDER), B revient aux réglages. Le joueur 2 à la manette 2 a sa page (partenaire en double, rival en simple). Cet écran vient en premier : après START dans les réglages, on choisit son joueur (puis le joueur 2), puis viennent les pages illustrées (choix du tournoi, court) ; l'affiche VS, avant chaque match, le montre face à son adversaire. B sur la première page illustrée revient à TON JOUEUR. Le choix est gardé par la cartouche et revient à la compétition suivante. En match, contour, raquette, short et cheveux des joueurs sont noirs (limite de la console : 3 couleurs par sprite) ; la couleur de cheveux choisie se voit dans les images HD, sur l'affiche et les portraits.


| Compétition | Déroulement |
|---|---|
| Tournoi | 8 joueurs, élimination directe : quart, demi, finale |
| Poules | 2 poules de 4 (3 journées). Les 2 premiers de chaque poule vont en demi-finales croisées, puis en finale |
| Championnat | 6 joueurs, toutes rondes (5 journées). Classement aux victoires, départage par confrontation directe |
| Saison | 4 tournois de 8 joueurs sur terre, gazon, dur puis moquette. Points : 45 (quart), 90 (demi), 150 (finale), 250 (victoire). Classement général à la fin |
| Personnalisé | 4 ou 8 joueurs ; adversaires de niveau fixe ou progressif ; même surface ou surface différente à chaque tour |
| **Le Grand Ratinot** | 4 tournois de 16 joueurs (8 équipes en double), comme les tournois du Grand Chelem, toujours **au stade, de jour**, dans l'ordre : **Open d'Augustralie** (dur), **Debogarros** (terre battue), **Martinbledon** (gazon), **US Opaul** (dur). Huitièmes, quarts, demis, finale ; une défaite ne termine que le tournoi en cours. **Format imposé**, comme les vrais tournois du Grand Chelem : matchs en 3 sets, **finales en 5 sets** (la ligne FORMAT n'apparaît pas au menu). Points : 180 (huitième), 360 (quart), 720 (demi), 1 200 (finale), 2 000 (vainqueur). Classement général à la fin. Au premier match de chaque tournoi, juste avant le début du match (après sa présentation), l'image du tournoi s'affiche avec sa fanfare : l'Opéra de Sydney, la tour Eiffel, Big Ben ou la statue de la Liberté (raquette au poing). Gagner les 4 tournois, c'est le **Grand Chelem** : il est annoncé sur le podium, et le générique de fin suit |
| **Le MartinWorld Rat Tour** (MARTINWORLD RAT TOUR dans le menu) | Un autre Grand Chelem, sur **toutes les surfaces** du jeu : 8 tournois de 8 joueurs (8 équipes en double), **au stade, de jour**, dans l'ordre : **Open d'Augustralie** (dur), **Margaux-les-Neiges**, **Debogarros** (terre battue), **Martinbledon** (gazon), **Rio de Bruneiro** (plage), **US Opaul** (dur), **Deborcy Masters** (moquette), puis, en décembre, le **London Rat Open** (dur), sous Londres, **au Ratodrome** (version 3.87). Quarts, demis, finale : 3 matchs par tournoi ; une défaite ne termine que le tournoi en cours. Matchs en 3 sets, **finales en 5 sets** (format imposé). Points : 360 (quart), 720 (demi), 1 200 (finale), 2 000 (vainqueur). Au premier match de chaque tournoi, juste avant le début du match, l'image du tournoi et sa fanfare : les 4 images du Grand Ratinot, plus les Alpes sous la neige, la baie de Rio avec le Pain de Sucre, et le palais de Bercy la nuit, et la sortie d'un égout de Londres, avec le Tower Bridge sous la lune et les rats sur les quais (sur un tango, pour le London Rat Open). Gagner les 8 tournois, c'est le **Grand Chelem** |

Dans le menu, quand le curseur est sur la ligne COMPETITION, le **fonctionnement de la compétition choisie** est expliqué en quatre lignes, en bas de l'écran.

Toutes les compétitions se jouent **en simple ou en double** (ligne JEU) :
- en double, vous choisissez votre partenaire (sur la page des joueurs), puis qui le joue (ligne JOUEUR 2) : l'ordinateur ou la **manette 2**. À deux joueurs humains, vous formez une seule équipe contre les équipes CPU ;
- **en simple, jusqu'à 4 joueurs humains (version 2.76 à deux, 2.77 jusqu'à 4)** : la ligne JOUEURS (1 à 4) inscrit vos amis. Chacun conçoit son joueur sur sa page TON JOUEUR (personnage, profil). Ils sont répartis dans le tableau (l'autre moitié, puis les autres quarts ; en poules, deux par poule). Chacun joue ses matchs **à tour de rôle**, le moins avancé d'abord : l'écran d'étape indique, sous le titre, « A TOI, JOUEUR 3 (MANETTE 1) » ; les joueurs 1 et 3 jouent avec la manette 1, les joueurs 2 et 4 avec la manette 2 (on se passe la manette). Quand deux joueurs humains se rencontrent, le match se joue à deux manettes et compte pour les deux. Un joueur éliminé laisse les autres continuer ; à la fin, le mieux classé monte sur le podium. Le code de reprise ne garde que le joueur 1 ;
- les autres équipes sont tirées au sort parmi les 16 personnages d'origine, qui sont tous différents (Margaux, MAX, LOLA, PAPI et TITOU sont réservés aux joueurs).

Au début de chaque match, les joueurs entrent et se présentent devant l'arbitre, de part et d'autre du filet, pour le **tirage au sort** (version 2.76). Comme au vrai tennis, le gagnant choisit sur un bandeau, avec sa manette : **A** servir, ou **B** le côté. Celui qui choisit le côté désigne **A** EN HAUT ou **B** EN BAS : le perdant, si le gagnant a choisi de servir ; le gagnant lui-même sinon, et le perdant choisit alors **A** servir ou **B** recevoir. Chacun choisit avec sa manette ; l'ordinateur choisit seul (il sert, ou garde son côté). Quand chacun est à sa place, un récapitulatif (qui sert, de quel côté, qui reçoit) attend **A** pour lancer le premier service. A ou START passe la cérémonie (le gagnant sert).

Quand vous gagnez une compétition, vous montez sur le **podium**, au centre de l'écran et sur le court de la compétition. (Version 3.50) La remise des prix commence **sur le court du match**, en plan large : le même lieu, la même surface, la même vue (à plat ou en perspective), les tribunes, le filet et la chaise d'arbitre ; un podium rouge est posé sur le court, et les trois premiers (quatre en double) entrent en courant l'un après l'autre et sautent sur leur marche (version 3.52), à leur taille de match, sous les clameurs du public. A passe directement à la suite. Puis la caméra se rapproche : le gros plan garde le décor du court autour du podium : les tribunes pleines en haut de l'écran (le public se lève et applaudit quand la coupe est brandie), les textes dans un bandeau comme pendant le match, le filet tendu entre ses poteaux derrière le podium (sans lignes derrière lui ; depuis la 3.52, une bâche à panneaux ROYAL MARTINOT au fond), la chaise d'arbitre, les couloirs, et un tapis rouge au pied des marches. Vous êtes sur la plus haute marche, le finaliste (ou le 2e du classement) à gauche, le 3e à droite, tous **en grand**. La coupe géante est brandie au-dessus de votre tête sous une pluie de confettis, sur la fanfare de victoire, pendant que **5 feux d'artifice** éclatent. Les noms sont écrits sous les marches. En double, vous montez à deux sur la plus haute marche ; pour les autres équipes, seul le capitaine monte, et le nom de l'équipe est écrit dessous. Ensuite, place au calme : l'écran reste affiché jusqu'à A. Puis (version 2.76) une image en haute définition : **le champion brandit la coupe** au-dessus de sa tête, sous les flashs des photographes et les confettis.

L'écran d'étape montre, sur une première page, le prochain adversaire (niveau, surface, lieu) et le **code de reprise** ; **DROITE** affiche le tableau ou le classement (en saison, au Grand Ratinot et au MartinWorld Rat Tour, une troisième page montre l'arborescence du tournoi en cours, version 2.77i ; l'écran s'ouvre dessus au premier tour de chaque tournoi), **GAUCHE** revient (version 2.76). À l'ouverture du tournoi (version 2.77), il s'ouvre directement sur le tableau ; **GAUCHE** montre le premier match. Dans un tournoi à élimination, le **tableau** relie les joueurs par des traits dorés jusqu'au vainqueur de chaque tour déjà joué ; votre joueur est en or. Les matchs entre joueurs CPU sont simulés selon leur niveau.

### Entraînement

| Exercice | Contenu |
|---|---|
| Frappes / cibles | 20 balles ; 1 point par balle dans le court, 2 dans la zone de l'étoile |
| Déplacements | Balles alternées dans les deux coins |
| Régularité | Série sans faute la plus longue (jusqu'à 50) |
| Précision | Seule la zone désignée (fond ou court, gauche ou droite) rapporte des points |
| Volée | Vous êtes au filet ; balles tendues à volleyer |
| Service | 20 services ; bonus si le service tombe à l'extérieur ou au T |
| Joueur fixe | Échanges contre un adversaire immobile qui renvoie les balles au centre |
| Personnalisé | Côté (coup droit, revers, alterné, aléatoire), vitesse, effet (lifté, coupé, lob) et nombre de balles (10, 20, 30) |
| Tutoriel | Leçon guidée : frapper, amortie, lob, viser, servir |
| Placement (version 3.47) | 20 balles variées (côté, longueur, vitesse, lifté ou coupé) ; 1 point par balle renvoyée dans le court **bien placé** : balle à côté du corps (ni collée, ni en extension), sans courir ni plonger. Les résultats donnent la part des balles bien placées |

Votre meilleur score de chaque exercice est conservé dans le palmarès (depuis la version 3.47, la ligne du tutoriel y est remplacée par celle du placement).

À l'entraînement, chaque coup donne un **retour sur le timing**, pour apprendre le service canon et la frappe parfaite :
- au service frappé avec A : « SERVICE CANON », ou « TROP TÔT DE 3 IMAGES », « TROP TARD DE 1 IMAGE »… ;
- sur les coups lifté, à plat et coupé : « COUP PARFAIT ! », « TROP TÔT DE 2 IMAGES » (bouton relâché trop tôt), « DECLENCHEZ LE COUP AVANT » (bouton gardé jusqu'à l'impact), ou, si le placement vous a coûté de la précision (3.45 : sur tous les coups, volées et smashs compris), « BALLE TROP PRÈS / LOIN DU CORPS » ou « EN COURSE / ARMEZ PLUS TÔT ». Le message de placement passe avant celui du timing.

## 7 ter. Créer un joueur (version 3.90)

À l'écran titre, **CRÉER UN JOUEUR** ouvre l'atelier. Jusqu'à 8 joueurs créés sont gardés par la cartouche.

| Ligne | Rôle |
|---|---|
| JOUEUR | GAUCHE/DROITE : les joueurs créés (« 1/3 »…), puis NOUVEAU s'il reste de la place |
| NOM | A, puis HAUT/BAS pour chaque lettre, GAUCHE/DROITE pour passer à la suivante, A pour finir : 6 lettres |
| GENRE | HOMME ou FEMME |
| PEAU, CHEVEUX, TENUE | Les couleurs |
| ACCESSOIRE | Joueur : BANDEAU, CASQUETTE ou LUNETTES ; joueuse : AUCUN, CASQUETTE, LUNETTES ou BANDEAU |
| JEU | Le style de jeu, celui d'un des personnages (« COMME LEON ») |

Le **JEU** ne change rien quand un humain tient la manette : tous les joueurs humains courent et frappent de la même façon. Il compte quand **l'ordinateur** joue ce joueur (adversaire, partenaire de double, démonstration) : il reprend alors la manière de jouer du personnage choisi (puissance, marge sur les lignes, montées au filet, lobs, amorties, slices) et son coup signature. Il donne aussi le style affiché sur les fiches.

L'aperçu, à droite, montre le joueur tel qu'il sera en match. Toute modification est rangée aussitôt ; depuis NOUVEAU, elle crée le joueur. **SELECT** supprime le joueur affiché. **B** revient au titre (un nom laissé vide prend celui du personnage de jeu).

Les joueurs créés apparaissent ensuite **parmi les joueurs** : sur la page des joueurs (exhibition, 2 joueurs, entraînement), GAUCHE/DROITE les propose après les personnages ; en compétition, sur la page TON JOUEUR. Leur nom de 6 lettres s'affiche en entier partout : score en match, bandeau du score, tableaux, classements, résultats, palmarès. L'accessoire se voit dans toutes les situations : en match de face, de dos et de profil, en courant, en plongeant, assis aux chaises, allongé de joie à la fin du match, sur les pages de choix et aux cérémonies, et (version 3.93) dans les images en grand : affiche du match, podium, photo du journal. Sur l'affiche, des cheveux blonds, gris ou blancs gardent leur couleur.

## 7 bis. Générique de fin

Quand vous gagnez une **saison**, et seulement elle, l'écran du podium est suivi, sur A, d'un **générique de fin**. Il défile de bas en haut comme au cinéma, sur le Canon en ré de Pachelbel (depuis la 3.66 : la basse seule, puis deux violons en canon, avec un crescendo jusqu'au sommet du morceau). On y trouve :
- le champion de la saison, c'est-à-dire vous (votre équipe en double) ;
- l'équipe de production : Bruno Martinot, Augustin Martinot (« CHIEF EXECUTIVE SON »), Margaux en invitée d'honneur ;
- des postes très sérieux : le stagiaire (« toujours désolé pour le N »), le responsable de la physique de la balle, le service traiteur (le frigo familial) ;
- les mentions légales ;
- « THE END »… puis l'annonce d'une suite très improbable.

**A ou START maintenu** accélère le défilement. À la fin, un applaudissement timide, puis **A** ramène à l'écran titre.

## 8. Codes de reprise

Dans une compétition, l'écran d'étape affiche un **code de 13 signes** (lettres et chiffres). Il contient la compétition, l'étape, vos résultats, votre personnage (et, en double, votre partenaire et qui le joue), les réglages et le nombre de trophées.

Pour reprendre plus tard :
1. À l'écran titre, appuyez sur **SELECT**.
2. HAUT/BAS change le signe, GAUCHE/DROITE change de position.
3. **START** valide.

Une somme de contrôle de 12 bits détecte les erreurs de recopie.

## 8 ter. Reprendre un match interrompu

Depuis la version 2.72, sur une cartouche à pile, un match hors compétition est sauvegardé à la fin de chaque point. Si la console est éteinte en plein match, l'écran titre propose au rallumage **B : REPRENDRE LE MATCH** : l'affiche du match revient, puis A le reprend au même score, avec ses statistiques, au service (« REPRISE DU MATCH »). La sauvegarde est effacée quand le match se termine, quand on l'abandonne, ou quand un autre match commence. Les matchs de compétition ont déjà leur code de reprise.

## 8 quater. Scénarios

À l'écran titre, **SCÉNARIOS** ouvre la liste de 16 situations de match imposées : l'adversaire, le lieu, la surface, le temps, le format et **le score de départ** (sets et jeux déjà joués, points en cours, qui sert). Le bas de l'écran les détaille pour le scénario choisi.

| N° | Scénario | Adversaire, lieu, surface, format | Départ (vous - lui) |
|---|---|---|---|
| 1 | BALLE DE BREAK | Léon, club, dur, 1 set | jeux 4-4, 30-40, il sert |
| 2 | SAUVER LE SET | Tom, stade, gazon, 1 set | jeux 4-5, 15-40 |
| 3 | LA REMONTADA | Ivan, stade, terre battue, 3 sets | sets 0-1, jeux 0-3 |
| 4 | SOUS LA PLUIE | Nina, club, terre battue, pluie, 1 set | jeux 2-4, il sert |
| 5 | NOCTURNE | Hugo, stade, dur, nuit, 1 set | jeux 5-5, 0-30 |
| 6 | POUR LE TITRE | Emma, stade, gazon, 3 sets | sets 1-1, jeux 5-4 |
| 7 | SABLE CHAUD | Omar, parc, plage, 1 set | jeux 3-5, il sert |
| 8 | SUR LA GLACE | Lina, salle, glace, 1 set | jeux 4-5, 30-30, il sert |
| 9 | BALLE DE MATCH | Luca, château, terre battue, nuit, 3 sets | sets 0-1, jeux 4-5, 30-40 |
| 10 | COURT MARGAUX | Margaux, court Margaux, dur, 1 set | jeux 0-3 |
| 11 | FEUILLES D'OR | Zoé, parc, terre battue, crépuscule, 1 set | jeux 2-5 |
| 12 | MATCH EXPRESS | Sara, salle, moquette, 2 sets de 4 jeux | sets 0-1, jeux 1-3, il sert |
| 13 | TOUT À REFAIRE | Jade, stade, dur, 5 sets | sets 0-2, jeux 2-3 |
| 14 | CHEZ LES RATS | Noah, Ratodrome, dur, 1 set | jeux 3-5, 15-30 |
| 15 | PAPI RÉSISTE | Papi, club, gazon, 2 sets de 4 jeux | sets 1-1, jeux 1-3, il sert |
| 16 | GRANDE FINALE | Maya, stade, dur, nuit, 5 sets | sets 2-2, jeux 4-5, 30-30 |

(Si vous jouez le personnage de l'adversaire prévu, c'est le suivant qui le remplace.)

- **HAUT/BAS** choisit le scénario, **GAUCHE/DROITE** le niveau de l'adversaire (FACILE, NORMAL, EXPERT, CHAMPION), **A** ou **START** présente le match puis le lance, **B** revient au titre. Vous jouez le personnage et les réglages de la manette 1 (page JOUEURS).
- Gagner le match rapporte des **étoiles** : une en FACILE ou NORMAL, deux en EXPERT, trois en CHAMPION (on garde la meilleure), affichées devant le nom (`**-`). Un scénario s'ouvre quand le précédent est gagné ; les autres restent fermés (`--- ?`).
- À la fin du match, **A** enchaîne (le scénario suivant après une victoire, le même après une défaite) et **B** revient à la liste.
- Les étoiles sont gardées dans la cartouche (contrôlées : une sauvegarde abîmée les remet à zéro).

## 9. Palmarès

Le palmarès comporte plusieurs pages (GAUCHE/DROITE) :
- **Statistiques** : matchs joués, gagnés et perdus en simple et en double ; points, aces, doubles fautes, coups gagnants, fautes, pourcentage de premières balles ; titres et compétitions disputées ; records (plus long échange, aces en un match, et depuis la version 2.71 le service le plus rapide, avec le nom du joueur : « RECORD SERVICE 212 KM/H ALEX ») ; services canon et coups parfaits, en nombre et en pourcentage.
- **Résultats** : meilleur résultat par type de compétition et historique des 8 dernières ; une médaille d'or, d'argent ou de bronze marque chaque podium.
- **Records d'entraînement** : meilleur score par exercice ; depuis la version 2.72, la carrière (classement, meilleur classement, points, compétitions, titres, qualités).
- **Défis** et **Vitrine des trophées** (une ou deux pages).
- **Derniers matchs** (version 3.86) : les 5 derniers matchs comptés, du plus récent au plus ancien : VICTOIRE ou DÉFAITE CONTRE l'adversaire, le score des sets (pour un match en 4 ou 5 sets : « 3 SETS À 1 ») et le lieu.
- **Adversaires 1/2 et 2/2** (version 3.86) : la fiche de chaque personnage : son style de jeu, son rang mondial (au niveau CHAMPION) et votre bilan victoires-défaites contre lui (V-D, en simple contre la console ; « - » si vous ne l'avez jamais affronté).

Seuls les matchs où la manette 1 joue sont comptés ; en double, ce sont les statistiques de son équipe (donc aussi celles de la manette 2 si elle joue le partenaire). Pour tout effacer, appuyez deux fois sur **SELECT**.

Il garde aussi, depuis la version 2.72, vos face-à-face contre chaque adversaire (affichés sur la fiche avant le match). Le palmarès est conservé tant que la console reste allumée. Sur une cartouche équipée d'une pile, il est conservé même éteinte.

## 9 ter. Le court Margaux

Un court rose bonbon, dédié à Margaux, disponible dès le départ (ligne LIEU : COURT MARGAUX). ![Court Margaux](img/court_margaux.png)
- Le court est toujours rose ; la ligne SURFACE choisit seulement le comportement de la balle (rebond de la terre, du gazon…).
- Pas de tribunes : des cœurs, des fleurs et des étoiles sur fond rose pâle, qui scintillent après les beaux points.
- Un panneau « COURT MARGAUX » au-dessus du terrain et un mot d'accueil sur l'écran de présentation.

## 9 bis. Bonus : le club nudiste

Gagnez une compétition (tournoi, poules, championnat, saison ou personnalisé, en simple ou en double) pour débloquer un nouveau lieu : le **club nudiste « Les Bronzés »**.
- Les joueurs y jouent au naturel. Les silhouettes sont couleur peau, sans aucun détail ; une serviette en écharpe aux couleurs de l'équipe permet de distinguer les camps.
- Pas de gradins : quelques spectateurs, eux aussi au naturel et sans aucun détail, se tiennent debout dans l'herbe, en pied, avec cheveux, chapeau de soleil ou serviette. Ils lèvent les bras pour applaudir.
- L'arbitre adapte ses annonces au lieu : « FAUTE — PAS DE POCHE ! », « ÉGALITÉ — NU À NU », « COUP GAGNANT — BRONZAGE TOTAL », « CHANGEMENT DE CÔTÉ — ET DE CRÈME ! »… En pause, il rappelle la crème solaire.

Le déblocage est gardé dans le palmarès (définitivement si la cartouche a une pile). Un code de reprise contenant au moins un trophée débloque aussi le club sur une autre console.

## 10. Conseils

- Placez-vous **à côté** de la trajectoire, pas dessus : la balle doit passer à portée de raquette.
- Armez tôt sur les balles lentes ; sur les balles rapides, une frappe courte suffit.
- Viser les lignes avec beaucoup de puissance augmente le risque de faute.
- Contre un volleyeur (Nina, Lina) : le **lob**, bien long. L'ordinateur Expert recule parfois sur le lob pour le smasher ou le rattraper après le rebond ; Facile et Normal restent au filet. Contre un défenseur au fond (Omar, Maya) : l'**amortie**.
- L'ordinateur s'adapte : s'il voit que vous visez toujours le même côté, il s'y place à l'avance. Si vous montez souvent au filet, il lobe davantage. S'il vous voit rater plus souvent d'un côté (coup droit ou revers), il joue sur ce point faible. **Il lit votre service** (NORMAL et plus, en simple) : dans chaque carré, il retient si vous servez plutôt à gauche ou à droite (la croix tenue à la frappe) et se place en retour de ce côté, un peu plus à chaque service répété (jusqu'à 7 pixels en NORMAL, 14 en EXPERT et CHAMPION) ; un service dans le corps (croix au neutre) brouille la piste. Variez votre jeu.

**Version 2.98** : en salle, la vue en perspective reprend le décor de la vue à plat (gradins au bord, mur gris, panneaux verts) ; le filet en perspective ne garde plus de maille abîmée après avoir tremblé ; les noms s'affichent sur 5 lettres (TITOU, MARGA ; en double « AL/MA » en entier) ; au tout premier service du match, après le tirage au sort, pas de bandeau du score (0-0) ; le bandeau « BALLE DE MATCH » s'efface seul après 1 seconde (ou à un appui).

**Version 2.99** : relecture de tous les textes affichés avec des noms de 5 lettres : en pause, JOUER remplace CONTINUER (une case libre entre le menu et les noms) ; le tirage au sort annonce le nom entier (« TITOU : PILE », « TITOU GAGNE ») ; en SAISON, la surface du tournoi s'affiche (« TOURNOI 1/4 : TERRE BATTUE ») ; palmarès : colonnes décalées après GRAND RATINOT, le record de service donne son auteur sur la ligne suivante (« PAR TITOU »).

**Version 3.00** : l'ordinateur varie davantage son service : en première balle, à plat ou coupé (selon son style : les joueurs puissants servent à plat, les défensifs coupent plus souvent), sur l'extérieur, le corps ou le T, parfois long ou court ; en seconde balle, coupé (parfois à plat au niveau Expert), au centre ou dans un coin, parfois court. Le joueur choisit la profondeur avec HAUT (long) ou BAS (court) à l'impact.

**Version 3.01** : trois profondeurs de service bien distinctes : milieu du carré sans direction, sur la ligne avec HAUT, près du filet avec BAS (en 3.00, sans direction et HAUT tombaient presque au même endroit). L'ordinateur sert long une fois sur deux en première balle (une sur quatre en Facile) ; ses secondes balles tombent au milieu ou court.

**Version 3.02** : à l'entraînement, les exercices sans adversaire (cibles, déplacements, régularité, précision, volée, service, personnalisé, tutoriel) ne montrent plus d'adversaire : la page TON JOUEUR n'affiche que votre joueur, et l'aperçu du court n'a plus de joueur en face. Pour l'exercice contre le joueur fixe, une page TON ADVERSAIRE permet de le choisir.

**Version 3.02 (coups)** : coupé armé plus long et plus vif ; volée armée plus vive (jusqu'à 54, 56 pour la volée à plat) et, avec une direction, courte et en angle ; l'ordinateur varie davantage : parfois au centre, amortie de volée contre un joueur au fond, volée croisée ou à plat, smash coupé ou amorti, smash en angle, à plat sur balle courte ; le mode d'emploi explique enfin ce que font GAUCHE/DROITE (croisé ou le long de la ligne selon votre place) et le coup sans direction (vers le centre).

**Version 3.03** : plus de frappe « dans le vide » : quand la balle passe un peu loin (au-delà d'une raquette), le joueur fait automatiquement un petit pas vers elle avant de frapper ; la zone de frappe passe de 24 à 22 px de chaque côté. Les plongeons partent un peu plus tôt (dès que la balle passera à plus de 22 px), sans autre changement.

**Version 3.04** : en salle, la vue en perspective montre une tribune pleine de public jusqu'à la rambarde, comme au stade (plus petits vers le fond), traversée de bandeaux lumineux verts sur cadre gris ; à plat, la salle garde ses gradins, son mur gris et ses panneaux.

**Version 3.05** : option MARQUE (page OPTIONS) : la marque d'une balle tombée près d'une ligne, à la fin du point, reste au sol jusqu'au service suivant.

**Version 3.06** : la marque au sol est plus petite et disparaît en même temps que le bandeau du score.

**Version 3.07** : un lancer de service non frappé ne fait plus revenir le bandeau du score déjà fermé ; la marque au sol apparaît aussi pour les coups gagnants tombés jusqu'à 10 px d'une ligne (4 avant).

**Version 3.08** : en perspective au parc, la végétation en bas à gauche ne s'abîme plus pendant l'ovation du public ; le terrain du mode d'emploi a sa ligne médiane correcte ; la marque au sol suit exactement le jugement de l'arbitre (balle dehors : un écart se voit avec la ligne ; balle bonne qui touche la ligne : la marque mord dessus) ; quand le bandeau du score monte, le joueur du bas reste entier jusqu'à ce que le bandeau le recouvre ; la goutte de sueur disparaît pendant le changement de côté.

**Version 3.09** : pendant l'ovation, les drapeaux des supporters sont dans le public et ne débordent plus sur le bord gauche de l'écran.

**Version 3.10** : affichage plus fluide, surtout sur terre battue en perspective (un tiers d'images sautées en moins) ; le jeu se comporte exactement comme avant.

**Version 3.11** : revue complète du jeu. En double, l'écran des résultats nomme les équipes ; un joueur qui n'a pas encore servi a « - » en premières balles (et non 0 %) ; « JEU, SET ET MATCH » reste lisible quand un joueur passe devant ; l'affiche indique « RAPIDE 4 JEUX » en entier ; réglages : MODE « JOUEUR VS CPU », SON « SONS SEULS » ; le double est un peu plus fluide.

**Version 3.12** : le jeu est nettement plus fluide en double (environ deux fois moins d'images sautées) et un peu plus en simple, sans rien changer à la façon de jouer de l'ordinateur ; le filet en perspective ne reste plus parfois dessiné « secoué » après un point.

**Version 3.14** : les joueurs bougent de façon plus naturelle : ils reviennent en position d'attente, genoux fléchis, après chaque coup ; ils reculent en pas chassés pour aller chercher un lob ; leurs foulées suivent leur vitesse ; au service, ils fléchissent les genoux au lancer puis s'étirent vers la balle ; en simple, le geste d'impact se voit à l'instant du contact ; la tête garde un léger élan quand on s'arrête net. Le double est maintenant presque toujours parfaitement fluide.

**Version 3.15** : le podium du Grand Ratinot et les légendes des gros plans s'affichent proprement sur une vraie console (une écriture d'écran mal placée et une lettre qui pouvait disparaître ont été corrigées).

**Version 3.16** : nouveau niveau de l'ordinateur, CHAMPION, au-dessus d'EXPERT (réglage NIVEAU CPU ; en compétition, les meilleurs adversaires le deviennent aussi). Le palmarès a une 4e page, DEFIS : 12 défis à réussir (gagner un match, battre l'expert, battre le champion, 3 aces dans un match, un échange de 25 frappes, gagner sans double faute, un service canon, 5 coups parfaits, gagner en double, gagner une compétition, le Grand Ratinot, gagner en 5 sets) ; ils comptent quand la manette 1 joue. L'affiche avant le match rappelle les touches.

**Version 3.17** : un service qui tombe près d'une ligne (ace ou double faute) a lui aussi le zoom x 2 puis x 4, en ralenti complet comme en simple. Le palmarès présente les matchs en tableau (une ligne SIMPLE, une ligne DOUBLE : joués, gagnés, perdus), puis les totaux de tous les matchs sous leur titre. Au podium, le vainqueur brandit la coupe à intervalles réguliers, sous les feux d'artifice et les flashs.

**Version 3.18** : au zoom x 2 puis x 4 d'une balle près de la ligne, la distance s'affiche sous le titre : « DEHORS ! / DE 23 CM » pour une balle dehors, « LIGNE / TOUCHEE ! » pour une balle bonne qui mord sur la ligne, « DEDANS / DE 12 CM » pour une balle bonne juste à l'intérieur ; sous 1 cm, en millimètres (« DE 4 MM »). Au podium, le vainqueur serre le poing en recevant la médaille, puis lève les bras avec la coupe. Après son service, le joueur fait un pas dans le court.

**Version 3.18b** : après son service, le joueur entre d'un pas dans le court (environ 1 m), puis revient se placer. Le zoom rapide (x 2 puis x 4) se déclenche sur une balle dehors de 30 cm au plus, ou sur une balle bonne qui touche la ligne ou tombe à moins de 10 cm ; le texte et la distance n'apparaissent que sur l'image x 4, plus longtemps.

**Version 3.18c** : le pas dans le court après le service est plus discret (environ 70 cm) et le joueur revient aussitôt de lui-même à sa place.

**Version 3.19** : les balles limites (dehors de 30 cm au plus, ou bonnes sur la ligne ou à moins de 10 cm) sont comptées pour chaque joueur : 6e page des statistiques au changement de côté, ligne BALLES LIMITES à la fin de chaque set ; sur l'écran des résultats, le cadre doré alterne l'échange le plus long et la balle dehors la plus serrée du match. Au podium, le vainqueur lève les bras vers la coupe, les finalistes applaudissent, une guirlande de fanions aux couleurs des médaillés décore la scène.

**Version 3.19b** : le court de l'écran titre est de nouveau dessiné. Au zoom, une balle sur la ligne affiche « LIGNE » ; les lettres sont détourées de noir pour rester lisibles sur les lignes et le filet.

**Version 3.20** : un joueur qui frappe en se déplaçant garde les jambes de la course (coup droit, revers, volée), aussi au ralenti.

**Version 3.21** : un smash frappé au sol se joue jambes écartées ; en fin de match, le vainqueur court sur place, poings levés, avant de tomber à genoux. Les frappes en course n'apparaissent plus que si le joueur a vraiment couru pour atteindre la balle ; bien placé, il frappe jambes écartées.

**Version 3.22** : sur terre battue et sur glace, un joueur qui s'arrête net ou fait demi-tour glisse, jambe tendue dans le sens de la glissade. Balles limites : après le zoom x 2 (un viseur marque le rebond), la vue d'arbitrage montre la ligne, la balle et l'écart à la même échelle (une ligne fait 5 cm, une balle 6,7 cm) : l'écart dessiné est celui annoncé (« DEHORS ! DE 7 CM »). Le service canon affiche sa vitesse (« SERVICE CANON / 219 KM/H »). Au ralenti télé, l'image du public debout apparaît dès 12 frappes (20 avant).

**Version 3.23** : au zoom x 2, une croix de visée marque exactement le point de rebond. Dans la vue à l'échelle, le verdict et la distance s'écrivent en blanc, sans fond, à l'écart de la ligne. La glissade se voit mieux : bras écarté pour l'équilibre, jambe tendue, plus longue.

**Version 3.24** : sur terre battue et sur glace, la glissade après un arrêt net ou un demi-tour sur le côté dure maintenant 0,4 s (bras écarté, jambe tendue, poussière) ; elle s'interrompt dès que le joueur repart ou frappe. Les bips sont inversés : la balle dehors (et le service faux) sonne grave, le point marqué aigu.

**Version 3.25** : la glissade vers la droite a son propre dessin : la raquette reste dans la main droite (avant, l'image était retournée et le joueur passait la raquette dans l'autre main). Entre les points, certains gagnants font « Allez ! », poing tiré vers la hanche, et certains perdants se prennent la tête dans la main.

**Version 3.26** : la glissade s'interrompt dès que le joueur repart (demi-tour, pas chassés). Une balle dehors pendant l'échange est annoncée comme à la télévision : « BALLE LONGUE » (derrière la ligne de fond ou de service) ou « BALLE LARGE » (à côté de la ligne de côté), avec la distance quand elle est sortie de moins d'un mètre (« DE 23 CM », « DE 4 MM »).

**Version 3.27** : les glissades sont plus longues, selon la surface : environ deux fois plus sur terre battue, environ quatre fois plus sur glace ; un demi-tour reste aussi vif qu'avant ; pendant l'échange, l'ordinateur s'arrête toujours net pour bien se placer (il glisse en fin de point). Au changement de côté, une page de plus montre la vitesse moyenne des premières balles de chaque joueur, en barres (« 162 KM/H »).

**Version 3.28** : en montant au filet ou en reculant, la glissade est un peu plus courte (environ 20 % de moins) ; sur le côté, elle ne change pas. Quand l'ordinateur sert, il prend un temps variable avant de lancer la balle (0,5 à 1,5 s). Le bandeau du score, en montant, recouvre le joueur du bas progressivement (avant, son corps disparaissait un peu trop tôt).

**Version 3.29** : côté revers, la raquette reste dans la main droite. Le revers coupé (armé, impact, fin du geste), l'amortie et la volée de revers se jouent à une main, le bras droit croisé devant le corps ; la balle lointaine à gauche se rattrape en fente vers la gauche. Le smash, le service et le relevé après un plongeon ne sont plus jamais retournés. Seul le revers à deux mains reste dessiné en miroir : les deux mains tiennent le manche, le geste est juste dans les deux sens.

**Version 3.30** : un match repris après extinction garde la vitesse moyenne des premières balles (graphique du bandeau) ; double un peu plus fluide.

**Version 3.31** : au service, le receveur se tient environ 1 m derrière sa ligne sur une première balle (un peu plus sur les surfaces rapides, un peu moins sur terre battue et sable) et avance contre la ligne sur une seconde balle ; le serveur a les pieds contre la ligne. Les joueurs courent moins vite vers le filet et en reculant que sur le côté (le court est bien plus long que large) : la montée au filet se prépare. En diagonale, la vitesse n'est plus plus grande qu'en ligne droite. Sur terre battue, le départ est progressif (appuis moins fermes). La glissade en montant au filet est plus courte que sur le côté, puisqu'on y arrive moins vite.

**Version 3.32** : jeu plus fluide, surtout en double vu en perspective (moins d'images sautées), à partie strictement identique.

**Version 3.33** : double en perspective encore plus fluide, notamment sur terre battue ; le son et la poussière du rebond partent une image plus tard (1/60 s, imperceptible).

**Version 3.34** : le coup du set. À la fin de chaque set (sauf le dernier, suivi des résultats), avant l'écran du set, le plus beau coup du set revient en gros plan : le joueur qui l'a réussi, « COUP DU SET » et le coup (« ACE / 198 KM/H », « PASSING / GAGNANT », « SMASH SAUTE », « ECHANGE / DE 26 »...), sous les confettis. Un bouton passe. Sont retenus, du plus beau au moins beau : plongeon gagnant, smash sauté, passing et lob gagnants, amortie et coup parfait, volée et retour gagnants, smash, coup gagnant ; un ace compte d'autant plus qu'il est rapide, un long échange d'autant plus qu'il est long ; joué sur une balle de set, un coup compte davantage.

**Version 3.35** : couleurs des courts revues. Gazon d'un vert franc et naturel (avant vert citron) ; plage bordée de sable orangé (le sable pâle se confondait avec les tenues claires et, la nuit, avec le court) ; glace avec des lignes rouges de patinoire (elle ne ressemble plus au dur) ; sous la pluie, le court ne se confond plus avec ses abords (gazon, dur, moquette). **La nuit est bleutée** (sauf en salle, éclairée) : elle se voit désormais sur toutes les surfaces ; au crépuscule, la lumière passe du plein jour au couchant chaud, puis au crépuscule violet, et enfin à la nuit bleutée quand les projecteurs s'allument (avant, la dernière étape revenait à l'image du plein jour).

**Version 3.36** : au château, la nuit est éclairée aux torches : lumière chaude (et non bleutée), murailles brun orangé dans la lueur des flammes, flammes et bannières d'un rouge vif. Aussi à la fin du crépuscule.

**Version 3.37** : l'arbitre s'anime, les joueurs aussi.
- **Silence** : après un grand point (long échange, coup gagnant sur balle de set ou de match), le public crie encore au service ; l'arbitre annonce « SILENCE, MERCI » et le service attend la fin de l'annonce.
- **Retard au service** : un joueur qui ne sert pas pendant 15 secondes (bandeau fermé) reçoit un avertissement, « TEMPS DÉPASSÉ » ; à chaque retard suivant, il perd un service (« FAUTE, TEMPS »).
- **Coup de colère** : après plusieurs fautes directes de suite (ou une faute sur balle de set ou de match), un joueur au caractère vif fracasse sa raquette au sol, trois fois. Première fois : avertissement « ABUS DE RAQUETTE » ; ensuite, un point de pénalité pour l'adversaire, joué avant le service. Toujours calmes : Maya, Emma, Lina, Sara, Inès ; soupe au lait : Léon, Hugo, Ivan, Max, Papi, Titou.
- **Interruption pour la pluie** : en condition PLUIE, une fois par match, à un changement de côté (après au moins 5 jeux), l'averse redouble et l'arbitre interrompt le match. Les joueurs restent assis, la bâche grise se déroule depuis chaque fond de court jusqu'au filet ; puis la pluie cesse et le match reprend sur un court sec. A ou START abrège l'attente.
- **Vitrine des trophées** : nouvelle page du palmarès (GAUCHE/DROITE jusqu'à VITRINE DES TROPHEES). Une coupe pour chacun des 8 derniers titres, avec la compétition, la surface, l'adversaire battu en finale (ou devancé au classement, pour les compétitions aux points) et le numéro de la compétition (#12 : la 12e jouée). Sauvegardée ; SELECT deux fois l'efface avec le palmarès.

**Version 3.38** : l'interruption pour la pluie, plus douce. La bâche, d'un gris foncé uni, se déroule depuis chaque fond de court vers le filet : en vue de dessus, rangée par rangée avec son rouleau ; en perspective, elle se propage sur le court en en suivant exactement la forme, bords en biais compris, sans déborder, poussée par son rouleau. Quand la pluie cesse, le soleil revient et la bâche se retire vers les fonds de court, sans coupure de l'écran. Le délai pour servir passe à 10 secondes. Après un coup de colère, le bandeau du score attend la fin de la scène (raquette fracassée, avertissement de l'arbitre) pour monter : on la voit en entier, même pour le joueur du bas.

**Version 3.39** : le coup de colère dure plus longtemps (raquette levée puis fracassée, trois fois, plus lentement) et le point mort est allongé d'autant. Après un coup de colère, le bandeau du score ne monte qu'à la mise en place du service suivant : rien ne cache la scène. Sous la pluie, les gouttes tombent aussi pendant que les joueurs vont aux chaises et reviennent sur le court (elles restaient figées). L'interruption pour la pluie dure plus longtemps : la bâche reste entièrement déroulée 8 secondes, et l'attente ne peut plus être abrégée.

**Version 3.40** : nouvelle célébration : debout, poing levé et raquette brandie au ciel, en sautillant. Tout le monde la fait après un très long échange gagné (12 frappes ou plus) ; certains personnages (Maya, Omar, Emma, Tom, Sara, Papi) la font aussi après leurs autres points gagnants. La vitrine des trophées montre maintenant les 10 derniers titres : au-delà de 8, une seconde page (2/2) suit la première.

**Version 3.41** :
- **Option INCIDENTS** (page des options) : OUI par défaut ; NON supprime les coups de colère, les sanctions pour retard au service, les erreurs du juge de ligne et l'interruption pour la pluie. Le choix est gardé avec les autres réglages.
- **Avertissements et sanctions** : l'écran des résultats (et la pause entre deux sets) indique pour chaque joueur « AVERT./SANCTIONS » : avertissements reçus / points ou services perdus en sanction.
- **Coups de colère plus rares** : seulement après une vraie série de fautes, et pas à chaque fois.
- **Contestation à la vidéo** (seulement avec RALENTIS à NON ; avec les ralentis, le zoom sur la trace montre déjà la balle) : le juge de ligne se trompe parfois sur une balle bonne qui touche presque la ligne et l'annonce DEHORS. Après un DEHORS serré (balle dehors de 30 cm au plus, ou appel faux), l'équipe dont la balle est annoncée dehors peut contester : « SELECT : VIDEO », appuyez sur SELECT pendant environ 1,5 s (l'ordinateur conteste aussi, plus souvent quand l'appel est faux). Verdict : « APPEL CORRIGE / POINT REJOUE », comme dans la vraie règle de l'arbitrage vidéo le point est rejoué (à la première balle de service), sauf sur un coup gagnant évident (aucun adversaire à portée de la balle) : « APPEL CORRIGE / COUP GAGNANT », le point change de camp ; ou « APPEL CONFIRME », une contestation de moins (3 par set et par équipe ; « PLUS DE VIDEO » quand il n'en reste plus).
- **Pluie, en perspective** : le rouleau de la bâche va maintenant jusqu'aux bords en biais du court, à leur forme exacte (il s'arrêtait avant) ; au club nudiste et au court Margaux, il ne déborde plus sur le décor.
- **Bruits de pas** : plus espacés (ils se fondaient en un souffle continu, surtout en double) et plus nets, selon la surface.

**Version 3.41b** : les bruits de pas sont plus feutrés (un cran plus graves que le rebond de la balle) et suivent d'un peu plus près la course des joueurs.
**Version 3.42** : le double en perspective est plus fluide sur terre battue, glace et sable (moins de 1 % d'images sautées) : quand une image est en retard, le jeu la rattrape aussitôt au lieu d'attendre l'image suivante.
**Version 3.43** :
- **Balle dehors** : l'annonce reste « DEHORS » (plus de « BALLE LONGUE » ni de « BALLE LARGE ») ; la distance à la ligne (« DE 23 CM ») ne s'affiche plus qu'au zoom des ralentis.
- **Contestation à la vidéo** (RALENTIS à NON) : « DEHORS / SELECT : VIDEO » reste affiché près de 4 s, le temps d'appuyer sur SELECT (environ 1,5 s avant). Après l'appui, la vidéo passe : « VIDEO », le zoom x 2 puis x 4 sur la trace de la balle, avec la distance, puis le verdict (APPEL CORRIGE ou APPEL CONFIRME). A passe la vidéo.
- **Changement de côté** : la vitesse de service n'apparaît plus deux fois dans le bandeau ; la page « SERVICE MAX KM/H » est retirée, le graphique des vitesses de service reste.
**Version 3.44** :
- **Contestation à la vidéo** : « DEHORS / SELECT : VIDEO » reste affiché près de 4 s (3,7 s) et l'appui sur SELECT est pris pendant toute cette durée ; le bandeau « CONTESTATION / VIDEO » puis le verdict ne sont plus chassés par les autres annonces.
- **Château** : la fanfare du changement de côté retentit quand les joueurs s'assoient, et non plus juste après l'échange.
- **Pluie** : la bâche couvre tout le court, abords du filet compris, à plat et en perspective.
- **Image de défaite** : plus de rectangle sombre sous le joueur (une fine bande de sol) ; les avant-bras gardent la couleur de la peau jusqu'au poing (l'ombre les assombrissait d'un coup), et plus de carré blanc de poignet sur le bras ballant ; joueuses : les hanches ne dépassent plus au-dessus de la jupe, cuisses plus fines.
**Version 3.45** : la précision dépend du placement (balle collée au corps, en extension, frappe en course ; mêmes règles pour l'ordinateur, dont la difficulté reste la même) ; nouveaux messages de l'entraînement ; le bandeau CONTESTATION nomme le joueur (ou l'équipe) qui conteste ; de la mémoire est libérée (affichage réécrit en assembleur, même comportement).

**Version 3.46** : les points se finissent plus souvent sur un **coup gagnant** et moins souvent sur une faute sans raison. L'ordinateur **joue la sécurité quand il est en difficulté** (balle collée au corps, en extension, frappe en course : plus loin des lignes, moins fort) et **attaque quand il est bien placé** (plus près des lignes, plus fort ; au niveau Facile, jamais). Il fait moins de fautes tirées au hasard, mais frappe un peu moins précisément. En Normal et en Expert, quand la balle arrive collée à son corps, il la laisse passer une ou deux images pour la frapper à côté du corps. Ordre de grandeur, ordinateur contre ordinateur au même niveau : environ un quart des points sur un coup gagnant, un tiers sur une faute provoquée, le reste sur une faute directe ; la difficulté de chaque niveau ne change pas.

**Version 3.46b** : contestation d'un appel faux du juge de ligne (balle bonne annoncée DEHORS) : la vidéo montre toujours le zoom sur la trace, même quand la balle est tombée à plus de 10 cm de la ligne (avant, l'image restait sur les joueurs et le verdict arrivait après quelques secondes). Rappel : le juge ne se trompe que sur une balle bonne tombée tout près d'une ligne, et seulement avec RALENTIS à NON ; une trace sur la ligne après un DEHORS, c'est le moment d'appuyer sur SELECT.

**Version 3.47** :
- **Option COTE FIXE** (page des options) : en match contre l'ordinateur, votre équipe reste en bas de l'écran pendant tout le match ; aux changements de côté, l'arbitre et les chaises passent de l'autre côté du filet, comme si la caméra changeait de coin. Gardée avec les autres réglages, et dans la sauvegarde en cours de match.
- **Fautes directes et provoquées** : l'écran des résultats indique « FAUTES DIR/PROV » : fautes directes (le joueur était bien placé) / fautes provoquées (il frappait en difficulté : plongeon, balle collée au corps ou en extension, en pleine course, balle reçue très rapide).
- **Juge de ligne** : il ne se trompe plus que sur une balle bonne tombée à moins de 14 cm d'une ligne (avant, jusqu'à 28 cm).
- **Pression du score** : sur une balle de break ou de set à sauver (ou quand il mène nettement), l'ordinateur assure : deux fois moins de fautes directes, quatre fois moins en Expert (avant, cette prudence ne changeait rien au-delà du niveau Normal). Il sert toujours une première balle assurée sur balle de break.
- **L'ordinateur suit au filet** derrière un bon coup (rapide ou profond) joué du fond du court, surtout en Expert et pour les joueurs d'attaque : à vous de le passer ou de le lober. Rien ne change dans vos commandes.
- **Records de match** (palmarès, page des records d'entraînement) : plus long échange, plus d'aces en un match et plus longue série de points gagnés de suite, chacun avec l'adversaire et le lieu du match où il a été battu. Les anciens records d'échange et d'aces sont repris (sans adversaire ni lieu).
- **Reprise rapide** : sur une cartouche à pile, l'écran titre propose « B : REPRENDRE LA COMPETITION » quand une compétition est en cours : B la reprend directement à son étape, sans saisir le code (comme le code, elle reprend le joueur 1 seul). Un match interrompu (« B : REPRENDRE LE MATCH ») reste prioritaire.
- **Personnalités plus marquées** : les cogneurs (style PUISSANCE) frappent plus fort et plus profond et restent au fond ; les attaquants (style FILET) montent au filet derrière chaque première balle (service-volée) ; les défensifs reculent davantage, coupent et lobent plus souvent, et renvoient tout. La difficulté des niveaux ne change pas.
- **Effets plus lisibles** : la balle liftée rebondit plus haut (et sa balle reste écrasée moins longtemps au rebond : elle « gicle ») ; la balle coupée reste plus basse et fuse (elle garde plus de vitesse, et on la voit s'écraser au sol plus longtemps). L'ordinateur (à partir de Normal) recule sur une balle liftée et avance pour prendre la balle coupée avant qu'elle ne soit trop basse.
- **Point faible** : en simple, l'ordinateur (Normal et au-delà) note de quel côté vous faites vos fautes d'échange. Dès 3 fautes, si un côté (coup droit ou revers) en compte au moins deux fois plus que l'autre, il y joue plus souvent (3 balles sur 8 en Normal, 5 sur 8 en Expert et Champion, quand vous êtes près du centre). Remis à zéro à chaque match.
- **Exercice PLACEMENT** (entraînement) : 20 balles variées ; ne comptent que les balles renvoyées bien placé (balle à côté du corps, sans courir ni plonger). Les résultats donnent la part des balles bien placées ; le record est au palmarès, à la place de celui du tutoriel.
- **Option REPERE** (page des options) : en match, une petite croix au sol montre où vous placer pour la balle qui arrive (balle frappée à côté du corps).

**Version 3.47b** : avec COTE FIXE, un nouveau match qui suivait un match fini avec l'arbitre à droite montrait la chaise à droite et l'arbitre à gauche : corrigé (de même dans l'aperçu du court du menu).

**Version 3.47c** : contestation à la vidéo selon la vraie règle : un appel corrigé fait **rejouer le point** (« POINT REJOUE », à la première balle de service), sauf sur un **coup gagnant** évident, quand aucun adversaire n'était à portée de la balle (environ 4 m) : le point va au frappeur (« COUP GAGNANT »). Et la vidéo montre toujours le zoom, même quand SELECT est appuyé tard dans la fenêtre (avant, au-delà d'environ 2,5 s, la trace était perdue et le verdict tombait sans image).

**Version 3.48** : balles limites : avant la vue d'arbitrage à l'échelle, une **caméra x 2 suit la balle** jusqu'à l'impact. On revoit la fin de sa trajectoire au ralenti (encore plus lent juste avant le rebond), avec son ombre au sol et une traînée, sur le court agrandi deux fois qui défile avec elle ; au rebond, la balle reste un instant sur sa marque, puis vient l'image x 4. Les joueurs n'apparaissent pas dans cette séquence (comme dans les vues de l'arbitrage électronique à la télévision). Aussi pour la vidéo de contestation.

**Version 3.49b** :
- Changement de balles : le premier changement a bien lieu après 7 jeux joués (le 7 tient déjà compte de l'échauffement), puis tous les 9 jeux.
- Balles limites : la caméra x 2 place maintenant la balle au point de rebond exact (au quart de pixel près, arrondi sans jamais changer le verdict : une balle dehors ne touche jamais la ligne à l'écran, une balle touchée la touche toujours) ; la balle est un disque, comme dans la vue x 4. L'écart affiché en x 2 et en x 4 est le même, à l'échelle près (1 pixel x 2 ≈ 7 cm). Dans la caméra x 2, la balle est ronde et crème, de 5 px, sans contour, pendant le vol comme à l'arrêt sur le rebond (elle n'a plus de liseré noir qui disparaissait au rebond) ; elle arrive sur sa place d'arrêt sans être recalée d'un coup à la fin de la trajectoire ; au rebond, son bord côté ligne reste à la même distance de la ligne qu'en x 4 ; une balle touchée est centrée sur le bord de la ligne.
- **Trace au sol dans les ralentis** : seulement celle du coup gagnant (le rebond qui décide du point), un petit point crème de 2 x 2 px (environ 28 cm) au point de rebond, discret, qu'on ne confond ni avec la balle, ronde et jaune, ni avec son ombre noire. Il apparaît au moment du rebond, reste jusqu'à la fin du ralenti, dans les deux vues, et disparaît avec la dernière image ; les autres rebonds de l'échange ne laissent pas de trace.
- **Images HD** : les manches du polo sont coupées droit avec un ourlet (elles faisaient des ballons), les bras sont galbés (biceps, avant-bras, poignet fin) et le cou est plus fin ; dans les gros plans, les yeux ont une paupière arrondie, un iris et un reflet, et la colère montre les dents du bas ; les poings sont plus ronds (jointures, phalanges), les mollets galbés, et les robes ont leurs coutures (buste, taille).
- Ralenti d'un ace (ou de tout point sans retour) : il commence à la frappe du service ; il ne rejoue plus la fin du point précédent.
- **Smash sauté plus lisible** : le joueur s'envole en deux images, reste en l'air au sommet du saut (14 px) le temps de la frappe et de l'accompagnement, puis redescend et se reçoit genoux fléchis ; le saut dure environ 0,37 s au lieu de 0,23 s (il passait du sol au sommet d'un coup et retombait aussitôt). Aussi dans les ralentis.
- **Joueurs dans la caméra x 2** des balles limites : ils y sont maintenant, agrandis deux fois comme le court, et animés (course, frappe) pendant le ralenti jusqu'au rebond.

**Version 3.49** :
- **Changement de balles** selon la règle des tournois (« 7/9 ») : des balles neuves après les 7 premiers jeux joués (7 et non 9 : les balles ont déjà servi à l'échauffement), puis tous les 9 jeux. Le jeu décisif compte pour un jeu ; si le changement tombe au début d'un jeu décisif, il est reporté au début du 2e jeu du set suivant. L'arbitre annonce « BALLES NEUVES » après l'annonce du jeu ; avec les ralentis activés, on voit la ramasseuse (plan titré « BALLES NEUVES »), au retour des chaises si c'est un changement de côté, sinon juste après l'annonce du jeu. Depuis la version 3.71, ce plan n'apparaît plus aux autres changements de côté.
- **Balles neuves plus vives** : pendant les 2 jeux qui suivent un changement, le service va un peu plus vite (+6 %, kilomètres-heure affichés compris). Les autres jeux ne sont pas ralentis.
- **Balle cassée** (rare : environ un rebond sur 2000 en plein échange) : « BALLE CASSEE / POINT REJOUE », le point est rejoué en première balle de service. La règle de correction d'un changement oublié ne sert pas : le jeu ne se trompe jamais de balles.
- Ralentis des coups gagnants : toujours le ralenti et le gros plan HD, mais **plus de zoom** sur le rebond, sauf si la balle est limite (dehors de 30 cm au plus, bonne à moins de 10 cm ou sur la ligne, ou appel faux du juge de ligne).
- Balles limites : la balle de la caméra x 2 est maintenant à la même place par rapport à la ligne que dans la vue x 4 (elle était décalée d'un pixel et demi vers le haut et la gauche) ; le texte de la vue x 4 est net (ombre noire au lieu d'une ombre claire qui le rendait flou) et centré dans sa moitié d'écran (après la caméra x 2, il était décalé).

**Version 3.50** :
- **Remise des prix sur le court** : quand vous gagnez une compétition classique, la cérémonie commence en plan large sur le court du match (lieu, surface, vue à plat ou en perspective, tribunes, filet, chaise d'arbitre). Un podium rouge à trois marches (1, 2, 3) est posé sur le court ; le vainqueur monte sur la plus haute, le finaliste à gauche, le 3e à droite (en double, les deux vainqueurs ensemble), à leur taille de match. Le public applaudit, le vainqueur serre le poing puis lève les bras. Environ 4 secondes, ou A pour passer.
- **Gros plan au milieu du court** : les joueurs restent en grand, mais le décor est maintenant celui d'un court : tribunes pleines (sièges rouges) en haut de l'écran, qui se lèvent et applaudissent à la levée de la coupe ; textes dans un bandeau, comme en match (« VAINQUEUR ! TROPHEES : 3 » sur une ligne) ; filet et poteaux derrière le podium, sans ramasseurs ni lignes derrière lui (version 3.50b : ils chargeaient l'image) ; chaise d'arbitre ; couloirs du double ; tapis rouge au pied des marches, rouges elles aussi. La guirlande de fanions, qui cachait le filet, est retirée.

**Version 3.51** (temporaire, pour les essais) :
- **Onglet SEQUENCES** au menu titre (4e choix ; CODE DE REPRISE reste sur SELECT) : la liste des séquences du jeu, à voir sans jouer. HAUT / BAS choisit, A lance, B revient au titre : SURVOL (survol du stade avant la finale), AFFICHE (présentation du match), PODIUM (remise des prix : plan large puis gros plan), CHAMPION (le vainqueur brandit la coupe), TEASER GM (bande-annonce du Grand Ratinot), PODIUM GM (remise du trophée du Grand Ratinot), INTERVIEW (conférence de presse du champion), GENERIQUE (générique de fin). Les joueurs sont ceux d'une compétition tirée au hasard. Attention : PODIUM, PODIUM GM et INTERVIEW passent par la vraie fin de compétition, elles comptent donc comme une victoire (carrière, mode nudiste débloqué). (Retiré en 3.71 : séquences accessibles par START de la manette 2.)
- **Survol du stade en plan large** : avant chaque finale, le stade entier vu d'en haut (tribunes tout autour, panneaux, court aux vraies proportions avec toutes ses lignes et le filet) ; la caméra le balaie d'un virage à l'autre, sous un bandeau fixe avec le nom du tournoi et « LA FINALE » ; A passe.

**Version 3.52** :
- **Remise des prix, plan large** : les joueurs entrent sur le court l'un après l'autre en courant (le 3e par la droite, puis le finaliste et le vainqueur par la gauche ; en double, les deux vainqueurs ensemble), passent devant le podium et sautent sur leur marche. Le court ne glisse plus derrière le podium quand l'image apparaît.
- **Gros plan du podium** : les joueurs surgissent de derrière le podium en sautant sur leur marche (le 3e, puis le 2e, puis le vainqueur) ; le vainqueur n'a plus de raquette à la main ; le finaliste ne tient plus de plateau ; le 2e et le 3e applaudissent en même temps, mais chacun à son rythme. Derrière le filet, une bâche rouge sous les tribunes porte les panneaux ROYAL et MARTINOT, et son ombre assombrit le fond du court (toujours sans lignes).

**Version 3.53** :
- **Remise du trophée du Grand Ratinot et du MartinWorld Rat Tour, refaite** : d'abord une **entrée de nuit** : deux projecteurs balaient les tribunes dans le silence, puis se fixent sur le tunnel ; le vainqueur (en double : les deux) en sort et monte le tapis rouge entre la haie d'honneur des ramasseurs de balles, qui applaudissent après son passage, sous les flashs des photographes, un projecteur à ses pieds ; arrivé sur l'estrade dorée, il se retourne et lève les bras : feu d'artifice, clameur et fanfare. Puis le **gros plan spécial** : une seule marche, dorée, le finaliste à son pied, la coupe géante sur son socle, le nom de la compétition en grandes lettres d'or, la nuit et les faisceaux des projecteurs qui balaient le court ; le vainqueur serre le poing, la coupe vole du socle à ses mains, il la brandit sous les confettis dorés, le public debout et le feu d'artifice. A fait avancer : gros plan, coupe, puis **A : INTERVIEW**, la conférence de presse (avec ses flashs).


**Version 3.54** :
- **Entrée du Grand Ratinot et du MartinWorld Rat Tour, nouvelle mise en scène** : le stade est d'abord plongé dans le **noir** ; les tribunes s'allument rangée après rangée. La caméra fait un **travelling vertical** du haut du stade jusqu'au tunnel, le titre restant fixe en haut de l'écran. Le **tapis rouge se déroule** jusqu'au pied de l'estrade. Le vainqueur sort du tunnel et le remonte sous une **arche d'honneur** de ramasseurs de balles aux bras levés, pendant que le public fait la **ola** et que les flashs crépitent. Arrivé sur l'estrade, il lève les bras : **éclair blanc**, gerbes d'étincelles, feu d'artifice, confettis et fanfare.
- **Un seul podium** : l'estrade de l'entrée est celle du gros plan : une marche dorée frappée d'un médaillon « 1 » avec sa frise, et à côté une colonne cannelée qui porte la coupe.
- **Gros plan plus net** : le nom de la compétition est écrit dans une police dorée dessinée exprès, et non plus dans des lettres agrandies. Des cônes de lumière font maintenant partie du décor.
- Correction : un reste de l'image précédente (image HD) pouvait apparaître au début de l'entrée.

**Version 3.55** :
- **Après la remise du trophée du Grand Ratinot et du MartinWorld Rat Tour, la conférence de presse est remplacée par trois scènes**. A passe à la suivante :
  - **Le tour d'honneur** : dans le stade vu d'en haut, le champion (en double : les deux) fait le tour du court en courant, poings levés, la coupe tenue au-dessus de la tête. La caméra le suit et le public se lève sur son passage, sous les flashs. Arrivé au milieu, il tombe à genoux, la coupe brandie, sous le feu d'artifice.
  - **La parade en ville**, de nuit : le bus rouge à impériale ouverte traverse la ville, le nom de la compétition en bandeau lumineux sur son flanc. Le champion, debout sur l'impériale, brandit la coupe. Les immeubles défilent derrière, plus lentement que la rue au premier plan. Les fenêtres sont allumées, des gens saluent, les confettis tombent et le public agite les bras.
  - **La une du journal** : le journal arrive en tournoyant et en grandissant, puis s'écrase plein écran. On y lit LA GAZETTE MARTINOT, un gros titre (SACRE HISTORIQUE !, ROI DU MONDE ! ou GRAND CHELEM !) et la photo du champion avec la coupe. L'article donne son nom, le score de la finale, les aces et les coups gagnants. **A : CONTINUER** mène ensuite directement au générique (depuis la 3.68).
- **Public plus lisible** dans l'entrée du Grand Ratinot et au tour d'honneur : chaque spectateur a des cheveux, un visage et un maillot.
- L'onglet SEQUENCES propose HONNEUR, PARADE et JOURNAL à la place d'INTERVIEW.

**Version 3.56** :
- **Le joueur qui reçoit le service se place où il veut dans son camp**. Pendant que le serveur se prépare et lance la balle, la croix déplace le relanceur dans les quatre directions : en avant pour attaquer le retour, en arrière pour avoir le temps sur un service puissant, ou sur le côté pour couvrir son revers. Son partenaire de double peut lui aussi se placer librement.
- **Règles respectées** : le service doit rebondir avant d'être renvoyé. Si la balle de service touche un joueur de l'équipe qui reçoit avant le rebond, le serveur gagne le point (**BALLE TOUCHEE**). Si le relanceur la reprend de volée, raquette armée, le point va aussi au serveur (**VOLEE**). Le relanceur peut donc monter tout près du filet, mais il doit laisser passer le service.

**Version 3.57** :
- **Podium** : la coupe est dorée (elle était jaune pâle et grise). Le 2e et le 3e applaudissent chacun à son rythme : le 2e frappe vite, le 3e plus lentement, et leurs salves ne tombent pas en même temps.
- **Entrée du Grand Ratinot** : les ramasseurs de la haie d'honneur entrent et sortent de l'écran peu à peu pendant le défilement, au lieu d'apparaître et de disparaître d'un coup. Dans la finale, les sprites ne s'effacent plus tous pendant les gerbes d'étincelles.
- **Gros plan du Grand Ratinot** : la scène de nuit est refaite. Une rampe de projecteurs remplace le filet, les lignes du court et la chaise d'arbitre ; les faisceaux des deux projecteurs balayent la scène et se croisent. L'estrade dorée a un rebord, des cannelures et un médaillon du 1. Correction : quand la finaliste applaudissait, ses mains montraient le motif des anciens cônes de lumière.
- **Parade en ville** : plus gaie. Les façades sont roses, turquoise et jaunes, avec des fenêtres chaudes, et une guirlande de fanions de toutes les couleurs traverse le ciel. Le public du premier plan est dessiné personne par personne (visage, cheveux courts, longs ou casquette, t-shirts de trois couleurs). Chaque groupe agite les bras à son propre rythme.

**Version 3.58** :
- **Vue en perspective par défaut** : une cartouche neuve démarre en perspective. La vue à plat reste disponible (page OPTIONS, ligne VUE, ou VUE dans la pause), et le dernier réglage choisi est toujours retenu par la cartouche à pile.

**Version 3.59** :
- **Images agrandies plus fines** : le podium, le gros plan du Grand Ratinot et la une du journal agrandissent les personnages et la coupe en arrondissant les diagonales et les contours, au lieu de doubler chaque pixel en gros carré.
- **Une du journal** : la photo montre le champion agrandi, la coupe tenue au-dessus de la tête. Le texte est net, sans ombre qui bave. La colonne de l'article raconte la finale : vainqueur, compétition, adversaire, score des sets s'il est connu, aces et coups gagnants. L'article du bas raconte la journée.
- **Parade** : le public du premier plan forme huit groupes ; chaque groupe lève et baisse les bras à des moments tirés au hasard, et deux voisins n'ont jamais la même coiffure.

**Version 3.60** :
- **Style harmonisé** : les personnages agrandis du podium, du gros plan du Grand Ratinot et de la une du journal ont un contour sombre, comme l'affiche du match et le champion HD. La coupe a un contour brun. Le contour reste en place quand les finalistes applaudissent.
- **Vainqueur bras levés vers la coupe** : bras d'origine adoucis, avec des manches de polo.
- **Une du journal** : le champion prend la pose du podium, la coupe tenue au-dessus de la tête (plus rien ne dépasse autour du visage).

**Version 3.61** :
- **Podium** : le vainqueur tient la coupe à deux mains par le socle, posé sur le haut de la tête, poings serrés de chaque côté (avant, elle flottait au-dessus des mains et son pied brun recouvrait la tête). Il n'y a plus de poing serré à la médaille d'or (la main de la raquette sortait de l'image, coupée). Le ruban et la médaille passent derrière la tête en descendant, sans effacer les cheveux ni le visage. Même chose au gros plan du Grand Ratinot.
- **Vainqueur au repos** : la main qui tenait la raquette n'est plus coupée ; bras, main et jambe droits sont le reflet des gauches.
- **Plan large** : le court ne glisse plus derrière le podium pendant le fondu d'ouverture.
- **Gazette** : sur la photo, le champion tient la coupe par le socle, comme au podium.
- **Gazette** : les gros titres sont nets (lettres noires épaissies, plus de rangées grises).
- **Parade** : la banderole du bus est blanche, avec le nom de la compétition en lettres rouges (avant, son fond avait la couleur de la rue).

**Version 3.62** :
- **Arbitre de chaise** : en plus de tourner la tête vers la balle et de tendre le bras, il parle : une bulle « OUT » (balle dehors), « FAUTE » (service) ou « LET » apparaît au-dessus de sa tête.
- **Public** : sur un « Oooh » (balle dehors de peu), les tribunes se lèvent d'un bond, rangée par rangée, puis se rassoient vite.
- **Podium** (et gros plan du Grand Ratinot) : larmes de joie qui coulent des yeux du vainqueur ; toutes les 4 secondes environ, il ramène la coupe vers lui pour l'embrasser, le public fait « Oooh » et un petit cœur s'envole.
- **Tour d'honneur** : à chacun des quatre coins du court, le champion s'arrête, saute la coupe brandie et salue le virage ; le public répond par une clameur et toute la tribune ondule.
- **Défis** : quatre nouveaux défis (16 en tout) : 10 aces dans un match, gagner sans céder un set (match en 3 ou 5 sets), remonter un set perdu, série de 10 points. Au palmarès, page DEFIS, une médaille d'or, d'argent ou de bronze (selon la difficulté) devant chaque défi réussi. À la fin d'un match, « NOUVEAU DEFI REUSSI ! » s'affiche en or sur l'écran des résultats.

**Version 3.63** :
- **Tour d'honneur** : le champion court plus loin des tribunes, surtout en haut de l'écran : la coupe brandie ne touche plus la barrière.
- **Podium vu de loin** : les trois marches forment un seul bloc (la marche 3 n'est plus séparée des marches 1 et 2 par une fente).
- **Podium agrandi** : texte net (plus d'ombre claire qui brouillait les lettres) ; les joueurs agrandis sourient.

**Version 3.63b** :
- **Images HD** : toutes les images ont une bouche visible (impact, glissade, victoire, défaite, colère, smash, revers, trophée…). Avant, sur les images en pied, la bouche se confondait avec le menton.

**Version 3.64** :
- **Entrée du Grand Ratinot** : quand le champion sort du tunnel et monte le tapis rouge, une marche triomphale l'accompagne (nouvelle musique). Arrivé sur la marche, il y reste deux fois plus longtemps (environ 6 secondes), avec une seconde salve de feu d'artifice, avant le gros plan du podium.
- **Corrections** : plus d'image fantôme à la fin du survol du stade avant la finale (le stade réapparaissait décalé pendant le fondu) ; le cadre de la photo du journal est fermé (son trait gauche touchait le bord de l'écran).
- **Parade** : le champion, debout, le buste au-dessus de la rambarde, défile sur l'impériale ouverte d'un bus londonien à deux ponts, entouré de supporters (le nom de la compétition sur le panneau entre les ponts, vitres éclairées et passagers, girouette de la ligne 112), au son de l'hymne britannique (air traditionnel). Depuis la 3.67, cet hymne joue en boucle du gros plan du podium jusqu'au générique de fin (tour d'honneur, parade, journal), où le Canon de Pachelbel prend le relais. La parade dure environ 25 secondes (A pour passer).
- **Ciel de Londres** : derrière les immeubles (plus bas qu'avant) se dressent les monuments illuminés, Big Ben et son horloge, le dôme de St Paul, Tower Bridge (passerelles hautes et chaînes) et la grande roue London Eye sur son pied en A, dont les nacelles tournent, sous un ciel de nuit qui s'assombrit vers le haut, avec la lune, des étoiles qui scintillent et des feux d'artifice. Les façades ne se ressemblent plus : briques, bandeaux d'étage, fenêtres cintrées, balcons, fenêtres serrées, et des cheminées et antennes sur les toits.


**Version 3.65** :
- **Ressenti des coups** : une frappe parfaite fige l'image un très court instant (l'impact « claque ») ; le smash sonne plus fort et plus longtemps.
- **Annonces** : « BALLE DE BREAK » s'affiche quand le receveur peut prendre le service adverse (en plus de balle de set, balle de match, égalité, avantage, jeu blanc).
- **Adversaires** : en simple, chaque personnage a son coup signature, qu'il joue souvent du fond du court (croisé court, frappe à plat, coupé, lob, amortie, ou balle dans le corps), même entre deux joueurs du même style (sauf en Facile).
- **Finale en nocturne** : la finale d'une compétition classique (tournoi, poules, championnat, saison, tournoi personnalisé) prévue de jour se joue le soir, sous les projecteurs.
- **Public** : sur une balle qui tombe tout près d'une ligne, le public lâche un « ooh ! » ; après un point disputé sur une balle de set ou de match, la clameur est plus forte et dure plus longtemps.
- **Musique de la présentation** : depuis la 3.67, la Marche des Turcs des menus continue à la présentation du match (la valse au court Margaux) ; avant une finale, la Sarabande de Haendel. Au Grand Ratinot et au MartinWorld Rat Tour, la fanfare de chaque tournoi joue sur son image d'annonce.
- **Parade** : le bus rebondit sur les pavés (jusqu'à 3 pixels, le champion avec lui), des ballons montent du public et des supporters agitent des drapeaux.
- **Journal** : la première phrase de l'article dépend du score réel de la finale (« UNE DEMONSTRATION ! », « SANS PERDRE UN SET ! », « AU BOUT DU SUSPENSE ! », « AU BOUT DU JEU DECISIF ! » ou « LA FOULE EN DELIRE ! ») et l'article se termine par la date.
- **Générique de fin** : après le titre du champion, les meilleurs moments de la compétition (matchs gagnés, aces, coups gagnants, plus long échange, sets perdus).
- **Correction** : plus de trait noir au-dessus du titre du journal, entre le L et le A de « LA GAZETTE » (visible sur console et sur les émulateurs fidèles).
- **Version 3.66** : le générique de fin se joue sur le Canon en ré de Johann Pachelbel, lentement, comme l'original : la basse seule pendant deux mesures, puis le 1er violon, puis le 2e deux mesures plus tard sur la même mélodie ; onze variations (1 min 34 avant de reboucler, sans coupure), attaques douces et crescendo jusqu'au sommet. L'applaudissement timide de la fin du générique est supprimé ; sur A, la musique s'éteint en fondu avant le retour à l'écran titre.
- **Version 3.67** : l'écran titre et le menu jouent la Marche pour la cérémonie des Turcs de Lully (Le Bourgeois gentilhomme), d'après la partition originale, enlevée : 1er violon, 2e violon et basse ; elle commence dès l'allumage, sur le générique de lancement (à la place de sa fanfare), et continue sans repartir du début jusqu'au titre puis au menu. Avant une finale, la Sarabande de Haendel (celle de Barry Lyndon) remplace la marche de la finale.
- **Version 3.68** : Grand Martinot et Martinworld Tour : après la une du journal, A passe directement au générique de fin (plus d'écran du champion qui brandit la coupe). Parade : la rue et le public ne montent et ne descendent plus du tout quand le bus rebondit (il restait un saut d'une ou deux lignes à chaque cahot). Correction : la glissade du menu (écran VS) est de nouveau nette. Affiches : à l'Open d'Augustralie, plus de carré d'eau sur le pont (pylônes de granit gris, eau jusqu'à leur pied) ; au Deborcy Masters, le haut du palais est net (charpente qui ne dépasse plus, gazon arrêté sous la rangée de lumières).
- **Version 3.68, musiques des tournois** : chaque écran d'annonce a un nouvel air, typique du lieu, rigolo mais plus calme : ballade du bush à Sydney (basse en bourdon comme un didgeridoo, rire du kookaburra à la fin), valse musette à l'accordéon à Debogarros, carillon de Westminster puis petit menuet de l'heure du thé à Martinbledon (tic-tac de Big Ben, tintements de tasse), blues paresseux et trombone qui glisse « wah-wah » à l'US Opaul, ländler qui yodle et sonnailles à Margaux-les-Neiges, bossa-nova au bord de l'eau à Rio de Bruneiro, petit air de cabaret sur la pointe des pieds au Deborcy Masters. Texte de l'annonce net à Rio de Bruneiro et à Margaux-les-Neiges (blanc ombré de noir ou de brun).
- **Version 3.68, parade** : la rangée de public jaune juste au-dessus du toit du bus, de chaque côté, ne monte et ne descend plus avec le bus : seul le bus rebondit.
- **Version 3.72, version définitive** : tous les textes ont été relus (menus, mode d'emploi, palmarès, messages du match, journal, ouverture) ; ils restent en majuscules sans accents, comme le veut la police du jeu. Quelques textes reformulés : « DECLENCHEZ LE COUP AVANT » (au lieu de « RELACHEZ »), « RECEVRA » et « SERVIR OU RECEVOIR ? » au tirage au sort, « LONDRES ACCLAME SON HEROS ! » dans l'ouverture. **START passe chaque cinématique** : séquences de fin de match et de compétition (champion, podium), séquences du Grand Ratinot (entrée de nuit, gros plan, tour d'honneur, parade, journal : START mène directement au générique) et générique (START le termine à tout moment ; A le termine à la fin, A maintenu fait défiler plus vite). Correction : une frappe en plongeon (un sauvetage) n'est plus jamais un coup parfait ; c'était possible à la fin du plongeon, quand le joueur, déjà au sol, frappe encore. Aux changements de côté, les chaises sont symétriques autour du filet, en simple comme en double : chaque joueur assis est à la même distance du filet (environ 12 pixels), en haut comme en bas ; avant, l'écart pouvait aller du simple au double. En double, les quatre joueurs s'assoient bien : l'un d'eux restait figé debout en pleine course, tourné vers le public.
- **Version 3.73** : retours de jeu sur mini NES. **Coup parfait gagnant** : l'écran ne tremble plus qu'à la frappe (le second tremblement, au point gagné, est supprimé). **Ralenti des balles limites** : l'image figée est bien celle du rebond, et la caméra x 2 montre maintenant la balle à sa place exacte, agrandie deux fois (un disque de 8 pixels) : touchée, elle mord sur la ligne ; dehors ou bonne, on voit l'écart. Avant, elle était recalée pour imiter la vue x 4 et pouvait sembler sur la ligne alors qu'elle ne l'était pas ; la vue x 4 reste à l'échelle réelle, en centimètres. **Balles neuves** : sans ralenti, le changement de balles s'annonce au centre de l'écran (« BALLES NEUVES », « SERVICE PLUS VIF »), comme la balle de match, au lieu d'un message discret en haut. **Raquette levée** : quand le joueur brandit sa raquette après un point (bras levés, ou fin du service et du lob), le haut du tamis n'est plus coupé. **Peau hâlée sur terre battue** : elle avait exactement la couleur du court ; un joueur dont la peau a la couleur du court l'a maintenant un ton plus claire, pour ne plus s'y fondre. **Survol du stade** : deux fois plus vif (le balayage dure un peu plus de 2 secondes au lieu de plus de 4, sans finir au pas), puis le court centré est tenu une seconde. **Balle en l'air plus petite** (pour les grands écrans) : un cran de moins à chaque hauteur, 4, 5 puis 6 pixels au plus haut (avant jusqu'à 7) ; au sol elle garde ses 4 pixels, la taille sur laquelle se jugent les balles limites.
- **Version 3.74** : **fin de match en double sans clignotement** : pendant la course de joie, la marche vers le filet, la poignée de main et le salut à l'arbitre, la balle est cachée, la seconde paire se serre la main un peu en retrait du filet et l'ordre des sprites ne tourne plus ; les quatre joueurs et l'arbitre restent entiers (seuls un drapeau du public ou un confetti peuvent manquer une image). **Compétitions** : au premier tour d'un tournoi du Grand Ratinot ou du MartinWorld Rat Tour, l'image du tournoi (et sa fanfare) s'affiche avant le tableau, et non plus juste avant le match.
- **Version 3.88b** : l'ordinateur qui lit votre service ne l'annonce plus (message « SERVICE LU ! » retiré) ; il se place toujours de votre côté préféré.
- **Version 3.94** : **saison mondiale** à la place du mode Carrière (voir plus haut) : un calendrier de 8 étapes (Open, Masters, Chelem) sur toutes les surfaces, un classement vivant avec les 16 personnages, un rival à rattraper, le bilan de fin de saison et les saisons qui s'enchaînent. **Casquette** plus lisible : sur les images en grand, la visière ressort avec un trait sombre et son ombre sur le visage ; en match, la visière dépasse nettement du front. **Lunettes de soleil** toujours sombres, quelle que soit la couleur des cheveux (affiche, podium, journal).
- **Version 3.93** : **images en grand** : l'accessoire d'un joueur créé (casquette, lunettes noires, bandeau) est dessiné sur son buste de l'affiche du match, sur le joueur agrandi du podium et sur la photo du journal. **Plus de couleurs** : un joueur ou une joueuse créé aux cheveux blonds, gris ou blancs garde sur l'affiche la vraie couleur de ses cheveux (avant, ils devenaient sombres), comme Papi et Margaux ; une silhouette de joueuse aux cheveux clairs a été ajoutée.
- **Version 3.92** : **bandeau de profil** rectifié : de profil (course, chaises), les joueuses n'ont plus de bandeau, comme de face ; une joueuse créée avec l'accessoire BANDEAU le garde de profil. La tête de Margaux prend moins de place dans la mémoire des sprites.
- **Version 3.91** : les **accessoires** des joueurs créés (casquette, lunettes, bandeau) se voient dans toutes les situations : de profil (course, trajet vers les chaises), assis aux chaises, pendant les 4 étapes du plongeon, allongé à la fin du match. Le mode d'emploi explique l'effet du style de JEU (seulement quand l'ordinateur joue ce joueur).
- **Version 3.90** : **créateur de joueur** : nouvel onglet CRÉER UN JOUEUR à l'écran titre (l'atelier : nom de 6 lettres, genre, peau, cheveux, tenue, accessoire, style de jeu ; jusqu'à 8 joueurs gardés). Les joueurs créés se choisissent comme les autres, sur la page des joueurs et, en compétition, sur la page TON JOUEUR, désormais simplifiée (on y choisit son joueur ; la création se fait à l'atelier). Noms de 6 lettres en entier partout (score, bandeau, tableaux, classements). Accessoires dessinés sur la tête : casquette, lunettes noires, bandeau (les joueurs portent déjà un bandeau : la joueuse peut en mettre un). À l'écran titre, l'ordre des onglets devient JOUER, CRÉER UN JOUEUR, SCÉNARIOS, MODE D'EMPLOI, PALMARÈS.
- **Version 3.89** : place libérée dans la cartouche (environ 19 Ko) par une compression plus fine des images, des décors et des tuiles en haute définition ; rien ne change à l'écran. Cette place servira au créateur de joueur et à la saison mondiale.
- **Version 3.88** : nouveau mode **SCÉNARIOS**, à la place de CODE DE REPRISE à l'écran titre (le code reste sur SELECT) : 16 situations de match à renverser (balle de break à sauver, remontada, grande finale à deux sets partout…), chacune avec son adversaire, son lieu, sa surface, son temps, son format et son score de départ ; niveau de l'adversaire au choix, étoiles selon le niveau (1 à 3), gardées dans la cartouche, chaque victoire ouvre le scénario suivant (voir 8 quater). **IA adaptative** : l'ordinateur (NORMAL et plus, en simple) lit désormais votre service, carré par carré : si vous servez toujours du même côté, il se place en retour de ce côté, un peu plus à chaque fois (jusqu'à 7 pixels en NORMAL, 14 en EXPERT et CHAMPION) ; un service dans le corps brouille la piste. S'y ajoutent ce qu'il faisait déjà : placement du côté où vous jouez le plus, lobs contre les volleyeurs, jeu sur votre point faible, tactique selon le score (voir 10. Conseils). Place gagnée en ROM pour tout cela : présentation des tournois du Grand Ratinot plus compacte (même affichage).
- **Version 3.87** : nouveau lieu, le **Ratodrome** : un court dans les égouts de Londres, choisi comme les autres lieux (page du court, compétitions comprises, codes de reprise aussi), en vue à plat et en perspective. Quais de briques où les rats font le public (et l'ola), canal vert, lanternes à gaz vertes qui vacillent, gouttes qui tombent, un rat qui court sur le quai, arbitre rat à monocle, vignette au rat dans le menu ; toujours le même temps (sous terre). Le MartinWorld Rat Tour passe à **8 tournois** : le **London Rat Open** (dur), au Ratodrome, en décembre, avec son image (la sortie d'un égout, le Tower Bridge sous la lune) et sa fanfare, un tango sur la pointe des pattes ; Grand Chelem en 24 matchs. Il est aussi sur la page CHOIX DU TOURNOI. Podium : le vainqueur qui brandit la coupe n'a plus les oreilles collées aux bras levés (comme pour la victoire à genoux et le poing levé). Réglages : l'aide du lieu présente le Ratodrome ; textes d'aide compressés (1,6 Ko de place gagnée pour les prochains ajouts).
- **Version 3.86** : pause (match) : le bandeau fait défiler toutes les 3 secondes le score puis les statistiques du match en cours (premières balles, aces, coups gagnants, fautes, service le plus rapide, vitesses). Palmarès : trois pages de plus après la vitrine : **DERNIERS MATCHS** (les 5 derniers, avec victoire ou défaite, l'adversaire, le score des sets et le lieu) et **ADVERSAIRES 1/2 et 2/2** (pour chaque personnage : son style de jeu, son rang mondial et votre bilan victoires-défaites contre lui, en simple contre la console). Nouveau format de compression des images (environ 11 Ko libérés dans la cartouche pour les prochains ajouts).
- **Version 3.85** : compétition à plusieurs : à chaque passage de main, un écran « JOUEUR 2 » rappelle la manette, le match (« ZOE CONTRE IVAN ») et où il en est (« PREMIER SET » ou « MATCH EN COURS : 1-0 ») ; un bouton lance l'étape. Réglages : **SELECT** remet toutes les options à leur valeur par défaut. Compétition perdue : « BATTU PAR : JADE » et le score des sets du dernier match. Entraînement : le record d'avant reste affiché, et « NOUVEAU RECORD ! » (doré, sous les applaudissements) s'il est battu. Mode d'emploi : la page COMPÉTITIONS présente le rang mondial et le jeu à plusieurs set par set ; son texte est compressé (6 bits par lettre) pour faire de la place.
- **Version 3.84** : mode d'emploi habillé comme les autres écrans : grand titre doré « MODE D'EMPLOI », filets du cadre, titre de la page en or, numéro de page en bas à droite.
- **Version 3.83** : contrôle intégral. Réglages : le libellé « NIVEAU CPU » s'affiche entier dès l'ouverture (il s'affichait « NIVEAU C U »). Entraînement : le bandeau du haut n'est plus coupé à moitié par le bord de l'écran. Fin de compétition perdue : grand titre doré au nom de la compétition et cadre, comme les autres écrans ; le joueur déçu se tient sur le filet du cadre ; « CLASSEMENT FINAL : 15E » n'est plus collé aux deux-points.
- **Version 3.82** : compétition à plusieurs joueurs humains, en 3 ou 5 sets : chacun joue un set de son match contre l'ordinateur, puis la main passe au joueur suivant (« UN BOUTON : JOUEUR 2, À TOI » sur l'écran de fin de set). Chacun reprend ensuite son match au set suivant, au même score et avec ses statistiques ; la page du prochain match indique « MATCH EN COURS : 1-0 ». Deux joueurs humains qui s'affrontent jouent leur match d'une traite ; rien ne change en format 1 set ou rapide.
- **Version 3.81** : en compétition, le niveau de l'adversaire se lit dans son rang mondial, sur la page du prochain match et sur l'affiche (« 42E MONDIAL ») : CHAMPION du 1er au 18e, EXPERT du 19e au 60e, NORMAL du 61e au 150e, FACILE du 151e au 400e ; dans chaque tranche, les meilleurs joueurs sont mieux classés. La fiche indique « CLASSÉ 42E » pour lui et « CHALLENGER » pour vous (hors carrière).
- **Version 3.80** : taille de la balle : elle grossit à 20 puis 40 px de haut mais ne rapetisse que sous 16 et 34 px (plus de balle qui sautille entre deux tailles) ; en perspective, plus petite au fond qu'au premier plan. Caméra x 2 des balles limites plus fluide : la balle avance à chaque image (positions intermédiaires entre les images du ralenti, au lieu d'un saut toutes les 2 ou 4 images) et la caméra démarre et s'arrête en douceur ; image tenue au rebond plus courte. Transitions entre écrans plus rapides : fondus de sortie et d'entrée deux fois plus courts.
- **Version 3.79** : drapeaux des supporters agrandis (16 x 16 pixels au lieu de 8 x 8) : hampe claire, étoffe aux couleurs du joueur, bordée et rayée, qui ondule sur 4 images, décalées d'un drapeau à l'autre. Les drapeaux des deux tribunes sont placés à des hauteurs différentes, pour ne jamais dépasser 6 sprites sur une ligne de l'écran (8 au maximum sur la console) : pas de clignotement.
- **Version 3.78** : écrans FIN DE SET et RÉSULTAT réorganisés : tableau des sets en haut (jeux de chaque set, sets gagnés, minutes par set et total du match), puis les statistiques en deux blocs, SERVICE (aces, doubles fautes, premières balles, services canon, service le plus rapide) et JEU (points gagnés, coups gagnants, fautes directes, fautes provoquées, coups parfaits, balles limites), avec le nom de chaque joueur au-dessus de sa colonne et l'équipe en tête en or. Une seule ligne en bas : le serveur du set suivant, ou en alternance l'échange le plus long et la balle la plus serrée ; touches sous le filet. Seul le vainqueur est montré, à gauche du tableau (et son partenaire à droite en double).
- **Version 3.77c** : en haut des tribunes du stade, **la rambarde reste entière pendant l'ola** : les spectateurs collés à elle lèvent les bras derrière elle.
- **Version 3.77b** : **public du stade redessiné** : spectateurs de profil tournés vers le court, chemises de quatre couleurs réparties au hasard (jamais un personnage à moitié coloré), cheveux noirs, implantation symétrique des deux côtés (hors chaise de l'arbitre), public du fond jusqu'à la rambarde, qui reste entière, et tout le monde dans l'ola. **Abus de raquette et vidéo** : si une contestation est possible, le coup de colère attend la fin de la vidéo et n'a lieu que si la balle est bien faute. **Manettes** : en match, seules les manettes des joueurs humains agissent (scènes, bandeau, ralenti, pause, écrans du set) ; à 2 joueurs, la manette 2 peut mettre la pause et la régler ; dans les menus, les pages du joueur 1 se règlent à la manette 1 seule, celles du joueur 2 à la manette 2 seule ; dans la fenêtre « SELECT : VIDÉO », seule la manette du joueur concerné.
- **Version 3.77** : **public du stade en perspective** : les rangées suivent la rambarde au pixel près, en cinq tailles qui grandissent régulièrement du fond vers le premier plan (dégradé plus progressif) ; l'ola parcourt les tribunes et les grands spectateurs suivent la balle du regard.
- **Version 3.76** : **public du stade en perspective** vu de côté : marches parallèles à la rambarde, spectateurs tournés vers le court (maillots blancs ou noirs, cheveux noirs ou blancs), grands au premier plan et quatre par case vers le fond ; l'ola et le regard qui suit la balle gardent leur animation ; la chaise d'arbitre reste devant la tribune. **Balle des menus jaune** (titre et réglages). **Séquence d'ouverture** : plus de gouttes de sueur sur le gros plan de panique (elles passaient pour de petits rats).
- **Version 3.75** : **joueurs redessinés** (même taille, mêmes couleurs) : tête arrondie avec oreilles et bandeau, chevelure pleine vue de dos, yeux et mèche vus de face, polo aux épaules plus larges et à la taille plus fine, short avec l'écart entre les jambes, jupe évasée, bras de 2 pixels, chaussettes et baskets à semelle claire ; la course de profil suit le même style. **Contestation** : pendant « SELECT : VIDÉO », START refuse la vidéo, l'appel reste et le jeu reprend aussitôt (sans ouvrir la pause). **Plongeon en 4 étapes** : envol, vol jambes tendues à l'horizontale, réception à plat ventre (jambes au sol), appui sur la main pour se relever, puis un genou à terre ; les étapes sont chargées pendant l'échange dans deux jeux de tuiles utilisés en alternance (un seul plongeur à la fois ; au club nudiste et au ralenti, une image fixe). **Yeux** : plus de mèche sur le front, les deux yeux restent nets au podium agrandi. **Balle lourde** : renvoyer un coup parfait sans le jouer soi-même en coup parfait donne un retour moins précis, environ 12 % moins rapide et un peu plus court (l'ordinateur la subit moins en EXPERT et en CHAMPION). **Annonces centrées** : un « ! » final compte pour une demi-case, « AMORTIE ! » ou « ACE ! » ne penchent plus à gauche. **Zoom x 4 dans un angle** : la ligne perpendiculaire la plus proche est dessinée aussi, à la même échelle, et les deux lignes s'arrêtent l'une sur l'autre comme sur un vrai court. **Noms fixes** : pendant le match, le nom de l'équipe 1 reste en haut à gauche et celui de l'équipe 2 en haut à droite, même après les changements de côté. **Manette 2** : en mode 2 JOUEURS, la page de choix du joueur 2 se règle et se valide à la manette 2 (START de la manette 1 valide toujours toutes les pages) ; en compétition, la page TON JOUEUR du joueur 2 ne répond qu'à la manette 2.
- **Version 3.71, version finale** : l'onglet SEQUENCES quitte le menu titre, remplacé par CODE DE REPRISE (les séquences restent accessibles en appuyant sur START de la manette 2 au titre). Survol du stade : le court et le filet sont centrés à l'écran. Parade en bus : plus de bande sombre derrière le public, silhouettes sombres sous des vitrines éclairées. Tour d'honneur : une vraie ola qui suit le champion autour du stade, les spectateurs se lèvent bras en l'air à son passage. **Équilibrage de l'ordinateur** (mesuré sur une trentaine de matchs simulés) : NORMAL vise plus juste et se détache nettement de FACILE ; EXPERT reste patient et précis dans les longs échanges (avant, un joueur qui renvoyait tout au centre le battait facilement, ses fautes étant des balles trop croisées) ; le style régulier ne domine plus les autres à niveau égal. FACILE et CHAMPION ne changent pas. Au retour des séquences cachées, le curseur du titre revient sur JOUER. Relecture de tous les écrans : textes recentrés (reprise, présentation, fin de compétition), « NOUVEAU DEFI REUSSI ! » ne mord plus sur le filet doré. **Frappe parfaite** plus tranchante mais plus rare : un peu plus rapide (+44 % au lieu de +37,5 %), plus profonde (6 pixels plus près de la ligne de fond, sans jamais la dépasser), plus croisée quand on la dirige (4 pixels de la ligne de côté au lieu de 8) ; la zone « à côté du corps » est plus étroite (8 pixels au lieu de 10 : environ 20 % de coups parfaits en moins) et l'ordinateur en réussit un peu moins (EXPERT et CHAMPION : 1 chance sur 8 au lieu de 1 sur 6,4). **Tremblement de l'écran** au coup parfait : tout l'écran bouge d'un bloc (court, joueurs, balle, ombres, textes ; avant, seul le court bougeait), un peu plus fort (3 pixels au lieu de 2) et plus longtemps (4 images au lieu de 3) ; si le coup parfait est gagnant, l'écran tremble à nouveau, plus fort (jusqu'à 4 pixels, 8 images), quand le point est annoncé. Nouvelle option TREMBLEMENT (page OPTIONS, OUI par défaut) pour le couper. **Fond des menus** : sa couleur (terre battue, gazon, bleu ou rouge) change de nouveau d'un allumage à l'autre ; depuis l'arrivée de l'ouverture, elle restait toujours terre battue. Elle dépend maintenant de l'instant où l'on appuie sur START pendant l'ouverture. **Les rats à l'honneur** : une tête de rat en filigrane dans la grande balle de l'écran des réglages et dans la balle de l'écran titre ; le Grand Martinot devient **le Grand Ratinot** et le Martinworld Tour **le MartinWorld Rat Tour** (« MW RAT TOUR » là où la place manque : menus, palmarès, bus de la parade, article du journal) ; la coupe a des oreilles de rat à la place des anses, des yeux, une truffe et une queue enroulée au pied (dans la bande-annonce, la coupe brandie a les oreilles). **Parade** : façades aux couleurs plus douces ; la chaussée est grise comme la rue de l'ouverture (avant, bleu nuit), le bus garde ses couleurs, ses pneus sont cerclés de noir ; l'impériale est sombre (avant, le bleu du ciel), avec des passagers blonds, et le champion s'y détache en entier au-dessus de la rambarde. Les ficelles des ballons et les mâts des drapeaux sont noirs. Les vitres du bus sont jaunes, éclairées de l'intérieur. La balle de l'écran titre n'a plus ses coutures blanches (elles faisaient deux parenthèses). **Bus de la parade** redessiné d'après un vrai bus de tournée à impériale : l'avant de l'étage est couvert (toit rouge, vitres éclairées, passagers assis) et l'arrière se relève en un dosseret arrondi, le nom de la compétition est peint en jaune pâle à même la carrosserie, grandes vitres rectangulaires, porte vitrée au milieu, deux phares ronds et calandre à barreaux. Les ballons et les étincelles des feux d'artifice de la parade sont rouges. Roues noires, doubles portes arrière vitrées, rambarde en tube à barreaux à la hauteur du rehaussement arrière ; les vitres, le nom et les marquages de la rue prennent le jaune doré du public, ce qui garde la rue parfaitement immobile quand le bus rebondit (avant, le bas du public semblait monter et descendre avec lui). Le champion se tient derrière la rambarde : la main courante et les barreaux passent devant son buste. Présentation du match : une ligne vide sépare les conditions du rappel des touches et de « A : JOUER » ; « COURT MARGAUX » n'est plus coupé (« COURT MARGAU ») ; « CLASSEMENT 1ER » au lieu de « 1E » (aussi pour le rang de carrière). Parade de nouveau à pleine vitesse (les sprites du bus posés en assembleur). Mode d'emploi : la balle faute renvoyée est expliquée plus clairement (« pour le geste : le point est fini ») et la page du score présente le changement de balles (après 7 jeux, puis tous les 9). L'amortie haute (smash amorti) a le même son de frappe que l'amortie. Le plan de la ramasseuse n'apparaît plus qu'aux changements de balles.
- **Version 3.70, finitions** : avant le service, le serveur fait rebondir la balle un nombre de fois variable ; le curseur des menus pulse doucement ; l'écran des résultats apparaît ligne par ligne, avec un petit clic ; fondu entre les pages de sélection. L'arbitre n'a plus de bulles au-dessus de la tête (le public sursaute toujours). Quand on a choisi un tournoi, sa musique continue sur les pages suivantes (court, présentation). Ola de la présentation de la coupe (survol du stade) revue : la vague fait le tour des tribunes (gauche, droite, puis le haut), les spectateurs se lèvent bras en l'air. Contrôle de tous les lieux : public du stade sans rayures ni trous, plus de trou noir derrière la chaise dans la salle, bord du club naturiste continu, lignes roses visibles sur les courts clairs de Margaux-les-Neiges. Correction : les colonnes des résultats ne sont plus décalées d'un cran vers la droite.
- **Séquence d'ouverture « Londres 1903 »** (cartouche à part, dist/intro_londres.nes, avant son intégration au jeu) : la bonne société se promène, l'orage éclate, les rats envahissent les rues (gros plan sur une dame et un monsieur terrorisés), Bruno Martinot sort de la boutique RAQUETTES (« il va falloir tous les smasher ! »), on se moque de lui, il envoie trois rats dans la lune, tout Londres pille la boutique et smashe les rats, Bruno est porté en triomphe puis fait chevalier par la reine Elisabeth II, et le tournoi Royal Martinot est créé. START passe la séquence.
- **Version 3.69** : rien ne change à l'écran ; la cartouche est réorganisée : les images en haute définition et les affiches des tournois sont mieux compressées (environ 26 Ko de gagnés) et la place libre est répartie entre les banques, pour laisser de la marge aux prochaines évolutions.
- **Version 3.69, frappe parfaite** : l'arrêt sur image de l'impact (3 images) se voit mieux : la balle devient blanche et l'écran tremble.
- **Version 3.69, affiches des tournois** : les 7 images ont été revues une par une. Open d'Augustralie : ciel en dégradé, pont symétrique entre ses deux pylônes, eau calme qui scintille, coques de l'Opéra arrondies sur un socle à gradins. Debogarros : la tour Eiffel se détache sur tout le ciel (plus de rectangle de nuit autour, plus de taches à son pied), horizon rose plus doux qui va jusqu'au sol. Martinbledon : le nuage ne cache plus le drapeau, la grande roue ne mord plus sur le Parlement. US Opaul : la statue est posée sur l'eau (plus de trou à côté du socle). Rio de Bruneiro : la colline touche la mer, verdure qui suit le pied du Pain de Sucre, Christ blanc au sommet du Corcovado, palmiers sur les collines, mer calme. Margaux-les-Neiges : les flocons ne tombent plus sur le texte. Deborcy Masters : trois projecteurs distincts, portes ouvertes éclairées, la Seine reflète chaque entrée.
- **Version 3.69, marque au sol** : la marque noire d'une balle près d'une ligne (option MARQUE) montre maintenant exactement ce que montrent les zooms x 2 et x 4 : elle mord sur la ligne quand la balle la touche, sinon elle s'arrête à la même distance de la ligne (au moins un pixel d'écart). Avant, sur la ligne de fond, une balle dehors de quelques centimètres ou de 30 cm laissait sa marque au même endroit, et une balle qui touchait la ligne voyait sa marque glisser jusqu'à 3 pixels.
- **Version 3.69, défaite à genoux** : plus de taches blanches sur les bras (image recadrée : le bas du polo tombe sur une limite des blocs de couleur).
