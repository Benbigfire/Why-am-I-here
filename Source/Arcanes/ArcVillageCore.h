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

	/** La mise en scène d'un bâtiment (AArcGameState::VillageScene). Show : ils ne nous ont pas vus ; Stare : ils nous regardent. */
	enum EScene { SceneNone = 0, SceneShow, SceneStare };
	/** Où l'on en est (AArcGameState::VillageStep). */
	enum EStep { StepArrive, StepFree, StepTrain, StepBoard }; // embuscade ; bâtiments au choix ; train à quai, dernier guet-apens ; on embarque

	// ----- Mesures -----
	/** LE NOM DU VILLAGE, le seul endroit où le changer. Affiché en arrivant ; la pancarte de l'entrée le lit aussi (Art/source/village.py, à réexporter : entree). */
	constexpr const char* TownName = "Chicout Town";
	constexpr float GateX = -4160.f, GateHalf = 640.f; // le portail de l'entrée : ses deux poteaux
	constexpr float GateLow = 510.f, GateHigh = 790.f; // sa pancarte, du bas au haut
	constexpr float Wide = 1100.f;        // demi-largeur de la rue
	constexpr float South = -4200.f;      // l'entrée du village
	constexpr float Square = 2300.f;      // la rue s'ouvre sur la place de la gare
	constexpr float Platform = 3600.f;    // bord du quai
	constexpr float SquareL = -2000.f, SquareR = 2600.f;
	constexpr float RailX = 4165.f;       // la voie, en travers au bout de la rue : les wagons font 520 de demi-largeur
	constexpr float RailZ = -20.f;        // la voie est au niveau du quai : on voit les roues, et on monte dans la voiture par un escalier
	constexpr float LotLong = 2100.f;     // un terrain le long de la rue
	constexpr int Lots = 3;               // par côté
	constexpr float WallY = 1300.f, DeepY = 3500.f; // l'intérieur d'un bâtiment : du mur de la porte au mur du fond
	constexpr float InHalf = 950.f;       // demi-largeur d'un intérieur, le long de la rue
	constexpr float Deep = DeepY - WallY;      // assez petit pour être plein, assez grand pour s'y battre
	constexpr float WallHigh = 330.f;
	constexpr int Cells = 2;              // les cellules du shérif
	constexpr float CellU = 690.f;        // leurs grilles, depuis le milieu de la salle
	constexpr float BumpReach = 70.f;     // on l'a bousculé
	constexpr float BarReach = 190.f;     // d'où l'on peut commander à boire
	constexpr float CellReach = 190.f;    // d'où l'on peut les ouvrir
	constexpr float SeatUp = 20.f, StoolUp = 50.f; // assis sur une chaise, sur un tabouret : de combien le corps monte
	// La banque : la grande porte ronde de la chambre forte, au milieu de sa façade
	constexpr float CounterU = -110.f;    // les guichets
	constexpr float VaultU = 420.f, VaultD = 1230.f, VaultHalf = 470.f; // la façade, et la moitié de sa largeur ; la salle va jusqu'au mur du fond
	constexpr float VaultWay = 135.f;     // la moitié du passage
	constexpr float SafeReach = 230.f;    // un petit coffre s'ouvre quand un héros est à cette distance
	inline float CellD(int K) { return 1255.f + 630.f * K; }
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
	inline FPt CoffinSpot(const FMap& M, int K) { return { M.Box[Coffins].X0 + InHalf + 700.f, SideOf(M, Coffins) * (WallY + 330.f + 310.f * (K % 6)) }; }

	/** Le milieu de la grille de la cellule K, au pied des barreaux. */
	inline FPt CellSpot(const FMap& M, int K) { return { M.Box[Sheriff].X0 + InHalf + CellU, SideOf(M, Sheriff) * (WallY + CellD(K)) }; }

	/** Un plan de la petite cinématique d'entrée : de l'œil et du point visé, au début et à la fin. Points du monde, en cm ; champ en degrés. */
	struct FShot { float Time; float From[3], To[3], LookFrom[3], LookTo[3]; float Fov0, Fov1, Glide; };
	/** Dans les plans, quand ils nous remarquent (secondes). */
	inline float SeenAt(int Room) { return Room == Saloon ? 6.1f : Room == Bank ? 8.4f : 6.3f; }
	/** Les plans d'une salle, dans l'ordre. L'œil ne passe jamais derrière un mur, ni du côté de la caméra du jeu en regardant vers -X. */
	inline std::vector<FShot> Shots(const FMap& M, int Room)
	{
		const float Lot = M.Box[Room].X0 + InHalf, Side = SideOf(M, Room), Door = M.Gates[Room - 1].P.X - Lot;
		std::vector<FShot> Out;
		struct FEye { float U, D, Z; };
		auto Add = [&](float Time, FEye A, FEye B, FEye L0, FEye L1, float F0, float F1, float Glide = 0.f)
		{
			auto X = [&](const FEye& E, float* P) { P[0] = Lot + E.U; P[1] = Side * (WallY + E.D); P[2] = E.Z; };
			FShot S{}; S.Time = Time; X(A, S.From); X(B, S.To); X(L0, S.LookFrom); X(L1, S.LookTo); S.Fov0 = F0; S.Fov1 = F1; S.Glide = Glide;
			Out.push_back(S);
		};
		switch (Room)
		{
		case Saloon:
			Add(2.6f, { 190, 1640, 150 }, { 130, 1480, 140 }, { 450, 1200, 125 }, { 460, 1170, 125 }, 52, 46);        // le long du bar : les deux soûls, le barman
			Add(2.1f, { -860, 1950, 330 }, { -820, 1800, 280 }, { 0, 950, 60 }, { -40, 900, 70 }, 62, 52);          // toute la salle, bruyante
			Add(1.4f, { Door - 330, 800, 150 }, { Door - 280, 720, 140 }, { Door, 200, 95 }, { Door, 200, 95 }, 46, 40); // la porte s'ouvre : c'est nous
			Add(2.4f, { Door - 20, 60, 255 }, { Door - 20, 130, 235 }, { 0, 1150, 70 }, { 0, 1150, 80 }, 64, 46);   // dans notre dos : tous nous regardent
			break;
		case Sheriff:
			Add(2.5f, { -400, 1000, 190 }, { -300, 1060, 165 }, { 100, 1235, 90 }, { 100, 1235, 95 }, 50, 42);        // trois qui remplissent leur sac
			Add(2.2f, { 270, 990, 175 }, { 270, 1610, 170 }, { 690, 1230, 105 }, { 690, 1850, 105 }, 54, 50);       // d'une cellule à l'autre : les shérifs en joue
			Add(1.6f, { -900, 1660, 165 }, { -850, 1610, 150 }, { -530, 1440, 85 }, { -530, 1440, 90 }, 50, 38);    // celui qui dort
			Add(1.9f, { Door - 120, 40, 350 }, { Door - 60, 300, 300 }, { 90, 1230, 90 }, { 90, 1230, 100 }, 50, 34); // ils nous voient
			break;
		case Bank:
			Add(2.6f, { 290, 330, 270 }, { 260, 430, 235 }, { 165, 1130, 95 }, { 165, 1130, 100 }, 62, 52);           // tout le hold-up d'un coup : les guichets d'un côté, la grande porte ronde de l'autre
			Add(1.9f, { 330, 640, 190 }, { 290, 690, 170 }, { 60, 990, 85 }, { 60, 990, 90 }, 56, 48);              // les deux qui vident les tiroirs
			Add(2.1f, { 325, 830, 175 }, { 330, 900, 155 }, { 250, 1265, 100 }, { 255, 1265, 105 }, 56, 46);      // la dynamite sur la grande porte
			Add(1.6f, { 250, 1800, 190 }, { 290, 1820, 175 }, { 650, 1990, 95 }, { 680, 1990, 95 }, 52, 44);       // le directeur, sous son bureau
			Add(1.9f, { 270, 430, 215 }, { 245, 510, 190 }, { 130, 1080, 90 }, { 130, 1080, 100 }, 62, 50);          // les mêmes, stupéfaits
			break;
		default: break;
		}
		return Out;
	}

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

		// ----- Intérieurs : U le long de la rue, de -950 (vers la caméra) à 950 ; D depuis le mur de la porte, de 0 à Deep -----
		FPt At(float U, float D) const { return { Lot + U, Side * (WallY + D) }; }
		/** Yaw d'un objet qui regarde l'axe D (vers le fond du bâtiment) quand Turn = 0, la caméra quand Turn = 90. */
		float Facing(float Turn) const { return Side > 0 ? 90.f + Turn : -90.f - Turn; }
		void In(const char* Name, float U, float D, float Yaw, float S = 1.f, float Z = 0.f) { const FPt P = At(U, D); Put(Name, P.X, P.Y, Yaw, S, Z); }
		void InPost(float U, float D, float Rad, float High) { const FPt P = At(U, D); Post(P.X, P.Y, Rad, High); }
		/** Quelqu'un debout, tourné vers la caméra. Rad : la place qu'il prend, 0 s'il est derrière un mur. */
		void Who(const char* Model, float U, float D, float Rad, bool bLow = false, float Forward = 0.f, int Cell = -1)
		{
			if (Rad > 0.f) InPost(U, D, Rad, 100);
			M.Guests.push_back({ Model, At(U, D), At(U - Forward, D), 180.f, Room, bLow, Cell });
		}
		/** Quelqu'un de la mise en scène, tourné vers le point LookU, LookD. Up : la hauteur où il est assis. */
		void Play(const char* Model, float U, float D, float LookU, float LookD, ArcMap::EAct Act, int Foe, float Up = 0.f)
		{
			const FPt P = At(U, D), L = At(LookU, LookD);
			M.Cast.push_back({ Model, P, std::atan2(L.Y - P.Y, L.X - P.X) * 57.29578f, Up, Room, Act, Foe });
		}
		void InWall(float U0, float D0, float U1, float D1, float High, float T) { Wall(At(U0, D0), At(U1, D1), High, T); }

		void Shell(int DoorSlot)
		{
			const float Y0 = std::min(Side * WallY, Side * DeepY), Y1 = std::max(Side * WallY, Side * DeepY);
			M.Box[Room] = { Lot - InHalf, Lot + InHalf, Y0, Y1, 0 };
			Floor(Lot - InHalf, Lot + InHalf, Y0, Y1);
			// chaque bâtiment a ses murs ; la banque est carrelée
			static const char* const Plain[] = { "", "western_mur_saloon", "western_mur_sherif", "western_mur_pompes", "western_mur_banque", "western_mur_magasin" };
			static const char* const Window[] = { "", "western_mur_saloon_fenetre", "western_mur_sherif_fenetre", "western_mur_pompes_fenetre", "western_mur_banque_fenetre", "western_mur_magasin_fenetre" };
			static const char* const Way[] = { "", "western_mur_saloon_porte", "western_mur_sherif_porte", "western_mur_pompes_porte", "western_mur_banque_porte", "western_mur_magasin_porte" };
			auto Piece = [&](const char* Name, float X, float Y, float Yaw, float SX, float SY = 1.f) { M.Items.push_back({ Name, X, Y, 0, Yaw, SX, SY, 1.f, ETint::Blanc, Room }); };
			constexpr int Tiles = 6;
			for (int i = 0; i < 5; ++i) for (int j = 0; j < Tiles; ++j) Piece(Room == Bank ? "western_carrelage" : "western_parquet", Lot - InHalf + 380.f * (i + 0.5f), Y0 + Deep / Tiles * (j + 0.5f), Room != Bank && R.Chance(0.5f) ? 0.f : 180.f, Deep / Tiles / 400.f);
			// le mur du fond de l'image ; rien devant la caméra
			for (int j = 0; j < 7; ++j) Piece(j % 3 == 1 && Room != Bank && Room != Store ? Window[Room] : Plain[Room], Lot + InHalf, Y0 + Deep / 7 * (j + 0.5f), 180.f, Deep / 7 / 300.f);
			const float Seg = 2 * InHalf / 6;
			for (int i = 0; i < 6; ++i)
			{
				const float X = Lot - InHalf + Seg * (i + 0.5f);
				Piece(i == DoorSlot ? Way[Room] : Plain[Room], X, Side * WallY, Side * 90.f, Seg / 300.f);
				Piece(i == 0 || i == 5 ? Window[Room] : Plain[Room], X, Side * DeepY, Side * -90.f, Seg / 300.f);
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
			for (int k = 0; k < 8; ++k) Put("western_trottoir", X0 - 105.f, Y0 + Deep / 8 * (k + 0.5f), 0.f, 0.95f, Low);
			// rien de haut entre la caméra et la salle : ce qui traîne reste sous le genou, le reste est sur les côtés
			static const char* const Heap[] = { "western_foin", "western_caisses", "western_tonneau", "western_bagages", "western_abreuvoir" };
			static const char* const Wild[] = { "desert_cactus_1", "desert_cactus_2", "desert_cactus_3", "desert_rocher_1", "desert_rocher_2", "desert_rocher_3" };
			for (int k = 0; k < 6; ++k) Put(Heap[R.I(0, 4)], X0 - R.R(330.f, 620.f), Y0 + Deep / 6 * (k + R.R(0.2f, 0.8f)), R.R(0, 360), 0.9f, Low);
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

		// Un meuble mural se colle au mur ou à son voisin ; un meuble au milieu laisse deux mètres autour de lui : jamais un recoin où rester coincé.
		void OnFar(const char* Name, float U, float Z = 0.f, float S = 1.f) { In(Name, U, Deep, Side * -90.f, S, Z); }
		/** Meuble contre le mur du fond du bâtiment, de U0 à U1. */
		void FarBlock(float U0, float U1, float High, float T = 45.f) { InWall(U0 + T, Deep - T, U1 - T, Deep - T, High, T); }
		/** Meuble contre le mur du fond de l'image, de D0 à D1. */
		void BackBlock(float D0, float D1, float High, float T = 45.f) { InWall(InHalf - T, D0 + T, InHalf - T, D1 - T, High, T); }

		static constexpr float Glow = 660.f; // un lustre pend près du mur du fond : plus en avant, il passerait devant les héros
		/** Le mur de la porte, au-dessus des têtes : un cadre par pan libre. */
		void Frames(const char* A, const char* B, float ZA, float ZB, float S = 1.f)
		{
			int k = 0;
			for (const float U : { -790.f, -475.f, -158.f, 158.f, 475.f }) if (std::fabs(U - DoorU()) > 250.f) { const bool bA = k++ % 2 == 0; In(bA ? A : B, U, 2, Facing(0), S, bA ? ZA : ZB); }
		}
		/** Au pied de la caméra : ce qui traîne, bas, contre le bord. */
		void Clutter(const char* A, const char* B, float D0, float D1)
		{
			for (float D = D0; D < D1; D += R.R(210, 330))
			{
				const bool bA = R.Chance(0.5f);
				const FPt P = At(-885, D);
				if (!M.Free(P.X, P.Y, 40.f)) continue;
				InPost(-885, D, 55, 70); In(bA ? A : B, -885, D, R.R(150, 210), 0.9f);
			}
		}

		void SaloonIn()
		{
			// le comptoir, ses bouteilles et ses tonneaux au fond de l'image
			In("western_tapis_rond", -470, 1230, R.R(0, 360), 1.4f);
			InWall(520, 695, 520, 1905, 105, 45);
			for (int k = 0; k < 5; ++k) In("western_comptoir", 520, 780.f + 260.f * k, 180.f);
			for (int k = 0; k < 4; ++k) In("western_etagere", 940, 815.f + 330.f * k, 180.f);
			BackBlock(660, 1965, 230, 22);
			for (int k = 0; k < 4; ++k) In("western_tabouret", 400, k == 1 ? 1130.f : k == 2 ? 1330.f : 780.f + 330.f * k + R.R(-40, 40), R.R(0, 360));
			In("western_trophee", 940, 470, 180.f, 1.2f, 170.f);
			FarBlock(690, 910, 200, 48); In("western_tonneaux_bar", 800, Deep - 5, Side * -90.f);
			// la scène, son rideau et son piano : quelqu'un y chante
			const float Stage = -330.f;
			InWall(Stage - 150, Deep - 100, Stage + 150, Deep - 100, 60, 100);
			OnFar("western_scene", Stage);
			In("western_piano", Stage + 95, Deep - 45, Side * -90.f, 0.95f, 32.f);
			Who("citoyenne_poule", Stage - 90, Deep - 125, 0, true);
			// le billard et les tables : de quoi se cacher et de quoi casser
			const float PoolU = -470.f, PoolD = 1230.f;
			M.Billard = { At(PoolU, PoolD), 180.f, 85.f };
			InWall(PoolU, PoolD - 60, PoolU, PoolD + 60, 90, 75); In("western_billard", PoolU, PoolD, 180.f);
			M.Bar[0] = At(520, 700); M.Bar[1] = At(520, 1900);
			// tout le monde se connaît : ça boit, ça joue, ça parle fort (ArcTroupe)
			static const char* const Folk[] = { "citoyen_mineur", "citoyen_fermier", "citoyenne_vachere", "citoyen_croquemort", "citoyen_cuisinier", "citoyenne_mamie" };
			int Who_ = R.I(0, 5), Seated = 0;
			float U, D;
			for (int k = 0; k < 5; ++k)
			{
				if (!Spot(112, 165, -780, 270, 380, 1850, U, D)) continue;
				InPost(U, D, 112, 80);
				const float Turn = R.R(0, 360);
				const int Set = int(M.Tables.size()) % 2;
				In(Set ? "western_table_2" : "western_table_1", U, D, Turn);
				M.Tables.push_back({ At(U, D), Turn, 80.f });
				// une personne par chaise debout ; leurs angles sont ceux des chaises des deux modèles (Art/source/village.py)
				static const float Chairs[2][3] = { { -23.f, -143.f, 108.f }, { -6.4f, 93.4f, 999.f } };
				for (int c = 0; c < 3 && Seated < 10; ++c)
				{
					if (Chairs[Set][c] > 900.f) continue;
					const float A = (Turn - 90.f + Chairs[Set][c]) / 57.29578f;
					const FPt C = At(U, D);
					M.Cast.push_back({ Folk[Who_++ % 6], { C.X + 96.f * std::cos(A), C.Y + 96.f * std::sin(A) }, A * 57.29578f + 180.f, SeatUp, Room, Set ? (c ? ArcMap::EAct::Cause : ArcMap::EAct::Boit) : (c == 1 ? ArcMap::EAct::Boit : ArcMap::EAct::Joue), Seated >= 6 ? -1 : Seated % 3 == 2 ? 1 : 0 }); // six se battent, les autres encouragent
					++Seated;
				}
			}
			// deux bandits, au bar depuis la prise du village : ils ne tiennent plus debout
			Play("bandit_revolver", 400, 1130, 520, 1130, ArcMap::EAct::Soul, 0, StoolUp); Play("bandit_fusil", 400, 1330, 520, 1300, ArcMap::EAct::Soul, 1, StoolUp);
			// un joueur au billard, et le gamin de la maison qui regarde
			Play(Folk[Who_ % 6], PoolU, PoolD - 190, PoolU, PoolD, ArcMap::EAct::Guette, 0);
			Play("citoyen_gamin", 330, Deep - 120, PoolU, PoolD, ArcMap::EAct::Cause, -1);
			In("western_tapis_rouge", DoorU(), 330, 90.f, 0.9f);
			{ const float X = DoorU() < 100 ? DoorU() + 560.f : DoorU() - 560.f; In("western_banc", X, 5, Facing(0)); InWall(X - 75, 27, X + 75, 27, 60, 27); In("western_portemanteau", X + (DoorU() < 100 ? 150.f : -150.f), 5, Facing(0)); }
			In("western_crachoir", 440, 650, 0); In("western_crachoir", 60, Deep - 50, 0);
			// les armes se laissent à l'entrée : le râtelier est la première chose qu'on voit
			In("western_ratelier", DoorU() + (DoorU() < 100 ? 330.f : -330.f), 40, Facing(0));
			In("western_lustre", Glow, 700, 0, 1.f, 335.f); In("western_lustre", Glow, 1500, 0, 1.f, 335.f);
			Lantern(925, 560, 90.f); Lantern(925, 2080, 90.f);
			Frames("western_trophee", "western_carte", 170.f, 140.f); Clutter("western_tonneau", "western_caisses", 350, 1700);
			// ceux qui étaient venus boire tranquillement, derrière le comptoir et au bout du bar
			Who("citoyen_barman", 640, 1000, 34, true); Who("citoyen_mineur", 640, 1600, 34, true); Who("citoyen_dandy", 840, 330, 34);
		}

		void SheriffIn()
		{
			// les cellules : deux grilles à ouvrir une fois les bandits partis (AArcGameMode::OpenCell), leurs portes sont posées par UArcVillage
			for (int k = 0; k < Cells; ++k) In("western_cellule", CellU + 250.f, CellD(k), 180.f);
			InWall(CellU + 125, 1065, CellU + 125, Deep, 290, 125);
			// un mur a les bouts ronds : sans les barreaux eux-mêmes, on entrait dans le coin
			InWall(CellU, CellD(0) - 310, CellU + 250, CellD(0) - 310, 290, 9); InWall(CellU, CellD(0) - 310, CellU, Deep, 290, 9);
			// le shérif est enfermé dans son propre poste, l'adjoint et un client de passage à côté
			Who("sherif", CellU + 115, CellD(0) - 40, 0, false, 290, 0);
			Who("sherif_adjoint", CellU + 115, CellD(1) - 75, 0, false, 260, 1); Who("citoyen_mineur", CellU + 135, CellD(1) + 110, 0, false, 330, 1);
			// à côté des cellules : les fusils, les clés, les avis de recherche
			In("western_armoire_fusils", 945, 290, 180.f); BackBlock(195, 385, 230, 26);
			In("western_avis", 938, 600, 180.f, 1.f, 95.f); In("western_cles", 938, 830, 180.f, 1.25f, 130.f);
			In("western_chien", 595, 905, 180.f, 1.05f); InPost(600, 905, 42, 45);
			// le bureau, sur son tapis, sous la carte du comté
			In("western_tapis_vert", 40, 1230, 90.f);
			InWall(60, 1185, 60, 1275, 80, 52); In("western_bureau", 60, 1230, 180.f);
			OnFar("western_carte", 60, 120.f); OnFar("western_etoile", -170, 150.f);
			OnFar("western_classeur", 430); OnFar("western_classeur", 350); OnFar("western_classeur", 270); FarBlock(232, 690, 140, 30);
			OnFar("western_cafetiere", 580);
			OnFar("western_banc", -480); FarBlock(-580, -380, 60, 27); OnFar("western_portemanteau", -660); In("western_cactus_pot", -860, Deep - 80, R.R(0, 360)); InPost(-860, Deep - 80, 45, 120);
			// une balustrade sépare l'entrée du bureau de l'adjoint
			InWall(-930, 830, -560, 830, 95, 12); for (int k = 0; k < 2; ++k) In("western_balustrade", -845.f + 195.f * k, 830, 90.f + 90.f);
			InWall(-600, 1400, -600, 1490, 80, 52); In("western_bureau", -600, 1445, 180.f);
			In("western_poele", -200, Deep - 95, 180.f); InPost(-200, Deep - 95, 60, 95);
			// les bandits ont fait comme chez eux : une partie de cartes, le butin, des papiers partout
			float U, D;
			if (Spot(112, 165, -700, 300, 450, 700, U, D)) { InPost(U, D, 112, 80); In("western_table_1", U, D, R.R(0, 360)); In("western_or", U + 30, D + 145, 170, 0.7f); }
			for (int k = 0; k < 4; ++k) In("western_papiers", R.R(-450, 480), R.R(500, 1900), R.R(0, 360));
			// les bandits, avant qu'ils nous voient : trois remplissent un sac en riant, deux tiennent la loi en joue, un dernier dort
			Play("bandit_revolver", 50, 1070, 60, 1230, ArcMap::EAct::Sac, 0); Play("bandit_revolver", 70, 1400, 60, 1240, ArcMap::EAct::Rit, 0); Play("bandit_fusil", 195, 1230, 40, 1230, ArcMap::EAct::Rit, 1);
			Play("bandit_fusil", 500, CellD(0) + 60, CellU + 115, CellD(0) - 40, ArcMap::EAct::Vise, 1); Play("bandit_revolver", 500, CellD(1) - 60, CellU + 115, CellD(1) - 20, ArcMap::EAct::Vise, 0);
			Play("bandit_revolver", -520, 1445, -700, 1445, ArcMap::EAct::Dort, 0, SeatUp);
			Frames("western_etoile", "western_avis", 160.f, 110.f, 0.9f); Clutter("western_caisses", "western_tonneau", 300, 760);
			In("western_tapis_rouge", -560, 1445, 90.f); In("western_tapis_rouge", DoorU(), 330, 90.f, 0.8f);
			const float Seat = DoorU() > -200 ? -700.f : 330.f;
			In("western_banc", Seat, 5, Facing(0)); InWall(Seat - 75, 27, Seat + 75, 27, 60, 27);
			In("western_lustre", Glow, 640, 0, 1.f, 335.f);
			Lantern(925, 455, 90.f); Lantern(945 - 280, 1010, 90.f);
		}

		void CoffinsIn()
		{
			// des cercueils debout au fond (ils s'ouvriront)
			for (int k = 0; k < 6; ++k) In(k % 3 == 1 ? "western_cercueil_ouvert" : "western_cercueil", 930, 330.f + 310.f * k + R.R(-20, 20), 180.f);
			BackBlock(255, 1960, 230, 50);
			// la chapelle : l'orgue, le défunt du jour et ses bougies, trois rangs de bancs de chaque côté de l'allée
			const float Aisle = -150.f;
			In("western_tapis_violet", Aisle, 640, 0, 1.15f); In("western_tapis_violet", Aisle, 1134, 0, 1.15f);
			In("western_tapis_rouge", DoorU(), 300, 90.f, 0.8f);
			OnFar("western_orgue", Aisle); FarBlock(Aisle - 150, Aisle + 150, 200, 48);
			OnFar("western_couronne", Aisle - 330, 130.f, 1.2f); OnFar("western_couronne", Aisle + 330, 130.f, 1.2f);
			InWall(Aisle - 80, 1700, Aisle + 80, 1700, 110, 62); In("western_catafalque", Aisle, 1700, 90.f);
			for (int s = -1; s <= 1; s += 2)
			{
				In("western_candelabre", Aisle + s * 185, 1700, 90.f, 1.1f); InPost(Aisle + s * 178, 1700, 30, 150);
				for (int k = 0; k < 3; ++k) { const float D = 800.f + 290.f * k; In("western_banc", Aisle + s * 245, D + 25, Side * -90.f); InWall(Aisle + s * 245 - 75, D, Aisle + s * 245 + 75, D, 90, 25); }
			}
			// l'atelier du menuisier et sa réclame
			const float Bench = DoorU() > -200 ? -650.f : 200.f;
			In("western_etabli", Bench, 5, Facing(0)); InWall(Bench - 65, 42, Bench + 65, 42, 100, 42);
			for (int k = 0; k < 3; ++k) { static const char* const Stones[] = { "western_stele_1", "western_stele_2", "western_stele_3" }; In(Stones[k], -850, 700.f + 330.f * k, 180.f + R.R(-14, 14)); }
			InWall(-875, 670, -875, 1390, 100, 40);
			Frames("western_couronne", "western_couronne", 130.f, 130.f);
			In("western_treteaux", 500, 640, 90.f); InWall(500, 590, 500, 690, 85, 62);
			In("western_horloge", 945, 130, 180.f); BackBlock(88, 172, 240, 26);
			In("western_treteaux", -760, Deep - 200, 0.f); InWall(-810, Deep - 200, -710, Deep - 200, 85, 62);
			In("western_lustre", Glow, 1050, 0, 1.f, 335.f);
			Lantern(925, 2060, 90.f); Lantern(Aisle + 480, Deep - 25, 180.f); Lantern(Aisle - 500, Deep - 25, 180.f);
		}

		void BankIn()
		{
			// trois guichets ; derrière, la grande porte ronde de la chambre forte, face à la caméra
			for (int k = 0; k < 3; ++k) In("western_box", CounterU, VaultD + 312.f * (k - 1), 180.f);
			InWall(CounterU, VaultD - 423, CounterU, VaultD + 423, 112, 46);
			// la chambre forte : ses murs et sa porte sont posés par AArcCoffreFort, qui les baisse quand un héros est dedans
			constexpr float D0 = VaultD - VaultHalf + 21, D1 = VaultD + VaultHalf - 21, Jamb = VaultWay + 25;
			M.Vault = { At(VaultU, VaultD), 180.f };
			InWall(VaultU, D0, VaultU, VaultD - Jamb, 330, 25); InWall(VaultU, VaultD + Jamb, VaultU, D1, 330, 25);
			InWall(VaultU, D0, InHalf, D0, 330, 25); InWall(VaultU, D1, InHalf, D1, 330, 25);
			// dedans, contre le mur du fond : les petits coffres, puis les coffrets numérotés
			for (int s = -1; s <= 1; s += 2)
			{
				M.Safes.push_back(At(880, VaultD + 105.f * s));
				In("western_casiers", 944, VaultD + 265.f * s, 180.f);
			}
			// d'un mur à l'autre : ni dessus, ni derrière, ni dans un recoin à côté. Moins haut que ShotH, sinon on essaie de grimper dessus (TryMantle)
			InWall(880, VaultD - 424, 880, VaultD + 424, 100, 55);
			BackBlock(VaultD - 395, VaultD + 395, 270, 22);
			In("western_casiers", 690, D0 + 30, Facing(0)); In("western_casiers", 690, D1 - 30, Facing(180)); InWall(630, D0 + 30, 750, D0 + 30, 270, 25); InWall(630, D1 - 30, 750, D1 - 30, 270, 25);
			In("western_or", 885, VaultD - 380, 170); In("western_or", 885, VaultD + 380, 200); InPost(885, VaultD - 380, 50, 60); InPost(885, VaultD + 380, 50, 60);
			In("western_tapis_rouge", 640, VaultD, 90.f, 0.7f);
			// les bandits : deux vident les tiroirs des guichets, un mine la grande porte, un tient le directeur, un fait le guet
			Play("bandit_revolver", CounterU + 160, VaultD - 312, CounterU, VaultD - 312, ArcMap::EAct::Sac, 0);
			Play("bandit_revolver", CounterU + 170, VaultD - 130, CounterU + 150, VaultD - 312, ArcMap::EAct::Rit, 0);
			Play("bandit_dynamite", VaultU - 215, VaultD + 40, VaultU, VaultD, ArcMap::EAct::Mine, 2);
			Play("bandit_fusil", 470, 1990, 760, 1985, ArcMap::EAct::Vise, 1); Play("bandit_revolver", CounterU - 190, VaultD + 330, DoorU(), 200, ArcMap::EAct::Guette, 0);
			// le bureau du directeur
			In("western_tapis_rouge", 640, 1985, 90.f, 0.8f); In("western_bureau", 640, 1985, 180.f);
			InWall(775, 1880, 775, 2060, 90, 175);
			Who("citoyen_dandy", 760, 1985, 0, true);
			OnFar("western_carte", 640, 120.f, 0.9f);
			// la salle : des files d'attente, un pupitre, des bancs, l'heure
			for (int s = -1; s <= 1; s += 2) { const float D = VaultD + 156.f * s; In("western_cordon", CounterU - 210, D, 90.f + 90.f + Side * 90.f); InWall(CounterU - 363, D, CounterU - 58, D, 90, 10); }
			In("western_tapis_rouge", -650, VaultD, 90.f, 1.1f);
			float U, D;
			if (Spot(78, 165, -760, -400, 700, 1850, U, D)) { InPost(U, D, 78, 105); In("western_pupitre", U, D, R.R(0, 360)); }
			OnFar("western_horloge", -120); FarBlock(-165, -75, 240, 26);
			for (int k = 0; k < 2; ++k) { const float X = -330.f - 260.f * k; OnFar("western_banc", X); }
			FarBlock(-690, -230, 60, 27);
			In("western_cactus_pot", -850, Deep - 90, R.R(0, 360)); InPost(-850, Deep - 90, 45, 120);
			const float Pot = DoorU() > 0 ? -850.f : 800.f; In("western_cactus_pot", Pot, 90, R.R(0, 360)); InPost(Pot, 90, 45, 120);
			In("western_avis", 938, 300, 180.f, 0.85f, 110.f); In("western_classeur", 938, 560, 180.f); BackBlock(500, 620, 140, 30); Frames("western_carte", "western_etoile", 120.f, 150.f, 0.9f);
			In("western_tapis_vert", DoorU(), 430, 90.f, 0.9f);
			Lantern(925, VaultD, 90.f);
			In("western_lustre", Glow, 400, 0, 1.f, 335.f);
			Lantern(925, 170, 90.f); Lantern(-450, Deep - 25, 180.f);
		}

		void StoreIn()
		{
			// des rayons jusqu'au plafond, l'échelle, la caisse et ses bocaux ; le milieu est au marchand
			for (int k = 0; k < 3; ++k) In("western_rayon", 940, 500.f + 575.f * k, 180.f);
			In("western_echelle", 895, 790, 180.f); BackBlock(210, 1940, 200, 32);
			for (int k = 0; k < 2; ++k) OnFar("western_rayon", -480.f + 575.f * k);
			FarBlock(-770, 385, 200, 32);
			In("western_mannequin", 560, Deep - 60, 180.f); InPost(560, Deep - 60, 45, 150);
			In("western_caisse_tiroir", 560, 1500, 180.f); InWall(560, 1410, 560, 1590, 110, 42);
			Who("citoyen_barman", 700, 1500, 0, true);
			In("western_tapis_vert", -60, 1000, 90.f, 1.15f);
			// des étals, des tissus, des sacs, et ce qui pend au plafond
			In("western_presentoir", -530, 700, 90.f + 90.f); InWall(-530, 655, -530, 745, 90, 58);
			In("western_presentoir", -530, 1500, 90.f + 90.f); InWall(-530, 1455, -530, 1545, 90, 58);
			In("western_presentoir", -530, 1100, 90.f + 90.f); InWall(-530, 1055, -530, 1145, 90, 58);
			In("western_presentoir", -150, 1620, 90.f + 90.f); InWall(-150, 1575, -150, 1665, 90, 58);
			In("western_presentoir", 230, 1620, 90.f + 90.f); InWall(230, 1575, 230, 1665, 90, 58);
			In("western_sacs_grain", 570, 620, 180.f); In("western_tonneau", 575, 745, 40.f); In("western_caisses", 570, 870, 165.f); InWall(570, 620, 570, 880, 95, 62);
			In("western_sacs_grain", 570, 1130, 200.f, 0.9f); InPost(570, 1130, 68, 65);
			In("western_tapis_rouge", DoorU(), 330, 90.f, 0.9f);
			In("western_tissus", DoorU() > -200 ? -720.f : 330.f, 5, Facing(0)); { const float X = DoorU() > -200 ? -720.f : 330.f; InWall(X - 62, 33, X + 62, 33, 90, 33); }
			In("western_sacs_grain", 850, 90, 180.f); InPost(850, 90, 75, 70);
			In("western_tonneau", -880, 1100, 200); InPost(-880, 1100, 50, 90); In("western_cactus_pot", -880, Deep - 90, 0); InPost(-880, Deep - 90, 45, 120);
			for (int k = 0; k < 2; ++k) In("western_suspension", 520, 560.f + 760.f * k, 180.f, 1.f, 330.f);
			Frames("western_carte", "western_trophee", 130.f, 170.f, 0.9f); Clutter("western_caisses", "western_sacs_grain", 300, 950);
			Lantern(925, 170, 90.f); Lantern(925, 2060, 90.f);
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
			// le portail lui-même est posé par UArcVillage : il s'aplatit quand il cache un héros
			for (int s = -1; s <= 1; s += 2) Post(GateX, s * GateHalf, 34, 700);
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

		/** La porte de la chambre forte est fermée : rien n'y entre, n'y arrive et n'y tombe. FMap::Unseal l'ouvre. */
		void Seal()
		{
			Room = Bank; Side = SideOf(M, Bank); Lot = M.Box[Bank].X0 + InHalf;
			constexpr float T = (InHalf - VaultU + 25) / 2, U = VaultU - 25 + T;
			M.Sealed = int(M.Inner.size());
			InWall(U, VaultD - VaultHalf + T, U, VaultD + VaultHalf - T, 330, T);
			M.Spawns.erase(std::remove_if(M.Spawns.begin(), M.Spawns.end(), [&](const FPt& P) { return !M.Free(P.X, P.Y, 90.f); }), M.Spawns.end());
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
			if (!P.Linked() && Try <= 60) continue;
			P.Seal();
			return;
		}
	}
}
