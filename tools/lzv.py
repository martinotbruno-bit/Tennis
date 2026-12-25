#!/usr/bin/env python3
"""Royal Martinot — compression des images (3.89 : « LZB », au bit près ;
3.86 à 3.88 : LZ à l'octet). Format de vram_unlz (crt0.s) : décompression
vers le PPU, fenêtre de 128 octets (vram_buf, libre pendant les chargements :
rendu coupé, la NMI n'y touche pas).

Le flux mêle des octets (littéraux, décalages) et des bits, pris huit par
huit dans un octet du flux lu au moment où il en faut (bit de poids fort
d'abord). Nombres : gamma d'Elias entrelacé (v = 1 ; tant qu'un bit 1 est
lu, v = 2 v + bit suivant ; un bit 0 termine), soit 2 k - 1 bits pour un
nombre de k bits ; 16 bits au plus.

Au départ : état « après copie », sans dernier décalage (la première copie
est toujours à nouveau décalage).
  après copie     : bit 0 -> littéraux ; bit 1 -> copie à nouveau décalage
  littéraux       : n (gamma), puis n octets ; ensuite bit 0 -> copie au
                    dernier décalage, longueur (gamma) ; bit 1 -> copie à
                    nouveau décalage
  nouveau décalage: octet o (0-127 : décalage o + 1 ; 128 et plus : fin),
                    puis longueur - 1 (gamma), 2 au moins
Les copies peuvent se chevaucher. Découpage par programmation dynamique
(deux états par position : fini par des littéraux ou par une copie)."""

WIN = 128
LMAX = 0xFFFF


def gbits(v):
    return 2 * v.bit_length() - 1


def _matches(d):
    """ml[o][i] : longueur commune de d[i:] et d[i - o:] (o de 1 à WIN)"""
    n = len(d)
    ml = [None] * (WIN + 1)
    for o in range(1, WIN + 1):
        a = [0] * (n + 1)
        for i in range(n - 1, o - 1, -1):
            if d[i] == d[i - o]:
                a[i] = a[i + 1] + 1
        ml[o] = a
    return ml


def encode(d):
    d = list(d)
    n = len(d)
    INF = 1 << 60
    ml = _matches(d) if n else None
    # meilleure copie (décalage constant : 8 bits) à chaque position
    bestl, besto = [0] * (n + 1), [0] * (n + 1)
    for i in range(n):
        bl, bo = 0, 0
        for o in range(1, min(WIN, i) + 1):
            k = ml[o][i]
            if k > bl:
                bl, bo = k, o
        bestl[i], besto[i] = min(bl, LMAX), bo
    # états : (coût en bits, dernier décalage, précédent)
    LC = [INF] * (n + 1); LO = [1] * (n + 1); LP = [None] * (n + 1)
    MC = [INF] * (n + 1); MO = [1] * (n + 1); MP = [None] * (n + 1)
    MC[0] = 0
    MO[0] = 0                           # pas encore de décalage
    # littéraux : depuis un état « copie » j vers i ; coût 1 + g(i - j) + 8 (i - j)
    # pour chaque tranche de longueurs [2^b, 2^(b+1)), le meilleur j est celui
    # qui minimise MC[j] - 8 j : suivi tranche par tranche (fenêtres glissantes)
    from collections import deque
    NB = max(1, n.bit_length() + 1)
    dq = [deque() for _ in range(NB)]
    added = [0] * NB                    # prochain j à entrer dans la tranche b
    for i in range(n + 1):
        if i > 0:
            # littéraux finissant en i (tous les MC[j], j < i, sont définitifs)
            for b in range(NB):
                lo_len, hi_len = 1 << b, (1 << (b + 1)) - 1
                jmax, jmin = i - lo_len, max(0, i - hi_len)
                if jmax < 0:
                    break
                q = dq[b]
                while added[b] <= jmax:
                    j = added[b]; added[b] += 1
                    if MC[j] < INF:
                        v = MC[j] - 8 * j
                        while q and q[-1][0] >= v:
                            q.pop()
                        q.append((v, j))
                while q and q[0][1] < jmin:
                    q.popleft()
                if q:
                    v, j = q[0]
                    c = v + 8 * i + 1 + gbits(i - j)
                    if c < LC[i]:
                        LC[i], LO[i], LP[i] = c, MO[j], ('l', j)
        if i == n:
            break
        # copies partant de i
        bl, bo = bestl[i], besto[i]
        if LC[i] < INF:
            o = LO[i]
            if 0 < o <= i:
                k = min(ml[o][i], LMAX)
                for L in _lens(k, 1):
                    c = LC[i] + 1 + gbits(L)
                    if c < MC[i + L]:
                        MC[i + L], MO[i + L], MP[i + L] = c, o, ('r', i, L)
        if bl >= 2:
            for src, sc in (('L', LC[i]), ('M', MC[i])):
                if sc >= INF:
                    continue
                for L in _lens(bl, 2):
                    c = sc + 9 + gbits(L - 1)
                    if c < MC[i + L]:
                        MC[i + L], MO[i + L], MP[i + L] = c, bo, ('n' + src, i, L, bo)
    # fin : bit 1 + octet $80
    if LC[n] + 9 <= MC[n] + 9 and LC[n] < INF:
        st = 'L'
    else:
        st = 'M'
    # remontée
    toks = []
    i = n
    while i > 0 or st == 'L':
        if st == 'L':
            kind, j = LP[i]
            toks.append(('lit', j, i))
            i, st = j, 'M'
        else:
            p = MP[i]
            if p[0] == 'r':
                toks.append(('rep', p[2]))
                i, st = p[1], 'L'
            else:
                toks.append(('new', p[3], p[2]))
                i, st = p[1], p[0][1]
    toks.reverse()
    out = _emit(d, toks)
    assert decode(out) == d, 'lzv : aller-retour faux'
    return out


