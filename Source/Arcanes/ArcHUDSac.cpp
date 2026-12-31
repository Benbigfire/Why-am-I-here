// Le carnet, ouvert par-dessus le tapis (ArcTable.h) : le journal des quêtes, ce que les gens ont dit, et la carte (ArcHUDCarte.cpp). Share à la manette (le petit bouton à gauche)
// ou I au clavier ouvrent le tapis. Et, pendant le jeu, ce qui guide : le signe au-dessus de ceux qui ont une quête, la flèche aux pieds du héros et la
// ligne en haut à droite. La flèche mène à la zone, puis s'efface.
// Les quêtes sont dans ArcQuetes.h. Positions pour un écran de 1080 de haut.
#include "ArcHUD.h"
#include "ArcArena.h"
#include "ArcCouch.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcPad.h"
#include "ArcParole.h"
#include "ArcPlayerController.h"
#include "ArcQuetes.h"
#include "ArcTable.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/App.h"

namespace
{
	const FLinearColor SacBone = FLinearColor::FromSRGBColor(FColor(0xF3, 0xE8, 0xCF));
	// le carnet : du papier, de l'encre
	const FLinearColor SacPaper = FLinearColor::FromSRGBColor(FColor(0xF6, 0xEC, 0xD2));
	const FLinearColor SacShade = FLinearColor::FromSRGBColor(FColor(0xE3, 0xD0, 0xA4));
	const FLinearColor SacCover = FLinearColor::FromSRGBColor(FColor(0xB5, 0x4A, 0x36));
	const FLinearColor SacBrown = FLinearColor::FromSRGBColor(FColor(0x6B, 0x52, 0x3C));
	const FLinearColor SacRed = FLinearColor::FromSRGBColor(FColor(0xA8, 0x32, 0x20));
	const FLinearColor SacGreen = FLinearColor::FromSRGBColor(FColor(0x3F, 0x73, 0x1E));
	const FLinearColor SacGold = FLinearColor::FromSRGBColor(FColor(0xFF, 0xC9, 0x4A));
	const FLinearColor SacInk(0.02f, 0.015f, 0.03f);
	constexpr int32 SacTabs = 3;
	constexpr int32 SacRows = 9; // lignes visibles dans la liste

