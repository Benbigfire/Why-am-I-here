#include "ArcDistillerie.h"
#include "ArcArena.h"
#include "ArcBonbon.h"
#include "ArcDistillerieCore.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMapCore.h"
#include "ArcModel.h"
#include "ArcOuest.h"
#include "ArcParole.h"
#include "ArcRules.h"
#include "ArcSound.h"
#include "ArcTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	const TCHAR* const SorcererModel = TEXT("sorcier_bonbon");
	const TCHAR* const SorcererId = TEXT("sorcier_bonbon"); // son nom dans dialogues.txt : ne change jamais

	FVector SpotAt(const ArcDistillerie::FSpot& S, float Z = 0.f) { return FVector(S.U, S.V, Z); }

	UArcModel* Prop(AActor* Owner, USceneComponent* Under, const TCHAR* Name)
	{
		UArcModel* M = UArcModel::Build(Owner, Under, Name);
		if (M) Arc::SetColor(M->BodyMID, FLinearColor::White, 0.f);
		return M;
	}
}

AArcDistillerie::AArcDistillerie()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
}

TArray<const TCHAR*> AArcDistillerie::Models()
{
	return { TEXT("distillerie_porte"), TEXT("distillerie_nuage"), TEXT("distillerie_chaudron"), TEXT("distillerie_alambic"), TEXT("distillerie_presse"), TEXT("distillerie_guirlande"), TEXT("distillerie_boulet"), TEXT("bonbon_magique"), TEXT("bonbon_miette"), SorcererModel };
}

AArcDistillerie* AArcDistillerie::Spawn(UWorld* W, int32 Index, bool bInFree, int32 InTaken)
{
	const ArcMap::FMap& M = AArcArena::Plan();
	if (!W || W->GetNetMode() == NM_Client || Index < 0 || Index >= int32(M.Distils.size())) return nullptr;
	const ArcMap::FDistil& At = M.Distils[Index];
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArcDistillerie* D = W->SpawnActor<AArcDistillerie>(StaticClass(), FTransform(FRotator(0.f, At.Yaw - 180.f, 0.f), FVector(At.P.X, At.P.Y, At.Z)), P);
	if (!D) return nullptr;
	D->House = At.House;
	D->bFree = bInFree;
	D->Taken = InTaken;
	D->Since = ArcDistillerie::Joy; // déjà libre : la fête est finie
	D->Build();
	return D;
}

USceneComponent* AArcDistillerie::Hook(USceneComponent* Under, const FVector& At, float Yaw)
{
	USceneComponent* H = NewObject<USceneComponent>(this);
	H->SetupAttachment(Under);
	H->SetRelativeLocationAndRotation(At, FRotator(0.f, Yaw, 0.f));
	H->RegisterComponent();
	return H;
}

void AArcDistillerie::Build()
{
	using namespace ArcDistillerie;
	Room = Hook(RootComponent, FVector::ZeroVector, 0.f);
	for (int32 i = 0; i < Puffs; ++i)
	{
		USceneComponent* H = Hook(RootComponent, FVector::ZeroVector, 180.f);
		UArcModel* M = Prop(this, H, TEXT("distillerie_nuage"));
		if (UStaticMeshComponent* C = M ? M->Piece(TEXT("corps")) : nullptr) C->SetCastShadow(false);
		Clouds.Add(H);
	}
	const auto Stand = [this](const FSpot& S, const TCHAR* Name) { return Prop(this, Hook(Room, SpotAt(S), S.Yaw), Name); };
	Cauldron = Stand(ArcDistillerie::Cauldron, TEXT("distillerie_chaudron"));
	Still = Stand(ArcDistillerie::Still, TEXT("distillerie_alambic"));
	Press = Stand(ArcDistillerie::Press, TEXT("distillerie_presse"));
	Prop(this, Hook(Room, SpotAt(Garland, GarlandZ), Garland.Yaw), TEXT("distillerie_guirlande"));
	for (int32 i = 0; i < Floor; ++i) Sweet(i);
	if (bFree)
	{
		Friend = AArcHabitant::Spawn(GetWorld(), SorcererId, SorcererModel, GetActorTransform().TransformPosition(SpotAt(ArcDistillerie::Hostage)), GetActorRotation().Yaw + ArcDistillerie::Hostage.Yaw);
		if (!(Taken & 1 << Floor)) Sweet(Floor);
		Room->SetVisibility(false, true);
		return;
	}
	Ball = Stand(ArcDistillerie::Ball, TEXT("distillerie_boulet"));
	Jumps = Hook(Room, SpotAt(ArcDistillerie::Hostage), ArcDistillerie::Hostage.Yaw);
	Hostage = Prop(this, Jumps, SorcererModel);
	if (Hostage) // un personnage : contour épais, sans hachures (UArcModel::Build ne le fait que pour les combattants)
	{
		Hostage->BodyMID->SetScalarParameterValue(TEXT("Perso"), 1.f);
		Hostage->WeaponMID->SetScalarParameterValue(TEXT("Perso"), 1.f);
	}
	Room->SetVisibility(false, true);
}

void AArcDistillerie::Sweet(int32 I, const FVector* From)
{
	if (Taken & 1 << I) return;
	Sweets[I] = AArcBonbon::Spawn(GetWorld(), GetActorTransform().TransformPosition(SpotAt(ArcDistillerie::Sweet[I])), From);
}

