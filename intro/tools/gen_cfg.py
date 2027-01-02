"""Londres 1903 — configuration de l'éditeur de liens de l'intro, tirée de
layout.py : un fichier binaire par région (le jeu les inclut à leur place,
tools/mkrom.py en fait aussi une ROM autonome), et src/layout.inc (pages,
table de copie du moteur en RAM de cartouche).

Usage : gen_cfg.py <dossier des binaires>"""
import os
import sys
import layout as L

HERE = os.path.dirname(os.path.abspath(__file__))


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else 'build'
    mem = ['    ZP:     file = "", start = $0010, size = $00F0, type = rw, define = yes;',
           '    OAMRAM: file = "", start = $0200, size = $0100;',
           '    BUFRAM: file = "", start = $0300, size = $0100;',
           '    RAM:    file = "", start = $0400, size = $0300, define = yes;',
           '    CSTACK: file = "", start = $0700, size = __STACKSIZE__, define = yes;']
    seg = ['    ZEROPAGE: load = ZP,     type = zp;',
           '    OAM:      load = OAMRAM, type = bss, define = yes;',
           '    VRAMBUF:  load = BUFRAM, type = bss, define = yes;',
           '    BSS:      load = RAM,    type = bss, define = yes;']
    w1_rom = 0x8000 + L.MUS_SIZE
    w2_rom = w1_rom + L.W1_SIZE
    for n, b, a, e in L.REGIONS:
        f = '"%s/blob_%s.bin"' % (out, n)
        if n == 'R28':
            mem.append('    MUS:    file = %s, start = $8000, size = $%04X, fill = yes, fillval = $FF;' % (f, L.MUS_SIZE))
            mem.append('    W1:     file = %s, start = $6000, size = $%04X, fill = yes, fillval = $FF, define = yes;' % (f, L.W1_SIZE))
            mem.append('    W2:     file = %s, start = $7B00, size = $%04X, fill = yes, fillval = $FF, define = yes;' % (f, L.W2_SIZE))
            a = w2_rom + L.W2_SIZE
        mem.append('    M_%s: file = %s, start = $%04X, size = $%04X, fill = yes, fillval = $FF;' % (n, f, a, e - a))
        if n == 'R17':
            seg += ['    S1DATA:   load = M_R17,  type = ro;', '    S1CODE:   load = M_R17,  type = ro;']
        if n == 'R7H':
            seg += ['    BOOT:     load = M_R7H,  type = ro;', '    S2CODE:   load = M_R7H,  type = ro;',
                    '    S2DATA:   load = M_R7H,  type = ro;']
        if n == 'R28':
            seg += ['    MUSIC:    load = MUS,    type = ro;',
                    '    NMI:      load = W1,     type = ro;',
                    '    CODE:     load = W1,     type = ro, define = yes;',
                    '    RODATA:   load = W1,     type = ro, define = yes;',
                    '    DATA:     load = W1, run = RAM, type = rw, define = yes;',
                    '    ONCE:     load = W1,     type = ro, optional = yes;',
                    '    INIT:     load = W1,     type = ro, optional = yes;',
                    '    WDATA:    load = W2,     type = ro;',
                    '    CODE2:    load = W2,     type = ro, optional = yes;']
        seg.append('    G_%s: load = M_%s, type = ro, optional = yes;' % (n, n))
    cfg = ['# généré par tools/gen_cfg.py (d\'après tools/layout.py) : ne pas modifier',
           'SYMBOLS {', '    __STACKSIZE__: type = weak, value = $0100;', '}',
           'MEMORY {'] + mem + ['}', 'SEGMENTS {'] + seg + ['}',
           'FEATURES {',
           '    CONDES: type = constructor, label = __CONSTRUCTOR_TABLE__, count = __CONSTRUCTOR_COUNT__, segment = ONCE;',
           '    CONDES: type = destructor,  label = __DESTRUCTOR_TABLE__,  count = __DESTRUCTOR_COUNT__,  segment = RODATA;',
           '}']
    with open(os.path.join(HERE, '..', 'cfg', 'intro.cfg'), 'w') as f:
        f.write('\n'.join(cfg) + '\n')

    # copie du moteur : morceaux (page de 8 Ko placée en $8000, source, destination, longueur)
    rows = []
    for rom, dst, n in ((w1_rom, 0x6000, L.W1_SIZE), (w2_rom, 0x7B00, L.W2_SIZE)):
        while n:
            page = L.MUS_BANK * 2 + (rom >= 0xA000)
            view = rom - (0x2000 if rom >= 0xA000 else 0)
            k = min(n, 0xA000 - view)
            rows.append('.byte %d, <$%04X, >$%04X, <$%04X, >$%04X, <$%04X, >$%04X' % (page, view, view, dst, dst, k, k))
            rom += k; dst += k; n -= k
    inc = ['; généré par tools/gen_cfg.py (d\'après tools/layout.py) : ne pas modifier',
           'S1_PAGE = %d' % (L.S1_BANK * 2), 'S2_PAGE = %d' % L.S2_PAGE, 'MUS_PAGE = %d' % (L.MUS_BANK * 2),
           'GAME_SO = $%04X' % L.GAME_SO, 'GAME_NOPT = %d' % L.GAME_NOPT, 'GAME_OPT_SOUND = %d' % L.GAME_OPT_SOUND,
           '.macro WCOPY_TABLE'] + ['    ' + r for r in rows] + ['.endmacro']
    with open(os.path.join(HERE, '..', 'src', 'layout.inc'), 'w') as f:
        f.write('\n'.join(inc) + '\n')

    # côté jeu : les morceaux à leur place (src/intro_blobs.s) et les segments
    # correspondants, à garder identiques dans cfg/mmc3.cfg
    groups = {}
    for n, b, a, e in sorted(L.REGIONS, key=lambda r: (r[1], r[2])):
        g = groups.setdefault(b, [a, e, []])
        assert g[2] == [] or g[1] == a, n          # (morceaux contigus dans une banque)
        g[1] = e; g[2].append(n)
    asm = ['; généré par intro/tools/gen_cfg.py (d\'après intro/tools/layout.py) : ne pas modifier',
           '; Londres 1903 (séquence d\'ouverture) : ses morceaux binaires, à leur place.']
    lines = []
    for b in sorted(groups):
        a, e, names = groups[b]
        asm.append('.segment "INTRO%d"' % b)
        asm += ['    .incbin "intro/%s/blob_%s.bin"' % (out, n) for n in names]
        lines.append('    INTRO%d: load = PRG%d, type = ro, start = $%04X;   # (intro : $%04X-$%04X)' % (b, b, a, a, e - 1))
    with open(os.path.join(HERE, '..', '..', 'src', 'intro_blobs.s'), 'w') as f:
        f.write('\n'.join(asm) + '\n')
    want = '\n'.join(lines)
    with open(os.path.join(HERE, '..', '..', 'cfg', 'mmc3.cfg')) as f:
        game = f.read()
    if want not in game:
        sys.stderr.write('cfg/mmc3.cfg du jeu : segments de l\'intro à mettre à jour :\n' + want + '\n')


main()
