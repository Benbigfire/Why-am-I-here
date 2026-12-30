// La distillerie à bonbons : une vieille savonnerie dont on brise la porte. Dedans, des bandits font travailler un petit sorcier
// pris en otage. Ici, le plan et les mouvements, sans Unreal (Outils/ApercuDistillerie le vérifie et le dessine).
//
// Sur la grande carte, c'est un bâtiment comme les autres (ArcVilleCore.h) : une ligne House(nom, Candy, X, Y, angle, porte, intérieur), et son
// intérieur appelle ArcDistillerie::Lay(I, porte, camp). La façade, les murs, la porte, le terrain plat viennent de FPlanner::House.
// - porte : un numéro de caisse libre, les trois suivants sont pour les bonbons. camp : un numéro de camp libre. Ils ne changent plus jamais.
#pragma once

#include "ArcMapCore.h"

#include <algorithm>
#include <cmath>

namespace ArcDistillerie
{
	// ----- La pièce. U : de la façade vers le fond ; V : vers la droite. En cm, depuis le seuil. -----
	constexpr float Half = 530.f, Deep = 922.f; // demi-largeur, profondeur
	constexpr float DoorU = 15.f;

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

	inline bool Inside(float U, float V) { return U > 0.f && U < Deep && std::fabs(V) < Half; }

	/** FRoom : ArcOuest::FInside. Ses murs et son plancher sont déjà posés. */
	template <class FRoom> void Lay(FRoom& I, int Door, int Camp)
	{
		auto& M = I.P.M;
		auto Post = [&](float U, float V, float R, float H) { I.Post(V, U, R, H); };
		auto Put = [&](const char* Name, float U, float V, float Yaw, float Scale = 1.f, float Z = 0.f) { I.Put(Name, V, U, Yaw - 180.f, Scale, Z); };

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
		for (const auto& L : { I.To(380, 600), I.To(-200, 560) }) M.Quarters[I.P.Q].Lamps.push_back({ L.X + I.P.Ox, L.Y + I.P.Oy, 210.f });

		// ----- Ceux qui sont derrière la porte : ils n'existent qu'une fois la porte brisée -----
		I.Foes(Camp, 10, 330, 3, 1, 0, 0);
		M.Camps.back().Door = Door;
		const auto& H = I.H();
		M.Distils.push_back({ Door, Camp, I.P.Q, H.Door, H.Yaw, H.Z, I.Index });
	}

	// ----- Mouvements -----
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
