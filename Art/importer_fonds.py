# La vallée derrière le train : quatre images qui se répètent, et une matière plate, sans éclairage, qui les fait défiler.
# Usage : UnrealEditor-Cmd.exe Arcanes.uproject -run=pythonscript -script="<chemin>/Art/importer_fonds.py" -nullrhi
# Résultat : /Game/Arc/Fonds/M_Fond et T_Fond_*. Les images viennent de Art/source/fond.py ; ArcTrain::Fonds (ArcTrainCore.h) dit où elles sont et à quelle vitesse elles passent.
import os

import unreal

ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Art")
RACINE = "/Game/Arc/Fonds"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
OUTILS = unreal.AssetToolsHelpers.get_asset_tools()
NOMS = ("loin", "mesas", "vallee", "pres")


def image(nom):
    t = unreal.AssetImportTask()
    t.filename = os.path.join(ART, "fond", "T_Fond_%s.png" % nom)
    t.destination_path = RACINE
    t.destination_name = "T_Fond_%s" % nom
    t.automated = True
    t.replace_existing = True
    t.save = True
    OUTILS.import_asset_tasks([t])
    tex = EAL.load_asset(RACINE + "/T_Fond_%s" % nom)
    if not tex:
        raise RuntimeError("T_Fond_%s refusee" % nom)
    tex.set_editor_property("virtual_texture_streaming", False)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
    tex.set_editor_property("srgb", True)
    tex.set_editor_property("address_x", unreal.TextureAddress.TA_WRAP)  # elle se répète dans le sens de la marche
    tex.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
    EAL.save_loaded_asset(tex)
    return tex


def matiere(tex):
    chemin = RACINE + "/M_Fond"
    if EAL.does_asset_exist(chemin):
        mat = EAL.load_asset(chemin)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = OUTILS.create_asset("M_Fond", RACINE, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property("opacity_mask_clip_value", 0.4)
    mat.set_editor_property("two_sided", False)

    def noeud(classe, x, y, **props):
        n = MEL.create_material_expression(mat, classe, x, y)
        for k, v in props.items():
            n.set_editor_property(k, v)
        return n

    def lier(a, sortie, b, entree):
        if not MEL.connect_material_expressions(a, sortie, b, entree):
            raise RuntimeError("M_Fond : liaison %s.%s -> %s.%s" % (a.get_name(), sortie, b.get_name(), entree))

    # où lire l'image : d'après la place dans le monde. Glisse avance avec le train ; le calcul ne revient jamais à zéro au milieu de l'image, donc aucun trait au raccord
    place = noeud(unreal.MaterialExpressionTruncateLWC, -1000, 0)
    lier(noeud(unreal.MaterialExpressionWorldPosition, -1250, 0), "", place, "")
    entrees = {"P": place}
    for i, (nom, v) in enumerate((("Glisse", 0.0), ("Long", 23000.0), ("Haut", 500.0), ("Bas", -4200.0))):
        entrees[nom] = noeud(unreal.MaterialExpressionScalarParameter, -1000, 150 + 90 * i, parameter_name=nom, default_value=v)
    uv = noeud(unreal.MaterialExpressionCustom, -700, 0, code="return float2(P.y / Long + Glisse, (Haut - P.z) / (Haut - Bas));", output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    liste = []
    for e in entrees:
        i = unreal.CustomInput()
        i.set_editor_property("input_name", e)
        liste.append(i)
    uv.set_editor_property("inputs", liste)
    for e, a in entrees.items():
        lier(a, "", uv, e)
    lue = noeud(unreal.MaterialExpressionTextureSampleParameter2D, -450, 0, parameter_name="Image", texture=tex, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    lier(uv, "", lue, "UVs")
    eclat = noeud(unreal.MaterialExpressionScalarParameter, -450, 300, parameter_name="Eclat", default_value=1.0)
    fois = noeud(unreal.MaterialExpressionMultiply, -150, 0)
    lier(lue, "RGB", fois, "A")
    lier(eclat, "", fois, "B")
    for n, sortie, vers in ((fois, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR), (lue, "A", unreal.MaterialProperty.MP_OPACITY_MASK)):
        if not MEL.connect_material_property(n, sortie, vers):
            raise RuntimeError("M_Fond : sortie")
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)


try:
    images = [image(n) for n in NOMS]
    matiere(images[0])
    unreal.log("ARC FONDS M_Fond pret")
except Exception as ex:
    unreal.log_error("ARC FONDS import echoue : %s" % ex)
    raise
