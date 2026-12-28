#!/usr/bin/env python3
"""Royal Martinot — textes d'aide des réglages (version 2.58) : deux lignes
de 28 caractères au plus, en bas de l'écran RÉGLAGES, pour la ligne choisie
(et sa valeur). Sortie : src/assets_help.c (banque 14)."""
import os
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# option -> liste de paires (une par valeur) ou une seule paire (toutes valeurs)
H = {
 'START': [("LANCE LA PARTIE AVEC CES", "RÉGLAGES. SELECT : DÉFAUTS.")],
 'MODE': [("VOUS CONTRE L'ORDINATEUR,", "EN DOUBLE : PARTENAIRE CPU."),
          ("DEUX AMIS : L'UN CONTRE", "L'AUTRE, OU ENSEMBLE."),
          ("TOURNOI, POULES, SAISON ET", "GRAND RATINOT, RAT TOUR."),
          ("DES COMPÉTITIONS QUI", "COMPTENT : POINTS, QUALITÉS."),
          ("EXERCICES POUR PROGRESSER :", "FRAPPES, SERVICE, VOLÉE..."),
          ("L'ORDINATEUR JOUE SEUL.", "A OU START REND LA MAIN.")],
 'TYPE': [("UN JOUEUR DE CHAQUE CÔTÉ.", ""),
          ("DEUX CONTRE DEUX : LES", "COULOIRS SONT EN JEU.")],
 'P': None,      # joueurs : style (calculé)
 'LEVEL': [("ADVERSAIRE LENT, QUI FAIT", "DES FAUTES : POUR DÉBUTER."),
           ("ADVERSAIRE SOLIDE ET", "ÉQUILIBRÉ."),
           ("ADVERSAIRE RAPIDE ET PRÉCIS,", "TRÈS PEU DE FAUTES."),
           ("LE NIVEAU DES CHAMPIONS :", "IL ATTEINT PRESQUE TOUT.")],
 'SURF': [("REBOND HAUT, BALLE LENTE :", "ON GLISSE SUR LA TERRE."),
          ("REBOND BAS, BALLE QUI FUSE :", "AVANTAGE AU SERVICE-VOLÉE."),
          ("LE COMPROMIS : NI LENT,", "NI RAPIDE."),
          ("RAPIDE ET ASSEZ BAS.", ""),
          ("SABLE : BALLE TRÈS LENTE,", "REBOND TRÈS HAUT."),
          ("BALLE AU RAS DU SOL : LES", "JOUEURS GLISSENT !")],
 'ENV': [("TRIBUNES PLEINES, GRANDE", "AMBIANCE."),
         ("COURT EN PLEIN AIR, ENTOURÉ", "D'ARBRES."),
         ("COURT COUVERT : JAMAIS", "DE PLUIE."),
         ("LE CLUB NUDISTE : LE BONUS", "DÉBLOQUÉ."),
         ("COURT ROSE, COEURS, FLEURS", "ET ÉTOILES."),
         ("MURS DE PIERRE, BANNIÈRES", "ROYALES ET TORCHES."),
         ("ARBRES AUX COULEURS DE", "L'AUTOMNE."),
         ("LES ÉGOUTS DE LONDRES ET", "UN PUBLIC DE RATS !")],   # (3.87) Ratodrome
 'COND': [("EN PLEIN JOUR.", ""),
          ("MATCH EN NOCTURNE,", "DÉCOR ASSOMBRI."),
          ("GOUTTES, REBONDS PLUS BAS,", "BALLE QUI GLISSE."),
          ("LE SOLEIL SE COUCHE AU FIL", "DES JEUX, PUIS PROJECTEURS.")],
 'FMT': [("UN SET GAGNANT :", "UN MATCH COURT."),
         ("DEUX SETS GAGNANTS.", ""),
         ("TROIS SETS GAGNANTS :", "LE GRAND FORMAT."),
         ("SETS DE 4 JEUX :", "UN MATCH EXPRESS.")],
 'CAREER': [("LA COMPÉTITION NE COMPTE", "PAS POUR LA CARRIÈRE."),
            ("POINTS, CLASSEMENT ET", "QUALITÉS (VOIR PALMARÈS).")],
 'REPLAY': [("PAS DE RALENTI.", ""),
            ("RALENTI TÉLÉ : GROS PLAN DU", "COUP, ZOOM SUR LE REBOND."),
            ("RALENTI AVEC ZOOM SUR LE", "REBOND, SANS GROS PLAN.")],
 'COMP': [("", "")],     # (explication en 4 lignes, banque 5)
 'CSIZE': [("TOURNOI À 4 JOUEURS :", "DEMI-FINALE ET FINALE."),
           ("TOURNOI À 8 JOUEURS :", "QUART, DEMI ET FINALE.")],
 'CPROG': [("TOUS LES ADVERSAIRES ONT", "LE NIVEAU CHOISI."),
           ("ADVERSAIRES DE PLUS EN PLUS", "FORTS À CHAQUE TOUR.")],
 'CVAR': [("LA MÊME SURFACE À CHAQUE", "TOUR."),
          ("UNE SURFACE DIFFÉRENTE À", "CHAQUE TOUR.")],
 'EX': [("20 BALLES : 1 POINT DANS LE", "COURT, 2 DANS L'ÉTOILE."),
        ("BALLES ALTERNÉES DANS LES", "DEUX COINS : COUREZ !"),
        ("LA PLUS LONGUE SÉRIE SANS", "FAUTE (JUSQU'À 50)."),
        ("SEULE LA ZONE DÉSIGNÉE", "RAPPORTE DES POINTS."),
        ("VOUS ÊTES AU FILET : BALLES", "TENDUES À VOLLEYER."),
        ("20 SERVICES : BONUS À", "L'EXTÉRIEUR OU AU T."),
        ("ÉCHANGES CONTRE UN JOUEUR", "IMMOBILE, RENVOI AU CENTRE."),
        ("CHOISISSEZ CÔTÉ, VITESSE,", "EFFET ET NOMBRE DE BALLES."),
        ("LEÇON GUIDÉE : FRAPPER,", "AMORTIE, LOB, VISER, SERVIR."),
        ("BALLES VARIÉES : FRAPPEZ-LES", "À CÔTÉ DU CORPS, SANS COURIR")],
 'SIDE': [("LES BALLES ARRIVENT SUR", "VOTRE COUP DROIT."),
          ("LES BALLES ARRIVENT SUR", "VOTRE REVERS."),
          ("UNE BALLE EN COUP DROIT,", "UNE EN REVERS."),
          ("COUP DROIT OU REVERS,", "AU HASARD.")],
 'SPEED': [("VITESSE DES BALLES", "ENVOYÉES.")],
 'SPIN': [("EFFET DES BALLES ENVOYÉES :", "LIFTÉ, COUPÉ OU LOB.")],
 'COUNT': [("NOMBRE DE BALLES DE", "L'EXERCICE.")],
 'CPART': [("JOUEURS HUMAINS : 1 ET 3 À", "LA MANETTE 1, 2 ET 4 À LA 2.")],
 'GSPEED': [("75 % : POUR DÉBUTER. UNE", "CROIX MONTRE LE REBOND."),
            ("VITESSE NORMALE.", ""),
            ("125 % : POUR LES EXPERTS.", "")],
 'SOUND': [("MUSIQUE DES MENUS ET", "BRUITAGES."),
           ("BRUITAGES SEULS, SANS", "MUSIQUE."),
           ("SILENCE COMPLET.", "")],
 'FATIG': [("LES JOUEURS NE SE FATIGUENT", "JAMAIS."),
           ("APRÈS 10 FRAPPES, LES", "JOUEURS RALENTISSENT.")],
 'VIEW': [("LA VUE D'ORIGINE, VUE", "DU DESSUS."),
          ("LE COURT SE RESSERRE AU", "FOND, VU DES GRADINS.")],
'MARK': [("PAS DE MARQUE AU SOL.", ""),
          ("BALLE PRÈS D'UNE LIGNE : SA", "MARQUE RESTE AU SOL.")],
 'VERSUS': [("FACE À FACE, EN SIMPLE OU", "EN DOUBLE (PARTENAIRES CPU)."),
            ("DANS LA MÊME ÉQUIPE, EN", "DOUBLE CONTRE 2 CPU.")],
 'OPTS': [("RALENTIS, VITESSE, FATIGUE,", "VUE, CÔTÉ, MARQUE, SON...")],
 'BACK': [("RETOUR AUX RÉGLAGES", "(OU B).")],
 'INCID': [("COLÈRES, RETARDS AU SERVICE", "ET INTERRUPTIONS DE PLUIE."),
           ("NI COLÈRE, NI PÉNALITÉ DE", "TEMPS, NI INTERRUPTION.")],
 'CAM': [("CHACUN CHANGE DE MOITIÉ.", ""),
         ("VOUS RESTEZ TOUJOURS EN BAS.", "")],
 'PLACE': [("PAS DE REPÈRE DE PLACEMENT.", ""),
           ("UNE MARQUE AU SOL MONTRE OÙ", "VOUS PLACER POUR LA BALLE.")],
 'ERASE': [("PALMARÈS, RECORDS, SAISON,", "SCÉNARIOS, JOUEUR CRÉÉ...")],   # (3.94f)
 'SHAKE': [("ÉCRAN QUI TREMBLE AU", "COUP PARFAIT."),
           ("ÉCRAN IMMOBILE.", "")],
 'FAST': [("ENTRÉE, POIGNÉE DE MAIN ET", "SALUTS DES JOUEURS."),   # (4.00)
          ("SÉQUENCES PASSÉES : ON", "ENCHAÎNE LES MATCHS.")],
}
ORDER = ['START', 'MODE', 'TYPE', 'P', 'P', 'LEVEL', 'SURF', 'ENV', 'COND', 'FMT', 'REPLAY', 'COMP',
         'CSIZE', 'CPROG', 'CVAR', 'EX', 'SIDE', 'SPEED', 'SPIN', 'COUNT', 'CPART', 'GSPEED', 'SOUND', 'FATIG', 'VIEW', 'CAREER', 'MARK', 'VERSUS', 'OPTS', 'BACK', 'INCID', 'CAM', 'PLACE', 'SHAKE', 'ERASE', 'FAST']
