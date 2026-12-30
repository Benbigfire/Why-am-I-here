"""Tous les sons du jeu : attaques, voix des boss, pas, ambiances.
Usage : python3 sons.py [début de nom ...]     écrit ../SON_<nom>_<n>.ogg, puis la table Source/Arcanes/ArcSonsTable.inl
Chaque son existe en plusieurs prises : le jeu ne rejoue jamais deux fois de suite la même. Sources et licences : ../LICENCES.md"""
import json, sys
from concurrent.futures import ProcessPoolExecutor
from outils import *

S = {}   # nom -> (prises, volume, portée en cm, écart minimal en s, fonction(i, r))
def son(nom, prises, vol=.7, portee=2600, ecart=.06):
    def d(f): assert nom not in S, nom; S[nom] = (prises, vol, portee, ecart, f); return f
    return d
def au(L, i): return L[i % len(L)]
def var(r, x=.06): return 1 + r.uniform(-x, x)
def fd(n): return lit('fd_ds' + n)
def corps(hz, d=.25, chute=60, dec=.06):
    """le poids d'un coup : une note grave qui tombe très vite"""
    x = sinus(d, lambda t: hz + chute * np.exp(-t * 35)); return x * np.exp(-np.arange(len(x)) / SR / dec)
def souffle(d, f0, f1, i, bosse=.45): return balaye(d, f0, f1, 1.1, i * 7 + 3, bosse)
def mouille(i, k=1.): return ton(lit(au(['squish-1', 'squish-3', 'squish-4', 'squish-5', 'squish-2'], i)), k)
def dalle(i, k=1.): return ton(lit(f'ground_slam-{i % 5 + 1}'), k)
def feu(d, i, grave=70, vif=2600):
    """un feu qui souffle : un grondement irrégulier, de l'air, des craquements"""
    r = np.random.default_rng(i); n = int(d * SR); m = 1 + .55 * pic(bas(r.normal(0, 1, n), 14)); x = bande(r.normal(0, .3, n), grave, 420) * 2.2 + bande(r.normal(0, .3, n), 400, vif) * .8
    cr = np.zeros(n); k = r.integers(0, n, int(d * 45)); cr[k] = r.uniform(-1, 1, len(k)) ** 3; return pic(x * m + haut(np.convolve(cr, np.exp(-np.arange(200) / 25), 'same'), 900) * .9)
def halo(x, force=.35, d=1.4): return salle(x, d, force, 5200, 5)


# ------------------------------------------------------------------ bruits de pas : quatre styles au choix
PAS = 8
@son('pas_cuir', PAS, .30, 1800, .12)      # semelle de cuir souple sur la dalle
def _(i, r): return mix((ton(lit(f'footstep0{i}'), var(r)), 1), (bas(ton(lit(f'cloth{i % 4 + 1}'), 1.3), 2500), .18, .02))
@son('pas_pierre', PAS, .26, 1800, .12)    # talon net sur la pierre
def _(i, r): return salle(mix((ton(lit(f'footstep_concrete_00{i % 5}'), var(r, .09)), 1), (corps(95, .1, 30, .02), .35)), .45, .16)
@son('pas_armure', PAS, .26, 1800, .12)    # botte lourde, un peu de mailles
def _(i, r): return mix((ton(lit(f'footstep_concrete_00{i % 5}'), .8 * var(r)), 1), (corps(75, .12, 30, .03), .6), (haut(ton(lit(f'chain-{(2, 4)[i % 2]}'), .9 * var(r)), 2500)[:int(.16 * SR)], .13, .015), (lit(au(['handleSmallLeather', 'clothBelt'], i), 0, .25), .15, .01))
@son('pas_feutre', PAS, .34, 1800, .12)    # très discret, feutré
def _(i, r): return bas(mix((ton(lit(f'footstep_carpet_00{i % 5}'), var(r, .1)), 1), (corps(80, .09, 20, .02), .3)), 2600)
@son('pas_eau', 6, .30, 1800, .12)         # dans une flaque, quel que soit le style
def _(i, r): return mix((ton(lit(au(['splash-4', 'swim-1', 'splash-2'], i)), 1.1 * var(r, .1))[:int(.35 * SR)], .8), (lit(f'footstep0{i}'), .5))
@son('pas_lourd', 5, .6, 3800, .16)        # les boss : on les sent marcher
def _(i, r): return salle(mix((dalle(i, .62), .9), (corps(48, .35, 40, .1), 1.1), (ton(lit(f'footstep_concrete_00{i}'), .5), .5)), .8, .2)

# ------------------------------------------------------------------ nos attaques
@son('epee', 5, .45)
def _(i, r): return mix((souffle(.26, 700, 3200, i), .9), (ton(lit(au(['knifeSlice', 'knifeSlice2'], i)), var(r, .12)), .35, .02))
@son('masse', 4, .5)
def _(i, r): return mix((souffle(.3, 260, 1300, i + 20), 1), (ton(lit('cloth4'), .9), .3))
@son('charge', 3, .6)
def _(i, r): return mix((souffle(.55, 220, 1500, i + 30, .3), 1), (dalle(i, .9), .5), (lit(f'clothBelt{"2" if i % 2 else ""}'), .3, .05))
@son('tourbillon', 3, .55)
def _(i, r): return mix(*[(souffle(.3, 500 + 80 * k, 2300 + 200 * k, i * 5 + k + 40), .9 - .12 * k, .15 * k) for k in range(3)], (lit('drawKnife2'), .25))
@son('lance_lourd', 3, .55)
def _(i, r): return mix((souffle(.42, 300, 1100, i + 50, .3), 1), (souffle(.25, 400, 1500, i + 55), .6, .2))
@son('cri_guerre', 2, .7, 3400)
def _(i, r): x = ton(lit(f'voix_cri{i + 1}'), .84); return salle(sature(mix((x, 1), (ton(x, .75), .5), (fd('sgtsit'), .25)), 1.6), .9, .22)
@son('trait', 5, .38)
def _(i, r):
    k = (1, 1.12, .94, 1.19, 1.06)[i]; x = sinus(.32, lambda t: 520 * k + 900 * k * np.exp(-t * 16)) * np.exp(-np.arange(int(.32 * SR)) / SR / .07)
    return halo(mix((x, .5), (souffle(.25, 900, 2800, i + 60, .2), .7), (ton(lit('impactGlass_light_00%d' % i), 1.3), .16)), .2, .6)
@son('eclair', 5, .6, 3000)
def _(i, r):
    d = .5; n = int(d * SR); x = np.zeros(n); a = 0
    while a < n: b = int(r.uniform(40, 380)); x[a:a + b] = r.normal(0, 1, len(x[a:a + b])) * r.choice([0, .25, 1], p=[.35, .3, .35]); a += b
    x = haut(x, 500) * np.exp(-np.arange(n) / SR / .13); return mix((x, 1), (sature(corps(70, .3, 160, .06), 2), .8), (souffle(.2, 5000, 1200, i + 70, .05), .8))
@son('orage', 2, .6, 3400)
def _(i, r): return mix((ton(lit('thunder-1', 0, 2.2), .95 + .1 * i), 1), (lit('wind-3'), .3))
@son('tonnerre', 3, .7, 4500)
def _(i, r): return mix((ton(lit('thunder-1', .3 * i, 3), (1.1, .92, 1.0)[i]), 1), (souffle(.3, 4500, 600, i + 80, .05), .7, .05), (corps(45, .8, 70, .25), .8, .05))
@son('feu_lance', 4, .55)
def _(i, r): return mix((env(feu(.7, i + 5), [(0, 0), (.05, 1), (.3, .6), (.7, 0)]), 1), (souffle(.5, 250, 1400, i + 90, .25), .7), (ton(fd('flamst'), 1.1 * var(r)), .4))
@son('vague', 3, .6)
def _(i, r): return mix((ton(lit(f'ocean_wave-{(2, 3, 1)[i]}', 0, 1.8), 1.25), 1), (lit(f'splash-{(2, 5, 1)[i]}'), .5, .15), (souffle(.5, 200, 900, i + 100), .4))
@son('soin', 3, .5)
def _(i, r):
    N = ([523.3, 659.3, 784, 1046.5], [587.3, 740, 880, 1174.7], [440, 554.4, 659.3, 880])[i]
    return halo(mix(*[(pic(sinus(1.1, f) + .3 * sinus(1.1, 2.01 * f)) * np.exp(-np.arange(int(1.1 * SR)) / SR / .32) * np.minimum(1, np.arange(int(1.1 * SR)) / 500), .4, .07 * k) for k, f in enumerate(N)], (haut(souffle(1., 1500, 5000, i + 110), 1200), .12)), .5)
