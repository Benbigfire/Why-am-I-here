#include "ArcEntremonde.h"
#include "ArcArena.h"
#include "ArcClay.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMapCore.h"
#include "ArcModel.h"
#include "ArcSound.h"
#include "ArcTable.h"
#include "ArcTypes.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"

TWeakObjectPtr<AArcEntremonde> AArcEntremonde::Active;

// pas de « using » pour tout le fichier : Unreal compile plusieurs fichiers d'un bloc, et ces noms courts gêneraient les autres
namespace ArcEntreLook
{
	using namespace ArcEntremonde;
	static TAutoConsoleVariable<int32> CVarCalm(TEXT("arc.EntremondeCalme"), 0, TEXT("1 : moins de roulis, de zoom et de flou entre la tour et le désert"));

	static FVector Vec(const FVec& P) { return FVector(P.X, P.Y, P.Z); }
	static FLinearColor Tone(const FRgb& P) { return FLinearColor(FColor(P.R, P.G, P.B)); }

	/** Les textes du passage. */
	static const TCHAR* Words(ELine L)
	{
		switch (L)
		{
		case ELine::Break: return TEXT("Casse.");
		case ELine::PickUp: return TEXT("Ramasse la pâte.");
		case ELine::Bridge: return TEXT("Un tas peut devenir un pont.");
		case ELine::Weapon: return TEXT("Et la pâte devient ton arme.");
		case ELine::Pick: return TEXT("Ramasse la pâte");
		case ELine::GoTable: return TEXT("Approche de la table");
		default: return TEXT("");
		}
	}
}

AArcEntremonde::AArcEntremonde()
{
	using namespace ArcEntreLook;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork; // après le héros : la caméra ne tremble pas derrière lui
	bReplicates = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Movable);
}

AArcEntremonde* AArcEntremonde::Get(const UWorld* W)
{
	using namespace ArcEntreLook;
	AArcEntremonde* E = Active.Get();
	return E && !E->bOver && E->GetWorld() == W ? E : nullptr;
}
bool AArcEntremonde::IsWatching(const UWorld* W) { using namespace ArcEntremonde; const AArcEntremonde* E = Get(W); return E && !Playable(E->Step); }
bool AArcEntremonde::IsRaw(const UWorld* W) { using namespace ArcEntremonde; const AArcEntremonde* E = Get(W); return E && Inside(E->Step); }
bool AArcEntremonde::IsBare(const UWorld* W) { using namespace ArcEntremonde; const AArcEntremonde* E = Get(W); return E && Inside(E->Step) && !E->bArmed; }
bool AArcEntremonde::IsFlying(const UWorld* W)
{
	using namespace ArcEntreLook;
	const AArcEntremonde* E = Get(W);
	return E && (E->Step == EStep::Aspire || E->Step == EStep::Waves || E->Step == EStep::Lift || E->Step == EStep::Fall) && Body(E->Step, E->Time).Off.Z > 5.f;
}
float AArcEntremonde::WakeAlpha(const UWorld* W)
{
	using namespace ArcEntreLook;
	const AArcEntremonde* E = Get(W);
	return E ? 1.f - Body(E->Step, E->Time).Lying : 1.f;
}

AArcEntremonde* AArcEntremonde::Begin(AArcHero* InHero, EStep From)
{
	using namespace ArcEntreLook;
	UWorld* W = InHero ? InHero->GetWorld() : nullptr;
	if (!W || Get(W)) return nullptr;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArcEntremonde* E = W->SpawnActor<AArcEntremonde>(AArcEntremonde::StaticClass(), FTransform::Identity, P);
	if (!E) return nullptr;
	Active = E;
	E->Hero = InHero;
	E->Cam = W->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, P);
	if (E->Cam) E->Cam->GetCameraComponent()->bConstrainAspectRatio = false;
	for (const TCHAR* Name : { TEXT("neutre"), TEXT("entre_vague"), TEXT("entre_ile"), TEXT("entre_trou") }) E->Models.Add(UArcModel::Preload(Name));
	for (int32 i = 0; i < FMath::Max(Spiral, Dreams); ++i)
	{
		UStaticMeshComponent* Ball = Arc::AddPart(E, E->RootComponent, TEXT("Sphere"), FVector::ZeroVector, FVector::OneVector, FRotator::ZeroRotator, FLinearColor::White, 0.f);
		Ball->SetVisibility(false);
		E->Balls.Add(Ball);
		E->BallColor.Add(FLinearColor::White);
	}
	if (const AArcGameState* G = W->GetGameState<AArcGameState>()) E->StartFloor = G->Floor;
	E->Go(From);
	return E;
}

