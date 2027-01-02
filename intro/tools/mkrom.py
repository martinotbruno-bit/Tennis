"""Londres 1903 — ROM autonome MMC3 (512 Ko, comme le jeu) : les morceaux de
l'intro à leur place (layout.py), la banque fixe du talon (src/stub.s).

Usage : mkrom.py <dossier des binaires> <ROM>"""
import os
import sys
import layout as L

build, out = sys.argv[1], sys.argv[2]
prg = bytearray(b'\xFF' * 0x80000)
for n, b, a, e in L.REGIONS:
    data = open(os.path.join(build, 'blob_%s.bin' % n), 'rb').read()
    assert len(data) == e - a, (n, len(data))
    o = b * 0x4000 + a - 0x8000
    prg[o:o + len(data)] = data
prg[0x7C000:] = open(os.path.join(build, 'stub.bin'), 'rb').read()
hdr = b'NES\x1A' + bytes([32, 0, 0x40, 0x00]) + bytes(8)   # mapper 4 (MMC3), CHR-RAM
with open(out, 'wb') as f:
    f.write(hdr + prg)
print('%s : %d Ko' % (out, len(prg) // 1024))
