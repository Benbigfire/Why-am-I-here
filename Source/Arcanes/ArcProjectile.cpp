#include "ArcProjectile.h"
#include "ArcCasse.h"
#include "ArcModel.h"
#include "ArcMusic.h"
#include "ArcGuard.h"
#include "ArcClay.h"
#include "ArcLisible.h"
#include "ArcAim.h"
#include "ArcCharacterBase.h"
#include "ArcRules.h"
#include "ArcPerks.h"
#include "ArcHero.h"
#include "ArcWater.h"
#include "ArcGameState.h"
#include "EngineUtils.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

AArcProjectile::AArcProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);
	SetNetUpdateFrequency(30.f);

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	RootComponent = Sphere;
	Sphere->InitSphereRadius(15.f);
	Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Sphere->SetCollisionObjectType(ECC_WorldDynamic);
	Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	Sphere->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Sphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Sphere->SetGenerateOverlapEvents(true);
	Sphere->SetCanEverAffectNavigation(false);

	Move = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Move"));
	Move->UpdatedComponent = Sphere;
	Move->InitialSpeed = 3000.f;
	Move->MaxSpeed = 6000.f;
	Move->bRotationFollowsVelocity = true;
	Move->ProjectileGravityScale = 0.f;
	Move->bShouldBounce = false;

	LookRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Look"));
	LookRoot->SetupAttachment(Sphere);
}

void AArcProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcProjectile, Color);
	DOREPLIFETIME(AArcProjectile, Size);
	DOREPLIFETIME(AArcProjectile, Speed);
	DOREPLIFETIME(AArcProjectile, Look);
	DOREPLIFETIME(AArcProjectile, Element);
	DOREPLIFETIME(AArcProjectile, bOrbit);
	DOREPLIFETIME(AArcProjectile, bPastDecor);
	DOREPLIFETIME(AArcProjectile, bHostile);
	DOREPLIFETIME(AArcProjectile, bWhiteLine);
}

AArcProjectile* AArcProjectile::Launch(UWorld* W, const FArcAbility& Ab, const FVector& From, const FVector& Dir, AArcCharacterBase* Src, float InDamageScale, bool bInIgnite, AArcCharacterBase* AimTarget, float BendDegPerSec,
	const TSet<TWeakObjectPtr<AArcCharacterBase>>* Skip)
{
	if (!W) return nullptr;
	const FTransform T(Dir.Rotation(), From);
	AArcProjectile* P = W->SpawnActorDeferred<AArcProjectile>(AArcProjectile::StaticClass(), T, Src, Src, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!P) return nullptr;
	P->Ability = Ab;
	P->DamageScale = InDamageScale;
	P->bIgnite = bInIgnite;
	P->BouncesLeft = Ab.Bounces;
	if (Skip) P->AlreadyHit = *Skip;
	P->bOrbit = Ab.Perk.bOrbit;
	P->OrbitDeg = Dir.Rotation().Yaw;
	if (P->bOrbit) P->Sphere->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore); // il passe au-dessus du décor
	P->Source = Src;
	P->BendTarget = AimTarget;
	P->bPastDecor = AimTarget && AimTarget->IsOutboard();
	P->BendRate = FMath::Max(BendDegPerSec, Ab.Homing);
	P->SourceTeam = Src ? Src->GetTeam() : EArcTeam::Neutral;
	P->bHostile = Src && Src->GetTeam() == EArcTeam::Monsters;
	P->Color = bInIgnite ? Arc::ElementColor(EArcElement::Fire) : Ab.Color;
	P->Size = Ab.Size;
	P->Speed = Ab.Speed;
	P->Element = Ab.Element;
	const float Full = P->bHostile ? Ab.Size : Ab.Size / ArcLisible::SpellSize;
	static const FName Guns[] = { TEXT("revolver"), TEXT("akimbo"), TEXT("tromblon"), TEXT("barillet"), TEXT("ricochet"), TEXT("midi_pile") }; // le pistolero
	for (const FName& Gun : Guns) P->bWhiteLine |= Ab.Id == Gun;
	if (Ab.Id == TEXT("balle") || P->bWhiteLine) P->Look = EArcProjLook::Bullet;
	else if (Ab.Id == TEXT("morsure")) P->Look = EArcProjLook::Book;
	else if (Ab.Id == TEXT("lance_sang")) P->Look = EArcProjLook::Lance;
	else if (Ab.Id == TEXT("bulles")) P->Look = EArcProjLook::Bubble;
	else if (Ab.Id == TEXT("coup_de_grace")) P->Look = EArcProjLook::Blade;
	else if (Ab.Homing > 0.f && Ab.Id != TEXT("forge_baton")) P->Look = EArcProjLook::Note;
	else if (Ab.bArrow) P->Look = EArcProjLook::Arrow;
	else if (Ab.Element == EArcElement::Fire && Full >= 40.f) P->Look = EArcProjLook::Fireball;
	else if (Ab.bHeavy && Full >= 35.f) P->Look = EArcProjLook::Hammer;
	else if (Ab.Element == EArcElement::Poison) P->Look = EArcProjLook::Spit;
	P->Sphere->SetSphereRadius(FMath::Clamp(Ab.Size * 0.8f, P->bHostile ? 10.f : ArcLisible::MinHitRadius, 60.f));
	P->Move->InitialSpeed = Ab.Speed;
	P->Move->MaxSpeed = Ab.Speed * 1.5f;
	P->Move->ProjectileGravityScale = Ab.Gravity;
	if (Src) P->Sphere->IgnoreActorWhenMoving(Src, true);
	P->FinishSpawning(T);
	P->SetLifeSpan(Ab.Life);
	return P;
}

void AArcProjectile::BeginPlay()
{
	Super::BeginPlay();
	if (bPastDecor) Sphere->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore);
	if (HasAuthority())
	{
		Sphere->OnComponentBeginOverlap.AddDynamic(this, &AArcProjectile::OnOverlap);
		Sphere->OnComponentHit.AddDynamic(this, &AArcProjectile::OnBlock);
	}
	else
	{
		Move->Velocity = GetActorForwardVector() * Speed;
	}
	if (bOrbit) Move->Deactivate();
	BuildLook();
	// Pas de son au départ : répété à chaque sort, il devenait pénible. Seul l'impact s'entend.
}

