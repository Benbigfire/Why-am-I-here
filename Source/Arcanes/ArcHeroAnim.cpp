#include "ArcHeroAnim.h"
#include "ArcGuard.h"
#include "ArcNecro.h"
#include "ArcVoie.h"
#include "ArcArena.h"
#include "ArcHero.h"
#include "ArcEntremonde.h"
#include "ArcForge.h"
#include "ArcIntro.h"
#include "ArcModel.h"
#include "ArcRules.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarArcHeroStyle(TEXT("arc.StyleHeros"), int32(ArcHeroPose::Comedien),
	TEXT("Style de mouvement des héros : 0 = d'origine, 1 = moelleux, 2 = nerveux, 3 = comédien (choix de Benjamin)."));

static_assert(int32(ArcHeroPose::NumFaces) == int32(EArcFace::Count), "mêmes expressions, dans le même ordre");

namespace
{
	/** Rang du modèle dans ArcHeroPose::EHero, ou INDEX_NONE si ce n'est pas un héros jouable. */
	int32 HeroModelIndex(const TCHAR* Model)
	{
		static const TCHAR* Names[] = { TEXT("guerrier"), TEXT("mage"), TEXT("clerc"), TEXT("archer"), TEXT("necromancien"), TEXT("musicien"), TEXT("pistolero") };
		static_assert(UE_ARRAY_COUNT(Names) == ArcHeroPose::NumHeros, "un nom de modèle par héros animé");
		if (FCString::Stricmp(Model, TEXT("neutre")) == 0) return 0; // le héros de l'entremonde : les gestes et les articulations du guerrier
		for (int32 i = 0; i < ArcHeroPose::NumHeros; ++i)
		{
			if (FCString::Stricmp(Names[i], Model) == 0) return i; // un FName ne garde pas ses majuscules dans le jeu empaqueté
		}
		return INDEX_NONE;
	}
}

bool UArcHeroAnim::IsHeroModel(const TCHAR* Model)
{
	return HeroModelIndex(Model) != INDEX_NONE;
}

UArcHeroAnim* UArcHeroAnim::For(AActor* Owner, const TCHAR* Model)
{
	AArcHero* Hero = Cast<AArcHero>(Owner);
	if (!Hero) return nullptr;
	const int32 Class = HeroModelIndex(Model);
	if (Class == INDEX_NONE) return nullptr;

	UArcHeroAnim* A = Hero->FindComponentByClass<UArcHeroAnim>();
	if (!A)
	{
		A = NewObject<UArcHeroAnim>(Hero);
		A->RegisterComponent();
	}
	const int32 Wanted = FMath::Clamp(CVarArcHeroStyle.GetValueOnGameThread(), 0, int32(ArcHeroPose::NumStyles) - 1);
	if (A->ModelName != Model || A->Style != Wanted)
	{
		A->ModelName = Model;
		A->Style = Wanted;
		A->Animator.Reset(ArcHeroPose::EHero(Class), ArcHeroPose::EStyle(Wanted));
		A->LastJump = Hero->GetJumpSerial();
		A->LastCast = Hero->GetCastSerial();
		A->LastHealth = -1.f;
	}
	return A;
}

bool UArcHeroAnim::Play(const FString& Id, float Windup)
{
	bPlayed = Animator.Play(TCHAR_TO_UTF8(*Id.ToLower()), Windup);
	return bPlayed;
}

