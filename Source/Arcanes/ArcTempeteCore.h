// Les tempêtes de sable, sans dépendance à Unreal : force, durée, rafales, horaire. Tout se règle ici.
// L'image est dans Art/source/tempete.hlsl, l'affichage dans ArcTempete.cpp, le contrôle et l'aperçu dans Outils/ApercuTempete.
#pragma once

#include <algorithm>
#include <cmath>

namespace ArcTempete
{
	enum EKind { None, Mild, Big, Kinds };

	/** Ce qu'on voit et entend au plus fort. Near et Far : où le sable commence et où l'on ne voit plus rien, en distances caméra-héros. */
	struct FLook
	{
		float Force = 0;      // présence générale, 0 à 1 : couleur du ciel, filets
		float Near = 2.6f, Far = 6.f;
		float Full = 0;       // opacité tout au fond
		float Low = 0;        // opacité des filets au ras du sol
		float Grains = 0;     // part des grains en vol, 0 à 1
		float Speed = 900;    // des grains, cm/s
		float Wind = 0, Sand = 0; // volume du vent, du sable qui crépite
		float Hit = 0;        // coups de sable contre les murs, par seconde
	};
	constexpr FLook Looks[Kinds] =
	{
		{},
		{ 0.6f, 1.35f, 3.6f, 0.74f, 0.24f, 0.4f, 1500.f, 0.34f, 0.16f, 0.9f },
		{ 1.f, 1.06f, 2.2f, 0.94f, 0.36f, 1.f, 2500.f, 0.62f, 0.4f, 2.6f },
	};
	/** Au combat, le mur de sable recule et laisse deviner ce qu'il cache : un ennemi proche se voit toujours. */
	constexpr float FightNear = 1.12f, FightFar = 1.15f, FightFull = 0.86f;

	// ----- Une tempête -----
	constexpr float Rise[Kinds] = { 1.f, 9.f, 13.f }; // secondes pour arriver, puis pour retomber
	constexpr float Fall = 9.f;
	constexpr float QuickRise = 4.f;                  // lancée depuis le menu Debug
	constexpr float TestLife = 60.f;

	inline float Smooth(float X) { X = std::clamp(X, 0.f, 1.f); return X * X * (3.f - 2.f * X); }

	/** Où en est une tempête : 0 absente, 1 au plus fort. */
	inline float Ramp(int Kind, float Age, float Life, bool bQuick)
	{
		if (Kind <= None || Kind >= Kinds || Age <= 0.f || Age >= Life) return 0.f;
		return std::min(Smooth(Age / (bQuick ? QuickRise : Rise[Kind])), Smooth((Life - Age) / Fall));
	}

	/** Les rafales : de 0,55 à 1, sans jamais se répéter de façon audible. */
	inline float Gust(double T)
	{
		const double S = std::sin(T * 0.71) * 0.5 + std::sin(T * 0.293 + 1.7) * 0.8 + std::sin(T * 1.37 + 0.6) * 0.3 + std::sin(T * 0.113 + 4.0) * 0.4;
		return 0.55f + 0.45f * Smooth(float(S / 4.0 + 0.5));
	}

	/** Ce qu'il faut montrer. K : Ramp. On entend la tempête avant de la voir. Fight : 0 en promenade, 1 au combat. */
	inline FLook At(int Kind, float K, float Fight)
	{
		if (Kind <= None || Kind >= Kinds || K <= 0.f) return FLook();
		FLook L = Looks[Kind];
		const float Seen = Smooth(K * 1.25f - 0.25f), Heard = std::min(1.f, K * 1.6f);
		const float Away = 1.f + 1.6f * (1.f - Seen); // le mur de sable arrive de loin
		L.Near *= Away * (1.f + (FightNear - 1.f) * Fight);
		L.Far *= Away * (1.f + (FightFar - 1.f) * Fight);
		L.Full += (std::min(L.Full, FightFull) - L.Full) * Fight;
		L.Force *= Seen;
		L.Grains *= Seen;
		L.Hit *= Seen;
		L.Speed *= 0.6f + 0.4f * Seen;
		L.Wind *= Heard;
		L.Sand *= Seen;
		return L;
	}

	// ----- L'horaire : A, B et C sont tirés au hasard entre 0 et 1 -----
	constexpr float FirstMin = 40.f, FirstMax = 80.f;  // après l'arrivée dans un lieu
	constexpr float CalmMin = 100.f, CalmMax = 210.f;  // entre deux tempêtes
	constexpr float BigShare = 0.45f;

	/** Jamais deux grosses de suite. */
	inline int Next(int Last, float A) { return Last != Big && A < BigShare ? Big : Mild; }
	inline float Life(int Kind, float B) { return Kind == Big ? 70.f + 30.f * B : 50.f + 25.f * B; }
	inline float Calm(float C) { return CalmMin + (CalmMax - CalmMin) * C; }

	// ----- Le vent -----
	struct FDir { float X, Y; };
	/** Vers où il souffle, longueur 1. Au village et sur la grande carte, vers la gauche et le fond de l'image : il frappe des façades qu'on voit. À bord du train, il vient de l'avant. */
	inline FDir Wind(bool bTrain) { return bTrain ? FDir{ 0.26f, -0.9656f } : FDir{ 0.5f, -0.866f }; }
	constexpr float TrainWind = 1200.f; // en plus, à bord : le train va contre le vent

	/** Largeur en cm d'une répétition de l'image des nuages, pour ses trois couches (mêmes nombres que tempete.hlsl), et leur part de la vitesse des grains. */
	constexpr float Tile[3] = { 2600.f, 5200.f, 1500.f }, Pace[3] = { 0.45f, 0.4f, 0.8f };
}
