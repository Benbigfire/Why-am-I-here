# Crée le brouillard des tempêtes de sable : une matière dessinée sur l'image, que UArcTempete règle pendant la partie.
# Usage : UnrealEditor-Cmd.exe Arcanes.uproject -run=pythonscript -script="<chemin>/Art/importer_tempete.py" -nullrhi
# Résultat : /Game/Arc/Effets/M_Tempete et T_Sable. Le calcul vient de Art/source/tempete.hlsl, partagé avec Outils/ApercuTempete ; l'image de Art/source/tempete.py.
import os
import re

import unreal

ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Art")
RACINE = "/Game/Arc/Effets"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
OUTILS = unreal.AssetToolsHelpers.get_asset_tools()


def image():
    t = unreal.AssetImportTask()
    t.filename = os.path.join(ART, "tempete", "T_Sable.png")
    t.destination_path = RACINE
    t.destination_name = "T_Sable"
    t.automated = True
    t.replace_existing = True
    t.save = True
    OUTILS.import_asset_tasks([t])
    tex = EAL.load_asset(RACINE + "/T_Sable")
    if not tex:
        raise RuntimeError("T_Sable refusee")
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    tex.set_editor_property("srgb", False)
    EAL.save_loaded_asset(tex)
    return tex


def matiere(tex):
    with open(os.path.join(ART, "source", "tempete.hlsl"), encoding="utf-8") as f:
        code = re.sub(r"//.*", "", f.read())  # les commentaires accentués ne servent pas au compilateur de shaders
    code = "\n".join(l.strip() for l in code.splitlines() if l.strip())
    chemin = RACINE + "/M_Tempete"
    if EAL.does_asset_exist(chemin):
        mat = EAL.load_asset(chemin)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = OUTILS.create_asset("M_Tempete", RACINE, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    # Même moment que le trait de la BD (M_Encre, priorité 0) mais juste après lui : le sable couvre aussi le trait.
    # Les sorts et les annonces de danger, transparents, sont posés ensuite et restent nets.
    lieu = next((getattr(unreal.BlendableLocation, n) for n in ("BL_SCENE_COLOR_BEFORE_DOF", "BL_BEFORE_TRANSLUCENCY") if hasattr(unreal.BlendableLocation, n)), None)
    if lieu is None:
        raise RuntimeError("emplacement du dessin introuvable : %s" % [n for n in dir(unreal.BlendableLocation) if n.startswith("BL_")])
    mat.set_editor_property("blendable_location", lieu)
    mat.set_editor_property("blendable_priority", 10)

    def noeud(classe, x, y, **props):
        n = MEL.create_material_expression(mat, classe, x, y)
        for k, v in props.items():
            n.set_editor_property(k, v)
        return n

    def lier(a, sortie, b, entree):
        if not MEL.connect_material_expressions(a, sortie, b, entree):
            raise RuntimeError("M_Tempete : liaison %s.%s -> %s.%s" % (a.get_name(), sortie, b.get_name(), entree))

    def rvb(a, sortie, x, y):
        m = noeud(unreal.MaterialExpressionComponentMask, x, y, r=True, g=True, b=True, a=False)
        lier(a, sortie, m, "")
        return m

    def court(classe, y):
        c = noeud(unreal.MaterialExpressionTruncateLWC, -1000, y)
        lier(noeud(classe, -1250, y), "", c, "")
        return c

    entrees = {
        "C": rvb(noeud(unreal.MaterialExpressionSceneTexture, -1250, -500, scene_texture_id=unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0), "Color", -1000, -500),
        "P": court(unreal.MaterialExpressionWorldPosition, -350),
        "Oeil": court(unreal.MaterialExpressionCameraPositionWS, -250),
        "Nuages": noeud(unreal.MaterialExpressionTextureObject, -1000, -150, texture=tex, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS),
    }
    for i, (nom, v) in enumerate((("Vent", (0.5, -0.866, 0)), ("Glisse", (0, 0, 0)), ("Sable", (0.8, 0.4, 0.18)), ("Piece", (0, 0, 0)), ("Demi", (0, 0, 0)))):
        entrees[nom] = rvb(noeud(unreal.MaterialExpressionVectorParameter, -1250, 150 * i, parameter_name=nom, default_value=unreal.LinearColor(*v, 0)), "", -1000, 150 * i)
    for i, (nom, v) in enumerate((("Force", 0.0), ("Debut", 3000.0), ("Fin", 6000.0), ("Plein", 0.0), ("Ras", 0.0), ("Sol", 0.0))):
        entrees[nom] = noeud(unreal.MaterialExpressionScalarParameter, -1000, 800 + 90 * i, parameter_name=nom, default_value=v)
    n = noeud(unreal.MaterialExpressionCustom, -500, 0, code=code, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    liste = []
    for e in entrees:
        i = unreal.CustomInput()
        i.set_editor_property("input_name", e)
        liste.append(i)
    n.set_editor_property("inputs", liste)
    for e, a in entrees.items():
        lier(a, "", n, e)
    if not MEL.connect_material_property(n, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("M_Tempete : sortie")
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)


try:
    matiere(image())
    unreal.log("ARC TEMPETE M_Tempete pret")
except Exception as ex:
    unreal.log_error("ARC TEMPETE import echoue : %s" % ex)
    raise
