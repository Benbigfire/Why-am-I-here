// Les traits dessinés au pinceau sur le tapis, sans Unreal : de la main au morceau de pâte, l'arme prise par le bon bout, les dessins qui servent
// de modèles à la reconnaissance, et les cordes que l'arme reçoit toute seule. Voir ArcTableCore.h.
#include "ArcTableCore.h"

#include <algorithm>
#include <cmath>
#include <functional>

namespace ArcTable
{
	namespace
	{
		constexpr double DrawPi = 3.14159265358979323846;
		using FDot = std::array<double, 2>;
		double Far(const FDot& A, const FDot& B) { return std::hypot(B[0] - A[0], B[1] - A[1]); }

		/** Surface signée du contour refermé. */
		double Loop(const FPoints& P)
		{
			double A = 0;
			for (size_t I = 0; I < P.size(); ++I) { const FDot& B = P[(I + 1) % P.size()]; A += P[I][0] * B[1] - B[0] * P[I][1]; }
			return A / 2;
		}

		/** Espace les points, puis adoucit les tremblements de la main. Un angle voulu reste vif. */
		FPoints Smooth(const FPoints& Q)
		{
			constexpr double Pace = .16;
			FPoints P{ Q[0] };
			for (size_t I = 1; I < Q.size(); ++I)
			{
				FDot A = P.back();
				double D = Far(A, Q[I]);
				while (D >= Pace)
				{
					A = { A[0] + (Q[I][0] - A[0]) * Pace / D, A[1] + (Q[I][1] - A[1]) * Pace / D };
					P.push_back(A);
					D = Far(A, Q[I]);
				}
			}
			if (P.size() < 2 || Far(P.back(), Q.back()) > .03) P.push_back(Q.back());
			for (int K = 0; K < 2; ++K)
			{
				const FPoints O = P;
				for (size_t I = 1; I + 1 < P.size(); ++I)
				{
					const FDot &A = O[I - 1], &B = O[I], &C = O[I + 1];
					const double Ux = B[0] - A[0], Uy = B[1] - A[1], Vx = C[0] - B[0], Vy = C[1] - B[1], N = std::hypot(Ux, Uy) * std::hypot(Vx, Vy);
					if ((Ux * Vx + Uy * Vy) / (N > 0 ? N : 1) < .35) continue;
					P[I] = { (A[0] + 2 * B[0] + C[0]) / 4, (A[1] + 2 * B[1] + C[1]) / 4 };
				}
			}
			return P;
		}

		/** Enlève les points inutiles. */
		void Thin(const FPoints& P, size_t A, size_t B, double E, FPoints& Out)
		{
			double M = 0;
			size_t K = 0;
			const double L = Far(P[A], P[B]);
			for (size_t I = A + 1; I < B; ++I)
			{
				const double D = L > 1e-6 ? std::abs((P[B][0] - P[A][0]) * (P[A][1] - P[I][1]) - (P[A][0] - P[I][0]) * (P[B][1] - P[A][1])) / L : Far(P[I], P[A]);
				if (D > M) { M = D; K = I; }
			}
			if (M > E) { Thin(P, A, K, E, Out); Thin(P, K, B, E, Out); }
			else Out.push_back(P[B]);
		}

		FPoints Outline(const FPiece& P)
		{
			FPoints O;
			const FPoints& V = P.Pts;
			const size_t N = V.size();
			const double B = P.B * .98, S = P.bFull && Loop(V) > 0 ? 1 : -1;
			for (size_t I = P.bFull ? 0 : 1; I < N; ++I)
			{
				const FDot &A = V[(I + N - 1) % N], &C = V[I];
				const double L = std::max(Far(A, C), 1e-9), Tx = (C[0] - A[0]) / L, Ty = (C[1] - A[1]) / L;
				const int M = std::max(1, int(std::ceil(L / .3)));
				for (int K = 0; K <= M; ++K)
				{
					const double X = A[0] + Tx * L * K / M, Y = A[1] + Ty * L * K / M, Nx = Ty * S * B, Ny = -Tx * S * B;
					O.push_back({ X + Nx, Y + Ny });
					if (!P.bFull) O.push_back({ X - Nx, Y - Ny });
				}
			}
			if (!P.bFull)
			{
				const auto End = [&O, B](const FDot& U, const FDot& W) { const double L = std::max(Far(U, W), 1e-9); O.push_back({ U[0] + (U[0] - W[0]) / L * B, U[1] + (U[1] - W[1]) / L * B }); };
				End(V[0], V[1]);
				End(V[N - 1], V[N - 2]);
			}
			return O;
		}

