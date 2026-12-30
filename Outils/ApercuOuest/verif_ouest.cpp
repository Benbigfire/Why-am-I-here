// Vérifie la grande carte de l'Ouest sans Unreal, et l'écrit en JSON pour l'aperçu.
//   g++ -O2 -std=c++20 -I../../Source/Arcanes verif_ouest.cpp ../../Source/Arcanes/ArcMapCore.cpp ../../Source/Arcanes/ArcElementsCore.cpp -o /tmp/verif_ouest
//   /tmp/verif_ouest                      vérifie tout
//   /tmp/verif_ouest plan | camera        l'un ou l'autre seulement : les lancer ensemble va deux fois plus vite
//   /tmp/verif_ouest json X Y calme|combat [0|1]    écrit la carte et la caméra pour un héros en X, Y ; 0, 1 : caméra solo proche, large
#include "ArcCasseCore.h"
#include "ArcElementsCore.h"
#include "ArcMapCore.h"
#include "ArcOuestCore.h"
#include "ArcOuestView.h"
#include "ArcSoloCore.h"
#include <algorithm>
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
static float Walk(FMap& M, FNav& Nav, FPt P, FPt To, float R, int& Moves)
{
	float Long = 0;
	M.MidX = P.X; M.MidY = P.Y; Nav.Build(M);
	for (int k = 0; k < 4000; ++k)
	{
		if (std::hypot(P.X - To.X, P.Y - To.Y) < 70) return Long;
		if (std::max(std::abs(P.X - M.MidX), std::abs(P.Y - M.MidY)) > ArcOuest::NavStep) { M.MidX = P.X; M.MidY = P.Y; Nav.Build(M); ++Moves; }
		const FPt A = Nav.Steer(P, To, R);
		const float A0 = std::atan2(A.Y - P.Y, A.X - P.X);
		bool bMoved = false;
		for (float O : { 0.f, 0.35f, -0.35f, 0.7f, -0.7f, 1.05f, -1.05f, 1.4f, -1.4f })
		{
			const FPt Q{ P.X + std::cos(A0 + O) * 12 * std::cos(O), P.Y + std::sin(A0 + O) * 12 * std::cos(O) };
			if (!M.Free(Q.X, Q.Y, R)) continue;
			P = Q; Long += 12; bMoved = true; break;
		}
		if (!bMoved) break;
	}
	printf("  arrete en%s\n", At(P).c_str());
	return -1;
}

