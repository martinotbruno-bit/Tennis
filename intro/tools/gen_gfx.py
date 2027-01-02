#!/usr/bin/env python3
"""Londres 1903 — graphismes de la séquence d'ouverture : scènes (fond),
personnages (sprites), police (celle du jeu). Écrit src/gfx_data.s et
src/gfx.h, et des aperçus PNG dans build/apercus."""
import os
import re
import sys
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from gfxlib import Canvas, TileSet, SprSet, canvas_to_nt, tile_bytes, pack_tiles, rle, s_bytes
import scenes
import bigart
import closeups
import sprites
import layout

ROOT = os.path.dirname(HERE)
GAME = os.path.dirname(ROOT)
OUT_S = os.path.join(ROOT, 'src', 'gfx_data.s')
OUT_H = os.path.join(ROOT, 'src', 'gfx.h')
PREV = os.path.join(ROOT, 'build', 'apercus')

# palette NES (2C02) pour les aperçus
NESPAL = [
    (84, 84, 84), (0, 30, 116), (8, 16, 144), (48, 0, 136), (68, 0, 100), (92, 0, 48), (84, 4, 0), (60, 24, 0),
    (32, 42, 0), (8, 58, 0), (0, 64, 0), (0, 60, 0), (0, 50, 60), (0, 0, 0), (0, 0, 0), (0, 0, 0),
    (152, 150, 152), (8, 76, 196), (48, 50, 236), (92, 30, 228), (136, 20, 176), (160, 20, 100), (152, 34, 32), (120, 60, 0),
    (84, 90, 0), (40, 114, 0), (8, 124, 0), (0, 118, 40), (0, 102, 120), (0, 0, 0), (0, 0, 0), (0, 0, 0),
    (236, 238, 236), (76, 154, 236), (120, 124, 236), (176, 98, 236), (228, 84, 236), (236, 88, 180), (236, 106, 100), (212, 136, 32),
    (160, 170, 0), (116, 196, 0), (76, 208, 32), (56, 204, 108), (56, 180, 204), (60, 60, 60), (0, 0, 0), (0, 0, 0),
    (236, 238, 236), (168, 204, 236), (188, 188, 236), (212, 178, 236), (236, 174, 236), (236, 174, 212), (236, 180, 176), (228, 196, 144),
    (204, 210, 120), (180, 222, 120), (168, 226, 144), (152, 226, 180), (160, 214, 228), (160, 162, 160), (0, 0, 0), (0, 0, 0),
]

# (3.72) lettres accentuées : places de la police du jeu (tools/gen_assets.py ;
# ../tools/accents.py les convertit dans les sources C)
ACCENTS = {'É': 'E', 'È': 'E', 'Ê': 'E', 'À': 'A', 'Â': 'A', 'Ç': 'C', 'Î': 'I', 'Ô': 'O', 'Ù': 'U'}   # (3.72 : sans accents, lettres de base)

def font_chars():
    """caractères ($20-$5F) des textes du scénario, l'espace en tête : la
    police n'occupe que les dernières tuiles, le reste va aux scènes"""
    used = set()
    for f in sorted(os.listdir(os.path.join(ROOT, 'src'))):
        if f.endswith('.c'):
            for m in re.finditer(r'"((?:[^"\\]|\\.)*)"', open(os.path.join(ROOT, 'src', f), encoding='utf-8').read()):
                used |= {ACCENTS.get(c, c) for c in m.group(1) if 0x20 <= ord(ACCENTS.get(c, c)) < 0x60}   # (3.72 : lettres accentuées : leur lettre de base)
    used.discard(' ')
    return [' '] + sorted(used)


FONT = font_chars()
FONT_FIRST = 256 - len(FONT)   # police : tuiles FONT_FIRST à $FF (table font_map)


def font_tiles():
    """lettres blanches (3) sur le noir du cartouche (1) : l'ombre portée de
    la police du jeu (1) se fond dans le fond, le texte reste net"""
    chr_ = open(os.path.join(GAME, 'assets', 'tiles.chr'), 'rb').read()
    out = []
    for c in FONT:
        t = chr_[ord('O' if c == '0' else c) * 16:ord('O' if c == '0' else c) * 16 + 16]   # (0 rond, sans barre : celui du O)
        px = [[((t[r] >> (7 - i)) & 1) | (((t[r + 8] >> (7 - i)) & 1) << 1) for i in range(8)] for r in range(8)]
        out.append(tile_bytes([[3 if v == 3 else 1 for v in row] for row in px]))
    return out


