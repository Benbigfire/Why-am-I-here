// L'attaque du train : ses mesures, son plan, le monde qui recule et l'horaire des panneaux, sans aucune dépendance à Unreal.
// Se vérifie avec g++ seul : Outils/ApercuTrain/verif_niveau.cpp.
//
// Le train ne bouge pas : c'est le désert qui recule. Les héros et les ennemis marchent donc comme dans une salle ordinaire.
// Repère du jeu, en centimètres : +X = haut de l'écran, +Y = droite de l'écran, sens de marche. Plancher des wagons à Z = 0.
//
//   queue | plat | citerne | voiture | plat du coffre | foin | prison | tender, locomotive
//   dessus   0       215        380           0           130     380
//
// On se bat sur le dessus de chaque wagon ; des rampes de planches mènent de l'un à l'autre, du côté du fond.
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
	constexpr float RoofZ = 2.92f * Metre;        // le dessus des plus hauts : c'est là que passent les panneaux

	/** Un wagon où l'on marche. Rear : son bord arrière ; Top : la hauteur de son dessus. */
	struct FCar { const char* Model; float Rear, Long, Top; };
	constexpr int Cars = 6;
	constexpr float Rear1 = -HalfLong, Rear2 = Rear1 + Flat + Gap, Rear3 = Rear2 + Flat + Gap, Rear4 = Rear3 + Coach + Gap, Rear5 = Rear4 + Flat + Gap, Rear6 = Rear5 + Flat + Gap;
	constexpr FCar Train[Cars] = {
		{ "train_wagon_plat", Rear1, Flat, 0.f }, { "train_citerne", Rear2, Flat, 215.f }, { "train_voiture_fermee", Rear3, Coach, RoofZ },
		{ "train_wagon_plat", Rear4, Flat, 0.f }, { "train_wagon_foin", Rear5, Flat, 130.f }, { "train_wagon_prison", Rear6, Coach, RoofZ } };
	constexpr float TenderY = HalfLong + 2.4f * Metre, LocoY = HalfLong + 7.3f * Metre;

	/** Rampe d'un dessus à l'autre. TopY : où elle touche le wagon le plus haut ; Dir : vers où elle monte. */
	constexpr float RampHalf = 140.f, RampX = HalfWide - RampHalf;
	struct FRise { const char* Model; float TopY, Dir, Long, Z0, Z1; float Foot() const { return TopY - Dir * Long; } };
	constexpr int NumRises = 5;
	constexpr FRise Rises[NumRises] = {
		{ "train_rampe_2", Rear2, 1.f, 290.f, 0.f, 215.f }, { "train_rampe_3", Rear3, 1.f, 215.f, 215.f, RoofZ }, { "train_rampe", Rear3 + Coach, -1.f, 480.f, 0.f, RoofZ },
		{ "train_rampe_4", Rear5, 1.f, 180.f, 0.f, 130.f }, { "train_rampe_5", Rear6, 1.f, 325.f, 130.f, RoofZ } };

	constexpr float VaultX = -190.f, VaultY = Rear4 + 45.f, VaultR = 120.f; // au pied du haut wagon, côté caméra ; collé, sinon on reste coincé derrière
	constexpr float LeverX = 262.f, LeverY = HalfLong - 62.f; // le poste de conduite, au bout du dernier toit, derrière le tender

	// ----- La marche : tout ce qui bouge suit la distance parcourue, pas l'heure. Le train peut donc ralentir, repartir ou s'arrêter -----
	constexpr float Speed = 21.f * Metre;         // vitesse de croisière, cm/s
	constexpr float Notches[4] = { 0.f, 0.4f * Speed, Speed, 1.5f * Speed }; // arrêt, frein, croisière, pleine vapeur
	constexpr float Accel = 700.f, Brake = 1500.f;

	/** Ordre donné au train à l'heure T0. Chaque machine en déduit la même distance, sans rien recevoir de plus. */
	struct FDrive
	{
		double T0 = 0.0, D0 = 0.0;
		float V0 = Speed, Goal = Speed;

		float Rate() const { return Goal > V0 ? Accel : -Brake; }
		float SpeedAt(double T) const
		{
			const float V = V0 + Rate() * float(std::fmax(0.0, T - T0));
			return Goal > V0 ? std::fmin(V, Goal) : std::fmax(V, Goal);
		}
		double DistAt(double T) const
		{
			const double S = std::fmax(0.0, T - T0), Turn = std::fmin(S, double(Goal - V0) / Rate());
			return D0 + V0 * Turn + 0.5 * Rate() * Turn * Turn + Goal * (S - Turn);
		}
		/** Le même train, avec un nouvel ordre. */
		FDrive To(double T, float NewGoal) const { FDrive N; N.T0 = T; N.D0 = DistAt(T); N.V0 = SpeedAt(T); N.Goal = NewGoal; return N; }
	};

	// ----- Le parcours : des dalles de 28 m de modèle. Dalle 0 : là où est le milieu du train au départ -----
	constexpr float Tile = 28.f * Metre;
	constexpr int Loop = 40;                      // puis le même voyage recommence
	constexpr int CanyonAt = 15, CanyonLong = 5;  // le pont traverse ces dalles
	inline int Wrap(long long N) { return int(((N % Loop) + Loop) % Loop); }
	/** 0 : désert ; 1 à 5 : la dalle du canyon. */
	inline int Canyon(long long N) { const int K = Wrap(N) - CanyonAt; return K >= 0 && K < CanyonLong ? K + 1 : 0; }
	/** Un cavalier a-t-il de la terre à côté du train, ici et sur les Ahead cm à venir ? */
	inline bool HasLanes(double Dist, float Ahead)
	{
		const long long A = (long long)std::floor((Dist - HalfLong - 800.0) / Tile + 0.5), B = (long long)std::floor((Dist + HalfLong + 800.0 + Ahead) / Tile + 0.5);
		for (long long N = A; N <= B; ++N) if (Canyon(N)) return false;
		return true;
	}
	struct FTurn { float From, To, Way; };
	constexpr FTurn Turns[] = { { 3.5f, 11.f, 1.f }, { 21.f, 27.f, -0.7f }, { 29.f, 38.f, 1.f } };
	/** Courbe de la voie, de -1 (à droite) à 1 (à gauche, vers le fond de l'image). Le pont est droit. */
	inline float Bend(double Dist)
	{
		const double N = Dist / Tile, At = N - Loop * std::floor(N / Loop);
		for (const FTurn& T : Turns) if (At > T.From && At < T.To)
		{
			const float K = float(std::fmin(std::fmin(1.0, (At - T.From) / 2.0), (T.To - At) / 2.0));
			return T.Way * K * K * (3.f - 2.f * K);
		}
		return 0.f;
	}
	/** Cap du train, en degrés, depuis le départ : le bout du monde tourne d'autant. */
	constexpr float HeadingTile = 8.f; // par dalle de virage franc
	inline float Heading(double Dist)
	{
		const double Trip = std::floor(Dist / (Tile * Loop)), At = Dist / Tile - Trip * Loop;
		double Sum = 0.0, All = 0.0;
		for (const FTurn& T : Turns)
		{
			const double Long = T.To - T.From, S = std::fmin(std::fmax(At - T.From, 0.0), Long);
			auto Rise = [](double D) { const double K = std::fmin(D, 2.0) / 2.0; return 2.0 * (K * K * K - 0.5 * K * K * K * K) + std::fmax(0.0, D - 2.0); }; // l'aire sous la montée, puis le plein virage
			const double Out = S > Long - 2.0 ? Rise(S) - (S - (Long - 2.0)) + (1.0 - Rise(Long - S)) : Rise(S);
			Sum += T.Way * Out;
			All += T.Way * (Long - 2.0);
		}
		return float(std::fmod(HeadingTile * (Trip * All + Sum), 360.0));
	}
	/** 1 au milieu du pont, 0 ailleurs, sans à-coup. */
	inline float OnBridge(double Dist)
	{
		const double N = Dist / Tile, At = N - Loop * std::floor(N / Loop);
		const float K = float(std::fmin(1.0, std::fmax(0.0, std::fmin((At - (CanyonAt - 1.4)) / 1.6, (CanyonAt + CanyonLong - At) / 1.6))));
		return K * K * (3.f - 2.f * K);
	}
	// La vue à bord : plus rasante que dans la tour, pour voir l'horizon. Edge : où est le bas du train à l'image (0 milieu, 1 bord)
	constexpr float ViewPitch = 21.f, ViewBridge = 18.f, ViewEdge = 0.8f, ViewEdgeBridge = 0.55f;
	constexpr float ViewTight = 0.66f, ViewShare = 0.5f; // comme CloseDist et Closer (ArcCouchFrame.h)
	// Les wagons où l'on marche restent droits : la voie se courbe devant et derrière eux, la locomotive la suit, et le lointain
	// défile moins vite que le premier plan, comme dans un vrai virage. Les mêmes calculs sont dans la matière M_Desert.
	constexpr float BendMax = 1.f / 5200.f, BendFrom = HalfLong - 150.f, LagMax = 1.f / 16000.f, LagNear = -1500.f, LagFar = 6000.f;
	inline void Curve(float Way, float& X, float& Y)
	{
		const float U = std::fmax(0.f, std::fabs(Y) - BendFrom), Lag = Way * LagMax * std::fmin(LagFar, std::fmax(LagNear, X));
		X += 0.5f * Way * BendMax * U * U;
		Y -= Y * Lag;
	}

	/** Ce qu'on croise une fois par voyage : les briques d'un enfant géant, perdues dans le sable. Along, Away, Up : en mètres de modèle. */
	struct FLandmark { int Tile; const char* Model; float Along, Away, Up, Pitch, Yaw, Roll; };
	constexpr FLandmark Landmarks[] = {
		{ 1, "brique_4x8", 2.f, 12.5f, -0.5f, 24.f, 35.f, 14.f }, { 6, "brique_2x2", -6.f, -7.4f, -0.35f, -12.f, 20.f, 16.f }, { 9, "brique_1x1", 5.f, 7.f, -0.3f, 18.f, 50.f, -10.f },
		{ 11, "brique_4x4", -4.f, 15.f, -0.6f, -20.f, 65.f, 12.f }, { 23, "brique_2x2", 3.f, 9.f, -0.4f, 28.f, 10.f, 0.f }, { 28, "brique_4x8", 0.f, 17.f, -1.3f, 58.f, 80.f, 10.f },
		{ 33, "brique_1x1", -8.f, -7.f, -0.25f, 10.f, 30.f, 20.f }, { 36, "brique_4x4", 6.f, 11.f, -0.3f, 14.f, -25.f, -16.f } };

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
	constexpr float SignEvery = 9.f * Speed, SignSpread = 2.2f * Speed; // un toutes les 9 s environ à vitesse de croisière
	constexpr float SignWarn = 1.7f;              // la bande rouge apparaît sur les toits ce temps-là avant qu'il atteigne le premier
	constexpr float SignX = 150.f, SignHalf = 225.f; // il barre un côté du toit : de l'autre, on passe
	constexpr float SignFar = 9500.f;             // d'où il arrive, et où il disparaît
	struct FSign { double At; int Side; int Look; bool bThere; }; // At : la distance où il passe au milieu du train ; Side : -1 devant, 1 au fond

	inline unsigned Mix(unsigned K, unsigned Seed) { unsigned H = K * 2654435761u ^ (Seed * 40503u + 77u); H ^= H >> 15; H *= 2246822519u; H ^= H >> 13; H *= 3266489917u; return H ^ (H >> 16); }
	/** Le K-ième panneau : le même sur toutes les machines. Aucun sur le pont, son poteau n'aurait pas de pied. */
	inline FSign Sign(long long K, unsigned Seed)
	{
		const unsigned H = Mix(unsigned(K), Seed);
		const double At = double(K) * SignEvery + (int(H & 1023) / 1023.0 - 0.5) * SignSpread;
		return { At, H & 4096 ? 1 : -1, H & 65536 ? 2 : 1, Canyon((long long)std::floor(At / Tile + 0.5)) == 0 };
	}
	/** Reste-t-il moins que le temps d'avertir avant le premier toit ? */
	inline bool Warns(const FSign& S, double Dist, float V) { return S.At - Dist < HalfLong + SignWarn * V; }
	/** Entre deux images, le panneau est passé de Y0 à Y1 (il recule) : touche-t-il un corps dont les pieds sont là ? */
	inline bool Hits(const FSign& S, float Y0, float Y1, float X, float Y, float FeetZ)
	{
		return Y <= Y0 && Y > Y1 && std::fabs(X - S.Side * SignX) < SignHalf && FeetZ > RoofZ - 70.f;
	}
}
