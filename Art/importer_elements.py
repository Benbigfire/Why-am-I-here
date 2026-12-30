# Crée le matériau du sol des éléments (eau, glace, braise) : un autocollant que AArcElements pose là où c'est mouillé ou brûlant.
# Usage : UnrealEditor-Cmd.exe Arcanes.uproject -run=pythonscript -script="<chemin>/Art/importer_elements.py" -nullrhi
# Résultat : /Game/Arc/Effets/M_Elements et M_Ombre (ombre du nuage d'orage). À lancer après importer_effets.py (il prend T_ArgileFx_C comme image par défaut).
# Le calcul vient de Art/source/elements.hlsl, partagé avec l'aperçu sans Unreal (Outils/ApercuElements).
import os
import re

import unreal

ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Art")
RACINE = "/Game/Arc/Effets"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
T1, T3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3


def structure(classe, **props):
    # CustomInput et CustomOutput refusent les arguments nommés à la création
    s = classe()
    for k, v in props.items():
        s.set_editor_property(k, v)
    return s


def principal():
    with open(os.path.join(ART, "source", "elements.hlsl"), encoding="utf-8") as f:
        uv, couleur = re.split(r"^//---.*$", f.read(), flags=re.M)[1:]
    # les commentaires accentués ne servent pas au compilateur de shaders
    uv, couleur = (re.sub(r"//.*", "", t).strip() for t in (uv, couleur))
    chemin = RACINE + "/M_Elements"
    if EAL.does_asset_exist(chemin):
        mat = EAL.load_asset(chemin)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_Elements", RACINE, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("tangent_space_normal", False)

    def noeud(classe, x, y, **props):
        n = MEL.create_material_expression(mat, classe, x, y)
        for k, v in props.items():
            n.set_editor_property(k, v)
        return n

    def lier(a, b, entree, sortie=""):
        if not MEL.connect_material_expressions(a, sortie, b, entree):
            raise RuntimeError("liaison %s -> %s.%s" % (a.get_name(), b.get_name(), entree))

    def calcul(code, y, genre, entrees, sorties=()):
        n = noeud(unreal.MaterialExpressionCustom, -500, y, code=code, output_type=genre)
        n.set_editor_property("inputs", [structure(unreal.CustomInput, input_name=e) for e in entrees])
        if sorties:
            n.set_editor_property("additional_outputs", [structure(unreal.CustomOutput, output_name=s, output_type=t) for s, t in sorties])
        for e, (a, sortie) in entrees.items():
            lier(a, n, e, sortie)
        return n

    pos = noeud(unreal.MaterialExpressionWorldPosition, -1600, 0)
    demi = noeud(unreal.MaterialExpressionScalarParameter, -1600, 150, parameter_name="Demi", default_value=3400.0)
    milieu = noeud(unreal.MaterialExpressionScalarParameter, -1600, 220, parameter_name="Milieu", default_value=0.0)  # la grille suit le groupe le long du train
    milieux = noeud(unreal.MaterialExpressionScalarParameter, -1600, 290, parameter_name="MilieuX", default_value=0.0)  # et dans l'autre sens, sur la grande carte de l'Ouest
    temps = noeud(unreal.MaterialExpressionTime, -1600, 370)
    ici = calcul("P.y -= Milieu; P.x -= MilieuX;\n" + uv, -100, unreal.CustomMaterialOutputType.CMOT_FLOAT2, {"P": (pos, ""), "Demi": (demi, ""), "Milieu": (milieu, ""), "MilieuX": (milieux, "")})
    droit = calcul("return (P.yx - float2(Milieu, MilieuX) + Demi) / (2.0 * Demi);", 100, unreal.CustomMaterialOutputType.CMOT_FLOAT2, {"P": (pos, ""), "Demi": (demi, ""), "Milieu": (milieu, ""), "MilieuX": (milieux, "")})
    vide = EAL.load_asset(RACINE + "/T_ArgileFx_C")
    if not vide:
        raise RuntimeError("T_ArgileFx_C manque : lancer d'abord importer_effets.py")
    images = []
    for nom, ou, y in (("Sol", ici, -100), ("Hauteurs", droit, 150)):
        t = noeud(unreal.MaterialExpressionTextureSampleParameter2D, -250, y, parameter_name=nom, texture=vide, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        lier(ou, t, "UVs" if "UVs" in [str(e) for e in MEL.get_material_expression_input_names(t)] else "Coordinates")
        images.append(t)
    sol, hauteurs = images
    # hauteur du sol sur deux canaux, en centimètres ; douze poses par seconde, comme le reste de la pâte
    n = calcul("float Sol = floor(HautSol.r * 255.0 + 0.5) + 256.0 * floor(HautSol.g * 255.0 + 0.5);\nfloat T = floor(Temps * 12.0) / 12.0;\nfloat4 S = float4(Image, Agite);\n" + couleur,
               0, T3, {"P": (pos, ""), "Image": (sol, "RGB"), "Agite": (sol, "A"), "HautSol": (hauteurs, "RGB"), "Temps": (temps, "")},
               (("Opacite", T1), ("Relief", T3), ("Rugosite", T1), ("Lueur", T3)))
    P = unreal.MaterialProperty
    for sortie, prop in (("return", P.MP_BASE_COLOR), ("Opacite", P.MP_OPACITY), ("Relief", P.MP_NORMAL), ("Rugosite", P.MP_ROUGHNESS), ("Lueur", P.MP_EMISSIVE_COLOR)):
        if not (MEL.connect_material_property(n, sortie, prop) or (sortie == "return" and MEL.connect_material_property(n, "", prop))):
            raise RuntimeError("propriete %s" % prop)
    EAL.save_loaded_asset(mat)

    # les flammes, la vapeur et le courant sont des pièces répétées
    fx = EAL.load_asset(RACINE + "/M_ArgileFx")
    if fx:
        fx.set_editor_property("used_with_instanced_static_meshes", True)
        EAL.save_loaded_asset(fx)
    unreal.log("ARCELEM M_Elements pret")


def ombre():
    # Ombre douce sous le nuage d'orage (AArcZone::AddShade) : plein au milieu, au bord fondu et un peu bosselé.
    # Bleu nuit avec une faible lueur : elle se détache aussi d'un sol déjà sombre.
    chemin = RACINE + "/M_Ombre"
    if EAL.does_asset_exist(chemin):
        mat = EAL.load_asset(chemin)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_Ombre", RACINE, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    uv = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -700, 100)
    n = MEL.create_material_expression(mat, unreal.MaterialExpressionCustom, -450, 100)
    n.set_editor_property("code", "float2 P = UV * 2 - 1; float A = atan2(P.y, P.x); float D = length(P) / (0.94 + 0.04 * sin(6 * A)); return 0.85 * (1 - smoothstep(0.78, 1.0, D));")
    n.set_editor_property("output_type", T1)
    n.set_editor_property("inputs", [structure(unreal.CustomInput, input_name="UV")])
    noir = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -450, -100)
    noir.set_editor_property("constant", unreal.LinearColor(0.004, 0.006, 0.02, 1.0))
    lueur = MEL.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -450, -300)
    lueur.set_editor_property("constant", unreal.LinearColor(0.003, 0.012, 0.045, 1.0))
    if not (MEL.connect_material_expressions(uv, "", n, "UV") and MEL.connect_material_property(n, "", unreal.MaterialProperty.MP_OPACITY)
            and MEL.connect_material_property(noir, "", unreal.MaterialProperty.MP_BASE_COLOR)
            and MEL.connect_material_property(lueur, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)):
        raise RuntimeError("liaison M_Ombre")
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    unreal.log("ARCELEM M_Ombre pret")


try:
    principal()
    ombre()
except Exception as ex:
    unreal.log_error("ARCELEM import echoue : %s" % ex)
    raise