@son('sacre', 3, .5)
def _(i, r): return halo(mix((ton(lit(f'impactBell_heavy_00{i}'), 1.25), .7), (souffle(.35, 300, 1400, i + 120, .3), .8)), .3)
@son('arc', 5, .45)
def _(i, r):
    c = sinus(.22, lambda t: 190 * (1 + .06 * i) * (1 + .5 * np.exp(-t * 60))) * np.exp(-np.arange(int(.22 * SR)) / SR / .035)
    return mix((c, .8), (ton(lit('impactWood_light_00%d' % i), 1.2), .35), (haut(souffle(.28, 1800, 4200, i + 130, .25), 900), .75, .02))
@son('givre', 4, .5)
def _(i, r): return mix((ton(lit(f'impactGlass_{("medium", "light")[i % 2]}_00{i}'), 1.15), .8), (haut(lit('ice-%d' % (i % 4 + 1), 0, .8), 700), .7, .02), (haut(souffle(.5, 6000, 2500, i + 140, .15), 1500), .5))
@son('huile', 2, .5)
def _(i, r): return mix((mouille(i, .7), 1), (lit('pour-1', 0, .6), .4, .05), (souffle(.25, 700, 1800, i), .4))
@son('pluie_fleches', 2, .5)
def _(i, r): return mix(*[(haut(souffle(.35, 3800, 1500, i * 20 + k + 150, .3), 700), r.uniform(.3, .8), .09 * k + r.uniform(0, .05)) for k in range(9)], *[(ton(lit(f'impactWood_light_00{k % 5}'), 1.2), .3, .3 + .1 * k) for k in range(6)])
@son('drain', 4, .22, 2000, .5)
def _(i, r): x = sinus(.8, lambda t: 110 * (1 + .05 * i) + 12 * np.sin(2 * np.pi * 5 * t)); return env(mix((sature(x, 3), .25), (tremble(souffle(.8, 300 + 40 * i, 700, i + 160, .5), 8, .5, i), 1)), [(0, 0), (.25, 1), (.8, 0)])
@son('relever', 3, .6)
def _(i, r): return salle(mix((ton(lit(f'zombie-{(1, 2, 4)[i]}'), .8), .9), (lit(au(['dig-1', 'leaves-3'], i)), .35), (dalle(i, .7), .5), (ton(lit('impactPlank_medium_00%d' % i), 1.4), .3, .15)), .9, .25)
@son('sang', 4, .5)
def _(i, r): return mix((mouille(i, .85), 1), (souffle(.3, 400, 1800, i + 170, .3), .8), (ton(fd('slop'), 1.3)[:int(.45 * SR)], .35, .05))
@son('sacrifice', 3, .7)
def _(i, r): return mix((ton(fd('slop'), .9 + .1 * i), .9), (corps(60, .4, 120, .09), 1), (lit(f'impactPlank_medium_00{i}'), .5), (mouille(i + 2, .7), .7, .04))
@son('morsure', 4, .6)
def _(i, r): return mix((souffle(.16, 400, 1300, i + 180, .7), .5), (ton(lit(f'impactWood_medium_00{i}'), .9), 1, .12), (ton(lit('chop'), .8 * var(r)), .8, .12), (mouille(i, .9), .6, .15))
@son('livre_vol', 3, .5)
def _(i, r): return mix((lit(f'bookFlip{i + 1}'), .6), (ton(lit('page_turn-%d' % (i + 1)), .8), .7, .08), (souffle(.6, 200, 900, i + 190), .9, .05))
@son('festin', 2, .8, 3400)
def _(i, r): return salle(mix((ton(lit(f'roar-{(4, 5)[i]}'), .8), 1), (ton(lit('impactPlank_medium_003'), .7), .9, .45), (mouille(i, .6), .8, .5), (ton(lit('misc_burp'), .8), .5, 1.0)), .9, .2)
@son('roulade', 4, .38)
def _(i, r): return mix((souffle(.32, 350, 1300, i + 200), .8), (ton(lit(f'cloth{i + 1}'), var(r)), .7), (bas(lit(f'footstep0{i}'), 1500), .4, .2))
@son('bouclier', 4, .6)
def _(i, r): return mix((ton(lit(f'impactPlate_heavy_00{i}'), var(r)), 1), (corps(80, .2, 60, .05), .6))

# ------------------------------------------------------------------ ce qui touche
@son('coup', 6, .45, 2600, .05)
def _(i, r): return mix((ton(lit(f'impactPunch_medium_00{i % 5}'), 1.1 * var(r)), 1), (haut(ton(lit(f'chop_food-{i % 3 + 4}'), 1.2), 900)[:int(.09 * SR)], .35), (corps(110, .12, 120, .025), .7))
@son('coup_lourd', 5, .6, 2600, .05)
def _(i, r): return mix((ton(lit(f'impactPunch_heavy_00{i}'), .92 * var(r)), 1), (corps(60, .26, 130, .06), 1), (dalle(i), .4))
@son('acheve', 5, .55, 2600, .05)
def _(i, r): return mix((ton(lit(f'impactPunch_heavy_00{i}'), 1.05), .9), (corps(52, .3, 170, .08), 1), (mouille(i), .35, .03), (haut(ton(lit(f'impactPlank_medium_00{i}'), 1.5), 600), .35, .02))
@son('heros_touche', 6, .6, 2600, .12)     # on doit sentir qu'on vient de prendre un coup
def _(i, r): return mix((ton(lit(f'impactPunch_heavy_00{i % 5}'), .8 * var(r)), 1), (corps(70, .22, 90, .055), 1.1), (lit(au(['handleSmallLeather', 'cloth1', 'dropLeather'], i)), .45, .01), (haut(ton(lit(f'chain-{(2, 4)[i % 2]}'), .8), 2000), .08, .02))
@son('heros_tombe', 3, .7)
def _(i, r): return salle(mix((ton(lit('dropLeather'), .8), 1), (corps(50, .4, 80, .1), .9), (ton(lit('impactPlate_medium_00%d' % i), .8), .3, .08), (lit('breath-%d' % (i % 2 + 1)), .3, .1)), .8, .25)
@son('explosion', 5, .7, 3400)
def _(i, r): return mix((ton(lit(f'explosionCrunch_00{i}'), 1.05 * var(r)), .8), (env(feu(1., i + 40), [(0, 1), (.15, .7), (1, 0)]), .7), (corps(42, .6, 120, .15), 1), (dalle(i), .5))
@son('choc', 5, .55, 2800)
def _(i, r): return mix((dalle(i, .85 * var(r)), 1), (corps(48, .35, 60, .09), .9))
@son('gerbe', 5, .5)
def _(i, r): return mix((ton(lit(f'splash-{i + 1}', 0, 1.4), .92 * var(r, .1)), 1), (bas(souffle(.4, 300, 900, i + 210, .2), 1500), .4))
@son('apparition', 4, .45)
def _(i, r): return mix((ton(lit(f'magic-{i + 1}'), .8), .5), (env(souffle(.9, 200, 1500, i + 220, .8), [(0, .2), (.75, 1), (.9, 0)]), .8))
@son('enclume', 5, .5, 3000)
def _(i, r): return salle(mix((ton(lit(f'impactMetal_medium_00{i}'), .9 * var(r)), .8), (ton(lit(f'impactBell_heavy_00{i}'), 1.7), .4), (haut(lit(f'hammer-{(3, 5)[i % 2]}'), 1500), .3)), 1, .2)
@son('gong', 2, .5, 4500, .5)
def _(i, r): return salle(mix((ton(lit('impactBell_heavy_004'), .5 + .06 * i), 1), (corps(55, 1.2, 20, .4), .8)), 1.8, .3)

