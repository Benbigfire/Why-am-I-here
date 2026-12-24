# Aperçu du butin et du coffre, sans Unreal

    pip install bpy pillow
    g++ -std=c++17 -I../../Source/Arcanes poses.cpp -o poses
    ./poses 16 0.8 5 > poses.txt                       # images par seconde, ouverture, durée (gestes de ArcCoffreCore.h)
    python apercu.py planche objets.png                # les 14 objets et leur étiquette
    python apercu.py film images poses.txt 0.8 0 1     # le coffre qui s'ouvre ; « 0 2 » et « 1 2 » : une image sur deux chacun

    g++ -std=c++17 -I../../Source/Arcanes essai_place.cpp -o essai && ./essai     # l'étiquette ne cache ni héros ni coffre

Les textes sont recopiés de `ArcAbilities.cpp` (BuildItems) : les changer aux deux endroits. La mise en page suit `ArcHUDButin.cpp`.

Modèles : `Art/source/butin.py`, puis `python Art/generer_pivots.py`. Import dans Unreal, avec `UnrealEditor.exe Arcanes.uproject -ExecutePythonScript="<chemin>/Art/importer_unreal.py" -RenderOffscreen -unattended` (avec `-run=pythonscript`, il s'arrête sans rien importer) :

    ARC_SEUL="butin_lame_orage,butin_eclat_nord,butin_lame_venin,butin_eventail_cimes,butin_trident,butin_croc_vorgath,butin_cuirasse,butin_ecailles,butin_noye,butin_robe_orage,butin_relique_tentacules,butin_relique_souffle,butin_relique_glas,butin_relique_tonnerre,butin_vie,butin_essence,butin_socle,coffre,relais,champignons,ecume,eau,bouche,fontaine"

Dans Unreal : `vitrine.ps1 -Scenes coffre,butin1,butin6`. Un modèle pas importé retombe sur l'ancienne forme simple, sauf le relais (sa boule seule).
