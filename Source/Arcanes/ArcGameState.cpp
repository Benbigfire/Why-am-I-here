#include "ArcGameState.h"
#include "ArcFx.h"
#include "ArcHUD.h"
#include "ArcArena.h"
#include "ArcCharacterBase.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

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
}

void AArcGameState::BeginPlay()
{
	Super::BeginPlay();
	// Le décor statique est construit sur chaque machine (pas répliqué). L'eau et les zones viennent du serveur.
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Arena = GetWorld()->SpawnActor<AArcArena>(AArcArena::StaticClass(), FTransform::Identity, P);
}

static AArcHUD* LocalHUD(const UWorld* W)
{
	if (!W) return nullptr;
	APlayerController* PC = W->GetFirstPlayerController();
	return PC ? Cast<AArcHUD>(PC->GetHUD()) : nullptr;
}

void AArcGameState::MulticastBurst_Implementation(FVector Loc, float Radius, FLinearColor Color)
{
	AArcFx::Burst(GetWorld(), Loc, Radius, Color);
}

void AArcGameState::MulticastRing_Implementation(FVector Loc, float Radius, FLinearColor Color)
{
	AArcFx::Ring(GetWorld(), Loc, Radius, Color);
}

void AArcGameState::MulticastBeam_Implementation(FVector A, FVector B, FLinearColor Color, bool bZigzag)
{
	AArcFx::Beam(GetWorld(), A, B, Color, 0.28f, bZigzag, bZigzag ? 14.f : 30.f);
	if (bZigzag) AArcFx::Beam(GetWorld(), A, B, FLinearColor::White, 0.15f, true, 6.f);
}

void AArcGameState::MulticastTelegraph_Implementation(FVector Loc, float Radius, float Life)
{
	AArcFx::Telegraph(GetWorld(), Loc, Radius, Life);
}

void AArcGameState::MulticastTelegraphLine_Implementation(FVector A, FVector B, float Width, float Life)
{
	AArcFx::TelegraphLine(GetWorld(), A, B, Width, Life);
}

void AArcGameState::MulticastSplash_Implementation(FVector Loc, float Radius)
{
	AArcFx::Splash(GetWorld(), Loc, Radius, FLinearColor(0.5f, 0.75f, 1.f));
}

void AArcGameState::MulticastPillar_Implementation(FVector Loc, float Radius, FLinearColor Color)
{
	AArcFx::Pillar(GetWorld(), Loc, Radius, Color);
}

void AArcGameState::MulticastText_Implementation(FVector Loc, const FString& Text, FLinearColor Color, bool bBig)
{
	if (AArcHUD* H = LocalHUD(GetWorld())) H->AddWorldText(Loc, Text, Color, bBig);
}

void AArcGameState::MulticastAnnounce_Implementation(const FString& Title, const FString& Sub, FLinearColor Color)
{
	if (AArcHUD* H = LocalHUD(GetWorld())) H->Announce(Title, Sub, Color);
}

void AArcGameState::MulticastFeed_Implementation(const FString& Line, FLinearColor Color)
{
	if (AArcHUD* H = LocalHUD(GetWorld())) H->AddFeed(Line, Color);
}
