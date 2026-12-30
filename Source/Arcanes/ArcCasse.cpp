#include "ArcCasse.h"
#include "ArcArena.h"
#include "ArcCasseCore.h"
#include "ArcClay.h"
#include "ArcElements.h"
#include "ArcForge.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcModel.h"
#include "ArcMonster.h"
#include "ArcPassants.h"
#include "ArcPate.h"
#include "ArcRelics.h"
#include "ArcSound.h"
#include "ArcTypes.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

namespace
{
	const ArcCasse::FModel& ModelOf(EArcCasse K) { return ArcCasse::Of(int32(K)); }
	constexpr float BlockTall = 320.f; // plus haut que lui : personne ne monte dessus
}

AArcCasse::AArcCasse()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(2.f); // il ne change qu'une fois, et ForceNetUpdate l'annonce tout de suite
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	Block = CreateDefaultSubobject<UBoxComponent>(TEXT("Bloc"));
	Block->SetupAttachment(RootComponent);
	// n'arrête que les personnages : ni les tirs, ni la souris, ni la caméra
	Block->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Block->SetCollisionObjectType(ECC_WorldDynamic);
	Block->SetCollisionResponseToAllChannels(ECR_Ignore);
	Block->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Block->SetGenerateOverlapEvents(false);
	Block->SetCanEverAffectNavigation(false);
	Block->CanCharacterStepUpOn = ECB_No;
	Shake = CreateDefaultSubobject<USceneComponent>(TEXT("Secousse"));
	Shake->SetupAttachment(RootComponent);
}

void AArcCasse::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcCasse, Kind);
	DOREPLIFETIME(AArcCasse, Coins);
	DOREPLIFETIME(AArcCasse, Push);
	DOREPLIFETIME(AArcCasse, bBroken);
}

AArcCasse* AArcCasse::Spawn(UWorld* W, const FVector& Ground, float Yaw, EArcCasse InKind, int32 InCoins)
{
	if (!W || W->GetNetMode() == NM_Client) return nullptr;
	const FTransform T(FRotator(0, Yaw, 0), Ground);
	AArcCasse* C = W->SpawnActorDeferred<AArcCasse>(StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!C) return nullptr;
	C->Kind = InKind;
	C->Coins = FMath::Max(0, InCoins);
	C->FinishSpawning(T);
	return C;
}

AArcCasse* AArcCasse::SpawnClay(UWorld* W, const FVector& Ground, const TArray<int32>& Balls, bool bBig)
{
	if (!W || W->GetNetMode() != NM_Standalone || Balls.Num() == 0) return nullptr;
	const FTransform T(Ground);
	AArcCasse* C = W->SpawnActorDeferred<AArcCasse>(StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!C) return nullptr;
	C->Kind = bBig ? EArcCasse::Gros : EArcCasse::Reste;
	C->Coins = 0;
	for (int32 B : Balls) C->Clay.Add(FMath::Clamp(B, 0, int32(ArcPate::Colors) - 1));
	C->FinishSpawning(T);
	return C;
}

void AArcCasse::Mould()
{
	const bool bBig = Kind == EArcCasse::Gros;
	const FVector At = GetActorLocation();
	const int32 Seed = FMath::Abs(FMath::RoundToInt32(At.X * 0.37f + At.Y * 0.73f)) % 997; // le même à chaque visite
	TArray<FTransform> Lumps[ArcPate::Colors];
	for (int32 i = 0; i < ArcPate::LumpsOf(bBig); ++i)
	{
		const ArcPate::FLump L = ArcPate::Reste(i, Seed, bBig, Clay.GetData(), Clay.Num());
		Lumps[L.Color].Add(ArcPate::Place(L));
	}
	for (int32 c = 0; c < ArcPate::Colors; ++c) if (Lumps[c].Num() > 0) ArcPate::Show(ArcPate::Group(this, Shake, c, true), Lumps[c]);
}

