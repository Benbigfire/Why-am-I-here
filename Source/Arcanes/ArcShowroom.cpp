#include "ArcShowroom.h"
#include "ArcHero.h"
#include "ArcIntro.h"
#include "ArcModel.h"
#include "ArcMonster.h"
#include "ArcPlayerController.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"

AArcShowroom::AArcShowroom()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AArcShowroom::Put(const TCHAR* Name, const FVector& At, float Scale)
{
	UArcModel* M = UArcModel::Build(this, RootComponent, Name, Scale);
	UE_LOG(LogTemp, Display, TEXT("VITRINE %s : %s"), Name, M ? TEXT("ok") : TEXT("ABSENT"));
	if (!M) return;
	M->SetRelativeLocation(At);
	M->AddLocalRotation(FRotator(0.f, 180.f, 0.f)); // face à la caméra
	Models.Add(M);
}

void AArcShowroom::Look(const FVector& From, const FVector& To, float Fov)
{
	if (!Cam) Cam = GetWorld()->SpawnActor<ACameraActor>();
	Cam->SetActorLocationAndRotation(From, (To - From).Rotation());
	Cam->GetCameraComponent()->SetFieldOfView(Fov);
	Cam->GetCameraComponent()->SetConstraintAspectRatio(false);
	PC->SetViewTarget(Cam);
}

void AArcShowroom::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AArcHero* H = PC ? PC->GetHero() : nullptr;
	if (!H) return;
	if (AArcIntro* I = AArcIntro::Get(GetWorld())) { I->Skip(); return; }
	Time += DeltaSeconds;

	// 0-9 s : petits personnages (repos, marche, frappe). 9-15 s : boss.
	// 15-23 s : vraie mêlée, une classe toutes les 2 s, tous les sorts. 23-42 s : vraie pieuvre. Ensuite : vrai dragon.
	const int32 Want = Time < 9.f ? 0 : Time < 15.f ? 1 : Time < 23.f ? 2 : Time < 42.f ? 3 : 4;
	if (Want != Stage)
	{
		Stage = Want;
		for (UArcModel* M : Models) if (M) M->Clear();
		Models.Reset();
		const FVector O(2000.f, 1700.f, 0.f);
		if (PC->GetHUD()) PC->GetHUD()->bShowHUD = Stage >= 2; // sans menu devant les modèles
		if (Stage == 0)
		{
			H->bGodMode = true;
			const TCHAR* Front[] = { TEXT("guerrier"), TEXT("mage"), TEXT("clerc"), TEXT("archer"), TEXT("gobelin"), TEXT("follet") };
			const TCHAR* Back[] = { TEXT("squelette"), TEXT("armure"), TEXT("mutant"), TEXT("anguille"), TEXT("ogre"), TEXT("tentacule") };
			for (int32 i = 0; i < 6; ++i)
			{
				Put(Front[i], O + FVector(0.f, (i - 2.5f) * 200.f, 0.f));
				Put(Back[i], O + FVector(330.f, (i - 2.5f) * 250.f, 0.f));
			}
			Look(O + FVector(-950.f, 0.f, 620.f), O + FVector(150.f, 0.f, 110.f), 65.f);
		}
		else if (Stage == 1)
		{
			Put(TEXT("dragon"), O + FVector(300.f, 0.f, 0.f));
			Put(TEXT("pieuvre"), O + FVector(300.f, 1150.f, 0.f), 1.5f);
			Look(O + FVector(-1500.f, 500.f, 950.f), O + FVector(300.f, 500.f, 200.f), 70.f);
		}
		else if (Stage == 3)
		{
			PC->Arc_Boss(TEXT("pieuvre"));
			Look(FVector(0.f, -1900.f, 1100.f), FVector(0.f, 0.f, 80.f), 60.f);
		}
		else if (Stage == 4)
		{
			PC->SetViewTarget(H);
			PC->Arc_Boss(TEXT("dragon"));
		}
		else
		{
			PC->SetViewTarget(H);
			H->SetClass(TEXT("guerrier"));
			const EArcMonsterKind Kinds[] = { EArcMonsterKind::Gobelin, EArcMonsterKind::Squelette, EArcMonsterKind::Armure, EArcMonsterKind::Follet, EArcMonsterKind::Mutant, EArcMonsterKind::Ogre };
			for (int32 i = 0; i < 6; ++i)
			{
				const FVector At = H->GetActorLocation() + FRotator(0.f, i * 60.f, 0.f).Vector() * 520.f;
				AArcMonster::SpawnMonster(GetWorld(), Kinds[i], FVector(At.X, At.Y, H->GetFeetZ()), 4.f);
			}
		}
	}

	const int32 NewBeat = FMath::FloorToInt(Time / 0.4f);
	if (Stage == 2 && NewBeat != Beat)
	{
		const TCHAR* Classes[] = { TEXT("guerrier"), TEXT("mage"), TEXT("clerc"), TEXT("archer") };
		const int32 K = FMath::Clamp(FMath::FloorToInt((Time - 15.f) / 2.f), 0, 3);
		if (NewBeat % 5 == 0) H->SetClass(Classes[K]);
		H->RequestCast(NewBeat % (1 + ArcData::MaxSpells));
	}
	Beat = NewBeat;

	FArcPose P;
	const float T = Stage == 0 ? Time : Time - 9.f;
	const float Part = Stage == 0 ? 3.f : 2.f;
	if (T > Part && T < Part * 2.f) { P.Speed = 500.f; P.Fly = 1.f; }
	if (T >= Part * 2.f)
	{
		const float A = FMath::Fmod(T - Part * 2.f, 1.f);
		P.Back = A < 0.5f ? A * 2.f : 0.f;
		P.Strike = A >= 0.5f ? FMath::Min(1.f, (1.f - A) / 0.3f) : 0.f;
		P.Face = EArcFace::Attaque;
	}
	for (UArcModel* M : Models) if (M) M->Animate(DeltaSeconds, P);
}
