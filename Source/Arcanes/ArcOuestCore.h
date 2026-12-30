// La grande carte de l'Ouest, à ciel ouvert, faite de quartiers : le plan, sans aucune dépendance à Unreal (Outils/ApercuOuest le vérifie
// et le dessine). Pour l'instant, trois quartiers d'essai de 70 m en boucle, reliés par des passages de 25 m, avec les modèles du village.
//
//          fond de l'image (+X)
//               Le désert
//              /         .
//     La grand-place --- Le campement        (+Y : à droite)
//
// Tout le plan (sol, murs, obstacles) est toujours là : personne ne tombe dans le vide, les chemins marchent partout, et c'est léger.
// Ce qui pèse, les décors, les caisses et les ennemis, n'existe que près du héros : UArcOuest et ArcGameModeOuest.cpp.
//
// La carte est dessinée à la main, la même à chaque partie. RÈGLES, car la sauvegarde s'en sert :
// - le nom (Id) d'un quartier et le numéro d'une caisse ou d'un camp ne changent jamais, et un numéro retiré ne ressert pas ;
// - pour en ajouter : un nouveau numéro, dans n'importe quel ordre.
// Côté caméra (petits X), rien de plus haut que la taille : on y perdrait le héros.
#pragma once

#include "ArcMapCore.h"

#include <algorithm>
#include <cmath>

namespace ArcOuest
{
	using ArcMap::FPt;
	using ArcMap::FRect;
	using ArcMap::FMap;
	using ArcMap::ETint;

	enum EQuarter { Place, Desert, Camp, Quarters };
	/** Leurs noms dans la sauvegarde. */
	constexpr const char* Ids[Quarters] = { "grand_place", "desert", "campement" };

	// ----- Mesures -----
	constexpr float Side = 7000.f;        // côté d'un quartier
	constexpr float Pass = 2500.f;        // longueur d'un passage
	constexpr float PassHalf = 450.f;     // sa demi-largeur
	constexpr float Far = Side + Pass / 2; // du milieu de la carte à son bord
	constexpr float Extent = Far + 150.f; // demi-côté de la mini-carte
	constexpr float Mid = (Side + Pass) / 2;
	constexpr float PassY = 2375.f;       // les deux passages vers le désert
	constexpr float Thick = 42.f;         // demi-épaisseur des murs invisibles

	// ----- Ce qui existe autour du héros -----
	constexpr float LoadAt = 5200.f;      // un quartier à cette distance commence à se construire, un peu à chaque image
	constexpr float DropAt = 6000.f;      // et disparaît à celle-ci : entre les deux, rien ne clignote
	constexpr ArcMap::FPt Bench{ -4450.f, -3750.f }; // l'établi de la grand-place
	constexpr float MustAt = 4500.f;      // plus près, il pourrait être à l'image : on le finit tout de suite (Outils/ApercuOuest le vérifie)
	constexpr float NavStep = 800.f;      // la grille des chemins, 84 m, se recentre quand le héros s'est éloigné d'autant
	constexpr float Awake = 2600.f;       // un ennemi réveillé compte pour le combat jusque-là

	constexpr float Grid = 400.f;         // côté d'une case de FMap::Near
	constexpr float Reach = 420.f;        // tout ce qui est à moins de cela d'un point est rangé dans sa case
	constexpr int Buckets = int(2 * Extent / Grid) + 1;
	inline int Bucket(float X, float Y)
	{
		const int I = std::min(Buckets - 1, std::max(0, int((X + Extent) / Grid))), J = std::min(Buckets - 1, std::max(0, int((Y + Extent) / Grid)));
		return I * Buckets + J;
	}

	inline float Gap(const FRect& R, float X, float Y) { return std::hypot(std::max({ R.X0 - X, 0.f, X - R.X1 }), std::max({ R.Y0 - Y, 0.f, Y - R.Y1 })); }
	/** Distance à ce quartier, passages qu'il dessine compris. */
	inline float Gap(const ArcMap::FQuarter& Q, float X, float Y)
	{
		float Best = Gap(Q.Box, X, Y);
		for (const FRect& R : Q.Paths) Best = std::min(Best, Gap(R, X, Y));
		return Best;
	}
	/** Le quartier où l'on est, ou le plus proche dans un passage. */
	inline int QuarterAt(const FMap& M, float X, float Y)
	{
		int Best = 0;
		for (int k = 1; k < int(M.Quarters.size()); ++k) if (Gap(M.Quarters[k].Box, X, Y) < Gap(M.Quarters[Best].Box, X, Y)) Best = k;
		return Best;
	}

