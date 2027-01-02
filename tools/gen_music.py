#!/usr/bin/env python3
"""Royal Martinot — musiques : génère src/music_data.c (banque 10).

Lit les partitions de tools/music_src.c (mélodie et basse de chaque morceau)
et ajoute deux voix :
  - l'HARMONIE (carré 1) : notes de l'accord dont la basse donne la
    fondamentale (tonalité de do majeur), en contretemps « oum-pa » pour la
    valse, tenues pour la marche, l'hymne et les airs calmes ;
    une note qui frotterait contre la mélodie (demi-ton, ton) est remplacée
    par une autre note de l'accord ;
  - les PERCUSSIONS (bruit) : grosse caisse, caisse claire, charleston.
Chaque voix a exactement la durée de la mélodie (les boucles restent
calées). Les jingles du match (point, jeu, défaite) restent à une voix.

Format d'une voix : paires (note, durée en trames) ; note 0..47 (do 2 à
si 5), $FE silence, $FF fin. Percussions : 0 grosse caisse, 1 caisse
claire, 2 charleston, $FE silence."""
import os, re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src = open(os.path.join(ROOT, 'tools', 'music_src.c')).read()
src_nc = re.sub(r'/\*.*?\*/', '', src, flags=re.S)
defs = {k: int(v, 0) for k, v in re.findall(r'#define (\w+) (\w+)', src_nc)}

def arr(name):
    m = re.search(r'static const u8 ' + name + r'\[\]\s*=\s*\{(.*?)\};', src_nc, re.S)
    toks = [t.strip() for t in m.group(1).split(',') if t.strip()]
    vals = [defs[t] if t in defs else int(t, 0) for t in toks]
    pairs = list(zip(vals[0::2], vals[1::2]))
    assert pairs[-1][0] == 0xFF
    return pairs[:-1]

R = 0xFE
KICK, SNARE, HAT = 0, 1, 2
# tierce et quinte diatoniques en do majeur, par classe de hauteur
THIRD = {0: 4, 2: 3, 4: 3, 5: 4, 7: 4, 9: 3, 11: 3}
FIFTH = {0: 7, 2: 7, 4: 7, 5: 7, 7: 7, 9: 7, 11: 6}

def at(track, t):
    """note jouée à l'instant t (ou None)"""
    pos = 0
    for n, d in track:
        if pos <= t < pos + d:
            return None if n == R else n
        pos += d
    return None

def chord_tone(root, which, lo=27, hi=39):
    pc = root % 12
    off = {0: 0, 1: THIRD.get(pc, 4), 2: FIFTH.get(pc, 7)}[which]
    n = (root + off) % 12
    while n < lo:
        n += 12
    while n > hi:
        n -= 12
    return n

def clash(a, b):
    return b is not None and (abs(a - b) % 12) in (1, 2, 10, 11)

def pick(root, prefs, mel_note):
    for w in prefs:
        n = chord_tone(root, w)
        if not clash(n, mel_note):
            return n
    return None

def harmony(mel, bass, bar, slots, sustain=False):
    """slots : positions (en trames dans la mesure) des notes d'harmonie,
    avec la durée et la note de l'accord voulue (1 tierce, 2 quinte) ;
    sustain : notes tenues jusqu'au slot suivant"""
    total = sum(d for _, d in mel)
    out = []
    t = 0
    while t < total:
        b0 = t - (t % bar)
        root = at(bass, b0)
        if root is None:
            root = at(bass, t)
        placed = False
        for (pos, dur, which) in slots:
            if b0 + pos == t and root is not None:
                d = min(dur, total - t)
                n = pick(root, (which, 3 - which if which else 1, 0), at(mel, t))
                out.append((n if n is not None else R, d))
                t += d
                placed = True
                break
        if not placed:
            # silence jusqu'au prochain slot (ou fin de mesure)
            nxt = [b0 + p for (p, _, _) in slots if b0 + p > t] + [b0 + bar, total]
            d = min(nxt) - t
            out.append((R, d))
            t += d
    return merge(out)

