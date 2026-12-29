// La dynamite des bandits, le coffre-fort du train et le galop des chevaux : les réglages et les calculs, sans Unreal.
// Outils/VerifDynamite les vérifie avec g++.
//
// La règle (demande de Benjamin, 29 décembre) : un bandit lance sa dynamite ; une fois au sol, on a quelques secondes pour la renvoyer
// avec une touche. Renvoyée sur le coffre-fort, elle l'abîme ; au bout de quelques coups il s'ouvre et donne de l'argent à tout le monde.
#pragma once

#include <algorithm>
#include <cmath>

namespace ArcDyna
{
	// ----- Réglages -----
	inline float Fuse = 3.f;          // secondes avant l'explosion, une fois au sol
	inline float KickFuse = 1.2f;     // renvoyée sans rien toucher : au moins ce temps-là avant d'exploser
	inline float Radius = 270.f;      // rayon de l'explosion (cm)
	inline float KickPower = 90.f;    // dégâts aux bandits quand un héros l'a renvoyée (multipliés par sa force)
	inline int SafeHits = 3;          // explosions pour ouvrir le coffre-fort
	inline int SafeCoins = 90;        // pièces pour chaque héros
	constexpr int MaxLive = 3;        // pas plus de dynamites à la fois : au-delà, on ne lit plus le danger
	constexpr float Reach = 230.f;    // distance à laquelle on peut la renvoyer
	constexpr float Early = 0.3f;     // encore en l'air, mais sur le point de tomber : la touche marche déjà
	constexpr float Range = 1150.f;   // aussi loin qu'un héros l'envoie
	constexpr float SafeRange = 1600.f; // le coffre l'attire d'encore plus loin
	constexpr float SafeGrip = 120.f; // demi-largeur du coffre, ajoutée au rayon de l'explosion

	struct FPt { float X = 0.f, Y = 0.f; };

	inline float Dist(const FPt& A, const FPt& B) { return std::hypot(A.X - B.X, A.Y - B.Y); }
	inline float Sat(float V) { return std::min(1.f, std::max(0.f, V)); }
	inline float Smooth(float V) { V = Sat(V); return V * V * (3.f - 2.f * V); }
	/** Angle entre deux directions, 0 à 180 degrés. */
	inline float Between(const FPt& A, const FPt& B)
	{
		const float L = std::hypot(A.X, A.Y) * std::hypot(B.X, B.Y);
		return L < 1e-4f ? 0.f : std::acos(std::min(1.f, std::max(-1.f, (A.X * B.X + A.Y * B.Y) / L))) * 57.29578f;
	}

	// ----- Vol -----
	inline float FlightTime(float D) { return std::min(0.75f, std::max(0.32f, D / 1500.f)); }
	inline float FlightTop(float D) { return 70.f + 0.2f * D; }
	/** Hauteur au-dessus de la ligne droite, K de 0 (départ) à 1 (arrivée). */
	inline float Lob(float K, float Top) { K = Sat(K); return 4.f * Top * K * (1.f - K); }

	/**
	 * Le joueur veut-il l'envoyer sur le coffre ? Aim : ce qu'il vise, depuis lui.
	 * À la souris, un cône de 40 degrés, ou le curseur près du coffre. À la manette, tout le côté où pousse le stick ; stick au repos : toujours.
	 */
	inline bool WantsSafe(const FPt& Me, const FPt& Aim, const FPt& Safe, bool bPad, bool bSteering)
	{
		const float D = Dist(Me, Safe);
		if (D > SafeRange) return false;
		if (bPad && !bSteering) return true;
		if (!bPad && Dist(Aim, Safe) < 260.f) return true;
		return Between({ Aim.X - Me.X, Aim.Y - Me.Y }, { Safe.X - Me.X, Safe.Y - Me.Y }) < (bPad ? 65.f : 40.f);
	}

	/** Ce qu'il vise, ramené à la portée d'un renvoi, et jamais à ses propres pieds. */
	inline FPt Clip(const FPt& Me, const FPt& Aim)
	{
		const float D = Dist(Me, Aim);
		if (D < 1.f) return { Me.X + 300.f, Me.Y };
		const float K = std::min(Range, std::max(300.f, D)) / D;
		return { Me.X + (Aim.X - Me.X) * K, Me.Y + (Aim.Y - Me.Y) * K };
	}

	/** Clignotement : de plus en plus vite. Left : secondes avant l'explosion. Rend 0 à 1. */
	inline float Blink(float Left)
	{
		const float T = std::max(0.f, Left);
		return 0.5f + 0.5f * std::cos(18.f * std::log(T + 0.25f) * 2.2f);
	}

	// ----- Coffre-fort -----
	constexpr float Spin = 0.6f;   // le volant s'affole, puis la porte part
	struct FSafePose
	{
		float Door = 0.f;   // degrés, 0 = fermée
		float Sag = 0.f;    // la porte pend de travers
		float Wheel = 0.f;  // degrés
		float Roll = 0.f, Pitch = 0.f, Hop = 0.f;
		float High = 1.f, Wide = 1.f;
		float Glow = 0.f;
	};

