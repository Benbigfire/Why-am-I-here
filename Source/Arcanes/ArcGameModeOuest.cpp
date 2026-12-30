// La grande carte de l'Ouest (ArcOuestCore.h), pour l'instant un essai : on s'y promène librement, seul et hors ligne.
// Les caisses et les ennemis n'existent que près du héros. Les ennemis vivent là : ils n'attaquent que s'ils le voient, et un camp
// nettoyé ne revient plus. Tomber ne fait rien perdre : on se relève à l'entrée du quartier.
// Ce qui a changé (caisses brisées, camps nettoyés) est dans WestKept, que la sauvegarde garde aussi quand on est dans la tour.
#include "ArcGameMode.h"
#include "ArcArena.h"
#include "ArcCasse.h"
#include "ArcCasseCore.h"
#include "ArcDistillerie.h"
#include "ArcDistillerieCore.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcJeuCore.h"
#include "ArcMapCore.h"
#include "ArcModel.h"
#include "ArcOuest.h"
#include "ArcPrison.h"
#include "ArcOuestCore.h"
#include "ArcParole.h"
#include "ArcQuetes.h"
#include "ArcTable.h"
#include "ArcRelics.h"
#include "ArcTrappe.h"
#include "ArcTypes.h"
#include "Engine/StreamableManager.h"
#include "EngineUtils.h"

namespace
{
	const FLinearColor WestGold(1.f, 0.82f, 0.4f);
	constexpr int32 CrateCoins = 2;
	constexpr int32 CampCoins = 12;       // par camp nettoyé, en plus de ce que donne chaque ennemi
	constexpr float CampHeal = 0.35f;     // part de la vie rendue
	constexpr int32 PerTick = 3;          // caisses qui apparaissent à la fois : loin des yeux, rien ne presse
	constexpr double SaveEvery = 20.0;    // une caisse brisée n'écrit pas tout de suite sur le disque

	FVector WestGround(const ArcMap::FPt& P) { return FVector(P.X, P.Y, AArcArena::Plan().FloorAt(P.X, P.Y)); }
	/** Jusqu'à From, un point de la ville (AArcArena::Surface). Ce qui est dans une cave compte comme au-dessus d'elle. */
	float Away(const ArcMap::FPt& P, const FVector& From) { return float(FVector::Dist2D(AArcArena::Surface(FVector(P.X, P.Y, 0.f)), From)); }
}

FArcSavedQuarter& AArcGameMode::WestMemory(int32 Quarter)
{
	const FName Id(ANSI_TO_TCHAR(AArcArena::Plan().Quarters[Quarter].Id));
	if (FArcSavedQuarter* Known = WestKept.FindByPredicate([Id](const FArcSavedQuarter& Q) { return Q.Id == Id; })) return *Known;
	FArcSavedQuarter& Fresh = WestKept.AddDefaulted_GetRef();
	Fresh.Id = Id;
	return Fresh;
}

FVector AArcGameMode::WestHome(int32 Slot) const
{
	const ArcMap::FPt P = AArcArena::Plan().Quarters[FMath::Clamp(WestQuarter, 0, int32(ArcOuest::Quarters) - 1)].In;
	const float X = P.X + (Slot / 2 ? 100.f : -100.f), Y = P.Y + (Slot % 2 ? 100.f : -100.f);
	return FVector(X, Y, AArcArena::Plan().FloorAt(X, Y) + 150.f);
}

