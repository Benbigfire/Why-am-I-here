#include "ArcHeroAnim.h"
#include "ArcHero.h"
#include "ArcIntro.h"
#include "ArcModel.h"
#include "GameFramework/CharacterMovementComponent.h"

static_assert(int32(ArcHeroPose::NumFaces) == int32(EArcFace::Count), "mêmes expressions, dans le même ordre");

UArcHeroAnim* UArcHeroAnim::For(AActor* Owner, const TCHAR* Model)
{
	AArcHero* Hero = Cast<AArcHero>(Owner);
	if (!Hero) return nullptr;
	int32 Class = INDEX_NONE;
	const TCHAR* Names[] = { TEXT("guerrier"), TEXT("mage"), TEXT("clerc"), TEXT("archer") };
	for (int32 i = 0; i < ArcHeroPose::NumHeros; ++i)
	{
		if (FCString::Strcmp(Names[i], Model) == 0) Class = i;
	}
	if (Class == INDEX_NONE) return nullptr;

	UArcHeroAnim* A = Hero->FindComponentByClass<UArcHeroAnim>();
	if (!A)
	{
		A = NewObject<UArcHeroAnim>(Hero);
		A->RegisterComponent();
	}
	if (A->ModelName != Model)
	{
		A->ModelName = Model;
		A->Animator.Reset(ArcHeroPose::EHero(Class));
		A->LastCooldowns.Reset();
		A->LastHealth = -1.f;
	}
	return A;
}

bool UArcHeroAnim::Play(const FString& Id)
{
	return Animator.Play(TCHAR_TO_UTF8(*Id));
}

bool UArcHeroAnim::Watch(float Dt, const FArcPose& Pose)
{
	const AArcHero* Hero = Cast<AArcHero>(GetOwner());
	if (!Hero) return false;
	bool bCue = false;
	SinceCast += Dt;
	SinceDodge += Dt;

	// Sort lancé : sa recharge vient de repartir. Le joueur local et le serveur la connaissent.
	const TArray<FArcAbility>& Abilities = Hero->GetKit().Abilities;
	const bool bFirst = LastCooldowns.Num() != Abilities.Num();
	if (bFirst) LastCooldowns.Init(0.f, Abilities.Num());
	for (int32 i = 0; i < Abilities.Num(); ++i)
	{
		const float Left = Hero->GetCooldownLeft(i);
		if (!bFirst && Abilities[i].IsValid() && Left > LastCooldowns[i] + 0.5f * Abilities[i].Cooldown)
		{
			if (!Play(Abilities[i].Id.ToString())) Play(TEXT("relique"));
			SinceCast = 0.f;
			bCue = true;
		}
		LastCooldowns[i] = Left;
	}
	// Héros d'un autre joueur vu par un client : le serveur envoie le numéro du sort.
	const bool bStriking = Pose.Back > 0.f || Pose.Strike > 0.f;
	if (bStriking && !bWasStriking && !Hero->HasAuthority() && !Hero->IsLocallyControlled() && Abilities.Num() > 0)
	{
		const int32 Slot = Abilities.IsValidIndex(Hero->GetLastCastSlot()) ? Hero->GetLastCastSlot() : 0;
		if (!Play(Abilities[Slot].Id.ToString())) Play(TEXT("relique"));
		SinceCast = 0.f;
		bCue = true;
	}
	bWasStriking = bStriking;

	const FVector Vel = Hero->GetVelocity();
	const FVector Local = Hero->GetActorRotation().UnrotateVector(Vel);
	const UCharacterMovementComponent* Movement = Hero->GetCharacterMovement();
	const float MaxSpeed = FMath::Max(100.f, Hero->BaseSpeed * Hero->SpeedMul);

	// Coup reçu : la vie baisse d'un coup (les brûlures lentes ne font pas sursauter).
	const float Health = Hero->GetHealthPct();
	if (LastHealth >= 0.f && LastHealth - Health > 0.02f && !Hero->IsDead())
	{
		Animator.Hurt(float(LastHealth - Health) * 4.f);
		bCue = true;
	}
	LastHealth = Health;

	// Roulade : bien plus vite que la course, au sol, sans sort ni recul en cours.
	const float Speed = float(Vel.Size2D());
	if (Speed > 1400.f && Movement->IsMovingOnGround() && SinceCast > 0.5f && SinceDodge > 0.6f && Pose.Face != EArcFace::Touche)
	{
		Play(TEXT("roulade"));
		SinceDodge = 0.f;
		bCue = true;
	}

	const int32 Level = Hero->GetLevel();
	if (LastLevel > 0 && Level > LastLevel && SinceCast > 0.5f)
	{
		Play(TEXT("victoire"));
		bCue = true;
	}
	LastLevel = Level;

	const float Yaw = float(Hero->GetActorRotation().Yaw);
	const float Turn = FMath::FindDeltaAngleDegrees(LastYaw, Yaw) / FMath::Max(Dt, 0.001f);
	LastYaw = Yaw;

	if (Hero->IsDead() != Input.bDead) bCue = true;
	Input.VelForward = float(Local.X);
	Input.VelRight = float(Local.Y);
	Input.VelUp = float(Vel.Z);
	Input.MaxSpeed = MaxSpeed;
	Input.TurnRate = FMath::Clamp(Turn, -900.f, 900.f);
	Input.Health = Health;
	Input.Wake = AArcIntro::WakeAlpha(GetWorld());
	Input.bSwimming = Movement->IsSwimming() || Hero->IsInDeepWater();
	Input.bSinking = Hero->IsSinking();
	Input.bAirborne = Movement->IsFalling();
	Input.bStunned = Hero->HasStatus(EArcStatus::Stunned);
	Input.bFrozen = Hero->HasStatus(EArcStatus::Frozen);
	Input.bFrenzy = Hero->HasStatus(EArcStatus::Frenzy);
	Input.bDead = Hero->IsDead();
	return bCue;
}

