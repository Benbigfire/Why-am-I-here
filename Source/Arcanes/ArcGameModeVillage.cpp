// Le village western, avant l'attaque du train. On arrive au bout de la rue, une embuscade, puis on entre où l'on veut : le saloon,
// où tout le monde se bat à mains nues, le poste du shérif, et trois bâtiments facultatifs. Ces deux-là nettoyés, le train entre en
// gare ; un dernier guet-apens sur la place, et l'on embarque : GoToTrain. Les salles et les mesures sont dans ArcVillageCore.h.
#include "ArcGameMode.h"
#include "ArcAbilities.h"
#include "ArcArena.h"
#include "ArcBandits.h"
#include "ArcBalanceCore.h"
#include "ArcCoffreFort.h"
#include "ArcDynamite.h"
#include "ArcElements.h"
#include "ArcFuiteCore.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcJeuCore.h"
#include "ArcMapCore.h"
#include "ArcMenu.h"
#include "ArcMonster.h"
#include "ArcPickup.h"
#include "ArcRelics.h"
#include "ArcRules.h"
#include "ArcShop.h"
#include "ArcShopCore.h"
#include "ArcVillage.h"
#include "ArcVillageCore.h"
#include "ArcZone.h"
#include "EngineUtils.h"
#if __has_include("ArcCine.h")
#include "ArcCine.h"
#define ARC_VILLAGE_CINE 1
#else
#define ARC_VILLAGE_CINE 0
#endif
#if __has_include("ArcCasse.h")
#include "ArcCasse.h"
#define ARC_VILLAGE_CASSE 1
#else
#define ARC_VILLAGE_CASSE 0
#endif

namespace
{
	constexpr int32 ToTrain = -1;
	constexpr int32 CellCoins = 12;
	const FLinearColor VillageGold(1.f, 0.82f, 0.4f);

	/** Ennemis d'un combat, pour un héros seul ; More : en plus, par héros supplémentaire. */
	struct FVillageWave { int32 Revolvers, Rifles, Bombers, Bones, More; };
	constexpr FVillageWave Ambush{ 4, 1, 0, 0, 2 }, LastAmbush{ 4, 3, 1, 0, 3 };
	constexpr FVillageWave VillageRoomWaves[ArcMap::Rooms] = { Ambush, { 6, 3, 0, 0, 3 }, { 4, 2, 0, 0, 2 }, { 0, 0, 0, 9, 3 }, { 3, 1, 1, 0, 2 }, { 0, 0, 0, 0, 0 } };

	bool HasFight(int32 Room) { return Room > ArcVillage::Street && Room != ArcVillage::Store; }
	bool IsDone(const AArcGameState& G, int32 Room) { return (G.VillageDone & (1 << Room)) != 0; }

	/** Où il faut se tenir pour passer d'une salle à l'autre. */
	FVector DoorSpot(int32 Building, bool bInside)
	{
		const ArcMap::FMap& M = AArcArena::Plan();
		const ArcMap::FPt P = bInside ? ArcVillage::Threshold(M, Building) : M.Gates[Building - 1].Front;
		return FVector(P.X, P.Y, 0.f);
	}

#if ARC_VILLAGE_CINE
	/** Des plans du village à une scène de l'outil commun. */
	FArcScene ToScene(const FString& Id, const std::vector<ArcVillage::FShot>& Views)
	{
		FArcScene Scene;
		Scene.Id = FName(*Id);
		const auto V = [](const float* P) { return FVector(P[0], P[1], P[2]); };
		for (const ArcVillage::FShot& S : Views)
		{
			FArcShot& O = Scene.Shots.AddDefaulted_GetRef();
			O.Time = S.Time;
			O.From = V(S.From);
			O.To = V(S.To);
			O.LookFrom = V(S.LookFrom);
			O.LookTo = V(S.LookTo);
			O.FovFrom = S.Fov0;
			O.FovTo = S.Fov1;
			O.Glide = S.Glide;
		}
		return Scene;
	}
#endif
}

