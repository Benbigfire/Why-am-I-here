// Cadrage du jeu, seul ou à plusieurs, sans aucune dépendance à Unreal : se compile et se vérifie avec g++ seul
// (Outils/VerifCouch). La caméra regarde vers +X, inclinée vers le sol, à mi-chemin entre la vue
// de toute la salle et une vue proche du groupe : jamais d'écran coupé, et tous les héros toujours à l'image.
#pragma once

#include <cmath>

namespace ArcCouchFrame
{
	constexpr float PitchDeg = 32.f;
	constexpr float YawDeg = 0.f;
	constexpr float FovDeg = 55.f;        // horizontal
	constexpr float MarginX = 0.97f;      // part de l'image où la salle tient, de -1 à 1
	constexpr float MarginTop = 0.97f;
	constexpr float MarginLow = 0.84f;    // les sorts et les panneaux des joueurs occupent le bas
	constexpr float Lowered = 0.7f;       // place de la salle quand l'image est plus haute qu'elle : 0 en haut, 1 en bas ; le vide devant elle reste sous les panneaux des joueurs
	constexpr float WallShown = 200.f;    // hauteur visible du mur du fond
	constexpr float Closer = 0.7f;        // 0 : toute la salle ; 1 : la vue proche du groupe
	constexpr float CloseDist = 0.48f;    // recul de la vue proche, en part de celui qui montre toute la salle
	constexpr float HeroPad = 200.f;      // place gardée autour de chaque héros dans la vue proche
	constexpr float HeroHead = 230.f;
	constexpr float HeroSide = 120.f;     // de son centre au bout de son arme : personne n'est coupé par un côté de l'image
	constexpr float BannerLow = 0.84f;    // le bandeau du haut de l'écran descend jusque-là : les têtes restent dessous
	constexpr float HeroRoom = 700.f;     // place gardée autour de chaque héros quand le groupe est entre deux salles

	struct FPoint { float X, Y, Z; };
	struct FFrame { FPoint Center; float Dist; };

	inline float Rad(float Deg) { return Deg * 3.14159265f / 180.f; }

	/** Angle de vue : Pitch, au-dessus de l'horizon ; Yaw, tourné vers la droite. */
	struct FAngle { float Pitch = PitchDeg, Yaw = YawDeg; };

	/** Un point dans l'axe de la caméra : X devant elle, au sol ; Y à sa droite. */
	inline FPoint Turn(const FPoint& P, float Yaw)
	{
		const float C = std::cos(Rad(Yaw)), S = std::sin(Rad(Yaw));
		return { P.X * C + P.Y * S, P.Y * C - P.X * S, P.Z };
	}

	/** Position d'un point à l'écran, de -1 à 1 (droite, haut), pour une caméra à Dist de Center. */
	inline void ToScreen(const FPoint& P, const FFrame& F, float Aspect, float& SX, float& SY, FAngle View = {})
	{
		const float A = Rad(View.Pitch), TanH = std::tan(Rad(FovDeg) * 0.5f);
		const FPoint D = Turn({ P.X - F.Center.X, P.Y - F.Center.Y, P.Z - F.Center.Z }, View.Yaw);
		const float Depth = F.Dist + D.X * std::cos(A) - D.Z * std::sin(A);
		SX = D.Y / (Depth * TanH);
		SY = (D.X * std::sin(A) + D.Z * std::cos(A)) / (Depth * TanH / Aspect);
	}

