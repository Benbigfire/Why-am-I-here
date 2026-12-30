// Les gestes de ceux qu'on surprend en entrant dans un bâtiment du village (ArcMap::FActor) : boire, jouer aux cartes, rire,
// remplir un sac, tenir en joue, dormir, miner un coffre ; puis se figer et nous fixer, ou sursauter. Aucun type Unreal :
// Outils/ApercuVillage dessine les mêmes poses. Les angles sont ceux de UArcModel::Pose : +X devant lui, +Y à sa droite.
#pragma once

#include "ArcMapCore.h"
#include <algorithm>
#include <cmath>

namespace ArcTroupe
{
	using ArcMap::EAct;

	/** Pitch : vers le haut ; Yaw : vers sa droite ; Roll : bascule sur sa droite. F, S, U : devant, à droite, en haut (cm). */
	struct FPart { const char* Name; float Pitch = 0, Yaw = 0, Roll = 0, F = 0, S = 0, U = 0; };
	struct FShow
	{
		FPart Body{ "corps" }, Head{ "tete" }, Left{ "bras_g" }, Right{ "bras_d" }, Hat{ "chapeau" }, FootL{ "jambe_g" }, FootR{ "jambe_d" };
		float Up = 0, Turn = 0; // tout le personnage : monte, tourne
		int Face = 0;           // EArcFace
	};
	enum { FaceNeutre = 0, FaceAttaque = 1, FaceContent = 4, FacePeur = 5 };

	/** Ce qu'il sait de nous. Stare : 0 il ne nous a pas vus, 1 il nous fixe. Gaze : où nous sommes, par rapport à sa place (degrés).
	    Shock : secondes depuis qu'il a sursauté ; < 0 : pas de sursaut. Cheer : la bagarre a commencé sans lui, il encourage. */
	struct FSense { float Stare = 0, Gaze = 0, Shock = -1; bool bCheer = false; };

	inline float Smooth(float A, float B, float X) { const float K = std::clamp((X - A) / (B - A), 0.f, 1.f); return K * K * (3 - 2 * K); }
	/** 0, monte, reste, redescend, 0 : un geste entre A et B, avec des bords de E secondes. */
	inline float Hold(float A, float B, float E, float X) { return Smooth(A, A + E, X) * (1 - Smooth(B - E, B, X)); }
	inline float Loop(float T, float Every) { return T - Every * std::floor(T / Every); }

