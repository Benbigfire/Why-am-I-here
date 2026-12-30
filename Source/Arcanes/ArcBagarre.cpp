#include "ArcBagarre.h"
#include "ArcAbilities.h"
#include "ArcArena.h"
#include "ArcBagarreCore.h"
#include "ArcCasse.h"
#include "ArcDynamiteCore.h"
#include "ArcGameMode.h"
#include "ArcHero.h"
#include "ArcHeroAnim.h"
#include "ArcMapCore.h"
#include "ArcModel.h"
#include "ArcRules.h"
#include "ArcSound.h"
#include "ArcTypes.h"
#include "ArcVillageCore.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

namespace
{
	ArcBagarre::FPt BarFlat(const FVector& V) { return { float(V.X), float(V.Y) }; }

	/** Une boule tient-elle ici ? Les meubles et les murs l'arrêtent. */
	bool BallFree(float X, float Y) { return AArcArena::Plan().Free(X, Y, 14.f); }

	/** Serveur : lancer ou tirer quoi que ce soit dans un saloon silencieux déclenche la bagarre. */
	void StartFight(AArcHero* Who)
	{
		if (AArcGameMode* GM = Who ? Who->GetWorld()->GetAuthGameMode<AArcGameMode>() : nullptr) GM->StartBrawl(Who);
	}
}

AArcBricole::AArcBricole()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(5.f); // ForceNetUpdate annonce chaque changement tout de suite
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	Turn = CreateDefaultSubobject<USceneComponent>(TEXT("Tourne"));
	Turn->SetupAttachment(RootComponent);
}

void AArcBricole::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcBricole, Kind);
	DOREPLIFETIME(AArcBricole, Tint);
	DOREPLIFETIME(AArcBricole, Vol);
}

// ------------------------------------------------------------------------------------------------
// Poser
// ------------------------------------------------------------------------------------------------

AArcBricole* AArcBricole::Spawn(UWorld* W, int32 InKind, const FVector& At, float Yaw, float Lean, int32 InTint)
{
	if (!W || W->GetNetMode() == NM_Client) return nullptr;
	const FTransform T(At);
	AArcBricole* B = W->SpawnActorDeferred<AArcBricole>(StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!B) return nullptr;
	B->Kind = uint8(FMath::Clamp(InKind, 0, ArcBagarre::Kinds - 1));
	B->Tint = uint8(InTint);
	B->Vol.To = At;
	B->Vol.Yaw = Yaw;
	B->Vol.Lean = Lean;
	B->FinishSpawning(T);
	return B;
}

AArcBricole* AArcBricole::Give(AArcCharacterBase& To, int32 InKind)
{
	AArcBricole* B = Spawn(To.GetWorld(), InKind, To.GetActorLocation(), 0.f);
	if (B)
	{
		B->SetHolder(&To);
		B->Changed();
	}
	return B;
}

void AArcBricole::Fill(UWorld* W)
{
	if (!W || W->GetNetMode() == NM_Client || !AArcArena::IsBrawl()) return;
	for (TActorIterator<AArcBricole> It(W); It; ++It) if (!It->IsActorBeingDestroyed()) return;
	std::vector<ArcBagarre::FSpot> Spots;
	int32 Tables = 0, Bars = 0;
	for (const ArcMap::FItem& I : AArcArena::Plan().Items)
	{
		if (I.Room != ArcVillage::Saloon) continue;
		const ArcBagarre::FPt P{ I.X, I.Y };
		if (FCStringAnsi::Strncmp(I.Name, "western_table_", 14) == 0) ArcBagarre::OnTable(Spots, P, I.Yaw, Tables++);
		else if (FCStringAnsi::Strcmp(I.Name, "western_comptoir") == 0)
		{
			const FVector Side = FRotator(0.f, I.Yaw, 0.f).Vector(); // sa façade : le côté des clients
			ArcBagarre::OnBar(Spots, P, BarFlat(Side), Bars++);
		}
		else if (FCStringAnsi::Strcmp(I.Name, "western_billard") == 0) ArcBagarre::OnBilliard(Spots, P, I.Yaw + 90.f); // sa longueur est en travers de sa façade
	}
	for (const ArcBagarre::FSpot& S : Spots) Spawn(W, S.Kind, FVector(S.P.X, S.P.Y, S.Z), S.Yaw, S.Lean, S.Tint);
}

