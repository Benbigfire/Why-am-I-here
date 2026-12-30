#include "ArcGameState.h"
#include "ArcVoix.h"
#include "ArcDeblocage.h"
#include "ArcFx.h"
#include "ArcVitrine.h"
#include "ArcEssaiAth.h"
#include "ArcPate.h"
#include "ArcHUD.h"
#include "ArcArena.h"
#include "ArcReglages.h"
#include "ArcReglagesEnJeu.h"
#include "ArcCharacterBase.h"
#include "ArcWater.h"
#include "ArcCasse.h"
#include "ArcElements.h"
#include "ArcSound.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

/** Tous les HUD de cette machine : en couch coop, chacun a le sien quand l'écran est coupé. */
static void ForLocalHUDs(const UWorld* W, TFunctionRef<void(AArcHUD&)> Do)
{
	if (!W) return;
	for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		AArcHUD* HUD = PC && PC->IsLocalController() ? Cast<AArcHUD>(PC->GetHUD()) : nullptr;
		if (HUD) Do(*HUD);
	}
}

void AArcGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcGameState, Round);
	DOREPLIFETIME(AArcGameState, EnemiesLeft);
	DOREPLIFETIME(AArcGameState, Phase);
	DOREPLIFETIME(AArcGameState, PhaseEnd);
	DOREPLIFETIME(AArcGameState, Boss);
	DOREPLIFETIME(AArcGameState, BossName);
	DOREPLIFETIME(AArcGameState, BestRound);
	DOREPLIFETIME(AArcGameState, Floor);
	DOREPLIFETIME(AArcGameState, bTreasureFound);
	DOREPLIFETIME(AArcGameState, bStairsOpen);
	DOREPLIFETIME(AArcGameState, Room);
	DOREPLIFETIME(AArcGameState, OpenGate);
	DOREPLIFETIME(AArcGameState, bPassage);
	DOREPLIFETIME(AArcGameState, OnStairs);
	DOREPLIFETIME(AArcGameState, NeededOnStairs);
	DOREPLIFETIME(AArcGameState, ChoiceSeconds);
	DOREPLIFETIME(AArcGameState, OpenClasses);
	DOREPLIFETIME(AArcGameState, MapSeed);
	DOREPLIFETIME(AArcGameState, TrainOrder);
	DOREPLIFETIME(AArcGameState, Storm);
	DOREPLIFETIME(AArcGameState, VillageDone);
	DOREPLIFETIME(AArcGameState, VillageStep);
	DOREPLIFETIME(AArcGameState, VillageFree);
	DOREPLIFETIME(AArcGameState, VillageFlee);
	DOREPLIFETIME(AArcGameState, VillageScene);
	DOREPLIFETIME(AArcGameState, VillageRisen);
	DOREPLIFETIME(AArcGameState, Elements);
	DOREPLIFETIME(AArcGameState, BossSettings);
}

void AArcGameState::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (HasAuthority()) ArcBossPage::Rendre(); // on quitte la partie d'un ami : ses réglages ne restent pas
	UArcReglages::AppliquerTout(); // sur chaque machine : les annonces au sol et les animations s'en servent aussi
	if (!HasAuthority()) return; // les clients reçoivent la graine
	// avant l'arrivée du premier joueur : son point de réveil dépend du plan
	MapSeed = int32(FPlatformTime::Cycles() & 0xFFFFFF);
	OpenClasses = ArcDeblocage::Read();
	AArcArena::SetMap(MapSeed, Floor);
	ShareBossSettings();
}

void AArcGameState::ShareBossSettings()
{
	if (HasAuthority() && GetNetMode() != NM_Standalone) BossSettings = ArcBossPage::Toutes();
}

void AArcGameState::OnRep_BossSettings()
{
	ArcBossPage::Recevoir(BossSettings);
}

