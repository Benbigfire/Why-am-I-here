#include "ArcVitrine.h"
#include "ArcLisible.h"
#include "ArcAbilities.h"
#include "ArcFx.h"
#include "ArcGameMode.h"
#include "ArcHero.h"
#include "ArcIntro.h"
#include "ArcMonster.h"
#include "ArcPickup.h"
#include "ArcProjectile.h"
#include "ArcRules.h"
#include "ArcZone.h"
#include "ArcElements.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace
{
	const float ShotTimes[] = { 0.05f, 0.12f, 0.2f, 0.32f, 0.5f, 0.85f };
	constexpr float SceneLen = 1.5f;
	const FVector VitrineAim(520.f, 0.f, 0.f);
}

AArcVitrine::AArcVitrine()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AArcVitrine::StartIfAsked(UWorld* W)
{
	FString List;
	if (!FParse::Value(FCommandLine::Get(), TEXT("ArcVitrine="), List, false) || !W || W->GetNetMode() == NM_Client) return;
	AArcVitrine* V = W->SpawnActor<AArcVitrine>();
	if (!V) return;
	List.ParseIntoArray(V->Names, TEXT(","));
	V->Folder = FPaths::ProjectSavedDir() / TEXT("Vitrine");
	FParse::Value(FCommandLine::Get(), TEXT("ArcVitrineDossier="), V->Folder);
	FParse::Value(FCommandLine::Get(), TEXT("ArcVitrineZoom="), V->Zoom); // 1 = distance du jeu
	V->bFilm = FParse::Param(FCommandLine::Get(), TEXT("ArcVitrineFilm")); // toutes les images à 30/s, pour en faire une vidéo
}

void AArcVitrine::Clean()
{
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It) It->Destroy();
	for (TActorIterator<AArcProjectile> It(GetWorld()); It; ++It) It->Destroy();
	for (TActorIterator<AArcZone> It(GetWorld()); It; ++It) It->Destroy();
	if (AArcElements* El = AArcElements::Get(GetWorld())) El->ClearAll();
	for (TActorIterator<AArcPickup> It(GetWorld()); It; ++It) It->Destroy();
	for (TActorIterator<AArcFx> It(GetWorld()); It; ++It) It->Destroy();
}

bool AArcVitrine::PlayUpgrade(AArcHero* H, FName Id, const FVector& Ground)
{
	for (const FArcClassDef& C : ArcData::Classes())
	{
		const FArcUpgradeDef* U = ArcData::FindUpgrade(C.Id, Id);
		if (!U || U->For.IsNone()) continue;
		TArray<FName> Spells, Upgrades;
		Spells.Add(U->For);
		if (!U->After.IsNone()) Upgrades.Add(U->After);
		Upgrades.Add(Id);
		FArcAbility A = ArcData::BuildKit(C.Id, Spells, Upgrades, {}).Abilities[1];
		if (A.Perk.Echo > 0.f) A.Perk.Echo = 1.f; // dans la vitrine, la chance sourit toujours
		// un groupe à portée, un autre plus loin ; ils ne font pas mal, et les plus faibles tombent au premier coup
		const FVector Spots[] = { { 0, 0, 0 }, { 130, 120, 0 }, { 110, -150, 0 }, { 280, 30, 0 }, { -110, 210, 0 }, { 80, 900, 0 }, { 200, 1010, 0 } };
		for (int32 i = 0; i < int32(UE_ARRAY_COUNT(Spots)); ++i)
		{
			AArcMonster::SpawnMonster(GetWorld(), EArcMonsterKind::Gobelin, ArcRules::GroundPoint(GetWorld(), Ground + Spots[i] + FVector(0, 0, 100)), i % 2 ? 30.f : 0.3f, 0.f);
		}
		H->ExecuteAbility(A, Ground, nullptr);
		return true;
	}
	return false;
}

