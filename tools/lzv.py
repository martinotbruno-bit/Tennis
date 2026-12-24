#!/usr/bin/env python3
"""Royal Martinot — compression LZ des images (3.86), format de vram_unlz
(crt0.s) : décompression vers le PPU, fenêtre de 128 octets (vram_buf, libre
pendant les chargements : rendu coupé, la NMI n'y touche pas).

Jetons :
  0nnnnnnn         littéraux : n + 1 octets suivent (1 à 128)
  1lllllll oooooooo copie : l + 3 octets (3 à 129) depuis o + 1 octets en
                   arrière (1 à 128 ; les copies peuvent se chevaucher)
  $FF              fin
Le découpage est optimal (programmation dynamique sur le coût en octets)."""

WIN = 128
MAXL = 129


def encode(d):
    d = bytes(d)
    n = len(d)
    INF = 1 << 30
    # meilleure copie à chaque position : longueur maximale et son décalage
    best = [(0, 0)] * n
    pos = {}
    for i in range(n):
        bl, bo = 0, 0
        lo = max(0, i - WIN)
        for j in range(i - 1, lo - 1, -1):
            k = 0
            while i + k < n and k < MAXL and d[j + k] == d[i + k]:
                k += 1
            if k > bl:
                bl, bo = k, i - j
                if k == MAXL:
                    break
        best[i] = (bl, bo)
    # coût[i] : octets pour coder d[i:] ; choix : copie de longueur 3..bl, ou
    # suite de littéraux de longueur 1..128
    cost = [INF] * (n + 1)
    how = [None] * (n + 1)
    cost[n] = 0
    for i in range(n - 1, -1, -1):
        bl, bo = best[i]
        for L in range(3, bl + 1):
            c = 2 + cost[i + L]
            if c < cost[i]:
                cost[i], how[i] = c, ('c', L, bo)
        for L in range(1, min(128, n - i) + 1):
            c = 1 + L + cost[i + L]
            if c < cost[i]:
                cost[i], how[i] = c, ('l', L)
    out, i = [], 0
    while i < n:
        h = how[i]
        if h[0] == 'c':
            out += [0x80 | (h[1] - 3), h[2] - 1]
            i += h[1]
        else:
            out.append(h[1] - 1)
            out += d[i:i + h[1]]
            i += h[1]
    out.append(0xFF)
    assert decode(out) == list(d)
    return out


def decode(r):
    out, i = [], 0
    while True:
        t = r[i]
        i += 1
        if t == 0xFF:
            return out
        if t < 0x80:
            out += r[i:i + t + 1]
            i += t + 1
        else:
            o = r[i] + 1
            i += 1
            for _ in range((t & 0x7F) + 3):
                out.append(out[-o])
