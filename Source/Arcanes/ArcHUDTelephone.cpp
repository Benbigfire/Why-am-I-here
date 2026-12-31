// Le téléphone du sage, à l'écran : FFeed (ArcTelephoneCore.h) dit quoi dessiner et où, pour un écran de 1080 de haut ; ici, on le dessine.
#include "ArcHUD.h"
#include "ArcConfortCore.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"
#include "ArcTelephone.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/Paths.h"

void AArcHUD::DrawTelephone(UArcTelephone& Phone)
{
	const float K = Canvas->ClipY / 1080.f;
	const TGuardValue<float> Scale(U, K); // Key s'en sert
	const TGuardValue<ArcAth::FPlace> At(Shift, ArcAth::FPlace());
	float Mx = 0.f, My = 0.f;
	const bool bMouse = PlayerOwner && PlayerOwner->GetMousePosition(Mx, My);
	const FVector2D Mouse(Mx / K, My / K);
	if (!FSlateApplication::IsInitialized()) return;
	const TSharedRef<FSlateFontMeasure> Font = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	static const FString File = FPaths::EngineContentDir() / TEXT("Slate/Fonts/Roboto-Bold.ttf"); // celle de Say, en « léger »
	const ArcTel::FMeasure Measure = [this, &Font, K](const std::string& S, float Px)
	{
		return float(Font->Measure(FString(UTF8_TO_TCHAR(S.c_str())), FSlateFontInfo(File, FMath::Max(6.f, FMath::RoundToFloat(Grown(Px * K) * 0.75f)))).X) / K;
	};
	const ArcTel::FFeed* Fil = Phone.Refresh(this, Canvas->ClipX / K, bMouse ? &Mouse : nullptr, Measure, K + 100.f * ArcConfort::Now().Text);
	if (!Fil) return;
	const AArcPlayerController* PC = Cast<AArcPlayerController>(PlayerOwner);

	for (const ArcTel::FDraw& D : Fil->Draws(Canvas->ClipX / K, Phone.IsPad()))
	{
		const FString S(UTF8_TO_TCHAR(D.S.c_str()));
		const FLinearColor Web(D.C.R, D.C.G, D.C.B);
		FLinearColor C = FLinearColor::FromSRGBColor(Web.ToFColor(false)); // écrites comme dans une page web
		C.A = D.C.A;
		const float X = D.X * K, Y = D.Y * K, W = D.W * K, H = D.H * K;
		switch (D.What)
		{
		case ArcTel::FDraw::Rect: DrawRect(C, X, Y, W, H); break;
		case ArcTel::FDraw::Image: Tile(Phone.Picture(D.S), X, Y, W, H, FLinearColor::White, FBox2D(FVector2D(0.0, D.V0), FVector2D(1.0, D.V1))); break;
		case ArcTel::FDraw::Text: Say(S, X, Y, H, C, D.Align, D.bInk, W, true); break;
		case ArcTel::FDraw::Key: Key(Phone.IsPad() && S.Len() == 1 ? ArcPad::Key(PC, *S) : S, X, Y, D.H); break;
		}
	}
}
