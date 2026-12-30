// La caméra solo, sans dépendance à Unreal (Outils/ApercuOuest la vérifie avec exactement le même code). Elle suit un seul héros :
// proche et basse quand on se promène, elle glisse du côté où il va ; au combat elle recule, se relève et penche vers les ennemis.
// Elle ne tourne jamais : la carte est dessinée pour être vue de ce côté. Branchement : ArcSoloView.cpp.
// Tout passe par des ressorts sans rebond : ni départ, ni arrêt, ni changement d'avis brusque.
#pragma once

#include "ArcCouchFrame.h"

namespace ArcSolo
{
	using ArcCouchFrame::FPoint;
	using ArcCouchFrame::FFrame;

	// ----- Réglages (cm) -----
	/** Recul en promenade, au combat, et au plus loin quand les ennemis sont dispersés. */
	struct FLens { float Calm, Fight, Most; };
	constexpr FLens Close{ 1600.f, 2150.f, 2550.f }, Wide{ 1950.f, 2350.f, 2600.f };
	constexpr float PitchCalm = 25.f, PitchFight = 32.f; // inclinaison ; 32 : celle de la tour
	constexpr float SeeMost = 3850.f;                    // du point visé aux coins du haut de l'image : plus loin, on verrait un quartier absent. Sur un écran peu large, la vue se relève
	constexpr float Ahead = 30.f;                        // le héros à peine sous le milieu
	constexpr float LeadSide = 260.f, LeadUp = 0.f, LeadDown = 400.f; // place gardée devant lui. Rien vers le fond, où l'on voit déjà loin : au demi-tour, l'image aurait tout ce chemin à refaire
	constexpr float LeadFight = 0.35f;                   // part gardée au combat : on esquive dans tous les sens
	constexpr float FullSpeed = 450.f;                   // à cette vitesse, toute cette place
	constexpr float FoeNear = 1500.f, FoeFar = 2200.f;   // un ennemi compte en entier, ou plus du tout
	constexpr float FoeShare = 0.35f, FoeMost = 340.f;   // jusqu'où l'image penche vers eux
	constexpr float RiseRate = 5.f; // en hauteur, plus doux : les bosses ne secouent pas l'image
	constexpr float FollowRate = 9.f, LeadRate = 2.6f, LeadDownRate = 3.f, FightRate = 2.4f, FoeRate = 2.2f, BackOut = 4.f, BackIn = 1.5f; // vivacité des ressorts

	/** Ressort amorti juste ce qu'il faut. */
	struct FSpring
	{
		float At = 0.f, Speed = 0.f;
		void Set(float To) { At = To; Speed = 0.f; }
		void Step(float Goal, float W, float Dt)
		{
			// solution exacte : le même mouvement à 30 et à 120 images par seconde
			const float D = At - Goal, B = Speed + W * D, E = std::exp(-W * Dt);
			At = Goal + (D + B * Dt) * E;
			Speed = (B - W * (D + B * Dt)) * E;
		}
	};

	/** Du point visé au coin du haut de l'image, au sol. */
	inline float Corner(float Pitch, float Dist, float Aspect)
	{
		const float S = std::sin(ArcCouchFrame::Rad(Pitch)), C = std::cos(ArcCouchFrame::Rad(Pitch)), H = std::tan(ArcCouchFrame::Rad(ArcCouchFrame::FovDeg) * 0.5f), V = H / Aspect;
		const float Fall = S - V * C;
		if (Fall < 0.02f) return 1e9f; // l'horizon
		const float K = Dist * S / Fall;
		return std::hypot(K * (C + V * S) - Dist * C, K * H);
	}
	/** Cette inclinaison, ou juste ce qu'il faut de plus pour ne pas voir trop loin. */
	inline float Lean(float Pitch, float Dist, float Aspect)
	{
		if (Corner(Pitch, Dist, Aspect) <= SeeMost) return Pitch;
		float Bad = Pitch, Good = 60.f;
		for (int k = 0; k < 14; ++k) { const float Mid = (Bad + Good) * 0.5f; (Corner(Mid, Dist, Aspect) <= SeeMost ? Good : Bad) = Mid; }
		return Good;
	}

	struct FView
	{
		FSpring X, Y, Z, LeadX, LeadY, FoeX, FoeY, Fight, Back;
		bool bOn = false;

