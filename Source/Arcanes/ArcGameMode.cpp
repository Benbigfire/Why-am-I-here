#include "ArcGameMode.h"
#include "ArcVoie.h"
#include "ArcDeblocage.h"
#include "ArcCine.h"
#include "ArcBossCine.h"
#include "ArcTrainCineCore.h"
#include "ArcJeuCore.h"
#include "ArcGameState.h"
#include "ArcQuetes.h"
#include "ArcForge.h"
#include "ArcSac.h"
#include "ArcTable.h"
#include "ArcSage.h"
#include "ArcTelephone.h"
#include "ArcPlayerState.h"
#include "ArcHero.h"
#include "ArcNecro.h"
#include "ArcHUD.h"
#include "ArcMenu.h"
#include "ArcCouch.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "ArcPlayerController.h"
#include "ArcArena.h"
#include "ArcMapCore.h"
#include "ArcTrain.h"
#include "ArcTrainCore.h"
#include "ArcBonbon.h"
#include "ArcEntremonde.h"
#include "ArcOuest.h"
#include "ArcOuestCore.h"
#include "ArcVillageCore.h"
#include "ArcBandits.h"
#include "ArcChariot.h"
#include "ArcCasse.h"
#include "ArcDynamite.h"
#include "ArcCoffreFort.h"
#include "ArcBosses.h"
#include "ArcMicacael.h"
#include "ArcForgeron.h"
#include "ArcPeintre.h"
#include "ArcChampion.h"
#include "ArcPickup.h"
#include "ArcRules.h"
#include "ArcSave.h"
#include "ArcShop.h"
#include "ArcShopCore.h"
#include "ArcZone.h"
#include "ArcElements.h"
#include "ArcWater.h"
#include "ArcStatusComponent.h"
#include "ArcAbilities.h"
#include "ArcStairs.h"
#include "ArcSound.h"
#include "ArcIntro.h"
#include "GameFramework/WorldSettings.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"

namespace
{
	using ArcBalance::RoundsPerFloor;
}

AArcGameMode::AArcGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true; // pour surveiller la pause de choix
	PrimaryActorTick.TickInterval = 0.25f;
	DefaultPawnClass = AArcHero::StaticClass();
	PlayerControllerClass = AArcPlayerController::StaticClass();
	HUDClass = AArcHUD::StaticClass();
	GameStateClass = AArcGameState::StaticClass();
	PlayerStateClass = AArcPlayerState::StaticClass();
	bStartPlayersAsSpectators = false;
}

AArcGameState* AArcGameMode::GS() const
{
	return GetGameState<AArcGameState>();
}

/** Secondes avant la première salle, une fois le héros choisi : Benjamin veut 7 à 10 s, 20 c'était beaucoup trop. */
static constexpr double FirstRoomWait = 8.0;

void AArcGameMode::StartPlay()
{
	Super::StartPlay();
	NextPhase = Arc::Now(this) + FirstRoomWait; // ne court qu'après la cinématique et le choix du héros (voir Tick)
	bWaitingNext = true;
	if (AArcGameState* G = GS())
	{
		G->Phase = EArcPhase::Intermission;
		G->PhaseEnd = NextPhase;
	}
	RefreshOil();
	SpawnTreasure();
	bSavePending = true;
}

void AArcGameMode::PostLogin(APlayerController* NewPlayer)
{
	// « Joueur 1 » plutôt que le nom du PC suivi d'un code, seul comme à plusieurs : le premier numéro libre
	if (NewPlayer && GameState)
	{
		FString Name;
		int32 Number = 0;
		do Name = FString::Printf(TEXT("Joueur %d"), ++Number);
		while (GameState->PlayerArray.ContainsByPredicate([&Name](const APlayerState* P) { return P && P->GetPlayerName() == Name; }));
		ChangeName(NewPlayer, Name, false);
	}
	Super::PostLogin(NewPlayer);
	if (AArcGameState* G = GS())
	{
		const FString Name = NewPlayer && NewPlayer->PlayerState ? NewPlayer->PlayerState->GetPlayerName() : TEXT("Un héros");
		G->MulticastFeed(FString::Printf(TEXT("%s rejoint la partie"), *Name), FLinearColor(0.6f, 0.85f, 1.f));
	}
}

void AArcGameMode::RestartPlayer(AController* NewPlayer)
{
	if (!NewPlayer) return;
	// première place libre : un joueur peut partir et un autre prendre sa couleur
	TArray<AArcHero*> Others = Heroes();
	Others.Remove(Cast<AArcHero>(NewPlayer->GetPawn()));
	int32 Slot = 0;
	while (Slot < 3 && Others.ContainsByPredicate([Slot](const AArcHero* H) { return H->PlayerSlot == Slot; })) ++Slot;
	RestartPlayerAtTransform(NewPlayer, FTransform(ReturnPoint(Slot, nullptr)));
	if (AArcHero* H = Cast<AArcHero>(NewPlayer->GetPawn()))
	{
		H->SetPlayerSlot(uint8(Slot));
	}
}

FVector AArcGameMode::ReturnPoint(int32 Slot, const AArcHero* Self) const
{
	const FVector Home = AArcArena::IsOuest() ? WestHome(Slot) : AArcArena::HeroSpawn(Slot, GS() ? GS()->Room : 0);
	const UArcCouch* Couch = UArcCouch::Get(this);
	if (!AArcArena::IsTrain() && !AArcArena::IsVillage() && !AArcArena::IsOuest() && (!Couch || !Couch->IsActive())) return Home; // le train et la rue sont longs : on y revient toujours près d'un allié
	for (const AArcHero* H : Heroes())
	{
		if (H == Self || H->IsDead()) continue;
		const FVector L = H->GetActorLocation();
		FCollisionQueryParams Q(SCENE_QUERY_STAT(ArcReturn), false, H);
		for (int32 i = 0; i < 8; ++i)
		{
			const FVector P = L + FRotator(0.f, i * 45.f + Slot * 90.f, 0.f).Vector() * 170.f;
			if (GetWorld()->LineTraceTestByObjectType(L, P, FCollisionObjectQueryParams(ECC_WorldStatic), Q)) continue;
			if (FMath::Abs(ArcRules::FloorZ(GetWorld(), P) - H->GetFeetZ()) > 60.f) continue;
			return P + FVector(0, 0, 10.f);
		}
		return L + FVector(0, 0, 10.f);
	}
	return Home;
}

// ------------------------------------------------------------------------------------------------

namespace
{
	// Le train est plus dur que la tour par la force des bandits et leur rythme d'arrivée, pas par leur nombre à la fois.
	constexpr float TrainLife = 1.2f, TrainHurt = 1.2f, TrainRise = 0.06f; // au départ, puis de plus à chaque vague
	constexpr float TrainRenew = 2.2f; // secondes entre deux arrivées (3 dans la tour)
	constexpr int32 TrainWaves = 6, TrainLegs = 2; // une gare toutes les deux vagues : environ deux minutes de route
	constexpr int32 CartCrew = 3;          // bandits par chariot, cocher compris
	constexpr double StationStay = 40.0;   // secondes à quai
}

float AArcGameMode::HealthScale() const
{
	const int32 R = GS() ? GS()->Round : 1;
	return ArcBalance::FoeHealth(R, NumHeroes(false)) * ArcJeu::FoeLife * (AArcArena::IsTrain() ? TrainLife + TrainRise * TrainWave : 1.f);
}

float AArcGameMode::DamageScale() const
{
	const int32 R = GS() ? GS()->Round : 1;
	return ArcBalance::FoeDamage(R) * ArcJeu::FoeDamage * (AArcArena::IsTrain() ? TrainHurt + TrainRise * TrainWave : 1.f);
}

TArray<AArcHero*> AArcGameMode::Heroes() const
{
	TArray<AArcHero*> Out;
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It) Out.Add(*It);
	return Out;
}

int32 AArcGameMode::NumHeroes(bool bAliveOnly) const
{
	int32 N = 0;
	for (AArcHero* H : Heroes())
	{
		if (!bAliveOnly || !H->IsDead()) ++N;
	}
	return N;
}

EArcMonsterKind AArcGameMode::RollKind() const
{
	const float R = ArcBalance::Depth(GS() ? GS()->Round : 1);
	const int32 Theme = AArcArena::Theme(GS() ? GS()->Floor : 1).Kind;
	struct FW { EArcMonsterKind K; int32 MinRound; float W; };
	const FW Table[] = {
		{EArcMonsterKind::Gobelin, 1, 10.f}, {EArcMonsterKind::Squelette, 2, 6.f}, {EArcMonsterKind::Follet, 2, 4.f},
		{EArcMonsterKind::Mutant, 3, 5.f}, {EArcMonsterKind::Anguille, 3, 4.f}, {EArcMonsterKind::Armure, 4, 4.f},
		{EArcMonsterKind::Ogre, 6, 1.5f},
	};
	// chaque étage a ses habitants favoris : squelettes dans la crypte, follets et armures dans la forge
	auto Weight = [Theme](const FW& E)
	{
		// les anguilles vivent dans le grand bassin : pas de quoi nager dans une fontaine
		if (Theme != 0 && E.K == EArcMonsterKind::Anguille) return 0.f;
		if (Theme == 1 && E.K == EArcMonsterKind::Squelette) return E.W * 2.5f;
		if (Theme == 2 && (E.K == EArcMonsterKind::Follet || E.K == EArcMonsterKind::Armure)) return E.W * 2.f;
		if (Theme == 0 && (E.K == EArcMonsterKind::Mutant || E.K == EArcMonsterKind::Anguille)) return E.W * 1.5f;
		return E.W;
	};
	float Total = 0.f;
	for (const FW& E : Table) if (R >= E.MinRound) Total += Weight(E);
	float Pick = FMath::FRand() * Total;
	for (const FW& E : Table)
	{
		if (R < E.MinRound || Weight(E) <= 0.f) continue;
		Pick -= Weight(E);
		if (Pick <= 0.f) return E.K;
	}
	return EArcMonsterKind::Gobelin;
}

void AArcGameMode::RefreshOil()
{
	for (const FVector& P : AArcArena::OilSpots())
	{
		if (GS() && AArcArena::RoomAt(P) != GS()->Room) continue; // les autres salles auront la leur quand on y entrera
		bool bHas = false;
		for (TActorIterator<AArcZone> It(GetWorld()); It; ++It)
		{
			if (It->Kind == EArcZoneKind::Oil && FVector::Dist2D(It->GetActorLocation(), P) < 200.f) { bHas = true; break; }
		}
		if (bHas) continue;
		FArcZoneSpec Z;
		Z.Kind = EArcZoneKind::Oil;
		Z.Radius = 230.f;
		Z.Duration = 0.f;
		ArcRules::SpawnZone(GetWorld(), P, Z, nullptr);
	}
}

