#include "ArcTable.h"
#include "ArcArena.h"
#include "ArcClay.h"
#include "ArcForge.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHUD.h"
#include "ArcHero.h"
#include "ArcIntro.h"
#include "ArcMapCore.h"
#include "ArcMenu.h"
#include "ArcModel.h"
#include "ArcPad.h"
#include "ArcPate.h"
#include "ArcPlayerController.h"
#include "ArcQuetes.h"
#include "ArcSac.h"
#include "ArcSage.h"
#include "ArcSound.h"
#include "ArcTypes.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"

/** Voit passer les entrées avant le jeu : elles marchent aussi pendant la pause. */
class FArcTableInput : public IInputProcessor
{
public:
	explicit FArcTableInput(UArcTable* InOwner) : Owner(InOwner) {}

	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}
	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& E) override { return Owner.IsValid() && Owner->HandleKey(E); }
	virtual bool HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& E) override { return Owner.IsValid() && Owner->HandleKeyUp(E); }
	virtual bool HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& E) override { return Owner.IsValid() && Owner->HandleAnalog(E); }
	virtual bool HandleMouseMoveEvent(FSlateApplication& SlateApp, const FPointerEvent& E) override
	{
		if (Owner.IsValid()) Owner->MouseMoved(E.GetCursorDelta());
		return false;
	}
	virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& E) override { return Owner.IsValid() && Owner->HandleMouse(E.GetEffectingButton(), true); }
	virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& SlateApp, const FPointerEvent& E) override { return Owner.IsValid() && Owner->HandleMouse(E.GetEffectingButton(), true); }
	virtual bool HandleMouseButtonUpEvent(FSlateApplication& SlateApp, const FPointerEvent& E) override { return Owner.IsValid() && Owner->HandleMouse(E.GetEffectingButton(), false); }
	virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication& SlateApp, const FPointerEvent& E, const FPointerEvent* Gesture) override
	{
		return Owner.IsValid() && Owner->HandleWheel(E.GetWheelDelta());
	}
	virtual const TCHAR* GetDebugName() const override { return TEXT("ArcTable"); }

private:
	TWeakObjectPtr<UArcTable> Owner;
};

namespace
{
	UArcForge* TableForge(const UObject* Context)
	{
		const UWorld* W = Context ? Context->GetWorld() : nullptr;
		const AArcPlayerController* PC = W ? Cast<AArcPlayerController>(W->GetFirstPlayerController()) : nullptr;
		const AArcHero* H = PC ? PC->GetHero() : nullptr;
		return H ? H->GetForge() : nullptr;
	}
	bool TableCalm(const AArcHero& H)
	{
		const AArcGameState* G = H.GetWorld()->GetGameState<AArcGameState>();
		return G && (G->Phase == EArcPhase::Intermission || G->Phase == EArcPhase::Descent) && !H.IsDead() && !H.IsOverboard() && !H.IsJumping();
	}
	constexpr float BenchReach = 260.f;
}

// ------------------------------------------------------------------------------------------------
// Ouvrir et fermer
// ------------------------------------------------------------------------------------------------

UArcTable* UArcTable::Get(const UObject* Context)
{
	const UWorld* W = Context ? Context->GetWorld() : nullptr;
	UGameInstance* GI = W ? W->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UArcTable>() : nullptr;
}

bool UArcTable::IsOpen(const UObject* Context)
{
	const UArcTable* T = Get(Context);
	return T && T->bOpen;
}

void UArcTable::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (FSlateApplication::IsInitialized())
	{
		Input = MakeShared<FArcTableInput>(this);
		FSlateApplication::Get().RegisterInputPreProcessor(Input);
	}

	// les quêtes demandent des objets
	FArcCraft& Craft = UArcQuetes::Craft();
	Craft.Has = [](const UObject* Context, FName Form) { const UArcForge* F = TableForge(Context); return F && F->Find(Form) != INDEX_NONE; };
	Craft.Take = [](const UObject* Context, FName Form) { if (UArcForge* F = TableForge(Context)) F->Remove(F->Find(Form)); };
}

void UArcTable::Deinitialize()
{
	if (Input.IsValid() && FSlateApplication::IsInitialized()) FSlateApplication::Get().UnregisterInputPreProcessor(Input);
	Input.Reset();
	UArcQuetes::Craft() = FArcCraft();
	Super::Deinitialize();
}

