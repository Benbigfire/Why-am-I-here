#include "ArcOuest.h"
#include "Arcanes.h"
#include "ArcArena.h"
#include "ArcDeck.h"
#include "ArcGameState.h"
#include "ArcMapCore.h"
#include "ArcModel.h"
#include "ArcOuestCore.h"
#include "ArcTypes.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr double OuestBudget = 0.0015; // secondes par image pour construire : au-delà, la suite à l'image d'après

	/** Rien ne voit l'ombre du sol : la dessiner doublait son coût (voir AArcArena::Decor). */
	bool CastsShadow(const FString& Model) { return Model != TEXT("western_place") && Model != TEXT("western_trottoir"); }
}

UArcOuest::UArcOuest()
{
	PrimaryComponentTick.bCanEverTick = true;
}

UArcOuest* UArcOuest::Build(AActor* Arena)
{
	if (!Arena || Arena->GetNetMode() == NM_DedicatedServer) return nullptr;
	UArcOuest* O = NewObject<UArcOuest>(Arena);
	O->SetupAttachment(Arena->GetRootComponent());
	O->RegisterComponent();
	O->Paint = UMaterialInstanceDynamic::Create(UArcModel::Clay(), O);
	Arc::SetColor(O->Paint, FLinearColor::White, 0.f);
	const int32 Num = int32(AArcArena::Plan().Quarters.size());
	O->Views.SetNum(Num);
	O->Looks.SetNum(Num);
	return O;
}

UArcOuest* UArcOuest::Get(const UWorld* W)
{
	if (W && AArcArena::IsOuest()) for (TActorIterator<AArcArena> It(W); It; ++It) if (UArcOuest* O = It->FindComponentByClass<UArcOuest>()) return O;
	return nullptr;
}

void UArcOuest::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		if (const APawn* P = PC && PC->IsLocalController() ? PC->GetPawn() : nullptr)
		{
			Stream(P->GetActorLocation(), false);
			return;
		}
	}
}

void UArcOuest::Stream(const FVector& At, bool bNow)
{
	const ArcMap::FMap& M = AArcArena::Plan();
	if (!AArcArena::IsOuest() || Views.Num() != int32(M.Quarters.size())) return; // la carte vient de changer : cette arène va disparaître
	const double Until = FPlatformTime::Seconds() + OuestBudget;
	for (int32 k = 0; k < Views.Num(); ++k)
	{
		FView& V = Views[k];
		const float Gap = ArcOuest::Gap(M.Quarters[k], float(At.X), float(At.Y));
		if (Gap > ArcOuest::DropAt)
		{
			if (V.bAsked) Drop(k);
			continue;
		}
		if (V.bDone || (!V.bAsked && Gap > ArcOuest::LoadAt)) continue;
		if (!V.bAsked) Ask(k);
		// assez près pour être à l'image, et pas encore fini : l'image attend, plutôt qu'un trou
		const bool bLate = !bNow && Gap < ArcOuest::MustAt;
		const bool bFinish = bNow || bLate;
		if (bLate) UE_LOG(LogArcanes, Warning, TEXT("Ouest : %s n'etait pas pret a temps, l'image a attendu"), ANSI_TO_TCHAR(M.Quarters[k].Id));
		bool bReady = true;
		for (const TSharedPtr<FStreamableHandle>& H : V.Wait)
		{
			if (!H.IsValid() || H->HasLoadCompleted()) continue;
			if (bFinish) H->WaitUntilComplete();
			else { bReady = false; break; }
		}
		if (!bReady) continue;
		while (V.Next <= V.Lots.Num())
		{
			AddNext(k);
			if (!bFinish && FPlatformTime::Seconds() > Until) break;
		}
		if (V.Next <= V.Lots.Num()) return;
		V.bDone = true;
		UE_LOG(LogArcanes, Display, TEXT("Ouest : %s est la, %d lots"), ANSI_TO_TCHAR(M.Quarters[k].Id), V.Lots.Num());
	}
}

