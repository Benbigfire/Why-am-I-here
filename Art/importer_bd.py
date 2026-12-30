# Installe le style « BD avec empreintes » : la matière du trait et des hachures, et les modèles de Art/bd/.
# Usage : UnrealEditor.exe Arcanes.uproject -ExecutePythonScript="<chemin>/Art/importer_bd.py" -RenderOffscreen -unattended
# Résultat : /Game/Arc/BD/M_Encre, S_Style, T_Empreinte et /Game/Arc/BD/<modèle>/SM_<objet>. M_Argile et M_Desert sont recréés ; les anciens modèles ne sont pas touchés.
# ARC_SEUL="guerrier,mur" pour quelques modèles ; ARC_SEUL="aucun" pour les matières seulement. Lancer ensuite alleger.py avec les mêmes noms.
# Les fichiers de Art/bd/ viennent de Art/source/styliser.py. Dans le jeu : arc.BD 1 = ce style, arc.BD 0 = l'ancien rendu.
import glob
import os
import re
import sys

import unreal

ART = os.environ.get("ARC_ART") or os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Art")
os.environ["ARC_SANS_LANCER"] = "1"
sys.path.insert(0, ART)
sys.modules.pop("importer_unreal", None)
import importer_unreal as base  # noqa: E402

os.environ.pop("ARC_SANS_LANCER")
RACINE = "/Game/Arc/BD"
EAL, MEL, OUTILS = base.EAL, base.MEL, base.OUTILS

# (nom, valeur) : ajustables en jeu avec « arc.BDRegle Nom Valeur »
REGLAGES = (("Expo", 0.0), ("Pas", 1.75), ("Contraste", 0.72), ("Clarte", 0.15), ("Franc", 0.85), ("Ombre", -2.2), ("Froid", 0.6), ("Hachure", 26.0), ("Lueur", 3.0), ("Loin", 9000.0), ("Encre", 1.0))


