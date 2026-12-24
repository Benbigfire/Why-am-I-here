#include "ArcZone.h"
#include "ArcCharacterBase.h"
#include "ArcRules.h"
#include "ArcElements.h"
#include "ArcPerks.h"
#include "ArcGameState.h"
#include "ArcPlayerState.h"
#include "ArcFx.h"
#include "ArcClay.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/DecalComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "ArcMonster.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

AArcZone::AArcZone()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true); // le nuage dérive, et certaines améliorations déplacent la zone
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
	DOREPLIFETIME(AArcZone, bHeld);
	DOREPLIFETIME(AArcZone, Held);
}

void AArcZone::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		BornAt = Arc::Now(this);
		if (Duration > 0.f) SetLifeSpan(Duration + Delay);
		if (bHeld || Kind == EArcZoneKind::StormCloud || Kind == EArcZoneKind::ArrowRain) SetNetUpdateFrequency(10.f);
		if (bHeld) Catch();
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

bool AArcZone::CanBeHeld(EArcZoneKind K)
{
	switch (K)
	{
	case EArcZoneKind::Sanctuary: case EArcZoneKind::Tentacles:
	case EArcZoneKind::Blood: case EArcZoneKind::Fiesta: case EArcZoneKind::Toxic: return true;
	default: return false; // huile et glace sont de vraies matières ; l'orage et la pluie de flèches tombent du ciel sur un endroit
	}
}

bool AArcZone::HelpsAllies() const
{
	return Kind == EArcZoneKind::Sanctuary || Kind == EArcZoneKind::Fiesta;
}

void AArcZone::Catch()
{
	constexpr int32 Most = 8;          // au-delà, on ne lit plus rien
	constexpr float AllyReach = 700.f; // un allié n'a pas à chercher l'endroit : rien ne le montre
	FVector Last = GetActorLocation();
	Held.RemoveAll([&Last](const TObjectPtr<AArcCharacterBase>& C)
	{
		if (IsValid(C) && !C->IsDead()) return false;
		if (IsValid(C)) Last = C->GetActorLocation();
		return true;
	});
	const bool bAllies = HelpsAllies();
	auto Take = [&](const FVector& At, float Reach, int32 Limit)
	{
		if (Held.Num() >= Limit) return;
		TArray<AArcCharacterBase*> Near = ArcRules::CharactersIn(GetWorld(), At, Reach, 300.f);
		Near.RemoveAll([&](AArcCharacterBase* C)
		{
			return Hostile(C) == bAllies || (bAllies && C->BaseSpeed <= 0.f) || !C->IsWorthTargeting() || Held.Contains(C);
		});
		Near.Sort([&At](const AArcCharacterBase& X, const AArcCharacterBase& Y)
		{
			return FVector::DistSquared2D(X.GetActorLocation(), At) < FVector::DistSquared2D(Y.GetActorLocation(), At);
		});
		for (AArcCharacterBase* C : Near)
		{
			if (Held.Num() >= Limit) return;
			Held.Add(C);
		}
	};
	if (bAllies)
	{
		if (HeldWanted == 0 && Source.IsValid() && !Source->IsDead()) Held.AddUnique(Source.Get()); // celui qui lance en profite toujours
		HeldWanted = 1;
		Take(GetActorLocation(), FMath::Max(Radius, AllyReach), Most);
		return;
	}
	if (Perk.bFollow || HeldWanted == 0) Take(GetActorLocation(), Radius, Most);
	HeldWanted = FMath::Max3(HeldWanted, Held.Num(), 1);
	if (!Perk.bFollow) Take(Last, Perk.bSeek ? 1600.f : 700.f, HeldWanted);
}

bool AArcZone::Hostile(const AArcCharacterBase* C) const
{
	if (!C) return false;
	if (!bHasSource || SourceTeam == EArcTeam::Neutral) return true;
	return C->GetTeam() != SourceTeam;
}

void AArcZone::Ignite(AArcCharacterBase* By)
{
	if (!HasAuthority() || Kind != EArcZoneKind::Oil) return;
	Kind = EArcZoneKind::Fire; // plus de l'huile : les explosions voisines ne la rallument pas
	UWorld* W = GetWorld();
	const FVector L = GetActorLocation();
	ArcRules::OilBlast(W, L, By);
	// puis elle brûle dans la grille des éléments, sauf là où il y a de l'eau
	if (AArcElements* El = AArcElements::Get(W)) El->Ignite(L, Radius, 16.f, By, ArcElem::OilBurn);
	Destroy();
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

namespace ArcZoneForme
{
	/** Hasard reproductible : la même pièce au même cycle tombe toujours au même endroit. */
	float Hasard(int32 Piece, int32 Cycle, int32 Sel)
	{
		return FMath::Frac(FMath::Abs(FMath::Sin(Piece * 12.9898f + Cycle * 78.233f + Sel * 37.719f)) * 43758.547f);
	}

	FVector DansDisque(float R, int32 Piece, int32 Cycle)
	{
		// suite à faible discrépance : les points voisins ne s'entassent pas
		const int32 N = Piece + Cycle * 23 + 1;
		const float A = FMath::Frac(N * 0.7548777f) * 2.f * PI;
		const float D = FMath::Sqrt(FMath::Frac(N * 0.5698403f)) * R;
		return FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 0);
	}
}

