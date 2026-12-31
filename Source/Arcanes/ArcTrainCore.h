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

	// ----- La petite porte au bout du wagon-prison : des bandits en sortent de plain-pied, sur le wagon à bétail -----
	constexpr int ExitCar = 7;
	constexpr float ExitX = -104.f;                              // son milieu, à côté de la rampe
	constexpr float ExitIn = Front(ExitCar) - 95.f, ExitOut = Rear(ExitCar + 1) + 125.f; // d'où il part, dans le sas ; où il arrive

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
	/** Ce qu'on traverse. Corniche : le nom est resté, mais plus rien ne tombe : c'est la plaine ; seule règle, pas de gare ici. */
	enum class EZone : unsigned char { Plaine, Cactus, Buttes, Corniche, Pont };
	struct FZone { int From; EZone Zone; }; // jusqu'à la suivante
	constexpr FZone Zones[] = { { 0, EZone::Plaine }, { 8, EZone::Cactus }, { 19, EZone::Corniche }, { 31, EZone::Buttes }, { CanyonAt, EZone::Pont }, { CanyonAt + CanyonLong, EZone::Plaine },
		{ 60, EZone::Buttes }, { 68, EZone::Cactus }, { 81, EZone::Corniche }, { 91, EZone::Plaine }, { 107, EZone::Buttes }, { 117, EZone::Plaine } };
	inline EZone ZoneOf(long long N) { const int K = Wrap(N); EZone Z = EZone::Plaine; for (const FZone& F : Zones) if (K >= F.From) Z = F.Zone; return Z; }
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
	inline double HeadingAll(double Dist) // sans repartir de zéro après un tour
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
		return HeadingTile * (Trip * All + Sum);
	}
	inline float Heading(double Dist) { return float(std::fmod(HeadingAll(Dist), 360.0)); }
	/** 1 au milieu du pont, 0 ailleurs, sans à-coup. */
	inline float OnBridge(double Dist)
	{
		const double N = Dist / Tile, At = N - Loop * std::floor(N / Loop);
		const float K = float(std::fmin(1.0, std::fmax(0.0, std::fmin((At - (CanyonAt - 1.4)) / 1.6, (CanyonAt + CanyonLong - At) / 1.6))));
		return K * K * (3.f - 2.f * K);
	}
	// La vue à bord : plus rasante que dans la tour, pour voir l'horizon. Edge : où est le bas du train à l'image (0 milieu, 1 bord)
	constexpr float ViewPitch = 16.f, ViewBridge = 16.f, ViewEdge = 0.8f, ViewEdgeBridge = 0.55f;
	constexpr float ViewHoof = 0.66f; // quand on galope devant le train : où sont les sabots
	constexpr float ViewTight = 0.66f, ViewShare = 0.5f; // comme CloseDist et Closer (ArcCouchFrame.h)
	// Les wagons où l'on marche restent droits : la voie se courbe devant et derrière eux, la locomotive la suit, et le lointain
	// défile moins vite que le premier plan, comme dans un vrai virage. Les mêmes calculs sont dans la matière M_Desert.
	// Tout se courbe autour de Focus, là où regarde la caméra : à moins de Plat de lui, le train est droit ; au-delà, hors de l'image, ses wagons suivent la voie.
	constexpr float BendMax = 1.f / 5200.f, BendFrom = 2990.f, LagMax = 1.f / 16000.f, LagNear = -1500.f, LagFar = 6000.f;
	constexpr float BendLong = 12000.f; // la voie tourne sur cette longueur, puis file droit : le paysage, qui va jusqu'à 600 m, ne s'enroule pas sur lui-même
	inline void Curve(float Way, float& X, float& Y, float Focus = 0.f, float Plat = BendFrom)
	{
		const float V = Y - Focus, U = std::fmax(0.f, std::fabs(V) - Plat), Lag = Way * LagMax * std::fmin(LagFar, std::fmax(LagNear, X));
		X += Way * BendMax * (U < BendLong ? 0.5f * U * U : BendLong * (U - 0.5f * BendLong));
		Y -= V * Lag;
	}

	// ----- L'arrière-plan : la vallée au pied du plateau. Des images superposées qui se répètent (Art/source/fond.py), plates, sans éclairage à calculer -----
	/** X : où elle est ; High, Low, Long : son haut, son bas et sa longueur avant répétition ; Rate : la part de la vitesse du train à laquelle elle défile. */
	struct FFond { const char* Image; float X, High, Low, Long, Rate; };
	constexpr float RimSize = 10.f * Size, RimZ = RailZ - 24.f * 100.f * RimSize; // l'anneau du ciel, assez loin pour que les montagnes passent devant
	constexpr int NumFonds = 2, NumRings = 2;
	constexpr FFond Fonds[NumFonds] = { { "T_Fond_nuages", 40000.f, 8900.f, -5600.f, 116000.f, 0.006f }, { "T_Fond_loin", 18500.f, 900.f, -4100.f, 62000.f, 0.012f } };
	// Seuls les nuages et les montagnes de l'horizon sont peints : ils font le tour, si loin que rien ne les croise. Vus du train, ils ont la taille qu'ils auraient posés à plat, à X.
	// Tout le reste du paysage est en vrais modèles posés sur la terre (Decor) : tout bouge ensemble, même dans un virage.
	/** At : à quelle distance ; Turns : combien de fois l'image se répète sur un tour ; Drop : de combien elle est abaissée ; FootHigh à FootLow : où son pied se perd dans la plaine (en degrés du regard) ; Haze : sa part de brume partout. */
	struct FRing { float At; int Turns; float Drop, FootHigh, FootLow, Haze; };
	constexpr FRing Rings[NumRings] = { { 200000.f, 2, -3.4f, -1000.f, -1001.f, 0.f }, { 170000.f, 2, 0.f, -0.8f, -4.5f, 0.f } }; // les nuages, assez haut pour qu'une mesa perdue dans la brume ne les coupe pas
	constexpr int RingSides = 64;
	constexpr float RingEyeX = -1806.f, RingEyeZ = 516.f;
	constexpr float RingZ(int I, float Z) { return RingEyeZ + Rings[I].At * ((Z - RingEyeZ) / (Fonds[I].X - RingEyeX) - Rings[I].Drop / 57.29578f); }
	constexpr float PlainRate = 0.15f; // la plaine de sable, sous l'horizon, est peinte par la matière du ciel (Art/source/ciel.py) : la part de la vitesse du train à laquelle elle recule
	// Le gros soleil couchant, peint dans le ciel (M_Ciel) : où il est à l'image, en degrés (à droite de l'axe de la vue, au-dessus de l'horizon), et son rayon.
	// Il se couche derrière les montagnes : plus bas que l'horizon, parce que le train longe un plateau. FogEnd : au-delà, plus de brume, les images ont déjà la leur.
	constexpr float SunSide = 13.f, SunUp = -1.7f, SunSize = 2.1f, SunSlide = 5.f, FogEnd = 7000.f;
	// La lumière du train vient du même côté que ce soleil : Key éclaire de face et à droite, Glow vient de derrière et dore les silhouettes, sans ombre
	constexpr float KeyYaw = -35.f, KeyPitch = -31.f, GlowYaw = -152.f, GlowPitch = -24.f;
	/** Où en est cette image, en longueurs d'image, de 0 à 1. Elle recule avec le train, suit en partie le regard, et tourne un peu avec la voie. */
	inline float FondAt(int I, double Dist, float Focus)
	{
		const FFond& F = Fonds[I];
		const double Turn = 0.08 * F.X / 57.29578 / F.Long; // bien moins que dans la réalité : le lointain doit rester calme, même dans un virage
		const double U = F.Rate * (Dist + Focus) / F.Long - (I < NumRings ? 0.0 : double(Focus) / F.Long) - Turn * HeadingAll(Dist + Focus);
		return float(U - std::floor(U));
	}

	// ----- Jusqu'où va le paysage. Les dalles se posent et s'enlèvent toujours derrière une brume devenue pleine : jamais sous les yeux du joueur -----
	/** Slots : dalles posées ; Behind : dont derrière le groupe. */
	struct FReach
	{
		int Behind, Slots;
		/** Plus loin que cela du groupe, chaque chose prend sa version « _loin » (Art/source/train.py) : même silhouette, bien moins de triangles. */
		float Near;
		/** Distance du groupe, le long de la voie, où il y a toujours de la terre, où que l'on soit sur une dalle. */
		constexpr float Rear() const { return float(Behind) * Tile; }
		constexpr float Front() const { return float(Slots - Behind - 1) * Tile; }
	};
	constexpr FReach ReachFar = { 10, 28, 9500.f }, ReachLight = { 6, 15, 6500.f }; // bonne machine : plus de 600 m devant ; qualité « Légère » et Deck : 290 m, donc une brume plus proche
	constexpr int MaxSlots = 28;
	/** Cette dalle est-elle vue de loin ? V : son milieu, depuis le groupe. bWas évite qu'elle change sans arrêt quand le groupe bouge un peu. */
	constexpr bool FarTile(float V, bool bWas, const FReach& R) { return (V < 0.f ? -V : V) > R.Near - (bWas ? 600.f : 0.f); }
	/** Une chose de cette dalle est-elle vue de loin ? Away : sa distance à la voie, en mètres de modèle. */
	constexpr bool FarProp(bool bTile, float Away, const FReach& R) { return bTile || (Away < 0.f ? -Away : Away) * Metre > R.Near; }
	constexpr float VeilEdge = 500.f, VeilFrom = 12500.f; // pleine 5 m avant le bout ; elle commence à 125 m : jamais dans un combat
	/** Part de brume à V cm du groupe le long de la voie droite. Le même calcul que ciel.voile (Art/source/ciel.py). */
	inline float Veil(float V, float Front, float Rear)
	{
		const float L = V > 0.f ? Front : Rear, K = std::fmin(1.f, std::fmax(0.f, (std::fabs(V) - VeilFrom) / std::fmax(1.f, L - VeilFrom)));
		return K * K * (3.f - 2.f * K);
	}

	// ----- Ce que le train soulève : la fumée qui file au-dessus de lui, la poussière sous ses roues, les cailloux qui sautent -----
	/** Une bouffée ou un caillou : sa place, dans le repère du train, et sa taille (0 : rien). */
	struct FPuff { float X, Y, Z, Scale, Yaw; };
	/** Un nombre de 0 à 1, toujours le même pour la même chose. */
	inline float Chance(long long N, int K) { const double S = std::sin(double(N % 100003) * 12.9898 + K * 78.233) * 43758.5453; return float(S - std::floor(S)); }
	/** Le numéro et le Y de la chose I d'une rangée posée tous les Step cm sur le sol qui recule, autour du regard. */
	inline long long InRow(int I, int Num, float Step, double Gone, float Focus, float& Y)
	{
		const long long N = (long long)std::floor((Gone + Focus) / Step) - Num / 2 + I;
		Y = float(double(N) * Step - Gone);
		return N;
	}
	constexpr float PipeZ = RailZ + 5.f * LocoSize * Metre, PipeY = LocoY + 1.98f * LocoSize * Metre;
	constexpr int NumPlume = 30, NumPlumeWide = 124, NumDust = 72, NumGrit = 26;
	/** Aux deux bouts d'une rangée, les bouffées naissent et meurent petites : rien ne surgit, même vu de loin. */
	inline float RowEnd(float V, float Half, float Fade) { const float K = std::fmin(1.f, std::fmax(0.f, (Half - std::fabs(V)) / Fade)); return K * K * (3.f - 2.f * K); }
	/** La fumée passe loin derrière le train, plus loin que les poteaux (sinon elle semble posée dessus), par paquets, avec des trous pour voir la vallée. Pace : 1 à la vitesse de croisière ; From : où est la cheminée (dans un virage, moins loin). */
	inline FPuff Plume(int I, double Dist, float Focus, float Pace, int Num = NumPlume, float From = PipeY)
	{
		FPuff P;
		const long long N = InRow(I, Num, 270.f, Dist, Focus, P.Y);
		const float Behind = From - P.Y, Grow = 1.f - std::exp(-std::fmax(0.f, Behind) / 2600.f), Wave = std::sin(float(N % 100003) * 0.33f), A = Chance(N, 1), B = Chance(N, 2);
		const float On = std::fmax(0.f, std::fmin(1.f, (Pace - 0.15f) / 0.5f)) * std::fmax(0.f, std::fmin(1.f, Behind / 500.f)) * std::fmax(0.f, std::fmin(1.f, (Wave - 0.05f) / 0.6f));
		P.X = 2500.f * Grow + 260.f * (A - 0.5f);
		P.Z = PipeZ - 300.f * Grow + 130.f * (B - 0.5f) + 30.f * Wave;
		P.Scale = On * (0.9f + 0.5f * Grow + 0.8f * A) * RowEnd(P.Y - Focus, 270.f * (Num / 2 - 1), 1500.f);
		P.Yaw = 360.f * B + 0.05f * Behind;
		return P;
	}
	/** La poussière naît aux roues et se défait 7 m plus loin. Elle reste sous le plancher : elle ne cache jamais un combat. */
	inline FPuff Dust(int I, double Dist, float Focus, float Pace)
	{
		FPuff P;
		const bool bNear = I % 2 == 0;
		const long long N = InRow(I / 2, NumDust / 2, 150.f, Dist * 0.85, Focus, P.Y);
		const float A = Chance(N, bNear ? 3 : 4), B = Chance(N, bNear ? 5 : 6), F = -P.Y / 700.f + 0.35f * A, Age = F - std::floor(F);
		P.Scale = std::fmax(0.f, std::fmin(1.5f, Pace)) * (0.14f + 0.36f * A * A) * std::sin(3.14159f * std::pow(Age, 0.6f)) * RowEnd(P.Y - Focus, 150.f * (NumDust / 4 - 1), 700.f);
		P.X = (bNear ? -1.f : 1.f) * (HalfWide + 40.f + 190.f * Age + 60.f * B);
		P.Z = RailZ + 15.f + 55.f * Age + 25.f * B;
		P.Yaw = 360.f * A + 120.f * Age;
		return P;
	}
	/** Des cailloux qui roulent et rebondissent le long de la voie, du côté de la caméra surtout. */
	inline FPuff Grit(int I, double Dist, float Focus, float Pace)
	{
		FPuff P;
		const long long N = InRow(I, NumGrit, 260.f, Dist * 0.93, Focus, P.Y);
		const float A = Chance(N, 7), B = Chance(N, 8), Hop = std::fabs(std::sin(P.Y / (170.f + 130.f * A) + 6.f * B));
		P.X = (N % 4 ? -1.f : 1.f) * (HalfWide + 60.f + 420.f * A);
		P.Z = RailZ + 95.f * Hop * B;
		P.Scale = std::fmin(1.f, Pace * 2.f) * (0.08f + 0.1f * B) * RowEnd(P.Y - Focus, 260.f * (NumGrit / 2 - 1), 700.f);
		P.Yaw = P.Y * 0.6f;
		return P;
	}

	/** Le long d'une voie qui tourne, les wagons gardent leur écart : où est, en Y, celui qui est à S cm du groupe en suivant les rails ? */
	inline float AlongCurve(float Way, float Y, float Focus, float Plat)
	{
		const float V = Y - Focus, S = std::fabs(V) - Plat, C = std::fabs(Way) * BendMax;
		if (S <= 0.f || C < 1e-8f) return Y;
		auto Arc = [C](float K) { return 0.5f * (K * std::sqrt(1.f + C * C * K * K) + std::asinh(C * K) / C); };
		float U = std::fmin(S, BendLong);
		if (S > Arc(BendLong)) U = BendLong + (S - Arc(BendLong)) / std::sqrt(1.f + C * C * BendLong * BendLong);
		else for (int i = 0; i < 4; ++i) U -= (Arc(U) - S) / std::sqrt(1.f + C * C * U * U);
		return Focus + (V > 0.f ? 1.f : -1.f) * (Plat + U);
	}

	/** Ce qu'on croise une fois par voyage. Along, Away, Up : en mètres de modèle ; bOnGround : Up part de la terre, sinon du rail.
	 *  Les briques sont rares et presque enfouies : on doit pouvoir faire le voyage sans les remarquer. */
	struct FLandmark { int Tile; const char* Model; float Along, Away, Up, Pitch, Yaw, Roll; float Scale; bool bOnGround; };
	constexpr FLandmark Landmarks[] = {
		{ 5, "desert_eolienne", 3.f, 16.5f, 0.f, 0.f, -12.f, 0.f, 1.15f, true }, { 14, "brique_1x1", 5.2f, 13.6f, -0.62f, 24.f, 50.f, -14.f, 1.f, true }, { 25, "brique_4x8", 4.f, 33.f, -2.2f, 68.f, 20.f, 12.f, 1.f, false },
		{ 35, "desert_arche", 0.f, 16.5f, -0.4f, 0.f, 90.f, 0.f, 1.f, true }, { 52, "desert_carcasse", -2.f, 16.5f, 0.f, 0.f, 100.f, 0.f, 1.2f, true }, { 53, "brique_2x2", -9.f, 16.5f, -0.75f, 30.f, 15.f, 8.f, 1.f, true },
		{ 65, "desert_arche", 4.f, 16.5f, -0.4f, 0.f, 90.f, 0.f, 1.1f, true }, { 78, "brique_4x4", -5.f, 16.5f, -0.95f, -32.f, 65.f, 16.f, 1.f, true }, { 101, "desert_eolienne", -6.f, 15.f, 0.f, 0.f, 8.f, 0.f, 1.f, true },
		{ 104, "desert_carcasse", 5.f, 16.5f, 0.f, 0.f, 60.f, 0.f, 1.5f, true }, { 112, "brique_1x1", -4.f, 16.5f, -0.55f, 14.f, -25.f, 28.f, 1.f, true } };

	/** Hauteur de la terre au-dessus du rail, en mètres de modèle : la même formule que desert_sol (Art/source/train.py).
	 *  Along : le long de la voie depuis le milieu d'une dalle ; Away : vers le fond. */
	inline float Ground(float Along, float Away)
	{
		const float W = 2.f * 3.14159265f / 28.f, D = std::fmax(0.f, std::fabs(Away) - 3.2f), K = std::fmin(1.f, D / 9.f);
		return -0.19f + 0.05f * std::sin(W * 3 * Along + Away * 1.3f) * std::fmin(1.f, D)
			+ K * (0.28f * std::sin(W * 2 * Along + Away * 0.33f) + 0.2f * std::sin(W * Along - Away * 0.21f + 1) + 0.16f * std::sin(W * 4 * Along + Away * 0.5f))
			+ 0.55f * K * K * (Away > 0 ? 1.f : 0.3f) + (Away < -20.f ? -0.004f * std::pow(-Away - 20.f, 1.3f) : 0.f)
			+ (Away > 43.f ? std::fmin(1.f, (Away - 43.f) / 40.f) * (0.4f * std::sin(W * Along + Away * 0.09f) * std::sin(Away * 0.13f) + 0.2f * std::sin(2 * W * Along - Away * 0.17f)) : 0.f);
	}

	// ----- Le relief et les plantes : de vrais modèles, sur la terre, des deux côtés -----
	/** Up : au-dessus de la terre ; en mètres de modèle, comme Along et Away. */
	struct FProp { const char* Model; float Along, Away, Up, Yaw, Scale; };
	/** Combien de ce modèle au plus sur une dalle ; bShadow : porte-t-il une ombre ? */
	struct FKind { const char* Model; int Most; bool bShadow; };
	constexpr FKind Kinds[] = { { "desert_mesa_1", 2, false }, { "desert_mesa_2", 2, false }, { "desert_mesa_3", 2, false }, { "desert_colline_1", 2, false }, { "desert_colline_2", 2, false }, { "desert_colline_3", 2, false },
		{ "desert_butte_1", 2, false }, { "desert_butte_2", 2, false }, { "desert_butte_3", 2, false }, { "desert_cactus_1", 5, true }, { "desert_cactus_2", 5, true }, { "desert_cactus_3", 5, true },
		{ "desert_rocher_1", 6, false }, { "desert_rocher_2", 6, false }, { "desert_rocher_3", 6, false }, { "desert_arche", 1, false }, { "desert_carcasse", 1, false },
		{ "western_eglise", 1, false }, { "western_ecurie", 1, false }, { "western_maison", 1, false }, { "western_chateau_eau", 1, false }, { "western_saloon", 1, false } };
	// Le départ est une image composée : une grande arche seule à droite, un village au pied d'une mesa à gauche, du vide entre les deux.
	struct FSetPiece { int Tile; FProp Prop; };
	constexpr int SetFrom = 3, SetTo = 17;
	constexpr FSetPiece SetPieces[] = {
		{ 8, { "desert_arche", 8.f, -62.f, -4.5f, 122.f, 2.1f } }, { 8, { "desert_carcasse", 0.f, -36.f, 0.f, 40.f, 1.3f } },
		{ 12, { "desert_mesa_2", 0.f, -108.f, -1.4f, 8.f, 1.5f } }, { 15, { "desert_mesa_3", 4.f, -100.f, -1.4f, -15.f, 1.6f } }, { 17, { "desert_mesa_1", 0.f, -92.f, -1.4f, 12.f, 1.5f } },
		{ 7, { "western_eglise", 6.f, 58.f, 0.f, 255.f, 1.25f } }, { 7, { "western_ecurie", -10.f, 50.f, 0.f, 245.f, 1.2f } }, { 8, { "western_maison", 0.f, 47.f, 0.f, 265.f, 1.15f } },
		{ 6, { "western_chateau_eau", 2.f, 62.f, 0.f, 180.f, 1.2f } }, { 8, { "western_saloon", 6.f, 66.f, 0.f, 250.f, 1.1f } },
		{ 7, { "desert_mesa_1", -4.f, 118.f, -1.4f, 10.f, 2.1f } }, { 10, { "desert_mesa_3", 0.f, 112.f, -1.4f, 0.f, 1.9f } }, { 11, { "desert_mesa_2", 10.f, 84.f, -1.4f, -20.f, 1.25f } },
		{ 15, { "desert_mesa_3", 0.f, 66.f, -1.4f, 10.f, 1.1f } }, { 10, { "desert_colline_2", 0.f, 70.f, -0.3f, 0.f, 1.f } }, { 17, { "desert_colline_1", 0.f, 58.f, -0.3f, 0.f, 1.2f } },
		{ 6, { "desert_cactus_3", -6.f, 38.f, 0.f, 40.f, 1.1f } }, { 6, { "desert_cactus_1", -3.f, 41.f, 0.f, 150.f, 1.9f } } };
	/** Appelle Put(FProp) pour chaque chose de la dalle N. Le grand relief reste le même à chaque voyage ; Plan change les plantes et les rochers. */
	template <class T> void Decor(long long N, int Plan, T&& Put)
	{
		if (Canyon(N)) return;
		const int Here = Wrap(N);
		int Draw = 0;
		long long Seed = Here * 37 + 11;
		auto In = [&Draw, &Seed](float A, float B) { return A + (B - A) * Chance(Seed, ++Draw); };
		auto Of = [&In](int Num) { const int K = int(In(0.f, float(Num))); return K < Num ? K : Num - 1; };
		static const char* const Mesa[] = { "desert_mesa_1", "desert_mesa_2", "desert_mesa_3" };
		static const char* const Hill[] = { "desert_colline_1", "desert_colline_2", "desert_colline_3" };
		static const char* const Butte[] = { "desert_butte_1", "desert_butte_2", "desert_butte_3" };
		if (Here >= SetFrom && Here <= SetTo) { for (const FSetPiece& S : SetPieces) if (S.Tile == Here) Put(S.Prop); }
		else
		{
			// un motif de dix dalles (360 m), toujours un peu autre : des massifs, puis des trouées sur le ciel
			const int K = Here % 10;
			auto Big = [&](const char* Model, float A0, float A1, float Up, float Turn, float S0, float S1) { const float Along = In(-8.f, 8.f), Away = In(A0, A1), Yaw = In(-Turn, Turn); Put(FProp{ Model, Along, Away, Up, Yaw, In(S0, S1) }); };
			// du côté du fond, derrière les combats
			if (K == 0 || K == 5) Big(Mesa[K == 5 ? 2 : Of(2)], 112.f, 138.f, -1.5f, 22.f, 1.1f, 1.5f);
			if (Here % 20 == 12) Big(Mesa[2], 66.f, 80.f, -1.2f, 22.f, 0.95f, 1.2f);
			if (K == 7) Big(Hill[Of(3)], 74.f, 92.f, -0.8f, 30.f, 0.9f, 1.2f);
			if (Here % 20 == 3) Big("desert_arche", 64.f, 76.f, -3.5f, 25.f, 1.5f, 1.9f);
			if (K == 2 || K == 9) Big(Butte[Of(3)], 44.f, 70.f, -0.8f, 180.f, 0.8f, 1.3f);
			// de l'autre côté, vu seulement dans les plans larges
			if (K == 0 || K == 5) Big(Mesa[1], -102.f, -88.f, -1.5f, 22.f, 1.3f, 1.8f);
			if (K == 2 || K == 7) Big(Mesa[0], -102.f, -88.f, -1.5f, 22.f, 1.3f, 1.8f);
			if (K == 3 || K == 8) Big(Mesa[2], -102.f, -88.f, -1.5f, 22.f, 1.3f, 1.8f);
			if (K == 1 || K == 6) Big(Mesa[2], -66.f, -58.f, -1.2f, 22.f, 0.7f, 0.9f);
			if (K == 4) Big(Hill[Of(3)], -70.f, -52.f, -0.2f, 30.f, 0.8f, 1.2f);
			if (K == 9) Big(Butte[Of(3)], -44.f, -34.f, -0.8f, 180.f, 0.7f, 1.f);
		}
		if (Here >= SetFrom && Here <= 10) return; // rien au hasard dans l'image du départ
		// Des plantes et des rochers par petits groupes, tous différents, puis plus rien pendant longtemps : jamais une rangée
		Seed = (Plan * 131LL + Here) * 37 + 23; Draw = 0;
		auto Group = [&](const char* const* Models, int NumModels, int Num, float Small, float Large, float Spread)
		{
			const float Side = In(0.f, 3.f) < 2.f ? 1.f : -1.f, Deep = In(0.f, 1.f), A = In(-13.f, 13.f), D = Side * (14.f + 44.f * std::pow(Deep, 1.6f));
			for (int I = 0; I < Num; ++I)
			{
				const float Turn = In(0.f, 6.2832f), Far = I ? Spread * In(0.35f, 1.6f) : 0.f, Along = A + Far * std::cos(Turn), Away = D + Far * std::sin(Turn), Yaw = In(0.f, 360.f);
				const float Scale = I ? In(Small, Large * 0.8f) : Large * In(0.75f, 1.f);
				const char* const Model = Models[Of(NumModels)];
				if (std::fabs(Away) > 12.5f) Put(FProp{ Model, Along, Away, 0.f, Yaw, Scale });
			}
		};
		static const char* const Cactus[] = { "desert_cactus_1", "desert_cactus_2", "desert_cactus_3" };
		static const char* const Rock[] = { "desert_rocher_1", "desert_rocher_2", "desert_rocher_3" };
		static const int Few[] = { 1, 1, 2, 3, 5 }, Some[] = { 1, 2, 4, 6 };
		if (In(0.f, 1.f) < (ZoneOf(N) == EZone::Cactus ? 0.55f : 0.28f)) { const int Num = Few[Of(5)]; Group(Cactus, 3, Num, 0.45f, 1.9f, In(2.5f, 6.f)); }
		if (In(0.f, 1.f) < 0.3f) { const int Num = Some[Of(4)]; Group(Rock, 3, Num, 0.2f, 1.9f, In(1.5f, 4.f)); }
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
	constexpr float SignFar = 21000.f;            // d'où il arrive, et où il disparaît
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
