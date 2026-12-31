// La pâte, à l'écran : ce qu'il y a dans le sac (une boule et un nombre par couleur, puis le total), et « Construire » au-dessus d'un tas.
// Positions pour un écran de 1080 de haut. Le sac lui-même : ArcSac.h.
#include "ArcHUD.h"
#include "ArcArena.h"
#include "ArcHero.h"
#include "ArcPad.h"
#include "ArcPate.h"
#include "ArcPlayerController.h"
#include "ArcSac.h"
#include "ArcSkill.h"
#include "Engine/Canvas.h"

namespace
{
	const FLinearColor BagBone = FLinearColor::FromSRGBColor(FColor(0xF3, 0xE8, 0xCF));
	const FLinearColor BagWarm = FLinearColor::FromSRGBColor(FColor(0xFF, 0xC4, 0x5A));
}

void AArcHUD::DrawClay(const AArcHero* H)
{
	const UArcSac* Sac = UArcSac::Of(H);
	if (!Sac || (Sac->Total() == 0 && !AArcArena::IsOuest())) return; // dans la tour, un sac vide ne prend pas de place
	const bool bFull = Sac->Room() == 0;
	const float Pop = FMath::Square(1.f - FMath::Clamp(float(FPlatformTime::Seconds() - Sac->GetChanged()) / 0.22f, 0.f, 1.f));
	const float D = 30.f * U, Step = 66.f * U, W = 4.f * Step + 108.f * U, Ht = 52.f * U, X = 26.f * U;
	float Y = Canvas->ClipY - 26.f * U - Ht;
	const AArcPlayerController* PC = Cast<AArcPlayerController>(PlayerOwner);
	if (PC && PC->IsUsingGamepad())
	{
		// à la manette, l'aide « Roulade » est à gauche des sorts (DrawSlots) : sur un écran étroit comme la Deck, le sac se range au-dessus
		const ArcAth::FPlace Slots = PlaceOf(ArcAth::Sorts);
		const float Rx = Canvas->ClipX * 0.5f - (ArcSkill::Has(*H) ? 488.f : 338.f) * U, Half = FMath::Max(30.f * U, TextWidth(TEXT("Roulade"), 23.f * U) * 0.5f);
		const float HelpTop = Slots.Y(Canvas->ClipY - 98.f * U + 40.f * U - Grown(23.f * U));
		if (Slots.X(Rx - Half) < X + W + 12.f * U && Slots.X(Rx + Half) > X) Y = FMath::Min(Y, HelpTop - 8.f * U - Ht);
	}
	const float Cy = Y + Ht * 0.5f;
	Piece(TEXT("plaque"), X, Y, W, Ht);
	for (int32 c = 0; c < ArcPate::Colors; ++c)
	{
		const int32 N = Sac->Count(c);
		const float Cx = X + 34.f * U + c * Step, S = D * (N > 0 ? 1.f + 0.18f * Pop : 0.8f);
		FLinearColor Tint = ArcPate::Color(c);
		Tint.A = N > 0 ? 1.f : 0.3f;
		Piece(TEXT("bille"), Cx - S * 0.5f, Cy - S * 0.5f, S, S, Tint);
		if (N > 0) Say(FString::FromInt(N), Cx + D * 0.62f, Cy, 26.f * U, BagBone, 0.f, true);
	}
	Say(FString::Printf(TEXT("%d/%d"), Sac->Total(), Sac->GetMax()), X + W - 22.f * U, Cy, (24.f + 4.f * Pop) * U, bFull ? BagWarm : BagBone, 1.f, true);
}

void AArcHUD::DrawBuild(const AArcHero* H)
{
	const AArcOuvrage* O = H ? AArcOuvrage::Near(*H) : nullptr;
	FVector Top;
	if (!O || !ToView(O->GetTop(), Top)) return;
	const AArcPlayerController* PC = Cast<AArcPlayerController>(H->GetController());
	const bool bPad = PC && PC->IsUsingGamepad();
	const FString Button = bPad ? ArcPad::Key(PC, TEXT("A")) : FString(TEXT("Espace"));
	const float Kw = (bPad ? 44.f : 78.f) * U, Gap = 10.f * U, Tw = 126.f * U;
	const float X = Top.X - (Kw + Gap + Tw) * 0.5f, Y = Top.Y - 14.f * U;
	Key(Button, X + Kw * 0.5f, Y);
	Say(TEXT("Construire"), X + Kw + Gap, Y, 25.f * U, BagBone, 0.f, true);
	if (O->IsHeld() || O->GetPart() > 0.f)
	{
		const float W = 170.f * U, Bx = Top.X - W * 0.5f, By = Y + 30.f * U;
		DrawRect(FLinearColor(0.02f, 0.015f, 0.03f, 0.8f), Bx - 3.f * U, By - 3.f * U, W + 6.f * U, 16.f * U);
		DrawRect(BagWarm, Bx, By, W * O->GetPart(), 10.f * U);
	}
	else Say(TEXT("maintenir"), Top.X, Y + 32.f * U, 19.f * U, BagBone, 0.5f, true);
}
