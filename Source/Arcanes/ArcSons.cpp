// Les sons enregistrés (Art/sons) : table, choix de la prise, bruits de pas. Voir ArcSound.h.
#include "ArcSound.h"
#include "Components/AudioComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

namespace ArcSynth
{
	USoundAttenuation* Attenuation(); // ArcSound.cpp
}

namespace ArcSons
{
	struct FRow
	{
		const TCHAR* Name;
		int32 Takes;
		float Volume;
		float Reach;   // au-delà, le son baisse
		float Gap;     // écart minimal entre deux
	};
	const FRow Rows[] =
	{
#include "ArcSonsTable.inl"
	};

	struct FCue
	{
		const FRow* Row = nullptr;
		TArray<int32> Bag;     // les prises qui restent à tirer
		int32 Last = -1;
		double At = -10.0;
	};

	TMap<FName, FCue>& Cues()
	{
		static TMap<FName, FCue> Map;
		if (Map.Num() == 0)
		{
			for (const FRow& R : Rows) Map.Add(FName(R.Name)).Row = &R;
		}
		return Map;
	}

	FString Package(const FRow& R, int32 Take) { return FString::Printf(TEXT("/Game/Arc/Sons/SON_%s_%d"), R.Name, Take + 1); }
	FString Asset(const FRow& R, int32 Take) { return FString::Printf(TEXT("/Game/Arc/Sons/SON_%s_%d.SON_%s_%d"), R.Name, Take + 1, R.Name, Take + 1); }

	bool Imported()
	{
		static const bool bThere = FPackageName::DoesPackageExist(Package(Rows[0], 0));
		return bThere;
	}

	/** Comme un paquet de cartes : toutes les prises passent avant qu'une seule revienne. */
	int32 Draw(FCue& C)
	{
		if (C.Row->Takes < 2) return 0;
		// ces deux-là montent d'une note à chaque fois : dans l'ordre, puis on recommence
		if (FCString::Strcmp(C.Row->Name, TEXT("entre_boule")) == 0 || FCString::Strcmp(C.Row->Name, TEXT("entre_couleur")) == 0) return (C.Last + 1) % C.Row->Takes;
		if (C.Bag.Num() == 0)
		{
			for (int32 i = 0; i < C.Row->Takes; ++i) C.Bag.Add(i);
		}
		int32 At = FMath::RandRange(0, C.Bag.Num() - 1);
		if (C.Bag[At] == C.Last) At = (At + 1) % C.Bag.Num(); // paquet tout neuf : la dernière jouée ne passe pas en premier
		const int32 Take = C.Bag[At];
		C.Bag.RemoveAtSwap(At);
		return Take;
	}

	USoundAttenuation* AttenuationFor(float Reach)
	{
		static TMap<int32, USoundAttenuation*> Map;
		USoundAttenuation*& A = Map.FindOrAdd(int32(Reach));
		if (!A)
		{
			A = NewObject<USoundAttenuation>(GetTransientPackage());
			A->AddToRoot();
			A->Attenuation = ArcSynth::Attenuation()->Attenuation;
			A->Attenuation.AttenuationShapeExtents = FVector(Reach, 0.f, 0.f);
		}
		return A;
	}

	/** Volume : celui qui sort des enceintes, avant le réglage du joueur. */
	bool Play(const UObject* Ctx, FName Name, const FVector* At, float Volume, float Pitch, bool bRowVolume)
	{
		FCue* C = Cues().Find(Name);
		if (!C || !Imported()) return false;
		UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		if (!W || W->GetNetMode() == NM_DedicatedServer) return true;
		Volume *= ArcSound::GetMaster() * (bRowVolume ? C->Row->Volume : 1.f);
		const double Now = FPlatformTime::Seconds();
		if (Volume <= 0.f || Now - C->At < C->Row->Gap) return true;
		const int32 Take = Draw(*C);
		USoundBase* S = LoadObject<USoundBase>(nullptr, *Asset(*C->Row, Take), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!S) return false;
		C->Last = Take;
		C->At = Now;
		Pitch *= FMath::FRandRange(0.97f, 1.03f);
		if (At) UGameplayStatics::SpawnSoundAtLocation(W, S, *At, FRotator::ZeroRotator, Volume, Pitch, 0.f, AttenuationFor(C->Row->Reach));
		else UGameplayStatics::SpawnSound2D(W, S, Volume, Pitch);
		return true;
	}

