#include "ArcVoie.h"
#include "ArcArena.h"
#include "ArcBalanceCore.h"
#include "ArcCasse.h"
#include "ArcCharacterBase.h"
#include "ArcClay.h"
#include "ArcConfort.h"
#include "ArcElements.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMinion.h"
#include "ArcModel.h"
#include "ArcMonster.h"
#include "ArcNecro.h"
#include "ArcOuest.h"
#include "ArcOuestCore.h"
#include "ArcPate.h"
#include "ArcRelics.h"
#include "ArcRoster.h"
#include "ArcRules.h"
#include "ArcSac.h"
#include "ArcSound.h"
#include "ArcTrappe.h"
#include "ArcTrouvaille.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
	const FLinearColor VoieStorm(0.55f, 0.75f, 1.f);
	const FLinearColor VoieCloud(0.2f, 0.24f, 0.36f);
	const FLinearColor VoieSoft(0.82f, 0.87f, 0.95f);
	const FLinearColor VoieRock(0.16f, 0.085f, 0.06f);
	const FLinearColor VoieLava(1.f, 0.2f, 0.02f);
	const FLinearColor VoieDough(0.85f, 0.42f, 0.22f);
	const FLinearColor VoieSoul(0.2f, 1.f, 0.42f);

	/** Où sont ses pieds, dans le monde. */
	FVector VoieFeet(const AArcCharacterBase& C) { return FVector(C.GetActorLocation().X, C.GetActorLocation().Y, C.GetFeetZ()); }
}

UArcVoie::UArcVoie()
{
	PrimaryComponentTick.bCanEverTick = true;
}

AArcHero* UArcVoie::Hero() const { return Cast<AArcHero>(GetOwner()); }

bool UArcVoie::Has(int32 Voie, int32 Step) const
{
	const AArcHero* H = Hero();
	return H && H->HasAuthority() && H->GetTree().Has(Voie, Step);
}

int32 UArcVoie::PowerOf() const
{
	const int32 Main = Hero() ? Hero()->GetTree().Main() : INDEX_NONE;
	return Main >= 0 && Has(Main, ArcArbre::Steps - 1) ? Main : INDEX_NONE;
}

float UArcVoie::GetCharge() const
{
	switch (Now)
	{
	case ArcArbre::Orage: return 1.f - Age / ArcArbre::EyeTime;
	case ArcArbre::Brasier: return 1.f - Age / ArcArbre::VolcanoTime;
	case ArcArbre::Melee: return 1.f - Age / ArcArbre::BallTime;
	case ArcArbre::Troupe: return 1.f - Age / ArcArbre::GiantTime;
	default: return Charge;
	}
}

void UArcVoie::Gain(int32 Voie, float Part)
{
	if (Now >= 0 || PowerOf() != Voie || Charge >= 1.f) return;
	Charge = ArcArbre::Charged(Charge, Part);
	if (Charge < 1.f) return;
	const AArcHero* H = Hero();
	if (AArcGameState* GS = ArcRules::GS(H)) GS->MulticastText(H->GetActorLocation() + FVector(0, 0, 210.f), FString(UTF8_TO_TCHAR(ArcArbre::Voie(Voie).Node[ArcArbre::Tiles - 1].Name)) + TEXT(" : prêt !"), FLinearColor(1.f, 0.85f, 0.4f), true);
}

float UArcVoie::RoomAbove(const AArcHero& H)
{
	if (!AArcArena::IsOuest()) return 0.f;
	const FVector Me = H.GetActorLocation();
	const ArcMap::FMap& M = AArcArena::Plan();
	if (AArcArena::CellarAt(Me) >= 0) return ArcOuest::WallHigh;
	for (const ArcMap::FHouse& B : M.Houses)
	{
		if (FMath::Abs(B.Door.X - Me.X) + FMath::Abs(B.Door.Y - Me.Y) < 6000.f && ArcOuest::Inside(M, B, float(Me.X), float(Me.Y), false)) return B.High;
	}
	return 0.f;
}

// ------------------------------------------------------------------------------------------------
// Les passifs de combat
// ------------------------------------------------------------------------------------------------

void UArcVoie::Struck(AArcCharacterBase* Victim, const FArcHit& Hit, float Amount, bool bKilled)
{
	AArcHero* H = Hero();
	if (!H || !Victim || !H->GetTree().Any() || !H->IsEnemyOf(Victim) || Hit.bDot) return;
	const double T = Arc::Now(this);
	const FVector At = Victim->GetActorLocation();
	const bool bClose = !Hit.bProjectile && FVector::Dist2D(At, H->GetActorLocation()) - Victim->GetSimpleCollisionRadius() < ArcArbre::CloseBy;

	if (Has(ArcArbre::Melee, 1))
	{
		RushHits = T < RushUntil ? FMath::Min(RushHits + 1, 9) : 1;
		RushUntil = T + ArcArbre::RushTime;
	}
	if (Has(ArcArbre::Melee, 4) && bClose && H->GetHealthPct() <= ArcArbre::ToughAt) H->Heal(Amount * ArcArbre::ToughHeal, false);
	if (bClose) Gain(ArcArbre::Melee, ArcArbre::PerHit);

	// Conducteur : l'eau porte la foudre à tous ceux qui ont les pieds dedans
	if (bRelay || Hit.Element != EArcElement::Lightning || !Has(ArcArbre::Orage, 1) || T < NextWet) return;
	const AArcElements* Floor = AArcElements::Get(GetWorld());
	const auto Wades = [Floor](const AArcCharacterBase* C) { return C->IsInWater() || (Floor && Floor->IsWet(VoieFeet(*C))); };
	if (!Wades(Victim)) return;
	NextWet = T + ArcArbre::WetAgain;
	const TGuardValue<bool> Once(bRelay, true);
	AArcGameState* GS = ArcRules::GS(H);
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), At, ArcArbre::WetReach))
	{
		if (C == Victim || C->IsDead() || !H->IsEnemyOf(C) || !Wades(C)) continue;
		FArcHit More;
		More.Damage = Hit.Damage * ArcArbre::WetPart;
		More.Element = EArcElement::Lightning;
		if (GS) GS->MulticastBeam(VoieFeet(*Victim) + FVector(0, 0, 12.f), VoieFeet(*C) + FVector(0, 0, 12.f), VoieStorm, true);
		C->ReceiveHit(More, H);
	}
}