# ------------------------------------------------------------------ petits ennemis : un son pour l'attaque, un pour la chute
def voix(nom, prises, f, vol=.45): S[nom] = (prises, vol, 2400, .16, f)
voix('gobelin_attaque', 4, lambda i, r: mix((ton(fd(au(['posit1', 'bgact', 'popain', 'dmpain'], i)), 1.45 * var(r))[:int(.55 * SR)], 1), (souffle(.22, 900, 2600, i + 300), .4, .15)))
voix('gobelin_mort', 3, lambda i, r: ton(fd(au(['bgdth1', 'bgdth2', 'podth3'], i)), 1.4 * var(r)))
voix('squelette_attaque', 4, lambda i, r: mix((haut(ton(lit(f'impactWood_light_00{i}'), 1.5), 500), .7), (haut(ton(lit(f'impactWood_light_00{i + 1}'), 1.7), 500), .5, .07), (sinus(.2, 230 + 20 * i) * np.exp(-np.arange(int(.2 * SR)) / SR / .03), .5, .16), (haut(souffle(.25, 1800, 4000, i + 310, .2), 900), .6, .17)))
voix('squelette_mort', 3, lambda i, r: mix(*[(ton(lit(f'impactWood_light_00{(i + k) % 5}'), r.uniform(1.2, 2)), .9 - .09 * k, .055 * k + r.uniform(0, .03)) for k in range(8)], (ton(fd('skedth'), 1.3), .25)))
voix('armure_attaque', 4, lambda i, r: mix((ton(lit(f'metalPot{i % 3 + 1}'), .8 * var(r))[:int(.4 * SR)], .4), (souffle(.32, 300, 1500, i + 320), 1, .12), (ton(lit('chain-%d' % (i % 4 + 1), 0, .4), .8), .2)))
voix('armure_mort', 3, lambda i, r: mix(*[(ton(lit(f'impactPlate_{("heavy", "medium", "light")[k % 3]}_00{(i + k) % 5}'), r.uniform(.75, 1.1)), .9 - .13 * k, .1 * k + r.uniform(0, .05)) for k in range(5)]))
voix('follet_attaque', 4, lambda i, r: mix((env(feu(.45, i + 60, 200, 4500), [(0, 0), (.06, 1), (.45, 0)]), 1), (sinus(.35, lambda t: 700 + 90 * i + 500 * t * 3) * np.exp(-np.arange(int(.35 * SR)) / SR / .09), .25)))
voix('follet_mort', 3, lambda i, r: mix((lit(f'hiss-{i + 1}'), .8), (sinus(.5, lambda t: 1300 + 100 * i - 1900 * t) * np.exp(-np.arange(int(.5 * SR)) / SR / .15), .3)))
voix('mutant_attaque', 4, lambda i, r: mix((ton(lit(au(['bubbles-2', 'bubbles-5', 'bubbles-3', 'drink-4'], i)), .8), .8), (mouille(i, .8), .8, .25), (ton(lit(f'zombie-{(3, 5, 4, 3)[i]}'), 1.1 * var(r)), .5)))
voix('mutant_mort', 3, lambda i, r: mix((ton(fd('slop'), .9 + .12 * i), 1), (ton(lit(f'zombie-{(5, 3, 4)[i]}'), .9), .6)))
voix('anguille_attaque', 4, lambda i, r: mix((S['eclair'][4](i, r), .7), (mouille(i, 1.1), .6), (ton(lit(f'hiss-{i + 1}'), .8), .35)))
voix('anguille_mort', 3, lambda i, r: mix((mouille(i, .7), 1), (S['eclair'][4](i + 1, r), .5, .1), (ton(lit(f'hiss-{i + 1}'), .6), .4)))
voix('ogre_attaque', 4, lambda i, r: salle(mix((ton(lit(f'roar-{(4, 5, 4, 5)[i]}'), (.95, 1.0, .85, .9)[i]), 1), (souffle(.6, 180, 800, i + 330, .8), .7, .3)), .6, .15), .6)
voix('ogre_mort', 2, lambda i, r: salle(mix((ton(lit(f'zombie-{(2, 1)[i]}'), .7), 1), (dalle(i, .6), 1, .9), (corps(42, .5, 50, .15), 1, .9)), .8, .2), .65)
voix('alerte', 5, lambda i, r: ton(fd(au(['posit2', 'posit3', 'posit1', 'bgsit1', 'bgsit2'], i)), 1.25 * var(r)), .3)

# ------------------------------------------------------------------ étage 1 : la Matriarche (pieuvre). Visqueux, sous l'eau, énorme
def boss(nom, prises, vol=.85, ecart=.1): return son(nom, prises, vol, 4800, ecart)
def glouglou(i, k=.55): return ton(lit(au(['bubbles-1', 'slime_001', 'bubbles-4'], i), 0, 2.2 if i % 3 else 1.4), k)
def bete_eau(i, k):
    """un cri de bête entendu à travers l'eau"""
    x = tremble(ton(lit(f'roar-{i % 3 + 1}'), k), 9, 25, i); return mix((bas(x, 900), 1), (bande(x, 900, 2600) * (1 + .6 * sinus(len(x) / SR + .01, 7)[:len(x)]), .45))
@boss('pieuvre_surface', 2)
def _(i, r): return salle(mix((bete_eau(i, .72), 1), (ton(lit('splash-3'), .6), .9), (ton(lit('ocean_wave-1'), .7), .6), (glouglou(i), .4, .4)), 1.3, .25)
@boss('pieuvre_plonge', 2, .75)
def _(i, r): return mix((ton(lit('splash-3'), .55 + .07 * i), 1), (glouglou(i, .5), .8, .5), (corps(40, .9, 40, .3), .7, .05))
@boss('pieuvre_appel', 3)
def _(i, r): return salle(mix((bete_eau(i + 1, .85), 1), (mouille(i, .5), .7), (glouglou(i, .7), .5, .2)), 1.1, .25)
@boss('pieuvre_encre', 2)
def _(i, r): return mix((ton(lit('pour-2', 0, 1.2), .55), .7), (ton(fd('slop'), .55), 1, .15), (env(souffle(1.1, 500, 160, i + 400, .25), [(0, 1), (1.1, 0)]), .9, .2), (corps(48, .5, 90, .12), .9, .2))
@boss('pieuvre_crache', 5, .7)
def _(i, r): return mix((mouille(i, .55 * var(r)), 1), (ton(fd(au(['firsht', 'slop'], i)), 1.1)[:int(.4 * SR)], .35), (souffle(.35, 700, 250, i + 410, .2), .8, .03), (corps(75, .2, 90, .05), .6))
@boss('tentacule_sort', 4, .7)
def _(i, r): return mix((ton(lit(f'splash-{(1, 5, 2, 3)[i]}', 0, 1.2), .7), 1), (mouille(i, .5), .8, .08), (corps(50, .5, 60, .12), .8))
@boss('tentacule_arme', 4, .5)
def _(i, r): return tremble(env(mix((ton(lit(au(['slime_001', 'creak2', 'bubbles-2', 'bubbles-5'], i), 0, .9), .6), .9), (ton(lit(au(['squish-2', 'squish-1'], i)), .45), .8, .1)), [(0, .3), (.7, 1), (1.6, .2)]), 12, 12, i)
@boss('tentacule_fouet', 5, .75)
def _(i, r): return mix((haut(ton(lit('whip-1'), .8 * var(r, .12)), 150), .7), (ton(lit(au(['slap-1', 'splash-5', 'splash-2'], i)), .75), 1, .05), (mouille(i, .7), .7, .05), (corps(55, .3, 80, .08), 1, .05))
@boss('tentacule_mort', 3, .6)
def _(i, r): return mix((ton(fd('slop'), .7 + .08 * i), 1), (bete_eau(i, 1.5), .4), (glouglou(i, .8), .4, .5))
@boss('pieuvre_touche', 3, .6, 2.5)
def _(i, r): return mix((bete_eau(i, 1.25)[:int(.9 * SR)], 1), (mouille(i, .6), .6))
@boss('pieuvre_mort', 1, .95)
def _(i, r): return salle(mix((bete_eau(1, .55), 1), (bete_eau(0, .75), .6, 1.2), (glouglou(0, .45), .9, 1.8), (ton(lit('splash-3'), .5), .8, 2.4)), 1.8, .3)

