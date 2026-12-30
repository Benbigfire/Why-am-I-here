// La distillerie à bonbons : une vieille savonnerie dont on brise la porte. Dedans, des bandits font travailler un petit sorcier
// pris en otage. Ici, le plan et les mouvements, sans Unreal (Outils/ApercuDistillerie le vérifie et le dessine).
//
// La poser sur la grande carte, dans ArcOuestCore.h, pour le quartier en cours : ArcDistillerie::Lay(*this, X, Y, porte, camp).
// - (X, Y) : le milieu de la façade ; elle regarde la caméra, la pièce est derrière (vers +X), à découvert dès qu'on y entre.
// - il faut 10,6 m de large et 9,3 m de profondeur libres ; si un mur du bord passe là, y laisser une ouverture (Border).
// - Y doit finir par 50 (-7650, 1250...) : la grille des chemins a des cases d'un mètre, et l'une d'elles doit tomber au milieu de la porte.
// - porte : un numéro de caisse libre, les trois suivants sont pour les bonbons. camp : un numéro de camp libre. Ils ne changent plus jamais.
#pragma once

#include "ArcMapCore.h"

#include <algorithm>
#include <cmath>

namespace ArcDistillerie
{
	// ----- La pièce. U : de la façade vers le fond ; V : vers la droite. En cm, depuis le seuil. -----
	constexpr float WallU = 42.f, Half = 530.f, Deep = 922.f; // axes des murs
	constexpr float Thick = 42.f;         // leur demi-épaisseur
	constexpr float InU0 = WallU + Thick, InU1 = Deep - Thick, InV = Half - Thick; // ce qui reste dedans
	constexpr float DoorU = 15.f, DoorHalf = 95.f;
	constexpr float Tall = 300.f;

	struct FSpot { float U, V, Yaw; };    // Yaw : 180 regarde la caméra
	constexpr FSpot Cauldron = { 735, -200, 180 }, Hostage = { 752, -48, 180 }, Still = { 745, 330, 180 }, Press = { 330, -400, 90 }, Garland = { 868, -200, 180 };
	constexpr float GarlandZ = 262.f;     // son fil, contre le mur du fond
	constexpr FSpot Ball = { 715, 35, 180 };
	/** Deux bonbons par terre, puis celui que le sorcier donne quand il est libre. */
	constexpr int Floor = 2, Sweets = 3;
	constexpr FSpot Sweet[Sweets] = { { 470, 235, 0 }, { 190, -260, 0 }, { 520, -40, 0 } };
	/** La cheminée, sur la façade : d'où sortent les petits nuages. */
	constexpr float ChimneyU = 260.f, ChimneyV = -340.f, ChimneyZ = 930.f;
	constexpr int Puffs = 4;

	inline bool Inside(float U, float V) { return U > 30.f && U < Deep && std::fabs(V) < Half; }

