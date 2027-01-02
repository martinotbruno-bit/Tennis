#!/usr/bin/env python3
"""Royal Martinot — texte des pages du mode d'emploi (3.85), codé sur 6 bits
(banque 4 pleine) : 18 lignes de 18 caractères au plus par page (colonnes 2
à 19 ; à droite, le mini-court). Code 0 : fin de ligne ; 1 à 63 : caractère
(table mt_chr). Chaque page commence sur un octet (table mt_pg).
Sortie : src/assets_mantext.inc (inclus par src/susp.s, banque 4)."""
import os
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ACC = {'É': 'E', 'È': 'E', 'Ê': 'E', 'Ë': 'E', 'À': 'A', 'Â': 'A', 'Ç': 'C', 'Î': 'I', 'Ï': 'I',
       'Ô': 'O', 'Ù': 'U', 'Û': 'U', 'Ü': 'U'}   # (comme tools/accents.py : la police n'a pas d'accents)

PAGES = [
  # 1 COMMANDES
  ['CROIX : BOUGER', '', 'A : COUP LIFTÉ', 'B : COUP COUPÉ', '', 'MAINTENIR LE', 'BOUTON ARME LE', 'COUP : PLUS FORT', 'AU LÂCHER.', '', 'LA FRAPPE PART', 'SEULE QUAND LA', 'BALLE ARRIVE À', 'PORTÉE.', '', 'START : PAUSE', 'RALENTI, VUE,', 'QUITTER, STATS.'],
  # 2 LES COUPS
  ['A + HAUT :', '  FRAPPE À PLAT', 'A + BAS :', '  CROISÉ COURT', 'B + HAUT : LOB', 'B + BAS : AMORTIE', '', 'HAUT = VERS', "L'ADVERSAIRE.", '', 'GAUCHE/DROITE :', 'VERS CETTE LIGNE', '(CROISÉ OU LONG', 'DE LIGNE SELON', 'TA PLACE).', 'SANS DIRECTION :', 'VERS LE CENTRE.', ''],
  # 3 VOLÉE ET SMASH
  ['AVANT LE REBOND :', 'VOLÉE.', 'BALLE HAUTE :', 'SMASH.', 'TRÈS HAUTE, PRÈS', 'DU FILET : SMASH', 'SAUTÉ.', '', 'COUP PARFAIT :', 'BALLE À CÔTÉ DU', 'CORPS, BOUTON', 'LÂCHÉ JUSTE AVANT', "L'IMPACT.", '', 'TROP FORT VERS', 'LES LIGNES :', 'RISQUE DE FAUTE.', ''],
  # 4 LE SERVICE
  ['GAUCHE/DROITE :', 'SE PLACER.', 'A OU B : LANCER.', 'AU SOMMET :', 'A : PUISSANT', 'B : COUPÉ, FIABLE.', 'PILE AU SOMMET :', 'SERVICE CANON !', '', "À L'IMPACT :", 'GAUCHE/DROITE :', 'EXTÉRIEUR OU T.', 'HAUT : LONG,', 'BAS : COURT.', '', 'SANS FRAPPE : LA', 'BALLE RETOMBE.', ''],
  # 5 FAUTES ET LET
  ['2 FAUTES DE', 'SERVICE : DOUBLE', 'FAUTE, LE POINT', 'EST PERDU.', '', 'SERVICE TOUCHANT', 'LE FILET PUIS LE', 'CARRÉ : LET, À', 'REMETTRE.', '', 'UNE BALLE FAUTE', 'SE RENVOIE SI LE', 'COUP EST ARMÉ,', 'POUR LE GESTE :', 'LE POINT EST FINI.', '', 'SELECT APRÈS UN', 'DEHORS : VIDÉO.'],
  # 6 LE SCORE
  ['0 15 30 40 JEU', '40-40 : ÉGALITÉ,', 'PUIS AVANTAGE :', "2 POINTS D'ÉCART.", '', 'SET : 6 JEUX,', "2 D'ÉCART.", 'À 6-6 : JEU', 'DÉCISIF EN 7.', '', 'BALLES NEUVES', 'APRÈS 7 JEUX,', 'PUIS TOUS LES 9 :', 'SERVICE PLUS VIF.', '', 'FORMATS : 1, 3', 'OU 5 SETS, OU', 'RAPIDE (4 JEUX).'],
  # 7 LE MATCH
  ['CHANGEMENT DE CÔTÉ', 'AUX JEUX IMPAIRS :', 'PAUSE ET STATS', '(A : PAGE SUIV.).', 'RALENTIS : NON,', 'OUI OU SIMPLE.', '* SERVEUR', '@ SET GAGNÉ', '', 'APRÈS LE POINT,', 'COLLÉ AU FILET', 'FACE À LUI, A OU', "B FRAPPE L'AUTRE", 'JOUEUR : COUP DE', 'RAQUETTE ! VOUS', 'ÊTES DISQUALIFIÉ,', 'LE MATCH EST', 'PERDU.'],   # (3.98 : coup de raquette à l'adversaire, dq.s)
  # 8 LE DOUBLE
  ['4 JOUEURS. LES', 'COULOIRS COMPTENT', 'SAUF AU SERVICE.', '', 'LES PARTENAIRES', 'SERVENT À TOUR', 'DE RÔLE.', '', 'PARTENAIRE : CPU', 'OU MANETTE 2.', '', 'LE PARTENAIRE CPU', 'COUVRE SA MOITIÉ', 'DU COURT.', '', 'EN COMPÉTITION', 'AUSSI.', ''],
  # 9 MODES DE JEU
  ['1 JOUEUR / CPU,', '2 JOUEURS,', 'COMPÉTITIONS,', 'SAISON MONDIALE,', 'ENTRAÎNEMENT,', 'DÉMO. AU TITRE :', 'SCÉNARIOS, CRÉER', 'UN JOUEUR.', '', 'LIEUX : STADE,', 'CLUB, SALLE, PARC', 'CHÂTEAU, MARGAUX,', 'RATODROME, BONUS.', '', 'SURFACES : TERRE,', 'GAZON, DUR,', 'MOQUETTE, PLAGE,', 'GLACE.'],   # (3.98 : onglets SCÉNARIOS et CRÉER UN JOUEUR)
  # 10 CONDITIONS
  ['JOUR, NUIT SOUS', 'LES PROJECTEURS.', '', 'PLUIE : COURT', 'GLISSANT.', '', 'CRÉPUSCULE : LE', 'SOLEIL SE COUCHE', 'AU FIL DU MATCH,', 'UN PLAN DU', 'SOLEIL À CHAQUE', 'CHANGEMENT DE', 'LUMIÈRE.', '', 'VITESSE DU JEU,', 'FATIGUE ET SON :', 'DANS LES MENUS.', ''],
  # 11 COMPÉTITIONS
  ['TOURNOI, POULES,', 'CHAMPIONNAT,', 'PERSONNALISÉ,', 'GRAND RATINOT (4)', 'MARTINWORLD (8).', 'EN DOUBLE AUSSI.', 'UN TITRE OUVRE', 'UN LIEU BONUS.', '', 'RANG MONDIAL :', 'NIVEAU DU RIVAL.', '', 'À PLUSIEURS : UN', 'SET CHACUN SON', 'TOUR CONTRE CPU.', 'MATCH EN COURS :', 'REPRIS AU RETOUR.', ''],
  # 12 CODES, PALMARÈS
  ['AVANT CHAQUE', 'MATCH, UN CODE', 'DE 13 SIGNES :', 'NOTEZ-LE.', 'TITRE, SELECT :', 'CODE DE REPRISE.', 'HAUT/BAS : SIGNE', 'GAUCHE/DROITE :', 'POSITION.', 'START : VALIDER.', '', 'LE PALMARÈS GARDE', 'STATISTIQUES,', 'TITRES, RECORDS,', 'DERNIERS MATCHS', 'ET ADVERSAIRES.', '', ''],
  # 13 CONSEILS
  ['PLACEZ-VOUS À', 'CÔTÉ DE LA BALLE,', 'PAS DESSUS.', 'ARMEZ TÔT SUR LES', 'BALLES LENTES.', '', 'VOLLEYEUR : LOB.', 'JOUEUR AU FOND :', 'AMORTIE.', '', 'GAZON, GLACE :', 'BALLE RAPIDE,', 'MONTEZ AU FILET.', 'TERRE, PLAGE :', 'JEU DE FOND.', '', "L'IA S'ADAPTE À", 'VOS HABITUDES.'],
]