void AArcGameState::BeginPlay()
{
	Super::BeginPlay();
	// Le décor statique est construit sur chaque machine (pas répliqué). L'eau et les zones viennent du serveur.
	RebuildArena();
	if (HasAuthority())
	{
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Elements = GetWorld()->SpawnActor<AArcElements>(AArcElements::StaticClass(), FTransform::Identity, P);
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Ambience = GetWorld()->SpawnActor<AArcAmbience>(AArcAmbience::StaticClass(), FTransform::Identity, P);
#if !UE_BUILD_SHIPPING
		AArcVitrine::StartIfAsked(GetWorld());
		AArcEssaiAth::StartIfAsked(GetWorld());
#endif
	}
}

void AArcGameState::OnRep_Floor()
{
	if (HasActorBegunPlay()) RebuildArena();
}

void AArcGameState::RebuildArena(bool bAnew)
{
	UWorld* W = GetWorld();
	if (!W) return;
	if (!bAnew && Arena && Arena->Floor == Floor && Arena->Seed == MapSeed) return;
	AArcArena::SetMap(MapSeed, Floor);
	const bool bChanged = Arena != nullptr;
	if (Arena) Arena->Destroy();
	if (HasAuthority())
	{
		// l'eau est répliquée : le serveur la recrée avec le nouvel étage
		for (TActorIterator<AArcWater> It(W); It; ++It) It->Destroy();
		for (TActorIterator<AArcCasse> It(W); It; ++It) It->Destroy();
		AArcPate::Clear(W);
	}
	const FTransform T = FTransform::Identity;
	Arena = W->SpawnActorDeferred<AArcArena>(AArcArena::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Arena)
	{
		Arena->Floor = Floor;
		Arena->Seed = MapSeed;
		Arena->FinishSpawning(T);
	}
	if (bChanged)
	{
		ForLocalHUDs(W, [&](AArcHUD& H) { H.OnFloorChanged(Floor); });
		ArcSound::Play2D(this, EArcSfx::Descend, 0.9f);
	}
}


void AArcGameState::MulticastBurst_Implementation(FVector Loc, float Radius, FLinearColor Color)
{
	AArcFx::Burst(GetWorld(), Loc, Radius, Color);
	ArcSound::Play(this, Radius > 140.f ? EArcSfx::Boom : EArcSfx::Thump, Loc, FMath::Clamp(Radius / 250.f, 0.35f, 1.f));
}

void AArcGameState::MulticastRing_Implementation(FVector Loc, float Radius, FLinearColor Color)
{
	AArcFx::Ring(GetWorld(), Loc, Radius, Color);
	ArcSound::Play(this, EArcSfx::Thump, Loc, 0.6f);
}

void AArcGameState::MulticastWhirl_Implementation(FVector Loc, float Radius, FLinearColor Color, bool bBlades)
{
	AArcFx::Whirl(GetWorld(), Loc, Radius, Color, bBlades);
	ArcSound::Play(this, EArcSfx::Thump, Loc, 0.6f);
}

void AArcGameState::MulticastSlash_Implementation(FVector Loc, FVector_NetQuantizeNormal Dir, float Range, float AngleDeg, FLinearColor Color)
{
	AArcFx::Slash(GetWorld(), Loc, Dir, Range, AngleDeg, Color);
}

void AArcGameState::MulticastCone_Implementation(FVector Loc, FVector_NetQuantizeNormal Dir, float Range, float AngleDeg, FLinearColor Color)
{
	AArcFx::Cone(GetWorld(), Loc, Dir, Range, AngleDeg, Color);
	ArcSound::Play(this, EArcSfx::Boom, Loc, 0.8f);
}

