#include "ArcBonbon.h"
#include "ArcBalanceCore.h"
#include "ArcBonbonCore.h"
#include "ArcDeck.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcModel.h"
#include "ArcMonster.h"
#include "ArcRules.h"
#include "ArcSound.h"
#include "ArcTypes.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"

namespace
{
	FLinearColor CandyHue(float Turns)
	{
		float C[3];
		ArcBonbon::Hue(Turns, C);
		return FLinearColor(C[0], C[1], C[2]);
	}
}

UArcSucre::UArcSucre()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UArcSucre::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UArcSucre, From);
}

AArcHero* UArcSucre::Hero() const { return Cast<AArcHero>(GetOwner()); }

bool UArcSucre::IsOn() const
{
	const AArcHero* H = Hero();
	return H && !H->IsDead() && Arc::Now(this) - From < ArcBonbon::Seconds;
}

float UArcSucre::GetForce() const { return IsOn() ? ArcBonbon::Force(float(Arc::Now(this) - From)) : 0.f; }

float UArcSucre::MoveScale() const { return IsOn() ? ArcBonbon::Speed : 1.f; }

void UArcSucre::Eat()
{
	AArcHero* H = Hero();
	if (!H || !H->HasAuthority() || H->IsDead()) return;
	// déjà sous l'effet : le temps repart, sans refaire le fondu du début
	const double Now = Arc::Now(this);
	From = IsOn() ? Now - ArcBonbon::FadeIn : Now;
	Bumped.Reset();
	if (AArcGameState* G = ArcRules::GS(H))
	{
		G->MulticastText(H->GetActorLocation() + FVector(0.f, 0.f, 150.f), TEXT("Bonbon magique !"), FLinearColor(1.f, 0.82f, 0.3f), true);
		G->MulticastBurst(H->GetActorLocation(), 160.f, CandyHue(0.45f));
	}
	if (!ArcSound::Cue(H, TEXT("bonbon_mange"), H->GetActorLocation())) ArcSound::Play(H, EArcSfx::Guitar, H->GetActorLocation(), 0.9f, 1.5f);
}

void UArcSucre::EndPlay(const EEndPlayReason::Type Reason)
{
	Undress();
	Super::EndPlay(Reason);
}

void UArcSucre::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Tick)
{
	Super::TickComponent(DeltaTime, TickType, Tick);
	AArcHero* H = Hero();
	if (!H) return;
	const bool bOn = IsOn();
	if (bOn != bWas)
	{
		bWas = bOn;
		LookAgain = 0.f;
		if (!bOn) Undress();
		H->UpdateMovementSpeed();
	}
	if (bOn && H->HasAuthority()) Bump();
	if (H->GetNetMode() == NM_DedicatedServer) return;
	if (bOn)
	{
		if ((LookAgain -= DeltaTime) <= 0.f)
		{
			LookAgain = 0.2f;
			Dress();
		}
		const float F = GetForce(), T = GetWorld()->GetTimeSeconds();
		if (Candy)
		{
			if (bReal) Candy->SetScalarParameterValue(TEXT("Force"), F);
			else Arc::SetColor(Candy, FMath::Lerp(FLinearColor::White, CandyHue(T * ArcBonbon::HueSpeed) * 1.5f, F), 0.25f * F);
		}
		if (UArcModel* M = Grown.Get()) M->SetRelativeScale3D(GrownFrom * FMath::Lerp(1.f, ArcBonbon::Grow, F));
		if (Light)
		{
			Light->SetLightColor(CandyHue(T * ArcBonbon::HueSpeed));
			Light->SetIntensity(16.f * F);
		}
	}
	Trail(DeltaTime);
}

