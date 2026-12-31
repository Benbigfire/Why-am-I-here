"""Maquette de l'arbre de l'Ouest (idée, rien n'est dans le jeu). python3 arbre.py <Roboto-Bold.ttf> <dossier des captures> <image de sortie>"""
import sys, images as I
from PIL import Image
V = [("L'orage", 'Mouille, puis foudroie', (.12, .3, .75), 5, [('s', 'chaine', 'Éclair en chaîne'), ('a', 'arc_fourchu', 'Éclair fourchu'), ('s', 'orage', "Nuage d'orage"), ('2', ('deluge', 'surcharge'), ('Déluge', 'Surcharge')), ('s', 'pas_foudre', 'Pas de foudre'), ('f', 'nuage_fidele', 'Nuage fidèle')]),
     ('Le brasier', "De l'huile, puis le feu", (.8, .2, .03), 2, [('s', 'boule_feu', 'Boule de feu'), ('a', 'eclats_feu', 'Éclats de feu'), ('s', 'huile', "Flèche d'huile"), ('2', ('sol_ardent', 'incendiaire'), ('Sol ardent', 'Incendiaire')), ('s', 'bond', 'Bond écrasant'), ('f', 'meteore', 'Météore')]),
     ('La mêlée', 'Fonce dans le tas', (.55, .06, .05), 0, [('s', 'charge', 'Charge'), ('a', 'belier', 'Onde de choc'), ('s', 'tourbillon', 'Tourbillon'), ('2', ('tempete_lames', 'elan'), ('Tempête de lames', 'Élan sans fin')), ('s', 'harpon', 'Harpon'), ('f', 'cyclone', 'Cyclone')]),
     ('La troupe', 'Les autres se battent pour toi', (.05, .42, .2), 0, [('s', 'relever', 'Levée des morts'), ('a', 'legion', 'Légion'), ('s', 'danse_macabre', 'Danse macabre'), ('2', ('cortege', 'archers_os'), ('Le cortège', "Archers d'os")), ('s', 'ange', 'Ange gardien'), ('f', 'heros_dechu', 'Héros déchu')])]

e = I.Ecran('train_combat.png', 1); e.im = Image.alpha_composite(e.im, Image.new('RGBA', e.im.size, (12, 9, 16, 205)))
e.say('Choisis ta voie', 960, 62, 60, I.OS, .5, True)
e.say('1 point à placer', 960, 112, 28, I.OR, .5, True)
W, X0, STEP = 420, 72, 125
def noeud(kind, name, cx, cy, etat, col):
    r = {'s': 50, 'a': 38, '2': 38, 'f': 60}[kind]
    forme = 'losange' if kind == 's' else 'pentagone' if kind == 'f' else 'bille'
    if etat == 'pris' or etat == 'choix': b = r + (7 if etat == 'pris' else 12); e.piece(forme, cx - b, cy - b, 2 * b, 2 * b, (4.5, 3.3, 1.1) if etat == 'choix' else (1, .6, .1))
    e.piece(forme, cx - r, cy - r, 2 * r, 2 * r, col if etat != 'loin' else (.09, .08, .1))
    p = f"{I.ROOT}/Art/icones/" + (f'sorts/T_Sort_{name}.png' if kind == 's' else f'ameliorations/T_Amel_{name}.png')
    im = Image.open(p).convert('RGBA'); d = r * (1.36 if kind == 's' else 1.5)
    e.tile(im, cx - d / 2, cy - d / 2, d, d, (1, 1, 1) if etat != 'loin' else (.25, .25, .27))
for v, (nom, dit, col, pris, N) in enumerate(V):
    x = X0 + v * (W + 32); cx = x + W / 2; main = v == 0
    if main: e.piece('choix_bord', x - 8, 142, W + 16, 896, (1, .6, .1))
    e.piece('choix', x, 150, W, 880)
    e.piece('onglet', x + 20, 166, W - 40, 50, tuple(c * .8 for c in col)); e.say(nom, cx, 191, 32, (255, 255, 255), .5, True)
    e.say(dit, cx, 234, 21, I.DOUX, .5)
    y = lambda i: 965 - i * STEP
    for i in range(5): # la tige, de bas en haut
        a = Image.new('RGBA', (10, STEP), (255, 178, 46, 255) if i + 1 < pris else (70, 60, 82, 255)); xx = x + 96
        e.im.paste(a, (int(xx - 5), int(y(i + 1))))
    if v:
        ly = y(2) - STEP / 2 - 2; e.piece('bandeau', x + 150, ly - 15, W - 170, 30); e.say('Moitié : ta deuxième voie', x + 150 + (W - 170) / 2, ly, 17, I.OR, .5)
    for i, (k, n, t) in enumerate(N):
        s = 'pris' if i < pris else 'choix' if i == pris and main else 'libre' if i == pris else 'loin'; c = I.OS if s != 'loin' else (128, 120, 136)
        if k == '2':
            j = 0 if s == 'pris' else None
            noeud(k, n[0], x + 72, y(i), s, col); noeud(k, n[1], x + 158, y(i), 'loin' if s == 'pris' else s, col)
            e.say(t[0], x + 210, y(i) - 15, 23, c, maxw=195); e.say('ou ' + t[1], x + 210, y(i) + 15, 20, (128, 120, 136), maxw=195)
        else:
            noeud(k, n, x + 96, y(i), s, col); e.say(t, x + 172, y(i) - (13 if k in 'sf' else 0), 27, c, maxw=232)
            if k in 'sf': e.say('Nouveau sort' if k == 's' else 'Le grand pouvoir', x + 172, y(i) + 17, 19, I.OR if s != 'loin' else (128, 110, 70))
e.im.convert('RGB').save(sys.argv[3], quality=93)
