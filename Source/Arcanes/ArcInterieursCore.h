// L'intérieur des bâtiments de la grande carte, sans aucune dépendance à Unreal. Un intérieur = une fonction qui reçoit un FInside (ArcOuestCore.h)
// et y pose des meubles, dans un repère à lui : la même fonction marche pour tous les bâtiments, où qu'ils soient et de quelque côté qu'ils regardent.
//
//   mur du fond            D = Deep
//   +-----------------+
//   |                 |    U : à droite quand on entre, de -W à W
//   |                 |    Turn : 0, l'objet regarde la porte ; 180, le fond ; -90, la droite ; 90, la gauche
//   +-----   porte ---+    D = 0, la porte est à U = H().DoorU
//
// Règles : laisser libre le milieu et deux mètres derrière la porte ; un passage fait au moins 1,60 m ; rien de haut contre un mur du côté de la
// caméra (Against s'en charge). Tout modèle d'Art/decor convient. Pour voir : Outils/ApercuOuest/vue.py, héros dans le bâtiment.
// Pas inclus directement : ArcOuestCore.h le fait.
#pragma once

namespace ArcInterieurs
{
	using namespace ArcOuest;

	inline void SaloonIn(FInside& I)
	{
		I.Nook = { -430, 520 };
		// le comptoir au fond, le barman derrière ; un piano, des tables
		for (int k = -1; k <= 1; ++k) { I.Put("western_comptoir", k * 262.f, I.Deep - 210); I.Against(WallBack, k * 318.f, "western_etagere", 320, 0, 300); }
		I.Bar(-390, I.Deep - 210, 390, I.Deep - 210, 44, 105); I.Bar(-440, I.Deep - 30, 440, I.Deep - 30, 24, 260);
		for (int k = -2; k <= 2; ++k) I.Put("western_tabouret", k * 150.f + 20.f * (k & 1), I.Deep - 295, k * 25.f);
		I.Against(WallLeft, 330, "western_piano", 170, 126, 118);
		I.Folk("pianiste", "citoyen_pianiste", 131 - I.W, 330, 90, ArcMap::EHabit::Piano); // sur le tabouret du piano, face au mur
		I.Solid("western_table_1", 420, 330, 20, 108, 80); I.Solid("western_table_2", -190, 330, 70, 108, 80);
		I.Against(WallRight, 160, "western_ratelier", 222, 24, 200); I.Against(WallRight, 560, "western_applique", 0, 0, 0, 210); I.Against(WallLeft, 560, "western_applique", 0, 0, 0, 210);
	}
	/** Le fond, à gauche, est laissé à la cellule (FInside::Jail, large de 6,4 m) : sans elle, il est vide. */
	inline void SheriffIn(FInside& I)
	{
		// le bureau sur son tapis, l'armoire aux fusils et les clés à côté de la cellule, le chien qui dort près du poêle
		const float W = I.W, D = I.Deep;
		I.Put("western_tapis_vert", W - 185, D * 0.38f, 90, 0.9f);
		I.Put("western_bureau", W - 170, D * 0.38f, 65); I.Post(W - 170, D * 0.38f, 88, 80);
		I.Against(WallBack, W - 140, "western_armoire_fusils", 210, 60, 255);
		I.Against(WallRight, D * 0.7f, "western_cles", 0, 0, 0, 130); I.Against(WallRight, D * 0.38f, "western_carte", 0, 0, 0, 130);
		I.Against(WallLeft, D * 0.39f, "western_avis", 0, 0, 0, 110, 0.9f);
		I.Solid("western_poele", 80 - W, 90, 0, 45, 95); I.Put("western_chien", 185 - W, 95, 20, 0.9f); I.Post(185 - W, 95, 42, 45);
		I.Solid("western_tonneau", W - 60, 85, 20, 45, 95);
		if (W < 555) return;
		// la grande salle : un banc pour attendre, du café, une étoile au mur
		I.Against(WallLeft, D * 0.62f, "western_banc", 190, 55, 90); I.Against(WallBack, W - 330, "western_cafetiere", 110, 60, 126);
		I.Against(WallBack, W - 430, "western_classeur", 80, 50, 130); I.Against(WallBack, W - 500, "western_classeur", 80, 50, 130);
		I.Solid("western_portemanteau", I.H().DoorU + 230, 75, 180, 40, 125); I.Against(WallRight, D * 0.85f, "western_applique", 0, 0, 0, 210);
	}
	inline void BankIn(FInside& I)
	{
		// le guichet coupe la salle, ouvert à droite ; derrière, le coffre et les sacs
		const float W = I.W, D = I.Deep, At = D - 320;
		const int N = int((W * 2 - 340) / 314);
		for (int k = 0; k < N; ++k) I.Put("western_guichet", 158.f - W + 314.f * k, At);
		I.Bar(24 - W, At, 314.f * N - W - 40, At, 40, 200);
		I.Solid("train_coffre_fort", 195 - W, D - 110, 0, 95, 118); I.Put("western_or", 335 - W, D - 80, 20); I.Put("western_or", 435 - W, D - 90, -30, 0.8f);
		I.Against(WallBack, W - 360, "western_etagere", 320, 40, 260); I.Against(WallLeft, 200, "western_avis", 0, 0, 0, 120, 0.8f);
		I.Against(WallRight, 180, "train_banquette", 120, 70, 90); I.Against(WallRight, At + 20, "western_applique", 0, 0, 0, 210);
		if (W < 555) return;
		// la grande salle : un tapis, un pupitre où remplir ses papiers
		I.Put("western_tapis_rouge", 40, D * 0.33f, 0); I.Solid("western_pupitre", 118 - W, D * 0.36f, -90, 78, 120);
	}
	inline void ShopIn(FInside& I)
	{
		I.Nook = { 30, 330 };
		I.Against(WallBack, -190, "western_rayon", 580, 80, 270); I.Against(WallLeft, 330, "western_rayon", 580, 80, 270);
		I.Put("western_comptoir", 250, I.Deep - 230, 90); I.Bar(250, I.Deep - 320, 250, I.Deep - 140, 44, 105);
		I.Solid("western_tonneau", 420, 120, 0, 45, 95); I.Solid("western_tonneau", 430, 225, 40, 45, 95); I.Solid("western_caisses", 400, 360, 90, 75, 95);
		I.Against(WallRight, 560, "western_applique", 0, 0, 0, 210);
	}
	inline void HotelIn(FInside& I)
	{
		I.Nook = { 60, I.Deep - 190 };
		// la réception à gauche, un salon à droite
		I.Put("western_comptoir", -330, 420, -90); I.Bar(-330, 330, -330, 510, 44, 105); I.Against(WallLeft, 420, "western_etagere", 320, 40, 260);
		I.Against(WallBack, -180, "bibliotheque", 180, 50, 220); I.Against(WallBack, 120, "horloge", 90, 50, 230);
		I.Solid("western_table_1", 330, 520, 0, 108, 80); I.Solid("fauteuil", 430, 250, 60, 60, 110);
		I.Solid("western_bagages", -430, 120, -60, 80, 95); I.Put("tapis", 60, 400, 0); I.Against(WallRight, 700, "western_applique", 0, 0, 0, 210); I.Solid("western_poele", 470, I.Deep - 90, 0, 45, 95);
	}
	inline void HomeIn(FInside& I)
	{
		const float W = I.W, D = I.Deep; I.Nook = { W - 250, D - 130 };
		I.Solid("western_table_2", 231 - W, D * 0.59f, 30, 108, 80); I.Solid("western_poele", W - 81, D - 90, 0, 45, 95);
		I.Against(WallBack, 211 - W, "western_etagere", 320, 40, 260); I.Against(WallLeft, 160, "western_bagages", 170, 80, 95);
		I.Put("tapis", 60, D * 0.44f, 0, 0.8f); I.Against(WallRight, D * 0.56f, "western_applique", 0, 0, 0, 210); I.Solid("western_tonneau", W - 71, D * 0.64f, 0, 45, 95);
		if (W < 450) return;
		I.Put("western_tapis_rond", 231 - W, D * 0.59f, 0); I.Against(WallBack, 20, "western_trophee", 0, 0, 0, 170); I.Against(WallRight, D * 0.28f, "western_banc", 190, 55, 90);
	}
	inline void BarberIn(FInside& I)
	{
		I.Nook = { -190, 330 };
		I.Solid("fauteuil", 90, 360, 0, 62, 110); I.Against(WallBack, 60, "western_etagere", 320, 40, 260);
		I.Against(WallRight, 430, "train_banquette", 120, 70, 90); I.Against(WallLeft, 450, "western_applique", 0, 0, 0, 210); I.Solid("western_tonneau", -270, I.Deep - 90, 0, 45, 95);
	}
	inline void BarnIn(FInside& I)
	{
		I.Nook = { 30, I.Deep - 230 };
		// du foin partout, l'abreuvoir au fond
		I.Solid("western_foin", -400, I.Deep - 130, 20, 100, 100); I.Solid("western_foin", -210, I.Deep - 110, 70, 100, 100); I.Solid("western_foin", 400, I.Deep - 130, -20, 100, 100);
		I.Solid("western_abreuvoir", 130, I.Deep - 90, 0, 90, 70); I.Solid("western_caisses", 430, 380, 90, 75, 95); I.Solid("western_tonneau", 460, 150, 0, 45, 95);
		I.Put("western_foin", -400, 420, 110, 0.8f); I.Post(-400, 420, 85, 90); I.Put("western_attache", 0, 560, 0); I.Bar(-100, 560, 100, 560, 14, 90);
		I.Against(WallLeft, 200, "western_applique", 0, 0, 0, 210);
	}
	inline void CoffinsIn(FInside& I)
	{
		I.Nook = { 330, 560 };
		const float W = I.W, D = I.Deep;
		const int N = int((W * 2 - 80) / 200);
		for (int k = 0; k < N; ++k) I.Against(WallBack, (k - (N - 1) / 2.f) * 220.f * std::min(1.f, (W * 2 - 100) / (220.f * N)), k == 2 ? "western_cercueil_ouvert" : "western_cercueil", 90, 58, 200);
		I.Put("western_treteaux", 258 - W, D * 0.5f, 90); for (int s = -1; s <= 1; s += 2) I.Post(258 - W, D * 0.5f + s * 55.f, 52, 85);
		I.Against(WallRight, D * 0.48f, "western_couronne", 0, 0, 0, 130); I.Against(WallLeft, 150, "western_applique", 0, 0, 0, 210); I.Solid("bougies", W - 108, D - 170, 0, 40, 60);
		if (W < 555) return;
		I.Put("western_tapis_violet", 60, D * 0.42f, 0);
		for (int s = -1; s <= 1; s += 2) I.Solid("western_candelabre", 258 - W, D * 0.5f + s * 175.f, 0, 34, 150);
		I.Against(WallRight, 170, "western_banc", 190, 55, 90);
	}
	inline void ChapelIn(FInside& I)
	{
		I.Nook = { -250, 700 };
		// des bancs de chaque côté de l'allée
		for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 2; ++k) { I.Put("train_banquette", s * 235.f, 330.f + 200.f * k, 180); I.Post(s * 235.f, 330.f + 200.f * k, 62, 90); }
		I.Put("western_bureau", 0, I.Deep - 150); I.Post(0, I.Deep - 150, 90, 80); I.Solid("bougies", -260, I.Deep - 90, 0, 40, 60); I.Solid("bougies", 260, I.Deep - 90, 0, 40, 60);
		I.Against(WallBack, 0, "western_couronne", 0, 0, 0, 190); I.Put("tapis", 0, 330, 90);
		// le prêtre derrière son bureau ; les fidèles viennent s'asseoir sur les bancs, tournés vers lui
		I.Folk("pretre", "citoyen_pretre", 0, I.Deep - 75, 0, ArcMap::EHabit::Preche);
		for (int k = 0; k < 2; ++k) for (int s = -1; s <= 1; s += 2) I.Place(ArcMap::EPlace::Priere, s * 235.f, 330.f + 200.f * k, 180, s * 120.f, 330.f + 200.f * k, 40);
	}

	// ----- Les caves (FPlanner::Under). L'échelle est à la même place que la trappe d'en haut : la laisser libre -----
	/** Sous le saloon : la réserve du patron, et ce qu'il ne montre à personne. */
	inline void SaloonCellar(FInside& I)
	{
		const float W = I.W, D = I.Deep;
		for (int k = 0; k < 3; ++k) I.Against(WallBack, -310 + 250.f * k, "western_tonneaux_bar", 208, 110, 180);
		I.Solid("western_caisses", 110 - W, D - 110, 20, 75, 95); I.Solid("western_tonneau", W - 80, D * 0.42f, 0, 45, 95); I.Solid("western_tonneau", W - 85, D * 0.27f, 50, 45, 95);
		I.Put("western_tapis_rond", 120, D * 0.44f, 0); I.Solid("western_table_1", 120, D * 0.44f, 25, 108, 80); I.Against(WallLeft, D * 0.35f, "western_presentoir", 205, 62, 160);
		I.Solid("western_caisses", 100 - W, 110, 80, 75, 95); I.Against(WallLeft, D * 0.62f, "western_applique", 0, 0, 0, 200); I.Against(WallRight, D * 0.56f, "western_applique", 0, 0, 0, 200);
		I.Clay(30, -330, D * 0.62f, ArcPate::Bleue, ArcPate::Orange, ArcPate::Jaune); I.Crate(51, -160, 170, 1); I.Crate(52, 330, 150, 0);
	}
	/** Sous la banque : le vrai coffre, que les bandits n'ont pas trouvé. */
	inline void BankCellar(FInside& I)
	{
		const float W = I.W, D = I.Deep;
		for (int k = 0; k < 2; ++k) I.Solid("train_coffre_fort", W - 130 - 215.f * k, D - 110, 0, 95, 118);
		I.Put("western_or", W - 120, D - 260, 20); I.Put("western_or", W - 235, D - 250, -30, 0.8f); I.Put("western_or", W - 90, D - 370, 70, 0.7f);
		I.Against(WallLeft, D * 0.4f, "western_classeur", 80, 60, 125); I.Against(WallLeft, D * 0.4f + 92, "western_classeur", 80, 60, 125); I.Against(WallLeft, D * 0.4f - 92, "western_classeur", 80, 60, 125);
		I.Solid("western_table_2", 60, D * 0.42f, 40, 108, 80); I.Solid("western_papiers", 95 - W, 110, 40, 45, 60); I.Solid("western_caisses", W - 110, 130, 90, 75, 95);
		I.Against(WallBack, -W + 180, "western_etagere", 320, 40, 260); I.Against(WallRight, D * 0.55f, "western_applique", 0, 0, 0, 200); I.Against(WallLeft, D * 0.72f, "western_applique", 0, 0, 0, 200);
		I.Clay(31, W - 330, D - 270, ArcPate::Jaune, ArcPate::Jaune, ArcPate::Grise); I.Crate(54, 320, 170, 2); I.Crate(55, -230, 150, 0);
	}
	/** Sous l'hôtel : les valises jamais réclamées, et quelqu'un y a dormi. */
	inline void HotelCellar(FInside& I)
	{
		const float W = I.W, D = I.Deep;
		I.Put("distillerie_paillasse", W - 150, D - 130, 0); I.Bar(W - 200, D - 90, W - 100, D - 90, 55, 60); I.Solid("bougies", W - 270, D - 90, 0, 40, 60);
		I.Solid("western_bagages", 110 - W, 130, -60, 80, 95); I.Solid("western_bagages", 280 - W, 110, 10, 80, 95); I.Against(WallLeft, D * 0.42f, "western_bagages", 170, 80, 95);
		I.Against(WallBack, 0, "western_etagere", 320, 40, 260); I.Put("western_tapis_violet", 120, D * 0.5f, 0); I.Solid("western_table_1", 40, D * 0.45f, 15, 108, 80); I.Solid("western_poele", W - 80, D * 0.45f, 90, 45, 95);
		I.Against(WallRight, D * 0.65f, "western_applique", 0, 0, 0, 200); I.Against(WallLeft, D * 0.66f, "western_applique", 0, 0, 0, 200);
		I.Clay(32, W - 140, 170, ArcPate::Orange, ArcPate::Bleue, ArcPate::Grise); I.Crate(57, -20, 130, 3); I.Crate(58, 190, 140, 2);
	}

	// ----- D'autres maisons -----
	/** Une chambre : la paillasse derrière une cloison, l'horloge, les valises jamais défaites. */
	inline void BedroomIn(FInside& I)
	{
		const float W = I.W, D = I.Deep; I.Nook = { W - 130, D - 150 };
		I.Put("distillerie_paillasse", 150 - W, D - 150, 0); I.Bar(100 - W, D - 100, 215 - W, D - 100, 55, 60);
		I.Put("western_cloison", 285 - W, D - 130, 90); I.Bar(285 - W, D - 220, 285 - W, D - 40, 12, 175);
		I.Against(WallBack, 20, "western_horloge", 98, 72, 283); I.Put("western_tapis_rond", 20, D * 0.45f, 0);
		I.Against(WallLeft, D * 0.42f, "western_classeur", 80, 60, 125); I.Against(WallLeft, 170, "western_bagages", 170, 80, 95);
		I.Solid("western_table_1", W - 160, D * 0.42f, 40, 108, 80); I.Against(WallRight, D * 0.68f, "western_applique", 0, 0, 0, 210); I.Solid("western_cactus_pot", W - 70, 90, 30, 45, 120);
	}
	/** Chez quelqu'un qui lit : des livres jusqu'au plafond, un bureau, un fauteuil près du poêle. */
	inline void StudyIn(FInside& I)
	{
		const float W = I.W, D = I.Deep; I.Nook = { W - 140, D - 210 };
		for (int k = 0; k < 3; ++k) I.Against(WallBack, 130 - W + 195.f * k, "bibliotheque", 190, 60, 245);
		I.Put("western_tapis_rouge", 0, D * 0.46f, 0); I.Put("western_bureau", 170 - W, D * 0.52f, -70); I.Post(170 - W, D * 0.52f, 88, 80);
		I.Solid("fauteuil", W - 120, D * 0.38f, 50, 60, 110); I.Solid("western_poele", W - 80, D * 0.6f, 90, 45, 95);
		I.Against(WallLeft, 150, "western_carte", 0, 0, 0, 130, 0.8f); I.Against(WallRight, D * 0.25f, "western_applique", 0, 0, 0, 210); I.Solid("western_papiers", 95 - W, 170, 40, 45, 60);
	}
	/** Chez un bricoleur : l'établi au milieu, des outils, une échelle. */
	inline void WorkshopIn(FInside& I)
	{
		const float W = I.W, D = I.Deep; I.Nook = { W - 140, D - 170 };
		I.Solid("western_etabli", 0, D * 0.55f, 0, 105, 100); I.Against(WallBack, 150 - W, "western_ratelier", 222, 24, 200); I.Against(WallBack, 90, "western_echelle", 70, 74, 281);
		I.Solid("western_caisses", 100 - W, D * 0.52f, 90, 75, 95); I.Solid("western_tonneau", 80 - W, D * 0.34f, 0, 45, 95); I.Solid("western_sacs_grain", W - 95, D * 0.36f, 90, 72, 70);
		I.Against(WallRight, D * 0.55f, "western_applique", 0, 0, 0, 210); I.Against(WallLeft, D * 0.7f, "western_cles", 0, 0, 0, 130);
	}

	// ----- D'autres commerces -----
	/** Le tailleur : des mannequins, des rouleaux de tissu, le comptoir au fond. */
	inline void TailorIn(FInside& I)
	{
		const float W = I.W, D = I.Deep; I.Nook = { W - 150, D * 0.45f };
		I.Against(WallBack, 180 - W, "western_presentoir", 205, 62, 160); I.Put("western_comptoir", 60, D - 170); I.Bar(-70, D - 170, 190, D - 170, 44, 105);
		for (int k = 0; k < 3; ++k) I.Solid("western_mannequin", 110 - W + 12.f * k, 150 + 150.f * k, -60.f - 15.f * k, 52, 200);
		I.Solid("western_tissus", -90, D * 0.45f, 20, 95, 110); I.Put("western_tapis_violet", 40, D * 0.4f, 0); I.Against(WallRight, 170, "western_rayon", 290, 80, 270, 0, 0.5f);
		I.Against(WallRight, D * 0.75f, "western_applique", 0, 0, 0, 210); I.Solid("western_portemanteau", W - 80, D - 90, 0, 45, 200);
	}
	/** L'armurier : tout est sous clé, sauf ce qu'on vient y chercher. */
	inline void GunsIn(FInside& I)
	{
		const float W = I.W, D = I.Deep; I.Nook = { 40, D * 0.42f };
		I.Against(WallBack, 130 - W, "western_armoire_fusils", 210, 60, 255); I.Against(WallBack, 360 - W, "western_armoire_fusils", 210, 60, 255); I.Against(WallBack, W - 170, "western_ratelier", 222, 24, 200);
		for (int k = 0; k < 2; ++k) I.Put("western_comptoir", 155 - W + 262.f * k, D - 210);
		I.Bar(60 - W, D - 210, 500 - W, D - 210, 44, 105);
		I.Solid("western_etabli", W - 130, D * 0.4f, 70, 100, 100); I.Solid("western_caisses", 90 - W, 200, 0, 75, 95); I.Against(WallLeft, 380, "western_avis", 0, 0, 0, 120, 0.8f); I.Against(WallRight, D * 0.75f, "western_applique", 0, 0, 0, 210);
	}
	/** La salle de jeu : un billard, une roulette, un petit bar. */
	inline void GamesIn(FInside& I)
	{
		const float W = I.W, D = I.Deep; I.Nook = { W - 130, D - 160 };
		I.Put("western_billard", 170 - W, D * 0.45f, 90); I.Bar(170 - W, D * 0.45f - 60, 170 - W, D * 0.45f + 60, 78, 92);
		I.Put("western_roulette", 210, D * 0.45f, 0); I.Bar(150, D * 0.45f, 270, D * 0.45f, 63, 100);
		I.Against(WallBack, 110 - W, "western_tonneaux_bar", 208, 110, 180); I.Against(WallBack, 60, "western_etagere", 320, 40, 260); I.Put("western_comptoir", 60, D - 190); I.Bar(-70, D - 190, 190, D - 190, 44, 105);
		for (int k = 0; k < 2; ++k) I.Put("western_tabouret", 10 + 110.f * k, D - 275, 30.f * k);
		I.Put("western_tapis_vert", 0, 260, 0); I.Against(WallRight, 420, "western_applique", 0, 0, 0, 210); I.Against(WallLeft, 420, "western_applique", 0, 0, 0, 210);
	}

	// ----- D'autres granges -----
	/** L'écurie : trois chevaux dans leurs boxes, le foin et l'eau devant. */
	inline void StableIn(FInside& I)
	{
		const float W = I.W, D = I.Deep; I.Nook = { 140 - W, 330 };
		static const char* const Coats[] = { "cheval_bai", "cheval_creme", "cheval_noir" };
		for (int k = -1; k <= 1; ++k) { for (int i = -1; i <= 1; i += 2) I.Put("western_balustrade", k * 322.f + i * 78.f, D - 370, 0, 0.75f); I.Put(Coats[k + 1], k * 322.f, D - 185, k * -12.f); }
		for (int k = 0; k < 2; ++k) for (int i = 0; i < 2; ++i) I.Put("western_cloison", k * 322.f - 161, D - 125 - 170.f * i, 90, 0.85f);
		I.Bar(170 - W, D - 200, W - 170, D - 200, 170, 200); // personne ne passe derrière les portes des boxes
		I.Solid("western_abreuvoir", 40, D - 500, 0, 90, 70); I.Solid("western_foin", W - 130, 380, 20, 95, 100); I.Solid("western_sacs_grain", W - 110, 170, 100, 72, 70);
		I.Against(WallLeft, 200, "western_applique", 0, 0, 0, 210);
	}
	/** La réserve : des sacs, des tonneaux et des caisses en rangées. */
	inline void StoreroomIn(FInside& I)
	{
		const float W = I.W, D = I.Deep; I.Nook = { 0, D - 220 };
		for (int s = -1; s <= 1; s += 2) I.Against(WallBack, s * 340.f, "western_tonneaux_bar", 208, 110, 180);
		for (int k = 0; k < 3; ++k) { I.Solid("western_caisses", 100 - W, 200 + 190.f * k, 90.f * k, 75, 95); I.Solid("western_sacs_grain", W - 110, 190 + 190.f * k, 90 + 20.f * k, 72, 70); }
		I.Against(WallBack, 0, "western_echelle", 70, 74, 281); I.Solid("western_treteaux", -60, D * 0.45f, 0, 100, 85); I.Against(WallLeft, 150, "western_applique", 0, 0, 0, 210);
	}

	// ----- Une raison d'entrer : la pièce, et ce qu'on y trouve à sa belle place -----
	/** De la pâte. Id : 20 ou plus. */
	template <FFill Room, int Id, int A, int B = -1, int C = -1> void Find(FInside& I) { Room(I); I.Clay(Id, I.Nook.X, I.Nook.Y, A, B, C); }
	/** Une arme à ramasser. Shape : sa place dans Names, qui sont des formes d'ArcTableCore. */
	template <FFill Room, int Id, int Shape> void Arm(FInside& I) { static const char* const Names[] = { "epee", "marteau", "lance", "hache", "arc", "pioche", "guitare" }; Room(I); I.Relic(Id, I.Nook.X, I.Nook.Y, Names[Shape]); }
	/** Une caisse, un tonneau ou un vase à briser : des pièces. */
	template <FFill Room, int Id, int Kind> void Hide(FInside& I) { Room(I); I.Crate(Id, I.Nook.X, I.Nook.Y, Kind); }

	/** Ce qu'on trouve d'habitude dans ce genre de bâtiment. */
	inline FFill Usual(EBuilding Kind)
	{
		switch (Kind)
		{
		case Saloon: return SaloonIn;
		case Sheriff: return SheriffIn;
		case Bank: return BankIn;
		case Shop: return ShopIn;
		case Hotel: return HotelIn;
		case Barber: return BarberIn;
		case Barn: return BarnIn;
		case Coffins: return CoffinsIn;
		case Chapel: return ChapelIn;
		default: return HomeIn;
		}
	}
}
