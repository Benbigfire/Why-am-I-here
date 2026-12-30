#include "ArcPerks.h"
#include "ArcCasse.h"
#include "ArcHero.h"
#include "ArcStatusComponent.h"
#include "ArcProjectile.h"
#include "ArcRules.h"
#include "ArcZone.h"
#include "ArcGameState.h"
#include "ArcPlayerState.h"
#include "EngineUtils.h"
#include "TimerManager.h"

namespace ArcPerksImpl
{
	const FArcAbility* Spell = nullptr; // sort en cours : tout se passe sur le fil du jeu, un sort à la fois
	int32 BlastDepth = 0;               // une explosion peut en déclencher une autre, pas une infinité

	constexpr float ElsewhereMin = 600.f;   // plus près, l'écho se confondrait avec le sort
	constexpr float ElsewhereSeen = 1800.f; // de préférence là où le joueur le voit

	/** Un ennemi au hasard, loin de Avoid ; sinon n'importe quel autre ennemi. */
	AArcCharacterBase* PickElsewhere(AArcHero& H, const FVector& Avoid)
	{
		TArray<AArcCharacterBase*> Seen, Far, Any;
		for (TActorIterator<AArcCharacterBase> It(H.GetWorld()); It; ++It)
		{
			AArcCharacterBase* C = *It;
			if (C->IsDead() || !H.IsEnemyOf(C) || !C->IsWorthTargeting()) continue;
			Any.Add(C);
			if (FVector::Dist2D(C->GetActorLocation(), Avoid) < ElsewhereMin) continue;
			Far.Add(C);
			if (FVector::Dist2D(C->GetActorLocation(), H.GetActorLocation()) < ElsewhereSeen) Seen.Add(C);
		}
		const TArray<AArcCharacterBase*>& From = Seen.Num() > 0 ? Seen : Far.Num() > 0 ? Far : Any;
		return From.Num() > 0 ? From[FMath::RandRange(0, From.Num() - 1)] : nullptr;
	}

	TArray<AArcCharacterBase*> EnemiesNear(const AArcCharacterBase* Src, UWorld* W, const FVector& At, float Radius)
	{
		TArray<AArcCharacterBase*> Out = ArcRules::CharactersIn(W, At, Radius);
		Out.RemoveAll([Src](AArcCharacterBase* C) { return !ArcRules::IsHostile(Src, C); });
		Out.Sort([At](const AArcCharacterBase& X, const AArcCharacterBase& Y)
		{
			return FVector::DistSquared2D(X.GetActorLocation(), At) < FVector::DistSquared2D(Y.GetActorLocation(), At);
		});
		return Out;
	}

	int32 SlotOf(const AArcHero& H, FName SpellId)
	{
		return H.GetKit().Abilities.IndexOfByPredicate([SpellId](const FArcAbility& A) { return A.Id == SpellId; });
	}

	void Repeat(AArcHero& H, const FArcAbility& A, AArcCharacterBase* C)
	{
		UWorld* W = H.GetWorld();
		FArcAbility E = A; // l'écho n'a pas d'écho
		E.Perk = FArcPerk();
		E.Perk.Pull = A.Perk.Pull;
		E.Perk.bSeek = A.Perk.bSeek;
		E.Perk.StrikeDamage = A.Perk.StrikeDamage;
		ArcPerks::FScope Scope(&E);
		const FVector At = C->GetActorLocation();

		if (A.Form == EArcForm::Projectile)
		{
			// la salve tombe du ciel : un tir par ennemi autour du point choisi
			const TArray<AArcCharacterBase*> Near = EnemiesNear(&H, W, At, 500.f);
			const int32 N = FMath::Max(1, A.Count);
			const float Turn = FMath::FRandRange(0.f, 360.f);
			for (int32 i = 0; i < N; ++i)
			{
				const FVector To = Near.Num() > 0 ? Near[i % Near.Num()]->GetActorLocation() : At;
				const FVector From = To + FRotator(0, Turn + 25.f * i, 0).Vector() * 260.f + FVector(0, 0, 620.f);
				AArcProjectile::Launch(W, E, From, (To - From).GetSafeNormal(), &H, H.GetDamageScale());
			}
		}
		else if (A.Form == EArcForm::Nova)
		{
			const TWeakObjectPtr<AArcCharacterBase> Weak(C);
			ArcPerks::NovaAt(H, E, At, H.GetDamageScale());
			for (int32 i = 1; i < E.Hits; ++i)
			{
				FTimerHandle T;
				W->GetTimerManager().SetTimer(T, FTimerDelegate::CreateWeakLambda(&H, [&H, E, At, Weak]()
				{
					ArcPerks::NovaAt(H, E, Weak.IsValid() ? Weak->GetActorLocation() : At, H.GetDamageScale());
				}), 0.35f * i, false);
			}
		}
		else if (A.Form == EArcForm::Zone)
		{
			FArcZoneSpec Z;
			Z.Kind = E.ZoneKind; Z.Radius = E.Radius; Z.Duration = E.ZoneDuration;
			Z.Damage = E.Damage * H.GetDamageScale(); Z.Dps = E.ZoneDps * H.GetDamageScale();
			Z.Heal = E.Heal; Z.Stun = E.Stun; Z.Element = E.Element;
			ArcRules::SpawnZone(W, At, Z, &H);
		}
	}

