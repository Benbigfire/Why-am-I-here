// Musique de l'étage, bruits lointains et réverbération. Voir AArcAmbience dans ArcSound.h.
#include "ArcSound.h"
#include "ArcEntremonde.h"
#include "ArcGameState.h"
#include "ArcIntro.h"
#include "ArcMapCore.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/ReverbEffect.h"
#include "Sound/SoundWave.h"

namespace ArcAmbiance
{
	constexpr int32 NumFloors = 5;
	/** Même ordre que les étages de la tour ; au-delà du cinquième, on recommence. */
	const TCHAR* const Whispers[NumFloors] = { TEXT("amb_egouts"), TEXT("amb_crypte"), TEXT("amb_forge"), TEXT("amb_galerie"), TEXT("amb_sommet") };

	constexpr float CalmLevel = 0.75f;      // sous les sons du jeu
	constexpr float BossLevel = 1.f;
	constexpr float DefeatLevel = 0.35f;
	constexpr float DuckLevel = 0.12f;      // le musicien joue
	constexpr float WhisperMin = 10.f, WhisperMax = 26.f;
	constexpr float WhisperNear = 1500.f, WhisperFar = 2600.f;

	// ----- L'entremonde : quatre morceaux faits pour se fondre l'un dans l'autre -----
	constexpr float BetweenLevel = 1.f;     // pas fort, mais présent
	constexpr float BetweenFade = 5.f;
	const TCHAR* const Between[] = { TEXT("entre_spirale"), TEXT("entre_nuit"), TEXT("entre_page"), TEXT("entre_couleurs") }; // ordre d'EMusic
	/** Vagues, bulles et gouttes, de temps en temps ; sur la page blanche, presque rien. */
	const TCHAR* Bubble(ArcEntremonde::EMusic M)
	{
		const int32 K = FMath::RandRange(0, 4);
		if (M == ArcEntremonde::EMusic::Page) return TEXT("entre_goutte");
		if (M == ArcEntremonde::EMusic::Night && K < 2) return TEXT("entre_goutte");
		return K < 4 ? TEXT("entre_bulle") : TEXT("entre_vague");
	}

	int32 FloorIndex(const AArcGameState& GS) { return GS.Floor >= ArcMap::VillageFloor ? 4 : /* dehors : le vent */ (FMath::Max(1, GS.Floor) - 1) % NumFloors; }
}

AArcAmbience::AArcAmbience()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true; // les volumes se règlent dans le menu pause
	// pas de TickInterval : il compte en temps de jeu, arrêté pendant la pause
	bReplicates = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AArcAmbience::BeginPlay()
{
	Super::BeginPlay();
	Loaded = ArcSound::Preload();
	// Réverbération de grande salle de pierre : longue queue, aigus absorbés.
	Reverb = NewObject<UReverbEffect>(this);
	Reverb->Density = 1.f;
	Reverb->Diffusion = 1.f;
	Reverb->Gain = 0.5f;
	Reverb->GainHF = 0.5f;
	Reverb->DecayTime = 3.4f;
	Reverb->DecayHFRatio = 0.55f;
	Reverb->ReflectionsGain = 1.2f;
	Reverb->ReflectionsDelay = 0.04f;
	Reverb->LateGain = 1.6f;
	Reverb->LateDelay = 0.06f;
	Reverb->AirAbsorptionGainHF = 0.994f;
	UGameplayStatics::ActivateReverbEffect(this, Reverb, TEXT("ArcDonjon"), 10.f, 0.7f, 1.5f);
}

void AArcAmbience::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = FPlatformTime::Seconds();
	if (Now >= NextMusic)
	{
		NextMusic = Now + 0.2;
		UpdateMusic();
	}
	if (!GetWorld()->IsPaused()) Whisper(DeltaSeconds);
}

