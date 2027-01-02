"""Londres 1903 — personnages (sprites 8 x 8, table $1000).
Palettes : 0 messieurs (1 noir, 2 peau, 3 blanc), 1 dames (1 robe, 2 peau,
3 blanc), 2 rats (1 brun foncé, 2 brun, 3 rose), 3 Bruno (1 blanc, 2 peau,
3 brun : cheveux, raquette)."""

TILES = {}

# --- monsieur : haut-de-forme, moustache, redingote, canne -----------------
GENT_TOP = [
    "......1111......",
    "......1111......",
    "......1111......",
    "......1111......",
    ".....111111.....",
    "....11111111....",
    ".....222222.....",
    ".....212212.....",
    ".....222222.....",
    ".....211112.....",
    "......2222......",
    ".......22.......",
    ".....113311.....",
    "....11133111....",
    "...1111131111...",
    "...1111131111...",
]
GENT_WALK1 = GENT_TOP + [
    "...11.1111.11...",
    "...11.1111.11...",
    "...11.1111.111..",
    "...33.1111.331..",
    ".....111111..1..",
    ".....111111..1..",
    ".....11..11..1..",
    ".....11..11..1..",
    ".....11..11..1..",
    ".....11..11..1..",
    ".....11..11..1..",
    "....111..111.1..",
]
GENT_WALK2 = GENT_TOP + [
    "...11.1111.11...",
    "...11.1111.11...",
    "...11.1111.111..",
    "...33.1111.33.1.",
    ".....111111...1.",
    ".....111111...1.",
    "....11....11..1.",
    "....11....11..1.",
    "...11......11.1.",
    "...11......11.1.",
    "..11........111.",
    ".111........111.",
]
# paniqué : bras levés, chapeau soulevé, bouche ouverte
GENT_PANIC = [
    "......1111......",
    "......1111......",
    "......1111......",
    ".....111111.....",
    "....11111111....",
    "................",
    "..3..222222..3..",
    "..1..232232..1..",
    "..1..222222..1..",
    "..1..211112..1..",
    "..11..2112..11..",
    "...1...22...1...",
    "...1113333111...",
    "....11133111....",
    "....11131111....",
    "....11131111....",
    ".....111111.....",
    ".....111111.....",
    ".....111111.....",
    ".....111111.....",
    ".....111111.....",
    ".....11..11.....",
    ".....11..11.....",
    ".....11..11.....",
    ".....11..11.....",
    ".....11..11.....",
    "....111..111....",
]
# agrippé au réverbère (le fût passe aux colonnes 2-4, devant lui : ses mains
# l'enserrent de part et d'autre, une jambe crochetée autour) ; 2 images pour grimper
GENT_CLING = [
    "......1111......",
    "......1111......",
    ".....111111.....",
    ".2..11111111....",
    ".22221222222....",
    ".....1232232....",
    ".....1222222....",
    ".....1211112....",
    ".....1.2112.....",
    ".....1..22......",
    ".....113333111..",
    ".2222113331111..",
    ".....111131111..",
    "......11131111..",
    "......11111111..",
    "......1111111...",
    "......1111111...",
    ".....11111111...",
    ".1..111...111...",
    ".11111....111...",
    "..........11....",
    "..........11....",
    "..........11....",
    ".........111....",
]
GENT_CLING2 = [
    ".2....1111......",
    ".22221111.......",
    ".....1111111....",
    ".....11111111...",
    ".....1222222....",
    ".....1232232....",
    ".....1222222....",
    ".....1211112....",
    ".....1.2112.....",
    ".....1..22......",
    ".....113333111..",
    "......1333111...",
    "......11131111..",
    ".2222111131111..",
    "......11111111..",
    "......1111111...",
    "......1111111...",
    "......1111111...",
    "......111.111...",
    "......11...11...",
    ".1..111....11...",
    ".11111.....11...",
    "...........11...",
    "..........111...",
]
# brandit une raquette (bras droit en l'air)
GENT_SMASH = [
    "......1111......",
    "......1111......",
    "......1111......",
    "......1111.....3",
    ".....111111...3.",
    "....11111111.1..",
    ".....222222..1..",
    ".....212212..1..",
    ".....222222.11..",
    ".....233332.1...",
    "......2222.11...",
    ".......22.11....",
    ".....113311.....",
    "....11133111....",
    "...1111131111...",
    "...1111131111...",
    "...11.111111....",
    "...11.111111....",
    "...33.111111....",
    ".....111111.....",
    ".....111111.....",
    "....11....11....",
    "....11....11....",
    "...11......11...",
    "...11......11...",
    "..11........11..",
    ".111........111.",
]