# ------------------------------------------------------------------ étage 2 : Micacaël. Une voix d'ange... et c'est une merde
def choeur(d, notes, i=0):
    """« aaah » céleste : des voix qui flottent, chacune un peu fausse"""
    t = np.arange(int(d * SR)) / SR; y = 0
    for k, f in enumerate(notes):
        for j in range(3):
            v = f * (1 + .004 * (j - 1)) * (1 + .005 * np.sin(2 * np.pi * (4.6 + .4 * j + .2 * k) * t + j + i)); ph = 2 * np.pi * np.cumsum(v) / SR; y = y + sum(np.sin(h * ph) * g for h, g in ((1, 1), (2, .5), (3, .28), (4, .1), (5, .06)))
    return pic(y) * np.minimum(1, t / .12) * np.minimum(1, (d - t) / (d * .45))
def prout(i, k=1., d=.5):
    """le contraire d'un ange"""
    r = np.random.default_rng(i + 77); n = int(d * SR); f = (75 + 12 * (i % 4)) * k * (1 + .25 * pic(bas(r.normal(0, 1, n), 9))) * np.linspace(1.15, .8, n); ph = np.cumsum(f) / SR; x = np.exp(-((ph % 1) * 5.5)) - .18
    return env(bande(sature(x * (1 + .5 * pic(bas(r.normal(0, 1, n), 30))), 2), 70, 1500), [(0, 0), (.03, 1), (d * .7, .8), (d, 0)])
def ange(v, i=0, accord=(392, 494, 587), grave=.86, sale=.3, ciel=.22, colere=0):
    """sa voix : l'homme au milieu, l'écho d'église autour, la boue dessous"""
    x = ton(lit('voix_mica_' + v), grave); x = sature(x, 1 + 2.5 * colere) if colere else x; d = len(x) / SR
    return halo(mix((x, 1), (bas(ton(lit('voix_mica_' + v), grave * .8), 700), .28 + .3 * colere), (choeur(d + .8, accord, i), ciel), (prout(i, .8, .45), sale, max(0, d - .18))), .28 + .1 * colere, 1.5)
@boss('mica_question', 3)
def _(i, r): return ange(f'question{i + 1}', i, ((392, 494, 587), (440, 554, 659), (349, 440, 523))[i], .9, 0, .3)
@boss('mica_merde', 4)
def _(i, r): return ange(f'merde{i + 1}', i, ((294, 349, 415), (277, 330, 392))[i % 2], .82, .55, .2)
@boss('mica_noupila', 3)
def _(i, r): return halo(mix((ange(f'noupila{i + 1}', i, (523, 659, 784), .95, 0, .26), 1), (S['soin'][4](i, r), .3, .1)), .2)
@boss('mica_merde_rage', 4, .95)
def _(i, r): return mix((ange(f'merde{4 - i}', i, (277, 330, 392, 466), .72, .7, .2, 1), 1), (ton(lit(f'roar-{4 + i % 2}'), .9), .35))
@boss('mica_noupila_rage', 2, .95)
def _(i, r): return ange(f'noupila{3 - i}', i, (523, 622, 740), .8, .3, .3, .8)
@boss('mica_arrive', 1, .9)
def _(i, r): return mix((choeur(3.4, (262, 330, 392, 523)), .45), (ange('arrive', 0, (523, 659, 784), .84, .8, .2), 1, .9), (lit('chime-2'), .25, .1))
@boss('mica_poing', 5, .65)
def _(i, r): return mix((ton(lit(f'voix_mica_han{i % 3 + 1}'), .8 * var(r)), .8), (souffle(.35, 200, 900, i + 430, .7), .7, .15))
@boss('mica_ecrase', 2, .8)
def _(i, r): return mix((ton(lit(f'voix_mica_han{3 - i}'), .7), 1), (souffle(.6, 160, 700, i + 440, .8), .8, .1))
@boss('mica_splat', 5, .75)
def _(i, r): return mix((mouille(i, .55 * var(r)), 1), (corps(52, .3, 90, .08), 1), (dalle(i, .8), .5), (prout(i, 1.2, .2), .25, .05))
@boss('mica_cri', 2, .95)
def _(i, r): x = ton(lit(f'voix_mica_ah{i + 1}'), .85); return salle(mix((sature(x, 3), .9), (tremble(ton(x, 1.26), 12, 18, i), .4), (choeur(2.2, (415, 440, 622), i), .3), (ton(lit('roar-1'), .9), .4)), 1.5, .3)
@boss('mica_mue', 1, .95)
def _(i, r): return mix((tremble(ton(lit('slime_001'), .6)[:int(2.2 * SR)], 10, 20), .8), *[(prout(k, 1 + .1 * k, .3), .35 + .05 * k, .25 * k + .1) for k in range(7)], (choeur(2.6, (277, 330, 392, 466, 554)), .4), (env(souffle(2.2, 120, 1600, 451, .95), [(0, 0), (2.1, 1), (2.2, 0)]), .7), (ton(fd('slop'), .6), 1, 2.15), (corps(40, .8, 130, .2), 1.1, 2.15))
@boss('mica_tourbillon', 2, .8)
def _(i, r): return mix(*[(souffle(.42, 180 + 30 * k, 700 + 90 * k, i * 9 + k + 460), 1, .3 * k) for k in range(8)], *[(mouille(k + i, .8), .4, .3 * k + .1) for k in range(8)], (tremble(ton(lit('voix_mica_ah2'), .9), 6, 60, i), .5))
@boss('mica_touche', 4, .6, 2.)
def _(i, r): return mix((ton(lit(f'voix_mica_{("han3", "han2", "han1", "ah1")[i]}'), .92)[:int(.5 * SR)], 1), (mouille(i, .8), .5))
@boss('mica_mort', 1, .95)
def _(i, r): return mix((ange('fin', 0, (523, 659, 784), .85, 0, .3), 1), (prout(3, .6, 1.4), .7, 2.0), (choeur(3, (262, 330, 392, 523)), .4, 1.8), (ton(fd('slop'), .6), .8, 3.1))
@boss('bombe_vol', 3, .4)
def _(i, r): return mix((souffle(.6, 900, 350, i + 480, .3), .8), (mouille(i, 1.1), .5))
@boss('bombe_eclate', 5, .6)
def _(i, r): return mix((mouille(i, .7), 1), (prout(i, 1.3, .3), .4, .03), (ton(lit(f'hiss-{i % 4 + 1}'), .6), .3, .08), (corps(70, .2, 80, .05), .7))

