// Trajets de la caméra de l'intro autour des tas de crânes. Sans Unreal : vérifié par Outils/VerifIntro.
// Les tas sont contre les murs, au milieu du décor : chaque trajet est choisi pour que rien ne passe devant l'objectif.
#pragma once

#include "ArcMapCore.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace ArcIntroCore
{
	using ArcMap::FMap;
	using ArcMap::FPt;
	using ArcMap::FSpot;
	constexpr float Pi = 3.14159265f;

	/** Un quart de tour ou moins autour d'un tas : distance et hauteur au début et à la fin, angle parcouru. */
	struct FTurn { float R0, R1, Z0, Z1, Sweep; };
	struct FPath { FSpot From, To; bool bClear = false; };

	/** Ce qui peut boucher la vue : un rond, et sa hauteur au-dessus du sol. */
	struct FBulk { float X, Y, R, H; };

	inline std::vector<FBulk> Bulks(const FMap& M, int Room)
	{
		std::vector<FBulk> Out;
		const float Z = M.RoomZ(Room);
		for (const ArcMap::FPost& P : M.Posts) if (M.RoomAt(P.X, P.Y) == Room) Out.push_back({ P.X, P.Y, P.R + 15, 340 });
		for (const ArcMap::FItem& I : M.Items)
		{
			auto Is = [&](const char* Start) { return !std::strncmp(I.Name, Start, std::strlen(Start)); };
			// au sol ou dans les murs ; les murs sont comptés à part (WallGap)
			if (Is("pave_") || Is("marche") || Is("dalle") || Is("tapis") || Is("medaillon") || Is("os") || Is("nuage") || Is("mur") || Is("palissade")) continue;
			if (M.RoomAt(I.X, I.Y) != Room || std::abs(I.X) > M.Hx + 100 || std::abs(I.Y) > M.Hy + 100) continue;
			const bool bSmall = Is("champignons") || Is("bougies") || Is("pot") || Is("crane");
			const float S = std::max(I.SX, I.SY);
			Out.push_back({ I.X, I.Y, (bSmall ? 45.f : Is("tas_de_cranes") ? 70.f : 150.f) * S, I.Z - Z + (bSmall ? 65.f : Is("tas_de_cranes") ? 100.f : 250.f) * I.SZ });
		}
		return Out;
	}

	/** Place libre autour de l'objectif, en cm ; négative si le tas est caché. */
	inline float Clear(const FMap& M, const std::vector<FBulk>& All, FPt Pile, const FSpot& Eye)
	{
		float Best = M.WallGap(Eye.X, Eye.Y);
		if (M.RoomAt(Eye.X, Eye.Y) != M.RoomAt(Pile.X, Pile.Y)) return -1;
		const float Floor = M.RoomZ(M.RoomAt(Pile.X, Pile.Y)), Dx = Pile.X - Eye.X, Dy = Pile.Y - Eye.Y, L = std::hypot(Dx, Dy);
		for (int i = 0; i < 8; ++i) if (M.FloorAt(Eye.X + Dx * i / 8, Eye.Y + Dy * i / 8) > Floor + 1 || M.WallGap(Eye.X + Dx * i / 8, Eye.Y + Dy * i / 8) < 25) return -1; // des marches, un mur
		for (int a = 0; a < 8; ++a) if (M.FloorAt(Eye.X + 90 * std::cos(a * Pi / 4), Eye.Y + 90 * std::sin(a * Pi / 4)) > Floor) return 0;
		for (const FBulk& B : All)
		{
			const float Off = std::hypot(B.X - Eye.X, B.Y - Eye.Y) - B.R;
			Best = std::min(Best, std::hypot(std::max(0.f, Off), std::max(0.f, Eye.Z - Floor - B.H)));
			if (std::hypot(B.X - Pile.X, B.Y - Pile.Y) < 110) continue; // le tas et ses bougies
			// entre l'objectif et le tas ; vers la fin, ce qui est derrière lui ne gêne plus
			const float T = std::clamp(((B.X - Eye.X) * Dx + (B.Y - Eye.Y) * Dy) / (L * L), 0.f, 1.f);
			const float Side = std::hypot(Eye.X + Dx * T - B.X, Eye.Y + Dy * T - B.Y), Ray = (Eye.Z - Floor) * (1 - T) + 25 * T;
			if (T < 0.95f && Side < B.R + 40 && Ray < B.H) return -1;
		}
		return Best;
	}

	/** Vers où regardent les visages d'un tas, en radians. */
	inline float Face(const FMap& M, FPt Pile)
	{
		for (const ArcMap::FItem& I : M.Items) if (!std::strcmp(I.Name, "tas_de_cranes") && std::hypot(I.X - Pile.X, I.Y - Pile.Y) < 5) return I.Yaw * Pi / 180;
		return Pi;
	}

	/** Le trajet le plus dégagé autour d'un tas, du côté des visages ; on se rapproche s'il n'y a pas la place. */
	inline FPath Around(const FMap& M, FPt Pile, const FTurn& Turn)
	{
		const int Room = M.RoomAt(Pile.X, Pile.Y);
		const float Floor = M.RoomZ(Room);
		const std::vector<FBulk> All = Bulks(M, Room);
		const float Front = Face(M, Pile);
		FPath Best; float BestScore = -1e9f;
		for (float Near : { 1.f, 0.85f, 0.7f, 0.55f }) for (float Arc : { 1.f, 0.6f, 0.25f })
		{
			for (int k = 0; k < 48; ++k) for (int s = -1; s <= 1; s += 2)
			{
				const float Mid = k * 2 * Pi / 48, Half = Turn.Sweep * Arc * s * 0.5f;
				auto Far = [&](float R) { return std::max(R * Near, 290.f); }; // plus près, le tas lui-même boucherait l'image
				auto At = [&](float Angle, float R, float Z) { return FSpot{ Pile.X + std::cos(Angle) * Far(R), Pile.Y + std::sin(Angle) * Far(R), Floor + Z }; };
				const FSpot A = At(Mid - Half, Turn.R0, Turn.Z0), B = At(Mid + Half, Turn.R1, Turn.Z1);
				float Gap = 1e9f;
				for (int i = 0; i <= 12 && Gap > 0; ++i)
				{
					// la caméra va tout droit de A à B
					const float T = i / 12.f;
					Gap = std::min(Gap, Clear(M, All, Pile, { A.X + (B.X - A.X) * T, A.Y + (B.Y - A.Y) * T, A.Z + (B.Z - A.Z) * T }));
				}
				const float Seen = std::min(std::cos(Mid - Half - Front), std::cos(Mid + Half - Front)); // 1 : de face, 0 : de profil
				const float Score = std::min(Gap, 180.f) + 80 * Seen + (Gap >= 90 ? 200 : 0) - (Seen < 0.35f ? 250 : 0);
				if (Score > BestScore) { BestScore = Score; Best = { A, B, Gap >= 90 && Seen >= 0.35f }; }
			}
			if (Best.bClear) break;
		}
		return Best;
	}

	// Les trois plans : au ras des crânes, autour du deuxième tas, puis on s'élève au-dessus du troisième
	constexpr FTurn Turns[3] = { { 560, 300, 60, 45, 0.7f }, { 500, 460, 130, 90, 1.2f }, { 400, 420, 75, 320, 0.5f } };
}
