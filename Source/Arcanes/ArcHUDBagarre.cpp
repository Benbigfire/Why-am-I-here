// Bagarre du saloon : la touche au-dessus de ce qu'un héros peut prendre, et le chemin de ce qu'il lancerait ou tirerait.
#include "ArcBagarre.h"
#include "ArcBagarreCore.h"
#include "ArcArena.h"
#include "ArcDynamite.h"
#include "ArcHero.h"
#include "ArcHUD.h"
#include "ArcConfort.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"
#include "Engine/Canvas.h"

void AArcHUD::DrawBricoles(const TArray<AArcHero*>& Heroes)
{
	if (!AArcArena::IsBrawl()) return;
	const double Now = GetWorld()->GetTimeSeconds();
	TArray<const AArcBricole*> Told;
	for (AArcHero* H : Heroes)
	{
		if (!H || H->IsDead() || AArcDynamite::Near(*H)) continue;
		if (!H->GetHeld()) HeldSince.Remove(TWeakObjectPtr<const AArcHero>(H));
		AArcBricole* Item = nullptr;
		const EArcBricoleGeste Do = AArcBricole::What(*H, Item);
		if (Do == EArcBricoleGeste::Rien || !Item) continue;
		const bool bThrow = Do == EArcBricoleGeste::Lancer, bShoot = Do == EArcBricoleGeste::Tirer;
		const double Since = bThrow || bShoot ? Now - HeldSince.FindOrAdd(TWeakObjectPtr<const AArcHero>(H), Now) : 0.0;
		if (!bThrow) Item->Hint();
		// une baguette sert surtout à frapper : son chemin ne s'affiche que devant une boule
		if (bShoot || (bThrow && Item->GetKind() != ArcBagarre::Baguette))
		{
			const FVector Goal = H->DynamiteGoal();
			const FLinearColor C = H->GetPlayerColor();
			const float March = FMath::Frac(float(Now) * 2.2f);
			constexpr int32 Dots = 8;
			for (int32 i = 0; i < Dots; ++i)
			{
				const float K = (i + March) / Dots;
				FVector S;
				if (!ToView(Item->PathTo(Goal, K, bShoot), S)) continue;
				const float R = (4.f + 5.f * K) * U, A = FMath::Clamp(FMath::Min(K, 1.f - K) * 7.f, 0.f, 1.f) * (bShoot ? 1.f : 0.75f);
				Piece(TEXT("bille"), float(S.X) - R - 2.f * U, float(S.Y) - R - 0.5f * U, 2.f * R + 4.f * U, 2.f * R + 4.f * U, FLinearColor(0.02f, 0.015f, 0.03f, 0.6f * A));
				Piece(TEXT("bille"), float(S.X) - R, float(S.Y) - R, 2.f * R, 2.f * R, FLinearColor(C.R, C.G, C.B, A));
			}
		}
		if (Told.Contains(Item) || (bThrow && Since > 5.0)) continue;
		Told.Add(Item);
		FVector S;
		const FVector Over = bThrow ? H->GetActorLocation() + FVector(0, 0, 150.f) : Item->Where() + FVector(0, 0, 75.f);
		if (!ToView(Over, S, 110.f * U)) continue;
		const AArcPlayerController* PC = Cast<AArcPlayerController>(H->GetController());
		const bool bPad = PC && PC->IsUsingGamepad();
		const float X = float(S.X), Y = float(S.Y);
		Key(bPad ? ArcPad::Key(PC, TEXT("LB")) : FString(ArcConfort::KeyOf(4)), X - 78.f * U, Y, 1.f);
		Say((bShoot ? TEXT("Tirer ") : bThrow ? TEXT("Lancer ") : TEXT("Prendre ")) + Item->GetLabel(), X - 52.f * U, Y, 24.f * U, FLinearColor(1.f, 0.93f, 0.8f), 0.f, true);
	}
}
