"""Le même visage pour tout le monde : la tête du sage (sages.py), sans ses feuilles ni sa botte, dans plusieurs couleurs de pâte.
   ARC_SAGES=<dossier Art/source de la branche du sage> python3 tetes.py [nom,nom]     écrit tete_<nom>.glb, stylé, dans Art/bd/personnages (hors du dépôt)
Le visage du sage change : relancer ce script, puis les scènes. Rien d'autre à refaire."""
import os, sys
ICI = os.path.dirname(os.path.abspath(__file__)); SRC = os.path.normpath(os.path.join(ICI, '..'))
OUT = '/tmp/telephone/'; os.environ['ARC_ART'] = OUT; os.makedirs(OUT, exist_ok=True)
sys.path.insert(0, SRC); sys.path.insert(0, os.environ.get('ARC_SAGES', SRC))
# peau, nez, cheveux (deux tons), sourcils et moustache, casquette (None : tête nue), bord
GENS = {'plant': ('#8dbb66', '#7dac58', '#7fae5a', '#6a9a4e', '#d9843a', '#3c3a4a'), 'heros': ('#e6ad84', '#d6936a', '#8a4a2a', '#74391f', '#8a4a2a', None), 'blonde': ('#efc3a0', '#e0a684', '#e8b84a', '#d49f35', '#c98a2a', None),
        'brune': ('#a86f4c', '#96603f', '#33262c', '#2a1e24', '#33262c', None), 'rouge': ('#d9674e', '#c4543e', '#5a2a3a', '#4a2030', '#4a2030', '#e0a93a'), 'violet': ('#a58fc9', '#927bb8', '#e9e2d6', '#d8cfc0', '#e9e2d6', None), 'ancien': ('#e3b592', '#d29c78', '#e9e2d6', '#d6cdbd', '#e9e2d6', '#7a3b34'), 'os': ('#eadfc4', '#d8cba9', '#cfc09a', '#bfae86', '#6d5a3a', '#4b5f8a')}


def tete(nom):
    import sages as S
    peau, nez, ch1, ch2, poil, cas = GENS[nom]; vrai, feuille = S.__dict__.get('_uni', S.uni), S.__dict__.get('_feuille', S.feuille); S._uni, S._feuille = vrai, feuille
    C = {'#8dbb66': peau, '#7dac58': nez, '#7fae5a': ch1, '#6a9a4e': ch2, '#d9843a': poil, '#6f9f50': nez, '#3c3a4a': cas or ch1, '#2c2a38': ch2 if not cas else cas}
    S.uni = lambda c, *a, **k: vrai(C.get(c.lower(), c), *a, **k)
    S.feuille = lambda p, *a, **k: S.empty('rien', p)
    r = S.sage_plant(); h = r['head']; garde = {h, *h.children_recursive}
    jete = {q for k in ('joint', 'chapeau' if not cas else 'joint') if r.get(k) for q in (r[k], *r[k].children_recursive)}
    for o in list(S.D.objects):
        if o.type == 'MESH' and (o not in garde or o in jete): S.D.objects.remove(o)
    for k in [k for k in r if k not in ('root', 'body', 'head') and not k.startswith('visage_')]: del r[k]
    return r


if __name__ == '__main__':
    import export_ue as X, styliser
    X.OUT = OUT; X.TACHE = 5.5; X.MARBRURE = 0.
    for n in sys.argv[1].split(',') if len(sys.argv) > 1 else GENS:
        X.export('tete_' + n, lambda: tete(n), None, 30000, 'brut'); styliser.styliser(OUT + 'brut/tete_%s.glb' % n, os.path.join(SRC, '..', 'bd', 'personnages', 'tete_%s.glb' % n), True); print('OK', n, flush=True)
