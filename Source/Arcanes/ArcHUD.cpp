#include "ArcHUD.h"
#include "ArcCine.h"
#include "ArcHero.h"
#include "ArcCouch.h"
#include "ArcMenu.h"
#include "ArcMonster.h"
#include "ArcPad.h"
#include "ArcBosses.h"
#include "ArcMicacael.h"
#include "ArcForgeron.h"
#include "ArcGameState.h"
#include "ArcPickup.h"
#include "ArcStatusComponent.h"
#include "ArcAbilities.h"
#include "ArcQuetes.h"
#include "ArcTable.h"
#include "ArcTelephone.h"
#include "ArcPlayerController.h"
#include "ArcEntremonde.h"
#include "ArcIntro.h"
#include "ArcGalerie.h"
#include "ArcPeintures.h"
#include "ArcArena.h"
#include "ArcTrain.h"
#include "ArcShop.h"
#include "ArcVillage.h"
#include "ArcOuest.h"
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "HAL/PlatformTime.h"
#include "Misc/ScopeExit.h"

namespace
{
	const FLinearColor Parchment(0.92f, 0.86f, 0.74f);
	const FLinearColor Dim(0.6f, 0.56f, 0.5f);
	constexpr float SmallPx = 17.f, MediumPx = 26.f, LargePx = 44.f; // hauteurs de texte pour un écran de 1080
	constexpr int32 HudMapCells = 28;
	const FLinearColor MapInk(0.28f, 0.17f, 0.08f);
	const FLinearColor MapPaper(0.82f, 0.7f, 0.48f);
}

void AArcHUD::OnFloorChanged(int32 NewFloor)
{
	FloorFade = 1.8f;
	RevealedFloor = -1;
}

int32 AArcHUD::NumPlayers() const
{
	const AGameStateBase* G = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	return G ? FMath::Max(1, G->PlayerArray.Num()) : 1;
}

bool AArcHUD::MakeRoom(float Value)
{
	// place comptée : 10 chiffres seul, 7 à deux, 5 à trois et plus ; le plus petit cède la sienne
	const int32 Most = NumPlayers() <= 1 ? 10 : NumPlayers() == 2 ? 7 : 5;
	int32 Numbers = 0, Least = INDEX_NONE, LeastValue = FMath::RoundToInt32(Value);
	for (int32 i = 0; i < Floats.Num(); ++i)
	{
		if (!Floats[i].Text.IsNumeric()) continue;
		++Numbers;
		const int32 V = FMath::Abs(FCString::Atoi(*Floats[i].Text));
		if (V < LeastValue) { LeastValue = V; Least = i; }
	}
	if (Numbers >= Most)
	{
		if (Least == INDEX_NONE) return false;
		Floats.RemoveAt(Least);
	}
	return true;
}

void AArcHUD::AddWorldText(const FVector& Loc, const FString& Text, const FLinearColor& Color, bool bBig)
{
	// cinq ennemis éteints d'un coup : le mot une seule fois
	if (!Text.IsEmpty() && Floats.ContainsByPredicate([&](const FFloat& E) { return E.Sum <= 0.f && E.Age < 0.6f && E.Text == Text && FVector::DistSquared2D(E.Loc, Loc) < FMath::Square(500.f); })) return;
	const bool bNumber = Text.IsNumeric();
	if (!bNumber)
	{
		// les petits mots (étourdi, dégel...) répètent la pastille du personnage : seuls les grands restent, quatre au plus
		if (!bBig) return;
		int32 Words = 0;
		for (int32 i = Floats.Num() - 1; i >= 0; --i)
		{
			if (!Floats[i].Text.IsNumeric() && ++Words >= 4) Floats.RemoveAt(i);
		}
		Floats.Add({ Loc, Text, Color, true, 0.f });
		return;
	}
	// deux coups rapprochés sur le même ennemi : un seul chiffre qui grossit
	for (FFloat& F : Floats)
	{
		if (F.Sum > 0.f || F.Age > 0.6f || !F.Text.IsNumeric() || F.Text.StartsWith(TEXT("+")) != Text.StartsWith(TEXT("+")) || FVector::Dist2D(F.Loc, Loc) > 130.f) continue;
		if (Text.StartsWith(TEXT("+")) && !F.Color.Equals(Color, 0.05f)) continue; // des pièces ne s'ajoutent pas à des soins
		const int32 Sum = FCString::Atoi(*F.Text) + FCString::Atoi(*Text);
		F.Text = Text.StartsWith(TEXT("+")) ? FString::Printf(TEXT("+%d"), Sum) : FString::FromInt(Sum);
		F.bBig |= bBig || Sum >= 40;
		F.Age = FMath::Min(F.Age, 0.1f);
		return;
	}
	if (!MakeRoom(FMath::Abs(FCString::Atof(*Text)))) return;
	Floats.Add({ Loc, Text, Color, bBig, 0.f });
}

void AArcHUD::AddDamage(AArcCharacterBase* Victim, const FVector& Loc, float Amount, const FLinearColor& Color, AArcCharacterBase* By, bool bDot)
{
	const UArcCouch* Couch = UArcCouch::Get(this);
	const bool bShared = Couch && Couch->IsActive() && !Couch->IsSplit();
	const AArcPlayerController* PC = Cast<AArcPlayerController>(PlayerOwner);
	const auto Mine = [&](const AArcCharacterBase* C)
	{
		const AArcHero* H = Cast<AArcHero>(C);
		if (!H && C) H = C->GetMaster();
		return H && (bShared ? H->IsLocallyControlled() : PC && PC->GetHero() == H);
	};
	const bool bHurtsMe = Cast<AArcHero>(Victim) && Mine(Victim);
	if (!bHurtsMe && (bDot || !Mine(By))) return; // brûlure, poison : le logo au-dessus de l'ennemi le dit déjà
	const double Now = GetWorld()->GetTimeSeconds();
	FFloat* F = Floats.FindByPredicate([&](const FFloat& E) { return E.Sum > 0.f && Victim && E.Victim.Get() == Victim && E.Age < 0.5f && Now - E.Since < 1.5; });
	if (!F)
	{
		if (!MakeRoom(Amount)) return;
		Floats.Add({ Loc, FString(), Color, false, 0.f });
		F = &Floats.Last();
		F->Victim = Victim;
		F->Since = Now;
	}
	F->Sum += Amount;
	F->Text = FString::FromInt(FMath::RoundToInt32(F->Sum));
	F->Color = Color;
	F->bBig = F->Sum >= 40.f;
	F->Loc = Loc;
	F->Age = 0.f;
}

void AArcHUD::Announce(const FString& Title, const FString& Sub, const FLinearColor& Color)
{
	AnnTitle = Title;
	AnnSub = Sub;
	AnnColor = Color;
	AnnAge = 0.f;
}

void AArcHUD::AddFeed(const FString& Line, const FLinearColor& Color)
{
	Feed.Insert({ Line, Color, 0.f }, 0);
	const int32 Most = NumPlayers() > 1 ? 2 : 3;
	if (Feed.Num() > Most) Feed.SetNum(Most);
}

