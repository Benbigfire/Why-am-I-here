#include "ArcTableCore.h"
#include "ArcPateCore.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

namespace ArcTable
{
	static_assert(int(NumClay) == int(ArcPate::Colors) && int(Jaune) == int(ArcPate::Jaune), "mêmes couleurs que le sac");

	namespace
	{
		constexpr double TPi = 3.14159265358979323846, TQ = TPi / 2;
		// [longueur, largeur] pour petit, moyen, grand ; dans l'ordre de EKind à partir de Boudin
		constexpr double Sizes[5][3][2] = {
			{ { 1.1, .36 }, { 1.9, .46 }, { 2.8, .62 } },
			{ { .72, .72 }, { 1.12, 1.12 }, { 1.65, 1.65 } },
			{ { 1.2, .62 }, { 2.1, .8 }, { 3.1, .95 } },
			{ { .65, .55 }, { .95, .8 }, { 1.35, 1.35 } },
			{ { 1.15, 1.15 }, { 1.65, 1.65 }, { 2.3, 2.3 } }
		};
		constexpr double Handles[3] = { 1.3, 2.9, 4.7 };
		constexpr double HandleWide = .38;
		constexpr int Costs[3] = { 1, 1, 2 };
		double Hyp(double A, double B) { return std::sqrt(A * A + B * B); }
		using FPoint = std::array<double, 2>;

		double SdLocal(int K, double L, double W, double X, double Y)
		{
			if (K == Boule) return Hyp(X, Y) - L / 2;
			if (K == Croissant) { const double R = L / 2; return std::max(Hyp(X + R * .35, Y) - R, -(Hyp(X + R * 1.15, Y) - R * 1.12)); }
			if (K == Pointe) // triangle isocèle, pointe en haut
			{
				const double N = Hyp(L, W / 2);
				return std::max((std::abs(X) * L + (Y - L / 2) * W / 2) / N, -(Y + L / 2));
			}
			if (K == Plaque || K == Paume)
			{
				const double C = K == Paume ? .26 : .1, Qx = std::abs(X) - W / 2 + C, Qy = std::abs(Y) - L / 2 + C;
				return Hyp(std::max(Qx, 0.), std::max(Qy, 0.)) + std::min(std::max(Qx, Qy), 0.) - C;
			}
			const double H = std::max(L / 2 - W / 2, 0.);
			return Hyp(X, Y - Clip(Y, -H, H)) - W / 2;
		}

		double Union(const FPieces& Ps, double X, double Y)
		{
			double M = 1e9;
			for (const FPiece& P : Ps) M = std::min(M, Sd(P, X, Y));
			return M;
		}
		/** Loin d'un trait, la distance à sa boîte suffit. */
		double SdFast(const FPiece& P, double X, double Y)
		{
			if (P.K != Trait) return Sd(P, X, Y);
			const double C = std::cos(P.R), S = std::sin(P.R), Dx = X - P.X, Dy = Y - P.Y, Lx = C * Dx + S * Dy, Ly = -S * Dx + C * Dy;
			const double Box = Hyp(std::max(std::abs(Lx) - P.Hx, 0.), std::max(std::abs(Ly) - P.Hy, 0.));
			return Box > .7 ? Box : SdStroke(P, Lx, Ly);
		}

		struct FGap { double D = 1e9, Gx = 0, Gy = 0; };
		/** Écart entre un morceau et un groupe ; Gx, Gy : la direction qui éloigne du groupe. */
		FGap Gap(const FPiece& P, const FPieces& Ps)
		{
			FGap B;
			constexpr double E = .01;
			for (const FPoint& V : Contour(P))
			{
				const double D = Union(Ps, V[0], V[1]);
				if (D < B.D) B = { D, (Union(Ps, V[0] + E, V[1]) - D) / E, (Union(Ps, V[0], V[1] + E) - D) / E };
			}
			for (const FPiece& Q : Ps) for (const FPoint& V : Contour(Q))
			{
				const double D = Sd(P, V[0], V[1]);
				if (D < B.D) B = { D, -(Sd(P, V[0] + E, V[1]) - D) / E, -(Sd(P, V[0], V[1] + E) - D) / E };
			}
			return B;
		}
		bool Touches(const FPiece& P, const FPieces& Ps) { return !Ps.empty() && Gap(P, Ps).D < -.03; }

		double Area(const FPiece& P)
		{
			if (P.K == Trait) return P.Flat;
			const double L = Length(P), W = Width(P);
			return P.K == Boule ? .785 * L * W * 1.25 : P.K == Pointe ? L * W / 2 : P.K == Croissant ? .38 * L * W : L * W;
		}
		bool Has(const FPieces& Ps, int K) { for (const FPiece& P : Ps) if (P.K == K) return true; return false; }
		bool IsBase(const FPiece& P) { return P.K == Manche || P.K == Paume; }

		// ----- Reconnaissance : la largeur à 16 hauteurs, à gauche et à droite du manche -----

		constexpr int S16 = 16;
		using FVec = std::array<double, S16 * 3 + 2>;
		void Profile(const FPieces& Ps, FVec& A, FVec& B)
		{
			constexpr double Step = .07;
			double X0 = 9, X1 = -9, Y0 = 9, Y1 = -9;
			for (const FPiece& P : Ps) for (const FPoint& V : Contour(P)) { X0 = std::min(X0, V[0]); X1 = std::max(X1, V[0]); Y0 = std::min(Y0, V[1]); Y1 = std::max(Y1, V[1]); }
			const double L = Y1 - Y0;
			double G[S16] = {}, D[S16] = {}, M[S16] = {};
			for (double Y = Y0 + Step / 2; Y < Y1; Y += Step)
			{
				const int I = std::min(S16 - 1, int((Y - Y0) / L * S16));
				for (double X = X0 + Step / 2; X < X1; X += Step)
				{
					bool bIn = false;
					for (const FPiece& P : Ps) if (SdFast(P, X, Y) < 0) { bIn = true; break; }
					if (!bIn) continue;
					const double V = Step * Step / (L / S16);
					(X < 0 ? G : D)[I] += V;
					if (std::abs(X) < .2) M[I] += V;
				}
			}
			for (int I = 0; I < S16; ++I)
			{
				A[size_t(I)] = B[size_t(S16 + I)] = std::sqrt(G[I]);
				B[size_t(I)] = A[size_t(S16 + I)] = std::sqrt(D[I]);
				A[size_t(2 * S16 + I)] = B[size_t(2 * S16 + I)] = M[I] * 1.1;
			}
			A[S16 * 3] = B[S16 * 3] = L * .35;
			A[S16 * 3 + 1] = B[S16 * 3 + 1] = -Y0 * .5;
		}

		double Random(uint32_t& S)
		{
			S += 0x6D2B79F5u;
			uint32_t T = (S ^ (S >> 15)) * (1u | S);
			T = (T + (T ^ (T >> 7)) * (61u | T)) ^ T;
			return double(T ^ (T >> 14)) / 4294967296.;
		}