namespace ArcProj
{
	const FLinearColor Bois(0.42f, 0.2f, 0.07f), Suie(0.13f, 0.11f, 0.12f), Rouge(0.8f, 0.07f, 0.02f), Orange(1.f, 0.24f, 0.02f), Jaune(1.f, 0.46f, 0.04f), Creme(1.f, 0.8f, 0.4f);

	/** Même teinte, plus franche : la lueur éclaircit déjà beaucoup la pâte. */
	FLinearColor Franche(const FLinearColor& C, float Force)
	{
		const float M = FMath::Max3(C.R, C.G, C.B);
		if (M < 0.01f) return C;
		return FLinearColor(FMath::Pow(C.R / M, Force) * M, FMath::Pow(C.G / M, Force) * M, FMath::Pow(C.B / M, Force) * M);
	}

	/** Oriente une pièce longue (qui part vers +Z) dans une direction. */
	FQuat Vers(const FVector& D)
	{
		return FRotationMatrix::MakeFromZX(D.GetSafeNormal(), FMath::Abs(D.Z) > 0.9f ? FVector::ForwardVector : FVector::UpVector).ToQuat();
	}

	/** Point sur un cercle autour de l'axe de vol. */
	FVector Autour(float Deg)
	{
		return FVector(0.f, FMath::Cos(FMath::DegreesToRadians(Deg)), FMath::Sin(FMath::DegreesToRadians(Deg)));
	}
}

FArcProjPart& AArcProjectile::AddPiece(const TCHAR* Piece, const FVector& Pos, const FQuat& Rot, const FVector& Scale, const FLinearColor& Tint, float Glow, bool bTurns)
{
	FArcProjPart& P = Pieces.AddDefaulted_GetRef();
	P.Pos = Pos * LookScale;
	P.Rot = Rot;
	P.Scale = Scale * LookScale;
	P.Phase = Pieces.Num() * 1.7f;
	P.Comp = ArcClay::Add(this, bTurns ? LookRoot.Get() : static_cast<USceneComponent*>(Sphere), Piece, P.Pos, Rot.Rotator(), P.Scale, Tint, Glow);
	return P;
}

void AArcProjectile::AddShed(const TCHAR* Piece, int32 N, float Period, float PieceScale, const FLinearColor& Tint, float Glow, const FVector& Drift)
{
	for (int32 i = 0; i < N; ++i)
	{
		FArcProjPart& P = AddPiece(Piece, ArcProj::Autour(i * 140.f + 60.f) * FullSize * 0.3f, FQuat::Identity, FVector(PieceScale * (i % 2 ? 0.75f : 1.f)), Tint, Glow, false);
		P.Shed = Period;
		P.Phase = float(i) / N;
		P.Drift = Drift;
	}
}

void AArcProjectile::AddTail(float Back, float Length, float Width, const FLinearColor& Tint, float Glow)
{
	FArcProjPart& P = AddPiece(TEXT("sillage"), FVector(-Back, 0, 0), FQuat::Identity, FVector(Length, Width, Width), Tint, Glow, false);
	P.bTail = true;
	P.Spin = FRotator(0, 0, 540);
}

void AArcProjectile::AddLight(float Intensity, float Radius)
{
	if (LookScale < 1.f)
	{
		// un petit tir éclaire peu ; à plusieurs, seules les grosses boules gardent une lumière
		if (FullSize < 40.f) return;
		Intensity *= 0.4f;
		Radius *= 0.6f;
	}
	Light = NewObject<UPointLightComponent>(this);
	Light->SetupAttachment(Sphere);
	Light->SetRelativeLocation(FVector(-40, 0, 90.f + FullSize * 1.8f));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(Intensity);
	Light->SetAttenuationRadius(Radius);
	Light->SetLightColor(Color);
	Light->SetCastShadows(false);
	Arc::SoftLight(Light);
	Light->RegisterComponent();
	LightPeak = Intensity;
}

/** Boule de feu : coeur crème serré dans des langues balayées vers l'arrière, fumée et braises semées. */
void AArcProjectile::BuildFire(float K, int32 Flames)
{
	FArcProjPart& B = AddPiece(TEXT("boule_feu"), FVector::ZeroVector, FQuat::Identity, FVector(K), FLinearColor::White, 0.7f);
	B.Pulse = 0.05f;
	const FLinearColor TonsFeu[] = { ArcProj::Rouge, ArcProj::Orange, ArcProj::Jaune };
	const TCHAR* FormesLangue[] = { TEXT("flamme_1"), TEXT("flamme_2"), TEXT("flamme_3") };
	for (int32 i = 0; i < Flames; ++i)
	{
		const FVector Cote = ArcProj::Autour(360.f * i / Flames);
		const float L = K * (i % 2 ? 0.62f : 0.82f);
		FArcProjPart& P = AddPiece(FormesLangue[i % 3], (Cote * 0.3f - FVector(0.4f, 0, 0)) * K * 100.f, ArcProj::Vers(FVector(-1, 0, 0) + Cote * 0.32f), FVector(K * 0.85f, K * 0.85f, L), TonsFeu[i % 3], 0.8f);
		P.Sway = FRotator(13.f, 0.f, 10.f);
		P.Pulse = 0.12f;
	}
	LookSpin = FRotator(0, 0, 160);
	AddShed(TEXT("fumee"), 4, 0.5f, K * 0.42f, ArcProj::Suie, 0.f, FVector(0, 0, 90));
	AddShed(TEXT("miette"), 3, 0.35f, K * 0.12f, ArcProj::Jaune, 1.5f, FVector(0, 0, -60));
	AddLight(20.f + K * 30.f, 500.f + K * 250.f);
}

