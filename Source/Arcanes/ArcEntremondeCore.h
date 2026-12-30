// L'entremonde : le passage entre la tour et le désert. Déroulement, caméras, vagues et boules de pâte.
// Sans Unreal : vérifié et dessiné par Outils/ApercuEntremonde. Repère du jeu : cm, +X vers le haut de l'écran, +Y à droite, sol du plateau à Z = 0.
// Pour changer la durée d'un moment : Length. Pour changer une caméra : View. Pour changer un texte : Words, dans ArcEntremonde.cpp.
#pragma once

#include <algorithm>
#include <cmath>

namespace ArcEntremonde
{
	constexpr float Pi = 3.14159265f;

	/** Les moments, dans l'ordre. Walk, Gather et Table se jouent ; les autres se regardent et se passent. */
	enum class EStep { Aspire, Waves, Wake, Walk, Sleep, Dream, Rise, Gather, Table, Lift, Fall, Done };
	inline const char* Name(EStep S)
	{
		static const char* const N[] = { "aspire", "vagues", "reveil", "marche", "sommeil", "reve", "lever", "recolte", "table", "emporte", "chute", "fini" };
		return N[int(S)];
	}
	inline bool Playable(EStep S) { return S == EStep::Walk || S == EStep::Gather || S == EStep::Table; }
	/** Dans l'entremonde lui-même ; avant, on est encore dans la tour, après, déjà dans le désert. */
	inline bool Inside(EStep S) { return S > EStep::Aspire && S < EStep::Fall; }

	// ------------------------------------------------------------------ la musique (Art/musique/source/entremonde.py)
	/** Le morceau de chaque moment, MUS_entre_<nom>. Spirale, nuit et page bouclent et se fondent n'importe quand ; « couleurs » ne boucle pas. */
	enum class EMusic { Spiral, Night, Page, Colors };
	inline EMusic Music(EStep S) { return S <= EStep::Waves ? EMusic::Spiral : S <= EStep::Rise ? EMusic::Night : S <= EStep::Table ? EMusic::Page : EMusic::Colors; }
	constexpr float MusicFirstColor = 4;	// dans « couleurs », en secondes : la première couleur (puis une toutes les 1,5 s)
	constexpr float MusicBoom = 16;		// le boum doux, quand il se pose dans le désert
	constexpr float LandAt = 1.45f;		// dans la chute : il touche le sol

	/** Durée en secondes ; 0 : le moment finit quand le joueur a fait ce qu'il faut. */
	inline float Length(EStep S)
	{
		static const float L[] = { 6.f, 11.f, 4.f, 12.f, 3.f, 17.f, 2.6f, 0.f, 0.f, 6.f, 2.4f, 0.f };
		return L[int(S)];
	}
	/** Où en est « couleurs » à ce moment, pour que le boum tombe pile quand il se pose, quelles que soient les durées. */
	inline float MusicAt(EStep S, float T) { return std::max(0.f, MusicBoom - LandAt + T - (S == EStep::Fall ? 0.f : Length(EStep::Lift))); }
	constexpr float WalkEnough = 900;	// distance parcourue, en cm, qui suffit à finir la première promenade
	constexpr int PickCount = 5;		// boules à ramasser : autant que la table en accepte
	constexpr float PickReach = 95;
	constexpr float IslandR = 560;		// plateau où l'on marche

	// ------------------------------------------------------------------ petits outils
	struct FVec { float X = 0, Y = 0, Z = 0; };
	inline FVec operator+(FVec A, FVec B) { return { A.X + B.X, A.Y + B.Y, A.Z + B.Z }; }
	inline FVec operator*(FVec A, float K) { return { A.X * K, A.Y * K, A.Z * K }; }
	inline float Mix(float A, float B, float K) { return A + (B - A) * K; }
	inline FVec Mix(FVec A, FVec B, float K) { return { Mix(A.X, B.X, K), Mix(A.Y, B.Y, K), Mix(A.Z, B.Z, K) }; }
	inline float Sat(float X) { return std::clamp(X, 0.f, 1.f); }
	inline float Smooth(float A, float B, float X) { const float T = Sat((X - A) / (B - A)); return T * T * (3 - 2 * T); }
	/** Hasard fixe entre 0 et 1. */
	inline float Rnd(int N) { const float S = std::sin(N * 127.1f + 311.7f) * 43758.547f; return S - std::floor(S); }

