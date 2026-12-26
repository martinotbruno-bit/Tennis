#!/usr/bin/env python3
"""(3.55) Tuiles des séquences de fin du Grand Martinot : tour d'honneur
(gmtour.c), parade en ville (gmpar.c), une du journal (gmnews.c).
Écrit src/gmtour_chr.h (les autres en-têtes : plus bas)."""
import os
SRC = os.path.join(os.path.dirname(__file__), '..', 'src')

def tile(rows):
    """8 chaînes de 8 chiffres (couleurs 0-3) -> 16 octets (plan 0, plan 1)"""
    assert len(rows) == 8, rows
    p0, p1 = [], []
    for r in rows:
        assert len(r) == 8, r
        a = b = 0
        for c in r:
            v = int(c)
            a = (a << 1) | (v & 1)
            b = (b << 1) | (v >> 1)
        p0.append(a); p1.append(b)
    return p0 + p1

def emit(name, data, f):
    st = '' if name in ('n_chr', 'n_spin', 't_tiles') else 'static '
    f.write('%sconst u8 %s[%d] = {\n' % (st, name, len(data)))
    for i in range(0, len(data), 16):
        f.write('    ' + ','.join('0x%02X' % v for v in data[i:i + 16]) + ',\n')
    f.write('};\n')

# --- tour d'honneur : public du survol redessiné (couleurs du stade :
# 1 gris (cheveux, sièges), 2 peau, 3 maillot), assis puis debout ---
FAN_A = ["00111100", "01222210", "00222200", "00022000", "03333330", "33333333", "33333333", "11111111"]
FAN_B = ["00333300", "03222230", "00222200", "00022000", "01111110", "11111111", "11111111", "33333333"]
UP_A = ["20111102", "21222212", "30222203", "30022003", "33333333", "03333330", "03333330", "11111111"]
UP_B = ["20333302", "23222232", "10222201", "10022001", "11111111", "01111110", "01111110", "33333333"]
# (3.71) ola : crête de la vague, debout, les deux bras tendus en V au-dessus de la tête
ARM_A = ["20000002", "02000020", "02111120", "00222200", "00222200", "03333330", "33333333", "11111111"]
ARM_B = [r.replace('1', 'x').replace('3', '1').replace('x', '3') for r in ARM_A]
FLASH = ["00010000", "00010000", "00111000", "11111110", "00111000", "00010000", "00010000", "00000000"]

# --- parade : tuiles du décor à partir de $80 (couleurs : voir gmpar.c) ---
PB = 0x80
# (3.57) couleurs : 1 mur, maillot, fanion (selon la palette : rose,
# turquoise, jaune), 2 sombre (cadres, cheveux), 3 lumière chaude (fenêtre
# allumée, peau) ; immeubles :
B_TOP = ["22222222", "33333333", "22222222", "11111111", "11111111", "11111111", "11111111", "11111111"]
B_WALL = ["11111111"] * 8
B_WIN = ["11111111", "12222221", "12333321", "12333321", "12222221", "12333321", "12333321", "11111111"]
B_WIND = ["11111111", "12222221", "12222221", "12222221", "12222221", "12222221", "12222221", "11111111"]
B_WAVE = ["11111111", "12322321", "12333321", "13233231", "12333321", "12233221", "12211221", "11111111"]
B_AWN = ["33113311", "33113311", "33113311", "33113311", "33113311", "31133113", "02200220", "00000000"]
# (3.71) vitrine : cadre de la couleur du mur, verre clair uni, rebord fin
# (avant : cadre sombre plein haut et bas, deux traits noirs sur toute la largeur)
B_SHOP = ["11111111", "13333331", "13333331", "13333331", "13333331", "13333331", "12222221", "11111111"]
B_DOOR = ["11111111", "12222221", "12222221", "12222221", "12232221", "12222221", "12222221", "12222221"]
STAR = ["00000000", "00000000", "00030000", "00000000", "00000000", "00000000", "00000003", "00000000"]
# guirlande de fanions (rangée 1) : fil clair, fanion de la couleur du mur
FLAG = ["33333333", "01111100", "01111100", "00111000", "00111000", "00010000", "00000000", "00000000"]
# public du fond (rangée 16, défilée) : deux têtes par tuile
C_BACK = ["02200220", "03300330", "03300330", "11111111", "11111111", "11111111", "11111111", "11111111"]
# rangée 17, animée (motif de 8 px décalé de 0 à 7 : 8 versions)
# (3.71) autour des têtes : le jaune du mur, le public en silhouettes sombres (têtes et épaules) (avant : le fond bleu nuit, une bande sombre
# à hauteur du toit du bus, décalée à chaque cahot)
# (les 3 lignes du bas : jaune plein, elles passent dans la rangée 18 quand le bus monte)
C_FRONT = ["11122111", "11222211", "11122111", "12222221", "22222222", "11111111", "11111111", "11111111"]
# rue : tirets, bordure (0 bitume = fond, 1 rouge, 2 gris, 3 blanc)
# (3.71) chaussée grise comme dans l'ouverture (couleur 2 de la palette du bus, $00)
R_DASH = ["22222222", "22222222", "22222222", "33333333", "33333333", "22222222", "22222222", "22222222"]
R_ROAD = ["22222222"] * 8
R_KR = ["33333333", "11111111", "11111111", "11111111", "11111111", "11111111", "22222222", "22222222"]
R_KW = ["33333333", "33333333", "33333333", "33333333", "33333333", "33333333", "22222222", "22222222"]
# public du premier plan (rangées 26-29) : une personne par colonne, tête
# (trois coiffures : courts, longs, casquette), bras baissés ou levés, puis
# le corps (maillot de la couleur de la palette, jambes sombres)
N_H1 = ["00222200", "02222220", "02333320", "03233230", "00333300", "00033000", "00111100", "01111110"]
N_H1U = ["30222203", "32222223", "32333323", "33233233", "03333330", "00033000", "00111100", "01111110"]
N_H2 = ["00222200", "02222220", "22333322", "23233232", "22333322", "20033002", "00111100", "01111110"]
N_H2U = ["30222203", "32222223", "32333323", "33233233", "23333332", "20033002", "00111100", "01111110"]
N_H3 = ["00111100", "01111111", "02333320", "03233230", "00333300", "00033000", "00111100", "01111110"]
N_H3U = ["30111103", "31111111", "32333323", "33233233", "03333330", "00033000", "00111100", "01111110"]
N_BODY = ["11111111", "11111111", "11111111", "11111111", "01111110", "01111110", "02200220", "02200220"]

