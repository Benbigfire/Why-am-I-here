# Installe le style « BD avec empreintes » : la matière du trait et des hachures, la pâte sans grain, et tous les modèles restylés.
# Usage : UnrealEditor.exe Arcanes.uproject -ExecutePythonScript="<chemin>/Art/importer_bd.py" -RenderOffscreen -unattended
# Résultat : /Game/Arc/BD/M_Encre, M_ArgileBD, M_DesertBD, M_ArgileFxBD, M_EntreNuit, M_EntreSpirale, M_EntreCiel, M_EntrePage, M_ArgileFenetre, T_Empreinte et /Game/Arc/BD/<modèle>/SM_<objet>. Rien de l'ancien rendu (/Game/Arc/Modeles) n'est touché.
# ARC_SEUL="guerrier,mur" pour quelques modèles : les matières déjà là ne sont alors pas refaites. ARC_SEUL="aucun" pour les matières seulement. Lancer ensuite alleger.py avec les mêmes noms.
# Les modèles sont restylés ici même par Art/source/styliser.py, à partir de Art/<dossier>/*.glb, dans Art/bd/ (hors du dépôt : 140 Mo refaits en deux minutes).
# Il faut numpy : s'il manque au Python d'Unreal, il est installé dans Saved/Python (ou lancer soi-même « python Art/source/styliser.py » avant, ailleurs).
# Dans le jeu : lancer avec -SansBD pour l'ancien rendu.
import glob
import os
import re
import subprocess
import sys

import unreal

ART = os.environ.get("ARC_ART") or os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Art")
os.environ["ARC_SANS_LANCER"] = "1"
sys.path.insert(0, ART)
sys.modules.pop("importer_unreal", None)
sys.modules.pop("importer_effets", None)
import importer_unreal as base  # noqa: E402
import importer_effets as effets  # noqa: E402

os.environ.pop("ARC_SANS_LANCER")
RACINE = "/Game/Arc/BD"
EAL, MEL, OUTILS = base.EAL, base.MEL, base.OUTILS

# (nom, valeur) : ajustables en jeu avec « arc.BDRegle Nom Valeur »
REGLAGES = (("Expo", 0.0), ("Pas", 1.75), ("Contraste", 0.72), ("Clarte", 0.25), ("Creux", -2.6), ("Ombre", -1.6), ("Rayures", 0.36), ("Froid", 0.6), ("Hachure", 26.0), ("Lueur", 3.0), ("Loin", 9000.0), ("Encre", 1.0))


def importer_empreinte():
    t = unreal.AssetImportTask()
    t.filename = os.path.join(ART, "bd", "empreinte.png")
    t.destination_path = RACINE
    t.destination_name = "T_Empreinte"
    t.automated = True
    t.replace_existing = True
    t.save = False
    OUTILS.import_asset_tasks([t])
    tex = EAL.load_asset(RACINE + "/T_Empreinte")
    tex.set_editor_property("srgb", False)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    tex.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP)
    tex.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
    EAL.save_loaded_asset(tex)
    return tex


def restyler(seul):
    """Refait dans Art/bd/ les modèles plus anciens que leur source ou que le script. Renvoie la liste des fichiers à importer."""
    script = os.path.join(ART, "source", "styliser.py")
    paires = []
    for d in ("personnages", "decor", "butin", "parures"):
        for f in sorted(glob.glob(os.path.join(ART, d, "*.glb"))):
            if not seul or os.path.splitext(os.path.basename(f))[0] in seul:
                paires.append((f, os.path.join(ART, "bd", d, os.path.basename(f)), d == "personnages"))
    vieux = [p for p in paires if not os.path.exists(p[1]) or os.path.getmtime(p[1]) < max(os.path.getmtime(p[0]), os.path.getmtime(script))]
    if vieux:
        try:
            import numpy  # noqa: F401
        except ImportError:
            ici = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Python")
            sys.path.insert(0, ici)
            if not os.path.isdir(os.path.join(ici, "numpy")):
                subprocess.check_call([unreal.get_interpreter_executable_path(), "-m", "pip", "install", "--target", ici, "numpy"])
        sys.path.insert(0, os.path.join(ART, "source"))
        sys.modules.pop("styliser", None)
        import styliser
        for p in vieux:
            styliser.styliser(*p)
        unreal.log("ARC BD : %d modeles restyles" % len(vieux))
    return [p[1] for p in paires]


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
        if (dx, dy) in ((1, 0), (0, 1)):  # deux voisins suffisent pour l'orientation et la couleur
            n = "1" if dx else "2"
            entrees["N" + n] = (lecture(ID.PPI_WORLD_NORMAL, uv, "rgb", -1800, 300 * i + 100)[1], "")
            entrees["A" + n] = (lecture(ID.PPI_BASE_COLOR, uv, "rgb", -1800, 300 * i + 200)[1], "")
    for i, (dx, dy) in enumerate(((-1, -1), (1, -1), (-1, 1), (1, 1)), 1):
        entrees["W%d" % i] = (lecture(ID.PPI_SPECULAR, voisin(dx, dy, 1.9, 2200 + 200 * i), "r", -1800, 2000 + 100 * i)[1], "")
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