void AArcCasse::BeginPlay()
{
	Super::BeginPlay();
	const ArcCasse::FModel& M = ModelOf(Kind);
	const bool bDoor = IsDoor();
	Block->SetBoxExtent(FVector(Kind == EArcCasse::Eboulis ? 50.f : bDoor ? 24.f : M.R * 0.92f, M.R * (bDoor ? 1.4f : 0.92f), BlockTall * 0.5f));
	Block->SetRelativeLocation(FVector(0, 0, BlockTall * 0.5f));
	Check = FMath::FRand() * 0.1f; // pas tous à la même image
	if (bBroken && !HasAuthority() && Since <= 0.f)
	{
		// un joueur qui arrive juste après : plus rien à voir
		Since = ArcCasse::Life;
		Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return;
	}
	if (GetNetMode() == NM_DedicatedServer) return;
	if (IsClay()) { Mould(); return; }
	Body = UArcModel::Build(this, Shake, ANSI_TO_TCHAR(M.Name), M.Size);
	if (!Body)
	{
		// modèles pas encore importés
		const FLinearColor Plain = M.bWood ? FLinearColor(0.35f, 0.2f, 0.1f) : FLinearColor(0.45f, 0.24f, 0.14f);
		Arc::AddPart(this, Shake, M.bWood ? TEXT("Cube") : TEXT("Cylinder"), FVector(0, 0, M.H * 0.48f), FVector(M.R / 52.f, M.R / 52.f, M.H / 105.f), FRotator::ZeroRotator, Plain);
		Arc::AddPart(this, Shake, TEXT("Cylinder"), FVector(0, 0, M.H), FVector(0.5f, 0.5f, 0.08f), FRotator::ZeroRotator, FLinearColor(1.f, 0.62f, 0.1f), 0.5f);
	}
}

void AArcCasse::EndPlay(const EEndPlayReason::Type Reason)
{
	// l'étage change pendant que les pièces volent encore : elles ne sont pas perdues
	if (Reason == EEndPlayReason::Destroyed && HasAuthority() && bBroken) Pay();
	Super::EndPlay(Reason);
}

int32 AArcCasse::Smash(const UWorld* W, const FVector& At, float Radius, const FVector& Dir, float CosHalf)
{
	if (!W || W->GetNetMode() == NM_Client) return 0;
	UArcPassants::Strike(W, At, Radius, Dir, CosHalf); // sur la grande carte, les passants aussi
	int32 N = 0;
	for (TActorIterator<AArcCasse> It(W); It; ++It)
	{
		if (!It->IsUp()) continue;
		const FVector L = It->GetActorLocation();
		const float R = ModelOf(It->Kind).R;
		FVector To = L - At;
		if (To.Z > 160.f || To.Z < -340.f) continue; // At est au niveau du sol, d'un torse ou d'une explosion
		To.Z = 0.f;
		const float D = To.Size();
		if (D > Radius + R) continue;
		const FVector Way = D > 1.f ? To / D : FVector::ZeroVector;
		// comme pour un ennemi : tout contre soi, la direction ne compte plus
		if (!Dir.IsNearlyZero() && D > R + 45.f && FVector::DotProduct(Way, Dir.GetSafeNormal2D()) < CosHalf) continue;
		It->Break(Dir.IsNearlyZero() ? Way : Dir);
		++N;
	}
	return N;
}

bool AArcCasse::bBlasting = false;

int32 AArcCasse::Blast(const UWorld* W, const FVector& At, float Radius)
{
	TGuardValue<bool> Guard(bBlasting, true);
	return Smash(W, At, Radius);
}

bool AArcCasse::IsMined() const
{
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It)
	{
		const UArcForge* Forge = It->IsDead() || FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) > 420.f ? nullptr : It->GetForge();
		if (Forge && Forge->IsWorn() && Forge->InHand() != INDEX_NONE && Forge->Get(Forge->InHand()).Form == TEXT("pioche")) return true;
	}
	return false;
}

