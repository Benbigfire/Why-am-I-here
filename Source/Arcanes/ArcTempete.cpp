#include "ArcTempete.h"
#include "Arcanes.h"
#include "ArcArena.h"
#include "ArcCharacterBase.h"
#include "ArcClay.h"
#include "ArcDeck.h"
#include "ArcGameState.h"
#include "ArcOuest.h"
#include "ArcOuestCore.h"
#include "ArcSound.h"
#include "ArcTrain.h"
#include "ArcTypes.h"
#include "ArcVillageCore.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWave.h"

/** Nommé : les fichiers sont compilés ensemble. */
namespace Tempete
{
	constexpr int32 NumGrains = 150, NumGrainsFast = 80; // le second : éclairage allégé (Steam Deck)
	constexpr int32 NumPuffs = 22;
	constexpr int32 RaysPerFrame = 16;                   // chaque grain relancé en demande deux ou trois
	constexpr float NearEye = 900.f;                     // plus près, un grain cacherait le jeu
	constexpr float Bounce = 0.45f, PuffLife = 0.6f;
	constexpr float RoomEdge = 24.f;                     // les murs de la pièce, comptés avec elle
	const FLinearColor Sand(0.8f, 0.5f, 0.28f);          // la couleur du sable, avant la lumière

	bool Solid(const UWorld* W, const FVector& A, const FVector& B, FHitResult& Hit)
	{
		return W->LineTraceSingleByObjectType(Hit, A, B, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(ArcTempete), false));
	}

	UAudioComponent* Loop(UWorld* W, const TCHAR* Name)
	{
		USoundWave* S = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Arc/Sons/SON_%s.SON_%s"), Name, Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!S) return nullptr;
		S->bLooping = true;
		return UGameplayStatics::CreateSound2D(W, S, 1.f, 1.f, 0.f, nullptr, false, false);
	}

	void Volume(UAudioComponent* A, float To)
	{
		if (!IsValid(A)) return;
		if (To < 0.004f)
		{
			if (A->IsPlaying()) A->Stop();
			return;
		}
		A->SetVolumeMultiplier(To);
		if (!A->IsPlaying()) A->Play(FMath::FRandRange(0.f, 15.f)); // pas toujours le même début
	}
}

// ------------------------------------------------------------------------------------------------
// Quand
// ------------------------------------------------------------------------------------------------

bool UArcTempete::CanBlow() { return AArcArena::IsVillage() || AArcArena::IsTrain() || AArcArena::IsOuest(); }

bool UArcTempete::DoesSupportWorldType(const EWorldType::Type WorldType) const { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }

TStatId UArcTempete::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UArcTempete, STATGROUP_Tickables);
}

bool UArcTempete::Launch(UWorld* W, int32 Kind, float Seconds, bool bQuick)
{
	AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	if (!G || !G->HasAuthority() || !CanBlow()) return false;
	const double T = Arc::Now(W);
	if (Kind <= ArcTempete::None || Kind >= ArcTempete::Kinds)
	{
		G->Storm.Life = FMath::Min(G->Storm.Life, float(T - G->Storm.Began) + ArcTempete::Fall); // elle retombe, sans coupure
		return true;
	}
	FArcStorm S;
	S.Kind = uint8(Kind);
	S.bQuick = bQuick;
	S.Life = Seconds > 0.f ? Seconds : ArcTempete::Life(Kind, FMath::FRand());
	S.Began = T;
	G->Storm = S;
	UE_LOG(LogArcanes, Display, TEXT("Tempete : %s, %.0f s"), Kind == ArcTempete::Big ? TEXT("grosse") : TEXT("moderee"), S.Life);
	return true;
}

/** La suivante des trois : aucune, modérée, grosse. */
static int32 StormAfter(const UWorld* W)
{
	const AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	const bool bOn = G && G->Storm.Kind != ArcTempete::None && Arc::Now(W) < G->Storm.Began + G->Storm.Life - ArcTempete::Fall;
	return ((bOn ? int32(G->Storm.Kind) : 0) + 1) % ArcTempete::Kinds;
}