	// ------------------------------------------------------------------ couleurs
	struct FRgb { unsigned char R, G, B; };
	inline FRgb WaveColor(int I)
	{
		static const FRgb C[] = { {232,72,138}, {34,169,184}, {239,189,46}, {122,79,192}, {232,98,42}, {243,227,195}, {63,127,208}, {77,184,106} };
		return C[((I % 8) + 8) % 8];
	}
	/** Couleurs du sac de pâte (ArcPateCore) : grise, orange, bleue, jaune. */
	inline FRgb ClayColor(int I)
	{
		static const FRgb C[] = { {185,177,166}, {232,98,42}, {63,127,208}, {239,189,46} };
		return C[((I % 4) + 4) % 4];
	}

	// ------------------------------------------------------------------ les vagues
	constexpr int Rows = 42;
	constexpr float RowGap = 330, RowBack = -4200, RowSpan = Rows * RowGap;
	constexpr float WavePeriod = 1200;	// longueur du morceau « entre_vague », qui se répète
	constexpr int WavePieces = 16;
	/** Vitesse du défilement, en cm/s : très vite pendant le voyage, à peine ensuite. */
	inline float FlowSpeed(EStep S, float T)
	{
		switch (S)
		{
		case EStep::Waves: return Mix(2900, 5200, Smooth(0, 5, T)) * (1 - 0.93f * Smooth(8.6f, 11, T));
		case EStep::Lift:  return Mix(150, 2600, Smooth(1, 5, T));
		case EStep::Dream: return 70;
		default: return 150;
		}
	}
	/** Lumière sur les vagues : la nuit tombe pendant le rêve, pour ne voir que la pâte. */
	inline float Light(EStep S, float T)
	{
		if (S == EStep::Sleep) return 1 - 0.8f * Smooth(0.6f, 2.8f, T);
		if (S == EStep::Dream) return 0.2f;
		if (S == EStep::Rise) return 0.2f + 0.8f * Smooth(0.3f, 2.2f, T);
		return 1;
	}
	/** Sous les rouleaux, un fond uni : jamais de trou entre deux vagues. */
	constexpr float DeepZ = -700;
	constexpr FRgb DeepColor = { 74, 48, 138 };
	struct FRow { float X, Y, Z, Scale; };
	/** Où est le rouleau I. Flow : chemin parcouru par les vagues ; Clock : temps ; Wild : 0 calme, 1 déchaîné. */
	inline FRow Row(int I, float Flow, float Clock, float Wild)
	{
		float X = std::fmod(I * RowGap - Flow, RowSpan); if (X < 0) X += RowSpan;
		X += RowBack;
		const float Phase = I * 0.9f + Clock * Mix(0.7f, 2.4f, Wild);
		FRow R;
		R.X = X;
		R.Y = (I % 2 ? 1.f : -1.f) * std::fmod(Clock * Mix(35, 420, Wild) + Rnd(I) * WavePeriod, WavePeriod) + (I % 3) * 170.f;
		// au loin, les rouleaux montent : on est au fond de quelque chose de rond
		const float Far = Sat((std::abs(X) - 1700) / 7000);
		R.Z = -470 + std::sin(Phase) * Mix(45, 190, Wild) + 3600 * Far * Far;
		R.Scale = 1 + 0.14f * std::sin(Phase * 0.7f + 1) + 0.9f * Far;
		return R;
	}
	inline float Wild(EStep S, float T)
	{
		if (S == EStep::Waves) return 1 - Smooth(8.6f, 11, T);
		if (S == EStep::Lift) return Smooth(1, 4.5f, T);
		return 0;
	}

