// Le plan de la ville et de ses alentours : ce qui est posé où, quartier par quartier, en coordonnées mesurées depuis le milieu du quartier
// (de -3500 à 3500 : +X vers le fond de l'image, +Y vers la droite). Les outils (House, Solid, Bump...) sont dans ArcOuestCore.h.
//
// Pour ajouter un bâtiment où l'on entre : une ligne House(nom, genre, X, Y, angle, porte, intérieur). Outils/ApercuOuest/verif_ouest dit s'il en
// touche un autre, s'il est inaccessible ou si un numéro est déjà pris. Les façades ne sont jamais alignées : on décale et on tourne un peu chacune.
// Pas inclus directement : ArcOuestCore.h le fait.
#pragma once

namespace ArcVille
{
	using namespace ArcOuest;
	using namespace ArcInterieurs;
	using ArcPate::Grise; using ArcPate::Orange; using ArcPate::Bleue; using ArcPate::Jaune;
	enum { Epee, Marteau, Lance, Hache, Arc, Pioche, Guitare };  // dans l'ordre d'ArcInterieurs::Arm
	enum { Caisse, Tonneau, Vase, Urne };
	/** Les bandits tiennent le bureau du shérif : il attend dehors, près du puits. */
	inline void TakenSheriff(FInside& I) 
	{
		ArcInterieurs::SheriffIn(I);
		I.Foes(3, -40, 420, 2, 1, 0, 0);
		const float U = 352 - I.W; // la cellule touche le mur de gauche
		I.Jail(60, 3, U);
		I.Captive("sherif_adjoint", U - 87, U - 60, 480); I.Captive("citoyen_croquemort", U + 88, U + 230, 520);
	}
	/** L'attaque de la banque. */
	inline void RobbedBank(FInside& I) { ArcInterieurs::BankIn(I); I.Foes(4, 180, 330, 2, 0, 1, 0); I.Crate(23, I.W - 113, I.Deep - 115, 0); }
	/** Le saloon : le barman est derrière son comptoir. */
	inline void MainSaloon(FInside& I) { ArcInterieurs::SaloonIn(I); I.Folk("barman", "citoyen_barman", 0, I.Deep - 120); }
	inline void Hideout(FInside& I) { ArcInterieurs::HomeIn(I); I.Foes(1, 130, 350, 2, 0, 0, 0); I.Crate(5, 81 - I.W, I.Deep - 160, 1); }
	inline void Cache(FInside& I) { ArcInterieurs::BarnIn(I); I.Foes(1, 60, 300, 2, 1, 0, 0); I.Crate(6, 250, I.Deep - 260, 0); }
	/** La distillerie à bonbons, derrière sa porte 50 : le camp 2, et les numéros 51 à 53 pour les bonbons. */
	inline void Distillery(FInside& I) { ArcDistillerie::Lay(I, 50, 2); }
	inline void Haunted(FInside& I) { ArcInterieurs::CoffinsIn(I); I.Foes(1, 200, 440, 0, 0, 0, 3); }

	inline void Roads(FPlanner& P)
	{
		P.Ox = P.Oy = 0;
		// la grand-rue, du bas de la ville au désert ; elle s'élargit autour du puits
		P.Street({ { -10500, 300 }, { -8600, -250 }, { -6900, -350 }, { -5000, 450 }, { -3400, 500 }, { -1600, -150 }, { 0, 0 }, { 1500, 150 }, { 3300, -350 }, { 5200, -500 }, { 7000, 100 } }, 330);
		P.Street({ { -300, 0 }, { 300, 0 } }, 1250);
		// la rue des écuries à celle de l'église, puis la rue basse
		P.Street({ { 100, -9900 }, { 350, -8400 }, { 200, -6800 }, { -350, -5200 }, { -300, -3400 }, { 0, -1500 }, { 0, 0 }, { 150, 1700 }, { 500, 3400 }, { 100, 5000 }, { -250, 7000 }, { 250, 8800 }, { 100, 10000 }, { 150, 12500 } }, 270); // elle continue au-delà du bord : la route du village
		P.Street({ { -6700, -10000 }, { -6300, -8300 }, { -6500, -6700 }, { -7050, -5000 }, { -7000, -3300 }, { -6700, -1500 }, { -6900, -350 }, { -6200, 1100 }, { -7250, 3200 }, { -6800, 5200 }, { -6450, 7000 }, { -6900, 8700 }, { -6700, 10000 } }, 250);
		// ----- Les ruelles : c'est autour d'elles que les maisons se rangent -----
		P.Street({ { -3000, 350 }, { -3050, -1300 }, { -3150, -2650 } }, 140);                                              // place : la ruelle du bas
		P.Street({ { 200, -6800 }, { 1500, -6950 }, { 2350, -6950 } }, 210);                                               // écuries : l'allée de l'enclos
		P.Street({ { 200, -6800 }, { -1600, -6900 }, { -3300, -6200 }, { -5000, -6900 }, { -6500, -6700 } }, 170);          // des écuries au faubourg
		P.Street({ { 100, 5000 }, { -1700, 5600 }, { -3500, 6900 }, { -5200, 6300 }, { -6450, 7000 } }, 170);              // de l'église aux entrepôts
		P.Street({ { -7050, -5000 }, { -5900, -5050 }, { -5000, -5000 } }, 170); P.Street({ { -5040, -5000 }, { -4960, -5000 } }, 430); // faubourg : le cul-de-sac
		P.Street({ { -6350, -8100 }, { -8000, -8250 }, { -9700, -8000 } }, 160);                                          // faubourg : le bas
		P.Street({ { -6500, 6500 }, { -8100, 6250 }, { -9700, 6500 } }, 180);                                             // entrepôts : la cour de derrière
		P.Street({ { 350, -8400 }, { 2800, -8900 }, { 5000, -7300 }, { 6900, -9300 } }, 150);                              // la piste du campement
		P.Street({ { 7000, 100 }, { 8000, 1500 }, { 8000, 4200 }, { 7500, 6600 } }, 130); P.Street({ { 3300, 3300 }, { 4700, 6200 }, { 7100, 7300 } }, 130); // les pistes du ravin
		P.Street({ { 150, 9250 }, { 850, 9250 }, { 1235, 9000 }, { 1700, 8960 } }, 70); P.Street({ { 850, 9250 }, { 1235, 9470 }, { 1800, 9480 } }, 70);    // le cimetière : entre les tombes
		P.Street({ { 500, 3400 }, { 1000, 3720 }, { 2500, 3700 }, { 3300, 3300 } }, 130); // entre l'hôtel et les pompes funèbres
	}

	/** Les pistes des nouveaux quartiers : la carrière à gauche, tout ce qui est de l'autre côté du pont à droite. */
	inline void Trails(FPlanner& P)
	{
		P.Ox = P.Oy = 0;
		P.Street({ { 6900, -9300 }, { 7100, -10900 }, { 6600, -12300 }, { 7100, -13800 }, { 8600, -14200 } }, 190);       // du campement au fond de la carrière
		P.Street({ { 6600, -12300 }, { 5300, -13400 }, { 4900, -15200 } }, 130);
		P.Street({ { 8750, 8800 }, { 9500, 9500 }, { 10300, 9800 } }, 170);                                                // après le pont : la fourche
		P.Street({ { 10300, 9800 }, { 11700, 8950 }, { 13100, 8750 }, { 14700, 9200 }, { 16300, 8900 } }, 170);            // vers les hauteurs
		P.Street({ { 10300, 9800 }, { 11200, 11300 }, { 12300, 12500 }, { 13500, 13650 }, { 14700, 14900 }, { 15900, 15600 } }, 190); // le gué, et le hameau
		P.Street({ { 11200, 11300 }, { 10450, 12200 }, { 9300, 12850 }, { 8200, 14100 } }, 170);                            // vers le ranch
		P.Street({ { 7000, 100 }, { 9000, 600 }, { 10600, 4300 }, { 12300, 5300 }, { 14300, 4900 } }, 120);                // du désert à l'éolienne, de ce côté du ravin
	}

