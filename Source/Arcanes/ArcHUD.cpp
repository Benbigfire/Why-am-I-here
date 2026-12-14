#include "ArcHUD.h"
#include "ArcHero.h"
#include "ArcMonster.h"
#include "ArcBosses.h"
#include "ArcGameState.h"
#include "ArcPickup.h"
#include "ArcStatusComponent.h"
#include "ArcAbilities.h"
#include "ArcPlayerController.h"
#include "EngineUtils.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

namespace
{
	const FLinearColor Parchment(0.92f, 0.86f, 0.74f);
	const FLinearColor Dim(0.6f, 0.56f, 0.5f);
	const TCHAR* SlotKeys[] = { TEXT("Clic"), TEXT("Q"), TEXT("W"), TEXT("E"), TEXT("R"), TEXT("D") };
	const TCHAR* PadKeys[] = { TEXT("RT"), TEXT("X"), TEXT("Y"), TEXT("B"), TEXT("RB"), TEXT("LB") };
}

void AArcHUD::AddWorldText(const FVector& Loc, const FString& Text, const FLinearColor& Color, bool bBig)
{
	Floats.Add({ Loc, Text, Color, bBig, 0.f });
	if (Floats.Num() > 80) Floats.RemoveAt(0);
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
	if (Feed.Num() > 6) Feed.SetNum(6);
}

void AArcHUD::Txt(const FString& S, float X, float Y, const FLinearColor& C, UFont* F, float Scale, bool bCenter)
{
	if (!F) F = GEngine->GetSmallFont();
	float W = 0, H = 0;
	if (bCenter)
	{
		GetTextSize(S, W, H, F, Scale);
		X -= W * 0.5f;
	}
	DrawText(S, FLinearColor(0, 0, 0, C.A * 0.8f), X + 1.5f, Y + 1.5f, F, Scale);
	DrawText(S, C, X, Y, F, Scale);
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

	DrawWorldBars(Me);

	// textes flottants (dégâts, réactions)
	for (int32 i = Floats.Num() - 1; i >= 0; --i)
	{
		FFloat& F = Floats[i];
		F.Age += Dt;
		const float Life = F.bBig ? 1.4f : 0.9f;
		if (F.Age > Life) { Floats.RemoveAt(i); continue; }
		const FVector S = Project(F.Loc + FVector(0, 0, F.Age * 120.f));
		if (S.Z <= 0) continue;
		FLinearColor C = F.Color;
		C.A = 1.f - FMath::Max(0.f, (F.Age - Life * 0.6f) / (Life * 0.4f));
		const float Pop = F.Age < 0.1f ? 1.f + (0.1f - F.Age) * 4.f : 1.f;
		Txt(F.Text, S.X, S.Y, C, F.bBig ? GEngine->GetMediumFont() : GEngine->GetSmallFont(), (F.bBig ? 1.2f : 1.05f) * U * Pop, true);
	}

	DrawTop();

	if (Me)
	{
		DrawAbilities(Me);
		DrawOffers(Me);
		if (Me->NeedsClassChoice()) DrawClassChoice(Me);
		if (Me->IsDead())
		{
			Txt(TEXT("Tu es tombé... retour dans quelques secondes"), Canvas->ClipX * 0.5f, Canvas->ClipY * 0.42f, FLinearColor(1.f, 0.45f, 0.4f), GEngine->GetMediumFont(), 1.3f * U, true);
		}
		if (PC->IsUsingGamepad())
		{
			const FVector A = Project(Me->GetAimPoint());
			if (A.Z > 0) DrawRect(FLinearColor(1.f, 0.9f, 0.6f, 0.8f), A.X - 4 * U, A.Y - 4 * U, 8 * U, 8 * U);
		}
	}

	// fil d'événements, en haut à gauche
	for (int32 i = Feed.Num() - 1; i >= 0; --i)
	{
		Feed[i].Age += Dt;
		if (Feed[i].Age > 7.f) { Feed.RemoveAt(i); continue; }
	}
	for (int32 i = 0; i < Feed.Num(); ++i)
	{
		FLinearColor C = Feed[i].Color;
		C.A = FMath::Clamp(7.f - Feed[i].Age, 0.f, 1.f);
		Txt(Feed[i].Text, 24 * U, (24 + i * 22) * U, C, GEngine->GetSmallFont(), 1.05f * U);
	}

	// annonce centrale
	AnnAge += Dt;
	if (AnnAge < 4.f)
	{
		const float A = FMath::Clamp(FMath::Min(AnnAge * 4.f, (4.f - AnnAge) * 1.5f), 0.f, 1.f);
		FLinearColor C = AnnColor; C.A = A;
		FLinearColor S = Parchment; S.A = A * 0.9f;
		Txt(AnnTitle, Canvas->ClipX * 0.5f, Canvas->ClipY * 0.2f, C, GEngine->GetLargeFont(), 1.1f * U, true);
		Txt(AnnSub, Canvas->ClipX * 0.5f, Canvas->ClipY * 0.2f + 52 * U, S, GEngine->GetMediumFont(), 0.9f * U, true);
	}

	if (HelpAge < 14.f && Me && !Me->NeedsClassChoice())
	{
		FLinearColor C = Dim; C.A = FMath::Clamp(14.f - HelpAge, 0.f, 1.f);
		Txt(TEXT("Clic droit : bouger · Clic gauche : attaque · Q W E R : sorts · D : relique · Espace : roulade · F2 : debug"),
			Canvas->ClipX * 0.5f, Canvas->ClipY - 175 * U, C, GEngine->GetSmallFont(), 1.f * U, true);
	}

	if (bShowArcDebug) DrawDebug();
}