void AArcEntremonde::Hold(bool bHeld)
{
	using namespace ArcEntreLook;
	if (!Hero) return;
	UCharacterMovementComponent* M = Hero->GetCharacterMovement();
	if (bHeld)
	{
		Hero->CancelCast();
		Hero->ClientResetMove();
		M->StopMovementImmediately();
		M->DisableMovement();
	}
	else if (M->MovementMode == MOVE_None) M->SetMovementMode(MOVE_Walking);
}

void AArcEntremonde::Go(EStep Next)
{
	using namespace ArcEntreLook;
	AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>();
	if (!GM || !Hero) { Finish(); return; }
	Step = Next;
	Time = 0.f;
	StartYaw = float(Hero->GetActorRotation().Yaw);
	if (Next == EStep::Waves)
	{
		GM->EnterEntremonde(); // derrière le voile clair : l'étage change
		if (!AArcArena::IsEntremonde()) { Finish(); return; }
		BuildWorld();
	}
	if (Next == EStep::Fall)
	{
		ClearTable();
		for (USceneComponent* S : Scenery) if (S) S->SetVisibility(false, true);
		for (UInstancedStaticMeshComponent* W : Waves) if (W) W->SetVisibility(false);
		GM->LeaveEntremonde();
		if (!AArcArena::IsOuest()) { Finish(); return; }
	}
	const bool bFeet = Next == EStep::Aspire || Next == EStep::Waves || Next == EStep::Sleep || Next == EStep::Lift || Next == EStep::Fall;
	if (bFeet)
	{
		const FVector At = Hero->GetActorLocation();
		Base = Next == EStep::Waves ? FVector::ZeroVector : FVector(At.X, At.Y, AArcArena::FloorHeight(At));
	}
	if (Next == EStep::Aspire || Next == EStep::Waves || Next == EStep::Fall) Focus = Base;
	Hold(!Playable(Next));
	if (Playable(Next))
	{
		Hero->SetActorRotation(FRotator(0.f, Hero->GetActorRotation().Yaw, 0.f));
		Last = Hero->GetActorLocation();
		Walked = 0.f;
	}
	if (Next == EStep::Gather) PlaceClay();
	if (Next == EStep::Table) PlaceTable();

	switch (Next)
	{
	case EStep::Aspire: if (!ArcSound::Cue2D(this, TEXT("entre_aspire"))) ArcSound::Play2D(this, EArcSfx::Wind, 1.f, 0.7f); break;
	case EStep::Waves: if (!ArcSound::Cue2D(this, TEXT("entre_vague"))) ArcSound::Play2D(this, EArcSfx::Whoosh, 0.9f, 0.45f); break;
	case EStep::Wake: case EStep::Rise: if (!ArcSound::Cue2D(this, TEXT("entre_reveil"))) ArcSound::Play2D(this, EArcSfx::Drip, 0.7f); break;
	case EStep::Sleep: ArcSound::Cue2D(this, TEXT("entre_souffle")); break;
	case EStep::Lift: if (!ArcSound::Cue2D(this, TEXT("entre_couleur"))) ArcSound::Play2D(this, EArcSfx::Wind, 1.f, 0.85f); break;
	default: break;
	}
}

void AArcEntremonde::Skip()
{
	using namespace ArcEntreLook;
	if (Playable(Step) || bOver) return;
	Time = FMath::Max(Time, Length(Step) - 0.02f); // l'image suivante finit ce moment
}

