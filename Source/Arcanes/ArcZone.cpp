#include "ArcZone.h"
#include "ArcCharacterBase.h"
#include "ArcRules.h"
#include "ArcGameState.h"
#include "ArcFx.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Net/UnrealNetwork.h"

AArcZone::AArcZone()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetNetUpdateFrequency(5.f);
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}

void AArcZone::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcZone, Kind);
	DOREPLIFETIME(AArcZone, Radius);
	DOREPLIFETIME(AArcZone, Delay);
	DOREPLIFETIME(AArcZone, bMetal);
	DOREPLIFETIME(AArcZone, Element);
	DOREPLIFETIME(AArcZone, BornAt);
}

void AArcZone::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		BornAt = Arc::Now(this);
		if (Duration > 0.f) SetLifeSpan(Duration + Delay);
	}
	BuildLook();
}

bool AArcZone::IsActive() const
{
	return Arc::Now(this) >= BornAt + Delay;
}

bool AArcZone::Covers(const FVector& P, float Margin) const
{
	const FVector L = GetActorLocation();
	return FVector::Dist2D(P, L) <= Radius + Margin && FMath::Abs(P.Z - L.Z) < 300.f;
}

bool AArcZone::Hostile(const AArcCharacterBase* C) const
{
	if (!C) return false;
	if (!bHasSource || SourceTeam == EArcTeam::Neutral) return true;
	return C->GetTeam() != SourceTeam;
}

void AArcZone::SetKind(EArcZoneKind NewKind, float NewDuration)
{
	Kind = NewKind;
	Duration = NewDuration;
	if (HasAuthority())
	{
		SetLifeSpan(NewDuration > 0.f ? NewDuration : 0.f);
	}
	OnRep_Kind();
}

void AArcZone::Ignite(AArcCharacterBase* By)
{
	if (!HasAuthority() || Kind != EArcZoneKind::Oil) return;
	// L'huile explose puis brûle : l'élimination revient à celui qui l'a allumée.
	bHasSource = false;
	SourceTeam = EArcTeam::Neutral;
	Source = By;
	Dps = 16.f;
	Element = EArcElement::Fire;
	SetKind(EArcZoneKind::Fire, 7.f);
	ArcRules::OilBlast(GetWorld(), GetActorLocation(), By);
}

void AArcZone::Extinguish()
{
	if (!HasAuthority()) return;
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastBurst(GetActorLocation() + FVector(0, 0, 40), Radius * 0.6f, FLinearColor(0.8f, 0.85f, 0.9f));
	}
	Destroy();
}

void AArcZone::OnRep_Kind()
{
	BuildLook();
}