	void TryEcho(AArcHero& H, const FArcAbility& A, const FVector& Aim)
	{
		// la malchance est bornée : à 35 %, jamais plus de 5 lancers de suite sans écho
		int32& Miss = H.PerkState.Misses.FindOrAdd(A.Id);
		if (FMath::FRand() >= A.Perk.Echo && ++Miss < FMath::CeilToInt32(1.6f / A.Perk.Echo)) return;
		Miss = 0;
		const TWeakObjectPtr<AArcCharacterBase> Weak(PickElsewhere(H, A.Form == EArcForm::Nova ? H.GetActorLocation() : Aim));
		if (!Weak.IsValid()) return;
		// un temps après le sort, pour qu'on voie qu'il recommence
		FTimerHandle T;
		H.GetWorldTimerManager().SetTimer(T, FTimerDelegate::CreateWeakLambda(&H, [&H, A, Weak]()
		{
			if (!H.IsDead() && Weak.IsValid() && !Weak->IsDead()) Repeat(H, A, Weak.Get());
		}), 0.35f, false);
	}

	/** Tout ennemi à moins de Width du trajet est frappé. */
	void HitLine(AArcHero& H, const FArcAbility& A, const FVector& From, const FVector& To, float Width)
	{
		AArcCasse::SmashLine(H.GetWorld(), From, To, Width);
		for (AArcCharacterBase* C : EnemiesNear(&H, H.GetWorld(), (From + To) * 0.5f, FVector::Dist2D(From, To) * 0.5f + Width))
		{
			const FVector L = C->GetActorLocation();
			if (FVector::Dist2D(FMath::ClosestPointOnSegment(L, From, To), L) > Width + C->GetSimpleCollisionRadius()) continue;
			FArcHit Hit;
			Hit.Damage = A.Damage * H.GetDamageScale();
			Hit.Element = A.Element;
			Hit.Stun = A.Stun;
			C->ReceiveHit(Hit, &H);
		}
	}

	FArcZoneSpec FireSpec(float Radius, float Duration, float Dps)
	{
		FArcZoneSpec Z;
		Z.Kind = EArcZoneKind::Fire;
		Z.Radius = Radius; Z.Duration = Duration; Z.Dps = Dps;
		Z.Element = EArcElement::Fire;
		return Z;
	}

	void Backwash(AArcHero& H, const FArcAbility& A, const FVector& Dir)
	{
		ArcPerks::FScope Scope(&A);
		const float CosHalf = FMath::Cos(FMath::DegreesToRadians(A.AngleDeg * 0.5f));
		const FVector Me = H.GetActorLocation();
		AArcCasse::Smash(H.GetWorld(), Me, A.Range * 1.4f, A.AngleDeg < 359.f ? Dir : FVector::ZeroVector, CosHalf);
		for (AArcCharacterBase* C : EnemiesNear(&H, H.GetWorld(), Me, A.Range * 1.4f)) // la première vague les a repoussés
		{
			const FVector To = (C->GetActorLocation() - Me).GetSafeNormal2D();
			if (A.AngleDeg < 359.f && FVector::DotProduct(To, Dir) < CosHalf) continue;
			FArcHit Hit;
			Hit.Damage = A.Damage * A.Perk.Backwash * H.GetDamageScale();
			Hit.Element = A.Element;
			Hit.Mark = A.Mark;
			C->ReceiveHit(Hit, &H);
			ArcPerks::PullTo(C, Me, 0.65f);
		}
		if (AArcGameState* GS = ArcRules::GS(&H)) GS->MulticastWhirl(Me, A.Range * 0.8f, A.Color, false);
	}
}

