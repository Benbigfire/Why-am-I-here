#include "ArcAbilities.h"

namespace
{
	// Petits constructeurs pour garder les tables lisibles.
	FArcAbility Make(const TCHAR* Id, const TCHAR* Name, EArcForm Form, float Cd, float Cost, float Dmg, const TCHAR* Desc)
	{
		FArcAbility A;
		A.Id = FName(Id);
		A.Name = Name;
		A.Form = Form;
		A.Cooldown = Cd;
		A.Cost = Cost;
		A.Damage = Dmg;
		A.Desc = Desc;
		return A;
	}

	FArcAbility* FindAb(FArcKit& K, const TCHAR* Id)
	{
		for (FArcAbility& A : K.Abilities)
		{
			if (A.Id == FName(Id)) return &A;
		}
		return nullptr;
	}

	FArcUpgradeDef Up(const TCHAR* Id, const TCHAR* Name, const TCHAR* Desc, TFunction<void(FArcKit&)> Fn, bool bRepeat = false)
	{
		FArcUpgradeDef U;
		U.Id = FName(Id);
		U.Name = Name;
		U.Desc = Desc;
		U.Apply = MoveTemp(Fn);
		U.bRepeatable = bRepeat;
		return U;
	}

	TArray<FArcClassDef> BuildClasses()
	{
		TArray<FArcClassDef> Out;

		// ---------------- GUERRIER ----------------
		{
			FArcClassDef C;
			C.Id = TEXT("guerrier"); C.Name = TEXT("Guerrier"); C.ResourceName = TEXT("Rage");
			C.Desc = TEXT("Encaisse, charge et étourdit.");
			C.Health = 260; C.Resource = 100; C.Regen = 12; C.Speed = 560;
			C.Color = FLinearColor(0.55f, 0.12f, 0.09f); C.Trim = FLinearColor(0.6f, 0.62f, 0.66f);

			FArcAbility A0 = Make(TEXT("taille"), TEXT("Taille"), EArcForm::Melee, 0.6f, 0, 26, TEXT("Coup d'épée large."));
			A0.Range = 300; A0.AngleDeg = 120; A0.bHeavy = true; A0.Color = FLinearColor(1.f, 0.85f, 0.6f);

			FArcAbility A1 = Make(TEXT("charge"), TEXT("Charge"), EArcForm::Dash, 7, 25, 28, TEXT("Fonce et étourdit ce qu'il percute."));
			A1.Range = 1000; A1.Stun = 1.f; A1.Radius = 220; A1.Color = FLinearColor(0.9f, 0.8f, 0.6f);

			FArcAbility A2 = Make(TEXT("tourbillon"), TEXT("Tourbillon"), EArcForm::Nova, 8, 30, 30, TEXT("Lames tournoyantes : saignement."));
			A2.Radius = 450; A2.Bleed = 4; A2.bHeavy = true; A2.Color = FLinearColor(1.f, 0.3f, 0.25f);

			FArcAbility A3 = Make(TEXT("marteau"), TEXT("Marteau lancé"), EArcForm::Projectile, 5, 20, 32, TEXT("Un marteau énorme qui étourdit."));
			A3.Speed = 2200; A3.Size = 45; A3.Stun = 1.f; A3.bHeavy = true; A3.Color = FLinearColor(0.7f, 0.75f, 0.85f);

			FArcAbility A4 = Make(TEXT("cri"), TEXT("Cri de guerre"), EArcForm::Nova, 16, 40, 20, TEXT("Étourdit autour de toi et déclenche la frénésie."));
			A4.Radius = 650; A4.Stun = 1.5f; A4.bHasSelfStatus = true; A4.SelfStatus = EArcStatus::Frenzy; A4.SelfStatusDur = 7; A4.Color = FLinearColor(1.f, 0.3f, 0.15f);

			C.Abilities = { A0, A1, A2, A3, A4 };
			C.Upgrades = {
				Up(TEXT("belier"), TEXT("Bélier"), TEXT("La charge va 50 % plus loin et projette."), [](FArcKit& K) { if (FArcAbility* A = FindAb(K, TEXT("charge"))) { A->Range *= 1.5f; A->Push = 1400; } }),
				Up(TEXT("tempete_lames"), TEXT("Tempête de lames"), TEXT("Le tourbillon frappe 3 fois."), [](FArcKit& K) { if (FArcAbility* A = FindAb(K, TEXT("tourbillon"))) { A->Hits = 3; } }),
				Up(TEXT("marteau_foudre"), TEXT("Marteau-foudre"), TEXT("Le marteau porte la foudre."), [](FArcKit& K) { if (FArcAbility* A = FindAb(K, TEXT("marteau"))) { A->Element = EArcElement::Lightning; A->Color = Arc::ElementColor(EArcElement::Lightning); } }),
			};
			Out.Add(C);
		}

		// ---------------- MAGE (orage et feu) ----------------
		{
			FArcClassDef C;
			C.Id = TEXT("mage"); C.Name = TEXT("Mage"); C.ResourceName = TEXT("Mana");
			C.Desc = TEXT("Foudre en chaîne, orages et boules de feu.");
			C.Health = 150; C.Resource = 170; C.Regen = 16; C.Speed = 580;
			C.Color = FLinearColor(0.22f, 0.14f, 0.45f); C.Trim = FLinearColor(0.85f, 0.75f, 0.35f);

			FArcAbility A0 = Make(TEXT("trait"), TEXT("Trait arcanique"), EArcForm::Projectile, 0.45f, 3, 17, TEXT("Projectile arcanique."));
			A0.Speed = 2800; A0.Size = 24; A0.Color = FLinearColor(0.65f, 0.45f, 1.f);

			FArcAbility A1 = Make(TEXT("chaine"), TEXT("Éclair en chaîne"), EArcForm::Chain, 4, 25, 28, TEXT("Rebondit sur 3 cibles. Dévastateur dans l'eau."));
			A1.Range = 2200; A1.Bounces = 3; A1.Element = EArcElement::Lightning; A1.Color = Arc::ElementColor(EArcElement::Lightning);

			FArcAbility A2 = Make(TEXT("orage"), TEXT("Nuage d'orage"), EArcForm::Zone, 13, 40, 24, TEXT("Pluie qui mouille et foudre qui frappe."));
			A2.Range = 2000; A2.Radius = 550; A2.ZoneKind = EArcZoneKind::StormCloud; A2.ZoneDuration = 7; A2.Element = EArcElement::Lightning;
			A2.Color = FLinearColor(0.4f, 0.45f, 0.7f);

			FArcAbility A3 = Make(TEXT("boule_feu"), TEXT("Boule de feu"), EArcForm::Projectile, 5, 30, 28, TEXT("Une vraie boule de feu qui explose."));
			A3.Speed = 1800; A3.Size = 70; A3.Element = EArcElement::Fire; A3.ExplodeRadius = 420; A3.ExplodeDamage = 26;
			A3.Color = Arc::ElementColor(EArcElement::Fire);

			FArcAbility A4 = Make(TEXT("pas_foudre"), TEXT("Pas de foudre"), EArcForm::Blink, 8, 25, 24, TEXT("Te téléporte dans un éclair qui étourdit au départ et à l'arrivée."));
			A4.Range = 1000; A4.Radius = 350; A4.Stun = 0.8f; A4.Element = EArcElement::Lightning; A4.Color = Arc::ElementColor(EArcElement::Lightning);

			C.Abilities = { A0, A1, A2, A3, A4 };
			C.Upgrades = {
				Up(TEXT("arc_continu"), TEXT("Arc continu"), TEXT("L'éclair rebondit 2 fois de plus."), [](FArcKit& K) { if (FArcAbility* A = FindAb(K, TEXT("chaine"))) { A->Bounces += 2; } }),
				Up(TEXT("deluge"), TEXT("Déluge"), TEXT("Le nuage d'orage laisse une grande flaque."), [](FArcKit& K) { if (FArcAbility* A = FindAb(K, TEXT("orage"))) { A->bLeaveZone = true; A->LeaveKind = EArcZoneKind::Puddle; A->LeaveRadius = 600; A->LeaveDuration = 15; } }),
				Up(TEXT("sol_ardent"), TEXT("Sol ardent"), TEXT("La boule de feu laisse le sol en feu."), [](FArcKit& K) { if (FArcAbility* A = FindAb(K, TEXT("boule_feu"))) { A->bLeaveZone = true; A->LeaveKind = EArcZoneKind::Fire; A->LeaveRadius = 300; A->LeaveDuration = 5; A->LeaveDps = 14; } }),
			};
			Out.Add(C);
		}

		// ---------------- CLERC (marées et lumière) ----------------
		{
			FArcClassDef C;
			C.Id = TEXT("clerc"); C.Name = TEXT("Clerc"); C.ResourceName = TEXT("Foi");
			C.Desc = TEXT("Soigne le groupe, mouille et repousse.");
			C.Health = 200; C.Resource = 140; C.Regen = 14; C.Speed = 570;
			C.Color = FLinearColor(0.75f, 0.7f, 0.58f); C.Trim = FLinearColor(0.95f, 0.75f, 0.25f);

			FArcAbility A0 = Make(TEXT("masse"), TEXT("Masse bénie"), EArcForm::Melee, 0.7f, 0, 22, TEXT("Frappe et soigne un peu."));
			A0.Range = 280; A0.AngleDeg = 100; A0.bHeavy = true; A0.SelfHeal = 5; A0.Color = FLinearColor(1.f, 0.9f, 0.5f);

			FArcAbility A1 = Make(TEXT("vague"), TEXT("Vague"), EArcForm::Cone, 5, 20, 16, TEXT("Une vague qui mouille et repousse."));
			A1.Range = 750; A1.AngleDeg = 80; A1.Element = EArcElement::Water; A1.Push = 1300; A1.Color = Arc::ElementColor(EArcElement::Water);

			FArcAbility A2 = Make(TEXT("priere"), TEXT("Prière de soin"), EArcForm::Heal, 10, 40, 0, TEXT("Soigne tous les alliés proches."));
			A2.Radius = 1000; A2.Heal = 80; A2.Color = FLinearColor(1.f, 0.9f, 0.5f);

			FArcAbility A3 = Make(TEXT("marteau_sacre"), TEXT("Marteau sacré"), EArcForm::Projectile, 4, 18, 26, TEXT("Étourdit et marque la cible."));
			A3.Speed = 2200; A3.Size = 42; A3.Stun = 0.8f; A3.Mark = 6; A3.bHeavy = true; A3.Color = FLinearColor(1.f, 0.8f, 0.25f);

			FArcAbility A4 = Make(TEXT("sanctuaire"), TEXT("Sanctuaire"), EArcForm::Zone, 18, 50, 12, TEXT("Zone sacrée : soigne les alliés, brûle les ennemis."));
			A4.Range = 1200; A4.Radius = 520; A4.ZoneKind = EArcZoneKind::Sanctuary; A4.ZoneDuration = 7; A4.Heal = 14; A4.Color = FLinearColor(1.f, 0.88f, 0.5f);

			C.Abilities = { A0, A1, A2, A3, A4 };
			C.Upgrades = {
				Up(TEXT("raz_maree"), TEXT("Raz-de-marée"), TEXT("La vague est bien plus large et plus longue."), [](FArcKit& K) { if (FArcAbility* A = FindAb(K, TEXT("vague"))) { A->AngleDeg = 130; A->Range = 1000; } }),
				Up(TEXT("purification"), TEXT("Purification"), TEXT("La prière retire feu, poison, gel et étourdissement."), [](FArcKit& K) { if (FArcAbility* A = FindAb(K, TEXT("priere"))) { A->bCleanse = true; } }),
				Up(TEXT("marteau_percant"), TEXT("Marteau perçant"), TEXT("Le marteau sacré traverse les ennemis."), [](FArcKit& K) { if (FArcAbility* A = FindAb(K, TEXT("marteau_sacre"))) { A->bPierce = true; } }),
			};
			Out.Add(C);
		}

		// ---------------- ARCHER ----------------
		{
			FArcClassDef C;
			C.Id = TEXT("archer"); C.Name = TEXT("Archer"); C.ResourceName = TEXT("Concentration");
			C.Desc = TEXT("Flèches de givre, explosives et d'huile.");
			C.Health = 160; C.Resource = 110; C.Regen = 18; C.Speed = 620;
			C.Color = FLinearColor(0.16f, 0.3f, 0.17f); C.Trim = FLinearColor(0.55f, 0.4f, 0.22f);

			FArcAbility A0 = Make(TEXT("tir"), TEXT("Tir"), EArcForm::Projectile, 0.5f, 0, 17, TEXT("Une flèche."));
			A0.Speed = 4200; A0.Size = 14; A0.bArrow = true; A0.Life = 1.2f; A0.Color = FLinearColor(0.85f, 0.78f, 0.62f);

			FArcAbility A1 = Make(TEXT("givre"), TEXT("Flèche de givre"), EArcForm::Projectile, 4, 18, 22, TEXT("Traverse, refroidit puis gèle. Gèle l'eau."));
			A1.Speed = 3800; A1.Size = 18; A1.bArrow = true; A1.bPierce = true; A1.Element = EArcElement::Cold; A1.Color = Arc::ElementColor(EArcElement::Cold);

			FArcAbility A2 = Make(TEXT("explosive"), TEXT("Flèche explosive"), EArcForm::Projectile, 7, 25, 20, TEXT("Explose à l'impact."));
			A2.Speed = 3400; A2.Size = 20; A2.bArrow = true; A2.ExplodeRadius = 420; A2.ExplodeDamage = 32; A2.Element = EArcElement::Fire;
			A2.Color = FLinearColor(1.f, 0.55f, 0.15f);

			FArcAbility A3 = Make(TEXT("huile"), TEXT("Flèche d'huile"), EArcForm::Projectile, 6, 20, 10, TEXT("Laisse une flaque d'huile inflammable."));
			A3.Speed = 3400; A3.Size = 20; A3.bArrow = true; A3.Element = EArcElement::Oil;
			A3.bLeaveZone = true; A3.LeaveKind = EArcZoneKind::Oil; A3.LeaveRadius = 320; A3.LeaveDuration = 18;
			A3.Color = Arc::ElementColor(EArcElement::Oil);

			FArcAbility A4 = Make(TEXT("pluie"), TEXT("Pluie de flèches"), EArcForm::Zone, 10, 35, 22, TEXT("Une averse de flèches sur la zone."));
			A4.Range = 2200; A4.Radius = 480; A4.ZoneKind = EArcZoneKind::ArrowRain; A4.ZoneDuration = 3.5f; A4.Color = FLinearColor(0.85f, 0.78f, 0.62f);

			C.Abilities = { A0, A1, A2, A3, A4 };
			C.Upgrades = {
				Up(TEXT("salve_givre"), TEXT("Salve de givre"), TEXT("La flèche de givre part en éventail de 3."), [](FArcKit& K) { if (FArcAbility* A = FindAb(K, TEXT("givre"))) { A->Count = 3; A->SpreadDeg = 9; } }),
				Up(TEXT("napalm"), TEXT("Napalm"), TEXT("La flèche explosive laisse le sol en feu."), [](FArcKit& K) { if (FArcAbility* A = FindAb(K, TEXT("explosive"))) { A->bLeaveZone = true; A->LeaveKind = EArcZoneKind::Fire; A->LeaveRadius = 320; A->LeaveDuration = 5; A->LeaveDps = 14; } }),
				Up(TEXT("incendiaire"), TEXT("Flèche incendiaire"), TEXT("Une flèche d'huile sur trois s'enflamme."), [](FArcKit& K) { if (FArcAbility* A = FindAb(K, TEXT("huile"))) { A->IgniteEvery = 3; } }),
			};
			Out.Add(C);
		}
		return Out;
	}

