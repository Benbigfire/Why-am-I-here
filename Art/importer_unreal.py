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


EMPREINTE = 0.2  # force des empreintes de doigts du style « BD » : 0 = invisibles, 1 = noires


def creer_materiau(tex, nom="M_Argile", bd=None, racine=RACINE, habiller=None):
    """habiller(noeud, lier, calcul, couleur) : change la couleur avant tout le reste (page blanche de l'entremonde, importer_bd.py).
    La pâte. Sans bd : grain partout (tex = relief). Avec bd, l'image d'une empreinte : style « BD », sans grain (importer_bd.py)."""
    chemin = racine + "/" + nom
    if EAL.does_asset_exist(chemin):
        mat = EAL.load_asset(chemin)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = OUTILS.create_asset(nom, racine, unreal.Material, unreal.MaterialFactoryNew())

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
    base = noeud(unreal.MaterialExpressionMultiply, -650, 50)
    lier(vc, "", base, "A")
    lier(teinte, "", base, "B")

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

    if habiller:
        base = habiller(noeud, lier, calcul, base)
    alpha, sortie_alpha, reflet = vc, "A", None
    if bd:
        # Les empreintes sont dessinées sur les triangles marqués par styliser.py (alpha = 2/255), à peine plus foncées que le morceau.
        encre = noeud(unreal.MaterialExpressionTextureSample, -1400, -300)
        encre.set_editor_property("texture", bd)
        encre.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        marque = calcul("return step(0.004, A) * step(A, 0.012);", {"A": (vc, "A")}, -1100, -200)
        dose = noeud(unreal.MaterialExpressionScalarParameter, -1400, -50)
        dose.set_editor_property("parameter_name", "Empreinte")
        dose.set_editor_property("default_value", EMPREINTE)
        trace = calcul("return 1.0 - K * T * M;", {"T": (encre, "R"), "M": (marque, ""), "K": (dose, "")}, -900, -250)
        unie = base
        base = noeud(unreal.MaterialExpressionMultiply, -500, -50)
        lier(unie, "", base, "A")
        lier(trace, "", base, "B")
        perso = noeud(unreal.MaterialExpressionScalarParameter, -1100, -400)  # 1 sur les personnages : contour plus épais, sans hachures (encre.hlsl)
        perso.set_editor_property("parameter_name", "Perso")
        perso.set_editor_property("default_value", 0.0)
        reflet = calcul("return 0.5 + 0.15 * P + 0.05 * M;", {"P": (perso, ""), "M": (marque, "")}, -650, -350)
        alpha, sortie_alpha = calcul("return max(A - 0.012, 0.0);", {"A": (vc, "A")}, -1000, 600), ""

    eclat = noeud(unreal.MaterialExpressionScalarParameter, -1100, 500)
    eclat.set_editor_property("parameter_name", "Glow")
    eclat.set_editor_property("default_value", 0.0)
    force = noeud(unreal.MaterialExpressionScalarParameter, -1100, 650)
    force.set_editor_property("parameter_name", "LueurModele")
    force.set_editor_property("default_value", 12.0)
    lueur = noeud(unreal.MaterialExpressionMultiply, -850, 600)
    lier(alpha, sortie_alpha, lueur, "A")
    lier(force, "", lueur, "B")
    somme = noeud(unreal.MaterialExpressionAdd, -650, 550)
    lier(lueur, "", somme, "A")
    lier(eclat, "", somme, "B")
    emis = noeud(unreal.MaterialExpressionMultiply, -450, 400)
    lier(base, "", emis, "A")
    lier(somme, "", emis, "B")

    n = None
    if not bd:
        n = noeud(unreal.MaterialExpressionTextureSample, -650, 800)
        n.set_editor_property("texture", tex)
        n.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    rug = noeud(unreal.MaterialExpressionConstant, -300, 200)
    rug.set_editor_property("r", 0.72)

    P = unreal.MaterialProperty
    for a, prop in ((base, P.MP_BASE_COLOR), (emis, P.MP_EMISSIVE_COLOR), (n, P.MP_NORMAL), (rug, P.MP_ROUGHNESS), (reflet, P.MP_SPECULAR)):
        if a and not MEL.connect_material_property(a, "", prop):
            raise RuntimeError("propriété %s" % prop)
    mat.set_editor_property("used_with_instanced_static_meshes", True)  # décor répété (dalles, murs)
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)
    return mat


