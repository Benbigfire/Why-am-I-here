# Importe les images de l'ATH : Art/ath -> /Game/Arc/ATH, Art/icones -> /Game/Arc/Icones, Art/menu -> /Game/Arc/Menu, Art/barres_boss -> /Game/Arc/Boss (tous sous-dossiers a plat).
# Usage : Outils/ath.ps1 -Importer
import glob
import os

import unreal

ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Art")
EAL = unreal.EditorAssetLibrary
OUTILS = unreal.AssetToolsHelpers.get_asset_tools()

total = 0
for dossier, racine in (("ath", "/Game/Arc/ATH"), ("icones", "/Game/Arc/Icones"), ("menu", "/Game/Arc/Menu"), ("barres_boss", "/Game/Arc/Boss")):
    images = [f for ext in ("png", "jpg") for f in glob.glob(os.path.join(ART, dossier, "**", "T_*." + ext), recursive=True)]
    for f in sorted(images):
        nom = os.path.splitext(os.path.basename(f))[0]
        t = unreal.AssetImportTask()
        t.filename = f
        t.destination_path = racine
        t.destination_name = nom
        t.automated = True
        t.replace_existing = True
        t.save = False
        OUTILS.import_asset_tasks([t])
        tex = EAL.load_asset(racine + "/" + nom)
        if not tex:
            unreal.log_error("ARCATH image refusee : " + f)
            continue
        film = nom.startswith("T_Film_")  # les petits films de l'arbre : 2 Mo en memoire au lieu de 17, jamais reduits
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT if film else unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        # une icone de 512 affichee a 90 pixels a besoin de versions reduites pour rester nette
        tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS if film else unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
        tex.set_editor_property("never_stream", True)
        tex.set_editor_property("srgb", True)
        EAL.save_loaded_asset(tex)
        total += 1
unreal.log("ARCATH %d images importees" % total)