AArcZone::FMouv& AArcZone::AddClay(const TCHAR* Piece, EMouv Type, const FVector& Pos, const FVector& Scale, const FLinearColor& Color, float Glow, float Rugosite)
{
	UStaticMeshComponent* C = ArcClay::Add(this, Root, Piece, Pos, FRotator::ZeroRotator, FVector(0.002f), Color, Glow);
	if (Rugosite < 1.f)
	{
		if (UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(C->GetMaterial(0))) M->SetScalarParameterValue(TEXT("Rugosite"), Rugosite);
	}
	Decor.Add(C);
	FMouv& M = Mouvs.AddDefaulted_GetRef();
	M.Type = Type;
	M.Pos = Pos;
	M.Scale = Scale;
	return M;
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
	Mouvs.Reset();
	HeldBuilt = 0;
	if (IceBlock) { IceBlock->DestroyComponent(); IceBlock = nullptr; }
	if (Light) { Light->DestroyComponent(); Light = nullptr; }
	if (Shade) { Shade->DestroyComponent(); Shade = nullptr; }
	bBuilt = true;
	BuiltKind = Kind;
	LookAge = 0.f;
	if (bHeld) return; // rien au sol : Tick habille chaque personnage tenu

	if (Kind == EArcZoneKind::Ice)
	{
		// Plaque de glace qui flotte et qu'on peut traverser à pied : ce cylindre porte la collision, la pâte l'habille.
		IceBlock = NewObject<UStaticMeshComponent>(this);
		IceBlock->SetStaticMesh(Arc::Shape(TEXT("Cylinder")));
		IceBlock->SetupAttachment(Root);
		IceBlock->SetRelativeScale3D(FVector(Radius / 50.f, Radius / 50.f, 0.4f));
		IceBlock->SetRelativeLocation(FVector(0, 0, -8.f));
		IceBlock->SetCollisionProfileName(TEXT("BlockAll"));
		IceBlock->SetCollisionObjectType(ECC_WorldStatic);
		IceBlock->SetHiddenInGame(true);
		IceBlock->RegisterComponent();
		if (GetNetMode() == NM_DedicatedServer) return;
	}

	const FLinearColor Teinte = FLinearColor::White;
	const float S = Radius / 100.f;
	const float Tour = FMath::FRand() * 360.f;
	const FRotator Lacet(0, Tour, 0);
	FLinearColor LightCol = FLinearColor::Black;
	float LightI = 0.f;

	switch (Kind)
	{
	case EArcZoneKind::Oil:
	{
		AddClay(TEXT("mare"), EMouv::Fixe, FVector::ZeroVector, FVector(S * 1.02f, S * 1.02f, 0.9f), FLinearColor(0.42f, 0.23f, 0.08f), 0.16f, 0.3f).Rot = Lacet;
		AddClay(TEXT("jonc"), EMouv::Fixe, FVector(0, 0, 2), FVector(S, S, 2.4f), FLinearColor(0.85f, 0.45f, 0.12f), 0.35f, 0.4f).Rot = Lacet;
		for (int32 i = 0; i < 9; ++i)
		{
			FMouv& M = AddClay(TEXT("bulle"), EMouv::Bulle, FVector(0, 0, 4), FVector(FMath::FRandRange(0.24f, 0.46f)), i % 3 ? FLinearColor(0.2f, 0.12f, 0.05f) : FLinearColor(0.42f, 0.25f, 0.09f), 0.f, 0.3f);
			M.Phase = i / 9.f; M.Rythme = FMath::FRandRange(0.28f, 0.45f);
		}
		if (bMetal)
		{
			// piège métallique : de petites dents tout autour
			for (int32 i = 0; i < 12; ++i)
			{
				const FVector P = FRotator(0, 30.f * i, 0).Vector() * Radius * 0.86f;
				AddClay(TEXT("eclat"), EMouv::Fixe, P, FVector(0.5f, 0.5f, 0.32f), FLinearColor(0.35f, 0.38f, 0.44f), 0.f, 0.5f).Rot = FRotator(FMath::FRandRange(-12.f, 12.f), 30.f * i, 0);
			}
		}
		break;
	}
	case EArcZoneKind::Ice:
	{
		// le dessus de la dalle affleure celui de la collision (12 cm)
		AddClay(TEXT("dalle_glace"), EMouv::Fixe, FVector(0, 0, -5), FVector(S * 1.04f, S * 1.04f, 2.1f), Teinte, 0.15f, 0.55f).Rot = Lacet;
		AddClay(TEXT("couronne_glace"), EMouv::Fixe, FVector(0, 0, 4), FVector(S * 1.02f, S * 1.02f, 2.3f), Teinte, 0.3f, 0.6f).Rot = Lacet;
		for (int32 i = 0; i < 8; ++i)
		{
			const float A = Tour + 45.f * i + FMath::FRandRange(-14.f, 14.f);
			const float H = FMath::FRandRange(0.45f, 0.9f);
			AddClay(TEXT("cristaux"), EMouv::Fixe, FRotator(0, A, 0).Vector() * Radius * 0.93f + FVector(0, 0, 6), FVector(H), Teinte, 0.3f, 0.6f).Rot = FRotator(-14.f, A, 0);
		}
		LightCol = FLinearColor(0.6f, 0.88f, 1.f); LightI = 5.f;
		break;
	}
	case EArcZoneKind::Toxic:
	{
		AddClay(TEXT("mare"), EMouv::Fixe, FVector::ZeroVector, FVector(S, S, 1.1f), FLinearColor(0.2f, 0.52f, 0.06f), 0.25f, 0.45f).Rot = Lacet;
		AddClay(TEXT("couronne_bulles"), EMouv::Fixe, FVector(0, 0, 2), FVector(S, S, 2.2f), FLinearColor(0.38f, 0.85f, 0.14f), 0.35f, 0.55f).Rot = Lacet;
		for (int32 i = 0; i < 15; ++i)
		{
			FMouv& M = AddClay(TEXT("bulle"), EMouv::Bulle, FVector(0, 0, 5), FVector(FMath::FRandRange(0.25f, 0.65f)), i % 3 == 0 ? FLinearColor(0.7f, 1.f, 0.3f) : i % 3 == 1 ? FLinearColor(0.4f, 0.9f, 0.13f) : FLinearColor(0.2f, 0.52f, 0.06f), 0.35f, 0.45f);
			M.Phase = i / 15.f; M.Rythme = FMath::FRandRange(0.5f, 0.95f);
		}
		LightCol = Arc::ElementColor(EArcElement::Poison); LightI = 9.f;
		break;
	}
	case EArcZoneKind::Blood:
	{
		AddClay(TEXT("mare"), EMouv::Fixe, FVector::ZeroVector, FVector(S, S, 1.f), FLinearColor(0.42f, 0.01f, 0.02f), 0.2f, 0.25f).Rot = Lacet;
		AddClay(TEXT("couronne_bulles"), EMouv::Fixe, FVector(0, 0, 2), FVector(S, S, 1.8f), FLinearColor(0.7f, 0.03f, 0.04f), 0.3f, 0.35f).Rot = Lacet;
		for (int32 i = 0; i < 10; ++i)
		{
			FMouv& M = AddClay(TEXT("bulle"), EMouv::Bulle, FVector(0, 0, 5), FVector(FMath::FRandRange(0.25f, 0.6f)), i % 3 ? FLinearColor(0.6f, 0.02f, 0.03f) : FLinearColor(0.12f, 0.9f, 0.3f), i % 3 ? 0.2f : 0.8f, 0.3f);
			M.Phase = i / 10.f; M.Rythme = FMath::FRandRange(0.4f, 0.8f);
		}
		LightCol = FLinearColor(1.f, 0.12f, 0.1f); LightI = 9.f;
		break;
	}
	case EArcZoneKind::StormCloud:
	{
		// un seul gros nuage plat, aussi large que la zone. Rien n'est dessiné au sol : l'ombre et la pluie disent où il pleut.
		// il passe au-dessus des têtes ; ses hauteurs sont comptées depuis CloudZ (voir PlaceCloud)
		PlaceCloud(-1.f);
		AddClay(TEXT("nuage_orage"), EMouv::Nuage, FVector(0, 0, S * 20.f), FVector(S * 0.72f, S * 0.72f, S * 0.36f), FLinearColor(0.42f, 0.42f, 0.5f), 0.2f).Rythme = 0.2f;
		for (int32 i = 0; i < 6; ++i)
		{
			const float T = S * (i % 2 ? 0.42f : 0.5f);
			const float G = i % 2 ? 0.7f : 0.52f;
			FMouv& M = AddClay(TEXT("nuage_orage"), EMouv::Nuage, FRotator(0, Tour + 60.f * i, 0).Vector() * Radius * 0.58f + FVector(0, 0, S * (i % 2 ? 16.f : 9.f)), FVector(T, T, T * 0.62f), FLinearColor(G, G, G * 1.1f), 0.2f);
			M.Rot = FRotator(0, 97.f * i, 0); M.Phase = i / 6.f; M.Rythme = 0.3f;
		}
		for (int32 i = 0; i < 2; ++i)
		{
			FMouv& M = AddClay(TEXT("eclair"), EMouv::Eclair, FVector(0, (i ? 0.55f : -0.55f) * Radius, 0), FVector(1.5f), FLinearColor(1.f, 0.76f, 0.14f), 1.4f);
			M.Rot = FRotator(0, 90, 180); M.Phase = 0.45f * i; M.Rythme = 0.8f;
		}
		for (int32 i = 0; i < 32; ++i)
		{
			FMouv& M = AddClay(TEXT("goutte"), EMouv::Pluie, FVector::ZeroVector, FVector(0.24f, 0.24f, 0.55f), i % 3 ? FLinearColor(0.2f, 0.55f, 1.f) : FLinearColor(0.65f, 0.85f, 1.f), 0.4f, 0.5f);
			M.Phase = i / 32.f; M.Rythme = FMath::FRandRange(1.5f, 2.f);
		}
		AddShade();
		break;
	}
	case EArcZoneKind::ArrowRain:
	{
		// les flèches plantées montrent elles-mêmes où il pleut
		const int32 N = FMath::Clamp(int32(Radius / 18.f), 14, 22);
		for (int32 i = 0; i < N; ++i)
		{
			FMouv& M = AddClay(TEXT("fleche"), EMouv::Fleche, FVector::ZeroVector, FVector(FMath::FRandRange(0.95f, 1.15f)), Element == EArcElement::Fire ? FLinearColor(1.f, 0.4f, 0.08f) : Teinte, Element == EArcElement::Fire ? 1.4f : 0.35f);
			M.Phase = float(i) / N; M.Rythme = 0.95f;
		}
		break;
	}
	case EArcZoneKind::Sanctuary:
	{
		AddClay(TEXT("couronne_sacre"), EMouv::Ronde, FVector(0, 0, 3), FVector(S, S, 1.9f), Teinte, 0.6f).Rythme = 0.02f;
		// grande croix couchée au centre
		AddClay(TEXT("croix_ornee"), EMouv::Fixe, FVector(0, 0, 1), FVector(0.4f, S * 0.42f, S * 0.42f), Teinte, 0.45f).Rot = FRotator(90, 0, 0);
		for (int32 i = 0; i < 6; ++i)
		{
			FMouv& M = AddClay(TEXT("croix_ornee"), EMouv::Ronde, FRotator(0, 60.f * i, 0).Vector() * Radius * 0.95f + FVector(0, 0, 80), FVector(0.75f), Teinte, 0.7f);
			M.Phase = i / 6.f; M.Rythme = 0.05f; M.Rot = FRotator(-42.f, 0, 0); // face à la caméra, qui plonge
		}
		for (int32 i = 0; i < 16; ++i)
		{
			FMouv& M = AddClay(TEXT("bulle"), EMouv::Ronde, FRotator(0, 22.5f * i, 0).Vector() * Radius * (i % 2 ? 0.62f : 0.84f) + FVector(0, 0, i % 2 ? 60.f : 34.f), FVector(i % 2 ? 0.15f : 0.2f), FLinearColor(1.f, 0.9f, 0.66f), 0.7f);
			M.Phase = 0.37f * i; M.Rythme = i % 2 ? -0.07f : 0.05f;
		}
		LightCol = FLinearColor(1.f, 0.8f, 0.4f); LightI = 20.f;
		break;
	}
	case EArcZoneKind::Fiesta:
	{
		AddClay(TEXT("piste"), EMouv::Ronde, FVector(0, 0, 2), FVector(S, S, 1.f), Teinte, 0.5f).Rythme = 0.03f;
		const FLinearColor Party[] = { FLinearColor(1.f, 0.5f, 0.06f), FLinearColor(0.9f, 0.1f, 0.22f), FLinearColor(0.05f, 0.62f, 0.5f), FLinearColor(1.f, 0.78f, 0.12f) };
		for (int32 i = 0; i < 10; ++i)
		{
			FMouv& M = AddClay(i % 2 ? TEXT("croches") : TEXT("note"), EMouv::Ronde, FRotator(0, 36.f * i, 0).Vector() * Radius * 0.96f + FVector(0, 0, i % 2 ? 95.f : 60.f), FVector(0.75f), Party[i % 4], 0.6f);
			M.Phase = 0.23f * i; M.Rythme = 0.08f; M.Rot = FRotator(-42.f, 0, 0); // face à la caméra, qui plonge
		}
		LightCol = FLinearColor(1.f, 0.6f, 0.25f); LightI = 20.f;
		break;
	}
	case EArcZoneKind::Tentacles:
	{
		AddClay(TEXT("mare"), EMouv::Fixe, FVector::ZeroVector, FVector(S, S, 0.8f), FLinearColor(0.13f, 0.045f, 0.2f), 0.15f, 0.4f).Rot = Lacet;
		AddClay(TEXT("couronne_bulles"), EMouv::Fixe, FVector(0, 0, 1), FVector(S, S, 1.8f), FLinearColor(0.5f, 0.18f, 0.65f), 0.3f, 0.55f).Rot = Lacet;
		for (int32 i = 0; i < 8; ++i)
		{
			const float A = i < 7 ? 360.f * i / 7.f + FMath::FRandRange(-10.f, 10.f) : 0.f;
			const FVector P = i < 7 ? FRotator(0, A, 0).Vector() * Radius * 0.7f : FVector::ZeroVector;
			const float H = i < 7 ? FMath::FRandRange(1.8f, 2.6f) : 3.f;
			FMouv& M = AddClay(TEXT("tentacule"), EMouv::Tentacule, P, FVector(H * 0.95f, H * 0.95f, H), Teinte, 0.15f, 0.6f);
			M.Rot = FRotator(0, A + 180.f, 0); M.Phase = 0.29f * i; M.Rythme = FMath::FRandRange(0.5f, 0.7f);
			AddClay(TEXT("couronne_bulles"), EMouv::Fixe, P + FVector(0, 0, 3), FVector(H * 0.24f, H * 0.24f, 0.7f), FLinearColor(0.4f, 0.14f, 0.52f), 0.25f, 0.55f);
		}
		LightCol = FLinearColor(0.6f, 0.2f, 0.8f); LightI = 9.f;
		break;
	}
	}

	if (LightI > 0.f)
	{
		Light = NewObject<UPointLightComponent>(this);
		Light->SetupAttachment(Root);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetRelativeLocation(FVector(0, 0, FMath::Max(170.f, Radius * 0.75f))); // assez haut pour ne pas brûler le sol au centre
		Light->SetAttenuationRadius(Radius * 2.5f);
		Light->SetLightColor(LightCol);
		Light->SetIntensity(LightI);
		Light->SetCastShadows(false);
		Arc::SoftLight(Light);
		Light->RegisterComponent();
	}
	Animate();
}