		double Dice(uint32_t& S)
		{
			S += 0x6D2B79F5u;
			uint32_t T = (S ^ (S >> 15)) * (1u | S);
			T = (T + (T ^ (T >> 7)) * (61u | T)) ^ T;
			return double(T ^ (T >> 14)) / 4294967296.;
		}
	}

	double PathLength(const FPoints& Q)
	{
		double L = 0;
		for (size_t I = 1; I < Q.size(); ++I) L += Far(Q[I - 1], Q[I]);
		return L;
	}

	bool Closes(const FPoints& Q)
	{
		if (Q.size() < 3) return false;
		const double L = PathLength(Q);
		return L > 1.6 && Far(Q.front(), Q.back()) < std::min(1., L * .22) && std::abs(Loop(Q)) > .22;
	}

	bool Rebuild(FPiece& P)
	{
		if (P.Pts.size() < 2 || P.Pts.size() > MostPoints) return false;
		double X0 = 1e9, X1 = -1e9, Y0 = 1e9, Y1 = -1e9;
		for (const FDot& V : P.Pts)
		{
			if (!std::isfinite(V[0]) || !std::isfinite(V[1]) || std::abs(V[0]) > 15 || std::abs(V[1]) > 15) return false;
			X0 = std::min(X0, V[0]); X1 = std::max(X1, V[0]); Y0 = std::min(Y0, V[1]); Y1 = std::max(Y1, V[1]);
		}
		P.K = Trait;
		P.T = std::min<uint8_t>(P.T, 2);
		const double E = StrokeWide[P.T], L = PathLength(P.Pts), A = std::abs(Loop(P.Pts)), Around = std::max(L + Far(P.Pts.front(), P.Pts.back()), 1e-6);
		P.B = P.bFull ? E * .22 : E / 2;
		P.Flat = P.bFull ? A + Around * P.B : L * E + .785 * E * E;
		P.Round = P.bFull ? std::min(1., 4 * DrawPi * A / (Around * Around)) : 0;
		P.L = std::max(X1 - X0, Y1 - Y0) + 2 * P.B;
		P.W = P.bFull ? std::max(E, 4 * A / Around + 2 * P.B) : E;
		P.Hx = std::max(std::abs(X0), std::abs(X1)) + P.B;
		P.Hy = std::max(std::abs(Y0), std::abs(Y1)) + P.B;
		P.Edge = Outline(P);
		return true;
	}

	FPiece MakeStroke(const FPoints& Q, int Size, int Color, int Full)
	{
		FPiece P;
		P.K = Trait;
		P.T = uint8_t(Clip(Size, 0, 2));
		P.C = uint8_t(Clip(Color, 0, NumClay - 1));
		if (Q.empty()) return P;
		const FPoints S = Q.size() > 1 ? Smooth(Q) : FPoints{ Q[0], { Q[0][0] + .01, Q[0][1] } };
		P.bFull = Full < 0 ? Closes(S) : Full > 0;
		for (double E = P.bFull ? .03 : .025; ; E *= 1.6)
		{
			P.Pts = { S[0] };
			Thin(S, 0, S.size() - 1, E, P.Pts);
			if (P.Pts.size() <= MostPoints) break;
		}
		double X0 = 1e9, X1 = -1e9, Y0 = 1e9, Y1 = -1e9;
		for (const FDot& V : P.Pts) { X0 = std::min(X0, V[0]); X1 = std::max(X1, V[0]); Y0 = std::min(Y0, V[1]); Y1 = std::max(Y1, V[1]); }
		P.X = (X0 + X1) / 2;
		P.Y = (Y0 + Y1) / 2;
		for (FDot& V : P.Pts) { V[0] -= P.X; V[1] -= P.Y; }
		Rebuild(P);
		return P;
	}