bool UArcTable::CanLook(const AArcPlayerController* PC) const
{
	const UWorld* W = PC ? PC->GetWorld() : nullptr;
	const AArcGameMode* GM = W ? W->GetAuthGameMode<AArcGameMode>() : nullptr;
	const AArcHero* H = PC ? PC->GetHero() : nullptr;
	return !bOpen && GM && H && GM->IsSolo() && H->GetForge() && !H->IsDead() && !H->NeedsClassChoice() && !W->IsPaused() && !UArcMenu::IsOpen(PC) && !AArcIntro::IsPlaying(W);
}

bool UArcTable::CanOpen(const AArcPlayerController* PC, EArcTableMode Mode) const
{
	if (!CanLook(PC)) return false;
	if (Mode == EArcTableMode::First) return true;
	const AArcGameState* G = PC->GetWorld()->GetGameState<AArcGameState>();
	const AArcHero* H = PC->GetHero();
	return G && G->Floor >= ArcMap::OuestFloor && H->IsSettled() && TableCalm(*H);
}

bool UArcTable::Open(AArcPlayerController* PC, EArcTableMode Mode)
{
	if (!CanLook(PC)) return false;
	AArcHero* H = PC->GetHero();
	const AArcGameState* G = PC->GetWorld()->GetGameState<AArcGameState>();
	// ailleurs que dans l'Ouest, ou en plein combat, ses affaires se regardent, sans rien fabriquer
	std::string Closed;
	if (!CanOpen(PC, Mode)) Closed = G && G->Floor >= ArcMap::OuestFloor ? "Pas pendant un combat. Ton carnet reste ouvert." : "Ici, ton arme reste celle de ta classe. Tu fabriqueras plus loin.";
	Player = PC;
	Who = H;
	bFirst = Mode == EArcTableMode::First;
	bPad = PC->IsUsingGamepad();
	Stick = FVector2D::ZeroVector;
	MouseAt = FVector2D(-1.0, -1.0);
	Last = FPlatformTime::Seconds();
	// une touche tenue en ouvrant ne doit pas rester enfoncée
	PC->FlushPressedKeys();
	H->ClearMoveTarget();
	H->SetStickMove(FVector2D::ZeroVector);
	H->SetAttackHeld(false);

	const UArcForge* Forge = H->GetForge();
	std::vector<ArcTable::FWeapon> Mine;
	for (int32 i = 0; i < Forge->Num(); ++i) Mine.push_back(Forge->Weapon(i));
	std::array<int, ArcTable::NumClay> Have{};
	if (const UArcSac* Sac = UArcSac::Of(H)) for (int32 c = 0; c < ArcTable::NumClay; ++c) Have[size_t(c)] = Sac->Count(c);
	const FArcClassDef* C = H->GetClassDef();
	Table.Open(C ? std::string(TCHAR_TO_UTF8(*C->Id.ToString().ToLower())) : std::string(), Mine, Have, Forge->InHand(), bFirst, Closed);
	if (const UArcSage* Sage = bFirst ? nullptr : UArcSage::Get(H)) Table.SetRelics(Sage->Relics());
	bOpen = true;
	UGameplayStatics::SetGamePaused(PC, true);
	return true;
}

void UArcTable::Close()
{
	if (!bOpen) return;
	if (AArcHUD* H = Book()) H->CloseBag();
	bOpen = false;
	if (AArcPlayerController* PC = Player.Get())
	{
		PC->FlushPressedKeys();
		UGameplayStatics::SetGamePaused(PC, false);
	}
}

