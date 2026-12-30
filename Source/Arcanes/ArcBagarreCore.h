// La bagarre du saloon : bouteilles, chopes, baguettes et boules de billard. Réglages et calculs, sans Unreal (Outils/VerifBagarre).
//
// Demande de Benjamin (30 décembre) : attraper une bouteille ou un verre, le lancer comme la dynamite ou s'en servir pour frapper ;
// pareil avec les baguettes de billard ; et tirer les boules. Ton de dessin animé : rien ne blesse pour de vrai.
//   bouteille : un seul coup, qui assomme ;   chope : fait moins mal, mais soûle celui qui la reçoit ;
//   baguette : longue, tient plusieurs coups ;   boule : tirée avec une baguette, elle file d'un bandit à l'autre.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace ArcBagarre
{
	enum EKind : int { Bouteille, Verre, Baguette, Boule, Kinds };

	struct FKind
	{
		const char* Model;     // dans Art/decor
		const char* Ability;   // le coup donné avec : geste, son et icône
		float Grip;            // où la main le tient, depuis le bas du modèle (cm)
		float Tilt;            // penché vers l'avant dans la main (degrés) ; plus de 180 : tenu par le goulot, le fond en l'air
		float Lie;             // couché par terre : hauteur de son axe
		// frapper avec
		float Damage, Stun, Push, Range, Angle, Cooldown, Windup;
		int Hits;              // coups avant qu'il casse ; 0 : jamais
		// le lancer
		float Throw, ThrowStun, ThrowPush;
		bool bShatters;        // lancé, il se brise en arrivant
	};
	inline const FKind Table[Kinds] = {
		{ "western_bouteille", "coup_bouteille", 41.f, 208.f, 11.f, 58.f, 1.4f, 260.f, 225.f, 110.f, 0.5f, 0.16f, 1, 48.f, 1.2f, 260.f, true },
		{ "western_verre", "coup_verre", 13.f, 8.f, 11.f, 34.f, 0.6f, 200.f, 210.f, 110.f, 0.45f, 0.14f, 1, 28.f, 0.5f, 160.f, true },
		{ "western_baguette", "coup_baguette", 34.f, 24.f, 5.f, 34.f, 0.3f, 420.f, 310.f, 140.f, 0.58f, 0.17f, 8, 38.f, 0.8f, 650.f, false },
		{ "western_boule", "coup_boule", 7.f, 0.f, 7.5f, 27.f, 0.4f, 200.f, 205.f, 105.f, 0.42f, 0.13f, 0, 42.f, 0.9f, 260.f, false },
	};
	inline const FKind& Of(int K) { return Table[K < 0 || K >= Kinds ? 0 : K]; }

	// ----- Réglages communs -----
	inline float Reach = 175.f;        // distance pour ramasser
	inline float CueReach = 210.f;     // distance d'une boule pour la tirer, baguette en main
	inline float Contact = 75.f;       // en vol, touche un corps à cette distance de son centre
	inline float ShotDamage = 52.f, ShotStun = 1.1f, ShotPush = 420.f;
	inline float ShotSpeed = 2300.f;   // cm/s
	inline float ShotRange = 1700.f;
	inline int ShotHits = 3;           // bandits touchés par une même boule, au plus
	inline int ShotBanks = 3;          // rebonds sur les murs, au plus
	inline float ShotFade = 0.8f;      // chaque bandit de plus reçoit un peu moins
	inline float Beer = 12.f;          // s : un bandit qui reçoit une chope est soûl
	inline float Late = 0.09f;         // s : le bras part, puis l'objet
	// un bandit soûl lance une bouteille
	inline float FoeWindup = 0.7f, FoeRest = 6.5f, FoeNear = 330.f, FoeFar = 1000.f;
	inline float FoeRadius = 115.f, FoeDamage = 11.f, FoeDrunk = 8.f;
	inline float FoeSpread = 150.f;    // cm : il vise mal
	constexpr float Size = 1.15f;      // un peu plus gros qu'en vrai : la salle se voit de loin
	constexpr float Life = 1.5f;       // les morceaux d'un objet brisé
	constexpr int Shards = 7;
	constexpr float BoxHigh = 60.f;    // hauteur d'une boule tirée : le ventre d'un bandit

	struct FPt { float X = 0.f, Y = 0.f; };
	inline float Dist(const FPt& A, const FPt& B) { return std::hypot(A.X - B.X, A.Y - B.Y); }

	/** Un tour dans le repère d'un meuble : (Along, Side) depuis P, tourné de Yaw degrés. */
	inline FPt Turn(const FPt& P, float Yaw, float Along, float Side)
	{
		const float A = Yaw * 0.01745329f, C = std::cos(A), S = std::sin(A);
		return { P.X + Along * C - Side * S, P.Y + Along * S + Side * C };
	}

	// ----- Une boule tirée -----
	struct FStep { FPt To; FPt Dir; bool bWall = false; };
	/**
	 * Tout droit depuis From jusqu'à un mur ou un meuble, au plus Max. Free(X, Y) : la boule tient-elle ici ?
	 * Dir en sortie : la direction après le rebond.
	 */
	template <typename F> FStep Roll(const FPt& From, FPt Dir, float Max, F&& Free)
	{
		const float L = std::hypot(Dir.X, Dir.Y);
		FStep R;
		R.To = From;
		if (L < 1e-4f) return R;
		Dir = { Dir.X / L, Dir.Y / L };
		R.Dir = Dir;
		constexpr float Step = 10.f;
		bool bOut = Free(From.X, From.Y); // partie de la table : elle doit d'abord en sortir
		for (float D = Step; D <= Max; D += Step)
		{
			const FPt N{ From.X + Dir.X * D, From.Y + Dir.Y * D };
			if (Free(N.X, N.Y)) { bOut = true; R.To = N; continue; }
			if (!bOut && D < 320.f) { R.To = N; continue; }
			R.bWall = true;
			const bool bX = !Free(R.To.X + Dir.X * Step * 1.5f, R.To.Y), bY = !Free(R.To.X, R.To.Y + Dir.Y * Step * 1.5f);
			if (bX || !bY) R.Dir.X = -Dir.X;
			if (bY || !bX) R.Dir.Y = -Dir.Y;
			return R;
		}
		return R;
	}

	// ----- Morceaux de verre ou de bois -----
	struct FVec { float X = 0.f, Y = 0.f, Z = 0.f; };
	struct FBit { FVec P; float Turn = 0.f, Size = 0.f; };
	inline float Rnd(int I, int K) { const float S = std::sin(I * 91.7f + K * 217.3f + 3.1f) * 43758.5453f; return S - std::floor(S); }
	/** Un morceau, T secondes après le choc à la hauteur High. (Dx, Dy) : dans quel sens il allait. */
	inline FBit Shard(int I, float T, float High, float Dx, float Dy)
	{
		const float A = 6.2831853f * (I + 0.8f * Rnd(I, 0)) / Shards, Out = 90.f + 170.f * Rnd(I, 1), Up = 120.f + 240.f * Rnd(I, 2), G = 1300.f;
		const float Z0 = std::max(4.f, High), Down = (Up + std::sqrt(Up * Up + 2.f * G * (Z0 - 3.f))) / G, Air = std::min(T, Down);
		const float Slide = Air + 0.08f * (1.f - std::exp(-(T - Air) * 9.f));
		FBit B;
		B.P = { (std::cos(A) * Out + Dx * 150.f) * Slide, (std::sin(A) * Out + Dy * 150.f) * Slide, T >= Down ? 3.f : Z0 + Up * T - G * T * T * 0.5f };
		B.Turn = (400.f + 500.f * Rnd(I, 3)) * Air + 360.f * Rnd(I, 4);
		B.Size = (0.4f + 0.35f * Rnd(I, 5)) * std::clamp((Life - T) / 0.35f, 0.f, 1.f);
		return B;
	}

	// ----- Où tout est posé au départ -----
	struct FSpot { int Kind; FPt P; float Z, Yaw, Lean; int Tint = 0; }; // Lean : couché de tant de degrés ; Tint : couleur d'une boule (0 : la blanche)
	constexpr float TableTop = 80.f, BarTop = 110.f, FeltTop = 80.f;
	constexpr float FeltX = 105.f, FeltY = 52.f; // demi-côtés du tapis où roulent les boules
	constexpr int Colours = 6;

	/** Une table ronde : une bouteille ou deux, des chopes. I : numéro de la table. */
	inline void OnTable(std::vector<FSpot>& Out, const FPt& P, float Yaw, int I)
	{
		const int N = 2 + (I & 1);
		for (int k = 0; k < N; ++k)
		{
			const float A = Yaw + 200.f + 95.f * k;
			Out.push_back({ (k + I) % 3 == 1 ? Bouteille : Verre, Turn(P, A, 40.f, 0.f), TableTop, A * 1.7f, 0.f });
		}
	}

	/** Sur le comptoir, du côté des clients. Side : direction des clients, unitaire. */
	inline void OnBar(std::vector<FSpot>& Out, const FPt& P, const FPt& Side, int I)
	{
		const FPt Q{ P.X + Side.X * 14.f - Side.Y * (I % 2 ? 100.f : 0.f), P.Y + Side.Y * 14.f + Side.X * (I % 2 ? 100.f : 0.f) };
		Out.push_back({ I % 2 ? Verre : Bouteille, Q, BarTop, 50.f * I, 0.f });
	}

	/** La table de billard : la blanche, cinq boules en triangle, deux baguettes appuyées et une couchée en travers. */
	inline void OnBilliard(std::vector<FSpot>& Out, const FPt& P, float Yaw)
	{
		Out.push_back({ Boule, Turn(P, Yaw, -60.f, 6.f), FeltTop, Yaw, 0.f, 0 });
		static const float Rack[5][2] = { { 34, 0 }, { 50, -10 }, { 50, 10 }, { 66, -19 }, { 66, 19 } };
		for (int k = 0; k < 5; ++k) Out.push_back({ Boule, Turn(P, Yaw, Rack[k][0], Rack[k][1]), FeltTop, Yaw, 0.f, k + 1 });
		// appuyées contre les longs côtés, le gros bout par terre
		Out.push_back({ Baguette, Turn(P, Yaw, 55.f, 118.f), 0.f, Yaw - 90.f, 26.f });
		Out.push_back({ Baguette, Turn(P, Yaw, -70.f, -118.f), 0.f, Yaw + 90.f, 26.f });
		Out.push_back({ Baguette, Turn(P, Yaw, -124.f, -90.f), 91.f, Yaw + 78.f, 90.f });
	}

	/** Tout ce qui garnit une salle d'après ses meubles (FMap::Items) : tables rondes, comptoirs, billard. */
	template <typename TItems> std::vector<FSpot> Gather(const TItems& Items, int Room)
	{
		std::vector<FSpot> Out;
		int Tables = 0, Bars = 0;
		for (const auto& I : Items)
		{
			if (I.Room != Room) continue;
			const FPt P{ I.X, I.Y };
			if (std::strncmp(I.Name, "western_table_", 14) == 0) OnTable(Out, P, I.Yaw, Tables++);
			else if (std::strcmp(I.Name, "western_comptoir") == 0) OnBar(Out, P, Turn({}, I.Yaw, 1.f, 0.f), Bars++); // sa façade : le côté des clients
			else if (std::strcmp(I.Name, "western_billard") == 0) OnBilliard(Out, P, I.Yaw + 90.f); // sa longueur est en travers de sa façade
		}
		return Out;
	}
}