	/** Encore fermé. Part : dégâts reçus, 0 à 1 ; Since : secondes depuis la dernière explosion. */
	inline FSafePose Shut(float Part, float Since)
	{
		FSafePose P;
		const float K = std::exp(-Since * 5.f);
		P.Hop = Since < 0.35f ? 26.f * std::sin(Since / 0.35f * 3.14159f) : 0.f;
		P.Pitch = -7.f * K * std::cos(Since * 22.f);
		P.Roll = 5.f * K * std::sin(Since * 27.f);
		P.High = 1.f - 0.16f * K * std::cos(Since * 20.f);
		P.Wide = 1.f + 0.08f * K * std::cos(Since * 20.f);
		P.Door = 9.f * Part + 7.f * K * std::fabs(std::sin(Since * 30.f)) * (Part > 0.f ? 1.f : 0.f);
		P.Sag = 4.f * Part;
		P.Wheel = 150.f * Part * (1.f - K);
		P.Glow = 0.3f * Part;
		return P;
	}

	/** T : secondes depuis le dernier coup. */
	inline FSafePose Open(float T)
	{
		FSafePose P = Shut(1.f, T);
		P.Wheel += 900.f * Smooth(T / Spin);
		if (T < Spin)
		{
			P.Roll += 2.5f * std::sin(T * 75.f) * Sat(T / Spin);
			P.Glow = 0.3f + 0.4f * T / Spin;
			return P;
		}
		const float A = T - Spin;
		const float Spring = std::exp(-A * 6.f) * std::cos(A * 13.f);
		P.Door = 9.f + 112.f * (1.f - Spring);
		P.Sag = 4.f + 3.f * (1.f - Spring);
		P.High *= 1.f + 0.12f * Spring;
		P.Glow = 0.35f + 0.65f * std::exp(-A * 1.4f);
		return P;
	}
}

/** Le galop, repris de galop() dans Art/source/bandits.py. Longueurs en cm, à l'échelle du modèle exporté ; angles : + vers l'avant. */
namespace ArcGalop
{
	constexpr float Seat = 162.f;     // des sabots à l'origine du cavalier assis
	constexpr float Trunk = 135.f;    // hauteur du tronc au repos
	constexpr float Hz = 1.9f;        // foulées par seconde

	struct FLeg { float Hip = 0.f, Knee = 0.f; };
	struct FPose
	{
		float Rise = 0.f;             // le tronc, par rapport au repos
		float Trunk = 0.f, Neck = 0.f, Head = 0.f, Jaw = 0.f, Ear = 0.f, Tail = 0.f, Tail2 = 0.f, Tail2Yaw = 0.f;
		FLeg Legs[4];                 // avant gauche, avant droit, arrière gauche, arrière droit
	};

	inline FPose At(float Phase)
	{
		constexpr float Tau = 6.2831853f, Rad = Tau / 360.f;
		FPose P;
		const float Off[4] = { 0.f, 0.10f, 0.04f, 0.13f };
		for (int I = 0; I < 4; ++I)
		{
			const float Q = Tau * (Phase - Off[I]), C = std::cos(Q), S = std::sin(Q);
			if (I < 2)
			{
				P.Legs[I].Hip = -46.f * C - 6.f;
				P.Legs[I].Knee = std::max(6.f, 82.f * std::pow(std::max(0.f, -S), 1.2f) * (1.f - 0.35f * std::max(0.f, C)));
			}
			else
			{
				P.Legs[I].Hip = 46.f * C * (C > 0.f ? 1.f : 0.92f) - 4.f;
				P.Legs[I].Knee = std::max(4.f, 70.f * std::pow(std::max(0.f, S), 1.2f) + 8.f * std::max(0.f, -C));
			}
		}
		const float Q = Tau * Phase;
		P.Trunk = 5.5f * std::sin(Q - 0.5f);
		P.Neck = 12.f + 11.f * std::cos(Q - 0.3f);
		P.Head = -9.f - 9.f * std::cos(Q - 0.8f);
		P.Jaw = 7.f * std::cos(Q - 1.4f);
		P.Ear = -20.f - 10.f * std::cos(Q - 1.f);
		P.Tail = 8.f + 15.f * std::cos(Q - 1.f);
		P.Tail2 = 10.f * std::cos(Q - 2.f);
		P.Tail2Yaw = 9.f * std::sin(Q);
		// le sabot le plus bas touche terre, sauf pendant le saut
		float Low = 1e6f;
		auto Turn = [](float X, float Z, float Deg, float& OutX, float& OutZ)
		{
			const float C = std::cos(Deg * Rad), S = std::sin(Deg * Rad);
			OutX = X * C + Z * S;
			OutZ = Z * C - X * S;
		};
		for (int I = 0; I < 4; ++I) for (float Toe : { -19.f, 19.f })
		{
			float X, Z;
			Turn(Toe + (I < 2 ? 3.f : 9.f), -70.f, P.Legs[I].Knee, X, Z);
			Turn(X + (I < 2 ? 0.f : -6.75f), Z - 58.f, P.Legs[I].Hip, X, Z);
			Turn(X + (I < 2 ? 62.f : -63.5f), Z - 8.f, P.Trunk, X, Z);
			Low = std::min(Low, Z);
		}
		P.Rise = -Low - Trunk + 23.f * std::pow(std::max(0.f, std::cos(Q - 0.35f)), 1.5f);
		return P;
	}
}
