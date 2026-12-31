#include "ArcEntremonde.h"
#include "ArcArena.h"
#include "ArcClay.h"
#include "ArcDeck.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcJeuCore.h"
#include "ArcMapCore.h"
#include "ArcModel.h"
#include "ArcSound.h"
#include "ArcTable.h"
#include "ArcTypes.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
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
#include "ProceduralMeshComponent.h"

TWeakObjectPtr<AArcEntremonde> AArcEntremonde::Active;

// pas de « using » pour tout le fichier : Unreal compile plusieurs fichiers d'un bloc, et ces noms courts gêneraient les autres
namespace ArcEntreLook
{
	using namespace ArcEntremonde;
	static TAutoConsoleVariable<int32> CVarCalm(TEXT("arc.EntremondeCalme"), 0, TEXT("1 : moins de roulis, de zoom et de flou entre la tour et le désert"));

	static TAutoConsoleVariable<float> CVarForce(TEXT("arc.EntremondeForce"), 1.35f, TEXT("Lumière de la spirale, de la rivière et du ciel entre la tour et le désert"));

	static TAutoConsoleVariable<float> CVarWhite(TEXT("arc.EntremondeBlanc"), 0.35f, TEXT("Lumière de plus sur la page blanche de l'entremonde ; 0 : comme le reste du jeu"));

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
	return E && E->Step == EStep::Aspire && Body(E->Step, E->Time).Off.Z > 5.f;
}
float AArcEntremonde::FloatAlpha(const UWorld* W) { using namespace ArcEntremonde; const AArcEntremonde* E = Get(W); return E ? Floating(E->Step, E->Time) : 0.f; }
float AArcEntremonde::RaiseAlpha(const UWorld* W) { using namespace ArcEntremonde; const AArcEntremonde* E = Get(W); return E ? Raised(E->Step, E->Time) : 0.f; }
bool AArcEntremonde::IsBlissful(const UWorld* W)
{
	using namespace ArcEntreLook;
	const AArcEntremonde* E = Get(W);
	return E && (Floating(E->Step, E->Time) > 0.1f || Body(E->Step, E->Time).Lying > 0.3f);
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
	for (const TCHAR* Name : { TEXT("neutre"), TEXT("entre_ile"), TEXT("entre_trou"), TEXT("entre_pot") }) E->Models.Add(UArcModel::Preload(Name));
	for (const FProp& Prop : Props) E->Models.Add(UArcModel::Preload(ANSI_TO_TCHAR(Prop.Model)));
	for (int32 i = 0; i < FMath::Max3(Spiral, Dreams, Lumps); ++i)
	{
		UStaticMeshComponent* Ball = Arc::AddPart(E, E->RootComponent, TEXT("Sphere"), FVector::ZeroVector, FVector::OneVector, FRotator::ZeroRotator, FLinearColor::White, 0.f);
		Ball->SetVisibility(false);
		E->Balls.Add(Ball);
		E->BallColor.Add(FLinearColor::White);
	}
	if (const AArcGameState* G = W->GetGameState<AArcGameState>()) E->StartFloor = G->Floor;
	E->Go(From);
	E->Cover.Move(E->Step, 0.f, 0.f, false); // reprise au milieu : couvert dès la première image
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
	bSkipping = false;
	Fresh = World(Next) == EWorld::Page && Next != EStep::Rise ? 0 : 3;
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
		GM->LeaveEntremonde();
		if (!AArcArena::IsOuest()) { Finish(); return; }
	}
	const bool bFeet = Next == EStep::Aspire || Next == EStep::Waves || Next == EStep::Lift || Next == EStep::Fall;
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
	}
	if (Next == EStep::Lift) PagePaint->SetVectorParameterValue(TEXT("Centre"), FLinearColor(float(Base.X), float(Base.Y), 0.f)); // la couleur part de sous lui
	DrawWorld();
	if (Next == EStep::Rise || (Next == EStep::Gather && Picks.IsEmpty())) PlaceClay(); // les boules sont déjà là quand il ouvre les yeux
	if (Next == EStep::Table) PlaceTable();

	switch (Next)
	{
	case EStep::Aspire: if (!ArcSound::Cue2D(this, TEXT("entre_aspire"))) ArcSound::Play2D(this, EArcSfx::Wind, 1.f, 0.7f); break;
	case EStep::Waves: if (!ArcSound::Cue2D(this, TEXT("entre_vague"))) ArcSound::Play2D(this, EArcSfx::Whoosh, 0.9f, 0.45f); break;
	case EStep::Rise: if (!ArcSound::Cue2D(this, TEXT("entre_reveil"))) ArcSound::Play2D(this, EArcSfx::Drip, 0.7f); break;
	case EStep::Dream: ArcSound::Cue2D(this, TEXT("entre_souffle")); break;
	default: break;
	}
}

