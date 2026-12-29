#include "ArcDemo.h"
#include "ArcAbilities.h"
#include "ArcArena.h"
#include "ArcHero.h"
#include "ArcHUD.h"
#include "ArcIntro.h"
#include "ArcMonster.h"
#include "ArcPlayerController.h"
#include "ArcRules.h"
#include "ArcZone.h"
#include "ArcElements.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace ArcDemoScenes
{
	enum EScene { Preparation, Guerrier, Mage, Clerc, Archer, EauFeu, Follet, Pieuvre, Dragon, Fin };
	const TCHAR* const Names[] = { TEXT("preparation"), TEXT("guerrier"), TEXT("mage"), TEXT("clerc"), TEXT("archer"), TEXT("eaufeu"), TEXT("follet"), TEXT("pieuvre"), TEXT("dragon"), TEXT("fin") };
	const float Lengths[] = { 1.5f, 5.f, 5.f, 5.f, 5.f, 6.f, 7.f, 16.f, 14.f, 999.f };
	/** Au sec, dans la salle du boss. */
	FVector Stand() { return AArcArena::BossSpot() + FVector(-300.f, -900.f, 0.f); }
}

AArcDemo::AArcDemo()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true; // les cartes de choix mettent le jeu en pause
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

AArcCharacterBase* AArcDemo::Nearest(const AArcHero* H) const
{
	AArcCharacterBase* Best = nullptr;
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It)
	{
		if (It->IsDead() || It->IsServant()) continue;
		if (!Best || It->GetDistanceTo(H) < Best->GetDistanceTo(H)) Best = *It;
	}
	return Best;
}

