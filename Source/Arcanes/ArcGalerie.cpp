#include "ArcGalerie.h"
#include "ArcPeintre.h"
#include "ArcArena.h"
#include "ArcModel.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

// =================================================================================================
// Le balcon et les toiles
// =================================================================================================

UArcGalerie::UArcGalerie()
{
	PrimaryComponentTick.bCanEverTick = true;
}

UArcGalerie* UArcGalerie::Build(AActor* Arena)
{
	if (!Arena || Arena->GetNetMode() == NM_DedicatedServer) return nullptr;
	UArcGalerie* G = NewObject<UArcGalerie>(Arena);
	G->SetupAttachment(Arena->GetRootComponent());
	G->RegisterComponent();
	auto Place = [G, Arena](const TCHAR* Model, const FTransform& At) -> UArcModel*
	{
		USceneComponent* Hook = NewObject<USceneComponent>(Arena);
		Hook->SetupAttachment(G);
		Hook->RegisterComponent();
		Hook->SetWorldLocationAndRotation(At.GetLocation(), At.GetRotation());
		return UArcModel::Build(Arena, Hook, Model);
	};
	const FTransform Balcony = AArcArena::BalconySpot();
	if (!Place(TEXT("balcon"), Balcony))
	{
		// modèle pas encore importé : un plancher et une rambarde
		const FVector At = Balcony.GetLocation(), Room = Balcony.GetRotation().GetForwardVector();
		Arc::AddPart(Arena, G, TEXT("Cube"), At + Room * 125.f - FVector(0, 0, 15), FVector(2.5f, 5.f, 0.3f), Balcony.Rotator(), FLinearColor(0.35f, 0.2f, 0.1f));
		Arc::AddPart(Arena, G, TEXT("Cube"), At + Room * 245.f + FVector(0, 0, 35), FVector(0.12f, 5.f, 0.12f), Balcony.Rotator(), FLinearColor(0.7f, 0.5f, 0.15f));
	}
	static const TCHAR* Names[] = { TEXT("toile_cavalier"), TEXT("toile_cri"), TEXT("toile_foule"), TEXT("toile_portrait") };
	for (int32 i = 0; i < 4; ++i)
	{
		const FTransform At = AArcArena::CanvasSpot(i);
		UArcModel* M = Place(Names[i], At);
		if (!M && i != 2) Arc::AddPart(Arena, G, TEXT("Cube"), At.GetLocation() + At.GetRotation().GetForwardVector() * 10.f + FVector(0, 0, 220), FVector(0.15f, 3.f, 4.f), At.Rotator(), FLinearColor(0.6f, 0.45f, 0.2f));
		G->Canvases.Add(M);
	}
	if (G->Canvases[2]) G->Canvases[2]->SetHiddenInGame(true, true);
	return G;
}

void UArcGalerie::Follow(AArcPeintre* P) { Painter = P; }

void UArcGalerie::Show(bool bOn)
{
	SetHiddenInGame(!bOn, true);
	if (bCrowdHidden && Canvases.IsValidIndex(2) && Canvases[2]) Canvases[2]->SetHiddenInGame(true, true); // la Foule attend son film
}

void UArcGalerie::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Time += DeltaTime;
	const AArcPeintre* P = Painter.Get();
	if (Canvases.IsValidIndex(2) && Canvases[2])
	{
		// la Foule est sur le mur de devant, dos à la caméra : elle cacherait les héros. On ne la voit que pendant son film.
		const bool bHide = !P || P->GetCanvas() != 2 || !AArcPeintreCine::IsPlaying(GetWorld());
		if (bHide != bCrowdHidden) Canvases[2]->SetHiddenInGame(bHide, true);
		bCrowdHidden = bHide;
	}
	if (!P) return; // combat fini : les toiles restent comme il les a laissées
	const EArcPeintreEtape Step = P->GetStep();
	const float Age = P->GetStepAge();
	for (int32 i = 0; i < Canvases.Num(); ++i)
	{
		// « milieu » : l'image en relief. Une fois l'ennemi sorti, il ne reste que la toile vide et sa silhouette.
		UStaticMeshComponent* Picture = Canvases[i] ? Canvases[i]->Piece(TEXT("milieu")) : nullptr;
		if (!Picture) continue;
		const bool bWaking = i == P->GetCanvas() && Step == EArcPeintreEtape::Reveil;
		const bool bFull = Step == EArcPeintreEtape::Arrivee || i > P->GetCanvas() || (bWaking && Age < ArcPeintreTemps::Sortie);
		if (Picture->IsVisible() != bFull) Picture->SetVisibility(bFull);
		if (!bFull) continue;
		FVector S = FVector::OneVector;
		if (bWaking && Age > ArcPeintreTemps::Touche)
		{
			// la peinture gonfle et tremble avant de céder
			const float K = (Age - ArcPeintreTemps::Touche) / (ArcPeintreTemps::Sortie - ArcPeintreTemps::Touche);
			const float Shake = 0.05f * K * FMath::Sin(Time * 55.f);
			S = FVector(1.f + 0.06f * K + Shake, 1.f + 3.5f * K * K, 1.f + 0.06f * K - Shake);
		}
		Picture->SetRelativeScale3D(S);
	}
}

// =================================================================================================
// La caméra
// =================================================================================================

TWeakObjectPtr<AArcPeintreCine> AArcPeintreCine::Active;

AArcPeintreCine::AArcPeintreCine()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork; // après le peintre et son jet
	bReplicates = false;
}

bool AArcPeintreCine::IsPlaying(const UWorld* W) { return Get(W) != nullptr; }

