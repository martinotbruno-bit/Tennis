#!/usr/bin/env python3
"""Royal Martinot — lettres accentuées des textes (3.72).

Les sources C peuvent écrire les textes en UTF-8 (« RÉGLAGES ») ; la police
n'a pas de lettres accentuées (en majuscules, l'accent se perd : choix de la
version définitive). Avant cc65, chaque lettre accentuée devient sa lettre
de base. Les commentaires sont convertis aussi, sans effet.

usage : accents.py entrée.c sortie.c"""
import sys
ACCENTS = {'É': 'E', 'È': 'E', 'Ê': 'E', 'Ë': 'E', 'À': 'A', 'Â': 'A', 'Ç': 'C', 'Î': 'I', 'Ï': 'I',
           'Ô': 'O', 'Ù': 'U', 'Û': 'U', 'Ü': 'U'}
src = open(sys.argv[1], encoding='utf-8').read()
for k, v in ACCENTS.items():
    src = src.replace(k, v)
open(sys.argv[2], 'w', encoding='utf-8').write(src)
