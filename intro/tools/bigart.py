"""Londres 1903 — les grandes scènes (gros plans) : personnages dessinés en
petit (primitives) puis agrandis x4, pour des pixels épais qui partagent
beaucoup de tuiles. Couleur 255 : transparent."""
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


def panel(cv, x, y, w, h):
    """cadre de bande dessinée (couleur 1 : noir)"""
    cv.frame(x, y, w, h, 1)
    cv.frame(x + 1, y + 1, w - 2, h - 2, 1)


def speed_lines(cv, x, y, w, h, c, step=8):
    """traits de vitesse horizontaux (motif aligné : tuiles répétées)"""
    for yy in range(y, y + h, step):
        for xx in range(x, x + w, 32):
            cv.hline(xx + ((yy // step) % 2) * 8, yy + 3, 16, c)


# --- personnages (petits dessins) ----------------------------------------
def lady_scream():
    """dame debout, bras levés, qui hurle (1 noir, 2 robe, 3 peau)"""
    m = mini(28, 34)
    m.line(8, 21, 4, 10, 2, w=2); m.line(19, 21, 23, 10, 2, w=2)     # bras levés
    m.ellipse(4, 8, 2, 2, 3); m.ellipse(23, 8, 2, 2, 3)               # mains
    m.rect(12, 18, 4, 3, 3)                                           # cou
    m.ellipse(13.5, 12, 5.5, 6.5, 3)                                  # visage
    m.rect(8, 6, 2, 5, 1); m.rect(18, 6, 2, 5, 1)                     # cheveux
    m.ellipse(13.5, 3, 6, 3, 2); m.rect(3, 5, 22, 2, 2)               # chapeau
    m.put(20, 1, 3); m.put(21, 0, 3)                                  # plume
    m.rect(10, 9, 2, 3, 1); m.rect(16, 9, 2, 3, 1)                    # yeux écarquillés
    m.line(9, 7, 11, 6, 1); m.line(16, 6, 18, 7, 1)                   # sourcils
    m.ellipse(13.5, 15.5, 2, 2.5, 1)                                  # bouche
    m.poly([(8, 21), (19, 21), (26, 34), (1, 34)], 2)                 # robe
    for k, y in enumerate(range(24, 34, 3)):
        for x in range(4 + (k % 2) * 2, 25, 4):
            if m.px[y, x] == 2:
                m.put(x, y, 3)
    m.rect(11, 21, 5, 1, 3)
    return m


def gent_cling():
    """monsieur agrippé au réverbère, chapeau qui s'envole (1 noir, 2 peau, 3 blanc)"""
    m = mini(24, 36)
    m.rect(3, 0, 8, 4, 1); m.rect(1, 4, 12, 1, 1)                     # chapeau en l'air
    m.ellipse(7, 11, 5, 5.5, 2)                                       # tête chauve
    m.rect(4, 9, 2, 2, 3); m.rect(8, 9, 2, 2, 3)                      # yeux
    m.put(5, 10, 1); m.put(9, 10, 1)
    m.rect(11, 8, 2, 3, 3); m.put(11, 9, 1)                           # monocle qui saute
    m.rect(3, 13, 8, 1, 1)                                            # moustache
    m.ellipse(7, 15, 1.5, 1.5, 1)                                     # bouche
    m.rect(5, 17, 4, 2, 3)                                            # col
    m.poly([(2, 19), (12, 19), (13, 30), (1, 30)], 1)                 # redingote
    m.rect(6, 19, 2, 6, 3)
    m.line(10, 20, 17, 17, 1, w=2); m.line(10, 25, 17, 24, 1, w=2)    # bras vers le poteau
    m.ellipse(18, 17, 1.5, 1.5, 2); m.ellipse(18, 24, 1.5, 1.5, 2)
    m.line(4, 30, 15, 31, 1, w=2); m.line(9, 30, 17, 34, 1, w=2)      # jambes serrées
    m.rect(16, 30, 3, 2, 1)
    return m


def gent_head(laugh):
    """gros plan d'un monsieur à haut-de-forme (1 noir, 2 peau, 3 blanc)"""
    m = mini(28, 40)
    dy = 0 if laugh else -4                                           # (stupeur : le chapeau saute)
    m.rect(7, 0 + 4 + dy, 14, 9, 1); m.rect(3, 13 + dy, 22, 2, 1)
    m.rect(7, 11 + dy, 14, 1, 3)
    m.ellipse(14, 22, 9, 9, 2)
    m.rect(5, 15, 2, 4, 1); m.rect(21, 15, 2, 4, 1)                   # favoris
    if laugh:
        m.line(8, 19, 12, 18, 1); m.line(16, 18, 20, 19, 1)           # yeux plissés
        m.line(7, 17, 11, 16, 1); m.line(17, 16, 21, 17, 1)
        m.rect(8, 23, 12, 1, 1); m.line(8, 23, 6, 21, 1); m.line(19, 23, 21, 21, 1)   # moustache
        m.ellipse(14, 27, 5, 3, 1); m.rect(10, 25, 8, 1, 3)           # rire
        m.put(6, 20, 3); m.put(6, 21, 3)                              # larme
    else:
        m.ellipse(10, 19, 2.5, 2.5, 3); m.ellipse(18, 19, 2.5, 2.5, 3)
        m.put(10, 19, 1); m.put(18, 19, 1)
        m.ellipse(18, 19, 3.5, 3.5, 1); m.ellipse(18, 19, 2.5, 2.5, 3); m.put(18, 19, 1)   # monocle
        m.line(21, 21, 23, 30, 1)
        m.line(7, 15, 12, 14, 1); m.line(16, 14, 21, 15, 1)
        m.rect(8, 23, 12, 1, 1)
        m.ellipse(14, 27, 2, 3, 1)                                    # « oh ! »
    m.poly([(3, 40), (6, 31), (22, 31), (25, 40)], 1)                 # épaules
    m.poly([(11, 31), (17, 31), (14, 37)], 3)                         # plastron
    m.rect(13, 31, 2, 2, 1)
    return m


def lady_head(laugh):
    """gros plan d'une dame à chapeau fleuri et éventail (1 noir, 2 peau, 3 rose)"""
    m = mini(30, 40)
    dy = 0 if laugh else -3
    m.ellipse(15, 9 + dy, 13, 4, 3); m.ellipse(15, 6 + dy, 7, 5, 3)
    m.ellipse(8, 5 + dy, 2, 2, 2); m.ellipse(22, 6 + dy, 2, 2, 2)    # fleurs
    m.ellipse(15, 22, 8, 9, 2)
    m.rect(7, 13, 3, 8, 1); m.rect(20, 13, 3, 8, 1)                   # chignon
    if laugh:
        m.line(10, 19, 13, 18, 1); m.line(17, 18, 20, 19, 1)
        m.ellipse(15, 27, 4, 2.5, 1); m.rect(12, 25, 6, 1, 3)
    else:
        m.ellipse(12, 19, 2.5, 3, 1); m.ellipse(18, 19, 2.5, 3, 1)
        m.ellipse(12, 19, 1.5, 2, 2); m.ellipse(18, 19, 1.5, 2, 2)
        m.put(12, 19, 1); m.put(18, 19, 1)
        m.line(9, 14, 13, 13, 1); m.line(17, 13, 21, 14, 1)
        m.ellipse(15, 27, 1.5, 2.5, 1)
    m.put(10, 23, 3); m.put(20, 23, 3)                                # joues
    m.poly([(3, 40), (7, 32), (23, 32), (27, 40)], 3)
    m.rect(12, 31, 6, 2, 2)
    # éventail (en bas à gauche)
    m.poly([(0, 30), (8, 24), (10, 36)], 1)
    for k in range(3):
        m.line(1 + k, 30, 8, 25 + k * 4, 3)
    return m


def bruno_big():
    """Bruno, à mi-corps, raquette levée (1 brun, 2 peau, 3 blanc)"""
    m = mini(36, 42)
    # raquette (à gauche, levée)
    m.ellipse(7, 9, 6, 8, 1); m.ellipse(7, 9, 4.5, 6.5, T)
    for x in range(4, 11, 2):
        m.vline(x, 3, 13, 3)
    for y in range(4, 16, 2):
        m.hline(3, y, 9, 3)
    m.ellipse(7, 9, 6, 8, T) if False else None
    m.ellipse(7, 9, 6, 8, 1); m.ellipse(7, 9, 5, 7, T)
    for x in range(4, 11, 2):
        for y in range(3, 16):
            if m.px[y, x] == T and (x - 7) ** 2 / 25 + (y - 9) ** 2 / 49 < 1:
                m.put(x, y, 3)
    for y in range(4, 16, 2):
        for x in range(3, 12):
            if m.px[y, x] == T and (x - 7) ** 2 / 25 + (y - 9) ** 2 / 49 < 1:
                m.put(x, y, 3)
    m.rect(6, 17, 2, 7, 1)                                            # manche
    m.ellipse(7, 25, 2.5, 2.5, 2)                                     # poing
    m.line(8, 27, 12, 33, 3, w=3)                                     # bras
    # tête
    m.ellipse(21, 14, 8, 9, 2)
    m.ellipse(21, 7, 8, 4, 1); m.rect(13, 7, 3, 6, 1); m.rect(27, 7, 2, 4, 1)   # cheveux
    m.rect(15, 5, 5, 2, 1)
    m.line(16, 11, 19, 12, 1); m.line(23, 12, 26, 11, 1)              # sourcils froncés
    m.rect(17, 13, 2, 2, 1); m.rect(24, 13, 2, 2, 1)                  # yeux décidés
    m.line(18, 19, 25, 18, 1); m.put(26, 17, 1)                       # sourire en coin
    m.rect(19, 22, 5, 3, 2)                                           # cou
    # buste : polo blanc, col ouvert
    m.poly([(10, 42), (13, 25), (30, 25), (34, 42)], 3)
    m.poly([(19, 25), (24, 25), (21.5, 29)], 2)
    m.line(19, 25, 21, 30, 1); m.line(24, 25, 22, 30, 1)
    m.line(13, 27, 11, 34, 1); m.line(30, 27, 32, 34, 1)
    return m


def queen_big():
    """la reine (tête, palette 1 : 1 or, 2 rouge, 3 peau ; 0 cheveux et yeux ;
    corps, palette 2 : 1 or, 2 rouge, 3 blanc)"""
    m = mini(30, 46)
    m.rect(9, 3, 12, 4, 1)                                            # couronne
    for x in (9, 13, 17, 20):
        m.rect(x, 0, 2, 3, 1)
    m.put(11, 4, 2); m.put(15, 4, 2); m.put(19, 4, 2)
    m.ellipse(15, 12, 8, 6, 0)                                        # cheveux
    m.ellipse(15, 14, 6, 7, 3)                                        # visage
    m.rect(11, 13, 2, 1, 0); m.rect(18, 13, 2, 1, 0)                  # yeux
    m.line(12, 18, 18, 18, 2); m.put(11, 17, 2); m.put(19, 17, 2)     # sourire
    m.rect(13, 21, 5, 2, 3)                                           # cou
    m.poly([(7, 46), (9, 23), (21, 23), (23, 46)], 3)                 # robe blanche
    m.line(9, 24, 21, 36, 1, w=2)                                     # écharpe
    for x in range(11, 20, 2):
        m.put(x, 23, 1)                                               # collier
    m.ellipse(10, 34, 2.5, 2.5, 3); m.ellipse(23, 31, 2.5, 2.5, 3)   # gants
    m.put(10, 34, 1); m.put(23, 31, 1)
    return m


def bruno_kneel():
    """Bruno à genoux, de profil, tourné vers la droite (1 brun, 2 peau, 3 blanc)"""
    m = mini(18, 22)
    m.ellipse(11, 4, 3.5, 4, 2)
    m.ellipse(10, 2, 4, 2.5, 1); m.rect(7, 2, 2, 4, 1)
    m.put(13, 4, 1); m.put(14, 6, 1)
    m.rect(9, 8, 4, 1, 2)
    m.poly([(5, 9), (13, 9), (13, 16), (4, 16)], 3)                   # buste incliné
    m.line(12, 10, 15, 14, 3, w=2); m.ellipse(15, 15, 1.2, 1.2, 2)
    m.rect(4, 16, 11, 3, 3)                                           # cuisse
    m.rect(12, 16, 3, 6, 3)                                           # genou au sol
    m.rect(2, 19, 6, 3, 3)                                            # jambe repliée
    m.rect(0, 20, 3, 2, 1); m.rect(12, 21, 4, 1, 1)
    return m


# --- scènes ------------------------------------------------------------
# Couleur 0 : fond universel (aussi le fond du bandeau de texte, en haut) ;
# couleur 1 : noir dans toutes les palettes (contours, cadre).
PY = 40                     # haut du cadre (au-dessous du bandeau)


def draw_panic():
    """gros plan : la dame sur un tabouret, le monsieur au réverbère"""
    cv = Canvas()
    for y in range(PY + 16, 216, 16):                                 # mur de briques
        for x in range(0, 256, 32):
            cv.hline(x + ((y // 16) % 2) * 16, y, 31, 1)
            cv.vline(x + ((y // 16) % 2) * 16, y - 15, 15, 1)
    cv.rect(0, 216, 256, 24, 2)                                       # sol
    for x in range(0, 256, 16):
        cv.vline(x, 216, 24, 1)
    # tabouret
    cv.rect(8, 196, 112, 6, 1)
    cv.rect(16, 202, 6, 38, 1); cv.rect(104, 202, 6, 38, 1)
    blit(cv, lady_scream(), 8, 60)
    # réverbère
    cv.rect(212, PY, 12, 200, 1)
    blit(cv, gent_cling(), 144, 60)
    panel(cv, 0, PY, 256, 200)
    cv.pal_rect(0, 0, 255, 239, 0)
    cv.pal_rect(0, 48, 127, 199, 1)
    cv.pal_rect(128, 48, 255, 207, 2)
    pals = [0x0C, 0x0F, 0x1C, 0x30,
            0x0C, 0x0F, 0x15, 0x37,
            0x0C, 0x0F, 0x37, 0x30,
            0x0C, 0x0F, 0x1C, 0x30]
    return cv, pals, {}


def draw_mock():
    """deux écrans : les aristocrates rient, puis restent bouche bée"""
    cv = Canvas(512, 240)
    for k, laugh in enumerate((True, False)):
        x0 = k * 256
        if laugh:
            for y in range(PY + 8, 232, 24):                          # « ha ha » en fond
                for x in range(8, 248, 64):
                    big_text(cv, x0 + x + ((y // 24) % 2) * 24, y, 'HA', 3, outline=None, sx=1, sy=1, pitch=8)
        else:
            speed_lines(cv, x0, PY + 8, 256, 192, 3)
        blit(cv, gent_head(laugh), x0 + 8, 76)
        blit(cv, lady_head(laugh), x0 + 128, 76)
        panel(cv, x0, PY, 256, 200)
    cv.pal_rect(0, 0, 511, 239, 0)
    for x0 in (0, 256):
        cv.pal_rect(x0 + 0, 64, x0 + 127, 239, 1)
        cv.pal_rect(x0 + 128, 64, x0 + 255, 239, 2)
    pals = [0x21, 0x0F, 0x11, 0x30,
            0x21, 0x0F, 0x37, 0x30,
            0x21, 0x0F, 0x37, 0x25,
            0x21, 0x0F, 0x11, 0x30]
    return cv, pals, {}


def draw_hero():
    """Bruno, raquette levée, traits de vitesse"""
    cv = Canvas()
    speed_lines(cv, 0, PY + 8, 256, 192, 2)
    blit(cv, bruno_big(), 56, 68)
    panel(cv, 0, PY, 256, 200)
    cv.pal_rect(0, 0, 255, 239, 0)
    cv.pal_rect(48, 64, 207, 223, 1)
    pals = [0x16, 0x0F, 0x27, 0x37,
            0x16, 0x17, 0x37, 0x30,
            0x16, 0x0F, 0x27, 0x30,
            0x16, 0x0F, 0x27, 0x30]
    return cv, pals, {}


def draw_throne():
    """la salle du trône : la reine adoube Bruno"""
    cv = Canvas()
    for x in (0, 104, 240):                                           # colonnes
        cv.rect(x, PY, 16, 168, 2)
        cv.rect(x, PY, 16, 4, 3); cv.rect(x, 204, 16, 4, 3)
    cv.rect(0, 208, 256, 32, 2)                                       # tapis
    cv.hline(0, 208, 256, 3)
    # trône (or, coussin rouge)
    cv.rect(136, 56, 96, 152, 1)
    cv.rect(142, 62, 84, 146, 2)
    cv.ellipse(184, 60, 46, 14, 1); cv.ellipse(184, 62, 40, 10, 2)
    cv.rect(132, 148, 104, 8, 1)
    # manteau rouge à hermine
    cv.poly([(156, 140), (212, 140), (228, 208), (140, 208)], 2)
    for x in range(146, 226, 12):
        cv.rect(x, 200, 6, 8, 3); cv.put(x + 3, 203, 1)
    blit(cv, queen_big(), 124, 36)
    # épée : de la main de la reine à l'épaule de Bruno
    cv.line(130, 166, 78, 162, 3, w=2)
    cv.rect(130, 158, 4, 16, 1)
    blit(cv, bruno_kneel(), 24, 124)
    panel(cv, 0, PY, 256, 200)
    cv.pal_rect(0, 0, 255, 239, 0)
    cv.pal_rect(128, 48, 239, 207, 2)
    cv.pal_rect(144, 32, 223, 127, 1)
    cv.pal_rect(16, 112, 95, 207, 3)
    pals = [0x0F, 0x04, 0x14, 0x30,
            0x0F, 0x28, 0x16, 0x37,
            0x0F, 0x28, 0x16, 0x30,
            0x0F, 0x17, 0x37, 0x30]
    return cv, pals, {}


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
    pals = [0x0F, 0x28, 0x16, 0x30,
            0x0F, 0x28, 0x16, 0x30,
            0x0F, 0x28, 0x16, 0x30,
            0x0F, 0x28, 0x16, 0x30]
    return cv, pals, {}


ALL = [
    {'name': 'panic', 'draw': draw_panic},
    {'name': 'mock', 'draw': draw_mock, 'screens': 2},
    {'name': 'hero', 'draw': draw_hero},
    {'name': 'throne', 'draw': draw_throne},
    {'name': 'logo', 'draw': draw_logo},
]
