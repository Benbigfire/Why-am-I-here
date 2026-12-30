// Vérifie la grande carte de l'Ouest sans Unreal, et l'écrit en JSON pour l'aperçu.
//   g++ -O2 -std=c++17 -I../../Source/Arcanes verif_ouest.cpp ../../Source/Arcanes/ArcMapCore.cpp ../../Source/Arcanes/ArcElementsCore.cpp -o /tmp/verif_ouest
//   /tmp/verif_ouest                      vérifie tout
//   /tmp/verif_ouest json X Y calme|combat [0|1]    écrit la carte et la caméra pour un héros en X, Y ; 0, 1 : caméra solo proche, large
#include "ArcCasseCore.h"
#include "ArcElementsCore.h"
#include "ArcMapCore.h"
#include "ArcOuestCore.h"
#include "ArcOuestView.h"
#include "ArcSoloCore.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
using namespace ArcMap;
static int Bad = 0;
static void Check(bool bOk, const std::string& What) { if (!bOk && ++Bad < 60) printf("FAUTE : %s\n", What.c_str()); }
static std::string At(FPt P) { char B[64]; snprintf(B, sizeof B, " (%.0f, %.0f)", P.X, P.Y); return B; }
static double Ms(std::chrono::steady_clock::time_point T) { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - T).count(); }

/** Comme en jeu : la grille des chemins suit celui qui marche. Rend la longueur du trajet, ou -1. */
static float Snap(float V) { return std::round(V / Cell) * Cell; } // comme AArcArena::Follow
static float Walk(FMap& M, FNav& Nav, FPt P, FPt To, float R, int& Moves)
{
	float Long = 0;
	M.MidX = Snap(P.X); M.MidY = Snap(P.Y); Nav.Build(M);
	for (int k = 0; k < 4000; ++k)
	{
		if (std::hypot(P.X - To.X, P.Y - To.Y) < 70) return Long;
		if (std::max(std::abs(P.X - M.MidX), std::abs(P.Y - M.MidY)) > ArcOuest::NavStep) { M.MidX = Snap(P.X); M.MidY = Snap(P.Y); Nav.Build(M); ++Moves; }
		const FPt A = Nav.Steer(P, To, R);
		const float A0 = std::atan2(A.Y - P.Y, A.X - P.X);
		bool bMoved = false;
		for (float O : { 0.f, 0.35f, -0.35f, 0.7f, -0.7f, 1.05f, -1.05f, 1.4f, -1.4f })
		{
			const FPt Q{ P.X + std::cos(A0 + O) * 12 * std::cos(O), P.Y + std::sin(A0 + O) * 12 * std::cos(O) };
			if (!M.Free(Q.X, Q.Y, R)) continue;
			P = Q; Long += 12; bMoved = true; break;
		}
		if (!bMoved) return -1;
	}
	return -1;
}

/** Tout le terrain libre pour ce corps est-il d'un seul tenant ? Pas de 25 cm. */
static void Linked(const FMap& M, float R)
{
	const int K = int(2 * M.Hx / 25);
	std::vector<char> F(size_t(K) * K);
	int Total = 0, Seen = 0;
	auto X = [&](int a) { return -M.Hx + (a + 0.5f) * 25; };
	for (int a = 0; a < K * K; ++a) Total += F[a] = M.Free(X(a / K), X(a % K), R);
	std::vector<int> Q{ int((M.Hero.X + M.Hx) / 25) * K + int((M.Hero.Y + M.Hx) / 25) };
	F[Q[0]] = 0;
	while (!Q.empty()) { const int a = Q.back(); Q.pop_back(); ++Seen; for (int d : { -K, K, -1, 1 }) { const int b = a + d; if (b >= 0 && b < K * K && F[b]) { F[b] = 0; Q.push_back(b); } } }
	std::string Where; for (int a = 0; a < K * K && Where.size() < 90; ++a) if (F[a]) { Where += At({ X(a / K), X(a % K) }); a += 40; }
	Check(Seen == Total, "rayon " + std::to_string(int(R)) + " : " + std::to_string(Total - Seen) + " cases sans issue" + Where);
}