void AArcGameState::MulticastBeam_Implementation(FVector A, FVector B, FLinearColor Color, bool bZigzag)
{
	AArcFx::Beam(GetWorld(), A, B, Color, 0.28f, bZigzag, bZigzag ? 14.f : 30.f);
	if (bZigzag) AArcFx::Beam(GetWorld(), A, B, FLinearColor::White, 0.15f, true, 6.f);
	ArcSound::Play(this, bZigzag ? EArcSfx::Zap : EArcSfx::Whoosh, (A + B) * 0.5f, 0.9f);
	if (bZigzag && FVector::Dist(A, B) > 900.f) ArcSound::Play(this, EArcSfx::Thunder, B, 0.7f);
}

void AArcGameState::MulticastTelegraph_Implementation(FVector Loc, float Radius, float Life, FLinearColor Color)
{
	AArcFx::Telegraph(GetWorld(), Loc, Radius, Life, Color);
}

void AArcGameState::MulticastEraseTelegraph_Implementation(FVector Loc)
{
	AArcFx::EraseTelegraph(GetWorld(), Loc);
}

void AArcGameState::MulticastTelegraphLine_Implementation(FVector A, FVector B, float Width, float Life)
{
	AArcFx::TelegraphLine(GetWorld(), A, B, Width, Life);
}

void AArcGameState::MulticastSplash_Implementation(FVector Loc, float Radius)
{
	AArcFx::Splash(GetWorld(), Loc, Radius, FLinearColor(0.5f, 0.75f, 1.f));
	ArcSound::Play(this, EArcSfx::Splash, Loc, FMath::Clamp(Radius / 200.f, 0.4f, 1.f));
}

void AArcGameState::MulticastChain_Implementation(FVector A, FVector B, FLinearColor Color)
{
	AArcFx::Chain(GetWorld(), A, B, Color);
	ArcSound::Play(this, EArcSfx::Whoosh, A, 0.8f);
}

void AArcGameState::MulticastSurf_Implementation(FVector Feet, FVector_NetQuantizeNormal Dir, float Range, float Time, float Width, FLinearColor Color)
{
	AArcFx::Surf(GetWorld(), Feet, Dir, Range, Time, Width, Color);
}

void AArcGameState::MulticastPillar_Implementation(FVector Loc, float Radius, FLinearColor Color)
{
	AArcFx::Pillar(GetWorld(), Loc, Radius, Color);
	ArcSound::Play(this, EArcSfx::Summon, Loc, 0.45f);
}

void AArcGameState::MulticastText_Implementation(FVector Loc, const FString& Text, FLinearColor Color, bool bBig)
{
	ForLocalHUDs(GetWorld(), [&](AArcHUD& H) { H.AddWorldText(Loc, Text, Color, bBig); });
}

void AArcGameState::MulticastDamage_Implementation(AArcCharacterBase* Victim, FVector Loc, float Amount, FLinearColor Color, AArcCharacterBase* By, bool bDot)
{
	ForLocalHUDs(GetWorld(), [&](AArcHUD& H) { H.AddDamage(Victim, Loc, Amount, Color, By, bDot); });
	if (!bDot) ArcVoix::Hurt(Victim, Loc, Amount);
}

void AArcGameState::MulticastAnnounce_Implementation(const FString& Title, const FString& Sub, FLinearColor Color)
{
	ForLocalHUDs(GetWorld(), [&](AArcHUD& H) { H.Announce(Title, Sub, Color); });
	ArcSound::Play2D(this, EArcSfx::Gong, 0.7f);
}

void AArcGameState::MulticastFeed_Implementation(const FString& Line, FLinearColor Color)
{
	ForLocalHUDs(GetWorld(), [&](AArcHUD& H) { H.AddFeed(Line, Color); });
}

void AArcGameState::MulticastSound_Implementation(EArcSfx Sfx, FVector Loc, float Volume, bool b2D)
{
	if (b2D) ArcSound::Play2D(this, Sfx, Volume);
	else ArcSound::Play(this, Sfx, Loc, Volume);
}

void AArcGameState::MulticastCue_Implementation(FName Name, FVector Loc, float Volume)
{
	ArcSound::Cue(this, *Name.ToString(), Loc, Volume);
}
