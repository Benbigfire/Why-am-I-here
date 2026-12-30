# L'entremonde sans Unreal

Le passage entre la tour et le désert : déroulement, caméras, décor et boules sont dans `Source/Arcanes/ArcEntremondeCore.h`.
La spirale, la rivière de nuit, le ciel et la page blanche sont quatre matières : `Art/source/entre_*.hlsl`, créées dans Unreal par `Art/importer_bd.py`.
Ces deux outils lisent ces mêmes fichiers.

    g++ -O2 -std=c++20 -Wall -Wextra -I../../Source/Arcanes verif_entremonde.cpp -o /tmp/verif_entremonde
    /tmp/verif_entremonde                  # rien ne saute, le héros reste à l'image (16:10, 16:9, 21:9), le décor laisse la place de marcher, tout est coloré à la fin
    pip install bpy numpy pillow OpenEXR
    python3 ../../Art/source/styliser.py neutre entre_ile entre_trou entre_pot nuage desert_ western_
    python3 image.py image.png nuit 6.2 1600 24   # fichier, moment, secondes, largeur, qualité

Moments : aspire, spirale, nuit, reveil, marche, sommeil, reve, lever, recolte, table, couleurs, chute (la chute se joue dans le vrai désert : seuls le héros, les nuages et le pot sont dessinés).

Dans Unreal, après l'import (`Art/importer_unreal.py` puis `Art/importer_bd.py`, avec `ARC_SEUL=entre_pot,neutre,entre_ile,entre_trou` ; les quatre matières se créent toutes seules) :
menu Debug, « L'entremonde », ou `Outils/essai_ath.ps1 -Classes entremonde`.
`arc.EntremondeCalme 1` réduit le roulis et le flou ; `arc.EntremondeForce` règle la lumière de la spirale, de la rivière et du ciel.

`ambiances.py` : quatre autres ambiances, en images seulement, pour choisir (boîte à pâte, nuit liquide, page blanche, grand mélange).
Le pot et ses noms sont inventés ; le jeu reprend les scènes `spirale:`, `nuit:` et `fin:`.
Scènes `spirale:`, `nuit:` et `fin:` : le passage choisi (spirale, nuit liquide, page blanche, désert) en film lent, qui flotte ; `fin:N` = l'instant N/10 s,
`fin:0-276:2:0` = une image sur deux dans un dossier (deux programmes en parallèle : dernier nombre 0 et 1), puis ffmpeg à 12 images par seconde. Boum à 16 s, comme la musique.
