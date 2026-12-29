#include "ArcCoffreFort.h"
#include "ArcDynamiteCore.h"
#include "ArcFx.h"
#include "ArcModel.h"
#include "ArcRelics.h"
#include "ArcSound.h"
#include "ArcTypes.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"

AArcCoffreFort::AArcCoffreFort()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	Block = CreateDefaultSubobject<UBoxComponent>(TEXT("Bloc"));
	Block->SetupAttachment(RootComponent);
	Block->SetBoxExtent(FVector(85.f, 98.f, 104.f));
	Block->SetRelativeLocation(FVector(0, 0, 104.f));
	Block->SetCollisionProfileName(TEXT("BlockAll"));
	Block->SetCanEverAffectNavigation(false);
	Shake = CreateDefaultSubobject<USceneComponent>(TEXT("Secousse"));
	Shake->SetupAttachment(RootComponent);
}

AArcCoffreFort* AArcCoffreFort::Spawn(UWorld* W, const FVector& Ground, float Yaw)
{
	if (!W) return nullptr;
	const FTransform T(FRotator(0, Yaw, 0), Ground);
	AArcCoffreFort* S = W->SpawnActorDeferred<AArcCoffreFort>(StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!S) return nullptr;
	S->Needed = uint8(FMath::Clamp(ArcDyna::SafeHits, 1, 9));
	S->FinishSpawning(T);
	return S;
}

AArcCoffreFort* AArcCoffreFort::Nearest(const UWorld* W, const FVector& At, float Range)
{
	AArcCoffreFort* Best = nullptr;
	for (TActorIterator<AArcCoffreFort> It(W); It; ++It)
	{
		const float D = FVector::Dist2D(At, It->GetActorLocation());
		if (!It->IsOpen() && D < Range) { Range = D; Best = *It; }
	}
	return Best;
}

void AArcCoffreFort::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcCoffreFort, Hits);
	DOREPLIFETIME(AArcCoffreFort, Needed);
}

FVector AArcCoffreFort::Front() const { return GetActorLocation() + GetActorForwardVector() * 125.f + FVector(0, 0, 20.f); }

void AArcCoffreFort::BeginPlay()
{
	Super::BeginPlay();
	if (IsOpen()) { Since = 100.f; bSpilled = true; } // un joueur qui arrive plus tard le trouve déjà ouvert
	if (GetNetMode() == NM_DedicatedServer) return;
	Body = UArcModel::Build(this, Shake, TEXT("train_coffre_fort"), 1.3f); // la taille des autres pièces du train
	if (!Body)
	{
		Arc::AddPart(this, Shake, TEXT("Cube"), FVector(0, 0, 104), FVector(1.7f, 1.95f, 2.08f), FRotator::ZeroRotator, FLinearColor(0.12f, 0.15f, 0.2f));
		Arc::AddPart(this, Shake, TEXT("Cylinder"), FVector(87, 0, 110), FVector(0.65f, 0.65f, 0.1f), FRotator(90, 0, 0), FLinearColor(1.f, 0.7f, 0.2f), 1.f);
	}
	Light = NewObject<UPointLightComponent>(this);
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(FVector(140, 0, 115));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(0.f);
	Light->SetAttenuationRadius(700.f);
	Light->SetLightColor(FLinearColor(1.f, 0.72f, 0.25f));
	Light->SetCastShadows(false);
	Arc::SoftLight(Light);
	Light->RegisterComponent();
}

void AArcCoffreFort::Blast()
{
	if (!HasAuthority() || IsOpen()) return;
	++Hits;
	ForceNetUpdate();
	OnRep_Hits();
}

