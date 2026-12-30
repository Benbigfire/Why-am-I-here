#include "ArcRules.h"
#include "ArcArena.h"
#include "ArcCharacterBase.h"
#include "ArcTrainCore.h"
#include "ArcChocCore.h"
#include "ArcStatusComponent.h"
#include "ArcZone.h"
#include "ArcCasse.h"
#include "ArcLisible.h"
#include "ArcPerks.h"
#include "ArcAbilities.h"
#include "ArcWater.h"
#include "ArcElements.h"
#include "ArcGameState.h"
#include "EngineUtils.h"
#include "Engine/World.h"

namespace ArcRules
{
	AArcGameState* GS(const UObject* Ctx)
	{
		const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		return W ? W->GetGameState<AArcGameState>() : nullptr;
	}

	TArray<AArcCharacterBase*> CharactersIn(const UWorld* W, const FVector& Center, float Radius, float HeightTol)
	{
		TArray<AArcCharacterBase*> Out;
		if (!W) return Out;
		for (TActorIterator<AArcCharacterBase> It(W); It; ++It)
		{
			AArcCharacterBase* C = *It;
			if (C->IsDead()) continue;
			const FVector L = C->GetActorLocation();
			if (FVector::Dist2D(L, Center) <= Radius + C->GetSimpleCollisionRadius() * 0.5f && FMath::Abs(L.Z - Center.Z) <= HeightTol + C->GetSimpleCollisionHalfHeight())
			{
				Out.Add(C);
			}
		}
		return Out;
	}

	bool IsHostile(const AArcCharacterBase* Src, const AArcCharacterBase* Target)
	{
		if (!Target) return false;
		if (!Src) return true;
		return Src->IsEnemyOf(Target);
	}

