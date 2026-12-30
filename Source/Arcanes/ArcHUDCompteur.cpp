// Ce qu'il reste à battre dans la vague, en pâte à modeler, en haut à droite.
#include "ArcHUD.h"
#include "ArcGameState.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"

namespace
{
	const FLinearColor CompteurBone = FLinearColor::FromSRGBColor(FColor(0xF3, 0xE8, 0xCF));
	const FLinearColor CompteurGreen = FLinearColor::FromSRGBColor(FColor(0x8F, 0xC2, 0x3C));
}

void AArcHUD::DrawCount(bool bSample)
{
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (!G || (!bSample && G->Phase != EArcPhase::Fight && G->Phase != EArcPhase::Boss)) return;
	const TGuardValue<ArcAth::FPlace> At(Shift, PlaceOf(ArcAth::Carte));
	const int32 Most = WaveMost, Last = WaveLeft;
	bCountSample = bSample;
	DrawEnemyCount(*G, Canvas->ClipX - 10.f * U, 10.f * U);
	bCountSample = false;
	if (bSample) { WaveMost = Most; WaveLeft = Last; } // l'exemple ne compte pas dans la vague
}

void AArcHUD::DrawEnemyCount(const AArcGameState& G, float Right, float Top)
{
	const double Real = FPlatformTime::Seconds();
	const int32 Left = bCountSample && G.EnemiesLeft <= 0 ? 8 : G.EnemiesLeft;
	if (WaveRound != G.Round) { WaveRound = G.Round; WaveMost = 0; }
	WaveMost = FMath::Max(WaveMost, Left); // les renforts comptent aussi
	if (Left < WaveLeft) WavePop = Real;
	WaveLeft = Left;
	if (Left <= 0) return;
	// un ennemi tombe : le gobelin sursaute
	const float Pop = 1.f + 0.22f * FMath::Sin(PI * FMath::Clamp(float(Real - WavePop) / 0.25f, 0.f, 1.f));

	const float W = 184.f * U, X = Right - W, Y = Top + 6 * U;
	Piece(TEXT("compteur"), X, Y, W, 82.f * U);
	const float Gw = 78.f * U * Pop, Gh = Gw * 70.f / 92.f;
	Piece(TEXT("gobelin"), X + 46 * U - Gw * 0.5f, Y + 32 * U - Gh * 0.5f, Gw, Gh);
	Say(FString::FromInt(Left), X + 130 * U, Y + 23 * U, 38.f * U * Pop, CompteurBone, 0.5f, true, 88.f * U);
	Say(Left > 1 ? TEXT("restants") : TEXT("restant"), X + 130 * U, Y + 50 * U, 18.f * U, CompteurBone, 0.5f, false, 88.f * U, true);
	Piece(TEXT("barre_mana"), X + 14 * U, Y + 62 * U, W - 28 * U, 12.f * U);
	Fill(X + 16 * U, Y + 64 * U, W - 32 * U, 8.f * U, float(Left) / FMath::Max(1, WaveMost), CompteurGreen);
}