/** Vraie flèche, un peu trop grosse : hampe, fer à barbelures, empennage, et une garniture selon l'élément. */
void AArcProjectile::BuildArrow()
{
	const EArcStyle Style = ArcClay::StyleOf(Color);
	const FLinearColor TonVif = ArcProj::Franche(Color, 1.7f);
	const float K = 1.f + (FullSize - 14.f) * 0.02f;
	const bool bSimple = Style == EArcStyle::Neutre || Style == EArcStyle::Fumee || Style == EArcStyle::Sang;
	AddPiece(TEXT("hampe"), FVector::ZeroVector, FQuat::Identity, FVector(1.3f, 1.7f, 1.7f) * K, ArcProj::Bois, 0.5f);
	AddPiece(TEXT("plumes"), FVector(-92.f * K, 0, 0), FQuat::Identity, FVector(1.7f) * K, bSimple ? FLinearColor(0.8f, 0.1f, 0.05f) : TonVif, 0.9f);
	const FVector Tete(88.f * K, 0, 0);
	LookSpin = FRotator(0, 0, 420);

	if (Style == EArcStyle::Froid)
	{
		AddPiece(TEXT("eclat_double"), Tete + FVector(22, 0, 0), ArcProj::Vers(FVector(1, 0, 0)), FVector(1.5f, 1.5f, 1.05f) * K, TonVif, 1.2f);
		for (int32 i = 0; i < 4; ++i)
		{
			const FVector Cote = ArcProj::Autour(90.f * i + 45.f);
			AddPiece(TEXT("eclat"), Tete - FVector(14, 0, 0), ArcProj::Vers(FVector(-0.75f, 0, 0) + Cote), FVector(0.75f, 0.75f, 0.5f) * K, FMath::Lerp(TonVif, FLinearColor::White, 0.35f), 0.9f);
		}
		AddShed(TEXT("eclat_double"), 4, 0.16f, 0.3f, TonVif, 1.2f, FVector(0, 0, -120));
		AddTail(118.f * K, 2.2f, 0.42f, TonVif, 0.8f);
		AddLight(10.f, 420.f);
		return;
	}
	AddPiece(TEXT("pointe"), Tete, FQuat::Identity, FVector(1.35f) * K, bSimple ? FLinearColor(0.62f, 0.66f, 0.74f) : FMath::Lerp(TonVif, FLinearColor(0.5f, 0.5f, 0.55f), 0.4f), 0.7f);
	switch (Style)
	{
	case EArcStyle::Feu:
	{
		// grosse charge rougeoyante ficelée derrière le fer
		AddPiece(TEXT("boule_feu"), Tete - FVector(26, 0, 0), FQuat::Identity, FVector(0.62f) * K, FLinearColor::White, 0.7f).Pulse = 0.12f;
		for (int32 i = 0; i < 3; ++i)
		{
			const FVector Cote = ArcProj::Autour(120.f * i);
			FArcProjPart& P = AddPiece(TEXT("flamme_1"), Tete - FVector(36, 0, 0) + Cote * 12.f, ArcProj::Vers(FVector(-1, 0, 0) + Cote * 0.4f), FVector(0.7f, 0.7f, 0.7f) * K, i ? ArcProj::Orange : ArcProj::Jaune, 0.8f);
			P.Sway = FRotator(16.f, 0, 12.f);
		}
		AddShed(TEXT("miette"), 3, 0.18f, 0.13f, ArcProj::Jaune, 1.5f, FVector(0, 0, -80));
		AddShed(TEXT("fumee"), 2, 0.26f, 0.3f, ArcProj::Suie, 0.f, FVector(0, 0, 60));
		AddLight(24.f, 550.f);
		break;
	}
	case EArcStyle::Huile: case EArcStyle::Poison: case EArcStyle::Eau:
	{
		// pâton gluant sur le fer, qui goutte
		FArcProjPart& G = AddPiece(TEXT("goutte"), Tete - FVector(22, 0, 0), ArcProj::Vers(FVector(-1, 0, 0)), FVector(0.85f, 0.85f, 0.9f) * K, TonVif, 0.8f);
		G.Pulse = 0.12f;
		for (int32 i = 0; i < 2; ++i)
		{
			FArcProjPart& D = AddPiece(TEXT("goutte"), FVector(20.f - 45.f * i, i ? 9.f : -9.f, -10.f), ArcProj::Vers(FVector(-0.8f, i ? 0.5f : -0.5f, 0.3f)), FVector(0.36f), TonVif, 0.8f);
			D.Pulse = 0.25f;
		}
		AddShed(TEXT("goutte"), 5, 0.24f, 0.32f, TonVif, 0.8f, FVector(0, 0, -260));
		AddTail(118.f * K, 1.7f, 0.4f, TonVif, 0.6f);
		break;
	}
	case EArcStyle::Foudre:
		for (int32 i = 0; i < 3; ++i)
		{
			FArcProjPart& Z = AddPiece(TEXT("zigzag"), Tete - FVector(10.f + 45.f * i, 0, 0), FRotator(40.f * i, 90.f, 60.f * i).Quaternion(), FVector(0.75f - 0.1f * i) * K, TonVif, 2.f);
			Z.Spin = FRotator(0, 2900, 1700);
			Z.Jerk = 24.f;
		}
		AddShed(TEXT("zigzag"), 3, 0.14f, 0.45f, TonVif, 1.6f, FVector::ZeroVector);
		AddTail(118.f * K, 2.2f, 0.4f, TonVif, 1.f);
		AddLight(14.f, 450.f);
		break;
	default:
		AddTail(118.f * K, 2.4f, 0.38f, ArcProj::Franche(Color, 1.3f), 0.45f);
		if (!bSimple)
		{
			AddShed(TEXT("astre"), 3, 0.16f, 0.35f, TonVif, 1.4f, FVector::ZeroVector);
			AddLight(10.f, 420.f);
		}
		break;
	}
}

/** Marteau lancé : il tourne à plat, presque face à la caméra, avec une traînée courbe. */
void AArcProjectile::BuildHammer()
{
	const EArcStyle Style = ArcClay::StyleOf(Color);
	const FLinearColor TonVif = ArcProj::Franche(Color, 1.7f);
	const float S = FullSize / 50.f * 1.15f;
	const bool bLueur = Style != EArcStyle::Neutre && Style != EArcStyle::Fumee;
	const FLinearColor Tete = bLueur ? TonVif : FLinearColor(0.42f, 0.5f, 0.66f);
	AddPiece(TEXT("marteau_tete"), FVector(38.f * S, 0, 0), FQuat::Identity, FVector(S), Tete, bLueur ? 0.6f : 0.35f);
	AddPiece(TEXT("marteau_manche"), FVector(38.f * S, 0, 0), FQuat::Identity, FVector(S, S * 1.25f, S * 1.25f), ArcProj::Bois, 0.5f);
	AddPiece(TEXT("boule"), FVector(-88.f * S, 0, 0), FQuat::Identity, FVector(S * 0.27f), Tete, bLueur ? 0.6f : 0.35f); // pommeau
	// traînée de rotation derrière la tête
	AddPiece(TEXT("taille_2"), FVector(0, 0, -6), FRotator(0, -62.f, 0).Quaternion(), FVector(S * 0.9f), Tete * 0.9f, bLueur ? 0.6f : 0.3f);
	LookBase = FRotator(18.f, 0.f, 0.f).Quaternion();
	LookSpin = FRotator(0, 760, 0);
	if (Style == EArcStyle::Foudre)
	{
		for (int32 i = 0; i < 3; ++i)
		{
			FArcProjPart& Z = AddPiece(TEXT("zigzag"), FVector(38.f * S, (i - 1) * 45.f * S, 20.f), FRotator(0, 90.f * i, 0).Quaternion(), FVector(0.8f * S), TonVif, 2.f);
			Z.Spin = FRotator(1500, 2900, 0);
			Z.Jerk = 24.f;
		}
	}
	const bool bSacre = Style == EArcStyle::Sacre;
	AddShed(bSacre ? TEXT("croix") : (Style == EArcStyle::Foudre ? TEXT("zigzag") : TEXT("copeau")), 4, 0.3f, bSacre ? 0.4f : 0.34f, TonVif, bLueur ? 1.5f : 0.6f, FVector(0, 0, bSacre ? 50.f : -120.f));
	if (bLueur) AddLight(28.f, 600.f);
}