void AArcHUD::DrawWorldBars(AArcHero* Me)
{
	// barres de vie au-dessus des têtes : héros toujours, monstres seulement une fois blessés
	for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
	{
		AArcCharacterBase* C = *It;
		if (C->IsDead() || C->bBoss) continue;
		const bool bHero = C->GetTeam() == EArcTeam::Heroes;
		if (!bHero && C->GetHealthPct() >= 0.999f) continue;
		const FVector S = Project(C->GetActorLocation() + FVector(0, 0, C->GetVisualHeight() * 0.55f + 20.f));
		if (S.Z <= 0) continue;
		const float W = (bHero ? 70.f : 46.f) * U;
		const float H = (bHero ? 6.f : 4.f) * U;
		FLinearColor Col = bHero ? FLinearColor(0.35f, 0.9f, 0.4f) : FLinearColor(0.85f, 0.2f, 0.15f);
		Bar(S.X - W * 0.5f, S.Y, W, H, C->GetHealthPct(), Col);
		if (bHero)
		{
			AArcHero* Hh = Cast<AArcHero>(C);
			if (Hh && Hh != Me)
			{
				Txt(Hh->GetDisplayName(), S.X, S.Y - 18 * U, Hh->GetPlayerColor(), GEngine->GetSmallFont(), 0.9f * U, true);
			}
		}
		// pastilles de statut au-dessus
		if (UArcStatusComponent* St = C->GetStatus())
		{
			float X = S.X - W * 0.5f;
			for (const FArcStatusEntry& E : St->GetAll())
			{
				if (E.Type == EArcStatus::Wet && C->IsInWater()) continue;
				DrawRect(Arc::StatusColor(E.Type), X, S.Y - 8 * U, 7 * U, 5 * U);
				X += 9 * U;
			}
		}
	}

	// noms du butin au sol
	for (TActorIterator<AArcPickup> It(GetWorld()); It; ++It)
	{
		if (It->Kind != EArcPickupKind::Item) continue;
		const FVector S = Project(It->GetActorLocation() + FVector(0, 0, 120));
		if (S.Z <= 0) continue;
		Txt(It->GetLabel(), S.X, S.Y, It->GetColor(), GEngine->GetSmallFont(), 1.f * U, true);
	}
}