bool UArcHeroAnim::Watch(float Dt, const FArcPose& Pose)
{
	const AArcHero* Hero = Cast<AArcHero>(GetOwner());
	if (!Hero) return false;
	bool bCue = bPlayed;
	bPlayed = false;
	SinceDash += Dt;
	SinceDodge += Dt;

	// Sort commencé : le geste est calé pour frapper à la fin de la préparation, quand l'effet part.
	if (Hero->GetCastSerial() != LastCast)
	{
		LastCast = Hero->GetCastSerial();
		const FArcAbility& A = Hero->GetCastAbility();
		const float Windup = Hero->GetCastWindup();
		Reacting = 0.f;
		if (!(Style != 0 && Hero->IsAirCast() && Play(TEXT("saut_attaque"), Windup)) && !Play(A.Id.ToString(), Windup)) Play(TEXT("relique"), Windup);
		if (A.Form == EArcForm::Dash) SinceDash = 0.f;
		bCue = true;
	}
	else if (bWasCasting && !Hero->IsCasting() && !Hero->CanAct())
	{
		Animator.Stop(); // interrompu avant d'avoir frappé
		bCue = true;
	}
	bWasCasting = Hero->IsCasting();

	const FVector Vel = Hero->GetVelocity();
	const FVector Local = Hero->GetActorRotation().UnrotateVector(Vel);
	const UCharacterMovementComponent* Movement = Hero->GetCharacterMovement();
	const float MaxSpeed = FMath::Max(100.f, Hero->BaseSpeed * Hero->SpeedMul);

	// Coup reçu : la vie baisse d'un coup (les brûlures lentes ne font pas sursauter).
	const float Health = Hero->GetHealthPct();
	const bool bPaid = Hero->IsCasting() && Hero->GetCastAbility().LifeCost > 0.f; // la vie donnée pour un sort n'est pas un coup reçu
	if (LastHealth >= 0.f && LastHealth - Health > 0.02f && !Hero->IsDead() && !bPaid)
	{
		Animator.Hurt(float(LastHealth - Health) * 4.f);
		bCue = true;
	}
	LastHealth = Health;

	// Roulade : bien plus vite que la course, au sol, sans charge ni recul en cours.
	const float Speed = float(Vel.Size2D());
	if (Speed > 1400.f && Movement->IsMovingOnGround() && SinceDash > 1.f && SinceDodge > 0.6f && Pose.Face != EArcFace::Touche)
	{
		Play(TEXT("roulade"));
		SinceDodge = 0.f;
		bCue = true;
	}

	// Saut : à chaque héros le sien ; la pirouette de la roulade dans le style d'origine.
	if (Hero->GetJumpSerial() != LastJump)
	{
		LastJump = Hero->GetJumpSerial();
		SinceDodge = 0.f;
		Reacting = 0.f;
		if (!Hero->IsCasting()) Play(Style != 0 ? TEXT("saut") : TEXT("roulade"));
		bCue = true;
	}

	const int32 Level = Hero->GetLevel();
	if (LastLevel > 0 && Level > LastLevel && !Hero->IsCasting())
	{
		Play(TEXT("victoire"));
		bCue = true;
	}
	LastLevel = Level;

	const float Yaw = float(Hero->GetActorRotation().Yaw);
	const float Turn = FMath::FindDeltaAngleDegrees(LastYaw, Yaw) / FMath::Max(Dt, 0.001f);
	LastYaw = Yaw;

	const bool bGuard = Hero->GetGuard()->IsUp();
	if (Hero->IsDead() != Input.bDead || bGuard != Input.bGuard) bCue = true;
	Input.bGuard = bGuard;
	Input.bRide = Hero->GetNecro()->IsFlying() || Hero->GetVoie()->IsRiding();
	Input.VelForward = float(Local.X);
	Input.VelRight = float(Local.Y);
	Input.VelUp = float(Vel.Z);
	Input.MaxSpeed = MaxSpeed;
	Input.TurnRate = FMath::Clamp(Turn, -900.f, 900.f);
	Input.Health = Health;
	Input.Wake = FMath::Min(AArcIntro::WakeAlpha(GetWorld()), AArcEntremonde::WakeAlpha(GetWorld()));
	Input.Float = AArcEntremonde::FloatAlpha(GetWorld());
	Input.Raise = AArcEntremonde::RaiseAlpha(GetWorld());
	Input.bBliss = AArcEntremonde::IsBlissful(GetWorld());
	Input.bSwimming = Movement->IsSwimming() || Hero->IsInDeepWater();
	Input.bSinking = Hero->IsSinking();
	Input.bAirborne = Movement->IsFalling() || Hero->IsJumping() || AArcEntremonde::IsFlying(GetWorld());
	Input.bStunned = Hero->HasStatus(EArcStatus::Stunned) || Hero->HasStatus(EArcStatus::Staggered);
	Input.bDrunk = Hero->IsDrunk();
	Input.bFrozen = Hero->HasStatus(EArcStatus::Frozen);
	Input.bFrenzy = Hero->HasStatus(EArcStatus::Frenzy);
	Input.bDead = Hero->IsDead();
	if (Style != 0) WatchWorld(Dt, *Hero, Speed, Yaw);
	return bCue || bPlayed;
}

void UArcHeroAnim::React(const FString& Id, float Windup)
{
	const AArcHero* Hero = Cast<AArcHero>(GetOwner());
	if (Style == 0 || !Hero || Hero->IsCasting() || Hero->IsJumping() || !Hero->CanAct() || Hero->GetGuard()->IsUp() || Hero->GetNecro()->IsFlying()) return;
	if (Play(Id, Windup))
	{
		Reacting = 1.6f;
		SinceReact = 0.f;
	}
}

