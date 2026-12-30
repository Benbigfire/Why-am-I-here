// Les cinématiques filmées hors d'Unreal : vraie salle, vraies poses, vraies caméras, vrais textes (ArcCineCore.h, ArcBossCineCore.h).
//   g++ -O2 -std=c++20 -Wall -Wextra -I../../Source/Arcanes film.cpp ../../Source/Arcanes/ArcMapCore.cpp ../../Source/Arcanes/ArcMonsterAnimCore.cpp -o /tmp/film
//   /tmp/film boss <0 à 4> [graine] > /tmp/boss.json    puis rendu.js      0 Matriarche, 1 Micacaël, 2 forge, 3 peintre, 4 Vorgath
//   /tmp/film train [graine] > /tmp/train.json          l'arrivée des premiers cavaliers (ArcTrainCineCore.h) ; désert simplifié
//   /tmp/film verif 40 [boss]                           40 salles : rien ne passe devant le boss
#include "ArcBossCineCore.h"
#include "ArcRideCore.h"
#include "ArcTrainCineCore.h"
#include "ArcTrainCore.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>
namespace A = ArcMAnim;
using namespace ArcCine;
using ArcBossCine::Roles;

/** Comme AArcGameMode::StartBoss : où il est posé. */
static FStar StarOf(const ArcMap::FMap& M, int k)
{
	FStar S; S.Tall = Roles[k].Tall; S.Far = Roles[k].Far; if (k == 4) S.Most = 1e5f;
	const float Z = ArcMap::FMap::RoomZ(ArcMap::BossRoom);
	if (k == 0) S.Feet = { M.Pool.X, M.Pool.Y, Z + ArcMap::WaterZ };
	else if (k == 3) { const float R = M.Balcony.Yaw * 0.01745329f; S.Yaw = M.Balcony.Yaw; S.Feet = { M.Balcony.X + std::cos(R) * 110, M.Balcony.Y + std::sin(R) * 110, M.Balcony.Z + 30 }; }
	else S.Feet = { M.Boss.X, M.Boss.Y, Z + (k == 4 ? 1500.f : 0.f) };
	return S;
}
static A::EKind KindOf(int k) { const A::EKind K[] = { A::EKind::Pieuvre, A::EKind::Micacael, A::EKind::Forgeron, A::EKind::Peintre, A::EKind::Dragon }; return K[k]; }
static std::string Quote(const std::string& S) { std::string O = "\""; for (char C : S) { if (C == '"' || C == '\\') O += '\\'; O += C; } return O + "\""; }

static void Turned(bool& bFirst, const char* N, float Pitch, float Yaw, float UpZ = 0.f) // FRotator d'Unreal, sans roulis
{
	const float P = Pitch * 0.00872665f, Y = Yaw * 0.00872665f;
	printf("%s\"%s\":[0,0,%.2f,%.4f,%.4f,%.4f,%.4f,1,1,1]", bFirst ? "" : ",", N, UpZ, std::sin(P) * std::sin(Y), -std::sin(P) * std::cos(Y), std::cos(P) * std::sin(Y), std::cos(P) * std::cos(Y)); bFirst = false;
}