		constexpr int NumLearned = 10; // les formes apprises par l'exemple ; mains, pioche et truc ont leur règle
		const std::vector<std::pair<int, FVec>>& Models()
		{
			static const std::vector<std::pair<int, FVec>> All = []
			{
				std::vector<std::pair<int, FVec>> V;
				uint32_t Seed = 11;
				for (int F = 0; F < NumLearned; ++F)
				{
					const int N = F == Epee ? 28 : F == Marteau ? 32 : F == Bouclier ? 30 : 20;
					for (int I = 0; I < N; ++I)
					{
						FPieces P = Example(F, Seed);
						Shake(P, Seed, .05, .03);
						FVec A, B;
						Profile(P, A, B);
						V.push_back({ F, A });
					}
				}
				return V;
			}();
			return All;
		}

		/** Les mêmes formes, dessinées : une arme au pinceau ne ressemble pas à des morceaux posés. */
		const std::vector<std::pair<int, FVec>>& DrawnModels()
		{
			static const std::vector<std::pair<int, FVec>> All = []
			{
				std::vector<std::pair<int, FVec>> V;
				uint32_t Seed = 23;
				for (int F = 0; F < NumLearned; ++F)
				{
					const int N = F == Epee || F == Marteau || F == Hache || F == Guitare ? 34 : 26;
					for (int I = 0; I < N; ++I)
					{
						FPieces P = Sketch(F, Seed, .05);
						for (size_t Q = 1; Q < P.size(); ++Q) { P[Q].X += .05 * (Random(Seed) * 2 - 1); P[Q].Y += .05 * (Random(Seed) * 2 - 1); }
						Hold(P);
						FVec A, B;
						Profile(P, A, B);
						V.push_back({ F, A });
					}
				}
				return V;
			}();
			return All;
		}

		/** Une pioche dessinée : un trait qui traverse le haut du bois des deux côtés, rien de haut par-dessus. 2 : les bouts retombent, comme une vraie. */
		int DrawnPick(const FPieces& Ps)
		{
			if (Ps[0].K != Manche || Ps[0].T == 0) return 0;
			const double Up = Handles[Ps[0].T] - .5;
			int Best = 0;
			for (const FPiece& P : Ps)
			{
				if (P.K == Manche) continue;
				if (P.K != Trait) return 0;
				double X0 = 9, X1 = -9, Y0 = 9, Y1 = -9, Mid = -9, Tip = 0;
				for (const FPoint& V : Contour(P))
				{
					if (V[0] < X0) { X0 = V[0]; Tip = V[1]; }
					X1 = std::max(X1, V[0]); Y0 = std::min(Y0, V[1]); Y1 = std::max(Y1, V[1]);
					if (std::abs(V[0]) < .3) Mid = std::max(Mid, V[1]);
				}
				if (Y1 > Up + .9) return 0;
				if (X0 > -.6 || X1 < .6 || Y0 < Up - 1.9 || P.Flat > (X1 - X0) * .75) continue;
				Best = std::max(Best, Mid - Tip > .3 ? 2 : 1);
			}
			return Best;
		}

		/** Une pioche : un manche, et une pointe de chaque côté du haut. */
		bool IsPick(const FPieces& Ps)
		{
			if (Ps[0].K != Manche || Ps[0].T == 0) return false;
			const double Top = Handles[Ps[0].T] - .5;
			bool bLeft = false, bRight = false;
			for (const FPiece& P : Ps)
			{
				if (P.K == Boule && P.T > 0) return false; // une masse à piquants
				if (P.K != Pointe) continue;
				const double L = Length(P), Dx = -std::sin(P.R), Dy = std::cos(P.R), Tx = P.X + Dx * L / 2, Ty = P.Y + Dy * L / 2;
				if (std::abs(Dx) < .64 || Ty < Top - 1.3) continue;
				bLeft |= Dx < 0 && Tx < -.45;
				bRight |= Dx > 0 && Tx > .45;
			}
			return bLeft && bRight;
		}
		/** Un croissant posé en travers du haut, les bouts vers le bas : arbalète pour la forme, mais ce peut être une pioche. */
		bool MaybePick(const FPieces& Ps)
		{
			if (Ps[0].K != Manche || Ps[0].T == 0) return false;
			for (const FPiece& P : Ps) if (P.K == Croissant && std::cos(P.R - TQ) > .75 && P.Y > Handles[Ps[0].T] - 1.3) return true;
			return false;
		}
	}

	// ------------------------------------------------------------------------------------------------
	// Les morceaux
	// ------------------------------------------------------------------------------------------------

	FPiece Handle(int T) { FPiece P; P.K = Manche; P.T = uint8_t(Clip(T, 0, 2)); P.Y = Handles[P.T] / 2 - .5; return P; }
	FPiece Hand() { FPiece P; P.K = Paume; P.T = 0; P.Y = .25; return P; }
	double Length(const FPiece& P) { return P.L > 0 ? P.L : P.K == Paume ? .8 * P.E : P.K == Manche ? Handles[std::min<int>(P.T, 2)] : P.K >= Boudin && P.K <= Croissant ? Sizes[P.K - Boudin][std::min<int>(P.T, 2)][0] : 1.; }
	double Width(const FPiece& P) { return P.W > 0 ? P.W : P.K == Paume ? .86 * P.E : P.K == Manche ? HandleWide : P.K >= Boudin && P.K <= Croissant ? Sizes[P.K - Boudin][std::min<int>(P.T, 2)][1] : .3; }

	double Sd(const FPiece& P, double X, double Y)
	{
		const double C = std::cos(P.R), S = std::sin(P.R), Dx = X - P.X, Dy = Y - P.Y;
		if (P.K == Trait) return SdStroke(P, C * Dx + S * Dy, -S * Dx + C * Dy);
		return SdLocal(P.K, Length(P), Width(P), C * Dx + S * Dy, -S * Dx + C * Dy);
	}

	std::vector<FPoint> Contour(const FPiece& P)
	{
		if (P.K == Trait)
		{
			const double Co = std::cos(P.R), S = std::sin(P.R);
			std::vector<FPoint> Out;
			Out.reserve(P.Edge.size());
			for (const FPoint& V : P.Edge) Out.push_back({ P.X + Co * V[0] - S * V[1], P.Y + S * V[0] + Co * V[1] });
			return Out;
		}
		static std::map<std::tuple<int, double, double>, std::vector<FPoint>> Memo; // un seul fil s'en sert, celui du jeu
		const double L = Length(P), W = Width(P);
		std::vector<FPoint>& C = Memo[{ P.K, L, W }];
		if (C.empty())
		{
			constexpr int N = 28;
			const double R = std::max(L, W);
			for (int I = 0; I < N; ++I)
			{
				const double A = double(I) / N * TPi * 2, Ux = std::cos(A), Uy = std::sin(A), O = P.K == Croissant ? L * .4 : 0;
				double T = 0;
				for (int Q = 0; Q < 24; ++Q)
				{
					const double D = SdLocal(P.K, L, W, O + Ux * T, Uy * T);
					if (D > -.004) break;
					T += std::max(-D, .01);
				}
				if (T < R * 1.5) C.push_back({ O + Ux * T, Uy * T });
			}
			if (P.K != Pointe && P.K != Croissant) { C.push_back({ 0, L / 2 }); C.push_back({ 0, -L / 2 }); }
		}
		const double Co = std::cos(P.R), S = std::sin(P.R);
		std::vector<FPoint> Out;
		Out.reserve(C.size());
		for (const FPoint& V : C) Out.push_back({ P.X + Co * V[0] - S * V[1], P.Y + S * V[0] + Co * V[1] });
		return Out;
	}