void UArcSucre::Bump()
{
	AArcHero* H = Hero();
	const double Now = Arc::Now(this);
	const FVector Me = H->GetActorLocation();
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It)
	{
		AArcMonster* F = *It;
		if (F->IsDead() || !H->IsEnemyOf(F) || F->IsOutboard() || FMath::Abs(F->GetActorLocation().Z - Me.Z) > 220.f) continue;
		if (FVector::Dist2D(F->GetActorLocation(), Me) > F->GetSimpleCollisionRadius() + H->GetSimpleCollisionRadius() + ArcBonbon::Touch) continue;
		double& Last = Bumped.FindOrAdd(F, -1000.0);
		if (Now - Last < ArcBonbon::Again) continue;
		Last = Now;
		FArcHit Hit;
		Hit.Damage = ArcBonbon::Damage * ArcBalance::LevelDamage(H->GetLevel());
		Hit.bHeavy = true;
		Hit.Blast = ArcBonbon::Blast;
		Hit.From = Me;
		F->ReceiveHit(Hit, H);
	}
}

void UArcSucre::Dress()
{
	AArcHero* H = Hero();
	UMaterialInterface* Clay = UArcModel::Clay();
	if (!Clay) return;
	if (!Candy)
	{
		UMaterialInterface* Sugar = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Arc/BD/M_Sucre.M_Sucre"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		bReal = Sugar != nullptr;
		Candy = UMaterialInstanceDynamic::Create(bReal ? Sugar : Clay, this);
		Candy->SetScalarParameterValue(TEXT("Perso"), 1.f);
	}
	TInlineComponentArray<UStaticMeshComponent*> Parts(H);
	for (UStaticMeshComponent* C : Parts)
	{
		// tout ce qui est en pâte, armes et parures comprises ; les ronds au sol et les flammes gardent leur matière
		UMaterialInstanceDynamic* Was = Cast<UMaterialInstanceDynamic>(C->GetMaterial(0));
		if (!Was || Was == Candy || Was->Parent != Clay || Crumbs.Contains(C)) continue;
		Before.Add(C, Was);
		C->SetMaterial(0, Candy);
	}
	UArcModel* M = H->GetBodyModel();
	if (M && Grown.Get() != M) // il a pu être reconstruit entre-temps
	{
		Grown = M;
		GrownFrom = M->GetRelativeScale3D();
	}
	if (!Light && !UArcDeck::IsFast())
	{
		Light = NewObject<UPointLightComponent>(H);
		Light->SetupAttachment(H->GetRootComponent());
		Light->SetRelativeLocation(FVector(0.f, 0.f, -40.f));
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(0.f);
		Light->SetAttenuationRadius(520.f);
		Light->SetCastShadows(false);
		Arc::SoftLight(Light);
		Light->RegisterComponent();
	}
	if (Light) Light->SetVisibility(true);
}

void UArcSucre::Undress()
{
	for (const TPair<TObjectPtr<UStaticMeshComponent>, TObjectPtr<UMaterialInstanceDynamic>>& P : Before)
	{
		if (IsValid(P.Key) && P.Key->GetMaterial(0) == Candy) P.Key->SetMaterial(0, P.Value);
	}
	Before.Reset();
	if (UArcModel* M = Grown.Get()) M->SetRelativeScale3D(GrownFrom);
	Grown.Reset();
	if (Light) Light->SetVisibility(false);
}