const ArcTable::FTable* UArcTable::Refresh(const UObject* Context, float Wide, const FVector2D* Mouse)
{
	if (!bOpen) return nullptr;
	const AArcHero* H = Hero();
	if (!H || H->IsDead() || !Player.IsValid() || H->GetWorld() != (Context ? Context->GetWorld() : nullptr)) { Close(); return nullptr; } // la carte a changé
	if (!UGameplayStatics::IsGamePaused(H)) UGameplayStatics::SetGamePaused(H, true);
	Hud = const_cast<AArcHUD*>(Cast<AArcHUD>(Context));

	// la fenêtre n'est plus devant : ni bouton ni stick ne diront qu'on les a lâchés
	const bool bHere = Takes();
	if (!bHere) { Stick = FVector2D::ZeroVector; Table.Loose(); }

	const double Now = FPlatformTime::Seconds();
	const float Dt = float(FMath::Clamp(Now - Last, 0.0, 0.1));
	Last = Now;
	if (AArcHUD* Pages = Book())
	{
		// le stick tourne les pages, une à la fois
		const double Most = Stick.GetAbsMax();
		if (Most < 0.3) bStickNav = false;
		else if (Most > 0.6 && !bStickNav)
		{
			bStickNav = true;
			if (FMath::Abs(Stick.X) > FMath::Abs(Stick.Y)) Pages->MoveBag(Stick.X > 0.0 ? 1 : -1, 0);
			else Pages->MoveBag(0, Stick.Y > 0.0 ? -1 : 1);
		}
		Table.Layout(Wide, bPad);
		return &Table;
	}
	Table.Layout(Wide, bPad);
	if (bPad)
	{
		const double Push = Stick.Size();
		if (Push > 0.2)
		{
			const FVector2D Move = Stick / Push * FMath::Square(FMath::Min(1.0, (Push - 0.2) / 0.75)) * 11.0 * Dt; // doux près du centre, pour poser juste
			Table.Nudge(Move.X, Move.Y);
		}
	}
	else if (bHere && Mouse && !Mouse->Equals(MouseAt, 0.05)) { MouseAt = *Mouse; Table.Point(Mouse->X, Mouse->Y); }
	Table.Tick(Dt);
	Table.Layout(Wide, bPad);
	return &Table;
}

// ------------------------------------------------------------------------------------------------
// Refermer
// ------------------------------------------------------------------------------------------------

AArcHUD* UArcTable::Book() const
{
	AArcHUD* H = Hud.Get();
	return bOpen && H && H->IsBagOpen() ? H : nullptr;
}

void UArcTable::Answer(ArcTable::EAsk What)
{
	if (!bOpen) return;
	if (What == ArcTable::EAsk::Book) { if (AArcHUD* H = Hud.Get()) H->OpenBook(Who.Get()); bStickNav = true; }
	else if (What == ArcTable::EAsk::Glue) { if (UArcSage* Sage = UArcSage::Get(Who.Get())) Sage->Glued(Table.GetRelics()); ArcSound::Play2D(this, EArcSfx::Anvil, 0.35f, 0.8f); }
	else if (What != ArcTable::EAsk::None) Keep(What == ArcTable::EAsk::Press);
}

void UArcTable::Keep(bool bTake)
{
	AArcHero* H = Hero();
	UArcForge* Forge = H ? H->GetForge() : nullptr;
	if (!Forge || Table.IsClosed()) { Close(); return; }
	int32 InHand = INDEX_NONE;
	const std::vector<ArcTable::FTable::FKept> All = Table.Keep(InHand);
	const std::array<int, ArcTable::NumClay> Rest = Table.Rest();
	Close();

	// ce qui a été ajouté sort du sac, ce qui a été enlevé y retourne
	if (UArcSac* Sac = UArcSac::Of(H)) for (int32 c = 0; c < ArcPate::Colors; ++c)
	{
		const int32 Left = Rest[size_t(c)];
		if (Left < 0) continue; // pâte fournie
		const int32 Back = Left - Sac->Count(c);
		if (Back < 0) Sac->Take(c, -Back);
		const int32 Out = Back > 0 ? Back - Sac->Add(c, Back) : 0;
		if (Out > 0) AArcPate::Drop(H->GetWorld(), H->GetActorLocation(), c, Out); // le sac est plein : le reste tombe à ses pieds
	}
	const bool bMade = InHand >= 0 && All[size_t(InHand)].bNew;
	Forge->Refill(All, InHand);
	if (!bMade) return;
	ArcSound::Play2D(H, EArcSfx::Anvil, 0.45f);
	if (AArcGameState* G = H->GetWorld()->GetGameState<AArcGameState>(); G && bTake && Forge->InHand() != INDEX_NONE)
	{
		G->MulticastFeed(FString::Printf(TEXT("En main : %s"), *Forge->Get(Forge->InHand()).Name), FLinearColor(1.f, 0.85f, 0.4f));
	}
}

// ------------------------------------------------------------------------------------------------
// Entrées
// ------------------------------------------------------------------------------------------------

bool UArcTable::Takes() const
{
	if (!bOpen) return false;
	const UGameViewportClient* VC = GetGameInstance() ? GetGameInstance()->GetGameViewportClient() : nullptr;
	return VC && VC->Viewport && VC->Viewport->HasFocus();
}