void AArcGameMode::GoToVillage()
{
	AArcGameState* G = GS();
	UWorld* W = GetWorld();
	if (!G) return;
	for (AArcHero* Each : Heroes()) if (Each->NeedsClassChoice()) Each->SetClass(ArcData::Classes()[AArcHero::FreeClass(W, FMath::RandRange(0, ArcData::Classes().Num() - 1), Each)].Id);
	if (G->Floor < ArcMap::TrainFloor) TrainReturn = G->Floor;
	else if (AArcArena::IsVillage()) G->MapSeed = int32(FPlatformTime::Cycles() & 0xFFFFFF); // on y était déjà : un autre village
	VillageTo = VillageDoor = 0;
	bVillageLeft = true;
	bVillageLevel = false;
	VillageHold = 0.f;
	G->VillageDone = 0;
	G->VillageFree = 0;
	G->VillageScene = ArcVillage::SceneNone;
	G->VillageRisen = 0;
	ScenesShown = 0;
	BeerAt = 0.0;
	G->VillageStep = ArcVillage::StepArrive;
	G->Round = FMath::Max(G->Round, 5); // comme au train : la force des bandits suit la manche où l'on était
	GoToFloor(ArcMap::VillageFloor);
	DoorEnd = 0.0;
	NextPhase = Arc::Now(this) + 8.0;
	G->PhaseEnd = NextPhase;
	Vault = AArcCoffreFort::SpawnBank(W);
	FillVillage();
	ArriveAt = Arc::Now(this) + 0.7; // le temps que l'image arrive
	G->VillageFlee = 0.0;
}

void AArcGameMode::StartVillageArrival()
{
	ArriveAt = 0.0;
	if (AArcGameState* G = GS()) G->VillageFlee = Arc::Now(this);
	TWeakObjectPtr<AArcGameMode> Me(this);
	const auto Ready = [Me](bool bSkipped)
	{
		AArcGameState* State = Me.IsValid() ? Me->GS() : nullptr;
		if (!State || !AArcArena::IsVillage() || State->VillageStep != ArcVillage::StepArrive) return;
		Me->NextPhase = Arc::Now(Me.Get()) + 4.0; // un instant de calme, seuls dans la rue, avant l'embuscade
		State->PhaseEnd = Me->NextPhase;
		State->MulticastAnnounce(AArcArena::FloorName(State->Floor), TEXT("Le train part de la gare, au bout de la rue"), AArcArena::Theme(State->Floor).Flame);
	};
#if ARC_VILLAGE_CINE
	const std::vector<ArcVillage::FShot> Views = ArcFuite::Shots(AArcArena::Plan());
	FArcScene Scene = ToScene(TEXT("village_arrivee"), Views);
	FArcSceneText& Line = Scene.Texts.AddDefaulted_GetRef();
	Line.At = ArcFuite::CryAt + ArcFuite::CrySay;
	Line.Time = 2.3f;
	Line.Big = UTF8_TO_TCHAR(ArcFuite::Cry);
	float Long = 0.f;
	for (const ArcVillage::FShot& S : Views) Long += S.Time;
	NextPhase = Arc::Now(this) + Long + 6.0; // ne sert que si la fin de la scène se perd
	if (AArcGameState* G = GS()) G->PhaseEnd = 0.0;
	AArcCine::Play(GetWorld(), Scene, Ready);
#else
	Ready(false);
#endif
}

void AArcGameMode::FillVillage()
{
#if ARC_VILLAGE_CASSE
	// Caisses et tonneaux contre les murs, jamais devant une porte. Les salles valent ce que vaut une salle du donjon.
	const ArcMap::FMap& M = AArcArena::Plan();
	const int32 Counts[ArcMap::Rooms] = { 9, 3, 3, 3, 3, 2 };
	for (int32 Room = 0; Room < ArcMap::Rooms; ++Room)
	{
		const ArcMap::FRect& B = M.Box[Room];
		TArray<FVector> Put;
		for (int32 Try = 0; Try < 600 && Put.Num() < Counts[Room]; ++Try)
		{
			const FVector P(FMath::FRandRange(B.X0 + 60.f, B.X1 - 60.f), FMath::FRandRange(B.Y0 + 60.f, B.Y1 - 60.f), 0.f);
			const float X = float(P.X), Y = float(P.Y);
			if (M.RoomAt(X, Y) != Room || !M.Free(X, Y, 60.f) || M.Free(X, Y, 190.f)) continue; // la place d'une caisse, mais contre quelque chose
			bool bClear = FVector::Dist2D(P, AArcArena::HeroSpawn(0, Room)) > 420.f && FVector::Dist2D(P, FVector(ArcVillage::BoardX, ArcVillage::BoardY, 0.f)) > 600.f;
			for (int32 k = 1; k < ArcMap::Rooms && bClear; ++k) bClear = FVector::Dist2D(P, DoorSpot(k, Room > 0)) > 380.f;
			for (const FVector& O : Put) bClear &= FVector::Dist2D(P, O) > 260.f;
			if (!bClear) continue;
			Put.Add(P);
			AArcCasse::Spawn(GetWorld(), P, FMath::FRandRange(150.f, 210.f), FMath::RandBool() ? EArcCasse::Caisse : EArcCasse::Tonneau, 2);
		}
	}
#endif
}

