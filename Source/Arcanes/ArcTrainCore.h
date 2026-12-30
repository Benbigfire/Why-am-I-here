// L'attaque du train : ses mesures, son plan, le monde qui recule et l'horaire des panneaux, sans aucune dépendance à Unreal.
// Se vérifie avec g++ seul : Outils/ApercuTrain/verif_niveau.cpp.
//
// Le train ne bouge pas : c'est le désert qui recule. Les héros et les ennemis marchent donc comme dans une salle ordinaire.
// Repère du jeu, en centimètres : +X = haut de l'écran, +Y = droite de l'écran, sens de marche. Plancher des wagons à Z = 0.
//
//   n°      1     2     3        4        5       6        7       8        9        10    11       12        13       14
//   wagon   plat  foin  galerie  galerie  coffre  citerne  prison  à bétail galerie  foin  citerne  voyageurs galerie  conduite  tender locomotive
//   dessus  0     130   0/380    0/380    0       215      380     0        0/380    130   215      380       0/380    0
//
// Une galerie a deux étages : un plancher à 0, large, où l'on passe en dessous, et un étage à 380 du côté du fond (X > DeckX). Le devant reste
// ouvert : la caméra voit les deux. Des rampes de planches mènent d'un dessus à l'autre.
#pragma once

#include "ArcCouchFrame.h"

#include <cmath>

namespace ArcTrain
{
	constexpr float Size = 1.3f;                 // échelle des modèles du train et du désert
	constexpr float Metre = 100.f * Size;            // un mètre de modèle, dans le jeu
	constexpr float RailZ = -1.3f * Metre;           // Z du dessus du rail ; le plancher est 1,30 m de modèle plus haut
	constexpr float HalfWide = 520.f;
	constexpr float Flat = 7.f * Metre, Coach = 8.4f * Metre, Gap = 90.f;
	constexpr float RoofZ = 2.92f * Metre;        // le dessus des plus hauts : c'est là que passent les panneaux
	constexpr float DeckX = -60.f, DeckThick = 30.f; // l'étage d'une galerie commence là et va jusqu'au bord du fond

	/** Un wagon où l'on marche. Rear : son bord arrière ; Top : la hauteur de son dessus ; bDeck : une galerie, avec un étage à RoofZ en plus. */
	struct FCar { const char* Model; float Long, Top; bool bDeck; float Rear; float Front() const { return Rear + Long; } bool High() const { return bDeck || Top >= RoofZ; } };
	constexpr int Cars = 14;
	struct FTrain
	{
		FCar Car[Cars];
		constexpr const FCar& operator[](int I) const { return Car[I]; }
		constexpr const FCar* begin() const { return Car; }
		constexpr const FCar* end() const { return Car + Cars; }
	};
	constexpr float TrainLong = 7 * Flat + 7 * Coach + (Cars - 1) * Gap, HalfLong = TrainLong * 0.5f;
	constexpr FTrain Assemble()
	{
		FTrain T{ { { "train_wagon_plat", Flat, 0.f, false, 0.f }, { "train_wagon_foin", Flat, 130.f, false, 0.f }, { "train_galerie_1", Coach, 0.f, true, 0.f }, { "train_galerie_2", Coach, 0.f, true, 0.f },
			{ "train_wagon_plat", Flat, 0.f, false, 0.f }, { "train_citerne", Flat, 215.f, false, 0.f }, { "train_wagon_prison", Coach, RoofZ, false, 0.f }, { "train_wagon_betail", Coach, 0.f, false, 0.f },
			{ "train_galerie_1", Coach, 0.f, true, 0.f }, { "train_wagon_plat", Flat, 0.f, false, 0.f }, { "train_citerne", Flat, 215.f, false, 0.f }, { "train_voiture_fermee", Coach, RoofZ, false, 0.f },
			{ "train_galerie_2", Coach, 0.f, true, 0.f }, { "train_wagon_plat", Flat, 0.f, false, 0.f } } };
		float Y = -HalfLong;
		for (int i = 0; i < Cars; ++i) { T.Car[i].Rear = Y; Y += T.Car[i].Long + Gap; }
		return T;
	}
	constexpr FTrain Train = Assemble();
	constexpr float Rear(int N) { return Train[N - 1].Rear; }                    // du wagon numéro N, compté depuis la queue
	constexpr float Front(int N) { return Train[N - 1].Rear + Train[N - 1].Long; }
	/** Le wagon à cet endroit, de 0 à Cars - 1 (entre deux : celui de derrière). */
	inline int CarAt(float Y) { int I = 0; while (I + 1 < Cars && Y >= Train[I + 1].Rear) ++I; return I; }
	constexpr float TenderY = HalfLong + 3.f * Metre, LocoY = HalfLong + 9.9f * Metre; // agrandis 1,4 fois (GRANDE dans train.py)
	constexpr float LocoSize = 1.4f;