/** Tout le terrain libre pour ce corps est-il d'un seul tenant ? Pas de 25 cm. */
/** Une cave n'a pas de façade, et n'est reliée à rien : on y descend par une trappe. */
static bool IsCellar(const FHouse& H) { return !H.Front[0]; }
static bool Indoor(const FMap& M, float X, float Y) { for (const FHouse& H : M.Houses) if (ArcOuest::Gap(H, X, Y) < 90) return true; return false; }
static void Linked(const FMap& M, float R)
{
	const int K = int(2 * M.Hx / 25);
	std::vector<char> F(size_t(K) * K);
	int Total = 0, Seen = 0;
	auto X = [&](int a) { return -M.Hx + (a + 0.5f) * 25; };
	for (int a = 0; a < K * K; ++a) Total += F[a] = M.CellarAt(X(a / K), X(a % K)) < 0 && M.Free(X(a / K), X(a % K), R) && (R < 70 || !Indoor(M, X(a / K), X(a % K))); // un ogre n'entre pas dans les maisons
	std::vector<int> Q{ int((M.Hero.X + M.Hx) / 25) * K + int((M.Hero.Y + M.Hx) / 25) };
	F[Q[0]] = 0;
	while (!Q.empty()) { const int a = Q.back(); Q.pop_back(); ++Seen; for (int d : { -K, K, -1, 1 }) { const int b = a + d; if (b >= 0 && b < K * K && F[b]) { F[b] = 0; Q.push_back(b); } } }
	// une seule fois par poche, avec le bâtiment et la place dans son repère
	std::string Where; std::vector<FPt> Told;
	for (int a = 0; a < K * K && Where.size() < 700; ++a) if (F[a])
	{
		const FPt P{ X(a / K), X(a % K) }; bool bNew = true;
		for (const FPt& O : Told) bNew &= std::hypot(O.X - P.X, O.Y - P.Y) > 250;
		if (!bNew) continue;
		bool bIn = false; int Size = 0;
		for (int i = -10; i <= 10; ++i) for (int j = -10; j <= 10; ++j) { const int b = a + i * K + j; Size += b >= 0 && b < K * K && F[b]; }
		for (const FHouse& H : M.Houses) bIn |= ArcOuest::Gap(H, P.X, P.Y) <= 0;
		if (Size < (bIn ? 40 : 6)) { for (int i = -10; i <= 10; ++i) for (int j = -10; j <= 10; ++j) { const int b = a + i * K + j; if (b >= 0 && b < K * K && F[b]) { F[b] = 0; ++Seen; } } continue; } // derrière un meuble, sans danger
		Told.push_back(P); Where += At(P);
		for (const FHouse& H : M.Houses) if (ArcOuest::Gap(H, P.X, P.Y) <= 0) { float U, D; ArcOuest::Local(H, P.X, P.Y, U, D); Where += std::string("=") + H.Id + At({ U, D }); }
	}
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
		if (W.House >= 0) continue; // il s'aplatit (Covers)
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

/** Ce que AArcDistillerie pose dans la distillerie. */
static void Machines(const FMap& M, const FDistil& K)
{
	struct { const char* Name; ArcDistillerie::FSpot S; float Z; } L[] = { { "distillerie_chaudron", ArcDistillerie::Cauldron, 0 }, { "sorcier_bonbon", ArcDistillerie::Hostage, 0 }, { "distillerie_alambic", ArcDistillerie::Still, 0 }, { "distillerie_presse", ArcDistillerie::Press, 0 }, { "distillerie_guirlande", ArcDistillerie::Garland, ArcDistillerie::GarlandZ }, { "distillerie_boulet", ArcDistillerie::Ball, 0 }, { "bonbon_magique", ArcDistillerie::Sweet[0], 40 }, { "bonbon_magique", ArcDistillerie::Sweet[1], 40 } };
	printf(",\"mobiles\":[");
	for (const auto& T : L) { const FPt A = ArcOuest::At(M.Houses[K.House], T.S.V, T.S.U); printf("%s[\"%s\",%.1f,%.1f,%.1f,%.1f]", &T == L ? "" : ",", T.Name, A.X, A.Y, K.Z + T.Z, K.Yaw - 180 + T.S.Yaw); }
	printf("]");
}

/** Ce que AArcPrison pose dans une cellule : fermée, ou ARC_LIBRE=1 pour la voir ouverte. */
static void Prison(const FJail& K)
{
	const bool bFree = std::getenv("ARC_LIBRE") != nullptr; const FPt In = ArcOuest::Into(K.Yaw);
	printf(",\"mobiles\":[[\"western_grille\",%.1f,%.1f,%.1f,%.1f]", K.Gate.X - In.Y * 62, K.Gate.Y + In.X * 62, K.Z, K.Yaw - (bFree ? 100.f : 0.f));
	for (const FCaptive& C : K.Captives) printf(",[\"%s\",%.1f,%.1f,%.1f,%.1f]", C.Model, bFree ? C.Out.X : C.P.X, bFree ? C.Out.Y : C.P.Y, K.Z, K.Yaw);
	printf("]");
}

/** Ce que AArcTrappe pose dans un bâtiment : le volet fermé, ou ARC_TRAPPE=1 pour le voir levé. */
static void Trap(const FMap& M, const FCellar& K)
{
	const bool bOpen = std::getenv("ARC_TRAPPE") != nullptr; const FHouse& H = M.Houses[K.Top];
	float U, D; ArcOuest::Local(H, K.Trap.X, K.Trap.Y, U, D); const FPt A = ArcOuest::At(H, U, D + ArcOuest::TrapHalf);
	printf(",\"mobiles\":[[\"%s\",%.1f,%.1f,%.1f,%.1f]]", bOpen ? "cave_trou" : "cave_volet", A.X, A.Y, H.Z + ArcOuest::TrapUp, H.Yaw);
}

static void Json(const FMap& M, FPt H, float Fight, int Lens)
{
	const ArcCouchFrame::FPoint Me{ H.X, H.Y, M.FloorAt(H.X, H.Y) };
	if (FILE* O = fopen((std::getenv("ARC_RELIEF") ? std::getenv("ARC_RELIEF") : "/tmp/relief.bin"), "wb")) { fwrite(&M.ReliefN, 4, 1, O); fwrite(M.Relief.data(), 4, M.Relief.size(), O); fwrite(M.Trodden.data(), 1, M.Trodden.size(), O); fclose(O); }
	ArcCouchFrame::FFrame F = ArcOuest::Frame(&Me, 1, 16.f / 9, Fight); float Pitch = ArcCouchFrame::PitchDeg;
	if (Lens >= 0)
	{
		// après dix secondes sur place, tournée vers le camp le plus proche au combat
		std::vector<ArcCouchFrame::FPoint> Foes; ArcSolo::FView View;
		if (Fight > 0) for (const FCamp& K : M.Camps) if (std::hypot(K.P.X - H.X, K.P.Y - H.Y) < 2600) for (int k = 0; k < 4; ++k) Foes.push_back({ K.P.X + 180 * std::cos(k * 1.3f), K.P.Y + 180 * std::sin(k * 1.3f), Me.Z });
		for (int k = 0; k < 600; ++k) F = View.Step(Me, 0, 0, Foes.data(), int(Foes.size()), Fight > 0, 16.f / 9, Lens ? ArcSolo::Wide : ArcSolo::Close, 1 / 60.f, Pitch);
	}
	const float A = ArcCouchFrame::Rad(Pitch);
	auto Items = [](const std::vector<FItem>& L) { for (size_t i = 0; i < L.size(); ++i) printf("%s[\"%s\",%.1f,%.1f,%.1f,%.1f,%.3f,%.3f,%.3f]", i ? ",\n" : "", L[i].Name, L[i].X, L[i].Y, L[i].Z, L[i].Yaw, L[i].SX, L[i].SY, L[i].SZ); };
	printf("{\"rivieres\":["); for (size_t i = 0; i < M.Rivers.size(); ++i) { const FRiver& R = M.Rivers[i]; printf("%s{\"demi\":%.0f,\"z\":%.1f,\"ligne\":[", i ? "," : "", R.Half, R.Z); for (size_t k = 0; k < R.Line.size(); ++k) printf("%s[%.0f,%.0f]", k ? "," : "", R.Line[k].X, R.Line[k].Y); printf("]}"); } printf("],\n");
	printf("\"toujours\":["); Items(M.Items); printf("],\n\"quartiers\":[");
	for (size_t q = 0; q < M.Quarters.size(); ++q) { printf("%s{\"nom\":\"%s\",\"dist\":%.0f,\"items\":[", q ? ",\n" : "", M.Quarters[q].Id, ArcOuest::Gap(M.Quarters[q], H.X, H.Y)); Items(M.Quarters[q].Items); printf("]}"); }
	printf("],\n\"caisses\":["); for (size_t i = 0; i < M.Stashes.size(); ++i) printf("%s[\"%s\",%.0f,%.0f,%.0f,%.2f]", i ? "," : "", ArcCasse::Of(M.Stashes[i].Kind).Name, M.Stashes[i].P.X, M.Stashes[i].P.Y, M.Stashes[i].Yaw, M.Stashes[i].Wide);
	printf("],\n\"camps\":["); for (size_t i = 0; i < M.Camps.size(); ++i) printf("%s[%.0f,%.0f,%d,%d,%d,%d]", i ? "," : "", M.Camps[i].P.X, M.Camps[i].P.Y, M.Camps[i].Revolvers, M.Camps[i].Rifles, M.Camps[i].Bombers, M.Camps[i].Bones);
	printf("],\n\"gens\":["); for (size_t i = 0; i < M.Folks.size(); ++i) printf("%s[\"%s\",\"%s\",%.0f,%.0f,%.0f]", i ? "," : "", M.Folks[i].Id, M.Folks[i].Model, M.Folks[i].P.X, M.Folks[i].P.Y, M.Folks[i].Yaw);
	printf("],\n\"pate\":["); for (size_t i = 0; i < M.Clays.size(); ++i) { const FClay& P = M.Clays[i]; printf("%s[%.0f,%.0f,%d", i ? "," : "", P.P.X, P.P.Y, P.bBig ? 1 : 0); for (int b = 0; b < P.Num; ++b) printf(",%d", P.Balls[b]); printf("]"); }
	printf("],\n\"armes\":["); for (size_t i = 0; i < M.Relics.size(); ++i) printf("%s[\"%s\",%.0f,%.0f]", i ? "," : "", M.Relics[i].Shape, M.Relics[i].P.X, M.Relics[i].P.Y);
	printf("],\n\"sols\":["); for (size_t i = 0; i < M.Ground.size(); ++i) printf("%s[%.0f,%.0f,%.0f,%.0f]", i ? "," : "", M.Ground[i].X0, M.Ground[i].X1, M.Ground[i].Y0, M.Ground[i].Y1);
	printf("],\n\"posts\":["); for (size_t i = 0; i < M.Posts.size(); ++i) printf("%s[%.0f,%.0f,%.0f,%.0f]", i ? "," : "", M.Posts[i].X, M.Posts[i].Y, M.Posts[i].R, M.Posts[i].H);
	printf("],\n\"murs\":["); for (size_t i = 0; i < M.Inner.size(); ++i) { const FWall& W = M.Inner[i]; printf("%s[%.0f,%.0f,%.0f,%.0f,%.0f,%.0f]", i ? "," : "", W.A.X, W.A.Y, W.B.X, W.B.Y, W.T, W.H); }
	printf("],\n\"maisons\":["); for (size_t i = 0; i < M.Houses.size(); ++i) { const FHouse& B = M.Houses[i]; printf("%s{\"nom\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"yaw\":%.1f,\"front\":\"%s\",\"s\":[%.3f,%.3f,%.3f],\"w\":%.0f,\"d\":%.0f,\"fermee\":%d,\"etat\":%d,\"items\":[", i ? ",\n" : "", B.Id, B.Door.X, B.Door.Y, B.Z, B.Yaw, B.Front, B.SX, B.SY, B.SZ, B.Wide, B.Deep, B.Passage, ArcOuest::Inside(M, B, H.X, H.Y, false) ? 2 : ArcOuest::Covers(B, { H.X, H.Y, Me.Z + 110 }, { F.Center.X - std::cos(A) * F.Dist, F.Center.Y, F.Center.Z + std::sin(A) * F.Dist }, B.High, 60) ? 1 : 0); Items(B.Items); printf("]"); for (const FDistil& K : M.Distils) if (K.House == int(i)) Machines(M, K); for (const FJail& K : M.Jails) if (K.House == int(i)) Prison(K); for (const FCellar& K : M.Cellars) if (K.Top == int(i)) Trap(M, K); printf("}"); }
	printf("],\n\"angle\":%.1f,\"oeil\":[%.1f,%.1f,%.1f]}\n", Pitch, F.Center.X - std::cos(A) * F.Dist, F.Center.Y, F.Center.Z + std::sin(A) * F.Dist);
}

/** Pour toits.py : l'œil de la caméra solo par rapport au héros, les bâtiments, et les places libres du dehors (dernier nombre : 1 sur un chemin). */
static void Roofs(const FMap& M)
{
	const ArcCouchFrame::FPoint Me{ 0, 0, 0 };
	printf("{\"yeux\":[");
	for (const ArcSolo::FLens& Lens : { ArcSolo::Close, ArcSolo::Wide })
	{
		ArcSolo::FView View; ArcCouchFrame::FFrame F{}; float Pitch = 0;
		for (int k = 0; k < 600; ++k) F = View.Step(Me, 0, 0, nullptr, 0, false, 1.6f, Lens, 1 / 60.f, Pitch);
		const ArcCouchFrame::FPoint E = EyeOf(F, Pitch);
		printf("%s[%.1f,%.1f,%.1f,%.2f]", Lens.Calm == ArcSolo::Close.Calm ? "" : ",", E.X, E.Y, E.Z, Pitch);
	}
	printf("],\n\"maisons\":["); bool bFirst = true;
	for (const FHouse& B : M.Houses) if (!IsCellar(B)) { printf("%s[\"%s\",\"%s\",%.1f,%.1f,%.1f,%.1f,%.3f,%.3f,%.3f,\"%s\"]", bFirst ? "" : ",\n", B.Id, B.Front, B.Door.X, B.Door.Y, B.Z, B.Yaw, B.SX, B.SY, B.SZ, ArcOuest::Ids[B.Quarter]); bFirst = false; }
	printf("],\n\"places\":["); bFirst = true;
	for (float X = -M.Hx; X < M.Hx; X += 100) for (float Y = -M.Hx; Y < M.Hx; Y += 100)
	{
		if (M.CellarAt(X, Y) >= 0 || !M.Free(X, Y, 45)) continue;
		float Near = 1e9f; for (const FHouse& B : M.Houses) if (!IsCellar(B)) Near = std::min(Near, ArcOuest::Gap(B, X, Y));
		if (Near <= 0 || Near > 2200) continue;
		const int I = int((X - M.ReliefFrom) / M.ReliefStep + 0.5f), J = int((Y - M.ReliefFrom) / M.ReliefStep + 0.5f);
		printf("%s[%.0f,%.0f,%.0f,%d]", bFirst ? "" : ",", X, Y, M.FloorAt(X, Y), M.Trodden[size_t(I) * M.ReliefN + J] >= 110); bFirst = false;
	}
	printf("]}\n");
}

int main(int C, char** V)
{
	const auto T0 = std::chrono::steady_clock::now();
	FMap M; Generate(M, 1, OuestFloor);
	const double Planned = Ms(T0);
	if (C > 1 && !strcmp(V[1], "toits")) { Roofs(M); return 0; }
	if (C > 3 && !strcmp(V[1], "json")) { for (FPassage& P : M.Passages) P.bOpen = P.Kind == EPassage::Porte && std::hypot((P.A.X + P.B.X) / 2 - atof(V[2]), (P.A.Y + P.B.Y) / 2 - atof(V[3])) < 900; Json(M, { float(atof(V[2])), float(atof(V[3])) }, C > 4 && !strcmp(V[4], "combat") ? 1.f : 0.f, C > 5 ? atoi(V[5]) : -1); return 0; }
	{
		FMap Other; Generate(Other, 987, OuestFloor);
		Check(Other.Posts.size() == M.Posts.size() && Other.Stashes.size() == M.Stashes.size(), "la carte change avec la graine");
	}
	Check(KindOf(OuestFloor) == EKind::Ouest && int(M.Quarters.size()) == ArcOuest::Quarters, "treize quartiers");

	Check(std::any_of(M.Items.begin(), M.Items.end(), [](const FItem& I) { return !strcmp(I.Name, "desert_ciel"); }), "le ciel et le desert du lointain manquent");
	// ----- Les bâtiments et les passages -----
	std::set<std::string> Named;
	for (size_t i = 0; i < M.Houses.size(); ++i)
	{
		const FHouse& H = M.Houses[i];
		Check(Named.insert(H.Id).second, std::string("deux batiments du meme nom : ") + H.Id);
		if (IsCellar(H)) continue;
		Check(H.Yaw >= 90 && H.Yaw <= 270, std::string("porte de dos : ") + H.Id);
		for (size_t j = 0; j < i; ++j)
		{
			float Least = 1e9f;
			for (float U = -0.5f; U <= 0.5f; U += 0.05f) for (float D = 0; D <= 1; D += 0.05f) { const FPt P = ArcOuest::At(H, U * H.Wide, D * H.Deep); Least = std::min(Least, ArcOuest::Gap(M.Houses[j], P.X, P.Y)); }
			Check(Least > 170, std::string(H.Id) + " touche " + M.Houses[j].Id + ", " + std::to_string(int(Least)) + " cm");
		}
		for (float U = -0.5f; U <= 0.5f; U += 0.1f) for (float D = 0; D <= 1; D += 0.1f) { const FPt P = ArcOuest::At(H, U * H.Wide, D * H.Deep); Check(ArcOuest::Within(M, P.X + 150, P.Y) && ArcOuest::Within(M, P.X - 150, P.Y) && ArcOuest::Within(M, P.X, P.Y + 150) && ArcOuest::Within(M, P.X, P.Y - 150), std::string(H.Id) + " depasse de la carte"); }
		const FPt In = ArcOuest::At(H, H.DoorU, 120), Out = ArcOuest::At(H, H.DoorU, -170);
		Check(M.Free(In.X, In.Y, 45) && M.Free(Out.X, Out.Y, 78), std::string("entree encombree : ") + H.Id);
		Check(M.LineFree(Out, In, 45) == (H.Passage < 0), std::string("porte mal fermee ou bouchee : ") + H.Id);
	}
	for (const FPassage& P : M.Passages) if (P.Kind == EPassage::Pont) Check(!M.LineFree(P.A, P.B, 32), "pont deja ouvert");
	for (FPassage& P : M.Passages) P.bOpen = true;
	for (const FPassage& P : M.Passages) if (P.Kind == EPassage::Pont) Check(M.LineFree(P.A, P.B, 78) && std::fabs(M.ReliefAt(P.A.X, P.A.Y) - P.Z) < 25 && std::fabs(M.ReliefAt(P.B.X, P.B.Y) - P.Z) < 25, "pont ferme, ou bout du pont trop haut" + At(P.A));
	float Steep = 0, Lowest = 1e9f; FPt Where{};
	for (float X = -M.Hx + 50; X < M.Hx; X += 50) for (float Y = -M.Hx + 50; Y < M.Hx; Y += 50) if (M.Free(X, Y, 32))
	{
		const float Z = M.FloorAt(X, Y), G = std::hypot(M.ReliefAt(X + 50, Y) - Z, M.ReliefAt(X, Y + 50) - Z) / 50; Lowest = std::min(Lowest, Z);
		if (G > Steep) { bool bPont = false; for (const FPassage& P : M.Passages) bPont |= P.Kind == EPassage::Pont && std::min(std::hypot(P.A.X - X, P.A.Y - Y), std::hypot(P.B.X - X, P.B.Y - Y)) < 900; if (!bPont) { Steep = G; Where = { X, Y }; } }
	}
	printf("%zu batiments, %zu passages ; pente au plus %.0f degres%s, sol au plus bas %.0f\n", M.Houses.size(), M.Passages.size(), std::atan(Steep) * 57.3f, At(Where).c_str(), Lowest);
	Check(Steep < 0.65f, "pente trop raide" + At(Where)); Check(Lowest > 5, "sol sous 0 : l'eau et le feu n'y vont pas");

	// ----- Les numéros gardés par la sauvegarde -----
	std::set<std::string> Names; std::set<std::pair<int, int>> Crates, Camps; std::map<int, int> PerCrate, PerCamp;
	for (const FQuarter& Q : M.Quarters) Check(Q.Id[0] && Names.insert(Q.Id).second, "nom de quartier vide ou en double");
	for (const FStash& S : M.Stashes)
	{
		Check(S.Id > 0 && Crates.insert({ S.Quarter, S.Id }).second, "numero de caisse en double"); ++PerCrate[S.Quarter];
		const bool bDoor = ArcCasse::IsDoor(S.Kind);
		const float R = ArcCasse::Of(S.Kind).R;
		Check(bDoor || M.Free(S.P.X, S.P.Y, R), "caisse dans un obstacle" + At(S.P));
		{ const FPt On = M.Surface(S.P.X, S.P.Y); Check(ArcOuest::Gap(M.Quarters[S.Quarter].Box, On.X, On.Y) <= 0, "caisse hors de son quartier" + At(S.P)); }
		for (const FStash& O : M.Stashes) if (&O != &S) Check(std::hypot(O.P.X - S.P.X, O.P.Y - S.P.Y) > R + ArcCasse::Of(O.Kind).R, "deux caisses l'une dans l'autre" + At(S.P));
	}
	for (const FCamp& K : M.Camps)
	{
		Check(K.Id > 0 && Camps.insert({ K.Quarter, K.Id }).second, "numero de camp en double"); ++PerCamp[K.Quarter];
		const bool bIn = Indoor(M, K.P.X, K.P.Y);
		Check(M.Free(K.P.X, K.P.Y, bIn ? 110 : 260), "camp encombre" + At(K.P));
		Check(ArcOuest::Gap(M.Quarters[K.Quarter].Box, K.P.X, K.P.Y) <= 0, "camp hors de son quartier" + At(K.P));
		for (const FStash& S : M.Stashes) if (!bIn && !Indoor(M, S.P.X, S.P.Y)) Check(std::hypot(S.P.X - K.P.X, S.P.Y - K.P.Y) > 480, "camp qui casserait une caisse en flanant" + At(K.P));
		if (!bIn) for (const FQuarter& Q : M.Quarters) Check(std::hypot(Q.In.X - K.P.X, Q.In.Y - K.P.Y) > 1500, "camp pres d'une arrivee" + At(K.P));
	}
	for (const FJail& J : M.Jails)
	{
		Check(J.Id > 0 && Crates.insert({ J.Quarter, J.Id }).second, "numero de cellule deja pris");
		for (const FPassage& P : M.Passages) Check(P.Quarter != J.Quarter || P.Id != J.Id, "numero de cellule deja pris par un passage");
		Check(Camps.count({ J.Quarter, J.Camp }) == 1, "cellule sans geoliers");
		const FPt In = ArcOuest::Into(J.Yaw), G{ J.Gate.X - In.X * 110, J.Gate.Y - In.Y * 110 };
		Check(M.Free(G.X, G.Y, 45), "on ne peut pas se tenir devant la cellule" + At(G));
		for (const FCaptive& K : J.Captives) { Check(M.Free(K.Out.X, K.Out.Y, 40), std::string("pas de place pour ") + K.Model + " une fois libre" + At(K.Out)); Check(ArcOuest::Gap(M.Houses[J.House], K.P.X, K.P.Y) <= 0, "prisonnier hors du batiment"); }
	}
	// ----- Les caves : la trappe est cachée, l'échelle juste dessous, et tout ce qui est en bas s'atteint -----
	for (const FCellar& K : M.Cellars)
	{
		const FHouse &Top = M.Houses[K.Top], &In = M.Houses[K.House]; const std::string Name = In.Id;
		Check(K.Id > 0 && Crates.insert({ K.Quarter, K.Id }).second, "numero de trappe deja pris : " + Name);
		for (const FPassage& P : M.Passages) Check(P.Quarter != K.Quarter || P.Id != K.Id, "numero de trappe deja pris par un passage : " + Name);
		float U, D, U1, D1; ArcOuest::Local(Top, K.Trap.X, K.Trap.Y, U, D); ArcOuest::Local(In, K.Foot.X, K.Foot.Y, U1, D1);
		Check(std::hypot(U - U1, D - D1) < 1 && Top.Yaw == In.Yaw && Top.Wide == In.Wide && Top.Deep == In.Deep, "l'echelle n'est pas sous la trappe : " + Name);
		Check(ArcOuest::Gap(Top, K.Trap.X, K.Trap.Y) <= 0 && std::hypot(U - Top.DoorU, D) > 450, "trappe trop pres de la porte : " + Name);
		const FPt Over = M.Surface(K.Foot.X, K.Foot.Y); Check(std::hypot(Over.X - K.Trap.X, Over.Y - K.Trap.Y) < 1, "la surface n'est pas au-dessus : " + Name);
		Check(M.Free(K.Up.X, K.Up.Y, 45) && M.Free(K.Down.X, K.Down.Y, 45) && std::hypot(K.Up.X - K.Trap.X, K.Up.Y - K.Trap.Y) > 80, "pas de place a cote de la trappe ou de l'echelle : " + Name);
		Check(M.Free(K.Trap.X, K.Trap.Y, 30), "un meuble sur la trappe : " + Name);
		for (const FQuarter& Q : M.Quarters) Check(ArcOuest::Gap(Q, K.Foot.X, K.Foot.Y) > 5000, "cave visible de la ville : " + Name);
		Check(std::fabs(M.FloorAt(K.Foot.X, K.Foot.Y) - In.Z) < 1 && In.Z == ArcOuest::Base, "sol de la cave : " + Name);
		// de proche en proche depuis l'échelle, pas de 20 cm
		std::set<std::pair<int, int>> Seen; std::vector<std::pair<int, int>> Todo{ { 0, 0 } }; Seen.insert({ 0, 0 });
		const auto Spot = [&](int a, int b) { return FPt{ K.Down.X + a * 20.f, K.Down.Y + b * 20.f }; };
		while (!Todo.empty()) { const auto [a, b] = Todo.back(); Todo.pop_back(); for (int k = 0; k < 4; ++k) { const std::pair<int, int> N{ a + (k == 0) - (k == 1), b + (k == 2) - (k == 3) }; const FPt P = Spot(N.first, N.second); if (M.Free(P.X, P.Y, 42) && Seen.insert(N).second) { Check(M.CellarAt(P.X, P.Y) >= 0, "on sort de la cave : " + Name); Todo.push_back(N); } } }
		const auto Reach = [&](FPt P, float Near) { for (const auto& [a, b] : Seen) if (std::hypot(Spot(a, b).X - P.X, Spot(a, b).Y - P.Y) < Near) return true; return false; };
		int Finds = 0;
		for (const FClay& P : M.Clays) if (ArcOuest::Gap(In, P.P.X, P.P.Y) <= 0) { ++Finds; Check(Reach(P.P, 90), "pate hors d'atteinte : " + Name); }
		for (const FStash& P : M.Stashes) if (ArcOuest::Gap(In, P.P.X, P.P.Y) <= 0) { ++Finds; Check(Reach(P.P, 130), "caisse hors d'atteinte : " + Name); }
		Check(Finds >= 2, "rien a trouver en bas : " + Name);
		printf("%s : %zu places libres, %d trouvailles, trappe a %.0f, %.0f\n", In.Id, Seen.size(), Finds, U, D);
	}
	std::set<std::string> People;
	for (const FFolk& P : M.Folks)
	{
		Check(People.insert(P.Id).second, "habitant en double");
		Check(ArcOuest::Gap(M.Quarters[P.Quarter].Box, P.P.X, P.P.Y) <= 0, "habitant hors de son quartier" + At(P.P));
		int Round = 0; for (int k = 0; k < 24; ++k) Round += M.Free(P.P.X + 150 * std::cos(k * 0.2618f), P.P.Y + 150 * std::sin(k * 0.2618f), 45);
		Check(Round == 24 || (Indoor(M, P.P.X, P.P.Y) && Round > 0), "on ne fait pas le tour d'un habitant" + At(P.P));
		for (const FStash& S : M.Stashes) Check(std::hypot(S.P.X - P.P.X, S.P.Y - P.P.Y) > 300, "habitant contre une caisse" + At(P.P));
		for (const FCamp& K : M.Camps) Check(Indoor(M, K.P.X, K.P.Y) || std::hypot(K.P.X - P.P.X, K.P.Y - P.P.Y) > 2000, "habitant trop pres d'un camp" + At(P.P));
	}
	for (const FQuarter& Q : M.Quarters) { Check(M.Free(Q.In.X, Q.In.Y, 170), "arrivee encombree" + At(Q.In)); Check(ArcOuest::Gap(Q.Box, Q.In.X, Q.In.Y) <= 0, "arrivee hors du quartier"); }

	// ----- Les cases d'obstacles disent la même chose que la liste entière -----
	ArcOuest::FPlanner Dice{ M };
	for (int k = 0; k < 200000; ++k)
	{
		const float X = Dice.R(-M.Hx, M.Hx), Y = Dice.R(-M.Hx, M.Hx), R = Dice.R(20, 300);
		bool bFree = M.OuterGap(X, Y) >= R && M.At(X, Y) != ECell::Vide;
		for (const FPost& P : M.Posts) bFree &= std::hypot(P.X - X, P.Y - Y) >= P.R + R;
		for (const FWall& G : M.Gulfs) bFree &= ArcOuest::SegDist({ X, Y }, G.A, G.B) >= G.T || M.FloorAt(X, Y) != M.ReliefAt(X, Y);
		for (const FWall& W : M.Inner)
		{
			if (W.Passage >= 0) continue; // tous ouverts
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
	if (C < 2 || !strcmp(V[1], "camera")) Solo(M, Seen);
	Check(Seen < ArcOuest::MustAt, "la camera voit plus loin que MustAt");
	Check(ArcOuest::MustAt < ArcOuest::LoadAt && ArcOuest::LoadAt < ArcOuest::DropAt, "distances de chargement dans le desordre");
	Check(ArcOuest::DropAt < ArcOuest::AskAt && ArcOuest::AskAt < ArcOuest::LeaveAt, "un decor part avant ce qui est pose dessus");
	Check(ArcOuest::AskAt - ArcOuest::MustAt >= 1800, "trop peu d'avance pour poser un quartier");

	if (C > 1 && !strcmp(V[1], "camera")) { printf("camera : %d fautes\n", Bad); return Bad; }
	// ----- Combien de quartiers à la fois -----
	int Most = 0; std::map<int, int> Share; float Ground = 0;
	for (float X = -M.Hx; X < M.Hx; X += 100) for (float Y = -M.Hx; Y < M.Hx; Y += 100)
	{
		if (M.At(X, Y) == ECell::Vide) continue;
		int N = 0; for (const FQuarter& Q : M.Quarters) N += ArcOuest::Gap(Q, X, Y) < ArcOuest::AskAt;
		++Share[N]; ++Ground; Most = std::max(Most, N);
	}

	// ----- Traverser, à toutes les tailles -----
	FNav Nav; int Moves = 0, Stuck = 0, Walks = 0; float Long = 0;
	// d'un quartier à ses voisins, et de la rue au fond de chaque bâtiment
	for (int a = 0; a < ArcOuest::Quarters; ++a) for (int b = 0; b < ArcOuest::Quarters; ++b) for (float R : { 32.f, 50.f })
	{
		const FPt From = M.Quarters[a].In, To = M.Quarters[b].In;
		if (a == b || std::max(std::fabs(From.X - To.X), std::fabs(From.Y - To.Y)) > 8500) continue;
		FPt P = From; float D = 0;
		for (const FPt& G : { M.Safe({ (From.X + To.X) / 2, (From.Y + To.Y) / 2 }, 78), To }) { const float L = Walk(M, Nav, P, G, R, Moves); if (L < 0) { D = -1; break; } D += L; P = G; }
		++Walks; if (D < 0) { ++Stuck; printf("coince de %s a %s, rayon %.0f\n", M.Quarters[a].Id, M.Quarters[b].Id, R); } else Long = std::max(Long, D);
	}
	for (const FHouse& H : M.Houses)
	{
		if (IsCellar(H)) continue;
		const FPt Out = M.Safe(ArcOuest::At(H, H.DoorU + 300, -700), 45), In = M.Safe(ArcOuest::At(H, 0, H.Deep * 0.5f), 45);
		++Walks; if (Walk(M, Nav, Out, In, 42, Moves) < 0 || Walk(M, Nav, In, Out, 42, Moves) < 0) { ++Stuck; printf("on n'entre pas, ou on ne ressort pas : %s\n", H.Id); }
	}
	for (int k = 0; k < 300; ++k)
	{
		const int q = k % ArcOuest::Quarters; const FRect& B = M.Quarters[q].Box; const float R = k % 2 ? 42.f : 50.f;
		const FPt A = M.Safe({ Dice.R(B.X0, B.X1), Dice.R(B.Y0, B.Y1) }, R), Z = M.Safe({ A.X + Dice.R(-3000, 3000), A.Y + Dice.R(-3000, 3000) }, R);
		
		// d'une rive à l'autre du ravin loin du pont : la grille des chemins ne va pas jusque-là, et c'est voulu
		bool bGulf = false; for (int t = 0; t <= 60; ++t) for (const FWall& G : M.Gulfs) bGulf |= ArcOuest::SegDist({ A.X + (Z.X - A.X) * t / 60, A.Y + (Z.Y - A.Y) * t / 60 }, G.A, G.B) < G.T;
		if (bGulf) continue;
		++Walks; if (Walk(M, Nav, A, Z, R, Moves) < 0) { ++Stuck; printf("coince rayon %.0f%s ->%s\n", R, At(A).c_str(), At(Z).c_str()); }
	}

	// ----- L'eau et le feu suivent aussi -----
	ArcElem::FField Field;
	Field.MidX = 4700; Field.MidY = 100;
	auto T = std::chrono::steady_clock::now(); Field.Build(M); const double Fire = Ms(T);
	const FPt Wet = M.Safe({ 7000, 1200 }, 150); Field.Spill(Wet.X, Wet.Y, 150, 1); Field.Advance(0.2f);
	FRect B; Check(Field.AnyWet(Wet.X, Wet.Y, 60) && Field.Bounds(B) && B.X0 < Wet.X && B.X1 > Wet.X && B.Y0 < Wet.Y && B.Y1 > Wet.Y, "une flaque au bout de la carte");
	Check(Field.At(-4000, 0) < 0, "hors de la grille : rien");
	Field.MidX = Field.MidY = 0;
	T = std::chrono::steady_clock::now(); for (int k = 0; k < 20; ++k) Nav.Build(M); const double Paths = Ms(T) / 20;

	for (size_t q = 0; q < M.Quarters.size(); ++q)
	{
		std::set<std::string> Models; for (const FItem& It : M.Quarters[q].Items) Models.insert(It.Name);
		printf("%-12s %3zu elements, %2zu modeles, %d caisses, %d camps\n", M.Quarters[q].Id, M.Quarters[q].Items.size(), Models.size(), PerCrate[int(q)], PerCamp[int(q)]);
	}
	printf("%zu obstacles, %zu murs ; la camera voit au plus a %.0f cm (charge des %.0f)\n", M.Posts.size(), M.Inner.size(), Seen, ArcOuest::AskAt);
	for (auto& S : Share) printf("%d quartier(s) charges sur %.0f %% du terrain\n", S.first, 100 * S.second / Ground);
	printf("plan dessine en %.0f ms ; ", Planned);
	printf("chemins refaits en %.1f ms, sol des elements en %.1f ms\n%d trajets, %d coinces, le plus long entre deux quartiers %.0f m ; %d fautes\n", Paths, Fire, Walks, Stuck, Long / 100, Bad);
	return Bad || Stuck;
}
