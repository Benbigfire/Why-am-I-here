// Sauter du train : une roulade ou un saut poussé vers le vide, tout au bord, fait passer par-dessus bord.
// Sans Unreal : essai dans Outils/VerifSaut/chute.cpp. Le mouvement est dans AArcHero (JumpOff, TickOverboard).
// Seul le corps visible tombe : le héros lui-même attend, intouchable, là où il a sauté. La caméra et le groupe ne bougent donc pas.
#pragma once

#include "ArcTrainCore.h"

#include <cmath>

namespace ArcChute
{
	// ----- Ce que coûte une chute : tout se change ici -----
	inline float Cost = 0.2f;          // part de la vie maximale perdue en remontant ; une chute ne tue jamais
	constexpr float Safe = 1.2f;       // intouchable encore ce temps-là, une fois remonté

	// ----- Quand saute-t-on ? -----
	constexpr float Near = 150.f;      // le milieu du héros est à moins que cela du bord (collé à la rambarde, il en est à 38)
	constexpr float Toward = 0.75f;    // et il pousse vers le vide, à 40 degrés près

	// ----- La chute -----
	constexpr float Up = 480.f, Gravity = 1500.f, Out = 430.f; // cm/s, cm/s², cm/s
	constexpr float Gone = 1.7f;       // le train est loin devant lui
	constexpr float Climb = 2.1f;      // il reparaît, agrippé au bord
	constexpr float Total = 2.8f;      // le voilà debout
	constexpr float Sand = ArcTrain::RailZ - 20.f;

	struct FSide { float X = 0.f, Y = 0.f; bool Any() const { return X != 0.f || Y != 0.f; } };

	/** De quel côté saute-t-il, depuis ce point et en poussant dans cette direction unitaire ? Aucun : c'est une roulade ordinaire. bQuay : du côté du fond, il y a un quai. */
	inline FSide Leaves(float X, float Y, float Dx, float Dy, bool bQuay)
	{
		using namespace ArcTrain;
		const float S = X < 0.f ? -1.f : 1.f, Edge = HalfWide - std::fabs(X);
		if (Edge > 0.f && Edge < Near && Dx * S > Toward && !(bQuay && S > 0.f)) return { S, 0.f };
		if (Y + HalfLong > 0.f && Y + HalfLong < Near && -Dy > Toward && Edge > 0.f) return { 0.f, -1.f }; // la queue du train ; devant, il y a le tender
		return {};
	}

	/** Quand touche-t-il le sol, parti de cette hauteur ? Floor : la hauteur du sol, là où il tombe. Au-dessus du canyon, le train est loin avant. */
	inline float LandAt(float Feet, float Floor) { return (Up + std::sqrt(Up * Up + 2.f * Gravity * std::fmax(0.f, Feet - Floor))) / Gravity; }

	/** Où est le corps : Away vers l'extérieur, Z du monde ; Behind : quelle part de la marche du train le laisse en arrière ; Spin : tours vers l'avant. */
	struct FPose { float Away = 0.f, Z = 0.f, Behind = 0.f, Spin = 0.f; bool bShown = true; };
	inline FPose At(float T, float Feet, float Edge, float Floor)
	{
		FPose P;
		if (T >= Climb)
		{
			// il remonte : agrippé sous le bord, une traction, puis il enjambe
			const float K = std::fmin(1.f, (T - Climb) / (Total - Climb)), Pull = std::fmin(1.f, K / 0.6f), Over = std::fmax(0.f, (K - 0.45f) / 0.55f);
			const float Rise = Pull * Pull * (3.f - 2.f * Pull), In = Over * Over * (3.f - 2.f * Over);
			P.Away = (Edge + 50.f) * (1.f - In);
			P.Z = Feet - 190.f * (1.f - Rise) + 60.f * 4.f * In * (1.f - In);
			return P;
		}
		P.bShown = T < Gone;
		const float Land = LandAt(Feet, Floor), Air = std::fmin(T, Land);
		P.Z = Feet + Up * Air - 0.5f * Gravity * Air * Air;
		P.Away = Out * Air;
		if (T > Land)
		{
			const float R = T - Land; // il rebondit à peine et roule dans le sable
			P.Z = Floor + 60.f * std::fabs(std::sin(R * 9.f)) * std::exp(-3.f * R);
			P.Away += 160.f * (1.f - std::exp(-3.f * R));
		}
		const float K = std::fmin(1.f, T / 0.9f);
		P.Behind = K * K * (3.f - 2.f * K);
		P.Spin = Land > Gone ? 0.9f * T : T < Land ? 0.f : 1.6f * (T - Land);
		return P;
	}

	/** Le sol là où il va tomber : le sable, une terrasse du canyon ou son fond. Me : ses pieds ; S : le côté où il saute ; T0 : l'heure du saut. */
	inline float FloorFor(const ArcTrain::FDrive& Drive, double T0, float X, float Y, float Feet, FSide S)
	{
		constexpr float Void = Sand - 1e5f;
		const double D0 = Drive.DistAt(T0);
		for (float T = 0.5f; T < Gone; T += 0.01f) // on suit sa chute jusqu'à ce qu'elle rencontre le sol dessiné
		{
			const FPose P = At(T, Feet, 0.f, Void);
			const double Dist = Drive.DistAt(T0 + T);
			const float Ground = Sand - ArcTrain::GorgeAt(Dist - (Dist - D0) * P.Behind + Y + S.Y * P.Away, X + S.X * P.Away);
			if (P.Z <= Ground) return std::fmin(Ground, P.Z + 40.f); // contre une paroi : là où il la touche
		}
		return Void;
	}
}
