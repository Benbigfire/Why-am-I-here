// Coups d'arme et chocs en pâte à modeler.
#include "ArcFx.h"

namespace ArcCoups
{
	/** Même teinte, plus franche : la lueur éclaircit déjà beaucoup la pâte. */
	FLinearColor Franche(const FLinearColor& C, float Force)
	{
		const float M = FMath::Max3(C.R, C.G, C.B);
		if (M < 0.01f) return C;
		return FLinearColor(FMath::Pow(C.R / M, Force) * M, FMath::Pow(C.G / M, Force) * M, FMath::Pow(C.B / M, Force) * M);
	}

	/** Morceau projeté par un coup, selon l'élément. */
	const TCHAR* Projection(EArcStyle S)
	{
		switch (S)
		{
		case EArcStyle::Feu: return TEXT("flamme_1");
		case EArcStyle::Froid: return TEXT("eclat_double");
		case EArcStyle::Foudre: return TEXT("zigzag");
		case EArcStyle::Eau: case EArcStyle::Poison: case EArcStyle::Huile: case EArcStyle::Sang: return TEXT("goutte");
		case EArcStyle::Arcane: case EArcStyle::Sacre: return TEXT("astre");
		default: return TEXT("copeau");
		}
	}

	/** Pièce à plat inclinée vers la caméra (toujours au sud, en hauteur), tournée au hasard. */
	FRotator FaceCamera(float Yaw)
	{
		return (FRotator(34.f, 0.f, 0.f).Quaternion() * FRotator(0.f, Yaw, 0.f).Quaternion()).Rotator();
	}

	void Fige(FArcFxPart& P)
	{
		P.From = 1.f; P.Grow = 0.01f; P.To = 1.f;
	}
}

void AArcFx::Slash(UWorld* W, const FVector& Loc, const FVector& Dir, float Range, float AngleDeg, const FLinearColor& Color)
{
	AArcFx* F = Spawn(W, Loc, 0.4f);
	if (!F) return;
	F->SetActorRotation(FRotator(0.f, Dir.Rotation().Yaw, 0.f));
	const float S = Range / 100.f;
	const EArcStyle Style = ArcClay::StyleOf(Color);
	const FLinearColor TonVif = ArcCoups::Franche(Color, 1.7f), TonSombre = ArcCoups::Franche(Color, 2.6f) * 0.75f;
	// les pièces couvrent 120 degrés : on les ouvre ou on les resserre pour montrer l'angle réel du coup
	const float Demi = FMath::Clamp(AngleDeg * 0.5f, 20.f, 89.f);
	const FVector Taille(S, S * FMath::Sin(FMath::DegreesToRadians(Demi)) / 0.866f, S * 1.3f);

	// le coup lui-même : trois poses qui se remplacent, comme en vraie pâte à modeler
	const TCHAR* Poses[] = { TEXT("taille_1"), TEXT("taille_2"), TEXT("taille_3") };
	const float Debut[] = { 0.f, 0.035f, 0.075f, 0.17f };
	for (int32 i = 0; i < 3; ++i)
	{
		FArcFxPart& P = F->Add(Poses[i], FVector::ZeroVector, Taille, TonVif, 0.6f, Debut[i + 1] - Debut[i], Debut[i]);
		ArcCoups::Fige(P);
	}
	// puis la traînée se déchire, la queue d'abord
	for (int32 i = 0; i < 5; ++i)
	{
		const float A = FMath::Lerp(-0.72f, 0.8f, i / 4.f) * Demi;
		const FVector Out = FRotator(0.f, A, 0.f).Vector();
		const FVector Tan(-Out.Y, Out.X, 0.f);
		const float L = S * Demi / 60.f * (i % 2 ? 0.5f : 0.62f);
		FArcFxPart& P = F->Add(TEXT("lambeau"), Out * Range * (i % 2 ? 0.76f : 0.89f), FVector(L * 1.1f, L, L), i % 2 ? TonSombre : TonVif, 0.6f, 0.09f + 0.03f * i, 0.17f);
		P.Rot = FRotator(0.f, A, 0.f);
		P.Velocity = Tan * Range * 0.9f;
		P.Drag = 6.f;
		P.From = 1.f; P.Grow = 0.01f; P.To = 0.05f;
	}
	// morceaux arrachés au bout du geste
	const FVector Bout = FRotator(0.f, Demi * 0.85f, 0.f).Vector();
	const FVector Suite(-Bout.Y, Bout.X, 0.f);
	for (int32 i = 0; i < 6; ++i)
	{
		const bool bGros = i % 2 == 0;
		const float T = S * (bGros ? 0.11f : 0.055f) * FMath::FRandRange(0.8f, 1.2f);
		FArcFxPart& P = F->Add(bGros ? ArcCoups::Projection(Style) : TEXT("miette"), Bout * Range * FMath::FRandRange(0.72f, 0.95f), FVector(T), bGros ? TonVif : TonSombre, 1.2f, 0.32f, 0.085f + 0.012f * i);
		P.Velocity = Suite * Range * FMath::FRandRange(1.f, 2.4f) + Bout * Range * FMath::FRandRange(0.f, 0.9f) + FVector(0, 0, FMath::FRandRange(120.f, 330.f));
		P.Gravity = 1300.f;
		P.FloorZ = -85.f;
		P.Rot = FRotator(FMath::FRand() * 360.f, FMath::FRand() * 360.f, 0.f);
		P.Spin = FRotator(FMath::FRandRange(-600.f, 600.f), FMath::FRandRange(-600.f, 600.f), 0.f);
		P.From = 1.f; P.Grow = 0.5f; P.To = 0.1f;
	}
}