# ------------------------------------------------------------------ étage 3 : le Maître de forge. La braise, le métal, la chaleur
def troll(i, k=.8): return salle(mix((sature(ton(lit(f'voix_forge_han{i % 3 + 1}'), k), 2), .8), (ton(lit(f'roar-{4 + i % 2}'), .85 * k), .7)), .6, .15)
def fer(i, k=.5): return mix((ton(lit(f'impactMetal_heavy_00{i % 5}'), k * 1.3), .8), (ton(lit(f'impactBell_heavy_00{i % 5}'), k * 1.6), .6), (haut(lit(f'hammer-{(3, 5)[i % 2]}'), 1200), .3))
@boss('forge_arrive', 1, .95)
def _(i, r): return salle(mix((ton(lit('roar-2'), .8), 1), (sature(ton(lit('voix_forge_rage'), .7), 2), .6, .2), (fer(1), .8, 2.3), (feu(3., 81), .3)), 1.5, .3)
@boss('forge_arme', 4, .65)          # il lève son marteau : l'effort, la braise qui respire
def _(i, r): return mix((troll(i), 1), (env(feu(.8, i + 82), [(0, 0), (.6, .8), (.8, 0)]), .4), (ton(lit(f'chain-{(1, 3)[i % 2]}', 0, .5), .6), .12))
@boss('forge_balaie', 4, .8)         # le marteau passe : lourd, long
def _(i, r): return mix((souffle(.75, 110, 620, i + 500, .5), 1.2), (souffle(.6, 300, 1400, i + 505, .5), .5, .08), (env(feu(.6, i + 86), [(0, 0), (.3, .7), (.6, 0)]), .4))
@boss('forge_frappe', 4, .95)        # le marteau tombe du ciel
def _(i, r): return salle(mix((dalle(i, .6), 1), (corps(36, .9, 90, .24), 1.4), (ton(lit(f'explosionCrunch_00{i}'), .85), .6), (fer(i, .5), .35), (ton(lit('impactMining_00%d' % i), .7), .5)), 1.2, .25)
@boss('forge_vent', 3, .7)           # la vague de vent qui pousse
def _(i, r): return mix((souffle(1.2, 1000, 140, i + 510, .15), 1.2), (ton(lit('wind-3'), .8), .5))
@boss('forge_enclume', 3, 1., .25)   # le coup sur l'enclume : il annonce tout le reste
def _(i, r): return salle(mix((fer(i, .46), 1), (ton(lit('impactBell_heavy_002'), .55 + .04 * i), .8), (corps(44, .9, 90, .22), 1), (haut(ton(lit('impactMetal_light_00%d' % i), 1.4), 2000), .35)), 2.4, .4)
@boss('forge_lave_tombe', 3, .8)     # la lave coule dans les bains
def _(i, r): return mix((env(feu(2., i + 90, 50, 900), [(0, 0), (.3, 1), (1.3, .7), (2, 0)]), 1), (ton(lit('bubbles-1', 0, 1.6), .45), .7, .2), (ton(lit(f'hiss-{i + 1}'), .6), .35, .3), (corps(40, .6, 50, .2), .7, .25))
@boss('forge_lave_jet', 4, .8)       # un bac projette sa lave
def _(i, r): return mix((env(feu(1.2, i + 95, 60, 1800), [(0, 0), (.08, 1), (.5, .6), (1.2, 0)]), 1), (ton(fd('slop'), .6 + .05 * i), .7), (corps(50, .5, 130, .13), 1), (ton(lit(f'hiss-{i + 1}'), .75), .3, .4))
@boss('forge_bond', 2, .8)
def _(i, r): return mix((troll(i + 1, .85), 1), (souffle(.7, 140, 700, i + 520, .35), .9, .1))
@boss('forge_pied', 3, .9)           # le coup de pied dans la face
def _(i, r): return mix((souffle(.2, 200, 900, i + 530, .8), .6), (ton(lit(f'impactPunch_heavy_00{i}'), .6), 1.2, .16), (corps(50, .4, 150, .1), 1.2, .16), (troll(i), .4, .1))
@boss('forge_rage', 1, 1.)           # la lave lui tombe dessus, il prend feu
def _(i, r): return salle(mix((ton(lit('roar-1'), .72), 1), (ton(lit('roar-3'), .8), .6, .3), (sature(ton(lit('voix_forge_rage'), .65), 3), .7, .1), (env(feu(3.4, 101, 60, 3200), [(0, 0), (.4, 1), (3.4, 0)]), .8)), 1.4, .3)
@boss('forge_frappe_feu', 4, 1.)     # dernière phase : chaque coup éclate en lave
def _(i, r): return mix((S['forge_frappe'][4](i, r), .8), (env(feu(1.5, i + 105, 60, 3200), [(0, 1), (.3, .8), (1.5, 0)]), .9), (ton(lit(f'explosionCrunch_00{i + 1}'), .8), .6))
@boss('forge_touche', 4, .6, 2.)
def _(i, r): return ton(troll(i, .95), 1.05)[:int(.7 * SR)]
@boss('forge_mort', 1, 1.)
def _(i, r): return salle(mix((ton(lit('roar-2'), .65), 1), (fer(0, .42), 1, 2.6), (dalle(0, .5), 1.2, 3.1), (corps(34, 1., 60, .3), 1.3, 3.1), (ton(lit('hiss-1'), .4), .5, 3.3)), 1.8, .35)