	/** Rampe d'un dessus à l'autre. X : son axe ; TopY : où elle touche le wagon le plus haut ; Dir : vers où elle monte. */
	constexpr float RampHalf = 140.f, RampX = HalfWide - RampHalf;
	struct FRise { const char* Model; float X, TopY, Dir, Long, Z0, Z1; float Foot() const { return TopY - Dir * Long; } };
	constexpr int NumRises = 13;
	constexpr FRise Rises[NumRises] = {
		{ "train_rampe_4", RampX, Rear(2), 1.f, 180.f, 0.f, 130.f }, { "train_rampe_5", RampX, Rear(3), 1.f, 325.f, 130.f, RoofZ }, { "train_rampe_4", -RampX, Front(2), -1.f, 180.f, 0.f, 130.f },
		{ "train_rampe", RampX, Front(4), -1.f, 480.f, 0.f, RoofZ }, { "train_rampe_2", -RampX, Rear(6), 1.f, 290.f, 0.f, 215.f }, { "train_rampe_3", RampX, Rear(7), 1.f, 215.f, 215.f, RoofZ },
		{ "train_rampe", RampX, Front(7), -1.f, 480.f, 0.f, RoofZ }, { "train_rampe", RampX, Rear(9), 1.f, 480.f, 0.f, RoofZ },
		{ "train_rampe", RampX, Front(9), -1.f, 480.f, 0.f, RoofZ }, { "train_rampe_2", -RampX, Rear(11), 1.f, 290.f, 0.f, 215.f }, { "train_rampe_3", RampX, Rear(12), 1.f, 215.f, 215.f, RoofZ },
		{ "train_rampe", -RampX, Front(12), -1.f, 480.f, 0.f, RoofZ }, { "train_rampe", RampX, Front(13), -1.f, 480.f, 0.f, RoofZ } };

	// ----- La voiture des voyageurs : quatre fenêtres sans vitre du côté de la caméra. Les bandits y attendent, puis sortent par là et se hissent sur le toit -----
	constexpr int CoachCar = 12, NumWindows = 4;
	constexpr float WindowX = -430.f, BenchZ = 60.f; // debout sur la banquette, derrière l'appui
	constexpr float DoorX = -30.f;                   // d'où il vient : derrière le rideau du couloir, en face
	constexpr float WindowY(int I) { return Rear(CoachCar) + Coach * (float(I) + 0.5f) / float(NumWindows); }

	// ----- Les cabines à toit, sur deux wagons hauts : des bandits montent de l'intérieur et sortent par la porte. À l'approche d'un panneau qui balaie leur côté, elles rentrent dans le wagon -----
	constexpr int NumCabins = 2;
	constexpr float CabinX = 330.f, CabinR = 160.f, CabinOff = 45.f, CabinHigh = 250.f; // deux cercles l'entourent, de part et d'autre de son milieu
	constexpr float CabinY(int I) { return I ? Rear(CoachCar) + Coach * 0.5f + 175.f : Rear(7) + Coach * 0.5f; } // un passage libre à chaque bout, pour les rampes et les étages
	constexpr int CabinCar(int I) { return I ? CoachCar : 7; }
	constexpr float CabinDoor = -86.f, CabinOut = 80.f, CabinStep = 44.f, CabinDeep = 200.f; // la porte, depuis son milieu ; où l'on sort ; son plancher au-dessus du toit ; d'où l'on monte
	constexpr float CabinSink = 205.f;            // rentrée, il n'en dépasse que le toit : le bas d'un panneau passe 160 cm au-dessus du wagon
	/** 0 : dehors ; 1 : rentrée. Wait : dans combien de secondes le panneau sera sur elle, négatif s'il est passé. */
	inline float Duck(float Wait)
	{
		const float K = std::fmax(0.f, std::fmin(1.f, Wait > 0.f ? (1.f - Wait) / 0.45f : (1.f + Wait) / 0.6f));
		return K * K * (3.f - 2.f * K);
	}

