// Vorgath filmé hors d'Unreal : vraie salle du sommet, vrai cerveau du dragon, vrai jet de feu, vraies animations, vraie caméra.
// Les trois héros sont joués par joueurs.h.   ./film > film.json   puis rendu.js
#include "ArcBossFrame.h"
#include "ArcElementsCore.h"
#include "ArcHeroPose.h"
#include "joueurs.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
namespace H = ArcHeroPose;
namespace A = ArcMAnim;

static unsigned Rng = 1;
static float Rnd() { Rng = Rng * 1664525u + 1013904223u; return float(Rng >> 8) / 16777216.f; }
static const char* HeroFaces[] = { "neutre", "attaque", "touche", "mort", "content", "peur" };
static bool Now(float T, float At) { return At >= T - 1e-4f && At < T + Dt - 1e-4f; }

struct FV { float X, Y, Z; };
struct FQ { float X, Y, Z, W; };
static FQ Mul(FQ a, FQ b) { return { a.W * b.X + a.X * b.W + a.Y * b.Z - a.Z * b.Y, a.W * b.Y - a.X * b.Z + a.Y * b.W + a.Z * b.X, a.W * b.Z + a.X * b.Y - a.Y * b.X + a.Z * b.W, a.W * b.W - a.X * b.X - a.Y * b.Y - a.Z * b.Z }; }
static FV Rot(FQ q, FV v) { const FQ r = Mul(Mul(q, { v.X, v.Y, v.Z, 0 }), { -q.X, -q.Y, -q.Z, q.W }); return { r.X, r.Y, r.Z }; }

/** Bout du museau, comme AArcBossDragon::GetMouth. */
static FV Mouth(const A::FPose& P, FPt At, float Yaw, float Feet)
{
	const float H2 = Yaw * Rad * 0.5f;
	FV L{ At.X, At.Y, Feet }, S{ 1, 1, 1 }; FQ Q{ 0, 0, std::sin(H2), std::cos(H2) };
	auto Put = [&](A::EPiece E, FV Pivot) {
		const A::FPieceDelta& D = P.Pieces[int(E)];
		const FV O = Rot(Q, { (Pivot.X + D.X) * S.X, (Pivot.Y + D.Y) * S.Y, (Pivot.Z + D.Z) * S.Z });
		L = { L.X + O.X, L.Y + O.Y, L.Z + O.Z }; Q = Mul(Q, { D.QX, D.QY, D.QZ, D.QW }); S = { S.X * D.SX, S.Y * D.SY, S.Z * D.SZ }; };
	Put(A::EPiece::Racine, { 0, 0, 0 }); Put(A::EPiece::Corps, { 0, 0, 200 }); Put(A::EPiece::Cou, { 145, 0, 45 }); Put(A::EPiece::Tete, { 78, 0, 155 });
	const FV M = Rot(Q, { 150 * S.X, 0, 5 * S.Z });
	return { L.X + M.X, L.Y + M.Y, L.Z + M.Z };
}

struct FHeroSim
{
	const char* Name; H::EHero Kind; const char* Shot; const char* Strong; float Want; H::FAnimator An; FPt P; float Yaw = 0, React = 0, Cd = 1, Hurt = 9; int Dir = -1; FPt V;
};