void AArcGameMode::StartRound(int32 N)
{
	AArcGameState* G = GS();
	if (!G) return;
	if (AArcArena::IsOuest())
	{
		GoToOuest((FMath::Max(0, WestQuarter) + 1) % ArcOuest::Quarters); // « Salle suivante » du menu Debug
		return;
	}
	if (AArcArena::IsVillage())
	{
		SkipVillage();
		return;
	}
	if (AArcArena::IsTrain())
	{
		if (bTrainOver && bByTrail) GoToOuest(ArcOuest::Church); // pas encore de zone 3 : on revient là d'où l'on est parti
		else if (bTrainOver) LeaveTrain();
		else StartTrainWave();
		return;
	}
	G->Round = N;
	G->BestRound = FMath::Max(G->BestRound, N);
	bWaitingNext = false;
	G->Room = AArcArena::RoomOf(N);
	G->OpenGate = -1;
	G->bPassage = false;
	AArcArena::LockRoom(G->Room);
	GatherHeroes();
	RefreshOil();

	if (N % RoundsPerFloor == 0)
	{
		StartBoss();
		return;
	}
	G->Phase = EArcPhase::Fight;
	const int32 Count = ArcJeu::FoeCount(N, NumHeroes(false));
	Queue.Reset();
	for (int32 i = 0; i < Count; ++i) Queue.Add(RollKind());
	if (ArcBalance::HasOgre(N)) Queue.Add(EArcMonsterKind::Ogre);
	RoomFoes = Queue.Num();
	SpawnCd = 0.5f;
	bWantLurker = N > 1 && FMath::FRand() < 0.12f;
	LurkerAlone = 0.f;
	// chaque champion prend la place de deux ennemis : la manche ne grossit pas
	ChampionsLeft = FMath::Min(AArcChampion::RollCount(FMath::RoundToInt32(ArcBalance::Depth(N))), Queue.Num() / 4);
	Queue.RemoveAt(0, ChampionsLeft);
	G->MulticastAnnounce(FString::Printf(TEXT("Salle %d"), G->Room + 1), FString::Printf(TEXT("%d ennemis approchent"), RoomFoes), FLinearColor(0.9f, 0.85f, 0.75f));
}

