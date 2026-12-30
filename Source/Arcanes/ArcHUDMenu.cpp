// Dessin du menu principal. Images : Art/menu (rendues par Art/source/menu.py), importées par Outils/ath.ps1 -Importer.
// Les héros éveillés autour du feu montrent combien de joueurs vont jouer.
// Toutes les positions sont données pour un écran de 1080 de haut, puis multipliées par U.
#include "ArcHUD.h"
#include "ArcArena.h"
#include "ArcCouch.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcMenu.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"

namespace
{
	const FLinearColor MenuBone = FLinearColor::FromSRGBColor(FColor(0xF3, 0xE6, 0xC4));
	const FLinearColor MenuSoft = FLinearColor::FromSRGBColor(FColor(0xD6, 0xCB, 0xB2));
	const FLinearColor MenuGold = FLinearColor::FromSRGBColor(FColor(0xFF, 0xC9, 0x4A));
	const FLinearColor MenuSeats[] = { FLinearColor(1.f, 0.14f, 0.07f), FLinearColor(0.38f, 0.2f, 1.f), FLinearColor(1.f, 0.63f, 0.12f), FLinearColor(0.27f, 0.75f, 0.07f) };
	const FLinearColor MenuSalmon(1.f, 0.45f, 0.4f);
	constexpr float MenuX = 76.f;
	constexpr float MenuW = 470.f;
}

void AArcHUD::DrawMenuScene(int32 Awake, float Dt)
{
	const float Sw = Canvas->ClipX, Sh = Canvas->ClipY;
	DrawRect(FLinearColor(0.003f, 0.006f, 0.008f), 0, 0, Sw, Sh);

	// fondu : les héros s'éveillent ou se rendorment
	if (Awake != MenuAwake)
	{
		MenuAwakeOld = MenuAwake;
		MenuAwake = Awake;
		MenuBlend = MenuAwakeOld == 0 ? 1.f : 0.f;
	}
	MenuBlend = FMath::Min(1.f, MenuBlend + Dt * 2.2f);
	auto Scene = [&](int32 N, float Alpha)
	{
		UTexture2D* T = N > 0 ? Tex(FName(*FString::Printf(TEXT("T_Menu_fond_%d"), N))) : nullptr;
		if (!T) return;
		// l'image remplit l'écran sans se déformer ; ce qui dépasse est coupé
		const float Ti = float(T->GetSizeX()) / FMath::Max(1, T->GetSizeY()), Si = Sw / Sh;
		FBox2D Uv(FVector2D(0, 0), FVector2D(1, 1));
		if (Si > Ti) { const float Keep = Ti / Si; Uv.Min.Y = (1.f - Keep) * 0.6f; Uv.Max.Y = Uv.Min.Y + Keep; }
		else { const float Keep = Si / Ti; Uv.Min.X = (1.f - Keep) * 0.6f; Uv.Max.X = Uv.Min.X + Keep; }
		Tile(T, 0, 0, Sw, Sh, FLinearColor(1, 1, 1, Alpha), Uv);
	};
	if (MenuBlend < 1.f) Scene(MenuAwakeOld, 1.f);
	Scene(MenuAwake, MenuBlend);

	// ombre à gauche, pour lire les boutons
	constexpr int32 Bands = 32;
	for (int32 i = 0; i < Bands; ++i)
	{
		const float A = 0.72f * FMath::Square(1.f - float(i) / Bands);
		DrawRect(FLinearColor(0.003f, 0.006f, 0.008f, A), Sw * 0.5f * i / Bands, 0, Sw * 0.5f / Bands + 1.f, Sh);
	}

	// braises qui montent du feu ; chacune est une fonction du temps, rien à mémoriser
	const float Time = float(FMath::Fmod(FPlatformTime::Seconds(), 3600.0));
	for (int32 i = 0; i < 22; ++i)
	{
		const float Seed = FMath::Frac(i * 0.618f);
		const float T = FMath::Frac(Time * (0.16f + 0.1f * Seed) + Seed * 7.f);
		const float X = Sw * (0.68f + 0.05f * (FMath::Frac(i * 0.377f) - 0.5f)) + 34.f * U * T * FMath::Sin(Time * 1.7f + i);
		const float D = (3.f + 4.f * Seed) * U * (1.f - 0.5f * T);
		FLinearColor C(1.f, 0.36f, 0.07f, FMath::Min(1.f, T * 8.f) * (1.f - T));
		DrawRect(C, X, Sh * (0.67f - 0.5f * T), D, D);
	}
}