def drums(total, bar, pattern):
    """pattern : liste (position dans la mesure, instrument)"""
    out = []
    t = 0
    while t < total:
        b0 = t - (t % bar)
        hits = sorted(p for p in pattern if b0 + p[0] >= t)
        if hits and b0 + hits[0][0] == t:
            inst = hits[0][1]
            nxt = [b0 + p for (p, _) in pattern if b0 + p > t] + [b0 + bar, total]
            d = min(nxt) - t
            out.append((inst, d))
            t += d
        else:
            nxt = [b0 + p for (p, _) in pattern if b0 + p > t] + [b0 + bar, total]
            d = min(nxt) - t
            out.append((R, d))
            t += d
    return merge(out)

def merge(track):
    """fusionne les silences consécutifs ; découpe les durées > 255"""
    out = []
    for n, d in track:
        if d <= 0:
            continue
        if out and n == R and out[-1][0] == R and out[-1][1] + d <= 255:
            out[-1] = (R, out[-1][1] + d)
        else:
            while d > 255:
                out.append((n, 255)); d -= 255
            out.append((n, d))
    return out

def length(tr):
    return sum(d for _, d in tr)

songs = []   # (id, nom, mel, bass, harm, drum, boucle, timbre mélodie, timbre harmonie)
def song(i, name, mel, bass=None, harm=None, drum=None, loop=0, mduty=0x86, hduty=0x72):
    if harm is not None:
        assert length(harm) == length(mel), (name, length(harm), length(mel))
    if drum is not None:
        assert length(drum) <= length(mel), (name, 'percussions')
    songs.append((i, name, mel, bass, harm, drum, loop, mduty, hduty))

# --- (3.67) titre et menu : Marche pour la cérémonie des Turcs de Lully ;
# 2e violon écrit (pas d'harmonie calculée), sans percussions, volume
# constant, notes séparées par de courts silences écrits dans la partition
# (non legato ; un essai à enveloppe décroissante a été écarté)
m, b = arr('mus_title_mel'), arr('mus_title_bass')
song(1, 'title', m, b, arr('mus_title_harm'), None,
     loop=1, mduty=0xB6, hduty=0x74)
song(3, 'game', arr('mus_game_mel'))
# --- victoire : tierces tenues, roulement de caisse claire et grosse caisse
m, b = arr('mus_vict_mel'), arr('mus_vict_bass')
song(4, 'vict', m, b,
     harmony(m, b, 24, [(0, 24, 1)]),
     drums(length(m), 24, [(0, KICK), (6, SNARE), (12, SNARE), (18, SNARE)]),
     mduty=0xB8, hduty=0x74)
song(5, 'def', arr('mus_def_mel'))
# --- (3.67) avant la finale : Sarabande de Haendel ; 2e voix écrite (pas
# d'harmonie calculée) ; sans percussions ; violons doux (volume 6 et 3) pour
# que la basse (triangle, sans volume) ressorte
m, b = arr('mus_final_mel'), arr('mus_final_bass')
song(6, 'final', m, b, arr('mus_final_harm'), None,
     loop=1, mduty=0xB6, hduty=0xB4)
# --- valse du court Margaux : 3 temps de 12 trames ; « oum-pa-pa » en boîte à
# musique (tierce et quinte sur les temps 2 et 3), charleston léger
m, b = arr('mus_margaux_mel'), arr('mus_margaux_bass')
song(7, 'margaux', m, b,
     harmony(m, b, 36, [(12, 6, 1), (24, 6, 2)]),
     drums(length(m), 36, [(0, KICK), (12, HAT), (24, HAT)]),
     loop=1, mduty=0x77, hduty=0x73)
# --- interlude de fin de set (2.76) : ambiance discrète, carrés doux (50 %,
# volume 4 et 2), accords tenus, sans percussions
m, b = arr('mus_break_mel'), arr('mus_break_bass')
song(8, 'break', m, b,
     harmony(m, b, 96, [(0, 48, 1), (48, 48, 2)], sustain=True),
     None,
     loop=1, mduty=0xB4, hduty=0xB2)