	/** Le cadrage le plus proche qui montre tous ces points. */
	inline FFrame Fit(const FPoint* P, int N, float Aspect, FAngle View = {})
	{
		FFrame F{ {0, 0, 0}, 2000.f };
		if (N <= 0) return F;
		for (int i = 0; i < N; ++i) F.Center.Z = i ? std::fmin(F.Center.Z, P[i].Z) : P[i].Z;
		const float A = Rad(View.Pitch), S = std::sin(A), C = std::cos(A);
		const float TanH = std::tan(Rad(FovDeg) * 0.5f), Top = MarginTop * TanH / Aspect, Low = MarginLow * TanH / Aspect;
		float X = 0.f, Y = 0.f;
		// À distance donnée, chaque point borne la place de la caméra ; on cherche la plus petite distance où il en reste une.
		auto Try = [&](float Dist)
		{
			float Lo = -1e9f, Hi = 1e9f;
			for (int i = 0; i < N; ++i)
			{
				const FPoint Q = Turn(P[i], View.Yaw);
				const float DZ = Q.Z - F.Center.Z, D0 = Dist - DZ * S, U0 = DZ * C;
				Lo = std::fmax(Lo, Q.X - (Top * D0 - U0) / std::fmax(S - Top * C, 0.0025f)); // sous le haut de l'image ; vue presque à plat, écran peu large : l'horizon y est, et le haut ne borne plus rien
				Hi = std::fmin(Hi, Q.X + (Low * D0 + U0) / (S + Low * C)); // au-dessus du bas
			}
			X = Lo + (Hi - Lo) * Lowered; // Lo : la salle en haut de l'image ; Hi : en bas
			float Y0 = -1e9f, Y1 = 1e9f;
			for (int i = 0; i < N; ++i)
			{
				const FPoint Q = Turn(P[i], View.Yaw);
				const float Wide = TanH * MarginX * (Dist - (Q.Z - F.Center.Z) * S + (Q.X - X) * C);
				Y0 = std::fmax(Y0, Q.Y - Wide);
				Y1 = std::fmin(Y1, Q.Y + Wide);
			}
			Y = (Y0 + Y1) * 0.5f;
			return Lo <= Hi && Y0 <= Y1;
		};
		float Near = 500.f, Far = 40000.f;
		for (int k = 0; k < 24; ++k)
		{
			const float Mid = (Near + Far) * 0.5f;
			(Try(Mid) ? Far : Near) = Mid;
		}
		Try(F.Dist = Far);
		const FPoint Back = Turn({ X, Y, F.Center.Z }, -View.Yaw);
		F.Center.X = Back.X; F.Center.Y = Back.Y;
		return F;
	}

	/** Glisse la vue pour que le plus bas de ces points soit à Edge (0 : milieu, 1 : bord) sous le milieu de l'image : le reste va au paysage, derrière. */
	inline FFrame Lower(FFrame F, const FPoint* P, int N, float Aspect, float Edge, FAngle View = {})
	{
		const float A = Rad(View.Pitch), S = std::sin(A), C = std::cos(A), T = Edge * std::tan(Rad(FovDeg) * 0.5f) / Aspect;
		float X = 1e9f;
		for (int i = 0; i < N; ++i)
		{
			const FPoint Q = Turn(P[i], View.Yaw);
			const float DZ = Q.Z - F.Center.Z;
			X = std::fmin(X, Q.X + (T * (F.Dist - DZ * S) + DZ * C) / (S + T * C));
		}
		const FPoint Back = Turn({ N > 0 ? X : F.Center.X, Turn(F.Center, View.Yaw).Y, F.Center.Z }, -View.Yaw);
		F.Center.X = Back.X; F.Center.Y = Back.Y;
		return F;
	}

