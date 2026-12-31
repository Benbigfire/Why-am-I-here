// Les mouvements du sage caché : sa boucane, sa langue molle, sa bave, et le moment où il décolle du sol. Sans Unreal : tout dépend seulement du temps,
// en boucle de 8 secondes, sans à-coup au raccord. Mètres, repère du modèle sage_plant : Y négatif = devant lui, Z vers le haut.
// Contrôle et film : Outils/ApercuSage (LISEZMOI.md). Les réglages à changer sont dans FReglages.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace ArcSage
{
	constexpr float Tau = 6.2831853f, Loop = 8.f;
	struct FReglages
	{
		float Vol = .42f;       // hauteur du décollage
		float Langue = 1.f;     // mollesse de la langue
		float Boucane = 1.f;    // grosseur de la boucane
		float Couleur = 1.f;    // 0 : boucane blanche ; 1 : pastels quand il décolle
		float Bave = 1.f;       // 0 : pas de bave
		bool bFixe = false;     // le jeu : toujours les mêmes faces dans le même ordre (ce qui ne se voit pas a une grosseur nulle), pour ne changer que les points
	};
	struct FV { float X = 0, Y = 0, Z = 0; };
	inline FV operator+(FV A, FV B) { return { A.X + B.X, A.Y + B.Y, A.Z + B.Z }; }
	inline FV operator-(FV A, FV B) { return { A.X - B.X, A.Y - B.Y, A.Z - B.Z }; }
	inline FV operator*(FV A, float K) { return { A.X * K, A.Y * K, A.Z * K }; }
	inline float Dot(FV A, FV B) { return A.X * B.X + A.Y * B.Y + A.Z * B.Z; }
	inline FV Cross(FV A, FV B) { return { A.Y * B.Z - A.Z * B.Y, A.Z * B.X - A.X * B.Z, A.X * B.Y - A.Y * B.X }; }
	inline FV Unit(FV A) { const float L = std::sqrt(Dot(A, A)); return L > 1e-6f ? A * (1 / L) : FV{ 0, 0, 1 }; }
	inline FV Turn(FV P, FV Axis, float A) { const float C = std::cos(A), S = std::sin(A); return P * C + Cross(Axis, P) * S + Axis * (Dot(Axis, P) * (1 - C)); }
	inline float Phase(float T) { const float P = T / Loop; return P - std::floor(P); }
	inline float Step(float A, float B, float X) { X = std::clamp((X - A) / (B - A), 0.f, 1.f); return X * X * X * (X * (X * 6 - 15) + 10); }
	inline float Bump(float A, float M, float B, float X) { return X < M ? Step(A, M, X) : 1 - Step(M, B, X); }
	/** Une onde de N tours par boucle : c'est ce qui rend le raccord invisible. */
	inline float Wave(float T, int N, float Shift = 0) { return std::sin(Tau * N * T / Loop + Shift); }

	inline float Inhale(float T) { return Bump(.06f, .22f, .31f, Phase(T)); }
	inline float Exhale(float T) { return Bump(.28f, .36f, .56f, Phase(T)); }
	inline float Lift(float T) { const float P = Phase(T); return Step(.36f, .55f, P) - Step(.80f, .945f, P); }
	/** Il se ramasse avant de décoller, s'écrase en retombant, puis rebondit un peu. */
	inline float Squash(float T) { const float P = Phase(T); return .8f * Bump(.30f, .365f, .42f, P) + Bump(.925f, .955f, .995f, P) - .55f * Bump(.40f, .46f, .54f, P); }

	/** Angles en degrés, à poser sur les morceaux du modèle. */
	struct FPose { float Height, Wide, Tall, BodyX, BodyY, BodyZ, HeadX, HeadY, HeadZ, ArmL, ArmR, ArmX, Leaf[3][2], Ember; int Face; };
	inline FPose Pose(float T, const FReglages& R = {})
	{
		const float P = Phase(T), L = Lift(T), Q = Squash(T), I = Inhale(T);
		FPose O{};
		O.Height = R.Vol * L + .035f * L * Wave(T, 4);
		O.Tall = 1 - .13f * Q + .035f * I + .012f * Wave(T, 3); O.Wide = 1 / std::sqrt(O.Tall);
		O.BodyX = -3 * I + 5 * Exhale(T) - 7 * L + 1.5f * Wave(T, 2, .6f); O.BodyY = 3.5f * Wave(T, 2) + 2 * L * Wave(T, 3, 1); O.BodyZ = 10 * L * Wave(T, 1, 2.2f) + 3 * Wave(T, 1);
		// la tête suit le corps avec un temps de retard, les feuilles suivent la tête
		auto HeadX = [](float U) { return -9 * Inhale(U) + 8 * Exhale(U) - 9 * Lift(U) + 2.5f * Wave(U, 3, .4f) + 7 * Squash(U); };
		auto HeadY = [](float U) { return 6.5f * Wave(U, 2) + 2 * Wave(U, 3, 1.3f); };
		O.HeadX = HeadX(T - .16f); O.HeadY = HeadY(T - .22f); O.HeadZ = 6 * Wave(T, 1, .8f);
		for (int i = 0; i < 3; ++i)
		{
			const float U = T - .42f - .10f * i, V = T - .20f;
			const int S = i == 0 ? 0 : i == 1 ? 1 : -1; // haut, à droite de l'image, à gauche
			O.Leaf[i][0] = .9f * (HeadX(U) - HeadX(V)) + 3.5f * Wave(T, 4, -1.1f * i) - 5 * Lift(U) + 10 * Squash(T - .12f);
			O.Leaf[i][1] = 1.1f * (HeadY(U) - HeadY(V)) + 2.2f * Wave(T, 5, 1.7f * i) - S * (13 * Lift(U) - 10 * Squash(T - .10f) + 3 * Inhale(U));
		}
		O.ArmL = 34 * Lift(T - .15f) + 6 * Wave(T, 3); O.ArmR = 12 * Lift(T - .22f) + 3 * Wave(T, 2, .5f); O.ArmX = -8 * Lift(T - .1f);
		O.Ember = .35f + .65f * I + .06f * Wave(T, 11);
		O.Face = (P > .395f && P < .895f) || (P > .125f && P < .142f) ? 1 : 0; // 1 : les yeux fermés
		return O;
	}

	/** N : vers le dehors. F : par quatre, dans le sens où (B - A) x (C - A) va dehors, si Way est juste : le signe de (U x V) . direction du tube. */
	struct FMesh { std::vector<FV> P, N; std::vector<float> C; std::vector<int> F; int Side = 0, Way = 1; };
	/** Des anneaux de N points, reliés ; un anneau de rayon nul coupe le tube. */
	inline void Ring(FMesh& M, FV At, FV U, FV V, int N, FV Color, float Glow, float Dent = 0)
	{
		const int Base = int(M.P.size());
		for (int j = 0; j < N; ++j)
		{
			const float A = Tau * j / N, C = std::cos(A), S = std::sin(A);
			M.P.push_back(At + U * C + V * (S * (1 - .25f * std::fabs(C * C * C) * (Dent != 0)) - (S > 0 ? Dent * std::exp(-6.8f * C * C) : 0)));
			const float Lu = std::max(Dot(U, U), 1e-10f), Lv = std::max(Dot(V, V), 1e-10f);
			M.N.push_back(Unit(U * (C / Lu) + V * (S / Lv)));
			M.C.insert(M.C.end(), { Color.X, Color.Y, Color.Z, Glow });
		}
		if (M.Side && Base >= N) for (int j = 0; j < N; ++j) { const int A = Base - N + j, B = Base - N + (j + 1) % N; if (M.Way > 0) M.F.insert(M.F.end(), { A, B, B + N, A + N }); else M.F.insert(M.F.end(), { A, A + N, B + N, B }); }
		M.Side = 1;
	}
	inline FV Hue(float H) { return { .5f + .5f * std::cos(Tau * H), .5f + .5f * std::cos(Tau * (H - .333f)), .5f + .5f * std::cos(Tau * (H - .667f)) }; }
	inline FV Tint(float H, float K) { const FV A{ .82f, .77f, .68f }, B = Hue(H) * .62f + FV{ .30f, .28f, .34f }; return A * (1 - K) + B * K; }

	constexpr int Joints = 14;
	/** L'axe de la langue, depuis sa racine (pivot du morceau « langue »). Une vague la parcourt ; en vol, elle flotte vers le haut. */
	inline void TongueSpine(float T, FV (&Out)[Joints], FV (&Side)[Joints], const FReglages& R = {})
	{
		// la forme au repos : (Y, Z) mesurés sur le modèle
		static const float Rest[6][2] = { { 0, 0 }, { -.171f, .053f }, { -.276f, .031f }, { -.325f, -.064f }, { -.341f, -.173f }, { -.350f, -.262f } };
		float Len[6] = {}; for (int i = 1; i < 6; ++i) Len[i] = Len[i - 1] + std::hypot(Rest[i][0] - Rest[i - 1][0], Rest[i][1] - Rest[i - 1][1]);
		auto On = [&](float S) { int i = 1; while (i < 5 && Len[i] < S) ++i; const float K = (S - Len[i - 1]) / (Len[i] - Len[i - 1]); return FV{ 0, Rest[i - 1][0] + (Rest[i][0] - Rest[i - 1][0]) * K, Rest[i - 1][1] + (Rest[i][1] - Rest[i - 1][1]) * K }; };
		const float All = Len[5] * (1 + .05f * Wave(T, 3, .5f) + .10f * Lift(T - .3f)), D = All / (Joints - 1);
		Out[0] = {}; FV Lat{ 1, 0, 0 }; float Pitch = 0, Sway = 0;
		for (int i = 0; i < Joints; ++i)
		{
			const float S = float(i) / (Joints - 1), Free = Step(.22f, .75f, S), U = T - .75f * S; // la pointe a trois quarts de seconde de retard
			Side[i] = Lat; if (i == Joints - 1) break;
			Pitch += R.Langue * Free * (5.2f * Wave(U, 4) + 2.2f * Wave(U, 7, 1) + 13.5f * Lift(U) + 11 * Squash(U + .3f) - 2.5f) * .0174533f;
			Sway += R.Langue * Free * (5.5f * Wave(U, 2, .3f) + 3.2f * Wave(U, 5) + 1.8f) * .0174533f;
			FV Dir = Unit(On(std::min(Len[5], Len[5] * (S + 1.f / (Joints - 1)))) - On(Len[5] * S));
			Dir = Turn(Dir, { 1, 0, 0 }, -Pitch); // vers l'avant et vers le haut
			const FV Ahead{ 0, 1, 0 }; Dir = Turn(Dir, Ahead, Sway); Lat = Turn({ 1, 0, 0 }, Ahead, Sway);
			Out[i + 1] = Out[i] + Dir * D;
		}
	}
	inline FMesh Tongue(float T, const FReglages& R = {})
	{
		FV P[Joints], L[Joints]; TongueSpine(T, P, L, R);
		constexpr int Rows = 34, N = 24; FMesh M; M.Way = -1;
		for (int i = 0; i < Rows; ++i)
		{
			const float S = float(i) / (Rows - 1), X = S * (Joints - 1); const int k = std::min(int(X), Joints - 2); const float F = X - k;
			auto G = [&](const FV* A) { const FV P0 = A[std::max(k - 1, 0)], P1 = A[k], P2 = A[k + 1], P3 = A[std::min(k + 2, Joints - 1)]; return (P1 * 2 + (P2 - P0) * F + (P0 * 2 - P1 * 5 + P2 * 4 - P3) * (F * F) + (P1 * 3 - P0 - P2 * 3 + P3) * (F * F * F)) * .5f; };
			const FV Dir = Unit((P[k + 1] - P[k]) * (1 - F) + (P[std::min(k + 2, Joints - 1)] - P[std::min(k + 1, Joints - 2)]) * F);
			FV Lat = G(L); Lat = Unit(Lat - Dir * Dot(Lat, Dir)); const FV Up = Cross(Dir, Lat) * -1.f;
			const float End = std::sqrt(std::max(.0006f, 1 - std::pow(std::max(0.f, (S - .74f) / .26f), 2.f)));
			const float Pulse = 1 + .05f * Wave(T - .75f * S, 4, 1.2f), Wide = .134f * (.88f + .17f * std::sin(3.14159f * std::min(1.f, S * 1.15f))) * End * Pulse, Thick = .036f * (.35f + .65f * End) / Pulse;
			Ring(M, G(P), Lat * Wide, Up * Thick, N, { .68f, .075f, .07f }, 0.f, .013f * std::pow(1 - S, .6f) * End);
		}
		return M;
	}
	inline FV TongueTip(float T, const FReglages& R = {}) { FV P[Joints], L[Joints]; TongueSpine(T, P, L, R); return P[Joints - 1]; }

	/** Le filet de boucane du joint. Tip(U) rend l'endroit du monde où était la braise à l'instant U : c'est ce qui le fait traîner derrière lui quand il bouge. */
	template <class FTip> FMesh Smoke(float T, FTip Tip, const FReglages& R = {})
	{
		FMesh M; const float Life = 4.4f; constexpr int Rows = 140, N = 14;
		std::vector<FV> P(Rows); std::vector<float> W(Rows);
		for (int i = 0; i < Rows; ++i)
		{
			const float A = Life * i / (Rows - 1), U = T - A, G = A / Life; // l'âge, l'instant où ce bout est sorti
			const float Amp = .055f * std::pow(A, 1.35f);
			P[i] = Tip(U) + FV{ Amp * (Wave(U, 4, 1.5f * A) + .5f * Wave(U, 7, -.8f * A)), Amp * .8f * Wave(U, 4, 1.5f * A + 1.57f), .30f * A + .030f * A * A };
			// des boules qui roulent le long du filet, de plus en plus détachées ; la racine carrée arrondit leurs bouts
			const float Roll = .5f + .5f * Wave(U, 17, 1.1f * std::sin(Tau * 3 * U / Loop)), Cut = .30f + .85f * Step(.35f, 1.f, G), End = std::max(0.f, (G - .6f) / .4f);
			W[i] = R.Boucane * (.016f + .075f * G) * (.75f + .5f * Inhale(U + .3f)) * std::sqrt(std::max(0.f, (1 - End * End) * (1 - Cut * (1 - Roll)))) * std::min(1.f, .35f + A * 6);
			if (W[i] < .004f) W[i] = 0;
		}
		FV Lat{ 1, 0, 0 };
		for (int i = 0; i < Rows; ++i)
		{
			const FV Dir = Unit(P[std::min(i + 1, Rows - 1)] - P[std::max(i - 1, 0)]); Lat = Unit(Lat - Dir * Dot(Lat, Dir));
			const bool bNear = W[i] > 0 || (i && W[i - 1] > 0) || (i + 1 < Rows && W[i + 1] > 0);
			if (!bNear && !R.bFixe) { M.Side = 0; continue; }
			const float U = T - Life * i / (Rows - 1), Big = bNear ? std::max(W[i], .0004f) : 0.f;
			Ring(M, P[i], Lat * Big, Cross(Dir, Lat) * Big, N, Tint(U / Loop * 3, R.Couleur * .9f * Lift(U + .5f)), .034f);
		}
		return M;
	}
	/** Trois ronds de boucane soufflés du coin de la bouche ; ils grandissent, tournent et s'effacent. Tip(U) : la bouche. */
	template <class FTip> FMesh Rings(float T, FTip Tip, const FReglages& R = {})
	{
		FMesh M; M.Way = -1;
		for (int k = 0; k < 3; ++k)
		{
			const float Born = .325f + .080f * k, Life = 3.4f, Since = (Phase(T) - Born) * Loop; const bool bLives = Since > 0 && Since < Life; if (!bLives && !R.bFixe) continue;
			const float A = bLives ? Since : .01f, G = A / Life;
			const float Go = 1 - std::exp(-1.15f * A), Big = .035f + (.20f + .02f * k) * std::pow(G, .70f), W = (bLives ? R.Boucane : 0.f) * (.018f + .040f * std::sqrt(G)) * std::sqrt(1 - std::pow(G, 5.f)) * Step(0, .12f, A);
			const FV At = Tip(T - A) + FV{ -(.98f - .10f * k) * Go, -.40f * Go, .17f * A + .13f * A * A + .03f * std::sin(2 * A + k) };
			const FV Axis = Unit({ -.75f + .35f * G, -.62f, .12f + .3f * std::sin(1.3f * A + k) }), U = Unit(Cross(Axis, { 0, 0, 1 })), V = Cross(Axis, U);
			M.Side = 0; constexpr int Rows = 40, N = 12;
			for (int i = 0; i <= Rows; ++i)
			{
				const float B = Tau * i / Rows, Rad = Big * (1 + .09f * G * std::sin(3 * B + 2 * A + k) + .05f * G * std::sin(5 * B - 3 * A));
				const FV Out = U * std::cos(B) + V * std::sin(B); const float Fat = W * (1 + .28f * std::sin(4 * B - 3 * A + k));
				Ring(M, At + Out * Rad + Axis * (.05f * G * std::sin(2 * B + 2.5f * A)), Out * Fat, Axis * Fat, N, Tint(float(i) / Rows + .25f * k + .1f * A, R.Couleur * (.25f + .75f * Step(0, 1.6f, A))), .034f);
			}
		}
		return M;
	}
	/** L'anneau de boucane qui tourne autour de lui pendant qu'il flotte. */
	inline FMesh Halo(float T, const FReglages& R = {})
	{
		FMesh M; M.Way = -1; const float K = Step(.44f, .60f, Phase(T)) * (1 - Step(.76f, .90f, Phase(T))); if (K < .01f && !R.bFixe) return M;
		constexpr int Rows = 120, N = 12; const float Big = .62f + .42f * Step(.44f, .85f, Phase(T));
		for (int i = 0; i <= Rows; ++i)
		{
			const float A = Tau * i / Rows, S = Tau * T / Loop, Rad = Big * (1 + .05f * std::sin(5 * A - 6 * S) + .03f * std::sin(3 * A + 4 * S));
			const FV Out{ std::cos(A), std::sin(A), 0 }, At = Out * Rad + FV{ 0, 0, .10f * std::sin(2 * A - 5 * S) + .05f * std::sin(5 * A + 3 * S) - .16f * std::sin(A) };
			const float W = R.Boucane * K * .052f * (1 + .42f * std::sin(11 * A - 9 * S) + .2f * std::sin(7 * A + 5 * S));
			Ring(M, At, Out * W, { 0, 0, W }, N, Tint(float(i) / Rows * 2 + T / Loop * 2, R.Couleur), .036f);
		}
		return M;
	}
	/** La bave, en coordonnées du monde. Une goutte s'étire et tombe ; en vol, une autre se détache et flotte avec lui, puis retombe.
	 *  Tip(U) : la pointe de la langue ; Ground : le sol. */
	template <class FTip> FMesh Drool(float T, FTip Tip, float Ground, const FReglages& R = {})
	{
		FMesh M; if (R.Bave <= 0) return M;
		const FV C{ .55f, .76f, .80f }; constexpr int N = 12; const float P = Phase(T);
		auto Drop = [&](FV At, float Rad, float Long) { M.Side = 0; M.Way = 1; for (int i = 0; i <= 10; ++i) { const float A = 3.14159f * i / 10, W = Rad * std::sin(A) * (Long > 1 ? 1 - .45f * (1 - i / 10.f) * (Long - 1) : 1.f) / std::sqrt(Long) + .0003f; Ring(M, At + FV{ 0, 0, Rad * Long * -std::cos(A) }, { W, 0, 0 }, { 0, W, 0 }, N, C, .02f); } };
		auto Thread = [&](FV From, float Down, float Neck, float Bulb) // un fil qui pend, plus fin au milieu, une goutte au bout
		{
			M.Side = 0; M.Way = -1;
			for (int i = 0; i <= 22; ++i)
			{
				const float S = i / 22.f, Z = S * (Down + Bulb), B = (Z - Down) / Bulb, Ball = std::fabs(B) < 1 ? Bulb * std::sqrt(1 - B * B) : 0;
				const float W = std::max(Ball, Neck * (1 + 1.6f * std::exp(-9 * S)) * (S < .97f)) + .0003f;
				Ring(M, From + FV{ .02f * Down * Wave(T, 5, 3 * S), 0, .012f - Z }, { W, 0, 0 }, { 0, W, 0 }, N, C, .02f);
			}
		};
		const float Bulb = .042f * R.Bave;
		// 1. elle s'étire de .02 à .235, casse, tombe
		const float A = (P - .02f) / .215f;
		if (A > 0 && A < 1) Thread(Tip(T), .02f + .26f * A * A * A + .05f * A, .024f * (1 - .62f * A), Bulb * std::sqrt(std::min(1.f, A * 1.6f + .1f)));
		else if (A >= 1 && A < 3)
		{
			const float D = (P - .235f) * Loop, T0 = T - D; const FV F = Tip(T0) + FV{ 0, 0, -.32f }; const float Z = F.Z - 3.2f * D * D;
			if (Z > Ground + Bulb) Drop({ F.X, F.Y, Z }, Bulb, 1 + std::min(.5f, D));
			else { const float Hit = std::sqrt((F.Z - Ground - Bulb) / 3.2f), S = (D - Hit) / .9f; if (S < 1) { M.Side = 0; M.Way = -1; const float W = Bulb * (1.5f + 2.6f * std::sqrt(S)), H = .012f * (1 - S); for (int i = 0; i <= 4; ++i) { const float K = i / 4.f; Ring(M, { F.X, F.Y, Ground + H * std::sqrt(1 - K * K * .98f) }, { W * K + .0003f, 0, 0 }, { 0, W * K + .0003f, 0 }, N, C, .02f); } } }
			if (D < .35f) Thread(Tip(T), .10f * (1 - D / .35f), .006f, .010f);
		}
		// 2. celle qui oublie de tomber
		const float G = (P - .47f) / .10f;
		if (G > 0 && G < 1) Thread(Tip(T), .015f + .07f * G, .020f * (1 - .6f * G), Bulb * 1.15f * std::sqrt(G));
		else if (G >= 1 && P < .97f)
		{
			const float T0 = T - (P - .57f) * Loop; const FV F = Tip(T0) + FV{ 0, 0, -.09f }; const float D = (P - .57f) * Loop, Fall = std::max(0.f, D - 2.15f), E = 1 - std::exp(-1.1f * D);
			const FV At = F + FV{ -.50f * E + .07f * std::sin(2.1f * D), -.14f * E, .34f * E + .05f * std::sin(2.4f * D) - 3.4f * Fall * Fall };
			if (At.Z > Ground + Bulb) Drop(At, Bulb * 1.15f, 1 + .22f * std::sin(7 * D) * std::exp(-.5f * D) + std::min(.4f, Fall));
		}
		return M;
	}

	// ----- Le squelette : où est chaque morceau à l'instant T. Pivots de sage_plant.glb, chacun par rapport à son parent -----
	struct FOs { FV Tete{ 0, .0225f, .94481f }, Langue{ 0, -.21391f, .11561f }, Joint{ .22642f, -.31971f, .22508f }, Fumee{ .25079f, -.33695f, .20309f }; };
	/** Un point de la tête, dans le repère de l'habitant (sous ses pieds). */
	inline FV FromHead(float T, FV V, const FOs& O = {}, const FReglages& R = {})
	{
		constexpr float D = .0174533f; const FPose P = Pose(T, R);
		V = O.Tete + Turn(Turn(Turn(V, { 1, 0, 0 }, P.HeadX * D), { 0, 1, 0 }, P.HeadY * D), { 0, 0, 1 }, P.HeadZ * D);
		V = { V.X * P.Wide, V.Y * P.Wide, V.Z * P.Tall };
		V = Turn(Turn(Turn(V, { 1, 0, 0 }, P.BodyX * D), { 0, 1, 0 }, P.BodyY * D), { 0, 0, 1 }, P.BodyZ * D);
		return V + FV{ 0, 0, P.Height };
	}
	enum class EPoint { Braise, Bouche, Pointe };
	inline FV Place(float T, EPoint K, const FOs& O = {}, const FReglages& R = {})
	{
		return FromHead(T, K == EPoint::Braise ? O.Joint + O.Fumee : O.Langue + (K == EPoint::Bouche ? FV{ -.17f, -.10f, .035f } : TongueTip(T, R)), O, R);
	}
	/** Les morceaux, tous dans le repère de l'habitant, sauf la langue (celui de son pivot). */
	enum class EForme { Langue, Boucane, Ronds, Anneau, Bave, Count };
	inline FMesh Forme(float T, EForme K, const FOs& O = {}, const FReglages& R = {})
	{
		const auto Tip = [&](EPoint At) { return [&O, &R, At](float U) { return Place(U, At, O, R); }; };
		if (K == EForme::Langue) return Tongue(T, R);
		if (K == EForme::Boucane) return Smoke(T, Tip(EPoint::Braise), R);
		if (K == EForme::Ronds) return Rings(T, Tip(EPoint::Bouche), R);
		if (K == EForme::Bave) return Drool(T, Tip(EPoint::Pointe), 0.f, R);
		FMesh M = Halo(T, R); const FV Up{ 0, 0, Pose(T, R).Height + .72f };
		const auto Tilt = [](FV V) { return Turn(Turn(V, { 0, 1, 0 }, -.12217f), { 1, 0, 0 }, .15708f); };
		for (FV& P : M.P) P = Tilt(P) + Up;
		for (FV& V : M.N) V = Tilt(V);
		return M;
	}
}
