#include "ArcTelephone.h"
#include "Arcanes.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcIntro.h"
#include "ArcMenu.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"
#include "ArcQuetes.h"
#include "ArcSave.h"
#include "ArcSound.h"
#include "ArcTypes.h"
#include "Async/Async.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformTime.h"
#include "IImageWrapperModule.h"
#include "ImageUtils.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "UnrealClient.h"

/** Voit passer les entrées avant le jeu : elles marchent aussi pendant la pause. */
class FArcTelephoneInput : public IInputProcessor
{
public:
	explicit FArcTelephoneInput(UArcTelephone* InOwner) : Owner(InOwner) {}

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
	virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication& SlateApp, const FPointerEvent& E, const FPointerEvent* Gesture) override
	{
		return Owner.IsValid() && Owner->HandleWheel(E.GetWheelDelta());
	}
	virtual const TCHAR* GetDebugName() const override { return TEXT("ArcTelephone"); }

private:
	TWeakObjectPtr<UArcTelephone> Owner;
};

namespace
{
	FString PhoneText(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
	FString PhoneTexts() { return FPaths::ProjectContentDir() / TEXT("Arc/Textes/telephone.txt"); }
	FString PhoneImages() { return FPaths::ProjectContentDir() / TEXT("Arc/Telephone"); }
}

// ------------------------------------------------------------------------------------------------
// Le recevoir, le sortir, le ranger
// ------------------------------------------------------------------------------------------------

UArcTelephone* UArcTelephone::Get(const UObject* Context)
{
	const UWorld* W = Context ? Context->GetWorld() : nullptr;
	UGameInstance* GI = W ? W->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UArcTelephone>() : nullptr;
}

bool UArcTelephone::IsOpen(const UObject* Context)
{
	const UArcTelephone* T = Get(Context);
	return T && T->bOpen;
}

void UArcTelephone::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	FModuleManager::Get().LoadModule(TEXT("ImageWrapper")); // ici, sur le fil du jeu : les images sont lues sur un autre
	if (FSlateApplication::IsInitialized())
	{
		Input = MakeShared<FArcTelephoneInput>(this);
		FSlateApplication::Get().RegisterInputPreProcessor(Input);
	}
}

void UArcTelephone::Deinitialize()
{
	if (Input.IsValid() && FSlateApplication::IsInitialized()) FSlateApplication::Get().UnregisterInputPreProcessor(Input);
	Input.Reset();
	for (TPair<FString, TFuture<TSharedPtr<FImage>>>& P : Coming) P.Value.Wait();
	Coming.Empty();
	Pictures.Empty();
	Super::Deinitialize();
}

void UArcTelephone::Give()
{
	if (bHas) return;
	bHas = true;
	Keep();
	const UWorld* W = GetWorld();
	const AArcPlayerController* PC = W ? Cast<AArcPlayerController>(W->GetFirstPlayerController()) : nullptr;
	AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	if (G) G->MulticastFeed(PC && PC->IsUsingGamepad() ? TEXT("Un téléphone ! Clic du stick droit pour le sortir") : TEXT("Un téléphone ! Touche O pour le sortir"), FLinearColor(1.f, 0.85f, 0.4f));
}

bool UArcTelephone::TakesStick(const UObject* Context)
{
	const UArcTelephone* Phone = Get(Context);
	const UWorld* W = Phone ? Phone->GetWorld() : nullptr;
	const AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	const AArcGameMode* GM = W ? W->GetAuthGameMode<AArcGameMode>() : nullptr;
	return Phone && Phone->Has() && G && GM && GM->IsSolo() && (G->Phase == EArcPhase::Intermission || G->Phase == EArcPhase::Descent);
}

