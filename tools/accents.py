#!/usr/bin/env python3
"""Royal Martinot — lettres accentuées des textes (3.72).

Les sources C écrivent les textes en UTF-8 (« RÉGLAGES ») ; la police n'a
que les codes 0x20-0x5F, et les lettres accentuées y prennent les places de
signes jamais écrits (tools/gen_assets.py, ACCENTS). Avant cc65, chaque
lettre accentuée devient l'échappement octal de sa place (\\042 : pas de
chiffre hexadécimal qui suivrait). Les commentaires sont convertis aussi,
sans effet.

usage : accents.py entrée.c sortie.c"""
import sys
ACCENTS = {'É': '"', 'È': '$', 'Ê': '&', 'À': ';', 'Â': '[', 'Ç': '\\', 'Î': ']', 'Ô': '^', 'Ù': '_'}
src = open(sys.argv[1], encoding='utf-8').read()
for k, v in ACCENTS.items():
    src = src.replace(k, '\\%03o' % ord(v))
open(sys.argv[2], 'w', encoding='utf-8').write(src)