# --- dame : grand chapeau à plumes, robe à tournure ----------------------
LADY_TOP = [
    ".....3333.......",
    "...33333333.....",
    "..1111111111....",
    ".11111111111111.",
    "......2222......",
    ".....212212.....",
    "......2222......",
    "......2112......",
    ".......22.......",
    ".....333333.....",
    "....11111111....",
    "....11111111....",
    "...2.111111.2...",
    "...2.111111.2...",
    ".....111111.....",
    "....11111111....",
]
LADY_WALK1 = LADY_TOP + [
    "...1111111111...",
    "...1113111311...",
    "..111111111111..",
    "..111111111111..",
    "..113111131111..",
    ".11111111111111.",
    ".11111111111111.",
    ".13311333113331.",
    "....11....11....",
]
LADY_WALK2 = LADY_TOP + [
    "...1111111111...",
    "...1113111311...",
    "..111111111111..",
    "..111111111111..",
    "..113111131111..",
    ".11111111111111.",
    ".11111111111111.",
    ".13311333113331.",
    "......11..11....",
]
LADY_PANIC = [
    ".....3333.......",
    "...33333333.....",
    "..1111111111....",
    ".11111111111111.",
    ".2....2222....2.",
    ".2...232232...2.",
    ".22...2222...22.",
    "..2...2112...2..",
    "..11...22...11..",
    "...1133333311...",
    "....11111111....",
    "....11111111....",
    ".....111111.....",
    ".....111111.....",
    ".....111111.....",
    "....11111111....",
    "...1111111111...",
    "...1113111311...",
    "..111111111111..",
    "..111111111111..",
    "..113111131111..",
    ".11111111111111.",
    ".11111111111111.",
    ".13311333113331.",
    "....11....11....",
]

# --- rat (vers la droite) -------------------------------------------------
RAT1 = [
    ".........11.....",
    "....2222.122....",
    "..2222222222222.",
    "3.22222222221223",
    ".3322222222222..",
    "...2222222222...",
    "....1.1...1.1...",
]
RATG1 = [               # rat des gros plans (vers la droite) : 1 brun foncé, 2 brun, 3 rose
    "....................11..11......",
    "...................1331131......",
    "..........111111111133111.......",
    "........11222222222211221111....",
    "......112222222222222222221.11..",
    ".....12222222222222222222221.1..",
    "....122222222222222222222222113.",
    "...1222222222222222222222222213.",
    "...12222222222222222222222221...",
    "..3122222222222222222222221.....",
    ".3..11222222222222222221111.....",
    "3.....1112111111112111..........",
    "3......13.3.......3.13..........",
    ".3....33..33.....33..33.........",
]
RATG2 = [
    "....................11..11......",
    "...................1331131......",
    "..........111111111133111.......",
    "........11222222222211221111....",
    "......112222222222222222221.11..",
    ".....12222222222222222222221.1..",
    "....122222222222222222222222113.",
    "...1222222222222222222222222213.",
    "...12222222222222222222222221...",
    "..3122222222222222222222221.....",
    "..3.11222222222222222221111.....",
    ".3....11121111111112111.........",
    ".3.....3.13.......31.3..........",
    "3.....33...33....33...33........",
]
RAT2 = [
    ".........11.....",
    "....2222.122....",
    "..2222222222222.",
    "3.22222222221223",
    ".3322222222222..",
    "...2222222222...",
    "...1...1.1...1..",
]
# rat projeté, roulé en boule (deux images de rotation)
RATBALL1 = [
    "..2222..",
    ".222212.",
    "22222223",
    "2222222.",
    "3222222.",
    ".32222..",
    "..33....",
]
RATBALL2 = [
    "..33....",
    ".32222..",
    "3222222.",
    "2222222.",
    "22222223",
    ".222212.",
    "..2222..",
]