	double SdStroke(const FPiece& P, double X, double Y)
	{
		const size_t N = P.Pts.size();
		double M = 1e9;
		bool bIn = false;
		for (size_t I = P.bFull ? 0 : 1; I < N; ++I)
		{
			const FDot &A = P.Pts[(I + N - 1) % N], &B = P.Pts[I];
			const double Vx = B[0] - A[0], Vy = B[1] - A[1], Wx = X - A[0], Wy = Y - A[1];
			const double H = Clip((Wx * Vx + Wy * Vy) / std::max(Vx * Vx + Vy * Vy, 1e-9), 0., 1.), Dx = Wx - Vx * H, Dy = Wy - Vy * H;
			M = std::min(M, Dx * Dx + Dy * Dy);
			if (P.bFull && (A[1] > Y) != (B[1] > Y) && X < Vx * (Y - A[1]) / Vy + A[0]) bIn = !bIn;
		}
		M = std::sqrt(M);
		return (bIn ? -M : M) - P.B;
	}

	FPiece Mirror(const FPiece& P)
	{
		FPiece O = P;
		O.X = -P.X;
		O.R = -P.R;
		for (FDot& V : O.Pts) V[0] = -V[0];
		if (O.K == Trait) Rebuild(O);
		return O;
	}

	bool IsDrawn(const FPieces& Ps)
	{
		return std::any_of(Ps.begin(), Ps.end(), [](const FPiece& P) { return P.K == Trait; });
	}

	FPieces Grip(const FPieces& Ps, int Form)
	{
		if (Ps.empty() || Ps[0].K != Manche || Form == Arc || Form == Bouclier || Form == Poings || !IsDrawn(Ps)) return Ps;
		double M = 0, Y = 0;
		for (size_t I = 1; I < Ps.size(); ++I)
		{
			const FPoints C = Contour(Ps[I]);
			const double A = Balls(Ps[I]);
			double S = 0;
			for (const FDot& V : C) S += V[1];
			Y += A * S / double(std::max<size_t>(C.size(), 1));
			M += A;
		}
		if (M <= 0 || Y / M > Ps[0].Y - Length(Ps[0]) * .22) return Ps;
		FPieces O = Ps;
		for (size_t I = 1; I < O.size(); ++I) { O[I].X = 2 * Ps[0].X - O[I].X; O[I].Y = 2 * Ps[0].Y - O[I].Y; O[I].R += DrawPi; }
		return O;
	}

	// ------------------------------------------------------------------------------------------------
	// Des dessins faits par un programme, comme une main pressée
	// ------------------------------------------------------------------------------------------------

