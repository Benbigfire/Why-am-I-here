# La vallée derrière le train : cinq images qui se répètent, une matière plate, sans éclairage, qui les fait défiler, et le ciel avec son gros soleil.
# Usage : UnrealEditor-Cmd.exe Arcanes.uproject -run=pythonscript -script="<chemin>/Art/importer_fonds.py" -nullrhi
# Résultat : /Game/Arc/Fonds/M_Fond, M_Ciel et T_Fond_*. Les couleurs du ciel : Art/source/ciel.py. Les images viennent de Art/source/fond.py ; ArcTrain::Fonds (ArcTrainCore.h) dit où elles sont et à quelle vitesse elles passent.
import os
import sys

import unreal

ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Art")
sys.path.insert(0, os.path.join(ART, "source"))
import ciel  # noqa: E402

RACINE = "/Game/Arc/Fonds"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
OUTILS = unreal.AssetToolsHelpers.get_asset_tools()
NOMS = ("nuages", "loin", "mesas", "vallee", "pres")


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
    # au loin, la vallée se perd dans la même brume que la terre du train (ciel.voile)
    oeil = noeud(unreal.MaterialExpressionTruncateLWC, -1000, 700)
    lier(noeud(unreal.MaterialExpressionCameraPositionWS, -1250, 700), "", oeil, "")
    e2 = {"X": fois, "P": place, "Q": place, "C": oeil}
    for i, (nom, v) in enumerate((("Foyer", 0.0), ("VoileAvant", 1.0e9), ("VoileArriere", 1.0e9))):
        e2[nom] = noeud(unreal.MaterialExpressionScalarParameter, -1000, 850 + 90 * i, parameter_name=nom, default_value=v)
    fondu = noeud(unreal.MaterialExpressionCustom, 100, 100, code=ciel.voile().replace("return float4(K, ", "return lerp(X, K, "), output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    liste = []
    for e in e2:
        i = unreal.CustomInput()
        i.set_editor_property("input_name", e)
        liste.append(i)
    fondu.set_editor_property("inputs", liste)
    for e, a in e2.items():
        lier(a, "", fondu, e)
    for n, sortie, vers in ((fondu, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR), (lue, "A", unreal.MaterialProperty.MP_OPACITY_MASK)):
        if not MEL.connect_material_property(n, sortie, vers):
            raise RuntimeError("M_Fond : sortie")
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)


def matiere_ciel():
    """Le ciel se calcule d'après la direction du regard : il est à l'infini, donc le soleil ne bouge pas quand on marche sur le train."""
    chemin = RACINE + "/M_Ciel"
    if EAL.does_asset_exist(chemin):
        mat = EAL.load_asset(chemin)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = OUTILS.create_asset("M_Ciel", RACINE, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)
    c = MEL.create_material_expression(mat, unreal.MaterialExpressionCustom, -400, 0)
    c.set_editor_property("code", ciel.hlsl())
    c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    liste = []
    for e in ("P", "C", "Soleil"):
        i = unreal.CustomInput()
        i.set_editor_property("input_name", e)
        liste.append(i)
    c.set_editor_property("inputs", liste)
    for k, (e, classe) in enumerate((("P", unreal.MaterialExpressionWorldPosition), ("C", unreal.MaterialExpressionCameraPositionWS))):
        n = MEL.create_material_expression(mat, classe, -1000, 150 * k)
        t = MEL.create_material_expression(mat, unreal.MaterialExpressionTruncateLWC, -750, 150 * k)
        if not (MEL.connect_material_expressions(n, "", t, "") and MEL.connect_material_expressions(t, "", c, e)):
            raise RuntimeError("M_Ciel : liaison " + e)
    s = MEL.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -750, 300)
    s.set_editor_property("parameter_name", "Soleil")
    s.set_editor_property("default_value", unreal.LinearColor(13.0, -1.7, 2.1, 0.0))
    if not MEL.connect_material_expressions(s, "", c, "Soleil"):
        raise RuntimeError("M_Ciel : liaison Soleil")
    if not MEL.connect_material_property(c, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("M_Ciel : sortie")
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)


def matieres_desert():
    """Refait la matière qui courbe la terre du train, avec sa brume : M_Desert, et M_DesertBD si le style BD est installé. Les autres matières ne sont pas touchées."""
    os.environ["ARC_SANS_LANCER"] = "1"
    sys.path.insert(0, ART)
    sys.modules.pop("importer_unreal", None)
    import importer_unreal as base
    for racine, nom, tex, bd in (("/Game/Arc/Modeles", "M_Desert", "/Game/Arc/Modeles/T_Argile_N", None), ("/Game/Arc/BD", "M_DesertBD", None, "/Game/Arc/BD/T_Empreinte")):
        if not EAL.does_asset_exist(racine + "/" + nom):
            unreal.log_warning("ARC FONDS %s absente, laissee de cote" % nom)
            continue
        base.creer_materiau_desert(EAL.load_asset(tex) if tex else None, nom, EAL.load_asset(bd) if bd else None, racine)
        unreal.log("ARC FONDS %s refaite" % nom)


try:
    images = [image(n) for n in NOMS]
    matiere(images[0])
    matiere_ciel()
    matieres_desert()
    unreal.log("ARC FONDS M_Fond et M_Ciel prets")
except Exception as ex:
    unreal.log_error("ARC FONDS import echoue : %s" % ex)
    raise