	struct FPlanner
	{
		FMap& M;
		int Q = 0;          // quartier en cours
		unsigned S = 20301; // toujours le même tirage : la carte est fixe

		float F() { S ^= S << 13; S ^= S >> 17; S ^= S << 5; return (S >> 8) / 16777216.f; }
		float R(float A, float B) { return A + (B - A) * F(); }
		int I(int A, int B) { return A + int(F() * float(B - A + 1)); }

		void Put(const char* Name, float X, float Y, float Yaw, float Scale = 1.f, float Z = 0.f) { M.Quarters[Q].Items.push_back({ Name, X, Y, Z, Yaw, Scale, Scale, Scale, ETint::Blanc, 0 }); }
		void Post(float X, float Y, float Rad, float High) { M.Posts.push_back({ X, Y, Rad, High }); }
		void Solid(const char* Name, float X, float Y, float Yaw, float Rad, float High, float Scale = 1.f) { Put(Name, X, Y, Yaw, Scale); Post(X, Y, Rad, High); }
		void Wall(FPt A, FPt B, float High) { M.Inner.push_back({ A, B, Thick, High, 0.f }); }
		void Crate(int Id, float X, float Y, int Kind, float Yaw = 180.f) { M.Stashes.push_back({ Id, Q, { X, Y }, Yaw, Kind }); }
		void Foes(int Id, float X, float Y, int Revolvers, int Rifles, int Bombers, int Bones) { M.Camps.push_back({ Id, Q, { X, Y }, Revolvers, Rifles, Bombers, Bones }); M.Spawns.push_back({ X, Y }); }
		void Folk(const char* Id, const char* Model, float X, float Y, float Yaw) { M.Folks.push_back({ Id, Model, Q, { X, Y }, Yaw }); Post(X, Y, 42, 175); }
		/** Un endroit nommé, pour les quêtes : dégagé sur deux mètres, on y pose un objet, quelqu'un ou des ennemis. Id : jamais changé. */
		void Lieu(const char* Id, const char* Name, float X, float Y) { M.Lieux.push_back({ Id, Name, Q, { X, Y } }); }
		void Lamp(float X, float Y, float Yaw) { Solid("western_fanal", X, Y, Yaw, 25, 110); M.Quarters[Q].Lamps.push_back({ X, Y, 230.f }); }

		void Tiles(const FRect& B, float Long)
		{
			const int A = int((B.X1 - B.X0) / Long + 0.5f), C = std::max(1, int((B.Y1 - B.Y0) / Long + 0.5f));
			for (int i = 0; i < A; ++i) for (int j = 0; j < C; ++j) Put("western_place", B.X0 + (B.X1 - B.X0) / A * (i + 0.5f), B.Y0 + (B.Y1 - B.Y0) / C * (j + 0.5f), 90.f * I(0, 3), Long / 1090.f);
		}

		void Quarter(EQuarter Which, float CX, float CY, FPt In)
		{
			Q = int(M.Quarters.size());
			M.Quarters.push_back({});
			ArcMap::FQuarter& N = M.Quarters.back();
			N.Id = Ids[Which]; N.In = In;
			N.Box = { CX - Side / 2, CX + Side / 2, CY - Side / 2, CY + Side / 2, 0 };
			M.Ground.push_back(N.Box);
			N.Crowd = Which == Place ? 8 : Which == Camp ? 3 : 0;
			Tiles(N.Box, Side / 6);
		}