void AArcEntremonde::Skip()
{
	using namespace ArcEntreLook;
	if (Playable(Step) || bOver) return;
	// jamais d'un coup : le lever et l'arrivée se finissent en accéléré ; les autres se couvrent d'abord d'un voile
	bSkipping = true;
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
	// un changement de lieu coûte une image très longue : ce temps-là ne compte pas, sinon le voile s'ouvrirait d'un coup
	const bool bFresh = Fresh > 0;
	if (bFresh) --Fresh;
	const bool bRush = bSkipping && Rushed(Step);
	Time += bFresh ? FMath::Min(DeltaSeconds, 1.f / 30.f) : DeltaSeconds * (bRush ? 4.f : 1.f);
	Cover.Move(Step, Time, DeltaSeconds, bSkipping);
	if (bSkipping && !bRush && Cover.Full()) Time = FMath::Max(Time, Length(Step) - 0.001f);
	Clock += DeltaSeconds;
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
	// une note par couleur, sur celles de la musique
	if (Step == EStep::Lift) for (int32 i = 0; i < MusicColors; ++i) if (Passed(MusicFirstColor + 1.5f * i)) ArcSound::Cue2D(this, TEXT("entre_couleur"));
	if (Step == EStep::Fall && Passed(PotAt)) ArcSound::Cue2D(this, TEXT("entre_pot"));
	if (Step == EStep::Fall && Passed(LandAt))
	{
		if (!ArcSound::Cue2D(this, TEXT("entre_monde"))) ArcSound::Play2D(this, EArcSfx::Thump, 1.f);
		if (AArcGameState* G = GetWorld()->GetGameState<AArcGameState>()) G->MulticastBurst(Base + FVector(0, 0, 40), 180.f, FLinearColor(0.9f, 0.7f, 0.42f));
	}

	// ----- Ce que fait le joueur -----
	bool bNext = Length(Step) > 0.f && Time >= Length(Step);
	if (Step == EStep::Gather) { Picked = TakeClay(DeltaSeconds); bNext = Picked >= PickCount && !Picks.ContainsByPredicate([](const TObjectPtr<UStaticMeshComponent>& P) { return P && P->IsVisible(); }); } // la dernière finit d'arriver dans sa main
	if (Step == EStep::Table && !bArmed) GrowTable();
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
		Cover.Move(Step, Time, 0.f, false);
		// un autre lieu : la caméra y est dès cette image, et l'image d'avant ne laisse aucune trace. (Unreal a déjà placé la caméra avant nous : sans cela, une image montrerait
		// le nouveau décor vu de l'ancien endroit.)
		const bool bCut = Step == EStep::Waves || Step == EStep::Drift || Step == EStep::Dream || Step == EStep::Rise || Step == EStep::Fall;
		if (const APlayerController* PC = Cast<APlayerController>(Hero->GetController()); bCut && PC && PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->UpdateCamera(0.f);
			PC->PlayerCameraManager->SetGameCameraCutThisFrame();
		}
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
	if (Step == EStep::Aspire) Turn.Yaw += StartYaw;
	if (Step == EStep::Lift)
	{
		// il flotte là où il est, et se tourne vers nous
		Turn.Yaw = FMath::FixedTurn(float(Hero->GetActorRotation().Yaw), P.Yaw, 90.f * DeltaSeconds);
	}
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
	// la page doit être blanche : la courbe de film de l'image rend tout blanc gris clair, et le bord de l'image l'assombrit encore
	const bool bPage = World(Step) == EWorld::Page;
	Lens->PostProcessBlendWeight = S.Blur > 0.01f || bPage ? 1.f : 0.f;
	Lens->PostProcessSettings.bOverride_ToneCurveAmount = bPage;
	Lens->PostProcessSettings.ToneCurveAmount = 0.3f;
	Lens->PostProcessSettings.bOverride_AutoExposureBias = bPage;
	Lens->PostProcessSettings.AutoExposureBias = ArcLumiere::Exposure + CVarWhite.GetValueOnGameThread();
	Lens->PostProcessSettings.bOverride_VignetteIntensity = bPage;
	Lens->PostProcessSettings.VignetteIntensity = 0.f;
	Lens->PostProcessSettings.bOverride_MotionBlurAmount = true;
	Lens->PostProcessSettings.MotionBlurAmount = 0.6f * S.Blur;
	Lens->PostProcessSettings.bOverride_MotionBlurMax = true;
	Lens->PostProcessSettings.MotionBlurMax = 6.f;
	Lens->PostProcessSettings.bOverride_MotionBlurTargetFPS = true;
	Lens->PostProcessSettings.MotionBlurTargetFPS = 30;
	if (APlayerController* PC = Cast<APlayerController>(Hero->GetController())) if (PC->GetViewTarget() != Cam.Get())
	{
		// en haut de la tour, elle quitte la vue de jeu en glissant ; ailleurs, un voile couvre déjà l'image
		if (Step == EStep::Aspire) PC->SetViewTargetWithBlend(Cam.Get(), 1.2f, VTBlend_Cubic);
		else PC->SetViewTarget(Cam.Get());
	}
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

UMaterialInstanceDynamic* AArcEntremonde::Paint(const TCHAR* Name, const FLinearColor& Fallback)
{
	UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Arc/BD/%s.%s"), Name, Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!M) UE_LOG(LogTemp, Warning, TEXT("Entremonde : matiere absente, %s (Art/importer_bd.py)"), Name);
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(M ? M : Arc::BaseMaterial(), this);
	Arc::SetColor(MID, Fallback, 0.8f);
	return MID;
}

UProceduralMeshComponent* AArcEntremonde::AddSheet(int32 Nu, int32 Nv, TFunctionRef<FVector(float, float)> At, UMaterialInterface* Look, const FLinearColor& Color, const TFunction<FVector(float, float)>& Normal)
{
	TArray<FVector> Points, Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	TArray<FProcMeshTangent> Tangents;
	TArray<int32> Faces;
	for (int32 i = 0; i <= Nu; ++i) for (int32 j = 0; j <= Nv; ++j)
	{
		const float U = float(i) / Nu, V = float(j) / Nv, E = 0.002f;
		Points.Add(At(U, V));
		const FVector Du = At(U + E, V) - At(U - E, V), Dv = At(U, V + E) - At(U, FMath::Max(0.f, V - E));
		Normals.Add(Normal ? Normal(U, V) : FVector::CrossProduct(Du, Dv).GetSafeNormal());
		UVs.Add(FVector2D(U, V));
		Colors.Add(Color);
		Tangents.Add(FProcMeshTangent(1.f, 0.f, 0.f));
	}
	for (int32 i = 0; i < Nu; ++i) for (int32 j = 0; j < Nv; ++j)
	{
		const int32 P00 = i * (Nv + 1) + j, P01 = P00 + 1, P10 = P00 + Nv + 1, P11 = P10 + 1;
		Faces.Append({ P00, P01, P11, P00, P11, P10 });
	}
	UProceduralMeshComponent* S = NewObject<UProceduralMeshComponent>(this);
	S->SetupAttachment(RootComponent);
	S->SetMobility(EComponentMobility::Movable);
	S->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	S->SetCanEverAffectNavigation(false);
	S->SetCastShadow(false);
	S->RegisterComponent();
	S->CreateMeshSection_LinearColor(0, Points, Faces, Normals, UVs, Colors, Tangents, false, false);
	S->SetMaterial(0, Look);
	return S;
}

UInstancedStaticMeshComponent* AArcEntremonde::AddStars(USceneComponent* Parent, int32 Count, float Size, TFunctionRef<FVector(int32)> At)
{
	UInstancedStaticMeshComponent* S = NewObject<UInstancedStaticMeshComponent>(this);
	S->SetStaticMesh(Arc::Shape(TEXT("Sphere")));
	S->SetMobility(EComponentMobility::Movable);
	S->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	S->SetCastShadow(false);
	S->SetupAttachment(Parent);
	for (int32 i = 0; i < Count; ++i) S->AddInstance(FTransform(FQuat::Identity, At(i), FVector(Size * (0.5f + ArcEntremonde::Rnd(i + 900)) / 50.f)));
	S->RegisterComponent();
	const FLinearColor Star(1.f, 0.92f, 0.72f);
	UMaterialInstanceDynamic* MID = Paint(TEXT("M_EntreCiel"), Star);
	MID->SetVectorParameterValue(TEXT("Couleur"), Star);
	MID->SetScalarParameterValue(TEXT("Force"), 2.f);
	S->SetMaterial(0, MID);
	return S;
}

void AArcEntremonde::BuildWorld()
{
	using namespace ArcEntreLook;
	if (Sky) return;
	const FLinearColor Dark = Tone({ 21, 18, 60 });
	// un ciel, vu de l'intérieur : de nuit, puis blanc
	const auto Ball = [this](USceneComponent* Parent, float Radius, UMaterialInterface* Look)
	{
		UStaticMeshComponent* S = Arc::AddPart(this, Parent, TEXT("Sphere"), FVector::ZeroVector, FVector(Radius / 50.f), FRotator::ZeroRotator, FLinearColor::White, 0.f);
		S->SetMaterial(0, Look);
		S->SetCastShadow(false);
		return S;
	};
	SkyPaint = Paint(TEXT("M_EntreCiel"), Dark);
	Sky = Ball(RootComponent, 11500.f, SkyPaint);

	// ----- La spirale, et la nuit au bout -----
	SpiralPaint = Paint(TEXT("M_EntreSpirale"), Tone(WaveColor(3)));
	TunnelParts.Add(AddSheet(TunnelAround, TunnelAlong, [](float U, float V) { return Vec(TunnelWall(U, FMath::Clamp(V, 0.f, 1.f))) + FVector(0, 0, TunnelZ); }, SpiralPaint, FLinearColor::Transparent));
	Night = NewObject<USceneComponent>(this);
	Night->SetMobility(EComponentMobility::Movable);
	Night->SetupAttachment(RootComponent);
	Night->RegisterComponent();
	UMaterialInstanceDynamic* Deep = Paint(TEXT("M_EntreCiel"), Dark);
	Deep->SetVectorParameterValue(TEXT("Couleur"), Dark);
	Ball(Night, NightR, Deep);
	AddStars(Night, NightStars, 9.f, [](int32 I) { return Vec(NightStar(I)); });
	TunnelParts.Add(Night);

	// ----- La rivière de nuit, son galet, les étoiles -----
	RiverPaint = Paint(TEXT("M_EntreNuit"), Dark);
	static constexpr float Far = 11400.f;
	RiverParts.Add(AddSheet(24, 24, [](float U, float V) { return FVector((U * 2 - 1) * Far, (V * 2 - 1) * Far, RiverZ); }, RiverPaint, FLinearColor::Transparent));
	RiverParts.Add(AddStars(RootComponent, SkyStars, 20.f, [](int32 I) { return Vec(SkyStar(I)); }));
	Pebble = AddModel(TEXT("entre_ile"), TEXT("Cylinder"), FVector::ZeroVector, FVector::OneVector, FVector(13.f, 13.f, 1.f), FLinearColor(FColor(91, 74, 168)));
	if (!UArcModel::Mesh(TEXT("entre_ile"), TEXT("corps"))) Pebble->SetRelativeLocation(FVector(0, 0, -50.f));
	RiverParts.Add(Pebble);

	// ----- La page blanche : le sol, et le désert qui attend -----
	PagePaint = Paint(TEXT("M_EntrePage"), FLinearColor(0.905f, 0.855f, 0.76f));
	Arc::SetColor(PagePaint, FLinearColor::White, 1.6f); // clair partout, même à l'ombre
	PagePaint->SetVectorParameterValue(TEXT("Centre"), FLinearColor(Spot.X, Spot.Y, 0.f));
	PageParts.Add(AddSheet(70, 70, [](float U, float V)
	{
		// serré au milieu, large au loin
		const auto Wide = [](float K) { K = K * 2 - 1; return Far * K * (0.25f + 0.75f * K * K); };
		const float X = Wide(U), Y = Wide(V);
		return FVector(X, Y, PageGround(X, Y));
	}, PagePaint, FLinearColor(0.767f, 0.351f, 0.095f, 0.f)));
	for (const FProp& P : Props)
	{
		UStaticMesh* M = UArcModel::Mesh(ANSI_TO_TCHAR(P.Model), TEXT("corps"));
		if (!M) UE_LOG(LogTemp, Warning, TEXT("Entremonde : modele absent, %s"), ANSI_TO_TCHAR(P.Model));
		UStaticMeshComponent* S = NewObject<UStaticMeshComponent>(this);
		S->SetStaticMesh(M);
		S->SetMobility(EComponentMobility::Movable);
		S->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		S->SetGenerateOverlapEvents(false);
		S->SetCanEverAffectNavigation(false);
		S->SetCastShadow(!UArcDeck::IsFast());
		S->SetupAttachment(RootComponent);
		S->RegisterComponent();
		S->SetMaterial(0, PagePaint);
		PropMesh.Add(S);
		PropSize.Add(M ? P.Size * 50.f / FMath::Max(1.f, float(M->GetBounds().BoxExtent.GetMax())) : 1.f);
	}

	// ----- Les nuages de l'arrivée, et le pot -----
	UStaticMesh* Cloud = ArcClay::Mesh(TEXT("nuage"));
	for (int32 i = 0; i < Wisps; ++i)
	{
		UStaticMeshComponent* S = Arc::AddPart(this, RootComponent, TEXT("Sphere"), FVector::ZeroVector, FVector::OneVector, FRotator(0.f, i * 77.f, 0.f), FLinearColor(1.f, 0.93f, 0.82f), 1.f);
		if (UMaterialInterface* Clay = UArcModel::Clay(); Clay && Cloud)
		{
			S->SetStaticMesh(Cloud);
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Clay, S);
			Arc::SetColor(MID, FLinearColor(1.f, 0.93f, 0.82f), 1.f);
			S->SetMaterial(0, MID);
		}
		S->SetCastShadow(false);
		S->SetVisibility(false);
		WispMesh.Add(S);
	}
	if (UArcModel::Mesh(TEXT("entre_pot"), TEXT("corps")))
	{
		PotMesh = AddModel(TEXT("entre_pot"), TEXT("Cylinder"), FVector::ZeroVector, FVector::OneVector, FVector::OneVector, FLinearColor::White);
		PotMesh->SetVisibility(false);
	}
	// l'anneau de ciel du désert (desert_ciel, posé par ArcVilleCore.h) est ouvert en haut : en jeu on ne regarde jamais si haut, mais ici on lève les yeux vers le pot.
	// Même matière, même couleur, même lueur et même éclairage que son bord : la jointure ne se voit pas
	if (UMaterialInterface* Clay = UArcModel::Clay())
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Clay, this);
		Arc::SetColor(MID, FLinearColor::White, 0.f);
		Dome = AddSheet(144, 11, [](float U, float V)
		{
			constexpr float Rim = 17800.f * ArcMap::SkyWide, Top = 12000.f * ArcMap::SkyTall + ArcMap::SkyFoot; // l'anneau, tel que la ville le pose
			const float A = -2 * Pi * U, K = V * 11 - 1; // vu d'en dessous ; la première rangée descend un peu derrière l'anneau
			const float R = K < 0 ? Rim * (1 - 0.004f * K) : Rim * FMath::Cos(K / 10 * Pi / 2), Z = K < 0 ? Top + 500 * K : Top + 9000 * FMath::Sin(K / 10 * Pi / 2);
			return FVector(R * FMath::Cos(A), R * FMath::Sin(A), Z);
		}, MID, FLinearColor(0.032f, 0.028f, 0.102f, 0.06f), [](float U, float) { return FVector(-FMath::Cos(2 * Pi * U), FMath::Sin(2 * Pi * U), 0); });
		Dome->SetVisibility(false);
	}
}

