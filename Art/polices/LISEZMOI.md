# Polices d'écriture d'enfant

Deux polices choisies par Benjamin le 30 décembre 2026, gardées pour plus tard. **Le jeu ne les utilise pas encore.**

- `WAIH-Maternelle.ttf` : 4 ou 5 ans, au feutre. Le E a parfois une barre de trop.
- `WAIH-Boudins.ttf` : lettres en rouleaux de pâte.

Dessinées pour ce jeu, sans copier de police existante. Majuscules seulement : une minuscule donne une majuscule plus petite.
Accents français, œ, ç, guillemets, chiffres, $, ♥ ★ et flèches compris.

## Les utiliser dans le jeu
Copier le `.ttf` dans `Content/Arc/Police/`, que lit `ArcHUDPate.cpp`.
Chaque lettre et chaque chiffre a trois dessins qui alternent (OpenType `calt`), et les paires comme AV sont resserrées (`kern`).
À vérifier dans Unreal : la mise en forme rapide peut ignorer `calt` ; il faut alors `ETextShapingMethod::FullShaping`.

## Les refaire
`pip install fonttools shapely numpy`, puis dans `source/` : `python3 fabrique.py maternelle boudins` (résultat dans `source/out/`).
Les traits sont dans `lettres.py`, l'épaisseur et le tremblement dans `STY` (`fabrique.py`). `node apercu.js 2` refait les images (Playwright).
