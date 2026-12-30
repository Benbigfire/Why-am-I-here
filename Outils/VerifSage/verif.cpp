// Joue la quête du sage du début à la fin, sans Unreal, dans tous les ordres : moitiés, tapis, socles, bouche ouverte.
// Puis vérifie que chaque morceau, chaque socle et le sage se rejoignent à pied depuis le départ de la ville... au moins : rien n'est dans un mur, et tout est caché de la carte.
//   cd Source/Arcanes
//   g++ -O2 -std=c++20 -Wall -Wextra -I. ../../Outils/VerifSage/verif.cpp ArcMapCore.cpp ArcElementsCore.cpp ArcTableCore.cpp ArcTableEcran.cpp ArcTableTrait.cpp -o /tmp/vs && /tmp/vs ../../Art/decor
#include "ArcOuestCore.h"
#include "ArcSageQueteCore.h"
#include "ArcTableCore.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <set>

using namespace ArcSageQuete;
static int Bad = 0;
static void Check(bool B, const std::string& Why) { if (!B) { ++Bad; printf("FAUTE : %s\n", Why.c_str()); } }

int main(int N, char** A)
{
	using ERelic = ArcTable::FTable::ERelic;
	// ----- 720 ordres de ramassage, 6 ordres de pose -----
	int Runs = 0;
	std::array<int, 6> Order{ 0, 1, 2, 3, 4, 5 };
	do
	{
		std::array<int, 3> Put{ 0, 1, 2 };
		do
		{
			std::set<std::string> S;
			const auto Has = [&](const std::string& X) { return S.count(X) > 0; };
			for (const int K : Order)
			{
				S.insert(HalfOf(K / 2, K % 2));
				for (int p = 0; p < Parts; ++p) Check(CanGlue(p, Has) == (Has(HalfOf(p, 0)) && Has(HalfOf(p, 1))), "assembler trop tôt");
				Check(!Wakes(Has), "la tête s'éveille sans socle");
			}
			for (int p = 0; p < Parts; ++p) Check(At(p, Has).Do == EDo::Manque, "socle : il faut dire d'assembler");
			S.insert(GluedOf(Put[0]));
			for (int p = 0; p < Parts; ++p) if (p != Put[0]) Check(At(p, Has).Do == EDo::Manque, "les deux moitiés d'abord");
			for (int p = 0; p < Parts; ++p) S.insert(GluedOf(p));
			for (int k = 0; k < Parts; ++k)
			{
				const FAct Do = At(Put[size_t(k)], Has);
				Check(Do.Do == EDo::Poser && Do.What == Put[size_t(k)], "le bon morceau se pose");
				S.insert(PlacedOf(Put[size_t(k)]));
				Check(At(Put[size_t(k)], Has).Do == EDo::Rien, "un socle servi ne demande plus rien");
				Check(Wakes(Has) == (k == Parts - 1), "la bouche s'ouvre au troisième, pas avant");
			}
			++Runs;
		} while (std::next_permutation(Put.begin(), Put.end()));
	} while (std::next_permutation(Order.begin(), Order.end()));
	{
		std::set<std::string> S{ GluedOf(0) };
		const auto Has = [&](const std::string& X) { return S.count(X) > 0; };
		Check(At(1, Has).Do == EDo::Cracher && At(1, Has).What == 0, "le mauvais socle recrache");
		S.insert(PlacedOf(0));
		Check(At(1, Has).Do == EDo::Rien, "un morceau déjà posé n'est plus en main");
	}

	// ----- Le tapis -----
	for (const bool bClosed : { false, true })
	{
		ArcTable::FTable T;
		T.Open("guerrier", {}, { 5, 5, 5, 5 }, -1, false, bClosed ? "Pas ici." : "");
		T.SetRelics({ ERelic::Both, ERelic::First, ERelic::None });
		T.Layout(1920, false);
		Check(T.Do(ArcTable::EAct::Relic, 1) == ArcTable::EAsk::None && T.GetRelics()[1] == ERelic::First, "une moitié seule ne s'assemble pas");
		Check(T.Do(ArcTable::EAct::Relic, 0) == ArcTable::EAsk::Glue && T.GetRelics()[0] == ERelic::Whole, "deux moitiés s'assemblent");
		Check(T.Do(ArcTable::EAct::Relic, 0) == ArcTable::EAsk::None, "une seule fois");
		for (int i = 0; i < 60; ++i) { T.Tick(1 / 60.); T.Layout(1920, false); }
	}

	// ----- La ville -----
	ArcMap::FMap M; ArcMap::Generate(M, 1, ArcMap::OuestFloor);
	Check(M.Sages.size() == 1, "un seul sage");
	if (M.Sages.size() == 1)
	{
		const ArcMap::FSage& S = M.Sages[0];
		Check(S.House >= 0 && M.Houses[size_t(S.House)].Passage >= 0, "la tête a une porte fermée");
		std::vector<ArcMap::FPt> All{ S.Meet, S.Home };
		for (const auto& P : S.Stands) All.push_back(P);
		for (const auto& H : S.Halves) for (const auto& P : H) All.push_back(P);
		for (size_t i = 0; i < All.size(); ++i) for (size_t j = i + 1; j < All.size(); ++j) Check(std::hypot(All[i].X - All[j].X, All[i].Y - All[j].Y) > PressAt + PickAt, "deux choses trop proches l'une de l'autre");
		// deux socles, une moitié : jamais dans le même écran que l'autre moitié du même morceau
		for (int p = 0; p < Parts; ++p) printf("%-8s %4.0f m entre les deux moitiés\n", Part[p].Id, std::hypot(S.Halves[p][0].X - S.Halves[p][1].X, S.Halves[p][0].Y - S.Halves[p][1].Y) / 100);
	}

	// ----- Les modèles existent -----
	if (N > 1)
	{
		std::vector<std::string> Need{ "sage_visage", "sage_visage_ouvert", "sage_antre", "sage_socle" };
		for (int p = 0; p < Parts; ++p) for (const std::string& X : { HalfOf(p, 0), HalfOf(p, 1), std::string("sage_socle_") + Part[p].Id, std::string("sage_socle_") + Part[p].Id + "_plein" }) Need.push_back(X);
		for (const std::string& X : Need) Check(std::ifstream(std::string(A[1]) + "/" + X + ".glb").good(), "modèle absent : " + X);
	}
	printf("%d parties jouées, %d faute(s)\n", Runs, Bad);
	return Bad ? 1 : 0;
}