		/** Un passage, dessiné avec le quartier en cours. bAcross : il court en travers de l'image (vers +Y). */
		void Path(const FRect& B, bool bAcross)
		{
			M.Quarters[Q].Paths.push_back(B);
			M.Ground.push_back(B);
			const float X = (B.X0 + B.X1) / 2, Y = (B.Y0 + B.Y1) / 2;
			for (int k = -1; k <= 1; k += 2) Put("western_place", X + (bAcross ? 0.f : k * Pass / 4), Y + (bAcross ? k * Pass / 4 : 0.f), 90.f * I(0, 3), Pass / 2 / 1090.f);
			// deux talus de rochers, plus bas du côté de la caméra
			for (int s = -1; s <= 1; s += 2)
			{
				const bool bLow = bAcross && s < 0;
				const FPt A = bAcross ? FPt{ s < 0 ? B.X0 - Thick : B.X1 + Thick, B.Y0 } : FPt{ B.X0, s < 0 ? B.Y0 - Thick : B.Y1 + Thick };
				const FPt C = bAcross ? FPt{ A.X, B.Y1 } : FPt{ B.X1, A.Y };
				Wall(A, C, bLow ? 40.f : 200.f);
				for (int k = 0; k < 9; ++k)
				{
					const float T = (k + 0.5f) / 9, Out = R(20.f, 110.f), Big = bLow ? R(0.7f, 0.95f) : R(1.5f, 2.1f);
					Put(bLow ? "desert_rocher_2" : "desert_rocher_3", A.X + (C.X - A.X) * T + (bAcross ? s * Out : 0.f), A.Y + (C.Y - A.Y) * T + (bAcross ? 0.f : s * Out), R(0, 360), Big, -25.f);
				}
			}
		}

		/** Un bord du quartier, avec ses ouvertures : le mur invisible, puis Dress(position, vers l'intérieur, longueur) pour chaque morceau d'à peu près Step. Edge : 0 côté caméra, 1 fond, 2 gauche, 3 droite. */
		template <class FDress> void Border(int Edge, std::initializer_list<float> Gates, float Step, FDress Dress)
		{
			const FRect B = M.Quarters[Q].Box;
			const bool bAlongY = Edge < 2;
			const float At = Edge == 0 ? B.X0 - Thick : Edge == 1 ? B.X1 + Thick : Edge == 2 ? B.Y0 - Thick : B.Y1 + Thick;
			const float Yaw = Edge == 0 ? 0.f : Edge == 1 ? 180.f : Edge == 2 ? 90.f : -90.f;
			const float End = bAlongY ? B.Y1 : B.X1;
			float From = bAlongY ? B.Y0 : B.X0;
			auto Run = [&](float To)
			{
				const float A = From == (bAlongY ? B.Y0 : B.X0) ? From - 2 * Thick : From, C = To == End ? To + 2 * Thick : To;
				Wall(bAlongY ? FPt{ At, A } : FPt{ A, At }, bAlongY ? FPt{ At, C } : FPt{ C, At }, Edge == 0 ? 40.f : 260.f);
				const int K = std::max(1, int((To - From) / Step + 0.5f));
				for (int i = 0; i < K; ++i)
				{
					const float T = From + (To - From) / K * (i + 0.5f);
					Dress(bAlongY ? FPt{ At, T } : FPt{ T, At }, Yaw, (To - From) / K);
				}
			};
			for (float G : Gates) { Run(G - PassHalf); From = G + PassHalf; }
			Run(End);
		}
		void Fence(FPt P, float Yaw, float Long) { M.Quarters[Q].Items.push_back({ "western_palissade", P.X, P.Y, 0, Yaw, Long / 300.f, 1, 1, ETint::Blanc, 0 }); }
		/** Le bord côté caméra : des choses basses, on voit par-dessus. */
		void LowEdge(std::initializer_list<const char*> Names)
		{
			Border(0, {}, 520.f, [&](FPt P, float, float) { Put(*(Names.begin() + I(0, int(Names.size()) - 1)), P.X - R(20.f, 160.f), P.Y + R(-90.f, 90.f), R(0, 360), 0.9f); });
		}

