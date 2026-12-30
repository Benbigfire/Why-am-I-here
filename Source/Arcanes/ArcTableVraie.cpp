// Les vraies armes, trouvées dans les bâtiments de l'Ouest : du fer, du bois et des cordes, pas de la pâte. Leur forme ne se redessine pas.
// Pour les chiffres, le toucher et la place sur le tapis, chacune est faite de morceaux ordinaires, marqués Found ; sa peau est modelée ici.
// Vérifié et dessiné sans Unreal : Outils/VerifTable.
#include "ArcTableCore.h"
#include <cmath>

namespace ArcTable
{
	namespace
	{
		constexpr double RealPi = 3.14159265358979323846;
		using FTone = std::array<float, 3>;
		constexpr FTone Steel{ .20f, .235f, .29f }, Bright{ .55f, .60f, .66f }, Oak{ .30f, .145f, .055f }, Leather{ .13f, .045f, .022f }, Honey{ .70f, .30f, .075f },
			Rosewood{ .20f, .065f, .03f }, Night{ .012f, .008f, .010f }, Bone{ .82f, .74f, .56f }, Brass{ .75f, .42f, .08f };

		/** Peau faite de pièces nettes. Même repère que Melt : x à droite, y en haut, z vers celui qui regarde. */
		struct FSmith
		{
			FMesh M;

			uint32_t Dot(double X, double Y, double Z, double Nx, double Ny, double Nz, const FTone& C)
			{
				const double L = std::max(std::sqrt(Nx * Nx + Ny * Ny + Nz * Nz), 1e-9);
				M.Pos.push_back({ float(X), float(Y), float(Z) });
				M.Nor.push_back({ float(Nx / L), float(Ny / L), float(Nz / L) });
				M.Col.push_back(C);
				return uint32_t(M.Pos.size() - 1);
			}
			void Face(uint32_t A, uint32_t B, uint32_t C) { M.Tri.insert(M.Tri.end(), { A, B, C }); }

			/** Une plaque épaisse aux arêtes cassées. P tourne vers la gauche et se voit en entier depuis (Cx, Cy). bRound : bord arrondi, sinon à facettes. */
			void Slab(const FPoints& P, double Cx, double Cy, double Z0, double Z1, double Edge, const FTone& Side, const FTone& Front, bool bRound = false)
			{
				const size_t N = P.size();
				const auto In = [&](size_t I) { const double Dx = P[I][0] - Cx, Dy = P[I][1] - Cy, K = 1 - Edge / std::max(std::hypot(Dx, Dy), Edge * 1.5); return std::array<double, 2>{ Cx + Dx * K, Cy + Dy * K }; };
				const auto Out = [&](size_t I) { const auto &A = P[I % N], &B = P[(I + 1) % N]; const double L = std::max(std::hypot(B[0] - A[0], B[1] - A[1]), 1e-9); return std::array<double, 2>{ (B[1] - A[1]) / L, (A[0] - B[0]) / L }; };
				const uint32_t Top = Dot(Cx, Cy, Z1, 0, 0, 1, Front), Low = Dot(Cx, Cy, Z0, 0, 0, -1, Side);
				for (size_t I = 0; I < N; ++I)
				{
					const size_t J = (I + 1) % N;
					const auto A = In(I), B = In(J);
					Face(Top, Dot(A[0], A[1], Z1, 0, 0, 1, Front), Dot(B[0], B[1], Z1, 0, 0, 1, Front));
					Face(Low, Dot(B[0], B[1], Z0, 0, 0, -1, Side), Dot(A[0], A[1], Z0, 0, 0, -1, Side));
					std::array<double, 2> Na = Out(I), Nb = Na;
					if (bRound) { const auto Before = Out(I + N - 1), After = Out(I + 1); Nb = { Na[0] + After[0], Na[1] + After[1] }; Na = { Na[0] + Before[0], Na[1] + Before[1] }; }
					const struct { double X0, Y0, X1, Y1, Z; } Ring[4] = { { A[0], A[1], B[0], B[1], Z0 }, { P[I][0], P[I][1], P[J][0], P[J][1], Z0 + Edge }, { P[I][0], P[I][1], P[J][0], P[J][1], Z1 - Edge }, { A[0], A[1], B[0], B[1], Z1 } };
					for (int R = 0; R < 3; ++R)
					{
						const auto &L = Ring[R], &H = Ring[R + 1];
						const double Up = R == 0 ? -.8 : R == 2 ? .8 : 0;
						const FTone& C = R == 2 ? Front : Side;
						const uint32_t V0 = Dot(L.X0, L.Y0, L.Z, Na[0], Na[1], Up, C), V1 = Dot(L.X1, L.Y1, L.Z, Nb[0], Nb[1], Up, C), V2 = Dot(H.X1, H.Y1, H.Z, Nb[0], Nb[1], Up, C), V3 = Dot(H.X0, H.Y0, H.Z, Na[0], Na[1], Up, C);
						Face(V0, V1, V2);
						Face(V0, V2, V3);
					}
				}
			}

