// Options, Interface : le joueur déplace, agrandit ou réduit chaque élément de l'écran, avec les vrais éléments sous les yeux.
// Places et tailles : ArcAthCore.h. Touches et enregistrement : ArcMenu.cpp.
#include "ArcHUD.h"
#include "ArcCouch.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMenu.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace
{
	const FLinearColor PageBone = FLinearColor::FromSRGBColor(FColor(0xF3, 0xE6, 0xC4));
	const FLinearColor PageSoft = FLinearColor::FromSRGBColor(FColor(0xD6, 0xCB, 0xB2));
	const FLinearColor PageGold = FLinearColor::FromSRGBColor(FColor(0xFF, 0xC9, 0x4A));
}

void AArcHUD::DrawInterfacePieces(float Dt)
{
	const TGuardValue<bool> Font(bMenuFont, false); // les éléments gardent leur police
	const TGuardValue<bool> Small(bBigMap, false);
	AArcPlayerController* PC = Cast<AArcPlayerController>(PlayerOwner);
	const UArcCouch* Couch = UArcCouch::Get(this);

	DrawTop(0.f); // l'étage, et la barre du boss s'il est là
	DrawMap(PC ? PC->GetHero() : nullptr);
	if (Couch && Couch->IsActive())
	{
		const TArray<AArcPlayerController*> All = Couch->Controllers();
		for (int32 i = 0; i < All.Num(); ++i)
		{
			const TGuardValue<ArcAth::FPlace> At(Shift, PlaceOf(ArcAth::Panneaux, i));
			if (AArcHero* H = All[i]->GetHero()) DrawCouchPanel(H, Canvas->ClipX * (i + 0.5f) / All.Num());
		}
	}
	else if (AArcHero* Me = PC ? PC->GetHero() : nullptr)
	{
		{
			const TGuardValue<ArcAth::FPlace> At(Shift, PlaceOf(ArcAth::Heros));
			DrawHero(Me, 0.f);
			DrawPurse(Me, Canvas->ClipX * 0.5f, false, 0.f);
		}
		const TGuardValue<ArcAth::FPlace> At(Shift, PlaceOf(ArcAth::Sorts));
		DrawSlots(Me, 0.f);
	}

	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (!BossBar.IsVisible() && !(G && G->Boss && !G->Boss->IsDead()))
	{
		// pas de boss devant toi : celui de l'étage prête sa barre
		const TGuardValue<ArcAth::FPlace> At(Shift, PlaceOf(ArcAth::Boss));
		bool bMissing = true;
		ArcBossBar::FInput In;
		In.Theme = SampleTheme();
		In.Pct = 0.7f;
		if (In.Theme != ArcBossBar::ETheme::Aucun)
		{
			BossSample.Update(In, Dt);
			PaintBossBar(BossSample, bMissing);
		}
		if (bMissing)
		{
			const float W = 460.f * U, X = (Canvas->ClipX - W) * 0.5f, Y = Canvas->ClipY - 260.f * U;
			Piece(TEXT("barre_boss"), X, Y, W, 30 * U);
			Fill(X + 6 * U, Y + 5 * U, W - 12 * U, 20 * U, 0.7f, FLinearColor(0.75f, 0.04f, 0.03f));
		}
		DrawBossName(TEXT("Nom du boss"), nullptr, 1.f);
	}

	{
		const TGuardValue<ArcAth::FPlace> At(Shift, PlaceOf(ArcAth::Annonce));
		Say(TEXT("Les annonces"), Canvas->ClipX * 0.5f, 182.f * U, 40.f * U, PageBone, 0.5f, true);
		Say(TEXT("s'affichent ici"), Canvas->ClipX * 0.5f, 219.f * U, 22.f * U, PageSoft, 0.5f, true);
	}
	{
		const TGuardValue<ArcAth::FPlace> At(Shift, PlaceOf(ArcAth::Journal));
		const float Top = FeedTop(Couch && Couch->IsActive());
		Say(TEXT("Événements : objets trouvés,"), 38.f * U, Top + 11.f * U, 18.f * U, PageSoft, 0.f, true);
		Say(TEXT("niveaux, alliés tombés"), 38.f * U, Top + 35.f * U, 18.f * U, PageSoft, 0.f, true);
	}
}