	double Stick(FPiece& P, const FPieces& To)
	{
		if (To.empty()) return 0;
		const double X0 = P.X, Y0 = P.Y;
		for (int I = 0; I < 14; ++I)
		{
			const FGap E = Gap(P, To);
			if (E.D < -.06) break;
			double N = Hyp(E.Gx, E.Gy);
			if (N == 0) N = 1;
			const double M = E.D + .1;
			P.X -= E.Gx / N * M;
			P.Y -= E.Gy / N * M;
		}
		if (P.K != Manche && std::abs(P.X) < .16) // presque au milieu : bien au milieu
		{
			const double X = P.X;
			P.X = 0;
			if (!Touches(P, To)) P.X = X;
		}
		return Hyp(P.X - X0, P.Y - Y0);
	}

	void Hold(FPieces& Ps)
	{
		if (Ps.empty() || IsReal(Ps) || Ps[0].Shape) return;
		if (Ps[0].K == Paume)
		{
			Ps[0].E = std::min(2.3, 1 + .24 * Cost(Ps));
			Ps[0].Y = .25 * Ps[0].E;
		}
		FPieces Ok{ Ps[0] };
		std::vector<size_t> Rest;
		for (size_t I = 1; I < Ps.size(); ++I) Rest.push_back(I);
		while (!Rest.empty())
		{
			bool bMoved = false;
			for (size_t I = 0; I < Rest.size();)
			{
				if (!Touches(Ps[Rest[I]], Ok)) { ++I; continue; }
				Ok.push_back(Ps[Rest[I]]);
				Rest.erase(Rest.begin() + std::ptrdiff_t(I));
				bMoved = true;
			}
			if (bMoved || Rest.empty()) continue;
			size_t Bi = 0;
			double Bd = 1e9;
			for (size_t I = 0; I < Rest.size(); ++I)
			{
				const double D = Gap(Ps[Rest[I]], Ok).D;
				if (D < Bd) { Bd = D; Bi = I; }
			}
			Stick(Ps[Rest[Bi]], Ok);
			Ok.push_back(Ps[Rest[Bi]]);
			Rest.erase(Rest.begin() + std::ptrdiff_t(Bi));
		}
	}

	FPieces Bench()
	{
		const auto Lump = [](EKind K, int Size, EClay C, double X, double Y, double R)
		{
			FPiece Q;
			Q.K = K; Q.T = uint8_t(Size); Q.C = C; Q.X = X; Q.Y = Y; Q.R = R;
			return Q;
		};
		const auto Beam = [&Lump](double X, double Y, double Long, double Thick, double R)
		{
			FPiece Q = Lump(Manche, 1, Grise, X, Y, R);
			Q.L = Long; Q.W = Thick;
			return Q;
		};
		const double Flat = TPi / 2;
		return { Beam(0, 2.7, 6.2, .8, Flat), Beam(-2.3, 1.35, 2.7, .8, 0), Beam(2.3, 1.35, 2.7, .8, 0),
			Lump(Boule, 1, Bleue, -2.1, 3.55, 0), Lump(Boule, 0, Jaune, -.9, 3.4, 0), Beam(1.3, 4.1, 2.4, .42, 0), Lump(Boudin, 2, Orange, 1.3, 5.4, Flat) };
	}

	double Balls(const FPiece& P) { return P.Pay >= 0 ? P.Pay : P.Found || IsBase(P) || P.K == Doigt ? 0 : P.K == Trait ? P.Flat * (P.bFull ? P.Thin : 1) / BallArea : Costs[std::min<int>(P.T, 2)]; }
	std::array<int, NumClay> Clay(const FPieces& Ps)
	{
		double Sum[NumClay] = {};
		for (const FPiece& P : Ps) Sum[std::min<size_t>(P.C, NumClay - 1)] += Balls(P);
		std::array<int, NumClay> N{};
		for (size_t C = 0; C < NumClay; ++C) if (Sum[C] > 0) N[C] = std::max(1, int(std::ceil(Sum[C] - .08)));
		return N;
	}
	int Cost(const FPieces& Ps) { int S = 0; for (const int N : Clay(Ps)) S += N; return S; }

	// ------------------------------------------------------------------------------------------------
	// La forme reconnue
	// ------------------------------------------------------------------------------------------------

	namespace
	{
		struct FFormInfo { const char* Id; const char* Name; const char* Says; double Base, Damage, Shock; };
		// Base : secondes entre deux coups d'une arme ordinaire
		constexpr FFormInfo Infos[NumForms] = {
			{ "epee", "Épée", "Trois coups rapides.", .4, 9, .5 },
			{ "marteau", "Marteau", "Un coup lourd, qui sonne.", 1.02, 23, 1.7 },
			{ "lance", "Lance", "Un coup droit et long, qui repousse.", .58, 14, .8 },
			{ "hache", "Hache", "Un grand coup large, qui touche tout un groupe.", .82, 17, .9 },
			{ "arc", "Arc", "Des flèches rapides, de loin.", .6, 11, .45 },
			{ "bouclier", "Bouclier", "Pousse fort et sonne.", .7, 9, 1.9 },
			{ "arbalete", "Arbalète", "Un carreau lent et lourd, qui traverse les ennemis.", 1.15, 25, 1.3 },
			{ "lancepierre", "Lance-pierre", "Des boulettes rapides, qui sonnent un peu.", .46, 8, .9 },
			{ "guitare", "Guitare", "Un accord : l'onde touche tout le monde autour.", .74, 12, .55 },
			{ "baton", "Bâton magique", "Une boule de magie qui suit sa cible.", .68, 13, .5 },
			{ "poings", "Grosses mains", "Des coups de poing en rafale.", .27, 6.5, .45 },
			{ "pioche", "Pioche", "Un coup de pointe, lourd et précis.", .84, 19, 1.1 },
			{ "truc", "Truc bizarre", "Personne ne sait ce que c'est. Ça tape quand même.", .66, 11, .8 }
		};
	}

	const char* FormId(int F) { return F >= 0 && F < NumForms ? Infos[F].Id : ""; }
	const char* Gesture(int F) { return F >= 0 && F < NumForms ? Infos[F].Says : ""; }
	int FindForm(const std::string& Id) { for (int F = 0; F < NumForms; ++F) if (Id == Infos[F].Id) return F; return Rien; }

	bool Likes(const std::string& Class, int F)
	{
		if (F == Truc) return true;
		if (Class == "guerrier") return F == Epee || F == Marteau || F == Lance || F == Hache || F == Bouclier || F == Pioche;
		if (Class == "archer") return F == Arc || F == Arbalete || F == Lancepierre;
		if (Class == "clerc") return F == Marteau || F == Poings || F == Pioche;
		if (Class == "pistolero") return F == Arbalete || F == Lancepierre; // ce qui se pointe et se tire, comme ses deux armes
		if (Class == "musicien") return F == Guitare;
		if (Class == "mage") return F == Baton;
		if (Class == "necromancien") return F == Baton || F == Hache;
		return false;
	}

