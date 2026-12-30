# Importe les sons : Art/sons/SON_*.ogg -> /Game/Arc/Sons (faits par Art/sons/source/sons.py, qui écrit aussi ArcSonsTable.inl).
# Usage : UnrealEditor-Cmd.exe Arcanes.uproject -run=pythonscript -script="<chemin>/Art/importer_sons.py" -nullrhi
import glob
import os
import re

import unreal

ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Art")
RACINE = "/Game/Arc/Sons"
EAL = unreal.EditorAssetLibrary

fichiers = sorted(glob.glob(os.path.join(ART, "sons", "SON_*.ogg")))
noms = {os.path.splitext(os.path.basename(f))[0] for f in fichiers}

# Un son retiré du dossier ne doit pas rester dans le jeu. La liste de ce que ce script a importé est gardée à côté des sons :
# lui seul y écrit, et rien d'autre n'est jamais effacé.
DOSSIER = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), "Arc", "Sons")
LISTE = os.path.join(DOSSIER, "sons-importes.txt")


def sur_disque(nom):
    return os.path.join(DOSSIER, nom + ".uasset")


def ecrit_liste(contenu):
    os.makedirs(DOSSIER, exist_ok=True)
    with open(LISTE, "w", encoding="utf-8") as f:
        f.write("\n".join(sorted(contenu)) + "\n")


importes = set()
if os.path.exists(LISTE):
    with open(LISTE, encoding="utf-8") as f:
        importes = {n for n in f.read().split() if re.fullmatch(r"SON_\w+", n)}

# lancé en ligne de commande, Unreal n'a pas encore lu ses dossiers : sans cela, il ne voit pas les anciens sons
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
            unreal.log_error("ARCSON ancien son pas efface : %s (%s)" % (nom, e))
            continue
    unreal.log("ARCSON ancien son efface : " + nom)
inconnus = {os.path.splitext(os.path.basename(f))[0] for f in glob.glob(os.path.join(DOSSIER, "SON_*.uasset"))} - noms - importes
for nom in sorted(inconnus):
    unreal.log_warning("ARCSON son inconnu, laisse en place : " + nom)
ecrit_liste(noms | restes)  # avant l'import : s'il est coupé, la prochaine fois saura quand même ce qui vient d'ici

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
