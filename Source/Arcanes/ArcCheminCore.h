// Les chemins des habitants de la grande carte, sans dépendance à Unreal : d'une porte à l'autre par les rues, les ruelles et les sentiers.
// Les rues sont celles du plan (FMap::Trodden, tracées avec P.Street) : une rue ajoutée ou déplacée est suivie toute seule.
// Marcher hors d'un chemin coûte OffRoad fois plus cher : on ne coupe à travers le sable que pour un court bout.
#pragma once

#include "ArcOuestCore.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <queue>
#include <vector>

namespace ArcChemin
{
	using ArcMap::FMap;
	using ArcMap::FPt;

	constexpr float Step = 100.f;
	constexpr float OffRoad = 7.f, Indoors = 1.5f;
	constexpr float Clear = 46.f;     // la place gardée autour d'un passant
	constexpr float CampGap = 900.f;  // il ne passe pas chez les bandits
	constexpr int MostCells = 9000;   // au-delà, la recherche s'arrête : c'est trop loin, ou fermé

	inline bool OnRoad(const FMap& M, float X, float Y)
	{
		if (M.Trodden.empty()) return false;
		const int i = int((X - M.ReliefFrom) / M.ReliefStep + 0.5f), j = int((Y - M.ReliefFrom) / M.ReliefStep + 0.5f);
		return i >= 0 && j >= 0 && i < M.ReliefN && j < M.ReliefN && M.Trodden[size_t(i) * M.ReliefN + j] >= 110;
	}
	/** Le bâtiment où est ce point, ou -1. */
	inline int HouseAt(const FMap& M, float X, float Y)
	{
		for (int k = 0; k < int(M.Houses.size()); ++k) if (ArcOuest::Gap(M.Houses[k], X, Y) <= 0.f) return k;
		return -1;
	}
	inline bool NearCamp(const FMap& M, float X, float Y)
	{
		for (const ArcMap::FCamp& C : M.Camps) if (std::hypot(C.P.X - X, C.P.Y - Y) < CampGap)
		{
			// des bandits enfermés dans un bâtiment ne gênent que ceux qui y entreraient
			bool bShut = false;
			for (const ArcMap::FHouse& H : M.Houses) if (ArcOuest::Gap(H, C.P.X, C.P.Y) <= 0.f) { bShut = ArcOuest::Gap(H, X, Y) > 0.f; break; }
			if (!bShut) return true;
		}
		return false;
	}

	class FPaths
	{
	public:
		/** À refaire quand un passage s'ouvre : NumOpen dit si c'est le cas. */
		void Build(const FMap& M)
		{
			N = int(2 * ArcOuest::Far / Step);
			Cost.assign(size_t(N) * N, 0);
			Roads.clear();
			for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j)
			{
				const FPt P = Center(i * N + j);
				if (!M.Free(P.X, P.Y, Clear) || NearCamp(M, P.X, P.Y)) continue;
				const bool bIn = HouseAt(M, P.X, P.Y) >= 0, bRoad = !bIn && OnRoad(M, P.X, P.Y);
				Cost[size_t(i * N + j)] = bRoad ? 1 : bIn ? 2 : 3;
				if (bRoad) Roads.push_back(i * N + j);
			}
			G.assign(Cost.size(), 0); From.assign(Cost.size(), -1); Mark.assign(Cost.size(), 0); Turn = 0;
			Opened = NumOpen(M);
		}
		static int NumOpen(const FMap& M) { int K = 0; for (const ArcMap::FPassage& P : M.Passages) K += P.bOpen; return K; }
		bool IsStale(const FMap& M) const { return Cost.empty() || Opened != NumOpen(M); }

		FPt Center(int I) const { return { (I / N + 0.5f) * Step - ArcOuest::Far, (I % N + 0.5f) * Step - ArcOuest::Far }; }
		int CellAt(float X, float Y) const
		{
			const int i = int((X + ArcOuest::Far) / Step), j = int((Y + ArcOuest::Far) / Step);
			return i < 0 || j < 0 || i >= N || j >= N ? -1 : i * N + j;
		}
		bool IsRoad(float X, float Y) const { const int I = CellAt(X, Y); return I >= 0 && Cost[size_t(I)] == 1; }
		bool IsOpen(float X, float Y) const { const int I = CellAt(X, Y); return I >= 0 && Cost[size_t(I)] > 0; }
		const std::vector<int>& GetRoads() const { return Roads; }