void AArcHUD::Txt(const FString& S, float X, float Y, const FLinearColor& C, float Size, float Scale, bool bCenter)
{
	const float Px = Size * Scale;
	// écran coupé : un texte plus large que la vue déborderait chez le voisin
	float MaxW = 0.f;
	if (bSplitView) MaxW = FMath::Max(1.f, bCenter ? 2.f * FMath::Min(X, Canvas->ClipX - X) - 12.f * U : Canvas->ClipX - X - 6.f * U);
	Say(S, X, Y + Px * 0.6f, Px, C, bCenter ? 0.5f : 0.f, true, MaxW);
}

bool AArcHUD::ToView(const FVector& World, FVector& Out, float HalfWidth)
{
	Out = Project(World);
	if (Out.Z <= 0) return false;
	if (!bSplitView) return true;
	if (Out.X < 0 || Out.Y < 0 || Out.X > Canvas->ClipX || Out.Y > Canvas->ClipY) return false;
	const double Half = FMath::Min(double(HalfWidth), Canvas->ClipX * 0.5);
	Out.X = FMath::Clamp(Out.X, Half, Canvas->ClipX - Half);
	return true;
}

void AArcHUD::Bar(float X, float Y, float W, float H, float Pct, const FLinearColor& C, const FLinearColor& Back)
{
	DrawRect(Back, X - 1, Y - 1, W + 2, H + 2);
	DrawRect(C, X, Y, W * FMath::Clamp(Pct, 0.f, 1.f), H);
}

void AArcHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;
	const double Now = GetWorld()->GetTimeSeconds();
	const float Dt = LastTime > 0 ? float(Now - LastTime) : 0.f;
	LastTime = Now;
	U = Canvas->ClipY / 1080.f;
	HelpAge += Dt;

	AArcPlayerController* PC = Cast<AArcPlayerController>(PlayerOwner);
	AArcHero* Me = PC ? PC->GetHero() : nullptr;

	const UArcCouch* Couch = UArcCouch::Get(this);
	const bool bCouch = Couch && Couch->IsActive();
	const bool bShared = bCouch && !Couch->IsSplit();
	bSplitView = bCouch && !bShared;
	bNarrowView = bSplitView && Canvas->ClipX < 1100.f * U;
	const TArray<AArcPlayerController*> CouchPCs = bCouch ? Couch->Controllers() : TArray<AArcPlayerController*>();
	const bool bPrimary = !bCouch || (CouchPCs.Num() > 0 && CouchPCs[0] == PC);
	if (bShared && !bPrimary)
	{
		// une seule image : le HUD du premier joueur dessine pour tout le monde
		Floats.Reset();
		Feed.Reset();
		AnnAge = 100.f;
		FloorFade = 0.f;
		bMenuOpen = false;
		return;
	}
	ON_SCOPE_EXIT { if (bPrimary) DrawFps(); }; // par-dessus tout, menus compris
	if (bPrimary)
	{
		if (UArcMenu* Watch = UArcMenu::Get(this)) Watch->WatchDefeat();
	}
	if (UArcMenu* Menu = UArcMenu::IsOpen(this) ? UArcMenu::Get(this) : nullptr)
	{
		if (bPrimary) DrawMenu(*Menu);
		return;
	}
	if (UArcTable* Table = UArcTable::IsOpen(this) ? UArcTable::Get(this) : nullptr)
	{
		if (bPrimary) DrawTable(*Table);
		return;
	}
	if (UArcTelephone* Phone = UArcTelephone::IsOpen(this) ? UArcTelephone::Get(this) : nullptr)
	{
		if (bPrimary) DrawTelephone(*Phone);
		return;
	}
	if (Couch && Couch->IsLobbyOpen())
	{
		if (bPrimary) DrawCouchLobby(*Couch);
		return;
	}

	if (AArcIntro* Intro = AArcIntro::Get(GetWorld()))
	{
		DrawIntro(Intro);
		HelpAge = 0.f; // l'aide des commandes attend que l'on puisse jouer
		return;
	}

	if (const AArcCine* Scene = AArcCine::Get(GetWorld()))
	{
		DrawCine(*Scene);
		return;
	}
	if (const AArcEntremonde* Between = AArcEntremonde::Get(GetWorld()))
	{
		DrawEntremonde(*Between);
		HelpAge = 0.f;
		return;
	}

	if (const AArcPeintreCine* Cine = AArcPeintreCine::Get(GetWorld()))
	{
		const float Band = Canvas->ClipY * 0.11f * Cine->GetLetterbox();
		DrawRect(FLinearColor::Black, 0, 0, Canvas->ClipX, Band);
		DrawRect(FLinearColor::Black, 0, Canvas->ClipY - Band, Canvas->ClipX, Band);
		const FString Title = Cine->GetTitle();
		if (!Title.IsEmpty()) Say(Title, Canvas->ClipX * 0.5f, Canvas->ClipY - Band - 48.f * U, 30.f * U, Parchment, 0.5f, false, Canvas->ClipX - 80.f * U);
		return;
	}

	DrawWorldBars(bShared ? nullptr : Me); // image commune : le nom de chacun est affiché

	// des cartes à choisir dans cette vue : vrai dès leur première image, alors que bMenuOpen ne change qu'en les dessinant
	const auto HasCards = [](const AArcHero* H) { return H && (H->NeedsClassChoice() || H->GetOffers().Num() > 0); };
	const bool bChoosing = bMenuOpen || (bShared ? CouchPCs.ContainsByPredicate([&HasCards](const AArcPlayerController* P) { return HasCards(P->GetHero()); }) : HasCards(Me));
	if (bChoosing) LastChoosing = FPlatformTime::Seconds();

	// textes flottants (dégâts, réactions) ; pendant un choix ils attendent, sinon « Niveau 7 » reste figé sous les cartes
	// une réplique ne passe ni sur l'annonce centrale ni sur une autre réplique : elle descend juste en dessous
	TArray<FBox2D> Taken;
	const ArcAth::FPlace Ann = PlaceOf(ArcAth::Annonce);
	const auto TextBox = [](float X, float Y, int32 Len, float Px) { const float Half = Len * Px * 0.28f; return FBox2D(FVector2D(X - Half, Y), FVector2D(X + Half, Y + Px * 1.3f)); };
	if (AnnAge < 3.5f)
	{
		const float Ax = Ann.X(Canvas->ClipX * 0.5f), Ay = Canvas->ClipY * 0.15f;
		Taken.Add(TextBox(Ax, Ann.Y(Ay), AnnTitle.Len(), LargePx * 0.9f * U * Ann.S));
		Taken.Add(TextBox(Ax, Ann.Y(Ay + 44 * U), AnnSub.Len(), MediumPx * 0.85f * U * Ann.S));
	}
	// place des chiffres de dégâts à cette image : les grands mots les évitent
	TArray<FBox2D> Digits;
	if (Floats.ContainsByPredicate([](const FFloat& F) { return F.bBig && !F.Text.IsNumeric(); }))
	{
		for (const FFloat& F : Floats)
		{
			FVector S;
			if (F.Text.IsNumeric() && ToView(F.Loc + FVector(0, 0, F.Age * 120.f), S, 60.f * U)) Digits.Add(TextBox(S.X, S.Y, F.Text.Len(), (F.bBig ? MediumPx * 1.2f : SmallPx * 1.05f) * U));
		}
	}
	for (int32 i = Floats.Num() - 1; i >= 0; --i)
	{
		FFloat& F = Floats[i];
		F.Age += Dt;
		const float Life = F.bBig ? 1.4f : 0.9f;
		if (F.Age > Life) { Floats.RemoveAt(i); continue; }
		if (bChoosing) continue;
		FVector S;
		if (!ToView(F.Loc + FVector(0, 0, F.Age * 120.f), S, 60.f * U)) continue;
		FLinearColor C = F.Color;
		C.A = 1.f - FMath::Max(0.f, (F.Age - Life * 0.6f) / (Life * 0.4f));
		const float Pop = F.Age < 0.1f ? 1.f + (0.1f - F.Age) * 4.f : 1.f;
		if (F.bBig && !F.Text.IsNumeric())
		{
			const float Px = MediumPx * 1.2f * U;
			// il se range à côté de la mini-carte et du compteur d'ennemis, vers le milieu de l'image
			const FBox2D Map = BoxOf(ArcAth::Carte), Wide = TextBox(S.X, S.Y, F.Text.Len(), Px);
			if (Wide.Intersect(Map)) S.X += Map.GetCenter().X > Canvas->ClipX * 0.5 ? Map.Min.X - 16.f * U - Wide.Max.X : Map.Max.X + 16.f * U - Wide.Min.X;
			const float Free = S.Y;
			S.Y += F.Down * U;
			// chaque case occupée ne peut le repousser qu'une fois : il ne fait que descendre
			for (int32 Try = 0; Try < Taken.Num() + Digits.Num(); ++Try)
			{
				const FBox2D Mine = TextBox(S.X, S.Y, F.Text.Len(), Px);
				const auto Covers = [&Mine](const FBox2D& B) { return B.Intersect(Mine); };
				const FBox2D* Hit = Taken.FindByPredicate(Covers);
				if (!Hit) Hit = Digits.FindByPredicate(Covers);
				if (!Hit) break;
				S.Y = Hit->Max.Y + 4.f * U;
			}
			F.Down = (S.Y - Free) / U; // il garde son écart : sans cela il sauterait dès que le chiffre s'en va
			Taken.Add(TextBox(S.X, S.Y, F.Text.Len(), Px));
		}
		Txt(F.Text, S.X, S.Y, C, F.bBig ? MediumPx : SmallPx, (F.bBig ? 1.2f : 1.05f) * U * Pop, true);
	}

	// une fiche ouverte : le jeu arrêté s'assombrit derrière, l'ATH reste net
	if (AnySheetOpen()) DrawRect(FLinearColor(0.004f, 0.002f, 0.007f, 0.5f), 0, 0, Canvas->ClipX, Canvas->ClipY);

	// le titre du menu prend la place du haut, dès l'image où il s'ouvre (bMenuOpen ne change qu'à la fin de celle-ci)
	const auto MustChoose = [](const AArcHero* H) { return H && (H->NeedsClassChoice() || H->GetOffers().Num() > 0); };
	const bool bMenuNow = bShared ? CouchPCs.ContainsByPredicate([&](const AArcPlayerController* P) { return MustChoose(P->GetHero()); }) : MustChoose(Me);
	if (!bMenuOpen && !bMenuNow) DrawTop(Dt);
	DrawMap(Me);

	// à qui le tour de choisir : sur l'image commune, un joueur à la fois
	AArcHero* Chooser = Me;
	if (bShared)
	{
		for (int32 i = 0; i < CouchPCs.Num(); ++i)
		{
			AArcHero* H = CouchPCs[i]->GetHero();
			if (!H) continue;
			{
				const TGuardValue<ArcAth::FPlace> At(Shift, PlaceOf(ArcAth::Panneaux, i));
				DrawCouchPanel(H, Canvas->ClipX * (i + 0.5f) / CouchPCs.Num());
			}
			if (CouchPCs[i]->IsUsingGamepad() && !H->IsDead() && !H->IsOverboard()) DrawAim(H, H->GetPlayerColor());
		}
		AArcPlayerController* const* Next = CouchPCs.FindByPredicate([](const AArcPlayerController* P)
		{
			const AArcHero* H = P->GetHero();
			return H && (H->NeedsClassChoice() || H->GetOffers().Num() > 0);
		});
		if (Next) Chooser = (*Next)->GetHero();
	}
	else if (Me)
	{
		if (bCouch) DrawCouchPanel(Me, Canvas->ClipX * 0.5f);
		else
		{
			{
				const TGuardValue<ArcAth::FPlace> At(Shift, PlaceOf(ArcAth::Heros));
				DrawHero(Me, Dt);
			}
			const TGuardValue<ArcAth::FPlace> At(Shift, PlaceOf(ArcAth::Sorts));
			DrawSlots(Me, Dt);
		}
		const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
		if (Me->IsDead() && !(G && G->Phase == EArcPhase::Defeat))
		{
			Txt(TEXT("Tu es tombé... retour dans quelques secondes"), Canvas->ClipX * 0.5f, Canvas->ClipY * 0.42f, FLinearColor(1.f, 0.45f, 0.4f), MediumPx, 1.3f * U, true);
		}
		if (PC->IsUsingGamepad() && !Me->IsDead() && !Me->IsOverboard()) DrawAim(Me, bCouch ? Me->GetPlayerColor() : FLinearColor(1.f, 0.9f, 0.6f));
	}

	TArray<AArcHero*> Shoppers;
	if (bShared) for (const AArcPlayerController* P : CouchPCs) Shoppers.Add(P->GetHero()); // les absents gardent leur place, comme les panneaux
	else Shoppers.Add(Me);
	if (!bChoosing) DrawDynamites(Shoppers);
	if (!bChoosing) DrawBricoles(Shoppers);
	if (!bChoosing && !bCouch && !bBigMap && !AnySheetOpen())
	{
		DrawQuestGuide(Me);
		DrawTalk(Me);
		DrawBuild(Me);
		DrawClay(Me);
		DrawBench(Me);
	}
	if (!bChoosing) DrawLoot(Shoppers, bCouch);
	DrawShop(Shoppers, bCouch, bChoosing, Dt);
	DrawSheets(Shoppers, bCouch, bChoosing);

	// fil d'événements, sous la barre d'expérience et les effets
	for (int32 i = Feed.Num() - 1; i >= 0; --i)
	{
		Feed[i].Age += Dt;
		if (Feed[i].Age > 5.f) { Feed.RemoveAt(i); continue; }
	}
	for (int32 i = 0; i < Feed.Num() && !bChoosing && bPrimary; ++i) // écran coupé : une seule fois, pas dans chaque vue
	{
		const TGuardValue<ArcAth::FPlace> At(Shift, PlaceOf(ArcAth::Journal));
		FLinearColor C = Feed[i].Color;
		C.A = FMath::Clamp(5.f - Feed[i].Age, 0.f, 1.f);
		Txt(Feed[i].Text, 38 * U, FeedTop(bCouch) + i * 24 * U, C, SmallPx, 1.05f * U);
	}

	// annonce centrale
	AnnAge += Dt;
	if (AnnAge < 3.5f && !bChoosing)
	{
		const float A = FMath::Clamp(FMath::Min(AnnAge * 4.f, (3.5f - AnnAge) * 1.5f), 0.f, 1.f);
		FLinearColor C = AnnColor; C.A = A;
		FLinearColor S = Parchment; S.A = A * 0.9f;
		// en haut : le milieu de l'image reste au combat
		const TGuardValue<ArcAth::FPlace> At(Shift, Ann);
		const auto Mid = [this](const FString& T, float Px) { return KeepInside(Canvas->ClipX * 0.5f, T.Len() * Px * 0.28f * U); }; // déplacée vers un bord : une longue phrase reste entière
		Txt(AnnTitle, Mid(AnnTitle, LargePx * 0.9f), Canvas->ClipY * 0.15f, C, LargePx, 0.9f * U, true);
		Txt(AnnSub, Mid(AnnSub, MediumPx * 0.85f), Canvas->ClipY * 0.15f + 44 * U, S, MediumPx, 0.85f * U, true);
	}

	// le classement attend la fin des choix, sans clignoter entre deux niveaux gagnés d'un coup ; sa durée ne passe pas pendant la pause
	const bool bChoiceOver = FPlatformTime::Seconds() - LastChoosing > 0.4 && !GetWorld()->IsPaused();
	if (bChoiceOver && ShouldShowScores()) DrawScores(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.32f, Canvas->ClipX - 40.f * U);

	const bool bPadHelp = PC && (bCouch ? CouchPCs.ContainsByPredicate([](const AArcPlayerController* P) { return P->IsUsingGamepad(); }) : PC->IsUsingGamepad());
	const bool bReading = Shoppers.ContainsByPredicate([this](const AArcHero* H) { return IsSheetOpen(H); });
	if (HelpAge < 14.f && Me && !bReading && !bMenuOpen && !bNarrowView && (!bCouch || bPadHelp))
	{
		FLinearColor C = Dim; C.A = FMath::Clamp(14.f - HelpAge, 0.f, 1.f);
		// au-dessus de ce qui occupe le bas de l'écran, là où le joueur l'a mis
		float HelpY = Canvas->ClipY - 60.f * U;
		for (const ArcAth::EPiece Below : { ArcAth::Sorts, ArcAth::Panneaux, ArcAth::Boss })
		{
			if (Below == ArcAth::Boss ? !BossBar.IsVisible() : !ArcAth::IsUsed(Below, bCouch)) continue;
			const FBox2D B = BoxOf(Below);
			if (B.Min.Y > Canvas->ClipY * 0.5) HelpY = FMath::Min(HelpY, float(B.Min.Y) - 56.f * U);
		}
		FString PadHelp;
		if (bPadHelp)
		{
			int32 Pads = 0, Sony = 0;
			for (const AArcPlayerController* P : CouchPCs)
			{
				if (!P->IsUsingGamepad()) continue;
				++Pads;
				if (ArcPad::IsPlayStation(P)) ++Sony;
			}
			const bool bPs = bCouch ? Sony > 0 : ArcPad::IsPlayStation(PC);
			const auto W = [bPs](const TCHAR* Xbox) { return ArcPad::Word(bPs, Xbox); };
			// des manettes différentes : chacun lit ses boutons dans son panneau
			if (bCouch && Sony > 0 && Sony < Pads) PadHelp = TEXT("Stick gauche : bouger · Stick droit : viser · Flèche droite : ta fiche");
			else PadHelp = TEXT("Stick gauche : bouger · ") + W(TEXT("RT")) + TEXT(" : attaque · ") + W(TEXT("X")) + TEXT(" ") + W(TEXT("Y")) + TEXT(" ") + W(TEXT("B"))
				+ TEXT(" : sorts · ") + W(TEXT("A")) + TEXT(" : roulade · Flèche droite : ta fiche · ") + (bCouch ? FString() : W(TEXT("Vue")) + TEXT(" : ton sac · ")) + W(TEXT("Start")) + TEXT(" : pause");
		}
		Txt(bPadHelp ? PadHelp
			: FString(TEXT("Clic droit : bouger · Clic gauche : attaque · Q W E : sorts · Espace : roulade · C : ta fiche · I : ton sac · Échap : pause")),
			Canvas->ClipX * 0.5f, HelpY, C, SmallPx, 1.f * U, true);
	}

	// on passe une porte : le noir se fait, les cartes viennent par-dessus, puis la salle suivante apparaît
	const AArcGameState* GState = GetWorld()->GetGameState<AArcGameState>();
	const float RealDt = GetWorld()->DeltaRealTimeSeconds; // le temps du jeu s'arrête pendant les choix
	PassageFade = FMath::Clamp(PassageFade + (GState && GState->bPassage ? RealDt / 0.4f : -RealDt / 0.5f), 0.f, 1.f);
	if (PassageFade > 0.f) DrawRect(FLinearColor(0.006f, 0.004f, 0.01f, PassageFade), 0, 0, Canvas->ClipX, Canvas->ClipY);

	if (Chooser) DrawMenus(Chooser); // par-dessus tout le reste

	// fondu au noir après la descente d'un escalier
	if (FloorFade > 0.f)
	{
		FloorFade -= Dt * 0.7f;
		DrawRect(FLinearColor(0, 0, 0, FMath::Clamp(FloorFade, 0.f, 1.f)), 0, 0, Canvas->ClipX, Canvas->ClipY);
	}
}