/** Ce que le héros voit et touche : ennemi proche, eau, bord d'un canal, mur. */
void UArcHeroAnim::WatchWorld(float Dt, const AArcHero& Hero, float Speed, float Yaw)
{
	SinceReact += Dt;
	const FVector At = Hero.GetActorLocation();
	const bool bCalm = !Hero.IsCasting() && !Hero.IsJumping() && !Hero.IsDead() && Input.Wake >= 1.f;

	// L'ennemi le plus proche, cherché cinq fois par seconde.
	LookWait -= Dt;
	if (LookWait <= 0.f)
	{
		LookWait = 0.2f;
		const AArcCharacterBase* Best = nullptr;
		float Near = 800.f;
		for (const AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), At, Near, 300.f))
		{
			const float D = float(FVector::Dist2D(C->GetActorLocation(), At));
			if (D >= Near || !Hero.IsEnemyOf(C)) continue;
			Near = D;
			Best = C;
		}
		if (Best && AloneFor > 4.f && Speed < 60.f && bCalm && SinceReact > 6.f) React(TEXT("surprise"));
		Watched = Best;
	}
	AloneFor = Watched.IsValid() ? 0.f : AloneFor + Dt;
	Input.LookK = 0.f;
	if (const AActor* Seen = Watched.Get())
	{
		const FVector To = Seen->GetActorLocation() - At;
		const float Side = float(FMath::FindDeltaAngleDegrees(double(Yaw), To.Rotation().Yaw));
		Input.LookYaw = Side;
		Input.LookK = FMath::Abs(Side) > 115.f ? 0.f : 1.f; // derrière lui : il ne se tord pas le cou
	}

	// L'eau : sur la pointe des pieds, puis il s'ébroue une fois au sec.
	Input.bWading = Hero.IsInWater() && !Input.bSwimming && !Input.bAirborne;
	if (Hero.IsInWater()) { WetFor += Dt; DryFor = 0.f; }
	else if (!Hero.IsJumping())
	{
		DryFor += Dt;
		if (WetFor > 0.4f && DryFor > 0.3f)
		{
			if (bCalm) React(TEXT("ebroue"));
			WetFor = 0.f;
		}
	}

	// Arrêté juste devant un canal : il mouline des bras.
	const FVector Ahead = At + Hero.GetActorForwardVector() * 70.f;
	const ArcMap::FMap& Map = AArcArena::Plan();
	Input.Edge = bCalm && Speed < 30.f && !Watched.IsValid() && Map.At(float(At.X), float(At.Y)) == ArcMap::ECell::Sol && Map.At(float(Ahead.X), float(Ahead.Y)) == ArcMap::ECell::Eau ? 1.f : 0.f;

	// Il court droit dans un mur. Jamais en plein combat, et pas à chaque fois.
	const UCharacterMovementComponent* Movement = Hero.GetCharacterMovement();
	if (bCalm && LastSpeed > 380.f && Speed < 120.f && SinceDodge > 1.f && SinceReact > 4.f && !Watched.IsValid() && Movement->IsMovingOnGround()
		&& Movement->GetCurrentAcceleration().Size2D() > 100.f)
	{
		React(TEXT("mur"), 0.05f);
	}
	LastSpeed = Speed;

	// Il repart : le jeu passe avant la comédie.
	if (Reacting > 0.f)
	{
		Reacting -= Dt;
		if (SinceReact > 0.15f && Speed > 150.f && WetFor <= 0.f && DryFor > 1.2f)
		{
			Animator.Stop();
			Reacting = 0.f;
		}
	}
}

const TArray<FArcHeroPiece>& UArcHeroAnim::Evaluate(float Dt)
{
	using namespace ArcHeroPose;
	// La racine n'existe pas dans le modèle : on la reporte sur les trois morceaux sans parent (corps et jambes).
	static const TCHAR* Names[] = { nullptr, TEXT("corps"), TEXT("tete"), TEXT("visage"), TEXT("bras_g"), TEXT("bras_d"), TEXT("arme"), TEXT("bouclier"), TEXT("jambe_g"), TEXT("jambe_d") };
	static_assert(UE_ARRAY_COUNT(Names) == NumJoints, "un nom par morceau");

	const FResult& R = Animator.Update(Dt, Input);
	// Le musicien et le nécromancien tiennent leurs mains devant eux, sur la guitare ou le livre : avec une arme fabriquée, elles vont où sont celles des autres.
	const AArcHero* Hero = Cast<AArcHero>(GetOwner());
	const bool bForged = Hero && Hero->GetForge()->IsWorn();
	const int32 Who = int32(Animator.GetHero());
	const FVector RightHand = !bForged ? FVector::ZeroVector : Who == Musicien ? FVector(-43.f, 35.f, 3.f) : Who == Necromancien ? FVector(-20.f, 5.f, -3.f) : FVector::ZeroVector;
	const FVector LeftHand = !bForged ? FVector::ZeroVector : Who == Musicien ? FVector(-25.f, -5.f, -24.f) : Who == Necromancien ? FVector(-27.f, -14.f, 3.f) : FVector::ZeroVector;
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
		if (i == BrasD) Loc += RightHand;
		else if (i == BrasG) Loc += LeftHand;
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
