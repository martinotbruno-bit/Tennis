#!/usr/bin/env python3
"""(3.54) Tuiles de l'entrée du Grand Martinot (gmshow.c) : décor ($60..,
table $0000) et effets (sprites $38..$3B, les médailles, inutiles ici).
Chaque tuile : 8 rangées de 8 couleurs (0 à 3). Écrit src/gmshow_chr.h."""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def rot(t, k):
    return [r[-k:] + r[:-k] for r in t]


FAN = ['22222222', '23322332', '23322332', '21111112', '21111112', '21111112', '22222222', '00000000']
UP = ['32322323', '23322332', '23322332', '21111112', '21111112', '22222222', '22222222', '00000000']
BG = [
    ('FAN', FAN), ('FAN2', rot(FAN, 2)), ('UP', UP), ('UP2', rot(UP, 2)),
    ('HL', ['00000000'] * 3 + ['11111111', '22222222'] + ['00000000'] * 3),
    ('EL', ['12333333'] * 8), ('CC', ['33333333'] * 8), ('ER', ['33333321'] * 8),
    ('STT', ['11111111', '11111111'] + ['22222222'] * 6), ('STF', ['22222222'] * 8),
    ('ST1', ['22222222', '22233222', '22333222', '22233222', '22233222', '22233222', '22333322', '22222222']),
    ('TF', ['11111111'] * 8), ('TI', ['22222222'] * 8),
    ('WL', ['00000000'] * 6 + ['33333333', '00000000']),
]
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
