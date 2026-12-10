#!/usr/bin/env python3
"""(3.54) Cônes de lumière des projecteurs du gros plan du Grand Martinot :
deux faisceaux tramés (couleur 1 de la palette 0 du décor) qui partent des
coins de la bâche et s'élargissent jusqu'au sol, autour de la marche du
vainqueur, jusqu'au dessus de sa marche. Les pentes (4 et 16 px par rangée de tuiles) ne donnent que
quelques motifs de tuiles. gmz.s (gm_cones) ne pose une tuile du cône que
sur une case vide du court (palette 0) : le faisceau passe derrière les
joueurs, la marche et le socle. Écrit src/gmcone.inc."""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
R0, R1 = 12, 17                 # rangées du cône (jusqu'au dessus de la marche)
T0 = 0xE3                       # première tuile (table du décor ; libre au gros plan)
Y0 = R0 * 8


def inside(x, y):
    """0 hors des cônes, 1 faisceau, 2 sol (rangée du bas, plus dense)"""
    d = y - Y0                  # 0 .. 103
    l1, r1 = 28 + d // 2, 36 + 2 * d                 # cône de gauche (vers le vainqueur)
    l2, r2 = 219 - 2 * d, 227 - d // 2               # cône de droite
    if l1 <= x < r1 or l2 <= x < r2:
        return 1
    return 0


def pix(x, y):
    k = inside(x, y)
    if k == 1:
        return 1 if (x + y) & 1 == 0 and (y & 1 == 0 or (x >> 1) & 1 == 0) else 0
    if k == 2:
        return 1 if (x + y) & 1 == 0 else 0
    return 0


def main():
    tiles, ids, mp = [], {}, []
    for r in range(R0, R1 + 1):
        row = []
        for c in range(32):
            t = tuple(sum((pix(c * 8 + x, r * 8 + y) << (7 - x)) for x in range(8)) for y in range(8))
            if not any(t):
                row.append(0)
                continue
            if t not in ids:
                ids[t] = T0 + len(tiles)
                tiles.append(t)
            row.append(ids[t])
        mp.append(row)
    assert T0 + len(tiles) <= 0x100, len(tiles)
    out = ['; généré par tools/gen_gmcone.py : ne pas modifier',
           'GC_T0 = $%02X' % T0, 'GC_N = %d' % len(tiles), 'GC_R0 = %d' % R0, 'GC_R1 = %d' % R1,
           'gc_chr:                         ; plan 0 seul (couleur 1)']
    for t in tiles:
        out.append('        .byte %s' % ','.join('$%02X' % v for v in t))
    out.append('gc_map:                         ; rangées GC_R0 à GC_R1, 32 colonnes')
    for row in mp:
        out.append('        .byte %s' % ','.join('$%02X' % v for v in row))
    with open(os.path.join(ROOT, 'src', 'gmcone.inc'), 'w') as f:
        f.write('\n'.join(out) + '\n')
    print('cônes : %d tuiles' % len(tiles))


if __name__ == '__main__':
    main()