void AArcHUD::DrawTop()
{
	AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (!G) return;
	const float Cx = Canvas->ClipX * 0.5f;
	FString Line;
	switch (G->Phase)
	{
	case EArcPhase::Intermission:
	{
		const int32 Left = FMath::Max(0, FMath::CeilToInt(float(G->PhaseEnd - Arc::Now(this))));
		Line = G->Round == 0 ? FString::Printf(TEXT("La première manche commence dans %d s"), Left)
			: FString::Printf(TEXT("Manche %d dans %d s"), G->Round + 1, Left);
		break;
	}
	case EArcPhase::Fight:
		Line = FString::Printf(TEXT("Manche %d  ·  %d ennemis"), G->Round, G->EnemiesLeft);
		break;
	case EArcPhase::Boss:
		Line = FString::Printf(TEXT("Manche %d  ·  Boss"), G->Round);
		break;
	case EArcPhase::Defeat:
		Line = TEXT("Défaite");
		break;
	}
	Txt(Line, Cx, 18 * U, Parchment, GEngine->GetSmallFont(), 1.15f * U, true);

	if (G->Boss && !G->Boss->IsDead())
	{
		const float W = 640.f * U;
		const float Y = 46.f * U;
		Txt(G->BossName, Cx, Y, FLinearColor(1.f, 0.75f, 0.45f), GEngine->GetMediumFont(), 0.85f * U, true);
		Bar(Cx - W * 0.5f, Y + 30 * U, W, 10 * U, G->Boss->GetHealthPct(), FLinearColor(0.8f, 0.15f, 0.1f));
		FString State;
		if (AArcBossOctopus* O = Cast<AArcBossOctopus>(G->Boss)) State = O->IsSurfaced() ? TEXT("À découvert") : TEXT("Immergée : presque invulnérable");
		if (AArcBossDragon* D = Cast<AArcBossDragon>(G->Boss)) State = D->GetDragonState() == EArcDragonState::Ground ? TEXT("Au sol : vulnérable !") : TEXT("En vol");
		Txt(State, Cx, Y + 44 * U, Dim, GEngine->GetSmallFont(), 0.95f * U, true);
	}
}