const TCHAR* UArcTempete::DebugNext(const UWorld* W)
{
	const TCHAR* const Names[ArcTempete::Kinds] = { TEXT("L'arrêter"), TEXT("Modérée"), TEXT("Grosse") };
	return CanBlow() ? Names[StormAfter(W)] : TEXT("Dans l'Ouest");
}

bool UArcTempete::Debug(UWorld* W, const FString& Which)
{
	const FString Low = Which.ToLower();
	const int32 Kind = Low.StartsWith(TEXT("mod")) ? int32(ArcTempete::Mild) : Low.StartsWith(TEXT("gro")) ? int32(ArcTempete::Big) : Low.IsEmpty() ? StormAfter(W) : int32(ArcTempete::None);
	return Launch(W, Kind, ArcTempete::TestLife, true);
}

void UArcTempete::Direct(AArcGameState& G)
{
	const double T = Arc::Now(&G);
	if (G.Floor != SeenFloor || G.MapSeed != SeenSeed)
	{
		SeenFloor = G.Floor;
		SeenSeed = G.MapSeed;
		NextAt = -1.0;
		G.Storm = FArcStorm();
	}
	if (!CanBlow()) return;
	if (G.Storm.Kind != ArcTempete::None)
	{
		if (T < G.Storm.Began + G.Storm.Life) return;
		LastKind = G.Storm.Kind;
		G.Storm = FArcStorm();
		NextAt = T + ArcTempete::Calm(FMath::FRand());
	}
	if (NextAt < 0.0) NextAt = T + FMath::FRandRange(ArcTempete::FirstMin, ArcTempete::FirstMax);
	if (T < NextAt || G.Phase == EArcPhase::Defeat) return;
	if (UArcTrain::Opening(&G) > 0.f || UArcTrain::InStation(&G)) return; // le départ et les gares se montrent par temps clair
	Launch(G.GetWorld(), ArcTempete::Next(LastKind, FMath::FRand()));
}

void UArcTempete::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* W = GetWorld();
	AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	if (!G) return;
	if (G->HasAuthority()) Direct(*G);
	if (W->GetNetMode() != NM_DedicatedServer) Show(*G, DeltaTime);
}

void UArcTempete::Deinitialize()
{
	Stage = nullptr; // il part avec le monde
	Close();
	Super::Deinitialize();
}

// ------------------------------------------------------------------------------------------------
// Ce qu'on voit et entend
// ------------------------------------------------------------------------------------------------

void UArcTempete::Close()
{
	if (IsValid(WindLoop)) WindLoop->Stop();
	if (IsValid(SandLoop)) SandLoop->Stop();
	if (IsValid(Stage)) Stage->Destroy();
	Stage = nullptr;
	Fog = nullptr;
	FogPaint = nullptr;
	GrainMesh = PuffMesh = nullptr;
	WindLoop = SandLoop = nullptr;
	Grains.Reset();
	Puffs.Reset();
	Now = ArcTempete::FLook();
}

UInstancedStaticMeshComponent* UArcTempete::Swarm(const TCHAR* Piece, int32 Num, const FLinearColor& Color, float& OutUnit)
{
	UStaticMesh* Mesh = ArcClay::Mesh(Piece);
	if (!Mesh) return nullptr;
	OutUnit = 0.5f / FMath::Max(1.f, float(Mesh->GetBounds().BoxExtent.GetMax()));
	UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(Stage);
	I->SetStaticMesh(Mesh);
	I->SetMobility(EComponentMobility::Movable);
	I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	I->SetGenerateOverlapEvents(false);
	I->SetCanEverAffectNavigation(false);
	I->SetCastShadow(false);
	I->SetReceivesDecals(false);
	I->SetupAttachment(Stage->GetRootComponent());
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(ArcClay::Material(), I);
	Arc::SetColor(M, Color, 0.15f);
	I->SetMaterial(0, M);
	I->RegisterComponent();
	TArray<FTransform> None;
	None.Init(FTransform(FQuat::Identity, FVector(0.f, 0.f, -9000.f), FVector(0.001f)), Num);
	I->AddInstances(None, false);
	I->SetVisibility(false);
	return I;
}