	FPieces Sketch(int F, uint32_t& Seed, double Noise)
	{
		FPieces P;
		const auto R = [&Seed] { return Dice(Seed); };
		const auto U = [&R](double A, double B) { return A + (B - A) * R(); };
		const auto Of = [&R](std::initializer_list<int> L) { return L.begin()[size_t(R() * double(L.size()))]; };
		const auto Line = [&](const FPoints& Q, int T = -1)
		{
			double Wave[2][3][2];
			for (int I = 0; I < 3; ++I) for (auto& W : Wave) { W[I][0] = Noise / (I + 1) * (R() * 2 - 1); W[I][1] = R() * 6.3; }
			const auto Off = [&Wave](int A, double K) { double S = 0; for (int I = 0; I < 3; ++I) S += Wave[A][I][0] * std::sin(Wave[A][I][1] + K * 6.283 * (I + 1)); return S; };
			const double L = std::max(PathLength(Q), 1e-6);
			FPoints O;
			double S = 0;
			for (size_t I = 1; I < Q.size(); ++I)
			{
				const double D = Far(Q[I - 1], Q[I]);
				const int N = std::max(1, int(std::ceil(D / .12)));
				for (int K = I > 1 ? 1 : 0; K <= N; ++K)
				{
					const double A = double(K) / N, At = (S + D * A) / L;
					O.push_back({ Q[I - 1][0] + (Q[I][0] - Q[I - 1][0]) * A + Off(0, At), Q[I - 1][1] + (Q[I][1] - Q[I - 1][1]) * A + Off(1, At) });
				}
				S += D;
			}
			P.push_back(MakeStroke(O, T < 0 ? Of({ 0, 1, 1 }) : T, Grise));
		};
		const auto Ring = [&](double X, double Y, double A, double B)
		{
			FPoints Q;
			const double S = U(0, 6.3);
			for (int I = 0; I <= 22; ++I) { const double G = S + I / 22. * 6.1; Q.push_back({ X + std::cos(G) * A, Y + std::sin(G) * B }); }
			Line(Q);
		};
		const auto Curve = [](int N, const std::function<FDot(double)>& G) { FPoints Q; for (int I = 0; I <= N; ++I) Q.push_back(G(double(I) / N)); return Q; };
		const auto Take = [&P](int T) { P.push_back(Handle(T)); return Length(P[0]) - .5; };
		switch (F)
		{
		case Epee:
		{
			const double H = Take(Of({ 0, 0, 1 })), L = U(1.9, 3.8), W = U(.22, .45);
			if (R() < .7) { const double A = U(.5, .9), B = U(.5, .9); Line({ { -A, H }, { B, H } }); }
			if (R() < .65) Line({ { -W, H }, { -W, H + L * .8 }, { 0, H + L }, { W, H + L * .8 }, { W, H }, { -W * .6, H } });
			else { const double X = U(-.15, .15); Line({ { 0, H - .1 }, { X, H + L } }, Of({ 1, 2, 2 })); }
			break;
		}
		case Marteau:
		{
			const double H = Take(Of({ 1, 1, 2, 0 })), W = U(.8, 1.4), E = U(.3, .65);
			const int C = Of({ 0, 0, 1, 2 });
			if (C == 0) Line({ { -W, H - E }, { -W, H + E }, { W, H + E }, { W, H - E }, { -W, H - E } });
			else if (C == 1) Line({ { -W, H }, { W, H } }, 2);
			else { const double Q = U(.65, 1); Ring(0, H + Q * .5, Q, Q); }
			break;
		}
		case Lance:
		{
			const int T = Of({ 2, 2, 1 });
			double H = Take(T);
			if (T == 1) { const double L = U(1.3, 2.2); Line({ { 0, H - .1 }, { 0, H + L } }, 1); H += L; }
			const double W = U(.25, .5), L = U(.6, 1.2);
			if (R() < .8) Line({ { -W, H }, { 0, H + L }, { W, H }, { -W, H } });
			else Line({ { -W, H - .1 }, { 0, H + L * .6 }, { W, H - .1 } }, 0);
			break;
		}
		case Hache:
		{
			const double H = Take(Of({ 1, 1, 2 })), W = U(.8, 1.5), B = U(.6, 1.1);
			const int C = Of({ 0, 0, 1, 2 });
			if (C == 0)
			{
				FPoints Q{ { .05, H - .3 }, { W, H - .35 + B } };
				for (const FDot& V : Curve(8, [=](double K) { return FDot{ W + .25 * std::sin(K * 3.14), H - .35 + B - 2 * B * K }; })) Q.push_back(V);
				for (const FDot& V : FPoints{ { W, H - .35 - B }, { .05, H - .65 }, { .05, H - .3 } }) Q.push_back(V);
				Line(Q);
			}
			else if (C == 2) Line({ { 0, H - .4 }, { W, H - .4 + B }, { W, H - .4 - B }, { 0, H - .4 } });
			else { const double S = U(1.6, 1.7) * 1.1; Line(Curve(14, [=](double K) { return FDot{ K * S, H + .05 - K * K * 1.1 }; }), Of({ 1, 2 })); }
			break;
		}
		case Arc:
		{
			Take(0);
			const double H = U(1.6, 2.7), D = U(.6, 1.3), M = .15;
			if (R() < .5) Line(Curve(14, [=](double K) { const double A = K * 2 - 1; return FDot{ -D * A * A, M + A * H }; }));
			else for (const int S : { -1, 1 }) Line(Curve(8, [=](double K) { return FDot{ -D * K * K, M + S * (.25 + K * (H - .25)) }; }));
			if (R() < .35) Line({ { -D, M - H }, { -D, M + H } }, 0);
			break;
		}
		case Bouclier:
		{
			Take(0);
			const double A = U(1, 1.7), B = U(1.1, 1.8);
			if (R() < .55) Ring(0, .1, A, B);
			else Line({ { -A, B }, { A, B }, { A, -B * .2 }, { 0, -B - .2 }, { -A, -B * .2 }, { -A, B } });
			break;
		}
		case Arbalete:
		{
			const double H = Take(1), W = U(1, 1.7), D = U(.35, .9);
			if (R() < .7) Line(Curve(14, [=](double K) { const double A = K * 2 - 1; return FDot{ A * W, H + .05 - D * A * A }; }));
			else for (const int S : { -1, 1 }) Line({ { 0, H }, { S * W, H - D } });
			if (R() < .4) Line({ { 0, H - .1 }, { 0, H + .6 } }, 0);
			if (R() < .35) Line({ { -W, H - D }, { 0, H - D - .5 }, { W, H - D } }, 0);
			break;
		}
		case Lancepierre:
		{
			const double H = Take(Of({ 0, 0, 1 })), W = U(.5, .95), L = U(.9, 1.6);
			if (R() < .5) for (const int S : { -1, 1 }) Line({ { 0, H - .1 }, { S * W, H + L } });
			else Line(Curve(14, [=](double K) { const double A = K * 2 - 1; return FDot{ A * W, H + L * std::pow(std::abs(A), 2.2) }; }));
			break;
		}
		case Guitare:
		{
			const double H = Take(Of({ 1, 1, 2 })), A = U(.6, .85), B = U(.95, 1.35);
			const int C = Of({ 0, 0, 1, 2 });
			if (C == 0) Line(Curve(26, [=](double K)
			{
				const double S = K < .5 ? 1 : -1, V = K < .5 ? K * 2 : 2 - K * 2;
				return FDot{ S * (V < .45 ? A * std::sin(V / .45 * 2.3) : B * std::sin(.75 + (V - .45) / .55 * 2.39)), H - .1 + V * (A + B) * 1.75 };
			}));
			else if (C == 1) { Ring(0, H + A * .7, A, A); Ring(0, H + A * 1.4 + B * .8, B, B); }
			else
			{
				const double E = U(.1, .6), G = U(1.5, 1.9), J = U(.1, .6);
				Line({ { -.15, H - .1 }, { -B, H - E }, { -A * .7, H + .9 }, { -B, H + 2 }, { 0, H + G }, { B, H + 2 }, { A * .7, H + .9 }, { B, H - J }, { .15, H - .1 } });
			}
			break;
		}
		case Poings: P.push_back(Hand()); break;
		default: // bâton
		{
			const double H = Take(Of({ 2, 2, 1 })), A = U(.35, .62);
			if (R() < .75) Ring(0, H + A * .6, A, A);
			else Line(Curve(14, [=](double K) { return FDot{ std::sin(K * 5) * A, H + K * 1.1 }; }), 0);
			break;
		}
		}
		return P;
	}