	FString SacText(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
}

// ------------------------------------------------------------------------------------------------
// Ouvrir, choisir, fermer
// ------------------------------------------------------------------------------------------------

bool AArcHUD::ToggleBag(AArcHero* H)
{
	const AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>();
	const UArcCouch* Couch = UArcCouch::Get(this);
	if (!H || H->NeedsClassChoice() || !GM || !GM->IsSolo() || (Couch && Couch->IsActive())) return false;
	if (H->IsDead() || H->IsChoosing() || bBigMap || ShouldShowScores()) return true; // pas maintenant, mais ce bouton reste celui du sac
	CloseSheet(H);
	if (UArcTable* Table = UArcTable::Get(this)) Table->Open(Cast<AArcPlayerController>(H->GetController()));
	return true;
}

void AArcHUD::OpenBook(AArcHero* H)
{
	const AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>();
	if (!H || !GM || Satchel.bOpen) return;
	if (UArcQuetes* Quests = UArcQuetes::Get(this)) Quests->Load();
	Satchel.bOpen = true;
	Satchel.Slide = 0.f;
	Satchel.Row = Satchel.First = 0;
	Satchel.Heard.Reset();
	if (UArcParole* Talk = UArcParole::Get(this)) for (const ArcParole::FSpeaker& S : Talk->GetBook().Speakers)
	{
		for (const ArcParole::FTalk& T : S.Talks) if (!T.bAlways && GM->HasHeard(FName(*SacText(ArcParole::KeyOf(S, T))))) { Satchel.Heard.Add(SacText(S.Id)); break; }
	}
}

bool AArcHUD::CloseBag()
{
	if (!Satchel.bOpen) return false;
	Satchel.bOpen = false;
	return true;
}

TArray<FString> AArcHUD::BagRows(TArray<FName>& OutIds) const
{
	TArray<FString> Out;
	OutIds.Reset();
	UArcQuetes* Quests = UArcQuetes::Get(this);
	if (Satchel.Tab == 0 && Quests)
	{
		// celles en cours d'abord, puis celles qui sont finies
		for (const bool bDone : { false, true }) for (const ArcQuete::FQuest& Q : Quests->GetBook().Quests)
		{
			if (bDone ? !Quests->GetBoard().IsDone(Q.Id) : !Quests->GetBoard().IsActive(Q)) continue;
			Out.Add(SacText(Q.Title));
			OutIds.Add(FName(*SacText(Q.Id)));
		}
	}
	else if (Satchel.Tab == 1 && Quests)
	{
		for (const FString& Id : Satchel.Heard)
		{
			Out.Add(Quests->NameOf(FName(*Id)));
			OutIds.Add(FName(*Id));
		}
	}
	return Out;
}

void AArcHUD::MoveBag(int32 Tabs, int32 Rows)
{
	if (!Satchel.bOpen) return;
	if (Tabs != 0)
	{
		Satchel.Tab = (Satchel.Tab + Tabs + SacTabs) % SacTabs;
		Satchel.Row = Satchel.First = 0;
	}
	TArray<FName> Ids;
	const int32 Num = BagRows(Ids).Num();
	if (Rows != 0 && Num > 0) Satchel.Row = FMath::Clamp(Satchel.Row + Rows, 0, Num - 1);
}

void AArcHUD::UseBag()
{
	if (!Satchel.bOpen) return;
	TArray<FName> Ids;
	BagRows(Ids);
	UArcQuetes* Quests = UArcQuetes::Get(this);
	if (Satchel.Tab != 0 || !Quests || !Ids.IsValidIndex(Satchel.Row)) return;
	const ArcQuete::FQuest* Q = Quests->GetBook().Find(std::string(TCHAR_TO_UTF8(*Ids[Satchel.Row].ToString().ToLower())));
	if (Q && Quests->GetBoard().IsActive(*Q)) Quests->Follow(Ids[Satchel.Row]);
}

void AArcHUD::ClickBag()
{
	if (Satchel.OverTab != INDEX_NONE) MoveBag(Satchel.OverTab - Satchel.Tab, 0);
	else if (Satchel.OverRow != INDEX_NONE) Satchel.Row = Satchel.OverRow;
	else if (Satchel.bOverUse) UseBag();
	else if (Satchel.bOverOut) CloseBag();
}

// ------------------------------------------------------------------------------------------------
// Le carnet ouvert
// ------------------------------------------------------------------------------------------------

void AArcHUD::DrawBag(bool bPad)
{
	if (!Satchel.bOpen) return;
	Satchel.Slide = FMath::FInterpTo(Satchel.Slide, 1.f, float(FApp::GetDeltaTime()), 16.f); // au temps réel : le jeu est en pause
	const AArcPlayerController* PC = Cast<AArcPlayerController>(PlayerOwner);
	float Mx = -1.f, My = -1.f;
	if (PlayerOwner && !bPad) PlayerOwner->GetMousePosition(Mx, My);
	const auto Over = [&](float X, float Y, float W, float Ht) { return Mx >= X && Mx <= X + W && My >= Y && My <= Y + Ht; };
	Satchel.OverTab = Satchel.OverRow = INDEX_NONE;
	Satchel.bOverUse = Satchel.bOverOut = false;
	// à plat, avec un trait noir autour, comme le tapis
	const auto Sheet = [&](float X, float Y, float W, float Ht, const FLinearColor& C, float Line)
	{
		DrawRect(SacInk, X - Line * U, Y - Line * U, W + 2.f * Line * U, Ht + 2.f * Line * U);
		DrawRect(C, X, Y, W, Ht);
	};

	const bool bMap = Satchel.Tab == 2; // la carte prend toute la place
	const float W = FMath::Min((bMap ? 1250.f : 1180.f) * U, Canvas->ClipX - 40.f * U), Ht = (bMap ? 1000.f : 760.f) * U;
	const float X = (Canvas->ClipX - W) * 0.5f, Y = (Canvas->ClipY - Ht) * 0.5f + (1.f - Satchel.Slide) * 60.f * U;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f * Satchel.Slide), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY); // le tapis reste derrière
	Sheet(X - 14.f * U, Y - 14.f * U, W + 28.f * U, Ht + 28.f * U, SacCover, 5.f);
	Sheet(X, Y, W, Ht, SacPaper, 3.f);

	// ----- Les onglets -----
	static const TCHAR* const Names[SacTabs] = { TEXT("Journal"), TEXT("Paroles"), TEXT("Carte") };
	const float Tw = 240.f * U, Th = 54.f * U, Ty = Y + (bMap ? 14.f : 22.f) * U, Tx = X + (W - SacTabs * Tw - (SacTabs - 1) * 16.f * U) * 0.5f;
	for (int32 i = 0; i < SacTabs; ++i)
	{
		const float At = Tx + i * (Tw + 16.f * U);
		const bool bOn = i == Satchel.Tab, bHover = Over(At, Ty, Tw, Th);
		if (bHover) Satchel.OverTab = i;
		Sheet(At, Ty, Tw, Th, bOn ? SacGold : bHover ? SacShade : SacPaper, 3.f);
		Say(Names[i], At + Tw * 0.5f, Ty + Th * 0.5f, 28.f * U, SacInk, 0.5f, false, Tw - 24.f * U);
	}

	if (bMap)
	{
		const FVector2D Close = DrawChart(PC ? PC->GetHero() : nullptr, X / U, (Y / U) + 66.f, W / U, Ht / U - 66.f, true, bPad ? ArcPad::Key(PC, TEXT("B")) : FString(TEXT("Échap")));
		Satchel.bOverOut = Close.X > 0.0 && Over(float(Close.X) - 40.f * U, float(Close.Y) - 24.f * U, 190.f * U, 48.f * U);
		return;
	}

	// ----- La liste -----
	TArray<FName> Ids;
	const TArray<FString> Rows = BagRows(Ids);
	UArcQuetes* Quests = UArcQuetes::Get(this);
	const float Lx = X + 28.f * U, Lw = 370.f * U, Top = Y + 104.f * U, Step = 60.f * U, Bottom = Y + Ht - 74.f * U;
	Satchel.Row = FMath::Clamp(Satchel.Row, 0, FMath::Max(0, Rows.Num() - 1));
	Satchel.First = FMath::Clamp(Satchel.First, FMath::Max(0, Satchel.Row - SacRows + 1), Satchel.Row);
	for (int32 i = Satchel.First; i < FMath::Min(Rows.Num(), Satchel.First + SacRows); ++i)
	{
		const float Ry = Top + (i - Satchel.First) * Step;
		const bool bOn = i == Satchel.Row, bHover = Over(Lx, Ry, Lw, Step - 8.f * U);
		if (bHover) Satchel.OverRow = i;
		if (bOn) Sheet(Lx, Ry, Lw, Step - 8.f * U, SacShade, 3.f);
		else if (bHover) DrawRect(SacShade, Lx, Ry, Lw, Step - 8.f * U);
		const std::string Id(TCHAR_TO_UTF8(*Ids[i].ToString().ToLower()));
		const bool bDone = Satchel.Tab == 0 && Quests && Quests->GetBoard().IsDone(Id);
		const ArcQuete::FQuest* Followed = Satchel.Tab == 0 && Quests ? Quests->GetFollowed() : nullptr;
		const bool bLit = Followed && Followed->Id == Id;
		const float Dot = 18.f * U;
		if (Satchel.Tab != 1) Piece(TEXT("bille"), Lx + 16.f * U, Ry + (Step - 8.f * U - Dot) * 0.5f, Dot, Dot, bLit ? SacRed : bDone ? SacGreen : SacBrown);
		Say(Rows[i], Lx + (Satchel.Tab != 1 ? 46.f : 20.f) * U, Ry + (Step - 8.f * U) * 0.5f, 25.f * U, bDone && !bOn ? SacBrown : SacInk, 0.f, false, Lw - 64.f * U);
	}
	if (Rows.Num() > SacRows) Say(FString::Printf(TEXT("%d / %d"), Satchel.Row + 1, Rows.Num()), Lx + Lw * 0.5f, Bottom + 2.f * U, 18.f * U, SacBrown, 0.5f, false, 0.f, true);

	// ----- Le détail -----
	const float Dx = Lx + Lw + 34.f * U, Dw = X + W - 34.f * U - Dx;
	DrawRect(FLinearColor(SacInk.R, SacInk.G, SacInk.B, 0.35f), Dx - 18.f * U, Top, 2.f * U, Bottom - Top);
	FString Action;
	if (Satchel.Tab == 0) Action = DrawBagQuest(Ids.IsValidIndex(Satchel.Row) ? Ids[Satchel.Row] : FName(NAME_None), Dx, Top, Dw, Bottom);
	else if (Satchel.Tab == 1) DrawBagWords(Ids.IsValidIndex(Satchel.Row) ? Ids[Satchel.Row] : FName(NAME_None), Dx, Top, Dw, Bottom);

	// ----- Les boutons -----
	const float By = Y + Ht - 36.f * U;
	float Bx = Dx;
	if (!Action.IsEmpty())
	{
		Key(bPad ? ArcPad::Key(PC, TEXT("A")) : FString(TEXT("Espace")), Bx + (bPad ? 20.f : 34.f) * U, By, 0.85f);
		const float Aw = Say(Action, Bx + (bPad ? 50.f : 78.f) * U, By, 24.f * U, SacRed, 0.f, false, Dw * 0.6f).X + 78.f * U;
		Satchel.bOverUse = Over(Bx, By - 24.f * U, Aw, 48.f * U);
		Bx += Aw;
	}
	const float Ox = X + W - 34.f * U;
	const float Ow = Say(TEXT("Fermer"), Ox, By, 24.f * U, SacBrown, 1.f).X;
	Key(bPad ? ArcPad::Key(PC, TEXT("B")) : FString(TEXT("Échap")), Ox - Ow - (bPad ? 30.f : 44.f) * U, By, 0.85f);
	Satchel.bOverOut = Over(Ox - Ow - 90.f * U, By - 24.f * U, Ow + 90.f * U, 48.f * U);
	Say(bPad ? TEXT("Gauche et droite : changer de page") : TEXT("Flèches ou souris"), Lx, By, 19.f * U, SacBrown, 0.f, false, Lw, true);
}