// ------------------------------------------------------------------------------------------------
// S'en servir
// ------------------------------------------------------------------------------------------------

EArcBricoleGeste AArcBricole::What(const AArcHero& H, AArcBricole*& Item)
{
	Item = nullptr;
	if (!AArcArena::IsBrawl() || H.IsDead() || !H.CanAct()) return EArcBricoleGeste::Rien;
	AArcBricole* Held = H.GetHeld();
	const bool bCue = Held && Held->Kind == ArcBagarre::Baguette;
	const FVector Me = H.GetActorLocation();
	float Far = bCue ? ArcBagarre::CueReach : ArcBagarre::Reach;
	if (!Held || bCue)
	{
		for (TActorIterator<AArcBricole> It(H.GetWorld()); It; ++It)
		{
			if (It->Vol.Etat != EArcBricoleEtat::Pose || It->IsActorBeingDestroyed() || (bCue && It->Kind != ArcBagarre::Boule)) continue;
			const float D = FVector::Dist2D(Me, It->Vol.To);
			if (D < Far && FMath::Abs(H.GetFeetZ() - It->Vol.To.Z) < 170.f) { Far = D; Item = *It; }
		}
		if (Item) return bCue ? EArcBricoleGeste::Tirer : EArcBricoleGeste::Ramasser;
	}
	Item = Held;
	return Held ? EArcBricoleGeste::Lancer : EArcBricoleGeste::Rien;
}

void AArcBricole::Arm(FArcKit& Kit) const
{
	if (!Kit.Abilities.IsValidIndex(0)) return;
	const ArcBagarre::FKind& K = ArcBagarre::Of(Kind);
	const float Strength = Kit.Abilities[0].Boost;
	FArcAbility A;
	A.Id = ANSI_TO_TCHAR(K.Ability);
	A.Form = EArcForm::Melee;
	switch (Kind)
	{
	case ArcBagarre::Bouteille: A.Name = TEXT("Coup de bouteille"); A.Desc = TEXT("Un seul coup, qui assomme. La bouteille se brise."); break;
	case ArcBagarre::Verre: A.Name = TEXT("Coup de chope"); A.Desc = TEXT("La chope se brise. Lancée, elle soûle celui qui la reçoit."); break;
	case ArcBagarre::Baguette: A.Name = TEXT("Coup de baguette"); A.Desc = TEXT("Frappe large et loin. Devant une boule de billard, elle la tire."); break;
	default: A.Name = TEXT("Coup de boule"); A.Desc = TEXT("Une boule de billard au bout du bras."); break;
	}
	A.Damage = K.Damage; A.Stun = K.Stun; A.Push = K.Push; A.Range = K.Range; A.AngleDeg = K.Angle; A.Cooldown = K.Cooldown; A.Windup = K.Windup;
	A.bHeavy = K.Stun >= 1.f;
	A.Color = FLinearColor(0.95f, 0.8f, 0.55f);
	A.SetBoost(Strength);
	Kit.Abilities[0] = A;
}

float AArcBricole::Force() const
{
	const AArcHero* H = Cast<AArcHero>(Vol.By);
	if (!H) return 1.f;
	const FArcKit& Kit = H->GetKit();
	return H->GetDamageScale() * (Kit.Abilities.IsValidIndex(0) ? Kit.Abilities[0].Boost : 1.f);
}