namespace ArcPerks
{
	using namespace ArcPerksImpl;

	FScope::FScope(const FArcAbility* A) : Before(Spell) { Spell = A; }
	FScope::~FScope() { Spell = Before; }
	const FArcAbility* Current() { return Spell; }

	void PullTo(AArcCharacterBase* C, const FVector& To, float Part)
	{
		if (!C || C->IsDead() || C->bBoss || C->BaseSpeed <= 0.f) return; // un boss ou un tentacule ne bouge pas
		FVector D = To - C->GetActorLocation();
		D.Z = 0;
		const float Len = D.Size();
		if (Len < 90.f) return;
		constexpr float Flight = 0.45f; // durée du petit vol, pour 220 cm/s vers le haut
		C->LaunchCharacter(D / Len * FMath::Min(Len * Part, Len - 80.f) / Flight + FVector(0, 0, 220.f), true, true);
	}

	void NovaAt(AArcHero& H, const FArcAbility& A, const FVector& Center, float DmgScale)
	{
		FScope Scope(&A);
		UWorld* W = H.GetWorld();
		if (A.Damage > 0.f) AArcCasse::Smash(W, Center, A.Radius);
		for (AArcCharacterBase* C : ArcRules::CharactersIn(W, Center, A.Radius, 250.f))
		{
			if (!H.IsEnemyOf(C)) continue;
			FArcHit Hit;
			Hit.Damage = A.Damage * DmgScale;
			Hit.Element = A.Element;
			Hit.bHeavy = A.bHeavy;
			Hit.Stun = A.Stun;
			Hit.Bleed = A.Bleed;
			Hit.Push = A.Push;
			Hit.From = Center;
			C->ReceiveHit(Hit, &H);
			if (A.Dance > 0.f) C->AddStatus(EArcStatus::Dancing, A.Dance);
			if (A.Sleep > 0.f && !C->bBoss) C->FallAsleep(A.Sleep, A.SleepBlow, A.Perk.EndBlast * DmgScale, A.Perk.EndBlastRadius, &H);
			if (A.Perk.Pull > 0.f) PullTo(C, Center, A.Perk.Pull);
		}
		if (A.Sleep > 0.f)
		{
			// un boss hors du cercle, ou qui vole : on le dit aussi, sinon le joueur croit l'avoir raté
			for (TActorIterator<AArcCharacterBase> It(W); It; ++It)
			{
				if (It->bBoss && !It->IsDead() && !It->IsHidden() && H.IsEnemyOf(*It) && FVector::Dist2D(It->GetActorLocation(), Center) < 1400.f)
				{
					It->FallAsleep(A.Sleep, 1.f, 0.f, 0.f, &H);
				}
			}
		}
		if (AArcGameState* GS = ArcRules::GS(&H))
		{
			GS->MulticastWhirl(Center, A.Radius, A.Color, A.Bleed > 0.f || (A.Perk.Pull > 0.f && A.Element == EArcElement::None && A.Dance <= 0.f)); // le tourbillon et le cyclone ont des lames
		}
		ArcRules::ElementAt(W, Center, A.Radius, A.Element, &H, A.Damage);
	}

