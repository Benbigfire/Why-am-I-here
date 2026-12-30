#include "ArcPrison.h"
#include "ArcArena.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMapCore.h"
#include "ArcModel.h"
#include "ArcOuest.h"
#include "ArcOuestCore.h"
#include "ArcTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr float CaptiveWalk = 170.f;    // cm par seconde
	constexpr float CaptiveWave = 1.6f;     // durée d'un salut
	constexpr float CaptiveRest = 6.f;      // un salut toutes les six secondes
	constexpr float CaptiveSees = 520.f;    // il se tourne vers le héros
	constexpr float HingeOut = 62.f;        // de la charnière au milieu de la grille
}

AArcPrison::AArcPrison()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
}

TArray<FString> AArcPrison::Models()
{
	TArray<FString> R;
	for (const ArcMap::FJail& J : AArcArena::Plan().Jails)
	{
		R.AddUnique(TEXT("western_grille"));
		for (const ArcMap::FCaptive& C : J.Captives) R.AddUnique(ANSI_TO_TCHAR(C.Model));
	}
	return R;
}

AArcPrison* AArcPrison::Spawn(UWorld* W, int32 Index, bool bInOpen)
{
	const ArcMap::FMap& M = AArcArena::Plan();
	if (!W || Index < 0 || Index >= int32(M.Jails.size())) return nullptr;
	const ArcMap::FJail& J = M.Jails[Index];
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	// +X : vers le fond de la cellule
	AArcPrison* A = W->SpawnActor<AArcPrison>(StaticClass(), FTransform(FRotator(0.f, J.Yaw - 180.f, 0.f), FVector(J.Gate.X, J.Gate.Y, J.Z)), P);
	if (!A) return nullptr;
	A->Jail = Index;
	A->bOpen = bInOpen;
	A->Swing = bInOpen ? 1.f : 0.f;
	A->Fear = bInOpen ? 0.f : 1.f;
	A->Build();
	return A;
}

void AArcPrison::Build()
{
	const auto Hook = [this](const FVector& At, float Yaw)
	{
		USceneComponent* H = NewObject<USceneComponent>(this);
		H->SetupAttachment(RootComponent);
		H->SetRelativeLocationAndRotation(At, FRotator(0.f, Yaw, 0.f));
		H->RegisterComponent();
		return H;
	};
	// la grille du modèle part de sa charnière vers -X : fermée, elle barre le passage le long de Y (comme UArcGens::BuildGates)
	Hinge = Hook(FVector(0.f, HingeOut, 0.f), 90.f);
	if (UArcModel* M = UArcModel::Build(this, Hinge, TEXT("western_grille")))
	{
		Arc::SetColor(M->BodyMID, FLinearColor::White, 0.f);
		M->SetRelativeRotation(FRotator::ZeroRotator); // sans le quart de tour des personnages
	}
	const ArcMap::FJail& J = AArcArena::Plan().Jails[Jail];
	for (const ArcMap::FCaptive& C : J.Captives)
	{
		FMan Man;
		Man.Home = GetActorTransform().InverseTransformPosition(FVector(C.P.X, C.P.Y, J.Z));
		Man.Out = GetActorTransform().InverseTransformPosition(FVector(C.Out.X, C.Out.Y, J.Z));
		Man.Way = bOpen ? 1.f : 0.f;
		Man.Wave = Men.Num() * 1.7f; // pas tous en même temps
		USceneComponent* H = Hook(bOpen ? Man.Out : Man.Home, 180.f);
		UArcModel* M = UArcModel::Build(this, H, ANSI_TO_TCHAR(C.Model));
		if (!M) continue; // pas encore importé
		Arc::SetColor(M->BodyMID, FLinearColor::White, 0.f);
		M->BodyMID->SetScalarParameterValue(TEXT("Perso"), 1.f);
		if (UStaticMeshComponent* Gun = M->Piece(TEXT("arme"))) Gun->SetHiddenInGame(true); // on la lui a prise
		Hooks.Add(H);
		Bodies.Add(M);
		Men.Add(Man);
	}
	RootComponent->SetVisibility(false, true);
}

bool AArcPrison::IsEmpty() const
{
	for (const FMan& M : Men) if (M.Way < 1.f) return false;
	return bOpen;
}

bool AArcPrison::IsReady() const
{
	const AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>();
	const ArcMap::FMap& M = AArcArena::Plan();
	if (!GM || !AArcArena::IsOuest() || Jail >= int32(M.Jails.size())) return false;
	const ArcMap::FJail& J = M.Jails[Jail];
	return GM->IsCampCleared(FString::Printf(TEXT("%s.%d"), ANSI_TO_TCHAR(M.Quarters[J.Quarter].Id), J.Camp));
}

AArcPrison* AArcPrison::Near(const AArcHero& H)
{
	const UWorld* W = H.GetWorld();
	const AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	if (!G || H.IsDead() || !AArcArena::IsOuest() || G->Phase == EArcPhase::Fight) return nullptr;
	for (TActorIterator<AArcPrison> It(W); It; ++It)
	{
		if (!It->bOpen && It->bSeen && FVector::Dist2D(It->GetActorLocation(), H.GetActorLocation()) < ArcOuest::JailReach && It->IsReady()) return *It;
	}
	return nullptr;
}

