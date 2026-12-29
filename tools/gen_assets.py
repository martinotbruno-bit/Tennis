#!/usr/bin/env python3
"""Génère toutes les ressources graphiques originales de Royal Martinot.

Sorties :
  assets/tiles.chr      8 Ko de CHR (table 0 = décors/texte, table 1 = sprites)
  src/assets_data.c     nametables compressées + tables de tuiles des sprites
  assets/preview_*.png  aperçus (si Pillow est disponible)

Tout est dessiné par programme : aucune ressource externe.
"""
import os, sys, random

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
random.seed(1234)  # génération déterministe (compilation reproductible)

# --------------------------------------------------------------------------
# Géométrie du court (doit rester identique à src/court.h)
# --------------------------------------------------------------------------
TOP_BASE, BOT_BASE, NET_Y = 48, 216, 132
TOP_SERV, BOT_SERV = 87, 177
SGL_L, SGL_R = 74, 182
DBL_L, DBL_R = 54, 202
CENTER_X = 128

# --------------------------------------------------------------------------
# Police 5x7 (majuscules sans accents, chiffres, ponctuation)
# --------------------------------------------------------------------------
FONT = {
 "'":["00100","00100","01000","00000","00000","00000","00000"],
 'A':["01110","10001","10001","11111","10001","10001","10001"],
 'B':["11110","10001","10001","11110","10001","10001","11110"],
 'C':["01110","10001","10000","10000","10000","10001","01110"],
 'D':["11110","10001","10001","10001","10001","10001","11110"],
 'E':["11111","10000","10000","11110","10000","10000","11111"],
 'F':["11111","10000","10000","11110","10000","10000","10000"],
 'G':["01110","10001","10000","10111","10001","10001","01111"],
 'H':["10001","10001","10001","11111","10001","10001","10001"],
 'I':["01110","00100","00100","00100","00100","00100","01110"],
 'J':["00111","00010","00010","00010","00010","10010","01100"],
 'K':["10001","10010","10100","11000","10100","10010","10001"],
 'L':["10000","10000","10000","10000","10000","10000","11111"],
 'M':["10001","11011","10101","10101","10001","10001","10001"],
 'N':["10001","11001","10101","10011","10001","10001","10001"],
 'O':["01110","10001","10001","10001","10001","10001","01110"],
 'P':["11110","10001","10001","11110","10000","10000","10000"],
 'Q':["01110","10001","10001","10001","10101","10010","01101"],
 'R':["11110","10001","10001","11110","10100","10010","10001"],
 'S':["01111","10000","10000","01110","00001","00001","11110"],
 'T':["11111","00100","00100","00100","00100","00100","00100"],
 'U':["10001","10001","10001","10001","10001","10001","01110"],
 'V':["10001","10001","10001","10001","10001","01010","00100"],
 'W':["10001","10001","10001","10101","10101","10101","01010"],
 'X':["10001","10001","01010","00100","01010","10001","10001"],
 'Y':["10001","10001","01010","00100","00100","00100","00100"],
 'Z':["11111","00001","00010","00100","01000","10000","11111"],
 '0':["01110","10001","10011","10101","11001","10001","01110"],
 '1':["00100","01100","00100","00100","00100","00100","01110"],
 '2':["01110","10001","00001","00010","00100","01000","11111"],
 '3':["11111","00010","00100","00010","00001","10001","01110"],
 '4':["00010","00110","01010","10010","11111","00010","00010"],
 '5':["11111","10000","11110","00001","00001","10001","01110"],
 '6':["00110","01000","10000","11110","10001","10001","01110"],
 '7':["11111","00001","00010","00100","01000","01000","01000"],
 '8':["01110","10001","10001","01110","10001","10001","01110"],
 '9':["01110","10001","10001","01111","00001","00010","01100"],
 ':':["00000","00100","00100","00000","00100","00100","00000"],
 '-':["00000","00000","00000","11111","00000","00000","00000"],
 '.':["00000","00000","00000","00000","00000","01100","01100"],
 '!':["00100","00100","00100","00100","00100","00000","00100"],
 '?':["01110","10001","00001","00010","00100","00000","00100"],
 '/':["00001","00010","00010","00100","01000","01000","10000"],
 "'":["00100","00100","01000","00000","00000","00000","00000"],
 '>':["01000","00100","00010","00001","00010","00100","01000"],
 '<':["00010","00100","01000","10000","01000","00100","00010"],
 '*':["00000","00100","10101","01110","10101","00100","00000"],
 '=':["00000","00000","11111","00000","11111","00000","00000"],
 '+':["00000","00100","00100","11111","00100","00100","00000"],
 '(':["00010","00100","01000","01000","01000","00100","00010"],
 ')':["01000","00100","00010","00010","00010","00100","01000"],
 '#':["01010","11111","01010","01010","11111","01010","00000"],
 ',':["00000","00000","00000","00000","01100","00100","01000"],
 '@':["00000","01110","11111","11111","11111","01110","00000"],   # rond plein : set gagné
 '%':["11001","11010","00010","00100","01000","01011","10011"],
}

def font_tile(ch):
    """Tuile 8x8 : texte couleur 3 avec ombre portée couleur 1."""
    t = [[0]*8 for _ in range(8)]
    g = FONT.get(ch)
    if not g:
        return t
    for y, row in enumerate(g):
        for x, c in enumerate(row):
            if c == '1':
                # ombre en bas à droite
                if x+2 < 8 and y+1 < 8 and t[y+1][x+2] == 0:
                    t[y+1][x+2] = 1
    for y, row in enumerate(g):
        for x, c in enumerate(row):
            if c == '1':
                t[y][x+1] = 3
    return t

def blank():
    return [[0]*8 for _ in range(8)]

# --------------------------------------------------------------------------
# Encodage CHR
# --------------------------------------------------------------------------
def encode_tile(t):
    lo = bytearray(8); hi = bytearray(8)
    for y in range(8):
        for x in range(8):
            v = t[y][x]
            if v & 1: lo[y] |= 0x80 >> x
            if v & 2: hi[y] |= 0x80 >> x
    return bytes(lo) + bytes(hi)

def tz_pack(b):
    """tuile compressée pour tz_unpack (crt0.s) : masque de 16 bits (bit i à 1 :
    l'octet i répète le précédent, 0 avant le premier), puis les octets nouveaux"""
    m, out, prev = 0, bytearray(), 0
    for i, v in enumerate(b):
        if v == prev: m |= 1 << i
        else: out.append(v)
        prev = v
    return bytes([m & 255, m >> 8]) + bytes(out)

def tkey(t):
    return tuple(tuple(r) for r in t)

# --------------------------------------------------------------------------
# Table 0 : arrière-plans
# --------------------------------------------------------------------------
bg_tiles = [None]*256
for code in range(0x20, 0x60):
    bg_tiles[code] = font_tile(chr(code))
bg_tiles[0] = blank()
# Tuile 0x01 : bloc plein couleur 1 (cadres de menu), 0x02 : couleur 2, 0x03 : couleur 3
for i, c in ((1, 1), (2, 2), (3, 3)):
    bg_tiles[i] = [[c]*8 for _ in range(8)]
# 0x04 : flèche curseur (couleur 3)
cur = blank()
for y in range(7):
    w = 4 - abs(3 - y)
    for x in range(w + 1):
        cur[y][x+1] = 3
bg_tiles[4] = cur

free_bg = [i for i in range(256) if bg_tiles[i] is None]
bg_index = {}
for i, t in enumerate(bg_tiles):
    if t is not None:
        bg_index.setdefault(tkey(t), i)

def bg_alloc(t):
    k = tkey(t)
    if k in bg_index:
        return bg_index[k]
    if not free_bg:
        sys.exit("ERREUR : plus de tuiles libres dans la table d'arrière-plan")
    i = free_bg.pop(0)
    bg_tiles[i] = t
    bg_index[k] = i
    return i

def bitmap_to_nametable(bmp, attr_fn):
    """bmp[240][256] -> 960 octets de tuiles + 64 octets d'attributs."""
    nt = bytearray(960)
    for ty in range(30):
        for tx in range(32):
            t = [bmp[ty*8+y][tx*8:tx*8+8] for y in range(8)]
            nt[ty*32+tx] = bg_alloc([list(r) for r in t])
    at = bytearray(64)
    for ay in range(8):
        for ax in range(8):
            v = 0
            for q, (dx, dy) in enumerate(((0,0),(1,0),(0,1),(1,1))):
                bx, by = ax*2+dx, ay*2+dy
                v |= (attr_fn(bx, by) & 3) << (q*2)
            at[ay*8+ax] = v
    return bytes(nt) + bytes(at)

# ---------------------------- Court --------------------------------------
def draw_net(b, rect, shake=False):
    """Filet : bande blanche de 2 px (couleur 2), mailles aérées (couleur 3,
    on voit le court à travers), câble du bas, sangle centrale, ombre portée
    tramée sur le court, poteaux avec reflet et tête claire. shake : mailles
    décalées et bande affaissée d'un pixel (animation quand la balle touche)."""
    x0n, x1n = DBL_L - 6, DBL_R + 6
    vs = 2 if shake else 0
    hs = 1 if shake else 0
    for y in range(NET_Y - 5, NET_Y):
        for x in range(x0n, x1n + 1):
            strand = (x % 4 == vs) or ((y - NET_Y + hs) % 2 == 0)
            b[y][x] = 3 if strand else 1
    rect(x0n, NET_Y, x1n, NET_Y, 3)                         # câble du bas
    rect(x0n, NET_Y - 7 + hs, x1n, NET_Y - 6 + hs, 2)       # bande blanche
    if hs:
        rect(x0n, NET_Y - 7, x1n, NET_Y - 7, 1)              # (affaissée)
    rect(CENTER_X - 1, NET_Y - 5, CENTER_X + 1, NET_Y, 2)    # sangle centrale (3 px, centrée sur la colonne 128, version 2.65)
    for y in (NET_Y + 1, NET_Y + 2):                         # ombre portée
        for x in range(x0n + 2, x1n + 3):
            if (x + y) % 2 == 0 and (y == NET_Y + 1 or x % 4 < 2):
                b[y][x] = 3
    for px in (DBL_L - 6, DBL_R + 4):                        # poteaux (aux bouts du filet)
        rect(px, NET_Y - 11, px + 2, NET_Y + 1, 3)
        rx = px if px < 128 else px + 2                      # reflet côté extérieur (symétrique, version 2.65)
        rect(rx, NET_Y - 10, rx, NET_Y, 2)
        rect(px, NET_Y - 11, px + 2, NET_Y - 11, 2)          # tête

# Chaise d'arbitre classique, dessinée dans le décor de chaque court, au
# niveau du filet : 16 x 48 px, x 32-47, y 112-159 (3 blocs d'attributs en
# palette 3, inutilisée ailleurs sur le court : 1 noir, 2 jaune, 3 blanc ;
# mêmes couleurs de jour, de nuit et sous la pluie).
CHAIR = [[0]*16 for _ in range(32)]
def cset(x0, y0, x1, y1, c):
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            CHAIR[y][x] = c
# petite chaise de profil (environ 60 % de l'ancienne), l'arbitre regarde à
# droite (le court) ; ses jambes descendent du siège au repose-pieds
cset(1, 6, 2, 30, 1); cset(2, 7, 2, 30, 3); cset(1, 6, 3, 6, 1)   # dossier et pied arrière
cset(1, 17, 9, 17, 3); cset(1, 18, 9, 18, 1); cset(5, 17, 6, 17, 2)   # siège, plaque
cset(8, 19, 9, 23, 1); cset(8, 24, 11, 24, 1)                       # jambes, chaussures
cset(7, 25, 12, 25, 3); cset(7, 26, 12, 26, 1)                      # repose-pieds
cset(10, 27, 11, 30, 1); cset(11, 27, 11, 30, 3)                    # pied avant
cset(3, 23, 7, 23, 3); cset(3, 24, 7, 24, 1)                        # traverse
cset(0, 31, 3, 31, 1); cset(9, 31, 12, 31, 1)                       # patins
CHAIR_X, CHAIR_Y = 32, 112      # au bord du court, contre le poteau ; centrée sur le filet (bande : y 125-132)
# (3.47) option CAMERA FIXE : la chaise peut passer à droite (CS = 1), en
# miroir (x 208-223, bloc d'attributs 13). Le décor avec la chaise à droite
# n'est pas stocké entier : seulement les tuiles et attributs qui changent
# (ump_flat*, ump_persp*), appliqués par load_court (extras.c)
CS = 0
CHAIR_M = [row[::-1] for row in CHAIR]
def chair_x():
    return CHAIR_X if CS == 0 else 256 - CHAIR_X - 16
def chair_put(b):
    """Chaise dans l'image b, du côté CS. À droite, le bloc d'attributs
    (palette 3 : 1 noir, 2 peau, 3 blanc) touche le bord du court en x 208 :
    ses pixels en x 208 prennent la couleur la plus proche (surface -> abords,
    blanc -> blanc, filet noir -> noir) ; le reste du bloc est effacé."""
    cx, ch = chair_x(), (CHAIR if CS == 0 else CHAIR_M)
    for y in range(32):
        for x in range(16):
            if CS and x == 0 and not ch[y][x]:
                b[CHAIR_Y + y][cx] = (0, 0, 3, 1)[b[CHAIR_Y + y][cx]]   # (x 208 : bord du court)
            else:
                b[CHAIR_Y + y][cx + x] = ch[y][x]                       # (le fond du bloc effacé, comme à gauche)

CLUB_ROWS = (6, 7, 12, 13, 20, 21, 26, 27)     # bancs de spectateurs du club (rangées)
CASTLE_ROWS = (12, 13, 20, 21)                 # balcons du château (rangées)
def rato_water(x, y):
    # (3.87) eau du canal : rides au motif de 8 x 16 px (2 tuiles seulement)
    # (eau grise, reflets verts du gaz)
    r, c = y % 16, x % 8
    return 3 if (r == 2 and c in (1, 2, 3)) or (r == 9 and c in (5, 6)) or (r == 13 and c == 2) else 2
RATO_ROWS = (6, 7, 12, 13, 20, 21, 26, 27)      # (3.87) Ratodrome : rats sur le quai (rangées)
RATO_LAMPS = (9, 16, 23)                       # (3.87) Ratodrome : lanternes à gaz (rangée du haut)