	inline void Hills(FPlanner& P)
	{
		// la place descend doucement vers le puits
		P.Begin(Place); P.Bump(0, 0, 1500, -75); P.Bump(-2700, -2600, 700, 95); P.Hole(-2350, 2850, 330, 75); P.Bump(3000, 3100, 650, 90); P.Hole(2900, 200, 260, 55);
		P.Begin(Stables); P.Bump(-2300, 2300, 900, 120); P.Hole(-900, -2500, 380, 80); P.Bump(2800, -2700, 800, 110); P.Hole(2500, 1500, 300, 65); P.Bump(-3000, -900, 600, 80);
		P.Begin(Church); P.Bump(1500, 2300, 1700, 130); P.Bump(-2500, -700, 800, 105); P.Hole(-2100, 2100, 420, 85); P.Bump(2900, -900, 700, 90);
		P.Begin(Suburb); P.Bump(2250, 550, 800, 85); P.Hole(300, -2700, 360, 75); P.Bump(-2700, 2600, 900, 115); P.Hole(2700, 2400, 300, 70); P.Bump(-600, 900, 650, 70);
		P.Begin(LowStreet); P.Bump(-1800, -2500, 800, 110); P.Hole(-1500, 2900, 340, 75); P.Bump(-2700, 1500, 600, 80); P.Hole(2500, 700, 300, 60);
		P.Begin(Stores); P.Bump(2400, 200, 900, 115); P.Hole(-900, -2700, 380, 80); P.Bump(-2700, -300, 750, 100); P.Hole(-1300, 2500, 330, 70);
		P.Begin(Camp); P.Bump(-300, 2600, 900, 110); P.Bump(2600, 1500, 800, 120); P.Hole(-900, -2900, 380, 80); P.Hole(1500, -1500, 300, 65);
		P.Begin(Desert); P.Bump(-1700, 600, 900, 115); P.Bump(1300, -500, 1100, 140); P.Hole(-900, 2400, 480, 95); P.Hole(700, 1900, 350, 80); P.Bump(-2700, -2700, 900, 120); P.Bump(2700, 2700, 900, 130);
		P.Begin(Ravine); P.Bump(-2300, -1700, 1000, 130); P.Hole(-700, -2400, 420, 90); P.Bump(-2500, 1700, 800, 110); P.Hole(-1200, 700, 330, 75);
		// la carrière : un creux entre des hauteurs, taillées à pic par les parois posées plus bas
		P.Begin(Quarry); P.Bump(3300, -300, 1500, 170); P.Bump(3000, -3000, 1700, 360); P.Bump(200, -3500, 1500, 300); P.Bump(-200, -700, 1500, -70); P.Hole(-1500, 1500, 420, 80); P.Bump(-2700, 2500, 900, 130);
		P.Begin(Heights); P.Bump(2600, -2700, 1700, 380); P.Bump(-1200, -2600, 1200, 220); P.Bump(3200, 3000, 1300, 150); P.Bump(-2300, 2900, 900, 130); P.Hole(-300, 3000, 380, 80);
		P.Begin(River); P.Bump(3100, 2900, 1500, 60); P.Bump(-2700, -2700, 1000, 150); P.Bump(-2600, 2900, 1100, 170); P.Hole(-1400, -1600, 400, 75);
		P.Begin(Ranch); P.Bump(-2700, -1800, 1200, 200); P.Bump(3000, -2900, 900, 120); P.Hole(300, -2700, 330, 70);
	}

