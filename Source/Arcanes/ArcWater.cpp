#include "ArcWater.h"
#include "ArcTypes.h"
#include "ArcCharacterBase.h"
#include "ArcFx.h"
#include "ArcGameState.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

AArcWater::AArcWater()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.05f;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(4.f);

	Surface = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Surface"));
	RootComponent = Surface;
	Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Surface->SetCastShadow(false);
	Surface->SetMobility(EComponentMobility::Movable);
}

void AArcWater::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcWater, Min);
	DOREPLIFETIME(AArcWater, Max);
	DOREPLIFETIME(AArcWater, SurfaceZ);
	DOREPLIFETIME(AArcWater, FloorZ);
	DOREPLIFETIME(AArcWater, Group);
	DOREPLIFETIME(AArcWater, bMurky);
	DOREPLIFETIME(AArcWater, ToxicUntil);
	DOREPLIFETIME(AArcWater, ShockUntil);
}

void AArcWater::BeginPlay()
{
	Super::BeginPlay();
	const FVector2D C = (Min + Max) * 0.5f;
	const FVector2D S = (Max - Min);
	Surface->SetStaticMesh(Arc::Shape(TEXT("Cube")));
	SetActorLocation(FVector(C.X, C.Y, SurfaceZ - 6.f));
	Surface->SetWorldScale3D(FVector(S.X / 100.f, S.Y / 100.f, 0.12f));
	SurfaceMID = Arc::Paint(Surface, FLinearColor::Black, 0.f);

	Glow = NewObject<UPointLightComponent>(this);
	Glow->SetupAttachment(Surface);
	Glow->SetUsingAbsoluteScale(true);
	Glow->SetIntensityUnits(ELightUnits::Candelas);
	Glow->SetAttenuationRadius(FMath::Max(S.X, S.Y) * 0.8f);
	Glow->SetCastShadows(false);
	Arc::SoftLight(Glow);
	Glow->SetIntensity(0.f);
	Glow->RegisterComponent();
	Glow->SetWorldLocation(FVector(C.X, C.Y, SurfaceZ + 120.f));
	RefreshLook();
}

bool AArcWater::Contains2D(const FVector& P, float Margin) const
{
	return P.X >= Min.X - Margin && P.X <= Max.X + Margin && P.Y >= Min.Y - Margin && P.Y <= Max.Y + Margin;
}

bool AArcWater::IsToxic() const
{
	return Arc::Now(this) < ToxicUntil;
}

FVector AArcWater::RandomPoint() const
{
	return FVector(FMath::FRandRange(Min.X + 80, Max.X - 80), FMath::FRandRange(Min.Y + 80, Max.Y - 80), SurfaceZ);
}

AArcWater* AArcWater::FindAt(const UWorld* W, const FVector& P, float Margin)
{
	if (!W) return nullptr;
	for (TActorIterator<AArcWater> It(W); It; ++It)
	{
		if (It->Contains2D(P, Margin)) return *It;
	}
	return nullptr;
}

void AArcWater::ForGroup(const UWorld* W, uint8 InGroup, TFunctionRef<void(AArcWater*)> Fn)
{
	if (!W) return;
	for (TActorIterator<AArcWater> It(W); It; ++It)
	{
		if (It->Group == InGroup) Fn(*It);
	}
}

void AArcWater::Electrify(AArcCharacterBase* Source, float Damage)
{
	if (!HasAuthority()) return;
	const double T = Arc::Now(this);
	if (T < ShockUntil - 0.6) return; // évite les boucles foudre -> eau -> foudre
	TArray<AArcWater*> Bodies;
	ForGroup(GetWorld(), Group, [&](AArcWater* Wt) { Bodies.Add(Wt); Wt->ShockUntil = T + 1.0; Wt->RefreshLook(); });

	AArcGameState* GS = GetWorld()->GetGameState<AArcGameState>();
	for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
	{
		AArcCharacterBase* C = *It;
		if (C->IsDead() || C == Source) continue;
		AArcWater* In = C->GetCurrentWater();
		if (!In && C->bAquatic) In = FindAt(GetWorld(), C->GetActorLocation()); // pieuvre, tentacules
		if (!In || !Bodies.Contains(In)) continue;
		if (!C->IsInWater() && !C->bAquatic) continue;
		FArcHit H;
		H.Damage = Damage * 0.7f;
		H.Element = EArcElement::Lightning;
		H.bNoChain = true;
		H.bDot = false;
		C->ReceiveHit(H, Source);
		if (GS) GS->MulticastBeam(C->GetActorLocation() + FVector(0, 0, 300), C->GetActorLocation(), Arc::ElementColor(EArcElement::Lightning), true);
	}
	if (GS)
	{
		for (AArcWater* Wt : Bodies)
		{
			// beaucoup de petits plans d'eau : quelques éclats en tout, pas trois par morceau
			if (Bodies.Num() > 6 && FMath::FRand() > 9.f / Bodies.Num()) continue;
			for (int32 i = 0; i < (Bodies.Num() > 6 ? 1 : 3); ++i)
			{
				const FVector P = Wt->RandomPoint();
				GS->MulticastBurst(P, 120.f, Arc::ElementColor(EArcElement::Lightning));
			}
		}
	}
}

void AArcWater::Poison(float Duration)
{
	if (!HasAuthority()) return;
	const double T = Arc::Now(this) + Duration;
	ForGroup(GetWorld(), Group, [&](AArcWater* Wt) { Wt->ToxicUntil = FMath::Max(Wt->ToxicUntil, T); Wt->RefreshLook(); });
}

void AArcWater::OnRep_State()
{
	RefreshLook();
}

void AArcWater::RefreshLook()
{
	if (!SurfaceMID) return;
	const double T = Arc::Now(this);
	bLookToxic = T < ToxicUntil;
	bLookShock = T < ShockUntil;
	FLinearColor Col = bMurky ? FLinearColor(0.05f, 0.08f, 0.03f) : FLinearColor(0.02f, 0.2f, 0.19f);
	float GlowAmt = 0.15f;
	FLinearColor LightCol = FLinearColor(0.2f, 0.5f, 0.8f);
	float LightI = 2.f;
	if (bLookToxic)
	{
		Col = FLinearColor(0.12f, 0.45f, 0.05f);
		GlowAmt = 1.5f;
		LightCol = Arc::ElementColor(EArcElement::Poison);
		LightI = 25.f;
	}
	if (bLookShock)
	{
		Col = FLinearColor(0.6f, 0.6f, 0.2f);
		GlowAmt = 3.f;
		LightCol = Arc::ElementColor(EArcElement::Lightning);
		LightI = 60.f;
	}
	Arc::SetColor(SurfaceMID, Col, GlowAmt);
	if (Glow)
	{
		Glow->SetLightColor(LightCol);
		Glow->SetIntensity(LightI);
	}
}

void AArcWater::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double T = Arc::Now(this);
	const bool bToxic = T < ToxicUntil;
	const bool bShock = T < ShockUntil;
	if (bToxic != bLookToxic || bShock != bLookShock)
	{
		RefreshLook();
	}
	// petite houle
	Phase += DeltaSeconds;
	if (Surface)
	{
		const FVector L = GetActorLocation();
		SetActorLocation(FVector(L.X, L.Y, SurfaceZ - 6.f + FMath::Sin(Phase * 1.3f) * 3.f));
	}
	if (bShock && Glow)
	{
		Glow->SetIntensity(60.f + 15.f * FMath::Sin(Phase * 12.f)); // au hasard, toute la salle clignotait
	}
}
