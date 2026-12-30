#include "ArcCine.h"
#include "ArcHero.h"
#include "ArcMenu.h"
#include "ArcPlayerController.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/ChildConnection.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "Net/UnrealNetwork.h"

TArray<TWeakObjectPtr<AArcCine>> AArcCine::Playing;
bool AArcCine::bInTests = false;

namespace
{
	const TCHAR* SeenSection = TEXT("ArcScenesVues"); // dans GameUserSettings.ini, propre à cette machine

	ArcCine::FV FromUnreal(const FVector& V) { return { float(V.X), float(V.Y), float(V.Z) }; }
	FVector ToUnreal(const ArcCine::FV& V) { return FVector(V.X, V.Y, V.Z); }

	/** Le sol sous lui. */
	FVector FeetOf(const AActor& A) { return A.GetActorLocation() - FVector(0.f, 0.f, A.GetSimpleCollisionHalfHeight()); }

	/** La machine d'un joueur : nul pour celle du serveur ; deux joueurs du même canapé, en ligne, partagent la leur. */
	const void* MachineOf(const APlayerController* PC)
	{
		UNetConnection* C = PC && !PC->IsLocalController() ? PC->GetNetConnection() : nullptr;
		if (UChildConnection* Child = Cast<UChildConnection>(C)) C = Child->Parent;
		return C;
	}
}

AArcCine::AArcCine()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(5.f);
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork; // après tous les déplacements : celui qu'on suit ne tremble pas
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AArcCine::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AArcCine, Scene, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AArcCine, StartClock, COND_InitialOnly);
	DOREPLIFETIME(AArcCine, bDone);
}

AArcCine* AArcCine::Play(UWorld* W, const FArcScene& InScene, TFunction<void(bool)> OnEnd)
{
	if (!W || W->GetNetMode() == NM_Client) return nullptr;
	if (AArcCine* Old = Get(W)) Old->Finish(true);
	const bool bMuted = UArcMenu::IsTestRun() && !bInTests;
	AArcCine* C = InScene.Shots.Num() > 0 && !bMuted ? W->SpawnActorDeferred<AArcCine>(StaticClass(), FTransform::Identity, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn) : nullptr;
	if (!C)
	{
		if (OnEnd) OnEnd(true);
		return nullptr;
	}
	C->Scene = InScene;
	for (FArcShot& S : C->Scene.Shots)
	{
		S.bFollows = S.On != nullptr;
		if (!S.On) continue;
		S.Base = FeetOf(*S.On);
		S.BaseYaw = float(S.On->GetActorRotation().Yaw);
	}
	C->Ended = MoveTemp(OnEnd);
	C->FinishSpawning(FTransform::Identity);
	for (TActorIterator<AArcHero> It(W); It; ++It) It->ClientResetMove(); // un déplacement demandé avant ne reprend pas après
	return C;
}

AArcCine* AArcCine::Get(const UWorld* W)
{
	for (const TWeakObjectPtr<AArcCine>& P : Playing)
	{
		AArcCine* C = P.Get();
		if (C && C->GetWorld() == W && !C->bReleased) return C;
	}
	return nullptr;
}

bool AArcCine::HoldsFoes(const UWorld* W)
{
	const AArcCine* C = Get(W);
	return C && !C->Scene.bFoesAct;
}

void AArcCine::Stop(UWorld* W)
{
	AArcCine* C = Get(W);
	if (C && C->HasAuthority()) C->Finish(true, false);
}

void AArcCine::BeginPlay()
{
	Super::BeginPlay();
	Playing.RemoveAll([](const TWeakObjectPtr<AArcCine>& P) { return !P.IsValid(); });
	if (bDone) { bReleased = true; return; } // arrivé juste après la fin
	Playing.Add(this);
	Clock = StartClock;
	if (GetNetMode() == NM_DedicatedServer) return;

	if (GConfig) GConfig->GetBool(SeenSection, *Scene.Id.ToString(), bSeen, GGameUserSettingsIni);
	if (const APlayerController* PC = GetWorld()->GetFirstPlayerController(); PC && PC->PlayerCameraManager)
	{
		const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
		const FVector Ahead = PC->PlayerCameraManager->GetCameraRotation().Vector();
		const float Far = Ahead.Z < -0.05 ? FMath::Clamp(float(Eye.Z / -Ahead.Z), 500.f, 6000.f) : 2000.f; // ce qu'on regardait était à peu près au sol
		Game = { FromUnreal(Eye), FromUnreal(Eye + Ahead * Far), PC->PlayerCameraManager->GetFOVAngle() };
	}
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Cam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, P);
	if (Cam) Cam->GetCameraComponent()->bConstrainAspectRatio = false;
	MoveCamera();
}

ArcCine::FShot AArcCine::Placed(int32 i)
{
	FArcShot& S = Scene.Shots[i];
	ArcCine::FShot Out;
	Out.Time = S.Time;
	Out.FovFrom = S.FovFrom;
	Out.FovTo = S.FovTo;
	Out.Glide = S.Glide;
	Out.Slow = S.Slow;
	Out.Shake = S.Shake;
	FTransform At = FTransform::Identity;
	if (S.bFollows)
	{
		if (IsValid(S.On))
		{
			S.Base = FeetOf(*S.On); // s'il disparaît, la caméra reste où il était
			S.BaseYaw = float(S.On->GetActorRotation().Yaw);
		}
		At = FTransform(FRotator(0.f, S.BaseYaw, 0.f), S.Base);
	}
	Out.From = FromUnreal(At.TransformPosition(S.From));
	Out.To = FromUnreal(At.TransformPosition(S.To));
	Out.LookFrom = FromUnreal(At.TransformPosition(S.LookFrom));
	Out.LookTo = FromUnreal(At.TransformPosition(S.LookTo));
	return Out;
}