def lire_hlsl(nom):
    with open(os.path.join(ART, "source", nom), encoding="utf-8") as f:
        return re.sub(r"//.*", "", f.read()).strip()


# L'entremonde (Source/Arcanes/ArcEntremonde.cpp) : trois matières sans éclairage, visibles des deux côtés. (nom, texte, entrées, réglages, couleurs)
ENTREMONDE = (
    ("M_EntreNuit", "entre_nuit.hlsl", ("P",), (("Temps", 0.0), ("Force", 1.0)), ()),
    ("M_EntreSpirale", "entre_spirale.hlsl", ("U",), (("Temps", 0.0), ("Force", 1.0)), ()),
    ("M_EntreCiel", "entre_ciel.hlsl", ("P",), (("Part", 0.0), ("Force", 1.0)), ("Couleur", "Couleur2")),
)


def creer_entremonde(nom, fichier, places, reglages, couleurs):
    chemin = RACINE + "/" + nom
    if EAL.does_asset_exist(chemin):
        mat = EAL.load_asset(chemin)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = OUTILS.create_asset(nom, RACINE, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("used_with_instanced_static_meshes", True)

    def lier(a, sortie, b, entree):
        if not MEL.connect_material_expressions(a, sortie, b, entree):
            raise RuntimeError("%s : liaison vers %s.%s" % (nom, b.get_name(), entree))

    entrees = {}
    if "P" in places:
        monde = MEL.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -1100, 0)
        entrees["P"] = MEL.create_material_expression(mat, unreal.MaterialExpressionTruncateLWC, -850, 0)
        lier(monde, "", entrees["P"], "")
    if "U" in places:
        entrees["U"] = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -850, 0)
    for i, (n, valeur) in enumerate(reglages):
        entrees[n] = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -850, 150 + 100 * i)
        entrees[n].set_editor_property("parameter_name", n)
        entrees[n].set_editor_property("default_value", valeur)
    for i, n in enumerate(couleurs):
        entrees[n] = MEL.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -850, 400 + 200 * i)
        entrees[n].set_editor_property("parameter_name", n)
        entrees[n].set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    code = MEL.create_material_expression(mat, unreal.MaterialExpressionCustom, -450, 0)
    code.set_editor_property("code", lire_hlsl(fichier))
    code.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    liste = []
    for n in entrees:
        e = unreal.CustomInput()
        e.set_editor_property("input_name", n)
        liste.append(e)
    code.set_editor_property("inputs", liste)
    for n, e in entrees.items():
        lier(e, "", code, n)
    if not MEL.connect_material_property(code, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError(nom + " : sortie")
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)


# Un rond ouvert dans un bâtiment, autour de quelqu'un qu'il cache. Rond0 à Rond3 : où il est, et le rayon de l'ouverture (cm, à sa distance de l'œil).
# V : 0 dans le rond (découpé), 1 sur son bord clair, 2 ailleurs. Voir UArcOuest::Pierce.
ROND = """
float V = 2.0;
float4 R[4] = { A, B, C, D };
for (int i = 0; i < 4; ++i)
{
    if (R[i].w < 1.0) continue;
    float3 To = R[i].xyz - Eye, W = P - Eye;
    float L = max(length(To), 1.0), Along = dot(W, To) / L;
    if (Along < 1.0 || Along > L - 40.0) continue;
    float Out = length(W - To / L * Along) * L / Along;
    if (Out < R[i].w) V = 0.0;
    else if (Out < R[i].w + 10.0) V = min(V, 1.0);
}
return V;
"""