void AArcZone::BuildLook()
{
	if (GetNetMode() == NM_DedicatedServer && Kind != EArcZoneKind::Ice) return;
	if (bBuilt && BuiltKind == Kind) return;
	for (UStaticMeshComponent* D : Decor)
	{
		if (D) D->DestroyComponent();
	}
	Decor.Reset();
	if (Disk) { Disk->DestroyComponent(); Disk = nullptr; }
	if (IceBlock) { IceBlock->DestroyComponent(); IceBlock = nullptr; }
	if (Light) { Light->DestroyComponent(); Light = nullptr; }
	bBuilt = true;
	BuiltKind = Kind;

	const float S = Radius / 50.f;
	FLinearColor Col = FLinearColor::White;
	float Glow = 0.f;
	FLinearColor LightCol = FLinearColor::Black;
	float LightI = 0.f;
	switch (Kind)
	{
	case EArcZoneKind::Oil: Col = FLinearColor(0.06f, 0.04f, 0.02f); Glow = 0.1f; break;
	case EArcZoneKind::Fire: case EArcZoneKind::FireLine: Col = FLinearColor(1.f, 0.3f, 0.03f); Glow = 6.f; LightCol = FLinearColor(1.f, 0.45f, 0.1f); LightI = 90.f; break;
	case EArcZoneKind::Puddle: Col = FLinearColor(0.08f, 0.25f, 0.45f); Glow = 0.4f; break;
	case EArcZoneKind::Ice: Col = FLinearColor(0.7f, 0.9f, 1.f); Glow = 0.8f; LightCol = Col; LightI = 6.f; break;
	case EArcZoneKind::Toxic: Col = FLinearColor(0.25f, 0.7f, 0.08f); Glow = 2.f; LightCol = Arc::ElementColor(EArcElement::Poison); LightI = 20.f; break;
	case EArcZoneKind::StormCloud: Col = FLinearColor(0.1f, 0.12f, 0.2f); Glow = 0.2f; LightCol = FLinearColor(0.6f, 0.7f, 1.f); LightI = 10.f; break;
	case EArcZoneKind::ArrowRain: Col = FLinearColor(0.35f, 0.3f, 0.22f); Glow = 0.2f; break;
	case EArcZoneKind::Sanctuary: Col = FLinearColor(1.f, 0.85f, 0.4f); Glow = 4.f; LightCol = Col; LightI = 50.f; break;
	case EArcZoneKind::Tentacles: Col = FLinearColor(0.2f, 0.05f, 0.25f); Glow = 0.5f; LightCol = FLinearColor(0.6f, 0.2f, 0.8f); LightI = 15.f; break;
	}

	if (Kind == EArcZoneKind::Ice)
	{
		// Plaque de glace qui flotte et qu'on peut traverser à pied.
		IceBlock = NewObject<UStaticMeshComponent>(this);
		IceBlock->SetStaticMesh(Arc::Shape(TEXT("Cylinder")));
		IceBlock->SetupAttachment(Root);
		IceBlock->SetRelativeScale3D(FVector(S, S, 0.4f));
		IceBlock->SetRelativeLocation(FVector(0, 0, -8.f));
		IceBlock->SetCollisionProfileName(TEXT("BlockAll"));
		IceBlock->SetCollisionObjectType(ECC_WorldStatic);
		IceBlock->RegisterComponent();
		Arc::Paint(IceBlock, Col, Glow);
	}
	else
	{
		Disk = Arc::AddPart(this, Root, TEXT("Cylinder"), FVector(0, 0, 3), FVector(S, S, 0.03f), FRotator::ZeroRotator, Col, Glow);
		Disk->SetCastShadow(false);
	}

	if (Kind == EArcZoneKind::Fire || Kind == EArcZoneKind::FireLine)
	{
		const int32 N = FMath::Clamp(int32(Radius / 40.f), 4, 16);
		for (int32 i = 0; i < N; ++i)
		{
			const float A = FMath::FRand() * 2 * PI;
			const float D = FMath::Sqrt(FMath::FRand()) * Radius * 0.85f;
			const float H = FMath::FRandRange(0.6f, 1.4f);
			UStaticMeshComponent* F = Arc::AddPart(this, Root, TEXT("Cone"), FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 40 * H),
				FVector(0.5f, 0.5f, 0.9f * H), FRotator::ZeroRotator, FMath::RandBool() ? FLinearColor(1.f, 0.55f, 0.1f) : FLinearColor(1.f, 0.25f, 0.02f), 10.f);
			F->SetCastShadow(false);
			Decor.Add(F);
		}
	}
	else if (Kind == EArcZoneKind::StormCloud)
	{
		for (int32 i = 0; i < 7; ++i)
		{
			const float A = FMath::FRand() * 2 * PI;
			const float D = FMath::FRand() * Radius * 0.7f;
			UStaticMeshComponent* C = Arc::AddPart(this, Root, TEXT("Sphere"), FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 650 + FMath::FRandRange(-40.f, 40.f)),
				FVector(FMath::FRandRange(3.f, 5.f), FMath::FRandRange(3.f, 5.f), 1.4f), FRotator::ZeroRotator, FLinearColor(0.12f, 0.13f, 0.18f), 0.1f);
			Decor.Add(C);
		}
		for (int32 i = 0; i < 18; ++i)
		{
			UStaticMeshComponent* Drop = Arc::AddPart(this, Root, TEXT("Cylinder"), FVector(FMath::FRandRange(-Radius, Radius) * 0.7f, FMath::FRandRange(-Radius, Radius) * 0.7f, FMath::FRandRange(0.f, 600.f)),
				FVector(0.03f, 0.03f, 0.9f), FRotator::ZeroRotator, FLinearColor(0.6f, 0.75f, 1.f), 2.f);
			Drop->SetCastShadow(false);
			Decor.Add(Drop);
		}
	}
	else if (Kind == EArcZoneKind::ArrowRain)
	{
		for (int32 i = 0; i < 22; ++i)
		{
			UStaticMeshComponent* Ar = Arc::AddPart(this, Root, TEXT("Cylinder"), FVector(FMath::FRandRange(-Radius, Radius) * 0.7f, FMath::FRandRange(-Radius, Radius) * 0.7f, FMath::FRandRange(0.f, 900.f)),
				FVector(0.04f, 0.04f, 0.9f), FRotator(0, 0, 8), FLinearColor(0.85f, 0.78f, 0.62f), 1.f);
			Ar->SetCastShadow(false);
			Decor.Add(Ar);
		}
	}
	else if (Kind == EArcZoneKind::Tentacles)
	{
		for (int32 i = 0; i < 5; ++i)
		{
			const float A = i * 2 * PI / 5.f;
			UStaticMeshComponent* T = Arc::AddPart(this, Root, TEXT("Cone"), FVector(FMath::Cos(A) * Radius * 0.6f, FMath::Sin(A) * Radius * 0.6f, -200),
				FVector(0.6f, 0.6f, 4.f), FRotator::ZeroRotator, FLinearColor(0.4f, 0.12f, 0.45f), 0.6f);
			Decor.Add(T);
		}
	}
	else if (Kind == EArcZoneKind::Sanctuary)
	{
		UStaticMeshComponent* C = Arc::AddPart(this, Root, TEXT("Cylinder"), FVector(0, 0, 300), FVector(S * 0.98f, S * 0.98f, 6.f), FRotator::ZeroRotator, FLinearColor(1.f, 0.9f, 0.55f), 0.6f);
		C->SetCastShadow(false);
		C->SetRelativeScale3D(FVector(0.3f, 0.3f, 6.f));
		Decor.Add(C);
	}
	else if (Kind == EArcZoneKind::Oil && bMetal)
	{
		// piège métallique : petites dents
	}

	if (LightI > 0.f)
	{
		Light = NewObject<UPointLightComponent>(this);
		Light->SetupAttachment(Root);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetRelativeLocation(FVector(0, 0, 120));
		Light->SetAttenuationRadius(Radius * 2.5f);
		Light->SetLightColor(LightCol);
		Light->SetIntensity(LightI);
		Light->SetCastShadows(false);
		Light->RegisterComponent();
	}
}

