#!/usr/bin/env python3
"""Royal Martinot — habillage des menus (version 2.57) : variante surlignée de
la police et ornements dorés, chargés en CHR-RAM (tuiles du décor $60-$A7,
libres pendant les menus) par menuart.c.

  $60-$9F : police surlignée (le texte, couleur 3, passe en couleur 2 ;
            l'ombre reste en couleur 1), pour la ligne choisie d'un menu ;
  $A0-$A7 : filet doré en relief, ornement en losange, extrémités, étoile.

Sortie : src/assets_menu.c (banque 8) et assets/preview_menu.png."""
import os
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
chr_ = open(os.path.join(ROOT, 'assets', 'tiles.chr'), 'rb').read()

# police surlignée : couleur 3 (plans 0 et 1) -> couleur 2 (plan 1 seul)
font2 = bytearray()
for t in range(0x20, 0x60):
    p0 = chr_[t * 16:t * 16 + 8]
    p1 = chr_[t * 16 + 8:t * 16 + 16]
    font2 += bytes(a & ~b & 255 for a, b in zip(p0, p1)) + bytes(p1)


def tile(rows):
    """8 chaînes de 8 caractères '0'-'3' -> 16 octets"""
    p0, p1 = [], []
    for r in rows:
        v0 = v1 = 0
        for ch in r:
            c = int(ch)
            v0 = (v0 << 1) | (c & 1)
            v1 = (v1 << 1) | (c >> 1)
        p0.append(v0); p1.append(v1)
    return bytes(p0 + p1)


DECO = [
    # $A0 filet doré en relief : reflet (2), or (3), ombre (1)
    ["00000000", "00000000", "00000000", "22222222", "33333333", "11111111", "00000000", "00000000"],
    # $A1 losange au milieu du filet
    ["00000000", "00033000", "00322300", "23333332", "33333333", "11333311", "00133100", "00011000"],
    # $A2 extrémité gauche (pointe)
    ["00000000", "00000000", "00000000", "00000222", "00233333", "00001111", "00000000", "00000000"],
    # $A3 extrémité droite
    ["00000000", "00000000", "00000000", "22200000", "33333200", "11110000", "00000000", "00000000"],
    # $A4 étoile (ornement de coin)
    ["00030000", "00030000", "02333200", "33333330", "01333100", "00313000", "03101300", "01000100"],
    # $A5 petit point doré (séparateur)
    ["00000000", "00000000", "00000000", "00023000", "00033100", "00011000", "00000000", "00000000"],
    # $A6 barre de sélection : bas souligné (reflet)
    ["00000000", "00000000", "00000000", "00000000", "00000000", "00000000", "22222222", "00000000"],
    # $A7 case pleine (or)
    ["33333333"] * 8,
]
deco = b''.join(tile(r) for r in DECO)

# accolades des groupes de lignes des réglages ($AE-$B1) : or (2) et ombre (1), en marge gauche
GRP = [
    ["00000000", "00000000", "00000000", "00002222", "00002111", "00002100", "00002100", "00002100"],   # début
    ["00002100"] * 8,                                                                                   # milieu
    ["00002100", "00002100", "00002100", "00002222", "00001111", "00000000", "00000000", "00000000"],   # fin
    ["00000000", "00000000", "00000000", "00022222", "00011111", "00000000", "00000000", "00000000"],   # ligne seule
]
grp = b''.join(tile(r) for r in GRP)

# traits du tableau des tournois ($A8-$AD) : or (2) et ombre (1)
BRK = [
    ["00000000", "00000000", "00000000", "22222222", "11111111", "00000000", "00000000", "00000000"],   # horizontal
    ["00000000", "00000000", "00000000", "22221000", "11121000", "00021000", "00021000", "00021000"],   # coin (gauche, bas)
    ["00021000"] * 8,                                                                                   # vertical
    ["00021000", "00021000", "00021000", "22222222", "11111111", "00000000", "00000000", "00000000"],   # jonction (haut, gauche, droite)
    ["00021000", "00021000", "00021000", "22221000", "11111000", "00000000", "00000000", "00000000"],   # coin (gauche, haut)
    ["00021000", "00021000", "00021000", "00022222", "00021111", "00021000", "00021000", "00021000"],   # départ (verticale, droite)
]
brk = b''.join(tile(r) for r in BRK)


