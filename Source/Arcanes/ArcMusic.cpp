#include "ArcMusic.h"
#include "ArcAbilities.h"
#include "ArcFx.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcHeroAnim.h"
#include "ArcProjectile.h"
#include "ArcRules.h"
#include "ArcSound.h"
#include "ArcStatusComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"

namespace ArcMusicData
{
	const FLinearColor Colors[] = { FLinearColor(1.f, 0.5f, 0.06f), FLinearColor(0.9f, 0.1f, 0.22f), FLinearColor(0.05f, 0.62f, 0.5f), FLinearColor(1.f, 0.78f, 0.12f) };
	/** Le morceau de chaque sort (Art/musique/source/musiques.py) et le temps où il fait taire le morceau de la guitare. */
	struct FTune { const TCHAR* Spell; const TCHAR* Name; float Seconds; };
	const FTune Tunes[] =
	{
		{ TEXT("accord"), TEXT("cucaracha"), 0.f },    // La Cucaracha : la fête, en boucle
		{ TEXT("notes"), TEXT("roi_montagne"), 0.f },  // Grieg, Dans l'antre du roi de la montagne, en boucle
		{ TEXT("danse"), TEXT("jarabe"), 9.3f },       // Jarabe tapatío
		{ TEXT("pinata"), TEXT("joie"), 6.f },         // Beethoven, l'Ode à la joie
		{ TEXT("piment"), TEXT("destin"), 4.8f },      // Beethoven, la Cinquième
		{ TEXT("grito"), TEXT("toccata"), 5.4f },      // Bach, Toccata en ré mineur
		{ TEXT("fiesta"), TEXT("cancan"), 7.3f },      // Offenbach, le Galop infernal
	};
	constexpr float LoopLevel = 0.5f, SoloLevel = 0.85f;
	constexpr float Hold = 1.4f; // un peu plus que deux coups de guitare
	constexpr float NoteReach = 1200.f;
}

UArcMusic::UArcMusic()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // seulement pendant qu'il y a de la musique
	SetIsReplicatedByDefault(true);
}

void UArcMusic::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UArcMusic, bAttack, COND_SkipOwner); // le joueur a déjà changé de mode chez lui
}

AArcHero* UArcMusic::Hero() const
{
	return Cast<AArcHero>(GetOwner());
}

bool UArcMusic::CanUse() const
{
	const AArcHero* H = Hero();
	const FArcClassDef* C = H && !H->NeedsClassChoice() ? H->GetClassDef() : nullptr;
	return C && C->Id == TEXT("musicien");
}

// ------------------------------------------------------------------------------------------------
// Les deux modes
// ------------------------------------------------------------------------------------------------

void UArcMusic::Switch()
{
	const AArcHero* H = Hero();
	if (!H || !CanUse() || H->IsDead()) return;
	const bool bOn = !bAttack;
	if (!H->HasAuthority()) SetAttack(bOn);
	ServerSetAttack(bOn); // le mode voulu, pas « l'autre » : les deux machines ne peuvent pas se croiser
}

void UArcMusic::ServerSetAttack_Implementation(bool bOn)
{
	if (CanUse() && bOn != bAttack) SetAttack(bOn);
}

void UArcMusic::OnRep_Attack()
{
	SetAttack(bAttack);
}

void UArcMusic::SetAttack(bool bOn)
{
	bAttack = bOn;
	AArcHero* H = Hero();
	if (!H || !CanUse()) return;
	ApplyTo(H->Kit);
	if (UArcHeroAnim* Anim = H->FindComponentByClass<UArcHeroAnim>()) Anim->Play(bAttack ? TEXT("mode_attaque") : TEXT("mode_soutien"));
	ArcSound::Play(this, EArcSfx::Guitar, H->GetActorLocation(), 0.5f, bAttack ? 0.75f : 1.5f);
	if (H->IsLocallyControlled()) Notes(GetWorld(), H->GetActorLocation(), 110.f, 5);
}

