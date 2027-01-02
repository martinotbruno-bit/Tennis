"""Londres 1903 — l'écran final (logo du tournoi Royal Martinot). Les gros
plans sont dans closeups.py. Couleur 255 : transparent."""
import numpy as np
from gfxlib import Canvas
from scenes import big_text

T = 255


def mini(w, h):
    return Canvas(w, h, fill=T)


def blit(cv, m, x, y, s=4):
    for j in range(m.h):
        for i in range(m.w):
            v = int(m.px[j, i])
            if v != T:
                cv.rect(x + i * s, y + j * s, s, s, v)


def flip(m):
    n = mini(m.w, m.h)
    n.px[:, :] = m.px[:, ::-1]
    return n


def crown(cv, x, y, c, gem):
    cv.rect(x, y + 12, 48, 10, c)
    for k in range(5):
        cv.poly([(x + k * 12 - 4, y + 12), (x + k * 12, y), (x + k * 12 + 4, y + 12)], c)
        cv.ellipse(x + k * 12, y, 2, 2, c)
    for k in range(4):
        cv.rect(x + 4 + k * 12, y + 15, 4, 4, gem)


def racket(cv, x, y, ang, c1, c2):
    """raquette inclinée (ang : +1 / -1)"""
    m = mini(16, 30)
    m.ellipse(8, 8, 7, 8, c1); m.ellipse(8, 8, 5, 6, c2)
    for i in range(4, 13, 2):
        m.vline(i, 3, 11, c1)
    for j in range(4, 14, 2):
        m.hline(3, j, 11, c1)
    m.ellipse(8, 8, 7, 8, T) if False else None
    m.rect(7, 16, 3, 13, c1)
    if ang < 0:
        m = flip(m)
    blit(cv, m, x, y, 2)


def draw_logo():
    """le tournoi Royal Martinot"""
    cv = Canvas()
    cv.rect(0, 0, 256, 240, 0)
    crown(cv, 104, 16, 1, 2)
    racket(cv, 8, 8, 1, 1, 0)
    racket(cv, 216, 8, -1, 1, 0)
    big_text(cv, 48, 64, 'ROYAL', 1, outline=None, sx=4, sy=4, pitch=32)
    big_text(cv, 16, 112, 'MARTINOT', 3, outline=None, sx=3, sy=4, pitch=28)
    cv.rect(24, 152, 208, 2, 1)
    big_text(cv, 96, 160, '1903', 1, outline=None, sx=2, sy=2, pitch=16)
    cv.pal_rect(0, 0, 255, 239, 0)
    cv.pal_rect(0, 112, 255, 143, 1)
    cv.pal_rect(0, 176, 255, 239, 2)          # (lignes de texte : fond noir)
    pals = [0x0F, 0x28, 0x16, 0x30,
            0x0F, 0x28, 0x16, 0x30,
            0x0F, 0x0F, 0x28, 0x30,
            0x0F, 0x28, 0x16, 0x30]
    return cv, pals, {}


def draw_epilog():
    """l'épilogue : fond noir, couronne et filets dorés (texte tapé par le code)"""
    cv = Canvas()
    cv.rect(0, 0, 256, 240, 0)
    crown(cv, 104, 20, 2, 3)
    for y in (60, 63, 204, 207):
        cv.rect(40, y, 176, 1, 2)
    cv.pal_rect(0, 0, 255, 239, 0)
    pals = [0x0F, 0x0F, 0x28, 0x30] * 4
    return cv, pals, {}


ALL = [
    {'name': 'logo', 'draw': draw_logo},
    {'name': 'epilog', 'draw': draw_epilog},
]