def creer_encre():
    with open(os.path.join(ART, "source", "encre.hlsl"), encoding="utf-8") as f:
        code = re.sub(r"//.*", "", f.read()).strip()  # les commentaires accentués ne servent pas au compilateur de shaders
    chemin = RACINE + "/M_Encre"
    if EAL.does_asset_exist(chemin):
        mat = EAL.load_asset(chemin)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = OUTILS.create_asset("M_Encre", RACINE, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    # Avant la profondeur de champ : les sorts, transparents, sont posés par-dessus et ne reçoivent ni trait ni hachures ; l'anticrénelage lisse le trait.
    lieu = next((getattr(unreal.BlendableLocation, n) for n in ("BL_SCENE_COLOR_BEFORE_DOF", "BL_BEFORE_TRANSLUCENCY") if hasattr(unreal.BlendableLocation, n)), None)
    if lieu is None:
        raise RuntimeError("emplacement du dessin introuvable : %s" % [n for n in dir(unreal.BlendableLocation) if n.startswith("BL_")])
    mat.set_editor_property("blendable_location", lieu)

    def noeud(classe, x, y, **props):
        n = MEL.create_material_expression(mat, classe, x, y)
        for k, v in props.items():
            n.set_editor_property(k, v)
        return n

    def lier(a, sortie, b, entree):
        if not MEL.connect_material_expressions(a, sortie, b, entree):
            raise RuntimeError("M_Encre : liaison %s.%s -> %s.%s" % (a.get_name(), sortie, b.get_name(), entree))

    def custom(texte, genre, entrees, x, y):
        n = noeud(unreal.MaterialExpressionCustom, x, y, code=texte, output_type=genre)
        liste = []
        for e in entrees:
            i = unreal.CustomInput()
            i.set_editor_property("input_name", e)
            liste.append(i)
        n.set_editor_property("inputs", liste)
        for e, (a, sortie) in entrees.items():
            lier(a, sortie, n, e)
        return n

    F1, F2, F3, F4 = (getattr(unreal.CustomMaterialOutputType, "CMOT_FLOAT%d" % i) for i in (1, 2, 3, 4))
    ID = unreal.SceneTextureId
    ecran = noeud(unreal.MaterialExpressionScreenPosition, -2600, 0)

    def lecture(ident, uv, canaux, x, y):
        t = noeud(unreal.MaterialExpressionSceneTexture, x, y, scene_texture_id=ident)
        if uv:
            lier(uv, "", t, "")
        r, v, b = ("r" in canaux), ("g" in canaux), ("b" in canaux)
        m = noeud(unreal.MaterialExpressionComponentMask, x + 250, y, r=r, g=v, b=b, a=False)
        lier(t, "Color", m, "")
        return t, m

    image, c = lecture(ID.PPI_POST_PROCESS_INPUT0, None, "rgb", -1500, -900)
    entrees = {"C": (c, "")}
    for nom, ident, canaux in (("A", ID.PPI_BASE_COLOR, "rgb"), ("N", ID.PPI_WORLD_NORMAL, "rgb"), ("S", ID.PPI_SPECULAR, "r"), ("D", ID.PPI_SCENE_DEPTH, "r")):
        entrees[nom] = (lecture(ident, None, canaux, -1500, -700 + 100 * len(entrees))[1], "")

    def voisin(dx, dy, rayon, y):
        # un nombre entier de pixels, proportionnel à la hauteur de l'image : le trait garde la même épaisseur à toutes les résolutions
        return custom("return UV.xy + float2(%g, %g) * max(1.0, round(%g * T.y / 1080.0)) * I.xy;" % (dx, dy, rayon), F2,
                      {"UV": (ecran, "ViewportUV"), "T": (image, "Size"), "I": (image, "InvSize")}, -2200, y)

    prof = {}
    for i, (dx, dy) in enumerate(((-1, 0), (1, 0), (0, -1), (0, 1)), 1):
        uv = voisin(dx, dy, 1.4, 200 * i)
        prof["Z%d" % i] = (lecture(ID.PPI_SCENE_DEPTH, uv, "r", -1800, 300 * i)[1], "")
        entrees["N%d" % i] = (lecture(ID.PPI_WORLD_NORMAL, uv, "rgb", -1800, 300 * i + 100)[1], "")
        entrees["A%d" % i] = (lecture(ID.PPI_BASE_COLOR, uv, "rgb", -1800, 300 * i + 200)[1], "")
        entrees["M%d" % i] = (lecture(ID.PPI_SPECULAR, voisin(dx, dy, 2.6, 1200 + 200 * i), "r", -1800, 1500 + 100 * i)[1], "")
    for i, (dx, dy) in enumerate(((-1, -1), (1, -1), (-1, 1), (1, 1)), 1):
        entrees["W%d" % i] = (lecture(ID.PPI_SPECULAR, voisin(dx, dy, 1.8, 2200 + 200 * i), "r", -1800, 2000 + 100 * i)[1], "")
    entrees["Z"] = (custom("return float4(Z1, Z2, Z3, Z4);", F4, prof, -1300, 300), "")
    monde = noeud(unreal.MaterialExpressionWorldPosition, -1500, 2500)
    court = noeud(unreal.MaterialExpressionTruncateLWC, -1300, 2500)
    lier(monde, "", court, "")
    entrees["P"] = (court, "")
    entrees["T"] = (image, "Size")
    for i, (nom, valeur) in enumerate(REGLAGES):
        entrees[nom] = (noeud(unreal.MaterialExpressionScalarParameter, -900, 1200 + 90 * i, parameter_name=nom, default_value=valeur), "")
    dessin = custom(code, F3, entrees, -500, 0)
    if not MEL.connect_material_property(dessin, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("M_Encre : sortie")
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)


def principal():
    normale = EAL.load_asset(base.RACINE + "/T_Argile_N") or base.importer_normale()
    mat = base.creer_materiau(normale)
    base.creer_materiau_desert(normale)
    creer_encre()
    seul = os.environ.get("ARC_SEUL")
    fichiers = sorted(glob.glob(os.path.join(ART, "bd", "*", "*.glb")))
    if seul:
        fichiers = [f for f in fichiers if os.path.splitext(os.path.basename(f))[0] in seul.split(",")]
    for f in fichiers:
        base.importer_perso(f, mat, RACINE)
    EAL.save_directory(RACINE, only_if_is_dirty=False, recursive=True)
    unreal.log("ARC BD termine : %d modeles" % len(fichiers))


try:
    principal()
except Exception as ex:
    unreal.log_error("ARC BD echoue : %s" % ex)
    raise
