#include "ArcMusic.h"
#include "ArcForge.h"
#include "ArcAbilities.h"
#include "ArcAim.h"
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
#include "TimerManager.h"

namespace ArcMusicData
{
	const FLinearColor Colors[] = { FLinearColor(1.f, 0.5f, 0.06f), FLinearColor(0.9f, 0.1f, 0.22f), FLinearColor(0.05f, 0.62f, 0.5f), FLinearColor(1.f, 0.78f, 0.12f) };
	/** Le morceau de chaque sort (Art/musique/source/musiques.py). L'attaque de base n'en a pas : une note par coup. */
	struct FTune { const TCHAR* Spell; const TCHAR* Name; };
	const FTune Tunes[] =
	{
		{ TEXT("danse"), TEXT("jarabe") },           // Jarabe tapatío
		{ TEXT("pinata"), TEXT("joie") },            // Beethoven, l'Ode à la joie
		{ TEXT("piment"), TEXT("destin") },          // Beethoven, la Cinquième
		{ TEXT("grito"), TEXT("toccata") },          // Bach, Toccata en ré mineur
		{ TEXT("fiesta"), TEXT("cancan") },          // Offenbach, le Galop infernal
		{ TEXT("danse_macabre"), TEXT("macabre") },  // Saint-Saëns, Danse macabre
		{ TEXT("berceuse"), TEXT("berceuse") },      // Brahms, la Berceuse
		{ TEXT("bolero"), TEXT("bolero") },          // Grieg, l'antre du roi de la montagne, sur un rythme de boléro (Ravel : droits disputés)
		{ TEXT("bolero_long"), TEXT("bolero_long") }, // le même, deux temps de plus, joués plus vite : le grand coup tombe toujours juste
		{ TEXT("echo"), TEXT("canon") },             // Pachelbel, le Canon en ré : une voix répond à l'autre
	};
	/** Un écho ne rejoue ni un déplacement (il jetterait le musicien au contact), ni les pouvoirs du livre, ni un autre écho. */
	bool CanEcho(const FArcAbility& A)
	{
		switch (A.Form)
		{
		case EArcForm::Melee: case EArcForm::Projectile: case EArcForm::Cone: case EArcForm::Nova: case EArcForm::Chain:
		case EArcForm::Zone: case EArcForm::Heal: case EArcForm::Decoy: case EArcForm::Raise:
			return true;
		default:
			return false;
		}
	}
	/** Volume de tous les morceaux du musicien. Benjamin, 2026-12-25 : 65 % moins fort (c'était 0.85). Les simples notes d'attaque ont le leur (MulticastNote). */
	constexpr float SoloLevel = 0.3f;
	/** Demi-tons au-dessus de la note enregistrée. Soutien : do majeur sans note qui frotte. Attaque : la mineur, avec le triton. */
	const int32 Sweet[] = { 0, 4, 7, 9, 12 }, Sour[] = { 0, 3, 6, 7, 12 };
	constexpr int32 NumNotes = 5;
	constexpr float NoteReach = 1200.f;
}

UArcMusic::UArcMusic()
{
	PrimaryComponentTick.bCanEverTick = false;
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
	return C && C->Id == TEXT("musicien") && !H->GetForge()->IsWorn(); // une arme fabriquée remplace ses deux modes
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
	ArcSound::Play(this, bAttack ? EArcSfx::GuitarBite : EArcSfx::Guitar, H->GetActorLocation(), 0.5f, bAttack ? 0.75f : 1.5f);
	if (H->IsLocallyControlled()) Notes(GetWorld(), H->GetActorLocation(), 110.f, 5);
}

void UArcMusic::ApplyTo(FArcKit& Kit) const
{
	const FArcClassDef* C = Hero() ? Hero()->GetClassDef() : nullptr;
	if (!C || C->Id != TEXT("musicien") || !Kit.Abilities.IsValidIndex(0)) return;
	// Les deux modes ont les mêmes chiffres (dégâts, élément et cadence changés par les armes) : seule la manière change.
	FArcAbility& A = Kit.Abilities[0];
	if (A.Id == TEXT("poings")) return; // au saloon, la guitare est restée à l'entrée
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
	if (!H || bAttack || !CanUse() || H->GetKit().Abilities[0].Form != EArcForm::Chord) return false; // au saloon, il n'a que ses poings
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
	if (!H || !CanUse() || bEchoing) return;
	const float Radius = A.Form == EArcForm::Projectile ? 0.f : A.Form == EArcForm::Cone ? A.Range * 0.6f : A.Radius;
	if (A.Form == EArcForm::Chord || A.Form == EArcForm::Projectile)
	{
		LastNote = (LastNote + FMath::RandRange(1, ArcMusicData::NumNotes - 1)) % ArcMusicData::NumNotes; // jamais deux fois la même
		MulticastNote(Radius, LastNote, A.Form == EArcForm::Projectile);
		return;
	}
	const FName Song = A.Form == EArcForm::Decoy && A.Element == EArcElement::Fire ? FName(TEXT("piment"))
		: A.Crescendo > 0.f && A.Hits > 7 ? FName(TEXT("bolero_long")) : A.Id;
	for (const ArcMusicData::FTune& T : ArcMusicData::Tunes)
	{
		if (Song == T.Spell) MulticastPlay(Radius, 14, T.Name);
	}
	if (A.Id == TEXT("grito"))
	{
		if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastText(H->GetActorLocation() + FVector(0, 0, 200.f), TEXT("¡Ay ay ay!"), A.Color, true);
	}
}