void AArcGameMode::UpdateVillage(float DeltaSeconds)
{
	using namespace ArcVillage;
	AArcGameState* G = GS();
	const double T = Arc::Now(this);
	if (T >= NextPhase && UArcMenu::IsTestRun()) // essais automatiques : personne ne va à la porte
	{
		SkipVillage();
		return;
	}
	if (UpdateVillageScene()) return;
	if (G->VillageStep == StepArrive)
	{
		if (ArriveAt > 0.0)
		{
			if (T >= ArriveAt) StartVillageArrival();
			return;
		}
		if (T >= NextPhase) StartVillageFight();
		return;
	}

	TArray<FVector> Alive;
	for (AArcHero* H : Heroes())
	{
		if (H->IsDead()) H->Revive(ReturnPoint(H->PlayerSlot, H));
		else Alive.Add(H->GetActorLocation());
	}
	if (Alive.Num() == 0) return;
	auto Near = [&Alive](const FVector& Spot, float Reach) { int32 N = 0; for (const FVector& P : Alive) if (FVector::Dist2D(P, Spot) < Reach) ++N; return N; };

	const bool bInside = G->Room != Street;
	if (!bInside && G->VillageStep == StepTrain && Alive.ContainsByPredicate([](const FVector& P) { return P.X > AmbushX; }))
	{
		StartVillageFight();
		return;
	}
	// on vient de passer cette porte : il faut d'abord s'en éloigner, sinon on repartirait aussitôt
	if (!bVillageLeft && Near(DoorSpot(VillageDoor, bInside), DoorReach + 40.f) == 0) bVillageLeft = true;

	int32 To = Street, There = 0;
	bool bBoard = false;
	if (bInside)
	{
		if (bVillageLeft) There = Near(DoorSpot(G->Room, true), DoorReach);
	}
	else
	{
		for (int32 k = 1; k < ArcMap::Rooms; ++k)
		{
			if (k == VillageDoor && !bVillageLeft) continue;
			const int32 N = Near(DoorSpot(k, false), DoorReach);
			if (N > There) { There = N; To = k; }
		}
		if (There == 0 && G->VillageStep == StepBoard)
		{
			for (const FVector& P : Alive) There += AArcArena::AtExit(P) ? 1 : 0;
			bBoard = There > 0;
			To = ToTrain;
		}
	}
	G->OpenGate = bInside ? G->Room - 1 : There > 0 && !bBoard ? To - 1 : -1;
	G->OnStairs = uint8(There);
	G->NeededOnStairs = uint8(Alive.Num());
	if (There == 0) { DoorEnd = 0.0; VillageHold = 0.f; }
	else if (DoorEnd <= 0.0 && There < Alive.Num()) DoorEnd = T + 20.0; // les retardataires passent avec les autres
	G->PhaseEnd = There < Alive.Num() ? DoorEnd : 0.0;
	VillageHold = There >= Alive.Num() ? VillageHold + DeltaSeconds : 0.f;
	if (VillageHold >= DoorHold || (DoorEnd > 0.0 && T >= DoorEnd)) CrossVillage(To);
}

void AArcGameMode::CrossVillage(int32 To)
{
	VillageTo = To;
	VillageHold = 0.f;
	DoorEnd = 0.0;
	StartPassage();
	if (To == ToTrain) if (AArcGameState* G = GS()) G->MulticastCue(TEXT("train_sifflet"), FVector(ArcVillage::RailX, 0.f, 200.f));
}