def main():
    txt = [[''.join(ACC.get(c, c) for c in l) for l in p] for p in PAGES]
    assert len(txt) == 13 and all(len(p) == 18 for p in txt)
    for p in txt:
        for l in p: assert len(l) <= 18, 'plus de 18 caractères : ' + l
    chars = sorted(set(c for p in txt for l in p for c in l))
    assert len(chars) <= 63, len(chars)
    code = {c: i + 1 for i, c in enumerate(chars)}
    out = ['; généré par tools/gen_mantext.py : ne pas modifier', 'mt_chr: .byte 0, ' + ', '.join('$%02X' % ord(c) for c in chars)]
    blobs = []
    for p in txt:
        bits = ''
        for l in p:
            for c in l: bits += format(code[c], '06b')
            bits += '000000'
        bits += '0' * (-len(bits) % 8)
        blobs.append(bytes(int(bits[i:i + 8], 2) for i in range(0, len(bits), 8)))
    out.append('mt_pg:  .word ' + ', '.join('mt_p%d' % k for k in range(13)))
    total = 0
    for k, b in enumerate(blobs):
        total += len(b)
        out.append('mt_p%d:' % k)
        for i in range(0, len(b), 16): out.append('        .byte ' + ', '.join('$%02X' % v for v in b[i:i + 16]))
    open(os.path.join(ROOT, 'src', 'assets_mantext.inc'), 'w', encoding='utf-8').write('\n'.join(out) + '\n')
    print('mode d\'emploi : %d caractères, %d octets codés' % (sum(len(l) + 1 for p in txt for l in p), total))

main()
