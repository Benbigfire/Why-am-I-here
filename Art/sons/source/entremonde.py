"""Bruits de l'entremonde, tous calculés (aucun échantillon) et accordés à sa musique (ré majeur) : ils ne sonnent jamais faux par-dessus.
Usage : python3 entremonde.py dossier     les écrit pour les écouter. sons.py les prend ici (Benjamin les a aimés le 2026-12-30)."""
import os, sys
import numpy as np
import outils
from outils import *

BRUITS = {}   # nom : (prises, volume, portée en cm, écart minimal en s, niveau en dB, recette)
def bruitage(nom, prises, vol, portee, ecart, niveau):
    def d(f): BRUITS[nom] = (prises, vol, portee, ecart, niveau, f); return f
    return d
def hz(n): return 440 * 2 ** ((n - 69) / 12)
GAMME = [k for k in range(38, 100) if k % 12 in (2, 4, 6, 9, 11)]     # ré mi fa# la si
def note(k): return GAMME[k]
def ampli(x, monte, tombe): n = len(x); t = np.arange(n) / SR; return x * np.sin(np.pi / 2 * np.clip(t / monte, 0, 1)) ** 2 * np.sin(np.pi / 2 * np.clip((n / SR - t) / tombe, 0, 1)) ** 2
def loin(x, force=.45, d=2.6, g=0): return salle(x, d, force, 3800, g)
def blop(f, d, r, monte=.5, dec=.09):
    """une bulle qui éclate : la note monte vite en s'éteignant"""
    return sinus(d, lambda t: f * (1 + monte * (t / d) ** 1.4)) * np.exp(-np.arange(int(d * SR)) / SR / dec) * np.clip(np.arange(int(d * SR)) / SR / .005, 0, 1)
def perle(n, d=2.5, v=1.6): t = np.arange(int(d * SR)) / SR; f = hz(n); return (np.sin(2 * np.pi * f * t) + .2 * np.sin(2 * np.pi * f * 2 * t) * np.exp(-t * 2) + .06 * np.sin(2 * np.pi * f * 5.02 * t) * np.exp(-t * 8)) * np.exp(-t * v) * np.clip(t / .01, 0, 1)
def eau(d, a, b, r): return bande(r.normal(0, 1, int(d * SR)), a, b, 1)


@bruitage('entre_aspire', 2, .8, 6000, 2., -20)
def _(i, r):                  # pris par la spirale : un long souffle qui tourne et monte
    d = 5.5; q = np.linspace(0, 1, int(d * SR)); x = balaye(d, 120, 900 + 200 * i, 1.2, i + 3, .72) * (.65 + .35 * np.sin(2 * np.pi * (1.2 * q * d + .5 * (q * d) ** 2 / 3)))
    y = sum(sinus(d, lambda t, n=n: hz(n) * 2 ** (t / d * 7 / 12)) * a for n, a in ((50, .5), (57, .3), (62, .2))); return loin(mix((x, 1), (ampli(y, 2.8, 1.4), .5)), .5, g=i)
@bruitage('entre_vague', 6, .5, 7000, 5., -23)
def _(i, r):                  # une vague lente et épaisse, qui se retire dans un filet de bulles
    d = r.uniform(5., 7.5); q = np.linspace(0, 1, int(d * SR)); c = r.uniform(.4, .55); g = np.where(q < c, np.sin(np.pi / 2 * q / c) ** 2, np.cos(np.pi / 2 * (q - c) / (1 - c)) ** 2)
    x = mix((pic(eau(d, 90, 420, r)) * g, 1), (pic(eau(d, 400, 1500, r)) * g ** 3, .35)); L = [(x, 1), (sinus(d, hz(note(r.integers(3, 7))) / 2) * g ** 2, .16)]
    for _ in range(r.integers(4, 9)): L.append((blop(r.uniform(260, 800), .14, r), r.uniform(.04, .12), d * r.uniform(c, .92)))
    return loin(mix(*L), .35, g=i)
@bruitage('entre_bulle', 8, .45, 3500, .4, -22)
def _(i, r):                  # une à quatre bulles rondes, jamais au même rythme
    L = []; t = 0
    for k in range(1 + i % 4): L.append((blop(hz(note(r.integers(9, 17))), r.uniform(.12, .26), r, r.uniform(.25, .7), r.uniform(.05, .11)), r.uniform(.5, 1), t)); t += r.uniform(.07, .32)
    return loin(mix(*L), .5, 1.8, i)