bool AArcCasse::Yields() const { return Kind != EArcCasse::Eboulis || bBlasting || IsMined(); }

int32 AArcCasse::SmashLine(const UWorld* W, const FVector& From, const FVector& To, float Radius)
{
	if (!W || W->GetNetMode() == NM_Client) return 0;
	UArcPassants::StrikeLine(W, From, To, Radius);
	int32 N = 0;
	for (TActorIterator<AArcCasse> It(W); It; ++It)
	{
		if (!It->IsUp()) continue;
		const FVector L = It->GetActorLocation();
		const FVector P = FMath::ClosestPointOnSegment(FVector(L.X, L.Y, 0.f), FVector(From.X, From.Y, 0.f), FVector(To.X, To.Y, 0.f));
		const float Z = FMath::Min(From.Z, To.Z) - L.Z;
		if (Z < -160.f || Z > 260.f || FVector::Dist2D(P, L) > Radius + ModelOf(It->Kind).R) continue;
		It->Break(To - From);
		++N;
	}
	return N;
}

AArcCasse* AArcCasse::Nearest(const UWorld* W, const FVector& At, float Range, const FVector& Dir)
{
	AArcCasse* Best = nullptr;
	if (!W) return Best;
	for (TActorIterator<AArcCasse> It(W); It; ++It)
	{
		if (!It->IsUp()) continue;
		const FVector To = It->GetActorLocation() - At;
		const float D = To.Size2D() - ModelOf(It->Kind).R;
		if (D >= Range || FMath::Abs(To.Z) > 260.f) continue;
		if (!Dir.IsNearlyZero() && FVector::DotProduct(To.GetSafeNormal2D(), Dir.GetSafeNormal2D()) < 0.3f) continue;
		Range = D;
		Best = *It;
	}
	return Best;
}

void AArcCasse::Break(const FVector& Dir)
{
	if (!HasAuthority() || bBroken) return;
	if (!Yields())
	{
		// il ne bouge pas, et dit pourquoi
		if (StruckAge < ArcCasse::HitGap) return;
		StruckAge = Wobbling = 0.f;
		ArcSound::Play(this, EArcSfx::HitHeavy, GetActorLocation(), 0.6f, 1.3f);
		const float Now = GetWorld()->GetTimeSeconds();
		if (AArcGameState* G = Now - ToldAt > 4.f ? GetWorld()->GetGameState<AArcGameState>() : nullptr) { ToldAt = Now; G->MulticastText(GetActorLocation() + FVector(0, 0, 210.f), TEXT("Il faudrait une pioche, ou de la dynamite"), FLinearColor(1.f, 0.8f, 0.45f), false); }
		return;
	}
	if (Struck + 1 < ModelOf(Kind).Hits && !(Kind == EArcCasse::Filon && (bBlasting || IsMined())))
	{
		// une porte tient quelques coups : elle tremble, le bois craque
		if (StruckAge < ArcCasse::HitGap) return;
		++Struck;
		StruckAge = Wobbling = 0.f;
		if (!ArcSound::Cue(this, ModelOf(Kind).bWood ? TEXT("casse_bois") : TEXT("casse_pot"), GetActorLocation(), 0.6f, 0.75f)) ArcSound::Play(this, EArcSfx::HitHeavy, GetActorLocation(), 0.7f, 0.8f);
		return;
	}
	if (StruckAge < ArcCasse::HitGap) return;
	Push = Dir.GetSafeNormal2D();
	bBroken = true;
	if (IsDoor()) AArcArena::OpenPassage(GetWorld(), AArcArena::PassageAt(GetActorLocation()));
	SetLifeSpan(ArcCasse::Life + 0.6f); // les invités ont le temps de tout voir
	ForceNetUpdate();
	OnRep_Broken();
}

void AArcCasse::OnRep_Broken()
{
	if (!bBroken || !HasActorBegunPlay()) return;
	Since = 0.f;
	Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (GetNetMode() != NM_DedicatedServer) Shatter();
}

