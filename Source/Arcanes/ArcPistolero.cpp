#include "ArcPistolero.h"
#include "ArcForge.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcHeroAnim.h"
#include "ArcModel.h"
#include "ArcMusic.h"
#include "ArcPerks.h"
#include "ArcPetard.h"
#include "ArcProjectile.h"
#include "ArcRules.h"
#include "ArcSound.h"
#include "ArcAim.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

UArcPistolero::UArcPistolero()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UArcPistolero::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UArcPistolero, bBlunder, COND_SkipOwner); // le joueur a déjà changé d'arme chez lui
}

AArcHero* UArcPistolero::Hero() const
{
	return Cast<AArcHero>(GetOwner());
}

bool UArcPistolero::CanUse() const
{
	const AArcHero* H = Hero();
	const FArcClassDef* C = H && !H->NeedsClassChoice() ? H->GetClassDef() : nullptr;
	return C && C->Id == TEXT("pistolero") && !H->bBare && !H->bRaw; // dans l'entremonde, il n'a pas encore retrouvé ses armes
}

// ------------------------------------------------------------------------------------------------
// Les deux armes
// ------------------------------------------------------------------------------------------------

void UArcPistolero::Switch()
{
	const AArcHero* H = Hero();
	if (!H || !CanUse() || H->IsDead()) return;
	const bool bOn = !bBlunder;
	if (!H->HasAuthority()) SetBlunder(bOn);
	ServerSetBlunder(bOn); // l'arme voulue, pas « l'autre » : les deux machines ne peuvent pas se croiser
}

void UArcPistolero::ServerSetBlunder_Implementation(bool bOn)
{
	if (CanUse() && bOn != bBlunder) SetBlunder(bOn);
}

void UArcPistolero::OnRep_Blunder()
{
	SetBlunder(bBlunder);
}

void UArcPistolero::SetBlunder(bool bOn)
{
	bBlunder = bOn;
	AArcHero* H = Hero();
	if (!H || !CanUse()) return;
	const double Ready = Guns.Take(bBlunder ? 1 : 0, Arc::Now(this));
	if (H->ReadyAt.IsValidIndex(0)) H->ReadyAt[0] = Ready;
	if (H->LocalReady.IsValidIndex(0)) H->LocalReady[0] = Ready;
	if (H->Kit.Abilities.IsValidIndex(0) && Revolver.IsValid())
	{
		Write(H->Kit.Abilities[0]);
	}
	ShowGuns(false);
	if (UArcHeroAnim* Anim = H->FindComponentByClass<UArcHeroAnim>()) Anim->Play(bBlunder ? TEXT("vers_tromblon") : TEXT("vers_revolver"));
	ArcSound::Cue(this, TEXT("bandit_arme"), H->GetActorLocation(), H->IsLocallyControlled() ? 0.8f : 0.4f);
}

void UArcPistolero::Keep(const FArcKit& Kit)
{
	const FArcClassDef* C = Hero() ? Hero()->GetClassDef() : nullptr;
	if (!C || C->Id != TEXT("pistolero") || !Kit.Abilities.IsValidIndex(0)) return;
	Revolver = Kit.Abilities[0];
	Guns.SetMags(ArcPisto::Bullets + Revolver.Perk.Mag, ArcPisto::Blasts + Revolver.Perk.Blasts);
	Guns.Now = bBlunder ? 1 : 0;
}

void UArcPistolero::ApplyTo(FArcKit& Kit)
{
	const AArcHero* H = Hero();
	const FArcClassDef* C = H ? H->GetClassDef() : nullptr;
	if (!C || C->Id != TEXT("pistolero") || !Kit.Abilities.IsValidIndex(0)) return;
	bForged = H->GetForge()->IsWorn();
	if (bForged) Made = Kit.Abilities[0];
	if (MadeSerial != H->GetForge()->WornSerial() || H->bRaw)
	{
		// il vient de choisir une arme à la table : c'est elle qu'il veut voir, pas le tromblon
		MadeSerial = H->GetForge()->WornSerial();
		if (bForged || H->bRaw)
		{
			bBlunder = false;
			Guns.Now = 0;
		}
	}
	if (!H->bRaw) Write(Kit.Abilities[0]);
}

void UArcPistolero::KeepForged(const TArray<UStaticMeshComponent*>& Parts)
{
	ForgedParts.Reset();
	for (UStaticMeshComponent* P : Parts) ForgedParts.Add(P);
}

FArcKit UArcPistolero::Plain(const FArcKit& Kit) const
{
	FArcKit K = Kit;
	if (CanUse() && Revolver.IsValid() && K.Abilities.IsValidIndex(0)) K.Abilities[0] = Revolver;
	return K;
}

