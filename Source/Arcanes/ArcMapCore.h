// Génération des étages : le plan, les obstacles, le décor et les chemins, sans aucune dépendance à Unreal.
// Se compile aussi avec g++ seul (voir Outils/ApercuMap) : les vérifications et les images d'aperçu utilisent
// donc exactement le même code que le jeu. ArcArena ne fait que poser dans le monde ce qui est décrit ici.
//
// Repère Unreal, en centimètres : +X = haut de l'écran, +Y = droite de l'écran.
// Un étage est un anneau de salles autour du puits de la tour : 1 à gauche, 2 et 3 en bas, 4 à droite, le boss en
// haut à droite, puis la cage du grand escalier. Chaque salle est plate et une petite volée de marches (StepH) plus
// haute que la précédente ; l'eau y est une marche de 32 cm plus bas où l'on a pied partout.
#pragma once

#include <vector>

namespace ArcMap
{
	constexpr int N = 68;               // cases par côté
	constexpr float Cell = 100.f;       // côté d'une case
	constexpr int Floors = 5;           // étages de la tour, du fond des égouts jusqu'au dragon
	constexpr int Fights = 4;           // salles de combat avant celle du boss
	constexpr int BossRoom = Fights;
	constexpr int StairRoom = Fights + 1;
	constexpr int Rooms = Fights + 2;
	constexpr float StepH = 80.f;       // d'une salle à la suivante
	constexpr float Half = N * Cell / 2;
	constexpr float WaterZ = -12.f;     // surface, sous le sol de la salle
	constexpr float BedZ = -32.f;       // fond : sous les 35 cm qui font escalader, au-dessus des 50 cm qui bloquent

	enum class ECell : unsigned char { Vide, Sol, Eau, Pont };
	enum class ETint : unsigned char { Blanc, Pierre, Mousse, Argile, Metal, Sombre };
	enum class EKind : unsigned char { Egouts, Crypte, Forge, Galerie, Sommet };

	struct FPt { float X = 0, Y = 0; };
	struct FRect { float X0, X1, Y0, Y1, Z = 0; }; // Z : sol de la salle

	/** Un modèle du décor. Yaw = direction vers laquelle il regarde. */
	struct FItem { const char* Name; float X, Y, Z, Yaw, SX, SY, SZ; ETint Tint; };

	/** Obstacle rond (pilier, brasero, caisse) : on glisse autour, rien ne reste accroché dans un angle. */
	struct FPost { float X, Y, R, H; };

	/** Mur droit entre deux points, d'épaisseur 2 T et de hauteur H. Bas : on tire par-dessus, on ne le franchit pas. */
	struct FWall { FPt A, B; float T, H, Z; }; // H : au-dessus de Z, le sol du côté bas
	constexpr float ShotH = 120.f;      // plus haut que cela, un mur ou un pilier arrête les tirs

	/** Morceau du mur d'enceinte ou de la margelle du puits : Long de large, haut de H au-dessus de Z. */
	struct FRim { FPt C; float Yaw, H, Long, Z; };

	/** Volée de marches : part de Foot vers Dir (unitaire), monte de Z0 à Z1. */
	struct FRamp { FPt Foot, Dir; float Len, Side, Z0, Z1; };

	/** Bande de sol le long d'une cloison entre deux salles : les cases, elles, ne suivent pas les biais. */
	struct FSlab { FPt C; float Yaw, Long, Wide, Z; };

	/** Grille entre la salle k et la suivante. Yaw : le sens de la marche. */
	struct FGate { FPt P; float Yaw, Z; };

	struct FMap
	{
		ECell Cells[N][N];
		EKind Kind = EKind::Egouts;
		float Rad = 0;                 // rayon intérieur de la tour
		float Core = 0;                // rayon du puits central
		float Edge[Rooms + 1] = {};    // cloisons entre les salles, en radians, de la cage d'escalier (0) à la salle 1
		int Only = -1;                 // salle fermée : Safe ne sort plus de là (-1 : toutes ouvertes)
		std::vector<FWall> Inner;      // cloisons, coupées aux passages
		std::vector<FRim> Rim;
		std::vector<FPt> Windows;      // clair de lune sous les grillages
		std::vector<FItem> Items;
		std::vector<FPost> Posts;
		std::vector<FPt> Metal;        // relais de foudre (déjà dans Posts)
		std::vector<FPt> Fires;        // braseros (déjà dans Posts)
		std::vector<FPt> Candles;
		std::vector<FPt> Oil, Piles, Spawns;
		std::vector<FPt> WaterSpawns;  // vide là où il n'y a que des fontaines
		std::vector<FRect> Ground, Water, Bridges;
		std::vector<FRamp> Ramps;
		std::vector<FSlab> Slabs;
		FGate Gates[Rooms - 1];
		FPt Enter[Rooms];              // où l'on arrive dans chaque salle
		FPt Prize[Rooms];              // où tombe le butin de chaque salle
		FPt Pool, Boss, Hero, Loot, Chest, Stairs; // Hero : entrée de la salle 1 ; Loot : butin du boss

		/** Salle de ce point, d'après sa direction : 0 à 3 les combats, 4 le boss, 5 le grand escalier. */
		int RoomAt(float X, float Y) const;
		static float RoomZ(int Room) { return Room * StepH; }
		/** Hauteur du sol sec, marches comprises. */
		float FloorAt(float X, float Y) const;

		ECell At(float X, float Y) const;
		bool Walkable(float X, float Y) const { return At(X, Y) != ECell::Vide; }
		/** Distance au mur le plus proche, enceinte, puits ou cloison (négative : dedans). */
		float WallGap(float X, float Y) const;
		/** Un corps rond de rayon R tient-il ici ? */
		bool Free(float X, float Y, float R) const;
		/** Point libre le plus proche (dans la salle Only s'il y en a une). */
		FPt Safe(FPt P, float R) const;
		bool LineFree(FPt A, FPt B, float R) const;
	};

	void Generate(FMap& Out, unsigned Seed, int Floor);

	/** Chemins vers une cible : direct si la voie est libre, sinon en contournant murs et piliers. */
	class FNav
	{
	public:
		void Build(const FMap& Map);
		/** Point vers lequel marcher tout de suite pour aller de From à To. */
		FPt Steer(FPt From, FPt To, float Radius);

	private:
		static constexpr int G = N;
		static constexpr float Step = Cell;
		struct FField { int Goal = -1; unsigned Used = 0; std::vector<short> Next; };
		const FField& Field(int Goal);
		int Nearest(FPt P) const;
		static FPt Center(int I) { return { (I / G + 0.5f) * Step - Half, (I % G + 0.5f) * Step - Half }; }

		const FMap* M = nullptr;
		std::vector<unsigned char> Open;
		FField Cache[8];
		unsigned Clock = 0;
	};
}
