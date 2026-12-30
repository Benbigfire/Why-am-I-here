# Importe les personnages de Art/ dans Unreal et crée le matériau « pâte à modeler ».
# Usage : UnrealEditor.exe Arcanes.uproject -ExecutePythonScript="<chemin>/Art/importer_unreal.py" -RenderOffscreen -unattended
# Résultat : /Game/Arc/Modeles/M_Argile, T_Argile_N et /Game/Arc/Modeles/<perso>/SM_<objet>.
import json
import os
import struct
import sys

import unreal

ART = os.environ.get("ARC_ART") or os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Art")
RACINE = "/Game/Arc/Modeles"
EMPREINTE = 0.2  # force des empreintes de doigts : 0 = invisibles, 1 = noires
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
OUTILS = unreal.AssetToolsHelpers.get_asset_tools()


def lire_glb(chemin):
    with open(chemin, "rb") as f:
        f.read(12)
        taille, _ = struct.unpack("<II", f.read(8))
        return json.loads(f.read(taille).decode("utf-8"))


def importer_normale():
    t = unreal.AssetImportTask()
    t.filename = os.path.join(ART, "argile_normal.png")
    t.destination_path = RACINE
    t.destination_name = "T_Argile_N"
    t.automated = True
    t.replace_existing = True
    t.save = False
    OUTILS.import_asset_tasks([t])
    tex = EAL.load_asset(RACINE + "/T_Argile_N")
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
    tex.set_editor_property("srgb", False)
    tex.set_editor_property("flip_green_channel", True)  # convention OpenGL -> DirectX
    EAL.save_loaded_asset(tex)
    return tex


def importer_empreinte():
    """L'image d'une empreinte de doigt (blanc = encre), pour le style « BD » (importer_bd.py)."""
    t = unreal.AssetImportTask()
    t.filename = os.path.join(ART, "bd", "empreinte.png")
    t.destination_path = "/Game/Arc/BD"
    t.destination_name = "T_Empreinte"
    t.automated = True
    t.replace_existing = True
    t.save = False
    OUTILS.import_asset_tasks([t])
    tex = EAL.load_asset("/Game/Arc/BD/T_Empreinte")
    tex.set_editor_property("srgb", False)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    tex.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
    EAL.save_loaded_asset(tex)
    return tex


