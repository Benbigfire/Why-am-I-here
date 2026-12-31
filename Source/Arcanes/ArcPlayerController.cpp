#include "ArcPlayerController.h"
#include "ArcConfort.h"
#include "ArcCine.h"
#include "ArcSkill.h"
#include "ArcEmpreinte.h"
#include "ArcHero.h"
#include "ArcRelics.h"
#include "ArcArena.h"
#include "ArcMapCore.h"
#include "ArcHUD.h"
#include "ArcCouch.h"
#include "ArcGameMode.h"
#include "ArcFx.h"
#include "ArcGalerie.h"
#include "ArcEntremonde.h"
#include "ArcIntro.h"
#include "ArcMenu.h"
#include "ArcParole.h"
#include "ArcPate.h"
#include "ArcTable.h"
#include "ArcTelephone.h"
#include "ArcVoie.h"
#include "ArcAimRange.h"
#include "ArcShowroom.h"
#include "ArcDemo.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/IConsoleManager.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Framework/Application/SlateApplication.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "InputCoreTypes.h"

static TAutoConsoleVariable<int32> CVarArcAutoAim(TEXT("arc.AutoAim"), 1,
	TEXT("Manette : 1 = le héros vise tout seul l'ennemi le plus pertinent, 0 = on vise avec les sticks."));

AArcPlayerController::AArcPlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Crosshairs;
	bEnableClickEvents = false;
}

void AArcPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (IsLocalController())
	{
		UArcCouch* Couch = UArcCouch::Get(this);
		if (const UArcMenu* Options = UArcMenu::Get(this)) bAutoCast = Options->WantsAutoCast();
		if (Couch) Couch->EnsureCamera();
		// un joueur ajouté en cours de partie passe ici avant de recevoir son joueur local : nul veut dire « pas le premier »
		if (Couch && Couch->IsActive() && GetLocalPlayer() != GetGameInstance()->GetFirstGamePlayer())
		{
			bGamepadAim = true;
			bShowMouseCursor = false; // joueur à la manette : la souris et le banc d'essai restent au premier joueur
			return;
		}
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::LockInFullscreen);
		SetInputMode(Mode);
		// « Why Am I Here » : on se réveille sans savoir comment on est arrivé là
		// (le menu principal, quand il s'ouvre, lance la cinématique lui-même)
		UArcMenu* Menu = UArcMenu::Get(this);
		if (!Menu || !Menu->OpenAtStart(this)) AArcIntro::Start(this, false);
#if !UE_BUILD_SHIPPING
		if (HasAuthority() && FParse::Param(FCommandLine::Get(), TEXT("ArcBanc")))
		{
			if (AArcAimRange* Range = GetWorld()->SpawnActor<AArcAimRange>()) Range->PC = this;
		}
		if (HasAuthority() && FParse::Param(FCommandLine::Get(), TEXT("ArcVitrine")))
		{
			if (AArcShowroom* Room = GetWorld()->SpawnActor<AArcShowroom>()) Room->PC = this;
		}
		const bool bDemoAth = FParse::Param(FCommandLine::Get(), TEXT("ArcDemoAth"));
		if (HasAuthority() && (bDemoAth || FParse::Param(FCommandLine::Get(), TEXT("ArcDemo"))))
		{
			if (AArcDemo* Demo = GetWorld()->SpawnActor<AArcDemo>()) { Demo->PC = this; Demo->bAth = bDemoAth; }
		}
#endif
	}
}

bool AArcPlayerController::InIntro() const
{
	return AArcIntro::IsPlaying(GetWorld()) || AArcCine::IsPlaying(GetWorld()) || AArcEntremonde::IsWatching(GetWorld()) || UArcMenu::IsOpen(this) || UArcTable::IsOpen(this) || UArcTelephone::IsOpen(this);
}

void AArcPlayerController::OnSkip()
{
	if (AArcIntro* I = AArcIntro::Get(GetWorld())) I->Skip();
	else if (AArcCine* C = AArcCine::Get(GetWorld()); C && !UArcMenu::IsOpen(this)) C->Press(this);
	else if (AArcEntremonde::IsWatching(GetWorld()) && !UArcMenu::IsOpen(this)) AArcEntremonde::Get(GetWorld())->Skip();
}

void AArcPlayerController::ServerSkipScene_Implementation()
{
	if (AArcCine* C = AArcCine::Get(GetWorld())) C->Vote(this);
}

void AArcPlayerController::OnPause()
{
	if (AArcIntro::Get(GetWorld()) || ((AArcCine::IsPlaying(GetWorld()) || AArcEntremonde::IsWatching(GetWorld())) && !UArcMenu::IsOpen(this))) OnSkip();
	else if (!UArcMenu::IsOpen(this) && (CloseSheet() || StopTalk())) return; // Échap ferme d'abord ce qu'on lit
	else if (UArcMenu* Menu = UArcMenu::Get(this)) Menu->OpenPause();
}

void AArcPlayerController::ToggleStopMotion()
{
	IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("arc.StopMotion"));
	if (!V) return;
	const bool bOn = V->GetInt() == 0;
	V->Set(bOn ? 1 : 0, ECVF_SetByConsole);
	AArcHero* H = GetHero();
	AArcHUD* HUD = GetSharedHUD();
	if (H && HUD) HUD->AddWorldText(H->GetActorLocation() + FVector(0, 0, 160), bOn ? TEXT("Stop motion activé") : TEXT("Stop motion désactivé"), FLinearColor(1.f, 0.85f, 0.4f), true);
}

void AArcPlayerController::ToggleMap()
{
	if (IsMyTreeOpen())
	{
		NotePad();
		if (WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down)) GetSharedHUD()->MoveTree(0, -1);
		return;
	}
	if (AArcHUD* HUD = GetSharedHUD(); HUD && !InIntro()) HUD->ToggleMap(GetHero());
}

AArcHUD* AArcPlayerController::GetSharedHUD() const
{
	const UArcCouch* Couch = UArcCouch::Get(this);
	if (Couch && Couch->IsActive() && !Couch->IsSplit())
	{
		const TArray<AArcPlayerController*> PCs = Couch->Controllers();
		if (PCs.Num() > 0) return Cast<AArcHUD>(PCs[0]->GetHUD());
	}
	return Cast<AArcHUD>(GetHUD());
}