		// ----- La grand-place : des façades au fond et à gauche, un marché au milieu -----
		void Town()
		{
			LowEdge({ "western_foin", "western_tonneau", "western_abreuvoir", "desert_rocher_2", "desert_cactus_3" });
			struct FFront { const char* Name; float Long; };
			const FRect B = M.Quarters[Q].Box;
			auto Row = [&](std::initializer_list<FFront> L, float From, bool bBack)
			{
				for (const FFront& E : L)
				{
					const float T = From + E.Long / 2;
					if (bBack) Put(E.Name, B.X1, T, 180.f); else Put(E.Name, T, B.Y0, 90.f);
					const int K = std::max(2, int(E.Long / 300.f + 0.5f));
					for (int k = 0; k < K; ++k)
					{
						const float U = From + E.Long / K * (k + 0.5f);
						M.Quarters[Q].Items.push_back({ "western_trottoir", bBack ? B.X1 - 100.f : U, bBack ? U : B.Y0 + 100.f, 0, bBack ? 180.f : 90.f, E.Long / K / 300.f, 1, 1, ETint::Blanc, 0 });
					}
					From += E.Long + 130.f;
				}
			};
			// au fond : les murs invisibles suivent les façades ; l'ouverture vers le désert est à droite
			Border(1, { -PassY }, 1e5f, [](FPt, float, float) {});
			Row({ { "western_hotel", 1000 }, { "western_saloon", 1200 }, { "western_barbier", 620 }, { "western_banque", 900 }, { "western_maison", 700 } }, B.Y0 + 120.f, true);
			Fence({ B.X1 + 40.f, -PassY + PassHalf + 330.f }, 180.f, 640.f);
			Border(2, {}, 1e5f, [](FPt, float, float) {});
			Row({ { "western_ecurie", 960 }, { "western_maison", 700 }, { "western_magasin", 900 }, { "western_pompes", 820 }, { "western_eglise", 900 }, { "western_sherif", 860 }, { "western_barbier", 620 } }, B.X0 + 380.f, false);
			Border(3, { -Mid }, 300.f, [&](FPt P, float Yaw, float Long) { Fence(P, Yaw, Long); });
			Lamp(B.X1 - 260.f, -PassY - PassHalf - 60.f, 180); Lamp(B.X1 - 260.f, -PassY + PassHalf + 60.f, 180);
			Lamp(-Mid - PassHalf - 80.f, B.Y1 - 220.f, 180); Lamp(-Mid + PassHalf + 80.f, B.Y1 - 220.f, 180);

			// le puits du marché : le château d'eau, visible de toute la place
			Solid("western_chateau_eau", -4300, -5000, 200, 150, 400);
			Solid("western_abreuvoir", -4650, -5180, 180, 115, 70); Solid("western_abreuvoir", -4180, -4600, 90, 115, 70);
			Solid("western_chariot", -5700, -4300, 25, 175, 112); Solid("western_chariot", -3300, -5900, 200, 175, 112); Solid("western_chariot", -6600, -5600, 110, 175, 112);
			Solid("western_foin", -5540, -4500, 40, 95, 100); Solid("western_foin", -6500, -5840, 200, 95, 100); Solid("western_foin", -7350, -2300, 90, 95, 100); Solid("western_foin", -7250, -2060, 150, 95, 100);
			Solid("western_attache", -1900, -7150, 180, 105, 90); Solid("western_attache", -1900, -5700, 180, 105, 90); Solid("western_attache", -5200, -7650, 90, 105, 90); Solid("western_attache", -3400, -7650, 90, 105, 90);
			Solid("western_bagages", -3150, -3400, 150, 85, 95); Solid("western_caisses", -3310, -3500, 200, 75, 95); Solid("western_caisses", -7000, -4700, 170, 75, 95);
			Solid("western_tonneau", -5820, -5950, 0, 48, 95); Solid("western_tonneau", -5700, -6010, 90, 48, 95); Solid("western_tonneau", -2300, -4350, 90, 48, 95);
			// un enclos : la palissade cache trois mètres derrière elle, jamais plus
			for (int k = 0; k < 4; ++k) Fence({ -6500.f + 300.f * k, -2900 }, -90.f, 300.f);
			Wall({ -6650, -2900 }, { -5450, -2900 }, 200.f);
			for (int k = 0; k < 4; ++k) Fence({ -5450, -2750.f + 300.f * k }, 180.f, 300.f);
			Wall({ -5450, -2900 }, { -5450, -1700 }, 200.f);

			Crate(1, -5660, -2700, 0); Crate(2, -5660, -2560, 1); Crate(3, -6900, -4580, 0, 160); Crate(4, -2150, -4350, 1);
			Crate(5, -1560, -6500, 0); Crate(6, -1560, -8000, 1); Crate(7, -4600, -7900, 0, 90); Crate(8, -7950, -7950, 0); Crate(9, -7950, -1500, 1); Crate(10, -3260, -3180, 0);
			Foes(1, -6700, -7000, 3, 1, 0, 0);
			Foes(2, -2500, -6900, 2, 2, 0, 0);
			Lieu("grand_place", "La grand-place", -5000, -3700); Lieu("chateau_eau", "Le château d'eau", -4700, -4650); Lieu("enclos", "L'enclos", -6050, -2300); Lieu("ruelle", "Le coin de l'église", -4300, -7200);
			Post(Bench.X, Bench.Y, 100, 120); // l'établi (ArcTable.h, posé par ArcGameModeOuest.cpp)
			Folk("barman", "citoyen_barman", -4500, -3000, 180); Folk("sherif", "sherif", -4150, -4150, 160);
		}

