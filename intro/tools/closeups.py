"""Londres 1903 — les gros plans, en dessin fin : chaque scène est dessinée
sur une demi-toile (128 x 120) puis agrandie x2. Le fond est coupé en deux à
la rangée SPLIT (sprite 0) : le haut lit ses tuiles en $0000, le bas en
$1000, soit environ 415 tuiles par image.

Conventions des couleurs :
  0 : fond universel (mur, ciel...) — le même dans toutes les zones ;
  1 : noir dans toutes les palettes (contours, traits du décor) ;
  2, 3 : couleurs propres à la palette de la zone (16 x 16 à l'écran).
Les traits du décor sont en noir sur la couleur 0 : le décor ne change donc
pas d'une zone de palette à l'autre."""
from gfxlib import Canvas

T = 255                     # transparent (dessins des personnages)
SPLIT = 16                  # rangée de tuiles de la coupure (y 128 à l'écran)
PY = 20                     # haut du cadre (demi-toile ; 40 à l'écran)


def mini(w, h):
    return Canvas(w, h, fill=T)


def paste(dst, m, x, y):
    """colle un dessin (transparent : T) dans la demi-toile"""
    for j in range(m.h):
        for i in range(m.w):
            v = int(m.px[j, i])
            if v != T:
                dst.put(x + i, y + j, v)


def outline(m, c=1):
    """contour extérieur d'un pixel autour du dessin"""
    src = m.px.copy()
    for j in range(m.h):
        for i in range(m.w):
            if src[j, i] != T:
                continue
            for dj, di in ((0, 1), (0, -1), (1, 0), (-1, 0)):
                jj, ii = j + dj, i + di
                if 0 <= jj < m.h and 0 <= ii < m.w and src[jj, ii] not in (T, c):
                    m.px[j, i] = c
                    break


def oval(m, cx, cy, rx, ry, c, edge=1):
    """ovale plein cerclé de noir"""
    m.ellipse(cx, cy, rx + 1, ry + 1, edge)
    m.ellipse(cx, cy, rx, ry, c)


def frame_panel(h):
    """cadre noir de la vignette (2 px à l'écran : il porte le sprite 0)"""
    h.frame(0, PY, 128, 120 - PY, 1)


def up(h, pals):
    """demi-toile -> toile 256 x 240 (palettes : blocs de 8 demi-pixels)"""
    cv = Canvas()
    cv.px[:, :] = h.px.repeat(2, axis=0).repeat(2, axis=1)
    cv.pal[:, :] = h.palz[:15, :16]
    from scenes import cartouche
    cartouche(cv)
    return cv, pals, {}


def half():
    h = Canvas(128, 120, fill=0)
    h.palz = __import__('numpy').zeros((15, 16), 'uint8')
    return h