void AArcDemo::Begin(AArcHero* H)
{
	using namespace ArcDemoScenes;
	UWorld* W = GetWorld();
	UE_LOG(LogTemp, Display, TEXT("DEMO %s %llu"), Names[Scene], GFrameCounter);
	for (TActorIterator<AArcMonster> It(W); It; ++It) It->Destroy();
	for (TActorIterator<AArcZone> It(W); It; ++It) It->Destroy();
	if (AArcElements* El = AArcElements::Get(W)) El->ClearAll();

	Time = 0.f;
	NextCast = 0.6f;
	Slot = 0;
	bCut = true;
	H->bGodMode = true;
	H->bBotAim = true; // la souris ne décide plus de la visée
	const TCHAR* Class = Scene == Mage || Scene == Dragon ? TEXT("mage") : Scene == Clerc || Scene == EauFeu || Scene == Follet ? TEXT("clerc") : Scene == Archer || Scene == Pieuvre ? TEXT("archer") : TEXT("guerrier");
	H->SetClass(Class);

	FVector At = Scene == Pieuvre ? AArcArena::PoolCenter() + FVector(-850.f, 0.f, 100.f) : Stand();
	At.Z = ArcRules::FloorZ(W, At) + H->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 5.f;
	H->SetActorLocationAndRotation(At, FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
	H->GetCharacterMovement()->StopMovementImmediately();
	H->SetAim(At + FVector(500.f, 0.f, 0.f));

	if (Scene >= Guerrier && Scene <= Archer)
	{
		const EArcMonsterKind Kinds[] = { EArcMonsterKind::Gobelin, EArcMonsterKind::Squelette, EArcMonsterKind::Armure, EArcMonsterKind::Ogre };
		const FVector2D Spots[] = { { 430.f, -180.f }, { 850.f, 60.f }, { 520.f, 230.f }, { 700.f, -80.f } };
		for (int32 i = 0; i < 4; ++i) AArcMonster::SpawnMonster(W, Kinds[i], Stand() + FVector(Spots[i], 0.f), 2.f);
	}
	else if (Scene == EauFeu)
	{
		FArcZoneSpec Fire;
		Fire.Kind = EArcZoneKind::Fire; Fire.Radius = 190.f; Fire.Duration = 30.f; Fire.Element = EArcElement::Fire;
		for (int32 i = -1; i <= 1; ++i) ArcRules::SpawnZone(W, Stand() + FVector(480.f, i * 200.f, 0.f), Fire, nullptr);
		NextCast = 2.2f;
	}
	else if (Scene == Follet)
	{
		AArcMonster::SpawnMonster(W, EArcMonsterKind::Follet, Stand() + FVector(480.f, 0.f, 100.f));
		NextCast = 1.8f;
	}
	else if (Scene == Pieuvre) PC->Arc_Boss(TEXT("pieuvre"));
	else if (Scene == Dragon) PC->Arc_Boss(TEXT("dragon"));
}

void AArcDemo::Film(AArcHero* H, float Dt)
{
	using namespace ArcDemoScenes;
	if (!Cam)
	{
		Cam = GetWorld()->SpawnActor<ACameraActor>();
		Cam->GetCameraComponent()->SetConstraintAspectRatio(false);
		PC->SetViewTarget(Cam);
	}
	const FVector P = H->GetActorLocation();
	FVector From = P + FVector(-350.f, -1000.f, 700.f);
	FVector To = P + FVector(330.f, 0.f, 0.f);
	float Fov = 55.f;
	if (Scene == Pieuvre)
	{
		From = FVector(-350.f, -1750.f, 950.f);
		To = FVector(-150.f, 0.f, 90.f);
		Fov = 60.f;
	}
	else if (Scene == Dragon)
	{
		From = P + FVector(-1150.f, -700.f, 800.f);
		To = P + FVector(200.f, 0.f, 50.f);
		if (const AArcCharacterBase* D = Nearest(H)) To = FMath::Lerp(P, D->GetActorLocation(), 0.4f);
		Fov = 70.f;
	}
	const float K = bCut ? 1.f : 1.f - FMath::Exp(-3.f * Dt);
	bCut = false;
	LookAt = FMath::Lerp(LookAt, To, K);
	const FVector Now = FMath::Lerp(Cam->GetActorLocation(), From, K);
	Cam->SetActorLocationAndRotation(Now, (LookAt - Now).Rotation());
	Cam->GetCameraComponent()->SetFieldOfView(Fov);
}

void AArcDemo::TickAth(AArcHero* H)
{
	// { durée, carte montrée }
	struct FStep { float Length; int32 Card; const TCHAR* Name; };
	static const FStep Steps[] = {
		{ 2.f, INDEX_NONE, TEXT("attente") },
		{ 0.8f, 0, TEXT("heros") }, { 0.8f, 2, TEXT("heros") }, { 0.8f, 3, TEXT("heros") }, { 1.2f, 1, TEXT("heros") },
		{ 5.f, INDEX_NONE, TEXT("combat") },
		{ 1.f, 0, TEXT("cartes") }, { 1.f, 1, TEXT("cartes") }, { 1.f, 2, TEXT("cartes") }, { 1.2f, 1, TEXT("cartes") },
		{ 3.f, INDEX_NONE, TEXT("reprise") },
		{ 1.f, 2, TEXT("troisieme") }, { 1.f, 1, TEXT("troisieme") }, { 1.6f, 0, TEXT("troisieme") },
		{ 6.f, INDEX_NONE, TEXT("troissorts") },
		{ 999.f, INDEX_NONE, TEXT("fin") } };
	AArcHUD* HUD = Cast<AArcHUD>(PC->GetHUD());
	if (!HUD) return;
	if (Scene < 0 || Time >= Steps[Scene].Length)
	{
		// fin de l'étape : la carte regardée en dernier est choisie
		if (Scene == 4) { H->ChooseClass(1); H->bGodMode = true; H->bBotAim = true; }
		if (Scene == 9) H->ChooseOffer(1);
		if (Scene == 13) H->ChooseOffer(0);
		++Scene;
		Time = 0.f;
		NextCast = 0.5f;
		if (Scene == 5 || Scene == 14)
		{
			const EArcMonsterKind Kinds[] = { EArcMonsterKind::Gobelin, EArcMonsterKind::Squelette, EArcMonsterKind::Armure, EArcMonsterKind::Gobelin, EArcMonsterKind::Ogre };
			for (int32 i = 0; i < 5; ++i)
			{
				const FVector At = H->GetActorLocation() + FRotator(0.f, i * 72.f, 0.f).Vector() * 620.f;
				AArcMonster::SpawnMonster(GetWorld(), Kinds[i], FVector(At.X, At.Y, H->GetFeetZ()), 3.f);
			}
		}
		if (Scene == 6) H->ServerLevelUp();
		if (Scene == 11)
		{
			while (H->GetLevel() < ArcData::ThirdSpellLevel)
			{
				if (H->GetOffers().Num() > 0) H->ChooseOffer(0);
				H->ServerLevelUp();
			}
		}
		HUD->ForcedCard = Steps[Scene].Card;
		UE_LOG(LogTemp, Display, TEXT("DEMO %s %llu cartes=%d sorts=%d"), Steps[Scene].Name, GFrameCounter, H->GetOffers().Num(), H->NumSpells());
	}
	if (GetWorld()->IsPaused() || H->NeedsClassChoice()) return;
	if (const AArcCharacterBase* Foe = Nearest(H)) H->SetAim(Foe->GetActorLocation());
	if (Time >= NextCast)
	{
		Slot = (Slot + 1) % (1 + ArcData::MaxSpells);
		H->RequestCast(Slot);
		NextCast = Time + 0.6f;
	}
}

void AArcDemo::Tick(float DeltaSeconds)
{
	using namespace ArcDemoScenes;
	Super::Tick(DeltaSeconds);
	AArcHero* H = PC ? PC->GetHero() : nullptr;
	if (!H) return;
	if (AArcIntro* I = AArcIntro::Get(GetWorld())) { I->Skip(); return; }

	Time += DeltaSeconds;
	if (bAth) { TickAth(H); return; }
	if (Scene < 0 || Time >= Lengths[Scene])
	{
		++Scene;
		Begin(H);
	}

	const AArcCharacterBase* Foe = Nearest(H);
	if (Foe && Scene != EauFeu) H->SetAim(Foe->GetActorLocation());
	if (Scene != Preparation && Scene != Fin && Time >= NextCast)
	{
		if (Scene == EauFeu || Scene == Follet)
		{
			H->RequestCast(1); // la vague du clerc
			NextCast = Time + 0.2f; // tant que le sort n'est pas parti (recharge)
		}
		else
		{
			Slot = (Slot + 1) % (1 + ArcData::MaxSpells);
			H->RequestCast(Slot);
			NextCast = Time + (Slot == 0 ? 0.45f : 0.8f);
		}
	}
	Film(H, DeltaSeconds);
}