#include "ArcUpgrades.h"

namespace ArcUpgradeTable
{
	/** Le changement ne porte que sur le sort concerné, et seulement s'il est en main. */
	FArcUpgradeDef Make(bool bVariant, const TCHAR* Spell, const TCHAR* Id, const TCHAR* Name, const TCHAR* Desc, TFunction<void(FArcAbility&)> Fn)
	{
		FArcUpgradeDef U;
		U.Id = FName(Id);
		U.Name = Name;
		U.Desc = Desc;
		U.For = FName(Spell);
		U.bVariant = bVariant;
		const FName SpellId = U.For;
		U.Apply = [SpellId, Fn](FArcKit& K)
		{
			for (FArcAbility& A : K.Abilities) if (A.Id == SpellId) Fn(A);
		};
		return U;
	}

	FArcUpgradeDef Better(const TCHAR* Spell, const TCHAR* Id, const TCHAR* Name, const TCHAR* Desc, TFunction<void(FArcAbility&)> Fn)
	{
		return Make(false, Spell, Id, Name, Desc, MoveTemp(Fn));
	}

	FArcUpgradeDef Variant(const TCHAR* Spell, const TCHAR* Id, const TCHAR* Name, const TCHAR* Desc, TFunction<void(FArcAbility&)> Fn)
	{
		return Make(true, Spell, Id, Name, Desc, MoveTemp(Fn));
	}

	FArcUpgradeDef After(const TCHAR* Id, FArcUpgradeDef U) { U.After = FName(Id); return U; }
	FArcUpgradeDef Without(const TCHAR* Id, FArcUpgradeDef U) { U.Without = FName(Id); return U; }
	FArcUpgradeDef CoopOnly(FArcUpgradeDef U) { U.bCoop = true; return U; }

	void SetElement(FArcAbility& A, EArcElement E)
	{
		A.Element = E;
		A.Color = Arc::ElementColor(E);
	}

	void LeaveFire(FArcAbility& A, float Radius, float Duration, float Dps)
	{
		A.bLeaveZone = true;
		A.LeaveKind = EArcZoneKind::Fire;
		A.LeaveRadius = Radius;
		A.LeaveDuration = Duration;
		A.LeaveDps = Dps;
	}

	void AddWarrior(TArray<FArcUpgradeDef>& O)
	{
		O.Add(Better(TEXT("charge"), TEXT("belier"), TEXT("Onde de choc"), TEXT("La charge finit par une onde qui projette tout autour."),
			[](FArcAbility& A) { A.Perk.EndBlast = 45; A.Perk.EndBlastRadius = 500; }));
		O.Add(After(TEXT("belier"), Better(TEXT("charge"), TEXT("elan"), TEXT("Élan sans fin"), TEXT("Percute 2 ennemis d'un coup : la charge est prête aussitôt."),
			[](FArcAbility& A) { A.Perk.RechargeHits = 2; })));
		O.Add(Variant(TEXT("charge"), TEXT("charge_ardente"), TEXT("Charge ardente"), TEXT("Le feu remplace l'étourdissement : tout brûle sur ton passage."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Fire); A.Stun = 0; A.Perk.bTrail = true; }));