void AArcFx::BurstSteel(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float InLife)
{
	AArcFx* F = Spawn(W, Loc, InLife * 0.6f);
	if (!F) return;
	const float S = Radius / 100.f;
	const bool bSang = ArcClay::StyleOf(Color) == EArcStyle::Sang;
	const FLinearColor TonVif = ArcCoups::Franche(Color, 2.2f), Coeur = ArcCoups::Franche(FMath::Lerp(Color, FLinearColor(1.f, 0.86f, 0.55f), 0.5f), 1.3f);
	const float Yaw = FMath::FRand() * 360.f;
	const FVector Avant(-20.f, 0.f, 30.f); // vers la caméra, pour sortir du corps touché

	// l'étoile claque d'un coup, puis se rétracte
	FArcFxPart& P = F->Add(TEXT("impact"), Avant, FVector(S, S, S * 0.9f), TonVif, 0.7f, InLife * 0.55f);
	P.Rot = ArcCoups::FaceCamera(Yaw);
	P.From = 0.35f; P.Grow = 0.16f;
	FArcFxPart& C = F->Add(TEXT("etoile"), Avant * 1.4f, FVector(S * 0.5f), Coeur, 0.9f, InLife * 0.4f, 0.025f);
	C.Rot = ArcCoups::FaceCamera(Yaw + 20.f);
	C.From = 0.3f; C.Grow = 0.25f;

	const int32 N = FMath::Clamp(int32(Radius / 14.f), 5, 12);
	for (int32 i = 0; i < N; ++i)
	{
		const bool bGros = i % 2 == 0;
		const FVector Dir = FRotator(FMath::FRandRange(10.f, 55.f), Yaw + 360.f * i / N, 0.f).Vector();
		const float T = FMath::Clamp(Radius / 100.f * (bGros ? 0.26f : 0.13f), bGros ? 0.14f : 0.07f, bGros ? 0.36f : 0.18f) * FMath::FRandRange(0.8f, 1.2f);
		FArcFxPart& M = F->Add(!bGros ? TEXT("miette") : (bSang ? TEXT("goutte") : TEXT("copeau")), Dir * Radius * 0.25f, FVector(T), bGros ? TonVif : Coeur, 0.9f, InLife * FMath::FRandRange(0.8f, 1.1f));
		M.Velocity = Dir * FMath::Max(260.f, Radius * 3.6f) * FMath::FRandRange(0.7f, 1.1f);
		M.Gravity = 1100.f;
		M.FloorZ = -85.f;
		M.Rot = FRotator(FMath::FRand() * 360.f, FMath::FRand() * 360.f, 0.f);
		M.Spin = FRotator(FMath::FRandRange(-700.f, 700.f), FMath::FRandRange(-500.f, 500.f), 0.f);
		M.From = 1.f; M.Grow = 0.4f; M.To = 0.1f;
	}
}