AArcHero* AArcPlayerController::GetHero() const
{
	return Cast<AArcHero>(GetPawn());
}

UInputAction* AArcPlayerController::MakeAction(const TCHAR* Name, bool bAxis2D, bool bAxis1D)
{
	UInputAction* A = NewObject<UInputAction>(this, FName(Name));
	A->ValueType = bAxis2D ? EInputActionValueType::Axis2D : (bAxis1D ? EInputActionValueType::Axis1D : EInputActionValueType::Boolean);
	Actions.Add(A);
	return A;
}

void AArcPlayerController::MapKey(UInputAction* A, const FKey& K, bool bDeadZone)
{
	FEnhancedActionKeyMapping& M = Context->MapKey(A, K);
	if (bDeadZone)
	{
		UInputModifierDeadZone* DZ = NewObject<UInputModifierDeadZone>(this);
		DZ->LowerThreshold = 0.2f;
		M.Modifiers.Add(DZ);
	}
}

void AArcPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	Context = NewObject<UInputMappingContext>(this, TEXT("ArcContext"));

	UInputAction* Move = MakeAction(TEXT("Deplacer"));
	UInputAction* Attack = MakeAction(TEXT("Attaque"));
	UInputAction* PadAttack = MakeAction(TEXT("AttaqueManette"));
	UInputAction* PadL = MakeAction(TEXT("CroixGauche"));
	UInputAction* PadR = MakeAction(TEXT("CroixDroite"));
	UInputAction* PadU = MakeAction(TEXT("CroixHaut"));
	UInputAction* S1 = MakeAction(TEXT("SortQ"));
	UInputAction* S2 = MakeAction(TEXT("SortW"));
	UInputAction* S3 = MakeAction(TEXT("SortE"));
	UInputAction* S5 = MakeAction(TEXT("Relique"));
	UInputAction* Guard = MakeAction(TEXT("Parade"));
	UInputAction* PadGuard = MakeAction(TEXT("ParadeManette"));
	UInputAction* Dodge = MakeAction(TEXT("Roulade"));
	UInputAction* P1 = MakeAction(TEXT("Choix1"));
	UInputAction* P2 = MakeAction(TEXT("Choix2"));
	UInputAction* P3 = MakeAction(TEXT("Choix3"));
	UInputAction* P4 = MakeAction(TEXT("Choix4"));
	UInputAction* P5 = MakeAction(TEXT("Choix5"));
	UInputAction* P6 = MakeAction(TEXT("Choix6"));
	UInputAction* StickMove = MakeAction(TEXT("StickDeplacer"), true);
	UInputAction* StickAim = MakeAction(TEXT("StickViser"), true);
	UInputAction* ZoomA = MakeAction(TEXT("Zoom"), false, true);
	UInputAction* Dbg = MakeAction(TEXT("Debug"));
	UInputAction* DGod = MakeAction(TEXT("DbgDieu"));
	UInputAction* DMon = MakeAction(TEXT("DbgMonstre"));
	UInputAction* DLvl = MakeAction(TEXT("DbgNiveau"));
	UInputAction* DRound = MakeAction(TEXT("DbgManche"));
	UInputAction* DItem = MakeAction(TEXT("DbgObjet"));
	UInputAction* DOcto = MakeAction(TEXT("DbgPieuvre"));
	UInputAction* DDrag = MakeAction(TEXT("DbgDragon"));
	UInputAction* DMica = MakeAction(TEXT("DbgMicacael"));
	UInputAction* DFloor = MakeAction(TEXT("DbgEtage"));
	UInputAction* Skip = MakeAction(TEXT("Passer"));
	UInputAction* PauseA = MakeAction(TEXT("Pause"));
	UInputAction* MapA = MakeAction(TEXT("Carte"));
	UInputAction* SheetA = MakeAction(TEXT("Fiche"));
	UInputAction* StopM = MakeAction(TEXT("StopMotion"));
	UInputAction* CouchA = MakeAction(TEXT("CouchCoop"));
	UInputAction* BagA = MakeAction(TEXT("Sac"));
	UInputAction* TreeA = MakeAction(TEXT("Arbre"));
	UInputAction* PowerA = MakeAction(TEXT("GrandPouvoir"));

	UInputAction* KeyMove = MakeAction(TEXT("TouchesDeplacer"), true);
	Keyed = { Move, KeyMove, S1, S2, S3, S5, Guard };
	MapKeyboard();
	MapKey(Attack, EKeys::LeftMouseButton);
	MapKey(PadAttack, EKeys::Gamepad_RightTrigger); MapKey(PadAttack, EKeys::Gamepad_RightShoulder);
	MapKey(PadGuard, EKeys::Gamepad_LeftTrigger);
	MapKey(Dodge, EKeys::SpaceBar); MapKey(Dodge, EKeys::Gamepad_FaceButton_Bottom);
	MapKey(P1, EKeys::One);
	MapKey(P2, EKeys::Two);
	MapKey(P3, EKeys::Three);
	// à la manette : stick ou croix pour changer de carte, A pour la prendre
	MapKey(PadL, EKeys::Gamepad_DPad_Left);
	MapKey(PadR, EKeys::Gamepad_DPad_Right);
	MapKey(PadU, EKeys::Gamepad_DPad_Up);
	// le jeu est en pause pendant le choix d'une capacité
	for (UInputAction* A : { P1, P2, P3, P4, P5, P6, Attack, PadAttack, Guard, PadGuard, PadL, PadR, Dodge, StickMove, S3 }) A->bTriggerWhenPaused = true;
	MapKey(P4, EKeys::Four);
	MapKey(P5, EKeys::Five);
	MapKey(P6, EKeys::Six);
	MapKey(StickMove, EKeys::Gamepad_Left2D, true);
	MapKey(StickAim, EKeys::Gamepad_Right2D, true);
	MapKey(ZoomA, EKeys::MouseWheelAxis);
	MapKey(Dbg, EKeys::F2);
	Dbg->bTriggerWhenPaused = true; // aussi pendant le choix des cartes
	MapKey(DGod, EKeys::F3);
	MapKey(DMon, EKeys::F4);
	MapKey(DLvl, EKeys::F5);
	MapKey(DRound, EKeys::F6);
	MapKey(DItem, EKeys::F7);
	MapKey(DOcto, EKeys::F8);
	MapKey(DDrag, EKeys::F9);
	MapKey(DMica, EKeys::F12);
	MapKey(DFloor, EKeys::F10);
	MapKey(StopM, EKeys::P);
	MapKey(CouchA, EKeys::J); MapKey(CouchA, EKeys::Gamepad_Special_Left);
	CouchA->bTriggerWhenPaused = true; // une manette éteinte pendant son choix de carte bloquerait tout le monde
	MapKey(BagA, EKeys::I);
	MapKey(TreeA, EKeys::K); // à la manette : croix haut, dans la fiche
	TreeA->bTriggerWhenPaused = true;
	MapKey(PowerA, EKeys::V); MapKey(PowerA, EKeys::Gamepad_RightThumbstick);
	UInputAction* TableA = MakeAction(TEXT("Table"));
	MapKey(TableA, EKeys::T); // à la manette : le sac, ou un établi
	UInputAction* PhoneA = MakeAction(TEXT("Telephone"));
	MapKey(PhoneA, EKeys::O); MapKey(PhoneA, EKeys::Gamepad_RightThumbstick);
	for (UInputAction* A : { BagA, PadU, MapA }) A->bTriggerWhenPaused = true; // le jeu est en pause quand il est ouvert
	MapKey(Skip, EKeys::Enter);
	MapKey(PauseA, EKeys::Escape); MapKey(PauseA, EKeys::Gamepad_Special_Right);
	PauseA->bTriggerWhenPaused = true; // aussi pendant le choix des cartes
	MapKey(SheetA, EKeys::C); MapKey(SheetA, EKeys::Right);
	SheetA->bTriggerWhenPaused = true; // lire sa fiche pendant qu'un autre choisit
	MapKey(MapA, EKeys::M); MapKey(MapA, EKeys::Tab); MapKey(MapA, EKeys::Gamepad_DPad_Down);

	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Sub = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Sub->AddMappingContext(Context, 0);
		}
	}

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EIC) return;
	EIC->BindAction(Move, ETriggerEvent::Started, this, &AArcPlayerController::OnMoveStarted);
	EIC->BindAction(Move, ETriggerEvent::Triggered, this, &AArcPlayerController::OnMoveHeld);
	EIC->BindAction(Attack, ETriggerEvent::Started, this, &AArcPlayerController::OnAttackStart);
	EIC->BindAction(Attack, ETriggerEvent::Completed, this, &AArcPlayerController::OnAttackStop);
	EIC->BindAction(PadAttack, ETriggerEvent::Started, this, &AArcPlayerController::OnPadAttackStart);
	EIC->BindAction(PadAttack, ETriggerEvent::Completed, this, &AArcPlayerController::OnAttackStop);
	EIC->BindAction(PadL, ETriggerEvent::Started, this, &AArcPlayerController::OnPadLeft);
	EIC->BindAction(PadR, ETriggerEvent::Started, this, &AArcPlayerController::OnPadRight);
	EIC->BindAction(PadU, ETriggerEvent::Started, this, &AArcPlayerController::OnPadUp);
	EIC->BindAction(S1, ETriggerEvent::Started, this, &AArcPlayerController::OnQ);
	EIC->BindAction(S2, ETriggerEvent::Started, this, &AArcPlayerController::OnW);
	EIC->BindAction(S3, ETriggerEvent::Started, this, &AArcPlayerController::OnE);
	EIC->BindAction(S5, ETriggerEvent::Started, this, &AArcPlayerController::OnRelic);
	for (ETriggerEvent End : { ETriggerEvent::Completed, ETriggerEvent::Canceled })
	{
		EIC->BindAction(Guard, End, this, &AArcPlayerController::OnGuardStop);
		EIC->BindAction(PadGuard, End, this, &AArcPlayerController::OnGuardStop);
	}
	EIC->BindAction(Guard, ETriggerEvent::Started, this, &AArcPlayerController::OnGuardStart);
	EIC->BindAction(PadGuard, ETriggerEvent::Started, this, &AArcPlayerController::OnPadGuardStart);
	EIC->BindAction(Dodge, ETriggerEvent::Started, this, &AArcPlayerController::OnDodge);
	EIC->BindAction(Dodge, ETriggerEvent::Completed, this, &AArcPlayerController::OnDodgeStop);
	EIC->BindAction(P1, ETriggerEvent::Started, this, &AArcPlayerController::OnPick1);
	EIC->BindAction(P2, ETriggerEvent::Started, this, &AArcPlayerController::OnPick2);
	EIC->BindAction(P3, ETriggerEvent::Started, this, &AArcPlayerController::OnPick3);
	EIC->BindAction(P4, ETriggerEvent::Started, this, &AArcPlayerController::OnPick4);
	EIC->BindAction(P5, ETriggerEvent::Started, this, &AArcPlayerController::OnPick5);
	EIC->BindAction(P6, ETriggerEvent::Started, this, &AArcPlayerController::OnPick6);
	EIC->BindAction(StickMove, ETriggerEvent::Triggered, this, &AArcPlayerController::OnStickMove);
	EIC->BindAction(StickMove, ETriggerEvent::Completed, this, &AArcPlayerController::OnStickMoveStop);
	EIC->BindAction(KeyMove, ETriggerEvent::Triggered, this, &AArcPlayerController::OnKeyMove);
	EIC->BindAction(KeyMove, ETriggerEvent::Completed, this, &AArcPlayerController::OnKeyMoveStop);
	EIC->BindAction(StickAim, ETriggerEvent::Triggered, this, &AArcPlayerController::OnStickAim);
	EIC->BindAction(ZoomA, ETriggerEvent::Triggered, this, &AArcPlayerController::OnZoom);
	EIC->BindAction(Dbg, ETriggerEvent::Started, this, &AArcPlayerController::ToggleDebug);
	EIC->BindAction(DGod, ETriggerEvent::Started, this, &AArcPlayerController::OnDbgGod);
	EIC->BindAction(DMon, ETriggerEvent::Started, this, &AArcPlayerController::OnDbgMonster);
	EIC->BindAction(DLvl, ETriggerEvent::Started, this, &AArcPlayerController::OnDbgLevel);
	EIC->BindAction(DRound, ETriggerEvent::Started, this, &AArcPlayerController::OnDbgRound);
	EIC->BindAction(DItem, ETriggerEvent::Started, this, &AArcPlayerController::OnDbgItem);
	EIC->BindAction(DOcto, ETriggerEvent::Started, this, &AArcPlayerController::OnDbgOcto);
	EIC->BindAction(DDrag, ETriggerEvent::Started, this, &AArcPlayerController::OnDbgDragon);
	EIC->BindAction(DMica, ETriggerEvent::Started, this, &AArcPlayerController::OnDbgMica);
	EIC->BindAction(DFloor, ETriggerEvent::Started, this, &AArcPlayerController::OnDbgFloor);
	EIC->BindAction(Skip, ETriggerEvent::Started, this, &AArcPlayerController::OnSkip);
	EIC->BindAction(PauseA, ETriggerEvent::Started, this, &AArcPlayerController::OnPause);
	EIC->BindAction(StopM, ETriggerEvent::Started, this, &AArcPlayerController::ToggleStopMotion);
	EIC->BindAction(CouchA, ETriggerEvent::Started, this, &AArcPlayerController::OnCouch);
	EIC->BindAction(BagA, ETriggerEvent::Started, this, &AArcPlayerController::OnBag);
	EIC->BindAction(TreeA, ETriggerEvent::Started, this, &AArcPlayerController::OnTree);
	EIC->BindAction(PowerA, ETriggerEvent::Started, this, &AArcPlayerController::OnPower);
	EIC->BindAction(TableA, ETriggerEvent::Started, this, &AArcPlayerController::OnTable);
	EIC->BindAction(PhoneA, ETriggerEvent::Started, this, &AArcPlayerController::OnPhone);
	EIC->BindAction(SheetA, ETriggerEvent::Started, this, &AArcPlayerController::OnSheet);
	EIC->BindAction(MapA, ETriggerEvent::Started, this, &AArcPlayerController::ToggleMap);
}