void AArcGameMode::GoToOuest(int32 Quarter)
{
	AArcGameState* G = GS();
	if (!G) return;
	const TArray<AArcHero*> All = Heroes();
	if (!IsSolo() || All.Num() != 1)
	{
		G->MulticastFeed(TEXT("La grande carte s'essaie seul, hors ligne"), WestGold);
		return;
	}
	if (All[0]->NeedsClassChoice())
	{
		// pas de héros au hasard, comme au village : ici la partie se sauvegarde, et remplacerait celle qui est gardée
		G->MulticastFeed(TEXT("Choisissez d'abord votre héros"), WestGold);
		return;
	}
	if (G->Floor < ArcMap::TrainFloor) TrainReturn = G->Floor; // « Étage suivant » y ramène
	G->Round = FMath::Max(G->Round, 5); // la force des ennemis suit la manche où l'on était
	GoToFloor(ArcMap::OuestFloor);
	bSavePending = false; // la tour n'a pas commencé un étage
	NextPhase = 0.0;
	G->PhaseEnd = 0.0;
	WestQuarter = FMath::Clamp(Quarter, 0, int32(ArcOuest::Quarters) - 1);
	WestCalm = 0.f;
	bByTrail = bTrainOver = false;
	// ce qui a déjà été ouvert l'est encore ; le reste est refermé, car la carte garde l'état de la partie d'avant
	for (int32 i = 0; i < int32(AArcArena::Plan().Passages.size()); ++i)
	{
		const ArcMap::FPassage P = AArcArena::Plan().Passages[i];
		const FArcSavedQuarter& Q = WestMemory(P.Quarter);
		AArcArena::OpenPassage(GetWorld(), i, (P.Kind == ArcMap::EPassage::Porte ? Q.Broken : Q.Opened).Contains(P.Id));
	}
	for (AArcHero* H : Heroes())
	{
		H->TeleportTo(WestHome(H->PlayerSlot), FRotator::ZeroRotator);
		H->ClientResetMove();
		if (UArcOuest* O = UArcOuest::Get(GetWorld())) O->Settle(H->GetActorLocation());
	}
	WestModels.Reset();
	for (const TCHAR* Name : { TEXT("bandit_revolver"), TEXT("bandit_fusil"), TEXT("bandit_dynamite"), TEXT("squelette") }) WestModels.Add(UArcModel::Preload(Name));
	for (const ArcMap::FFolk& F : AArcArena::Plan().Folks) WestModels.Add(UArcModel::Preload(ANSI_TO_TCHAR(F.Model)));
	if (AArcArena::Plan().Distils.size() > 0) for (const TCHAR* Name : AArcDistillerie::Models()) WestModels.Add(UArcModel::Preload(Name));
	for (const FString& Name : AArcTrappe::Models()) WestModels.Add(UArcModel::Preload(*Name));
	for (const FString& Name : AArcPrison::Models()) WestModels.Add(UArcModel::Preload(*Name));
	StreamOuest(WestHome(0), true);
	G->MulticastAnnounce(UArcOuest::QuarterName(WestQuarter), TEXT("Au bout de la rue de l'église, une route mène au village"), AArcArena::Theme(G->Floor).Flame);
	bWestDirty = bWestTell = true;
	WestSaveAt = 0.0;
}