STYLE = [("BON PARTOUT, SANS FAIBLESSE.",), ("LONGS ÉCHANGES DU FOND.",), ("FRAPPES FORTES ET LOURDES.",),
         ("SERVICE-VOLÉE : MONTE VITE.",), ("DÉFEND, ATTEND LA FAUTE.",), ("PREND LA BALLE TÔT, ATTAQUE.",),
         ("LOBS ET AMORTIES.",), ("VISE LES LIGNES, PRÉCIS.",), ("VARIE TOUT : AMORTIES, LOBS.",)]
OK = set(" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,:!?'-/()%+<>ÉÈÊÀÂÇÎÔÙ")   # (3.72 : « ; » est devenu À ; lettres accentuées)
strs, idx = [], []
def add(t):
    assert len(t) <= 28 and set(t) <= OK, t
    strs.append(t)
first = []      # indice de la 1re paire de chaque option
nval = []
for o in ORDER:
    if o == 'P':
        first.append(255); nval.append(0); continue
    first.append(len(strs) // 2); nval.append(len(H[o]))
    for a, b in H[o]:
        add(a); add(b)
style0 = len(strs)
for (a,) in STYLE:
    add(a)
# (3.87) compression par paires (BPE) : les textes n'ont que des octets 32-90
# (accents ramenés à la lettre de base, comme tools/accents.py) ; les codes
# 128-255 valent chacun deux octets (eux-mêmes des codes, sur MAXD niveaux)
ACC = {'É': 'E', 'È': 'E', 'Ê': 'E', 'Ë': 'E', 'À': 'A', 'Â': 'A', 'Ç': 'C', 'Î': 'I', 'Ï': 'I',
       'Ô': 'O', 'Ù': 'U', 'Û': 'U', 'Ü': 'U'}
def plain(t):
    return bytes(ord(ACC.get(c, c)) for c in t)
seqs = [list(plain(t)) for t in strs]
pairs, depth = [], {c: 0 for c in range(256)}
MAXD = 6
while len(pairs) < 128:
    cnt = {}
    for q in seqs:
        for a, b in zip(q, q[1:]):
            if max(depth[a], depth[b]) < MAXD:
                cnt[(a, b)] = cnt.get((a, b), 0) + 1
    if not cnt:
        break
    (a, b), n = max(cnt.items(), key=lambda kv: kv[1])
    if n < 3:
        break
    code = 128 + len(pairs)
    pairs.append((a, b)); depth[code] = max(depth[a], depth[b]) + 1
    for k, q in enumerate(seqs):
        r, i = [], 0
        while i < len(q):
            if i + 1 < len(q) and q[i] == a and q[i + 1] == b:
                r.append(code); i += 2
            else:
                r.append(q[i]); i += 1
        seqs[k] = r
blob = []
for q in seqs:
    blob += q + [0]
def carr(name, v, typ='u8'):
    out = ['static const %s %s[%d] = {' % (typ, name, len(v))]
    for i in range(0, len(v), 20):
        out.append('    ' + ', '.join(map(str, v[i:i + 20])) + ',')
    return out + ['};']
L = ['/* Fichier généré par tools/gen_help.py — ne pas modifier. */',
     '/* Aide des réglages : deux lignes pour la ligne choisie (banque 14). */', '',
     '#include "runtime.h"', '#include "gfx.h"', '#include "comp.h"', 'STYLE_NAME_COPY;   /* (3.87) */', '',
     '#pragma bss-name ("WBSS")      /* (RAM de cartouche, variables locales comprises : la RAM interne est pleine) */', 'u8 help_o, help_v;           /* ligne (option) et valeur à expliquer */',
     'static u8 help_st[%d];        /* (3.87) pile du décodage des paires */' % (MAXD + 2), '',
     '/* (3.47) chaînes à la suite, terminées par 0 ; (3.87) compressées par',
     '   paires : un code c >= 128 vaut help_pa[c - 128] puis help_pb[c - 128] */']
L += carr('help_b', blob)
L += carr('help_pa', [a for a, b in pairs]) + carr('help_pb', [b for a, b in pairs])
L += ['/* départ d\'une chaîne sur 8 : au plus 7 chaînes à passer (menu fluide) */']
L += carr('help_k', [sum(len(q) + 1 for q in seqs[:i]) for i in range(0, len(seqs), 8)], 'u16')
L += ['/* chaîne n, décompressée dans comp_l1 à partir de i ; rend la nouvelle position */',
      'static u8 __fastcall__ hs(register u8 n, u8 i)',
      '{',
      '    register const u8 *p = help_b + help_k[n >> 3];',
      '    register u8 c, s;',
      '    n &= 7;',
      '    /* (pas de « while (*p++) ; » : cc65 en tirait une boucle qui sautait le test) */',
      '    while (n) { if (!*p) --n; ++p; }',
      '    while ((c = *p++) != 0) {',
      '        s = 0;',
      '        for (;;) {',
      '            if (c & 0x80) { help_st[s++] = help_pb[c & 0x7F]; c = help_pa[c & 0x7F]; continue; }',
      '            comp_l1[i++] = c;',
      '            if (!s) break;',
      '            c = help_st[--s];',
      '        }',
      '    }',
      '    return i;',
      '}']
L += ['static const u8 help_first[%d] = { %s };' % (len(first), ', '.join(map(str, first))),
      'static const u8 help_n[%d] = { %s };' % (len(nval), ', '.join(map(str, nval))), '',
      '/* remplit comp_l1 (28 caractères) avec la ligne r (0, 1) de l\'aide */',
      'u8 __fastcall__ menu_help(u8 r)',
      '{',
      '    register const char *u;     /* (variables en page zéro : aucune RAM fixe) */',
      '    register u8 i, k;',
      '    u = ""; i = 0; k = help_first[help_o];',
      '    if (k == 255) {             /* joueur : son style */',
      '        if (r == 0) { u = "STYLE : "; while (*u) comp_l1[i++] = *u++; u = style_name[char_style[help_v]]; }',
      '        else i = hs((u8)(%d + char_style[help_v]), 0);' % style0,
      '    } else {',
      '        if (help_n[help_o] > 1) k += help_v;',
      '        i = hs((u8)(k * 2 + r), 0);',
      '    }',
      '    while (*u && i < 28) comp_l1[i++] = *u++;',
      '    while (i && comp_l1[i - 1] == \' \') --i;     /* (noms de surface complétés d\'espaces) */',
      '    while (i < 28) comp_l1[i++] = \' \';',
      '    comp_l1[28] = 0;',
      '    return 0;',
      '}', '']
open(os.path.join(ROOT, 'src', 'assets_help.c'), 'w').write('\n'.join(L))
print('aide : %d lignes, %d octets de texte' % (len(strs), sum(len(t) + 1 for t in strs)))