void AArcHUD::DrawInterfacePanel(const UArcMenu& Menu, float Mx, float My, int32& Over)
{
	const AArcPlayerController* PC = Cast<AArcPlayerController>(PlayerOwner);
	const bool bPad = PC && PC->IsUsingGamepad(), bPs = ArcPad::IsPlayStation(PC);
	const float W = 720.f * U, X = (Canvas->ClipX - W) * 0.5f, Y = 330.f * U, Cx = Canvas->ClipX * 0.5f;
	Piece(TEXT("texte"), X, Y, W, 350.f * U, FLinearColor(1.f, 1.f, 1.f, 0.94f));

	const int32 Size = FMath::RoundToInt32(ArcAth::Settle(Menu.GetPiece(), ArcAth::Layout().Of[Menu.GetPiece()], AthScreen()).Size * 100.f);
	Say(FString::Printf(TEXT("%s  ·  %d %%"), UArcMenu::PieceName(Menu.GetPiece()), Size), Cx, Y + 48 * U, 40.f * U, PageGold, 0.5f, true, W - 60.f * U);
	const auto Word = [bPs](const TCHAR* Xbox) { return ArcPad::Word(bPs, Xbox); };
	const FString Lines[] = {
		bPad ? TEXT("Stick gauche : déplacer    ") + Word(TEXT("LT")) + TEXT(" et ") + Word(TEXT("RT")) + TEXT(" : taille") : FString(TEXT("Glisse un élément avec la souris. Molette : taille")),
		bPad ? Word(TEXT("LB")) + TEXT(" et ") + Word(TEXT("RB")) + TEXT(" : changer d'élément") : FString(TEXT("Au clavier : Tab, les flèches, Page haut et Page bas")),
		bPad ? Word(TEXT("Y")) + TEXT(" : remettre celui-ci    ") + Word(TEXT("X")) + TEXT(" : ") + (Menu.GetItems().Num() > 0 ? Menu.GetItems()[0].Label.ToLower() : FString()) + TEXT("    ") + Word(TEXT("B")) + TEXT(" : terminé") : FString(TEXT("R : remettre celui-ci à sa place")) };
	for (int32 i = 0; i < int32(UE_ARRAY_COUNT(Lines)); ++i) Say(Lines[i], Cx, Y + (104.f + 36.f * i) * U, 25.f * U, PageBone, 0.5f, false, W - 60.f * U, true);

	const TArray<FArcMenuItem>& Items = Menu.GetItems();
	const float Bw = 310.f * U, Bh = 78.f * U, By = Y + 238.f * U;
	for (int32 i = 0; i < Items.Num(); ++i)
	{
		const float Bx = Cx + (i == 0 ? -Bw - 10.f * U : 10.f * U);
		const bool bOn = Mx >= Bx && Mx <= Bx + Bw && My >= By && My <= By + Bh;
		if (bOn) Over = i;
		const float Grow = bOn ? 6.f * U : 0.f;
		MenuPlaque(Bx - Grow, By - Grow * 0.4f, Bw + 2 * Grow, Bh + Grow * 0.8f, bOn);
		Say(Items[i].Label, Bx + Bw * 0.5f, By + Bh * 0.48f, 32.f * U, PageBone, 0.5f, true, Bw * 0.8f);
	}
}

