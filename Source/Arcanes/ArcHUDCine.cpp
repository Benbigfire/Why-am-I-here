// Ce qu'une cinématique (ArcCine.h) écrit à l'écran : les bandes noires, la phrase de celui qui parle, le nom d'un boss, et comment passer.
#include "ArcCine.h"
#include "ArcHUD.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"
#include "Engine/Canvas.h"

namespace ArcCineLook
{
	const FLinearColor Cream(0.95f, 0.89f, 0.76f);
	const FLinearColor Ink(0.035f, 0.02f, 0.045f);
	constexpr float NamePx = 104.f, NickPx = 42.f, LinePx = 40.f; // à 1080 lignes
}

void AArcHUD::DrawCine(const AArcCine& Cine)
{
	const float W = Canvas->ClipX, H = Canvas->ClipY, Band = H * 0.11f * Cine.GetBands();
	DrawRect(FLinearColor::Black, 0, 0, W, Band);
	DrawRect(FLinearColor::Black, 0, H - Band, W, Band);
	for (const FArcSceneText& T : Cine.GetScene().Texts)
	{
		const float Age = Cine.GetTime() - T.At;
		if (Age < 0.f || Age > T.Time) continue;
		if (T.bCard) DrawNameCard(T, Age);
		else DrawSceneLine(T, Age, H - H * 0.11f);
	}

	const AArcCine::EHint Hint = Cine.GetHint();
	if (Hint == AArcCine::EHint::None) return;
	const AArcPlayerController* PC = Cast<AArcPlayerController>(PlayerOwner);
	const FString Button = PC && PC->IsUsingGamepad() ? ArcPad::Word(ArcPad::IsLastPlayStation(), TEXT("A")) : FString(TEXT("Espace"));
	const FString Say1 = Hint == AArcCine::EHint::Waiting ? (GetNetMode() == NM_Standalone ? FString() : FString(TEXT("On attend les autres pour passer")))
		: Hint == AArcCine::EHint::Again ? TEXT("Encore ") + Button + TEXT(" pour passer") : Button + TEXT(" : passer");
	Say(Say1, W - 40.f * U, H - H * 0.055f, 26.f * U, ArcCineLook::Cream * FLinearColor(1, 1, 1, 0.75f), 1.f, false, W * 0.6f, true);
}

void AArcHUD::DrawSceneLine(const FArcSceneText& T, float Age, float Bottom)
{
	const float A = ArcCine::Fade(Age, T.Time);
	FLinearColor C = ArcCineLook::Cream, Who = T.Color;
	C.A = Who.A = A;
	const float X = Canvas->ClipX * 0.5f, Max = Canvas->ClipX - 120.f * U;
	if (!T.Small.IsEmpty()) Say(T.Small, X, Bottom - 108.f * U, 28.f * U, Who, 0.5f, true, Max);
	Say(T.Big, X, Bottom - 58.f * U, ArcCineLook::LinePx * U, C, 0.5f, true, Max, true);
}

void AArcHUD::DrawNameCard(const FArcSceneText& T, float Age)
{
	const TGuardValue<bool> Font(bMenuFont, true); // les lettres rondes du titre du jeu
	const float A = ArcCine::Fade(Age, T.Time, 0.05f, 0.25f), W = Canvas->ClipX, H = Canvas->ClipY;
	const FString Name = T.Big.ToUpper();
	// à droite de l'image, le boss est à gauche ; dans une colonne trop étroite, au milieu
	const float Max = W * (bNarrowView ? 0.86f : 0.5f), Cx = W * (bNarrowView ? 0.5f : 0.705f), Cy = H * 0.6f;
	float Px = ArcCineLook::NamePx * U;
	float Wide = TextWidth(Name, Px);
	if (Wide > Max - 90.f * U) { Px *= (Max - 90.f * U) / Wide; Wide = TextWidth(Name, Px); }

	float Sw = 1.f, Sh = 1.f;
	ArcCine::Slab(Age, Sw, Sh);
	const float Pw = (Wide + 90.f * U) * Sw, Ph = Px * 1.5f * Sh;
	FLinearColor Clay = T.Color.LinearRGBToHSV();
	Clay.G = FMath::Min(0.9f, Clay.G * 1.1f);
	Clay.B = FMath::Clamp(Clay.B * 0.55f, 0.2f, 0.5f); // assez foncée pour que le nom ressorte
	Clay = Clay.HSVToLinearRGB();
	Clay.A = A;

	// le surnom sort de sous la plaque
	const float In = ArcCine::NickIn(Age);
	if (In > 0.f && !T.Small.IsEmpty())
	{
		float Np = ArcCineLook::NickPx * U, Nw = TextWidth(T.Small, Np);
		if (Nw > Max - 50.f * U) { Np *= (Max - 50.f * U) / Nw; Nw = TextWidth(T.Small, Np); }
		const float Ny = Cy + Px * 0.62f + Np * 0.95f * In, Nx = Cx + 26.f * U;
		FLinearColor Light = ArcCineLook::Cream, Ink = ArcCineLook::Ink;
		Light.A = A * In;
		Ink.A = A * In;
		Piece(TEXT("plein"), Nx - Nw * 0.5f - 28.f * U, Ny - Np * 0.72f, Nw + 56.f * U, Np * 1.44f, Light);
		Say(T.Small, Nx, Ny, Np, Ink, 0.5f);
	}
	Piece(TEXT("plein"), Cx - Pw * 0.5f, Cy - Ph * 0.5f, Pw, Ph, Clay);
	FLinearColor C = ArcCineLook::Cream;
	C.A = A;
	for (int32 i = 0; i < Name.Len(); ++i)
	{
		const float S = ArcCine::LetterSize(Age, i, Name.Len());
		if (S <= 0.f || Name[i] == TEXT(' ')) continue;
		const FString One = Name.Mid(i, 1);
		const float X = Cx - Wide * 0.5f + TextWidth(Name.Left(i + 1), Px) - TextWidth(One, Px) * 0.5f;
		Say(One, X, Cy + Px * ArcCine::LetterLift(i), Px * S, C, 0.5f, true);
	}
}
