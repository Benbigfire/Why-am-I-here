# Vérifier le magasin sans Unreal

La place du marchand, son stock et les pièces gagnées sont dans `Source/Arcanes/ArcShopCore.cpp`, sans dépendance au moteur.

    g++ -O2 -std=c++17 -I../../Source/Arcanes verif.cpp ../../Source/Arcanes/ArcShopCore.cpp ../../Source/Arcanes/ArcMapCore.cpp -o verif
    ./verif 500 0           # 500 tours : le magasin tient-il partout, sans couper un passage ? combien de reliques achète-t-on ?
    ./verif 1 0 140 200 280 60   # essayer d'autres prix : petite, moyenne, grande, tirelire
    ./verif place 12 1      # place du magasin, graine 12, étage 1 : X Y, puis l'escalier

À relancer après un changement de la map, des vagues d'ennemis ou des prix. La liste des prix dans `verif.cpp` doit rester celle
d'`ArcRelics.cpp`.

- Modèles : `python3 Art/source/magasin.py` refait le marchand et l'étal ; `python3 Art/source/magasin.py image.png` en fait une image.
- Icônes : `python3 Art/icones/source/reliques.py Canard` refait une relique (`--brouillon` : plus vite, vers /home/user/out/br).
- `fiches.cpp` : la fiche d'une relique cache-t-elle un héros, à 2, 3 et 4 joueurs ? (commande en tête du fichier)
- En jeu : `Arc_Magasin` dans la console donne 1000 pièces et ouvre le magasin.
