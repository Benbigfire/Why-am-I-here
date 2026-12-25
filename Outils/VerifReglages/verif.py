#!/usr/bin/env python3
"""Vérifie, sans Unreal, que les pages de réglages (ArcReglages) partent des mêmes valeurs que le jeu.

Compile ArcReglages.cpp avec g++ et quelques fausses déclarations d'Unreal, retient chaque variable du jeu qu'il écrit,
appelle AppliquerTout(), puis compare. Lancer : python3 verif.py
Ne vérifie ni les macros d'Unreal ni ce qui est réservé à l'éditeur (journal, remise à zéro) : cela se compile et s'essaie sur le PC.
"""
import pathlib, re, shutil, subprocess, sys, tempfile

ICI = pathlib.Path(__file__).resolve().parent
SOURCE = ICI.parents[1] / "Source" / "Arcanes"

FAUX = r'''
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
using uint8 = std::uint8_t; using int32 = std::int32_t; using TCHAR = char;
#define TEXT(X) X
#define UENUM(...)
#define USTRUCT(...)
#define UCLASS(...)
#define UPROPERTY(...)
#define UMETA(...)
#define GENERATED_BODY()
#define WITH_EDITOR 0
#define ARCANES_API
struct FMath { template <class T> static T Max(T A, T B) { return A > B ? A : B; } };
struct FString : std::string { using std::string::string; };
using FName = FString;
template <class T> struct TArray : std::vector<T> { using std::vector<T>::vector; };
struct FLinearColor { float R, G, B, A; FLinearColor(float r, float g, float b, float a = 1.f) : R(r), G(g), B(b), A(a) {} };
struct UDeveloperSettings { virtual ~UDeveloperSettings() {} virtual FName GetContainerName() const = 0; virtual FName GetCategoryName() const = 0; };
template <class T> T* GetMutableDefault() { static T D; return &D; }
'''

MONSTRE = r'''
#pragma once
#include "CoreMinimal.h"
enum class EArcMonsterKind : uint8 { Gobelin, Squelette, Armure, Follet, Mutant, Anguille, Ogre };
inline float Especes[7][3];
struct AArcMonster { static void Regler(EArcMonsterKind K, float H, float S, float D) { auto& E = Especes[int(K)]; E[0] = H; E[1] = S; E[2] = D; } };
'''