		O.Add(Better(TEXT("tourbillon"), TEXT("tempete_lames"), TEXT("Tempête de lames"), TEXT("Le tourbillon frappe 3 fois en te suivant."),
			[](FArcAbility& A) { A.Hits = 3; }));
		O.Add(After(TEXT("tempete_lames"), Better(TEXT("tourbillon"), TEXT("lames_folles"), TEXT("Lames folles"), TEXT("35 % de chances que le tourbillon éclate aussi ailleurs."),
			[](FArcAbility& A) { A.Perk.Echo = 0.35f; })));
		O.Add(Variant(TEXT("tourbillon"), TEXT("cyclone"), TEXT("Cyclone"), TEXT("Plus large, il aspire les ennemis vers toi au lieu de saigner."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Wind); A.Radius = 650; A.Bleed = 0; A.Damage = 40; A.Perk.Pull = 0.7f; }));

		O.Add(Better(TEXT("marteau"), TEXT("ricochet"), TEXT("Ricochet"), TEXT("Le marteau rebondit sur 3 autres ennemis."),
			[](FArcAbility& A) { A.Bounces = 3; }));
		O.Add(After(TEXT("ricochet"), Better(TEXT("marteau"), TEXT("retour"), TEXT("Retour au poing"), TEXT("Le marteau revient en frappant. Rattrapé, il recharge 2x plus vite."),
			[](FArcAbility& A) { A.Perk.bReturn = true; })));
		O.Add(Variant(TEXT("marteau"), TEXT("marteau_foudre"), TEXT("Marteau-foudre"), TEXT("La foudre tombe sur chaque ennemi touché, mais étourdit moins."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Lightning); A.Stun = 0.3f; A.Perk.StrikeDamage = 26; }));

		O.Add(Better(TEXT("cri"), TEXT("ralliement"), TEXT("Cri de ralliement"), TEXT("Frénésie pour tout le groupe, et un bouclier de 4 secondes."),
			[](FArcAbility& A) { A.Perk.bShareStatus = true; A.Perk.Shield = 4; }));
		O.Add(Better(TEXT("cri"), TEXT("soif_sang"), TEXT("Soif de sang"), TEXT("Chaque ennemi tué prolonge ta frénésie d'une demi-seconde."),
			[](FArcAbility& A) { A.Perk.FrenzyKill = 0.5f; }));
		O.Add(Variant(TEXT("cri"), TEXT("cri_givre"), TEXT("Cri de givre"), TEXT("Le cri gèle les ennemis au lieu de les étourdir."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Cold); A.Stun = 0; A.Hits = 2; A.Damage *= 0.9f; }));

		O.Add(Better(TEXT("bond"), TEXT("seisme"), TEXT("Séisme"), TEXT("L'atterrissage frappe plus large et étourdit."),
			[](FArcAbility& A) { A.Radius = 620; A.Stun = 1; A.Damage += 10; }));
		O.Add(After(TEXT("seisme"), Better(TEXT("bond"), TEXT("double_bond"), TEXT("Double bond"), TEXT("Tu peux sauter une deuxième fois aussitôt."),
			[](FArcAbility& A) { A.Perk.Charges = 2; })));
		O.Add(Variant(TEXT("bond"), TEXT("meteore"), TEXT("Météore"), TEXT("Tu retombes en feu : le sol brûle, mais rien n'est repoussé."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Fire); A.Push = 0; A.Damage += 4; LeaveFire(A, 320, 5, 16); }));

		O.Add(Better(TEXT("harpon"), TEXT("trois_crochets"), TEXT("Trois crochets"), TEXT("Le harpon ramène 3 ennemis d'un coup."),
			[](FArcAbility& A) { A.Count = 3; }));
		O.Add(Better(TEXT("harpon"), TEXT("crochets_barbeles"), TEXT("Crochets barbelés"), TEXT("Les ennemis accrochés saignent et restent marqués."),
			[](FArcAbility& A) { A.Bleed = 6; A.Mark = 6; A.Damage += 8; }));
		O.Add(Variant(TEXT("harpon"), TEXT("grappin"), TEXT("Grappin"), TEXT("C'est toi qui files vers l'ennemi, en frappant sur le passage."),
			[](FArcAbility& A) { A.Perk.bZip = true; A.Damage = 48; }));

		O.Add(Better(TEXT("represailles"), TEXT("defi"), TEXT("Défi"), TEXT("Les ennemis proches t'attaquent tous, pendant 4 secondes."),
			[](FArcAbility& A) { A.Perk.Lure = 1000; A.SelfStatusDur += 1; }));
		O.Add(Better(TEXT("represailles"), TEXT("revanche"), TEXT("Revanche"), TEXT("Les coups encaissés sont rendus bien plus fort."),
			[](FArcAbility& A) { A.Perk.Riposte += 1; A.Damage += 8; }));
		O.Add(Variant(TEXT("represailles"), TEXT("sang_pour_sang"), TEXT("Sang pour sang"), TEXT("Rien n'explose : à la fin, les coups encaissés te soignent."),
			[](FArcAbility& A) { A.Perk.bRiposteHeal = true; A.SelfStatusDur += 2; }));

		O.Add(Better(TEXT("coup_de_grace"), TEXT("sentence"), TEXT("Sentence"), TEXT("Le double de dégâts commence dès la moitié de la vie."),
			[](FArcAbility& A) { A.Perk.ExecuteAt = 0.5f; A.Damage += 6; }));
		O.Add(Better(TEXT("coup_de_grace"), TEXT("exemple"), TEXT("Pour l'exemple"), TEXT("Un ennemi achevé explose sur les autres."),
			[](FArcAbility& A) { A.Perk.KillBlast = 40; A.Perk.KillBlastRadius = 380; }));
		O.Add(Variant(TEXT("coup_de_grace"), TEXT("fendoir"), TEXT("Fendoir"), TEXT("Une onde file tout droit et traverse tout, sans rien achever."),
			[](FArcAbility& A) { A.Form = EArcForm::Projectile; A.Speed = 1700; A.Life = 0.7f; A.Size = 110; A.bPierce = true; A.Damage = 56; A.Perk.Execute = 0; A.Perk.bKillReady = false; }));
	}

	void AddMage(TArray<FArcUpgradeDef>& O)
	{
		O.Add(Better(TEXT("chaine"), TEXT("arc_fourchu"), TEXT("Éclair fourchu"), TEXT("Un deuxième éclair part vers un autre ennemi."),
			[](FArcAbility& A) { A.Perk.Fork = 1; }));
		O.Add(After(TEXT("arc_fourchu"), Better(TEXT("chaine"), TEXT("surcharge"), TEXT("Surcharge"), TEXT("Un ennemi tué par l'éclair explose à son tour."),
			[](FArcAbility& A) { A.Perk.KillBlast = 26; A.Perk.KillBlastRadius = 320; })));
		O.Add(Variant(TEXT("chaine"), TEXT("arc_givre"), TEXT("Arc de givre"), TEXT("Froid au lieu de foudre : il ralentit, puis gèle au 2e coup."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Cold); A.Bounces += 1; A.Damage = 34; }));

		O.Add(Better(TEXT("orage"), TEXT("deluge"), TEXT("Déluge"), TEXT("Le nuage laisse une grande flaque qui conduit la foudre."),
			[](FArcAbility& A) { A.bLeaveZone = true; A.LeaveKind = EArcZoneKind::Puddle; A.LeaveRadius = 600; A.LeaveDuration = 15; }));
		O.Add(Without(TEXT("nuage_fidele"), Better(TEXT("orage"), TEXT("nuage_chasseur"), TEXT("Nuage chasseur"), TEXT("Le nuage poursuit les ennemis bien plus vite."),
			[](FArcAbility& A) { A.Perk.bSeek = true; })));
		O.Add(Without(TEXT("nuage_chasseur"), Variant(TEXT("orage"), TEXT("nuage_fidele"), TEXT("Nuage fidèle"), TEXT("Le nuage reste au-dessus de toi et te suit partout."),
			[](FArcAbility& A) { A.Perk.bFollow = true; A.Radius = 420; A.Damage = 16; })));

		O.Add(Better(TEXT("boule_feu"), TEXT("sol_ardent"), TEXT("Sol ardent"), TEXT("La boule de feu laisse le sol en feu."),
			[](FArcAbility& A) { LeaveFire(A, 300, 5, 14); }));
		O.Add(Better(TEXT("boule_feu"), TEXT("eclats_feu"), TEXT("Éclats de feu"), TEXT("L'explosion lance 5 éclats de feu vers d'autres ennemis."),
			[](FArcAbility& A) { A.Perk.Split = 5; }));
		O.Add(Variant(TEXT("boule_feu"), TEXT("soleil_lent"), TEXT("Soleil lent"), TEXT("Une boule lente qui traverse tout et brûle en passant."),
			[](FArcAbility& A)
			{
				A.Speed = 550; A.Life = 3.2f; A.Size = 90; A.bPierce = true;
				A.ExplodeRadius = 0; A.ExplodeDamage = 0;
				A.Perk.PulseRadius = 260; A.Perk.PulseDamage = 10;
			}));

		O.Add(Better(TEXT("pas_foudre"), TEXT("sillage"), TEXT("Sillage"), TEXT("Tout ennemi sur ton trajet est frappé."),
			[](FArcAbility& A) { A.Perk.bTrail = true; }));
		O.Add(After(TEXT("sillage"), Better(TEXT("pas_foudre"), TEXT("double_pas"), TEXT("Double pas"), TEXT("Tu peux te téléporter une deuxième fois aussitôt."),
			[](FArcAbility& A) { A.Perk.Charges = 2; })));
		O.Add(Variant(TEXT("pas_foudre"), TEXT("pas_braise"), TEXT("Pas de braise"), TEXT("Feu au lieu de foudre : le sol brûle au départ et à l'arrivée."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Fire); A.Stun = 0; LeaveFire(A, 240, 4, 14); }));
	}

	void AddCleric(TArray<FArcUpgradeDef>& O)
	{
		O.Add(Better(TEXT("vague"), TEXT("raz_maree"), TEXT("Raz-de-marée"), TEXT("La vague part tout autour de toi."),
			[](FArcAbility& A) { A.AngleDeg = 360; }));
		O.Add(After(TEXT("raz_maree"), Better(TEXT("vague"), TEXT("ressac"), TEXT("Ressac"), TEXT("Une deuxième vague ramène les ennemis vers toi."),
			[](FArcAbility& A) { A.Perk.Backwash = 0.3f; })));
		O.Add(Variant(TEXT("vague"), TEXT("vague_lumiere"), TEXT("Vague de lumière"), TEXT("Elle soigne tes alliés et marque les ennemis, sans mouiller."),
			[](FArcAbility& A) { A.Element = EArcElement::None; A.Color = FLinearColor(1.f, 0.88f, 0.5f); A.Heal = 30; A.Mark = 5; A.Damage = 24; }));

		O.Add(Better(TEXT("priere"), TEXT("purification"), TEXT("Purification"), TEXT("La prière retire feu, poison, gel et étourdissement."),
			[](FArcAbility& A) { A.bCleanse = true; }));
		O.Add(Better(TEXT("priere"), TEXT("armure_foi"), TEXT("Armure de foi"), TEXT("Les alliés soignés gagnent un bouclier de 4 secondes."),
			[](FArcAbility& A) { A.Perk.Shield = 4; }));
		O.Add(CoopOnly(Better(TEXT("priere"), TEXT("resurrection"), TEXT("Résurrection"), TEXT("La prière relève un allié tombé, à la moitié de sa vie."),
			[](FArcAbility& A) { A.Perk.bRevive = true; })));
		O.Add(Variant(TEXT("priere"), TEXT("priere_vengeresse"), TEXT("Prière vengeresse"), TEXT("Elle soigne un peu moins, mais frappe aussi les ennemis."),
			[](FArcAbility& A) { A.Heal *= 0.75f; A.Damage = 34; A.Stun = 0.8f; }));

		O.Add(Better(TEXT("marteau_sacre"), TEXT("trio_sacre"), TEXT("Trio sacré"), TEXT("Deux marteaux de plus à chaque lancer."),
			[](FArcAbility& A) { A.Count += 2; A.SpreadDeg = 14; }));
		O.Add(After(TEXT("trio_sacre"), Better(TEXT("marteau_sacre"), TEXT("jugement"), TEXT("Jugement"), TEXT("Un ennemi tué éclate en lumière et soigne tes alliés proches."),
			[](FArcAbility& A) { A.Perk.KillBlast = 16; A.Perk.KillBlastRadius = 320; A.Perk.KillHeal = 8; })));
		O.Add(Variant(TEXT("marteau_sacre"), TEXT("orbite"), TEXT("Marteaux en orbite"), TEXT("Deux marteaux tournent autour de toi pendant 5 secondes."),
			[](FArcAbility& A) { A.Count = 2; A.bPierce = true; A.Life = 5; A.Stun = 0.3f; A.Damage *= 0.6f; A.Cooldown = 7; A.Perk.bOrbit = true; }));

		O.Add(Better(TEXT("sanctuaire"), TEXT("sanctuaire_errant"), TEXT("Sanctuaire errant"), TEXT("Tout allié que tu croises reçoit aussi son auréole."),
			[](FArcAbility& A) { A.Perk.bFollow = true; }));
		O.Add(Better(TEXT("sanctuaire"), TEXT("dernier_jugement"), TEXT("Dernier jugement"), TEXT("À la fin, les auréoles explosent et étourdissent les ennemis."),
			[](FArcAbility& A) { A.Perk.EndBlast = 60; A.Perk.EndBlastRadius = 560; A.Perk.EndBlastStun = 1.2f; }));
		O.Add(Variant(TEXT("sanctuaire"), TEXT("bastion"), TEXT("Bastion"), TEXT("L'auréole ne soigne plus : tu subis 2 fois moins de dégâts."),
			[](FArcAbility& A) { A.Heal = 0; A.Damage = 22; A.Perk.bBastion = true; }));

		O.Add(Better(TEXT("surf"), TEXT("grande_houle"), TEXT("Grande houle"), TEXT("La vague est plus large et va plus loin."),
			[](FArcAbility& A) { A.Range = 1700; A.ZoneDuration = 0.75f; A.Radius = 380; A.Damage += 6; }));
		O.Add(Better(TEXT("surf"), TEXT("double_vague"), TEXT("Double vague"), TEXT("Tu peux repartir sur une deuxième vague aussitôt."),
			[](FArcAbility& A) { A.Perk.Charges = 2; }));
		O.Add(Variant(TEXT("surf"), TEXT("surf_givre"), TEXT("Surf de givre"), TEXT("Une vague de glace : elle ralentit et gèle au lieu de pousser."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Cold); A.Push = 1; A.Damage = 32; }));

		O.Add(Better(TEXT("bulles"), TEXT("nuee_bulles"), TEXT("Nuée de bulles"), TEXT("Deux bulles de plus à chaque lancer."),
			[](FArcAbility& A) { A.Count += 2; A.SpreadDeg = 30; }));
		O.Add(Better(TEXT("bulles"), TEXT("bulles_fragiles"), TEXT("Bulles fragiles"), TEXT("Chaque bulle éclate et enferme aussi les voisins."),
			[](FArcAbility& A) { A.ExplodeRadius = 330; A.ExplodeDamage = 10; }));
		O.Add(Variant(TEXT("bulles"), TEXT("bulles_lumiere"), TEXT("Bulles de lumière"), TEXT("Elles marquent l'ennemi et te soignent, sans l'enfermer."),
			[](FArcAbility& A) { A.Element = EArcElement::None; A.Color = FLinearColor(1.f, 0.88f, 0.5f); A.Stun = 0; A.Mark = 5; A.Damage = 17; A.Leech = 0.25f; }));

		O.Add(Better(TEXT("ange"), TEXT("ange_jumeau"), TEXT("Ange jumeau"), TEXT("Un deuxième ange vient avec le premier."),
			[](FArcAbility& A) { A.Count = 2; }));
		O.Add(Better(TEXT("ange"), TEXT("bonne_nouvelle"), TEXT("Bonne nouvelle"), TEXT("En arrivant, l'ange donne un bouclier de 4 s aux alliés proches."),
			[](FArcAbility& A) { A.Perk.Shield = 4; }));
		O.Add(Variant(TEXT("ange"), TEXT("ange_vengeur"), TEXT("Ange vengeur"), TEXT("Il ne soigne plus, mais tire bien plus vite."),
			[](FArcAbility& A) { A.Heal = 0; A.Perk.SpiritEvery *= 0.6f; }));

		O.Add(Better(TEXT("arme_benie"), TEXT("lumiere_vive"), TEXT("Lumière vive"), TEXT("Les éclats de lumière sont plus larges et plus forts."),
			[](FArcAbility& A) { A.Radius = 600; A.Damage += 4; }));
		O.Add(Better(TEXT("arme_benie"), TEXT("ferveur"), TEXT("Ferveur"), TEXT("La bénédiction dure 3 secondes de plus."),
			[](FArcAbility& A) { A.SelfStatusDur += 3; }));
		O.Add(Variant(TEXT("arme_benie"), TEXT("arme_orage"), TEXT("Arme d'orage"), TEXT("La foudre remplace la lumière : bien plus forte, sans soigner."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Lightning); A.Heal = 0; A.Damage += 5; }));

		O.Add(Better(TEXT("vin_messe"), TEXT("pas_titubant"), TEXT("Pas titubant"), TEXT("Soûl, tu tangues si bien qu'un coup sur quatre te rate."),
			[](FArcAbility& A) { A.Perk.DrunkDodge = 0.25f; }));
		O.Add(Better(TEXT("vin_messe"), TEXT("encore_un_verre"), TEXT("Encore un verre"), TEXT("Chaque ennemi tué te garde soûl une demi-seconde de plus."),
			[](FArcAbility& A) { A.Perk.DrunkKill = 0.5f; }));
		O.Add(Variant(TEXT("vin_messe"), TEXT("cracheur_feu"), TEXT("Cracheur de feu"), TEXT("Tu recraches le vin en flammes, mais l'ivresse te rend moins fort."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Fire); A.Damage = 60; A.Perk.Drunk = 0.7f; }));
	}

	void AddArcher(TArray<FArcUpgradeDef>& O)
	{
		O.Add(Better(TEXT("givre"), TEXT("salve_givre"), TEXT("Salve de givre"), TEXT("La flèche part en éventail de 3."),
			[](FArcAbility& A) { A.Count = 3; A.SpreadDeg = 9; }));
		O.Add(After(TEXT("salve_givre"), Better(TEXT("givre"), TEXT("echo_givre"), TEXT("Salve errante"), TEXT("Une chance sur deux que la salve se répète ailleurs sur la carte."),
			[](FArcAbility& A) { A.Perk.Echo = 0.5f; })));
		O.Add(Variant(TEXT("givre"), TEXT("trait_orage"), TEXT("Trait d'orage"), TEXT("Foudre au lieu du froid : la flèche rebondit sur 3 ennemis."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Lightning); A.bPierce = false; A.Bounces = 3; A.Damage = 30; }));

		O.Add(Better(TEXT("explosive"), TEXT("grappe"), TEXT("Flèche à grappe"), TEXT("L'explosion lance 5 petites flèches vers d'autres ennemis."),
			[](FArcAbility& A) { A.Perk.Split = 5; }));
		O.Add(Better(TEXT("explosive"), TEXT("napalm"), TEXT("Napalm"), TEXT("La flèche explosive laisse le sol en feu."),
			[](FArcAbility& A) { LeaveFire(A, 320, 5, 14); }));
		O.Add(Variant(TEXT("explosive"), TEXT("aspirante"), TEXT("Flèche aspirante"), TEXT("Elle attire les ennemis autour d'elle, puis explose."),
			[](FArcAbility& A) { A.Perk.bImplode = true; A.Perk.Pull = 0.8f; }));

		O.Add(Better(TEXT("huile"), TEXT("trois_nappes"), TEXT("Trois nappes"), TEXT("Trois flèches en éventail, trois flaques."),
			[](FArcAbility& A) { A.Count = 3; A.SpreadDeg = 18; }));
		O.Add(Without(TEXT("venin"), Better(TEXT("huile"), TEXT("incendiaire"), TEXT("Flèche incendiaire"), TEXT("Un tir d'huile sur trois s'enflamme tout seul."),
			[](FArcAbility& A) { A.IgniteEvery = 3; })));
		O.Add(Without(TEXT("incendiaire"), Variant(TEXT("huile"), TEXT("venin"), TEXT("Flèche de venin"), TEXT("Du poison au lieu de l'huile : il passe d'un ennemi à l'autre."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Poison); A.LeaveKind = EArcZoneKind::Toxic; A.LeaveDuration = 8; })));

		O.Add(Better(TEXT("pluie"), TEXT("averse_errante"), TEXT("Averse errante"), TEXT("Une chance sur deux que la pluie tombe aussi ailleurs."),
			[](FArcAbility& A) { A.Perk.Echo = 0.5f; }));
		O.Add(After(TEXT("averse_errante"), Better(TEXT("pluie"), TEXT("pluie_chasse"), TEXT("Pluie chasseresse"), TEXT("La pluie poursuit les ennemis."),
			[](FArcAbility& A) { A.Perk.bSeek = true; })));
		O.Add(Variant(TEXT("pluie"), TEXT("pluie_feu"), TEXT("Pluie de feu"), TEXT("Des flèches en feu : elles brûlent les ennemis et allument l'huile."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Fire); }));
	}

	void AddNecromancer(TArray<FArcUpgradeDef>& O)
	{
		O.Add(Better(TEXT("relever"), TEXT("legion"), TEXT("Légion"), TEXT("Deux morts de plus se lèvent à chaque lancer."),
			[](FArcAbility& A) { A.Count += 2; }));
		O.Add(After(TEXT("legion"), Better(TEXT("relever"), TEXT("heros_dechu"), TEXT("Héros déchu"), TEXT("Un héros tombé avant toi se lève avec eux."),
			[](FArcAbility& A) { A.Perk.bHeroes = true; })));
		O.Add(Variant(TEXT("relever"), TEXT("archers_os"), TEXT("Archers d'os"), TEXT("Que des squelettes archers, un de plus : ils tirent de loin."),
			[](FArcAbility& A) { A.Servant = EArcServant::Archers; A.Count += 1; }));

		O.Add(Better(TEXT("lance_sang"), TEXT("trident_sang"), TEXT("Trident de sang"), TEXT("Trois lances en éventail pour le même prix."),
			[](FArcAbility& A) { A.Count = 3; A.SpreadDeg = 12; A.Damage *= 0.8f; }));
		O.Add(Better(TEXT("lance_sang"), TEXT("soif_sans_fin"), TEXT("Soif sans fin"), TEXT("Un ennemi tué par la lance te rend 6 % de ta vie."),
			[](FArcAbility& A) { A.Perk.KillLife = 0.06f; }));
		O.Add(Variant(TEXT("lance_sang"), TEXT("lance_os"), TEXT("Lance d'os"), TEXT("Elle ne coûte plus de vie et étourdit, mais n'en rend plus."),
			[](FArcAbility& A) { A.LifeCost = 0; A.Leech = 0; A.Bleed = 0; A.Stun = 0.7f; A.bHeavy = true; A.Color = FLinearColor(0.85f, 0.78f, 0.62f); }));

		O.Add(Better(TEXT("mare_sang"), TEXT("mare_fidele"), TEXT("Mare fidèle"), TEXT("Chaque ennemi qui t'approche se met à saigner pour toi."),
			[](FArcAbility& A) { A.Perk.bFollow = true; }));
		O.Add(Better(TEXT("mare_sang"), TEXT("geyser_sang"), TEXT("Geyser de sang"), TEXT("À la fin, le sang explose autour des ennemis."),
			[](FArcAbility& A) { A.Perk.EndBlast = 95; A.Perk.EndBlastRadius = 560; A.Perk.EndBlastStun = 0.6f; }));
		O.Add(Variant(TEXT("mare_sang"), TEXT("mare_peste"), TEXT("Mare de peste"), TEXT("Plus large et gratuit, il empoisonne mais ne rend plus de vie."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Poison); A.ZoneKind = EArcZoneKind::Toxic; A.LifeCost = 0; A.LifeGain = 0; A.Damage = 0; A.Radius = 720; A.ZoneDuration = 11; }));

		O.Add(Better(TEXT("sacrifice"), TEXT("eclats_os"), TEXT("Éclats d'os"), TEXT("Chaque serviteur qui éclate lance 3 os vers les ennemis."),
			[](FArcAbility& A) { A.Perk.Split = 3; }));
		O.Add(Better(TEXT("sacrifice"), TEXT("retour_tombe"), TEXT("Retour de la tombe"), TEXT("Une chance sur trois qu'un serviteur sacrifié se relève."),
			[](FArcAbility& A) { A.Perk.RiseAgain = 0.34f; }));
		O.Add(Variant(TEXT("sacrifice"), TEXT("offrande"), TEXT("Offrande"), TEXT("Pas d'explosion : tu manges tes serviteurs et reprends leur vie."),
			[](FArcAbility& A) { A.Perk.bDevour = true; A.LifeGain = 0.15f; A.Damage = 0; }));

		O.Add(Better(TEXT("morsure"), TEXT("triple_croc"), TEXT("Triple croc"), TEXT("Le livre mord trois fois de suite."),
			[](FArcAbility& A) { A.Hits = 3; }));
		O.Add(Better(TEXT("morsure"), TEXT("glouton"), TEXT("Glouton"), TEXT("Un ennemi croqué te rend 8 % de ta vie."),
			[](FArcAbility& A) { A.Perk.KillLife = 0.08f; }));
		O.Add(Variant(TEXT("morsure"), TEXT("livre_fugueur"), TEXT("Livre fugueur"), TEXT("Le livre part croquer 5 ennemis tout seul, puis revient."),
			[](FArcAbility& A) { A.Form = EArcForm::Projectile; A.Speed = 1700; A.Size = 48; A.Life = 1.2f; A.Bounces = 4; A.Damage = 34; A.Cooldown = 5; A.Perk.bReturn = true; }));

		O.Add(Better(TEXT("vol_livre"), TEXT("vol_long"), TEXT("Vol de nuit"), TEXT("Le vol dure deux secondes de plus."),
			[](FArcAbility& A) { A.ZoneDuration += 2; }));
		O.Add(Better(TEXT("vol_livre"), TEXT("pique"), TEXT("Atterrissage brutal"), TEXT("Le livre claque au sol en arrivant et repousse tout autour."),
			[](FArcAbility& A) { A.Perk.EndBlast = 50; A.Perk.EndBlastRadius = 430; }));
		O.Add(Variant(TEXT("vol_livre"), TEXT("vol_peste"), TEXT("Pages empoisonnées"), TEXT("Il mord moins fort, mais sème du poison sur tout ton trajet."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Poison); A.Damage *= 0.6f; A.Leech = 0; A.bLeaveZone = true; A.LeaveKind = EArcZoneKind::Toxic; A.LeaveRadius = 210; A.LeaveDuration = 5; }));

		O.Add(Better(TEXT("festin"), TEXT("grand_appetit"), TEXT("Grand appétit"), TEXT("Le livre dévore les boss dès un quart de leur vie."),
			[](FArcAbility& A) { A.DevourBoss = 0.25f; }));
		O.Add(Better(TEXT("festin"), TEXT("longue_digestion"), TEXT("Longue digestion"), TEXT("Le titan zombie reste 8 secondes de plus."),
			[](FArcAbility& A) { A.ServantLife += 8; }));
		// une par boss, gagnée en le dévorant ; la dernière remplace les autres
		auto Trophy = [&O](const TCHAR* Id, const TCHAR* Name, const TCHAR* Desc, EArcTitan T)
		{
			FArcUpgradeDef U = Variant(TEXT("festin"), Id, Name, Desc, [T](FArcAbility& A) { A.Titan = T; });
			U.bTrophy = true;
			O.Add(U);
		};
		Trophy(TEXT("titan_matriarche"), TEXT("Matriarche zombie"), TEXT("Elle sort du sol et fouette tout de ses tentacules."), EArcTitan::Matriarche);
		Trophy(TEXT("titan_micacael"), TEXT("Micacaël zombie"), TEXT("Il marche sur les ennemis et les écrase."), EArcTitan::Micacael);
		Trophy(TEXT("titan_forge"), TEXT("Maître de forge zombie"), TEXT("Sa masse laisse le sol en feu."), EArcTitan::Forge);
		Trophy(TEXT("titan_conservateur"), TEXT("Conservateur zombie"), TEXT("Il étourdit longtemps tout ce qu'il frappe."), EArcTitan::Conservateur);
		Trophy(TEXT("titan_vorgath"), TEXT("Vorgath zombie"), TEXT("Le dragon mort crache du feu devant lui."), EArcTitan::Vorgath);
	}

	void AddMusician(TArray<FArcUpgradeDef>& O)
	{
		O.Add(Better(TEXT("danse"), TEXT("bis"), TEXT("Bis !"), TEXT("Le morceau est joué deux fois : la danse dure plus longtemps."),
			[](FArcAbility& A) { A.Hits = 2; A.Dance += 0.8f; }));
		O.Add(After(TEXT("bis"), Better(TEXT("danse"), TEXT("danse_errante"), TEXT("Air entêtant"), TEXT("40 % de chances que la danse reprenne ailleurs sur la carte."),
			[](FArcAbility& A) { A.Perk.Echo = 0.4f; })));
		O.Add(Variant(TEXT("danse"), TEXT("chenille"), TEXT("La chenille"), TEXT("Plus large, elle ramène les danseurs vers toi, mais dure moins."),
			[](FArcAbility& A) { A.Radius = 720; A.Dance -= 0.8f; A.Perk.Pull = 0.7f; }));

		O.Add(Better(TEXT("pinata"), TEXT("bonbons"), TEXT("Pleine de bonbons"), TEXT("Elle éclate plus loin, blesse et soigne deux fois plus."),
			[](FArcAbility& A) { A.Radius *= 1.25f; A.Damage *= 2; A.Heal *= 2; }));
		O.Add(After(TEXT("bonbons"), Better(TEXT("pinata"), TEXT("deux_pinatas"), TEXT("Deux piñatas"), TEXT("Une deuxième piñata pend à côté de la première."),
			[](FArcAbility& A) { A.Count = 2; })));
		O.Add(Variant(TEXT("pinata"), TEXT("pinata_piment"), TEXT("Piñata au piment"), TEXT("Du piment au lieu des bonbons : elle explose en feu, sans soigner."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Fire); A.Heal = 0; A.Damage += 16; LeaveFire(A, 340, 5, 14); }));

		O.Add(Better(TEXT("grito"), TEXT("courage"), TEXT("Du courage !"), TEXT("Le cri donne aux alliés proches un bouclier de 4 secondes."),
			[](FArcAbility& A) { A.Perk.Shield = 4; }));
		O.Add(After(TEXT("courage"), Better(TEXT("grito"), TEXT("echo_montagne"), TEXT("Écho des montagnes"), TEXT("Le cri revient : il frappe encore et ramène les ennemis."),
			[](FArcAbility& A) { A.Perk.Backwash = 0.8f; })));
		O.Add(Variant(TEXT("grito"), TEXT("a_tue_tete"), TEXT("À tue-tête"), TEXT("Le cri part tout autour de toi et étourdit, mais ne marque plus."),
			[](FArcAbility& A) { A.Range = 560; A.AngleDeg = 360; A.Mark = 0; A.Stun = 0.8f; }));

		O.Add(Better(TEXT("fiesta"), TEXT("buffet"), TEXT("Buffet à volonté"), TEXT("La fiesta soigne aussi les alliés qui dansent dessus."),
			[](FArcAbility& A) { A.Heal = 3; }));
		O.Add(After(TEXT("buffet"), Better(TEXT("fiesta"), TEXT("fanfare"), TEXT("Fanfare"), TEXT("Tout allié que tu croises entre dans la fiesta."),
			[](FArcAbility& A) { A.Perk.bFollow = true; })));
		O.Add(Variant(TEXT("fiesta"), TEXT("piste_folle"), TEXT("Piste folle"), TEXT("Les ennemis proches dansent. Tes alliés ne frappent plus plus fort."),
			[](FArcAbility& A) { A.Perk.bDanceFloor = true; }));

		O.Add(Better(TEXT("danse_macabre"), TEXT("cortege"), TEXT("Le cortège"), TEXT("Deux danseurs morts de plus sortent de terre."),
			[](FArcAbility& A) { A.Count += 2; }));
		O.Add(After(TEXT("cortege"), Better(TEXT("danse_macabre"), TEXT("chant_coq"), TEXT("Jusqu'au chant du coq"), TEXT("Les danseurs morts restent deux fois plus longtemps."),
			[](FArcAbility& A) { A.ServantLife *= 2; })));
		O.Add(Variant(TEXT("danse_macabre"), TEXT("bal_vampires"), TEXT("Bal des vampires"), TEXT("Un seul danseur mort, mais la danse vole la vie des ennemis pour toi."),
			[](FArcAbility& A) { A.Count = 1; A.Damage *= 1.3f; A.Leech = 0.35f; }));

		O.Add(CoopOnly(Better(TEXT("echo"), TEXT("oreille_fine"), TEXT("L'oreille fine"), TEXT("L'Écho imite mieux : le sort rejoué perd moins de force."),
			[](FArcAbility& A) { A.EchoPower += 0.2f; })));
		O.Add(CoopOnly(After(TEXT("oreille_fine"), Better(TEXT("echo"), TEXT("double_reponse"), TEXT("Double réponse"), TEXT("La guitare rejoue le sort une deuxième fois, juste après."),
			[](FArcAbility& A) { A.Hits = 2; }))));
		O.Add(CoopOnly(Variant(TEXT("echo"), TEXT("a_toi"), TEXT("À toi de jouer !"), TEXT("Ton allié rejoue lui-même son sort, et gagne du rythme."),
			[](FArcAbility& A) { A.Perk.bFromAlly = true; })));

		O.Add(Better(TEXT("berceuse"), TEXT("sommeil_plomb"), TEXT("Sommeil de plomb"), TEXT("Ils dorment plus longtemps, et le premier coup fait encore plus mal."),
			[](FArcAbility& A) { A.Sleep += 1.5f; A.SleepBlow += 1.f; }));
		O.Add(After(TEXT("sommeil_plomb"), Better(TEXT("berceuse"), TEXT("doux_reves"), TEXT("Doux rêves"), TEXT("La berceuse rend aussi de la vie à tous les alliés proches."),
			[](FArcAbility& A) { A.Heal = 5; A.bHealPct = true; })));
		O.Add(Variant(TEXT("berceuse"), TEXT("cauchemar"), TEXT("Cauchemar"), TEXT("Un dormeur réveillé éclate et réveille les autres. Coup normal."),
			[](FArcAbility& A) { A.SleepBlow = 1; A.Perk.EndBlast = 26; A.Perk.EndBlastRadius = 380; }));

		O.Add(Better(TEXT("bolero"), TEXT("reprise"), TEXT("Encore plus fort"), TEXT("Deux notes de plus : ça monte plus haut avant le grand coup."),
			[](FArcAbility& A) { A.Hits += 2; }));
		O.Add(After(TEXT("reprise"), Better(TEXT("bolero"), TEXT("coup_final"), TEXT("Coup de cymbales"), TEXT("Le grand coup frappe plus fort et étourdit tout le monde."),
			[](FArcAbility& A) { A.FinalBlow += 1.f; A.Stun = 1.5f; })));
		O.Add(Variant(TEXT("bolero"), TEXT("bolero_ardent"), TEXT("Boléro ardent"), TEXT("Les notes brûlent et le grand coup met le feu au sol, mais plus près."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Fire); A.Radius = 500; A.Push = 0; LeaveFire(A, 420, 5, 14); }));
	}

	void AddGunslinger(TArray<FArcUpgradeDef>& O)
	{
		// L'attaque de base a aussi ses améliorations. Elles se lisent sur le revolver ; ArcPistolero.cpp en tire le tromblon.
		O.Add(Better(TEXT("revolver"), TEXT("gros_barillet"), TEXT("Gros barillet"), TEXT("Trois balles de plus dans le revolver avant de recharger."),
			[](FArcAbility& A) { A.Perk.Mag = 3; }));
		O.Add(After(TEXT("gros_barillet"), Better(TEXT("revolver"), TEXT("triple_canon"), TEXT("Triple canon"), TEXT("Le tromblon tire un coup de plus, et sa gerbe est plus large."),
			[](FArcAbility& A) { A.Perk.Blasts = 1; })));
		O.Add(Variant(TEXT("revolver"), TEXT("akimbo"), TEXT("Akimbo"), TEXT("Un revolver dans chaque main : tu tires plus vite, et sur deux ennemis à la fois."),
			[](FArcAbility& A) { A.Perk.bAkimbo = true; A.Damage *= 0.6f; A.Cooldown *= 0.8f; }));

		O.Add(Better(TEXT("dynamite"), TEXT("eclats"), TEXT("Petits bâtons"), TEXT("L'explosion lance cinq petits bâtons, qui sautent à leur tour."),
			[](FArcAbility& A) { A.Perk.Split = 5; }));
		O.Add(After(TEXT("eclats"), Better(TEXT("dynamite"), TEXT("collante"), TEXT("Dynamite collante"), TEXT("Elle colle à l'ennemi touché, frappe plus fort et l'étourdit."),
			[](FArcAbility& A) { A.Perk.bStick = true; A.Damage *= 1.3f; A.Stun = 1; })));
		O.Add(Variant(TEXT("dynamite"), TEXT("detonateur"), TEXT("Détonateur"), TEXT("Elle attend par terre. Appuie encore pour la faire sauter, bien plus fort."),
			[](FArcAbility& A) { A.Perk.bRemote = true; A.Damage *= 1.6f; A.Radius *= 1.2f; }));
		O.Add(Variant(TEXT("dynamite"), TEXT("dynamite_ardente"), TEXT("Dynamite ardente"), TEXT("Elle brûle les ennemis et met le feu au sol, mais éclate moins loin."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Fire); A.Radius *= 0.85f; LeaveFire(A, 380, 5, 14); }));

		O.Add(Better(TEXT("barillet"), TEXT("dix_coups"), TEXT("Dix coups"), TEXT("Quatre balles de plus partent dans la même rafale."),
			[](FArcAbility& A) { A.Count += 4; }));
		O.Add(After(TEXT("dix_coups"), Better(TEXT("barillet"), TEXT("balles_percantes"), TEXT("Balles perçantes"), TEXT("Chaque balle traverse les ennemis et touche ceux de derrière."),
			[](FArcAbility& A) { A.bPierce = true; })));
		O.Add(Variant(TEXT("barillet"), TEXT("balles_ardentes"), TEXT("Balles ardentes"), TEXT("Chaque balle met le feu à l'ennemi, mais frappe un peu moins fort."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Fire); A.Damage *= 0.8f; }));

		O.Add(Better(TEXT("lasso"), TEXT("grand_lasso"), TEXT("Grand lasso"), TEXT("Il attrape jusqu'à trois ennemis d'un coup."),
			[](FArcAbility& A) { A.Count = 3; }));
		O.Add(After(TEXT("grand_lasso"), Better(TEXT("lasso"), TEXT("noeud_serre"), TEXT("Nœud serré"), TEXT("Les ennemis attrapés restent ficelés bien plus longtemps."),
			[](FArcAbility& A) { A.Stun += 1.2f; })));
		O.Add(Variant(TEXT("lasso"), TEXT("rodeo"), TEXT("Rodéo"), TEXT("C'est toi qui files au bout de la corde, jusqu'à l'ennemi."),
			[](FArcAbility& A) { A.Perk.bZip = true; }));

		O.Add(Better(TEXT("recul"), TEXT("double_canon"), TEXT("Double canon"), TEXT("Le coup porte plus loin et frappe bien plus fort."),
			[](FArcAbility& A) { A.Range = 820; A.Damage *= 1.4f; }));
		O.Add(After(TEXT("double_canon"), Better(TEXT("recul"), TEXT("recul_charge"), TEXT("Rechargé en vol"), TEXT("Pendant le recul, tes deux armes se rechargent d'un coup."),
			[](FArcAbility& A) { A.Perk.bReload = true; })));
		O.Add(Variant(TEXT("recul"), TEXT("tir_au_sol"), TEXT("Tir au sol"), TEXT("Tu tires par terre : l'onde frappe tout autour, et tu restes sur place."),
			[](FArcAbility& A) { A.AngleDeg = 360; A.Range = 440; A.Perk.Recoil = 0; A.Stun = 0.6f; }));

		O.Add(Better(TEXT("ricochet"), TEXT("billard"), TEXT("Billard"), TEXT("La balle rebondit sur trois ennemis de plus."),
			[](FArcAbility& A) { A.Bounces += 3; }));
		O.Add(After(TEXT("billard"), Better(TEXT("ricochet"), TEXT("encore_une"), TEXT("Encore une !"), TEXT("Si la balle tue un ennemi, le sort est prêt aussitôt."),
			[](FArcAbility& A) { A.Perk.bKillReady = true; })));
		O.Add(Variant(TEXT("ricochet"), TEXT("balle_givre"), TEXT("Balle de givre"), TEXT("Chaque ennemi touché est glacé, puis gelé au deuxième coup."),
			[](FArcAbility& A) { SetElement(A, EArcElement::Cold); A.Damage *= 0.85f; }));

		O.Add(Better(TEXT("midi_pile"), TEXT("deuxieme_coup"), TEXT("Midi une"), TEXT("Une deuxième volée part juste après la première."),
			[](FArcAbility& A) { A.Hits = 2; }));
		O.Add(After(TEXT("deuxieme_coup"), Better(TEXT("midi_pile"), TEXT("pas_de_quartier"), TEXT("Pas de quartier"), TEXT("Chaque ennemi tué par ce sort te rend de la vie."),
			[](FArcAbility& A) { A.Perk.KillLife = 0.06f; })));
		O.Add(Variant(TEXT("midi_pile"), TEXT("duel"), TEXT("Le duel"), TEXT("Une seule balle, pour l'ennemi le plus solide, mais trois fois plus forte."),
			[](FArcAbility& A) { A.Perk.bDuel = true; A.Damage *= 3; }));
	}

	void AddCommon(TArray<FArcUpgradeDef>& O)
	{
		O.Add(Better(TEXT("glas"), TEXT("double_glas"), TEXT("Double glas"), TEXT("L'onde part deux fois : la deuxième gèle."),
			[](FArcAbility& A) { A.Hits = 2; }));
		O.Add(Better(TEXT("tonnerre"), TEXT("double_tonnerre"), TEXT("Double tonnerre"), TEXT("Un deuxième éclair part vers un autre ennemi."),
			[](FArcAbility& A) { A.Perk.Fork = 0.7f; }));
	}
}

