// Ce qu'on peut toucher dans l'attaque du train. Le levier de conduite. Dynamite à renvoyer : la touche au-dessus d'elle et le chemin qu'elle prendra. Sur le coffre-fort, une boule par explosion reçue.
#include "ArcHUD.h"
#include "ArcConfort.h"
#include "ArcCoffreFort.h"
#include "ArcDynamite.h"
#include "ArcDynamiteCore.h"
#include "ArcHero.h"
#include "ArcOuest.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"
#include "ArcPrison.h"
#include "ArcQuetes.h"
#include "ArcSage.h"
#include "ArcTrappe.h"
#include "ArcTrain.h"
#include "ArcVillage.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"

void AArcHUD::DrawDynamites(const TArray<AArcHero*>& Heroes)
{
	bool bAny = false;
	TArray<const AArcDynamite*> Told;
	for (const AArcHero* H : Heroes)
	{
		if (!H || H->IsDead()) continue;
		const AArcDynamite* D = AArcDynamite::Near(*H);
		if (!D) continue;
		bAny = true;
		const AArcPlayerController* PC = Cast<AArcPlayerController>(H->GetController());
		const FLinearColor C = H->GetPlayerColor();
		// des points le long du vol, qui avancent vers le but
		const FVector Goal = H->DynamiteGoal();
		const float March = FMath::Frac(float(GetWorld()->GetTimeSeconds()) * 2.2f);
		constexpr int32 Dots = 9;
		for (int32 i = 0; i < Dots; ++i)
		{
			const float K = (i + March) / Dots;
			FVector S;
			if (!ToView(D->PathTo(Goal, K), S)) continue;
			// des billes de pâte, de plus en plus grosses vers le but ; la première et la dernière naissent et fondent sans saut
			const float R = (5.f + 7.f * K) * U, A = FMath::Clamp(FMath::Min(K, 1.f - K) * 7.f, 0.f, 1.f);
			Piece(TEXT("bille"), float(S.X) - R - 2.f * U, float(S.Y) - R - 0.5f * U, 2.f * R + 4.f * U, 2.f * R + 4.f * U, FLinearColor(0.02f, 0.015f, 0.03f, 0.6f * A));
			Piece(TEXT("bille"), float(S.X) - R, float(S.Y) - R, 2.f * R, 2.f * R, FLinearColor(C.R, C.G, C.B, A));
		}
		if (Told.Contains(D)) continue; // deux héros dessus : une seule étiquette
		Told.Add(D);
		FVector S;
		if (!ToView(D->Where() + FVector(0, 0, 95.f), S, 80.f * U)) continue;
		const bool bPad = PC && PC->IsUsingGamepad();
		const float X = float(S.X), Y = float(S.Y);
		Key(bPad ? ArcPad::Key(PC, TEXT("LB")) : FString(ArcConfort::KeyOf(4)), X - 48.f * U, Y, 1.f);
		Say(TEXT("Renvoyer"), X - 22.f * U, Y, 24.f * U, FLinearColor(1.f, 0.93f, 0.8f), 0.f, true);
	}
	// le levier de conduite : ce qu'il fera si on le tire
	for (const AArcHero* H : Heroes)
	{
		FVector S;
		if (!H || H->IsDead() || AArcDynamite::Near(*H) || !UArcTrain::AtLever(*H) || !ToView(UArcTrain::LeverSpot() + FVector(0, 0, 190.f), S, 80.f * U)) continue;
		const AArcPlayerController* PC = Cast<AArcPlayerController>(H->GetController());
		const float X = float(S.X), Y = float(S.Y);
		Key(PC && PC->IsUsingGamepad() ? ArcPad::Key(PC, TEXT("LB")) : FString(ArcConfort::KeyOf(4)), X - 78.f * U, Y, 1.f);
		Say(UArcTrain::Verb(UArcTrain::Next(UArcTrain::Notch(H))), X - 52.f * U, Y, 24.f * U, FLinearColor(1.f, 0.93f, 0.8f), 0.f, true);
		break;
	}
	// une cellule du shérif à ouvrir, une bière à commander : la même touche que pour parler
	for (const AArcHero* H : Heroes)
	{
		const int32 Cell = H ? UArcVillage::CellNear(*H) : -1;
		FVector S;
		const AArcTrappe* Trap = H && Cell < 0 ? AArcTrappe::Near(*H) : nullptr;
		const AArcQueteObjet* Dig = H && Cell < 0 && !Trap ? AArcQueteObjet::Near(*H) : nullptr;
		const AArcPrison* Jail = H && Cell < 0 && !Trap && !Dig ? AArcPrison::Near(*H) : nullptr; // la même chose, sur la grande carte
		const bool bBar = H && Cell < 0 && !Trap && !Dig && !Jail && UArcVillage::AtBar(*H);
		const bool bTrail = H && Cell < 0 && !Trap && !Dig && !Jail && !bBar && UArcOuest::AtTrail(*H);
		if (Cell < 0 && !Trap && !Dig && !Jail && !bBar && !bTrail) continue;
		const FVector Where = Trap ? Trap->Label(*H) : Dig ? Dig->GetActorLocation() + FVector(0, 0, 60.f) : bBar || bTrail ? H->GetActorLocation() + FVector(0, 0, 130.f) : (Jail ? Jail->GetActorLocation() : UArcVillage::CellSpot(Cell)) + FVector(0, 0, 215.f);
		if (!ToView(Where, S, 80.f * U)) continue;
		const AArcPlayerController* PC = Cast<AArcPlayerController>(H->GetController());
		const bool bPad = PC && PC->IsUsingGamepad();
		const float X = float(S.X), Y = float(S.Y);
		Key(bPad ? ArcPad::Key(PC, TEXT("A")) : FString(TEXT("Espace")), X - (bPad ? 78.f : 98.f) * U, Y, 1.f);
		Say(Trap ? Trap->Verb(*H) : Dig ? TEXT("Creuser") : bTrail ? TEXT("Prendre la route du village") : bBar ? TEXT("Demander une bière") : TEXT("Ouvrir la cellule"), X - 52.f * U, Y, 24.f * U, FLinearColor(1.f, 0.93f, 0.8f), 0.f, true);
		break;
	}
	// un socle du sage, ou le lit de son antre
	if (const UArcSage* Sage = UArcSage::Get(this)) for (const AArcHero* H : Heroes)
	{
		FVector Where, S;
		FString Verb;
		bool bKey = false;
		if (!H || !Sage->Prompt(*H, Where, Verb, bKey) || !ToView(Where, S, 80.f * U)) continue;
		const AArcPlayerController* PC = Cast<AArcPlayerController>(H->GetController());
		const bool bPad = PC && PC->IsUsingGamepad();
		if (bKey) Key(bPad ? ArcPad::Key(PC, TEXT("A")) : FString(TEXT("Espace")), float(S.X) - (bPad ? 78.f : 98.f) * U, float(S.Y), 1.f);
		Say(Verb, float(S.X) - (bKey ? 52.f * U : 0.f), float(S.Y), 24.f * U, FLinearColor(1.f, 0.93f, 0.8f), bKey ? 0.f : 0.5f, true);
	}
	for (TActorIterator<AArcCoffreFort> It(GetWorld()); It; ++It)
	{
		// les coups ne s'affichent que si on peut s'en servir, ou s'il est déjà entamé
		if (It->IsOpen() || !It->IsTarget() || (!bAny && It->GetHits() == 0)) continue;
		FVector S;
		const float D = 22.f * U;
		if (ToView(It->GetActorLocation() + FVector(0, 0, It->SignHigh()), S, 60.f * U)) Balls(float(S.X) - D * 1.15f * It->GetNeeded() * 0.5f, float(S.Y), D, It->GetHits(), It->GetNeeded(), FLinearColor(1.f, 0.58f, 0.07f));
	}
}