	std::string NiceName(int F, const FPieces& Raw)
	{
		if (F < 0 || F >= NumForms) return "";
		if (IsReal(Raw)) return RealName(F);
		if (IsMolded(Raw)) return MoldName(Raw[0].Mold);
		const FPieces Ps = Grip(Raw, F);
		if (IsDrawn(Ps))
		{
			bool bBall = false, bThin = false, bSharp = false;
			for (const FPiece& P : Ps) if (P.K == Trait)
			{
				bBall |= P.bFull && P.Round > .8;
				bThin |= !P.bFull;
				int N = 0; // coins vifs d'une forme pleine
				for (size_t I = 0; P.bFull && I < P.Pts.size(); ++I)
				{
					const FPoint &A = P.Pts[(I + P.Pts.size() - 1) % P.Pts.size()], &B = P.Pts[I], &C = P.Pts[(I + 1) % P.Pts.size()];
					const double Ux = B[0] - A[0], Uy = B[1] - A[1], Vx = C[0] - B[0], Vy = C[1] - B[1], U = Hyp(Ux, Uy), V = Hyp(Vx, Vy);
					N += U > .2 && V > .2 && (Ux * Vx + Uy * Vy) / (U * V) < .2;
				}
				bSharp |= N > 2;
			}
			if (F == Marteau && bBall) return "Masse";
			if (F == Guitare && bSharp) return "Guitare électrique";
			if (F == Hache && Ps[0].K == Manche && Ps[0].T == 2 && bThin) return "Faux";
		}
		double L = 0;
		for (const FPiece& P : Ps) for (const FPoint& V : Contour(P)) L = std::max(L, Hyp(V[0], V[1]));
		if (F == Epee) return L < 2.5 ? "Dague" : L > 4.7 ? "Espadon" : "Épée";
		if (F == Marteau && !Has(Ps, Plaque) && Has(Ps, Boule)) return "Masse";
		if (F == Guitare && (Has(Ps, Pointe) || Has(Ps, Croissant))) return "Guitare électrique";
		if (F == Hache && Ps[0].K == Manche && Ps[0].T == 2 && Has(Ps, Croissant)) return "Faux";
		return Infos[F].Name;
	}

	FPieces Example(int F, uint32_t& Seed)
	{
		// L'ordre des tirages est celui du prototype : un tirage par ligne, jamais deux dans les arguments d'un même appel.
		FPieces P;
		auto R = [&Seed] { return Random(Seed); };
		auto Of = [&R](std::initializer_list<int> L) { return L.begin()[size_t(R() * double(L.size()))]; };
		auto U = [&R](double A, double B) { return A + (B - A) * R(); };
		auto M = [&P](int K, int T, double X, double Y, double A = 0) { FPiece N; N.K = uint8_t(K); N.T = uint8_t(T); N.X = X; N.Y = Y; N.R = A; P.push_back(N); };
		auto Up = [](int T) { return Handles[T] - .5; };
		switch (F)
		{
		case Epee:
		{
			const int T = Of({ 0, 0, 0, 1 });
			P.push_back(Handle(T));
			const double H = Up(T);
			if (R() < .75) M(Boudin, Of({ 0, 1 }), 0, H, TQ);
			double L = 0;
			switch (Of({ 0, 1, 2, 3, 4, 5 }))
			{
			case 0: M(Plaque, 2, 0, H + 1.5); L = 3.05; break;
			case 1: M(Plaque, 1, 0, H + 1); L = 2.05; break;
			case 2: M(Plaque, 1, 0, H + 1); M(Plaque, 1, 0, H + 2.7); L = 3.75; break;
			case 3: M(Plaque, 1, 0, H + 1); M(Plaque, 0, 0, H + 2.4); L = 3; break;
			case 4: M(Boudin, 2, 0, H + 1.3); L = 2.7; break;
			default: M(Plaque, 0, 0, H + .5); M(Plaque, 0, 0, H + 1.55); L = 2.15; break;
			}
			if (R() < .75) M(Pointe, Of({ 0, 1 }), 0, H + L + .2);
			break;
		}
		case Marteau:
		{
			const int T = Of({ 1, 1, 1, 2, 0 });
			P.push_back(Handle(T));
			const double H = Up(T);
			switch (Of({ 0, 1, 2, 3, 4, 5, 6 }))
			{
			case 0: M(Plaque, Of({ 1, 2 }), 0, H, TQ); break;
			case 1: M(Boudin, 2, 0, H, TQ); break;
			case 2: M(Plaque, 1, 0, H, TQ); M(Plaque, 1, 0, H - .6, TQ); break;
			case 3: M(Boule, 1, -.7, H); M(Boule, 1, .7, H); break;
			case 4: M(Boule, 2, 0, H + .4); break;
			case 5:
				M(Boule, Of({ 1, 2 }), 0, H + .4); M(Pointe, 0, -.8, H + .4, TQ); M(Pointe, 0, .8, H + .4, -TQ);
				if (R() < .5) M(Pointe, 0, 0, H + 1.3);
				break;
			default: M(Plaque, 0, -.55, H, TQ); M(Plaque, 0, .55, H, TQ); break;
			}
			break;
		}
		case Lance:
		{
			const int T = Of({ 2, 2, 2, 1 });
			P.push_back(Handle(T));
			double H = Up(T);
			if (T == 1) { M(Boudin, Of({ 1, 2 }), 0, H + .8); H += 1.7; }
			if (R() < .3) M(Boudin, 0, 0, H - .1, TQ);
			if (R() < .25) { M(Plaque, 0, 0, H + .5); H += 1; }
			M(Pointe, Of({ 0, 1, 1, 2 }), 0, H + .35);
			break;
		}
		case Hache:
		{
			const int T = Of({ 1, 1, 2, 0 });
			P.push_back(Handle(T));
			const double H = Up(T);
			switch (Of({ 0, 0, 1, 2, 3 }))
			{
			case 0: M(Croissant, Of({ 1, 2 }), .45, H - .5); break;
			case 1: M(Plaque, Of({ 0, 1 }), .6, H - .5); break;
			case 2: M(Pointe, 2, .65, H - .5, TQ); break;
			default: M(Plaque, 0, .55, H - .4, TQ); M(Croissant, 1, 1, H - .4); break;
			}
			break;
		}
		case Arc:
		{
			P.push_back(Handle(0));
			const int C = Of({ 1, 2 });
			const double A = U(.35, .7), L = Sizes[0][C][0] * .46;
			for (const int S : { -1, 1 })
			{
				const double Y = S > 0 ? .7 : -.4;
				M(Boudin, C, -L * std::sin(A), Y + S * L * std::cos(A), S * A);
				if (C == 1 && R() < .6) M(Boudin, 0, -L * 2 * std::sin(A) - .3, Y + S * (L * 2 * std::cos(A) + .3), S * (A + .35));
			}
			break;
		}
		case Bouclier:
			P.push_back(Handle(0));
			switch (Of({ 0, 1, 2, 3 }))
			{
			case 0: M(Boule, 2, 0, .1); M(Boule, 2, .4, .1); M(Boule, 2, -.4, .1); break;
			case 1: M(Boule, 2, 0, .7); M(Boule, 2, -.6, -.2); M(Boule, 2, .6, -.2); break;
			case 2: M(Plaque, 1, -.7, .1); M(Plaque, 1, 0, .1); M(Plaque, 1, .7, .1); break;
			default: M(Plaque, 1, -.4, .4); M(Plaque, 1, .4, .4); M(Pointe, 2, 0, -1.1, TPi); break;
			}
			break;
		case Arbalete:
		{
			P.push_back(Handle(1));
			const double H = Up(1);
			switch (Of({ 0, 0, 1, 2 }))
			{
			case 0: M(Croissant, Of({ 1, 2 }), 0, H - .1, TQ); break;
			case 1:
				for (const int S : { -1, 1 })
				{
					const int T = Of({ 0, 1 });
					const double A = U(1.75, 2.1);
					M(Boudin, T, S * .55, H - .15, -S * A);
				}
				break;
			default:
				M(Boudin, 1, 0, H, TQ);
				for (const int S : { -1, 1 }) M(Boudin, 0, S * 1.1, H - .45, -S * 2.6);
				break;
			}
			if (R() < .45) M(Pointe, 0, 0, H + .35);
			break;
		}
		case Lancepierre:
		{
			const int T = Of({ 0, 0, 1 });
			P.push_back(Handle(T));
			const double H = Up(T);
			if (R() < .7)
			{
				const int K = Of({ 0, 1 });
				const double A = U(.45, .8), L = Sizes[0][K][0] * .45;
				for (const int S : { -1, 1 }) M(Boudin, K, S * L * std::sin(A), H + L * std::cos(A), -S * A);
			}
			else M(Croissant, Of({ 1, 2 }), 0, H + .35, -TQ);
			break;
		}
		case Guitare:
		{
			const int T = Of({ 1, 1, 2 });
			P.push_back(Handle(T));
			const double H = Up(T);
			switch (Of({ 0, 0, 0, 1, 2, 3 }))
			{
			case 0: M(Boule, 1, 0, H + .3); M(Boule, 2, 0, H + 1.3); break;
			case 1: M(Boule, 2, 0, H + .4); M(Boule, 2, 0, H + 1.4); break;
			case 2:
				M(Boule, 2, 0, H + .8); M(Boule, 0, 0, H);
				M(Pointe, Of({ 0, 1 }), -.75, H + .2, 2.4);
				M(Pointe, Of({ 0, 1 }), .75, H + .2, -2.4);
				if (R() < .6) M(Boule, 1, 0, H + 1.5);
				break;
			default: M(Boule, 2, 0, H + 1.2); M(Plaque, 1, 0, H + .5); break;
			}
			break;
		}
		default: // bâton
		{
			const int T = Of({ 2, 2, 1 });
			P.push_back(Handle(T));
			const double H = Up(T);
			const int C = Of({ 0, 0, 1, 2 });
			if (C == 0) M(Boule, T == 1 ? 0 : Of({ 0, 1 }), 0, H + .2);
			else { M(Croissant, Of({ 0, 1 }), 0, H + .15, -TQ); if (C == 1) M(Boule, 0, 0, H + .55); }
			if (C == 2 && T == 1) { P[0] = Handle(2); P[1].Y = Up(2) + .15; }
			break;
		}
		}
		return P;
	}

