// Vérifie le tapis sans Unreal : reconnaissance des morceaux et des dessins, prix en pâte, chiffres des armes, et l'écran.
//   g++ -O2 -std=c++20 -Wall -Wextra -Wshadow -I../../Source/Arcanes verif.cpp ../../Source/Arcanes/ArcTableCore.cpp ../../Source/Arcanes/ArcTableEcran.cpp ../../Source/Arcanes/ArcTableTirer.cpp ../../Source/Arcanes/ArcTableTrait.cpp ../../Source/Arcanes/ArcTableVraie.cpp -o /tmp/verif_table
//   /tmp/verif_table [dossier]     avec un dossier : y écrit les écrans, que apercu.py met en images
#include "ArcTableCore.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <set>
using namespace ArcTable;
static int Bad = 0;
static constexpr int NumLearnt = Baton + 1;
static void Check(bool bOk, const std::string& What) { if (!bOk) { ++Bad; printf("FAUTE : %s\n", What.c_str()); } }
static double Ms() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static FPiece Put(int K, int T, double X, double Y, double R = 0, int C = 0) { FPiece P; P.K = uint8_t(K); P.T = uint8_t(T); P.X = X; P.Y = Y; P.R = R; P.C = uint8_t(C); return P; }
static const double Q = std::acos(0.);
static const std::array<int, NumClay> Unlimited{ -1, -1, -1, -1 };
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
		fprintf(F, "%zu %zu\n", D.Front->Ink.size(), D.Front->Paint.size());
		for (const auto* L : { &D.Front->Ink, &D.Front->Paint }) for (const auto& V : *L) fprintf(F, "%.3f %.3f %.3f %.3f %.3f\n", V.X, V.Y, V.R, V.G, V.B);
	}
	fclose(F);
}

