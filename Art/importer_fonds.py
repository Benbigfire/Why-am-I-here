# La vallée derrière le train : cinq images qui se répètent, une matière plate, sans éclairage, qui les fait défiler, et le ciel avec son gros soleil.
# Usage : UnrealEditor-Cmd.exe Arcanes.uproject -run=pythonscript -script="<chemin>/Art/importer_fonds.py" -nullrhi
# Résultat : /Game/Arc/Fonds/M_Fond, M_Ciel, M_Plaine et T_Fond_*. Les couleurs du ciel : Art/source/ciel.py. Les images viennent de Art/source/fond.py ; ArcTrain::Fonds (ArcTrainCore.h) dit où elles sont et à quelle vitesse elles passent.
import os
import sys

import unreal

ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Art")
sys.path.insert(0, os.path.join(ART, "source"))
sys.path.insert(0, ART)
os.environ["ARC_SANS_LANCER"] = "1"
for n in ("ciel", "importer_unreal"):  # l'éditeur garde les anciens en mémoire
    sys.modules.pop(n, None)
import ciel  # noqa: E402
import importer_unreal as base  # noqa: E402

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
    mat.set_editor_property("two_sided", True)

    def noeud(classe, x, y, **props):
        n = MEL.create_material_expression(mat, classe, x, y)
        for k, v in props.items():
            n.set_editor_property(k, v)
        return n

    def lier(a, sortie, b, entree):
        if not MEL.connect_material_expressions(a, sortie, b, entree):
            raise RuntimeError("M_Fond : liaison %s.%s -> %s.%s" % (a.get_name(), sortie, b.get_name(), entree))

    def calcul(code, genre, noms, x, y):
        n = noeud(unreal.MaterialExpressionCustom, x, y, code=code, output_type=genre)
        liste = []
        for e in noms:
            i = unreal.CustomInput()
            i.set_editor_property("input_name", e)
            liste.append(i)
        n.set_editor_property("inputs", liste)
        for e in noms:
            a, sortie = entrees[e]
            lier(a, sortie, n, e)
        return n

    T = unreal.CustomMaterialOutputType
    P = unreal.MaterialProperty
    # P : la place du point avant la courbe ; R : après, là où on le voit ; C : l'œil
    entrees = {}
    for i, (nom, classe) in enumerate((("P", unreal.MaterialExpressionWorldPosition), ("R", unreal.MaterialExpressionWorldPosition), ("C", unreal.MaterialExpressionCameraPositionWS))):
        n = noeud(classe, -1500, 200 * i)
        if nom == "P":
            n.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
        entrees[nom] = noeud(unreal.MaterialExpressionTruncateLWC, -1250, 200 * i), ""
        lier(n, "", entrees[nom][0], "")
    # Rond : 0, un panneau le long de la voie ; sinon l'image fait le tour de l'horizon, répétée Rond fois
    for i, (nom, v) in enumerate((("Glisse", 0.0), ("Long", 23000.0), ("Haut", 500.0), ("Bas", -4200.0), ("Rond", 0.0), ("Foyer", 0.0), ("Virage", 0.0), ("Plat", 2987.0), ("Bord", -1.0e9),
                                  ("VoileAvant", 1.0e9), ("VoileArriere", 1.0e9), ("PiedHaut", -1000.0), ("PiedBas", -1001.0), ("Eclat", 1.0))):
        entrees[nom] = noeud(unreal.MaterialExpressionScalarParameter, -1250, 650 + 90 * i, parameter_name=nom, default_value=v), ""
    # où lire l'image : d'après la place dans le monde. Glisse avance avec le train ; le calcul ne revient jamais à zéro au milieu de l'image, donc aucun trait au raccord
    uv = calcul("float U = Rond > 0.5 ? atan2(P.y - Foyer, P.x) / 6.2831853 * Rond : P.y / Long;\nreturn float2(U + Glisse, (Haut - P.z) / (Haut - Bas));", T.CMOT_FLOAT2, ("P", "Foyer", "Rond", "Long", "Glisse", "Haut", "Bas"), -800, 0)
    lue = noeud(unreal.MaterialExpressionTextureSampleParameter2D, -500, 0, parameter_name="Image", texture=tex, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    lier(uv, "", lue, "UVs")
    # au loin, la vallée se perd dans la même brume que la terre du train (ciel.voile) ; le pied des montagnes aussi, de PiedHaut à PiedBas (degrés)
    entrees["X"], entrees["A"], entrees["Q"] = (lue, "RGB"), (lue, "A"), entrees["P"]
    code = ciel.voile().replace("P - C", "R - C").replace("return float4(K, ", "return lerp(X * Eclat, K, max(1.0 - smoothstep(PiedBas, PiedHaut, E), ").rstrip(";") + ");"
    fondu = calcul(code, T.CMOT_FLOAT3, ("X", "Eclat", "R", "Q", "C", "Foyer", "VoileAvant", "VoileArriere", "PiedHaut", "PiedBas"), -200, 0)
    # la voie tourne vers la vallée : la terre rejoint le panneau, qui s'arrête dedans (Bord : ArcTrain::FondEdge) au lieu de ressortir de l'autre côté du train
    coupe = calcul("float V = Virage > 0.0 ? (P.y - Foyer) / (1.0 - Virage * Bord / 16000.0) : 0.0;\nfloat U = max(0.0, abs(V) - Plat);\nfloat Tour = U < 12000.0 ? 0.5 * U * U : 12000.0 * (U - 6000.0);\nreturn Rond > 0.5 || P.x > Bord + Virage * Tour / 5200.0 ? A : 0.0;",
                   T.CMOT_FLOAT1, ("A", "P", "Foyer", "Virage", "Plat", "Bord", "Rond"), -200, 350)
    # elle tourne de l'autre côté : le panneau la suit
    suit = calcul(base.VIRAGE.replace("Virage", "Vers").replace("\nfloat V =", "\nfloat Vers = min(Virage, 0.0);\nfloat V =", 1), T.CMOT_FLOAT3, ("P", "Virage", "Foyer", "Plat"), -200, 700)
    for n, vers in ((fondu, P.MP_EMISSIVE_COLOR), (coupe, P.MP_OPACITY_MASK), (suit, P.MP_WORLD_POSITION_OFFSET)):
        if not MEL.connect_material_property(n, "", vers):
            raise RuntimeError("M_Fond : sortie")
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)