	/** Room, avancée vers le groupe. Deux vues de même angle qui montrent un héros le montrent aussi partout entre elles. */
	inline FFrame Near(const FFrame& Room, const FPoint* Heroes, int N, float Aspect, FAngle View = {}, float Tight = CloseDist, float Share = Closer)
	{
		if (N <= 0) return Room;
		float X0 = 1e9f, X1 = -1e9f, Y0 = 1e9f, Y1 = -1e9f;
		for (int i = 0; i < N; ++i)
		{
			X0 = std::fmin(X0, Heroes[i].X); X1 = std::fmax(X1, Heroes[i].X);
			Y0 = std::fmin(Y0, Heroes[i].Y); Y1 = std::fmax(Y1, Heroes[i].Y);
		}
		FFrame Group{ { (X0 + X1) * 0.5f, (Y0 + Y1) * 0.5f, Room.Center.Z }, Room.Dist * Tight };
		auto Shows = [&]()
		{
			for (int i = 0; i < N; ++i) for (int k = 0; k < 8; ++k)
			{
				const FPoint P{ Heroes[i].X + (k & 1 ? HeroPad : -HeroPad), Heroes[i].Y + (k & 2 ? HeroPad : -HeroPad), Heroes[i].Z + (k & 4 ? HeroHead : 0.f) };
				float SX, SY;
				ToScreen(P, Group, Aspect, SX, SY, View);
				if (std::fabs(SX) > MarginX || SY > MarginTop || SY < -MarginLow) return false;
			}
			return true;
		};
		for (int Step = 0; Step < 40 && !Shows(); ++Step) Group.Dist *= 1.04f; // groupe éparpillé : on recule
		if (Group.Dist > Room.Dist) return Room;
		FFrame F = Room;
		F.Center.X += (Group.Center.X - Room.Center.X) * Share;
		F.Center.Y += (Group.Center.Y - Room.Center.Y) * Share;
		F.Dist += (Group.Dist - Room.Dist) * Share;
		return F;
	}

	/** Lève la vue si un héros, au fond ou en haut des marches, passe sous le bandeau ; glisse de côté, puis recule juste assez, si l'un d'eux touche un bord. LowEdge : jusqu'où leurs pieds descendent. */
	inline FFrame UnderBanner(FFrame F, const FPoint* Heroes, int N, float Aspect, FAngle View = {}, float LowEdge = MarginLow)
	{
		if (N <= 0) return F;
		const float A = Rad(View.Pitch), S = std::sin(A), C = std::cos(A), TanH = std::tan(Rad(FovDeg) * 0.5f), T = TanH / Aspect;
		const FPoint From = Turn(F.Center, View.Yaw);
		FPoint To = From;
		// comme dans Fit : à cette distance, chaque tête, chaque pied et chaque côté borne la place de la caméra
		auto Try = [&](float Dist)
		{
			float Lo = -1e9f, Hi = 1e9f, Y0 = -1e9f, Y1 = 1e9f;
			for (int i = 0; i < N; ++i)
			{
				const float QX = Turn(Heroes[i], View.Yaw).X, Foot = Heroes[i].Z - F.Center.Z, Head = Foot + HeroHead, Top = BannerLow * T, Low = LowEdge * T;
				Lo = std::fmax(Lo, QX - (Top * (Dist - Head * S) - Head * C) / (S - Top * C));
				Hi = std::fmin(Hi, QX + (Low * (Dist - Foot * S) + Foot * C) / (S + Low * C));
			}
			To.X = std::fmin(std::fmax(From.X, Lo), Hi);
			for (int i = 0; i < N; ++i)
			{
				const FPoint Q = Turn(Heroes[i], View.Yaw);
				const float Wide = TanH * MarginX * (Dist - (Q.Z + HeroHead - F.Center.Z) * S + (Q.X - To.X) * C) - HeroSide;
				Y0 = std::fmax(Y0, Q.Y - Wide);
				Y1 = std::fmin(Y1, Q.Y + Wide);
			}
			To.Y = Y0 > Y1 ? (Y0 + Y1) * 0.5f : std::fmin(std::fmax(From.Y, Y0), Y1);
			return Lo <= Hi && Y0 <= Y1;
		};
		if (!Try(F.Dist))
		{
			// le recul au plus juste, sans palier : la caméra ne saute pas quand le groupe s'écarte
			float Bad = F.Dist, Good = F.Dist * 1.03f;
			for (int k = 0; k < 40 && !Try(Good); ++k) { Bad = Good; Good *= 1.03f; }
			for (int k = 0; k < 10; ++k)
			{
				const float Mid = (Bad + Good) * 0.5f;
				(Try(Mid) ? Good : Bad) = Mid;
			}
			Try(F.Dist = Good);
		}
		const FPoint Back = Turn({ To.X, To.Y, 0.f }, -View.Yaw);
		F.Center.X = Back.X; F.Center.Y = Back.Y;
		return F;
	}
}