bool UArcTable::HandleKey(const FKeyEvent& E)
{
	if (!Takes()) return false;
	const FKey K = E.GetKey();
	const bool bAgain = E.IsRepeat();
	using ArcTable::EAct;
	if (!K.IsGamepadKey() && E.IsAltDown()) return false; // Alt+Entrée, Alt+F4 : à Windows et au jeu
	if (AArcHUD* Pages = Book())
	{
		bPad = K.IsGamepadKey();
		if (bPad) ArcPad::Seen(E.GetInputDeviceId());
		if (K == EKeys::Up || K == EKeys::Gamepad_DPad_Up) Pages->MoveBag(0, -1);
		else if (K == EKeys::Down || K == EKeys::Gamepad_DPad_Down) Pages->MoveBag(0, 1);
		if (bAgain) return true;
		if (K == EKeys::Left || K == EKeys::Gamepad_DPad_Left || K == EKeys::Gamepad_LeftShoulder) Pages->MoveBag(-1, 0);
		else if (K == EKeys::Right || K == EKeys::Tab || K == EKeys::Gamepad_DPad_Right || K == EKeys::Gamepad_RightShoulder) Pages->MoveBag(1, 0);
		else if (K == EKeys::SpaceBar || K == EKeys::Enter || K == EKeys::Gamepad_FaceButton_Bottom) Pages->UseBag();
		else if (K == EKeys::Escape || K == EKeys::J || K == EKeys::I || K == EKeys::Gamepad_FaceButton_Right || K == EKeys::Gamepad_Special_Right || K == EKeys::Gamepad_Special_Left) Pages->CloseBag();
		return true;
	}
	if (K.IsGamepadKey())
	{
		ArcPad::Seen(E.GetInputDeviceId());
		bPad = true;
		// ce qui se répète en tenant
		if (K == EKeys::Gamepad_DPad_Left) Table.Jump(-1, 0);
		else if (K == EKeys::Gamepad_DPad_Right) Table.Jump(1, 0);
		else if (K == EKeys::Gamepad_DPad_Up) Table.Jump(0, 1);
		else if (K == EKeys::Gamepad_DPad_Down) Table.Jump(0, -1);
		if (bAgain) return true;
		if (K == EKeys::Gamepad_FaceButton_Bottom) Answer(Table.Down());
		else if (K == EKeys::Gamepad_FaceButton_Right) Answer(Table.Back());
		else if (K == EKeys::Gamepad_FaceButton_Left) Table.Do(EAct::Mirror);
		else if (K == EKeys::Gamepad_FaceButton_Top) Answer(Table.Do(EAct::Press));
		else if (K == EKeys::Gamepad_LeftShoulder) Table.Do(EAct::Clay, 99);
		else if (K == EKeys::Gamepad_RightShoulder) Table.Do(EAct::Clay, 101);
		else if (K == EKeys::Gamepad_LeftTrigger) Table.Do(EAct::Size, 99);
		else if (K == EKeys::Gamepad_RightTrigger) Table.Do(EAct::Size, 101);
		else if (K == EKeys::Gamepad_RightThumbstick) Table.Do(EAct::Name);
		else if (K == EKeys::Gamepad_Special_Left) Answer(Table.Do(EAct::Leave));
		else if (K == EKeys::Gamepad_Special_Right) Answer(Table.Do(EAct::Book));
		return true;
	}
	bPad = false;
	if (bAgain) return true;
	static const FKey Clays[ArcTable::NumClay] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four };
	for (int32 i = 0; i < ArcTable::NumClay; ++i) if (K == Clays[i]) Table.Do(EAct::Clay, i);
	if (K == EKeys::Z) Table.Do(EAct::Undo);
	else if (K == EKeys::S) Table.Do(EAct::Mirror);
	else if (K == EKeys::N) Table.Do(EAct::Name);
	else if (K == EKeys::J) Answer(Table.Do(EAct::Book));
	else if (K == EKeys::Delete || K == EKeys::BackSpace) Table.RightClick();
	else if (K == EKeys::Enter) Answer(Table.Do(EAct::Press));
	else if (K == EKeys::Escape || K == EKeys::T || K == EKeys::I) Answer(Table.Do(EAct::Leave));
	return true;
}

bool UArcTable::HandleKeyUp(const FKeyEvent& E)
{
	if (Takes() && E.GetKey() == EKeys::Gamepad_FaceButton_Bottom) Table.Up();
	return false; // le jeu doit toujours savoir qu'une touche est relâchée
}