void UArcTempete::Open(const AArcGameState& G)
{
	UWorld* W = GetWorld();
	FActorSpawnParameters P;
	P.ObjectFlags |= RF_Transient;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Stage = W->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, P);
	if (!Stage) return;
	USceneComponent* Root = NewObject<USceneComponent>(Stage);
	Root->SetMobility(EComponentMobility::Movable);
	Stage->SetRootComponent(Root);
	Root->RegisterComponent();

	if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Arc/Effets/M_Tempete.M_Tempete"), nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		FLinearColor Known;
		bMask = M->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Demi")), Known);
		if (!bMask) UE_LOG(LogArcanes, Warning, TEXT("Tempete : M_Tempete trop ancienne, relancer Art/importer_tempete.py"));
		Fog = NewObject<UPostProcessComponent>(Stage);
		Fog->SetupAttachment(Root);
		Fog->bUnbound = true;
		Fog->Priority = 1.f;
		FogPaint = UMaterialInstanceDynamic::Create(M, Fog);
		Fog->Settings.AddBlendable(FogPaint.Get(), 1.f);
		Fog->bEnabled = false;
		Fog->RegisterComponent();
	}
	else UE_LOG(LogArcanes, Warning, TEXT("Tempete : M_Tempete absent, lancer Art/importer_tempete.py"));

	const int32 Num = UArcDeck::IsFast() ? Tempete::NumGrainsFast : Tempete::NumGrains;
	GrainMesh = Swarm(TEXT("miette"), Num, Tempete::Sand * 1.15f, GrainUnit);
	PuffMesh = Swarm(TEXT("fumee"), Tempete::NumPuffs, Tempete::Sand, PuffUnit);
	Grains.SetNum(Num);
	Puffs.SetNum(Tempete::NumPuffs);
	bEmpty = true;

	WindLoop = Tempete::Loop(W, TEXT("tempete_vent_boucle"));
	SandLoop = Tempete::Loop(W, TEXT("tempete_sable_boucle"));
	if (!WindLoop) UE_LOG(LogArcanes, Warning, TEXT("Tempete : sons absents, lancer Art/importer_sons.py"));

	const ArcTempete::FDir D = ArcTempete::Wind(AArcArena::IsTrain());
	Wind = FVector(D.X, D.Y, 0.f);
}

