#include "ArcCouch.h"
#include "ArcHero.h"
#include "ArcIntro.h"
#include "ArcGalerie.h"
#include "ArcMenu.h"
#include "ArcPlayerController.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameModeBase.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"

/** Voit passer toutes les entrées avant Unreal, et les confie à UArcCouch. */
class FArcCouchInput : public IInputProcessor
{
public:
	explicit FArcCouchInput(UArcCouch* InOwner) : Owner(InOwner) {}

	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}
	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& E) override { return Owner.IsValid() && Owner->HandleKey(E, true); }
	virtual bool HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& E) override { return Owner.IsValid() && Owner->HandleKey(E, false); }
	virtual bool HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& E) override { return Owner.IsValid() && Owner->HandleAnalog(E); }
	virtual const TCHAR* GetDebugName() const override { return TEXT("ArcCouch"); }

private:
	TWeakObjectPtr<UArcCouch> Owner;
};

// ------------------------------------------------------------------------------------------------
// Joueurs et appareils
// ------------------------------------------------------------------------------------------------

UArcCouch* UArcCouch::Get(const UObject* Context)
{
	const UWorld* W = Context ? Context->GetWorld() : nullptr;
	UGameInstance* GI = W ? W->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UArcCouch>() : nullptr;
}

void UArcCouch::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (FSlateApplication::IsInitialized())
	{
		Input = MakeShared<FArcCouchInput>(this);
		FSlateApplication::Get().RegisterInputPreProcessor(Input);
	}
}

void UArcCouch::Deinitialize()
{
	if (Input.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(Input);
	}
	Input.Reset();
	Super::Deinitialize();
}

bool UArcCouch::IsActive() const
{
	return GetGameInstance() && GetGameInstance()->GetNumLocalPlayers() > 1;
}

bool UArcCouch::IsPadOnly(const ULocalPlayer* Player) const
{
	for (const FArcSeat& S : Seats)
	{
		if (S.Player.Get() == Player) return !S.bKeyboard;
	}
	return false;
}

TArray<AArcPlayerController*> UArcCouch::Controllers() const
{
	TArray<AArcPlayerController*> Out;
	const UGameInstance* GI = GetGameInstance();
	if (!GI) return Out;
	for (ULocalPlayer* LP : GI->GetLocalPlayers())
	{
		AArcPlayerController* PC = LP ? Cast<AArcPlayerController>(LP->PlayerController) : nullptr;
		if (PC) Out.Add(PC);
	}
	return Out;
}

AArcPlayerController* UArcCouch::PrimaryController() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? Cast<AArcPlayerController>(GI->GetFirstLocalPlayerController()) : nullptr;
}

FArcSeat* UArcCouch::FindSeat(TArray<FArcSeat>& In, FInputDeviceId Pad)
{
	return In.FindByPredicate([Pad](const FArcSeat& S) { return !S.bKeyboard && !S.bBot && S.Pad == Pad; });
}

ULocalPlayer* UArcCouch::AddLocalPlayer()
{
	UGameInstance* GI = GetGameInstance();
	const int32 Before = GI->GetNumLocalPlayers();
	UGameplayStatics::CreatePlayer(GI->GetWorld(), -1, true);
	// chez un ami en ligne, le contrôleur n'arrive qu'après la réponse de l'hôte : on se fie au joueur local
	return GI->GetNumLocalPlayers() > Before ? GI->GetLocalPlayers().Last() : nullptr;
}

void UArcCouch::ApplySeats(TArray<FArcSeat> NewSeats)
{
	UGameInstance* GI = GetGameInstance();
	UWorld* W = GI ? GI->GetWorld() : nullptr;
	if (!W || NewSeats.Num() == 0 || GI->GetNumLocalPlayers() == 0) return;
	ReleaseInputs();

	// Unreal n'envoie le clavier et la souris qu'au premier joueur local, et ne sait pas retirer celui-ci :
	// la place au clavier, sinon la première place, lui revient toujours.
	NewSeats.StableSort([](const FArcSeat& A, const FArcSeat& B) { return A.bKeyboard && !B.bKeyboard; });
	ULocalPlayer* First = GI->GetLocalPlayers()[0];
	const bool bFirstTaken = NewSeats.ContainsByPredicate([First](const FArcSeat& S) { return S.Player.Get() == First; });
	if (NewSeats[0].bKeyboard || !bFirstTaken)
	{
		for (FArcSeat& S : NewSeats)
		{
			if (S.Player.Get() == First) S.Player = nullptr;
		}
		NewSeats[0].Player = First;
	}

	// départs
	const TArray<ULocalPlayer*> Current = GI->GetLocalPlayers();
	for (ULocalPlayer* LP : Current)
	{
		if (!LP || LP == First) continue;
		if (NewSeats.ContainsByPredicate([LP](const FArcSeat& S) { return S.Player.Get() == LP; })) continue;
		if (LP->PlayerController) UGameplayStatics::RemovePlayer(LP->PlayerController, true);
	}
	// arrivées
	for (FArcSeat& S : NewSeats)
	{
		if (!S.Player.IsValid()) S.Player = AddLocalPlayer();
	}
	NewSeats.RemoveAll([](const FArcSeat& S) { return !S.Player.IsValid(); });

	Seats = NewSeats.Num() == 1 && NewSeats[0].bKeyboard ? TArray<FArcSeat>() : NewSeats;
	if (AGameModeBase* GM = W->GetAuthGameMode())
	{
		if (IsActive() && PrimaryController()) GM->ChangeName(PrimaryController(), TEXT("Joueur 1"), false);
	}
	EnsureCamera();
}

