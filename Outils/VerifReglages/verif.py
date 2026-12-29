#!/usr/bin/env python3
"""Vérifie, sans Unreal, que les pages de réglages (ArcReglages) partent des mêmes valeurs que le jeu.

Compile ArcReglages.cpp avec g++ et quelques fausses déclarations d'Unreal, retient chaque variable du jeu qu'il écrit,
appelle AppliquerTout(), puis compare. Vérifie aussi la page « Régler les boss » du jeu
(ArcReglagesEnJeu) : sa table à jour, ses crans, ce qu'elle garde d'une partie à l'autre. Lancer : python3 verif.py
Ne vérifie ni les macros d'Unreal ni ce qui est réservé à l'éditeur (journal, remise à zéro) : cela se compile et s'essaie sur le PC.
"""
import pathlib, re, shutil, subprocess, sys, tempfile

import table

ICI = pathlib.Path(__file__).resolve().parent
SOURCE = ICI.parents[1] / "Source" / "Arcanes"

FAUX = r'''
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <type_traits>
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
struct FMath
{
	template <class T> static T Max(T A, T B) { return A > B ? A : B; }
	template <class T> static T Clamp(T V, T A, T B) { return V < A ? A : V > B ? B : V; }
	static float Abs(float V) { return std::fabs(V); }
	static float FloorToFloat(float V) { return std::floor(V); }
	static float CeilToFloat(float V) { return std::ceil(V); }
	static double RoundToDouble(double V) { return std::floor(V + 0.5); }
	static int32 RoundToInt32(float V) { return int32(std::floor(V + 0.5f)); }
	static bool IsNearlyEqual(float A, float B, float E) { return std::fabs(A - B) <= E; }
};
struct FString : std::string
{
	using std::string::string;
	FString() {}
	FString(const std::string& S) : std::string(S) {}
	const char* operator*() const { return c_str(); }
	bool IsEmpty() const { return empty(); }
	int32 Len() const { return int32(size()); }
	bool Contains(const char* S) const { return find(S) != npos; }
	void InsertAt(int32 At, char C) { insert(size_t(At), 1, C); }
	FString Replace(const char* A, const char* B) const { FString R = *this; const size_t i = R.find(A); if (i != npos) R.replace(i, std::string(A).size(), B); return R; }
	static FString SanitizeFloat(double V, int32) { char B[64]; std::snprintf(B, 64, "%.6f", V); std::string S = B; while (S.back() == '0') S.pop_back(); if (S.back() == '.') S.pop_back(); return S; }
	template <class... A> static FString Printf(const char* F, A... X) { char B[4096]; std::snprintf(B, 4096, F, X...); return FString(B); }
	template <class T> int32 ParseIntoArrayWS(T& Out) const { size_t i = 0; while ((i = find_first_not_of(' ', i)) != npos) { const size_t j = std::min(find(' ', i), size()); Out.Add(FString(substr(i, j - i))); i = j; } return Out.Num(); }
};
inline FString operator+(const FString& A, const char* B) { return FString(std::string(A) + B); }
inline FString operator+(const char* A, const FString& B) { return FString(A + std::string(B)); }
inline FString operator+(const FString& A, const FString& B) { return FString(std::string(A) + std::string(B)); }
struct FCString { static float Atof(const char* S) { return float(std::atof(S)); } };
using FName = FString;
template <class T> struct TArray : std::vector<T>
{
	using std::vector<T>::vector;
	int32 Num() const { return int32(this->size()); }
	void Add(const T& V) { this->push_back(V); }
	void AddUnique(const T& V) { if (std::find(this->begin(), this->end(), V) == this->end()) Add(V); }
	void Reset() { this->clear(); }
	void Reserve(int32 N) { this->reserve(size_t(N)); }
	bool IsValidIndex(int32 i) const { return i >= 0 && i < Num(); }
};
// les propriétés d'Unreal, retrouvées par leur nom : essai.cpp remplit Proprietes
struct FProperty { float* F = nullptr; int32* N = nullptr; };
struct FFloatProperty : FProperty { float GetPropertyValue_InContainer(const void*) const { return *F; } void SetPropertyValue_InContainer(void*, float V) const { *F = V; } };
struct FIntProperty : FProperty { int32 GetPropertyValue_InContainer(const void*) const { return *N; } void SetPropertyValue_InContainer(void*, int32 V) const { *N = V; } };
template <class T> const T* CastField(const FProperty* P) { return P && (std::is_same<T, FFloatProperty>::value ? P->F != nullptr : P->N != nullptr) ? static_cast<const T*>(P) : nullptr; }
inline std::map<std::pair<const void*, std::string>, FProperty> Proprietes;
struct UClass { const void* De; const FProperty* FindPropertyByName(const FName& N) const { auto It = Proprietes.find({ De, N }); return It == Proprietes.end() ? nullptr : &It->second; } FString GetPathName() const { return "/Script/Arcanes.Page"; } };
// les options du joueur
struct FConfig
{
	std::map<std::string, std::string> M;
	bool GetString(const char*, const char* K, FString& V, const FString&) { auto It = M.find(K); if (It == M.end()) return false; V = FString(It->second); return true; }
	void SetString(const char*, const char* K, const char* V, const FString&) { M[K] = V; }
	void RemoveKey(const char*, const char* K, const FString&) { M.erase(K); }
	void Flush(bool, const FString&) {}
};
inline FConfig Options; inline FConfig* GConfig = &Options; inline FString GGameUserSettingsIni;
struct FDateTime { static FDateTime Now() { return {}; } FString ToString(const char*) const { return "date"; } };
struct FPaths { struct FDossier {}; static FDossier ProjectSavedDir() { return {}; } };
inline FString operator/(FPaths::FDossier, const char* F) { return F; }
inline FString Ecrit;
struct FFileHelper { enum class EEncodingOptions { ForceUTF8 }; static bool SaveStringToFile(const FString& S, const char*, EEncodingOptions) { Ecrit = S; return true; } };
struct FLinearColor { float R, G, B, A; FLinearColor(float r, float g, float b, float a = 1.f) : R(r), G(g), B(b), A(a) {} };
struct UDeveloperSettings { UClass Classe{ this }; const UClass* GetClass() const { return &Classe; } virtual ~UDeveloperSettings() {} virtual FName GetContainerName() const = 0; virtual FName GetCategoryName() const = 0; };
template <class T> T* GetMutableDefault() { static T D; return &D; }
'''

