# Importe les pieces de Art/effets/ dans Unreal et cree le materiau des effets en pate a modeler.
# Usage : UnrealEditor-Cmd.exe Arcanes.uproject -run=pythonscript -script="<chemin>/Art/importer_effets.py" -nullrhi
# Resultat : /Game/Arc/Effets/M_ArgileFx, T_ArgileFx_N et /Game/Arc/Effets/SM_<piece>.
# ARC_SEUL="flamme_1,boule" ne reimporte que ces pieces ; le nom "matiere" refait le materiau et ses textures (Art/source/texture_effets.py).
import glob
import os

import unreal

ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Art")
RACINE = "/Game/Arc/Effets"
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
OUTILS = unreal.AssetToolsHelpers.get_asset_tools()


def importer_texture(fichier, nom, normale):
    t = unreal.AssetImportTask()
    t.filename = os.path.join(ART, fichier)
    t.destination_path = RACINE
    t.destination_name = nom
    t.automated = True
    t.replace_existing = True
    t.save = False
    OUTILS.import_asset_tasks([t])
    tex = EAL.load_asset(RACINE + "/" + nom)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP if normale else unreal.TextureCompressionSettings.TC_MASKS)
    tex.set_editor_property("srgb", False)
    tex.set_editor_property("flip_green_channel", normale)
    EAL.save_loaded_asset(tex)
    return tex


def creer_materiau(tex, masques, nom="M_ArgileFx", racine=RACINE):
    """tex : le grain ; None = style « BD », sans grain et presque sans marbrures (importer_bd.py)."""
    chemin = racine + "/" + nom
    if EAL.does_asset_exist(chemin):
        mat = EAL.load_asset(chemin)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = OUTILS.create_asset(nom, racine, unreal.Material, unreal.MaterialFactoryNew())

    def noeud(classe, x, y, **props):
        n = MEL.create_material_expression(mat, classe, x, y)
        for k, v in props.items():
            n.set_editor_property(k, v)
        return n

    def lier(a, b, entree, sortie=""):
        if not MEL.connect_material_expressions(a, sortie, b, entree):
            raise RuntimeError("liaison %s -> %s.%s" % (a.get_name(), b.get_name(), entree))

    vc = noeud(unreal.MaterialExpressionVertexColor, -1200, 0)
    lin = noeud(unreal.MaterialExpressionPower, -1000, 0, const_exponent=2.2)
    lier(vc, lin, "Base")
    teinte = noeud(unreal.MaterialExpressionVectorParameter, -1200, 250, parameter_name="Color", default_value=unreal.LinearColor(1, 1, 1, 1))
    unie = noeud(unreal.MaterialExpressionMultiply, -900, 50)
    lier(lin, unie, "A")
    lier(teinte, unie, "B")

    # Deux pates mal melangees : la teinte, et la meme en plus sombre et plus franche (l'orange tire vers le rouge).
    # Le tout est assombri au fond des plis ; la lueur part de cette couleur, donc le detail reste visible meme allume.
    detail = noeud(unreal.MaterialExpressionTextureSample, -1200, -400, texture=masques, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    franche = noeud(unreal.MaterialExpressionPower, -850, -100, const_exponent=1.35 if tex else 1.1)
    lier(unie, franche, "Base")
    sombre = noeud(unreal.MaterialExpressionMultiply, -700, -100, const_b=0.72 if tex else 0.92)
    lier(franche, sombre, "A")
    marbre = noeud(unreal.MaterialExpressionLinearInterpolate, -550, 0)
    lier(sombre, marbre, "A")
    lier(unie, marbre, "B")
    lier(detail, marbre, "Alpha", "R")
    creux = noeud(unreal.MaterialExpressionLinearInterpolate, -700, -300, const_a=0.12 if tex else 0.6, const_b=1.1)
    lier(detail, creux, "Alpha", "G")
    base = noeud(unreal.MaterialExpressionMultiply, -400, 0)
    lier(marbre, base, "A")
    lier(creux, base, "B")

    # Lueur interieure : forte face a la camera, faible sur les bords, pour garder le relief de la pate.
    eclat = noeud(unreal.MaterialExpressionScalarParameter, -1200, 500, parameter_name="Glow", default_value=0.0)
    bord = noeud(unreal.MaterialExpressionFresnel, -1200, 650, exponent=1.6, base_reflect_fraction=0.0)
    masque = noeud(unreal.MaterialExpressionLinearInterpolate, -950, 600, const_a=1.0, const_b=0.22)
    lier(bord, masque, "Alpha")
    force = noeud(unreal.MaterialExpressionMultiply, -750, 500)
    lier(eclat, force, "A")
    lier(masque, force, "B")
    emis = noeud(unreal.MaterialExpressionMultiply, -500, 400)
    # La lueur est modelee par un faux eclairage en biais : sans lui, une piece qui brille parait plate.
    pixel = noeud(unreal.MaterialExpressionPixelNormalWS, -1200, 950)
    biais = noeud(unreal.MaterialExpressionConstant3Vector, -1200, 1050, constant=unreal.LinearColor(-0.35, -0.62, 0.7, 0))
    face = noeud(unreal.MaterialExpressionDotProduct, -1000, 1000)
    lier(pixel, face, "A")
    lier(biais, face, "B")
    borne = noeud(unreal.MaterialExpressionSaturate, -850, 1000)
    lier(face, borne, "")
    creuse = noeud(unreal.MaterialExpressionPower, -700, 1000, const_exponent=1.6)
    lier(borne, creuse, "Base")
    ombre = noeud(unreal.MaterialExpressionLinearInterpolate, -550, 1000, const_a=0.3, const_b=1.2)
    lier(creuse, ombre, "Alpha")
    modele = noeud(unreal.MaterialExpressionMultiply, -550, 550)
    lier(force, modele, "A")
    lier(ombre, modele, "B")
    lier(base, emis, "A")
    lier(modele, emis, "B")

    n = noeud(unreal.MaterialExpressionTextureSample, -750, 800, texture=tex, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL) if tex else None
    rugo = noeud(unreal.MaterialExpressionScalarParameter, -600, 200, parameter_name="Rugosite", default_value=1.0)
    rug = noeud(unreal.MaterialExpressionMultiply, -400, 200)
    lier(rugo, rug, "A")
    lier(detail, rug, "B", "B")
    P = unreal.MaterialProperty
    for a, prop in ((base, P.MP_BASE_COLOR), (emis, P.MP_EMISSIVE_COLOR), (n, P.MP_NORMAL), (rug, P.MP_ROUGHNESS)):
        if a and not MEL.connect_material_property(a, "", prop):
            raise RuntimeError("propriete %s" % prop)
    # Pas de recompile_material : sans carte graphique (-nullrhi) c'est refuse, et avec elle l'editeur compile d'abord
    # des milliers de shaders. Le jeu compile ce materiau a son premier chargement.
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    EAL.save_loaded_asset(mat)
    return mat


def creer_contour():
    """Trait d'encre autour d'une piece : uni, sans lumiere, une seule face (ArcClay::Ink)."""
    chemin = RACINE + "/M_Contour"
    if EAL.does_asset_exist(chemin):
        mat = EAL.load_asset(chemin)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = OUTILS.create_asset("M_Contour", RACINE, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", False)
    c = MEL.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -600, 0)
    c.set_editor_property("parameter_name", "Color")
    c.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    g = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -600, 250)
    g.set_editor_property("parameter_name", "Glow")
    g.set_editor_property("default_value", 1.0)
    m = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -300, 0)
    if not (MEL.connect_material_expressions(c, "", m, "A") and MEL.connect_material_expressions(g, "", m, "B")
            and MEL.connect_material_property(m, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)):
        raise RuntimeError("liaisons de M_Contour")
    EAL.save_loaded_asset(mat)