/** Crachat : grosse goutte qui ballotte, bulles dessus, gouttelettes derrière. */
void AArcProjectile::BuildDrop(float K)
{
	const FLinearColor TonVif = ArcProj::Franche(Color, 1.5f), TonClair = FMath::Lerp(TonVif, FLinearColor(1.f, 1.f, 0.7f), 0.3f);
	FArcProjPart& G = AddPiece(TEXT("crachat"), FVector::ZeroVector, FQuat::Identity, FVector(K * 1.15f, K, K), TonVif, 0.3f);
	G.Sway = FRotator(9, 9, 0);
	G.Pulse = 0.14f;
	for (int32 i = 0; i < 2; ++i)
	{
		FArcProjPart& B = AddPiece(TEXT("boule"), (ArcProj::Autour(170.f * i + 60.f) * 0.32f - FVector(0.1f * i, 0, 0)) * K * 100.f, FQuat::Identity, FVector(K * (i ? 0.18f : 0.26f)), TonClair, 0.6f);
		B.Pulse = 0.25f;
		B.Freq = 18.f;
	}
	LookSpin = FRotator(0, 0, 200);
	AddShed(TEXT("goutte"), 5, 0.42f, K * 0.42f, TonVif, 0.9f, FVector(0, 0, -110));
	AddLight(12.f, 420.f);
}

/** Lance : une longue pointe tordue, des échardes autour, des gouttes derrière. */
void AArcProjectile::BuildLance(float K)
{
	const bool bBone = Color.G > 0.4f;
	const FLinearColor Vif = bBone ? FLinearColor(0.85f, 0.78f, 0.6f) : FLinearColor(0.75f, 0.02f, 0.03f), Sombre = bBone ? FLinearColor(0.5f, 0.42f, 0.3f) : FLinearColor(0.22f, 0.f, 0.02f);
	const FQuat Pointe = ArcProj::Vers(FVector(1, 0, 0));
	AddPiece(TEXT("eclat_double"), FVector(55.f * K, 0, 0), Pointe, FVector(1.1f, 1.1f, 2.6f) * K, Vif, bBone ? 0.3f : 0.7f);
	AddPiece(TEXT("eclat_double"), FVector(-35.f * K, 0, 0), Pointe, FVector(0.8f, 0.8f, 2.2f) * K, Sombre, 0.2f);
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector Cote = ArcProj::Autour(90.f * i);
		AddPiece(TEXT("eclat"), FVector((10.f - 22.f * i) * K, 0, 0) + Cote * 8.f * K, ArcProj::Vers(FVector(-1, 0, 0) + Cote * 0.75f), FVector(0.55f, 0.55f, 0.6f) * K, i % 2 ? Vif : Sombre, 0.4f);
	}
	LookSpin = FRotator(0, 0, 620);
	AddShed(bBone ? TEXT("eclat") : TEXT("goutte"), 5, 0.26f, K * 0.4f, Vif, 0.5f, FVector(0, 0, -160));
	AddTail(60.f * K, 2.4f * K, 0.5f * K, Sombre, 0.4f);
	AddLight(12.f, 420.f);
}

/** Le livre vivant en vol : ses deux moitiés claquent, comme des mâchoires, et il laisse des pages d'âme derrière lui. */
void AArcProjectile::BuildBook()
{
	for (int32 i = 0; i < 2; ++i)
	{
		UStaticMesh* Half = UArcModel::Mesh(TEXT("necromancien"), i ? TEXT("bouclier") : TEXT("arme"));
		// dos vers l'avant du vol, pages vers le haut : à plat, il bat des couvertures
		FArcProjPart& P = AddPiece(TEXT("boule"), FVector::ZeroVector, FRotator(-20.f, 0.f, 0.f).Quaternion() * FRotator(0.f, -90.f, 0.f).Quaternion(), FVector(Half ? 1.4f : 0.8f), FLinearColor::White, 0.f, false);
		P.Sway = FRotator(i ? 32.f : -32.f, 0.f, 0.f);
		P.Phase = 0.f; // les deux moitiés ensemble
		P.Freq = 16.f;
		if (!Half) continue;
		P.Comp->SetStaticMesh(Half);
		if (UMaterialInterface* Mat = UArcModel::Clay()) P.Comp->SetMaterial(0, Mat);
	}
	AddShed(TEXT("goutte"), 5, 0.3f, 0.3f, FLinearColor(0.2f, 1.f, 0.42f), 1.2f, FVector(0, 0, 60));
	AddLight(16.f, 480.f);
}

