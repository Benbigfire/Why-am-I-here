// Génération des étages : le plan, les obstacles, le décor et les chemins, sans aucune dépendance à Unreal.
// Se compile aussi avec g++ seul (voir Outils/ApercuMap) : les vérifications et les images d'aperçu utilisent
// donc exactement le même code que le jeu. ArcArena ne fait que poser dans le monde ce qui est décrit ici.
//
// Repère Unreal, en centimètres : +X = haut de l'écran, +Y = droite de l'écran. Tout le sol est à Z = 0 ;
// l'eau est une marche de 32 cm plus bas où l'on a pied partout. Aucune autre différence de hauteur.
#pragma once

#include <vector>

namespace ArcMap
{
	constexpr int N = 26;               // cases par côté
	constexpr float Cell = 200.f;       // côté d'une case
	constexpr float Half = N * Cell / 2;
	constexpr float WaterZ = -12.f;     // surface
	constexpr float BedZ = -32.f;       // fond : sous les 35 cm qui font escalader, au-dessus des 50 cm qui bloquent

	enum class ECell : unsigned char { Vide, Sol, Eau, Pont };
	enum class ETint : unsigned char { Blanc, Pierre, Mousse, Argile, Metal, Sombre };
	enum class ERoom : unsigned char { Reveil, Reserve, Jardin, Relais, Sanctuaire };

	struct FPt { float X = 0, Y = 0; };
	struct FRect { float X0, X1, Y0, Y1; };

	/** Un modèle du décor. Yaw = direction vers laquelle il regarde. */
	struct FItem { const char* Name; float X, Y, Z, Yaw, SX, SY, SZ; ETint Tint; };

	/** Obstacle rond (pilier, brasero, caisse) : on glisse autour, rien ne reste accroché dans un angle. */
	struct FPost { float X, Y, R, H; };

	struct FRoom { FPt C; float HX, HY; ERoom Role; };

	struct FMap
	{
		ECell Cells[N][N];
		std::vector<FRoom> Rooms;      // Rooms[0] = salle de réveil
		std::vector<FItem> Items;
		std::vector<FPost> Posts;
		std::vector<FPt> Metal;        // relais de foudre (déjà dans Posts)
		std::vector<FPt> Fires;        // braseros (déjà dans Posts)
		std::vector<FPt> Candles;
		std::vector<FPt> Oil, Piles, Spawns, WaterSpawns;
		std::vector<FRect> Ground, Water, Bridges, Walls;
		FPt Pool, Hero, Loot, Chest, Stairs;

		ECell At(float X, float Y) const;
		bool Walkable(float X, float Y) const { return At(X, Y) != ECell::Vide; }
		/** Un corps rond de rayon R tient-il ici ? */
		bool Free(float X, float Y, float R) const;
		/** Point libre le plus proche. */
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
		static constexpr int G = N * 2;
		static constexpr float Step = Cell / 2;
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