def importer_piece(chemin, mat):
    nom = os.path.splitext(os.path.basename(chemin))[0]
    dossier = RACINE + "/_import"
    if EAL.does_directory_exist(dossier):
        EAL.delete_directory(dossier)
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
    params = unreal.ImportAssetParameters()
    params.set_editor_property("is_automated", True)
    params.set_editor_property("replace_existing", True)
    params.set_editor_property("override_pipelines", [unreal.SoftObjectPath(pipe.get_path_name())])
    gestion = unreal.InterchangeManager.get_interchange_manager_scripted()
    if not gestion.import_asset(dossier, unreal.InterchangeManager.create_source_data(chemin), params):
        raise RuntimeError("import refuse : " + chemin)
    objets = [o for o in (EAL.load_asset(a) for a in EAL.list_assets(dossier, recursive=True, include_folder=False)) if isinstance(o, unreal.StaticMesh)]
    if len(objets) != 1:
        raise RuntimeError("%s : %d maillages au lieu d'un" % (nom, len(objets)))
    o = objets[0]
    for i in range(len(o.get_editor_property("static_materials"))):
        o.set_material(i, mat)
    but = "%s/SM_%s" % (RACINE, nom)
    if EAL.does_asset_exist(but):
        EAL.delete_asset(but)
    if not EAL.rename_loaded_asset(o, but):
        raise RuntimeError("renommage " + but)
    EAL.save_asset(but, only_if_is_dirty=False)
    EAL.delete_directory(dossier)
    b = o.get_bounding_box()
    unreal.log("ARCFX %s min=(%.0f %.0f %.0f) max=(%.0f %.0f %.0f)" % (nom, b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z))


def principal():
    seul = [s for s in os.environ.get("ARC_SEUL", "").split(",") if s]
    chemin_mat = RACINE + "/M_ArgileFx"
    if seul and "matiere" not in seul and EAL.does_asset_exist(chemin_mat):
        mat = EAL.load_asset(chemin_mat)
    else:
        mat = creer_materiau(importer_texture("argile_fx_n.png", "T_ArgileFx_N", True), importer_texture("argile_fx_c.png", "T_ArgileFx_C", False))
    if not seul or "matiere" in seul or not EAL.does_asset_exist(RACINE + "/M_Contour"):
        creer_contour()
    fichiers = sorted(glob.glob(os.path.join(ART, "effets", "*.glb")))
    for f in fichiers:
        if not seul or os.path.splitext(os.path.basename(f))[0] in seul:
            importer_piece(f, mat)
    unreal.log("ARCFX import termine : %d fichiers" % len(fichiers))


if not os.environ.get("ARC_SANS_LANCER"):  # importer_bd.py reprend les fonctions de ce fichier
    try:
        principal()
    except Exception as ex:
        unreal.log_error("ARCFX import echoue : %s" % ex)
        raise