void AArcPlayerController::MapKeyboard()
{
	if (!Context || Keyed.Num() < 7) return;
	for (UInputAction* A : Keyed) Context->UnmapAllKeysFromAction(A);
	UInputAction *Move = Keyed[0], *KeyMove = Keyed[1], *S1 = Keyed[2], *S2 = Keyed[3], *S3 = Keyed[4], *S5 = Keyed[5], *Guard = Keyed[6];
	const int32 Keys = ArcConfort::Now().Keys;
	// les noms affichés à l'écran sont dans ArcConfort::KeyOf : changer les deux ensemble
	if (Keys == ArcConfort::Mouse)
	{
		MapKey(Move, EKeys::RightMouseButton);
		// Q W E (et A Z pour les claviers AZERTY)
		MapKey(S1, EKeys::Q); MapKey(S1, EKeys::A);
		MapKey(S2, EKeys::W); MapKey(S2, EKeys::Z);
		MapKey(S3, EKeys::E);
		MapKey(S5, EKeys::D); MapKey(S5, EKeys::F);
		MapKey(Guard, EKeys::S);
	}
	else
	{
		const bool bFrench = Keys == ArcConfort::Zqsd;
		const auto Way = [this, KeyMove](const FKey& K, bool bUp, bool bBack)
		{
			FEnhancedActionKeyMapping& M = Context->MapKey(KeyMove, K);
			if (bUp) M.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(this)); // la touche pousse vers le haut de l'image
			if (bBack) M.Modifiers.Add(NewObject<UInputModifierNegate>(this));
		};
		Way(bFrench ? EKeys::Z : EKeys::W, true, false);
		Way(EKeys::S, true, true);
		Way(bFrench ? EKeys::Q : EKeys::A, false, true);
		Way(EKeys::D, false, false);
		MapKey(S1, bFrench ? EKeys::A : EKeys::Q);
		MapKey(S2, EKeys::E);
		MapKey(S3, EKeys::R);
		MapKey(S5, EKeys::F);
		MapKey(Guard, EKeys::RightMouseButton);
	}
	MapKey(S1, EKeys::Gamepad_FaceButton_Left);
	MapKey(S2, EKeys::Gamepad_FaceButton_Top);
	MapKey(S3, EKeys::Gamepad_FaceButton_Right);
	MapKey(S5, EKeys::Gamepad_LeftShoulder);
	MapKey(Guard, EKeys::MiddleMouseButton); MapKey(Guard, EKeys::ThumbMouseButton);
	if (AArcHero* H = GetHero()) H->SetStickMove(FVector2D::ZeroVector);
	const ULocalPlayer* LP = GetLocalPlayer();
	if (UEnhancedInputLocalPlayerSubsystem* Sub = LP ? LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr) Sub->RequestRebuildControlMappings();
}

