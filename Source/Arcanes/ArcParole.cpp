#include "ArcParole.h"
#include "ArcArena.h"
#include "ArcCheminCore.h"
#include "ArcFx.h"
#include "ArcIndiceCore.h"
#include "ArcOuest.h"
#include "ArcPassantCore.h"
#include "ArcRelics.h"
#include "ArcSound.h"
#include "ArcVillageCore.h"
#include "Arcanes.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcModel.h"
#include "ArcPlayerController.h"
#include "ArcQuetes.h"
#include "ArcSageCorps.h"
#include "ArcTypes.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWave.h"

namespace
{
	const TCHAR* const TalkStandIn = TEXT("bandit_revolver");

	constexpr double TalkBeat = 112.0 / 60.0;   // l'air du pianiste : 112 noires par minute
	constexpr float PianoFar = 3200.f;          // au-delà, on ne l'entend plus
	constexpr float MurmurFar = 950.f;
	constexpr int32 MurmurMost = 2;             // bulles à la fois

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

AArcHabitant* AArcHabitant::Spawn(UWorld* W, FName InId, const FString& Model, const FVector& Ground, float Yaw, ArcMap::EHabit InHabit)
{
	if (!W) return nullptr;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArcHabitant* A = W->SpawnActor<AArcHabitant>(StaticClass(), FTransform(FRotator(0.f, Yaw, 0.f), Ground), P);
	if (!A) return nullptr;
	A->Id = InId;
	A->Habit = InHabit;
	if (AArcArena::IsOuest())
	{
		const ArcMap::FMap& M = AArcArena::Plan();
		A->House = ArcChemin::HouseAt(M, float(Ground.X), float(Ground.Y));
		A->Place = A->House < 0 ? ArcParole::EPlace::Rue : FCStringAnsi::Strcmp(M.Houses[size_t(A->House)].Front, "western_eglise") == 0 ? ArcParole::EPlace::Eglise : ArcParole::EPlace::Maison;
	}
	A->Lift = InHabit == ArcMap::EHabit::Piano ? ArcVillage::StoolUp : 0.f;
	A->Turning->SetRelativeLocation(FVector(0.f, 0.f, A->Lift));
	A->Body = UArcModel::Build(A, A->Turning, *Model);
	if (!A->Body)
	{
		UE_LOG(LogArcanes, Display, TEXT("Paroles : modele %s pas importe, un bandit prend sa place"), *Model);
		A->Body = UArcModel::Build(A, A->Turning, TalkStandIn);
		if (UStaticMeshComponent* Gun = A->Body ? A->Body->Piece(TEXT("arme")) : nullptr) Gun->SetVisibility(false);
	}
	if (Model == TEXT("sage_plant"))
	{
		A->Sage = UArcSageCorps::Wear(A->Body);
		A->Tall = 1.3f; // sa grande feuille monte à 2,5 m, et il décolle
	}
	return A;
}

AArcHabitant* AArcHabitant::Voice(UWorld* W, FName InId)
{
	if (!W) return nullptr;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArcHabitant* A = W->SpawnActor<AArcHabitant>(StaticClass(), FTransform::Identity, P);
	if (!A) return nullptr;
	A->Id = InId;
	A->bVoice = true;
	A->SetActorTickEnabled(false);
	A->SetActorHiddenInGame(true);
	return A;
}

void AArcHabitant::Follow(const FVector& Ground, float InTall, ArcParole::EPlace InPlace, bool bHere)
{
	SetActorLocation(Ground);
	Tall = InTall;
	Place = InPlace;
	if (IsHidden() == bHere) SetActorHiddenInGame(!bHere);
}

void AArcHabitant::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;
	if (House >= 0 && AArcArena::IsOuest())
	{
		// jamais visible à travers sa maison : il apparaît avec l'intérieur
		const UArcOuest* West = UArcOuest::Get(GetWorld());
		const bool bHide = West && !West->IsInside(House);
		if (IsHidden() != bHide) SetActorHiddenInGame(bHide);
	}
	const UArcParole* Talk = UArcParole::Get(this);
	const bool bMe = Talk && Talk->GetNear() == this, bSpeaks = bMe && Talk->IsTalking();

	// il se tourne vers celui qui approche, puis reprend sa place
	float Want = 0.f;
	const bool bSeated = Habit == ArcMap::EHabit::Piano; // lui ne tourne que la tête
	const APlayerController* PC = bMe ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (const APawn* P = PC ? PC->GetPawn() : nullptr)
	{
		const FVector To = GetActorTransform().InverseTransformVectorNoScale(P->GetActorLocation() - GetActorLocation());
		Want = FMath::RadiansToDegrees(FMath::Atan2(float(To.Y), float(To.X)));
	}
	Turning->SetRelativeRotation(FMath::RInterpTo(Turning->GetRelativeRotation(), FRotator(0.f, bSeated ? 0.f : Want, 0.f), DeltaSeconds, 6.f));
	if (Habit == ArcMap::EHabit::Piano) PlayPiano(DeltaSeconds, !bSpeaks);

