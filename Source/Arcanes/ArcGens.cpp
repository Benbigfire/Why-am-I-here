#include "ArcGens.h"
#include "ArcArena.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMapCore.h"
#include "ArcModel.h"
#include "ArcTrainCore.h"
#include "ArcTypes.h"
#include "ArcVillage.h"
#include "ArcVillageCore.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr float SeeReach = 2600.f;   // plus loin, personne ne le voit bouger
	constexpr float GreetReach = 1100.f; // il suit des yeux un héros à cette distance
	constexpr float WaveTime = 1.8f, WaveEvery = 7.f;
	constexpr float WalkSpeed = 120.f;
}

UArcGens::UArcGens()
{
	PrimaryComponentTick.bCanEverTick = true;
}

UArcGens* UArcGens::Start(AActor* Arena)
{
	if (!Arena || Arena->GetNetMode() == NM_DedicatedServer) return nullptr;
	UArcGens* G = NewObject<UArcGens>(Arena);
	G->RegisterComponent();
	return G;
}

void UArcGens::Add(const TCHAR* Model, USceneComponent* Under, const FWho& Who)
{
	USceneComponent* H = NewObject<USceneComponent>(GetOwner());
	H->SetMobility(EComponentMobility::Movable);
	H->SetupAttachment(Under);
	H->SetRelativeLocationAndRotation(Who.Home, FRotator(0.f, Who.Yaw, 0.f));
	H->RegisterComponent();
	UArcModel* M = UArcModel::Build(GetOwner(), H, Model);
	if (!M) // pas encore importé : la place reste vide
	{
		H->DestroyComponent();
		return;
	}
	for (UMaterialInstanceDynamic* MID : { M->BodyMID.Get(), M->WeaponMID.Get() })
	{
		Arc::SetColor(MID, FLinearColor::White, 0.f);
		MID->SetScalarParameterValue(TEXT("Perso"), 1.f); // le même trait épais que les héros et les ennemis
	}
	People.Add(Who);
	People.Last().Wave = WaveTime + FMath::FRandRange(0.f, WaveEvery - WaveTime); // jamais tous ensemble
	Hooks.Add(H);
	Models.Add(M);
}

void UArcGens::Village(AActor* Arena)
{
	UArcGens* G = Start(Arena);
	if (!G) return;
	G->BuildGates();
	for (const ArcMap::FGuest& F : AArcArena::Plan().Guests)
	{
		FWho W;
		const float Step = F.bLow ? ArcMap::GuestStep : 0.f;
		W.Home = FVector(F.P.X, F.P.Y, Step);
		W.Out = FVector(F.Out.X, F.Out.Y, Step);
		W.Yaw = F.Yaw;
		W.Room = F.Room;
		W.bLow = F.bLow;
		W.Cell = F.Cell;
		// accroché droit à l'arène : elle le range avec sa salle et le cache avec elle
		G->Add(UTF8_TO_TCHAR(F.Model), Arena->GetRootComponent(), W);
	}
}

void UArcGens::BuildGates()
{
	for (int32 k = 0; k < ArcVillage::Cells; ++k)
	{
		// la grille du modèle part de sa charnière vers -X : fermée, elle barre le passage le long de Y
		USceneComponent* H = NewObject<USceneComponent>(GetOwner());
		H->SetMobility(EComponentMobility::Movable);
		H->SetupAttachment(GetOwner()->GetRootComponent());
		H->SetRelativeLocationAndRotation(UArcVillage::CellSpot(k) + FVector(0.f, 62.f, 0.f), FRotator(0.f, 90.f, 0.f));
		H->RegisterComponent();
		if (UArcModel* M = UArcModel::Build(GetOwner(), H, TEXT("western_grille")))
		{
			Arc::SetColor(M->BodyMID, FLinearColor::White, 0.f);
			M->SetRelativeRotation(FRotator::ZeroRotator); // sans le quart de tour des personnages
		}
		Gates.Add(H);
		GateOpen.Add(0.f);
	}
}

void UArcGens::MoveGates(const AArcGameState& GS, float Dt)
{
	for (int32 k = 0; k < Gates.Num(); ++k)
	{
		const float Goal = (GS.VillageFree & (1 << k)) != 0 ? 1.f : 0.f;
		if (GateOpen[k] == Goal) continue;
		GateOpen[k] = FMath::FInterpConstantTo(GateOpen[k], Goal, Dt, 1.6f);
		const float K = GateOpen[k], Rebound = 8.f * FMath::Sin(PI * FMath::Clamp((K - 0.75f) * 4.f, 0.f, 1.f)); // elle va un peu trop loin, puis revient
		Gates[k]->SetRelativeRotation(FRotator(0.f, 90.f - 100.f * FMath::SmoothStep(0.f, 0.85f, K) - Rebound, 0.f));
	}
}