bool UArcTelephone::Open(AArcPlayerController* PC)
{
	UWorld* W = PC ? PC->GetWorld() : nullptr;
	const AArcGameMode* GM = W ? W->GetAuthGameMode<AArcGameMode>() : nullptr;
	const AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	AArcHero* H = PC ? PC->GetHero() : nullptr;
	if (!bHas || bOpen || !GM || !G || !H || !GM->IsSolo() || H->IsDead() || H->IsOverboard() || H->IsJumping() || H->NeedsClassChoice() || H->IsChoosing()) return false;
	if (W->IsPaused() || UArcMenu::IsOpen(PC) || AArcIntro::IsPlaying(W)) return false;
	if (G->Phase != EArcPhase::Intermission && G->Phase != EArcPhase::Descent) return false; // pas pendant un combat

	TArray<uint8> Raw;
	FFileHelper::LoadFileToArray(Raw, *PhoneTexts());
	const ArcTel::FBook Book = ArcTel::Read(std::string(reinterpret_cast<const char*>(Raw.GetData()), size_t(Raw.Num())));
	for (const std::string& N : Book.Notes)
	{
		const FString Note = PhoneText(N);
		UE_LOG(LogArcanes, Warning, TEXT("telephone.txt, %s"), *Note);
	}
	std::set<std::string> Trails;
	if (UArcQuetes* Q = UArcQuetes::Get(PC))
	{
		Q->Load();
		for (const ArcTel::FPost& P : Book.Posts) if (!P.Trail.empty() && Q->CanStart(FName(*PhoneText(P.Trail)))) Trails.insert(P.Trail);
	}
	Feed.Open(Book, Liked, FPlatformTime::Cycles(), Dark, Trails);
	Missing.Reset(); // une image ajoutée depuis la dernière fois
	Player = PC;
	Who = H;
	bPad = PC->IsUsingGamepad();
	Stick[0] = Stick[1] = 0.f;
	MouseAt = FVector2D(-1.0, -1.0);
	Last = FPlatformTime::Seconds();
	// une touche tenue en le sortant ne doit pas rester enfoncée
	PC->FlushPressedKeys();
	H->ClearMoveTarget();
	H->SetStickMove(FVector2D::ZeroVector);
	H->SetAttackHeld(false);
	bOpen = true;
	UGameplayStatics::SetGamePaused(PC, true);
	return true;
}

void UArcTelephone::Close()
{
	if (!bOpen) return;
	bOpen = false;
	Pictures.Empty(); // rendues à la mémoire ; les lectures en cours finiront et seront oubliées à la prochaine ouverture
	if (Liked != Feed.Liked || Dark != Feed.GetSeen()) { Liked = Feed.Liked; Dark = Feed.GetSeen(); Keep(); }
	if (AArcPlayerController* PC = Player.Get())
	{
		PC->FlushPressedKeys();
		UGameplayStatics::SetGamePaused(PC, false);
	}
}

void UArcTelephone::Keep()
{
	const UWorld* W = GetWorld();
	if (AArcGameMode* GM = W ? W->GetAuthGameMode<AArcGameMode>() : nullptr) GM->KeepWest();
}

void UArcTelephone::StoreTo(FArcSavedRun& Run) const
{
	Run.bPhone = bHas;
	Run.PhoneDark = bOpen ? Feed.GetSeen() : Dark;
	for (const std::string& Id : bOpen ? Feed.Liked : Liked) Run.PhoneLiked.Add(FName(*PhoneText(Id)));
}

void UArcTelephone::Restore(const FArcSavedRun* From)
{
	Close();
	bHas = From && From->bPhone;
	Dark = From ? FMath::Max(0, From->PhoneDark) : 0;
	Liked.clear();
	if (From) for (const FName Id : From->PhoneLiked) Liked.insert(std::string(TCHAR_TO_UTF8(*Id.ToString().ToLower())));
}

// ------------------------------------------------------------------------------------------------
// À chaque image
// ------------------------------------------------------------------------------------------------

