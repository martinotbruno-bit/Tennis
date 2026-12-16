"""Londres 1903 — les scènes (fond). Chaque scène : draw() rend (toile,
palettes (16 octets), {nom: palettes de rechange})."""
import os
from gfxlib import Canvas

GAME = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
_CHR = open(os.path.join(GAME, 'assets', 'tiles.chr'), 'rb').read()


def glyph(ch):
    """police du jeu : 8 x 8, 1 = trait (couleurs 1 ou 3 de la tuile)"""
    if ch == '0':
        ch = 'O'                            # (0 rond, sans barre : celui du O)
    t = _CHR[ord(ch) * 16:ord(ch) * 16 + 16]
    return [[1 if ((((t[y] >> (7 - x)) & 1) | ((t[y + 8] >> (7 - x)) & 1)) and ((t[y + 8] >> (7 - x)) & 1)) else 0
             for x in range(8)] for y in range(8)]


def big_text(cv, x, y, s, c, outline=0, sx=2, sy=2, pitch=None):
    """texte agrandi dessiné dans la toile, avec contour"""
    pitch = pitch or 8 * sx - sx
    pts = []
    for k, ch in enumerate(s):
        if ch == ' ':
            continue
        g = glyph(ch)
        for j in range(8):
            for i in range(8):
                if g[j][i]:
                    pts.append((x + k * pitch + i * sx, y + j * sy))
    if outline is not None:
        for (px, py) in pts:
            cv.rect(px - 1, py - 1, sx + 2, sy + 2, outline)
    for (px, py) in pts:
        cv.rect(px, py, sx, sy, c)


def stamp(cv, sx, sy, w, h, dx, dy):
    """recopie un morceau de la toile (même tuiles si aligné sur 8 px)"""
    cv.px[dy:dy + h, dx:dx + w] = cv.px[sy:sy + h, sx:sx + w].copy()


CART_H = 32                 # cartouche des légendes : rangées 0 à 3 (texte en 1 et 2)


def cartouche(cv, x0=0):
    """cartouche fixe des légendes, en haut : fond couleur 1 (noir partout),
    double filet couleur 3 en bas ; le texte (rangées 1 et 2, colonnes 1 à 30) est
    écrit lettre par lettre par le moteur"""
    cv.rect(x0, 0, 256, CART_H, 1)
    cv.hline(x0, CART_H - 6, 256, 3)            # double filet en bas (le haut et
    cv.hline(x0, CART_H - 4, 256, 3)            # les bords tombent dans le surbalayage)


def cloud(cv, x, y):
    """nuage de 32 x 16, aligné : recopié, il réutilise ses tuiles"""
    cv.ellipse(x + 10, y + 9, 9, 6, 3)
    cv.ellipse(x + 19, y + 7, 9, 7, 3)
    cv.ellipse(x + 25, y + 10, 6, 5, 3)
    cv.rect(x + 3, y + 11, 27, 4, 3)


