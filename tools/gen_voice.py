#!/usr/bin/env python3
"""Royal Martinot — échantillons DPCM (canal DMC de la NES) : voix de
l'arbitre (« Out! », « Fault! », « Let! », et depuis la version 2.71 le
score : « Deuce! », « Advantage! », « Game! ») et impacts de la balle sur
la raquette (« tac », « ploc », « poc », version 2.93).

Voix synthétisées par espeak-ng (voix anglaise, comme à Wimbledon) ; les
impacts sont calculés (attaque de bruit, cordage, corps grave). Les échantillons sont écrits
dans src/dpcm.s (segment DPCM de la banque fixe : le DMC ne lit que
$C000-$FFFF, à des adresses multiples de 64).

Encodage DMC : 1 bit par pas, +2 ou -2 sur un compteur de 0 à 127. Chaque
échantillon part de 0 et y revient (montée et descente douces) : entre deux
sons, $4011 reste à 0 et le triangle et le bruit gardent leur volume.

(3.86) À la main dans src/dpcm.s : les 16 derniers octets d'AVANTAGE
(silence) retirés, longueur 35 : un bloc de 64 octets gagné en banque fixe.

Usage : python3 tools/gen_voice.py   (nécessite espeak-ng ; src/dpcm.s est
versionné, la compilation n'en a pas besoin)."""
import os, subprocess, tempfile, wave, struct, math

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# fréquences du DMC (NTSC) par indice de $4010
RATES = [4181.71, 4709.93, 5264.04, 5593.04, 6257.95, 7046.35, 7919.35, 8363.42,
         9419.86, 11186.1, 12604.0, 13982.6, 16884.6, 21306.8, 24858.0, 33143.9]

def speak(word, speed=165, pitch=38):
    with tempfile.TemporaryDirectory() as d:
        f = os.path.join(d, 'v.wav')
        subprocess.run(['espeak-ng', '-v', 'en-gb', '-s', str(speed), '-p', str(pitch), '-a', '200', '-w', f, word],
                       check=True)
        w = wave.open(f)
        n, sr = w.getnframes(), w.getframerate()
        data = struct.unpack('<%dh' % n, w.readframes(n))
    x = [v / 32768.0 for v in data]
    # coupe les silences du début et de la fin
    th = 0.03
    a = next(i for i, v in enumerate(x) if abs(v) > th)
    b = len(x) - next(i for i, v in enumerate(reversed(x)) if abs(v) > th)
    return x[max(0, a - 50):b + 200], sr

def resample(x, sr, to):
    n = int(len(x) * to / sr)
    out = []
    for i in range(n):
        t = i * sr / to
        k = int(t)
        f = t - k
        a = x[k] if k < len(x) else 0
        b = x[k + 1] if k + 1 < len(x) else 0
        out.append(a + (b - a) * f)
    return out

def compress(x, drive=3.0):
    """voix plus présente : normalisation puis saturation douce (tanh)"""
    peak = max(1e-6, max(abs(v) for v in x))
    return [math.tanh(v / peak * drive) / math.tanh(drive) for v in x]

def encode(x, gain=1.0, mid=36):
    """x : signal -1..1 ; renvoie les octets DMC (bits de poids faible en
    premier). Le compteur part de 0, monte jusqu'à mid, suit le signal puis
    redescend à 0."""
    peak = max(1e-6, max(abs(v) for v in x))
    tgt = []
    ramp = mid // 2
    tgt += [2 * k for k in range(ramp)]                       # montée douce
    tgt += [mid + v / peak * gain * (mid - 4) for v in x]
    tgt += [mid - 2 * k for k in range(ramp + 1)]             # descente
    bits = []
    c = 0
    for t in tgt:
        if t > c and c <= 125:
            bits.append(1); c += 2
        else:
            if c >= 2:
                bits.append(0); c -= 2
            else:
                bits.append(1 if len(bits) % 2 == 0 else 0); c += 2 if bits[-1] else -2
    # longueur : 16 L + 1 octets ; le reste alterne +2/-2 (silence à 0)
    while len(bits) % 8:
        bits.append(0 if c >= 2 else 1); c += -2 if bits[-1] == 0 else 2
    data = bytearray()
    for i in range(0, len(bits), 8):
        v = 0
        for k in range(8):
            v |= bits[i + k] << k
        data.append(v)
    while (len(data) - 1) % 16:
        data.append(0x55 if c < 2 else 0x00)
    return bytes(data)

samples = []
# voix : 7 919 Hz (indice 6), assez pour être compréhensible, et peu de place
VOICE_RATE = 6
# (2.93 : « Fault! » un peu plus vite, 190 au lieu de 175 : 64 octets de
# moins, la place des impacts « ploc » et « poc »)
for name, word, speed in (('out', 'Out!', 172), ('fault', 'Fault!', 190), ('let', 'Let!', 170)):
    x, sr = speak(word, speed)
    # toute la plage du DMC (0..127, autour de 64) et une saturation douce :
    # à 36 ± 32, la voix était couverte par le bip et le public
    samples.append((name, encode(compress(resample(x, sr, RATES[VOICE_RATE])), 1.0, 64), VOICE_RATE))