	void Shake(FPieces& Ps, uint32_t& Seed, double Pos, double Angle)
	{
		auto N = [&Seed] { const double A = Random(Seed), B = Random(Seed); return std::sqrt(-2 * std::log(A + 1e-9)) * std::cos(6.283 * B); };
		constexpr double Notch = TPi / 12;
		for (size_t I = 1; I < Ps.size(); ++I)
		{
			Ps[I].X += Pos * N();
			Ps[I].Y += Pos * N();
			Ps[I].R = std::floor((Ps[I].R + Angle * N()) / Notch + .5) * Notch;
		}
		Hold(Ps);
	}

	FGuess Recognize(const FPieces& Ps, const std::string& Class)
	{
		FGuess G;
		if (Ps.empty()) return G;
		if (IsReal(Ps)) { G.Form = Ps[0].Found - 1; G.All = { { G.Form, 0. } }; return G; }
		if (Ps[0].Shape) { G.Form = Ps[0].Shape - 1; G.All = { { G.Form, 0. } }; return G; }
		if (Ps[0].K == Paume) { G.Form = Poings; G.All = { { Poings, 0. } }; return G; }
		if (Ps.size() < 2) return G;
		double Big = 0, Thin = 0;
		int Nb = 0;
		for (size_t I = 1; I < Ps.size(); ++I)
		{
			const double A = Area(Ps[I]);
			if (Ps[I].K == Boule || Ps[I].K == Plaque) { Big += A; ++Nb; }
			else Thin += A;
		}
		const double Part = Big / std::max(Big + Thin, 1e-9);
		const bool bDrawn = IsDrawn(Ps);
		auto Brake = [&](int F)
		{
			if (bDrawn) return 1.;
			switch (F)
			{
			case Arbalete: case Lancepierre: return Part > .45 ? 1.6 : 1.;
			case Arc: return Part > .45 ? 1.4 : 1.;
			case Guitare: return Part < .45 || Nb < 2 ? 1.6 : 1.;
			case Marteau: return Part < .3 ? 1.15 : 1.;
			case Bouclier: return Part < .45 ? 1.3 : 1.;
			default: return 1.;
			}
		};
		FVec V[2], T[2];
		Profile(Ps, V[0], V[1]);
		if (bDrawn) Profile(Grip(Ps, Epee), T[0], T[1]); // peut-être dessinée tête en bas
		double Best[NumLearned];
		std::fill(Best, Best + NumLearned, 1e9);
		for (const auto& M : bDrawn ? DrawnModels() : Models()) for (const FVec& W : bDrawn && M.first != Arc && M.first != Bouclier ? T : V)
		{
			double S = 0;
			for (size_t I = 0; I < W.size(); ++I) S += (W[I] - M.second[I]) * (W[I] - M.second[I]);
			S = std::sqrt(S) * Brake(M.first) * (Likes(Class, M.first) ? .92 : 1.); // à égalité, plutôt l'arme de sa classe
			Best[M.first] = std::min(Best[M.first], S);
		}
		for (int F = 0; F < NumLearned; ++F) G.All.push_back({ F, Best[F] });
		std::sort(G.All.begin(), G.All.end(), [](const auto& A, const auto& B) { return A.second < B.second; });
		G.bDoubt = G.All[1].second < G.All[0].second * 1.22;
		G.Form = G.All[0].second > 1.3 ? int(Truc) : G.All[0].first;
		if (bDrawn)
		{
			const int Pick = DrawnPick(Grip(Ps, Pioche));
			const bool bMine = Pick == 2 && Likes(Class, Pioche) && !Likes(Class, Arbalete);
			if (Pick) { G.All.insert(G.All.begin() + (bMine ? 0 : 1), { Pioche, G.All[0].second }); G.bDoubt = true; }
			if (bMine) G.Form = Pioche;
			return G;
		}
		if (IsPick(Ps)) { G.All.insert(G.All.begin(), { Pioche, 0. }); G.Form = Pioche; G.bDoubt = true; }
		else if (MaybePick(Ps)) { G.All.insert(G.All.begin() + 1, { Pioche, G.All[0].second }); G.bDoubt = true; }
		return G;
	}