void UArcCouch::EnsureCamera()
{
	UWorld* W = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (!W || !IsActive()) return;
	for (TActorIterator<AArcCouchCamera> It(W); It; ++It) return;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ApplyScreen(false); // sinon Unreal coupe l'écran dès qu'un deuxième joueur existe
	W->SpawnActor<AArcCouchCamera>(AArcCouchCamera::StaticClass(), FTransform::Identity, P);
}

void UArcCouch::ReleaseInputs()
{
	// un bouton tenu pendant l'ouverture de l'écran ne doit pas rester enfoncé
	for (AArcPlayerController* PC : Controllers())
	{
		PC->FlushPressedKeys();
		if (AArcHero* H = PC->GetHero())
		{
			H->SetAttackHeld(false);
			H->SetStickMove(FVector2D::ZeroVector);
		}
	}
}

bool UArcCouch::PadLost(const FArcSeat& Seat)
{
	return !Seat.bKeyboard && !Seat.bBot
		&& IPlatformInputDeviceMapper::Get().GetInputDeviceConnectionState(Seat.Pad) == EInputDeviceConnectionState::Disconnected;
}

bool UArcCouch::JoinWithPad(FInputDeviceId Pad)
{
	TArray<FArcSeat> New = Seats;
	if (New.Num() == 0)
	{
		const AArcPlayerController* PC = PrimaryController();
		FArcSeat Me;
		Me.bKeyboard = !(PC && PC->IsUsingGamepad() && SoloPad.IsValid());
		Me.Pad = Me.bKeyboard ? INPUTDEVICEID_NONE : SoloPad;
		Me.Player = PC ? PC->GetLocalPlayer() : nullptr;
		New.Add(Me);
	}
	// manette rebranchée sous un autre numéro : elle retrouve le héros resté sans manette
	for (FArcSeat& S : New)
	{
		if (PadLost(S))
		{
			S.Pad = Pad;
			Seats = New;
			return true;
		}
	}
	if (New.Num() >= MaxSeats) return false;
	FArcSeat S;
	S.Pad = Pad;
	New.Add(S);
	ApplySeats(New);
	return true;
}

void UArcCouch::AddTestPlayer()
{
	TArray<FArcSeat> New = Seats;
	if (New.Num() == 0)
	{
		FArcSeat Me;
		Me.bKeyboard = true;
		New.Add(Me);
	}
	if (New.Num() >= MaxSeats) return;
	FArcSeat S;
	S.bBot = true;
	New.Add(S);
	ApplySeats(New);
}

void UArcCouch::DriveBots(float Time)
{
	for (int32 i = 0; i < Seats.Num(); ++i)
	{
		const ULocalPlayer* LP = Seats[i].Player.Get();
		if (!Seats[i].bBot || !LP) continue;
		AArcPlayerController* PC = Cast<AArcPlayerController>(LP->PlayerController);
		AArcHero* H = PC ? PC->GetHero() : nullptr;
		if (!H) continue;
		PC->SetAutoCast(true); // il se bat aussi : la visée et les sorts automatiques s'essaient sans manette
		if (H->NeedsClassChoice()) H->ChooseClass(i);
		else if (bBotsChoose && H->GetOffers().Num() > 0) H->ChooseOffer(0);
		// grands allers-retours : assez loin pour couper l'écran, puis retour pour le recoller
		H->SetStickMove(FVector2D(FMath::Sin(Time * 0.25f + i * 2.f), 0.35f * FMath::Cos(Time * 0.4f + i)));
	}
}