	void Bolt(AArcHero& H, const FArcAbility& A, FVector From, AArcCharacterBase* First, float Dmg, TSet<AArcCharacterBase*>& Hit)
	{
		AArcGameState* GS = ArcRules::GS(&H);
		AArcCharacterBase* Cur = First;
		for (int32 b = 0; b <= A.Bounces && Cur; ++b)
		{
			Hit.Add(Cur);
			if (GS) GS->MulticastBeam(From, Cur->GetActorLocation() + FVector(0, 0, 30), A.Color, true);
			FArcHit HitInfo;
			HitInfo.Damage = Dmg;
			HitInfo.Element = A.Element;
			HitInfo.Stun = A.Stun;
			Cur->ReceiveHit(HitInfo, &H);
			From = Cur->GetActorLocation() + FVector(0, 0, 30);
			Dmg *= 0.88f;
			AArcCharacterBase* Next = nullptr;
			float Best = 950.f;
			for (TActorIterator<AArcCharacterBase> It(H.GetWorld()); It; ++It)
			{
				AArcCharacterBase* C = *It;
				if (C->IsDead() || Hit.Contains(C) || !H.IsEnemyOf(C)) continue;
				const float D = FVector::Dist(C->GetActorLocation(), From);
				if (D < Best) { Best = D; Next = C; }
			}
			Cur = Next;
		}
	}

	void AfterCast(AArcHero& H, const FArcAbility& A, const FVector& CastFrom, const FVector& Aim, const FVector& Dir)
	{
		UWorld* W = H.GetWorld();
		const FArcPerk& P = A.Perk;
		const FVector Me = H.GetActorLocation();

		if (A.Form == EArcForm::Dash) H.PerkState.DashFrom = CastFrom;

		// lumière du clerc : la vague soigne ceux qu'elle traverse, la prière vengeresse frappe
		if (A.Form == EArcForm::Cone && A.Heal > 0.f)
		{
			const float CosHalf = FMath::Cos(FMath::DegreesToRadians(A.AngleDeg * 0.5f));
			for (AArcCharacterBase* C : ArcRules::CharactersIn(W, Me, A.Range, 220.f))
			{
				if (H.IsEnemyOf(C)) continue;
				if (C != &H && A.AngleDeg < 359.f && FVector::DotProduct((C->GetActorLocation() - Me).GetSafeNormal2D(), Dir) < CosHalf) continue;
				AArcPlayerState::CreditHeal(&H, C, C->Heal(A.Heal));
			}
		}
		if (A.Form == EArcForm::Heal && A.Damage > 0.f)
		{
			FArcAbility Light = A;
			Light.Radius = FMath::Min(A.Radius, 650.f);
			NovaAt(H, Light, Me, H.GetDamageScale());
		}

		if (A.Form == EArcForm::Nova && A.Heal > 0.f) // berceuse : de doux rêves pour les alliés
		{
			for (AArcCharacterBase* C : ArcRules::CharactersIn(W, Me, FMath::Max(A.Radius, 900.f), 400.f))
			{
				if (!H.IsEnemyOf(C)) AArcPlayerState::CreditHeal(&H, C, C->Heal(A.bHealPct ? A.Heal * 0.01f * C->GetMaxHealth() : A.Heal));
			}
		}

		if (P.bShareStatus || P.Shield > 0.f)
		{
			for (AArcCharacterBase* C : ArcRules::CharactersIn(W, Me, FMath::Max(A.Radius, 900.f), 400.f))
			{
				if (H.IsEnemyOf(C)) continue;
				if (P.bShareStatus && C != &H) C->AddStatus(A.SelfStatus, A.SelfStatusDur); // le lanceur reçoit le sien par ailleurs
				C->AddStatus(EArcStatus::Shielded, P.Shield);
			}
		}
		if (P.bRevive)
		{
			AArcHero* Fallen = nullptr;
			float Best = 1500.f;
			for (TActorIterator<AArcHero> It(W); It; ++It)
			{
				const float D = FVector::Dist2D(It->GetActorLocation(), Me);
				if (It->IsDead() && D < Best) { Best = D; Fallen = *It; }
			}
			// debout à côté du clerc : son corps peut être au fond de l'eau
			if (Fallen) Fallen->ReviveWeak(Me + FVector(0, 0, 20.f));
		}

		if (A.Form == EArcForm::Blink)
		{
			if (P.bTrail) HitLine(H, A, CastFrom, Me, 170.f);
			if (A.bLeaveZone)
			{
				const FArcZoneSpec Z = FireSpec(A.LeaveRadius, A.LeaveDuration, A.LeaveDps);
				ArcRules::SpawnZone(W, CastFrom, Z, &H);
				ArcRules::SpawnZone(W, Me, Z, &H);
			}
		}
		if (P.Charges > 1)
		{
			const int32 Slot = SlotOf(H, A.Id);
			const double T = Arc::Now(&H);
			double& Extra = H.PerkState.ExtraCast.FindOrAdd(A.Id);
			if (Slot != INDEX_NONE && (Extra <= 0.0 || T - Extra > A.Cooldown))
			{
				Extra = T;
				H.SetReady(Slot, T + 0.25);
			}
			else Extra = 0.0; // second lancer : la recharge normale court, le prochain lancer en rouvre un gratuit
		}

		if (P.Backwash > 0.f)
		{
			FTimerHandle T;
			H.GetWorldTimerManager().SetTimer(T, FTimerDelegate::CreateWeakLambda(&H, [&H, A, Dir]() { if (!H.IsDead()) Backwash(H, A, Dir); }), 0.6f, false);
		}
		if (P.Echo > 0.f) TryEcho(H, A, Aim);
	}

