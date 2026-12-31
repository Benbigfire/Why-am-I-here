# Ajoute aux modeles deja importes une version simplifiee (LOD 1), que seul l'eclairage allege (Steam Deck) affiche.
# Sur PC rien ne change : son seuil de taille est minuscule, Unreal ne la choisit jamais de lui-meme.
# A relancer apres chaque import de modeles :
#   UnrealEditor.exe Arcanes.uproject -ExecutePythonScript="<chemin>/Art/alleger.py" -RenderOffscreen -unattended
#   ARC_SEUL="pave_1,mur" pour quelques modeles.
import os

import unreal

EAL = unreal.EditorAssetLibrary
SMS = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
MINI = 200  # en dessous, il n'y a rien a gagner
SOL = ("pave_1", "pave_2", "pave_3", "pave_4", "marche")
MURS = ("mur", "mur_fenetre", "palissade")


def part(modele):
    """Part des triangles gardee."""
    if modele in SOL or modele in MURS:
        return 0.28
    return 0.42


def alleger(chemin, modele, seul):
    if modele.endswith("_loin"):  # déjà léger : c'est la version lointaine du décor du train
        return None
    if seul and modele not in seul:
        return None
    o = EAL.load_asset(chemin)
    if not isinstance(o, unreal.StaticMesh):
        return None
    avant = o.get_num_triangles(0)
    # les visages gardent toute leur finesse : c'est la qu'on lit une expression
    if avant < MINI or "visage" in o.get_name():
        return None
    options = unreal.StaticMeshReductionOptions()
    options.set_editor_property("auto_compute_lod_screen_size", False)
    options.set_editor_property("reduction_settings", [
        unreal.StaticMeshReductionSettings(percent_triangles=1.0, screen_size=1.0),
        unreal.StaticMeshReductionSettings(percent_triangles=part(modele), screen_size=0.0001)])
    if SMS.set_lods(o, options) != 2:
        raise RuntimeError("version simplifiee refusee : " + chemin)
    apres = o.get_num_triangles(1)
    if o.get_num_triangles(0) != avant:
        raise RuntimeError("le modele d'origine a change : " + chemin)
    if not EAL.save_loaded_asset(o):
        raise RuntimeError("enregistrement : " + chemin)
    unreal.log("ARCLOD %s/%s %d -> %d" % (modele, o.get_name(), avant, apres))
    return avant, apres


def principal():
    seul = os.environ.get("ARC_SEUL")
    seul = seul.split(",") if seul else None
    faits = []
    for racine in ("/Game/Arc/Modeles", "/Game/Arc/BD", "/Game/Arc/Effets"):
        for a in EAL.list_assets(racine, recursive=True, include_folder=False):
            chemin = str(a).split(".")[0]
            nom = chemin.split("/")[-1]
            if not nom.startswith("SM_"):
                continue
            # Modeles et BD : un dossier par modele ; Effets : tout au meme niveau
            r = alleger(chemin, chemin.split("/")[-2] if not racine.endswith("Effets") else nom[3:], seul)
            if r:
                faits.append(r)
    unreal.log("ARCLOD termine : %d modeles, %d -> %d triangles" % (len(faits), sum(f[0] for f in faits), sum(f[1] for f in faits)))


try:
    principal()
except Exception as ex:
    unreal.log_error("ARCLOD echoue : %s" % ex)
    raise