void UArcGens::Coach(AActor* Arena, USceneComponent* Berth, float BerthY)
{
	UArcGens* G = Berth ? Start(Arena) : nullptr;
	if (!G) return;
	// sur le côté de leur fenêtre, pour laisser passer les bandits qui vont de leur rideau à l'appui
	struct FSeat { const TCHAR* Model; int32 Window; float Beside; };
	const FSeat Seats[] = { { TEXT("citoyenne_poule"), 0, -76.f }, { TEXT("citoyen_dandy"), 1, -76.f }, { TEXT("citoyen_mineur"), 3, -76.f } };
	for (const FSeat& S : Seats)
	{
		FWho W;
		W.Home = W.Out = FVector(-300.f, ArcTrain::WindowY(S.Window) + S.Beside - BerthY, 0.f);
		G->Add(S.Model, Berth, W);
	}
}

void UArcGens::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Time += DeltaTime;
	const AArcGameState* GS = GetWorld()->GetGameState<AArcGameState>();
	if (!GS) return;
	MoveGates(*GS, DeltaTime);
	for (int32 i = 0; i < People.Num(); ++i)
	{
		FWho& W = People[i];
		USceneComponent* H = Hooks[i];
		if (W.Room >= 0 && GS->Room != W.Room) continue;
		const FVector At = H->GetComponentLocation();
		const AArcHero* Near = nullptr;
		double Best = SeeReach;
		for (TActorIterator<AArcHero> It(GetWorld()); It; ++It)
		{
			const double D = It->IsDead() ? SeeReach : FVector::Dist2D(It->GetActorLocation(), At);
			if (D < Best) { Best = D; Near = *It; }
		}
		if (!Near) continue;

		const bool bDanger = W.Room >= 0 ? (GS->VillageDone & (1 << W.Room)) == 0 : GS->Phase == EArcPhase::Fight && !GS->TrainOrder.bStation;
		// au saloon, avant la bagarre, le barman et la chanteuse n'ont pas encore peur : eux aussi nous regardent, sans un geste
		const bool bCalm = W.Room == ArcVillage::Saloon && GS->VillageScene != ArcVillage::SceneNone;
		if (bCalm) { W.Fear = 0.f; W.Wave = WaveTime; }
		else W.Fear = FMath::FInterpConstantTo(W.Fear, bDanger ? 1.f : 0.f, DeltaTime, bDanger ? 4.f : 1.2f);

		FArcPose P;
		P.Face = W.Fear > 0.5f ? EArcFace::Peur : EArcFace::Content;
		// il sort quand tout est calme, et une fois sa cellule ouverte ; il ne recule pas si l'on se bat encore ailleurs
		const double Path = FVector::Dist2D(W.Home, W.Out);
		if (Path > 1.0 && W.Fear <= 0.f && (W.Cell < 0 || (GateOpen.IsValidIndex(W.Cell) && GateOpen[W.Cell] >= 0.8f)) && W.Way < 1.f)
		{
			W.Way = FMath::Min(1.f, W.Way + DeltaTime * WalkSpeed / float(Path));
			P.Speed = WalkSpeed;
		}
		const float Low = W.bLow ? ArcMap::GuestDuck * FMath::SmoothStep(0.f, 1.f, W.Fear) : 0.f; // ses jambes passent sous le plancher, derrière le meuble
		H->SetRelativeLocation(FMath::Lerp(W.Home, W.Out, double(W.Way)) - FVector(0.0, 0.0, Low));

		// il suit le héros des yeux sans jamais tourner le dos à la caméra
		float Turn = 0.f;
		if (P.Speed <= 0.f && Best < GreetReach)
		{
			const double To = (Near->GetActorLocation() - At).Rotation().Yaw;
			Turn = FMath::Clamp(float(FMath::FindDeltaAngleDegrees(double(W.Yaw), To)), -55.f, 55.f);
		}
		H->SetRelativeRotation(FMath::RInterpTo(H->GetRelativeRotation(), FRotator(0.f, W.Yaw + Turn, 0.f), DeltaTime, 5.f));

		UArcModel* M = Models[i];
		M->Animate(DeltaTime, P);
		if (W.Fear > 0.f)
		{
			// les bras sur la tête, tout le corps qui tremble
			const float F = W.Fear, Shake = FMath::Sin(Time * 34.f + i * 2.f) * F;
			M->Pose(TEXT("bras_g"), FRotator(138.f * F, 0.f, 16.f * F + 3.f * Shake));
			if (!W.bLow) M->Pose(TEXT("corps"), FRotator(-9.f * F, 0.f, 1.6f * Shake), FVector::ZeroVector, FVector(1.f + 0.05f * F, 1.f + 0.05f * F, 1.f - 0.1f * F));
			M->Pose(TEXT("tete"), FRotator(-4.f * F, 5.f * FMath::Sin(Time * 2.3f + i) * F, 2.5f * Shake));
			W.Wave = FMath::Max(W.Wave, WaveTime);
			continue;
		}
		W.Wave += DeltaTime;
		if (W.Wave > WaveEvery) W.Wave = Best < GreetReach && P.Speed <= 0.f ? 0.f : WaveEvery;
		if (W.Wave < WaveTime)
		{
			const float K = FMath::SmoothStep(0.f, 0.25f, W.Wave) * (1.f - FMath::SmoothStep(WaveTime - 0.3f, WaveTime, W.Wave));
			M->Pose(TEXT("bras_g"), FRotator(150.f * K, 0.f, K * (-22.f + 20.f * FMath::Sin(W.Wave * 13.f))));
		}
	}
}
