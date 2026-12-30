# Remplit les cadres : photos personnelles dans tableau_4, 5 et 6, parodies (Art/parodies) dans tableau_7 a 12.
# Donne /Game/Arc/Photos/T_Photo_N et M_Photo_N.
# Les photos ne sont PAS dans le depot (il est public). Sans elles, le jeu accroche ses tableaux habituels.
# ARC_PHOTOS est facultatif : sans lui, seules les parodies sont importees.
#   ARC_PHOTOS=<dossier avec photo_4.png, photo_5.png, photo_6.png>
#   UnrealEditor.exe Arcanes.uproject -ExecutePythonScript="<chemin>/Art/importer_photos.py" -RenderOffscreen -unattended
import os

import unreal

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
OUTILS = unreal.AssetToolsHelpers.get_asset_tools()
RACINE = "/Game/Arc/Photos"


def importer(fichier, n):
    t = unreal.AssetImportTask()
    t.filename = fichier
    t.destination_path = RACINE
    t.destination_name = "T_Photo_%d" % n
    t.automated = True
    t.replace_existing = True
    t.save = False
    OUTILS.import_asset_tasks([t])
    tex = EAL.load_asset(RACINE + "/T_Photo_%d" % n)
    EAL.save_loaded_asset(tex)

    chemin = RACINE + "/M_Photo_%d" % n
    if EAL.does_asset_exist(chemin):
        mat = EAL.load_asset(chemin)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = OUTILS.create_asset("M_Photo_%d" % n, RACINE, unreal.Material, unreal.MaterialFactoryNew())
    s = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -700, 0)
    s.set_editor_property("texture", tex)
    P = unreal.MaterialProperty

    def fois(k, y):
        m = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -350, y)
        m.set_editor_property("const_b", k)
        MEL.connect_material_expressions(s, "RGB", m, "A")
        return m
    MEL.connect_material_property(fois(.75, 0), "", P.MP_BASE_COLOR)
    MEL.connect_material_property(fois(.45, 300), "", P.MP_EMISSIVE_COLOR)  # lisible meme loin des braseros
    r = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant, -350, 600)
    r.set_editor_property("r", .85)
    MEL.connect_material_property(r, "", P.MP_ROUGHNESS)
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    unreal.log("ARC photo %d importee" % n)


try:
    parodies = os.path.join(os.path.dirname(os.path.abspath(__file__)), "parodies")
    for n in range(4, 13):
        dossier = os.environ.get("ARC_PHOTOS", "") if n < 7 else parodies
        if not dossier:
            continue
        f = os.path.join(dossier, "photo_%d.png" % n)
        if os.path.exists(f):
            importer(f, n)
except Exception as ex:
    unreal.log_error("ARC photos echoue : %s" % ex)
    raise
