// Page « Régler les boss » : pause ou F2, pour changer un boss en pleine partie. Réglages : ArcReglagesEnJeu.h, touches : ArcMenu.cpp.
// Toutes les positions sont données pour un écran de 1080 de haut, puis multipliées par U.
#include "ArcHUD.h"
#include "ArcMenu.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"
#include "ArcReglagesEnJeu.h"
#include "Engine/Canvas.h"

void AArcHUD::DrawBossPage(UArcMenu& Menu, float Mx, float My, bool bMoved)
{
	const FLinearColor Bone = FLinearColor::FromSRGBColor(FColor(0xF3, 0xE6, 0xC4)), Soft = FLinearColor::FromSRGBColor(FColor(0xD6, 0xCB, 0xB2)), Gold = FLinearColor::FromSRGBColor(FColor(0xFF, 0xC9, 0x4A));
	const float Cx = Canvas->ClipX * 0.5f;
	auto In = [Mx, My](float X, float Y, float W, float H) { return Mx >= X && Mx <= X + W && My >= Y && My <= Y + H; };

	// un onglet par boss
	const float TabsW = FMath::Min(1560.f * U, Canvas->ClipX - 60.f * U), TabGap = 8.f * U, TabW = (TabsW - (ArcBossPage::NumPages - 1) * TabGap) / ArcBossPage::NumPages;
	int32 Tab = INDEX_NONE;
	for (int32 i = 0; i < ArcBossPage::NumPages; ++i)
	{
		const float X = Cx - TabsW * 0.5f + i * (TabW + TabGap), Y = 138.f * U, H = 62.f * U;
		const bool bOn = i == Menu.GetBossPage(), bOver = In(X, Y, TabW, H);
		if (bOver) Tab = i;
		MenuPlaque(X, Y, TabW, H, bOn);
		Say(ArcBossPage::NomPage(i), X + TabW * 0.5f, Y + H * 0.48f, 27.f * U, bOn || bOver ? Gold : Bone, 0.5f, true, TabW * 0.8f);
	}

	// la liste : on n'en voit qu'une partie, elle suit la sélection
	const TArray<FArcMenuItem>& Items = Menu.GetItems();
	const float W = FMath::Min(1180.f * U, Canvas->ClipX - 80.f * U), X = Cx - W * 0.5f, Top = 218.f * U, Pitch = 54.f * U, H = 50.f * U;
	const int32 First = Menu.GetScroll(), Last = FMath::Min(Items.Num(), First + UArcMenu::BossRows);
	int32 Over = INDEX_NONE, Side = 0;
	for (int32 i = First; i < Last; ++i)
	{
		const FArcMenuItem& It = Items[i];
		const float Y = Top + (i - First) * Pitch, Cy = Y + H * 0.5f;
		if (It.Action == EArcMenuAction::Title)
		{
			Say(It.Label, X + 6.f * U, Cy + 5.f * U, 30.f * U, Gold, 0.f, true, W);
			continue;
		}
		const bool bOn = i == Menu.GetSelected();
		if (In(X, Y, W, H)) Over = i;
		DrawRect(bOn ? FLinearColor(0.42f, 0.09f, 0.02f, 0.95f) : FLinearColor(0.03f, 0.04f, 0.05f, 0.85f), X, Y, W, H);
		if (It.Line == INDEX_NONE)
		{
			Say(It.Label, Cx, Cy, 28.f * U, Bone, 0.5f, true, W * 0.9f);
			continue;
		}
		const float Btn = 58.f * U, Plus = X + W - Btn - 6.f * U, Minus = Plus - 270.f * U;
		const bool bLess = Over == i && In(Minus, Y, Btn, H), bMore = Over == i && In(Plus, Y, Btn, H);
		if (bLess) Side = -1;
		if (bMore) Side = 1;
		const bool bChanged = ArcBossPage::EstChange(It.Line);
		Say(It.Label, X + 22.f * U, Cy, 27.f * U, Bone, 0.f, true, Minus - X - 40.f * U);
		DrawRect(bLess ? FLinearColor(0.8f, 0.3f, 0.05f, 1.f) : FLinearColor(0.12f, 0.1f, 0.08f, 0.9f), Minus, Y + 5.f * U, Btn, H - 10.f * U);
		DrawRect(bMore ? FLinearColor(0.8f, 0.3f, 0.05f, 1.f) : FLinearColor(0.12f, 0.1f, 0.08f, 0.9f), Plus, Y + 5.f * U, Btn, H - 10.f * U);
		Say(TEXT("-"), Minus + Btn * 0.5f, Cy, 34.f * U, Bone, 0.5f, true);
		Say(TEXT("+"), Plus + Btn * 0.5f, Cy, 34.f * U, Bone, 0.5f, true);
		Say(It.Value, (Minus + Btn + Plus) * 0.5f, Cy, 28.f * U, bChanged ? Gold : Soft, 0.5f, true, Plus - Minus - Btn - 16.f * U);
	}
	// où l'on est dans la liste
	if (Items.Num() > UArcMenu::BossRows)
	{
		const float Tall = UArcMenu::BossRows * Pitch, Bar = Tall * UArcMenu::BossRows / Items.Num();
		DrawRect(FLinearColor(0.1f, 0.1f, 0.1f, 0.8f), X + W + 10.f * U, Top, 6.f * U, Tall);
		DrawRect(Gold, X + W + 10.f * U, Top + (Tall - Bar) * First / (Items.Num() - UArcMenu::BossRows), 6.f * U, Bar);
	}
	Menu.PointBoss(Tab, Side);
	Menu.SetHovered(Over, bMoved);

	// ce que fait la ligne choisie
	const FArcMenuItem* Now = Items.IsValidIndex(Menu.GetSelected()) ? &Items[Menu.GetSelected()] : nullptr;
	FString Note = Menu.GetNotice();
	const bool bNotice = !Note.IsEmpty();
	if (!bNotice && Now && Now->Line != INDEX_NONE)
	{
		const ArcBossPage::FLigne& L = ArcBossPage::Lignes()[Now->Line];
		Note = FString::Printf(TEXT("%s%sValeur de départ : %s."), L.Aide, *L.Aide ? TEXT(" ") : TEXT(""), *ArcBossPage::Affiche(Now->Line, L.Depart));
	}
	else if (!bNotice) Note = TEXT("Tes changements valent tout de suite, même sur le boss que tu combats. Ils sont gardés pour les parties suivantes.");
	Paragraph(Note, Cx, 836.f * U, W, 25.f * U, bNotice ? Gold : Soft, 3, 0.5f);

	const AArcPlayerController* PC = Cast<AArcPlayerController>(PlayerOwner);
	const bool bPs = ArcPad::IsPlayStation(PC);
	const FString Help = PC && PC->IsUsingGamepad()
		? ArcPad::Word(bPs, TEXT("LB")) + TEXT(" ") + ArcPad::Word(bPs, TEXT("RB")) + TEXT(" : autre boss    Gauche et droite : changer    ") + ArcPad::Word(bPs, TEXT("Y")) + TEXT(" : valeur de départ    ")
			+ ArcPad::Word(bPs, TEXT("X")) + TEXT(" : copier pour Claude    ") + ArcPad::Word(bPs, TEXT("B")) + TEXT(" : retour")
		: FString(TEXT("Clic sur - et +, ou flèches    Molette : descendre    Tab : autre boss    R : valeur de départ    C : copier pour Claude    Échap : retour"));
	Say(Help, Cx, Canvas->ClipY - 62.f * U, 24.f * U, Soft, 0.5f, true, Canvas->ClipX - 40.f * U, true);
}