namespace ArcUpgrades
{
	TArray<FArcUpgradeDef> For(FName ClassId)
	{
		TArray<FArcUpgradeDef> O;
		if (ClassId == TEXT("guerrier")) ArcUpgradeTable::AddWarrior(O);
		else if (ClassId == TEXT("mage")) ArcUpgradeTable::AddMage(O);
		else if (ClassId == TEXT("clerc")) ArcUpgradeTable::AddCleric(O);
		else if (ClassId == TEXT("archer")) ArcUpgradeTable::AddArcher(O);
		else if (ClassId == TEXT("necromancien")) ArcUpgradeTable::AddNecromancer(O);
		else if (ClassId == TEXT("musicien")) ArcUpgradeTable::AddMusician(O);
		else if (ClassId == TEXT("pistolero")) ArcUpgradeTable::AddGunslinger(O);
		ArcUpgradeTable::AddCommon(O);
		return O;
	}

	bool CanOffer(const FArcUpgradeDef& U, const TArray<FArcUpgradeDef>& All, const TArray<FName>& Spells, const TArray<FName>& Owned, bool bCoop)
	{
		if (U.bTrophy || Owned.Contains(U.Id) || !Spells.Contains(U.For)) return false;
		if (U.bCoop && !bCoop) return false;
		if (!U.After.IsNone() && !Owned.Contains(U.After)) return false;
		if (!U.Without.IsNone() && Owned.Contains(U.Without)) return false;
		if (U.bVariant)
		{
			for (const FArcUpgradeDef& O : All) if (O.bVariant && O.For == U.For && Owned.Contains(O.Id)) return false;
		}
		return true;
	}