# --- (3.64) ciel de Londres de la parade (rangées 0 à 9 des deux écrans) :
# dégradé (noir tramé au zénith), étoiles, lune, et trois monuments éclairés
# (palette 3 du décor : 1 or, 2 noir, 3 lumière) : Big Ben, le dôme de
# St Paul, Tower Bridge. Les parties cachées par les immeubles (rangées à
# partir du toit, b_top) ne sont pas gardées. ---
import math
SW, SH = 512, 80
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]

def sky_img():
    g = [[0] * SW for _ in range(SH)]
    # dégradé : zénith plus sombre (noir tramé sur le bleu nuit), rangées 0-1
    for y in range(16):
        th = 8.0 * (16 - y) / 16
        for x in range(SW):
            if BAYER[y & 3][x & 3] < th:
                g[y][x] = 2
    def rect(x0, y0, x1, y1, v):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                g[y][x] = v
    # --- Big Ben : colonnes 6-7 (x 48-63), rangées 2 à 9 ---
    for y in range(16, 24):                      # flèche
        w = 1 + (y - 16) * 6 // 7
        for x in range(56 - w, 56 + w):
            g[y][x] = 1
        g[y][55] = 2 if y > 18 else 1
    for x in (49, 62):
        for y in range(19, 24):
            g[y][x] = 1
    rect(49, 24, 62, 31, 1)                      # beffroi : trois arcades éclairées
    for ax in (51, 55, 59):
        rect(ax, 26, ax + 1, 30, 3)
    rect(48, 24, 63, 24, 2)
    rect(48, 32, 63, 47, 1)                      # horloge
    for y in range(32, 48):
        for x in range(48, 64):
            d = math.hypot(x - 55.5, y - 39.5)
            if d <= 6.9:
                g[y][x] = 2 if d > 5.7 else 3
    for y in range(35, 40):
        g[y][55] = 2
    for x in range(56, 59):
        g[39][x] = 2
    g[32][48] = g[32][63] = 2
    rect(48, 47, 63, 47, 2)
    for y in range(48, 80):                      # fût : fenêtres étroites
        for x in range(49, 63):
            g[y][x] = 3 if 2 <= (y & 7) <= 5 and x in (52, 53, 58, 59) else 2 if (y & 7) == 7 else 1
    # --- dôme de St Paul : colonnes 17-19 (x 136-159), axe x 148 ---
    cx = 148
    rect(cx - 1, 17, cx, 23, 1)                  # croix et lanterne
    rect(cx - 3, 19, cx + 2, 20, 1)
    rect(cx - 3, 26, cx + 2, 31, 1)
    rect(cx - 2, 25, cx + 1, 25, 1)
    rect(cx - 1, 24, cx, 24, 1)
    rect(cx - 1, 27, cx, 30, 3)
    for y in range(32, 48):                      # dôme côtelé
        for x in range(136, 160):
            d = math.hypot(x - cx + 0.5, (y - 47.5) * 1.05)
            if d <= 12.3:
                g[y][x] = 1
                if abs(x - cx + 0.5) in (4.5,) and y > 35:
                    g[y][x] = 2
    rect(136, 47, 159, 47, 2)
    for y in range(48, 56):                      # tambour à colonnade
        for x in range(136, 160):
            g[y][x] = 3 if 1 <= (y & 7) <= 6 and (x & 7) in (2, 3, 5) else 2 if (y & 7) == 7 else 1
    for y in range(56, 64):                      # façade
        for x in range(128, 168):
            g[y][x] = 2 if (y & 7) == 0 else 3 if (y & 7) in (3, 4, 5) and (x & 7) in (3, 4) else 1
    # --- Tower Bridge : tours aux colonnes 40-41 et 48-49 ---
    def tower(x0):
        for tx in (x0, x0 + 12):                 # tourelles d'angle à flèche
            for y in range(16, 24):
                w = (y - 16) // 2
                for x in range(tx + 2 - w, tx + 2 + w):
                    g[y][x] = 1
        for y in range(18, 24):                  # toit central
            w = (y - 18) // 2 + 1
            for x in range(x0 + 8 - w, x0 + 8 + w):
                g[y][x] = 1
        rect(x0, 24, x0 + 15, 24, 2)
        rect(x0 + 1, 25, x0 + 14, 79, 1)
        for y in range(25, 80):
            for x in range(x0 + 1, x0 + 15):
                if (y & 7) in range(2, 7) and (x - x0) in (3, 4, 11, 12):
                    g[y][x] = 3
    tower(320)
    tower(384)
    for y in range(26, 32):                      # passerelles hautes
        for x in range(336, 384):
            if y in (26, 31) or (x + y) % 8 == 0 or (x - y) % 8 == 0:
                g[y][x] = 1
    def diag(cx0, cy0, n, up):                   # chaînes : diagonales calées sur les tuiles
        for k in range(n):
            for i in range(8):
                x = (cx0 + k) * 8 + i
                y = (cy0 - k if up else cy0 + k) * 8 + (7 - i if up else i)
                g[y][x] = 1
                if (up and i < 7) or (not up and i > 0):
                    g[y][x - 1 if not up else x + 1] = 1
    diag(42, 5, 3, False)
    diag(45, 7, 3, True)
    diag(37, 7, 3, True)
    diag(50, 5, 3, False)
    for x in range(296, 424):                    # tablier
        if not (320 <= x < 336 or 384 <= x < 400):
            g[74][x] = 1; g[75][x] = 1; g[76][x] = 2
    # --- London Eye : colonnes 56-60, rangées 4 à 9 (moyeu x 468, y 52) ---
    ex, ey, er = 468, 52, 15
    for y in range(ey, 80):                      # pied en A, symétrique, jusqu'au sol (derrière l'immeuble)
        for x1 in (ex - 12, ex + 12):
            x = ex + (x1 - ex) * (y - ey) // (79 - ey)
            g[y][x] = g[y][x - 1 if x1 < ex else x + 1] = 1
    for x in range(ex - 6, ex + 7):              # traverse du A
        g[67][x] = 1
    for k in range(8):                           # rayons fins
        a = k * math.pi / 4 + math.pi / 8
        for i in range(3, er):
            x, y = int(round(ex + math.cos(a) * i)), int(round(ey + math.sin(a) * i))
            if 0 <= y < 80 and g[y][x] == 0:
                g[y][x] = 1
    for y in range(ey - er - 3, min(80, ey + er + 4)):
        for x in range(ex - er - 3, ex + er + 4):
            d = math.hypot(x - ex, y - ey)
            if er - 0.6 <= d <= er + 0.6:
                g[y][x] = 1                          # jante
    # (les nacelles : des sprites qui tournent, gmeye.s)
    for y in range(ey - 1, ey + 2):              # moyeu
        for x in range(ex - 1, ex + 2):
            g[y][x] = 3
    # --- lune : colonnes 27-28, rangées 3-4 ---
    for y in range(24, 40):
        for x in range(216, 232):
            d = math.hypot(x - 223.5, y - 31.5)
            if d <= 7.2:
                g[y][x] = 3
                if math.hypot(x - 221.0, y - 30.5) > 7.0:
                    g[y][x] = 1
    for (x, y) in ((220, 29), (221, 29), (224, 33), (225, 33), (225, 34), (222, 35), (226, 28)):
        g[y][x] = 1
    return g