	// ------------------------------------------------------------------ le héros
	/** Place et angles du héros par rapport à son point au sol, pendant les moments qui se regardent. */
	struct FBodyPose { FVec Off; float Yaw = 0, Pitch = 0, Roll = 0, Lying = 0; };
	inline FBodyPose Body(EStep S, float T)
	{
		FBodyPose P;
		switch (S)
		{
		case EStep::Aspire:
		{
			const float K = Smooth(1.7f, 6.2f, T);
			P.Off = { 0, 0, 1500 * K * K + 14 * std::sin(T * 9) * Smooth(0.6f, 1.6f, T) * (1 - K) };
			P.Yaw = 900 * K * K; P.Roll = 24 * std::sin(T * 2.7f) * K; P.Pitch = -30 * K;
			break;
		}
		case EStep::Waves:
		{
			const float Land = Smooth(9.4f, 11, T);
			P.Off = { 170 * std::sin(T * 1.3f) * (1 - Land), 260 * std::sin(T * 0.83f) * (1 - Land), 330 * (1 - Land) };
			P.Yaw = 210 * T * (1 - Land); P.Pitch = 75 * std::sin(T * 1.9f) * (1 - Land); P.Roll = 80 * std::sin(T * 1.4f + 1) * (1 - Land); P.Lying = Land;
			break;
		}
		case EStep::Wake:  P.Yaw = 180; P.Lying = 1 - Smooth(1.6f, 3.6f, T); break;
		case EStep::Sleep: P.Yaw = 180; P.Lying = Smooth(0.2f, 1.7f, T); break;
		case EStep::Dream: P.Yaw = 90; P.Lying = 1; break;
		case EStep::Rise:  P.Yaw = 180; P.Lying = 1 - Smooth(0.6f, 2.3f, T); break;
		case EStep::Lift:
		{
			const float K = Smooth(1.4f, 6, T);
			P.Off = { 0, 0, 1900 * K * K }; P.Yaw = 720 * K * K; P.Roll = 20 * std::sin(T * 3) * K;
			break;
		}
		case EStep::Fall:
		{
			const float K = Sat(T / LandAt);
			P.Off = { -260 * (1 - K), 0, 1500 * (1 - K * K) }; P.Pitch = -70 * (1 - Smooth(1.0f, LandAt, T)); P.Yaw = 360 * K;
			P.Lying = T < LandAt ? 0 : 0.85f * (1 - Smooth(1.75f, 2.35f, T));
			break;
		}
		default: break;
		}
		return P;
	}

