#include "ArcLave.h"
#include "ArcArena.h"
#include "ArcCharacterBase.h"
#include "ArcClay.h"
#include "ArcDeck.h"
#include "ArcElements.h"
#include "ArcFx.h"
#include "ArcGameState.h"
#include "ArcLisible.h"
#include "ArcModel.h"
#include "ArcRules.h"
#include "ArcStatusComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

/** Nommé : les fichiers sont compilés ensemble. */
namespace Lave
{
	const FLinearColor Ember(1.f, 0.42f, 0.06f);

	// ----- Réglages -----
	constexpr float BurnEvery = 0.5f;
	constexpr float BurnDamage = 9.f;     // à chaque demi-seconde les pieds dedans
	constexpr float WindDamage = 8.f, WindPush = 900.f;
	constexpr float FireDamage = 20.f, FirePush = 350.f;
	constexpr float JumpOver = 90.f;      // au-dessus de l'onde, elle passe dessous

	enum EPiece { Flaque, Croute, Goutte, Bassin, Jet, Flamme, Vent, Nombre };
}

AArcLave::AArcLave()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(15.f);
	SetCanBeDamaged(false);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AArcLave::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcLave, Pools);
	DOREPLIFETIME(AArcLave, Ring);
	DOREPLIFETIME(AArcLave, PourAt);
	DOREPLIFETIME(AArcLave, EruptAt);
	DOREPLIFETIME(AArcLave, CoolAt);
	DOREPLIFETIME(AArcLave, RainUntil);
	DOREPLIFETIME(AArcLave, RainAt);
}

AArcLave* AArcLave::Open(AArcCharacterBase* InBoss)
{
	UWorld* W = InBoss ? InBoss->GetWorld() : nullptr;
	if (!W) return nullptr;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArcLave* L = W->SpawnActor<AArcLave>(AArcLave::StaticClass(), FTransform::Identity, P);
	if (L) L->Boss = InBoss;
	return L;
}

UInstancedStaticMeshComponent* AArcLave::Series(UStaticMesh* Mesh, const FLinearColor& Color, float Glow)
{
	UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(this);
	I->SetStaticMesh(Mesh);
	I->SetMobility(EComponentMobility::Movable);
	I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	I->SetGenerateOverlapEvents(false);
	I->SetCanEverAffectNavigation(false);
	I->SetCastShadow(false);
	I->SetReceivesDecals(false);
	UArcDeck::Simplify(I);
	I->SetupAttachment(RootComponent);
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(ArcClay::Material(), I);
	Arc::SetColor(M, Color, Glow);
	I->SetMaterial(0, M);
	I->RegisterComponent();
	return I;
}

UPointLightComponent* AArcLave::Lamp(const FVector& At, float Reach)
{
	UPointLightComponent* L = NewObject<UPointLightComponent>(this);
	L->SetupAttachment(RootComponent);
	L->SetIntensityUnits(ELightUnits::Candelas);
	L->SetAttenuationRadius(Reach);
	L->SetLightColor(Lave::Ember);
	L->SetCastShadows(false);
	Arc::SoftLight(L);
	L->SetIntensity(0.f);
	L->RegisterComponent();
	L->SetWorldLocation(At);
	return L;
}

void AArcLave::BeginPlay()
{
	Super::BeginPlay();
	Drawn = Arc::Now(this);
	if (GetNetMode() == NM_DedicatedServer) return;

	// même ordre que Lave::EPiece. Modèle pas encore importé : la flaque ou la boule des sorts, teintée, pour que la lave se voie quand même.
	struct FLook { const TCHAR* Model; const TCHAR* Spell; FLinearColor Color; float Glow; };
	const FLook Looks[] =
	{
		{ TEXT("flaque_lave"), TEXT("flaque"), Lave::Ember, 1.2f },
		{ TEXT("flaque_froide"), TEXT("flaque"), FLinearColor(0.05f, 0.03f, 0.035f), 0.f },
		{ TEXT("goutte_lave"), TEXT("boule_feu"), FLinearColor::White, 1.f },
		{ TEXT("lave_bassin"), TEXT("flaque"), Lave::Ember, 1.2f },
		{ TEXT("jet_lave"), TEXT("langue_1"), FLinearColor::White, 1.f },
		{ nullptr, TEXT("flamme_sol"), FLinearColor::White, 1.f },
		{ nullptr, TEXT("volute"), FLinearColor(1.1f, 1.05f, 1.f), 0.25f },
	};
	static_assert(UE_ARRAY_COUNT(Looks) == Lave::Nombre, "une série par sorte de pièce");
	for (const FLook& L : Looks)
	{
		UStaticMesh* Own = L.Model ? UArcModel::Mesh(L.Model, TEXT("corps")) : nullptr;
		// les modèles portent déjà leur couleur et leur lueur
		Pieces.Add(Own ? Series(Own, FLinearColor::White, 0.f) : Series(ArcClay::Mesh(L.Spell), L.Color, L.Glow));
	}
	if (UArcDeck::IsFast()) return; // la lave luit déjà d'elle-même
	const ArcMap::FMap& M = AArcArena::Plan();
	const float Floor = ArcMap::FMap::RoomZ(ArcMap::BossRoom);
	for (const ArcMap::FPt& V : M.Vats) Lamps.Add(Lamp(FVector(V.X, V.Y, Floor + 150.f), 900.f));
}