// ------------------------------------------------------------------------------------------------
// Écran d'arrivée
// ------------------------------------------------------------------------------------------------

void UArcCouch::SetPaused(bool bPause)
{
	UWorld* W = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (!W || W->GetNetMode() != NM_Standalone) return; // en ligne, la partie continue pour les autres
	if (bPause)
	{
		if (UGameplayStatics::IsGamePaused(W)) return; // déjà en pause pour une autre raison : on n'y touche pas
		bPausedByLobby = UGameplayStatics::SetGamePaused(W, true);
	}
	else if (bPausedByLobby)
	{
		UGameplayStatics::SetGamePaused(W, false);
		bPausedByLobby = false;
	}
}

void UArcCouch::OpenLobby()
{
	if (bLobby) return;
	ReleaseInputs();
	Draft = Seats;
	bLobby = true;
	SetPaused(true);
}

void UArcCouch::CloseLobby()
{
	if (!bLobby) return;
	bLobby = false;
	Draft.Reset();
	SetPaused(false);
}

void UArcCouch::ConfirmLobby()
{
	TArray<FArcSeat> New = Draft;
	New.RemoveAll([](const FArcSeat& S) { return PadLost(S); }); // personne ne peut plus rendre cette place
	CloseLobby();
	ApplySeats(New);
}

void UArcCouch::Reset()
{
	CloseLobby();
	FArcSeat Me;
	Me.bKeyboard = true; // une place au clavier seule : partie solo, Unreal gère tout
	ApplySeats({ Me });
	SoloPad = INPUTDEVICEID_NONE;
}

void UArcCouch::SetMenuOpen(bool bOpen)
{
	if (bOpen && !bMenuOpen) ReleaseInputs();
	bMenuOpen = bOpen;
}

bool UArcCouch::LobbyKey(const FKeyEvent& E, bool bDown)
{
	const FKey K = E.GetKey();
	const bool bPad = K.IsGamepadKey();
	const bool bKeyboardKey = K == EKeys::SpaceBar || K == EKeys::Enter || K == EKeys::Escape || K == EKeys::J;
	if (!bPad && !bKeyboardKey) return false; // la console reste accessible
	if (!bDown || E.IsRepeat()) return true;

	const FInputDeviceId Dev = E.GetInputDeviceId();
	const int32 Mine = Draft.IndexOfByPredicate([bPad, Dev](const FArcSeat& S)
	{
		return bPad ? (!S.bKeyboard && !S.bBot && S.Pad == Dev) : S.bKeyboard;
	});
	const bool bTake = K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom;
	const bool bGo = K == EKeys::Enter || K == EKeys::Gamepad_Special_Right;
	const bool bLeave = K == EKeys::Escape || K == EKeys::J || K == EKeys::Gamepad_FaceButton_Right;

	if (bGo && Mine != INDEX_NONE)
	{
		ConfirmLobby();
	}
	else if (FArcSeat* Lost = bPad && (bTake || bGo) && Mine == INDEX_NONE ? Draft.FindByPredicate([](const FArcSeat& S) { return PadLost(S); }) : nullptr)
	{
		Lost->Pad = Dev; // manette rebranchée sous un autre numéro : elle reprend son héros
	}
	else if ((bTake || bGo) && Mine == INDEX_NONE && Draft.Num() < MaxSeats)
	{
		FArcSeat S;
		S.bKeyboard = !bPad;
		if (bPad) S.Pad = Dev;
		if (bPad) Draft.Add(S);
		else Draft.Insert(S, 0); // le clavier est toujours le joueur 1 (voir ApplySeats)
	}
	else if (bLeave)
	{
		// première pression : on rend sa place ; sans place, on quitte l'écran
		if (Mine != INDEX_NONE) Draft.RemoveAt(Mine);
		else CloseLobby();
	}
	return true;
}

// ------------------------------------------------------------------------------------------------
// Aiguillage des manettes
// ------------------------------------------------------------------------------------------------