void AArcGameMode::StartBoss()
{
	AArcGameState* G = GS();
	UWorld* W = GetWorld();
	G->Phase = EArcPhase::Boss;
	Queue.Reset();
	const int32 Kind = AArcArena::Theme(G->Floor).Kind;
	const float Life = ArcBalance::BossLife(Kind, NumHeroes(false), (FMath::Max(1, G->Floor) - 1) / 5);
	auto HealthFor = [Life](EArcMonsterKind K) { return Life / AArcMonster::Def(K).Health; };
	const float DM = ArcBalance::BossDamage(G->Round) * ArcBalance::BossMight(Kind); // les coups des boss montent deux fois moins vite que ceux des monstres
	AArcMonster* B = nullptr;
	if (Kind == 0)
	{
		const FArcMonsterDef& D = AArcMonster::Def(EArcMonsterKind::Pieuvre);
		const FTransform T(FRotator(0, -90, 0), AArcArena::PoolCenter() + FVector(0, 0, D.HalfHeight * 0.2f));
		AArcBossOctopus* O = W->SpawnActorDeferred<AArcBossOctopus>(AArcBossOctopus::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		O->HealthMul = HealthFor(EArcMonsterKind::Pieuvre);
		O->DamageMul = DM;
		O->bBoss = true;
		O->FinishSpawning(T);
		B = O;
		G->MulticastAnnounce(TEXT("La Matriarche des égouts"), TEXT("Tuez ses tentacules, électrifiez l'eau"), FLinearColor(0.75f, 0.35f, 0.95f));
	}
	else if (Kind == 1)
	{
		// remonté des égouts, un étage au-dessus de la Matriarche
		const float Half = AArcMonster::Def(EArcMonsterKind::Micacael).HalfHeight;
		const FTransform T(FRotator(0, -90, 0), AArcArena::BossSpot() + FVector(0, 0, Half + 10.f));
		AArcBossMicacael* Mi = W->SpawnActorDeferred<AArcBossMicacael>(AArcBossMicacael::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		Mi->HealthMul = HealthFor(EArcMonsterKind::Micacael);
		Mi->DamageMul = DM;
		Mi->bBoss = true;
		Mi->FinishSpawning(T);
		B = Mi;
		G->MulticastAnnounce(TEXT("Micacaël"), TEXT("« Merde » : fuyez ! « Noupila » : attrapez !"), FLinearColor(0.85f, 0.55f, 0.25f));
	}
	else if (Kind == 3)
	{
		// il met lui-même en jeu ce qui sort de ses toiles, et choisit la barre de vie à montrer ; ni barre ni sbires à lui tant qu'il est là-haut
		AArcPeintre* Painter = AArcPeintre::Open(W, Life, HealthScale(), DamageScale(), NumHeroes(false));
		G->Boss = nullptr;
		G->BossName = FString();
		G->MulticastAnnounce(TEXT("Le Peintre"), TEXT("Hors d'atteinte : battez ses toiles"), FLinearColor(1.f, 0.72f, 0.3f));
		if (Painter) ArcBossCine::Show(*Painter, Kind);
		return;
	}
	else if (Kind == 4)
	{
		const FTransform T(FRotator::ZeroRotator, AArcArena::BossSpot() + FVector(0, 0, 1500));
		AArcBossDragon* Dr = W->SpawnActorDeferred<AArcBossDragon>(AArcBossDragon::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Dr->HealthMul = HealthFor(EArcMonsterKind::Dragon);
		Dr->DamageMul = DM;
		Dr->bBoss = true;
		Dr->FinishSpawning(T);
		B = Dr;
		G->MulticastAnnounce(TEXT("Vorgath, Fléau de Cendre"), TEXT("Frappez-le quand il se pose"), FLinearColor(1.f, 0.45f, 0.1f));
	}
	else
	{
		const float Half = AArcMonster::Def(EArcMonsterKind::Forgeron).HalfHeight;
		const FTransform T(FRotator(0, 180, 0), AArcArena::BossSpot() + FVector(0, 0, Half + 10.f));
		AArcBossForgeron* Fo = W->SpawnActorDeferred<AArcBossForgeron>(AArcBossForgeron::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		Fo->HealthMul = HealthFor(EArcMonsterKind::Forgeron);
		Fo->DamageMul = DM;
		Fo->bBoss = true;
		Fo->FinishSpawning(T);
		B = Fo;
		G->MulticastAnnounce(TEXT("Le Maître de forge"), TEXT("Esquivez son marteau, et gardez de l'eau sur vous"), AArcArena::Theme(G->Floor).Flame);
	}
	G->Boss = B;
	G->BossName = B ? B->GetDisplayName() : FString();
	// quelques sbires pour l'ambiance
	for (int32 i = 0; i < ArcBalance::BossMinions + NumHeroes(false); ++i) Queue.Add(EArcMonsterKind::Gobelin);
	SpawnCd = 4.f;
	if (B) ArcBossCine::Show(*B, Kind);
}

void AArcGameMode::SpawnFromQueue()
{
	if (Queue.Num() == 0) return;
	int32 Alive = 0;
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && !It->IsServant()) ++Alive;
	}
	const int32 Kept = AArcArena::IsVillage() ? RiseFromCast(Alive) : 0;
	const int32 Burst = FMath::Min3(ArcBalance::Burst(NumHeroes(false)), Queue.Num() - Kept, FMath::Max(0, ArcJeu::MaxAlive(GS() ? GS()->Round : 1, NumHeroes(false)) - Alive));
	const int32 Room = GS() ? GS()->Room : 0;
	// dans la rue, qui est bien plus longue que l'image, ils arrivent à portée de vue ; aux pompes funèbres, ils sortent des cercueils
	const bool bRoad = AArcArena::IsVillage() && Room == ArcVillage::Street;
	TArray<FVector> Land = AArcArena::IsVillage() && Room == ArcVillage::Coffins ? CoffinSpawns() : AArcArena::MonsterSpawns(Room);
	if (AArcArena::IsTrain())
	{
		// à la hauteur du groupe : ni sur un héros, ni à l'autre bout du train
		TArray<FVector> Close;
		for (const FVector& P : Land)
		{
			double D = 1e9;
			for (AArcHero* H : Heroes()) if (!H->IsDead()) D = FMath::Min(D, FVector::Dist2D(P, H->GetActorLocation()));
			if (D > 800.0 && D < ArcTrain::NearHalf + 400.0) Close.Add(P);
		}
		if (Close.Num() > 0) Land = Close;
	}
	const TArray<FVector> Water = AArcArena::WaterSpawns(Room);
	// une arrivée à l'écart des héros : la map est petite, on ne veut pas de monstre qui surgit sur eux
	auto Pick = [this, bRoad](const TArray<FVector>& From)
	{
		FVector Best = From[FMath::RandRange(0, From.Num() - 1)];
		float BestD = -1e9f;
		for (int32 Try = 0; Try < (bRoad ? 30 : 5); ++Try)
		{
			const FVector P = From[FMath::RandRange(0, From.Num() - 1)];
			float D = 1e9f;
			for (AArcHero* H : Heroes()) if (!H->IsDead()) D = FMath::Min(D, float(FVector::Dist2D(P, H->GetActorLocation())));
			if (D > 1100.f && (!bRoad || D < 2300.f)) return P;
			const float Score = bRoad ? -FMath::Abs(D - 1700.f) : D;
			if (Score > BestD) { BestD = Score; Best = P; }
		}
		return Best;
	};
	// par petits groupes de trois, chacun par son entrée : jamais toute la vague en un seul paquet
	const bool bFight = GS() && GS()->Phase == EArcPhase::Fight;
	FVector Base = FVector::ZeroVector;
	for (int32 i = 0; i < Burst; ++i)
	{
		if (i % 3 == 0) Base = Pick(Land);
		const EArcMonsterKind K = Queue.Pop();
		const bool bAqua = AArcMonster::Def(K).bAquatic && Water.Num() > 0;
		FVector P = bAqua ? Pick(Water) : Base;
		P += FVector(FMath::FRandRange(-250.f, 250.f), FMath::FRandRange(-250.f, 250.f), 0);
		P = AArcArena::Safe(P, AArcMonster::Def(K).Radius + 5.f);
		if (AArcArena::IsTrain()) P.Z = AArcArena::FloorHeight(P); // à deux pas, ce peut être le toit d'une voiture
		ArcPack::EMood Mood = bFight && !AArcArena::IsTrain() && FMath::FRand() < 0.12f ? ArcPack::EMood::Distrait : ArcPack::EMood::Chasse; // au train, trop long, un flâneur resterait planté loin du groupe
		if (bWantLurker && bFight && !bAqua && K != EArcMonsterKind::Ogre)
		{
			bWantLurker = false;
			Mood = ArcPack::EMood::Cache;
			std::vector<ArcPack::FPrey> Preys;
			for (AArcHero* H : Heroes()) if (!H->IsDead()) Preys.push_back({ 0, { float(H->GetActorLocation().X), float(H->GetActorLocation().Y) } });
			const ArcMap::FPt Spot = ArcPack::HideSpot(AArcArena::Plan(), Preys, AArcMonster::Def(K).Radius, uint32(FMath::Rand()));
			P = FVector(Spot.X, Spot.Y, AArcArena::FloorHeight(FVector(Spot.X, Spot.Y, 0.f)));
		}
		// la voiture des voyageurs ou la petite porte du wagon-prison est là : il en sort. Fenêtre hors de l'image : elle se remplit toujours ; sinon, une fois sur deux, il arrive comme les autres
		if (bFight && AArcArena::IsTrain())
		{
			using namespace ArcTrain;
			const float Mid = TrainGroupY();
			const int32 Exits = NumWindows + 1, First = FMath::RandRange(0, Exits - 1);
			const bool bPlain = FMath::RandBool();
			bool bOut = false;
			for (int32 w = 0; w < Exits && !bOut; ++w)
			{
				const int32 Way = (First + w) % Exits;
				const float Far = FMath::Abs((Way < NumWindows ? WindowY(Way) : ExitOut) - Mid);
				if (Way == NumWindows) bOut = !bPlain && Far < NearHalf && AArcBandit::SpawnAtDoor(GetWorld(), K, HealthScale(), DamageScale());
				else bOut = Far < NearHalf && !(bPlain && Far < 1700.f) && AArcBandit::SpawnAtWindow(GetWorld(), K, Way, HealthScale(), DamageScale());
			}
			if (bOut) continue;
		}
		if (AArcMonster::Def(K).bHover) P.Z += 200.f;
		// répartis sur toute la manche ; un ennemi sur deux environ est d'une espèce qui a son champion
		if (bFight && ChampionsLeft > 0 && Mood != ArcPack::EMood::Cache && AArcChampion::CanBe(K, FMath::RoundToInt32(ArcBalance::Depth(GS()->Round))) && FMath::FRand() * FMath::Max(1.f, 0.45f * (Queue.Num() + 1)) < ChampionsLeft)
		{
			--ChampionsLeft;
			AArcChampion::Spawn(GetWorld(), K, P, HealthScale(), DamageScale());
			continue;
		}
		AArcMonster::SpawnMonster(GetWorld(), K, P, HealthScale(), DamageScale(), Mood);
		if (GS() && Mood != ArcPack::EMood::Cache) GS()->MulticastPillar(P, 50.f, FLinearColor(0.6f, 0.2f, 0.9f));
	}
}

void AArcGameMode::HurryLurker(float DeltaSeconds)
{
	AArcMonster* Lurker = nullptr;
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It)
	{
		if (It->IsDead() || It->IsServant()) continue;
		if (!It->IsHiding()) return; // il reste du monde à battre
		Lurker = *It;
	}
	if (!Lurker || Queue.Num() > 0) return;
	const float Before = LurkerAlone;
	LurkerAlone += DeltaSeconds;
	if (Before < 10.f && LurkerAlone >= 10.f)
	{
		Lurker->bLurking = false; // visible sur la carte
		if (AArcGameState* G = GS()) G->MulticastAnnounce(TEXT("Il en manque un..."), TEXT("Il se cache : regardez la carte"), FLinearColor(1.f, 0.85f, 0.4f));
	}
	if (LurkerAlone >= 40.f) Lurker->ComeOut();
}

void AArcGameMode::EndRound()
{
	AArcGameState* G = GS();
	if (!G) return;
	if (AArcArena::IsVillage())
	{
		EndVillageFight();
		return;
	}
	if (AArcArena::IsTrain())
	{
		EndTrainWave();
		return;
	}
	bWaitingNext = true;
	G->Phase = EArcPhase::Intermission;
	const bool bBossNext = G->Room + 1 == ArcMap::BossRoom;
	G->MulticastAnnounce(FString::Printf(TEXT("Salle %d terminée"), G->Room + 1), bBossNext ? TEXT("Ramassez le butin : le boss est derrière la porte") : TEXT("Ramassez le butin, puis passez la porte"), FLinearColor(1.f, 0.85f, 0.4f));

	UArcRelicBag::PayAll(GetWorld(), ArcShop::ClearedCoins()); // le reste était dans les caisses et les vases

	// butin : un objet par héros (ou plus, au choix de Benjamin), près de la sortie
	const int32 N = FMath::Max(1, NumHeroes(false)) * ArcJeu::RoomItems;
	for (int32 i = 0; i < N; ++i)
	{
		DropRandomItem(AArcArena::LootCenter(G->Room) + FRotator(0.f, i * 360.f / N, 0.f).Vector() * (N > 1 ? 130.f : 0.f), false);
	}
	G->OpenGate = G->Room;
	G->PhaseEnd = 0.0;
	DoorEnd = 0.0;
	NextPhase = Arc::Now(this) + 15.0; // essais automatiques seulement, où personne ne va à la porte
	G->MulticastPillar(AArcArena::GateSpot(G->OpenGate), 90.f, FLinearColor(1.f, 0.8f, 0.35f));
	for (AArcHero* H : Heroes())
	{
		if (H->IsDead())
		{
			H->Revive(ReturnPoint(H->PlayerSlot, H));
			RespawnAt.Remove(H->GetController());
		}
		else
		{
			H->Heal(H->GetMaxHealth() * ArcJeu::RoomHeal);
		}
	}
	// le niveau et ses cartes attendent la porte (UpdatePassage) : on ne choisit rien au milieu de la salle
}

void AArcGameMode::UpdateDoor()
{
	AArcGameState* G = GS();
	const double T = Arc::Now(this);
	int32 Needed = 0, There = 0;
	for (AArcHero* H : Heroes())
	{
		if (H->IsDead())
		{
			H->Revive(ReturnPoint(H->PlayerSlot, H));
			continue;
		}
		++Needed;
		if (AArcArena::AtGate(G->OpenGate, H->GetActorLocation())) ++There;
	}
	if (There > 0 && DoorEnd <= 0.0) DoorEnd = T + 20.0;
	if (There == 0) DoorEnd = 0.0;
	G->PhaseEnd = DoorEnd;
	G->OnStairs = uint8(There);
	G->NeededOnStairs = uint8(Needed);
	const bool bTest = UArcMenu::IsTestRun() && T >= NextPhase;
	if (Needed > 0 && (There >= Needed || (DoorEnd > 0.0 && T >= DoorEnd) || bTest)) StartPassage();
}

void AArcGameMode::StartPassage()
{
	AArcGameState* G = GS();
	G->bPassage = true;
	G->PhaseEnd = 0.0;
	G->ForceNetUpdate();
	bCrossed = false;
	PassageAt = Arc::Now(this) + 0.45; // le temps que l'image devienne noire (AArcHUD)
}

void AArcGameMode::UpdatePassage()
{
	AArcGameState* G = GS();
	if (AArcArena::IsVillage())
	{
		UpdateVillagePassage();
		return;
	}
	if (AArcArena::IsOuest())
	{
		if (Arc::Now(this) >= PassageAt) GoToVillage(); // l'image est noire
		return;
	}
	const double T = Arc::Now(this);
	if (!bCrossed)
	{
		if (T < PassageAt) return;
		bCrossed = true;
		PassageAt = T + 0.3;
		const bool bLevel = G->OpenGate < ArcMap::BossRoom; // un niveau par salle de combat, aucun au boss
		G->Room = G->OpenGate + 1;
		G->OpenGate = -1;
		AArcArena::LockRoom(G->Room);
		// la salle d'avant ne sert plus : on n'y revient pas
		for (TActorIterator<AArcZone> It(GetWorld()); It; ++It) It->Destroy();
		if (AArcElements* El = AArcElements::Get(GetWorld())) El->ClearAll();
		for (TActorIterator<AArcPickup> It(GetWorld()); It; ++It) if (AArcArena::RoomAt(It->GetActorLocation()) < G->Room) It->Destroy();
		GatherHeroes(true);
		if (bLevel) for (AArcHero* H : Heroes()) H->ServerLevelUp(); // le jeu s'arrête ici, jusqu'au dernier choix
		return;
	}
	if (T < PassageAt) return;
	for (AArcHero* H : Heroes())
	{
		if (!H->IsChoosing()) continue;
		if (T < PassageAt + 6.0) return;
		H->ChooseForMe(); // le temps du jeu passe : aucun joueur derrière ce choix, c'est un robot d'essai
	}
	G->bPassage = false;
	if (G->Room == ArcMap::StairRoom) OpenStairs();
	else StartRound(G->Round + 1);
}

void AArcGameMode::GatherHeroes(bool bAll)
{
	const AArcGameState* G = GS();
	for (AArcHero* H : Heroes())
	{
		if (H->IsDead() || (!bAll && AArcArena::RoomAt(H->GetActorLocation()) == G->Room)) continue;
		H->TeleportTo(AArcArena::HeroSpawn(H->PlayerSlot, G->Room), FRotator::ZeroRotator); // dos à la caméra : la porte suivante est au fond
		H->ClientResetMove();
	}
}

void AArcGameMode::DropRandomItem(const FVector& At, bool bBoss)
{
	TArray<FName> Pool;
	for (const FArcItemDef& D : ArcData::Items())
	{
		if (D.bBossOnly == bBoss) Pool.Add(D.Id);
	}
	if (Pool.Num() == 0) return;
	AArcPickup::Drop(GetWorld(), ArcRules::GroundPoint(GetWorld(), AArcArena::Safe(At, 50.f) + FVector(0, 0, 300)), EArcPickupKind::Item, Pool[FMath::RandRange(0, Pool.Num() - 1)]);
}

void AArcGameMode::Defeat()
{
	AArcGameState* G = GS();
	if (!G || G->Phase == EArcPhase::Defeat) return;
	G->Phase = EArcPhase::Defeat;
	// PhaseEnd : l'écran de défaite s'ouvre (UArcMenu::WatchDefeat) et attend un choix.
	// NextPhase : essais automatiques seulement, où personne ne choisit.
	G->PhaseEnd = Arc::Now(this) + 2.0;
	NextPhase = Arc::Now(this) + 7.0;
	bRestartAsked = false;
}

bool AArcGameMode::IsSolo() const
{
	return GetNetMode() == NM_Standalone && const_cast<AArcGameMode*>(this)->GetNumPlayers() == 1;
}

void AArcGameMode::AutoSave()
{
	const AArcGameState* G = GS();
	const bool bStart = bWaitingNext && G->Phase == EArcPhase::Intermission && G->Room == 0 && G->OpenGate < 0 && G->Floor < ArcMap::TrainFloor;
	if (!bStart)
	{
		bSavePending = false; // le combat a commencé sans qu'on ait pu : ce sera au prochain étage
		return;
	}
	if (StoreRun(true)) bSavePending = false;
}

bool AArcGameMode::StoreRun(bool bTell)
{
	const AArcGameState* G = GS();
	if (!IsSolo() || (UArcMenu::IsTestRun() && !UArcSave::bInTests)) return false;
	const TArray<AArcHero*> All = Heroes();
	if (All.Num() != 1 || !All[0]->IsSettled()) return false;
	FArcSavedRun Run;
	const bool bWest = AArcArena::IsOuest(), bBetween = AArcArena::IsEntremonde();
	Run.Floor = bWest || bBetween ? FMath::Max(1, TrainReturn) : G->Floor;
	Run.Seed = G->MapSeed;
	if (bBetween) Run.Place = AArcEntremonde::Place();
	if (bWest) Run.Place = FName(ANSI_TO_TCHAR(ArcOuest::Ids[FMath::Clamp(WestQuarter, 0, int32(ArcOuest::Quarters) - 1)]));
	for (const FArcSavedQuarter& Q : WestKept) if (Q.Broken.Num() + Q.Cleared.Num() + Q.Clay.Num() + Q.Opened.Num() > 0) Run.Quarters.Add(Q);
	for (const int Cell : WestSeen.Keep()) Run.Seen.Add(Cell);
	for (const std::string& Id : WestFound) Run.Secrets.Add(FName(UTF8_TO_TCHAR(Id.c_str())));
	Run.Heard = Heard;
	if (const UArcQuetes* Quests = UArcQuetes::Get(this)) Quests->StoreTo(Run);
	if (const UArcTelephone* Phone = UArcTelephone::Get(this)) Phone->StoreTo(Run);
	if (const UArcSage* Sage = UArcSage::Get(this)) Sage->StoreTo(Run);
	All[0]->StoreTo(Run);
	if (const AArcPlayerState* S = All[0]->GetPlayerState<AArcPlayerState>()) S->StoreTo(Run);
	const bool bDone = UArcSave::Write(Run);
	if (bDone) { KeptFloor = Run.Floor; bKeptWest = bWest; bKeptBetween = bBetween; }
	if (bTell || !bDone) GS()->MulticastFeed(bDone ? TEXT("Partie sauvegardée") : TEXT("La partie n'a pas pu être sauvegardée"), bDone ? FLinearColor(0.6f, 0.85f, 1.f) : FLinearColor(1.f, 0.4f, 0.35f));
	return true; // écrite ou non, on ne réessaie pas à chaque instant
}

bool AArcGameMode::ResumeRun()
{
	FArcSavedRun Run;
	if (!GS() || !IsSolo() || !UArcSave::Read(Run)) return false;
	ResetRun(&Run);
	if (const int32 Quarter = UArcOuest::QuarterOf(Run.Place); Quarter != INDEX_NONE) GoToOuest(Quarter);
	return true;
}

void AArcGameMode::ResetRun(const FArcSavedRun* From)
{
	AArcGameState* G = GS();
	AArcCine::Stop(GetWorld());
	bRestartAsked = false;
	Queue.Reset();
	ClearOuest();
	WestKept = From ? From->Quarters : TArray<FArcSavedQuarter>();
	WestSeen.Load(From ? std::vector<int>(From->Seen.GetData(), From->Seen.GetData() + From->Seen.Num()) : std::vector<int>());
	WestFound.clear();
	if (From) for (const FName& Id : From->Secrets) WestFound.push_back(std::string(TCHAR_TO_UTF8(*Id.ToString().ToLower())));
	Heard = From ? From->Heard : TArray<FName>();
	if (UArcQuetes* Quests = UArcQuetes::Get(this)) Quests->Restore(From);
	if (UArcTelephone* Phone = UArcTelephone::Get(this)) Phone->Restore(From);
	if (UArcSage* Sage = UArcSage::Get(this)) Sage->Restore(From);
	bWestDirty = bWestTell = false;
	bByTrail = false;
	const bool bWest = From && UArcOuest::QuarterOf(From->Place) != INDEX_NONE; // un quartier inconnu (jeu plus ancien) : on reprend dans la tour
	const bool bBetween = From && From->Place == AArcEntremonde::Place(); // le passage recommence à la spirale, dès la prochaine image (Tick)
	if (From) TrainReturn = From->Floor;
	ClearTrain();
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It) It->Destroy();
	for (TActorIterator<AArcZone> It(GetWorld()); It; ++It) It->Destroy();
	if (AArcElements* El = AArcElements::Get(GetWorld())) El->ClearAll();
	for (TActorIterator<AArcPickup> It(GetWorld()); It; ++It) It->Destroy();
	if (G)
	{
		// la nouvelle map d'abord : le point de réveil des héros en dépend
		G->Floor = bWest ? ArcMap::OuestFloor : bBetween ? ArcMap::EntremondeFloor : From ? From->Floor : 1;
		G->Room = 0;
		G->OpenGate = -1;
		G->bPassage = false;
		G->MapSeed = From ? From->Seed : int32(FPlatformTime::Cycles() & 0xFFFFFF);
		G->RebuildArena(From != nullptr); // tombé à cet étage : ses caisses et son décor sont remis à neuf
		if (From) AArcArena::LockRoom(0);
	}
	// nouveaux héros : on repart de zéro (on rechoisit sa classe)
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (!PC) continue;
		if (AArcPlayerState* S = PC->GetPlayerState<AArcPlayerState>()) S->ResetScore();
		if (APawn* P = PC->GetPawn()) P->Destroy();
		RestartPlayer(PC);
		if (!From) continue;
		if (AArcHero* H = Cast<AArcHero>(PC->GetPawn())) H->RestoreFrom(*From);
		if (AArcPlayerState* S = PC->GetPlayerState<AArcPlayerState>()) S->RestoreFrom(*From);
	}
	RespawnAt.Reset();
	BossesBeaten = 0;
	if (Stairs) { Stairs->Destroy(); Stairs = nullptr; }
	AArcShop::Close(GetWorld());
	if (G)
	{
		G->Round = From ? (From->Floor - 1) * RoundsPerFloor : 0; // la suivante est la première salle de l'étage
		G->Boss = nullptr;
		G->Phase = EArcPhase::Intermission;
		G->bStairsOpen = false;
		G->bTreasureFound = false;
	}
	SpawnTreasure();
	NextPhase = Arc::Now(this) + FirstRoomWait;
	if (G) G->PhaseEnd = NextPhase;
	bWaitingNext = true;
	RefreshOil();
	bSavePending = !From;
	KeptFloor = From ? From->Floor : 0;
	bKeptWest = bWest;
	bKeptBetween = bBetween;
	if (From && G && !bWest && !bBetween) G->MulticastAnnounce(FString::Printf(TEXT("Étage %d"), G->Floor), AArcArena::FloorName(G->Floor), AArcArena::Theme(G->Floor).Flame);
}

void AArcGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateChoicePause();
	AArcGameState* G = GS();
	if (!G || GetWorld()->IsPaused()) return;
	if (bSavePending) AutoSave();
	const double T = Arc::Now(this);

	if (G->Phase == EArcPhase::Defeat)
	{
		if (bRestartAsked || (UArcMenu::IsTestRun() && T >= NextPhase)) ResetRun();
		return;
	}

	if (G->bPassage)
	{
		UpdatePassage();
		return;
	}

	if (AArcEntremonde::Get(GetWorld())) return; // il conduit tout, de l'aspiration à la chute dans le désert
	if (AArcArena::IsEntremonde())
	{
		StartEntremonde(true);
		return;
	}

	if (G->Phase == EArcPhase::Descent)
	{
		UpdateDescent(DeltaSeconds);
		return;
	}

	if (AArcArena::IsOuest())
	{
		UpdateOuest(DeltaSeconds);
		return;
	}

	if (bWaitingNext && AArcArena::IsVillage())
	{
		UpdateVillage(DeltaSeconds);
		return;
	}

	if (bWaitingNext)
	{
		// cinématique en cours (on peut la passer) ou personne n'a encore choisi son héros : la première manche attend,
		// sinon on meurt devant l'écran de choix. Le compte à rebours part de là, jamais du lancement du jeu.
		const bool bNobody = NumHeroes(false) > 0 && !Heroes().ContainsByPredicate([](const AArcHero* H) { return !H->NeedsClassChoice(); });
		if (G->Round == 0 && (bNobody || AArcIntro::IsPlaying(GetWorld())))
		{
			NextPhase = FMath::Max(NextPhase, T + FirstRoomWait);
			G->PhaseEnd = NextPhase;
		}
		if (G->OpenGate >= 0) UpdateDoor();
		else if (TrainStop > 0) UpdateStation();
		else if (T >= NextPhase) StartRound(G->Round + 1);
		if (TrainShut > 0.0 && T >= TrainShut) CloseQuay();
		return;
	}

	if (!AArcCine::HoldsFoes(GetWorld())) SpawnCd -= DeltaSeconds;
	if (SpawnCd <= 0.f && Queue.Num() > 0)
	{
		SpawnFromQueue();
		SpawnCd = AArcArena::IsVillage() && G->Room != ArcVillage::Street ? 1.f : G->Phase == EArcPhase::Boss ? 12.f : AArcArena::IsTrain() ? TrainRenew : 3.f;
	}

	int32 Alive = 0;
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && !It->IsServant() && It->Kind != EArcMonsterKind::Tentacule) ++Alive;
	}
	G->EnemiesLeft = Alive + Queue.Num() + (AArcArena::IsTrain() ? UpdateTrain(DeltaSeconds) : AArcArena::IsVillage() ? UpdateBank(DeltaSeconds) : 0);
	if (G->Phase == EArcPhase::Fight)
	{
		HurryLurker(DeltaSeconds);
		// la barre d'expérience montre l'avancée dans la salle
		RoomFoes = FMath::Max(RoomFoes, G->EnemiesLeft);
		for (AArcHero* H : Heroes()) H->SetRoomProgress(1.f - float(G->EnemiesLeft) / FMath::Max(1, RoomFoes));
	}

	// résurrection des héros tombés pendant la manche
	for (AArcHero* H : Heroes())
	{
		if (!H->IsDead()) continue;
		AController* C = H->GetController();
		if (!C) continue;
		double* At = RespawnAt.Find(C);
		if (!At) { RespawnAt.Add(C, T + ArcJeu::RespawnTime); continue; }
		if (T >= *At)
		{
			H->Revive(ReturnPoint(H->PlayerSlot, H));
			RespawnAt.Remove(C);
		}
	}
	if (NumHeroes(false) > 0 && NumHeroes(true) == 0)
	{
		Defeat();
		return;
	}

	if (G->Phase == EArcPhase::Fight && G->EnemiesLeft == 0)
	{
		EndRound();
	}
}

void AArcGameMode::UpdateChoicePause()
{
	constexpr double CoopSeconds = 45.0; // à plusieurs, on ne bloque pas les autres indéfiniment
	AArcGameState* G = GS();
	const double Real = FPlatformTime::Seconds();
	const UArcCouch* Couch = UArcCouch::Get(this);
	const bool bCouch = Couch && Couch->IsActive();
	// sur le même canapé, on se presse entre nous : la limite de temps ne sert qu'en ligne
	const bool bCoop = GetNumPlayers() > (Couch ? FMath::Max(1, Couch->Controllers().Num()) : 1);
	TArray<AArcHero*> Choosing;
	// en ligne, le menu pause de l'hôte n'arrête pas le choix des autres
	const bool bMenu = UArcMenu::IsOpen(this) && GetNetMode() == NM_Standalone;
	if (!AArcIntro::IsPlaying(GetWorld()) && !AArcCine::IsPlaying(GetWorld()) && !bMenu)
	{
		for (AArcHero* H : Heroes())
		{
			// les cartes occupent toute l'image commune : le choix du héros arrête aussi le jeu
			const bool bPicking = H->IsChoosing() || H->IsReading() || (bCouch && H->NeedsClassChoice());
			if (bPicking && !H->bBotAim && Cast<APlayerController>(H->GetController())) Choosing.Add(H);
		}
	}
	if (Choosing.Num() > 0 && !bChoicePause)
	{
		// ne rend la main que lorsque plus personne ne choisit
		bChoicePause = SetPause(Cast<APlayerController>(Choosing[0]->GetController()), FCanUnpause::CreateWeakLambda(this, [this]() { return !bChoicePause; }));
		ChoiceEnd = Real + CoopSeconds;
		GetWorldSettings()->ForceNetUpdate(); // l'heure du jeu s'arrête : sans ça, les invités n'apprendraient jamais la pause
	}
	else if (Choosing.Num() == 0 && bChoicePause)
	{
		bChoicePause = false;
		ClearPause();
		GetWorldSettings()->ForceNetUpdate();
	}
	if (!G) return;
	const uint8 Left = bChoicePause && bCoop ? uint8(FMath::Clamp(FMath::CeilToInt32(ChoiceEnd - Real), 1, 255)) : 0;
	if (G->ChoiceSeconds != Left)
	{
		G->ChoiceSeconds = Left;
		G->ForceNetUpdate();
	}
	if (bChoicePause && bCoop && Real >= ChoiceEnd)
	{
		ChoiceEnd = Real + CoopSeconds; // s'il reste des niveaux à choisir, on repart pour un tour
		for (AArcHero* H : Choosing)
		{
			H->ChooseForMe();
			H->StopReading();
		}
	}
}

