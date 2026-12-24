# Importe les sons : Art/sons/SON_*.ogg -> /Game/Arc/Sons (faits par Art/sons/source/sons.py, qui écrit aussi ArcSonsTable.inl).
# Usage : UnrealEditor-Cmd.exe Arcanes.uproject -run=pythonscript -script="<chemin>/Art/importer_sons.py" -nullrhi
import glob
import os

import unreal

ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Art")
RACINE = "/Game/Arc/Sons"
EAL = unreal.EditorAssetLibrary

fichiers = sorted(glob.glob(os.path.join(ART, "sons", "SON_*.ogg")))
noms = {os.path.splitext(os.path.basename(f))[0] for f in fichiers}

# un son retiré du dossier ne doit pas rester dans le jeu
if EAL.does_directory_exist(RACINE):
    for chemin in EAL.list_assets(RACINE):
        nom = chemin.split(".")[-1]
        if nom.startswith("SON_") and nom not in noms:
            EAL.delete_asset(chemin)

taches = []
for f in fichiers:
    t = unreal.AssetImportTask()
    t.filename = f
    t.destination_path = RACINE
    t.destination_name = os.path.splitext(os.path.basename(f))[0]
    t.automated = True
    t.replace_existing = True
    t.save = True
    taches.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(taches)

manquants = [n for n in sorted(noms) if not EAL.does_asset_exist(RACINE + "/" + n)]
for n in manquants:
    unreal.log_error("ARCSON son refuse : " + n)
unreal.log("ARCSON %d sons importes sur %d" % (len(noms) - len(manquants), len(noms)))