void AArcPlayerController::OnKeyMove(const FInputActionValue& V)
{
	LastMouse = FMath::Max(double(GetWorld()->GetTimeSeconds()), LastPad + 0.001); // c'est le clavier qui sert, même souris immobile
	if (InIntro() || GetWorld()->IsPaused()) return;
	if (AArcHero* H = GetHero()) H->SetStickMove(FArcRoomView::StickToWorld(V.Get<FVector2D>().GetClampedToMaxSize(1.f)));
}

void AArcPlayerController::OnKeyMoveStop(const FInputActionValue& V)
{
	if (AArcHero* H = GetHero()) H->SetStickMove(FVector2D::ZeroVector);
}

bool AArcPlayerController::CursorGround(FVector& Out) const
{
	FVector Origin, Dir;
	if (!DeprojectMousePositionToWorld(Origin, Dir)) return false;
	FHitResult Hit;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(ArcCursor), false, GetPawn());
	FCollisionObjectQueryParams O(ECC_WorldStatic);
	if (GetWorld()->LineTraceSingleByObjectType(Hit, Origin, Origin + Dir * 30000.f, O, Q))
	{
		// Seulement ce qui est dans sa salle : devant le bord, le rayon tombe sur une salle voisine qu'on ne voit pas, ou dessous.
		const int32 Room = GetPawn() ? AArcArena::RoomAt(GetPawn()->GetActorLocation()) : -1;
		const float Slack = AArcArena::IsInside(Hit.ImpactPoint) ? 45.f : 3.f; // l'eau est 32 cm plus bas que le sol
		if (Room < 0 || (AArcArena::RoomAt(Hit.ImpactPoint) == Room && Hit.ImpactPoint.Z > AArcArena::Plan().LevelAt(Hit.ImpactPoint.X, Hit.ImpactPoint.Y) - Slack))
		{
			Out = Hit.ImpactPoint;
			return true;
		}
	}
	// sinon, plan horizontal aux pieds du héros
	const float PlaneZ = GetPawn() ? AArcArena::FloorHeight(GetPawn()->GetActorLocation()) : 0.f;
	const float T = FMath::Abs(Dir.Z) < 1e-3f ? -1.f : float((PlaneZ - Origin.Z) / Dir.Z);
	if (T <= 0.f)
	{
		// dans la rue du village on voit le ciel : là-haut, la souris vise droit devant, vers l'horizon
		if ((!AArcArena::IsVillage() && !AArcArena::IsOuest()) || !GetPawn()) return false;
		const FVector Me = GetPawn()->GetActorLocation();
		Out = FVector(Me.X, Me.Y, PlaneZ) + Dir.GetSafeNormal2D() * 3000.f;
		return true;
	}
	Out = Origin + Dir * T;
	return true;
}

void AArcPlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// PlayerTick ne passe pas en pause, et le mode de jeu, qui bat quatre fois par seconde, s'arrête avec elle : la limite de 45 s ne finirait jamais
	if (AArcGameMode* GM = IsLocalController() && GetWorld()->IsPaused() ? GetWorld()->GetAuthGameMode<AArcGameMode>() : nullptr) GM->UpdateChoicePause();
}

void AArcPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	AArcHero* H = GetHero();
	if (!H) return;

	const double T = GetWorld()->GetTimeSeconds();
	if (H->bBotAim) return; // banc d'essai : la visée est simulée
	float MX = 0.f, MY = 0.f;
	GetInputMouseDelta(MX, MY);
	if (FMath::Abs(MX) + FMath::Abs(MY) > 0.01f) LastMouse = T;
	const UArcCouch* Couch = UArcCouch::Get(this);
	// rien n'a encore servi (Steam Deck, canapé) : une manette branchée suffit pour afficher ses boutons
	const bool bPadFirst = LastPad == LastMouse && FSlateApplication::IsInitialized() && FSlateApplication::Get().IsGamepadAttached();
	bGamepadAim = LastPad > LastMouse || bPadFirst || (Couch && Couch->IsPadOnly(GetLocalPlayer())); // le dernier appareil utilisé décide
	const bool bStickAim = !AimStick.IsNearlyZero(0.2f) && T - LastStickAim <= 0.2;
	// sorts automatiques : le héros s'occupe de tout, le stick droit ne l'interrompt pas
	H->SetPadAssist(bGamepadAim && CVarArcAutoAim.GetValueOnGameThread() != 0 && (bAutoCast || !bStickAim), bAutoCast);
	if (H->IsAutoAiming())
	{
		H->TickAutoAim();
	}
	else if (bGamepadAim)
	{
		// Le stick droit vise dans sa direction, déjà ramenée au monde (X : +Y, Y : +X).
		FVector2D S = AimStick;
		if (!bStickAim)
		{
			const FVector F = H->GetActorForwardVector();
			S = FVector2D(F.Y, F.X);
		}
		const FVector D = FVector(S.Y, S.X, 0).GetSafeNormal();
		H->SetAim(H->GetActorLocation() + D * 900.f - FVector(0, 0, 90));
	}
	else
	{
		FVector P;
		if (CursorGround(P))
		{
			FVector O, D;
			if (DeprojectMousePositionToWorld(O, D)) H->SetAimRay(P, O, D);
			else H->SetAim(P);
		}
	}
}

void AArcPlayerController::OnMoveStarted(const FInputActionValue& V)
{
	if (InIntro()) return;
	FVector P;
	if (CursorGround(P))
	{
		AArcFx::Ring(GetWorld(), P + FVector(0, 0, 4), 60.f, FLinearColor(0.4f, 1.f, 0.5f), 0.35f);
	}
	OnMoveHeld(V);
}

void AArcPlayerController::OnMoveHeld(const FInputActionValue& V)
{
	AArcHero* H = GetHero();
	FVector P;
	if (H && !InIntro() && CursorGround(P)) H->SetMoveTarget(P);
}

void AArcPlayerController::OnAttackStart(const FInputActionValue& V)
{
	if (InIntro()) return;
	AArcHUD* HUD = GetSharedHUD();
	if (HUD && HUD->IsMenuOpen())
	{
		if (bGamepadAim)
		{
			// la souris reprend la main : ce clic la réveille, le suivant choisit la carte sous elle
			const UArcCouch* Couch = UArcCouch::Get(this);
			if (!Couch || !Couch->IsPadOnly(GetLocalPlayer()))
			{
				bGamepadAim = false;
				LastMouse = FMath::Max(double(GetWorld()->GetTimeSeconds()), LastPad + 0.001);
			}
			return;
		}
		const int32 Card = HUD->MenuIsFor(GetHero()) ? HUD->HoveredCard() : INDEX_NONE;
		if (Card != INDEX_NONE) Pick(Card);
		return;
	}
	if (AArcHero* H = GetHero()) H->SetAttackHeld(!ArcConfort::Now().bToggle || !H->IsAttackHeld());
}

void AArcPlayerController::OnAttackStop(const FInputActionValue& V)
{
	if (ArcConfort::Now().bToggle) return; // un appui commence, le suivant arrête
	if (AArcHero* H = GetHero()) H->SetAttackHeld(false);
}

void AArcPlayerController::OnPadAttackStart(const FInputActionValue& V)
{
	if (InIntro() || IsMyMenuOpen()) return; // on attaquait encore quand les cartes sont arrivées : ça ne choisit rien
	if (AArcHero* H = GetHero()) H->SetAttackHeld(!ArcConfort::Now().bToggle || !H->IsAttackHeld());
}

