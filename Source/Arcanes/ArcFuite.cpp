#include "ArcFuite.h"
#include "ArcArena.h"
#include "ArcCine.h"
#include "ArcGameState.h"
#include "ArcHUD.h"
#include "ArcModel.h"
#include "ArcPassantCore.h"
#include "ArcPlayerController.h"
#include "ArcSound.h"
#include "ArcTypes.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr float FuiteFps = 12.f; // le même pas que le stop motion des autres personnages

	float SizeOf(const char* Model)
	{
		for (const ArcPassant::FKind& K : ArcPassant::Bank) if (FCStringAnsi::Strcmp(K.Model, Model) == 0) return K.Size;
		return 1.f;
	}
}

UArcFuite::UArcFuite()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UArcFuite::Build(AActor* Arena)
{
	if (!Arena || Arena->GetNetMode() == NM_DedicatedServer) return;
	UArcFuite* F = NewObject<UArcFuite>(Arena);
	F->RegisterComponent();
	F->Runners = ArcFuite::Plan(AArcArena::Plan());
	for (const ArcFuite::FRunner& R : F->Runners)
	{
		USceneComponent* H = NewObject<USceneComponent>(Arena);
		H->SetMobility(EComponentMobility::Movable);
		H->SetupAttachment(Arena->GetRootComponent());
		H->SetRelativeLocation(FVector(ArcVillage::South + 420.f, 0.f, 0.f)); // dans la rue : l'arène le range avec elle
		H->RegisterComponent();
		UArcModel* B = UArcModel::Build(Arena, H, UTF8_TO_TCHAR(R.Model), SizeOf(R.Model));
		if (B) for (UMaterialInstanceDynamic* MID : { B->BodyMID.Get(), B->WeaponMID.Get() })
		{
			Arc::SetColor(MID, FLinearColor::White, 0.f);
			if (MID) MID->SetScalarParameterValue(TEXT("Perso"), 1.f);
		}
		H->SetVisibility(false, true);
		F->Hooks.Add(H);
		F->Models.Add(B);
		F->Shown.Add(false);
	}
}

void UArcFuite::Shout(const FVector& At)
{
	bCried = true;
	ArcSound::Cue(this, TEXT("village_revenus"), At, 1.f);
	if (AArcCine::IsPlaying(GetWorld())) return; // la cinématique affiche la phrase
	// passée, ou déjà finie : la phrase s'affiche au-dessus de lui
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const AArcPlayerController* PC = Cast<AArcPlayerController>(It->Get());
		if (!PC || !PC->IsLocalController()) continue;
		if (AArcHUD* Screen = PC->GetSharedHUD()) Screen->AddWorldText(At + FVector(0.f, 0.f, 90.f), UTF8_TO_TCHAR(ArcFuite::Cry), FLinearColor(1.f, 0.9f, 0.7f), true);
		break; // un écran partagé ne l'affiche qu'une fois
	}
}

void UArcFuite::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const AArcGameState* GS = GetWorld()->GetGameState<AArcGameState>();
	if (!GS || GS->Room != ArcVillage::Street || GS->VillageFlee <= 0.0) return;
	const float T = float(Arc::Now(this) - GS->VillageFlee), Step = FMath::FloorToFloat(T * FuiteFps) / FuiteFps;
	NextScream -= DeltaTime;
	bool bAny = false;
	for (int32 i = 0; i < Hooks.Num(); ++i)
	{
		const ArcFuite::FRunner& R = Runners[size_t(i)];
		const ArcFuite::FWhere W = ArcFuite::Where(R, T);
		USceneComponent* H = Hooks[i];
		const FVector At(W.P.X, W.P.Y, 120.f);
		if (W.bShown != Shown[i])
		{
			Shown[i] = W.bShown;
			H->SetVisibility(W.bShown, true);
			// il s'est enfermé chez lui : la porte claque
			if (!W.bShown && R.Door > 0) ArcSound::Play(this, EArcSfx::Thump, At, 0.5f, 0.8f);
		}
		if (!W.bShown) continue;
		bAny = true;
		if (R.bCries && !bCried && W.Stop >= ArcFuite::CrySay) Shout(At);
		else if (!R.bCries && W.Run > 0.f && NextScream <= 0.f && FMath::FRand() < 0.35f)
		{
			NextScream = FMath::FRandRange(0.35f, 0.9f);
			ArcSound::Cue(this, TEXT("village_panique"), At, 0.7f, 0.85f + 0.4f * FMath::Frac(i * 0.618f));
		}
		const ArcTroupe::FShow S = ArcFuite::Show(R, W, Step);
		H->SetRelativeLocationAndRotation(FVector(W.P.X, W.P.Y, S.Up), FRotator(0.f, W.Yaw + S.Turn, 0.f));
		UArcModel* B = Models[i];
		if (!B) continue;
		FArcPose Pose;
		Pose.Face = EArcFace(S.Face);
		B->Animate(DeltaTime, Pose);
		for (const ArcTroupe::FPart* Part : { &S.Body, &S.Head, &S.Left, &S.Right, &S.Hat, &S.FootL, &S.FootR })
			B->Pose(ANSI_TO_TCHAR(Part->Name), FRotator(Part->Pitch, Part->Yaw, Part->Roll), FVector(Part->F, Part->S, Part->U));
	}
	if (!bAny && T > 0.f) SetComponentTickEnabled(false); // la rue est vide : plus rien à faire dans ce village
}
