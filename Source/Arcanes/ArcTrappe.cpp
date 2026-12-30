#include "ArcTrappe.h"
#include "ArcArena.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMapCore.h"
#include "ArcModel.h"
#include "ArcOuest.h"
#include "ArcOuestCore.h"
#include "ArcSound.h"
#include "ArcTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr float TrapLift = 0.55f;  // le volet se lève
	constexpr float TrapDark = 0.28f;  // puis l'image s'éteint
	constexpr float TrapLight = 0.4f;  // et revient
	constexpr float TrapStay = 0.6f;   // de retour en haut, le volet reste levé un instant
	constexpr float TrapTurn = 102.f;  // degrés
}

AArcTrappe::AArcTrappe()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
}

TArray<FString> AArcTrappe::Models() { return { TEXT("cave_volet"), TEXT("cave_trou"), TEXT("cave_anneau") }; }

AArcTrappe* AArcTrappe::Spawn(UWorld* W, int32 Index, bool bInKnown)
{
	const ArcMap::FMap& M = AArcArena::Plan();
	if (!W || Index < 0 || Index >= int32(M.Cellars.size())) return nullptr;
	const ArcMap::FCellar& C = M.Cellars[Index];
	const ArcMap::FHouse& H = M.Houses[C.Top];
	const ArcMap::FPt In = ArcOuest::Into(H.Yaw);
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	// posée sur sa charnière, au fond ; +Y : vers la porte, comme tous les modèles
	const FVector At(C.Trap.X + In.X * ArcOuest::TrapHalf, C.Trap.Y + In.Y * ArcOuest::TrapHalf, H.Z + ArcOuest::TrapUp);
	AArcTrappe* A = W->SpawnActor<AArcTrappe>(StaticClass(), FTransform(FRotator(0.f, H.Yaw - 90.f, 0.f), At), P);
	if (!A) return nullptr;
	A->Cellar = Index;
	A->bKnown = bInKnown;
	A->Build();
	return A;
}

void AArcTrappe::Build()
{
	const auto Hook = [this](USceneComponent* On, const TCHAR* Model, const FVector& At)
	{
		USceneComponent* H = NewObject<USceneComponent>(this);
		H->SetupAttachment(On);
		H->SetRelativeLocation(At);
		H->RegisterComponent();
		if (UArcModel* M = UArcModel::Build(this, H, Model))
		{
			Arc::SetColor(M->BodyMID, FLinearColor::White, 0.f);
			M->SetRelativeRotation(FRotator::ZeroRotator); // sans le quart de tour des personnages
		}
		return H;
	};
	Hinge = Hook(RootComponent, TEXT("cave_volet"), FVector::ZeroVector);
	Hole = Hook(RootComponent, TEXT("cave_trou"), FVector(0.f, 0.f, -0.6f));
	Ring = Hook(Hinge, TEXT("cave_anneau"), FVector(0.f, ArcOuest::TrapHalf * 1.6f, 1.5f));
	RootComponent->SetVisibility(false, true);
	bSeen = false;
}

bool AArcTrappe::IsBelow(const AArcHero& H) const { return AArcArena::CellarAt(H.GetActorLocation()) == Cellar; }

AArcTrappe* AArcTrappe::Near(const AArcHero& H)
{
	const UWorld* W = H.GetWorld();
	const AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	if (!G || H.IsDead() || !AArcArena::IsOuest() || G->Phase == EArcPhase::Fight || G->bPassage) return nullptr;
	const ArcMap::FMap& M = AArcArena::Plan();
	for (TActorIterator<AArcTrappe> It(W); It; ++It)
	{
		if (It->IsMoving() || It->Cellar < 0 || It->Cellar >= int32(M.Cellars.size())) continue;
		const ArcMap::FCellar& C = M.Cellars[It->Cellar];
		const bool bBelow = It->IsBelow(H);
		if (!bBelow && !It->bSeen) continue;
		const ArcMap::FPt P = bBelow ? C.Foot : C.Trap;
		if (FVector::Dist2D(FVector(P.X, P.Y, 0.f), H.GetActorLocation()) < (bBelow ? ArcOuest::LadderReach : ArcOuest::TrapReach)) return *It;
	}
	return nullptr;
}

FVector AArcTrappe::Label(const AArcHero& H) const
{
	const ArcMap::FCellar& C = AArcArena::Plan().Cellars[Cellar];
	const bool bBelow = IsBelow(H);
	const ArcMap::FPt P = bBelow ? C.Foot : C.Trap;
	return FVector(P.X, P.Y, AArcArena::Plan().Houses[bBelow ? C.House : C.Top].Z + (bBelow ? 215.f : 60.f));
}