	if (!Body || IsHidden()) return;
	if (Sage) { Sage->Play(DeltaSeconds, bSpeaks); return; }
	FArcPose Pose;
	Pose.Face = bSpeaks ? EArcFace::Content : EArcFace::Neutre;
	// un petit élan au début de chaque bulle
	const float Age = bSpeaks ? Talk->GetAge() : 1.f;
	Pose.Back = Age < 0.45f ? 0.35f * FMath::Sin(Age / 0.45f * PI) : 0.f;
	Body->Animate(DeltaSeconds, Pose);
	if (bSeated)
	{
		const float Beat = float(FMath::Frac(Time * TalkBeat)), Half = float(FMath::Frac(Time * TalkBeat * 2.0));
		const auto Hit = [](float K) { return FMath::Exp(-7.f * K); }; // la main tombe d'un coup, et remonte doucement
		const float L = bSpeaks ? 0.f : Hit(Beat), R = bSpeaks ? 0.f : Hit(Half), Roam = 9.f * FMath::Sin(Time * 0.9f);
		Body->Pose(TEXT("jambe_g"), FRotator(38.f, 0.f, 0.f), FVector(21.f, 0.f, 4.f));
		Body->Pose(TEXT("jambe_d"), FRotator(38.f, 0.f, 0.f), FVector(21.f, 0.f, 4.f));
		Body->Pose(TEXT("bras_g"), FRotator(8.f - 15.f * L, Roam * 0.6f, 0.f));
		Body->Pose(TEXT("bras_d"), FRotator(8.f - 13.f * R, Roam, 0.f));
		Body->Pose(TEXT("tete"), FRotator(bMe ? 4.f : -10.f + 7.f * L, bMe ? FMath::Clamp(Want, -80.f, 80.f) : 0.f, 6.f * FMath::Sin(Time * TalkBeat * PI)));
	}
	else if (Habit == ArcMap::EHabit::Preche && !bSpeaks) Preach(DeltaSeconds);
}

void AArcHabitant::Preach(float)
{
	// la main monte vers l'étoile, par grandes bouffées ; la crosse bat la mesure
	const float K = FMath::Max(0.f, FMath::Sin(Time * 0.8f)), Slow = FMath::Sin(Time * 2.1f);
	Body->Pose(TEXT("bras_g"), FRotator(24.f + 105.f * K, 0.f, -18.f * K + 6.f * Slow * K));
	Body->Pose(TEXT("bras_d"), FRotator(6.f + 7.f * FMath::Max(0.f, Slow), 0.f, 0.f));
	Body->Pose(TEXT("tete"), FRotator(12.f * K - 4.f, 9.f * FMath::Sin(Time * 0.5f), 0.f));
}