MONSTRE = r'''
#pragma once
#include "CoreMinimal.h"
enum class EArcMonsterKind : uint8 { Gobelin, Squelette, Armure, Follet, Mutant, Anguille, Ogre };
inline float Especes[7][3];
struct AArcMonster { static void Regler(EArcMonsterKind K, float H, float S, float D) { auto& E = Especes[int(K)]; E[0] = H; E[1] = S; E[2] = D; } };
'''


# la page « Régler les boss », dans les conditions du jeu empaqueté (Steam Deck)
EN_JEU = r'''
static int PageDuJeu()
{
	using namespace ArcBossPage;
	int Faux = 0;
	auto Dis = [&Faux](bool bOk, const char* Quoi) { if (!bOk) { std::printf("page du jeu : %s\n", Quoi); ++Faux; } };
	auto Ligne = [](int Page, const char* Id) { for (int i = 0; i < Lignes().Num(); ++i) if (Lignes()[i].Page == Page && std::string(Lignes()[i].Id) == Id) return i; std::printf("%s absent\n", Id); std::exit(1); };
	for (int i = 0; i < Lignes().Num(); ++i)
	{
		const FLigne& L = Lignes()[i];
		if (!Propriete(L)) { std::printf("%s introuvable\n", L.Id); ++Faux; continue; }
		if (EstChange(i)) { std::printf("%s part de %g, la table dit %g\n", L.Nom, Lire(i), L.Depart); ++Faux; }
		// un cran dans chaque sens bouge et reste dans les bornes ; en allant loin on arrive au bout
		const float Haut = Suivante(i, 1), Bas = Suivante(i, -1);
		if ((Haut <= L.Depart && L.Depart < L.Max) || (Bas >= L.Depart && L.Depart > L.Min) || Haut > L.Max || Bas < L.Min) { std::printf("%s : crans %g et %g autour de %g\n", L.Nom, Bas, Haut, L.Depart); ++Faux; }
		if (L.Depart > 0.f && !L.bEntier && L.Depart < L.Max && Haut - L.Depart > 0.35f * L.Depart) { std::printf("%s : cran trop grand, %g puis %g\n", L.Nom, L.Depart, Haut); ++Faux; }
	}
	const int Vie = Ligne(2, "Vie"), Coups = Ligne(2, "Coups"), Alerte = Ligne(5, "Rythme");
	Dis(Affiche(Vie, 8400.f) == "8 400" && Affiche(Vie, 1250000.f) == "1 250 000" && Affiche(Vie, 950.f) == "950", "écriture des grands nombres");
	Dis(Affiche(Alerte, 105.f) == "105 %", "unité");
	Charger();
	const int Version = ArcBalance::BossVersion;
	Ecrire(Vie, 12000.f); Ecrire(Coups, 4.f);
	Dis(ArcBalance::Lives[1] == 12000.f && Mica::Punches == 4 && ArcBalance::BossVersion > Version, "le jeu ne suit pas");
	Garder();
	Dis(Options.M.size() == 2 && Ecrit.Contains("Vie=12000") && Ecrit.Contains("Coups=4"), "changements pas gardés");
	// chez un ami, puis de retour
	TArray<float> Ami = Toutes(); Ami[Vie] = 500.f;
	Recevoir(Ami); Dis(ArcBalance::Lives[1] == 500.f, "valeurs de l'hôte"); Garder();
	Rendre(); Dis(ArcBalance::Lives[1] == 12000.f && Options.M.size() == 2, "ses valeurs au retour");
	// jeu relancé : on repart des valeurs livrées, puis on relit les siennes
	const auto Gardees = Options.M;
	Ecrire(Vie, Lignes()[Vie].Depart); Ecrire(Coups, Lignes()[Coups].Depart); Garder();
	Dis(Options.M.empty(), "retour au départ encore noté");
	Options.M = Gardees; Livrees.Reset();
	UArcReglages::AppliquerTout();
	Dis(ArcBalance::Lives[1] == 12000.f && Mica::Punches == 4, "changements perdus au redémarrage");
	// nouvelle version, qui livre une autre vie : la nouvelle l'emporte, les coups restent à lui
	Poser(Vie, 9000.f); Poser(Coups, Lignes()[Coups].Depart); Livrees.Reset();
	UArcReglages::AppliquerTout();
	Dis(ArcBalance::Lives[1] == 9000.f && Mica::Punches == 4, "mise à jour du jeu");
	Ecrire(Vie, Lignes()[Vie].Depart); Ecrire(Coups, Lignes()[Coups].Depart);
	std::printf("page du jeu : %d réglages, %d erreur(s)\n", Lignes().Num(), Faux);
	return Faux;
}
'''