FString AArcHUD::DrawBagQuest(FName Id, float X, float Y, float W, float Bottom)
{
	UArcQuetes* Quests = UArcQuetes::Get(this);
	const ArcQuete::FQuest* Q = Quests && !Id.IsNone() ? Quests->GetBook().Find(std::string(TCHAR_TO_UTF8(*Id.ToString().ToLower()))) : nullptr;
	if (!Q)
	{
		Say(TEXT("Aucune quête pour le moment"), X, Y + 20.f * U, 32.f * U, SacInk, 0.f, false, W);
		Paragraph(TEXT("Parle aux gens que tu croises. Un point d'exclamation au-dessus de quelqu'un veut dire qu'il a quelque chose à te demander."), X, Y + 62.f * U, W, 24.f * U, SacBrown, 5, 0.f);
		return FString();
	}
	const bool bDone = Quests->GetBoard().IsDone(Q->Id);
	Say(SacText(Q->Title), X, Y + 20.f * U, 34.f * U, SacInk, 0.f, false, W);
	const FString Giver = Quests->NameOf(FName(*SacText(Q->Giver)));
	Say(Q->ByPhone() ? FString(TEXT("Vu sur Pousse-Pouce")) : (Giver.IsEmpty() ? FString() : TEXT("Demandé par : ") + Giver), X, Y + 56.f * U, 21.f * U, SacBrown, 0.f, false, W, true);
	Y += 100.f * U;

	if (bDone)
	{
		Say(TEXT("Terminée"), X, Y, 27.f * U, SacGreen, 0.f, false, W);
		Y += 40.f * U;
	}
	else
	{
		Y = Paragraph(Quests->TaskOf(*Q), X, Y, W, 28.f * U, SacRed, 3, 0.f) + 6.f * U;
		const TArray<FString> Ways = Quests->WaysOf(*Q);
		for (int32 i = 0; i < Ways.Num(); ++i)
		{
			// une seule façon : elle répète souvent la phrase de l'étape, mais donne le lieu
			Piece(TEXT("bille"), X + 4.f * U, Y - 7.f * U, 14.f * U, 14.f * U, SacBrown);
			Y = Paragraph(i > 0 && !Q->bSecret ? TEXT("Ou bien : ") + Ways[i] : Ways[i], X + 30.f * U, Y, W - 30.f * U, 23.f * U, SacInk, 2, 0.f) + 4.f * U;
		}
		Y += 10.f * U;
	}
	const FString Gift = Quests->RewardOf(*Q);
	if (!Gift.IsEmpty())
	{
		Say((bDone ? TEXT("Reçu : ") : TEXT("Récompense : ")) + Gift, X, Y, 22.f * U, SacBrown, 0.f, false, W, true);
		Y += 44.f * U;
	}

	// ce qui a été dit, pour se le rappeler
	if (const ArcParole::FTalk* T = Q->Talk("proposer"))
	{
		if (!Giver.IsEmpty()) Say(Giver + TEXT(" :"), X, Y, 23.f * U, SacRed, 0.f, false, W);
		Y += 34.f * U;
		for (const std::string& L : T->Lines)
		{
			if (Y > Bottom - 60.f * U) break;
			Y = Paragraph(TEXT("« ") + SacText(L) + TEXT(" »"), X, Y, W, 23.f * U, SacInk, 3, 0.f) + 6.f * U;
		}
	}
	if (bDone) return FString();
	return Quests->GetFollowed() == Q ? TEXT("Ne plus suivre") : TEXT("Suivre cette quête");
}

