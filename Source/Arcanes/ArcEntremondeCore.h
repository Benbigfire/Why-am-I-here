// L'entremonde : le passage entre la tour et le désert. Déroulement, caméras, décor et boules de pâte.
// Benjamin, 30 décembre : une spirale, la nuit liquide, la page blanche où l'on fait son arme, puis les couleurs se mettent dans le monde, qui se construit autour de lui,
// et boum, le désert. « On flotte, on est bien, on comprend pas ce qui se passe. » Donc que des mouvements lents, jamais de coup sec.
// Sans Unreal : vérifié et dessiné par Outils/ApercuEntremonde. Repère du jeu : cm, +X vers le haut de l'écran, +Y à droite, sol du plateau à Z = 0.
// Pour changer la durée d'un moment : Length. Pour changer une caméra : View. Pour changer un texte : Words, dans ArcEntremonde.cpp.
#pragma once

#include <algorithm>
#include <cmath>

namespace ArcEntremonde
{
	constexpr float Pi = 3.14159265f;

	/** Les moments, dans l'ordre. Gather et Table se jouent ; les autres se regardent et se passent.
	    Il se couche une seule fois : il flotte, ses yeux se ferment, il rêve couché sur le galet, puis il se lève et le joueur commande (Benjamin, 30 décembre : « faut que ça soit uni »). */
	enum class EStep { Aspire, Waves, Drift, Dream, Rise, Gather, Table, Lift, Fall, Done };
	inline const char* Name(EStep S)
	{
		static const char* const N[] = { "aspire", "spirale", "nuit", "reve", "lever", "recolte", "table", "couleurs", "chute", "fini" };
		return N[int(S)];
	}
	inline bool Playable(EStep S) { return S == EStep::Gather || S == EStep::Table; }
	/** Dans l'entremonde lui-même ; avant, on est encore dans la tour, après, déjà dans le désert. */
	inline bool Inside(EStep S) { return S > EStep::Aspire && S < EStep::Fall; }

	/** Le décor de chaque moment : la spirale, la rivière de nuit, la page blanche. None : la tour, ou le vrai désert. */
	enum class EWorld { None, Tunnel, River, Page };
	inline EWorld World(EStep S)
	{
		return S == EStep::Waves ? EWorld::Tunnel : S > EStep::Waves && S <= EStep::Dream ? EWorld::River : S > EStep::Dream && S <= EStep::Lift ? EWorld::Page : EWorld::None;
	}

	// ------------------------------------------------------------------ la musique (Art/musique/source/entremonde.py)
	/** Le morceau de chaque moment, MUS_entre_<nom>. Spirale, nuit et page bouclent et se fondent n'importe quand ; « couleurs » ne boucle pas. */
	enum class EMusic { Spiral, Night, Page, Colors };
	inline EMusic Music(EStep S) { return S <= EStep::Waves ? EMusic::Spiral : S < EStep::Rise ? EMusic::Night : S <= EStep::Table ? EMusic::Page : EMusic::Colors; }
	constexpr float MusicFirstColor = 4;	// dans « couleurs », en secondes : la première couleur (puis une toutes les 1,5 s)
	constexpr float MusicBoom = 16;		// le boum doux, quand il se pose dans le désert
	constexpr int MusicColors = 8;
	constexpr float LandAt = 1.45f;		// dans la chute : il touche le sol
	constexpr float PotAt = 4.3f;		// dans la chute : on aperçoit le pot

	/** Durée en secondes ; 0 : le moment finit quand le joueur a fait ce qu'il faut. */
	inline float Length(EStep S)
	{
		static const float L[] = { 6.f, 12.f, 10.f, 18.4f, 3.6f, 0.f, 0.f, MusicBoom - LandAt, 8.8f, 0.f };
		return L[int(S)];
	}
	/** Où en est « couleurs » à ce moment, pour que le boum tombe pile quand il se pose, quelles que soient les durées. */
	inline float MusicAt(EStep S, float T) { return std::max(0.f, MusicBoom - LandAt + T - (S == EStep::Fall ? 0.f : Length(EStep::Lift))); }
	struct FVec { float X = 0, Y = 0, Z = 0; };
	constexpr int PickCount = 5;		// boules à ramasser : autant que la table en accepte
	constexpr float PickReach = 95;
	constexpr float IslandR = 560;		// plateau où l'on marche
	constexpr FVec TablePlace = { 430, 0, 0 };
	constexpr FVec Spot = { 340, -230, 0 };	// page blanche : tout le décor est posé autour de ce point. Lui flotte là où il se trouve : rien ne le replace