/** Trait magique : le caractère vient de l'élément. */
void AArcProjectile::BuildOrb(float K)
{
	const EArcStyle Style = ArcClay::StyleOf(Color);
	const FLinearColor TonVif = ArcProj::Franche(Color, 1.8f), TonClair = FMath::Lerp(Color, FLinearColor(1.f, 0.92f, 0.8f), 0.5f);
	switch (Style)
	{
	case EArcStyle::Feu:
		BuildFire(K * 0.95f, 5);
		return;
	case EArcStyle::Eau: case EArcStyle::Poison: case EArcStyle::Huile:
		BuildDrop(K * 1.6f);
		return;
	case EArcStyle::Froid:
		AddPiece(TEXT("eclat_double"), FVector(10, 0, 0), ArcProj::Vers(FVector(1, 0, 0)), FVector(1.7f, 1.7f, 1.5f) * K, TonVif, 1.2f);
		for (int32 i = 0; i < 5; ++i)
		{
			const FVector Cote = ArcProj::Autour(72.f * i);
			AddPiece(TEXT("eclat"), FVector(-8, 0, 0), ArcProj::Vers(FVector(-0.7f, 0, 0) + Cote), FVector(1.f, 1.f, 0.7f) * K, TonClair, 1.f);
		}
		LookSpin = FRotator(0, 0, 420);
		AddShed(TEXT("eclat_double"), 4, 0.24f, K * 0.45f, TonVif, 1.2f, FVector(0, 0, -100));
		break;
	case EArcStyle::Foudre:
		AddPiece(TEXT("boule"), FVector::ZeroVector, FQuat::Identity, FVector(K * 0.55f), TonClair, 0.8f).Pulse = 0.2f;
		for (int32 i = 0; i < 5; ++i)
		{
			FArcProjPart& Z = AddPiece(TEXT("zigzag"), FVector::ZeroVector, FRotator(25.f * (i - 2), 72.f * i, 0).Quaternion(), FVector(K * (i % 2 ? 1.6f : 2.f)), TonVif, 0.9f);
			Z.Spin = FRotator(0, 2900, 1300);
			Z.Jerk = 24.f;
		}
		AddShed(TEXT("zigzag"), 4, 0.24f, K * 0.6f, TonVif, 1.6f, FVector::ZeroVector);
		break;
	default:
	{
		// étoile vrillée qui tourne comme un moulinet, coeur clair, queue torsadée
		AddPiece(TEXT("astre"), FVector::ZeroVector, FQuat::Identity, FVector(K * 1.7f), TonVif, 0.8f);
		AddPiece(TEXT("boule"), FVector(0, 0, K * 12.f), FQuat::Identity, FVector(K * 0.4f), TonClair, 0.7f).Pulse = 0.12f;
		LookBase = FRotator(20.f, 0.f, 0.f).Quaternion();
		LookSpin = FRotator(0, 540, 0);
		AddShed(TEXT("astre"), 4, 0.26f, K * 0.55f, TonVif, 1.5f, FVector::ZeroVector);
		break;
	}
	}
	AddTail(K * 20.f, K * 4.f, K * (Style == EArcStyle::Froid || Style == EArcStyle::Foudre ? 1.f : 1.4f), TonVif, 0.6f);
	AddLight(22.f, 500.f);
}

/** Note de musique : elle fait toujours face à la caméra et se dandine ; chacune sa couleur, sauf avec une guitare élémentaire. */
void AArcProjectile::BuildNote(float K)
{
	const FLinearColor Party[] = { Color, FLinearColor(0.9f, 0.1f, 0.22f), FLinearColor(0.05f, 0.62f, 0.5f), FLinearColor(1.f, 0.78f, 0.12f) };
	const int32 Pick = Element == EArcElement::None ? int32(FMath::RandRange(0, 3)) : 0;
	const FLinearColor Tint = ArcProj::Franche(Party[Pick], 1.4f);
	AddPiece(Pick % 2 ? TEXT("croches") : TEXT("note"), FVector::ZeroVector, FQuat::Identity, FVector(K), Tint, 0.7f).Pulse = 0.1f;
	AddShed(TEXT("miette"), 3, 0.3f, K * 0.12f, Tint, 1.2f, FVector(0, 0, 60));
	AddLight(8.f, 350.f);
}

/** Grosse bulle qui se dandine, un reflet sur le dessus, et de petites bulles semées derrière elle. */
void AArcProjectile::BuildBubble(float K)
{
	const FLinearColor Clair = FMath::Lerp(Color, FLinearColor::White, 0.55f);
	AddPiece(TEXT("bulle"), FVector::ZeroVector, FQuat::Identity, FVector(K * 0.95f), Color, 0.5f).Pulse = 0.09f;
	AddPiece(TEXT("bulle"), FVector(K * 14.f, K * 12.f, K * 26.f), FQuat::Identity, FVector(K * 0.22f), Clair, 0.9f);
	AddShed(TEXT("bulle"), 4, 0.4f, K * 0.24f, Clair, 0.6f, FVector(0, 0, 70));
	AddLight(8.f, 320.f);
}

/** Croissant d'acier couché au ras du sol, large comme le coup. */
void AArcProjectile::BuildBlade(float K)
{
	const FLinearColor Vif = ArcProj::Franche(Color, 1.7f);
	AddPiece(TEXT("taille_3"), FVector(-40.f * K, 0, 0), FQuat::Identity, FVector(0.6f * K, 0.6f * K, 0.9f * K), Vif, 0.8f);
	AddShed(TEXT("eclat"), 4, 0.24f, K * 0.4f, Vif, 0.5f, FVector(0, 0, 90));
	AddLight(12.f, 420.f);
}

/** Tir ennemi : un oursin sombre à pointes vives, toujours le même. L'élément ne se lit que dans les miettes semées derrière. */
void AArcProjectile::BuildDanger()
{
	const FLinearColor Coeur(0.05f, 0.f, 0.03f);
	const float K = FMath::Clamp(Size / 26.f, 0.75f, 1.6f) * 0.7f;
	AddPiece(TEXT("boule"), FVector::ZeroVector, FQuat::Identity, FVector(K * 0.8f), Coeur, 0.f);
	// une longue pointe devant, des épines tout autour : la silhouette dit où il va
	AddPiece(TEXT("eclat"), FVector(K * 18.f, 0, 0), ArcProj::Vers(FVector(1, 0, 0)), FVector(K * 1.5f, K * 1.5f, K * 1.7f), ArcLisible::Danger, 1.6f);
	for (int32 i = 0; i < 6; ++i)
	{
		const FVector Cote = ArcProj::Autour(60.f * i);
		AddPiece(TEXT("eclat"), Cote * K * 16.f, ArcProj::Vers(Cote + FVector(i % 2 ? 0.45f : -0.45f, 0, 0)), FVector(K, K, K * 0.95f), ArcLisible::Danger, 1.6f);
	}
	LookSpin = FRotator(0, 0, 300);
	AddTail(K * 25.f, K * 3.f, K * 0.8f, ArcLisible::Danger * 0.5f, 0.6f);
	if (Element != EArcElement::None) AddShed(TEXT("miette"), 3, 0.3f, K * 0.35f, Arc::ElementColor(Element), 1.f, FVector(0, 0, -40));
}