void UArcPistolero::Write(FArcAbility& A) const
{
	if (!Counts())
	{
		A = Made;
		return;
	}
	// Tout vient du revolver : élément, dégâts gagnés et cadence changés par les cartes et les objets valent pour les deux armes.
	A = Revolver;
	if (!bBlunder)
	{
		if (A.Perk.bAkimbo) A.Id = TEXT("akimbo");
		return;
	}
	const bool bWide = A.Perk.Blasts > 0;
	A.Id = TEXT("tromblon");
	A.Name = TEXT("Tromblon");
	A.Desc = TEXT("Une gerbe de plombs : terrible de près, sans effet de loin.");
	A.Cooldown *= A.Perk.bAkimbo ? 2.9f : 2.3f; // deux revolvers tirent plus vite, pas le tromblon
	A.Windup = 0.11f;
	A.Damage *= A.Perk.bAkimbo ? 0.75f : 0.45f; // par plomb
	A.Count = bWide ? 9 : 7;
	A.SpreadDeg = 8.f;
	A.Speed = 3400.f;
	A.Life = 0.15f;                             // environ cinq mètres
	A.Size *= 0.8f;
	A.Push = 170.f;                             // par plomb aussi : à bout portant, il envoie valser
	A.Perk.bAkimbo = false;
}

FName UArcPistolero::OtherId() const
{
	if (!bBlunder) return TEXT("tromblon");
	if (bForged) return Made.Id;
	return Revolver.Perk.bAkimbo ? TEXT("akimbo") : TEXT("revolver");
}

void UArcPistolero::ShowGuns(bool bBare) const
{
	const AArcHero* H = Hero();
	if (!H || !H->Model || H->ClassId != TEXT("pistolero")) return;
	const bool bTwo = Revolver.Perk.bAkimbo && !bForged, bMade = bForged && ForgedParts.Num() > 0;
	auto Set = [H](const TCHAR* Name, bool bOn, bool bGun)
	{
		UStaticMeshComponent* P = H->Model->Piece(Name);
		if (!P) return;
		P->SetVisibility(bOn, true);
		if (bGun && H->Model->WeaponMID) P->SetMaterial(0, H->Model->WeaponMID); // elles prennent la couleur de l'élément, comme la première
	};
	Set(TEXT("arme"), !bBare && !bBlunder && !bMade, false);
	Set(TEXT("revolver_g"), !bBare && !bBlunder && bTwo, true);
	Set(TEXT("tromblon_dos"), !bBare && !bBlunder, true);
	Set(TEXT("tromblon_main"), !bBare && bBlunder, true);
	Set(TEXT("revolver_etui"), !bBare && (bBlunder || bMade), true); // il garde son revolver sur lui
	Set(TEXT("banane"), !bTwo || bBare, false); // le second revolver prend sa place
	for (const TWeakObjectPtr<UStaticMeshComponent>& P : ForgedParts) if (P.IsValid()) P->SetVisibility(!bBare && !bBlunder, true);
}

// ------------------------------------------------------------------------------------------------
// Chargeurs
// ------------------------------------------------------------------------------------------------

int32 UArcPistolero::Loaded(bool bOther) const
{
	if (bForged && bOther == bBlunder) return 1; // l'arme fabriquée : toujours prête
	return Guns.Loaded(bOther ? 1 - Guns.Now : Guns.Now, Arc::Now(this));
}

int32 UArcPistolero::MagSize(bool bOther) const
{
	if (bForged && bOther == bBlunder) return 0;
	return Guns.Gun[bOther ? 1 - Guns.Now : Guns.Now].Mag;
}

float UArcPistolero::Wait(int32 Slot, float Rest) const
{
	return Slot == 0 && CanUse() && Counts() ? Guns.Wait(Arc::Now(this), Rest) : Rest;
}

void UArcPistolero::Fired(int32 Slot, float Rest)
{
	if (Slot != 0 || !CanUse()) return;
	FiredWith = Counts() ? Guns.Now : INDEX_NONE;
	if (FiredWith == INDEX_NONE)
	{
		Guns.Held().CoolUntil = Arc::Now(this) + Rest; // changer deux fois d'arme ne saute pas son repos
		return;
	}
	if (!Guns.Fire(Arc::Now(this), Rest) || !GetOwner()->HasAuthority()) return;
	// vide : s'il garde cette arme en main, on le voit recharger une fois le coup parti
	FTimerHandle T;
	GetWorld()->GetTimerManager().SetTimer(T, FTimerDelegate::CreateWeakLambda(this, [this, Which = FiredWith]()
	{
		const AArcHero* H = Hero();
		if (H && CanUse() && H->CanAct() && !H->IsCasting() && Guns.Now == Which && Loaded(false) == 0) MulticastGesture(TEXT("recharge"));
	}), FMath::Max(0.05f, Rest), false);
}