	TArray<FArcUpgradeDef> BuildGeneric()
	{
		return {
			Up(TEXT("vigueur"), TEXT("Vigueur"), TEXT("+15 % de points de vie max."), [](FArcKit& K) { K.MaxHealthMul *= 1.15f; }, true),
			Up(TEXT("vivacite"), TEXT("Vivacité"), TEXT("Recharges réduites de 12 %."), [](FArcKit& K) { K.CooldownMul *= 0.88f; }, true),
			Up(TEXT("puissance"), TEXT("Puissance"), TEXT("+12 % de dégâts."), [](FArcKit& K) { K.DamageMul *= 1.12f; }, true),
			Up(TEXT("celerite"), TEXT("Célérité"), TEXT("+8 % de vitesse de déplacement."), [](FArcKit& K) { K.SpeedMul *= 1.08f; }, true),
		};
	}

	FArcItemDef Item(const TCHAR* Id, const TCHAR* Name, EArcItemSlot Slot, const FLinearColor& Col, bool bBoss, const TCHAR* Desc, TFunction<void(FArcKit&)> Fn)
	{
		FArcItemDef I;
		I.Id = FName(Id); I.Name = Name; I.Slot = Slot; I.Color = Col; I.bBossOnly = bBoss; I.Desc = Desc; I.Apply = MoveTemp(Fn);
		return I;
	}