/** Balle des bandits (Benjamin, 29 décembre) : sombre, cernée d'un trait blanc. Le noir se lit sur le sable, le blanc sur les wagons. Renvoyée, son trait devient doré. */
void AArcProjectile::BuildBullet()
{
	const float K = Size * 0.045f / LookScale;
	const bool bOurs = bWhiteLine && !bHostile;
	AddPiece(TEXT("balle"), FVector::ZeroVector, FQuat::Identity, FVector(K), bOurs ? Color : FLinearColor::White, bOurs ? 0.6f : 0.15f);
	UMaterialInterface* InkMat = ArcClay::Ink();
	if (!InkMat) return; // pas encore importé : la balle seule
	const FLinearColor Line = bHostile || bOurs ? FLinearColor::White : FLinearColor(1.f, 0.62f, 0.12f);
	const FLinearColor Trail = bOurs ? Color : Line; // les nôtres laissent un filet de couleur : on ne les prend pas pour celles des bandits
	auto Draw = [InkMat](const FArcProjPart& P, const FLinearColor& Tone)
	{
		P.Comp->SetMaterial(0, UMaterialInstanceDynamic::Create(InkMat, P.Comp));
		ArcClay::Tint(P.Comp, Tone, 1.f);
	};
	Draw(AddPiece(TEXT("balle_contour"), FVector::ZeroVector, FQuat::Identity, FVector(K), Line, 0.f), Line);
	// un filet de vitesse, fin : il dit d'où elle vient
	FArcProjPart& Wake = AddPiece(TEXT("sillage"), FVector(-60.f * K, 0, 0), FQuat::Identity, FVector(K * 2.4f, K * 0.32f, K * 0.32f), Trail, 0.f, false);
	Wake.bTail = true;
	Draw(Wake, Trail);
}

void AArcProjectile::OnRep_Hostile()
{
	if (HasActorBegunPlay()) BuildLook();
}

void AArcProjectile::BuildLook()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	for (FArcProjPart& P : Pieces)
	{
		if (P.Comp) P.Comp->DestroyComponent();
	}
	Pieces.Reset();
	if (Light) { Light->DestroyComponent(); Light = nullptr; }
	LookBase = FQuat::Identity;
	LookSpin = FRotator::ZeroRotator;
	LaunchedFrom = GetActorLocation();
	LookScale = bHostile ? 1.f : ArcLisible::SpellSize;
	FullSize = Size / LookScale;
	if (bHostile)
	{
		if (Look == EArcProjLook::Bullet) BuildBullet();
		else BuildDanger();
		PoseLook();
		return;
	}
	const float S = FullSize / 50.f;
	switch (Look)
	{
	case EArcProjLook::Arrow: BuildArrow(); break;
	case EArcProjLook::Fireball: BuildFire(S * 1.35f, 6); break;
	case EArcProjLook::Hammer: BuildHammer(); break;
	case EArcProjLook::Spit: BuildDrop(S * 1.7f); break;
	case EArcProjLook::Lance: BuildLance(S * 1.5f); break;
	case EArcProjLook::Book: BuildBook(); break;
	case EArcProjLook::Note: BuildNote(S * 1.7f); break;
	case EArcProjLook::Bubble: BuildBubble(S); break;
	case EArcProjLook::Blade: BuildBlade(S); break;
	case EArcProjLook::Bullet: BuildBullet(); break; // renvoyée par un bouclier
	default: BuildOrb(FMath::Max(0.45f, S * 1.25f)); break;
	}
	PoseLook();
}

void AArcProjectile::PoseLook()
{
	const float T = ArcClay::Step(LookAge);
	const FVector Vel = bOrbit ? GetActorForwardVector() * 1300.f : Move->Velocity;
	const float Gone = FVector::Dist(GetActorLocation(), LaunchedFrom);
	if (Look == EArcProjLook::Note) LookRoot->SetWorldRotation(FRotator(-42.f, 0.f, 16.f * FMath::Sin(T * 11.f)));
	else LookRoot->SetRelativeRotation(LookBase * (LookSpin * T).Quaternion());
	for (FArcProjPart& P : Pieces)
	{
		if (!P.Comp) continue;
		if (P.Shed > 0.f)
		{
			// semé à l'instant Born, il reste sur place dans le monde pendant que le projectile file
			const float Turn = FMath::FloorToFloat(LookAge / P.Shed - P.Phase);
			const float Born = (Turn + P.Phase) * P.Shed;
			const bool bOn = Born >= 0.f;
			if (P.Comp->IsVisible() != bOn) P.Comp->SetVisibility(bOn);
			if (!bOn) continue;
			const float A = FMath::Clamp(ArcClay::Step(LookAge - Born), 0.f, P.Shed);
			const float K = A / P.Shed;
			const FVector At = GetActorLocation() - Vel * (LookAge - Born) + P.Pos + P.Drift * A;
			const float Seed = Turn * 137.f + P.Phase * 360.f;
			P.Comp->SetWorldLocationAndRotation(At, FRotator(Seed + 300.f * A, Seed * 1.7f, Seed * 0.6f));
			P.Comp->SetWorldScale3D(P.Scale * FMath::Max(0.01f, FMath::Min(1.f, 0.45f + K * 4.f) * (1.f - K * K)));
			continue;
		}
		const float Tp = P.Jerk > 0.f ? FMath::FloorToFloat(T * P.Jerk) / P.Jerk : T;
		const float Wave = FMath::Sin(Tp * P.Freq + P.Phase);
		P.Comp->SetRelativeRotation(P.Rot * (P.Sway * Wave).Quaternion() * (P.Spin * Tp).Quaternion());
		FVector Sc = P.Scale * (1.f + P.Pulse * FMath::Sin(Tp * P.Freq * 1.3f + P.Phase * 2.f));
		if (P.bTail) Sc.X *= FMath::Clamp(Gone / (P.Scale.X * 100.f), 0.05f, 1.f);
		P.Comp->SetRelativeScale3D(Sc);
	}
	if (Light) Light->SetIntensity(LightPeak * (0.93f + 0.07f * FMath::Sin(T * 9.f)));
}
void AArcProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (GetNetMode() != NM_DedicatedServer)
	{
		LookAge += DeltaSeconds;
		PoseLook();
	}

	if (!HasAuthority() || bDone) return;
	// il brise les caisses qu'il traverse et continue : elles ne protègent personne
	const FVector Here = GetActorLocation();
	AArcCasse::SmashLine(GetWorld(), SmashFrom.IsZero() ? Here : SmashFrom, Here, Size);
	SmashFrom = Here;
	if (bOrbit) { TickOrbit(DeltaSeconds); return; }
	if (bReturning) { TickReturn(); return; }
	if (Ability.Perk.PulseRadius > 0.f) TickPulse(DeltaSeconds);
	// une note sans auditeur en cherche un, dès le départ et si le sien meurt en route
	if (Ability.Homing > 0.f && AlreadyHit.Num() == 0 && (!BendTarget.IsValid() || BendTarget->IsDead())) BendTarget = UArcMusic::Listener(*this, Source.Get());
	if (AArcCharacterBase* T = BendRate > 0.f ? BendTarget.Get() : nullptr)
	{
		if (T->IsDead() || AlreadyHit.Num() > 0) BendTarget.Reset();
		else
		{
			const FVector To = ArcAim::LeadPoint(GetActorLocation(), T->GetActorLocation(), T->GetVelocity(), Speed, FArcAimTuning().Lead);
			Move->Velocity = ArcAim::Bend(Move->Velocity, GetActorLocation(), To, BendRate * DeltaSeconds);
		}
	}
	// Un tir d'eau ou de froid éteint les feux qu'il survole, sans attendre l'impact.
	if (!bIgnite && (Ability.Element == EArcElement::Water || Ability.Element == EArcElement::Cold))
	{
		ArcRules::DouseFires(GetWorld(), GetActorLocation(), Size);
	}
	// L'eau arrête les projectiles : c'est là que le froid gèle et que le courant entre.
	if (AArcWater* Wt = AArcWater::FindAt(GetWorld(), GetActorLocation()))
	{
		if (GetActorLocation().Z < Wt->SurfaceZ + 15.f)
		{
			Impact(FVector(GetActorLocation().X, GetActorLocation().Y, Wt->SurfaceZ));
		}
	}
}

