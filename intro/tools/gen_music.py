#!/usr/bin/env python3
"""Londres 1903 — musiques : tables de notes et morceaux -> src/music_data.s.

Notation d'une voie : jetons séparés par des espaces.
  C#5.2   note (durée en pas)      r.2   silence
  @d,v,k  instrument (rapport, volume, trames par cran)
  |:      point de boucle          :|    retour (boucle)
  h s k   bruit : charleston, caisse claire, grosse caisse (durée .n)
Le triangle sonne une octave plus bas : on écrit la hauteur réelle.
"""
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CPU = 1789773.0
NAMES = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}
NOISE = {'h': 0x12, 's': 0x06, 'k': 0x0C, 'x': 0x03}   # bit 4 : mode court


def midi(n):
    m = re.fullmatch(r'([A-G])([#b]?)(\d)', n)
    v = NAMES[m.group(1)] + (1 if m.group(2) == '#' else -1 if m.group(2) == 'b' else 0)
    return 12 * (int(m.group(3)) + 1) + v


def note_tables():
    lo, hi = [], []
    for i in range(80):
        f = 440.0 * 2 ** ((i + 36 - 69) / 12.0)
        p = max(8, min(2047, int(round(CPU / (16 * f) - 1))))
        lo.append(p & 255)
        hi.append(p >> 8)
    return lo, hi


def voice(src, step, tri=False, noise=False):
    out, total = [], 0
    for t in src.split():
        if t == '|:':
            out.append(0xFD)
            continue
        if t == ':|':
            out.append(0xFE)
            continue
        if t == 'end':
            out.append(0xFF)
            continue
        if t.startswith('@'):
            d, v, k = (int(x) for x in t[1:].split(','))
            out += [0xF0, d, v, k]
            continue
        name, _, dur = t.partition('.')
        frames = int(float(dur or 1) * step)
        total += frames
        while frames > 0:
            f = min(frames, 250)
            frames -= f
            if name == 'r':
                out += [0x50, f]
            elif noise:
                out += [NOISE[name], f]
            else:
                idx = midi(name) - 36 + (12 if tri else 0)
                assert 0 <= idx < 80, t
                out += [idx, f]
                name = 'r'          # (suite d'une note trop longue : silence)
    if out[-1] not in (0xFE, 0xFF):
        out.append(0xFF)
    return out, total


# --- accords -> accompagnement --------------------------------------------
CH = {'D': ('D', 'F#', 'A'), 'G': ('G', 'B', 'D'), 'A': ('A', 'C#', 'E'), 'A7': ('A', 'C#', 'G'),
      'C': ('C', 'E', 'G'), 'Em': ('E', 'G', 'B'), 'Am': ('A', 'C', 'E'), 'B7': ('B', 'D#', 'A'),
      'F': ('F', 'A', 'C'), 'E': ('E', 'G#', 'B'), 'Bm': ('B', 'D', 'F#'), 'D7': ('D', 'F#', 'C'),
      'G7': ('G', 'B', 'F')}


def waltz(chords, bo=2, co=4):
    """valse : basse sur le 1er temps, accord (tierce) sur 2 et 3."""
    b, c = [], []
    for ch in chords:
        r, t, f = CH[ch]
        b += ['%s%d.2' % (r, bo), '%s%d.2' % (f, bo), '%s%d.2' % (f, bo)]
        c += ['r.2', '%s%d.2' % (t, co), '%s%d.2' % (t, co)]
    return ' '.join(b), ' '.join(c)


def march(chords, bo=2, co=4, beats=4, unit=2):
    b, c = [], []
    for ch in chords:
        r, t, f = CH[ch]
        for k in range(beats):
            b.append('%s%d.%d' % (r if k % 2 == 0 else f, bo, unit))
            c.append('%s%d.%d' % (t, co, unit) if k % 2 else 'r.%d' % unit)
    return ' '.join(b), ' '.join(c)


def song(step, p1, p2, tri, noi, loop=True, check=True):
    pre = '|: ' if loop else ''
    post = ' :|' if loop else ' end'
    vs = [voice(pre + p1 + post, step), voice(pre + p2 + post, step),
          voice(pre + tri + post, step, tri=True), voice(pre + noi + post, step, noise=True)]
    lens = [v[1] for v in vs]
    if check:
        assert len(set(lens)) == 1, lens
    return [v[0] for v in vs]


SONGS = []