void AArcVitrine::Play(const FString& Name)
{
	UWorld* W = GetWorld();
	APlayerController* PC = W->GetFirstPlayerController();
	AArcHero* H = PC ? Cast<AArcHero>(PC->GetPawn()) : nullptr;
	if (!H) return;
	int32 Cut = Name.Len();
	while (Cut > 0 && FChar::IsDigit(Name[Cut - 1])) --Cut;
	const FString Kind = Name.Left(Cut);
	const int32 N = Cut < Name.Len() ? FCString::Atoi(*Name.Mid(Cut)) : 0;
	const FVector Ground = ArcRules::GroundPoint(W, Home + VitrineAim * 0.8f + FVector(0, 0, 100));
	const FVector Mid = Ground + FVector(0, 0, 60);
	const FLinearColor Col = Arc::ElementColor(EArcElement(FMath::Clamp(N, 0, 7)));

	if (Kind == TEXT("zone"))
	{
		FArcZoneSpec Z;
		Z.Kind = EArcZoneKind(FMath::Clamp(N, 0, 9));
		Z.Radius = 320.f; Z.Duration = 6.f; Z.Damage = 1.f; Z.Heal = 1.f;
		Z.Element = Z.Kind == EArcZoneKind::StormCloud ? EArcElement::Lightning : EArcElement::None;
		ArcRules::SpawnZone(W, Ground, Z, H);
	}
	else if (Kind == TEXT("eau") || Kind == TEXT("feu") || Kind == TEXT("courant") || Kind == TEXT("vent"))
	{
		// eau1 : versée sur un feu ; courant : l'eau, puis l'éclair une seconde après ; vent : il pousse une flaque
		AArcElements* El = AArcElements::Get(W);
		if (!El) return;
		if (Kind == TEXT("feu") || N == 1) El->Ignite(Ground, 220.f, 1.f, H, 3.f);
		if (Kind != TEXT("feu") && N != 1) El->Spill(Ground, 260.f, H);
		FTimerHandle Later;
		W->GetTimerManager().SetTimer(Later, FTimerDelegate::CreateWeakLambda(El, [El, Kind, N, Ground]()
		{
			if (Kind == TEXT("eau") && N == 1) El->Spill(Ground + FVector(0, 120, 0), 220.f, nullptr);
			if (Kind == TEXT("courant")) El->Shock(Ground - FVector(0, 220, 0), 120.f, 1.f, nullptr);
			if (Kind == TEXT("vent")) El->Wind(Ground - FVector(0, 500, 0), FVector(0, 1, 0), 1100.f, 35.f);
		}), 1.f, false);
	}
	else if (Kind == TEXT("coffre"))
	{
		// à côté du héros : personne ne le touche, on l'ouvre nous-mêmes
		AArcPickup* Chest = AArcPickup::SpawnChest(W, Ground);
		if (Chest) Chest->OpenChest();
	}
	else if (Kind == TEXT("butin"))
	{
		const TArray<FArcItemDef>& All = ArcData::Items();
		AArcPickup::Toss(W, Home + VitrineAim * 0.4f, Ground, EArcPickupKind::Item, All[FMath::Clamp(N, 0, All.Num() - 1)].Id);
	}
	else if (Kind == TEXT("burst")) AArcFx::Burst(W, Mid, 200.f, Col);
	else if (Kind == TEXT("ring")) AArcFx::Ring(W, Ground, 320.f, Col);
	else if (Kind == TEXT("beam")) AArcFx::Beam(W, Home + FVector(50, -200, 40), Mid + FVector(100, 250, 0), Col, 0.28f, true, 14.f);
	else if (Kind == TEXT("souffle")) AArcFx::Cone(W, Home, FVector(1, 0, 0), 1000.f, 55.f, Arc::ElementColor(EArcElement::Fire));
	else if (Kind == TEXT("alerte")) AArcFx::Telegraph(W, Ground, 300.f, 1.f);
	else if (Kind == TEXT("alerteligne")) AArcFx::TelegraphLine(W, Ground - FVector(400, 0, 0), Ground + FVector(400, 0, 0), 220.f, 1.f);
	else if (Kind == TEXT("pilier")) AArcFx::Pillar(W, Ground, 60.f, FLinearColor(1.f, 0.9f, 0.5f));
	else if (Kind == TEXT("plouf")) AArcFx::Splash(W, Ground, 180.f, FLinearColor(0.5f, 0.75f, 1.f));
	else if (Kind == TEXT("fumee")) AArcFx::Burst(W, Mid, 200.f, FLinearColor(0.8f, 0.85f, 0.9f));
	else if (Kind == TEXT("crachat"))
	{
		FArcAbility A;
		A.Id = TEXT("crachat"); A.Form = EArcForm::Projectile; A.Speed = 900; A.Size = 30; A.Element = EArcElement::Poison; A.Color = Arc::ElementColor(EArcElement::Poison); A.Life = 2;
		AArcProjectile::Launch(W, A, Home + FVector(60, 0, 25), FVector(1, 0, 0), H);
	}
	else if (Name.StartsWith(TEXT("tenue-")))
	{
		H->DebugWear(Name.Mid(6));
		H->TeleportTo(Home + VitrineAim * 0.7f, FRotator(0.f, 150.f, 0.f), false, true); // au centre de l'image, de trois quarts face
	}
	else if (PlayUpgrade(H, FName(*Name), Ground)) {}
	else
	{
		// une cible pour que l'impact se voie ; elle ne bouge pas et ne meurt pas
		if (AArcMonster* M = AArcMonster::SpawnMonster(W, EArcMonsterKind::Squelette, Ground + FVector(0, 0, 100), 100.f, 0.f))
		{
			M->SetActorTickEnabled(false);
		}
		// lance comme le ferait le joueur, mais sans recharge ni coût
		FArcKit Kit; // tous les sorts de la classe, appris ou non
		if (const FArcClassDef* Def = ArcData::FindClass(FName(*Kind))) Kit.Abilities = Def->Abilities;
		if (Kit.Abilities.IsValidIndex(N) && Kit.Abilities[N].IsValid())
		{
			ArcLisible::Calm(Kit.Abilities[N], N == 0); // tel qu'en jeu
			const FVector At = Kit.Abilities[N].Form == EArcForm::Melee ? Home + FVector(200, 0, 0) : Ground;
			H->ExecuteAbility(Kit.Abilities[N], At, nullptr);
		}
	}
}

