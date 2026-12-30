"""Ce qui n'est pas dans le plan de ArcVillageCore : le train à quai et ce que pose UArcVillage. Mêmes mesures que ArcVillage.cpp."""
import math
def pose_tout(pose, S, J, D):
    if S == 0:
        pose('western_entree', -4160, 0, 0, 180)
        for k in range(3): pose('western_voiture_express', 3860, -1130 - 1180 * k, -20, 180)
        for n, y in (('train_tender', 936), ('train_locomotive', 1833)): pose(n, 4165, y - 1130, -20, 90, 1.3)
        for i in range(7): k = (i + .4) / 7; pose('train_volute', 4165 + 300 * k * k + 60 * math.sin(i * 2.4) * k, 703 + 360, -20 + 910 + 816 * k, 90 + i * 77, max(.02, 1.7 * math.sin(math.pi * k ** .6)))
        for x, y, yaw in J['portes']:
            s = 1 if y > 0 else -1
            if S == 0: pass
        # les battants du saloon : porte de la salle 1
        x, y, _ = J['portes'][0]; s = 1 if y > 0 else -1
        for k in (-1, 1): pose('western_battant', x + k * 84, y - s * 4, 0, -s * 90 + (180 if k * s > 0 else 0))
    if S == 2:  # les grilles des cellules : fermées, ou ouvertes en vue calme (comme UArcVillage::BuildCells)
        for x, y, ouvert in J['grilles']: pose('western_grille', x, y + 62, 0, 180 - (100 if ouvert else 0))