@bruitage('entre_goutte', 8, .45, 3500, .4, -22)
def _(i, r):                  # une goutte accordée et son écho dans le noir
    f = hz(note(10 + (i * 3) % 8)); x = sinus(.6, lambda t: f * (1 + .4 * np.exp(-t * 60))) * np.exp(-np.arange(int(.6 * SR)) / SR * 11)
    p = r.uniform(.32, .6); return loin(mix((x, 1), (bas(x, 1500), .35, p), (bas(x, 900), .14, 2 * p)), .7, 3., i)
@bruitage('entre_souffle', 3, .5, 3000, 2., -24)
def _(i, r):                  # on se rendort : un soupir et une note qui descend
    d = 3.2 + .4 * i; x = balaye(d, 700 - 80 * i, 220, .8, i + 40, .35); return loin(mix((x, 1), (ampli(sinus(d, lambda t: hz(57 + 5 * (i % 2)) * 2 ** (-t / d * 5 / 12)), .8, 1.8), .35)), .5, g=i)
@bruitage('entre_reveil', 2, .55, 3000, 2., -22)
def _(i, r):                  # on ouvre les yeux : trois perles à l'envers, puis une à l'endroit
    L = [(ampli(perle(n, 1.6)[::-1], .8, .02), .4, .35 * k) for k, n in enumerate((62, 69, 74 + 4 * i))]; return loin(mix(*L, (perle(78 - i * 4 + 3 * i, 3), .8, 2.28)), .6, 3., i)
@bruitage('entre_boule', 5, .6, 2600, .1, -19)
def _(i, r):                  # ramasser : un petit baiser de pâte, et une perle plus haute à chaque boule (prise 1 à 5 dans l'ordre)
    n = (62, 66, 69, 74, 78)[i]; pate = mix((blop(190 + 18 * i, .16, r, 1.1, .05), 1), (bande(r.normal(0, 1, int(.07 * SR)), 300, 1400) * np.hanning(int(.07 * SR)), .5, .02), (blop(330 + 30 * i, .1, r, .8, .03), .6, .075))
    return loin(mix((pate, .9), (perle(n, 2.2, 2.2), .5, .07), (perle(n + 12, 1.8, 3), .16, .1)), .35, 2., i)
@bruitage('entre_couleur', 8, .55, 6000, .3, -21)
def _(i, r):                  # une couleur entre dans le monde : un coup de pinceau d'eau et son accord (prise 1 à 8, de plus en plus haut)
    n = note(5 + i + i // 3); d = 1.5; x = mix((balaye(d, 250, 1300 + 160 * i, 1., i + 60, .4), .7), *[(perle(m_, 2.6, 1.5), .45 - .1 * k, .32 + .09 * k) for k, m_ in enumerate((n, GAMME[min(len(GAMME) - 1, GAMME.index(n) + 2)], n + 12))])
    return loin(mix((x, 1), *[(blop(r.uniform(350, 1100), .12, r), .2, r.uniform(.15, 1.1)) for _ in range(4)]), .5, 2.6, i)
@bruitage('entre_monde', 1, .9, 9000, 3., -22)
def _(i, r):                  # le boum doux : le désert se pose tout autour
    t = np.arange(int(4 * SR)) / SR; g = np.sin(2 * np.pi * np.cumsum(36.7 + 60 * np.exp(-t * 14)) / SR) * np.exp(-t * 1.6); m_ = np.sin(2 * np.pi * np.cumsum(73.4 + 90 * np.exp(-t * 18)) / SR) * np.exp(-t * 3)
    return loin(mix((g, 1), (m_, .6), (balaye(3.2, 900, 160, .7, 80, .08), .45), *[(perle(n, 3.2, 1.2), .13, .03 * k) for k, n in enumerate((62, 69, 74, 78, 81))]), .5, 3.4)
@bruitage('entre_pot', 2, .7, 9000, 4., -20)
def _(i, r):                  # quelque chose d'immense et de creux passe derrière les nuages
    d = 6.; f = hz(38); x = sum(a * sinus(d, f * k * (1 + .004 * i)) * np.exp(-np.arange(int(d * SR)) / SR * z) for k, a, z in ((1, 1, .5), (2.76, .3, .9), (5.4, .1, 1.6), (2, .35, .6)))
    return loin(mix((ampli(x, .5, 2.5), 1), (balaye(d, 160, 110, .7, 90 + i, .4), .35)), .8, 4., i)


if __name__ == '__main__':
    outils.SORTIE = sys.argv[1]; os.makedirs(outils.SORTIE, exist_ok=True)
    for nom, (n, v, p, e, niv, f) in BRUITS.items():
        L = [ecrit(f'SON_{nom}_{i + 1}', f(i, np.random.default_rng(sum(map(ord, nom)) * 31 + i)), niv) for i in range(n)]
        print(nom, [(round(len(x) / SR, 1), round(float(np.abs(x).max()), 2)) for x in L])