	// ------------------------------------------------------------------ petits outils
	inline FVec operator+(FVec A, FVec B) { return { A.X + B.X, A.Y + B.Y, A.Z + B.Z }; }
	inline FVec operator*(FVec A, float K) { return { A.X * K, A.Y * K, A.Z * K }; }
	inline float Mix(float A, float B, float K) { return A + (B - A) * K; }
	inline FVec Mix(FVec A, FVec B, float K) { return { Mix(A.X, B.X, K), Mix(A.Y, B.Y, K), Mix(A.Z, B.Z, K) }; }
	inline float Sat(float X) { return std::clamp(X, 0.f, 1.f); }
	inline float Smooth(float A, float B, float X) { const float T = Sat((X - A) / (B - A)); return T * T * (3 - 2 * T); }
	/** Le flottement : une vague lente, de période P secondes. */
	inline float Sway(float T, float P, float D = 0) { return std::sin(2 * Pi * T / P + D); }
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

	// ------------------------------------------------------------------ la spirale
	constexpr float TunnelZ = 1000;	// hauteur de son axe, qui suit +X
	constexpr int TunnelAround = 84, TunnelAlong = 150;
	/** La paroi, en cm. U : tour, de 0 à 1 ; V : du dos de la caméra au fond, de 0 à 1. Les bandes de couleur sont dans Art/source/entre_spirale.hlsl. */
	inline float TunnelDeep(float V) { return std::pow(V, 1.5f) * 95 - 6; }	// en mètres
	/** Le milieu du tunnel à D mètres : presque droit, pour que le fond reste au milieu de l'écran. En cm, par rapport à TunnelZ. */
	inline FVec TunnelAxis(float D)
	{
		const float K = Sat(D / 20);
		return { D * 100, 90 * std::sin(D * 0.045f) * K, 60 * std::sin(D * 0.06f) * K };
	}
	inline FVec TunnelWall(float U, float V)
	{
		const float A = 2 * Pi * U, D = TunnelDeep(V), R = 680 + 80 * std::sin(D * 0.22f + A);
		return TunnelAxis(D) + FVec{ 0, R * std::cos(A), R * std::sin(A) };
	}
	/** Au bout, la nuit : une boule d'étoiles qui vient à lui et finit par tout remplir. Elle s'arrête juste devant la caméra : si la caméra y entrait, on reverrait la spirale d'un coup. */
	constexpr float NightR = 900;
	inline FVec NightBall(float T)
	{
		const float W = Smooth(6.5f, 12, T), K = W * W;
		return TunnelAxis(Mix(66, 6.2f, K)) + FVec{ 0, 0, TunnelZ };
	}
	constexpr int NightStars = 26;
	inline FVec NightStar(int I)
	{
		const float Y = (Rnd(I + 11) - 0.5f) * 1000, Z = (Rnd(I + 47) - 0.5f) * 1000;
		return { -std::sqrt(std::max(100.f, (NightR + 15) * (NightR + 15) - Y * Y - Z * Z)), Y, Z };
	}

	// ------------------------------------------------------------------ la nuit liquide
	constexpr float RiverZ = -60;		// surface de la rivière ; ses tourbillons sont dans Art/source/entre_nuit.hlsl
	constexpr int SkyStars = 150;
	inline FVec SkyStar(int I)
	{
		const float A = (Rnd(I) - 0.5f) * 2.9f, H = 0.09f + 0.62f * Rnd(I + 500);
		return FVec{ std::cos(A) * std::cos(H), std::sin(A) * std::cos(H), std::sin(H) } * 8200;
	}
	/** Force de la lumière de la rivière : elle baisse pendant le rêve, pour ne voir que la pâte. */
	inline float Light(EStep S)
	{
		return S == EStep::Dream ? 0.45f : 1;
	}