def interrupteur():
    """S_Style.BD : 1 = style « BD avec empreintes », 0 = ancienne pâte texturée. Le jeu le change avec arc.BD (ArcEncre.cpp)."""
    chemin = "/Game/Arc/BD/S_Style"
    if EAL.does_asset_exist(chemin):
        return EAL.load_asset(chemin)
    c = OUTILS.create_asset("S_Style", "/Game/Arc/BD", unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
    p = unreal.CollectionScalarParameter()
    p.set_editor_property("parameter_name", "BD")
    p.set_editor_property("default_value", 1.0)
    c.set_editor_property("scalar_parameters", [p])
    EAL.save_loaded_asset(c)
    return c


def creer_materiau(tex, nom="M_Argile"):
    chemin = RACINE + "/" + nom
    if EAL.does_asset_exist(chemin):
        mat = EAL.load_asset(chemin)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = OUTILS.create_asset(nom, RACINE, unreal.Material, unreal.MaterialFactoryNew())

    def noeud(classe, x, y):
        return MEL.create_material_expression(mat, classe, x, y)

    def lier(a, sortie, b, entree):
        if not MEL.connect_material_expressions(a, sortie, b, entree):
            raise RuntimeError("liaison %s -> %s.%s" % (a.get_name(), b.get_name(), entree))

    # Unreal garde les couleurs par sommet telles quelles (linéaires, vérifié sur les maillages importés).
    vc = noeud(unreal.MaterialExpressionVertexColor, -1100, 0)

    # Color / Glow : mêmes noms que le matériau de base du jeu (teinte des statuts, éclat des coups).
    teinte = noeud(unreal.MaterialExpressionVectorParameter, -1100, 250)
    teinte.set_editor_property("parameter_name", "Color")
    teinte.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    unie = noeud(unreal.MaterialExpressionMultiply, -850, 50)
    lier(vc, "", unie, "A")
    lier(teinte, "", unie, "B")

    def calcul(code, entrees, x, y):
        n = noeud(unreal.MaterialExpressionCustom, x, y)
        n.set_editor_property("code", code)
        n.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
        liste = []
        for e in entrees:
            i = unreal.CustomInput()
            i.set_editor_property("input_name", e)
            liste.append(i)
        n.set_editor_property("inputs", liste)
        for e, (a, sortie) in entrees.items():
            lier(a, sortie, n, e)
        return n

    # Style « BD » : plus de grain ; les empreintes de doigts sont dessinées à l'encre sur les triangles marqués par styliser.py (alpha = 2/255).
    bd = noeud(unreal.MaterialExpressionCollectionParameter, -1400, 1000)
    bd.set_editor_property("collection", interrupteur())
    bd.set_editor_property("parameter_name", "BD")
    encre = noeud(unreal.MaterialExpressionTextureSample, -1400, -300)
    encre.set_editor_property("texture", importer_empreinte())
    encre.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    marque = calcul("return step(0.004, A) * step(A, 0.012) * BD;", {"A": (vc, "A"), "BD": (bd, "")}, -1100, -200)
    dose = noeud(unreal.MaterialExpressionScalarParameter, -1400, -50)  # à peine plus foncé que le morceau, de la même couleur
    dose.set_editor_property("parameter_name", "Empreinte")
    dose.set_editor_property("default_value", EMPREINTE)
    trace = calcul("return 1.0 - K * T * M;", {"T": (encre, "R"), "M": (marque, ""), "K": (dose, "")}, -900, -250)
    base = noeud(unreal.MaterialExpressionMultiply, -650, 50)
    lier(unie, "", base, "A")
    lier(trace, "", base, "B")
    perso = noeud(unreal.MaterialExpressionScalarParameter, -1100, -400)  # 1 sur les personnages : leur contour est plus épais, sans hachures (encre.hlsl)
    perso.set_editor_property("parameter_name", "Perso")
    perso.set_editor_property("default_value", 0.0)
    reflet = calcul("return 0.5 + BD * 0.15 * P + 0.05 * M;", {"P": (perso, ""), "M": (marque, ""), "BD": (bd, "")}, -650, -350)

    eclat = noeud(unreal.MaterialExpressionScalarParameter, -1100, 500)
    eclat.set_editor_property("parameter_name", "Glow")
    eclat.set_editor_property("default_value", 0.0)
    force = noeud(unreal.MaterialExpressionScalarParameter, -1100, 650)
    force.set_editor_property("parameter_name", "LueurModele")
    force.set_editor_property("default_value", 12.0)
    lueur = noeud(unreal.MaterialExpressionMultiply, -850, 600)
    lier(calcul("return max(A - 0.012, 0.0);", {"A": (vc, "A")}, -1000, 600), "", lueur, "A")
    lier(force, "", lueur, "B")
    somme = noeud(unreal.MaterialExpressionAdd, -650, 550)
    lier(lueur, "", somme, "A")
    lier(eclat, "", somme, "B")
    emis = noeud(unreal.MaterialExpressionMultiply, -450, 400)
    lier(base, "", emis, "A")
    lier(somme, "", emis, "B")

    n = noeud(unreal.MaterialExpressionTextureSample, -650, 800)
    n.set_editor_property("texture", tex)
    n.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    plat = noeud(unreal.MaterialExpressionConstant3Vector, -650, 1050)
    plat.set_editor_property("constant", unreal.LinearColor(0, 0, 1, 1))
    relief = noeud(unreal.MaterialExpressionLinearInterpolate, -400, 850)
    lier(n, "", relief, "A")
    lier(plat, "", relief, "B")
    lier(bd, "", relief, "Alpha")
    rug = noeud(unreal.MaterialExpressionConstant, -300, 200)
    rug.set_editor_property("r", 0.72)

    P = unreal.MaterialProperty
    for a, prop in ((base, P.MP_BASE_COLOR), (emis, P.MP_EMISSIVE_COLOR), (relief, P.MP_NORMAL), (rug, P.MP_ROUGHNESS), (reflet, P.MP_SPECULAR)):
        if not MEL.connect_material_property(a, "", prop):
            raise RuntimeError("propriété %s" % prop)
    mat.set_editor_property("used_with_instanced_static_meshes", True)  # décor répété (dalles, murs)
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    return mat


# Le paysage du train se courbe quand la voie tourne. Mêmes calculs et mêmes nombres que ArcTrain::Curve (Source/Arcanes/ArcTrainCore.h).
VIRAGE = """
float V = P.y - Foyer;
float Loin = max(0.0, abs(V) - Plat);
float Retard = Virage * clamp(P.x, -1500.0, 6000.0) / 16000.0;
return float3(0.5 * Virage * Loin * Loin / 5200.0, -V * Retard, 0.0);
"""


def creer_materiau_desert(tex):
    """Copie de M_Argile, avec le déplacement des sommets en plus. Paramètres : Virage, de -1 (à droite) à 1 (à gauche) ; Foyer, le Y autour duquel tout se courbe ; Plat, la demi-longueur qui reste droite."""
    mat = creer_materiau(tex, "M_Desert")
    monde = MEL.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -1100, 1100)
    monde.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    court = MEL.create_material_expression(mat, unreal.MaterialExpressionTruncateLWC, -900, 1100)
    reglages = {}
    for i, (nom, valeur) in enumerate((("Virage", 0.0), ("Foyer", 0.0), ("Plat", 2987.0))):
        e = reglages[nom] = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -900, 1250 + 100 * i)
        e.set_editor_property("parameter_name", nom)
        e.set_editor_property("default_value", valeur)
    code = MEL.create_material_expression(mat, unreal.MaterialExpressionCustom, -650, 1100)
    code.set_editor_property("code", VIRAGE)
    code.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    entrees = []
    for nom in ("P", "Virage", "Foyer", "Plat"):
        e = unreal.CustomInput()
        e.set_editor_property("input_name", nom)
        entrees.append(e)
    code.set_editor_property("inputs", entrees)
    for a, b, entree in [(monde, court, ""), (court, code, "P")] + [(e, code, nom) for nom, e in reglages.items()]:
        if not MEL.connect_material_expressions(a, "", b, entree):
            raise RuntimeError("M_Desert : liaison vers %s.%s" % (b.get_name(), entree))
    if not MEL.connect_material_property(code, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET):
        raise RuntimeError("M_Desert : déplacement des sommets")
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    return mat