	float FloorZ(const UWorld* W, const FVector& At, float Up, float Down)
	{
		if (!W) return At.Z;
		FHitResult Hit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(ArcFloor), false);
		FCollisionObjectQueryParams O(ECC_WorldStatic);
		if (W->LineTraceSingleByObjectType(Hit, At + FVector(0, 0, Up), At - FVector(0, 0, Down), O, Q))
		{
			// sous l'étage d'une galerie, le regard part d'au-dessus : c'est le plancher du bas qu'on cherche, pas l'étage
			if (AArcArena::IsTrain() && Hit.ImpactPoint.Z > At.Z + 60.f)
			{
				const float Low = AArcArena::Foot(At).Z;
				if (Low <= At.Z + 60.f && At.Z > Low - 60.f) return Low;
			}
			return Hit.ImpactPoint.Z;
		}
		if (AArcArena::IsTrain() && At.Z > ArcTrain::RailZ - 20.f) return FMath::Max(float(At.Z) - Down, ArcTrain::RailZ - 20.f); // à côté des wagons : le sable, qui défile sans collision
		return At.Z - Down;
	}

	FVector GroundPoint(const UWorld* W, const FVector& At)
	{
		float Z = FloorZ(W, At);
		if (AArcWater* Wt = AArcWater::FindAt(W, At))
		{
			Z = FMath::Max(Z, Wt->SurfaceZ);
		}
		return FVector(At.X, At.Y, Z);
	}

	bool OnOpenWater(const UWorld* W, const FVector& Ground)
	{
		const AArcWater* Wt = AArcWater::FindAt(W, Ground);
		return Wt && Ground.Z <= Wt->SurfaceZ + 5.f; // le dessus de la glace est 12 cm plus haut
	}

	int32 DouseFires(UWorld* W, const FVector& Loc, float Radius)
	{
		AArcElements* El = AArcElements::Get(W);
		return El ? El->Cool(Loc, Radius) : 0;
	}

	void LightningChain(AArcCharacterBase* From, AArcCharacterBase* Src, float Damage)
	{
		if (!From) return;
		UWorld* W = From->GetWorld();
		AArcGameState* G = GS(From);
		TSet<AArcCharacterBase*> Seen;
		Seen.Add(From);
		if (Src) Seen.Add(Src);

		auto Zap = [&](AArcCharacterBase* A, AArcCharacterBase* B)
		{
			if (G) G->MulticastBeam(A->GetActorLocation() + FVector(0, 0, 40), B->GetActorLocation() + FVector(0, 0, 40), Arc::ElementColor(EArcElement::Lightning), true);
			FArcHit H;
			H.Damage = Damage * 0.6f;
			H.Element = EArcElement::Lightning;
			H.bNoChain = true;
			B->ReceiveHit(H, Src);
		};

		// conducteur -> conducteurs voisins
		if (From->IsConductive())
		{
			for (AArcCharacterBase* C : CharactersIn(W, From->GetActorLocation(), 480.f))
			{
				if (Seen.Contains(C) || !C->IsConductive()) continue;
				Seen.Add(C);
				Zap(From, C);
			}
		}
		// le métal du décor (piliers, pièges) relaie la foudre
		if (G)
		{
			for (const FVector& P : G->MetalPoints)
			{
				if (FVector::Dist2D(P, From->GetActorLocation()) > 320.f) continue;
				G->MulticastBurst(P + FVector(0, 0, 200), 90.f, Arc::ElementColor(EArcElement::Lightning));
				for (AArcCharacterBase* C : CharactersIn(W, P, 650.f, 500.f))
				{
					if (Seen.Contains(C) || !C->IsConductive()) continue;
					Seen.Add(C);
					G->MulticastBeam(P + FVector(0, 0, 200), C->GetActorLocation(), Arc::ElementColor(EArcElement::Lightning), true);
					FArcHit H;
					H.Damage = Damage * 0.6f;
					H.Element = EArcElement::Lightning;
					H.bNoChain = true;
					C->ReceiveHit(H, Src);
				}
			}
		}
		for (TActorIterator<AArcZone> It(W); It; ++It)
		{
			AArcZone* Z = *It;
			if (!Z->bMetal || FVector::Dist2D(Z->GetActorLocation(), From->GetActorLocation()) > 400.f) continue;
			for (AArcCharacterBase* C : CharactersIn(W, Z->GetActorLocation(), 500.f))
			{
				if (Seen.Contains(C)) continue;
				Seen.Add(C);
				Zap(From, C);
			}
		}
	}

	void OilBlast(UWorld* W, const FVector& Loc, AArcCharacterBase* Src)
	{
		if (!W) return;
		static int32 Depth = 0;
		if (Depth > 4) return; // chaînes d'explosions bornées
		++Depth;
		if (AArcGameState* G = GS(W))
		{
			G->MulticastBurst(Loc + FVector(0, 0, 60), 420.f, FLinearColor(1.f, 0.45f, 0.08f));
			G->MulticastRing(Loc, 480.f, FLinearColor(1.f, 0.3f, 0.05f));
			G->MulticastText(Loc + FVector(0, 0, 200), TEXT("Explosion !"), FLinearColor(1.f, 0.55f, 0.15f), true);
		}
		AArcCasse::Blast(W, Loc, 400.f);
		for (AArcCharacterBase* C : CharactersIn(W, Loc, 400.f))
		{
			FArcHit H;
			H.Damage = 30.f;
			H.Element = EArcElement::Fire;
			H.Push = 600.f;
			H.From = Loc;
			H.Blast = ArcChoc::BlastSpeed(400.f, FVector::Dist2D(C->GetActorLocation(), Loc));
			C->ReceiveHit(H, Src);
		}
		for (TActorIterator<AArcZone> It(W); It; ++It)
		{
			if (It->Kind == EArcZoneKind::Oil && FVector::Dist2D(It->GetActorLocation(), Loc) < It->Radius + 420.f)
			{
				It->Ignite(Src);
			}
		}
		--Depth;
	}

	void ElementAt(UWorld* W, const FVector& Loc, float Radius, EArcElement El, AArcCharacterBase* Src, float Damage)
	{
		if (!W || El == EArcElement::None) return;
		AArcGameState* G = GS(W);

		// Le sol : l'eau versée, le feu et ce qui les traverse
		if (AArcElements* Floor = AArcElements::Get(W))
		{
			switch (El)
			{
			case EArcElement::Water: Floor->Spill(Loc, FMath::Min(Radius * 0.7f, 220.f), Src); break;
			case EArcElement::Fire: Floor->Spark(Loc, Radius * 0.8f, Src); break;
			case EArcElement::Cold: Floor->Freeze(Loc, Radius); break;
			case EArcElement::Lightning: Floor->Shock(Loc, Radius, Damage, Src); break;
			case EArcElement::Wind:
			{
				// un coup de vent part du lanceur ; lancé sur lui-même, il tourne autour, vers lui si le sort aspire
				const FArcAbility* Spell = ArcPerks::Current();
				const FVector From = Src ? Src->GetActorLocation() : Loc;
				const FVector Dir = (Loc - From).GetSafeNormal2D();
				if (Dir.IsNearlyZero() || FVector::Dist2D(Loc, From) < 40.f) Floor->Wind(Loc, FVector::ZeroVector, Radius * 1.2f, 180.f, Spell && Spell->Perk.Pull > 0.f);
				else Floor->Wind(From, Dir, FVector::Dist2D(Loc, From) + Radius * 1.6f, 40.f);
				break;
			}
			default: break;
			}
		}
		if (El == EArcElement::Water)
		{
			// l'eau d'un allié éteint aussi ceux de son camp qui brûlent, sans les mouiller
			for (AArcCharacterBase* C : CharactersIn(W, Loc, Radius))
			{
				if (IsHostile(Src, C) || !C->HasStatus(EArcStatus::Burning)) continue;
				C->GetStatus()->Remove(EArcStatus::Burning);
				if (G) G->MulticastText(C->GetActorLocation() + FVector(0, 0, 120), TEXT("Éteint"), Arc::StatusColor(EArcStatus::Wet), false);
			}
		}

		// Zones au sol
		TArray<AArcZone*> Zones;
		for (TActorIterator<AArcZone> It(W); It; ++It)
		{
			if (It->Covers(Loc, Radius)) Zones.Add(*It);
		}
		for (AArcZone* Z : Zones)
		{
			if (!IsValid(Z)) continue;
			switch (El)
			{
			case EArcElement::Fire:
				if (Z->Kind == EArcZoneKind::Oil) Z->Ignite(Src);
				else if (Z->Kind == EArcZoneKind::Ice) Z->Extinguish();
				break;
			case EArcElement::Wind:
				if (Z->Kind == EArcZoneKind::Toxic) Z->Extinguish(); // dispersée
				break;
			default:
				break;
			}
		}

		// Bassin : le froid y pose une plaque de glace. Le poison ne s'y mélange pas.
		if (AArcWater* Wt = AArcWater::FindAt(W, Loc))
		{
			if (FMath::Abs(Loc.Z - Wt->SurfaceZ) < 260.f)
			{
				if (El == EArcElement::Cold)
				{
					FArcZoneSpec S;
					S.Kind = EArcZoneKind::Ice;
					S.Radius = FMath::Max(260.f, Radius * 1.3f);
					S.Duration = 9.f;
					AArcZone* Ice = SpawnZone(W, FVector(Loc.X, Loc.Y, Wt->SurfaceZ), S, Src);
					// ceux qui nageaient là sont pris dans la glace
					if (Ice)
					{
						for (AArcCharacterBase* C : CharactersIn(W, Ice->GetActorLocation(), S.Radius, 200.f))
						{
							if (!C->IsInWater() || C->bAquatic) continue;
							C->ApplyElement(EArcElement::Cold, Src);
							FVector P = C->GetActorLocation();
							P.Z = Wt->SurfaceZ + C->GetSimpleCollisionHalfHeight() + 30.f;
							C->SetActorLocation(P, false, nullptr, ETeleportType::TeleportPhysics);
						}
					}
				}
			}
		}

		// Métal du décor
		if (El == EArcElement::Lightning && G)
		{
			for (const FVector& P : G->MetalPoints)
			{
				if (FVector::Dist2D(P, Loc) > Radius + 250.f) continue;
				for (AArcCharacterBase* C : CharactersIn(W, P, 650.f, 500.f))
				{
					if (C == Src || !C->IsConductive()) continue;
					G->MulticastBeam(P + FVector(0, 0, 200), C->GetActorLocation(), Arc::ElementColor(EArcElement::Lightning), true);
					FArcHit H;
					H.Damage = Damage * 0.6f;
					H.Element = EArcElement::Lightning;
					H.bNoChain = true;
					C->ReceiveHit(H, Src);
				}
			}
		}
	}

	void Explode(UWorld* W, const FVector& Loc, float Radius, float Damage, EArcElement El, AArcCharacterBase* Src, float Stun)
	{
		if (!W) return;
		if (AArcGameState* G = GS(W))
		{
			if (Src && Src->GetTeam() == EArcTeam::Monsters)
			{
				// ennemi : la limite exacte, dans sa couleur ; un boss garde son élément au milieu
				G->MulticastBurst(Loc + FVector(0, 0, 40), Radius * 0.7f, Src->bBoss && El != EArcElement::None ? Arc::ElementColor(El) : ArcLisible::Danger);
				G->MulticastRing(Loc, Radius, ArcLisible::Danger);
			}
			else G->MulticastBurst(Loc + FVector(0, 0, 40), FMath::Clamp(Radius * 0.6f, 60.f, 160.f), Arc::ElementColor(El)); // le reste se lit sur ceux qui sont touchés
		}
		AArcCasse::Blast(W, Loc, Radius);
		for (AArcCharacterBase* C : CharactersIn(W, Loc, Radius))
		{
			if (!IsHostile(Src, C)) continue;
			FArcHit H;
			H.Damage = Damage;
			H.Element = El;
			H.Stun = Stun;
			H.From = Loc;
			H.Blast = ArcChoc::BlastSpeed(Radius, FVector::Dist2D(C->GetActorLocation(), Loc));
			C->ReceiveHit(H, Src);
		}
		ElementAt(W, Loc, Radius, El, Src, Damage);
	}

	AArcZone* SpawnZone(UWorld* W, const FVector& Loc, const FArcZoneSpec& Spec, AArcCharacterBase* Src)
	{
		if (!W) return nullptr;
		FVector P = Loc;
		if (Spec.Kind != EArcZoneKind::Ice) P = GroundPoint(W, Loc);
		AArcElements* Floor = AArcElements::Get(W);
		if (Spec.Kind == EArcZoneKind::Puddle)
		{
			if (Floor) Floor->Spill(P, Spec.Radius, Src);
			return nullptr;
		}
		if (Spec.Kind == EArcZoneKind::Fire || Spec.Kind == EArcZoneKind::FireLine)
		{
			// Le sol décide combien de temps il brûle. Sur la pierre c'est bien plus court qu'avant : un sort de héros
			// y rend ses dégâts plus vite, pour que ses améliorations valent autant.
			const bool bHero = Src && Src->GetTeam() == EArcTeam::Heroes;
			const float Dps = bHero ? ArcElem::StoneDps(Spec.Dps, Spec.Duration) : Spec.Dps;
			if (Floor) Floor->Ignite(P, Spec.Radius, Dps, Src);
			return nullptr;
		}
		// la boue toxique ne prend pas sur l'eau, ni dans un bassin ni dans une flaque
		if (Spec.Kind == EArcZoneKind::Toxic && (OnOpenWater(W, P) || (Floor && Floor->IsWet(P)))) return nullptr;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AArcZone* Z = W->SpawnActorDeferred<AArcZone>(AArcZone::StaticClass(), FTransform(P), nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Z) return nullptr;
		Z->Kind = Spec.Kind;
		Z->Radius = Spec.Radius;
		Z->Duration = Spec.Duration;
		Z->Dps = Spec.Dps;
		Z->Damage = Spec.Damage;
		Z->Stun = Spec.Stun;
		Z->HealPerSec = Spec.Heal;
		Z->Element = Spec.Element;
		Z->bMetal = Spec.bMetal;
		Z->Delay = Spec.Delay;
		Z->Source = Src;
		Z->bHasSource = Src != nullptr;
		Z->SourceTeam = Src ? Src->GetTeam() : EArcTeam::Neutral;
		Z->bHeld = Z->SourceTeam == EArcTeam::Heroes && AArcZone::CanBeHeld(Spec.Kind);
		ArcPerks::TagZone(*Z);
		Z->FinishSpawning(FTransform(P));
		return Z;
	}
}