void UArcVoie::Combo(ArcConfort::ECombo Kind)
{
	AArcHero* H = Hero();
	if (!H || H->IsDead() || !H->GetTree().Any()) return;
	const double T = Arc::Now(this);
	if (Kind == ArcConfort::ECombo::Storm)
	{
		Gain(ArcArbre::Orage, ArcArbre::PerCombo);
		if (Has(ArcArbre::Orage, 4) && T >= NextRain)
		{
			// celui qui avait le plus à attendre, sauf celui qui vient de partir : on enchaîne, sans tourner en rond
			int32 Best = INDEX_NONE;
			for (int32 i = 1; i < H->ReadyAt.Num(); ++i)
			{
				if (i != H->GetLastCastSlot() && H->ReadyAt[i] > T && (Best == INDEX_NONE || H->ReadyAt[i] > H->ReadyAt[Best])) Best = i;
			}
			if (Best != INDEX_NONE)
			{
				NextRain = T + ArcArbre::RainAgain;
				H->SetReady(Best, T);
			}
		}
	}
	else if (Kind == ArcConfort::ECombo::Oil)
	{
		Gain(ArcArbre::Brasier, ArcArbre::PerCombo);
		if (Has(ArcArbre::Brasier, 4)) H->Heal(H->GetMaxHealth() * ArcArbre::FlameHeal);
	}
}

void UArcVoie::Fell(const AArcMonster& M, bool bBurning, const AArcCharacterBase* Killer)
{
	const AArcHero* By = Killer && Killer->IsServant() ? Killer->GetMaster() : Cast<AArcHero>(Killer);
	for (TActorIterator<AArcHero> It(M.GetWorld()); It; ++It)
	{
		UArcVoie* V = It->GetVoie();
		if (It->IsDead() || !It->GetTree().Any()) continue;
		if (By == *It) V->Gain(V->PowerOf(), ArcArbre::PerKill);
		if (!bBurning || !V->Has(ArcArbre::Brasier, 1)) continue;
		// Traînée de poudre
		AArcGameState* GS = ArcRules::GS(&M);
		for (AArcCharacterBase* C : ArcRules::CharactersIn(M.GetWorld(), M.GetActorLocation(), ArcArbre::TrailReach))
		{
			if (C == &M || C->IsDead() || !It->IsEnemyOf(C) || C->IsInWater() || C->HasStatus(EArcStatus::Burning) || C->bFireCreature || C->bFireImmune) continue;
			C->LastHitBy = *It; // s'il en meurt, c'est à lui
			C->ApplyElement(EArcElement::Fire, *It);
			if (C->HasStatus(EArcStatus::Burning)) C->AddStatus(EArcStatus::Burning, ArcArbre::TrailBurn);
			if (GS) GS->MulticastBeam(M.GetActorLocation(), C->GetActorLocation(), FLinearColor(1.f, 0.45f, 0.1f), true);
		}
	}
}

void UArcVoie::ServantFell(const AArcMinion& M)
{
	AArcHero* H = Hero();
	if (bGather || !H || H->IsDead() || !Has(ArcArbre::Troupe, 4) || M.GetSpec().bLimb) return;
	ArcRules::Explode(GetWorld(), VoieFeet(M), ArcArbre::BoneReach, ArcArbre::BoneDamage * H->GetDamageScale(), EArcElement::None, H);
}

void UArcVoie::ServantStruck()
{
	Gain(ArcArbre::Troupe, ArcArbre::PerBite);
}

float UArcVoie::MoveScale() const
{
	float K = RushHits > 0 ? ArcArbre::RushSpeed(RushHits) : 1.f;
	if (Now == ArcArbre::Orage) K *= ArcArbre::EyeSpeed;
	if (Now == ArcArbre::Melee) K = ArcArbre::BallSpeed;
	return K * FMath::Lerp(1.f, ArcArbre::RideSpeed, Ride);
}

// ------------------------------------------------------------------------------------------------
// Chaque image
// ------------------------------------------------------------------------------------------------

void UArcVoie::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Tick)
{
	Super::TickComponent(DeltaTime, TickType, Tick);
	AArcHero* H = Hero();
	if (!H || !H->HasAuthority()) return;
	if (!H->GetTree().Any() && Now < 0 && Cloud.Num() + Flame.Num() == 0 && !Pet) return;
	LookAge += DeltaTime;
	if (RushHits > 0 && Arc::Now(this) >= RushUntil) RushHits = 0;
	Pack = Has(ArcArbre::Troupe, 1) ? ArcArbre::PackPower(H->GetNecro()->CountServants()) : 1.f;

	if (Now >= 0 && (H->IsDead() || H->IsOverboard())) End();
	if (Now >= 0)
	{
		Age += DeltaTime;
		switch (Now)
		{
		case ArcArbre::Orage: TickEye(DeltaTime); break;
		case ArcArbre::Brasier: TickVolcano(DeltaTime); break;
		case ArcArbre::Melee: TickBall(DeltaTime); break;
		default: TickGiant(DeltaTime); break;
		}
	}

	const AArcGameState* GS = ArcRules::GS(H);
	const bool bCalm = GS && GS->Phase == EArcPhase::Intermission && AArcArena::IsOuest() && !H->IsDead() && Now < 0;
	TickRide(DeltaTime, bCalm);
	TickFlame(DeltaTime, bCalm);
	TickCrates();
	TickPet(DeltaTime, bCalm);
}