STAR_A = ["00000000", "00000000", "00030000", "00000000", "00000000", "00000000", "00000003", "00000000"]
STAR_B = ["00000000", "00010000", "00131000", "00010000", "00000000", "00000000", "00000000", "00000000"]
STAR_C = ["00000000", "00000000", "00000000", "00000000", "00000300", "00000000", "00000000", "00000000"]
STAR_D = ["00000000", "00000000", "00030000", "00000000", "00000000", "00000000", "00000000", "00000000"]
# toits (dans le ciel, palette 3) : cheminée à deux pots, antenne
CHIM = ["00000000", "00000000", "01100110", "01100110", "11111111", "02222220", "02222220", "02222220"]
AERIAL = ["01111100", "00010000", "01111110", "00010000", "00010000", "00010000", "00010000", "00111000"]
# (3.64) façades variées (couleurs de l'immeuble : 1 mur, 2 sombre, 3 clair) :
# briques à joints clairs, bandeau d'étage, fenêtres cintrées (allumée,
# éteinte), fenêtre à balcon
F_BRICK = ["11113111", "11113111", "11113111", "33333333", "31111111", "31111111", "31111111", "33333333"]
F_BAND = ["11111111", "33333333", "33333333", "22222222", "11111111", "11111111", "11111111", "11111111"]
F_ARCH = ["11122111", "11233211", "12333321", "12323321", "12333321", "12323321", "12333321", "13333331"]
F_ARCHD = ["11122111", "11222211", "12222221", "12222221", "12222221", "12222221", "12222221", "13333331"]
F_BALC = ["11111111", "12222221", "12333321", "12333321", "12333321", "22222222", "21212121", "22222222"]