void UArcMusic::ApplyTo(FArcKit& Kit) const
{
	const FArcClassDef* C = Hero() ? Hero()->GetClassDef() : nullptr;
	if (!C || C->Id != TEXT("musicien") || !Kit.Abilities.IsValidIndex(0)) return;
	// Les deux modes ont les mêmes chiffres (dégâts, élément et cadence changés par les armes) : seule la manière change.
	FArcAbility& A = Kit.Abilities[0];
	A.Id = bAttack ? TEXT("notes") : TEXT("accord");
	A.Name = bAttack ? TEXT("Notes piquantes") : TEXT("Accord entraînant");
	A.Desc = bAttack ? TEXT("Des notes qui vont chercher les ennemis.") : TEXT("Donne du rythme à tous les alliés proches.");
	A.Form = bAttack ? EArcForm::Projectile : EArcForm::Chord;
	A.bHasSelfStatus = !bAttack;
}

FArcAbility UArcMusic::OtherMode() const
{
	FArcAbility A;
	A.Id = bAttack ? TEXT("accord") : TEXT("notes");
	return A;
}

bool UArcMusic::IsStrolling() const
{
	const AArcHero* H = Hero();
	return H && H->IsCasting() && H->GetCastAbility().Form == EArcForm::Chord;
}

float UArcMusic::Pace(const AArcCharacterBase& C, int32 Slot)
{
	// 15 % au plus : l'écart avec le serveur reste sous la tolérance de ServerCast
	return Slot == 0 && C.HasStatus(EArcStatus::Haste) ? 0.85f : 1.f;
}

bool UArcMusic::WantsChord() const
{
	const AArcHero* H = Hero();
	if (!H || bAttack || !CanUse()) return false;
	const float Radius = H->GetKit().Abilities[0].Radius;
	for (const AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), H->GetActorLocation(), Radius, 400.f))
	{
		if (!H->IsEnemyOf(C) && C->BaseSpeed > 0.f && C->GetStatus()->Remaining(EArcStatus::Haste) < 1.f) return true;
	}
	return false;
}

// ------------------------------------------------------------------------------------------------
// Jouer
// ------------------------------------------------------------------------------------------------

void UArcMusic::Strum(const FArcAbility& A)
{
	AArcHero* H = Hero();
	if (!H) return;
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), H->GetActorLocation(), A.Radius, 400.f))
	{
		if (!H->IsEnemyOf(C) && C->BaseSpeed > 0.f) C->AddStatus(A.SelfStatus, A.SelfStatusDur);
	}
}

void UArcMusic::Accompany(const FArcAbility& A)
{
	AArcHero* H = Hero();
	if (!H || !CanUse()) return;
	const float Radius = A.Form == EArcForm::Projectile ? 0.f : A.Form == EArcForm::Cone ? A.Range * 0.6f : A.Radius;
	const int32 Num = Radius <= 0.f ? 0 : A.Form == EArcForm::Chord ? 7 : 14;
	const FName Song = A.Form == EArcForm::Decoy && A.Element == EArcElement::Fire ? FName(TEXT("piment")) : A.Id;
	for (const ArcMusicData::FTune& T : ArcMusicData::Tunes)
	{
		if (Song == T.Spell) MulticastPlay(Radius, uint8(Num), T.Name, T.Seconds);
	}
	if (A.Id == TEXT("grito"))
	{
		if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastText(H->GetActorLocation() + FVector(0, 0, 200.f), TEXT("¡Ay ay ay!"), A.Color, true);
	}
}

void UArcMusic::MulticastPlay_Implementation(float Radius, uint8 Num, FName Tune, float Seconds)
{
	const AArcHero* H = Hero();
	if (!H || GetNetMode() == NM_DedicatedServer) return;
	if (Num > 0) Notes(GetWorld(), H->GetActorLocation(), Radius, Num);

	const double Now = GetWorld()->GetTimeSeconds();
	if (Seconds > 0.f)
	{
		if (IsValid(Solo)) Solo->FadeOut(0.12f, 0.f);
		Solo = ArcSound::Music(*Tune.ToString(), H->GetRootComponent(), ArcMusicData::SoloLevel);
		if (Solo) SoloUntil = Now + Seconds;
	}
	else
	{
		LastStrum = Now;
		if (LoopTune != Tune || !Loop)
		{
			if (Loop)
			{
				Loop->bAutoDestroy = true;
				Loop->FadeOut(0.2f, 0.f);
			}
			LoopTune = Tune;
			LoopVolume = 0.1f; // un son lancé à zéro peut être abandonné par le moteur
			Loop = ArcSound::Music(*Tune.ToString(), H->GetRootComponent(), LoopVolume * ArcMusicData::LoopLevel);
			if (Loop) Loop->bAutoDestroy = false; // on la met en pause et on la reprend
		}
		if (Loop && !Loop->IsPlaying()) Loop->Play();
		// morceau pas encore importé : au moins le bruit de la guitare
		if (!Loop) ArcSound::Play(this, EArcSfx::Guitar, H->GetActorLocation(), 0.3f);
	}
	SetComponentTickEnabled(true);
}