// ------------------------------------------------------------------------------------------------
// Serveur
// ------------------------------------------------------------------------------------------------

void AArcLave::Pour()
{
	if (PourAt > 0.0) return;
	PourAt = Arc::Now(this);
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		for (const ArcMap::FPt& V : AArcArena::Plan().Vats) GS->MulticastCue(TEXT("forge_lave_tombe"), FVector(V.X, V.Y, ArcMap::FMap::RoomZ(ArcMap::BossRoom) + ArcForge::VatZ), 0.8f);
	}
}

void AArcLave::Erupt()
{
	if (CoolAt > 0.0) return;
	Pour();
	EruptAt = Arc::Now(this);
	std::vector<ArcMap::FPt> Heroes;
	for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && It->GetTeam() == EArcTeam::Heroes && !It->IsServant()) Heroes.push_back({ float(It->GetActorLocation().X), float(It->GetActorLocation().Y) });
	}
	AddPools(ArcForge::Spray(AArcArena::Plan(), Heroes, [] { return FMath::FRand() * 0.9999f; }), ArcForge::LavaLife);
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		for (const ArcMap::FPt& V : AArcArena::Plan().Vats) GS->MulticastCue(TEXT("forge_lave_jet"), FVector(V.X, V.Y, ArcMap::FMap::RoomZ(ArcMap::BossRoom) + ArcForge::VatZ), 0.8f);
	}
}

void AArcLave::Put(const std::vector<ArcForge::FDrop>& Drops) { AddPools(Drops, ArcForge::TrailLife); }

void AArcLave::MakeRoom(double Now)
{
	int32 Hot = 0;
	FArcLavePool* Oldest = nullptr;
	for (FArcLavePool& P : Pools)
	{
		const float Age = float(Now - P.Land);
		if (Age >= P.Life) continue; // déjà figée
		++Hot;
		if (Age >= 0.f && (!Oldest || P.Land < Oldest->Land)) Oldest = &P;
	}
	if (Hot >= ArcForge::MaxPools && Oldest) Oldest->Life = float(Now - Oldest->Land);
}

void AArcLave::AddPools(const std::vector<ArcForge::FDrop>& Drops, float Life)
{
	const double Now = Arc::Now(this);
	const float Floor = ArcMap::FMap::RoomZ(ArcMap::BossRoom);
	for (const ArcForge::FDrop& D : Drops)
	{
		MakeRoom(Now);
		FArcLavePool P;
		P.Id = NextId++;
		P.From = FVector(D.From.X, D.From.Y, Floor + ArcForge::VatZ);
		P.At = FVector(D.To.X, D.To.Y, AArcArena::FloorHeight(FVector(D.To.X, D.To.Y, Floor)));
		P.Radius = D.R;
		P.Flight = D.Flight;
		P.Life = Life;
		P.Land = Now + D.Flight;
		Pools.Add(P);
	}
}

void AArcLave::Wave(const FVector& At, bool bFire)
{
	Ring.At = At;
	Ring.Start = Arc::Now(this);
	Ring.bFire = bFire;
	Pushed.Reset();
}

void AArcLave::Rain(const FVector& At, float Seconds)
{
	RainAt = At;
	RainUntil = Arc::Now(this) + Seconds;
}

void AArcLave::Cool()
{
	if (CoolAt > 0.0) return;
	CoolAt = Arc::Now(this);
	RainUntil = 0.0;
	Pools.RemoveAll([this](const FArcLavePool& P) { return P.Land > CoolAt; });
	for (FArcLavePool& P : Pools) P.Life = FMath::Min(P.Life, float(CoolAt - P.Land));
	SetLifeSpan(5.f);
}

