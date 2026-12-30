"""Le cri du carré noir, dans le téléphone du sage : entièrement calculé, sans échantillon.
Il monte en 1,5 s (CryTime, ArcTelephoneCore.h) et se coupe net : c'est le silence d'après qui fait « hop »."""
import numpy as np
from outils import *

def cri(i, r):
    d = 1.5; n = int(d * SR); t = np.arange(n) / SR; q = t / d
    # des voix trop proches les unes des autres, qui montent en se frottant
    v = sum(a * sinus(d, lambda s, f=f, k=k: f * (1 + 1.15 * (s / d) ** 1.7) * (1 + .018 * np.sin(2 * np.pi * (11 + 3 * k) * s + k))) for k, (f, a) in enumerate(((880, .8), (932, .8), (1245, .6), (1319, .6), (1865, .4), (1976, .35))))
    v = sature(v * (.7 + .3 * np.sign(np.sin(2 * np.pi * 47 * t))), 1.6)                       # râpeux, comme du métal qu'on gratte
    air = pic(bande(r.normal(0, 1, n), 1800, 6500)) * (.2 + .8 * q ** 2)
    sol = sature(sinus(d, lambda s: 52 + 26 * (s / d) ** 2), 2.5)                              # le ventre
    x = mix((v, 1), (air, .45), (sol, .7)); x = x[:n] * (.12 + .88 * q ** 1.3) * np.clip(t / .06, 0, 1)
    return bas(x, 7500)