# impacts balle-raquette (2.93) : trois échantillons calculés, plus riches
# que l'ancien « pok » (un sinus amorti de 30 ms) : une attaque de bruit
# très brève (la balle qui écrase le cordage), la résonance du cordage
# (deux sinus amortis) et un corps grave (le cadre, le bras).
#  - « tac » (à plat, smash, service) : sec et claquant, 21 307 Hz, ~40 ms,
#    à la place de l'ancien « pok » (même case de 128 octets) ;
#  - « ploc » (lifté, coupé, croisé court, volée) : plus rond, 16 885 Hz ;
#    court (49 octets), rangé au bout de la banque fixe, après
#    « Advantage! » ; le « poc » du lob et de l'amortie est ce même
#    échantillon lu plus lentement (12 604 Hz) : plus grave et plus mat.
def impact(rate, dur, nz_amp, nz_dur, parts, seed=1):
    sr = RATES[rate]
    out = []
    for i in range(int(sr * dur)):
        t = i / sr
        seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF
        nz = (seed / 0x7FFFFFFF - 0.5) * 2 * nz_amp * (1 - t / nz_dur) if t < nz_dur else 0
        out.append(nz + sum(a * math.sin(2 * math.pi * f * t) * math.exp(-t * d) for f, a, d in parts))
    return compress(out, 2.2)
TAC_RATE, PLOC_RATE = 12, 11   # (2.95 : un cran plus lent, plus long ; avant 13 et 12)
# (2.95 : décroissance deux fois plus lente et saturation plus forte : le son
# garde son énergie sur toute sa durée, l'impact paraissait trop faible)
def impact2(rate, nbytes, nz_amp, nz_dur, parts, seed=1):
    sr = RATES[rate]
    dur = (nbytes * 8 - 64) / sr                 # place des montées et descentes (milieu 62)
    out = []
    for i in range(int(sr * dur)):
        t = i / sr
        seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF
        nz = (seed / 0x7FFFFFFF - 0.5) * 2 * nz_amp * (1 - t / nz_dur) if t < nz_dur else 0
        out.append(nz + sum(a * math.sin(2 * math.pi * f * t) * math.exp(-t * d) for f, a, d in parts))
    return compress(out, 4.0)
tac = impact2(TAC_RATE, 112, 1.0, 0.0025, ((620, 0.8, 45), (1250, 0.5, 70), (170, 0.6, 30)))
ploc = impact2(PLOC_RATE, 48, 0.5, 0.0015, ((430, 1.0, 55), (860, 0.4, 80), (200, 0.5, 40)), 7)
samples.append(('tac', encode(tac, 1.0, 62), TAC_RATE))   # (2.94 : toute la plage du DMC, environ 2 fois plus fort)
# annonces du score (2.71) : « Deuce! », « Advantage! », « Game! » (place
# libérée dans la banque fixe en déplaçant les règles du score en banque 18)
# (« Advantage! », le plus long, un peu plus vite et à 7 046 Hz, un cran
# en dessous : il tient dans la place libre)
# (« Advantage! » puis les deux petits impacts en dernier : le dernier
# échantillon n'est pas complété jusqu'au multiple de 64 octets suivant)
for name, word, speed, rate in (('deuce', 'Deuce!', 205, VOICE_RATE), ('game', 'Game!', 210, VOICE_RATE),
                                ('adv', 'Advantage!', 215, VOICE_RATE - 1)):
    x, sr = speak(word, speed)
    samples.append((name, encode(compress(resample(x, sr, RATES[rate])), 1.0, 64), rate))
samples.append(('ploc', encode(ploc, 1.0, 62), PLOC_RATE))

out = ['; Fichier généré par tools/gen_voice.py — ne pas modifier.',
       '; Échantillons DPCM (voix de l\'arbitre, « pok »), banque fixe.',
       '.export _dpcm_addr, _dpcm_len, _dpcm_rate', '',
       '.segment "DPCM"']
# (3.25) les tables ($4012 = (adresse - $C000) / 64, $4013 = (longueur - 1) /
# 16, $4010 = fréquence) vont dans le plus grand trou laissé par
# l'alignement des échantillons (sinon en RODATA, avant les échantillons :
# 24 octets de la banque fixe, pleine)
tables = ['; $4012 = (adresse - $C000) / 64, $4013 = (longueur - 1) / 16, $4010 = fréquence',
          '_dpcm_addr: .byte ' + ', '.join('<((dpcm_%s - $C000) >> 6)' % n for n, _, _ in samples),
          '_dpcm_len:  .byte ' + ', '.join('%d' % ((len(d) - 1) // 16) for _, d, _ in samples),
          '_dpcm_rate: .byte ' + ', '.join('%d' % r for _, _, r in samples)]
TBL = 3 * len(samples)
gaps = [(-len(d)) % 64 for _, d, _ in samples[:-1]]
best = max(range(len(gaps)), key=lambda i: gaps[i]) if gaps and max(gaps) >= TBL else -1
total = 0
for k, (name, data, rate) in enumerate(samples):
    out.append('.align 64')
    out.append('dpcm_%s:' % name)
    for i in range(0, len(data), 16):
        out.append('    .byte ' + ','.join('$%02X' % v for v in data[i:i + 16]))
    if k == best:
        out += tables
    total += len(data) + (-len(data)) % 64
if best < 0:
    out += ['', '.segment "RODATA"'] + tables
open(os.path.join(ROOT, 'src', 'dpcm.s'), 'w').write('\n'.join(out) + '\n')
for name, data, rate in samples:
    print('%-6s %4d octets, %.2f s' % (name, len(data), len(data) * 8 / RATES[rate]))
print('total (avec alignement) : %d octets' % total)