def draw_court(env=0):
    W, H = 256, 240
    b = [[0]*W for _ in range(H)]
    def rect(x0, y0, x1, y1, c):
        for y in range(max(0,y0), min(H,y1+1)):
            for x in range(max(0,x0), min(W,x1+1)):
                b[y][x] = c
    # surface de jeu (couleur 1) avec une marge de dégagement
    # (6 px sur les côtés : le bloc d'attributs x 32-47, à gauche, reste
    # libre pour la chaise d'arbitre, au bord du court)
    rect(DBL_L-6, TOP_BASE-14, DBL_R+6, BOT_BASE+14, 1)
    # lignes (couleur 2)
    rect(DBL_L, TOP_BASE-1, DBL_R, TOP_BASE, 2)        # ligne de fond haute
    rect(DBL_L, BOT_BASE, DBL_R, BOT_BASE+1, 2)        # ligne de fond basse
    for x in (DBL_L, SGL_L, SGL_R, DBL_R):
        rect(x, TOP_BASE, x, BOT_BASE, 2)               # lignes de côté
    rect(SGL_L, TOP_SERV, SGL_R, TOP_SERV, 2)          # lignes de service
    rect(SGL_L, BOT_SERV, SGL_R, BOT_SERV, 2)
    rect(CENTER_X, TOP_SERV, CENTER_X, BOT_SERV, 2)    # ligne médiane de service
    rect(CENTER_X, TOP_BASE+1, CENTER_X, TOP_BASE+3, 2)  # marques centrales
    rect(CENTER_X, BOT_BASE-3, CENTER_X, BOT_BASE-1, 2)
    draw_net(b, rect)
    # bords du court (palette 2) selon l'environnement
    for side in (0, 1):
        x0 = 0 if side == 0 else 224
        for y in range(32, 240):
            for x in range(x0, x0+32):
                b[y][x] = 0
        if env == 0:
            # STADE : tribunes pleines de spectateurs
            for row in range(4, 30):
                for col in range(4):
                    pat = random.choice(CROWD)
                    for yy in range(8):
                        for xx in range(8):
                            b[row*8+yy][x0+col*8+xx] = pat[yy][xx]
        elif env == 1:
            # CLUB : haies, arbres et quelques spectateurs sur des bancs
            for y in range(32, 240):
                for x in range(x0, x0+32):
                    b[y][x] = 1 if (((x % 8)*7 + (y % 8)*3) % 11) else 2
            for k in range(6):
                cx = x0 + (8 if (k % 2) else 24)
                cy = 56 + k*32
                for y in range(cy-9, cy+10):
                    for x in range(cx-9, cx+10):
                        if 0 <= x < 256 and 32 <= y < 240 and (x-cx)**2 + (y-cy)**2 <= 72:
                            b[y][x] = 2 if ((x % 8) + (y % 8)) % 3 else 3
                for y in range(cy+7, cy+12):
                    if y < 240:
                        b[y][cx] = 3
            # bancs de spectateurs : 4 bandes de 2 rangées (palette 3 : visibles
            # sur la verdure)
            for row in CLUB_ROWS:
                for col in range(4):
                    pat = CROWDB[(row * 3 + col + side) % 6]
                    for yy in range(8):
                        for xx in range(8):
                            b[row*8+yy][x0+col*8+xx] = pat[yy][xx]
        elif env == 4:
            # COURT MARGAUX : fond rose pâle (1) parsemé de coeurs (2),
            # de fleurs et d'étoiles (3)
            for y in range(32, 240):
                for x in range(x0, x0+32):
                    b[y][x] = 1
            cols = (0, 1, 2) if side == 0 else (1, 2, 3)
            for row in range(4, 30):
                for col in cols:
                    k = (row + col * 3 + side * 3) % 6     # coeurs, fleurs et étoiles en alternance
                    pat = GIRLY[k // 2] if k % 2 == 0 else None
                    if pat:
                        for yy in range(8):
                            for xx in range(8):
                                b[row*8+yy][x0+col*8+xx] = pat[yy][xx]
        elif env == 5:
            # CHÂTEAU : murs de pierre (une seule tuile de briques répétée),
            # bannières royales, torches, deux balcons de spectateurs.
            # Couleurs (palette 2) : 1 pierre, 2 joints, 3 bannières et flammes
            for y in range(32, 240):
                for x in range(x0, x0+32):
                    ry = y % 8
                    off = 0 if ry < 4 else 4
                    b[y][x] = 2 if (ry % 4 == 3 or (x + off) % 8 == 7) else 1
            bcol = x0 + 8 if side == 0 else x0 + 16          # colonne des bannières
            for trow in (6, 16, 24):                          # bannières (8 x 16)
                y0 = trow * 8
                for yy in range(16):
                    for xx in range(8):
                        y, x = y0 + yy, bcol + xx
                        if yy == 0:
                            b[y][x] = 2                       # hampe
                        elif yy < 11 and 1 <= xx <= 6:
                            b[y][x] = 3 if not (yy in (4, 5) and 3 <= xx <= 4) else 1   # emblème
                        elif yy >= 11 and abs(xx * 2 - 7) <= (15 - yy) * 2 - 2:
                            b[y][x] = 3                       # pointe
            tcol = x0 + 16 if side == 0 else x0 + 8           # torches
            for trow in (10, 18, 28):
                y0 = trow * 8
                for (xx, yy, c) in ((3, 2, 3), (4, 1, 3), (3, 3, 3), (4, 3, 3), (4, 2, 3), (3, 4, 2), (4, 4, 2),
                                    (3, 5, 2), (4, 5, 2), (2, 6, 2), (5, 6, 2)):
                    b[y0 + yy][tcol + xx] = c
            # balcons : spectateurs (palette 3, comme au club)
            for row in CASTLE_ROWS:
                for col in range(4):
                    pat = CROWDB[(row * 3 + col + side) % 6]
                    for yy in range(8):
                        for xx in range(8):
                            b[row*8+yy][x0+col*8+xx] = pat[yy][xx]
        elif env == 7:
            # (3.87) RATODROME : égouts de Londres. Côté écran, un quai de
            # briques (16 px) où les rats se serrent ; côté court, le canal
            # (16 px) d'eau verte, bordé de pierre. Couleurs (palette 2) :
            # 1 briques, 2 joints et pierre, 3 eau verte et flamme du gaz
            q0 = x0 if side == 0 else x0 + 16             # quai
            c0 = x0 + 16 if side == 0 else x0 + 1         # canal (à droite : après la rambarde, x 225)
            for y in range(32, 240):
                for x in range(q0, q0 + 16):
                    ry = y % 8; off = 0 if ry < 4 else 4
                    b[y][x] = 2 if (ry % 4 == 3 or (x + off) % 8 == 7) else 1
                for x in range(c0, c0 + 15):
                    b[y][x] = rato_water(x, y)                # rides
                b[y][c0 if side == 0 else c0 + 14] = 1    # margelle côté quai
            for trow in RATO_LAMPS:                       # lanternes à gaz (8 x 16), au mur du quai
                lx, y0 = q0 + (12 if side == 0 else 4), trow * 8   # (à gauche, colonne 1 : la colonne 0 est masquée par la console)
                for (xx, yy, c) in ((2, 1, 2), (3, 1, 2), (4, 1, 2), (5, 1, 2), (1, 2, 2), (6, 2, 2),
                                    (1, 3, 2), (6, 3, 2), (1, 4, 2), (6, 4, 2), (1, 5, 2), (6, 5, 2),
                                    (2, 6, 2), (3, 6, 2), (4, 6, 2), (5, 6, 2)):
                    b[y0 + yy][lx + xx - 4] = c
                for yy in range(2, 6):
                    for xx in range(2, 6):
                        b[y0 + yy][lx + xx - 4] = 3       # flamme verte
                for yy in range(7, 16):
                    b[y0 + yy][lx - 1] = 2; b[y0 + yy][lx] = 2   # poteau
            for row in RATO_ROWS:                         # rats sur le quai (jeu B, redessiné en rats)
                for col in range(2):
                    pat = CROWDB[(row * 3 + col + side) % 6]
                    for yy in range(8):
                        for xx in range(8):
                            b[row*8+yy][q0+col*8+xx] = pat[yy][xx]
        elif env == 3:
            # CLUB NUDISTE : pas de gradins, spectateurs (au naturel) sur des
            # serviettes dans l'herbe. Couleurs : 1 herbe, 2 peau, 3 serviette
            for y in range(32, 240):
                for x in range(x0, x0+32):
                    b[y][x] = 1
            # quelques spectateurs debout, centrés dans la bande latérale
            # (hors de la zone rognée par les téléviseurs) ; à gauche, la place
            # de la chaise d'arbitre reste libre
            for k in range(5):
                if side == 0 and k == 2:
                    continue
                ty0 = 40 + k * 40
                fan = NUDE_FANS[(k + side) % 3]
                for q in range(6):
                    ty = ty0 + (q // 2) * 8
                    tx = x0 + 8 + (q % 2) * 8
                    for yy in range(8):
                        for xx in range(8):
                            b[ty+yy][tx+xx] = fan[q][yy][xx]
        else:
            # SALLE : gradins côté extérieur (16 px, palette 3), murs et
            # panneaux publicitaires côté court
            xi = x0 + 16 if side == 0 else x0        # bande des panneaux
            xo = x0 if side == 0 else x0 + 16        # bande des gradins
            for y in range(32, 240):
                for x in range(xi, xi+16):
                    b[y][x] = 3 if (y // 8) % 6 == 0 else 1
            for k in range(5):
                y0 = 40 + k*40
                for y in range(y0, y0+20):
                    for x in range(xi+2, xi+14):
                        if 32 <= y < 240:
                            b[y][x] = 2
                for y in range(y0+6, y0+14, 2):
                    for x in range(xi+4, xi+12, 3):
                        if 32 <= y < 240:
                            b[y][x] = 3
            for row in range(4, 30):
                for col in range(2):
                    pat = CROWDB[(row * 5 + col * 2 + side) % 6]
                    for yy in range(8):
                        for xx in range(8):
                            b[row*8+yy][xo+col*8+xx] = pat[yy][xx]
        # rambarde (pas de barrière au club nudiste : simple haie basse)
        # (version 2.65 : à droite en x 225, symétrique de x 31 par rapport à
        # l'axe du court, colonne 128 ; la colonne 224 devient abords)
        bx = 31 if side == 0 else 225
        for y in range(32, 240):
            b[y][bx] = 3 if env not in (3, 7) else (1 if env == 7 else (3 if y % 4 < 2 else 1))   # (3.87 : Ratodrome, parapet de briques)
            if side: b[y][224] = 0
    # chaise d'arbitre (palette 3, voir court_attr)
    chair_put(b)
    # bandeau supérieur réservé au score (couleur 0)
    for y in range(0, 32):
        for x in range(W):
            b[y][x] = 0
    return b

# Spectateurs (version 2.42) : un par tuile, assis en rangées ; 4 modèles
# (cheveux courts, cheveux longs, casquette, cheveux clairs), décalés d'une
# place à l'autre pour casser la grille. Le jeu échange « regard vers le bas »
# et « regard vers le haut » quand la balle change de moitié ; bras levés :
# ola. Tailles : 'big' (vue à plat, premier plan en perspective), 'med',
# 'small' et 'tiny' (4 petites têtes par tuile, foule lointaine).
# Jeu A (stade, palette 2 : 1 peau, 2 gradins, 3 cheveux noirs) : marche des
# gradins (couleur 0) sur la ligne du haut ; maillots noirs, peau claire ou
# couleur des abords. Jeu B (club, salle, château, parc ; palette 3 : 1 noir,
# 2 peau, 3 blanc) : fond 0 (abords), cheveux noirs, maillots blancs ou noirs.
DESIGNS = 4
def spectator(d, view, b=False, size='big'):
    bg, skin, hair = (0, 2, 1) if b else (2, 1, 3)
    eye = hair
    shirts = (3, 1, 3, 3) if b else (3, 1, 3, 1)       # (3.70 : jeu A, plus de maillot en couleur 0 : il prenait la couleur des abords du court, comme un trou dans la tribune)
    shirt = shirts[d]
    t = [[bg] * 8 for _ in range(8)]
    def px(x, y, v):
        if 0 <= x < 8 and 0 <= y < 8: t[y][x] = v
    if not b and size != 'tiny':
        for x in range(8): t[0][x] = 3                  # marche du gradin (3.70 : noire ; la couleur 0, celle des abords du court, zébrait le public de bleu ou de vert)
    if size == 'tiny':
        # deux rangées de deux petites têtes (2 x 2) et bustes (3 x 2)
        for k, (ox, oy) in enumerate(((0, 0), (4, 0), (2, 4), (6, 4))):
            dd = (d + k) % DESIGNS
            sh = 3 if b else (1 if dd != 2 else 3)        # foule lointaine : maillots clairs, peu de noir
            hc = (3 if b else 2) if dd == 3 else hair       # cheveux clairs (blancs au jeu B)
            if view == 'up':
                px(ox + 1, oy, hc); px(ox + 2, oy, hc); px(ox + 1, oy + 1, hc); px(ox + 2, oy + 1, hc)
            else:
                px(ox + 1, oy, hc); px(ox + 2, oy, hc); px(ox + 1, oy + 1, skin); px(ox + 2, oy + 1, skin)
            for x in range(ox, ox + 4 if ox + 4 <= 8 else 8):
                if x != ox + 3: px(x, oy + 2, sh); px(x, oy + 3, sh)
            if view == 'cheer':
                px(ox, oy, skin); px(ox + 3, oy, skin)
        return t
    ox = (2, 1, 3, 2)[d]
    hw, top, hh, bw = {'big': (4, 1, 4, 6), 'med': (4, 2, 3, 5), 'small': (3, 3, 3, 5)}[size]
    hc = skin if (not b and d == 3) else hair             # modèle 3 : cheveux clairs (couleur de peau)
    if b and d == 3: hc = 3                               # jeu B : cheveux blancs
    # tête
    for k in range(hh):
        for xx in range(hw):
            x, y = ox + xx, top + k
            if view == 'up':
                v = hc if k < hh - 1 else skin            # nuque
            elif k == 0:
                v = hc
            elif k == 1 and xx in (1, hw - 2) and hw == 4:
                v = eye                                    # yeux
            elif k == 1 and hw == 3 and xx == 1:
                v = eye
            else:
                v = skin
            if size == 'big' and k == hh - 1 and xx in (0, hw - 1) and view != 'up':
                v = bg                                     # menton arrondi
            px(x, y, v)
    if d == 1 and view != 'up':                            # cheveux longs
        for k in range(1, hh):
            px(ox - 1, top + k, hc); px(ox + hw, top + k, hc)
    if d == 2:                                             # casquette (couleur du maillot)
        cap = 3 if not b else 1
        for xx in range(-1, hw + (1 if view != 'up' else 0)):
            px(ox + xx, top, cap)
    # épaules et buste
    by0 = top + hh
    for y in range(by0, 8):
        for xx in range(-(bw - hw) // 2 - (1 if bw - hw == 2 else 0), hw + (bw - hw + 1) // 2 - (1 if bw - hw == 2 else 0)):
            px(ox + xx, y, shirt)
    if view == 'cheer':                                    # bras levés
        for y in range(top - 1, top + hh):
            px(ox - 1, y, skin); px(ox + hw, y, skin)
    return t

ORDER = (0, 1, 2, 3, 1, 2)       # 6 places, 4 dessins (ola_row : tuiles 5-8 et 13-16)
CROWD = [spectator(d, 'down') for d in ORDER]
CROWD_UP = [spectator(d, 'up') for d in ORDER]
CHEER = [spectator(d, 'cheer') for d in ORDER]
CROWDB = [spectator(d, 'down', True) for d in ORDER]
CROWDB_UP = [spectator(d, 'up', True) for d in ORDER]
CHEERB = [spectator(d, 'cheer', True) for d in ORDER]

# (3.87) Ratodrome : rats spectateurs, mêmes places que le jeu B (crowdb_idx,
# cheerb_idx) : load_court y copie leurs dessins au Ratodrome (le décor à plat
# y dessine le jeu B). Palette 3 : 0 fond, 1 noir, 2 gris (pelage), 3 blanc.
# Modèles : 0 simple, 1 ventre blanc, 2 moustaches blanches, 3 chapeau melon ;
# « up » : vu de dos (la queue dépasse), « cheer » : bras levés, queue dressée
def rat(d, view, size='big'):
    # (fond : briques du quai, couleur 1 = brun des briques au Ratodrome, joints gris)
    t = [[1] * 8 for _ in range(8)]   # (briques sans joints : le gris clair est le pelage)
    def px(x, y, v):
        if 0 <= x < 8 and 0 <= y < 8: t[y][x] = v
    def f(x0, y0, x1, y1, v):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1): px(x, y, v)
    if size == 'tiny':
        for k, (ox, oy) in enumerate(((0, 0), (4, 0), (2, 4), (6, 4))):
            px(ox, oy, 2); px(ox + 2, oy, 2)                    # oreilles
            f(ox, oy + 1, ox + 2, oy + 3, 2)
            if view != 'up': px(ox + 1, oy + 1, 1)             # museau
            dd = (d + k) % DESIGNS
            if dd == 1 and view != 'up': px(ox + 1, oy + 3, 3)  # ventre blanc
            if dd == 3: px(ox + 1, oy, 1)                      # chapeau
            if dd == 2: px(ox + 3, oy + 3, 2)                  # queue
            if view == 'cheer': px(ox + 3, oy, 2); px(ox + 3, oy + 1, 2)
        return t
    ox = (1, 1, 2, 1)[d]
    if size == 'big':
        f(ox, 0, ox + 1, 1, 2); f(ox + 4, 0, ox + 5, 1, 2)      # oreilles rondes
        if view != 'up': px(ox, 1, 3); px(ox + 5, 1, 3)        # (intérieur clair)
        f(ox + 1, 1, ox + 4, 4, 2)                             # tête
        f(ox + 2, 5, ox + 3, 5, 2)                             # museau
        if view != 'up':
            px(ox + 1, 2, 3); px(ox + 4, 2, 3)                 # yeux (luisants)
            px(ox + 2, 5, 1); px(ox + 3, 5, 1)                 # nez
            if d == 2: px(ox, 4, 3); px(ox + 5, 4, 3)          # moustaches
        f(ox, 6, ox + 5, 7, 2)                                 # épaules
        if d == 1 and view != 'up': f(ox + 2, 6, ox + 3, 7, 3) # ventre blanc
        if d == 3: f(ox + 1, 0, ox + 4, 0, 3); f(ox, 1, ox + 5, 1, 3)   # canotier (blanc)
        if view == 'cheer':
            f(ox - 1, 2, ox - 1, 6, 2); f(ox + 6, 2, ox + 6, 6, 2)      # bras levés
            px(7, 0, 2); px(7, 1, 2); px(7, 2, 2)              # queue dressée
        if view == 'up':
            px(ox + 6, 6, 2); px(7, 5, 2); px(7, 4, 2)         # queue
    else:
        top = 2 if size == 'med' else 3
        px(ox, top, 2); px(ox + 3, top, 2)                     # oreilles
        f(ox, top + 1, ox + 3, top + 3, 2)
        if view != 'up': px(ox + 1, top + 2, 3); px(ox + 2, top + 2, 3)
        if d == 3: f(ox, top, ox + 3, top, 1)
        f(ox, top + 4, ox + 3, 7, 2)
        if d == 1 and view != 'up': f(ox + 1, top + 4, ox + 2, 7, 3)
        if view == 'cheer': f(ox - 1, top, ox - 1, top + 3, 2); f(ox + 4, top, ox + 4, top + 3, 2)
    return t
RATS = [rat(d, 'down') for d in ORDER]
RATS_UP = [rat(d, 'up') for d in ORDER]
RATS_CHEER = [rat(d, 'cheer') for d in ORDER]

crowd_idx = [bg_alloc(t) for t in CROWD]
cheer_idx = [bg_alloc(t) for t in CHEER]     # ola : tuiles « bras levés » propres
crowdb_idx = [bg_alloc(t) for t in CROWDB]   # club et salle
cheerb_idx = [bg_alloc(t) for t in CHEERB]

def nude_fan(kind, cheer=False):
    """Spectateur du club nudiste, debout et en pied (16x24) : silhouette
    couleur peau (2) sans aucun détail anatomique ; cheveux, chapeau de soleil
    ou serviette en couleur 3 ; herbe (1). Bras levés quand il applaudit."""
    t = [[1]*16 for _ in range(24)]
    def f(x0, y0, x1, y1, v):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                if 0 <= x < 16 and 0 <= y < 24:
                    t[y][x] = v
    f(6, 1, 9, 5, 2)                      # tête
    f(5, 2, 10, 4, 2)
    if kind == 0:                         # cheveux courts
        f(6, 0, 9, 1, 3); f(5, 1, 5, 2, 3); f(10, 1, 10, 2, 3)
    elif kind == 1:                       # cheveux longs
        f(5, 0, 10, 1, 3); f(4, 1, 4, 6, 3); f(11, 1, 11, 6, 3)
    else:                                 # chapeau de soleil
        f(3, 1, 12, 1, 3); f(6, 0, 9, 0, 3)
    # (2.76) visage : deux yeux et une bouche (il n'y en avait pas)
    if kind != 1:
        f(6, 3, 6, 3, 3); f(9, 3, 9, 3, 3)
    else:
        f(6, 3, 6, 3, 3); f(9, 3, 9, 3, 3)
    f(7, 5, 8, 5, 3)
    f(7, 6, 8, 6, 2)                      # cou
    f(5, 7, 10, 15, 2)                    # buste
    f(4, 8, 11, 9, 2)                     # épaules
    if kind == 0:
        for k in range(6):                # serviette en écharpe
            f(5 + k, 7 + k, 6 + k, 7 + k, 3)
    if cheer:
        f(3, 1, 3, 8, 2); f(12, 1, 12, 8, 2)      # bras levés
        f(2, 0, 3, 1, 2); f(12, 0, 13, 1, 2)       # mains
    else:
        f(3, 9, 3, 15, 2); f(12, 9, 12, 15, 2)     # bras le long du corps
        # (2.76 : plus de serviette à la main, prise pour une manette)
    f(5, 16, 6, 22, 2); f(9, 16, 10, 22, 2)        # jambes
    f(4, 23, 6, 23, 2); f(9, 23, 11, 23, 2)        # pieds nus
    return t

def split6(t):
    return [[r[tx*8:tx*8+8] for r in t[ty*8:ty*8+8]] for ty in range(3) for tx in range(2)]

def girly_tile(kind, sparkle=False):
    """Décor du court Margaux : coeur (2), fleur (3, coeur 2), étoile (3) ;
    version « scintillante » pour l'animation après les beaux points."""
    t = [[1]*8 for _ in range(8)]
    if kind == 0:
        rows = ["........", ".##.##..", "#######.", "#######.", ".#####..", "..###...", "...#....", "........"]
        if sparkle:
            rows = [".##.##..", "#######.", "########", "########", ".######.", "..####..", "...##...", "........"]
        for y, r in enumerate(rows):
            for x, ch in enumerate(r):
                if ch == '#': t[y][x] = 2
    elif kind == 1:
        pts = [(3, 1), (1, 3), (5, 3), (3, 5)] if not sparkle else [(1, 1), (5, 1), (1, 5), (5, 5)]
        for (x, y) in pts:
            for dy in (0, 1):
                for dx in (0, 1):
                    t[y + dy][x + dx] = 3
        t[3][3] = t[3][4] = t[4][3] = t[4][4] = 2
    else:
        if sparkle:
            for k in range(8):
                t[k][3] = 3; t[3][k] = 3
            t[1][1] = t[5][5] = t[1][5] = t[5][1] = 3
        else:
            for (x, y) in ((3, 1), (2, 2), (3, 2), (4, 2), (1, 3), (2, 3), (3, 3), (4, 3), (5, 3), (2, 4), (3, 4), (4, 4), (2, 5), (4, 5)):
                t[y][x] = 3
    return t

GIRLY = [girly_tile(k) for k in range(3)]
GIRLY_SPARKLE = [girly_tile(k, True) for k in range(3)]
crowd_idx4 = [bg_alloc(t) for t in GIRLY]

NUDE_FANS = [split6(nude_fan(k)) for k in range(3)]
NUDE_FANS_CHEER = [split6(nude_fan(k, True)) for k in range(3)]
NUDE_CROWD = [tile for fan in NUDE_FANS for tile in fan]          # 18 tuiles
NUDE_CHEER = [tile for fan in NUDE_FANS_CHEER for tile in fan]
crowd_idx3 = [bg_alloc(t) for t in NUDE_CROWD]

def court_attr(bx, by, env=0):
    if by < 2:
        return 1                      # bandeau score
    if bx == chair_x() // 16 and CHAIR_Y // 16 <= by < CHAIR_Y // 16 + 2:
        return 3                      # chaise d'arbitre
    # spectateurs du club et de la salle : palette 3 (noir, jaune, blanc),
    # bien visibles sur la verdure et les murs
    if env == 1 and bx in (0, 1, 14, 15) and by * 2 in CLUB_ROWS:
        return 3
    if env == 2 and bx in (0, 15):
        return 3
    if env == 5 and bx in (0, 1, 14, 15) and by * 2 in CASTLE_ROWS:
        return 3
    if env == 7 and bx in (0, 15) and by * 2 in RATO_ROWS:
        return 3                      # (3.87) rats du Ratodrome
    if bx < 2 or bx >= 14:
        return 2                      # tribunes
    return 0

court_nts = [bitmap_to_nametable(draw_court(e), lambda bx, by, e=e: court_attr(bx, by, e)) for e in range(6)]
# panneau du club nudiste, ligne 3 du bandeau (police ASCII = n° de tuile)
# court Margaux : petit panneau (32 x 16) dans le bandeau du haut, juste à
# droite du score de gauche (colonnes 5 à 8, rangées 2 et 3). Palette des
# abords du court (2) : 1 rose clair, 2 magenta, 3 blanc ; 0 = fond du bandeau.
# Volume : liseré clair sur le dessus, face magenta, rebord clair, deux pieds.
# Lettres « MARGAUX » en petite police 3 x 5.
MINI = {
 'M': ["101", "111", "111", "101", "101"], 'A': ["010", "101", "111", "101", "101"],
 'R': ["110", "101", "110", "101", "101"], 'G': ["011", "100", "101", "101", "011"],
 'U': ["101", "101", "101", "101", "111"], 'X': ["101", "101", "010", "101", "101"],
}
SIGN_X, SIGN_Y = 7, 2          # en tuiles (3.94e : colonnes 7 à 10 ; avant 5 à 8, le score descendu d'une rangée occupe les colonnes 1 à 6)
def margaux_sign():
    c = [[0] * 32 for _ in range(16)]
    def put(x, y, v):
        if 0 <= x < 32 and 0 <= y < 16:
            c[y][x] = v
    for x in range(2, 30): put(x, 1, 1)                      # dessus (liseré clair)
    for y in range(2, 11):
        for x in range(1, 31): put(x, y, 2)                  # face magenta
    for x in range(1, 31): put(x, 11, 1)                     # rebord
    for x, ch in enumerate("MARGAUX"):
        for y, row in enumerate(MINI[ch]):
            for k, v in enumerate(row):
                if v == '1': put(3 + x * 4 + k, 4 + y, 3)    # lettres blanches
    for y in range(12, 15):                                  # pieds
        put(5, y, 1); put(6, y, 1); put(25, y, 1); put(26, y, 1)
    return [[c[ty * 8 + y][tx * 8:tx * 8 + 8] for y in range(8)] for ty in range(2) for tx in range(4)]
SIGN_TILES = margaux_sign()
def set_attr(nt, col, row, pal):
    i = 960 + (row // 4) * 8 + (col // 4)
    q = ((row // 2) & 1) * 2 + ((col // 2) & 1)
    nt[i] = (nt[i] & ~(3 << (q * 2))) | (pal << (q * 2))
# indices : les 8 premières tuiles du public du club nudiste (inutilisées sur
# le court Margaux) ; load_court y copie le panneau, et les rétablit ailleurs
SIGN_IDX = [i for i in dict.fromkeys(crowd_idx3) if i not in set(court_nts[4][:960])][:8]
assert len(SIGN_IDX) == 8
_nt4 = bytearray(court_nts[4])
for k in range(8):
    _nt4[(SIGN_Y + k // 4) * 32 + SIGN_X + k % 4] = SIGN_IDX[k]
for col in (6, 8, 10):                    # blocs 16 x 16 : palette des abords
    set_attr(_nt4, col, SIGN_Y, 2)
court_nts[4] = bytes(_nt4)

# club nudiste : même petit panneau à côté du score, « BRONZES » (club « Les
# Bronzés »), jaune soleil. Palette 3 du décor : 1 noir, 2 jaune, 3 blanc ;
# les ombres du score voisin y restent noires. Tuiles : celles du public du
# stade (6) et du court Margaux (2), inutilisées au club nudiste.
MINI.update({
 'B': ["110", "101", "110", "101", "110"], 'O': ["010", "101", "101", "101", "010"],
 'N': ["110", "101", "101", "101", "101"], 'Z': ["111", "001", "010", "100", "111"],
 'E': ["111", "100", "110", "100", "111"], 'S': ["011", "100", "010", "001", "110"],
})
def nude_sign():
    c = [[0] * 32 for _ in range(16)]
    def put(x, y, v):
        if 0 <= x < 32 and 0 <= y < 16:
            c[y][x] = v
    for x in range(2, 30): put(x, 1, 3)                      # dessus (liseré blanc)
    for y in range(2, 11):
        for x in range(1, 31): put(x, y, 2)                  # face jaune soleil
    for x in range(1, 31): put(x, 11, 1)                     # rebord sombre
    for x, ch in enumerate("BRONZES"):
        for y, row in enumerate(MINI[ch]):
            for k, v in enumerate(row):
                if v == '1': put(3 + x * 4 + k, 4 + y, 1)    # lettres noires
    for y in range(12, 15):                                  # pieds
        put(5, y, 1); put(6, y, 1); put(25, y, 1); put(26, y, 1)
    return [[c[ty * 8 + y][tx * 8:tx * 8 + 8] for y in range(8)] for ty in range(2) for tx in range(4)]
SIGN2_TILES = nude_sign()
def pick_free(env, pool, n=8):
    """n tuiles distinctes du réservoir, absentes du décor du court env."""
    used = set(court_nts[env][:960])
    out = [i for i in dict.fromkeys(pool) if i not in used]
    assert len(out) >= n, "pas assez de tuiles libres pour le panneau"
    return out[:n]
# réservoir : tuiles de décor des autres courts (public, arbres, murs...),
# hors police, hors décor du club nudiste et hors panneau Margaux
_pool = [i for e in (0, 1, 2) for i in court_nts[e][:960] if i >= 0x60 and i not in SIGN_IDX] + list(crowd_idx) + list(crowd_idx4)
SIGN2_IDX = pick_free(3, _pool)
_nt3 = bytearray(court_nts[3])
for k in range(8):
    _nt3[(SIGN_Y + k // 4) * 32 + SIGN_X + k % 4] = SIGN2_IDX[k]
for col in (6, 8, 10):
    set_attr(_nt3, col, SIGN_Y, 3)
court_nts[3] = bytes(_nt3)

# filet secoué : tuiles de mailles « au repos » et « secouées » (rangées 15
# et 16, colonne 12, sans ligne du court) ; l'animation remplace leur dessin
# en CHR-RAM pendant quelques trames quand la balle touche le filet
def net_tiles(shake):
    bm = [[1] * 256 for _ in range(240)]
    def rect(x0, y0, x1, y1, cc):
        for y in range(max(0, y0), min(240, y1 + 1)):
            for x in range(max(0, x0), min(256, x1 + 1)):
                bm[y][x] = cc
    draw_net(bm, rect, shake)
    return [[bm[r * 8 + y][96:104] for y in range(8)] for r in (15, 16)]
NET_IDX = [court_nts[0][15 * 32 + 12], court_nts[0][16 * 32 + 12]]
assert tkey(bg_tiles[NET_IDX[0]]) == tkey(net_tiles(False)[0]) and tkey(bg_tiles[NET_IDX[1]]) == tkey(net_tiles(False)[1])
court_nt = court_nts[0]
# (3.47) vue à plat, chaise à droite : tuiles et attributs qui changent.
# Plus de place libre dans la table du décor : les dessins nouveaux (chaise
# en miroir) prennent les places des tuiles de la chaise de gauche, qui ne
# sont plus affichées (load_court les charge, bg_dirty les rétablit)
_slots = sorted({court_nts[0][ty * 32 + tx] for ty in range(14, 18) for tx in (4, 5)} - {0})
for e in range(6):
    _u = [court_nts[e][ty * 32 + tx] for ty in range(30) for tx in range(32) if not (14 <= ty < 18 and tx in (4, 5))]
    assert not set(_slots) & set(_u), ('tuile de la chaise utilisée ailleurs', e)
# (et les tuiles 4 à 1, pleines ou ancienne flèche des menus, jamais affichées
# pendant le match : la vue en perspective les prend déjà)
_slots += [t for t in (4, 3, 2, 1) if all(t not in court_nts[e][:960] for e in range(6))]
ump_flat, ump_fchr = [], {}
for e in range(6):
    _st = random.getstate()
    _b0 = draw_court(e)
    CS = 1
    _b1 = draw_court(e)
    _at = bytearray(court_nts[e])
    for bx, by in [(bx, by) for bx in (CHAIR_X // 16, (256 - CHAIR_X - 16) // 16) for by in (CHAIR_Y // 16, CHAIR_Y // 16 + 1)]:
        set_attr(_at, bx * 2, by * 2, court_attr(bx, by, e))
    CS = 0
    random.setstate(_st)
    _out = []
    for ty in range(14, 18):
        for tx in range(4, 28):
            t1 = [list(_b1[ty * 8 + y][tx * 8:tx * 8 + 8]) for y in range(8)]
            if tkey(t1) == tkey([list(_b0[ty * 8 + y][tx * 8:tx * 8 + 8]) for y in range(8)]): continue
            k = tkey(t1)
            if k in bg_index and bg_index[k] not in _slots: v = bg_index[k]
            else:
                if k not in ump_fchr:
                    assert len(ump_fchr) < len(_slots), 'chaise à droite : pas assez de places'
                    ump_fchr[k] = (_slots[len(ump_fchr)], t1)
                v = ump_fchr[k][0]
            _out.append((ty * 32 + tx, v))
    for i in range(960, 1024):
        if _at[i] != court_nts[e][i]: _out.append((i, _at[i]))
    ump_flat.append(_out)
# (3.87) Ratodrome, vue à plat. Plus de place dans la table du décor : ses
# dessins nouveaux prennent, pendant le match, la place de tuiles de décor
# des autres lieux (ni police, ni public, ni panneaux, ni filet, ni chaise),
# chargées par load_court (rato_slot, rato_chr) et rétablies hors du match
# (bg_dirty). Le parc (6) reprend le court du club.
court_nts.append(court_nts[1])
_bm7 = draw_court(7)
_prot = set(range(0x60)) | set(crowd_idx) | set(cheer_idx) | set(crowdb_idx) | set(cheerb_idx) | set(crowd_idx3) | \
        set(crowd_idx4) | set(SIGN_IDX) | set(SIGN2_IDX) | set(NET_IDX) | set(_slots) | {0xFD, 0xFE, 0xFF}
_cuse = {court_nts[e][ty * 32 + tx] for e in range(6) for ty in range(30) for tx in range(32) if ty < 4 or 4 <= tx < 28}
_t7 = {(ty, tx): [list(_bm7[ty * 8 + y][tx * 8:tx * 8 + 8]) for y in range(8)] for ty in range(30) for tx in range(32)}
_k7 = {bg_index[tkey(t)] for t in _t7.values() if tkey(t) in bg_index}
_cand7 = [i for i in range(0x60, 0xFD) if i not in _prot and i not in _cuse and i not in _k7]
RATO_NEW = {}
_nt7 = bytearray(1024)
for (ty, tx), t in _t7.items():
    k = tkey(t)
    if k in bg_index: v = bg_index[k]
    else:
        if k not in RATO_NEW:
            assert _cand7, 'Ratodrome : plus de place pour les tuiles du décor'
            RATO_NEW[k] = (_cand7.pop(0), t)
        v = RATO_NEW[k][0]
    _nt7[ty * 32 + tx] = v
for ay in range(8):
    for ax in range(8):
        _nt7[960 + ay * 8 + ax] = sum((court_attr(ax * 2 + dx, ay * 2 + dy, 7) & 3) << (q * 2) for q, (dx, dy) in enumerate(((0, 0), (1, 0), (0, 1), (1, 1))))
court_nts.append(bytes(_nt7))
print('Ratodrome à plat : %d dessins nouveaux, %d places restantes' % (len(RATO_NEW), len(_cand7)))
# chaise à droite au Ratodrome
_st = random.getstate()
CS = 1
_b1 = draw_court(7)
CS = 0
random.setstate(_st)
_at = bytearray(court_nts[7])
for bx, by in [(bx, by) for bx in (CHAIR_X // 16, (256 - CHAIR_X - 16) // 16) for by in (CHAIR_Y // 16, CHAIR_Y // 16 + 1)]:
    set_attr(_at, bx * 2, by * 2, court_attr(bx, by, 7))
_out = []
for ty in range(14, 18):
    for tx in range(4, 28):
        t1 = [list(_b1[ty * 8 + y][tx * 8:tx * 8 + 8]) for y in range(8)]
        if tkey(t1) == tkey(_t7[(ty, tx)]): continue
        k = tkey(t1)
        if k in bg_index and bg_index[k] not in _slots: v = bg_index[k]
        elif k in RATO_NEW: v = RATO_NEW[k][0]
        else:
            if k not in ump_fchr:
                assert len(ump_fchr) < len(_slots), 'chaise à droite : pas assez de places'
                ump_fchr[k] = (_slots[len(ump_fchr)], t1)
            v = ump_fchr[k][0]
        _out.append((ty * 32 + tx, v))
for i in range(960, 1024):
    if _at[i] != court_nts[7][i]: _out.append((i, _at[i]))
ump_flat.append(ump_flat[1])
ump_flat.append(_out)
print('vue à plat, chaise à droite : %s changements, %d dessins sur %d places' % ([len(o) for o in ump_flat], len(ump_fchr), len(_slots)))

# ---------------------------- Titre --------------------------------------
LOGO = "ROYAL MARTINOT"   # ligne 1 : ROYAL, ligne 2 : MARTINOT
def big_letter_tiles(ch):
    """Lettre géante 16x16 (police x2) avec contour."""
    g = FONT[ch]
    px = [[0]*16 for _ in range(16)]
    for y, row in enumerate(g):
        for x, c in enumerate(row):
            if c == '1':
                for dy in range(2):
                    for dx in range(2):
                        px[1+y*2+dy][3+x*2+dx] = 3
    out = [[v for v in r] for r in px]
    for y in range(16):
        for x in range(16):
            if px[y][x] == 0:
                for dy in (-1,0,1):
                    for dx in (-1,0,1):
                        yy, xx = y+dy, x+dx
                        if 0 <= yy < 16 and 0 <= xx < 16 and px[yy][xx] == 3:
                            out[y][x] = 1
    # dégradé : moitié basse en couleur 2
    for y in range(9, 16):
        for x in range(16):
            if out[y][x] == 3:
                out[y][x] = 2
    tiles = []
    for ty in range(2):
        for tx in range(2):
            tiles.append([out[ty*8+y][tx*8:tx*8+8] for y in range(8)])
    return tiles

logo_tiles = {}
for ch in sorted(set(LOGO.replace(' ', ''))):   # ordre fixe (compilation reproductible)
    logo_tiles[ch] = [bg_alloc(t) for t in big_letter_tiles(ch)]

# Balle géante décorative 4x4 tuiles pour l'écran titre
def big_ball():
    px = [[0]*32 for _ in range(32)]
    for y in range(32):
        for x in range(32):
            d = (x-15.5)**2 + (y-15.5)**2
            if d < 15.5**2:
                px[y][x] = 2
                if d > 13.5**2:
                    px[y][x] = 1
    # (3.71) plus de coutures blanches (elles faisaient deux parenthèses)
    # (3.71) tête de rat en filigrane sur toute la balle (raccord avec
    # l'histoire des rats) : silhouette orangée (couleur 1) à peine plus
    # foncée que le jaune, yeux et intérieur des oreilles en jaune. Remplace le reflet
    def e(u, v, cu, cv, ru, rv):
        return ((u - cu) / ru) ** 2 + ((v - cv) / rv) ** 2 < 1
    for y in range(32):
        for x in range(32):
            if px[y][x] != 2:
                continue
            u, v = abs(x - 15.5), y - 15.5
            if e(u, v, 7.5, -7.5, 4.6, 4.6):
                px[y][x] = 2 if e(u, v, 7.5, -7.2, 2.2, 2.2) else 1
            elif e(u, v, 0, -1.5, 9.5, 7.2) or e(u, v, 0, 4, 4.6, 8.6):
                px[y][x] = 2 if (e(u, v, 3.6, -1.6, 1.4, 1.8) or e(u, v, 0, 11.4, 1.3, 1.0)) else 1
    tiles = []
    for ty in range(4):
        for tx in range(4):
            tiles.append(bg_alloc([px[ty*8+y][tx*8:tx*8+8] for y in range(8)]))
    return tiles
ball_tiles = big_ball()

# ---------------------------- Sprites (table 1) --------------------------
spr_tiles = [None]*256
spr_tiles[0] = blank()
def spr_tile(i, t):
    spr_tiles[i] = t

# balle (couleur 1) et ombre (couleur 2)
ball = blank()
for (x, y) in ((2,1),(3,1),(1,2),(2,2),(3,2),(4,2),(1,3),(2,3),(3,3),(4,3),(2,4),(3,4)):
    ball[y][x] = 1
ball[2][2] = 3
spr_tile(1, ball)
shadow = blank()
for (x, y) in ((1,3),(2,3),(3,3),(4,3),(2,4),(3,4),(1,4),(4,4)):
    shadow[y][x] = 2
spr_tile(2, shadow)
# petite balle (loin / très haute) inutilisée pour l'instant : réserve
# curseur de visée / indicateur de serveur
star = blank()
for (x, y) in ((3,0),(3,1),(2,2),(3,2),(4,2),(0,3),(1,3),(2,3),(3,3),(4,3),(5,3),(6,3),(2,4),(3,4),(4,4),(1,5),(2,5),(4,5),(5,5),(1,6),(5,6)):
    star[y][x] = 3
spr_tile(3, star)
# gouttes de pluie (réservé pour la météo)
rain = blank()
for y in range(1, 6):
    rain[y][4 - y//3] = 2              # couleur 2 de la palette des effets : bleu
spr_tile(4, rain)
# ombre d'un joueur (couleur 2, noir) : ellipse 8 x 3, lignes 0 à 2
pshadow = blank()
for (y, x0, x1) in ((0, 2, 5), (1, 0, 7), (2, 2, 5)):
    for x in range(x0, x1 + 1):
        pshadow[y][x] = 2
spr_tile(5, pshadow)
# poussière au rebond (terre, plage) : petit nuage puis nuage plus large (couleur 1)
dust1 = blank()
for (x, y) in ((3, 5), (4, 5), (2, 6), (5, 6), (3, 4)):
    dust1[y][x] = 1
spr_tile(6, dust1)
dust2 = blank()
for (x, y) in ((1, 4), (2, 3), (5, 3), (6, 4), (0, 6), (7, 6), (3, 2), (4, 6)):
    dust2[y][x] = 1
spr_tile(7, dust2)
# éclaboussures sous la pluie (couleur 1 de la palette des effets)
spl1 = blank()
for (x, y) in ((3, 4), (4, 4), (2, 5), (5, 5), (3, 6), (4, 6)):
    spl1[y][x] = 2
spr_tile(8, spl1)
spl2 = blank()
for (x, y) in ((1, 2), (6, 2), (0, 4), (7, 4), (2, 6), (5, 6), (3, 3), (4, 3)):
    spl2[y][x] = 2
spr_tile(9, spl2)
# repère d'atterrissage (mode lent) : petite croix (couleur 3)
cross = blank()
for k in range(1, 6):
    cross[k][k + 1] = 1
    cross[k][7 - k] = 1
spr_tile(10, cross)
# Arbitre de chaise, de profil, tourné vers le court (sprites, palette 2 :
# 1 peau, 2 noir, 3 blanc). 11 tête, 12 buste au repos, 13 buste bras tendu
# (épaule) ; 3 tuiles chargées à la place de la coupe pendant un match : main
# du bras tendu, bras levé (au-dessus de l'épaule), buste bras levé.
def tile_from(rows):
    t = blank()
    for y, r in enumerate(rows):
        for x, c in enumerate(r):
            t[y][x] = int(c)
    return t
# petit arbitre (environ 60 % de l'ancien) : tête et épaules, puis buste et
# cuisses ; la tête regarde vers le bas (11) ou vers le haut (12) du court
ump_head_dn = tile_from(["00222000", "02222100", "02211100", "02211110", "00212110", "00011000", "00333300", "03333330"])
ump_head_up = tile_from(["00222000", "02222100", "02212110", "02211100", "00211100", "00011000", "00333300", "03333330"])
ump_body    = tile_from(["03333330", "03313330", "03313330", "03311110", "02222222", "00000022", "00000022", "00000022"])
ump_body_out = tile_from(["03333330", "03333111", "03333111", "03333330", "02222222", "00000022", "00000022", "00000022"])
ump_hand    = tile_from(["00000000", "11100000", "11100000", "00000000", "00000000", "00000000", "00000000", "00000000"])
ump_armup   = tile_from(["00000111", "00000111", "00000110", "00000110", "00000110", "00000110", "00001110", "00011110"])   # raccord à l'épaule
spr_tile(11, ump_head_dn)
spr_tile(12, ump_head_up)
spr_tile(13, ump_body)
UMP_EXTRA = [ump_body_out, ump_hand, ump_armup, blank()]   # chargées à la place de la coupe pendant un match
# court Margaux : l'arbitre est une princesse (couronne, cheveux longs, robe
# blanche, baguette magique à étoile). Mêmes couleurs que l'arbitre (palette 2 :
# 1 jaune pâle = peau, couronne, baguette dorée et étoile ; 2 noir =
# cheveux ; 3 = robe, rose au court Margaux : pal_set_court y remplace le
# blanc de la palette 2 par du rose). 4e tuile : la baguette tenue au repos.
prin_head_dn = tile_from(["01010100", "01111100", "22222100", "22211110", "22211210", "22211100", "22333300", "23333330"])
prin_head_up = tile_from(["01010100", "01111100", "22222100", "22211210", "22211110", "22211100", "22333300", "23333330"])
prin_body    = tile_from(["03333330", "03333311", "03333311", "33333333", "33333333", "00000033", "00000033", "00000022"])
prin_body_out = tile_from(["03333330", "03333111", "03333111", "33333333", "33333333", "00000033", "00000033", "00000022"])
prin_hand    = tile_from(["00000100", "11111111", "11001110", "00001010", "00000000", "00000000", "00000000", "00000000"])
prin_armup   = tile_from(["00000010", "00000111", "00000010", "00000010", "00000010", "00000110", "00001110", "00011110"])
prin_wand    = tile_from(["00010000", "00111000", "00010000", "00100000", "00100000", "00100000", "01100000", "01100000"])
# (3.87) Ratodrome : l'arbitre est un vieux rat noir à monocle (blanc),
# oreilles et truffe roses (couleur de la peau) ; même buste que l'arbitre
rat_head_dn = tile_from(["00110000", "01120000", "02222200", "02232220", "02222221", "00222200", "00333300", "03333330"])
rat_head_up = tile_from(["00110000", "01122200", "02232220", "02222221", "00222200", "00022000", "00333300", "03333330"])
UMP_SETS = [[ump_head_dn, ump_head_up, ump_body] + UMP_EXTRA,
            [prin_head_dn, prin_head_up, prin_body, prin_body_out, prin_hand, prin_armup, prin_wand],
            [rat_head_dn, rat_head_up, ump_body] + UMP_EXTRA]

# goutte de sueur (fatigue), couleur 2 de la palette des effets (bleu)
sweat = blank()
for (x, y) in ((3, 1), (3, 2), (2, 3), (3, 3), (4, 3), (2, 4), (3, 4), (4, 4), (3, 5)):
    sweat[y][x] = 2
sweat[3][2] = 3
spr_tile(14, sweat)
# éclats de glace quand un joueur dérape (couleur 3 : blanc) ; aussi la
# rayure laissée au départ de la glissade (tuile ICE_TILE, plus loin)
ice = blank()
for (x, y) in ((1, 4), (2, 5), (5, 3), (6, 5), (3, 6), (4, 6), (0, 6), (7, 6), (4, 2)):
    ice[y][x] = 3
# (placée plus loin : ICE_TILE)

# Personnages 16x24 : 0 transparent, 1 peau, 2 tenue, 3 sombre
RACKET_PTS = set()   # (4.00) pixels de la raquette du dessin en cours (épargnés par shoes)
def new_canvas():
    RACKET_PTS.clear()
    return [[0]*16 for _ in range(24)]

def put(c, x, y, v):
    if 0 <= x < 16 and 0 <= y < 24:
        c[y][x] = v

def fill(c, x0, y0, x1, y1, v):
    if ARM_THICK and v == 1 and x0 == x1 and y1 - y0 >= 2:
        return line(c, x0, y0, x1, y1, v)     # (3.75) bras vertical : 2 px
    for y in range(y0, y1+1):
        for x in range(x0, x1+1):
            put(c, x, y, v)

ARM_THICK = False
def line(c, x0, y0, x1, y1, v):
    n = max(abs(x1-x0), abs(y1-y0), 1)
    for i in range(n+1):
        put(c, round(x0 + (x1-x0)*i/n), round(y0 + (y1-y0)*i/n), v)
    if ARM_THICK and v == 1:
        # (3.75) bras de 2 px : un second trait accolé, vers l'intérieur
        # du corps (vers x 7,5), manche courte (tenue) à l'épaule
        d = 1 if (x0 + x1) / 2 < 7.5 else -1
        if abs(x1 - x0) >= abs(y1 - y0): dx, dy = 0, 1
        else: dx, dy = d, 0
        for i in range(n+1):
            x, y = round(x0 + (x1-x0)*i/n) + dx, round(y0 + (y1-y0)*i/n) + dy
            if 0 <= x < 16 and 0 <= y < 24 and c[y][x] == 0: c[y][x] = 1

def racket(c, hx, hy, cx, cy, h=7):
    """Raquette bien visible : manche (couleur 3) de la main (hx, hy) jusqu'au
    tamis, puis tamis ovale 5 x h centré en (cx, cy) : cadre sombre et cordage
    en damier (pixels transparents entre les cordes)."""
    ry = (h - 1) / 2.0
    # manche : de la main vers le bord du tamis le plus proche
    ey = cy + (ry + 0.5 if hy > cy else -(ry + 0.5)) if abs(hy - cy) > ry else cy
    line(c, hx, hy, round(cx + (hx - cx) * 0.3), round(ey), 3)
    _bx0, _by0, _bx1, _by1 = hx, hy, round(cx + (hx - cx) * 0.3), round(ey)
    for _k in range(max(abs(_bx1 - _bx0), abs(_by1 - _by0)) + 1):
        _n = max(abs(_bx1 - _bx0), abs(_by1 - _by0)) or 1
        RACKET_PTS.add((round(_bx0 + (_bx1 - _bx0) * _k / _n), round(_by0 + (_by1 - _by0) * _k / _n)))
    pts = set()
    for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
        for x in range(cx - 3, cx + 4):
            if ((x - cx) / 2.6) ** 2 + ((y - cy) / (ry + 0.6)) ** 2 <= 1.0:
                pts.add((x, y))
    RACKET_PTS.update(pts)
    for (x, y) in pts:
        edge = any((x + dx, y + dy) not in pts for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
        if edge:
            put(c, x, y, 3)
        else:
            put(c, x, y, 3 if (x + y) % 2 == 0 else 0)

def draw_dive(view, female, nude=False):
    """Plongeon : corps allongé à l'horizontale au ras du sol, tête vers la
    balle (à droite ; miroir à gauche), bras et raquette tendus devant la
    tête, l'autre main au sol, jambes tendues derrière."""
    c = new_canvas()
    # raquette tendue vers la balle, tamis vu de biais, en bout de bras
    line(c, 12, 18, 13, 17, 1)                          # bras tendu
    racket(c, 13, 17, 13, 13, 5)                        # manche puis tamis au-dessus de la main
    fill(c, 8, 16, 11, 19, 1)                           # tête
    fill(c, 8, 16, 11, 16, 3); fill(c, 8, 17, 8, 19, 3)  # cheveux
    put(c, 10, 18, 3)                                   # oeil
    if nude:
        fill(c, 2, 18, 8, 21, 1)
        for k in range(5):
            put(c, 3 + k, 18 + (k % 4), 2)
    else:
        fill(c, 3, 18, 8, 21, 2)                        # buste allongé
        fill(c, 1, 19, 3, 21, 3)                        # short
    fill(c, 0, 20, 1, 21, 1)                            # jambes tendues
    put(c, 0, 22, 1 if nude else 3)                     # pied
    line(c, 6, 22, 7, 23, 1)                            # main d'appui au sol
    return c

# (3.75) plongeon en 4 étapes (envol, vol, réception, relevé), tourné vers
# la droite (miroir à gauche). La pose 21 a deux jeux de 6 tuiles à elle,
# en fin de zone partagée après les cases des bustes (libres pendant
# l'échange : jeu R) : A (vue de dos) et B (vue de face), communs au joueur
# et à la joueuse ; pendant un plongeon, dive_tick (extra2.c) charge
# l'étape suivante dans le jeu qui n'est pas affiché et montre l'autre par
# la vue (view_x). Au club nudiste : le plongeon d'origine (draw_dive)
def headR(c, x, y, female):
    """tête 5x5 tournée vers la droite, coin haut-gauche x,y"""
    fill(c, x, y, x + 4, y + 4, 1)
    fill(c, x, y, x + 4, y, 3); fill(c, x, y, x + 1, y + 3, 3)   # cheveux
    fill(c, x + 1, y + 1, x + 4, y + 1, 2) if not female else None   # bandeau
    put(c, x + 2, y + 2, 1); put(c, x + 2, y + 3, 1)             # oreille (dans les cheveux)
    put(c, x + 4, y + 2, 3)                                      # oeil
    if female: put(c, x - 1, y + 1, 3); put(c, x - 1, y + 2, 3); put(c, x - 2, y + 2, 3)

def body_diag(c, x, y, n, dx, dy, w=4):
    """buste en diagonale : n pas depuis (x,y), épaisseur w"""
    for k in range(n):
        for t in range(w):
            put(c, x + k * dx + (t if dy else 0), y + k * dy + (0 if dy else t), 2)

def dive_up(female):
    """1. envol : corps incliné vers la balle, poussée de la jambe d'appui"""
    c = new_canvas()
    line(c, 3, 21, 5, 17, 1); line(c, 4, 21, 6, 17, 1)          # jambe d'appui
    fill(c, 2, 23, 5, 23, 2); fill(c, 2, 22, 4, 22, 3)          # chaussure
    line(c, 4, 16, 1, 15, 1); line(c, 4, 17, 1, 16, 1); fill(c, 0, 14, 0, 16, 3)   # jambe libre en arrière
    fill(c, 4, 14, 7, 16, 3)                                    # short
    for k in range(5):                                          # buste incliné à 45°
        fill(c, 6 + k, 13 - k, 8 + k, 15 - k, 2)
    headR(c, 9, 4, female)
    line(c, 13, 9, 14, 6, 1); line(c, 14, 9, 15, 6, 1)          # bras tendu
    racket(c, 15, 5, 14, 2, 5)
    line(c, 7, 12, 5, 10, 1)                                    # bras libre
    return c

def dive_fly(female):
    """2. vol : corps à l'horizontale, genoux pliés derrière"""
    c = new_canvas()
    fill(c, 2, 15, 3, 15, 1); fill(c, 2, 17, 3, 17, 1)          # jambes tendues à l'horizontale (deux jambes, écart entre elles)
    put(c, 1, 15, 2); put(c, 1, 17, 2)                          # chaussettes
    fill(c, 0, 14, 0, 15, 3); fill(c, 0, 17, 0, 18, 3)          # chaussures
    fill(c, 4, 15, 5, 18, 3)                                    # short
    fill(c, 6, 15, 9, 18, 2)                                    # buste
    headR(c, 10, 14, female)
    line(c, 14, 17, 15, 16, 1)                                  # bras tendu
    racket(c, 15, 15, 13, 10, 5)
    line(c, 7, 19, 8, 21, 1); line(c, 8, 19, 9, 21, 1)          # bras libre vers le sol
    return c

def dive_land(female):
    """3. réception : à plat ventre, glisse, pieds en l'air, raquette en avant"""
    c = new_canvas()
    fill(c, 2, 20, 3, 20, 1); fill(c, 2, 22, 3, 22, 1)          # jambes à plat au sol (deux jambes, écart entre elles)
    put(c, 1, 20, 2); put(c, 1, 22, 2)                          # chaussettes
    fill(c, 0, 19, 0, 20, 3); fill(c, 0, 22, 0, 23, 3)          # chaussures
    fill(c, 4, 19, 5, 22, 3)                                    # short
    fill(c, 6, 19, 9, 22, 2)                                    # buste au sol
    headR(c, 10, 18, female)
    fill(c, 14, 22, 15, 22, 1)                                  # bras tendu au sol
    racket(c, 15, 21, 13, 16, 5)
    fill(c, 6, 23, 8, 23, 1)                                    # main d'appui
    return c

def dive_push(female):
    """4. relevé : appui sur la main, buste redressé, genoux au sol"""
    c = new_canvas()
    fill(c, 0, 21, 4, 22, 1); fill(c, 0, 23, 2, 23, 3)          # tibias au sol
    fill(c, 3, 18, 6, 21, 3)                                    # short
    for k in range(4):                                          # buste qui se redresse
        fill(c, 5 + k, 16 - k * 2, 8 + k, 18 - k * 2, 2)
    headR(c, 9, 5, female)
    line(c, 11, 13, 12, 22, 1); line(c, 12, 13, 13, 22, 1)      # bras d'appui
    racket(c, 13, 21, 14, 17, 5)
    return c


def draw_supine(view, female, nude=False):
    """Allongé sur le dos (victoire) : corps à l'horizontale, tête à
    gauche, visage vers le ciel, bras écartés, sans raquette (lâchée).
    (3.98) joueuses : cheveux de part et d'autre du visage et jupe (aussi la
    victime d'une disqualification) ; 4 tuiles de plus, en fin de jeu F."""
    c = new_canvas()
    fill(c, 1, 15, 4, 18, 1)                            # tête
    fill(c, 0, 15, 0, 18, 3)                            # cheveux (sur le sol)
    if female and not nude:   # (au naturel : dessin commun, place en banque 13)
        fill(c, 0, 14, 0, 19, 3); fill(c, 1, 14, 3, 14, 3); fill(c, 1, 19, 3, 19, 3)   # cheveux de part et d'autre du visage (comme debout, de face)
    put(c, 3, 16, 3); put(c, 3, 17, 3)                  # yeux
    if nude:
        fill(c, 5, 15, 10, 19, 1)
        for k in range(5):
            put(c, 5 + k, 15 + (k % 4), 2)
    else:
        fill(c, 5, 15, 10, 19, 2)                       # buste
        if female:
            fill(c, 11, 15, 11, 19, 2); fill(c, 12, 14, 12, 20, 2)   # jupe évasée (couleur de la tenue)
        else:
            fill(c, 11, 15, 12, 19, 3)                  # short
    fill(c, 13, 15, 15, 16, 1); fill(c, 13, 18, 15, 19, 1)   # jambes
    put(c, 15, 14, 1 if nude else 3); put(c, 15, 20, 1 if nude else 3)   # pieds
    line(c, 6, 14, 4, 10, 1); line(c, 6, 20, 4, 23, 1)  # bras écartés
    return c

def shoes(c):
    """(3.75) chaussures sombres à semelle claire, chaussettes (couleur de
    la tenue) au-dessus de la chaussure"""
    for y in range(23, 19, -1):
        for x in range(16):
            if c[y][x] == 3 and c[y - 1][x] == 3 and (y == 23 or c[y + 1][x] == 0) and (x, y) not in RACKET_PTS:   # (4.00 : pas le cadre de la raquette)
                c[y][x] = 2
    for y in range(18, 23):
        for x in range(16):
            if c[y][x] == 1 and c[y + 1][x] == 3 and (x, y + 1) not in RACKET_PTS:   # (4.00 : peau au-dessus du cadre : pas une chaussette)
                c[y][x] = 2

HIDE_ARM = False
def draw_person(view, legs, arms, female, nude=False):
    if legs == 'dive':
        return draw_dive(view, female, nude)
    if legs == 'supine':
        return draw_supine(view, female, nude)
    c = new_canvas()
    # --- (3.75) tête redessinée : crâne arrondi, oreilles, bandeau couleur
    # tenue ; de dos, chevelure pleine et nuque ; de face, mèche, yeux, bouche
    fill(c, 6, 1, 9, 6, 1); fill(c, 5, 2, 10, 5, 1)
    put(c, 4, 3, 1); put(c, 11, 3, 1)                       # oreilles
    if view == 'back':
        fill(c, 6, 0, 9, 0, 3); fill(c, 5, 1, 10, 5, 3)     # chevelure
        put(c, 4, 2, 3); put(c, 11, 2, 3)
        fill(c, 5, 2, 10, 2, 2); put(c, 7, 3, 2)            # bandeau, noeud
        fill(c, 6, 6, 9, 6, 1); put(c, 6, 6, 3); put(c, 9, 6, 3)   # nuque
        if female:
            fill(c, 7, 5, 8, 7, 3)  # queue de cheval (s'arrête à y 7 : bustes communs aux deux vues)
    else:
        fill(c, 6, 0, 9, 0, 3); fill(c, 5, 1, 10, 1, 3)
        # (3.75 : pas de mèche sur le front : en diagonale des yeux, le lissage
        # du podium agrandi les reliait aux cheveux)
        if not female: fill(c, 5, 1, 10, 1, 2)              # bandeau
        put(c, 6, 3, 3); put(c, 9, 3, 3)                    # yeux
        put(c, 7, 5, 3)                                     # bouche
        if female:
            fill(c, 4, 1, 4, 6, 3); fill(c, 11, 1, 11, 6, 3)
    # cou
    fill(c, 7, 7, 8, 7, 1)
    # torse
    if nude:
        # au naturel : silhouette couleur peau, sans détail anatomique ;
        # seule une serviette en écharpe (couleur de l'équipe) distingue les camps
        fill(c, 4, 8, 11, 10, 1); fill(c, 5, 11, 10, 15, 1)
        for k in range(6):
            put(c, 5 + k, 8 + k, 2); put(c, 6 + k, 8 + k, 2)
    else:
        fill(c, 4, 8, 11, 10, 2); fill(c, 5, 11, 10, 13, 2)   # polo : épaules larges, taille plus fine
    # short / jupe
    if nude:
        pass
    elif female:
        fill(c, 4, 14, 11, 15, 2); fill(c, 3, 15, 12, 15, 2)   # jupe évasée
    else:
        fill(c, 5, 14, 10, 15, 3); put(c, 7, 15, 0); put(c, 8, 15, 0)   # short, écart entre les jambes
    # jambes
    if legs == 'stand':
        fill(c, 5, 16, 6, 21, 1); fill(c, 9, 16, 10, 21, 1)
        fill(c, 4, 22, 6, 23, 3); fill(c, 9, 22, 11, 23, 3)
    elif legs == 'runA':
        fill(c, 4, 16, 5, 20, 1); fill(c, 10, 16, 11, 19, 1)
        fill(c, 3, 21, 5, 22, 3); fill(c, 10, 20, 12, 21, 3)
    elif legs == 'runB':
        fill(c, 5, 16, 6, 19, 1); fill(c, 9, 16, 10, 21, 1)
        fill(c, 4, 20, 6, 21, 3); fill(c, 9, 22, 11, 23, 3)
    elif legs == 'runC':
        # course, temps de passage : jambe gauche d'appui, genou droit levé
        fill(c, 5, 16, 6, 21, 1); fill(c, 4, 22, 6, 23, 3)
        fill(c, 9, 16, 10, 18, 1); fill(c, 10, 19, 11, 20, 1); fill(c, 10, 21, 12, 21, 3)
    elif legs == 'runD':
        fill(c, 9, 16, 10, 21, 1); fill(c, 9, 22, 11, 23, 3)
        fill(c, 5, 16, 6, 18, 1); fill(c, 4, 19, 5, 20, 1); fill(c, 3, 21, 5, 21, 3)
    elif legs == 'bent':
        # genoux fléchis (fatigue, mains sur les genoux)
        line(c, 5, 16, 4, 19, 1); line(c, 4, 19, 5, 21, 1); put(c, 6, 16, 1)
        line(c, 10, 16, 11, 19, 1); line(c, 11, 19, 10, 21, 1); put(c, 9, 16, 1)
        fill(c, 3, 22, 5, 23, 3); fill(c, 10, 22, 12, 23, 3)
    elif legs == 'lunge':
        # fente : jambe droite tendue loin sur le côté, jambe gauche fléchie
        fill(c, 5, 16, 6, 20, 1); fill(c, 4, 21, 5, 21, 1)
        line(c, 9, 16, 13, 21, 1); line(c, 10, 16, 14, 21, 1)
        fill(c, 3, 22, 5, 23, 3); fill(c, 13, 22, 15, 23, 3)
    elif legs == 'sit':
        # assis sur une chaise (changement de côté) : cuisses vers l'avant,
        # pieds posés (sol à y 19 : sprite abaissé de 4 px)
        fill(c, 5, 16, 6, 18, 1); fill(c, 9, 16, 10, 18, 1)
        fill(c, 4, 19, 6, 19, 3); fill(c, 9, 19, 11, 19, 3)
    elif legs == 'kneel':
        # genou gauche au sol, tibia couché vers l'arrière ; pied droit posé,
        # genou droit levé (sol à y 19 : sprite abaissé de 4 px)
        fill(c, 5, 16, 6, 19, 1); line(c, 4, 19, 2, 19, 1); put(c, 1, 19, 3)
        line(c, 9, 16, 12, 17, 1); line(c, 10, 16, 13, 17, 1); fill(c, 12, 18, 13, 19, 1)
        fill(c, 12, 19, 14, 19, 3)
    elif legs == 'slide':
        # (3.22) glissade (terre battue, glace) : jambe gauche tendue loin
        # devant, dans le sens de la glissade (vers la gauche ; miroir vers la
        # droite), jambe droite fléchie sous la raquette
        line(c, 10, 16, 12, 19, 1); line(c, 9, 16, 11, 19, 1)
        line(c, 12, 19, 11, 21, 1); line(c, 11, 19, 10, 21, 1)
        fill(c, 10, 22, 12, 23, 3)
        line(c, 6, 16, 1, 21, 1); line(c, 5, 16, 0, 21, 1); line(c, 6, 17, 2, 21, 1)
        fill(c, 0, 22, 1, 23, 3); put(c, 2, 22, 3)
    elif legs == 'slideR':
        # (3.25) glissade vers la droite (sans miroir : la raquette reste dans
        # la main droite) : jambe droite tendue loin à droite, jambe gauche
        # fléchie
        line(c, 9, 16, 14, 21, 1); line(c, 10, 16, 15, 21, 1); line(c, 9, 17, 13, 21, 1)
        fill(c, 14, 22, 15, 23, 3); put(c, 13, 22, 3)
        line(c, 5, 16, 3, 19, 1); line(c, 6, 16, 4, 19, 1)
        line(c, 3, 19, 4, 21, 1); line(c, 4, 19, 5, 21, 1)
        fill(c, 3, 22, 5, 23, 3)
    elif legs == 'lungeL':
        # (3.29) fente vers la gauche (balle lointaine côté revers, sans
        # miroir) : jambe gauche tendue loin à gauche, jambe droite fléchie
        fill(c, 9, 16, 10, 20, 1); fill(c, 10, 21, 11, 21, 1)
        line(c, 6, 16, 2, 21, 1); line(c, 5, 16, 1, 21, 1)
        fill(c, 10, 22, 12, 23, 3); fill(c, 0, 22, 2, 23, 3)
    elif legs == 'wide':
        line(c, 5, 16, 3, 21, 1); line(c, 6, 16, 4, 21, 1)
        line(c, 9, 16, 11, 21, 1); line(c, 10, 16, 12, 21, 1)
        fill(c, 2, 22, 4, 23, 3); fill(c, 11, 22, 13, 23, 3)
    if nude:
        # pieds nus
        for y in range(20, 24):
            for x in range(16):
                if c[y][x] == 3:
                    c[y][x] = 1
    # bras + raquette (main droite côté écran droit) ; (3.75) bras de 2 px
    global ARM_THICK
    ARM_THICK = not (legs in ('sit',))
    if arms in ('ready', 'slide'):
        if arms == 'slide':
            # (3.22) glissade : bras gauche écarté pour l'équilibre, vers
            # l'avant de la glissade (côté de la jambe tendue)
            line(c, 4, 9, 2, 11, 1); line(c, 2, 11, 0, 12, 1)
        else:
            fill(c, 3, 9, 3, 12, 1); put(c, 4, 13, 1)
        fill(c, 12, 9, 12, 12, 1); put(c, 12, 13, 1)
        racket(c, 12, 14, 13, 19)            # raquette tenue basse, devant soi
    elif arms == 'swing':
        fill(c, 3, 9, 3, 12, 1)
        line(c, 11, 9, 13, 9, 1)
        racket(c, 13, 8, 13, 3)              # bras tendu, tamis levé
    elif arms == 'follow':
        fill(c, 2, 8, 4, 8, 1); line(c, 11, 9, 12, 7, 1)
        racket(c, 12, 6, 13, 2, 5)           # accompagnement au-dessus de l'épaule
    elif arms == 'down':
        # déception : bras ballants, raquette vers le sol, tête baissée
        fill(c, 4, 9, 4, 14, 1); fill(c, 11, 9, 11, 14, 1)
        racket(c, 11, 15, 12, 20)
        if view == 'front':
            put(c, 7, 3, 1); put(c, 9, 3, 1); put(c, 7, 4, 3); put(c, 9, 4, 3)
    elif arms == 'serve':
        line(c, 4, 8, 3, 3, 1)          # bras de lancer levé
        line(c, 11, 8, 12, 6, 1)
        racket(c, 12, 5, 12, 2, 5)      # raquette armée au-dessus de la tête
    elif arms == 'serve_hit':
        # impact du service : bras tendu tout en haut, raquette inclinée vers
        # l'avant ; le bras de lancer redescend devant la poitrine
        line(c, 4, 8, 6, 11, 1); put(c, 7, 11, 1)
        line(c, 11, 7, 12, 3, 1)
        racket(c, 12, 3, 13, 2, 5)          # (3.73 : centré en x 13, tamis entier ; en 14, sa colonne de droite sortait du cadre)
    elif arms == 'backhand':
        # revers à deux mains (dessin vu en miroir : le sprite est retourné
        # quand la balle est à gauche) : les deux bras partent du même côté,
        # mains jointes sur le manche, raquette armée derrière l'épaule
        line(c, 5, 9, 10, 11, 1)
        line(c, 11, 9, 11, 11, 1)
        racket(c, 11, 11, 13, 5)
    # --- revers (dessins vus en miroir comme 'backhand' : le sprite est
    # retourné quand la balle est à gauche ; ici la balle est à droite et le
    # joueur frappe avec ses deux mains jointes du côté droit du dessin)
    elif arms == 'bprep':
        # préparation du revers : épaules tournées, les deux mains ramènent
        # la raquette basse de l'autre côté (gauche du dessin)
        line(c, 11, 9, 6, 12, 1)
        line(c, 4, 9, 5, 12, 1)
        racket(c, 5, 12, 2, 13, 5)
    elif arms == 'bimpact':
        # impact du revers à deux mains : bras tendus vers la balle, mains
        # jointes sur le manche devant la hanche, tamis au contact
        line(c, 4, 9, 11, 12, 1)
        line(c, 11, 9, 12, 12, 1)
        racket(c, 12, 12, 13, 13, 5)   # (4.00 : en 14, le bout du tamis sortait du cadre)
    elif arms == 'bfollow':
        # fin du revers à deux mains : raquette au-dessus de l'épaule opposée,
        # les deux mains ensemble
        line(c, 11, 9, 5, 8, 1)
        line(c, 4, 9, 4, 8, 1)
        racket(c, 4, 7, 3, 2, 5)
    elif arms == 'bslice':
        # revers coupé à une main, armé : raquette haute au-dessus de l'épaule
        # opposée (même tête et même raquette que la fin du revers : rangée
        # du haut partagée), bras libre tendu en arrière pour l'équilibre
        line(c, 11, 9, 5, 8, 1)
        line(c, 4, 9, 2, 12, 1)
        racket(c, 4, 7, 3, 2, 5)
    # --- (3.29) côté revers sans miroir : la raquette reste dans la main
    # droite (le bras droit passe devant le corps vers la gauche)
    elif arms == 'bimp1':
        # revers à une main (coupé, amortie, volée de revers) : bras droit
        # croisé, tamis au contact à gauche de la hanche ; bras gauche replié
        line(c, 11, 9, 4, 12, 1)
        line(c, 4, 9, 5, 11, 1)
        racket(c, 4, 12, 2, 13, 5)
    elif arms == 'breach':
        # balle lointaine côté revers : bras droit tendu en travers du corps,
        # tamis vers le bas à gauche ; bras gauche replié
        line(c, 11, 9, 2, 11, 1)
        line(c, 4, 9, 5, 12, 1)
        racket(c, 1, 12, 2, 17)
    elif arms == 'prep':
        # préparation : épaules tournées, bras gauche devant, raquette armée
        # en arrière et basse, côté coup droit
        line(c, 4, 9, 7, 12, 1)
        line(c, 11, 9, 13, 12, 1)
        racket(c, 13, 13, 13, 18, 5)   # (4.00 : idem)
    elif arms == 'impact':
        # impact : bras tendu, tamis au contact à hauteur de hanche
        line(c, 4, 9, 2, 12, 1)
        line(c, 11, 9, 13, 11, 1)
        racket(c, 13, 11, 13, 13, 5)   # (4.00 : idem)
    elif arms == 'volley':
        # volée : raquette devant le corps, tamis haut, petit geste sec
        line(c, 4, 9, 6, 11, 1)
        line(c, 11, 9, 12, 12, 1)
        racket(c, 12, 12, 13, 10, 5)
    elif arms == 'smash':
        # smash armé : bras gauche pointé vers la balle, raquette dans le dos
        line(c, 4, 8, 3, 2, 1)
        line(c, 11, 8, 13, 6, 1)
        racket(c, 13, 6, 13, 11, 5)
    elif arms == 'tween':
        # (4.00) coup entre les jambes (dos au filet) : bras gauche écarté,
        # bras droit vers le bas, tamis passé entre les jambes (jeux A/B du
        # plongeon, étapes 10 à 13 : divet.s)
        line(c, 4, 9, 1, 11, 1)
        fill(c, 12, 9, 12, 13, 1); put(c, 11, 14, 1); put(c, 10, 15, 1)
        racket(c, 9, 16, 8, 20, 5)
    elif arms == 'drop':
        # amortie : geste retenu, tamis bas et ouvert devant soi
        line(c, 4, 9, 2, 11, 1)
        line(c, 11, 9, 12, 13, 1)
        racket(c, 12, 14, 13, 18, 5)
    elif arms == 'lobf':
        # lob : la raquette finit vers le ciel, devant
        fill(c, 3, 9, 3, 12, 1)
        line(c, 11, 8, 12, 4, 1)
        racket(c, 12, 4, 13, 1, 3)
    elif arms == 'dribble':
        # fait rebondir la balle avant de servir : bras gauche tendu vers le sol
        line(c, 4, 9, 4, 14, 1)
        fill(c, 12, 9, 12, 12, 1); put(c, 12, 13, 1)
        racket(c, 12, 14, 13, 19)
    elif arms == 'slideR':
        # (3.25) glissade vers la droite : bras gauche écarté en arrière pour
        # l'équilibre, raquette tenue devant à droite, à hauteur de poitrine
        # (hors de la rangée des jambes : la jambe tendue reste nette)
        line(c, 4, 9, 2, 11, 1); line(c, 2, 11, 0, 12, 1)
        line(c, 11, 9, 12, 13, 1)
        racket(c, 12, 13, 13, 10, 5)   # (4.00 : idem)
    elif arms == 'pump':
        # (3.25) « Allez ! » : poing droit tiré vers la hanche (coude
        # écarté), raquette dans la main gauche ; en alternance avec 'fist'
        line(c, 11, 9, 13, 11, 1); line(c, 13, 11, 12, 13, 1); fill(c, 11, 13, 12, 14, 1)
        fill(c, 3, 9, 3, 12, 1)
        racket(c, 3, 13, 3, 18, 5)
    elif arms == 'head':
        # (3.25) dépit : main gauche sur la tête, raquette pendante à droite,
        # tête baissée
        line(c, 4, 9, 2, 6, 1); line(c, 2, 6, 3, 3, 1); fill(c, 4, 1, 5, 2, 1)
        fill(c, 11, 9, 11, 14, 1)
        racket(c, 11, 15, 12, 20)
        if view == 'front':
            put(c, 7, 3, 1); put(c, 9, 3, 1); put(c, 7, 4, 3); put(c, 9, 4, 3)
    elif arms == 'fist':
        # poing serré, bras droit levé coude plié ; raquette dans la main gauche
        line(c, 11, 9, 13, 11, 1); line(c, 13, 11, 13, 9, 1); fill(c, 12, 8, 14, 8, 1)
        fill(c, 3, 9, 3, 12, 1)
        racket(c, 3, 13, 3, 18, 5)
    elif arms == 'angry':
        # colère : la raquette tape le sol à côté du pied, poing serré, tête
        # baissée (les bras ne passent pas devant le buste : même dessin de
        # face et de dos)
        line(c, 11, 9, 13, 14, 1); racket(c, 13, 15, 13, 20, 5)
        fill(c, 3, 9, 3, 12, 1); fill(c, 3, 13, 4, 13, 1)
    elif arms == 'tired':
        # fatigue : mains sur les genoux
        line(c, 4, 9, 3, 17, 1); line(c, 11, 9, 12, 17, 1)
        racket(c, 12, 18, 13, 21, 5)
    elif arms == 'reach':
        # balle lointaine : bras tendu au maximum, tamis vers le bas, l'autre
        # bras en arrière pour l'équilibre
        line(c, 4, 9, 1, 11, 1)
        line(c, 11, 9, 14, 11, 1)
        racket(c, 14, 12, 13, 17)
    elif arms == 'clap':
        # (3.18c) applaudissements au podium (hors des 32 poses : tuiles
        # agrandies à part, assets_clap.c) : mains jointes devant la
        # poitrine, la raquette tenue dans les mains, tamis en bas à droite
        line(c, 4, 9, 6, 11, 1); line(c, 11, 9, 9, 11, 1); fill(c, 7, 10, 8, 11, 1)
        racket(c, 8, 12, 11, 18, 5)          # (manche tenu dans les mains jointes)
    elif arms == 'shake':
        # poignée de main : bras droit tendu sur le côté, main ouverte ;
        # raquette tenue basse dans la main gauche
        line(c, 11, 9, 14, 10, 1); fill(c, 14, 10, 15, 11, 1)
        fill(c, 3, 9, 3, 12, 1)
        racket(c, 3, 13, 2, 18, 5)
    elif arms == 'trophy':
        # (3.19) vainqueur au podium : les deux bras levés vers la coupe,
        # sans raquette (posée), comme 'victory' debout
        line(c, 4, 9, 2, 3, 1)
        line(c, 11, 9, 13, 3, 1)
        fill(c, 1, 1, 2, 2, 1); fill(c, 13, 1, 14, 2, 1)
        put(c, 4, 3, 0); put(c, 11, 3, 0)   # (3.87) sans oreilles : collées aux bras levés (podium agrandi)
    elif arms == 'cheer':
        # (3.40) bras levés debout : poing gauche au ciel, raquette brandie
        # dans la main droite, tamis au-dessus de l'épaule
        line(c, 4, 9, 2, 3, 1)
        fill(c, 1, 1, 2, 2, 1)
        put(c, 4, 3, 0)                     # (3.87) sans l'oreille collée au bras levé
        line(c, 11, 9, 13, 6, 1)
        racket(c, 13, 6, 13, 2, 5)          # (3.73 : tamis entier dans le cadre, rangées 0 à 4 ; centré en 1, sa rangée du haut était coupée)
    elif arms == 'victory':
        # victoire à genoux : les deux poings levés au ciel, raquette lâchée
        line(c, 4, 9, 2, 3, 1)
        line(c, 11, 9, 13, 3, 1)
        fill(c, 1, 1, 2, 2, 1); fill(c, 13, 1, 14, 2, 1)
        put(c, 4, 3, 0); put(c, 11, 3, 0)   # (3.87) sans oreilles (bras levés)
        # la raquette, lâchée, reste au sol près du genou : mêmes pixels que
        # la pose à genou (rangée des jambes commune, déjà chargée)
        tmp = new_canvas()
        racket(tmp, 12, 14, 13, 19)
        for y in range(16, 24):
            for x in range(16):
                if tmp[y][x]: c[y][x] = tmp[y][x]
    ARM_THICK = False
    if not nude: shoes(c)
    if HIDE_ARM and not nude:
        # variante « vu de dos » : un bras (ou le manche) qui passe devant le
        # buste est caché par le corps (sinon une barre couleur chair barre le
        # dos). Ces tuiles du buste sont chargées à la volée pour le joueur
        # vu de dos (slot_tick, cer.c) : le dessin commun garde le bras visible
        for y in range(8, 14):
            for x in range(5, 11):
                if c[y][x] == 1: c[y][x] = 2
    if legs in ('kneel', 'sit'):
        # un genou à terre (relevé après un plongeon) ou assis : le sprite est
        # dessiné 4 px plus bas (match_draw, rp_play) ; sous y 19 (le sol),
        # rien n'est dessiné
        for y in range(20, 24):
            for x in range(16):
                c[y][x] = 0
    return c

def canvas_tiles(c):
    out = []
    for ty in range(3):
        for tx in range(2):
            out.append([c[ty*8+y][tx*8:tx*8+8] for y in range(8)])
    return out

POSES = [  # (jambes, bras) — l'ordre est repris dans src/gfx.c
    ('stand', 'ready'),   # 0 attente
    ('runA', 'ready'),    # 1 course A
    ('runB', 'ready'),    # 2 course B
    ('wide', 'swing'),    # 3 frappe (armé)
    ('wide', 'follow'),   # 4 frappe (accompagnement)
    ('stand', 'serve'),   # 5 service
    ('wide', 'ready'),    # 6 joie / fente
    ('stand', 'down'),    # 7 déception
    ('wide', 'backhand'), # 8 revers à deux mains (armé)
    ('lunge', 'reach'),   # 9 extension (balle lointaine)
    ('stand', 'serve_hit'),  # 10 impact du service
    ('wide', 'prep'),     # 11 préparation (coup droit)
    ('wide', 'impact'),   # 12 impact
    ('wide', 'volley'),   # 13 volée
    ('wide', 'drop'),     # 14 amortie
    ('stand', 'dribble'), # 15 rebond de la balle avant le service
    ('stand', 'fist'),    # 16 poing serré
    ('wide', 'angry'),    # 17 colère (raquette au sol)
    ('bent', 'tired'),    # 18 fatigue (mains sur les genoux)
    ('runC', 'ready'),    # 19 course, passage (genou droit)
    ('runD', 'ready'),    # 20 course, passage (genou gauche)
    ('dive', 'dive'),     # 21 plongeon (dessin à part : draw_dive)
    ('wide', 'bprep'),    # 22 préparation du revers
    ('wide', 'bimpact'),  # 23 impact du revers à deux mains
    ('wide', 'bfollow'),  # 24 fin du revers à deux mains
    ('wide', 'bslice'),   # 25 revers coupé à une main (armé)
    ('runA', 'follow'),   # 26 (3.18) pas de réception après le service (la volée de revers, identique à l'impact à deux mains, reprend la 23)
    ('kneel', 'ready'),   # 27 un genou à terre (relevé du plongeon), dessiné 4 px plus bas
    ('stand', 'shake'),   # 28 poignée de main au filet (fin du match)
    ('kneel', 'victory'), # 29 victoire à genoux, poings levés (balle de match), 4 px plus bas
    ('supine', 'supine'), # 30 allongé sur le dos (balle de match)
    ('stand', 'cheer'),   # 31 (3.40) bras levés debout, raquette brandie (grand point gagné ; jeu C). L'assise (dessinée de profil, sans rangées dans la table) a pris le numéro 42 : POSE_SIT
    # (3.21) au-delà de 32 : numéro de pose sur 6 bits ; poses composées de
    # rangées existantes (aucune tuile de plus, vérifié par l'assertion
    # du nombre de tuiles)
    ('wide', 'serve'),    # 32 smash armé, jambes écartées (au sol)
    ('wide', 'serve_hit'),  # 33 impact du smash, jambes écartées (au sol)
    ('runB', 'victory'),  # 34 course de victoire, poings levés (foulée A)
    ('runD', 'victory'),  # 35 course de victoire, poings levés (foulée B)
    ('slide', 'slide'),   # 36 (3.22) glissade vers la gauche (terre battue, glace) : jambe gauche tendue, bras gauche écarté
    ('wide', 'pump'),     # 37 (3.25) « Allez ! » : poing tiré vers la hanche (jeu C)
    ('stand', 'head'),    # 38 (3.25) dépit : main sur la tête (jeu C)
    ('slideR', 'slideR'), # 39 (3.25) glissade vers la droite, raquette dans la main droite (jeu R)
    ('wide', 'bimp1'),    # 40 (3.29) revers à une main sans miroir : impact du coupé, amortie, volée de revers (jeu R)
    ('lungeL', 'breach'), # 41 (3.29) balle lointaine côté revers, sans miroir (jeu R)
]
# (le smash armé reprend la pose du service, et la fin du lob celle de
# l'impact du service : mêmes gestes, aucune tuile de plus)
NPOSE = len(POSES)
# Réserve commune de tuiles : beaucoup de rangées (tête, buste, jambes) se
# répètent d'une pose à l'autre. Chaque rangée de 2 tuiles n'est rangée
# qu'une fois ; une table donne, pour chaque pose, la tuile de chacune des
# 3 rangées. La version au naturel partage les mêmes numéros (une rangée est
# commune si elle l'est dans les deux versions).
next_spr = 0x10
POOL0 = next_spr
pool = {}
nude_people = bytearray()
# Tuiles des personnages : chaque pose = 3 rangées de 16 x 8 (2 tuiles),
# partagées entre poses identiques. Version 2.42 : les rangées propres aux
# célébrations (déception, rebond avant le service, poing serré, colère,
# fatigue) et celles propres au revers (préparation, impact, fin, revers
# coupé, volée) occupent les MÊMES tuiles (« jeu de tuiles par phase ») :
# load_court et swap_tick (extras.c) y chargent le jeu utile à la phase de
# jeu (célébrations hors échange, revers pendant l'échange).
SET_C = {7, 15, 16, 17, 18, 31, 37, 38}   # (3.40 : + 31, bras levés debout)   # (3.25 : + « Allez ! », main sur la tête)
SET_R = {22, 23, 24, 25, 26, 36, 39, 40, 41}   # (3.29 : + revers à une main, balle lointaine à gauche)   # (3.22 : + la glissade, pendant l'échange)
SET_F = {28, 29, 30, 34, 35}   # (3.40 : l'assise, 42, hors de la table des rangées)   # séquences animées (entrée, changement de côté, fin du match ; 3.21 : course de victoire)
row_use = {}       # clé de rangée -> poses qui l'utilisent ('prof' : course de profil)
row_data = {}      # clé -> (2 tuiles, 2 tuiles au naturel)
person_keys = []   # clés dans l'ordre de person_map
def row_keys(cv, nv):
    t, tn = canvas_tiles(cv), canvas_tiles(nv)
    out = []
    for r in range(3):
        key = tuple(tuple(map(tuple, x)) for x in (t[2*r], t[2*r+1], tn[2*r], tn[2*r+1]))
        row_data.setdefault(key, ((t[2*r], t[2*r+1]), (tn[2*r], tn[2*r+1])))
        out.append(key)
    return out
def row_class(key):
    if key[0] in ('DA', 'DB'): return 'X'    # (3.75) plongeon : tuiles chargées par dive_tick
    u = row_use[key]
    if u <= SET_C: return 'C'
    if u <= SET_R: return 'R'
    if u <= SET_F: return 'F'
    return 'res'
preview_people = []
for female in (0, 1):
    for view in ('back', 'front'):
        for k, (legs, arms) in enumerate(POSES):
            cv = draw_person(view, legs, arms, female)
            preview_people.append(cv)
            keys = row_keys(cv, draw_person(view, legs, arms, female, nude=True))
            if k == 21:                      # (3.75) jeux A (de dos) et B (de face) du plongeon
                tag = 'DA' if view == 'back' else 'DB'
                keys = [(tag, r) for r in range(3)]
            for key in keys:
                row_use.setdefault(key, set()).add(k)
                person_keys.append(key)
for female in (0, 1):
    for view in ('back', 'front'):
        for (legs, arms) in POSES:
            preview_people.append(draw_person(view, legs, arms, female, nude=True))

# --- course de profil (vue de côté, tournée vers la droite ; miroir à gauche)
def draw_profile(frame, female, nude=False):
    c = new_canvas()
    # tête : cheveux à l'arrière, visage tourné vers la droite
    fill(c, 6, 1, 10, 5, 1)
    fill(c, 5, 0, 9, 1, 3); fill(c, 5, 1, 6, 4, 3)
    put(c, 9, 2, 3)                     # oeil
    put(c, 11, 3, 1)                    # nez
    if female:
        fill(c, 3, 2, 4, 4, 3); put(c, 4, 1, 3)   # queue de cheval
    if not female:
        fill(c, 6, 1, 10, 1, 2)         # bandeau (3.91 : pas pour la joueuse, comme de face)
    fill(c, 7, 6, 8, 6, 1)              # cou
    # buste de profil (plus étroit)
    if nude:
        fill(c, 6, 7, 9, 15, 1)
        for k in range(5):
            put(c, 6 + (k % 4), 7 + k, 2)
    else:
        fill(c, 6, 7, 9, 13, 2)
        if female:
            fill(c, 5, 14, 10, 15, 2); fill(c, 5, 15, 10, 15, 3)
        else:
            fill(c, 6, 14, 9, 15, 3)
    if frame == 0:
        # foulée : bras opposés, jambes écartées
        line(c, 6, 8, 4, 11, 1)                          # bras arrière
        line(c, 9, 8, 11, 11, 1)                         # bras avant
        racket(c, 11, 12, 13, 17, 5)                     # raquette tenue devant
        line(c, 8, 16, 11, 21, 1); line(c, 9, 16, 12, 21, 1)   # jambe avant
        line(c, 7, 16, 4, 21, 1); line(c, 6, 16, 3, 21, 1)     # jambe arrière
        fill(c, 11, 22, 13, 23, 1 if nude else 3); fill(c, 2, 22, 4, 23, 1 if nude else 3)
    elif frame == 2:
        # passage, genou avant levé, bras à mi-course
        line(c, 6, 8, 5, 11, 1)
        line(c, 9, 8, 11, 10, 1)
        racket(c, 11, 11, 13, 15, 5)
        fill(c, 6, 16, 7, 21, 1); fill(c, 6, 22, 8, 23, 1 if nude else 3)       # jambe d'appui
        line(c, 8, 16, 10, 18, 1); line(c, 10, 18, 10, 20, 1)                  # genou levé
        put(c, 11, 20, 1 if nude else 3)
    elif frame == 3:
        # passage, talon arrière qui remonte
        line(c, 6, 8, 5, 12, 1)
        line(c, 9, 8, 10, 11, 1)
        racket(c, 10, 12, 12, 17, 5)
        fill(c, 8, 16, 9, 21, 1); fill(c, 8, 22, 10, 23, 1 if nude else 3)      # jambe d'appui
        line(c, 7, 16, 5, 18, 1); line(c, 5, 18, 4, 19, 1)                     # talon qui remonte
        put(c, 3, 19, 1 if nude else 3)
    elif frame == 4:
        # assis sur la chaise (changement de côté), tourné vers le court :
        # mêmes bras et raquette que l'image 3 (rangée du buste partagée),
        # cuisses à l'horizontale, tibias vers le sol ; sprite dessiné 4 px
        # plus bas (sol à y 19)
        line(c, 6, 8, 5, 12, 1)
        line(c, 9, 8, 10, 12, 1)
        racket(c, 10, 13, 12, 18, 5)
        fill(c, 6, 16, 11, 17, 1)
        fill(c, 10, 18, 11, 18, 1)
        fill(c, 10, 19, 12, 19, 1 if nude else 3)
        for y in range(20, 24):
            for x in range(16):
                c[y][x] = 0
    else:
        # jambes croisées (passage), bras le long du corps
        line(c, 6, 8, 5, 12, 1)
        line(c, 9, 8, 10, 12, 1)
        racket(c, 10, 13, 12, 18, 5)
        fill(c, 7, 16, 8, 21, 1)
        line(c, 7, 16, 5, 20, 1)
        fill(c, 7, 22, 9, 23, 1 if nude else 3); put(c, 4, 21, 1 if nude else 3)
    if not nude and frame != 4: shoes(c)
    return c

prof_keys = []
for female in (0, 1):
    for frame in (0, 1, 2, 3, 4):    # course 1, 2 (foulées), 3, 4 (passages), assis (pose 31)
        cv = draw_profile(frame, female)
        preview_people.append(cv)
        for key in row_keys(cv, draw_profile(frame, female, nude=True)):
            row_use.setdefault(key, set()).add('prof' if frame < 4 else 31)
            prof_keys.append(key)
# rangées permanentes : à la suite (copiées au naturel par people_tiles).
# (3.22) Tuile par tuile : chaque rangée a sa tuile de gauche (pool) et sa
# tuile de droite (poolr), plus forcément voisines ; une tuile identique
# (habillée et au naturel) n'est rangée qu'une fois, même si sa voisine
# diffère (avant : par paires, 25 tuiles permanentes en double)
pool, poolr, tile_pool = {}, {}, {}
def _tk(a, n):
    return (tuple(map(tuple, a)), tuple(map(tuple, n)))
for key in list(dict.fromkeys(person_keys + prof_keys)):
    if row_class(key) == 'res':
        (a0, a1), (n0, n1) = row_data[key]
        for side, (a, n) in enumerate(((a0, n0), (a1, n1))):
            k = _tk(a, n)
            if k not in tile_pool:
                tile_pool[k] = next_spr
                spr_tile(next_spr, a); nude_people.extend(encode_tile(n))
                next_spr += 1
            (poolr if side else pool)[key] = tile_pool[k]
POOL_END = next_spr

# coupe (2x2 tuiles, palette 2 : 1 or clair, 2 sombre, 3 reflet) et confettis
# (3.71) coupe du Grand Ratinot : une tête de rat (oreilles rondes à la place
# des anses, yeux, truffe, moustaches) et une queue enroulée au pied
cup = [[0]*16 for _ in range(16)]
for y in range(2, 10):
    w = 6 if y < 7 else 6 - (y - 6) * 2
    for x in range(8 - w, 8 + w):
        cup[y][x] = 1
for y in range(2, 10):
    for x in range(16):
        if cup[y][x] == 1 and (cup[y][x-1] == 0 or cup[y][x+1] == 0):
            cup[y][x] = 2
for cx in (2, 13):                                   # oreilles : bord sombre, creux clair
    for y in range(0, 5):
        for x in range(16):
            d = (x - cx) ** 2 + (y - 2) ** 2
            if d <= 5:
                cup[y][x] = 1 if d <= 2 else 2
for x in (5, 10):
    cup[4][x] = cup[5][x] = 2                        # yeux
cup[3][4] = cup[3][11] = 3                           # éclat de l'or
cup[7][7] = cup[7][8] = 2                            # truffe
for (x, y) in ((4, 7), (3, 6), (11, 7), (12, 6)):
    cup[y][x] = 2                                    # moustaches
for y in range(10, 13):
    cup[y][7] = cup[y][8] = 1                        # pied
for x in range(4, 12):
    cup[13][x] = 2; cup[14][x] = 2                   # socle
for (x, y) in ((12, 12), (13, 11), (14, 10), (14, 9), (13, 8)):
    cup[y][x] = 2                                    # queue enroulée
TROPHY_TILE = next_spr
for ty in range(2):
    for tx in range(2):
        spr_tile(next_spr, [cup[ty*8+y][tx*8:tx*8+8] for y in range(8)]); next_spr += 1
BALL_MID_TILE = BALL_BIG_TILE = 0   # (anciennes tuiles de balle : remplacées par la série BALL_BASE)
CONFETTI_TILE = next_spr
conf = blank()
for (x, y) in ((3, 3), (4, 3), (3, 4), (4, 4)):
    conf[y][x] = 1
conf[3][4] = 3
spr_tile(next_spr, conf); next_spr += 1

# Balle (palette des effets : 1 couleur de la balle, 3 couture blanche).
# 3 tailles (petite, moyenne, grande) x 4 positions de la couture : elle
# tourne selon l'effet (lifté, coupé). Puis la balle écrasée au rebond, la
# balle vue à travers le filet (petite, moyenne) et l'ombre moyenne et petite.
def ball_mask(size):
    if size == 0:
        return {(x, y) for (x, y) in ((2,1),(3,1),(1,2),(2,2),(3,2),(4,2),(1,3),(2,3),(3,3),(4,3),(2,4),(3,4))}
    if size == 1:
        return {(x + 1, y + 1) for y in range(5) for x in range(5) if (x - 2) ** 2 + (y - 2) ** 2 <= 5}
    if size == 3:      # 6 x 6, entre la moyenne et la grande
        return {(x + 1, y + 1) for y in range(6) for x in range(6) if (x - 2.5) ** 2 + (y - 2.5) ** 2 <= 7.5}
    return {(x, y) for y in range(7) for x in range(7) if (x - 3) ** 2 + (y - 3) ** 2 <= 10}
BALL_BASE = next_spr
def ball_rot_tiles(size):
    global next_spr
    m = ball_mask(size)
    ys = sorted({y for _, y in m}); xs = sorted({x for x, _ in m})
    top, h = ys[0], len(ys); x0, w = xs[0], len(xs)
    for f in range(4):
        t = blank()
        for (x, y) in m: t[y][x] = 1
        r = top + (f * h) // 4 + (1 if h > 4 else 0) * (f > 0)
        r = min(r, ys[-1])
        for (x, y) in m:
            mid = x0 + w // 4 <= x <= x0 + w - 1 - w // 4
            if (y == r and mid) or (y == r - 1 and not mid and h > 4):
                t[y][x] = 3
        spr_tile(next_spr, t); next_spr += 1
for size in range(3):
    ball_rot_tiles(size)
sq = blank()
for (y, a0, a1) in ((4, 2, 5), (5, 1, 6), (6, 2, 5)):
    for x in range(a0, a1 + 1): sq[y][x] = 1
spr_tile(next_spr, sq); next_spr += 1                    # base + 12 : écrasée
for size in (0, 1):                                     # base + 13, 14 : derrière le filet
    t = blank()
    for (x, y) in ball_mask(size):
        if (x + y) % 2 == 0: t[y][x] = 1
    spr_tile(next_spr, t); next_spr += 1
shm = blank()
for (x, y) in ((2, 3), (3, 3), (1, 4), (2, 4), (3, 4), (4, 4)): shm[y][x] = 2
spr_tile(next_spr, shm); next_spr += 1                   # base + 15 : ombre moyenne
shs = blank()
for (x, y) in ((2, 4), (3, 4)): shs[y][x] = 2
spr_tile(next_spr, shs); next_spr += 1                   # base + 16 : petite ombre
ball_rot_tiles(3)                                       # base + 17 à 20 : balle de 6 x 6

assert next_spr <= 256, "trop de tuiles de sprites"

# --- Margaux : cheveux longs, blonds et bouclés (couleur 3 de sa palette).
# Seule la rangée du haut (tête, 2 tuiles) lui est propre ; le corps reste
# celui des joueuses. Une tête par vue et par pose (têtes identiques partagées)
# + 1 tête de profil pour la course.
def margaux_hair(c, view):
    hair = set()
    for x in range(5, 11): hair.add((x, 0))
    for x in range(4, 12): hair.add((x, 1))
    if view == 'back':
        for y in range(0, 8):
            for x in range(4, 12):
                hair.add((x, y))
    else:
        hair |= {(6, 2), (9, 2)}                          # frange bouclée
        for y in range(2, 8):
            hair |= {(4, y), (11, y)}                     # mèches qui tombent sur les épaules
        hair |= {(5, 5), (10, 5), (5, 6), (10, 6), (5, 7), (10, 7)}
    # boucles : petites bosses alternées sur le contour
    for y in (2, 4, 6):
        hair.add((3, y))
    for y in (3, 5, 7):
        hair.add((12, y))
    if view == 'back':
        for y in (3, 5, 7):
            hair.add((3, y))
        for y in (2, 4, 6):
            hair.add((12, y))
    for (x, y) in hair:
        # les bras et la raquette passent devant les cheveux ; de dos, la
        # chevelure couvre toute la tête et le haut du dos
        if c[y][x] in (0, 3) or (view == 'back' and (c[y][x] == 2 or (c[y][x] == 1 and 4 <= x <= 11))):
            c[y][x] = 3
        elif c[y][x] == 2 and y == 7 and x in (5, 10):
            c[y][x] = 3                                   # mèches sur le haut des épaules
    if view == 'back':
        # pointes bouclées : le haut du dos apparaît entre les boucles
        for x in range(4, 12, 2):
            if c[7][x] == 3:
                c[7][x] = 2 if 5 <= x <= 10 else 0
        c[6][4] = 0 if c[6][4] == 3 and c[6][3] == 3 else c[6][4]
    return c

def margaux_profile_hair(c):
    for x in range(5, 11): c[0][x] = 3
    for y in range(1, 8):
        for x in range(4, 7):
            if c[y][x] in (0, 3, 2):
                c[y][x] = 3
    c[1][9] = 3; c[1][10] = 3                             # frange
    for y in (2, 4, 6):
        c[y][3] = 3
    return c

# tête de Margaux pour chaque vue et chaque pose (les bras levés passent
# dans la rangée de la tête) ; les têtes identiques sont partagées
marg_previews = []
marg_pool = {}
marg_keys = []
marg_use = {}
marg_data = {}
for view in ('back', 'front'):
    for k, (legs, arms) in enumerate(POSES):
        cv = draw_person(view, legs, arms, 1)
        if any(cv[y][x] for y in range(8) for x in range(16)):
            cv = margaux_hair(cv, view)     # (rangée du haut vide : plongeon, allongée, rien à coiffer)
        t = canvas_tiles(cv)
        key = ('marg', tuple(map(tuple, t[0])), tuple(map(tuple, t[1])))
        if key not in marg_data:
            marg_data[key] = (t[0], t[1])
            marg_previews.append(cv)
        marg_use.setdefault(key, set()).add(k)
        marg_keys.append(key)
def marg_class(key):
    u = marg_use[key]
    if u <= SET_C: return 'C'
    if u <= SET_R: return 'R'
    if u <= SET_F: return 'F'
    return 'res'
# (3.90) accessoires de profil (course, assise, plongeon) : ancre (4, 0) du
# personnage de profil tourné vers la droite (tête x 5 à 11), miroir par le
# sprite ; couleurs 2 la tenue, 3 les cheveux. Ils prennent la place de la
# tête vide de Margaux (plongeon, allongée : rangée du haut vide, marg_map à 0,
# sprp.s laisse alors la rangée telle quelle)
def acc_tile_rows(rows):
    t = blank()
    for y, x0, x1, v in rows:
        for x in range(x0, x1 + 1): t[y][x] = v
    return t
ACC_PROF = [acc_tile_rows(((0, 1, 5, 2), (1, 1, 7, 2))),        # casquette, visière vers l'avant
            acc_tile_rows(((2, 3, 6, 3), (3, 5, 6, 3)))]        # lunettes (branche, verre 2x2 sur l'oeil)
ACC_PROF_T = next_spr
spr_tile(next_spr, ACC_PROF[0]); spr_tile(next_spr + 1, ACC_PROF[1]); next_spr += 2
# (3.91) tuiles gauche et droite indépendantes (marg_map, marg_mapr) : les
# moitiés identiques ne sont rangées qu'une fois
marg_tl = {}
def marg_tile(t):
    global next_spr
    k = tuple(map(tuple, t))
    if k not in marg_tl:
        marg_tl[k] = next_spr; spr_tile(next_spr, t); next_spr += 1
    return marg_tl[k]
for key in dict.fromkeys(marg_keys):
    if marg_class(key) == 'res':
        if not any(v for t in marg_data[key] for r in t for v in r):
            marg_pool[key] = (0, 0)     # tête vide (plongeon, allongée) : rangée telle quelle
            continue
        marg_pool[key] = (marg_tile(marg_data[key][0]), marg_tile(marg_data[key][1]))
pv = margaux_profile_hair(draw_profile(0, 1))
marg_previews.append(pv)
tp = canvas_tiles(pv)
MARG_PROF_L, MARG_PROF_R = 0x0F, next_spr
spr_tile(MARG_PROF_L, tp[0]); spr_tile(MARG_PROF_R, tp[1]); next_spr += 1
# éclats de glace et grains de sable des glissades (couleur 3 : blanc) ; la
# tuile 15 est celle des cheveux de Margaux de profil
ICE_TILE = next_spr
spr_tile(ICE_TILE, ice); next_spr += 1
# accessoires des séquences animées (sprites 8 x 8, palette 2 : 1 beige,
# 2 noir, 3 blanc)
def prop_chair():
    """chaise de profil (tournée vers la droite) : dossier à gauche, assise
    blanche bordée de noir, pieds noirs"""
    t = [[0] * 8 for _ in range(8)]
    for y in range(0, 5): t[y][0] = 2; t[y][1] = 3
    for x in range(0, 8): t[4][x] = 3; t[5][x] = 2
    for y in range(6, 8): t[y][1] = 2; t[y][6] = 2
    return t
def prop_bottle():
    """gourde : bouchon noir, corps blanc, étiquette beige"""
    t = [[0] * 8 for _ in range(8)]
    t[0][3] = t[0][4] = 2
    for y in range(1, 8):
        for x in range(2, 6): t[y][x] = 3
    for x in range(2, 6): t[4][x] = 1; t[5][x] = 1
    return t
def prop_towel():
    """serviette blanche à liseré noir, en écharpe autour du cou (assis de
    profil) : une bande sur les épaules et un pan qui tombe devant"""
    t = [[0] * 8 for _ in range(8)]
    for x in range(1, 7): t[0][x] = 3; t[1][x] = 2
    for y in range(2, 6): t[y][5] = 3; t[y][6] = 3
    t[6][5] = 2; t[6][6] = 2
    return t
def prop_racket():
    """raquette posée au sol (lâchée), tamis en biais"""
    t = [[0] * 8 for _ in range(8)]
    for (x, y) in ((1, 7), (2, 6), (3, 5)): t[y][x] = 2          # manche (3.98 : noir, comme le cadre)
    for y in range(0, 5):
        for x in range(3, 8):
            if (x - 5) ** 2 + (y - 2) ** 2 <= 5:
                t[y][x] = 2 if (x - 5) ** 2 + (y - 2) ** 2 >= 3 else (3 if (x + y) % 2 else 0)
    return t
# chaise des changements de côté : tuile permanente (elle apparaît dès la
# fin de l'échange, quand les célébrations sont chargées)
CHAIR_TILE = next_spr
spr_tile(CHAIR_TILE, prop_chair()); next_spr += 1
# zone partagée : jeu « célébrations » (chargé au départ : c'est lui que
# montrent les écrans) ou jeu « revers » (pendant l'échange)
SWAP0 = next_spr
swap_sets = {}
PROPS = [prop_bottle(), prop_towel(), prop_racket()]   # (la chaise : tuile permanente, CHAIR_TILE)
def big_racket():
    """(3.98) grande raquette du coup à l'adversaire (dq.s) : un quart du tamis
    10 x 11 (cases 16 x 16) (dessiné 4 fois, retourné), cadre 2, cordage 3 ; puis le cœur et
    le manche (couleur 1), sous le tamis"""
    q = [[0] * 8 for _ in range(8)]
    for y in range(8):
        for x in range(8):
            d = ((x - 7.5) / 4.6) ** 2 + ((y - 7.5) / 5.1) ** 2      # (tamis 10 x 11)
            if d <= 1.0: q[y][x] = 2 if d > 0.5 else (3 if (x + y) % 2 else 0)
    h = [[0] * 8 for _ in range(8)]
    for (x, y) in ((2, 0), (5, 0), (2, 1), (5, 1), (3, 2), (4, 2)): h[y][x] = 2
    for y in range(3, 7): h[y][3] = h[y][4] = 1
    h[7][3] = h[7][4] = 2
    return [q, h]
BIGR = big_racket()
# (3.98) rangées propres aux joueuses allongées (cheveux étalés) : tuiles
# rangées à la fin du jeu F (après les accessoires), pour que le début du jeu
# (29 tuiles chargées par la parade et le tour d'honneur, gmpar.c, gmtour.c)
# ne bouge pas ; au naturel, la même tuile que la tenue (le jeu nu, coupé à
# NUDE_CUT_F, ne grandit pas)
SUP_F = set(row_keys(draw_supine('front', 1), draw_supine('front', 1, True))) - set(row_keys(draw_supine('front', 0), draw_supine('front', 0, True)))
for cls in ('C', 'R', 'F'):
    tiles, nude, idx = [], [], SWAP0
    local = {}
    for key in dict.fromkeys(person_keys + prof_keys):
        if key in SUP_F: continue
        if row_class(key) == cls:
            (a0, a1), (n0, n1) = row_data[key]
            for side, (a, n) in enumerate(((a0, n0), (a1, n1))):
                k = _tk(a, n)
                if k in tile_pool: t = tile_pool[k]          # (3.22) déjà permanente
                elif k in local: t = local[k]
                else:
                    t = local[k] = idx; idx += 1
                    tiles.append(a); nude.append(n)
                (poolr if side else pool)[key] = t
    for key in dict.fromkeys(marg_keys):
        if marg_class(key) == cls:
            marg_pool[key] = (idx, idx + 1); idx += 2
            tiles += list(marg_data[key]); nude += list(marg_data[key])   # (Margaux jamais au club nudiste)
    if cls == 'F':
        # accessoires des séquences : chaise, gourde, serviette, raquette au sol
        PROP0 = idx
        tiles += PROPS; nude += PROPS; idx += len(PROPS)
        # (3.90) accessoires du joueur créé allongé (jeu F) : ancre (0, 12),
        # tête x 1 à 4, y 15 à 18, le haut du crâne à gauche
        ACC_SUP_T = idx
        ACC_SUP = [acc_tile_rows(((3, 0, 1, 2), (4, 0, 1, 2), (5, 0, 1, 2), (6, 0, 1, 2), (2, 2, 2, 2), (3, 2, 2, 2), (4, 2, 2, 2), (5, 2, 2, 2), (6, 2, 2, 2), (7, 2, 2, 2))),   # casquette
                   acc_tile_rows(((3, 3, 3, 3), (4, 3, 3, 3), (5, 3, 3, 3), (6, 3, 3, 3)))]   # lunettes
        tiles += ACC_SUP; nude += ACC_SUP; idx += 2
        for key in dict.fromkeys(person_keys + prof_keys):
            if key not in SUP_F: continue
            assert row_class(key) == 'F'
            (a0, a1), (n0, n1) = row_data[key]
            for side, (a, n) in enumerate(((a0, n0), (a1, n1))):
                k = _tk(a, n)
                if k in tile_pool: t = tile_pool[k]
                elif k in local: t = local[k]
                else:
                    t = local[k] = idx; idx += 1
                    tiles.append(a); nude.append(a)
                (poolr if side else pool)[key] = t
        BIGR_T = idx                                       # (3.98, à la toute fin du jeu F)
        tiles += BIGR; nude += BIGR; idx += len(BIGR)
    swap_sets[cls] = (tiles, nude)
NSWAP = max(len(swap_sets['C'][0]), len(swap_sets['R'][0]) + 4 + 12, len(swap_sets['F'][0]))   # (3.29 : + les 4 cases des bustes vus de dos après le jeu R)
DIVE_T0 = SWAP0 + len(swap_sets['R'][0]) + 4          # (3.75) jeux A puis B du plongeon
for j, tag in enumerate(('DA', 'DB')):
    for r in range(3):
        pool[(tag, r)] = DIVE_T0 + j * 6 + 2 * r; poolr[(tag, r)] = DIVE_T0 + j * 6 + 2 * r + 1
# (3.22) les tables des poses donnent un numéro de rangée ; row_l / row_r
# donnent ses tuiles de gauche et de droite (plus forcément voisines)
row_ids, row_l, row_r = {}, [], []
for k in dict.fromkeys(person_keys + prof_keys):
    row_ids[k] = len(row_l); row_l.append(pool[k]); row_r.append(poolr[k])
assert len(row_l) <= 256
prof_map = [row_ids[k] for k in prof_keys]
print('jeux de tuiles par phase : C %d, R %d, F %d (zone %d)' % (tuple(len(swap_sets[k][0]) for k in 'CRF') + (NSWAP,)))
for i, t in enumerate(swap_sets['C'][0]):
    spr_tile(SWAP0 + i, t)
next_spr = SWAP0 + NSWAP
person_map = [row_ids[k] for k in person_keys]
# (3.22) vérification : chaque rangée de chaque pose (habillée et au
# naturel ; permanente ou d'un jeu par phase) désigne bien ses deux dessins
def _chk_tile(t, a, n, cls):
    T = lambda x: tuple(map(tuple, x))
    if POOL0 <= t < POOL_END:
        assert T(spr_tiles[t]) == T(a), 'tuile %d (habillée)' % t
        off = (t - POOL0) * 16
        assert bytes(nude_people[off:off + 16]) == encode_tile(n), 'tuile %d (au naturel)' % t
    else:
        tl, nl = swap_sets[cls]
        assert T(tl[t - SWAP0]) == T(a) and T(nl[t - SWAP0]) == T(n), 'tuile %d (jeu %s)' % (t, cls)
for k in dict.fromkeys(person_keys + prof_keys):
    if row_class(k) == 'X': continue
    (a0, a1), (n0, n1) = row_data[k]
    c = row_class(k)
    if k in SUP_F and (_tk(a0, n0) not in tile_pool and row_l[row_ids[k]] >= SWAP0 + 32): n0 = a0   # (3.98 : joueuse allongée, au naturel comme habillée)
    if k in SUP_F and (_tk(a1, n1) not in tile_pool and row_r[row_ids[k]] >= SWAP0 + 32): n1 = a1
    _chk_tile(row_l[row_ids[k]], a0, n0, c); _chk_tile(row_r[row_ids[k]], a1, n1, c)
print('rangées vérifiées : %d (tuiles de gauche et de droite, habillées et au naturel)' % len(row_l))
marg_map = [marg_pool[k][0] for k in marg_keys]
marg_mapr = [marg_pool[k][1] for k in marg_keys]
print('tuiles partagées : %d (célébrations %d, revers %d)' % (NSWAP, len(swap_sets['C'][0]), len(swap_sets['R'][0])))
assert next_spr <= 256, "trop de tuiles de sprites (%d)" % next_spr

# drapeau des supporters (2.74 ; 3.79 : 16 x 16 px, 3 sprites) : hampe
# (couleur 1, claire) tenue par un poing (3), étoffe (2, la tenue du
# joueur) bordée et rayée de sombre, qui ondule. L'étoffe est coupée en deux
# moitiés de 8 px, deux versions chacune ; l'ondulation passe par zéro à la
# coupure, si bien que les 4 combinaisons se raccordent : 4 images d'ondulation
# avec 4 tuiles ($F6-$F9 : gauche 1 et 2, droite 1 et 2). Tuile $FB : le bas
# de la hampe et le poing (le quart bas droit reste vide, sans sprite).
import math
def flag_half(right, s):
    t = [[0] * 8 for _ in range(8)]
    for xx in range(8):
        x = xx + (8 if right else 0)               # colonne dans le drapeau (0-15)
        if x == 0: continue
        if x == 1:
            for y in range(8): t[y][xx] = 1        # hampe (couleur 1, claire : la sombre se perdait dans le public)
            continue
        if x == 15: continue
        off = round(1.4 * s * math.sin(math.pi * (x - 8) / 6.5))
        top = 1 + off
        for y in range(top, top + 6):
            if 0 <= y < 8: t[y][xx] = 2
        if 0 <= top - 1 < 8 and x > 2: t[top - 1][xx] = 3          # bord haut
        if 0 <= top + 6 < 8 and x > 2: t[top + 6][xx] = 3          # bord bas
        if 0 <= top + 3 < 8: t[top + 3][xx] = 3                   # rayure
        if x == 14:
            for y in range(top, top + 6):
                if 0 <= y < 8: t[y][xx] = 3        # bout de l'étoffe
    return t
def flag_pole():
    t = [[0] * 8 for _ in range(8)]
    for y in range(7): t[y][1] = 1                 # bas de la hampe
    for y in (3, 4):
        for x in (0, 2): t[y][x] = 3               # poing (sombre, autour de la hampe claire)
    return t
assert next_spr <= 0xF6, "drapeau : tuiles $F6-$F9 attendues (train.c), %#x" % next_spr
for k, (r, sg) in enumerate(((0, 1), (0, -1), (1, 1), (1, -1))):
    spr_tile(0xF6 + k, flag_half(r, sg))
# (3.97) fin du match : pancartes des supporters (16 x 8, 2 sprites, à la
# place de l'étoffe des drapeaux ; couleur 2 la tenue, 3 le texte) et
# chapeaux lancés en l'air (fete.s). Tuiles $F0-$F5 (libres en match).
assert next_spr <= 0xF0, "fête : tuiles $F0-$F5 attendues (fete.s), %#x" % next_spr
def sign_pair(rows):
    g = [[2] * 16 for _ in range(7)] + [[3] * 16]
    for j, r in enumerate(rows):
        for i, c in enumerate(r):
            if c == 'X': g[1 + j][1 + i] = 3
    return [[row[:8] for row in g], [row[8:] for row in g]]
for k, rows in enumerate((['.XX...X...X....', 'X....X.X..X....', 'X.XX.X.X..X....', 'X..X.X.X.......', '.XX...X...X....'],     # GO !
                          ['....XX.XX......', '...XXXXXXX.....', '....XXXXX......', '.....XXX.......', '......X........'])):   # cœur
    l_, r_ = sign_pair(rows)
    spr_tile(0xF0 + 2 * k, l_); spr_tile(0xF1 + 2 * k, r_)
# (3.98) 3e pancarte : un visage souriant, symétrique : la moitié gauche en
# tuile $FF, la droite est la même retournée (fete.s).
assert spr_tiles[0xFF] is None, "pancarte 3 : tuile $FF déjà prise"
spr_tile(0xFF, sign_pair(['...............', '....X....X.....', '...............', '..X........X...', '...XXXXXXXX....'])[0])
def hat_rows(rows):
    t = [[0] * 8 for _ in range(8)]
    for y, x0, x1, v in rows:
        for x in range(x0, x1 + 1): t[y][x] = v
    return t
spr_tile(0xF4, hat_rows(((1, 2, 5, 3), (2, 1, 6, 2), (3, 0, 6, 2), (4, 0, 6, 2), (5, 0, 7, 3), (6, 4, 7, 3))))   # casquette (visière à droite)
spr_tile(0xF5, hat_rows(((0, 1, 6, 3), (1, 1, 6, 3), (2, 1, 6, 3), (3, 1, 6, 3), (4, 1, 6, 2), (5, 0, 7, 3), (6, 0, 7, 3))))   # chapeau haut de forme (ruban)
SPR_FREE = list(range(max(next_spr, 0xF6), 0xF6))   # (3.75) tuiles libres avant les tuiles en dur (drapeau $F6-$F9 et 0xFB, trace 0xFC)
print("tuiles de sprites libres : %d (%s)" % (len(SPR_FREE), ",".join("%02X" % t for t in SPR_FREE)))
next_spr = max(next_spr, 0xFB)
# (3.90) accessoires des joueurs créés (sprp.s, acc_tile) : un sprite de plus
# sur la tête (colonnes 4 à 11 du personnage, rangées 0 à 7), par-dessus.
# Couleurs : 2 la tenue, 3 les cheveux. Tuiles jamais affichées en match.
def acc_rows(rows):
    t = blank()
    for y, x0, x1, v in rows:
        for x in range(x0, x1 + 1): t[y][x] = v
    return t
for i, rows in ((0xFA, ((0, 2, 5, 2), (1, 1, 6, 2), (2, 0, 7, 2), (3, 3, 4, 2))),   # casquette de face (3.94 : visière qui dépasse ; 3.94c : calotte sur toute la tête, visière en bec qui avance au milieu : pas un bonnet)
                (0xEF, ((0, 2, 5, 2), (1, 1, 6, 2), (2, 0, 7, 2), (3, 1, 6, 2), (4, 1, 2, 2), (4, 5, 6, 2), (5, 1, 6, 2))),   # (3.94c) casquette de dos : toute la tête jusqu'à la nuque, ouverture au-dessus de la patte
                (0xFD, ((3, 1, 6, 3), (4, 1, 2, 3), (4, 5, 6, 3))),          # lunettes noires (de face)
                (0xFE, ((1, 1, 6, 2),))):                                    # bandeau (joueuses, de face)
    assert spr_tiles[i] is None, "accessoires : tuile %#x déjà prise" % i
    spr_tile(i, acc_rows(rows))
FLAG_TILE = next_spr
spr_tile(FLAG_TILE, flag_pole()); next_spr += 1
# (3.49b) trace au sol des ralentis (ptover.c rp_mark_f, tuile 0xFC en dur,
# palette 2 : 1 crème) : petit point crème de 2 x 2 px (environ 28 cm),
# centré comme la petite balle (2,5 ; 2,5). (D'abord la petite balle, qu'on
# prenait pour une balle, puis une empreinte de 6 x 4 px, jugée énorme.)
MARK_TILE = next_spr
assert MARK_TILE == 0xFC, "trace : tuile 0xFC attendue (ptover.c), %#x" % MARK_TILE
mk = blank()
for y in (2, 3):
    for x in (2, 3): mk[y][x] = 1
spr_tile(MARK_TILE, mk); next_spr += 1
assert next_spr <= 256, "trop de tuiles de sprites (%d)" % next_spr

# --------------------------------------------------------------------------
# Vue en perspective (option VUE du menu), 15 % : pour chaque lieu, le court
# (colonnes 4 à 27, rangées 4 à 29) est déformé comme vu par une caméra : le
# fond est 15 % plus étroit que le devant et la moitié du fond plus courte.
# Projection d'un point du court à plat (X, Y) : d = (216 - Y) / 168 (0 ligne
# de fond du bas, 1 ligne de fond du haut), s = 1 / (1 + a d) avec a = 1/0,85 - 1,
# x' = 128 + (X - 128) s, y' = 216 - 168 (1 + a) d s. Les lignes de fond restent
# à y 216 et 48 ; le filet remonte de 132 à 125. Les tribunes, le bandeau et la
# chaise d'arbitre ne bougent pas.
# Les tuiles nouvelles (lignes obliques) prennent, pendant le match, la place
# de tuiles inutilisées sur ce lieu (décors des autres lieux, titre...) ; la
# table d'origine est rétablie hors du match.
# --------------------------------------------------------------------------
PERSP_A = 1 / 0.85 - 1
PERSP_NETFIX = False      # alignement forcé des lignes au filet (utile avec les marches de 8 lignes, avant la 2.64)
PERSP_K = 168 * (1 + PERSP_A)
def persp_d(ys):
    u = (216 - ys) / PERSP_K
    return u / (1 - PERSP_A * u)
def persp_inv(xs, ys):
    # échelle horizontale propre à chaque ligne de pixels (version 2.64 ; avant :
    # constante sur chaque rangée de tuiles, les lignes obliques avançaient par
    # marches de 8 px)
    sc = 1 / (1 + PERSP_A * persp_d(ys))
    return 128.5 + (xs - 128.5) / sc, 216 - 168 * persp_d(ys)   # (centre 128,5 : le court à plat est symétrique autour de la colonne 128, version 2.62)
def persp_net(w, shake=False):
    """filet redessiné à sa place en perspective, avec ses mailles régulières
    (déformées, elles donnaient une tuile différente par colonne). shake
    (version 2.68) : mailles décalées de 2 px et bande affaissée d'un pixel,
    comme le filet à plat quand la balle le touche"""
    vs = 2 if shake else 0
    hs = 1 if shake else 0
    ny = round(216 - PERSP_K * 0.5 / (1 + PERSP_A * 0.5))
    sc = 1 / (1 + PERSP_A * 0.5)
    x0n, x1n = round(128 + (DBL_L - 6 - 128) * sc), round(128 + (DBL_R + 6 - 128) * sc)
    # fond sous le filet : celui de la rangée juste au-dessous (le court, ou
    # les abords hors du court : sinon la couleur du court débordait jusqu'aux
    # poteaux, à hauteur du filet), sans les lignes
    base = [1 if w[ny + 6][x] == 2 else w[ny + 6][x] for x in range(256)]
    for y in range(ny - 9, ny + 4):                    # efface le filet déformé
        for x in range(32, 224):
            w[y][x] = base[x]
    for y in range(ny - 12, ny - 9):                   # au-dessus : seulement autour des poteaux (restes du filet à plat), pas les lignes de côté
        for x in list(range(x0n - 8, x0n + 5)) + list(range(x1n - 4, x1n + 9)):
            w[y][x] = base[x]
    for y in range(ny - 5, ny):
        for x in range(x0n, x1n + 1):
            w[y][x] = 3 if (x % 4 == vs or (y - ny + hs) % 2 == 0) else base[x]
    for x in range(x0n, x1n + 1):
        w[ny][x] = 3                                   # câble du bas
        w[ny - 7 + hs][x] = 2; w[ny - 6 + hs][x] = 2   # bande blanche
        if hs: w[ny - 7][x] = base[x]                  # (affaissée)
    for y in range(ny - 5, ny + 1):
        w[y][127] = 2; w[y][128] = 2; w[y][129] = 2    # sangle centrale (3 px : centrée sur la ligne médiane)
    for y in (ny + 1, ny + 2):                         # ombre portée
        for x in range(x0n + 2, x1n + 3):
            if (x + y) % 2 == 0 and (y == ny + 1 or x % 4 < 2):
                w[y][x] = 3
    for px in (x0n - 2, x1n):                          # poteaux, symétriques (juste à l'extérieur du filet)
        for y in range(ny - 11, ny + 2):
            for x in range(px, px + 3):
                w[y][x] = 3
        for y in range(ny - 10, ny + 1):
            w[y][px if px < 128 else px + 2] = 2       # reflet côté extérieur : poteaux en miroir
        for x in range(px, px + 3):
            w[ny - 11][x] = 2

# ola_row (extras.c) : bras levés = tuile + 4, et tuiles 5-8 (stade), 13-16 (club, salle)
assert sorted(set(crowd_idx)) == [5, 6, 7, 8] and all(c + 4 == h for c, h in zip(crowd_idx, cheer_idx))
assert sorted(set(crowdb_idx)) == [13, 14, 15, 16] and all(c + 4 == h for c, h in zip(crowdb_idx, cheerb_idx))
def persp_lines(w):
    """lignes verticales du court (côtés, médiane de service, marques
    centrales) redessinées en perspective, sans trou : l'échantillonnage du
    court à plat sautait parfois leur colonne d'un pixel au fond, où le court
    est rétréci"""
    verts = [(x, TOP_BASE, BOT_BASE) for x in (DBL_L, SGL_L, SGL_R, DBL_R)]
    verts += [(CENTER_X, TOP_SERV, BOT_SERV), (CENTER_X, TOP_BASE + 1, TOP_BASE + 3), (CENTER_X, BOT_BASE - 3, BOT_BASE - 1)]
    def lx(X, ty):
        sc = 1 / (1 + PERSP_A * persp_d(ty * 8 + 4))
        return int(round(128.5 + (X + 0.5 - 128.5) * sc - 0.5))
    # Au filet, chaque ligne doit ressortir là où elle entre : la rangée de
    # tuiles visible au-dessus (t - 2) et celle au-dessous (t + 1) du filet
    # (rangée t) prennent la même colonne. Sinon, la marche d'un pixel tombe
    # derrière le filet et la ligne paraît cassée. Au-dessus du filet,
    # l'escalier de la ligne est décalé d'une rangée, en remontant, jusqu'à
    # rejoindre sa place : chaque marche reste d'un pixel.
    ny = round(216 - PERSP_K * 0.5 / (1 + PERSP_A * 0.5))
    t = ny // 8
    fix = {}
    # (version 2.65 : plus de correction ; les lignes sont au pixel près, la
    # marche d'un pixel qui tombe derrière le filet est à sa place exacte,
    # les marches restent régulières de part et d'autre du filet)
    for (X, y0, y1) in (verts[:4] if PERSP_NETFIX else ()):
        b = lx(X, t + 1)
        if lx(X, t - 2) == b: continue
        m = {t: b, t - 1: b, t - 2: b}
        ty = t - 3
        while ty >= TOP_BASE // 8:
            n, prev = lx(X, ty), m[ty + 1]
            if abs(n - prev) <= 1:
                break                      # l'escalier a rejoint sa place
            m[ty] = prev + (1 if n > prev else -1)
            ty -= 1
        fix[X] = m
    for ys in range(32, 240):
        Y = persp_inv(128, ys + 0.5)[1]
        sc = 1 / (1 + PERSP_A * persp_d(ys + 0.5))
        for (X, y0, y1) in verts:
            if y0 <= Y < y1 + 1:
                xs = int(round(128.5 + (X + 0.5 - 128.5) * sc - 0.5))
                f = fix.get(X, {}).get(ys // 8)
                if f is not None and f != xs:
                    w[ys][xs] = w[ys][xs + (2 if f < xs else -2)]   # efface la ligne échantillonnée
                    xs = f
                w[ys][xs] = 2

KEEP = set(range(0x60)) | set(crowd_idx) | set(cheer_idx) | set(crowdb_idx) | set(cheerb_idx) | \
       set(crowd_idx3) | set(crowd_idx4) | set(SIGN_IDX) | set(SIGN2_IDX) | set(NET_IDX)
persp_rles, persp_tiles, persp_ps, persp_flags, persp_nets = [], [], [], [], []

# Tribunes en perspective : la rambarde suit l'inclinaison des lignes de côté
# (point X = 31 ou 224 projeté, échelle constante par rangée de tuiles, pas de
# 2 px) et les tribunes s'avancent jusqu'à elle. Les colonnes ajoutées
# reprennent le décor du lieu ; une colonne « bord » (fond du décor, rambarde,
# puis abords) ferme la tribune. Dans la moitié du fond (rangées 4 à 15), les
# spectateurs sont plus petits (environ 85 %).
SIZES = ('med', 'small', 'tiny')
SMALL = {fam: {sz: {v: [spectator(d, v, fam == 'B', sz) for d in range(DESIGNS)] for v in ('down', 'up', 'cheer')}
               for sz in SIZES} for fam in ('A', 'B')}
SMALL['R'] = {sz: {v: [rat(d, v, sz) for d in range(DESIGNS)] for v in ('down', 'up', 'cheer')} for sz in SIZES}   # (3.87) Ratodrome
# (3.77) stade en perspective : tribunes vues de côté, gradins parallèles à la
# rambarde. Chaque rangée de tuiles est décalée avec la rambarde (au pixel
# près) : le motif se répète tous les 4, 8 ou 16 px, et le jeu fabrique ses
# tuiles décalées (et retournées pour la tribune de droite) au chargement du
# court et pendant le match (stgen.s : rotation de chaque ligne de pixels),
# à partir d'un seul dessin par taille et par pose (st_bas : regard vers le
# bas, vers le haut, bras levés). Un groupe = une taille et un décalage :
# 1 à 4 tuiles (motif simple ou paire, gauche, droite). L'ola et le regard
# qui suit la balle redessinent les tuiles du groupe (extras.c, st_tick).
# Couleurs (palette 3) : 0 sièges, 1 noir, 2 peau, 3 blanc.
ST_TIERS = ((4, 0), (4, 1), (8, 2), (8, 3), (8, 4))    # (pas, taille), du fond au premier plan
ST_PER = (8, 8, 8, 8, 16)                            # période du motif (16 : paire de tuiles)
ST_VIEWS = ('down', 'up', 'cheer')
def st_tier(ty):
    return 0 if ty <= 7 else 1 if ty <= 11 else 2 if ty <= 16 else 3 if ty <= 22 else 4
def st_color(tier, d, v, view):
    """couleur du motif à la distance d de la rambarde (0 : le plus près), ligne v
    (3.77b : silhouettes de profil tournées vers le court : cheveux, visage
    avec un oeil, épaules et buste, une ligne vide sous chacun, dossier court)"""
    P, S = ST_TIERS[tier]
    d %= ST_PER[tier]
    u = d % P
    k = d // P
    if P == 4:                                         # au fond : deux spectateurs par case en hauteur
        r = v // 4; v %= 4
        shirt, hair = (3, 1)[(r + k) % 2], 1              # (3.77b : maillots clairs et noirs en damier, période de 8 px ; cheveux noirs)
        if u == 3: return 0                            # (3.77b : sans dossier : il passait au bleu dans les blocs en palette 2)
        if view == 'cheer' and u == 2 and v <= 1: return 2   # bras levé
        if S == 0:                                     # (densité qui croît régulièrement du fond au premier plan)
            if v == 0: return hair if u == 0 else 0
            if v == 1: return 2 if u <= 1 else 0
            if v == 2: return shirt if u <= 1 else 0
            return 0
        if v == 0: return hair if u <= 1 else 0
        if v == 1: return (2 if view == 'up' else 1) if u == 0 else 2 if u == 1 else 0
        if v == 2: return shirt if u <= 2 else 0
        return 0
    # 8 px : une tête, des épaules, un buste ; paire (16 px) : deux tenues
    hair, shirt = 1, (3, 1)[k]                       # (paire : maillot clair ou noir)
    if S == 4:
        img = ("_hhhh___",
               "fhhhhh__",
               "efffh___",
               "ffff____",
               "_sssss__",
               "assssss#",
               "assssss#",
               "_ssssss#")
    elif S == 3:
        img = ("_hhh____",
               "fhhhh___",
               "effh____",
               "fff_____",
               "_ssss___",
               "asssss_#",
               "_sssss_#",
               "_______#")
    else:
        img = ("________",
               "_hh_____",
               "fhhh____",
               "efh_____",
               "ssss____",
               "ssss___#",
               "ssss___#",
               "________")
    e = 3 if S == 2 else 2                             # ligne de l'oeil (regard vers le bas)
    up = {(e, 0): 'f', (e - 1, 0): 'e'}
    ch = {(r, 5): 'a' for r in range(0, e + 1)}        # bras levé derrière la tête
    c = img[v][u]
    if view == 'up' and (v, u) in up: c = up[(v, u)]
    if view == 'cheer' and (v, u) in ch: c = ch[(v, u)]
    return {'_': 0, 'h': hair, 'f': 2, 'e': 1, 's': shirt, 'a': 2, '#': 0}[c]
def st_pal(bx, by):
    """(3.77b) palette d'un bloc de tribune au stade en perspective : maillots
    blancs et noirs (3) ou rouges et bleus (2, palbank.c), au hasard (tirage
    fixe), mais deux blocs voisins coupés par un même spectateur prennent la
    même (jamais de spectateur coloré à moitié)"""
    if getattr(st_pal, 'map', None) is None:
        cells = persp_sides.stcells
        def px(x, y):
            ty, tx = y // 8, x // 8
            if (ty, tx) not in cells: return 0
            gid, role = cells[(ty, tx)]
            tr, off = ST_GROUPS[gid]
            m = 0
            for vw in ST_VIEWS:
                m |= st_gen(ST_BAS[(tr, vw)], off, role & 1, role >> 1)[y % 8][x % 8]
            return m
        blocks = {(tx // 2, ty // 2) for ty, tx in cells}
        par = {b: b for b in blocks}
        def find(b):
            while par[b] != b: b = par[b]
            return b
        for (bx_, by_) in blocks:
            if (bx_ + 1, by_) not in blocks: continue
            x = bx_ * 16 + 15
            if any(px(x, y) and px(x + 1, y) for y in range(by_ * 16, by_ * 16 + 16)):
                par[find((bx_, by_))] = find((bx_ + 1, by_))
        for b in blocks:                              # (implantation symétrique : un bloc et son reflet, même palette)
            mb = (15 - b[0], b[1])
            if mb in blocks: par[find(b)] = find(mb)
        rng = random.Random(377)
        col = {}
        st_pal.map = {}
        for b in sorted(blocks):
            r = find(b)
            if r not in col: col[r] = 2 if rng.random() < 0.5 else 3
            st_pal.map[b] = col[r]
    return st_pal.map.get((bx, by), 3)
def st_top_full(ty, side, xr, cs):
    """(3.77b) rangées du fond où le public va jusqu'à la rambarde : la case de
    la rambarde reçoit la suite du public (dessin fixe, rambarde exacte) ;
    pendant l'ola, ola_row (extras.c) y met la case de public fabriquée"""
    return ty <= 5                                    # (mêmes rangées des deux côtés : implantation symétrique)
def st_words(tier, view):
    """32 octets : plans 0 puis 1, lignes 0-7, mot de 16 bits (bit d = pixel à la distance d)"""
    out = bytearray()
    for p in (0, 1):
        for v in range(8):
            w = 0
            for d in range(16):
                if (st_color(tier, d, v, view) >> p) & 1: w |= 1 << d
            out += bytes((w & 255, w >> 8))
    return bytes(out)
def st_gen(words, off, j, mir):
    """tuile 8x8 comme la fabrique stgen.s : rotation de off px, octet j, miroir"""
    t = [[0] * 8 for _ in range(8)]
    for p in (0, 1):
        for v in range(8):
            w = words[p * 16 + v * 2] | (words[p * 16 + v * 2 + 1] << 8)
            w = ((w >> off) | (w << (16 - off))) & 0xFFFF
            b = (w >> (8 * j)) & 255
            for x in range(8):
                bit = (b >> x) & 1 if mir else (b >> (7 - x)) & 1
                t[v][x] |= bit << p
    return t
ST_BAS = {(tr, vw): st_words(tr, vw) for tr in range(5) for vw in ST_VIEWS}
def st_layout(cs):
    """[(ty, côté, taille, décalage, colonne du bord, inversion)] : rangées des deux tribunes"""
    out = []
    for side in (0, 1):
        for ty in range(4, 30):
            xr = persp_rail(ty, side)
            if side == cs and CHAIR_Y // 8 <= ty < CHAIR_Y // 8 + 4:
                xr = 31 if side == 0 else 225
            ce = xr // 8
            off = xr % 8 if side == 0 else 7 - xr % 8
            tr = st_tier(ty)
            out.append((ty, side, tr, off % ST_PER[tr] if ST_PER[tr] < 16 else off, ce, (ty * 5 + side * 2) % 3 == 0))
    return out
def st_roles(tr):
    return (0, 1, 2, 3) if ST_PER[tr] == 16 else (0, 2)          # bit 0 : octet j ; bit 1 : miroir (droite)
def st_cell(tr, off, m, side, flip):
    """rôle de la m-ième colonne depuis la rambarde"""
    j = (m + flip) % 2 if ST_PER[tr] == 16 else 0
    return j + 2 * side
def size_of_row(ty):
    """taille des spectateurs selon l'échelle de la rangée (perspective)"""
    sc = persp_row_scale(ty)
    if sc >= 0.965: return None          # premier plan : taille normale
    if sc >= 0.93: return 0              # 'med'
    if sc >= 0.895: return 1             # 'small'
    return 2                             # 'tiny' : foule lointaine
PERSP_FAM = {0: 'A', 1: 'B', 2: 'B', 5: 'B', 7: 'R'}   # lieux avec du public animé (3.76 : au stade, jeu A redessiné : spectateurs vus de côté, tournés vers le court, sur des gradins parallèles à la rambarde, palette 3 ; voir side_tile)
PERSP_NOTXT = {ord(c) for c in '"$&[\\]^#%();<='}   # signes jamais écrits pendant un match (vérifié ci-dessous)
def _persp_check_texts():
    """les signes de PERSP_NOTXT ne doivent apparaître dans aucun texte des
    modules du match (seuls les écrans de menu, qui rechargent la police, les
    emploient) : sinon leur tuile, prise par une ligne du court, s'afficherait"""
    import glob, re as _re
    menus = {'screens.c', 'menuart.c', 'manual.c', 'comp.c', 'intro.c', 'credits.c', 'podium.c', 'teaser.c', 'pick.c', 'album.c', 'creator.c', 'career.c', 'palm.c', 'seatxt.c', 'tipsa.c', 'tipsb.c', 'tipsc.c'}   # (3.96 : astuces de l'écran de présentation, séparées par \0 ; 3.94c : seatxt.c, lignes de la saison à l'écran de fin de compétition ; 3.93 : palmarès, palm.c ; 3.40 : album.c, vitrine du palmarès ; 3.90 : créateur de joueur, page TON JOUEUR)
    for f in glob.glob(os.path.join(ROOT, 'src', '*.c')):
        b = os.path.basename(f)
        if b in menus or b.startswith('assets') or b == 'music_data.c': continue
        t = _re.sub(r'/\*.*?\*/', '', open(f, encoding='utf-8', errors='replace').read(), flags=_re.S)
        t = _re.sub(r'__asm__\(.*?\);', '', t)          # assembleur intégré (pas du texte)
        for m in _re.finditer(r'"((?:[^"\\\n]|\\.)*)"|\'(.)\'', t):
            bad = {c for c in (m.group(1) or m.group(2) or '') if ord(c) in PERSP_NOTXT}
            if bad: sys.exit('perspective : %s utilise %r pendant le match (PERSP_NOTXT)' % (b, ''.join(sorted(bad))))
_persp_check_texts()

def persp_row_scale(ty):
    return 1 / (1 + PERSP_A * persp_d(ty * 8 + 4))
PERSP_STEP = 1
PERSP_TOP = False             # (3.77b) stade : rangée 4 alignée sur la 5 (cases de la rambarde identiques : place pour leurs dessins debout)
def persp_rail(ty, side):
    if PERSP_TOP and ty == 4: ty = 5
    sc = persp_row_scale(ty)
    x = 128 + ((31 if side == 0 else 225) - 128) * sc   # (symétrique autour de la colonne 128)
    if PERSP_STEP == 1:
        return round(x)
    return 2 * round(x / 2) + (1 if side == 0 else 0)   # gauche : impair (31, 33...) ; droite : pair

ST_GROUPS = sorted({(tr, off) for cs in (0, 1) for _, _, tr, off, _, _ in st_layout(cs)})
assert len(ST_GROUPS) <= 26, ('stade en perspective : trop de groupes', len(ST_GROUPS))   # (extras.c : st_map)

def tile_at(bmp, ty, tx):
    return [list(bmp[ty * 8 + y][tx * 8:tx * 8 + 8]) for y in range(8)]

HALL_NB = {}                  # (2.79) salle en perspective : colonnes de public par rangée (côté, rangée)
HALL_CW = {}                  # (3.04) salle en perspective : colonnes de gradins ajoutées (côté, rangée)
def hall_nins(ty, side):
    xr = persp_rail(ty, side)
    if side == CS and CHAIR_Y // 8 <= ty < CHAIR_Y // 8 + 4:
        xr = 31 if side == 0 else 225
    ce = xr // 8
    return (ce - 3) if side == 0 else (28 - ce)
HALL_BAND = (4, 5, 10, 11, 16, 17, 24, 25)   # (2.79) salle en perspective : rangées des bandeaux lumineux, environ tous les 4 rangs (paires alignées sur les blocs ; pas de drapeau)
# bandeau lumineux (palette 2 de la salle : 1 gris, 2 vert, 3 noir) : cadre
# gris, écrans verts séparés par un trait noir ; moitiés haute et basse
BAND_T = [[1] * 8, [1] * 8] + [[2] * 7 + [3] for _ in range(6)]
BAND_B = [[2] * 7 + [3] for _ in range(6)] + [[1] * 8, [3] * 8]
def persp_sides(e, bmp, w):
    """Écrit dans w (image perspective) les tribunes des deux côtés.
    Renvoie {(ty, tx): palette} pour les blocs d'attributs à corriger."""
    fam = PERSP_FAM.get(e)
    rng = random.Random(100 + e)
    if CS == 0: persp_sides.rst = {}; persp_sides.stcells = {}; persp_sides.stedge = {}
    for side in (0, 1):
        for ty in range(4, 30):
            # (3.47) chaise à droite : même tirage du public, rangée par rangée, que le court de base
            if CS == 0: persp_sides.rst[(side, ty)] = rng.getstate()
            else: rng.setstate(persp_sides.rst[(side, ty)])
            xr = persp_rail(ty, side)
            if side == CS and CHAIR_Y // 8 <= ty < CHAIR_Y // 8 + 4:
                xr = 31 if side == 0 else 225             # chaise d'arbitre devant la tribune
            ce = xr // 8                                  # colonne du bord
            nins = (ce - 3) if side == 0 else (28 - ce)  # colonnes ajoutées
            outer = [tile_at(bmp, ty, (o if side == 0 else 31 - o)) for o in range(4)]
            # (2.79) salle : comme à plat, gradins au bord de l'écran, mur gris et
            # panneaux verts (en 2.76-2.78, du public sur toute la tribune : elle
            # ressemblait au stade en perspective)
            crowd_row = (e == 0) or (e == 1 and ty in CLUB_ROWS) or (e == 5 and ty in CASTLE_ROWS)
            # fond du décor (colonne du bord et colonnes ajoutées sans public)
            def filler(x, y):
                if e == 7:                                       # (3.87) Ratodrome : le canal s'élargit
                    return rato_water(x, y)
                if e == 0: return 0                              # (3.76 : abords, palette 3)
                if e in (1, 5) and crowd_row: return 0
                if e == 2: return 1                              # salle : allée sombre le long de la rambarde (2.79 : le public va jusqu'à elle)
                if e == 1: return 1 if (((x % 8) * 7 + (y % 8) * 3) % 11) else 2
                if e == 5:
                    ry = y % 8; off = 0 if ry < 4 else 4
                    return 2 if (ry % 4 == 3 or (x + off) % 8 == 7) else 1
                return 1                                  # salle (mur), club nudiste (herbe), Margaux
            def ext(k):
                col = 3 + k                               # colonne « virtuelle » du décor à plat
                if e == 0:
                    rng.randrange(6)                          # (même tirage qu'avant pour la suite)
                    return None
                if e == 2:                                # salle : gradins prolongés (côté extérieur)
                    return [r[:] for r in CROWDB[(ty * 5 + col * 2 + side) % 6]]
                if e in (1, 5) and crowd_row:
                    return [r[:] for r in CROWDB[(ty * 3 + col + side) % 6]]
                if e == 4:
                    kk = (ty + col * 3 + side * 3) % 6
                    if kk % 2 == 0:
                        return [r[:] for r in GIRLY[kk // 2]]
                return [[filler(x, y) for x in range(8)] for y in range(8)]
            # (2.76) salle : comme le stade, le public remplit l'espace jusqu'à la
            # rambarde (avant : gradins au bord de l'écran, mur élargi vers le
            # court, et un bloc tronqué en bas à droite)
            ia = 3
            shift = (not crowd_row and e not in (4, 7))   # décor sans public : glissé vers le court (3.87 : sauf au Ratodrome)
            hall = (e == 2)                               # (3.04 : tribune pleine jusqu'à la rambarde, comme au stade, traversée de bandeaux lumineux ; en 2.98-3.03 : comme à plat)
            if hall:
                # (2.79) salle : du public sur toute la tribune, du bord de
                # l'écran à la rambarde (petits spectateurs vers le fond, comme
                # au stade), traversée par des bandeaux lumineux horizontaux
                # (panneaux verts sur cadre gris) aux rangées HALL_BAND, où ne
                # passe aucun drapeau des supporters
                n_ = 3 + max(nins, 0)
                HALL_NB[(side, ty)] = n_
                if ty in HALL_BAND:
                    seq = [[r[:] for r in (BAND_T if ty % 2 == 0 else BAND_B)] for _ in range(n_)]
                else:
                    seq = [[r[:] for r in CROWDB[(ty * 5 + k * 2 + side) % 6]] for k in range(n_)]
            elif shift and nins == 0 and xr == (31 if side == 0 else 225):
                seq = outer[:]                            # comme à plat
                nins = -1
            elif shift and nins >= 1:
                # le décor à plat entier (arbres, bannières, torches, spectateurs
                # du club nudiste) glisse vers le court ; du fond est ajouté
                # côté écran, la rambarde d'origine devient du fond
                last = [r[:] for r in outer[3]]
                for rx in ((7,) if side == 0 else (0, 1)):   # (à droite : abords en x 224, rambarde en 225)
                    for y in range(8):
                        last[y][rx] = filler((3 * 8 + rx) if side == 0 else (224 + rx), ty * 8 + y)
                fill = [[[filler(x, y) for x in range(8)] for y in range(8)] for _ in range(nins - 1)]
                if e == 2:
                    # salle : les gradins restent au bord de l'écran (palette 3,
                    # bloc de colonnes 0-1) ; le mur s'élargit avant les panneaux
                    # (3.04) comme à plat (gradins, mur gris, panneaux), mais
                    # le public s'élargit vers le fond comme les tribunes :
                    # colonnes de gradins ajoutées côté écran, par paires
                    # (blocs d'attributs de 16 px : public en palette 3,
                    # panneaux en palette 2), le mur comble jusqu'à la rambarde
                    nb = min(hall_nins(ty & ~1, side), hall_nins(ty | 1, side))
                    cw = min(2 * ((nb - 1) // 2) if nb >= 1 else 0, nins - 1)
                    HALL_CW[(side, ty)] = cw
                    seq = [ext(k) for k in range(cw)] + outer[:3] + [last] + fill[:nins - 1 - cw]
                else:
                    seq = fill + outer[:3] + [last]
            elif e == 2:
                # (2.76) salle : spectateurs sur toute la tribune, du bord de
                # l'écran à la rambarde, comme au stade (palette 3)
                seq = outer[:3 + nins]                    # (2.98 : comme à plat, le bord de la rambarde coupe le panneau)
            else:
                seq = outer[:ia] + [ext(k) for k in range(nins)] + outer[ia:3]
            if e == 7:                                    # (3.87) Ratodrome : quai (et ses rats) au bord de l'écran, canal jusqu'à la rambarde
                k_ = 3 + nins
                water = [[filler(x + 8 * k_, ty * 8 + y) for x in range(8)] for y in range(8)]
                seq = outer[:min(k_, 2)] + ([outer[2]] if k_ >= 3 else []) + [[r[:] for r in water] for _ in range(max(0, k_ - 3))]
                nins = max(nins, 0)
            if e == 0:                                    # (3.77) stade : tuiles fabriquées par le jeu (st_layout)
                tr = st_tier(ty)
                off = (xr % 8 if side == 0 else 7 - xr % 8)
                off = off % ST_PER[tr] if ST_PER[tr] < 16 else off
                off_st = off
                flip = (ty * 5 + side * 2) % 3 == 0
                n_ = ce if side == 0 else 31 - ce
                seq = []
                for o in range(n_):
                    m = (ce - 1 - o) if side == 0 else (30 - o - ce)
                    role = st_cell(tr, off, m, side, flip)
                    seq.append(st_gen(ST_BAS[(tr, 'down')], off, role & 1, role >> 1))
                    if CS == 0: persp_sides.stcells[(ty, o if side == 0 else 31 - o)] = (ST_GROUPS.index((tr, off)), role)
            edge = [[0] * 8 for _ in range(8)]
            off = xr - ce * 8
            # (2.98) salle, rambarde dans la colonne du panneau (aucune colonne
            # ajoutée) : le bord garde la moitié du panneau, sans encoche
            hall_half = None
            if hall and ty in HALL_BAND:                  # (3.04) bandeau lumineux : prolongé jusqu'à la rambarde (le bord n'est plus un carré gris)
                hall_half = [r[:] for r in (BAND_T if ty % 2 == 0 else BAND_B)]
            elif e == 2 and not hall and -3 <= nins <= 0 and not crowd_row:   # (en bas, rambarde plus à l'extérieur : le panneau est coupé net par la rambarde)
                hall_half = [r[:] for r in outer[3 + nins]]
                if nins == 0:
                    for rx in ((7,) if side == 0 else (0, 1)):
                        for y in range(8):
                            hall_half[y][rx] = filler((3 * 8 + rx) if side == 0 else (224 + rx), ty * 8 + y)
            if hall and hall_half is None and side == CS and CHAIR_Y // 8 <= ty < CHAIR_Y // 8 + 4:
                # (3.70) salle, rangées de la chaise : la rambarde recule d'une
                # colonne ; celle-ci garde le public (l'allée sombre y faisait
                # un trou noir derrière la chaise)
                hall_half = [r[:] for r in CROWDB[(ty * 5 + ce * 2 + side) % 6]]
            for y in range(8):
                for x in range(8):
                    X = ce * 8 + x
                    inside = x < off if side == 0 else x > off
                    if x == off:
                        v = 2 if e == 0 else 1 if e == 7 else 3                    # (3.77b : stade, rambarde beige clair, couleur 2 des palettes 2 et 3 : le public peut prendre l'une ou l'autre partout)
                                                                  # (3.70 : club nudiste aussi en trait plein ; le pointillé hachait le bord de l'herbe)
                    elif inside:
                        v = hall_half[y][x] if hall_half else filler(X, ty * 8 + y)
                    else:
                        v = 0
                    edge[y][x] = v
            if e == 0 and st_top_full(ty, side, xr, CS):
                # (3.77b) haut de la tribune : suite du public jusqu'à la rambarde
                role = st_cell(tr, off_st, -1, side, flip)
                up_ = [r[:] for r in edge]                # (debout pour l'ola : bras levés, rambarde gardée)
                for y in range(8):
                    for x in range(8):
                        if (x < off) if side == 0 else (x > off):
                            edge[y][x] = st_color(tr, (off - 1 - x) if side == 0 else (x - off - 1), y, 'down')
                            up_[y][x] = st_color(tr, (off - 1 - x) if side == 0 else (x - off - 1), y, 'cheer')
                if CS == 0: persp_sides.stedge[(ty, side)] = (ce, up_)
            if nins != -1:
                seq.append(edge)
            sz = size_of_row(ty)
            if fam and sz is not None and e != 0:         # plus petits vers le fond (stade : déjà fait, stand_tile)
                big = CROWD if fam == 'A' else CROWDB
                keys = [tkey(t) for t in big]
                for i, t in enumerate(seq):
                    if tkey(t) in keys:
                        seq[i] = [r[:] for r in SMALL[fam][SIZES[sz]]['down'][ORDER[keys.index(tkey(t))]]]
            for o, t in enumerate(seq):
                tx = o if side == 0 else 31 - o
                for y in range(8):
                    w[ty * 8 + y][tx * 8:tx * 8 + 8] = t[y]
    # blocs d'attributs des colonnes 4-5 et 26-27 : palette de la tribune là
    # où elle s'avance (jamais de surface de jeu dans ces blocs)
    fix = {}
    for by in range(2, 15):
        for side, bxo, bxi in ((0, 1, 2), (1, 14, 13)):
            if side == CS and bxi == chair_x() // 16 and CHAIR_Y // 16 <= by < CHAIR_Y // 16 + 2:
                continue
            reach = False
            for ty in (by * 2, by * 2 + 1):
                if ty < 4: continue
                xr = persp_rail(ty, side)
                if (side == 0 and xr >= 32) or (side == 1 and xr <= 223):
                    reach = True
            if reach:
                # aucun pixel de la surface de jeu dans ce bloc
                for y in range(by * 16, by * 16 + 16):
                    sc = 1 / (1 + PERSP_A * persp_d(y))
                    xe = 128 + ((DBL_L - 6 if side == 0 else DBL_R + 6) - 128) * sc
                    assert (xe > bxi * 16 + 15) if side == 0 else (xe < bxi * 16), ('tribune et court dans un même bloc', e, by)
                fix[(bxi, by)] = st_pal(bxi, by) if e == 0 else court_attr(bxo, by, e)   # (3.76 : stade, palette 3)
    # (salle, 2.79) : public en palette 3, bandeaux lumineux en palette 2,
    # sur tous les blocs de la tribune (jamais de surface de jeu dedans)
    if e == 0:   # (3.76) stade : toute la tribune en palette 3 (spectateurs vus de côté)
        for by in range(2, 15):
            for bx in (0, 1, 14, 15):
                if (bx, by) in fix: continue
                if bx == chair_x() // 16 and CHAIR_Y // 16 <= by < CHAIR_Y // 16 + 2: continue   # (chaise : palette 3 aussi)
                fix[(bx, by)] = st_pal(bx, by)   # (3.77b : en damier, maillots blancs (palette 3) ou de couleur (palette 2 au stade en perspective, palbank.c))
    if e == 2:   # (tribune pleine : public en palette 3, bandeaux en palette 2)
        for by in range(2, 15):
            for side in (0, 1):
                n_ = max(HALL_NB.get((side, t), 0) for t in (by * 2, by * 2 + 1))
                for k in range(4):
                    bx = k if side == 0 else 15 - k
                    if side == CS and bx == chair_x() // 16 and CHAIR_Y // 16 <= by < CHAIR_Y // 16 + 2:
                        continue
                    if k * 2 > n_:
                        continue
                    ok = True
                    for y in range(by * 16, by * 16 + 16):
                        sc = 1 / (1 + PERSP_A * persp_d(y))
                        xe = 128 + ((DBL_L - 6 if side == 0 else DBL_R + 6) - 128) * sc
                        if (side == 0 and xe <= bx * 16 + 15) or (side == 1 and xe >= bx * 16):
                            ok = False
                    if ok:
                        fix[(bx, by)] = 2 if by * 2 in HALL_BAND else 3
    return fix

def persp_image(e):
    global PERSP_TOP
    PERSP_TOP = (e == 0)
    bmp = draw_court(e)
    w = [row[:] for row in bmp]
    for ys in range(32, 240):
        for xs in range(32, 224):
            X, Y = persp_inv(xs + 0.5, ys + 0.5)
            X, Y = int(X), int(min(239, max(32, Y)))
            if chair_x() <= X < chair_x() + 16 and CHAIR_Y <= Y < CHAIR_Y + 32:
                Y = CHAIR_Y - 1                           # sous la chaise d'arbitre (redessinée à sa place) : les abords
                                                          # (rangée juste au-dessus) ; sinon ses pixels, échantillonnés,
                                                          # laissaient une bande à côté d'elle, contre le poteau du filet
            w[ys][xs] = bmp[Y][X] if 32 <= X < 224 else 0     # au-delà : abords (couleur de fond)
    persp_lines(w)
    persp_net(w)
    fix = persp_sides(e, bmp, w)
    chair_put(w)                                          # chaise d'arbitre : à sa place
    return w, fix

def persp_build(e):
    w, fix = persp_image(e)
    persp_build.w = w
    nt = bytearray(court_nts[e])
    for (bx, by), pal in fix.items():
        set_attr(nt, bx * 2, by * 2, pal)
    # tuiles du décor final : connues (déjà en table), ou nouvelles. Les tuiles
    # du court à plat absentes du décor final sont libres pendant le match.
    tiles = {}
    for ty in range(4, 30):
        for tx in range(32):
            tiles[(ty, tx)] = tile_at(w, ty, tx)
    known = {tkey(bg_tiles[k]): k for k in range(256) if bg_tiles[k] is not None}
    final_known = {known[tkey(t)] for t in tiles.values() if tkey(t) in known}
    ref = set(nt[:128]) | final_known
    flags = 0
    if e in PERSP_FAM:
        # (version 2.64) seules les tuiles vraiment affichées pendant le match
        # sont gardées : tuile 0 (vide) ; les blocs pleins 1 à 3 (cadres des menus)
        # et la 4 (ancienne flèche des menus) ne servent pas pendant le match, sauf
        # s'ils sont dans le décor du court ; police
        # (sauf les signes absents de tous les textes), filet, décor, « bras
        # levés » de l'ola (tuile + 4) ; les panneaux et les spectateurs de la
        # vue à plat absents de ce court sont libres, et le jeu ne les charge
        # plus (persp_flags : bit 0 panneaux 1, bit 1 panneaux 2, bit 2
        # spectateurs du stade, bit 3 spectateurs du club et de la salle)
        keep = {0} | (set(range(0x20, 0x60)) - PERSP_NOTXT) | set(NET_IDX) | ref
        keep |= {t + 4 for t in ref if 5 <= t <= 8 or 13 <= t <= 16}
        for bit, grp in enumerate((SIGN_IDX, SIGN2_IDX, crowd_idx, crowdb_idx)):
            if set(grp) & ref: keep |= set(grp)
            else: flags |= 1 << bit
    else:
        keep = KEEP | ref
    persp_build.flags = flags
    persp_build.tiles = tiles
    persp_build.keep = keep
    persp_build.known = known
    cand = [k for k in range(256) if k not in keep]
    new = {}
    fam = PERSP_FAM.get(e)
    ps = []
    persp_build.st = {}
    if e == 0:
        # (3.77) stade : une place par tuile de groupe (dessin fabriqué par le jeu)
        for g, (tr, off) in enumerate(ST_GROUPS):
            for r in st_roles(tr):
                if not cand: raise OverflowError
                k = cand.pop(0)
                persp_build.st[(g, r)] = k
                t = st_gen(ST_BAS[(tr, 'down')], off, r & 1, r >> 1)
                if tkey(t) not in new: new[tkey(t)] = (k, [list(x) for x in t])
    elif fam:
        # petits spectateurs : 4 dessins distincts à 4 places consécutives, et
        # leurs « bras levés » aux 4 suivantes (ola_row : t + 4, comme pour
        # crowd_idx / cheer_idx)
        # 3 tailles x (4 dessins, puis leurs 4 « bras levés ») à 24 places
        # consécutives : ola_row lève une tuile en lui ajoutant 4
        base = next((i for i in cand if all(i + j in cand for j in range(24))), None)
        if base is None: raise OverflowError
        for j in range(24):
            cand.remove(base + j)
        for si, sz in enumerate(SIZES):
            ds = SMALL[fam][sz]
            assert len({tkey(t) for t in ds['down']}) == 4 and len({tkey(t) for t in ds['cheer']}) == 4, (fam, sz)
            for d in range(4):
                new[tkey(ds['down'][d])] = (base + si * 8 + d, [list(x) for x in ds['down'][d]])
                new[tkey(ds['cheer'][d])] = (base + si * 8 + 4 + d, [list(x) for x in ds['cheer'][d]])
        ps = [base] + [0] * 11
    for (ty, tx), t in tiles.items():
        k = tkey(t)
        if e == 0 and (ty, tx) in persp_sides.stcells:
            nt[ty * 32 + tx] = persp_build.st[persp_sides.stcells[(ty, tx)]]
        elif k in known and known[k] in keep:
            nt[ty * 32 + tx] = known[k]
        else:
            if k not in new:
                if not cand: raise OverflowError
                new[k] = (cand.pop(0), [list(r) for r in t])
            nt[ty * 32 + tx] = new[k][0]
    # filet qui tremble (version 2.68) : chaque tuile de l'écran dont le
    # dessin change quand le filet est secoué (bande, mailles, croisements des
    # lignes, sangle, bords), si toutes ses places à l'écran changent de la
    # même façon ; net_tick (pnet_tick, banque 15) échange leurs dessins
    ws = [row[:] for row in w]
    persp_net(ws, True)
    alt = {}
    for ty in range(4, 30):
        for tx in range(32):
            alt.setdefault(nt[ty * 32 + tx], set()).add(tkey(tile_at(ws, ty, tx)))
    persp_build.net = []
    for t, v in sorted(alt.items()):
        if len(v) != 1: continue                       # (dessin secoué différent selon la place : immobile)
        shk = [list(r) for r in next(iter(v))]
        ty, tx = next((y, x) for y in range(4, 30) for x in range(32) if nt[y * 32 + x] == t)
        norm = tile_at(w, ty, tx)
        if tkey(norm) != tkey(shk): persp_build.net.append((t, norm, shk))
    assert 8 <= len(persp_build.net) <= 24, ('filet secoué', e, len(persp_build.net))
    return nt, new, ps, cand

RAIN_ROWS = (7, 9, 11, 13, 16, 18, 20, 22, 24, 26, 28)   # (3.41) rangées du rouleau (rain3.c : 2p + 1 en haut, 2p en bas)
persp_edges = []
ump_persp = []
CHAIR_BLKS = [(bx, by) for bx in (CHAIR_X // 16, (256 - CHAIR_X - 16) // 16) for by in (CHAIR_Y // 16, CHAIR_Y // 16 + 1)]
def ump_variant(e, nt, new, cand, st0):
    """(3.47) perspective, chaise à droite : [(adresse, tuile ou attribut)],
    tuiles nouvelles [(place, dessin)] prises dans cand"""
    global CS, HALL_NB, HALL_CW
    st, hn, hc = random.getstate(), dict(HALL_NB), dict(HALL_CW)
    random.setstate(st0)                                  # (même public que le court de base)
    CS = 1
    try:
        w1, fix1 = persp_image(e)
        at1 = bytearray(court_nts[e])
        for bx, by in CHAIR_BLKS:
            set_attr(at1, bx * 2, by * 2, court_attr(bx, by, e))
    finally:
        CS = 0
        random.setstate(st); HALL_NB, HALL_CW = hn, hc
    for (bx, by), pal in fix1.items():
        set_attr(at1, bx * 2, by * 2, pal)
    known, keep, base = persp_build.known, persp_build.keep, persp_build.tiles
    # tuiles qui changent ; dessins nouveaux : d'abord aux places des tuiles
    # de la chaise de gauche, plus affichées (chargées seulement avec la
    # chaise à droite : reuse), puis aux places libres (toujours chargées :
    # extra ; jamais $FD-$FF, prises par le bandeau du score, highlight.c)
    chg, need = [], {}
    for ty in range(4, 30):
        for tx in range(32):
            t = tile_at(w1, ty, tx)
            k = tkey(t)
            if k == tkey(base[(ty, tx)]): continue
            assert 12 <= ty < 20, ('chaise à droite : tuile changée loin de la chaise', e, ty, tx)
            chg.append((ty * 32 + tx, k))
            if not (k in known and known[k] in keep) and k not in new: need[k] = [list(r) for r in t]
    cells = {ty * 32 + tx for ty in range(CHAIR_Y // 8, CHAIR_Y // 8 + 4) for tx in (CHAIR_X // 8, CHAIR_X // 8 + 1)}
    after = {a: v for a, v in ((a, nt[a]) for a in range(128, 960))}
    for a, k in chg:
        after[a] = None
    used = {v for v in after.values() if v is not None} | {(known[k] if k in known and known[k] in keep else new[k][0]) for _, k in chg if k not in need}
    used |= {t for t, _, _ in persp_build.net}
    free = sorted({nt[a] for a in cells} - used - {0})
    reuse, extra, slot = {}, {}, {}
    for k, t in need.items():
        if free: slot[k] = free.pop(0); reuse[k] = (slot[k], t)
        else:
            while cand and cand[0] >= 0xFD: cand.pop(0)
            c = [x for x in cand if x < 0xFD]
            if not c: raise OverflowError
            cand.remove(c[0]); slot[k] = c[0]; extra[k] = (c[0], t)
    out = []
    for a, k in chg:
        out.append((a, slot[k] if k in slot else (known[k] if k in known and known[k] in keep else new[k][0])))
    for i in range(960, 1024):
        if at1[i] != nt[i]: out.append((i, at1[i]))
    return out, sorted(extra.values()), sorted(reuse.values())
for e in (0, 1, 2, 3, 4, 5, 7):                       # (3.87 : 7, le Ratodrome ; 6, le parc, reprend le club)
    if e == 7:
        for _l in (persp_rles, persp_tiles, ump_persp, persp_ps, persp_flags, persp_nets, persp_edges): _l.append(_l[1])
    for PERSP_STEP in (1, 2):                             # rambarde au pixel près si la place suffit
        try:
            _st0 = random.getstate()
            nt, new, ps, cand = persp_build(e)
            upatch, uextra, ureuse = ump_variant(e, nt, new, cand, _st0)
            _upt = {}
            if e == 0:                                    # (3.77b) cases de la rambarde debout (ola) : dessins fixes
                _all = {tkey(t): v for v, t in list(new.values()) + uextra + ureuse}
                for ty in (4, 5):
                    for sd in (0, 1):
                        k_ = tkey(persp_sides.stedge[(ty, sd)][1])
                        if k_ in _upt: continue
                        if k_ in _all: _upt[k_] = (_all[k_], None); continue
                        c_ = [x for x in cand if x < 0xFD]
                        if not c_: raise OverflowError
                        cand.remove(c_[0]); _upt[k_] = (c_[0], [list(r) for r in persp_sides.stedge[(ty, sd)][1]])
            break
        except OverflowError:
            continue
    else:
        sys.exit('perspective : plus de place pour les tuiles (lieu %d)' % e)
    print('perspective, lieu %d : %d tuiles nouvelles, %d places restantes, rambarde au pas de %d px, tuiles libérées %d' % (e, len(new), len(cand), PERSP_STEP, persp_build.flags))
    persp_rles.append(bytes(nt))   # (RLE à l'écriture)
    _rt = set(persp_build.st.values())                    # (3.77 : stade, dessins fabriqués par le jeu)
    persp_tiles.append(sorted([v for v in new.values() if v[0] not in _rt] + uextra + [v for v in _upt.values() if v[1] is not None]))
    if e == 0:
        ST_SLOTS = dict(persp_build.st)
        # (3.77b) cases de la rambarde des rangées du fond : colonne, dessin fixe, case fabriquée (ola_row)
        _ed = []
        for ty in (4, 5):
            for sd in (0, 1):
                c_, up_ = persp_sides.stedge[(ty, sd)]
                assert ty * 32 + c_ < 256
                _ed += [ty * 32 + c_, nt[ty * 32 + c_], _upt[tkey(up_)][0]]
        with open(os.path.join(ROOT, 'src', 'st_edge.inc'), 'w') as f_:
            f_.write('; Fichier généré par tools/gen_assets.py — ne pas modifier.\n'
                     '; (3.77b) cases de la rambarde, rangées 4 et 5, gauche puis droite :\n'
                     '; adresse ($20xx), dessin assis, dessin debout (bras levés, rambarde gardée)\n'
                     'st_edge: .byte ' + ', '.join('$%02X' % v for v in _ed) + '\n')
        print('stade en perspective : %d groupes, %d tuiles fabriquées, %d places restantes' % (len(ST_GROUPS), len(_rt), len(cand)))
    ump_persp.append((upatch, ureuse))
    print('perspective, lieu %d, chaise à droite : %d changements, %d tuiles nouvelles, %d aux places de la chaise de gauche' % (e, len(upatch), len(uextra), len(ureuse)))
    persp_ps.append(ps if ps else [0] * 12)
    persp_flags.append(persp_build.flags)
    persp_nets.append(persp_build.net)
    # (3.41) pluie, perspective : bouts du rouleau jusqu'aux bords en biais.
    # Pour chaque rangée du rouleau, depuis le milieu (colonnes 15 et 16) vers
    # chaque bord : tuiles de la palette du court (0, celle que la toile
    # recouvre) qui ne sont pas vides ; arrêt après une tuile en partie hors
    # du court (bord en biais). Première et dernière colonne, puis le masque
    # (pixels non nuls) de chaque tuile de bord, 0 si elle est pleine
    _ed = bytearray()
    for y in RAIN_ROWS:
        ends, masks = [], []
        for x0, d in ((15, -1), (16, 1)):
            x, mk = x0 - d, [0] * 8
            while 0 <= x + d < 32:
                nx = x + d
                if (nt[0x3C0 + (y >> 2) * 8 + (nx >> 2)] >> (((y & 2) << 1) | (nx & 2))) & 3: break
                t = persp_build.tiles[(y, nx)]
                m = [sum(0x80 >> i for i in range(8) if t[r][i]) for r in range(8)]
                if not any(m): break
                x = nx
                if all(v == 0xFF for v in m): continue
                mk = m
                break
            ends.append(x); masks += mk
        assert ends[1] > ends[0] + 8, ('rouleau', e, y, ends)
        _ed += bytes(ends) + bytes(masks)
    persp_edges.append(bytes(_ed))
proj_tab = bytearray(512)
for Y in range(256):
    d = (216 - Y) / 168
    sc = 1 / (1 + PERSP_A * d)
    proj_tab[Y] = max(0, min(255, round(216 - PERSP_K * d * sc)))
    m = max(-19, min(19, round(sc * 128) - 128))     # échelle x 128 - 128
    # octet tassé pour _pscale : bits 5-7 = (|m| x 32) & $E0, bits 0-1 = |m| / 8
    # (page de la table des produits), bit 2 = signe de m
    proj_tab[256 + Y] = ((abs(m) * 32) & 0xE0) | (abs(m) >> 3) | (4 if m < 0 else 0)
# table de produits : round(v x |m| / 128) pour v = 8 k + 4 (k 0..31) et |m| 0..19 ;
# _pscale y lit la correction au lieu de multiplier (erreur au plus 1 px)
mul_tab = bytearray(20 * 32)
for m in range(20):
    for k in range(32):
        mul_tab[m * 32 + k] = round((k * 8 + 4) * m / 128)
print('perspective : tuiles nouvelles par lieu', [len(t) for t in persp_tiles])

# --------------------------------------------------------------------------
# Sorties
# --------------------------------------------------------------------------
chr_data = bytearray()
for t in bg_tiles:
    chr_data += encode_tile(t if t is not None else blank())
for t in spr_tiles:
    chr_data += encode_tile(t if t is not None else blank())
assert len(chr_data) == 8192
os.makedirs(os.path.join(ROOT, 'assets'), exist_ok=True)
with open(os.path.join(ROOT, 'assets', 'tiles.chr'), 'wb') as f:
    f.write(chr_data)

def rle(data):
    """RLE simple : <octet> ou <MARK, octet, compte>. MARK = octet absent."""
    used = set(data)
    mark = next(i for i in range(256) if i not in used)
    out = bytearray([mark])
    i = 0
    while i < len(data):
        j = i
        while j < len(data) and data[j] == data[i] and j - i < 255:
            j += 1
        n = j - i
        if n >= 3:
            out += bytes([mark, data[i], n])
        else:
            out += data[i:j]
        i = j
    out += bytes([mark, 0, 0])  # MARK, valeur, compte 0 = fin
    return bytes(out)

def c_array(name, data):
    s = 'const unsigned char %s[%d] = {\n' % (name, len(data))
    for i in range(0, len(data), 16):
        s += '  ' + ','.join('0x%02X' % b for b in data[i:i+16]) + ',\n'
    return s + '};\n'

# (4.01) plans des courts en LZB (tools/lzv.py, bank_unlz) : environ 2 Ko de
# moins que le RLE en banque 12 (et 344 octets en banque 25)
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lzv
court_rles = [bytes(lzv.encode(bytes(n))) for n in court_nts]

src = ['/* Fichier généré par tools/gen_assets.py — ne pas modifier. */',
       '#include "assets.h"', '']
logo = []
for ch in LOGO:
    if ch == ' ':
        logo += [0, 0, 0, 0]
    else:
        logo += logo_tiles[ch]
src.append('#pragma rodata-name(push, "RODATA1")   /* (3.29) logo : une copie par banque qui le lit (écrans, banque 1 ; générique, banque 7) : place en banque fixe */\n')
src.append(c_array('logo_tiles', bytes(logo)))
src.append('#pragma rodata-name(pop)\n#pragma rodata-name(push, "RODATA7")\n')
src.append('#pragma rodata-name(pop)\n')
src.append('#pragma rodata-name(push, "RODATA1")   /* (3.29) lu seulement par screens.c (banque 1) : place en banque fixe */\n')
src.append(c_array('bigball_tiles', bytes(ball_tiles)))
src.append('#pragma rodata-name(pop)\n')
src.append(c_array('person_map_m', bytes(person_map[:2 * NPOSE * 3])))
src.append(c_array('person_map_f', bytes(person_map[2 * NPOSE * 3:])))
src.append(c_array('prof_map', bytes(prof_map)))
src.append(c_array('row_l', bytes(row_l)))   # (3.22) rangée -> tuile de gauche
src.append(c_array('row_r', bytes(row_r)))   # (3.22) rangée -> tuile de droite
src.append('#pragma rodata-name(push, "RODATA19")   /* (3.91) tête de Margaux et accessoires : lus en banque 19 (sprp.s) */\n')
src.append(c_array('marg_map', bytes(marg_map)))
src.append(c_array('marg_mapr', bytes(marg_mapr)))
# accessoires de profil [accessoire * 2 + joueuse] (bandeau de la joueuse : celui de face) ; allongé [accessoire]
src.append(c_array('acc_prof', bytes([0, 0, ACC_PROF_T, ACC_PROF_T, ACC_PROF_T + 1, ACC_PROF_T + 1, 0, 0xFE])))
src.append(c_array('acc_sup', bytes([0, ACC_SUP_T, ACC_SUP_T + 1, 0])))
src.append('#pragma rodata-name(pop)\n')
src.append('const unsigned char person_row[2] = {0,%d};\n' % (NPOSE * 3))
src.append('#if NPOSE != %d\n#error "NPOSE (assets.h) ne correspond pas a tools/gen_assets.py"\n#endif\n' % NPOSE)
src.append('#pragma rodata-name(push, "RODATA29")   /* (3.75) lu seulement par palbank.c (banque 29) : place en banque fixe */\nconst unsigned int people_bytes = %d;\n#pragma rodata-name(pop)\n' % ((POOL_END - POOL0) * 16))
src.append('const unsigned char marg_prof_l = 0x%02X;\nconst unsigned char marg_prof_r = 0x%02X;\n' % (MARG_PROF_L, MARG_PROF_R))
src.append('const unsigned char trophy_tile = 0x%02X;\nconst unsigned char confetti_tile = 0x%02X;\nconst unsigned char ball_base = 0x%02X;\n' % (TROPHY_TILE, CONFETTI_TILE, BALL_BASE))
# (3.98 : flag_tile retirée, inutilisée : place en banque fixe)
with open(os.path.join(ROOT, 'src', 'assets_data.c'), 'w') as f:
    f.write('\n'.join(src))

# personnages au naturel (banque 6) : remplacent les tuiles $10.. en CHR-RAM
src = ['/* Fichier généré par tools/gen_assets.py — ne pas modifier. */',
       '#include "assets.h"', '']
src.append(c_array('nude_people', bytes(nude_people)))
with open(os.path.join(ROOT, 'src', 'assets_nude.c'), 'w') as f:
    f.write('\n'.join(src))

# données du court et du public : banque du moteur de jeu
src = ['/* Fichier généré par tools/gen_assets.py — ne pas modifier. */',
       '#include "assets.h"', '']
# tables de noms des courts : banque 12 (assets_courts12.c), pointeurs ici
for e in (0, 1, 2, 3, 4, 5, 7):
    src.append('extern const unsigned char court_nt_rle%d[];' % e)
src.append('/* 6 : le parc reprend le dessin du club (autres couleurs) ; 7 : Ratodrome (3.87) */\nconst unsigned char * const court_nt_rle[8] = { court_nt_rle0, court_nt_rle1, court_nt_rle2, court_nt_rle3, court_nt_rle4, court_nt_rle5, court_nt_rle1, court_nt_rle7 };\n')
_c12 = ['/* Fichier généré par tools/gen_assets.py — ne pas modifier. */',
        '/* Tables de noms des courts, compressées (banque 12). */', '#include "assets.h"', '']
_r25 = ['/* Fichier généré par tools/gen_assets.py — ne pas modifier. */', '/* (3.87) Ratodrome : court à plat et chaise à droite (banque 25). */', '#include "assets.h"', '']
for e in (0, 1, 2, 3, 4, 5, 7):
    (_r25 if e == 7 else _c12).append(c_array('court_nt_rle%d' % e, court_rles[e]))
def ump_bytes(pl):
    # (3.47) nombre, puis (adresse haute, basse, valeur) dans l'écran 0
    return bytes([len(pl)]) + b''.join(bytes([a >> 8, a & 255, v]) for a, v in pl)
# (3.47) option CAMERA FIXE, vue à plat : chaise d'arbitre à droite (banque
# 12) : changements de l'écran par lieu, puis les dessins (place, 16 octets)
# aux places de la chaise de gauche ; pointeurs ici
_ud = []
for e in (0, 1, 2, 3, 4, 5, 7):
    if ump_flat[e] not in _ud: _ud.append(ump_flat[e])
_fv = sorted(ump_fchr.values())
_fb = bytes([len(_fv)]) + b''.join(bytes([k]) + encode_tile(t) for k, t in _fv)
for k, o in enumerate(_ud):
    (_r25 if o is ump_flat[7] else _c12).append(c_array('ump_flat_%d' % k, ump_bytes(o) + b'\0'))
open(os.path.join(ROOT, 'src', 'assets_rat25.c'), 'w').write('\n'.join(_r25) + '\n')
_c12.append(c_array('ump_fdraw', b'\0' + _fb))   # (dessins communs : aucun changement de l'écran)
src.append('extern const unsigned char %s, ump_fdraw[];' % ', '.join('ump_flat_%d[]' % k for k in range(len(_ud))))
src.append('/* (3.47) option CAMERA FIXE, vue à plat : chaise d\'arbitre à droite (banque 12) */')
src.append('const unsigned char * const ump_fd = ump_fdraw;')
src.append('const unsigned char * const ump_flat[8] = { %s };' % ', '.join('ump_flat_%d' % _ud.index(ump_flat[e]) for e in range(8)))
with open(os.path.join(ROOT, 'src', 'assets_courts12.c'), 'w') as f:
    f.write('\n'.join(_c12) + '\n')
# (3.87) banque 26 (rato.c) : panneaux, arbitre de chaise, Ratodrome
_rto = ['/* Fichier généré par tools/gen_assets.py — ne pas modifier. */',
        '/* Tuiles chargées par court_tiles (rato.c, banque 26) : panneaux, arbitres, Ratodrome. */', '#include "assets.h"', '']
src.append(c_array('crowd_idx4', bytes(crowd_idx4)))
src.append(c_array('crowd_norm4', b''.join(encode_tile(t) for t in GIRLY)))
src.append(c_array('crowd_cheer4', b''.join(encode_tile(t) for t in GIRLY_SPARKLE)))
src.append(c_array('crowd_idx3', bytes(crowd_idx3)))
src.append(c_array('crowd_norm3', b''.join(encode_tile(t) for t in NUDE_CROWD)))  # 12 tuiles
src.append(c_array('crowd_cheer3', b''.join(encode_tile(t) for t in NUDE_CHEER)))
_rto.append(c_array('sign_chr', b''.join(encode_tile(t) for t in SIGN_TILES)))   # panneau du court Margaux
_rto.append(c_array('sign2_chr', b''.join(encode_tile(t) for t in SIGN2_TILES)))   # panneau du club nudiste
_rto.append(c_array('sign_idx', bytes(SIGN_IDX)))
_rto.append(c_array('sign_orig', b''.join(encode_tile(bg_tiles[i]) for i in SIGN_IDX)))
_rto.append(c_array('sign2_idx', bytes(SIGN2_IDX)))
_rto.append(c_array('sign2_orig', b''.join(encode_tile(bg_tiles[i]) for i in SIGN2_IDX)))
src.append(c_array('net_idx', bytes(NET_IDX)))
src.append(c_array('net_norm', b''.join(encode_tile(t) for t in net_tiles(False))))
src.append(c_array('net_shk', b''.join(encode_tile(t) for t in net_tiles(True))))
_rto.append(c_array('ump_chr', b''.join(encode_tile(t) for st in UMP_SETS for t in st)))
src.append(c_array('crowd_idx', bytes(crowd_idx)))
src.append(c_array('crowdb_idx', bytes(crowdb_idx)))
src.append(c_array('crowdb_norm', b''.join(encode_tile(t) for t in CROWDB)))
src.append(c_array('crowdb_up', b''.join(encode_tile(t) for t in CROWDB_UP)))
src.append(c_array('crowd_up', b''.join(encode_tile(t) for t in CROWD_UP)))
src.append(c_array('crowd_norm', b''.join(encode_tile(t) for t in CROWD)))
# (3.87) Ratodrome : rats aux places du jeu B (regard vers le bas, vers le haut), petits rats de la perspective
src.append(c_array('rat_norm', b''.join(encode_tile(t) for t in RATS)))
src.append(c_array('rat_up', b''.join(encode_tile(t) for t in RATS_UP)))
_rto.append(c_array('rat_cheer', b''.join(encode_tile(t) for t in RATS_CHEER)))   # (aux places cheerb_idx)
_rto.append(c_array('cheerb_idx', bytes(cheerb_idx)))
_rk = sorted(RATO_NEW.values())
_rto.append('const unsigned char rato_n = %d;' % len(_rk))
_rto.append(c_array('rato_slot', bytes(k for k, _ in _rk)))
_rto.append(c_array('rato_chr', b''.join(encode_tile(t) for _, t in _rk)))
with open(os.path.join(ROOT, 'src', 'assets_rato.c'), 'w') as f:
    f.write('\n'.join(_rto) + '\n')
# (non lu par le jeu : tuiles fixes de la table) src.append(c_array('crowd_cheer', b''.join(encode_tile(t) for t in CHEER)))
# jeu de tuiles par phase : poses de chaque jeu, pose de secours tant que le
# jeu n'est pas chargé, place et taille de la zone partagée
POSE_FALLBACK = {7: 0, 15: 0, 16: 6, 17: 0, 18: 0, 22: 8, 23: 12, 24: 4, 25: 8, 26: 12,
                 21: 27, 28: 9, 29: 27, 30: 27, 31: 6, 34: 1, 35: 2, 36: 0, 37: 6, 38: 0, 39: 0, 40: 8, 41: 8}   # (3.25 : secours toujours permanents)
POSE_SIT = NPOSE   # (3.40) assise, dessinée de profil (jeu F), secours : à genou (27)
src.append(c_array('pose_set', bytes([1 if k in SET_C else 2 if k in SET_R else 3 if k in SET_F else 2 if k == 21 else 0 for k in range(NPOSE)] + [3])))
src.append(c_array('pose_fb', bytes([POSE_FALLBACK.get(k, k) for k in range(NPOSE)] + [27])))
src.append('const unsigned char swap_base = 0x%02X, swap_ntile[3] = { %d, %d, %d };\nconst unsigned char ice_tile = 0x%02X;\n' % (
    SWAP0, len(swap_sets['C'][0]), len(swap_sets['R'][0]), len(swap_sets['F'][0]), ICE_TILE))
# (2.79) la même valeur en constante de compilation : swap_base est rangée en
# banque 3, et une lecture depuis une autre banque (highlight.c, banque 15)
# lisait l'octet de cette banque-là à la même adresse
# (3.97) jeux nus C, R et F : leurs dernières tuiles sont celles du jeu habillé
# (mêmes places) ; seules les NUDE_CUT premières sont rangées, cer.c prend
# la suite dans le jeu habillé
def _nude_cut(cls):
    tiles, nude = swap_sets[cls]
    k = len(nude)
    while k > 0 and encode_tile(nude[k - 1]) == encode_tile(tiles[k - 1]): k -= 1
    return k
NUDE_CUT = {c: _nude_cut(c) for c in ('C', 'R', 'F')}
open(os.path.join(ROOT, 'src', 'assets_swap.h'), 'w').write(
    '/* Fichier généré par tools/gen_assets.py — ne pas modifier. */\n#define SWAP_BASE 0x%02X   /* = swap_base (banque 3), lisible de toutes les banques */\n' % SWAP0
    + '#define NUDE_CUT_C %d   /* (3.97) tuiles rangées des jeux nus (la suite : jeu habillé) */\n#define NUDE_CUT_R %d\n#define NUDE_CUT_F %d\n' % (NUDE_CUT['C'], NUDE_CUT['R'], NUDE_CUT['F']))
open(os.path.join(ROOT, 'src', 'assets_swap.inc'), 'w').write(   # (3.97) les mêmes pour l'assembleur (swap13.s)
    '; Fichier généré par tools/gen_assets.py — ne pas modifier.\nSWAP_BASE = $%02X\nNUDE_CUT_C = %d\nNUDE_CUT_R = %d\nNUDE_CUT_F = %d\nBIGR_T = $%02X\n' % (SWAP0, NUDE_CUT['C'], NUDE_CUT['R'], NUDE_CUT['F'], BIGR_T))
# petits spectateurs (vue en perspective) : regard vers le bas / vers le haut
for fam in ('B', 'R'):                                    # (3.77 : plus de jeu A, le stade fabrique ses tuiles ; 3.87 : R, rats du Ratodrome)
    src.append(c_array('small_norm%s' % fam, b''.join(encode_tile(t) for sz in SIZES for t in SMALL[fam][sz]['down'])))
    src.append(c_array('small_up%s' % fam, b''.join(encode_tile(t) for sz in SIZES for t in SMALL[fam][sz]['up'])))
# (3.94e) tuiles des deux panneaux (Margaux, club) dans la banque du bandeau
# (banque 3, extras.c) : redessinés après la pause
src.append(c_array('sign_nt3', bytes(SIGN_IDX + SIGN2_IDX)))
with open(os.path.join(ROOT, 'src', 'assets_court.c'), 'w') as f:
    f.write('\n'.join(src))

# jeux de tuiles par phase (banque 13) : célébrations et revers, normaux et
# au naturel
_sw = ['/* Fichier généré par tools/gen_assets.py — ne pas modifier. */',
       '/* Jeux de tuiles par phase : célébrations (C), revers (R) et séquences (F), banque 13. */', '#include "assets.h"', '']
for cls in ('C', 'R', 'F'):
    tiles, nude = swap_sets[cls]
    _blob = b''.join(encode_tile(t) for t in tiles)
    if cls == 'C':
        # (3.97) jeu C habillé = les tuiles d'origine (tiles.chr, banque 2) :
        # pas de 2e exemplaire, extras.c (swap_src) les lit en banque 2
        _o = 0x1000 + SWAP0 * 16
        assert chr_data[_o:_o + len(_blob)] == _blob, 'jeu C habillé différent des tuiles d\'origine'
    else:
        _sw.append(c_array('swap_chr%s' % cls, _blob))
    _sw.append(c_array('swap_nude%s' % cls, b''.join(encode_tile(t) for t in nude[:NUDE_CUT[cls]])))
_sw.append('/* accessoires des séquences (cer.c, même banque) : gourde, serviette, raquette ; chaise (permanente) */\nconst unsigned char prop_tile13 = 0x%02X, chair_tile13 = 0x%02X;' % (PROP0, CHAIR_TILE))
# bustes « bras caché » pour la vue de dos (version 2.52) : les poses dont un
# bras passe devant le buste ; 2 tuiles (rangée du buste) par pose et par
# silhouette, chargées à la volée dans 2 cases (une par joueur vu de dos) à
# la fin de la zone partagée, libre pendant l'échange (jeu R : 28 tuiles)
def _row1(view, legs, arms, fem, hide):
    global HIDE_ARM
    HIDE_ARM = hide
    t = canvas_tiles(draw_person(view, legs, arms, fem))
    HIDE_ARM = False
    return (t[2], t[3])
XP = [k for k, (legs, arms) in enumerate(POSES) if legs not in ('dive', 'supine')
      and any(_row1('back', legs, arms, f, True) != _row1('back', legs, arms, f, False) for f in (0, 1))]
SLOT0 = SWAP0 + len(swap_sets['R'][0])
assert NSWAP - len(swap_sets['R'][0]) >= 4, 'pas de place pour les cases des bustes'
print('bustes vus de dos : poses', XP, ', cases', hex(SLOT0))
_x = []
for k in XP:
    for f in (0, 1):
        _x += list(_row1('back', POSES[k][0], POSES[k][1], f, True))
_sw.append(c_array('xrow1', b''.join(encode_tile(t) for t in _x)))
_sw.append(c_array('xpose_idx', bytes([XP.index(k) if k in XP else 255 for k in range(NPOSE)] + [255])))   # (+ l'assise, 42)
_sw.append('const unsigned char slot_tile13 = 0x%02X;' % SLOT0)
with open(os.path.join(ROOT, 'src', 'assets_swap.c'), 'w') as f:
    f.write('\n'.join(_sw) + '\n')

# vue en perspective : courts déformés et tables de projection (banque 11) ;
# places des tuiles et pointeurs (banque 3, lus par load_court)
assert len(set(persp_edges)) == 1, 'rouleau : bords différents selon les lieux'   # (même court déformé partout)
with open(os.path.join(ROOT, 'src', 'assets_redge.c'), 'w') as f:
    f.write('/* Fichier généré par tools/gen_assets.py — ne pas modifier. */\n'
            '/* (3.41) pluie, perspective : bouts du rouleau (banque 25, rain5.c). Par rangée du\n'
            '   rouleau (7, 9, 11, 13, 16 à 28) : première et dernière colonne, masques des tuiles\n'
            '   de bord gauche et droite (pixels du court ; 0 : tuile pleine), les mêmes pour tous les lieux. */\n')
    f.write(c_array('redge', persp_edges[0]) + '\n')
src = ['/* Fichier généré par tools/gen_assets.py — ne pas modifier. */',
       '/* Vue en perspective : courts déformés, tuiles et tables de projection (banque 11). */',
       '#include "assets.h"', '']
PE = (0, 1, 2, 3, 4, 5, 7)   # (3.87 : 6, le parc, reprend le club)
_r22 = ['/* Fichier généré par tools/gen_assets.py — ne pas modifier. */', '/* (3.87) Ratodrome : vue en perspective (banque 22). */', '#include "assets.h"', '']
def _ps(e): return _r22 if e == 7 else src
_pc_same, _pc_seen = {6: 1}, {}
for e in PE:
    _ps(e).append(c_array('persp_rle%d' % e, rle(persp_rles[e])))
    _pcb = b''.join(tz_pack(encode_tile(t)) for _, t in persp_tiles[e])   # (compressées, tz_unpack)
    if e != 7 and _pcb in _pc_seen:      # (3.97) tuiles identiques à celles d'un autre lieu (même banque) : un seul exemplaire
        _pc_same[e] = _pc_seen[_pcb]
    else:
        _pc_seen.setdefault(_pcb, e)
        _ps(e).append(c_array('persp_chr%d' % e, _pcb))
for e in PE:
    # (puis nombre de dessins, et pour chacun : place, 16 octets ; chargés avec la chaise à droite)
    (_r25 if e == 7 else src).append(c_array('ump_persp%d' % e, ump_bytes(ump_persp[e][0]) + bytes([len(ump_persp[e][1])]) + b''.join(bytes([k]) + encode_tile(t) for k, t in ump_persp[e][1])))
for e in PE:
    (_r25 if e == 7 else src).append(c_array('persp_slot%d' % e, bytes([k for k, _ in persp_tiles[e]])))
    (_r25 if e == 7 else src).append(c_array('persp_ps%d' % e, bytes(persp_ps[e])))
open(os.path.join(ROOT, 'src', 'assets_rat22.c'), 'w').write('\n'.join(_r22) + '\n')
open(os.path.join(ROOT, 'src', 'assets_rat25.c'), 'w').write('\n'.join(_r25) + '\n')   # petits spectateurs : 6 places, puis 6 « bras levés »
src.append(c_array('proj_tab', bytes(proj_tab) + bytes(mul_tab)))
_sts = ['/* Fichier généré par tools/gen_assets.py — ne pas modifier. */',
        '/* (3.77) Stade en perspective : public fabriqué par stcrowd.s (banque 27). */', '#include "assets.h"', '']
# (3.77) stade en perspective (banque 27, stcrowd.s) : dessins de base (taille x pose), groupes
# (taille, décalage, places des 4 tuiles : paire gauche, paire droite ; 0 :
# aucune), groupes de chaque rangée (4 à 29 : gauche, droite), puis rangées
# 14 à 17 avec la chaise à droite
# (tailles 0 à 3 : un octet par ligne, motif de 4 ou 8 px ; taille 4 : mots)
for tr in range(4):
    for vw in ST_VIEWS:
        assert all(ST_BAS[(tr, vw)][i] == ST_BAS[(tr, vw)][i + 1] for i in range(0, 32, 2)), (tr, vw)
_sts.append(c_array('st_bas', b''.join(ST_BAS[(tr, vw)][::2] for tr in range(4) for vw in ST_VIEWS) + b''.join(ST_BAS[(4, vw)] for vw in ST_VIEWS)))
assert ST_PER[4] == 16 and all(p_ <= 8 for p_ in ST_PER[:4])
_g = bytearray([len(ST_GROUPS)])
for g, (tr, off) in enumerate(ST_GROUPS):
    _g += bytes([tr, off] + [ST_SLOTS.get((g, r), 0) for r in range(4)])
ST_GRP_B = bytes(_g)   # (banque 3, assets_persp3.c : copiés en st_map par extras.c)
_r = bytearray()
for cs, rows in ((0, range(4, 30)), (1, range(CHAIR_Y // 8, CHAIR_Y // 8 + 4))):
    lay = {(ty, sd): ST_GROUPS.index((tr, off)) for ty, sd, tr, off, _, _ in st_layout(cs)}
    for ty in rows:
        _r += bytes([lay[(ty, 0)], lay[(ty, 1)]])
ST_ROWS_B = bytes(_r)
with open(os.path.join(ROOT, 'src', 'assets_st.c'), 'w') as f:
    f.write('\n'.join(_sts) + '\n')
with open(os.path.join(ROOT, 'src', 'assets_persp.c'), 'w') as f:
    f.write('\n'.join(src) + '\n')
src = ['/* Fichier généré par tools/gen_assets.py — ne pas modifier. */',
       '/* Vue en perspective : places des tuiles et pointeurs vers la banque 11 (banque 3). */',
       '#include "assets.h"', '']
for e in PE:
    src.append('extern const unsigned char persp_rle%d[], persp_chr%d[], persp_slot%d[], persp_ps%d[];' % (e, e, e, e))
src.append('/* (3.77) stade en perspective : groupes (nombre, puis taille, décalage, 4 places), groupes de chaque rangée 4 à 29 (gauche, droite), puis rangées 14 à 17 avec la chaise à droite ; copiés en st_map (extras.c) */')
src.append(c_array('st_grp', ST_GRP_B + bytes(157 - len(ST_GRP_B))))
src.append(c_array('st_rows', ST_ROWS_B))
src.append('/* 6 : le parc reprend le court du club */')
src.append('const unsigned char * const persp_rle[8] = { %s };' % ', '.join('persp_rle%d' % (e if e != 6 else 1) for e in range(8)))
src.append('const unsigned char * const persp_chr[8] = { %s };' % ', '.join('persp_chr%d' % _pc_same.get(e, e) for e in range(8)))
src.append('const unsigned char * const persp_slot[8] = { %s };' % ', '.join('persp_slot%d' % (e if e != 6 else 1) for e in range(8)))
src.append('const unsigned char * const persp_ps[8] = { %s };' % ', '.join('persp_ps%d' % (e if e != 6 else 1) for e in range(8)))
src.append('extern const unsigned char %s;' % ', '.join('ump_persp%d[]' % e for e in PE))
src.append('/* (3.47) option CAMERA FIXE : chaise d\'arbitre à droite, vue en perspective (banque 11) */')
src.append('const unsigned char * const ump_persp[8] = { %s };' % ', '.join('ump_persp%d' % (e if e != 6 else 1) for e in range(8)))
src.append('const unsigned char persp_ntile[8] = { %s };' % ', '.join(str(len(t)) for t in persp_tiles))
src.append('/* tuiles libérées : 1 panneaux 1, 2 panneaux 2, 4 public du stade, 8 public du club et de la salle (à ne pas charger) */')
src.append('const unsigned char persp_flags[8] = { %s };' % ', '.join(str(f) for f in persp_flags))
with open(os.path.join(ROOT, 'src', 'assets_persp3.c'), 'w') as f:
    f.write('\n'.join(src) + '\n')
# filet qui tremble en perspective (banque 16, lu par pnet_tick, banque 15) :
# par lieu, le nombre de tuiles, puis pour chacune son numéro, son dessin au
# repos et son dessin secoué
src = ['/* Fichier généré par tools/gen_assets.py — ne pas modifier. */',
       '/* Vue en perspective : filet qui tremble (banque 16, version 2.68). */', '',
       'extern const unsigned char persp_net7[];   /* (3.87) Ratodrome, banque 24 */']
_r24 = ['/* Fichier généré par tools/gen_assets.py — ne pas modifier. */', '/* (3.87) Ratodrome : filet qui tremble en perspective (banque 24). */', '#include "assets.h"', '']
_pn_same = {6: 1}                    # lieu -> lieu dont il reprend le filet (6 : le parc reprend le club)
_pn_seen = {}
for e in PE:
    n = persp_nets[e]
    blob = bytes([len(n)]) + b''.join(bytes([t]) + encode_tile(a) + encode_tile(b) for t, a, b in n)
    if e != 7 and blob in _pn_seen:      # (3.96) filet identique à celui d'un autre lieu : un seul exemplaire (496 octets de gagnés)
        _pn_same[e] = _pn_seen[blob]
        continue
    if e != 7:
        _pn_seen[blob] = e
    (_r24 if e == 7 else src).append(c_array('persp_net%d' % e, blob))
src.append('const unsigned char * const persp_net[8] = { %s };   /* (lieux au même filet : un seul exemplaire) */' % ', '.join('persp_net%d' % _pn_same.get(e, e) for e in range(8)))
with open(os.path.join(ROOT, 'src', 'assets_pnet.c'), 'w') as f:
    f.write('\n'.join(src) + '\n')
open(os.path.join(ROOT, 'src', 'assets_rat24.c'), 'w').write('\n'.join(_r24) + '\n')
print('perspective : tuiles du filet qui tremble par lieu', [len(n) for n in persp_nets])
court_rle = court_rles[0]

used_bg = sum(1 for t in bg_tiles if t is not None)
print("tuiles BG utilisées : %d/256, sprites : %d/256, courts RLE : %s octets" % (
    used_bg, next_spr, [len(r) for r in court_rles]))

# aperçu facultatif
try:
    from PIL import Image
    NESPAL = {0: (200, 120, 60), 1: (230, 150, 90), 2: (255, 255, 255), 3: (30, 30, 30)}
    img = Image.new('RGB', (256, 240))
    for ty in range(30):
        for tx in range(32):
            t = bg_tiles[court_nt[ty*32+tx]]
            for y in range(8):
                for x in range(8):
                    img.putpixel((tx*8+x, ty*8+y), NESPAL[t[y][x]])
    img.save(os.path.join(ROOT, 'assets', 'preview_court.png'))
    for e in (1, 2, 3, 4, 5, 7):
        im2 = Image.new('RGB', (256, 240))
        for ty in range(30):
            for tx in range(32):
                t = bg_tiles[court_nts[e][ty*32+tx]]
                if e == 7:
                    _rv = {v[0]: v[1] for v in RATO_NEW.values()}
                    t = _rv.get(court_nts[e][ty*32+tx], t)
                for y in range(8):
                    for x in range(8):
                        im2.putpixel((tx*8+x, ty*8+y), NESPAL[t[y][x]])
        im2.save(os.path.join(ROOT, 'assets', 'preview_court%d.png' % e))
    pal = {0: (0, 120, 0), 1: (250, 190, 150), 2: (220, 40, 40), 3: (20, 20, 60)}
    sp = Image.new('RGB', (16*NPOSE*2+2*NPOSE*2, 24*2+2))
    for i, cv in enumerate(preview_people):
        ox = (i % (NPOSE*2)) * 18; oy = (i // (NPOSE*2)) * 26
        for y in range(24):
            for x in range(16):
                if oy+y < sp.size[1] and ox+x < sp.size[0]:
                    sp.putpixel((ox+x, oy+y), pal[cv[y][x]])
    sp = sp.resize((sp.size[0]*4, sp.size[1]*4), Image.NEAREST)
    sp.save(os.path.join(ROOT, 'assets', 'preview_sprites.png'))
except ImportError:
    pass

# (3.18c) applaudissements des finalistes au podium : buste (2 tuiles) et
# jambe droite (1 tuile, la raquette) du dessin « mains jointes », vu de
# face ; la jambe gauche reste celle de la pose d'attente. 4 variantes :
# homme, homme au naturel, femme, femme au naturel (48 octets chacune)
_cl = []
for _f in (0, 1):
    for _n in (False, True):
        _t = canvas_tiles(draw_person('front', 'stand', 'clap', _f, _n))
        _i = canvas_tiles(draw_person('front', 'stand', 'ready', _f, _n))
        assert _t[0] == _i[0] and _t[1] == _i[1] and _t[4] == _i[4], 'applaudissements : tête ou jambe gauche changée'
        _cl += [_t[2], _t[3], _t[5]]
# vainqueur : les deux bras levés vers la coupe (dessin 'trophy', debout,
# sans raquette) : les 6 tuiles, mêmes variantes (96 octets chacune)
_tr = []
for _f in (0, 1):
    for _n in (False, True):
        _tr += canvas_tiles(draw_person('front', 'stand', 'trophy', _f, _n))
# (3.75) étapes du plongeon : [étape * 2 + joueuse] (envol, vol, réception,
# relevé ; 8-9 : au naturel), 6 tuiles chacune ; tuiles distinctes (la 0 :
# vide) et index en banque 23, numéros des tuiles A et B en banque 30
_dfr = []
for st in (dive_up, dive_fly, dive_land, dive_push):
    for fem in (0, 1):
        ARM_THICK = False
        _dfr.append(canvas_tiles(st(fem)))
for fem in (0, 1):
    _dfr.append(canvas_tiles(draw_dive('back', fem, nude=True)))
# (4.00) coup entre les jambes : étapes 10 + vue * 2 + joueuse (vue 0 : de
# dos, jeu A ; 1 : de face, jeu B)
for _v in ('back', 'front'):
    for fem in (0, 1):
        _dfr.append(canvas_tiles(draw_person(_v, 'wide', 'tween', fem)))
_dt = {tuple(map(tuple, [[0] * 8] * 8)): 0}; _dchr = [[[0] * 8] * 8]; _didx = []
for fr in _dfr:
    for t in fr:
        k = tuple(map(tuple, t))
        if k not in _dt: _dt[k] = len(_dchr); _dchr.append(t)
        _didx.append(_dt[k])
with open(os.path.join(ROOT, 'src', 'assets_dive.c'), 'w') as f:
    f.write('/* Fichier généré par tools/gen_assets.py — ne pas modifier. */\n'
            '/* (3.75) tuiles des étapes du plongeon et leurs index (banque 23, dive_tick : divet.s) */\n')
    f.write(c_array('dive_chr', b''.join(encode_tile(t) for t in _dchr)))
    f.write(c_array('dive_idx', bytes(_didx)))
with open(os.path.join(ROOT, 'src', 'assets_divx.c'), 'w') as f:
    f.write('/* Fichier généré par tools/gen_assets.py — ne pas modifier. */\n'
            '/* (3.75) plongeon (banque 2 depuis la 4.00) : numéros des tuiles des jeux A et B */\n')
    f.write(c_array('dive_tl', bytes(range(DIVE_T0, DIVE_T0 + 12))))
print('plongeon : %d tuiles distinctes, jeux A/B en $%02X' % (len(_dchr), DIVE_T0))
with open(os.path.join(ROOT, 'src', 'assets_clap.c'), 'w') as f:
    f.write('/* Fichier généré par tools/gen_assets.py — ne pas modifier. */\n'
            '/* Podium (3.18c, banque 12) : [homme, homme nu, femme, femme nue] ; applaudissements des finalistes\n'
            '   (buste g., buste d., jambe d.), vainqueur bras levés vers la coupe (6 tuiles) */\n'
            + c_array('clap_chr', b''.join(encode_tile(t) for t in _cl)) + '\n'
            + c_array('troph_chr', b''.join(encode_tile(t) for t in _tr)) + '\n')
