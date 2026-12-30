// Ce que l'entremonde demande à la pâte et à la table de fabrication.
// Les cinq boules sont à nous, pas celles du sac : pour la première arme, la table fournit la pâte (cinq boules aussi, ArcTableEcran.cpp).
#include "ArcEntremonde.h"
#include "ArcForge.h"
#include "ArcHero.h"
#include "ArcModel.h"
#include "ArcPlayerController.h"
#include "ArcSound.h"
#include "ArcTable.h"
#include "ArcTypes.h"
#include "Components/StaticMeshComponent.h"

namespace ArcEntreAtelier
{
	using namespace ArcEntremonde;
	static FLinearColor Paste(int32 I) { const FRgb P = ClayColor(PickColor(I)); return FLinearColor(FColor(P.R, P.G, P.B)); }
	constexpr float TableNear = 175.f;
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
		if (Size > 0.66f) { ++Picked; if (!ArcSound::Cue2D(this, TEXT("entre_boule"))) ArcSound::Play2D(this, EArcSfx::Drip, 0.8f, 0.9f + 0.12f * Picked); } // un peu plus aigu à chaque boule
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
	for (const TObjectPtr<UStaticMeshComponent>& P : Picks) if (P) P->DestroyComponent();
	Picks.Reset();
	const FVector At(TablePlace.X, TablePlace.Y, 0.f);
	const bool bClear = FVector::Dist2D(Hero->GetActorLocation(), At) > 160.f; // s'il est juste là, elle n'arrête personne
	Bench = AArcEtabli::Spawn(GetWorld(), At, 180.f, bClear);
	if (Bench) Bench->Mode = EArcTableMode::First;
	GrowTable();
	Owned = Hero->GetForge()->Num();
}

/** La table sort doucement du sol, au lieu d'apparaître d'un coup. */
void AArcEntremonde::GrowTable()
{
	using namespace ArcEntreAtelier;
	const float Big = FMath::Max(0.02f, Smooth(0.f, 0.75f, Time));
	if (Bench && Bench->GetActorScale3D().X != Big) Bench->SetActorScale3D(FVector(Big));
}

bool AArcEntremonde::MakeWeapon(float)
{
	using namespace ArcEntreAtelier;
	UArcForge* Forge = Hero->GetForge();
	if (Forge->Num() > Owned) return true;
	if (Time < 0.8f || FVector::Dist2D(Hero->GetActorLocation(), FVector(TablePlace.X, TablePlace.Y, 0.f)) > TableNear) return false;
	// revenu ici par le menu Debug avec déjà six armes : la table n'en prendrait pas une de plus
	if (Forge->Num() >= UArcForge::Most) { Forge->Equip(0); return true; }
	// elle s'ouvre d'elle-même : il ne connaît pas encore le bouton. Le jeu attend, et reprend quand l'arme est pressée
	if (UArcTable* T = UArcTable::Get(this)) T->Open(Cast<AArcPlayerController>(Hero->GetController()), EArcTableMode::First);
	return false;
}

void AArcEntremonde::ClearTable()
{
	using namespace ArcEntreAtelier;
	for (const TObjectPtr<UStaticMeshComponent>& P : Picks) if (P) P->DestroyComponent();
	Picks.Reset();
	if (Bench) Bench->Destroy();
	Bench = nullptr;
}