	void SetRelic(FArcKit& K, const FArcAbility& A)
	{
		if (K.Abilities.Num() < ArcData::NumSlots) K.Abilities.SetNum(ArcData::NumSlots);
		K.Abilities[ArcData::RelicSlot] = A;
	}

	TArray<FArcItemDef> BuildItems()
	{
		TArray<FArcItemDef> I;
		// --- Armes : changent l'attaque de base ---
		I.Add(Item(TEXT("lame_orage"), TEXT("Lame d'orage"), EArcItemSlot::Weapon, Arc::ElementColor(EArcElement::Lightning), false,
			TEXT("Attaque de base : foudre."), [](FArcKit& K) { K.Abilities[0].Element = EArcElement::Lightning; K.Abilities[0].Color = Arc::ElementColor(EArcElement::Lightning); }));
		I.Add(Item(TEXT("eclat_nord"), TEXT("Éclat du Nord"), EArcItemSlot::Weapon, Arc::ElementColor(EArcElement::Cold), false,
			TEXT("Attaque de base : froid."), [](FArcKit& K) { K.Abilities[0].Element = EArcElement::Cold; K.Abilities[0].Color = Arc::ElementColor(EArcElement::Cold); }));
		I.Add(Item(TEXT("lame_venin"), TEXT("Lame venimeuse"), EArcItemSlot::Weapon, Arc::ElementColor(EArcElement::Poison), false,
			TEXT("Attaque de base : poison."), [](FArcKit& K) { K.Abilities[0].Element = EArcElement::Poison; K.Abilities[0].Color = Arc::ElementColor(EArcElement::Poison); }));
		I.Add(Item(TEXT("trident"), TEXT("Trident des Profondeurs"), EArcItemSlot::Weapon, FLinearColor(0.1f, 0.8f, 0.75f), true,
			TEXT("Butin de la Matriarche. Attaque de base : eau, traverse, +25 % de dégâts."), [](FArcKit& K) {
				FArcAbility& A = K.Abilities[0]; A.Element = EArcElement::Water; A.bPierce = true; A.Damage *= 1.25f; A.Range *= 1.2f; A.Color = FLinearColor(0.1f, 0.8f, 0.75f); }));
		I.Add(Item(TEXT("croc_vorgath"), TEXT("Croc de Vorgath"), EArcItemSlot::Weapon, FLinearColor(1.f, 0.35f, 0.05f), true,
			TEXT("Butin du dragon. Attaque de base : feu qui explose."), [](FArcKit& K) {
				FArcAbility& A = K.Abilities[0]; A.Element = EArcElement::Fire; A.ExplodeRadius = 220; A.ExplodeDamage = A.Damage * 0.6f; A.Color = FLinearColor(1.f, 0.35f, 0.05f); }));

		// --- Armures : changent les règles du héros ---
		I.Add(Item(TEXT("cuirasse"), TEXT("Cuirasse d'acier"), EArcItemSlot::Armor, FLinearColor(0.7f, 0.74f, 0.8f), false,
			TEXT("-35 % de dégâts subis. Métal : conduit la foudre et coule dans l'eau profonde."), [](FArcKit& K) { K.Armor += 0.35f; K.bMetal = true; }));
		I.Add(Item(TEXT("ecailles"), TEXT("Mante d'écailles"), EArcItemSlot::Armor, FLinearColor(0.9f, 0.3f, 0.1f), false,
			TEXT("Immunisé au feu."), [](FArcKit& K) { K.bFireImmune = true; }));
		I.Add(Item(TEXT("noye"), TEXT("Bottes du noyé"), EArcItemSlot::Armor, FLinearColor(0.2f, 0.4f, 0.7f), false,
			TEXT("Nage toujours, même étourdi ou gelé. +10 % de vitesse."), [](FArcKit& K) { K.bSwimAlways = true; K.SpeedMul *= 1.1f; }));
		I.Add(Item(TEXT("robe_orage"), TEXT("Robe d'orage"), EArcItemSlot::Armor, FLinearColor(0.95f, 0.9f, 0.4f), false,
			TEXT("La foudre ne t'étourdit plus et tes dégâts de foudre font +30 %."), [](FArcKit& K) { K.bStormborn = true; }));

		// --- Reliques : capacité bonus sur la touche 4 ---
		{
			FArcAbility A = Make(TEXT("tentacules"), TEXT("Appel des Profondeurs"), EArcForm::Zone, 14, 30, 34, TEXT("Des tentacules jaillissent et frappent."));
			A.Range = 1800; A.Radius = 380; A.ZoneKind = EArcZoneKind::Tentacles; A.ZoneDuration = 4.5f; A.Element = EArcElement::Water; A.Stun = 0.8f;
			A.Color = FLinearColor(0.45f, 0.2f, 0.55f);
			I.Add(Item(TEXT("relique_tentacules"), TEXT("Appel des Profondeurs"), EArcItemSlot::Relic, A.Color, true,
				TEXT("Butin de la Matriarche. Touche D : tentacules."), [A](FArcKit& K) { SetRelic(K, A); }));
		}
		{
			FArcAbility A = Make(TEXT("souffle"), TEXT("Souffle de Vorgath"), EArcForm::Cone, 12, 35, 48, TEXT("Un souffle de dragon."));
			A.Range = 1000; A.AngleDeg = 55; A.Element = EArcElement::Fire; A.bLeaveZone = true; A.LeaveKind = EArcZoneKind::Fire;
			A.LeaveRadius = 260; A.LeaveDuration = 4; A.LeaveDps = 12; A.Color = Arc::ElementColor(EArcElement::Fire);
			I.Add(Item(TEXT("relique_souffle"), TEXT("Souffle de Vorgath"), EArcItemSlot::Relic, A.Color, true,
				TEXT("Butin du dragon. Touche D : souffle de feu."), [A](FArcKit& K) { SetRelic(K, A); }));
		}
		{
			FArcAbility A = Make(TEXT("glas"), TEXT("Glas de givre"), EArcForm::Nova, 15, 35, 26, TEXT("Onde de froid autour de toi."));
			A.Radius = 650; A.Element = EArcElement::Cold; A.Color = Arc::ElementColor(EArcElement::Cold);
			I.Add(Item(TEXT("relique_glas"), TEXT("Glas de givre"), EArcItemSlot::Relic, A.Color, false,
				TEXT("Touche D : onde de froid."), [A](FArcKit& K) { SetRelic(K, A); }));
		}
		{
			FArcAbility A = Make(TEXT("tonnerre"), TEXT("Orbe du tonnerre"), EArcForm::Chain, 10, 30, 30, TEXT("Éclair qui rebondit 6 fois."));
			A.Range = 2200; A.Bounces = 6; A.Element = EArcElement::Lightning; A.Color = Arc::ElementColor(EArcElement::Lightning);
			I.Add(Item(TEXT("relique_tonnerre"), TEXT("Orbe du tonnerre"), EArcItemSlot::Relic, A.Color, false,
				TEXT("Touche D : éclair en chaîne."), [A](FArcKit& K) { SetRelic(K, A); }));
		}
		return I;
	}
}