/** Le bon décor pour ce moment, à sa lumière. */
void AArcEntremonde::DrawWorld()
{
	using namespace ArcEntreLook;
	if (!Sky) return;
	const EWorld Now = World(Step);
	const auto Show = [](USceneComponent* S, bool bShown) { if (S && S->IsVisible() != bShown) S->SetVisibility(bShown, true); };
	for (USceneComponent* S : TunnelParts) Show(S, Now == EWorld::Tunnel);
	for (USceneComponent* S : RiverParts) Show(S, Now == EWorld::River && (S != Pebble.Get() || Step != EStep::Drift)); // tant qu'il flotte, rien que la rivière
	for (USceneComponent* S : PageParts) Show(S, Now == EWorld::Page);
	Show(Dome, Step == EStep::Fall);
	Show(Sky, Now == EWorld::River || Now == EWorld::Page);

	const float Force = CVarForce.GetValueOnGameThread();
	if (Now == EWorld::Tunnel)
	{
		SpiralPaint->SetScalarParameterValue(TEXT("Temps"), Clock);
		SpiralPaint->SetScalarParameterValue(TEXT("Force"), Force);
		Night->SetRelativeLocation(Vec(NightBall(Time)));
	}
	if (Now == EWorld::River)
	{
		RiverPaint->SetScalarParameterValue(TEXT("Temps"), Clock);
		RiverPaint->SetScalarParameterValue(TEXT("Force"), Force * Light(Step));
		SkyPaint->SetVectorParameterValue(TEXT("Couleur"), Tone({ 21, 18, 60 }));
		SkyPaint->SetScalarParameterValue(TEXT("Part"), 0.f);
		SkyPaint->SetScalarParameterValue(TEXT("Force"), Force);
	}
	if (Now == EWorld::Page)
	{
		SkyPaint->SetVectorParameterValue(TEXT("Couleur"), Tone({ 251, 245, 234 }));
		SkyPaint->SetVectorParameterValue(TEXT("Couleur2"), Tone({ 124, 201, 214 }));
		SkyPaint->SetScalarParameterValue(TEXT("Part"), SkyWave(Step, Time));
		SkyPaint->SetScalarParameterValue(TEXT("Force"), Force * 1.5f); // le blanc doit rester blanc
		PagePaint->SetScalarParameterValue(TEXT("Rayon"), WaveRadius(Step, Time));
	}
	for (int32 i = 0; i < PropMesh.Num(); ++i)
	{
		const FPropPose P = Now == EWorld::Page ? PropPose(i, Step == EStep::Lift ? Time : -100.f, Clock, Step == EStep::Lift ? FVec{ float(Base.X), float(Base.Y), 0.f } : Spot) : FPropPose();
		const bool bShown = Now == EWorld::Page && P.High > 0.01f;
		Show(PropMesh[i], bShown);
		if (!bShown) continue;
		const float Big = PropSize[i];
		PropMesh[i]->SetRelativeTransform(FTransform(FRotator(P.Pitch, 90.f - Props[i].Turn, P.Roll), Vec(P.Place), FVector(Big * P.Wide, Big * P.Wide, Big * P.High)));
	}

	for (int32 i = 0; i < WispMesh.Num(); ++i)
	{
		const FCloud C = Wisp(i, Step, Time);
		Show(WispMesh[i], C.R.X > 1.f);
		if (C.R.X > 1.f)
		{
			WispMesh[i]->SetWorldLocation(Base + Vec(C.P));
			WispMesh[i]->SetWorldScale3D(Vec(C.R) / 50.f);
		}
	}
	if (PotMesh)
	{
		const FPot P = Pot(Step, Time);
		Show(PotMesh, P.bShown);
		if (P.bShown) PotMesh->SetWorldLocationAndRotation(Base + Vec(P.Place), FRotator(0.f, 90.f + P.Turn, 0.f));
	}
}