void AArcPlayerController::OnGuardStart(const FInputActionValue& V)
{
	if (InIntro() || IsMyMenuOpen() || GetWorld()->IsPaused()) return;
	if (AArcHero* H = GetHero()) ArcSkill::Press(*H);
}

void AArcPlayerController::OnGuardStop(const FInputActionValue& V)
{
	if (AArcHero* H = GetHero()) ArcSkill::Release(*H);
}

void AArcPlayerController::OnPadGuardStart(const FInputActionValue& V)
{
	const AArcHero* H = GetHero();
	if (!H || GetWorld()->IsPaused()) return;
	NotePad();
	if (ArcSkill::Has(*H)) OnGuardStart(V);
	else OnRelic();
}

void AArcPlayerController::OnRelic()
{
	AArcHero* H = GetHero();
	if (H && !InIntro() && !GetWorld()->IsPaused() && (H->KickDynamite() || H->PullTrainLever() || H->UseBricole())) return;
	CastSlot(4);
}

bool AArcPlayerController::IsMyMenuOpen() const
{
	const AArcHUD* HUD = GetSharedHUD();
	return HUD && HUD->IsMenuOpen() && HUD->MenuIsFor(GetHero());
}

void AArcPlayerController::MovePadCard(int32 Step)
{
	if (InIntro() || !IsMyMenuOpen()) return;
	NotePad();
	if (IsMyTreeOpen()) { GetSharedHUD()->MoveTree(Step, 0); return; }
	const int32 N = GetSharedHUD()->NumCards();
	if (N <= 0) return;
	const AArcHUD* HUD = GetSharedHUD();
	int32 At = FMath::Clamp(PadCard, 0, N - 1);
	for (int32 i = 0; i < N; ++i)
	{
		At = (At + Step + N) % N;
		if (!HUD->CardTakenBy(At)) break; // on saute les héros déjà pris
	}
	PadCard = At;
}

void AArcPlayerController::TurnSheet(int32 Step)
{
	if (InIntro() || IsMyMenuOpen() || UArcMenu::IsOpen(this)) return;
	// la fiche arrête le jeu : jamais là où elle ne serait pas dessinée
	const UArcCouch* Couch = UArcCouch::Get(this);
	if (AArcPeintreCine::Get(GetWorld()) || (Couch && Couch->IsLobbyOpen())) return;
	if (AArcHUD* HUD = GetSharedHUD()) HUD->TurnSheet(GetHero(), Step);
}

bool AArcPlayerController::ToggleBag()
{
	// comme la fiche, il arrête le jeu : jamais là où il ne serait pas dessiné
	const UArcCouch* Couch = UArcCouch::Get(this);
	if (InIntro() || IsMyMenuOpen() || UArcMenu::IsOpen(this) || AArcPeintreCine::Get(GetWorld()) || (Couch && Couch->IsLobbyOpen())) return false;
	StopTalk();
	AArcHUD* HUD = GetSharedHUD();
	return HUD && HUD->ToggleBag(GetHero());
}

void AArcPlayerController::OnTable()
{
	if (InIntro() || IsMyMenuOpen() || !AArcArena::IsOuest()) return;
	if (UArcTable* Table = UArcTable::Get(this)) Table->Open(this);
}

void AArcPlayerController::OnPhone()
{
	if (InIntro() || IsMyMenuOpen() || IsMySheetOpen()) return;
	if (WasInputKeyJustPressed(EKeys::Gamepad_RightThumbstick)) NotePad();
	StopTalk();
	if (UArcTelephone* Phone = UArcTelephone::Get(this)) Phone->Open(this);
}

void AArcPlayerController::OnBag()
{
	// ouvert au clavier : ses touches sont celles du clavier, et la pause fige ce choix
	const UArcCouch* Couch = UArcCouch::Get(this);
	if (!Couch || !Couch->IsPadOnly(GetLocalPlayer()))
	{
		bGamepadAim = false;
		LastMouse = FMath::Max(double(GetWorld()->GetTimeSeconds()), LastPad + 0.001);
	}
	ToggleBag();
}

void AArcPlayerController::OnCouch()
{
	if (InIntro()) return;
	if (WasInputKeyJustPressed(EKeys::Gamepad_Special_Left))
	{
		NotePad();
		if (ToggleBag()) return;
	}
	else CloseSheet();
	Arc_Couch();
}

void AArcPlayerController::OnSheet()
{
	// ouverte au clavier : ses touches sont celles du clavier, et la pause fige ce choix
	const UArcCouch* Couch = UArcCouch::Get(this);
	if (!Couch || !Couch->IsPadOnly(GetLocalPlayer()))
	{
		bGamepadAim = false;
		LastMouse = FMath::Max(double(GetWorld()->GetTimeSeconds()), LastPad + 0.001);
	}
	TurnSheet(1);
}

bool AArcPlayerController::IsMySheetOpen() const
{
	const AArcHUD* HUD = GetSharedHUD();
	return HUD && HUD->IsSheetOpen(GetHero());
}

bool AArcPlayerController::StopTalk()
{
	UArcParole* Talk = UArcParole::Get(this);
	return Talk && Talk->Stop();
}

bool AArcPlayerController::CloseSheet()
{
	if (IsMyTreeOpen()) { GetHero()->CloseTree(); return true; }
	if (AArcHUD* HUD = GetSharedHUD(); HUD && HUD->CloseMap(GetHero())) return true;
	if (!IsMySheetOpen()) return false;
	GetSharedHUD()->CloseSheet(GetHero());
	return true;
}

void AArcPlayerController::OnE()
{
	if (WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right) && (CloseSheet() || StopTalk())) return; // B : retour
	if (!GetWorld()->IsPaused()) CastSlot(3);
	// sur le canapé, un autre choisit son héros : ce bouton rend le mien et me redonne la main
	else if (AArcHero* H = GetHero(); H && !InIntro() && GetSharedHUD() && GetSharedHUD()->IsMenuOpen() && !IsMyMenuOpen()) H->ReleaseClass();
}

bool AArcPlayerController::IsMyTreeOpen() const
{
	const AArcHero* H = GetHero();
	return H && H->IsTreeOpen() && GetSharedHUD();
}