	void OnHit(AArcHero& H, AArcCharacterBase* Victim, bool bKilled)
	{
		if (!bKilled || !Victim) return;
		H.KeepDrinking();
		if (H.HasStatus(EArcStatus::Frenzy))
		{
			for (const FArcAbility& A : H.GetKit().Abilities)
			{
				if (A.Perk.FrenzyKill <= 0.f) continue;
				H.AddStatus(EArcStatus::Frenzy, FMath::Min(8.f, H.GetStatus()->Remaining(EArcStatus::Frenzy) + A.Perk.FrenzyKill));
			}
		}
		if (Spell && Spell->Perk.bKillReady)
		{
			const int32 Slot = SlotOf(H, Spell->Id);
			if (Slot != INDEX_NONE && H.GetCooldownLeft(Slot) > 0.f)
			{
				H.SetReady(Slot, Arc::Now(&H));
				if (AArcGameState* GS = ArcRules::GS(&H)) GS->MulticastText(H.GetActorLocation() + FVector(0, 0, 220), TEXT("Encore !"), Spell->Color, true);
			}
		}
		if (Spell && Spell->Perk.KillLife > 0.f) H.Heal(H.GetMaxHealth() * Spell->Perk.KillLife);
		if (!Spell || Spell->Perk.KillBlast <= 0.f || BlastDepth >= 2) return;
		const FArcAbility A = *Spell;
		const FVector At = Victim->GetActorLocation();
		++BlastDepth;
		ArcRules::Explode(H.GetWorld(), ArcRules::GroundPoint(H.GetWorld(), At), A.Perk.KillBlastRadius, A.Perk.KillBlast * H.GetDamageScale(), A.Element, &H);
		--BlastDepth;
		if (A.Perk.KillHeal > 0.f)
		{
			if (AArcGameState* GS = ArcRules::GS(&H)) GS->MulticastPillar(At, 60.f, A.Color);
			for (AArcCharacterBase* C : ArcRules::CharactersIn(H.GetWorld(), At, 700.f))
			{
				if (!H.IsEnemyOf(C)) AArcPlayerState::CreditHeal(&H, C, C->Heal(A.Perk.KillHeal));
			}
		}
	}

	void DashEnd(AArcHero& H, const FArcAbility& A, int32 NumHit)
	{
		FScope Scope(&A);
		UWorld* W = H.GetWorld();
		const FVector Me = H.GetActorLocation(), From = H.PerkState.DashFrom;
		if (A.Perk.bTrail)
		{
			const float Len = FVector::Dist2D(From, Me);
			const FArcZoneSpec Z = FireSpec(170.f, 4.f, 14.f);
			for (float S = 140.f; S < Len; S += 260.f) ArcRules::SpawnZone(W, FMath::Lerp(From, Me, S / Len), Z, &H);
		}
		if (A.Perk.EndBlast > 0.f)
		{
			FArcAbility B = A;
			B.Damage = A.Perk.EndBlast;
			B.Radius = A.Perk.EndBlastRadius;
			B.Stun = 0.f;
			B.Push = 1000.f;
			B.bHeavy = true;
			NovaAt(H, B, Me, H.GetDamageScale());
		}
		if (A.Perk.RechargeHits > 0 && NumHit >= A.Perk.RechargeHits)
		{
			const int32 Slot = SlotOf(H, A.Id);
			if (Slot != INDEX_NONE) H.SetReady(Slot, Arc::Now(&H));
			if (AArcGameState* GS = ArcRules::GS(&H)) GS->MulticastText(Me + FVector(0, 0, 220), TEXT("Encore !"), A.Color, true);
		}
	}

