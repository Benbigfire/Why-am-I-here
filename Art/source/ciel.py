"""Les couleurs du ciel du train. Sert à Art/importer_fonds.py (dans Unreal) et à Outils/ApercuTrain/voyage.py (sans Unreal) : un seul endroit à changer.
Hauteurs en degrés au-dessus de l'horizon. Pendant un combat, on ne voit que de -4 à 0 ; le reste sert aux plans larges."""
CIEL = ((-6., '#ffc57c'), (-3.4, '#ffb27a'), (-1.6, '#eb9c92'), (.4, '#b98cb8'), (5., '#8f86c8'), (15., '#6f7ecb'), (32., '#5868b2'))
SABLES = '#c9653a', '#e58a55'  # la plaine au loin : creux et crêtes des dunes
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


def voile():
    """La brume du désert : couleur du ciel juste derrière, et sa part (0 à 1) dans le quatrième nombre. Q : la place du point avant la courbe de la voie.
    VoileAvant, VoileArriere : à quelle distance du groupe (Foyer) elle est pleine. C'est là que la terre finit : dissoute dans le ciel, elle finit sans qu'on le voie."""
    return _degrade() + "float V = Q.y - Foyer; float L = V > 0.0 ? VoileAvant : VoileArriere;\nreturn float4(K, smoothstep(%.1f, max(L, %.1f), abs(V)));" % (DEBUT, DEBUT + 1)


def plaine():
    """La plaine, vue de C : X vers le fond, Y le long de la voie. Glisse : ce qu'elle a reculé ; Pres, Loin : où sa brume commence, où elle est pleine."""
    f = lambda c: "float3(%.4f, %.4f, %.4f)" % tuple(lin(c))
    return _degrade() + ("float Y = P.y + Glisse;\nfloat O = 0.5 + 0.25 * sin(P.x / 1300.0 + 1.7 * sin(Y / 5200.0)) + 0.25 * sin(P.x / 2900.0 - Y / 7100.0 + 1.3 * sin(Y / 3100.0));\n"
                         "return lerp(lerp(%s, %s, O), K, smoothstep(Pres, Loin, length(float2(P.x, P.y - Foyer))));") % (f(SABLES[0]), f(SABLES[1]))


def hlsl():
    """P : la place du point ; C : celle de l'œil ; Soleil : côté, hauteur et rayon du soleil, en degrés (ArcTrain::SunSide, SunUp, SunSize)"""
    f = lambda c: "float3(%.4f, %.4f, %.4f)" % tuple(lin(c))
    return _degrade() + "float A = degrees(atan2(D.y, D.x));\n" + ("float R = length(float2(A - Soleil.x, E - Soleil.y)) / max(Soleil.z, 0.01);\nK = lerp(K, %s, 0.75 * exp(-R * R * 0.16));\n"
                "return lerp(K, %s * 1.6, 1.0 - smoothstep(0.985, 1.015, R));") % (f(HALO), f(DISQUE))


def image(np, A, E, soleil):
    """le même calcul, pour des tableaux d'angles ; couleurs linéaires"""
    pas = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))[..., None]
    K = np.array(lin(CIEL[0][1])) * np.ones(A.shape + (3,))
    for (a, _), (b, c) in zip(CIEL, CIEL[1:]):
        K += (np.array(lin(c)) - K) * pas(a, b, E)
    R = np.hypot(A - soleil[0], E - soleil[1]) / soleil[2]
    K += (np.array(lin(HALO)) - K) * (.75 * np.exp(-R * R * .16))[..., None]
    return K + (np.array(lin(DISQUE)) * 1.6 - K) * (1 - pas(.985, 1.015, R))
