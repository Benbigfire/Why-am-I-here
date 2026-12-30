Neuf parodies pour les cadres du jeu : dragon (autoportrait au flash), barman (chapeau rouge en voiture), armure (portrait chromé), ogre (plateau-repas), squelette (trappe), mage (éclairs dans les yeux), ogre_soleil (torse nu au soleil), fusees (fauteuil volant), voiturette (salon).
Besoin : `pip install bpy numpy pillow scipy openexr`, et `python3 Art/source/styliser.py` une fois (Art/bd n'est pas dans le dépôt).
1. `python3 dessins.py /tmp/parodies` (étiquettes, ciel, forêt)
2. `python3 ogre.py` (et les autres) : l'image arrive dans /tmp/parodies. Essai rapide : `Q=.5 N=12`.
3. Rogner 5 pixels de bord, réduire à environ 1000 pixels de haut dans Art/parodies/photo_7.png à photo_15.png (même ordre), puis lancer Art/importer_photos.py dans Unreal.
base.py : charger et poser un modèle, tissu, étiquette, panneau posé sur un corps, caméra, rendu avec le trait BD.

## Garder les modèles 3D
`MODELES=<dossier> python3 fusees.py` enregistre la scène en `.blend` (tout, images comprises) et en `.glb` (seulement les objets fabriqués pour elle), sans calculer l'image. Une copie des neuf est dans Art/parodies/modeles.
Ces objets ne sont pas aux normes du jeu : couleur par matière et non par sommet, pas de limite de triangles. Dans les .glb, les tissus à rayures ou à carreaux perdent leur motif ; il est dans le .blend.
Seulement des images : ciel, forêt, volcans, feuillage, désert, étiquettes, texte et lueurs du mage, éclats et bords répétés de l'armure.