			struct FKnot { double X, Y, R; };
			/** Une tige qui suit ces points, à cette hauteur, les bouts arrondis. */
			void Rod(std::vector<FKnot> P, double Z, const FTone& C, int Sides = 10)
			{
				const auto Along = [](const FKnot& A, const FKnot& B) { const double L = std::max(std::hypot(B.X - A.X, B.Y - A.Y), 1e-9); return std::array<double, 2>{ (B.X - A.X) / L, (B.Y - A.Y) / L }; };
				const auto T0 = Along(P[0], P[1]), T1 = Along(P[P.size() - 2], P.back());
				const FKnot A = P.front(), B = P.back();
				P.insert(P.begin(), { A.X - T0[0] * A.R * .5, A.Y - T0[1] * A.R * .5, A.R * .55 });
				P.push_back({ B.X + T1[0] * B.R * .5, B.Y + T1[1] * B.R * .5, B.R * .55 });
				const size_t N = P.size();
				uint32_t First = 0, Last = 0;
				for (size_t I = 0; I < N; ++I)
				{
					const auto T = I == 0 ? T0 : I + 1 == N ? T1 : Along(P[I - 1], P[I + 1]);
					const double Tilt = I == 0 ? -1 : I + 1 == N ? 1 : 0;
					const uint32_t At = uint32_t(M.Pos.size());
					for (int K = 0; K < Sides; ++K)
					{
						const double G = 2 * RealPi * K / Sides, Co = std::cos(G), S = std::sin(G);
						Dot(P[I].X - T[1] * Co * P[I].R, P[I].Y + T[0] * Co * P[I].R, Z + S * P[I].R, -T[1] * Co + T[0] * Tilt, T[0] * Co + T[1] * Tilt, S, C);
					}
					if (I) for (int K = 0; K < Sides; ++K)
					{
						const uint32_t K0 = uint32_t(K), K1 = uint32_t((K + 1) % Sides);
						Face(Last + K0, Last + K1, At + K1);
						Face(Last + K0, At + K1, At + K0);
					}
					if (!I) First = At;
					Last = At;
				}
				for (int K = 1; K + 1 < Sides; ++K) { Face(First, First + uint32_t(K) + 1, First + uint32_t(K)); Face(Last, Last + uint32_t(K), Last + uint32_t(K) + 1); }
			}
			void Grip(double Y0, double Y1, double R)
			{
				for (double Y = Y0; Y < Y1; Y += .19) Rod({ { -.02, Y, R }, { .02, Y + .1, R } }, 0, Leather);
			}
			/** Le manche en bois, un peu renflé au bout, et sa poignée de cuir. */
			void Shaft(double Top) { Rod({ { 0, -.45, .23 }, { 0, -.2, .18 }, { 0, 1, .165 }, { 0, Top, .175 } }, 0, Oak); Grip(-.2, .55, .2); }
		};

		FPoints Box(double X0, double Y0, double X1, double Y1, double Cut)
		{
			return { { X0 + Cut, Y0 }, { X1 - Cut, Y0 }, { X1, Y0 + Cut }, { X1, Y1 - Cut }, { X1 - Cut, Y1 }, { X0 + Cut, Y1 }, { X0, Y1 - Cut }, { X0, Y0 + Cut } };
		}
	}

	bool IsReal(const FPieces& Ps) { return !Ps.empty() && Ps[0].Found; }

