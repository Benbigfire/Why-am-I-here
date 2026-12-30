// Vérifie la table de fabrication sans Unreal : reconnaissance, collage, prix en pâte, chiffres des armes, et l'écran.
//   g++ -O2 -std=c++20 -Wall -Wextra -Wshadow -I../../Source/Arcanes verif.cpp ../../Source/Arcanes/ArcTableCore.cpp ../../Source/Arcanes/ArcTableEcran.cpp -o /tmp/verif_table
//   /tmp/verif_table [dossier]     avec un dossier : y écrit les écrans, que apercu.py met en images
#include "ArcTableCore.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <set>
using namespace ArcTable;
static int Bad = 0;
static void Check(bool bOk, const std::string& What) { if (!bOk) { ++Bad; printf("FAUTE : %s\n", What.c_str()); } }
static double Ms() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static FPiece Put(int K, int T, double X, double Y, double R = 0, int C = 0) { FPiece P; P.K = uint8_t(K); P.T = uint8_t(T); P.X = X; P.Y = Y; P.R = R; P.C = uint8_t(C); return P; }
static const double Q = std::acos(0.);
static const std::array<int, NumClay> Free{ -1, -1, -1, -1 };
static const char* Classes[] = { "guerrier", "mage", "clerc", "archer", "necromancien", "musicien", "pistolero" };

static void Save(FTable& T, const char* Dir, const char* Name, double Wide, bool bPad)
{
	if (!Dir) return;
	for (int I = 0; I < 90; ++I) T.Tick(1 / 60.);
	T.Layout(Wide, bPad);
	FILE* F = fopen((std::string(Dir) + "/" + Name + ".txt").c_str(), "w");
	if (!F) return;
	fprintf(F, "%g\n", Wide);
	for (const FDraw& D : T.Draws())
	{
		fprintf(F, "%d|%g|%g|%g|%g|%g|%g|%g|%g|%g|%s\n", int(D.What), D.X, D.Y, D.W, D.H, D.C[0], D.C[1], D.C[2], D.C[3], D.Align, D.S.c_str());
		if (!D.Front) continue;
		fprintf(F, "%zu\n", D.Front->Paint.size());
		for (const auto* L : { &D.Front->Ink, &D.Front->Paint }) for (const auto& V : *L) fprintf(F, "%.3f %.3f %.3f %.3f %.3f\n", V.X, V.Y, V.R, V.G, V.B);
	}
	fclose(F);
}

/** Pose un morceau comme on le ferait à la souris. */
static void Place(FTable& T, const FPiece& P)
{
	T.Do(EAct::Take, P.K);
	T.Do(EAct::Size, P.T);
	T.Do(EAct::Color, P.C);
	T.Layout(1920, false);
	// le morceau part à plat ; on le tourne cran par cran
	const double From = P.K == Boudin ? Q : 0;
	T.Do(EAct::Turn, int(std::floor((P.R - From) / (Q / 6) + .5)));
	T.Nudge(0.0001, 0); // réveille la visée
	T.Nudge(-20, -20);
	T.Nudge(4 + P.X, 2.2 + P.Y);
	T.PadA();
	T.PadB(); // range le suivant, sans quitter
}