float AArcZone::CloudRoof() const
{
	// la hauteur où le dessus du nuage passerait sous la barre du boss (ou sortirait de l'image), pour la caméra de cette machine
	constexpr float Highest = 800.f, Lowest = 300.f;
	const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC || !PC->PlayerCameraManager) return Highest;
	int32 W = 0, H = 0;
	PC->GetViewportSize(W, H);
	if (W <= 0 || H <= 0) return Highest;
	const AArcGameState* GS = ArcRules::GS(this);
	const float Line = GS && !GS->BossName.IsEmpty() ? 0.54f : 0.94f; // de 0 (milieu de l'image) à 1 (bord du haut)
	const FRotationMatrix Axes(PC->PlayerCameraManager->GetCameraRotation());
	const FVector F = Axes.GetUnitAxis(EAxis::X), U = Axes.GetUnitAxis(EAxis::Z);
	const float K = Line * FMath::Tan(FMath::DegreesToRadians(PC->PlayerCameraManager->GetFOVAngle() * 0.5f)) * H / W;
	const float Slope = U.Z - K * F.Z;
	if (Slope < 0.1f) return Highest;
	const FVector D = GetActorLocation() + F.GetSafeNormal2D() * Radius * 0.75f - PC->PlayerCameraManager->GetCameraLocation(); // le bord du fond est le plus haut à l'image
	const float Up = (K * (D.X * F.X + D.Y * F.Y) - (D.X * U.X + D.Y * U.Y)) / Slope;
	return FMath::Clamp(Up - D.Z - Radius * 0.45f, Lowest, Highest);
}