def zone(h, x0, y0, x1, y1, p):
    """palette p sur les blocs 8 x 8 (demi-pixels) couvrant x0..x1, y0..y1"""
    h.palz[y0 // 8:y1 // 8 + 1, x0 // 8:x1 // 8 + 1] = p


# =========================================================================
# 1. La panique : la dame hurle debout sur un tabouret, le monsieur
#    s'agrippe au réverbère, son haut-de-forme s'envole
# =========================================================================
def lady_scream(v=0, pupils=True):
    """buste, bras levés (v : image d'animation 0 à 2 : regard, bouche,
    mains qui tremblent). Tête : palette 1 (1 noir, 2 peau, 3 rose) ; corsage
    à partir de la rangée SPLIT : palette 2 (2 rose, 3 blanc)"""
    m = mini(66, 96)
    cx = 33
    # bras levés : manches roses jusqu'aux mains, de part et d'autre du chapeau
    for s_ in (-1, 1):
        m.poly([(cx + s_ * 13, 70), (cx + s_ * 21, 66), (cx + s_ * 30, 22), (cx + s_ * 23, 20)], 3)
        m.ellipse(cx + s_ * 19, 69, 7, 6, 3)                  # épaule bouffante
        m.line(cx + s_ * 16, 66, cx + s_ * 22, 72, 1)         # pli de la manche
        m.rect(cx + s_ * 27 - 3, 18, 6, 3, 3)                 # poignet de dentelle
        hy = 0
        m.ellipse(cx + s_ * 27, 13 + hy, 4, 5, 2)             # main ouverte
        for k in range(4):
            fx = cx + s_ * (24 + k * 2)
            m.line(fx, 11 + hy, fx + s_ * (k - 1), 3 + abs(k - 1.5) + hy, 2)
        m.line(cx + s_ * 23, 14, cx + s_ * 20, 10, 2)          # pouce
    # chignons et cheveux noirs (tempes)
    m.ellipse(cx - 14, 42, 4, 7, 1); m.ellipse(cx + 14, 42, 4, 7, 1)
    m.ellipse(cx, 33, 14, 6, 1)
    # visage
    m.ellipse(cx, 46, 13, 14, 2)
    m.ellipse(cx, 33, 11, 3, 1)                               # racine des cheveux
    # chapeau rose à large bord, ruban noir, plume noire recourbée
    m.ellipse(cx, 30, 25, 4, 3)
    m.ellipse(cx, 23, 13, 8, 3)
    m.rect(cx - 13, 25, 26, 3, 1)
    m.ellipse(cx + 9, 26, 3, 2.5, 3); m.put(cx + 9, 26, 1)    # nœud
    for k in range(3):
        m.line(cx - 6 + k, 18 - k, cx - 16 + k * 2, 7 + k, 1)
    m.line(cx - 16, 7, cx - 19, 10, 1)
    m.line(cx - 23, 31, cx + 23, 31, 1)                       # ombre sous le bord
    # yeux écarquillés (grands anneaux, pupilles qui fixent les rats)
    for s_ in (-1, 1):
        ex = cx + s_ * 6
        m.ellipse(ex, 43, 4, 5, 1)
        m.ellipse(ex, 43, 3, 4, 2)
        px, py = ((0, 2), (2, 0), (-2, 1))[v]                 # (regard affolé)
        if pupils:
            m.rect(ex - 1 + px, 43 + py, 2, 2, 1)
        m.line(ex - 4, 36 - (1 if s_ > 0 else 0), ex + 3, 35 + (0 if s_ > 0 else 1), 1)   # sourcils très hauts
        m.put(ex - 4 * s_, 40, 1)                             # cils
        m.put(ex + 4 * s_, 39, 1)
    m.line(cx, 46, cx - 1, 50, 1); m.put(cx, 51, 1)           # nez
    m.rect(cx - 11, 50, 4, 2, 3); m.rect(cx + 8, 50, 4, 2, 3)  # joues roses
    # bouche ouverte en grand : lèvres roses, langue
    mw, mh = ((5, 5), (4, 6), (6, 4))[v]                      # (cri qui varie)
    m.ellipse(cx, 55, mw, mh, 3)
    m.ellipse(cx, 55, mw - 1, mh - 1, 1)
    m.ellipse(cx, 55 + mh - 2.5, 2.5, 1.5, 3)
    # cou, corsage rose
    m.rect(cx - 4, 59, 9, 5, 2)
    m.poly([(cx - 12, 66), (cx + 12, 66), (cx + 16, 96), (cx - 16, 96)], 3)
    outline(m)
    # sous la rangée 64 du dessin (y 88 de la scène) : palette de la robe,
    # le rose y est la couleur 2 ; puis la dentelle blanche (3) par-dessus
    for y in range(64, m.h):
        for x in range(m.w):
            if m.px[y, x] == 3:
                m.px[y, x] = 2
    m.rect(cx - 6, 64, 13, 5, 3)                              # col montant
    for k in range(-6, 7, 2):
        m.put(cx + k, 68, 1)
    m.poly([(cx - 3, 69), (cx + 3, 69), (cx, 76)], 3)         # jabot
    m.ellipse(cx, 72, 1.5, 1.5, 1)                            # camée
    for y in range(79, 96, 5):                                # boutons
        m.put(cx, y, 3)
    m.line(cx - 8, 74, cx - 11, 95, 3); m.line(cx + 8, 74, cx + 11, 95, 3)   # galons
    for s_ in (-1, 1):                                        # dentelle des épaules
        for k in range(3):
            m.put(cx + s_ * (14 + k * 3), 66 + k, 3)
    return m


def gent_cling(v=0, pupils=True):
    """buste (v : image d'animation 0 à 2 : regard, bouche, moustache) ; il se tient la tête à deux mains. Palette 3 :
    1 noir, 2 peau, 3 blanc"""
    m = mini(60, 92)
    cx = 30
    # redingote (noire), épaules
    m.poly([(cx - 18, 92), (cx - 15, 60), (cx + 15, 58), (cx + 20, 92)], 1)
    # plastron, col cassé, nœud papillon
    m.poly([(cx - 6, 58), (cx + 6, 58), (cx + 4, 92), (cx - 4, 92)], 3)
    m.poly([(cx - 7, 56), (cx - 1, 60), (cx - 6, 63)], 3); m.poly([(cx + 7, 56), (cx + 1, 60), (cx + 6, 63)], 3)
    m.poly([(cx - 5, 60), (cx, 62), (cx - 5, 65)], 1); m.poly([(cx + 5, 60), (cx, 62), (cx + 5, 65)], 1)
    for y in (70, 76, 82, 88):
        m.put(cx, y, 1)
    m.line(cx - 9, 62, cx - 5, 92, 3); m.line(cx + 9, 62, cx + 5, 92, 3)   # revers
    # tête : crâne chauve, couronne de cheveux blancs, favoris blancs
    m.ellipse(cx, 36, 14, 16, 2)
    m.ellipse(cx - 13, 36, 4, 8, 3); m.ellipse(cx + 13, 36, 4, 8, 3)
    m.line(cx - 7, 24, cx - 3, 22, 3); m.put(cx - 8, 26, 3)   # reflet du crâne
    m.line(cx - 4, 28, cx + 4, 28, 1)                         # rides du front
    m.line(cx - 3, 30, cx + 3, 30, 1)
    # yeux exorbités (blanc = couleur 3), regard vers le bas
    px, py = ((0, 2), (-2, 0), (1, 2))[v]                     # (regard : les rats, la dame...)
    for s_ in (-1, 1):
        ex = cx + s_ * 6
        m.ellipse(ex, 36, 4.5, 5, 1)
        m.ellipse(ex, 36, 3.5, 4, 3)
        if pupils:
            m.rect(ex - 1 + px, 36 + py, 3, 3, 1)
    # monocle : un anneau autour de l'œil droit, cordon noir vers le gilet
    m.ellipse(cx + 6, 36, 6.5, 7, 1)
    m.ellipse(cx + 6, 36, 5.5, 6, 3)
    m.ellipse(cx + 6, 36, 3.5, 4, 1)
    m.ellipse(cx + 6, 36, 2.5, 3, 3)
    if pupils:
        m.rect(cx + 5 + px, 36 + py, 3, 3, 1)
    m.line(cx + 12, 40, cx + 13, 58, 1)
    m.line(cx - 11, 29, cx - 2, 30, 1); m.line(cx + 2, 28, cx + 12, 26, 1)   # sourcils
    m.line(cx, 40, cx - 2, 45, 1); m.line(cx - 2, 45, cx + 1, 46, 1)          # nez
    # il se tient la tête à deux mains, coudes écartés : bras épais (drap noir,
    # arête claire), manchettes blanches, mains à doigts écartés sur le crâne
    def quad(x0, y0, x1, y1, w, c):
        dx, dy = x1 - x0, y1 - y0
        n = (dx * dx + dy * dy) ** 0.5
        ox, oy = -dy / n * w / 2, dx / n * w / 2
        m.poly([(x0 + ox, y0 + oy), (x1 + ox, y1 + oy), (x1 - ox, y1 - oy), (x0 - ox, y0 - oy)], c)

    def hl(x0, y0, x1, y1):                                   # reflet (pas dans la zone de la dame)
        for k in range(13):
            x, y = x0 + (x1 - x0) * k / 12, y0 + (y1 - y0) * k / 12
            if x >= 4:
                m.put(int(round(x)), int(round(y)), 3)
    for s_ in (-1, 1):
        sx, sy = cx + s_ * 13, 64                             # épaule
        ex, ey = cx + s_ * 28, 52                             # coude, haut et écarté
        fx, fy = cx + s_ * 18, 34                             # poing, à la tempe
        quad(sx, sy, ex, ey, 8, 1)
        m.ellipse(ex, ey, 4, 4, 1)
        quad(ex, ey, fx + s_ * 2, fy + 4, 7, 1)
        hl(sx + s_ * 2, sy - 4, ex - s_ * 1, ey - 4)          # arête du bras
        hl(ex - s_ * 3, ey - 3, fx + s_ * 4, fy + 6)          # arête de l'avant-bras
        quad(fx + s_ * 3.5, fy + 6, fx + s_ * 1.5, fy + 3, 5, 3)   # manchette blanche
        # poing serré (vu de côté), cerclé de noir, jointures
        m.ellipse(fx, fy, 4.5, 4.5, 1)
        m.ellipse(fx, fy, 3.5, 3.5, 2)
        for k in (-2, 0, 2):
            m.line(fx - s_ * 3, fy + k, fx - s_ * 1, fy + k, 1)
    # bouche hurlante (sous la moustache), dents du haut
    mw, mh = ((4, 3.5), (5, 4.5), (3, 2.5))[v]
    m.ellipse(cx, 53 + mh / 2, mw, mh, 1)
    m.rect(cx - mw + 2, 52, 2 * mw - 3, 1, 3)
    outline(m)
    # moustache en guidon : deux lobes blancs cerclés de noir, mèches, pointes
    # recourbées qui frémissent
    lift = 0
    for s_ in (-1, 1):
        pts = [(cx, 47), (cx + s_ * 4, 45), (cx + s_ * 8, 46), (cx + s_ * 11, 45 + lift),
               (cx + s_ * 12, 41 + lift), (cx + s_ * 14, 42 + lift), (cx + s_ * 14, 47 + lift),
               (cx + s_ * 10, 51), (cx + s_ * 5, 51), (cx, 50)]
        m.poly(pts, 3)
        for i in range(len(pts)):
            (x0, y0), (x1, y1) = pts[i], pts[(i + 1) % len(pts)]
            m.line(x0, y0, x1, y1, 1)
        for k in range(3):                                    # mèches
            m.line(cx + s_ * (2 + k * 3), 47, cx + s_ * (4 + k * 3), 49, 1)
    return m


def top_hat():
    m = mini(24, 18)
    m.poly([(4, 2), (17, 0), (20, 12), (7, 14)], 1)
    m.poly([(0, 14), (22, 10), (23, 13), (1, 17)], 1)
    m.line(6, 12, 19, 10, 3)                                  # ruban
    m.line(7, 3, 9, 11, 3)                                    # reflet
    return m


# =========================================================================
# 1b. Le rat fou : gros plan hystérique (pupilles en sprites qui tournent)
# =========================================================================
RATMAD_EYES = ((47, 58), (81, 58))          # centres des yeux (demi-toile)


def ratmad_img(v):
    import math
    h = half()
    # fond orange zébré de traits noirs qui rayonnent (choc)
    for k in range(28):
        a = k * math.pi / 14 + 0.05
        r0 = 44 if k % 2 else 52
        h.line(64 + math.cos(a) * r0, 70 + math.sin(a) * r0, 64 + math.cos(a) * 110, 70 + math.sin(a) * 110, 1)
    h.rect(0, 0, 128, PY, 0)
    m = mini(128, 100)
    ox, oy = 0, 20                            # (coordonnées de la demi-toile : y - 20)
    # oreilles (rose dedans), qui se dressent
    for ex in (28, 100):
        m.ellipse(ex, 31 - oy, 15, 15, 2)
        m.ellipse(ex, 30 - oy, 9, 9, 3)
    # tête et museau
    m.ellipse(64, 70 - oy, 38, 30, 2)
    m.ellipse(64, 86 - oy, 24, 18, 2)
    # touffes de poil hérissé sur le front (traits noirs)
    for k in range(-3, 4):
        m.line(64 + k * 5, 44 - oy, 64 + k * 6, 38 - oy, 2)
        m.line(64 + k * 5 + 1, 45 - oy, 64 + k * 6 + 1, 40 - oy, 1)
    # yeux exorbités (blanc), sourcils froncés en V, veines (traits noirs)
    for (ex, ey), s_ in zip(RATMAD_EYES, (-1, 1)):
        m.ellipse(ex, ey - oy, 12, 13, 1)
        m.ellipse(ex, ey - oy, 11, 12, 3)
        m.line(ex - s_ * 12, ey - 15 - oy, ex + s_ * 4, ey - 11 - oy, 1)
        m.line(ex - s_ * 12, ey - 14 - oy, ex + s_ * 4, ey - 10 - oy, 1)
        for k in range(3):
            m.line(ex + s_ * (10 - k), ey + 4 + k * 3 - oy, ex + s_ * (6 - k), ey + 3 + k * 2 - oy, 1)
    # nez rose, moustaches blanches qui frémissent
    m.ellipse(64, 76 - oy, 6, 4, 3)
    m.line(62, 75 - oy, 63, 76 - oy, 1)
    q = 0
    for s_ in (-1, 1):
        for k in range(3):
            m.line(64 + s_ * 18, 82 + k * 4 - oy, 64 + s_ * 48, 76 + k * 7 + q * (k - 1) - oy, 3)
    # gueule hurlante : deux grandes incisives, langue rose
    mw, mh = ((14, 10), (11, 7), (15, 12))[v]
    m.ellipse(64, 93 - oy, mw, mh, 1)
    m.rect(58, 84 - oy, 5, 10, 3); m.rect(65, 84 - oy, 5, 10, 3)
    m.vline(63, 84 - oy, 10, 1); m.vline(64, 84 - oy, 10, 1)
    m.ellipse(64, 93 + mh - 3 - oy, mw - 6, 3, 3)
    # petites pattes roses levées, griffes
    for px in (24, 104):
        m.ellipse(px, 106 - oy, 8, 7, 3)
        for k in (-4, 0, 4):
            m.line(px + k, 100 - oy, px + k, 96 - oy, 1)
    outline(m)
    paste(h, m, ox, oy)
    frame_panel(h)
    zone(h, 0, 0, 127, 119, 0)
    zone(h, 8, 16, 119, 119, 1)              # tête : brun et rose
    zone(h, 32, 40, 95, 71, 2)               # yeux : brun et blanc
    zone(h, 8, 72, 55, 95, 2); zone(h, 72, 72, 119, 95, 2)    # moustaches
    zone(h, 56, 80, 71, 95, 2)               # incisives
    pals = [0x27, 0x0F, 0x16, 0x30,
            0x27, 0x0F, 0x17, 0x25,
            0x27, 0x0F, 0x17, 0x30,
            0x27, 0x0F, 0x17, 0x30]
    return up(h, pals)


def draw_ratmad():
    return with_frames(ratmad_img)


def draw_panic():
    cv, pals, alts = panic_img(0)
    alts['frames'] = [panic_img(1)[0], panic_img(2)[0]]
    return cv, pals, alts


def panic_img(v):
    h = half()
    # mur de briques : joints noirs sur le fond (période 16 x 6 : tuiles répétées)
    for y in range(PY + 1, 104):
        r = (y - PY - 1) % 6
        if r == 5:
            h.hline(0, y, 128, 1)
        else:
            off = 0 if ((y - PY - 1) // 6) % 2 == 0 else 8
            for x in range(off, 128, 16):
                h.put(x, y, 1)
    # trottoir
    h.rect(0, 104, 128, 16, 0)
    h.hline(0, 104, 128, 1); h.hline(0, 105, 128, 1)
    for x in (10, 26, 42, 58, 90, 106, 122):                # (décalés : hors des bandes effacées au bord
        h.line(x, 106, x - 6, 119, 1)                       #  des bustes, un joint entier de chaque côté ;
                                                            #  pas de 74 : il n'en dépassait qu'un bout au pied du monsieur)                       # (joints entiers : les rats passent dessus,
                                                            #  et derrière les personnages seulement)
    # personnages (bustes) et le chapeau qui s'envole
    figs = ((lady_scream(v, False), 0, 24), (gent_cling(v, False), 60, 28))
    for m, x, y in figs:
        paste(h, m, x, y)
    # (rats du gros plan : lignes 105-112 ; une tuile de rat qui touche un buste passe
    #  derrière le décor, y compris sa partie hors du buste : là, plus de joints du
    #  trottoir pour la découper ; le costume, lui, n'est jamais touché)
    def on_fig(x, y):
        return any(0 <= x - fx < m.w and 0 <= y - fy < m.h and int(m.px[y - fy, x - fx]) != T
                   for m, fx, fy in figs)
    # (seulement la bande de 4 px au bord des bustes, que peut déborder une tuile de rat
    #  passée derrière : ailleurs, les joints restent et les rats passent dessus)
    for y in range(106, 113):                       # (sous la bordure du trottoir, 104-105, gardée)
        for x in list(range(12, 16)) + list(range(49, 54)) + list(range(68, 73)) + list(range(108, 114)):
            if h.px[y, x] == 1 and not on_fig(x, y):
                h.put(x, y, 0)
    frame_panel(h)
    # palettes : 0 décor (et bandeau), 1 tête de la dame, 2 sa robe, 3 le monsieur
    zone(h, 0, 0, 127, 119, 0)
    zone(h, 0, 24, 71, 87, 1)                # tête et bras de la dame
    zone(h, 0, 88, 63, 119, 2)               # son corsage (jusqu'au bord : l'épaule bouffante y déborde ;
                                             #  le mur n'y a que du noir et le fond)
    zone(h, 72, 16, 127, 119, 3)             # le monsieur et son chapeau
    zone(h, 64, 16, 71, 87, 3)
    pals = [0x00, 0x0F, 0x10, 0x30,
            0x00, 0x0F, 0x37, 0x25,
            0x00, 0x0F, 0x25, 0x30,
            0x00, 0x0F, 0x37, 0x30]
    return up(h, pals)


# =========================================================================
# 2. Le héros : Bruno, raquette levée, sourire en coin
# =========================================================================
def wood_racket(m, cx, cy, rx, ry, frame=2, gut=3):
    """raquette de bois vue de face : cadre épais, cordage croisé, gorge"""
    m.ellipse(cx, cy, rx + 1, ry + 1, 1)
    m.ellipse(cx, cy, rx, ry, frame)
    m.ellipse(cx, cy, rx - 2, ry - 2, 1)
    for x in range(int(cx - rx) + 3, int(cx + rx) - 1, 3):
        for y in range(int(cy - ry), int(cy + ry) + 1):
            if ((x - cx) / (rx - 2.2)) ** 2 + ((y - cy) / (ry - 2.2)) ** 2 < 1:
                m.put(x, y, gut)
    for y in range(int(cy - ry) + 3, int(cy + ry) - 1, 3):
        for x in range(int(cx - rx), int(cx + rx) + 1):
            if ((x - cx) / (rx - 2.2)) ** 2 + ((y - cy) / (ry - 2.2)) ** 2 < 1:
                m.put(x, y, gut)


def bruno_bust():
    """Bruno (le joueur du jeu : cheveux bruns, tenue blanche). Tête :
    palette 1 (2 peau, 3 brun) ; corps : palette 2 (2 blanc, 3 peau) ;
    raquette : palette 3 (2 bois, 3 cordage)"""
    m = mini(100, 100)
    cx = 62
    # buste : polo blanc à col ouvert, épaules larges (palette 2 : 2 blanc, 3 peau)
    m.poly([(cx - 34, 100), (cx - 32, 74), (cx - 20, 64), (cx + 20, 64), (cx + 32, 74), (cx + 35, 100)], 2)
    m.poly([(cx - 6, 64), (cx + 6, 64), (cx, 76)], 3)                  # encolure
    m.poly([(cx - 13, 62), (cx - 3, 64), (cx - 8, 73)], 2)             # col
    m.poly([(cx + 13, 62), (cx + 3, 64), (cx + 8, 73)], 2)
    m.line(cx - 13, 62, cx - 8, 73, 1); m.line(cx + 13, 62, cx + 8, 73, 1)
    m.line(cx - 3, 64, cx - 8, 73, 1); m.line(cx + 3, 64, cx + 8, 73, 1)
    m.line(cx, 76, cx, 88, 1); m.put(cx + 2, 80, 1); m.put(cx + 2, 85, 1)   # patte boutonnée
    m.line(cx + 22, 82, cx + 25, 100, 1); m.line(cx - 22, 88, cx - 24, 100, 1)   # plis
    # bras levé, coude écarté : avant-bras, coude, puis la manche par-dessus
    m.ellipse(cx - 45, 84, 7, 6, 3)                                    # coude
    m.poly([(cx - 52, 84), (cx - 39, 84), (cx - 40, 59), (cx - 53, 59)], 3)   # avant-bras
    m.line(cx - 42, 76, cx - 41, 66, 1)                                # muscle
    # haut du bras (peau), de l'épaule au coude, sous une manche courte
    m.poly([(cx - 40, 74), (cx - 30, 80), (cx - 40, 91), (cx - 51, 86)], 3)
    m.line(cx - 30, 80, cx - 40, 91, 1)                                # (dessous du bras)
    m.poly([(cx - 20, 65), (cx - 31, 67), (cx - 41, 73), (cx - 31, 82), (cx - 24, 84)], 2)   # manche courte
    m.line(cx - 41, 73, cx - 31, 82, 1)                                # ourlet de la manche
    m.line(cx - 31, 82, cx - 24, 84, 1)
    m.line(cx - 20, 66, cx - 24, 84, 1)                                # couture d'emmanchure
    m.line(cx - 33, 72, cx - 30, 77, 1)                                # pli de la manche
    # sous le coude : le flanc de la chemise s'arrête au pli du torse, le fond
    # passe entre le bras et le corps (plus de pan blanc sous le bras)
    for y in range(85, m.h):
        xb = cx - 21 - (y - 85) * 3 // 15
        for x in range(0, xb):
            if m.px[y, x] == 2:
                m.px[y, x] = T
        if m.px[y, xb] == 2:
            m.px[y, xb] = 1                 # (bord du torse cerné de noir)
    m.px[72, cx - 41] = 2                   # (pointe de la manche : blanc, pas de peau)
    m.px[83, cx - 33] = 3                   # (pas de pixel blanc sous l'ourlet)
    m.rect(cx - 55, 55, 17, 5, 2)                                      # poignet éponge
    m.line(cx - 55, 55, cx - 39, 55, 1); m.line(cx - 55, 59, cx - 39, 59, 1)
    # poing serré sur le manche (tout entier dans les blocs de la peau) : le
    # pouce enroulé par-dessus, quatre doigts repliés l'un sous l'autre, le
    # (sans bout de manche sous le petit doigt : il faisait un point noir sur le bracelet)
    x0, x1 = cx - 54, cx - 40
    m.rect(x0 + 1, 44, x1 - x0 - 1, 11, 3)
    m.rect(x0, 46, 1, 8, 3); m.rect(x1, 45, 1, 8, 3)
    m.line(x0 + 1, 43, x1 - 1, 43, 1); m.line(x0, 44, x0, 45, 1); m.line(x1, 44, x1, 44, 1)
    m.line(x0 - 1, 46, x0 - 1, 53, 1); m.line(x1 + 1, 45, x1 + 1, 52, 1)
    m.line(x0 + 1, 55, x1 - 2, 55, 1)
    m.line(x0 + 2, 47, x1 - 4, 46, 1)                                  # pouce : son bord inférieur
    m.put(x1 - 3, 44, 1)                                               # (bout du pouce, sans ongle blanc)
    m.line(x1 - 3, 46, x1 - 2, 47, 1)
    for y in (49, 51, 53):                                             # plis entre les doigts
        m.line(x1 - 5, y, x1, y, 1)                                    # (côté des bouts de doigts)
        m.put(x0, y, 1)                                                # (encoches des jointures)
    m.line(x1 - 1, 54, x1, 53, 1)
    # raquette (palette 3 : 2 bois, 3 cordage), manche dans le poing
    m.rect(cx - 49, 30, 5, 14, 2)
    m.line(cx - 49, 33, cx - 45, 35, 1); m.line(cx - 49, 38, cx - 45, 40, 1)
    m.poly([(cx - 49, 31), (cx - 44, 31), (cx - 39, 24), (cx - 54, 24)], 2)   # gorge
    m.poly([(cx - 48, 29), (cx - 45, 29), (cx - 43, 26), (cx - 50, 26)], T)
    wood_racket(m, cx - 47, 11, 12, 14)
    # cou et tête (palette 1 : 2 peau, 3 brun)
    m.rect(cx - 6, 54, 13, 10, 2)
    m.line(cx - 6, 60, cx + 6, 60, 1) if False else None
    m.ellipse(cx, 38, 15, 18, 2)
    m.ellipse(cx - 15, 40, 3, 5, 2); m.ellipse(cx + 15, 40, 3, 5, 2)  # oreilles
    m.line(cx - 15, 38, cx - 14, 42, 1); m.line(cx + 15, 38, cx + 14, 42, 1)
    # cheveux bruns, raie sur le côté, mèche, pattes
    m.ellipse(cx, 24, 16, 9, 3)
    m.rect(cx - 16, 24, 4, 12, 3); m.rect(cx + 13, 24, 4, 10, 3)
    m.poly([(cx - 10, 26), (cx + 4, 22), (cx + 14, 30), (cx + 2, 28)], 3)
    m.line(cx - 8, 19, cx - 4, 27, 1)                                  # raie
    m.line(cx + 2, 18, cx + 12, 24, 1); m.line(cx - 12, 21, cx - 14, 30, 1)   # mèches
    # sourcils en V (décidé), yeux en amande grands ouverts
    for s_ in (-1, 1):
        m.poly([(cx + s_ * 13, 31), (cx + s_ * 3, 34), (cx + s_ * 3, 36), (cx + s_ * 13, 33)], 1)
        ex = cx + s_ * 7
        m.ellipse(ex, 40, 4, 2.6, 1)
        m.ellipse(ex, 40, 3, 1.6, 2)
        m.rect(ex - 1 - s_, 39, 3, 3, 1)                              # pupille (regard vers les rats)
        m.line(ex - 4, 37, ex + 4, 37, 2) if False else None
    m.line(cx - 10, 43, cx - 5, 44, 3) if False else None
    # nez, sourire en coin assuré, menton
    m.line(cx + 1, 40, cx - 1, 47, 1); m.line(cx - 2, 47, cx + 2, 48, 1)
    m.line(cx - 7, 51, cx + 4, 52, 1); m.line(cx + 4, 52, cx + 9, 49, 1)
    m.put(cx + 10, 48, 1); m.put(cx - 8, 50, 1)
    m.line(cx - 2, 56, cx + 2, 56, 1)
    outline(m)
    # le corps, sous la tête : palette 2 (2 blanc, 3 peau)
    return m


def draw_hero():
    h = half()
    # éclat derrière la tête : rayons
    import math
    for k in range(16):
        a = k * math.pi / 8
        h.line(76 + math.cos(a) * 24, 56 + math.sin(a) * 24, 76 + math.cos(a) * 60, 56 + math.sin(a) * 60, 1)
    h.rect(0, 0, 128, PY, 0)                 # (le bandeau des légendes reste net)
    paste(h, bruno_bust(), 14, 20)
    frame_panel(h)
    zone(h, 0, 0, 127, 119, 0)
    zone(h, 56, 20, 103, 83, 1)              # tête et cou
    zone(h, 8, 84, 127, 119, 2)              # buste
    zone(h, 8, 64, 55, 83, 2)                # poing, avant-bras
    zone(h, 8, 20, 55, 63, 3)                # raquette
    pals = [0x16, 0x0F, 0x26, 0x30,
            0x16, 0x0F, 0x37, 0x17,
            0x16, 0x0F, 0x30, 0x37,
            0x16, 0x0F, 0x27, 0x30]
    return up(h, pals)


# =========================================================================
# 3. Les moqueurs (rire), puis bouche bée (stupeur)
# =========================================================================
def gent_head(laugh, v=0):
    """monsieur à haut-de-forme et monocle. Palette : 1 noir, 2 peau, 3 blanc"""
    m = mini(62, 100)
    cx = 30
    hy = 0 if laugh else -8                                   # (stupeur : le chapeau saute)
    # épaules : redingote, col blanc, nœud papillon
    m.poly([(cx - 28, 100), (cx - 24, 80), (cx - 10, 74), (cx + 10, 74), (cx + 24, 80), (cx + 28, 100)], 1)
    m.poly([(cx - 8, 74), (cx + 8, 74), (cx + 5, 100), (cx - 5, 100)], 3)
    m.poly([(cx - 9, 72), (cx - 2, 76), (cx - 8, 80)], 3); m.poly([(cx + 9, 72), (cx + 2, 76), (cx + 8, 80)], 3)
    m.poly([(cx - 6, 77), (cx, 79), (cx - 6, 82)], 1); m.poly([(cx + 6, 77), (cx, 79), (cx + 6, 82)], 1)
    m.line(cx - 12, 78, cx - 6, 100, 3); m.line(cx + 12, 78, cx + 6, 100, 3)
    for y in (86, 92, 98):
        m.put(cx, y, 1)
    # tête
    m.ellipse(cx, 50, 17, 21, 2)
    m.ellipse(cx - 17, 52, 3, 5, 2); m.ellipse(cx + 17, 52, 3, 5, 2)          # oreilles
    m.ellipse(cx - 15, 60, 4, 9, 3); m.ellipse(cx + 15, 60, 4, 9, 3)          # favoris blancs
    m.ellipse(cx - 15, 44, 3, 5, 3); m.ellipse(cx + 15, 44, 3, 5, 3)
    # haut-de-forme
    m.rect(cx - 12, 4 + hy, 24, 26, 1)
    m.ellipse(cx, 4 + hy, 12, 2, 1)
    m.rect(cx - 12, 24 + hy, 24, 3, 3)                        # ruban
    m.line(cx - 8, 6 + hy, cx - 8, 22 + hy, 3)                # reflet
    m.ellipse(cx, 30 + hy, 21, 3, 1)                          # bord
    if not laugh:
        m.line(cx - 4, 34, cx - 6, 30, 1); m.line(cx + 4, 34, cx + 6, 30, 1)   # (il saute)
    if laugh:
        # yeux plissés de rire (arcs), larmes, monocle autour de l'œil droit
        if laugh == 2:                                                       # décidé : grands yeux, sourcils froncés
            for s_ in (-1, 1):
                ex = cx + s_ * 7
                m.ellipse(ex, 45, 4, 4.5, 1); m.ellipse(ex, 45, 3, 3.5, 3)
                m.rect(ex - 1 + (v == 1), 44 - (v == 2), 2, 3, 1); m.put(ex + (v == 1), 44 - (v == 2), 3)
                m.line(ex + 5 * s_, 36, ex - 4 * s_, 39, 1); m.line(ex + 5 * s_, 37, ex - 4 * s_, 40, 1)   # froncés vers le nez
            m.ellipse(cx + 7, 45, 6, 6.5, 1); m.ellipse(cx + 7, 45, 5, 5.5, 3)
            m.ellipse(cx + 7, 45, 3, 3.5, 1); m.rect(cx + 6 + (v == 1), 44 - (v == 2), 2, 2, 3)
        else:
            for s_ in (-1, 1):
                ex = cx + s_ * 7
                m.line(ex - 4, 46, ex, 43, 1); m.line(ex, 43, ex + 4, 46, 1)
                m.line(ex - 4, 40, ex + 3, 38 + (s_ > 0), 1)                 # sourcils
            m.ellipse(cx + 7, 45, 6, 6.5, 1); m.ellipse(cx + 7, 45, 5, 5.5, 3)
            m.line(cx + 3, 46, cx + 7, 43, 1); m.line(cx + 7, 43, cx + 11, 46, 1)
        m.line(cx + 13, 48, cx + 14, 74, 1)                                  # cordon
        for tx, ty in (((cx - 13, 48), (cx - 14, 53)) if laugh == 1 else ()):
            m.ellipse(tx, ty, 1.5, 2, 3)                                     # larmes
        # nez, moustache relevée, bouche grande ouverte qui rit, dents
        m.ellipse(cx, 52, 3, 2.5, 2); m.line(cx - 3, 54, cx + 3, 54, 1)
        m.poly([(cx - 2, 56), (cx + 2, 56), (cx + 12, 52), (cx + 14, 49), (cx + 13, 56), (cx + 3, 59), (cx - 3, 59),
                (cx - 13, 56), (cx - 14, 49), (cx - 12, 52)], 3)
        if laugh == 2:                                                       # large sourire, dents serrées
            for y in range(59, 67 + (v == 2)):                            # sourire en D, dents du haut
                w = int(9 * (1 - ((y - 59) / (8.5 + (v == 2))) ** 2) ** 0.5)
                m.hline(cx - w, y, 2 * w + 1, 1)
            m.rect(cx - 7, 59, 15, 2, 3)
            m.ellipse(cx, 65, 3.5, 1.5, 3) if False else None
        else:
            m.ellipse(cx, 63 + (0, -1, 1)[v], 8, (6, 4, 7)[v], 1)            # (« ha ! ha ! »)
            m.rect(cx - 6, 59, 13, 2, 3)                                     # dents
        m.ellipse(cx, 67, 4, 2, 3) if False else None
        m.put(cx - 9, 66, 1); m.put(cx + 9, 66, 1)
    else:
        # stupeur : yeux ronds, sourcils au plafond, mâchoire tombée
        for s_ in (-1, 1):
            ex = cx + s_ * 7
            m.ellipse(ex, 45, 4.5, 5, 1); m.ellipse(ex, 45, 3.5, 4, 3)
            m.rect(ex - 1 + (0, 1, -1)[v], 45 - (v == 1), 2, 2, 1)
            m.line(ex - 5, 34, ex + 4, 33, 1)
        m.ellipse(cx, 53, 3, 2.5, 2); m.line(cx - 3, 55, cx + 3, 55, 1)
        m.poly([(cx - 2, 57), (cx + 2, 57), (cx + 11, 58), (cx + 12, 62), (cx + 3, 60), (cx - 3, 60), (cx - 12, 62), (cx - 11, 58)], 3)
        m.ellipse(cx, 68 + (0, 1, 0.5)[v], 4, (6.5, 7.5, 7)[v], 1)            # bouche « O » qui tombe
        # le monocle est tombé : il se balance au bout du cordon, sur la redingote
        mx = cx + (18, 14, 21)[v]
        m.line(cx + 12, 50, cx + 15, 70, 1)
        m.ellipse(mx, 89, 4, 4, 3); m.ellipse(mx, 89, 3, 3, 1); m.ellipse(mx, 89, 2, 2, 3)
    outline(m)
    if not laugh:
        m.line(cx + 15, 74, mx, 85, 3)                       # (cordon blanc sur le drap noir)
    return m


def lady_head(laugh, v=0):
    """dame au chapeau fleuri et à l'éventail. Palette : 1 noir, 2 peau, 3 rose"""
    m = mini(64, 100)
    cx = 32
    hy = 0 if laugh else -7
    # épaules : robe rose à col de dentelle (rose : 3)
    m.poly([(cx - 28, 100), (cx - 22, 80), (cx - 9, 76), (cx + 9, 76), (cx + 22, 80), (cx + 28, 100)], 3)
    m.rect(cx - 5, 70, 11, 8, 2)                                             # cou
    m.ellipse(cx, 78, 9, 3, 3)
    for k in range(-8, 9, 3):
        m.put(cx + k, 80, 1)
    m.ellipse(cx, 84, 2, 2, 1)                                               # camée
    m.line(cx - 14, 84, cx - 18, 100, 1); m.line(cx + 14, 84, cx + 18, 100, 1)
    # chignon et tête
    m.ellipse(cx, 34, 15, 10, 1)
    m.ellipse(cx - 15, 46, 4, 8, 1); m.ellipse(cx + 15, 46, 4, 8, 1)
    m.ellipse(cx, 50, 14, 18, 2)
    m.ellipse(cx, 36, 12, 4, 1)
    # chapeau : large bord rose, fleurs, plume
    m.ellipse(cx, 28 + hy, 29, 5, 3)
    m.ellipse(cx, 20 + hy, 15, 9, 3)
    m.rect(cx - 15, 22 + hy, 30, 3, 1)
    for fx, fy in ((cx - 9, 15), (cx + 1, 12), (cx + 10, 16)):
        m.ellipse(fx, fy + hy, 3, 3, 2); m.ellipse(fx, fy + hy, 1, 1, 1)
        for d in ((-3, 0), (3, 0), (0, -3), (0, 3)):
            m.put(fx + d[0], fy + hy + d[1], 1)
    for k in range(9):                                                      # plume rose qui retombe
        t = k / 8.0
        fx_ = cx + 11 + 16 * t
        fy_ = 17 + hy - 13 * t + 9 * t * t
        m.ellipse(fx_, fy_, 2.6 - 1.2 * t, 2.2 - t, 3)
    for k in range(12):
        t = k / 11.0
        m.put(int(round(cx + 11 + 16 * t)), int(round(17 + hy - 13 * t + 9 * t * t)), 1)   # tuyau
    if not laugh:
        m.line(cx - 6, 34, cx - 8, 30, 1); m.line(cx + 6, 34, cx + 8, 30, 1)
    if laugh:
        for s_ in (-1, 1):
            ex = cx + s_ * 6
            if laugh == 2:                                                  # yeux brillants, décidés
                m.ellipse(ex, 45, 3.5, 4, 1); m.ellipse(ex, 45, 2.5, 3, 2)
                m.rect(ex - 1 + (v == 1), 44 - (v == 2), 2, 3, 1); m.put(ex + (v == 1), 44 - (v == 2), 2)
                m.line(ex + 4 * s_, 37, ex - 3 * s_, 39, 1)                  # froncés, décidés
                m.put(ex + s_ * 4, 42, 1)                                   # cils
            else:
                m.line(ex - 4, 47, ex, 44, 1); m.line(ex, 44, ex + 4, 47, 1)    # yeux rieurs
                m.line(ex - 3, 40, ex + 3, 39, 1)
                m.put(ex + s_ * 4, 45, 1)                                   # cils
        m.rect(cx - 12, 52, 4, 2, 3); m.rect(cx + 9, 52, 4, 2, 3)           # joues
        m.line(cx, 49, cx - 1, 54, 1)
        if laugh == 2:                                                      # sourire ravi
            m.ellipse(cx, 59, 6, 3 + (v == 2), 1); m.rect(cx - 4, 57, 9, 2, 2)
        else:
            m.ellipse(cx, 60, 6, (4, 3, 5)[v], 1)
            m.rect(cx - 4, 57, 9, 1, 2)                                      # dents
            m.ellipse(cx, 62, 3, 1.4, 3)                                     # langue
        # éventail plié ouvert en demi-cercle depuis la main gantée : plis
        # alternés rose / clair, baleines et bord noirs, rivure à la main
        import math
        px_, py_, R = cx - 13, 96, 17
        a0, a1, NPL = math.radians(-168), math.radians(-48), 10
        for y in range(py_ - R - 1, py_ + 1):
            for x in range(px_ - R - 1, px_ + R + 2):
                dx, dy = x - px_, y - py_
                r = math.hypot(dx, dy)
                if r > R + 0.5 or r < 2:
                    continue
                ang = math.atan2(dy, dx)
                if not (a0 - 0.04 <= ang <= a1 + 0.04):
                    continue
                f = (ang - a0) / (a1 - a0) * NPL
                k = min(NPL - 1, max(0, int(f)))
                edge = r > R - 1.2 or ang < a0 + 0.06 or ang > a1 - 0.06
                rib = abs(f - round(f)) < 0.09 * (R / max(r, 1)) and r > 5
                m.put(x, y, 1 if edge or rib else (3 if k % 2 == 0 else 2))
        m.ellipse(px_ + 1, py_ + 1, 3.5, 3, 2)                                 # main gantée
        m.line(px_ - 2, py_ + 1, px_ + 3, py_ + 1, 1); m.put(px_, py_, 1)       # doigts, rivure
    else:
        for s_ in (-1, 1):
            ex = cx + s_ * 6
            m.ellipse(ex, 46, 4, 4.5, 1); m.ellipse(ex, 46, 3, 3.5, 2)
            m.rect(ex - 1 + (0, -1, 1)[v], 46 - (v == 2), 2, 2, 1)
            m.line(ex - 4, 36, ex + 3, 35, 1)
            m.put(ex - 4, 42, 1); m.put(ex + 4, 42, 1)
        m.line(cx, 50, cx - 1, 55, 1)
        m.ellipse(cx, 62, (3.5, 3, 4)[v], (5, 5.5, 4.5)[v], 1)                # « oh ! »
        m.ellipse(cx, 62, 2, 3.2, 3) if False else None
        # l'éventail lui échappe (tombe, fermé)
        m.poly([(cx - 30, 92), (cx - 18, 82), (cx - 16, 85), (cx - 27, 95)], 3)
        for k in range(3):
            m.line(cx - 29 + k * 2, 92 - k, cx - 18 + k, 84 + k, 1)
    outline(m)
    return m


def draw_mock_any(laugh, v=0):
    h = half()
    if laugh == 1:
        from scenes import big_text
        for j, y in enumerate(range(PY + 4, 116, 14)):
            for x in range(4 + (j % 2) * 16, 124, 32):
                big_text(h, x, y, 'HA', 1, outline=None, sx=1, sy=1, pitch=7)
    else:
        import math
        for k in range(24):                                   # rayons de stupeur
            a = k * math.pi / 12
            h.line(64 + math.cos(a) * 30, 64 + math.sin(a) * 30, 64 + math.cos(a) * 90, 64 + math.sin(a) * 90, 1)
        h.rect(0, 0, 128, PY, 0)
    paste(h, gent_head(laugh, v), 2, 27)
    paste(h, lady_head(laugh, v), 64, 27)
    frame_panel(h)
    zone(h, 0, 0, 127, 119, 0)
    zone(h, 0, 16, 63, 119, 1)
    zone(h, 64, 16, 127, 119, 2)
    pals = [0x21, 0x0F, 0x10, 0x30,
            0x21, 0x0F, 0x37, 0x30,
            0x21, 0x0F, 0x37, 0x25,
            0x21, 0x0F, 0x37, 0x30]
    if laugh != 1:                                            # (stupeur : cyan ; décidés : vert boutique)
        pals = [(0x2C if not laugh else 0x2A) if (i % 4 == 0) else v for i, v in enumerate(pals)]
    return up(h, pals)


def with_frames(f):
    cv, pals, alts = f(0)
    alts['frames'] = [f(1)[0], f(2)[0]]
    return cv, pals, alts


def draw_mock():
    return with_frames(lambda v: draw_mock_any(True, v))


def draw_stun():
    return with_frames(lambda v: draw_mock_any(False, v))


def draw_eager():
    return with_frames(lambda v: draw_mock_any(2, v))


# =========================================================================
# 4. La salle du trône : la reine adoube Bruno (l'épée est un sprite)
# =========================================================================
HAND = (74, 67)             # main de la reine (demi-toile) : pivot de l'épée (reine remontée de 5)


def queen_seated():
    """palettes : couronne en 0 (2 or, 3 rouge) ; visage en 1 (2 peau,
    3 blanc) ; robe en 2 (2 blanc, 3 bleu)"""
    m = mini(52, 86)
    cx = 30
    # robe, assise : jupe ample (genoux, puis plis jusqu'au sol), corsage
    # ajusté en pointe à la taille, épaules bouffantes
    m.poly([(cx - 9, 52), (cx + 9, 52), (cx + 17, 58), (cx + 18, 64), (cx + 21, 86),
            (cx - 23, 86), (cx - 19, 64), (cx - 17, 58)], 2)
    m.line(cx - 18, 63, cx - 2, 65, 1); m.line(cx - 1, 65, cx + 18, 63, 1)   # genoux
    for x0, x1 in ((cx - 12, cx - 15), (cx - 5, cx - 6), (cx + 4, cx + 5), (cx + 12, cx + 15)):
        m.line(x0, 66, x1, 86, 1)                                             # plis de la jupe
    m.line(cx - 14, 58, cx - 9, 62, 1); m.line(cx + 14, 58, cx + 9, 62, 1)   # (plis du giron)
    m.poly([(cx - 5, 36), (cx + 5, 36), (cx + 9, 38), (cx + 12, 42), (cx + 11, 46), (cx + 8, 53),
            (cx, 58), (cx - 8, 53), (cx - 11, 46), (cx - 12, 42), (cx - 9, 38)], 2)   # corsage (épaules
                                                                                  #  en pente depuis le cou)
    m.line(cx - 8, 53, cx, 58, 1); m.line(cx, 58, cx + 8, 53, 1)             # (pointe du corsage)
    m.poly([(cx + 7, 37), (cx + 10, 39), (cx - 6, 56), (cx - 9, 53)], 3)    # grand cordon d'or
    m.ellipse(cx - 7, 54, 2.5, 2.5, 3); m.put(cx - 7, 54, 1)                 # insigne
    # bras droit (pour nous à gauche) tendu vers Bruno, gant blanc
    m.poly([(cx - 10, 40), (cx - 6, 44), (cx - 22, 52), (cx - 25, 48)], 2)
    m.ellipse(cx - 26, 50, 3, 3, 2)                                               # main gantée
    m.line(cx - 22, 52, cx - 25, 48, 1) if False else None
    # bras gauche : le long du corps, la main posée sur le giron tient l'orbe
    # (dessiné par la salle du trône, devant la main)
    m.poly([(cx + 10, 39), (cx + 15, 41), (cx + 18, 53), (cx + 16, 60), (cx + 11, 60), (cx + 12, 50)], 2)
    m.line(cx + 12, 46, cx + 12, 52, 1)                                       # (dessous du bras)
    for sx in (-1, 1):                                                        # épaules bouffantes
        m.ellipse(cx + sx * 12, 42, 4, 3.5, 2)
        m.put(cx + sx * 9, 45, 1); m.put(cx + sx * 10, 46, 1)                 # (pli sous l'épaule)
        for dx, y in ((9, 39), (8, 40), (8, 41), (8, 42), (9, 43), (9, 44)):    # couture d'emmanchure
            m.put(cx + sx * dx, y, 1)                                          #  (relief de la manche bouffante)
        m.put(cx + sx * 12, 39, 1); m.put(cx + sx * 13, 40, 1)                # (pli sur le dessus)
    # cou, collier de perles (rangée 32-39 : palette 2 -> le cou est blanc ; il
    # est caché par le col montant)
    m.rect(cx - 4, 30, 9, 8, 2)
    for k in range(-4, 5, 2):
        m.put(cx + k, 36, 1)
    # visage (palette 1 : 2 peau, 3 blanc), cheveux blancs bouclés
    m.ellipse(cx, 22, 11, 7, 3)
    for k in range(-10, 11, 4):
        m.ellipse(cx + k, 17 + abs(k) // 3, 2.5, 2.5, 3)
    m.ellipse(cx, 24, 8, 9, 2)
    m.ellipse(cx - 9, 25, 2.5, 4, 3); m.ellipse(cx + 9, 25, 2.5, 4, 3)
    for s_ in (-1, 1):                                                             # yeux bienveillants
        m.line(cx + s_ * 4 - 2, 23, cx + s_ * 4 + 2, 23, 1)
        m.put(cx + s_ * 4, 24, 1)
        m.line(cx + s_ * 4 - 2, 20, cx + s_ * 4 + 2, 20 - (s_ > 0), 1)
    m.line(cx, 24, cx - 1, 28, 1)
    m.line(cx - 3, 30, cx + 3, 30, 1); m.put(cx - 4, 29, 1); m.put(cx + 4, 29, 1)  # sourire
    m.put(cx - 6, 27, 3) if False else None
    # couronne (palette 0 : 2 or, 3 rouge) : bandeau à pierres, calotte de
    # velours rouge, arceaux d'or bas qui se rejoignent au milieu,
    # fleurons aux côtés ; tout sous le cadre de la scène
    m.rect(cx - 9, 10, 19, 4, 2)                     # (couronne basse : rien au-dessus de la rangée 7,
    m.poly([(cx - 8, 10), (cx - 5, 8), (cx, 7), (cx + 5, 8), (cx + 8, 10)], 3)   #  le haut du décor)
    for x0, x1 in ((cx - 8, cx - 5), (cx + 8, cx + 5)):
        m.line(x0, 10, x1, 8, 2); m.line(x1, 8, cx, 7, 2)                        # arceaux
    m.line(cx, 7, cx, 10, 2)                                                     # arceau du milieu
    for x in (cx - 9, cx + 9):
        m.poly([(x - 1, 10), (x, 8), (x + 1, 10)], 2)                            # fleurons
    for k in range(4):
        m.put(cx - 7 + k * 5, 12, 3)                                            # pierres
    m.hline(cx - 9, 14, 19, 1)
    outline(m)
    return m


def bruno_kneel():
    """de profil vers la droite, un genou à terre, tête inclinée. Tête :
    palette 3 (2 peau, 3 brun) ; corps : palette 2 (2 blanc, 3 bleu)"""
    m = mini(48, 56)
    # jambe arrière : genou au sol, tibia couché, pointe du pied
    m.poly([(20, 34), (28, 36), (22, 52), (15, 51)], 2)              # cuisse
    m.poly([(15, 47), (22, 47), (22, 52), (4, 53), (4, 48)], 2)      # tibia au sol
    m.poly([(0, 47), (5, 47), (5, 54), (0, 54)], 1)                  # chaussure
    # jambe avant : cuisse à l'horizontale, tibia vertical, pied à plat
    m.poly([(26, 32), (42, 33), (42, 40), (26, 40)], 2)
    m.poly([(37, 36), (43, 36), (44, 51), (38, 51)], 2)
    m.poly([(37, 50), (47, 50), (47, 54), (37, 54)], 1)
    m.line(28, 40, 41, 40, 1) if False else None
    # buste, légèrement penché vers la reine
    m.poly([(20, 15), (32, 14), (34, 36), (20, 38)], 2)
    m.line(26, 18, 27, 34, 1)                                        # couture
    m.poly([(22, 14), (30, 14), (27, 18)], 3) if False else None
    # bras : de l'épaule au genou avant (main posée)
    m.poly([(29, 16), (34, 18), (40, 30), (36, 32)], 2)
    m.line(31, 19, 37, 30, 1)
    # cou et tête inclinée (palette 3)
    m.rect(26, 10, 5, 5, 2)
    m.ellipse(30, 6, 6, 6, 2)
    m.ellipse(27, 3, 6, 4, 3); m.rect(22, 3, 4, 7, 3)                # cheveux bruns
    m.line(31, 7, 34, 8, 1)                                          # œil fermé
    m.put(37, 8, 2); m.put(36, 9, 2)                                 # nez
    m.line(32, 11, 34, 11, 1)                                        # bouche
    m.ellipse(26, 7, 1.5, 2, 2)                                      # oreille
    outline(m)
    # contours intérieurs qui séparent les membres (tout est blanc)
    m.line(26, 32, 26, 40, 1); m.line(26, 40, 37, 40, 1)
    m.line(37, 40, 38, 51, 1)
    m.line(20, 38, 22, 47, 1); m.line(15, 47, 22, 47, 1)
    m.line(34, 32, 36, 32, 1)
    return m


def draw_throne_v(v=0):
    """salle du trône, dessinée en couleurs logiques puis convertie : chaque
    bloc 8 x 8 prend la palette qui couvre le mieux ses couleurs (fond noir)"""
    import math
    import numpy as np
    K, R, G, W, S, B, N = 1, 2, 3, 4, 5, 6, 7
    L = half()
    L.rect(0, PY, 128, 120 - PY, 0)
    # tentures rouges en festons, frange d'or, glands
    for x in range(128):
        u = (x % 32) / 32.0
        yb = 25 + int(round(7 * math.sin(math.pi * u)))
        L.vline(x, PY, yb - PY, R)
        L.put(x, yb, G); L.put(x, yb + 1, G if x % 2 else K)
        if x % 32 in (6, 16, 26):
            L.vline(x, PY + 1, yb - PY - 3, K)                      # plis
    for x in (0, 32, 64, 96):
        L.rect(x - 1, 24, 3, 8, G); L.ellipse(x, 33, 2, 2, G); L.vline(x, 35, 3, G)
    # vitraux gothiques : cadre d'or, verre bleu, meneaux blancs, lune
    for wx in (8, 32):                      # (la 2e s'arrête avant le bloc de la tête de Bruno, sans or)
        L.rect(wx, 44, 16, 14, G)
        L.ellipse(wx + 7.5, 44, 7.5, 7, G)
        L.rect(wx + 2, 44, 12, 12, B)
        L.ellipse(wx + 7.5, 44, 5.5, 5, B)
        L.vline(wx + 7, 39, 17, W); L.vline(wx + 8, 39, 17, W)
        L.hline(wx + 2, 47, 12, W)
        for k in range(3):
            L.line(wx + 2, 50 + k * 2, wx + 6, 46 + k * 2, K) if False else None
        L.rect(wx, 56, 16, 2, G)
        L.put(wx + 4, 41, W); L.put(wx + 11, 42, W)                  # reflets
    # mur tendu de damas : losanges rouges en quinconce sur le fond sombre
    for wy in range(36, 104, 10):
        for wx in range(4 + (wy // 10 % 2) * 6, 80, 12):
            for (dx, dy) in ((0, -2), (-1, -1), (1, -1), (-2, 0), (2, 0), (-1, 1), (1, 1), (0, 2), (0, 0)):
                if L.px[wy + dy, wx + dx] == 0:
                    L.put(wx + dx, wy + dy, R)
    # dallage sombre, lignes d'or en perspective
    L.hline(0, 104, 128, G)                                         # plinthe d'or, parquet sombre
    L.rect(0, 112, 128, 8, R)                                       # tapis rouge au premier plan
    L.hline(0, 112, 128, G); L.hline(0, 114, 128, K)
    for x in range(4, 128, 12):
        L.put(x, 117, G); L.put(x - 1, 117, G)                      # motif d'or
    # candélabre d'or à gauche : trois bougies blanches, flammes animées
    L.rect(9, 76, 2, 28, G); L.rect(6, 100, 8, 4, G); L.rect(5, 103, 10, 1, G)
    L.hline(3, 80, 15, G); L.vline(3, 76, 4, G); L.vline(16, 76, 4, G)
    for k, cx in enumerate((4, 10, 16)):
        top = 70 if cx != 10 else 68
        L.rect(cx - 1, top, 2, 76 - top + 4 * (cx != 10), W)
        h = (3, 5, 4)[(v + k) % 3]
        dx = (0, 1, -1)[(v * 2 + k) % 3]
        L.rect(cx - 1, top - h, 2, h, G)                             # flamme
        L.put(cx - 1 + (dx > 0), top - h - 1, G)                      # pointe qui danse
        L.put(cx - 1 + (k + v) % 2, top - 2, R)                       # cœur rouge
    # trône : dossier d'or sculpté, velours rouge, cimier à la couronne
    # (centré sur la reine, x 100 : bord gauche à x 80, la main de la reine,
    #  devant, garde un bloc sans or ; bord droit à x 120)
    L.rect(80, 30, 41, 74, G)
    L.rect(84, 36, 33, 50, R)
    for x in range(84, 117, 6):
        L.put(x, 38, G); L.put(x, 83, G)                           # clous d'or
    L.ellipse(100, 30, 22, 9, G); L.ellipse(100, 30, 18, 6, R)
    L.ellipse(100, 21, 6, 6, G); L.ellipse(100, 21, 3, 3, R)
    for fx in (80, 120):
        L.ellipse(fx, 29, 3, 3, G)
    L.rect(80, 86, 41, 6, G); L.hline(80, 91, 41, K)               # assise
    L.rect(82, 92, 6, 12, G); L.rect(113, 92, 6, 12, G)            # pieds
    # estrade et tapis rouge
    L.rect(70, 104, 58, 4, R); L.hline(70, 104, 58, G); L.hline(70, 107, 58, G)   # (estrade sur une limite de bloc :
    L.poly([(86, 108), (127, 108), (127, 119), (92, 119)], R)                   #  la robe garde ses couleurs)
    L.line(86, 108, 92, 119, G); L.line(87, 108, 93, 119, G)
    # la reine (son dessin, régions de couleur traduites)
    # (remontée de 5 px : la couronne tient dans la rangée de blocs du dessus,
    #  les blocs du visage gardent le rouge du velours ; jupe allongée d'autant)
    q = queen_seated()
    src = []
    for j in range(q.h):
        src.append(j)
        if j in (62, 67, 72, 77, 82):
            src.append(j)
    for k, j in enumerate(src):
        ty = 17 + k
        if ty > 103:
            break
        for i in range(q.w):
            c = int(q.px[j, i])
            if c == T:
                continue
            if ty == 103 and c != 1:
                c = 1                                               # ourlet
            elif c in (2, 3):
                if j < 15:
                    c = (G, R)[c - 2]
                elif j < 36:
                    c = (S, W)[c - 2]
                elif c == 2 and i <= 9 and 46 <= j <= 54:
                    c = S                                           # la main, tendue vers Bruno
                else:
                    c = (B, G)[c - 2]                              # robe fuchsia, écharpe d'or
            L.put(70 + i, ty, c)
    # main gauche sur l'accoudoir : elle tient l'orbe royal (globe d'or cerclé de rouge, croix)
    # (grand : 13 px, cerclé de noir, bandeau et méridien rouges, croix d'or cerclée de noir)
    for y in range(58, 66):                                 # derrière la croix : la manche, unie
        for x in range(110, 117):                           #  (plus de traits du bras mêlés au pied)
            if L.px[y, x] in (K, R):
                L.put(x, y, B)
    Lb = L.px.copy()                                        # (le décor sans l'orbe : repris en pleine
                                                            #  résolution autour de son liseré fin)
    L.ellipse(114, 73, 6.5, 6.5, K); L.ellipse(114, 73, 5.5, 5.5, G)
    L.vline(114, 60, 7, G); L.hline(111, 62, 7, G)          # (l'orbe en demi-pixels : choix des palettes)
    # col de dentelle blanche : le haut de la robe tombe dans les blocs du visage (sans fuchsia)
    for y in range(48, 56):
        for x in range(84, 124):
            c = L.px[y, x]
            if y < 53:
                if c == B:
                    L.put(x, y, W)
            elif c in (B, S, W):                # sous le menton : la robe fuchsia monte
                L.put(x, y, S if 96 <= x <= 103 else B)   # jusqu'aux épaules, seul le cou reste
                                                #  (bloc du menton : palette peau, sans fuchsia)
    L.put(104, 54, K)                               # (épaule droite cernée comme la gauche)
    # haut de la robe fuchsia jusqu'au col : les blocs de part et d'autre du cou
    # passent en palette robe (cou affiné d'un pixel de chaque côté), seul le
    # bloc du milieu garde la peau sous le col de dentelle
    for y in range(48, 53):
        if L.px[y, 95] == S: L.put(95, y, K)
        if L.px[y, 104] == S: L.put(104, y, K)
        if L.px[y, 105] == K: L.put(105, y, R)
    for y in range(53, 56):
        for x in list(range(88, 96)) + list(range(104, 112)):
            if L.px[y, x] in (W, S):
                L.put(x, y, B)
        for x in range(96, 104):
            if y > 53 and L.px[y, x] == W:
                L.put(x, y, S)
    # retouches : contour des cheveux irrégulier (mèches)
    L.put(109, 55, K)
    for y in range(34, 46):
        if L.px[y, 112] == W:
            L.put(112, y, K); L.put(113, y, R)
            if y % 3 == 1:
                L.put(111, y, K); L.put(112, y, R)
    # Bruno à genoux, en tenue de tennis
    b = bruno_tennis_kneel()
    for j in range(b.h):
        for i in range(b.w):
            c = int(b.px[j, i])
            if c != T:
                L.put(BRU_X + i, BRU_Y + j, c)
    frame_panel(L)
    # (3.71) le cimier dépasse au-dessus du cadre : le trait noir du haut du
    # cadre est repeint sous lui (or, cœur rouge), le cimier rejoint le dossier
    for x in range(95, 106):
        L.put(x, 20, R if 98 <= x <= 102 else G)
    # conversion : palettes logiques, puis le meilleur choix par bloc
    pal_log = [(K, R, G), (S, W, R), (R, B, G), (S, W, N)]
    nes = {K: 0x0F, R: 0x16, G: 0x27, W: 0x30, S: 0x37, B: 0x24, N: 0x17}
    rgb = {K: (0, 0, 0), R: (180, 40, 30), G: (240, 190, 60), W: (255, 255, 255),
           S: (255, 210, 170), B: (230, 60, 230), N: (150, 80, 20)}
    h = half()
    for by in range(15):
        for bx in range(16):
            blk = L.px[by * 8:by * 8 + 8, bx * 8:bx * 8 + 8]
            cols = [int(c) for c in blk.flatten() if c > 1]
            if by < 3:
                best = 0                                            # (cartouche : palette 0)
            else:
                wgt = {R: 1, G: 2, N: 2, B: 3, W: 3, S: 3}          # (absentes : noir, sauf or/brun voisins)
                best = min(range(4), key=lambda p: (sum(wgt[c] for c in cols if c not in pal_log[p]), p))
            h.palz[by, bx] = best
            for j in range(8):
                for i in range(8):
                    c = int(blk[j, i])
                    if c <= 1:
                        idx = 1 if best == 0 and c == 1 else 0
                    elif c in pal_log[best]:
                        idx = pal_log[best].index(c) + 1
                    elif c in (R, W, S, B, N):                         # absente : ombre noire (jamais d'or
                        idx = 0                                     #  sur la reine, ni de blanc sur la peau)
                    else:                                           # or / brun absents : la plus proche
                        cr = rgb[c]
                        cand = [(sum((a - b_) ** 2 for a, b_ in zip(cr, rgb[x])), k + 1) for k, x in enumerate(pal_log[best])]
                        cand.append((sum(a * a for a in cr), 0))
                        idx = min(cand)[1]
                    h.px[by * 8 + j, bx * 8 + i] = idx
    pals = []
    for p in pal_log:
        pals += [0x0F] + [nes[c] for c in p]
    cv, pals, extra = up(h, pals)
    # l'orbe redessiné en pleine résolution : sphère d'or, bandeau et méridien
    # rouges, croix d'or, et un liseré noir d'un seul pixel d'écran tout autour
    def idx(fx, fy, c):
        p = int(cv.pal[fy // 16, fx // 16])
        if c <= 1:
            return 1 if (p == 0 and c == K) else 0
        return pal_log[p].index(c) + 1 if c in pal_log[p] else 0
    ox, oy = 229.0, 147.0
    def col(fx, fy):
        u, v = fx + 0.5 - ox, fy + 0.5 - oy
        d2 = u * u + v * v
        if d2 <= 12.6 ** 2:
            bow = int(round(2 * (1 - (u / 12.6) ** 2)))     # (bandeau courbe : le globe a du volume)
            if 146 + bow <= fy <= 148 + bow:
                return R                                    # bandeau, d'un bord à l'autre
            if 228 <= fx <= 229 and fy < 146 + bow:
                return R                                    # méridien, du haut au bandeau
            return G
        if 228 <= fx <= 229 and 118 <= fy <= 135:
            return G                                        # pied de la croix
        if 222 <= fx <= 235 and 124 <= fy <= 125:
            return G                                        # traverse
        return None
    for fy in range(112, 166):
        for fx in range(212, 248):
            c = col(fx, fy)
            if c is None:
                if any(col(fx + a_, fy + b_) is not None for a_ in (-1, 0, 1) for b_ in (-1, 0, 1)):
                    c = K                                   # liseré d'un pixel
                else:
                    c = int(Lb[fy // 2, fx // 2])          # le décor derrière
                    if c == R and fx < 229 and (fx - ox) ** 2 + (fy - oy) ** 2 < 17 ** 2:
                        c = B                               # (à gauche : la robe, pas de vide rouge)
            cv.px[fy, fx] = idx(fx, fy, c)
    return cv, pals, extra


BRU_X, BRU_Y = 22, 50


def bruno_tennis_kneel():
    """Bruno en tenue de tennis (polo et short blancs), un genou à terre,
    tête inclinée vers la reine, sa raquette tenue debout derrière lui.
    Couleurs logiques : 1 noir, 4 blanc, 5 peau, 7 brun"""
    K, W, S, N = 1, 4, 5, 7
    m = mini(56, 62)
    # la raquette (derrière lui) : posée sur la tête, manche dans la main
    m.line(17, 31, 15, 40, N, w=2)
    m.ellipse(13, 48, 5, 7, N); m.ellipse(13, 48, 3, 5, K)
    for y in range(43, 54, 2):
        for x in range(10, 17):
            if ((x - 13) / 3.2) ** 2 + ((y - 48) / 5.2) ** 2 < 1:
                m.put(x, y, W)
    for x in range(11, 16, 2):
        for y in range(43, 54):
            if ((x - 13) / 3.2) ** 2 + ((y - 48) / 5.2) ** 2 < 1:
                m.put(x, y, W)
    # bras arrière : de l'épaule à la main sur le manche
    def arm(parts):
        # un bras sur son calque : contour noir là où il touche le corps
        a = mini(m.w, m.h)
        for kind, pts, c in parts:
            if kind == 'p':
                a.poly(pts, c)
            else:
                a.ellipse(*pts, c)
        H, Wd = a.h, a.w
        for y in range(H):
            for x in range(Wd):
                c = int(a.px[y, x])
                if c == T:
                    continue
                edge = any(0 <= y + dy < H and 0 <= x + dx < Wd and a.px[y + dy, x + dx] == T
                           and m.px[y + dy, x + dx] != T
                           for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                m.put(x, y, K if edge else c)
    arm([('p', [(22, 17), (27, 18), (25, 23), (20, 22)], W),           # manche
         ('p', [(20, 20), (25, 22), (22, 28), (17, 26)], S),           # bras jusqu'au coude
         ('p', [(17, 25), (21, 27), (19, 32), (15, 31)], S),           # avant-bras vers le manche
         ('p', [(15, 28), (19, 28), (19, 32), (15, 32)], S)])          # main serrée sur le manche
    # jambe arrière : cuisse vers le genou au sol, tibia couché, pied
    m.poly([(25, 38), (32, 40), (24, 57), (18, 56)], S)
    m.poly([(18, 52), (24, 52), (24, 57), (8, 58), (8, 53)], S)
    m.rect(4, 52, 5, 6, W); m.rect(0, 53, 5, 5, W); m.hline(0, 58, 9, N)   # chaussette, chaussure
    # short brun (comme dans la rue) et jambe avant : cuisse horizontale, tibia vertical
    m.poly([(40, 36), (50, 38), (50, 44), (42, 44)], S)
    m.poly([(24, 34), (40, 34), (43, 35), (43, 43), (33, 43), (31, 41), (29, 48), (21, 48), (23, 40)], N)
    m.poly([(45, 42), (51, 42), (51, 53), (46, 53)], S)
    m.rect(45, 50, 6, 4, W)
    m.poly([(44, 54), (54, 54), (55, 58), (44, 58)], W); m.hline(44, 59, 12, N)
    # polo blanc, buste un peu penché, col et boutons
    m.poly([(25, 17), (37, 16), (40, 35), (24, 36)], W)
    m.rect(23, 33, 18, 3, W)
    # bras avant : manche courte, avant-bras, main posée sur le genou
    # bras avant, dessiné au pixel : manche, bras le long du buste, coude,
    # avant-bras en diagonale, main posée sur le genou
    farm = [".KKKKKK.............",
            "KWWWWWWK............",
            "KWWWWWWWK...........",
            "KWWWWWWWK...........",
            "KWWWWWWWK...........",
            ".KWWWWWWK...........",
            ".KKKKKKKK...........",
            "..KSSSSK............",
            "..KSSSSK............",
            "..KSSSSSK...........",
            "...KSSSSK...........",
            "...KSSSSK...........",
            "...KSSSSSK..........",
            "....KSSSSKKK........",
            "....KSSSSSSSKK......",
            ".....KSSSSSSSSKK....",
            "......KKSSSSSSSSK...",
            "........KKSSSSSSSK..",
            "..........KSSSSSSSK.",
            "...........KKSSSSSSK",
            ".............KSSSSK.",
            "..............KKKK.."]
    for j, r in enumerate(farm):
        for i, ch in enumerate(r):
            if ch != '.':
                m.put(35 + i, 16 + j, {'K': K, 'W': W, 'S': S}[ch])
    # tête de profil, inclinée vers la reine (dessinée au pixel)
    head = ["........KKKKK.......",
            ".....KKKNNNNNKK.....",
            "....KNNNNNNNNNNK....",
            "...KNNNNNNNNNNNNK...",
            "..KNNNNNNNNNNNNNNK..",
            "..KNNNNNNNNNNNNSSK..",
            ".KNNNNNNNNNNNSSSSSK.",
            ".KNNNNNNNNSSSNNNSSK.",
            ".KNNNNNNNSSSSSSSSSK.",
            ".KNNNNKKSSSSSKKKSSSK",
            ".KNNNKSSKSSSSSSKSSSK",
            ".KNNNKSKSSSSSSSSSSSK",
            "..KNNKSSKSSSSSSSSSK.",
            "..KNNNKKSSSSSSSSSK..",
            "...KNNSSSSSSSKKSSK..",
            "....KSSSSSSSSSSKK...",
            ".....KSSSSSSSSK.....",
            "......KKSSSSKK......",
            "........KSSK........"]
    code = {'K': K, 'N': N, 'S': S, 'W': W}
    for j, r in enumerate(head):
        for i, ch in enumerate(r):
            if ch != '.':
                m.put(23 + i, j, code[ch])
    outline(m)
    m.line(31, 19, 33, 22, K); m.line(35, 19, 33, 22, K)             # col du polo
    m.put(33, 24, K); m.put(33, 27, K)                               # boutons
    # contours intérieurs (membres blancs ou peau qui se touchent)
    m.line(33, 43, 43, 43, K); m.line(43, 35, 43, 43, K)            # ourlet du short (jambe avant)
    m.line(21, 48, 29, 48, K); m.line(31, 41, 29, 48, K)            # jambe arrière, entrejambe
    m.line(24, 36, 40, 35, K)
    m.line(45, 42, 51, 42, K)
    return m


def draw_throne():
    cv, pals, alts = draw_throne_v(0)
    alts['frames'] = [draw_throne_v(1)[0], draw_throne_v(2)[0]]
    return cv, pals, alts

ALL = [
    {'name': 'ratmad', 'draw': draw_ratmad, 'split': 18,
     'consts': {'RM_EX1': RATMAD_EYES[0][0] * 2, 'RM_EX2': RATMAD_EYES[1][0] * 2, 'RM_EY': RATMAD_EYES[0][1] * 2}},
    {'name': 'panic', 'draw': draw_panic, 'split': 19,
     'consts': {'EYE_LX': 54, 'EYE_LY': 134, 'EYE_GX': 168, 'EYE_GY': 128}},
    {'name': 'hero', 'draw': draw_hero, 'split': 18},
    {'name': 'mock', 'draw': draw_mock, 'split': 20},
    {'name': 'stun', 'draw': draw_stun, 'split': 20},
    {'name': 'eager', 'draw': draw_eager, 'split': 20},
    {'name': 'throne', 'draw': draw_throne, 'split': 18, 'consts': {'HAND_X': HAND[0] * 2, 'HAND_Y': HAND[1] * 2}},
]
