"""Les petits films de l'arbre, en planches pour le jeu : 8 colonnes sur 6 lignes, 48 images, 12 par seconde (lues par AArcHUD::DrawFilm).
python3 planches.py <images de rendu.js>     réécrit celles dont les images sont là, Art/icones/films/T_Film_<capacité>.jpg, puis Outils/ath.ps1 -Importer"""
import os
import sys
from concurrent.futures import ThreadPoolExecutor

from PIL import Image

# numéro de scène dans film.cpp et scenes.h -> nom de la case dans ArcArbreCore.h
SCENES = dict(enumerate("chaine conducteur oeil volcan boule_pate colosse - - orage arc_fourchu deluge apres_pluie boule_feu trainee huile eclats_feu sol_ardent "
                        "retour_flamme charge lancee tourbillon belier tempete_lames dur_cuire relever meute danse_macabre legion archers_os rien_perd".split()))
W, H = 400, 224
SORTIE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../Art/icones/films")
os.makedirs(SORTIE, exist_ok=True)


def planche(scene):
    im = Image.new("RGB", (8 * W, 6 * H))
    for k in range(48):
        f = Image.open(f"{sys.argv[1]}/{scene * 120 + int(k * 2.5):04}.jpg").convert("RGB").resize((W, 225), Image.LANCZOS).crop((0, 0, W, H))
        im.paste(f, (k % 8 * W, k // 8 * H))
    im.save(f"{SORTIE}/T_Film_{SCENES[scene]}.jpg", quality=84)


with ThreadPoolExecutor(4) as ex:
    list(ex.map(planche, [s for s, nom in SCENES.items() if nom != "-" and os.path.exists(f"{sys.argv[1]}/{s * 120:04}.jpg")]))