# 1 — promenade : valse joyeuse en ré majeur
A1 = ('D5.2 F#5.2 A5.2 A5.4 F#5.2 G5.2 B5.2 D6.2 D6.4 B5.2 '
      'A5.2 F#5.2 D5.2 E5.2 F#5.2 G5.2 F#5.4 E5.2 E5.6 ')
A2 = ('D5.2 F#5.2 A5.2 A5.4 F#5.2 G5.2 B5.2 D6.2 D6.4 B5.2 '
      'A5.2 C#6.2 E6.2 D6.2 A5.2 F#5.2 E5.2 C#5.2 E5.2 D5.6 ')
B1 = ('B5.2 A5.2 G5.2 F#5.4 G5.2 A5.2 G5.2 F#5.2 E5.6 '
      'A5.2 G5.2 F#5.2 E5.4 F#5.2 G5.2 F#5.2 E5.2 D5.2 E5.2 A5.2 ')
CA = ['D', 'D', 'G', 'G', 'D', 'A', 'A', 'A', 'D', 'D', 'G', 'G', 'A', 'D', 'A', 'D']
CB = ['G', 'D', 'A', 'A', 'D', 'G', 'D', 'A7']
b1, c1 = waltz(CA + CB + CA)
SONGS.append(song(9,
    '@2,9,4 ' + A1 + A2 + '@1,8,4 ' + B1 + '@2,9,4 ' + A1 + A2,
    '@1,4,3 ' + c1,
    b1,
    ('@0,3,1 ' + 'r.2 h.2 h.2 ' * 15 + 'r.2 h.2 h.1 h.1 ') * 2 + '@0,3,1 ' + 'r.2 h.2 h.2 ' * 7 + 'r.2 h.1 h.1 h.1 h.1 '))

# 2 — l'invasion : mi mineur, rampant et pressé
R1 = 'E4.1 r.1 E4.1 F4.1 E4.1 r.1 D#4.1 E4.1 G4.1 r.1 F#4.1 r.1 F4.1 r.1 E4.2 '
R2 = 'B4.1 r.1 B4.1 C5.1 B4.1 r.1 A#4.1 B4.1 D5.1 r.1 C#5.1 r.1 C5.1 r.1 B4.2 '
R3 = 'E5.1 D#5.1 E5.1 r.1 G5.1 F#5.1 F5.1 E5.1 D#5.2 B4.2 r.4 '
RB = 'E2.1 r.1 B2.1 r.1 E3.1 r.1 B2.1 r.1 '
SONGS.append(song(7,
    '@0,9,2 ' + R1 * 2 + R2 + R1 + R3 + R1,
    '@1,4,0 ' + 'B3.8 r.8 ' * 2 + 'F#4.8 r.8 B3.8 r.8 A#3.8 B3.8 B3.8 r.8 ',
    (RB * 4 + 'B2.1 r.1 F#3.1 r.1 B3.1 r.1 F#3.1 r.1 ' * 2 + RB * 2 + 'E2.2 F2.2 F#2.2 G2.2 ' * 2 + RB * 2),
    '@0,5,1 ' + 'h.1 h.1 x.1 h.1 ' * 24))

# 3 — le héros : fanfare en ut
H1 = ('G4.1 G4.1 G4.1 C5.3 r.1 G4.1 C5.1 E5.1 G5.2 r.2 E5.1 F5.1 '
      'G5.2 A5.2 G5.2 E5.2 C5.2 E5.2 D5.4 '
      'G4.1 G4.1 G4.1 C5.3 r.1 G4.1 C5.1 E5.1 G5.2 r.2 A5.1 B5.1 '
      'C6.2 B5.2 A5.2 G5.2 F5.2 D5.2 C5.4 ')
bh, ch = march(['C', 'C', 'G', 'G', 'C', 'C', 'G7', 'C'], bo=2, co=3)
# (accompagnement une octave sous la mélodie, doux et qui s'éteint : plus de
# battement entre les deux voies carrées ; batterie allégée)
SONGS.append(song(8, '@2,9,5 ' + H1, '@1,3,3 ' + ch, bh,
                  '@0,4,2 ' + 'k.2 r.2 s.2 r.2 ' * 8))

# 4 — la grande chasse : galop en sol
G1 = ('G5.2 B5.2 D6.2 B5.2 C6.2 A5.2 F#5.2 A5.2 G5.2 B5.2 D6.2 G6.2 F#6.2 D6.2 A5.4 '
      'E6.2 C6.2 A5.2 C6.2 D6.2 B5.2 G5.2 B5.2 A5.2 G5.2 F#5.2 A5.2 G5.4 r.4 ')