void AArcEntremonde::Finish()
{
	using namespace ArcEntreLook;
	if (bOver) return;
	bOver = true;
	ClearTable();
	if (Hero)
	{
		Hold(false);
		Hero->SetActorRotation(FRotator(0.f, Hero->GetActorRotation().Yaw, 0.f));
		if (APlayerController* PC = Cast<APlayerController>(Hero->GetController())) PC->SetViewTargetWithBlend(Hero, Step == EStep::Fall ? 0.8f : 0.f, VTBlend_Cubic);
	}
	SetActorHiddenInGame(true);
	SetLifeSpan(1.f); // la caméra reste le temps du fondu
}

void AArcEntremonde::EndPlay(const EEndPlayReason::Type Reason)
{
	using namespace ArcEntreLook;
	if (Cam) Cam->Destroy();
	if (Active.Get() == this) Active.Reset();
	Super::EndPlay(Reason);
}

void AArcEntremonde::Tick(float DeltaSeconds)
{
	using namespace ArcEntreLook;
	Super::Tick(DeltaSeconds);
	if (bOver) return;
	// un autre étage demandé par le menu Debug, un héros refait, la partie quittée : on s'efface
	if (!IsValid(Hero) || Hero->IsDead() || (Inside(Step) && !AArcArena::IsEntremonde()) || (Step == EStep::Fall && !AArcArena::IsOuest())) { Finish(); return; }
	if (const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>(); Step == EStep::Aspire && G && G->Floor != StartFloor) { Finish(); return; }

	const float Before = Time;
	Time += DeltaSeconds;
	Clock += DeltaSeconds;
	Flow += FlowSpeed(Step, Time) * DeltaSeconds;
	auto Passed = [&](float At) { return Before < At && Time >= At; };

	if (Inside(Step) && !bSaved) if (AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>()) bSaved = GM->StoreRun(false);

	// ----- Les sons et la poussière des scènes -----
	if (Step == EStep::Dream)
	{
		if (Passed(DreamBreak)) { if (!ArcSound::Cue2D(this, TEXT("casse_pot"))) ArcSound::Play2D(this, EArcSfx::HitHeavy, 0.9f); }
		if (Passed(DreamAt[2])) ArcSound::Play2D(this, EArcSfx::Drip, 0.6f, 0.8f);
		if (Passed(DreamAt[3])) ArcSound::Play2D(this, EArcSfx::Guitar, 0.5f);
		if (Passed(DreamAt[4])) ArcSound::Play2D(this, EArcSfx::Anvil, 0.6f, 1.2f);
	}
	if (Step == EStep::Fall && Passed(LandAt))
	{
		if (!ArcSound::Cue2D(this, TEXT("entre_monde"))) ArcSound::Play2D(this, EArcSfx::Thump, 1.f);
		if (AArcGameState* G = GetWorld()->GetGameState<AArcGameState>()) G->MulticastBurst(Base + FVector(0, 0, 40), 260.f, FLinearColor(0.9f, 0.7f, 0.42f));
	}

	// ----- Ce que fait le joueur -----
	bool bNext = Length(Step) > 0.f && Time >= Length(Step);
	if (Step == EStep::Walk)
	{
		Walked += FVector::Dist2D(Last, Hero->GetActorLocation());
		Last = Hero->GetActorLocation();
		bNext |= Walked > WalkEnough && Time > 3.f;
	}
	if (Step == EStep::Gather) { Picked = TakeClay(DeltaSeconds); bNext = Picked >= PickCount; }
	if (Step == EStep::Table && !bArmed && MakeWeapon(DeltaSeconds)) { bArmed = true; Time = 0.f; ArcSound::Play2D(this, EArcSfx::Anvil, 0.9f); }
	if (Step == EStep::Table) bNext = bArmed && Time > 1.6f; // le temps de la voir dans sa main

	MoveHero(DeltaSeconds);
	MoveCamera(DeltaSeconds);
	Draw(DeltaSeconds);
	if (!bNext) return;
	if (EStep(int(Step) + 1) == EStep::Done) Finish();
	else
	{
		Go(EStep(int(Step) + 1));
		if (bOver) return;
		// la première image du moment suivant, tout de suite : jamais une image de l'ancien
		MoveHero(0.f);
		MoveCamera(0.f);
		Draw(0.f);
	}
}