	TArray<AArcCharacterBase*> InFront(AArcHero& H, const FVector& Dir, float Reach, AArcCharacterBase* First)
	{
		UWorld* W = H.GetWorld();
		const FVector Me = H.GetActorLocation(), Eye = Me + FVector(0, 0, 30.f);
		const FCollisionQueryParams P(SCENE_QUERY_STAT(ArcFrontLos), false, &H);
		const FCollisionObjectQueryParams O(ECC_WorldStatic);
		TArray<AArcCharacterBase*> Out;
		if (First) Out.Add(First);
		for (AArcCharacterBase* C : EnemiesNear(&H, W, Me, Reach))
		{
			const FVector L = C->GetActorLocation();
			if (C == First || !C->IsWorthTargeting() || FVector::DotProduct((L - Me).GetSafeNormal2D(), Dir) < 0.3f) continue;
			if (C->bBoss || C->IsOutboard() || !W->LineTraceTestByObjectType(Eye, L, O, P)) Out.Add(C); // sinon, derrière un mur
		}
		return Out;
	}

	void Hook(AArcHero& H, const FArcAbility& A, const FVector& Dir, AArcCharacterBase* Aimed)
	{
		UWorld* W = H.GetWorld();
		AArcGameState* GS = ArcRules::GS(&H);
		const FVector Me = H.GetActorLocation(), Hand = Me + FVector(0, 0, 30.f);
		const FVector End = Me + Dir * A.Range;
		const FCollisionQueryParams P(SCENE_QUERY_STAT(ArcHookLos), false, &H);
		const FCollisionObjectQueryParams O(ECC_WorldStatic);

		// l'ennemi visé d'abord, sinon le premier sur la ligne ; les autres crochets prennent ceux qui sont devant
		TArray<AArcCharacterBase*> Hooked, Front;
		for (AArcCharacterBase* C : EnemiesNear(&H, W, Me, A.Range))
		{
			const FVector L = C->GetActorLocation();
			if (!C->IsWorthTargeting() || (!C->bBoss && !C->IsOutboard() && W->LineTraceTestByObjectType(Hand, L, O, P))) continue; // derrière un mur
			const bool bOnLine = FVector::Dist2D(FMath::ClosestPointOnSegment(L, Me, End), L) < A.Radius + C->GetSimpleCollisionRadius();
			if (Hooked.Num() == 0 && (Aimed ? C == Aimed : bOnLine)) Hooked.Add(C);
			else if (FVector::DotProduct((L - Me).GetSafeNormal2D(), Dir) > 0.3f) Front.Add(C);
		}
		for (AArcCharacterBase* C : Front)
		{
			if (Hooked.Num() == 0 || Hooked.Num() >= FMath::Max(1, A.Count)) break;
			Hooked.Add(C);
		}
		if (Hooked.Num() == 0)
		{
			if (GS) GS->MulticastChain(Hand, End + FVector(0, 0, 30.f), A.Color);
			return;
		}

		for (int32 i = 0; i < Hooked.Num(); ++i)
		{
			AArcCharacterBase* C = Hooked[i];
			const FVector To = C->GetActorLocation();
			if (GS) GS->MulticastChain(Hand, To, A.Color);
			FArcHit Hit;
			Hit.Damage = A.Damage * H.GetDamageScale();
			Hit.Element = A.Element;
			Hit.bHeavy = A.bHeavy;
			Hit.Stun = A.Stun;
			Hit.Bleed = A.Bleed;
			Hit.Mark = A.Mark;
			Hit.From = Me;
			C->ReceiveHit(Hit, &H);
			if (C->IsOutboard()) // on ne s'élance pas hors du train : c'est lui qui vient
			{
				C->Unseat();
				continue;
			}
			const bool bAnchored = C->bBoss || C->BaseSpeed <= 0.f;
			if (!A.Perk.bZip && !bAnchored)
			{
				PullTo(C, Me + Dir * 60.f, 1.f);
				continue;
			}
			if (i == 0) H.Zip(A, (To - Me).GetSafeNormal2D(), float(FVector::Dist2D(To, Me)) - C->GetSimpleCollisionRadius() - 130.f, C);
		}
	}