void AArcGameMode::NotifyDeath(AArcCharacterBase* Victim, AArcCharacterBase* Killer)
{
	AArcGameState* G = GS();
	UWorld* W = GetWorld();
	if (Victim && Victim->IsServant()) return; // ni expérience, ni pièces, ni chute au score
	AArcMonster* M = Cast<AArcMonster>(Victim);
	if (!M)
	{
		if (AArcPlayerState* S = AArcPlayerState::Of(Victim)) S->AddFall();
		return; // les héros reviennent via Tick
	}
	if (AArcPlayerState* S = AArcPlayerState::Of(Killer)) S->AddKill();
	UArcNecro::Corpse(*M);
	UArcVoie::Fell(*M, M->bDiedBurning, Killer);

	const FVector At = M->GetActorLocation();
	if (M->Kind == EArcMonsterKind::Tentacule)
	{
		for (TActorIterator<AArcBossOctopus> It(W); It; ++It) It->OnTentacleKilled();
		if (FMath::FRand() < 0.25f) AArcPickup::Drop(W, At, EArcPickupKind::HealthOrb);
		return;
	}

	UArcRelicBag::PayAll(W, M->EndsFight() ? ArcShop::CoinBoss : M->bBoss || M->Kind == EArcMonsterKind::Ogre ? ArcShop::CoinBig : ArcShop::CoinKill);

	if (M->EndsFight())
	{
		++BossesBeaten;
		const bool bDragon = M->Kind == EArcMonsterKind::Dragon;
		const bool bGuard = !bDragon && M->Kind != EArcMonsterKind::Pieuvre;
		if (G)
		{
			G->Boss = nullptr;
			G->MulticastAnnounce(FString::Printf(TEXT("%s est vaincu%s"), *G->BossName, bDragon || bGuard ? TEXT("") : TEXT("e")), bGuard ? TEXT("Le passage est libre") : TEXT("Butin légendaire !"), FLinearColor(1.f, 0.85f, 0.3f));
		}
		for (TActorIterator<AArcMonster> It(W); It; ++It)
		{
			if (It->Kind == EArcMonsterKind::Tentacule && !It->IsDead() && !It->IsServant()) It->Kill(nullptr);
		}
		const FVector LootAt = bDragon ? ArcRules::GroundPoint(W, At) : AArcArena::LootCenter(ArcMap::BossRoom);
		const FName Weapon = bDragon ? FName(TEXT("croc_vorgath")) : FName(TEXT("trident"));
		const FName Relic = bDragon ? FName(TEXT("relique_souffle")) : FName(TEXT("relique_tentacules"));
		const int32 N = FMath::Max(1, NumHeroes(false));
		if (bGuard) for (int32 i = 0; i < N; ++i) DropRandomItem(At + FVector(i * 160.f, 0, 0), FMath::FRand() < 0.35f);
		else for (int32 i = 0; i < N; ++i)
		{
			AArcPickup::Drop(W, AArcArena::Safe(LootAt + FRotator(0.f, i * 360.f / N, 0.f).Vector() * 140.f, 50.f), EArcPickupKind::Item, Weapon);
			AArcPickup::Drop(W, AArcArena::Safe(LootAt + FRotator(0.f, (i + 0.5f) * 360.f / N, 0.f).Vector() * 140.f, 50.f), EArcPickupKind::Item, Relic);
		}
		Queue.Reset();
		OpenLastDoor();
		return;
	}

	if (M->bBoss) return; // une toile du peintre : c'est lui qui laisse les soins

	// butin ordinaire
	const float R = FMath::FRand();
	if (R < 0.2f) AArcPickup::Drop(W, At, EArcPickupKind::HealthOrb);
	else if (R < 0.42f) AArcPickup::Drop(W, At, EArcPickupKind::EssenceOrb);
	if (FMath::FRand() < M->GetItemChance()) DropRandomItem(At, false);
}

void AArcGameMode::HandleDebug(AArcPlayerController* PC, const FString& Cmd, const FString& Arg, const FVector& Aim)
{
	AArcHero* H = PC ? PC->GetHero() : nullptr;
	UWorld* W = GetWorld();
	AArcGameState* G = GS();
	if (Cmd == TEXT("manche") || Cmd == TEXT("magasin")) AArcCine::Stop(W); // on change de salle

	if (Cmd == TEXT("dieu") && H)
	{
		H->bGodMode = !H->bGodMode;
		if (Arg == TEXT("tous")) for (AArcHero* Each : Heroes()) Each->bGodMode = H->bGodMode;
		if (G) G->MulticastFeed(H->bGodMode ? TEXT("Mode dieu activé") : TEXT("Mode dieu désactivé"), FLinearColor::Yellow);
	}
	else if (Cmd == TEXT("monstre"))
	{
		EArcMonsterKind K = EArcMonsterKind::Gobelin;
		if (!AArcMonster::ParseKind(Arg, K))
		{
			const EArcMonsterKind All[] = { EArcMonsterKind::Gobelin, EArcMonsterKind::Squelette, EArcMonsterKind::Armure, EArcMonsterKind::Follet,
				EArcMonsterKind::Mutant, EArcMonsterKind::Anguille, EArcMonsterKind::Ogre };
			K = All[FMath::RandRange(0, UE_ARRAY_COUNT(All) - 1)];
		}
		FVector P = AArcArena::Safe(Aim, AArcMonster::Def(K).Radius + 5.f);
		if (AArcMonster::Def(K).bHover) P.Z += 200.f;
		AArcMonster::SpawnMonster(W, K, P, HealthScale(), DamageScale());
	}
	else if (Cmd == TEXT("champion"))
	{
		EArcMonsterKind K = EArcMonsterKind::Gobelin;
		AArcMonster::ParseKind(Arg, K);
		AArcChampion::Spawn(W, K, AArcArena::Safe(Aim, AArcMonster::Def(K).Radius + 5.f), HealthScale(), DamageScale());
	}
	else if (Cmd == TEXT("statut") && H)
	{
		EArcStatus S;
		if (Arg.ToLower() == TEXT("aucun")) H->GetStatus()->Clear();
		else if (Arc::ParseStatus(Arg, S)) H->AddStatus(S, 6.f);
	}
	else if (Cmd == TEXT("element"))
	{
		const EArcElement E = Arc::ParseElement(Arg);
		ArcRules::Explode(W, Aim, 300.f, 20.f, E, H, 0.f);
	}
	else if (Cmd == TEXT("niveau") && H)
	{
		if (Arg == TEXT("tous")) for (AArcHero* Each : Heroes()) Each->ServerLevelUp();
		else H->ServerLevelUp();
	}
	else if (Cmd == TEXT("arbre") && H) H->DebugTree(9);
	else if (Cmd == TEXT("stuff"))
	{
		for (AArcHero* Each : Heroes()) Each->DebugKit(Arg.IsEmpty() ? 10 : FCString::Atoi(*Arg));
	}
	else if (Cmd == TEXT("manche"))
	{
		for (TActorIterator<AArcMonster> It(W); It; ++It) It->Destroy();
		if (G) G->Boss = nullptr;
		// après la salle du boss, la suivante est à l'étage du dessus
		if (G && G->Floor < ArcMap::TrainFloor && Arg.IsEmpty() && G->Round > 0 && G->Round % RoundsPerFloor == 0) GoToFloor(G->Floor + 1);
		const int32 N = Arg.IsEmpty() ? (G ? G->Round + 1 : 1) : FMath::Max(1, FCString::Atoi(*Arg));
		StartRound(N);
		for (AArcHero* Each : Heroes()) if (Each->IsDead()) Each->Revive(ReturnPoint(Each->PlayerSlot, Each)); // relancé depuis l'écran de défaite
		RespawnAt.Reset();
	}
	else if (Cmd == TEXT("tuer"))
	{
		Queue.Reset(); // ceux qui attendaient leur tour aussi
		for (TActorIterator<AArcMonster> It(W); It; ++It)
		{
			if (!It->IsDead() && !It->IsServant()) It->Kill(H);
		}
	}
	else if (Cmd == TEXT("objet") && H)
	{
		if (!Arg.IsEmpty() && ArcData::FindItem(FName(*Arg))) H->Equip(FName(*Arg));
		else DropRandomItem(H->GetActorLocation() + FVector(200, 0, 0), FMath::FRand() < 0.4f);
	}
	else if (Cmd == TEXT("tempete"))
	{
		if (!UArcTempete::Debug(W, Arg) && G) G->MulticastFeed(TEXT("Pas de sable ici : allez au village, au train ou sur la grande carte"), FLinearColor::Yellow);
	}
	else if (Cmd == TEXT("village") || (Cmd == TEXT("boss") && Arg.ToLower() == TEXT("village")))
	{
		GoToVillage();
	}
	else if (Cmd == TEXT("camera"))
	{
		// la suivante, ou celle demandée
		FArcRoomView::ChooseSolo(Arg.IsEmpty() ? (FArcRoomView::SoloChoice() + 1) % 3 : FCString::Atoi(*Arg));
		if (G) G->MulticastFeed(FString::Printf(TEXT("Caméra de la grande carte : %s"), FArcRoomView::SoloName()), FLinearColor::Yellow);
	}
	else if (Cmd == TEXT("oublier"))
	{
		// pour réentendre les textes qu'on vient d'écrire
		Heard.Reset();
		if (UArcQuetes* Quests = UArcQuetes::Get(this)) Quests->Restore(nullptr);
		if (UArcSage* Sage = UArcSage::Get(this)) Sage->Restore(nullptr);
		bWestDirty |= AArcArena::IsOuest();
		if (G) G->MulticastFeed(TEXT("Dialogues et quêtes : tout est à refaire"), FLinearColor::Yellow);
	}
	else if (Cmd == TEXT("signal"))
	{
		if (UArcQuetes* Quests = UArcQuetes::Get(this)) Quests->Signal(FName(*Arg));
	}
	else if (Cmd == TEXT("fabriquer"))
	{
		// comme si la table venait de finir cet objet
		const FName Form(Arg.IsEmpty() ? TEXT("pioche") : *Arg);
		if (H) H->GetForge()->PutExample(Form);
		if (UArcQuetes* Quests = UArcQuetes::Get(this)) Quests->Made(Form);
	}
	else if (Cmd == TEXT("table") && H)
	{
		// de quoi essayer, puis la table ; dans la tour, il faut d'abord aller sur la grande carte
		if (UArcSac* Sac = UArcSac::Of(H); Sac && AArcArena::IsOuest())
		{
			Sac->Grow(ArcPate::BagMost);
			for (int32 c = 0; c < ArcPate::Colors; ++c) Sac->Add(c, 4);
		}
		if (UArcTable* Table = UArcTable::Get(this)) Table->Open(PC);
	}
	else if (Cmd == TEXT("telephone"))
	{
		// comme si le sage venait de le donner
		if (UArcTelephone* Phone = UArcTelephone::Get(this))
		{
			Phone->Give();
			// « noir » : le carré noir tout de suite, sans défiler dix minutes
			if (Phone->Open(PC) && Arg.ToLower() == TEXT("noir")) Phone->Edit().Haunt(ArcTel::DarkStages - 1);
		}
	}
	else if (Cmd == TEXT("ouest") || (Cmd == TEXT("boss") && Arg.ToLower() == TEXT("ouest")))
	{
		GoToOuest(Cmd == TEXT("ouest") ? FCString::Atoi(*Arg) : 0);
	}
	else if (Cmd == TEXT("distillerie"))
	{
		GoToOuest(0);
		if (H && AArcArena::IsOuest() && AArcArena::Plan().Distils.size() > 0)
		{
			// devant la porte, avec un peu d'élan
			const ArcMap::FDistil& D = AArcArena::Plan().Distils[0];
			const ArcMap::FPt Out = ArcOuest::At(AArcArena::Plan().Houses[D.House], 0.f, -520.f);
			H->TeleportTo(FVector(Out.X, Out.Y, D.Z + 150.f), FRotator::ZeroRotator);
			H->ClientResetMove();
			if (UArcOuest* O = UArcOuest::Get(W)) O->Settle(H->GetActorLocation());
			StreamOuest(H->GetActorLocation(), true);
		}
	}
	else if (Cmd == TEXT("bonbon"))
	{
		if (H) AArcBonbon::Spawn(W, FVector(H->GetActorLocation().X, H->GetActorLocation().Y, H->GetFeetZ()) + H->GetActorForwardVector() * 180.f);
	}
	else if (Cmd == TEXT("entremonde"))
	{
		StartEntremonde(false);
	}
	else if (Cmd == TEXT("train") || (Cmd == TEXT("boss") && Arg.ToLower() == TEXT("train")))
	{
		GoToTrain();
	}
	else if (Cmd == TEXT("boss") && Arg.ToLower() == TEXT("chariot"))
	{
		// un chariot tout de suite, ou à la prochaine place libre
		if (AArcArena::IsTrain() && !SpawnTrainRider(true)) ++TrainCarts;
	}
	else if (Cmd == TEXT("boss") && Arg.ToLower() == TEXT("gare"))
	{
		if (!AArcArena::IsTrain() || TrainStop > 0) return;
		// essai : la vague s'arrête là, et la prochaine gare approche
		for (TActorIterator<AArcMonster> It(W); It; ++It) It->Destroy();
		Queue.Reset();
		TrainRiders = TrainCarts = 0;
		TrainShow = 0.f;
		TrainWave = FMath::Max(1, (TrainWave + TrainLegs - 1) / TrainLegs) * TrainLegs;
		EndTrainWave();
	}
	else if (Cmd == TEXT("boss"))
	{
		for (TActorIterator<AArcMonster> It(W); It; ++It) It->Destroy();
		Queue.Reset();
		const FString Who = Arg.ToLower();
		const int32 Home = Who == TEXT("dragon") ? 4 : Who == TEXT("micacael") || Who == TEXT("caca") ? 1 : Who == TEXT("forge") ? 2 : Who == TEXT("peintre") ? 3 : 0;
		if (!G) return;
		// sans héros choisi, le combat commencerait devant l'écran de choix
		for (AArcHero* Each : Heroes()) if (Each->NeedsClassChoice()) Each->SetClass(ArcData::Classes()[AArcHero::FreeClass(W, FMath::RandRange(0, ArcData::Classes().Num() - 1), Each)].Id);
		// chaque boss a son étage : la pieuvre a besoin de son bassin, le dragon du ciel. Déjà au bon étage, on y retourne
		// quand même : cela relève et soigne les héros, et enlève l'escalier, le marchand et ce qui traîne du combat d'avant
		GoToFloor(AArcArena::Theme(G->Floor).Kind != Home ? Home + 1 : G->Floor);
		G->Round = G->Floor * RoundsPerFloor;
		bWaitingNext = false;
		G->Room = ArcMap::BossRoom;
		G->OpenGate = -1;
		AArcArena::LockRoom(G->Room);
		GatherHeroes();
		StartBoss();
	}
	else if (Cmd == TEXT("parure") && H)
	{
		H->DebugWear(Arg);
	}
	else if (Cmd == TEXT("pistolero"))
	{
		ArcDeblocage::Set(W, TEXT("pistolero"), !ArcDeblocage::IsOpen(W, TEXT("pistolero"))); // comme à la fin de la zone 2
	}
	else if (Cmd == TEXT("classe") && H)
	{
		H->SetClass(FName(*Arg.ToLower()));
	}
	else if (Cmd == TEXT("magasin"))
	{
		// de quoi tout essayer : la dernière salle de l'étage, comme après le boss
		if (!G) return;
		if (G->Floor >= ArcMap::TrainFloor) LeaveTrain();
		for (TActorIterator<AArcMonster> It(W); It; ++It) It->Destroy();
		Queue.Reset();
		G->Boss = nullptr;
		G->bPassage = false;
		G->Round = G->Floor * RoundsPerFloor;
		G->Room = ArcMap::StairRoom;
		G->OpenGate = -1;
		AArcArena::LockRoom(G->Room);
		for (AArcHero* Each : Heroes()) if (Each->IsDead()) Each->Revive(ReturnPoint(Each->PlayerSlot, Each));
		RespawnAt.Reset();
		GatherHeroes(true);
		UArcRelicBag::PayAll(W, 1000);
		OpenStairs();
	}
	else if (Cmd == TEXT("etage") && G && G->Floor >= ArcMap::TrainFloor) LeaveTrain();
	else if (Cmd == TEXT("etage") && G)
	{
		G->Round = G->Floor * RoundsPerFloor; // la suivante sera la première salle du nouvel étage
		GoToFloor(G->Floor + 1);
	}
}