def matiere_plaine():
    """Le sable plat entre les falaises et les montagnes (ArcTrain::Plain*) : deux teintes qui se mêlent en longues dunes, perdues au loin dans la brume."""
    chemin = RACINE + "/M_Plaine"
    if EAL.does_asset_exist(chemin):
        mat = EAL.load_asset(chemin)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = OUTILS.create_asset("M_Plaine", RACINE, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)
    c = MEL.create_material_expression(mat, unreal.MaterialExpressionCustom, -300, 0)
    c.set_editor_property("code", ciel.plaine())
    c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    noms = (("P", unreal.MaterialExpressionWorldPosition), ("C", unreal.MaterialExpressionCameraPositionWS), ("Foyer", 0.0), ("Glisse", 0.0), ("Pres", 9000.0), ("Loin", 48000.0))
    liste = []
    for e, _ in noms:
        i = unreal.CustomInput()
        i.set_editor_property("input_name", e)
        liste.append(i)
    c.set_editor_property("inputs", liste)
    for k, (e, v) in enumerate(noms):
        if isinstance(v, float):
            n = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -700, 150 * k)
            n.set_editor_property("parameter_name", e)
            n.set_editor_property("default_value", v)
        else:
            n = MEL.create_material_expression(mat, unreal.MaterialExpressionTruncateLWC, -700, 150 * k)
            if not MEL.connect_material_expressions(MEL.create_material_expression(mat, v, -950, 150 * k), "", n, ""):
                raise RuntimeError("M_Plaine : liaison " + e)
        if not MEL.connect_material_expressions(n, "", c, e):
            raise RuntimeError("M_Plaine : liaison " + e)
    if not MEL.connect_material_property(c, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("M_Plaine : sortie")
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
    matiere_plaine()
    matieres_desert()
    unreal.log("ARC FONDS M_Fond, M_Ciel et M_Plaine prets")
except Exception as ex:
    unreal.log_error("ARC FONDS import echoue : %s" % ex)
    raise