		// ----- Le désert : des buttes au fond, une carcasse au milieu -----
		void Wild()
		{
			LowEdgeGates();
			const FRect B = M.Quarters[Q].Box;
			Border(1, {}, 1100.f, [&](FPt P, float, float) { const float Big = R(0.6f, 0.85f); Put(I(0, 1) ? "desert_butte_1" : "desert_butte_3", P.X + 900.f * Big + 60.f, P.Y, R(0, 360), Big, -60.f); });
			for (int k = 0; k < 7; ++k) Put("desert_rocher_3", B.X1 + R(60, 160), B.Y0 + 1000.f * (k + 0.5f) + R(-250, 250), R(0, 360), R(1.6f, 2.4f), -30.f);
			for (int e = 2; e <= 3; ++e) Border(e, {}, 430.f, [&](FPt P, float, float) { Put(I(0, 2) ? "desert_rocher_3" : "desert_cactus_2", P.X, P.Y + (e == 2 ? -1.f : 1.f) * R(60, 200), R(0, 360), R(1.3f, 2.2f), -30.f); });

			// la carcasse, longue de 13 m : on tourne autour
			Put("desert_carcasse", 5000, 250, 60, 1.f);
			for (int k = -2; k <= 2; ++k) Post(5000 + k * 235.f * 0.866f, 250 - k * 235.f * 0.5f, 190, 300);
			Solid("desert_eolienne", 7250, -2300, 180, 170, 400);
			Solid("desert_crane_vache", 2700, 800, 200, 60, 70); Solid("desert_crane_vache", 6300, 2300, 160, 60, 70);
			struct FBit { float X, Y; int Kind; float Big; };
			const FBit Bits[] = { { 2300, -900, 0, 1.2f }, { 3300, -1900, 4, 1.3f }, { 3480, -1830, 2, 1.1f }, { 4100, -700, 1, 1.f }, { 5900, -900, 4, 1.7f }, { 6150, -1150, 1, 1.1f }, { 7300, -700, 0, 1.2f },
				{ 3000, 2900, 4, 1.5f }, { 3500, 1350, 0, 1.1f }, { 4350, 2500, 1, 1.f }, { 5300, 2750, 4, 1.6f }, { 7400, 1000, 4, 1.8f }, { 7100, 2900, 0, 1.3f }, { 4500, -2800, 4, 1.4f }, { 4690, -2880, 2, 1.f }, { 6700, 500, 2, 1.2f }, { 1900, 1500, 3, 1.2f }, { 2050, -3050, 3, 1.f } };
			static const char* const Names[] = { "desert_cactus_1", "desert_cactus_2", "desert_cactus_3", "desert_rocher_2", "desert_rocher_3" };
			const float Rads[] = { 55, 55, 62, 85, 110 }, Highs[] = { 340, 400, 100, 70, 110 };
			for (const FBit& T : Bits) Solid(Names[T.Kind], T.X, T.Y, R(0, 360), Rads[T.Kind] * T.Big, T.Kind == 4 && T.Big > 1.45f ? 170.f : Highs[T.Kind] * std::min(T.Big, 1.05f), T.Big);

			Lieu("desert", "Le désert", 2100, 200); Lieu("carcasse", "La grande carcasse", 4600, 950); Lieu("eolienne", "L'éolienne", 6850, -2850); Lieu("rochers", "Les gros rochers", 6900, 1400);
			Crate(1, 7950, -3200, 0); Crate(2, 7950, 3200, 0); Crate(3, 6950, -2450, 1); Crate(4, 5450, 2950, 0, 160); Crate(5, 5900, -1200, 1);
			Crate(6, 4350, -3000, 0); Crate(7, 7950, 200, 1); Crate(8, 2900, 3150, 0);
			Foes(1, 6600, -2050, 0, 0, 0, 5);
			Foes(2, 6500, 1700, 3, 1, 1, 0);
		}
		void LowEdgeGates()
		{
			Border(0, { -PassY, PassY }, 480.f, [&](FPt P, float, float) { Put(I(0, 2) ? "desert_rocher_2" : "desert_cactus_3", P.X - R(30, 130), P.Y + R(-70, 70), R(0, 360), R(0.8f, 1.1f), -12.f); });
		}

