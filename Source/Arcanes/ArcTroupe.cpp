#include "ArcTroupe.h"
#include "ArcArena.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMapCore.h"
#include "ArcModel.h"
#include "ArcSound.h"
#include "ArcTroupeCore.h"
#include "ArcTypes.h"
#include "ArcVillageCore.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr float TroupeFps = 12.f; // le même pas que le stop motion des autres personnages

	void PosePart(UArcModel& M, const ArcTroupe::FPart& P)
	{
		M.Pose(ANSI_TO_TCHAR(P.Name), FRotator(P.Pitch, P.Yaw, P.Roll), FVector(P.F, P.S, P.U));
	}
}

UArcTroupe::UArcTroupe()
{
	PrimaryComponentTick.bCanEverTick = true;
}

USceneComponent* UArcTroupe::Hook(USceneComponent* Under, const FVector& At, float Yaw)
{
	USceneComponent* H = NewObject<USceneComponent>(GetOwner());
	H->SetMobility(EComponentMobility::Movable);
	H->SetupAttachment(Under);
	H->SetRelativeLocationAndRotation(At, FRotator(0.f, Yaw, 0.f));
	H->RegisterComponent();
	return H;
}

void UArcTroupe::Hold(UArcModel& Body, const TCHAR* Hand, const TCHAR* Model, const FVector& At)
{
	USceneComponent* Under = Body.Piece(Hand);
	UArcModel* M = Under ? UArcModel::Build(GetOwner(), Under, Model) : nullptr;
	if (!M) return;
	Arc::SetColor(M->BodyMID, FLinearColor::White, 0.f);
	M->SetRelativeLocationAndRotation(At, FRotator::ZeroRotator); // déjà dans le repère du personnage
}

void UArcTroupe::Build(AActor* Arena)
{
	if (!Arena || Arena->GetNetMode() == NM_DedicatedServer) return;
	UArcTroupe* T = NewObject<UArcTroupe>(Arena);
	T->RegisterComponent();
	USceneComponent* Root = Arena->GetRootComponent(); // accrochés droit à l'arène : elle les range avec leur salle
	const ArcMap::FMap& M = AArcArena::Plan();
	for (int32 i = 0; i < int32(M.Cast.size()); ++i)
	{
		const ArcMap::FActor& A = M.Cast[i];
		USceneComponent* H = T->Hook(Root, FVector(A.P.X, A.P.Y, A.Z), A.Yaw);
		UArcModel* B = UArcModel::Build(Arena, H, ANSI_TO_TCHAR(A.Model));
		if (!B) // pas encore importé : la place reste vide
		{
			H->DestroyComponent();
			continue;
		}
		for (UMaterialInstanceDynamic* MID : { B->BodyMID.Get(), B->WeaponMID.Get() })
		{
			Arc::SetColor(MID, FLinearColor::White, 0.f);
			MID->SetScalarParameterValue(TEXT("Perso"), 1.f);
		}
		using ArcMap::EAct;
		if (A.Act == EAct::Boit || A.Act == EAct::Soul) T->Hold(*B, TEXT("bras_g"), TEXT("western_chope"), FVector(25.f, 18.f, -26.f));
		if (A.Act == EAct::Joue) T->Hold(*B, TEXT("bras_g"), TEXT("western_cartes"), FVector(25.f, 18.f, -22.f));
		if (A.Act == EAct::Sac) T->Hold(*B, TEXT("bras_g"), TEXT("western_sac_butin"), FVector(12.f, 24.f, -34.f));
		// au saloon, les armes sont restées à l'entrée ; ailleurs, on ne la garde pas en main pour dormir ni pour remplir un sac
		const bool bFree = A.Room == ArcVillage::Saloon || A.Act == EAct::Dort || A.Act == EAct::Sac;
		if (UStaticMeshComponent* Gun = bFree ? B->Piece(TEXT("arme")) : nullptr) Gun->SetVisibility(false, true); // pas SetHiddenInGame : ShowRoom le remettrait
		FPlayer P;
		P.Cast = i;
		P.bFree = bFree;
		P.Phase = FMath::Frac(i * 0.618f) * 9.f;
		P.Late = 0.04f + 0.4f * FMath::Frac(i * 0.377f);
		T->Players.Add(P);
		T->Hooks.Add(H);
		T->Models.Add(B);
	}
	// à la banque, le coffre déjà vidé : la porte bâille, son volant pend
	if (UArcModel* Safe = UArcModel::Build(Arena, T->Hook(Root, FVector(M.Emptied.X, M.Emptied.Y, 0.f), M.Emptied.Yaw), TEXT("train_coffre_fort"), 1.3f))
	{
		Arc::SetColor(Safe->BodyMID, FLinearColor::White, 0.f);
		Safe->Pose(TEXT("porte"), FRotator(0.f, -112.f, 4.f));
		Safe->Pose(TEXT("volant"), FRotator(0.f, 0.f, 140.f));
	}
}

