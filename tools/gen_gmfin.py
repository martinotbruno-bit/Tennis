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
    st = '' if name in ('n_chr', 'n_spin') else 'static '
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
B_SHOP = ["11111111", "22222222", "23333332", "23233232", "23333332", "23333332", "22222222", "11111111"]
B_DOOR = ["11111111", "12222221", "12222221", "12222221", "12232221", "12222221", "12222221", "12222221"]
STAR = ["00000000", "00000000", "00030000", "00000000", "00000000", "00000000", "00000003", "00000000"]
# guirlande de fanions (rangée 1) : fil clair, fanion de la couleur du mur
FLAG = ["33333333", "01111100", "01111100", "00111000", "00111000", "00010000", "00000000", "00000000"]
# public du fond (rangée 16, défilée) : deux têtes par tuile
C_BACK = ["02200220", "03300330", "03300330", "11111111", "11111111", "11111111", "11111111", "11111111"]
# rangée 17, animée (motif de 8 px décalé de 0 à 7 : 8 versions)
C_FRONT = ["00222200", "02333320", "00333300", "00033000", "01111110", "11111111", "11111111", "11111111"]
# rue : tirets, bordure (0 bitume = fond, 1 rouge, 2 gris, 3 blanc)
R_DASH = ["00000000", "00000000", "00000000", "33333333", "33333333", "00000000", "00000000", "00000000"]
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


def bus_img(wheel):
    """bus à impériale ouvert, 160 x 40 (20 x 5 tuiles), vers la droite ;
    0 fond (nuit, bitume), 1 rouge, 2 gris foncé, 3 blanc"""
    W, H = 160, 40
    g = [[0] * W for _ in range(H)]
    for x in range(1, W - 1):
        g[0][x] = 3                                   # rambarde
        for y in (1, 2, 3):
            g[y][x] = 2 if x % 6 == 0 else 0          # montants
        g[4][x] = 3
        for y in range(5, 34):
            g[y][x] = 1                               # caisse
        g[28][x] = 3                                  # liseré blanc
    for y in range(5, 34):
        g[y][1] = g[y][W - 2] = 2                     # contour
    # fenêtres du bas (vitres sombres, montants rouges)
    for x in range(4, W - 18):
        if x % 16 not in (0, 1, 2):
            for y in range(18, 24):
                g[y][x] = 2
    # pare-brise et phare (avant, à droite)
    for y in range(14, 25):
        for x in range(W - 15, W - 3):
            g[y][x] = 3 if (y - 14) * 2 > (x - (W - 15)) - 6 else 1
    for y in range(29, 32):
        for x in range(W - 5, W - 2):
            g[y][x] = 3
    # roues (centres x 32 et 128, y 32) : arche, pneu, enjoliveur
    for cx in (32, 128):
        for y in range(22, 40):
            for x in range(cx - 11, cx + 11):
                d2 = (x - cx + 0.5) ** 2 + (y - 32 + 0.5) ** 2
                if d2 <= 10.5 ** 2 and y >= 22:
                    g[y][x] = 0
                if d2 <= 8 ** 2:
                    g[y][x] = 2
                if d2 <= 4.2 ** 2:
                    g[y][x] = 3
                    dx, dy = x - cx, y - 32
                    if wheel == 0 and (dx in (-1, 0) or dy in (-1, 0)):
                        g[y][x] = 2
                    if wheel == 1 and (dx == dy or dx == -dy - 1):
                        g[y][x] = 2
    # dessous : bitume
    for y in range(34, 40):
        for x in range(W):
            if g[y][x] == 1:
                g[y][x] = 0
    return g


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


def parade(f):
    named = [('B_TOP', B_TOP), ('B_WALL', B_WALL), ('B_WIN', B_WIN), ('B_WIND', B_WIND), ('B_WAVE', B_WAVE),
             ('B_AWN', B_AWN), ('B_SHOP', B_SHOP), ('B_DOOR', B_DOOR), ('STAR', STAR), ('C_BACK', C_BACK),
             ('C_FRONT', C_FRONT), ('R_DASH', R_DASH), ('R_KR', R_KR), ('R_KW', R_KW), ('N_H1', N_H1), ('N_H2', N_H2),
             ('N_H3', N_H3), ('N_H4', N_H1), ('N_H5', N_H1), ('N_H6', N_H1), ('N_H7', N_H1), ('N_H8', N_H1),
             ('N_BODY', N_BODY), ('FLAG', FLAG)]
    # (3.59) huit groupes de têtes (P_N_H1..H8), chacun réécrit par gmpar.c
    # avec sa coiffure (p_nh_hair) et ses bras levés ou baissés
    tiles = [t for _, t in named]
    for i, (n, _) in enumerate(named):
        f.write('#define P_%s 0x%02X\n' % (n, PB + i))
    # bus : tuiles uniques (cases sans texte ; la rangée 1 porte le nom)
    b0, b1 = cells(bus_img(0)), cells(bus_img(1))
    index = {}
    bus_nt = []
    wheel_alt = {}
    for ty in range(5):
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
    emit('p_chr', sum((tile(t) for t in tiles), []), f)
    emit('p_bus', bus_nt, f)
    # roues : (rangée, colonne, tuile 0, tuile 1) pour les cases qui changent
    wl = []
    for (ty, tx), t1 in sorted(wheel_alt.items()):
        wl += [ty, tx, bus_nt[ty * 20 + tx], t1]
    f.write('#define P_NWH %d\n' % (len(wl) // 4))
    emit('p_wheel', wl, f)
    emit('p_front', sum((tile(rotr(C_FRONT, k)) for k in range(8)), []), f)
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
    with open(os.path.join(SRC, 'gmtour_chr.h'), 'w') as f:
        f.write('/* généré par tools/gen_gmfin.py : ne pas modifier */\n')
        emit('t_fan', tile(FAN_A) + tile(FAN_B), f)
        emit('t_up', tile(UP_A) + tile(UP_B), f)
        emit('t_flash', tile(FLASH), f)
    with open(os.path.join(SRC, 'gmpar_chr.h'), 'w') as f:
        f.write('/* généré par tools/gen_gmfin.py : ne pas modifier */\n')
        parade(f)
    with open(os.path.join(SRC, 'gmnews_chr.h'), 'w') as f:
        f.write('/* généré par tools/gen_gmfin.py : ne pas modifier */\n')
        news(f)

if __name__ == '__main__':
    main()