// ------------------------------------------------------------------------------------------------
// Étages : trésor, escalier, montée
// ------------------------------------------------------------------------------------------------

void AArcGameMode::SpawnTreasure()
{
	AArcGameState* G = GS();
	if (!G) return;
	for (TActorIterator<AArcPickup> It(GetWorld()); It; ++It)
	{
		if (It->Kind == EArcPickupKind::Chest) It->Destroy();
	}
	if (!G->bTreasureFound && !AArcArena::IsTrain() && !AArcArena::IsVillage() && !AArcArena::IsOuest() && !AArcArena::IsEntremonde()) // au train, le trésor est dans le coffre-fort
	{
		AArcPickup::SpawnChest(GetWorld(), AArcArena::TreasureSpot(G->Floor));
	}
}

void AArcGameMode::OpenLastDoor()
{
	AArcGameState* G = GS();
	if (!G) return;
	// les derniers sbires s'effondrent avec leur maître
	TArray<AArcMonster*> Left;
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && !It->IsServant()) Left.Add(*It);
	}
	for (AArcMonster* M : Left) M->Kill(nullptr);
	Queue.Reset();

	G->Phase = EArcPhase::Intermission;
	G->PhaseEnd = 0.0;
	bWaitingNext = true;
	DoorEnd = 0.0;
	NextPhase = Arc::Now(this) + 15.0; // essais automatiques seulement
	G->OpenGate = ArcMap::BossRoom;
	for (AArcHero* H : Heroes())
	{
		if (H->IsDead()) H->Revive(ReturnPoint(H->PlayerSlot, H));
		else H->Heal(H->GetMaxHealth());
	}
	RespawnAt.Reset();
	G->MulticastPillar(AArcArena::GateSpot(G->OpenGate), 90.f, FLinearColor(1.f, 0.8f, 0.35f));
	G->MulticastAnnounce(TEXT("La dernière porte est ouverte"), TEXT("Ramassez le butin : le marchand vous attend derrière"), FLinearColor(1.f, 0.85f, 0.4f));
}

void AArcGameMode::OpenStairs()
{
	AArcGameState* G = GS();
	if (!G) return;
	const bool bTop = AArcArena::Theme(G->Floor).Kind == 4;
	G->Phase = EArcPhase::Descent;
	G->PhaseEnd = Arc::Now(this) + (bTop ? 12.0 : 0.0); // durée du classement au sommet
	G->bStairsOpen = true;
	bWaitingNext = true;
	DescendHold = 0.f;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (Stairs) Stairs->Destroy();
	Stairs = GetWorld()->SpawnActor<AArcStairs>(AArcStairs::StaticClass(), FTransform(AArcArena::StairsSpot(G->Floor)), P);
	G->MulticastAnnounce(bTop ? TEXT("La tour est à vous") : TEXT("L'escalier vers l'étage du dessus"), TEXT("Passez voir le marchand, puis montez tous ensemble jusqu'à la porte"), FLinearColor(0.45f, 0.85f, 1.f));
	AArcShop::Open(GetWorld());
}

void AArcGameMode::UpdateDescent(float DeltaSeconds)
{
	AArcGameState* G = GS();
	if (!G || !Stairs) return;
	const FVector At = Stairs->GetActorLocation();
	int32 Needed = 0, On = 0;
	for (AArcHero* H : Heroes())
	{
		if (H->IsDead())
		{
			H->Revive(ReturnPoint(H->PlayerSlot, H));
			continue;
		}
		++Needed;
		const FVector L = H->GetActorLocation();
		if (AArcArena::AtExit(L) && FMath::Abs(L.Z - At.Z) < 300.f) ++On;
	}
	G->OnStairs = uint8(On);
	G->NeededOnStairs = uint8(Needed);
	if (Needed > 0 && On >= Needed)
	{
		DescendHold += DeltaSeconds;
		if (DescendHold >= 2.5f)
		{
			// seul, le haut de la tour mène au désert ; à plusieurs, la tour continue
			DescendHold = 0.f;
			if (IsSolo() && AArcArena::Theme(G->Floor).Kind == int32(ArcMap::EKind::Sommet)) StartEntremonde(false);
			else GoToFloor(G->Floor + 1);
		}
	}
	else
	{
		DescendHold = 0.f;
	}
}

void AArcGameMode::ClearFloor()
{
	AArcCine::Stop(GetWorld());
	Queue.Reset();
	ClearOuest();
	ClearTrain();
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It) It->Destroy();
	for (TActorIterator<AArcZone> It(GetWorld()); It; ++It) It->Destroy();
	if (AArcElements* El = AArcElements::Get(GetWorld())) El->ClearAll();
	for (TActorIterator<AArcPickup> It(GetWorld()); It; ++It) It->Destroy();
	if (Stairs) { Stairs->Destroy(); Stairs = nullptr; }
	AArcShop::Close(GetWorld());
}

