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
		I.Against(WallBack, -190, "western_rayon", 580, 80, 270); I.Against(WallLeft, 330, "western_rayon", 580, 80, 270);
		I.Put("western_comptoir", 250, I.Deep - 230, 90); I.Bar(250, I.Deep - 320, 250, I.Deep - 140, 44, 105);
		I.Solid("western_tonneau", 420, 120, 0, 45, 95); I.Solid("western_tonneau", 430, 225, 40, 45, 95); I.Solid("western_caisses", 400, 360, 90, 75, 95);
		I.Against(WallRight, 560, "western_applique", 0, 0, 0, 210);
	}
	inline void HotelIn(FInside& I)
	{
		// la réception à gauche, un salon à droite
		I.Put("western_comptoir", -330, 420, -90); I.Bar(-330, 330, -330, 510, 44, 105); I.Against(WallLeft, 420, "western_etagere", 320, 40, 260);
		I.Against(WallBack, -180, "bibliotheque", 180, 50, 220); I.Against(WallBack, 120, "horloge", 90, 50, 230);
		I.Solid("western_table_1", 330, 520, 0, 108, 80); I.Solid("fauteuil", 430, 250, 60, 60, 110);
		I.Solid("western_bagages", -430, 120, -60, 80, 95); I.Put("tapis", 60, 400, 0); I.Against(WallRight, 700, "western_applique", 0, 0, 0, 210); I.Solid("western_poele", 470, I.Deep - 90, 0, 45, 95);
	}
	inline void HomeIn(FInside& I)
	{
		const float W = I.W, D = I.Deep;
		I.Solid("western_table_2", 231 - W, D * 0.59f, 30, 108, 80); I.Solid("western_poele", W - 81, D - 90, 0, 45, 95);
		I.Against(WallBack, 211 - W, "western_etagere", 320, 40, 260); I.Against(WallLeft, 160, "western_bagages", 170, 80, 95);
		I.Put("tapis", 60, D * 0.44f, 0, 0.8f); I.Against(WallRight, D * 0.56f, "western_applique", 0, 0, 0, 210); I.Solid("western_tonneau", W - 71, D * 0.64f, 0, 45, 95);
		if (W < 450) return;
		I.Put("western_tapis_rond", 231 - W, D * 0.59f, 0); I.Against(WallBack, 20, "western_trophee", 0, 0, 0, 170); I.Against(WallRight, D * 0.28f, "western_banc", 190, 55, 90);
	}
	inline void BarberIn(FInside& I)
	{
		I.Solid("fauteuil", 90, 360, 0, 62, 110); I.Against(WallBack, 60, "western_etagere", 320, 40, 260);
		I.Against(WallRight, 430, "train_banquette", 120, 70, 90); I.Against(WallLeft, 450, "western_applique", 0, 0, 0, 210); I.Solid("western_tonneau", -270, I.Deep - 90, 0, 45, 95);
	}
	inline void BarnIn(FInside& I)
	{
		// du foin partout, l'abreuvoir au fond
		I.Solid("western_foin", -400, I.Deep - 130, 20, 100, 100); I.Solid("western_foin", -210, I.Deep - 110, 70, 100, 100); I.Solid("western_foin", 400, I.Deep - 130, -20, 100, 100);
		I.Solid("western_abreuvoir", 130, I.Deep - 90, 0, 90, 70); I.Solid("western_caisses", 430, 380, 90, 75, 95); I.Solid("western_tonneau", 460, 150, 0, 45, 95);
		I.Put("western_foin", -400, 420, 110, 0.8f); I.Post(-400, 420, 85, 90); I.Put("western_attache", 0, 560, 0); I.Bar(-100, 560, 100, 560, 14, 90);
		I.Against(WallLeft, 200, "western_applique", 0, 0, 0, 210);
	}
	inline void CoffinsIn(FInside& I)
	{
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
		// des bancs de chaque côté de l'allée
		for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 2; ++k) { I.Put("train_banquette", s * 235.f, 330.f + 200.f * k, 180); I.Post(s * 235.f, 330.f + 200.f * k, 62, 90); }
		I.Put("western_bureau", 0, I.Deep - 150); I.Post(0, I.Deep - 150, 90, 80); I.Solid("bougies", -260, I.Deep - 90, 0, 40, 60); I.Solid("bougies", 260, I.Deep - 90, 0, 40, 60);
		I.Against(WallBack, 0, "western_couronne", 0, 0, 0, 190); I.Put("tapis", 0, 330, 90);
		// le prêtre derrière son bureau ; les fidèles viennent s'asseoir sur les bancs, tournés vers lui
		I.Folk("pretre", "citoyen_pretre", 0, I.Deep - 75, 0, ArcMap::EHabit::Preche);
		for (int k = 0; k < 2; ++k) for (int s = -1; s <= 1; s += 2) I.Place(ArcMap::EPlace::Priere, s * 235.f, 330.f + 200.f * k, 180, s * 120.f, 330.f + 200.f * k, 40);
	}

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
