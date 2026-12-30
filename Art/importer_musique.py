# Importe les musiques : Art/musique/MUS_*.wav et .ogg -> /Game/Arc/Musique
# (celles du musicien : Art/musique/source/musiques.py ; celles des étages, en boucle : Art/musique/source/etages.py).
# Usage : UnrealEditor-Cmd.exe Arcanes.uproject -run=pythonscript -script="<chemin>/Art/importer_musique.py" -nullrhi
import glob
import os
import re

import unreal

ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Art")
RACINE = "/Game/Arc/Musique"
EAL = unreal.EditorAssetLibrary

fichiers = sorted(glob.glob(os.path.join(ART, "musique", "MUS_*.wav")) + glob.glob(os.path.join(ART, "musique", "MUS_*.ogg")))
noms = {os.path.splitext(os.path.basename(f))[0] for f in fichiers}

# Un morceau retiré du dossier ne doit pas rester dans le jeu. La liste de ce que ce script a importé est gardée à côté des musiques :
# lui seul y écrit, et rien d'autre n'est jamais effacé.
DOSSIER = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), "Arc", "Musique")
LISTE = os.path.join(DOSSIER, "musiques-importees.txt")


def sur_disque(nom):
    return os.path.join(DOSSIER, nom + ".uasset")


def ecrit_liste(contenu):
    os.makedirs(DOSSIER, exist_ok=True)
    with open(LISTE, "w", encoding="utf-8") as f:
        f.write("\n".join(sorted(contenu)) + "\n")


importes = set()
if os.path.exists(LISTE):
    with open(LISTE, encoding="utf-8") as f:
        importes = {n for n in f.read().split() if re.fullmatch(r"MUS_\w+", n)}

# lancé en ligne de commande, Unreal n'a pas encore lu ses dossiers : sans cela, il ne voit pas les anciennes musiques
unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([RACINE], True)
restes = set()
for nom in sorted(importes - noms):
    if EAL.does_asset_exist(RACINE + "/" + nom):
        EAL.delete_asset(RACINE + "/" + nom)
    if os.path.exists(sur_disque(nom)):
        try:
            os.remove(sur_disque(nom))
        except OSError as e:
            restes.add(nom)
            unreal.log_error("ARCMUS ancienne musique pas effacee : %s (%s)" % (nom, e))
            continue
    unreal.log("ARCMUS ancienne musique effacee : " + nom)
inconnus = {os.path.splitext(os.path.basename(f))[0] for f in glob.glob(os.path.join(DOSSIER, "MUS_*.uasset"))} - noms - importes
for nom in sorted(inconnus):
    unreal.log_warning("ARCMUS musique inconnue, laissee en place : " + nom)
ecrit_liste(noms | restes)  # avant l'import : s'il est coupé, la prochaine fois saura quand même ce qui vient d'ici

total = 0
for f in fichiers:
    nom = os.path.splitext(os.path.basename(f))[0]
    t = unreal.AssetImportTask()
    t.filename = f
    t.destination_path = RACINE
    t.destination_name = nom
    t.automated = True
    t.replace_existing = True
    t.save = False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    son = EAL.load_asset(RACINE + "/" + nom)
    if not son:
        unreal.log_error("ARCMUS musique refusee : " + f)
        continue
    son.set_editor_property("looping", nom.startswith("MUS_etage") or nom in ("MUS_entre_spirale", "MUS_entre_nuit", "MUS_entre_page", "MUS_piano_saloon", "MUS_ouest", "MUS_bonus_ouest"))
    EAL.save_loaded_asset(son)
    total += 1
unreal.log("ARCMUS %d musiques importees" % total)
