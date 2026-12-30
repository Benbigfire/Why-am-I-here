#include "ArcParole.h"
#include "Arcanes.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcModel.h"
#include "ArcPlayerController.h"
#include "ArcQuetes.h"
#include "ArcTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	const TCHAR* const TalkStandIn = TEXT("bandit_revolver");

	FString TalkText(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
	FString TalkFile() { return FPaths::ProjectContentDir() / TEXT("Arc/Textes/dialogues.txt"); }
}

// ------------------------------------------------------------------------------------------------
// Celui à qui l'on parle
// ------------------------------------------------------------------------------------------------

AArcHabitant::AArcHabitant()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	Turning = CreateDefaultSubobject<USceneComponent>(TEXT("Tourne"));
	Turning->SetupAttachment(RootComponent);
}

AArcHabitant* AArcHabitant::Spawn(UWorld* W, FName InId, const FString& Model, const FVector& Ground, float Yaw)
{
	if (!W) return nullptr;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArcHabitant* A = W->SpawnActor<AArcHabitant>(StaticClass(), FTransform(FRotator(0.f, Yaw, 0.f), Ground), P);
	if (!A) return nullptr;
	A->Id = InId;
	A->Body = UArcModel::Build(A, A->Turning, *Model);
	if (!A->Body)
	{
		UE_LOG(LogArcanes, Display, TEXT("Paroles : modele %s pas importe, un bandit prend sa place"), *Model);
		A->Body = UArcModel::Build(A, A->Turning, TalkStandIn);
		if (UStaticMeshComponent* Gun = A->Body ? A->Body->Piece(TEXT("arme")) : nullptr) Gun->SetVisibility(false);
	}
	return A;
}

void AArcHabitant::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const UArcParole* Talk = UArcParole::Get(this);
	const bool bMe = Talk && Talk->GetNear() == this, bSpeaks = bMe && Talk->IsTalking();

	// il se tourne vers celui qui approche, puis reprend sa place
	float Want = 0.f;
	const APlayerController* PC = bMe ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (const APawn* P = PC ? PC->GetPawn() : nullptr)
	{
		const FVector To = GetActorTransform().InverseTransformVectorNoScale(P->GetActorLocation() - GetActorLocation());
		Want = FMath::RadiansToDegrees(FMath::Atan2(float(To.Y), float(To.X)));
	}
	Turning->SetRelativeRotation(FMath::RInterpTo(Turning->GetRelativeRotation(), FRotator(0.f, Want, 0.f), DeltaSeconds, 6.f));

	if (!Body) return;
	FArcPose Pose;
	Pose.Face = bSpeaks ? EArcFace::Content : EArcFace::Neutre;
	// un petit élan au début de chaque bulle
	const float Age = bSpeaks ? Talk->GetAge() : 1.f;
	Pose.Back = Age < 0.45f ? 0.35f * FMath::Sin(Age / 0.45f * PI) : 0.f;
	Body->Animate(DeltaSeconds, Pose);
}

// ------------------------------------------------------------------------------------------------
// La conversation
// ------------------------------------------------------------------------------------------------

UArcParole* UArcParole::Get(const UObject* Context)
{
	const UWorld* W = Context ? Context->GetWorld() : nullptr;
	return W ? W->GetSubsystem<UArcParole>() : nullptr;
}

TStatId UArcParole::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UArcParole, STATGROUP_Tickables);
}

void UArcParole::Load()
{
	const FString File = TalkFile();
	const FDateTime Now = IFileManager::Get().GetTimeStamp(*File);
	if (bLoaded && Now == Stamp) return;
	TArray<uint8> Raw;
	const bool bRead = FFileHelper::LoadFileToArray(Raw, *File);
	if (!bRead && bLoaded) return; // en train d'être enregistré : on garde les textes d'avant, et on réessaiera
	bLoaded = true;
	Stamp = Now;
	Book = ArcParole::Read(std::string(reinterpret_cast<const char*>(Raw.GetData()), size_t(Raw.Num())));
	if (!bRead) Book.Notes.push_back("le fichier est introuvable");
	UE_LOG(LogArcanes, Display, TEXT("Paroles : %d personnages, %d remarques"), int32(Book.Speakers.size()), int32(Book.Notes.size()));
	for (size_t i = 0; i < Book.Notes.size(); ++i)
	{
		const FString Note = TalkText(Book.Notes[i]);
		UE_LOG(LogArcanes, Warning, TEXT("dialogues.txt, %s"), *Note);
#if !UE_BUILD_SHIPPING
		AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
		if (G && i < 3) G->MulticastFeed(TEXT("dialogues.txt, ") + Note, FLinearColor(1.f, 0.6f, 0.35f));
#endif
	}
}

const ArcParole::FSpeaker* UArcParole::SpeakerOf(const AArcHabitant& Who) const
{
	return Book.Find(ArcParole::Lower(std::string(TCHAR_TO_UTF8(*Who.GetId().ToString()))));
}