void AArcEntremonde::MoveHero(float DeltaSeconds)
{
	using namespace ArcEntreLook;
	if (Playable(Step)) return;
	const FBodyPose P = Body(Step, Time);
	const float Half = Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	FRotator Turn(P.Pitch, P.Yaw, P.Roll);
	// il finit de se tourner, au lieu de sauter d'une direction à l'autre
	if (Step == EStep::Sleep) Turn.Yaw = FMath::FixedTurn(float(Hero->GetActorRotation().Yaw), P.Yaw, 260.f * DeltaSeconds);
	if (Step == EStep::Lift || Step == EStep::Aspire) Turn.Yaw += StartYaw;
	Hero->SetActorLocationAndRotation(Base + Vec(P.Off) + FVector(0, 0, Half + 2.f), Turn, false, nullptr, ETeleportType::TeleportPhysics);
}

void AArcEntremonde::MoveCamera(float DeltaSeconds)
{
	using namespace ArcEntreLook;
	const FVector At = Hero->GetActorLocation();
	const FVector Want = Playable(Step) ? FVector(At.X, At.Y, 0.f) : Base;
	Focus = DeltaSeconds > 0.f ? FMath::VInterpTo(Focus, Want, DeltaSeconds, 5.f) : Focus;
	if (!Cam) return;
	const FView S = View(Step, Time, CVarCalm.GetValueOnGameThread() != 0);
	const FVector Eye = Focus + Vec(S.Eye);
	FRotator R = (Focus + Vec(S.Look) - Eye).Rotation();
	R.Roll = S.Roll;
	Cam->SetActorLocationAndRotation(Eye, R);
	UCameraComponent* Lens = Cam->GetCameraComponent();
	Lens->SetFieldOfView(S.Fov);
	// l'arène coupe le flou de mouvement ; ici, c'est lui qui fait la vitesse
	Lens->PostProcessBlendWeight = S.Blur > 0.01f ? 1.f : 0.f;
	Lens->PostProcessSettings.bOverride_MotionBlurAmount = true;
	Lens->PostProcessSettings.MotionBlurAmount = 0.6f * S.Blur;
	Lens->PostProcessSettings.bOverride_MotionBlurMax = true;
	Lens->PostProcessSettings.MotionBlurMax = 6.f;
	Lens->PostProcessSettings.bOverride_MotionBlurTargetFPS = true;
	Lens->PostProcessSettings.MotionBlurTargetFPS = 30;
	if (APlayerController* PC = Cast<APlayerController>(Hero->GetController())) if (PC->GetViewTarget() != Cam.Get()) PC->SetViewTarget(Cam.Get());
}

UStaticMeshComponent* AArcEntremonde::AddModel(const TCHAR* Model, const TCHAR* Fallback, const FVector& At, const FVector& Scale, const FVector& FallbackScale, const FLinearColor& Color)
{
	using namespace ArcEntreLook;
	UStaticMesh* M = UArcModel::Mesh(Model, TEXT("corps"));
	UStaticMeshComponent* S = Arc::AddPart(this, RootComponent, Fallback, At, M ? Scale : FallbackScale, FRotator::ZeroRotator, Color, 0.f);
	if (M) { S->SetStaticMesh(M); S->SetMaterial(0, UArcModel::Clay()); }
	S->SetCastShadow(false);
	return S;
}