void AArcGameMode::GoToFloor(int32 NewFloor)
{
	AArcGameState* G = GS();
	if (!G) return;
	ClearFloor();
	G->Boss = nullptr;
	G->Floor = FMath::Max(1, NewFloor);
	G->bTreasureFound = false;
	G->bStairsOpen = false;
	G->OnStairs = 0;
	G->Room = 0;
	G->OpenGate = -1;
	G->bPassage = false;
	G->RebuildArena();
	AArcArena::LockRoom(0);

	for (AArcHero* H : Heroes())
	{
		const FVector Spawn = AArcArena::HeroSpawn(H->PlayerSlot);
		if (H->IsDead()) H->Revive(Spawn);
		else
		{
			H->TeleportTo(Spawn, H->GetActorRotation());
			H->Heal(H->GetMaxHealth());
		}
		H->ClientResetMove();
	}
	RespawnAt.Reset();

	G->Phase = EArcPhase::Intermission;
	bWaitingNext = true;
	NextPhase = Arc::Now(this) + 14.0;
	G->PhaseEnd = NextPhase;
	RefreshOil();
	SpawnTreasure();
	bSavePending = true;
	if (NewFloor < ArcMap::TrainFloor) bByTrail = false;
	if (NewFloor < ArcMap::TrainFloor) for (AArcHero* H : Heroes()) H->SetSpellsAwake(-1); // dans la tour, il a tous ses sorts
	if (AArcArena::IsTrain() || AArcArena::IsVillage() || AArcArena::IsOuest() || AArcArena::IsEntremonde()) return; // GoToTrain, GoToVillage et GoToOuest annoncent la suite
	G->MulticastAnnounce(FString::Printf(TEXT("Étage %d"), G->Floor), AArcArena::FloorName(G->Floor), AArcArena::Theme(G->Floor).Flame);
	G->MulticastFeed(TEXT("Un coffre est caché quelque part : cherchez le X sur la carte"), FLinearColor(1.f, 0.8f, 0.35f));
}

// ------------------------------------------------------------------------------------------------
// L'attaque du train
// ------------------------------------------------------------------------------------------------

namespace
{
	/** Bandits à pied de chaque vague pour un joueur, cavaliers, chariots, et bandits de plus par joueur en plus. */
	struct FTrainWave { int32 Revolvers, Rifles, Bombers, Riders, Carts, More; const TCHAR* Word; };
	constexpr FTrainWave TrainPlan[TrainWaves] = {
		{ 4, 1, 1, 2, 0, 2, TEXT("Ils montent à bord") }, { 4, 2, 1, 2, 1, 2, TEXT("Un chariot à l'horizon") },
		{ 5, 3, 1, 3, 1, 2, TEXT("Des tireurs, et d'autres cavaliers") }, { 5, 3, 2, 3, 1, 3, TEXT("Ils veulent le coffre") },
		{ 6, 3, 2, 4, 1, 3, TEXT("Toute la bande arrive") }, { 6, 4, 2, 4, 2, 3, TEXT("La dernière vague : ouvrez le coffre") } };
}

void AArcGameMode::GoToTrain()
{
	AArcGameState* G = GS();
	UWorld* W = GetWorld();
	if (!G) return;
	for (AArcHero* Each : Heroes()) if (Each->NeedsClassChoice()) Each->SetClass(ArcData::Classes()[AArcHero::FreeClass(W, FMath::RandRange(0, ArcData::Classes().Num() - 1), Each)].Id);
	if (G->Floor < ArcMap::TrainFloor) TrainReturn = G->Floor;
	else if (AArcArena::IsTrain()) G->Floor = 0; // déjà à bord : l'étage est refait à neuf
	TrainWave = 0;
	TrainStop = 0;
	bTrainOver = false;
	G->Round = FMath::Max(G->Round, 5); // la force des bandits suit la manche où l'on était
	UArcTrain::Depart(W);
	GoToFloor(ArcMap::TrainFloor);
	NextPhase = Arc::Now(this) + ArcTrain::OpenHold + ArcTrain::OpenBack + 3.0; // le plan éloigné d'abord
	G->PhaseEnd = NextPhase;
	const FTransform At = AArcArena::VaultSpot();
	Vault = AArcCoffreFort::Spawn(W, At.GetLocation(), float(At.Rotator().Yaw));
	G->MulticastAnnounce(AArcArena::FloorName(G->Floor), TEXT("Gare aux panneaux quand vous êtes sur les toits"), AArcArena::Theme(G->Floor).Flame);
	G->MulticastFeed(TEXT("Le coffre-fort ne s'ouvre qu'à la dynamite : renvoyez celle des bandits"), FLinearColor(1.f, 0.8f, 0.35f));
}

void AArcGameMode::StartTrainWave()
{
	AArcGameState* G = GS();
	const FTrainWave& V = TrainPlan[FMath::Clamp(TrainWave, 0, TrainWaves - 1)];
	++TrainWave;
	bWaitingNext = false;
	G->Phase = EArcPhase::Fight;
	G->PhaseEnd = 0.0;
	const int32 More = V.More * (FMath::Max(1, NumHeroes(false)) - 1);
	Queue.Reset();
	for (int32 i = 0; i < V.Revolvers + More - More / 3; ++i) Queue.Add(EArcMonsterKind::BanditRevolver);
	for (int32 i = 0; i < V.Rifles + More / 3; ++i) Queue.Add(EArcMonsterKind::BanditFusil);
	for (int32 i = Queue.Num() - 1; i > 0; --i) Queue.Swap(i, FMath::RandRange(0, i));
	for (int32 i = 0; i < V.Bombers; ++i) Queue.Insert(EArcMonsterKind::BanditDynamite, FMath::Max(0, Queue.Num() - 2 - 3 * i)); // la file se vide par la fin : le premier arrive tôt
	TrainRiders = V.Riders + (NumHeroes(false) - 1) / 2;
	TrainCarts = V.Carts;
	TrainRiderCd = 2.f;
	TrainDynamiteCd = 6.f;
	RoomFoes = Queue.Num() + TrainRiders + TrainCarts * CartCrew;
	SpawnCd = 0.5f;
	TrainShow = TrainWave == 1 ? ArcTrainCine::Wait : 0.f; // les tout premiers cavaliers : on les voit arriver
	bWantLurker = false;
	ChampionsLeft = 0;
	G->MulticastAnnounce(FString::Printf(TEXT("Vague %d sur %d"), FMath::Min(TrainWave, TrainWaves), TrainWaves), V.Word, FLinearColor(1.f, 0.75f, 0.4f));
}

float AArcGameMode::TrainGroupY() const
{
	double Sum = 0.0;
	int32 N = 0;
	for (const AArcHero* H : Heroes()) if (!H->IsDead()) { Sum += H->GetActorLocation().Y; ++N; }
	return N > 0 ? float(Sum / N) : 0.f;
}

AActor* AArcGameMode::SpawnTrainRider(bool bCart, float Late)
{
	using namespace ArcTrain;
	// un chariot vient toujours du côté de la caméra : de l'autre, les wagons hauts le cacheraient ; ceux qu'on filme aussi
	const float Mid = TrainGroupY();
	float Side = !bCart && Late <= 0.f && FMath::RandBool() ? 1.f : -1.f;
	const float Edge = HalfLong - 500.f, Pad = bCart ? 260.f : 150.f;
	// loin des rampes et du coffre : on saute à bord là où le plancher est libre
	auto Clear = [&Side, Pad](float Y)
	{
		for (const FRise& R : Rises) if (R.X * Side > 0.f && Y > FMath::Min(R.TopY, R.Foot()) - Pad && Y < FMath::Max(R.TopY, R.Foot()) + Pad) return false;
		if (Side > 0.f && Train[CarAt(Y)].bDeck) return false; // le mur du fond d'un wagon à étage le cacherait
		return Side > 0.f || FMath::Abs(Y - VaultY) > VaultR + Pad;
	};
	float Y = Mid;
	for (int32 Try = 0; Try < 20; ++Try)
	{
		if (Try == 10) Side = -1.f; // pas de place au fond : du côté de la caméra
		// ses chevaux sont 6 m devant lui : un peu en arrière du groupe, l'attelage entier est à l'image
		Y = FMath::Clamp(Mid + (bCart ? FMath::FRandRange(-500.f - 40.f * Try, 150.f + 40.f * Try) : FMath::FRandRange(-1500.f, 1500.f)), -Edge, Edge);
		if (Clear(Y)) break;
	}
	const EArcMonsterKind K = FMath::FRand() < 0.35f ? EArcMonsterKind::BanditFusil : EArcMonsterKind::BanditRevolver;
	// du côté du fond, l'étage d'une galerie avance jusqu'au bord : c'est là-haut qu'on s'agrippe
	FVector Board = AArcArena::Safe(FVector(Side * (HalfWide - 110.f), Y, Side > 0.f ? 600.f : 0.f), AArcMonster::Def(K).Radius + 10.f);
	Board.Z = AArcArena::FloorHeight(Board);
	const FVector Lane(Side * LaneX, Y, RailZ - 20.f);
	if (bCart) return AArcChariot::Spawn(GetWorld(), Lane, Board, 90.f, HealthScale(), DamageScale(), CartCrew);
	return AArcBandit::SpawnRider(GetWorld(), K, Lane, Board, 90.f, HealthScale(), DamageScale(), Late);
}

void AArcGameMode::ShowTrainRiders()
{
	TrainShow = 0.f;
	const AArcBandit* First = nullptr;
	AArcBandit* Star = nullptr;
	for (int32 i = 0; i < 2 && TrainRiders > 0; ++i)
	{
		AArcBandit* B = Cast<AArcBandit>(SpawnTrainRider(false, ArcTrainCine::Late));
		if (!B) break;
		--TrainRiders;
		if (!First || B->GetRide().Start < First->GetRide().Start) { First = B; Star = B; } // celui de tête
	}
	TrainRiderCd = 4.f;
	if (!Star) return;
	FArcScene S;
	S.Id = TEXT("train_cavaliers");
	S.bFoesAct = true; // ils galopent ; aucun ne tire avant d'être à la hauteur du train
	for (const ArcCine::FShot& P : ArcTrainCine::Shots())
	{
		FArcShot& Shot = S.Shots.AddDefaulted_GetRef();
		Shot.On = Star;
		Shot.Time = P.Time;
		Shot.From = FVector(P.From.X, P.From.Y, P.From.Z);
		Shot.To = FVector(P.To.X, P.To.Y, P.To.Z);
		Shot.LookFrom = FVector(P.LookFrom.X, P.LookFrom.Y, P.LookFrom.Z);
		Shot.LookTo = FVector(P.LookTo.X, P.LookTo.Y, P.LookTo.Z);
		Shot.FovFrom = P.FovFrom;
		Shot.FovTo = P.FovTo;
		Shot.Slow = P.Slow;
		Shot.Shake = P.Shake;
	}
	AArcCine::Play(GetWorld(), S);
}

