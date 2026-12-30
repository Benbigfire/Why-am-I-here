"""Les petits films de l'arbre, en planches pour le jeu : 8 colonnes sur 6 lignes, 48 images, 12 par seconde (lues par AArcHUD::DrawFilm).
python3 planches.py <images de rendu.js>     écrit Art/icones/films/T_Film_<capacité>.jpg, puis Outils/ath.ps1 -Importer"""
import os
import sys
from concurrent.futures import ThreadPoolExecutor

from PIL import Image

SCENES = {0: "chaine", 1: "conducteur", 2: "oeil", 3: "volcan", 4: "boule_pate", 5: "colosse"}  # numéro de scène dans film.cpp -> nom de la case dans ArcArbreCore.h
W, H = 400, 224
SORTIE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../Art/icones/films")
os.makedirs(SORTIE, exist_ok=True)


def planche(scene):
    im = Image.new("RGB", (8 * W, 6 * H))
    for k in range(48):
        f = Image.open(f"{sys.argv[1]}/{scene * 120 + int(k * 2.5):04}.jpg").convert("RGB").resize((W, 225), Image.LANCZOS).crop((0, 0, W, H))
        im.paste(f, (k % 8 * W, k // 8 * H))
    im.save(f"{SORTIE}/T_Film_{SCENES[scene]}.jpg", quality=88)


with ThreadPoolExecutor(4) as ex:
    list(ex.map(planche, SCENES))