void AArcHUD::DrawAbilities(AArcHero* Me)
{
	const FArcKit& K = Me->GetKit();
	const bool bPad = Cast<AArcPlayerController>(PlayerOwner) && Cast<AArcPlayerController>(PlayerOwner)->IsUsingGamepad();
	const float Size = 54.f * U;
	const float Gap = 8.f * U;
	int32 N = 0;
	for (int32 i = 0; i < K.Abilities.Num(); ++i) if (K.Abilities[i].IsValid()) ++N;
	const float Total = N * Size + (N - 1) * Gap;
	float X = Canvas->ClipX * 0.5f - Total * 0.5f;
	const float Y = Canvas->ClipY - Size - 26.f * U;

	// barres compactes au-dessus des sorts
	const float BarW = Total;
	Bar(X, Y - 30 * U, BarW, 9 * U, Me->GetHealthPct(), FLinearColor(0.75f, 0.15f, 0.12f));
	Txt(FString::Printf(TEXT("%d / %d"), FMath::CeilToInt(Me->GetHealth()), FMath::CeilToInt(Me->GetMaxHealth())), X + BarW * 0.5f, Y - 33 * U, Parchment, GEngine->GetSmallFont(), 0.75f * U, true);
	Bar(X, Y - 17 * U, BarW, 5 * U, Me->GetResource() / FMath::Max(1.f, Me->GetMaxResource()), FLinearColor(0.3f, 0.5f, 1.f));
	Bar(X, Y - 9 * U, BarW, 2 * U, Me->GetXPPct(), FLinearColor(1.f, 0.8f, 0.3f));
	Txt(FString::Printf(TEXT("Niv. %d"), Me->GetLevel()), X - 8 * U - 40 * U, Y - 33 * U, FLinearColor(1.f, 0.85f, 0.4f), GEngine->GetSmallFont(), 0.9f * U);

	for (int32 i = 0; i < K.Abilities.Num(); ++i)
	{
		const FArcAbility& A = K.Abilities[i];
		if (!A.IsValid()) continue;
		const float Cd = Me->GetCooldownLeft(i);
		const bool bNoRes = Me->GetResource() < A.Cost;
		FLinearColor Frame = A.Color * 0.55f; Frame.A = 0.9f;
		DrawRect(FLinearColor(0.02f, 0.02f, 0.03f, 0.75f), X, Y, Size, Size);
		DrawRect(Frame, X + 3 * U, Y + 3 * U, Size - 6 * U, Size - 6 * U);
		if (A.Element != EArcElement::None)
		{
			DrawRect(Arc::ElementColor(A.Element), X + 3 * U, Y + Size - 8 * U, Size - 6 * U, 5 * U);
		}
		if (Cd > 0.f && A.Cooldown > 0.f)
		{
			const float P = FMath::Clamp(Cd / A.Cooldown, 0.f, 1.f);
			DrawRect(FLinearColor(0, 0, 0, 0.7f), X + 3 * U, Y + 3 * U, Size - 6 * U, (Size - 6 * U) * P);
			if (Cd > 0.5f) Txt(FString::Printf(TEXT("%.0f"), Cd), X + Size * 0.5f, Y + Size * 0.3f, Parchment, GEngine->GetMediumFont(), 0.8f * U, true);
		}
		else if (bNoRes)
		{
			DrawRect(FLinearColor(0.05f, 0.1f, 0.35f, 0.6f), X + 3 * U, Y + 3 * U, Size - 6 * U, Size - 6 * U);
		}
		Txt(bPad ? PadKeys[i] : SlotKeys[i], X + 5 * U, Y + 3 * U, FLinearColor::White, GEngine->GetSmallFont(), 0.85f * U);
		// nom court sous la case
		FString Name = A.Name;
		if (Name.Len() > 12) Name = Name.Left(11) + TEXT(".");
		Txt(Name, X + Size * 0.5f, Y + Size + 3 * U, Dim, GEngine->GetSmallFont(), 0.7f * U, true);
		X += Size + Gap;
	}

	// statuts du joueur, à gauche des sorts
	if (UArcStatusComponent* St = Me->GetStatus())
	{
		float Sx = Canvas->ClipX * 0.5f - Total * 0.5f;
		float Sy = Y - 58 * U;
		for (const FArcStatusEntry& E : St->GetAll())
		{
			const float Rem = St->Remaining(E.Type);
			if (Rem <= 0.f) continue;
			const FString S = FString::Printf(TEXT("%s %.0f"), *Arc::StatusName(E.Type), FMath::CeilToFloat(Rem));
			Txt(S, Sx, Sy, Arc::StatusColor(E.Type), GEngine->GetSmallFont(), 0.9f * U);
			float W, H;
			GetTextSize(S, W, H, GEngine->GetSmallFont(), 0.9f * U);
			Sx += W + 14 * U;
		}
		if (Me->IsInDeepWater())
		{
			const bool bSink = Me->IsSinking();
			Txt(bSink ? TEXT("Tu coules ! Attends la fin de l'étourdissement ou sors de l'eau") : TEXT("Nage"),
				Canvas->ClipX * 0.5f, Y - 84 * U, bSink ? FLinearColor(0.4f, 0.6f, 1.f) : Dim, GEngine->GetSmallFont(), 1.f * U, true);
		}
	}
}

