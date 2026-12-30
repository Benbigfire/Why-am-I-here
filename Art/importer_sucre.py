# Crée la matière du héros qui a mangé un bonbon magique : /Game/Arc/BD/M_Sucre. Ne touche à aucune autre matière.
# Usage : UnrealEditor.exe Arcanes.uproject -ExecutePythonScript="<chemin>/Art/importer_sucre.py" -RenderOffscreen -unattended
# Le calcul de la couleur est dans Art/source/sucre.hlsl. Tant que la matière manque, le jeu fait glisser une seule couleur sur tout le corps.
import os

import unreal

ART = os.environ.get("ARC_ART") or os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Art")
RACINE, NOM = "/Game/Arc/BD", "M_Sucre"
EAL, MEL = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary


def creer():
    chemin = RACINE + "/" + NOM
    if EAL.does_asset_exist(chemin):
        mat = EAL.load_asset(chemin)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NOM, RACINE, unreal.Material, unreal.MaterialFactoryNew())

    def noeud(classe, x, y, **props):
        n = MEL.create_material_expression(mat, classe, x, y)
        for k, v in props.items():
            n.set_editor_property(k, v)
        return n

    def lier(a, sortie, b, entree):
        if not MEL.connect_material_expressions(a, sortie, b, entree):
            raise RuntimeError("liaison %s -> %s.%s" % (a.get_name(), b.get_name(), entree))

    def calcul(code, genre, entrees, x, y):
        liste = []
        for e in entrees:
            i = unreal.CustomInput()
            i.set_editor_property("input_name", e)
            liste.append(i)
        n = noeud(unreal.MaterialExpressionCustom, x, y, code=code, output_type=genre, inputs=liste)
        for e, (a, sortie) in entrees.items():
            lier(a, sortie, n, e)
        return n

    # la place du point par rapport au héros : la soustraction se fait avant de perdre en précision loin du centre de la carte
    monde = noeud(unreal.MaterialExpressionWorldPosition, -1500, -200)
    acteur = noeud(unreal.MaterialExpressionActorPositionWS, -1500, -50)
    ecart = noeud(unreal.MaterialExpressionSubtract, -1250, -150)
    lier(monde, "", ecart, "A")
    lier(acteur, "", ecart, "B")
    court = noeud(unreal.MaterialExpressionTruncateLWC, -1080, -150)
    lier(ecart, "", court, "")
    sommets = noeud(unreal.MaterialExpressionVertexColor, -1100, 50)
    temps = noeud(unreal.MaterialExpressionTime, -1100, 200)
    force = noeud(unreal.MaterialExpressionScalarParameter, -1100, 300, parameter_name="Force", default_value=1.0)
    perso = noeud(unreal.MaterialExpressionScalarParameter, -1100, 420, parameter_name="Perso", default_value=1.0)
    bord = noeud(unreal.MaterialExpressionFresnel, -1100, 540, exponent=3.0, base_reflect_fraction=0.0)

    with open(os.path.join(ART, "source", "sucre.hlsl"), encoding="utf-8") as f:
        code = f.read()
    F3, F1 = unreal.CustomMaterialOutputType.CMOT_FLOAT3, unreal.CustomMaterialOutputType.CMOT_FLOAT1
    couleur = calcul(code, F3, {"P": (court, ""), "V": (sommets, ""), "T": (temps, ""), "F": (force, "")}, -700, 0)
    # il brille un peu de lui-même, et son bord s'éclaire
    lueur = calcul("return C * (0.45 * F) + float3(1.0, 0.93, 0.75) * (0.55 * F * B);", F3, {"C": (couleur, ""), "F": (force, ""), "B": (bord, "")}, -350, 250)
    reflet = calcul("return 0.5 + 0.15 * P;", F1, {"P": (perso, "")}, -350, 420)  # reconnu par encre.hlsl comme un personnage
    rug = noeud(unreal.MaterialExpressionConstant, -350, 520, r=0.5)
    P = unreal.MaterialProperty
    for a, prop in ((couleur, P.MP_BASE_COLOR), (lueur, P.MP_EMISSIVE_COLOR), (reflet, P.MP_SPECULAR), (rug, P.MP_ROUGHNESS)):
        if not MEL.connect_material_property(a, "", prop):
            raise RuntimeError("propriété %s" % prop)
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    unreal.log("ARC SUCRE termine")


try:
    creer()
except Exception as ex:
    unreal.log_error("ARC SUCRE echoue : %s" % ex)
    raise