// ------------------------------------------------------------------------------------------------
// Écho
// ------------------------------------------------------------------------------------------------

void UArcMusic::Remember(int32 Slot, const FArcAbility& A)
{
	if (Slot <= 0 || !ArcMusicData::CanEcho(A)) return;
	LastSpell = A;
	LastSpellAt = Arc::Now(this);
}

AArcHero* UArcMusic::EchoSource() const
{
	AArcHero* Me = Hero();
	AArcHero* Best = nullptr;
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It)
	{
		const UArcMusic* M = It->GetMusic();
		if (*It == Me || It->IsDead() || !M->LastSpell.IsValid()) continue;
		if (!Best || M->LastSpellAt > Best->GetMusic()->LastSpellAt) Best = *It;
	}
	return Best ? Best : Me && LastSpell.IsValid() ? Me : nullptr;
}

bool UArcMusic::Echoed(const FArcAbility& Spell, FArcAbility& Out) const
{
	const AArcHero* From = EchoSource();
	if (!From) return false;
	Out = From->GetMusic()->LastSpell;
	const float Power = Spell.EchoPower * Spell.Boost;
	Out.SetBoost(Out.Boost * Power); // les dégâts, et les soins d'un sort de soin
	if (Out.Form != EArcForm::Heal) Out.Heal *= Power;
	for (float* V : { &Out.SelfHeal, &Out.LifeGain, &Out.Leech, &Out.SelfStatusDur, &Out.ServantLife, &Out.Dance, &Out.Sleep }) *V *= Power;
	Out.LifeCost = 0.f;
	Out.Perk.Echo = 0.f;
	Out.Perk.Charges = 1;
	Out.Perk.bRevive = false; // une seule résurrection à la fois
	if (Out.Form == EArcForm::Raise)
	{
		// sans le livre, pas de zombies : ce sont des danseurs qui se lèvent
		Out.Form = EArcForm::Nova;
		Out.Radius = 500.f;
	}
	if (Out.ServantLife > 0.f) Out.Count = FMath::Max(1, Out.Count / 2);
	return true;
}

AArcCharacterBase* UArcMusic::PickEchoTarget(const AArcHero& Caster, const FArcAbility& E, AArcCharacterBase* Aimed, FVector& OutAim)
{
	const FVector From = Caster.GetActorLocation() + FVector(0, 0, 25.f);
	const float Reach = Caster.AutoReach(E);
	if (E.Form == EArcForm::Zone && (E.ZoneKind == EArcZoneKind::Sanctuary || E.ZoneKind == EArcZoneKind::Fiesta))
	{
		// une zone pour les alliés va sur le plus blessé, sinon sur place
		const AArcCharacterBase* Ally = Caster.FindHurtAlly(Reach);
		OutAim = Ally ? Ally->GetActorLocation() : Caster.GetActorLocation();
		return nullptr;
	}
	// les sorts qui touchent autour de leur cible cherchent le groupe, les autres le plus proche
	const float Splash = E.Form == EArcForm::Zone || E.Form == EArcForm::Decoy ? E.Radius : E.Form == EArcForm::Projectile ? E.ExplodeRadius : E.Form == EArcForm::Chain ? 500.f : 0.f;
	const FCollisionQueryParams P(SCENE_QUERY_STAT(ArcEchoLos), false, &Caster);
	const FCollisionObjectQueryParams O(ECC_WorldStatic);
	TArray<AArcCharacterBase*> Seen;
	for (TActorIterator<AArcCharacterBase> It(Caster.GetWorld()); It; ++It)
	{
		AArcCharacterBase* C = *It;
		if (C->IsDead() || !Caster.IsEnemyOf(C) || !C->IsWorthTargeting()) continue;
		const FVector L = C->GetActorLocation();
		if (FVector::Dist2D(L, From) - C->GetSimpleCollisionRadius() > Reach || (FMath::Abs(L.Z - From.Z) > 450.f && !C->IsOutboard())) continue;
		// un tir a une épaisseur : il accroche les coins que la ligne droite évite
		const bool bBlocked = E.Form == EArcForm::Projectile
			? Caster.GetWorld()->SweepTestByObjectType(From, L, FQuat::Identity, O, FCollisionShape::MakeSphere(ArcLisible::MinHitRadius), P)
			: Caster.GetWorld()->LineTraceTestByObjectType(From, L, O, P);
		if (!C->bBoss && !C->IsOutboard() && bBlocked) continue;
		Seen.Add(C);
	}
	AArcCharacterBase* Best = nullptr;
	float BestScore = MAX_flt;
	for (AArcCharacterBase* C : Seen)
	{
		const FVector L = C->GetActorLocation();
		float Score = float(FVector::Dist2D(L, From)) - (C == Aimed ? 300.f : 0.f); // celui que vise le joueur a la préférence
		if (Splash > 0.f)
		{
			int32 Near = 0;
			for (const AArcCharacterBase* N : Seen) Near += N != C && FVector::Dist2D(N->GetActorLocation(), L) < Splash;
			Score -= 250.f * FMath::Min(Near, 4);
		}
		if (Score >= BestScore) continue;
		BestScore = Score;
		Best = C;
	}
	if (Best)
	{
		FVector At = Best->GetActorLocation();
		if (E.Form == EArcForm::Projectile && E.Speed > 0.f) At = ArcAim::LeadPoint(From, At, Best->GetVelocity(), E.Speed, 1.f); // là où il sera quand le tir arrive
		OutAim = FVector(At.X, At.Y, Best->GetFeetZ());
	}
	return Best;
}