void UArcTempete::Show(const AArcGameState& G, float Dt)
{
	if (!CanBlow())
	{
		if (Stage) Close();
		return;
	}
	if (!IsValid(Stage)) Open(G);
	if (!Stage) return;

	// où sont la caméra et le héros de ce joueur ; écran coupé : la plus éloignée des deux vues
	float Far = 0.f, Low = 1e9f, North = -1e9f;
	bool bCellar = false;
	Cabin = INDEX_NONE;
	const UArcOuest* West = AArcArena::IsOuest() ? UArcOuest::Get(GetWorld()) : nullptr;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		if (!PC || !PC->IsLocalController() || !PC->PlayerCameraManager) continue;
		const APawn* P = PC->GetPawn();
		if (!P) continue;
		Far = FMath::Max(Far, float(FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(), P->GetActorLocation())));
		North = FMath::Max(North, float(P->GetActorLocation().X));
		bCellar |= AArcArena::CellarAt(P->GetActorLocation()) >= 0;
		if (West) for (int32 k = 0; k < int32(AArcArena::Plan().Houses.size()) && Cabin == INDEX_NONE; ++k) if (West->IsInside(k)) Cabin = k;
		CabinEye = PC->PlayerCameraManager->GetCameraLocation();
		if (const AArcCharacterBase* C = Cast<AArcCharacterBase>(P)) Low = FMath::Min(Low, C->GetFeetZ());
	}
	if (Far > 0.f) Focus = FMath::Clamp(Far, 1200.f, 20000.f);
	if (Low < 1e8f) Feet = FMath::FInterpTo(Feet, Low, Dt, 4.f);
	bInside = bCellar || (AArcArena::IsVillage() && AArcArena::LockedRoom() > ArcVillage::Street);

	const float K = ArcTempete::Ramp(G.Storm.Kind, float(Arc::Now(&G) - G.Storm.Began), G.Storm.Life, G.Storm.bQuick);
	const bool bFight = G.Phase == EArcPhase::Fight || G.Phase == EArcPhase::Boss;
	Fight = FMath::FInterpTo(Fight, bFight ? 1.f : 0.f, Dt, 1.2f);
	ArcTempete::FLook Goal = ArcTempete::At(G.Storm.Kind, K, Fight);
	// la gare, le train qui arrive et le plan d'ouverture restent visibles : c'est vers eux qu'on va
	float Clear = FMath::Max(UArcTrain::Opening(&G), UArcTrain::Showing(&G));
	if (AArcArena::IsVillage()) Clear = FMath::Max(Clear, ArcTempete::Smooth((North - ArcVillage::HallFrom) / (ArcVillage::HallTo - ArcVillage::HallFrom)));
	Goal.Near *= 1.f + 0.6f * Clear;
	Goal.Far *= 1.f + 1.2f * Clear;
	Goal.Full *= 1.f - 0.45f * Clear;

	const float Go = 1.f - FMath::Exp(-Dt / 0.9f);
	const auto Ease = [Go](float& A, float B) { A += (B - A) * Go; };
	Ease(Now.Force, Goal.Force); Ease(Now.Near, Goal.Near); Ease(Now.Far, Goal.Far); Ease(Now.Full, Goal.Full); Ease(Now.Low, Goal.Low);
	Ease(Now.Grains, Goal.Grains); Ease(Now.Speed, Goal.Speed); Ease(Now.Wind, Goal.Wind); Ease(Now.Sand, Goal.Sand); Ease(Now.Hit, Goal.Hit);
	Ease(Muffle, bInside || Cabin != INDEX_NONE ? 1.f : 0.f);
	Gust = ArcTempete::Gust(GetWorld()->GetTimeSeconds());

	MoveFog(G, Dt);
	MoveGrains(Dt);
	MoveSound(Dt);
}

void UArcTempete::MoveFog(const AArcGameState& G, float Dt)
{
	const float Pace = Now.Speed * (0.55f + 0.45f * Gust) + (AArcArena::IsTrain() ? ArcTempete::TrainWind : 0.f);
	// la place parcourue, pas la vitesse fois l'heure : une rafale n'y fait pas de saut
	for (int32 i = 0; i < 3; ++i) Slide[i] = FMath::Fmod(Slide[i] + double(Pace * ArcTempete::Pace[i] * Dt / ArcTempete::Tile[i]), 1.0);
	if (!Fog || !FogPaint) return;
	const bool bOn = Now.Force > 0.01f && !bInside && (Cabin == INDEX_NONE || bMask); // une matière importée avant ce masque : aucun brouillard quand on est dedans
	Fog->bEnabled = bOn; // par beau temps, elle ne coûte rien
	if (!bOn) return;

	// le sable est éclairé par le soleil et le ciel du lieu, comme le sol
	FLinearColor Lit = Tempete::Sand;
	if (AActor* Arena = G.Arena)
	{
		const AArcArena* Place = Cast<AArcArena>(Arena);
		const UDirectionalLightComponent* Sun = Place ? Place->GetSun() : nullptr;
		const USkyLightComponent* Sky = Arena->FindComponentByClass<USkyLightComponent>();
		FLinearColor Light = FLinearColor::Black;
		if (Sun) Light += Sun->GetLightColor() * (Sun->Intensity * 0.6f / PI);
		if (Sky) Light += Sky->GetLightColor() * 0.25f;
		Lit = Tempete::Sand * Light;
	}
	FogPaint->SetVectorParameterValue(TEXT("Sable"), Lit);
	FLinearColor Piece(0.f, 0.f, 0.f, 0.f), Half(0.f, 0.f, 0.f, 0.f);
	if (Cabin != INDEX_NONE)
	{
		const ArcMap::FHouse& H = AArcArena::Plan().Houses[Cabin];
		const ArcMap::FPt Mid = ArcOuest::At(H, 0.f, H.Deep * 0.5f);
		Piece = FLinearColor(Mid.X, Mid.Y, FMath::DegreesToRadians(H.Yaw), 0.f);
		Half = FLinearColor(H.Deep * 0.5f + Tempete::RoomEdge, H.Wide * 0.5f + Tempete::RoomEdge, 1.f, 0.f); // l'angle est celui de la façade : d'abord la profondeur
	}
	FogPaint->SetVectorParameterValue(TEXT("Piece"), Piece);
	FogPaint->SetVectorParameterValue(TEXT("Demi"), Half);
	FogPaint->SetVectorParameterValue(TEXT("Vent"), FLinearColor(float(Wind.X), float(Wind.Y), 0.f, 0.f));
	FogPaint->SetVectorParameterValue(TEXT("Glisse"), FLinearColor(float(Slide[0]), float(Slide[1]), float(Slide[2]), 0.f));
	FogPaint->SetScalarParameterValue(TEXT("Force"), Now.Force);
	FogPaint->SetScalarParameterValue(TEXT("Debut"), Now.Near * Focus);
	FogPaint->SetScalarParameterValue(TEXT("Fin"), Now.Far * Focus * (1.12f - 0.12f * Gust)); // une rafale rapproche le mur de sable
	FogPaint->SetScalarParameterValue(TEXT("Plein"), Now.Full);
	FogPaint->SetScalarParameterValue(TEXT("Ras"), Now.Low * Gust);
	FogPaint->SetScalarParameterValue(TEXT("Sol"), Feet);
}