	inline void Square(FPlanner& P)
	{
		P.Begin(Place);
		// en arc au fond de la place, tournés vers le puits ; les autres au bord des rues qui en partent
		P.House("saloon", Saloon, 1560, -1330, 160, 0, MainSaloon);
		P.House("sherif", Sheriff, 1560, 1330, 200, 21, TakenSheriff, 1.35f);
		P.Nudge(-100, 0, 0.85f).House("hotel", Hotel, 780, 2780, 195, 0, Find<HotelIn, 20, Orange, Jaune>);
		P.House("banque", Bank, 700, -2820, 165, 22, RobbedBank, 1.2f);
		P.Nudge(0, 0, 0.85f).Row("magasin", Shop, -2150, -1200, 0, Find<ShopIn, 21, Jaune>);
		P.Nudge(-250, 100, 0.85f).Row("barbier", Barber, -2000, 1200, 0, Hide<BarberIn, 24, Vase>);
		P.Row("maison_place_1", Home, -2250, -2350, 0, Find<StudyIn, 22, Grise>, 1.f, 250, Adobe);
		P.Row("maison_place_2", Home, 3160, 900, 0, Hide<HomeIn, 25, Urne>);
		P.Nudge(0, 240, 0.8f).Row("maison_place_3", Home, 3080, -1300, 0, Arm<WorkshopIn, 40, Marteau>);

		// le puits, au creux de la place ; tout ce qui fait un jour de marché autour
		P.Solid("western_puits", 0, 0, 200, 135, 115);
		P.Solid("western_abreuvoir", -330, -380, 130, 115, 70); P.Solid("western_chariot", 550, 760, 60, 175, 112); P.Solid("western_chariot", -900, -650, 25, 175, 112);
		P.Solid("western_foin", 700, -820, 40, 95, 100); P.Solid("western_bagages", 690, 1010, 150, 85, 95); P.Solid("western_caisses", 330, 930, 200, 75, 95);
		P.Solid("western_tonneau", -1060, -470, 0, 48, 95); P.Solid("western_tonneau", 640, -960, 90, 48, 95); P.Solid("western_attache", 1000, -1050, 200, 105, 90); P.Solid("western_attache", 1150, 720, 160, 105, 90);
		P.Post(Bench.X, Bench.Y, 100, 120); // l'établi (ArcTable.h, posé par ArcGameModeOuest.cpp)
		// le marché : trois étals, leurs caisses, de quoi s'asseoir
		for (const FPt& A : { FPt{ -450, 1150 }, FPt{ -1250, 1000 }, FPt{ 250, -1250 } })
		{
			P.Solid("western_treteaux", A.X, A.Y, 180 + P.R(-14, 14), 115, 85); P.Put("western_caisses", A.X + 175, A.Y + 30, 200, 0.9f); P.Post(A.X + 175, A.Y + 30, 70, 90); P.Solid("western_tonneau", A.X + 30, A.Y + 190, 0, 48, 95);
		}
		P.Solid("western_panneau", -750, -420, 190, 30, 160); P.Solid("western_table_1", 960, -640, 30, 112, 80);
		P.Lamp(950, -330, 180); P.Lamp(880, 480, 180); P.Lamp(-1100, 330, 180); P.Lamp(-600, -1300, 180);
		P.Crate(11, -1120, -330, 1); P.Crate(12, 420, 1090, 0); P.Crate(13, -1900, 2650, 0); P.Crate(14, -3100, -2100, 1); P.Crate(15, 2750, -2350, 0); P.Crate(16, 3000, 2500, 1); P.Crate(17, -1850, -2900, 0);
		P.Folk("sherif", "sherif", 420, 330, 215);
		P.Lieu("grand_place", "La grand-place", -1450, 250); P.Lieu("porte_saloon", "La porte du saloon", 1360, -1030);
	}
	inline void Barns(FPlanner& P)
	{
		P.Begin(Stables);
		// deux écuries face à face dans l'allée, l'enclos au bout ; les maisons en face de la grande rue
		P.Row("ecurie_1", Barn, 1500, -900, 0, Find<StableIn, 20, Jaune, Jaune>);
		P.Row("ecurie_2", Barn, 1500, 900, 0, Hide<BarnIn, 20, Caisse>);
		P.Row("maison_ecuries_1", Home, 1200, -2700, 0, Find<BedroomIn, 21, Orange>);
		P.Row("maison_ecuries_2", Home, 900, 2500, 0, Find<HomeIn, 22, Orange>, 1.f, 250, Logs);
		P.Row("maison_ecuries_3", Home, -1300, -900, 0, Hide<StudyIn, 21, Urne>);
		P.Row("barbier_ecuries", Barber, -1500, 1000, 0, Find<BarberIn, 23, Bleue>);
		// un enclos, son foin et son abreuvoir ; il s'ouvre vers la rue
		P.Fence({ -400, -3000 }, { -1500, -3150 }); P.Fence({ -400, -3000 }, { -300, -2300 }); P.Fence({ -1500, -3150 }, { -1650, -2100 });
		// l'enclos aux chevaux, au bout de l'allée
		P.Fence({ 2450, -800 }, { 2450, -180 }); P.Fence({ 2450, 280 }, { 2450, 900 }); P.Fence({ 3350, -800 }, { 3350, -180 }); P.Fence({ 3350, 280 }, { 3350, 900 }); P.Fence({ 2450, -800 }, { 3350, -800 }); P.Fence({ 2450, 900 }, { 3350, 900 });
		P.Solid("cheval_bai", 2950, -450, 150, 95, 200); P.Solid("cheval_creme", 3050, 480, 215, 95, 200); P.Solid("western_abreuvoir", 2700, 700, 90, 115, 70);
		P.Solid("western_chateau_eau", 2700, -1700, 200, 150, 400); P.Solid("western_foin", -1250, -2900, 20, 95, 100);
		P.Solid("western_foin", 550, 2700, 60, 95, 100); P.Solid("western_foin", 760, 2850, 130, 95, 100); P.Solid("western_attache", 560, 600, 180, 105, 90); P.Solid("western_chariot", -900, 500, 15, 175, 112);
		P.Lamp(-250, 2650, 180); P.Lamp(-150, -800, 180);
		P.Lieu("chateau_eau", "Le château d'eau", 2300, -1650); P.Lieu("enclos", "L'enclos", -900, -2350);
		P.Crate(1, -1420, -2900, 0); P.Crate(2, 2300, 1550, 1); P.Crate(3, 3000, -1500, 0); P.Crate(4, -3000, 2600, 1); P.Crate(5, 700, 3150, 1);
	}
	inline void Hallows(FPlanner& P)
	{
		P.Begin(Church);
		// l'église au milieu de son parvis, le cimetière à droite, les pompes funèbres à gauche
		P.House("eglise", Chapel, 900, 100, 181, 0, Find<ChapelIn, 20, Jaune, Orange>);
		P.Row("pompes", Coffins, 1200, -2400, 21, Haunted, 1.25f);
		P.Nudge(-300, -100, 0.85f).Row("maison_eglise_1", Home, -1000, -2100, 0, Arm<BedroomIn, 40, Guitare>);
		P.Nudge(-250, 0, 0.88f).Row("maison_eglise_2", Home, -1150, -1080, 0, Find<HomeIn, 21, Orange>, 1.f, 250, Adobe);
		P.Nudge(-120, 90).Row("maison_eglise_3", Home, -2350, -400, 0, Find<WorkshopIn, 22, Grise, Grise>);
		P.Row("magasin_eglise", Shop, 900, -1010, 0, Find<TailorIn, 23, Bleue>);
		// le cimetière, sur la colline
		P.Fence({ 700, 1500 }, { 700, 2000 }, false); P.Fence({ 700, 2450 }, { 700, 3150 }); P.Fence({ 700, 3150 }, { 2300, 3250 }); P.Fence({ 2300, 1500 }, { 2300, 3250 }); P.Fence({ 700, 1500 }, { 700, 2050 });
		for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) if (i || j != 1) P.Solid("tombe", 1100 + 440.f * i + P.R(-40, 40), 1750 + 480.f * j + P.R(-50, 50), 180 + P.R(-18, 18), 88, 90, 0.85f);
		P.Solid("arbre_mort", 2050, 2950, 40, 40, 300);
		P.Lamp(250, 900, 180); P.Lamp(-100, -900, 180);
		// la sortie vers le village : une ouverture dans la palissade, deux fanaux, un panneau
		P.Fence({ -1100, 3300 }, { -330, 3300 }); P.Fence({ 550, 3300 }, { 1450, 3300 }); P.Lamp(-300, 3170, 180); P.Lamp(520, 3170, 180); P.Solid("western_panneau", 510, 2820, 200, 40, 200, 1.5f);
		P.Lieu("route_village", "La route du village", ArcOuest::Trail.X, ArcOuest::Trail.Y - P.Oy);
		P.Lieu("ruelle", "Le coin de l'église", 1700, -750); P.Lieu("cimetiere", "Le cimetière", 1480, 2450);
		P.Crate(1, 2120, 1700, 2); P.Crate(2, 2900, 700, 0); P.Crate(3, -2900, -1700, 1); P.Crate(4, -2700, 1500, 0); P.Crate(6, 900, 2950, 3);
	}
	inline void Homes(FPlanner& P)
	{
		P.Begin(Suburb);
		// la ruelle du haut, le cul-de-sac à droite avec sa planque au fond, le bas du faubourg
		P.Row("maison_faubourg_1", Home, 1500, -500, 0, Find<HomeIn, 20, Orange>, 1.f, 250, Logs);
		P.Nudge(0, 150).Row("barbier_faubourg", Barber, 2600, -400, 0, Hide<BarberIn, 22, Vase>);
		P.Row("maison_faubourg_2", Home, 1300, -2700, 0, Find<StudyIn, 21, Bleue>);
		P.Nudge(0, 0, 0.85f).Row("maison_faubourg_5", Home, 1950, 1000, 0, Hide<BedroomIn, 23, Urne>, 1.f, 170);
		P.Row("maison_faubourg_6", Home, 1950, 3000, 0, Find<WorkshopIn, 22, Grise>, 1.f, 170);
		P.Row("maison_faubourg_3", Home, 3000, 2000, 21, Hideout, 1.f, 180);
		P.Row("maison_faubourg_4", Home, -900, -1900, 0, Arm<HomeIn, 40, Hache>, 1.f, 250, Adobe);
		P.Row("ecurie_faubourg", Barn, -2100, -700, 0, Find<StableIn, 23, Jaune>);
		// des potagers et du linge entre les maisons
		for (const FPt& A : { FPt{ 1150, 300 }, FPt{ -300, -1100 }, FPt{ -2200, 1150 } }) { P.Put("western_potager", A.X, A.Y, 180 + P.R(-15, 15)); P.Fence({ A.X + 200, A.Y - 280 }, { A.X + 200, A.Y + 280 }); }
		P.Solid("western_abreuvoir", 100, 2600, 100, 115, 70); P.Solid("western_chariot", -2550, 700, 70, 175, 112); P.Solid("western_foin", -2450, -2300, 0, 95, 100);
		P.Lamp(250, -600, 180); P.Lamp(450, 2300, 180);
		P.Lieu("faubourg", "Le faubourg", 2500, 300);
		P.Crate(1, 3000, -900, 0); P.Crate(2, -3000, 3000, 1); P.Crate(3, 700, 3150, 0); P.Crate(4, -3000, -2900, 1);
	}
	inline void Low(FPlanner& P)
	{
		P.Begin(LowStreet);
		// ecurie_basse en retrait de sa voisine : sinon son mur remplit l'écran devant la porte de maison_bas_1 (Outils/ApercuOuest/portes.py)
		// une vraie rue commerçante : des façades des deux côtés, une à côté de l'autre sans être alignées
		P.Nudge(-60, -460, 0.85f).Row("ecurie_basse", Barn, -2350, -1000, 0, Find<BarnIn, 20, Jaune, Jaune>);
		P.Nudge(20, 60).Row("maison_bas_1", Home, -1150, -1300, 0, Find<BedroomIn, 21, Bleue>, 1.f, 250, Adobe);
		P.Row("magasin_bas", Shop, 1300, -1200, 0, Arm<GunsIn, 40, Arc>, 1.f, 250, Tower);
		P.Row("barbier_bas", Barber, 2450, -900, 0, Find<BarberIn, 22, Bleue>);
		P.Nudge(0, 150).Row("maison_bas_2", Home, -2350, 1000, 0, Hide<HomeIn, 20, Urne>);
		P.Nudge(-100, 150, 0.8f).Row("hotel_bas", Hotel, -1200, 900, 0, Find<GamesIn, 23, Orange>);
		P.Row("maison_bas_3", Home, 1700, 1300, 0, Find<StudyIn, 24, Grise>, 1.f, 250, Logs);
		P.Solid("western_chariot", -650, 1150, 30, 175, 112); P.Solid("western_bagages", -560, 1420, 150, 85, 95); P.Solid("western_attache", 560, -650, 190, 105, 90); P.Solid("western_abreuvoir", 300, 850, 180, 115, 70);
		P.Solid("western_caisses", -3000, 750, 200, 75, 95); P.Solid("western_tonneau", -3100, -350, 0, 48, 95);
		P.Lamp(480, -1650, 180); P.Lamp(400, 1200, 180); P.Lamp(-2700, 550, 180);
		// le stand de tir : une palissade, et de quoi briser posé devant
		P.Fence({ 1500, -3100 }, { 1500, -2050 }); P.Solid("western_foin", 1380, -3000, 0, 95, 100); P.Solid("western_foin", 1380, -2130, 0, 95, 100); P.Solid("western_panneau", 750, -2000, 190, 30, 160);
		for (int k = 0; k < 4; ++k) P.Crate(30 + k, 1290, -2820 + 175.f * k, 2);
		P.Lieu("rue_basse", "La rue basse", 250, -1750);
		P.Crate(1, -3000, 3000, 0); P.Crate(2, 2850, -1700, 1); P.Crate(3, 2950, 2900, 0); P.Crate(4, -3000, -2700, 1); P.Crate(5, 2300, 100, 0);
	}
	inline void Sheds(FPlanner& P)
	{
		P.Begin(Stores);
		// la distillerie au fond de sa cour, la réserve des bandits à côté, les autres dans la cour de derrière
		P.House("distillerie", Candy, 1300, 1450, 178, 50, Distillery);
		P.Row("entrepot_1", Barn, 1400, -2300, 22, Cache);
		P.Nudge(-200, 0, 0.85f).Row("entrepot_2", Barn, -1700, -1700, 0, Find<StoreroomIn, 20, Jaune, Grise>);
		P.Row("magasin_entrepots", Shop, -1380, 300, 0, Hide<ShopIn, 23, Tonneau>, 1.f, 250, Tower);
		P.Row("maison_entrepots", Home, -2700, 200, 0, Arm<WorkshopIn, 40, Pioche>);
		P.Row("maison_entrepots_2", Home, 1150, 2800, 0, Find<BedroomIn, 21, Orange>, 1.f, 250, Logs);
		for (int k = 0; k < 3; ++k) { P.Solid("western_caisses", 2700 + 170.f * (k & 1), 400 + 190.f * k, 90.f * k, 75, 95, 1.1f); }
		P.Solid("western_foin", -900, 1500, 60, 95, 100); P.Solid("western_foin", -1080, 1650, 130, 95, 100); P.Solid("western_chariot", -400, -300, 80, 175, 112); P.Solid("western_bagages", -700, -550, 150, 85, 95);
		P.Solid("western_chateau_eau", 2700, 2700, 170, 150, 400);
		P.Lamp(500, 500, 180); P.Lamp(-500, -1900, 180);
		P.Lieu("entrepots", "Les entrepôts", 2600, -450);
		P.Crate(1, 2500, 3050, 0); P.Crate(2, -3000, -2800, 1); P.Crate(3, -3000, 1400, 0); P.Crate(4, 3000, -1300, 1); P.Crate(5, -700, 3130, 0);
	}

	inline void Wild(FPlanner& P)
	{
		// ----- Le désert : les buttes au fond, une carcasse au milieu -----
		P.Begin(Desert); P.Ox -= 4750;
		// la carcasse, longue de 13 m : on tourne autour
		P.Put("desert_carcasse", 5000, 250, 60, 1.f);
		for (int k = -2; k <= 2; ++k) P.Post(5000 + k * 235.f * 0.866f, 250 - k * 235.f * 0.5f, 190, 300);
		P.Solid("desert_eolienne", 7250, -2300, 180, 170, 400);
		P.Solid("desert_crane_vache", 2700, 800, 200, 60, 70); P.Solid("desert_crane_vache", 6300, 2300, 160, 60, 70);
		struct FBit { float X, Y; int Kind; float Big; };
		const FBit Bits[] = { { 2300, -900, 0, 1.2f }, { 3300, -1900, 4, 1.3f }, { 3480, -1830, 2, 1.1f }, { 4100, -700, 1, 1.f }, { 5900, -900, 4, 1.7f }, { 6150, -1150, 1, 1.1f }, { 7300, -700, 0, 1.2f },
			{ 3000, 2900, 4, 1.5f }, { 3500, 1350, 0, 1.1f }, { 4350, 2500, 1, 1.f }, { 5300, 2750, 4, 1.6f }, { 7400, 1000, 4, 1.8f }, { 7100, 2900, 0, 1.3f }, { 4500, -2800, 4, 1.4f }, { 4690, -2880, 2, 1.f }, { 6700, 500, 2, 1.2f }, { 1900, 1500, 3, 1.2f }, { 2050, -3050, 3, 1.f } };
		static const char* const Names[] = { "desert_cactus_1", "desert_cactus_2", "desert_cactus_3", "desert_rocher_2", "desert_rocher_3" };
		const float Rads[] = { 55, 55, 62, 85, 110 }, Highs[] = { 340, 400, 100, 70, 110 };
		for (const FBit& T : Bits) P.Solid(Names[T.Kind], T.X, T.Y, P.R(0, 360), Rads[T.Kind] * T.Big, T.Kind == 4 && T.Big > 1.45f ? 170.f : Highs[T.Kind] * std::min(T.Big, 1.05f), T.Big);

		P.Lieu("desert", "Le désert", 2100, 200); P.Lieu("carcasse", "La grande carcasse", 4600, 950); P.Lieu("eolienne", "L'éolienne", 6850, -2850); P.Lieu("rochers", "Les gros rochers", 6900, 1400);
		P.Crate(1, 7950, -3200, 0); P.Crate(2, 7950, 3200, 0); P.Crate(3, 6950, -2450, 1); P.Crate(4, 5450, 2950, 0, 160); P.Crate(5, 5900, -1200, 1);
		P.Crate(6, 4350, -3000, 0); P.Crate(7, 7950, 200, 1); P.Crate(8, 2900, 3150, 0);
		P.Foes(1, 6600, -2050, 0, 0, 0, 5);
		P.Foes(2, 6500, 1700, 3, 1, 1, 0);
	}
	inline void Wagons(FPlanner& P)
	{
		// ----- Le campement : un cercle de chariots, des tentes -----
		P.Begin(Camp); P.Ox += 4750; P.Oy -= 4750;
		// le cercle de chariots, ouvert vers la caméra, autour du feu de camp éteint
		for (int k = 0; k < 6; ++k)
		{
			const float A = (-125.f + 50.f * k) * 0.0174533f;
			P.Solid("western_chariot", -4500 + 1050 * std::cos(A), 5000 + 1050 * std::sin(A), A * 57.29578f + 90.f, 175, 112);
		}
		P.Solid("western_foin", -4450, 5000, 20, 95, 100); P.Solid("western_table_1", -4850, 5300, 60, 112, 80); P.Solid("western_tonneau", -4180, 4700, 0, 48, 95);
		P.Solid("western_chateau_eau", -1900, 3900, 200, 150, 400); P.Solid("western_abreuvoir", -2200, 3650, 180, 115, 70);
		P.Solid("western_bagages", -6300, 3300, 160, 85, 95); P.Solid("western_bagages", -6450, 3500, 220, 85, 95); P.Solid("western_caisses", -6250, 3560, 170, 75, 95);
		P.Solid("western_treteaux", -7200, 5000, 90, 115, 85); P.Solid("western_foin", -2300, 7650, 60, 95, 100); P.Solid("western_foin", -2550, 7750, 140, 95, 100); P.Solid("western_foin", -6000, 7800, 30, 95, 100);
		P.Solid("western_caisses", -7600, 7600, 180, 75, 95); P.Solid("western_tonneau", -7500, 7680, 0, 48, 95); P.Solid("western_attache", -1750, 5600, 180, 105, 90); P.Solid("western_attache", -1750, 6100, 180, 105, 90);
		P.Solid("desert_cactus_1", -6900, 2100, 80, 60, 340, 1.1f); P.Solid("desert_cactus_2", -2900, 2000, 10, 60, 400);
		P.Fence({ -3150, 6500 }, { -2250, 6500 });

		P.Crate(1, -1560, 1600, 0); P.Crate(2, -1560, 7950, 1); P.Crate(3, -7950, 7950, 0); P.Crate(4, -7950, 1560, 1); P.Crate(5, -6120, 3380, 0, 150);
		P.Crate(6, -2450, 6680, 0); P.Crate(7, -2600, 6700, 1); P.Crate(8, -4300, 5170, 1); P.Crate(9, -7050, 5180, 0);
		P.Foes(1, -6900, 6500, 3, 1, 0, 0);
		P.Foes(2, -2700, 7190, 2, 1, 1, 0);
		P.Lieu("campement", "Le campement", -5200, 2500); P.Lieu("chariots", "Le cercle de chariots", -4900, 4600); P.Lieu("fond_campement", "Le fond du campement", -7000, 7100); P.Lieu("foin", "Les bottes de foin", -2000, 7100);
		P.Solid("western_tente", -5800, 5500, 200, 170, 200); P.Solid("western_tente", -3000, 5900, 160, 170, 200); P.Solid("western_tente", -5600, 6700, 230, 170, 200);
	}
	inline void Canyon(FPlanner& P)
	{
		// ----- Le ravin : cinq mètres à passer. Il court d'un bord à l'autre de la carte : tout ce qui est derrière attend le pont -----
		P.Begin(Ravine);
		P.Rift({ { -100, 10900 }, { -650, 8100 }, { -350, 5700 }, { -200, 3800 }, { 700, 1900 }, { 2000, 900 }, { 3900, 700 }, { 5700, 350 }, { 8100, 100 }, { 10900, 650 } }, 260, 520, 1, 4);
		// place gardée libre pour le tas de pâte qui devient un pont : (850, 850), sur la rive de gauche
		P.M.Quarters[Ravine].Lamps.push_back({ 650 + P.Ox, 650 + P.Oy, 230.f }); P.Solid("western_fanal", 650, 650, 180, 25, 110);
		P.Solid("arbre_mort", 300, 900, 100, 40, 300);
		P.Crate(1, 2500, 2300, 0); P.Crate(2, 2700, 2450, 1); P.Crate(3, 2350, 2650, 0); P.Crate(4, 3050, 1900, 1);
		P.Crate(5, -3000, -2900, 0); P.Crate(6, 2900, -2900, 1); P.Crate(7, -2900, 3000, 0);
		P.Lieu("ravin", "Le bord du ravin", 200, 200); P.Lieu("reserve", "De l'autre côté du ravin", 2350, 1750);
		P.Foes(1, 1700, -1900, 0, 0, 0, 5); P.Foes(2, -1000, 2400, 2, 1, 0, 0);
	}

	/** La grotte : une salle, puis un éboulis, et l'or derrière. */
	inline void Mine(FInside& I)
	{
		const float W = I.W, D = I.Deep, Cut = D - 470, Gate = 150;
		// la roche laissée en place coupe la grotte en deux ; elle est basse, pour voir derrière
		for (int s = -1; s <= 1; s += 2)
		{
			I.Bar(s * (Gate + 60), Cut, s * (W - 40), Cut, 60, 160);
			const int K = std::max(1, int((W - Gate) / 230));
			for (int k = 0; k < K; ++k) I.Put("mine_bloc", s * (Gate + (W - Gate) * (k + 0.5f) / K), Cut, 90.f * k, (W - Gate) / K / 230.f);
		}
		I.Rubble(20, 0, Cut, Gate);
		for (int k = 0; k < 4; ++k) I.Crate(21 + k, -W + 200 + (2 * W - 400) * k / 3, D - 170 - 40.f * (k & 1), 9); // les filons
		I.Clay(25, 0, D - 130, Grise, Grise, Grise);
		// la voie et son wagonnet, ce qu'il faut pour travailler
		I.Solid("wagonnet", -W + 230, 300, 15, 85, 110); I.Solid("western_caisses", W - 120, 160, 0, 75, 95); I.Solid("western_tonneau", W - 110, 330, 0, 48, 95);
		I.Against(WallLeft, 520, "western_applique", 0, 0, 0, 210); I.Against(WallRight, 520, "western_applique", 0, 0, 0, 210);
		I.Folk("mineur_grotte", "citoyen_mineur", 260, Cut - 170, 160);
	}
	inline void DigSite(FPlanner& P)
	{
		// ----- La carrière : des parois de roche au fond et à gauche, les mineurs au travail, la grotte -----
		P.Begin(Quarry);
		P.House("grotte", Cave, 1700, -500, 180, 0, Mine, 1.45f);
		P.Skip(2); P.House("cabane_mineurs", Home, 600, 1900, 188, 0, Find<WorkshopIn, 26, Grise>, 1.f, Logs); // plus haut que le chemin : en dessous, son toit le cachait (toits.py)
		// les parois, d'un seul tenant de chaque côté de la grotte
		auto Cliff = [&](std::vector<FPt> L)
		{
			for (size_t k = 1; k < L.size(); ++k)
			{
				const FPt A = L[k - 1], B = L[k];
				const float Long = std::hypot(B.X - A.X, B.Y - A.Y), Yaw = std::atan2(B.Y - A.Y, B.X - A.X) * 57.29578f + 90.f;
				const int K = std::max(1, int(Long / 480 + 0.5f));
				for (int i = 0; i < K; ++i) { const float T = (i + 0.5f) / K; P.M.Quarters[P.Q].Items.push_back({ "mine_paroi", A.X + (B.X - A.X) * T + P.Ox, A.Y + (B.Y - A.Y) * T + P.Oy, -60, Yaw, Long / K / 480.f, 1, P.R(0.85f, 1.15f), ETint::Blanc, 0 }); }
				P.Wall(A, B, 330);
			}
		};
		Cliff({ { 1750, 480 }, { 2050, 1300 }, { 2950, 1750 }, { 3500, 1800 } });
		Cliff({ { 1750, -1480 }, { 1500, -2300 }, { 500, -2650 }, { -900, -2500 }, { -1700, -2900 }, { -1900, -3500 } });
		// des blocs taillés, des wagonnets, un échafaudage de planches
		for (const FPt& A : { FPt{ 700, 1300 }, FPt{ 960, 1180 }, FPt{ -500, -1700 }, FPt{ -300, -1930 }, FPt{ 1050, -1900 }, FPt{ -2300, -900 } }) P.Solid("mine_bloc", A.X, A.Y, P.R(0, 360), 125, 130);
		P.Solid("wagonnet", 550, 420, 75, 85, 110); P.Solid("wagonnet", 200, -1300, 20, 85, 110); P.Solid("western_treteaux", -350, 900, 170, 115, 85); P.Solid("western_chariot", -900, 1300, 40, 175, 112);
		P.Solid("western_tente", -2500, 300, 200, 170, 200); P.Solid("western_foin", -2300, 700, 20, 95, 100); P.Solid("western_abreuvoir", -700, 1700, 100, 115, 70);
		P.Lamp(1300, 350, 180); P.Lamp(-100, -900, 180); P.Lamp(-1900, 1250, 180);
		// le vieux mineur à l'entrée, les autres sur la roche
		P.Folk("mineur", "citoyen_mineur", -250, 1650, 150); P.Folk("mineur_roche", "citoyen_mineur", 380, 1230, 20); P.Folk("mineur_paroi", "citoyen_mineur", -330, -1390, 250); P.Folk("mineur_wagonnet", "citoyen_mineur", 330, -1580, 190);
		P.Lieu("carriere", "La carrière", -150, 300); P.Lieu("grotte", "La grotte", 1150, -1100); P.Lieu("fond_carriere", "Le fond de la carrière", -2300, -1900);
		P.Icone("carriere", "carriere");
		P.Crate(1, 1180, 830, 1); P.Crate(2, -1250, -2200, 0); P.Crate(3, 2500, 2700, 1); P.Crate(4, -3000, 3000, 0); P.Crate(5, -3050, -2700, 1); P.Crate(6, 700, 2800, 0);
		P.Heap(1, 780, -2150, Grise, Grise); P.Heap(2, 1500, 700, Grise); P.Heap(3, -2900, -300, Orange);
		P.Foes(1, -2400, -2300, 2, 0, 2, 0); // ceux-là lancent de la dynamite : on la leur renvoie, ou on l'attire vers l'éboulis
	}
	/** Les fantômes de l'hôtel abandonné. */
	inline void Ghosts(FInside& I) { ArcInterieurs::HotelIn(I); I.Foes(2, 100, 420, 0, 0, 0, 4); I.Crate(21, I.Nook.X, I.Nook.Y, Urne); }
	inline void HighLands(FPlanner& P)
	{
		// ----- Les hauteurs : de ce côté du ravin, un belvédère et une éolienne ; de l'autre, un hameau abandonné -----
		P.Begin(Heights);
		P.Solid("desert_eolienne", 900, -1650, 180, 170, 400); P.Solid("western_banc", 2300, -2300, 200, 80, 80);
		P.Crate(1, 2500, -2750, 3); P.Crate(2, -2800, -3000, 0); P.Crate(3, 3000, -700, 1); P.Crate(4, -1900, -900, 1);
		P.Heap(1, 2750, -2500, Jaune, Jaune, Jaune); P.Heap(2, -1500, -2300, Jaune);
		P.Lieu("belvedere", "Le belvédère", 2100, -2800); P.Lieu("eolienne_haute", "La vieille éolienne", 450, -2150);
		P.Icone("belvedere", "belvedere"); P.Icone("hameau_abandonne", "hameau_abandonne");
		P.Foes(1, -600, -1700, 0, 0, 0, 4);
		P.Row("hotel_abandonne", Hotel, 300, 2700, 20, Ghosts, 1.2f);
		P.Row("maison_abandonnee_1", Home, -1500, 2900, 0, Find<BedroomIn, 22, Orange, Jaune>, 1.f, 250, Adobe);
		P.Nudge(0, -200).Row("maison_abandonnee_2", Home, 2100, 3000, 0, Hide<StudyIn, 23, Vase>);
		P.Solid("western_puits", -400, 2150, 160, 135, 115); P.Solid("arbre_mort", -2700, 1500, 30, 40, 300); P.Solid("arbre_mort", 2850, 1250, 130, 40, 300); P.Solid("western_chariot", 1200, 1250, 70, 175, 112);
		P.Lieu("hameau_abandonne", "Le hameau abandonné", 700, 1600);
		P.Crate(5, 3100, 1400, 2); P.Crate(6, -3000, 2100, 3); P.Crate(7, 1000, 3200, 2);
		P.Heap(3, 2900, 2750, Grise, Orange);
	}
	inline void Lodge(FInside& I) { ArcInterieurs::HomeIn(I); I.Foes(2, 130, 350, 2, 1, 0, 0); I.Crate(22, I.Nook.X, I.Nook.Y, Caisse); }
	inline void Creek(FPlanner& P)
	{
		// ----- La rivière : un gué, un hameau de pêcheurs sur l'autre rive, des bandits qui guettent le gué -----
		P.Begin(River);
		// les deux cabanes sont plus haut que le chemin : en dessous, leur toit le cachait (toits.py)
		P.Skip(2); P.House("cabane_pecheur", Home, 2200, 2400, 195, 0, Find<HomeIn, 20, Bleue, Bleue>, 1.f, Logs);
		P.Row("comptoir_riviere", Shop, 2050, 700, 0, Find<ShopIn, 21, Bleue, Jaune>, 1.f, 250, Tower);
		P.Skip(2); P.House("cabane_gue", Home, -400, -1300, 188, 23, Lodge, 1.f, Logs);
		// au bord de l'eau : des bottes, des barriques, un campement de pêche
		P.Solid("western_treteaux", 300, 900, 200, 115, 85); P.Solid("western_tonneau", 480, 1080, 0, 48, 95); P.Solid("western_linge", 2900, 1600, 160, 150, 180); P.Solid("western_tente", 2500, -400, 190, 170, 200);
		P.Solid("western_chariot", 1500, 2700, 30, 175, 112); P.Solid("western_puits", 1950, 1950, 180, 135, 115); P.Lamp(950, 1150, 180); P.Lamp(-1050, -1000, 180);
		P.Folk("pecheur", "citoyen_fermier", 150, 420, 200); P.Folk("riviere_marchande", "citoyenne_vachere", 1350, 500, 200);
		P.Lieu("gue", "Le gué", -1400, -1150); P.Lieu("hameau_riviere", "Le hameau de la rivière", 1016, 1427); P.Lieu("source", "La source", 3000, -1000);
		P.Icone("gue", "gue");
		P.Crate(1, 3050, -2700, 0); P.Crate(2, 3100, 3100, 3); P.Crate(3, -3000, -3000, 1); P.Crate(4, -3050, 2900, 0); P.Crate(5, 700, -2900, 1); P.Crate(6, -900, 3000, 0);
		P.Heap(1, 2050, -1150, Bleue, Bleue, Bleue); P.Heap(2, -760, 380, Bleue); P.Heap(3, -2500, 1300, Bleue, Jaune);
		P.Foes(1, 1500, -2600, 2, 1, 0, 0);
		// l'herbe pousse au bord de l'eau, et des galets y roulent
		P.Ox = P.Oy = 0;
		for (const ArcMap::FRiver& K : P.M.Rivers) for (size_t k = 1; k < K.Line.size(); ++k)
		{
			const FPt A = K.Line[k - 1], B = K.Line[k];
			const float Long = std::hypot(B.X - A.X, B.Y - A.Y), Ux = (B.X - A.X) / Long, Uy = (B.Y - A.Y) / Long;
			for (float T = P.R(0, 75); T < Long; T += 75)
			{
				const float Off = (P.I(0, 1) ? 1.f : -1.f) * (K.Half + P.R(20, 210)), X = A.X + Ux * T - Uy * Off, Y = A.Y + Uy * T + Ux * Off;
				if (!Within(P.M, X, Y) || P.StreetGap(X, Y) < 20 || P.RiverGap(X, Y) < 15) continue;
				P.Q = QuarterAt(P.M, X, Y);
				const bool bStone = !P.I(0, 4);
				P.Put(bStone ? "desert_rocher_1" : "western_herbe", X, Y, P.R(0, 360), bStone ? P.R(0.5f, 1.1f) : P.R(0.9f, 1.7f));
			}
		}
	}
	inline void Barnyard(FInside& I) { ArcInterieurs::BarnIn(I); I.Foes(2, 60, 380, 2, 0, 1, 0); I.Crate(21, 250, I.Deep - 260, 0); }
	inline void Farm(FPlanner& P)
	{
		// ----- Le ranch, tenu par des bandits : la maison, deux granges, un enclos au bord de l'eau -----
		P.Begin(Ranch);
		P.Nudge(0, 350).Row("maison_ranch", Home, 2550, -600, 0, Find<BedroomIn, 20, Orange, Jaune>);
		P.Nudge(-300, -500, 0.78f).Row("grange_ranch", Barn, 500, -1300, 22, Barnyard, 1.2f);
		P.Row("ecurie_ranch", Barn, 1000, 1250, 0, Find<StableIn, 23, Jaune, Jaune>);
		P.Fence({ 200, 1900 }, { 200, 3150 }); P.Fence({ 200, 3150 }, { 900, 3150 }); P.Fence({ 200, 1900 }, { 420, 1900 });
		P.Solid("cheval_creme", 650, 2500, 200, 95, 200); P.Solid("western_foin", 900, 2150, 40, 95, 100); P.Solid("western_abreuvoir", 700, 2950, 100, 115, 70);
		P.Solid("western_chateau_eau", 2900, 400, 180, 150, 400); P.Solid("western_chariot", 1850, 950, 100, 175, 112); P.Solid("western_foin", 1900, -2500, 60, 95, 100); P.Solid("western_foin", 2080, -2650, 130, 95, 100);
		P.Lamp(1500, -350, 180); P.Lamp(2500, -1500, 180);
		P.Lieu("ranch", "Le ranch", 1750, -480); P.Lieu("berge", "La berge", 2350, 2700);
		P.Icone("ranch", "ranch");
		P.Crate(1, 3100, -3000, 1); P.Crate(2, 700, -3050, 0); P.Crate(3, 3000, 2600, 0); P.Crate(4, 2700, -2500, 1);
		// de ce côté du ravin, au bout de la piste de l'église
		P.Crate(5, -2900, 3000, 1); P.Crate(6, -3000, -3000, 0); P.Heap(1, -2500, 900, Orange, Grise); P.Heap(2, 2850, 1700, Bleue, Bleue); P.Lieu("bout_du_monde", "Au bord du vide", -1600, 200);
		P.Foes(1, 1950, 300, 3, 1, 0, 0); P.Foes(3, -2200, 2300, 0, 0, 0, 4);
	}

	/** Le bord de la carte, autour de chaque quartier là où il n'a pas de voisin : bas du côté de la caméra, des rochers sur les côtés, des buttes au fond. */
	inline void Rim(FPlanner& P)
	{
		P.Ox = P.Oy = 0;
		static const char* const Lows[] = { "western_foin", "western_tonneau", "western_caisses", "desert_rocher_2", "desert_cactus_3", "western_bagages" };
		for (int q = 0; q < Quarters; ++q)
		{
			const FRect B = P.M.Quarters[q].Box;
			const bool bWild = q == Desert || q == Camp || q >= Ravine;
			const float Cx = (B.X0 + B.X1) / 2, Cy = (B.Y0 + B.Y1) / 2, E = Side / 2 + Thick;
			P.Q = q;
			for (int s = 0; s < 4; ++s)
			{
				const FPt N = s == 0 ? FPt{ -1, 0 } : s == 1 ? FPt{ 1, 0 } : s == 2 ? FPt{ 0, -1 } : FPt{ 0, 1 }; // vers dehors
				if (Within(P.M, Cx + N.X * Side, Cy + N.Y * Side)) continue;
				auto To = [&](float T, float Off) { return FPt{ Cx + N.X * (Side / 2 + Off) + (N.X != 0 ? 0 : T), Cy + N.Y * (Side / 2 + Off) + (N.X != 0 ? T : 0) }; };
				P.Wall(To(-E, Thick), To(E, Thick), s == 0 ? 40.f : 260.f);
				for (float T = -Side / 2 + 200; T < Side / 2; T += 430)
				{
					const FPt A = To(T + P.R(-90, 90), s == 0 ? P.R(40, 190) : P.R(60, 200));
					if (std::hypot(A.X - Trail.X, A.Y - Trail.Y - 500) < 800) continue; // la route du village passe là
					if (P.RiverGap(A.X, A.Y) < 150) continue;
					if (s == 0) P.Put(bWild ? Lows[P.I(3, 4)] : Lows[P.I(0, 5)], A.X, A.Y, P.R(0, 360), 0.9f);
					else P.Put(s == 1 || P.I(0, 2) ? "desert_rocher_3" : "desert_cactus_2", A.X, A.Y, P.R(0, 360), s == 1 ? P.R(1.6f, 2.4f) : P.R(1.3f, 2.2f), -30);
				}
				if (s == 1) for (float T = -Side / 2 + 500; T < Side / 2; T += 1150)
				{
					const float Big = P.R(0.6f, 0.85f);
					const FPt A = To(T, 900.f * Big + 200);
					if (Out(P.M, A.X, A.Y) > 850.f * Big && P.RiverGap(A.X, A.Y) > 900.f * Big) P.Put(P.I(0, 1) ? "desert_butte_1" : "desert_butte_3", A.X, A.Y, P.R(0, 360), Big, -80);
				}
			}
		}
	}

	/** La quête du sage caché : la rencontre, la tête de pierre, les trois socles et les six moitiés (ArcSageQueteCore.h). Numéro 60 du ravin : la bouche. */
	inline void Hidden(FPlanner& P)
	{
		ArcMap::FSage S{};
		const auto Put = [&](EQuarter Q, float X, float Y) { P.Begin(Q); return FPt{ X + P.Ox, Y + P.Oy }; };
		S.Meet = Put(Desert, 1000, -2950); P.Errant(ArcSageQuete::InDesert, 1000, -2950); // à 12 m des squelettes de l'éolienne, entre deux cactus
		P.Solid("desert_cactus_1", 1130, -3190, 40, 55, 340); P.Solid("desert_cactus_2", 1170, -2720, 200, 55, 400, 0.9f);
		// chaque socle a son lieu juste devant : secret, la carte n'en dit rien avant qu'on y soit
		const auto Stand = [&](int k, EQuarter Q, float X, float Y, const char* Id, const char* Name)
		{
			S.Stands[k] = Put(Q, X, Y); P.Post(X, Y, ArcSageQuete::StandR, 105); P.Lieu(Id, Name, X - 280, Y); P.Secret(Id);
		};
		Stand(0, Church, 1740, 2440, "sage_socle_oreille", "Un socle, au cimetière"); Stand(1, Stables, 2500, -1300, "sage_socle_oeil", "Un socle, près de l'écurie"); Stand(2, Desert, -1700, 300, "sage_socle_bouche", "Un socle, sous la carcasse");
		const auto Half = [&](int k, int i, EQuarter Q, float X, float Y, const char* Id) { S.Halves[k][i] = Put(Q, X, Y); P.Lieu(Id, "Un morceau de pierre", X, Y); };
		Half(0, 0, Church, 2000, -300, "sage_morceau_1"); Half(0, 1, Church, 2100, -2400, "sage_morceau_2");
		Half(1, 0, Stables, 2540, 1130, "sage_morceau_3"); Half(1, 1, LowStreet, 3100, -900, "sage_morceau_4");
		Half(2, 0, Desert, 2700, -1500, "sage_morceau_5"); Half(2, 1, Ravine, -800, 1900, "sage_morceau_6");
		// sa maison : la bouche reste murée tant que les trois morceaux ne sont pas posés
		P.Begin(Ravine);
		S.House = P.House("sage_tete", Skull, 1420, 2700, 180, 60, ArcSageQuete::Lay);
		P.Secret("sage_tete"); P.Icone("sage_tete", "sage"); P.Lieu("sage_seuil", "La tête de pierre", 1000, 2700);
		S.Home = Put(Ravine, 1130, 2990); P.Errant(ArcSageQuete::AtHome, 1130, 2990);
		P.M.Sages.push_back(S);
	}

	/** Remplir : ce qui traîne contre les bâtiments, puis dans les vides, jamais dans la rue ni en travers d'une porte. */
	inline void Fill(FPlanner& P)
	{
		constexpr float Walk = 170.f; // entre deux obstacles, un ogre passe
		struct FBit { const char* Name; float Rad, High; };
		static const FBit Town[] = { { "western_tonneau", 48, 95 }, { "western_caisses", 78, 95 }, { "western_foin", 95, 100 }, { "western_bagages", 85, 95 }, { "western_abreuvoir", 115, 70 }, { "western_attache", 105, 90 }, { "desert_cactus_3", 62, 100 }, { "western_linge", 150, 180 }, { "desert_rocher_2", 85, 70 }, { "western_panneau", 30, 160 } };
		static const FBit Wildness[] = { { "desert_cactus_1", 55, 340 }, { "desert_cactus_2", 55, 400 }, { "desert_cactus_3", 62, 100 }, { "desert_rocher_2", 85, 70 }, { "desert_rocher_3", 120, 110 }, { "arbre_mort", 40, 300 }, { "desert_crane_vache", 60, 70 } };
		// on doit pouvoir faire le tour d'un reste de pâte
		const auto Heaped = [&](float X, float Y, float Rad) { for (const ArcMap::FClay& C : P.M.Clays) if (std::hypot(C.P.X - X, C.P.Y - Y) < Rad + 170.f) return true; for (const ArcPate::FResteSpot& C : ArcPate::Restes) if (std::hypot(C.X - X, C.Y - Y) < Rad + 170.f) return true; return false; };
		// contre les murs : à droite et à gauche de chaque façade, puis le long des côtés
		for (size_t h = 0; h < P.M.Houses.size(); ++h)
		{
			const FHouse H = P.M.Houses[h];
			if (!std::strcmp(H.Front, Of[Cave].Front) || !std::strcmp(H.Front, Of[Skull].Front)) continue; // rien contre la roche : elle déborde
			P.Q = H.Quarter; P.Ox = P.Oy = 0;
			for (int k = 0; k < 9; ++k)
			{
				const int s = k & 1 ? 1 : -1;
				const FBit& B = Town[k < 3 ? P.I(0, 1) : P.I(0, 3)];
				const float Out = B.Rad + 14.f;
				const FPt A = k < 4 ? At(H, s * (H.Wide / 2 - P.R(40, 150)), -Out - P.R(0, 20)) : At(H, s * (H.Wide / 2 + Out), P.R(80, H.Deep - 60));
				// collé au mur : on ne regarde que les autres obstacles
				bool bOk = !P.Close(A.X, A.Y, 250) && P.RiverGap(A.X, A.Y) > B.Rad + 60 && P.StreetGap(A.X, A.Y) > B.Rad - 60 && !Heaped(A.X, A.Y, B.Rad);
				for (const ArcMap::FPost& O : P.M.Posts) { const float D = std::hypot(O.X - A.X, O.Y - A.Y) - O.R - B.Rad; bOk &= D > Walk; }
				for (const FHouse& O : P.M.Houses) { bOk &= (&O == &P.M.Houses[h]) || Gap(O, A.X, A.Y) > B.Rad + Walk; const FPt Door = At(O, O.DoorU, -170); bOk &= std::hypot(Door.X - A.X, Door.Y - A.Y) > B.Rad + 210; }
				for (const ArcMap::FWall& W : P.M.Inner) if (W.House != int(h)) bOk &= SegDist(A, W.A, W.B) > W.T + B.Rad + Walk;
				for (const ArcMap::FStash& O : P.M.Stashes) bOk &= std::hypot(O.P.X - A.X, O.P.Y - A.Y) > B.Rad + 230;
				for (const ArcMap::FFolk& O : P.M.Folks) bOk &= std::hypot(O.P.X - A.X, O.P.Y - A.Y) > B.Rad + 230;
				for (const ArcMap::FCamp& O : P.M.Camps) bOk &= std::hypot(O.P.X - A.X, O.P.Y - A.Y) > B.Rad + 330 || Gap(H, O.P.X, O.P.Y) <= 0;
				if (bOk) P.Solid(B.Name, A.X, A.Y, H.Yaw + 90.f * P.I(0, 3) + P.R(-12, 12), B.Rad, B.High);
			}
		}
		for (int q = 0; q < Quarters; ++q)
		{
			const bool bTown = q != Desert && q != Camp && q < Ravine;
			P.Begin(EQuarter(q));
			auto Kept = [&](float X, float Y) { return q == Ravine && std::hypot(X - 950, Y - 900) < 520; }; // la place du tas et l'entrée du pont
			// de vrais obstacles
			for (int k = 0, Left = bTown ? 14 : 20; k < 1400 && Left > 0; ++k)
			{
				const float X = P.R(-3400, 3400), Y = P.R(-3400, 3400);
				const FBit& B = bTown && P.I(0, 9) < 7 ? Town[P.I(0, 9)] : Wildness[P.I(0, 6)];
				const float In = q == Place && std::hypot(X, Y) > 900 && std::hypot(X, Y) < 1900 ? -420.f : B.Rad + 30; // le tour de la place est encombré
				if (P.StreetGap(X + P.Ox, Y + P.Oy) < (B.High > 250 ? 420.f : In) || Kept(X, Y) || Heaped(X + P.Ox, Y + P.Oy, B.Rad) || !P.Clear(X, Y, B.Rad, Walk)) continue;
				P.Solid(B.Name, X, Y, P.R(0, 360), B.Rad, B.High, P.R(0.9f, 1.05f));
				--Left;
			}
			// et ce qu'on enjambe : des touffes d'herbe sèche par petits groupes, des cailloux, un virevoltant
			for (int k = 0, Left = bTown ? 45 : 55; k < 1500 && Left > 0; ++k)
			{
				const float X = P.R(-3400, 3400), Y = P.R(-3400, 3400);
				const int Many = P.I(1, 4), Kind = P.I(0, 11) / 2 - (P.I(0, 2) ? 0 : 1);
				// dans la rue, seulement des cailloux ; l'herbe reste sur ses bords
				if ((Kind < 4 && P.StreetGap(X + P.Ox, Y + P.Oy) < -40) || !P.Clear(X, Y, 20, 0)) continue;
				for (int i = 0; i < Many; ++i)
				{
					const float Px = X + (i ? P.R(-160, 160) : 0), Py = Y + (i ? P.R(-160, 160) : 0);
					if (i && !P.Clear(Px, Py, 10, 0)) continue;
					const bool bBall = Kind == 5 && !i && !P.I(0, 2);
					P.Put(Kind < 4 ? "western_herbe" : bBall ? "desert_virevoltant" : "desert_rocher_1", Px, Py, P.R(0, 360), P.R(0.7f, 1.3f));
				}
				--Left;
			}
		}
	}

	/** Le désert autour, le ciel et les buttes au loin : toujours là. */
	inline void Land(FPlanner& P)
	{
		auto Always = [&](const char* Name, float X, float Y, float Z, float Yaw, float Big, float High) { P.M.Items.push_back({ Name, X, Y, Z, Yaw, Big, Big, High, ETint::Blanc, ArcMap::Always }); };
		Always("western_desert", 0, 0, -400, 90, 1.6f, 0.3f);
		Always("desert_ciel", 0, 0, ArcMap::SkyFoot, 90, ArcMap::SkyWide, ArcMap::SkyTall); // plus loin que le coin le plus éloigné
		static const char* const Buttes[] = { "desert_butte_1", "desert_butte_2", "desert_butte_3" };
		for (int k = 0; k < 7; ++k)
		{
			const float A = (k - 3) * 0.36f + P.R(-0.09f, 0.09f), D = P.R(25000, 28000), Big = P.R(2.2f, 3.6f);
			Always(Buttes[P.I(0, 2)], std::cos(A) * D, std::sin(A) * D, -300, P.R(0, 360), Big, Big);
		}
	}

	inline void Plan(FPlanner& P)
	{
		using namespace ArcMap;
		FMap& M = P.M;
		M.Kind = EKind::Ouest;
		M.Hx = M.Hy = Far + 1.f; // la vraie limite, ce sont les quartiers (ArcOuest::Within)
		 M.Cut = 0;
		for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j) M.Cells[i][j] = ECell::Vide; // At se sert de Ground : la carte dépasse cette grille
		M.Quarters.resize(ArcOuest::Quarters);
		P.Quarter(Place, 0, 0, { -700, 250 }, 8);
		P.Quarter(Desert, 1, 0, { 4500, 300 }, 0);
		P.Quarter(Camp, 1, -1, { 6550, -9250 }, 2);
		P.Quarter(Stables, 0, -1, { -100, -6300 }, 6);
		P.Quarter(Church, 0, 1, { -250, 7050 }, 6);
		P.Quarter(Suburb, -1, -1, { -6700, -5800 }, 6);
		P.Quarter(LowStreet, -1, 0, { -9300, 0 }, 8);
		P.Quarter(Stores, -1, 1, { -6700, 6200 }, 5);
		P.Quarter(Ravine, 1, 1, { 4700, 6200 }, 0);
		P.Quarter(Quarry, 1, -2, { 6800, -11600 }, 3);
		P.Quarter(River, 2, 2, { 11900, 12000 }, 2);
		P.Quarter(Ranch, 1, 2, { 9700, 12200 }, 0);
		P.Quarter(Heights, 2, 1, { 11200, 9200 }, 0);
		P.Stream({ { 18300, 11900 }, { 16400, 12300 }, { 15200, 13500 }, { 13700, 13700 }, { 12500, 14600 }, { 11100, 14400 }, { 9900, 15400 }, { 9100, 15300 }, { 8500, 16500 }, { 8800, 18300 } }, 210);
		Roads(P); Trails(P); Hills(P);
		Square(P); Barns(P); Hallows(P); Homes(P); Low(P); Sheds(P); Wild(P); Wagons(P); Canyon(P); DigSite(P); HighLands(P); Creek(P); Farm(P); Hidden(P); Rim(P); P.S += 5; Fill(P); // un tirage où rien ne coince (Outils/ApercuOuest, VerifPate)
		Land(P);
		// les caves des trois grands bâtiments : dans les coins vides de la carte, où l'on ne va que par leur trappe
		P.Under("cave_saloon", "La cave du saloon", "saloon", 50, 548, 660, -16300, -16300, ArcInterieurs::SaloonCellar);
		P.Under("cave_banque", "La cave de la banque", "banque", 53, -120, 655, -16300, 16300, ArcInterieurs::BankCellar);
		P.Under("cave_hotel", "La cave de l'hôtel", "hotel", 56, -420, 655, 16300, -16300, ArcInterieurs::HotelCellar);
		P.Ox = P.Oy = 0;
		for (const ArcPate::FResteSpot& R : ArcPate::Restes) for (int q = 0; q < ArcOuest::Quarters; ++q) if (!std::strcmp(ArcOuest::Ids[q], R.Quarter)) M.Clays.push_back({ R.Id, q, { R.X, R.Y }, R.bBig, R.Num, { R.Balls[0], R.Balls[1], R.Balls[2] } });
		P.Bake();
		for (FPassage& K : M.Passages) if (K.Kind == EPassage::Pont) K.Z = (M.ReliefAt(K.A.X, K.A.Y) + M.ReliefAt(K.B.X, K.B.Y)) / 2;
		for (FRect& B : M.Box) B = { -Far, Far, -Far, Far, 0 };
		const FPt In = M.Quarters[Place].In;
		for (FPt& K : M.Enter) K = In;
		for (FPt& K : M.Prize) K = In;
		for (FGate& G : M.Gates) { G.P = G.Front = In; G.Yaw = 180; G.Z = Base; }
		M.Hero = M.Loot = M.Chest = M.Stairs = M.Exit = M.Boss = M.Pool = In;
		P.Sort();
	}
}