	constexpr int VaultCar = 5;
	constexpr float VaultX = -290.f, VaultY = Rear(VaultCar) + Flat * 0.5f, VaultR = 120.f; // on en fait le tour
	constexpr float LeverX = -330.f, LeverY = HalfLong - 62.f, LeverZ = 0.f; // le poste de conduite, au bout du dernier wagon, derrière le tender

	// ----- À côté du train : les couloirs des chevaux et des chariots -----
	constexpr float LaneX = HalfWide + 330.f;     // axe du couloir ; libre sur 200 cm de part et d'autre
	/** Ce qui se passe loin du groupe ne le concerne pas : cavaliers, chariots et renforts arrivent à sa hauteur, sur cette demi-longueur. */
	constexpr float NearHalf = 2600.f;

	// ----- Le quai d'une gare : il longe le train du côté du fond, à la hauteur des planchers -----
	constexpr float QuayDeep = 1000.f, QuayStep = 500.f, QuayHalf = 4.f * QuayStep;
	constexpr float QuayPiece = 2.f * HalfLong / 30.f; // le bord du fond s'ouvre par morceaux de cette longueur, qui tombent juste au bout du train
	/** Par où l'on descend : le bord du fond d'un wagon plat, là où aucune rampe ne le longe. Le marchand est toujours juste en face. */
	constexpr int NumDoors = 4;
	constexpr float Doors[NumDoors] = { (Rear(1) + Rear(2) - 180.f) * 0.5f, (Front(4) + 480.f + Front(5)) * 0.5f, (Front(9) + 480.f + Front(10)) * 0.5f, (Front(13) + 480.f + Front(14)) * 0.5f };
	constexpr float DoorHalf = 200.f; // la moitié du tapis
	/** Où s'arrête le milieu du quai pour un groupe qui est là : devant le wagon plat le plus proche. */
	inline float QuayAt(float Y)
	{
		float Best = Doors[0];
		for (float D : Doors) if (std::fabs(D - Y) < std::fabs(Best - Y)) Best = D;
		return Best;
	}

	// ----- La marche : tout ce qui bouge suit la distance parcourue, pas l'heure. Le train peut donc ralentir, repartir ou s'arrêter -----
	constexpr float Speed = 21.f * Metre;         // vitesse de croisière, cm/s
	constexpr float Notches[4] = { 0.f, 0.4f * Speed, Speed, 1.5f * Speed }; // arrêt, frein, croisière, pleine vapeur
	constexpr float Accel = 700.f, Brake = 1500.f, StationBrake = 480.f;

	/** Ordre donné au train à l'heure T0. Chaque machine en déduit la même distance, sans rien recevoir de plus. */
	struct FDrive
	{
		double T0 = 0.0, D0 = 0.0;
		float V0 = Speed, Goal = Speed;
		float Hold = 0.f;     // garde d'abord son allure pendant ce temps : la gare est annoncée avant qu'on freine
		float Slow = Brake;

		float Rate() const { return Goal > V0 ? Accel : -Slow; }
		/** Quand il aura pris l'allure demandée. */
		double Settled() const { return T0 + Hold + double(Goal - V0) / Rate(); }
		float SpeedAt(double T) const
		{
			const float V = V0 + Rate() * float(std::fmax(0.0, T - T0 - Hold));
			return Goal > V0 ? std::fmin(V, Goal) : std::fmax(V, Goal);
		}
		double DistAt(double T) const
		{
			const double All = std::fmax(0.0, T - T0), S = std::fmax(0.0, All - Hold), Turn = std::fmin(S, double(Goal - V0) / Rate());
			return D0 + V0 * std::fmin(All, double(Hold)) + V0 * Turn + 0.5 * Rate() * Turn * Turn + Goal * (S - Turn);
		}
		/** Le même train, avec un nouvel ordre. */
		FDrive To(double T, float NewGoal) const { FDrive N; N.T0 = T; N.D0 = DistAt(T); N.V0 = SpeedAt(T); N.Goal = NewGoal; return N; }
	};