	// ------------------------------------------------------------------ la page blanche, et le désert qui se construit
	/** Rayon coloré autour de Spot, en mètres ; Art/source/entre_page.hlsl lui donne un bord irrégulier. Tout est coloré avant le voile de l'arrivée. */
	constexpr float WaveSpeed = 0.83f;
	inline float WaveRadius(EStep S, float T)
	{
		if (S != EStep::Lift || T < MusicFirstColor) return 0;
		const float K = T - MusicFirstColor, E = std::max(0.f, T - 12.4f);
		return 0.3f + WaveSpeed * K * K + 60 * E * E;
	}
	/** Le bleu du ciel, de 0 à 1. */
	inline float SkyWave(EStep S, float T) { return S == EStep::Lift ? Smooth(11.6f, 13.8f, T) : 0; }
	/** Quand la couleur atteint ce qui est à D mètres, en secondes après le début de l'envol. */
	inline float WaveAt(float D) { return MusicFirstColor + std::sqrt(std::max(0.f, D - 0.3f) / WaveSpeed); }

	/** Où : mètres à droite et devant Spot. Size : plus grande dimension, en mètres. bBorn : sort du sol quand la couleur arrive ; sinon déjà là, en blanc, et flotte un peu. */
	struct FProp { const char* Model; float Side, Ahead, Up, Turn, Size; bool bBorn; };
	constexpr FProp Props[] = {
		{ "western_eglise", -15, 30, 0.4f, 200, 11, false }, { "western_saloon", 17, 32, 0.6f, 12, 11, false }, { "desert_butte_1", 33, 62, 0, 40, 28, false }, { "desert_butte_1", -40, 66, 0, 160, 32, false },
		{ "desert_cactus_1", -7.5f, 14, 0, 0, 4, false }, { "desert_cactus_2", 8.6f, 13, 0, 30, 3.4f, false }, { "western_chariot", -12, 12, 0, 60, 4.4f, false },
		{ "desert_butte_2", 4, 74, 0, 10, 26, true }, { "desert_butte_3", -68, 60, 0, 80, 30, true }, { "desert_butte_2", 66, 58, 0, 120, 30, true }, { "western_chateau_eau", 7.5f, 30, 0.4f, 0, 9, true },
		{ "desert_rocher_1", -4.6f, 5.2f, 0, 20, 1.8f, true }, { "desert_rocher_2", 6.2f, 4.2f, 0, 60, 1.6f, true }, { "desert_rocher_3", 11.5f, 8, 0, 60, 2.6f, true }, { "desert_cactus_3", 4.2f, 8.6f, 0, 0, 2.6f, true },
		{ "desert_cactus_1", 14.5f, 19, 0.2f, 50, 4.4f, true }, { "desert_cactus_2", -10.5f, 7, 0, 0, 2.4f, true }, { "desert_crane_vache", -2.7f, 2.7f, 0, 30, 0.8f, true }, { "desert_poteau", -4.6f, 19, 0.1f, 0, 4.6f, true },
		{ "desert_poteau", 2.2f, 24, 0.2f, 0, 4.8f, true }, { "western_tonneau", 5.2f, 3.4f, 0, 0, 0.9f, true }, { "desert_cactus_1", -20, 22, 0.2f, 90, 4.6f, true }, { "desert_cactus_3", -3.4f, -3.4f, 0, 0, 1.7f, true }, { "desert_rocher_1", 5, -2.6f, 0, 0, 1.3f, true },
		// des cailloux blancs autour de la place : ils disent où l'on marche
		{ "desert_rocher_1", -3.8f, -6.6f, 0, 0, 1.1f, false }, { "desert_rocher_3", -4.8f, -2.7f, 0, 47, 0.8f, false }, { "desert_rocher_2", -3.7f, 0.8f, 0, 94, 1.2f, false }, { "desert_rocher_1", -0.8f, 2.7f, 0, 141, 0.7f, false }, { "desert_rocher_3", 1.4f, 3.6f, 0, 188, 1, false },
		{ "desert_rocher_2", 4.9f, 3.4f, 0, 235, 0.8f, false }, { "desert_rocher_1", 7.5f, 1.1f, 0, 282, 1.2f, false }, { "desert_rocher_2", 9.3f, -2.2f, 0, 329, 0.8f, false }, { "desert_rocher_3", 9, -6.3f, 0, 16, 1.1f, false },
	};
	constexpr int PropCount = int(sizeof(Props) / sizeof(Props[0]));
	/** Le sol de la page : plat où l'on marche, de grandes dunes au loin. X devant, en cm. */
	inline float PageGround(float X, float Y)
	{
		const float K = Smooth(2000, 7000, std::hypot(X, Y));
		return -3 + 90 * K * (1 + std::sin(Y * 0.00074f + X * 0.00029f));
	}
	struct FPropPose { FVec Place; float Pitch = 0, Roll = 0, Wide = 1, High = 1; };
	/** T : secondes depuis le début de l'envol, négatif avant. Clock : temps du flottement. From : d'où part la couleur, sous lui. */
	inline FPropPose PropPose(int I, float T, float Clock, FVec From = Spot)
	{
		const FProp& P = Props[I];
		const float D = std::hypot(P.Side, P.Ahead), K = T - WaveAt(std::hypot(P.Side + (Spot.Y - From.Y) / 100, P.Ahead + (Spot.X - From.X) / 100));
		FPropPose O;
		O.Place = { Spot.X + P.Ahead * 100, Spot.Y + P.Side * 100, P.Up * 100 };
		O.Place.Z += PageGround(O.Place.X, O.Place.Y);
		float Up;
		if (P.bBorn)
		{
			O.High = K <= 0 ? 0 : 1 - std::exp(-1.7f * K) * std::cos(2.3f * K);	// comme dans l'eau
			O.Wide = std::sqrt(std::max(0.f, O.High));
			Up = 0.35f * std::sqrt(std::min(D, 12.f)) * (1 - Smooth(0, 2.6f, K));
		}
		else Up = (0.25f + 0.1f * std::min(D, 40.f)) * (1 - Smooth(-1.2f, 2.2f, K));
		O.Place.Z += 100 * Up * (1 + 0.22f * Sway(Clock, 6.5f, I * 1.9f));
		const float Q = std::min(1.f, Up) * 4;
		O.Pitch = Q * Sway(Clock, 8, float(I)); O.Roll = Q * Sway(Clock, 9.5f, I * 2.3f);
		return O;
	}