bool AArcPrison::Press(const AArcHero& H)
{
	AArcPrison* P = Near(H);
	AArcGameMode* GM = P ? P->GetWorld()->GetAuthGameMode<AArcGameMode>() : nullptr;
	if (!GM) return false;
	P->bOpen = true;
	GM->OpenJail(P->Jail);
	return true;
}

void AArcPrison::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const ArcMap::FMap& Plan = AArcArena::Plan();
	const UArcOuest* West = UArcOuest::Get(GetWorld());
	if (!West || Jail >= int32(Plan.Jails.size())) return;
	const bool bIn = West->IsInside(Plan.Jails[Jail].House);
	if (bIn != bSeen)
	{
		bSeen = bIn;
		RootComponent->SetVisibility(bIn, true);
	}
	if (!bSeen) return;
	Age += DeltaSeconds;

	if (const float Goal = bOpen ? 1.f : 0.f; Swing != Goal) Swing = FMath::FInterpConstantTo(Swing, Goal, DeltaSeconds, 1.6f);
	const float Rebound = 8.f * FMath::Sin(PI * FMath::Clamp((Swing - 0.75f) * 4.f, 0.f, 1.f)); // elle va un peu trop loin, puis revient
	Hinge->SetRelativeRotation(FRotator(0.f, 90.f - 100.f * FMath::SmoothStep(0.f, 0.85f, Swing) - Rebound, 0.f));

	const bool bDanger = !bOpen && !IsReady();
	Fear = FMath::FInterpConstantTo(Fear, bDanger ? 1.f : 0.f, DeltaSeconds, bDanger ? 4.f : 1.2f);
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Hero = PC ? PC->GetPawn() : nullptr;
	for (int32 i = 0; i < Men.Num(); ++i)
	{
		FMan& Man = Men[i];
		FArcPose P;
		P.Face = Fear > 0.5f ? EArcFace::Peur : EArcFace::Content;
		float Yaw = 180.f;
		// l'un après l'autre, en passant par la grille
		const FVector Door(-40.0, 0.0, 0.0);
		const double First = FVector::Dist2D(Man.Home, Door), Long = First + FVector::Dist2D(Door, Man.Out);
		if (bOpen && Swing >= 0.8f && Man.Way < 1.f && (i == 0 || Men[i - 1].Way > 0.6f))
		{
			Man.Way = FMath::Min(1.f, Man.Way + DeltaSeconds * CaptiveWalk / FMath::Max(1.f, float(Long)));
			P.Speed = CaptiveWalk;
		}
		const double Gone = Man.Way * Long;
		const bool bInside = Gone < First;
		const FVector At = bInside ? FMath::Lerp(Man.Home, Door, Gone / FMath::Max(1.0, First)) : FMath::Lerp(Door, Man.Out, (Gone - First) / FMath::Max(1.0, Long - First));
		Hooks[i]->SetRelativeLocation(At);
		if (P.Speed > 0.f) Yaw = float(((bInside ? Door : Man.Out) - At).Rotation().Yaw);
		else if (Hero && FVector::Dist2D(Hero->GetActorLocation(), Hooks[i]->GetComponentLocation()) < CaptiveSees)
		{
			// il suit le héros des yeux sans tourner le dos à la caméra
			const FVector To = GetActorTransform().InverseTransformPosition(Hero->GetActorLocation()) - At;
			Yaw = 180.f + FMath::Clamp(float(FMath::FindDeltaAngleDegrees(180.0, To.Rotation().Yaw)), -55.f, 55.f);
		}
		Hooks[i]->SetRelativeRotation(FMath::RInterpTo(Hooks[i]->GetRelativeRotation(), FRotator(0.f, Yaw, 0.f), DeltaSeconds, 6.f));

		UArcModel* M = Bodies[i];
		M->Animate(DeltaSeconds, P);
		if (Fear > 0.f)
		{
			// les bras sur la tête, tout le corps qui tremble (comme UArcGens)
			const float Shake = FMath::Sin(Age * 34.f + i * 2.f) * Fear;
			M->Pose(TEXT("bras_g"), FRotator(138.f * Fear, 0.f, 16.f * Fear + 3.f * Shake));
			M->Pose(TEXT("corps"), FRotator(-9.f * Fear, 0.f, 1.6f * Shake), FVector::ZeroVector, FVector(1.f + 0.05f * Fear, 1.f + 0.05f * Fear, 1.f - 0.1f * Fear));
			continue;
		}
		if (P.Speed > 0.f) { Man.Wave = CaptiveWave; continue; }
		Man.Wave += DeltaSeconds;
		if (Man.Wave > CaptiveRest) Man.Wave = 0.f;
		if (Man.Wave < CaptiveWave)
		{
			const float K = FMath::SmoothStep(0.f, 0.25f, Man.Wave) * (1.f - FMath::SmoothStep(CaptiveWave - 0.3f, CaptiveWave, Man.Wave));
			M->Pose(TEXT("bras_g"), FRotator(150.f * K, 0.f, K * (-22.f + 20.f * FMath::Sin(Man.Wave * 13.f))));
		}
	}
}
