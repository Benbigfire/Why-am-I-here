// Éléments au sol : eau, feu, courant électrique et vent, simulés sur une grille légère, sans aucune dépendance à Unreal.
// Se compile aussi avec g++ seul (voir Outils/ApercuElements) : les vérifications et la vidéo utilisent le code du jeu.
//
// - L'eau est une mince couche qui s'étale, reste 30 s, puis descend dans les joints du sol. Elle ne passe ni les murs ni les marches.
// - Le feu vit de ce qu'il brûle : longtemps sur le bois et le tissu, à peine sur la pierre. Il gagne ce qui brûle à côté.
// - Là où ils se touchent, l'eau éteint le feu peu à peu et s'évapore en même temps.
// - La foudre n'est pas une matière : c'est un courant qui part du point frappé et court de case en case dans l'eau.
// - Le vent pousse l'eau, souffle les flammes de la pierre et attise celles du bois.
// Repère et unités : ceux de ArcMapCore (cm).
#pragma once

#include <cstdint>
#include <vector>
#include "ArcMapCore.h"

namespace ArcElem
{
	constexpr int G = ArcMap::N * 2;             // cases par côté
	constexpr float Cell = ArcMap::Cell / 2;     // 50 cm
	constexpr float Dt = 0.1f;                   // pas de calcul

	constexpr float WaterStay = 30.f;            // secondes avant que l'eau ne s'infiltre
	constexpr float WaterSink = 5.f;             // durée de l'infiltration
	constexpr float Film = 0.9f;                 // cm : plus mince, l'eau ne s'étale plus
	constexpr float WetFrom = 0.25f;             // cm : assez d'eau pour mouiller, éteindre et conduire
	constexpr int WetCalm = 280;                 // cases mouillées (70 m²) au-delà desquelles la plus vieille eau part plus tôt
	constexpr float StoneBurn = 1.6f;            // le feu sur la pierre nue, puis il retombe en moins d'une seconde
	constexpr float StoneLasts = StoneBurn + 0.8f; // en tout
	constexpr float WoodBurn = 25.f;
	constexpr float ClothBurn = 14.f;
	constexpr float OilBurn = 7.f;
	constexpr float IceStay = 8.f;
	constexpr float CurrentSpeed = 1600.f;       // cm/s : assez lent pour qu'on voie le courant courir
	constexpr float CurrentReach = 2400.f;       // cm parcourus dans l'eau avant de s'éteindre

	/** Feu laissé par un sort de héros prévu pour durer Seconds : plus bref sur la pierre, il brûle d'autant plus fort. */
	inline float StoneDps(float Dps, float Seconds)
	{
		const float K = Seconds / StoneLasts;
		return Dps * (K < 1.f ? 1.f : K > 2.2f ? 2.2f : K);
	}

	enum class EMat : unsigned char { Mur, Pierre, Bois, Tissu, Bassin };

	struct FWind { float X, Y, DX, DY, Len, CosHalf, Life; int Around; }; // Around : 0 droit devant, 1 vers l'extérieur, -1 vers le centre
	struct FFlame { float X, Y, Z, H; int Seed; };
	struct FPuff { float X, Y, Z; };
	/** Une case atteinte par le courant : d'où il vient (indice dans la liste, -1 au départ) et quand il arrive. */
	struct FNode { int Cell, From; float At; };

	class FField
	{
	public:
		/** Lit le sol de l'étage : murs, marches, bassins, bois et tissus. Vide tout le reste. */
		void Build(const ArcMap::FMap& Map);
		void Clear();
		/** Avance par pas fixes. Rend vrai si quelque chose a changé. */
		bool Advance(float Seconds);