		// ----- Le campement : des palissades, un cercle de chariots, une écurie -----
		void Wagons()
		{
			LowEdge({ "western_foin", "western_caisses", "western_tonneau", "western_bagages", "desert_cactus_3" });
			const FRect B = M.Quarters[Q].Box;
			auto Fenced = [&](FPt P, float Yaw, float Long) { Fence(P, Yaw, Long); };
			Border(1, { PassY }, 300.f, Fenced);
			Border(2, { -Mid }, 300.f, Fenced);
			Border(3, {}, 300.f, Fenced);
			Put("western_ecurie", B.X1 + 90.f, 5600, 180.f); Put("western_maison", B.X1 + 90.f, 7200, 180.f);
			Lamp(B.X1 - 220.f, PassY - PassHalf - 60.f, 180); Lamp(B.X1 - 220.f, PassY + PassHalf + 60.f, 180);
			Lamp(-Mid - PassHalf - 80.f, B.Y0 + 220.f, 180); Lamp(-Mid + PassHalf + 80.f, B.Y0 + 220.f, 180);

			// le cercle de chariots, ouvert vers la caméra, autour du feu de camp éteint
			for (int k = 0; k < 6; ++k)
			{
				const float A = (-125.f + 50.f * k) * 0.0174533f;
				Solid("western_chariot", -4500 + 1050 * std::cos(A), 5000 + 1050 * std::sin(A), A * 57.29578f + 90.f, 175, 112);
			}
			Solid("western_foin", -4450, 5000, 20, 95, 100); Solid("western_table_1", -4850, 5300, 60, 112, 80); Solid("western_tonneau", -4180, 4700, 0, 48, 95);
			Solid("western_chateau_eau", -1900, 3900, 200, 150, 400); Solid("western_abreuvoir", -2200, 3650, 180, 115, 70);
			Solid("western_bagages", -6300, 3300, 160, 85, 95); Solid("western_bagages", -6450, 3500, 220, 85, 95); Solid("western_caisses", -6250, 3560, 170, 75, 95);
			Solid("western_treteaux", -7200, 5000, 90, 115, 85); Solid("western_foin", -2300, 7650, 60, 95, 100); Solid("western_foin", -2550, 7750, 140, 95, 100); Solid("western_foin", -6000, 7800, 30, 95, 100);
			Solid("western_caisses", -7600, 7600, 180, 75, 95); Solid("western_tonneau", -7500, 7680, 0, 48, 95); Solid("western_attache", -1750, 5600, 180, 105, 90); Solid("western_attache", -1750, 6100, 180, 105, 90);
			Solid("desert_cactus_1", -6900, 2100, 80, 60, 340, 1.1f); Solid("desert_cactus_2", -2900, 2000, 10, 60, 400);
			for (int k = 0; k < 3; ++k) Fence({ -3000.f + 300.f * k, 6500 }, -90.f, 300.f);
			Wall({ -3150, 6500 }, { -2250, 6500 }, 200.f);

			Crate(1, -1560, 1600, 0); Crate(2, -1560, 7950, 1); Crate(3, -7950, 7950, 0); Crate(4, -7950, 1560, 1); Crate(5, -6120, 3380, 0, 150);
			Crate(6, -2450, 6680, 0); Crate(7, -2600, 6700, 1); Crate(8, -4300, 5170, 1); Crate(9, -7050, 5180, 0);
			Foes(1, -6900, 6500, 3, 1, 0, 0);
			Foes(2, -2700, 7190, 2, 1, 1, 0);
			Lieu("campement", "Le campement", -5200, 2500); Lieu("chariots", "Le cercle de chariots", -4900, 4600); Lieu("fond_campement", "Le fond du campement", -7000, 7100); Lieu("foin", "Les bottes de foin", -2000, 7100);
			Folk("mineur", "citoyen_mineur", -4650, 3050, 190);
		}