void UArcSucre::Trail(float Dt)
{
	AArcHero* H = Hero();
	const bool bRuns = IsOn() && GetForce() > 0.3f && H->GetVelocity().SizeSquared2D() > 150.f * 150.f;
	if (Crumbs.Num() == 0)
	{
		if (!bRuns) return;
		UStaticMesh* Mesh = UArcModel::Mesh(TEXT("bonbon_miette"), TEXT("corps"));
		if (!Mesh || !UArcModel::Clay()) return;
		for (int32 i = 0; i < ArcBonbon::Crumbs; ++i)
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(H);
			C->SetStaticMesh(Mesh);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetGenerateOverlapEvents(false);
			C->SetCanEverAffectNavigation(false);
			C->SetCastShadow(false);
			C->SetupAttachment(H->GetRootComponent());
			C->SetUsingAbsoluteLocation(true);
			C->SetUsingAbsoluteRotation(true);
			C->SetUsingAbsoluteScale(true);
			UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(UArcModel::Clay(), C);
			Arc::SetColor(Paint, CandyHue((i % ArcBonbon::Colors + 0.01f) / ArcBonbon::Colors), 0.35f);
			C->SetMaterial(0, Paint);
			C->SetVisibility(false);
			C->RegisterComponent();
			Crumbs.Add(C);
			CrumbPaint.Add(Paint);
			CrumbAt.Add(FVector::ZeroVector);
			CrumbAge.Add(ArcBonbon::CrumbLife);
		}
	}
	CrumbWait -= Dt;
	if (bRuns && CrumbWait <= 0.f)
	{
		CrumbWait = ArcBonbon::CrumbEvery;
		const FVector Me = H->GetActorLocation();
		CrumbAt[NextCrumb] = FVector(Me.X, Me.Y, H->GetFeetZ());
		CrumbAge[NextCrumb] = 0.f;
		NextCrumb = (NextCrumb + 1) % Crumbs.Num();
	}
	for (int32 i = 0; i < Crumbs.Num(); ++i)
	{
		if (!Crumbs[i]) continue;
		const bool bShow = CrumbAge[i] < ArcBonbon::CrumbLife;
		if (Crumbs[i]->IsVisible() != bShow) Crumbs[i]->SetVisibility(bShow);
		if (!bShow) continue;
		const ArcBonbon::FCrumb B = ArcBonbon::Crumb(i, CrumbAge[i]);
		CrumbAge[i] += Dt;
		Crumbs[i]->SetWorldLocationAndRotation(CrumbAt[i] + FVector(B.X, B.Y, B.Z), FRotator(B.Turn, B.Turn * 0.7f, 0.f));
		Crumbs[i]->SetWorldScale3D(FVector(FMath::Max(0.01f, B.Size)));
	}
}

// ------------------------------------------------------------------------------------------------
// Par terre
// ------------------------------------------------------------------------------------------------

AArcBonbon::AArcBonbon()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	Gem = CreateDefaultSubobject<USceneComponent>(TEXT("Bonbon"));
	Gem->SetupAttachment(RootComponent);
	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lueur"));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(FVector(0.f, 0.f, 70.f));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(9.f);
	Light->SetAttenuationRadius(260.f);
	Light->SetCastShadows(false);
	Light->SetLightColor(FLinearColor(1.f, 0.7f, 0.25f));
}

AArcBonbon* AArcBonbon::Spawn(UWorld* W, const FVector& Ground, const FVector* From)
{
	if (!W || W->GetNetMode() == NM_Client) return nullptr;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArcBonbon* B = W->SpawnActor<AArcBonbon>(StaticClass(), FTransform(Ground), P);
	if (B && From)
	{
		B->bTossed = true;
		B->Tossed = *From - Ground;
	}
	return B;
}

void AArcBonbon::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer) return;
	if (UArcDeck::IsFast()) Light->SetVisibility(false);
	Body = UArcModel::Build(this, Gem, TEXT("bonbon_magique"), 0.72f);
	if (!Body) Arc::AddPart(this, Gem, TEXT("Sphere"), FVector(0.f, 0.f, 20.f), FVector(0.4f), FRotator::ZeroRotator, FLinearColor(0.95f, 0.3f, 0.04f), 0.5f);
	Gem->SetRelativeLocation(FVector(0.f, 0.f, ArcBonbon::Float(0.f)));
}

void AArcBonbon::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	constexpr float Flight = 0.55f;
	const float K = bTossed ? FMath::Clamp(Age / Flight, 0.f, 1.f) : 1.f;
	Gem->SetRelativeLocation(Tossed * (1.f - K) + FVector(0.f, 0.f, ArcBonbon::Float(Age) * K + 4.f * 90.f * K * (1.f - K)));
	Gem->SetRelativeRotation(FRotator(0.f, Age * ArcBonbon::Spin, 0.f));
	if (!HasAuthority() || bEaten || K < 1.f) return;
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It)
	{
		if (It->IsDead() || FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) > ArcBonbon::Reach || FMath::Abs(It->GetFeetZ() - GetActorLocation().Z) > 200.f) continue;
		It->GetSucre()->Eat();
		bEaten = true;
		SetActorHiddenInGame(true);
		SetLifeSpan(1.f); // la distillerie a le temps de le noter
		return;
	}
}