	void StartStance(AArcHero& H, const FArcAbility& A)
	{
		H.PerkState.Stance = A;
		H.PerkState.Stored = 0.f;
		H.PerkState.StanceUntil = Arc::Now(&H) + A.SelfStatusDur;
		if (AArcGameState* GS = ArcRules::GS(&H)) GS->MulticastBurst(H.GetActorLocation() + FVector(0, 0, 40.f), 110.f, A.Color);
	}

	void Absorb(AArcHero& H, float Amount)
	{
		if (H.PerkState.Stance.Perk.Riposte > 0.f) H.PerkState.Stored += Amount;
	}

	void BlessedStrike(AArcHero& H, const FVector& Dir, float Reach)
	{
		if (!H.PerkState.Stance.Perk.bBless) return;
		const FArcAbility A = H.PerkState.Stance;
		const FVector Me = H.GetActorLocation();
		NovaAt(H, A, Me + Dir * Reach * 0.6f, H.GetDamageScale());
		if (A.Heal <= 0.f) return;
		for (AArcCharacterBase* C : ArcRules::CharactersIn(H.GetWorld(), Me, FMath::Max(A.Radius, 500.f), 300.f))
		{
			if (!H.IsEnemyOf(C)) AArcPlayerState::CreditHeal(&H, C, C->Heal(A.Heal));
		}
	}

	void TickStance(AArcHero& H)
	{
		FArcPerkState& S = H.PerkState;
		if (!S.Stance.IsValid() || Arc::Now(&H) < S.StanceUntil) return;
		FArcAbility A = S.Stance;
		const float Stored = S.Stored;
		S.DropStance();
		if (A.Perk.Riposte <= 0.f) return;
		if (A.Perk.bRiposteHeal)
		{
			if (Stored > 0.f) H.Heal(Stored);
			return;
		}
		// NovaAt compte déjà la force du héros : les coups encaissés, eux, sont rendus tels quels
		const float DS = H.GetDamageScale();
		A.Damage += Stored * A.Perk.Riposte / FMath::Max(0.01f, DS);
		NovaAt(H, A, H.GetActorLocation(), DS);
		if (AArcGameState* GS = ArcRules::GS(&H)) GS->MulticastBurst(H.GetActorLocation(), 170.f, A.Color);
	}

	void Implode(AArcCharacterBase* Src, const FArcAbility& A, const FVector& Loc, float DmgScale)
	{
		if (!Src) return;
		UWorld* W = Src->GetWorld();
		for (AArcCharacterBase* C : EnemiesNear(Src, W, Loc, A.ExplodeRadius * 1.6f)) PullTo(C, Loc, A.Perk.Pull);
		const TWeakObjectPtr<AArcCharacterBase> Weak(Src);
		FTimerHandle T;
		W->GetTimerManager().SetTimer(T, FTimerDelegate::CreateWeakLambda(Src, [Weak, W, A, Loc, DmgScale]()
		{
			FScope Scope(&A);
			ArcRules::Explode(W, Loc, A.ExplodeRadius, A.ExplodeDamage * DmgScale, A.Element, Weak.Get(), A.Stun);
			if (A.Perk.Split > 0) Split(Weak.Get(), A, Loc, DmgScale, {});
		}), 0.45f, false);
	}

