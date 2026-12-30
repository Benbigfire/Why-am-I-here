// Le village western, avant l'attaque du train : une rue, des bâtiments de chaque côté, la gare au bout. Sans aucune dépendance à
// Unreal : ArcMapCore s'en sert pour le plan, ArcVillage pour ce qui bouge, Outils/ApercuVillage pour vérifier et dessiner.
//
// La rue est la salle 0. Elle monte vers le fond de l'image (+X), à ciel ouvert, et finit sur la place de la gare. Chaque bâtiment où
// l'on entre est une salle à lui, posée juste derrière sa façade : on ressort par la porte par où l'on est entré.
// La graine choisit l'ordre des bâtiments, leur côté, les façades du décor, les meubles et ce qui traîne dans la rue.
#pragma once

#include "ArcMapCore.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace ArcVillage
{
	using ArcMap::FPt;
	using ArcMap::FMap;
	using ArcMap::ETint;

	// ----- Salles -----
	constexpr int Street = 0, Saloon = 1, Sheriff = 2, Coffins = 3, Bank = 4, Store = 5; // Store = StairRoom : le marchand y trouve sa place tout seul
	/** À nettoyer avant que le train entre en gare. */
	constexpr int Needed = 1 << Saloon | 1 << Sheriff;

	/** Où l'on en est (AArcGameState::VillageStep). */
	enum EStep { StepArrive, StepFree, StepTrain, StepBoard }; // embuscade ; bâtiments au choix ; train à quai, dernier guet-apens ; on embarque

	// ----- Mesures -----
	constexpr float Wide = 1100.f;        // demi-largeur de la rue
	constexpr float South = -4200.f;      // l'entrée du village
	constexpr float Square = 2300.f;      // la rue s'ouvre sur la place de la gare
	constexpr float Platform = 3600.f;    // bord du quai
	constexpr float SquareL = -2000.f, SquareR = 2600.f;
	constexpr float RailX = 4165.f;       // la voie, en travers au bout de la rue : les wagons font 520 de demi-largeur
	constexpr float RailZ = -20.f;        // la voie est au niveau du quai : on voit les roues, et on monte dans la voiture par un escalier
	constexpr float LotLong = 2100.f;     // un terrain le long de la rue
	constexpr int Lots = 3;               // par côté
	constexpr float WallY = 1300.f, DeepY = 4100.f; // l'intérieur d'un bâtiment : du mur de la porte au mur du fond
	constexpr float InHalf = 950.f;       // demi-largeur d'un intérieur, le long de la rue
	constexpr float WallHigh = 330.f;
	constexpr float DoorReach = 185.f;    // un groupe de quatre tient devant une porte
	constexpr float DoorHold = 0.6f;      // s'arrêter à la porte, pas seulement passer devant
	constexpr float BoardX = 3390.f, BoardY = -1130.f; // où l'on monte : devant la voiture, à gauche ; la locomotive s'arrête au bout de la rue
	constexpr float HallX = 5150.f, HallY = -150.f; // la grande gare, derrière le train
	constexpr float AmbushX = 1900.f;     // le dernier guet-apens part quand un héros arrive là

	// ----- Caméra dans la rue : basse pour voir le bout du village, plus haute pendant un combat -----
	constexpr float PitchCalm = 9.f, PitchFight = 25.f;
	constexpr float ViewCalm = 2650.f, ViewFight = 2500.f; // recul de la caméra
	constexpr float PitchHall = 4.5f, ViewHall = 4300.f, FeetHall = 0.7f; // sur la place : plus bas et plus loin, pour la locomotive et la tour de l'horloge
	constexpr float HallFrom = 300.f, HallTo = 2300.f;    // où cette vue commence, où elle est complète
	constexpr float FeetCalm = 0.58f, FeetFight = 0.42f;   // place des pieds sous le milieu de l'image : le haut va au bout de la rue

	inline float LotX(int Lot) { return South + LotLong * (Lot + 0.5f); }

	// ----- Façades -----
	struct FFront { const char* Model; float Long; const char* Sign; }; // Long : largeur le long de la rue ; Sign : enseigne pendue, ou nullptr
	constexpr FFront Fronts[] = {
		{ "", 0, nullptr },
		{ "western_saloon", 1200, "western_enseigne_saloon" }, { "western_sherif", 860, "western_enseigne_sherif" }, { "western_pompes", 820, "western_enseigne_pompes" },
		{ "western_banque", 900, "western_enseigne_banque" }, { "western_magasin", 900, "western_enseigne_magasin" } };
	constexpr FFront Fillers[] = { { "western_hotel", 1000, nullptr }, { "western_barbier", 620, nullptr }, { "western_maison", 700, nullptr }, { "western_ecurie", 960, nullptr } };
	constexpr FFront Church = { "western_eglise", 900, nullptr };

	struct FRng
	{
		unsigned S;
		explicit FRng(unsigned Seed) : S(Seed * 2654435761u + 0x5BD1E995u) { if (!S) S = 1; for (int i = 0; i < 5; ++i) Next(); }
		unsigned Next() { S ^= S << 13; S ^= S >> 17; S ^= S << 5; return S; }
		float F() { return (Next() >> 8) / 16777216.f; }
		float R(float A, float B) { return A + (B - A) * F(); }
		int I(int A, int B) { return A + int(Next() % unsigned(B - A + 1)); }
		bool Chance(float P) { return F() < P; }
	};

	inline int RoomAt(const FMap& M, float X, float Y)
	{
		if (std::fabs(Y) < (Wide + WallY) * 0.5f || X > Square - 100.f) return Street;
		const int Lot = std::min(Lots - 1, std::max(0, int((X - South) / LotLong)));
		return M.Lots[Y > 0][Lot];
	}

	/** Côté de la rue où se trouve ce bâtiment : -1 à gauche, 1 à droite. */
	inline float SideOf(const FMap& M, int Room) { return M.Gates[Room - 1].P.Y > 0 ? 1.f : -1.f; }
	/** Dedans, devant la porte par où l'on ressort. */
	inline FPt Threshold(const FMap& M, int Room) { return { M.Gates[Room - 1].P.X, SideOf(M, Room) * (WallY + 130.f) }; }

	/** D'où sort le mort numéro K des pompes funèbres : devant les cercueils debout. */
	inline FPt CoffinSpot(const FMap& M, int K) { return { M.Box[Coffins].X0 + InHalf + 700.f, SideOf(M, Coffins) * (WallY + 520.f + 370.f * (K % 6)) }; }

	struct FPlanner
	{
		FMap& M;
		FRng R;
		int Room = 0;
		float Side = 1.f, Lot = 0.f; // bâtiment en cours

		FPlanner(FMap& Map, unsigned Seed) : M(Map), R(Seed) {}

		void Put(const char* Name, float X, float Y, float Yaw, float S = 1.f, float Z = 0.f) { M.Items.push_back({ Name, X, Y, Z, Yaw, S, S, S, ETint::Blanc, Room }); }
		void Post(float X, float Y, float Rad, float High) { M.Posts.push_back({ X, Y, Rad, High }); }
		void Wall(FPt A, FPt B, float High, float T = 42.f) { M.Inner.push_back({ A, B, T, High, 0.f }); }
		void Floor(float X0, float X1, float Y0, float Y1)
		{
			M.Ground.push_back({ X0, X1, Y0, Y1, 0 });
			for (int i = 0; i < ArcMap::N; ++i) for (int j = 0; j < ArcMap::N; ++j)
			{
				const float X = (i + 0.5f) * ArcMap::Cell - ArcMap::Half, Y = (j + 0.5f) * ArcMap::Cell - ArcMap::Half;
				if (X > X0 && X < X1 && Y > Y0 && Y < Y1) M.Cells[i][j] = ArcMap::ECell::Sol;
			}
		}

		// ----- Intérieurs : U le long de la rue, de -950 (vers la caméra) à 950 ; D depuis le mur de la porte, de 0 à 2800 -----
		FPt At(float U, float D) const { return { Lot + U, Side * (WallY + D) }; }
		/** Yaw d'un objet qui regarde l'axe D (vers le fond du bâtiment) quand Turn = 0, la caméra quand Turn = 90. */
		float Facing(float Turn) const { return Side > 0 ? 90.f + Turn : -90.f - Turn; }
		void In(const char* Name, float U, float D, float Yaw, float S = 1.f, float Z = 0.f) { const FPt P = At(U, D); Put(Name, P.X, P.Y, Yaw, S, Z); }
		void InPost(float U, float D, float Rad, float High) { const FPt P = At(U, D); Post(P.X, P.Y, Rad, High); }
		/** Quelqu'un debout, tourné vers la caméra. Rad : la place qu'il prend, 0 s'il est derrière un mur. */
		void Who(const char* Model, float U, float D, float Rad, bool bLow = false, float Forward = 0.f)
		{
			if (Rad > 0.f) InPost(U, D, Rad, 100);
			M.Guests.push_back({ Model, At(U, D), At(U - Forward, D), 180.f, Room, bLow });
		}
		void InWall(float U0, float D0, float U1, float D1, float High, float T) { Wall(At(U0, D0), At(U1, D1), High, T); }

		void Shell(int DoorSlot)
		{
			const float Y0 = std::min(Side * WallY, Side * DeepY), Y1 = std::max(Side * WallY, Side * DeepY);
			M.Box[Room] = { Lot - InHalf, Lot + InHalf, Y0, Y1, 0 };
			Floor(Lot - InHalf, Lot + InHalf, Y0, Y1);
			for (int i = 0; i < 5; ++i) for (int j = 0; j < 7; ++j) Put("western_parquet", Lot - InHalf + 380.f * (i + 0.5f), Y0 + 400.f * (j + 0.5f), R.Chance(0.5f) ? 0.f : 180.f);
			auto Piece = [&](const char* Name, float X, float Y, float Yaw, float Long) { M.Items.push_back({ Name, X, Y, 0, Yaw, Long / 300.f, 1.f, 1.f, ETint::Blanc, Room }); };
			// le mur du fond de l'image, et ses fenêtres ; rien devant la caméra
			for (int j = 0; j < 9; ++j) Piece(j % 3 == 1 ? "western_mur_fenetre" : "western_mur", Lot + InHalf, Y0 + 2800.f / 9 * (j + 0.5f), 180.f, 2800.f / 9);
			const float Seg = 2 * InHalf / 6;
			for (int i = 0; i < 6; ++i)
			{
				const float X = Lot - InHalf + Seg * (i + 0.5f);
				Piece(i == DoorSlot ? "western_mur_porte" : "western_mur", X, Side * WallY, Side * 90.f, Seg);
				Piece(i % 3 == 1 ? "western_mur_fenetre" : "western_mur", X, Side * DeepY, Side * -90.f, Seg);
			}
			const float T = 42.f, X0 = Lot - InHalf, X1 = Lot + InHalf;
			Wall({ X1 + T, Y0 - T }, { X1 + T, Y1 + T }, WallHigh);
			Wall({ X0 - T, Y0 - T }, { X0 - T, Y1 + T }, 40.f);
			Wall({ X0 - T, Y0 - T }, { X1 + T, Y0 - T }, WallHigh);
			Wall({ X0 - T, Y1 + T }, { X1 + T, Y1 + T }, WallHigh);
			const float Door = Lot - InHalf + Seg * (DoorSlot + 0.5f);
			ArcMap::FGate& G = M.Gates[Room - 1];
			G.P = { Door, Side * Wide }; G.Yaw = -Side * 90.f; G.Z = 0; G.Front = { Door, Side * (Wide - 150.f) };
			M.Enter[Room] = { Door, Side * (WallY + 250.f) };
			M.Prize[Room] = { Door, Side * (WallY + 620.f) };
			Lantern(DoorSlot > 2 ? -500.f : 500.f, 45.f, 0.f);
			Yard(X0, X1, Y0, Y1);
		}
		/** Autour d'un intérieur, sous la ligne du plancher : la cour du bâtiment. Sans elle, l'image déborde sur un sable tout uni. */
		void Yard(float X0, float X1, float Y0, float Y1)
		{
			constexpr float Low = -24.f, Tile = 1100.f;
			const float MidX = (X0 + X1) * 0.5f, MidY = (Y0 + Y1) * 0.5f;
			for (int i = -3; i <= 2; ++i) for (int j = -3; j <= 3; ++j)
			{
				const float X = MidX + Tile * i, Y = MidY + Tile * j;
				if (std::fabs(X - MidX) + Tile / 2 < InHalf && std::fabs(Y - MidY) + Tile / 2 < (Y1 - Y0) / 2) continue; // tout entier sous le plancher
				Put("western_place", X, Y, 90.f * R.I(0, 3), 1.f, Low);
			}
			// une galerie de planches au pied du bâtiment, côté caméra
			for (int k = 0; k < 10; ++k) Put("western_trottoir", X0 - 105.f, Y0 + 280.f * (k + 0.5f), 0.f, 0.95f, Low);
			// rien de haut entre la caméra et la salle : ce qui traîne reste sous le genou, le reste est sur les côtés
			static const char* const Heap[] = { "western_foin", "western_caisses", "western_tonneau", "western_bagages", "western_abreuvoir" };
			static const char* const Wild[] = { "desert_cactus_1", "desert_cactus_2", "desert_cactus_3", "desert_rocher_1", "desert_rocher_2", "desert_rocher_3" };
			for (int k = 0; k < 6; ++k) Put(Heap[R.I(0, 4)], X0 - R.R(330.f, 620.f), Y0 + 2800.f / 6 * (k + R.R(0.2f, 0.8f)), R.R(0, 360), 0.9f, Low);
			for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 6; ++k)
			{
				const float X = X0 + 1900.f / 6 * (k + R.R(0.2f, 0.8f)), Y = s < 0 ? Y0 : Y1;
				if (k % 2) Put(Heap[R.I(0, 4)], X, Y + s * R.R(230.f, 420.f), R.R(0, 360), 1.f, Low);
				else Put(Wild[R.I(0, 5)], X, Y + s * R.R(560.f, 1100.f), R.R(0, 360), R.R(0.8f, 1.2f), Low);
			}
			for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 9; ++k) Put("western_palissade", X0 - 900.f + 300.f * k, (s < 0 ? Y0 : Y1) + s * 1350.f, s * -90.f, 1.f, Low);
		}
		void Lantern(float U, float D, float Turn)
		{
			In("western_applique", U, D, Facing(Turn), 1.f, 210.f);
			M.Candles.push_back(At(U, D));
		}
		float DoorU() const { return M.Gates[Room - 1].P.X - Lot; }
		/** Une place libre pour un meuble rond, loin de la porte et des autres. */
		bool Spot(float Rad, float Gap, float U0, float U1, float D0, float D1, float& U, float& D)
		{
			for (int k = 0; k < 60; ++k)
			{
				U = R.R(U0, U1); D = R.R(D0, D1);
				const FPt P = At(U, D);
				if (std::hypot(U - DoorU(), D - 200.f) < Rad + 380.f || !M.Free(P.X, P.Y, Rad + Gap)) continue;
				return true;
			}
			return false;
		}

		void SaloonIn()
		{
			// le comptoir et ses bouteilles au fond, le piano contre le mur, des tables à renverser au milieu
			InWall(520, 1000, 520, 2300, 105, 45);
			for (int k = 0; k < 5; ++k) In("western_comptoir", 520, 1130.f + 260.f * k, 180.f);
			for (int k = 0; k < 4; ++k) In("western_etagere", 900, 1160.f + 330.f * k, 180.f);
			for (int k = 0; k < 4; ++k) In("western_tabouret", 385, 1100.f + 340.f * k + R.R(-40, 40), R.R(0, 360));
			const float Piano = R.R(-450, 50);
			InWall(Piano - 75, 2745, Piano + 75, 2745, 118, 45);
			In("western_piano", Piano, 2740, Side * -90.f);
			for (int k = 0; k < 5; ++k)
			{
				float U, D;
				if (!Spot(112, 165, -780, 250, 380, 2450, U, D)) continue;
				InPost(U, D, 112, 80);
				In(k % 2 ? "western_table_2" : "western_table_1", U, D, R.R(0, 360));
			}
			// les armes se laissent à l'entrée : le râtelier est la première chose qu'on voit
			In("western_ratelier", DoorU() + (DoorU() < 100 ? 330.f : -330.f), 40, Facing(0));
			In("western_lustre", -100, 1500, 0, 1.f, 335.f);
			Lantern(900, 500, 90.f); Lantern(900, 2560, 90.f);
			// ceux qui étaient venus boire tranquillement : deux derrière le comptoir, deux au fond de la salle
			Who("citoyen_barman", 640, 1400, 34, true); Who("citoyen_mineur", 640, 1960, 34, true);
			Who("citoyenne_poule", 840, 2560, 34); Who("citoyen_dandy", 840, 740, 34);
		}

		void SheriffIn()
		{
			// trois cellules au fond, dont une grande ouverte ; le bureau, les avis de recherche
			const int Open = R.I(0, 2);
			for (int k = 0; k < 3; ++k)
			{
				const float D = 900.f + 640.f * k;
				In(k == Open ? "western_cellule_ouverte" : "western_cellule", 780, D, 180.f);
				// le shérif est enfermé dans son propre poste : sa grille est ouverte, il n'ose sortir qu'une fois les bandits partis
				if (k == Open) Who("sherif", 715, D, 0, false, 185);
				else if (k == (Open ? 0 : 1)) Who("sherif_adjoint", 700, D + 40.f, 0);
			}
			InWall(790, 720, 790, 2340, 300, 165); // les cellules ne sont qu'un décor : on n'y entre pas
			float U, D;
			const float Desk = R.R(1300, 1900);
			InWall(60, Desk - 95, 60, Desk + 95, 80, 60);
			In("western_bureau", 60, Desk, 180.f);
			In("western_avis", R.R(-300, 200), 2775, Side * -90.f, 1.f, 110.f);
			In("western_avis", 925, 2650, 180.f, 0.85f, 120.f);
			In("western_ratelier", 920, 300, 180.f);
			for (int k = 0; k < 3; ++k) if (Spot(62, 165, -780, 380, 500, 2550, U, D)) { InPost(U, D, 62, 95); In(k ? "western_tonneau" : "western_poele", U, D, R.R(150, 210)); }
			Lantern(925, 420, 90.f); Lantern(-300, 2770, 180.f);
		}

		void CoffinsIn()
		{
			// des cercueils debout au fond (ils s'ouvriront), d'autres sur des tréteaux
			for (int k = 0; k < 6; ++k) { const float D = 520.f + 370.f * k + R.R(-30, 30); In(k % 3 == 1 ? "western_cercueil_ouvert" : "western_cercueil", 880, D, 180.f); }
			InWall(890, 380, 890, 2520, 230, 50);
			for (int k = 0; k < 4; ++k)
			{
				float U, D;
				if (!Spot(135, 165, -720, 450, 480, 2500, U, D)) continue;
				const float Turn = R.Chance(0.5f) ? 90.f : 0.f;
				// un cercueil est long : deux ronds plutôt qu'un gros
				const FPt P = At(U, D);
				for (int s = -1; s <= 1; s += 2) Post(P.X + (Turn > 0 ? 0.f : s * 62.f), P.Y + (Turn > 0 ? s * 62.f : 0.f), 60, 85);
				Put("western_treteaux", P.X, P.Y, Turn + 90.f);
			}
			In("western_couronne", 0, 2770, Side * -90.f, 1.f, 150.f);
			Lantern(925, 340, 90.f); Lantern(925, 2620, 90.f); Lantern(-450, 2770, 180.f);
		}

		void BankIn()
		{
			// le guichet coupe le fond en deux, ouvert aux deux bouts ; le coffre-fort est derrière
			InWall(250, 700, 250, 1950, 112, 40);
			for (int k = 0; k < 4; ++k) In("western_guichet", 250, 855.f + 312.f * k, 180.f);
			M.Vault = { At(740, 1330), 180.f };
			InPost(740, 1330, 95, 118);
			In("western_or", 780, 1090, 170); In("western_or", 760, 1590, 200, 0.8f);
			for (int k = 0; k < 4; ++k)
			{
				float U, D;
				if (!Spot(70, 165, -780, 60, 450, 2550, U, D)) continue;
				InPost(U, D, 70, 90);
				In(k % 2 ? "western_tonneau" : "western_caisses", U, D, R.R(0, 360));
			}
			In("western_avis", 925, 2500, 180.f, 0.85f, 120.f);
			Lantern(925, 500, 90.f); Lantern(925, 2250, 90.f);
		}

		void StoreIn()
		{
			// des rayons au mur ; le milieu est au marchand
			for (int k = 0; k < 4; ++k) In("western_rayon", 885, 520.f + 590.f * k, 180.f);
			InWall(905, 230, 905, 2580, 200, 45);
			for (int k = 0; k < 2; ++k) In("western_rayon", -450.f + 700.f * k, 2735, Side * -90.f);
			InWall(-930, 2750, 560, 2750, 200, 45);
			In("western_tonneau", -860, 2600, 200); InPost(-860, 2600, 55, 90);
			In("western_caisses", -830, 300 + R.R(0, 60), 160); InPost(-830, 330, 75, 90);
			Lantern(925, 170, 90.f); Lantern(925, 2660, 90.f);
			M.Stairs = Threshold(M, Room);
		}

		// ----- La rue -----
		void Front(const FFront& F, float X, float S)
		{
			Put(F.Model, X, S * Wide, -S * 90.f);
			// le trottoir de planches, par morceaux de trois mètres
			const int K = std::max(2, int(F.Long / 300.f + 0.5f));
			for (int i = 0; i < K; ++i) M.Items.push_back({ "western_trottoir", X - F.Long / 2 + F.Long / K * (i + 0.5f), S * (Wide - 100.f), 0, -S * 90.f, F.Long / K / 300.f, 1, 1, ETint::Blanc, Street });
			if (F.Sign) Put(F.Sign, X + 0.36f * F.Long, S * Wide, -S * 90.f, 1.f, 330.f);
		}

		void Rows()
		{
			for (int s = 0; s < 2; ++s)
			{
				const float S = s ? 1.f : -1.f;
				float From = South - 60.f;
				for (int L = 0; L <= Lots; ++L)
				{
					const int Rm = L < Lots ? M.Lots[s][L] : 0;
					const float Long = Rm ? Fronts[Rm].Long : 0.f;
					const float To = L == Lots ? Square - 20.f : Rm ? M.Gates[Rm - 1].P.X - Long / 2 : -1e9f;
					if (L < Lots && !Rm)
					{
						// le terrain sans intérieur : l'église, dont le clocher se voit de loin
						const float X = LotX(L);
						Fill(From, X - Church.Long / 2, S);
						Front(Church, X, S);
						From = X + Church.Long / 2;
						continue;
					}
					Fill(From, To, S);
					if (!Rm) break;
					Front(Fronts[Rm], M.Gates[Rm - 1].P.X, S);
					From = To + Long;
				}
			}
		}
		int LastFill = -1;
		/** Bouche un trou entre deux façades : d'autres façades, puis des ruelles par où l'on voit le désert. */
		void Fill(float X0, float X1, float S)
		{
			std::vector<FFront> Took;
			float Room_ = X1 - X0 - 60.f;
			for (int k = 0; k < 12; ++k)
			{
				const int I = R.I(0, int(sizeof(Fillers) / sizeof(Fillers[0])) - 1);
				if (I == LastFill || Fillers[I].Long > Room_) continue;
				Took.push_back(Fillers[I]); Room_ -= Fillers[I].Long + 40.f; LastFill = I;
			}
			Room_ = X1 - X0; for (const FFront& F : Took) Room_ -= F.Long;
			const float Gap = Room_ / (Took.size() + 1);
			float X = X0;
			for (size_t k = 0; k <= Took.size(); ++k)
			{
				if (Gap > 130.f) Alley(X + Gap / 2, Gap, S);
				if (k == Took.size()) break;
				X += Gap;
				Front(Took[k], X + Took[k].Long / 2, S);
				X += Took[k].Long;
			}
		}
		void Alley(float X, float Gap, float S)
		{
			M.Items.push_back({ "western_palissade", X, S * (Wide + 40.f), 0, -S * 90.f, Gap / 300.f, 1, 1, ETint::Blanc, Street });
			if (Gap > 260.f) Put(R.Chance(0.5f) ? "desert_cactus_1" : "desert_cactus_3", X + R.R(-40, 40), S * (Wide + 330.f), R.R(0, 360), 1.1f);
			M.Nooks.push_back({ X, S * (Wide + 170.f) });
		}

		/** Est-ce loin des portes, de l'arrivée et du quai ? */
		bool Clear(float X, float Y, float Rad) const
		{
			for (const ArcMap::FGate& G : M.Gates) if (std::hypot(G.Front.X - X, G.Front.Y - Y) < Rad + 330.f) return false;
			return std::hypot(M.Hero.X - X, M.Hero.Y - Y) > Rad + 420.f && std::hypot(BoardX - X, BoardY - Y) > Rad + 480.f && M.Free(X, Y, Rad + 165.f);
		}
		void StreetProps()
		{
			// au bord des trottoirs : de quoi se cacher et de quoi vivre ; le milieu reste vide
			struct FProp { const char* Name; float Rad, High; int Count; float Y0, Y1; float Turn; };
			const FProp Props[] = {
				{ "western_abreuvoir", 118, 70, 3, 640, 760, 90 }, { "western_attache", 105, 90, 3, 660, 780, 90 }, { "western_chariot", 170, 112, 2, 380, 640, 0 },
				{ "western_foin", 95, 100, 3, 420, 780, 0 }, { "western_tonneau", 48, 95, 5, 600, 790, 0 }, { "western_caisses", 75, 95, 4, 560, 780, 0 } };
			for (const FProp& P : Props) for (int k = 0; k < P.Count; ++k) for (int Try = 0; Try < 40; ++Try)
			{
				const float X = R.R(South + 700, Square - 100), S = R.Chance(0.5f) ? 1.f : -1.f, Y = S * R.R(P.Y0, P.Y1);
				if (!Clear(X, Y, P.Rad)) continue;
				Post(X, Y, P.Rad, P.High);
				Put(P.Name, X, Y, P.Turn > 0 ? -S * 90.f : R.R(0, 360));
				break;
			}
			// la place : le château d'eau, les bagages, une charrette
			Post(2900, 2330, 150, 400); Put("western_chateau_eau", 2900, 2330, 200);
			for (const FPt P : { FPt{ 3330, 1250 }, FPt{ 3320, -330 }, FPt{ 2650, 1500 } })
			{
				const float X = P.X + R.R(-90, 60), Y = P.Y + R.R(-120, 120);
				Post(X, Y, 80, 95); Put("western_bagages", X, Y, R.R(140, 220));
			}
		}
		void Station()
		{
			Put("western_gare", 2950, SquareL, 90.f);
			for (int k = 0; k < 12; ++k) Put("western_quai", Platform - 190.f, SquareL + 200.f + 400.f * k, 180.f);
			// de l'autre côté de la voie : le bâtiment, sa verrière et sa tour, qu'on voit depuis l'entrée du village
			Put("western_grande_gare", HallX, HallY, 180.f);
			for (int k = 0; k < 8; ++k) Put("western_quai", HallX - 190.f, HallY + 400.f * (k - 3.5f), 0.f);
			Put("western_marchepied", 3735, BoardY, 180.f);
			Put("western_semaphore", 3700, 1750, 180.f);
			Put("western_fanal", Platform - 60, BoardY - 420, 180.f); Put("western_fanal", Platform - 60, BoardY + 420, 180.f);
			M.Candles.push_back({ Platform - 60, BoardY - 420 }); M.Candles.push_back({ Platform - 60, BoardY + 420 });
			Post(Platform - 60, BoardY - 420, 25, 110); Post(Platform - 60, BoardY + 420, 25, 110);
		}
		void Ground()
		{
			for (int i = -1; i < 7; ++i) Put("western_rue", South + 1100.f * (i + 0.5f), 0, i & 1 ? 90.f : 270.f);
			for (int i = 0; i < 2; ++i) for (int j = -2; j <= 2; ++j) Put("western_place", 4050.f - 1100.f * (i + 0.5f), 300.f + 1100.f * j, 90.f * R.I(0, 3));
		}
		/** Le désert tout autour, visible de partout : même dans un bâtiment, on n'est jamais dans une boîte noire. */
		void Land()
		{
			auto Far = [&](const char* Name, float X, float Y, float Z, float Yaw, float S) { M.Items.push_back({ Name, X, Y, Z, Yaw, S, S, S, ETint::Blanc, ArcMap::Always }); };
			Far("western_desert", 0, 0, 0, 90, 1.f);
			Far("desert_ciel", 0, 0, -2500, 90, 1.3f);
			static const char* const Buttes[] = { "desert_butte_1", "desert_butte_2", "desert_butte_3" };
			for (int k = 0; k < 7; ++k)
			{
				// un arc derrière la gare : une grande butte au bout de la rue, les autres de plus en plus loin
				const float A = (k - 3) * 0.33f + (k > 2 ? 0.17f : 0.f) + R.R(-0.09f, 0.09f), D = k == 3 ? R.R(12500, 14000) : R.R(13000, 18500);
				Far(Buttes[R.I(0, 2)], std::cos(A) * D, std::sin(A) * D, -120, R.R(0, 360), k == 3 ? R.R(2.f, 2.5f) : R.R(1.2f, 2.1f));
			}
			static const char* const Cactus[] = { "desert_cactus_1", "desert_cactus_2", "desert_cactus_3" };
			static const char* const Rocks[] = { "desert_rocher_1", "desert_rocher_2", "desert_rocher_3" };
			for (int k = 0; k < 14; ++k)
			{
				const float Y = R.R(-6500, 6500), X = R.R(std::fabs(Y - HallY) < 1700.f ? 6300.f : 5300.f, 8200);
				Far(k % 2 ? Rocks[k % 3] : Cactus[R.I(0, 2)], X, Y, -50, R.R(0, 360), k % 2 ? R.R(1.f, 2.2f) : R.R(1.2f, 1.8f));
			}
		}
		void Rails()
		{
			for (int k = -15; k <= 15; ++k) Put("train_voie", RailX, k * 520.f, 90.f, 1.3f, RailZ);
			for (int k = -3; k <= 3; ++k) Put("desert_poteau", RailX + 2100, k * 1500.f + 700, 90.f, 1.3f, -60.f);
		}
		/** Une brique de couleur, une seule par village, et jamais au milieu du chemin. */
		void Secret()
		{
			switch (R.I(0, 3))
			{
			case 0: Put("brique_1x1", 2905, 2470, 25, 1.f, -6.f); break;                       // au pied du château d'eau, derrière
			case 1: { const ArcMap::FGate& G = M.Gates[R.I(0, 4)]; Put("brique_1x1", G.P.X - 390, G.P.Y * 0.945f, 40, 0.9f, -9.f); break; } // sous une planche du trottoir
			case 2: Put("brique_2x2", South + 40, R.Chance(0.5f) ? 960.f : -960.f, 70, 0.9f, -22.f); break; // derrière soi, au départ
			default: Put("brique_2x2", 2380, SquareL + 60, 15, 0.8f, -14.f); break;              // au coin de la gare
			}
		}

		void Plan()
		{
			using namespace ArcMap;
			M.Kind = EKind::Village;
			M.Hx = M.Hy = Half; M.Cut = 0;
			for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j) M.Cells[i][j] = ECell::Vide;
			for (auto& S : M.Lots) for (int& L : S) L = 0;

			// ----- Qui est où : le saloon et le shérif jamais face à face, rien d'important au tout début -----
			int Order[6] = { Saloon, Sheriff, Coffins, Bank, Store, 0 };
			do for (int k = 5; k > 0; --k) std::swap(Order[k], Order[R.I(0, k)]);
			while (Order[0] == 0 || Order[3] == 0 || Order[5] * Order[2] == 0 || Facing2(Order));
			for (int k = 0; k < 6; ++k) M.Lots[k / 3][k % 3] = Order[k];

			// ----- La rue et la place -----
			Room = Street;
			M.Hero = { South + 420, 0 };
			M.Box[Street] = { South, Platform, SquareL, SquareR, 0 };
			Floor(South, Square, -Wide, Wide);
			Floor(Square, Platform, SquareL, SquareR);
			const float T = 42.f;
			for (int s = -1; s <= 1; s += 2)
			{
				const float End = s < 0 ? SquareL : SquareR;
				Wall({ South - T, s * (Wide + T) }, { Square - T, s * (Wide + T) }, WallHigh);
				Wall({ Square - T, s * (Wide + T) }, { Square - T, End + s * T }, WallHigh);
				Wall({ Square - T, End + s * T }, { Platform + T, End + s * T }, WallHigh);
			}
			Wall({ South - T, -Wide - T }, { South - T, Wide + T }, 60.f);
			Wall({ Platform + T, SquareL - T }, { Platform + T, SquareR + T }, WallHigh);
			Enter0();

			for (int s = 0; s < 2; ++s) for (int L = 0; L < Lots; ++L)
			{
				Room = M.Lots[s][L];
				if (!Room) continue;
				Side = s ? 1.f : -1.f; Lot = LotX(L);
				Shell(R.I(1, 4));
				switch (Room)
				{
				case Saloon: SaloonIn(); break;
				case Sheriff: SheriffIn(); break;
				case Coffins: CoffinsIn(); break;
				case Bank: BankIn(); break;
				default: StoreIn(); break;
				}
			}
			Room = Street;
			Ground();
			Rows();
			Station();
			Rails();
			Land();
			StreetProps();
			Secret();
			M.Exit = M.Loot = M.Chest = M.Boss = M.Pool = { BoardX, BoardY };
			M.ExitX = 230; M.ExitY = 330;
			Spawns();
		}
		static bool Facing2(const int* O) { for (int k = 0; k < 3; ++k) if (O[k] + O[k + 3] == Saloon + Sheriff && O[k] * O[k + 3] == Saloon * Sheriff) return true; return false; }
		void Enter0() { M.Enter[Street] = M.Hero; M.Prize[Street] = { 0, 0 }; }

		void Spawns()
		{
			// dans la rue : devant les ruelles et au coin des façades ; dedans : loin de la porte
			for (float X = South + 1300; X < Platform - 100; X += 420) for (int s = -1; s <= 1; s += 2)
			{
				const float Y = s * (X > Square ? 1300.f : Wide - 110.f);
				if (M.Free(X, Y, 90.f)) M.Spawns.push_back({ X, Y });
			}
			for (int k = 1; k < ArcMap::Rooms; ++k)
			{
				const ArcMap::FRect& B = M.Box[k];
				for (float X = B.X0 + 150; X < B.X1 - 100; X += 230) for (float Y = B.Y0 + 150; Y < B.Y1 - 100; Y += 230)
					if (std::hypot(X - M.Enter[k].X, Y - M.Enter[k].Y) > 1000.f && M.Free(X, Y, 90.f)) M.Spawns.push_back({ X, Y });
			}
		}

		/** Dans chaque salle, toute place libre se rejoint à pied, pour chaque taille de corps. */
		bool Linked(int* Where = nullptr) const
		{
			for (int k = 0; k < ArcMap::Rooms; ++k)
			{
				const ArcMap::FRect& B = M.Box[k];
				for (const float Rad : { 78.f, 45.f, 32.f })
				{
					const float Step = Rad > 70.f ? 100.f : 50.f;
					const int W = int((B.X1 - B.X0) / Step), H = int((B.Y1 - B.Y0) / Step);
					std::vector<char> Open(W * H);
					int Total = 0, First = -1;
					for (int i = 0; i < W; ++i) for (int j = 0; j < H; ++j)
					{
						const float X = B.X0 + (i + 0.5f) * Step, Y = B.Y0 + (j + 0.5f) * Step;
						if (!M.Free(X, Y, Rad) || RoomAt(M, X, Y) != k) continue;
						Open[i * H + j] = 1; ++Total;
						if (std::hypot(X - M.Enter[k].X, Y - M.Enter[k].Y) < Step) First = i * H + j;
					}
					if (First < 0) { if (Where) *Where = -k; return false; }
					std::vector<int> Q{ First };
					Open[First] = 0;
					int Seen = 0;
					while (!Q.empty())
					{
						const int a = Q.back(); Q.pop_back(); ++Seen;
						const int i = a / H, j = a % H;
						const int Next[4] = { i > 0 ? a - H : a, i + 1 < W ? a + H : a, j > 0 ? a - 1 : a, j + 1 < H ? a + 1 : a };
						for (const int b : Next) if (Open[b]) { Open[b] = 0; Q.push_back(b); }
					}
					if (Seen != Total) { if (Where) *Where = k * 100 + int(Rad); return false; }
				}
			}
			return true;
		}
	};

	inline void Plan(FMap& Out, unsigned Seed)
	{
		for (unsigned Try = 0;; ++Try)
		{
			Out = FMap();
			FPlanner P(Out, Seed * 7919u + Try * 31u + 17u);
			P.Plan();
			if (P.Linked() || Try > 60) return;
		}
	}
}