	// ----- Le parcours : des dalles de 28 m de modèle. Dalle 0 : là où est le milieu du train au départ -----
	constexpr float Tile = 28.f * Metre;
	constexpr int Loop = 120;                     // 2 min 40 de voyage à vitesse de croisière, puis les mêmes lieux reviennent, garnis autrement
	constexpr int CanyonAt = 44, CanyonLong = 5;  // le pont traverse ces dalles
	constexpr float StartAt = 2.5f * 28.f * Metre; // le train part d'ici, dans une courbe : le plan d'ouverture le montre en entier
	inline int Wrap(long long N) { return int(((N % Loop) + Loop) % Loop); }
	/** 0 : désert ; 1 à 5 : la dalle du canyon. */
	inline int Canyon(long long N) { const int K = Wrap(N) - CanyonAt; return K >= 0 && K < CanyonLong ? K + 1 : 0; }
	/** De combien de cm le canyon est plus bas que la voie, ici. At : le long de la voie (la distance du train + Y) ; Away : X. 0 : du sable, même sur une dalle
	 *  du canyon, dont les bords n'y sont pas encore. La même formule que canyon_z (Art/source/train.py). */
	inline float GorgeAt(double At, float Away)
	{
		const double N = At / Tile + 0.5, K = N - Loop * std::floor(N / Loop) - CanyonAt;
		if (K < 0.0 || K >= CanyonLong) return 0.f;
		const float X = float(K) * 28.f, Y = Away / Metre, Bed = 70.f + 7.f * std::sin(Y * 0.045f) + 4.f * std::sin(Y * 0.09f + 1.f);
		const float U = std::fabs(X - Bed) + 1.6f * std::sin(Y * 0.31f + X * 0.05f) + 1.1f * std::sin(Y * 0.73f + 2.f);
		const float E = 4.f * std::fmax(0.f, std::fmin(1.f, (47.f - U) / 19.f)), Step = std::floor(E); // quatre terrasses
		return 26.f * Metre * std::fmin(1.f, (Step + std::fmax(0.f, std::fmin(1.f, (E - Step - 0.42f) / 0.34f))) / 4.f);
	}
	/** Ce qu'on traverse. Corniche : le canyon longe la voie, du côté du fond. */
	enum class EZone : unsigned char { Plaine, Cactus, Buttes, Corniche, Pont };
	struct FZone { int From; EZone Zone; }; // jusqu'à la suivante
	constexpr FZone Zones[] = { { 0, EZone::Plaine }, { 8, EZone::Cactus }, { 19, EZone::Corniche }, { 31, EZone::Buttes }, { CanyonAt, EZone::Pont }, { CanyonAt + CanyonLong, EZone::Plaine },
		{ 60, EZone::Buttes }, { 68, EZone::Cactus }, { 81, EZone::Corniche }, { 91, EZone::Plaine }, { 107, EZone::Buttes }, { 117, EZone::Plaine } };
	inline EZone ZoneOf(long long N) { const int K = Wrap(N); EZone Z = EZone::Plaine; for (const FZone& F : Zones) if (K >= F.From) Z = F.Zone; return Z; }
	/** 0 : pas de corniche ; 1 : elle commence sur cette dalle ; 2 : elle continue ; 3 : elle finit. */
	inline int Ledge(long long N) { return ZoneOf(N) != EZone::Corniche ? 0 : ZoneOf(N - 1) != EZone::Corniche ? 1 : ZoneOf(N + 1) != EZone::Corniche ? 3 : 2; }
	/** Un cavalier ou un chariot a-t-il de la terre à côté du train, près de Focus (le Y du groupe), ici et sur les Ahead cm à venir ? */
	inline bool HasLanes(double Dist, float Ahead, float Focus = 0.f)
	{
		const long long A = (long long)std::floor((Dist + Focus - NearHalf - 400.0) / Tile + 0.5), B = (long long)std::floor((Dist + Focus + NearHalf + 400.0 + Ahead) / Tile + 0.5);
		for (long long N = A; N <= B; ++N) if (Canyon(N)) return false;
		return true;
	}
	struct FTurn { float From, To, Way; };
	constexpr FTurn Turns[] = { { 0.5f, 10.f, 0.6f }, { 20.f, 30.f, -0.6f }, { 33.f, 41.3f, 1.f }, { 51.f, 60.f, -0.8f }, { 62.f, 70.f, 0.9f }, { 74.f, 82.f, -1.f }, { 84.f, 92.f, 0.7f }, { 99.f, 108.f, -0.8f }, { 110.f, 118.f, 1.f } };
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
	/** Peut-on s'arrêter en gare ici (milieu du quai) ? Voie droite, et de la terre derrière le quai. */
	inline bool CanStop(double At)
	{
		for (double K = -0.8; K < 0.85; K += 0.2)
		{
			const EZone Z = ZoneOf((long long)std::floor(At / Tile + K + 0.5));
			if (Bend(At + K * Tile) != 0.f || Z == EZone::Corniche || Z == EZone::Pont) return false;
		}
		return true;
	}
	// ----- L'arrêt en gare : un panneau annonce, le train freine doucement, le quai est là où est le groupe -----
	constexpr float CallTime = 2.6f;              // coup de sifflet, ce temps-là avant de freiner
	constexpr float BrakeLong = Speed * Speed / (2.f * StationBrake);
	/** Lancé à sa vitesse de croisière à la distance Dist, combien de temps doit-il la garder avant de freiner pour s'arrêter à un endroit qui convient ? */
	inline float HoldFor(double Dist, float QuayY)
	{
		for (float Hold = 4.f; Hold < 60.f; Hold += 0.1f) if (CanStop(Dist + Speed * Hold + BrakeLong + QuayY)) return Hold;
		return 4.f;
	}
	/** Où est planté le panneau qui annonce la gare : il passe devant le groupe au coup de sifflet. */
	inline double CallAt(double StationAt) { return StationAt - BrakeLong - Speed * (CallTime - 0.7f); }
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
	constexpr float ViewHoof = 0.66f; // quand on galope devant le train : où sont les sabots
	constexpr float ViewTight = 0.66f, ViewShare = 0.5f; // comme CloseDist et Closer (ArcCouchFrame.h)
	// Les wagons où l'on marche restent droits : la voie se courbe devant et derrière eux, la locomotive la suit, et le lointain
	// défile moins vite que le premier plan, comme dans un vrai virage. Les mêmes calculs sont dans la matière M_Desert.
	// Tout se courbe autour de Focus, là où regarde la caméra : à moins de Plat de lui, le train est droit ; au-delà, hors de l'image, ses wagons suivent la voie.
	constexpr float BendMax = 1.f / 5200.f, BendFrom = 2990.f, LagMax = 1.f / 16000.f, LagNear = -1500.f, LagFar = 6000.f;
	inline void Curve(float Way, float& X, float& Y, float Focus = 0.f, float Plat = BendFrom)
	{
		const float V = Y - Focus, U = std::fmax(0.f, std::fabs(V) - Plat), Lag = Way * LagMax * std::fmin(LagFar, std::fmax(LagNear, X));
		X += 0.5f * Way * BendMax * U * U;
		Y -= V * Lag;
	}