	void Split(AArcCharacterBase* Src, const FArcAbility& A, const FVector& Loc, float DmgScale, const TSet<TWeakObjectPtr<AArcCharacterBase>>& Skip)
	{
		UWorld* W = Src ? Src->GetWorld() : nullptr;
		if (!W) return;
		FArcAbility S = A;
		S.Perk = FArcPerk();
		S.Count = 1;
		S.Damage = 0.55f * FMath::Max(A.Damage, A.ExplodeDamage);
		S.Size = A.Size * (A.bArrow ? 0.65f : 0.4f);
		S.Speed = 1500.f;
		S.Life = 0.6f;
		S.ExplodeRadius = 0.f;
		S.bLeaveZone = false;
		S.bPierce = false;
		S.Bounces = 0;
		S.Stun = 0.f;
		TArray<AArcCharacterBase*> Near = EnemiesNear(Src, W, Loc, 900.f);
		Near.RemoveAll([&Skip](AArcCharacterBase* C) { return Skip.Contains(C); });
		const FVector From(Loc.X, Loc.Y, ArcRules::GroundPoint(W, Loc).Z + 70.f);
		const float Turn = FMath::FRandRange(0.f, 360.f);
		for (int32 i = 0; i < A.Perk.Split; ++i)
		{
			// d'abord un éclat par ennemi voisin, les autres en couronne
			FVector D = FRotator(0, Turn + 360.f * i / A.Perk.Split, 0).Vector();
			AArcCharacterBase* C = Near.IsValidIndex(i) ? Near[i] : nullptr;
			if (C) D = (C->GetActorLocation() - From).GetSafeNormal();
			if (D.IsNearlyZero()) D = FVector::ForwardVector;
			AArcProjectile::Launch(W, S, From, D, Src, DmgScale, false, C, C ? 240.f : 0.f, &Skip);
		}
	}

	void Caught(AArcHero& H, const FArcAbility& A)
	{
		const int32 Slot = SlotOf(H, A.Id);
		if (Slot == INDEX_NONE) return;
		const float Left = H.GetCooldownLeft(Slot);
		if (Left > 0.f) H.SetReady(Slot, Arc::Now(&H) + Left * 0.5f);
	}

	void TagZone(AArcZone& Z)
	{
		// seulement la zone du sort lui-même, pas la flaque ou le feu qu'il laisse en plus
		if (!Spell || Spell->Form != EArcForm::Zone || Spell->ZoneKind != Z.Kind) return;
		Z.Perk = Spell->Perk;
		if (Z.Perk.bFollow || Z.Perk.bSeek)
		{
			Z.SetReplicateMovement(true);
			Z.SetNetUpdateFrequency(20.f);
		}
	}

	void TickZone(AArcZone& Z, float Dt)
	{
		const FVector L = Z.GetActorLocation();
		FVector To = L;
		if (Z.Perk.bFollow)
		{
			const AArcCharacterBase* Src = Z.Source.Get();
			if (!Src || Src->IsDead()) return;
			To = Src->GetActorLocation();
		}
		else if (!Z.bHeld && (Z.Perk.bSeek || Z.Kind == EArcZoneKind::StormCloud)) // l'orage dérive toujours un peu vers les ennemis ; accroché à ses cibles, il les suit déjà ; bSeek l'envoie seulement chercher la suivante plus loin
		{
			const TArray<AArcCharacterBase*> Near = EnemiesNear(Z.Source.Get(), Z.GetWorld(), L, 1600.f);
			if (Near.Num() == 0) return;
			FVector D = Near[0]->GetActorLocation() - L;
			D.Z = 0;
			To = L + D.GetClampedToMaxSize((Z.Perk.bSeek ? 260.f : 100.f) * Dt);
		}
		else return;
		if (FVector::Dist2D(To, L) < 1.f) return;
		Z.SetActorLocation(ArcRules::GroundPoint(Z.GetWorld(), FVector(To.X, To.Y, L.Z)));
	}

	void EndZone(AArcZone& Z)
	{
		if (Z.Perk.EndBlast <= 0.f) return;
		const AArcHero* H = Cast<AArcHero>(Z.Source.Get());
		UWorld* W = Z.GetWorld();
		const FVector L = Z.Held.Num() > 0 && Z.Held[0] ? Z.Held[0]->GetActorLocation() : Z.GetActorLocation();
		if (AArcGameState* GS = ArcRules::GS(&Z))
		{
			GS->MulticastBurst(L + FVector(0, 0, 60), 130.f, FLinearColor(1.f, 0.88f, 0.5f));
		}
		for (AArcCharacterBase* C : EnemiesNear(Z.Source.Get(), W, L, Z.Perk.EndBlastRadius))
		{
			FArcHit Hit;
			Hit.Damage = Z.Perk.EndBlast * (H ? H->GetDamageScale() : 1.f);
			Hit.Stun = Z.Perk.EndBlastStun;
			Hit.From = L;
			C->ReceiveHit(Hit, Z.Source.Get());
		}
	}
}