void AArcEntremonde::BuildWorld()
{
	using namespace ArcEntreLook;
	if (Waves.Num() > 0) return;
	// ----- Le ciel : une grande boule vue de l'intérieur. Le fond : un plan sous les rouleaux -----
	UStaticMeshComponent* Sky = Arc::AddPart(this, RootComponent, TEXT("Sphere"), FVector::ZeroVector, FVector(-560.f, 560.f, 560.f), FRotator::ZeroRotator, FLinearColor(0.9f, 0.62f, 0.55f), 0.8f);
	Sky->SetCastShadow(false);
	UStaticMeshComponent* Deep = Arc::AddPart(this, RootComponent, TEXT("Cube"), FVector(2500.f, 0.f, DeepZ - 100.f), FVector(300.f, 420.f, 2.f), FRotator::ZeroRotator, Tone(DeepColor), 0.f);
	Deep->SetCastShadow(false);
	DeepPaint = Cast<UMaterialInstanceDynamic>(Deep->GetMaterial(0));
	Scenery = { Sky, Deep, AddModel(TEXT("entre_ile"), TEXT("Cylinder"), FVector::ZeroVector, FVector::OneVector, FVector(13.f, 13.f, 1.f), FLinearColor(FColor(91, 74, 168))) };
	if (!UArcModel::Mesh(TEXT("entre_ile"), TEXT("corps"))) Scenery.Last()->SetRelativeLocation(FVector(0, 0, -50.f));

	// ----- Les vagues : un lot par rouleau, que l'on déplace d'un bloc -----
	UStaticMesh* Roll = UArcModel::Mesh(TEXT("entre_vague"), TEXT("corps"));
	UMaterialInterface* Clay = UArcModel::Clay();
	for (int32 i = 0; i < Rows; ++i)
	{
		UInstancedStaticMeshComponent* R = NewObject<UInstancedStaticMeshComponent>(this);
		R->SetStaticMesh(Roll && Clay ? Roll : Arc::Shape(TEXT("Cylinder")));
		R->SetMobility(EComponentMobility::Movable);
		R->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		R->SetCastShadow(false);
		R->SetReceivesDecals(false);
		R->SetupAttachment(RootComponent);
		// sans les modèles importés : de simples cylindres couchés
		if (Roll && Clay) for (int32 k = 0; k < WavePieces; ++k) R->AddInstance(FTransform(FRotator(0.f, 90.f, 0.f), FVector(0.f, (k - (WavePieces - 1) * 0.5f) * WavePeriod, 0.f)));
		else R->AddInstance(FTransform(FRotator(0.f, 0.f, 90.f), FVector::ZeroVector, FVector(4.2f, 4.2f, WavePieces * WavePeriod / 100.f)));
		R->RegisterComponent();
		if (Roll && Clay)
		{
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Clay, R);
			R->SetMaterial(0, MID);
			WavePaint.Add(MID);
		}
		else WavePaint.Add(Arc::Paint(R, FLinearColor::White, 0.f));
		Waves.Add(R);
	}
	Lit = -1.f;
}

void AArcEntremonde::ShowBall(int32 I, const ArcEntremonde::FBall& B, const FLinearColor& Color)
{
	using namespace ArcEntreLook;
	UStaticMeshComponent* S = Balls.IsValidIndex(I) ? Balls[I].Get() : nullptr;
	if (!S) return;
	const bool bShown = B.R > 0.5f;
	if (S->IsVisible() != bShown) S->SetVisibility(bShown);
	if (!bShown) return;
	S->SetWorldLocationAndRotation(Base + Vec(B.P), FRotator::ZeroRotator);
	S->SetWorldScale3D(FVector(B.R / 50.f));
	if (BallColor[I] != Color)
	{
		BallColor[I] = Color;
		Arc::SetColor(Cast<UMaterialInstanceDynamic>(S->GetMaterial(0)), Color, 0.f);
	}
}