	// ------------------------------------------------------------------------------------------------
	// Les chiffres
	// ------------------------------------------------------------------------------------------------

	int Level(const FPieces& Ps) { if (IsReal(Ps) || IsMolded(Ps)) return 2; const int N = Cost(Ps); return N < 4 ? 1 : N < 8 ? 2 : 3; }

	FStats Stats(const FPieces& Raw, int Form, const std::string& Class)
	{
		FStats O;
		O.Form = Form;
		if (Form < 0 || Form >= NumForms || Raw.empty()) return O;
		const FPieces Ps = Grip(Raw, Form);
		double Mass = 0, End = 0, L = 0, Of[NumClay] = {};
		bool bEdge = false, bTip = false;
		for (const FPiece& P : Ps)
		{
			const double A = Area(P);
			Mass += A;
			End += A * std::max(0., P.Y);
			for (const FPoint& V : Contour(P)) L = std::max(L, Hyp(V[0], V[1]));
			if (IsBase(P)) continue;
			Of[std::min<int>(P.C, NumClay - 1)] += A;
			bEdge |= P.K == Plaque || P.K == Croissant || (P.bFull && P.Round < .75);
		}
		if (IsDrawn(Ps)) // le bout le plus loin de la main est-il fin ?
		{
			FPoint Tip{ 0, 1 };
			double Far = 0, Thick = 0;
			for (const FPiece& P : Ps) if (P.K == Trait) for (const FPoint& V : Contour(P)) if (Hyp(V[0], V[1]) > Far) { Far = Hyp(V[0], V[1]); Tip = V; }
			if (Far > L - .3 && Far > .5)
			{
				const double Ux = Tip[0] / Far, Uy = Tip[1] / Far;
				for (double S = -.8; S <= .8; S += .05) if (Union(Ps, Tip[0] - Ux * .35 - Uy * S, Tip[1] - Uy * .35 + Ux * S) < 0) Thick += .05;
				bTip = Thick < .5;
			}
		}
		for (const FPiece& P : Ps) if (P.K == Pointe)
		{
			const double Pl = Length(P) / 2;
			bTip |= Hyp(P.X - std::sin(P.R) * Pl, P.Y + std::cos(P.R) * Pl) > L - .45;
		}
		O.Color = int(std::max_element(Of, Of + NumClay) - Of);
		O.Long = L;
		O.Level = Level(Ps);
		O.bLiked = IsMolded(Raw) || Likes(Class, Form); // une empreinte va à tout le monde
		O.bFar = Form == Arc || Form == Arbalete || Form == Lancepierre || Form == Baton;
		O.bPierce = Form == Arbalete;
		const double Heavy = Clip(Mass / 3.2, .45, 2.3), Lift = End / std::max(Mass, 1e-9);
		constexpr double Bonus[3] = { 1, 1.15, 1.3 };
		O.Period = Infos[Form].Base * (.62 + .38 * Heavy) * (1 + std::max(0., L - 3) * .05);
		// toutes les classes frappent à pleine force (Benjamin, 30 décembre) : on ne fabrique qu'à partir de l'Ouest
		// ×2 : les attaques de base du jeu font 34 à 45 dégâts par seconde
		O.Damage = 2 * Infos[Form].Damage * Bonus[O.Level - 1] * (.6 + .4 * Heavy) * (bTip && Form != Marteau && Form != Pioche ? 1.1 : 1);
		const double Shock = Infos[Form].Shock * (.5 + .25 * Lift) * std::sqrt(Heavy);
		const double Units = O.bFar ? (Form == Lancepierre ? 13 : 16) + L * .5
			: Form == Guitare ? 1.6 + Mass * .24
			: Form == Poings ? 1.45 + L * .25
			: .9 + L * .46 * (Form == Lance ? 1.12 : Form == Marteau || Form == Pioche ? .95 : 1);
		O.Range = Clip(Units * 125, 200., 2700.);
		O.Angle = Form == Lance ? 40 : Form == Pioche ? 60 : Form == Hache ? 170 : Form == Bouclier ? 100 : (Form == Epee ? 105 : 90) + (bEdge ? 20 : 0);
		O.Push = Form == Bouclier ? 750 : Form == Lance ? 420 : Clip(Shock * 160, 0., 500.);
		O.Stun = Form == Marteau || Form == Bouclier ? Clip(Shock * .3, .25, .7) : Form == Lancepierre ? .15 : 0;
		switch (int(IsMolded(Raw) ? Raw[0].Mold : 0))
		{
		case Cactus: O.Damage *= .85; O.Stun = 0; break;
		case Roue: O.Damage *= .7; O.Range = 1300; break;
		case Cornes: O.Push = 1000; break;
		case Echelle: O.Range *= 1.25; O.Period *= 1.15; break;
		case Piano: O.Damage *= 1.5; O.Period *= 1.45; O.Stun = .9; O.Push = 700; break;
		case Helice: O.Angle = 360; O.Damage *= .85; break;
		case Cloche: O.Stun = .6; O.Range = 420; O.Period *= 1.2; break;
		default: break;
		}
		return O;
	}

	// ------------------------------------------------------------------------------------------------
	// La peau : des formes fondues, un coup de pouce (flou) pour arrondir, puis une surface
	// ------------------------------------------------------------------------------------------------