# --- Bruno Martinot : tenue de tennis blanche, raquette -------------------
BRUNO_TOP = [
    ".....33333......",
    "....3333333.....",
    "....3322223.....",
    ".....222222.....",
    ".....232232.....",
    ".....222222.....",
    "......2332......",
    ".......22.......",
    ".....111111.....",
    "....11111111....",
    "...1111111111...",
    "...1111111111...",
]
BRUNO_STAND = BRUNO_TOP + [
    "...11.1111.11...",
    "...11.1111.11...",
    "...22.1111.22...",
    ".....111111..3..",
    ".....111111..3..",
    ".....11..11.333.",
    ".....11..11.313.",
    ".....11..11.333.",
    ".....11..11.....",
    ".....11..11.....",
    ".....11..11.....",
    ".....22..22.....",
    "....333..333....",
]
BRUNO_WALK = BRUNO_TOP + [
    "...11.1111.11...",
    "...11.1111.11...",
    "...22.1111.22...",
    ".....111111..3..",
    ".....111111..3..",
    "....11....11333.",
    "....11....11313.",
    "...11......1333.",
    "...11......11...",
    "..11........11..",
    "..22........22..",
    ".333........333.",
]
# armé : raquette au-dessus de la tête
BRUNO_UP = [
    "...........333..",
    "..........31113.",
    "..........31313.",
    "...........333..",
    "..........3.....",
    ".....33333.3....",
    "....3333333.2...",
    "....3322223.2...",
    ".....222222.2...",
    ".....232232.2...",
    ".....222222.2...",
    "......2332.11...",
    ".......22..11...",
    ".....11111111...",
    "....11111111....",
    "...1111111111...",
    "...11.111111....",
    "...11.111111....",
    "...22.111111....",
    ".....111111.....",
    ".....111111.....",
    ".....11..11.....",
    "....11....11....",
    "....11....11....",
    "...11......11...",
    "...22......22...",
    "..333......333..",
]
# frappe : raquette devant, en bas
BRUNO_HIT = BRUNO_TOP + [
    "...11.111111....",
    "...11.11111111..",
    "...22.1111..222.",
    ".....111111...3.",
    ".....111111...33",
    "....11....11.313",
    "....11....11.333",
    "...11......11...",
    "...11......11...",
    "..11........11..",
    "..22........22..",
    ".333........333.",
]
# porté en triomphe : bras levés (vu jusqu'à la taille)
BRUNO_CHEER = [
    ".2..33333..2....",
    ".2.3333333.2....",
    ".2.3322223.2....",
    ".11.222222.11...",
    "..1.232232.1....",
    "..1.222222.1....",
    "..11.2112.11....",
    "...1..22..1.....",
    "...1111111111...",
    "....11111111....",
    "....11111111....",
    "....11111111....",
]

# --- divers ----------------------------------------------------------------
STAR1 = [
    "...3....",
    "...3....",
    ".33333..",
    "...3....",
    "...3....",
]
STAR2 = [
    ".3...3..",
    "..3.3...",
    "...3....",
    "..3.3...",
    ".3...3..",
]
RACKET = [                  # la raquette de Bruno (tamis brun tressé), pour tous
    ".333.",
    "3.3.3",
    "33.33",
    "3.3.3",
    "33.33",
    "3.3.3",
    ".333.",
    "..3..",
    "..3..",
    "..3..",
]
BIG_RACKET = [              # raquette brandie pour frapper : plus grande (13 px, 40 % de Bruno)
    ".33333.",
    "3.3.3.3",
    "33.3.33",
    "3.3.3.3",
    "33.3.33",
    "3.3.3.3",
    "33.3.33",
    ".33333.",
    "...3...",
    "...3...",
    "...3...",
    "...3...",
    "...3...",
]
POLE = ["111....."] * 8         # fût de réverbère (noir), repassé devant ceux qui sont derrière
EXCL = [
    "..33..",
    "..33..",
    "..33..",
    "..33..",
    "..33..",
    "......",
    "..33..",
]
CONFETTI = [
    "33",
    "33",
]
BIRD1 = [               # mouette (silhouette noire), ailes hautes
    "1......1",
    ".1....1.",
    "..1..1..",
    "...11...",
]
BIRD2 = [               # ailes basses
    "........",
    "...11...",
    ".11..11.",
    "1......1",
]
PUPIL_S = [            # pupilles des gros plans (noir de la palette 0)
    "11",
    "11",
]
PUPIL_L = [
    ".11.",
    "1111",
    "1111",
    ".11.",
]
SWEAT = [
    "..3.",
    ".33.",
    ".33.",
]