	const FArcUpgradeDef* FindDamage(FName Id)
	{
		static const TArray<FArcUpgradeDef> All = []
		{
			TArray<FArcUpgradeDef> Out;
			TArray<FName> Known;
			auto Add = [&](const FArcAbility* A)
			{
				// un sort qui ne blesse ni ne soigne n'a rien à monter ; le festin se joue sur la vie du boss
				if (!A || Known.Contains(A->Id) || A->Form == EArcForm::Devour) return;
				const bool bHeal = A->Form == EArcForm::Heal, bServants = A->Form == EArcForm::Raise, bEcho = A->Form == EArcForm::Echo;
				if (A->Damage <= 0.f && !bHeal && !bServants && !bEcho) return;
				Known.Add(A->Id);
				FArcUpgradeDef U = ArcUpgradeTable::Better(*A->Id.ToString(), *(TEXT("degats.") + A->Id.ToString()),
					bHeal ? TEXT("+10 % de soin") : TEXT("+10 % de dégâts"),
					bHeal ? TEXT("Ce sort soigne plus.") : bServants ? TEXT("Tes serviteurs frappent plus fort.") : bEcho ? TEXT("L'Écho rejoue le sort plus fort.") : TEXT("Ce sort frappe plus fort."),
					[](FArcAbility& It) { It.SetBoost(It.Boost + DamageStep); });
				U.bDamage = U.bRepeatable = true;
				Out.Add(U);
			};
			for (const FArcClassDef& C : ArcData::Classes())
			{
				Add(&C.Abilities[0]);
				for (const FName& Spell : ArcData::LearnableSpells(C.Id)) Add(ArcData::FindSpell(C.Id, Spell));
			}
			return Out;
		}();
		return All.FindByPredicate([Id](const FArcUpgradeDef& U) { return U.Id == Id; });
	}