/** Le plus loin du héros que cette image montre au sol. */
static float Sees(const ArcCouchFrame::FPoint& H, const ArcCouchFrame::FFrame& F, float Aspect, float Pitch, float Step)
{
	float Best = 0, SX, SY;
	for (float A = 0; A < 6.28f; A += Step) for (float D = 9000; D > Best; D -= 25)
	{
		const ArcCouchFrame::FPoint P{ H.X + D * std::cos(A), H.Y + D * std::sin(A), 0 };
		if (P.X < F.Center.X - F.Dist * std::cos(ArcCouchFrame::Rad(Pitch)) + 50) continue; // derrière la caméra
		ArcCouchFrame::ToScreen(P, F, Aspect, SX, SY, { Pitch, 0 });
		if (std::fabs(SX) < 1 && std::fabs(SY) < 1) Best = D;
	}
	return Best;
}

/** Quelque chose est-il entre la caméra et ce point ? */
static bool Hidden(const FMap& M, const ArcCouchFrame::FPoint& P, const ArcCouchFrame::FPoint& Eye)
{
	const float Dx = Eye.X - P.X, Dy = Eye.Y - P.Y, L2 = Dx * Dx + Dy * Dy;
	for (const FPost& O : M.Posts)
	{
		const float T = ((O.X - P.X) * Dx + (O.Y - P.Y) * Dy) / L2;
		if (T > 0 && T < 1 && std::hypot(P.X + Dx * T - O.X, P.Y + Dy * T - O.Y) < O.R * 0.85f && P.Z + (Eye.Z - P.Z) * T < O.H) return true;
	}
	for (const FWall& W : M.Inner)
	{
		const float Ex = W.B.X - W.A.X, Ey = W.B.Y - W.A.Y, C = Dx * Ey - Dy * Ex;
		if (std::fabs(C) < 1e-3f) continue;
		const float T = ((W.A.X - P.X) * Ey - (W.A.Y - P.Y) * Ex) / C, U = ((W.A.X - P.X) * Dy - (W.A.Y - P.Y) * Dx) / C;
		if (T > 0 && T < 1 && U > 0 && U < 1 && P.Z + (Eye.Z - P.Z) * T < std::min(W.H, 200.f)) return true;
	}
	return false;
}
static ArcCouchFrame::FPoint EyeOf(const ArcCouchFrame::FFrame& F, float Pitch) { const float A = ArcCouchFrame::Rad(Pitch); return { F.Center.X - std::cos(A) * F.Dist, F.Center.Y, F.Center.Z + std::sin(A) * F.Dist }; }