void AArcAmbience::UpdateMusic()
{
	const AArcGameState* GS = GetWorld()->GetGameState<AArcGameState>();
	const float Volume = ArcSound::GetMusicVolume() * ArcSound::GetMaster();
	FString Want;
	const AArcEntremonde* Passage = AArcEntremonde::Get(GetWorld());
	const bool bColors = Playing == ArcAmbiance::Between[int32(ArcEntremonde::EMusic::Colors)];
	if (GS && Volume > 0.f && Passage) Want = ArcAmbiance::Between[int32(ArcEntremonde::Music(Passage->GetStep()))];
	else if (Volume > 0.f && bColors && IsValid(Track) && GS && GS->Phase != EArcPhase::Boss && GS->Floor >= ArcMap::VillageFloor) Want = Playing; // dans le désert, on la laisse finir
	else if (GS && Volume > 0.f && !AArcIntro::IsPlaying(GetWorld()))
	{
		// l'Ouest a sa musique (Art/musique/source/ouest.py) ; ses boss gardent celle du dernier étage de la tour
		if ((GS->Floor == ArcMap::VillageFloor || GS->Floor == ArcMap::OuestFloor) && GS->Phase != EArcPhase::Boss) Want = TEXT("ouest");
		else Want = FString::Printf(TEXT("etage%d%s"), ArcAmbiance::FloorIndex(*GS) + 1, GS->Phase == EArcPhase::Boss ? TEXT("_boss") : TEXT(""));
	}

	// il a passé l'envol : le morceau saute à la chute, pour que le boum reste à sa place
	const bool bFell = Passage && Passage->GetStep() == ArcEntremonde::EStep::Fall;
	const bool bJump = bFell && !bFalling && bColors && FMath::Abs(FPlatformTime::Seconds() - ColorsAt - ArcEntremonde::MusicAt(Passage->GetStep(), Passage->GetTime())) > 0.8;
	bFalling = bFell;

	const bool bBetween = Want.StartsWith(TEXT("entre_"));
	if (Want != Playing || bJump)
	{
		const bool bBoss = GS && GS->Phase == EArcPhase::Boss;
		if (IsValid(Track)) Track->FadeOut(bBoss ? 0.8f : bJump ? 0.4f : bBetween && Playing.StartsWith(TEXT("entre_")) ? ArcAmbiance::BetweenFade : 3.f, 0.f);
		Leaving = Track;
		Track = nullptr;
		Playing = Want;
		Level = -1.f;
		USoundWave* S = Want.IsEmpty() ? nullptr : LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Arc/Musique/MUS_%s.MUS_%s"), *Want, *Want), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (S)
		{
			S->bLooping = Want != ArcAmbiance::Between[int32(ArcEntremonde::EMusic::Colors)];
			Track = UGameplayStatics::CreateSound2D(this, S);
		}
		if (Track) Track->bIsUISound = true; // elle continue pendant les choix de sorts et la pause
	}
	if (!IsValid(Track)) return;

	const float Mood = ArcSound::IsDucked() ? ArcAmbiance::DuckLevel : GS->Phase == EArcPhase::Boss ? ArcAmbiance::BossLevel : bBetween ? ArcAmbiance::BetweenLevel
		: GS->Phase == EArcPhase::Defeat ? ArcAmbiance::DefeatLevel : ArcAmbiance::CalmLevel;
	const float Goal = Volume * Mood;
	if (Level < 0.f)
	{
		const float From = Passage && Playing == ArcAmbiance::Between[int32(ArcEntremonde::EMusic::Colors)] ? ArcEntremonde::MusicAt(Passage->GetStep(), Passage->GetTime()) : 0.f;
		ColorsAt = FPlatformTime::Seconds() - From;
		Track->FadeIn(GS->Phase == EArcPhase::Boss ? 0.6f : From > 0.f ? 0.4f : bBetween ? 2.f : 3.f, Goal, From);
	}
	else if (!FMath::IsNearlyEqual(Level, Goal, 0.001f)) Track->AdjustVolume(0.5f, Goal);
	Level = Goal;
}

void AArcAmbience::Whisper(float Dt)
{
	NextWhisper -= Dt;
	if (NextWhisper > 0.f) return;
	NextWhisper = FMath::FRandRange(ArcAmbiance::WhisperMin, ArcAmbiance::WhisperMax);
	const AArcGameState* GS = GetWorld()->GetGameState<AArcGameState>();
	if (const AArcEntremonde* Passage = AArcEntremonde::Get(GetWorld()))
	{
		const ArcEntremonde::EMusic M = ArcEntremonde::Music(Passage->GetStep());
		NextWhisper = M == ArcEntremonde::EMusic::Page ? FMath::FRandRange(9.f, 16.f) : FMath::FRandRange(4.f, 11.f);
		if (M != ArcEntremonde::EMusic::Colors) ArcSound::Cue2D(this, ArcAmbiance::Bubble(M), FMath::FRandRange(0.45f, 0.8f));
		return;
	}
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Hero = PC ? PC->GetPawn() : nullptr;
	// pendant un boss, on n'écoute que lui
	if (!GS || !Hero || GS->Phase == EArcPhase::Boss || AArcIntro::IsPlaying(GetWorld())) return;
	const FVector Off = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * FMath::FRandRange(ArcAmbiance::WhisperNear, ArcAmbiance::WhisperFar);
	ArcSound::Cue(this, ArcAmbiance::Whispers[ArcAmbiance::FloorIndex(*GS)], Hero->GetActorLocation() + Off, FMath::FRandRange(0.7f, 1.f), FMath::FRandRange(0.92f, 1.08f));
}

void AArcAmbience::EndPlay(const EEndPlayReason::Type Reason)
{
	if (IsValid(Track)) Track->Stop();
	UGameplayStatics::DeactivateReverbEffect(this, TEXT("ArcDonjon"));
	Super::EndPlay(Reason);
}
