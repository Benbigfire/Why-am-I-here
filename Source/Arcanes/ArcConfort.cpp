#include "ArcConfort.h"
#include "ArcAbilities.h"
#include "ArcHero.h"
#include "ArcLisible.h"
#include "ArcPerks.h"
#include "ArcPlayerController.h"
#include "Misc/ConfigCacheIni.h"

namespace ArcConfort
{
	static const TCHAR* Section = TEXT("Arc.Confort");

	void Load()
	{
		FSet& S = Now();
		if (GConfig)
		{
			// noms gardés dans le fichier de réglages : ne pas les changer
			GConfig->GetInt(Section, TEXT("Secousses"), S.Shake, GGameUserSettingsIni);
			GConfig->GetInt(Section, TEXT("Vibration"), S.Rumble, GGameUserSettingsIni);
			GConfig->GetInt(Section, TEXT("Texte"), S.Text, GGameUserSettingsIni);
			GConfig->GetInt(Section, TEXT("Couleurs"), S.Vision, GGameUserSettingsIni);
			GConfig->GetInt(Section, TEXT("Aide"), S.Help, GGameUserSettingsIni);
			GConfig->GetInt(Section, TEXT("Clavier"), S.Keys, GGameUserSettingsIni);
			GConfig->GetBool(Section, TEXT("Calme"), S.bCalm, GGameUserSettingsIni);
			GConfig->GetBool(Section, TEXT("Bascule"), S.bToggle, GGameUserSettingsIni);
			GConfig->GetBool(Section, TEXT("Reperes"), S.bGuide, GGameUserSettingsIni);
		}
		int32 Done = 0;
		if (GConfig && GConfig->GetInt(Section, TEXT("Appris"), Done, GGameUserSettingsIni)) Lessons().Done = uint32(Done);
		S.Settle();
		Apply();
	}

	void Save()
	{
		if (!GConfig) return;
		const FSet& S = Now();
		GConfig->SetInt(Section, TEXT("Secousses"), S.Shake, GGameUserSettingsIni);
		GConfig->SetInt(Section, TEXT("Vibration"), S.Rumble, GGameUserSettingsIni);
		GConfig->SetInt(Section, TEXT("Texte"), S.Text, GGameUserSettingsIni);
		GConfig->SetInt(Section, TEXT("Couleurs"), S.Vision, GGameUserSettingsIni);
		GConfig->SetInt(Section, TEXT("Aide"), S.Help, GGameUserSettingsIni);
		GConfig->SetInt(Section, TEXT("Clavier"), S.Keys, GGameUserSettingsIni);
		GConfig->SetBool(Section, TEXT("Calme"), S.bCalm, GGameUserSettingsIni);
		GConfig->SetBool(Section, TEXT("Bascule"), S.bToggle, GGameUserSettingsIni);
		GConfig->SetBool(Section, TEXT("Reperes"), S.bGuide, GGameUserSettingsIni);
		GConfig->SetInt(Section, TEXT("Appris"), int32(Lessons().Done), GGameUserSettingsIni);
	}

	void Apply()
	{
		ArcLisible::Danger = Color(DangerOf(Now().Vision));
	}

	EEl Of(EArcElement E)
	{
		switch (E)
		{
		case EArcElement::None: return ElNone;
		case EArcElement::Fire: return ElFire;
		case EArcElement::Cold: return ElCold;
		case EArcElement::Lightning: return ElLightning;
		case EArcElement::Water: return ElWater;
		case EArcElement::Oil: return ElOil;
		default: return ElOther;
		}
	}

	void Buzz(AArcPlayerController* PC, EBuzz What)
	{
		const float Scale = Now().RumbleScale();
		if (!PC || Scale <= 0.f || !PC->IsLocalController() || !PC->IsUsingGamepad() || !PC->Buzzer.Ask(PC->GetWorld()->GetTimeSeconds(), What)) return;
		const FBuzz B = BuzzOf(What);
		// le gros moteur (à gauche) pour ce qui pèse, le petit pour le reste
		PC->BuzzHandle = PC->PlayDynamicForceFeedback(B.Force * Scale, B.Time, B.bBig, !B.bBig, B.bBig, true, EDynamicForceFeedbackAction::Start, PC->BuzzHandle);
	}

	const TCHAR* KeyOf(int32 Slot)
	{
		static const TCHAR* Names[NumKeys][ArcData::NumSlots] = {
			{ TEXT("Clic"), TEXT("Q"), TEXT("W"), TEXT("E"), TEXT("D") },
			{ TEXT("Clic"), TEXT("Q"), TEXT("E"), TEXT("R"), TEXT("F") },
			{ TEXT("Clic"), TEXT("A"), TEXT("E"), TEXT("R"), TEXT("F") } };
		return Names[Now().Keys][FMath::Clamp(Slot, 0, ArcData::NumSlots - 1)];
	}

	const TCHAR* GuardKey() { return Now().Keys == Mouse ? TEXT("S") : TEXT("Clic D"); }

	void Combo(AArcCharacterBase* Source, ECombo Kind)
	{
		AArcHero* H = Cast<AArcHero>(Source);
		if (!H) return;
		// l'attaque de base ne rapporte rien : une arme de glace gèlerait toute seule, coup après coup
		const FArcAbility* A = ArcPerks::Current();
		const TArray<FArcAbility>& Kit = H->GetKit().Abilities;
		if (A && Kit.Num() > 0 && A->Id == Kit[0].Id) return;
		H->RewardCombo(Kind);
	}
}
