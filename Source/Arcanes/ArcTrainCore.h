// L'attaque du train : ses mesures, son plan, le monde qui recule et l'horaire des panneaux, sans aucune dépendance à Unreal.
// Se vérifie avec g++ seul : Outils/ApercuTrain/verif_niveau.cpp.
//
// Le train ne bouge pas : c'est le désert qui recule. Les héros et les ennemis marchent donc comme dans une salle ordinaire.
// Repère du jeu, en centimètres : +X = haut de l'écran, +Y = droite de l'écran, sens de marche. Plancher des wagons à Z = 0.
//
//   queue | plat | plat /| voiture |\ plat | plat (coffre) /| voiture | tender, locomotive
//
// On se bat sur les wagons plats et sur le toit des voitures ; une rampe de planches mène de l'un à l'autre, du côté du fond.
#pragma once

#include <cmath>

namespace ArcTrain
{
	constexpr float Size = 1.3f;                 // échelle des modèles du train et du désert
	constexpr float Metre = 100.f * Size;            // un mètre de modèle, dans le jeu
	constexpr float RailZ = -1.3f * Metre;           // Z du dessus du rail ; le plancher est 1,30 m de modèle plus haut
	constexpr float HalfWide = 325.f;
	constexpr float Flat = 7.f * Metre, Coach = 8.4f * Metre, Gap = 90.f;
	constexpr float HalfLong = (4.f * Flat + 2.f * Coach + 5.f * Gap) * 0.5f;
	constexpr float RoofZ = 2.92f * Metre;

	// d'arrière en avant, le bord arrière de chaque wagon
	constexpr float FlatA = -HalfLong, FlatB = FlatA + Flat + Gap, Coach1 = FlatB + Flat + Gap, FlatC = Coach1 + Coach + Gap, FlatD = FlatC + Flat + Gap, Coach2 = FlatD + Flat + Gap;
	constexpr float TenderY = HalfLong + 2.4f * Metre, LocoY = HalfLong + 7.3f * Metre;

	constexpr float RampLong = 480.f, RampHalf = 140.f, RampX = HalfWide - RampHalf;
	struct FRise { float FootY, Dir; };           // du bas vers le haut, le long du train
	constexpr FRise Rises[3] = { { Coach1 - RampLong, 1.f }, { Coach1 + Coach + RampLong, -1.f }, { Coach2 - RampLong, 1.f } };

	constexpr float VaultX = 200.f, VaultY = 1230.f, VaultR = 120.f;

	// ----- Le monde recule -----
	constexpr float Speed = 21.f * Metre;             // cm/s
	constexpr float Tile = 28.f * Metre;              // la terre se répète tous les 28 m de modèle
	constexpr float Period = 3.f * Tile;          // cactus, buttes, poteaux

	/** Recul du monde depuis le début, ramené dans un tour. Time en double : une longue partie garde sa précision. */
	inline float Back(double Time, float Turn) { return float(std::fmod(Time * double(Speed), double(Turn))); }

	/** Hauteur de la terre au-dessus du rail, en mètres de modèle : la même formule que desert_sol (Art/source/train.py).
	 *  Along : le long de la voie depuis le milieu d'une dalle ; Away : vers le fond. */
	inline float Ground(float Along, float Away)
	{
		const float W = 2.f * 3.14159265f / 28.f, D = std::fmax(0.f, std::fabs(Away) - 3.2f), K = std::fmin(1.f, D / 9.f);
		return -0.19f + 0.05f * std::sin(W * 3 * Along + Away * 1.3f) * std::fmin(1.f, D)
			+ K * (0.28f * std::sin(W * 2 * Along + Away * 0.33f) + 0.2f * std::sin(W * Along - Away * 0.21f + 1) + 0.16f * std::sin(W * 4 * Along + Away * 0.5f))
			+ 0.55f * K * K * (Away > 0 ? 1.f : 0.3f);
	}

	// ----- Les panneaux au-dessus des toits -----
	constexpr float SignEvery = 9.f, SignSpread = 2.2f; // un toutes les 9 s environ, jamais au même rythme
	constexpr float SignWarn = 1.7f;              // la bande rouge apparaît sur les toits ce temps-là avant qu'il atteigne le premier
	constexpr float SignX = 150.f, SignHalf = 225.f; // il barre un côté du toit : de l'autre, on passe
	constexpr float SignFar = 9000.f;             // d'où il arrive, et où il disparaît
	struct FSign { double Cross; int Side; int Look; }; // Cross : l'heure où il passe au milieu du train ; Side : -1 devant, 1 au fond

	inline unsigned Mix(unsigned K, unsigned Seed) { unsigned H = K * 2654435761u ^ (Seed * 40503u + 77u); H ^= H >> 15; H *= 2246822519u; H ^= H >> 13; H *= 3266489917u; return H ^ (H >> 16); }
	/** Le K-ième panneau. Même horaire sur toutes les machines : seule l'heure du serveur compte. */
	inline FSign Sign(long long K, unsigned Seed)
	{
		const unsigned H = Mix(unsigned(K), Seed);
		return { double(K) * SignEvery + (int(H & 1023) / 1023.0 - 0.5) * SignSpread, H & 4096 ? 1 : -1, H & 65536 ? 2 : 1 };
	}
	inline float SignY(const FSign& S, double Now) { return float((S.Cross - Now) * Speed); }
	/** L'heure où la bande rouge apparaît. */
	inline double WarnAt(const FSign& S) { return S.Cross - HalfLong / Speed - SignWarn; }
	/** Entre deux images, le panneau est passé de Y0 à Y1 (il recule) : touche-t-il un corps dont les pieds sont là ? */
	inline bool Hits(const FSign& S, float Y0, float Y1, float X, float Y, float FeetZ)
	{
		return Y <= Y0 && Y > Y1 && std::fabs(X - S.Side * SignX) < SignHalf && FeetZ > RoofZ - 70.f;
	}
}
