// Vérifie les règles de l'arbre de compétences (ArcArbreCore.h), sans Unreal :
//   g++ -std=c++20 -Wall -Wextra -Wshadow -o /tmp/arbre Outils/VerifArbre/verif.cpp && /tmp/arbre Source/Arcanes
#include "../../Source/Arcanes/ArcArbreCore.h"
#include <cstdio>
#include <fstream>
#include <random>
#include <set>
#include <sstream>
#include <string>

using namespace ArcArbre;
static int Bad = 0;
static void Check(bool Ok, const std::string& What) { if (!Ok) { ++Bad; std::printf("  NON  %s\n", What.c_str()); } }
static std::string Plain(const char* S) { return S; }
static std::string Slurp(const std::string& P) { std::ifstream F(P, std::ios::binary); std::stringstream S; S << F.rdbuf(); return S.str(); }

int main(int Argc, char** Argv)
{
	const std::string Src = Argc > 1 ? Argv[1] : "Source/Arcanes";
	const std::string Spells = Slurp(Src + "/ArcAbilities.cpp"), Ups = Slurp(Src + "/ArcUpgrades.cpp");
	Check(!Spells.empty() && !Ups.empty(), "les sources du jeu se lisent");
	std::set<std::string> Seen;
	for (int V = 0; V < NumVoies; ++V) for (int T = 0; T < Tiles; ++T)
	{
		const FNode& N = Voie(V).Node[T];
		const std::string Id = Plain(N.Id);
		Check(Seen.insert(Id).second, Id + " n'est la qu'une fois");
		const int S = StepOf(T);
		Check(TileOf(S, ForkOf(T)) == T, "case et etape se repondent");
		Check(N.Kind == (S == 0 || S == 2 ? Sort : S == 3 ? Choix : S == 5 ? Pouvoir : Passif), Id + " est du bon genre");
		if (N.Kind == Sort) Check(Spells.find("Make(TEXT(\"" + Id + "\")") != std::string::npos, Id + " est un sort du jeu");
		else if (N.Kind == Choix) Check(Ups.find("(TEXT(\"" + Plain(Voie(V).Node[0].Id) + "\"), TEXT(\"" + Id + "\")") != std::string::npos || Ups.find("(TEXT(\"" + Plain(Voie(V).Node[2].Id) + "\"), TEXT(\"" + Id + "\")") != std::string::npos, Id + " ameliore un sort de sa voie");
		else Check(N.Name[0] && N.Text[0] && N.Icon[0], Id + " a un nom, un texte et une image");
	}

	const FOwned None;
	{
		FTree T; T.Points = 20;
		Check(!T.CanTake(Orage, 1, None), "on commence par le bas");
		for (int S = 0; S < Steps; ++S) Check(T.Take(Orage, S, 1, None), "une voie se finit");
		Check(T.Fork[Orage] == 1 && T.Points == 14 && T.Main() == Orage, "choix et points");
		for (int S = 0; S < Half; ++S) Check(T.Take(Melee, S, 0, None), "une deuxieme voie jusqu'a la moitie");
		Check(!T.CanTake(Melee, 3, None), "pas plus loin");
		Check(!T.CanTake(Troupe, 0, None) && !T.AnyTake(None), "pas de troisieme voie");
		Check(T.Explores(Melee, None) && T.Explores(Orage, None) && !T.Explores(Troupe, None), "un passif pour explorer par voie a moitie");
	}
	{
		FTree T; T.Points = 7;
		for (int S = 0; S < Half; ++S) { T.Take(Orage, S, 0, None); T.Take(Brasier, S, 0, None); }
		Check(T.Main() < 0 && T.CanTake(Orage, 3, None) && T.CanTake(Brasier, 3, None), "deux moities : il choisit encore laquelle finir");
		T.Take(Brasier, 3, 0, None);
		T.Points = 1;
		Check(!T.CanTake(Orage, 3, None) && T.CanTake(Brasier, 4, None), "puis c'est decide");
	}
	{
		// un mage arrive avec l'eclair et la boule de feu : rien n'est decide pour autant
		FOwned O; O.Spell[Orage][0] = O.Spell[Brasier][0] = true;
		FTree T; T.Points = 3;
		Check(T.Touched() == 0 && T.CanTake(Troupe, 0, O) && T.CanTake(Orage, 1, O) && !T.CanTake(Orage, 0, O), "un sort deja su ne coute rien et n'engage a rien");
		Check(!T.Has(Orage, 0) && T.Have(Orage, O) == 1, "su, mais pas paye");
		T.Take(Orage, 1, 0, O);
		O.Spell[Orage][1] = true;
		Check(T.Have(Orage, O) == 3 && T.Explores(Orage, O) && T.CanTake(Orage, 3, O), "l'etape 2 se saute aussi");
		FTree Z; O.Spell[Troupe][0] = O.Spell[Troupe][1] = true;
		Check(!Z.Explores(Troupe, O), "rien sans avoir mis un point");
	}
	// au hasard : les promesses tiennent quoi qu'on fasse
	std::mt19937 R(7);
	for (int Try = 0; Try < 20000; ++Try)
	{
		FTree T; T.Points = 12;
		FOwned O;
		for (int V = 0; V < NumVoies; ++V) for (int k = 0; k < 2; ++k) O.Spell[V][k] = R() % 4 == 0;
		for (int k = 0; k < 60; ++k) T.Take(int(R() % NumVoies), int(R() % Steps), int(R() % 2), O);
		int Long = 0;
		for (int V = 0; V < NumVoies; ++V) Long += T.Done[V] > Half;
		Check(T.Touched() <= MaxVoies && Long <= 1 && T.Points >= 0, "deux voies au plus, une seule finie");
		FTree M = T; M.Mend();
		Check(M.Done[0] == T.Done[0] && M.Done[1] == T.Done[1] && M.Done[2] == T.Done[2] && M.Done[3] == T.Done[3], "une sauvegarde juste ne change pas");
		while (T.Points > 0 && T.AnyTake(O)) for (int V = 0; V < NumVoies; ++V) T.Take(V, T.Have(V, O), 0, O);
		Check(T.Main() >= 0 && T.Done[T.Main()] == Steps, "avec assez de points on finit toujours une voie");
		FTree Broken; for (int V = 0; V < NumVoies; ++V) Broken.Done[V] = int(R() % 20) - 5;
		Broken.Mend();
		Check(Broken.Touched() <= MaxVoies, "une sauvegarde abimee se repare");
		if (Bad) break;
	}
	// à la manette, on atteint chaque case, avec ou sans sorts en réserve
	for (int Bench = 0; Bench < 4; ++Bench)
	{
		std::set<int> Got = { 0 };
		for (size_t Was = 0; Was != Got.size();)
		{
			Was = Got.size();
			for (int At : std::set<int>(Got)) for (int K = 0; K < 4; ++K) Got.insert(Walk(At, K == 0 ? 1 : K == 1 ? -1 : 0, K == 2 ? 1 : K == 3 ? -1 : 0, Bench));
		}
		Check(int(Got.size()) == NumNodes + Bench && *Got.begin() == 0 && *Got.rbegin() == NumNodes + Bench - 1, "la manette atteint toutes les cases, et rien d'autre");
	}
	Check(BallRadius(0) == BallStart && BallRadius(50) * 2.f <= 250.f, "la boule ne depasse jamais 2,50 m");
	for (int N = 0; N < 20; ++N) for (float Body : { 200.f, 280.f, 400.f })
	{
		Check(GiantSize(N, Body, 330.f) * Body <= 306.f, "le colosse tient dans une cave");
		Check(GiantSize(N + 1, Body, 0.f) >= GiantSize(N, Body, 0.f), "plus de morts, plus gros");
	}
	Check(Under(EyeHigh, 330.f, 60.f) == 270.f && Under(EyeHigh, 0.f, 60.f) == EyeHigh, "le nuage descend sous un toit");
	Check(RideHigh + 184.f < 240.f, "le nuage-monture passe les portes");
	Check(PackPower(0) == 1.f && PackPower(1) == 1.f && PackPower(30) == 1.f + PackMost && RushSpeed(40) == 1.f + RushMost, "les passifs ont une limite");
	std::printf(Bad ? "%d erreurs\n" : "Arbre : tout est bon\n", Bad);
	return Bad ? 1 : 0;
}