# ------------------------------------------------------------------ étage 4 : le peintre, ses toiles
def artiste(v, k=1.12): x = ton(lit('voix_peintre_' + v), k); return salle(haut(x, 170), .5, .1, 4000)
def pate(i, k=1.): return mix((mouille(i, .95 * k), 1), (ton(lit(au(['slap-1', 'pop-1', 'pop-5'], i)), k), .5))
@boss('peintre_bla', 8, .75)
def _(i, r): return artiste(f'bla{i + 1}', (1.12, 1.16, 1.1, 1.14)[i % 4])
@boss('peintre_rire', 2, .75)
def _(i, r): return artiste(f'rire{i + 1}', 1.1)
@boss('peintre_colere', 3, .85)
def _(i, r): return artiste(f'colere{i + 1}', 1.14)
@boss('peintre_saut', 1, .85)
def _(i, r): return mix((artiste('saut'), 1), (souffle(.9, 300, 1200, 540, .4), .5, .3))
@boss('peintre_coup', 5, .7)
def _(i, r): return mix((artiste(f'han{i % 3 + 1}', 1.08 + .04 * (i % 2)), .9), (souffle(.3, 500, 1800, i + 545), .6, .12))
@boss('peintre_touche', 4, .75, 1.)
def _(i, r): return mix((artiste(f'aie{i % 3 + 1}', (1.1, 1.14, 1.1, 1.2)[i]), 1), (pate(i), .3))
@boss('peintre_mort', 1, .9)
def _(i, r): return mix((artiste('fin', 1.05), 1), (dalle(1, .9), .6, 1.4), (ton(lit('impactWood_light_001'), 1.4), .5, 1.6), (ton(lit('impactWood_light_002'), 1.5), .4, 1.75))
@boss('peinture_jet', 4, .65)
def _(i, r): return mix((souffle(.45, 400, 1500, i + 550, .35), .8), (mouille(i, 1.1), .7), (lit('pour-1', 0, .4), .3, .05))
@boss('peinture_splash', 5, .7)
def _(i, r): return mix((pate(i, .8 * var(r)), 1), (ton(lit(f'splash-{(2, 4, 5, 1, 2)[i]}', 0, .6), .9), .5), (corps(65, .2, 80, .05), .7))
@boss('toile_sort', 3, .7)
def _(i, r): return halo(mix((ton(lit(f'cloth{i + 1}'), .6), .8), (lit('creak%d' % (i + 1)), .4), (pate(i, .6), .7, .3), (env(souffle(1.1, 200, 1700, i + 560, .7), [(0, .2), (.8, 1), (1.1, 0)]), .7)), .3)
@boss('copie_bla', 4, .8)            # l'autoportrait : la même voix, mais creuse et fausse
def _(i, r): x = ton(lit(f'voix_peintre_bla{i * 2 + 1}'), .8); return salle(mix((x, 1), (ton(x, 1.03), .5, .012), (ton(x, .75), .35)), 1., .25)
@boss('copie_coup', 4, .75)
def _(i, r): return mix((ton(lit(f'voix_peintre_han{i % 3 + 1}'), .75), .8), (souffle(.45, 250, 1200, i + 570), .9, .1), (mouille(i, .7), .3, .15))
@boss('machoire', 3, .8)
def _(i, r): return mix((ton(lit(f'impactWood_heavy_00{i}'), .8), 1), (ton(lit('impactPlank_medium_00%d' % i), .8), .8, .012), (mouille(i, .7), .5, .02), (corps(60, .25, 100, .06), .8))
@boss('copie_garde', 3, .6)
def _(i, r): return halo(mix((lit(f'impactWood_medium_00{i}'), .9), (ton(lit(f'magic-{i + 2}'), 1.2), .3)), .25)
@boss('copie_mort', 1, .9)
def _(i, r): x = ton(lit('voix_peintre_fin'), .7); return salle(mix((x, 1), (ton(lit('cloth1'), .5), .6, 1.4), (ton(lit('impactPlank_medium_002'), .7), .9, 1.9), (pate(1, .5), .8, 1.9)), 1.2, .3)
@boss('cavalier_arme', 3, .7)
def _(i, r): return mix((ton(lit('horse-1'), (.85, .95, .78)[i]), .9), (ton(lit(f'chain-{(1, 3, 2)[i]}'), .8), .12))
@boss('cavalier_galop', 3, .75)
def _(i, r): return mix(*[(mix((dalle((i + k + j) % 5, 1.05 * var(r)), .8), (ton(lit(f'impactWood_medium_00{(k + j) % 5}'), 1.1), .35)), (1, .7, .85)[j], .29 * k + (.0, .09, .17)[j]) for k in range(5) for j in range(3)], (souffle(1.5, 200, 1000, i + 580), .4))
@boss('cavalier_lance', 4, .75)
def _(i, r): return mix((souffle(.5, 260, 1700, i + 585), 1), (ton(lit('drawKnife%d' % (i % 3 + 1)), .7), .35), (ton(lit(f'impactPlate_light_00{i}'), .8), .3, .05))
@boss('cavalier_chute', 1, .9)
def _(i, r): return mix((ton(lit('horse-1'), .7), .8), *[(ton(lit(f'impactPlate_heavy_00{k}'), .75), .9 - .12 * k, .9 + .13 * k) for k in range(5)], (dalle(2, .6), 1, .9))
@boss('cavalier_pleure', 4, .5)
def _(i, r): x = ton(lit(f'voix_pleure{i % 2 + 1}'), (.9, .95, .82, .87)[i]); return salle(mix((bande(x, 180, 1900), 1), (bas(x, 400), .4)), .8, .25)
@boss('cavalier_touche', 4, .55, 1.5)
def _(i, r): return mix((ton(lit(f'impactPlate_medium_00{i}'), .85), 1), (corps(70, .2, 80, .05), .6))
@boss('cavalier_mort', 1, .85)
def _(i, r): return mix((S['cavalier_pleure'][4](0, r), .8), *[(ton(lit(f'impactPlate_{("heavy", "medium")[k % 2]}_00{k % 5}'), .7 + .05 * k), .9 - .1 * k, .9 + .14 * k) for k in range(6)])
@boss('cri_hurle', 3, .85)           # le Cri de Munch
def _(i, r): x = ton(lit(f'voix_cri_munch{i + 1}'), 1.0); return salle(mix((tremble(x, 7, 30, i), 1), (tremble(ton(x, 1.33), 9, 30, i + 5), .4), (tremble(ton(x, .75), 5, 40, i + 9), .4), (env(sinus(len(x) / SR, lambda t: 500 + 160 * np.sin(2 * np.pi * 1.3 * t)), [(0, 0), (.4, 1), (len(x) / SR, 0)]), .12)), 1.6, .4)
@boss('cri_arme', 2, .6)
def _(i, r): return env(mix((ton(lit('breath-3', 0, 1.4), 1.3), 1), (lit('ambi_glass_rub', 0, 1.), .3)), [(0, .2), (.9, 1), (1.1, 0)])
@boss('cri_touche', 3, .6, 1.5)
def _(i, r): return salle(ton(lit(f'voix_cri_munch{i + 1}'), 1.35)[:int(.45 * SR)], .7, .25)
@boss('cri_mort', 1, .85)
def _(i, r): x = lit('voix_cri_munch1'); n = len(x); k = np.linspace(1.15, .5, int(n * 1.4)); return salle(np.interp(np.cumsum(k), np.arange(n), x, right=0), 1.6, .4)

# ------------------------------------------------------------------ étage 5 : Vorgath
def drake(i, k=.75):
    """rugissement : la gorge, le grondement dessous, le souffle dessus"""
    x = ton(lit(f'roar-{i % 3 + 1}'), k); return mix((x, 1), (bas(ton(lit(f'roar-{(i + 1) % 3 + 1}'), k * .62), 300), .8), (haut(ton(lit(f'hiss-{i % 4 + 1}'), .35), 900), .18, .1))
def aile(i, k=1.): return mix((bas(souffle(.55 / k, 90, 420, i + 600, .4), 900), 1.3), (ton(lit(f'cloth{i % 4 + 1}'), .55 * k), .6, .08), (ton(lit('wing_flap-2'), .5 * k), .6, .05))
@boss('dragon_rugit', 3, .95, .6)
def _(i, r): return salle(drake(i, (.72, .8, .66)[i]), 1.7, .3)
@boss('dragon_gronde', 4, .5)
def _(i, r): return salle(bas(ton(lit(f'roar-{(2, 3, 1, 2)[i]}', (0, .6, .3, 1.2)[i], (1.2, 2., 1.7, 2.6)[i]), .62), 700), .9, .2)
@boss('dragon_inspire', 3, .8)       # il se remplit d'air : on sait que le feu arrive
def _(i, r): return mix((env(souffle(1.1, 160, 1500, i + 610, .92), [(0, .2), (1., 1), (1.1, 0)]), 1.1), (tremble(bas(ton(lit('roar-2', 0, .9), .7), 500), 10, 20, i), .5), (env(feu(1.1, i + 111), [(0, 0), (1., .6), (1.1, 0)]), .4))
@boss('dragon_feu', 3, .95)          # un seul long jet, comme à l'image
def _(i, r): return mix((env(feu(2.4, i + 115, 45, 3600), [(0, 0), (.07, 1), (1.6, .9), (2.4, 0)]), 1), (env(feu(2.2, i + 118, 90, 1500), [(0, 1), (2.2, 0)]), .6), (bas(drake(i, .7), 900)[:int(1.8 * SR)], .5), (corps(38, .8, 90, .25), .8))
@boss('dragon_mord', 4, .85)
def _(i, r): return mix((drake(i, 1.1)[:int(.5 * SR)], .7), (ton(lit(f'impactWood_heavy_00{i}'), .65), 1, .02), (ton(lit('impactPlank_medium_00%d' % i), .6), .8, .03), (corps(48, .35, 120, .09), 1, .02))
@boss('dragon_arme', 5, .6)
def _(i, r): return salle(drake(i, (1.25, 1.1, 1.35, 1.2, 1.0)[i])[:int(.65 * SR)], .6, .15)
@boss('dragon_griffe', 4, .8)
def _(i, r): return mix((souffle(.42, 240, 1900, i + 620), 1.1), *[(haut(ton(lit(f'impactMining_00{(i + k) % 5}'), 1.2), 500), .4, .16 + .05 * k) for k in range(3)], (corps(60, .25, 80, .06), .7, .16))
@boss('dragon_queue', 3, .85)
def _(i, r): return mix((souffle(.7, 100, 700, i + 630, .55), 1.3), (dalle(i, .6), .9, .3), (corps(42, .5, 70, .12), 1, .3), (ton(lit('impactMining_00%d' % i), .8), .4, .33))
@boss('dragon_aile', 5, .6, .3)
def _(i, r): return aile(i, var(r, .1))
@boss('dragon_pose', 2, 1.)
def _(i, r): return salle(mix((aile(i, .8), .7), (dalle(i, .5), 1.2, .25), (corps(32, 1.1, 90, .28), 1.5, .25), (ton(lit(f'explosionCrunch_00{i + 2}'), .7), .6, .25), (drake(i, .9), .5, .5)), 1.4, .3)
@boss('dragon_envol', 2, .8)
def _(i, r): return mix(*[(aile(i + k, .9 + .06 * k), 1 - .1 * k, .42 * k) for k in range(4)], (drake(i + 1, 1.0), .4, .1))
@boss('dragon_touche', 4, .6, 2.2)
def _(i, r): return drake(i, (1.4, 1.2, 1.5, 1.3)[i])[:int(.7 * SR)]
@boss('dragon_mort', 1, 1.)
def _(i, r): a = drake(0, .6); return salle(mix((a, 1), (drake(1, .5), .8, 1.7), (dalle(0, .45), 1.3, 4.4), (corps(30, 1.3, 60, .35), 1.5, 4.4), (bas(ton(lit('breath-3'), .5), 900), .6, 4.9)), 2.2, .35)

