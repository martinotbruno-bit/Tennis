#!/usr/bin/env python3
"""Royal Martinot — balle de tennis en fond de l'écran des réglages (2.96).

Grande balle en bas à droite, coupée par le bord de l'écran, tramée (matrice
de Bayer 4 x 4 ; 12 %, bord sombre à 50 % côté ombre ; en 3.71, tête de rat
en filigrane à 44 %, le relief par case est retiré) dans la couleur 1 des palettes du menu (noir :
la seule plus sombre que le fond, et commune à toutes les palettes du texte),
coutures en arcs « ) ( » laissées dans la couleur du fond. Une tuile par case
de l'écran (rangées 3 à 29) ; les lettres du menu masquent la balle dans
leur case, et le code remplace les espaces du texte par la tuile de la balle.

Tuiles rangées dans des places libres pendant l'écran des réglages : logo
de l'écran titre ($CE-$FB), traits et accolades ($A5-$B1), puis tuiles vides de la police (caractères jamais
écrits) ; tout est rechargé en quittant l'écran (bg_dirty = 1).

Écrit src/assets_mball.h (lu par extra2.c)."""
import math, os
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CX, CY, R = 176, 150, 96
SEAM_W = 0.035
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]
ROW0, ROW1 = 3, 30
# (2.96 : aussi les traits dorés retirés $A0-$A3, et « # », « @ », « = »
# et leurs versions surlignées, jamais écrits sur cet écran : mode
# d'emploi, intro et générique seulement)
SLOTS = (list(range(0xCE, 0xFC)) + list(range(0xA5, 0xB2)) + list(range(0xA0, 0xA4)) +
         [0x23, 0x40, 0x3D, 0x60, 0x63, 0x80, 0x7D, 0x2A, 0x6A, 0x3F, 0x7F] +   # (3.72 : « * » et « ? », jamais écrits ici, à la place de $CA-$CD : le titre RÉGLAGES a 7 lettres distinctes)
           # (3.72 : plus les places " $ & ; [ \ ] ^ _, lettres accentuées, ni leurs versions surlignées)
         list(range(0x05, 0x20)) + [0xFC, 0xFD, 0xFE, 0xFF])
# (3.71) tuiles du décor du match ($05-$1F) et vides ($FC-$FF), jamais
# affichées sur cet écran : place pour la tête de rat

# (3.71) tête de rat en filigrane sur toute la balle, de face : trame plus
# dense dans la silhouette, plus claire dans les yeux, l'intérieur des
# oreilles et le nez ; le relief de la balle, qui brouillait le dessin, est
# retiré (trame claire uniforme)
def ell(x, y, cx, cy, rx, ry):
    return ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 < 1
def rat(x, y):
    """densité de la trame au point (x, y) de la balle"""
    x, y = (x & ~3) + 2, (y & ~3) + 2                   # blocs de 4 x 4 (période de la trame) : cases du bord en commun
    u, v = abs(x - CX), y - CY
    if ell(u, v, 46, -50, 24, 24):                     # oreilles
        return 0.12 if ell(u, v, 46, -48, 13, 13) else 0.44
    if ell(u, v, 0, -10, 54, 40) or ell(u, v, 0, 24, 26, 46):   # crâne et museau
        if ell(u, v, 22, -12, 8, 10) or ell(u, v, 0, 66, 8, 5):
            return 0.06                                 # yeux, nez
        return 0.44
    for (a0, b0, a1, b1) in ((24, 44, 60, 34), (26, 52, 64, 52), (24, 60, 58, 70)):
        t = max(0.0, min(1.0, ((u - a0) * (a1 - a0) + (v - b0) * (b1 - b0)) / ((a1 - a0) ** 2 + (b1 - b0) ** 2)))
        if math.hypot(u - a0 - t * (a1 - a0), v - b0 - t * (b1 - b0)) < 1.6:
            return 0.44                                 # moustaches
    return 0.12
def pix(x, y):
    dens = rat(x, y)
    dx, dy = (x - CX) / R, (y - CY) / R
    r2 = dx * dx + dy * dy
    if r2 >= 1:
        return 0
    if r2 > 0.92 and dx + dy > 0.7:      # bord sombre côté ombre (en bas à droite ; 3.72 : plus étroit, 105 tuiles au plus)
        dens = 0.5
    for sgn in (-1, 1):
        if abs(math.hypot(dx - sgn * 1.35, dy) - 1.0) < SEAM_W:
            return 0
    return 1 if BAYER[y % 4][x % 4] < dens * 16 else 0

tiles, tmap, grid = [], {}, []
for cy in range(ROW0, ROW1):
    row = []
    for cx in range(32):
        t = tuple(pix(cx * 8 + i, cy * 8 + j) for j in range(8) for i in range(8))
        if not any(t):
            row.append(0); continue
        if t not in tmap:
            assert len(tiles) < len(SLOTS), 'plus de place pour les tuiles de la balle'
            tmap[t] = SLOTS[len(tiles)]
            tiles.append(t)
        row.append(tmap[t])
    grid.append(row)

def chr_bytes(t):
    lo = [sum(t[j * 8 + i] << (7 - i) for i in range(8)) for j in range(8)]
    return lo                      # couleur 1 : plan bas seulement (le plan haut, nul, est écrit par extra2.c)

out = ['/* Fichier généré par tools/gen_menuball.py — ne pas modifier. */',
       '/* Balle de tennis en fond de l\'écran des réglages (extra2.c). */',
       '#define MB_ROW0 %d' % ROW0, '#define MB_ROWS %d' % (ROW1 - ROW0), '#define MB_NT %d' % len(tiles)]
out.append('static const u8 mb_id[MB_NT] = { %s };' % ', '.join('0x%02X' % SLOTS[i] for i in range(len(tiles))))
data = []
for t in tiles: data += chr_bytes(t)
out.append('static const u8 mb_chr[%d] = {' % len(data))
for i in range(0, len(data), 16):
    out.append('    ' + ', '.join('0x%02X' % v for v in data[i:i + 16]) + ',')
out.append('};')
# carte : par rangée, première colonne non vide, nombre de cases, puis les tuiles
mp, first = [], []
for row in grid:
    nz = [i for i, v in enumerate(row) if v]
    if not nz:
        mp += [0, 0]; continue
    a, b = nz[0], nz[-1] + 1
    mp += [a, b - a] + row[a:b]
offs, o = [], 0
for row in grid:
    offs.append(o); o += 2 + (mp[o + 1])
out.append('static const u16 mb_off[MB_ROWS] = { %s };   /* début de chaque rangée dans mb_map */' % ', '.join(str(v) for v in offs))
out.append('static const u8 mb_map[%d] = {' % len(mp))
for i in range(0, len(mp), 16):
    out.append('    ' + ', '.join('%d' % v for v in mp[i:i + 16]) + ',')
out.append('};')
open(os.path.join(ROOT, 'src', 'assets_mball.h'), 'w').write('\n'.join(out) + '\n')
print('balle du menu : %d tuiles (places %d), carte %d octets' % (len(tiles), len(SLOTS), len(mp)))