const TArray<FArcHeroPiece>& UArcHeroAnim::Evaluate(float Dt)
{
	using namespace ArcHeroPose;
	// La racine n'existe pas dans le modèle : on la reporte sur les trois morceaux sans parent (corps et jambes).
	static const TCHAR* Names[] = { nullptr, TEXT("corps"), TEXT("tete"), TEXT("visage"), TEXT("bras_g"), TEXT("bras_d"), TEXT("arme"), TEXT("bouclier"), TEXT("jambe_g"), TEXT("jambe_d") };
	static_assert(UE_ARRAY_COUNT(Names) == NumJoints, "un nom par morceau");

	const FResult& R = Animator.Update(Dt, Input);
	Face = int32(R.Face);

	const auto ToQuat = [](const FRot& Q) { return FQuat(Q.X, Q.Y, Q.Z, Q.W); };
	const auto ToVector = [](const FVec& V) { return FVector(V.X, V.Y, V.Z); };
	const FQuat RootRot = ToQuat(R.Parts[Racine].Rot);
	const FVector RootLoc = ToVector(R.Parts[Racine].Loc);
	const FVector RootScale = ToVector(R.Parts[Racine].Scale);

	Pieces.SetNum(NumJoints - 1);
	for (int32 i = 1; i < NumJoints; ++i)
	{
		FArcHeroPiece& P = Pieces[i - 1];
		P.Name = Names[i];
		FQuat Rot = ToQuat(R.Parts[i].Rot);
		FVector Loc = ToVector(R.Parts[i].Loc);
		FVector Scale = ToVector(R.Parts[i].Scale);
		if (i == Corps || i == JambeG || i == JambeD)
		{
			const FVector Pivot = ToVector(RootPivot(EHero(Animator.GetHero()), i));
			Loc = RootLoc + RootRot.RotateVector((Pivot + Loc) * RootScale) - Pivot;
			Rot = RootRot * Rot;
			Scale *= RootScale;
		}
		P.Rot = Rot.Rotator();
		P.Offset = Loc;
		P.Scale = FVector(Scale.Y, Scale.X, Scale.Z); // le maillage importé regarde vers +Y
	}
	return Pieces;
}
