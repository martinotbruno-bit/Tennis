"""Londres 1903 — les joueurs du jeu (tools/gen_assets.py, draw_person) :
fonctions et constantes extraites sans exécuter le générateur."""
import ast
import os

_GA = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), 'tools', 'gen_assets.py')
_t = ast.parse(open(_GA).read())
G = {}
for n in _t.body:
    if isinstance(n, ast.FunctionDef):
        exec(compile(ast.Module(body=[n], type_ignores=[]), 'gen_assets', 'exec'), G)
    elif isinstance(n, ast.Assign):
        try:
            exec(compile(ast.Module(body=[n], type_ignores=[]), 'gen_assets', 'exec'), G)
        except Exception:
            pass


def pose(legs, arms, view='front', female=False):
    """16 x 24, couleurs du jeu : 1 peau, 2 tenue, 3 cheveux et raquette"""
    return G['draw_person'](view, legs, arms, female)
