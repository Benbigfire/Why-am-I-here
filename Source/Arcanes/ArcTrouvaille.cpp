#include "ArcTrouvaille.h"
#include "ArcArena.h"
#include "ArcForge.h"
#include "ArcFx.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcModel.h"
#include "ArcOuest.h"
#include "ArcOuestCore.h"
#include "ArcPlayerController.h"
#include "ArcSound.h"
#include "ArcTableCore.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr float FoundPick = 110.f, FoundFar = 200.f; // la prendre ; s'en éloigner
	const FLinearColor FoundGold(1.f, 0.85f, 0.4f);
}

AArcTrouvaille::AArcTrouvaille()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	Turning = CreateDefaultSubobject<USceneComponent>(TEXT("Tourne"));
	Turning->SetupAttachment(RootComponent);
}

AArcTrouvaille* AArcTrouvaille::Spawn(UWorld* W, FName InForm, const FVector& Ground, float Yaw, int32 InHouse)
{
	const int32 Which = ArcTable::FindForm(std::string(TCHAR_TO_UTF8(*InForm.ToString().ToLower())));
	const ArcTable::FMesh Skin = ArcTable::RealMesh(Which);
	if (!W || Skin.Pos.empty()) return nullptr;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArcTrouvaille* A = W->SpawnActor<AArcTrouvaille>(StaticClass(), FTransform(FRotator(0.f, Yaw, 0.f), Ground), P);
	if (!A) return nullptr;
	A->Form = InForm;
	A->House = InHouse;
	A->SetActorHiddenInGame(InHouse != INDEX_NONE);
	A->Base = UArcModel::Build(A, A->RootComponent, TEXT("butin_socle"));
	A->Shown = UArcForge::BuildMesh(A, Skin);
	if (A->Shown)
	{
		const float Size = float(ArcTable::Fit(Skin, Which));
		const FBox Box = A->Shown->GetBoundingBox();
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(A);
		M->SetStaticMesh(A->Shown);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetGenerateOverlapEvents(false);
		M->SetCanEverAffectNavigation(false);
		M->SetupAttachment(A->Turning);
		M->SetRelativeScale3D(FVector(Size));
		M->SetRelativeLocation(FVector(-Box.GetCenter().X, -Box.GetCenter().Y, -Box.Min.Z) * Size); // debout, elle tourne sur elle-même
		M->SetMaterial(0, UMaterialInstanceDynamic::Create(UArcModel::Clay(), M));
		M->RegisterComponent();
	}
	return A;
}

void AArcTrouvaille::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	Turning->SetRelativeLocation(FVector(0.f, 0.f, 28.f + 6.f * FMath::Sin(Age * 2.2f)));
	Turning->SetRelativeRotation(FRotator(0.f, Age * 50.f, 0.f));
	const UArcOuest* West = UArcOuest::Get(GetWorld()); // comme les caisses : elle ne se voit qu'une fois entré
	SetActorHiddenInGame(House != INDEX_NONE && !(West && West->IsInside(House)));
}

TStatId UArcTrouvailles::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UArcTrouvailles, STATGROUP_Tickables);
}

void UArcTrouvailles::Clear()
{
	for (const TPair<FName, TWeakObjectPtr<AArcTrouvaille>>& It : Posed) if (It.Value.IsValid()) It.Value->Destroy();
	Posed.Reset();
}

void UArcTrouvailles::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	NextLook -= DeltaTime;
	if (NextLook > 0.f) return;
	NextLook = 0.1f;
	UWorld* W = GetWorld();
	const AArcGameMode* GM = W ? W->GetAuthGameMode<AArcGameMode>() : nullptr;
	if (!GM || !GM->IsSolo() || !AArcArena::IsOuest())
	{
		if (Posed.Num() > 0) Clear();
		return;
	}
	const AArcPlayerController* PC = Cast<AArcPlayerController>(W->GetFirstPlayerController());
	const AArcHero* H = PC ? PC->GetHero() : nullptr;
	UArcForge* Forge = H ? H->GetForge() : nullptr;
	if (!Forge || H->IsDead() || H->NeedsClassChoice()) return;
	const FVector At = H->GetActorLocation();
	const ArcMap::FMap& Map = AArcArena::Plan();
	for (const ArcMap::FRelic& R : Map.Relics)
	{
		const FName Form(ANSI_TO_TCHAR(R.Shape));
		const TWeakObjectPtr<AArcTrouvaille>* Have = Posed.Find(Form);
		AArcTrouvaille* A = Have ? Have->Get() : nullptr;
		const float Far = float(FVector::Dist2D(FVector(R.P.X, R.P.Y, 0.f), At));
		if (Forge->HasPicked(Form) || Far > ArcOuest::DropAt)
		{
			if (A) A->Destroy();
			Posed.Remove(Form);
			continue;
		}
		if (!A)
		{
			if (Far > ArcOuest::LoadAt) continue;
			int32 House = INDEX_NONE;
			for (size_t i = 0; i < Map.Houses.size() && House == INDEX_NONE; ++i) if (ArcOuest::Gap(Map.Houses[i], R.P.X, R.P.Y) <= 0.f) House = int32(i);
			const FVector Spot(R.P.X, R.P.Y, 0.f);
			A = AArcTrouvaille::Spawn(W, Form, FVector(R.P.X, R.P.Y, AArcArena::FloorHeight(Spot)), R.Yaw, House);
			// remise en place par le tapis juste à côté de lui : il ne la reprend qu'en revenant
			if (A) { A->bTold = Far < FoundFar; Posed.Add(Form, A); }
			continue;
		}
		if (Far > FoundFar) A->bTold = false;
		if (Far > FoundPick || A->bTold || A->IsHidden() || FMath::Abs(A->GetActorLocation().Z - H->GetFeetZ()) > 150.f) continue;
		AArcGameState* G = W->GetGameState<AArcGameState>();
		if (!Forge->PickUp(Form))
		{
			A->bTold = true;
			if (G) G->MulticastFeed(TEXT("Tu portes déjà six armes. Défais-en une sur ton tapis."), FLinearColor(1.f, 0.6f, 0.35f));
			continue;
		}
		AArcFx::Ring(W, A->GetActorLocation() + FVector(0.f, 0.f, 6.f), 160.f, FoundGold, 0.5f);
		ArcSound::Play2D(H, EArcSfx::Anvil, 0.45f);
		if (G) G->MulticastFeed(FString::Printf(TEXT("Trouvé : %s"), *Forge->Get(Forge->InHand()).Name), FoundGold);
		A->Destroy();
		Posed.Remove(Form);
	}
}
