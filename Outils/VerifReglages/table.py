#!/usr/bin/env python3
"""Écrit la table des réglages des boss que montre le jeu (menu « Régler les boss »), à partir des pages d'ArcReglages.h.

Le jeu empaqueté ne garde ni les noms affichés ni les bulles d'aide d'Unreal : cette table les lui donne.
Lancer après tout réglage de boss ajouté, renommé ou changé : python3 Outils/VerifReglages/table.py
"""
import pathlib, re

SOURCE = pathlib.Path(__file__).resolve().parents[2] / "Source" / "Arcanes"
FICHIER = SOURCE / "ArcReglagesTable.inl"
PAGES = ("TousBoss", "Matriarche", "Micacael", "Forgeron", "Peintre", "Vorgath")
PROP = re.compile(r'(?:/\*\* ((?:(?!\*/).)*) \*/\s*)?UPROPERTY\(EditAnywhere, config, Category = "([^"]*)", meta = \(DisplayName = "([^"]*)", '
                  r'ClampMin = "([^"]*)", ClampMax = "([^"]*)"(?:, ForceUnits = "([^"]*)")?\)\)\s*(float|int32) (\w+) = ([-\d.]+)f?;')


def props(classe, h):
    m = re.search(r"class ARCANES_API %s : public (\w+)\n\{(.*?)\n\};" % classe, h, re.S)
    ici = [list(p) for p in PROP.findall(m.group(2))]
    return m.group(1), ici


def nombre(x):
    s = "%.7g" % float(x)
    return s + ("f" if "." in s else ".f")


def table():
    h = (SOURCE / "ArcReglages.h").read_text(encoding="utf-8-sig")
    cpp = (SOURCE / "ArcReglages.cpp").read_text(encoding="utf-8-sig")
    commun = props("UArcReglagesBoss", h)[1]
    assert len(commun) == 4, "vie, résistance, force, rythme"
    lignes = []
    for n, page in enumerate(PAGES):
        base, ici = props("UArcReglages" + page, h)
        if base == "UArcReglagesBoss":
            corps = re.search(r"UArcReglages%s::UArcReglages%s\(\)\n\{(.*?)\n\}" % (page, page), cpp, re.S).group(1)
            depart = dict(re.findall(r"\t(\w+) = ([\d.]+)f;", corps))
            ici = [p[:8] + [depart.get(p[7], p[8])] for p in commun] + ici
        for aide, section, nom, mini, maxi, unite, genre, ident, valeur in ici:
            aide = re.sub(r"\s*Valeur de départ : [^.]*\.$", "", aide.strip())
            lignes.append('{ %d, TEXT("%s"), TEXT("%s"), TEXT("%s"), TEXT("%s"), %s, %s, %s, TEXT("%s"), %s },' % (
                n, ident, re.sub(r"^\d+\. ", "", section), nom, aide, nombre(valeur), nombre(mini), nombre(maxi), unite, "true" if genre == "int32" else "false"))
    return "// Écrit par Outils/VerifReglages/table.py à partir d'ArcReglages.h : ne pas modifier à la main.\n" + "\n".join(lignes) + "\n"


if __name__ == "__main__":
    t = table()
    FICHIER.write_text(t, encoding="utf-8")
    print(t.count("\n") - 1, "réglages")