void AArcGameMode::UpdateVillagePassage()
{
	AArcGameState* G = GS();
	UWorld* W = GetWorld();
	const double T = Arc::Now(this);
	if (!bCrossed)
	{
		if (T < PassageAt) return;
		if (VillageTo == ToTrain)
		{
			GoToTrain(); // l'image est noire : on se retrouve à bord
			return;
		}
		bCrossed = true;
		PassageAt = T + 0.3;
		const int32 From = G->Room;
		VillageDoor = VillageTo > 0 ? VillageTo : From;
		bVillageLeft = false;
		G->Room = VillageTo;
		G->VillageScene = ArcVillage::SceneNone;
		G->VillageRisen = 0;
		BeerAt = 0.0;
		G->OpenGate = -1;
		G->OnStairs = 0;
		AArcArena::LockRoom(G->Room);
		for (TActorIterator<AArcZone> It(W); It; ++It) It->Destroy();
		if (AArcElements* El = AArcElements::Get(W)) El->ClearAll();
		for (TActorIterator<AArcDynamite> It(W); It; ++It) It->Destroy();
		// on ressort exactement devant la porte par où l'on est entré, dos à la façade, un pas dans la rue : collé au mur, on serait au bord de l'image
		const bool bOut = G->Room == ArcVillage::Street;
		const float Side = ArcVillage::SideOf(AArcArena::Plan(), VillageDoor);
		const FVector Out = DoorSpot(VillageDoor, false);
		for (AArcHero* H : Heroes())
		{
			if (H->IsDead()) continue;
			const FVector At = bOut ? Out + FVector((H->PlayerSlot - 1.5f) * 100.f, -Side * 180.f, 150.f) : AArcArena::HeroSpawn(H->PlayerSlot, G->Room);
			H->TeleportTo(At, FRotator(0.f, (bOut ? -90.f : 90.f) * Side, 0.f));
			H->ClientResetMove();
		}
		if (bOut && bVillageLevel) for (AArcHero* H : Heroes()) H->ServerLevelUp(); // le jeu s'arrête ici, jusqu'au dernier choix
		if (bOut) bVillageLevel = false;
		return;
	}
	if (T < PassageAt) return;
	for (AArcHero* H : Heroes())
	{
		if (!H->IsChoosing()) continue;
		if (T < PassageAt + 6.0) return;
		H->ChooseForMe(); // un robot d'essai, comme à la tour (UpdatePassage)
	}
	G->bPassage = false;
	ArriveInVillage();
}

void AArcGameMode::ArriveInVillage()
{
	using namespace ArcVillage;
	AArcGameState* G = GS();
	const double T = Arc::Now(this);
	bWaitingNext = true;
	G->Phase = EArcPhase::Intermission;
	G->PhaseEnd = 0.0;
	NextPhase = T + 12.0; // essais automatiques seulement
	if (HasFight(G->Room) && !IsDone(*G, G->Room))
	{
		if (!StartVillageScene()) StartVillageFight();
		return;
	}
	if (G->Room == Store)
	{
		G->VillageDone |= uint8(1 << Store);
		if (!AArcShop::Find(GetWorld())) AArcShop::Open(GetWorld());
		G->MulticastAnnounce(UArcVillage::RoomName(Store), TEXT("Faites vos achats, puis ressortez par la porte"), VillageGold);
		return;
	}
	if (G->Room == Street && G->VillageStep == StepFree && (G->VillageDone & Needed) == Needed)
	{
		G->VillageStep = StepTrain;
		G->MulticastCue(TEXT("train_sifflet"), FVector(RailX, -1500.f, 200.f));
		G->MulticastAnnounce(TEXT("Le train entre en gare"), TEXT("Rejoignez le quai, au bout de la rue"), VillageGold);
	}
}