void AArcBricole::Use(AArcHero& H, const FVector& Goal)
{
	if (!HasAuthority() || IsActorBeingDestroyed() || H.IsDead() || !H.CanAct() || !AArcArena::IsBrawl()) return;
	AArcBricole* Held = H.GetHeld();
	if (Held == this) { Hurl(Goal); return; }
	const float Far = FVector::Dist2D(H.GetActorLocation(), Vol.To);
	if (Vol.Etat != EArcBricoleEtat::Pose || Far > ArcBagarre::CueReach + 130.f) return; // le réseau a pris un peu de temps, ou un autre l'a eu
	if (!Held)
	{
		SetHolder(&H);
		Changed();
		return;
	}
	if (Held->Kind != ArcBagarre::Baguette || Kind != ArcBagarre::Boule) return;
	// la boule part de là où elle est, vers ce qu'il vise
	FVector Dir = Goal - Vol.To;
	Dir.Z = 0.f;
	if (Dir.SizeSquared() < 400.f) Dir = Vol.To - H.GetActorLocation();
	Vol.By = &H;
	Vol.bShot = true;
	Touched.Reset();
	Banks = 0;
	NextShot(Vol.To + FVector(0, 0, 8.f), Dir.GetSafeNormal2D());
	Vol.bFresh = true;
	Vol.Start += ArcBagarre::Late;
	Changed();
	StartFight(&H);
}

void AArcBricole::Hurl(const FVector& Goal)
{
	AArcCharacterBase* C = Vol.Holder;
	if (!HasAuthority() || Vol.Etat != EArcBricoleEtat::Tenu || !C) return;
	const FVector Me = C->GetActorLocation();
	FVector To = Goal;
	const float Far = FVector::Dist2D(Me, To);
	if (Far > ArcDyna::Range + 150.f) To = Me + (To - Me) * ((ArcDyna::Range + 150.f) / Far);
	SetHolder(nullptr);
	Vol.Etat = EArcBricoleEtat::Vol;
	Vol.By = C;
	Vol.bShot = false;
	Vol.bFresh = true;
	Vol.From = Me + C->GetActorRightVector() * 28.f + FVector(0, 0, 55.f);
	Vol.To = To;
	Vol.Time = ArcDyna::FlightTime(FVector::Dist2D(Me, To)) * (Cast<AArcHero>(C) ? 0.9f : 1.25f); // celle d'un bandit se voit venir
	Vol.Top = ArcDyna::FlightTop(FVector::Dist2D(Me, To)) * 0.55f;
	Vol.Start = Arc::Now(this) + ArcBagarre::Late;
	Vol.Yaw = float((To - Me).Rotation().Yaw);
	Last = Vol.From;
	Way = (To - Me).GetSafeNormal2D();
	bFalling = false;
	Touched.Reset();
	Changed();
	StartFight(Cast<AArcHero>(C));
}

void AArcBricole::NextShot(const FVector& From, const FVector& Dir)
{
	const ArcBagarre::FStep S = ArcBagarre::Roll(BarFlat(From), BarFlat(Dir), ArcBagarre::ShotRange, BallFree);
	Vol.Etat = EArcBricoleEtat::Vol;
	Vol.bFresh = false;
	Vol.From = From;
	Vol.To = FVector(S.To.X, S.To.Y, AArcArena::FloorHeight(From) + ArcBagarre::BoxHigh);
	Vol.Time = FMath::Max(0.06f, float(FVector::Dist2D(From, Vol.To)) / ArcBagarre::ShotSpeed);
	Vol.Top = 0.f;
	Vol.Start = Arc::Now(this);
	Vol.Yaw = float(Dir.Rotation().Yaw);
	Last = From;
	Way = FVector(S.Dir.X, S.Dir.Y, 0.f);
	bBank = S.bWall;
	bFalling = false;
}

void AArcBricole::Struck(bool bTouched, const FVector& Dir)
{
	const int32 Most = ArcBagarre::Of(Kind).Hits;
	if (!HasAuthority() || !bTouched || Most <= 0 || ++Used < Most || Vol.Etat != EArcBricoleEtat::Tenu || !Vol.Holder) return;
	const FVector At = Vol.Holder->GetActorLocation() + Dir * 95.f + FVector(0, 0, 30.f);
	SetHolder(nullptr);
	Shatter(At, Dir);
}

void AArcBricole::Drop()
{
	if (!HasAuthority() || Vol.Etat != EArcBricoleEtat::Tenu) return;
	const FVector At = Vol.Holder ? Vol.Holder->GetActorLocation() : GetActorLocation();
	SetHolder(nullptr);
	Vol.By = nullptr;
	Fall(At, FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector());
}

