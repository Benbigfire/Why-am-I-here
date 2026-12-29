// Aperçu hors Unreal d'une attaque de chariot le long du train : les vraies places, les vrais sauts et les vraies animations, image par image.
// g++ -std=c++20 -O1 -I../../Source/Arcanes convoi.cpp ../../Source/Arcanes/ArcMonsterAnimCore.cpp -o /tmp/convoi && /tmp/convoi <haut|bas> > /tmp/convoi.json ; puis convoi.js.
// Les poses du chariot et des chevaux recopient AArcChariot::Pose et AArcBandit::PoseGalop. Le train de l'aperçu a deux wagons.
#include "ArcMonsterAnimCore.h"
#include "ArcDynamiteCore.h"
#include "ArcRideCore.h"
#include <cstdio>
#include <cstring>
#include <string>
using namespace ArcMAnim;

struct V { float X = 0, Y = 0, Z = 0; };
constexpr float Sand = -189.f, LaneX = -655.f, EdgeX = -325.f, Rad = 3.14159265f / 180.f;
bool bFirstActor = true, bFirstPiece = true;

void Actor(const std::string& Id, const char* Model, V At, float Yaw, const char* Face = "")
{
	printf("%s{\"id\":\"%s\",\"m\":\"%s\",\"f\":\"%s\",\"at\":[%.1f,%.1f,%.1f,%.1f],\"p\":{", bFirstActor ? "" : "]}},", Id.c_str(), Model, Face, At.X, At.Y, At.Z, Yaw);
	bFirstActor = false; bFirstPiece = true;
}
void Raw(const char* N, float X, float Y, float Z, float QX, float QY, float QZ, float QW, float SX, float SY, float SZ)
{
	printf("%s\"%s\":[%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f", bFirstPiece ? "" : "],", N, X, Y, Z, QX, QY, QZ, QW, SX, SY, SZ);
	bFirstPiece = false;
}
void Pose(const char* N, float Pitch, float Yaw, float Roll, V O = {}, float S = 1.f) // FRotator d'Unreal
{
	const float SP = std::sin(Pitch * Rad / 2), CP = std::cos(Pitch * Rad / 2), SY = std::sin(Yaw * Rad / 2), CY = std::cos(Yaw * Rad / 2), SR = std::sin(Roll * Rad / 2), CR = std::cos(Roll * Rad / 2);
	Raw(N, O.X, O.Y, O.Z, CR * SP * SY - SR * CP * CY, -CR * SP * CY - SR * CP * SY, CR * CP * SY - SR * SP * CY, CR * CP * CY + SR * SP * SY, S, S, S);
}
void Gallop(float At)
{
	const ArcGalop::FPose P = ArcGalop::At(At);
	Pose("corps", -P.Trunk, 0, 0, { 0, 0, P.Rise }); Pose("cou", -P.Neck, 0, 0); Pose("tete", -P.Head, 0, 0); Pose("machoire", -P.Jaw, 0, 0);
	Pose("oreilleL", -P.Ear, 0, 0); Pose("oreilleR", -P.Ear, 0, 0); Pose("queue", -P.Tail, 0, 0); Pose("queue2", -P.Tail2, P.Tail2Yaw, 0);
	const char* H[] = { "avantL", "avantR", "arriereL", "arriereR" }; const char* K[] = { "avantL2", "avantR2", "arriereL2", "arriereR2" };
	for (int i = 0; i < 4; ++i) { Pose(H[i], -P.Legs[i].Hip, 0, 0); Pose(K[i], -P.Legs[i].Knee, 0, 0); }
}