void AArcGameMode::UpdateOuest(float DeltaSeconds)
{
	AArcGameState* G = GS();
	const ArcMap::FMap& M = AArcArena::Plan();
	const double T = Arc::Now(this);
	FVector Mid = FVector::ZeroVector;
	int32 Up = 0;
	for (AArcHero* H : Heroes())
	{
		if (!H->IsDead()) { Mid += H->GetActorLocation(); ++Up; continue; }
		AController* C = H->GetController();
		if (!C) continue;
		double* At = RespawnAt.Find(C);
		if (!At) { RespawnAt.Add(C, T + ArcJeu::RespawnTime); continue; }
		if (T < *At) continue;
		if (NumHeroes(true) == 0) ForgetCamps(); // ceux qui l'ont eu rentrent chez eux
		H->Revive(ReturnPoint(H->PlayerSlot, H));
		RespawnAt.Remove(C);
		if (UArcOuest* O = UArcOuest::Get(GetWorld())) O->Settle(H->GetActorLocation());
		StreamOuest(H->GetActorLocation(), true); // les camps sont déjà là quand il ouvre les yeux
	}
	if (Up == 0) return;
	Mid /= Up;

	AArcArena::Follow(Mid);
	StreamOuest(Mid, false);

	// ----- Sa carte se colorie ; un lieu secret n'y arrive que lorsqu'on tombe dessus -----
	const FVector On = AArcArena::Surface(Mid); // d'une cave, la place juste au-dessus
	bWestDirty |= WestSeen.Look(float(On.X), float(On.Y), ArcCarte::SeeAt);
	for (const std::string& Id : ArcCarte::FindNear(M, WestFound, float(On.X), float(On.Y)))
	{
		WestFound.push_back(Id);
		G->MulticastFeed(TEXT("Un lieu caché s'ajoute à ta carte"), WestGold);
		KeepWest();
	}

	// ----- Un autre quartier : son nom, et une sauvegarde -----
	const int32 Here = ArcOuest::QuarterAt(M, float(On.X), float(On.Y));
	if (Here != WestQuarter && ArcOuest::Gap(M.Quarters[Here].Box, float(On.X), float(On.Y)) <= 0.f)
	{
		WestQuarter = Here;
		G->MulticastAnnounce(UArcOuest::QuarterName(Here), TEXT(""), WestGold);
		bWestDirty = bWestTell = true;
		WestSaveAt = 0.0;
	}

	// ----- Combat dès qu'un ennemi réveillé est assez près, calme deux secondes après le dernier -----
	int32 Awake = 0;
	for (const FArcWestCamp& C : WestCamps) for (const TWeakObjectPtr<AArcMonster>& F : C.Foes)
	{
		if (F.IsValid() && !F->IsDead() && F->Pack.T.Mood == ArcPack::EMood::Chasse && FVector::Dist2D(F->GetActorLocation(), Mid) < ArcOuest::Awake) ++Awake;
	}
	if (const UArcQuetes* Quests = UArcQuetes::Get(this)) Awake += Quests->CountAwake(Mid);
	WestCalm = Awake > 0 ? 0.f : WestCalm + DeltaSeconds;
	const EArcPhase Now = Awake > 0 || (G->Phase == EArcPhase::Fight && WestCalm < 2.f) ? EArcPhase::Fight : EArcPhase::Intermission;
	if (G->Phase != Now) G->Phase = Now;
	G->EnemiesLeft = Awake;

	if (bWestDirty && T >= WestSaveAt && StoreRun(bWestTell))
	{
		bWestDirty = bWestTell = false;
		WestSaveAt = T + SaveEvery;
	}
}

