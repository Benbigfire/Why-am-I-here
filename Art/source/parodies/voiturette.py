import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from base import *
import math, random
D = os.environ.get("SORTIE", "/tmp/parodies") + "/"; os.makedirs(D, exist_ok=True)
Q = float(os.environ.get("Q", "1")); N = int(os.environ.get("N", "40"))
S = neuf(); fond((.7, .6, .5), .5)
W, H = int(1200 * Q), int(985 * Q)
boisf, mout, rouge, jaune, noir, met = mat('#5a3520', .5), mat('#c79a34', .85), mat('#dc2a22', .35), mat('#f4c21e', .35), mat('#1f1f22', .6), mat('#c9ced4', .3)
# la piece
boite((0, 2.2, 1.6), (12, .1, 5), mat('#cdb58c', .9), biseau=0); boite((0, 2.12, .1), (12, .1, .22), mat('#e8dcc2', .7), biseau=.02); boite((0, 0, -.55), (14, 8, .1), mat('#6f7d4a', .95), biseau=0)
boite((0, 2.12, -.35), (12, .1, .4), mat('#e8dcc2', .7), biseau=.02)
for x in (1.0, 2.75): boite((x, 2.08, 1.4), (.16, .14, 4.2), mat('#f0e6d0', .7), biseau=.03)
boite((1.87, 2.14, 1.4), (1.6, .06, 4.2), mat('#b99c6c', .8), biseau=.01); boule((1.25, 2.0, .95), .07, mat('#d8a93a', .3))
charge('tableau_1', ou=(-.35, 2.1, 2.3), ech=.62, perso=False)
# gueridon et lampe
tour([(0, 0), (.42, 0), (.44, .03), (.42, .06), (0, .06)], boisf, (-2.35, 1.2, .55)); tube([(-2.35, 1.2, -.5), (-2.35, 1.2, .1), (-2.35, 1.2, .55)], .06, boisf)
tour([(0, 0), (.13, 0), (.17, .12), (.1, .3), (.04, .38), (.04, .5)], mat('#4a6f6a', .3), (-2.35, 1.2, .61)); tour([(.36, 0), (.2, .42)], mat('#ffe6ae', .8, 1.3), (-2.35, 1.2, 1.05)); charge('crane', ou=(-2.05, 1.0, .62), ech=.35, perso=False)
# le guerrier dans son fauteuil
with Groupe() as A:
    g = charge('guerrier', 'neutre', cache=('arme', 'bouclier', 'bras_g', 'bras_d', 'jambe_g', 'jambe_d'), pose={'tete': (3, 0, -10)}, ou=(0, .05, .08))
    for i in range(len(g['corps'].data.materials)): g['corps'].data.materials[i] = mat('#8b9096', .85)
    marine, jean, gant = mat('#27324f', .85), mat('#46658f', .85), mat('#6a4a34', .7)
    for s in (-1, 1):
        tube([(s * .36, .02, .92), (s * .68, -.02, .6), (s * .5, -.42, .36), (s * .14, -.62, .36)], .135, marine, perso=True); boule((s * .1, -.66, .36), (.14, .13, .12), gant, seg=24, perso=True)
        tube([(s * .2, -.1, .12), (s * .34, -.55, .2), (s * .36, -.78, .08)], .19, jean, perso=True); tube([(s * .36, -.72, .12), (s * .38, -.82, -.12), (s * .38, -.8, -.42)], .165, jean, perso=True); boule((s * .4, -.95, -.46), (.15, .27, .1), mat('#e9e6de', .6), seg=24, perso=True)
        tube([(s * .82, .5, .62), (s * .82, .1, .56), (s * .82, -.55, .54), (s * .82, -.72, .44)], .065, boisf); tube([(s * .82, -.62, .5), (s * .84, -.66, .0), (s * .86, -.7, -.5)], .055, boisf); tube([(s * .82, .5, .9), (s * .82, .52, .2), (s * .86, .62, -.5)], .055, boisf)
    boite((0, -.1, -.04), (1.45, 1.15, .28), mout, biseau=.1); boite((0, .52, .78), (1.45, .26, 1.55), mout, biseau=.11, rot=(-8, 0, 0))
A.placer((-1.12, 0, 0), (0, 0, 6), 1.)
# Micacael dans la voiturette
with Groupe() as B:
    m = charge('micacael', 'neutre', ech=.60, ou=(0, .1, -.42), cache=('lunette', 'bras_g', 'bras_d'), pose={'tete': (4, 0, 8)})
    brun = mat('#5b3820', .7)
    boite((0, -.55, -.02), (1.18, .75, .5), rouge, biseau=.17, perso=True); boite((0, .42, .02), (1.18, 1.2, .62), rouge, biseau=.14, perso=True)
    boite((0, -.95, -.17), (1.1, .16, .2), rouge, biseau=.07, perso=True)
    for s in (-1, 1):
        boule((s * .36, -.93, .06), (.13, .06, .13), blanc := mat('#fbfaf5', .3), seg=32, perso=True); boule((s * .36 - .02, -.985, .05), (.06, .025, .06), noir, seg=24, perso=True)
        for y in (-.55, .62): tour([(0, -.09), (.17, -.09), (.24, -.05), (.24, .05), (.17, .09), (0, .09)], noir, (s * .62, y, -.28), rot=(0, 90, 0), perso=True); boule((s * .72, y, -.28), (.03, .09, .09), jaune, seg=24, perso=True)
        tube([(s * .54, -.42, .2), (s * .52, -.38, .8), (s * .47, -.2, 1.32), (s * .4, .0, 1.42)], .06, jaune, perso=True); tube([(s * .54, .9, .2), (s * .52, .88, .8), (s * .47, .7, 1.32), (s * .4, .5, 1.42)], .06, jaune, perso=True)
        tube([(s * .33, .0, .52), (s * .42, -.2, .36), (s * .2, -.42, .46)], .075, mat('#e0a27c', .7), perso=True); boule((s * .19, -.44, .47), .1, brun, seg=24, perso=True)
    boite((0, .25, 1.43), (1.12, 1.15, .17), jaune, biseau=.08, perso=True)
    tour([(.2, -.025), (.235, 0), (.2, .025), (.17, 0), (.2, -.025)], noir, (0, -.42, .42), rot=(62, 0, 0), perso=True); boite((0, -.945, -.03), (.3, .06, .07), noir, biseau=.02, perso=True)
    nappe(lambda u, v: Vector(((u - .5) * .42, -1.045, -.1 - .16 * v)), image_mat(D + 'plaque.png'), 2, 2)
B.placer((1.12, -.1, .0), (0, 0, -12), 1.02)
camera((0, -7.4, .98), (-.06, 0, .76), 74)
lampe((-2.5, -5, 4.5), (0, 0, .7), 430, 1.5, '#fff0d8'); lampe((-2.2, .4, 1.6), (0, 0, .7), 40, .3, '#ffd48a', 'POINT'); lampe((4, -4, 3), (.5, 0, .7), 160, 1.5, '#ffe8cc')
rend(D + 'voiturette.png', W, H, N)