def main():
    if table.FICHIER.read_text(encoding="utf-8") != table.table():
        sys.exit("ArcReglagesTable.inl n'est plus à jour : lancer python3 Outils/VerifReglages/table.py")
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
    essai += ['#include "%s"' % h for h in ("ArcBossCore.h", "ArcChampionCore.h", "ArcChocCore.h", "ArcDynamiteCore.h", "ArcRideCore.h", "ArcForgeCore.h", "ArcJeuCore.h", "ArcShopCore.h", "ArcVorgathCore.h")]
    essai.append("struct FVal { const char* Nom; double V; };")
    essai.append("static std::vector<FVal> Lire() { return {")
    essai += ['\t{ "%s", double(%s) },' % (c, c) for c in cibles]
    essai.append("}; }\nstatic const float Voulu[7][3] = { %s };" % ", ".join("{ %s }" % ", ".join("%gf" % x if "." in "%g" % x else "%g.f" % x for x in e) for e in especes))
    essai.append('#include "ArcReglagesEnJeu.cpp"')
    essai.append(EN_JEU)
    essai.append("static void Retrouver()\n{")
    for n, page in enumerate(table.PAGES):
        essai.append("\tauto* P%d = GetMutableDefault<UArcReglages%s>();" % (n, page))
    for n, ident, entier in re.findall(r'^\{ (\d), TEXT\("(\w+)"\).* (true|false) \},$', table.table(), re.M):
        essai.append('\tProprietes[{ P%s, "%s" }].%s = &P%s->%s;' % (n, ident, "N" if entier == "true" else "F", n, ident))
    essai.append("}")
    essai.append(r'''
int main()
{
	Retrouver();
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

	Faux += PageDuJeu();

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
        (d / "Misc").mkdir()
        (d / "UObject").mkdir()
        for g in ("Misc/ConfigCacheIni", "Misc/DateTime", "Misc/FileHelper", "Misc/Paths", "UObject/UnrealType"):
            (d / (g + ".h")).write_text("")
        for g in ("ArcReglages", "ArcGestes"):
            (d / (g + ".generated.h")).write_text("")
        for f in list(SOURCE.glob("*Core.h")) + [SOURCE / x for x in ("ArcReglages.h", "ArcReglages.cpp", "ArcReglagesEnJeu.h", "ArcReglagesEnJeu.cpp", "ArcReglagesTable.inl", "ArcGestes.h", "ArcMonsterAnimCore.cpp", "ArcHeroPose.h")]:
            shutil.copy(f, d / f.name)
        (d / "essai.cpp").write_text("\n".join(essai), encoding="utf-8")
        subprocess.run(["g++", "-std=c++17", "-O1", "-Wall", "-Wno-unused-function", "-Wno-format-security", "-I", str(d), "-o", str(d / "essai"), str(d / "essai.cpp"), str(d / "ArcReglages.cpp"), str(d / "ArcMonsterAnimCore.cpp")], check=True)
        sys.exit(subprocess.run([str(d / "essai")]).returncode)


main()
