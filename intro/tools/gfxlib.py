"""Londres 1903 — boîte à outils graphique : toile NES (256 x 240, couleurs
0 à 3, une palette par bloc de 16 x 16), découpe en tuiles, compression,
sprites en pixel art."""
import numpy as np

W, H = 256, 240


class Canvas:
    def __init__(self, w=W, h=H, fill=0):
        self.w, self.h = w, h
        self.px = np.full((h, w), fill, np.uint8)
        self.pal = np.zeros((h // 16, w // 16), np.uint8)

    # --- palettes par zones (blocs de 16 px) ---
    def pal_rect(self, x0, y0, x1, y1, p):
        self.pal[y0 // 16:(y1 + 15) // 16, x0 // 16:(x1 + 15) // 16] = p

    # --- primitives ---
    def put(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.px[y, x] = c

    def rect(self, x, y, w, h, c):
        x0, y0, x1, y1 = max(x, 0), max(y, 0), min(x + w, self.w), min(y + h, self.h)
        if x1 > x0 and y1 > y0:
            self.px[y0:y1, x0:x1] = c

    def hline(self, x, y, w, c):
        self.rect(x, y, w, 1, c)

    def vline(self, x, y, h, c):
        self.rect(x, y, 1, h, c)

    def frame(self, x, y, w, h, c):
        self.hline(x, y, w, c); self.hline(x, y + h - 1, w, c)
        self.vline(x, y, h, c); self.vline(x + w - 1, y, h, c)

    def ellipse(self, cx, cy, rx, ry, c):
        for y in range(int(cy - ry), int(cy + ry) + 1):
            dy = (y - cy) / ry if ry else 0
            if abs(dy) > 1:
                continue
            dx = rx * (1 - dy * dy) ** 0.5
            for x in range(int(round(cx - dx)), int(round(cx + dx)) + 1):
                self.put(x, y, c)

    def poly(self, pts, c):
        """polygone plein (règle pair-impair, centres des pixels)"""
        ys = [p[1] for p in pts]
        for y in range(int(min(ys)), int(max(ys)) + 1):
            yc = y + 0.5
            xs = []
            n = len(pts)
            for i in range(n):
                (x0, y0), (x1, y1) = pts[i], pts[(i + 1) % n]
                if (y0 <= yc < y1) or (y1 <= yc < y0):
                    xs.append(x0 + (yc - y0) * (x1 - x0) / (y1 - y0))
            xs.sort()
            for a, b in zip(xs[::2], xs[1::2]):
                for x in range(int(round(a)), int(round(b))):
                    self.put(x, y, c)

    def line(self, x0, y0, x1, y1, c, w=1):
        n = int(max(abs(x1 - x0), abs(y1 - y0))) + 1
        for i in range(n + 1):
            t = i / n
            x, y = round(x0 + (x1 - x0) * t), round(y0 + (y1 - y0) * t)
            self.rect(x - w // 2, y - w // 2, w, w, c)

    def art(self, x, y, rows, cmap=None, scale=1):
        """dessin en caractères : '.' transparent, chiffres = couleurs"""
        for j, r in enumerate(rows):
            for i, ch in enumerate(r):
                if ch == '.' or ch == ' ':
                    continue
                c = int(ch) if cmap is None else cmap[ch]
                self.rect(x + i * scale, y + j * scale, scale, scale, c)

    def dither(self, x, y, w, h, c, phase=0):
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                if (xx + yy + phase) % 2 == 0:
                    self.put(xx, yy, c)


# --- tuiles ---
def tile_bytes(px):
    """8 x 8 couleurs -> 16 octets (deux plans)"""
    b = bytearray(16)
    for y in range(8):
        lo = hi = 0
        for x in range(8):
            v = int(px[y][x])
            lo = (lo << 1) | (v & 1)
            hi = (hi << 1) | (v >> 1)
        b[y], b[y + 8] = lo, hi
    return bytes(b)


def pack_tiles(tiles):
    """format de vram_tiles : nombre (16 bits), puis par tuile un masque de
    16 bits (bit à 1 : octet répété) et les octets nouveaux"""
    out = bytearray([len(tiles) & 255, len(tiles) >> 8])
    last = 0
    for t in tiles:
        m = 0
        body = bytearray()
        for i, v in enumerate(t):
            if v == last:
                m |= 1 << (15 - i)
            else:
                body.append(v)
                last = v
        out += bytes([m >> 8, m & 255]) + body
    return bytes(out)


def rle(data):
    """RLE de vram_unrle : 0-127 n+1 littéraux, 128-254 répétition (n-125), 255 fin"""
    out = bytearray()
    i, n = 0, len(data)
    lit = bytearray()

    def flush():
        while lit:
            k = min(len(lit), 128)
            out.append(k - 1)
            out.extend(lit[:k])
            del lit[:k]
    while i < n:
        j = i
        while j < n and data[j] == data[i] and j - i < 129:
            j += 1
        if j - i >= 3:
            flush()
            out += bytes([j - i + 125, data[i]])
            i = j
        else:
            lit.append(data[i])
            i += 1
    flush()
    out.append(255)
    return bytes(out)


def attr_bytes(pal):
    """palettes des blocs de 16 px (15 x 16) -> 64 octets d'attributs"""
    a = bytearray(64)
    for by in range(8):
        for bx in range(8):
            v = 0
            for k, (dy, dx) in enumerate(((0, 0), (0, 1), (1, 0), (1, 1))):
                y, x = by * 2 + dy, bx * 2 + dx
                p = int(pal[y][x]) if y < pal.shape[0] else 0
                v |= p << (2 * k)
            a[by * 8 + bx] = v
    return bytes(a)


class TileSet:
    """tuiles du fond d'une scène (dédoublonnées), à partir de first ;
    reserve() place une tuile à un numéro imposé (rangée « pont » du split)"""
    def __init__(self, first=0, limit=192, fixed=None):
        self.first, self.limit = first, limit
        self.slots, self.index = {}, {}
        self.bridge = {}                   # octets -> numéro imposé
        self.fixed = fixed or {}           # octets -> numéro (police...)
        self.next = 0

    @property
    def tiles(self):
        n = max(self.slots) + 1 if self.slots else 0
        return [self.slots.get(i, bytes(16)) for i in range(n)]

    def reserve(self, b, num):
        self.bridge[b] = num
        if b not in self.index:
            self.index[b] = num
        self.slots[num - self.first] = b

    def add(self, b, bridge=False):
        if bridge and b in self.bridge:
            return self.bridge[b]
        if b in self.fixed:
            return self.fixed[b]
        if b not in self.index:
            while self.next in self.slots:
                self.next += 1
            assert self.next < self.limit, 'trop de tuiles'
            self.index[b] = self.first + self.next
            self.slots[self.next] = b
        return self.index[b]


def canvas_to_nt(cv, ts, x0=0, ts2=None, split=0):
    """écran de 32 x 30 tuiles depuis la colonne x0 (pixels) de la toile ;
    avec split, les rangées à partir de split prennent leurs tuiles dans ts2
    (table $1000, après les sprites)"""
    nt = bytearray()
    for ty in range(30):
        t = ts2 if (split and ty >= split) else ts
        for tx in range(32):
            blk = cv.px[ty * 8:ty * 8 + 8, x0 + tx * 8:x0 + tx * 8 + 8]
            nt.append(t.add(tile_bytes(blk), bridge=bool(split) and ty == split - 1))
    return bytes(nt) + attr_bytes(cv.pal[:, x0 // 16:x0 // 16 + 16])


# --- sprites ---
class SprSet:
    """tuiles de sprites (table $1000) et méta-sprites"""
    def __init__(self):
        self.tiles, self.index = [], {}
        self.metas = {}

    def tile(self, px):
        b = tile_bytes(px)
        # (miroir horizontal : la même tuile retournée)
        fl = tile_bytes([row[::-1] for row in px])
        if b in self.index:
            return self.index[b], 0
        if fl in self.index:
            return self.index[fl], 0x40
        self.index[b] = len(self.tiles)
        self.tiles.append(b)
        assert len(self.tiles) <= 256, 'trop de tuiles de sprites'
        return self.index[b], 0

    def meta(self, name, rows, pal, ox=None, oy=None):
        """méta-sprite d'après un dessin en caractères (0 transparent) ;
        origine : bas au milieu (pieds) par défaut"""
        h = len(rows)
        w = max(len(r) for r in rows)
        w8, h8 = (w + 7) // 8 * 8, (h + 7) // 8 * 8
        grid = [[0] * w8 for _ in range(h8)]
        for j, r in enumerate(rows):
            for i, ch in enumerate(r):
                if ch not in '. ':
                    grid[j + (h8 - h)][i] = int(ch)
        ox = w8 // 2 if ox is None else ox
        oy = h8 if oy is None else oy
        parts = []
        for ty in range(h8 // 8):
            for tx in range(w8 // 8):
                blk = [row[tx * 8:tx * 8 + 8] for row in grid[ty * 8:ty * 8 + 8]]
                if not any(any(v for v in row) for row in blk):
                    continue
                t, fl = self.tile(blk)
                parts.append((tx * 8 - ox, ty * 8 - oy, t, pal | fl))
        self.metas[name] = parts
        return parts


def s_bytes(label, data):
    out = ['%s:' % label]
    for i in range(0, len(data), 32):
        out.append('    .byte ' + ','.join('$%02X' % v for v in data[i:i + 32]))
    return '\n'.join(out) + '\n'
