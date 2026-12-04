# À faire (prochaines étapes)

Liste des changements décidés mais pas encore réalisés.

## Prochaine étape

- **Juge de ligne : erreur ramenée à 14 cm** (décidé après la 3.46b).
  - Aujourd'hui, `chal_judge_f` (src/chalj.c) teste la distance à la ligne en pixels entiers (`x - l <= 1`). Il peut donc annoncer DEHORS à tort une balle bonne tombée jusqu'à 2 pixels réels de la ligne, soit environ 28 cm.
  - À faire : ne se tromper que sur une balle bonne à moins d'un pixel réel (14 cm), comme prévu à l'origine, en jugeant sur la position exacte en 1/64 px (bx, by après bounce_fix).
  - Mettre à jour les commentaires de src/chal.c : erreur à moins de 14 cm, fenêtre SELECT de 3,75 s (et non 1,5 s).
  - Mettre à jour le manuel, la documentation technique et le rapport ; ajouter un test.
  - La vidéo de la contestation garde son zoom dans tous les cas (3.46b).