bool UArcCouch::HandleKey(const FKeyEvent& E, bool bDown)
{
	if (bLobby) return LobbyKey(E, bDown);
	const FKey K = E.GetKey();
	if (bMenuOpen || !K.IsGamepadKey()) return false;

	const FInputDeviceId Dev = E.GetInputDeviceId();
	const bool bStart = K == EKeys::Gamepad_Special_Right && bDown && !E.IsRepeat();

	if (Seats.Num() == 0)
	{
		// Solo : Unreal garde la main. Une manette qui n'a encore servi à rien rejoint avec Start.
		AArcPlayerController* PC = PrimaryController();
		const AArcHero* H = PC ? PC->GetHero() : nullptr;
		if (!H) return false;
		const bool bIsMine = SoloPad.IsValid() ? Dev == SoloPad : PC->IsUsingGamepad();
		if (bStart && !bIsMine && !H->NeedsClassChoice() && !UGameplayStatics::IsGamePaused(PC)) return JoinWithPad(Dev);
		if (!SoloPad.IsValid() && bDown && !bStart) SoloPad = Dev;
		if (bDown && Dev == SoloPad) PC->NotePad();
		return false;
	}

	const FArcSeat* S = FindSeat(Seats, Dev);
	if (!S)
	{
		if (bStart) JoinWithPad(Dev);
		return true;
	}
	const ULocalPlayer* LP = S->Player.Get();
	const UGameViewportClient* VC = GetGameInstance()->GetGameViewportClient();
	if (LP && LP->PlayerController && VC)
	{
		const EInputEvent Ev = bDown ? (E.IsRepeat() ? IE_Repeat : IE_Pressed) : IE_Released;
		LP->PlayerController->InputKey(FInputKeyEventArgs(VC->Viewport, Dev, K, Ev, bDown ? 1.f : 0.f, false, FPlatformTime::Cycles64()));
	}
	return true;
}

bool UArcCouch::HandleAnalog(const FAnalogInputEvent& E)
{
	const FKey K = E.GetKey();
	if (!K.IsGamepadKey()) return false;
	if (bLobby) return true;
	if (bMenuOpen) return false;
	const FInputDeviceId Dev = E.GetInputDeviceId();
	if (Seats.Num() == 0)
	{
		if (!SoloPad.IsValid() && FMath::Abs(E.GetAnalogValue()) > 0.5f) SoloPad = Dev;
		return false;
	}
	const FArcSeat* S = FindSeat(Seats, Dev);
	const ULocalPlayer* LP = S ? S->Player.Get() : nullptr;
	const UGameViewportClient* VC = GetGameInstance()->GetGameViewportClient();
	if (LP && LP->PlayerController && VC)
	{
		// Unreal inverse l'axe vertical du stick droit avant de le donner au jeu : on fait pareil,
		// pour que la visée soit la même en solo et à plusieurs.
		const float V = K == EKeys::Gamepad_RightY ? -E.GetAnalogValue() : E.GetAnalogValue();
		LP->PlayerController->InputKey(FInputKeyEventArgs(VC->Viewport, Dev, K, V, float(FApp::GetDeltaTime()), 1, FPlatformTime::Cycles64()));
	}
	return true;
}

// ------------------------------------------------------------------------------------------------
// Image commune ou écran coupé
// ------------------------------------------------------------------------------------------------

void UArcCouch::ApplyScreen(bool bInSplit, const TArray<int32>& ColumnOf)
{
	UGameViewportClient* VC = GetGameInstance() ? GetGameInstance()->GetGameViewportClient() : nullptr;
	if (!VC) return;
	if (bInSplit && !bSplit)
	{
		// en colonnes, chacun est du côté où se trouve son héros
		for (FSplitscreenData& Layout : VC->SplitscreenInfo)
		{
			const bool bColumns = !Layout.PlayerData.ContainsByPredicate([](const FPerPlayerSplitscreenData& P) { return P.SizeY < 0.99f || P.SizeX > 0.99f; });
			if (!bColumns || Layout.PlayerData.Num() != ColumnOf.Num()) continue;
			for (int32 i = 0; i < ColumnOf.Num(); ++i) Layout.PlayerData[i].OriginX = float(ColumnOf[i]) / ColumnOf.Num();
		}
	}
	bSplit = bInSplit;
	VC->SetForceDisableSplitscreen(!bInSplit);
}

AArcCouchCamera::AArcCouchCamera()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true; // les cartes de choix, jeu en pause, prennent toute l'image
	PrimaryActorTick.TickGroup = TG_PostPhysics; // après les déplacements, avant la mise à jour des vues
	bReplicates = false;
	GetCameraComponent()->SetFieldOfView(ArcCouchFrame::FovDeg);
	GetCameraComponent()->bConstrainAspectRatio = false;
}