/** Un nouveau grain, vers ce que voit la caméra : de préférence un mur face au vent, sinon il traverse l'image. */
bool UArcTempete::Throw(FGrain& G)
{
	const UWorld* W = GetWorld();
	TArray<const APlayerController*, TInlineAllocator<4>> Eyes;
	for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		if (PC && PC->IsLocalController() && PC->PlayerCameraManager) Eyes.Add(PC);
	}
	if (Eyes.Num() == 0) return false;
	const APlayerCameraManager* Cam = Eyes[FMath::RandRange(0, Eyes.Num() - 1)]->PlayerCameraManager;
	const FVector Eye = Cam->GetCameraLocation();
	const FRotationMatrix Axes(Cam->GetCameraRotation());
	const float Wide = FMath::Tan(FMath::DegreesToRadians(Cam->GetFOVAngle() * 0.5f)), Reach = FMath::Min(Now.Far * Focus, 7000.f);
	const FVector Dir = (Wind + FVector(FMath::FRandRange(-0.08f, 0.08f), FMath::FRandRange(-0.08f, 0.08f), FMath::FRandRange(-0.12f, 0.02f))).GetSafeNormal();
	const float Speed = (Now.Speed + (AArcArena::IsTrain() ? ArcTempete::TrainWind : 0.f)) * FMath::FRandRange(0.75f, 1.2f);

	FVector Aim = FVector::ZeroVector, Face = FVector::ZeroVector;
	bool bFound = false;
	G.bWall = false;
	for (int32 Try = 0; Try < 2 && Rays > 0 && !G.bWall; ++Try)
	{
		const FVector Look = (Axes.GetUnitAxis(EAxis::X) + Axes.GetUnitAxis(EAxis::Y) * (Wide * FMath::FRandRange(-1.f, 1.f)) + Axes.GetUnitAxis(EAxis::Z) * (Wide * 0.6f * FMath::FRandRange(-1.f, 1.f))).GetSafeNormal();
		FHitResult Hit;
		--Rays;
		const bool bHit = Tempete::Solid(W, Eye, Eye + Look * Reach, Hit);
		const float Gap = bHit ? float(Hit.Distance) : FMath::FRandRange(0.6f, 1.4f) * Focus;
		if (Gap < Tempete::NearEye) continue;
		bFound = true;
		if (bHit && FVector::DotProduct(Hit.ImpactNormal, Dir) < -0.25f && FMath::Abs(Hit.ImpactNormal.Z) < 0.5f)
		{
			G.bWall = true;
			Aim = Hit.ImpactPoint;
			Face = Hit.ImpactNormal;
		}
		else Aim = Eye + Look * Gap + (bHit ? FVector(0.f, 0.f, FMath::FRandRange(25.f, 260.f)) : FVector::ZeroVector);
	}
	if (!bFound || Rays <= 0) return false;

	// d'où il vient : aussi loin que l'air est libre
	const float Fly = FMath::FRandRange(0.25f, 0.5f);
	FVector From = Aim - Dir * Speed * Fly;
	FHitResult Back;
	--Rays;
	if (Tempete::Solid(W, Aim - Dir * 8.f, From, Back)) From = Back.ImpactPoint + Dir * 8.f;
	const float Path = float(FVector::Dist(From, Aim));
	if (Path < 90.f) return false;
	G.At = From;
	G.Speed = Dir * Speed;
	G.Wall = Face;
	G.Left = Path / Speed * (G.bWall ? 1.f : 1.8f);
	G.Fade = G.Age = 0.f;
	G.Size = FMath::FRandRange(0.5f, 1.4f);
	G.bLive = true;
	return true;
}