# -------------------------------------------------------------------------
# 0. Image d'ouverture : Londres au lever du soleil, Big Ben et Westminster
# -------------------------------------------------------------------------
def draw_title():
    cv = Canvas()
    # ciel : dégradé en bandes de 8 px (rouge en haut, orange, crème à l'horizon)
    cv.rect(0, 0, 256, 176, 1)
    for y in range(0, 64):
        if y < 32 or (y % 8) in (0, 1, 3, 6) and y < 48 or (y % 8) in (0, 4) and y < 64:
            cv.hline(0, y, 256, 3)
    for y in range(136, 176):
        if y >= 160 or (y % 8) in (0, 4) or (y >= 148 and y % 2 == 0):
            cv.hline(0, y, 256, 2)
    # soleil levant
    cv.ellipse(72, 120, 18, 18, 2)
    # nuages fins (bandes alignées)
    for (x, y, w) in ((16, 72, 64), (144, 56, 80), (96, 96, 48), (192, 104, 48)):
        cv.hline(x, y, w, 2); cv.hline(x + 8, y + 1, w - 16, 2)
    # Big Ben (x 184-207)
    cv.rect(186, 52, 20, 124, 0)
    cv.poly([(184, 52), (196, 22), (208, 52)], 0)
    cv.rect(195, 8, 2, 16, 0)
    cv.ellipse(196, 70, 7, 7, 2)
    cv.line(196, 70, 196, 65, 0); cv.line(196, 70, 200, 70, 0)
    # le Parlement : façade régulière (motif de 16 px), flèches
    cv.rect(0, 128, 184, 48, 0)
    cv.rect(208, 128, 48, 48, 0)
    cv.rect(184, 128, 24, 48, 0)                # (pied de Big Ben : sans liseré de ciel)
    for x in range(0, 184, 16):
        cv.poly([(x + 4, 128), (x + 7, 116), (x + 10, 128)], 0)
    for x in range(208, 256, 16):
        cv.poly([(x + 4, 128), (x + 7, 116), (x + 10, 128)], 0)
    cv.rect(120, 96, 24, 40, 0)                 # tour Victoria
    cv.poly([(118, 96), (132, 80), (146, 96)], 0)
    for y in (144, 160):
        for x in range(0, 184, 16):
            if not (112 <= x < 144):
                cv.rect(x + 4, y, 3, 6, 1); cv.rect(x + 10, y, 3, 6, 1)
        for x in range(208, 256, 16):
            cv.rect(x + 4, y, 3, 6, 1)
    # Tamise : vaguelettes régulières (motif de 32 x 8), reflet du soleil
    cv.rect(0, 176, 256, 64, 1)
    for y in range(176, 240, 4):
        for x in range(0, 256, 32):
            o = 8 if (y // 4) % 2 else 0
            cv.hline(x + o + 2, y, 10, 2)
    for k, y in enumerate(range(178, 236, 4)):
        w = 32 - k * 2
        if w > 2:
            cv.hline(72 - w // 2, y, w, 3)
    for y in range(178, 216, 4):
        cv.hline(192, y, 8, 0); cv.hline(194, y + 1, 4, 0)    # reflet de Big Ben
    # titre
    big_text(cv, 16, 18, 'LONDRES', 2, outline=0, sx=2, sy=3, pitch=16)
    big_text(cv, 56, 54, '1903', 2, outline=0, sx=2, sy=2, pitch=16)
    cv.pal_rect(0, 0, 255, 127, 0)
    cv.pal_rect(0, 128, 255, 175, 1)
    cv.pal_rect(0, 176, 255, 239, 2)
    pals = [0x0F, 0x27, 0x37, 0x16, 0x0F, 0x28, 0x37, 0x17, 0x0F, 0x01, 0x11, 0x37, 0x0F, 0x01, 0x11, 0x30]
    return cv, pals, {}


# -------------------------------------------------------------------------
# 1. La rue : immeubles victoriens, la boutique RAQUETTES, réverbères
# -------------------------------------------------------------------------
GROUND_Y = 192              # pieds des passants sur le trottoir (couloirs de 186 à 198)
LAMP_X = (44, 240)
BENCH_X = 186
BIN_X = 12


RACKET_ART = [                  # 15 x 26, symétrique (axe : colonne 7) : 2 bois, 3 cordage
    ".....22222.....",
    "...222222222...",
    "..22333333322..",
    ".22.3..3..3.22.",
    ".22.3..3..3.22.",
    ".2333333333332.",
    "22..3..3..3..22",
    "22..3..3..3..22",
    "233333333333332",
    "22..3..3..3..22",
    "22..3..3..3..22",
    ".2333333333332.",
    ".22.3..3..3.22.",
    ".22.3..3..3.22.",
    "..22333333322..",
    "...222222222...",
    ".....22222.....",
    ".....2...2.....",
    "......2.2......",
    "......222......",
    "......232......",
    "......222......",
    "......232......",
    "......222......",
    "......232......",
    ".....22222.....",
]
BALL_ART = [".333.", "32333", "33233", "33323", ".333."]


def window(cv, x, y, w=16, h=24):
    """fenêtre à petits carreaux, alignée sur 8 px (tuiles partagées)"""
    cv.rect(x, y, w, h, 3)
    cv.rect(x + 2, y + 3, w - 4, h - 6, 0)
    cv.vline(x + w // 2, y + 3, h - 6, 3)
    cv.hline(x + 2, y + h // 2, w - 4, 3)
    cv.rect(x, y, w, 2, 2)


def bricks(cv, x, y, w, h):
    cv.rect(x, y, w, h, 1)
    for yy in range(y, y + h):
        if (yy - y) % 4 == 3:
            cv.hline(x, yy, w, 2)
        else:
            off = 0 if ((yy - y) // 4) % 2 == 0 else 4
            for xx in range(x + off, x + w, 8):
                cv.put(xx, yy, 2)


def draw_street(door=0):
    cv = Canvas()
    # ciel (couleur 2 : la couleur 1 est le noir du cartouche) et nuages
    cv.rect(0, 32, 256, 96, 2)
    cloud(cv, 24, 40)
    stamp(cv, 24, 40, 32, 16, 216, 48)
    # Big Ben au loin, en silhouette, cadran clair
    cv.rect(200, 48, 10, 30, 1)
    cv.poly([(199, 48), (205, 34), (211, 48)], 1)
    cv.ellipse(205, 55, 3, 3, 3)
    # immeuble A (x 0-63)
    cv.rect(0, 56, 64, 8, 0)
    cv.rect(16, 40, 8, 16, 0)
    bricks(cv, 0, 64, 64, 112)
    for fy in (80, 120):
        for fx in (8, 40):
            window(cv, fx, fy)
    cv.rect(0, 64, 64, 2, 3)
    # immeuble de la boutique (x 64-191), plus haut
    cv.rect(64, 40, 128, 8, 0)
    cv.rect(88, 32, 8, 8, 0); cv.rect(160, 32, 8, 8, 0)
    bricks(cv, 64, 48, 128, 72)
    for fy in (56, 88):
        for fx in (72, 104, 136, 168):
            window(cv, fx, fy)
    cv.rect(64, 48, 128, 2, 3)
    # devanture verte (palette 2 : 0 noir, 1 vert, 2 or, 3 blanc) :
    # corniche dorée, enseigne en lettres hautes, pilastres, vitrine et porte vitrées
    cv.rect(64, 112, 128, 64, 1)
    cv.hline(64, 112, 128, 0); cv.rect(64, 113, 128, 2, 2)            # corniche (bloc de couleurs 112-127)
    cv.hline(64, 118, 128, 2); cv.hline(64, 121, 128, 0)
    cv.rect(64, 123, 128, 21, 0)                                       # bandeau de l'enseigne
    cv.hline(64, 124, 128, 2)
    big_text(cv, 65, 128, 'RAQUETTES', 2, outline=None, sx=1, sy=2, pitch=7)   # (rangées 16-17)
    big_text(cv, 65 + 10 * 7, 128, 'MARTINOT', 3, outline=None, sx=1, sy=2, pitch=7)
    for px in (64, 140, 186):                                          # pilastres à chapiteau doré
        cv.rect(px, 143, 6 if px != 140 else 8, 33, 1)
        cv.rect(px, 143, 6 if px != 140 else 8, 2, 2)
        pass
    # vitrine : derrière la vitre, les raquettes (inchangées) et les balles
    cv.rect(72, 146, 64, 30, 0)
    cv.rect(70, 144, 68, 2, 2); cv.rect(70, 146, 2, 30, 2); cv.rect(136, 146, 2, 30, 2)
    cv.rect(72, 172, 64, 4, 2); cv.hline(72, 172, 64, 3)
    for rx in (72, 88, 120):
        cv.art(rx + 1, 146, RACKET_ART)
    for bx, by in ((105, 166), (111, 166), (108, 161)):
        cv.art(bx, by, BALL_ART)

    def glass(x0, y0, w, h, streaks):
        """reflets sur une vitre : bandes obliques vertes (trame) et éclats
        blancs, posés seulement sur le noir (les objets restent devant)"""
        for (sx_, sw) in streaks:
            for y in range(y0, y0 + h):
                for x in range(sx_ - (y - y0) // 2, sx_ - (y - y0) // 2 + sw):
                    if x0 <= x < x0 + w and cv.px[y, x] == 0 and (x + y) % 2 == 0:
                        cv.put(x, y, 1)
        cv.hline(x0 + 1, y0 + 1, 6, 3); cv.vline(x0 + 1, y0 + 1, 4, 3)     # éclat du coin
    glass(72, 146, 64, 26, ((92, 5), (104, 2), (134, 6)))
    # porte vitrée, bien délimitée : chambranle doré cerné de noir ; fermée
    # (vitre à reflets, panneau bas, poignée) ou ouverte (battant rabattu
    # contre le gond, boutique éclairée au fond)
    cv.rect(150, 143, 36, 33, 0)
    cv.rect(151, 144, 34, 32, 2)
    cv.rect(153, 146, 30, 30, 0)
    if not door:
        cv.rect(154, 146, 28, 30, 1)
        cv.rect(156, 148, 24, 15, 0)
        glass(156, 148, 24, 15, ((170, 4), (180, 2)))
        cv.rect(156, 166, 24, 8, 1); cv.frame(157, 167, 22, 6, 2)
        cv.rect(176, 160, 3, 3, 2); cv.put(177, 161, 3)                 # poignée
    else:
        cv.rect(156, 150, 24, 26, 0)
        cv.hline(156, 173, 24, 2); cv.hline(160, 170, 16, 1)           # plancher éclairé
        cv.rect(162, 152, 12, 3, 2); cv.put(167, 156, 3)                # lampe au fond
        cv.rect(154, 146, 5, 30, 1); cv.vline(158, 146, 30, 2)          # battant ouvert
    # immeuble C (x 192-255)
    cv.rect(192, 72, 64, 8, 0)
    cv.rect(232, 56, 8, 16, 0)
    bricks(cv, 192, 80, 64, 96)
    for fy in (96, 136):
        for fx in (200, 232):
            window(cv, fx, fy)
    cv.rect(192, 80, 64, 2, 3)
    # trottoir en perspective (palette 3 : 1 sombre, 2 gris, 3 clair) :
    # dalles dont les joints filent vers un point de fuite haut et central,
    # rangées de plus en plus hautes vers l'avant
    cv.rect(0, 176, 256, 28, 3)
    cv.rect(0, 176, 256, 2, 2)                   # ombre au pied des façades
    for y in (182, 189, 198):
        cv.hline(0, y, 256, 2)
    for x0 in range(-96, 352, 32):
        cv.line(x0, 178, 128 + (x0 - 128) * 1.6, 203, 2)
    # bordure : arête claire, face grise, caniveau sombre
    cv.rect(0, 204, 256, 2, 3)
    cv.rect(0, 206, 256, 4, 2)
    cv.hline(0, 210, 256, 1)
    # chaussée en terre battue (pas de pavés) : ornières des fiacres en
    # traits de plus en plus longs et espacés vers l'avant
    cv.rect(0, 211, 256, 29, 2)
    for y, w, gap in ((214, 6, 10), (219, 10, 22), (226, 14, 18), (235, 20, 12)):   # (période 16 ou 32 : tuiles répétées)
        for x in range((y // 3) % 8, 256, w + gap):
            cv.hline(x, y, w, 1)
            cv.hline(x + 2, y + 1, w - 4, 3)
    # réverbères (noirs : couleur universelle), au bord du trottoir
    for lx in LAMP_X:
        cv.rect(lx, 112, 3, 92, 0)
        cv.rect(lx - 2, 199, 7, 5, 0)
        cv.rect(lx - 5, 98, 13, 3, 0)
        cv.rect(lx - 4, 101, 11, 10, 3)
        cv.frame(lx - 4, 101, 11, 10, 0)
        cv.poly([(lx - 6, 98), (lx + 1, 92), (lx + 9, 98)], 0)
        cv.rect(lx - 3, 112, 9, 2, 0)
    # banc, contre la façade
    # (de x 192 à 227 : tout entier dans les blocs de couleurs de la brique, pas dans ceux de la devanture)
    cv.rect(BENCH_X + 6, 161, 36, 5, 0); cv.rect(BENCH_X + 6, 167, 36, 5, 0)   # (bois sombre cerné de noir : les visages
    cv.hline(BENCH_X + 7, 162, 34, 2); cv.hline(BENCH_X + 7, 163, 34, 2)       #  crème des dames ressortent devant)
    cv.hline(BENCH_X + 7, 168, 34, 2); cv.hline(BENCH_X + 7, 169, 34, 2); cv.hline(BENCH_X + 7, 170, 34, 2)
    cv.rect(BENCH_X + 8, 158, 2, 20, 0); cv.rect(BENCH_X + 38, 158, 2, 20, 0)   # (pieds à 178 : les dames
    cv.hline(BENCH_X + 6, 171, 36, 0)                                          #  passent devant)
    # (la poubelle est un sprite : les passants peuvent passer derrière)
    cv.pal_rect(0, 0, 255, 63, 0)
    cv.pal_rect(0, 64, 63, 175, 1)
    cv.pal_rect(64, 32, 191, 111, 1)
    cv.pal_rect(64, 112, 191, 175, 2)
    cv.pal_rect(192, 80, 255, 175, 1)
    cv.pal_rect(192, 64, 255, 79, 0)
    cv.pal_rect(0, 176, 255, 239, 3)
    cartouche(cv)
    pals = [0x0F, 0x0F, 0x21, 0x30, 0x0F, 0x16, 0x06, 0x37, 0x0F, 0x1A, 0x28, 0x30, 0x0F, 0x2D, 0x00, 0x10]
    storm = [0x0F, 0x0F, 0x00, 0x10, 0x0F, 0x06, 0x0F, 0x17, 0x0F, 0x0A, 0x18, 0x10, 0x0F, 0x10, 0x2D, 0x00]
    gloom = [0x0F, 0x0F, 0x10, 0x30, 0x0F, 0x16, 0x06, 0x27, 0x0F, 0x1A, 0x28, 0x30, 0x0F, 0x2D, 0x00, 0x10]
    return cv, pals, {'storm': storm, 'gloom': gloom}


def crowd_person(cv, x0, kind, top, arm=0):
    """passant vu de dos dans la foule du triomphe (palette 3 de nuit :
    0 noir, 1 manteau sombre, 2 chaussée grise, 3 clair) ; cellule de 16 px,
    sommet de la tête à « top » ; arm : 0 bras baissé, 1 bras levé (à droite),
    2 chapeau brandi"""
    cx = x0 + 8
    # épaules arrondies et manteau, liseré clair (lumière des feux) sur le haut
    sh = top + 18
    cv.ellipse(cx, sh + 6, 8, 6, 1)
    cv.rect(x0, sh + 6, 16, 240 - sh - 6, 1)
    for x in range(x0 + 2, x0 + 14):
        y = sh
        while y < 240 and cv.px[y, x] != 1:
            y += 1
        cv.put(x, y, 3)
    cv.vline(cx, sh + 8, 240 - sh - 8, 0)               # couture du dos
    # nuque et tête (cheveux noirs)
    cv.rect(cx - 2, top + 13, 5, 6, 0)
    cv.ellipse(cx, top + 11, 4, 5, 0)
    hat = kind if arm != 2 else 'bare'
    if hat == 'top':                                     # haut-de-forme
        cv.rect(cx - 4, top - 2, 9, 10, 0)
        cv.hline(cx - 4, top + 5, 9, 1)
        cv.rect(cx - 6, top + 7, 13, 2, 0)
    elif hat == 'bowler':                                # melon
        cv.ellipse(cx, top + 5, 5, 4, 0)
        cv.rect(cx - 6, top + 7, 13, 2, 0)
        cv.hline(cx - 3, top + 2, 4, 1)
    elif hat == 'bonnet':                                # capote de dame, ruban
        cv.ellipse(cx, top + 7, 6, 6, 3)
        cv.rect(cx - 6, top + 7, 13, 3, 3)
        cv.hline(cx - 6, top + 9, 13, 1)
        cv.rect(cx - 2, top + 13, 5, 3, 0)               # chignon sous la capote
        cv.put(cx + 4, top + 1, 1); cv.put(cx + 5, top + 0, 1); cv.put(cx + 3, top + 0, 1)   # plume
    elif hat == 'cap':                                   # casquette
        cv.ellipse(cx, top + 7, 5, 3, 1)
        cv.hline(cx - 5, top + 9, 11, 0)
    if arm:                                              # bras droit levé (manche, main claire)
        ax = x0 + 12
        cv.rect(ax, top - 4, 3, sh + 4 - top + 4, 1)
        cv.rect(ax, top - 7, 3, 3, 3)
        if arm == 2:                                     # au poing, le chapeau
            cv.rect(ax - 1, top - 12, 5, 5, 0)
            cv.rect(ax - 3, top - 8, 9, 1, 0)


CROWD = [('top', 0), ('bonnet', 8), ('bowler', 0), ('cap', 8), ('top', 8), ('bonnet', 0),
         ('bowler', 8), ('top', 0), ('cap', 0), ('bonnet', 8), ('top', 8), ('bowler', 0),
         ('bonnet', 0), ('cap', 8), ('top', 0), ('bowler', 8)]
CROWD_ARMS = {3: (1, 0, 2), 6: (0, 2, 1), 10: (2, 1, 0), 13: (1, 2, 0), 1: (0, 0, 1)}   # rang -> bras (images 0, 1, 2)


def draw_parade():
    """la rue, le soir du triomphe : nuit étoilée, lune, et au premier plan
    la foule vue de dos (rangées 26-29) qui acclame ; trois images"""
    def one(v):
        cv, pals, alts = draw_street()
        # nuit : nuages effacés, une lune, quelques étoiles (même place dans la tuile)
        for (x, y) in ((24, 40), (216, 48)):
            blk = cv.px[y:y + 16, x:x + 32]
            blk[blk == 3] = 2
        # trottoir simplifié (joints droits) ; pieds du banc et poubelle redessinés par-dessus
        cv.rect(0, 178, 256, 26, 3)
        for y in (182, 189, 198):
            cv.hline(0, y, 256, 2)
        for x in range(0, 256, 32):
            cv.vline(x + 12, 183, 6, 2); cv.vline(x + 28, 190, 8, 2)
        for lx in LAMP_X:
            cv.rect(lx, 176, 3, 28, 0)
            cv.rect(lx - 2, 199, 7, 5, 0)
        cv.rect(BENCH_X + 8, 176, 2, 2, 0); cv.rect(BENCH_X + 38, 176, 2, 2, 0)   # (pieds du banc)
        cv.rect(BIN_X, 178, 14, 19, 0)
        cv.rect(BIN_X - 1, 176, 16, 3, 1)
        for k in range(BIN_X + 2, BIN_X + 14, 3):
            cv.vline(k, 180, 15, 1)
        cv.ellipse(236, 44, 6, 6, 3)
        cv.ellipse(239, 42, 5, 5, 2)
        for (x, y) in ((8, 36), (72, 36), (136, 36), (184, 36), (120, 36), (32, 52)):
            cv.put(x + 3, y + 2, 3)
        # la foule
        cv.rect(0, 210, 256, 30, 2)
        for k, (kind, dy) in enumerate(CROWD):
            arm = CROWD_ARMS.get(k, (0, 0, 0))[v]
            crowd_person(cv, k * 16, kind, 214 + dy, arm)
        cv.pal_rect(0, 208, 255, 239, 3)
        cv.pal_rect(64, 32, 191, 47, 0)                  # ciel au-dessus de la boutique
        return cv, pals
    cv, pals = one(0)
    night = [0x0F, 0x0F, 0x01, 0x30, 0x0F, 0x06, 0x0F, 0x38, 0x0F, 0x0A, 0x28, 0x30, 0x0F, 0x2D, 0x00, 0x10]
    return cv, night, {'frames': [one(1)[0], one(2)[0]]}


ALL = [
    {'name': 'title', 'draw': draw_title},
    {'name': 'parade', 'draw': draw_parade},
    {'name': 'street', 'draw': lambda: (lambda r: (r[0], r[1], dict(r[2], frames=[draw_street(1)[0]])))(draw_street()), 'consts': {'GROUND_Y': GROUND_Y, 'LAMP1_X': LAMP_X[0], 'LAMP2_X': LAMP_X[1], 'BENCH_X': BENCH_X, 'BIN_X': BIN_X}},
]