void AArcCouchCamera::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UArcCouch* Couch = UArcCouch::Get(this);
	if (!Couch) return;
	const TArray<AArcPlayerController*> PCs = Couch->Controllers();

	if (!Couch->IsActive())
	{
		// il ne reste qu'un joueur : on lui rend sa caméra
		Couch->ApplyScreen(false);
		for (AArcPlayerController* PC : PCs)
		{
			if (AArcHero* H = PC->GetHero())
			{
				H->SetSplitView(1);
				PC->SetViewTargetWithBlend(H, 0.f);
			}
		}
		Destroy();
		return;
	}
	if (AArcIntro::IsPlaying(GetWorld()) || AArcPeintreCine::IsPlaying(GetWorld()))
	{
		Couch->ApplyScreen(false);
		return;
	}
	Couch->DriveBots(GetWorld()->GetTimeSeconds());

	TArray<AArcHero*> Alive, All;
	float Shake = 0.f;
	FVector2D ShakeOffset = FVector2D::ZeroVector;
	for (AArcPlayerController* PC : PCs)
	{
		AArcHero* H = PC->GetHero();
		if (!H) continue;
		All.Add(H);
		if (!H->IsDead()) Alive.Add(H);
		if (H->GetShakeOffset().Size() > Shake)
		{
			ShakeOffset = H->GetShakeOffset();
			Shake = ShakeOffset.Size();
		}
	}
	const TArray<AArcHero*>& Shown = Alive.Num() > 0 ? Alive : All;
	if (Shown.Num() == 0) return;

	FVector2D View(1920.f, 1080.f);
	if (const UGameViewportClient* VC = GetWorld()->GetGameViewport()) VC->GetViewportSize(View);
	const float Aspect = View.Y > 1.f ? float(View.X / View.Y) : 16.f / 9.f;

	TArray<ArcCouchFrame::FPoint> Pts;
	for (const AArcHero* H : Shown)
	{
		const FVector L = H->GetActorLocation();
		Pts.Add({ float(L.X), float(L.Y), float(L.Z) });
	}
	const ArcCouchFrame::FFrame F = ArcCouchFrame::Fit(Pts.GetData(), Pts.Num(), Aspect);
	const FVector Want(F.Center.X, F.Center.Y, F.Center.Z);

	const bool bWasSplit = Splitter.bSplit;
	const bool bSplitNow = Splitter.Update(F.Dist, DeltaSeconds);
	TArray<int32> ColumnOf;
	auto SideOf = [&PCs](int32 i) { return PCs[i]->GetHero() ? PCs[i]->GetHero()->GetActorLocation().Y : 0.0; };
	for (int32 i = 0; i < PCs.Num(); ++i)
	{
		int32 Column = 0;
		for (int32 k = 0; k < PCs.Num(); ++k)
		{
			if (k != i && (SideOf(k) < SideOf(i) || (SideOf(k) == SideOf(i) && k < i))) ++Column;
		}
		ColumnOf.Add(Column);
	}
	const bool bChoice = All.ContainsByPredicate([](const AArcHero* H) { return H->NeedsClassChoice() || H->GetOffers().Num() > 0; });
	// les cartes, « Qui joue ? », la pause et la défaite prennent toute l'image
	Couch->ApplyScreen(bSplitNow && !bChoice && !Couch->IsLobbyOpen() && !UArcMenu::IsOpen(this), ColumnOf);

	if (bSplitNow)
	{
		bPlaced = false;
		for (AArcPlayerController* PC : PCs)
		{
			if (AArcHero* H = PC->GetHero()) H->SetSplitView(PCs.Num());
			if (PC->GetPawn() && PC->GetViewTarget() != PC->GetPawn()) PC->SetViewTarget(PC->GetPawn());
		}
		return;
	}

	if (!bPlaced)
	{
		Center = Want;
		Dist = F.Dist;
		bPlaced = true;
	}
	Center = FMath::VInterpTo(Center, Want, DeltaSeconds, 8.f);
	// on recule vite pour ne perdre personne, on se rapproche doucement
	Dist = FMath::FInterpTo(Dist, F.Dist, DeltaSeconds, F.Dist > Dist ? 7.f : 2.f);

	const FRotator Rot(-ArcCouchFrame::PitchDeg, 0.f, 0.f);
	const FVector Side(0.f, 1.f, 0.f);
	const FVector Up = Rot.RotateVector(FVector::UpVector);
	SetActorLocationAndRotation(Center - Rot.Vector() * Dist + Side * ShakeOffset.X + Up * ShakeOffset.Y, Rot);

	for (AArcPlayerController* PC : PCs)
	{
		// fondu à l'arrivée d'un joueur, coupe franche quand l'écran se recolle
		if (PC->GetViewTarget() != this) PC->SetViewTargetWithBlend(this, bWasSplit ? 0.f : 0.6f, VTBlend_Cubic);
	}
}