void UArcVoie::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Now == ArcArbre::Melee) EndBall();
	Super::EndPlay(Reason);
}

void UArcVoie::Reset()
{
	if (Now >= 0) End();
	Charge = 0.f;
	RushHits = 0;
}

UStaticMeshComponent* UArcVoie::Loose(const TCHAR* Piece, const FLinearColor& Color, float Glow)
{
	// posée dans le monde : elle ne tourne pas avec lui
	UStaticMeshComponent* C = ArcClay::Add(GetOwner(), GetOwner()->GetRootComponent(), Piece, FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.01f), Color, Glow);
	C->SetUsingAbsoluteLocation(true);
	C->SetUsingAbsoluteRotation(true);
	C->SetUsingAbsoluteScale(true);
	return C;
}

void UArcVoie::Drop(TArray<TObjectPtr<UStaticMeshComponent>>& List)
{
	for (UStaticMeshComponent* C : List) if (IsValid(C)) C->DestroyComponent();
	List.Reset();
}

AArcCharacterBase* UArcVoie::Closest(const FVector& At, float Reach, const TArray<TWeakObjectPtr<AArcCharacterBase>>& Not) const
{
	const AArcHero* H = Hero();
	AArcCharacterBase* Best = nullptr;
	for (const TObjectPtr<AArcCharacterBase>& C : UArcRoster::Characters(GetWorld()))
	{
		if (!IsValid(C) || C->IsDead() || !H->IsEnemyOf(C) || !C->IsWorthTargeting() || C->IsOutboard() || Not.Contains(C)) continue;
		if (FMath::Abs(C->GetActorLocation().Z - At.Z) > 320.f + C->GetSimpleCollisionHalfHeight()) continue;
		const float D = float(FVector::Dist2D(C->GetActorLocation(), At)) - C->GetSimpleCollisionRadius();
		if (D < Reach) { Reach = D; Best = C; }
	}
	return Best;
}

// ------------------------------------------------------------------------------------------------
// Les grands pouvoirs
// ------------------------------------------------------------------------------------------------

bool UArcVoie::Unleash()
{
	AArcHero* H = Hero();
	const int32 Mine = PowerOf();
	if (!H || Mine < 0 || Now >= 0 || Charge < 1.f || !H->CanAct() || H->IsOverboard() || H->IsBareHanded()) return false;
	Charge = 0.f;
	Age = Beat = 0.f;
	Now = Mine;
	const ArcArbre::FVoie& V = ArcArbre::Voie(Mine);
	if (AArcGameState* GS = ArcRules::GS(H))
	{
		GS->MulticastText(H->GetActorLocation() + FVector(0, 0, 230.f), FString(UTF8_TO_TCHAR(V.Node[ArcArbre::Tiles - 1].Name)), FLinearColor(V.R, V.G, V.B), true);
		GS->MulticastRing(VoieFeet(*H), 260.f, FLinearColor(V.R, V.G, V.B));
	}
	switch (Mine)
	{
	case ArcArbre::Orage: StartEye(); break;
	case ArcArbre::Brasier: StartVolcano(); break;
	case ArcArbre::Melee: StartBall(); break;
	default: StartGiant(); break;
	}
	return true;
}

void UArcVoie::End()
{
	const int32 Was = Now;
	if (Was == ArcArbre::Melee) EndBall();
	Now = INDEX_NONE;
	Drop(Parts);
	Drop(Pools);
	NextPool = 0;
	Zapped.Reset();
	Burned.Reset();
	Giant.Reset();
}

// ----- L'œil de la tempête : le nuage au-dessus de lui frappe tout ce qui approche -----

void UArcVoie::StartEye()
{
	for (int32 i = 0; i < 7; ++i) Parts.Add(Loose(i == 0 ? TEXT("nuage_orage") : TEXT("nuage"), i % 2 ? VoieCloud : VoieCloud * 1.5f, 0.f));
	ArcSound::Play(Hero(), EArcSfx::HitHeavy, Hero()->GetActorLocation(), 0.9f, 0.6f);
}

void UArcVoie::TickEye(float Dt)
{
	AArcHero* H = Hero();
	if (Age >= ArcArbre::EyeTime) { End(); return; }
	const float Grown = FMath::Clamp(FMath::Min(Age / 0.5f, (ArcArbre::EyeTime - Age) / 0.5f), 0.f, 1.f);
	const FVector Feet = VoieFeet(*H);
	const float High = ArcArbre::Under(ArcArbre::EyeHigh, RoomAbove(*H), 70.f);
	const FVector Heart = Feet + FVector(0, 0, High);
	const float T = ArcClay::Step(LookAge);
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		// un gros au milieu, les autres tournent autour
		const float A = i * 60.f + T * 70.f, R = i == 0 ? 0.f : 105.f;
		Parts[i]->SetWorldLocationAndRotation(Heart + FRotator(0, A, 0).Vector() * R + FVector(0, 0, 9.f * FMath::Sin(T * 3.f + i)), FRotator(0, A + 90.f, 0));
		Parts[i]->SetWorldScale3D(FVector((i == 0 ? 1.15f : 0.62f) * FMath::Max(0.02f, Grown)));
	}
	if ((Beat -= Dt) > 0.f || Grown < 0.8f) return;
	Beat = ArcArbre::EyeEvery;
	AArcCharacterBase* C = Closest(H->GetActorLocation(), ArcArbre::EyeReach, Zapped);
	if (!C && Zapped.Num() > 0) { Zapped.Reset(); C = Closest(H->GetActorLocation(), ArcArbre::EyeReach, Zapped); } // chacun son tour, puis on recommence
	AArcGameState* GS = ArcRules::GS(H);
	if (!C) return;
	Zapped.Add(C);
	C->AddStatus(EArcStatus::Wet, 3.f); // sa pluie d'abord, sa foudre ensuite
	FArcHit Hit;
	Hit.Damage = ArcArbre::EyeDamage * H->GetDamageScale();
	Hit.Element = EArcElement::Lightning;
	Hit.From = H->GetActorLocation();
	if (GS)
	{
		GS->MulticastBeam(Heart, C->GetActorLocation(), VoieStorm, true);
		GS->MulticastBurst(C->GetActorLocation(), 90.f, VoieStorm);
	}
	C->ReceiveHit(Hit, H);
}