void AArcDistillerie::EndPlay(const EEndPlayReason::Type Reason)
{
	for (const TWeakObjectPtr<AArcBonbon>& B : Sweets) if (B.IsValid()) B->Destroy();
	if (Friend.IsValid()) Friend->Destroy();
	Super::EndPlay(Reason);
}

bool AArcDistillerie::Holds(const FVector& P) const
{
	const FVector L = GetActorTransform().InverseTransformPosition(P);
	return ArcDistillerie::Inside(float(L.X), float(L.Y));
}

void AArcDistillerie::Free()
{
	if (bFree) return;
	bFree = true;
	Since = 0.f;
	const FVector At = GetActorTransform().TransformPosition(SpotAt(ArcDistillerie::Hostage, 60.f));
	if (Ball) Ball->SetVisibility(false, true);
	if (AArcGameState* G = GetWorld()->GetGameState<AArcGameState>()) G->MulticastBurst(At, 90.f, FLinearColor(0.6f, 0.65f, 0.75f));
	if (!ArcSound::Cue(this, TEXT("sorcier_libre"), At)) ArcSound::Play(this, EArcSfx::Anvil, At, 0.6f, 1.4f);
	Sweet(ArcDistillerie::Floor, &At);
}

void AArcDistillerie::PoseHostage(float Dt)
{
	if (!Hostage) return;
	FArcPose P;
	P.Face = bFree ? EArcFace::Content : EArcFace::Peur;
	Hostage->Animate(Dt, P);
	if (bFree)
	{
		// les deux bras en l'air
		const float Wave = 14.f * FMath::Sin(Since * 14.5f);
		Hostage->Pose(TEXT("bras_d"), FRotator(145.f + Wave, 0.f, 0.f));
		Hostage->Pose(TEXT("bras_g"), FRotator(145.f - Wave, 0.f, 0.f));
		return;
	}
	float Pitch, Yaw;
	ArcDistillerie::Stir(Age, Pitch, Yaw);
	Hostage->Pose(TEXT("bras_d"), FRotator(Pitch, Yaw, 0.f));
	// un coup d'œil inquiet vers la salle, puis de nouveau vers le chaudron
	Hostage->Pose(TEXT("tete"), FRotator(10.f, FMath::Sin(Age * 0.9f) > 0.55f ? 26.f : -16.f, 0.f));
}

void AArcDistillerie::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	for (int32 i = 0; i < ArcDistillerie::Sweets; ++i) if (Sweets[i].IsValid() && Sweets[i]->IsEaten()) Taken |= 1 << i;

	// ----- La façade est à UArcOuest, comme celle des autres bâtiments : ce qui bouge dedans la suit -----
	const UArcOuest* West = UArcOuest::Get(GetWorld());
	const bool bIn = West && West->IsInside(House), bDown = West && West->IsFlat(House);
	if (bIn != bOpen)
	{
		bOpen = bIn;
		Room->SetVisibility(bIn, true);
		if (bFree && Ball) Ball->SetVisibility(false, true);
	}
	if (bDown != bFlat)
	{
		// rien ne dépasse du toit posé par terre
		bFlat = bDown;
		for (const TWeakObjectPtr<AArcBonbon>& B : Sweets) if (B.IsValid()) B->SetActorHiddenInGame(bFlat);
	}
	for (int32 i = 0; i < Clouds.Num(); ++i)
	{
		const ArcDistillerie::FPuff P = ArcDistillerie::Puff(i, Age);
		Clouds[i]->SetRelativeLocation(FVector(P.U, P.V, P.Z));
		Clouds[i]->SetRelativeScale3D(FVector(FMath::Max(0.01f, bOpen || bFlat ? 0.f : P.Size)));
	}

	// ----- Dedans : comme les autres modèles, vingt poses par seconde -----
	PoseWait -= DeltaSeconds;
	if (PoseWait > 0.f) return;
	const float Step = 0.05f;
	PoseWait = Step;
	if (bOpen)
	{
		if (Cauldron)
		{
			Cauldron->Flicker(Age);
			Cauldron->Pose(TEXT("liquide"), FRotator(0.f, Age * 70.f, 0.f));
			// la louche ne tourne plus quand il est libre
			if (!bFree) Cauldron->Pose(TEXT("louche"), FRotator(6.f * FMath::Sin(Age * 2.6f), 0.f, 6.f * FMath::Cos(Age * 2.6f)));
		}
		if (Press && !bFree) Press->Pose(TEXT("roue"), FRotator(Age * 60.f, 0.f, 0.f));
		if (Still) Still->SetRelativeScale3D(FVector(1.f, 1.f, 1.f + 0.012f * FMath::Sin(Age * 7.f)));
	}
	if (bFree && Hostage)
	{
		Since += Step;
		Jumps->SetRelativeLocation(SpotAt(ArcDistillerie::Hostage, ArcDistillerie::Hop(Since)));
		if (Since >= ArcDistillerie::Joy)
		{
			// à partir d'ici, c'est quelqu'un à qui parler
			Hostage->Clear();
			Hostage = nullptr;
			Friend = AArcHabitant::Spawn(GetWorld(), SorcererId, SorcererModel, GetActorTransform().TransformPosition(SpotAt(ArcDistillerie::Hostage)), GetActorRotation().Yaw + ArcDistillerie::Hostage.Yaw);
			return;
		}
	}
	PoseHostage(Step);
}