void AArcZone::PlaceCloud(float Dt)
{
	constexpr float Low = 430.f;
	float Want = Low, Split = 0.f, Tallest = 0.f;
	const FVector L = GetActorLocation();
	const float Roof = CloudRoof();
	for (const AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), L, Radius, 1500.f))
	{
		const float Feet = C->GetFeetZ() - L.Z;
		if (Feet > FMath::Max(500.f, CloudZ - 100.f)) continue; // déjà passé au-dessus : le nuage redescend
		// la capsule du dragon s'arrête au cou : ses cornes montent à 6 m, et sa tête est loin devant
		const AArcMonster* M = Cast<AArcMonster>(C);
		const bool bDragon = M && M->Kind == EArcMonsterKind::Dragon;
		const float Top = Feet + (bDragon ? 640.f : C->GetSimpleCollisionHalfHeight() * 2.f + 60.f);
		if (Top <= Tallest) continue;
		Tallest = Top;
		Want = FMath::Max(Low, Top + 30.f);
		// pas la place de passer au-dessus : le nuage s'ouvre comme un rideau autour de la tête
		Split = Top > FMath::Min(Want, Roof) ? 1.f : 0.f;
		if (Split > 0.f) HeadY = FMath::Clamp(float(C->GetActorLocation().Y + (bDragon ? C->GetActorForwardVector().Y * 230.0 : 0.0) - L.Y), -Radius * 0.5f, Radius * 0.5f);
		HeadHalf = bDragon ? 175.f : FMath::Min(175.f, C->GetSimpleCollisionRadius());
	}
	Want = FMath::Min(Want, Roof);
	CloudZ = Dt < 0.f ? Want : FMath::FInterpTo(CloudZ, Want, Dt, 6.f);
	CloudOpen = Dt < 0.f ? Split : FMath::FInterpTo(CloudOpen, Split, Dt, 6.f);
}