void AArcGameMode::StreamOuest(const FVector& Hero, bool bAll)
{
	const FVector At = AArcArena::Surface(Hero);
	UWorld* W = GetWorld();
	const ArcMap::FMap& M = AArcArena::Plan();
	NoteCrates();
	int32 Left = bAll ? MAX_int32 : PerTick;
	for (int32 i = 0; i < int32(M.Stashes.size()); ++i)
	{
		const ArcMap::FStash& S = M.Stashes[i];
		const float D = Away(S.P, At);
		const TWeakObjectPtr<AArcCasse>* Have = WestCrates.Find(i);
		if (Have)
		{
			if (D <= ArcOuest::DropAt) continue;
			if (Have->IsValid()) (*Have)->Destroy();
			WestCrates.Remove(i);
		}
		else if (D < ArcOuest::LoadAt && Left > 0 && !WestMemory(S.Quarter).Broken.Contains(S.Id))
		{
			AArcCasse* C = AArcCasse::Spawn(W, WestGround(S.P), S.Yaw, EArcCasse(S.Kind), ArcCasse::IsDoor(S.Kind) ? 0 : S.Kind == ArcCasse::Filon ? ArcCasse::FilonCoins : CrateCoins);
			if (C && S.Wide != 1.f) C->SetActorScale3D(FVector(1.f, S.Wide, ArcOuest::TallOf(S.Wide)));
			WestCrates.Add(i, C);
			--Left;
		}
	}

	StreamPate(At, Left);

	// ----- L'établi, sur la grand-place -----
	const float Bench = Away(ArcOuest::Bench, At);
	if (WestBench.IsValid() ? Bench > ArcOuest::DropAt : Bench < ArcOuest::LoadAt && Left > 0)
	{
		if (WestBench.IsValid()) WestBench->Destroy();
		else { WestBench = AArcEtabli::Spawn(W, WestGround(ArcOuest::Bench), 180.f, false); --Left; }
	}
	StreamDistils(At);
	StreamJails(At);
	StreamTraps(At);

	// ----- Les gens à qui parler -----
	for (int32 i = 0; i < int32(M.Folks.size()); ++i)
	{
		const ArcMap::FFolk& F = M.Folks[i];
		const float D = Away(F.P, At);
		const TWeakObjectPtr<AArcHabitant>* Have = WestFolks.Find(i);
		if (Have && D > ArcOuest::DropAt)
		{
			if (Have->IsValid()) (*Have)->Destroy();
			WestFolks.Remove(i);
		}
		else if (!Have && D < ArcOuest::LoadAt && Left > 0)
		{
			WestFolks.Add(i, AArcHabitant::Spawn(W, FName(ANSI_TO_TCHAR(F.Id)), ANSI_TO_TCHAR(F.Model), WestGround(F.P), F.Yaw, F.Habit));
			--Left;
		}
	}

	// ----- Les camps -----
	for (int32 k = WestCamps.Num() - 1; k >= 0; --k)
	{
		FArcWestCamp& C = WestCamps[k];
		const ArcMap::FCamp& P = M.Camps[C.Camp];
		bool bNear = Away(P.P, At) <= ArcOuest::DropAt;
		for (int32 i = C.Foes.Num() - 1; i >= 0; --i)
		{
			const AArcMonster* F = C.Foes[i].Get();
			if (F && !F->IsDead()) { bNear |= FVector::Dist2D(F->GetActorLocation(), At) <= ArcOuest::DropAt; continue; }
			C.bLost |= F == nullptr; // disparu sans qu'on l'ait vu mourir (menu Debug) : le camp n'est pas nettoyé
			C.Foes.RemoveAt(i);
		}
		if (C.ToCome.Num() > 0 && bNear)
		{
			// la suite du camp, quand les modèles sont là, et jamais en même temps que des caisses
			if (Left == PerTick && !WestModels.ContainsByPredicate([](const TSharedPtr<FStreamableHandle>& H) { return H.IsValid() && !H->HasLoadCompleted(); }))
			{
				AddFoe(C);
				Left = 0;
			}
			continue;
		}
		if (C.Foes.Num() == 0 && C.ToCome.Num() == 0)
		{
			if (!C.bLost) CampCleared(P);
			WestCamps.RemoveAt(k);
		}
		else if (!bNear)
		{
			// loin derrière : il sera de nouveau au complet quand on reviendra
			for (const TWeakObjectPtr<AArcMonster>& F : C.Foes) if (F.IsValid()) F->Destroy();
			WestCamps.RemoveAt(k);
		}
	}
	for (int32 k = 0; k < int32(M.Camps.size()); ++k)
	{
		const ArcMap::FCamp& P = M.Camps[k];
		if (Away(P.P, At) > ArcOuest::LoadAt || WestCamps.ContainsByPredicate([k](const FArcWestCamp& C) { return C.Camp == k; }) || WestMemory(P.Quarter).Cleared.Contains(P.Id)) continue;
		if (P.Door && !WestMemory(P.Quarter).Broken.Contains(P.Door)) continue; // derrière une porte encore fermée : personne ne le verrait
		FArcWestCamp C;
		C.Camp = k;
		TArray<EArcMonsterKind>& Kinds = C.ToCome;
		for (int32 i = 0; i < P.Revolvers; ++i) Kinds.Add(EArcMonsterKind::BanditRevolver);
		for (int32 i = 0; i < P.Rifles; ++i) Kinds.Add(EArcMonsterKind::BanditFusil);
		for (int32 i = 0; i < P.Bombers; ++i) Kinds.Add(EArcMonsterKind::BanditDynamite);
		for (int32 i = 0; i < P.Bones; ++i) Kinds.Add(EArcMonsterKind::Squelette);
		C.Size = Kinds.Num();
		while (bAll && C.ToCome.Num() > 0) AddFoe(C);
		if (C.Size > 0) WestCamps.Add(MoveTemp(C));
		if (!bAll) break; // un camp à la fois
	}
}