	// ------------------------------------------------------------------------------------------------
	// Les cordes
	// ------------------------------------------------------------------------------------------------

	std::vector<FCord> Cords(int Form, const FPieces& Ps)
	{
		std::vector<FCord> O;
		if (Ps.size() < 2 || IsReal(Ps) || IsMolded(Ps)) return O;
		if (Form == Arc || Form == Arbalete || Form == Lancepierre)
		{
			FPoints V;
			for (size_t I = 1; I < Ps.size(); ++I)
			{
				const FPiece& P = Ps[I];
				const double C = std::cos(P.R), S = std::sin(P.R);
				const auto Add = [&](double X, double Y) { V.push_back({ P.X + C * X - S * Y, P.Y + S * X + C * Y }); };
				if (P.K == Trait && P.bFull) for (const FDot& E : Contour(P)) V.push_back(E);
				else if (P.K == Trait) { Add(P.Pts.front()[0], P.Pts.front()[1]); Add(P.Pts.back()[0], P.Pts.back()[1]); }
				else if (P.K == Boudin || P.K == Croissant) for (const int E : { -1, 1 }) Add(P.K == Croissant ? -Length(P) * .1 : 0, E * Length(P) * .42);
			}
			if (V.size() < 2) return O;
			const size_t Ax = Form == Arc ? 1 : 0;
			const auto [Lo, Hi] = std::minmax_element(V.begin(), V.end(), [Ax](const FDot& X, const FDot& Y) { return X[Ax] < Y[Ax]; });
			const FDot A = *Lo, B = *Hi;
			if (Far(A, B) < .5) return O;
			if (Form == Arc) { O.push_back({ { A[0], A[1], 0 }, { B[0], B[1], 0 }, .032, -1 }); return O; }
			const double H = Ps[0].K == Manche ? Length(Ps[0]) - .5 : 1;
			const std::array<double, 3> M{ 0, Form == Arbalete ? H * .45 : std::min(A[1], B[1]) - .12, Form == Arbalete ? .24 : .34 };
			O.push_back({ { A[0], A[1], .1 }, M, .038, -1 });
			O.push_back({ { B[0], B[1], .1 }, M, .038, -1 });
			if (Form == Lancepierre) O.push_back({ { M[0] - .12, M[1], M[2] }, { M[0] + .12, M[1], M[2] }, .11, 1 });
		}
		else if (Form == Guitare)
		{
			const FPiece* Body = nullptr;
			for (const FPiece& P : Ps) if ((P.K == Boule || P.K == Plaque || P.bFull) && (!Body || Width(P) > Width(*Body))) Body = &P;
			if (!Body) return O;
			const double W = std::min(1.7, Width(*Body)), R4 = std::pow(Body->Round, 4);
			const double Z = Body->K == Boule ? W * .42 + .02 : Body->bFull ? .17 + Width(*Body) * (.05 + .2 * R4) : .27, X = Body->X, Y = Body->Y;
			O.push_back({ { X, Y - .1, Z - .03 }, { X, Y - .1, Z + .02 }, W * .19, 0 });                       // la rosace
			O.push_back({ { X - W * .21, Y + W * .3, Z + .02 }, { X + W * .21, Y + W * .3, Z + .02 }, .05, 1 }); // le chevalet
			for (const int D : { -1, 0, 1 }) O.push_back({ { X + D * W * .09, Y + W * .3, Z + .06 }, { D * .07, -.35, .24 }, .016, -1 });
		}
		return O;
	}

