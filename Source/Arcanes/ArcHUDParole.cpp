// Les dialogues, à l'écran : la touche et le nom au-dessus de celui à qui l'on peut parler, puis sa bulle, faite avec les pièces en pâte
// des fiches. Elle ne couvre jamais le héros : s'il est derrière, elle passe sous les pieds de celui qui parle.
// Positions pour un écran de 1080 de haut.
#include "ArcHUD.h"
#include "ArcHero.h"
#include "ArcPad.h"
#include "ArcParole.h"
#include "ArcPlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/Paths.h"

namespace
{
	const FLinearColor TalkBone = FLinearColor::FromSRGBColor(FColor(0xF3, 0xE8, 0xCF));
	const FLinearColor TalkNight = FLinearColor::FromSRGBColor(FColor(0x2B, 0x23, 0x38));
	constexpr float TalkPx = 28.f;    // taille des lettres : lisibles sur l'écran de la Deck
	constexpr float TalkWide = 470.f; // largeur du texte, au plus
	constexpr float TalkPad = 26.f;

	/** Coupe la phrase en lignes de cette largeur, en pixels. OutWide : la plus longue. */
	TArray<FString> TalkLines(const FString& S, float Wide, float Px, float& OutWide)
	{
		TArray<FString> Lines, Words;
		OutWide = 0.f;
		if (!FSlateApplication::IsInitialized()) return Lines;
		const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		const FSlateFontInfo Font(FPaths::EngineContentDir() / TEXT("Slate/Fonts/Roboto-Bold.ttf"), FMath::Max(6.f, FMath::RoundToFloat(Px * 0.75f)));
		S.ParseIntoArray(Words, TEXT(" "));
		for (const FString& Word : Words)
		{
			const FString Try = Lines.Num() > 0 ? Lines.Last() + TEXT(" ") + Word : Word;
			if (Lines.Num() > 0 && float(Measure->Measure(Try, Font).X) <= Wide) Lines.Last() = Try;
			else Lines.Add(Word);
		}
		for (const FString& L : Lines) OutWide = FMath::Max(OutWide, float(Measure->Measure(L, Font).X));
		return Lines;
	}
}

/** Les murmures : une petite bulle de pensée au-dessus de la tête, avec ses deux billes. */
void AArcHUD::DrawMurmurs(const AArcHero* H)
{
	const UArcParole* Talk = UArcParole::Get(this);
	if (!Talk || !H) return;
	for (const UArcParole::FBubble& B : Talk->GetBubbles())
	{
		FVector Top;
		if (!B.Who.IsValid() || !ToView(B.Who->GetTop(), Top)) continue;
		const float Age = float(GetWorld()->GetTimeSeconds() - B.Since);
		const float K = FMath::Min(FMath::Clamp(Age / 0.18f, 0.f, 1.f), FMath::Clamp((B.Life - Age) / 0.25f, 0.f, 1.f)); // elle gonfle, puis se dégonfle
		if (K <= 0.f) continue;
		float Wide = 0.f;
		const float Px = 21.f * U, Step = Px * 1.2f, Pad = 14.f * U;
		const TArray<FString> Lines = TalkLines(B.Line, 230.f * U, Px, Wide);
		const float W = (Wide + 2.f * Pad) * K, Ht = (Lines.Num() * Step + 2.f * Pad) * K;
		const bool bLabel = Talk->GetNear() == B.Who.Get(); // la touche « Parler » est déjà là : la bulle se met au-dessus
		const float Foot = float(Top.Y) - (bLabel ? 74.f : 6.f) * U;
		const float X = FMath::Clamp(float(Top.X) + 14.f * U, 12.f * U, FMath::Max(12.f * U, Canvas->ClipX - W - 12.f * U)), Y = FMath::Max(80.f * U, Foot - 26.f * U - Ht);
		const float R0 = 5.f * U * K, R1 = 8.f * U * K;
		Piece(TEXT("bille"), Top.X - R0, Foot - 2.f * R0, 2.f * R0, 2.f * R0, TalkBone);
		Piece(TEXT("bille"), Top.X + 10.f * U - R1, Foot - 12.f * U - 2.f * R1, 2.f * R1, 2.f * R1, TalkBone);
		Piece(TEXT("fiche_bord"), X, Y, W, Ht);
		if (K >= 1.f) for (int32 i = 0; i < Lines.Num(); ++i) Say(Lines[i], X + W * 0.5f, Y + Pad + (i + 0.5f) * Step, Px, TalkNight, 0.5f, false, 0.f, true);
	}
}