		/** Le désert autour, le ciel et les buttes au loin : toujours là, comme au village. */
		void Land()
		{
			auto Always = [&](const char* Name, float X, float Y, float Z, float Yaw, float Big, float High) { M.Items.push_back({ Name, X, Y, Z, Yaw, Big, Big, High, ETint::Blanc, ArcMap::Always }); };
			Always("western_desert", 0, 0, -20, 90, 1.f, 0.3f); // aplati : ses bosses passeraient au-dessus du sol des quartiers
			Always("desert_ciel", 0, 0, -2500, 90, 1.3f, 1.3f);
			static const char* const Buttes[] = { "desert_butte_1", "desert_butte_2", "desert_butte_3" };
			for (int k = 0; k < 7; ++k)
			{
				const float A = (k - 3) * 0.36f + R(-0.09f, 0.09f), D = R(14500, 18500), Big = R(1.3f, 2.3f);
				Always(Buttes[I(0, 2)], std::cos(A) * D, std::sin(A) * D, -120, R(0, 360), Big, Big);
			}
		}

		void Sort()
		{
			M.Near.assign(Buckets * Buckets, {});
			for (int i = 0; i < Buckets; ++i) for (int j = 0; j < Buckets; ++j)
			{
				ArcMap::FNear& N = M.Near[i * Buckets + j];
				const FRect C{ i * Grid - Extent, (i + 1) * Grid - Extent, j * Grid - Extent, (j + 1) * Grid - Extent };
				const FPt O{ (C.X0 + C.X1) / 2, (C.Y0 + C.Y1) / 2 };
				for (size_t k = 0; k < M.Posts.size(); ++k) if (Gap(C, M.Posts[k].X, M.Posts[k].Y) < M.Posts[k].R + Reach) N.Posts.push_back(short(k));
				for (size_t k = 0; k < M.Inner.size(); ++k)
				{
					const ArcMap::FWall& W = M.Inner[k];
					const float Dx = W.B.X - W.A.X, Dy = W.B.Y - W.A.Y, T = std::min(1.f, std::max(0.f, ((O.X - W.A.X) * Dx + (O.Y - W.A.Y) * Dy) / std::max(1.f, Dx * Dx + Dy * Dy)));
					if (std::hypot(W.A.X + Dx * T - O.X, W.A.Y + Dy * T - O.Y) < W.T + Reach + Grid * 0.7072f) N.Walls.push_back(short(k));
				}
			}
		}

		void Plan()
		{
			using namespace ArcMap;
			M.Kind = EKind::Ouest;
			M.Hx = M.Hy = Far + 1.f; M.Cut = 0;
			for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j) M.Cells[i][j] = ECell::Vide; // At se sert de Ground : la carte dépasse cette grille
			Quarter(Place, -Mid, -Mid, { -5000, -3700 });
			Path({ -Mid - PassHalf, -Mid + PassHalf, -Pass / 2, Pass / 2, 0 }, true); // vers le campement
			Path({ -Pass / 2, Pass / 2, -PassY - PassHalf, -PassY + PassHalf, 0 }, false); // vers le désert
			Town();
			Quarter(Desert, Mid, 0, { 2100, 200 });
			Wild();
			Quarter(Camp, -Mid, Mid, { -5200, 2500 });
			Path({ -Pass / 2, Pass / 2, PassY - PassHalf, PassY + PassHalf, 0 }, false);
			Wagons();
			Land();
			for (FRect& B : M.Box) B = { -Far, Far, -Far, Far, 0 };
			const FPt In = M.Quarters[Place].In;
			for (FPt& P : M.Enter) P = In;
			for (FPt& P : M.Prize) P = In;
			for (FGate& G : M.Gates) { G.P = G.Front = In; G.Yaw = 180; G.Z = 0; }
			M.Hero = M.Loot = M.Chest = M.Stairs = M.Exit = M.Boss = M.Pool = In;
			Sort();
		}
	};
	inline void Plan(FMap& M) { FPlanner P{ M }; P.Plan(); }
}