void AArcGameMode::StartVillageFight()
{
	using namespace ArcVillage;
	AArcGameState* G = GS();
	const bool bLast = G->Room == Street && G->VillageStep >= StepTrain;
	const FVillageWave& V = bLast ? LastAmbush : VillageRoomWaves[FMath::Clamp(G->Room, 0, ArcMap::Rooms - 1)];
	bWaitingNext = false;
	G->VillageScene = SceneNone;
	BeerAt = 0.0;
	G->Phase = EArcPhase::Fight;
	G->PhaseEnd = 0.0;
	G->OpenGate = -1;
	G->OnStairs = 0;
	const int32 More = V.More * (FMath::Max(1, NumHeroes(false)) - 1);
	Queue.Reset();
	if (V.Bones > 0) for (int32 i = 0; i < V.Bones + More; ++i) Queue.Add(EArcMonsterKind::Squelette);
	else
	{
		for (int32 i = 0; i < V.Revolvers + More - More / 3; ++i) Queue.Add(EArcMonsterKind::BanditRevolver);
		for (int32 i = 0; i < V.Rifles + More / 3; ++i) Queue.Add(EArcMonsterKind::BanditFusil);
		for (int32 i = Queue.Num() - 1; i > 0; --i) Queue.Swap(i, FMath::RandRange(0, i));
		for (int32 i = 0; i < V.Bombers; ++i) Queue.Insert(EArcMonsterKind::BanditDynamite, FMath::Max(0, Queue.Num() - 2)); // la file se vide par la fin : il arrive tôt
	}
	// chacun de ceux qu'on a surpris a son ennemi, même si la vague en compte moins
	int32 Seats = 0;
	for (const ArcMap::FActor& A : AArcArena::Plan().Cast) if (A.Room == G->Room && A.Foe >= 0) ++Seats;
	while (Queue.Num() < Seats) Queue.Insert(EArcMonsterKind::BanditRevolver, 0);
	RoomFoes = Queue.Num();
	SpawnCd = Seats > 0 ? 0.f : G->Room == Street ? 0.3f : 1.1f; // le temps de voir où l'on est entré
	bWantLurker = false;
	ChampionsLeft = 0;
	VillageBomberCd = 6.f;
	const TCHAR* Title = UArcVillage::RoomName(G->Room);
	const TCHAR* Sub = TEXT("");
	switch (G->Room)
	{
	case Saloon: Title = TEXT("Bagarre au saloon !"); Sub = TEXT("Les armes restent à l'entrée : tout le monde aux poings"); break;
	case Sheriff: Sub = TEXT("Les bandits ont pris sa place"); break;
	case Coffins: Sub = TEXT("Les clients ne sont pas tout à fait morts"); break;
	case Bank: Title = TEXT("Un hold-up !"); Sub = TEXT("Renvoyez leur dynamite sur la grande porte ronde"); break;
	default: Title = bLast ? TEXT("Ils vous attendaient") : TEXT("Embuscade !"); Sub = bLast ? TEXT("Dégagez le quai avant d'embarquer") : TEXT("Des bandits sortent des ruelles"); break;
	}
	G->MulticastAnnounce(Title, Sub, FLinearColor(1.f, 0.62f, 0.35f));
}

int32 AArcGameMode::UpdateBank(float DeltaSeconds)
{
	AArcGameState* G = GS();
	if (G->Room != ArcVillage::Bank || !Vault) return 0;
	if (Vault->IsOpen())
	{
		if (!G->bTreasureFound)
		{
			G->bTreasureFound = true;
			G->MulticastAnnounce(TEXT("La chambre forte est ouverte !"), TEXT("Plus que les bandits"), FLinearColor(1.f, 0.85f, 0.3f));
		}
		return 0;
	}
	bool bBomber = Queue.Contains(EArcMonsterKind::BanditDynamite);
	for (TActorIterator<AArcMonster> It(GetWorld()); It && !bBomber; ++It) bBomber = !It->IsDead() && !It->IsServant() && It->Kind == EArcMonsterKind::BanditDynamite;
	VillageBomberCd = bBomber ? 4.f : VillageBomberCd - DeltaSeconds;
	if (VillageBomberCd <= 0.f)
	{
		VillageBomberCd = 4.f;
		Queue.Add(EArcMonsterKind::BanditDynamite);
		SpawnCd = 0.f;
	}
	return bBomber ? 0 : 1; // celui qui va venir compte déjà : le combat ne finit pas sans lui
}