void AArcGameMode::AddFoe(FArcWestCamp& C)
{
	const ArcMap::FCamp& P = AArcArena::Plan().Camps[C.Camp];
	const EArcMonsterKind Kind = C.ToCome.Pop();
	const FVector Round = FRotator(0.f, C.ToCome.Num() * 360.f / FMath::Max(1, C.Size), 0.f).Vector() * 190.f;
	FVector Spot = AArcArena::Safe(FVector(P.P.X, P.P.Y, 0.f) + Round, AArcMonster::Def(Kind).Radius);
	Spot.Z = AArcArena::FloorHeight(Spot);
	if (AArcMonster* F = AArcMonster::SpawnMonster(GetWorld(), Kind, Spot, HealthScale(), DamageScale(), ArcPack::EMood::Distrait)) C.Foes.Add(F);
	else C.bLost = true; // pas nettoyé pour autant
}

void AArcGameMode::NoteCrates()
{
	const ArcMap::FMap& M = AArcArena::Plan();
	for (auto It = WestCrates.CreateIterator(); It; ++It)
	{
		const AArcCasse* C = It.Value().Get(); // brisée, elle reste deux secondes : on la voit toujours passer
		if (C && !C->IsBroken()) continue;
		if (C)
		{
			const ArcMap::FStash& S = M.Stashes[It.Key()];
			WestMemory(S.Quarter).Broken.AddUnique(S.Id);
			bWestDirty = true;
		}
		It.RemoveCurrent();
	}
}

void AArcGameMode::OpenWestPassage(int32 Index)
{
	const ArcMap::FMap& M = AArcArena::Plan();
	if (!AArcArena::IsOuest() || Index < 0 || Index >= int32(M.Passages.size())) return;
	AArcArena::OpenPassage(GetWorld(), Index);
	if (M.Passages[Index].Kind == ArcMap::EPassage::Pont) WestMemory(M.Passages[Index].Quarter).Opened.AddUnique(M.Passages[Index].Id);
	KeepWest();
}

void AArcGameMode::StreamJails(const FVector& At, bool bLeave)
{
	const ArcMap::FMap& M = AArcArena::Plan();
	for (int32 i = 0; i < int32(M.Jails.size()); ++i)
	{
		const ArcMap::FJail& J = M.Jails[i];
		const float Far = Away(J.Gate, At);
		if (const TWeakObjectPtr<AArcPrison>* Have = WestJails.Find(i))
		{
			if (!bLeave && Far <= ArcOuest::DropAt) continue;
			if (Have->IsValid()) (*Have)->Destroy();
			WestJails.Remove(i);
		}
		else if (!bLeave && Far < ArcOuest::LoadAt) WestJails.Add(i, AArcPrison::Spawn(GetWorld(), i, WestMemory(J.Quarter).Opened.Contains(J.Id)));
	}
}

void AArcGameMode::StreamTraps(const FVector& At, bool bLeave)
{
	const ArcMap::FMap& M = AArcArena::Plan();
	for (int32 i = 0; i < int32(M.Cellars.size()); ++i)
	{
		const ArcMap::FCellar& C = M.Cellars[i];
		const float Far = Away(C.Trap, At);
		if (const TWeakObjectPtr<AArcTrappe>* Have = WestTraps.Find(i))
		{
			if (!bLeave && Far <= ArcOuest::DropAt) continue;
			if (Have->IsValid()) (*Have)->Destroy();
			WestTraps.Remove(i);
		}
		else if (!bLeave && Far < ArcOuest::LoadAt) WestTraps.Add(i, AArcTrappe::Spawn(GetWorld(), i, WestMemory(C.Quarter).Opened.Contains(C.Id)));
	}
}

void AArcGameMode::KeepTrap(int32 Index)
{
	const ArcMap::FMap& M = AArcArena::Plan();
	if (!AArcArena::IsOuest() || Index < 0 || Index >= int32(M.Cellars.size())) return;
	WestMemory(M.Cellars[Index].Quarter).Opened.AddUnique(M.Cellars[Index].Id);
	KeepWest();
}

