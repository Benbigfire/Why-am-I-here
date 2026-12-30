"""Les couleurs du ciel du train. Sert à Art/importer_fonds.py (dans Unreal) et à Outils/ApercuTrain/voyage.py (sans Unreal) : un seul endroit à changer.
Hauteurs en degrés au-dessus de l'horizon. Pendant un combat, on ne voit que de -4 à 0 ; le reste sert aux plans larges."""
CIEL = ((-6., '#ffc57c'), (-3.4, '#ffb27a'), (-1.6, '#eb9c92'), (.4, '#b98cb8'), (5., '#8f86c8'), (15., '#6f7ecb'), (32., '#5868b2'))
SABLES = '#b9552f', '#e08a52'  # la plaine sous l'horizon : creux et crêtes des dunes
PLAINE_Z, PLAINE_FIN, PLAINE_BRUME = -2000., -3.6, -8.  # à quelle hauteur elle est (cm) ; elle se perd dans la brume entre ces deux hauteurs du regard, en degrés
DISQUE, HALO = '#ffe788', '#ffb04a'  # le soleil et sa lueur autour


def lin(c):
    v = [int(c[i:i + 2], 16) / 255 for i in (1, 3, 5)]
    return [x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in v]


def _degrade():
    """la couleur K du ciel dans la direction du point P vu de C, sans le soleil"""
    f = lambda c: "float3(%.4f, %.4f, %.4f)" % tuple(lin(c))
    t = "float3 D = normalize(P - C); float E = degrees(asin(clamp(D.z, -1.0, 1.0)));\nfloat3 K = %s;\n" % f(CIEL[0][1])
    for (a, _), (b, c) in zip(CIEL, CIEL[1:]):
        t += "K = lerp(K, %s, smoothstep(%.2f, %.2f, E));\n" % (f(c), a, b)
    return t


DEBUT = 12500.  # ArcTrain::VeilFrom


def _plaine():
    """pose sur K la plaine de sable vue sous l'horizon : elle n'a pas de maillage, donc ni bord ni trou. Derive : ce qu'elle a reculé avec le train."""
    f = lambda c: "float3(%.4f, %.4f, %.4f)" % tuple(lin(c))
    return ("float G = max(C.z - (%.1f), 100.0) / max(-D.z, 0.03); float Gx = C.x + D.x * G; float Gy = C.y + D.y * G + Derive;\n"
            "float O = 0.5 + 0.25 * sin(Gx / 1300.0 + 1.7 * sin(Gy / 5200.0)) + 0.25 * sin(Gx / 2900.0 - Gy / 7100.0 + 1.3 * sin(Gy / 3100.0));\n"
            "K = lerp(lerp(%s, %s, O), K, smoothstep(%.1f, %.1f, E));\n") % (PLAINE_Z, f(SABLES[0]), f(SABLES[1]), PLAINE_BRUME, PLAINE_FIN)


def voile():
    """La brume du désert : la couleur de ce qu'on verrait derrière (ciel et plaine), et sa part (0 à 1) dans le quatrième nombre. Q : la place du point avant la courbe de la voie.
    VoileAvant, VoileArriere : à quelle distance du groupe (Foyer) elle est pleine. C'est là que la terre finit : elle finit sans qu'on le voie. Au loin, le bas des falaises et le fond du canyon se perdent aussi dans la plaine."""
    return ("float V = Q.y - Foyer; float L = V > 0.0 ? VoileAvant : VoileArriere;\nfloat H = smoothstep(%.1f, max(L, %.1f), abs(V));\n"
            "H = max(H, (1.0 - smoothstep(-2200.0, -1400.0, Q.z)) * smoothstep(7000.0, %.1f, abs(V)));\n[branch] if (H <= 0.0) return float4(0.0, 0.0, 0.0, 0.0);\n" % (DEBUT, DEBUT + 1, DEBUT)
            + _degrade() + _plaine() + "return float4(K, H);")


def fondu():
    """La même brume pour une image du fond (X) ; de PiedHaut à PiedBas, en degrés, le pied des montagnes s'y perd aussi. R : la place du point tel qu'on le voit."""
    return _degrade().replace("P - C", "R - C") + _plaine() + ("float V = Q.y - Foyer; float L = V > 0.0 ? VoileAvant : VoileArriere;\n"
            "return lerp(X * Eclat, K, max(1.0 - smoothstep(PiedBas, PiedHaut, E), smoothstep(%.1f, max(L, %.1f), abs(V))));" % (DEBUT, DEBUT + 1))


def hlsl():
    """P : la place du point ; C : celle de l'œil ; Soleil : côté, hauteur et rayon du soleil, en degrés (ArcTrain::SunSide, SunUp, SunSize)"""
    f = lambda c: "float3(%.4f, %.4f, %.4f)" % tuple(lin(c))
    return _degrade() + "float A = degrees(atan2(D.y, D.x));\n" + ("float R = length(float2(A - Soleil.x, E - Soleil.y)) / max(Soleil.z, 0.01);\nK = lerp(K, %s, 0.75 * exp(-R * R * 0.16));\n"
                "K = lerp(K, %s * 1.6, 1.0 - smoothstep(0.985, 1.015, R));\n") % (f(HALO), f(DISQUE)) + _plaine() + "return K;"


def image(np, A, E, soleil, oeil, derive=0.):
    """le même calcul, pour des tableaux d'angles ; couleurs linéaires. soleil : None pour la brume, qui ne le montre pas ; oeil : sa place, en cm"""
    pas = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))[..., None]
    K = np.array(lin(CIEL[0][1])) * np.ones(A.shape + (3,))
    for (a, _), (b, c) in zip(CIEL, CIEL[1:]):
        K += (np.array(lin(c)) - K) * pas(a, b, E)
    if soleil:
        R = np.hypot(A - soleil[0], E - soleil[1]) / soleil[2]
        K += (np.array(lin(HALO)) - K) * (.75 * np.exp(-R * R * .16))[..., None]
        K += (np.array(lin(DISQUE)) * 1.6 - K) * (1 - pas(.985, 1.015, R))
    a, e = np.radians(A), np.radians(E)
    G = max(oeil[2] - PLAINE_Z, 100) / np.maximum(-np.sin(e), .03)
    Gx, Gy = oeil[0] + np.cos(a) * np.cos(e) * G, oeil[1] + np.sin(a) * np.cos(e) * G + derive
    O = (.5 + .25 * np.sin(Gx / 1300 + 1.7 * np.sin(Gy / 5200)) + .25 * np.sin(Gx / 2900 - Gy / 7100 + 1.3 * np.sin(Gy / 3100)))[..., None]
    S = np.array(lin(SABLES[0])) * (1 - O) + np.array(lin(SABLES[1])) * O
    return S + (K - S) * pas(PLAINE_BRUME, PLAINE_FIN, E)