void AArcHUD::DrawInterfacePage(UArcMenu& Menu, float Dt)
{
	if (!Menu.IsInGame()) DrawMenuScene(Menu.GetAwake(), Dt);
	DrawRect(FLinearColor(0.003f, 0.006f, 0.008f, 0.5f), 0, 0, Canvas->ClipX, Canvas->ClipY);
	DrawInterfacePieces(Dt);

	float Mx = -1.f, My = -1.f;
	if (PlayerOwner && PlayerOwner->GetMousePosition(Mx, My)) MenuMouse = FVector2D(Mx, My);
	const ArcAth::FScreen Sc = AthScreen();
	const float Ux = Mx / U, Uy = My / U;

	// le panneau s'efface pendant qu'on glisse un élément : il peut aller au milieu de l'écran
	int32 Button = INDEX_NONE;
	const bool bPanel = !Menu.IsDragging();
	const FBox2D Panel(FVector2D(Canvas->ClipX * 0.5f - 360.f * U, 330.f * U), FVector2D(Canvas->ClipX * 0.5f + 360.f * U, 680.f * U));

	// sous la souris : le plus petit, pour attraper aussi celui qui est posé sur un grand
	int32 Under = INDEX_NONE;
	float Least = 1e9f;
	for (int32 p = 0; p < ArcAth::NumPieces; ++p)
	{
		if (!ArcAth::IsUsed(p, Sc.bCouch) || (bPanel && Panel.IsInside(FVector2D(Mx, My)))) continue;
		for (int32 s = 0; s < (p == ArcAth::Panneaux ? Sc.Seats : 1); ++s)
		{
			const ArcAth::FRect R = ArcAth::Box(p, Sc, s);
			const float Area = (R.X1 - R.X0) * (R.Y1 - R.Y0);
			if (R.Has(Ux, Uy) && Area < Least) { Least = Area; Under = p; }
		}
	}

	const auto Frame = [this, &Sc](int32 p, const FLinearColor& C, float Thick, bool bName)
	{
		for (int32 s = 0; s < (p == ArcAth::Panneaux ? Sc.Seats : 1); ++s)
		{
			const FBox2D B = BoxOf(ArcAth::EPiece(p), s);
			const float T = FMath::Max(1.f, Thick * U), X = float(B.Min.X), Y = float(B.Min.Y), W = float(B.GetSize().X), H = float(B.GetSize().Y);
			DrawRect(C, X, Y, W, T);
			DrawRect(C, X, Y + H - T, W, T);
			DrawRect(C, X, Y, T, H);
			DrawRect(C, X + W - T, Y, T, H);
			if (!bName || s > 0) continue;
			// son nom, au-dessus du cadre ou dessous s'il touche le haut de l'écran
			const FString Name = UArcMenu::PieceName(p);
			const float Half = (Name.Len() * 6.f + 14.f) * U;
			const float Cx = KeepInside(X + W * 0.5f, Half), Cy = Y > 34.f * U ? Y - 17.f * U : Y + H + 17.f * U;
			DrawRect(FLinearColor(0.01f, 0.008f, 0.015f, 0.85f), Cx - Half, Cy - 15.f * U, 2.f * Half, 30.f * U);
			Say(Name, Cx, Cy, 21.f * U, C, 0.5f, false, 2.f * Half - 8.f * U, true);
		}
	};
	const int32 Mine = Menu.GetPiece();
	for (int32 p = 0; p < ArcAth::NumPieces; ++p)
	{
		if (ArcAth::IsUsed(p, Sc.bCouch) && p != Mine) Frame(p, p == Under ? PageBone : FLinearColor(0.9f, 0.85f, 0.7f, 0.3f), p == Under ? 2.f : 1.f, p == Under && !Menu.IsDragging());
	}
	if (bPanel) DrawInterfacePanel(Menu, Mx, My, Button);
	if (ArcAth::IsUsed(Mine, Sc.bCouch)) Frame(Mine, PageGold, 3.f, true); // par-dessus le panneau : on ne le perd jamais de vue

	Menu.SetHovered(Button, false);
	Menu.PointLayout(Sc, Ux, Uy, Under);
}