int32 AArcGameMode::UpdateTrain(float DeltaSeconds)
{
	AArcGameState* G = GS();
	const bool bOpen = Vault && Vault->IsOpen();
	if (bOpen && !G->bTreasureFound)
	{
		G->bTreasureFound = true;
		G->MulticastAnnounce(TEXT("Le coffre est ouvert !"), TEXT("Plus que les bandits"), FLinearColor(1.f, 0.85f, 0.3f));
	}
	// le pont arrive : ceux qui galopent sautent à bord, et personne d'autre ne rattrape le train avant l'autre rive
	const ArcTrain::FDrive D = UArcTrain::Drive(this);
	const double Dist = D.DistAt(Arc::Now(this));
	const float V = D.SpeedAt(Arc::Now(this));
	const float Mid = TrainGroupY();
	if (TrainShow > 0.f)
	{
		// les bandits à pied attendent que les premiers cavaliers soient passés à l'image ; il leur faut du sable, derrière aussi
		TrainShow -= DeltaSeconds;
		if (ArcTrain::HasLanes(Dist, 13.f * V, Mid) && ArcTrain::HasLanes(Dist, 0.f, Mid - 7000.f)) ShowTrainRiders();
		SpawnCd = FMath::Max(SpawnCd, 0.5f);
		return TrainRiders + TrainCarts * CartCrew;
	}
	if (AArcCine::IsPlaying(GetWorld())) SpawnCd = FMath::Max(SpawnCd, 0.5f);
	const bool bCart = TrainCarts > 0 && (TrainRiders == 0 || TrainRiders % 2 == 0); // le chariot n'arrive ni le premier, ni le dernier
	const bool bLanes = ArcTrain::HasLanes(Dist, (bCart ? 17.f : 11.f) * V, Mid);
	if (ArcTrain::HasLanes(Dist, 4.5f * V, Mid)) TrainNoLane = 0.f;
	else
	{
		if (TrainNoLane <= 0.f) AArcBandit::ClearLanes(GetWorld());
		TrainNoLane += DeltaSeconds;
		if (TrainNoLane > 20.f && TrainRiders + TrainCarts > 0) // resté sur le pont : ceux qui manquent arrivent à pied, la vague peut finir
		{
			for (int32 i = TrainRiders + TrainCarts * CartCrew; i > 0; --i) Queue.Add(EArcMonsterKind::BanditRevolver);
			TrainRiders = TrainCarts = 0;
			SpawnCd = 0.f;
		}
	}
	TrainRiderCd -= DeltaSeconds;
	if (TrainRiders + TrainCarts > 0 && TrainRiderCd <= 0.f && bLanes)
	{
		int32 Alive = 0;
		for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It) if (!It->IsDead() && !It->IsServant()) ++Alive;
		TrainRiderCd = 1.f; // trop de monde, ou pas de place à côté du train : on réessaie
		if (Alive + (bCart ? CartCrew - 1 : 0) <= ArcJeu::MaxAlive(G->Round, NumHeroes(false)) && SpawnTrainRider(bCart))
		{
			--(bCart ? TrainCarts : TrainRiders);
			TrainRiderCd = bCart ? 9.f : 4.f;
		}
	}
	const int32 Coming = TrainRiders + TrainCarts * CartCrew;
	if (TrainWave < TrainWaves || bOpen) return Coming;
	// dernière vague et coffre fermé : il faut toujours quelqu'un qui apporte de la dynamite
	bool bBomber = Queue.Contains(EArcMonsterKind::BanditDynamite);
	for (TActorIterator<AArcMonster> It(GetWorld()); It && !bBomber; ++It) bBomber = !It->IsDead() && !It->IsServant() && It->Kind == EArcMonsterKind::BanditDynamite;
	TrainDynamiteCd = bBomber ? 5.f : TrainDynamiteCd - DeltaSeconds;
	if (TrainDynamiteCd <= 0.f)
	{
		TrainDynamiteCd = 5.f;
		Queue.Add(EArcMonsterKind::BanditDynamite);
		SpawnCd = 0.f;
	}
	return Coming + (bBomber ? 0 : 1); // celui qui va venir compte déjà : la vague ne finit pas sans lui
}

void AArcGameMode::EndTrainWave()
{
	AArcGameState* G = GS();
	const double T = Arc::Now(this);
	const bool bLast = TrainWave >= TrainWaves, bStop = TrainWave % TrainLegs == 0;
	bWaitingNext = true;
	G->Phase = EArcPhase::Intermission;
	NextPhase = T + 6.0;
	G->PhaseEnd = bStop ? 0.0 : NextPhase; // la gare vient quand la voie s'y prête : le compte à rebours commence à quai
	TrainStop = bStop ? 1 : 0;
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
	if (!bLast)
	{
		G->MulticastAnnounce(TEXT("Vague repoussée"), TEXT("D'autres arrivent au galop"), FLinearColor(1.f, 0.85f, 0.4f));
		return;
	}
	bTrainOver = true;
	const int32 N = FMath::Max(1, NumHeroes(false));
	for (int32 i = 0; i < N; ++i) DropRandomItem(FVector(0.f, TrainGroupY() + (i - (N - 1) * 0.5f) * 130.f, 0.f), FMath::FRand() < 0.35f);
	G->MulticastAnnounce(TEXT("Le train est sauvé"), TEXT("Ramassez le butin : le terminus approche"), FLinearColor(1.f, 0.85f, 0.3f));
}

void AArcGameMode::UpdateStation()
{
	AArcGameState* G = GS();
	UWorld* W = GetWorld();
	const double T = Arc::Now(this);
	for (AArcHero* H : Heroes()) if (H->IsDead()) H->Revive(ReturnPoint(H->PlayerSlot, H));
	if (TrainStop == 1)
	{
		// d'abord la vitesse de croisière, quel que soit le cran du levier : le freinage est calculé pour elle
		if (UArcTrain::Notch(this) != EArcTrainNotch::Cruise) UArcTrain::Order(W, EArcTrainNotch::Cruise);
		const ArcTrain::FDrive D = UArcTrain::Drive(this);
		if (T < NextPhase || T < D.Settled() + 0.1) return;
		UArcTrain::OrderStation(W, TrainGroupY());
		TrainStop = 2;
		return;
	}
	if (TrainStop == 2)
	{
		if (!UArcTrain::InStation(this)) return;
		TrainStop = 3;
		NextPhase = T + StationStay;
		G->PhaseEnd = NextPhase;
		const float Y = G->TrainOrder.QuayY;
		AArcArena::SetQuay(W, true, Y);
		// pendant que l'image montre la gare, ceux qui sont loin rejoignent le tapis : ensuite, tout le monde tient à l'image avec le marchand
		int32 Place = 0;
		for (AArcHero* H : Heroes())
		{
			if (H->IsDead() || H->IsOverboard() || FMath::Abs(H->GetActorLocation().Y - Y) < ArcTrain::QuayNear) continue;
			FVector To = AArcArena::Safe(FVector(-220.f, Y + (Place++ - 1.5f) * 120.f, 0.f), 50.f);
			To.Z = AArcArena::FloorHeight(To) + H->GetSimpleCollisionHalfHeight() + 10.f;
			H->TeleportTo(To, H->GetActorRotation(), false, true);
			H->ClientResetMove();
		}
		AArcShop::OpenAt(W, FVector(ArcTrain::HalfWide + 520.f, Y, 0.f), TrainWave / TrainLegs + TrainReturn);
		// quelques caisses à briser, aux deux bouts du quai
		const struct { float X, Y; EArcCasse Kind; } Goods[] = { { 860.f, -1500.f, EArcCasse::Caisse }, { 830.f, -1360.f, EArcCasse::Tonneau }, { 700.f, -1490.f, EArcCasse::Tonneau }, { 850.f, 1380.f, EArcCasse::Caisse }, { 860.f, 1530.f, EArcCasse::Caisse }, { 720.f, 1500.f, EArcCasse::Tonneau } };
		for (const auto& C : Goods) AArcCasse::Spawn(W, FVector(ArcTrain::HalfWide + C.X, Y + C.Y, 0.f), 180.f + FMath::FRandRange(-20.f, 20.f), C.Kind, 2);
		G->MulticastAnnounce(bTrainOver ? TEXT("Terminus") : TEXT("Arrêt en gare"), TEXT("Le marchand est au bout du tapis rouge"), FLinearColor(1.f, 0.85f, 0.4f));
		for (AArcHero* H : Heroes()) H->Heal(H->GetMaxHealth());
		bTrainCards = false;
		return;
	}
	const double Left = NextPhase - T;
	if (!bTrainCards && Left < StationStay - ArcTrain::ShowTime)
	{
		bTrainCards = true;
		for (AArcHero* H : Heroes()) H->ServerLevelUp(); // la gare s'est montrée ; le jeu s'arrête et chacun choisit sa carte
	}
	if (!bTrainOver && Left < 7.0 && Left + GetWorld()->GetDeltaSeconds() >= 7.0) G->MulticastAnnounce(TEXT("En voiture !"), TEXT("Le train repart"), FLinearColor(1.f, 0.75f, 0.4f));
	if (Left > 0.0) return;
	TrainStop = 0;
	if (bTrainOver) return; // le retour à la tour range tout (StartRound)
	AArcArena::SetQuay(W, false, 0.f); // d'abord : sinon une place « libre » pourrait être sur le quai
	BoardTrain();
	UArcTrain::Order(W, EArcTrainNotch::Cruise);
	TrainShut = T + 7.0;
	NextPhase = T + 7.0;
	G->PhaseEnd = NextPhase;
}

void AArcGameMode::BoardTrain()
{
	auto Aboard = [](const AActor* A, float Pad)
	{
		const FVector L = A->GetActorLocation();
		FVector To = AArcArena::Safe(FVector(ArcTrain::HalfWide - 130.f, L.Y, 0.f), Pad);
		To.Z = AArcArena::FloorHeight(To);
		return To;
	};
	auto Left = [](const AActor* A) { return A->GetActorLocation().X > ArcTrain::HalfWide - 40.f; };
	for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
	{
		if (!Left(*It) || It->IsDead() || It->IsOutboard()) continue;
		const FVector To = Aboard(*It, 60.f) + FVector(0, 0, It->GetSimpleCollisionHalfHeight() + 10.f);
		It->TeleportTo(To, It->GetActorRotation(), false, true);
		if (AArcHero* H = Cast<AArcHero>(*It)) H->ClientResetMove();
	}
	for (TActorIterator<AArcPickup> It(GetWorld()); It; ++It) if (Left(*It)) It->SetActorLocation(Aboard(*It, 50.f) + FVector(0, 0, 60.f));
	for (TActorIterator<AArcZone> It(GetWorld()); It; ++It) if (Left(*It)) It->Destroy();
}

void AArcGameMode::CloseQuay()
{
	TrainShut = 0.0;
	AArcShop::Close(GetWorld());
	for (TActorIterator<AArcCasse> It(GetWorld()); It; ++It) if (It->GetActorLocation().X > ArcTrain::HalfWide) It->Destroy();
}

void AArcGameMode::LeaveTrain()
{
	AArcGameState* G = GS();
	const int32 Home = FMath::Max(1, TrainReturn);
	bTrainOver = false;
	TrainWave = 0;
	GoToFloor(Home);
	G->Round = (Home - 1) * RoundsPerFloor; // la suivante est la première salle de cet étage
}

void AArcGameMode::ClearTrain()
{
	if (Vault) Vault->Destroy();
	Vault = nullptr;
	TrainRiders = TrainCarts = TrainStop = 0;
	TrainShow = 0.f;
	TrainShut = 0.0;
	for (TActorIterator<AArcChariot> It(GetWorld()); It; ++It) It->Destroy();
	for (TActorIterator<AArcDynamite> It(GetWorld()); It; ++It) It->Destroy();
}