float AArcHUD::DrawMenuOverlay(const UArcMenu& Menu)
{
	const float Mx = Canvas->ClipX * 0.5f;
	if (Menu.GetPage() == EArcMenuPage::Debug)
	{
		DrawRect(FLinearColor(0.003f, 0.006f, 0.008f, 0.78f), 0, 0, Canvas->ClipX, Canvas->ClipY);
		Say(TEXT("Debug"), Mx, 150 * U, 92.f * U, MenuBone, 0.5f, true);
		return 0.f; // DrawDebugPage place ses colonnes elle-même
	}
	if (Menu.GetPage() == EArcMenuPage::Bosses)
	{
		// moins sombre : on garde le combat en vue
		DrawRect(FLinearColor(0.003f, 0.006f, 0.008f, 0.7f), 0, 0, Canvas->ClipX, Canvas->ClipY);
		Say(TEXT("Régler les boss"), Mx, 78 * U, 72.f * U, MenuBone, 0.5f, true);
		return 0.f;
	}
	if (Menu.GetPage() != EArcMenuPage::Defeat)
	{
		DrawRect(FLinearColor(0.003f, 0.006f, 0.008f, 0.7f), 0, 0, Canvas->ClipX, Canvas->ClipY);
		const TCHAR* Title = Menu.GetPage() == EArcMenuPage::Options ? TEXT("Options") : Menu.GetPage() == EArcMenuPage::Graphics ? TEXT("Graphismes") : TEXT("Pause");
		Say(Title, Mx, 270 * U, 92.f * U, MenuBone, 0.5f, true);
		return 390.f * U;
	}

	DrawRect(FLinearColor(0.02f, 0.003f, 0.004f, 0.78f), 0, 0, Canvas->ClipX, Canvas->ClipY);
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	const bool bGroup = G && G->PlayerArray.Num() > 1;
	Say(bGroup ? TEXT("Vous avez échoué") : TEXT("Tu as échoué"), Mx, 150 * U, 104.f * U, MenuSalmon, 0.5f, true, Canvas->ClipX * 0.9f);
	if (G)
	{
		const FString Reached = AArcArena::IsTrain() || AArcArena::IsVillage() || AArcArena::IsOuest() ? AArcArena::FloorName(G->Floor) : FString::Printf(TEXT("Étage %d, salle %d"), G->Floor, G->Room + 1);
		Say(Reached, Mx, 246 * U, 36.f * U, MenuBone, 0.5f, true);
	}
	// classement, puis les boutons dessous
	const float Top = 300.f * U, MaxW = Canvas->ClipX - 40.f * U;
	DrawScores(Mx, Top, MaxW);
	return Top + ScoresHeight(MaxW) + 20.f * U;
}

void AArcHUD::DrawFps()
{
	const UArcMenu* Menu = UArcMenu::Get(this);
	if (!Menu || !Menu->WantsFpsCounter()) return;
	const float Now = 1.f / FMath::Max(0.001f, float(FApp::GetDeltaTime())); // temps réel : juste aussi pendant la pause
	ShownFps = ShownFps > 0.f ? FMath::Lerp(ShownFps, Now, 0.05f) : Now;
	const FLinearColor C = ShownFps >= 55.f ? FLinearColor(0.45f, 1.f, 0.5f) : ShownFps >= 28.f ? MenuGold : MenuSalmon;
	Say(FString::Printf(TEXT("%d images/s"), FMath::RoundToInt32(ShownFps)), 236 * U, 18 * U, 22.f * U, C, 0.f, true); // à droite du portrait
}

void AArcHUD::MenuPlaque(float X, float Y, float W, float H, bool bOn)
{
	UTexture2D* T = Tex(bOn ? TEXT("T_Menu_plaque_1") : TEXT("T_Menu_plaque_0"));
	if (T) Tile(T, X, Y, W, H, FLinearColor::White);
	else DrawRect(bOn ? FLinearColor(0.5f, 0.09f, 0.02f, 0.95f) : FLinearColor(0.05f, 0.07f, 0.08f, 0.9f), X, Y, W, H);
}