// ------------------------------------------------------------------------------------------------
// Le vol (serveur)
// ------------------------------------------------------------------------------------------------

void AArcBricole::Fall(const FVector& From, const FVector& Dir)
{
	const FVector On = AArcArena::Safe(From + Dir * 70.f, 20.f);
	Vol.Etat = EArcBricoleEtat::Vol;
	Vol.bShot = Vol.bFresh = false;
	Vol.From = From;
	Vol.To = FVector(On.X, On.Y, AArcArena::FloorHeight(On));
	Vol.Time = 0.4f;
	Vol.Top = 45.f;
	Vol.Start = Arc::Now(this);
	Vol.Yaw = FMath::FRandRange(0.f, 360.f);
	bFalling = true;
	Changed();
}

bool AArcBricole::Hits(AArcCharacterBase& C)
{
	const ArcBagarre::FKind& K = ArcBagarre::Of(Kind);
	const bool bShot = Vol.bShot;
	FArcHit H;
	H.Damage = (bShot ? ArcBagarre::ShotDamage * FMath::Pow(ArcBagarre::ShotFade, float(Touched.Num())) : K.Throw) * Force();
	H.Stun = bShot ? ArcBagarre::ShotStun : K.ThrowStun;
	H.Push = bShot ? ArcBagarre::ShotPush : K.ThrowPush;
	H.bHeavy = true;
	H.bProjectile = true;
	H.From = C.GetActorLocation() - (C.GetActorLocation() - Vol.From).GetSafeNormal2D() * 100.f;
	Touched.Add(&C);
	C.ReceiveHit(H, Vol.By);
	if (Kind == ArcBagarre::Verre) C.SetDrunk(ArcBagarre::Beer);
	return true;
}

void AArcBricole::FlyTick()
{
	const double T = Arc::Now(this);
	if (T < Vol.Start) return;
	const FVector Here = Where();
	if (!bFalling && Vol.By && Vol.By->GetTeam() == EArcTeam::Heroes)
	{
		// tout le chemin depuis l'image d'avant : une boule va vite
		const int32 Steps = FMath::Clamp(FMath::CeilToInt32(float(FVector::Dist2D(Last, Here)) / 60.f), 1, 6);
		for (int32 i = 1; i <= Steps; ++i)
		{
			const FVector P = FMath::Lerp(Last, Here, float(i) / Steps);
			for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), P, ArcBagarre::Contact, 60.f))
			{
				if (!Vol.By->IsEnemyOf(C) || Touched.Contains(C)) continue;
				const FVector Dir = (Vol.To - Vol.From).GetSafeNormal2D();
				Hits(*C);
				if (ArcBagarre::Of(Kind).bShatters) { Shatter(P, Dir); return; }
				if (!Vol.bShot || Touched.Num() >= ArcBagarre::ShotHits) { Fall(P, -Dir); return; }
				// elle repart vers le bandit le plus proche qu'elle peut atteindre tout droit, sinon de côté
				FVector Next = Dir.RotateAngleAxis(FMath::RandBool() ? 65.f : -65.f, FVector::UpVector);
				float Near = 900.f;
				for (AArcCharacterBase* E : ArcRules::CharactersIn(GetWorld(), P, Near, 60.f))
				{
					const float D = FVector::Dist2D(E->GetActorLocation(), P);
					if (!Vol.By->IsEnemyOf(E) || Touched.Contains(E) || D >= Near) continue;
					const FVector Go = (E->GetActorLocation() - P).GetSafeNormal2D();
					const ArcBagarre::FStep S = ArcBagarre::Roll(BarFlat(P), BarFlat(Go), D, BallFree);
					if (S.bWall) continue;
					Near = D;
					Next = Go;
				}
				NextShot(P, Next);
				Changed();
				return;
			}
		}
		if (Vol.bShot) AArcCasse::SmashLine(GetWorld(), Last, Here, 20.f);
	}
	Last = Here;
	if (T >= Vol.Start + Vol.Time) Arrive();
}