# Le paysage du train se courbe quand la voie tourne. Mêmes calculs et mêmes nombres que ArcTrain::Curve (Source/Arcanes/ArcTrainCore.h).
VIRAGE = """
float V = P.y - Foyer;
float Loin = max(0.0, abs(V) - Plat);
float Tour = Loin < 12000.0 ? 0.5 * Loin * Loin : 12000.0 * (Loin - 6000.0);
float Retard = Virage * clamp(P.x, -1500.0, 6000.0) / 16000.0;
return float3(Virage * Tour / 5200.0, -V * Retard, 0.0);
"""


# Loin du groupe, le fond plat de la vallée rentre sous la falaise, avant que la voie ne le courbe : on voit la plaine peinte (T_Fond_lointain) au pied d'une vraie falaise.
# Sans cela, un virage étire ce fond en une longue bande de sable. Sous la voie, le canyon du pont garde sa profondeur.
REPLI = VIRAGE.replace("float Loin =", """float Bas = (1.0 - smoothstep(-1400.0, -600.0, P.z)) * smoothstep(8000.0, 12500.0, abs(V)) * smoothstep(1000.0, 2200.0, P.x);
float Repli = Bas * min(0.0, 2600.0 - P.x);
P.x += Repli;
float Loin =""", 1).replace("return float3(", "return float3(Repli + ", 1).replace("Retard, 0.0)", "Retard, Bas * 0.6 * max(0.0, -1400.0 - P.z))")


def voiler(mat, avant, foyer):
    """Fond la matière dans le ciel, loin du groupe : c'est derrière cette brume que les dalles du train se posent et s'enlèvent (ArcTrain::FReach, ArcTrainCore.h).
    avant : la place du point sans la courbe ; foyer : le paramètre Foyer. Sans réglage (VoileAvant, VoileArriere), aucune brume."""
    P = unreal.MaterialProperty
    sys.path.insert(0, os.path.join(ART, "source"))
    sys.modules.pop("ciel", None)
    import ciel

    def noeud(classe, x, y, **props):
        n = MEL.create_material_expression(mat, classe, x, y)
        for k, v in props.items():
            n.set_editor_property(k, v)
        return n

    def lier(a, sortie, b, entree):
        if not MEL.connect_material_expressions(a, sortie, b, entree):
            raise RuntimeError("voile : liaison vers %s.%s" % (b.get_name(), entree))

    def calcul(code, genre, entrees, x, y):
        n = noeud(unreal.MaterialExpressionCustom, x, y, code=code, output_type=genre)
        liste = []
        for e in entrees:
            i = unreal.CustomInput()
            i.set_editor_property("input_name", e)
            liste.append(i)
        n.set_editor_property("inputs", liste)
        for e, (a, sortie) in entrees.items():
            lier(a, sortie, n, e)
        return n

    T = unreal.CustomMaterialOutputType
    places = {}
    for k, (e, classe) in enumerate((("P", unreal.MaterialExpressionWorldPosition), ("C", unreal.MaterialExpressionCameraPositionWS))):
        places[e] = noeud(unreal.MaterialExpressionTruncateLWC, -900, 1700 + 150 * k), ""
        lier(noeud(classe, -1100, 1700 + 150 * k), "", places[e][0], "")
    places["Q"], places["Foyer"] = (avant, ""), (foyer, "")
    for k, e in enumerate(("VoileAvant", "VoileArriere", "Derive")):
        places[e] = noeud(unreal.MaterialExpressionScalarParameter, -900, 2000 + 100 * k, parameter_name=e, default_value=0.0 if e == "Derive" else 1.0e9), ""
    brume = calcul(ciel.voile(), T.CMOT_FLOAT4, places, -600, 1800)
    for k, (prop, texte, genre) in enumerate(((P.MP_BASE_COLOR, "return X * (1.0 - B.a);", T.CMOT_FLOAT3), (P.MP_SPECULAR, "return X * (1.0 - B.a);", T.CMOT_FLOAT1), (P.MP_EMISSIVE_COLOR, "return lerp(X, B.rgb, B.a);", T.CMOT_FLOAT3))):
        x = MEL.get_material_property_input_node(mat, prop)
        if not x:
            if prop == P.MP_SPECULAR:
                continue  # l'ancienne pâte n'en a pas
            raise RuntimeError("voile : propriété %s" % prop)
        n = calcul(texte, genre, {"X": (x, MEL.get_material_property_input_node_output_name(mat, prop)), "B": (brume, "")}, -200, 1700 + 150 * k)
        if not MEL.connect_material_property(n, "", prop):
            raise RuntimeError("voile : sortie %s" % prop)