# lettres doublées des titres : 4 tuiles par caractère (haut-gauche,
# haut-droite, bas-gauche, bas-droite), pour ' - 0-9 A-Z
BIG_CHARS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ" + '"$&;[\\]^_'   # (3.72 : lettres accentuées É È Ê À Â Ç Î Ô Ù, aux places de la police ;
                                                    #  plus de chiffres ni de ' -, absents des titres)
big = bytearray()
for ch in BIG_CHARS:
    t = ord(ch) * 16
    pl = [chr_[t:t + 8], chr_[t + 8:t + 16]]
    for b in range(4):
        half = 0 if (b & 1) else 4
        top = 4 if (b & 2) else 0
        for i in range(2):
            for r in range(8):
                v = pl[i][top + (r >> 1)]
                v = (v >> 4) if half else (v & 15)
                o = 0
                if v & 8: o |= 0xC0
                if v & 4: o |= 0x30
                if v & 2: o |= 0x0C
                if v & 1: o |= 0x03
                big.append(o)

# attributs des écrans : rangées 0-3 en or (palette 3) ; configuration :
# libellés (colonnes 0-15) palette 1, valeurs palette 2 jusqu'à la rangée 21 ;
# rangées du filet du bas (2 rangées) en or ; le reste en palette 0
def attrs(kind, row):
    out = []
    for ay in range(8):
        for ax in range(8):
            v = 0
            for q in range(4):
                by, bx = ay * 2 + (q >> 1), ax * 2 + (q & 1)
                p = 0
                if by < 2: p = 3
                elif row and by == row >> 1: p = 3
                elif kind == 1 and by < 11: p = 1 if bx < 8 else 2
                v |= p << (q * 2)
            out.append(v)
    return bytes(out)
ATTR = [(0, 24), (1, 22)]


def arr(name, data):
    lines = ['const unsigned char %s[%d] = {' % (name, len(data))]
    for i in range(0, len(data), 16):
        lines.append('  ' + ','.join('0x%02X' % v for v in data[i:i + 16]) + ',')
    lines.append('};')
    return lines


L = ['/* Fichier généré par tools/gen_menu.py — ne pas modifier. */',
     '/* Habillage des menus : police surlignée ($60-$9F), ornements dorés ($A0-$A7), traits du tableau ($A8-$AD), accolades ($AE-$B1), attributs, banque 13. */', '']
L += ['#pragma rodata-name(push, "RODATA27")   /* (3.29) police en banque 27 (MENU_FONT_BANK) : place pour les revers en banque 13 */'] + arr('menu_font2', font2) + ['#pragma rodata-name(pop)', ''] + arr('menu_deco', deco) + [''] + arr('menu_grp', grp) + [''] + arr('menu_brk', brk) + ['']
L += arr('menu_attr', b''.join(attrs(k, r) for k, r in ATTR)) + ['']

# court en perspective de l'écran titre (version 2.58) : lignes blanches
# (couleur 3) sur le fond vert, sans filet (il passait sous la balle comme un trait), rangées 8 à 13 ; la grosse
# balle se pose devant. Tuiles à partir de $60 (police surlignée, inutile
# sur l'écran titre) ; carte de 6 x 32 tuiles.
from PIL import ImageDraw
CW, CH = 256, 48
cim = Image.new('L', (CW, CH), 0)
cd = ImageDraw.Draw(cim)
YF, YN = 2, 46
def cx(u, y):
    t = (y - YF) / (YN - YF)
    return 128 + u * (34 + (102 - 34) * t)
def cy(z, a=0.55):
    return YF + (YN - YF) * (z * (1 + a)) / (1 + a * z)
for u in (-1, 1, -0.78, 0.78):
    cd.line([(cx(u, YF), YF), (cx(u, YN), YN)], fill=3)
