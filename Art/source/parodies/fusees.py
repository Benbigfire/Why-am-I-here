import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from base import *
import math, random
D = os.environ.get("SORTIE", "/tmp/parodies") + "/"; os.makedirs(D, exist_ok=True)
Q = float(os.environ.get("Q", "1")); N = int(os.environ.get("N", "40"))
S = neuf(); fond((.4, .5, .6), .7)
W, H = int(1115 * Q), int(1000 * Q)
met, gris, noir, bleu, cuivre = mat('#d4d9df', .3), mat('#a7adb5', .35), mat('#26272b', .6), mat('#2a8fe0', .15), mat('#b0572c', .5)
rose, dent, blanc = mat('#ee7f9c', .4), mat('#f7f3e6', .4), mat('#fbfaf5', .3)
def fusee(x, y, z, k=1.):
    with Groupe() as g:
        tour([(0, 0), (.17, 0), (.2, .12), (.2, .78), (.19, .86)], met, perso=True); tour([(.205, .62), (.225, .63), (.225, .75), (.205, .76)], noir, perso=True)
        tour([(.19, .86), (.185, .98), (.13, 1.14), (.06, 1.23), (0, 1.25)], bleu, perso=True); tour([(.12, .02), (.2, -.16), (.17, -.16), (.1, .02)], cuivre, perso=True)
        for a in (0, 120, 240): b = math.radians(a + 90); maille('aile', [(.19 * math.cos(b), .19 * math.sin(b), .3), (.42 * math.cos(b), .42 * math.sin(b), -.12), (.19 * math.cos(b), .19 * math.sin(b), .0)], [(0, 1, 2)], cuivre, perso=True).modifiers.new('e', 'SOLIDIFY').thickness = .03
        for r, l, h, f in ((.19, 2.1, '#ff5a12', 2.2), (.135, 1.75, '#ffa21c', 4.), (.08, 1.35, '#fff0a0', 8.)):
            o = tour([(r * .8, -.12), (r * 1.25, -.12 - l * .25), (r * .9, -.12 - l * .6), (.0, -.12 - l)], mat(h, .5, f), (0, -(.19 - r) * .0, 0), sub=1)
    g.placer((x, y, z), (33, 0, 0), k)
def main(p, m, cote, k=1.):   # les cornes du rock
    boule(p, (.1 * k, .075 * k, .11 * k), m, seg=24, perso=True)
    for dx, l in ((-.07, .27), (.07, .24)): tube([(p[0] + dx * k, p[1], p[2] + .05 * k), (p[0] + dx * 1.35 * k, p[1], p[2] + .15 * k), (p[0] + dx * 1.7 * k, p[1], p[2] + l * k)], .032 * k, m, perso=True); boule((p[0] + dx * 1.7 * k, p[1], p[2] + l * k), .033 * k, m, seg=12, perso=True)
    for dx in (-.025, .03): boule((p[0] + dx * k, p[1] - .07 * k, p[2] + .05 * k), (.032 * k, .04 * k, .05 * k), m, seg=12, perso=True)
    tube([(p[0] - cote * .08 * k, p[1] - .02, p[2] - .02 * k), (p[0] - cote * .17 * k, p[1] - .04, p[2] + .04 * k)], .03 * k, m, perso=True)
def langue(f, x, z, k=1.):
    q = f(x, z, 0); tube([(q.x, q.y + .06, q.z), (q.x, q.y - .13 * k, q.z - .02 * k), (q.x + .02, q.y - .19 * k, q.z - .13 * k), (q.x + .02, q.y - .17 * k, q.z - .25 * k)], .07 * k, rose, perso=True); boule((q.x + .02, q.y - .17 * k, q.z - .25 * k), .072 * k, rose, seg=20, perso=True)