void UArcOuest::Ask(int32 Quarter)
{
	FView& V = Views[Quarter];
	V.bAsked = true;
	V.Next = 0;
	V.Lots.Reset();
	TMap<FString, int32> Known;
	for (const ArcMap::FItem& I : AArcArena::Plan().Quarters[Quarter].Items)
	{
		const FString Model = ANSI_TO_TCHAR(I.Name);
		int32* Lot = Known.Find(Model);
		if (!Lot)
		{
			Lot = &Known.Add(Model, V.Lots.AddDefaulted());
			V.Lots.Last().Model = Model;
			V.Wait.Add(UArcModel::Preload(*Model));
		}
		V.Lots[*Lot].At.Add(FTransform(FRotator(0.f, I.Yaw - 90.f, 0.f), FVector(I.X, I.Y, I.Z), FVector(I.SX, I.SY, I.SZ))); // les modèles regardent vers +Y
	}
}

void UArcOuest::AddNext(int32 Quarter)
{
	FView& V = Views[Quarter];
	TArray<TObjectPtr<USceneComponent>>& Parts = Looks[Quarter].Parts;
	const int32 At = V.Next++;
	if (At >= V.Lots.Num())
	{
		// les lampes en dernier ; en éclairage allégé (Steam Deck), leur flamme brille sans éclairer autour
		if (UArcDeck::IsFast()) return;
		for (const ArcMap::FPt& P : AArcArena::Plan().Quarters[Quarter].Lamps)
		{
			UPointLightComponent* L = NewObject<UPointLightComponent>(GetOwner());
			L->SetupAttachment(this);
			L->SetMobility(EComponentMobility::Movable);
			L->SetRelativeLocation(FVector(P.X, P.Y, P.Z));
			L->SetIntensityUnits(ELightUnits::Candelas);
			L->SetIntensity(26.f);
			L->SetAttenuationRadius(700.f);
			L->SetLightColor(FLinearColor(1.f, 0.62f, 0.28f));
			L->SetCastShadows(false);
			L->SetSpecularScale(0.4f);
			L->RegisterComponent();
			Parts.Add(L);
		}
		return;
	}
	const FLot& Lot = V.Lots[At];
	UStaticMesh* Mesh = UArcModel::Mesh(Lot.Model, TEXT("corps"));
	if (!Mesh)
	{
		UE_LOG(LogArcanes, Warning, TEXT("Ouest : modele absent, %s"), *Lot.Model);
		return;
	}
	const bool bShadow = CastsShadow(Lot.Model);
	UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(GetOwner());
	I->SetStaticMesh(Mesh);
	I->SetMobility(EComponentMobility::Movable);
	I->SetCollisionEnabled(ECollisionEnabled::NoCollision); // les obstacles sont dans l'arène
	I->SetCastShadow(bShadow);
	UArcDeck::Simplify(I);
	I->SetupAttachment(this);
	I->SetMaterial(0, Paint);
	I->RegisterComponent();
	I->AddInstances(Lot.At, false);
	Parts.Add(I);
}

void UArcOuest::Drop(int32 Quarter)
{
	for (const TObjectPtr<USceneComponent>& C : Looks[Quarter].Parts) if (C) C->DestroyComponent();
	Looks[Quarter].Parts.Reset();
	Views[Quarter] = FView(); // rend aussi les modèles : la mémoire se libère au prochain ménage d'Unreal
	UE_LOG(LogArcanes, Display, TEXT("Ouest : %s est parti"), ANSI_TO_TCHAR(AArcArena::Plan().Quarters[Quarter].Id));
}

const TCHAR* UArcOuest::QuarterName(int32 Quarter)
{
	switch (Quarter)
	{
	case ArcOuest::Desert: return TEXT("Le désert");
	case ArcOuest::Camp: return TEXT("Le campement");
	default: return TEXT("La grand-place");
	}
}

int32 UArcOuest::QuarterOf(FName Id)
{
	for (int32 k = 0; k < ArcOuest::Quarters; ++k) if (Id == FName(ANSI_TO_TCHAR(ArcOuest::Ids[k]))) return k;
	return INDEX_NONE;
}

FString UArcOuest::Status(const AArcGameState& G, const FVector& Me)
{
	const FString Name = QuarterName(ArcOuest::QuarterAt(AArcArena::Plan(), float(Me.X), float(Me.Y)));
	return G.Phase == EArcPhase::Fight ? Name + TEXT("  ·  on vous a repéré") : Name;
}