	FMesh Finish(const FWeapon& W, double Step)
	{
		const FPieces Ps = Grip(W.Ps, W.Form);
		FMesh M = Melt(Ps, Step);
		if (M.Pos.empty()) return M;
		constexpr std::array<float, 3> Tints[3] = { { .86f, .78f, .62f }, { .012f, .008f, .010f }, { .40f, .20f, .085f } };
		for (const FCord& C : Cords(W.Form, Ps)) // un petit tube fermé
		{
			const std::array<double, 3> D{ C.B[0] - C.A[0], C.B[1] - C.A[1], C.B[2] - C.A[2] };
			const double L = std::sqrt(D[0] * D[0] + D[1] * D[1] + D[2] * D[2]);
			if (L < 1e-4) continue;
			const std::array<double, 3> T{ D[0] / L, D[1] / L, D[2] / L };
			std::array<double, 3> U = std::abs(T[2]) < .9 ? std::array<double, 3>{ T[1], -T[0], 0 } : std::array<double, 3>{ 0, T[2], -T[1] };
			const double Ul = std::sqrt(U[0] * U[0] + U[1] * U[1] + U[2] * U[2]);
			for (double& V : U) V /= Ul;
			const std::array<double, 3> V{ T[1] * U[2] - T[2] * U[1], T[2] * U[0] - T[0] * U[2], T[0] * U[1] - T[1] * U[0] };
			const uint32_t N = C.R > .1 ? 14 : 5, From = uint32_t(M.Pos.size());
			const auto Dot = [&M, &Tints, &C](const std::array<double, 3>& P, const std::array<double, 3>& Q)
			{
				M.Pos.push_back({ float(P[0]), float(P[1]), float(P[2]) });
				M.Nor.push_back({ float(Q[0]), float(Q[1]), float(Q[2]) });
				M.Col.push_back(Tints[size_t(C.Tint + 1)]);
			};
			for (uint32_t K = 0; K < N; ++K)
			{
				const double A = 2 * DrawPi * K / N, Co = std::cos(A), S = std::sin(A);
				const std::array<double, 3> Q{ U[0] * Co + V[0] * S, U[1] * Co + V[1] * S, U[2] * Co + V[2] * S };
				Dot({ C.A[0] + Q[0] * C.R, C.A[1] + Q[1] * C.R, C.A[2] + Q[2] * C.R }, Q);
				Dot({ C.B[0] + Q[0] * C.R, C.B[1] + Q[1] * C.R, C.B[2] + Q[2] * C.R }, Q);
			}
			Dot(C.A, { -T[0], -T[1], -T[2] });
			Dot(C.B, T);
			for (uint32_t K = 0; K < N; ++K)
			{
				const uint32_t A = From + 2 * K, B = From + 2 * ((K + 1) % N), Ea = From + 2 * N, Eb = Ea + 1;
				for (const uint32_t I : { A, B, A + 1, B, B + 1, A + 1, Ea, B, A, Eb, A + 1, B + 1 }) M.Tri.push_back(I);
			}
		}
		return M;
	}
}