# (3.67) emplacements 2 (jingle de point) et 9 (fanfare du générique de
# lancement) libres : morceaux retirés, plus joués
# --- (3.66) générique de fin : Canon de Pachelbel ; basse d'un cycle (512
# trames) en boucle ; pas de piste d'harmonie : music_play_f (musbank.s) fait
# lire la même piste aux deux violons (carrés 2 et 1) : la piste commence par
# trois cycles de silence (3 paires chacun, 18 octets), le 1er violon part de
# l'octet 12, le 2e de l'octet 6, et tous deux rebouclent à l'octet 18
m, b = arr('mus_cred_mel'), arr('mus_cred_bass')
assert length(m) % 512 == 0 and length(b) == 512
assert m[:9] == [(R, 255), (R, 255), (R, 2)] * 3
song(10, 'cred', m, b, None, None, loop=1, mduty=0xB6, hduty=0xB5)

# --- le Grand Martinot et le Martinworld Tour : airs des écrans d'annonce
# des tournois (3.68 : réécrits, typiques de chaque lieu, rigolos mais
# calmes : mélodie à volume 5 ou 6, harmonie à 2 ou 3, percussions légères)
m, b = arr('mus_gm1_mel'), arr('mus_gm1_bass')          # Sydney : ballade du bush
song(11, 'gm1', m, b, harmony(m, b, 72, [(0, 72, 1)]),
     drums(length(m), 72, [(18, HAT), (54, HAT)]), mduty=0xB6, hduty=0x73)
m, b = arr('mus_gm2_mel'), arr('mus_gm2_bass')          # Paris : valse musette
song(12, 'gm2', m, b, harmony(m, b, 48, [(16, 8, 1), (32, 8, 2)]),
     drums(length(m), 48, [(16, HAT), (32, HAT)]), mduty=0x75, hduty=0x72)
m, b = arr('mus_gm3_mel'), arr('mus_gm3_bass')          # Londres : carillon et menuet
song(13, 'gm3', m, b, harmony(m, b, 72, [(0, 36, 1), (36, 36, 2)]),
     drums(length(m), 72, [(0, HAT), (18, HAT), (36, HAT), (54, HAT)]), mduty=0xB6, hduty=0x73)
m, b = arr('mus_gm4_mel'), arr('mus_gm4_bass')          # New York : blues paresseux
song(14, 'gm4', m, b, harmony(m, b, 72, [(18, 9, 1), (54, 9, 2)]),
     drums(length(m), 72, [(0, KICK), (18, HAT), (36, KICK), (54, HAT)]), mduty=0x75, hduty=0x72)
m, b = arr('mus_gm5_mel'), arr('mus_gm5_bass')          # Alpes : ländler qui yodle
song(15, 'gm5', m, b, harmony(m, b, 48, [(16, 8, 1), (32, 8, 2)]),
     drums(length(m), 48, [(0, KICK), (16, HAT), (32, HAT)]), mduty=0xB6, hduty=0x73)
m, b = arr('mus_gm6_mel'), arr('mus_gm6_bass')          # Rio : bossa-nova
song(16, 'gm6', m, b, harmony(m, b, 64, [(8, 8, 1), (24, 8, 2), (40, 8, 1)]),
     drums(length(m), 64, [(0, KICK), (24, HAT), (40, HAT)]), mduty=0xB5, hduty=0x72)
m, b = arr('mus_gm7_mel'), arr('mus_gm7_bass')          # Bercy : sur la pointe des pieds
song(17, 'gm7', m, b, harmony(m, b, 64, [(0, 8, 1), (32, 8, 2)]),
     drums(length(m), 64, [(8, HAT), (24, HAT), (40, HAT), (56, HAT)]), mduty=0x75, hduty=0x72)

m, b = arr('mus_gmrat_mel'), arr('mus_gmrat_bass')      # (3.87) Ratodrome : tango sur la pointe des pattes
song(9, 'gmrat', m, b, harmony(m, b, 64, [(16, 8, 1), (48, 8, 2)]),
     drums(length(m), 64, [(0, KICK), (24, HAT), (32, KICK), (48, SNARE)]), mduty=0x75, hduty=0x72)

