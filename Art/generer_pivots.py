# Écrit Source/Arcanes/ArcModelData.inl (morceaux, parents et pivots) à partir de manifest.json.
# Usage : python Art/generer_pivots.py
import json
import os

ICI = os.path.dirname(os.path.abspath(__file__))
SORTIE = os.path.join(ICI, "..", "Source", "Arcanes", "ArcModelData.inl")

with open(os.path.join(ICI, "manifest.json"), encoding="utf-8") as f:
    fichiers = json.load(f)["fichiers"]

lignes = ["// Généré par Art/generer_pivots.py : ne pas modifier à la main.",
          "// modèle, morceau, parent, pivot relatif au parent (cm, repère du maillage importé : +Y = avant, +X = gauche)."]
for e in fichiers:
    nom = os.path.splitext(os.path.basename(e["fichier"]))[0]
    for o in e["objets"]:
        morceau = o["nom"]
        if morceau.startswith("visage_"):
            if morceau != "visage_neutre":
                continue
            morceau = "visage"  # un seul composant, dont le maillage change avec l'expression
        x, y, z = o["pivot_parent_m"]
        lignes.append('{ TEXT("%s"), TEXT("%s"), TEXT("%s"), FVector(%.2f, %.2f, %.2f) },' % (
            nom, morceau, o["parent"] or "", x * 100, -y * 100, z * 100))

with open(SORTIE, "w", encoding="utf-8", newline="\n") as f:
    f.write("\n".join(lignes) + "\n")
print("%d morceaux" % (len(lignes) - 2))
