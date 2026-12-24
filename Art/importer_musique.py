# Importe les musiques : Art/musique/MUS_*.wav -> /Game/Arc/Musique (faites par Art/musique/source/musiques.py).
# Usage : UnrealEditor-Cmd.exe Arcanes.uproject -run=pythonscript -script="<chemin>/Art/importer_musique.py" -nullrhi
import glob
import os

import unreal

ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Art")
RACINE = "/Game/Arc/Musique"
EAL = unreal.EditorAssetLibrary

# un morceau retiré du dossier ne doit pas rester dans le jeu
for chemin in EAL.list_assets(RACINE):
    nom = chemin.split(".")[-1]
    if nom.startswith("MUS_") and not os.path.exists(os.path.join(ART, "musique", nom + ".wav")):
        EAL.delete_asset(chemin)

total = 0
for f in sorted(glob.glob(os.path.join(ART, "musique", "MUS_*.wav"))):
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
    EAL.save_loaded_asset(son)
    total += 1
unreal.log("ARCMUS %d musiques importees" % total)