float AArcHUD::FeedTop(bool bCouch) const
{
	if (bCouch) return 60.f * U;
	const float Usual = 330.f * U;
	if (!ArcAth::Layout().Of[ArcAth::Journal].IsDefault()) return Usual; // le joueur a choisi sa place
	// sinon, sous le héros et ses effets s'ils sont au-dessus de lui
	const ArcAth::FPlace Hero = PlaceOf(ArcAth::Heros);
	const FBox2D B = BoxOf(ArcAth::Heros);
	const float End = Hero.Y(FeedY);
	return B.Min.X < 34.f * U + ArcAth::FeedW * U && B.Min.Y < Usual + 84.f * U && End < Canvas->ClipY - 100.f * U ? FMath::Max(Usual, End) : Usual;
}

void AArcHUD::DrawAim(AArcHero* H, const FLinearColor& C)
{
	FVector S;
	if (!H->IsAutoAiming())
	{
		if (ToView(H->GetAimPoint(), S, 4.f * U)) DrawRect(C, S.X - 4 * U, S.Y - 4 * U, 8 * U, 8 * U);
		return;
	}
	const AArcCharacterBase* T = H->GetAutoTarget();
	if (!T || T->IsDead()) return;
	// un cercle par joueur : deux héros sur le même ennemi restent lisibles
	const int32 Dots = NumPlayers() > 1 ? 8 : 16;
	const float R = T->GetSimpleCollisionRadius() + 28.f + 16.f * (H->PlayerSlot % 4);
	const FVector Feet(T->GetActorLocation().X, T->GetActorLocation().Y, T->GetFeetZ() + 6.f);
	const float Turn = 1.2f * GetWorld()->GetTimeSeconds();
	const float D = 6.f * U;
	for (int32 i = 0; i < Dots; ++i)
	{
		const float A = Turn + 2.f * PI * i / Dots;
		if (ToView(Feet + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * R, S)) DrawRect(C, S.X - D * 0.5f, S.Y - D * 0.5f, D, D);
	}
}