void AArcZone::AddShade()
{
	// sans M_Ombre (Art/importer_elements.py), pas d'ombre : la pluie suffit à montrer l'endroit
	UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Arc/Effets/M_Ombre.M_Ombre"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!M) return;
	Shade = NewObject<UDecalComponent>(this);
	Shade->SetupAttachment(Root);
	Shade->SetDecalMaterial(M);
	Shade->DecalSize = FVector(150.f, Radius, Radius);
	Shade->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
	Shade->FadeScreenSize = 0.f;
	Shade->SortOrder = 1; // par-dessus l'eau
	Shade->RegisterComponent();
}

void AArcZone::BuildHeldLook(int32 Slot)
{
	const int32 First = Mouvs.Num();
	const float Tour = Slot * 47.f;
	auto Autour = [Tour](float Deg, float R, float Z) { return FRotator(0.f, Tour + Deg, 0.f).Vector() * R + FVector(0, 0, Z); };
	// hauteurs comptées depuis le centre du personnage : 0 = la taille, 100 = au-dessus d'une tête de gobelin
	switch (Kind)
	{
	case EArcZoneKind::Sanctuary:
		// une auréole au-dessus de la tête de chaque allié protégé
		AddClay(TEXT("couronne_sacre"), EMouv::Ronde, FVector(0, 0, 130.f), FVector(0.5f, 0.5f, 0.75f), FLinearColor::White, 0.8f).Rythme = 0.15f;
		break;
	case EArcZoneKind::Fiesta:
		for (int32 i = 0; i < 2; ++i)
		{
			FMouv& M = AddClay(i ? TEXT("croches") : TEXT("note"), EMouv::Ronde, Autour(180.f * i, 52.f, 130.f), FVector(0.45f), i ? FLinearColor(0.05f, 0.62f, 0.5f) : FLinearColor(1.f, 0.5f, 0.06f), 0.7f);
			M.Rythme = 0.35f; M.Phase = 0.5f * i; M.Rot = FRotator(-42.f, 0, 0);
		}
		break;
	case EArcZoneKind::Blood:
	case EArcZoneKind::Toxic:
		for (int32 i = 0; i < 3; ++i)
		{
			const FLinearColor C = Kind == EArcZoneKind::Blood ? FLinearColor(0.7f, 0.02f, 0.03f) : FLinearColor(0.4f, 0.9f, 0.13f);
			FMouv& M = AddClay(Kind == EArcZoneKind::Blood ? TEXT("goutte") : TEXT("bulle"), EMouv::Ronde, Autour(120.f * i, 48.f, 35.f * i - 20.f), FVector(0.36f), C, 0.5f, 0.35f);
			M.Rythme = 0.6f; M.Phase = i / 3.f;
		}
		break;
	case EArcZoneKind::Tentacles:
	{
		// un tentacule sort à côté de chaque ennemi, sans mare autour
		FMouv& M = AddClay(TEXT("tentacule"), EMouv::Tentacule, Autour(200.f, 75.f, -90.f), FVector(0.85f, 0.85f, 1.1f), FLinearColor::White, 0.15f, 0.6f);
		M.Rot = FRotator(0, Tour + 20.f, 0); M.Phase = 0.29f * Slot; M.Rythme = 0.6f;
		break;
	}
	default: break;
	}
	for (int32 i = First; i < Mouvs.Num(); ++i) Mouvs[i].Slot = Slot;
}

