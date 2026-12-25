#include "ArcGameMode.h"
#include "ArcBalanceCore.h"
#include "ArcGameState.h"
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
#include "ArcBosses.h"
#include "ArcMicacael.h"
#include "ArcForgeron.h"
#include "ArcPeintre.h"
#include "ArcChampion.h"
#include "ArcPickup.h"
#include "ArcRules.h"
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

void AArcGameMode::StartPlay()
{
	Super::StartPlay();
	// laisse le temps à la cinématique d'ouverture (~29 s, on peut la passer)
	NextPhase = Arc::Now(this) + 32.0;
	bWaitingNext = true;
	if (AArcGameState* G = GS())
	{
		G->Phase = EArcPhase::Intermission;
		G->PhaseEnd = NextPhase;
	}
	RefreshOil();
	SpawnTreasure();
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
	const FVector Home = AArcArena::HeroSpawn(Slot, GS() ? GS()->Room : 0);
	const UArcCouch* Couch = UArcCouch::Get(this);
	if (!Couch || !Couch->IsActive()) return Home;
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

float AArcGameMode::HealthScale() const
{
	const int32 R = GS() ? GS()->Round : 1;
	return ArcBalance::FoeHealth(R, NumHeroes(false));
}

float AArcGameMode::DamageScale() const
{
	const int32 R = GS() ? GS()->Round : 1;
	return ArcBalance::FoeDamage(R);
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
	const int32 Count = ArcBalance::FoeCount(N, NumHeroes(false));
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
	// Points de vie voulus pour un héros seul, étage par étage ; +45 % par joueur de plus, +60 % à chaque nouvelle tour.
	const float Lives[] = { 8400.f, 8400.f, 13600.f, 4200.f, 24600.f }; // étage 4 : la mesure des toiles du peintre, qui a son propre multiplicateur (Peintre::LifeBoost)
	const int32 Kind = AArcArena::Theme(G->Floor).Kind;
	const float Life = Lives[FMath::Clamp(Kind, 0, 4)] * (1.f + 0.45f * FMath::Max(0, NumHeroes(false) - 1)) * (1.f + 0.6f * ((FMath::Max(1, G->Floor) - 1) / 5));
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
		G->MulticastAnnounce(TEXT("Micacaël"), TEXT("« Merde » : fuyez ! « Nutella » : attrapez !"), FLinearColor(0.85f, 0.55f, 0.25f));
	}
	else if (Kind == 3)
	{
		// il met lui-même en jeu ce qui sort de ses toiles, et choisit la barre de vie à montrer ; ni barre ni sbires à lui tant qu'il est là-haut
		AArcPeintre::Open(W, Life, DM, HealthScale(), DamageScale(), NumHeroes(false));
		G->Boss = nullptr;
		G->BossName = FString();
		G->MulticastAnnounce(TEXT("Le Peintre"), TEXT("Hors d'atteinte : battez ses toiles"), FLinearColor(1.f, 0.72f, 0.3f));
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
	for (int32 i = 0; i < 4 + NumHeroes(false); ++i) Queue.Add(EArcMonsterKind::Gobelin);
	SpawnCd = 4.f;
}

void AArcGameMode::SpawnFromQueue()
{
	if (Queue.Num() == 0) return;
	int32 Alive = 0;
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && !It->IsServant()) ++Alive;
	}
	const int32 Burst = FMath::Min3(ArcBalance::Burst(NumHeroes(false)), Queue.Num(), FMath::Max(0, ArcBalance::MaxAlive(GS() ? GS()->Round : 1, NumHeroes(false)) - Alive));
	const int32 Room = GS() ? GS()->Room : 0;
	const TArray<FVector> Land = AArcArena::MonsterSpawns(Room);
	const TArray<FVector> Water = AArcArena::WaterSpawns(Room);
	// une arrivée à l'écart des héros : la map est petite, on ne veut pas de monstre qui surgit sur eux
	auto Pick = [this](const TArray<FVector>& From)
	{
		FVector Best = From[FMath::RandRange(0, From.Num() - 1)];
		float BestD = -1.f;
		for (int32 Try = 0; Try < 5; ++Try)
		{
			const FVector P = From[FMath::RandRange(0, From.Num() - 1)];
			float D = 1e9f;
			for (AArcHero* H : Heroes()) if (!H->IsDead()) D = FMath::Min(D, float(FVector::Dist2D(P, H->GetActorLocation())));
			if (D > 1100.f) return P;
			if (D > BestD) { BestD = D; Best = P; }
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
		ArcPack::EMood Mood = bFight && FMath::FRand() < 0.12f ? ArcPack::EMood::Distrait : ArcPack::EMood::Chasse;
		if (bWantLurker && bFight && !bAqua && K != EArcMonsterKind::Ogre)
		{
			bWantLurker = false;
			Mood = ArcPack::EMood::Cache;
			std::vector<ArcPack::FPrey> Preys;
			for (AArcHero* H : Heroes()) if (!H->IsDead()) Preys.push_back({ 0, { float(H->GetActorLocation().X), float(H->GetActorLocation().Y) } });
			const ArcMap::FPt Spot = ArcPack::HideSpot(AArcArena::Plan(), Preys, AArcMonster::Def(K).Radius, uint32(FMath::Rand()));
			P = FVector(Spot.X, Spot.Y, AArcArena::FloorHeight(FVector(Spot.X, Spot.Y, 0.f)));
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
	bWaitingNext = true;
	G->Phase = EArcPhase::Intermission;
	const bool bBossNext = G->Room + 1 == ArcMap::BossRoom;
	G->MulticastAnnounce(FString::Printf(TEXT("Salle %d terminée"), G->Room + 1), bBossNext ? TEXT("Ramassez le butin : le boss est derrière la porte") : TEXT("Ramassez le butin, puis passez la porte"), FLinearColor(1.f, 0.85f, 0.4f));

	UArcRelicBag::PayAll(GetWorld(), ArcShop::CoinRound);

	// butin : un objet par héros, près de la sortie
	const int32 N = FMath::Max(1, NumHeroes(false));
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
			H->Heal(H->GetMaxHealth() * 0.4f);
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

void AArcGameMode::SkipIntroWait()
{
	AArcGameState* G = GS();
	if (!G || G->Round > 0 || !bWaitingNext) return;
	NextPhase = FMath::Min(NextPhase, Arc::Now(this) + 10.0);
	G->PhaseEnd = NextPhase;
}

void AArcGameMode::ResetRun()
{
	AArcGameState* G = GS();
	bRestartAsked = false;
	Queue.Reset();
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It) It->Destroy();
	for (TActorIterator<AArcZone> It(GetWorld()); It; ++It) It->Destroy();
	if (AArcElements* El = AArcElements::Get(GetWorld())) El->ClearAll();
	for (TActorIterator<AArcPickup> It(GetWorld()); It; ++It) It->Destroy();
	if (G)
	{
		// la nouvelle map d'abord : le point de réveil des héros en dépend
		G->Floor = 1;
		G->Room = 0;
		G->OpenGate = -1;
		G->bPassage = false;
		G->MapSeed = int32(FPlatformTime::Cycles() & 0xFFFFFF);
		G->RebuildArena();
	}
	// nouveaux héros : on repart de zéro (on rechoisit sa classe)
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (!PC) continue;
		if (AArcPlayerState* S = PC->GetPlayerState<AArcPlayerState>()) S->ResetScore();
		if (APawn* P = PC->GetPawn()) P->Destroy();
		RestartPlayer(PC);
	}
	RespawnAt.Reset();
	BossesBeaten = 0;
	if (Stairs) { Stairs->Destroy(); Stairs = nullptr; }
	AArcShop::Close(GetWorld());
	if (G)
	{
		G->Round = 0;
		G->Boss = nullptr;
		G->Phase = EArcPhase::Intermission;
		G->bStairsOpen = false;
		G->bTreasureFound = false;
	}
	SpawnTreasure();
	NextPhase = Arc::Now(this) + 10.0;
	if (G) G->PhaseEnd = NextPhase;
	bWaitingNext = true;
	RefreshOil();
}

void AArcGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateChoicePause();
	AArcGameState* G = GS();
	if (!G || GetWorld()->IsPaused()) return;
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

	if (G->Phase == EArcPhase::Descent)
	{
		UpdateDescent(DeltaSeconds);
		return;
	}

	if (bWaitingNext)
	{
		// personne n'a encore choisi son héros : la première manche attend, sinon on meurt devant l'écran de choix
		if (G->Round == 0 && NumHeroes(false) > 0 && !Heroes().ContainsByPredicate([](const AArcHero* H) { return !H->NeedsClassChoice(); }))
		{
			NextPhase = FMath::Max(NextPhase, T + 12.0);
			G->PhaseEnd = NextPhase;
		}
		if (G->OpenGate >= 0) UpdateDoor();
		else if (T >= NextPhase) StartRound(G->Round + 1);
		return;
	}

	SpawnCd -= DeltaSeconds;
	if (SpawnCd <= 0.f && Queue.Num() > 0)
	{
		SpawnFromQueue();
		SpawnCd = G->Phase == EArcPhase::Boss ? 12.f : 3.f;
	}

	int32 Alive = 0;
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && !It->IsServant() && It->Kind != EArcMonsterKind::Tentacule) ++Alive;
	}
	G->EnemiesLeft = Alive + Queue.Num();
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
		if (!At) { RespawnAt.Add(C, T + 12.0); continue; }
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
	if (!AArcIntro::IsPlaying(GetWorld()) && !bMenu)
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
	else if (Cmd == TEXT("stuff"))
	{
		for (AArcHero* Each : Heroes()) Each->DebugKit(Arg.IsEmpty() ? 10 : FCString::Atoi(*Arg));
	}
	else if (Cmd == TEXT("manche"))
	{
		for (TActorIterator<AArcMonster> It(W); It; ++It) It->Destroy();
		if (G) G->Boss = nullptr;
		// après la salle du boss, la suivante est à l'étage du dessus
		if (G && Arg.IsEmpty() && G->Round > 0 && G->Round % RoundsPerFloor == 0) GoToFloor(G->Floor + 1);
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
	else if (Cmd == TEXT("classe") && H)
	{
		H->SetClass(FName(*Arg.ToLower()));
	}
	else if (Cmd == TEXT("magasin"))
	{
		// de quoi tout essayer : la dernière salle de l'étage, comme après le boss
		if (!G) return;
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
	if (!G->bTreasureFound)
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
		if (DescendHold >= 2.5f) GoToFloor(G->Floor + 1);
	}
	else
	{
		DescendHold = 0.f;
	}
}

void AArcGameMode::ClearFloor()
{
	Queue.Reset();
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
	G->MulticastAnnounce(FString::Printf(TEXT("Étage %d"), G->Floor), AArcArena::FloorName(G->Floor), AArcArena::Theme(G->Floor).Flame);
	G->MulticastFeed(TEXT("Un coffre est caché quelque part : cherchez le X sur la carte"), FLinearColor(1.f, 0.8f, 0.35f));
}
