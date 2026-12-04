# Outils de mesure et d'équivalence (3.12, 3.14)

Ces scripts servent à prouver qu'une réécriture (C vers assembleur) donne le même résultat au bit près que l'ancienne version. Ils servent aussi à mesurer la fluidité.

Ils tournent avec Node, depuis ce dossier. Ils utilisent l'émulateur des tests (`../../tests/emu.mjs`). Pour les exemples ci-dessous :
- `ref` est une ROM de référence ;
- `ref.dbg` et `ref.lbl` sont placés à côté de cette ROM.

## Préparer les symboles

- **`mksyms.py`** : symboles et banques, lus dans le fichier `.dbg`, écrits dans `syms.json`. Ce fichier sert à `bench.mjs` (option `prof=1`).
  - Variables d'environnement : `DBG` (fichier `.dbg` à lire), `OUT` (fichier de sortie).

## Mesurer la fluidité

- **`bench.mjs`** : match de l'ordinateur. Il donne :
  - les images sautées pendant l'échange ;
  - les cycles par image (frappe, échange, autre) ;
  - avec `prof=1`, un profil par fonction et les appels entre banques.
  - Paramètres :
    - `dbl` : double ;
    - `view` : perspective ;
    - `surf` : surface ;
    - `n` : nombre d'images ;
    - `show=N` : profil des N premières images sautées ;
    - `pcf=f f0= f1=` : instructions de la fonction f, entre les images f0 et f1.

## Prouver l'équivalence

- **`fcall.mjs`** : appel direct d'une fonction de la ROM (`bootMatch`, `fcall`). C'est la base des tests sur toutes les entrées :
  - `t_launch.mjs`, `t_rs.mjs`, `t_rand.mjs`, `t_iabs.mjs`, `t_ch.mjs` ;
  - `t_mf.mjs` : `mulfrac`, `bounce_fix`.
  - `t_audio.mjs` (3.44) : bruitages, écritures APU et variables.
  - `t_gfx.mjs` (3.45) : fonctions d'affichage de gfx_a.s. Écritures vers le PPU et le mappeur, variables modifiées (par leur nom), zone de travail, pile du C ; les relais vers la banque 29 sont arrêtés à l'entrée de la fonction appelée (banque, A, X comparés). `node t_gfx.mjs ref.nes new.nes [appels]`.
- **`cap.mjs`** : capture l'état complet (RAM, RAM de cartouche, registres) à l'entrée d'une fonction, en match.
  - `bank=` filtre la banque. Une autre banque peut avoir du code à la même adresse.
- **`replay.mjs`** : rejoue les captures sur la ROM de référence et sur la nouvelle, puis compare toutes les variables nommées.
  - La mémoire est transposée par symboles.
  - Le tampon des sprites est comparé en entier.
  - Paramètres :
    - `skip=` : variables temporaires à ignorer ;
    - `pre=f prebank=b` : fonction appelée d'abord sur la nouvelle ROM ;
    - `cnt=v` : compte les sorties où la variable v vaut 1.
- **`tsnap.mjs`** : état complet à l'entrée de trames logiques données (`t=1200,3000`), comparé entre deux ROM.
  - Les trames sont comptées en appels à `match_tick` de la banque 0.

## Observer les animations

- **`pseq.mjs`** : suite des poses d'un joueur (`p=`).
  - `^` : relevé.
  - `v` : abaissé.
  - `<` : élan de la tête.
- **`sheet.mjs`** : planche d'images recadrées autour d'un joueur, au format PNG.

## Équilibrage (3.16)

- **`lvsim.mjs`** : l'ordinateur au niveau `a` contre l'ordinateur au niveau `b`, sur `m` matchs.
  - Les matchs se jouent en format rapide, en alternant les côtés et les surfaces.
  - Le script donne les matchs et les points gagnés, et la longueur moyenne des échanges.
  - Mesures de la 3.16 (part des points du niveau le plus faible) :

    | Face-à-face | Points du plus faible |
    |---|---|
    | FACILE contre NORMAL | 38 % |
    | NORMAL contre EXPERT | 24 % |
    | EXPERT contre CHAMPION | 33 % |

## Fins de points (3.45, 3.46)

- **`errsim.mjs`** : niveau `a` contre niveau `b`, `m` matchs : fautes directes, coups gagnants, frappes par échange, fautes pour 100 frappes.
- **`endsim.mjs`** : même face-à-face ; chaque point est classé en coup gagnant, faute provoquée (le fautif frappait en difficulté) ou faute directe ; `base=a,b,c,d` : écart de base de chaque niveau (ai_spread), pour compter les fautes tirées au hasard.

## Point faible (3.47)

- **`weaksim.mjs`** : `wk=bh` (revers faible), `wk=fh` (coup droit faible) ou `wk=none` ; niveau `lv`, `m` matchs : part des frappes du joueur 0 jouées en revers.
  - Mesure 3.47 (Expert, 6 matchs) : 49,5 % sans point faible, 62,4 % revers faible, 36,7 % coup droit faible.
