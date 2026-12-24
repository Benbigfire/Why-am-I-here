#include "ArcShopCore.h"

#include <algorithm>
#include <cmath>

namespace ArcShop
{
	using namespace ArcMap;

	namespace
	{
		constexpr float ExitClear = 330.f;   // place laissée au groupe au pied des marches qui sortent de la salle, et à son entrée

		float Gap(FPt A, FPt B) { return std::hypot(A.X - B.X, A.Y - B.Y); }

		/** Au pied des marches qui mènent de la salle du boss au grand escalier. */
		FPt ExitOf(const FMap& M)
		{
			const FGate& G = M.Gates[BossRoom];
			const float A = G.Yaw * 3.14159265f / 180.f;
			return { G.P.X - 420.f * std::cos(A), G.P.Y - 420.f * std::sin(A) };
		}

		bool Dry(const FMap& M, FPt P, float R)
		{
			for (int a = 0; a < 8; ++a)
			{
				const float A = a * 0.785398f;
				if (M.At(P.X + R * std::cos(A), P.Y + R * std::sin(A)) != ECell::Sol) return false;
			}
			return M.At(P.X, P.Y) == ECell::Sol;
		}

		/** Pavés, murs et tapis : on peut poser le magasin dessus ou devant. */
		bool IsFlat(const char* Id)
		{
			return (Id[0] == 'p' && Id[1] == 'a' && Id[2] == 'v') || (Id[0] == 'm' && Id[1] == 'u') || (Id[0] == 't' && Id[1] == 'a' && Id[2] == 'p');
		}
	}

	FPt StandAt(int I)
	{
		const float S = I - (Stands - 1) * 0.5f;       // -1,5 -0,5 0,5 1,5
		return { -95.f + 70.f * (S * S - 0.25f), S * 180.f }; // les bouts reculent vers le marchand
	}

	FPt MerchantAt() { return { 175.f, 0.f }; }

	bool Fits(const FMap& M, FPt P)
	{
		const FPt K = MerchantAt();
		const FPt C{ P.X + K.X, P.Y + K.Y };
		if (M.RoomAt(C.X, C.Y) != BossRoom) return false;
		if (!M.Free(C.X, C.Y, MerchantR + 15.f) || !Dry(M, C, MerchantR + 15.f)) return false;
		for (int i = 0; i < Stands; ++i)
		{
			const FPt S = StandAt(i);
			if (M.RoomAt(P.X + S.X - 110.f, P.Y + S.Y) != BossRoom || M.RoomAt(P.X + S.X, P.Y + S.Y) != BossRoom) return false;
			// le socle avec un passage autour, et la place du client devant
			if (!M.Free(P.X + S.X, P.Y + S.Y, StandR + 65.f) || !Dry(M, { P.X + S.X, P.Y + S.Y }, StandR + 40.f)) return false;
			if (!M.Free(P.X + S.X - 110.f, P.Y + S.Y, 60.f) || !Dry(M, { P.X + S.X - 110.f, P.Y + S.Y }, 60.f)) return false;
		}
		return true;
	}

	bool KeepsOpen(const FMap& M, FPt P)
	{
		constexpr float R = 40.f, Step = 50.f;
		constexpr int K = int(2 * Half / Step);
		const FPt Km = MerchantAt();
		auto Free = [&](int a)
		{
			const FPt Q{ (a / K + 0.5f) * Step - Half, (a % K + 0.5f) * Step - Half };
			if (Gap(Q, { P.X + Km.X, P.Y + Km.Y }) < MerchantR + R) return false;
			for (int i = 0; i < Stands; ++i) if (Gap(Q, { P.X + StandAt(i).X, P.Y + StandAt(i).Y }) < StandR + R) return false;
			return M.Free(Q.X, Q.Y, R);
		};
		auto At = [](FPt Q) { return int((Q.X + Half) / Step) * K + int((Q.Y + Half) / Step); };
		std::vector<char> Seen(K * K, 0);
		std::vector<int> Queue{ At(M.Stairs) };
		Seen[Queue[0]] = 1;
		while (!Queue.empty())
		{
			const int a = Queue.back(); Queue.pop_back();
			for (int d : { -K, K, -1, 1 })
			{
				const int b = a + d;
				if (b < 0 || b >= K * K || (std::abs(d) == 1 && b / K != a / K) || Seen[b] || !Free(b)) continue;
				Seen[b] = 1;
				Queue.push_back(b);
			}
		}
		for (int i = 0; i < Stands; ++i) if (!Seen[At({ P.X + StandAt(i).X - 105.f, P.Y + StandAt(i).Y })]) return false;
		return Seen[At(M.Loot)] && Seen[At(M.Enter[BossRoom])]; // et de là, toute la tour
	}

