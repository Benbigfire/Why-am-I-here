// Ce que l'entremonde demande à la pâte et à la table de fabrication. PROVISOIRE : tant que le sac de pâte (AArcPate, UArcSac) et la table
// (AArcEtabli, UArcTable, UArcForge) ne sont pas dans la même version du jeu, cinq boules à nous et un établi simple en tiennent lieu,
// et l'arme qui se forme est celle de la classe. Seul ce fichier change quand ils arrivent :
//   PlaceClay   : AArcPate::Drop(monde, place, couleur, nombre) à la place des boules ; TakeClay : ce que contient UArcSac::Of(Hero)
//   PlaceTable  : AArcEtabli::Spawn(monde, TablePlace, 180) puis Bench->Mode = EArcTableMode::First
//   MakeWeapon  : Hero->GetForge()->InHand() != INDEX_NONE
//   ClearTable  : détruire l'établi, et AArcPate::Clear(monde)
#include "ArcEntremonde.h"
#include "ArcHero.h"
#include "ArcModel.h"
#include "ArcSound.h"
#include "ArcTypes.h"
#include "Components/StaticMeshComponent.h"

namespace ArcEntreAtelier
{
	using namespace ArcEntremonde;
	static FLinearColor Paste(int32 I) { const FRgb P = ClayColor(PickColor(I)); return FLinearColor(FColor(P.R, P.G, P.B)); }
	constexpr float TableNear = 175.f;
	constexpr float FormTime = 1.8f;
}

void AArcEntremonde::PlaceClay()
{
	using namespace ArcEntreAtelier;
	Picked = 0;
	for (int32 i = 0; i < PickCount; ++i)
	{
		const FVec P = PickPlace(i);
		Picks.Add(Arc::AddPart(this, RootComponent, TEXT("Sphere"), FVector(P.X, P.Y, 34.f), FVector(0.68f), FRotator::ZeroRotator, Paste(i), 0.f));
	}
}

int32 AArcEntremonde::TakeClay(float DeltaSeconds)
{
	using namespace ArcEntreAtelier;
	const FVector Me = Hero->GetActorLocation();
	for (int32 i = 0; i < Picks.Num(); ++i)
	{
		UStaticMeshComponent* P = Picks[i];
		if (!P || !P->IsVisible()) continue;
		const FVector At = P->GetComponentLocation();
		const float Size = float(P->GetComponentScale().X);
		if (Size > 0.66f && FVector::Dist2D(At, Me) > PickReach) continue;
		if (Size > 0.66f) { ++Picked; ArcSound::Play2D(this, EArcSfx::Drip, 0.8f, 0.9f + 0.12f * Picked); } // un peu plus aigu à chaque boule
		// elle file vers lui en rapetissant
		P->SetWorldLocation(FMath::VInterpTo(At, Me, DeltaSeconds, 14.f));
		P->SetWorldScale3D(FVector(FMath::Max(0.f, Size - 2.4f * DeltaSeconds - 0.03f)));
		if (Size < 0.08f) P->SetVisibility(false);
	}
	return Picked;
}

void AArcEntremonde::PlaceTable()
{
	using namespace ArcEntreAtelier;
	Making = 0.f;
	const FVector At(TablePlace.X, TablePlace.Y, 0.f);
	const FLinearColor Wood(0.32f, 0.17f, 0.08f);
	Table.Add(Arc::AddPart(this, RootComponent, TEXT("Cube"), At + FVector(0, 0, 84), FVector(0.9f, 1.8f, 0.16f), FRotator::ZeroRotator, Wood, 0.f));
	for (int32 i = 0; i < 4; ++i) Table.Add(Arc::AddPart(this, RootComponent, TEXT("Cylinder"), At + FVector(i / 2 ? 32 : -32, i % 2 ? 74 : -74, 38), FVector(0.14f, 0.14f, 0.78f), FRotator::ZeroRotator, Wood * 0.7f, 0.f));
	for (int32 i = 0; i < PickCount; ++i) Table.Add(Arc::AddPart(this, RootComponent, TEXT("Sphere"), At + FVector(0, (i - 2) * 30.f, 104), FVector(0.24f), FRotator::ZeroRotator, Paste(i), 0.f));
	for (const TObjectPtr<UStaticMeshComponent>& P : Picks) if (P) P->DestroyComponent();
	Picks.Reset();
}

bool AArcEntremonde::MakeWeapon(float DeltaSeconds)
{
	using namespace ArcEntreAtelier;
	const FVector At(TablePlace.X, TablePlace.Y, 0.f);
	if (Making <= 0.f && FVector::Dist2D(Hero->GetActorLocation(), At) > TableNear) return false;
	if (Making <= 0.f) ArcSound::Play2D(this, EArcSfx::Whoosh, 0.5f, 1.3f);
	Making += DeltaSeconds;
	// les cinq boules tournent, se serrent, et vont dans sa main
	const float K = FMath::Clamp(Making / FormTime, 0.f, 1.f);
	const FVector Hand = Hero->GetActorLocation() + Hero->GetActorRotation().RotateVector(FVector(20.f, 62.f, -10.f));
	for (int32 i = 0; i < PickCount && Table.IsValidIndex(5 + i); ++i)
	{
		const float A = i * 1.2566f + Making * 7.f, D = 60.f * FMath::Sin(K * PI);
		const FVector From = At + FVector(0, (i - 2) * 30.f, 104.f + 60.f * FMath::Sin(K * PI));
		Table[5 + i]->SetWorldLocation(FMath::Lerp(From, Hand, K * K * K) + FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 0.f));
		Table[5 + i]->SetVisibility(K < 1.f);
	}
	return K >= 1.f;
}

void AArcEntremonde::ClearTable()
{
	using namespace ArcEntreAtelier;
	for (TArray<TObjectPtr<UStaticMeshComponent>>* All : { &Picks, &Table })
	{
		for (const TObjectPtr<UStaticMeshComponent>& P : *All) if (P) P->DestroyComponent();
		All->Reset();
	}
}