		void Spill(float X, float Y, float R, unsigned char By);
		/** Allume. bOnlyFuel : une étincelle, qui ne prend que sur ce qui brûle. Extra : combustible versé (huile). Rend le nombre de cases en feu. */
		int Ignite(float X, float Y, float R, unsigned char By, bool bOnlyFuel = false, float Extra = 0.f);
		void Freeze(float X, float Y, float R);
		/** Refroidit sans verser d'eau (tir d'eau ou de froid qui passe). Rend le nombre de cases éteintes. */
		int Cool(float X, float Y, float R);
		void Blow(const FWind& W);
		/** Chemin du courant depuis ce point. Vide si rien ne conduit ici. */
		std::vector<FNode> Current(float X, float Y, float R, unsigned Seed) const;

		/** Milieu de la grille : 0, sauf au train, plus long qu'elle, où elle suit le groupe. */
		static inline float MidY = 0.f;
		static inline float MidX = 0.f; // sur la grande carte, elle le suit dans les deux sens
		static int At(float X, float Y);
		static float CX(int I) { return (I / G + 0.5f) * Cell - ArcMap::Half + MidX; }
		static float CY(int I) { return (I % G + 0.5f) * Cell - ArcMap::Half + MidY; }
		bool Wet(int I) const { return I >= 0 && Ice[I] <= 0.f && Water[I] > WetFrom && Age[I] < WaterStay + 1.5f; }
		bool Iced(int I) const { return I >= 0 && Ice[I] > 0.f; }
		bool Burning(int I) const { return I >= 0 && Heat[I] > 0.25f; }
		bool Basin(int I) const { return I >= 0 && Mat[I] == EMat::Bassin; }
		bool Burns(int I) const { return I >= 0 && (Mat[I] == EMat::Bois || Mat[I] == EMat::Tissu); }
		/** Y a-t-il une case qui brûle, ou de l'eau, dans ce cercle ? */
		bool AnyBurning(float X, float Y, float R, int* Found = nullptr) const;
		bool AnyWet(float X, float Y, float R) const;
		unsigned char Owner(int I) const { return Own[I]; }
		float Floor(int I) const { return Ground[I]; }
		void WindAt(float X, float Y, float& VX, float& VY) const;

		/** Une flamme pour quatre cases au plus. */
		void Flames(std::vector<FFlame>& Out) const;
		/** Bouffées de vapeur depuis le dernier appel. */
		std::vector<FPuff> TakePuffs();
		/** Image du sol, G x G texels de 4 octets : hauteur d'eau (0 = -9 cm, 255 = +3 cm), suie (jusqu'à 30 %) puis braise, glace, agitation. */
		void Paint(std::vector<std::uint8_t>& Rgba) const;
		/** Rectangle qui contient tout ce qui se voit. Faux s'il n'y a rien. */
		bool Bounds(ArcMap::FRect& Out) const;
		/** Hauteur de l'eau par rapport au sol, en cm : sous zéro, elle n'est plus que dans les joints. */
		float Level(int I) const;

		int NumWet = 0, NumHot = 0;
		unsigned Version = 0;            // change avec l'image

	private:
		void Step();
		void Puff(int I);
		template <class F> void Disc(float X, float Y, float R, F Fn);
		void Touch(int I);
		float Reserve(int I) const { return Mat[I] == EMat::Bois ? WoodBurn : Mat[I] == EMat::Tissu ? ClothBurn : 0.f; }

		std::vector<EMat> Mat;
		std::vector<float> Ground;       // hauteur du sol
		std::vector<float> Water, Age;   // cm, secondes
		std::vector<float> Heat, Burn;   // 0 à 1, secondes de combustible versé
		std::vector<float> Fuel, Warm;   // ce qui reste à brûler dans le bois ou le tissu, échauffement avant de prendre
		std::vector<float> Ice, Stir;
		std::vector<float> Flow;
		std::vector<unsigned char> Own;
		std::vector<FWind> Winds;
		std::vector<FPuff> Puffs;
		float Left = 0.f;
		int R0 = G, R1 = -1, C0 = G, C1 = -1; // cases actives
		int K0 = G, K1 = -1, L0 = G, L1 = -1; // bois et tissus noircis
		bool bRegrow = false;
	};
}