BIN = (["1111111111111111", "1222222222222221", ".11111111111111."] +
       [".1" + ''.join('1' if (k % 3 == 2) else '2' for k in range(12)) + "1." if r != 5 else ".11111111111111." for r in range(12)] +
       [".11111111111111."])          # poubelle de bois cerclée (palette des rats : bruns), 16 px :
                                      # deux rangées de sprites


def tall(rows):
    """Bruno plus grand et imposant que les passants (24 -> 30 px) : buste et
    jambes allongés, la tête reste celle du joueur"""
    out = []
    for k, r in enumerate(rows):
        out.append(r)
        if k in (9, 11, 13, 16, 18, 20):
            out.append(r)
    return out


def game_pose(legs, arms):
    import gamepl
    c = gamepl.pose(legs, arms)
    m = {0: '.', 1: '2', 2: '1', 3: '3'}       # peau -> 2, tenue -> 1, cheveux et raquette -> 3
    return [''.join(m[v] for v in r) for r in c]


# épée de l'adoubement (palette 3 : 1 blanc, 2 or pâle, 3 brun : la lame est
# bordée de brun pour se détacher sur la tenue blanche), pivot à la poignée ;
# levée, en diagonale, puis posée sur l'épaule de Bruno
SWORD = ["...3...", "..313..", "..313.."] + ["..313.."] * 25 + [
    "2222222", ".22222.", "..333..", "..3.3..", "..333..", "..3.3..", "..222.."]
SWORD_PIVOT = (3, 31)       # (colonne, ligne) de la main


def sword_rot(deg):
    """dessin de l'épée tourné (sens trigonométrique, plus proche voisin)
    autour de la poignée ; renvoie (lignes, ox, oy)"""
    import math
    a = math.radians(deg)
    ca, sa = math.cos(a), math.sin(a)
    px, py = SWORD_PIVOT
    pts = {}
    R = 40
    for y in range(-R, R + 1):
        for x in range(-R, R + 1):
            # point de l'écran (x, y) -> point du dessin d'origine
            sx = ca * x - sa * y + px
            sy = sa * x + ca * y + py
            ix, iy = int(round(sx)), int(round(sy))
            if 0 <= iy < len(SWORD) and 0 <= ix < 7 and SWORD[iy][ix] != '.':
                pts[(x, y)] = SWORD[iy][ix]
    x0 = min(x for x, _ in pts); x1 = max(x for x, _ in pts)
    y0 = min(y for _, y in pts); y1 = max(y for _, y in pts)
    rows = [''.join(pts.get((x, y), '.') for x in range(x0, x1 + 1)) for y in range(y0, y1 + 1)]
    return rows, -x0, -y0


def double(rows):
    """dessin agrandi x2 (rats des gros plans, à l'échelle des bustes)"""
    out = []
    for r in rows:
        w = ''.join(c * 2 for c in r)
        out += [w, w]
    return out