void AArcZone::Animate()
{
	if (bHeld) for (; HeldBuilt < Held.Num(); ++HeldBuilt) BuildHeldLook(HeldBuilt);
	const float T = ArcClay::Step(LookAge);
	// la zone se pose d'un coup avec un petit rebond ; elle se tasse juste avant de disparaître (durée connue de l'hôte seul)
	const float K = FMath::Clamp(T / 0.28f, 0.f, 1.f);
	float Pop = 1.f + 2.2f * FMath::Cube(K - 1.f) + 1.2f * FMath::Square(K - 1.f);
	const float Reste = HasAuthority() ? GetLifeSpan() : 0.f;
	if (Reste > 0.f) Pop *= FMath::Clamp(Reste / 0.25f, 0.f, 1.f);
	Pop = FMath::Max(Pop, 0.002f);
	if (Shade) Shade->SetRelativeScale3D(FVector(1.f, Pop, Pop));

	for (int32 i = 0; i < Decor.Num(); ++i)
	{
		UStaticMeshComponent* C = Decor[i];
		if (!C || !Mouvs.IsValidIndex(i)) continue;
		const FMouv& M = Mouvs[i];
		const AArcCharacterBase* On = M.Slot != INDEX_NONE && Held.IsValidIndex(M.Slot) ? Held[M.Slot].Get() : nullptr;
		if (M.Slot != INDEX_NONE)
		{
			const bool bOn = On && !On->IsDead();
			if (C->IsVisible() != bOn) C->SetVisibility(bOn);
			if (!bOn) continue;
		}
		FVector L = M.Pos;
		FVector Sc = M.Scale;
		FRotator R = M.Rot;
		const float U = T * M.Rythme + M.Phase;
		const int32 Cycle = FMath::FloorToInt(U);
		const float F = U - Cycle;
		switch (M.Type)
		{
		case EMouv::Fixe: break;
		case EMouv::Bulle:
		{
			// gonfle doucement, puis crève en s'étalant ; la suivante sort ailleurs
			L += ArcZoneForme::DansDisque(Radius * 0.8f, i, Cycle);
			if (F < 0.82f)
			{
				const float G = FMath::InterpEaseOut(0.f, 1.f, F / 0.82f, 1.8f);
				Sc *= G * (1.f + 0.05f * FMath::Sin(F * 40.f));
			}
			else
			{
				const float E = (F - 0.82f) / 0.18f;
				Sc *= FVector(1.f + 0.7f * E, 1.f + 0.7f * E, 0.22f * (1.f - E) + 0.01f);
			}
			break;
		}
		case EMouv::Pluie:
		{
			const float Chute = FMath::Min(1.f, F / 0.8f);
			L += ArcZoneForme::DansDisque(Radius * 0.93f, i, Cycle);
			L.Z = CloudZ * (1.f - Chute) + 8.f;
			if (F > 0.8f) Sc = FVector(M.Scale.X * 3.4f, M.Scale.X * 3.4f, M.Scale.Z * 0.2f * (1.f - (F - 0.8f) / 0.2f)); // s'écrase au sol
			break;
		}
		case EMouv::Fleche:
		{
			// tombe en 0,2 cycle, reste plantée en vibrant, puis rentre dans le sol
			const FVector But = ArcZoneForme::DansDisque(Radius * 0.92f, i, Cycle);
			R = FRotator(-60.f + 16.f * (ArcZoneForme::Hasard(i, Cycle, 3) - 0.5f), 205.f + 30.f * (ArcZoneForme::Hasard(i, Cycle, 4) - 0.5f), 0);
			L = But + FVector(0, 0, 3.f);
			const float Chute = 0.2f;
			if (F < Chute) L -= R.Vector() * 1000.f * (1.f - F / Chute);
			else R.Pitch += 7.f * FMath::Exp(-(F - Chute) * 14.f) * FMath::Sin((F - Chute) * 70.f);
			if (F > 0.88f) Sc *= FMath::Max(0.002f, (1.f - F) / 0.12f);
			break;
		}
		case EMouv::Tentacule:
		{
			const float Sortie = FMath::Clamp((T - 0.05f * (i / 2)) / 0.35f, 0.f, 1.f);
			Sc *= FVector(0.6f + 0.4f * Sortie, 0.6f + 0.4f * Sortie, FMath::Max(0.01f, Sortie * (1.f + 0.08f * FMath::Sin(U * 9.f))));
			R.Pitch += 15.f * FMath::Sin(U * 2.f * PI);
			R.Roll += 12.f * FMath::Cos(U * 1.4f * PI + i);
			R.Yaw += 25.f * FMath::Sin(U * 2.2f + i);
			break;
		}
		case EMouv::Ronde:
			L = M.Pos.RotateAngleAxis(T * M.Rythme * 360.f, FVector::UpVector);
			if (M.Pos.SizeSquared2D() > 1.f)
			{
				L.Z += 12.f * FMath::Sin(T * 2.6f + M.Phase * 2.f * PI);
				R.Yaw += 28.f * FMath::Sin(T * 1.7f + M.Phase * 9.f);
			}
			else R.Yaw += T * M.Rythme * 360.f;
			break;
		case EMouv::Nuage:
			L.Z += CloudZ;
			if (CloudOpen > 0.01f)
			{
				Sc *= 1.f - 0.35f * CloudOpen;
				const float Side = M.Pos.Y >= HeadY ? 1.f : -1.f;
				const float Clear = HeadY + Side * (HeadHalf + 90.f * Sc.X);
				if (Side * (Clear - L.Y) > 0.f) L.Y = FMath::Lerp(L.Y, double(Clear), double(CloudOpen));
			}
			L += FVector(12.f * FMath::Sin(U * 2.f * PI), 16.f * FMath::Cos(U * 2.f * PI), 8.f * FMath::Sin(U * 4.f * PI));
			Sc *= FVector(1.f + 0.04f * FMath::Sin(U * 4.f * PI), 1.f, 1.f + 0.06f * FMath::Cos(U * 4.f * PI));
			break;
		case EMouv::Eclair:
			L.Z += CloudZ;
			// deux clignotements par cycle
			Sc *= (F < 0.1f || (F > 0.16f && F < 0.24f)) ? 1.f : 0.002f;
			break;
		}
		if (On)
		{
			// il suit son personnage ; la hauteur grandit avec lui (un ogre porte son nuage plus haut qu'un gobelin)
			const float Haut = On->GetSimpleCollisionHalfHeight() / 88.f;
			C->SetWorldLocationAndRotation(On->GetActorLocation() + FVector(L.X, L.Y, L.Z * FMath::Max(0.75f, Haut)), R);
			C->SetRelativeScale3D(Sc * Pop);
			continue;
		}
		const bool bAuSol = M.Type != EMouv::Pluie && M.Type != EMouv::Fleche;
		C->SetRelativeLocationAndRotation(bAuSol ? FVector(L.X * Pop, L.Y * Pop, L.Z) : L, R);
		C->SetRelativeScale3D(Sc * Pop);
	}
}