namespace ArcData
{
	const TArray<FArcClassDef>& Classes()
	{
		static const TArray<FArcClassDef> C = BuildClasses();
		return C;
	}

	const FArcClassDef* FindClass(FName Id)
	{
		for (const FArcClassDef& C : Classes())
		{
			if (C.Id == Id) return &C;
		}
		return nullptr;
	}

	const TArray<FArcUpgradeDef>& GenericUpgrades()
	{
		static const TArray<FArcUpgradeDef> G = BuildGeneric();
		return G;
	}

	const FArcUpgradeDef* FindUpgrade(FName ClassId, FName UpgradeId)
	{
		if (const FArcClassDef* C = FindClass(ClassId))
		{
			for (const FArcUpgradeDef& U : C->Upgrades)
			{
				if (U.Id == UpgradeId) return &U;
			}
		}
		for (const FArcUpgradeDef& U : GenericUpgrades())
		{
			if (U.Id == UpgradeId) return &U;
		}
		return nullptr;
	}

	const TArray<FArcItemDef>& Items()
	{
		static const TArray<FArcItemDef> I = BuildItems();
		return I;
	}

	const FArcItemDef* FindItem(FName Id)
	{
		for (const FArcItemDef& I : Items())
		{
			if (I.Id == Id) return &I;
		}
		return nullptr;
	}

	FArcKit BuildKit(FName ClassId, const TArray<FName>& Upgrades, const TArray<FName>& ItemIds)
	{
		FArcKit K;
		const FArcClassDef* C = FindClass(ClassId);
		if (!C) C = &Classes()[0];
		K.Abilities = C->Abilities;
		K.Abilities.SetNum(NumSlots); // l'emplacement relique reste vide sans objet

		for (const FName& U : Upgrades)
		{
			if (const FArcUpgradeDef* D = FindUpgrade(C->Id, U))
			{
				if (D->Apply) D->Apply(K);
			}
		}
		for (const FName& Id : ItemIds)
		{
			if (const FArcItemDef* D = FindItem(Id))
			{
				if (D->Apply) D->Apply(K);
			}
		}
		for (FArcAbility& A : K.Abilities)
		{
			A.Cooldown *= K.CooldownMul;
		}
		return K;
	}

	FString SlotName(EArcItemSlot S)
	{
		switch (S)
		{
		case EArcItemSlot::Weapon: return TEXT("Arme");
		case EArcItemSlot::Armor: return TEXT("Armure");
		case EArcItemSlot::Relic: return TEXT("Relique");
		default: return TEXT("?");
		}
	}
}