def bus_img(wheel):
    """(3.64) bus londonien à impériale ouverte (bus des parades de
    trophée), 160 x 48 (20 x 6 tuiles), vers la droite ; 0 fond (nuit,
    bitume), 1 rouge, 2 gris foncé, 3 blanc crème (3.71 : sous l'impériale,
    le fond prend le gris de la chaussée, à la fin). La rangée de tuiles du
    haut (impériale) est en palette 3 du décor (celle du public de la
    rangée 17 : 1 jaune, 2 noir, 3 chair) : supporters derrière la rambarde
    dorée (pas à la place du champion, x 40 à 92)."""
    W, H = 160, 48
    g = [[0] * W for _ in range(H)]
    # impériale : têtes de supporters (cheveux noirs, visage chair)
    HEAD = [" 2222 ", "222222", "233332", " 3333 ", " 3333 ", " 3333 "]
    for k, hx in enumerate((8, 24, 104, 120, 136)):   # (calées sur les tuiles : mêmes tuiles répétées)
        dy = k & 1                                    # (pas tous à la même hauteur)
        for r, line in enumerate(HEAD):
            for c, ch in enumerate(line):
                if ch != ' ' and r + dy < 6:
                    g[r + dy][hx + c] = int(ch)
    # rambarde dorée et montants
    # (3.71) rambarde : main courante dorée (2 pixels, comme le morceau
    # en sprite devant le champion) à la hauteur du rehaussement arrière, barreaux tous les 4 pixels
    for x in range(2, W - 2):
        g[1][x] = g[2][x] = 1
        for y in range(3, 8):
            if x % 4 == 2:
                g[y][x] = 1
    for y in range(1, 8):
        g[y][2] = g[y][W - 3] = 1
    # caisse rouge (y 8 à 45), coins du haut arrondis, contour sombre
    for y in range(8, 46):
        for x in range(1, W - 1):
            g[y][x] = 1
    for y in range(8, 46):
        g[y][1] = g[y][W - 2] = 2
    for x in range(3, W - 3):
        g[8][x] = 3                                   # liseré crème du haut de caisse
    g[8][1] = g[8][2] = g[8][W - 2] = g[8][W - 3] = 0
    g[9][1] = g[9][W - 2] = 0
    # girouette (destination et numéro de ligne) à l'avant de l'impériale
    for y in range(10, 15):
        for x in range(W - 17, W - 4):
            g[y][x] = 2
    DIG = ["3.3.33", "3.3..3", "3.3.33", "3.3.3.", "3.3.33"]   # « 11 » puis « 2 » : ligne 112 stylisée
    for r, line in enumerate(DIG):
        for c, ch in enumerate(line):
            if ch == '3':
                g[11 + r - 1 if r < 4 else 14][W - 15 + c] = 3
    # panneau publicitaire entre les ponts (y 16-23, colonnes de tuiles 1-17 :
    # le nom de la compétition y est écrit par gmpar.c)
    # (3.71) le nom est peint en jaune pâle à même la caisse rouge (plus de
    # panneau crème), comme sur les bus à impériale de tournée
    # bandeau crème entre les ponts
    for x in range(2, W - 2):
        g[25][x] = 3
    # pont inférieur : vitres éclairées (crème), coins arrondis, passagers en
    # silhouette (gris), une vitre sur trois vide
    PAS = ["0220", "0220", "2222", "2222", "2222", "2222"]
    for wi, wx in enumerate(range(18, W - 22, 16)):
        x0, x1 = wx + 1, min(wx + 15, W - 22)   # (3.71) grandes vitres rectangulaires, montants fins
        for y in range(27, 34):
            for x in range(x0, x1):
                g[y][x] = 3
        if wi % 3 != 2:
            px = x0 + 5
            for r, line in enumerate(PAS):
                for c, ch in enumerate(line):
                    if ch == '2' and px + c < x1 and 28 + r < 34:
                        g[28 + r][px + c] = 2
    # (3.71) porte vitrée au milieu (deux battants éclairés, cadre sombre)
    for y in range(26, 44):
        for x in range(99, 115):
            g[y][x] = 2 if (x in (99, 106, 107, 114) or y in (26, 43)) else 3
    for y in range(26, 44):
        g[y][98] = g[y][115] = 1
    # arrière (à gauche)
    # (3.71) doubles portes vitrées éclairées
    for y in range(26, 44):
        for x in range(3, 16):
            g[y][x] = 2 if (x in (3, 9, 15) or y in (26, 43)) else 3
    # pare-brise du chauffeur, phare rond, calandre (avant, à droite)
    for y in range(27, 35):
        for x in range(W - 17, W - 3):
            g[y][x] = 3 if x - (W - 17) > (34 - y) // 2 else 2
    # (3.71) deux phares ronds superposés, calandre à barreaux, pare-chocs
    for cy in (36, 41):
        for (dx, dy) in ((0, -1), (1, -1), (-1, 0), (0, 0), (1, 0), (2, 0), (0, 1), (1, 1)):
            g[cy + dy][W - 6 + dx] = 3
        g[cy][W - 6] = 2
    for y in range(36, 43):
        for x in range(W - 13, W - 8):
            g[y][x] = 3 if x % 2 else 2
    for x in range(W - 14, W - 2):
        g[43][x] = 3
    # bas de caisse sombre
    for x in range(2, W - 2):
        g[44][x] = g[45][x] = 2
    # roues (centres x 36 et 124, y 41, sous les vitres) : passage de roue
    # cerclé, pneu, enjoliveur crème à moyeu rouge
    for cx in (36, 124):
        for y in range(28, 48):
            for x in range(cx - 12, cx + 12):
                d2 = (x - cx + 0.5) ** 2 + (y - 41 + 0.5) ** 2
                if d2 <= 9.4 ** 2 and g[y][x] == 1:
                    g[y][x] = 2
                if d2 <= 8.4 ** 2:
                    g[y][x] = 0
                if d2 <= 7.9 ** 2:
                    g[y][x] = 4   # (3.71) pneu noir : couleur 0, un sprite noir derrière le décor (parx.c)
                if d2 <= 3.6 ** 2:
                    g[y][x] = 3
                    dx, dy = x - cx, y - 41
                    if wheel == 0 and (dx in (-1, 0) or dy in (-1, 0)):
                        g[y][x] = 2
                    if wheel == 1 and (dx == dy or dx == -dy - 1):
                        g[y][x] = 2
                if d2 <= 1.0 ** 2:
                    g[y][x] = 1
    # dessous : bitume
    for y in range(46, 48):
        for x in range(W):
            if g[y][x] in (1, 2) and not any(((x - cx + 0.5) ** 2 + (y - 41 + 0.5) ** 2) <= 6.9 ** 2 for cx in (36, 124)):
                g[y][x] = 0
    # (3.71) chaussée grise : sous l'impériale, le fond (0) prend le gris de
    # la route ; le bus garde ses couleurs
    for y in range(8, H):
        for x in range(W):
            if g[y][x] == 0:
                g[y][x] = 2
            elif g[y][x] == 4:
                g[y][x] = 0
    # (3.71) impériale : l'intérieur sombre (2, noir) au lieu du ciel de
    # nuit ; les passagers deviennent blonds (1) pour s'en détacher
    for y in range(8):
        for x in range(W):
            if g[y][x] == 0:
                # (aux deux bouts, hors de la caisse : le motif du public voisin)
                g[y][x] = int(C_FRONT[y][x & 7]) if (x < 2 or x >= W - 2) else 2
            elif g[y][x] == 2 and y < 6:
                g[y][x] = 1
    return g