def creer_materiau_fenetre(empreinte):
    """M_ArgileBD, avec des ronds découpés. Seulement sur un bâtiment qui cache quelqu'un : une matière découpée coûte plus cher."""
    mat = base.creer_materiau(None, "M_ArgileFenetre", empreinte, RACINE)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("opacity_mask_clip_value", 0.5)

    def noeud(classe, x, y, **props):
        n = MEL.create_material_expression(mat, classe, x, y)
        for k, v in props.items():
            n.set_editor_property(k, v)
        return n

    def lier(a, sortie, b, entree):
        if not MEL.connect_material_expressions(a, sortie, b, entree):
            raise RuntimeError("M_ArgileFenetre : %s -> %s.%s" % (a.get_name(), b.get_name(), entree))

    def calcul(texte, genre, entrees, x, y):
        n = noeud(unreal.MaterialExpressionCustom, x, y, code=texte, output_type=genre)
        liste = []
        for nom in entrees:
            e = unreal.CustomInput()
            e.set_editor_property("input_name", nom)
            liste.append(e)
        n.set_editor_property("inputs", liste)
        for nom, (a, sortie) in entrees.items():
            lier(a, sortie, n, nom)
        return n

    court = {}
    for nom, classe, y in (("P", unreal.MaterialExpressionWorldPosition, 1500), ("Eye", unreal.MaterialExpressionCameraPositionWS, 1650)):
        court[nom] = noeud(unreal.MaterialExpressionTruncateLWC, -1200, y)
        lier(noeud(classe, -1400, y), "", court[nom], "")
    entrees = {nom: (n, "") for nom, n in court.items()}
    for i, nom in enumerate("ABCD"):
        rond = noeud(unreal.MaterialExpressionVectorParameter, -1400, 1800 + 150 * i, parameter_name="Rond%d" % i, default_value=unreal.LinearColor(0, 0, 0, 0))
        joint = noeud(unreal.MaterialExpressionAppendVector, -1200, 1800 + 150 * i)
        lier(rond, "", joint, "A")  # RVB, puis A : la sortie par défaut n'a que trois nombres
        lier(rond, "A", joint, "B")
        entrees[nom] = (joint, "")
    ou = calcul(ROND, unreal.CustomMaterialOutputType.CMOT_FLOAT1, entrees, -850, 1700)
    trou = calcul("return step(0.5, V);", unreal.CustomMaterialOutputType.CMOT_FLOAT1, {"V": (ou, "")}, -600, 1700)
    plein = noeud(unreal.MaterialExpressionConstant, -600, 1850, r=1.0)
    ombre = noeud(unreal.MaterialExpressionShadowReplace, -400, 1700)  # l'ombre du bâtiment reste entière
    lier(trou, "", ombre, "Default")
    lier(plein, "", ombre, "Shadow")
    if not MEL.connect_material_property(ombre, "", unreal.MaterialProperty.MP_OPACITY_MASK):
        raise RuntimeError("M_ArgileFenetre : découpe")
    avant = MEL.get_material_property_input_node(mat, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    bord = calcul("return E + (V > 0.5 && V < 1.5 ? float3(1.0, 0.72, 0.36) : float3(0, 0, 0));", unreal.CustomMaterialOutputType.CMOT_FLOAT3, {"V": (ou, ""), "E": (avant, "")}, -400, 1500)
    if not MEL.connect_material_property(bord, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("M_ArgileFenetre : bord")
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat)


def page_blanche(noeud, lier, calcul, couleur):
    """M_EntrePage : la pâte, mais blanche tant que la couleur n'est pas arrivée. Paramètres : Rayon (mètres), Centre, Blanc."""
    monde = noeud(unreal.MaterialExpressionWorldPosition, -1700, 900)
    court = noeud(unreal.MaterialExpressionTruncateLWC, -1500, 900)
    lier(monde, "", court, "")
    centre = noeud(unreal.MaterialExpressionVectorParameter, -1500, 1050)
    centre.set_editor_property("parameter_name", "Centre")
    centre.set_editor_property("default_value", unreal.LinearColor(0, 0, 0, 0))
    rayon = noeud(unreal.MaterialExpressionScalarParameter, -1500, 1250)
    rayon.set_editor_property("parameter_name", "Rayon")
    rayon.set_editor_property("default_value", 0.0)
    ici = calcul(lire_hlsl("entre_page.hlsl"), {"P": (court, ""), "Centre": (centre, ""), "Rayon": (rayon, "")}, -1200, 950)
    blanc = noeud(unreal.MaterialExpressionVectorParameter, -1200, 1150)
    blanc.set_editor_property("parameter_name", "Blanc")
    blanc.set_editor_property("default_value", unreal.LinearColor(0.905, 0.855, 0.76, 1))
    choix = noeud(unreal.MaterialExpressionLinearInterpolate, -550, 100)
    lier(blanc, "", choix, "A")
    lier(couleur, "", choix, "B")
    lier(ici, "", choix, "Alpha")
    return choix


MATIERES = ("T_Empreinte", "M_ArgileBD", "M_DesertBD", "M_Encre", "M_ArgileFxBD", "M_ArgileFenetre", "M_EntrePage") + tuple(e[0] for e in ENTREMONDE)


def creer_matieres(refaire):
    """Crée les matières qui manquent ; avec refaire, reprend aussi celles qui existent."""
    def voulu(nom):
        return refaire or not EAL.does_asset_exist(RACINE + "/" + nom)

    empreinte = importer_empreinte() if voulu("T_Empreinte") else EAL.load_asset(RACINE + "/T_Empreinte")
    if voulu("M_ArgileBD"):
        base.creer_materiau(None, "M_ArgileBD", empreinte, RACINE)
    if voulu("M_DesertBD"):
        base.creer_materiau_desert(None, "M_DesertBD", empreinte, RACINE)
    if voulu("M_ArgileFenetre"):
        creer_materiau_fenetre(empreinte)
    if voulu("M_Encre"):
        creer_encre()
    if voulu("M_EntrePage"):
        base.creer_materiau(None, "M_EntrePage", empreinte, RACINE, page_blanche)
    for e in ENTREMONDE:
        if voulu(e[0]):
            creer_entremonde(*e)
    if voulu("M_ArgileFxBD"):  # les sorts : même pâte, sans grain et presque sans marbrures
        masques = EAL.load_asset(effets.RACINE + "/T_ArgileFx_C") or effets.importer_texture("argile_fx_c.png", "T_ArgileFx_C", False)
        fx = effets.creer_materiau(None, masques, "M_ArgileFxBD", RACINE)
        MEL.recompile_material(fx)  # importer_effets.py ne le fait pas (il tourne sans carte graphique) ; ici il le faut, sinon l'ancien calcul peut rester
        EAL.save_loaded_asset(fx)


def principal():
    seul = os.environ.get("ARC_SEUL")
    fichiers = restyler(seul.split(",") if seul else None)  # d'abord : c'est ce qui peut manquer sur un autre PC
    # Quand ARC_SEUL nomme des modèles, on garde les matières qui existent : une matière refaite pour rien peut s'abîmer (cristaux de glace et flaque noirs).
    refaire = not seul or seul == "aucun"
    if refaire or not all(EAL.does_asset_exist(RACINE + "/" + n) for n in MATIERES):
        creer_matieres(refaire)
    mat = EAL.load_asset(RACINE + "/M_ArgileBD")
    for f in fichiers:
        base.importer_perso(f, mat, RACINE)
    # les matières s'enregistrent elles-mêmes ; avec ARC_SEUL, seuls les modèles nommés sont réécrits
    for d in [RACINE] if refaire else [RACINE + "/" + os.path.splitext(os.path.basename(f))[0] for f in fichiers]:
        EAL.save_directory(d, only_if_is_dirty=False, recursive=True)
    unreal.log("ARC BD termine : %d modeles" % len(fichiers))


try:
    principal()
except Exception as ex:
    unreal.log_error("ARC BD echoue : %s" % ex)
    raise