	/** T : le temps, décalé d'une personne à l'autre pour qu'elles ne bougent jamais ensemble. */
	inline FShow Show(EAct Act, float T, bool bSit, const FSense& Me)
	{
		FShow O;
		const float Breath = std::sin(T * 2.1f);
		O.Body.Pitch = 0.8f * Breath;
		if (bSit)
		{
			O.FootL.F = O.FootR.F = 21; O.FootL.U = O.FootR.U = 4;
			O.FootL.Pitch = 38 + 9 * std::sin(T * 1.7f); O.FootR.Pitch = 38 - 9 * std::sin(T * 1.7f); // les bottes ne touchent pas par terre
		}
		switch (Act)
		{
		case EAct::Cause:
		{
			// il raconte : la main s'agite par phrases, la tête suit
			const float Talk = Hold(0, 3.4f, 0.4f, Loop(T, 5.2f));
			O.Right.Pitch = 8; O.Left.Pitch = Talk * (62 + 24 * std::sin(T * 6.5f)); O.Left.Yaw = Talk * 18 * std::sin(T * 4.1f);
			O.Head.Yaw = 16 * std::sin(T * 0.9f); O.Head.Pitch = Talk * 5 * std::sin(T * 8.3f); O.Body.Roll = 3 * std::sin(T * 1.3f);
			O.Face = FaceContent;
			break;
		}
		case EAct::Boit:
		{
			// une longue gorgée, puis il repose sa chope et s'essuie
			const float C = Loop(T, 5.6f), Sip = Hold(1.f, 3.1f, 0.5f, C), Bang = Hold(3.3f, 3.6f, 0.12f, C);
			O.Left.Pitch = 30 + 72 * Sip - 14 * Bang; O.Left.Yaw = 30 * Sip; O.Left.Roll = 10 * Sip;
			O.Head.Pitch = 20 * Sip + 3 * Breath; O.Body.Pitch += 7 * Sip; O.Head.Yaw = 12 * std::sin(T * 0.7f) * (1 - Sip);
			O.Face = C > 3.2f && C < 4.6f ? FaceContent : FaceNeutre;
			break;
		}
		case EAct::Joue:
		{
			// ses cartes contre lui, un œil sur les autres ; puis il en abat une
			const float C = Loop(T, 4.7f), Lift = Hold(2.6f, 3.5f, 0.3f, C), Slam = Hold(3.3f, 3.8f, 0.1f, C);
			O.Left.Pitch = 48; O.Left.Yaw = 22; O.Right.Pitch = 34 + 66 * Lift - 16 * Slam;
			O.Head.Pitch = -12 + 14 * Lift; O.Head.Yaw = 26 * Hold(0.4f, 1.f, 0.2f, C) - 26 * Hold(1.3f, 2.f, 0.2f, C); O.Body.Pitch += -5 - 5 * Slam;
			O.Face = Slam > 0.3f ? FaceContent : FaceNeutre;
			break;
		}
		case EAct::Soul:
		{
			// il penche, se rattrape trop tard, et un hoquet le secoue
			const float C = Loop(T, 3.3f), Hic = Hold(2.6f, 2.85f, 0.08f, C);
			O.Body.Roll = 11 * std::sin(T * 1.05f); O.Body.Pitch += -7 + 5 * std::sin(T * 0.8f + 1); O.Head.Roll = 14 * std::sin(T * 1.05f - 0.9f); O.Head.Pitch = -9 + 20 * Hic; O.Up += 5 * Hic;
			O.Left.Pitch = 44 + 40 * Hold(0.3f, 1.8f, 0.6f, C); O.Left.Yaw = 20; O.Hat.Roll = 13; O.Hat.Pitch = -6;
			O.Face = FaceContent;
			break;
		}
		case EAct::Rit:
		{
			// plié de rire, puis il reprend son souffle
			const float Laugh = Hold(0, 3.f, 0.35f, Loop(T, 4.2f)), Shake = std::sin(T * 21);
			O.Body.Pitch += Laugh * (9 + 3.5f * Shake); O.Head.Pitch = Laugh * (16 + 5 * Shake); O.Up += Laugh * 2 * std::fabs(Shake);
			O.Left.Pitch = Laugh * 52 + 6; O.Left.Yaw = Laugh * 34; O.Right.Pitch = 14 * Laugh; O.Head.Roll = 5 * std::sin(T * 1.6f);
			O.Face = FaceContent;
			break;
		}
		case EAct::Sac:
		{
			// il se penche, attrape, fourre dans le sac
			const float C = Loop(T, 1.7f), Grab = Hold(0, 0.8f, 0.3f, C), Stuff = Hold(0.8f, 1.6f, 0.25f, C);
			O.Body.Pitch += -13 - 11 * Grab; O.Body.Yaw = 12 * Grab - 16 * Stuff; O.Head.Pitch = -8;
			O.Right.Pitch = 34 + 40 * Grab; O.Right.Yaw = -16 * Stuff; O.Left.Pitch = 40 + 10 * Stuff; O.Left.Yaw = 24;
			O.Face = FaceContent;
			break;
		}
		case EAct::Vise:
		{
			// l'arme à bout de bras ; de temps en temps, il la secoue pour qu'on recule
			const float C = Loop(T, 3.9f), Jab = Hold(2.2f, 2.9f, 0.12f, C) * std::fabs(std::sin(T * 12));
			O.Right.Pitch = 26 + 9 * Jab; O.Right.F = 9 * Jab; O.Left.Pitch = 10; O.Body.Pitch += -5 - 5 * Jab; O.Body.Yaw = 6; O.Head.Roll = 6 * std::sin(T * 0.8f);
			O.FootL.F += 9; O.FootR.F -= 9; O.Face = FaceAttaque;
			break;
		}
		case EAct::Dort:
		{
			// affalé, le chapeau sur les yeux ; il ronfle lentement
			const float Snore = std::sin(T * 1.5f);
			O.Body.Pitch = 15 + 4 * Snore; O.Head.Pitch = -20 + 7 * Snore; O.Head.Roll = 15; O.Hat.Pitch = -24; O.Hat.F = 9; O.Hat.U = -5;
			O.Left.Pitch = -6; O.Left.Roll = -8; O.Right.Pitch = -14; O.FootL.Pitch = O.FootR.Pitch = 48; O.Up += 1.2f * Snore;
			O.Face = FaceNeutre;
			break;
		}
		case EAct::Mine:
		{
			// accroupi, il cale les bâtons contre la porte
			const float C = Loop(T, 2.2f), Push = Hold(0.2f, 1.2f, 0.3f, C);
			O.Up -= 9; O.Body.Pitch = -24 - 7 * Push; O.Head.Pitch = 9; O.Head.Roll = 9 * std::sin(T * 1.1f);
			O.Left.Pitch = 46 + 14 * Push; O.Right.Pitch = 46 + 14 * (1 - Push); O.Left.Yaw = 12; O.Right.Yaw = -12;
			break;
		}
		case EAct::Guette:
			// planté là, il s'ennuie et regarde de tous les côtés
			O.Head.Yaw = 42 * std::sin(T * 0.75f); O.Body.Yaw = 8 * std::sin(T * 0.75f - 0.5f); O.Left.Pitch = 9 + 5 * Breath; O.Body.Roll = 3 * std::sin(T * 0.6f);
			break;
		}

		if (Me.bCheer && Act != EAct::Dort)
		{
			// pas encore de la bagarre : les deux poings en l'air
			O.Left.Pitch = 128 + 20 * std::sin(T * 10); O.Right.Pitch = 128 + 20 * std::sin(T * 10 + 1.6f); O.Left.Yaw = O.Right.Yaw = 0; O.Up += 4 * std::fabs(std::sin(T * 10)); O.Head.Pitch = 8; O.Face = FaceContent;
			return O;
		}
		if (Me.Stare > 0 && (Act != EAct::Dort))
		{
			// il s'arrête net au milieu de son geste, et seule la tête bouge : elle nous suit
			const float S = Me.Stare, Keep = 1 - S;
			const float To = std::clamp(Me.Gaze, -150.f, 150.f), HeadTo = std::clamp(To, -72.f, 72.f);
			for (FPart* P : { &O.Body, &O.Head, &O.Hat }) { P->Pitch *= Keep; P->Yaw *= Keep; P->Roll *= Keep; }
			O.Left.Pitch += (std::min(O.Left.Pitch, 34.f) - O.Left.Pitch) * S; O.Right.Pitch += (std::min(O.Right.Pitch, 26.f) - O.Right.Pitch) * S; O.Left.Yaw *= Keep; O.Right.Yaw *= Keep;
			O.Head.Yaw += HeadTo * S; O.Turn = (To - HeadTo) * S; O.Up *= Keep; O.Body.Pitch += 0.5f * Breath * S;
			O.Face = S > 0.5f ? FaceNeutre : O.Face;
			if (Act == EAct::Soul) { O.Body.Roll = 5 * std::sin(T * 0.9f); O.Hat.Roll = 13; }
		}
		if (Me.Shock >= 0 && Act != EAct::Dort)
		{
			// il bondit sur place, bras en l'air ; puis il se tourne vers nous et serre son arme
			const float J = std::clamp(Me.Shock / 0.42f, 0.f, 1.f), Hands = Hold(-0.1f, 1.f, 0.35f, Me.Shock), Shake = std::sin(T * 38) * Hands;
			O.Up += 34 * 4 * J * (1 - J); O.Left.Pitch = 132 * Hands + 14 * (1 - Hands); O.Right.Pitch = 104 * Hands + 24 * (1 - Hands); O.Left.Yaw = O.Right.Yaw = 0;
			O.Body.Pitch = 10 * Hands; O.Body.Roll = 2 * Shake; O.Hat.U = 13 * Hold(0.05f, 0.5f, 0.2f, Me.Shock);
			O.Turn = std::clamp(Me.Gaze, -180.f, 180.f) * Smooth(0.15f, 0.55f, Me.Shock); O.Head.Yaw = 0; O.Head.Pitch = 6 * Hands;
			O.Face = Hands > 0.4f ? FacePeur : FaceAttaque;
		}
		return O;
	}
}