void AArcBricole::Arrive()
{
	const ArcBagarre::FKind& K = ArcBagarre::Of(Kind);
	if (bFalling)
	{
		// par terre, prêt à servir encore
		const bool bRolls = Kind == ArcBagarre::Boule || Kind == ArcBagarre::Verre;
		Vol.Etat = EArcBricoleEtat::Pose;
		Vol.To.Z += bRolls ? 0.f : K.Lie;
		Vol.Lean = bRolls ? 0.f : 90.f;
		Vol.By = nullptr;
		bFalling = false;
		Changed();
		return;
	}
	if (Vol.bShot)
	{
		if (bBank && Banks < ArcBagarre::ShotBanks)
		{
			++Banks;
			NextShot(Vol.To, Way);
			Changed();
			return;
		}
		Fall(Vol.To, Way * 0.5f);
		return;
	}
	AArcCasse::Smash(GetWorld(), Vol.To, 70.f);
	if (Vol.By && Vol.By->GetTeam() == EArcTeam::Monsters)
	{
		const float Damage = ArcBagarre::FoeDamage * Vol.By->DamageMul;
		for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), Vol.To, ArcBagarre::FoeRadius, 160.f))
		{
			if (!Vol.By->IsEnemyOf(C)) continue;
			FArcHit H;
			H.Damage = Damage;
			H.Push = 200.f;
			H.bProjectile = true;
			H.From = Vol.To;
			if (C->ReceiveHit(H, Vol.By) > 0.f) C->SetDrunk(ArcBagarre::FoeDrunk); // esquivé ou paré : il reste sobre
		}
	}
	if (K.bShatters) Shatter(Vol.To, Way);
	else Fall(Vol.To + FVector(0, 0, 10.f), Way);
}

void AArcBricole::Shatter(const FVector& At, const FVector& Dir)
{
	Vol.Etat = EArcBricoleEtat::Brise;
	Vol.bShot = Vol.bFresh = false;
	Vol.To = At;
	Vol.Yaw = float(Dir.Rotation().Yaw);
	SetLifeSpan(ArcBagarre::Life + 0.6f);
	Changed();
}

// ------------------------------------------------------------------------------------------------
// Chez chaque joueur
// ------------------------------------------------------------------------------------------------

void AArcBricole::SetHolder(AArcCharacterBase* C)
{
	Vol.Holder = C;
	if (C)
	{
		Vol.Etat = EArcBricoleEtat::Tenu;
		Vol.By = nullptr;
		Vol.bShot = Vol.bFresh = false;
	}
}

void AArcBricole::Changed()
{
	++Vol.Serial;
	ForceNetUpdate();
	OnRep_Vol();
}

void AArcBricole::OnRep_Vol()
{
	// qui le tient : son attaque ordinaire change avec
	AArcCharacterBase* Now = Vol.Etat == EArcBricoleEtat::Tenu ? Vol.Holder.Get() : nullptr;
	if (Shown.Get() != Now)
	{
		if (AArcHero* H = Cast<AArcHero>(Shown.Get())) H->SetHeld(nullptr, this);
		Shown = Now;
		if (AArcHero* H = Cast<AArcHero>(Now)) H->SetHeld(this, nullptr);
	}
	if (Vol.Serial == SeenSerial) return;
	SeenSerial = Vol.Serial;
	Age = 0.f;
	if (GetNetMode() == NM_DedicatedServer || !HasActorBegunPlay()) return;
	if (Vol.Etat != EArcBricoleEtat::Tenu && Turn->GetAttachParent() != RootComponent)
	{
		Turn->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepRelativeTransform);
		Turn->SetRelativeTransform(FTransform(FQuat::Identity, FVector::ZeroVector, FVector(ArcBagarre::Size)));
	}
	const FVector At = Where();
	switch (Vol.Etat)
	{
	case EArcBricoleEtat::Tenu:
		ArcSound::Cue(this, TEXT("casse_pot"), At, 0.25f, 1.8f); // un petit tintement
		break;
	case EArcBricoleEtat::Vol:
		if (!Vol.bFresh)
		{
			// une boule qui claque contre un mur ou un bandit
			if (Vol.bShot && !ArcSound::Cue(this, TEXT("boule_billard"), At)) ArcSound::Cue(this, TEXT("casse_pot"), At, 0.4f, 2.f);
			break;
		}
		if (AArcHero* H = Cast<AArcHero>(Vol.By)) if (UArcHeroAnim* A = H->FindComponentByClass<UArcHeroAnim>()) A->Play(Vol.bShot ? TEXT("tir_billard") : TEXT("lancer"));
		if (Vol.bShot && ArcSound::Cue(this, TEXT("boule_billard"), At)) break;
		if (!ArcSound::Cue(this, TEXT("renvoi"), At, 0.7f, 1.2f)) ArcSound::Play(this, EArcSfx::Hit, At, 0.6f, 1.2f);
		break;
	case EArcBricoleEtat::Brise:
		ShowShards();
		break;
	default:
		break;
	}
}