void AArcCine::MoveCamera()
{
	if (!Cam) return;
	TArray<ArcCine::FShot> Shots;
	for (int32 i = 0; i < Scene.Shots.Num(); ++i) Shots.Add(Placed(i));
	const ArcCine::FView V = ArcCine::At(Shots, Clock, Game);
	const FVector Eye = ToUnreal(V.Eye);
	Cam->SetActorLocationAndRotation(Eye, (ToUnreal(V.Look) - Eye).Rotation());
	Cam->GetCameraComponent()->SetFieldOfView(V.Fov);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (PC && PC->IsLocalController() && PC->GetViewTarget() != Cam.Get()) PC->SetViewTarget(Cam);
	}
}

void AArcCine::SetSpeed(float Speed)
{
	AWorldSettings* World = GetWorld()->GetWorldSettings();
	if (!World || FMath::IsNearlyEqual(UGameplayStatics::GetGlobalTimeDilation(this), Speed, Speed >= 1.f ? 0.0001f : 0.01f)) return;
	UGameplayStatics::SetGlobalTimeDilation(this, Speed);
	World->ForceNetUpdate(); // au ralenti, les envois du serveur le sont aussi
}

void AArcCine::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bReleased) return;
	const AWorldSettings* World = GetWorld()->GetWorldSettings();
	const float Speed = World ? FMath::Max(0.01f, World->GetEffectiveTimeDilation()) : 1.f;
	Clock += FMath::Min(DeltaSeconds / Speed, ArcCine::StepMax);
	if (HasAuthority())
	{
		StartClock = Clock;
		// tous ceux qui jouent encore l'ont demandé : quelqu'un a pu partir entre-temps
		if (Votes.Num() > 0)
		{
			bool bAll = true;
			for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
			{
				const APlayerController* PC = It->Get();
				if (PC && PC->GetPawn() && PC->PlayerState && !PC->PlayerState->IsABot()) bAll &= Votes.Contains(MachineOf(PC));
			}
			if (bAll) { Finish(true); return; }
		}
		if (Clock >= GetLength()) { Finish(false); return; }
		SetSpeed(ArcCine::Speed(Scene.Shots, Clock));
	}
	MoveCamera();
}

void AArcCine::Press(AArcPlayerController* PC)
{
	if (bReleased || !Skip.Press(Clock, bSeen) || bVoted || !PC) return;
	bVoted = true;
	if (HasAuthority()) Vote(PC);
	else PC->ServerSkipScene();
}

void AArcCine::Vote(const APlayerController* PC)
{
	if (HasAuthority() && !bDone) Votes.AddUnique(MachineOf(PC)); // compté à la prochaine image
}

AArcCine::EHint AArcCine::GetHint() const
{
	if (bVoted) return EHint::Waiting;
	if (Skip.IsWarning(Clock)) return EHint::Again;
	return bSeen && Clock > ArcCine::Deaf ? EHint::Once : EHint::None;
}

void AArcCine::Finish(bool bSkipped, bool bTell)
{
	if (bDone) return;
	bDone = true;
	SetSpeed(1.f);
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It) It->Spare(1.f); // le temps de retrouver son héros des yeux
	Release();
	ForceNetUpdate();
	SetLifeSpan(3.f); // que tout le monde apprenne la fin
	const TFunction<void(bool)> Tell = MoveTemp(Ended);
	Ended = nullptr;
	if (bTell && Tell) Tell(bSkipped); // en dernier : elle peut lancer la scène suivante
}

void AArcCine::OnRep_Done()
{
	if (bDone && HasActorBegunPlay()) Release();
}

void AArcCine::Release()
{
	if (bReleased) return;
	bReleased = true;
	Playing.Remove(this);
	if (GetNetMode() == NM_DedicatedServer) return;
	if (GConfig && !bSeen && !Scene.Id.IsNone())
	{
		GConfig->SetBool(SeenSection, *Scene.Id.ToString(), true, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	const float Back = FMath::Max(0.f, Scene.Back);
	if (const UWorld* W = GetWorld(); W && !W->bIsTearingDown)
	{
		// à plusieurs sur le même canapé, la caméra commune reprend la main d'elle-même dès l'image suivante
		for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			if (PC && PC->IsLocalController() && PC->GetViewTarget() == Cam.Get() && PC->GetPawn()) PC->SetViewTargetWithBlend(PC->GetPawn(), Back, VTBlend_Cubic);
		}
	}
	if (IsValid(Cam)) Cam->SetLifeSpan(Back + 1.f); // le temps du fondu
}

void AArcCine::EndPlay(const EEndPlayReason::Type Reason)
{
	if (HasAuthority() && !bDone && Reason == EEndPlayReason::Destroyed) SetSpeed(1.f);
	Release();
	Super::EndPlay(Reason);
}
