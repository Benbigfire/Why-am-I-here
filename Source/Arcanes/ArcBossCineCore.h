// La présentation de chaque boss de la tour, sans aucune dépendance à Unreal : sa taille, le geste où l'image se fige,
// et de quel côté mettre la caméra pour qu'aucun pilier ne passe devant. Les trois plans sont dans ArcCineCore.h (Present).
// Outils/ApercuCine les dessine, et vérifie des centaines de salles.
#pragma once

#include "ArcCineCore.h"
#include "ArcMapCore.h"
#include "ArcMonsterAnimCore.h"

namespace ArcBossCine
{
	struct FRole
	{
		const char* Id;         // son nom dans boss.txt
		float Tall, Far;        // hauteur du haut de sa tête, et recul de la caméra, en cm
		ArcMAnim::EAct Act;     // le geste du troisième plan
		float Windup, Lead;     // son élan ; il commence tant de secondes avant l'arrêt sur image
	};
	/** Même ordre que les étages : AArcArena::Theme(Floor).Kind. */
	constexpr FRole Roles[] = {
		{ "matriarche", 410.f, 760.f, ArcMAnim::EAct::PieuvreInvoque, 1.0f, 0.6f },
		{ "micacael", 320.f, 350.f, ArcMAnim::EAct::MicaCri, 1.7f, 1.9f },
		{ "forge", 400.f, 580.f, ArcMAnim::EAct::ForgeColere, 1.0f, 0.45f },
		{ "peintre", 160.f, 190.f, ArcMAnim::EAct::PeintreJet, 0.8f, 0.5f },
		{ "vorgath", 540.f, 1000.f, ArcMAnim::EAct::DragonSouffleCiel, 1.4f, 0.95f } };

	/** Combien un obstacle de la salle gêne ces plans : 0, rien ne passe devant. */
	inline float Hidden(const ArcMap::FMap& M, const std::vector<ArcCine::FShot>& Shots, const ArcCine::FStar& S)
	{
		float Bad = 0.f;
		for (const ArcCine::FShot& Shot : Shots) for (int k = 0; k <= 4; ++k)
		{
			const ArcCine::FV E = ArcCine::ViewOf(Shot, float(k) / 4.f).Eye;
			const float Dx = S.Feet.X - E.X, Dy = S.Feet.Y - E.Y, Dz = S.Feet.Z + S.Tall * 0.6f - E.Z, Len = std::hypot(Dx, Dy);
			if (Len < 1.f) continue;
			for (const ArcMap::FPost& P : M.Posts)
			{
				if (P.H <= 0.f) continue;
				const float Along = ((P.X - E.X) * Dx + (P.Y - E.Y) * Dy) / Len;
				if (Along < -P.R - 40.f || Along > Len - S.Far * 0.3f) continue;
				const float Off = std::fabs((P.X - E.X) * Dy - (P.Y - E.Y) * Dx) / Len;
				const float Ray = E.Z + Dz * std::max(0.f, Along) / Len - ArcMap::FMap::RoomZ(ArcMap::BossRoom);
				if (P.H < Ray - 40.f || Off > P.R + 30.f + Along * 0.12f) continue;
				Bad += 1.f + (P.R + 60.f) / (Off + 30.f);
			}
			// ni dans un mur, ni derrière lui ; plus haut que les murs, on est libre
			const ArcMap::FRect& R = M.Box[ArcMap::BossRoom];
			if (E.Z - ArcMap::FMap::RoomZ(ArcMap::BossRoom) > 1000.f) continue;
			if (E.X < R.X0 + 60.f || E.X > R.X1 - 90.f || E.Y < R.Y0 + 90.f || E.Y > R.Y1 - 90.f) Bad += 6.f;
		}
		return Bad;
	}

	/** Choisit le côté de la caméra, et tourne un peu le boss s'il le peut (bTurns). S en ressort prêt pour Present. */
	inline float Place(const ArcMap::FMap& M, ArcCine::FStar& S, bool bTurns)
	{
		const float Yaw = S.Yaw;
		ArcCine::FStar Best = S;
		float Least = 1e9f;
		for (const float Turn : { 0.f, 15.f, -15.f, 30.f, -30.f, 45.f, -45.f }) for (const float Side : { 1.f, -1.f })
		{
			if (Turn != 0.f && !bTurns) continue;
			S.Yaw = Yaw + Turn;
			S.Side = Side;
			const float Bad = Hidden(M, ArcCine::Present(S), S) + std::fabs(Turn) * 0.004f;
			if (Bad < Least - 0.001f) { Least = Bad; Best = S; }
		}
		S = Best;
		return Least;
	}
}