void AArcZone::LifeSpanExpired()
{
	if (HasAuthority()) ArcPerks::EndZone(*this);
	Super::LifeSpanExpired();
}

void AArcZone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Animations locales
	if (GetNetMode() != NM_DedicatedServer)
	{
		const bool bActive = IsActive();
		if (Root && !bHeld) Root->SetVisibility(bActive, true);
		if (bActive)
		{
			if (Kind == EArcZoneKind::StormCloud) PlaceCloud(DeltaSeconds);
			Animate();
			LookAge += DeltaSeconds;
		}
	}
	if (!HasAuthority() || !IsActive()) return;
	ArcPerks::TickZone(*this, DeltaSeconds);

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
			TArray<AArcCharacterBase*> In;
			if (bHeld) for (AArcCharacterBase* C : Held) { if (IsValid(C)) In.Add(C); }
			else In = ArcRules::CharactersIn(GetWorld(), GetActorLocation(), Radius, 400.f);
			In.RemoveAll([this](AArcCharacterBase* C) { return !Hostile(C) || C->IsDead(); });
			if (bHeld && In.Num() == 0) return; // personne : il ne frappe pas le sol pour rien
			FVector P = GetActorLocation() + FVector(FMath::FRandRange(-Radius, Radius) * 0.6f, FMath::FRandRange(-Radius, Radius) * 0.6f, 0);
			if (In.Num() > 0) P = In[FMath::RandRange(0, In.Num() - 1)]->GetActorLocation();
			P = ArcRules::GroundPoint(GetWorld(), P);
			if (Kind == EArcZoneKind::StormCloud)
			{
				if (GS) GS->MulticastBeam(P + FVector(0, 0, CloudZ), P, Arc::ElementColor(EArcElement::Lightning), true);
				ArcRules::Explode(GetWorld(), P, 130.f, Damage, EArcElement::Lightning, Source.Get(), 0.f);
			}
			else
			{
				if (GS) GS->MulticastBurst(P + FVector(0, 0, 60), bHeld ? 80.f : 180.f, FLinearColor(0.5f, 0.15f, 0.6f));
				for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), P, bHeld ? 130.f : 200.f))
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
	TArray<AArcCharacterBase*> In;
	if (bHeld)
	{
		Catch();
		for (AArcCharacterBase* C : Held) In.Add(C);
		if (HelpsAllies())
		{
			// les ennemis collés à un allié protégé en souffrent
			constexpr float Touch = 230.f;
			for (const AArcCharacterBase* Ally : Held)
			{
				for (AArcCharacterBase* C : ArcRules::CharactersIn(W, Ally->GetActorLocation(), Touch, 300.f)) if (Hostile(C)) In.AddUnique(C);
			}
		}
	}
	else In = ArcRules::CharactersIn(W, L, Radius, 300.f);
	AArcCharacterBase* Src = Source.Get();
	AArcElements* Floor = AArcElements::Get(W);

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

	case EArcZoneKind::Toxic:
		for (AArcCharacterBase* C : In)
		{
			// les pieds dans l'eau, on n'est pas dans la boue
			if (!C->bHovering && Hostile(C) && !C->IsInWater() && !(Floor && Floor->IsWet(FVector(C->GetActorLocation().X, C->GetActorLocation().Y, C->GetFeetZ())))) C->AddStatus(EArcStatus::Poisoned, 2.f);
		}
		break;

	case EArcZoneKind::Blood:
	{
		int32 Drunk = 0;
		for (AArcCharacterBase* C : In)
		{
			if (!Hostile(C)) continue;
			FArcHit H;
			H.Damage = Damage * 0.5f;
			H.bDot = true;
			C->ReceiveHit(H, Src);
			++Drunk;
		}
		if (Src && Drunk > 0) Src->Heal(HealPerSec * 0.5f * FMath::Min(Drunk, 6), false); // au-delà de six, elle déborde
		break;
	}

	case EArcZoneKind::StormCloud:
		// la pluie mouille les ennemis qui sont dessous et éteint les alliés en feu
		for (AArcCharacterBase* C : In)
		{
			if (!Hostile(C) && !C->HasStatus(EArcStatus::Burning)) continue;
			C->ApplyElement(EArcElement::Water, Src);
			// ce qui tombe existe : une petite flaque sous chacun, qui éteint le feu qu'elle touche
			const FVector Feet(C->GetActorLocation().X, C->GetActorLocation().Y, C->GetFeetZ());
			if (Hostile(C) && Floor && !Floor->IsWet(Feet)) Floor->Spill(Feet, 90.f, Src);
		}
		ArcRules::DouseFires(W, L, Radius * 0.8f);
		break;

	case EArcZoneKind::ArrowRain:
		for (AArcCharacterBase* C : In)
		{
			if (!Hostile(C)) continue;
			FArcHit H;
			H.Damage = Damage * 0.25f;
			H.bDot = true;
			H.Element = Element;
			C->ReceiveHit(H, Src);
		}
		ArcRules::ElementAt(W, L, Radius * 0.8f, Element, Src, 0.f);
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
				AArcPlayerState::CreditHeal(Src, C, C->Heal(HealPerSec * 0.5f, false));
				if (Perk.bBastion) C->AddStatus(EArcStatus::Shielded, 0.8f); // un peu plus que le temps entre deux passages
			}
		}
		break;

	case EArcZoneKind::Fiesta:
		++Beats;
		for (AArcCharacterBase* C : In)
		{
			if (Hostile(C))
			{
				// une seconde de danse, une seconde et demie de répit : la piste ne bloque personne pour de bon
				if (Perk.bDanceFloor && Beats % 5 == 1) C->AddStatus(EArcStatus::Dancing, 1.f);
				continue;
			}
			if (C->BaseSpeed <= 0.f) continue;
			C->AddStatus(EArcStatus::Haste, 0.8f);
			if (!Perk.bDanceFloor) C->AddStatus(EArcStatus::Frenzy, 0.8f);
			AArcPlayerState::CreditHeal(Src, C, C->Heal(HealPerSec * 0.005f * C->GetMaxHealth(), false));
		}
		break;

	default:
		break;
	}
}