void AArcCasse::Pay()
{
	if (bPaid) return;
	bPaid = true;
	if (Coins > 0) UArcRelicBag::PayAll(GetWorld(), Coins);
}

UStaticMeshComponent* AArcCasse::AddBit(const TCHAR* Model, const FLinearColor& Tint)
{
	UStaticMesh* Mesh = UArcModel::Mesh(Model, TEXT("corps"));
	if (!Mesh || !UArcModel::Clay()) return Arc::AddPart(this, RootComponent, TEXT("Cylinder"), FVector::ZeroVector, FVector(0.01f), FRotator::ZeroRotator, Tint, 0.3f);
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(Mesh);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetGenerateOverlapEvents(false);
	C->SetCanEverAffectNavigation(false);
	C->SetCastShadow(false);
	C->SetupAttachment(RootComponent);
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(UArcModel::Clay(), C);
	Arc::SetColor(MID, Tint, 0.f);
	C->SetMaterial(0, MID);
	C->RegisterComponent();
	return C;
}

void AArcCasse::Shatter()
{
	const ArcCasse::FModel& M = ModelOf(Kind);
	const FVector At = GetActorLocation();
	Shake->SetVisibility(false, true);
	if (IsHidden()) return;
	if (IsClay())
	{
		// mou : un bruit plus grave, jamais deux fois le même, quelques miettes, et ses boules
		ArcSound::Cue(this, TEXT("casse_pot"), At, 0.45f, FMath::FRandRange(0.6f, 0.8f));
		for (int32 i = 0; i < 5; ++i) Chunks.Add(ArcClay::Add(this, RootComponent, TEXT("miette"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.01f), ArcPate::Color(Clay[i % Clay.Num()])));
		for (int32 B : Clay) AArcPate::Drop(GetWorld(), At + FVector(0, 0, M.H * 0.6f), B, 1, Push);
		PoseBits();
		return;
	}
	if (!ArcSound::Cue(this, M.bWood ? TEXT("casse_bois") : TEXT("casse_pot"), At)) ArcSound::Play(this, EArcSfx::Hit, At, 0.8f, 0.8f);
	for (int32 i = 0; i < ArcCasse::Chunks; ++i) Chunks.Add(AddBit(M.bWood ? TEXT("casse_bois") : TEXT("casse_tesson"), FLinearColor(M.Tint[0], M.Tint[1], M.Tint[2])));
	// chaque héros voit venir ses propres pièces
	TArray<AArcHero*> Heroes;
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It) if (!It->IsDead()) Heroes.Add(*It);
	if (Heroes.Num() > 0)
	{
		const int32 Each = FMath::Clamp(Coins, 0, FMath::Max(1, ArcCasse::MostCoins / Heroes.Num()));
		for (int32 i = 0; i < Each * Heroes.Num(); ++i)
		{
			AArcHero* H = Heroes[i % Heroes.Num()];
			Gold.Add(AddBit(TEXT("piece_or"), FLinearColor::White));
			Takers.Add(H);
			LastSeen.Add(H->GetActorLocation());
		}
	}
	for (TActorIterator<AArcCasse> It(GetWorld()); It; ++It) if (*It != this && It->IsUp() && FVector::Dist2D(It->GetActorLocation(), At) < 260.f) It->Wobbling = 0.f;
	PoseBits();
}