void AArcHUD::DrawBagWords(FName Id, float X, float Y, float W, float Bottom)
{
	const AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>();
	UArcParole* Talk = UArcParole::Get(this);
	const ArcParole::FSpeaker* S = Talk && !Id.IsNone() ? Talk->GetBook().Find(std::string(TCHAR_TO_UTF8(*Id.ToString().ToLower()))) : nullptr;
	if (!S || !GM)
	{
		Say(TEXT("Personne ne t'a encore rien dit"), X, Y + 20.f * U, 32.f * U, SacInk, 0.f, false, W);
		Paragraph(TEXT("Ce que les gens te racontent est gardé ici."), X, Y + 62.f * U, W, 24.f * U, SacBrown, 3, 0.f);
		return;
	}
	Say(SacText(S->Name), X, Y + 20.f * U, 34.f * U, SacInk, 0.f, false, W);
	Y += 72.f * U;
	for (size_t t = S->Talks.size(); t-- > 0;) // la dernière d'abord
	{
		const ArcParole::FTalk& T = S->Talks[t];
		if (T.bAlways || !GM->HasHeard(FName(*SacText(ArcParole::KeyOf(*S, T))))) continue;
		for (const std::string& L : T.Lines)
		{
			if (Y > Bottom - 60.f * U) return;
			Y = Paragraph(TEXT("« ") + SacText(L) + TEXT(" »"), X, Y, W, 24.f * U, SacInk, 3, 0.f) + 6.f * U;
		}
		Y += 18.f * U;
	}
}