const ArcTel::FFeed* UArcTelephone::Refresh(const UObject* Context, float Wide, const FVector2D* Mouse, const ArcTel::FMeasure& Measure, float MeasureKey)
{
	if (!bOpen) return nullptr;
	const AArcHero* H = Who.Get();
	if (!H || H->IsDead() || !Player.IsValid() || H->GetWorld() != (Context ? Context->GetWorld() : nullptr)) { Close(); return nullptr; } // la carte a changé
	if (!UGameplayStatics::IsGamePaused(H)) UGameplayStatics::SetGamePaused(H, true);
	if (!Takes()) Stick[0] = Stick[1] = 0.f; // la fenêtre n'est plus devant : le stick ne dira pas qu'on l'a lâché
	LastWide = Wide;
	if (Mouse) MouseAt = *Mouse;
	const double Now = FPlatformTime::Seconds();
	const float Dt = float(FMath::Clamp(Now - Last, 0.0, 0.1)); // au temps réel : le jeu est en pause
	Last = Now;
	Feed.Stick(-(FMath::Abs(Stick[0]) > FMath::Abs(Stick[1]) ? Stick[0] : Stick[1]));
	if (const UArcMenu* Options = UArcMenu::Get(Context)) Feed.bFlash = Options->WantsPhoneFlash();
	Feed.TextSize = ArcConfort::Now().Text;
	Feed.Tick(Dt, Measure, MeasureKey);
	if (Feed.TakeCry()) ArcSound::Cue2D(Context, TEXT("telephone_cri")); // au volume du jeu ; muet tant qu'il n'est pas importé
	// le bout du noir : une quête, ou plus tard la carte noire, peut attendre ce signal
	if (Feed.TakeDeep()) if (UArcQuetes* Q = UArcQuetes::Get(Context)) Q->Signal(TEXT("telephone_noir"));
	Fetch();
	return &Feed;
}

void UArcTelephone::Fetch()
{
	TSet<FString> Want;
	for (const std::string& F : Feed.Wanted()) Want.Add(PhoneText(F));
	for (auto It = Pictures.CreateIterator(); It; ++It) if (!Want.Contains(It.Key())) It.RemoveCurrent();
	for (auto It = Coming.CreateIterator(); It; ++It)
	{
		if (!It.Value().IsReady()) continue;
		const FString File = It.Key();
		const TSharedPtr<FImage> Read = It.Value().Get();
		It.RemoveCurrent();
		if (!Want.Contains(File)) continue; // déjà passée
		UTexture2D* T = Read.IsValid() ? FImageUtils::CreateTexture2DFromImage(*Read) : nullptr;
		if (!T)
		{
			Missing.Add(File);
			UE_LOG(LogArcanes, Warning, TEXT("Telephone : image %s absente ou illisible"), *File);
			continue;
		}
		T->AddressX = TA_Clamp;
		T->AddressY = TA_Clamp;
		T->UpdateResource();
		Pictures.Add(File, T);
	}
	for (const FString& File : Want)
	{
		if (Pictures.Contains(File) || Coming.Contains(File) || Missing.Contains(File)) continue;
		Coming.Add(File, Async(EAsyncExecution::ThreadPool, [Path = PhoneImages() / File]() -> TSharedPtr<FImage>
		{
			TArray64<uint8> Raw;
			TSharedPtr<FImage> Out = MakeShared<FImage>();
			if (!FFileHelper::LoadFileToArray(Raw, *Path, FILEREAD_Silent) || !FImageUtils::DecompressImage(Raw.GetData(), Raw.Num(), *Out)) return nullptr;
			return Out;
		}));
	}
}

UTexture2D* UArcTelephone::Picture(const std::string& File) const
{
	const TObjectPtr<UTexture2D>* T = Pictures.Find(PhoneText(File));
	return T ? T->Get() : nullptr;
}

// ------------------------------------------------------------------------------------------------
// Entrées
// ------------------------------------------------------------------------------------------------