def rle(d):
    """format de vram_unrle (crt0.s) : marqueur, puis octets ; M,v,n = v
    répété n fois (n de 1 à 255) ; M,x,0 = fin (comme gen_sun.py)"""
    cnt = [0] * 256
    for v in d:
        cnt[v] += 1
    m = min(range(256), key=lambda v: cnt[v])
    out, i = [m], 0
    while i < len(d):
        j = i
        while j < len(d) and d[j] == d[i] and j - i < 255:
            j += 1
        if j - i >= 4 or d[i] == m:
            out += [m, d[i], j - i]
        else:
            out += d[i:j]
        i = j
    return out + [m, 0, 0]



# (3.86) compression LZ (tools/lzv.py, décodée par vram_unlz) à la place du RLE
import sys as _sys
_sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lzv
rle = lzv.encode

# immeubles de la parade : 8 sur 64 colonnes (colonne de départ, toit,
# palette) ; (3.64) toits plus bas, pour voir les monuments derrière
B_X = [0, 8, 14, 22, 32, 38, 46, 54, 64]
B_TOPS = [10, 6, 8, 6, 8, 10, 10, 10]
B_PAL = [1, 2, 3, 1, 2, 3, 1, 2]
# styles (gmpar.c, city) : 1 briques, 2 bandeaux d'étage, 4 fenêtres cintrées,
# 8 balcons (une rangée sur deux), 16 fenêtres serrées (sans trumeaux)
B_STY = [1 | 4, 2 | 8, 16, 1 | 2, 4 | 2, 8 | 16, 1, 4 | 8]
LETTERS = range(0xE0, 0xF1)          # banderole du bus (gmpar.c)