void AArcHUD::DrawWorldBars(AArcHero* Me)
{
	const FVector ScreenUp = PlayerOwner && PlayerOwner->PlayerCameraManager ? FRotationMatrix(PlayerOwner->PlayerCameraManager->GetCameraRotation()).GetUnitAxis(EAxis::Z) : FVector::UpVector;
	// barres de vie au-dessus des têtes : héros toujours, monstres seulement une fois blessés
	for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
	{
		AArcCharacterBase* C = *It;
		if (C->IsDead() || C->IsOverboard() || C->bBoss) continue;
		const bool bServant = C->IsServant();
		const bool bHero = C->GetTeam() == EArcTeam::Heroes && !bServant;
		const bool bFullLife = C->GetHealthPct() >= 0.999f;
		if (!bHero && bFullLife) continue;
		if (bServant && NumPlayers() > 1 && C->GetHealthPct() > 0.5f) continue; // à plusieurs, seuls les serviteurs mal en point ont une barre
		FVector S;
		if (!ToView(C->GetBarPoint(ScreenUp), S, (bHero && C != Me ? 60.f : 36.f) * U)) continue;
		const float W = (bHero ? 70.f : 46.f) * U;
		const float H = (bHero ? 6.f : 4.f) * U;
		FLinearColor Col = bHero || bServant ? FLinearColor(0.35f, 0.9f, 0.4f) : FLinearColor(0.85f, 0.2f, 0.15f);
		if (!bFullLife) Bar(S.X - W * 0.5f, S.Y, W, H, C->GetHealthPct(), Col); // la vie pleine se lit déjà en bas
		if (bHero && !C->IsLocallyControlled()) // sur le canapé, l'anneau et le portrait de sa couleur suffisent
		{
			AArcHero* Hh = Cast<AArcHero>(C);
			if (Hh && Hh != Me)
			{
				Txt(Hh->GetDisplayName(), S.X, S.Y - (Hh->GetStatus() && Hh->GetStatus()->GetAll().ContainsByPredicate([](const FArcStatusEntry& E) { return Arc::HasIcon(E.Type); }) ? 46 : 22) * U, Hh->GetPlayerColor(), SmallPx, 0.9f * U, true);
			}
		}
		// pastilles de statut au-dessus
		if (UArcStatusComponent* St = C->GetStatus())
		{
			// toutes les pastilles sur soi, deux sur les autres héros, une seule sur un monstre
			int32 Pills = C == Me ? 8 : bHero ? 2 : 1;
			float X = S.X - W * 0.5f;
			for (const FArcStatusEntry& E : St->GetAll())
			{
				if (!Arc::HasIcon(E.Type) || (E.Type == EArcStatus::Wet && C->IsInWater())) continue;
				if (Pills-- <= 0) break;
				Icon(FName(*Arc::StatusIcon(E.Type)), X + 11 * U, S.Y - 14 * U, 24.f * U, Arc::StatusUiColor(E.Type));
				X += 25 * U;
			}
		}
	}

	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It) DrawHiddenHero(*It);
}

FString AArcHUD::BossStateLine(const AArcCharacterBase& Boss)
{
	if (Boss.HasStatus(EArcStatus::Staggered)) return TEXT("Déséquilibré : frappez !");
	if (const AArcBossOctopus* O = Cast<AArcBossOctopus>(&Boss)) return O->IsSurfaced() ? TEXT("À découvert") : TEXT("Immergée : presque invulnérable");
	if (const AArcBossDragon* D = Cast<AArcBossDragon>(&Boss)) return D->GetDragonState() == EArcDragonState::Ground ? TEXT("Au sol : vulnérable !") : TEXT("En vol");
	if (const AArcBossMicacael* Mi = Cast<AArcBossMicacael>(&Boss)) return Mi->GetStateLine();
	if (const AArcPeinture* Pt = Cast<AArcPeinture>(&Boss)) return Pt->GetStateLine();
	if (const AArcBossForgeron* Fo = Cast<AArcBossForgeron>(&Boss)) return Fo->GetStateLine();
	return FString();
}

void AArcHUD::DrawTop(float Dt)
{
	AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (!G) return;
	// vue étroite : on centre dans la place qui reste à gauche de la mini-carte
	const float Room = Canvas->ClipX - 190.f * U;
	const float Cx = (bNarrowView ? Room : Canvas->ClipX) * 0.5f;
	FString Line;
	switch (G->Phase)
	{
	case EArcPhase::Intermission:
	{
		const int32 Left = FMath::Max(0, FMath::CeilToInt(float(G->PhaseEnd - Arc::Now(this))));
		const int32 Next = AArcArena::RoomOf(G->Round + 1) + 1;
		if (G->OpenGate >= 0 && G->PhaseEnd <= 0.0) Line = TEXT("La porte est ouverte");
		else if (G->OpenGate >= 0) Line = FString::Printf(TEXT("%d / %d à la porte  ·  %d s"), G->OnStairs, G->NeededOnStairs, Left);
		else if (AArcArena::IsTrain() && UArcTrain::InStation(this)) Line = G->bTreasureFound ? FString::Printf(TEXT("Terminus  ·  fin du voyage dans %d s"), Left) : FString::Printf(TEXT("En gare  ·  le train repart dans %d s"), Left);
		else if (AArcArena::IsTrain() && G->PhaseEnd <= 0.0 && G->TrainOrder.bStation) Line = TEXT("La gare approche");
		else if (AArcArena::IsTrain() && G->PhaseEnd <= 0.0) Line = TEXT("Prochain arrêt : la gare");
		else if (AArcArena::IsTrain()) Line = FString::Printf(TEXT("Les bandits attaquent dans %d s"), Left);
		else Line = FString::Printf(TEXT("Salle %d dans %d s"), Next, Left);
		// loin du tapis, de quel côté aller ?
		if (const APawn* P = AArcArena::IsTrain() && UArcTrain::InStation(this) ? GetOwningPawn() : nullptr)
		{
			const double Way = G->TrainOrder.QuayY - P->GetActorLocation().Y;
			if (FMath::Abs(Way) > 700.0) Line += Way > 0.0 ? TEXT("  ·  marchand à droite") : TEXT("  ·  marchand à gauche");
		}
		break;
	}
	case EArcPhase::Fight:
		Line = AArcArena::IsTrain() ? FString(G->bTreasureFound ? TEXT("Repoussez les bandits") : TEXT("Bandits à bord  ·  leur dynamite ouvre le coffre")) : FString::Printf(TEXT("Salle %d"), G->Room + 1);
		break;
	case EArcPhase::Boss:
		Line = TEXT("Salle du boss");
		break;
	case EArcPhase::Defeat:
		Line = TEXT("Défaite");
		break;
	case EArcPhase::Descent:
		Line = FString::Printf(TEXT("Montez à la porte  ·  %d / %d héros en haut"), G->OnStairs, G->NeededOnStairs);
		break;
	}
	const bool bVillage = AArcArena::IsVillage();
	if (bVillage && G->Phase != EArcPhase::Defeat) Line = UArcVillage::Status(*G, G->PhaseEnd > 0.0 && G->VillageStep > 0 ? FMath::Max(0, FMath::CeilToInt(float(G->PhaseEnd - Arc::Now(this)))) : 0);
	const bool bOuest = AArcArena::IsOuest();
	if (bOuest && G->Phase != EArcPhase::Defeat && GetOwningPawn()) Line = UArcOuest::Status(*G, GetOwningPawn()->GetActorLocation());
	Line = (bOuest ? FString(TEXT("L'Ouest  ·  ")) : bVillage ? FString(TEXT("Le village  ·  ")) : AArcArena::IsTrain() ? FString(TEXT("Le train  ·  ")) : FString::Printf(TEXT("Étage %d  ·  "), G->Floor)) + Line;
	const float PlaqueW = FMath::Min(Room - 16 * U, (60.f + Line.Len() * 11.f) * U);
	{
		const TGuardValue<ArcAth::FPlace> At(Shift, PlaceOf(ArcAth::Etage));
		const float Px = KeepInside(Cx, PlaqueW * 0.5f + 4.f * U);
		Piece(TEXT("plaque"), Px - PlaqueW * 0.5f, 6 * U, PlaqueW, 38 * U);
		Say(Line, Px, 25 * U, 21.f * U, Parchment, 0.5f, false, PlaqueW - 24 * U);
	}

	const TGuardValue<ArcAth::FPlace> At(Shift, PlaceOf(ArcAth::Boss));
	// juste au-dessus des sorts ; les panneaux et les menus, dessinés après, passent devant
	if (DrawBossBar(*G, Dt)) return;
	if (G->Boss && !G->Boss->IsDead())
	{
		const float W = FMath::Min(460.f * U, Canvas->ClipX - 24.f * U), X = (Canvas->ClipX - W) * 0.5f, Y = Canvas->ClipY - 260.f * U;
		Piece(TEXT("barre_boss"), X, Y, W, 30 * U);
		Fill(X + 6 * U, Y + 5 * U, W - 12 * U, 20 * U, G->Boss->GetHealthPct(), FLinearColor(0.75f, 0.04f, 0.03f));
		DrawBossName(G->BossName, G->Boss, 1.f);
	}
}