def importer_perso(chemin, mat, racine=RACINE):
    nom = os.path.splitext(os.path.basename(chemin))[0]
    dossier = "%s/%s" % (racine, nom)
    if EAL.does_directory_exist(dossier):
        EAL.delete_directory(dossier)
    glb = lire_glb(chemin)
    pipe = unreal.InterchangeGenericAssetsPipeline()
    commun = pipe.get_editor_property("common_meshes_properties")
    commun.set_editor_property("bake_meshes", False)
    commun.set_editor_property("vertex_color_import_option", unreal.InterchangeVertexColorImportOption.IVCIO_REPLACE)
    maillage = pipe.get_editor_property("mesh_pipeline")
    maillage.set_editor_property("import_skeletal_meshes", False)
    maillage.set_editor_property("build_nanite", False)
    maillage.set_editor_property("generate_lightmap_u_vs", False)
    maillage.set_editor_property("collision", False)
    pipe.get_editor_property("material_pipeline").set_editor_property("import_materials", False)
    pipe.get_editor_property("animation_pipeline").set_editor_property("import_animations", False)
    pipe.set_editor_property("use_source_name_for_asset", False)

    gestion = unreal.InterchangeManager.get_interchange_manager_scripted()
    source = unreal.InterchangeManager.create_source_data(chemin)
    params = unreal.ImportAssetParameters()
    params.set_editor_property("is_automated", True)
    params.set_editor_property("replace_existing", True)
    pipes = [unreal.SoftObjectPath(pipe.get_path_name())]
    params.set_editor_property("override_pipelines", pipes)
    if not gestion.import_asset(dossier, source, params):
        raise RuntimeError("import refusé : " + chemin)

    trouves = {}
    for a in EAL.list_assets(dossier, recursive=True, include_folder=False):
        o = EAL.load_asset(a)
        if isinstance(o, unreal.StaticMesh):
            trouves[o.get_name()] = o
    unreal.log("ARC %s : assets %s" % (nom, sorted(trouves)))
    manquants = []
    for n in glb["nodes"]:
        if "mesh" not in n:
            continue
        maille = glb["meshes"][n["mesh"]].get("name", n["name"])
        o = trouves.get(maille) or trouves.get(n["name"])
        if not o:
            manquants.append(n["name"])
            continue
        for i in range(len(o.get_editor_property("static_materials"))):
            o.set_material(i, mat)
        EAL.save_loaded_asset(o)
        but = "%s/SM_%s" % (dossier, n["name"].split(".")[0])
        if not EAL.rename_loaded_asset(o, but):
            raise RuntimeError("renommage " + but)
        b = o.get_bounding_box()
        unreal.log("ARC %s/%s min=%s max=%s" % (nom, n["name"], b.min, b.max))
    if manquants:
        raise RuntimeError("%s : objets introuvables %s" % (nom, manquants))


def principal():
    normale = importer_normale()
    mat = creer_materiau(normale)
    creer_materiau_desert(normale)
    with open(os.path.join(ART, "manifest.json"), encoding="utf-8") as f:
        fichiers = json.load(f)["fichiers"]
    seul = os.environ.get("ARC_SEUL")  # pour réimporter quelques modèles : "gobelin,ogre"
    if seul:
        fichiers = [e for e in fichiers if os.path.splitext(os.path.basename(e["fichier"]))[0] in seul.split(",")]
    for e in fichiers:
        importer_perso(os.path.join(ART, *e["fichier"].split("/")), mat)
    EAL.save_directory(RACINE, only_if_is_dirty=False, recursive=True)
    unreal.log("ARC import termine : %d fichiers" % len(fichiers))


if not os.environ.get("ARC_SANS_LANCER"):  # importer_bd.py reprend les fonctions de ce fichier
    try:
        principal()
    except Exception as ex:  # le code de sortie du commandlet doit refléter l'échec
        unreal.log_error("ARC import echoue : %s" % ex)
        raise