	/** Le long d'une voie qui tourne, les wagons gardent leur écart : où est, en Y, celui qui est à S cm du groupe en suivant les rails ? */
	inline float AlongCurve(float Way, float Y, float Focus, float Plat)
	{
		const float V = Y - Focus, S = std::fabs(V) - Plat, C = std::fabs(Way) * BendMax;
		if (S <= 0.f || C < 1e-8f) return Y;
		float U = S;
		for (int i = 0; i < 4; ++i) { const float Q = std::sqrt(1.f + C * C * U * U); U -= (0.5f * (U * Q + std::asinh(C * U) / C) - S) / Q; }
		return Focus + (V > 0.f ? 1.f : -1.f) * (Plat + U);
	}

	/** Ce qu'on croise une fois par voyage. Along, Away, Up : en mètres de modèle ; bOnGround : Up part de la terre, sinon du rail.
	 *  Les briques sont rares et presque enfouies : on doit pouvoir faire le voyage sans les remarquer. */
	struct FLandmark { int Tile; const char* Model; float Along, Away, Up, Pitch, Yaw, Roll; float Scale; bool bOnGround; };
	constexpr FLandmark Landmarks[] = {
		{ 5, "desert_eolienne", 3.f, 19.f, 0.f, 0.f, -12.f, 0.f, 1.15f, true }, { 14, "brique_1x1", 5.2f, 13.6f, -0.62f, 24.f, 50.f, -14.f, 1.f, true }, { 25, "brique_4x8", 4.f, 78.5f, -10.5f, 68.f, 20.f, 12.f, 1.f, false },
		{ 35, "desert_arche", 0.f, 27.f, -0.4f, 0.f, 90.f, 0.f, 1.f, true }, { 52, "desert_carcasse", -2.f, 20.f, 0.f, 0.f, 100.f, 0.f, 1.2f, true }, { 53, "brique_2x2", -9.f, 25.f, -0.75f, 30.f, 15.f, 8.f, 1.f, true },
		{ 65, "desert_arche", 4.f, 36.f, -0.4f, 0.f, 70.f, 0.f, 1.35f, true }, { 78, "brique_4x4", -5.f, 31.f, -0.95f, -32.f, 65.f, 16.f, 1.f, true }, { 101, "desert_eolienne", -6.f, 15.f, 0.f, 0.f, 8.f, 0.f, 1.f, true },
		{ 104, "desert_carcasse", 5.f, 33.f, 0.f, 0.f, 60.f, 0.f, 1.5f, true }, { 112, "brique_1x1", -4.f, 30.f, -0.55f, 14.f, -25.f, 28.f, 1.f, true } };

