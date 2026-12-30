#include "ArcDynamite.h"
#include "ArcArena.h"
#include "ArcClay.h"
#include "ArcCoffreFort.h"
#include "ArcDynamiteCore.h"
#include "ArcFx.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcHeroAnim.h"
#include "ArcLisible.h"
#include "ArcModel.h"
#include "ArcRules.h"
#include "ArcSound.h"
#include "ArcTypes.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

namespace
{
	ArcDyna::FPt DynaFlat(const FVector& V) { return { float(V.X), float(V.Y) }; }
	constexpr float DynaThick = 14.f; // posée sur le sol, pas enfoncée dedans
}

AArcDynamite::AArcDynamite()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	Turn = CreateDefaultSubobject<USceneComponent>(TEXT("Tourne"));
	Turn->SetupAttachment(RootComponent);
}

void AArcDynamite::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcDynamite, Vol);
}

AArcDynamite* AArcDynamite::Throw(UWorld* W, const FVector& From, const FVector& To, AArcCharacterBase* InThrower, float InDamage)
{
	if (!W) return nullptr;
	const FTransform T(From);
	AArcDynamite* D = W->SpawnActorDeferred<AArcDynamite>(StaticClass(), T, InThrower, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!D) return nullptr;
	D->Thrower = InThrower;
	D->Damage = InDamage;
	D->Vol.From = From;
	D->Vol.To = ArcRules::GroundPoint(W, To) + FVector(0, 0, DynaThick);
	D->Vol.Start = Arc::Now(W);
	D->Vol.Time = ArcDyna::FlightTime(FVector::Dist2D(From, To)) + 0.25f; // un peu plus lente qu'un renvoi : on la voit venir
	D->FinishSpawning(T);
	return D;
}

int32 AArcDynamite::NumLive(const UWorld* W)
{
	int32 Num = 0;
	for (TActorIterator<AArcDynamite> It(W); It; ++It) if (!It->IsActorBeingDestroyed()) ++Num;
	return Num;
}

bool AArcDynamite::IsFlying() const { return Arc::Now(this) < Vol.Start + Vol.Time; }
float AArcDynamite::SecondsLeft() const { return Vol.Boom > 0.0 ? float(Vol.Boom - Arc::Now(this)) : ArcDyna::Fuse; }

FVector AArcDynamite::Where() const
{
	const float K = FMath::Clamp(float(Arc::Now(this) - Vol.Start) / FMath::Max(0.05f, Vol.Time), 0.f, 1.f);
	return FMath::Lerp(Vol.From, Vol.To, K) + FVector(0, 0, ArcDyna::Lob(K, ArcDyna::FlightTop(FVector::Dist2D(Vol.From, Vol.To))));
}

FVector AArcDynamite::PathTo(const FVector& Goal, float K) const
{
	const FVector Here = Where();
	return FMath::Lerp(Here, Goal, K) + FVector(0, 0, ArcDyna::Lob(K, ArcDyna::FlightTop(FVector::Dist2D(Here, Goal))));
}

AArcDynamite* AArcDynamite::Near(const AArcHero& H)
{
	AArcDynamite* Best = nullptr;
	float Far = ArcDyna::Reach;
	for (TActorIterator<AArcDynamite> It(H.GetWorld()); It; ++It)
	{
		if (It->IsActorBeingDestroyed()) continue;
		const double Left = It->Vol.Start + It->Vol.Time - Arc::Now(&H);
		if (Left > (It->Vol.By ? 0.f : ArcDyna::Early)) continue; // renvoyée : elle doit d'abord retomber
		const float D = FVector::Dist2D(H.GetActorLocation(), It->Vol.To);
		if (D < Far && FMath::Abs(H.GetFeetZ() - It->Vol.To.Z) < 150.f) { Far = D; Best = *It; }
	}
	return Best;
}

FVector AArcDynamite::GoalFor(const AArcHero& H, const FVector& Aim, bool bPad, bool bSteering, const AArcCharacterBase* Prey)
{
	const FVector Me = H.GetActorLocation();
	if (const AArcCoffreFort* Safe = AArcCoffreFort::Nearest(H.GetWorld(), Me, ArcDyna::SafeRange))
	{
		if (ArcDyna::WantsSafe(DynaFlat(Me), DynaFlat(Aim), DynaFlat(Safe->GetActorLocation()), bPad, bSteering)) return Safe->Front();
	}
	// l'ennemi visé, ou celui que la manette a choisi s'il est du côté où pousse le stick
	const AArcCharacterBase* Foe = nullptr;
	if (bPad)
	{
		const ArcDyna::FPt Push = { float(Aim.X - Me.X), float(Aim.Y - Me.Y) };
		if (Prey && !Prey->IsDead() && (!bSteering || ArcDyna::Between(Push, { float(Prey->GetActorLocation().X - Me.X), float(Prey->GetActorLocation().Y - Me.Y) }) < 60.f)) Foe = Prey;
	}
	else
	{
		float Close = 200.f;
		for (AArcCharacterBase* C : ArcRules::CharactersIn(H.GetWorld(), Aim, 260.f, 400.f))
		{
			const float D = FVector::Dist2D(C->GetActorLocation(), Aim);
			if (H.IsEnemyOf(C) && !C->IsDead() && D < Close) { Close = D; Foe = C; }
		}
	}
	const float Far = Foe ? FVector::Dist2D(Me, Foe->GetActorLocation()) : 0.f;
	if (Foe && Far < ArcDyna::Range)
	{
		const FVector At = Foe->GetActorLocation() + Foe->GetVelocity() * ArcDyna::FlightTime(Far) * 0.8f;
		return FVector(At.X, At.Y, Foe->GetFeetZ() + DynaThick);
	}
	const ArcDyna::FPt P = ArcDyna::Clip(DynaFlat(Me), DynaFlat(Aim));
	const FVector On = AArcArena::Safe(FVector(P.X, P.Y, Me.Z), 40.f); // elle ne tombe pas dans le vide
	return ArcRules::GroundPoint(H.GetWorld(), On) + FVector(0, 0, DynaThick);
}

