#include "ArcVivant.h"
#include "ArcArena.h"
#include "ArcCasseCore.h"
#include "ArcDeck.h"
#include "ArcHero.h"
#include "ArcMapCore.h"
#include "ArcModel.h"
#include "ArcSound.h"
#include "ArcTypes.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr int32 FliesPerSpot = 3;
	constexpr float FlySize = 1.8f;  // plus grosse que nature : la caméra est loin
	constexpr float FlyStep = 0.05f; // 20 poses par seconde suffisent à une mouche

	void Dress(UStaticMeshComponent* C, UStaticMesh* Mesh, USceneComponent* Parent)
	{
		C->SetStaticMesh(Mesh);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);
		C->SetReceivesDecals(false);
		UArcDeck::Simplify(C);
		C->SetupAttachment(Parent);
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(UArcModel::Clay(), C);
		Arc::SetColor(MID, FLinearColor::White, 0.f);
		C->SetMaterial(0, MID);
	}
}

UArcVivant::UArcVivant()
{
	PrimaryComponentTick.bCanEverTick = true;
}

UArcVivant* UArcVivant::Build(AActor* Arena)
{
	const ArcMap::FMap& M = AArcArena::Plan();
	if (!Arena || Arena->GetNetMode() == NM_DedicatedServer || !UArcModel::Clay() || (M.Hangs.empty() && M.Flies.empty())) return nullptr;
	UArcVivant* V = NewObject<UArcVivant>(Arena);
	V->SetupAttachment(Arena->GetRootComponent());
	V->RegisterComponent();
	for (const ArcMap::FHang& H : M.Hangs)
	{
		UStaticMesh* Mesh = UArcModel::Mesh(FString::Printf(TEXT("cage_%d"), H.Model), TEXT("corps"));
		if (!Mesh) continue;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Arena);
		Dress(C, Mesh, V);
		C->SetRelativeLocation(FVector(H.X, H.Y, H.Z));
		C->SetRelativeRotation(FRotator(0.f, H.Yaw - 90.f, 0.f)); // les modèles regardent vers +Y
		C->SetRelativeScale3D(FVector(H.Scale));
		C->RegisterComponent();
		V->Cages.Add(C);
		V->CageRoom.Add(M.RoomAt(H.X, H.Y));
		V->CageYaw.Add(H.Yaw - 90.f);
	}
	if (UStaticMesh* Fly = M.Flies.empty() ? nullptr : UArcModel::Mesh(TEXT("mouche"), TEXT("corps")))
	{
		for (const ArcMap::FPt& P : M.Flies)
		{
			V->Spots.Add(FVector(P.X, P.Y, M.FloorAt(P.X, P.Y)));
			V->SpotRoom.Add(M.RoomAt(P.X, P.Y));
			V->Scare.Add(0.f);
		}
		UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(Arena);
		Dress(I, Fly, V);
		I->RegisterComponent();
		for (int32 k = 0; k < V->Spots.Num() * FliesPerSpot; ++k) I->AddInstance(FTransform(FRotator::ZeroRotator, V->Spots[k / FliesPerSpot], FVector(0.001f)), true);
		V->Swarm = I;
	}
	return V;
}

void UArcVivant::Show(int32 Room)
{
	Shown = Room;
	for (int32 i = 0; i < Cages.Num(); ++i) if (Cages[i]) Cages[i]->SetHiddenInGame(CageRoom[i] != Room);
	if (!Swarm) return;
	Swarm->SetHiddenInGame(!SpotRoom.Contains(Room));
	// les nuées des autres salles sont réduites à rien, une fois pour toutes jusqu'à la prochaine porte
	for (int32 k = 0; k < Spots.Num() * FliesPerSpot; ++k) if (SpotRoom[k / FliesPerSpot] != Room) Swarm->UpdateInstanceTransform(k, FTransform(FRotator::ZeroRotator, Spots[k / FliesPerSpot], FVector(0.001f)), true, false, true);
	Wait = 0.f;
	PoseFlies(0.f);
}

void UArcVivant::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Time += DeltaTime;
	for (int32 i = 0; i < Cages.Num(); ++i)
	{
		if (CageRoom[i] != Shown || !Cages[i]) continue;
		// un courant d'air : jamais deux cages ensemble, jamais plus de 2 degrés, sinon elles traverseraient le mur
		const float A = Time * (0.9f + 0.07f * (i % 5)) + i * 1.7f;
		const FQuat Swing = FQuat(FVector::ForwardVector, FMath::DegreesToRadians(1.9f * FMath::Sin(A))) * FQuat(FVector::RightVector, FMath::DegreesToRadians(0.6f * FMath::Sin(A * 0.8f + 1.f)));
		Cages[i]->SetRelativeRotation(Swing * FRotator(0.f, CageYaw[i] + 6.f * FMath::Sin(A * 0.37f), 0.f).Quaternion());
	}
	Wait -= DeltaTime;
	if (Wait > 0.f) return;
	Wait = FlyStep;
	PoseFlies(FlyStep);
}

void UArcVivant::PoseFlies(float Dt)
{
	if (!Swarm || !SpotRoom.Contains(Shown)) return;
	TArray<FVector, TInlineAllocator<4>> Feet;
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It) if (!It->IsDead()) Feet.Add(It->GetActorLocation());
	int32 Last = INDEX_NONE;
	for (int32 s = 0; s < Spots.Num(); ++s) if (SpotRoom[s] == Shown) Last = s;
	for (int32 s = 0; s < Spots.Num(); ++s)
	{
		if (SpotRoom[s] != Shown) continue;
		const bool bNear = Feet.ContainsByPredicate([&](const FVector& F) { return FVector::DistSquared2D(F, Spots[s]) < FMath::Square(150.f); });
		if (bNear && Dt > 0.f && Scare[s] < 0.1f) ArcSound::Cue(this, TEXT("mouches"), Spots[s]);
		Scare[s] = FMath::FInterpTo(Scare[s], bNear ? 1.f : 0.f, Dt, bNear ? 9.f : 1.2f); // elles filent d'un coup, et reviennent doucement
		for (int32 i = 0; i < FliesPerSpot; ++i)
		{
			const ArcCasse::FBit B = ArcCasse::Fly(s * FliesPerSpot + i, Time, Scare[s]);
			Swarm->UpdateInstanceTransform(s * FliesPerSpot + i, FTransform(FRotator(0.f, B.Turn + 90.f, 0.f), Spots[s] + FVector(B.P.X, B.P.Y, B.P.Z), FVector(FlySize)), true, s == Last && i == FliesPerSpot - 1, true);
		}
	}
}