void UArcMusic::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const AArcHero* H = Hero();
	if (!H || H->IsDead() || !CanUse())
	{
		StopMusic(0.6f);
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bPlaying = Now - LastStrum < ArcMusicData::Hold;
	const float Target = bPlaying && Now >= SoloUntil ? 1.f : 0.f;
	LoopVolume = FMath::FInterpConstantTo(LoopVolume, Target, DeltaTime, Target > LoopVolume ? 5.f : 3.f);
	if (Loop)
	{
		const bool bSilent = LoopVolume <= 0.f;
		Loop->SetPaused(bSilent); // il reprend l'air où il l'a laissé
		if (!bSilent) Loop->SetVolumeMultiplier(LoopVolume * ArcMusicData::LoopLevel * ArcSound::GetMaster());
	}
	if (!bPlaying && LoopVolume <= 0.f && Now >= SoloUntil) SetComponentTickEnabled(false);
}

void UArcMusic::StopMusic(float Fade)
{
	for (UAudioComponent* C : { Loop.Get(), Solo.Get() })
	{
		if (!IsValid(C)) continue;
		C->SetPaused(false);
		C->bAutoDestroy = true;
		C->FadeOut(Fade, 0.f);
	}
	Loop = Solo = nullptr;
	LoopTune = NAME_None;
	LoopVolume = 0.f;
	SoloUntil = LastStrum = -10.0;
	SetComponentTickEnabled(false);
}

void UArcMusic::EndPlay(const EEndPlayReason::Type Reason)
{
	StopMusic(0.05f);
	Super::EndPlay(Reason);
}

void UArcMusic::Notes(UWorld* W, const FVector& At, float Radius, int32 Num)
{
	constexpr float Life = 0.85f;
	AArcFx* F = AArcFx::Spawn(W, At, Life);
	if (!F) return;
	const float Turn = FMath::FRandRange(0.f, 360.f);
	for (int32 i = 0; i < Num; ++i)
	{
		const FVector Out = FRotator(0.f, Turn + 360.f * i / Num, 0.f).Vector();
		FArcFxPart& P = F->Add(i % 3 ? TEXT("note") : TEXT("croches"), Out * 45.f + FVector(0, 0, 20.f), FVector(0.62f), ArcMusicData::Colors[i % UE_ARRAY_COUNT(ArcMusicData::Colors)], 0.5f, Life * FMath::FRandRange(0.8f, 1.f));
		P.Velocity = Out * Radius * 2.4f + FVector(0, 0, 150.f); // freinée : elle s'arrête un peu avant la limite de l'effet
		P.Drag = 2.4f;
		P.Rot = FRotator(-42.f, 0.f, FMath::FRandRange(-20.f, 20.f)); // face à la caméra, qui plonge
		P.Spin = FRotator(0.f, 0.f, i % 2 ? 45.f : -45.f);
	}
}

AArcCharacterBase* UArcMusic::Listener(const AArcProjectile& Note, const AArcCharacterBase* Src)
{
	if (!Src) return nullptr;
	UWorld* W = Note.GetWorld();
	const FVector From = Note.GetActorLocation();
	const FCollisionQueryParams P(SCENE_QUERY_STAT(ArcNoteLos), false, &Note);
	const FCollisionObjectQueryParams O(ECC_WorldStatic);
	AArcCharacterBase* Best = nullptr;
	float BestD = ArcMusicData::NoteReach;
	for (TActorIterator<AArcCharacterBase> It(W); It; ++It)
	{
		AArcCharacterBase* C = *It;
		if (C->IsDead() || !Src->IsEnemyOf(C) || !C->IsWorthTargeting()) continue;
		const FVector L = C->GetActorLocation();
		const float Gap = float(FVector::Dist(L, From));
		if (Gap > ArcMusicData::NoteReach) continue;
		const float D = Gap * FMath::FRandRange(0.7f, 1.f);
		if (D >= BestD || (!C->bBoss && W->LineTraceTestByObjectType(From, L, O, P))) continue; // derrière un mur
		BestD = D;
		Best = C;
	}
	return Best;
}