void AArcDynamite::Kick(AArcHero& H, const FVector& Goal)
{
	const double T = Arc::Now(this);
	if (!HasAuthority() || IsActorBeingDestroyed() || H.IsDead() || !H.CanAct()) return;
	if (Vol.Boom > 0.0 && T >= Vol.Boom) return;
	const float Slack = Vol.By ? 0.f : ArcDyna::Early + 0.15f; // le réseau a pris un peu de temps
	if (T < Vol.Start + Vol.Time - Slack || FVector::Dist2D(H.GetActorLocation(), Vol.To) > ArcDyna::Reach + 130.f) return;
	if (bLanded && !Vol.By) if (AArcGameState* G = ArcRules::GS(this)) G->MulticastEraseTelegraph(Vol.To);
	const FVector Here = Where();
	FVector To = Goal;
	const float Far = FVector::Dist2D(Here, To);
	if (Far > ArcDyna::SafeRange + 200.f) To = Here + (To - Here) * ((ArcDyna::SafeRange + 200.f) / Far);
	const float Left = Vol.Boom > 0.0 ? float(Vol.Boom - T) : ArcDyna::Fuse;
	Vol.From = Here;
	Vol.To = To;
	Vol.Start = T;
	Vol.Time = ArcDyna::FlightTime(FVector::Dist2D(Here, To));
	Vol.Boom = T + Vol.Time + FMath::Max(Left, ArcDyna::KickFuse); // jamais en plein vol
	Vol.By = &H;
	++Vol.Serial;
	bLanded = false;
	ForceNetUpdate();
	OnRep_Vol();
}

void AArcDynamite::OnRep_Vol()
{
	if (Vol.Serial == SeenSerial) return;
	SeenSerial = Vol.Serial;
	if (GetNetMode() == NM_DedicatedServer) return;
	if (Vol.By) if (UArcHeroAnim* A = Vol.By->FindComponentByClass<UArcHeroAnim>()) A->Play(TEXT("renvoi"));
	if (!ArcSound::Cue(this, TEXT("renvoi"), Vol.From)) ArcSound::Play(this, EArcSfx::HitHeavy, Vol.From, 0.8f);
}

void AArcDynamite::BeginPlay()
{
	Super::BeginPlay();
	SeenSerial = Vol.Serial; // un joueur qui arrive en cours de route n'entend pas les anciens renvois
	if (GetNetMode() == NM_DedicatedServer) return;
	SetActorLocation(Where());
	UStaticMesh* Mesh = UArcModel::Mesh(TEXT("bandit_dynamite"), TEXT("arme"));
	UMaterialInterface* Clay = UArcModel::Clay();
	if (Mesh && Clay)
	{
		Stick = NewObject<UStaticMeshComponent>(this);
		Stick->SetStaticMesh(Mesh);
		Stick->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Stick->SetupAttachment(Turn);
		Stick->SetRelativeScale3D(FVector(1.7f)); // plus grosse que dans la main : on doit la voir au milieu d'un combat
		// elle tourne autour de son milieu
		Stick->SetRelativeLocation(-Mesh->GetBoundingBox().GetCenter() * 1.7f);
		Paint = UMaterialInstanceDynamic::Create(Clay, this);
		Stick->SetMaterial(0, Paint);
		Stick->RegisterComponent();
	}
	else
	{
		for (int32 i = -1; i <= 1; ++i) Arc::AddPart(this, Turn, TEXT("Cylinder"), FVector(i * 13.f, 0, 0), FVector(0.13f, 0.13f, 0.5f), FRotator::ZeroRotator, ArcLisible::Danger, 1.f);
	}
	const float Tip = Mesh ? float(Mesh->GetBoundingBox().GetExtent().GetMax()) * 1.7f : 34.f;
	Spark = ArcClay::Add(this, Turn, TEXT("etoile"), FVector(0, 0, Tip), FRotator::ZeroRotator, FVector(0.3f), FLinearColor(1.f, 0.75f, 0.2f), 4.f);
	ArcSound::Cue(this, TEXT("meche"), GetActorLocation());
}