G2 = ('B5.1 C6.1 D6.2 D6.2 D6.2 E6.1 D6.1 C6.2 C6.2 C6.2 A5.1 B5.1 C6.2 C6.2 E6.2 D6.2 B5.2 G5.4 '
      'B5.1 C6.1 D6.2 D6.2 D6.2 E6.1 D6.1 C6.2 C6.2 C6.2 A5.2 D6.2 F#5.2 A5.2 G5.4 r.4 ')
bg, cg = march(['G', 'D', 'G', 'D', 'C', 'G', 'D', 'G', 'G', 'C', 'Am', 'G', 'G', 'C', 'D7', 'G'],
               bo=2, co=4, beats=4, unit=2)
SONGS.append(song(5, '@1,10,3 ' + G1 + G2, '@2,5,2 ' + cg, bg,
                  '@0,6,1 ' + 'k.2 h.2 s.2 h.2 ' * 16))

# 5 — God Save the Queen (mélodie traditionnelle, domaine public), solennel
Q = ('G4.2 G4.2 A4.2 F#4.3 G4.1 A4.2 B4.2 B4.2 C5.2 B4.3 A4.1 G4.2 A4.2 G4.2 F#4.2 G4.6 '
     'D5.2 D5.2 D5.2 D5.3 C5.1 B4.2 C5.2 C5.2 C5.2 C5.3 B4.1 A4.2 '
     'B4.2 C5.1 B4.1 A4.1 G4.1 B4.3 C5.1 D5.2 E5.1 C5.1 B4.2 A4.2 G4.6 ')
CQ = ['G', 'D', 'G', 'G', 'D', 'G', 'G', 'G', 'C', 'D', 'G', 'G', 'C', 'G']
bq = ' '.join('%s2.2 %s2.2 %s2.2' % (CH[c][0], CH[c][2], CH[c][0]) for c in CQ)
cq = ' '.join('%s4.6' % CH[c][1] for c in CQ)
SONGS.append(song(11, '@2,10,0 ' + Q, '@2,5,0 ' + cq, bq,
                  '@0,4,3 ' + 'k.2 r.4 ' * 5 + 's.1 s.1 s.1 s.1 s.1 s.1 ' + 'k.2 r.4 ' * 7 + 's.1 s.1 s.1 s.1 s.1 s.1 ',
                  loop=False))

# 6 — Royal Martinot : fanfare finale (accord tenu)
F1 = ('G4.1 G4.1 G4.1 C5.3 r.1 G4.1 C5.1 E5.1 G5.2 r.2 A5.1 B5.1 '
      'C6.2 B5.2 A5.2 G5.2 F5.2 D5.2 E5.2 G5.2 C6.16 ')
SONGS.append(song(9, '@2,10,0 ' + F1, '@2,6,0 ' + 'E4.4 r.4 G4.4 r.4 F4.8 G4.8 E4.16 ',
                  'C3.4 r.4 C3.4 r.4 F2.4 G2.4 G2.4 G2.4 C2.16 ',
                  '@0,7,3 k.4 r.4 k.4 r.4 s.1 s.1 s.1 s.1 s.1 s.1 s.1 s.1 s.1 s.1 s.1 s.1 s.1 s.1 s.1 s.1 k.4 r.12 ',
                  loop=False))


def main():
    lo, hi = note_tables()
    L = ['; généré par tools/gen_music.py : ne pas modifier',
         '.export note_lo, note_hi, song_tab',
         '.segment "RODATA"',
         'note_lo: .byte ' + ','.join('$%02X' % v for v in lo),
         'note_hi: .byte ' + ','.join('$%02X' % v for v in hi),
         'song_tab:',
         '    .word 0,0,0,0']
    for i in range(len(SONGS)):
        L.append('    .word ' + ','.join('s%d_%d' % (i + 1, k) for k in range(4)))
    size = 0
    for i, vs in enumerate(SONGS):
        for k, v in enumerate(vs):
            size += len(v)
            L.append('s%d_%d:' % (i + 1, k))
            for j in range(0, len(v), 32):
                L.append('    .byte ' + ','.join('$%02X' % b for b in v[j:j + 32]))
    with open(os.path.join(ROOT, 'src', 'music_data.s'), 'w') as f:
        f.write('\n'.join(L) + '\n')
    print('musique : %d morceaux, %d octets' % (len(SONGS), size))


if __name__ == '__main__':
    main()