# --- remise des médailles : hymne solennel, accords tenus, timbales
m, b = arr('mus_medal_mel'), arr('mus_medal_bass')
song(18, 'medal', m, b, harmony(m, b, 64, [(0, 32, 1), (32, 32, 2)]),
     drums(length(m), 64, [(0, KICK), (32, KICK), (48, SNARE)]), mduty=0xB8, hduty=0x74)

# --- bande-annonce : rock, accords de quinte tenus, batterie
m, b = arr('mus_rock_mel'), arr('mus_rock_bass')
song(19, 'rock', m, b, harmony(m, b, 16, [(0, 16, 2)]),
     drums(length(m), 64, [(0, KICK), (8, HAT), (16, SNARE), (24, HAT), (32, KICK), (40, KICK), (48, SNARE), (56, HAT)]), mduty=0xB8, hduty=0x74)

# --- (3.64) marche triomphale de l'entrée du Grand Martinot : tierces tenues,
# grosse caisse sur 1 et 3, roulements de caisse claire
m, b = arr('mus_glory_mel'), arr('mus_glory_bass')
song(20, 'glory', m, b, harmony(m, b, 32, [(0, 32, 1)]),
     drums(length(m), 64, [(0, KICK), (16, SNARE), (32, KICK), (48, SNARE)]),
     loop=1, mduty=0xB8, hduty=0x74)
# --- (3.64) hymne de la parade : accords tenus par mesure, grosse caisse et
# caisse claire de fanfare
m, b = arr('mus_anthem_mel'), arr('mus_anthem_bass')
song(21, 'anthem', m, b, harmony(m, b, 108, [(0, 108, 1)]),
     drums(length(m), 108, [(0, KICK), (36, SNARE)]),
     loop=1, mduty=0xB8, hduty=0x74)   # (3.67) en boucle : du gros plan du podium au générique

def c_bytes(name, tr):
    data = []
    for n, d in tr:
        data += [n, d]
    data += [0xFF, 0]
    s = 'static const u8 %s[] = {' % name
    for i in range(0, len(data), 16):
        s += '\n  ' + ', '.join('0x%02X' % v for v in data[i:i + 16]) + ','
    return s + '\n};\n', len(data)

out = ['/* Fichier généré par tools/gen_music.py — ne pas modifier. */',
       '/* Musiques (banque 10) : copiées en RAM de cartouche par music_play (musbank.s : chaque piste jusqu\'à son $FF). */',
       '#include "audio.h"', '']
# (3.67) un emplacement par numéro (MUS_*) : les numéros libres restent vides
tab = ['  { 0, 0, 0, 0 },'] * 22
lens = ['  { 0, 0, 0, 0 },'] * 22
flags = ['0'] * 22
duty = ['0, 0'] * 22
total = 0
biggest = 0
for (i, name, mel, bass, harm, drum, loop, md, hd) in songs:
    ptrs = []
    ln = []
    size = 0
    for kind, tr in (('mel', mel), ('bass', bass), ('harm', harm), ('drum', drum)):
        if tr is None:
            ptrs.append('0')
            ln.append('0')
            continue
        txt, n = c_bytes('mus_%s_%s' % (name, kind), tr)
        out.append(txt)
        ptrs.append('mus_%s_%s' % (name, kind))
        ln.append(str(n))
        size += n
    total += size
    biggest = max(biggest, size)
    tab[i] = '  { %s },' % ', '.join(ptrs)
    lens[i] = '  { %s },' % ', '.join(ln)
    flags[i] = str(loop)
    duty[i] = '0x%02X, 0x%02X' % (md, hd)
out += ['const u8 * const song_trk[22][4] = {'] + tab + ['};']
out.append('const u8 song_loop[22] = { %s };' % ', '.join(flags))
out.append('const u8 song_duty[22][2] = { %s };' % ', '.join('{ %s }' % d for d in duty))
out.append('/* plus gros morceau : %d octets (tampon MUS_BUF de audio.c) ; total %d octets */' % (biggest, total))
assert biggest <= 520, biggest   # MUS_BUF (audio_a.s)
open(os.path.join(ROOT, 'src', 'music_data.c'), 'w').write('\n'.join(out) + '\n')
print('musiques : %d octets, plus gros morceau %d octets' % (total, biggest))