void AArcBricole::BeginPlay()
{
	Super::BeginPlay();
	SetActorLocation(Where());
	if (GetNetMode() != NM_DedicatedServer)
	{
		const ArcBagarre::FKind& K = ArcBagarre::Of(Kind);
		Turn->SetRelativeScale3D(FVector(ArcBagarre::Size));
		UStaticMesh* Mesh = UArcModel::Mesh(ANSI_TO_TCHAR(K.Model), TEXT("corps"));
		if (Mesh && UArcModel::Clay())
		{
			Body = NewObject<UStaticMeshComponent>(this);
			Body->SetStaticMesh(Mesh);
			Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Body->SetGenerateOverlapEvents(false);
			Body->SetCanEverAffectNavigation(false);
			Body->SetupAttachment(Turn);
			Paint = UMaterialInstanceDynamic::Create(UArcModel::Clay(), Body);
			Body->SetMaterial(0, Paint);
			Body->RegisterComponent();
		}
		else // pas encore importé
		{
			const FVector S = Kind == ArcBagarre::Boule ? FVector(0.15f) : Kind == ArcBagarre::Baguette ? FVector(0.07f, 0.07f, 1.7f) : FVector(0.2f, 0.2f, Kind == ArcBagarre::Verre ? 0.27f : 0.5f);
			Body = Arc::AddPart(this, Turn, Kind == ArcBagarre::Boule ? TEXT("Sphere") : TEXT("Cylinder"), FVector(0, 0, S.Z * 50.f), S, FRotator::ZeroRotator, Colour(), 0.2f);
			Paint = Cast<UMaterialInstanceDynamic>(Body->GetMaterial(0));
		}
		if (Paint) Arc::SetColor(Paint, Mesh && Kind != ArcBagarre::Boule ? FLinearColor::White : Colour(), 0.f);
	}
	if (Vol.Etat == EArcBricoleEtat::Brise)
	{
		// un joueur qui arrive juste après : plus rien à voir
		Broken = ArcBagarre::Life;
		if (Body) Body->SetVisibility(false);
	}
	else if (Vol.Etat == EArcBricoleEtat::Tenu) OnRep_Vol();
	SeenSerial = Vol.Serial;
}

void AArcBricole::EndPlay(const EEndPlayReason::Type Reason)
{
	if (AArcHero* H = Cast<AArcHero>(Shown.Get())) H->SetHeld(nullptr, this);
	Shown = nullptr;
	Super::EndPlay(Reason);
}

FLinearColor AArcBricole::Colour() const
{
	switch (Kind)
	{
	case ArcBagarre::Bouteille: return FLinearColor(0.1f, 0.3f, 0.14f);
	case ArcBagarre::Verre: return FLinearColor(0.75f, 0.38f, 0.06f);
	case ArcBagarre::Baguette: return FLinearColor(0.65f, 0.38f, 0.16f);
	default: break;
	}
	static const FLinearColor Balls[ArcBagarre::Colours] = { FLinearColor::White, FLinearColor(0.95f, 0.62f, 0.05f), FLinearColor(0.08f, 0.2f, 0.75f), FLinearColor(0.75f, 0.06f, 0.05f), FLinearColor(0.32f, 0.08f, 0.5f), FLinearColor(0.03f, 0.4f, 0.12f) };
	return Balls[Tint % ArcBagarre::Colours];
}