/** La caméra solo (ArcSoloCore.h) : des promenades et des combats au hasard. */
static void Solo(const FMap& M, float& Seen)
{
	FMap Spare; ArcOuest::FPlanner Dice{ Spare };
	float Jolt = 0, Turn = 0, Below = 1e9f, Far = 0; long Shown = 0, Asked = 0;
	for (const ArcSolo::FLens& Lens : { ArcSolo::Close, ArcSolo::Wide }) for (float Aspect : { 4.f / 3, 1.6f, 16.f / 9, 2.39f }) for (int Run = 0; Run < 12; ++Run)
	{
		ArcSolo::FView V; ArcCouchFrame::FPoint H{ 0, 0, 0 }; std::vector<ArcCouchFrame::FPoint> Foes;
		float Down = 0, VX = 0, VY = 0, Dir = 0, Speed = 0, Until = 0, Swap = 0, Pitch = 0, Was = 0; bool bFight = false;
		ArcCouchFrame::FFrame Last{}, Before{};
		const float Dt = Run % 3 == 0 ? 1.f / 30 : Run % 3 == 1 ? 1.f / 60 : 1.f / 120;
		int k = 0;
		for (float T = 0; T < 60; T += Dt, ++k)
		{
			if (T >= Until) { Until = T + Dice.R(0.15f, 2.5f); Dir = Dice.R(0, 6.28f); Speed = Dice.F() < 0.2f ? 0 : Dice.F() < 0.15f ? 1500 : 600; if (Speed > 1000) Until = T + 0.3f; }
			if (T >= Swap) { Swap = T + Dice.R(2, 9); bFight = !bFight; Foes.clear(); if (bFight) for (int n = Dice.I(1, 7); n > 0; --n) Foes.push_back({ H.X + Dice.R(-2400, 2400), H.Y + Dice.R(-2400, 2400), 0 }); }
			Down = !bFight && VX < -540 ? Down + Dt : 0;
			const float Grip = 1 - std::exp(-12 * Dt);
			VX += (std::cos(Dir) * Speed - VX) * Grip; VY += (std::sin(Dir) * Speed - VY) * Grip;
			H.X += VX * Dt; H.Y += VY * Dt;
			const ArcCouchFrame::FFrame F = V.Step(H, VX, VY, Foes.data(), int(Foes.size()), bFight, Aspect, Lens, Dt, Pitch);
			for (int c = 0; c < 4; ++c)
			{
				float SX, SY; ArcCouchFrame::ToScreen({ H.X, H.Y + (c & 1 ? 60.f : -60.f), c & 2 ? 200.f : 0.f }, F, Aspect, SX, SY, { Pitch, 0 });
				Check(std::fabs(SX) < 0.98f && SY < 0.86f && SY > -0.86f, "camera solo : heros hors de l'image");
			}
			if (bFight && T > Swap - 1.f) for (const auto& P : Foes) if (std::hypot(P.X - H.X, P.Y - H.Y) < 1300) { float SX, SY; ArcCouchFrame::ToScreen(P, F, Aspect, SX, SY, { Pitch, 0 }); ++Asked; Shown += std::fabs(SX) < 1 && std::fabs(SY) < 1; }
			if (k > 2)
			{
				// à-coups : le changement de vitesse de l'œil d'une image à l'autre, hors ruées
				const auto A = EyeOf(Before, Was), B = EyeOf(Last, Was), C = EyeOf(F, Was);
				if (std::hypot(VX, VY) < 700) Jolt = std::max(Jolt, std::hypot(C.X - 2 * B.X + A.X, C.Y - 2 * B.Y + A.Y) / Dt);
				Turn = std::max(Turn, std::fabs(Pitch - Was) / Dt);
			}
			Before = Last; Last = F; Was = Pitch;
			if (k % 40 == 0) Far = std::max(Far, Sees(H, F, Aspect, Pitch, 0.05f));
			if (Down > 1.2f && V.Fight.At < 0.05f)
			{
				float D = 0, SX, SY = 0; while (SY > -0.84f && D < 3000) { D += 10; ArcCouchFrame::ToScreen({ H.X - D, H.Y, 0 }, F, Aspect, SX, SY, { Pitch, 0 }); }
				Below = std::min(Below, D);
			}
		}
	}
	Check(Jolt < 900, "camera solo : a-coups");
	Seen = std::max(Seen, Far);
	// le même mouvement à 30 et à 120 images par seconde
	{
		ArcSolo::FView A, B; float P; ArcCouchFrame::FFrame FA{}, FB{};
		for (int k = 1; k <= 240; ++k) { const float T = k / 120.f; FB = B.Step({ 600 * T, 0, 0 }, 600, 0, nullptr, 0, T > 1, 1.6f, ArcSolo::Close, 1 / 120.f, P); if (k % 4 == 0) FA = A.Step({ 600 * T, 0, 0 }, 600, 0, nullptr, 0, T > 1, 1.6f, ArcSolo::Close, 1 / 30.f, P); }
		Check(std::hypot(FA.Center.X - FB.Center.X, FA.Dist - FB.Dist) < 60, "camera solo : change avec le nombre d'images par seconde");
	}
	// le demi-tour : il courait vers le fond, il revient vers la caméra. Jamais moins de place devant lui que l'ancienne caméra en pleine course
	for (const ArcSolo::FLens& Lens : { ArcSolo::Close, ArcSolo::Wide }) for (float Aspect : { 1.6f, 16.f / 9 })
	{
		ArcSolo::FView V; float P, VX = 0, SX, SY, Least = 1e9f; ArcCouchFrame::FPoint H{ 0, 0, 0 };
		for (int k = 0; k < 360; ++k)
		{
			VX += ((k < 180 ? 600 : -600) - VX) * (1 - std::exp(-0.2f)); H.X += VX / 60;
			const auto F = V.Step(H, VX, 0, nullptr, 0, false, Aspect, Lens, 1 / 60.f, P);
			if (k < 180) continue;
			float D = 0; for (SY = 0; SY > -1 && D < 3000; D += 5) ArcCouchFrame::ToScreen({ H.X - D, H.Y, 0 }, F, Aspect, SX, SY, { P, 0 });
			Least = std::min(Least, D);
		}
		printf("demi-tour vers la camera, ecran %.2f : %.0f cm visibles au moins\n", Aspect, Least);
		Check(Least > 600, "camera solo : trop peu de place apres un demi-tour");
	}
	// derrière un obstacle : le torse du héros, à chaque place libre, en promenade
	int Free = 0, Behind[3] = {}; std::string Where;
	for (float X = -M.Hx; X < M.Hx; X += 50) for (float Y = -M.Hx; Y < M.Hx; Y += 50)
	{
		if (!M.Free(X, Y, 45)) continue;
		++Free;
		const ArcCouchFrame::FPoint H{ X, Y, 0 };
		int n = 0;
		for (const ArcSolo::FLens& Lens : { ArcSolo::Close, ArcSolo::Wide })
		{
			ArcSolo::FView V; float Pitch; const auto F = V.Step(H, 0, 0, nullptr, 0, false, 1.6f, Lens, 0.01f, Pitch);
			Behind[n++] += Hidden(M, { X, Y, 110 }, EyeOf(F, Pitch));
		}
		Behind[2] += Hidden(M, { X, Y, 110 }, EyeOf(ArcOuest::Frame(&H, 1, 1.6f, 0), ArcCouchFrame::PitchDeg));
	}
	printf("camera solo : voit au plus a %.0f cm ; %.0f cm libres sous le heros quand il descend, au-dessus des sorts ; %.0f %% des ennemis a moins de 13 m a l'image ; a-coup %.0f cm/s, angle %.1f degres/s\n", Far, Below, 100.f * Shown / std::max(1L, Asked), Jolt, Turn);
	printf("torse du heros cache : proche %.2f %%, large %.2f %%, ancienne %.2f %% des places\n", 100.f * Behind[0] / Free, 100.f * Behind[1] / Free, 100.f * Behind[2] / Free);
}