const TCHAR* AArcTrappe::Verb(const AArcHero& H) const { return IsBelow(H) ? TEXT("Remonter") : bKnown ? TEXT("Descendre à la cave") : TEXT("Ouvrir la trappe"); }

bool AArcTrappe::Press(AArcHero& H)
{
	AArcTrappe* T = Near(H);
	if (!T) return false;
	T->Who = &H;
	T->bDown = !T->IsBelow(H);
	H.ClientResetMove();
	if (T->bDown)
	{
		T->Step = EStep::Lift;
		T->Left = TrapLift;
		ArcSound::Play(T, EArcSfx::ChestOpen, T->GetActorLocation(), 0.55f, 0.8f);
		if (!T->bKnown)
		{
			T->bKnown = true;
			if (AArcGameMode* GM = T->GetWorld()->GetAuthGameMode<AArcGameMode>()) GM->KeepTrap(T->Cellar);
		}
	}
	else
	{
		T->Step = EStep::Dark;
		T->Left = TrapDark;
		T->Fade(0.f, 1.f, TrapDark);
	}
	return true;
}

void AArcTrappe::Fade(float From, float To, float Time) const
{
	const AArcHero* H = Who.Get();
	const APlayerController* PC = H ? Cast<APlayerController>(H->GetController()) : GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (PC && PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(From, To, Time, FLinearColor::Black, false, To > 0.5f);
}

void AArcTrappe::Cross(AArcHero& H)
{
	const ArcMap::FMap& M = AArcArena::Plan();
	const ArcMap::FCellar& C = M.Cellars[Cellar];
	const ArcMap::FPt To = bDown ? C.Down : C.Up;
	const FVector At(To.X, To.Y, M.Houses[bDown ? C.House : C.Top].Z + H.GetSimpleCollisionHalfHeight() + 6.f);
	H.TeleportTo(At, FRotator(0.f, 180.f, 0.f), false, true); // face à la caméra
	H.ClientResetMove();
	if (UArcOuest* West = UArcOuest::Get(GetWorld())) West->Settle(H.GetActorLocation()); // la pièce est là, et la lumière a changé, avant que l'image revienne
	ArcSound::Play(this, EArcSfx::Thump, At, 0.3f, 1.4f);
}

void AArcTrappe::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const ArcMap::FMap& M = AArcArena::Plan();
	const UArcOuest* West = UArcOuest::Get(GetWorld());
	if (!West || Cellar < 0 || Cellar >= int32(M.Cellars.size())) return;

	if (Step != EStep::Rest)
	{
		AArcHero* H = Who.Get();
		const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
		// attaqué ou tombé avant le noir : on ne descend pas
		if (Step == EStep::Lift && (!H || H->IsDead() || !G || G->Phase == EArcPhase::Fight)) { Step = EStep::Rest; Left = 0.f; }
		Left -= DeltaSeconds;
		if (Left <= 0.f) switch (Step)
		{
		case EStep::Lift:
			Step = EStep::Dark;
			Left = TrapDark;
			Fade(0.f, 1.f, TrapDark);
			break;
		case EStep::Dark:
			if (H && !H->IsDead()) Cross(*H);
			Fade(1.f, 0.f, TrapLight);
			Swing = 1.f;
			Step = EStep::Land;
			Left = TrapStay;
			break;
		case EStep::Land:
			Step = EStep::Rest;
			if (!bDown) ArcSound::Play(this, EArcSfx::Thump, GetActorLocation(), 0.35f, 1.1f);
			break;
		default: break;
		}
	}

	const float Goal = Step == EStep::Rest ? 0.f : 1.f;
	if (Swing != Goal) Swing = FMath::FInterpConstantTo(Swing, Goal, DeltaSeconds, Goal > 0.f ? 1.f / TrapLift : 3.f);
	Hinge->SetRelativeRotation(FRotator(0.f, 0.f, -TrapTurn * FMath::SmoothStep(0.f, 1.f, Swing))); // son bord avant se lève
	const bool bIn = West->IsInside(M.Cellars[Cellar].Top);
	if (bIn != bSeen)
	{
		bSeen = bIn;
		Hinge->SetVisibility(bIn, true);
	}
	Hole->SetVisibility(bSeen && Swing > 0.02f, true);
	Ring->SetVisibility(bSeen && bKnown, true);
}

void AArcTrappe::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Step == EStep::Dark || Step == EStep::Land) Fade(1.f, 0.f, 0.1f); // jamais un écran resté noir
	Super::EndPlay(Reason);
}