	namespace
	{
		double Half(const FPiece& P, double W)
		{
			const int K = P.K;
			if (K == Trait) return P.bFull ? .15 + W * (.05 + .2 * P.Round * P.Round * P.Round * P.Round) : W / 2;
			return K == Boule ? W * .42 : K == Plaque ? .17 + W * .05 : K == Pointe ? .15 + W * .09 : K == Croissant ? W * .1 + .05 : K == Paume ? .3 : W / 2;
		}
		/** La distance à plat devient une distance dans l'espace. */
		double Sd3(const FPiece& P, double W, double D2, double Z)
		{
			const double H = Half(P, W);
			if (P.K == Boule)
			{
				const double R = W / 2, A = std::max(0., D2 + R);
				return (std::sqrt(A * A / (R * R) + Z * Z / (H * H)) - 1) * std::min(R, H);
			}
			if (P.K == Boudin || P.K == Manche || P.K == Doigt || (P.K == Trait && !P.bFull)) { const double A = std::max(0., D2 + H); return Hyp(A, Z) - H; }
			const double E = std::min(H * .8, .17), Fx = D2 + E, Fz = std::abs(Z) - H + E;
			return Hyp(std::max(Fx, 0.), std::max(Fz, 0.)) + std::min(std::max(Fx, Fz), 0.) - E;
		}
		double SMin(double A, double B, double K) { const double H = std::max(K - std::abs(A - B), 0.) / K; return std::min(A, B) - H * H * K * .25; }
		/** Une main : la paume, cinq doigts, et la pâte ajoutée un peu plus petite, pour la laisser voir. */
		FPieces Spread(const FPieces& Ps)
		{
			if (Ps.empty() || Ps[0].K != Paume) return Ps;
			constexpr double F[5][4] = { { -.3, .72, .12, .5 }, { -.1, .82, .04, .58 }, { .11, .8, -.05, .56 }, { .31, .7, -.14, .46 }, { .5, .28, -.95, .5 } };
			FPieces O{ Ps[0] };
			const double E = Ps[0].E;
			for (const auto& D : F)
			{
				FPiece P;
				P.K = Doigt; P.L = D[3] * E; P.W = .24 * E; P.X = D[0] * E; P.Y = D[1] * E; P.R = D[2]; P.C = Ps.size() > 1 ? Ps[1].C : uint8_t(Grise);
				O.push_back(P);
			}
			for (size_t I = 1; I < Ps.size(); ++I)
			{
				O.push_back(Ps[I]);
				if (Ps[I].K == Boule) O.back().L = O.back().W = Length(Ps[I]) * .62;
			}
			return O;
		}
	}

	std::array<float, 3> ClayColor(int C)
	{
		const ArcPate::FRgb& T = ArcPate::Tint[Clip(C, 0, NumClay - 1)]; // celles du sac et des restes
		return { T.R, T.G, T.B };
	}

	double Fit(const FMesh& M, int Form)
	{
		if (M.Pos.empty()) return 1;
		std::array<float, 3> A = M.Pos[0], B = A;
		for (const auto& P : M.Pos) for (size_t I = 0; I < 3; ++I) { A[I] = std::min(A[I], P[I]); B[I] = std::max(B[I], P[I]); }
		const double Long = std::max(B[0] - A[0], B[1] - A[1]) * UnitCm;
		return std::min(1., HeroCm * (Form == Poings ? MaxFist : MaxWeapon) / std::max(Long, 1.));
	}