void AArcDynamite::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const bool bFly = IsFlying();
	const FVector Here = Where();
	SetActorLocation(Here);

	if (GetNetMode() != NM_DedicatedServer)
	{
		// en l'air elle culbute ; au sol elle tremble et gonfle de plus en plus vite
		const float Left = SecondsLeft();
		const float B = bFly ? 0.f : ArcDyna::Blink(Left);
		const float Hurry = bFly ? 0.f : 1.f - FMath::Clamp(Left / FMath::Max(0.1f, ArcDyna::Fuse), 0.f, 1.f);
		Turn->SetRelativeRotation(bFly ? FRotator(Age * 760.f, Age * 210.f, 0.f) : FRotator(0.f, Age * 25.f, 62.f + 5.f * Hurry * FMath::Sin(Age * 60.f)));
		Turn->SetRelativeScale3D(FVector(1.f + (0.08f + 0.22f * Hurry) * B));
		// une fois renvoyée, elle n'est plus un danger pour nous : elle perd la couleur des ennemis
		const FLinearColor Glow = Vol.By ? FLinearColor(1.f, 0.75f, 0.25f) : ArcLisible::Danger;
		if (Paint) Arc::SetColor(Paint, FMath::Lerp(FLinearColor::White, Glow, 0.25f + 0.75f * B), 0.15f + 1.6f * B);
		if (Spark)
		{
			Spark->SetRelativeRotation(FRotator(Age * 500.f, Age * 330.f, 0.f));
			Spark->SetRelativeScale3D(FVector(0.24f + 0.1f * FMath::Sin(Age * 47.f) + 0.06f * FMath::Sin(Age * 83.f)));
		}
	}

	if (!HasAuthority()) return;
	if (bFly)
	{
		// renvoyée, elle éclate sur le premier bandit qu'elle touche
		if (Vol.By && Arc::Now(this) > Vol.Start + 0.1)
		{
			for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), Here, 95.f, 130.f))
			{
				if (Vol.By->IsEnemyOf(C) && !C->IsDead()) { Explode(); return; }
			}
		}
		return;
	}
	if (!bLanded) Land();
	else if (Arc::Now(this) >= Vol.Boom) Explode();
}

void AArcDynamite::Land()
{
	bLanded = true;
	AArcGameState* G = ArcRules::GS(this);
	if (Vol.By)
	{
		if (AArcCoffreFort::Nearest(GetWorld(), Vol.To, 260.f)) { Explode(); return; }
		for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), Vol.To, 140.f, 200.f))
		{
			if (Vol.By->IsEnemyOf(C) && !C->IsDead()) { Explode(); return; }
		}
		// lancée sur un bandit en plein saut, qui n'est plus là : elle retombe au sol au lieu de rester en l'air
		const float Low = ArcRules::FloorZ(GetWorld(), Vol.To, 60.f) + DynaThick, Drop = float(Vol.To.Z) - Low;
		if (Drop > 20.f && Drop < 900.f)
		{
			Vol.From = Vol.To;
			Vol.To.Z = Low;
			Vol.Start = Arc::Now(this);
			Vol.Time = 0.2f + FMath::Sqrt(Drop / 490.f);
			Vol.Boom = FMath::Max(Vol.Boom, Vol.Start + Vol.Time + 0.3);
			bLanded = false;
			ForceNetUpdate();
		}
		return; // rien touché : la mèche continue, et on peut la renvoyer encore
	}
	Vol.Boom = Arc::Now(this) + ArcDyna::Fuse;
	ForceNetUpdate();
	if (G) G->MulticastTelegraph(Vol.To, ArcDyna::Radius, ArcDyna::Fuse);
}

void AArcDynamite::Explode()
{
	if (IsActorBeingDestroyed()) return;
	UWorld* W = GetWorld();
	const FVector At = Where();
	AArcHero* By = Vol.By;
	AArcCharacterBase* Src = By ? static_cast<AArcCharacterBase*>(By) : Thrower.Get();
	ArcRules::Explode(W, At, ArcDyna::Radius, By ? ArcDyna::KickPower * By->GetDamageScale() : Damage, EArcElement::None, Src);
	if (AArcGameState* G = ArcRules::GS(this))
	{
		G->MulticastBurst(At + FVector(0, 0, 40), 210.f, Arc::ElementColor(EArcElement::Fire));
	}
	// celle d'un bandit maladroit compte aussi : l'attirer près du coffre est une bonne idée
	for (TActorIterator<AArcCoffreFort> It(W); It; ++It)
	{
		if (!It->IsOpen() && FVector::Dist2D(At, It->GetActorLocation()) < ArcDyna::Radius + ArcDyna::SafeGrip && FMath::Abs(At.Z - It->GetActorLocation().Z) < 260.f) It->Blast();
	}
	Destroy();
}
