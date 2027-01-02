#!/usr/bin/env python3
"""Royal Martinot — images des écrans d'annonce du Grand Martinot (version
2.44) : l'Opéra de Sydney (Open d'Augustralie), la tour Eiffel (Debogarros),
Big Ben (Martinbledon) et la statue de la Liberté, raquette au poing (US
Opaul).

Chaque scène est dessinée en couleurs NES sur 224 x 128 px (28 x 16 tuiles,
colonnes 2 à 29, rangées 6 à 21 de l'écran), puis :
  - chaque bloc de 16 x 16 px prend la palette (parmi 4) qui le rend le mieux ;
  - les tuiles identiques sont partagées ; au-delà de 160 tuiles (place libre
    après la police, tuiles $60 à $FF), les tuiles les plus proches sont
    fusionnées.
Sortie : src/assets_gm.c (banque 14), src/assets_gm2.c (banque 6 : images 4
à 6, version 2.47 : Margaux-les-Neiges, Rio de Bruneiro, Deborcy Masters) et
assets/preview_gm.png.
Usage : python3 tools/gen_gm.py"""
import os, math, random

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
W, H = 224, 128
FIRST_TILE, MAX_TILES = 0x60, 160

# palette NES 2C02 (comme tools/contrast.py)
PAL = [
 (84,84,84),(0,30,116),(8,16,144),(48,0,136),(68,0,100),(92,0,48),(84,4,0),(60,24,0),
 (32,42,0),(8,58,0),(0,64,0),(0,60,0),(0,50,60),(0,0,0),(0,0,0),(0,0,0),
 (152,150,152),(8,76,196),(48,50,236),(92,30,228),(136,20,176),(160,20,100),(152,34,32),(120,60,0),
 (84,90,0),(40,114,0),(8,124,0),(0,118,40),(0,102,120),(0,0,0),(0,0,0),(0,0,0),
 (236,238,236),(76,154,236),(120,124,236),(176,98,236),(228,84,236),(236,88,180),(236,106,100),(212,136,32),
 (160,170,0),(116,196,0),(76,208,32),(56,204,108),(56,180,204),(60,60,60),(0,0,0),(0,0,0),
 (236,238,236),(168,204,236),(188,188,236),(212,178,236),(236,174,236),(236,174,212),(236,180,176),(228,196,144),
 (204,210,120),(180,222,120),(168,226,144),(152,226,180),(160,214,228),(160,162,160),(0,0,0),(0,0,0)]

def dist(a, b):
    return sum((x - y) ** 2 for x, y in zip(PAL[a], PAL[b]))

class Img:
    def __init__(self, bg):
        self.p = [[bg] * W for _ in range(H)]
    def put(self, x, y, c):
        x, y = int(x), int(y)
        if 0 <= x < W and 0 <= y < H:
            self.p[y][x] = c
    def rect(self, x0, y0, x1, y1, c):
        for y in range(int(y0), int(y1) + 1):
            for x in range(int(x0), int(x1) + 1):
                self.put(x, y, c)
    def ellipse(self, cx, cy, rx, ry, c, half=None):
        for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
            for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
                if ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1:
                    if half == 'top' and y > cy: continue
                    self.put(x, y, c)
    def poly(self, pts, c):
        ys = [p[1] for p in pts]
        for y in range(int(min(ys)), int(max(ys)) + 1):
            xs = []
            n = len(pts)
            for i in range(n):
                (x0, y0), (x1, y1) = pts[i], pts[(i + 1) % n]
                if (y0 <= y + 0.5 < y1) or (y1 <= y + 0.5 < y0):
                    xs.append(x0 + (y + 0.5 - y0) * (x1 - x0) / (y1 - y0))
            xs.sort()
            for i in range(0, len(xs) - 1, 2):
                for x in range(int(round(xs[i])), int(round(xs[i + 1]))):
                    self.put(x, y, c)
    def line(self, x0, y0, x1, y1, c):
        n = int(max(abs(x1 - x0), abs(y1 - y0))) + 1
        for k in range(n + 1):
            t = k / n
            self.put(round(x0 + (x1 - x0) * t), round(y0 + (y1 - y0) * t), c)

# --------------------------------------------------------------------------
# Les 4 scènes. Chaque scène : image, 4 palettes (couleur 0 commune = ciel),
# et l'animation (palette, couleurs qui tournent).
def sydney():
    """Open d'Augustralie : l'Opéra de Sydney au coucher du soleil, le pont du
    port derrière, l'eau de la baie qui scintille"""
    bg = 0x26
    im = Img(bg)
    # haut du ciel : orange profond qui s'éclaircit vers l'horizon (trame
    # ordonnée de plus en plus claire ; 3.69 : avant, bande unie posée en bloc
    # au-dessus d'une bande tramée)
    BAY = ((0, 2), (3, 1))
    for y in range(0, 32):
        lvl = 4 - y // 7                        # 4 (plein) à 0
        for x in range(W):
            if BAY[y % 2][x % 2] < lvl: im.put(x, y, 0x16)
    im.ellipse(170, 50, 16, 16, 0x38)          # soleil couchant, derrière le pont
    im.ellipse(170, 50, 11, 11, 0x37)
    # pont du port (à droite) : grande arche entre deux pylônes de granit,
    # suspentes, tablier qui continue de chaque côté (3.69 : arche centrée
    # entre les pylônes ; avant, elle passait par-dessus le pylône de droite
    # et sortait de l'image)
    for x in range(128, 212):
        t = (x - 169.5) / 42
        y = 32 + 36 * t * t                    # (sommet à la ligne 32)
        im.rect(x, y, x, y + 2, 0x0F)
        if x % 8 == 4 and y < 68:
            im.line(x, y + 3, x, 71, 0x0F)
    im.rect(112, 71, 223, 75, 0x0F)
    for px in (116, 212):
        im.rect(px, 54, px + 11, 79, 0x10)
        im.rect(px + 2, 58, px + 9, 60, 0x0F)
    # eau de la baie : bleu profond, vaguelettes et reflets (3.69 : plus calme,
    # avant un damier en 3 tons très chargé) ; sous le pont, elle monte
    # jusqu'à la ligne 80 (pied des pylônes)
    for y in range(80, 128):
        for x in range(W):
            if y < 88 and x < 112: continue
            r = y // 4
            if y % 4 == 1 and (x + 8 * (r % 4)) % 32 < 10: c = 0x21      # (motif de 32 px : peu de tuiles)
            elif y % 4 == 3 and (x + 16 * (r % 2)) % 32 < 3: c = 0x31
            else: c = 0x12
            im.put(x, y, c)
    # Opéra : socle à gradins et coques blanches (3.69 : coques au dos
    # arrondi, comme les vraies ; socle brun à marches, une couleur de sa
    # palette : le liseré clair d'avant disparaissait)
    im.rect(16, 80, 111, 95, 0x17)
    for y in (83, 87, 91):
        im.rect(16, y, 111, y, 0x07)
    shells = [(14, 78, 28, 40, 48), (36, 78, 50, 32, 72), (58, 78, 70, 44, 90), (80, 78, 90, 54, 106)]
    for (x0, yb, xa, ya, x1) in shells:
        pts = [(x0, yb), (xa, ya)]
        for k in range(1, 9):                  # dos arrondi : de l'apex vers l'arrière, bombé
            t = k / 8
            bx = xa + (x1 - xa) * (1 - (1 - t) ** 2)
            by = ya + (yb - ya) * t ** 2
            pts.append((bx, by))
        im.poly(pts, 0x30)
        for k in range(1, 4):                  # nervures des coques
            im.line(xa, ya, x0 + (x1 - x0) * k / 4, yb, 0x10)
        im.line(xa, ya, x0, yb, 0x10)
    # (soleil et pont dans les mêmes blocs : noir, jaune pâle et jaune ensemble)
    pals = [[bg, 0x0F, 0x10, 0x30], [bg, 0x0F, 0x37, 0x38], [bg, 0x12, 0x21, 0x31], [bg, 0x16, 0x17, 0x07]]
    anim = (2, [0x21, 0x31])                   # l'eau scintille (vaguelettes et reflets ; 3.69 : le fond reste bleu)
    return im, pals, anim