void AArcZone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;

	// Animations locales
	if (GetNetMode() != NM_DedicatedServer)
	{
		const bool bActive = IsActive();
		if (Root) Root->SetVisibility(bActive, true);
		const float Pop = FMath::Clamp(Age / 0.25f, 0.f, 1.f);
		if (Disk) Disk->SetRelativeScale3D(FVector(Radius / 50.f * Pop, Radius / 50.f * Pop, 0.03f));
		for (int32 i = 0; i < Decor.Num(); ++i)
		{
			UStaticMeshComponent* D = Decor[i];
			if (!D) continue;
			if (Kind == EArcZoneKind::Fire || Kind == EArcZoneKind::FireLine)
			{
				const float F = 0.7f + 0.3f * FMath::Sin(Age * 14.f + i * 1.7f);
				D->SetRelativeScale3D(FVector(0.5f * F, 0.5f * F, 0.9f + 0.5f * F));
			}
			else if (Kind == EArcZoneKind::StormCloud || Kind == EArcZoneKind::ArrowRain)
			{
				if (D->GetRelativeLocation().Z < 620 || Kind == EArcZoneKind::ArrowRain)
				{
					FVector L = D->GetRelativeLocation();
					const bool bCloud = Kind == EArcZoneKind::StormCloud && D->GetRelativeScale3D().X > 1.f;
					if (bCloud) continue;
					L.Z -= DeltaSeconds * (Kind == EArcZoneKind::ArrowRain ? 2600.f : 1800.f);
					if (L.Z < 0) L.Z += (Kind == EArcZoneKind::ArrowRain ? 900.f : 600.f);
					D->SetRelativeLocation(L);
				}
			}
			else if (Kind == EArcZoneKind::Tentacles)
			{
				FVector L = D->GetRelativeLocation();
				const float Rise = FMath::Clamp(Age / 0.4f, 0.f, 1.f);
				L.Z = -200 + 400 * Rise;
				D->SetRelativeLocation(L);
				D->SetRelativeRotation(FRotator(25.f * FMath::Sin(Age * 4.f + i), i * 72.f, 25.f * FMath::Cos(Age * 3.f + i)));
			}
			else if (Kind == EArcZoneKind::Sanctuary)
			{
				const float P = 0.5f + 0.5f * FMath::Sin(Age * 3.f);
				D->SetRelativeScale3D(FVector(Radius / 50.f * (0.3f + 0.6f * P), Radius / 50.f * (0.3f + 0.6f * P), 6.f));
			}
		}
		if (Light && (Kind == EArcZoneKind::Fire || Kind == EArcZoneKind::FireLine))
		{
			Light->SetIntensity(70.f + 40.f * FMath::Sin(Age * 17.f));
		}
	}

	if (!HasAuthority() || !IsActive()) return;

	PulseAccum += DeltaSeconds;
	const float Period = (Kind == EArcZoneKind::ArrowRain) ? 0.25f : 0.5f;
	if (PulseAccum >= Period)
	{
		PulseAccum -= Period;
		ServerPulse();
	}

	if (Kind == EArcZoneKind::StormCloud || Kind == EArcZoneKind::Tentacles)
	{
		StrikeAccum += DeltaSeconds;
		const float Every = Kind == EArcZoneKind::StormCloud ? 0.9f : 1.1f;
		if (StrikeAccum >= Every)
		{
			StrikeAccum -= Every;
			AArcGameState* GS = ArcRules::GS(this);
			// vise un ennemi dans la zone, sinon un point au hasard
			TArray<AArcCharacterBase*> In = ArcRules::CharactersIn(GetWorld(), GetActorLocation(), Radius, 400.f);
			In.RemoveAll([this](AArcCharacterBase* C) { return !Hostile(C) || C->IsDead(); });
			FVector P = GetActorLocation() + FVector(FMath::FRandRange(-Radius, Radius) * 0.6f, FMath::FRandRange(-Radius, Radius) * 0.6f, 0);
			if (In.Num() > 0) P = In[FMath::RandRange(0, In.Num() - 1)]->GetActorLocation();
			P = ArcRules::GroundPoint(GetWorld(), P);
			if (Kind == EArcZoneKind::StormCloud)
			{
				if (GS) GS->MulticastBeam(P + FVector(0, 0, 650), P, Arc::ElementColor(EArcElement::Lightning), true);
				ArcRules::Explode(GetWorld(), P, 170.f, Damage, EArcElement::Lightning, Source.Get(), 0.f);
			}
			else
			{
				if (GS) GS->MulticastBurst(P, 180.f, FLinearColor(0.5f, 0.15f, 0.6f));
				for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), P, 200.f))
				{
					if (!Hostile(C)) continue;
					FArcHit H;
					H.Damage = Damage;
					H.Element = Element;
					H.Stun = Stun;
					H.bHeavy = true;
					H.From = GetActorLocation();
					C->ReceiveHit(H, Source.Get());
				}
				ArcRules::ElementAt(GetWorld(), P, 200.f, Element, Source.Get(), Damage);
			}
		}
	}
}