static int Train(unsigned Seed)
{
	using namespace ArcTrain;
	srand(Seed); auto R = [](float Lo, float Hi) { return Lo + (Hi - Lo) * float(rand()) / float(RAND_MAX); };
	const std::vector<FShot> Shots = ArcTrainCine::Shots(); const float Long = Length(Shots), Dt = 1.f / 30.f;
	bool bFirst = true; auto Sep = [&] { const char* C = bFirst ? "" : ","; bFirst = false; return C; };
	auto Put = [&](const char* M, float X, float Y, float Z, float Yaw, float S, int Moves) { printf("%s[\"%s\",%.1f,%.1f,%.1f,%.1f,%.3f,%.3f,%.3f,0,%d]", Sep(), M, X, Y, Z, Yaw, S, S, S, Moves); };
	printf("{\"theme\":5,\"items\":[");
	for (int n = -5; n < 11; ++n)
	{
		const float Y = n * 28.f * Metre; Put("desert_sol", 0, Y, RailZ, 90, Size, 1); Put("desert_avant", 0, Y, RailZ, 90, Size, 1);
		for (int k = 0; k < 7; ++k) Put("train_voie", 0, Y + (k - 3) * 4 * Metre, RailZ, 90, Size, 1);
		for (int k = 0; k < 2; ++k) Put("desert_poteau", 10.8f * Metre, Y + (14 * k - 7) * Metre, RailZ, 180, Size, 1);
		const char* Rocks[] = { "desert_rocher_1", "desert_rocher_2", "desert_rocher_3" }; const char* Cacti[] = { "desert_cactus_1", "desert_cactus_2", "desert_cactus_3" }; const char* Buttes[] = { "desert_butte_1", "desert_butte_2", "desert_butte_3" };
		for (int i = 0; i < 12; ++i) Put(Rocks[i % 3], (i % 2 ? 1 : -1) * R(4.8f, 10) * Metre, Y + R(-13, 13) * Metre, RailZ, R(0, 360), Size * R(.1f, .2f), 1);
		for (int i = 0; i < 4; ++i) { Put(Rocks[i % 3], R(-19, -11) * Metre, Y + R(-13, 13) * Metre, RailZ, R(0, 360), Size * R(.35f, 1), 1); Put(Cacti[i % 3], (i % 2 ? R(11, 19) : R(-24, -12)) * Metre, Y + R(-13, 13) * Metre, RailZ, R(0, 360), Size * R(.8f, 1.3f), 1); }
		Put(Buttes[(n + 9) % 3], 42 * Metre, Y, RailZ, R(0, 360), Size * 1.2f, 1);
	}
	for (const FCar& C : ArcTrain::Train) Put(C.Model, 0, C.Rear + C.Long / 2, RailZ, 90, Size, 0);
	Put("train_tender", 0, TenderY, RailZ, 90, Size * LocoSize / 1.4f, 0); Put("train_locomotive", 0, LocoY, RailZ, 90, Size * LocoSize / 1.4f, 0);
	printf("],\"milieu\":[-1000,-3500,-190],\"nom\":\"\",\"surnom\":\"\",\"phrase\":\"\",\"noms\":["); for (int i = 0; i < A::NbPieces; ++i) printf("%s\"%s\"", i ? "," : "", A::PieceName(A::EPiece(i)));
	printf("],\"images\":[\n");
	const float Ys[2] = { 300.f, -480.f }, Late[2] = { ArcTrainCine::Late, ArcTrainCine::Late + 0.25f }, Phase[2] = { 0.1f, 0.55f };
	const char* Riders[] = { "bandit_revolver_selle", "bandit_fusil_selle" }; const char* Mounts[] = { "cheval_bai", "cheval_creme" };
	A::FAnimator An[2]; An[0].Init(A::EKind::BanditRevolver, 7u); An[1].Init(A::EKind::BanditFusil, 38u);
	float Game = 0.f;
	for (int f = 0; f < int(Long / Dt); ++f)
	{
		const float T = f * Dt, Step = Dt * ArcCine::Speed(Shots, T);
		FV Feet[2];
		for (int i = 0; i < 2; ++i) { const ArcRide::FSpot S = ArcRide::At(Game - Late[i], ArcRide::Horse); Feet[i] = { -LaneX - S.Out, Ys[i] + S.Along, RailZ - 20.f + ArcGalop::Seat }; }
		std::vector<FShot> Now = Shots;
		for (FShot& S : Now) for (FV* P : { &S.From, &S.To, &S.LookFrom, &S.LookTo }) *P = { Feet[0].X - P->Y, Feet[0].Y + P->X, Feet[0].Z + P->Z };
		const FView V = At(Now, T, {});
		printf("%s{\"v\":[%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.2f],\"b\":%.3f,\"d\":0,\"d1\":%.1f,\"a\":[", f ? ",\n" : "", V.Eye.X, V.Eye.Y, V.Eye.Z, V.Look.X, V.Look.Y, V.Look.Z, V.Fov, Bands(T, Long), -ArcTrain::Speed * Game);
		for (int i = 0; i < 2; ++i)
		{
			const ArcGalop::FPose G = ArcGalop::At(std::fmod(Phase[i] + Game * ArcGalop::Hz, 1.f));
			printf("%s{\"m\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"w\":90,\"f\":\"\",\"p\":{", i ? "," : "", Mounts[i], Feet[i].X, Feet[i].Y, Feet[i].Z - ArcGalop::Seat);
			bool b1 = true; Turned(b1, "corps", -G.Trunk, 0, G.Rise); Turned(b1, "cou", -G.Neck, 0); Turned(b1, "tete", -G.Head, 0); Turned(b1, "machoire", -G.Jaw, 0); Turned(b1, "oreilleL", -G.Ear, 0); Turned(b1, "oreilleR", -G.Ear, 0); Turned(b1, "queue", -G.Tail, 0); Turned(b1, "queue2", -G.Tail2, G.Tail2Yaw);
			const char* H[] = { "avantL", "avantR", "arriereL", "arriereR" }; const char* K[] = { "avantL2", "avantR2", "arriereL2", "arriereR2" };
			for (int k = 0; k < 4; ++k) { Turned(b1, H[k], -G.Legs[k].Hip, 0); Turned(b1, K[k], -G.Legs[k].Knee, 0); }
			A::FInput In; In.Dt = Step; In.bRiding = true; In.SeatZ = G.Rise; In.SeatPitch = G.Trunk; An[i].Update(In);
			printf("}},{\"m\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"w\":90,\"f\":\"%s\",\"p\":[", Riders[i], Feet[i].X, Feet[i].Y, Feet[i].Z, A::FaceName(An[i].GetPose().Face));
			for (int k = 0; k < A::NbPieces; ++k) { const A::FPieceDelta& P = An[i].GetPose().Pieces[k]; printf("%s[%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f]", k ? "," : "", P.X, P.Y, P.Z, P.QX, P.QY, P.QZ, P.QW, P.SX, P.SY, P.SZ); }
			printf("]}");
		}
		printf("]}");
		Game += Step;
	}
	printf("]}\n");
	return 0;
}

