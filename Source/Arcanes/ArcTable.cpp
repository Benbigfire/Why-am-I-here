#include "ArcTable.h"
#include "ArcArena.h"
#include "ArcClay.h"
#include "ArcForge.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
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
		return Owner.IsValid() && Owner->HandleWheel(E.GetWheelDelta(), E.IsShiftDown());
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

	// les quêtes demandent des objets, et le sac ouvre la table
	FArcCraft& Craft = UArcQuetes::Craft();
	Craft.Has = [](const UObject* Context, FName Form) { const UArcForge* F = TableForge(Context); return F && F->Find(Form) != INDEX_NONE; };
	Craft.Take = [](const UObject* Context, FName Form) { if (UArcForge* F = TableForge(Context)) F->Remove(F->Find(Form)); };
	Craft.Open = [](AArcPlayerController* PC)
	{
		if (UArcTable* T = Get(PC)) T->Ask(PC);
	};
	Craft.List = [](const UObject* Context, int32& OutHeld)
	{
		TArray<FString> Out;
		OutHeld = INDEX_NONE;
		const UArcForge* F = TableForge(Context);
		if (!F) return Out;
		OutHeld = F->InHand();
		for (int32 i = 0; i < F->Num(); ++i) { const UArcForge::FItem I = F->Get(i); Out.Add(FString::Printf(TEXT("%s, niveau %d"), *I.Name, I.Level)); }
		return Out;
	};
}

void UArcTable::Deinitialize()
{
	if (Input.IsValid() && FSlateApplication::IsInitialized()) FSlateApplication::Get().UnregisterInputPreProcessor(Input);
	Input.Reset();
	UArcQuetes::Craft() = FArcCraft();
	Super::Deinitialize();
}

bool UArcTable::CanOpen(const AArcPlayerController* PC, EArcTableMode Mode) const
{
	const UWorld* W = PC ? PC->GetWorld() : nullptr;
	const AArcGameMode* GM = W ? W->GetAuthGameMode<AArcGameMode>() : nullptr;
	const AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	const AArcHero* H = PC ? PC->GetHero() : nullptr;
	if (bOpen || !GM || !G || !H || !GM->IsSolo() || H->IsDead() || H->NeedsClassChoice() || W->IsPaused() || UArcMenu::IsOpen(PC) || AArcIntro::IsPlaying(W)) return false;
	if (Mode == EArcTableMode::First) return true;
	return G->Floor >= ArcMap::OuestFloor && H->IsSettled() && TableCalm(*H);
}

bool UArcTable::Open(AArcPlayerController* PC, EArcTableMode Mode)
{
	if (!CanOpen(PC, Mode)) return false;
	AArcHero* H = PC->GetHero();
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
	Load(H->GetForge()->InHand());
	bOpen = true;
	UGameplayStatics::SetGamePaused(PC, true);
	return true;
}

void UArcTable::Ask(AArcPlayerController* PC)
{
	if (!PC || Open(PC)) return;
	AArcGameState* G = PC->GetWorld()->GetGameState<AArcGameState>();
	if (!G) return;
	G->MulticastFeed(G->Floor >= ArcMap::OuestFloor ? TEXT("Pas pendant un combat") : TEXT("La table sert à partir de la grande carte de l'Ouest"), FLinearColor(1.f, 0.7f, 0.4f));
}

void UArcTable::Load(int32 Now)
{
	const AArcHero* H = Hero();
	const UArcForge* Forge = H ? H->GetForge() : nullptr;
	if (!Forge) return;
	std::vector<ArcTable::FWeapon> Mine;
	for (int32 i = 0; i < Forge->Num(); ++i) Mine.push_back(Forge->Weapon(i));
	std::array<int, ArcTable::NumClay> Have{};
	if (const UArcSac* Sac = UArcSac::Of(H)) for (int32 c = 0; c < ArcTable::NumClay; ++c) Have[size_t(c)] = Sac->Count(c);
	const FArcClassDef* C = H->GetClassDef();
	Table.Open(C ? std::string(TCHAR_TO_UTF8(*C->Id.ToString().ToLower())) : std::string(), Mine, Have, Now, bFirst);
}