def preview(cv, pals, name):
    img = Image.new('RGB', (cv.w, cv.h))
    p = img.load()
    for y in range(cv.h):
        for x in range(cv.w):
            k = int(cv.px[y, x])
            pal = int(cv.pal[y // 16, x // 16])
            p[x, y] = NESPAL[pals[0] if k == 0 else pals[pal * 4 + k]]
    os.makedirs(PREV, exist_ok=True)
    img.resize((cv.w * 2, cv.h * 2), Image.NEAREST).save(os.path.join(PREV, name + '.png'))


def anim_patches(name, cvs, ts, ts2, split, fixed_s, hdr):
    """pour chaque image : les tuiles de l'écran 0 qui diffèrent d'une image
    à l'autre, en suites [adresse haute, basse, n, tuiles...], $FF à la fin"""
    def blk(c, tx, ty):
        return tile_bytes(c.px[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8])
    cells = [(tx, ty) for ty in range(30) for tx in range(32)
             if any(blk(c, tx, ty) != blk(cvs[0], tx, ty) for c in cvs[1:])]
    total = 0
    for k, c in enumerate(cvs):
        out = bytearray()
        run = []
        for i, cell in enumerate(cells + [None]):
            tx, ty = cell if cell else (-9, -9)
            if run and (i == len(cells) or ty != run[-1][1] or tx != run[-1][0] + 1):
                a = 0x2000 + run[0][1] * 32 + run[0][0]
                out += bytes([a >> 8, a & 255, len(run)]) + bytes(t for _, _, t in run)
                run = []
            if i == len(cells):
                break
            t = (ts2 if split and ty >= split else ts).add(blk(c, tx, ty), bridge=bool(split) and ty == split - 1)
            run.append((tx, ty, t))
        out.append(0xFF)
        total = max(total, len(out))
        fixed_s.append(s_bytes('_%s_a%d' % (name, k), bytes(out)))
        hdr.append('extern const u8 %s_a%d[];' % (name, k))
    hdr.append('#define %s_FRAMES %d' % (name.upper(), len(cvs)))
    print('  %s : %d images, %d cases animées, %d octets au plus' % (name, len(cvs), len(cells), total))


def build_scene(sc, cv, frames, split, fixed, SPR_N, name):
    ts = TileSet(first=0, limit=FONT_FIRST, fixed=fixed)
    ts2 = TileSet(first=SPR_N, limit=256 - SPR_N) if split else None
    if split:
        # rangée « pont » (split - 1) : mêmes tuiles aux mêmes numéros dans
        # les deux tables, la bascule de table peut arriver une ligne tôt
        # (seule la dernière ligne de pixels compte : une tuile du bas qui a
        #  la même dernière ligne peut partager le numéro)
        br, low = [], []
        for c in [cv] + frames:
            for k in range(sc.get('screens', 1)):
                for ty in range(split - 1, 30):
                    for tx in range(32):
                        y, x = ty * 8, k * 256 + tx * 8
                        b = tile_bytes(c.px[y:y + 8, x:x + 8])
                        lst = br if ty == split - 1 else low
                        if b not in lst:
                            lst.append(b)
        assert SPR_N + len(br) <= FONT_FIRST
        used = set()
        for i, b in enumerate(br):
            last = (b[7], b[15])
            m = next((l for l in low if l not in used and (l[7], l[15]) == last), None)
            if m is None:
                m = b if b not in low else bytes(7) + b[7:8] + bytes(7) + b[15:16]
                assert m not in low or m in used
            used.add(m)
            ts.reserve(b, SPR_N + i)
            ts2.reserve(m, SPR_N + i)
    nts = []
    for k in range(sc.get('screens', 1)):
        nts.append(canvas_to_nt(cv, ts, x0=k * 256, ts2=ts2, split=split))
    fs, hd = [], []
    if frames:
        anim_patches(name, [cv] + frames, ts, ts2, split, fs, hd)
    return ts, ts2, nts, fs, hd


DATA_BANKS = (0, 1)                      # (2 : le scénario ; 3 : banque fixe)


def main():
    font = font_tiles()
    fixed = {b: FONT_FIRST + i for i, b in enumerate(font)}
    # (intégration au jeu) chaque morceau (tuiles, tuiles du bas, écran) va
    # seul dans une région de layout.py ; une table en RAM de cartouche donne,
    # par scène, la banque de chacun
    regs = [(n, b, e - a - layout.RESERVE.get(n, 0)) for n, b, a, e in layout.REGIONS]
    pending = []                         # (étiquette, octets)
    scene_ix = []                        # noms des scènes, dans l'ordre de la table
    hdr = ['/* généré par tools/gen_gfx.py : ne pas modifier */', '#ifndef GFX_H', '#define GFX_H',
           '#define FONT_FIRST 0x%02X' % FONT_FIRST]
    fixed_s = []

    # segments des petites données : wd (RAM de cartouche), s1 / s2 (récit, gros plans)
    wd_s, s1_s, s2_s = [], [], []
    meta_w = 0
    S2_SCENES = ('title', 'throne', 'epilog', 'logo')                           # (palettes lues par la page de la banque 7)
    S2_ANIMS = ('ratmad', 'panic', 'hero', 'mock', 'stun', 'eager', 'throne', 'title', 'epilog', 'logo')   # (images d'animation : vig.c, royal.c)

    # police
    pending.append(('_font_chr', pack_tiles(font)))
    hdr.append('extern const u8 font_chr[];')
    fmap = bytes(FONT_FIRST + FONT.index(chr(c)) if chr(c) in FONT else FONT_FIRST for c in range(0x20, 0x60))
    wd_s.append(s_bytes('_font_map', fmap))
    hdr.append('extern const u8 font_map[];   /* code ASCII - $20 -> tuile */')

    # sprites
    ss = SprSet()
    t0, f0 = ss.tile([[1 if (j == 7 and i in (0, 7)) else 0 for i in range(8)] for j in range(8)])
    assert f0 == 0
    sprites.TILES['TILE_S0'] = t0         # sprite 0 de la coupure (deux points opaques en bas)
    sprites.build_closeup(ss)
    CU_N = len(ss.tiles)                  # (gros plans : la table $1000 au-delà est au décor)
    sprites.build(ss)
    pending.append(('_spr_chr', pack_tiles(ss.tiles)))
    hdr.append('extern const u8 spr_chr[];')
    for name, parts in ss.metas.items():
        data = bytearray([len(parts)])
        for dx, dy, t, a in parts:
            data += bytes([dx & 255, dy & 255, t, a])
        if meta_w + len(data) <= layout.W2_META:      # (lus hors des chargements : RAM de cartouche, sinon page basse du récit)
            meta_w += len(data); wd_s.append(s_bytes('_m_%s' % name, data))
        else:
            s1_s.append(s_bytes('_m_%s' % name, data))
        hdr.append('extern const u8 m_%s[];' % name)
    print('sprites    %3d tuiles, %d dessins' % (len(ss.tiles), len(ss.metas)))
    for an, v in sprites.TILES.items():
        hdr.append('#define %s 0x%02X' % (an, v))

    SPR_N = CU_N
    hdr.append('#define SPR_TILES %d   /* sprites gardés pendant un gros plan */' % SPR_N)

    # scènes
    for sc in scenes.ALL + closeups.ALL + bigart.ALL:
        cv, pals, alts = sc['draw']()
        frames = alts.pop('frames', [])     # images d'animation (toiles entières)
        split0 = sc.get('split', 0)         # rangée où le fond passe à la table $1000
        name = sc['name']
        tries = [split0] + [split0 + d for d in (1, -1, 2, -2, 3, -3, 4, 5, 6) if split0] if split0 else [0]
        for split in tries:
            try:
                ts, ts2, nts, fs, hd = build_scene(sc, cv, frames, split, fixed, SPR_N, name)
                break
            except AssertionError:
                continue
        else:
            raise AssertionError('trop de tuiles : %s' % name)
        if split != split0:
            print('  %s : bascule déplacée en rangée %d (au lieu de %d)' % (name, split, split0))
        (s2_s if name in S2_ANIMS else s1_s).extend(fs)
        hdr += hd
        items = [('_%s_chr' % name, pack_tiles(ts.tiles))]
        if split:
            items.append(('_%s_chr2' % name, pack_tiles(ts2.tiles)))
            hdr.append('extern const u8 %s_chr2[];' % name)
        items += [('_%s_nt%d' % (name, k), rle(nt)) for k, nt in enumerate(nts)]
        pending.extend(items)
        scene_ix.append((name, split, len(nts)))
        b1 = len(scene_ix) - 1
        hdr.append('#define %s_SPLIT %d' % (name.upper(), split))
        hdr.append('extern const u8 %s_chr[];' % name)
        for k in range(len(nts)):
            hdr.append('extern const u8 %s_nt%d[];' % (name, k))
        hdr.append('#define %s_BANK %d' % (name.upper(), b1))
        dst = s2_s if name in S2_SCENES else s1_s
        dst.append(s_bytes('_%s_pal' % name, bytes(pals)))
        hdr.append('extern const u8 %s_pal[];' % name)
        for an, ap in alts.items():
            dst.append(s_bytes('_%s_%s' % (name, an), bytes(ap)))
            hdr.append('extern const u8 %s_%s[];' % (name, an))
        for k in range(sc.get('screens', 1)):
            sub = Canvas(256, 240)
            sub.px[:, :] = cv.px[:, k * 256:k * 256 + 256]
            sub.pal[:, :] = cv.pal[:, k * 16:k * 16 + 16]
            preview(sub, pals, '%s_%d' % (name, k))
        print('%-10s %3d tuiles%s' % (name, len(ts.tiles), (' + %d (bas)' % len(ts2.tiles)) if split else ''))
        for an, v in sc.get('consts', {}).items():
            hdr.append('#define %s %d' % (an, v))

    # rangement : les plus gros morceaux d'abord, chacun dans la région qui
    # en garde le moins après lui (au plus juste) ; un écran (RLE) qui ne
    # tient nulle part est coupé en deux à une frontière de bloc : le début
    # (fini par $FF) dans la région la plus libre, la suite ailleurs
    # (scene_cont : load_scene enchaîne les deux)
    def attempt(order):
        load = {n: 0 for n, _, _ in regs}
        where = {}
        miss = []
        by = {n: [] for n, _, _ in regs}
        cont = {}                                    # étiquette -> (banque, étiquette de la suite)

        def best(n_bytes, skip=()):
            fit = [(cap - load[n] - n_bytes, n, b) for n, b, cap in regs if cap - load[n] >= n_bytes and n not in skip]
            return min(fit) if fit else None

        def put(label, data, n, b):
            load[n] += len(data); by[n].append(s_bytes(label, data))
            return b

        def unpack_tiles(data):
            n, i, last, out = data[0] | (data[1] << 8), 2, 0, []
            for _ in range(n):
                m = (data[i] << 8) | data[i + 1]; i += 2
                t = []
                for j in range(16):
                    if not m & (1 << (15 - j)):
                        last = data[i]; i += 1
                    t.append(last)
                out.append(t)
            assert pack_tiles(out) == bytes(data)
            return out

        def rle_cuts(data):
            i, out = 0, []
            while data[i] != 0xFF:
                out.append(i)
                i += data[i] + 2 if data[i] < 0x80 else 2
            return out

        for label, data in order:
            f = best(len(data))
            if f:
                where[label] = put(label, data, f[1], f[2])
                continue
            # coupe : la région la plus libre prend le plus grand début
            # possible, la suite va où elle tient, sinon se coupe encore
            # (3.96 : plusieurs suites, lues dans l'ordre par more, lib.c) ;
            # la police ne se coupe pas (load_scene ne lit pas de suite pour elle)
            if label == '_font_chr':
                miss.append((label, len(data)))
                continue
            rest, used, parts = bytes(data), set(), []
            while True:
                f = best(len(rest), used)
                if f and parts:
                    parts.append((rest, f[1], f[2]))
                    break
                room, n, b = max((cap - load[n], n, b) for n, b, cap in regs if n not in used)
                if room < 24 or len(parts) >= 3:     # (4 morceaux au plus)
                    parts = None
                    break
                if '_nt' in label:
                    cuts = [c for c in rle_cuts(rest) if 0 < c and c + 1 <= room]
                    if not cuts:
                        parts = None
                        break
                    cut = max(cuts)
                    head, rest = bytes(rest[:cut]) + b'\xFF', bytes(rest[cut:])
                else:                                # tuiles : flux complets (chacun repart de zéro)
                    tl = unpack_tiles(rest)
                    ks = [k for k in range(1, len(tl)) if len(pack_tiles(tl[:k])) <= room]
                    if not ks:
                        parts = None
                        break
                    k = max(ks)
                    head, rest = pack_tiles(tl[:k]), pack_tiles(tl[k:])
                parts.append((head, n, b))
                load[n] += len(head)                 # (réservé tout de suite : la suite ne s'y met pas)
                used.add(n)
            if not parts:
                miss.append((label, len(data)))
                continue
            for q, (d, n, b) in enumerate(parts):
                if q < len(parts) - 1 or len(parts) == 1:
                    load[n] -= len(d)                # (repris par put)
                lab = label if q == 0 else label + '_' + 'bcdefgh'[q - 1]
                bb = put(lab, d, n, b)
                if q == 0:
                    where[label] = bb
                else:
                    cont.setdefault(label, []).append((bb, lab))
        return load, where, miss, by, cont
    # (3.96) ordre de placement : d'abord du plus gros au plus petit ; si un
    # bloc ne tient pas, d'autres ordres (tirés d'une graine fixe : résultat
    # reproductible) jusqu'à ce que tout tienne
    # (3.96) la police d'abord, entière : load_scene ne lit que son premier
    # morceau (pas de suite pour elle) ; coupée, ses dernières lettres (S à
    # Z) manquaient aux textes
    import random
    font = [t for t in pending if t[0] == '_font_chr']
    base = font + sorted([t for t in pending if t[0] != '_font_chr'], key=lambda t: -len(t[1]))
    # (les suites sont en RAM de cartouche, W2, presque pleine : parmi les
    # ordres qui tiennent, celui qui coupe le moins)
    load, where, miss, by, cont = attempt(base)
    npc = lambda c: sum(len(v) for v in c.values())
    for k in range(1, 3000):
        if not miss and (npc(cont) <= 6 or k > 600):
            break
        o = base[1:]
        random.Random(k).shuffle(o)
        r = attempt(font + o)
        if not r[2] and (miss or npc(r[4]) < npc(cont)):
            load, where, miss, by, cont = r
    if '_font_chr' in cont:
        raise SystemExit('police coupée : load_scene ne lirait pas sa suite')
    if miss:
        raise SystemExit('plus de place pour %s ; libre : %s' % (miss, [(n, cap - load[n]) for n, _, cap in regs]))
    bk = lambda l: where[l] if l in where else 0
    tab = bytearray()
    for name, split, nnt in scene_ix:
        tab += bytes([bk('_%s_chr' % name), bk('_%s_chr2' % name), bk('_%s_nt0' % name), bk('_%s_nt1' % name)])
    wd_s.append(s_bytes('_scene_bank', bytes(tab)))
    slots = ('chr', 'chr2', 'nt0', 'nt1')
    wd_s.append('_scene_cont:\n' + ''.join(
        '    .byte $%02X, $%02X\n    .word %s\n' % (k * 4 + j, bb, lab)
        for k, (nm, _, _) in enumerate(scene_ix) for j, sl in enumerate(slots)
        for bb, lab in cont.get('_%s_%s' % (nm, sl), []))
        + '    .byte $FF\n')
    hdr.append('extern const u8 scene_cont[];   /* suites d\'écrans coupés : (scène x 4 + morceau, banque, adresse), $FF */')
    hdr.append('extern const u8 scene_bank[];   /* par scène : banques des tuiles, tuiles du bas, écrans 0 et 1 */')
    hdr.append('#define FONT_BANK %d' % where['_font_chr'])
    hdr.append('#define SPR_BANK %d' % where['_spr_chr'])
    hdr.append('#endif')
    with open(OUT_H, 'w') as f:
        f.write('\n'.join(hdr) + '\n')
    with open(OUT_S, 'w') as f:
        f.write('; généré par tools/gen_gfx.py : ne pas modifier\n')
        exports = []
        for lst in list(by.values()) + [wd_s, s1_s, s2_s]:
            for blk in lst:
                exports.append(blk.split(':')[0])
        f.write('.export ' + ', '.join(exports) + '\n')
        for n, _, _ in regs:
            f.write('.segment "G_%s"\n' % n)
            f.write(''.join(by[n]))
        for seg, lst in (('WDATA', wd_s), ('S1DATA', s1_s), ('S2DATA', s2_s)):
            f.write('.segment "%s"\n' % seg)
            f.write(''.join(lst))
    print('régions : ' + ', '.join('%s %d/%d' % (n, load[n], cap) for n, _, cap in regs))
    sz = lambda l: sum(b.count(',') + b.count('.byte') for b in l)
    print('petites données (environ) : RAM de cartouche %d, récit %d, gros plans %d' % (sz(wd_s), sz(s1_s), sz(s2_s)))


if __name__ == '__main__':
    main()