	// ------------------------------------------------------------------ la caméra
	/** Oeil et point visé, par rapport au point au sol du héros (ou au milieu du plateau). Blur : flou de vitesse, de 0 à 1. */
	struct FView { FVec Eye, Look; float Roll = 0, Fov = 60, Blur = 0; };
	/** Vue de jeu dans l'entremonde : de plus haut que d'habitude, les vagues autour. */
	inline FView GameView() { return { { -960, 0, 940 }, { 90, 0, 30 }, 0, 60, 0 }; }
	inline FView Mix(const FView& A, const FView& B, float K)
	{
		return { Mix(A.Eye, B.Eye, K), Mix(A.Look, B.Look, K), Mix(A.Roll, B.Roll, K), Mix(A.Fov, B.Fov, K), Mix(A.Blur, B.Blur, K) };
	}
	/** Calm : moins de roulis, de zoom et de flou, pour qui a vite mal au coeur. */
	inline FView View(EStep S, float T, bool Calm)
	{
		const float Q = Calm ? 0.2f : 1.f;
		FView V;
		const FVec Hero = Body(S, T).Off;
		switch (S)
		{
		case EStep::Aspire: // au ras du sol, puis la tête en l'air : on ne voit que le héros et le ciel qui s'ouvre
		{
			const float K = Smooth(0.2f, 2.4f, T);
			V.Eye = Mix(FVec{ -760, 0, 620 }, FVec{ -330, -150, 70 }, K);
			V.Look = Mix(FVec{ 0, 0, 90 }, FVec{ 0, 0, 300 } + Hero * 0.8f, K);
			V.Fov = Mix(55, 82, K); V.Roll = 16 * Q * Smooth(2.4f, 6, T); V.Blur = 0.5f * Q * Smooth(3, 6, T);
			break;
		}
		case EStep::Waves: // de haut, penchée vers l'avant : les rouleaux défilent dessous
		{
			const float End = Smooth(8.8f, 11, T);
			V.Eye = { -620 + 160 * std::sin(T * 0.9f), 240 * std::sin(T * 0.7f), 1180 + 200 * std::sin(T * 1.1f) };
			V.Look = { 240 + Hero.X * 0.5f, Hero.Y * 0.5f, 0 };
			V.Fov = 78 + 12 * Q * std::sin(T * 1.6f); V.Roll = Q * (30 * std::sin(T * 0.75f) + 14 * std::sin(T * 1.7f)); V.Blur = Q * (1 - End);
			V = Mix(V, FView{ { -170, 60, 470 }, { 75, 0, 20 }, 0, 55, 0 }, End);
			break;
		}
		case EStep::Wake: V = Mix(FView{ { -170, 60, 470 }, { 75, 0, 20 }, 0, 55, 0 }, GameView(), Smooth(1.8f, 4, T)); break;
		case EStep::Sleep: V = Mix(GameView(), FView{ { -200, 0, 480 }, { 75, 0, 20 }, 0, 55, 0 }, Smooth(0.4f, 3, T)); break;
		case EStep::Dream: V = { { -800, 0, 330 }, { 0, 0, 235 }, 3 * Q * std::sin(T * 0.4f), 56, 0 }; break;
		case EStep::Rise: V = Mix(FView{ { -240, 0, 480 }, { 70, 0, 30 }, 0, 55, 0 }, GameView(), Smooth(0.8f, 2.6f, T)); break;
		case EStep::Lift: // le trou de couleur au-dessus, jamais en entier
		{
			const float K = Smooth(0.2f, 2.6f, T);
			V = Mix(GameView(), FView{ { -470, -120, 60 }, FVec{ 60, 0, 520 } + Hero * 0.75f, 0, 80, 0 }, K);
			V.Roll = 14 * Q * Smooth(2, 6, T); V.Blur = 0.6f * Q * Smooth(3, 6, T);
			break;
		}
		case EStep::Fall: V = { { -800, 0, 520 }, { 0, 0, 80 + Hero.Z * 0.9f }, 0, 55, 0.3f * Q * (1 - Smooth(1, 1.5f, T)) }; break;
		default: V = GameView();
		}
		// secousses : le sol tremble à l'aspiration, puis à l'arrivée
		const float Shake = Q * (S == EStep::Aspire ? 7 * Smooth(0.2f, 1.4f, T) * (1 - Smooth(4.5f, 6, T)) : S == EStep::Fall && T > LandAt ? 26 * std::exp(-(T - LandAt) * 6) : S == EStep::Lift ? 6 * Smooth(0.2f, 1.5f, T) : 0);
		V.Eye = V.Eye + FVec{ 0, std::sin(T * 41) * Shake, std::sin(T * 53 + 1) * Shake };
		return V;
	}

	/** Paupières : 0 fermées, 1 ouvertes. */
	inline float Eyes(EStep S, float T)
	{
		if (S == EStep::Waves) return 1 - Smooth(10.3f, 11, T);
		if (S == EStep::Wake) return T < 1.1f ? 0.4f * std::sin(Sat((T - 0.3f) / 0.8f) * Pi) : Smooth(1.2f, 2.2f, T); // un clignement, puis on ouvre
		if (S == EStep::Sleep) return 1 - Smooth(1.8f, 2.9f, T);
		if (S == EStep::Dream) return Smooth(0, 0.9f, T) * (1 - Smooth(16.2f, 17, T));
		if (S == EStep::Rise) return Smooth(0, 0.9f, T);
		return 1;
	}
	/** Voile de couleur claire entre deux lieux, de 0 à 1. */
	inline float White(EStep S, float T)
	{
		if (S == EStep::Aspire) return Smooth(5.3f, 6, T);
		if (S == EStep::Waves) return 1 - Smooth(0, 0.6f, T);
		if (S == EStep::Lift) return Smooth(5.3f, 6, T);
		if (S == EStep::Fall) return 1 - Smooth(0, 0.35f, T);
		return 0;
	}

