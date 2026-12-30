// Les cavaliers et les chariots le long du train : où chacun galope, par où il passe, et le saut à bord. Sans Unreal ; vérifié par Outils/VerifCavaliers.
//
// La règle (Benjamin, 29 décembre) : jamais deux chevaux à la même place. Trois files de chaque côté du train :
//   à l'intérieur, contre les wagons, le cheval sans cavalier qui se laisse distancer ;
//   au milieu, ceux qui attaquent, chacun à sa place, assez loin des autres pour avancer et reculer un peu ;
//   à l'extérieur, celui qui arrive : il dépasse les autres, puis se rabat.
// Longueurs en cm ; Along : le long du train, vers l'avant ; Out : en s'éloignant des wagons, depuis l'axe du couloir.
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace ArcRide
{
	// ----- Réglages -----
	inline float CartLife = 260.f;       // vie du chariot, pour un joueur seul
	inline float CartFire = 2.f;         // il est en bois : le feu lui fait autant de fois plus mal
	inline float CartJump = 0.5f;        // chariot détruit : part de ses passagers qui réussissent à sauter à bord

	constexpr float CatchUp = 2.4f;      // il rattrape le train en ce temps
	constexpr float CatchFrom = 2600.f;  // de cette distance
	constexpr float Margin = 90.f;       // de vide entre deux chevaux, au plus près
	constexpr float LeaveOut = -230.f;   // la file intérieure

	/** Ce qui galope : combien devant son centre, derrière, de chaque côté, et de combien il avance et recule. */
	struct FBody { float Front, Rear, Side, Sway, PassOut; };
	constexpr FBody Horse{ 215.f, 235.f, 55.f, 90.f, 225.f };
	constexpr FBody Cart{ 640.f, 215.f, 147.f, 50.f, 315.f };
	constexpr float HorseAhead = 425.f, HorseSide = 62.f; // les chevaux du chariot, depuis son centre

	inline float Sat(float V) { return std::min(1.f, std::max(0.f, V)); }
	inline float Smooth(float V) { V = Sat(V); return V * V * (3.f - 2.f * V); }
	inline float Ramp(float V, float A, float B) { return Smooth((V - A) / (B - A)); }

	constexpr float Settled = CatchUp * 0.8f + 0.8f; // rabattu dans la file du milieu
	struct FSpot { float Along = 0.f, Out = 0.f; };
	/** Où il est, par rapport à sa place, T secondes après son départ ; T négatif : il attend son tour, plus loin derrière. */
	inline FSpot At(float T, const FBody& B)
	{
		const float K = std::max(0.f, 1.f - T / CatchUp);
		const float In = Ramp(T, CatchUp * 0.8f, Settled);
		const float S = std::max(0.f, T - Settled);
		return { -CatchFrom * K * K + B.Sway * Smooth(S / 1.5f) * std::sin(S * 1.1f), B.PassOut * (1.f - In) };
	}
	/** Le cheval libre, T secondes après : il se range contre les wagons, puis s'arrête et le train le laisse. From : d'où il part, dans le couloir. */
	inline FSpot Leaves(float T, float From = 0.f)
	{
		const float S = std::max(0.f, T - 0.5f);
		return { -(S < 1.f ? 1100.f * S * S : 2200.f * S - 1100.f), From + (LeaveOut - From) * Smooth(T / 0.6f) };
	}
	constexpr float PairGap = 0.8f;      // les deux chevaux d'un chariot partent l'un après l'autre
	constexpr float LeaveTime = 3.f;    // puis on ne le voit plus
	struct FGone { float Along; double Go; };
	/**
	 * Quand part un cheval libéré maintenant ; jusque-là, il galope encore à sa place. Start : quand il est arrivé ;
	 * Last : ceux du même côté qui sont partis ou vont partir. Il laisse passer celui qui était devant lui.
	 */
	inline double LeaveAt(double Now, double Start, float Along, const std::vector<FGone>& Last)
	{
		double Go = std::max(Now, Start + Settled);
		for (const FGone& L : Last) Go = std::max(Go, L.Go + (L.Along > Along ? 1.f + (L.Along - Along + Horse.Front + Horse.Rear + 2.f * Horse.Sway) / 2200.f : 0.f));
		return Go;
	}
	constexpr float Vacated = 1.7f;      // sa place est libre ce temps après son départ

	/** Quelqu'un qui galope déjà. Age : depuis son départ. */
	struct FOther { float Along; int Side; FBody Body; float Age; };
	struct FPlace { bool bFound = false; float Along = 0.f; int Side = 1; float Age = 0.f; };

	inline bool Clear(float Along, const FBody& B, const FOther& O)
	{
		const float Gap = Along > O.Along ? B.Rear + O.Body.Front : B.Front + O.Body.Rear;
		return std::fabs(Along - O.Along) >= Gap + B.Sway + O.Body.Sway + Margin;
	}
	/** La place libre la plus proche de celle qu'on demande, de ce côté puis de l'autre. Reach : jusqu'où la chercher. */
	inline FPlace Find(float Along, int Side, const FBody& B, const std::vector<FOther>& All, float Lo, float Hi, float Reach = 2600.f)
	{
		FPlace P;
		for (int Flip = 0; Flip < 2 && !P.bFound; ++Flip) for (float D = 0.f; D <= Reach && !P.bFound; D += 30.f) for (float Way : { 1.f, -1.f })
		{
			const float X = Along + Way * D;
			const int S = Flip ? -Side : Side;
			if (X < Lo || X > Hi) continue;
			if (std::any_of(All.begin(), All.end(), [&](const FOther& O) { return O.Side == S && !Clear(X, B, O); })) continue;
			P = { true, X, S, 0.f };
			break;
		}
		// Dans la file extérieure, celui qui va plus loin double l'autre : il faut que l'autre se soit déjà rabattu. Sinon il attend son tour.
		auto Reached = [](float Ahead, const FBody& Of, const FBody& Over) { return CatchUp * (1.f - std::sqrt((Ahead + Of.Front + Over.Rear + Margin) / CatchFrom)); };
		for (bool bAgain = P.bFound; bAgain;)
		{
			bAgain = false;
			for (const FOther& O : All)
			{
				if (O.Side != P.Side || O.Age >= Settled) continue;
				float Age = P.Age;
				if (P.Along > O.Along) Age = O.Age + Reached(P.Along - O.Along, B, O.Body) - Settled;
				else if (P.Age + Reached(O.Along - P.Along, O.Body, B) - O.Age < Settled) Age = O.Age;
				if (Age < P.Age - 0.001f) { P.Age = Age; bAgain = true; }
			}
		}
		return P;
	}

	/** Les secousses du chariot, T : secondes. */
	struct FJolt { float Rise, Pitch, Roll; };
	inline FJolt Jolt(float T)
	{
		const float Bump = std::pow(std::max(0.f, std::sin(T * 4.3f) * std::sin(T * 7.9f + 1.f)), 2.f); // une ornière de temps en temps
		return { 2.f * std::sin(T * 17.f) + 9.f * Bump, 1.1f * std::sin(T * 11.f + 0.7f) + 2.4f * Bump, 1.3f * std::sin(T * 6.3f) };
	}

	/** Le temps par lequel diviser l'écart à rattraper, quand on vise Ahead secondes plus loin. Jamais moins que l'image : sinon, au ralenti, il dépasse son but et repart de plus en plus loin. */
	inline float CatchTime(float Dt, float Ahead) { return std::max(Dt, Ahead); }

	// ----- Le saut à bord -----
	constexpr float HighFrom = 110.f;    // un bord plus haut que cela au-dessus de ses pieds : il s'y agrippe
	constexpr float HangLow = 158.f;     // suspendu : ses pieds, sous le bord
	constexpr float HangOut = 40.f, ToeIn = 38.f; // suspendu, il est dehors ; de justesse, il est à peine dedans

	/** Trois temps : le vol jusqu'au bord, l'équilibre ou la suspension, puis le rétablissement. */
	struct FBoard { float Fly, Hold, Over; float End() const { return Fly + Hold + Over; } };
	constexpr FBoard Low{ 0.55f, 0.5f, 0.3f }, High{ 0.55f, 1.f, 0.5f };
	inline const FBoard& Board(bool bHigh) { return bHigh ? High : Low; }

	/** Où en est son corps. Reach : du cheval au bord ; Lob : hauteur en plus ; Up, In : du bord à sa place, en hauteur et vers l'intérieur. */
	struct FLeap { float Reach = 0.f, Lob = 0.f, Up = 0.f, In = 0.f; };
	inline FLeap LeapAt(float T, bool bHigh)
	{
		const FBoard& B = Board(bHigh);
		FLeap L;
		const float K = Sat(T / B.Fly), O = Sat((T - B.Fly - B.Hold) / B.Over);
		L.Reach = K;
		L.Lob = (bHigh ? 60.f : 110.f) * 4.f * K * (1.f - K);
		if (bHigh) { L.Up = Ramp(O, 0.f, 0.75f); L.In = Ramp(O, 0.45f, 1.f); }
		else { L.Up = L.In = Smooth(O); L.Lob += 28.f * 4.f * O * (1.f - O); }
		return L;
	}
	// ----- Dans la voiture des voyageurs -----
	constexpr float WindowWalk = 1.1f;   // du rideau à la fenêtre
	constexpr float WindowSoon = 1500.f; // un héros à moins de cela : il va sortir
	constexpr float WindowLong = 12.f;   // si personne ne vient, il sort quand même
	/** Du rideau à la fenêtre. Walk : la part du chemin ; Step : la part de la marche sur la banquette. */
	struct FStep { float Walk, Step; };
	inline FStep ToWindow(float T) { const float K = Sat(T / WindowWalk); return { K, Ramp(K, 0.62f, 0.85f) }; }
	/** De la banquette au bord du toit : dehors d'abord, en passant l'appui, puis vers le haut. Out et Rise de 0 à 1 ; Lob : en plus, en cm. */
	struct FOut { float Out, Rise, Lob; };
	inline FOut FromWindow(float T) { const float K = Sat(T / High.Fly); return { Ramp(K, 0.05f, 0.7f), Ramp(K, 0.4f, 1.f), 45.f * Ramp(K, 0.f, 0.25f) * (1.f - Ramp(K, 0.45f, 0.9f)) }; }

	// ----- Par la porte d'une cabine -----
	constexpr float CabinUp = 0.55f, CabinLook = 0.3f, CabinTime = 1.6f; // il monte, regarde, puis sort
	/** Up : de l'intérieur du wagon au plancher de la cabine ; Out : de là au toit, devant la porte. */
	struct FCabin { float Up, Out; };
	inline FCabin FromCabin(float T) { return { Ramp(T, 0.f, CabinUp), Sat((T - CabinUp - CabinLook) / (CabinTime - CabinUp - CabinLook)) }; }

	/** Suspendu au bord : c'est le moment de l'en faire tomber. */
	inline bool Hangs(float T, bool bHigh) { return bHigh && T > High.Fly * 0.9f && T < High.Fly + High.Hold + High.Over * 0.5f; }
}