def sky(f, first):
    """(3.64) ciel : tuiles (à partir de first, sauf $E0-$F0, les lettres de
    la banderole) et les deux écrans, rangées 0-9, compressés (vram_unrle) ;
    écrits dans gmpar_chr.h et src/gmsky1-3.c (autres banques : Makefile)"""
    g = sky_img()
    slots = [t for t in range(first, 0x100) if t not in LETTERS] + list(range(0x01, 0x20)) + list(range(0x21, 0x40))   # (puis la police $01-$1F et $21-$3F, inutilisée par la parade : la banderole n'y lit que l'espace $20, vide, et les lettres)
    index, chrs, nt = {}, [], []
    for scr in range(2):
        for ty in range(10):
            for tx in range(scr * 32, scr * 32 + 32):
                i = 0
                while tx >= B_X[i + 1]:
                    i += 1
                if ty >= B_TOPS[i]:
                    nt.append(0); continue               # (immeuble : écrit par gmpar.c)
                c = tuple(''.join(str(g[ty * 8 + y][tx * 8 + x]) for x in range(8)) for y in range(8))
                if c == tuple(['00000000'] * 8):
                    h = (tx * 7 + ty * 13 + (tx * ty) * 3) % 23
                    if ty == B_TOPS[i] - 1 and (tx * 5 + i) % 9 in (1, 5):   # cheminées et antennes sur les toits
                        c = tuple(CHIM if (tx + i) % 3 else AERIAL)
                    elif 3 <= ty <= 7 and h in (0, 5, 11):     # étoiles, de trois sortes
                        c = tuple(STAR_A if h == 0 else STAR_B if h == 5 else STAR_C)
                    else:
                        nt.append(0); continue
                if c not in index:
                    assert len(chrs) < len(slots), 'ciel : trop de tuiles'
                    index[c] = slots[len(chrs)]; chrs.append(c)
                nt.append(index[c])
    f.write('#define P_TWINKLE 0x%02X\n' % index[tuple(STAR_B)])
    for name, t in (('F_BRICK', F_BRICK), ('F_BAND', F_BAND), ('F_ARCH', F_ARCH), ('F_ARCHD', F_ARCHD), ('F_BALC', F_BALC)):
        c = tuple(t)
        if c not in index:
            assert len(chrs) < len(slots), ('façades : trop de tuiles', len(chrs), name)
            index[c] = slots[len(chrs)]; chrs.append(c)
        f.write('#define P_%s 0x%02X\n' % (name, index[c]))
    f.write('#define P_SKY0 0x%02X\n' % first)
    def chrdata(lo, hi):
        d = []
        for t in range(lo, hi):
            k = slots.index(t) if t in slots and slots.index(t) < len(chrs) else -1
            d += tile(list(chrs[k])) if k >= 0 else [0] * 16
        return d
    f.write('extern const u8 sky_nt0[], sky_nt1[];\n')
    f.write('static const u8 b_x[9] = { %s };\n' % ', '.join(map(str, B_X)))
    f.write('static const u8 b_top[8] = { %s };\n' % ', '.join(map(str, B_TOPS)))
    f.write('static const u8 b_pal[8] = { %s };\n' % ', '.join(map(str, B_PAL)))
    f.write('static const u8 b_sty[8] = { %s };\n' % ', '.join(map(str, B_STY)))
    # étoile qui scintille (gmpar.c : réécrite toutes les 8 trames, éclat puis point)
    emit('p_twk', tile(STAR_B) + tile(STAR_D), f)
    # les autres flux, chacun dans une banque où il reste de la place
    # (Makefile : gmsky1 en banque 20, gmsky2 en 26, gmsky3 en 29)
    print('ciel : %d tuiles' % len(chrs))
    # (3.64) London Eye : nacelles en sprites (gmeye.s), cos de 64 angles, rayon 17
    with open(os.path.join(SRC, 'gmeye_tab.inc'), 'w') as k:
        k.write('; généré par tools/gen_gmfin.py : ne pas modifier\n')
        k.write('eye_cos: .byte %s\n' % ', '.join(str(int(round(17 * math.cos(i * math.pi / 32))) + 17) for i in range(64)))
    # (3.64) toutes les tuiles du ciel et des façades, en flux compressés,
    # chacun le plus long possible dans la place restante d'une banque
    # (gmskyb<banque>.c) ; deux plages : $C6-$FF (les lettres $E0-$F0, à
    # zéro, sont écrites ensuite) et la police à partir de $01
    last = slots[len(chrs) - 1] + 1 if len(chrs) > 41 else 0x01
    pool = [(23, 3000), (24, 1200)]   # (3.64 : place rendue en banques 23 et 24 par gen_sun.py, images partagées)
    chunks = []
    for lo, hi in ((first, 0x100), (0x01, last)):
        while lo < hi:
            rest = len(rle(chrdata(lo, hi)))
            fit = [b for b in pool if b[1] >= rest]                  # (la fin : la plus petite banque où elle tient)
            bank, room = min(fit, key=lambda b: b[1]) if fit else pool[0]
            pool.remove((bank, room))
            k = max(k for k in range(lo, hi + 1) if len(rle(chrdata(lo, k))) <= room)
            if k == lo:
                continue
            chunks.append((bank, lo, rle(chrdata(lo, k))))
            lo = k
    f.write('#define SKY_NS %d\n' % len(chunks))
    for bank, lo, d in chunks:
        f.write('extern const u8 sky_b%d[];\n' % bank)
    f.write('static const u8 sky_bk[%d] = { %s };\n' % (len(chunks), ', '.join(str(c[0]) for c in chunks)))
    f.write('static const u8 sky_t0[%d] = { %s };\n' % (len(chunks), ', '.join('0x%02X' % c[1] for c in chunks)))
    f.write('static const u8 * const sky_ptr[%d] = { %s };\n' % (len(chunks), ', '.join('sky_b%d' % c[0] for c in chunks)))
    print('flux :', ', '.join('banque %d (%d octets)' % (c[0], len(c[2])) for c in chunks))
    for fn in os.listdir(SRC):
        if fn.startswith('gmskyb') and fn.endswith('.c'):
            os.remove(os.path.join(SRC, fn))
    streams = (('gmsky2.c', 'sky_nt0', rle(nt[:320]), 130),                        # banque 26
               ('gmsky3.c', 'sky_nt1', rle(nt[320:]), 242)) + tuple(('gmskyb%d.c' % c[0], 'sky_b%d' % c[0], c[2], 999) for c in chunks)
    for fn, name, d, room in streams:
        assert len(d) <= room, (name, len(d), room)
        with open(os.path.join(SRC, fn), 'w') as k:
            k.write('/* généré par tools/gen_gmfin.py : ne pas modifier */\n'
                    '/* (3.64) ciel de Londres de la parade (gmpar.c) */\n'
                    'typedef unsigned char u8;\n')
            k.write('const u8 %s[%d] = {\n' % (name, len(d)))
            for i in range(0, len(d), 16):
                k.write('    ' + ','.join('0x%02X' % v for v in d[i:i + 16]) + ',\n')
            k.write('};\n')