int32 AArcHUD::DrawDebugPage(const UArcMenu& Menu, float Mx, float My)
{
	const TCHAR* Titles[] = { TEXT("Aller au boss"), TEXT("Héros"), TEXT("Donjon") };
	constexpr int32 Cols = 3;
	const float Gap = 24.f * U, W = FMath::Min(430.f * U, (Canvas->ClipX - 80.f * U - (Cols - 1) * Gap) / Cols), H = 54.f * U;
	const float Left = (Canvas->ClipX - Cols * W - (Cols - 1) * Gap) * 0.5f, Top = 290.f * U; // dix lignes tiennent au-dessus de la note
	const TArray<FArcMenuItem>& Items = Menu.GetItems();
	int32 Over = INDEX_NONE;
	for (int32 c = 0; c < Cols; ++c) Say(Titles[c], Left + c * (W + Gap) + W * 0.5f, Top - 38 * U, 38.f * U, MenuGold, 0.5f, true, W);
	for (int32 i = 0; i < Items.Num(); ++i)
	{
		const FArcMenuItem& It = Items[i];
		if (It.Action == EArcMenuAction::Title) continue; // un vide
		const bool bOn = i == Menu.GetSelected();
		const float X = Left + (i / UArcMenu::DebugRows) * (W + Gap), Y = Top + (i % UArcMenu::DebugRows) * (H + 6.f * U);
		if (Mx >= X && Mx <= X + W && My >= Y && My <= Y + H) Over = i;
		const float Grow = bOn ? 7.f * U : 0.f, Cy = Y + H * 0.48f;
		MenuPlaque(X - Grow, Y - Grow * 0.4f, W + 2 * Grow, H + Grow * 0.8f, bOn);
		if (It.Value.IsEmpty()) Say(It.Label, X + W * 0.5f, Cy, 32.f * U, MenuBone, 0.5f, true, W * 0.76f);
		else
		{
			Say(It.Label, X + W * 0.11f, Cy, 30.f * U, MenuBone, 0.f, true, W * 0.48f);
			Say(It.Value, X + W * 0.89f, Cy, 26.f * U, MenuGold, 1.f, true, W * 0.27f);
		}
	}
	const float Bottom = Top + UArcMenu::DebugRows * (H + 6.f * U);
	const FString Note = !Menu.GetNotice().IsEmpty() ? Menu.GetNotice()
		: FString(TEXT("Stuff au hasard : une arme, une armure, un objet magique, trois reliques du marchand et les cartes de chaque niveau, pour tout le groupe."));
	Paragraph(Note, Canvas->ClipX * 0.5f, Bottom + 34 * U, FMath::Min(1250.f * U, Canvas->ClipX - 80.f * U), 26.f * U, Menu.GetNotice().IsEmpty() ? MenuSoft : MenuGold, 3, 0.5f);
	return Over;
}