// ------------------------------------------------------------------------------------------------
// Cinématique d'ouverture
// ------------------------------------------------------------------------------------------------

void AArcHUD::DrawIntro(AArcIntro* Intro)
{
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	DrawRect(FLinearColor(0, 0, 0, FMath::Clamp(Intro->GetFade(), 0.f, 1.f)), 0, 0, W, H);

	const float Band = H * 0.11f * Intro->GetLetterbox();
	DrawRect(FLinearColor::Black, 0, 0, W, Band);
	DrawRect(FLinearColor::Black, 0, H - Band, W, Band);

	FString Cap;
	float CapA = 0.f;
	if (Intro->GetCaption(Cap, CapA))
	{
		FLinearColor C = Parchment; C.A = CapA;
		Txt(Cap, W * 0.5f, H - Band - 70 * U, C, MediumPx, 1.f * U, true);
	}

	const float TA = Intro->GetTitleAlpha();
	if (TA > 0.f)
	{
		FLinearColor C(0.95f, 0.9f, 0.8f, TA);
		FLinearColor S = Dim; S.A = TA;
		Txt(TEXT("WHY AM I HERE"), W * 0.5f, H * 0.36f, C, LargePx, 2.4f * U, true);
		Txt(TEXT("Aucun souvenir d'être arrivé ici."), W * 0.5f, H * 0.36f + 110 * U, S, MediumPx, 1.f * U, true);
	}

	if (Intro->GetTime() > 1.5f)
	{
		FLinearColor C = Dim; C.A = 0.7f;
		Txt(TEXT("Espace / Échap / ") + ArcPad::Word(ArcPad::IsLastPlayStation(), TEXT("A")) + TEXT(" : passer"), W - 160 * U, H - 40 * U, C, SmallPx, 0.9f * U, true);
	}
}

void AArcHUD::DrawEntremonde(const AArcEntremonde& E)
{
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	FloorFade = 0.f; // les voiles et les paupières font déjà le passage : pas de noir en plus quand il arrive au désert
	if (const ArcEntremonde::FVeil V = E.GetVeil(); V.A > 0.f)
	{
		FLinearColor C(FColor(V.C.R, V.C.G, V.C.B)); C.A = V.A;
		DrawRect(C, 0, 0, W, H);
	}
	const bool bPage = ArcEntremonde::World(E.GetStep()) == ArcEntremonde::EWorld::Page; // sur le blanc, de l'encre
	const FLinearColor Ink = bPage ? FLinearColor(0.03f, 0.02f, 0.05f) : Parchment;

	// les paupières : deux bords arrondis qui se rejoignent ; plein jusqu'au bord, puis un fondu étroit
	if (const float Open = E.GetEyes(); Open < 0.995f)
	{
		constexpr int32 Strips = 64;
		const FLinearColor Lid(0.02f, 0.008f, 0.016f, 1.f), Gone(0.02f, 0.008f, 0.016f, 0.f);
		const float Soft = 56.f * U * FMath::Min(1.f, Open * 6.f); // fermées, plus aucun jour entre les deux
		const float Wide = 1.5f + FMath::Square(FMath::Square(Open)); // grandes ouvertes, même les coins sont dégagés : rien ne saute à la fin
		const auto Half = [&](int32 I) { const float X = 2.f * I / Strips - 1.f; return Open * Wide * FMath::Sqrt(1.25f - X * X) * H * 0.5f; };
		TArray<FCanvasUVTri> Tris;
		Tris.Reserve(Strips * 8);
		const auto Tri = [&Tris](const FVector2D& A, const FLinearColor& Ca, const FVector2D& B, const FLinearColor& Cb, const FVector2D& C, const FLinearColor& Cc)
		{
			FCanvasUVTri& T = Tris.AddDefaulted_GetRef();
			T.V0_Pos = A; T.V1_Pos = B; T.V2_Pos = C;
			T.V0_Color = Ca; T.V1_Color = Cb; T.V2_Color = Cc;
		};
		for (int32 i = 0; i < Strips; ++i) for (const float Side : { -1.f, 1.f })
		{
			const float X0 = W * i / Strips, X1 = W * (i + 1) / Strips, H0 = Half(i), H1 = Half(i + 1), Mid = H * 0.5f, Out = Mid + Side * H;
			const auto At = [&](float X, float D) { return FVector2D(X, Mid + Side * D); };
			Tri(FVector2D(X0, Out), Lid, FVector2D(X1, Out), Lid, At(X0, H0), Lid);
			Tri(FVector2D(X1, Out), Lid, At(X1, H1), Lid, At(X0, H0), Lid);
			const float In0 = FMath::Max(0.f, H0 - Soft), In1 = FMath::Max(0.f, H1 - Soft);
			Tri(At(X0, H0), Lid, At(X1, H1), Lid, At(X0, In0), Gone);
			Tri(At(X1, H1), Lid, At(X1, In1), Gone, At(X0, In0), Gone);
		}
		FCanvasTriangleItem Item(Tris, GWhiteTexture);
		Item.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Item);
	}

	const FString Line = E.GetLine();
	if (!Line.IsEmpty()) Say(Line, W * 0.5f, H - 120.f * U, 40.f * U, Ink, 0.5f, !bPage, W - 80.f * U);
	if (AArcEntremonde::IsWatching(GetWorld()) && E.GetTime() > 1.f)
	{
		FLinearColor C = Ink; C.A = 0.6f;
		Txt(TEXT("Espace / Échap / ") + ArcPad::Word(ArcPad::IsLastPlayStation(), TEXT("A")) + TEXT(" : passer"), W - 160 * U, H - 40 * U, C, SmallPx, 0.9f * U, true);
	}
}