	FPt FindPlace(const FMap& M)
	{
		struct FTry { FPt P; float Score; };
		std::vector<FTry> Tries;
		const FPt Exit = ExitOf(M), Enter = M.Enter[BossRoom];
		for (float X = -Half + 25; X < Half; X += 50) for (float Y = -Half + 25; Y < Half; Y += 50)
		{
			if (M.RoomAt(X, Y) != BossRoom) continue;
			const FPt P{ X, Y }, Km{ X + MerchantAt().X, Y };
			float ToExit = Gap(Km, Exit) - MerchantR, ToEnter = Gap(Km, Enter) - MerchantR, ToLoot = Gap(Km, M.Loot);
			for (int i = 0; i < Stands; ++i)
			{
				const FPt S{ X + StandAt(i).X, Y + StandAt(i).Y };
				ToExit = std::min(ToExit, Gap(S, Exit) - StandR);
				ToEnter = std::min(ToEnter, Gap(S, Enter) - StandR);
				ToLoot = std::min(ToLoot, Gap(S, M.Loot));
			}
			if (ToExit < ExitClear || ToEnter < ExitClear || ToLoot < 230.f || !Fits(M, P)) continue;
			// au plus près de la sortie, en ligne droite si possible, et sur un sol sans petits objets
			float Score = -ToExit;
			const FPt Front{ X - 215.f, Y };
			if (!M.LineFree(Front, Exit, 45.f)) Score -= 700.f;
			for (const FItem& I : M.Items)
			{
				if (IsFlat(I.Name) || std::abs(I.X - X) > 330.f || std::abs(I.Y - Y) > 420.f) continue;
				if (Gap({ I.X, I.Y }, { X + MerchantAt().X, Y }) < MerchantR + 45.f) Score -= 120.f;
				for (int i = 0; i < Stands; ++i) if (Gap({ I.X, I.Y }, { X + StandAt(i).X, Y + StandAt(i).Y }) < 75.f) Score -= 60.f;
			}
			// un pilier ou un meuble au milieu de l'étal ne gêne pas le passage, mais il le cache et l'encombre
			for (const auto& Q : M.Posts)
			{
				const float Dx = Q.X - X, Dy = std::abs(Q.Y - Y);
				if (Dx > -230.f && Dx < 330.f && Dy < 330.f) Score -= 500.f;
			}
			Tries.push_back({ P, Score });
		}
		std::sort(Tries.begin(), Tries.end(), [](const FTry& A, const FTry& B) { return A.Score != B.Score ? A.Score > B.Score : A.P.X != B.P.X ? A.P.X < B.P.X : A.P.Y < B.P.Y; });
		for (const FTry& T : Tries) if (KeepsOpen(M, T.P)) return T.P;
		return Tries.empty() ? M.Safe(M.Loot, 200.f) : Tries[0].P;
	}

	std::vector<int> PickStock(const std::vector<int>& Prices, const std::vector<bool>& Skip, unsigned Seed, int Floor, int Small)
	{
		const int Count = int(Prices.size());
		std::vector<int> Order(Count), Out;
		for (int i = 0; i < Count; ++i) Order[i] = i;
		unsigned S = Seed * 2654435761u + 0x51ED270Bu;
		if (!S) S = 1;
		for (int i = Count - 1; i > 0; --i)
		{
			S ^= S << 13; S ^= S >> 17; S ^= S << 5;
			std::swap(Order[i], Order[S % unsigned(i + 1)]);
		}
		if (Count == 0) return Out;
		// chaque étage continue le catalogue mélangé là où le précédent s'est arrêté
		const int From = (std::max(1, Floor) - 1) * Stands;
		for (int k = 0; k < Count && int(Out.size()) < Stands; ++k)
		{
			const int I = Order[(From + k) % Count];
			if (!Skip[I]) Out.push_back(I);
		}
		// toujours au moins une petite relique, pour que personne ne reparte les mains vides
		if (int(Out.size()) == Stands && std::none_of(Out.begin(), Out.end(), [&](int I) { return Prices[I] == Small; }))
		{
			for (int k = 0; k < Count; ++k)
			{
				const int I = Order[(From + k) % Count];
				if (!Skip[I] && Prices[I] == Small) { Out.back() = I; break; }
			}
		}
		std::sort(Out.begin(), Out.end(), [&](int A, int B) { return Prices[A] != Prices[B] ? Prices[A] < Prices[B] : A < B; });
		return Out;
	}
}