void UArcTroupe::Chatter(const AArcGameState& GS, float Dt)
{
	// le brouhaha : des bouts de phrases, chacune à une hauteur différente ; il s'arrête net dès qu'on nous a vus
	const auto SayFrom = [this](const FPlayer& P, const TCHAR* Mine, const TCHAR* Else, float Volume, float Pitch)
	{
		const FVector At = Hooks[int32(&P - Players.GetData())]->GetComponentLocation() + FVector(0.f, 0.f, 120.f);
		if (!ArcSound::Cue(this, Mine, At, Volume, Pitch) && Else) ArcSound::Cue(this, Else, At, Volume, Pitch);
	};
	NextWord -= Dt;
	NextSnore -= Dt;
	TArray<const FPlayer*> Talkers;
	for (const FPlayer& P : Players)
	{
		const ArcMap::FActor& A = AArcArena::Plan().Cast[P.Cast];
		if (A.Room != GS.Room || !P.bShown) continue;
		if (A.Act == ArcMap::EAct::Dort)
		{
			if (NextSnore <= 0.f) { NextSnore = 4.2f; SayFrom(P, TEXT("bandit_ronfle"), nullptr, 0.8f, 1.f); }
			continue;
		}
		if (GS.Room == ArcVillage::Saloon || A.Act == ArcMap::EAct::Rit) Talkers.Add(&P);
	}
	if (Seen >= 0.f || NextWord > 0.f || Talkers.Num() == 0) return;
	const bool bBar = GS.Room == ArcVillage::Saloon;
	NextWord = bBar ? FMath::FRandRange(0.12f, 0.34f) : FMath::FRandRange(0.7f, 1.5f);
	const FPlayer& P = *Talkers[FMath::RandRange(0, Talkers.Num() - 1)];
	const bool bLaugh = !bBar || FMath::FRand() < 0.2f;
	SayFrom(P, bLaugh ? TEXT("bandit_rire") : TEXT("saloon_voix"), bLaugh ? nullptr : TEXT("bandit_parole"), bBar ? 0.55f : 0.8f, 0.8f + 0.55f * FMath::Frac(P.Cast * 0.618f));
}

void UArcTroupe::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const AArcGameState* GS = GetWorld()->GetGameState<AArcGameState>();
	if (!GS || GS->Room == ArcVillage::Street) return;
	Time += DeltaTime;
	const bool bFight = GS->Phase == EArcPhase::Fight, bDone = (GS->VillageDone & (1 << GS->Room)) != 0;
	const bool bSeen = GS->VillageScene == ArcVillage::SceneStare || bFight;
	Seen = !bSeen ? -1.f : Seen < 0.f ? 0.f : Seen + DeltaTime;
	if (!bDone) Chatter(*GS, DeltaTime);
	const std::vector<ArcMap::FActor>& Folk = AArcArena::Plan().Cast;
	const bool bJump = GS->Room == ArcVillage::Sheriff || GS->Room == ArcVillage::Bank; // pris la main dans le sac
	for (int32 i = 0; i < Players.Num(); ++i)
	{
		FPlayer& P = Players[i];
		if (P.Cast >= int32(Folk.size())) continue;
		const ArcMap::FActor& A = Folk[P.Cast];
		if (A.Room != GS->Room) continue;
		USceneComponent* H = Hooks[i];
		const bool bShow = A.Foe < 0 || (!bDone && (GS->VillageRisen & (1 << P.Cast)) == 0);
		if (bShow != P.bShown)
		{
			P.bShown = bShow;
			H->SetVisibility(bShow, true);
			if (UStaticMeshComponent* Gun = bShow && P.bFree ? Models[i]->Piece(TEXT("arme")) : nullptr) Gun->SetVisibility(false, true);
		}
		if (!bShow) continue;

		const FVector At = H->GetComponentLocation();
		const AArcHero* Near = nullptr;
		double Best = 1e9;
		for (TActorIterator<AArcHero> It(GetWorld()); It; ++It)
		{
			const double D = It->IsDead() ? 1e9 : FVector::Dist2D(It->GetActorLocation(), At);
			if (D < Best) { Best = D; Near = *It; }
		}
		if (Near) P.Gaze = FMath::FInterpTo(P.Gaze, float(FMath::FindDeltaAngleDegrees(double(A.Yaw), (Near->GetActorLocation() - At).Rotation().Yaw)), DeltaTime, 7.f);
		P.Stare = FMath::FInterpConstantTo(P.Stare, Seen > P.Late && !bDone ? 1.f : 0.f, DeltaTime, 4.5f);

		ArcTroupe::FSense Me;
		Me.Stare = P.Stare;
		Me.Gaze = P.Gaze;
		Me.Shock = bJump && Seen > P.Late ? Seen - P.Late : -1.f;
		Me.bCheer = bFight && !bJump;
		// les gestes avancent par images, comme ceux de tout le monde
		const ArcTroupe::FShow S = ArcTroupe::Show(A.Act, FMath::FloorToFloat((Time + P.Phase) * TroupeFps) / TroupeFps, A.Z > 0.f, Me);
		H->SetRelativeLocationAndRotation(FVector(A.P.X, A.P.Y, A.Z + S.Up), FRotator(0.f, A.Yaw + S.Turn, 0.f));
		UArcModel& B = *Models[i];
		FArcPose Pose;
		Pose.Face = EArcFace(S.Face);
		B.Animate(DeltaTime, Pose);
		for (const ArcTroupe::FPart* Part : { &S.Body, &S.Head, &S.Left, &S.Right, &S.Hat, &S.FootL, &S.FootR }) PosePart(B, *Part);
	}
}