void AArcVitrine::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UWorld* W = GetWorld();
	APlayerController* PC = W->GetFirstPlayerController();
	AArcHero* H = PC ? Cast<AArcHero>(PC->GetPawn()) : nullptr;
	if (!H || Names.Num() == 0) return;
	if (AArcIntro* I = AArcIntro::Get(W)) { I->Skip(); return; }
	Warm += DeltaSeconds;
	if (Warm < 2.5f) return;
#if WITH_EDITOR
	if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { FPlatformProcess::Sleep(0.05f); return; }
#endif
	if (!Cam)
	{
		if (AArcGameMode* GM = W->GetAuthGameMode<AArcGameMode>()) GM->SetActorTickEnabled(false); // pas de vagues de monstres
		H->bGodMode = true;
		Home = H->GetActorLocation();
		Cam = W->SpawnActor<ACameraActor>();
		const FVector Off = FVector(-1118.f, 0.f, 1658.f) * Zoom;
		Cam->SetActorLocationAndRotation(Home + VitrineAim * 0.7f + Off, (-Off).Rotation());
		Cam->GetCameraComponent()->SetFieldOfView(55.f);
		Cam->GetCameraComponent()->bConstrainAspectRatio = false;
		if (PC->GetHUD()) PC->GetHUD()->bShowHUD = false;
		T = SceneLen;
	}
	if (PC->GetViewTarget() != Cam) PC->SetViewTarget(Cam);

	T += DeltaSeconds;
	const float Len = Pass == 0 ? 0.6f : SceneLen;
	if (T >= Len)
	{
		Clean();
		if (++Index >= Names.Num())
		{
			Index = 0;
			if (++Pass > 1)
			{
				UE_LOG(LogTemp, Display, TEXT("VITRINE TERMINEE"));
				FPlatformMisc::RequestExit(false);
				Names.Reset();
				return;
			}
		}
		T = 0.f;
		Shot = 0;
		H->TeleportTo(Home, FRotator::ZeroRotator, false, true);
		Play(Names[Index]);
		return;
	}
	if (bFilm)
	{
		if (Pass == 1 && ++Frame % 2 == 0) FScreenshotRequest::RequestScreenshot(Folder / FString::Printf(TEXT("film_%05d.png"), Frame / 2), false, false);
		return;
	}
	if (Pass == 1 && Shot < UE_ARRAY_COUNT(ShotTimes) && T >= ShotTimes[Shot] - 0.001f)
	{
		FScreenshotRequest::RequestScreenshot(Folder / FString::Printf(TEXT("%s_%d.png"), *Names[Index], Shot), false, false);
		++Shot;
	}
}