void AArcEntremonde::ShowBall(int32 I, const ArcEntremonde::FBall& B, const FLinearColor& Color, const FVector& From)
{
	using namespace ArcEntreLook;
	UStaticMeshComponent* S = Balls.IsValidIndex(I) ? Balls[I].Get() : nullptr;
	if (!S) return;
	const bool bShown = B.R > 0.5f;
	if (S->IsVisible() != bShown) S->SetVisibility(bShown);
	if (!bShown) return;
	S->SetWorldLocationAndRotation(From + Vec(B.P), FRotator::ZeroRotator);
	S->SetWorldScale3D(FVector(B.R / 50.f));
	if (BallColor[I] != Color)
	{
		BallColor[I] = Color;
		Arc::SetColor(Cast<UMaterialInstanceDynamic>(S->GetMaterial(0)), Color, Color.A);
	}
}

void AArcEntremonde::Draw(float)
{
	using namespace ArcEntreLook;
	DrawWorld();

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
			const FQuat Facing = FQuat::FindBetweenNormals(FVector::UpVector, Vec(MouthAxis).GetSafeNormal());
			Mouth->SetWorldLocationAndRotation(Base + Vec(M.Place), Facing * FRotator(0.f, M.Turn, 0.f).Quaternion());
			Mouth->SetWorldScale3D(FVector(M.Scale));
			Clouds->SetWorldLocationAndRotation(Base + Vec(M.Place), Facing);
			if (Time < 0.7f) Arc::SetColor(Cast<UMaterialInstanceDynamic>(Clouds->GetMaterial(0)), FLinearColor(0.42f, 0.4f, 0.6f), 0.6f);
		}
	}

	// ----- Les boules : aspirées, à la dérive, bulles de lumière, figures du rêve, ou gouttes de couleur -----
	const FVec Eye = Step == EStep::Aspire ? View(Step, Time, false).Eye : FVec();
	const bool bNight = World(Step) == EWorld::River && Step != EStep::Dream;
	for (int32 i = 0; i < Balls.Num(); ++i)
	{
		FBall B;
		FLinearColor C = FLinearColor::White;
		if (Step == EStep::Aspire && i < Spiral) { B = Sucked(i, Time, Eye); C = Tone(WaveColor(B.Color)); C.A = 0.f; }
		else if (Step == EStep::Waves && i < Lumps) { B = Lump(i, Clock); C = Tone(WaveColor(B.Color)); C.A = 0.6f; }
		else if (Step == EStep::Dream && i < Dreams) { B = Dream(i, Time); C = Tone(ClayColor(B.Color)); C.A = 0.3f; }
		else if (Step == EStep::Lift && i < Drops) { B = Drop(i, Time); C = Tone(i == 0 ? ClayColor(1) : WaveColor(B.Color)); C.A = 0.6f; }
		else if (bNight && i < Lumps) { B = Bubble(i, Clock); C = Tone(BubbleColor(i)); C.A = 1.5f; }
		// les bulles restent au-dessus de la rivière, où qu'il soit
		ShowBall(i, B, C, bNight || Step == EStep::Waves ? FVector::ZeroVector : Base);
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