int main(int Argc, char** Argv)
{
	const bool bHigh = Argc < 2 || !strcmp(Argv[1], "haut");
	const float Top = bHigh ? 380.f : 0.f, Length = bHigh ? 15.f : 11.f, Dies = bHigh ? 99.f : 6.6f;
	const int Fps = 15, N = 4;
	const V Seats[N] = { { 148, 0, 140 }, { 57, -43, 100 }, { -7, 46, 100 }, { -76, -30, 100 } };
	const EKind Kinds[N] = { EKind::BanditRevolver, EKind::BanditFusil, EKind::BanditDynamite, EKind::BanditRevolver };
	const char* Saddle[] = { "bandit_revolver_selle", "bandit_fusil_selle", "bandit_dynamite_selle" }; const char* Foot[] = { "bandit_revolver", "bandit_fusil", "bandit_dynamite" };
	FAnimator Anim[N]; float LeapT[N] = { -1, -1, -1, -1 }; V From[N], Last[N]; bool bFell[N] = {};
	for (int i = 0; i < N; ++i) Anim[i].Init(Kinds[i], 7u + i * 31u);
	float Broken = -1.f, Roll = 0.f;
	auto At = [&](float T) { const ArcRide::FSpot S = ArcRide::At(T, ArcRide::Cart); return V{ LaneX - S.Out, S.Along, Sand }; }; // le train avance vers +Y ; s'éloigner de lui : -X
	auto Seat = [&](float T, V S) { V C = At(T); return V{ C.X - S.Y, C.Y + S.X, C.Z + S.Z }; };
	printf("{\"haut\":%d,\"frames\":[", bHigh ? 1 : 0);
	for (int F = 0; F < int(Length * Fps); ++F)
	{
		const float T = float(F) / Fps; const V C = At(T);
		printf("%s[", F ? "," : ""); bFirstActor = true;
		if (T >= Dies && Broken < 0) Broken = 0.f;
		const ArcRide::FJolt J = ArcRide::Jolt(T);
		Roll += 20.f;
		if (Broken < 1.5f)
		{
			if (Broken < 0)
			{
				Actor("chariot", "personnages/caravane", C, 90);
				Pose("corps", -J.Pitch, 0, J.Roll, { 0, 0, J.Rise });
				for (const char* W : { "roueAvG", "roueAvD", "roueArG", "roueArD" }) Pose(W, -Roll, 0, 0);
				Pose("bache", 5 * std::sin(T * 12), 0, 2 * std::sin(T * 7)); Pose("machoire", -14 * std::fabs(std::sin(T * 9)), 0, 0);
			}
			else
			{
				const float B = Broken, Tip = ArcRide::Ramp(B, 0, .4f), Gone = ArcRide::Ramp(B, 1.1f, 1.5f), L = std::max(0.f, B - .15f);
				Actor("chariot", "personnages/caravane", { C.X - 330 * ArcRide::Smooth(B / .45f), C.Y - 1300 * L * L, C.Z }, 90);
				Pose("corps", -16 * Tip, 0, 38 * Tip, { 0, 0, -58 * Tip + 34 * std::sin(3.14159f * std::min(1.f, B / .4f)) }, 1 - .999f * Gone);
				Pose("timon", -24 * Tip, 14 * Tip, 0, {}, 1 - .999f * Gone); Pose("renes", 0, 0, 0, {}, .001f);
				const char* W[] = { "roueAvG", "roueAvD", "roueArG", "roueArD" };
				for (int i = 0; i < 4; ++i) { const float S = i % 2 ? 1.f : -1.f; Pose(W[i], -Roll - 500 * B, S * 25 * Tip, S * 12 * std::sin(B * 9 + i), { (i < 2 ? 160.f : -60.f) * B, S * (90 + 40 * i) * B, std::fabs(std::sin(B * (5 + i))) * 70 * std::exp(-1.6f * B) }, 1 - .999f * Gone); }
			}
		}
		for (int i = 0; i < 2; ++i)
		{
			const float Since = Broken < 0 ? 0.f : std::max(0.f, Broken - (i ? ArcRide::PairGap : 0.f)); if (Since > ArcRide::LeaveTime) continue;
			ArcRide::FSpot L; if (Broken >= 0) L = ArcRide::Leaves(Since, (i ? 1.f : -1.f) * ArcRide::HorseSide); else L.Out = (i ? 1.f : -1.f) * ArcRide::HorseSide;
			Actor(i ? "cheval2" : "cheval1", i ? "personnages/cheval_creme" : "personnages/cheval_bai", { C.X - L.Out, C.Y + ArcRide::HorseAhead + L.Along, Sand }, 90);
			Gallop(std::fmod(T * ArcGalop::Hz + (i ? .37f : 0.f), 1.f)); Pose("selle", 0, 0, 0, {}, .001f);
		}
		if (Broken >= 0) Broken += 1.f / Fps;
		for (int i = 0; i < N; ++i)
		{
			const float When = bHigh ? ArcRide::CatchUp + (i ? 5.5f + 1.5f * (N - 1 - i) : 5.5f + 1.5f * N) - 2.f : Dies; // deux secondes plus tôt que dans le jeu
			if (T >= When && LeapT[i] < 0 && !bFell[i]) { if (!bHigh && i != 2 && i != 0) bFell[i] = true; else { LeapT[i] = T; From[i] = Last[i]; } Anim[i].Init(Kinds[i], 7u + i * 31u); for (int k = 0; k < 20; ++k) { FInput W; W.Dt = .05f; Anim[i].Update(W); } }
			const float L = LeapT[i] < 0 ? -1.f : T - LeapT[i];
			const bool bRide = L < 0 && !bFell[i], bDriver = i == 0;
			FInput In; In.Dt = 1.f / Fps; In.bRiding = bRide && bDriver; In.bInCart = bRide && !bDriver; In.bHighBoard = bHigh; In.Leap = L >= 0 && L < ArcRide::Board(bHigh).End() + .4f ? L : -1.f;
			if (bRide) { In.SeatZ = J.Rise - J.Pitch * Rad * Seats[i].X; In.SeatPitch = J.Pitch; }
			V P = Seat(T, Seats[i]); float Yaw = 90;
			if (bRide && !bDriver) { Yaw = 30; if (F % 26 == 8 * i % 26 && T > 3.f) Anim[i].Play(EAct::Attaque, .6f); }
			if (bFell[i]) { const float B = T - Dies; if (B > 1.6f) continue; P = Last[i]; P.X -= 260.f / Fps; P.Y -= 650.f / Fps + 60 * B; P.Z = std::max(Sand, Last[i].Z + (420 - 980 * B) / Fps); In.bDead = true; }
			if (L >= 0)
			{
				Yaw = 0;
				const V Bd{ EdgeX + 130, From[i].Y * .6f + (bHigh ? (i - 1.5f) * -150.f : 0.f), Top }, Ed{ EdgeX + (bHigh ? -ArcRide::HangOut : ArcRide::ToeIn), Bd.Y * .65f + From[i].Y * .35f, Top - (bHigh ? ArcRide::HangLow : 0.f) };
				const ArcRide::FLeap M = ArcRide::LeapAt(L, bHigh);
				P = { From[i].X + (Ed.X - From[i].X) * M.Reach + (Bd.X - Ed.X) * M.In, From[i].Y + (Ed.Y - From[i].Y) * M.Reach + (Bd.Y - Ed.Y) * M.In, From[i].Z + (Ed.Z - From[i].Z) * M.Reach + (Bd.Z - Ed.Z) * M.Up + M.Lob };
			}
			Last[i] = P;
			Anim[i].Update(In);
			const FPose& Q = Anim[i].GetPose(); const int K = int(Kinds[i]) - int(EKind::BanditRevolver);
			Actor("bandit" + std::to_string(i) + (bRide && bDriver ? "s" : ""), (std::string("personnages/") + (bRide && bDriver ? Saddle[K] : Foot[K])).c_str(), P, Yaw, FaceName(Q.Face));
			for (int I = 0; I < NbPieces; ++I) { const FPieceDelta& D = Q.Pieces[I]; Raw(I ? PieceName(EPiece(I)) : "_racine", D.X, D.Y, D.Z, D.QX, D.QY, D.QZ, D.QW, D.SX, D.SY, D.SZ); }
		}
		printf(bFirstActor ? "]" : "]}}]");
	}
	printf("]}\n");
}