bool UArcTempete::InRoom(const FVector& P) const
{
	if (Cabin == INDEX_NONE) return false;
	const ArcMap::FHouse& H = AArcArena::Plan().Houses[Cabin];
	if (ArcOuest::Gap(H, float(P.X), float(P.Y)) < Tempete::RoomEdge) return true;
	// au-dessus du trottoir, un grain passerait à l'écran devant le plancher
	const double Fall = CabinEye.Z - P.Z;
	if (Fall < 1.0) return false;
	const FVector On = CabinEye + (P - CabinEye) * ((CabinEye.Z - H.Z) / Fall);
	return ArcOuest::Gap(H, float(On.X), float(On.Y)) < Tempete::RoomEdge;
}

void UArcTempete::MoveGrains(float Dt)
{
	if (!GrainMesh || !PuffMesh) return;
	const int32 Want = bInside ? 0 : FMath::RoundToInt(Grains.Num() * Now.Grains * Gust);
	if (Want == 0 && bEmpty) return;
	Dt = FMath::Min(Dt, 0.05f);
	Rays = Tempete::RaysPerFrame;
	NextHit -= Dt;
	int32 Live = 0;
	const FTransform Away(FQuat::Identity, FVector(0.f, 0.f, -9000.f), FVector(0.001f));

	Poses.SetNum(Grains.Num());
	for (int32 i = 0; i < Grains.Num(); ++i)
	{
		FGrain& G = Grains[i];
		if (!G.bLive && i < Want && Rays > 0) Throw(G);
		if (bInside || (G.bLive && InRoom(G.At))) G.bLive = false;
		if (!G.bLive) { Poses[i] = Away; continue; }
		++Live;
		G.Age += Dt;
		if (G.Fade <= 0.f)
		{
			G.Left -= Dt;
			G.At += G.Speed * FMath::Min(Dt, Dt + G.Left); // pas plus loin que le mur
			if (G.Left <= 0.f)
			{
				if (!G.bWall) { G.bLive = false; Poses[i] = Away; continue; }
				// il s'écrase : un petit nuage, un bruit de temps en temps, et il retombe au pied du mur
				if (FMath::FRand() < 0.4f)
				{
					FPuff& P = Puffs[NextPuff++ % Puffs.Num()];
					P.At = G.At + G.Wall * 12.f;
					P.Drift = FVector::VectorPlaneProject(Wind, G.Wall) * 160.f + FVector(0.f, 0.f, 50.f);
					P.Age = 0.f;
					P.Size = FMath::FRandRange(22.f, 46.f);
					P.Yaw = FMath::FRandRange(0.f, 360.f);
				}
				if (NextHit <= 0.f && Now.Hit > 0.05f)
				{
					NextHit = FMath::Min(2.5f, FMath::FRandRange(0.35f, 1.8f) / Now.Hit); // jamais régulier ; borné, sinon le tout premier, faible, ferait taire la suite
					ArcSound::Cue(GetWorld(), TEXT("tempete_frappe"), G.At, FMath::FRandRange(0.45f, 1.f) * Gust, FMath::FRandRange(0.85f, 1.15f));
				}
				G.Speed = FMath::GetReflectionVector(G.Speed, G.Wall) * 0.14f + FMath::VRand() * 90.f + FVector(0.f, 0.f, 110.f);
				G.Fade = Tempete::Bounce;
			}
		}
		else
		{
			G.Fade -= Dt;
			G.Speed.Z -= 950.f * Dt;
			G.At += G.Speed * Dt;
			if (G.Fade <= 0.f) { G.bLive = false; Poses[i] = Away; continue; }
		}
		// en vol, étiré dans le vent ; après le choc, une miette ronde qui rétrécit
		const bool bFly = G.Fade <= 0.f;
		const float In = bFly ? FMath::Min(1.f, G.Age * 12.f) * (G.bWall ? 1.f : FMath::Clamp(G.Left * 10.f, 0.05f, 1.f)) : G.Fade / Tempete::Bounce;
		const float Thick = 4.f * G.Size * GrainUnit * FMath::Max(0.05f, In), Long = bFly ? (18.f + Now.Speed * 0.009f) * G.Size * GrainUnit * FMath::Max(0.05f, In) : Thick * 1.2f;
		Poses[i] = FTransform(G.Speed.ToOrientationQuat(), G.At, FVector(Long, Thick, Thick));
	}
	GrainMesh->BatchUpdateInstancesTransforms(0, Poses, true, true, true);

	Poses.SetNum(Puffs.Num());
	for (int32 i = 0; i < Puffs.Num(); ++i)
	{
		FPuff& P = Puffs[i];
		P.Age += Dt;
		if (P.Age > Tempete::PuffLife || bInside || InRoom(P.At)) { Poses[i] = Away; continue; }
		++Live;
		const float K = P.Age / Tempete::PuffLife;
		P.At += P.Drift * Dt;
		Poses[i] = FTransform(FRotator(0.f, P.Yaw + 60.f * K, 0.f), P.At, FVector(FMath::Max(0.02f, P.Size * PuffUnit * FMath::Sin(PI * FMath::Pow(K, 0.55f)))));
	}
	PuffMesh->BatchUpdateInstancesTransforms(0, Poses, true, true, true);
	const bool bSeen = Live > 0;
	if (bSeen == bEmpty)
	{
		GrainMesh->SetVisibility(bSeen);
		PuffMesh->SetVisibility(bSeen);
	}
	bEmpty = !bSeen;
}