def creer_materiau_desert(tex, nom="M_Desert", bd=None, racine=RACINE):
    """Copie de M_Argile, avec le déplacement des sommets en plus. Paramètres : Virage, de -1 (à droite) à 1 (à gauche) ; Foyer, le Y autour duquel tout se courbe ; Plat, la demi-longueur qui reste droite."""
    mat = creer_materiau(tex, nom, bd, racine)
    monde = MEL.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -1100, 1100)
    monde.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    court = MEL.create_material_expression(mat, unreal.MaterialExpressionTruncateLWC, -900, 1100)
    reglages = {}
    for i, (nom, valeur) in enumerate((("Virage", 0.0), ("Foyer", 0.0), ("Plat", 2987.0))):
        e = reglages[nom] = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -900, 1250 + 100 * i)
        e.set_editor_property("parameter_name", nom)
        e.set_editor_property("default_value", valeur)
    code = MEL.create_material_expression(mat, unreal.MaterialExpressionCustom, -650, 1100)
    code.set_editor_property("code", REPLI)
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
    voiler(mat, court, reglages["Foyer"])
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
    seul = os.environ.get("ARC_SEUL")  # pour réimporter quelques modèles : "gobelin,ogre"
    # Avec ARC_SEUL, rien d'autre ne bouge : une matière refaite pour rien peut s'abîmer.
    garder = bool(seul) and all(EAL.does_asset_exist(RACINE + "/" + n) for n in ("M_Argile", "M_Desert"))
    if garder:
        mat = EAL.load_asset(RACINE + "/M_Argile")
    else:
        normale = importer_normale()
        mat = creer_materiau(normale)
        creer_materiau_desert(normale)
    with open(os.path.join(ART, "manifest.json"), encoding="utf-8") as f:
        fichiers = json.load(f)["fichiers"]
    if seul:
        fichiers = [e for e in fichiers if os.path.splitext(os.path.basename(e["fichier"]))[0] in seul.split(",")]
    for e in fichiers:
        importer_perso(os.path.join(ART, *e["fichier"].split("/")), mat)
    for d in [RACINE + "/" + os.path.splitext(os.path.basename(e["fichier"]))[0] for e in fichiers] if garder else [RACINE]:
        EAL.save_directory(d, only_if_is_dirty=False, recursive=True)
    unreal.log("ARC import termine : %d fichiers" % len(fichiers))


if not os.environ.get("ARC_SANS_LANCER"):  # importer_bd.py reprend les fonctions de ce fichier
    try:
        principal()
    except Exception as ex:  # le code de sortie du commandlet doit refléter l'échec
        unreal.log_error("ARC import echoue : %s" % ex)
        raise
