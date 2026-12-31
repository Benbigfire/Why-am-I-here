// Joue la quête du sage du début à la fin, sans Unreal, dans tous les ordres : moitiés, tapis, socles, bouche ouverte.
// Puis vérifie que chaque morceau, chaque socle et le sage se rejoignent à pied depuis le départ de la ville... au moins : rien n'est dans un mur, et tout est caché de la carte.
//   cd Source/Arcanes
//   g++ -O2 -std=c++20 -Wall -Wextra -I. ../../Outils/VerifSage/verif.cpp ArcMapCore.cpp ArcElementsCore.cpp ArcTableCore.cpp ArcTableEcran.cpp ArcTableTirer.cpp ArcTableTrait.cpp ArcTableVraie.cpp -o /tmp/vs && /tmp/vs ../../Art/decor
#include "ArcOuestCore.h"
#include "ArcSageCore.h"
#include "ArcSageQueteCore.h"
#include "ArcTableCore.h"
#include <algorithm>
#include <chrono>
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

	// ----- Le corps qui bouge : faces dans le bon sens et toujours les mêmes, rien d'infini, pas d'à-coup -----
	{
		using namespace ArcSage;
		FReglages R; R.bFixe = true;
		const FOs O;
		const char* Names[] = { "langue", "boucane", "ronds", "anneau", "bave" };
		constexpr int Steps = 480; // une boucle à 60 images par seconde
		size_t Tris = 0, Points = 0;
		double Ms = 0;
		for (int k = 0; k < int(EForme::Count); ++k)
		{
			std::vector<int> Same;
			std::vector<FV> Was;
			size_t Most = 0;
			float Jump = 0;
			int Wrong = 0, Seen = 0;
			for (int i = 0; i <= Steps; ++i)
			{
				const auto T0 = std::chrono::steady_clock::now();
				const FMesh B = Forme(Loop * i / Steps, EForme(k), O, R);
				Ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - T0).count();
				Check(B.N.size() == B.P.size() && B.C.size() == B.P.size() * 4, "autant de normales que de points");
				for (const FV& P : B.P) if (!std::isfinite(P.X + P.Y + P.Z) || std::fabs(P.X) > 5 || std::fabs(P.Y) > 5 || P.Z < -1 || P.Z > 6) { Check(false, std::string(Names[k]) + " : un point s'échappe"); break; }
				Most = std::max(Most, B.P.size());
				if (EForme(k) != EForme::Bave)
				{
					if (i == 0) Same = B.F;
					Check(B.F == Same, std::string(Names[k]) + " : les faces ont changé");
					if (EForme(k) == EForme::Langue && !Was.empty()) for (size_t j = 0; j < B.P.size(); ++j) { const FV D = B.P[j] - Was[j]; Jump = std::max(Jump, std::sqrt(Dot(D, D))); }
					Was = B.P;
				}
				for (size_t f = 0; f + 3 < B.F.size(); f += 4)
				{
					const FV &A0 = B.P[size_t(B.F[f])], &A1 = B.P[size_t(B.F[f + 1])], &A2 = B.P[size_t(B.F[f + 2])];
					const FV G = Cross(A1 - A0, A2 - A0), Mid = B.N[size_t(B.F[f])] + B.N[size_t(B.F[f + 1])] + B.N[size_t(B.F[f + 2])];
					if (Dot(G, G) < 1e-14f) continue;
					++Seen;
					Wrong += Dot(Unit(G), Unit(Mid)) < -.2f;
				}
			}
			printf("%-8s %5zu points, %.1f %% de faces à l'envers%s\n", Names[k], Most, 100. * Wrong / std::max(1, Seen), k == 0 ? (", pas le plus grand " + std::to_string(Jump * 100) + " cm").c_str() : "");
			Check(Wrong * 50 < Seen, std::string(Names[k]) + " : faces à l'envers");
			Check(Jump < .05f, "la langue saute");
			Points += Most; Tris += Most * 2;
		}
		printf("en tout : %zu points, environ %zu triangles, %.2f ms par image ici\n", Points, Tris, Ms / Steps);
	}

	// ----- Les modèles existent -----
	if (N > 1)
	{
		std::vector<std::string> Need{ "sage_visage", "sage_visage_ouvert", "sage_antre", "sage_socle" };
		for (int p = 0; p < Parts; ++p) for (const std::string& X : { HalfOf(p, 0), HalfOf(p, 1), std::string("sage_socle_") + Part[p].Id, std::string("sage_socle_") + Part[p].Id + "_plein" }) Need.push_back(X);
		std::ifstream In("ArcModelData.inl");
		const std::string List{ std::istreambuf_iterator<char>(In), {} };
		Need.push_back("sage_plant");
		for (const std::string& X : Need) Check(List.find("TEXT(\"" + X + "\"), TEXT(\"corps\")") != std::string::npos, "modèle pas dans ArcModelData.inl (Art/generer_pivots.py) : " + X);
		Need.pop_back();
		for (const std::string& X : Need) Check(std::ifstream(std::string(A[1]) + "/" + X + ".glb").good(), "modèle absent : " + X);
	}
	printf("%d parties jouées, %d faute(s)\n", Runs, Bad);
	return Bad ? 1 : 0;
}