	// ------------------------------------------------------------------ le dispositif dans le ciel
	/** Il n'est montré que d'en dessous : un bord rond, des cercles qui s'enfoncent, des nuages devant. Jamais son dehors. */
	struct FMouth { bool bShown = false; FVec Place; float Scale = 1, Turn = 0; };
	inline FMouth Mouth(EStep S, float T)
	{
		FMouth M;
		if (S == EStep::Aspire) { const float K = Smooth(0.4f, 2.8f, T); M = { T > 0.4f, { 2500, -900, Mix(5600, 3700, K) }, 1.8f, T * 14 }; }
		if (S == EStep::Lift) { const float K = Smooth(0, 2.4f, T); M = { true, { 1450, 1100, Mix(6900, 3700, K) }, 1.8f, T * 14 }; }
		return M;
	}

	/** Nuages en pâte devant le bord. Place par rapport au trou ; rayon, et hauteur du nuage. */
	constexpr int Puffs = 110;
	struct FPuff { FVec P; float R, Tall; };
	inline FPuff Puff(int I)
	{
		const int K = I / 5; const float A = 2 * Pi * K / 22 + Rnd(K) * 0.3f, D = 1650 + 260 * Rnd(K + 40) - (K % 3 ? 0 : 260);
		return { { D * std::cos(A) + 520 * (Rnd(I + 100) - 0.5f), D * std::sin(A) + 520 * (Rnd(I + 300) - 0.5f), -260 - 160 * Rnd(K + 80) + 120 * (Rnd(I + 500) - 0.5f) }, 200 + 180 * Rnd(I + 700), 100 + 60 * Rnd(I + 900) };
	}

	// ------------------------------------------------------------------ boules de pâte
	struct FBall { FVec P; float R = 0; int Color = 0; };
	constexpr int Spiral = 34;
	/** Pâte aspirée en spirale autour du héros, vers le haut. */
	inline FBall Sucked(int I, float T, float Top, FVec Eye)
	{
		const float Start = 0.5f + Rnd(I) * 2.6f, K = (T - Start) / 2.4f;
		if (K <= 0 || K >= 1) return {};
		const float A = I * 2.4f + K * 9, D = Mix(620, 90, std::sqrt(K)) * (0.7f + 0.6f * Rnd(I + 50));
		const FVec P = { std::cos(A) * D, std::sin(A) * D, 20 + Top * K * K };
		const float Near = std::hypot(P.X - Eye.X, P.Y - Eye.Y, P.Z - Eye.Z); // devant l'objectif, une boule cacherait le héros
		return { P, (16 + 20 * Rnd(I + 90)) * Smooth(0, 0.1f, K) * Smooth(230, 520, Near), I };
	}