void AArcHUD::DrawTalk(const AArcHero* H)
{
	DrawMurmurs(H);
	const UArcParole* Talk = UArcParole::Get(this);
	const AArcHabitant* Who = Talk && H ? Talk->GetNear() : nullptr;
	FVector Top;
	if (!Who || !ToView(Who->GetTop(), Top)) return;
	const AArcPlayerController* PC = Cast<AArcPlayerController>(H->GetController());
	const bool bPad = PC && PC->IsUsingGamepad();
	const FString Button = bPad ? ArcPad::Key(PC, TEXT("A")) : FString(TEXT("Espace"));

	if (!Talk->IsTalking())
	{
		const float Kw = (bPad ? 44.f : 78.f) * U, Gap = 10.f * U, Tw = 78.f * U;
		const float X = Top.X - (Kw + Gap + Tw) * 0.5f, Y = Top.Y - 14.f * U;
		Say(Talk->GetSpeakerName(), Top.X, Y - 38.f * U, 26.f * U, TalkBone, 0.5f, true);
		Key(Button, X + Kw * 0.5f, Y);
		Say(TEXT("Parler"), X + Kw + Gap, Y, 25.f * U, TalkBone, 0.f, true);
		return;
	}

	float Wide = 0.f;
	const float Px = TalkPx * U, Step = Px * 1.25f, Pad = TalkPad * U;
	const TArray<FString> Lines = TalkLines(Talk->GetLine(), TalkWide * U, Px, Wide);
	const float W = FMath::Max(Wide, 230.f * U) + 2.f * Pad, Ht = Lines.Num() * Step + 2.f * Pad + 12.f * U, Tail = 30.f * U;

	// des pieds au chapeau du héros : la bulle ne passe jamais devant lui
	const FVector At = H->GetActorLocation();
	const FVector Feet = Project(At - FVector(0, 0, 95.f)), Hat = Project(At + FVector(0, 0, 115.f)), Side = Project(At + FVector(0, 60.f, 0));
	const float Half = FMath::Abs(float(Side.X - Feet.X));
	const float X = FMath::Clamp(float(Top.X) - W * 0.5f, 24.f * U, FMath::Max(24.f * U, Canvas->ClipX - W - 24.f * U));
	const FVector Ground = Project(Who->GetActorLocation() - FVector(40.f, 0, 0));
	const float Above = FMath::Max(90.f * U, float(Top.Y) - Tail - Ht);
	const float Slack = bTalkBelow ? 40.f * U : 0.f; // elle ne saute pas d'un côté à l'autre pour un pas de trop
	// devant lui, le héros est plus bas à l'écran : au-dessus de la tête, la bulle ne le touche pas
	const bool bBehind = Feet.Y < Ground.Y - 20.f * U + Slack;
	bTalkBelow = bBehind && Feet.X + Half + Slack > X && Feet.X - Half - Slack < X + W && Feet.Y + Slack > Above && Hat.Y - Slack < Top.Y;
	const float Pop = 1.f - FMath::Clamp(Talk->GetAge() / 0.14f, 0.f, 1.f); // chaque bulle arrive d'un petit bond
	const float Y = (bTalkBelow ? float(Ground.Y) + Tail : Above) + (bTalkBelow ? -14.f : 14.f) * U * Pop * Pop;

	// la pointe d'abord : la bulle couvre sa moitié
	const float Tip = FMath::Clamp(float(Top.X), X + 60.f * U, X + W - 60.f * U), Edge = bTalkBelow ? Y + 6.f * U : Y + Ht - 6.f * U;
	Piece(TEXT("losange"), Tip - Tail, Edge - Tail, 2.f * Tail, 2.f * Tail);
	Piece(TEXT("fiche_bord"), X, Y, W, Ht);
	for (int32 i = 0; i < Lines.Num(); ++i) Say(Lines[i], X + Pad, Y + Pad + 8.f * U + (i + 0.5f) * Step, Px, TalkNight, 0.f, false, W - 2.f * Pad, true);

	const FString Name = Talk->GetSpeakerName();
	const float Nw = FMath::Min(W - 40.f * U, Name.Len() * 13.f * U + 44.f * U);
	Piece(TEXT("plaque"), X + 18.f * U, Y - 20.f * U, Nw, 40.f * U);
	Say(Name, X + 18.f * U + Nw * 0.5f, Y, 23.f * U, TalkBone, 0.5f, false, Nw - 24.f * U);
	Key(Button, X + W - (bPad ? 26.f : 44.f) * U, Y + Ht - 2.f * U, 0.85f);
	if (const int32 Price = Talk->GetPrice(); Price > 0) // le prochain appui coûte quelque chose : c'est écrit à côté de la touche
	{
		const float Kw = (bPad ? 52.f : 84.f) * U, Pw = 152.f * U;
		Piece(TEXT("plaque"), X + W - Kw - Pw, Y + Ht - 21.f * U, Pw, 38.f * U);
		Say(FString::Printf(TEXT("Donner %d $"), Price), X + W - Kw - Pw * 0.5f, Y + Ht - 2.f * U, 22.f * U, TalkBone, 0.5f, false, Pw - 20.f * U);
	}
}