void UArcTable::Close()
{
	if (!bOpen) return;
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

	const double Now = FPlatformTime::Seconds();
	const float Dt = float(FMath::Clamp(Now - Last, 0.0, 0.1));
	Last = Now;
	Table.Layout(Wide, bPad);
	if (bPad)
	{
		const double Push = Stick.Size();
		if (Push > 0.2)
		{
			const FVector2D Move = Stick / Push * FMath::Square(FMath::Min(1.0, (Push - 0.2) / 0.75)) * 6.5 * Dt; // doux près du centre, pour poser juste
			Table.Nudge(Move.X, Move.Y);
		}
	}
	else if (Mouse && !Mouse->Equals(MouseAt, 0.05)) { MouseAt = *Mouse; Table.Point(Mouse->X, Mouse->Y); }
	Table.Tick(Dt);
	Table.Layout(Wide, bPad);
	return &Table;
}

// ------------------------------------------------------------------------------------------------
// Presser
// ------------------------------------------------------------------------------------------------

void UArcTable::Answer(ArcTable::EAsk What)
{
	if (!bOpen) return;
	if (What == ArcTable::EAsk::Press) Press();
	else if (What == ArcTable::EAsk::Leave) Close();
}

void UArcTable::Press()
{
	AArcHero* H = Hero();
	UArcForge* Forge = H ? H->GetForge() : nullptr;
	UArcSac* Sac = UArcSac::Of(H);
	if (!Forge) { Close(); return; }
	const int32 At = Table.Which();
	const bool bMelt = Table.IsMelting();
	if (!bMelt && At < 0 && Forge->Num() >= UArcForge::Most) { Table.Say("Tu as déjà six armes : refonds-en une."); return; }
	if (!bMelt && Table.IsSame()) { Forge->Equip(At); Close(); return; } // seulement changer d'arme

	// ce qui a été ajouté sort du sac, ce qui a été enlevé y retourne
	if (!bFirst && Sac)
	{
		const std::array<int, ArcTable::NumClay> New = ArcTable::Clay(Table.Weapon());
		std::array<int, ArcTable::NumClay> Old{};
		if (At >= 0 && At < Forge->Num()) Old = ArcTable::Clay(Forge->Weapon(At).Ps);
		int32 Cost[ArcPate::Colors] = {};
		for (int32 c = 0; c < ArcPate::Colors; ++c) Cost[c] = FMath::Max(0, New[size_t(c)] - Old[size_t(c)]);
		if (!Sac->Pay(Cost)) { Table.Say("Pas assez de pâte dans ton sac."); return; }
		for (int32 c = 0; c < ArcPate::Colors; ++c)
		{
			const int32 Back = Old[size_t(c)] - New[size_t(c)];
			const int32 Out = Back > 0 ? Back - Sac->Add(c, Back) : 0;
			if (Out > 0) AArcPate::Drop(H->GetWorld(), H->GetActorLocation(), c, Out); // le sac est plein : le reste tombe à ses pieds
		}
	}
	if (bMelt)
	{
		Forge->Remove(At);
		Load(INDEX_NONE);
		Table.Say("Refondue : la pâte est de retour dans ton sac.");
		return;
	}
	ArcTable::FWeapon W;
	W.Ps = Table.Weapon();
	W.Form = Table.Form();
	const int32 Slot = Forge->Put(At, W);
	Close();
	ArcSound::Play2D(H, EArcSfx::Anvil, 0.45f);
	if (AArcGameState* G = H->GetWorld()->GetGameState<AArcGameState>())
	{
		const UArcForge::FItem I = Forge->Get(Slot);
		G->MulticastFeed(FString::Printf(TEXT("%s : %s, niveau %d"), At >= 0 ? TEXT("Arme refaite") : TEXT("Nouvelle arme"), *I.Name, I.Level), FLinearColor(1.f, 0.85f, 0.4f));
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
	if (K.IsGamepadKey())
	{
		ArcPad::Seen(E.GetInputDeviceId());
		bPad = true;
		// ce qui se répète en tenant
		if (K == EKeys::Gamepad_LeftShoulder) Table.Do(EAct::Turn, 1);
		else if (K == EKeys::Gamepad_RightShoulder) Table.Do(EAct::Turn, -1);
		if (bAgain) return true;
		if (K == EKeys::Gamepad_FaceButton_Bottom) Answer(Table.PadA());
		else if (K == EKeys::Gamepad_FaceButton_Right) Answer(Table.PadB());
		else if (K == EKeys::Gamepad_FaceButton_Left) Table.Do(EAct::Color, 101);
		else if (K == EKeys::Gamepad_FaceButton_Top) Table.Do(EAct::Remove);
		else if (K == EKeys::Gamepad_LeftTrigger) Table.Do(EAct::Size, 99);
		else if (K == EKeys::Gamepad_RightTrigger) Table.Do(EAct::Size, 101);
		else if (K == EKeys::Gamepad_LeftThumbstick) Table.Do(EAct::Undo);
		else if (K == EKeys::Gamepad_RightThumbstick) Table.Do(EAct::Name);
		else if (K == EKeys::Gamepad_Special_Left) Table.Do(EAct::Weapon, 101);
		else if (K == EKeys::Gamepad_Special_Right) Answer(Table.Do(EAct::Press));
		else if (K == EKeys::Gamepad_DPad_Left) Table.PadPiece(-1);
		else if (K == EKeys::Gamepad_DPad_Right) Table.PadPiece(1);
		else if (K == EKeys::Gamepad_DPad_Up) Table.Do(EAct::Handle, 101);
		else if (K == EKeys::Gamepad_DPad_Down) Table.Do(EAct::Handle, 99);
		return true;
	}
	if (K == EKeys::LeftShift || K == EKeys::RightShift || E.IsAltDown()) return false; // Alt+Entrée, Alt+F4 : à Windows et au jeu
	bPad = false;
	static const FKey Pieces[5] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five };
	if (K == EKeys::E) Table.Do(EAct::Turn, E.IsShiftDown() ? 1 : -1);
	if (bAgain) return true;
	for (int32 i = 0; i < 5; ++i) if (K == Pieces[i]) Table.Do(EAct::Take, ArcTable::Boudin + i);
	if (K == EKeys::C) Table.Do(EAct::Color, 101);
	else if (K == EKeys::M) Table.Do(EAct::Handle, 101);
	else if (K == EKeys::X || K == EKeys::Delete || K == EKeys::BackSpace) Table.Do(EAct::Remove);
	else if (K == EKeys::Z) Table.Do(EAct::Undo);
	else if (K == EKeys::V) Table.Do(EAct::Clear);
	else if (K == EKeys::N) Table.Do(EAct::Name);
	else if (K == EKeys::Tab) Table.Do(EAct::Weapon, E.IsShiftDown() ? 99 : 101);
	else if (K == EKeys::Enter) Answer(Table.Do(EAct::Press));
	else if (K == EKeys::Escape || K == EKeys::T) Answer(Table.Do(EAct::Leave));
	return true;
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
	if (Button == EKeys::LeftMouseButton)
	{
		if (bDown) Answer(Table.Click());
		else Table.Release();
	}
	else if (Button == EKeys::RightMouseButton && bDown) Table.RightClick();
	return true;
}

bool UArcTable::HandleWheel(float Delta, bool bShift)
{
	if (!Takes()) return false;
	if (FMath::IsNearlyZero(Delta)) return true;
	bPad = false;
	if (bShift) Table.Do(ArcTable::EAct::Size, Delta > 0.f ? 101 : 99);
	else Table.Do(ArcTable::EAct::Turn, Delta > 0.f ? 1 : -1);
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
