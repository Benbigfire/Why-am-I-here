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
		I.Solid("western_table_1", 420, 330, 20, 108, 80); I.Solid("western_table_2", -190, 330, 70, 108, 80);
		I.Against(WallRight, 160, "western_ratelier", 222, 24, 200); I.Against(WallRight, 560, "western_applique", 0, 0, 0, 210); I.Against(WallLeft, 560, "western_applique", 0, 0, 0, 210);
	}
	/** Le fond, à gauche, est laissé à la cellule (FInside::Jail, large de 6,4 m) : sans elle, il est vide. */
	inline void SheriffIn(FInside& I)
	{
		// le bureau sur son tapis, l'armoire aux fusils et les clés à côté de la cellule, le chien qui dort près du poêle
		I.Put("western_tapis_vert", 285, 250, 90, 0.8f);
		I.Put("western_bureau", 300, 250, 65); I.Post(300, 250, 88, 80);
		I.Against(WallBack, 330, "western_armoire_fusils", 210, 60, 255);
		I.Against(WallRight, 480, "western_cles", 0, 0, 0, 130); I.Against(WallRight, 250, "western_carte", 0, 0, 0, 130);
		I.Against(WallLeft, 270, "western_avis", 0, 0, 0, 110, 0.9f);
		I.Solid("western_poele", -390, 90, 0, 45, 95); I.Put("western_chien", -285, 95, 20, 0.9f); I.Post(-285, 95, 42, 45);
		I.Solid("western_tonneau", 410, 85, 20, 45, 95);
	}
	inline void BankIn(FInside& I)
	{
		// le guichet coupe la salle, ouvert à droite ; derrière, le coffre et les sacs
		for (int k = 0; k < 2; ++k) I.Put("western_guichet", -335.f + 314.f * k, 400);
		I.Bar(-470, 400, 130, 400, 40, 200);
		I.Solid("train_coffre_fort", -300, I.Deep - 110, 0, 95, 118); I.Put("western_or", -160, I.Deep - 80, 20); I.Put("western_or", -60, I.Deep - 90, -30, 0.8f);
		I.Against(WallBack, 130, "western_etagere", 320, 40, 260); I.Against(WallLeft, 200, "western_avis", 0, 0, 0, 120, 0.8f);
		I.Against(WallRight, 180, "train_banquette", 120, 70, 90); I.Against(WallRight, 420, "western_applique", 0, 0, 0, 210);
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
		I.Solid("western_table_2", -150, 440, 30, 108, 80); I.Solid("western_poele", 300, I.Deep - 90, 0, 45, 95);
		I.Against(WallBack, -170, "western_etagere", 320, 40, 260); I.Against(WallLeft, 160, "western_bagages", 170, 80, 95);
		I.Put("tapis", 60, 330, 0, 0.8f); I.Against(WallRight, 420, "western_applique", 0, 0, 0, 210); I.Solid("western_tonneau", 310, 480, 0, 45, 95);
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
		for (int k = 0; k < 4; ++k) I.Against(WallBack, -330.f + 220.f * k, k == 2 ? "western_cercueil_ouvert" : "western_cercueil", 90, 58, 200);
		I.Put("western_treteaux", -190, 350, 90); for (int s = -1; s <= 1; s += 2) I.Post(-190, 350 + s * 55.f, 52, 85);
		I.Against(WallRight, 330, "western_couronne", 0, 0, 0, 130); I.Against(WallLeft, 150, "western_applique", 0, 0, 0, 210); I.Solid("bougies", 340, 520, 0, 40, 60);
	}
	inline void ChapelIn(FInside& I)
	{
		// des bancs de chaque côté de l'allée
		for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 2; ++k) { I.Put("train_banquette", s * 235.f, 330.f + 200.f * k, 180); I.Post(s * 235.f, 330.f + 200.f * k, 62, 90); }
		I.Put("western_bureau", 0, I.Deep - 150); I.Post(0, I.Deep - 150, 90, 80); I.Solid("bougies", -260, I.Deep - 90, 0, 40, 60); I.Solid("bougies", 260, I.Deep - 90, 0, 40, 60);
		I.Against(WallBack, 0, "western_couronne", 0, 0, 0, 190); I.Put("tapis", 0, 330, 90);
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