	template <class FPlanner> void Lay(FPlanner& P, float X, float Y, int Door, int Camp)
	{
		using ArcMap::ETint;
		auto& M = P.M;
		auto Item = [&](const char* Name, float U, float V, float Yaw, float SX, float SY, float SZ, float Z) { M.Quarters[P.Q].Items.push_back({ Name, X + U, Y + V, Z, Yaw, SX, SY, SZ, ETint::Blanc, 0 }); };
		auto Put = [&](const char* Name, float U, float V, float Yaw, float Scale = 1.f, float Z = 0.f) { Item(Name, U, V, Yaw, Scale, Scale, Scale, Z); };
		auto Post = [&](float U, float V, float R, float H) { P.Post(X + U, Y + V, R, H); };
		auto Wall = [&](float U0, float V0, float U1, float V1) { P.Wall({ X + U0, Y + V0 }, { X + U1, Y + V1 }, 260.f); };

		// le sol de la pièce appartient au quartier : il se charge avec lui
		const ArcMap::FRect In{ X, X + Deep, Y - Half, Y + Half, 0 };
		M.Ground.push_back(In);
		M.Quarters[P.Q].Paths.push_back(In);

		// ----- Murs : l'épaisseur est ronde aux bouts, l'ouverture fait la largeur de la porte -----
		for (int s = -1; s <= 1; s += 2)
		{
			Wall(WallU, s * (DoorHalf + Thick), WallU, s * Half);
			Wall(WallU, s * Half, Deep, s * Half);
		}
		Wall(Deep, -Half, Deep, Half);
		for (int i = 0; i < 2; ++i) for (int j = 0; j < 3; ++j) Item("western_parquet", (i + 0.5f) * InU1 / 2, ((j + 0.5f) / 3 * 2 - 1) * InV, (i + j) & 1 ? 180.f : 0.f, InV * 2 / 3 / 400.f, InU1 / 2 / 380.f, 1.f, 0.f);
		const float Side = (InU1 - 10.f) / 3, Back = InV * 2 / 3;
		for (int k = 0; k < 3; ++k)
		{
			for (int s = -1; s <= 1; s += 2) Item(k == 1 && s > 0 ? "western_mur_fenetre" : "western_mur", 10.f + Side * (k + 0.5f), s * InV, s * -90.f, Side / 300.f, 1, 1, 0);
			Item("western_mur", InU1, (k - 1) * Back, 180.f, Back / 300.f, 1, 1, 0);
		}

		// ----- Ce qui remplit la pièce. Le chaudron, l'alambic, la presse et la guirlande bougent : AArcDistillerie les pose -----
		Post(Cauldron.U, Cauldron.V, 88, 110);
		Post(Hostage.U, Hostage.V, 40, 170);
		Post(Still.U, Still.V, 112, 240);
		Post(Press.U, Press.V, 80, 150);
		Put("distillerie_bocaux", 848, -375, 180); Post(835, -430, 60, 190); Post(815, -325, 78, 190); Post(845, -110, 52, 100); // et le recoin derrière le chaudron, où l'on se coincerait
		Put("distillerie_table", 420, 425, -90); Post(370, 425, 62, 95); Post(470, 425, 62, 95);
		Put("distillerie_paillasse", 812, 110, 180); Post(822, 60, 50, 30); Post(822, 150, 50, 30);
		Put("distillerie_robe", 868, 110, 180, 1.f, 272.f);
		Put("distillerie_caisse", 175, 420, -120); Post(175, 420, 58, 80);
		Put("distillerie_caisse", 680, -425, 75); Post(680, -425, 62, 80);
		Put("distillerie_sacs", 170, -410, 130); Post(170, -410, 75, 90);
		Put("distillerie_sirop", 500, -200, 180); Put("distillerie_sirop", 610, 250, 60, 0.7f);
		Put("western_fanal", 620, 440, -90); Post(620, 440, 25, 110);
		M.Quarters[P.Q].Lamps.push_back({ X + 600, Y + 380, 230.f });
		M.Quarters[P.Q].Lamps.push_back({ X + 560, Y - 200, 190.f });

		// ----- La porte, puis ceux qui sont derrière : ils n'existent qu'une fois la porte brisée -----
		P.Crate(Door, X + DoorU, Y, 4);
		P.Foes(Camp, X + 330.f, Y + 10.f, 3, 1, 0, 0);
		M.Camps.back().Door = Door;
		M.Distils.push_back({ Door, Camp, P.Q, { X, Y } });
	}

	// ----- Mouvements -----
	/** La façade se soulève comme le toit d'une maison de poupée quand on entre. K : 0 posée, 1 partie. Rend sa hauteur. */
	inline float Lift(float K) { return 1500.f * K * K * (3 - 2 * K); }
	struct FPuff { float U, V, Z, Size; };
	/** Le nuage I, en forme de bonbon : il sort de la cheminée, gonfle, dérive et fond. */
	inline FPuff Puff(int I, float T)
	{
		const float Life = 6.4f, S = T / Life + float(I) / Puffs, K = S - std::floor(S), Out = std::min(1.f, K / 0.12f) * std::min(1.f, (1 - K) / 0.3f);
		return { ChimneyU + 40.f * std::sin(K * 5.f + I), ChimneyV + 210.f * K * K, ChimneyZ + 420.f * K, Out * (0.55f + 0.75f * K) };
	}
	/** Le bras qui remue le chaudron, en degrés : vers l'avant, puis de côté. */
	inline void Stir(float T, float& Pitch, float& Yaw) { Pitch = 34.f + 9.f * std::sin(T * 2.6f); Yaw = -26.f + 14.f * std::cos(T * 2.6f); }
	/** Il est libre : de petits sauts de joie pendant Joy secondes, en cm. */
	constexpr float Joy = 2.6f;
	inline float Hop(float T) { return T < 0 || T > Joy ? 0.f : 38.f * std::fabs(std::sin(T * 7.25f)) * (1 - T / Joy); }
}