void AArcCoffreFort::OnRep_Hits()
{
	Since = 0.f;
	if (GetNetMode() == NM_DedicatedServer) return;
	if (!ArcSound::Cue(this, TEXT("coffre_fort_coup"), GetActorLocation())) ArcSound::Play(this, EArcSfx::Anvil, GetActorLocation());
	// des éclats de métal sautent
	if (AArcFx* F = AArcFx::Spawn(GetWorld(), GetActorLocation(), 1.f))
	{
		for (int32 i = 0; i < 9; ++i)
		{
			const FVector Dir = FRotator(0, GetActorRotation().Yaw + FMath::FRandRange(-75.f, 75.f), 0).Vector();
			FArcFxPart& C = F->Add(TEXT("eclat"), FVector(0, 0, 90) + Dir * 60.f, FVector(FMath::FRandRange(0.12f, 0.24f)), FLinearColor(0.3f, 0.34f, 0.42f), 0.1f, FMath::FRandRange(0.6f, 0.95f));
			C.Velocity = Dir * FMath::FRandRange(150.f, 420.f) + FVector(0, 0, FMath::FRandRange(250.f, 560.f));
			C.Gravity = 1500.f; C.FloorZ = 4.f; C.From = 0.8f; C.Grow = 0.1f;
			C.Spin = FRotator(FMath::FRandRange(-700.f, 700.f), 0, FMath::FRandRange(-700.f, 700.f));
		}
	}
}

void AArcCoffreFort::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Was = Since;
	Since += DeltaSeconds;
	const float Part = float(Hits) / FMath::Max(1, int32(Needed));
	if (IsOpen() && Was < ArcDyna::Spin && Since >= ArcDyna::Spin)
	{
		if (HasAuthority() && !bPaid)
		{
			bPaid = true;
			UArcRelicBag::PayAll(GetWorld(), ArcDyna::SafeCoins);
		}
		SpillCoins();
	}
	if (GetNetMode() == NM_DedicatedServer || (Was > 8.f && bSpilled == IsOpen())) return; // plus rien ne bouge
	const ArcDyna::FSafePose P = IsOpen() ? ArcDyna::Open(Since) : ArcDyna::Shut(Part, Since);
	Shake->SetRelativeLocation(FVector(0, 0, P.Hop));
	Shake->SetRelativeRotation(FRotator(-P.Pitch, 0, P.Roll));
	Shake->SetRelativeScale3D(FVector(P.Wide, P.Wide, P.High));
	if (Body)
	{
		// la charnière est à la gauche du coffre : la porte part de sa droite et s'ouvre vers l'avant
		Body->Pose(TEXT("porte"), FRotator(0.f, -P.Door, P.Sag));
		Body->Pose(TEXT("volant"), FRotator(0.f, 0.f, P.Wheel));
		// noirci par les explosions
		Arc::SetColor(Body->BodyMID, FMath::Lerp(FLinearColor::White, FLinearColor(0.5f, 0.47f, 0.45f), IsOpen() ? 0.6f : 0.6f * Part), 0.f);
	}
	if (Light) Light->SetIntensity(120.f * (IsOpen() ? P.Glow : 0.f));
}

void AArcCoffreFort::SpillCoins()
{
	if (bSpilled) return;
	bSpilled = true;
	if (GetNetMode() == NM_DedicatedServer) return;
	if (!ArcSound::Cue(this, TEXT("coffre_fort_ouvre"), GetActorLocation())) ArcSound::Play(this, EArcSfx::ChestOpen, GetActorLocation());
	AArcFx* F = AArcFx::Spawn(GetWorld(), GetActorLocation(), 1.7f);
	if (!F) return;
	for (int32 i = 0; i < 30; ++i)
	{
		const FVector Dir = FRotator(0, GetActorRotation().Yaw + FMath::FRandRange(-55.f, 55.f), 0).Vector();
		FArcFxPart& C = F->Add(TEXT("boule"), GetActorForwardVector() * 60.f + FVector(0, 0, FMath::FRandRange(40.f, 120.f)), FVector(0.19f, 0.19f, 0.055f), FLinearColor(1.f, 0.62f, 0.1f), 0.4f, FMath::FRandRange(0.9f, 1.3f), i * 0.013f);
		C.Velocity = Dir * FMath::FRandRange(120.f, 480.f) + FVector(0, 0, FMath::FRandRange(260.f, 700.f));
		C.Gravity = 1500.f; C.FloorZ = 4.f; C.From = 0.6f; C.Grow = 0.1f; C.To = 0.6f;
		C.Spin = FRotator(FMath::FRandRange(300.f, 700.f), 0, FMath::FRandRange(-300.f, 300.f));
	}
}