void UArcTempete::MoveSound(float Dt)
{
	// une bourrasque plus forte de temps en temps, à la crête d'une rafale
	NextSquall -= Dt;
	if (NextSquall <= 0.f && Gust > 0.82f && Now.Wind > 0.2f)
	{
		NextSquall = FMath::FRandRange(7.f, 16.f);
		ArcSound::Cue2D(GetWorld(), TEXT("tempete_bourrasque"), Now.Wind * FMath::FRandRange(0.8f, 1.2f) * (1.f - 0.7f * Muffle), FMath::FRandRange(0.9f, 1.1f));
	}
	SoundWait -= Dt;
	if (SoundWait > 0.f) return;
	SoundWait = 0.05f;
	const float Room = ArcSound::GetMaster() * (1.f - 0.55f * Muffle) * (ArcSound::IsDucked() ? 0.5f : 1.f);
	Tempete::Volume(WindLoop, Now.Wind * Gust * Room);
	Tempete::Volume(SandLoop, Now.Sand * Gust * Gust * Room * (1.f - 0.6f * Muffle));
	// à l'intérieur d'un bâtiment, on l'entend souffler derrière les planches
	for (UAudioComponent* A : { WindLoop.Get(), SandLoop.Get() })
	{
		if (!IsValid(A)) continue;
		A->SetLowPassFilterEnabled(Muffle > 0.02f);
		A->SetLowPassFilterFrequency(FMath::Lerp(16000.f, 650.f, FMath::Sqrt(Muffle)));
	}
	if (IsValid(WindLoop)) WindLoop->SetPitchMultiplier(0.92f + 0.14f * Gust);
}