# le gobelin en fauteuil
with Groupe() as A:
    g = charge('gobelin', 'content', cache=('arme', 'bras_g', 'bras_d', 'jambe_g', 'jambe_d'), pose={'tete': (-4, 6, 4)}, ech=1.15, ou=(0, 0, .02))
    for i in range(len(g['corps'].data.materials)): g['corps'].data.materials[i] = mat('#efece4', .8)
    peau, jean = mat('#8f9bc0', .6), mat('#33507c', .8)
    fc = devant([g['corps']]); drape(((-.17, .60), (.17, .60), (.18, .30), (-.18, .30)), fc, image_mat(D + 'lave.png'), .012, perso=True)
    ft = devant([g['tete'], g['visage_content']]); langue(ft, .0, .80, 1.1)
    for s in (-1, 1):
        tube([(s * .33, 0, .58), (s * .62, -.12, .36), (s * .60, -.42, .62)], .062, peau, perso=True); tube([(s * .30, .0, .62), (s * .43, -.04, .5)], .11, mat('#efece4', .8), perso=True); main((s * .60, -.45, .72), peau, s, 1.25)
        tube([(s * .18, -.1, .08), (s * .22, -.45, .14), (s * .22, -.72, .06)], .13, jean, perso=True); tube([(s * .22, -.7, .06), (s * .22, -.78, -.2), (s * .22, -.8, -.46)], .062, peau, perso=True)
        boule((s * .22, -.92, -.52), (.12, .23, .085), mat('#3b4a66', .7), seg=24, perso=True); boule((s * .22, -.95, -.57), (.13, .25, .05), blanc, seg=24, perso=True)
        tube([(s * .2, .2, .75), (s * .24, -.28, .6), (s * .24, -.3, .3), (s * .25, .1, .1)], .045, noir, perso=True)
        # roues
        x = s * .66; tour([(.60, -.045), (.67, -.03), (.67, .03), (.60, .045), (.58, 0), (.60, -.045)], noir, (x, .12, -.12), rot=(0, 90, 0), seg=64, perso=True); tour([(.53, -.02), (.58, -.025), (.58, .025), (.53, .02), (.53, -.02)], met, (x + s * .02, .12, -.12), rot=(0, 90, 0), seg=64, perso=True)
        for k in range(7): a = k * math.pi / 7; tube([(x, .12 + .55 * math.cos(a), -.12 + .55 * math.sin(a)), (x, .12, -.12), (x, .12 - .55 * math.cos(a), -.12 - .55 * math.sin(a))], .011, gris, perso=True)
        boule((x + s * .03, .12, -.12), (.07, .08, .08), gris, seg=20, perso=True)
        tour([(.1, -.03), (.14, -.02), (.14, .02), (.1, .03), (0, .02)], noir, (s * .42, -.62, -.62), rot=(0, 90, 0), perso=True)
        tube([(s * .5, .42, .95), (s * .5, .36, .9), (s * .5, .33, .4), (s * .5, .33, -.3)], .035, met, perso=True); tube([(s * .5, .42, .95), (s * .5, .62, .97)], .045, noir, perso=True)
        boite((s * .54, -.02, .30), (.12, .62, .07), noir, biseau=.03, perso=True); tube([(s * .5, -.3, .28), (s * .5, -.36, .2), (s * .5, -.36, -.1)], .03, met, perso=True)
        tube([(s * .45, -.1, -.08), (s * .45, -.52, -.05), (s * .4, -.64, -.2), (s * .38, -.72, -.6)], .033, met, perso=True); tube([(s * .42, -.62, -.62), (s * .42, -.5, -.3), (s * .42, -.5, -.06)], .026, met, perso=True)
        boite((s * .22, -.88, -.64), (.3, .36, .03), noir, biseau=.012, perso=True)
        fusee(s * .47, .80, .22, 1.05)
    boite((0, .02, -.06), (.98, .74, .12), noir, biseau=.04, perso=True); boite((0, .36, .38), (.92, .08, .78), noir, biseau=.03, perso=True)
A.placer((-.72, 0, .5), (-14, 0, 40), 1.02)
# le tonneau vivant
with Groupe() as B:
    t = charge('western_tonneau', perso=True); t['corps'].pass_index = 1; bpy.context.view_layer.update(); z = [(t['corps'].matrix_world @ v.co) for v in t['corps'].data.vertices]; hz = max(p.z for p in z); lx = max(p.x for p in z)
    t['racine'].scale = (.40 / lx, .40 / lx, 1.35 / hz); ft = devant([t['corps']]); bois = mat('#a9713f', .7)
    for s in (-1, 1):
        q = ft(s * .15, 1.02, .0); boule(q, (.125, .08, .145), blanc, seg=32, perso=True); boule((q.x + .015, q.y - .07, q.z - .01), (.055, .03, .062), mat('#17130f', .2), seg=24, perso=True); boule((q.x + .035, q.y - .1, q.z + .02), .014, mat('#ffffff', .2, 1.), seg=10, perso=True)
        tube([(q.x - .11, q.y - .03, 1.2 + s * .02), (q.x, q.y - .06, 1.25), (q.x + .11, q.y - .03, 1.2 - s * .02)], .03, mat('#4a2a18', .8), perso=True)
        tube([(s * .36, 0, .62), (s * .66, -.05, .42), (s * .68, -.2, .74)], .05, bois, perso=True); main((s * .68, -.22, .84), bois, s, 1.2)
        tube([(s * .17, 0, .06), (s * .2, -.05, -.2), (s * .2, .12, -.46)], .055, bois, perso=True); boule((s * .2, .04, -.52), (.085, .18, .065), bois, seg=24, perso=True)
        for k in range(4): boule((s * .2 - .06 + k * .04, -.13, -.52), .028, bois, seg=12, perso=True)
        tube([(s * .24, .3, 1.1), tuple(ft(s * .27, .8, .03)), tuple(ft(s * .27, .5, .03)), (s * .3, .25, .3)], .04, noir, perso=True); fusee(s * .27, .55, .22, .85)
    q = ft(0, .72, -.02); boule(q, (.19, .07, .13), mat('#4a1520', .6), seg=32, perso=True)
    for k in range(4): boite((-.09 + k * .06, q.y - .06, .80), (.052, .03, .055), dent, biseau=.01, perso=True)
    langue(ft, .02, .68, 1.0); boule(ft(0, .90, .02), (.055, .06, .05), bois, seg=20, perso=True)
B.placer((1.42, .6, 1.42), (-10, 14, 26), .98)
v = charge('dragon', 'content', ou=(.3, 9, 3.55), rz=60, ech=.17, perso=False)   # Vorgath au loin, a la place de l'avion
camera((0, -7.2, 1.0), (0, 0, 1.02), 72)
nappe(lambda u, w: Vector(((u - .5) * 13.5, 14, 7.1 - 12.1 * w)), image_mat(D + 'volcans.png', .6), 1, 1)
lampe((3, -5, 5), (0, 0, 1), 420, 1.2, '#e6f0ff'); lampe((-4, -2, -1), (-.8, 0, .6), 260, 1.2, '#ff8a3c'); lampe((-1.5, 3, 4), (0, 0, 1), 200, 1, '#ffb27a')
rend(D + 'fusees.png', W, H, N); halo(D + 'fusees.png')