void AArcHUD::DrawMenu(UArcMenu& Menu)
{
	const double Real = FPlatformTime::Seconds();
	const float Dt = MenuLast > 0.0 ? FMath::Min(0.1f, float(Real - MenuLast)) : 0.f;
	const bool bJustOpened = Real - MenuLast > 0.25; // la souris a pu bouger en jeu : elle ne choisit rien à l'ouverture
	MenuLast = Real;
	Menu.Refresh();
	if (!UArcMenu::IsOpen(this)) return; // la partie vient de commencer
	const TGuardValue<bool> Font(bMenuFont, true);
	const bool bInGame = Menu.IsInGame();
	const float W = MenuW * U, X = bInGame ? (Canvas->ClipX - W) * 0.5f : MenuX * U, Cx = X + W * 0.5f;
	float Y = 458.f * U;
	if (Menu.GetPage() == EArcMenuPage::Interface)
	{
		DrawInterfacePage(Menu, Dt);
		return;
	}
	if (bInGame) Y = DrawMenuOverlay(Menu);
	else
	{
		DrawMenuScene(Menu.GetAwake(), Dt);
		if (UTexture2D* T = Tex(TEXT("T_Menu_titre")))
		{
			const float H = 390.f * U, Tw = H * T->GetSizeX() / FMath::Max(1, T->GetSizeY());
			Tile(T, Cx - Tw * 0.5f, 34 * U, Tw, H, FLinearColor::White);
		}
		else Say(TEXT("Why Am I Here?"), Cx, 220 * U, 72.f * U, MenuBone, 0.5f, true);
	}

	if (Menu.GetPage() == EArcMenuPage::Couch)
	{
		if (const UArcCouch* Couch = UArcCouch::Get(this)) DrawMenuSeats(*Couch);
		return;
	}

	float Mx = -1.f, My = -1.f;
	const bool bMouse = PlayerOwner && PlayerOwner->GetMousePosition(Mx, My);
	const bool bMoved = bMouse && !bJustOpened && !MenuMouse.Equals(FVector2D(Mx, My), 0.5f);
	if (bMouse) MenuMouse = FVector2D(Mx, My);

	if (Menu.GetPage() == EArcMenuPage::Bosses)
	{
		DrawBossPage(Menu, Mx, My, bMoved);
		return;
	}
	const TArray<FArcMenuItem>& Items = Menu.GetItems();
	const bool bDebug = Menu.GetPage() == EArcMenuPage::Debug;
	int32 Over = bDebug ? DrawDebugPage(Menu, Mx, My) : INDEX_NONE;
	int32 Small = 0;
	const bool bDense = Menu.GetPage() == EArcMenuPage::Graphics || Menu.GetPage() == EArcMenuPage::Options; // neuf lignes : plus basses, avec des réglages en toutes lettres
	const float RowH = Menu.GetPage() == EArcMenuPage::Options ? 42.4f : 60.f; // onze lignes, et la place d'une explication sous les options
	for (int32 i = 0; i < Items.Num() && !bDebug; ++i)
	{
		const FArcMenuItem& It = Items[i];
		const bool bOn = i == Menu.GetSelected();
		// à l'accueil, Options et Quitter partagent une ligne
		const bool bHalf = It.bSmall && Menu.GetPage() == EArcMenuPage::Root;
		const float Bw = bHalf ? W * 0.485f : W, H = (bDense ? RowH : It.bSmall ? 78.f : 102.f) * U;
		const float Bx = bHalf && Small == 1 ? X + W - Bw : X;
		if (Mx >= Bx && Mx <= Bx + Bw && My >= Y && My <= Y + H) Over = i;
		const float Grow = bOn ? 7.f * U : 0.f;
		const float Cy = Y + H * 0.48f;

		if (It.Action == EArcMenuAction::Address)
		{
			Piece(TEXT("texte"), Bx, Y + 6 * U, Bw, H - 12 * U, bOn ? FLinearColor(1.5f, 1.3f, 1.1f) : FLinearColor::White);
			const bool bCaret = bOn && FMath::Frac(Real * 1.4) < 0.5;
			const FString S = Menu.GetAddress();
			if (S.IsEmpty() && !bOn) Say(TEXT("Adresse de ton ami"), Bx + Bw * 0.5f, Cy, 30.f * U, MenuSoft, 0.5f, false, Bw * 0.86f, true);
			else Say(S + (bCaret ? TEXT("|") : TEXT(" ")), Bx + Bw * 0.5f, Cy, 34.f * U, MenuBone, 0.5f, false, Bw * 0.86f, true);
		}
		else
		{
			MenuPlaque(Bx - Grow, Y - Grow * 0.4f, Bw + 2 * Grow, H + Grow * 0.8f, bOn);
			const float Px = (bDense ? 30.f : It.bSmall ? 34.f : 44.f) * U;
			if (It.Value.IsEmpty()) Say(It.Label, Bx + Bw * 0.5f, Cy, Px, MenuBone, 0.5f, true, Bw * 0.76f);
			else
			{
				const float Set = (bDense ? 27.f : 34.f) * U;
				Say(It.Label, Bx + Bw * 0.13f, Cy, Set, MenuBone, 0.f, true, Bw * (bDense ? 0.42f : 0.5f));
				Say(It.Value, Bx + Bw * 0.87f, Cy, Set, MenuGold, 1.f, true, Bw * (bDense ? 0.31f : 0.24f));
			}
		}
		if (bHalf && Small == 0) { Small = 1; continue; }
		Y += H + (bDense ? 3.f : 6.f) * U;
	}
	Menu.SetHovered(Over, bMoved);

	if (Menu.GetPage() == EArcMenuPage::Options && Items.IsValidIndex(Menu.GetSelected()) && Items[Menu.GetSelected()].Action == EArcMenuAction::AutoCast)
	{
		Paragraph(TEXT("À la manette, ton héros attaque et lance ses sorts tout seul. En jeu, chacun peut changer avec la flèche du haut."),
			X + 6 * U, Y + 14 * U, W, 23.f * U, MenuSoft, 3, 0.f);
	}
	if (Menu.GetPage() == EArcMenuPage::Options && Items.IsValidIndex(Menu.GetSelected()) && Items[Menu.GetSelected()].Action == EArcMenuAction::Interface)
	{
		Paragraph(TEXT("Déplace, agrandis ou réduis la barre du boss, la carte, tes sorts et le reste de l'écran."), X + 6 * U, Y + 14 * U, W, 23.f * U, MenuSoft, 3, 0.f);
	}
	if (Menu.GetPage() == EArcMenuPage::Options && Items.IsValidIndex(Menu.GetSelected()) && Items[Menu.GetSelected()].Action == EArcMenuAction::PadButtons)
	{
		Paragraph(ArcPad::GetChoice() == 0 ? TEXT("Le jeu reconnaît la manette de chaque joueur. S'il se trompe, choisis ici.") : TEXT("Les mêmes boutons pour toutes les manettes."),
			X + 6 * U, Y + 14 * U, W, 23.f * U, MenuSoft, 3, 0.f);
	}
	if (Menu.GetPage() == EArcMenuPage::Options && Items.IsValidIndex(Menu.GetSelected()) && Items[Menu.GetSelected()].Action == EArcMenuAction::Drunk)
	{
		Paragraph(TEXT("Quand ton héros est soûl, l'image tangue un peu. Si ça te dérange, réduis cet effet ou coupe-le."), X + 6 * U, Y + 14 * U, W, 23.f * U, MenuSoft, 3, 0.f);
	}
	if (bInGame)
	{
		const bool bPause = Menu.GetPage() == EArcMenuPage::Pause;
		const bool bClient = GetNetMode() == NM_Client;
		if (Menu.IsConfirming())
		{
			const AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>();
			const int32 Saved = GM ? GM->SavedFloor() : 0;
			const FString Lost = GM && GM->SavedBetween() ? FString(TEXT("Tu pourras reprendre au début de ce passage.")) : GM && GM->SavedInWest() ? FString(TEXT("Tu pourras reprendre dans l'Ouest, à l'entrée du quartier.")) : Saved > 0 ? FString::Printf(TEXT("Tu pourras reprendre au début de l'étage %d."), Saved)
				: FString(GetNetMode() == NM_ListenServer ? TEXT("La partie sera perdue, pour tes amis aussi.") : TEXT("Ta partie sera perdue."));
			Say(Lost, Cx, Y + 30 * U, 28.f * U, MenuGold, 0.5f, true);
		}
		else if (Menu.GetPage() == EArcMenuPage::Defeat && bClient)
		{
			Say(TEXT("L'hôte peut relancer la partie."), Cx, Y + 30 * U, 28.f * U, MenuGold, 0.5f, true);
		}
		else if (bDense && Items.IsValidIndex(Menu.GetSelected()) && Items[Menu.GetSelected()].Action == EArcMenuAction::Quality)
		{
			Say(TEXT("Les lumières de la salle changent à l'étage suivant."), Cx, 344 * U, 25.f * U, MenuGold, 0.5f, true, 0.f, true);
		}
		const AArcPlayerController* PC = Cast<AArcPlayerController>(PlayerOwner);
		const bool bPad = PC && PC->IsUsingGamepad();
		const bool bPs = ArcPad::IsPlayStation(PC);
		const FString Leave = bPad ? ArcPad::Word(bPs, TEXT("B")) : FString(TEXT("Échap"));
		FString Help = bPad ? TEXT("Stick gauche ou flèches : changer    ") + ArcPad::Word(bPs, TEXT("A")) + TEXT(" : choisir") : FString(TEXT("Clic, ou flèches et Entrée"));
		if (bPause) Help += TEXT("    ") + Leave + TEXT(" : reprendre");
		else if (Menu.GetPage() != EArcMenuPage::Defeat) Help += TEXT("    ") + Leave + TEXT(" : retour");
		Say(Help, Cx, Canvas->ClipY - 74 * U, 27.f * U, MenuSoft, 0.5f, true, 0.f, true);
	}
	if (Menu.GetPage() == EArcMenuPage::Root)
	{
		const FString Note = Menu.GetSavedNote();
		if (!Note.IsEmpty()) Paragraph(Note, X + 6 * U, Y + 20 * U, W, 25.f * U, Menu.IsConfirming() ? MenuGold : MenuSoft, 3, 0.f);
	}
	if (Menu.GetPage() == EArcMenuPage::Online)
	{
		const FString Note = Menu.GetNotice().IsEmpty() ? FString(TEXT("Pour héberger, donne ton adresse à tes amis (port UDP 7777).")) : Menu.GetNotice();
		Paragraph(Note, X + 6 * U, Y + 24 * U, W, 25.f * U, Menu.GetNotice().IsEmpty() ? MenuSoft : MenuGold, 3, 0.f);
	}
}

