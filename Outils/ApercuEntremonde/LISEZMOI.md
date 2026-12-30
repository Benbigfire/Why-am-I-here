# L'entremonde sans Unreal

Le passage entre la tour et le désert : déroulement, caméras, vagues et boules sont dans `Source/Arcanes/ArcEntremondeCore.h`.
Ces deux outils lisent ce même fichier.

    g++ -O2 -std=c++20 -Wall -Wextra -I../../Source/Arcanes verif_entremonde.cpp -o /tmp/verif_entremonde
    /tmp/verif_entremonde                  # la caméra ne saute pas, le héros reste à l'image, les vagues restent sous le plateau
    pip install bpy numpy pillow OpenEXR
    python3 ../../Art/source/styliser.py neutre entre_vague entre_ile entre_trou nuage
    python3 image.py image.png vagues 6.2 1600 24   # fichier, moment, secondes, largeur, qualité

Moments : aspire, vagues, reveil, marche, sommeil, reve, lever, recolte, table, emporte, chute.

Dans Unreal, après l'import (`ARC_SEUL=neutre,entre_vague,entre_ile,entre_trou`) : menu Debug, « L'entremonde »,
ou `Outils/essai_ath.ps1 -Classes entremonde`. `arc.EntremondeCalme 1` réduit le roulis et le flou.

`ambiances.py` : quatre autres ambiances, en images seulement, pour choisir (boîte à pâte, nuit liquide, page blanche, grand mélange).
Le pot et ses noms sont inventés ; rien de tout ça n'est dans le jeu.
Scènes `spirale:`, `nuit:` et `fin:` : le passage choisi (spirale, nuit liquide, page blanche, désert) en film lent, qui flotte ; `fin:N` = l'instant N/10 s,
`fin:0-276:2:0` = une image sur deux dans un dossier (deux programmes en parallèle : dernier nombre 0 et 1), puis ffmpeg à 12 images par seconde. Boum à 16 s, comme la musique.