	/** Hauteur de la terre au-dessus du rail, en mètres de modèle : la même formule que desert_sol (Art/source/train.py).
	 *  Along : le long de la voie depuis le milieu d'une dalle ; Away : vers le fond. */
	inline float Ground(float Along, float Away)
	{
		const float W = 2.f * 3.14159265f / 28.f, D = std::fmax(0.f, std::fabs(Away) - 3.2f), K = std::fmin(1.f, D / 9.f);
		return -0.19f + 0.05f * std::sin(W * 3 * Along + Away * 1.3f) * std::fmin(1.f, D)
			+ K * (0.28f * std::sin(W * 2 * Along + Away * 0.33f) + 0.2f * std::sin(W * Along - Away * 0.21f + 1) + 0.16f * std::sin(W * 4 * Along + Away * 0.5f))
			+ 0.55f * K * K * (Away > 0 ? 1.f : 0.3f);
	}

	// ----- Le plan d'ouverture : de loin, tout le train dans sa courbe, puis la caméra revient sur les héros -----
	constexpr float OpenHold = 4.6f, OpenBack = 2.6f; // secondes
	/** 1 : plan éloigné ; 0 : vue du jeu. Since : depuis que le train est parti. */
	inline float Opening(double Since)
	{
		const float K = 1.f - float(std::fmin(1.0, std::fmax(0.0, (Since - OpenHold) / OpenBack)));
		return Since < 0.0 ? 1.f : K * K * (3.f - 2.f * K);
	}
	constexpr float OpenX = -4200.f, OpenY = -9000.f, OpenZ = 2300.f, OpenYaw = 52.f, OpenPitch = 12.f; // l'oeil : près de la queue, il regarde vers l'avant

	// ----- L'arrivée en gare : la caméra recule pour montrer la gare entière, puis revient -----
	constexpr float ShowBefore = 2.8f, ShowIn = 1.9f, ShowHold = 2.6f, ShowOut = 1.8f; // secondes : le mouvement commence ShowBefore avant l'arrêt
	constexpr float ShowTime = ShowIn + ShowHold + ShowOut - ShowBefore;               // et finit tant de temps après
	/** 1 : toute la gare ; 0 : vue du jeu. Since : depuis l'arrêt complet, négatif avant. */
	inline float Showing(double Since)
	{
		const double T = Since + ShowBefore;
		const float K = float(std::fmax(0.0, std::fmin(1.0, std::fmin(T / ShowIn, (ShowIn + ShowHold + ShowOut - T) / ShowOut))));
		return K * K * (3.f - 2.f * K);
	}
	constexpr float ShowX = -3450.f, ShowY = -1200.f, ShowZ = 1180.f, ShowYaw = 13.f, ShowPitch = 6.5f; // l'oeil, Y depuis le milieu du quai ; assez loin pour garder un héros resté au bord du premier wagon