FString AArcBricole::GetLabel() const
{
	switch (Kind)
	{
	case ArcBagarre::Bouteille: return TEXT("la bouteille");
	case ArcBagarre::Verre: return TEXT("la chope");
	case ArcBagarre::Baguette: return TEXT("la baguette");
	default: return TEXT("la boule");
	}
}

FVector AArcBricole::Where() const
{
	if (Vol.Etat == EArcBricoleEtat::Tenu) return Vol.Holder ? Vol.Holder->GetActorLocation() : GetActorLocation();
	if (Vol.Etat != EArcBricoleEtat::Vol) return Vol.To;
	const float K = FMath::Clamp(float(Arc::Now(this) - Vol.Start) / FMath::Max(0.05f, Vol.Time), 0.f, 1.f);
	FVector P = FMath::Lerp(Vol.From, Vol.To, K) + FVector(0, 0, ArcDyna::Lob(K, Vol.Top));
	if (Vol.bShot) P.Z = FMath::Lerp(Vol.From.Z, Vol.To.Z, FMath::Min(1.f, K * 2.5f)); // de la table au ventre des bandits, vite
	return P;
}

FVector AArcBricole::PathTo(const FVector& Goal, float K, bool bShoot) const
{
	const FVector Here = Where() + FVector(0, 0, bShoot ? 8.f : 55.f);
	if (bShoot)
	{
		// tout droit, jusqu'au premier mur ou meuble
		const FVector Dir = (Goal - Here).GetSafeNormal2D();
		const ArcBagarre::FStep S = ArcBagarre::Roll(BarFlat(Here), BarFlat(Dir), ArcBagarre::ShotRange, BallFree);
		return FMath::Lerp(Here, FVector(S.To.X, S.To.Y, AArcArena::FloorHeight(Here) + ArcBagarre::BoxHigh), K);
	}
	return FMath::Lerp(Here, Goal, K) + FVector(0, 0, ArcDyna::Lob(K, ArcDyna::FlightTop(FVector::Dist2D(Here, Goal)) * 0.55f));
}

void AArcBricole::KeepInHand()
{
	UArcModel* M = Vol.Holder ? Vol.Holder->GetModel() : nullptr;
	UStaticMeshComponent* Hand = M ? M->Piece(TEXT("bras_d")) : nullptr;
	USceneComponent* Want = Hand ? static_cast<USceneComponent*>(Hand) : Vol.Holder ? Vol.Holder->GetRootComponent() : nullptr;
	if (!Want || Turn->GetAttachParent() == Want) return;
	const ArcBagarre::FKind& K = ArcBagarre::Of(Kind);
	Turn->AttachToComponent(Want, FAttachmentTransformRules::KeepRelativeTransform);
	// repère du maillage : +Y devant, +X à gauche. La main d'un héros est au pivot du bras ; celle d'un bandit, au bout.
	const FRotator Tilt(0.f, 0.f, K.Tilt);
	const FVector Palm = Hand ? (Vol.Holder->IsA<AArcHero>() ? FVector::ZeroVector : FVector(-28.f, 31.f, -18.f)) : FVector(35.f, 35.f, 10.f);
	Turn->SetRelativeLocationAndRotation(Palm - Tilt.RotateVector(FVector(0, 0, K.Grip * ArcBagarre::Size)), Tilt);
	Turn->SetRelativeScale3D(FVector(ArcBagarre::Size));
	if (Body) Body->SetRelativeLocation(FVector::ZeroVector);
}