void AArcGameMode::EndVillageFight()
{
	using namespace ArcVillage;
	AArcGameState* G = GS();
	const double T = Arc::Now(this);
	bWaitingNext = true;
	G->Phase = EArcPhase::Intermission;
	G->PhaseEnd = 0.0;
	NextPhase = T + 12.0; // essais automatiques seulement
	DoorEnd = 0.0;
	VillageHold = 0.f;
	UArcRelicBag::PayAll(GetWorld(), ArcShop::CoinRound);
	for (AArcHero* H : Heroes())
	{
		if (H->IsDead())
		{
			H->Revive(ReturnPoint(H->PlayerSlot, H));
			RespawnAt.Remove(H->GetController());
		}
		else H->Heal(H->GetMaxHealth() * ArcJeu::RoomHeal);
	}
	if (G->Room == Street)
	{
		const bool bLast = G->VillageStep >= StepTrain;
		G->VillageStep = bLast ? StepBoard : StepFree;
		bVillageLeft = true;
		if (bLast) G->MulticastPillar(FVector(BoardX, BoardY, 0.f), 200.f, VillageGold);
		G->MulticastAnnounce(bLast ? TEXT("En voiture !") : TEXT("La rue est à vous"), bLast ? TEXT("Montez tous dans le train, au milieu du quai") : TEXT("Arrêtez-vous devant une porte pour entrer"), VillageGold);
		return;
	}
	G->VillageDone |= uint8(1 << G->Room);
	bVillageLevel = true;
	bVillageLeft = false;
	VillageDoor = G->Room;
	const int32 N = FMath::Max(1, NumHeroes(false)) * ArcJeu::RoomItems;
	for (int32 i = 0; i < N; ++i) DropRandomItem(AArcArena::Safe(AArcArena::LootCenter(G->Room) + FRotator(0.f, i * 360.f / N, 0.f).Vector() * (N > 1 ? 130.f : 0.f), 50.f), false);
	G->MulticastPillar(DoorSpot(G->Room, true), 90.f, VillageGold);
	const bool bAll = (G->VillageDone & Needed) == Needed;
	G->MulticastAnnounce(G->Room == Saloon ? TEXT("Dernier debout au saloon") : G->Room == Sheriff ? TEXT("Le poste est repris") : G->Room == Bank ? TEXT("Le hold-up est fini") : TEXT("Cette fois, ils se reposent"),
		G->Room == Sheriff ? TEXT("Ouvrez les cellules pour libérer les prisonniers") : G->Room == Bank ? (bAll && G->VillageStep == StepFree ? TEXT("Videz la chambre forte : on entend déjà le train au loin") : TEXT("Les coffres vous attendent dans la chambre forte")) : bAll && G->VillageStep == StepFree ? TEXT("On entend le train au loin : ressortez par la porte") : TEXT("Ramassez le butin, puis ressortez par la porte"), VillageGold);
}

bool AArcGameMode::StartVillageScene()
{
	using namespace ArcVillage;
	AArcGameState* G = GS();
	const std::vector<FShot> Views = ArcVillage::Shots(AArcArena::Plan(), G->Room);
	if (Views.empty()) return false;
	const double T = Arc::Now(this);
	const uint8 Bit = uint8(1 << G->Room);
	G->VillageScene = SceneShow;
	G->VillageRisen = 0;
	bVillageLeft = false;
	VillageDoor = G->Room;
	float Long = 0.f;
	for (const FShot& S : Views) Long += S.Time;
	const bool bAgain = (ScenesShown & Bit) != 0; // ressorti du saloon sans se battre : ils se taisent dès qu'on revient
	ScenesShown |= Bit;
	SceneSeenAt = T + (bAgain ? 0.5 : double(SeenAt(G->Room)));
	SceneEnd = T + (bAgain ? 0.6 : double(Long));
#if ARC_VILLAGE_CINE
	if (bAgain || UArcMenu::IsTestRun()) return true;
	const FArcScene Scene = ToScene(FString::Printf(TEXT("village_%d"), G->Room), Views);
	TWeakObjectPtr<AArcGameMode> Me(this);
	SceneEnd = T + Long + 4.0; // la fin vient de la cinématique ; ceci ne sert que si elle se perd
	AArcCine::Play(GetWorld(), Scene, [Me](bool bSkipped) { if (Me.IsValid()) Me->SceneEnd = 0.0; }); // passée ou finie : on reprend la main tout de suite
#endif
	return true;
}