void AArcPlayerController::OnTree()
{
	AArcHero* H = GetHero();
	if (!H || InIntro() || UArcMenu::IsOpen(this)) return;
	if (H->IsTreeOpen()) { H->CloseTree(); return; }
	if (!H->UsesTree() || IsMyMenuOpen() || AArcPeintreCine::Get(GetWorld())) return;
	CloseSheet();
	if (!H->OpenTree())
	{
		if (AArcHUD* HUD = GetSharedHUD()) HUD->AddWorldText(H->GetActorLocation() + FVector(0, 0, 160), TEXT("Après le combat"), FLinearColor(1.f, 0.85f, 0.4f), true);
	}
}

void AArcPlayerController::OnPower()
{
	AArcHero* H = GetHero();
	// à la manette, le clic du stick droit fait les deux : le pouvoir en combat, le téléphone le reste du temps
	if (WasInputKeyJustPressed(EKeys::Gamepad_RightThumbstick) && UArcTelephone::TakesStick(this)) return;
	if (H && !InIntro() && !GetWorld()->IsPaused() && !IsMyMenuOpen()) H->GetVoie()->Unleash();
}

void AArcPlayerController::PickKey(int32 Index)
{
	if (IsMyTreeOpen() && GetHero()->GetSwapIn().IsNone()) return;
	Pick(Index);
}

void AArcPlayerController::OnPadUp()
{
	if (IsMyTreeOpen() || IsMySheetOpen())
	{
		NotePad();
		if (IsMyTreeOpen()) GetSharedHUD()->MoveTree(0, 1);
		else OnTree(); // dans la fiche, la croix vers le haut mène à l'arbre
		return;
	}
	if (GetWorld()->IsPaused()) return;
	if (!InIntro() && !IsMyMenuOpen()) Arc_Auto();
}

void AArcPlayerController::Arc_Auto()
{
	bAutoCast = !bAutoCast;
	AArcHero* H = GetHero();
	AArcHUD* HUD = GetSharedHUD();
	if (H && HUD) HUD->AddWorldText(H->GetActorLocation() + FVector(0, 0, 160), bAutoCast ? TEXT("Sorts automatiques") : TEXT("Sorts à la main"), FLinearColor(1.f, 0.85f, 0.4f), true);
}

void AArcPlayerController::NotePad()
{
	LastPad = GetWorld()->GetTimeSeconds();
	bGamepadAim = true;
}

void AArcPlayerController::OnStickMove(const FInputActionValue& V)
{
	const FVector2D S = V.Get<FVector2D>();
	LastPad = GetWorld()->GetTimeSeconds();
	bStickHeld = true;
	if (UArcMenu::IsOpen(this)) return; // le stick choisit dans le menu ; en ligne, le jeu continue derrière
	if (IsMyMenuOpen())
	{
		if (FMath::Abs(S.X) < 0.3f) bStickNav = false;
		else if (FMath::Abs(S.X) > 0.6f && !bStickNav)
		{
			bStickNav = true;
			MovePadCard(S.X > 0.f ? 1 : -1);
		}
		if (FMath::Abs(S.Y) < 0.3f) bStickRise = false;
		else if (FMath::Abs(S.Y) > 0.6f && FMath::Abs(S.Y) > FMath::Abs(S.X) && !bStickRise)
		{
			bStickRise = true;
			if (IsMyTreeOpen()) GetSharedHUD()->MoveTree(0, S.Y > 0.f ? 1 : -1);
		}
	}
	if (AArcHero* H = GetHero()) H->SetStickMove(FArcRoomView::StickToWorld(S));
}

void AArcPlayerController::OnStickMoveStop(const FInputActionValue& V)
{
	bStickHeld = false;
	bStickNav = bStickRise = false;
	if (AArcHero* H = GetHero()) H->SetStickMove(FVector2D::ZeroVector);
}

void AArcPlayerController::OnStickAim(const FInputActionValue& V)
{
	const FVector2D S = V.Get<FVector2D>();
	AimStick = FArcRoomView::StickToWorld(FVector2D(S.X, -S.Y)); // Unreal livre le stick droit avec la verticale inversée (stick gauche : non)
	LastStickAim = GetWorld()->GetTimeSeconds();
	LastPad = LastStickAim;
}

void AArcPlayerController::OnZoom(const FInputActionValue& V)
{
	if (AArcHero* H = GetHero()) H->Zoom(V.Get<float>());
}

void AArcPlayerController::OnDodge(const FInputActionValue& V)
{
	if (InIntro()) { OnSkip(); return; }
	if (bGamepadAim && IsMyMenuOpen())
	{
		Pick(PadCard);
		return;
	}
	AArcHero* H = GetHero();
	if (GetWorld()->IsPaused())
	{
		// en lisant sa fiche, on compare : on peut recycler ou acheter sans la refermer. Sur le canapé, elle cache la fiche de la relique : pas d'achat à l'aveugle
		const UArcCouch* Couch = UArcCouch::Get(this);
		if (H && IsMySheetOpen()) H->GetRelics()->PressBuy(!(Couch && Couch->IsActive()));
		return;
	}
	if (H && H->TryVillageAct()) return; // devant une cellule du shérif, il ouvre la grille ; au comptoir du saloon, il commande
	if (UArcParole* Talk = UArcParole::Get(this); H && Talk && Talk->Press(*H)) return; // à côté de quelqu'un, le même bouton lui parle
	if (H && AArcOuvrage::Press(*H)) return; // devant un tas de pâte, maintenu, il construit
	if (H && AArcEtabli::Press(*H)) return; // devant un établi, il fabrique
	if (UArcEmpreintes* Molds = UArcEmpreintes::Get(this); H && Molds && Molds->Press(*H)) return; // arrêté près d'un cactus, d'un piano... : sa pâte en prend l'empreinte
	if (H && !H->GetRelics()->PressBuy()) H->TryDodge(); // devant une relique à vendre, le même bouton maintenu l'achète
}

void AArcPlayerController::OnDodgeStop(const FInputActionValue& V)
{
	if (AArcHero* H = GetHero()) H->GetRelics()->ReleaseBuy();
	AArcOuvrage::Release(GetWorld());
}