	FPieces Real(int Form)
	{
		FPieces P;
		const auto Add = [&P](int K, double X, double Y, double L, double W, double R = 0) { FPiece N; N.K = uint8_t(K); N.X = X; N.Y = Y; N.L = L; N.W = W; N.R = R; P.push_back(N); };
		switch (Form)
		{
		case Marteau: P.push_back(Handle(1)); Add(Plaque, 0, 2.4, 1, 2.2); break;
		case Hache: P.push_back(Handle(1)); Add(Plaque, .55, 1.95, 1.4, 1.5); break;
		case Pioche: P.push_back(Handle(1)); Add(Boudin, 0, 2.25, 3.2, .42, RealPi / 2); break;
		case Arc: P.push_back(Handle(0)); Add(Boudin, .02, .4, 4, .3); Add(Boudin, -.8, .4, 3.8, .12); break;
		case Guitare: P.push_back(Handle(1)); Add(Plaque, 0, 3.2, 2.6, 1.9); break;
		case Epee: P.push_back(Handle(0)); Add(Boudin, 0, .85, 1.3, .3, RealPi / 2); Add(Plaque, 0, 2.5, 3.1, .5); break;
		case Lance: P.push_back(Handle(2)); Add(Pointe, 0, 4.7, 1.3, .7); break;
		default: return {};
		}
		for (FPiece& Q : P) Q.Found = uint8_t(Form + 1);
		return P;
	}

	const char* RealName(int Form)
	{
		return Form == Marteau ? "Masse de forgeron" : Form == Hache ? "Hache de bûcheron" : Form == Pioche ? "Pioche de mineur" : Form == Arc ? "Arc de chasse" : Form == Guitare ? "Vieille guitare" : Form == Epee ? "Épée d'officier" : Form == Lance ? "Pique de garde" : "";
	}

