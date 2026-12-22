# Royal Martinot

*Grand Slam Prestige Platinum Diamond Edition* — par Bruno Martinot (anciennement « Pixel Open »).

Jeu de tennis 8 bits original pour **NES / Famicom** (NTSC et PAL), sur cartouche **MMC3 de 512 Ko** :
- simple et double, jusqu'à 4 joueurs humains ;
- 21 personnages aux styles et aux caractères différents (dont Margaux, Max, Lola, Papi et Titou), IA à 4 niveaux qui s'adapte au score et au joueur ;
- 6 surfaces (terre battue, gazon, dur, moquette, plage, glace), 7 lieux (stade, club, salle, court Margaux, château, parc, et le club nudiste « Les Bronzés » à débloquer) ;
- jour, nuit (aux torches au château), pluie et crépuscule ; vue de dessus ou en perspective ;
- compétitions en simple ou en double : tournoi, poules, championnat, saison, personnalisé, le Grand Ratinot et le MartinWorld Rat Tour ; mode Carrière, codes de reprise, levée de coupe et podium ;
- un arbitre vivant : silence demandé au public, retard au service sanctionné, coups de colère (raquette fracassée, avertissement puis point de pénalité), interruption pour la pluie avec bâche, juge de ligne faillible et contestation à la vidéo (tous ces incidents peuvent être coupés) ;
- ralentis, gros plans des coups décisifs, zoom sur les balles limites, « coup du set », statistiques télé au changement de côté ;
- service canon, frappe parfaite, smash sauté, plongeon, glissades, coups gagnants annoncés ;
- palmarès avec défis, records et vitrine des trophées ; joueur personnalisé et bibliothèque de profils ;
- 9 exercices d'entraînement dont un tutoriel, mode d'emploi illustré intégré.

![Aperçu](docs/img/apercu.png)

## Jouer

ROM prête à lancer : [`dist/royal_martinot.nes`](dist/royal_martinot.nes) (iNES, mapper 4 / MMC3, 512 Ko de programme, 8 Ko de CHR-RAM, 8 Ko de RAM sauvegardée). Elle se lance dans un émulateur NES, ou sur console avec une cartouche flash compatible MMC3 (TGROM).

Commandes de base :
- **Croix** : se déplacer ;
- **A** (maintenir puis relâcher) : frappe liftée ;
- **B** : coupé ;
- **+ HAUT/BAS** : frappe à plat, croisé court, lob, amortie ;
- **START** : pause ; passe aussi les cinématiques.

Tout est expliqué dans le **mode d'emploi** du jeu (écran titre) et dans le [manuel](docs/MANUEL.md).

## Documentation

- [Cahier des charges du jeu, version 3.34](docs/CAHIER_DES_CHARGES_3.34.md) : spécification du jeu tel qu'il est livré
- [Cahier des charges d'origine](docs/CAHIER_DES_CHARGES_ORIGINE.md) (novembre 2026)
- [Manuel du joueur](docs/MANUEL.md), avec l'historique des versions
- [Documentation technique](docs/TECHNIQUE.md) : cartouche, banques, mémoire, physique, IA, compétitions, codes, optimisations
- [Rapport de réalisation](docs/RAPPORT.md) : conformité au CDC, tests, limitations
- [Vérification sur vraie console](docs/VERIFICATION_CONSOLE.md) : liste à cocher, pas à pas

## Compiler et tester

Outils : `cc65` 2.19, `python3` (avec Pillow), `make` ; pour les tests, `gcc` et `node` ≥ 18.

```sh
make          # build/royal_martinot.nes (+ occupation de chaque banque)
make test     # règles + codes (natif) et la suite complète sur émulateur (jsnes)
make test-only T=pluie,colère   # seulement les sections dont le nom contient l'un de ces mots
```

La compilation est reproductible : deux compilations propres donnent la même ROM (empreinte SHA-256 dans le [rapport](docs/RAPPORT.md)).

## Organisation

```
src/        code du jeu (C cc65 + assembleur 6502), modules répartis dans 31 banques MMC3 de 16 Ko
intro/      séquence d'ouverture « Londres 1903 » (sources, générateurs, cartes mémoire) : intégrée au jeu, et ROM seule dist/intro_londres.nes
tools/      générateurs (graphismes, musique, voix, aides), contrôles (textes, contrastes), occupation mémoire ; tools/equiv : banc d'équivalence
assets/     police et décors générés (tiles.chr) ; les aperçus preview_*.png sont produits à la compilation (non suivis)
cfg/        carte mémoire ld65 (MMC3, mmc3.cfg)
tests/      tests unitaires (règles, codes), suite sur émulateur (plus de 600 vérifications), bancs de mesure (bench.sh)
docs/       manuel, cahiers des charges, documentation technique, rapport, vérification console ; docs/img : captures
dist/       ROM finales : royal_martinot.nes (le jeu), intro_londres.nes (l'ouverture seule)
```

## État

Version 3.73 (retours de jeu sur mini NES, après la version définitive 3.72) : tout le contenu du cahier des charges est réalisé et testé en émulation (jsnes, et FCEUX pour les effets sensibles), et le jeu a été joué sur vraie console. L'historique des versions est à la fin du [manuel](docs/MANUEL.md).