int main(int Argc, char** Argv)
{
	const unsigned Seed = Argc > 1 ? atoi(Argv[1]) : 104, Luck = Argc > 2 ? atoi(Argv[2]) : 1; const bool bOldCam = Argc > 3; // un mot de plus : sans lever la caméra pour lui
	Rng = Luck * 2654435761u + 1;
	auto Map = std::make_unique<FMap>(); FMap& M = *Map; Generate(M, Seed, 5); M.Only = BossRoom;
	auto Fire = std::make_unique<ArcElem::FField>(); Fire->Build(M);
	const float Floor = FMap::RoomZ(BossRoom); const FRect R = M.Box[BossRoom]; const FPt C{ (R.X0 + R.X1) / 2, (R.Y0 + R.Y1) / 2 };

	std::vector<ArcCouchFrame::FPoint> Pts;
	for (const FPt& P : M.Outline(BossRoom)) { Pts.push_back({ P.X, P.Y, Floor }); if (P.X > C.X) Pts.push_back({ P.X, P.Y, Floor + ArcCouchFrame::WallShown }); }
	const ArcCouchFrame::FFrame Whole = ArcCouchFrame::Fit(Pts.data(), int(Pts.size()), 16.f / 9.f);
	ArcCouchFrame::FFrame Cam = Whole; bool bCam = false; ArcBossFrame::FLift CamLift;

	FHeroSim Heroes[3] = { { "mage", H::Mage, "trait", "boule_feu", 820, {}, M.Safe({ R.X1 - 80, R.Y0 + 80 }, 70) }, { "guerrier", H::Guerrier, "taille", "tourbillon", 330, {}, M.Safe({ C.X + 100, C.Y + 250 }, 60) }, { "archer", H::Archer, "tir", "tir", 950, {}, M.Safe({ C.X - 550, C.Y + 750 }, 60) } };
	for (FHeroSim& X : Heroes) { X.An.Reset(X.Kind); X.Cd = 0.6f + Rnd(); }

	A::FAnimator Dr; Dr.Init(A::EKind::Dragon, 7); A::FInput In; In.Dt = Dt; In.Boss = A::EBoss::Ciel;
	FBrain Brain; FPt Here{ C.X + 250, C.Y - 150 }; float Yaw = -90, Lift = 470, LastYaw = Yaw; // plus bas qu'en jeu (1500), pour rester à l'image
	FPt Landing = Here; int Prey = 0; bool bFound = false; /* il va d'abord chercher le mage dans son coin */ FThreat Th; int FireStep = 0; const float Sky = 5.6f, Down = 6.4f, End = 28.f;
	std::vector<ArcElem::FFlame> Flames; std::vector<FPuff> Puffs; std::vector<FMark> Marks; std::vector<FEmber> Embers; std::string Log;

	printf("{\"items\":["); bool bFirst = true;
	for (const FItem& I : M.Items)
	{
		if (I.X < R.X0 - 230 || I.X > R.X1 + 500 || I.Y < R.Y0 - 700 || I.Y > R.Y1 + 700) continue;
		printf("%s[\"%s\",%.1f,%.1f,%.1f,%.1f,%.3f,%.3f,%.3f,%d]", bFirst ? "" : ",", I.Name, I.X, I.Y, I.Z, I.Yaw, I.SX, I.SY, I.SZ, int(I.Tint)); bFirst = false;
	}
	printf("],\"sol\":%.0f,\"feux\":[", Floor); bFirst = true;
	for (const FPt& P : M.Fires) if (M.RoomAt(P.X, P.Y) == BossRoom) { printf("%s[%.0f,%.0f]", bFirst ? "" : ",", P.X, P.Y); bFirst = false; }
	printf("],\"noms\":["); for (int i = 0; i < A::NbPieces; ++i) printf("%s\"%s\"", i ? "," : "", A::PieceName(A::EPiece(i)));
	printf("],\"heros\":[\"racine\",\"corps\",\"tete\",\"visage\",\"bras_g\",\"bras_d\",\"arme\",\"bouclier\",\"jambe_g\",\"jambe_d\"],\"images\":[\n");

	for (int f = 0; f < int(End / Dt); ++f)
	{
		const float T = f * Dt; EMove Start = EMove::Rien; const char* Fx = ""; float FxAt[4] = {}; float Speed = 0;
		auto NewThreat = [&](EMove Mv, const FBreath& B) { Th = {}; Th.M = Mv; Th.B = B; Th.At = Here; Th.Yaw = Yaw; FireStep = 0; for (FHeroSim& X : Heroes) { X.React = 0.3f + 0.25f * Rnd(); X.Dir = -1; } if (Th.IsJet()) { ArcVorgath::Marks(B, Marks); ArcVorgath::Embers(B, M, Embers); } };
		if (T < Sky)
		{
			if (Now(T, 1.f)) { Dr.Play(A::EAct::DragonSouffleCiel, SkyWarn); NewThreat(EMove::Rien, SkyBreath(M, Here, Yaw, Heroes[2].P, Floor)); }
			FPt Look = Heroes[2].P; if (Th.B.bSky) Look = Th.B.End(Th.T - SkyWarn);
			Yaw += Turn(Yaw, std::atan2(Look.Y - Here.Y, Look.X - Here.X) / Rad) * 4 * Dt;
			if (Now(T, 4.4f)) { Landing = M.Safe({ C.X + 100, C.Y + 500 }, 230); In.Boss = A::EBoss::Ciel; }
		}
		else if (T < Down)
		{
			if (In.Boss != A::EBoss::Plonge) { In.Boss = A::EBoss::Plonge; Fx = "pose"; FxAt[0] = Landing.X; FxAt[1] = Landing.Y; Th = {}; }
			const float K = Dt / std::max(Dt, Down - T); Here = { Here.X + (Landing.X - Here.X) * K, Here.Y + (Landing.Y - Here.Y) * K }; Lift -= Lift * K;
		}
		else
		{
			if (In.Boss != A::EBoss::Sol) { In.Boss = A::EBoss::Sol; Lift = 0; Brain.Land(Luck); Fx = "impact"; FxAt[0] = Here.X; FxAt[1] = Here.Y; Prey = 0; }
			std::vector<FPt> All; for (FHeroSim& X : Heroes) All.push_back(X.P);
			const FOrder O = Brain.Step(Dt, Here, Yaw, Heroes[Prey].P, All, 0.8f, 1.f, M);
			Yaw = O.Yaw; Start = O.Start;
			const FPt Q{ Here.X + O.Dir.X * O.Speed * Dt, Here.Y + O.Dir.Y * O.Speed * Dt };
			if (M.Free(Q.X, Q.Y, Body - 12)) { Speed = Gap(Q, Here) / Dt; Here = Q; }
			if (Start != EMove::Rien)
			{
				Dr.Play(Start == EMove::Morsure ? A::EAct::DragonMorsure : Start == EMove::Queue ? A::EAct::DragonQueue : Start == EMove::GriffeG ? A::EAct::DragonGriffeG : Start == EMove::GriffeD ? A::EAct::DragonGriffeD : Start == EMove::BalaieG ? A::EAct::DragonBalaieG : A::EAct::DragonBalaieD, WarnOf(Start));
				NewThreat(Start, GroundBreath(M, Here, Yaw, Start, Floor));
				char Buf[64]; snprintf(Buf, sizeof Buf, "%.1f %d>%d  ", T, int(Start), Prey); Log += Buf;
				bFound |= IsBreath(Start);
				Prey = !bFound ? 0 : Rnd() < 0.4f ? int(Rnd() * 2.99f) : int(std::min_element(All.begin(), All.end(), [&](FPt a, FPt b) { return Gap(a, Here) < Gap(b, Here); }) - All.begin());
			}
		}
		In.Speed = Speed; In.Turn = Turn(LastYaw, Yaw) / Dt; LastYaw = Yaw; Dr.Update(In);

		// ce que le coup touche
		float Jt = -1; bool bBite = false;
		if (Th.Exists())
		{
			const float A0 = Th.T, B0 = Th.T += Dt, W = Th.Warn(); Jt = Th.IsJet() ? B0 - W : -1;
			for (FHeroSim& X : Heroes)
			{
				const bool bHit = Th.IsJet() ? X.Hurt > 1.6f && B0 > W && Th.B.Touches(std::max(0.f, A0 - W), B0 - W, X.P, HeroR) : A0 < W && B0 >= W && Reaches(Th.M, Th.At, Th.Yaw, X.P, HeroR);
				if (bHit) { X.Hurt = 0; X.An.Hurt(0.8f); Log += std::string("(") + X.Name + " touché) "; if (!Th.IsJet()) { const float D = std::max(1.f, Gap(X.P, Here)); X.V = { (X.P.X - Here.X) / D * 700, (X.P.Y - Here.Y) / D * 700 }; } }
			}
			if (!Th.IsJet() && A0 < W && B0 >= W) { bBite = true; Fx = Th.M == EMove::Morsure ? "morsure" : Th.M == EMove::Queue ? "queue" : "griffe"; const FPt Bp{ Th.At.X + std::cos(Th.Yaw * Rad) * BiteAhead, Th.At.Y + std::sin(Th.Yaw * Rad) * BiteAhead }; const bool bM = Th.M == EMove::Morsure; FxAt[0] = bM ? Bp.X : Th.At.X; FxAt[1] = bM ? Bp.Y : Th.At.Y; FxAt[2] = Th.Yaw + (Th.M == EMove::GriffeD ? ClawSide : -ClawSide); }
			for (; Jt >= 0 && FireStep < int(Embers.size()) && Jt >= Embers[FireStep].At; ++FireStep) Fire->Ignite(Embers[FireStep].P.X, Embers[FireStep].P.Y, Embers[FireStep].R, 1);
			if (B0 > W + (Th.IsJet() ? Th.B.Sweep() + JetFly + JetFade : 0.02f)) Th = {};
		}
		(void)bBite; Fire->Advance(Dt);

		// les héros
		for (FHeroSim& X : Heroes)
		{
			FPt Go{ 0, 0 }; const FPt Old = X.P; X.Hurt += Dt; X.Cd -= Dt; const float D = std::max(1.f, Gap(X.P, Here));
			const bool bCamp = &X == &Heroes[0] && T < 13.f; // le mage reste dans son coin, comme Benjamin
			if (Th.Exists() && (X.React -= Dt) <= 0) { const int Dir = Escape(M, Th, X.P, Rnd); if (Dir >= 0) { if (X.Dir < 0 || HitAlong(M, Th, X.P, X.Dir * 22.5f * Rad, HeroSpeed) >= 0) X.Dir = Dir; Go = { std::cos(X.Dir * 22.5f * Rad), std::sin(X.Dir * 22.5f * Rad) }; } }
			else if (!Th.Exists() && !bCamp && T > Down && std::fabs(D - X.Want) > 90) { const float S = D > X.Want ? 1.f : -0.7f; Go = { (Here.X - X.P.X) / D * S, (Here.Y - X.P.Y) / D * S }; }
			X.P = Run(M, X.P, Go, HeroSpeed); const FPt Thrown{ X.P.X + X.V.X * Dt, X.P.Y + X.V.Y * Dt }; if (M.Free(Thrown.X, Thrown.Y, HeroR)) X.P = Thrown; X.V = { X.V.X * 0.86f, X.V.Y * 0.86f };
			const float Vx = (X.P.X - Old.X) / Dt, Vy = (X.P.Y - Old.Y) / Dt; const bool bRun = std::hypot(Go.X, Go.Y) > 0.1f;
			const float Look = bRun ? std::atan2(Go.Y, Go.X) / Rad : std::atan2(Here.Y - X.P.Y, Here.X - X.P.X) / Rad;
			X.Yaw += Turn(X.Yaw, Look) * std::min(1.f, 12 * Dt);
			const float Ca = std::cos(X.Yaw * Rad), Sa = std::sin(X.Yaw * Rad);
			H::FInput Hi; Hi.MaxSpeed = HeroSpeed; Hi.VelForward = Vx * Ca + Vy * Sa; Hi.VelRight = Vy * Ca - Vx * Sa; Hi.Health = 0.8f;
			if (!bRun && X.Cd < 0 && T > Down && (X.Want > 500 || D < 420)) { X.An.Play(Rnd() < 0.25f ? X.Strong : X.Shot, 0.18f); X.Cd = X.Want > 500 ? 0.75f : 0.6f; }
			X.An.Update(Dt, Hi);
		}
		// caméra du jeu : elle suit le groupe à moitié
		ArcCouchFrame::FPoint G[3]; for (int i = 0; i < 3; ++i) G[i] = { Heroes[i].P.X, Heroes[i].P.Y, Floor };
		ArcCouchFrame::FFrame Want = ArcCouchFrame::Near(Whole, G, 3, 16.f / 9.f);
		CamLift.Step(T > Down && !bOldCam, Dt);
		if (CamLift.IsOn()) Want = ArcBossFrame::Mix(Want, ArcBossFrame::ShowHead(ArcBossFrame::OverBar(Want, G, 3, 16.f / 9.f, ArcBossFrame::Band(16.f / 9.f).Feet), { Here.X + std::cos(Yaw * Rad) * HeadAhead, Here.Y + std::sin(Yaw * Rad) * HeadAhead, Floor + HeadTop }, G, 3, 16.f / 9.f, ArcBossFrame::Band(16.f / 9.f)), CamLift.Way);
		 const float K = bCam ? 1 - std::exp(-2.5f * Dt) : 1.f; bCam = true;
		Cam.Center.X += (Want.Center.X - Cam.Center.X) * K; Cam.Center.Y += (Want.Center.Y - Cam.Center.Y) * K; Cam.Center.Z = Want.Center.Z; Cam.Dist += (Want.Dist - Cam.Dist) * K;

		const FV Mo = Mouth(Dr.GetPose(), Here, Yaw, Floor + Lift);
		if (Jt >= 0) ArcVorgath::Jet(Th.B, Jt, Mo.X, Mo.Y, Mo.Z, Puffs); else Puffs.clear();
		printf("%s{\"c\":[%.1f,%.1f,%.1f,%.1f],\"fx\":[\"%s\",%.0f,%.0f,%.1f],\"b\":[%.0f,%.0f,%.0f],", f ? ",\n" : "", Cam.Center.X, Cam.Center.Y, Cam.Center.Z, Cam.Dist, Fx, FxAt[0], FxAt[1], FxAt[2], Mo.X, Mo.Y, Mo.Z);
		printf("\"s\":\"%s\",\"a\":[{\"m\":\"dragon\",\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"w\":%.2f,\"f\":\"%s\",\"p\":[", T < Down ? "ciel" : IsBreath(Th.M) ? "souffle" : Th.M == EMove::Morsure ? "morsure" : Th.M == EMove::Queue ? "queue" : Th.M != EMove::Rien ? "griffe" : Speed > 60 ? "marche" : "", Here.X, Here.Y, Floor + Lift, Yaw, A::FaceName(Dr.GetPose().Face));
		for (int i = 0; i < A::NbPieces; ++i) { const A::FPieceDelta& P = Dr.GetPose().Pieces[i]; printf("%s[%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f]", i ? "," : "", P.X, P.Y, P.Z, P.QX, P.QY, P.QZ, P.QW, P.SX, P.SY, P.SZ); }
		printf("]}");
		for (FHeroSim& X : Heroes)
		{
			H::FInput Z; const H::FResult& Q = X.An.Update(0.f, Z);
			printf(",{\"m\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"w\":%.2f,\"h\":%d,\"f\":\"visage_%s\",\"p\":[", X.Name, X.P.X, X.P.Y, Floor, X.Yaw, int(X.Hurt < 0.35f), HeroFaces[Q.Face]);
			for (int i = 0; i < H::NumJoints; ++i) { const H::FPart& P = Q.Parts[i]; printf("%s[%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f]", i ? "," : "", P.Loc.X, P.Loc.Y, P.Loc.Z, P.Rot.X, P.Rot.Y, P.Rot.Z, P.Rot.W, P.Scale.X, P.Scale.Y, P.Scale.Z); }
			printf("]}");
		}
		printf("],\"j\":["); for (size_t i = 0; i < Puffs.size(); ++i) { const FPuff& P = Puffs[i]; printf("%s[%d,%.0f,%.0f,%.0f,%.3f,%.1f,%.1f,%.2f]", i ? "," : "", int(P.Kind), P.X, P.Y, P.Z, P.Size, P.Yaw, P.Pitch, P.Long); }
		printf("],\"m\":["); bFirst = true;
		// annonces : celle du souffle, ou le cercle et la part de tarte des coups
		if (Th.IsJet()) { for (const FMark& K2 : Marks) if (Th.T >= K2.Delay && Th.T < K2.Delay + K2.Life) { printf("%s[%d,%.0f,%.0f,%.1f,%.0f,%.0f,%.2f]", bFirst ? "" : ",", K2.bChevron ? 1 : K2.bDark ? 2 : 0, K2.X, K2.Y, K2.Yaw, K2.Width, K2.Long, std::min(1.f, 0.4f + (Th.T - K2.Delay) * 6)); bFirst = false; } }
		else if (std::vector<FMark> Cut; Th.Exists() ? StrikeMarks(M, Th.M, Th.At, Th.Yaw, Cut) : T >= Sky - 1.2f && T < Down && RoundMarks(M, Landing, 600, 2.f, Cut))
		{
			for (const FMark& K2 : Cut) if (Th.T >= K2.Delay) { printf("%s[%d,%.0f,%.0f,%.1f,%.0f,%.0f,1]", bFirst ? "" : ",", K2.bChevron ? 1 : K2.bDark ? 2 : 0, K2.X, K2.Y, K2.Yaw, K2.Width, K2.Long); bFirst = false; }
		}
		else if (Th.Exists() || (T >= Sky - 1.2f && T < Down))
		{
			const bool bClaw = Th.M == EMove::GriffeG || Th.M == EMove::GriffeD; const float Ra = !Th.Exists() ? 600 : bClaw ? ClawRange : Th.M == EMove::Queue ? TailRadius : BiteRadius;
			FPt O = Th.Exists() ? Th.At : Landing; if (Th.M == EMove::Morsure) O = { O.X + std::cos(Th.Yaw * Rad) * BiteAhead, O.Y + std::sin(Th.Yaw * Rad) * BiteAhead };
			const float A0 = bClaw ? Th.Yaw + (Th.M == EMove::GriffeD ? ClawSide : -ClawSide) - ClawAngle / 2 : 0, Wide = bClaw ? ClawAngle : 360; const int N = bClaw ? 9 : 26; const float Ch = 2 * Ra * std::sin(Wide / N / 2 * Rad);
			auto Out = [&](int Kd, float X, float Y, float W, float Wd, float L) { printf("%s[%d,%.0f,%.0f,%.1f,%.0f,%.0f,1]", bFirst ? "" : ",", Kd, X, Y, W, Wd, L); bFirst = false; };
			for (int i = 0; i < N; ++i) { const float E = A0 + Wide * i / N, Md = E + Wide / N / 2; Out(0, O.X + std::cos(E * Rad) * Ra, O.Y + std::sin(E * Rad) * Ra, Md + 90, 12, Ch); Out(2, O.X, O.Y, Md, Ch * 0.8f, Ra * 0.97f); }
			if (bClaw) for (float E : { A0, A0 + Wide }) Out(0, O.X, O.Y, E, 12, Ra);
		}
		Fire->Flames(Flames); printf("],\"g\":["); for (size_t i = 0; i < Flames.size() && i < 300; ++i) printf("%s[%.0f,%.0f,%.0f,%.2f,%d]", i ? "," : "", Flames[i].X, Flames[i].Y, Flames[i].Z, Flames[i].H, Flames[i].Seed);
		printf("]}");
	}
	printf("]}\n"); fprintf(stderr, "%s\n", Log.c_str());
	return 0;
}