void AArcFx::RingSteel(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float InLife)
{
	AArcFx* F = Spawn(W, Loc + FVector(0, 0, 6), InLife);
	if (!F) return;
	const float S = Radius / 100.f;
	const FLinearColor TonVif = ArcCoups::Franche(Color, 1.9f), TonSombre = ArcCoups::Franche(Color, 2.6f) * 0.6f;

	// une seule vague de pâte soulevée, du centre jusqu'au bord exact ; le tourbillon garde son bourrelet, car ses lames remplissent déjà le cercle
	// (teintes pâles, comme la pluie de flèches : la zone montre déjà sa limite, quelques mottes suffisent)
	const bool bTourbillon = ArcClay::StyleOf(Color) == EArcStyle::Sang && Color.B > 0.2f;
	if (bTourbillon)
	{
		FArcFxPart& P = F->Add(TEXT("onde_fine"), FVector(0, 0, 8), FVector(S, S, FMath::Clamp(S * 0.5f, 1.2f, 2.6f)), TonVif, 0.7f, InLife);
		P.From = 0.2f; P.Grow = 0.6f; P.To = 0.98f;
		P.Gravity = 90.f / FMath::Square(InLife);
	}
	else if (Color.B < 0.55f) F->AddWave(TEXT("pan_choc"), Radius, FMath::Clamp(Radius * 0.2f, 35.f, 110.f), TonVif, TonVif * 0.75f, 0.5f);

	// tourbillon du guerrier : trois vraies lames qui tournent (le cri de guerre, plus orangé, n'en a pas)
	if (bTourbillon)
	{
		for (int32 i = 0; i < 3; ++i)
		{
			FArcFxPart& L = F->Add(TEXT("taille_3"), FVector(0, 0, 60.f + 14.f * i), FVector(S * (1.f - 0.1f * i), S * (1.f - 0.1f * i), S), i == 1 ? TonSombre : TonVif, 0.55f, InLife * 0.95f);
			L.Rot = FRotator(0.f, 120.f * i, 0.f);
			L.Spin = FRotator(0.f, 800.f, 0.f);
			L.From = 0.5f; L.Grow = 0.3f; L.To = 0.6f;
		}
	}
	const int32 N = FMath::Clamp(int32(Radius / 50.f), 5, 10);
	for (int32 i = 0; i < N; ++i)
	{
		const FVector Out = FRotator(0.f, 360.f * i / N + FMath::FRandRange(-9.f, 9.f), 0.f).Vector();
		FArcFxPart& M = F->Add(TEXT("miette"), Out * Radius * 0.25f + FVector(0, 0, 10), FVector(FMath::Clamp(S * 0.055f, 0.13f, 0.3f) * FMath::FRandRange(0.7f, 1.3f)), i % 2 ? TonVif : TonSombre, 0.5f, InLife * 1.2f, 0.03f);
		M.Velocity = Out * Radius * FMath::FRandRange(1.5f, 2.f) / InLife * 0.45f + FVector(0, 0, FMath::FRandRange(180.f, 380.f));
		M.Gravity = 1400.f;
		M.FloorZ = 0.f;
		M.Rot = FRotator(FMath::FRand() * 360.f, FMath::FRand() * 360.f, 0.f);
		M.Spin = FRotator(FMath::FRandRange(-500.f, 500.f), 0.f, 0.f);
		M.From = 1.f; M.Grow = 0.5f; M.To = 0.1f;
	}
}