int main(int Argc, char** Argv)
{
	if (Argc > 1 && !strcmp(Argv[1], "train")) return Train(Argc > 2 ? atoi(Argv[2]) : 1);
	auto Map = std::make_unique<ArcMap::FMap>(); ArcMap::FMap& M = *Map;
	if (Argc > 2 && !strcmp(Argv[1], "verif"))
	{
		int Bad = 0;
		for (int k = Argc > 3 ? atoi(Argv[3]) : 0; k < (Argc > 3 ? atoi(Argv[3]) + 1 : 5); ++k) { int Hid = 0; float Worst = 0; for (int s = 0; s < atoi(Argv[2]); ++s) { ArcMap::Generate(M, s, k + 1); FStar S = StarOf(M, k); const float H = ArcBossCine::Place(M, S, k != 3); Hid += H > 0.5f; Worst = std::max(Worst, H); } printf("%s : %d salles ou quelque chose passe devant, au pire %.1f\n", Roles[k].Id, Hid, Worst); Bad += Hid; }
		return Bad > 0;
	}
	const int k = Argc > 2 ? atoi(Argv[2]) : 2; const unsigned Seed = Argc > 3 ? atoi(Argv[3]) : 3;
	ArcMap::Generate(M, Seed, k + 1);
	FStar S = StarOf(M, k); ArcBossCine::Place(M, S, k != 3);
	const std::vector<FShot> Shots = Present(S);
	std::ifstream F("../../Content/Arc/Textes/boss.txt", std::ios::binary);
	const FBossBook Book = ReadBosses(std::string(std::istreambuf_iterator<char>(F), {})); const FBossCard* Card = Book.Find(Roles[k].Id);
	if (!Card) { fprintf(stderr, "[%s] manque dans boss.txt\n", Roles[k].Id); return 1; }
	const ArcMap::FRect R = M.Box[ArcMap::BossRoom]; bool bFirst = true; auto Sep = [&] { const char* C = bFirst ? "" : ","; bFirst = false; return C; };
	printf("{\"theme\":%d,\"items\":[", k);
	for (const ArcMap::FItem& I : M.Items) if (I.X > R.X0 - 330 && I.X < R.X1 + 500 && I.Y > R.Y0 - 900 && I.Y < R.Y1 + 700) printf("%s[\"%s\",%.1f,%.1f,%.1f,%.1f,%.3f,%.3f,%.3f,%d]", Sep(), I.Name, I.X, I.Y, I.Z, I.Yaw, I.SX, I.SY, I.SZ, int(I.Tint));
	printf("],\"eau\":["); bFirst = true; for (const ArcMap::FRect& W : M.Water) if (M.RoomAt((W.X0 + W.X1) / 2, (W.Y0 + W.Y1) / 2) == ArcMap::BossRoom) printf("%s[%.0f,%.0f,%.0f,%.0f,%.0f]", Sep(), W.X0, W.X1, W.Y0, W.Y1, W.Z + ArcMap::WaterZ);
	printf("],\"feux\":["); bFirst = true; for (const ArcMap::FPt& P : M.Fires) if (M.RoomAt(P.X, P.Y) == ArcMap::BossRoom) printf("%s[%.0f,%.0f,%.0f]", Sep(), P.X, P.Y, ArcMap::FMap::RoomZ(ArcMap::BossRoom) + 225);
	printf("],\"milieu\":[%.0f,%.0f,%.0f],\"nom\":%s,\"surnom\":%s,\"phrase\":%s,\"noms\":[", S.Feet.X, S.Feet.Y, S.Feet.Z, Quote(Card->Name).c_str(), Quote(Card->Nick).c_str(), Quote(Card->Line).c_str());
	for (int i = 0; i < A::NbPieces; ++i) printf("%s\"%s\"", i ? "," : "", A::PieceName(A::EPiece(i)));
	printf("],\"images\":[\n");
	const char* Models[] = { "pieuvre", "micacael", "maitre_forge", "peintre", "dragon" };
	A::FAnimator An; An.Init(KindOf(k), 7u); A::FInput In; In.Boss = k == 0 ? A::EBoss::Immergee : k == 4 ? A::EBoss::Ciel : A::EBoss::Normal; In.GroundDist = k == 4 ? 1500.f : 0.f; In.WaterLevel = k == 0 ? 192.f / 1.5f : 0.f;
	int Num = 0; for (const char& C : Card->Name) Num += (static_cast<unsigned char>(C) & 0xC0) != 0x80;
	bool bActed = false; const float Long = Length(Shots), Dt = 1.f / 30.f;
	for (int f = 0; f < int(Long / Dt); ++f)
	{
		const float T = f * Dt, Sp = Speed(Shots, T); In.Dt = Dt * Sp;
		if (!bActed && T >= Reveal + Speak - Roles[k].Lead) { bActed = true; An.Play(Roles[k].Act, Roles[k].Windup); }
		An.Update(In);
		if (k == 0) In.Boss = A::EBoss::Surface; // SetSurfaced, au début de la scène
		const FView V = At(Shots, T, {});
		printf("%s{\"v\":[%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.2f],\"b\":%.3f,\"d\":%.3f,", f ? ",\n" : "", V.Eye.X, V.Eye.Y, V.Eye.Z, V.Look.X, V.Look.Y, V.Look.Z, V.Fov, Bands(T, Long), Fade(T - Reveal - 0.1f, Speak - 0.15f));
		const float C = T - Reveal - Speak;
		if (C >= 0) { float W, H; Slab(C, W, H); printf("\"c\":[%.3f,%.3f,%.3f,%.3f],\"l\":[", W, H, NickIn(C), Fade(C, ArcCine::Card, 0.05f, 0.25f)); for (int i = 0; i < Num; ++i) printf("%s[%.3f,%.4f]", i ? "," : "", LetterSize(C, i, Num), LetterLift(i)); printf("],"); }
		const float Z = k == 0 ? S.Feet.Z - 192 : S.Feet.Z;
		printf("\"a\":[{\"m\":\"%s\",\"s\":%.2f,\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"w\":%.2f,\"f\":\"%s\",\"p\":[", Models[k], k == 0 ? 1.5f : 1.f, S.Feet.X, S.Feet.Y, Z, S.Yaw, A::FaceName(An.GetPose().Face));
		for (int i = 0; i < A::NbPieces; ++i) { const A::FPieceDelta& P = An.GetPose().Pieces[i]; printf("%s[%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f]", i ? "," : "", P.X, P.Y, P.Z, P.QX, P.QY, P.QZ, P.QW, P.SX, P.SY, P.SZ); }
		printf("]}]}");
	}
	printf("]}\n");
	return 0;
}
