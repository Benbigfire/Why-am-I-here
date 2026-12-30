# Le téléphone du sage : images

Rien à importer dans Unreal : le jeu lit directement `Content/Arc/Telephone` (images) et `Content/Arc/Textes/telephone.txt` (textes, mode d'emploi en haut du fichier).

Ajouter une publication :
1. une fonction de plus dans `scenes.py`, puis `python3 scenes.py nom` : écrit `Content/Arc/Telephone/nom.jpg` (640 x 640). Essai rapide : `Q=.5 N=8`.
2. une entrée dans `telephone.txt`, avec `photo : nom`.
3. `Outils/VerifTelephone` dit ce qui ne va pas et dessine l'écran sans Unreal.

Avant la première fois, sur une machine neuve : `pip install bpy numpy pillow scipy openexr`, puis `python3 Art/source/styliser.py` (modèles en bande dessinée, hors du dépôt), puis `python3 tetes.py`.
`ARC_SAGES` : dossier `Art/source` où se trouve `sages.py`, s'il n'est pas ici. Pas plus de deux rendus à la fois : la mémoire ne suit pas.

- Tout le monde a le visage du sage (`sages.py`) en d'autres couleurs. S'il change : `tetes.py`, puis `scenes.py`.
- Un mème donne l'idée, jamais l'image : pas de photo d'origine copiée, pas de marque, pas de vrai visage.
- Fond en image d'un message : une photo `fond_nom.jpg` (fonction `fonds`), puis `fond : nom` dans telephone.txt.
- `cadre.svg` : le téléphone, rendu en 840 x 1560 dans `cadre.png`. `coeur.png` et `coeur_plein.png` sont dessinés, sans script.
- Changer seulement les mots d'une image déjà rendue sur cette machine : `TEXTE=1 python3 scenes.py nom`. Le prénom dans `refus`, `dauphins` et `filtre` : `NOM=...` (Justin a donné son accord, 2026-12-30).
- `fusil` prend beaucoup de mémoire : le rendre seul, avec `Q=.8`.

## Le carré noir

`python3 scenes.py noir` refait `noir_0.jpg` (rien) à `noir_5.jpg` (tout près). Il n'est pas dans `telephone.txt` : le jeu l'ajoute au fil quand on défile longtemps. Les délais (`DarkFirst`, `DarkRest`...) et l'ordre des images (`Summon`) sont dans `Source/Arcanes/ArcTelephoneCore.h`. Ne rien y montrer de reconnaissable, surtout pas le pot. L'essayer dans le jeu : menu Debug, « Téléphone du sage : le carré noir, sans attendre ». Aller jusqu'au bout envoie le signal `telephone_noir`, prévu pour la suite.
Tout près, il crie : `telephone_cri`, fait par `Art/sons/source/telephone.py` (à importer avec `Art/importer_sons.py`). Il se coupe net, un seul petit flash passe (`FlashPeak`, `FlashTime`), et le fil redevient normal. Le flash se coupe dans Options, « Flash du téléphone ».