bool UArcTable::HandleAnalog(const FAnalogInputEvent& E)
{
	if (!Takes()) return false;
	const FKey K = E.GetKey();
	const float V = E.GetAnalogValue();
	if (K == EKeys::Gamepad_LeftX) Stick.X = V;
	else if (K == EKeys::Gamepad_LeftY) Stick.Y = V;
	if (K.IsGamepadKey() && FMath::Abs(V) > 0.5f) { bPad = true; ArcPad::Seen(E.GetInputDeviceId()); }
	return true;
}

void UArcTable::MouseMoved(const FVector2D& Delta)
{
	if (Takes() && Delta.SizeSquared() > 4.0) bPad = false; // la souris reprend la main
}

bool UArcTable::HandleMouse(const FKey& Button, bool bDown)
{
	if (!Takes()) return false;
	if (bPad) { if (bDown) bPad = false; return true; } // ce clic la réveille, le suivant compte
	if (AArcHUD* Pages = Book()) { if (bDown && Button == EKeys::LeftMouseButton) Pages->ClickBag(); return true; }
	if (Button == EKeys::LeftMouseButton)
	{
		if (bDown) Answer(Table.Down());
		else Table.Up();
	}
	else if (Button == EKeys::RightMouseButton && bDown) Table.RightClick();
	return true;
}

bool UArcTable::HandleWheel(float Delta)
{
	if (!Takes()) return false;
	if (FMath::IsNearlyZero(Delta)) return true;
	bPad = false;
	if (AArcHUD* Pages = Book()) Pages->MoveBag(0, Delta > 0.f ? -1 : 1);
	else Table.Do(ArcTable::EAct::Size, Delta > 0.f ? 101 : 99);
	return true;
}

// ------------------------------------------------------------------------------------------------
// L'établi
// ------------------------------------------------------------------------------------------------

AArcEtabli::AArcEtabli()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	Turning = CreateDefaultSubobject<USceneComponent>(TEXT("Tourne"));
	Turning->SetupAttachment(RootComponent);
	Turning->SetRelativeRotation(FRotator(0.f, -90.f, 0.f)); // les modèles regardent vers +Y
	Block = CreateDefaultSubobject<UBoxComponent>(TEXT("Obstacle"));
	Block->SetupAttachment(RootComponent);
	Block->SetBoxExtent(FVector(75.f, 95.f, 60.f));
	Block->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
	Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Block->SetCanEverAffectNavigation(false);
}

AArcEtabli* AArcEtabli::Spawn(UWorld* W, const FVector& Ground, float Yaw, bool bSolid)
{
	if (!W) return nullptr;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArcEtabli* A = W->SpawnActor<AArcEtabli>(StaticClass(), FTransform(FRotator(0.f, Yaw, 0.f), Ground), P);
	if (!A) return nullptr;
	if (bSolid)
	{
		A->Block->SetCollisionObjectType(ECC_WorldStatic);
		A->Block->SetCollisionResponseToAllChannels(ECR_Ignore);
		A->Block->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		A->Block->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}

	A->Shown = UArcForge::BuildMesh(A, ArcTable::Melt(ArcTable::Bench(), 0.11)); // la même pâte que les armes
	if (A->Shown)
	{
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(A);
		M->SetStaticMesh(A->Shown);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetGenerateOverlapEvents(false);
		M->SetCanEverAffectNavigation(false);
		M->SetupAttachment(A->Turning);
		M->SetRelativeScale3D(FVector(1.f, 2.6f, 1.f)); // la pâte est mince : une table a de la profondeur
		M->SetMaterial(0, UMaterialInstanceDynamic::Create(UArcModel::Clay(), M));
		M->RegisterComponent();
	}
	return A;
}

AArcEtabli* AArcEtabli::Near(const AArcHero& H)
{
	const UArcTable* T = UArcTable::Get(&H);
	const AArcPlayerController* PC = Cast<AArcPlayerController>(H.GetController());
	AArcEtabli* Best = nullptr;
	float Closest = BenchReach;
	for (TActorIterator<AArcEtabli> It(H.GetWorld()); It; ++It)
	{
		const float D = float(FVector::Dist2D(H.GetActorLocation(), It->GetActorLocation()));
		if (D < Closest && FMath::Abs(It->GetActorLocation().Z - H.GetFeetZ()) < 150.f) { Closest = D; Best = *It; }
	}
	return Best && T && T->CanOpen(PC, Best->Mode) ? Best : nullptr;
}

bool AArcEtabli::Press(const AArcHero& H)
{
	const AArcEtabli* A = Near(H);
	UArcTable* T = A ? UArcTable::Get(&H) : nullptr;
	return T && T->Open(Cast<AArcPlayerController>(H.GetController()), A->Mode);
}