void AArcProjectile::LifeSpanExpired()
{
	if (HasAuthority() && !bDone && TurnBack()) return;
	if (HasAuthority() && !bDone && (Ability.ExplodeRadius > 0.f || Ability.bLeaveZone || Ability.Perk.Split > 0))
	{
		Impact(ArcRules::GroundPoint(GetWorld(), GetActorLocation()));
		return;
	}
	Super::LifeSpanExpired();
}

void AArcProjectile::OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* Other, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bDone) return;
	AArcCharacterBase* C = Cast<AArcCharacterBase>(Other);
	if (!C || C == Source.Get() || C->IsDead()) return;
	if (SourceTeam != EArcTeam::Neutral && C->GetTeam() == SourceTeam) return;
	if (AlreadyHit.Contains(C)) return;
	if (MaxReach > 0.f && FVector::Dist2D(C->GetActorLocation(), ReachFrom) > MaxReach) return;
	HitCharacter(C);
}

void AArcProjectile::OnBlock(UPrimitiveComponent* HitComp, AActor* Other, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (bDone || bReturning || TurnBack()) return;
	Impact(Hit.ImpactPoint);
}

FLinearColor AArcProjectile::ShownColor() const
{
	if (Look == EArcProjLook::Bullet) return FLinearColor(0.85f, 0.78f, 0.62f); // éclat de métal
	return bHostile ? ArcLisible::Danger : Color;
}

bool AArcProjectile::IsHostileTo(const AArcCharacterBase* C) const
{
	// le camp du tireur n'est connu que du serveur ; ailleurs, l'auteur du tir suffit
	const AArcCharacterBase* Src = HasAuthority() ? Source.Get() : Cast<AArcCharacterBase>(GetOwner());
	return Src && Src != C && Src->IsEnemyOf(C);
}

void AArcProjectile::SendBack(AArcCharacterBase* By, float Force)
{
	AArcCharacterBase* To = Source.Get();
	if (To && To->IsDead()) To = nullptr;
	const FVector Dir = To ? (To->GetActorLocation() - GetActorLocation()).GetSafeNormal() : -Move->Velocity.GetSafeNormal();
	if (To) Sphere->IgnoreActorWhenMoving(To, false);
	Sphere->IgnoreActorWhenMoving(By, true);
	Source = By;
	bHostile = By->GetTeam() == EArcTeam::Monsters;
	OnRep_Hostile(); // renvoyé, il change de camp et d'allure
	SetOwner(By);
	SourceTeam = By->GetTeam();
	AlreadyHit.Reset();
	AlreadyHit.Add(By);
	BouncesLeft = 0;
	DamageScale *= Force;
	Ability.bLeaveZone = false;
	if (To && To->bFireCreature && Ability.Element == EArcElement::Fire) Ability.Element = EArcElement::None; // sinon le follet ne sentirait rien
	BendTarget = To;
	BendRate = To ? 200.f : 0.f;
	Move->Velocity = Dir * Speed * 1.3f;
	SetActorRotation(Dir.Rotation());
	SetLifeSpan(3.f);
	ForceNetUpdate();
}

void AArcProjectile::HitCharacter(AArcCharacterBase* C)
{
	// Le côté du coup se compte depuis la cible : quand une image dure longtemps, le tir l'a déjà dépassée et semblerait venir de derrière.
	const FVector From = C->GetActorLocation() - Move->Velocity.GetSafeNormal() * 200.f;
	float Force = 1.f;
	UArcGuard* Guard = UArcGuard::Of(C);
	if (Guard && Guard->ReturnsShot(From, Force))
	{
		SendBack(C, Force);
		return;
	}
	AlreadyHit.Add(C);
	AArcCharacterBase* Src = Source.Get();
	const ArcPerks::FScope Scope(&Ability);

	if (Ability.ExplodeRadius > 0.f)
	{
		FArcHit H;
		H.Damage = Ability.Damage * DamageScale;
		H.bProjectile = true;
		H.From = From;
		C->ReceiveHit(H, Src);
		Impact(C->GetActorLocation());
		return;
	}

	FArcHit H;
	H.Damage = Ability.Damage * DamageScale;
	H.Element = bIgnite ? EArcElement::Fire : Ability.Element;
	H.bProjectile = true;
	H.bHeavy = Ability.bHeavy;
	H.Stun = Ability.Stun;
	H.Bleed = Ability.Bleed;
	H.Push = Ability.Push;
	H.Mark = Ability.Mark;
	H.From = From;
	C->ReceiveHit(H, Src);
	if (bIgnite) C->ApplyElement(EArcElement::Oil, Src);

	// s'il s'arrête là, Impact fait déjà son éclat : jamais deux l'un sur l'autre
	const bool bGoesOn = Ability.bPierce || bReturning || bOrbit || BouncesLeft > 0;
	if (AArcGameState* GS = bGoesOn ? ArcRules::GS(this) : nullptr)
	{
		GS->MulticastBurst(GetActorLocation(), 45.f, ShownColor());
	}

	if (Ability.Perk.StrikeDamage > 0.f)
	{
		const FVector Ground = ArcRules::GroundPoint(GetWorld(), C->GetActorLocation());
		if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastBeam(Ground + FVector(0, 0, 650), Ground, Color, true);
		ArcRules::Explode(GetWorld(), Ground, 140.f, Ability.Perk.StrikeDamage * DamageScale, Ability.Element, Src);
	}
	if (bReturning || bOrbit) return;

	if (BouncesLeft > 0)
	{
		// rebondit vers l'ennemi le plus proche pas encore touché
		AArcCharacterBase* Best = nullptr;
		float BestD = 1400.f;
		for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
		{
			AArcCharacterBase* O = *It;
			if (O->IsDead() || AlreadyHit.Contains(O) || O == Src) continue;
			if (SourceTeam != EArcTeam::Neutral && O->GetTeam() == SourceTeam) continue;
			const float D = FVector::Dist(O->GetActorLocation(), C->GetActorLocation());
			if (D < BestD) { BestD = D; Best = O; }
		}
		if (Best)
		{
			--BouncesLeft;
			const FVector Dir = (Best->GetActorLocation() - GetActorLocation()).GetSafeNormal();
			Move->Velocity = Dir * Speed;
			SetActorRotation(Dir.Rotation());
			return;
		}
	}
	if (!Ability.bPierce && !TurnBack())
	{
		Impact(GetActorLocation());
	}
}