def cells(g):
    out = []
    for ty in range(len(g) // 8):
        row = []
        for tx in range(len(g[0]) // 8):
            row.append([''.join(str(g[ty * 8 + y][tx * 8 + x]) for x in range(8)) for y in range(8)])
        out.append(row)
    return out


def rotr(t, k):
    return [r[-k:] + r[:-k] if k else r for r in t]


def cabin_img():
    """(3.71) avant de l'impériale couvert et rehaussement arrière (comme
    les bus de tournée à impériale à moitié ouverte) : sprites (palette 3
    de la parade : 1 jaune pâle, 2 noir, 3 rouge). Avant : 24 x 16 (6
    tuiles), vitres éclairées ; arrière : 8 x 16 (2 tuiles), arrondi. Au
    plus 4 sprites par ligne : 8 avec le champion et son partenaire."""
    g = [[3] * 24 for _ in range(16)]
    for (x, y) in ((23, 0), (22, 0), (21, 0), (23, 1), (22, 1), (23, 2)):
        g[y][x] = 0                                   # coin avant arrondi
    g[0][0] = 0
    for (x0, x1) in ((2, 10), (11, 19)):              # deux vitres éclairées, cadre sombre
        for y in range(3, 11):
            for x in range(x0, x1):
                g[y][x] = 2 if (y in (3, 10) or x in (x0, x1 - 1)) else 1
    for k, px in enumerate((5, 14)):                  # passagers assis, en silhouette
        for (dx, dy) in ((0, 6), (1, 6), (0, 7), (1, 7), (-1, 8), (0, 8), (1, 8), (2, 8), (-1, 9), (0, 9), (1, 9), (2, 9)):
            g[dy + (k & 1)][px + dx] = 2 if dy + (k & 1) < 10 else g[dy + (k & 1)][px + dx]
    for y in range(4, 11):                            # pare-brise incliné
        for x in range(20, 23):
            if x - 20 <= (y - 4) // 2:
                g[y][x] = 2 if y in (4, 10) else 1
    for x in range(1, 23):
        g[12][x] = 1                                  # liseré
    r = [[0] * 8 for _ in range(16)]                  # rehaussement arrière, plus bas
    for y in range(9, 16):                            # (son haut à celui de la rambarde)
        for x in range(8):
            r[y][x] = 3
    for (x, y) in ((0, 9), (1, 9), (2, 9), (0, 10), (1, 10), (0, 11)):
        r[y][x] = 0                                   # haut arrondi vers l'arrière
    for x in range(1, 8):
        r[12][x] = 1
    tiles = [[''.join(str(g[ty * 8 + y][tx * 8 + x]) for x in range(8)) for y in range(8)] for ty in range(2) for tx in range(3)]
    tiles += [[''.join(str(r[ty * 8 + y][x]) for x in range(8)) for y in range(8)] for ty in range(2)]
    # $BA : morceau de rambarde devant le champion (main courante, barreaux)
    tiles.append(["11111111", "11111111"] + ["22122212"] * 5 + ["00000000"])
    return tiles


def parade(f):
    named = [('B_TOP', B_TOP), ('B_WALL', B_WALL), ('B_WIN', B_WIN), ('B_WIND', B_WIND), ('B_WAVE', B_WAVE),
             ('B_AWN', B_AWN), ('B_SHOP', B_SHOP), ('B_DOOR', B_DOOR), ('C_BACK', C_BACK),
             ('C_FRONT', C_FRONT), ('R_DASH', R_DASH), ('R_KR', R_KR), ('R_KW', R_KW), ('R_ROAD', R_ROAD), ('N_H1', N_H1), ('N_H2', N_H2),
             ('N_H3', N_H3), ('N_H4', N_H1), ('N_H5', N_H1), ('N_H6', N_H1), ('N_H7', N_H1), ('N_H8', N_H1),
             ('N_BODY', N_BODY)]
    # (3.59) huit groupes de têtes (P_N_H1..H8), chacun réécrit par gmpar.c
    # avec sa coiffure (p_nh_hair) et ses bras levés ou baissés
    tiles = [t for _, t in named]
    for i, (n, _) in enumerate(named):
        f.write('#define P_%s 0x%02X\n' % (n, PB + i))
    # bus : tuiles uniques (cases sans texte ; la rangée 2 porte le nom)
    b0, b1 = cells(bus_img(0)), cells(bus_img(1))
    index = {}
    bus_nt = []
    wheel_alt = {}
    for ty in range(6):
        for tx in range(20):
            c = tuple(b0[ty][tx])
            if c == tuple(['00000000'] * 8):
                bus_nt.append(0); continue
            if c not in index:
                index[c] = PB + len(tiles); tiles.append(list(c))
            bus_nt.append(index[c])
            if b1[ty][tx] != b0[ty][tx]:
                c1 = tuple(b1[ty][tx])
                if c1 not in index:
                    index[c1] = PB + len(tiles); tiles.append(list(c1))
                wheel_alt[(ty, tx)] = index[c1]
    assert len(tiles) <= 128 - 0, len(tiles)
    f.write('#define P_NT %d\n' % len(tiles))
    # (3.64) tuiles compressées (vram_unrle), pour la place en banque 27
    emit('p_chr', rle(sum((tile(t) for t in tiles), [])), f)
    sky(f, PB + len(tiles))
    emit('p_bus', bus_nt, f)
    # roues : (rangée, colonne, tuile 0, tuile 1) pour les cases qui changent
    wl = []
    for (ty, tx), t1 in sorted(wheel_alt.items()):
        wl += [ty, tx, bus_nt[ty * 20 + tx], t1]
    f.write('#define P_NWH %d\n' % (len(wl) // 4))
    emit('p_wheel', wl, f)
    emit('p_front', tile(C_FRONT), f)
    cg = cabin_img()   # (3.71) 6 tuiles de l'avant couvert, 2 du rehaussement arrière, en banque 23 (parx.c, place)
    with open(os.path.join(SRC, 'gmpar_cab.h'), 'w') as k:
        k.write('/* généré par tools/gen_gmfin.py : ne pas modifier */\n')
        emit('p_cab', sum((tile(t) for t in cg), []), k)   # (3.64 : décalé de 0 à 7 pixels par gmpar.c, au lieu de 8 versions)
    # (3.57) têtes du premier plan : pour chaque coiffure, bras baissés puis levés
    emit('p_nh', sum((tile(t) for t in (N_H1, N_H1U, N_H2, N_H2U, N_H3, N_H3U)), []), f)


# --- une du journal : décor ($80..) et journal qui tournoie (sprites,
# à la place du jeu de poses C : SWAP_BASE, 52 tuiles) ---
NB = 0x80
N_RULE = ["00000000", "00000000", "00000000", "33333333", "00000000", "00000000", "00000000", "00000000"]
N_RULE2 = ["00000000", "00000000", "33333333", "00000000", "33333333", "00000000", "00000000", "00000000"]
N_LINES = ["00000000", "22222220", "00000000", "00000000", "22202220", "00000000", "00000000", "00000000"]
N_HT1 = ["02000200", "22202220", "02000200", "11111111", "20002000", "22202220", "20002000", "11111111"]
N_FLOOR = ["11111111", "10101010", "11111111", "01010101", "11111111", "10101010", "11111111", "01010101"]
N_FH = ["33333333", "00000000", "00000000", "00000000", "00000000", "00000000", "00000000", "00000000"]
N_FV = ["30000000"] * 8
N_FHB = ["00000000"] * 7 + ["33333333"]
N_FVR = ["00000003"] * 8


def paper_frames(pw, ph, size, angles):
    from PIL import Image, ImageDraw
    out = []
    for a in angles:
        im = Image.new('L', (pw, ph), 1)
        d = ImageDraw.Draw(im)
        d.rectangle([0, 0, pw - 1, ph - 1], outline=2)
        d.rectangle([1, 1, pw - 2, max(2, ph // 6)], fill=3)          # titre du journal
        for y in range(ph // 6 + 3, ph - 2, 2):
            d.line([2, y, pw - 3 if (y // 2) % 3 else pw // 2, y], fill=2)
        big = Image.new('L', (size, size), 0)
        big.paste(im, ((size - pw) // 2, (size - ph) // 2))
        r = big.rotate(a, resample=Image.NEAREST)
        px = r.load()
        g = [[px[x, y] for x in range(size)] for y in range(size)]
        out.append(g)
    return out


def news(f):
    named = [('RULE', N_RULE), ('RULE2', N_RULE2), ('LINES', N_LINES), ('HT', N_HT1), ('FLOOR', N_FLOOR),
             ('FH', N_FH), ('FV', N_FV), ('FHB', N_FHB), ('FVR', N_FVR)]
    for i, (n, _) in enumerate(named):
        f.write('#define N_%s 0x%02X\n' % (n, NB + i))
    f.write('#define N_LET 0x%02X\n' % (NB + len(named)))
    nchr = sum((tile(t) for _, t in named), [])
    # journal qui tournoie et grandit : 4 tailles (8, 16, 24, 32 px) ; 0°,
    # 45° et 90° (les autres angles par miroirs), 0° seul pour la plus
    # grande ; tuiles vides omises (zone du jeu de poses C : 58 tuiles)
    tl, maps, fofs = [], [], []
    for size, pw, ph, angs in ((8, 5, 6, (0, -45)), (16, 10, 13, (0, -45, -90)),
                               (24, 16, 20, (0, -45, -90)), (32, 22, 28, (0,))):
        for g in paper_frames(pw, ph, size, angs):
            fofs.append(len(maps))
            for ty in range(size // 8):
                for tx in range(size // 8):
                    t = [''.join(str(g[ty * 8 + y][tx * 8 + x]) for x in range(8)) for y in range(8)]
                    if all(r == '00000000' for r in t):
                        maps.append(0xFF); continue
                    if t in tl:
                        maps.append(tl.index(t)); continue
                    maps.append(len(tl)); tl.append(t)
    assert len(tl) <= 58, len(tl)
    f.write('#define N_NSPIN %d\n' % len(tl))
    nspin = sum((tile(t) for t in tl), [])
    # (le journal qui tournoie : banque 26, src/gmspin.c)
    with open(os.path.join(SRC, 'gmspin.c'), 'w') as g:
        g.write('/* généré par tools/gen_gmfin.py : ne pas modifier. (3.55) journal qui\n'
                '   tournoie et grandit (gmnews.c le copie par chr_copy). Banque 26. */\n'
                'typedef unsigned char u8;\n')
        emit('n_spin', nspin, g)
    # (données en banque 22, avec l'animation ; la page, en banque 8, les
    # copie par chr_copy)
    f.write('#ifdef GMNEWS_BUILD\n')
    f.write('extern const u8 n_chr[%d], n_spin[%d];\n' % (len(nchr), len(nspin)))
    f.write('#else\n')
    emit('n_chr', nchr, f)
    emit('n_smap', maps, f)
    emit('n_fofs', fofs, f)
    f.write('#endif\n')


def main():
    # (3.71) les tuiles du tour d'honneur en banque 16 (src/gmtourt.c, la
    # banque 23 est pleine) : gmtour.c les copie par chr_copy
    tt = tile(FAN_A) + tile(FAN_B) + tile(UP_A) + tile(UP_B) + tile(ARM_A) + tile(ARM_B) + tile(FLASH)
    with open(os.path.join(SRC, 'gmtour_chr.h'), 'w') as f:
        f.write('/* généré par tools/gen_gmfin.py : ne pas modifier */\n')
        f.write('#define TOUR_BANK 16\n#define TOUR_NBG 6     /* public : assis (2), debout (2), bras tendus (2) */\n')
        f.write('extern const u8 t_tiles[%d];   /* (fond, puis l\'éclat des flashs : sprite) */\n' % len(tt))
    with open(os.path.join(SRC, 'gmtourt.c'), 'w') as g:
        g.write('/* généré par tools/gen_gmfin.py : ne pas modifier. (3.71) tuiles du tour\n'
                '   d\'honneur (gmtour.c, banque 23, les copie par chr_copy). Banque 16. */\n'
                'typedef unsigned char u8;\n')
        emit('t_tiles', tt, g)
    with open(os.path.join(SRC, 'gmpar_chr.h'), 'w') as f:
        f.write('/* généré par tools/gen_gmfin.py : ne pas modifier */\n')
        parade(f)
    with open(os.path.join(SRC, 'gmnews_chr.h'), 'w') as f:
        f.write('/* généré par tools/gen_gmfin.py : ne pas modifier */\n')
        news(f)

if __name__ == '__main__':
    main()