void AArcHUD::DrawMenuSeats(const UArcCouch& Couch)
{
	const TArray<FArcSeat>& Seats = Couch.GetLobbySeats();
	const float X = MenuX * U, W = MenuW * U;
	const bool bPs = ArcPad::IsLastPlayStation();
	bool bKeyboardTaken = false;
	for (const FArcSeat& S : Seats) bKeyboardTaken |= S.bKeyboard;

	Say(TEXT("Qui joue ?"), X, 478 * U, 52.f * U, MenuBone, 0.f, true);
	for (int32 i = 0; i < UArcCouch::MaxSeats; ++i)
	{
		const float Y = (520.f + i * 88.f) * U, Cy = Y + 40.f * U;
		const bool bTaken = Seats.IsValidIndex(i);
		Piece(TEXT("texte"), X, Y, W, 80.f * U, bTaken ? FLinearColor::White : FLinearColor(0.6f, 0.6f, 0.6f, 0.75f));
		if (bTaken)
		{
			Piece(TEXT("bille"), X + 18 * U, Cy - 25 * U, 50.f * U, 50.f * U, MenuSeats[i]);
			Say(FString::FromInt(i + 1), X + 43 * U, Cy, 32.f * U, MenuBone, 0.5f, true);
			Say(FString::Printf(TEXT("Joueur %d"), i + 1), X + 88 * U, Cy, 32.f * U, MenuBone, 0.f, true);
			const bool bSeatPs = !Seats[i].bKeyboard && ArcPad::IsPlayStation(Seats[i].Pad);
			if (!Seats[i].bKeyboard) Key(ArcPad::Key(bSeatPs, TEXT("Y")), X + W - 196 * U, Cy, 0.62f); // la manette n'est pas la bonne ? un bouton la corrige
			Say(Seats[i].bKeyboard ? TEXT("Clavier") : bSeatPs ? TEXT("PlayStation") : TEXT("Xbox"), X + W - 24 * U, Cy, 25.f * U, MenuGold, 1.f, true);
		}
		else if (i == Seats.Num())
		{
			Say(TEXT("Rejoindre"), X + 24 * U, Cy, 30.f * U, MenuBone, 0.f, true);
			Key(ArcPad::Key(bPs, TEXT("A")), X + W - (bKeyboardTaken ? 50.f : 150.f) * U, Cy);
			if (!bKeyboardTaken) Key(TEXT("Espace"), X + W - 62 * U, Cy);
		}
		else Say(TEXT("Place libre"), X + 24 * U, Cy, 27.f * U, MenuSoft, 0.f, true);
	}
	Say(Seats.Num() > 1 ? ArcPad::Word(bPs, TEXT("Start")) + TEXT(" ou Entrée : jouer") : FString(TEXT("Il faut au moins deux joueurs")), X, 906 * U, 32.f * U, MenuGold, 0.f, true, W);
	Say(ArcPad::Word(bPs, TEXT("B")) + TEXT(" ou Échap : rendre sa place    ") + ArcPad::Word(bPs, TEXT("Y")) + TEXT(" : changer les boutons"), X, 950 * U, 24.f * U, MenuSoft, 0.f, true, W, true);
}