void AArcGameMode::OpenJail(int32 Index)
{
	const ArcMap::FMap& M = AArcArena::Plan();
	if (!AArcArena::IsOuest() || Index < 0 || Index >= int32(M.Jails.size())) return;
	const ArcMap::FJail& J = M.Jails[Index];
	if (WestMemory(J.Quarter).Opened.Contains(J.Id)) return;
	WestMemory(J.Quarter).Opened.Add(J.Id);
	KeepWest();
	UArcRelicBag::PayAll(GetWorld(), CampCoins); // autant qu'au village
	if (UArcQuetes* Quests = UArcQuetes::Get(this)) Quests->Signal(TEXT("prisonniers_libres"));
	if (AArcGameState* G = GS())
	{
		G->MulticastCue(TEXT("coffre_fort_ouvre"), FVector(J.Gate.X, J.Gate.Y, J.Z + 120.f), 0.8f);
		G->MulticastAnnounce(TEXT("Les prisonniers sont libres"), TEXT(""), WestGold);
	}
}

void AArcGameMode::TakeTrail()
{
	AArcGameState* G = GS();
	if (!G || !AArcArena::IsOuest() || G->bPassage) return;
	NoteCrates();
	StoreRun(false); // le village et le train ne se sauvegardent pas : « Continuer » reprend ici, à l'église
	bByTrail = true;
	StartPassage();
}

void AArcGameMode::StreamDistils(const FVector& At, bool bLeave)
{
	const ArcMap::FMap& M = AArcArena::Plan();
	for (int32 i = 0; i < int32(M.Distils.size()); ++i)
	{
		const ArcMap::FDistil& D = M.Distils[i];
		const float Far = Away(D.P, At);
		if (const TWeakObjectPtr<AArcDistillerie>* Have = WestDistils.Find(i))
		{
			AArcDistillerie* Up = Have->Get();
			if (Up) for (int32 k = 0; k < ArcDistillerie::Sweets; ++k)
			{
				// un bonbon mangé ne revient pas
				if (!(Up->GetTaken() & 1 << k) || WestMemory(D.Quarter).Broken.Contains(D.Door + 1 + k)) continue;
				WestMemory(D.Quarter).Broken.Add(D.Door + 1 + k);
				bWestDirty = true;
			}
			if (Up && !bLeave && WestMemory(D.Quarter).Cleared.Contains(D.Camp)) Up->Free();
			if (Up && !bLeave && Far <= ArcOuest::DropAt) continue;
			if (Up) Up->Destroy();
			WestDistils.Remove(i);
		}
		else if (!bLeave && Far < ArcOuest::LoadAt)
		{
			const FArcSavedQuarter& Kept = WestMemory(D.Quarter);
			int32 Taken = 0;
			for (int32 k = 0; k < ArcDistillerie::Sweets; ++k) if (Kept.Broken.Contains(D.Door + 1 + k)) Taken |= 1 << k;
			WestDistils.Add(i, AArcDistillerie::Spawn(GetWorld(), i, Kept.Cleared.Contains(D.Camp), Taken));
		}
	}
}

void AArcGameMode::CampCleared(const ArcMap::FCamp& Camp)
{
	WestMemory(Camp.Quarter).Cleared.AddUnique(Camp.Id);
	bWestDirty = true;
	WestSaveAt = 0.0;
	UArcRelicBag::PayAll(GetWorld(), CampCoins);
	for (AArcHero* H : Heroes())
	{
		if (!H->IsDead()) H->Heal(H->GetMaxHealth() * CampHeal);
		// provisoire : en attendant les quêtes, chaque camp nettoyé rend un des sorts perdus dans l'entremonde
		if (const FString Back = H->WakeSpell(); !Back.IsEmpty() && GS()) GS()->MulticastAnnounce(Back, TEXT("Un de tes sorts te revient"), WestGold);
	}
	if (UArcQuetes* Quests = UArcQuetes::Get(this)) Quests->CampCleared(FString::Printf(TEXT("%s.%d"), ANSI_TO_TCHAR(AArcArena::Plan().Quarters[Camp.Quarter].Id), Camp.Id));
	const ArcMap::FMap& M = AArcArena::Plan();
	const bool bJail = std::any_of(M.Jails.begin(), M.Jails.end(), [&Camp](const ArcMap::FJail& J) { return J.Quarter == Camp.Quarter && J.Camp == Camp.Id; });
	if (AArcGameState* G = GS()) G->MulticastFeed(bJail ? TEXT("Ouvrez la cellule pour libérer les prisonniers") : Camp.Door ? TEXT("Le petit sorcier est libre ! Il a quelque chose pour vous") : TEXT("Camp nettoyé : ils ne reviendront pas"), WestGold);
}