void AArcHUD::DrawOffers(AArcHero* Me)
{
	const TArray<FName>& O = Me->GetOffers();
	if (O.Num() == 0 || Me->NeedsClassChoice()) return;
	const float W = 420.f * U;
	const float X = Canvas->ClipX - W - 24 * U;
	float Y = Canvas->ClipY * 0.55f;
	DrawRect(FLinearColor(0.02f, 0.02f, 0.03f, 0.7f), X - 12 * U, Y - 12 * U, W + 24 * U, (40 + O.Num() * 52) * U);
	Txt(TEXT("Amélioration disponible"), X, Y, FLinearColor(1.f, 0.85f, 0.4f), GEngine->GetSmallFont(), 1.1f * U);
	Y += 30 * U;
	for (int32 i = 0; i < O.Num(); ++i)
	{
		if (const FArcUpgradeDef* U2 = ArcData::FindUpgrade(Me->GetClassDef() ? Me->GetClassDef()->Id : NAME_None, O[i]))
		{
			Txt(FString::Printf(TEXT("[%d] %s"), i + 1, *U2->Name), X, Y, Parchment, GEngine->GetSmallFont(), 1.05f * U);
			Txt(U2->Desc, X + 22 * U, Y + 20 * U, Dim, GEngine->GetSmallFont(), 0.85f * U);
			Y += 52 * U;
		}
	}
}

void AArcHUD::DrawClassChoice(AArcHero* Me)
{
	const TArray<FArcClassDef>& C = ArcData::Classes();
	const float W = 1100.f * U;
	const float X0 = Canvas->ClipX * 0.5f - W * 0.5f;
	const float Y0 = Canvas->ClipY * 0.3f;
	DrawRect(FLinearColor(0.01f, 0.01f, 0.02f, 0.82f), X0 - 20 * U, Y0 - 70 * U, W + 40 * U, 430 * U);
	Txt(TEXT("Choisis ta classe (1 2 3 4, ou la croix de la manette)"), Canvas->ClipX * 0.5f, Y0 - 55 * U, Parchment, GEngine->GetMediumFont(), 1.f * U, true);
	const float ColW = W / C.Num();
	for (int32 i = 0; i < C.Num(); ++i)
	{
		const float X = X0 + i * ColW;
		float Y = Y0;
		DrawRect(C[i].Color, X + 6 * U, Y, ColW - 12 * U, 4 * U);
		Y += 12 * U;
		Txt(FString::Printf(TEXT("[%d] %s"), i + 1, *C[i].Name), X + 10 * U, Y, FLinearColor::White, GEngine->GetMediumFont(), 0.95f * U);
		Y += 34 * U;
		Txt(C[i].Desc, X + 10 * U, Y, Dim, GEngine->GetSmallFont(), 0.85f * U);
		Y += 30 * U;
		for (int32 a = 0; a < C[i].Abilities.Num(); ++a)
		{
			const FArcAbility& A = C[i].Abilities[a];
			Txt(FString::Printf(TEXT("%s  %s"), SlotKeys[a], *A.Name), X + 10 * U, Y, a == 0 ? Parchment : Arc::ElementColor(A.Element), GEngine->GetSmallFont(), 0.9f * U);
			Y += 22 * U;
			Txt(A.Desc, X + 22 * U, Y, Dim, GEngine->GetSmallFont(), 0.72f * U);
			Y += 28 * U;
		}
	}
}

void AArcHUD::DrawDebug()
{
	const TCHAR* Lines[] = {
		TEXT("DEBUG  (F2 pour fermer)"),
		TEXT("F3 mode dieu · F4 monstre au curseur · F5 niveau +1 · F6 manche suivante"),
		TEXT("F7 objet au hasard · F8 boss Matriarche · F9 boss Vorgath"),
		TEXT("Console (touche ²) : Arc_Aide pour toutes les commandes"),
		TEXT("Arc_Monstre <type> · Arc_Statut <statut> · Arc_Element <élément> · Arc_Classe <classe>"),
		TEXT("Arc_Objet <id> · Arc_Manche <n> · Arc_Tuer · Arc_Heberger · Arc_Rejoindre <ip>"),
	};
	float Y = Canvas->ClipY * 0.3f;
	DrawRect(FLinearColor(0, 0, 0, 0.7f), 16 * U, Y - 10 * U, 720 * U, (UE_ARRAY_COUNT(Lines) * 24 + 16) * U);
	for (const TCHAR* L : Lines)
	{
		Txt(L, 28 * U, Y, FLinearColor(1.f, 0.85f, 0.55f), GEngine->GetSmallFont(), 1.f * U);
		Y += 24 * U;
	}
}
