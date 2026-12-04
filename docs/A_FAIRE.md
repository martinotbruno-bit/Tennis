# À faire (prochaines étapes)

Les points 1 à 14 ci-dessous, décidés après la 3.46b, sont réalisés dans la
3.47 (détails et mesures : docs/TECHNIQUE.md). La section « Plus tard » reste
à décider.

## Version 3.47 : points 1 à 14 (réalisés)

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

8. **Effets de balle plus lisibles** (~2 h).
   - L'ombre et la trajectoire montrent mieux le lift (rebond haut) et le slice (balle qui fuse, rebond bas).
   - L'ordinateur sait mieux contrer chacun (recul sur le lift, flexion sur le slice).

9. **Montée au filet de l'ordinateur derrière un bon coup** (~1 h).
   - Après un coup profond ou qui met l'adversaire en difficulté, il suit au filet.
   - Pas de bouton pour le joueur : rien ne change dans les commandes.

10. **Personnalités plus marquées** (~2 h, plus les simulations d'équilibrage).
    - Profils plus nets à partir des styles existants : cogneur de fond de court, attaquant service-volée, défenseur qui renvoie tout.
    - Chaque adversaire de compétition a un vrai plan de jeu à contrer.
    - Vérifier par simulations que la difficulté de chaque niveau ne change pas.

11. **Pression du score** (~1 h).
    - Renforcer la tactique selon le score : sur balle de break ou de set, l'ordinateur (surtout en Expert) sert plus prudemment et fait moins de fautes directes.

12. **Records détaillés au palmarès** (~1 h).
    - Plus long échange, plus longue série de points gagnés, plus d'aces dans un match, etc., avec le match où chacun a été battu (adversaire, lieu).
    - Vérifier la place en mémoire de sauvegarde.

13. **Reprise rapide** (~45 min).
    - Depuis l'écran titre, continuer directement le dernier match ou la dernière compétition (la sauvegarde en cours de match existe déjà).

14. **Option COTE FIXE** (demandée pendant la 3.47, réalisée).
    - En match contre l'ordinateur, l'équipe humaine reste en bas tout le match ; aux changements de côté, l'arbitre et les chaises passent de l'autre côté du filet (la caméra change de coin).

## Plus tard (non décidé)

- ROM de test pour la vraie console : menu caché qui enchaîne les cas de docs/VERIFICATION_CONSOLE.md.
- Autres idées proposées, non retenues pour l'instant : amorti contre amorti, vent, défis du jour, rivalités en carrière, commentaire en bandeau, ralenti multi-angles, configuration des boutons.
- Version Super Nintendo (« Royal Martinot 2 ») : plan à chiffrer.