// ------------------------------------------------------------------------------------------------
// Ce qui guide, pendant le jeu
// ------------------------------------------------------------------------------------------------

void AArcHUD::DrawQuestGuide(const AArcHero* H)
{
	const UArcQuetes* Quests = UArcQuetes::Get(this);
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	const UArcParole* Talk = UArcParole::Get(this);
	if (!Quests || !G || !H || H->IsDead() || !AArcArena::IsOuest()) return;
	const FVector At = H->GetActorLocation();

	// ----- « ! » : une quête à donner ; « ? » : il attend la suite -----
	for (TActorIterator<AArcHabitant> It(GetWorld()); It; ++It)
	{
		if (FVector::Dist2D(It->GetActorLocation(), At) > 3500.f || (Talk && Talk->GetNear() == *It)) continue; // de près, son nom prend cette place
		const UArcQuetes::EMark Mark = Quests->MarkOf(It->GetId());
		FVector S;
		if (Mark == UArcQuetes::EMark::None || !ToView(It->GetTop() + FVector(0.f, 0.f, 20.f), S)) continue;
		const float D = 46.f * U, Hop = 5.f * U * FMath::Abs(FMath::Sin(float(GetWorld()->GetTimeSeconds()) * 2.6f));
		Piece(TEXT("bille"), float(S.X) - D * 0.5f - 3.f * U, float(S.Y) - D * 0.5f - Hop - 3.f * U, D + 6.f * U, D + 6.f * U, SacInk);
		Piece(TEXT("bille"), float(S.X) - D * 0.5f, float(S.Y) - D * 0.5f - Hop, D, D, SacGold);
		Say(Mark == UArcQuetes::EMark::Offers ? TEXT("!") : TEXT("?"), float(S.X), float(S.Y) - Hop, 34.f * U, SacInk, 0.5f);
	}

	const ArcQuete::FQuest* Q = Quests->GetFollowed();
	if (!Q || G->Phase == EArcPhase::Fight) return; // en combat, rien de plus à lire

	// ----- La flèche, posée au sol aux pieds du héros -----
	FVector Aim = FVector::ZeroVector;
	const bool bAim = Quests->GetAim(Aim);
	Aim += At - AArcArena::Surface(At); // d'une cave, la même direction que d'au-dessus
	if (bAim && FVector::Dist2D(Aim, At) > ArcQuete::NearZone)
	{
		const FVector Dir = (Aim - At).GetSafeNormal2D(), Side(-Dir.Y, Dir.X, 0.f), Feet(At.X, At.Y, H->GetFeetZ() + 6.f);
		const float A = FMath::Clamp((float(FVector::Dist2D(Aim, At)) - ArcQuete::NearZone) / 400.f, 0.f, 1.f), Beat = 8.f * FMath::Sin(float(GetWorld()->GetTimeSeconds()) * 3.f);
		const FVector Tip = Project(Feet + Dir * (250.f + Beat)), L = Project(Feet + Dir * (195.f + Beat) + Side * 55.f), R = Project(Feet + Dir * (195.f + Beat) - Side * 55.f);
		for (const bool bUnder : { true, false })
		{
			const FLinearColor C = (bUnder ? SacInk : SacGold).CopyWithNewOpacity(A);
			const float Thick = (bUnder ? 16.f : 9.f) * U;
			DrawLine(float(L.X), float(L.Y), float(Tip.X), float(Tip.Y), C, Thick);
			DrawLine(float(R.X), float(R.Y), float(Tip.X), float(Tip.Y), C, Thick);
		}
	}

	// ----- La quête suivie, à la place du compteur d'ennemis : il ne sert qu'en combat -----
	const FBox2D Map = BoxOf(ArcAth::Carte);
	const bool bLeft = Map.GetCenter().X < Canvas->ClipX * 0.5;
	const float X = bLeft ? float(Map.Min.X) : float(Map.Max.X), Y = float(Map.Min.Y) + 24.f * U;
	Say(SacText(Q->Title), X, Y, 23.f * U, SacGold, bLeft ? 0.f : 1.f, true, 360.f * U);
	Paragraph(Quests->TaskOf(*Q), X, Y + 27.f * U, 340.f * U, 20.f * U, SacBone, 3, bLeft ? 0.f : 1.f);
}