class Grid:
    """petite toile de caractères pour dessiner un sprite au trait"""
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.g = [['.'] * w for _ in range(h)]

    def p(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.g[y][x] = str(c)

    def r(self, x, y, w, h, c):
        for j in range(y, y + h):
            for i in range(x, x + w):
                self.p(i, j, c)

    def ell(self, cx, cy, rx, ry, c, ring=False):
        for j in range(cy - ry - 1, cy + ry + 2):
            for i in range(cx - rx - 1, cx + rx + 2):
                d = ((i - cx) / (rx + .4)) ** 2 + ((j - cy) / (ry + .4)) ** 2
                if d <= 1 and (not ring or ((i - cx) / (rx - .6)) ** 2 + ((j - cy) / (ry - .6)) ** 2 > 1):
                    self.p(i, j, c)

    def line(self, x0, y0, x1, y1, c, w=1):
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for k in range(n + 1):
            x = x0 + (x1 - x0) * k / n
            y = y0 + (y1 - y0) * k / n
            self.r(int(round(x - (w - 1) / 2)), int(round(y - (w - 1) / 2)), w, w, c)

    def rows(self):
        return [''.join(r) for r in self.g]


def bruno_raised(both=False):
    """Bruno bras levés, sa raquette (celle de tous, 5 x 10) brandie à bout de
    bras : 16 x 40 ; both : les deux bras en V (triomphe), sinon le bras gauche
    lancé vers le haut (smash)"""
    body = tall(game_pose('stand', 'ready'))
    g = Grid(24, 40)                            # (24 de large : la place d'un coude)
    for j, r in enumerate(body):
        for i, c in enumerate(r):
            if c == '.':
                continue
            if j >= 9 and (i <= 3 or (i >= 11 and j < 28) or (j >= 17 and i >= 12)):
                continue                        # (bras et raquette du dessin d'origine retirés)
            if j >= 9 and j < 17 and (i == 4 and c == '2'):
                continue
            g.p(i, 10 + j, c)
    # bras droit levé, naturel : manche du polo à l'épaule, bras qui s'écarte
    # jusqu'au coude (15, 14), avant-bras qui monte à la main sous le manche
    for j, r in enumerate(BIG_RACKET):          # (la grande raquette, comme pour frapper)
        for i, c in enumerate(r):
            if c != '.':
                g.p(12 + i, j, c)
    for y in range(14, 17):
        g.r(11 + (19 - y) * 4 // 5, y, 2, 1, 2)  # bras : de la manche au coude
    g.r(15, 10, 2, 4, 2)                        # avant-bras
    g.r(14, 9, 3, 3, 2)                         # main sur le manche
    g.r(11, 17, 2, 2, 1); g.p(13, 17, 1)        # manche courte du polo
    # bras gauche : en V (triomphe), plus bas (salut) ou tendu vers le haut (smash)
    if both == 2:
        for y in range(15, 20):
            g.r(2 - (19 - y) // 2, y, 2, 1, 2)
        g.r(0, 12, 2, 3, 2)
    elif both:
        for y in range(11, 20):
            g.r(2 - (19 - y) // 3, y, 2, 1, 2)
        g.r(0, 8, 3, 3, 2)
    else:
        for y in range(10, 20):
            g.r(2 - (19 - y) // 4, y, 2, 1, 2)
        g.r(0, 7, 3, 3, 2)
    return g.rows()


def bruno_hit():
    """Bruno qui frappe : bras droit tendu en avant vers le haut, sa raquette
    (5 x 10, celle de tous) au bout du bras ; 24 x 40, origine x = 8"""
    body = tall(game_pose('stand', 'ready'))
    g = Grid(24, 40)
    for j, r in enumerate(body):
        for i, c in enumerate(r):
            if c == '.':
                continue
            if j >= 9 and ((i >= 11 and j < 28) or (j >= 17 and i >= 12)):
                continue                        # (bras droit et raquette d'origine retirés)
            g.p(i, 10 + j, c)
    for j, r in enumerate(BIG_RACKET):          # raquette brandie devant lui
        for i, c in enumerate(r):
            if c != '.':
                g.p(15 + i, j, c)
    for y in range(12, 20):                     # bras tendu, de l'épaule vers l'avant
        g.r(12 + (19 - y) * 5 // 7, y, 2, 1, 2)
    g.r(17, 9, 3, 3, 2)                         # main sur le manche
    return g.rows()


def bruno_backhand():
    """revers vers la droite (main droite, à gauche de l'écran, comme au gros plan) :
    le bras part de l'épaule gauche de l'écran et croise devant le torse jusqu'à
    la raquette, à droite ; l'autre bras pend ; 24 x 40, origine x = 8"""
    body = tall(game_pose('stand', 'ready'))
    g = Grid(24, 40)
    for j, r in enumerate(body):
        for i, c in enumerate(r):
            if c == '.':
                continue
            if j >= 9 and (i <= 3 or (i >= 11 and j >= 17) or (i >= 12)):
                continue                        # (bras gauche et raquette d'origine retirés)
            g.p(i, 10 + j, c)
    for y in range(19, 27):
        g.p(12, y, 2)                           # bras libre, le long du corps
    for j, r in enumerate(BIG_RACKET):          # raquette, à droite
        for i, c in enumerate(r):
            if c != '.':
                g.p(15 + i, j, c)
    for x in range(4, 18):                      # bras qui croise devant le torse
        y = 19 - (x - 4) * 8 // 13
        g.r(x, y, 1, 2, 2)
    g.r(17, 9, 3, 3, 2)                         # main sur le manche
    g.p(4, 25, '.'); g.p(4, 26, '.')            # (reste de l'ancien bras gauche)
    return g.rows()


def bruno_pavois(v):
    """Bruno assis sur le pavois (planche de bois) : le même dessin que dans la
    rue (petite tête, cheveux bruns, polo blanc, short brun, jambes nues,
    chaussures brunes), bras levés, sa raquette brandie à droite ;
    palette 3 (1 blanc, 2 peau, 3 brun) ; v : 0/1, le bras gauche salue ;
    origine : dessous de la planche"""
    g = Grid(40, 52)
    # planche : dessus clair (peau = bois clair), tranche brune, veinures
    g.r(1, 41, 38, 1, 2); g.r(1, 42, 38, 2, 3)  # (le bas de la planche tombe sur une
    for x in (6, 17, 29):                        #  limite de tuile : 8 sprites par ligne)
        g.p(x, 41, 3)
    # buste et bras levés : le Bruno de la rue, raquette brandie à bout de bras
    rows = bruno_raised(both=2 if v else True)
    top = next(k for k in range(20, len(rows)) if rows[k][5:11] == '333333')
    X, Y = 12, 37 - top
    for j in range(top):
        for i, c in enumerate(rows[j]):
            if c != '.':
                g.p(X + i, Y + j, c)
    # assis : short élargi posé sur la planche (cuisses vues de face), genoux
    # écartés, tibias qui pendent devant la tranche, pieds en dehors
    g.r(X + 4, 36, 8, 4, 3)
    g.r(X + 3, 38, 1, 2, 3); g.r(X + 12, 38, 1, 2, 3)
    for kx in (X + 3, X + 10):
        g.r(kx, 40, 3, 2, 2)                     # genoux
    for lx in (X + 4, X + 10):
        g.r(lx, 42, 2, 7, 2)                     # tibias, devant la planche
    g.r(X + 2, 49, 4, 2, 3); g.r(X + 10, 49, 4, 2, 3)   # chaussures
    return g.rows()


def porteur(v):
    """porteur vu de face, en bras de chemise et gilet noir, bras levés
    pour tenir le pavois ; palette 0 (1 noir, 2 peau, 3 blanc) ; v : pas"""
    g = Grid(16, 32)
    g.r(2, 0, 3, 2, 2); g.r(11, 0, 3, 2, 2)      # mains sous la planche
    g.r(2, 2, 3, 9, 3); g.r(11, 2, 3, 9, 3)      # manches de chemise
    g.r(3, 11, 10, 2, 3)                          # épaules
    g.ell(8, 7, 2, 3, 2)                          # tête (entre les bras)
    g.r(6, 3, 5, 2, 1)                            # cheveux
    g.p(7, 7, 1); g.p(9, 7, 1)                    # yeux
    g.r(7, 9, 3, 1, 1)                            # moustache
    g.r(4, 13, 8, 8, 1)                           # gilet
    g.r(7, 13, 2, 3, 3)                           # col de chemise
    g.p(8, 16, 3); g.p(8, 18, 3)                  # boutons
    g.r(4, 21, 8, 1, 3)                           # bas de chemise
    if v == 0:                                    # jambes : un pas, l'autre
        g.r(4, 22, 3, 8, 1); g.r(9, 22, 3, 7, 1)
        g.r(3, 30, 4, 2, 1); g.r(9, 29, 4, 2, 1)
    else:
        g.r(4, 22, 3, 7, 1); g.r(9, 22, 3, 8, 1)
        g.r(3, 29, 4, 2, 1); g.r(9, 30, 4, 2, 1)
    return g.rows()


SPARK = ["22", "22"]                              # étincelles des feux d'artifice
SPARK2 = ["..1..", "..2..", "12321", "..2..", "..1.."]


def build_closeup(ss):
    """sprites des gros plans : en tête de la table, le reste de la table
    ($1000) sert au bas du décor des gros plans"""
    ss.meta('ratg1', RATG1, 2)
    ss.meta('ratg2', RATG2, 2)
    ss.meta('star1', STAR1, 3, ox=4, oy=4)
    ss.meta('star2', STAR2, 3, ox=4, oy=4)
    ss.meta('excl', EXCL, 3, ox=4, oy=8)
    ss.meta('sweat', SWEAT, 3, ox=2, oy=2)
    ss.meta('pups', double(PUPIL_S), 0, ox=2, oy=6)
    ss.meta('pupl', double(PUPIL_L), 0, ox=4, oy=4)
    ss.meta('conf', CONFETTI, 3, ox=0, oy=0)
    for name, deg in (('swu', 0), ('swd', 40), ('swf', 82)):     # (82 : posée sur l'épaule)
        rows, ox, oy = sword_rot(deg)
        ss.meta(name, rows, 3, ox=ox, oy=oy)


def fit24(rows, n=24):
    """passant ramené à 24 lignes (3 rangées de sprites au lieu de 4 : 8 sprites
    par ligne) : lignes répétées retirées par le haut (chapeau, buste), les mains
    et les pieds ne bougent pas"""
    rows, hat = list(rows), 0
    while len(rows) > n:
        for k in range(1, len(rows)):
            if rows[k] == rows[k - 1] and (k >= 4 or hat < 2):
                hat += k < 4
                del rows[k]
                break
        else:
            del rows[len(rows) // 2]
    return rows


def nocane(rows):
    """le monsieur armé de ses raquettes : la canne lâchée"""
    out = []
    for j, r in enumerate(rows):
        r = list(r)
        if j >= 14:
            if j == 14 or (r[13] == '1' and r[12] != '1'):
                r[13] = '.'
            r[14] = '.'
        out.append(''.join(r))
    return out


def build(ss):
    ss.meta('gent1', fit24(GENT_WALK1), 0)
    ss.meta('gent2', fit24(GENT_WALK2), 0)
    ss.meta('gentn1', nocane(fit24(GENT_WALK1)), 0)
    ss.meta('gentn2', nocane(fit24(GENT_WALK2)), 0)
    ss.meta('gentp', fit24(GENT_PANIC), 0)
    ss.meta('gentc1', GENT_CLING, 0)
    ss.meta('gentc2', GENT_CLING2, 0)
    ss.meta('gents', fit24(GENT_SMASH), 0)
    gs = [list(r) for r in fit24(GENT_SMASH)]     # (armé : sans la canne, le poing ganté levé tient la raquette)
    for j in range(3):
        for i in range(13, 16):
            gs[j][i] = '.'
    gs[2][12] = '3'; gs[2][13] = '3'; gs[1][13] = '3'
    ss.meta('gentsn', [''.join(r) for r in gs], 0)
    ss.meta('lady1', fit24(LADY_WALK1), 1)
    ss.meta('lady2', fit24(LADY_WALK2), 1)
    ss.meta('ladyp', fit24(LADY_PANIC), 1)
    ss.meta('bird1', BIRD1, 0, ox=4, oy=4)
    ss.meta('bird2', BIRD2, 0, ox=4, oy=4)
    ss.meta('rat1', RAT1, 2)
    ss.meta('rat2', RAT2, 2)
    ss.meta('ratb1', RATBALL1, 2, ox=4, oy=4)
    ss.meta('ratb2', RATBALL2, 2, ox=4, oy=4)
    # Bruno : le joueur du jeu (draw_person de tools/gen_assets.py, vue de
    # face), couleurs passées dans la palette 3 (1 blanc, 2 peau, 3 brun)
    ss.meta('bin', BIN, 2)
    ss.meta('binp', ["1" * 16] * 21, 0)   # (masque de la poubelle du défilé)
    ss.meta('bru', tall(game_pose('stand', 'ready')), 3)
    ss.meta('bruw', tall(game_pose('runA', 'ready')), 3)
    ss.meta('bruw2', tall(game_pose('runB', 'ready')), 3)
    ss.meta('bruu', bruno_raised(), 3, ox=8)   # (24 de large : le corps reste sur x)
    ss.meta('bruh', bruno_hit(), 3, ox=8)
    ss.meta('brub', bruno_backhand(), 3, ox=8)
    ss.meta('bruc', game_pose('stand', 'cheer'), 3)
    ss.meta('pav0', bruno_pavois(0), 3, ox=20, oy=48)
    ss.meta('pav1', bruno_pavois(1), 3, ox=20, oy=48)
    ss.meta('port0', porteur(0), 0)
    ss.meta('port1', porteur(1), 0)
    ss.meta('spk', SPARK2, 1, ox=2, oy=2)
    ss.meta('spkb', SPARK2, 2, ox=2, oy=2)
    ss.meta('spk1', SPARK, 1, ox=0, oy=0)
    ss.meta('spk1b', SPARK, 2, ox=0, oy=0)
    ss.meta('racket', RACKET, 3, ox=2, oy=10)
    ss.meta('pole', POLE, 0, ox=0, oy=0)