// ----- Le volcan : il sort de terre, trois coulées courent vers les ennemis -----

void UArcVoie::StartVolcano()
{
	AArcHero* H = Hero();
	const FVector Me = H->GetActorLocation();
	const AArcCharacterBase* Aimed = H->GetAutoTarget() ? H->GetAutoTarget() : Closest(Me, 900.f, {});
	const FVector To = (Aimed ? Aimed->GetActorLocation() : Me + H->GetActorForwardVector() * 400.f) - Me;
	const FVector At = AArcArena::Safe(Me + To.GetSafeNormal2D() * FMath::Clamp(float(To.Size2D()), 260.f, 480.f), 130.f);
	Vent = FVector(At.X, At.Y, ArcRules::FloorZ(GetWorld(), FVector(At.X, At.Y, Me.Z), 60.f));
	Tall = ArcArbre::Under(ArcArbre::VolcanoHigh, RoomAbove(*H), 40.f);
	// des boudins de pâte empilés, de plus en plus étroits, et la lave en haut
	for (const int32 N : { 10, 8, 6, 4 }) for (int32 i = 0; i < N; ++i) Parts.Add(Loose(TEXT("boule"), VoieRock * (i % 3 == 0 ? 1.6f : 1.f), 0.f));
	Parts.Add(Loose(TEXT("boule"), VoieLava, 3.f));
	for (FRun& R : Runs) R = FRun();
	for (int32 i = 0; i < ArcArbre::LavaRuns; ++i) Runs[i].Wait = ArcArbre::VolcanoRise + 0.25f * i;
	if (AArcGameState* GS = ArcRules::GS(H)) GS->MulticastBurst(Vent, 220.f, VoieRock * 3.f);
	ArcSound::Play(H, EArcSfx::HitHeavy, Vent, 1.f, 0.5f);
}

void UArcVoie::TickVolcano(float Dt)
{
	AArcHero* H = Hero();
	if (Age >= ArcArbre::VolcanoTime) { End(); return; }
	const bool bWasUp = Age - Dt >= ArcArbre::VolcanoRise;
	const float Up = FMath::Clamp(FMath::Min(Age / ArcArbre::VolcanoRise, (ArcArbre::VolcanoTime - Age) / 0.6f), 0.02f, 1.f);
	const float T = ArcClay::Step(LookAge);
	int32 K = 0;
	const int32 Rings[] = { 10, 8, 6, 4 };
	for (int32 r = 0; r < 4; ++r) for (int32 i = 0; i < Rings[r] && K < Parts.Num(); ++i, ++K)
	{
		const float A = 360.f * i / Rings[r] + r * 23.f, Wide = 150.f - 34.f * r;
		const float Big = 1.02f - 0.13f * r + 0.03f * FMath::Sin(T * 6.f + K);
		Parts[K]->SetWorldLocationAndRotation(Vent + FRotator(0, A, 0).Vector() * Wide + FVector(0, 0, Tall * (0.02f + 0.25f * r) * Up), FRotator(K * 37.f, K * 61.f, 0));
		Parts[K]->SetWorldScale3D(FVector(Big, Big, Big * 0.85f) * Up);
	}
	if (Parts.IsValidIndex(K))
	{
		Parts[K]->SetWorldLocation(Vent + FVector(0, 0, Tall * 0.86f * Up));
		Parts[K]->SetWorldScale3D(FVector(0.8f, 0.8f, 0.45f + 0.12f * FMath::Sin(T * 9.f)) * Up);
	}
	const float Power = ArcArbre::LavaDamage * H->GetDamageScale();
	if (Age >= ArcArbre::VolcanoRise && !bWasUp) ArcRules::Explode(GetWorld(), Vent, 300.f, Power * 2.5f, EArcElement::Fire, H, 0.6f);
	if (Up < 1.f && Age > ArcArbre::VolcanoRise) return; // il rentre sous terre

	AArcElements* Floor = AArcElements::Get(GetWorld());
	const double Clock = Arc::Now(this);
	for (FRun& R : Runs)
	{
		if ((R.Wait -= Dt) > 0.f) continue;
		R.Wait = ArcArbre::LavaEvery;
		if (R.Steps > 13)
		{
			// une nouvelle coulée part du sommet, vers un ennemi que les autres ne suivent pas
			TArray<TWeakObjectPtr<AArcCharacterBase>> Busy;
			for (const FRun& O : Runs) if (&O != &R && O.Steps <= 13) Busy.Add(O.To);
			AArcCharacterBase* C = Closest(Vent, ArcArbre::VolcanoReach, Busy);
			if (!C) C = Closest(Vent, ArcArbre::VolcanoReach, {});
			R.To = C;
			R.Dir = C ? (C->GetActorLocation() - Vent).GetSafeNormal2D() : FRotator(0, FMath::FRandRange(0.f, 360.f), 0).Vector();
			R.At = Vent + R.Dir * 120.f;
			R.Steps = C ? 0 : 9;
			if (AArcGameState* GS = ArcRules::GS(H)) GS->MulticastBurst(Vent + FVector(0, 0, Tall), 110.f, VoieLava);
		}
		if (R.To.IsValid() && !R.To->IsDead())
		{
			const FVector Turn = (R.To->GetActorLocation() - R.At).GetSafeNormal2D();
			R.Dir = (R.Dir * 0.55f + Turn * 0.45f).GetSafeNormal2D(); // elle serpente
			if (FVector::Dist2D(R.To->GetActorLocation(), R.At) < 60.f) R.Steps = FMath::Max(R.Steps, 11);
		}
		++R.Steps;
		const FVector Next = R.At + R.Dir * ArcArbre::LavaStep;
		const float Z = ArcRules::FloorZ(GetWorld(), Next + FVector(0, 0, 60.f), 60.f);
		if (!AArcArena::IsInside(Next) || FMath::Abs(Z - R.At.Z) > 90.f) { R.Steps = 99; continue; } // un mur ou un trou l'arrête
		R.At = FVector(Next.X, Next.Y, Z);
		if (Floor) Floor->Ignite(R.At, 70.f, 6.f * H->GetDamageScale(), H, 1.5f);

		if (!Pools.IsValidIndex(NextPool)) Pools.Add(Loose(TEXT("mare"), VoieLava, 2.2f));
		UStaticMeshComponent* Pool = Pools[NextPool % Pools.Num()];
		NextPool = (NextPool + 1) % ArcArbre::LavaPools;
		Pool->SetWorldLocationAndRotation(R.At + FVector(0, 0, 3.f), FRotator(0, FMath::FRandRange(0.f, 360.f), 0));
		Pool->SetWorldScale3D(FVector(0.75f, 0.75f, 1.3f));

		for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), R.At, ArcArbre::LavaRadius))
		{
			if (!H->IsEnemyOf(C) || C->IsDead()) continue;
			double& Last = Burned.FindOrAdd(C, -10.0);
			if (Clock - Last < 0.3) continue;
			Last = Clock;
			FArcHit Hit;
			Hit.Damage = Power;
			Hit.Element = EArcElement::Fire;
			Hit.From = Vent;
			C->ReceiveHit(Hit, H);
		}
	}
}