		/** Hero : ses pieds. VX, VY : sa vitesse. Foes : les ennemis réveillés. Pitch est rempli ici. */
		FFrame Step(const FPoint& Hero, float VX, float VY, const FPoint* Foes, int N, bool bFight, float Aspect, const FLens& Lens, float Dt, float& Pitch)
		{
			// ----- Vers où pencher -----
			const float Speed = std::hypot(VX, VY), Much = Speed > 1.f ? std::fmin(1.f, Speed / FullSpeed) / Speed : 0.f;
			const float Goal = bFight ? 1.f : 0.f, Keep = 1.f - (1.f - LeadFight) * Goal;
			const float GoX = VX * Much * (VX > 0.f ? LeadUp : LeadDown) * Keep, GoY = VY * Much * LeadSide * Keep;
			float SX = 0.f, SY = 0.f, Sum = 0.f;
			for (int i = 0; i < N; ++i)
			{
				const float W = Weight(Hero, Foes[i]);
				SX += (Foes[i].X - Hero.X) * W; SY += (Foes[i].Y - Hero.Y) * W; Sum += W;
			}
			SX *= FoeShare / std::fmax(1.f, Sum); SY *= FoeShare / std::fmax(1.f, Sum);
			const float Long = std::hypot(SX, SY);
			if (Long > FoeMost) { SX *= FoeMost / Long; SY *= FoeMost / Long; }

			if (!bOn)
			{
				// posée d'un coup : début de partie, reprise, téléportation
				bOn = true;
				X.Set(Hero.X); Y.Set(Hero.Y); Z.Set(Hero.Z); LeadX.Set(0.f); LeadY.Set(0.f); FoeX.Set(SX * Goal); FoeY.Set(SY * Goal); Fight.Set(Goal); Back.Set(0.f);
			}
			X.Step(Hero.X, FollowRate, Dt); Y.Step(Hero.Y, FollowRate, Dt); Z.Step(Hero.Z, RiseRate, Dt);
			LeadX.Step(GoX, GoX < 0.f ? LeadDownRate : LeadRate, Dt); LeadY.Step(GoY, LeadRate, Dt);
			FoeX.Step(bFight ? SX : 0.f, FoeRate, Dt); FoeY.Step(bFight ? SY : 0.f, FoeRate, Dt);
			Fight.Step(Goal, FightRate, Dt);

			// ----- L'angle, puis le recul qui montre les ennemis -----
			const float F = std::fmin(1.f, std::fmax(0.f, Fight.At));
			const float P0 = Lean(PitchCalm, Lens.Calm, Aspect), P1 = Lean(PitchFight, Lens.Most, Aspect);
			ArcCouchFrame::FAngle View;
			Pitch = View.Pitch = P0 + (P1 - P0) * F;
			FFrame Out{ { X.At + LeadX.At + FoeX.At + Ahead, Y.At + LeadY.At + FoeY.At, Z.At }, Lens.Calm + (Lens.Fight - Lens.Calm) * F };
			float More = 0.f;
			if (bFight) for (int i = 0; i < N; ++i)
			{
				const float W = Weight(Hero, Foes[i]);
				if (W > More / (Lens.Most - Lens.Fight)) More = std::fmax(More, W * Need(Out, Foes[i], Aspect, View, Lens));
			}
			Back.Step(More, More > Back.At ? BackOut : BackIn, Dt);
			Out.Dist += std::fmax(0.f, Back.At) * F;
			// quoi qu'il arrive, le héros entier à l'image, sous le bandeau et au-dessus des sorts
			return ArcCouchFrame::UnderBanner(Out, &Hero, 1, Aspect, View);
		}

	private:
		static float Weight(const FPoint& Hero, const FPoint& Foe)
		{
			return std::fmin(1.f, std::fmax(0.f, (FoeFar - std::hypot(Foe.X - Hero.X, Foe.Y - Hero.Y)) / (FoeFar - FoeNear)));
		}
		/** Recul à ajouter pour montrer cet ennemi, sans dépasser Most. */
		static float Need(const FFrame& From, const FPoint& Foe, float Aspect, ArcCouchFrame::FAngle View, const FLens& Lens)
		{
			const float Most = Lens.Most - Lens.Fight;
			auto Shows = [&](float More)
			{
				FFrame F = From;
				F.Dist = Lens.Fight + More;
				float AX, AY, BX, BY;
				ArcCouchFrame::ToScreen(Foe, F, Aspect, AX, AY, View);
				ArcCouchFrame::ToScreen({ Foe.X, Foe.Y, Foe.Z + ArcCouchFrame::HeroHead }, F, Aspect, BX, BY, View);
				return std::fabs(AX) < 0.93f && std::fabs(BX) < 0.93f && AY > -ArcCouchFrame::MarginLow && BY < ArcCouchFrame::BannerLow;
			};
			if (Shows(0.f)) return 0.f;
			float Bad = 0.f, Good = Most;
			for (int k = 0; k < 7; ++k) { const float Mid = (Bad + Good) * 0.5f; (Shows(Mid) ? Good : Bad) = Mid; }
			return Good;
		}
	};
}