def main():
    code = (SOURCE / "ArcReglages.cpp").read_text(encoding="utf-8-sig")
    cibles = re.findall(r"^\t((?:Arc\w+|Matriarche|Mica|Forgeron|Lave|Toile|Peintre|Vorgath)::[\w.\[\]:]+) = ", code, re.M)
    cibles = [c for c in cibles if "Etage]" not in c and not c.startswith("ArcMAnim")]
    cibles += ["ArcBalance::%s[%d]" % (n, i) for n in ("Lives", "Might", "BossArmor") for i in (0, 1, 2, 4)]
    cibles += ["%s[%d]" % (c, i) for c in re.findall(r"Copier\(\w+, (ArcLumiere::[^)]+)\)", code) for i in range(3)]
    if len(cibles) < 250:
        sys.exit("trop peu de réglages trouvés : le format d'ArcReglages.cpp a changé")

    # les espèces, lues dans BuildDefs
    texte = (SOURCE / "ArcMonster.cpp").read_text(encoding="utf-8-sig")
    especes = []
    for nom in ("Gobelin", "Squelette", "Armure", "Follet", "Mutant", "Anguille", "Ogre"):
        bloc = texte[texte.index("D[int32(EArcMonsterKind::%s)]" % nom):]
        especes.append([float(re.search(r"\.%s = ([\d.]+)" % c, bloc).group(1)) for c in ("Health", "Speed", "Damage")])

    essai = ['#include "ArcReglages.h"', '#include "ArcMonster.h"', "#include <cstdio>"]
    essai += ['#include "%s"' % h for h in ("ArcBossCore.h", "ArcChampionCore.h", "ArcChocCore.h", "ArcForgeCore.h", "ArcJeuCore.h", "ArcShopCore.h", "ArcVorgathCore.h")]
    essai.append("struct FVal { const char* Nom; double V; };")
    essai.append("static std::vector<FVal> Lire() { return {")
    essai += ['\t{ "%s", double(%s) },' % (c, c) for c in cibles]
    essai.append("}; }\nstatic const float Voulu[7][3] = { %s };" % ", ".join("{ %s }" % ", ".join("%gf" % x if "." in "%g" % x else "%g.f" % x for x in e) for e in especes))
    essai.append(r'''
int main()
{
	const auto Avant = Lire();
	UArcReglages::AppliquerTout();
	const auto Apres = Lire();
	int Faux = 0;
	for (size_t i = 0; i < Avant.size(); ++i)
		if (std::fabs(Avant[i].V - Apres[i].V) > 1e-5 * std::fmax(1.0, std::fabs(Avant[i].V))) { std::printf("%s : %g dans le jeu, %g dans les réglages\n", Avant[i].Nom, Avant[i].V, Apres[i].V); ++Faux; }
	for (int k = 0; k < 7; ++k) for (int c = 0; c < 3; ++c)
		if (Voulu[k][c] != Especes[k][c]) { std::printf("espèce %d, valeur %d : %g dans le jeu, %g dans les réglages\n", k, c, Voulu[k][c], Especes[k][c]); ++Faux; }
	for (int A = 1; A < ArcMAnim::NbActs; ++A)
	{
		const auto& G = ArcMAnim::Gestures[A];
		if ((int(G.Played) != A && int(G.Played) != 0) || G.Style.Reach != 1.f || G.Style.Back != 1.f || G.Style.Face != -1 || !G.Style.Keys.empty()) { std::printf("geste %d modifié\n", A); ++Faux; }
	}
	// les bulles d'aide des salles annoncent le nombre d'ennemis d'aujourd'hui
	const int Annonce[20] = { @SALLES@ };
	for (int i = 0; i < 20; ++i) if (ArcJeu::FoeCount(i / 4 * 5 + i % 4 + 1, 1) != Annonce[i]) { std::printf("étage %d, salle %d : la bulle annonce %d ennemis, il en vient %d\n", i / 4 + 1, i % 4 + 1, Annonce[i], ArcJeu::FoeCount(i / 4 * 5 + i % 4 + 1, 1)); ++Faux; }

	// et un changement passe bien
	auto* B = GetMutableDefault<UArcReglagesMicacael>();
	B->Vie = 1000.f; B->Resistance = 50.f; B->Rythme = 200.f; B->Coups = 5;
	auto* J = GetMutableDefault<UArcReglagesJeu>();
	J->EgoutsSalle1 = 12;
	auto* A = GetMutableDefault<UArcReglagesAnimations>();
	A->MicaCri.Joue = EArcMonsterAct::MicaEcrase;
	A->MicaPoingG.Joue = EArcMonsterAct::ForgePied; // pas à lui : ignoré
	UArcReglages::AppliquerTout();
	if (ArcBalance::Lives[1] != 1000.f || ArcBalance::BossArmor[1] != 0.5f || std::fabs(Mica::PunchWarn - 0.325f) > 1e-6f || Mica::Punches != 5) { std::puts("Micacaël ne suit pas ses réglages"); ++Faux; }
	if (ArcJeu::FoeCount(1, 1) != 12 || ArcJeu::FoeCount(2, 1) != 5 || ArcJeu::FoeCount(1, 3) <= 12) { std::puts("le nombre d'ennemis par salle ne suit pas"); ++Faux; }
	if (ArcMAnim::Gestures[int(EArcMonsterAct::MicaCri)].Played != ArcMAnim::EAct::MicaEcrase || ArcMAnim::Gestures[int(EArcMonsterAct::MicaPoingG)].Played != ArcMAnim::EAct::MicaPoingG) { std::puts("le choix des gestes ne suit pas"); ++Faux; }
	std::printf("%zu valeurs comparées, %d écart(s)\n", Avant.size() + 21, Faux);
	return Faux ? 1 : 0;
}'''.replace("@SALLES@", ", ".join(re.findall(r"le jeu décide, et il en met (\d+)\.", (SOURCE / "ArcReglages.h").read_text(encoding="utf-8-sig")))))

    with tempfile.TemporaryDirectory() as d:
        d = pathlib.Path(d)
        (d / "Engine").mkdir()
        (d / "CoreMinimal.h").write_text(FAUX, encoding="utf-8")
        (d / "Engine" / "DeveloperSettings.h").write_text('#pragma once\n#include "CoreMinimal.h"\n')
        (d / "ArcMonster.h").write_text(MONSTRE)
        for g in ("ArcReglages", "ArcGestes"):
            (d / (g + ".generated.h")).write_text("")
        for f in list(SOURCE.glob("*Core.h")) + [SOURCE / x for x in ("ArcReglages.h", "ArcReglages.cpp", "ArcGestes.h", "ArcMonsterAnimCore.cpp", "ArcHeroPose.h")]:
            shutil.copy(f, d / f.name)
        (d / "essai.cpp").write_text("\n".join(essai), encoding="utf-8")
        subprocess.run(["g++", "-std=c++17", "-O1", "-Wall", "-Wno-unused-function", "-I", str(d), "-o", str(d / "essai"), str(d / "essai.cpp"), str(d / "ArcReglages.cpp"), str(d / "ArcMonsterAnimCore.cpp")], check=True)
        sys.exit(subprocess.run([str(d / "essai")]).returncode)


main()
