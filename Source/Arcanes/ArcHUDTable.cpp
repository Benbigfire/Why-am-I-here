// La table de fabrication, à l'écran : FTable (ArcTableEcran.cpp) dit quoi dessiner et où, pour un écran de 1080 de haut ; ici, on le dessine.
// Et la touche au-dessus d'un établi, ou d'un objet dont la pâte peut prendre l'empreinte.
#include "ArcHUD.h"
#include "ArcEmpreinte.h"
#include "ArcHero.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"
#include "ArcTable.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "GlobalRenderResources.h"

namespace
{
	FString TableText(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
}

void AArcHUD::DrawTable(UArcTable& Table)
{
	const float K = Canvas->ClipY / 1080.f;
	const TGuardValue<float> Scale(U, K); // Key s'en sert
	const TGuardValue<ArcAth::FPlace> At(Shift, ArcAth::FPlace());
	float Mx = 0.f, My = 0.f;
	const bool bMouse = PlayerOwner && PlayerOwner->GetMousePosition(Mx, My);
	const FVector2D Mouse(Mx / K, My / K);
	const ArcTable::FTable* T = Table.Refresh(this, Canvas->ClipX / K, bMouse ? &Mouse : nullptr);
	if (!T) return;
	const AArcPlayerController* PC = Cast<AArcPlayerController>(PlayerOwner);

	for (const ArcTable::FDraw& D : T->Draws())
	{
		const FLinearColor C(D.C[0], D.C[1], D.C[2], D.C[3]);
		const float X = float(D.X) * K, Y = float(D.Y) * K, W = float(D.W) * K, H = float(D.H) * K;
		switch (D.What)
		{
		case ArcTable::FDraw::Rect: DrawRect(C, X, Y, W, H); break;
		case ArcTable::FDraw::Piece:
			// son dos n'est pas encore importé : rien, plutôt qu'un rectangle gris
			if (D.S.compare(0, 4, "dos_") != 0 || Tex(FName(*(TEXT("T_Ath_") + TableText(D.S))))) Piece(*TableText(D.S), X, Y, W, H, C);
			break;
		case ArcTable::FDraw::Text: Say(TableText(D.S), X, Y, H, C, float(D.Align), D.bInk, W); break;
		case ArcTable::FDraw::Key: Key(D.bPadKey ? ArcPad::Key(PC, *TableText(D.S)) : TableText(D.S), X, Y, float(D.H)); break;
		case ArcTable::FDraw::Mesh:
		{
			if (!D.Front) break;
			TArray<FCanvasUVTri> Tris;
			Tris.Reserve(int32((D.Front->Ink.size() + D.Front->Paint.size()) / 3));
			for (const std::vector<ArcTable::FFront::FV>* L : { &D.Front->Ink, &D.Front->Paint }) for (size_t i = 0; i + 2 < L->size(); i += 3)
			{
				FCanvasUVTri& Tri = Tris.AddDefaulted_GetRef();
				FVector2D* const Pos[3] = { &Tri.V0_Pos, &Tri.V1_Pos, &Tri.V2_Pos };
				FLinearColor* const Col[3] = { &Tri.V0_Color, &Tri.V1_Color, &Tri.V2_Color };
				for (size_t v = 0; v < 3; ++v)
				{
					const ArcTable::FFront::FV& P = (*L)[i + v];
					*Pos[v] = FVector2D(X + P.X * W, Y - P.Y * W); // l'axe de l'arme monte
					*Col[v] = FLinearColor(P.R, P.G, P.B, 1.f);
				}
			}
			if (Tris.Num() == 0) break;
			FCanvasTriangleItem Item(Tris, GWhiteTexture);
			Item.BlendMode = SE_BLEND_Translucent;
			Canvas->DrawItem(Item);
			break;
		}
		}
	}
	DrawBag(Table.IsPad());
}

void AArcHUD::DrawBench(const AArcHero* H)
{
	const AArcEtabli* A = H ? AArcEtabli::Near(*H) : nullptr;
	FVector Top;
	if (!A || !ToView(A->GetTop(), Top)) return;
	const AArcPlayerController* PC = Cast<AArcPlayerController>(H->GetController());
	const bool bPad = PC && PC->IsUsingGamepad();
	const float Kw = (bPad ? 44.f : 78.f) * U, Gap = 10.f * U, Tw = 112.f * U;
	const float X = float(Top.X) - (Kw + Gap + Tw) * 0.5f, Y = float(Top.Y) - 14.f * U;
	Key(bPad ? ArcPad::Key(PC, TEXT("A")) : FString(TEXT("Espace")), X + Kw * 0.5f, Y);
	Say(TEXT("Fabriquer"), X + Kw + Gap, Y, 25.f * U, FLinearColor::FromSRGBColor(FColor(0xF3, 0xE8, 0xCF)), 0.f, true);
}

void AArcHUD::DrawMold(const AArcHero* H)
{
	const UArcEmpreintes* Molds = H ? UArcEmpreintes::Get(H) : nullptr;
	const UArcEmpreintes::FSpot* S = Molds ? Molds->Near(*H) : nullptr;
	FVector Top;
	if (!S || !ToView(S->P + FVector(0.f, 0.f, 215.f), Top)) return;
	const AArcPlayerController* PC = Cast<AArcPlayerController>(H->GetController());
	const bool bPad = PC && PC->IsUsingGamepad();
	const int32 Color = UArcEmpreintes::ColorOf(*H);
	const bool bRoom = UArcEmpreintes::HasRoom(*H);
	const FLinearColor Cream = FLinearColor::FromSRGBColor(FColor(0xF3, 0xE8, 0xCF));
	const FString Name = TableText(ArcTable::MoldName(S->Mold));
	const float X = float(Top.X), Y = float(Top.Y);
	if (Color == INDEX_NONE || !bRoom)
	{
		// ce qui lui manque, sans touche : le bouton reste la roulade
		Say(Name, X, Y - 14.f * U, 22.f * U, Cream.CopyWithNewOpacity(0.75f), 0.5f, true);
		Say(bRoom ? TEXT("Il te faut 3 boules de la même couleur") : TEXT("Tu portes déjà six armes"), X, Y + 14.f * U, 19.f * U, Cream.CopyWithNewOpacity(0.75f), 0.5f, true);
		return;
	}
	const float Kw = (bPad ? 44.f : 78.f) * U, Gap = 10.f * U, Tw = 13.f * U * float(Name.Len());
	const float X0 = X - (Kw + Gap + Tw) * 0.5f;
	Key(bPad ? ArcPad::Key(PC, TEXT("A")) : FString(TEXT("Espace")), X0 + Kw * 0.5f, Y - 16.f * U);
	Say(Name, X0 + Kw + Gap, Y - 16.f * U, 25.f * U, Cream, 0.f, true);
	Say(FString::Printf(TEXT("3 boules %s"), UTF8_TO_TCHAR(ArcTable::ClayPlural(Color))), X, Y + 18.f * U, 20.f * U, Cream, 0.5f, true);
}