// ----- La boule de pâte : il roule, ils se collent, tout explose -----

void UArcVoie::StartBall()
{
	AArcHero* H = Hero();
	H->CancelCast();
	Roll = FQuat::Identity;
	Swell = 0.f;
	LastAt = H->GetActorLocation();
	Stuck.Reset();
	Parts.Add(Loose(TEXT("boule"), VoieDough, 0.f));
	for (int32 i = 0; i < 12; ++i) Parts.Add(Loose(TEXT("boule"), ArcPate::Color(i % ArcPate::Colors), 0.f)); // des morceaux pris dedans : on la voit rouler
	if (H->Visual) H->Visual->SetHiddenInGame(true, true);
	ArcSound::Play(H, EArcSfx::HitHeavy, LastAt, 0.8f, 0.8f);
}

void UArcVoie::TickBall(float Dt)
{
	AArcHero* H = Hero();
	if (Age >= ArcArbre::BallTime) { End(); return; }
	const FVector Me = H->GetActorLocation(), Feet = VoieFeet(*H);
	Swell = FMath::FInterpTo(Swell, ArcArbre::BallRadius(Stuck.Num()), Dt, 6.f);
	const FVector Went = (Me - LastAt) * FVector(1, 1, 0);
	LastAt = Me;
	if (const float Far = float(Went.Size()); Far > 0.1f && Far < 300.f) Roll = FQuat(FVector::CrossProduct(FVector::UpVector, Went / Far), Far / FMath::Max(30.f, Swell)) * Roll;
	Roll.Normalize();
	const FVector Mid = Feet + FVector(0, 0, Swell * 0.96f);
	// les douze morceaux, répartis sur la sphère
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		const float Z = i == 0 ? 0.f : 1.f - 2.f * (i - 0.5f) / 12.f, A = i * 137.5f;
		const FVector Dir = i == 0 ? FVector::ZeroVector : FVector(FMath::Sqrt(1.f - Z * Z) * FMath::Cos(FMath::DegreesToRadians(A)), FMath::Sqrt(1.f - Z * Z) * FMath::Sin(FMath::DegreesToRadians(A)), Z);
		Parts[i]->SetWorldLocationAndRotation(Mid + Roll.RotateVector(Dir) * Swell * 0.86f, Roll);
		Parts[i]->SetWorldScale3D(FVector(i == 0 ? Swell / 50.f : 0.3f + 0.12f * (i % 3)));
	}

	// ceux qu'elle touche
	const double Clock = Arc::Now(this);
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), Me, Swell + 90.f))
	{
		if (C->IsDead() || !H->IsEnemyOf(C) || C->IsOutboard() || Stuck.ContainsByPredicate([C](const FStuck& S) { return S.Who.Get() == C; })) continue;
		if (FVector::Dist2D(C->GetActorLocation(), Me) > Swell + C->GetSimpleCollisionRadius() + 14.f) continue;
		double& Last = Burned.FindOrAdd(C, -10.0);
		if (Clock - Last < 0.6) continue;
		Last = Clock;
		FArcHit Hit;
		Hit.Damage = ArcArbre::BallTouch * H->GetDamageScale();
		Hit.bHeavy = true;
		Hit.From = Me;
		const bool bSticks = !C->bBoss && !C->bControlImmune && !C->IsServant() && C->BaseSpeed > 0.f && C->GetSimpleCollisionRadius() <= 60.f && Stuck.Num() < ArcArbre::BallHolds;
		if (!bSticks) Hit.Push = 700.f;
		C->ReceiveHit(Hit, H);
		if (!bSticks || C->IsDead()) continue;
		FStuck S;
		S.Who = C;
		S.Dir = Roll.UnrotateVector((C->GetActorLocation() - Mid).GetSafeNormal());
		Stuck.Add(S);
		C->GetCharacterMovement()->StopMovementImmediately();
		C->GetCharacterMovement()->DisableMovement();
		C->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision); // sinon il pousserait la boule
	}
	for (const FStuck& S : Stuck)
	{
		AArcCharacterBase* C = S.Who.Get();
		if (!C || C->IsDead()) continue;
		C->AddStatus(EArcStatus::Stunned, 0.5f);
		const FVector Out = Roll.RotateVector(S.Dir);
		C->SetActorLocationAndRotation(Mid + Out * Swell * 0.95f, FRotationMatrix::MakeFromZ(Out).Rotator(), false, nullptr, ETeleportType::TeleportPhysics);
	}
	AArcCasse::Smash(GetWorld(), Me, Swell + 25.f);
}