void AArcLave::Burn(double Now)
{
	const AArcElements* El = AArcElements::Get(GetWorld());
	TArray<AArcCharacterBase*> Burnt;
	for (FArcLavePool& P : Pools)
	{
		const float Age = float(Now - P.Land), R = P.Radius * ArcForge::PoolSize(Age, P.Life);
		if (R <= 0.f) continue;
		// de l'eau versée dessus : elle fige aussitôt
		if (El && El->IsWet(P.At)) { P.Life = Age; continue; }
		for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), P.At, R))
		{
			if (C->IsDead() || C->GetTeam() != EArcTeam::Heroes || C->GetFeetZ() > P.At.Z + 45.f) continue;
			// mouillé, on traverse la lave sans mal : la parade voulue par Benjamin
			if (C->HasStatus(EArcStatus::Wet) || C->IsInWater()) continue;
			Burnt.AddUnique(C);
		}
	}
	for (AArcCharacterBase* C : Burnt)
	{
		FArcHit H;
		H.Damage = Lave::BurnDamage;
		H.Element = EArcElement::Fire;
		C->ReceiveHit(H, Boss.Get());
	}
}

void AArcLave::PushWave(double Now, float Dt)
{
	const float B = float(Now - Ring.Start), A = B - Dt;
	if (A > ArcForge::WaveTime() || B < 0.f) return;
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), Ring.At, ArcForge::WaveReach))
	{
		if (C->IsDead() || C->GetTeam() != EArcTeam::Heroes || C->GetFeetZ() > Ring.At.Z + Lave::JumpOver || Pushed.Contains(C)) continue;
		const FVector P = C->GetActorLocation();
		if (!ArcForge::WaveTouches({ float(Ring.At.X), float(Ring.At.Y) }, A, B, { float(P.X), float(P.Y) }, C->GetSimpleCollisionRadius())) continue;
		Pushed.Add(C);
		FArcHit H;
		H.Damage = Ring.bFire ? Lave::FireDamage : Lave::WindDamage;
		H.Push = Ring.bFire ? Lave::FirePush : Lave::WindPush;
		if (Ring.bFire) H.Element = EArcElement::Fire;
		H.From = Ring.At;
		C->ReceiveHit(H, Boss.Get());
	}
}

void AArcLave::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = Arc::Now(this);
	if (HasAuthority() && CoolAt <= 0.0)
	{
		PushWave(Now, DeltaSeconds);
		if ((BurnIn -= DeltaSeconds) <= 0.f)
		{
			BurnIn = Lave::BurnEvery;
			Burn(Now);
			Pools.RemoveAll([Now](const FArcLavePool& P) { return Now - P.Land > P.Life + ArcForge::CoolTime; });
		}
	}
	if (Pieces.Num() == Lave::Nombre) Draw(Now, DeltaSeconds);
}

// ------------------------------------------------------------------------------------------------
// À l'écran
// ------------------------------------------------------------------------------------------------