void AArcProjectile::Impact(const FVector& Loc)
{
	if (bDone) return;
	bDone = true;
	UWorld* W = GetWorld();
	const ArcPerks::FScope Scope(&Ability);
	AArcCharacterBase* Src = Source.Get();
	const EArcElement El = bIgnite ? EArcElement::Fire : Ability.Element;

	// Avant l'explosion : elle sécherait la flaque censée empêcher le feu de prendre.
	if (Ability.bLeaveZone)
	{
		FArcZoneSpec Z;
		Z.Kind = Ability.LeaveKind;
		Z.Radius = Ability.LeaveRadius;
		Z.Duration = Ability.LeaveDuration;
		Z.Dps = Ability.LeaveDps;
		Z.Element = Ability.LeaveKind == EArcZoneKind::Fire ? EArcElement::Fire : EArcElement::None;
		ArcRules::SpawnZone(W, Loc, Z, Src);
	}
	if (Ability.Perk.bImplode && Src)
	{
		ArcPerks::Implode(Src, Ability, Loc, DamageScale); // il lance aussi les éclats, après l'explosion
	}
	else if (Ability.ExplodeRadius > 0.f)
	{
		ArcRules::Explode(W, Loc, Ability.ExplodeRadius, Ability.ExplodeDamage * DamageScale, El, Src, Ability.Stun);
	}
	else
	{
		ArcRules::ElementAt(W, Loc, 160.f, Ability.Element, Src, Ability.Damage * DamageScale);
		if (AArcGameState* GS = ArcRules::GS(this))
		{
			GS->MulticastBurst(Loc, FMath::Clamp(Size * 2.f, 45.f, 90.f), ShownColor());
		}
	}
	if (bIgnite)
	{
		ArcRules::ElementAt(W, Loc, 200.f, EArcElement::Fire, Src, Ability.Damage);
	}
	if (Ability.Perk.Split > 0 && !Ability.Perk.bImplode) ArcPerks::Split(Src, Ability, Loc, DamageScale, AlreadyHit);
	Destroy();
}

void AArcProjectile::PostNetReceiveVelocity(const FVector& NewVelocity)
{
	// rebond ou retour : chez les invités aussi, il repart dans la bonne direction
	if (!bOrbit) Move->Velocity = NewVelocity;
}

bool AArcProjectile::TurnBack()
{
	const AArcCharacterBase* Src = Source.Get();
	if (!Ability.Perk.bReturn || bReturning || !Src || Src->IsDead()) return false;
	bReturning = true;
	BendTarget.Reset();
	AlreadyHit.Reset();
	Sphere->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore); // il ne se perd pas derrière un mur
	SetLifeSpan(2.5f);
	return true;
}

void AArcProjectile::TickReturn()
{
	AArcCharacterBase* Src = Source.Get();
	if (!Src || Src->IsDead()) { Destroy(); return; }
	if (!Move->UpdatedComponent) Move->SetUpdatedComponent(Sphere); // un mur l'avait arrêté net
	const FVector To = Src->GetActorLocation() - GetActorLocation();
	if (To.Size() < 130.f)
	{
		bDone = true;
		if (AArcHero* H = Cast<AArcHero>(Src)) ArcPerks::Caught(*H, Ability);
		Destroy();
		return;
	}
	Move->Velocity = To.GetSafeNormal() * Speed;
}

void AArcProjectile::TickOrbit(float Dt)
{
	const AArcCharacterBase* Src = Source.Get();
	if (!Src || Src->IsDead()) { Destroy(); return; }
	constexpr float Turn = 230.f, Reach = 330.f; // degrés par seconde, rayon
	OrbitDeg += Turn * Dt;
	OrbitTurn += Turn * Dt;
	if (OrbitTurn >= 360.f) // un même ennemi peut être touché une fois par tour
	{
		OrbitTurn -= 360.f;
		AlreadyHit.Reset();
	}
	const float R = FMath::Min(Reach, 90.f + 700.f * GetGameTimeSinceCreation());
	SetActorLocationAndRotation(Src->GetActorLocation() + FRotator(0, OrbitDeg, 0).Vector() * R, FRotator(0, OrbitDeg + 90.f, 0));
}

void AArcProjectile::TickPulse(float Dt)
{
	PulseLeft -= Dt;
	if (PulseLeft > 0.f) return;
	PulseLeft = 0.4f;
	// sans effet ni son à chaque battement : la boule et les ennemis en feu suffisent
	const ArcPerks::FScope Scope(&Ability);
	AArcCharacterBase* Src = Source.Get();
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), GetActorLocation(), Ability.Perk.PulseRadius))
	{
		if (!ArcRules::IsHostile(Src, C)) continue;
		FArcHit H;
		H.Damage = Ability.Perk.PulseDamage * DamageScale;
		H.Element = Ability.Element;
		H.bProjectile = true;
		C->ReceiveHit(H, Src);
	}
}