for y in (YF, YN):
    cd.line([(cx(-1, y), y), (cx(1, y), y)], fill=3)
for z in (0.25, 0.75):
    cd.line([(cx(-0.78, cy(z)), cy(z)), (cx(0.78, cy(z)), cy(z))], fill=3)
cd.line([(cx(0, cy(0.25)), cy(0.25)), (cx(0, cy(0.75)), cy(0.75))], fill=3)
cpx = cim.load()
court_t, court_map = [], []
for ty in range(6):
    for tx in range(32):
        rows = [''.join(str(cpx[tx * 8 + x, ty * 8 + y]) for x in range(8)) for y in range(8)]
        if all(r == '00000000' for r in rows):
            court_map.append(0)
            continue
        t = tile(rows)
        if t not in court_t:
            court_t.append(t)
        court_map.append(0x60 + court_t.index(t))
assert len(court_t) <= 64, len(court_t)
L += arr('menu_court_chr', b''.join(court_t)) + ['']
L += arr('menu_court_map', bytes(court_map)) + ['']

open(os.path.join(ROOT, 'src', 'assets_menu.c'), 'w').write('\n'.join(L))
# caractères des lettres doublées : lus directement par menuart.c (banque 8)
open(os.path.join(ROOT, 'src', 'assets_menu8.c'), 'w').write('\n'.join([
    '/* Fichier généré par tools/gen_menu.py — ne pas modifier. */', '',
    'const char menu_bigchars[] = "%s";' % ''.join(c if c.isalnum() else '\\%03o' % ord(c) for c in BIG_CHARS), '']))
# lettres doublées : banque 12 (place libre)
L2 = ['/* Fichier généré par tools/gen_menu.py — ne pas modifier. */',
      '/* Lettres doublées des titres des menus (4 tuiles par caractère), banque 12. */', '']
L2 += arr('menu_big', big) + ['']
open(os.path.join(ROOT, 'src', 'assets_menu12.c'), 'w').write('\n'.join(L2))
# (3.19) la longueur en constante de compilation : title_court est en
# banque 29, et menu_court_len (banque 8) se lisait depuis une autre banque :
# octet de la banque 29 à la même adresse, court de l'écran titre effacé
open(os.path.join(ROOT, 'src', 'assets_menu.h'), 'w').write(
    '/* Fichier généré par tools/gen_menu.py — ne pas modifier. */\n#define MENU_COURT_LEN %d   /* octets des tuiles du court de l\'écran titre, lisible de toutes les banques */\n' % (len(court_t) * 16))

# aperçu : texte normal et surligné, ornements
PAL = {0: (0, 30, 116), 1: (0, 0, 0), 2: (236, 238, 236), 3: (228, 196, 144)}
GOLD = {0: (0, 30, 116), 1: (120, 60, 0), 2: (228, 196, 144), 3: (212, 136, 32)}
im = Image.new('RGB', (8 * 16, 8 * 6), PAL[0])
px = im.load()


def put(t, data, x0, y0, pal):
    for y in range(8):
        for x in range(8):
            c = ((data[t * 16 + y] >> (7 - x)) & 1) | (((data[t * 16 + 8 + y] >> (7 - x)) & 1) << 1)
            if c:
                px[x0 + x, y0 + y] = pal[c]


for i, ch in enumerate('CONFIGURATION'):
    put(ord(ch), chr_, 8 * i, 0, {1: (0, 0, 0), 2: (255, 255, 255), 3: (168, 204, 236)})
    put(ord(ch) - 0x20, font2, 8 * i, 10, {1: (0, 0, 0), 2: (255, 255, 255), 3: (168, 204, 236)})
for i in range(8):
    put(i, deco, 8 * i, 24, GOLD)
im.resize((im.width * 4, im.height * 4), Image.NEAREST).save(os.path.join(ROOT, 'assets', 'preview_menu.png'))
print('menu : police surlignée %d octets, ornements %d octets' % (len(font2), len(deco)))
