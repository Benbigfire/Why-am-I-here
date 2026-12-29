"""Ce qui n'est pas dans le plan de ArcVillageCore : le train à quai et ce que pose UArcVillage. Mêmes mesures que ArcVillage.cpp."""
import math
def pose_tout(pose, S, J, D):
    if S == 0:
        for n, y in (('train_voiture_fermee', 0), ('train_wagon_plat', -1091), ('train_wagon_foin', -2091), ('train_wagon_prison', -3182), ('train_tender', 936), ('train_locomotive', 1833)): pose(n, 4165, y, -169, 90, 1.3)
        for x, y, yaw in J['portes']:
            s = 1 if y > 0 else -1
            if S == 0: pass
        # les battants du saloon : porte de la salle 1
        x, y, _ = J['portes'][0]; s = 1 if y > 0 else -1
        for k in (-1, 1): pose('western_battant', x + k * 84, y - s * 4, 0, -s * 90 + (180 if k * s > 0 else 0))