	FMesh Melt(const FPieces& Raw, double Step, double Force)
	{
		if (IsReal(Raw)) return RealMesh(Raw[0].Found - 1);
		FMesh M;
		const FPieces Ps = Spread(Raw);
		const size_t N = Ps.size();
		if (!N) return M;
		Force = std::max(Force, .001);
		double X0 = 9, X1 = -9, Y0 = 9, Y1 = -9, Zm = 0;
		std::vector<double> W(N), K(N), D(N);
		for (size_t Q = 0; Q < N; ++Q)
		{
			const FPiece& P = Ps[Q];
			W[Q] = Width(P);
			K[Q] = std::max(.001, std::min(.3, .5 * W[Q]) * Force);
			Zm = std::max(Zm, Half(P, W[Q]));
			for (const FPoint& V : Contour(P)) { X0 = std::min(X0, V[0]); X1 = std::max(X1, V[0]); Y0 = std::min(Y0, V[1]); Y1 = std::max(Y1, V[1]); }
			if (P.K == Croissant) { const double R = Length(P) * .56; X0 = std::min(X0, P.X - R); X1 = std::max(X1, P.X + R); Y0 = std::min(Y0, P.Y - R); Y1 = std::max(Y1, P.Y + R); }
		}
		const double Margin = .16 + Step * 1.5, Z0 = -Zm - Margin;
		X0 -= Margin; Y0 -= Margin; X1 += Margin; Y1 += Margin;
		const int Nx = int(std::ceil((X1 - X0) / Step)) + 1, Ny = int(std::ceil((Y1 - Y0) / Step)) + 1, Nz = int(std::ceil(2 * (Zm + Margin) / Step)) + 1;
		const int Sy = Nx, Sz = Nx * Ny, Count = Sz * Nz;
		std::vector<float> V(size_t(Count), 0.f);
		for (int J = 0; J < Ny; ++J) for (int I = 0; I < Nx; ++I)
		{
			const double X = X0 + I * Step, Y = Y0 + J * Step;
			double Near = 9;
			for (size_t Q = 0; Q < N; ++Q) { D[Q] = SdFast(Ps[Q], X, Y); Near = std::min(Near, D[Q]); }
			for (int L = 0; L < Nz; ++L)
			{
				float& O = V[size_t(I + Sy * J + Sz * L)];
				if (Near > .5) { O = float(Near); continue; }
				const double Z = Z0 + L * Step;
				double S = Sd3(Ps[0], W[0], D[0], Z);
				for (size_t Q = 1; Q < N; ++Q) S = SMin(S, Sd3(Ps[Q], W[Q], D[Q], Z), K[Q]);
				O = float(S + .010 * std::sin(X * 3.3 + Y * 2.1) + .008 * std::sin(Y * 4.7 - Z * 3 + 1) + .005 * std::sin(X * 8.1 + Y * 6.3 + Z * 7)); // jamais tout à fait lisse
			}
		}
		// le flou arrondit les creux et les arêtes sans gonfler les surfaces déjà alignées
		double Soft = .19; // un trait fin disparaîtrait sous un grand flou
		for (const FPiece& P : Ps) if (P.K == Trait && !P.bFull) Soft = std::min(Soft, P.B * .6);
		const double Ray = std::floor(Soft * Force / Step * 2 + .5) / 2;
		if (Ray >= .5)
		{
			const float W1 = float(std::exp(-.5 / (Ray * Ray))), W2 = float(std::exp(-2 / (Ray * Ray))), W3 = float(std::exp(-4.5 / (Ray * Ray))), S0 = 1 + 2 * (W1 + W2 + W3);
			std::vector<float> T(V.size());
			const int Axes[3][6] = { { 1, Nx, Sy, Ny, Sz, Nz }, { Sy, Ny, 1, Nx, Sz, Nz }, { Sz, Nz, 1, Nx, Sy, Ny } };
			for (const auto& A : Axes)
			{
				for (int B = 0; B < A[5]; ++B) for (int C = 0; C < A[3]; ++C)
				{
					const float* From = &V[size_t(C * A[2] + B * A[4])];
					float* To = &T[size_t(C * A[2] + B * A[4])];
					auto G = [&](int Q) { return From[A[0] * Clip(Q, 0, A[1] - 1)]; };
					for (int I = 0; I < A[1]; ++I) To[A[0] * I] = (G(I) + W1 * (G(I - 1) + G(I + 1)) + W2 * (G(I - 2) + G(I + 2)) + W3 * (G(I - 3) + G(I + 3))) / S0;
				}
				V.swap(T);
			}
			for (float& F : V) F -= float(.035 * Force * Soft / .19);
		}
		auto Read = [&](double X, double Y, double Z)
		{
			X = (X - X0) / Step; Y = (Y - Y0) / Step; Z = (Z - Z0) / Step;
			const int I = Clip(int(X), 0, Nx - 2), J = Clip(int(Y), 0, Ny - 2), L = Clip(int(Z), 0, Nz - 2);
			const double A = X - I, B = Y - J, C = Z - L;
			auto F = [&](int O) { const float* P = &V[size_t(O)]; return (P[0] * (1 - A) + P[1] * A) * (1 - B) + (P[Sy] * (1 - A) + P[Sy + 1] * A) * B; };
			const int Q = I + Sy * J + Sz * L;
			return F(Q) * (1 - C) + F(Q + Sz) * C;
		};
		std::vector<std::array<float, 3>> Tint;
		const bool bBare = Raw.size() == 1 && Raw[0].K == Paume; // une main nue a la couleur de la peau
		for (const FPiece& P : Ps) Tint.push_back(bBare ? std::array<float, 3>{ .584f, .314f, .171f } : IsBase(P) ? (P.K == Paume && N > 6 ? ClayColor(Ps[6].C) : std::array<float, 3>{ .40f, .20f, .085f }) : ClayColor(P.C)); // le manche est en bois
		std::vector<int> Id(V.size(), -1);
		constexpr int Edges[12][2] = { { 0, 1 }, { 2, 3 }, { 4, 5 }, { 6, 7 }, { 0, 2 }, { 1, 3 }, { 4, 6 }, { 5, 7 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
		int Corner[8];
		for (int Q = 0; Q < 8; ++Q) Corner[Q] = (Q & 1) + (Q >> 1 & 1) * Sy + (Q >> 2 & 1) * Sz;
		for (int L = 0; L < Nz - 1; ++L) for (int J = 0; J < Ny - 1; ++J) for (int I = 0; I < Nx - 1; ++I)
		{
			const int C = I + Sy * J + Sz * L;
			int G = 0;
			for (int Q = 0; Q < 8; ++Q) if (V[size_t(C + Corner[Q])] < 0) G |= 1 << Q;
			if (!G || G == 255) continue;
			double X = 0, Y = 0, Z = 0;
			int T = 0;
			for (const auto& E : Edges)
			{
				const double A = V[size_t(C + Corner[E[0]])], B = V[size_t(C + Corner[E[1]])];
				if ((A < 0) == (B < 0)) continue;
				const double F = A / (A - B);
				auto Mix = [&](int Bit) { const double P = E[0] >> Bit & 1, O = E[1] >> Bit & 1; return P + F * (O - P); };
				X += Mix(0); Y += Mix(1); Z += Mix(2);
				++T;
			}
			X = X0 + (I + X / T) * Step; Y = Y0 + (J + Y / T) * Step; Z = Z0 + (L + Z / T) * Step;
			double Gx = Read(X + Step, Y, Z) - Read(X - Step, Y, Z), Gy = Read(X, Y + Step, Z) - Read(X, Y - Step, Z), Gz = Read(X, Y, Z + Step) - Read(X, Y, Z - Step);
			const double Gl = std::max(std::sqrt(Gx * Gx + Gy * Gy + Gz * Gz), 1e-9);
			Id[size_t(C)] = int(M.Pos.size());
			M.Pos.push_back({ float(X), float(Y), float(Z) });
			M.Nor.push_back({ float(Gx / Gl), float(Gy / Gl), float(Gz / Gl) });
			// les couleurs se mêlent un peu, comme deux pâtes pressées ensemble
			double Dm = 9, S = 0, Rgb[3] = {};
			for (size_t Q = 0; Q < N; ++Q)
			{
				D[Q] = Sd3(Ps[Q], W[Q], Sd(Ps[Q], X, Y), Z);
				if (Q) D[Q] += .05 * (std::sin(X * 9 + double(Q) * 2 + std::sin(Y * 7) * 1.5) * .6 + std::sin(Y * 13 + Z * 9 + double(Q)) * .4);
				Dm = std::min(Dm, D[Q]);
			}
			for (size_t Q = 0; Q < N; ++Q)
			{
				const double E = std::exp(-(D[Q] - Dm) / .05);
				S += E;
				for (size_t R = 0; R < 3; ++R) Rgb[R] += E * Tint[Q][R];
			}
			M.Col.push_back({ float(Rgb[0] / S), float(Rgb[1] / S), float(Rgb[2] / S) });
		}
		auto Quad = [&](int A, int B, int C, int E, bool bFlip)
		{
			const int Ia = Id[size_t(A)], Ib = Id[size_t(B)], Ic = Id[size_t(C)], Ie = Id[size_t(E)];
			if (Ia < 0 || Ib < 0 || Ic < 0 || Ie < 0) return;
			for (const int V3 : { Ia, bFlip ? Ic : Ib, bFlip ? Ib : Ic, Ib, bFlip ? Ic : Ie, bFlip ? Ie : Ic }) M.Tri.push_back(uint32_t(V3));
		};
		for (int L = 1; L < Nz - 1; ++L) for (int J = 1; J < Ny - 1; ++J) for (int I = 1; I < Nx - 1; ++I)
		{
			const int C = I + Sy * J + Sz * L;
			const bool S = V[size_t(C)] < 0;
			if (S != (V[size_t(C + 1)] < 0)) Quad(C - Sy - Sz, C - Sz, C - Sy, C, !S);
			if (S != (V[size_t(C + Sy)] < 0)) Quad(C - 1 - Sz, C - Sz, C - 1, C, S);
			if (S != (V[size_t(C + Sz)] < 0)) Quad(C - 1 - Sy, C - Sy, C - 1, C, !S);
		}
		return M;
	}

	FFront Front(const FMesh& M, double Ink)
	{
		FFront O;
		std::vector<std::pair<float, size_t>> Order;
		for (size_t T = 0; T + 2 < M.Tri.size(); T += 3)
		{
			const auto &A = M.Pos[M.Tri[T]], &B = M.Pos[M.Tri[T + 1]], &C = M.Pos[M.Tri[T + 2]];
			if ((B[0] - A[0]) * (C[1] - A[1]) - (B[1] - A[1]) * (C[0] - A[0]) <= 0) continue; // tourné vers la table
			Order.push_back({ A[2] + B[2] + C[2], T });
		}
		std::sort(Order.begin(), Order.end());
		O.Ink.reserve(Order.size() * 3);
		O.Paint.reserve(Order.size() * 3);
		for (const auto& P : Order) for (size_t Q = 0; Q < 3; ++Q)
		{
			const size_t V = M.Tri[P.second + Q];
			const auto &X = M.Pos[V], &N = M.Nor[V], &C = M.Col[V];
			const float Flat = std::max(std::sqrt(N[0] * N[0] + N[1] * N[1]), 1e-4f), Out = float(Ink) * std::min(1.f, Flat * 1.6f) / Flat;
			O.Ink.push_back({ X[0] + N[0] * Out, X[1] + N[1] * Out, .012f, .008f, .018f });
			// une ombre franche, comme dans la BD, à peine adoucie
			const float Lit = -.42f * N[0] + .55f * N[1] + .72f * N[2], E = Clip((Lit - .20f) / .16f, 0.f, 1.f), K = .52f + .48f * E * E * (3 - 2 * E);
			O.Paint.push_back({ X[0], X[1], C[0] * K, C[1] * K, C[2] * (K * .9f + .1f) });
		}
		return O;
	}
}