void AArcGameMode::Hear(FName Talk)
{
	if (Heard.Contains(Talk)) return;
	Heard.Add(Talk);
	KeepWest();
}

void AArcGameMode::KeepWest()
{
	if (!AArcArena::IsOuest()) return; // ailleurs, ce sera écrit au prochain étage
	bWestDirty = true;
	WestSaveAt = 0.0;
}

bool AArcGameMode::IsCampCleared(const FString& Id) const
{
	FString Quarter, Number;
	if (!Id.Split(TEXT("."), &Quarter, &Number)) return false;
	const FArcSavedQuarter* Q = WestKept.FindByPredicate([&Quarter](const FArcSavedQuarter& E) { return E.Id == FName(*Quarter); });
	return Q && Q->Cleared.Contains(FCString::Atoi(*Number));
}

void AArcGameMode::ReopenCamp(const FString& Id)
{
	FString Quarter, Number;
	if (!Id.Split(TEXT("."), &Quarter, &Number)) return;
	if (FArcSavedQuarter* Q = WestKept.FindByPredicate([&Quarter](const FArcSavedQuarter& E) { return E.Id == FName(*Quarter); })) Q->Cleared.Remove(FCString::Atoi(*Number));
	KeepWest(); // il réapparaît de lui-même (StreamOuest)
}

AArcMonster* AArcGameMode::SpawnQuestFoe(EArcMonsterKind Kind, const FVector& At, bool bHunts)
{
	FVector Spot = AArcArena::Safe(At, AArcMonster::Def(Kind).Radius);
	Spot.Z = AArcArena::FloorHeight(Spot);
	if (AArcMonster::Def(Kind).bHover) Spot.Z += 200.f;
	return AArcMonster::SpawnMonster(GetWorld(), Kind, Spot, HealthScale(), DamageScale(), bHunts ? ArcPack::EMood::Chasse : ArcPack::EMood::Distrait);
}

void AArcGameMode::ForgetCamps()
{
	for (const FArcWestCamp& C : WestCamps) for (const TWeakObjectPtr<AArcMonster>& F : C.Foes) if (F.IsValid() && !F->IsDead()) F->Destroy();
	WestCamps.Reset();
	if (UArcQuetes* Quests = UArcQuetes::Get(this)) Quests->ForgetFoes();
}

void AArcGameMode::ClearOuest()
{
	if (WestQuarter == INDEX_NONE) return;
	NoteCrates(); // la dernière brisée aussi
	for (const TPair<int32, TWeakObjectPtr<AArcCasse>>& C : WestCrates) if (C.Value.IsValid()) C.Value->Destroy();
	WestCrates.Reset();
	ClearPate();
	if (WestBench.IsValid()) WestBench->Destroy();
	for (const TPair<int32, TWeakObjectPtr<AArcHabitant>>& F : WestFolks) if (F.Value.IsValid()) F.Value->Destroy();
	WestFolks.Reset();
	StreamDistils(FVector::ZeroVector, true);
	StreamJails(FVector::ZeroVector, true);
	StreamTraps(FVector::ZeroVector, true);
	ForgetCamps();
	if (UArcQuetes* Quests = UArcQuetes::Get(this)) Quests->Leave();
	WestModels.Reset();
	WestQuarter = INDEX_NONE;
}
