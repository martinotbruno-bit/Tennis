#!/usr/bin/env python3
"""Londres 1903 — graphismes de la séquence d'ouverture : scènes (fond),
personnages (sprites), police (celle du jeu). Écrit src/gfx_data.s et
src/gfx.h, et des aperçus PNG dans build/apercus."""
import os
import sys
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from gfxlib import Canvas, TileSet, SprSet, canvas_to_nt, tile_bytes, pack_tiles, rle, s_bytes
import scenes
import bigart
import sprites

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

FONT_FIRST = 0xC0          # police : codes ASCII $20-$5F -> tuiles $C0-$FF


def font_tiles():
    chr_ = open(os.path.join(GAME, 'assets', 'tiles.chr'), 'rb').read()
    return [chr_[c * 16:c * 16 + 16] for c in range(0x20, 0x60)]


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


def main():
    font = font_tiles()
    fixed = {b: FONT_FIRST + i for i, b in enumerate(font)}
    banks = {0: [], 1: [], 2: []}
    used = {0: 0, 1: 0, 2: 0}
    hdr = ['/* généré par tools/gen_gfx.py : ne pas modifier */', '#ifndef GFX_H', '#define GFX_H',
           '#define FONT_FIRST 0x%02X' % FONT_FIRST]
    fixed_s = []

    def place(label, data):
        """dans la première banque où la donnée tient (la 2 : le scénario)"""
        for b in (0, 1):
            if used[b] + len(data) <= 0x3F00:
                banks[b].append(s_bytes(label, data))
                used[b] += len(data)
                return b
        raise SystemExit('plus de place pour ' + label)

    # police (banque fixe)
    fixed_s.append(s_bytes('_font_chr', pack_tiles(font)))
    hdr.append('extern const u8 font_chr[];')

    # scènes
    for sc in scenes.ALL + bigart.ALL:
        cv, pals, alts = sc['draw']()
        ts = TileSet(first=0, limit=192, fixed=fixed)
        nts = []
        for k in range(sc.get('screens', 1)):
            nts.append(canvas_to_nt(cv, ts, x0=k * 256))
        name = sc['name']
        b1 = place('_%s_chr' % name, pack_tiles(ts.tiles))
        bn = [place('_%s_nt%d' % (name, k), rle(nt)) for k, nt in enumerate(nts)]
        assert all(b == b1 for b in bn), 'scène sur deux banques : ' + name
        hdr.append('extern const u8 %s_chr[];' % name)
        for k in range(len(nts)):
            hdr.append('extern const u8 %s_nt%d[];' % (name, k))
        hdr.append('#define %s_BANK %d' % (name.upper(), b1))
        fixed_s.append(s_bytes('_%s_pal' % name, bytes(pals)))
        hdr.append('extern const u8 %s_pal[];' % name)
        for an, ap in alts.items():
            fixed_s.append(s_bytes('_%s_%s' % (name, an), bytes(ap)))
            hdr.append('extern const u8 %s_%s[];' % (name, an))
        for k in range(sc.get('screens', 1)):
            sub = Canvas(256, 240)
            sub.px[:, :] = cv.px[:, k * 256:k * 256 + 256]
            sub.pal[:, :] = cv.pal[:, k * 16:k * 16 + 16]
            preview(sub, pals, '%s_%d' % (name, k))
        print('%-10s %3d tuiles, banque %d' % (name, len(ts.tiles), b1))
        for an, v in sc.get('consts', {}).items():
            hdr.append('#define %s %d' % (an, v))

    # sprites
    ss = SprSet()
    sprites.build(ss)
    fixed_s.append(s_bytes('_spr_chr', pack_tiles(ss.tiles)))
    hdr.append('extern const u8 spr_chr[];')
    for name, parts in ss.metas.items():
        data = bytearray([len(parts)])
        for dx, dy, t, a in parts:
            data += bytes([dx & 255, dy & 255, t, a])
        fixed_s.append(s_bytes('_m_%s' % name, data))
        hdr.append('extern const u8 m_%s[];' % name)
    print('sprites    %3d tuiles, %d dessins' % (len(ss.tiles), len(ss.metas)))
    for an, v in sprites.TILES.items():
        hdr.append('#define %s 0x%02X' % (an, v))

    hdr.append('#endif')
    with open(OUT_H, 'w') as f:
        f.write('\n'.join(hdr) + '\n')
    with open(OUT_S, 'w') as f:
        f.write('; généré par tools/gen_gfx.py : ne pas modifier\n')
        exports = []
        for lst in list(banks.values()) + [fixed_s]:
            for blk in lst:
                exports.append(blk.split(':')[0])
        f.write('.export ' + ', '.join(exports) + '\n')
        for b in (0, 1, 2):
            f.write('.segment "BANK%d"\n' % b)
            f.write(''.join(banks[b]))
        f.write('.segment "RODATA"\n')
        f.write(''.join(fixed_s))
    print('banques : ' + ', '.join('%d: %d o' % (b, used[b]) for b in used))


if __name__ == '__main__':
    main()
