#!/usr/bin/env python3
"""(3.54) Tuiles de l'entrée du Grand Martinot (gmshow.c) : décor ($60..,
table $0000) et effets (sprites $38..$3B, les médailles, inutiles ici).
Chaque tuile : 8 rangées de 8 couleurs (0 à 3). Écrit src/gmshow_chr.h."""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def rot(t, k):
    return [r[-k:] + r[:-k] for r in t]


# (3.55) public : un spectateur par tuile (cheveux 2, visage 3, maillot 1 ;
# variante : maillot 2), assis, ou debout bras levés (ola ; 3.70 : plus haut,
# mains au-dessus de la tête, pour une vague bien visible)
FAN = ['00222200', '02333320', '00333300', '00033000', '01111110', '11111111', '11111111', '00000000']
FAN2 = [r.replace('1', '2') for r in FAN]
UP = ['30000003', '31222213', '13333331', '01333310', '00111100', '01111110', '01111110', '01111110']   # (3.70) debout, bras tendus au-dessus de la tête : la vague se voit de loin
UP2 = [r.replace('1', '2') for r in UP]
BG = [
    ('FAN', FAN), ('FAN2', FAN2), ('UP', UP), ('UP2', UP2),
    ('HL', ['00000000'] * 3 + ['11111111', '22222222'] + ['00000000'] * 3),
    ('EL', ['12333333'] * 8), ('CC', ['33333333'] * 8), ('ER', ['33333321'] * 8),
    ('STT', ['11111111', '11111111'] + ['22222222'] * 6), ('STF', ['22222222'] * 8),
    ('ST1', ['22222222', '22233222', '22333222', '22233222', '22233222', '22233222', '22333322', '22222222']),
    ('TF', ['11111111'] * 8), ('TI', ['22222222'] * 8),
    ('WL', ['00000000'] * 6 + ['33333333', '00000000']),
    # (3.54) marche : dessus biseauté, faces à liseré clair et ombre,
    # médaillon au « 1 » (2 x 2), socle tramé
    ('STL', ['01111111', '11111111', '12222222'] + ['12222222'] * 5),
    ('ST', ['11111111', '11111111'] + ['22222222'] * 6),
    ('STR', ['11111110', '11111113'] + ['22222223'] * 6),
    ('FL', ['12222222'] * 8), ('FR', ['22222223'] * 8),
    ('M1', None), ('M2', None), ('M3', None), ('M4', None),
    ('BS', ['11111111', '23232323', '32323232', '23232323', '33333333', '11111111', '32323232', '33333333']),
    # socle de la coupe : chapiteau, fût cannelé, base
    ('CAPL', ['11111111', '12222222', '22222222', '33333333', '00122222', '00122222', '00122222', '00122222']),
    ('CAPR', ['11111111', '22222221', '22222222', '33333333', '22222300', '22222300', '22222300', '22222300']),
    ('SHL', ['00121212'] * 8), ('SHR', ['21212300'] * 8),
    ('BASL', ['00122222', '01111111', '12222222', '12222222', '13333333', '11111111', '12222222', '33333333']),
    ('BASR', ['22222300', '11111110', '22222223', '22222223', '33333333', '11111111', '22222223', '33333333']),
]


def medal():
    """médaillon 16 x 16 : anneau or clair, fond or, « 1 » rouge"""
    one = ['......', '..##..', '.###..', '#.##..', '..##..', '..##..', '..##..', '..##..', '.####.']
    m = []
    for y in range(16):
        r = ''
        for x in range(16):
            d = ((x - 7.5) ** 2 + (y - 7.5) ** 2) ** 0.5
            c = '2'
            if 5.6 <= d < 7.6:
                c = '1'
            oy, ox = y - 3, x - 5
            if 0 <= oy < 9 and 0 <= ox < 6 and one[oy][ox] == '#':
                c = '3'
            r += c
        m.append(r)
    return [[r[0:8] for r in m[0:8]], [r[8:16] for r in m[0:8]], [r[0:8] for r in m[8:16]], [r[8:16] for r in m[8:16]]]


_m = medal()
BG = [(n, _m[int(n[1]) - 1] if t is None else t) for n, t in BG]
SP = [
    ('ROLL', ['00000000', '22222222', '33333333', '22222222', '22222222', '22222222', '11111111', '00000000']),
    ('FLASH', ['00000000', '00030000', '00333000', '03333300', '00333000', '00030000', '00000000', '00000000']),
    ('SPARK', ['00000000', '00000000', '00000000', '00011000', '00013000', '00000000', '00000000', '00000000']),
]


def tile(t):
    out = []
    for plane in (0, 1):
        for r in t:
            b = 0
            for x, c in enumerate(r):
                if (int(c) >> plane) & 1:
                    b |= 0x80 >> x
            out.append(b)
    return out


def main():
    lines = ['/* généré par tools/gen_gmshow.py : ne pas modifier */']
    for k, (n, _) in enumerate(BG):
        lines.append('#define G_%s 0x%02X' % (n, 0x60 + k))
    for k, (n, _) in enumerate(SP):
        lines.append('#define GS_%s 0x%02X' % (n, 0x38 + k))
    lines.append('#define G_NBG %d' % len(BG))
    lines.append('#define G_NSP %d' % len(SP))
    data = []
    for _, t in BG:
        assert len(t) == 8 and all(len(r) == 8 for r in t)
        data += tile(t)
    lines.append('static const u8 g_bg[%d] = {%s};' % (len(data), ','.join(str(v) for v in data)))
    data = []
    for _, t in SP:
        data += tile(t)
    lines.append('static const u8 g_sp[%d] = {%s};' % (len(data), ','.join(str(v) for v in data)))
    with open(os.path.join(ROOT, 'src', 'gmshow_chr.h'), 'w') as f:
        f.write('\n'.join(lines) + '\n')


if __name__ == '__main__':
    main()