	TArray<FName> DamageCards(const FArcClassDef& C, const TArray<FName>& Spells)
	{
		TArray<FName> Hands = Spells, Out;
		Hands.Add(C.Abilities[0].Id);
		for (const FName& Id : Hands)
		{
			if (const FArcUpgradeDef* U = FindDamage(FName(*(TEXT("degats.") + Id.ToString())))) Out.Add(U->Id);
		}
		return Out;
	}

	TArray<FName> Roll(const FArcClassDef& C, const TArray<FName>& Spells, const TArray<FName>& Owned, EArcElement BaseElement, TArray<FName> New, bool bCoop, int32 NumCards)
	{
		TArray<FName> Out;
		auto Take = [](TArray<FName>& From)
		{
			const int32 I = FMath::RandRange(0, From.Num() - 1);
			const FName Id = From[I];
			From.RemoveAt(I);
			return Id;
		};

		// 1. une seule carte qui change la façon de jouer : variante, sort à échanger, amélioration ou élément
		TArray<FName> Better, Variants, Hands = Spells;
		Hands.Add(C.Abilities[0].Id); // le pistolero améliore aussi son attaque de base
		TArray<FArcUpgradeDef> All = C.Upgrades;
		for (const FName& Spell : Spells)
		{
			// un sort appris d'une autre classe garde ses propres améliorations
			const FArcClassDef* Home = ArcData::HomeOf(Spell);
			if (Home && Home->Id != C.Id) for (const FArcUpgradeDef& U : Home->Upgrades) if (U.For == Spell) All.Add(U);
		}
		for (const FArcUpgradeDef& U : All)
		{
			if (CanOffer(U, All, Hands, Owned, bCoop)) (U.bVariant ? Variants : Better).Add(U.Id);
		}
		const float Dice = FMath::FRand();
		if (Dice < 0.35f && Variants.Num() > 0) Out.Add(Take(Variants));
		else if (Dice < 0.6f && New.Num() > 0 && Spells.Num() > 0)
		{
			// on propose d'échanger le sort le moins amélioré, cartes de dégâts comprises
			auto Invested = [&](const FName& Spell)
			{
				int32 N = 0;
				for (const FName& Id : Owned)
				{
					const FArcUpgradeDef* U = ArcData::FindUpgrade(C.Id, Id);
					if (U && U->For == Spell) ++N;
				}
				return N;
			};
			FName Worst = Spells[0];
			for (const FName& Id : Spells) if (Invested(Id) < Invested(Worst)) Worst = Id;
			FArcOffer O;
			O.Type = EArcOffer::Spell;
			O.Id = Take(New);
			O.Replaces = Worst;
			Out.Add(O.Pack());
		}
		else if (Dice < 0.9f && Better.Num() > 0) Out.Add(Take(Better));
		else
		{
			TArray<EArcElement> E = { EArcElement::Fire, EArcElement::Cold, EArcElement::Lightning, EArcElement::Water, EArcElement::Poison, EArcElement::Wind };
			E.Remove(BaseElement);
			FArcOffer O;
			O.Type = EArcOffer::Element;
			O.Element = E[FMath::RandRange(0, E.Num() - 1)];
			Out.Add(O.Pack());
		}

		// 2. les autres cartes : plus de dégâts sur deux sorts différents, simple à choisir et à suivre
		TArray<FName> Damage = DamageCards(C, Spells);
		while (Out.Num() < NumCards && Damage.Num() > 0) Out.Add(Take(Damage));

		// 3. un bonus général, seulement s'il reste une place
		TArray<FName> Bonus;
		for (const FArcUpgradeDef& U : ArcData::GenericUpgrades()) Bonus.Add(U.Id);
		while (Out.Num() < NumCards && Bonus.Num() > 0) Out.Add(Take(Bonus));
		return Out;
	}
}