static void Json(const FMap& M, FPt H, float Fight, int Lens)
{
	const ArcCouchFrame::FPoint Me{ H.X, H.Y, 0 };
	ArcCouchFrame::FFrame F = ArcOuest::Frame(&Me, 1, 16.f / 9, Fight); float Pitch = ArcCouchFrame::PitchDeg;
	if (Lens >= 0)
	{
		// après dix secondes sur place, tournée vers le camp le plus proche au combat
		std::vector<ArcCouchFrame::FPoint> Foes; ArcSolo::FView View;
		if (Fight > 0) for (const FCamp& K : M.Camps) if (std::hypot(K.P.X - H.X, K.P.Y - H.Y) < 2600) for (int k = 0; k < 4; ++k) Foes.push_back({ K.P.X + 180 * std::cos(k * 1.3f), K.P.Y + 180 * std::sin(k * 1.3f), 0 });
		for (int k = 0; k < 600; ++k) F = View.Step(Me, 0, 0, Foes.data(), int(Foes.size()), Fight > 0, 16.f / 9, Lens ? ArcSolo::Wide : ArcSolo::Close, 1 / 60.f, Pitch);
	}
	const float A = ArcCouchFrame::Rad(Pitch);
	auto Items = [](const std::vector<FItem>& L) { for (size_t i = 0; i < L.size(); ++i) printf("%s[\"%s\",%.1f,%.1f,%.1f,%.1f,%.3f,%.3f,%.3f]", i ? ",\n" : "", L[i].Name, L[i].X, L[i].Y, L[i].Z, L[i].Yaw, L[i].SX, L[i].SY, L[i].SZ); };
	printf("{\"toujours\":["); Items(M.Items); printf("],\n\"quartiers\":[");
	for (size_t q = 0; q < M.Quarters.size(); ++q) { printf("%s{\"nom\":\"%s\",\"dist\":%.0f,\"items\":[", q ? ",\n" : "", M.Quarters[q].Id, ArcOuest::Gap(M.Quarters[q], H.X, H.Y)); Items(M.Quarters[q].Items); printf("]}"); }
	printf("],\n\"caisses\":["); for (size_t i = 0; i < M.Stashes.size(); ++i) printf("%s[\"%s\",%.0f,%.0f,%.0f]", i ? "," : "", ArcCasse::Of(M.Stashes[i].Kind).Name, M.Stashes[i].P.X, M.Stashes[i].P.Y, M.Stashes[i].Yaw);
	printf("],\n\"camps\":["); for (size_t i = 0; i < M.Camps.size(); ++i) printf("%s[%.0f,%.0f,%d,%d,%d,%d]", i ? "," : "", M.Camps[i].P.X, M.Camps[i].P.Y, M.Camps[i].Revolvers, M.Camps[i].Rifles, M.Camps[i].Bombers, M.Camps[i].Bones);
	printf("],\n\"gens\":["); for (size_t i = 0; i < M.Folks.size(); ++i) printf("%s[\"%s\",\"%s\",%.0f,%.0f,%.0f]", i ? "," : "", M.Folks[i].Id, M.Folks[i].Model, M.Folks[i].P.X, M.Folks[i].P.Y, M.Folks[i].Yaw);
	printf("],\n\"sols\":["); for (size_t i = 0; i < M.Ground.size(); ++i) printf("%s[%.0f,%.0f,%.0f,%.0f]", i ? "," : "", M.Ground[i].X0, M.Ground[i].X1, M.Ground[i].Y0, M.Ground[i].Y1);
	printf("],\n\"posts\":["); for (size_t i = 0; i < M.Posts.size(); ++i) printf("%s[%.0f,%.0f,%.0f,%.0f]", i ? "," : "", M.Posts[i].X, M.Posts[i].Y, M.Posts[i].R, M.Posts[i].H);
	printf("],\n\"murs\":["); for (size_t i = 0; i < M.Inner.size(); ++i) { const FWall& W = M.Inner[i]; printf("%s[%.0f,%.0f,%.0f,%.0f,%.0f,%.0f]", i ? "," : "", W.A.X, W.A.Y, W.B.X, W.B.Y, W.T, W.H); }
	printf("],\n\"angle\":%.1f,\"oeil\":[%.1f,%.1f,%.1f]}\n", Pitch, F.Center.X - std::cos(A) * F.Dist, F.Center.Y, F.Center.Z + std::sin(A) * F.Dist);
}