void AArcHabitant::PlayPiano(float DeltaSeconds, bool bPlays)
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* P = PC ? PC->GetPawn() : nullptr;
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (!P || !G) return;
	const UArcOuest* West = AArcArena::IsOuest() ? UArcOuest::Get(GetWorld()) : nullptr;
	const bool bIn = House < 0 || !West || West->IsInside(House);
	const float D = float(FVector::Dist2D(P->GetActorLocation(), GetActorLocation()));
	// dedans, on l'entend bien ; dehors, à travers les murs
	const float Near = 1.f - FMath::SmoothStep(300.f, PianoFar, D);
	const float Want = G->Phase == EArcPhase::Fight ? 0.f : (bPlays ? 1.f : 0.25f) * (bIn ? 0.6f + 0.4f * Near : 0.4f * Near);
	Loud = FMath::FInterpConstantTo(Loud, Want, DeltaSeconds, 1.4f);
	if (!Air)
	{
		if (D > PianoFar) return;
		USoundBase* S = LoadObject<USoundBase>(nullptr, TEXT("/Game/Arc/Musique/MUS_piano_saloon.MUS_piano_saloon"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		Air = NewObject<UAudioComponent>(this);
		Air->bAutoActivate = false;
		Air->bAllowSpatialization = false; // le volume suit la distance, ci-dessus
		Air->SetupAttachment(RootComponent);
		Air->RegisterComponent();
		Air->SetSound(S);
	}
	if (!Air->Sound) return; // pas encore importé : il joue en silence
	const float Volume = Loud * ArcSound::GetMaster() * ArcSound::GetMusicVolume();
	Air->SetVolumeMultiplier(FMath::Max(Volume, 0.001f));
	if (Loud > 0.f && !Air->IsPlaying()) { Air->Play(); Time = 0.f; } // les mains repartent avec l'air
	else if (Loud <= 0.f && Air->IsPlaying()) Air->Stop();
	if (bIn && D < PianoFar && Loud > 0.f) ArcSound::Duck(0.6f);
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
	Murmur(H, bCalm);
	if (IsTalking())
	{
		if (!bCalm || Near->IsHidden() || FVector::Dist2D(H->GetActorLocation(), Near->GetActorLocation()) > ArcParole::Leave) Stop();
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
		const AArcHabitant& Them = *Who;
		const std::string Key = Scene.Key;
		const UArcRelicBag* Bag = H.GetRelics();
		Scene.Press(Now, Bag ? Bag->GetGold() : 0, [this, &H, &Them](const ArcParole::FAct& A) { Do(H, Them, A); });
		if (Scene.IsOn()) Remember();
		else if (AArcGameMode* GM = Key.empty() ? nullptr : GetWorld()->GetAuthGameMode<AArcGameMode>()) GM->Hear(FName(UTF8_TO_TCHAR(Key.c_str())));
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
	const std::string Clay = ClayFor(*Who);
	const ArcParole::FTalk* T = S && GM ? ArcParole::Pick(*S, [GM](const std::string& Key) { return GM->HasHeard(FName(UTF8_TO_TCHAR(Key.c_str()))); }, Turn, !Clay.empty()) : nullptr;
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
	Scene.Start(*S, *T, Now, Clay);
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

std::string UArcParole::ClayFor(const AArcHabitant& Who) const
{
	AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>();
	if (!GM || !AArcArena::IsOuest()) return std::string();
	// chacun a son tas à lui : son rang dans la banque, ou à défaut les lettres de son nom
	const std::string Id = ArcParole::Lower(std::string(TCHAR_TO_UTF8(*Who.GetId().ToString())));
	int Nth = 0;
	for (const char C : Id) Nth += C;
	for (int i = 0; i < ArcPassant::NumKinds; ++i) if (Id == ArcPassant::Bank[i].Id) Nth = i;
	const FVector At = Who.GetActorLocation();
	return ArcIndice::Clay(AArcArena::Plan(), float(At.X), float(At.Y), [GM](int Spot) { return GM->IsClayGone(Spot); }, Nth);
}

void UArcParole::Do(AArcHero& H, const AArcHabitant& Who, const ArcParole::FAct& A)
{
	UArcRelicBag* Bag = H.GetRelics();
	const FVector At = Who.GetActorLocation() + FVector(0.f, 0.f, 60.f);
	switch (A.Do)
	{
	case ArcParole::EAct::Payer: if (Bag) Bag->Pay(A.Num); break;
	case ArcParole::EAct::Recevoir: if (Bag) Bag->AddGold(A.Num); break;
	case ArcParole::EAct::Soin: H.Heal(H.GetMaxHealth() * A.Num / 100.f); break;
	case ArcParole::EAct::Bruit:
		ArcSound::Cue(this, UTF8_TO_TCHAR(A.What.c_str()), At);
		if (A.What == "pet") AArcFx::Burst(GetWorld(), At - FVector(0.f, 0.f, 20.f), 80.f, FLinearColor(0.55f, 0.75f, 0.2f), 0.5f); // on le voit aussi
		break;
	}
}

void UArcParole::Murmur(const AArcHero* H, bool bCalm)
{
	const double Now = GetWorld()->GetTimeSeconds();
	Bubbles.RemoveAll([&](const FBubble& B) { return !bCalm || !B.Who.IsValid() || B.Who->IsHidden() || Now - B.Since > B.Life || (IsTalking() && B.Who == Near); });
	if (!bCalm || !AArcArena::IsOuest() || Now < NextMurmur || Bubbles.Num() >= MurmurMost) return;
	NextMurmur = Now + FMath::FRandRange(0.8, 1.8);
	Load();
	AArcHabitant* Best = nullptr;
	const ArcParole::FSpeaker* Voice = nullptr;
	float Most = 0.f;
	for (TActorIterator<AArcHabitant> It(GetWorld()); It; ++It)
	{
		if (It->IsHidden() || (IsTalking() && Near == *It) || FVector::Dist2D(H->GetActorLocation(), It->GetActorLocation()) > MurmurFar) continue;
		const double* Then = Said.Find(It->GetId());
		if (Then && Now - *Then < (It->GetHabit() == ArcMap::EHabit::Preche ? 4.5 : 10.0)) continue;
		const ArcParole::FSpeaker* S = SpeakerOf(**It);
		const float Score = FMath::FRandRange(0.1f, 1.f);
		if (S && !S->Murmurs.empty() && Score > Most) { Most = Score; Best = *It; Voice = S; }
	}
	if (!Best) return;
	std::vector<const std::string*> Lines;
	for (const ArcParole::FMurmur& M : Voice->Murmurs) if (M.Place == ArcParole::EPlace::Partout || M.Place == Best->GetPlace()) Lines.push_back(&M.Line);
	Said.Add(Best->GetId(), Now);
	if (Lines.empty()) return;
	FBubble& B = Bubbles.AddDefaulted_GetRef();
	B.Who = Best;
	B.Line = TalkText(*Lines[size_t(FMath::RandRange(0, int32(Lines.size()) - 1))]);
	B.Since = Now;
	B.Life = 2.2f + 0.05f * B.Line.Len();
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
	if (!Scene.IsSaid() || Scene.Key.empty()) return;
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