	constexpr int Dreams = 48;
	constexpr float DreamAt[] = { 0.4f, 3.2f, 6.6f, 9.8f, 13.4f }; // vase, brisé, ramassé, pont, arme
	/** Place d'une boule dans une figure : Y à droite, Z en haut, X un peu devant le héros endormi. */
	inline FBall Figure(int Fig, int I)
	{
		FBall B; B.R = 24; B.Color = 1;
		switch (Fig)
		{
		case 0: // un vase : le pied, le ventre, le col, le bord
		{
			static const int Count[] = { 5, 8, 10, 9, 6, 4, 6 }; static const float Wide[] = { 42, 74, 90, 76, 46, 32, 52 };
			int K = 0, J = I; while (J >= Count[K]) J -= Count[K++];
			const float A = 2 * Pi * (J + 0.5f * (K % 2)) / Count[K];
			B.P = { 60 + std::cos(A) * Wide[K], std::sin(A) * Wide[K], 172 + K * 36.f }; B.R = K > 3 ? 22.f : 27.f; break;
		}
		case 1: // éparpillé
			B.P = { 60 * Rnd(I + 7), (Rnd(I) - 0.5f) * 860, 150 + 300 * Rnd(I + 20) }; B.R = 11 + 12 * Rnd(I + 3); break;
		case 2: // un petit tas bien rond
		{
			static const int Count[] = { 18, 14, 9, 6, 1 }; int K = 0, J = I; while (J >= Count[K]) J -= Count[K++];
			const float A = 2 * Pi * J / Count[K], D = K == 4 ? 0 : 128 - K * 32.f;
			B.P = { 60 + std::cos(A) * D * 0.7f, std::sin(A) * D, 180 + K * 31.f }; B.R = 29; break;
		}
		case 3: // un pont : une arche et son tablier
			if (I < 21) { const float A = Pi * I / 20; B.P = { 60, -std::cos(A) * 205, 165 + std::sin(A) * 125 }; B.R = 22; }
			else B.P = { 60, Mix(-345, 345, (I - 21) / 26.f), 318 }, B.R = 24;
			break;
		default: // une épée, la pointe en haut : pommeau, poignée, garde, lame
			if (I < 1) B.P = { 60, 0, 158 }, B.R = 22;
			else if (I < 6) B.P = { 60, 0, 170 + I * 13.f }, B.R = 13;
			else if (I < 15) B.P = { 60, (I - 10) * 19.f, 252 }, B.R = 15;
			else { const int J = (I - 15) / 3, C = (I - 15) % 3 - 1; const float N = J > 8 ? 0.45f : 1.f; B.P = { 60, C * 15.f * N, 270 + J * 16.f - std::abs(C) * 6.f }; B.R = J > 9 ? 9.f : 14.f; B.Color = 2; }
		}
		return B;
	}
	inline FBall Dream(int I, float T)
	{
		int F = 0; while (F < 4 && T >= DreamAt[F + 1]) ++F;
		const float Since = T - DreamAt[F];
		if (F == 0) { FBall B = Figure(0, I); B.R *= Smooth(I * 0.015f, I * 0.015f + 0.5f, Since); return B; }
		// brisé d'un coup, le reste se forme boule après boule
		const float K = F == 1 ? 1 - std::pow(1 - Sat(Since / 0.55f), 3.f) : Smooth(I * 0.015f, I * 0.015f + 0.8f, Since);
		const FBall A = Figure(F - 1, I), B = Figure(F, I);
		FBall O; O.P = Mix(A.P, B.P, K); O.R = Mix(A.R, B.R, K); O.Color = K > 0.5f ? B.Color : A.Color;
		O.P.Z += F == 1 ? 5 * std::sin(T * 2 + I) * K : 60 * std::sin(K * Pi);
		return O;
	}
	/** Le vase est brisé par un coup : la caméra tremble et un son part à cet instant. */
	constexpr float DreamBreak = DreamAt[1];

	/** Boules à ramasser sur le plateau, en arc autour du lit. */
	inline FVec PickPlace(int I) { const float A = (I - 2) * 0.62f + (I % 2 ? 0.12f : 0); const float D = I % 2 ? 390.f : 300.f; return { std::cos(A) * D * 0.85f, std::sin(A) * D, 0 }; }
	inline int PickColor(int I) { static const int C[] = { 1, 2, 3, 1, 0 }; return C[I]; }
	constexpr FVec TablePlace = { 430, 0, 0 };

	// ------------------------------------------------------------------ textes
	/** Quelle phrase au bas de l'écran ; les textes eux-mêmes sont dans ArcEntremonde.cpp (Words). */
	enum class ELine { None, Break, PickUp, Bridge, Weapon, Pick, GoTable };
	inline ELine Line(EStep S, float T)
	{
		if (S == EStep::Dream)
		{
			if (T > DreamAt[1] - 1.2f && T < DreamAt[2] - 0.2f) return ELine::Break;
			if (T >= DreamAt[2] && T < DreamAt[3] - 0.2f) return ELine::PickUp;
			if (T >= DreamAt[3] && T < DreamAt[4] - 0.2f) return ELine::Bridge;
			if (T >= DreamAt[4] && T < 16.6f) return ELine::Weapon;
		}
		if (S == EStep::Gather) return ELine::Pick;
		if (S == EStep::Table) return ELine::GoTable;
		return ELine::None;
	}
}