void UArcPistolero::Refund(int32 Slot)
{
	if (Slot != 0 || !CanUse()) return;
	if (FiredWith != INDEX_NONE) Guns.Refund(FiredWith);
	else Guns.Gun[0].CoolUntil = 0.0;
}

void UArcPistolero::MulticastGesture_Implementation(FName Id)
{
	const AArcHero* H = Hero();
	if (!H || GetNetMode() == NM_DedicatedServer) return;
	if (H->IsLocallyControlled() && (H->IsCasting() || Loaded(false) > 0)) return; // il a déjà changé d'arme chez lui
	if (UArcHeroAnim* Anim = H->FindComponentByClass<UArcHeroAnim>()) Anim->Play(*Id.ToString());
	ArcSound::Cue(this, TEXT("bandit_arme"), H->GetActorLocation(), H->IsLocallyControlled() ? 0.7f : 0.35f, 1.2f);
}

// ------------------------------------------------------------------------------------------------
// Dynamite commandée
// ------------------------------------------------------------------------------------------------

bool UArcPistolero::Detonate(int32 Slot)
{
	AArcHero* H = Hero();
	if (!H || !CanUse() || !H->CanAct() || !H->Kit.Abilities.IsValidIndex(Slot)) return false;
	const FArcAbility& A = H->Kit.Abilities[Slot];
	if (A.Form != EArcForm::Bomb || !A.Perk.bRemote || !AArcPetard::Waiting(*H)) return false;
	if (UArcHeroAnim* Anim = H->FindComponentByClass<UArcHeroAnim>()) Anim->Play(TEXT("detonation"));
	ServerDetonate();
	return true;
}

bool UArcPistolero::AutoDetonate()
{
	const AArcHero* H = Hero();
	if (!H || !CanUse()) return false;
	for (int32 i = 1; i < H->Kit.Abilities.Num(); ++i)
	{
		if (H->Kit.Abilities[i].Form != EArcForm::Bomb || !H->Kit.Abilities[i].Perk.bRemote) continue;
		const AArcPetard* P = AArcPetard::Waiting(*H);
		return P && P->HasPrey(*H) && Detonate(i);
	}
	return false;
}

void UArcPistolero::ServerDetonate_Implementation()
{
	const AArcHero* H = Hero();
	if (H && H->CanAct()) AArcPetard::BlowAll(*H);
}

// ------------------------------------------------------------------------------------------------
// Tirs (serveur)
// ------------------------------------------------------------------------------------------------

void UArcPistolero::ShotAt(const FArcAbility& A, const FVector& From, FVector Dir, AArcCharacterBase* Target) const
{
	if (Target)
	{
		const FVector D = Target->GetActorLocation() - From;
		if (!D.IsNearlyZero()) Dir = D.GetSafeNormal();
	}
	AArcHero* H = Hero();
	AArcProjectile::Launch(GetWorld(), A, From, Dir, H, H->GetDamageScale(), false, Target, Target ? FArcAimTuning().BendDegPerSec : 0.f);
}

