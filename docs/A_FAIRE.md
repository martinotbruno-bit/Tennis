# Chantiers en attente

Demandes notées pour une prochaine version, pas encore faites.

- **START passe la demande de contrôle vidéo.** Après une balle annoncée
  dehors, le message « DEHORS / SELECT : VIDÉO » laisse 3,75 s au joueur pour
  contester (`src/chal.c`, `ms_timer = 255`). Appuyer sur START doit fermer
  cette fenêtre tout de suite et reprendre le jeu, sans contestation.
- **Décors plus riches** (en discussion) : texture de la surface du court,
  tribunes et abords. Limite : 255 tuiles sur 256 prises en vue à plat, 3 à
  29 places libres selon le lieu en perspective.
- **Lignes en perspective adoucies** : refusé pour la 3.74. Le code est prêt
  dans `tools/gen_assets.py` (`PERSP_SOFT`, à 0) ; il faudrait libérer
  74 octets dans la banque de l'intro (PRG11).