def _lens(k, lo):
    """longueurs à essayer jusqu'à k : toutes jusqu'à 64, puis les bornes des
    tranches du gamma et k"""
    if k <= 64:
        return range(lo, k + 1)
    s = set(range(lo, 65))
    p = 64
    while p * 2 - 1 < k:
        s.add(p * 2 - 1); s.add(p * 2)
        p *= 2
    s.add(k)
    return sorted(x for x in s if lo <= x <= k)


class _BW:
    def __init__(self):
        self.out = []
        self.bpos = None
        self.nb = 0

    def bit(self, b):
        if self.nb == 0:
            self.bpos = len(self.out)
            self.out.append(0)
            self.nb = 8
        self.nb -= 1
        if b:
            self.out[self.bpos] |= 1 << self.nb

    def byte(self, v):
        self.out.append(v & 255)

    def gamma(self, v):
        assert 1 <= v <= LMAX
        k = v.bit_length()
        for s in range(k - 2, -1, -1):
            self.bit(1)
            self.bit((v >> s) & 1)
        self.bit(0)


def _emit(d, toks):
    w = _BW()
    st = 'M'
    for t in toks:
        if t[0] == 'lit':
            assert st == 'M'
            w.bit(0)
            j, i = t[1], t[2]
            w.gamma(i - j)
            for v in d[j:i]:
                w.byte(v)
            st = 'L'
        elif t[0] == 'rep':
            assert st == 'L'
            w.bit(0)
            w.gamma(t[1])
            st = 'M'
        else:
            w.bit(1)
            w.byte(t[1] - 1)
            w.gamma(t[2] - 1)
            st = 'M'
    w.bit(1)
    w.byte(0x80)
    return w.out


def decode(r):
    r = list(r)
    out = []
    pos = [0]
    bb = [0, 0]                         # octet de bits, bits restants

    def byte():
        v = r[pos[0]]
        pos[0] += 1
        return v

    def bit():
        if bb[1] == 0:
            bb[0] = byte()
            bb[1] = 8
        bb[1] -= 1
        return (bb[0] >> bb[1]) & 1

    def gamma():
        v = 1
        while bit():
            v = v * 2 + bit()
        return v

    last = None
    st = 'M'
    while True:
        if st == 'M':
            if bit() == 0:
                n = gamma()
                for _ in range(n):
                    out.append(byte())
                st = 'L'
                continue
        else:
            if bit() == 0:
                n = gamma()
                for _ in range(n):
                    out.append(out[-last])
                st = 'M'
                continue
        o = byte()
        if o >= 0x80:
            return out
        last = o + 1
        n = gamma() + 1
        for _ in range(n):
            out.append(out[-last])
        st = 'M'


if __name__ == '__main__':
    import random, sys
    random.seed(1)
    for t in range(300):
        n = random.choice([0, 1, 2, 5, 50, 300, 2000])
        a = random.choice([2, 4, 256])
        d = [random.randrange(a) for _ in range(n)]
        if random.random() < .3:
            d = d + d[:min(len(d), 100)] * 3
        encode(d)
    print('ok')


# ---------------------------------------------------------------------------
# (3.89) variante à grande fenêtre pour les tuiles HD (vram_unlzw, unlzw.s) :
# les copies relisent la mémoire du PPU (rendu coupé), donc remontent aussi
# loin qu'on veut. Le flux commence par l'adresse PPU de destination (2
# octets, poids faible d'abord) ; décalages : octet o de 0 à $7E (o + 1) ;
# $7F : fin ; $80 à $FF : 7 bits bas, puis h (gamma) : 128 + ((h - 1) << 7
# | (o & $7F)).

def ocost(o):
    return 8 if o < 128 else 8 + gbits(((o - 128) >> 7) + 1)