/** Un trait droit, un anneau : comme une main. */
static FPoints Path(std::initializer_list<std::array<double, 2>> L)
{
	FPoints O;
	for (const auto& V : L)
	{
		if (!O.empty()) { const auto A = O.back(); for (int I = 1; I < 12; ++I) O.push_back({ A[0] + (V[0] - A[0]) * I / 12, A[1] + (V[1] - A[1]) * I / 12 }); }
		O.push_back(V);
	}
	return O;
}
static FPoints Round(double X, double Y, double R) { FPoints O; for (int I = 0; I <= 30; ++I) O.push_back({ X + R * std::cos(I / 30. * 6.2 - 1.5), Y + R * std::sin(I / 30. * 6.2 - 1.5) }); return O; }
/** Vise un point de la feuille à la souris, repère de l'arme. */
static void Aim(FTable& T, double Wide, double X, double Y) { const double S = std::min(74., Wide / 21.4); T.Point(Wide / 2 + X * S, 540 - .75 * S - (Y + FTable::HandY) * S); }
static void Mat(FTable& T, double Wide, double X, double Y) { Aim(T, Wide, X, Y - FTable::HandY); }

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
	// les mêmes, dessinées par un programme, à l'endroit puis tête en bas
	T0 = Ms();
	{ uint32_t S = 1; Recognize(Sketch(Epee, S), ""); }
	printf("apprentissage des dessins : %.0f ms\n", Ms() - T0);
	for (const double K : { .05, .08, .12 })
	{
		int Good = 0, Top2 = 0, Turned = 0, All = 0, Both = 0;
		uint32_t S = 99;
		for (int F = 0; F <= Baton; ++F) for (int I = 0; I < 60; ++I)
		{
			FPieces P = Sketch(F, S, K);
			Hold(P);
			const FGuess G = Recognize(P, "");
			++All;
			Good += G.Form == F;
			Top2 += G.All[0].first == F || G.All[1].first == F;
			if (F == Arc || F == Bouclier) continue;
			++Both;
			for (size_t J = 1; J < P.size(); ++J) { P[J].X = -P[J].X; P[J].Y = 2 * P[0].Y - P[J].Y; P[J].R += 2 * Q; }
			Turned += Recognize(P, "").Form == F;
			Check(std::abs(Stats(P, F, "").Long - Stats(Grip(P, F), F, "").Long) < 1e-6, "tenue par le bon bout");
		}
		printf("dessin %.2f : %.1f %% du premier coup, %.1f %% dans les deux premiers, %.1f %% tête en bas\n", K, 100. * Good / All, 100. * Top2 / All, 100. * Turned / Both);
		Check(Good > All * .9 && Turned > Both * .88, "reconnaissance des dessins");
	}
	{
		FPoints Bow;
		for (int I = 0; I <= 20; ++I) { const double A = I / 10. - 1; Bow.push_back({ A * 1.4, 2.5 - .7 * A * A }); }
		const FPieces P{ Handle(1), MakeStroke(Bow, 1, Grise) };
		Check(Recognize(P, "guerrier").Form == Pioche && Recognize(P, "clerc").Form == Pioche, "un trait courbé en travers du bois : une pioche pour qui s'en sert");
		const FGuess G = Recognize(P, "archer");
		Check(G.Form == Arbalete && G.All[1].first == Pioche, "pour l'archer une arbalète, et la pioche est proposée");
		const FPieces L{ Handle(1), MakeStroke(Path({ { -1.2, 2.4 }, { 1.2, 2.4 } }), 1, Grise) };
		bool bHas = false;
		for (const auto& X : Recognize(L, "mage").All) bHas |= X.first == Pioche;
		Check(bHas, "un trait droit en travers : la pioche est proposée");
	}
	// un trait gardé puis relu est le même
	{
		uint32_t S = 3;
		for (int F = 0; F <= Baton; ++F) for (const FPiece& P : Sketch(F, S)) if (P.K == Trait)
		{
			FPiece O;
			O.K = Trait; O.T = P.T; O.bFull = P.bFull; O.Pts = P.Pts; O.X = P.X; O.Y = P.Y;
			for (auto& V : O.Pts) for (double& X : V) X = double(float(X));
			Check(Rebuild(O) && std::abs(O.Flat - P.Flat) < 1e-3 && std::abs(O.W - P.W) < 1e-3 && O.Pts.size() <= MostPoints, "trait relu");
		}
		FPiece Bad1;
		Bad1.Pts = { { 0, 0 } };
		Check(!Rebuild(Bad1), "un trait d'un seul point est refusé");
		Bad1.Pts = { { 0, 0 }, { NAN, 1 } };
		Check(!Rebuild(Bad1), "un trait abîmé est refusé");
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
			FPieces P = F <= Baton ? (I % 2 ? Sketch(F, S) : Example(F, S)) : F == Poings ? FPieces{ Hand(), Put(Boule, I % 3, 0, 1.1) } : F == Pioche ? FPieces{ Handle(1 + I % 2), Put(Pointe, 1, -.6, 2.4 + 1.8 * (I % 2), Q), Put(Pointe, 1, .6, 2.4 + 1.8 * (I % 2), -Q) } : FPieces{ Handle(0), Put(Boule, 1, 0, 1) };
			Hold(P);
			FStats A = Stats(P, F, "");
			A.Damage /= (A.Level == 1 ? 1 : A.Level == 2 ? 1.15 : 1.3);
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
		Check(std::abs(Stats(Small, Epee, "mage").Damage - A.Damage) < 1e-6, "la même force pour toutes les classes");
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

	// la peau, morceaux puis dessins avec leurs cordes
	for (int N = 0; N < 6 * NumLearnt; ++N)
	{
		const int F = N % NumLearnt;
		uint32_t S = 21 + uint32_t(N);
		FPieces P = N < NumLearnt ? Example(F, S) : Sketch(F, S);
		Hold(P);
		T0 = Ms();
		const FMesh M = N < NumLearnt ? Melt(P, .085) : Finish({ P, F }, .085);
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
		if (N < 20 && F % 3 == 0) printf("peau %s : %zu triangles%s, %.1f ms\n", FormId(F), M.Tri.size() / 3, bTwice ? " (arêtes partagées)" : "", Took);
		Check(M.Tri.size() / 3 < 16000, "peau légère");
	}

	// étirer : chaque geste donne sa forme, à la souris et à la manette
	int Held = 0;
	{
		struct FMove { int Form; std::vector<FPoints> Ways; };
		const std::vector<FMove> Moves{
			{ Epee, { Path({ { 0, 1.3 }, { 0, 3.4 } }) } }, { Lance, { Path({ { 0, 1.3 }, { .2, 5.2 } }) } }, { Hache, { Path({ { 0, 1.3 }, { 2, 1.5 } }) } }, { Hache, { Path({ { 0, 1.3 }, { -2, 1.2 } }) } },
			{ Marteau, { Path({ { .3, 1.3 }, { 1.8, 1.3 } }), Path({ { -.3, 1.3 }, { -1.8, 1.4 } }) } }, { Pioche, { Path({ { .9, 2.5 }, { 2.6, 2.5 } }), Path({ { -.9, 2.5 }, { -2.8, .9 } }) } },
			{ Lancepierre, { Path({ { .9, 1.5 }, { 2.2, 1.5 } }), Path({ { -.9, 1.5 }, { -2.2, 2.7 } }) } }, { Arc, { Path({ { 0, 1.3 }, { .1, -.9 } }) } }, { Arbalete, { Path({ { 0, 1.3 }, { 0, .3 } }), Path({ { 0, 1.3 }, { 1.5, 1.3 } }) } },
			{ Guitare, { Round(0, 1.6, 1.3) } }, { Bouclier, { Round(0, 1.6, 1.3), Round(0, 1.6, 1.5) } }, { Baton, { Path({ { 0, 1.3 }, { 0, 5 } }), Round(0, 1.6, 1.4) } } };
		for (const bool bPad : { false, true }) for (const FMove& M : Moves)
		{
			FTable T;
			T.Open("guerrier", {}, { 0, 9, 0, 0 }, -1, false);
			T.Layout(1728, bPad);
			for (const FPoints& W : M.Ways)
			{
				const auto Go = [&](const std::array<double, 2>& P) { if (!bPad) { Aim(T, 1728, P[0], P[1]); return; } const double K = T.IsPulling() ? 1 / .7 : 1; static double Lx, Ly; if (!T.IsPulling()) { T.Nudge(-30, -30); Lx = -9.3; Ly = -4.6; } T.Nudge((P[0] - Lx) * K, (P[1] + FTable::HandY - Ly) * K); Lx = P[0]; Ly = P[1] + FTable::HandY; };
				Go(W[0]); T.Down();
				Check(T.IsPulling(), std::string("il attrape la pâte : ") + FormId(M.Form));
				for (const auto& P : W) { Go(P); T.Tick(1 / 60.); T.Layout(1728, bPad); }
				T.Up();
			}
			Check(T.Form() == M.Form, std::string(bPad ? "manette" : "souris") + " : " + FormId(M.Form) + " attendue, " + FormId(T.Form()));
			Check(T.Left(Orange) == 9 - Cost(T.Weapon()) && Recognize(T.Weapon(), "").Form == M.Form, "son prix, son nom");
			if (!bPad) printf("étirer %s : %d boules\n", FormId(M.Form), Cost(T.Weapon()));
		}
	}
	// chaque forme : gardée en quelques nombres, prête pour une première arme, utile
	for (int F = 0; F < Truc; ++F)
	{
		const FPieces P = Pulled(PullOf(F), Bleue), R = Pulled(PullFrom(P[0].Pull), Bleue);
		Check(Recognize(P, "mage").Form == F && Cost(P) <= 5 && Clay(P)[Bleue] == Cost(P), std::string("forme étirée : ") + FormId(F));
		Check(R.size() == P.size() && std::abs(Contour(R[1])[0][1] - Contour(P[1])[0][1]) < 1e-9, "refaite pareil");
		double Dps[2];
		for (const int Big : { 0, 1 })
		{
			FPull Q1 = PullOf(F);
			if (Big) { Q1.U *= 1.25; Q1.A *= 1.5; Q1.B *= 1.5; Q1.E *= 1.5; }
			const FPieces W = Pulled(PullFrom({ Q1.U, Q1.A, Q1.B, Q1.D, Q1.E, double(Q1.R), Q1.bHand ? 1. : 0. }), Grise);
			const FStats S = Stats(W, F, "");
			Dps[Big] = S.Damage / S.Period;
			if (Big) printf("étirée %-12s %d boules %5.1f dég/s, puis %d boules %5.1f dég/s, portée %.0f, angle %.0f\n", FormId(F), Cost(P), Dps[0], Cost(W), Dps[1], S.Range, S.Angle);
			Check(S.Period > .15 && S.Period < 2.4 && S.Damage > 5 && S.Range >= 200, std::string("chiffres étirés : ") + FormId(F));
		}
		Check(Dps[0] > 18 && Dps[1] < 75, std::string("dégâts étirés : ") + FormId(F));
		if (Dir) { FTable T; T.Open("guerrier", {}, { 9, 9, 9, 9 }, -1, false); Check(T.Shape(F, F % NumClay), "forme demandée"); Save(T, Dir, ("tire_" + std::string(FormId(F))).c_str(), 1728, F % 2); }
	}
	// les empreintes
	for (int M = 1; M < NumMolds; ++M)
	{
		const FPieces P = Molded(M, Jaune);
		const FMesh Skin = Finish({ P, MoldForm(M) }, .085);
		const FStats S = Stats(P, MoldForm(M), "mage");
		printf("empreinte %-8s %-20s %5.1f dégâts toutes les %.2f s, portée %.0f, angle %.0f, recul %.0f, sonne %.2f\n", MoldId(M), NiceName(MoldForm(M), P).c_str(), S.Damage, S.Period, S.Range, S.Angle, S.Push, S.Stun);
		Check(FindMold(MoldId(M)) == M && Cost(P) == MoldClay && Level(P) == 2 && S.bLiked && Recognize(P, "").Form == MoldForm(M) && Skin.Tri.size() / 3 < 16000, std::string("empreinte : ") + MoldId(M));
		FTable T;
		T.Open("mage", { { P, MoldForm(M) } }, { 3, 0, 0, 0 }, 0, false);
		T.Layout(1728, true);
		T.Nudge(-30, -30); T.Nudge(9.3, 4.6 + FTable::HandY + 1.3); T.Down();
		Check(!T.IsPulling(), "une empreinte ne s'étire pas");
		T.Do(EAct::Clay, Grise);
		Check(T.Left(Grise) == 0 && T.Left(Jaune) == 3, "mais elle change de couleur");
		T.Do(EAct::Undo);
		Save(T, Dir, (std::string("empreinte_") + MoldId(M)).c_str(), 1728, true);
	}
	Check(MoldFrom("desert_cactus_2") == Cactus && MoldFrom("western_piano") == Piano && MoldFrom("western_maison") == NoMold && FindMold("") == NoMold, "objets du décor");

	{
		// un sac compté : étirer, annuler, changer de couleur, prendre
		FTable T;
		T.Open("guerrier", {}, { 4, 3, 0, 2 }, -1, false);
		T.Layout(1920, false);
		Save(T, Dir, "debut", 1920, false);
		Check(T.IsBare() && T.Do(EAct::Press) == EAsk::Leave, "rien sur le bois : il repart");
		Aim(T, 1920, 0, 1.3); T.Down(); Aim(T, 1920, 0, 9); T.Up();
		Check(T.Form() == Lance && T.Left(Grise) == 0, "jamais plus de pâte qu'il n'en a : reste " + std::to_string(T.Left(Grise)));
		Check(T.Do(EAct::Undo) == EAsk::None && T.IsBare() && T.Left(Grise) == 4, "annuler rend la pâte");
		Aim(T, 1920, 0, 1.3); T.Down(); T.Up();
		Check(T.IsBare() && T.Back() == EAsk::Leave, "seulement touchée : rien n'a changé");
		Aim(T, 1920, 0, 1.3); T.Down(); Aim(T, 1920, 0, 3.2);
		for (int I = 0; I < 8; ++I) T.Tick(1 / 60.);
		Save(T, Dir, "tire", 1920, false);
		T.RightClick();
		Check(T.IsBare() && !T.IsPulling(), "clic droit : il lâche sans rien faire");
		Check(T.Shape(Epee, Grise), "une épée");
		T.Do(EAct::Clay, Jaune);
		Check(T.Left(Grise) == 1 && T.Left(Jaune) == 2, "pas assez de jaune : elle reste grise");
		T.Do(EAct::Clay, Orange);
		Check(T.Left(Grise) == 4 && T.Left(Orange) == 0, "un clic sur le tas orange : toute l'arme est orange");
		Check(T.Do(EAct::Press) == EAsk::Press, "il la prend");
		std::vector<FTable::FKept> K = T.Keep(Held);
		Check(K.size() == 1 && K[0].bNew && Held == 0 && K[0].W.Form == Epee, "gardée, en main");
		const std::array<int, NumClay> Rest = T.Rest();
		Check(Rest[Jaune] == 2 && Rest[Orange] == 0 && Rest[Grise] == 4 && Rest[Bleue] == 0, "le sac a payé");

		FTable U;
		U.Open("guerrier", { K[0].W }, Rest, 0, false);
		U.Layout(1728, false);
		K = U.Keep(Held);
		Check(K.size() == 1 && !K[0].bNew && Held == 0 && U.Rest() == Rest, "refermée sans rien changer : rien ne change");
		U.Do(EAct::Weapon, 0);
		Check(U.IsBare() && U.Left(Orange) == 0, "reposée à sa place, le bois est nu");
		Check(U.Shape(Marteau, Grise), "un marteau à côté");
		U.Do(EAct::Weapon, 0);
		Check(U.Form() == Epee, "la première revient au milieu");
		Save(U, Dir, "deux", 1728, false);
		K = U.Keep(Held);
		Check(K.size() == 2 && Held == 0 && K[1].bNew && !K[0].bNew, "l'autre s'est rangée toute seule");
		U.Do(EAct::Melt);
		Check(U.IsBare(), "refondue");
		K = U.Keep(Held);
		Check(K.size() == 1 && Held == -1 && U.Rest()[Orange] == 3, "sa pâte est rendue");
	}
	{
		// une arme dessinée avant ce changement : reprise telle quelle, puis étirée comme une autre
		uint32_t S = 4;
		FPieces P = Sketch(Epee, S);
		Hold(P);
		for (size_t I = 1; I < P.size(); ++I) P[I].C = Orange;
		FTable T;
		T.Open("guerrier", { { P, Epee } }, { 0, 6, 0, 0 }, 0, false);
		T.Layout(1728, false);
		Check(T.Form() == Epee && T.Weapon().size() == P.size() && !T.Keep(Held)[0].bNew, "une arme dessinée se reprend");
		Aim(T, 1728, 0, 1.3); T.Down(); Aim(T, 1728, 0, 3.3); T.Up();
		Check(T.Form() == Lance && IsPulled(T.Weapon()), "et s'étire");
	}
	{
		// à main nue, seulement pour le clerc
		FTable T;
		T.Open("clerc", {}, { 9, 0, 9, 3 }, -1, false);
		T.Layout(1728, true);
		T.Do(EAct::Hand);
		Save(T, Dir, "main_debut", 1728, true);
		T.Nudge(-30, -30); T.Nudge(9.3, 4.6 + FTable::HandY + 1.3); T.Down(); T.Nudge(0, 3); T.Up();
		Check(T.Form() == Poings, "une grosse main");
		T.Do(EAct::Clay, 101);
		Check(T.Left(Bleue) < 9, "RB : la couleur suivante");
		while (T.Back() == EAsk::None) {}
		Check(T.IsBare(), "puis B annule, et quitte");
	}
	for (const char* C : Classes)
	{
		FTable T;
		T.Open(C, {}, { 9, 9, 9, 9 }, -1, false);
		int N = 0;
		for (int F = 0; F < Truc; ++F) if (Likes(C, F)) N += T.Shape(F, Grise);
		Check(N > 0, std::string("chaque classe étire une arme à elle : ") + C);
	}
	{
		// les vraies armes : reconnues, sans pâte, jamais mêlées à elle
		std::vector<FWeapon> Mine1;
		for (const int F : { Marteau, Hache, Pioche, Arc, Guitare, Epee, Lance })
		{
			const FWeapon W{ Real(F), F };
			const FMesh M = Finish(W, .085);
			double Vol = 0;
			for (size_t I = 0; I < M.Tri.size(); I += 3)
			{
				const auto &A = M.Pos[M.Tri[I]], &B = M.Pos[M.Tri[I + 1]], &C = M.Pos[M.Tri[I + 2]];
				Vol += (A[0] * (B[1] * C[2] - B[2] * C[1]) + A[1] * (B[2] * C[0] - B[0] * C[2]) + A[2] * (B[0] * C[1] - B[1] * C[0])) / 6;
			}
			bool bTurned = false;
			for (size_t I = 0; I < M.Tri.size(); I += 3)
			{
				const auto &A = M.Pos[M.Tri[I]], &B = M.Pos[M.Tri[I + 1]], &C = M.Pos[M.Tri[I + 2]], &N = M.Nor[M.Tri[I]];
				const float Ux = B[0] - A[0], Uy = B[1] - A[1], Uz = B[2] - A[2], Vx = C[0] - A[0], Vy = C[1] - A[1], Vz = C[2] - A[2];
				bTurned |= (Uy * Vz - Uz * Vy) * N[0] + (Uz * Vx - Ux * Vz) * N[1] + (Ux * Vy - Uy * Vx) * N[2] < -1e-5f;
			}
			Check(Vol > 0 && !bTurned && M.Tri.size() < 9000, std::string("vraie arme, peau tournée vers l'extérieur : ") + FormId(F));
			const FStats A = Stats(W.Ps, F, "");
			printf("vraie %s : %s, %zu triangles, %.1f dégâts toutes les %.2f s, portée %.0f\n", FormId(F), NiceName(F, W.Ps).c_str(), M.Tri.size() / 3, A.Damage, A.Period, A.Range);
			Check(Recognize(W.Ps, "mage").Form == F && Cost(W.Ps) == 0 && A.Level == 2, "sans pâte, son nom ne bouge pas");
			if (Mine1.size() < 5) Mine1.push_back(W);
		}
		FTable T;
		T.Open("guerrier", Mine1, { 3, 3, 0, 0 }, 2, false);
		T.Layout(1728, true);
		Check(T.Form() == Pioche && T.Left(Grise) == 3, "la pioche est au milieu");
		Save(T, Dir, "vraies", 1728, true);
		Check(!T.Keep(Held)[2].bNew && Held == 2, "refermé : rien ne change");
		T.Nudge(-30, -30); T.Nudge(9.3, 4.6 + FTable::HandY + 1); T.Down();
		Check(!T.IsPulling(), "une vraie arme ne s'étire pas");
		T.Do(EAct::Clay, Orange);
		Check(T.Left(Orange) == 3, "et ne se peint pas");
		T.Do(EAct::Weapon, 5);
		Check(T.IsBare() && T.Shape(Epee, Orange), "une autre arme, sur la place vide");
		std::vector<FTable::FKept> K = T.Keep(Held);
		Check(K.size() == 6 && Held == 5 && IsReal(K[2].W.Ps) && !IsReal(K[5].W.Ps), "les deux sont gardées");
		T.Do(EAct::Weapon, 4);
		Check(T.Form() == Guitare, "la guitare au milieu");
		T.Do(EAct::Melt);
		K = T.Keep(Held);
		Check(K.size() == 5 && T.Rest()[Grise] == 3, "elle retourne à sa place, sans pâte en échange");
	}
	{
		// six armes : pas une de plus
		std::vector<FWeapon> Six(6, { Pulled(PullOf(Epee), Grise), Epee });
		FTable T;
		T.Open("guerrier", Six, Unlimited, 2, false);
		T.Do(EAct::Weapon, 2);
		Aim(T, 1920, 0, 1.3); T.Down();
		Check(T.IsBare() && !T.IsPulling() && !T.Shape(Epee, Grise), "tapis plein : pas de septième");
		Check(T.Keep(Held).size() == 6 && Held == 2, "et rien ne se perd");
	}
	{
		// hors de l'Ouest : on regarde, on ne change rien
		FTable T;
		T.Open("mage", {}, { 3, 0, 1, 0 }, -1, false, "Dans la tour, ton arme reste celle de ta classe.");
		T.Layout(1728, true);
		Check(T.IsClosed() && !T.Shape(Epee, Grise) && T.Do(EAct::Book) == EAsk::Book && T.Do(EAct::Press) == EAsk::Leave, "fermé à la fabrication, ouvert au carnet");
		Save(T, Dir, "tour_manette", 1728, true);
	}
	{
		// la première arme : un seul tas, cinq boules, on ne sort pas sans elle
		FTable T;
		T.Open("archer", {}, { 0, 0, 0, 0 }, -1, true);
		T.Layout(1728, true);
		Check(T.Do(EAct::Leave) == EAsk::None && T.Do(EAct::Press) == EAsk::None && T.Do(EAct::Book) == EAsk::None, "pas de sortie sans arme");
		Save(T, Dir, "premiere_debut", 1728, true);
		T.Nudge(-30, -30); T.Nudge(9.3, 4.6 + FTable::HandY + 1.3); T.Down(); T.Nudge(0, 9);
		Check(Cost(T.Weapon()) == 5, "cinq boules au plus, ici " + std::to_string(Cost(T.Weapon())));
		T.Do(EAct::Clay, Bleue);
		Check(T.Shape(Arc, Bleue) && T.Weapon()[1].C == Orange, "une seule couleur au début");
		Save(T, Dir, "premiere", 1728, true);
		Check(T.Do(EAct::Press) == EAsk::Press && T.Keep(Held).size() == 1 && T.Rest()[0] < 0, "et il l'emporte");
	}
	{
		// un tapis bien rempli
		std::vector<FWeapon> Six;
		int I = 0;
		for (const int F : { Guitare, Hache, Arc, Lance, Bouclier }) Six.push_back({ Pulled(PullOf(F), I++ % NumClay), F });
		FTable T;
		T.Open("musicien", Six, { 12, 8, 3, 1 }, 0, false);
		T.Layout(1920, false);
		Mat(T, 1920, 5.05, 1.55);
		Save(T, Dir, "tapis", 1920, false);
		{
			// les morceaux de la tête du sage, au-dessus des tas : deux moitiés, une seule, un entier
			FTable R = T;
			using ERelic = FTable::ERelic;
			R.SetRelics({ ERelic::Both, ERelic::First, ERelic::Whole });
			R.Layout(1920, false);
			Mat(R, 1920, -7.95, 4.1);
			Save(R, Dir, "relique", 1920, false);
			Check(R.Down() == EAsk::Glue && R.GetRelics()[0] == ERelic::Whole, "les deux moitiés se rejoignent sous la main");
		}
		size_t Tris = 0;
		for (const FDraw& D : T.Draws()) if (D.Front) Tris += (D.Front->Ink.size() + D.Front->Paint.size()) / 3;
		T0 = Ms();
		for (int J = 0; J < 100; ++J) { T.Tick(1 / 60.); T.Layout(1920, false); }
		printf("tapis plein : %zu triangles à l'écran, %.2f ms par image\n", Tris, (Ms() - T0) / 100);
		Check(Tris < 45000, "tapis pas trop lourd");
		Aim(T, 1920, 0, 1.3); T.Down();
		T0 = Ms();
		for (int J = 0; J < 60; ++J) { Aim(T, 1920, 0, 1.3 + J * .04); T.Tick(1 / 60.); T.Layout(1920, false); }
		printf("en train d'étirer : %.1f ms par image\n", (Ms() - T0) / 60);
	}
	const FMesh Table = Melt(Bench(), .11);
	Check(Table.Tri.size() / 3 < 20000, "établi pas trop lourd");
	printf("établi : %zu triangles\n", Table.Tri.size() / 3);
	if (FILE* F = Dir ? fopen((std::string(Dir) + "/etabli.txt").c_str(), "w") : nullptr)
	{
		const FFront Seen = Front(Table, .04);
		fprintf(F, "1080\n0|0|0|1080|1080|.35|.2|.1|1|0|\n4|540|900|120|0|1|1|1|1|0|\n%zu %zu\n", Seen.Ink.size(), Seen.Paint.size());
		for (const auto* L : { &Seen.Ink, &Seen.Paint }) for (const auto& V : *L) fprintf(F, "%.3f %.3f %.3f %.3f %.3f\n", V.X, V.Y, V.R, V.G, V.B);
		fclose(F);
	}
	printf(Bad ? "\n%d faute(s)\n" : "\ntout est bon\n", Bad);
	return Bad ? 1 : 0;
}