void UArcVoie::EndBall()
{
	AArcHero* H = Hero();
	if (!H) return;
	if (H->Visual) H->Visual->SetHiddenInGame(false, true);
	const FVector Me = H->GetActorLocation(), Feet = VoieFeet(*H);
	const int32 Num = Stuck.Num();
	for (const FStuck& S : Stuck)
	{
		AArcCharacterBase* C = S.Who.Get();
		if (!C) continue;
		// debout, tout autour, sur un sol où l'on tient ; l'explosion fait le reste
		const FVector Out = Roll.RotateVector(S.Dir).GetSafeNormal2D();
		const FVector Spot = AArcArena::Safe(Me + (Out.IsNearlyZero() ? FVector::ForwardVector : Out) * (Swell + 20.f), C->GetSimpleCollisionRadius() + 5.f);
		const float Z = ArcRules::FloorZ(GetWorld(), FVector(Spot.X, Spot.Y, Me.Z), 60.f);
		C->SetActorLocationAndRotation(FVector(Spot.X, Spot.Y, Z + C->GetSimpleCollisionHalfHeight() + 6.f), FRotator(0, (Me - Spot).Rotation().Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
		if (C->IsDead()) continue;
		C->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		C->GetCharacterMovement()->SetMovementMode(C->bHovering ? MOVE_Flying : MOVE_Falling);
	}
	Stuck.Reset();
	if (H->IsDead() || !GetWorld() || GetWorld()->bIsTearingDown) return;
	H->Spare(0.6f);
	ArcRules::Explode(GetWorld(), Feet, ArcArbre::BallReach, ArcArbre::BallPower(Num) * H->GetDamageScale(), EArcElement::None, H, 0.8f);
	if (AArcGameState* GS = ArcRules::GS(H))
	{
		GS->MulticastBurst(Me, 240.f, VoieDough);
		GS->MulticastRing(Feet, ArcArbre::BallReach, VoieDough);
	}
}

// ----- Le colosse : ses morts se collent ensemble -----

void UArcVoie::StartGiant()
{
	AArcHero* H = Hero();
	const FVector Me = H->GetActorLocation();
	GiantAt = AArcArena::Safe(Me + H->GetActorForwardVector() * 300.f, 110.f);
	const TGuardValue<bool> Quiet(bGather, true);
	Gathered = H->GetNecro()->Gather(GiantAt);
	for (int32 i = 0; i < 9; ++i) Parts.Add(Loose(TEXT("boule"), i % 3 ? FLinearColor(0.3f, 0.42f, 0.2f) : VoieSoul, i % 3 ? 0.f : 1.f));
}

void UArcVoie::TickGiant(float Dt)
{
	AArcHero* H = Hero();
	const bool bUp = Age >= ArcArbre::GiantWait;
	if (!bUp)
	{
		// des morceaux accourent et s'empilent
		const float K = Age / ArcArbre::GiantWait, Z = ArcRules::FloorZ(GetWorld(), FVector(GiantAt.X, GiantAt.Y, H->GetActorLocation().Z), 60.f);
		for (int32 i = 0; i < Parts.Num(); ++i)
		{
			const FVector Side = FRotator(0, i * 137.5f + K * 200.f, 0).Vector() * FMath::Lerp(300.f, 30.f, K * K);
			Parts[i]->SetWorldLocation(FVector(GiantAt.X, GiantAt.Y, Z) + Side + FVector(0, 0, 25.f + K * 26.f * i));
			Parts[i]->SetWorldScale3D(FVector(0.35f + 0.5f * K));
		}
		return;
	}
	if (Parts.Num() > 0)
	{
		Drop(Parts);
		FArcMinionSpec S;
		S.Kind = EArcMonsterKind::Ogre;
		S.Look = TEXT("zombie_ogre");
		S.Seconds = ArcArbre::GiantTime - ArcArbre::GiantWait;
		S.Size = ArcArbre::GiantSize(Gathered, 350.f, RoomAbove(*H)); // le modèle fait 3,50 m
		S.Life = 1.3f + 0.25f * Gathered;
		S.Power = 1.2f * ArcArbre::GiantPower(Gathered);
		S.bGiant = true;
		AArcMinion* M = AArcMinion::Raise(*H, S, GiantAt);
		Giant = M;
		if (M) H->GetNecro()->Enlist(*M);
		if (AArcGameState* GS = ArcRules::GS(H)) GS->MulticastBurst(GiantAt, 260.f, VoieSoul * 0.7f);
	}
	if (!Giant.IsValid() || Giant->IsDead() || Age >= ArcArbre::GiantTime) End();
}

// ------------------------------------------------------------------------------------------------
// Explorer
// ------------------------------------------------------------------------------------------------

void UArcVoie::TickRide(float Dt, bool bCalm)
{
	AArcHero* H = Hero();
	const bool bMine = bCalm && H->GetTree().Explores(ArcArbre::Orage, H->GetOwned());
	if (!bMine && Ride <= 0.f && Cloud.Num() == 0) return;
	// il monte après quelques pas de course, et redescend dès qu'il s'arrête, frappe, ou qu'un combat commence
	const bool bRuns = bMine && !H->IsCasting() && !H->IsInWater() && !H->IsJumping() && H->GetCharacterMovement()->IsMovingOnGround() && H->GetVelocity().SizeSquared2D() > 200.f * 200.f;
	Running = bRuns ? Running + Dt : 0.f;
	const float Was = Ride;
	Ride = FMath::FInterpConstantTo(Ride, Running >= ArcArbre::RideAfter ? 1.f : 0.f, Dt, Running > 0.f ? 3.f : 5.f);
	if (H->IsOverboard()) return;
	const float T = ArcClay::Step(LookAge);
	const float Lift = ArcArbre::RideHigh * Ride + 4.f * Ride * FMath::Sin(T * 5.f);
	if (H->Visual && (Ride > 0.f || Was > 0.f)) H->Visual->SetRelativeLocation(FVector(0, 0, Lift - 92.f));
	if (Ride <= 0.f)
	{
		if (Was > 0.f) for (UStaticMeshComponent* C : Cloud) C->SetVisibility(false);
		return;
	}
	if (Cloud.Num() == 0) for (int32 i = 0; i < 5; ++i) Cloud.Add(Loose(TEXT("nuage"), i % 2 ? VoieSoft : FLinearColor(0.95f, 0.97f, 1.f), 0.f));
	const FVector Feet = VoieFeet(*H);
	const FRotator Yaw(0, H->GetActorRotation().Yaw, 0);
	const FVector Spots[] = { { 0, 0, 0 }, { 26, 26, -3 }, { 24, -28, -2 }, { -34, 22, 0 }, { -38, -20, -4 } };
	for (int32 i = 0; i < Cloud.Num(); ++i)
	{
		const float Big = (i == 0 ? 0.52f : 0.32f) * Ride;
		Cloud[i]->SetVisibility(true);
		Cloud[i]->SetWorldLocationAndRotation(Feet + Yaw.RotateVector(Spots[i]) + FVector(0, 0, Lift - 14.f + 2.5f * FMath::Sin(T * 6.f + i * 2.f)), Yaw + FRotator(0, i * 40.f, 0));
		Cloud[i]->SetWorldScale3D(FVector(Big, Big, Big * 0.8f));
	}
}

void UArcVoie::TickFlame(float Dt, bool bCalm)
{
	AArcHero* H = Hero();
	const bool bMine = !H->IsDead() && AArcArena::IsOuest() && H->GetTree().Explores(ArcArbre::Brasier, H->GetOwned());
	if (!bMine)
	{
		if (Flame.Num() > 0) Drop(Flame);
		return;
	}
	const FVector Feet = VoieFeet(*H);
	if (Flame.Num() == 0)
	{
		Flame.Add(Loose(TEXT("flamme_1"), FLinearColor(1.f, 0.36f, 0.04f), 2.4f));
		Flame.Add(Loose(TEXT("flamme_2"), FLinearColor(1.f, 0.72f, 0.16f), 3.f));
		for (int32 i = 0; i < 2; ++i) Flame.Add(Loose(TEXT("boule"), FLinearColor(0.02f, 0.01f, 0.02f), 0.f)); // ses yeux
		FlameAt = Feet;
	}
	if ((NextSense -= Dt) <= 0.f)
	{
		NextSense = 0.4f;
		bSecret = false;
		float Best = ArcArbre::FlameSees;
		const auto Smell = [&](const FVector& At)
		{
			const float D = float(FVector::Dist2D(At, Feet));
			if (D >= Best || FMath::Abs(At.Z - Feet.Z) > 300.f) return;
			Best = D;
			Secret = At;
			bSecret = true;
		};
		if (bCalm)
		{
			for (TActorIterator<AArcTrappe> It(GetWorld()); It; ++It) if (!It->IsKnown()) Smell(It->GetActorLocation());
			for (TActorIterator<AArcTrouvaille> It(GetWorld()); It; ++It) if (!It->IsActorBeingDestroyed()) Smell(It->GetActorLocation());
		}
	}
	const bool bThere = bSecret && FVector::Dist2D(Secret, Feet) < ArcArbre::FlameFound;
	const FVector Home = Feet + FRotator(0, H->GetActorRotation().Yaw + 140.f, 0).Vector() * 95.f;
	const FVector Goal = bSecret && !bThere ? Secret : Home;
	const FVector Way = (Goal - FlameAt) * FVector(1, 1, 0);
	const float Far = float(Way.Size());
	if (FVector::Dist2D(FlameAt, Feet) > 2600.f) FlameAt = Feet; // passé par une porte : elle le rejoint
	else if (Far > 6.f) FlameAt += Way / Far * FMath::Min(Far, FMath::Max(bSecret ? 620.f : 260.f, Far * 3.f) * Dt);
	FlameAt.Z = FMath::FInterpTo(FlameAt.Z, bSecret && Far < 80.f ? Secret.Z : AArcArena::FloorHeight(FVector(FlameAt.X, FlameAt.Y, Feet.Z)), Dt, 12.f);

	// près d'une cachette, elle saute sur place jusqu'à ce qu'on vienne
	const bool bJumps = bSecret && !bThere && Far < 60.f;
	const float T = ArcClay::Step(LookAge);
	const float Hop = FMath::Abs(FMath::Sin(T * (bJumps ? 7.f : 5.f))) * (bJumps ? 62.f : Far > 30.f ? 16.f : 5.f);
	const float Face = bJumps || Far < 20.f ? float((Feet - FlameAt).Rotation().Yaw) : float(Way.Rotation().Yaw);
	const FRotator Yaw(0, Face, 0);
	const FVector At = FlameAt + FVector(0, 0, 4.f + Hop);
	const float Dance = 1.f + 0.12f * FMath::Sin(T * 17.f);
	Flame[0]->SetWorldLocationAndRotation(At, Yaw + FRotator(0, 0, 8.f * FMath::Sin(T * 11.f)));
	Flame[0]->SetWorldScale3D(FVector(0.62f, 0.62f, 0.5f * Dance));
	Flame[1]->SetWorldLocationAndRotation(At + Yaw.Vector() * 5.f, Yaw);
	Flame[1]->SetWorldScale3D(FVector(0.34f, 0.34f, 0.27f * Dance));
	for (int32 i = 0; i < 2; ++i)
	{
		Flame[2 + i]->SetWorldLocation(At + Yaw.RotateVector(FVector(12.f, i ? 5.f : -5.f, 20.f)));
		Flame[2 + i]->SetWorldScale3D(FVector(0.05f, 0.05f, 0.075f));
	}
}

void UArcVoie::TickCrates()
{
	AArcHero* H = Hero();
	if (IsBall() || !AArcArena::IsOuest() || H->IsDead() || !H->GetTree().Explores(ArcArbre::Melee, H->GetOwned())) return;
	// la vitesse qu'il demande : contre une caisse, la sienne tombe à zéro
	const FVector Push = H->GetLastMovementInputVector().GetSafeNormal2D();
	if (Push.IsNearlyZero() || H->GetCharacterMovement()->MaxWalkSpeed < ArcArbre::CrateSpeed) return;
	AArcCasse* C = AArcCasse::Nearest(GetWorld(), H->GetActorLocation(), H->GetSimpleCollisionRadius() + 28.f, Push);
	if (!C || C->IsDoor() || C->GetKind() == EArcCasse::Filon) return;
	const FVector At = C->GetActorLocation();
	C->Break(Push);
	if (C->IsBroken() && FMath::FRand() < ArcArbre::ExtraClay) AArcPate::Drop(GetWorld(), At + FVector(0, 0, 40.f), FMath::RandRange(0, ArcPate::Colors - 1), 1, Push);
}

void UArcVoie::TickPet(float Dt, bool bCalm)
{
	AArcHero* H = Hero();
	const bool bMine = !H->IsDead() && AArcArena::IsOuest() && H->GetTree().Explores(ArcArbre::Troupe, H->GetOwned());
	if (!bMine)
	{
		if (Pet)
		{
			Pet->Clear();
			Pet->DestroyComponent();
			Pet = nullptr;
		}
		return;
	}
	const FVector Feet = VoieFeet(*H);
	if (!Pet)
	{
		Pet = UArcModel::Build(H, H->GetRootComponent(), TEXT("zombie_squelette"), 0.42f);
		if (!Pet) return;
		Pet->SetUsingAbsoluteLocation(true);
		Pet->SetUsingAbsoluteRotation(true);
		PetAt = Feet;
	}
	if ((NextFetch -= Dt) <= 0.f)
	{
		NextFetch = 0.3f;
		const UArcSac* Sac = UArcSac::Of(H);
		bPetGoal = bCalm && Sac && Sac->Room() > 0 && AArcPate::NearestBall(GetWorld(), Feet, ArcArbre::PetSees, PetGoal);
	}
	const FVector Home = Feet + FRotator(0, H->GetActorRotation().Yaw + 215.f, 0).Vector() * 120.f;
	const FVector Way = ((bPetGoal ? PetGoal : Home) - PetAt) * FVector(1, 1, 0);
	const float Far = float(Way.Size());
	float Speed = 0.f;
	if (FVector::Dist2D(PetAt, Feet) > 2600.f) PetAt = Feet;
	else if (Far > (bPetGoal ? 20.f : 45.f))
	{
		Speed = FMath::Min(FMath::Max(bPetGoal ? 520.f : 220.f, Far * 2.6f), 1100.f);
		PetAt += Way / Far * FMath::Min(Far, Speed * Dt);
		PetYaw = FMath::FixedTurn(PetYaw, float(Way.Rotation().Yaw), 620.f * Dt);
	}
	else if (bPetGoal)
	{
		// il la ramasse et te la lance
		AArcPate::Fetch(GetWorld(), PetGoal);
		bPetGoal = false;
		NextFetch = 0.25f;
	}
	PetAt.Z = FMath::FInterpTo(PetAt.Z, AArcArena::FloorHeight(FVector(PetAt.X, PetAt.Y, Feet.Z)), Dt, 12.f);
	Pet->SetWorldLocationAndRotation(PetAt, FRotator(0, PetYaw, 0));
	FArcPose Pose;
	Pose.Speed = Speed;
	Pose.Face = bPetGoal ? EArcFace::Content : EArcFace::Neutre;
	Pet->Animate(Dt, Pose);

	// en chemin, il déterre une pièce de temps en temps ; jamais en restant sur place
	if (!bCalm || H->GetVelocity().SizeSquared2D() < 200.f * 200.f || (PetWalk += Dt) < ArcArbre::PetCoinEvery) return;
	PetWalk = 0.f;
	UArcRelicBag::PayAll(GetWorld(), ArcArbre::PetCoins);
	if (AArcGameState* GS = ArcRules::GS(H)) GS->MulticastText(PetAt + FVector(0, 0, 100.f), FString::Printf(TEXT("+%d pièces"), ArcArbre::PetCoins), FLinearColor(1.f, 0.82f, 0.35f), false);
}