int main(int Argc, char** Argv)
{
	const char* Dir = Argc > 1 ? Argv[1] : nullptr;
	double T0 = Ms();
	{ uint32_t S = 1; Recognize(Example(Epee, S), ""); }
	printf("apprentissage des formes : %.0f ms\n", Ms() - T0);

	// les formes, posées à la main de plus en plus mal
	const double Shaky[3] = { .06, .12, .2 };
	for (const double K : Shaky)
	{
		int Good = 0, Top2 = 0, All = 0;
		uint32_t S = 77;
		for (int F = 0; F <= Baton; ++F) for (int I = 0; I < 60; ++I)
		{
			FPieces P = Example(F, S);
			Shake(P, S, K, K);
			const FGuess G = Recognize(P, "");
			++All;
			Good += G.Form == F;
			Top2 += G.All[0].first == F || G.All[1].first == F;
		}
		printf("tremblement %.2f : %.1f %% du premier coup, %.1f %% dans les deux premiers\n", K, 100. * Good / All, 100. * Top2 / All);
		if (K < .1) Check(Good > All * .95, "reconnaissance");
	}
	// la pioche
	{
		FPieces P{ Handle(1), Put(Pointe, 1, -.6, 2.4, Q), Put(Pointe, 1, .6, 2.4, -Q) };
		Hold(P);
		Check(Recognize(P, "guerrier").Form == Pioche, "deux pointes opposées en haut : une pioche");
		FPieces M{ Handle(1), Put(Boule, 2, 0, 2.8), Put(Pointe, 0, -.8, 2.8, Q), Put(Pointe, 0, .8, 2.8, -Q) };
		Hold(M);
		Check(Recognize(M, "clerc").Form == Marteau, "une masse à piquants n'est pas une pioche");
		FPieces C{ Handle(1), Put(Croissant, 1, 0, 2.5, Q) };
		Hold(C);
		const FGuess G = Recognize(C, "");
		Check(G.Form != Pioche && G.All[1].first == Pioche, "un croissant en travers : la pioche est proposée");
	}
	Check(Recognize({ Hand() }, "").Form == Poings && Recognize({ Handle(1) }, "").Form == Rien, "main nue et manche seul");
	for (int F = 0; F < NumForms; ++F) Check(FindForm(FormId(F)) == F, "noms gardés");

	// chiffres : aucune arme inutile, aucune qui écrase les autres. Référence : 34 à 45 dégâts par seconde pour les attaques de base
	printf("\n%-12s %6s %6s %6s %6s %6s %6s %6s\n", "forme", "dég/s", "coup", "s", "portée", "angle", "recul", "sonne");
	for (int F = 0; F < NumForms; ++F)
	{
		uint32_t S = 9;
		double Dps = 0, Dm = 0, Pe = 0, Ra = 0, An = 0, Pu = 0, St = 0;
		const int N = 40;
		for (int I = 0; I < N; ++I)
		{
			FPieces P = F <= Baton ? Example(F, S) : F == Poings ? FPieces{ Hand(), Put(Boule, I % 3, 0, 1.1) } : F == Pioche ? FPieces{ Handle(1 + I % 2), Put(Pointe, 1, -.6, 2.4 + 1.8 * (I % 2), Q), Put(Pointe, 1, .6, 2.4 + 1.8 * (I % 2), -Q) } : FPieces{ Handle(0), Put(Boule, 1, 0, 1) };
			Hold(P);
			FStats A = Stats(P, F, "");
			const double Fair = F == Truc ? 1 : 1 / .6; // comme pour la bonne classe
			A.Damage *= Fair / (A.Level == 1 ? 1 : A.Level == 2 ? 1.15 : 1.3);
			Dps += A.Damage / A.Period / N; Dm += A.Damage / N; Pe += A.Period / N; Ra += A.Range / N; An += A.Angle / N; Pu += A.Push / N; St += A.Stun / N;
			Check(A.Period > .15 && A.Period < 2.2 && A.Damage > 5 && A.Damage < 110 && A.Range >= 200, std::string("chiffres de ") + FormId(F));
		}
		printf("%-12s %6.1f %6.1f %6.2f %6.0f %6.0f %6.0f %6.2f\n", FormId(F), Dps, Dm, Pe, Ra, An, Pu, St);
		Check(Dps > 20 && Dps < 62, std::string("dégâts par seconde de ") + FormId(F));
	}
	for (const char* C : Classes)
	{
		int N = 0;
		for (int F = 0; F < Truc; ++F) N += Likes(C, F);
		Check(N > 0, std::string("chaque classe a son arme : ") + C);
	}
	{
		FPieces Small{ Handle(0), Put(Plaque, 1, 0, 1.75) }, Big = Small;
		Big.push_back(Put(Boudin, 1, 0, .8, Q)); Big.push_back(Put(Plaque, 2, 0, 3.4)); Big.push_back(Put(Pointe, 1, 0, 5));
		Hold(Small); Hold(Big);
		const FStats A = Stats(Small, Epee, "guerrier"), B = Stats(Big, Epee, "guerrier");
		Check(B.Damage > A.Damage && B.Range > A.Range && B.Level == 2, "plus de pâte : plus forte, plus longue");
		Check(std::abs(Stats(Small, Epee, "mage").Damage - A.Damage * .6) < 1e-6, "hors classe : 40 % de moins");
	}

	// la taille sur le héros : les deux mains et lui font au plus 1,5 fois le personnage, une arme aussi
	{
		const auto Cm = [](const FPieces& P, int F, double& Raw)
		{
			const FMesh M = Melt(P, .085);
			float A[2] = { 99, 99 }, B[2] = { -99, -99 };
			for (const auto& V : M.Pos) for (size_t I = 0; I < 2; ++I) { A[I] = std::min(A[I], V[I]); B[I] = std::max(B[I], V[I]); }
			Raw = double(std::max(B[0] - A[0], B[1] - A[1])) * UnitCm;
			return Raw * Fit(M, F);
		};
		double Raw = 0;
		FPieces Bare{ Hand() }, Fat{ Hand(), Put(Boule, 2, 0, 1.2), Put(Boule, 2, 0, 2.4), Put(Boule, 2, 0, 3.6), Put(Boule, 2, 1.2, 1.2) };
		Hold(Bare); Hold(Fat);
		const double Small = Cm(Bare, Poings, Raw);
		Check(Small == Raw, "une main nue garde sa taille");
		const double Big = Cm(Fat, Poings, Raw);
		printf("grosse main : %.0f cm avant, %.0f cm maintenant (héros : %.0f cm)\n", Raw, Big, HeroCm);
		Check(Big <= HeroCm * MaxFist + .1 && Big > Small, "grosse main : drôle, mais pas géante");
		double Most = 0;
		for (int F = 0; F <= Baton; ++F)
		{
			uint32_t S = 5;
			for (int I = 0; I < 6; ++I) { FPieces P = Example(F, S); Hold(P); const double D = Cm(P, F, Raw); Most = std::max(Most, Raw); Check(D <= HeroCm * MaxWeapon + .1, std::string("taille de ") + FormId(F)); }
		}
		printf("plus grande arme d'exemple : %.0f cm avant limite\n", Most);
	}

	// la peau
	for (int F = 0; F <= Baton; ++F)
	{
		uint32_t S = 21;
		FPieces P = Example(F, S);
		Hold(P);
		T0 = Ms();
		const FMesh M = Melt(P, .085);
		const double Took = Ms() - T0;
		std::set<std::pair<uint32_t, uint32_t>> Edge;
		bool bTwice = false;
		for (size_t I = 0; I < M.Tri.size(); I += 3) for (size_t K = 0; K < 3; ++K) bTwice |= !Edge.insert({ M.Tri[I + K], M.Tri[I + (K + 1) % 3] }).second;
		bool bOpen = false;
		for (const auto& E : Edge) bOpen |= !Edge.count({ E.second, E.first });
		double Vol = 0;
		for (size_t I = 0; I < M.Tri.size(); I += 3)
		{
			const auto &A = M.Pos[M.Tri[I]], &B = M.Pos[M.Tri[I + 1]], &C = M.Pos[M.Tri[I + 2]];
			Vol += (A[0] * (B[1] * C[2] - B[2] * C[1]) + A[1] * (B[2] * C[0] - B[0] * C[2]) + A[2] * (B[0] * C[1] - B[1] * C[0])) / 6;
		}
		Check(!M.Tri.empty() && !bOpen && Vol > 0, std::string("peau fermée, tournée vers l'extérieur : ") + FormId(F));
		if (F % 3 == 0) printf("peau %s : %zu triangles%s, %.1f ms\n", FormId(F), M.Tri.size() / 3, bTwice ? " (arêtes partagées)" : "", Took);
		Check(M.Tri.size() / 3 < 16000, "peau légère");
	}

	// l'écran : une épée, avec un sac compté
	{
		FTable T;
		std::vector<FWeapon> Mine;
		T.Open("guerrier", Mine, { 4, 1, 0, 2 }, -1, false);
		T.Layout(1920, false);
		Check(!T.CanPress() && T.Do(EAct::Press) == EAsk::None, "un manche seul ne se presse pas");
		Place(T, Put(Boudin, 0, 0, .8, Q, Jaune));
		Place(T, Put(Plaque, 1, 0, 1.75, 0, Orange));
		Check(T.Form() == Epee && Cost(T.Weapon()) == 2 && T.Left(Orange) == 0 && T.Left(Jaune) == 1, "une épée de deux boules");
		Save(T, Dir, "epee", 1920, false);
		Place(T, Put(Plaque, 1, 0, 3, 0, Orange));
		Check(Cost(T.Weapon()) == 2, "plus d'orange : le morceau ne se pose pas");
		Place(T, Put(Plaque, 1, 0, 3, 0, Bleue));
		Check(Cost(T.Weapon()) == 2, "jamais eu de bleue");
		Place(T, Put(Pointe, 1, 0, 3.2, 0, Grise));
		Check(Cost(T.Weapon()) == 3 && T.Do(EAct::Press) == EAsk::Press, "une pointe grise, et on presse");
		T.Do(EAct::Undo);
		Check(Cost(T.Weapon()) == 2, "annuler");
		T.Do(EAct::Clear);
		Check(Cost(T.Weapon()) == 0 && !T.IsMelting(), "vider");
		T.Do(EAct::Undo);
		Check(Cost(T.Weapon()) == 2 && T.Do(EAct::Leave) == EAsk::Leave, "annuler le vide, quitter");

		// reprendre l'arme : sa pâte revient sur la table
		Mine.push_back({ T.Weapon(), Epee });
		FTable U;
		U.Open("guerrier", Mine, { 0, 0, 0, 0 }, 0, false);
		Check(U.Left(Orange) == 0 && Cost(U.Weapon()) == 2, "l'arme reprise");
		U.Do(EAct::Clear);
		Check(U.Left(Orange) == 1 && U.Left(Jaune) == 1 && U.IsMelting() && U.CanPress(), "vidée, elle rend sa pâte ; la presser la refond");
		U.Do(EAct::Weapon, 101);
		Check(U.Which() == -1 && U.Left(Orange) == 0, "une nouvelle : l'autre garde sa pâte");
		U.Do(EAct::Weapon, 101);
		Check(U.Which() == 0 && Cost(U.Weapon()) == 2, "et l'on revient à la première");
	}
	{
		// la première arme : pâte fournie, cinq boules, on ne sort pas sans elle
		FTable T;
		T.Open("archer", {}, { 0, 0, 0, 0 }, -1, true);
		T.Layout(1728, true);
		Check(T.IsHolding() && T.Do(EAct::Leave) == EAsk::None, "à la manette, un morceau est déjà en main ; pas de sortie");
		T.Do(EAct::Handle, 1);
		for (int I = 0; I < 9; ++I) { T.Do(EAct::Take, Boule); T.Do(EAct::Size, 1); T.Nudge(.1, .2); T.PadA(); }
		Check(Cost(T.Weapon()) == 5, "cinq boules au plus, ici " + std::to_string(Cost(T.Weapon())));
		Save(T, Dir, "premiere_manette", 1728, true);
	}
	{
		// souris : tirer un morceau du bac, le reprendre, le jeter
		FTable T;
		T.Open("guerrier", {}, Free, -1, false);
		T.Layout(1920, false);
		T.Point(170, 200); T.Click(); T.Point(890, 400); T.Release();
		Check(Cost(T.Weapon()) == 1 && !T.IsHolding(), "tiré du bac et lâché : collé");
		T.Layout(1920, false);
		T.Point(170, 200); T.Click(); T.Release();
		Check(T.IsHolding(), "cliqué dans le bac : il reste en main");
		T.RightClick();
		Check(!T.IsHolding() && Cost(T.Weapon()) == 1, "clic droit : reposé");
	}
	const struct { const char* Name; const char* Class; FPieces P; bool bPad; } Shows[] = {
		{ "hache", "guerrier", { Handle(1), Put(Croissant, 2, .45, 1.9, 0, Orange), Put(Boudin, 0, 0, 2.3, Q, Grise) }, false },
		{ "guitare", "musicien", { Handle(1), Put(Boule, 1, 0, 2.7, 0, Jaune), Put(Boule, 2, 0, 3.7, 0, Bleue), Put(Pointe, 1, -.8, 2.7, 2.4, Orange), Put(Pointe, 1, .8, 2.7, -2.4, Orange) }, true },
		{ "pioche", "mage", { Handle(1), Put(Pointe, 1, -.6, 2.4, Q, Bleue), Put(Pointe, 1, .6, 2.4, -Q, Bleue) }, false },
		{ "mains", "clerc", { Hand(), Put(Boule, 2, 0, 1.4, 0, Jaune), Put(Boule, 1, .3, .9, 0, Jaune) }, true } };
	for (const auto& S : Shows)
	{
		FWeapon W{ S.P, Rien };
		Hold(W.Ps);
		W.Form = Recognize(W.Ps, S.Class).Form;
		FTable T;
		T.Open(S.Class, { W, { { Handle(0), Put(Plaque, 1, 0, 1.7) }, Epee } }, { 5, 2, 0, 1 }, 0, false);
		Check(T.IsSame() && T.CanPress(), "rouverte sans rien changer : seulement la prendre");
		T.Layout(1728, S.bPad);
		if (S.bPad) T.Nudge(1.4, -.4);
		else T.Point(700, 500);
		Save(T, Dir, S.Name, 1728, S.bPad);
		if (S.bPad) T.PadB();
		T.Do(EAct::Remove);
		Check(!T.IsSame(), "un morceau enlevé : ce n'est plus la même");
	}
	const FMesh Table = Melt(Bench(), .11);
	Check(Table.Tri.size() / 3 < 20000, "établi pas trop lourd");
	printf("établi : %zu triangles\n", Table.Tri.size() / 3);
	if (FILE* F = Dir ? fopen((std::string(Dir) + "/etabli.txt").c_str(), "w") : nullptr)
	{
		const FFront Seen = Front(Table, .04);
		fprintf(F, "1080\n0|0|0|1080|1080|.35|.2|.1|1|0|\n4|540|900|120|0|1|1|1|1|0|\n%zu\n", Seen.Paint.size());
		for (const auto* L : { &Seen.Ink, &Seen.Paint }) for (const auto& V : *L) fprintf(F, "%.3f %.3f %.3f %.3f %.3f\n", V.X, V.Y, V.R, V.G, V.B);
		fclose(F);
	}
	printf(Bad ? "\n%d faute(s)\n" : "\ntout est bon\n", Bad);
	return Bad ? 1 : 0;
}
