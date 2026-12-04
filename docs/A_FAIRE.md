# À faire (prochaines étapes)

Liste des changements décidés mais pas encore réalisés. À faire lors de la
prochaine modification du jeu (décidé après la 3.46b), dans cet ordre de
priorité.

## Prochaine version : points 1 à 7

1. **Statistiques de fin de match : coups gagnants, fautes provoquées, fautes directes** (~1 h).
   - Même classement que tools/equiv/endsim.mjs : coup gagnant (balle non touchée) ; faute provoquée (le fautif frappait en difficulté : plongeon, balle collée ou en extension, en course, balle reçue rapide) ; faute directe (bien placé).
   - À afficher sur l'écran des résultats, comme à la télévision.

2. **Exercice d'entraînement « placement »** (~1 h 30).
   - Balles variées ; il faut frapper la balle à côté du corps (5 à 14 px) et sans courir.
   - Score de placement affiché, comme le pourcentage de coups parfaits.

3. **L'ordinateur vise le point faible du joueur** (~1 h, plus les simulations d'équilibrage).
   - Il repère le côté (coup droit ou revers) où le joueur fait le plus de fautes et y joue davantage, surtout en Expert.
   - Il retient déjà les montées au filet et le côté où le joueur joue.
   - Vérifier par simulations (lvsim, endsim) que la difficulté de chaque niveau ne change pas.

4. **Repère de placement en match, en option** (~1 h 30).
   - Petite marque au sol : où se placer pour la balle qui arrive (même calcul que le point de frappe prévu).
   - Option désactivable, comme le repère d'atterrissage en vitesse lente.
   - Mesurer la fluidité en double : peu de marge.

5. **Redonner de la marge au double** (~2 h).
   - Passer en assembleur une partie de ai_update (environ 1 000 cycles par image).
   - Vérifier l'équivalence au bit près (tools/equiv).
   - Objectif : terre battue en double en perspective vers 0,7 % d'images rattrapées (1,0 à 1,1 % en 3.46b, limite 1,2 %).

6. **Tests de contestation indépendants de la graine** (~30 min).
   - Avec certaines graines (SEED=2), le match ne donne qu'une contestation au lieu des deux attendues : jouer un match de plus dans ce cas.

7. **Juge de ligne : erreur ramenée à 14 cm** (~45 min).
   - Aujourd'hui, `chal_judge_f` (src/chalj.c) teste la distance à la ligne en pixels entiers (`x - l <= 1`). Il peut donc annoncer DEHORS à tort une balle bonne tombée jusqu'à 2 pixels réels de la ligne, soit environ 28 cm.
   - À faire : ne se tromper que sur une balle bonne à moins d'un pixel réel (14 cm), comme prévu à l'origine, en jugeant sur la position exacte en 1/64 px (bx, by après bounce_fix).
   - Mettre à jour les commentaires de src/chal.c : erreur à moins de 14 cm, fenêtre SELECT de 3,75 s (et non 1,5 s).
   - Mettre à jour le manuel, la documentation technique et le rapport ; ajouter un test.
   - La vidéo de la contestation garde son zoom dans tous les cas (3.46b).

## Plus tard (non décidé)

- ROM de test pour la vraie console : menu caché qui enchaîne les cas de docs/VERIFICATION_CONSOLE.md.
- Version Super Nintendo (« Royal Martinot 2 ») : plan à chiffrer.
