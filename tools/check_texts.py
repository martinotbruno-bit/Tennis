#!/usr/bin/env python3
"""Royal Martinot — relecture automatique des textes affichés.

Vérifie dans les sources C :
- que chaque caractère des chaînes existe dans la police (sinon il
  s'afficherait comme un blanc) ;
- que les textes placés par txt_at(x, y, "...") ne dépassent pas l'écran
  (3.94d : cible mini NES, les 32 colonnes sont visibles ; avant : colonne 30,
  pour les téléviseurs qui rognent les bords) ;
- que les lignes du mode d'emploi font au plus 28 caractères ;
- que les annonces du bandeau (set_msg, set2, tmsg, win_label) font au plus
  14 caractères.
Code de sortie 1 si un problème est trouvé."""
import re, sys, pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
gen = (ROOT / 'tools' / 'gen_assets.py').read_text(encoding='utf-8')
font_src = gen[gen.index('FONT = {'):gen.index('\n}', gen.index('FONT = {'))]
glyphs = set(re.findall(r"""^ ["'](.)["']:""", font_src, re.M)) | {' '}
glyphs |= set('ÉÈÊËÀÂÇÎÏÔÙÛÜ')   # (3.72) lettres accentuées, ramenées sans accent par accents.py (3.94d : liste complète)

STR = r'"((?:[^"\\]|\\.)*)"'
problems = []
for f in sorted((ROOT / 'src').glob('*.c')):
    if f.name.startswith('assets'):
        continue
    src = f.read_text(encoding='utf-8')
    code = re.sub(r'/\*.*?\*/', '', src, flags=re.S)       # sans les commentaires
    code = re.sub(r'#\s*(include|pragma).*', '', code)
    code = re.sub(r'__asm__\(.*?\);', '', code)          # assembleur intégré (pas du texte affiché)
    for m in re.finditer(STR, code):
        t = m.group(1)
        if f.name == 'stats.c' or t in ('BANK', 'RODATA'):
            continue
        bad = sorted({c for c in t if c not in glyphs})
        if bad:
            problems.append(f'{f.name}: « {t} » : caractère(s) absent(s) de la police {bad}')
    for m in re.finditer(r'txt_at\(\s*(\d+)\s*,\s*[^,]+,\s*' + STR, code):
        x, t = int(m.group(1)), m.group(2)
        if x + len(t) > 32:
            problems.append(f'{f.name}: txt_at({x}, …, « {t} ») dépasse l\'écran')
    for m in re.finditer(r'(?:set_msg|set2|tmsg)\(\s*' + STR + r'(?:\s*,\s*' + STR + r')?', code):
        for t in m.groups():
            if t is not None and len(t) > 14:
                problems.append(f'{f.name}: annonce « {t} » : {len(t)} caractères (14 au plus)')
    if f.name == 'extras.c':
        # tableaux de messages affichés dans le bandeau (tutoriel)
        for m in re.finditer(r'(tut_l[12])\[\d+\]\s*=\s*\{(.*?)\};', code, re.S):
            for t in re.findall(STR, m.group(2)):
                if len(t) > 14:
                    problems.append(f'extras.c: {m.group(1)} « {t} » : {len(t)} caractères (14 au plus)')
    if 'const char *win_label' in code:            # (highlight.c depuis la version 2.73)
        i = code.index('const char *win_label'); j = code.index('\n}', i)
        for t in re.findall(STR, code[i:j]):
            if len(t) > 14:
                problems.append(f'{f.name}: annonce « {t} » trop longue')
    if f.name == 'manual.c' and 'page_text' in code:   # (3.94d : les pages sont dans gen_mantext.py, qui limite déjà à 18 caractères)
        i = code.index('page_text'); j = code.index('};', i)
        for t in re.findall(STR, code[i:j]):
            if len(t) > 28:
                problems.append(f'manual.c: ligne « {t} » : {len(t)} caractères (28 au plus)')

for p in problems:
    print('  ' + p)
print(f'textes : {len(problems)} problème(s)')
sys.exit(1 if problems else 0)