int main(int C, char** V)
{
	FMap M; Generate(M, 1, OuestFloor);
	if (C > 3 && !strcmp(V[1], "json")) { Json(M, { float(atof(V[2])), float(atof(V[3])) }, C > 4 && !strcmp(V[4], "combat") ? 1.f : 0.f, C > 5 ? atoi(V[5]) : -1); return 0; }
	{
		FMap Other; Generate(Other, 987, OuestFloor);
		Check(Other.Posts.size() == M.Posts.size() && Other.Stashes.size() == M.Stashes.size(), "la carte change avec la graine");
	}
	Check(KindOf(OuestFloor) == EKind::Ouest && int(M.Quarters.size()) == ArcOuest::Quarters, "trois quartiers");

	// ----- Les numéros gardés par la sauvegarde -----
	std::set<std::string> Names; std::set<std::pair<int, int>> Crates, Camps; std::map<int, int> PerCrate, PerCamp;
	for (const FQuarter& Q : M.Quarters) Check(Q.Id[0] && Names.insert(Q.Id).second, "nom de quartier vide ou en double");
	for (const FStash& S : M.Stashes)
	{
		Check(S.Id > 0 && Crates.insert({ S.Quarter, S.Id }).second, "numero de caisse en double"); ++PerCrate[S.Quarter];
		const float R = ArcCasse::Of(S.Kind).R;
		if (S.Kind == ArcCasse::Porte) { Check(M.Free(S.P.X - R, S.P.Y, 60) && M.Free(S.P.X + 2 * R, S.P.Y, 60), "porte bouchee" + At(S.P)); continue; }
		Check(M.Free(S.P.X, S.P.Y, R), "caisse dans un obstacle" + At(S.P));
		Check(ArcOuest::Gap(M.Quarters[S.Quarter].Box, S.P.X, S.P.Y) <= 0, "caisse hors de son quartier" + At(S.P));
		for (const FStash& O : M.Stashes) if (&O != &S) Check(std::hypot(O.P.X - S.P.X, O.P.Y - S.P.Y) > R + ArcCasse::Of(O.Kind).R, "deux caisses l'une dans l'autre" + At(S.P));
	}
	for (const FCamp& K : M.Camps)
	{
		Check(K.Id > 0 && Camps.insert({ K.Quarter, K.Id }).second, "numero de camp en double"); ++PerCamp[K.Quarter];
		Check(M.Free(K.P.X, K.P.Y, 260), "camp encombre" + At(K.P));
		Check(ArcOuest::Gap(M.Quarters[K.Quarter], K.P.X, K.P.Y) <= 0, "camp hors de son quartier" + At(K.P));
		for (const FStash& S : M.Stashes) if (S.Kind != ArcCasse::Porte) Check(std::hypot(S.P.X - K.P.X, S.P.Y - K.P.Y) > 480, "camp qui casserait une caisse en flanant" + At(K.P));
		for (const FQuarter& Q : M.Quarters) Check(std::hypot(Q.In.X - K.P.X, Q.In.Y - K.P.Y) > 1500, "camp pres d'une arrivee" + At(K.P));
	}
	std::set<std::string> People;
	for (const FFolk& P : M.Folks)
	{
		Check(People.insert(P.Id).second, "habitant en double");
		Check(ArcOuest::Gap(M.Quarters[P.Quarter].Box, P.P.X, P.P.Y) <= 0, "habitant hors de son quartier" + At(P.P));
		int Round = 0; for (int k = 0; k < 24; ++k) Round += M.Free(P.P.X + 150 * std::cos(k * 0.2618f), P.P.Y + 150 * std::sin(k * 0.2618f), 45);
		Check(Round == 24, "on ne fait pas le tour d'un habitant" + At(P.P));
		for (const FStash& S : M.Stashes) Check(std::hypot(S.P.X - P.P.X, S.P.Y - P.P.Y) > 300, "habitant contre une caisse" + At(P.P));
		for (const FCamp& K : M.Camps) Check(std::hypot(K.P.X - P.P.X, K.P.Y - P.P.Y) > 2000, "habitant trop pres d'un camp" + At(P.P));
	}
	for (const FQuarter& Q : M.Quarters) { Check(M.Free(Q.In.X, Q.In.Y, 170), "arrivee encombree" + At(Q.In)); Check(ArcOuest::Gap(Q.Box, Q.In.X, Q.In.Y) <= 0, "arrivee hors du quartier"); }

	// ----- Les cases d'obstacles disent la même chose que la liste entière -----
	ArcOuest::FPlanner Dice{ M };
	for (int k = 0; k < 200000; ++k)
	{
		const float X = Dice.R(-M.Hx, M.Hx), Y = Dice.R(-M.Hx, M.Hx), R = Dice.R(20, 300);
		bool bFree = M.OuterGap(X, Y) >= R && M.At(X, Y) != ECell::Vide;
		for (const FPost& P : M.Posts) bFree &= std::hypot(P.X - X, P.Y - Y) >= P.R + R;
		for (const FWall& W : M.Inner)
		{
			const float Dx = W.B.X - W.A.X, Dy = W.B.Y - W.A.Y, T = std::min(1.f, std::max(0.f, ((X - W.A.X) * Dx + (Y - W.A.Y) * Dy) / (Dx * Dx + Dy * Dy)));
			bFree &= std::hypot(W.A.X + Dx * T - X, W.A.Y + Dy * T - Y) - W.T >= R;
		}
		Check(bFree == M.Free(X, Y, R), "obstacle oublie" + At({ X, Y }));
	}
	// au bord du sol, il y a toujours un mur : personne ne sort de la carte
	for (int k = 0; k < 60000; ++k)
	{
		const float X = Dice.R(-M.Hx, M.Hx), Y = Dice.R(-M.Hx, M.Hx), A = Dice.R(0, 6.28f);
		if (!M.Free(X, Y, 32)) continue;
		const float X1 = X + 12 * std::cos(A), Y1 = Y + 12 * std::sin(A);
		if (M.At(X1, Y1) == ECell::Vide) Check(false, "sortie de la carte" + At({ X, Y }));
	}
	for (float R : { 32.f, 45.f, 78.f }) Linked(M, R);

	// ----- La caméra : le héros à l'image, et rien de visible au-delà de MustAt -----
	float Seen = 0;
	for (float Aspect : { 1.6f, 16.f / 9, 2.39f }) for (float Fight : { 0.f, 0.5f, 1.f })
	{
		const ArcCouchFrame::FPoint H{ 1000, -2000, 0 };
		const ArcCouchFrame::FFrame F = ArcOuest::Frame(&H, 1, Aspect, Fight);
		float SX, SY;
		ArcCouchFrame::ToScreen(H, F, Aspect, SX, SY); Check(std::fabs(SX) < 0.2f && SY > -0.5f && SY < 0.2f, "heros mal place a l'image");
		for (float A = 0; A < 6.28f; A += 0.01f) for (float D = 500; D < 9000; D += 25)
		{
			// au sol, et au pied d'une chose haute : dès qu'un point sort de l'image par le haut, ce qui est plus loin est caché aussi
			const ArcCouchFrame::FPoint P{ H.X + D * std::cos(A), H.Y + D * std::sin(A), 0 };
			ArcCouchFrame::ToScreen(P, F, Aspect, SX, SY);
			if (std::fabs(SX) < 1 && std::fabs(SY) < 1 && P.X > F.Center.X - F.Dist * 0.84f) Seen = std::max(Seen, D);
		}
	}
	Solo(M, Seen);
	Check(Seen < ArcOuest::MustAt, "la camera voit plus loin que MustAt");
	Check(ArcOuest::MustAt < ArcOuest::LoadAt && ArcOuest::LoadAt < ArcOuest::DropAt, "distances de chargement dans le desordre");

	// ----- Combien de quartiers à la fois -----
	int Most = 0; std::map<int, int> Share; float Ground = 0;
	for (float X = -M.Hx; X < M.Hx; X += 100) for (float Y = -M.Hx; Y < M.Hx; Y += 100)
	{
		if (M.At(X, Y) == ECell::Vide) continue;
		int N = 0; for (const FQuarter& Q : M.Quarters) N += ArcOuest::Gap(Q, X, Y) < ArcOuest::LoadAt;
		++Share[N]; ++Ground; Most = std::max(Most, N);
	}

	// ----- Traverser, à toutes les tailles -----
	FNav Nav; int Moves = 0, Stuck = 0, Walks = 0; float Long = 0;
	for (int a = 0; a < ArcOuest::Quarters; ++a) for (int b = 0; b < ArcOuest::Quarters; ++b) for (float R : { 32.f, 42.f, 75.f })
	{
		if (a == b) continue;
		// d'un quartier à l'autre, on vise le passage, comme un joueur
		const FPt From = M.Quarters[a].In, To = M.Quarters[b].In;
		std::vector<FPt> Way;
		if (a + b == ArcOuest::Place + ArcOuest::Camp) { Way = { { -ArcOuest::Mid, 0 }, To }; }
		else { const float Y = (a == ArcOuest::Place || b == ArcOuest::Place) ? -ArcOuest::PassY : ArcOuest::PassY; Way = { { 0, Y }, To }; }
		FPt P = From; float D = 0;
		for (const FPt& G : Way) { const float L = Walk(M, Nav, P, G, R, Moves); if (L < 0) { D = -1; break; } D += L; P = G; }
		++Walks; if (D < 0) { ++Stuck; printf("coince de %s a %s, rayon %.0f\n", M.Quarters[a].Id, M.Quarters[b].Id, R); } else Long = std::max(Long, D);
	}
	for (int k = 0; k < 300; ++k)
	{
		const int q = k % ArcOuest::Quarters; const FRect& B = M.Quarters[q].Box; const float R = k % 2 ? 42.f : 75.f;
		const FPt A = M.Safe({ Dice.R(B.X0, B.X1), Dice.R(B.Y0, B.Y1) }, R), Z = M.Safe({ A.X + Dice.R(-3000, 3000), A.Y + Dice.R(-3000, 3000) }, R);
		if (ArcOuest::QuarterAt(M, A.X, A.Y) != ArcOuest::QuarterAt(M, Z.X, Z.Y)) continue;
		++Walks; if (Walk(M, Nav, A, Z, R, Moves) < 0) { ++Stuck; printf("coince rayon %.0f%s ->%s\n", R, At(A).c_str(), At(Z).c_str()); }
	}

	// ----- L'eau et le feu suivent aussi -----
	ArcElem::FField Field;
	Field.MidX = 4700; Field.MidY = 100;
	auto T = std::chrono::steady_clock::now(); Field.Build(M); const double Fire = Ms(T);
	Field.Spill(7000, 1200, 150, 1); Field.Advance(0.2f);
	FRect B; Check(Field.AnyWet(7000, 1200, 60) && Field.Bounds(B) && B.X0 < 7000 && B.X1 > 7000 && B.Y0 < 1200 && B.Y1 > 1200, "une flaque au bout de la carte");
	Check(Field.At(-4000, 0) < 0, "hors de la grille : rien");
	Field.MidX = Field.MidY = 0;
	T = std::chrono::steady_clock::now(); for (int k = 0; k < 20; ++k) Nav.Build(M); const double Paths = Ms(T) / 20;

	for (size_t q = 0; q < M.Quarters.size(); ++q)
	{
		std::set<std::string> Models; for (const FItem& It : M.Quarters[q].Items) Models.insert(It.Name);
		printf("%-12s %3zu elements, %2zu modeles, %d caisses, %d camps\n", M.Quarters[q].Id, M.Quarters[q].Items.size(), Models.size(), PerCrate[int(q)], PerCamp[int(q)]);
	}
	printf("%zu obstacles, %zu murs ; la camera voit au plus a %.0f cm (charge des %.0f)\n", M.Posts.size(), M.Inner.size(), Seen, ArcOuest::LoadAt);
	for (auto& S : Share) printf("%d quartier(s) charges sur %.0f %% du terrain\n", S.first, 100 * S.second / Ground);
	printf("chemins refaits en %.1f ms, sol des elements en %.1f ms\n%d trajets, %d coinces, le plus long entre deux quartiers %.0f m ; %d fautes\n", Paths, Fire, Walks, Stuck, Long / 100, Bad);
	return Bad || Stuck;
}