void AArcEntremonde::Draw(float)
{
	using namespace ArcEntreLook;
	// ----- Les vagues -----
	if (Inside(Step))
	{
		const float W = Wild(Step, Time), Glow = Light(Step, Time);
		for (int32 i = 0; i < Waves.Num(); ++i)
		{
			const FRow R = Row(i, Flow, Clock, W);
			Waves[i]->SetRelativeTransform(FTransform(FRotator::ZeroRotator, FVector(R.X, R.Y, R.Z), FVector(R.Scale, 1.f, R.Scale)));
		}
		if (FMath::Abs(Glow - Lit) > 0.004f)
		{
			Lit = Glow;
			for (int32 i = 0; i < WavePaint.Num(); ++i) Arc::SetColor(WavePaint[i], Tone(WaveColor(i)) * Glow, 0.f);
			Arc::SetColor(DeepPaint, Tone(DeepColor) * Glow, 0.f);
			if (UStaticMeshComponent* Sky = Cast<UStaticMeshComponent>(Scenery.Num() > 0 ? Scenery[0].Get() : nullptr)) Arc::SetColor(Cast<UMaterialInstanceDynamic>(Sky->GetMaterial(0)), FLinearColor(0.9f, 0.62f, 0.55f) * Glow, 0.8f);
		}
	}

	// ----- Le trou dans le ciel -----
	const FMouth M = ArcEntremonde::Mouth(Step, Time);
	if (M.bShown && !Mouth)
	{
		Mouth = AddModel(TEXT("entre_trou"), TEXT("Sphere"), FVector::ZeroVector, FVector::OneVector, FVector(18.f, 18.f, 1.f), FLinearColor(1.f, 0.85f, 0.6f));
		Clouds = NewObject<UInstancedStaticMeshComponent>(this);
		UStaticMesh* Cloud = ArcClay::Mesh(TEXT("nuage"));
		Clouds->SetStaticMesh(Cloud ? Cloud : Arc::Shape(TEXT("Sphere")));
		Clouds->SetMobility(EComponentMobility::Movable);
		Clouds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Clouds->SetCastShadow(false);
		Clouds->SetupAttachment(RootComponent);
		for (int32 i = 0; i < Puffs; ++i)
		{
			const FPuff P = Puff(i);
			Clouds->AddInstance(FTransform(FRotator(0.f, i * 77.f, 0.f), Vec(P.P), FVector(P.R, P.R, P.Tall) / 50.f));
		}
		Clouds->RegisterComponent();
		if (UMaterialInterface* Clay = UArcModel::Clay()) Clouds->SetMaterial(0, UMaterialInstanceDynamic::Create(Clay, Clouds));
	}
	if (Mouth)
	{
		if (Mouth->IsVisible() != M.bShown) { Mouth->SetVisibility(M.bShown); Clouds->SetVisibility(M.bShown); }
		if (M.bShown)
		{
			Mouth->SetWorldLocationAndRotation(Base + Vec(M.Place), FRotator(0.f, M.Turn, 0.f));
			Mouth->SetWorldScale3D(FVector(M.Scale));
			Clouds->SetWorldLocation(Base + Vec(M.Place));
			// de nuit en haut de la tour, clairs dans l'entremonde
			if (Time < 0.7f) Arc::SetColor(Cast<UMaterialInstanceDynamic>(Clouds->GetMaterial(0)), Step == EStep::Aspire ? FLinearColor(0.42f, 0.4f, 0.6f) : FLinearColor(0.95f, 0.85f, 0.78f), 0.6f);
		}
	}

	// ----- Les boules : aspirées en spirale, ou figures du rêve -----
	const bool bSpiral = Step == EStep::Aspire || Step == EStep::Lift;
	const FVec Eye = View(Step, Time, false).Eye;
	for (int32 i = 0; i < Balls.Num(); ++i)
	{
		FBall B;
		if (bSpiral && i < Spiral) B = Sucked(i, Time, 2600.f, Eye);
		else if (Step == EStep::Dream && i < Dreams) B = Dream(i, Time);
		ShowBall(i, B, Tone(bSpiral ? WaveColor(B.Color) : ClayColor(B.Color)));
	}
}

FString AArcEntremonde::GetLine() const
{
	using namespace ArcEntreLook;
	const ELine L = Line(Step, Time);
	if (L == ELine::Pick) return FString::Printf(TEXT("%s  %d / %d"), Words(L), Picked, PickCount);
	if (L == ELine::GoTable && bArmed) return TEXT("Ta première arme");
	return Words(L);
}
