#include "ArcAbilities.h"
#include "ArcForge.h"
#include "ArcBalanceCore.h"
#include "ArcElementsCore.h"
#include "ArcUpgrades.h"
#include "ArcLisible.h"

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
			C.Desc = TEXT("Bloque et pare au bouclier, charge et étourdit.");
			C.Health = 260; C.Resource = 100; C.Regen = 12; C.Speed = 560;
			C.Color = FLinearColor(0.55f, 0.12f, 0.09f); C.Trim = FLinearColor(0.6f, 0.62f, 0.66f);

			FArcAbility A0 = Make(TEXT("taille"), TEXT("Taille"), EArcForm::Melee, 0.6f, 0, 26, TEXT("Coup d'épée large."));
			A0.Windup = 0.18f;
			A0.Range = 300; A0.AngleDeg = 120; A0.bHeavy = true; A0.Color = FLinearColor(1.f, 0.85f, 0.6f);

			FArcAbility A1 = Make(TEXT("charge"), TEXT("Charge"), EArcForm::Dash, 7, 25, 28, TEXT("Fonce et étourdit ce qu'il percute."));
			A1.Windup = 0.22f;
			A1.Range = 920; A1.Stun = 1.f; A1.Radius = 220; A1.Color = FLinearColor(0.9f, 0.8f, 0.6f);

			FArcAbility A2 = Make(TEXT("tourbillon"), TEXT("Tourbillon"), EArcForm::Nova, 8, 30, 30, TEXT("Lames tournoyantes : saignement."));
			A2.Windup = 0.28f;
			A2.Radius = 450; A2.Bleed = 4; A2.bHeavy = true; A2.Color = FLinearColor(1.f, 0.3f, 0.25f);

			FArcAbility A3 = Make(TEXT("marteau"), TEXT("Marteau lancé"), EArcForm::Projectile, 5, 20, 32, TEXT("Un marteau lourd qui étourdit."));
			A3.Windup = 0.32f;
			A3.Speed = 2200; A3.Size = 45; A3.Stun = 1.f; A3.bHeavy = true; A3.Color = FLinearColor(0.7f, 0.75f, 0.85f);

			FArcAbility A4 = Make(TEXT("cri"), TEXT("Cri de guerre"), EArcForm::Nova, 16, 40, 20, TEXT("Étourdit autour de toi et déclenche la frénésie."));
			A4.Windup = 0.40f;
			A4.Radius = 650; A4.Stun = 1.5f; A4.bHasSelfStatus = true; A4.SelfStatus = EArcStatus::Frenzy; A4.SelfStatusDur = 7; A4.Color = FLinearColor(1.f, 0.3f, 0.15f);

			FArcAbility A5 = Make(TEXT("bond"), TEXT("Bond écrasant"), EArcForm::Leap, 8, 25, 30, TEXT("Saute sur les ennemis et les écrase en retombant."));
			A5.Windup = 0.20f;
			A5.Range = 1000; A5.Radius = 430; A5.Push = 700; A5.bHeavy = true; A5.Color = FLinearColor(0.9f, 0.75f, 0.5f);

			FArcAbility A6 = Make(TEXT("harpon"), TEXT("Harpon"), EArcForm::Hook, 5, 20, 42, TEXT("Ramène un ennemi à tes pieds. Un boss, lui, te tire vers lui."));
			A6.Windup = 0.26f;
			A6.Range = 1300; A6.Radius = 110; A6.Stun = 0.8f; A6.bHeavy = true; A6.Color = FLinearColor(0.7f, 0.75f, 0.85f);

			FArcAbility A7 = Make(TEXT("represailles"), TEXT("Représailles"), EArcForm::Stance, 14, 25, 16, TEXT("Encaisse 3 secondes, puis rends tous les coups en même temps."));
			A7.Windup = 0.20f;
			A7.Radius = 500; A7.Push = 600; A7.bHeavy = true; A7.bHasSelfStatus = true; A7.SelfStatus = EArcStatus::Shielded; A7.SelfStatusDur = 3; A7.Perk.Riposte = 1.5f; A7.Color = FLinearColor(1.f, 0.85f, 0.62f);

			FArcAbility A8 = Make(TEXT("coup_de_grace"), TEXT("Coup de grâce"), EArcForm::Melee, 9, 25, 36, TEXT("Double sur un ennemi affaibli. S'il tue, il est prêt aussitôt."));
			A8.Windup = 0.42f;
			A8.Range = 330; A8.AngleDeg = 70; A8.bHeavy = true; A8.Perk.Execute = 2; A8.Perk.bKillReady = true; A8.Color = FLinearColor(1.f, 0.45f, 0.3f);

			C.Abilities = { A0, A1, A2, A3, A4, A5, A6, A7, A8 };
			C.Start = { TEXT("charge"), TEXT("tourbillon") };
			C.Upgrades = ArcUpgrades::For(C.Id);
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
			A0.Windup = 0.16f;
			A0.Speed = 2800; A0.Size = 24; A0.Color = FLinearColor(0.65f, 0.45f, 1.f);

			FArcAbility A1 = Make(TEXT("chaine"), TEXT("Éclair en chaîne"), EArcForm::Chain, 4, 25, 28, TEXT("Rebondit sur 3 cibles. Dévastateur dans l'eau."));
			A1.Windup = 0.30f;
			A1.Range = 2200; A1.Bounces = 3; A1.Element = EArcElement::Lightning; A1.Color = Arc::ElementColor(EArcElement::Lightning);

			FArcAbility A2 = Make(TEXT("orage"), TEXT("Nuage d'orage"), EArcForm::Zone, 13, 40, 24, TEXT("Un gros nuage : sa pluie mouille, sa foudre frappe dessous."));
			A2.Windup = 0.45f;
			A2.Range = 2000; A2.Radius = 550; A2.ZoneKind = EArcZoneKind::StormCloud; A2.ZoneDuration = 7; A2.Element = EArcElement::Lightning;
			A2.Color = FLinearColor(0.4f, 0.45f, 0.7f);

			FArcAbility A3 = Make(TEXT("boule_feu"), TEXT("Boule de feu"), EArcForm::Projectile, 5, 30, 28, TEXT("Une vraie boule de feu qui explose."));
			A3.Windup = 0.42f;
			A3.Speed = 1800; A3.Size = 70; A3.Element = EArcElement::Fire; A3.ExplodeRadius = 420; A3.ExplodeDamage = 26;
			A3.Color = Arc::ElementColor(EArcElement::Fire);

			FArcAbility A4 = Make(TEXT("pas_foudre"), TEXT("Pas de foudre"), EArcForm::Blink, 8, 25, 24, TEXT("Te téléporte dans un éclair qui étourdit au départ et à l'arrivée."));
			A4.Windup = 0.15f;
			A4.Range = 1000; A4.Radius = 350; A4.Stun = 0.8f; A4.Element = EArcElement::Lightning; A4.Color = Arc::ElementColor(EArcElement::Lightning);

			C.Abilities = { A0, A1, A2, A3, A4 };
			C.Start = { TEXT("chaine"), TEXT("boule_feu") };
			C.Upgrades = ArcUpgrades::For(C.Id);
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
			A0.Windup = 0.20f;
			A0.Range = 280; A0.AngleDeg = 100; A0.bHeavy = true; A0.SelfHeal = 5; A0.Color = FLinearColor(1.f, 0.9f, 0.5f);

			FArcAbility A1 = Make(TEXT("vague"), TEXT("Vague"), EArcForm::Cone, 5, 20, 16, TEXT("Une vague qui mouille et repousse."));
			A1.Windup = 0.32f;
			A1.Range = 750; A1.AngleDeg = 80; A1.Element = EArcElement::Water; A1.Push = 1300; A1.Color = Arc::ElementColor(EArcElement::Water);

			FArcAbility A2 = Make(TEXT("priere"), TEXT("Prière de soin"), EArcForm::Heal, 10, 40, 0, TEXT("Soigne tous les alliés proches."));
			A2.Windup = 0.40f;
			A2.Radius = 1000; A2.Heal = 80; A2.Color = FLinearColor(1.f, 0.9f, 0.5f);

			FArcAbility A3 = Make(TEXT("marteau_sacre"), TEXT("Marteau sacré"), EArcForm::Projectile, 4, 18, 26, TEXT("Étourdit et marque la cible."));
			A3.Windup = 0.32f;
			A3.Speed = 2200; A3.Size = 42; A3.Stun = 0.8f; A3.Mark = 6; A3.bHeavy = true; A3.Color = FLinearColor(1.f, 0.8f, 0.25f);

			FArcAbility A4 = Make(TEXT("sanctuaire"), TEXT("Sanctuaire"), EArcForm::Zone, 18, 50, 12, TEXT("Une auréole soigne chaque allié et blesse ce qui le touche."));
			A4.Windup = 0.48f;
			A4.Range = 1200; A4.Radius = 520; A4.ZoneKind = EArcZoneKind::Sanctuary; A4.ZoneDuration = 7; A4.Heal = 14; A4.Color = FLinearColor(1.f, 0.88f, 0.5f);

			FArcAbility A5 = Make(TEXT("surf"), TEXT("Surf"), EArcForm::Dash, 11, 25, 22, TEXT("Glisse sur une vague qui emporte les ennemis et soigne les alliés."));
			A5.Windup = 0.20f;
			A5.Range = 1300; A5.ZoneDuration = 0.6f; A5.Radius = 260; A5.Element = EArcElement::Water; A5.Push = 900; A5.Heal = 18; A5.Color = Arc::ElementColor(EArcElement::Water);

			FArcAbility A6 = Make(TEXT("bulles"), TEXT("Bulles"), EArcForm::Projectile, 6, 25, 14, TEXT("Trois bulles cherchent les ennemis et les enferment."));
			A6.Windup = 0.30f;
			A6.Speed = 900; A6.Size = 60; A6.Life = 2.6f; A6.Count = 3; A6.SpreadDeg = 40; A6.Homing = 170; A6.Stun = 1.8f; A6.Element = EArcElement::Water; A6.Color = Arc::ElementColor(EArcElement::Water);

			FArcAbility A7 = Make(TEXT("ange"), TEXT("Ange gardien"), EArcForm::Spirit, 16, 45, 14, TEXT("Un petit ange te suit : il soigne les blessés, sinon il tire."));
			A7.Windup = 0.40f;
			A7.Range = 1100; A7.ZoneDuration = 15; A7.Heal = 14; A7.Color = FLinearColor(1.f, 0.88f, 0.5f);

			FArcAbility A8 = Make(TEXT("arme_benie"), TEXT("Arme bénie"), EArcForm::Stance, 14, 35, 7, TEXT("Chaque coup de masse éclate en lumière et soigne autour de toi."));
			A8.Windup = 0.30f;
			A8.Radius = 420; A8.Heal = 3; A8.bHasSelfStatus = true; A8.SelfStatus = EArcStatus::Haste; A8.SelfStatusDur = 5; A8.Perk.bBless = true; A8.Color = FLinearColor(1.f, 0.85f, 0.4f);

			// Drunken Master : toute la force vient de l'ivresse (AArcHero::Drink, ArcJeuCore.h)
			FArcAbility A9 = Make(TEXT("vin_messe"), TEXT("Vin de messe"), EArcForm::Stance, 14, 25, 0, TEXT("Drunken Master : soûl, tu frappes bien plus fort mais soignes moins."));
			A9.Windup = 0.45f;
			A9.Range = 520; A9.AngleDeg = 70; A9.Perk.Drunk = 1; A9.Color = FLinearColor(0.62f, 0.08f, 0.2f);

			C.Abilities = { A0, A1, A2, A3, A4, A5, A6, A7, A8, A9 };
			C.Start = { TEXT("priere"), TEXT("vague") };
			C.Upgrades = ArcUpgrades::For(C.Id);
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
			A0.Windup = 0.17f;
			A0.Speed = 4200; A0.Size = 14; A0.bArrow = true; A0.Life = 1.2f; A0.Color = FLinearColor(0.85f, 0.78f, 0.62f);

			FArcAbility A1 = Make(TEXT("givre"), TEXT("Flèche de givre"), EArcForm::Projectile, 4, 18, 22, TEXT("Traverse, refroidit puis gèle. Gèle l'eau."));
			A1.Windup = 0.30f;
			A1.Speed = 3800; A1.Size = 18; A1.bArrow = true; A1.bPierce = true; A1.Element = EArcElement::Cold; A1.Color = Arc::ElementColor(EArcElement::Cold);

			FArcAbility A2 = Make(TEXT("explosive"), TEXT("Flèche explosive"), EArcForm::Projectile, 7, 25, 20, TEXT("Explose à l'impact."));
			A2.Windup = 0.38f;
			A2.Speed = 3400; A2.Size = 20; A2.bArrow = true; A2.ExplodeRadius = 420; A2.ExplodeDamage = 32; A2.Element = EArcElement::Fire;
			A2.Color = FLinearColor(1.f, 0.55f, 0.15f);

			FArcAbility A3 = Make(TEXT("huile"), TEXT("Flèche d'huile"), EArcForm::Projectile, 6, 20, 10, TEXT("Laisse une flaque d'huile inflammable."));
			A3.Windup = 0.30f;
			A3.Speed = 3400; A3.Size = 20; A3.bArrow = true; A3.Element = EArcElement::Oil;
			A3.bLeaveZone = true; A3.LeaveKind = EArcZoneKind::Oil; A3.LeaveRadius = 320; A3.LeaveDuration = 18;
			A3.Color = Arc::ElementColor(EArcElement::Oil);

			FArcAbility A4 = Make(TEXT("pluie"), TEXT("Pluie de flèches"), EArcForm::Zone, 10, 35, 22, TEXT("Une averse de flèches tombe à l'endroit visé."));
			A4.Windup = 0.42f;
			A4.Range = 2200; A4.Radius = 480; A4.ZoneKind = EArcZoneKind::ArrowRain; A4.ZoneDuration = 3.5f; A4.Color = FLinearColor(0.85f, 0.78f, 0.62f);

			C.Abilities = { A0, A1, A2, A3, A4 };
			C.Start = { TEXT("givre"), TEXT("explosive") };
			C.Upgrades = ArcUpgrades::For(C.Id);
			Out.Add(C);
		}

		// ---------------- NÉCROMANCIEN (serviteurs, sang et livre vivant) ----------------
		{
			FArcClassDef C;
			C.Id = TEXT("necromancien"); C.Name = TEXT("Nécromancien"); C.ResourceName = TEXT("Serviteurs");
			C.Desc = TEXT("Paie ses sorts avec sa vie, la vole aux ennemis et relève les morts.");
			C.Health = 180; C.Resource = 8; C.Regen = 0; C.Speed = 565; // la ressource compte les serviteurs debout (UArcNecro)
			C.Color = FLinearColor(0.03f, 0.13f, 0.07f); C.Trim = FLinearColor(0.2f, 1.f, 0.42f);
			const FLinearColor Blood(0.85f, 0.04f, 0.06f), Soul(0.2f, 1.f, 0.42f), Bone(0.85f, 0.78f, 0.62f);

			FArcAbility A0 = Make(TEXT("drain"), TEXT("Rayon de vie"), EArcForm::Drain, 0.3f, 0, 12, TEXT("Un rayon noir qui aspire la vie d'un ennemi."));
			A0.Windup = 0.10f;
			A0.Range = 780; A0.Leech = 0.28f; A0.Color = Soul;

			FArcAbility A1 = Make(TEXT("relever"), TEXT("Levée des morts"), EArcForm::Raise, 9, 0, 0, TEXT("Les ennemis tombés se relèvent zombies et te servent."));
			A1.Windup = 0.45f;
			A1.LifeCost = 0.1f; A1.Count = 4; A1.Radius = 1000; A1.ServantLife = 28; A1.Color = Soul;

			FArcAbility A2 = Make(TEXT("lance_sang"), TEXT("Lance de sang"), EArcForm::Projectile, 3, 0, 36, TEXT("Traverse tout, fait saigner et te rend de la vie."));
			A2.Windup = 0.28f;
			A2.LifeCost = 0.07f; A2.Speed = 2600; A2.Size = 34; A2.Life = 0.7f; A2.bPierce = true; A2.Bleed = 4; A2.Leech = 0.15f; A2.Color = Blood;

			FArcAbility A3 = Make(TEXT("mare_sang"), TEXT("Mare de sang"), EArcForm::Zone, 14, 0, 16, TEXT("Le sang des ennemis visés te rend de la vie."));
			A3.Windup = 0.42f;
			A3.LifeCost = 0.08f; A3.Range = 1400; A3.Radius = 480; A3.ZoneKind = EArcZoneKind::Blood; A3.ZoneDuration = 7; A3.LifeGain = 0.015f; A3.Color = Blood;

			FArcAbility A4 = Make(TEXT("sacrifice"), TEXT("Sacrifice"), EArcForm::Sacrifice, 7, 1, 55, TEXT("Tes serviteurs éclatent et blessent tout autour d'eux."));
			A4.Windup = 0.30f;
			A4.Radius = 330; A4.Range = 1600; A4.bHeavy = true; A4.Color = Soul;

			FArcAbility A5 = Make(TEXT("morsure"), TEXT("Le livre croque"), EArcForm::Melee, 3.5f, 0, 48, TEXT("Le livre mord devant toi et te rend de la vie."));
			A5.Windup = 0.26f;
			A5.LifeCost = 0.04f; A5.Range = 330; A5.AngleDeg = 110; A5.bHeavy = true; A5.Leech = 0.3f; A5.Color = Bone;

			FArcAbility A6 = Make(TEXT("vol_livre"), TEXT("Vol sur le livre"), EArcForm::Fly, 11, 0, 20, TEXT("Tu survoles ennemis et eau ; le livre mord en dessous."));
			A6.Windup = 0.22f;
			A6.LifeCost = 0.05f; A6.ZoneDuration = 2.6f; A6.Radius = 190; A6.Leech = 0.15f; A6.Color = Bone;

			FArcAbility A7 = Make(TEXT("festin"), TEXT("Festin des titans"), EArcForm::Devour, 28, 0, 90, TEXT("Dévore un boss presque mort. Ensuite, il revient en zombie."));
			A7.Windup = 0.50f;
			A7.LifeCost = 0.18f; A7.Range = 650; A7.Leech = 0.4f; A7.DevourBoss = 0.15f; A7.ServantLife = 14; A7.Servant = EArcServant::Titan; A7.bRare = true; A7.Color = Blood;

			C.Abilities = { A0, A1, A2, A3, A4, A5, A6, A7 };
			C.Start = { TEXT("relever"), TEXT("lance_sang") };
			C.Upgrades = ArcUpgrades::For(C.Id);
			Out.Add(C);
		}
		// ---------------- MUSICIEN ----------------
		{
			FArcClassDef C;
			C.Id = TEXT("musicien"); C.Name = TEXT("Mariachi"); C.ResourceName = TEXT("Fougue");
			C.Desc = TEXT("Sa guitare entraîne les alliés et fait danser les ennemis.");
			C.Health = 180; C.Resource = 130; C.Regen = 15; C.Speed = 590;
			C.Color = FLinearColor(0.04f, 0.40f, 0.48f); C.Trim = FLinearColor(0.75f, 0.3f, 0.06f);

			// Deux modes, LT pour changer (ArcMusic) : l'accord n'utilise que le rayon et le rythme, les notes tout le reste.
			FArcAbility A0 = Make(TEXT("accord"), TEXT("Accord entraînant"), EArcForm::Chord, 0.6f, 0, 9, TEXT("Donne du rythme à tous les alliés proches."));
			A0.Windup = 0.15f;
			A0.Radius = 900; A0.bHasSelfStatus = true; A0.SelfStatus = EArcStatus::Haste; A0.SelfStatusDur = 3.5f;
			A0.Speed = 1250; A0.Size = 24; A0.Life = 1.8f; A0.Count = 2; A0.SpreadDeg = 50; A0.Homing = 420; A0.Color = FLinearColor(1.f, 0.5f, 0.06f);

			FArcAbility A1 = Make(TEXT("danse"), TEXT("Danse endiablée"), EArcForm::Nova, 11, 30, 12, TEXT("Les ennemis autour de toi se mettent à danser et n'attaquent plus."));
			A1.Windup = 0.30f;
			A1.Radius = 520; A1.Dance = 2.2f; A1.Color = FLinearColor(1.f, 0.45f, 0.75f);

			FArcAbility A2 = Make(TEXT("pinata"), TEXT("Piñata"), EArcForm::Decoy, 13, 35, 34, TEXT("Les monstres se jettent dessus. Elle éclate en bonbons qui soignent."));
			A2.Windup = 0.32f;
			A2.Range = 1200; A2.Radius = 480; A2.ZoneDuration = 5; A2.Heal = 15; A2.bHealPct = true; A2.Color = FLinearColor(0.95f, 0.12f, 0.3f);

			FArcAbility A3 = Make(TEXT("grito"), TEXT("Grito"), EArcForm::Cone, 8, 22, 20, TEXT("Un grand cri qui repousse et marque les ennemis."));
			A3.Windup = 0.36f;
			A3.Range = 800; A3.AngleDeg = 85; A3.Push = 1200; A3.Mark = 6; A3.Color = FLinearColor(1.f, 0.8f, 0.25f);

			FArcAbility A4 = Make(TEXT("fiesta"), TEXT("Fiesta"), EArcForm::Zone, 20, 50, 0, TEXT("Les alliés proches frappent plus fort et vont plus vite."));
			A4.Windup = 0.45f;
			A4.Range = 1000; A4.Radius = 480; A4.ZoneKind = EArcZoneKind::Fiesta; A4.ZoneDuration = 6; A4.bHealPct = true; A4.Color = FLinearColor(1.f, 0.5f, 0.06f);

			FArcAbility A5 = Make(TEXT("danse_macabre"), TEXT("Danse macabre"), EArcForm::Nova, 16, 45, 22, TEXT("De petits danseurs morts sortent de terre et se battent pour toi."));
			A5.Windup = 0.40f;
			A5.Radius = 520; A5.Dance = 1.6f; A5.Count = 3; A5.ServantLife = 18; A5.Color = FLinearColor(0.2f, 1.f, 0.42f);

			// Seulement à plusieurs. Le sort rejoué est choisi dans ArcMusic (EchoSource) ; Range n'est qu'une portée d'affichage.
			FArcAbility A6 = Make(TEXT("echo"), TEXT("Écho"), EArcForm::Echo, 10, 35, 0, TEXT("Ta guitare rejoue le dernier sort d'un allié, en plus faible."));
			A6.Windup = 0.30f;
			A6.Range = 1400; A6.Radius = 420; A6.EchoPower = 0.6f; A6.bCoop = true; A6.Color = FLinearColor(0.35f, 0.75f, 1.f);

			FArcAbility A7 = Make(TEXT("berceuse"), TEXT("Berceuse"), EArcForm::Nova, 14, 35, 0, TEXT("Les petits ennemis s'endorment. Le premier coup fait double dégât."));
			A7.Windup = 0.45f;
			A7.Radius = 620; A7.Sleep = 5; A7.Color = FLinearColor(0.45f, 0.45f, 1.f);

			FArcAbility A8 = Make(TEXT("bolero"), TEXT("Boléro"), EArcForm::Nova, 13, 45, 7.2f, TEXT("Chaque note frappe plus fort, jusqu'à un grand coup final."));
			A8.Windup = 0.30f;
			A8.Radius = 600; A8.Hits = 7; A8.Crescendo = 0.35f; A8.FinalBlow = 2.5f; A8.Push = 900; A8.Color = FLinearColor(1.f, 0.42f, 0.08f);

			C.Abilities = { A0, A1, A2, A3, A4, A5, A6, A7, A8 };
			C.Start = { TEXT("danse"), TEXT("pinata") };
			C.Upgrades = ArcUpgrades::For(C.Id);
			Out.Add(C);
		}
		// ---------------- PISTOLERO ---------------- (se débloque à la fin de la zone 2 : ArcDeblocage)
		{
			FArcClassDef C;
			C.Id = TEXT("pistolero"); C.Name = TEXT("Pistolero"); C.ResourceName = TEXT("Sang-froid");
			C.Desc = TEXT("Revolver de loin, tromblon de près, et de la dynamite plein les poches.");
			C.Health = 175; C.Resource = 120; C.Regen = 15; C.Speed = 595;
			C.Color = FLinearColor(0.75f, 0.2f, 0.03f); C.Trim = FLinearColor(0.13f, 0.03f, 0.12f);
			const FLinearColor Brass(1.f, 0.55f, 0.08f), Rope(0.85f, 0.6f, 0.25f);

			// Deux armes, LT pour changer. Ici le revolver ; ArcPistolero en tire le tromblon et l'akimbo, ArcPistoleroCore les chargeurs.
			FArcAbility A0 = Make(TEXT("revolver"), TEXT("Revolver"), EArcForm::Projectile, 0.31f, 0, 13, TEXT("Six balles rapides, puis il recharge."));
			A0.Windup = 0.06f;
			A0.Speed = 4200; A0.Size = 24; A0.Life = 0.35f; A0.Color = Brass;

			FArcAbility A1 = Make(TEXT("dynamite"), TEXT("Dynamite"), EArcForm::Bomb, 4, 25, 34, TEXT("Un bâton lancé où tu vises. Il éclate au premier ennemi touché."));
			A1.Windup = 0.24f;
			A1.Range = 1100; A1.Radius = 420; A1.bHeavy = true; A1.Color = FLinearColor(1.f, 0.4f, 0.05f);

			FArcAbility A2 = Make(TEXT("barillet"), TEXT("Vide-barillet"), EArcForm::Projectile, 4.5f, 25, 9, TEXT("Six balles d'un coup, réparties entre les ennemis devant toi."));
			A2.Windup = 0.20f;
			A2.Speed = 4200; A2.Size = 26; A2.Life = 0.35f; A2.Count = 6; A2.Color = Brass;

			FArcAbility A3 = Make(TEXT("lasso"), TEXT("Lasso"), EArcForm::Hook, 5, 20, 16, TEXT("Attrape un ennemi et le ramène à portée de tromblon."));
			A3.Windup = 0.32f;
			A3.Range = 1100; A3.Radius = 110; A3.Stun = 0.8f; A3.Color = Rope;

			FArcAbility A4 = Make(TEXT("recul"), TEXT("Coup de recul"), EArcForm::Cone, 5, 25, 42, TEXT("Un énorme coup de tromblon, qui t'envoie en arrière."));
			A4.Windup = 0.26f;
			A4.Range = 620; A4.AngleDeg = 70; A4.Push = 1100; A4.bHeavy = true; A4.Perk.Recoil = 900; A4.Color = FLinearColor(1.f, 0.45f, 0.1f);

			FArcAbility A5 = Make(TEXT("ricochet"), TEXT("Balle folle"), EArcForm::Projectile, 3.5f, 20, 30, TEXT("Une balle qui rebondit d'un ennemi à l'autre, trois fois."));
			A5.Windup = 0.28f;
			A5.Speed = 3600; A5.Size = 30; A5.Life = 0.9f; A5.Bounces = 3; A5.Color = FLinearColor(1.f, 0.8f, 0.2f);

			FArcAbility A6 = Make(TEXT("midi_pile"), TEXT("Midi pile"), EArcForm::Noon, 13, 50, 45, TEXT("Une balle pour chaque ennemi que tu vois, tous en même temps."));
			A6.Windup = 0.48f;
			A6.Speed = 4600; A6.Size = 16; A6.Life = 0.5f; A6.Range = 1200; A6.bHeavy = true; A6.bRare = true; A6.Color = FLinearColor(1.f, 0.7f, 0.15f);

			C.Abilities = { A0, A1, A2, A3, A4, A5, A6 };
			C.Start = { TEXT("dynamite"), TEXT("barillet") };
			C.Upgrades = ArcUpgrades::For(C.Id);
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
		// Nom : ce que c'est. Texte : ce que ça change, en une ligne, avec le chiffre (il s'affiche au-dessus de l'objet au sol).
		TArray<FArcItemDef> I;
		// --- Armes : changent l'attaque de base ---
		I.Add(Item(TEXT("lame_orage"), TEXT("Arme de foudre"), EArcItemSlot::Weapon, Arc::ElementColor(EArcElement::Lightning), false,
			TEXT("Étourdit les ennemis mouillés."), [](FArcKit& K) { K.Abilities[0].Element = EArcElement::Lightning; K.Abilities[0].Color = Arc::ElementColor(EArcElement::Lightning); }));
		I.Add(Item(TEXT("eclat_nord"), TEXT("Arme de glace"), EArcItemSlot::Weapon, Arc::ElementColor(EArcElement::Cold), false,
			TEXT("Ralentit, puis gèle au 2e coup."), [](FArcKit& K) { K.Abilities[0].Element = EArcElement::Cold; K.Abilities[0].Color = Arc::ElementColor(EArcElement::Cold); }));
		I.Add(Item(TEXT("lame_venin"), TEXT("Arme de poison"), EArcItemSlot::Weapon, Arc::ElementColor(EArcElement::Poison), false,
			TEXT("6 dégâts par seconde pendant 5 s."), [](FArcKit& K) { K.Abilities[0].Element = EArcElement::Poison; K.Abilities[0].Color = Arc::ElementColor(EArcElement::Poison); }));
		I.Add(Item(TEXT("eventail_cimes"), TEXT("Arme de vent"), EArcItemSlot::Weapon, Arc::ElementColor(EArcElement::Wind), false,
			TEXT("Repousse les ennemis volants."), [](FArcKit& K) { K.Abilities[0].Element = EArcElement::Wind; K.Abilities[0].Color = Arc::ElementColor(EArcElement::Wind); }));
		I.Add(Item(TEXT("trident"), TEXT("Arme d'eau"), EArcItemSlot::Weapon, FLinearColor(0.1f, 0.8f, 0.75f), true,
			TEXT("+25 % de dégâts. Mouille les ennemis."), [](FArcKit& K) {
				FArcAbility& A = K.Abilities[0]; A.Element = EArcElement::Water; A.Damage *= 1.25f; A.Color = FLinearColor(0.1f, 0.8f, 0.75f); }));
		I.Add(Item(TEXT("croc_vorgath"), TEXT("Arme de feu"), EArcItemSlot::Weapon, FLinearColor(1.f, 0.35f, 0.05f), true,
			TEXT("+25 % de dégâts. Brûle pendant 4 s."), [](FArcKit& K) {
				FArcAbility& A = K.Abilities[0]; A.Element = EArcElement::Fire; A.Damage *= 1.25f; A.Color = FLinearColor(1.f, 0.35f, 0.05f); }));

		// --- Armures : changent les règles du héros ---
		I.Add(Item(TEXT("cuirasse"), TEXT("Armure d'acier"), EArcItemSlot::Armor, FLinearColor(0.7f, 0.74f, 0.8f), false,
			TEXT("-35 % de dégâts subis, +50 % par la foudre."), [](FArcKit& K) { K.Armor += 0.35f; K.bMetal = true; }));
		I.Add(Item(TEXT("ecailles"), TEXT("Armure de dragon"), EArcItemSlot::Armor, FLinearColor(0.9f, 0.3f, 0.1f), false,
			TEXT("Le feu ne te blesse plus."), [](FArcKit& K) { K.bFireImmune = true; }));
		I.Add(Item(TEXT("noye"), TEXT("Bottes rapides"), EArcItemSlot::Armor, FLinearColor(0.2f, 0.4f, 0.7f), false,
			TEXT("+10 % de vitesse."), [](FArcKit& K) { K.bSwimAlways = true; K.SpeedMul *= 1.1f; }));
		I.Add(Item(TEXT("robe_orage"), TEXT("Armure d'orage"), EArcItemSlot::Armor, FLinearColor(0.95f, 0.9f, 0.4f), false,
			TEXT("Ta foudre : +30 %. Elle ne t'étourdit plus."), [](FArcKit& K) { K.bStormborn = true; }));

		// --- Reliques : capacité bonus sur la touche D ---
		{
			FArcAbility A = Make(TEXT("tentacules"), TEXT("Tentacules"), EArcForm::Zone, 14, 30, 34, TEXT("Un tentacule jaillit à côté de chaque ennemi et le frappe."));
			A.Windup = 0.40f;
			A.Range = 1800; A.Radius = 380; A.ZoneKind = EArcZoneKind::Tentacles; A.ZoneDuration = 4.5f; A.Element = EArcElement::Water; A.Stun = 0.8f;
			A.Color = FLinearColor(0.45f, 0.2f, 0.55f);
			I.Add(Item(TEXT("relique_tentacules"), TEXT("Pouvoir : tentacules"), EArcItemSlot::Relic, A.Color, true,
				TEXT("Un tentacule frappe chaque ennemi."), [A](FArcKit& K) { SetRelic(K, A); }));
		}
		{
			FArcAbility A = Make(TEXT("souffle"), TEXT("Souffle de feu"), EArcForm::Cone, 12, 35, 48, TEXT("Un souffle de dragon."));
			A.Windup = 0.45f;
			A.Range = 1000; A.AngleDeg = 55; A.Element = EArcElement::Fire; A.bLeaveZone = true; A.LeaveKind = EArcZoneKind::Fire;
			A.LeaveRadius = 260; A.LeaveDuration = 4; A.LeaveDps = 12; A.Color = Arc::ElementColor(EArcElement::Fire);
			I.Add(Item(TEXT("relique_souffle"), TEXT("Pouvoir : souffle de feu"), EArcItemSlot::Relic, A.Color, true,
				TEXT("Brûle tout devant toi."), [A](FArcKit& K) { SetRelic(K, A); }));
		}
		{
			FArcAbility A = Make(TEXT("glas"), TEXT("Onde de glace"), EArcForm::Nova, 15, 35, 26, TEXT("Onde de froid autour de toi."));
			A.Windup = 0.35f;
			A.Radius = 650; A.Element = EArcElement::Cold; A.Color = Arc::ElementColor(EArcElement::Cold);
			I.Add(Item(TEXT("relique_glas"), TEXT("Pouvoir : onde de glace"), EArcItemSlot::Relic, A.Color, false,
				TEXT("Ralentit les ennemis autour de toi."), [A](FArcKit& K) { SetRelic(K, A); }));
		}
		{
			FArcAbility A = Make(TEXT("tonnerre"), TEXT("Éclair"), EArcForm::Chain, 10, 30, 30, TEXT("Éclair qui rebondit 6 fois."));
			A.Windup = 0.35f;
			A.Range = 2200; A.Bounces = 6; A.Element = EArcElement::Lightning; A.Color = Arc::ElementColor(EArcElement::Lightning);
			I.Add(Item(TEXT("relique_tonnerre"), TEXT("Pouvoir : éclair"), EArcItemSlot::Relic, A.Color, false,
				TEXT("Rebondit d'ennemi en ennemi."), [A](FArcKit& K) { SetRelic(K, A); }));
		}
		// l'élément des armes se lit dans leur effet : une seule source
		for (FArcItemDef& D : I)
		{
			if (D.Slot != EArcItemSlot::Weapon) continue;
			FArcKit K;
			K.Abilities.SetNum(ArcData::NumSlots);
			D.Apply(K);
			D.BaseElement = K.Abilities[0].Element;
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
		if (const FArcUpgradeDef* U = ArcUpgrades::FindDamage(UpgradeId))
		{
			const FArcClassDef* C = FindClass(ClassId);
			if (C && (C->Abilities[0].Id == U->For || FindSpell(ClassId, U->For))) return U;
		}
		// l'amélioration d'un sort appris d'une autre classe ; chaque nom n'existe qu'une fois
		for (const FArcClassDef& C : Classes()) for (const FArcUpgradeDef& U : C.Upgrades) if (U.Id == UpgradeId) return &U;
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

	/** Force des sorts, après toutes les améliorations. Pas pour l'attaque de base. Les effets (étourdir, brûler, marquer) ne changent pas. */
	static void Strengthen(FArcAbility& A, float Power = ArcBalance::SpellPower)
	{
		for (float* Value : { &A.Damage, &A.ExplodeDamage, &A.LeaveDps, &A.ZoneDps, &A.Perk.PulseDamage, &A.Perk.StrikeDamage, &A.Heal, &A.SelfHeal, &A.Perk.EndBlast }) *Value *= Power;
	}

	FArcKit BuildKit(FName ClassId, const TArray<FName>& Spells, const TArray<FName>& Upgrades, const TArray<FName>& ItemIds, EArcElement BaseElement)
	{
		FArcKit K;
		const FArcClassDef* C = FindClass(ClassId);
		if (!C) C = &Classes()[0];
		K.Abilities.SetNum(NumSlots); // les emplacements sans sort ni relique restent vides
		K.Abilities[0] = C->Abilities[0];
		for (int32 i = 0; i < FMath::Min(Spells.Num(), MaxSpells); ++i)
		{
			if (const FArcAbility* A = FindSpell(C->Id, Spells[i])) K.Abilities[1 + i] = *A;
		}

		// les variantes d'abord : une amélioration donne le même résultat, prise avant ou après
		for (const bool bVariant : { true, false })
		{
			for (const FName& U : Upgrades)
			{
				const FArcUpgradeDef* D = FindUpgrade(C->Id, U);
				if (D && !D->bDamage && D->bVariant == bVariant && D->Apply) D->Apply(K);
			}
		}
		// puis les cartes de dégâts, qui multiplient tout ce que le sort est devenu
		for (const FName& U : Upgrades)
		{
			const FArcUpgradeDef* D = FindUpgrade(C->Id, U);
			if (D && D->bDamage) D->Apply(K);
		}
		for (const FName& Id : ItemIds)
		{
			if (const FArcItemDef* D = FindItem(Id))
			{
				if (D->Apply) D->Apply(K);
			}
		}
		if (BaseElement != EArcElement::None) // dernier élément obtenu, par une carte ou par une arme
		{
			K.Abilities[0].Element = BaseElement;
			K.Abilities[0].Color = Arc::ElementColor(BaseElement);
		}
		for (FArcAbility& A : K.Abilities)
		{
			A.Cooldown *= K.CooldownMul;
			// sort commun ou relique que la classe ne pourrait jamais payer (8 serviteurs au plus) : elle le paie avec sa vie
			if (A.Cost > C->Resource) { A.Cost = 0.f; A.LifeCost = FMath::Max(A.LifeCost, 0.08f); }
			ArcLisible::Calm(A, &A == &K.Abilities[0]);
		}
		for (int32 i = 1; i < K.Abilities.Num(); ++i) Strengthen(K.Abilities[i]);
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

	// ----- Sorts appris et cartes de choix -----

	static const TArray<FArcAbility>& CommonSpells()
	{
		// les reliques ordinaires existent aussi en sort, pour toutes les classes
		static const TArray<FArcAbility> S = []()
		{
			TArray<FArcAbility> Out;
			for (const TCHAR* Id : { TEXT("relique_glas"), TEXT("relique_tonnerre") })
			{
				FArcKit K;
				if (const FArcItemDef* D = FindItem(FName(Id))) D->Apply(K);
				if (K.Abilities.IsValidIndex(RelicSlot)) Out.Add(K.Abilities[RelicSlot]);
			}
			return Out;
		}();
		return S;
	}

	const FArcAbility* FindSpell(FName ClassId, FName SpellId)
	{
		if (const FArcClassDef* C = FindClass(ClassId))
		{
			for (int32 i = 1; i < C->Abilities.Num(); ++i)
			{
				if (C->Abilities[i].Id == SpellId) return &C->Abilities[i];
			}
		}
		if (const FArcAbility* A = CommonSpells().FindByPredicate([SpellId](const FArcAbility& It) { return It.Id == SpellId; })) return A;
		const FArcClassDef* Home = HomeOf(SpellId); // dès l'Ouest, il peut venir d'une autre classe
		return Home && Home->Id != ClassId ? Home->Abilities.FindByPredicate([SpellId](const FArcAbility& A) { return A.Id == SpellId; }) : nullptr;
	}

	const FArcClassDef* HomeOf(FName SpellId)
	{
		for (const FArcClassDef& C : Classes())
		{
			for (int32 i = 1; i < C.Abilities.Num(); ++i) if (C.Abilities[i].Id == SpellId) return &C;
		}
		return nullptr;
	}

	TArray<FName> MixSpells(FName ClassId)
	{
		// le livre du nécromancien et ses serviteurs, la masse du clerc, les armes du pistolero : rien à faire sans eux
		static const TArray<FName> Bound = { FName(TEXT("sacrifice")), FName(TEXT("festin")), FName(TEXT("arme_benie")), FName(TEXT("barillet")), FName(TEXT("recul")) };
		TArray<FName> Out;
		for (const FArcClassDef& C : Classes())
		{
			if (C.Id == ClassId) continue;
			for (int32 i = 1; i < C.Abilities.Num(); ++i) if (!C.Abilities[i].bCoop && !Bound.Contains(C.Abilities[i].Id)) Out.Add(C.Abilities[i].Id);
		}
		return Out;
	}

	FName TrophyFor(EArcTitan Titan)
	{
		switch (Titan)
		{
		case EArcTitan::Matriarche: return TEXT("titan_matriarche");
		case EArcTitan::Micacael: return TEXT("titan_micacael");
		case EArcTitan::Forge: return TEXT("titan_forge");
		case EArcTitan::Conservateur: return TEXT("titan_conservateur");
		case EArcTitan::Vorgath: return TEXT("titan_vorgath");
		default: return NAME_None;
		}
	}

	TArray<FName> LearnableSpells(FName ClassId, bool bCoop)
	{
		TArray<FName> Out;
		if (const FArcClassDef* C = FindClass(ClassId))
		{
			for (int32 i = 1; i < C->Abilities.Num(); ++i) if (bCoop || !C->Abilities[i].bCoop) Out.Add(C->Abilities[i].Id);
		}
		for (const FArcAbility& A : CommonSpells()) Out.Add(A.Id);
		return Out;
	}

	TArray<FName> StartSpells(FName ClassId, bool bCoop)
	{
		const FArcClassDef* C = FindClass(ClassId);
		if (!C) return {};
		TArray<FName> Out = C->Start;
		if (!ArcJeu::bRandomStart || Out.Num() < 2) return Out;
		TArray<FName> Others;
		for (int32 i = 1; i < C->Abilities.Num(); ++i)
		{
			const FArcAbility& A = C->Abilities[i];
			if (A.Id != Out[0] && !A.bRare && (bCoop || !A.bCoop)) Others.Add(A.Id);
		}
		if (Others.Num() > 0) Out[1] = Others[FMath::RandRange(0, Others.Num() - 1)];
		return Out;
	}

	static void AddEffect(TArray<FArcEffectInfo>& Out, EArcStatus S, const FString& Text, float Seconds)
	{
		const FName Icon(*Arc::StatusIcon(S));
		if (Out.ContainsByPredicate([Icon](const FArcEffectInfo& E) { return E.Icon == Icon; })) return;
		Out.Add({ Icon, Arc::StatusName(S), Text, Arc::StatusUiColor(S), Seconds });
	}

	static void AddElement(TArray<FArcEffectInfo>& Out, EArcElement E)
	{
		// durées et dégâts : voir AArcCharacterBase::ApplyElement et le Tick des statuts
		switch (E)
		{
		case EArcElement::Fire: AddEffect(Out, EArcStatus::Burning, TEXT("10+ dégâts par seconde"), 4.f); break;
		case EArcElement::Cold: AddEffect(Out, EArcStatus::Chilled, TEXT("Ralentit, puis gèle au 2e coup"), 4.f); break;
		case EArcElement::Lightning: AddEffect(Out, EArcStatus::Shocked, TEXT("Étourdit une cible mouillée"), 1.3f); break;
		case EArcElement::Water: AddEffect(Out, EArcStatus::Wet, TEXT("La foudre fait 50 % de plus"), 8.f); break;
		case EArcElement::Oil: AddEffect(Out, EArcStatus::Oiled, TEXT("Explose au contact du feu"), 10.f); break;
		case EArcElement::Poison: AddEffect(Out, EArcStatus::Poisoned, TEXT("6+ dégâts par seconde"), 5.f); break;
		case EArcElement::Wind: Out.Add({ TEXT("Push"), TEXT("Vent"), TEXT("Pousse l'eau, attise le feu du bois"), Arc::ElementColor(E), 0.f }); break;
		default: break;
		}
	}

	float DrunkPower(float Part) { return 1.f + (ArcJeu::DrunkDamage - 1.f) * Part; }

	/** « 1,8 », « 2 ». */
	static FString Times(float X)
	{
		return FMath::IsNearlyEqual(X, FMath::RoundToFloat(X), 0.05f) ? FString::Printf(TEXT("%.0f"), X) : FString::Printf(TEXT("%.1f"), X).Replace(TEXT("."), TEXT(","));
	}

	TArray<FArcEffectInfo> Effects(const FArcAbility& A)
	{
		TArray<FArcEffectInfo> Out;
		const bool bZone = A.Form == EArcForm::Zone;
		if (bZone && A.ZoneKind == EArcZoneKind::StormCloud) AddElement(Out, EArcElement::Water);
		AddElement(Out, A.Element);
		if (A.Stun > 0.f) AddEffect(Out, EArcStatus::Stunned, TEXT("Ne peut plus rien faire"), A.Stun);
		if (A.Dance > 0.f) AddEffect(Out, EArcStatus::Dancing, TEXT("Danse au lieu d'attaquer"), A.Dance);
		if (A.Sleep > 0.f) AddEffect(Out, EArcStatus::Asleep, TEXT("Dort jusqu'au premier coup (sauf les boss)"), A.Sleep);
		if (A.Bleed > 0.f) AddEffect(Out, EArcStatus::Bleeding, TEXT("6 dégâts par seconde"), A.Bleed);
		if (A.Mark > 0.f) AddEffect(Out, EArcStatus::Marked, TEXT("Subit 30 % de dégâts en plus"), A.Mark);
		if (A.bHasSelfStatus && A.SelfStatus == EArcStatus::Frenzy) AddEffect(Out, EArcStatus::Frenzy, TEXT("Tu frappes 35 % plus fort"), A.SelfStatusDur);
		if (A.bHasSelfStatus && A.SelfStatus == EArcStatus::Haste) AddEffect(Out, EArcStatus::Haste, TEXT("Avance et attaque plus vite"), A.SelfStatusDur);
		if (A.bHasSelfStatus && A.SelfStatus == EArcStatus::Shielded) AddEffect(Out, EArcStatus::Shielded, TEXT("Tu subis 2 fois moins de dégâts"), A.SelfStatusDur);
		if (A.Perk.Drunk > 0.f)
		{
			AddEffect(Out, EArcStatus::Drunk, FString::Printf(TEXT("Tous tes dégâts x%s"), *Times(DrunkPower(A.Perk.Drunk))), ArcJeu::DrunkTime);
			Out.Add({ TEXT("Heal"), TEXT("Soins"), FString::Printf(TEXT("Soûl, tu soignes à %.0f %%"), ArcJeu::DrunkHeal * 100.f), FLinearColor::FromSRGBColor(FColor(0x4F, 0xD9, 0x83)), ArcJeu::DrunkTime });
		}
		if (bZone && A.ZoneKind == EArcZoneKind::Fiesta)
		{
			if (A.Perk.bDanceFloor) AddEffect(Out, EArcStatus::Dancing, TEXT("Les ennemis dansent par moments"), A.ZoneDuration);
			else AddEffect(Out, EArcStatus::Frenzy, TEXT("Les alliés frappent 35 % plus fort"), A.ZoneDuration);
			AddEffect(Out, EArcStatus::Haste, TEXT("Les alliés avancent plus vite"), A.ZoneDuration);
		}
		if (A.bLeaveZone && A.LeaveKind == EArcZoneKind::Fire)
		{
			AddEffect(Out, EArcStatus::Burning, FString::Printf(TEXT("Sol en feu : %.0f par seconde"), ArcElem::StoneDps(A.LeaveDps, A.LeaveDuration)), ArcElem::StoneLasts);
		}
		if (A.bLeaveZone && A.LeaveKind == EArcZoneKind::Puddle) AddElement(Out, EArcElement::Water);
		const FLinearColor Green = FLinearColor::FromSRGBColor(FColor(0x4F, 0xD9, 0x83));
		if (A.Heal > 0.f)
		{
			Out.Insert({ TEXT("Heal"), TEXT("Soin"), A.bHealPct ? FString::Printf(TEXT("Rend %.0f %% de la vie%s"), A.Heal, bZone ? TEXT(" par seconde") : TEXT("")) : bZone ? FString::Printf(TEXT("Rend %.0f vie par seconde"), A.Heal) : FString::Printf(TEXT("Rend %.0f points de vie"), A.Heal), Green, bZone ? A.ZoneDuration : 0.f }, 0);
		}
		if (A.Leech > 0.f) Out.Add({ TEXT("Heal"), TEXT("Vol de vie"), FString::Printf(TEXT("Te rend %.0f %% des dégâts"), A.Leech * 100.f), Green, 0.f });
		if (A.LifeGain > 0.f) Out.Add({ TEXT("Heal"), TEXT("Vie reprise"), bZone ? FString::Printf(TEXT("%.1f %% de ta vie par seconde et par ennemi"), A.LifeGain * 100.f) : FString::Printf(TEXT("%.0f %% de ta vie par serviteur"), A.LifeGain * 100.f), Green, bZone ? A.ZoneDuration : 0.f });
		if (A.LifeCost > 0.f) Out.Add({ TEXT("Bleeding"), TEXT("Prix du sang"), FString::Printf(TEXT("Coûte %.0f %% de ta vie"), A.LifeCost * 100.f), Arc::StatusUiColor(EArcStatus::Bleeding), 0.f });
		if (A.SelfHeal > 0.f) Out.Add({ TEXT("Heal"), TEXT("Soin"), FString::Printf(TEXT("Te rend %.0f points de vie"), A.SelfHeal), Green, 0.f });
		if (A.Perk.bFromAlly) AddEffect(Out, EArcStatus::Haste, TEXT("Ton allié avance et attaque plus vite"), 4.f);
		if (A.Push > 0.f) Out.Add({ TEXT("Push"), TEXT("Recul"), TEXT("Repousse les ennemis"), FLinearColor::FromSRGBColor(FColor(0xF0, 0xDF, 0xC0)), 0.f });
		return Out;
	}

	static FString Secs(float S)
	{
		return FMath::IsNearlyEqual(S, FMath::RoundToFloat(S), 0.05f) ? FString::Printf(TEXT("%.0f s"), S) : FString::Printf(TEXT("%.1f s"), S).Replace(TEXT("."), TEXT(","));
	}

	FString Numbers(const FArcAbility& A, float Scale)
	{
		const float D = A.Damage * Scale;
		if (A.Form == EArcForm::Raise) return FString::Printf(TEXT("%d serviteurs pendant %s"), A.Count, *Secs(A.ServantLife));
		if (A.Form == EArcForm::Sacrifice && A.Perk.bDevour) return FString(TEXT("Tes serviteurs deviennent ta vie"));
		if (A.Form == EArcForm::Echo)
		{
			const float Part = A.EchoPower * A.Boost * 100.f;
			if (A.Hits > 1) return FString::Printf(TEXT("%d fois %.0f %% de la force du sort"), A.Hits, Part);
			return FString::Printf(TEXT("%.0f %% de la force du sort"), Part);
		}
		if (A.Sleep > 0.f)
		{
			if (A.Perk.EndBlast > 0.f) return FString::Printf(TEXT("Premier coup x%.0f, puis %.0f dégâts autour"), A.SleepBlow, A.Perk.EndBlast * Scale);
			return FString::Printf(TEXT("Premier coup : dégâts x%.0f"), A.SleepBlow);
		}
		if (A.Perk.Drunk > 0.f)
		{
			const FString Hit = FString::Printf(TEXT("dégâts x%s pendant %s"), *Times(DrunkPower(A.Perk.Drunk)), *Secs(ArcJeu::DrunkTime));
			return D > 0.f ? FString::Printf(TEXT("%.0f dégâts, puis "), D) + Hit : TEXT("Tes ") + Hit;
		}
		if (A.Perk.bRiposteHeal) return FString(TEXT("Les coups encaissés deviennent ta vie"));
		if (D <= 0.f || A.Form == EArcForm::Chord) return FString();
		if (A.Form == EArcForm::Spirit) return FString::Printf(TEXT("%.0f dégâts par tir pendant %s"), D, *Secs(A.ZoneDuration)) + (A.Count > 1 ? FString::Printf(TEXT(", %d anges"), A.Count) : FString());
		if (A.Perk.bBless) return FString::Printf(TEXT("%.0f dégâts de plus par coup"), D);
		if (A.Perk.Riposte > 0.f) return FString::Printf(TEXT("%.0f dégâts, plus %.0f %% des coups encaissés"), D, A.Perk.Riposte * 100.f);
		if (A.Perk.Execute > 0.f) return FString::Printf(TEXT("%.0f dégâts, %.0f sous %.0f %% de vie"), D, D * A.Perk.Execute, A.Perk.ExecuteAt * 100.f);
		if (A.Form == EArcForm::Hook && A.Count > 1) return FString::Printf(TEXT("%.0f dégâts, accroche %d ennemis"), D, A.Count);
		if (A.Form == EArcForm::Decoy) return FString::Printf(TEXT("%.0f dégâts quand elle éclate"), D);
		if (A.Form == EArcForm::Drain) return FString::Printf(TEXT("%.0f dégâts par seconde"), D / FMath::Max(0.1f, A.Cooldown));
		if (A.Form == EArcForm::Sacrifice) return FString::Printf(TEXT("%.0f dégâts par serviteur"), D);
		if (A.Form == EArcForm::Fly) return FString::Printf(TEXT("%.0f dégâts par morsure, %s de vol"), D, *Secs(A.ZoneDuration));
		if (A.Form == EArcForm::Noon) return FString::Printf(TEXT("%.0f dégâts à %s ennemi"), D, A.Perk.bDuel ? TEXT("un seul") : TEXT("chaque")) + (A.Hits > 1 ? FString::Printf(TEXT(", %d fois"), A.Hits) : FString());
		if (A.Form == EArcForm::Bomb && A.Perk.Split > 0) return FString::Printf(TEXT("%.0f dégâts, puis %d petits bâtons"), D, A.Perk.Split);
		if (A.Perk.bAkimbo && A.Count <= 1) return FString::Printf(TEXT("2 tirs de %.0f dégâts"), D);
		if (A.Form == EArcForm::Zone)
		{
			const TCHAR* Per = A.ZoneKind == EArcZoneKind::StormCloud ? TEXT("par éclair") : A.ZoneKind == EArcZoneKind::Tentacles ? TEXT("par coup") : TEXT("par seconde");
			return FString::Printf(TEXT("%.0f dégâts %s pendant %s"), D, Per, *Secs(A.ZoneDuration));
		}
		if (A.Form == EArcForm::Chain) return FString::Printf(TEXT("%.0f dégâts, touche %d ennemis"), D, A.Bounces + 1);
		if (A.Form == EArcForm::Blink) return FString::Printf(TEXT("%.0f dégâts au départ et à l'arrivée"), D);
		if (A.ExplodeRadius > 0.f) return FString::Printf(TEXT("%.0f dégâts, puis %.0f d'explosion"), D, A.ExplodeDamage * Scale);
		if (A.Form == EArcForm::Nova && A.ServantLife > 0.f)
		{
			if (A.Count == 1) return FString::Printf(TEXT("%.0f dégâts, 1 danseur mort pendant %s"), D, *Secs(A.ServantLife));
			return FString::Printf(TEXT("%.0f dégâts, %d danseurs morts pendant %s"), D, A.Count, *Secs(A.ServantLife));
		}
		if (A.Crescendo > 0.f) return FString::Printf(TEXT("%d coups, de %.0f à %.0f, puis %.0f dégâts"), A.Hits, D, A.Beat(A.Hits - 2).Damage * Scale, A.Beat(A.Hits - 1).Damage * Scale);
		if (A.Hits > 1) return FString::Printf(TEXT("%d fois %.0f dégâts"), A.Hits, D);
		if (A.Count > 1) return FString::Printf(TEXT("%d tirs de %.0f dégâts"), A.Count, D);
		return FString::Printf(TEXT("%.0f dégâts"), D);
	}

	FArcCard DescribeOffer(FName ClassId, const FArcKit& Kit, FName Packed, float Scale)
	{
		FArcCard Card;
		const FArcOffer O = FArcOffer::Unpack(Packed);
		auto SpellIcon = [](FName Id) { return UArcForge::IconOf(Id); };
		if (O.Type == EArcOffer::Spell)
		{
			const FArcAbility* Found = FindSpell(ClassId, O.Id);
			if (!Found) return Card;
			FArcAbility Strong = *Found;
			Strengthen(Strong); // la carte montre les vrais chiffres
			const FArcAbility* A = &Strong;
			const FArcAbility* Old = O.Replaces.IsNone() ? nullptr : FindSpell(ClassId, O.Replaces);
			Card.Kind = Old ? TEXT("Remplace ") + Old->Name : FString(A->bRare ? TEXT("Sort rare") : TEXT("Nouveau sort"));
			Card.Name = A->Name;
			Card.Desc = A->Desc;
			Card.Numbers = Numbers(*A, Scale);
			Card.Icon = SpellIcon(A->Id);
			Card.Color = A->Color;
			Card.Effects = Effects(*A);
			Card.Type = Old ? EArcCardType::Swap : EArcCardType::Spell;
			for (int32 i = 1; i <= MaxSpells && Card.Slot == INDEX_NONE; ++i)
			{
				const FName Id = Kit.Abilities.IsValidIndex(i) ? Kit.Abilities[i].Id : NAME_None;
				if (Old ? Id == Old->Id : Id.IsNone()) Card.Slot = i;
			}
			Card.About = Old ? Old->Name : FString();
			if (Old) Card.AboutIcon = SpellIcon(Old->Id);
		}
		else if (O.Type == EArcOffer::Element)
		{
			if (!Kit.Abilities.IsValidIndex(0)) return Card;
			FArcAbility A = Kit.Abilities[0];
			A.Element = O.Element;
			Card.Kind = TEXT("Attaque de base");
			Card.Name = A.Name + TEXT(" : ") + Arc::ElementName(O.Element);
			Card.Desc = TEXT("La même attaque, avec un nouvel élément.");
			Card.Numbers = Numbers(A, Scale);
			Card.Icon = SpellIcon(A.Id);
			Card.Color = Arc::ElementColor(O.Element);
			AddElement(Card.Effects, O.Element);
			Card.Type = EArcCardType::Variant;
			Card.About = A.Name;
			Card.AboutIcon = Card.Icon;
			Card.Slot = 0;
		}
		else if (const FArcUpgradeDef* D = FindUpgrade(ClassId, O.Id))
		{
			Card.Name = D->Name;
			Card.Desc = D->Desc;
			Card.Kind = TEXT("Bonus permanent");
			Card.Icon = FName(*(TEXT("T_Bonus_") + D->Id.ToString()));
			Card.Color = FLinearColor(0.85f, 0.55f, 0.12f);
			if (D->bDamage)
			{
				// le chiffre, et rien d'autre à lire
				const FArcClassDef* C = FindClass(ClassId);
				int32 At = Kit.Abilities.IndexOfByPredicate([D](const FArcAbility& A) { return A.Id == D->For; });
				if (At == INDEX_NONE && C && C->Abilities[0].Id == D->For) At = 0; // l'attaque du musicien change de nom avec son mode
				if (!Kit.Abilities.IsValidIndex(At)) return Card;
				const FArcAbility& Was = Kit.Abilities[At];
				FArcAbility Now = Was;
				Now.SetBoost(Was.Boost + ArcUpgrades::DamageStep);
				const bool bHeal = Was.Form == EArcForm::Heal && Was.Damage <= 0.f;
				Card.Type = EArcCardType::Damage;
				Card.Kind = TEXT("Améliore ") + Was.Name;
				Card.Icon = SpellIcon(Was.Id);
				Card.Color = Was.Color;
				Card.Before = bHeal ? FString::Printf(TEXT("%.0f points de vie"), Was.Heal) : Numbers(Was, Scale);
				Card.Numbers = bHeal ? FString::Printf(TEXT("%.0f points de vie"), Now.Heal) : Numbers(Now, Scale);
				if (Card.Before == Card.Numbers) // serviteurs, accord : pas de chiffre à comparer
				{
					Card.Before.Reset();
					Card.Numbers.Reset();
				}
				Card.About = Was.Name;
				Card.AboutIcon = Card.Icon;
				Card.Slot = At;
				return Card;
			}
			const FArcAbility* Before = D->For.IsNone() ? nullptr : Kit.Abilities.FindByPredicate([D](const FArcAbility& A) { return A.Id == D->For; });
			if (Before)
			{
				FArcKit K = Kit;
				// une amélioration écrit ses propres chiffres : la force des sorts et celle des cartes se remettent par-dessus, comme dans BuildKit
				for (FArcAbility& A : K.Abilities) A.SetBoost(1.f);
				for (int32 i = 1; i < K.Abilities.Num(); ++i) Strengthen(K.Abilities[i], 1.f / ArcBalance::SpellPower);
				D->Apply(K);
				for (int32 i = 1; i < K.Abilities.Num(); ++i) Strengthen(K.Abilities[i]);
				for (int32 i = 0; i < K.Abilities.Num(); ++i) K.Abilities[i].SetBoost(Kit.Abilities[i].Boost);
				const FArcAbility* After = K.Abilities.FindByPredicate([D](const FArcAbility& A) { return A.Id == D->For; });
				Card.Kind = TEXT("Améliore ") + Before->Name;
				Card.Icon = FName(*(TEXT("T_Amel_") + D->Id.ToString())); // la sienne ; l'écran de choix montre celle du sort si elle manque
				Card.Color = After->Color;
				Card.Numbers = Numbers(*After, Scale);
				Card.Before = Numbers(*Before, Scale);
				if (Card.Before == Card.Numbers)
				{
					Card.Before.Reset(); // aucun chiffre ne change : la description suffit, en grand
					Card.Numbers.Reset();
				}
				Card.Type = D->bVariant ? EArcCardType::Variant : EArcCardType::Upgrade;
				Card.About = Before->Name;
				Card.AboutIcon = SpellIcon(D->For);
				Card.Slot = Kit.Abilities.IndexOfByPredicate([D](const FArcAbility& A) { return A.Id == D->For; });
				// seulement ce que l'amélioration ajoute, sinon les effets déjà connus
				const TArray<FArcEffectInfo> Old = Effects(*Before);
				Card.Effects = Effects(*After);
				Card.Effects.RemoveAll([&Old](const FArcEffectInfo& E) { return Old.ContainsByPredicate([&E](const FArcEffectInfo& P) { return P.Icon == E.Icon; }); });
			}
		}
		return Card;
	}
}

FArcAbility FArcAbility::Beat(int32 I) const
{
	FArcAbility B = *this;
	const bool bLast = I >= Hits - 1;
	B.Hits = 1;
	B.Damage *= (1.f + Crescendo * I) * (bLast ? FinalBlow : 1.f);
	B.Radius *= bLast ? 1.25f : 0.8f + 0.2f * I / FMath::Max(1, Hits - 1);
	B.bHeavy = bLast;
	if (!bLast)
	{
		B.Push = 0.f;
		B.Stun = 0.f;
		B.bLeaveZone = false;
	}
	return B;
}

void FArcAbility::SetBoost(float NewBoost)
{
	const float K = NewBoost / Boost;
	Boost = NewBoost;
	for (float* D : { &Damage, &ExplodeDamage, &LeaveDps, &ZoneDps, &Perk.PulseDamage, &Perk.StrikeDamage, &Perk.KillBlast, &Perk.EndBlast }) *D *= K;
	if (Form == EArcForm::Heal) Heal *= K;
}

FName FArcOffer::Pack() const
{
	if (Type == EArcOffer::Element) return FName(*(TEXT("element.") + Arc::ElementName(Element)));
	if (Type == EArcOffer::Upgrade) return Id;
	const FString S = TEXT("sort.") + Id.ToString();
	return FName(*(Replaces.IsNone() ? S : S + TEXT(".") + Replaces.ToString()));
}

FArcOffer FArcOffer::Unpack(FName Packed)
{
	FArcOffer O;
	TArray<FString> P;
	Packed.ToString().ParseIntoArray(P, TEXT("."));
	if (P.Num() >= 2 && P[0] == TEXT("sort"))
	{
		O.Type = EArcOffer::Spell;
		O.Id = FName(*P[1]);
		if (P.Num() > 2) O.Replaces = FName(*P[2]);
	}
	else if (P.Num() == 2 && P[0] == TEXT("element"))
	{
		O.Type = EArcOffer::Element;
		O.Element = Arc::ParseElement(P[1]);
	}
	else O.Id = Packed;
	return O;
}