	FMesh RealMesh(int Form)
	{
		FSmith S;
		switch (Form)
		{
		case Marteau:
			S.Shaft(2.95);
			S.Slab(Box(-.72, 1.98, .72, 2.82, .1), 0, 2.4, -.4, .4, .07, Steel, Steel);
			for (const double X : { -.92, .92 }) S.Slab(Box(X - .22, 1.88, X + .22, 2.92, .1), X, 2.4, -.48, .48, .08, Bright, Bright);
			S.Slab(Box(-.16, 2.24, .16, 2.56, .05), 0, 2.4, .38, .46, .02, Brass, Brass);
			break;
		case Hache:
			S.Shaft(2.55);
			S.Slab({ { -.4, 1.68 }, { .2, 1.68 }, { .62, 1.42 }, { .98, 1.2 }, { 1.0, 1.95 }, { .98, 2.7 }, { .62, 2.48 }, { .2, 2.22 }, { -.4, 2.22 } }, .3, 1.95, -.24, .24, .07, Steel, Steel);
			S.Slab({ { .92, 1.24 }, { 1.06, 1.12 }, { 1.24, 1.5 }, { 1.3, 1.95 }, { 1.24, 2.4 }, { 1.06, 2.78 }, { .92, 2.66 }, { .98, 1.95 } }, 1.1, 1.95, -.17, .27, .05, Bright, Bright);
			break;
		case Pioche:
			S.Shaft(2.6);
			S.Rod({ { -1.62, 1.72, .05 }, { -1.25, 2.02, .13 }, { -.7, 2.26, .19 }, { 0, 2.36, .23 }, { .7, 2.26, .19 }, { 1.25, 2.02, .13 }, { 1.62, 1.72, .05 } }, 0, Steel, 8);
			for (const double X : { -1., 1. }) S.Rod({ { X * 1.3, 1.99, .13 }, { X * 1.64, 1.7, .055 } }, .02, Bright, 8);
			S.Slab(Box(-.27, 2.04, .27, 2.66, .08), 0, 2.35, -.29, .29, .06, Steel, Steel);
			break;
		case Arc:
		{
			std::vector<FSmith::FKnot> Wood;
			for (int I = 0; I <= 20; ++I) { const double T = I / 10. - 1; Wood.push_back({ -.85 * T * T + (std::abs(T) > .85 ? (std::abs(T) - .85) * .9 : 0), .4 + 1.95 * T, .15 - .075 * std::abs(T) }); }
			S.Rod(Wood, 0, Oak);
			for (const size_t I : { size_t(1), size_t(19) }) S.Rod({ { Wood[I].X - .02, Wood[I].Y - .04, .115 }, { Wood[I].X, Wood[I].Y + .04, .115 } }, 0, Bone, 8);
			S.Rod({ { Wood[1].X - .05, Wood[1].Y, .028 }, { Wood[19].X - .05, Wood[19].Y, .028 } }, 0, Bone, 5);
			for (double Y = .02; Y < .75; Y += .19) S.Rod({ { -.02, Y, .185 }, { -.02, Y + .1, .185 } }, 0, Leather);
			break;
		}
		case Guitare:
		{
			// la caisse : hanches, taille, hanches
			constexpr double Wide[11] = { .22, .66, .78, .74, .62, .62, .80, 1., 1.06, .9, .42 };
			FPoints Body;
			const auto Half = [&Wide](double T) // passe en douceur par chaque largeur
			{
				const double V = Clip(T, 0., 1.) * 10;
				const int I = std::min(9, int(V));
				const double F = V - I, A = Wide[std::max(0, I - 1)], B = Wide[I], C = Wide[I + 1], D = Wide[std::min(10, I + 2)];
				return B + .5 * F * (C - A + F * (2 * A - 5 * B + 4 * C - D + F * (3 * (B - C) + D - A)));
			};
			for (int I = 0; I <= 20; ++I) Body.push_back({ Half(I / 20.), 1.9 + 2.55 * I / 20. });
			for (int I = 20; I >= 0; --I) Body.push_back({ -Half(I / 20.), 1.9 + 2.55 * I / 20. });
			S.Slab(Body, 0, 3.1, -.32, .32, .06, Rosewood, Honey, true);
			// le manche, ses frettes et sa tête, du côté de la main
			S.Slab(Box(-.17, -.62, .17, 2.55, .03), 0, 1, .1, .38, .03, Oak, Rosewood);
			for (double Y = -.3; Y < 2.4; Y += .3) S.Slab(Box(-.15, Y - .02, .15, Y + .02, .005), 0, Y, .36, .40, .005, Brass, Brass);
			S.Slab({ { -.2, -.6 }, { -.3, -1.25 }, { 0, -1.38 }, { .3, -1.25 }, { .2, -.6 } }, 0, -.95, .06, .34, .05, Oak, Oak);
			for (const double X : { -1., 1. }) for (const double Y : { -.78, -1.08 }) S.Rod({ { X * .26, Y, .055 }, { X * .42, Y, .075 } }, .2, Bone, 6);
			FPoints Hole, Ring;
			for (int I = 0; I < 24; ++I) { const double G = 2 * RealPi * I / 24; Hole.push_back({ .29 * std::cos(G), 2.95 + .29 * std::sin(G) }); Ring.push_back({ .37 * std::cos(G), 2.95 + .37 * std::sin(G) }); }
			S.Slab(Ring, 0, 2.95, .30, .335, .01, Bone, Bone, true);
			S.Slab(Hole, 0, 2.95, .31, .35, .01, Night, Night, true);
			S.Slab(Box(-.4, 3.72, .4, 3.86, .04), 0, 3.79, .3, .42, .03, Rosewood, Rosewood);
			for (int I = -1; I <= 1; ++I) S.Rod({ { I * .09, -.62, .014 }, { I * .1, 3.78, .014 } }, .435, Bone, 5);
			break;
		}
		case Epee:
			S.Rod({ { 0, -.42, .16 }, { 0, -.36, .2 } }, 0, Brass);
			S.Rod({ { 0, -.3, .13 }, { 0, .8, .13 } }, 0, Oak);
			S.Grip(-.2, .6, .165);
			S.Slab({ { -.27, .85 }, { .27, .85 }, { .24, 3.5 }, { 0, 4.05 }, { -.24, 3.5 } }, 0, 2, -.1, .1, .07, Bright, Bright);
			S.Slab(Box(-.055, 1, .055, 3.2, .02), 0, 2, -.13, .13, .02, Steel, Steel);
			S.Rod({ { -.66, .95, .1 }, { -.35, .84, .12 }, { .35, .84, .12 }, { .66, .95, .1 } }, 0, Brass, 8);
			break;
		case Lance:
			S.Rod({ { 0, -.5, .13 }, { 0, 1, .135 }, { 0, 4.2, .12 } }, 0, Oak);
			S.Grip(-.2, .55, .16);
			S.Rod({ { 0, 3.85, .19 }, { 0, 4.2, .16 } }, 0, Brass, 8);
			S.Slab({ { -.12, 4.15 }, { .12, 4.15 }, { .36, 4.5 }, { 0, 5.4 }, { -.36, 4.5 } }, 0, 4.6, -.12, .12, .08, Bright, Bright);
			break;
		default: break;
		}
		return S.M;
	}
}