void AArcBricole::ShowShards()
{
	Broken = 0.f;
	if (Body) Body->SetVisibility(false);
	const bool bWood = Kind == ArcBagarre::Baguette;
	const FVector At = Vol.To;
	SetActorLocation(At);
	if (!(!bWood && ArcSound::Cue(this, TEXT("verre_brise"), At)) && !ArcSound::Cue(this, bWood ? TEXT("casse_bois") : TEXT("casse_pot"), At, 1.f, bWood ? 1.2f : 1.45f)) ArcSound::Play(this, EArcSfx::Hit, At, 0.8f, 1.4f);
	UStaticMesh* Mesh = UArcModel::Mesh(bWood ? TEXT("casse_bois") : TEXT("casse_tesson"), TEXT("corps"));
	if (!Mesh || !UArcModel::Clay()) return;
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(UArcModel::Clay(), this);
	Arc::SetColor(MID, Colour() * 1.6f, 0.1f);
	for (int32 i = 0; i < ArcBagarre::Shards; ++i)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh(Mesh);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);
		C->SetupAttachment(RootComponent);
		C->SetMaterial(0, MID);
		C->SetRelativeScale3D(FVector(0.01f));
		C->RegisterComponent();
		Shards.Add(C);
	}
}

void AArcBricole::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	if (HasAuthority())
	{
		if (!AArcArena::IsBrawl()) { Destroy(); return; } // on est ressorti du saloon
		if (Vol.Etat == EArcBricoleEtat::Tenu && (!Vol.Holder || Vol.Holder->IsDead() || Vol.Holder->HasStatus(EArcStatus::Flung))) Drop();
		else if (Vol.Etat == EArcBricoleEtat::Vol) FlyTick();
	}
	if (GetNetMode() == NM_DedicatedServer) return;

	if (Vol.Etat == EArcBricoleEtat::Tenu)
	{
		if (Vol.Holder) SetActorLocation(Vol.Holder->GetActorLocation());
		KeepInHand();
	}
	else if (Vol.Etat == EArcBricoleEtat::Brise)
	{
		Broken += DeltaSeconds;
		if (Broken > ArcBagarre::Life + 0.2f) return;
		const FVector Way2 = FRotator(0.f, Vol.Yaw, 0.f).Vector();
		const float Ground = AArcArena::FloorHeight(Vol.To), High = float(Vol.To.Z) - Ground;
		for (int32 i = 0; i < Shards.Num(); ++i)
		{
			const ArcBagarre::FBit B = ArcBagarre::Shard(i, Broken, High, float(Way2.X), float(Way2.Y));
			Shards[i]->SetVisibility(B.Size > 0.f);
			if (B.Size <= 0.f) continue;
			Shards[i]->SetWorldLocationAndRotation(FVector(Vol.To.X + B.P.X, Vol.To.Y + B.P.Y, Ground + B.P.Z), FRotator(B.P.Z > 3.5f ? B.Turn : 0.f, B.Turn, 0.f));
			Shards[i]->SetWorldScale3D(FVector(B.Size));
		}
		return;
	}
	else
	{
		SetActorLocation(Where());
		const bool bFly = Vol.Etat == EArcBricoleEtat::Vol;
		// en l'air il tourne autour de son milieu ; posé, il repose sur son fond, ou couché
		static const float Half[ArcBagarre::Kinds] = { 26.f, 14.f, 85.f, 7.5f };
		if (Body) Body->SetRelativeLocation(FVector(0, 0, bFly ? -Half[Kind % ArcBagarre::Kinds] : 0.f));
		Turn->SetRelativeRotation(bFly ? FRotator(-Age * (Kind == ArcBagarre::Baguette ? 900.f : 1100.f), Vol.Yaw, Kind == ArcBagarre::Baguette && !bFalling ? 90.f : 0.f) : FRotator(-Vol.Lean, Vol.Yaw, 0.f));
		// ce qu'un héros d'ici peut prendre s'éclaire doucement
		HintLeft -= DeltaSeconds;
		const float Want = HintLeft > 0.f ? 0.28f + 0.14f * FMath::Sin(float(GetWorld()->GetTimeSeconds()) * 7.f) : 0.f;
		if (Paint && (Want > 0.f || Glow > 0.f))
		{
			Glow = Want;
			Arc::SetColor(Paint, Kind == ArcBagarre::Boule || !UArcModel::Clay() ? Colour() : FLinearColor::White, Glow);
		}
	}
}