void AArcGameMode::NoticeHeroes()
{
	AArcGameState* G = GS();
	if (G->VillageScene != ArcVillage::SceneShow) return;
	G->VillageScene = ArcVillage::SceneStare;
	const FVector At = DoorSpot(G->Room, true) + FVector(0.f, 0.f, 140.f);
	G->MulticastCue(G->Room == ArcVillage::Saloon ? FName(TEXT("saloon_porte")) : FName(TEXT("bandit_surpris")), At);
}

bool AArcGameMode::UpdateVillageScene()
{
	using namespace ArcVillage;
	AArcGameState* G = GS();
	if (G->VillageScene == SceneNone) return false;
	const double T = Arc::Now(this);
	if (T >= SceneSeenAt || T >= SceneEnd) NoticeHeroes();
	if (SceneEnd > 0.0 && T < SceneEnd) return true;
	if (G->Room != Saloon)
	{
		StartVillageFight();
		return true;
	}
	if (SceneEnd > -1.0)
	{
		SceneEnd = -1.0; // une seule fois : on a la main, et tout le monde nous regarde
		G->MulticastAnnounce(TEXT("Silence de mort"), TEXT("Allez demander une bière au comptoir, et ne bousculez personne"), VillageGold);
	}
	if (BeerAt > 0.0)
	{
		if (T >= BeerAt) StartBrawl(BeerHero.Get());
		return true;
	}
	// une erreur suffit : un coup dans le vide, ou quelqu'un qu'on bouscule
	const std::vector<ArcMap::FActor>& Folk = AArcArena::Plan().Cast;
	for (AArcHero* H : Heroes())
	{
		if (H->IsDead()) continue;
		bool bRude = H->IsCasting();
		for (const ArcMap::FActor& A : Folk)
		{
			if (bRude) break;
			bRude = A.Room == Saloon && H->GetVelocity().Size2D() > 30.0 && FVector::Dist2D(H->GetActorLocation(), FVector(A.P.X, A.P.Y, 0.f)) < BumpReach;
		}
		if (!bRude) continue;
		StartBrawl(H);
		return true;
	}
	return false; // on se promène, et l'on peut encore ressortir
}

void AArcGameMode::OrderBeer(AArcHero* Who)
{
	AArcGameState* G = GS();
	if (!G || !Who || BeerAt > 0.0 || G->Room != ArcVillage::Saloon || G->VillageScene != ArcVillage::SceneStare) return;
	BeerHero = Who;
	BeerAt = Arc::Now(this) + 1.6;
	G->MulticastFeed(TEXT("Le barman : « Une bière, une. »"), VillageGold);
	G->MulticastCue(TEXT("saloon_verre"), Who->GetActorLocation());
}

void AArcGameMode::StartBrawl(AArcHero* Who)
{
	AArcGameState* G = GS();
	if (!G || !AArcArena::IsVillage() || G->Room != ArcVillage::Saloon || G->Phase == EArcPhase::Fight || G->VillageScene == ArcVillage::SceneNone) return;
	const bool bBeer = BeerAt > 0.0;
	StartVillageFight();
	G->MulticastFeed(bBeer ? TEXT("« Hé ! T'as renversé ma bière ! »") : TEXT("« Hé ! Tu cherches la bagarre ? »"), FLinearColor(1.f, 0.62f, 0.35f));
	G->MulticastCue(TEXT("bandit_parole"), Who ? Who->GetActorLocation() : DoorSpot(G->Room, true));
}