AArcPeintreCine* AArcPeintreCine::Get(const UWorld* W)
{
	return Active.IsValid() && Active->GetWorld() == W ? Active.Get() : nullptr;
}

void AArcPeintreCine::Start(AArcPeintre& P)
{
	UWorld* W = P.GetWorld();
	if (!W || Get(W)) return;
	AArcPeintreCine* C = W->SpawnActor<AArcPeintreCine>();
	if (!C) return;
	C->Painter = &P;
	C->Canvas = P.GetCanvas();
	C->Since = P.GetStepStart();
	C->Cam = W->SpawnActor<ACameraActor>();
	if (C->Cam) C->Cam->GetCameraComponent()->bConstrainAspectRatio = false;
	Active = C;
}

void AArcPeintreCine::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AArcPeintre* P = Painter.Get();
	const float T = P ? float(Arc::Now(this) - Since) : 0.f;
	// finie, ou le combat s'arrête : on rend la caméra
	if (!Cam || !P || P->GetStep() != EArcPeintreEtape::Reveil || T >= ArcPeintreTemps::Fin - 0.35f) { Destroy(); return; }

	const FTransform Balcony = AArcArena::BalconySpot(), Spot = AArcArena::CanvasSpot(Canvas);
	const FVector Room = Balcony.GetRotation().GetForwardVector(), Out = Spot.GetRotation().GetForwardVector();
	const FVector Picture = AArcPeintre::CanvasCenter(Canvas);
	const float Side = FMath::Sign(FVector::DotProduct(Picture - Balcony.GetLocation(), Balcony.GetRotation().GetRightVector()));
	FVector WantPos, WantLook;
	float Rate = 5.f;
	if (T < ArcPeintreTemps::Lance)
	{
		// le peintre arme son geste ; d'assez haut pour voir ses pieds par-dessus la rambarde
		WantLook = P->GetActorLocation();
		WantPos = WantLook + Room * (560.f - 90.f * T) + Balcony.GetRotation().GetRightVector() * Side * -170.f + FVector(0, 0, 230);
	}
	else if (T < ArcPeintreTemps::Touche)
	{
		// on suit la tête du jet
		const FVector Head = ArcPeint::JetAt(P->BrushTip(), Picture, ArcPeintreTemps::Touche - ArcPeintreTemps::Lance, T - ArcPeintreTemps::Lance);
		WantLook = Head;
		// de côté, depuis le milieu de la salle ; pour la toile sous le balcon, de face
		FVector From = FVector::CrossProduct((Picture - P->BrushTip()).GetSafeNormal2D(), FVector::UpVector);
		if (FVector::DotProduct(From, AArcArena::BossSpot() - (Picture + P->BrushTip()) * 0.5f) < 0.f) From = -From;
		if (FVector::Dist2D(Picture, P->BrushTip()) < 500.f) From = Room;
		WantPos = Head + From * 620.f + FVector(0, 0, 90);
		Rate = 7.f;
	}
	else
	{
		// on recule devant la toile : l'ennemi marche vers nous
		const float K = FMath::Clamp((T - ArcPeintreTemps::Touche) / 2.f, 0.f, 1.f);
		WantLook = Spot.GetLocation() + Out * 150.f * K + FVector(0, 0, FMath::Lerp(Picture.Z - Spot.GetLocation().Z, 140.f, K));
		WantPos = Spot.GetLocation() + Out * FMath::Lerp(760.f, 1000.f, K) + Spot.GetRotation().GetRightVector() * Side * -180.f + FVector(0, 0, FMath::Lerp(200.f, 290.f, K)); // assez bas pour voir sous le balcon
		Rate = 4.f;
	}
	Pos = bPlaced ? FMath::VInterpTo(Pos, WantPos, DeltaSeconds, Rate) : WantPos;
	Look = bPlaced ? FMath::VInterpTo(Look, WantLook, DeltaSeconds, Rate + 3.f) : WantLook;
	bPlaced = true;
	Cam->SetActorLocationAndRotation(Pos, (Look - Pos).Rotation());
	Cam->GetCameraComponent()->SetFieldOfView(52.f);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (PC && PC->IsLocalController() && PC->GetViewTarget() != Cam.Get()) PC->SetViewTarget(Cam);
	}
}

float AArcPeintreCine::GetLetterbox() const
{
	const float T = float(Arc::Now(this) - Since);
	return FMath::SmoothStep(0.f, 0.35f, T) * (1.f - FMath::SmoothStep(ArcPeintreTemps::Fin - 0.8f, ArcPeintreTemps::Fin - 0.4f, T));
}

FString AArcPeintreCine::GetTitle() const
{
	if (Arc::Now(this) - Since < ArcPeintreTemps::Sortie) return FString();
	static const TCHAR* Titles[] = { TEXT("« Le Cavalier », huile sur toile"), TEXT("« Le Cri », d'après Munch"), TEXT("« La Foule », beaucoup d'huile sur toile"), TEXT("« Moi », par moi") };
	return Titles[FMath::Clamp(Canvas, 0, 3)];
}

void AArcPeintreCine::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Active.Get() == this) Active.Reset();
	if (Reason == EEndPlayReason::Destroyed)
	{
		// à plusieurs sur le même canapé, la caméra commune reprend la main d'elle-même dès l'image suivante
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			if (PC && PC->IsLocalController() && PC->GetViewTarget() == Cam.Get() && PC->GetPawn()) PC->SetViewTargetWithBlend(PC->GetPawn(), 0.35f, VTBlend_Cubic);
		}
	}
	if (Cam) Cam->SetLifeSpan(0.6f); // le temps du fondu
	Super::EndPlay(Reason);
}