bool UArcPistolero::Shoot(const FArcAbility& A, const FVector& Origin, const FVector& Dir, AArcCharacterBase* Target)
{
	AArcHero* H = Hero();
	if (!H) return false;
	const float Reach = FMath::Min(1500.f, A.Speed * A.Life);
	if (A.Id == TEXT("tromblon"))
	{
		// les plombs gardent leur éventail ; celui du milieu porte l'élément, sinon un seul coup de glace gèlerait déjà
		float Rise = 0.f;
		if (Target)
		{
			const FVector D = Target->GetActorLocation() - Origin;
			if (FMath::Abs(D.Z) > 70.f) Rise = FMath::Clamp(float(D.Z) / FMath::Max(80.f, float(D.Size2D())), Target->IsOutboard() ? -3.f : -0.7f, 0.7f);
		}
		const int32 Mid = A.Count / 2;
		for (int32 i = 0; i < A.Count; ++i)
		{
			FArcAbility Pellet = A;
			if (i != Mid) Pellet.Element = EArcElement::None;
			Pellet.Speed *= FMath::FRandRange(0.9f, 1.1f);
			FVector D = Dir.RotateAngleAxis((i - Mid) * A.SpreadDeg, FVector::UpVector);
			D.Z = Rise;
			ShotAt(Pellet, Origin, D.GetSafeNormal(), nullptr);
		}
		if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastBurst(Origin + Dir * 60.f, 60.f, A.Color);
		return true;
	}
	if (A.Id == TEXT("akimbo"))
	{
		// une balle par main ; la seconde va chercher un autre ennemi s'il y en a un
		const TArray<AArcCharacterBase*> Foes = ArcPerks::InFront(*H, Dir, Reach, Target);
		AArcCharacterBase* Second = Target;
		for (AArcCharacterBase* C : Foes) if (C != Target) { Second = C; break; }
		const FVector Side = FVector::CrossProduct(FVector::UpVector, Dir) * 26.f;
		ShotAt(A, Origin + Side, Dir, Target);
		ShotAt(A, Origin - Side, Dir, Second);
		return true;
	}
	if (A.Id == TEXT("barillet"))
	{
		const TWeakObjectPtr<AArcCharacterBase> First(Target);
		for (int32 i = 0; i < A.Count; ++i)
		{
			auto One = [this, A, First, Reach, i]()
			{
				AArcHero* Me = Hero();
				if (!Me || !Me->CanAct()) return;
				const ArcPerks::FScope Scope(&A);
				const FVector Fwd = Me->GetActorForwardVector().GetSafeNormal2D();
				const TArray<AArcCharacterBase*> Foes = ArcPerks::InFront(*Me, Fwd, Reach, First.IsValid() && !First->IsDead() ? First.Get() : nullptr);
				const FVector D = Fwd.RotateAngleAxis(FMath::FRandRange(-5.f, 5.f), FVector::UpVector);
				ShotAt(A, Me->GetActorLocation() + Fwd * 50.f + FVector(0, 0, 25.f), D, Foes.Num() > 0 ? Foes[i % Foes.Num()] : nullptr);
				AArcGameState* GS = i > 0 ? ArcRules::GS(Me) : nullptr; // le premier coup s'entend déjà (ArcVoix)
				if (GS) GS->MulticastCue(TEXT("revolver"), Me->GetActorLocation(), 0.7f);
			};
			if (i == 0) { One(); continue; }
			FTimerHandle T;
			GetWorld()->GetTimerManager().SetTimer(T, FTimerDelegate::CreateWeakLambda(this, One), 0.08f * i, false);
		}
		return true;
	}
	return false;
}

void UArcPistolero::HighNoon(const FArcAbility& A)
{
	AArcHero* H = Hero();
	if (!H) return;
	UWorld* W = GetWorld();
	const FCollisionQueryParams P(SCENE_QUERY_STAT(ArcNoonLos), false, H);
	const FCollisionObjectQueryParams O(ECC_WorldStatic);
	auto Round = [this, A, W, P, O]()
	{
		AArcHero* Me = Hero();
		if (!Me || Me->IsDead()) return;
		const ArcPerks::FScope Scope(&A);
		const FVector From = Me->GetActorLocation() + FVector(0, 0, 40.f);
		TArray<AArcCharacterBase*> Foes;
		for (TActorIterator<AArcCharacterBase> It(W); It; ++It)
		{
			AArcCharacterBase* C = *It;
			const FVector L = C->GetActorLocation();
			if (C->IsDead() || !Me->IsEnemyOf(C) || !C->IsWorthTargeting() || FVector::Dist2D(L, From) > A.Range) continue;
			if (C->bBoss || C->IsOutboard() || !W->LineTraceTestByObjectType(From, L, O, P)) Foes.Add(C); // sinon, derrière un mur
		}
		Foes.Sort([A, From](const AArcCharacterBase& X, const AArcCharacterBase& Y)
		{
			if (A.Perk.bDuel) return X.GetHealth() > Y.GetHealth();
			return FVector::DistSquared2D(X.GetActorLocation(), From) < FVector::DistSquared2D(Y.GetActorLocation(), From);
		});
		const int32 N = FMath::Min(Foes.Num(), A.Perk.bDuel ? 1 : 14);
		for (int32 i = 0; i < N; ++i)
		{
			const FVector D = (Foes[i]->GetActorLocation() - From).GetSafeNormal();
			ShotAt(A, From + FVector(D.X, D.Y, 0.f) * 50.f, D, Foes[i]);
		}
	};
	Round();
	for (int32 i = 1; i < A.Hits; ++i)
	{
		FTimerHandle T;
		W->GetTimerManager().SetTimer(T, FTimerDelegate::CreateWeakLambda(this, Round), 0.35f * i, false);
	}
}

void UArcPistolero::Kickback(const FArcAbility& A, const FVector& Dir)
{
	AArcHero* H = Hero();
	if (!H) return;
	if (A.Perk.bReload && CanUse())
	{
		Guns.Fill();
		H->SetReady(0, Arc::Now(this) + 0.2);
		ClientFill();
	}
	if (A.Perk.Recoil <= 0.f || H->GetMusic()->IsEchoing()) return; // la guitare qui rejoue ce sort garde les pieds au sol
	H->LaunchCharacter(-Dir * A.Perk.Recoil + FVector(0, 0, 420.f), true, true);
}

void UArcPistolero::ClientFill_Implementation()
{
	Guns.Fill();
}