	const TCHAR* const StepCues[] = { TEXT("pas_cuir"), TEXT("pas_pierre"), TEXT("pas_armure"), TEXT("pas_feutre") };
	const TCHAR* const StepNames[] = { TEXT("Cuir"), TEXT("Pierre"), TEXT("Armure"), TEXT("Feutré") };
	static_assert(UE_ARRAY_COUNT(StepCues) == ArcSound::NumStepStyles && UE_ARRAY_COUNT(StepNames) == ArcSound::NumStepStyles, "un son et un nom par style de pas");

	TAutoConsoleVariable<int32> CVarSteps(TEXT("Arc.Pas"), 0, TEXT("Bruits de pas : 0 cuir, 1 pierre, 2 armure, 3 feutré."));
	float MusicVolume = 0.75f;
	double DuckedUntil = 0.0;
}

namespace ArcSound
{
	bool Cue(const UObject* WorldContext, const TCHAR* Name, const FVector& At, float Volume, float Pitch)
	{
		return ArcSons::Play(WorldContext, Name, &At, Volume, Pitch, true);
	}

	bool Cue2D(const UObject* WorldContext, const TCHAR* Name, float Volume, float Pitch)
	{
		return ArcSons::Play(WorldContext, Name, nullptr, Volume, Pitch, true);
	}

	bool Recorded(const UObject* WorldContext, EArcSfx Sfx, const FVector* At, float Volume, float Pitch)
	{
		const TCHAR* Name = nullptr;
		switch (Sfx)
		{
		case EArcSfx::Zap: Name = TEXT("eclair"); break;
		case EArcSfx::Thunder: Name = TEXT("tonnerre"); break;
		case EArcSfx::Boom: Name = TEXT("explosion"); break;
		case EArcSfx::Whoosh: Name = TEXT("masse"); break;
		case EArcSfx::Arrow: Name = TEXT("arc"); break;
		case EArcSfx::Splash: Name = TEXT("gerbe"); break;
		case EArcSfx::Summon: Name = TEXT("apparition"); break;
		case EArcSfx::Gong: Name = TEXT("gong"); break;
		case EArcSfx::Thump: Name = TEXT("choc"); break;
		case EArcSfx::Anvil: Name = TEXT("bouclier"); break;
		case EArcSfx::Hit: Name = TEXT("coup"); break;
		case EArcSfx::HitHeavy: Name = TEXT("coup_lourd"); break;
		case EArcSfx::Kill: Name = TEXT("acheve"); break;
		default: return false;
		}
		// ces sons ont déjà leur volume à l'endroit où ils sont appelés
		return ArcSons::Play(WorldContext, Name, At, Volume, Pitch, false);
	}

	TSharedPtr<FStreamableHandle> Preload()
	{
		if (!ArcSons::Imported()) return nullptr;
		TArray<FSoftObjectPath> Paths;
		for (const ArcSons::FRow& R : ArcSons::Rows)
		{
			for (int32 i = 0; i < R.Takes; ++i) Paths.Add(FSoftObjectPath(ArcSons::Asset(R, i)));
		}
		return UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
	}

	void SetMusicVolume(float Volume) { ArcSons::MusicVolume = FMath::Clamp(Volume, 0.f, 1.f); }
	float GetMusicVolume() { return ArcSons::MusicVolume; }
	void Duck(float Seconds) { ArcSons::DuckedUntil = FMath::Max(ArcSons::DuckedUntil, FPlatformTime::Seconds() + Seconds); }
	bool IsDucked() { return FPlatformTime::Seconds() < ArcSons::DuckedUntil; }

	int32 GetStepStyle() { return FMath::Clamp(ArcSons::CVarSteps.GetValueOnGameThread(), 0, NumStepStyles - 1); }
	void SetStepStyle(int32 Style) { ArcSons::CVarSteps->Set((Style % NumStepStyles + NumStepStyles) % NumStepStyles, ECVF_SetByConsole); }
	const TCHAR* StepStyleName(int32 Style) { return ArcSons::StepNames[FMath::Clamp(Style, 0, NumStepStyles - 1)]; }
	const TCHAR* StepCue() { return ArcSons::StepCues[GetStepStyle()]; }

	void Step(const UObject* WorldContext, const FVector& At, bool bWet, float Volume)
	{
		const TCHAR* Name = bWet ? TEXT("pas_eau") : StepCue();
		if (!Cue(WorldContext, Name, At, Volume)) Play(WorldContext, EArcSfx::Step, At, 0.4f * Volume);
	}
}