// ------------------------------------------------------------------------------------------------
// Mini-carte façon carte au trésor
// ------------------------------------------------------------------------------------------------

void AArcHUD::DashedLine(const FVector2D& A, const FVector2D& B, const FLinearColor& C, float Thick, float Dash, float Gap)
{
	const FVector2D D = B - A;
	const float Len = D.Size();
	if (Len < 1.f) return;
	const FVector2D Dir = D / Len;
	for (float T = 0.f; T < Len; T += Dash + Gap)
	{
		const FVector2D P0 = A + Dir * T;
		const FVector2D P1 = A + Dir * FMath::Min(Len, T + Dash);
		DrawLine(P0.X, P0.Y, P1.X, P1.Y, C, Thick);
	}
}

void AArcHUD::DrawMap(AArcHero* Me)
{
	AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (!G) return;

	// cases explorées (par tout le groupe)
	if (RevealedFloor != G->Floor)
	{
		Revealed.Init(0, HudMapCells * HudMapCells);
		RevealedFloor = G->Floor;
	}
	const float HudMapExt = AArcArena::MapExtent();
	const float Cell = 2.f * HudMapExt / HudMapCells;
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It)
	{
		if (It->IsDead()) continue;
		const FVector L = It->GetActorLocation();
		for (int32 cx = 0; cx < HudMapCells; ++cx)
		{
			for (int32 cy = 0; cy < HudMapCells; ++cy)
			{
				const FVector C(-HudMapExt + (cx + 0.5f) * Cell, -HudMapExt + (cy + 0.5f) * Cell, L.Z);
				if (FVector::Dist2D(C, L) < 1100.f) Revealed[cx * HudMapCells + cy] = 1;
			}
		}
	}

	const UArcCouch* Couch = UArcCouch::Get(this);
	if (!bBigMap && IsSheetOpen(Me) && !(Couch && Couch->IsActive())) return; // la grande fiche prend sa place
	const TGuardValue<ArcAth::FPlace> At(Shift, bBigMap ? ArcAth::FPlace() : PlaceOf(ArcAth::Carte));
	const float Size = bBigMap ? FMath::Min(Canvas->ClipY * 0.8f, 860.f * U) : 150.f * U;
	const float X0 = bBigMap ? (Canvas->ClipX - Size) * 0.5f : Canvas->ClipX - Size - 22.f * U;
	const float Y0 = bBigMap ? (Canvas->ClipY - Size) * 0.5f : 22.f * U;
	// écran : droite = +Y du monde, haut = +X (la caméra regarde vers +X)
	auto ToMap = [&](const FVector& P)
	{
		return FVector2D(X0 + (P.Y + HudMapExt) / (2.f * HudMapExt) * Size, Y0 + (HudMapExt - P.X) / (2.f * HudMapExt) * Size);
	};
	const float K = Size / 250.f; // échelle des traits
	const float Km = FMath::Max(K, 0.95f * U); // repères : lisibles même sur la petite carte

	// parchemin, taches et bords brûlés
	FRandomStream R(1000 + G->Floor);
	DrawRect(FLinearColor(0.1f, 0.06f, 0.03f, 0.9f), X0 - 5 * K, Y0 - 5 * K, Size + 10 * K, Size + 10 * K);
	FLinearColor Paper = MapPaper; Paper.A = 0.95f;
	DrawRect(Paper, X0, Y0, Size, Size);
	for (int32 i = 0; i < 9; ++i)
	{
		const float S = R.FRandRange(18.f, 45.f) * K;
		DrawRect(FLinearColor(0.6f, 0.45f, 0.25f, 0.18f), X0 + R.FRand() * (Size - S), Y0 + R.FRand() * (Size - S), S, S * R.FRandRange(0.6f, 1.2f));
	}

	// lieux
	for (const FArcMapRect& Rc : AArcArena::MapRects())
	{
		const FVector2D A = ToMap(FVector(Rc.X1, Rc.Y0, 0));
		const FVector2D B = ToMap(FVector(Rc.X0, Rc.Y1, 0));
		const float W = B.X - A.X, H = B.Y - A.Y;
		FLinearColor Fill;
		switch (Rc.Kind)
		{
		case 0: Fill = FLinearColor(0.7f, 0.56f, 0.36f, 0.55f); break;
		case 1: Fill = FLinearColor(0.33f, 0.45f, 0.5f, 0.6f); break;
		case 2: Fill = FLinearColor(0.55f, 0.42f, 0.26f, 0.85f); break;
		case 3: Fill = FLinearColor(0.38f, 0.43f, 0.28f, 0.65f); break;
		case 4: Fill = FLinearColor(0.5f, 0.33f, 0.17f, 0.95f); break;
		default: Fill = MapInk; break;
		}
		DrawRect(Fill, A.X, A.Y, W, H);
		if (Rc.Kind == 1 || Rc.Kind == 3)
		{
			// vaguelettes à l'encre
			const FLinearColor Wave(0.15f, 0.25f, 0.3f, 0.6f);
			for (float Y = A.Y + 6 * K; Y < B.Y - 3 * K; Y += 9 * K)
			{
				for (float X = A.X + 4 * K + FMath::Fmod(Y, 7.f); X < B.X - 8 * K; X += 16 * K)
				{
					DrawLine(X, Y, X + 4 * K, Y - 2 * K, Wave, 1.f);
					DrawLine(X + 4 * K, Y - 2 * K, X + 8 * K, Y, Wave, 1.f);
				}
			}
		}
		if (Rc.Kind == 2 || Rc.Kind == 1)
		{
			FLinearColor E = MapInk; E.A = 0.8f;
			DrawLine(A.X, A.Y, B.X, A.Y, E, 1.2f); DrawLine(B.X, A.Y, B.X, B.Y, E, 1.2f);
			DrawLine(B.X, B.Y, A.X, B.Y, E, 1.2f); DrawLine(A.X, B.Y, A.X, A.Y, E, 1.2f);
		}
	}

	// brouillard : ce que le groupe n'a pas encore vu reste du parchemin vierge
	const float CellPx = Size / HudMapCells;
	for (int32 cx = 0; cx < HudMapCells; ++cx)
	{
		for (int32 cy = 0; cy < HudMapCells; ++cy)
		{
			if (Revealed[cx * HudMapCells + cy]) continue;
			const FVector2D P = ToMap(FVector(-HudMapExt + (cx + 1) * Cell, -HudMapExt + cy * Cell, 0));
			FLinearColor F = MapPaper * (0.97f + 0.03f * ((cx * 7 + cy * 3) % 3)); F.A = 1.f;
			DrawRect(F, P.X - 0.5f, P.Y - 0.5f, CellPx + 1.f, CellPx + 1.f);
		}
	}

	// bords brûlés
	for (int32 i = 0; i < 18; ++i)
	{
		const float T = R.FRand() * Size;
		const float D = R.FRandRange(3.f, 9.f) * K;
		const float L = R.FRandRange(10.f, 30.f) * K;
		const FLinearColor Burn(0.22f, 0.12f, 0.05f, 0.85f);
		switch (i % 4)
		{
		case 0: DrawRect(Burn, X0 + T, Y0, L, D); break;
		case 1: DrawRect(Burn, X0 + T, Y0 + Size - D, L, D); break;
		case 2: DrawRect(Burn, X0, Y0 + T, D, L); break;
		default: DrawRect(Burn, X0 + Size - D, Y0 + T, D, L); break;
		}
	}

	const FVector2D MeP = Me ? ToMap(Me->GetActorLocation()) : FVector2D(X0 + Size * 0.5f, Y0 + Size * 0.5f);

	// le X du trésor et le chemin en pointillés
	if (!G->bTreasureFound && !AArcArena::IsVillage() && !AArcArena::IsOuest() && AArcArena::RoomAt(AArcArena::TreasureSpot(G->Floor)) >= G->Room) // une salle quittée ne se rouvre pas
	{
		const FVector2D XP = ToMap(AArcArena::TreasureSpot(G->Floor));
		// le chemin seulement quand on peut y aller : les autres salles sont derrière leurs portes
		if (Me && AArcArena::RoomAt(Me->GetActorLocation()) == AArcArena::RoomAt(AArcArena::TreasureSpot(G->Floor))) DashedLine(MeP, XP, FLinearColor(0.45f, 0.1f, 0.05f, 0.75f), 1.6f * K, 5.f * K, 4.f * K);
		const float S = 7.f * Km;
		const FLinearColor Red(0.7f, 0.08f, 0.04f);
		DrawLine(XP.X - S, XP.Y - S, XP.X + S, XP.Y + S, Red, 3.f * K);
		DrawLine(XP.X - S, XP.Y + S, XP.X + S, XP.Y - S, Red, 3.f * K);
	}

	// la porte ouverte vers la salle suivante
	if (Me && G->OpenGate >= 0 && !G->bStairsOpen)
	{
		const FVector2D GP = ToMap(AArcArena::GateSpot(G->OpenGate));
		DashedLine(MeP, GP, FLinearColor(0.1f, 0.2f, 0.35f, 0.85f), 1.8f * K, 6.f * K, 4.f * K);
		DrawRect(FLinearColor(1.f, 0.75f, 0.2f), GP.X - 4.f * Km, GP.Y - 4.f * Km, 8.f * Km, 8.f * Km);
	}

	// l'escalier vers l'étage suivant
	if (G->bStairsOpen)
	{
		const FVector2D SP = ToMap(AArcArena::StairsSpot(G->Floor));
		if (Me) DashedLine(MeP, SP, FLinearColor(0.1f, 0.2f, 0.35f, 0.85f), 1.8f * K, 6.f * K, 4.f * K);
		const FLinearColor Blue(0.1f, 0.3f, 0.55f);
		for (int32 i = 0; i < 4; ++i)
		{
			const float Wd = (12.f - i * 2.5f) * K;
			DrawRect(Blue, SP.X - Wd * 0.5f, SP.Y - 8 * K + i * 4.f * K, Wd, 2.5f * K);
		}
	}

	// le magasin
	if (const AArcShop* Shop = AArcShop::Find(GetWorld()))
	{
		const FVector2D P = ToMap(Shop->GetActorLocation());
		Icon(TEXT("T_Piece"), P.X, P.Y, 19.f * Km, FLinearColor(1.f, 0.75f, 0.2f));
	}

	// la zone où mène la quête suivie
	FVector QuestAt;
	if (const UArcQuetes* Quests = UArcQuetes::Get(this); Me && Quests && Quests->GetAim(QuestAt))
	{
		const FVector2D P = ToMap(QuestAt);
		DashedLine(MeP, P, FLinearColor(0.45f, 0.25f, 0.02f, 0.8f), 1.6f * K, 5.f * K, 4.f * K);
		const float S = 8.f * Km;
		DrawRect(MapInk, P.X - S * 0.5f - 1.5f * Km, P.Y - S * 0.5f - 1.5f * Km, S + 3.f * Km, S + 3.f * Km);
		DrawRect(FLinearColor(1.f, 0.72f, 0.12f), P.X - S * 0.5f, P.Y - S * 0.5f, S, S);
	}

	// monstres proches, boss
	if (Me)
	{
		for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It)
		{
			if (It->IsDead() || It->bLurking || It->IsServant()) continue;
			const FVector L = It->GetActorLocation();
			if (!It->bBoss && FVector::Dist2D(L, Me->GetActorLocation()) > 1800.f) continue;
			const FVector2D P = ToMap(L);
			const float S = (It->bBoss ? 9.f : 4.5f) * Km;
			DrawRect(FLinearColor(0.5f, 0.05f, 0.03f, 0.9f), P.X - S * 0.5f, P.Y - S * 0.5f, S, S);
		}
	}

	// héros : pastilles de couleur cerclées d'encre
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It)
	{
		const FVector2D P = ToMap(It->GetActorLocation());
		const bool bMe = *It == Me;
		const float S = (bMe ? 9.f : 7.f) * Km;
		DrawRect(MapInk, P.X - S * 0.5f - 1.5f, P.Y - S * 0.5f - 1.5f, S + 3.f, S + 3.f);
		FLinearColor C = It->GetPlayerColor();
		if (It->IsDead()) C *= 0.4f;
		C.A = 1.f;
		DrawRect(C, P.X - S * 0.5f, P.Y - S * 0.5f, S, S);
		if (bMe)
		{
			const FVector F = It->GetActorForwardVector();
			DrawLine(P.X, P.Y, P.X + F.Y * 12.f * Km, P.Y - F.X * 12.f * Km, MapInk, 2.f);
		}
	}

	if (!bBigMap)
	{
		// cadre en pâte, et ce qu'il reste à battre juste en dessous
		Piece(TEXT("cadre_carte"), X0 - 12 * U, Y0 - 12 * U, Size + 24 * U, Size + 24 * U);
		if (G->Phase == EArcPhase::Fight || G->Phase == EArcPhase::Boss)
		{
			DrawEnemyCount(*G, Canvas->ClipX - 10 * U, Y0 + Size + 22 * U);
		}
		return;
	}
	Piece(TEXT("cadre_grand"), X0 - 20 * Size / 860.f, Y0 - 20 * Size / 860.f, Size * 900.f / 860.f, Size * 900.f / 860.f);

	// rose des vents et légende
	const FVector2D N(X0 + 16 * K, Y0 + 30 * K);
	DrawLine(N.X, N.Y, N.X, N.Y - 16 * K, MapInk, 2.f);
	DrawLine(N.X - 4 * K, N.Y - 11 * K, N.X, N.Y - 16 * K, MapInk, 2.f);
	DrawLine(N.X + 4 * K, N.Y - 11 * K, N.X, N.Y - 16 * K, MapInk, 2.f);
	DrawText(TEXT("N"), MapInk, N.X - 4 * K, N.Y + 1 * K, GEngine->GetSmallFont(), 0.8f * K);

	const FString Title = AArcArena::IsTrain() || AArcArena::IsVillage() || AArcArena::IsOuest() ? AArcArena::FloorName(G->Floor) : FString::Printf(TEXT("Étage %d  ·  %s"), G->Floor, *AArcArena::FloorName(G->Floor));
	Txt(Title, X0 + Size * 0.5f, Y0 + Size + 22 * U, Parchment, SmallPx, 1.2f * U, true);
	{
		Txt(TEXT("X : trésor caché  ·  marches bleues : escalier  ·  pièce : magasin  ·  M ou Tab : fermer"), X0 + Size * 0.5f, Y0 + Size + 48 * U, Dim, SmallPx, 0.95f * U, true);
	}
}