int32 AArcGameMode::RiseFromCast(int32& Alive)
{
	AArcGameState* G = GS();
	if (!G || G->Phase != EArcPhase::Fight) return 0;
	const std::vector<ArcMap::FActor>& Folk = AArcArena::Plan().Cast;
	const int32 Most = ArcJeu::MaxAlive(G->Round, NumHeroes(false));
	int32 Kept = 0;
	for (int32 i = 0; i < int32(Folk.size()) && i < 31; ++i)
	{
		const ArcMap::FActor& A = Folk[i];
		if (A.Room != G->Room || A.Foe < 0 || (G->VillageRisen & (1 << i)) != 0) continue;
		const FVector At(A.P.X, A.P.Y, 0.f);
		bool bWait = Alive >= Most || Queue.Num() == 0;
		if (!bWait && A.Act == ArcMap::EAct::Dort)
		{
			// il dort pour de bon : il faut passer tout près, ou avoir battu tous les autres
			bWait = Alive > 0 || Queue.Num() > 1;
			for (const AArcHero* H : Heroes()) if (!H->IsDead() && FVector::Dist2D(H->GetActorLocation(), At) < 260.0) bWait = false;
		}
		if (bWait) { ++Kept; continue; }
		const EArcMonsterKind K = A.Foe == 2 ? EArcMonsterKind::BanditDynamite : A.Foe == 1 ? EArcMonsterKind::BanditFusil : EArcMonsterKind::BanditRevolver;
		const int32 Same = Queue.Find(K);
		Queue.RemoveAt(Same != INDEX_NONE ? Same : Queue.Num() - 1);
		G->VillageRisen |= 1 << i;
		AArcBandit* Up = AArcBandit::SpawnFromCast(GetWorld(), K, AArcArena::Safe(At, AArcMonster::Def(K).Radius + 5.f), A.Yaw, FName(ANSI_TO_TCHAR(A.Model)), HealthScale(), DamageScale());
		if (Up && A.Act == ArcMap::EAct::Soul) Up->SetDrunk(-1.f); // il buvait au bar : il rate ses coups, et lance des bouteilles
		++Alive;
	}
	return Kept;
}

void AArcGameMode::OpenCell(int32 Cell)
{
	using namespace ArcVillage;
	AArcGameState* G = GS();
	if (!G || Cell < 0 || Cell >= Cells || (G->VillageFree & (1 << Cell)) != 0) return;
	G->VillageFree |= uint8(1 << Cell);
	G->MulticastCue(TEXT("coffre_fort_ouvre"), UArcVillage::CellSpot(Cell) + FVector(0.f, 0.f, 120.f), 0.8f);
	UArcRelicBag::PayAll(GetWorld(), CellCoins); // ce qu'ils avaient caché dans leurs bottes
	const bool bAll = G->VillageFree == (1 << Cells) - 1;
	const bool bTrain = (G->VillageDone & Needed) == Needed && G->VillageStep == StepFree;
	G->MulticastAnnounce(Cell == 0 ? TEXT("Le shérif est libre") : TEXT("L'adjoint et le mineur sont libres"),
		!bAll ? TEXT("Il reste une cellule à ouvrir") : bTrain ? TEXT("On entend le train au loin : ressortez par la porte") : TEXT("Ressortez par la porte quand vous voulez"), VillageGold);
}

void AArcGameMode::SkipVillage()
{
	using namespace ArcVillage;
	AArcGameState* G = GS();
	if (G->bPassage) return;
	if (G->Phase == EArcPhase::Fight)
	{
		Queue.Reset();
		if (G->Room == Bank && Vault) Vault->OpenNow();
		EndVillageFight();
		return;
	}
	if (G->VillageScene != SceneNone)
	{
		StartVillageFight();
		return;
	}
	if (G->Room != Street)
	{
		if (G->Room == Sheriff) for (int32 k = 0; k < Cells; ++k) OpenCell(k);
		CrossVillage(Street);
		return;
	}
	if (G->VillageStep == StepArrive || G->VillageStep == StepTrain) { StartVillageFight(); return; }
	if (G->VillageStep == StepBoard) { CrossVillage(ToTrain); return; }
	// tout visiter, le shérif en dernier : c'est lui qui fait venir le train
	for (const int32 Room : { int32(Saloon), int32(Store), int32(Bank), int32(Coffins), int32(Sheriff) })
	{
		if (IsDone(*G, Room)) continue;
		CrossVillage(Room);
		return;
	}
}

TArray<FVector> AArcGameMode::CoffinSpawns() const
{
	TArray<FVector> Out;
	for (int32 k = 0; k < 6; ++k)
	{
		const ArcMap::FPt P = ArcVillage::CoffinSpot(AArcArena::Plan(), k);
		Out.Add(FVector(P.X, P.Y, 0.f));
	}
	return Out;
}