void AArcLave::Draw(double Now, float Dt)
{
	UWorld* W = GetWorld();
	TArray<FTransform> Batch[Lave::Nombre];
	auto Turned = [](float Yaw) { return FRotator(0.f, Yaw, 0.f); };
	const float Floor = ArcMap::FMap::RoomZ(ArcMap::BossRoom);

	int32 Newest = Announced;
	for (const FArcLavePool& P : Pools)
	{
		const float Age = float(Now - P.Land), Spin = float(P.Id % 97) * 37.f;
		if (P.Id > Announced)
		{
			Newest = FMath::Max(Newest, P.Id);
			if (Age < -0.2f) AArcFx::Telegraph(W, P.At, P.Radius, -Age, ArcLisible::Danger);
		}
		if (Age < 0.f)
		{
			const float K = 1.f + Age / FMath::Max(0.1f, P.Flight);
			if (K < 0.f) continue;
			FVector At = FMath::Lerp(FVector(P.From), FVector(P.At), K);
			At.Z = ArcForge::DropZ(K, P.From.Z, P.At.Z);
			Batch[Lave::Goutte].Add(FTransform(FRotator(420.f * K, Spin, 0.f), At, FVector(1.25f)));
			continue;
		}
		if (P.Land > Drawn && P.Flight > 0.f && (!UArcDeck::IsFast() || P.Id % 2 == 0)) AArcFx::Burst(W, P.At + FVector(0, 0, 25), P.Radius * 0.7f, Arc::ElementColor(EArcElement::Fire), 0.35f);
		if (Age <= P.Life)
		{
			const float S = P.Radius / 100.f * ArcForge::PoolSize(Age, P.Life);
			Batch[Lave::Flaque].Add(FTransform(Turned(Spin + float(Now - PourAt) * 7.f), P.At + FVector(0, 0, 2), FVector(S, S, 1.f)));
		}
		else if (Age < P.Life + ArcForge::CoolTime)
		{
			const float S = P.Radius / 100.f * 0.9f * (1.f - (Age - P.Life) / ArcForge::CoolTime);
			Batch[Lave::Croute].Add(FTransform(Turned(Spin), P.At + FVector(0, 0, 2), FVector(S, S, 1.f)));
		}
	}
	Announced = Newest;

	float Level = 0.f;
	if (PourAt > 0.0)
	{
		const float Age = float(Now - PourAt), Since = EruptAt > 0.0 ? float(Now - EruptAt) : -1.f, Left = CoolAt > 0.0 ? FMath::Clamp(1.f - float(Now - CoolAt) / 3.f, 0.f, 1.f) : 1.f;
		Level = ArcForge::VatLevel(Age, Since) * Left;
		const float Width = ArcForge::StreamWidth(Age, Since) * Left, Wide = 0.7f + 0.3f * FMath::Min(1.f, Level);
		const ArcMap::FMap& M = AArcArena::Plan();
		for (int32 k = 0; k < 4; ++k)
		{
			const FVector V(M.Vats[k].X, M.Vats[k].Y, Floor);
			if (Level > 0.02f) Batch[Lave::Bassin].Add(FTransform(Turned(Age * 14.f + k * 57.f), V + FVector(0, 0, 6.f + 30.f * Level), FVector(Wide, Wide, 1.f)));
			// la gueule sort un peu du mur : la coulée tombe juste sous elle
			if (Width > 0.02f) Batch[Lave::Jet].Add(FTransform(Turned(Age * 170.f + k * 57.f), V + FVector(0, k % 2 ? -12.f : 12.f, 8.f + 28.f * Level), FVector(Width, Width, (230.f - 28.f * Level) / 100.f)));
		}
	}
	if (Now < RainUntil)
	{
		const float S = 2.2f * FMath::Min(1.f, float(RainUntil - Now) / 0.3f);
		Batch[Lave::Jet].Add(FTransform(Turned(float(RainUntil - Now) * 230.f), FVector(RainAt) + FVector(0, 0, 250), FVector(S, S, 6.5f)));
	}

	const float Out = float(Now - Ring.Start);
	if (Out >= 0.f && Out < ArcForge::WaveTime())
	{
		const float R = ArcForge::WaveRadius(Out), Q = R / ArcForge::WaveReach;
		const int32 N = UArcDeck::IsFast() ? 18 : 26;
		const float S = (Ring.bFire ? 1.5f - 0.5f * Q : 1.25f * (1.f - 0.55f * Q)) * 26.f / N;
		for (int32 n = 0; n < N; ++n)
		{
			const float Deg = 360.f * n / N + Out * 52.f;
			const FVector At = FVector(Ring.At) + FRotator(0, Deg, 0).Vector() * R + FVector(0, 0, Ring.bFire ? 2.f : 26.f);
			if (AArcArena::RoomAt(At) != ArcMap::BossRoom || !AArcArena::IsInside(At)) continue; // elle s'arrête aux murs
			Batch[Ring.bFire ? Lave::Flamme : Lave::Vent].Add(FTransform(Turned(Deg + 90.f + n * 57.f), At, FVector(S, S, Ring.bFire ? S * 1.5f : S * 0.8f)));
		}
	}

	for (int32 k = 0; k < Lave::Nombre; ++k)
	{
		UInstancedStaticMeshComponent* I = Pieces[k];
		const TArray<FTransform>& B = Batch[k];
		if (B.Num() == 0 && I->GetInstanceCount() == 0) continue;
		for (int32 n = I->GetInstanceCount() - 1; n >= B.Num(); --n) I->RemoveInstance(n);
		const int32 Kept = I->GetInstanceCount();
		for (int32 n = 0; n < B.Num(); ++n)
		{
			if (n < Kept) I->UpdateInstanceTransform(n, B[n], true, false, true);
			else I->AddInstance(B[n], true);
		}
		I->MarkRenderStateDirty();
	}
	for (int32 k = 0; k < Lamps.Num(); ++k) Lamps[k]->SetIntensity(45.f * Level * (0.92f + 0.08f * FMath::Sin(float(Now - PourAt) * 5.f + k * 2.f)));
	Drawn = Now;
}