def paris():
    """Debogarros : la tour Eiffel qui scintille au crépuscule, au-dessus
    d'un court de terre battue"""
    bg = 0x02
    im = Img(bg)
    # ciel du crépuscule : bleu tramé (rangées de blocs 2 et 3), puis rose
    # (plus doux que le magenta d'avant) jusqu'au sol (3.69 : bandes calées sur les blocs de 16 lignes, et
    # palettes de la tour qui contiennent le ciel ; avant, un rectangle de
    # nuit unie entourait la tour, le bas de la tour sortait en taches
    # beiges, et une bande de nuit séparait l'horizon du sol)
    for y in range(32, 96):
        for x in range(W):
            if y >= 64 or (x + y) % 2 == 0: im.put(x, y, 0x12 if y < 64 else 0x25)
    random.seed(7)
    n = 0
    while n < 24:                              # étoiles (hors de la colonne de la tour)
        x, y = random.randrange(W), random.randrange(30)
        if abs(x - 112) < 26: continue
        im.put(x, y, 0x30); n += 1
    # tour Eiffel (centrée), structure brune, lumières en deux groupes
    cx = 112
    def half_width(y):
        # de 2 px au sommet (y 6) à 34 px à la base (y 96), courbe
        t = (y - 6) / 90
        return 2 + 32 * t ** 2.2
    for y in range(6, 97):
        w = half_width(y)
        for x in range(int(cx - w), int(cx + w) + 1):
            edge = x <= cx - w + 2 or x >= cx + w - 2
            lattice = (x + y) % 4 == 0 or (x - y) % 4 == 0
            if y > 70 and abs(x - cx) < (y - 70) * 0.9:   # arche entre les pieds
                continue
            if edge or lattice or w < 6:
                im.put(x, y, 0x07)
    for y in (30, 58):                         # plateformes
        w = half_width(y) + 3
        im.rect(cx - w, y, cx + w, y + 2, 0x07)
    im.rect(cx - 1, 0, cx + 1, 6, 0x07)        # antenne
    random.seed(11)
    for k in range(70):                        # scintillement : 2 groupes de lumières
        y = random.randrange(8, 96)
        w = half_width(y)
        x = cx + random.uniform(-w, w)
        if y > 70 and abs(x - cx) < (y - 70) * 0.9: continue
        im.put(x, y, 0x38)
    # court de terre battue (premier plan), haies sombres de chaque côté
    im.rect(0, 96, 223, 127, 0x17)
    im.poly([(30, 127), (60, 98), (164, 98), (194, 127)], 0x26)
    for (x0, y0, x1, y1) in ((30, 127, 60, 98), (194, 127, 164, 98), (60, 98, 164, 98), (45, 112, 179, 112)):
        im.line(x0, y0, x1, y1, 0x30)
    im.line(112, 98, 112, 112, 0x30)
    # palette 0 (texte : lettre jaune pâle, ombre brune) : bas de la tour,
    # sur le rose ; 1 : ciel ; 2 : tour sur le ciel bleu, lumières qui
    # scintillent ; 3 : court
    pals = [[bg, 0x07, 0x25, 0x38], [bg, 0x12, 0x25, 0x30], [bg, 0x07, 0x12, 0x38], [bg, 0x26, 0x17, 0x30]]
    anim = (2, [0x38, 0x28])                   # la tour scintille
    return im, pals, anim