bool UArcTelephone::Takes() const
{
	if (!bOpen) return false;
	const UGameViewportClient* VC = GetGameInstance() ? GetGameInstance()->GetGameViewportClient() : nullptr;
	return VC && VC->Viewport && VC->Viewport->HasFocus();
}

void UArcTelephone::Like(int32 Item)
{
	Feed.Like(Item); // -1, rien sous la souris : sans effet
}

void UArcTelephone::Trail(int32 Item)
{
	const std::string Id = Feed.Follow(Item);
	if (Id.empty()) return;
	if (UArcQuetes* Q = UArcQuetes::Get(Player.Get())) Q->Start(FName(*PhoneText(Id)));
}

void UArcTelephone::Away()
{
	if (!Feed.IsHeld()) Close(); // pris sur le carré noir : deux secondes, et il le rend
}

bool UArcTelephone::HandleKey(const FKeyEvent& E)
{
	if (!Takes()) return false;
	const FKey K = E.GetKey();
	if (!K.IsGamepadKey() && E.IsAltDown()) return false; // Alt+Entrée, Alt+F4 : à Windows et au jeu
	bPad = K.IsGamepadKey();
	if (bPad) ArcPad::Seen(E.GetInputDeviceId());
	// ce qui se répète en tenant
	if (K == EKeys::Down || K == EKeys::PageDown || K == EKeys::S || K == EKeys::Gamepad_DPad_Down || K == EKeys::Gamepad_RightShoulder) Feed.Step(1);
	else if (K == EKeys::Up || K == EKeys::PageUp || K == EKeys::W || K == EKeys::Z || K == EKeys::Gamepad_DPad_Up || K == EKeys::Gamepad_LeftShoulder) Feed.Step(-1);
	if (E.IsRepeat()) return true;
	if (K == EKeys::SpaceBar || K == EKeys::Enter || K == EKeys::Gamepad_FaceButton_Bottom) Like(Feed.Looked());
	else if (K == EKeys::E || K == EKeys::Gamepad_FaceButton_Left) Trail(Feed.Looked());
	else if (K == EKeys::Escape || K == EKeys::O || K == EKeys::BackSpace || K == EKeys::Gamepad_FaceButton_Right || K == EKeys::Gamepad_RightThumbstick || K == EKeys::Gamepad_Special_Right || K == EKeys::Gamepad_Special_Left) Away();
	return true;
}

bool UArcTelephone::HandleAnalog(const FAnalogInputEvent& E)
{
	if (!Takes()) return false;
	const FKey K = E.GetKey();
	const float V = E.GetAnalogValue();
	if (K == EKeys::Gamepad_LeftY) Stick[0] = V;
	else if (K == EKeys::Gamepad_RightY) Stick[1] = V;
	if (K.IsGamepadKey() && FMath::Abs(V) > 0.5f) { bPad = true; ArcPad::Seen(E.GetInputDeviceId()); }
	return true;
}

void UArcTelephone::MouseMoved(const FVector2D& Delta)
{
	if (Takes() && Delta.SizeSquared() > 4.0) bPad = false;
}

bool UArcTelephone::HandleMouse(const FKey& Button, bool bDown)
{
	if (!Takes()) return false;
	bPad = false;
	if (!bDown || Button != EKeys::LeftMouseButton) return true;
	if (Feed.IsButton(float(MouseAt.X), float(MouseAt.Y), LastWide)) Away();
	else if (const int32 Lead = Feed.TrailAt(float(MouseAt.X), float(MouseAt.Y), LastWide); Lead >= 0) Trail(Lead);
	else Like(Feed.HeartAt(float(MouseAt.X), float(MouseAt.Y), LastWide));
	return true;
}

bool UArcTelephone::HandleWheel(float Delta)
{
	if (!Takes()) return false;
	bPad = false;
	if (!FMath::IsNearlyZero(Delta)) Feed.Wheel(-Delta);
	return true;
}