def encode_w(d, addr, lam=0, lmin=2):
    d = list(d)
    n = len(d)
    INF = 1 << 60
    # candidats : chaînes sur 2 octets (les plus récents d'abord)
    heads = {}
    cands = [()] * (n + 1)              # meilleure copie par classe de distance (coût du décalage)
    for i in range(n):
        key = (d[i], d[i + 1]) if i + 1 < n else None
        if key is not None:
            lst = heads.setdefault(key, [])
            best = {}
            for j in reversed(lst[-400:]):
                o = i - j
                k = 2
                while i + k < n and d[j + k] == d[i + k] and k < LMAX:
                    k += 1
                cb = ocost(o)
                if k > best.get(cb, (0, 0))[0]:
                    best[cb] = (k, o)
            # garder les classes qui allongent la copie (moins chères d'abord)
            cs, top = [], 0
            for cb in sorted(best):
                k, o = best[cb]
                if k > top:
                    cs.append((k, o, cb)); top = k
            cands[i] = tuple(cs)
            lst.append(i)

    def rep_len(i, o):
        k = 0
        while i + k < n and d[i + k] == d[i + k - o] and k < LMAX:
            k += 1
        return k

    from collections import deque
    LC = [INF] * (n + 1); LO = [0] * (n + 1); LP = [None] * (n + 1)
    MC = [INF] * (n + 1); MO = [0] * (n + 1); MP = [None] * (n + 1)
    MC[0] = 0
    NB = max(1, n.bit_length() + 1)
    dq = [deque() for _ in range(NB)]
    added = [0] * NB
    for i in range(n + 1):
        if i > 0:
            for b in range(NB):
                lo_len, hi_len = 1 << b, (1 << (b + 1)) - 1
                jmax, jmin = i - lo_len, max(0, i - hi_len)
                if jmax < 0:
                    break
                q = dq[b]
                while added[b] <= jmax:
                    j = added[b]; added[b] += 1
                    if MC[j] < INF:
                        v = MC[j] - 8 * j
                        while q and q[-1][0] >= v:
                            q.pop()
                        q.append((v, j))
                while q and q[0][1] < jmin:
                    q.popleft()
                if q:
                    v, j = q[0]
                    c = v + 8 * i + 1 + gbits(i - j) + lam
                    if c < LC[i]:
                        LC[i], LO[i], LP[i] = c, MO[j], ('l', j)
        if i == n:
            break
        if LC[i] < INF and LO[i]:
            o = LO[i]
            for L in _lens(rep_len(i, o), 1):
                c = LC[i] + 1 + gbits(L) + lam
                if c < MC[i + L]:
                    MC[i + L], MO[i + L], MP[i + L] = c, o, ('r', i, L)
        for bl, bo, ob in cands[i]:
            for src, sc in (('L', LC[i]), ('M', MC[i])):
                if sc >= INF:
                    continue
                for L in _lens(bl, lmin) if bl >= lmin else ():
                    c = sc + 1 + ob + gbits(L - 1) + lam
                    if c < MC[i + L]:
                        MC[i + L], MO[i + L], MP[i + L] = c, bo, ('n' + src, i, L, bo)
    st = 'L' if LC[n] <= MC[n] else 'M'
    toks = []
    i = n
    while i > 0 or st == 'L':
        if st == 'L':
            _, j = LP[i]
            toks.append(('lit', j, i)); i, st = j, 'M'
        else:
            p = MP[i]
            if p[0] == 'r':
                toks.append(('rep', p[2])); i, st = p[1], 'L'
            else:
                toks.append(('new', p[3], p[2])); i, st = p[1], p[0][1]
    toks.reverse()
    w = _BW()
    w.byte(addr & 255); w.byte(addr >> 8)
    st = 'M'
    for t in toks:
        if t[0] == 'lit':
            w.bit(0); j, i = t[1], t[2]; w.gamma(i - j)
            for v in d[j:i]:
                w.byte(v)
            st = 'L'
        elif t[0] == 'rep':
            w.bit(0); w.gamma(t[1]); st = 'M'
        else:
            w.bit(1)
            o = t[1]
            if o < 128:
                w.byte(o - 1)
            else:
                o -= 128
                w.byte(0x80 | (o & 0x7F)); w.gamma((o >> 7) + 1)
            w.gamma(t[2] - 1); st = 'M'
    w.bit(1); w.byte(0x7F)
    out = w.out
    a, dd = decode_w(out)
    assert a == addr and dd == d, 'lzv : aller-retour faux (grande fenêtre)'
    return out


def decode_w(r):
    r = list(r)
    out = []
    pos = [2]
    bb = [0, 0]

    def byte():
        v = r[pos[0]]; pos[0] += 1; return v

    def bit():
        if bb[1] == 0:
            bb[0] = byte(); bb[1] = 8
        bb[1] -= 1
        return (bb[0] >> bb[1]) & 1

    def gamma():
        v = 1
        while bit():
            v = v * 2 + bit()
        return v

    last, st = None, 'M'
    while True:
        if st == 'M':
            if bit() == 0:
                for _ in range(gamma()):
                    out.append(byte())
                st = 'L'; continue
        else:
            if bit() == 0:
                for _ in range(gamma()):
                    out.append(out[-last])
                st = 'M'; continue
        o = byte()
        if o == 0x7F:
            return r[0] | (r[1] << 8), out
        if o >= 0x80:
            last = 128 + ((o & 0x7F) | ((gamma() - 1) << 7))
        else:
            last = o + 1
        for _ in range(gamma() + 1):
            out.append(out[-last])
        st = 'M'