void AArcZone::ServerPulse()
{
	UWorld* W = GetWorld();
	const FVector L = GetActorLocation();
	TArray<AArcCharacterBase*> In = ArcRules::CharactersIn(W, L, Radius, 300.f);
	AArcCharacterBase* Src = Source.Get();

	switch (Kind)
	{
	case EArcZoneKind::Oil:
		for (AArcCharacterBase* C : In)
		{
			if (C->HasStatus(EArcStatus::Burning) || C->bFireCreature)
			{
				Ignite(C->bFireCreature ? Src : C->LastHitBy.Get());
				return;
			}
			if (!C->bHovering) C->ApplyElement(EArcElement::Oil, Src);
		}
		break;

	case EArcZoneKind::Fire:
	case EArcZoneKind::FireLine:
		for (AArcCharacterBase* C : In)
		{
			if (!Hostile(C) || C->bHovering) continue;
			FArcHit H;
			H.Damage = Dps * 0.5f;
			H.bDot = true;
			H.Element = EArcElement::Fire;
			C->ReceiveHit(H, Src);
		}
		// le feu gagne l'huile voisine
		for (TActorIterator<AArcZone> It(W); It; ++It)
		{
			if (*It != this && It->Kind == EArcZoneKind::Oil && FVector::Dist2D(It->GetActorLocation(), L) < It->Radius + Radius)
			{
				It->Ignite(Src);
			}
		}
		break;

	case EArcZoneKind::Puddle:
		for (AArcCharacterBase* C : In)
		{
			if (!C->bHovering) C->ApplyElement(EArcElement::Water, Src);
		}
		break;

	case EArcZoneKind::Toxic:
		for (AArcCharacterBase* C : In)
		{
			if (!C->bHovering && Hostile(C)) C->AddStatus(EArcStatus::Poisoned, 2.f);
		}
		break;

	case EArcZoneKind::StormCloud:
		// la pluie mouille tout le monde, amis compris
		for (AArcCharacterBase* C : In)
		{
			C->ApplyElement(EArcElement::Water, Src);
		}
		break;

	case EArcZoneKind::ArrowRain:
		for (AArcCharacterBase* C : In)
		{
			if (!Hostile(C)) continue;
			FArcHit H;
			H.Damage = Damage * 0.25f;
			H.bDot = true;
			C->ReceiveHit(H, Src);
		}
		break;

	case EArcZoneKind::Sanctuary:
		for (AArcCharacterBase* C : In)
		{
			if (Hostile(C))
			{
				FArcHit H;
				H.Damage = Damage * 0.5f;
				H.bDot = true;
				C->ReceiveHit(H, Src);
			}
			else
			{
				C->Heal(HealPerSec * 0.5f, false);
			}
		}
		break;

	default:
		break;
	}
}