void AArcPlayerController::CastSlot(int32 Slot)
{
	if (InIntro()) return;
	if (AArcHero* H = GetHero()) H->RequestCast(Slot);
}

void AArcPlayerController::Pick(int32 Index)
{
	AArcHero* H = GetHero();
	if (!H || InIntro()) return;
	if (const AArcHUD* HUD = GetSharedHUD())
	{
		if (!HUD->MenuReady() || !HUD->MenuIsFor(H)) return; // pas de choix par accident en plein combat, ni pendant le tour d'un autre
		if (H->NeedsClassChoice() && HUD->CardTakenBy(Index)) return;
	}
	if (H->IsTreeOpen()) H->ChooseNode(Index);
	else if (H->NeedsClassChoice()) H->ChooseClass(Index);
	else H->ChooseOffer(Index);
}

void AArcPlayerController::ToggleDebug()
{
	if (UArcMenu* Menu = UArcMenu::Get(this)) Menu->OpenDebug(); // ouvert, il se referme lui-même avec F2
}

void AArcPlayerController::Debug(FString Cmd, FString Arg)
{
	AArcHero* H = GetHero();
	ServerDebug(Cmd, Arg, H ? H->GetAimPoint() : FVector::ZeroVector);
}

void AArcPlayerController::ServerDebug_Implementation(const FString& Cmd, const FString& Arg, FVector Aim)
{
	if (AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>())
	{
		GM->HandleDebug(this, Cmd, Arg, Aim);
	}
}

void AArcPlayerController::Arc_Aide()
{
	const TCHAR* Lines[] = {
		TEXT("Arc_Heberger | Arc_Rejoindre <ip> | Arc_Classe guerrier/mage/clerc/archer/necromancien/musicien/pistolero"),
		TEXT("Arc_Dieu | Arc_Niveau | Arc_Manche <n> | Arc_Tuer | Arc_Boss pieuvre/micacael/forge/peintre/dragon"),
		TEXT("Arc_Monstre gobelin/squelette/armure/follet/mutant/anguille/ogre"),
		TEXT("Arc_Statut mouille/feu/gele/etourdi/huile/elec/poison/aucun | Arc_Element feu/froid/foudre/eau/huile/poison"),
		TEXT("Arc_Objet <id> (trident, croc_vorgath, cuirasse, ecailles, noye, robe_orage, relique_tentacules...)"),
		TEXT("Arc_Stuff 10 : tout le groupe au niveau 10, avec du stuff au hasard | F2 ou Arc_Debug : menu debug"),
		TEXT("Arc_Parure belier+elan+feu : porter des améliorations et un élément, pour voir le modèle"),
		TEXT("Arc_Couch : écran du couch coop (touche J) | Arc_CouchTest : ajoute un joueur qui se promène et se bat seul"),
		TEXT("Arc_Auto : sorts automatiques à la manette, oui ou non (flèche du haut) | arc.AutoAim 0 : viser soi-même"),
		TEXT("Arc_Intro : revoir la cinématique | Arc_Etage : monter à l'étage suivant | Arc_Arbre : 9 points d'arbre et le grand pouvoir prêt (Ouest) | Arc_Magasin : ouvrir le magasin, avec 1000 pièces | M ou Tab : grande carte"),
	};
	for (const TCHAR* L : Lines)
	{
		ClientMessage(L);
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 12.f, FColor(255, 220, 140), L);
	}
}

void AArcPlayerController::Arc_Dieu() { Debug(TEXT("dieu")); }
void AArcPlayerController::Arc_Monstre(const FString& Kind) { Debug(TEXT("monstre"), Kind); }
void AArcPlayerController::Arc_Champion(const FString& Kind) { Debug(TEXT("champion"), Kind); }
void AArcPlayerController::Arc_Statut(const FString& Name) { Debug(TEXT("statut"), Name); }
void AArcPlayerController::Arc_Element(const FString& Name) { Debug(TEXT("element"), Name); }
void AArcPlayerController::Arc_Niveau() { Debug(TEXT("niveau")); }
void AArcPlayerController::Arc_Manche(int32 Round) { Debug(TEXT("manche"), FString::FromInt(Round)); }
void AArcPlayerController::Arc_Debug() { ToggleDebug(); }
void AArcPlayerController::Arc_Stuff(int32 Level) { Debug(TEXT("stuff"), FString::FromInt(Level)); }
void AArcPlayerController::Arc_Tuer() { Debug(TEXT("tuer")); }
void AArcPlayerController::Arc_Objet(const FString& Id) { Debug(TEXT("objet"), Id); }
void AArcPlayerController::Arc_Boss(const FString& Which) { Debug(TEXT("boss"), Which); }
void AArcPlayerController::Arc_Classe(const FString& Id) { Debug(TEXT("classe"), Id); }
void AArcPlayerController::Arc_Parure(const FString& List) { Debug(TEXT("parure"), List); }

void AArcPlayerController::Arc_Heberger()
{
	// Relance la carte en mode serveur : tes amis peuvent te rejoindre avec ton adresse IP (port UDP 7777).
	const FString Map = UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName());
	ClientTravel(Map + TEXT("?listen"), TRAVEL_Absolute);
}

void AArcPlayerController::Arc_Rejoindre(const FString& Address)
{
	ClientTravel(Address, TRAVEL_Absolute);
}

void AArcPlayerController::Arc_Intro()
{
	AArcIntro::Start(this, true);
}

void AArcPlayerController::Arc_Etage() { Debug(TEXT("etage")); }
void AArcPlayerController::Arc_Arbre() { Debug(TEXT("arbre")); }
void AArcPlayerController::Arc_Magasin() { Debug(TEXT("magasin")); }
void AArcPlayerController::Arc_Tempete(const FString& Which) { Debug(TEXT("tempete"), Which); } // moderee, grosse, stop

void AArcPlayerController::Arc_Couch()
{
	if (UArcCouch* Couch = UArcCouch::Get(this)) Couch->OpenLobby();
}

void AArcPlayerController::Arc_CouchTest()
{
	if (UArcCouch* Couch = UArcCouch::Get(this)) Couch->AddTestPlayer();
}