bool UArcMusic::Echo(const FArcAbility& A, const FVector& Aim, AArcCharacterBase* Target)
{
	AArcHero* H = Hero();
	AArcHero* From = H ? EchoSource() : nullptr;
	FArcAbility E;
	AArcGameState* GS = ArcRules::GS(this);
	if (!From || !Echoed(A, E))
	{
		if (!H) return false;
		H->SetReady(H->GetKit().Abilities.IndexOfByPredicate([&A](const FArcAbility& It) { return It.Id == A.Id; }), Arc::Now(this));
		H->Resource = FMath::Min(H->MaxResource, H->Resource + A.Cost);
		if (GS) GS->MulticastText(H->GetActorLocation() + FVector(0, 0, 200.f), TEXT("Aucun sort à rejouer"), A.Color, true);
		return false;
	}
	if (GS) GS->MulticastText(H->GetActorLocation() + FVector(0, 0, 200.f), FString::Printf(TEXT("Écho : %s"), *E.Name), A.Color, true);

	const TWeakObjectPtr<AArcHero> Caster(A.Perk.bFromAlly ? From : H);
	if (A.Perk.bFromAlly) From->AddStatus(EArcStatus::Haste, 4.f);
	const TWeakObjectPtr<AArcCharacterBase> Mark(Target);
	auto Replay = [this, Caster, Mark, E, Aim]()
	{
		AArcHero* C = Caster.Get();
		if (!C || C->IsDead()) return; // l'allié est parti ou tombé entre les deux
		AArcCharacterBase* T = Mark.IsValid() && !Mark->IsDead() ? Mark.Get() : nullptr;
		FVector At = Aim;
		T = PickEchoTarget(*C, E, T, At);
		if (C->GetMusic() == this) C->FaceTowards(At); // l'allié qui rejoue garde sa direction : il est en plein combat
		TGuardValue<bool> Quiet(C->GetMusic()->bEchoing, true);
		C->ExecuteAbility(E, At, T);
	};
	Replay();
	for (int32 i = 1; i < A.Hits; ++i)
	{
		FTimerHandle Timer;
		H->GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(H, [Replay]() { Replay(); }), 0.9f * i, false);
	}
	return true;
}

void UArcMusic::MulticastNote_Implementation(float Radius, uint8 Note, bool bBite)
{
	const AArcHero* H = Hero();
	if (!H || GetNetMode() == NM_DedicatedServer) return;
	if (Radius > 0.f) Notes(GetWorld(), H->GetActorLocation(), Radius, 7);
	const int32 Step = (bBite ? ArcMusicData::Sour : ArcMusicData::Sweet)[Note % ArcMusicData::NumNotes];
	ArcSound::Play(this, bBite ? EArcSfx::GuitarBite : EArcSfx::Guitar, H->GetActorLocation(), 0.35f, FMath::Pow(2.f, Step / 12.f));
}

void UArcMusic::MulticastPlay_Implementation(float Radius, uint8 Num, FName Tune)
{
	const AArcHero* H = Hero();
	if (!H || GetNetMode() == NM_DedicatedServer) return;
	Notes(GetWorld(), H->GetActorLocation(), Radius, Num);
	if (IsValid(Solo)) Solo->FadeOut(0.12f, 0.f);
	Solo = ArcSound::Music(*Tune.ToString(), H->GetRootComponent(), ArcMusicData::SoloLevel);
	if (!Solo) ArcSound::Play(this, EArcSfx::Guitar, H->GetActorLocation(), 0.7f); // morceau pas encore importé
}

void UArcMusic::EndPlay(const EEndPlayReason::Type Reason)
{
	if (IsValid(Solo)) Solo->FadeOut(0.05f, 0.f);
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
		if (D >= BestD || (!C->bBoss && !C->IsOutboard() && W->LineTraceTestByObjectType(From, L, O, P))) continue; // derrière un mur
		BestD = D;
		Best = C;
	}
	return Best;
}