# ------------------------------------------------------------------ le train : bandits, dynamite, coffre-fort
def coup_de_feu(i, r, k, d): return mix((ton(lit(f'explosionCrunch_00{i % 5}'), k * var(r))[:int(d * SR)], .9), (corps(70, .18, 160, .05), .9), (haut(souffle(.09, 2500, 6000, i + 400, .05), 1500), .9))
@son('revolver', 5, .5, 3000)
def _(i, r): return salle(coup_de_feu(i, r, 1.75, .3), .7, .2, 3800)
@son('tromblon', 4, .65, 3400)
def _(i, r): return salle(mix((coup_de_feu(i, r, 1.05, .6), 1), (ton(lit(f'impactMetal_light_00{i % 3}'), .7), .25, .05), (corps(45, .4, 70, .12), .8)), .9, .22, 3200)
@son('bandit_arme', 4, .3, 1800)
def _(i, r): return mix((ton(lit(f'impactMetal_light_00{i % 3}'), 1.9 * var(r))[:int(.12 * SR)], .8), (ton(lit(f'impactMetal_light_00{(i + 1) % 3}'), 2.3 * var(r))[:int(.12 * SR)], .7, .11))
# les voix des bandits sont jouées par Benjamin (brut/bandit_1 à bandit_10) ; pour en changer une de rôle, déplacer son numéro
BANDITS = {'rire': (6, 7, 3, 2), 'parole': (1, 10), 'douleur': (4, 5), 'mort': (8, 9)}   # classés par lui
def bandit(role, prises, vol, ecart):
    # le premier tour garde sa voix telle quelle ; les suivants la rendent un peu plus grave, puis un peu plus aiguë
    S['bandit_' + role] = (prises, vol, 2800, ecart, lambda i, r: ton(lit(f'bandit_{au(BANDITS[role], i)}'), (1., .91, 1.08)[i // len(BANDITS[role]) % 3]))
bandit('rire', 8, .5, .9); bandit('parole', 6, .42, 2.2); bandit('douleur', 6, .5, .45); bandit('mort', 6, .55, .25)
@son('meche', 3, .4, 2200)
def _(i, r): x = haut(np.resize(lit(f'hiss-{i + 1}'), int(1.6 * SR)), 1800); return mix((env(x, [(0, .2), (.1, 1), (1.2, .7), (1.6, 0)]), .8), (env(feu(1.6, i + 90, 300, 6000), [(0, .3), (1.6, 0)]), .3))
@son('renvoi', 4, .6)
def _(i, r): return mix((ton(lit(f'impactPunch_heavy_00{i}'), .95 * var(r)), 1), (corps(80, .2, 90, .05), .6), (souffle(.3, 500, 2400, i + 430, .3), .8, .05))
@son('coffre_fort_coup', 4, .7, 3000)
def _(i, r): return salle(mix((ton(lit(f'impactPlate_heavy_00{i}'), .7 * var(r)), 1), (ton(lit(f'impactBell_heavy_00{i}'), .55), .35), (ton(lit(f'creak{i % 3 + 1}'), .7), .35, .25)), 1., .22)
@son('chariot_casse', 2, .75, 3600)
def _(i, r): return mix((ton(lit(f'impactWood_heavy_00{i}'), .6), 1), (ton(lit('impactPlank_medium_00%d' % i), .55), .9, .05), *[(ton(lit(f'impactWood_medium_00{(i + k) % 5}'), r.uniform(.7, 1.3)), .8 - .08 * k, .12 + .11 * k + r.uniform(0, .05)) for k in range(7)], (corps(46, .4, 110, .1), .9), (haut(souffle(.9, 900, 300, i + 610), 300), .3, .1))
@son('coffre_fort_ouvre', 2, .75, 3400)
def _(i, r): return salle(mix((ton(lit(f'impactPlate_heavy_00{i + 1}'), .6), 1), (ton(lit(f'creak{i + 1}'), .55), .6, .05), *[(ton(lit(f'chain-{(k % 4) + 1}'), 1.7 * var(r, .15))[:int(.35 * SR)], .5 - .04 * k, .3 + .13 * k) for k in range(8)]), 1., .2)
# ce qui se brise : du bois qui éclate, de la terre cuite qui tombe en morceaux ; puis les pièces dans la bourse
@son('casse_bois', 5, .5, 2600, .05)
def _(i, r): return salle(mix((ton(lit(f'impactPlank_medium_00{i}'), .85 * var(r, .1)), 1), (ton(lit(f'impactWood_heavy_00{i % 4}'), 1.1 * var(r, .1)), .7), (corps(80, .2, 50, .04), .5), *[(ton(lit(f'impactPlank_medium_00{(i + k) % 5}'), 1.5 * var(r, .25))[:int(.18 * SR)], .28 - .07 * k, .11 + .09 * k + r.uniform(0, .04)) for k in range(3)]), .5, .14)
@son('casse_pot', 5, .5, 2600, .05)
def _(i, r): return salle(mix((ton(lit(f'impactMining_00{i}'), 1.25 * var(r, .08)), .8), (bas(ton(lit(f'impactGlass_light_00{i}'), .62 * var(r, .08)), 3800), .8), (corps(140, .15, 60, .03), .4), *[(bas(ton(lit(f'impactGlass_light_00{(i + k + 1) % 5}'), .95 * var(r, .25)), 4200)[:int(.2 * SR)], .3 - .06 * k, .1 + .08 * k + r.uniform(0, .05)) for k in range(4)]), .5, .14)
@son('casse_pieces', 5, .4, 3200, .09)
def _(i, r): return halo(mix(*[(sinus(.3, lambda t, f=f: f * var(r, .015)) * np.exp(-np.arange(int(.3 * SR)) / SR / (.05 + .02 * k)), .4, .07 * k + r.uniform(0, .02)) for k, f in enumerate((1980, 2640, 2960)[:2 + i % 2])], *[(haut(ton(lit(f'impactPlate_light_00{(i + k) % 5}'), 1.9 * var(r, .1)), 1800)[:int(.2 * SR)], .35, .06 * k + .01) for k in range(2)]), .18, .6)
# le sifflet du train : trois tuyaux un peu faux, qui montent en pression puis retombent ; le frein : du fer qui crie
@son('train_sifflet', 2, .6, 6000)
def _(i, r):
    d = (1.5, 1.1)[i]; m = lambda f: lambda t: f * (1 - .10 * np.exp(-t * 16) - .05 * np.clip((t - d + .3) / .3, 0, 1) + .006 * np.sin(2 * np.pi * 5.5 * t))
    x = mix((sinus(d, m(466)), .5), (sinus(d, m(589)), .42), (sinus(d, m(702)), .36), (sinus(d, m(1180)), .1), (haut(souffle(d, 700, 5000, i + 520, .5), 900), .22))
    return salle(env(x, [(0, 0), (.09, 1), (d - .28, .9), (d, 0)]), 2.2, .35)
@son('train_frein', 2, .5, 6000)
def _(i, r):
    d = 1.5; m = lambda f: lambda t: f * (1 - .12 * t / d + .012 * np.sin(2 * np.pi * 23 * t))
    x = mix((sinus(d, m(2210)), .16), (sinus(d, m(2950)), .1), (sinus(d, m(1540)), .14), (haut(souffle(d, 900, 6000, i + 540, .5), 1200), .5), (corps(80, .7, 70, .05), .4))
    return salle(env(x, [(0, 0), (.12, 1), (.8, .7), (d, 0)]), 1.6, .3)

# ------------------------------------------------------------------ ambiances : rares, lointaines, jamais deux fois la même à la suite
def loin(x, d=2.2, sourd=1700, force=.7): return salle(bas(x, sourd), d, force, sourd)
def ambiance(etage, liste):
    S['amb_' + etage] = (len(liste), .22, 4500, 1., lambda i, r: liste[i](r))
goutte = lambda f: lambda r: salle(sinus(.12, lambda t: f + 1.9 * f * np.exp(-t * 32)) * np.exp(-np.arange(int(.12 * SR)) / SR / .03), 2., .6, 4200)
ambiance('egouts', [goutte(620), goutte(880), goutte(480), lambda r: loin(ton(lit('bubbles-1', 0, 1.4), .7)), lambda r: loin(ton(lit('water_flow-1', 0, 2.5), .8)), lambda r: loin(ton(lit('splash-4'), .7)), lambda r: loin(ton(lit('clang-1'), .6), 3), lambda r: loin(ton(lit('frog-2'), .55)), lambda r: loin(ton(lit('ambi_lunar_land', 1, 4), .5), 3)])
ambiance('crypte', [lambda r: loin(ton(lit('wind-1', 0, 4), .8)), lambda r: loin(ton(lit('wind-2', 0, 4), 1.2)), lambda r: loin(lit('ice-1'), 2.5, 3000), lambda r: loin(ton(lit('ice-2'), .8), 2.5, 3000), lambda r: loin(ton(lit('impactBell_heavy_001'), .45), 4), lambda r: loin(choeur(3.5, (220, 262, 330)), 3), lambda r: loin(ton(lit('doorClose_4'), .6), 3), lambda r: loin(ton(lit('ambi_glass_rub'), .7), 3, 2200), lambda r: loin(ton(lit('breath-3'), .75), 2.5, 1300)])
ambiance('forge', [lambda r: loin(fer(1, .7), 3), lambda r: loin(mix((fer(0, .8), 1), (fer(2, .8), .8, .62), (fer(3, .8), .9, 1.25)), 3), lambda r: loin(ton(lit('chain-1'), .5), 2.2, 2500), lambda r: loin(ton(lit('hiss-3'), .4), 2, 2600), lambda r: loin(ton(lit('lowFrequency_explosion_000'), .9), 3), lambda r: loin(feu(1.6, 131, 60, 1200) * np.hanning(int(1.6 * SR)), 1.5), lambda r: loin(ton(lit('creak2'), .45), 2.5), lambda r: loin(ton(lit('bubbles-1', 0, 2), .4), 2)])
ambiance('galerie', [lambda r: loin(lit('creak1'), 2, 2600), lambda r: loin(ton(lit('creak3'), .7), 2, 2600), lambda r: loin(lit('clock_tick-1'), 2, 3500), lambda r: loin(ton(lit('page_turn-5'), .9), 1.6, 3500), lambda r: loin(ton(lit('voix_peintre_rire1'), 1.1), 3), lambda r: loin(ton(lit('voix_peintre_bla8'), 1.1), 3, 1200), lambda r: loin(ton(lit('impactWood_light_002'), .9), 2.5, 2600), lambda r: loin(ton(lit('chime-3'), .8), 3), lambda r: loin(ton(lit('cloth1'), .7), 1.6)])
ambiance('sommet', [lambda r: loin(ton(lit('wind-2', 0, 5), .9), 1.5, 2600), lambda r: loin(ton(lit('wind-1', 1, 6), 1.3), 1.5, 2600), lambda r: loin(lit('misc_crow'), 2, 2600), lambda r: loin(mix((lit('crow-1'), 1), (ton(lit('crow-1'), .92), .7, .8)), 2, 2400), lambda r: loin(ton(lit('thunder-1'), .8), 2.5, 700), lambda r: loin(ton(lit('thunder-1', .5, 4), 1.05), 2.5, 500), lambda r: loin(ton(lit('leaves-4'), .6), 1.2, 2600), lambda r: loin(aile(2, .8), 2)])

# ------------------------------------------------------------------ tempêtes de sable : une poignée de sable jetée contre des planches, puis une bourrasque
# (le vent qui souffle sans arrêt est dans tempete.py : deux boucles qui ne tombent jamais ensemble)
def grains(d, n, r, forme):
    """n grains secs, répartis selon forme(t de 0 à 1)"""
    x = np.zeros(int(d * SR) + 400); t = r.uniform(0, 1, n * 4); t = t[r.uniform(0, 1, len(t)) < forme(t)][:n]
    for k in (t * d * SR).astype(int): m = r.integers(20, 110); x[k:k + m] += r.normal(0, 1, m) * np.exp(-np.arange(m) / (m * .25)) * r.uniform(.15, 1) ** 2
    return pic(bande(x, 1300, 8500))
@son('tempete_frappe', 8, .5, 3200, .12)
def _(i, r):
    d = r.uniform(.35, .75); f = lambda t: np.exp(-((t - .22) / (.13 + .16 * (t > .22))) ** 2)
    return mix((grains(d, int(d * 420), r, f), 1), (bas(ton(lit(f'impactWood_light_00{i % 5}'), r.uniform(.55, .8)), 900), .3, .2 * d), (haut(souffle(d, 700, 2600, i + 700, .25), 400), .35))
@son('tempete_bourrasque', 6, .55, 6000, 4.)
def _(i, r):
    d = r.uniform(2.6, 4.); x = mix((souffle(d, 150, 420 + 40 * i, i + 720, .55), 1), (souffle(d * .8, 380, 900, i + 730, .5), .35, .15 * d), (grains(d, int(d * 260), r, lambda t: np.exp(-((t - .55) / .2) ** 2)), .3))
    return mix((x, 1), (bas(ton(lit(f'creak{i // 2 % 3 + 1}'), .6), 1500), .22, .5 * d)) if i % 2 else x


NIVEAU = {'tempete_frappe': -21., 'tempete_bourrasque': -19., 'amb_': -24., 'pas_': -19., 'dragon_gronde': -20., 'drain': -21.}
MAX = {'dragon_rugit': 3.6, 'pieuvre_surface': 3.8, 'pieuvre_plonge': 3., 'pieuvre_appel': 3., 'dragon_pose': 3., 'dragon_envol': 3.2, 'dragon_mort': 8.5, 'apparition': 1.4, 'tentacule_mort': 1.8, 'forge_arrive': 4.2}   # au-delà, on éteint doucement
def fait(a):
    nom, i = a; f = S[nom][4]; x = f(i, np.random.default_rng(sum(map(ord, nom)) * 31 + i)); m = MAX.get(nom)
    if m and len(x) > m * SR: x = env(x[:int(m * SR)], [(0, 1), (m * .6, 1), (m, 0)])
    x = ecrit(f'SON_{nom}_{i + 1}', x, next((v for k, v in NIVEAU.items() if nom.startswith(k)), -17.)); return nom, i, len(x) / SR, float(np.abs(x).max())


if __name__ == '__main__':
    veut = [n for n in S if len(sys.argv) < 2 or n.startswith(tuple(sys.argv[1:]))]
    durees = {}
    with ProcessPoolExecutor(4) as p:
        for nom, i, d, c in p.map(fait, [(n, i) for n in veut for i in range(S[n][0])], chunksize=4): durees.setdefault(nom, []).append(round(d, 2))
    for n in veut: print(n, durees[n], end=' | ')
    T = ['// Écrit par Art/sons/source/sons.py : ne pas modifier à la main.', '// nom, prises, volume, portée (cm), écart minimal entre deux (s)']
    T += [f'{{ TEXT("{n}"), {s[0]}, {s[1]:.2f}f, {s[2]:.0f}.f, {s[3]:.2f}f }},' for n, s in S.items()]
    open(os.path.join(ICI, '..', '..', '..', 'Source', 'Arcanes', 'ArcSonsTable.inl'), 'w').write('\n'.join(T) + '\n')
    print(f'\n{len(S)} sons, {sum(s[0] for s in S.values())} prises')
