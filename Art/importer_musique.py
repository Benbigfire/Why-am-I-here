# Importe les musiques : Art/musique/MUS_*.wav et .ogg -> /Game/Arc/Musique
# (celles du musicien : Art/musique/source/musiques.py ; celles des étages, en boucle : Art/musique/source/etages.py).
# Usage : UnrealEditor-Cmd.exe Arcanes.uproject -run=pythonscript -script="<chemin>/Art/importer_musique.py" -nullrhi
import glob
import os

import unreal

ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Art")
RACINE = "/Game/Arc/Musique"
EAL = unreal.EditorAssetLibrary

fichiers = sorted(glob.glob(os.path.join(ART, "musique", "MUS_*.wav")) + glob.glob(os.path.join(ART, "musique", "MUS_*.ogg")))
noms = {os.path.splitext(os.path.basename(f))[0] for f in fichiers}

# un morceau retiré du dossier ne doit pas rester dans le jeu
for chemin in EAL.list_assets(RACINE):
    nom = chemin.split(".")[-1]
    if nom.startswith("MUS_") and nom not in noms:
        EAL.delete_asset(chemin)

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
    son.set_editor_property("looping", nom.startswith("MUS_etage"))
    EAL.save_loaded_asset(son)
    total += 1
unreal.log("ARCMUS %d musiques importees" % total)