void AArcFx::Whirl(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, bool bBlades)
{
	constexpr float Vie = 0.4f;
	AArcFx* F = Spawn(W, Loc, Vie);
	if (!F) return;
	const float S = Radius / 100.f;
	const FLinearColor TonVif = ArcCoups::Franche(Color, 1.7f), TonSombre = ArcCoups::Franche(Color, 2.6f) * 0.7f;
	const float Tour = FMath::FRand() * 360.f;
	if (bBlades)
	{
		// deux lames à hauteur de taille, jusqu'à la portée réelle du coup
		for (int32 i = 0; i < 2; ++i)
		{
			FArcFxPart& L = F->Add(TEXT("taille_3"), FVector(0, 0, 10.f - 12.f * i), FVector(S, S, S * 0.8f), i ? TonSombre : TonVif, 0.5f, Vie);
			L.Rot = FRotator(0.f, Tour + 180.f * i, 0.f);
			L.Spin = FRotator(0.f, 850.f, 0.f);
			L.From = 0.55f; L.Grow = 0.3f; L.To = 0.7f;
		}
		return;
	}
	// quelques morceaux de l'élément s'écartent du héros en l'air et s'éteignent en chemin : pas de cercle, pas de sol
	const TCHAR* Piece = ArcCoups::Projection(ArcClay::StyleOf(Color));
	const int32 N = FMath::CeilToInt32(12.f * Density(W));
	for (int32 i = 0; i < N; ++i)
	{
		const FVector Out = FRotator(0.f, Tour + 360.f * i / N, 0.f).Vector();
		FArcFxPart& P = F->Add(Piece, Out * 45.f, FVector(FMath::FRandRange(0.28f, 0.42f)), i % 2 ? TonSombre : TonVif, 0.8f, Vie * FMath::FRandRange(0.8f, 1.f));
		P.Velocity = Out * Radius * 3.2f + FVector(0, 0, 60.f);
		P.Drag = 3.5f;
		P.Rot = FRotationMatrix::MakeFromZX(Out, FVector::UpVector).Rotator();
		P.From = 0.4f; P.Grow = 0.25f;
	}
}

void AArcFx::Hit(UWorld* W, const FVector& Loc, float Size, const FLinearColor& Clay, bool bKill)
{
	AArcFx* F = Spawn(W, Loc, 0.45f);
	if (!F) return;
	const float S = FMath::Clamp(Size / 100.f, 0.35f, 1.2f) * (bKill ? 1.4f : 1.f);
	const float Tour = FMath::FRand() * 360.f;
	const FVector Avant(-30.f, 0.f, 45.f); // vers la caméra, devant le corps touché
	FArcFxPart& E = F->Add(TEXT("impact"), Avant, FVector(S), FLinearColor(1.f, 0.93f, 0.78f), 0.9f, bKill ? 0.2f : 0.13f);
	E.Rot = ArcCoups::FaceCamera(Tour);
	E.From = 0.5f; E.Grow = 0.2f;
	const int32 N = bKill ? 7 : FMath::CeilToInt32(4.f * Density(W));
	for (int32 i = 0; i < N; ++i)
	{
		const FVector Dir = FRotator(FMath::FRandRange(25.f, 60.f), Tour + 360.f * i / N, 0.f).Vector();
		FArcFxPart& P = F->Add(i % 2 ? TEXT("miette") : TEXT("copeau"), Dir * S * 25.f, FVector(S * FMath::FRandRange(0.22f, 0.36f)), Clay, 0.1f, 0.45f);
		P.Velocity = Dir * FMath::FRandRange(260.f, 420.f) * (bKill ? 1.3f : 1.f);
		P.Gravity = 1300.f;
		P.FloorZ = -Size;
		P.Rot = FRotator(FMath::FRand() * 360.f, FMath::FRand() * 360.f, 0.f);
		P.Spin = FRotator(FMath::FRandRange(-600.f, 600.f), 0.f, FMath::FRandRange(-400.f, 400.f));
		P.From = 1.f; P.Grow = 0.6f; P.To = 0.1f;
	}
}