void AArcCasse::PoseBits()
{
	const ArcCasse::FModel& M = ModelOf(Kind);
	const FVector At = GetActorLocation();
	for (int32 i = 0; i < Chunks.Num(); ++i)
	{
		if (!Chunks[i]) continue;
		const ArcCasse::FBit B = ArcCasse::Chunk(i, Since, M, Push.X, Push.Y);
		if (Chunks[i]->IsVisible() != (B.Size > 0.f)) Chunks[i]->SetVisibility(B.Size > 0.f);
		if (B.Size <= 0.f) continue;
		Chunks[i]->SetWorldLocationAndRotation(At + FVector(B.P.X, B.P.Y, B.P.Z), FRotator(B.P.Z > 4.5f ? B.Turn : 0.f, B.Turn, 0.f));
		Chunks[i]->SetWorldScale3D(FVector(B.Size * (IsClay() ? 0.17f : 1.f))); // une miette du kit fait 1 m
	}
	for (int32 i = 0; i < Gold.Num(); ++i)
	{
		if (!Gold[i]) continue;
		if (const AArcHero* H = Takers[i].Get()) LastSeen[i] = H->GetActorLocation() + FVector(0, 0, 20.f);
		const FVector To = LastSeen[i] - At;
		const ArcCasse::FBit B = ArcCasse::Coin(i, Since, M, { float(To.X), float(To.Y), float(To.Z) });
		if (Gold[i]->IsVisible() != (B.Size > 0.f)) Gold[i]->SetVisibility(B.Size > 0.f);
		if (B.Size <= 0.f) continue;
		// à plat une fois par terre, sur la tranche quand elle vole
		const bool bRests = B.P.Z < 6.f;
		Gold[i]->SetWorldLocationAndRotation(At + FVector(B.P.X, B.P.Y, B.P.Z), FRotator(bRests ? 0.f : B.Turn, i * 77.f, 0.f));
		Gold[i]->SetWorldScale3D(FVector(1.15f * B.Size));
	}
}

void AArcCasse::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bBroken)
	{
		Since += DeltaSeconds;
		if (Since >= ArcCasse::Paid)
		{
			if (HasAuthority()) Pay();
			if (!bChimed && Gold.Num() > 0) ArcSound::Cue(this, TEXT("casse_pieces"), LastSeen[0]);
			bChimed = true;
		}
		if (GetNetMode() != NM_DedicatedServer && !IsHidden() && Since < ArcCasse::Life + 0.2f) PoseBits();
		return;
	}
	if (IsHidden()) return; // une autre salle

	const ArcCasse::FModel& M = ModelOf(Kind);
	const FVector At = GetActorLocation();
	StruckAge += DeltaSeconds;
	if (Wobbling < 0.6f)
	{
		Wobbling += DeltaSeconds;
		const float W = ArcCasse::Wobble(Wobbling);
		Shake->SetRelativeScale3D(FVector(1.f - W * 0.5f, 1.f - W * 0.5f, 1.f + W));
	}

	// une roulade, un saut ou une charge passe à travers en le brisant
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It)
	{
		if (It->IsDead() || !It->IsDashing() || FMath::Abs(It->GetActorLocation().Z - At.Z) > 340.f) continue;
		if (FVector::Dist2D(It->GetActorLocation(), At) > M.R + It->GetSimpleCollisionRadius() + ArcCasse::Touch) continue;
		if (HasAuthority())
		{
			Break(It->GetVelocity());
			return;
		}
		if (It->IsLocallyControlled() && Ghost <= 0.f)
		{
			Ghost = 1.f;
			Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
	if (Ghost > 0.f && (Ghost -= DeltaSeconds) <= 0.f) Block->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); // le serveur n'était pas d'accord

	if (!HasAuthority() || (Check -= DeltaSeconds) > 0.f) return;
	Check = 0.1f;
	if (IsDoor()) return; // une porte barrée ne cède qu'à un vrai coup
	// un ennemi qui s'y cogne le brise : personne ne reste coincé derrière
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It)
	{
		if (It->IsDead() || FMath::Abs(It->GetActorLocation().Z - At.Z) > 340.f) continue;
		if (FVector::Dist2D(It->GetActorLocation(), At) > M.R + It->GetSimpleCollisionRadius() + ArcCasse::Touch) continue;
		Break(At - It->GetActorLocation());
		return;
	}
	if (M.bWood)
	{
		const AArcElements* Floor = AArcElements::Get(GetWorld());
		if (Floor && Floor->TouchesFire(At, M.R)) Break(FVector::ZeroVector);
	}
}