	// ------------------------------------------------------------------ le héros
	/** Le milieu du trou dans le ciel de la tour, par rapport à son point au sol : c'est là qu'il est aspiré. */
	constexpr FVec MouthPlace = { 2500, -900, 3700 };
	/** Il est tourné vers la caméra (son +Z, qui s'enfonce, va dans ce sens) : on voit jusqu'au fond, et c'est au milieu des cercles qu'il disparaît. */
	constexpr FVec MouthAxis = { 0.601f, -0.214f, 0.770f };
	/** Où en est l'aspiration, de 0 (au sol) à 1 (dans le trou) : elle part doucement et accélère. */
	inline float Pull(float T) { const float K = Smooth(1.6f, 5.7f, T); return K * K; }
	/** Place et angles du héros par rapport à son point au sol, pendant les moments qui se regardent. */
	struct FBodyPose { FVec Off; float Yaw = 0, Pitch = 0, Roll = 0, Lying = 0; };
	inline FBodyPose Body(EStep S, float T)
	{
		FBodyPose P;
		switch (S)
		{
		case EStep::Aspire:
		{
			const float K = Smooth(1.6f, 5.7f, T);
			P.Off = MouthPlace * Pull(T) + FVec{ 0, 0, 14 * std::sin(T * 3) * Smooth(0.6f, 1.6f, T) * (1 - K) };
			P.Yaw = 500 * K * K; P.Roll = 24 * std::sin(T * 1.7f) * K; P.Pitch = -30 * K;
			break;
		}
		case EStep::Waves: // en apesanteur, aspiré vers le milieu du tube : il s'éloigne, de plus en plus petit, en tournant autour de l'axe, puis la nuit l'avale
		{
			const float X = 150 + 2400 * std::pow(T / 12, 2.1f), In = 1 - Smooth(0, 8.5f, T), A = -Pi / 2 - 0.22f * T, R = 165 * In + 12;
			P.Off = TunnelAxis(X / 100) + FVec{ 0, R * std::cos(A), TunnelZ - 60 + R * std::sin(A) + 10 * Sway(T, 6, 1) * In };
			P.Yaw = 200 + 14 * Sway(T, 11); P.Pitch = -38 + 9 * Sway(T, 8); P.Roll = 28 + 8 * T;
			break;
		}
		case EStep::Drift: // sur le dos, au-dessus de la rivière
			P.Off = { -160 + 50 * Sway(T, 12, 1), 60 + 90 * Sway(T, 17), 350 + 35 * Sway(T, 6) };
			P.Yaw = 170 - 4 * T; P.Pitch = 74 + 6 * Sway(T, 7); P.Roll = 9 * Sway(T, 8.5f);
			break;
		case EStep::Dream: P.Yaw = 90; P.Lying = 1; break;
		case EStep::Rise:  P.Yaw = 180; P.Lying = 1 - Smooth(0.8f, 2.9f, T); break;
		case EStep::Lift: // il flotte, puis monte quand tout est en couleur
		{
			const float K = Smooth(0.2f, 2.8f, T), Go = Smooth(12, 14.55f, T);
			P.Off = { 0, 0, (75 + 20 * Sway(T, 5.5f)) * K + 420 * Go * Go };
			P.Yaw = 172 + 14 * Sway(T, 13) * K; P.Pitch = 5 * Sway(T, 7.5f) * K; P.Roll = 6 * Sway(T, 6.2f, 1) * K;
			break;
		}
		case EStep::Fall: // il se pose comme une plume
		{
			const float K = 1 - Sat(T / LandAt);
			P.Off = { 0, 0, 480 * K * K }; P.Yaw = 180; P.Pitch = 5 * K; P.Roll = 6 * K * Sway(T, 3);
			break;
		}
		default: break;
		}
		return P;
	}
	/** Il flotte : les bras et les jambes dérivent, il sourit. */
	inline float Floating(EStep S, float T)
	{
		if (S == EStep::Waves || S == EStep::Drift) return 1;
		if (S == EStep::Lift) return Smooth(0.2f, 2.4f, T);
		return S == EStep::Fall ? 1 - Smooth(LandAt - 0.6f, LandAt, T) : 0;
	}
	/** Il lève doucement son arme : c'est elle qui met les couleurs. */
	inline float Raised(EStep S, float T) { return S == EStep::Lift ? Smooth(1.2f, 3.2f, T) * (1 - Smooth(12.4f, 13.8f, T)) : 0; }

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
			V.Eye = Mix(FVec{ -760, 0, 620 }, FVec{ -330, 110, 70 }, K);
			V.Look = Mix(FVec{ 0, 0, 90 }, FVec{ 0, 0, 175 } + Hero, K);
			// du héros au milieu du trou, par la direction : ils finissent l'un sur l'autre
			const auto Toward = [&V](FVec P) { const FVec D = P + V.Eye * -1; return D * (1000 / std::sqrt(D.X * D.X + D.Y * D.Y + D.Z * D.Z)); };
			V.Look = V.Eye + Mix(Toward(V.Look), Toward(MouthPlace), 0.75f * Smooth(2.2f, 4.6f, T));
			V.Fov = Mix(55, 82, K); V.Roll = 16 * Q * Smooth(2.4f, 6, T); V.Blur = 0.5f * Q * Smooth(3, 6, T);
			break;
		}
		case EStep::Waves: // dans l'axe : tout tourne lentement autour de lui
			V.Eye = { -350, 0, TunnelZ };
			V.Look = { 1000, 0, TunnelZ };
			V.Fov = 104; V.Roll = Q * (-10 + 5 * Sway(T, 14));
			break;
		case EStep::Drift: // de haut : la rivière coule sous lui
			V.Eye = { -550, 60 * Sway(T, 18), 1490 - 10 * T };
			V.Look = { 10, 30 * Sway(T, 18), RiverZ };
			V.Fov = 82; V.Roll = Q * (6 + 3 * Sway(T, 15));
			break;
		case EStep::Dream: V = { { -800, 0, 330 }, { 0, 0, 235 }, 3 * Q * std::sin(T * 0.4f), 56, 0 }; break;
		case EStep::Rise: V = Mix(FView{ { -560, 90, 190 }, { 0, 10, 150 }, 0, 88, 0 }, GameView(), Smooth(1.2f, 3.6f, T)); break;
		case EStep::Lift: // elle descend jusqu'à voir l'horizon, puis recule pendant que le monde se construit
		{
			const float U = Smooth(4.5f, 13.5f, T), F = 1 - Smooth(12.5f, 14.4f, T);
			V.Eye = { Mix(-560, -880, U), Mix(90, 0, U) + 30 * Sway(T, 12) * F, Mix(190, 430, U) + 15 * Sway(T, 7) * F };
			V.Look = { Mix(0, 500, U), Mix(10, 0, U), Mix(175, 190, U) + Hero.Z * 0.35f * Smooth(12, 14.4f, T) };
			V.Fov = Mix(88, 95, U); V.Roll = 2 * Q * Sway(T, 11) * F;
			V = Mix(GameView(), V, Smooth(0, 3.4f, T));
			break;
		}
		case EStep::Fall: // le vrai désert ; elle lève les yeux vers le pot, puis revient
			V = { { -880, 0, 430 }, { 500, 0, 190 + 470 * Smooth(2.4f, 4.8f, T) * (1 - Smooth(7.0f, 8.8f, T)) }, 0, 95, 0 };
			break;
		default: V = GameView();
		}
		// le sol tremble un peu à l'aspiration ; ensuite, plus aucune secousse
		const float Shake = S == EStep::Aspire ? 5 * Q * Smooth(0.2f, 1.4f, T) * (1 - Smooth(4.5f, 6, T)) : 0;
		V.Eye = V.Eye + FVec{ 0, std::sin(T * 41) * Shake, std::sin(T * 53 + 1) * Shake };
		return V;
	}

	/** L'intérieur des paupières ; un moment passé qui finit les yeux fermés se couvre de cette même couleur. */
	constexpr FRgb LidColor = { 39, 22, 34 };
	/** Paupières : 0 fermées, 1 ouvertes. */
	inline float Eyes(EStep S, float T)
	{
		if (S == EStep::Drift) return 1 - Smooth(8.8f, 9.9f, T);
		if (S == EStep::Dream) return Smooth(0.1f, 1.5f, T) * (1 - Smooth(17.4f, 18.3f, T));
		if (S == EStep::Rise) return Smooth(0.1f, 1.2f, T);
		return 1;
	}
	/** Voile de couleur entre deux lieux : clair, sauf quand la nuit arrive. */
	struct FVeil { FRgb C; float A = 0; };
	inline FVeil Veil(EStep S, float T)
	{
		constexpr FRgb Pale = { 255, 236, 216 }, Dark = { 21, 18, 60 }, Paper = { 251, 245, 234 };
		if (S == EStep::Aspire) return { Pale, Smooth(5.0f, 6, T) };
		if (S == EStep::Waves) return T < 5 ? FVeil{ Pale, 1 - Smooth(0, 1.2f, T) } : FVeil{ Dark, Smooth(11, 12, T) };
		if (S == EStep::Drift) return { Dark, 1 - Smooth(0, 1.4f, T) };
		if (S == EStep::Lift) return { Paper, Smooth(13.7f, 14.5f, T) };
		if (S == EStep::Fall) return { Paper, 1 - Smooth(0.1f, 1.3f, T) };
		return { Paper, 0 };
	}

	/** Le lever et l'arrivée, quand on les passe, se finissent en accéléré ; les autres moments se couvrent d'abord d'un voile. */
	inline bool Rushed(EStep S) { return S == EStep::Rise || S == EStep::Fall; }
	/** Le voile à l'écran : celui du moment, mais il ne s'ouvre et ne change de couleur jamais d'un coup, même après une image très longue ou un moment passé. Couleur de 0 à 255. */
	struct FCover
	{
		float R = 0, G = 0, B = 0, A = 0;
		void Move(EStep S, float T, float Dt, bool bSkip)
		{
			Dt = std::min(Dt, 1 / 30.f);
			const bool bClose = bSkip && !Rushed(S);
			FVeil V = Veil(S, bClose ? Length(S) : T);
			if (bClose && V.A < 0.5f) V.C = LidColor; // ce moment finit les yeux fermés
			if (bClose || V.A > 0)
			{
				const float K = A <= 0.01f ? 1 : std::min(1.f, Dt * 14);
				R = Mix(R, V.C.R, K); G = Mix(G, V.C.G, K); B = Mix(B, V.C.B, K);
			}
			bReady = std::abs(R - V.C.R) + std::abs(G - V.C.G) + std::abs(B - V.C.B) < 6;
			A = bClose ? std::min(1.f, A + Dt / 0.4f) : std::max(V.A, A - Dt * 2);
		}
		/** Tout est couvert, de la bonne couleur : on peut passer à la suite. */
		bool Full() const { return A >= 1 && bReady; }
		bool bReady = false;
	};

	// ------------------------------------------------------------------ le dispositif dans le ciel
	/** Il n'est montré que d'en dessous : un bord rond, des cercles qui s'enfoncent, des nuages devant. Jamais son dehors. */
	struct FMouth { bool bShown = false; FVec Place; float Scale = 1, Turn = 0; };
	inline FMouth Mouth(EStep S, float T)
	{
		FMouth M;
		if (S == EStep::Aspire) { const float K = Smooth(0.4f, 2.8f, T); M = { T > 0.4f, { MouthPlace.X, MouthPlace.Y, Mix(5600, MouthPlace.Z, K) }, 1.8f, T * 14 }; }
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

	/** Le pot lui-même, choisi par Benjamin (30 décembre) : on en aperçoit un bout, l'étiquette usée, à l'arrivée dans le désert ; puis il s'en va. Le modèle est déjà penché. */
	struct FPot { bool bShown = false; FVec Place; float Turn = 0; };
	inline FPot Pot(EStep S, float T)
	{
		if (S != EStep::Fall || T < LandAt + 0.3f) return {};
		const float Gone = std::max(0.f, T - 6.4f);
		return { true, { 7400, 300, 4200 + 400 * Gone * Gone + 50 * Sway(T, 5) }, 3 * Sway(T, 6) };
	}
	/** Nuages : les seize premiers l'enveloppent quand il arrive au désert, les dix autres cachent le pot. Place par rapport à Base. */
	constexpr int Wraps = 16, Wisps = 26;
	struct FCloud { FVec P; FVec R; };
	inline FCloud Wisp(int I, EStep S, float T)
	{
		if (I < Wraps)
		{
			const float K = ((S == EStep::Lift ? T - Length(EStep::Lift) : S == EStep::Fall ? T : -9.f) + 1.7f) / 3.9f;
			if (K <= 0 || K >= 1) return {};
			const float A = I * 2.4f + 0.25f * T, Out = Mix(35, 290, K * K), R = 105 * std::pow(std::sin(Pi * std::pow(K, 0.75f)), 0.6f) * (0.65f + 0.15f * (I % 3));
			const FVec H = Body(S, T).Off;
			return { { H.X - 30 + Out * std::sin(A), H.Y + Out * std::cos(A), H.Z + 40 + 130.f * ((I * 7) % 16) / 16 + 90 * K * K }, { R, R, R } };
		}
		static const float N[10][3] = { { -13, -7, 8 }, { -4, -10, 9 }, { 6, -9, 9.5f }, { 14, -5, 8 }, { -15, 3, 6 }, { 16, 4, 6.5f }, { -22, -6, 6 }, { 23, -7, 7 }, { 9, 1, 4.6f }, { -10, 0, 4.4f } };
		const float Gone = std::max(0.f, T - 6.4f); // ils montent avec le pot : à la fin, plus rien n'est à l'image quand tout s'efface
		const int J = I - Wraps; const float Q = S == EStep::Fall ? Smooth(LandAt, LandAt + 2, T) * N[J][2] * 100 : 0;
		if (Q < 1) return {};
		return { { 6000, 300 + N[J][0] * 100 + 35 * T, 4500 + N[J][1] * 100 + 30 * Sway(T, 6, float(J)) + 350 * Gone * Gone }, { Q, Q, Q * 0.66f } };
	}

	// ------------------------------------------------------------------ boules de pâte
	struct FBall { FVec P; float R = 0; int Color = 0; };
	constexpr int Spiral = 34;
	/** Pâte aspirée en spirale autour du héros, vers le trou. */
	inline FBall Sucked(int I, float T, FVec Eye)
	{
		const float Start = 0.5f + Rnd(I) * 2.6f, K = (T - Start) / 2.4f;
		if (K <= 0 || K >= 1) return {};
		const float A = I * 2.4f + K * 9, D = Mix(620, 90, std::sqrt(K)) * (0.7f + 0.6f * Rnd(I + 50));
		const FVec P = MouthPlace * (K * K) + FVec{ std::cos(A) * D, std::sin(A) * D, 20 };
		const float Near = std::hypot(P.X - Eye.X, P.Y - Eye.Y, P.Z - Eye.Z); // devant l'objectif, une boule cacherait le héros
		return { P, (16 + 20 * Rnd(I + 90)) * Smooth(0, 0.1f, K) * Smooth(230, 520, Near), I };
	}

	/** Dans la spirale : des morceaux de pâte sont aspirés avec lui. */
	constexpr int Lumps = 48;
	inline FBall Lump(int I, float T)
	{
		const float A = Rnd(I) * 6.3f + 0.16f * T, X = std::fmod(3400 * std::pow(Rnd(I + 120), 1.2f) + 150 * T, 3400.f), D = (180 + 340 * Rnd(I + 60)) * (1 - 0.7f * X / 3400); // elle aussi va vers le milieu
		return { TunnelAxis(2.5f + X / 100) + FVec{ 0, std::cos(A) * D, TunnelZ + std::sin(A) * D }, (10 + 30 * Rnd(I + 180)) * Smooth(0, 200, X) * (1 - Smooth(3100, 3400, X)), I };
	}
	/** Au-dessus de la rivière : des bulles de lumière montent. */
	inline FBall Bubble(int I, float T)
	{
		const float Z = std::fmod(600 * Rnd(I) + 16 * T, 600.f);
		return { { (Rnd(I + 70) - 0.5f) * 1500 + 30 * Sway(T, 8, I * 2.f), (Rnd(I + 140) - 0.5f) * 2600 + 30 * Sway(T, 7, float(I)), RiverZ + Z }, (5 + 15 * Rnd(I + 210)) * Smooth(0, 60, Z) * (1 - Smooth(540, 600, Z)), I };
	}
	inline FRgb BubbleColor(int I) { static const FRgb C[] = { { 255, 215, 90 }, { 53, 224, 208 }, { 255, 95, 176 }, { 255, 246, 220 } }; return C[I % 4]; }
	/** Les gouttes de couleur : la première tombe de son arme et colore le sol, les autres tournent lentement derrière lui. */
	constexpr int Drops = 25;
	inline FBall Drop(int I, float T)
	{
		const FVec H = Body(EStep::Lift, T).Off;
		if (I == 0)
		{
			const float C = Sat((T - 3) / (MusicFirstColor - 3));
			return { { Mix(-35, -30, C), Mix(-75, -10, C), Mix(H.Z + 215, 8, C * C) }, T < MusicFirstColor + 0.05f ? 15 * Smooth(2.2f, 3, T) : 0, 0 };
		}
		const float K = T - 2.6f - 0.28f * I, E = Smooth(0, 5, K), A = Pi / 2 + 1.95f * Sway(T, 26, I * 2.4f), D = Mix(35, 150 + 130.f * ((I * 7) % 11) / 11, E);
		return { { D * std::sin(A) * 0.8f + 25, D * std::cos(A), H.Z * 0.5f + Mix(190, 60 + 240.f * ((I * 5) % 13) / 13, E) + 14 * Sway(T, 5, float(I)) }, (6 + 3 * (I % 4)) * Smooth(0, 1.4f, K) * (1 - Smooth(12.8f, 13.8f, T)), I };
	}

	constexpr int Dreams = 48;
	constexpr float DreamAt[] = { 1.8f, 4.6f, 8, 11.2f, 14.8f }; // vase, brisé, ramassé, pont, arme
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
			if (T >= DreamAt[4] && T < 17.6f) return ELine::Weapon;
		}
		if (S == EStep::Gather) return ELine::Pick;
		if (S == EStep::Table) return ELine::GoTable;
		return ELine::None;
	}
}