void UArcParole::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* W = GetWorld();
	const AArcGameMode* GM = W ? W->GetAuthGameMode<AArcGameMode>() : nullptr;
	const AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	const AArcPlayerController* PC = GM && G && GM->IsSolo() ? Cast<AArcPlayerController>(W->GetFirstPlayerController()) : nullptr;
	const AArcHero* H = PC ? PC->GetHero() : nullptr;
	const bool bCalm = H && !H->IsDead() && !H->IsOverboard() && (G->Phase == EArcPhase::Intermission || G->Phase == EArcPhase::Descent);
	if (IsTalking())
	{
		if (!bCalm || FVector::Dist2D(H->GetActorLocation(), Near->GetActorLocation()) > ArcParole::Leave) Stop();
		return;
	}
	Stop(); // celui qui parlait a disparu
	AArcHabitant* Best = nullptr;
	float Closest = ArcParole::Reach;
	if (bCalm) for (TActorIterator<AArcHabitant> It(W); It; ++It)
	{
		const float D = float(FVector::Dist2D(H->GetActorLocation(), It->GetActorLocation()));
		if (D < Closest && !It->IsHidden() && FMath::Abs(It->GetActorLocation().Z - H->GetFeetZ()) < 150.f) { Closest = D; Best = *It; }
	}
	if (Best && Best != Near.Get()) Load();
	const UArcQuetes* Quests = UArcQuetes::Get(this);
	Near = Best && (SpeakerOf(*Best) || (Quests && Quests->HasWords(Best->GetId()))) ? Best : nullptr;
}

bool UArcParole::Press(AArcHero& H)
{
	AArcHabitant* Who = Near.Get();
	if (!Who || H.IsDead() || H.IsChoosing()) return false;
	const double Now = GetWorld()->GetTimeSeconds();
	if (Scene.IsOn())
	{
		Scene.Press(Now);
		Remember();
		return true;
	}
	if (Scene.IsResting(Now)) return true;
	Load();
	const AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>();
	UArcQuetes* Quests = UArcQuetes::Get(this);
	if (const ArcQuete::FCue Cue = Quests ? Quests->CueFor(Who->GetId(), true) : ArcQuete::FCue(); Cue.Quest)
	{
		H.StopFacing(Who->GetActorLocation());
		StartCue(*Who, Cue);
		return true;
	}
	const ArcParole::FSpeaker* S = SpeakerOf(*Who);
	int32& Turn = Turns.FindOrAdd(Who->GetId());
	const ArcParole::FTalk* T = S && GM ? ArcParole::Pick(*S, [GM](const std::string& Key) { return GM->HasHeard(FName(UTF8_TO_TCHAR(Key.c_str()))); }, Turn) : nullptr;
	// ce qu'il a de nouveau à raconter passe avant ses quêtes, ses quêtes avant ce qu'il répète
	if (!T || T->bAlways || GM->HasHeard(FName(UTF8_TO_TCHAR(ArcParole::KeyOf(*S, *T).c_str()))))
	{
		if (const ArcQuete::FCue Cue = Quests ? Quests->CueFor(Who->GetId(), false) : ArcQuete::FCue(); Cue.Quest)
		{
			H.StopFacing(Who->GetActorLocation());
			StartCue(*Who, Cue);
			return true;
		}
	}
	if (!T) return false;
	if (T->bAlways) ++Turn;
	CueQuest = NAME_None;
	H.StopFacing(Who->GetActorLocation());
	Scene.Start(*S, *T, Now);
	Remember();
	return true;
}

void UArcParole::StartCue(const AArcHabitant& Who, const ArcQuete::FCue& Cue)
{
	ArcParole::FSpeaker S;
	S.Name = TCHAR_TO_UTF8(*GetSpeakerName());
	ArcParole::FTalk T;
	T.Lines = Cue.Lines;
	T.bAlways = true; // rien à retenir ici : c'est la quête qui avance
	Scene.Start(S, T, GetWorld()->GetTimeSeconds());
	CueQuest = FName(UTF8_TO_TCHAR(Cue.Quest->Id.c_str()));
	CueMoment = Cue.Moment;
	Remember();
}

void UArcParole::Remember()
{
	if (Scene.IsLast() && !CueQuest.IsNone())
	{
		const FName Quest = CueQuest;
		CueQuest = NAME_None;
		UArcQuetes* Quests = UArcQuetes::Get(this);
		if (Quests && Near.IsValid()) Quests->Told(Quest, CueMoment, Near->GetId());
		return;
	}
	if (!Scene.IsLast() || Scene.Key.empty()) return;
	if (AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>()) GM->Hear(FName(UTF8_TO_TCHAR(Scene.Key.c_str())));
}

bool UArcParole::Stop()
{
	if (!Scene.IsOn()) return false;
	Scene.Stop(GetWorld()->GetTimeSeconds());
	CueQuest = NAME_None;
	return true;
}

FString UArcParole::GetSpeakerName() const
{
	if (Scene.IsOn()) return TalkText(Scene.Name);
	const ArcParole::FSpeaker* S = Near.IsValid() ? SpeakerOf(*Near) : nullptr;
	if (S) return TalkText(S->Name);
	const UArcQuetes* Quests = Near.IsValid() ? UArcQuetes::Get(this) : nullptr;
	return Quests ? Quests->NameOf(Near->GetId()) : FString();
}

FString UArcParole::GetLine() const
{
	return Scene.IsOn() ? TalkText(Scene.Lines[size_t(Scene.At)]) : FString();
}

float UArcParole::GetAge() const
{
	return float(GetWorld()->GetTimeSeconds() - Scene.Since);
}