def london():
    """Martinbledon : Londres par beau temps. Big Ben (clocheton gothique,
    flèche et pinacles, grand cadran : la grande aiguille est un sprite qui
    tourne), le Parlement et ses tourelles, la Victoria Tower, la grande roue
    du London Eye ; au premier plan, un court de Wimbledon : bâche violette,
    gazon rayé, lignes blanches et filet"""
    bg = 0x21
    im = Img(bg)
    for (cx, cy, rx, ry) in ((62, 13, 16, 5), (76, 9, 10, 5), (150, 16, 20, 6), (166, 12, 10, 5)):
        im.ellipse(cx, cy, rx, ry, 0x30)       # nuages (3.69 : plus à droite du drapeau, qu'ils couvraient)
    # London Eye (à droite) : jante, rayons, nacelles, pieds en A
    ex, ey, er = 197, 50, 26             # (3.69 : jante hors du Parlement et dans l'image ; avant, elle mordait sur la dernière tourelle)
    for a in range(0, 360, 2):
        t = math.radians(a)
        im.put(ex + er * math.cos(t), ey + er * math.sin(t), 0x30)
        im.put(ex + (er - 1) * math.cos(t), ey + (er - 1) * math.sin(t), 0x30)
    for a in range(0, 360, 30):
        t = math.radians(a)
        im.line(ex, ey, ex + (er - 2) * math.cos(t), ey + (er - 2) * math.sin(t), 0x0F)
        im.rect(ex + er * math.cos(t) - 1, ey + er * math.sin(t) - 1, ex + er * math.cos(t) + 1, ey + er * math.sin(t) + 1, 0x30)
    im.line(ex, ey, ex - 14, 95, 0x0F); im.line(ex, ey, ex + 14, 95, 0x0F)
    # Victoria Tower (à gauche) : grosse tour carrée, tourelles d'angle, mât
    vx0, vx1, vtop = 8, 36, 30
    im.rect(vx0, vtop, vx1, 95, 0x37)
    for x in (vx0, vx1 - 3):
        im.rect(x, vtop - 8, x + 3, 95, 0x27)             # tourelles d'angle
        im.poly([(x - 1, vtop - 8), (x + 1.5, vtop - 14), (x + 4, vtop - 8)], 0x07)
    for y in range(vtop + 8, 92, 16):
        for x in range(16, vx1 - 4, 8):
            im.rect(x, y, x + 1, y + 7, 0x07)               # fenêtres en ogive
            im.put(x, y - 1, 0x07)
    im.line(22, vtop - 8, 22, vtop - 22, 0x07)              # mât et drapeau
    im.rect(23, vtop - 22, 30, vtop - 18, 0x07)
    # Parlement : façade gothique, tourelles régulières, fenêtres en ogive
    im.rect(36, 68, 168, 95, 0x37)
    for x in range(40, 168, 16):
        im.rect(x, 62, x + 2, 95, 0x27)                     # contreforts
        im.poly([(x - 1, 62), (x + 1, 55), (x + 3, 62)], 0x07)   # pinacles
    for x in range(44, 164, 4):
        if 94 <= x <= 132 or x % 16 == 8: continue
        for y in (72, 84):
            im.rect(x, y, x + 1, y + 7, 0x07)
            im.put(x, y - 1, 0x07); im.put(x + 1, y - 1, 0x07)
    im.rect(36, 92, 168, 95, 0x27)
    # Big Ben : tour, clocheton, cadran, flèche et pinacles
    tx0, tx1 = 98, 130
    im.rect(tx0, 30, tx1, 95, 0x37)
    for x in (tx0, tx1 - 2):
        im.rect(x, 30, x + 2, 95, 0x27)                     # arêtes
    for x in range(104, tx1 - 4, 8):
        im.line(x, 58, x, 92, 0x27)                         # nervures
    for y in range(64, 92, 8):
        for x in (108, 116):
            im.rect(x, y, x + 1, y + 4, 0x07); im.put(x, y - 1, 0x07)
    im.rect(tx0, 30, tx1, 63, 0x27)                         # étage de l'horloge : pierre dorée (même palette que le cadran)
    im.rect(tx0 - 3, 24, tx1 + 3, 30, 0x27)                 # corniche du beffroi
    im.ellipse(114, 42, 14, 14, 0x27)                       # cadran (doré) : la grande aiguille est un sprite
    im.ellipse(114, 42, 12, 12, 0x30)
    for k in range(12):
        a = k * math.pi / 6
        im.put(114 + 10 * math.cos(a), 42 + 10 * math.sin(a), 0x0F)
        if k % 3 == 0:
            im.put(114 + 9 * math.cos(a), 42 + 9 * math.sin(a), 0x0F)
    im.line(114, 42, 118, 46, 0x0F); im.line(115, 42, 119, 46, 0x0F)   # petite aiguille
    im.rect(tx0 + 2, 14, tx1 - 2, 24, 0x37)                 # clocheton (beffroi)
    for x in range(104, tx1 - 3, 8):
        im.rect(x, 16, x + 2, 22, 0x07)                     # baies du beffroi
    im.poly([(tx0, 14), (114, -2), (tx1, 14)], 0x07)        # flèche
    for x in (tx0 + 1, tx1 - 3):
        im.poly([(x - 1, 14), (x + 1, 6), (x + 3, 14)], 0x27)   # pinacles
    im.rect(113, -2, 115, 2, 0x27)                          # croix dorée
    # premier plan : bâche violette de Wimbledon, gazon rayé, lignes, filet
    im.rect(0, 96, 223, 111, 0x14)
    im.rect(0, 97, 223, 97, 0x30)                           # liserés blancs de la bâche
    im.rect(0, 110, 223, 110, 0x30)
    for y in range(112, 128):
        for x in range(W):
            im.put(x, y, 0x2A if (x // 16) % 2 else 0x1A)
    im.rect(0, 125, 223, 126, 0x30)                         # ligne de fond
    im.rect(16, 116, 207, 116, 0x30)                        # ligne de service
    im.rect(112, 116, 112, 126, 0x30)                       # ligne médiane
    pals = [[bg, 0x0F, 0x27, 0x30], [bg, 0x37, 0x27, 0x07], [bg, 0x1A, 0x2A, 0x30], [bg, 0x30, 0x14, 0x0F]]
    anim = None
    return im, pals, anim

def newyork():
    """US Opaul : la statue de la Liberté brandit une raquette devant les
    gratte-ciel de New York la nuit ; les fenêtres s'allument et s'éteignent"""
    bg = 0x01
    im = Img(bg)
    random.seed(3)
    for _ in range(12):
        im.put(random.randrange(W), random.randrange(40), 0x30)
    # gratte-ciel (à droite de la statue) : tours fines séparées par le ciel,
    # hauteurs variées, et trois silhouettes célèbres : l'Empire State
    # Building (gradins et antenne), le Chrysler Building (couronne en arcs,
    # flèche) et une tour effilée façon One World Trade Center
    G = 0x00
    def windows(x0, x1, top, bottom):
        # fenêtres de 1 x 2 px sur une grille fixe de l'écran (colonnes x = 4k + 1,
        # étages y = 4k + 1) ; chaque tuile prend l'un de 3 motifs d'éclairage :
        # peu de tuiles différentes. Deux groupes de couleurs (scintillement).
        for wy in range(top + 3, bottom - 2):
            if wy % 4 != 1: continue
            for wx in range(x0 + 2, x1 - 1):
                if wx % 4 != 1: continue
                pat = ((wx // 8) * 5 + (wy // 8) * 3) % 3
                lit = (pat == 0) or (pat == 1 and (wx // 4 + wy // 4) % 2 == 0) or (pat == 2 and (wy // 4) % 2 == 0)
                if lit:
                    im.rect(wx, wy, wx, wy + 1, 0x38 if (wx // 8) % 2 else 0x28)
    random.seed(9)
    towers = [(88, 12, 44, 'f'), (100, 12, 72, 'f'), (116, 8, 52, 'f'), (128, 20, 96, 'empire'),
              (152, 8, 60, 'f'), (164, 12, 88, 'chrysler'), (180, 8, 48, 'f'),
              (192, 16, 80, 'wtc'), (212, 12, 60, 'f')]
    for (x, w, h, kind) in towers:
        top = 112 - h
        x1 = x + w - 1
        if kind == 'empire':
            im.rect(x, top + 26, x1, 111, G)                  # base
            im.rect(x + 3, top + 14, x1 - 3, top + 26, G)     # premier gradin
            im.rect(x + 6, top + 6, x1 - 6, top + 14, G)      # second gradin
            im.rect(x + 9, top - 10, x1 - 9, top + 6, G)      # flèche et antenne
            windows(x, x1, top + 26, 111); windows(x + 3, x1 - 3, top + 14, top + 26)
            im.put(x + 10, top - 12, 0x38)                    # feu de l'antenne
        elif kind == 'chrysler':
            im.rect(x, top + 16, x1, 111, G)
            cx = (x + x1) / 2
            for k in range(4):                                # couronne en arcs, lumineuse
                r = (w // 2) - 2 * k
                for a in range(0, 181, 15):
                    t = math.radians(a)
                    im.put(cx + r * math.cos(t), top + 16 - k * 4 - r * 0.6 * math.sin(t), 0x38)
            im.line(cx, top + 2, cx, top - 12, G)              # flèche
            im.poly([(x + 2, top + 16), (cx, top), (x1 - 1, top + 16)], G)
            for k in range(4):
                r = (w // 2) - 2 * k - 1
                for a in range(0, 181, 30):
                    t = math.radians(a)
                    im.put(cx + r * math.cos(t), top + 14 - k * 4 - r * 0.5 * math.sin(t), 0x38)
            windows(x, x1, top + 16, 111)
        elif kind == 'wtc':
            im.poly([(x, 112), (x + 4, top), (x1 - 3, top), (x1 + 1, 112)], G)   # tour effilée
            im.line((x + x1) // 2, top, (x + x1) // 2, top - 14, G)             # antenne
            windows(x + 2, x1 - 2, top + 2, 111)
        else:
            im.rect(x, top, x1, 111, G)
            if h >= 60:
                im.rect(x + w // 2 - 1, top - 6, x + w // 2, top - 1, G)        # petite antenne
            windows(x, x1, top, 111)
    # eau de la baie (motif régulier)
    for y in range(112, 128):
        for x in range(W):
            im.put(x, y, 0x12 if (x % 8 == (y // 2) % 8) else 0x02)
    # statue (x 16 à 95) : socle, robe verte, tête couronnée, bras levé, raquette
    sx = 46
    im.poly([(sx - 20, 112), (sx - 16, 98), (sx + 16, 98), (sx + 20, 112)], 0x1B)   # socle (3.69 : posé sur l'eau ; avant, il descendait jusqu'en bas et l'eau à côté, d'une autre palette, sortait en trou)
    im.rect(sx - 18, 96, sx + 18, 99, 0x2B)
    im.poly([(sx - 14, 96), (sx - 9, 50), (sx + 9, 50), (sx + 14, 96)], 0x2B)       # robe
    for k in range(5):
        im.line(sx - 8 + 4 * k, 56, sx - 11 + 5.5 * k, 95, 0x1B)                    # plis
    im.rect(sx - 11, 62, sx - 4, 70, 0x1B)                                         # tablette
    im.ellipse(sx, 43, 6, 7, 0x2B)                                                 # tête
    im.put(sx - 2, 42, 0x1B); im.put(sx + 2, 42, 0x1B)                             # yeux
    for k in range(7):                                                             # couronne
        a = math.pi * (1.1 + 0.13 * k)
        im.line(sx, 38, sx + 11 * math.cos(a), 38 + 11 * math.sin(a), 0x2B)
    for d in range(4):                                                             # bras levé (épais)
        im.line(sx + 5 + d, 54, sx + 18 + d, 30, 0x2B)
    im.rect(sx + 17, 24, sx + 20, 31, 0x1B)                                         # manche
    rcx, rcy = sx + 19, 13                                                         # tamis : de y 2 à 24
    for k in range(-6, 7, 3):                                                      # cordage blanc
        im.line(rcx + k, rcy - 8, rcx + k, rcy + 8, 0x30)
        im.line(rcx - 7, rcy + k, rcx + 7, rcy + k, 0x30)
    for y in range(0, 26):                                                         # cadre du tamis
        for x in range(rcx - 11, rcx + 12):
            r = ((x - rcx) / 10) ** 2 + ((y - rcy) / 11) ** 2
            r2 = ((x - rcx) / 8) ** 2 + ((y - rcy) / 9) ** 2
            if r <= 1 and r2 > 1: im.put(x, y, 0x1B)
            elif r2 <= 1 and im.p[y][x] != 0x30: im.put(x, y, bg)
    pals = [[bg, 0x0F, 0x10, 0x30], [bg, 0x00, 0x38, 0x28], [bg, 0x1B, 0x2B, 0x30], [bg, 0x02, 0x12, 0x30]]
    anim = (1, [0x38, 0x28])                   # les fenêtres scintillent
    return im, pals, anim

def alps():
    """Margaux-les-Neiges (glace) : les Alpes en hiver, un sommet pointu enneigé,
    des sapins, un chalet ; au premier plan, un court de tennis sur une
    patinoire. La neige tombe (sprites)"""
    bg = 0x21
    im = Img(bg)
    for (cx, cy, rx, ry) in ((30, 14, 16, 5), (46, 11, 10, 5)):
        im.ellipse(cx, cy, rx, ry, 0x30)        # nuages
    # montagnes (rangées de blocs 0 à 3) : roche grise, versant à l'ombre, neige
    def mountain(px, py, left, right, base=64):
        im.poly([(px - left, base), (px, py), (px + right, base)], 0x10)
        im.poly([(px, py), (px + right, base), (px + right * 0.35, base)], 0x00)   # versant à l'ombre
        # neige du sommet : bord dentelé
        for y in range(py, base):
            t = (y - py) / (base - py)
            if t > 0.42 + (0.06 if (y // 4) % 2 else 0): continue
            x0, x1 = px - left * t, px + right * t
            im.rect(x0, y, x1, y, 0x30)
    mountain(176, 22, 60, 50)
    mountain(40, 18, 52, 44)
    mountain(104, 2, 46, 38)                     # le grand sommet pointu, au centre
    # champ de neige et sapins (rangées 4 et 5)
    im.rect(0, 64, 223, 95, 0x30)
    def pine(x, y, h):
        for k in range(3):                       # trois étages de branches
            top = y + k * h // 4
            w = 3 + k * 3
            im.poly([(x - w, top + h // 3), (x, top), (x + w + 1, top + h // 3)], 0x09)
            im.rect(x - w + 1, top + h // 3 - 1, x + w - 1, top + h // 3 - 1, 0x1A)
        im.rect(x, y + h - 2, x + 1, y + h + 1, 0x09)
    for (x, y, h) in ((8, 66, 26), (22, 70, 22), (36, 64, 28), (52, 70, 22), (66, 67, 24),
                      (80, 72, 20), (138, 70, 22), (150, 66, 26), (214, 68, 24)):
        pine(x, y, h)
    # chalet (à droite) : bois, toit chargé de neige, balcon, fenêtres
    cx0, cx1 = 164, 206
    im.rect(cx0, 78, cx1, 95, 0x17)
    for y in range(80, 95, 3):
        im.rect(cx0, y, cx1, y, 0x07)            # planches
    im.poly([(cx0 - 6, 80), (185, 64), (cx1 + 7, 80)], 0x07)   # toit
    im.line(cx0 - 6, 79, 185, 64, 0x30); im.line(cx0 - 5, 79, 185, 65, 0x30)   # neige sur le bord du toit
    im.line(185, 64, cx1 + 7, 79, 0x30); im.line(185, 65, cx1 + 6, 79, 0x30)
    im.rect(182, 70, 188, 76, 0x30); im.rect(184, 72, 186, 75, 0x07)   # lucarne
    for x in (169, 195):
        im.rect(x, 82, x + 7, 89, 0x30)          # fenêtres (cadres blancs)
        im.rect(x + 2, 84, x + 5, 87, 0x07)
    im.rect(181, 84, 189, 95, 0x07)              # porte
    im.rect(183, 86, 187, 95, 0x17)
    # premier plan : bandes de la patinoire, glace, court de tennis tracé dessus
    im.rect(0, 96, 223, 111, 0x30)               # bandes blanches
    im.rect(0, 102, 223, 104, 0x16)              # liseré rouge
    im.rect(0, 110, 223, 111, 0x3C)
    for y in range(112, 128):
        for x in range(W):
            im.put(x, y, 0x3C)
    for x in range(0, W, 32):                    # reflets de la glace
        im.line(x + 2, 123, x + 6, 119, 0x30)
    im.rect(0, 125, 223, 126, 0x16)              # ligne de fond (rouge sur la glace)
    im.rect(16, 116, 207, 116, 0x16)             # ligne de service
    im.rect(112, 116, 112, 126, 0x16)            # ligne médiane
    # (3.68 : la palette 0 sert aussi au texte, couleur 3 avec ombre couleur 1 :
    # le chalet en premier, texte blanc ombré de brun ; avant, gris ombré de blanc, flou)
    pals = [[bg, 0x07, 0x17, 0x30], [bg, 0x09, 0x1A, 0x30], [bg, 0x30, 0x10, 0x00], [bg, 0x3C, 0x30, 0x16]]
    anim = None                                  # la neige tombe : sprites (gmintro.c)
    return im, pals, anim

def rio():
    """Rio de Bruneiro (plage) : la baie de Rio, le Pain de Sucre et son
    téléphérique, le Corcovado et sa statue ; la mer qui scintille, la
    plage et son filet, les palmiers, et la célèbre promenade aux vagues
    noires et blanches"""
    bg = 0x21
    im = Img(bg)
    for (cx, cy, rx, ry) in ((120, 12, 16, 5), (136, 9, 9, 4), (208, 8, 12, 4)):
        im.ellipse(cx, cy, rx, ry, 0x30)
    # Corcovado (à droite) : montagne et statue aux bras ouverts
    # (3.69 : sommet à la ligne 16, statue blanche au-dessus, seule dans
    # sa rangée de blocs ; avant, brune, elle partageait les blocs du
    # sommet et sortait marron sur fond noir)
    im.poly([(128, 80), (176, 20), (186, 16), (196, 20), (224, 46), (224, 80)], 0x0A)
    im.poly([(150, 80), (176, 24), (186, 20), (200, 32), (190, 80)], 0x1A)
    im.rect(184, 4, 187, 15, 0x30)               # statue
    im.rect(178, 6, 193, 7, 0x30)                # bras
    im.rect(184, 2, 187, 3, 0x30)                # tête
    # Morro da Urca (petit) et Pain de Sucre (grand dôme)
    im.ellipse(16, 80, 30, 30, 0x0A, half='top')   # (3.69 : jusqu'à la mer ; avant, le ciel passait dessous)
    im.poly([(44, 80), (52, 40), (62, 24), (76, 20), (88, 26), (98, 44), (108, 80)], 0x17)
    # végétation au pied, qui suit la pente du rocher (3.69 : avant, deux
    # triangles verts en dents ; les stries brun foncé, hors palette, ne
    # sortaient pas)
    for x in range(44, 109):
        top = int(68 + 3 * math.sin(x / 3.0) + 2 * math.sin(x / 7.0))
        for y in range(top, 80):
            if im.p[y][x] == 0x17: im.put(x, y, 0x0A)
    # téléphérique : câble du Morro au sommet, cabine
    im.line(18, 50, 74, 20, 0x0F)
    im.rect(42, 38, 47, 43, 0x0F); im.rect(43, 39, 46, 41, 0x30); im.line(44, 36, 44, 37, 0x0F)
    # mer (rangées 5 et 6) : reflets en 3 tons qui tournent
    for y in range(80, 96):                      # (3.69 : plus calme, motif de 32 px qui se répète : peu de tuiles ; avant, damier en 3 tons)
        for x in range(W):
            r = y // 4
            if y % 4 == 1 and (x + 8 * (r % 4)) % 32 < 10: c = 0x2C
            elif y % 4 == 3 and (x + 16 * (r % 2)) % 32 < 3: c = 0x30
            else: c = 0x11
            im.put(x, y, c)
    # plage, filet de beach-tennis
    im.rect(0, 96, 223, 111, 0x37)               # (3.69 : plage dès la ligne 96, bord de bloc : la mer de la rangée de blocs du sable sortait en ciel)
    for x in range(0, W, 8):
        im.put(x + 3, 104, 0x27); im.put(x + 7, 108, 0x27)
    im.rect(64, 97, 65, 109, 0x27); im.rect(160, 97, 161, 109, 0x27)   # poteaux
    im.rect(66, 98, 159, 98, 0x30)
    for y in range(100, 107, 2):
        im.rect(66, y, 159, y, 0x30)              # mailles du filet
    for x in range(68, 159, 4):
        im.rect(x, 98, x, 106, 0x30)
    im.rect(16, 109, 207, 109, 0x30)             # ligne tracée dans le sable
    # palmiers (bords) : tronc courbe, palmes
    # (3.69 : plantés sur les collines, le tronc s'arrête à la mer ; avant,
    # il la traversait et la mer, d'une autre palette, sortait en traits blancs)
    def palm(x, top, lean):
        for y in range(top, 80):
            t = (80 - y) / (80 - top)
            xx = x + lean * t * t
            im.rect(xx, y, xx + 2, y, 0x17)
            if y % 4 == 0: im.put(xx + 1, y, 0x07)
        hx = x + lean
        for (dx, dy) in ((-14, 6), (-10, -6), (0, -9), (10, -6), (14, 6), (-6, 10), (7, 10)):
            im.line(hx + 1, top, hx + 1 + dx, top + dy, 0x0A)
            im.line(hx + 1, top + 1, hx + 1 + dx, top + dy + 1, 0x1A)
    palm(10, 56, 6)
    palm(206, 50, -8)
    # promenade de Copacabana : vagues noires et blanches (rangées 7)
    for y in range(112, 128):
        for x in range(W):
            w = 4 * math.sin((x % 32) / 32 * 2 * math.pi)
            band = int((y - 112 + w + 8) // 4) % 2
            im.put(x, y, 0x0F if band else 0x30)
    # (la mer en dernier : à égalité, un bloc prend la première palette ; les
    # nuages ne doivent pas prendre celle de la mer, qui tourne)
    # (3.68 : la palette 0 sert aussi au texte, couleur 3 avec ombre couleur 1 :
    # noir, brun, blanc en premier ; avant, brun ombré de vert foncé, flou)
    pals = [[bg, 0x0F, 0x07, 0x30], [bg, 0x37, 0x27, 0x30], [bg, 0x0A, 0x1A, 0x17], [bg, 0x11, 0x2C, 0x30]]
    anim = (3, [0x2C, 0x30])                     # la mer scintille (vaguelettes et reflets ; le fond reste bleu)
    return im, pals, anim

def bercy():
    """Deborcy Masters (moquette, en salle) : le palais omnisports de Bercy la
    nuit, ses pentes de gazon et sa charpente, les projecteurs qui balaient
    le ciel ; la Seine reflète les lumières"""
    bg = 0x0F
    im = Img(bg)
    random.seed(5)
    for _ in range(14):
        im.put(random.randrange(W), random.randrange(28), 0x30)
    # projecteurs : 3 faisceaux de 3 couleurs qui tournent (balayage)
    # (3.69 : un projecteur par faisceau, sur le toit ; avant, les trois
    # partaient du même point et y faisaient une tache sombre)
    for (x0, x1, c) in ((84, 24, 0x31), (112, 112, 0x11), (140, 200, 0x01)):
        for k in range(-4, 5):
            im.line(x0 + k * 0.3, 30, x1 + k * 3, 0, c)
    # palais : pyramide tronquée, pentes de gazon rayées, charpente et verrière
    # (3.68 : le gazon s'arrête sous la rangée de lumières, ses coins ne
    # dépassent plus à côté de la charpente)
    im.poly([(16, 96), (56, 48), (168, 48), (208, 96)], 0x0A)
    for k in range(0, 48, 6):                    # rayures du gazon
        y = 96 - k
        x0 = 16 + 40 * k / 48; x1 = 208 - 40 * k / 48
        im.rect(x0, y, x1, y + 2, 0x1A)
    im.rect(64, 32, 160, 47, 0x00)              # charpente
    for x in range(64, 160, 8):                  # (3.68 : la dernière ferme dépassait à droite)
        im.line(x, 32, x + 4, 47, 0x10)
        im.line(x + 8, 32, x + 4, 47, 0x10)
    im.rect(64, 32, 160, 33, 0x10)
    im.rect(56, 48, 168, 51, bg)                 # (3.69 : bandeau noir, de la palette du gazon ; le gris d'avant sortait en vert)
    for x in range(60, 168, 8):
        im.rect(x, 49, x + 3, 50, 0x38)          # lumières de la verrière
    # enseigne « DEBORCY » (lettres de 5 x 7, sur la pente)
    font = {'B': ['1110', '1001', '1110', '1001', '1110'], 'E': ['1111', '1000', '1110', '1000', '1111'],
            'R': ['1110', '1001', '1110', '1010', '1001'], 'C': ['0111', '1000', '1000', '1000', '0111'],
            'Y': ['1001', '1001', '0111', '0001', '0110'], 'D': ['1110', '1001', '1001', '1001', '1110'],
            'O': ['0110', '1001', '1001', '1001', '0110']}
    x = 78
    for ch in 'DEBORCY':
        for j, row in enumerate(font[ch]):
            for i, b in enumerate(row):
                if b == '1': im.rect(x + i * 2, 66 + j * 2, x + i * 2 + 1, 66 + j * 2 + 1, 0x38)
        x += 10
    # entrées éclairées au pied
    for x in range(32, 196, 24):
        im.rect(x, 88, x + 9, 95, 0x38)
        im.rect(x + 2, 90, x + 7, 95, bg)            # (3.69 : portes ouvertes, noires ; le gris d'avant sortait en vert)
    # Seine : reflets jaunes et bleus
    # (3.69 : eau sombre, vaguelettes, et le reflet de chaque entrée qui
    # s'étire dans l'eau ; avant, des diagonales et des points jaunes au hasard)
    for y in range(96, 128):
        for x in range(W):
            r = y // 4
            c = 0x12 if y % 4 == 2 and (x + 8 * (r % 4)) % 32 < 10 else 0x02
            d = x - 32 - 24 * ((x - 32) // 24)
            if 32 <= x < 200 and 2 <= d < 8 and y % 3 == 1 and (y - 96) < 18 - abs(d - 4.5) * 4: c = 0x28
            im.put(x, y, c)
    pals = [[bg, 0x0A, 0x1A, 0x38], [bg, 0x00, 0x10, 0x38], [bg, 0x31, 0x11, 0x01], [bg, 0x02, 0x12, 0x28]]
    anim = (2, [0x31, 0x11, 0x01])               # les projecteurs balaient le ciel
    return im, pals, anim

def sewer():
    """(3.87) London Rat Open, au Ratodrome : la sortie d'un grand égout de
    Londres, la nuit. Voûte de briques, et par l'arche, la Tamise et le
    Tower Bridge éclairé sous la lune ; le canal vert sort du tunnel entre
    deux quais où des rats, raquette en main, attendent sous les lanternes à
    gaz"""
    bg = 0x0F
    im = Img(bg)
    # mur de briques (motif de 8 x 8 : briques décalées, joints gris)
    for y in range(H):
        for x in range(W):
            ry = y % 8
            im.put(x, y, 0x00 if (ry == 3 or ry == 7 or (x + (0 if ry < 4 else 4)) % 8 == 7) else 0x07)
    # arche (demi-cercle sur deux piédroits) : la nuit de Londres
    cx, top, rx = 112, 34, 64
    for y in range(top, 112):
        for x in range(cx - rx, cx + rx):
            if y >= top + rx * 0.55 or ((x - cx) / rx) ** 2 + ((y - top - rx * 0.55) / (rx * 0.55)) ** 2 <= 1:
                im.put(x, y, 0x01)
    for a in range(0, 181, 3):                    # claveaux de l'arche (briques plus claires)
        t = math.radians(a)
        for r in range(0, 5):
            im.put(cx + (rx + r) * math.cos(t), top + rx * 0.55 - (rx * 0.55 + r) * math.sin(t), 0x27)
    for x in (cx - rx - 5, cx + rx):
        im.rect(x, top + rx * 0.55, x + 4, 111, 0x27)
    im.ellipse(150, 50, 7, 7, 0x38)               # lune
    # Tower Bridge : deux tours, passerelles, tablier ; fenêtres allumées
    for tx in (76, 132):
        im.rect(tx, 54, tx + 14, 100, 0x00)
        im.poly([(tx - 1, 54), (tx + 7, 42), (tx + 15, 54)], 0x00)
        for wy in (62, 74, 86):
            im.rect(tx + 4, wy, tx + 5, wy + 3, 0x38); im.rect(tx + 9, wy, tx + 10, wy + 3, 0x38)
    im.rect(90, 58, 132, 61, 0x00)                # passerelle haute
    im.rect(48, 92, 176, 95, 0x00)                # tablier
    for x in range(52, 176, 12): im.rect(x, 93, x + 1, 94, 0x38)   # lampadaires du pont
    # canal : eau verte qui sort du tunnel, rides claires, reflets du pont
    for y in range(100, 128):
        for x in range(40, 184):
            r = y % 8
            c = 0x1A if (r == 2 and (x + y * 3) % 16 < 5) or (r == 6 and (x + 8 + y * 3) % 16 < 3) else 0x0A
            if y < 116 and (x - 52) % 12 < 2 and y % 3 == 1: c = 0x2A
            im.put(x, y, c)
    # quais (pierre grise, bord clair, joints) à gauche et à droite
    for (x0, x1) in ((0, 39), (184, 223)):
        im.rect(x0, 104, x1, 127, 0x00)
        im.rect(x0, 104, x1, 105, 0x10)
        for y in range(112, 128, 8):
            im.rect(x0, y, x1, y, 0x0F)
    # lanternes à gaz (flamme verte) au bord des quais
    for lx in (35, 188):
        im.rect(lx, 74, lx + 1, 103, 0x00)
        im.rect(lx - 3, 64, lx + 4, 73, 0x00)
        im.rect(lx - 2, 65, lx + 3, 72, 0x2A)
    # rats debout sur les quais, raquette en main (fourrure grise, ventre,
    # yeux et raquette blancs)
    for (cx2, fl) in ((10, 1), (24, 1), (199, -1), (213, -1)):
        im.line(cx2 - 4 * fl, 102, cx2 - 9 * fl, 96, 0x10); im.line(cx2 - 9 * fl, 96, cx2 - 8 * fl, 90, 0x10)   # queue
        im.ellipse(cx2, 95, 4, 7, 0x10)            # corps
        im.ellipse(cx2 + 1 * fl, 97, 2, 4, 0x30)   # ventre
        im.ellipse(cx2 + 1 * fl, 84, 3.5, 3.5, 0x10)   # tête
        im.rect(cx2 + 4 * fl - (1 if fl < 0 else 0), 84, cx2 + 5 * fl - (0 if fl > 0 else -1), 85, 0x10)   # museau
        im.ellipse(cx2 - 1 * fl, 80, 1.5, 1.5, 0x10)   # oreille
        im.put(cx2 + 2 * fl, 83, 0x30)             # œil
        im.rect(cx2 - 3, 102, cx2 - 1, 103, 0x10); im.rect(cx2 + 1, 102, cx2 + 3, 103, 0x10)   # pattes
        im.line(cx2 + 4 * fl, 93, cx2 + 6 * fl, 86, 0x30)   # manche
        im.ellipse(cx2 + 7 * fl, 82, 2.5, 3.5, 0x30)   # tamis
        im.ellipse(cx2 + 7 * fl, 82, 1, 2, 0x00)
    # (le nom du tournoi est écrit au-dessus de l'image : pas d'enseigne)
    pals = [[bg, 0x07, 0x00, 0x27], [bg, 0x01, 0x00, 0x38], [bg, 0x0A, 0x1A, 0x2A], [bg, 0x00, 0x10, 0x30]]
    anim = (2, [0x2A, 0x1A, 0x0A])               # l'eau et le gaz scintillent
    return im, pals, anim

# images 0 à 3 : le Grand Martinot ; 4 à 6 : tournois ajoutés par le Martinworld Tour ; 7 : le Ratodrome (3.87)
SCENES = [sydney, paris, london, newyork, alps, rio, bercy, sewer]
BANK2_FROM = 4      # tuiles, tables de noms et attributs des images 4 à 6 : banque 6

# --------------------------------------------------------------------------
def quantize(im, pals):
    """palette de chaque bloc 16 x 16 (index 0..3) et image en indices 0..3"""
    attr = [[0] * (W // 16) for _ in range(H // 16)]
    out = [[0] * W for _ in range(H)]
    for by in range(H // 16):
        for bx in range(W // 16):
            best, bp = None, 0
            for p, pal in enumerate(pals):
                err = 0
                for y in range(by * 16, by * 16 + 16):
                    for x in range(bx * 16, bx * 16 + 16):
                        c = im.p[y][x]
                        err += min(dist(c, q) for q in pal)
                if best is None or err < best:
                    best, bp = err, p
            attr[by][bx] = bp
            pal = pals[bp]
            for y in range(by * 16, by * 16 + 16):
                for x in range(bx * 16, bx * 16 + 16):
                    c = im.p[y][x]
                    out[y][x] = min(range(4), key=lambda i: dist(c, pal[i]))
    return attr, out

def tiles_of(out):
    tiles = []
    for ty in range(H // 8):
        for tx in range(W // 8):
            tiles.append(tuple(tuple(out[ty * 8 + y][tx * 8:tx * 8 + 8]) for y in range(8)))
    return tiles

def tdist(a, b):
    return sum(1 for y in range(8) for x in range(8) if a[y][x] != b[y][x])

def reduce_tiles(tiles, MAX_TILES=MAX_TILES):
    """tuiles uniques ; au-delà de MAX_TILES, fusion des plus proches (la
    moins utilisée remplacée par sa voisine la plus ressemblante)"""
    uniq = list(dict.fromkeys(tiles))
    use = {t: tiles.count(t) for t in uniq}
    repl = {}
    while len(uniq) > MAX_TILES:
        uniq.sort(key=lambda t: use[t])
        t = uniq.pop(0)
        near = min(uniq, key=lambda u: tdist(t, u))
        repl[t] = near
        use[near] += use[t]
        for k, v in list(repl.items()):
            if v == t: repl[k] = near
    idx = {t: FIRST_TILE + i for i, t in enumerate(uniq)}
    nt = [idx[repl.get(t, t)] for t in tiles]
    return uniq, nt, len(repl)

def encode(t):
    lo, hi = [], []
    for y in range(8):
        a = b = 0
        for x in range(8):
            a |= (t[y][x] & 1) << (7 - x)
            b |= ((t[y][x] >> 1) & 1) << (7 - x)
        lo.append(a); hi.append(b)
    return bytes(lo + hi)

def tz_pack(b):
    """tuile pour tz_unpack (crt0.s) : masque de 16 bits (bit i à 1 : l'octet
    i répète le précédent, 0 avant le premier), puis les octets nouveaux"""
    m, out, prev = 0, bytearray(), 0
    for i, v in enumerate(b):
        if v == prev: m |= 1 << i
        else: out.append(v)
        prev = v
    return bytes([m & 255, m >> 8]) + bytes(out)

def rle(d):
    """format de vram_unrle (crt0.s) : marqueur (octet le moins fréquent),
    puis octets ; M,v,n = v répété n fois ; M,x,0 = fin"""
    cnt = [0] * 256
    for v in d: cnt[v] += 1
    m = min(range(256), key=lambda v: cnt[v])
    out, i = [m], 0
    while i < len(d):
        j = i
        while j < len(d) and d[j] == d[i] and j - i < 255: j += 1
        if j - i >= 4 or d[i] == m: out += [m, d[i], j - i]
        else: out += d[i:j]
        i = j
    return out + [m, 0, 0]


# (3.86) compression LZ (tools/lzv.py, décodée par vram_unlz) à la place du RLE
import sys as _sys
_sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lzv
rle = lzv.encode

def c_array(name, data):
    s = 'const unsigned char %s[%d] = {\n' % (name, len(data))
    for i in range(0, len(data), 16):
        s += '  ' + ','.join('0x%02X' % v for v in data[i:i + 16]) + ',\n'
    return s + '};\n'

src = ['/* Fichier généré par tools/gen_gm.py — ne pas modifier. */',
       '/* Images des écrans d\'annonce du Grand Martinot et du Martinworld Tour (banque 14 ;',
       '   tuiles, tables de noms et attributs des images 4 à 6 : assets_gm2.c, banque 6). */', '']
src2 = ['/* Fichier généré par tools/gen_gm.py — ne pas modifier. */',
        '/* Images 4 à 6 des écrans d\'annonce (Martinworld Tour) : banque 6. */', '']
ntiles = []
preview = []
for k, scene in enumerate(SCENES):
    im, pals, anim = scene()
    attr, out = quantize(im, pals)
    tiles = tiles_of(out)
    uniq, nt, merged = reduce_tiles(tiles, 128 if scene is sewer else MAX_TILES)   # (3.87) égout : 128 tuiles (place en banque 6)
    # attributs de l'écran entier (rangées 6 à 21, colonnes 2 à 29 : image)
    at = bytearray(64)
    for by in range(15):            # blocs 16 x 16 de l'écran (rangées de 2 tuiles)
        for bx in range(16):
            ty, tx = by * 2, bx * 2
            p = 0
            if 6 <= ty < 22 and 2 <= tx < 30:
                p = attr[(ty - 6) // 2][(tx - 2) // 2]
            i = (by // 2) * 8 + bx // 2
            q = (by & 1) * 2 + (bx & 1)
            at[i] |= p << (q * 2)
    dst = src if k < BANK2_FROM else src2
    # (3.69) tuiles empaquetées (tz_unpack), carte en rangées complètes
    # (rangées 6 à 21, colonnes 0, 1, 30 et 31 : tuile 0) et attributs en RLE
    # (bank_unrle) ; avant : tout brut
    dst.append(c_array('gm_chr%d' % k, b''.join(tz_pack(encode(t)) for t in uniq)))
    full = []
    for ty in range(16):
        full += [0, 0] + list(nt[ty * 28:ty * 28 + 28]) + [0, 0]
    dst.append(c_array('gm_nt%d' % k, bytes(rle(full))))
    dst.append(c_array('gm_at%d' % k, bytes(rle(at))))
    if k >= BANK2_FROM:
        src.append('extern const unsigned char gm_chr%d[], gm_nt%d[], gm_at%d[];' % (k, k, k))
    ntiles.append(len(uniq))
    src.append(c_array('gm_pal%d' % k, bytes(c for p in pals for c in p)))
    a = anim or (0, [])
    src.append(c_array('gm_anim%d' % k, bytes([a[0], len(a[1])] + a[1] + [0] * (3 - len(a[1])))))
    print('%-8s %3d tuiles (%d fusionnées)' % (scene.__name__, len(uniq), merged))
    # aperçu : rendu avec les palettes, tuiles fusionnées comprises
    rgb = []
    for ty in range(16):
        for y in range(8):
            row = []
            for tx in range(28):
                t = uniq[nt[ty * 28 + tx] - FIRST_TILE]
                p = pals[attr[ty // 2][tx // 2]]
                row += [PAL[p[t[y][x]]] for x in range(8)]
            rgb.append(row)
    preview.append(rgb)
# grande aiguille de Big Ben : 3 tuiles de sprite (couleur 1), retournées
# pour 8 directions : verticale (colonne 4), diagonale, horizontale (rangée 4) ;
# puis un flocon de neige (Margaux-les-Neiges)
hand_v = [[1 if x == 4 else 0 for x in range(8)] for y in range(8)]
hand_d = [[1 if x == 7 - y else 0 for x in range(8)] for y in range(8)]
hand_h = [[1 if y == 4 else 0 for x in range(8)] for y in range(8)]
flake = [[1 if (x, y) in ((3, 2), (2, 3), (3, 3), (4, 3), (3, 4)) else 0 for x in range(8)] for y in range(8)]
src.append(c_array('gm_hand', b''.join(encode(tuple(map(tuple, t))) for t in (hand_v, hand_d, hand_h, flake))))
N = len(SCENES)
lst = lambda name: ', '.join('%s%d' % (name, k) for k in range(N))
src.append('const unsigned char gm_ntiles[%d] = { %s };' % (N, ', '.join(map(str, ntiles))))
src.append('const unsigned char gm_bank[%d] = { %s };' % (N, ', '.join('14' if k < BANK2_FROM else '6' for k in range(N))))
src.append('const unsigned char * const gm_chr[%d] = { %s };' % (N, lst('gm_chr')))
src.append('const unsigned char * const gm_nt[%d] = { %s };' % (N, lst('gm_nt')))
src.append('const unsigned char * const gm_at[%d] = { %s };' % (N, lst('gm_at')))
src.append('const unsigned char * const gm_pal[%d] = { %s };' % (N, lst('gm_pal')))
src.append('const unsigned char * const gm_anim[%d] = { %s };' % (N, lst('gm_anim')))
with open(os.path.join(ROOT, 'src', 'assets_gm.c'), 'w') as f:
    f.write('\n'.join(src) + '\n')
with open(os.path.join(ROOT, 'src', 'assets_gm2.c'), 'w') as f:
    f.write('\n'.join(src2) + '\n')
try:
    from PIL import Image
    img = Image.new('RGB', (W * 2 + 8, H * 4 + 24), (255, 255, 255))
    for k, rgb in enumerate(preview):
        ox, oy = (k % 2) * (W + 8), (k // 2) * (H + 8)
        for y in range(H):
            for x in range(W):
                img.putpixel((ox + x, oy + y), rgb[y][x])
    img = img.resize((img.size[0] * 2, img.size[1] * 2), Image.NEAREST)
    img.save(os.path.join(ROOT, 'assets', 'preview_gm.png'))
except ImportError:
    pass