	// ----- La vue du quai : dès que quelqu'un traverse, la caméra passe par-dessus le train et montre le marchand, le quai et le tapis -----
	constexpr float ViewQuay = 44.f;              // assez à pic pour voir par-dessus les wagons voisins
	constexpr float QuayShown = 640.f;            // de part et d'autre du marchand
	/** Le cadrage du quai : le marchand et ses socles toujours à l'image, et tous les héros. Heroes : leurs pieds. */
	inline ArcCouchFrame::FFrame QuayFrame(const ArcCouchFrame::FPoint* Heroes, int N, float QuayY, float Aspect, ArcCouchFrame::FAngle& View)
	{
		using namespace ArcCouchFrame;
		View.Pitch = ViewQuay;
		const FPoint Quay[4] = { { HalfWide - 130.f, QuayY - QuayShown, 0.f }, { HalfWide - 130.f, QuayY + QuayShown, 0.f }, { HalfWide + 800.f, QuayY - QuayShown, 330.f }, { HalfWide + 800.f, QuayY + QuayShown, 330.f } };
		return UnderBanner(Fit(Quay, 4, Aspect, View), Heroes, N, Aspect, View);
	}
	constexpr float QuayNear = 1500.f;            // à l'arrêt, ceux qui sont plus loin que cela rejoignent le tapis
	constexpr float QuayLost = 2200.f;            // quelqu'un repart plus loin que cela : le marchand serait minuscule, la vue ordinaire reprend et garde tout le monde
	/** Ce héros est-il sur le quai, ou sur le point d'y passer ? */
	inline bool AtDoor(float X, float Y, float QuayY) { return X > HalfWide - 40.f || (X > -150.f && std::fabs(Y - QuayY) < 420.f); }

	// ----- Les panneaux au-dessus des toits -----
	constexpr float SignEvery = 9.f * Speed, SignSpread = 2.2f * Speed; // un toutes les 9 s environ à vitesse de croisière
	constexpr float SignWarn = 1.7f;              // la bande rouge apparaît sur les toits ce temps-là avant qu'il atteigne le premier
	constexpr float SignX = 245.f, SignHalf = 255.f; // il barre un côté du toit : de l'autre, on passe
	constexpr float SignFar = 15500.f;            // d'où il arrive, et où il disparaît
	struct FSign { double At; int Side; int Look; bool bThere; }; // At : la distance où il passe au milieu du train ; Side : -1 devant, 1 au fond

	inline unsigned Mix(unsigned K, unsigned Seed) { unsigned H = K * 2654435761u ^ (Seed * 40503u + 77u); H ^= H >> 15; H *= 2246822519u; H ^= H >> 13; H *= 3266489917u; return H ^ (H >> 16); }
	/** Le K-ième panneau : le même sur toutes les machines. Aucun sur le pont, son poteau n'aurait pas de pied. */
	inline FSign Sign(long long K, unsigned Seed)
	{
		const unsigned H = Mix(unsigned(K), Seed);
		const double At = double(K) * SignEvery + (int(H & 1023) / 1023.0 - 0.5) * SignSpread;
		return { At, H & 4096 ? 1 : -1, H & 65536 ? 2 : 1, Canyon((long long)std::floor(At / Tile + 0.5)) == 0 };
	}
	/** Reste-t-il moins que le temps d'avertir avant le bout avant de ce wagon ? */
	inline bool Warns(const FSign& S, double Dist, float V, int Car = Cars - 1) { return S.At - Dist < Train[Car].Front() + SignWarn * V; }
	/** Balaie-t-il un dessus de ce wagon ? L'étage d'une galerie n'occupe que le côté du fond. */
	inline bool Sweeps(const FSign& S, int Car) { return Train[Car].bDeck ? S.Side > 0 : Train[Car].High(); }
	/** Entre deux images, le panneau est passé de Y0 à Y1 (il recule) : touche-t-il un corps dont les pieds sont là ? */
	inline bool Hits(const FSign& S, float Y0, float Y1, float X, float Y, float FeetZ)
	{
		return Y <= Y0 && Y > Y1 && std::fabs(X - S.Side * SignX) < SignHalf && FeetZ > RoofZ - 70.f && Sweeps(S, CarAt(Y));
	}
}