		/** Le chemin, sans son départ et avec son arrivée. Vide et faux : pas de chemin. */
		bool Find(const FMap& M, FPt A, FPt B, float Body, std::vector<FPt>& Out)
		{
			Out.clear();
			const int S = Nearest(M, A, Body), E = Nearest(M, B, Body);
			if (S < 0 || E < 0) return false;
			if (++Turn == 0) { std::fill(Mark.begin(), Mark.end(), 0); Turn = 1; }
			using FTop = std::pair<float, int>;
			std::priority_queue<FTop, std::vector<FTop>, std::greater<FTop>> Q;
			const auto Guess = [&](int I) { const float Dx = std::fabs(float(I / N - E / N)), Dy = std::fabs(float(I % N - E % N)); return std::max(Dx, Dy) + 0.4142f * std::min(Dx, Dy); };
			G[size_t(S)] = 0; From[size_t(S)] = -1; Mark[size_t(S)] = Turn;
			Q.push({ Guess(S), S });
			int Seen = 0; bool bFound = false;
			while (!Q.empty() && Seen < MostCells)
			{
				const auto [F, I] = Q.top(); Q.pop();
				if (F > G[size_t(I)] + Guess(I) + 0.01f) continue; // déjà mieux
				if (I == E) { bFound = true; break; }
				++Seen;
				for (int k = 0; k < 8; ++k)
				{
					static constexpr int Di[] = { 1, -1, 0, 0, 1, 1, -1, -1 }, Dj[] = { 0, 0, 1, -1, 1, -1, 1, -1 };
					const int i = I / N + Di[k], j = I % N + Dj[k];
					if (i < 0 || j < 0 || i >= N || j >= N) continue;
					const int J = i * N + j;
					if (!Cost[size_t(J)] || (k > 3 && (!Cost[size_t(I + Di[k] * N)] || !Cost[size_t(I + Dj[k])]))) continue;
					const float C = G[size_t(I)] + (k > 3 ? 1.4142f : 1.f) * (Price(I) + Price(J)) * 0.5f;
					if (Mark[size_t(J)] == Turn && C >= G[size_t(J)] - 0.001f) continue;
					Mark[size_t(J)] = Turn; G[size_t(J)] = C; From[size_t(J)] = I;
					Q.push({ C + Guess(J), J });
				}
			}
			if (!bFound) return false;
			std::vector<FPt> P;
			std::vector<float> At;
			for (int I = E; I >= 0; I = From[size_t(I)]) { P.push_back(Center(I)); At.push_back(G[size_t(I)]); }
			std::reverse(P.begin(), P.end()); std::reverse(At.begin(), At.end());
			P.front() = A; P.back() = B;
			// tout droit quand c'est libre et que cela ne fait pas couper à travers le sable
			for (size_t a = 0; a + 1 < P.size();)
			{
				size_t Best = a + 1;
				for (size_t b = std::min(P.size() - 1, a + 14); b > a + 1; --b)
				{
					if (Along(P[a], P[b]) > (At[b] - At[a]) * 1.04f + 0.3f || !M.LineFree(P[a], P[b], Body)) continue;
					Best = b; break;
				}
				if (Best == a + 1 && !M.LineFree(P[a], P[Best], Body)) return false; // un angle de mur entre deux cases
				Out.push_back(P[Best]);
				a = Best;
			}
			return !Out.empty();
		}

	private:
		float Price(int I) const { const unsigned char C = Cost[size_t(I)]; return C == 1 ? 1.f : C == 2 ? Indoors : OffRoad; }
		float Along(FPt A, FPt B) const
		{
			const float L = std::hypot(B.X - A.X, B.Y - A.Y); const int K = std::max(1, int(L / 50.f)); float Sum = 0;
			for (int k = 0; k < K; ++k) { const float T = (k + 0.5f) / K; const int I = CellAt(A.X + (B.X - A.X) * T, A.Y + (B.Y - A.Y) * T); Sum += I >= 0 && Cost[size_t(I)] ? Price(I) : OffRoad; }
			return Sum / K * L / Step;
		}
		/** La case ouverte la plus proche, d'où l'on rejoint ce point en ligne droite. */
		int Nearest(const FMap& M, FPt P, float Body) const
		{
			const int I = CellAt(P.X, P.Y);
			if (I < 0) return -1;
			int Best = -1; float BestD = 1e9f;
			for (int i = std::max(0, I / N - 2); i <= std::min(N - 1, I / N + 2); ++i) for (int j = std::max(0, I % N - 2); j <= std::min(N - 1, I % N + 2); ++j)
			{
				const int J = i * N + j; const FPt C = Center(J); const float D = std::hypot(C.X - P.X, C.Y - P.Y);
				if (Cost[size_t(J)] && D < BestD && M.LineFree(P, C, Body)) { Best = J; BestD = D; }
			}
			return Best;
		}

		int N = 0, Opened = -1;
		std::vector<unsigned char> Cost; // 0 fermé, 1 un chemin, 2 dans un bâtiment, 3 le sable
		std::vector<int> Roads;
		std::vector<float> G;
		std::vector<int> From;
		std::vector<unsigned> Mark;
		unsigned Turn = 0;
	};
}
