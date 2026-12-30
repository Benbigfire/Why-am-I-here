// Les réglages généraux du jeu : ennemis des salles, héros, récompenses et lumière.
// Aucune dépendance à Unreal.
//
// Ce ne sont pas des constantes : ArcReglages y écrit ce que Benjamin a choisi dans Paramètres du projet > Why Am I Here.
// Une valeur de départ changée ici doit l'être aussi dans ArcReglages.h (Outils/VerifReglages le vérifie).
#pragma once

#include "ArcBalanceCore.h"

namespace ArcJeu
{
	// ----- Ennemis -----
	inline float FoesMul = 1.f;            // nombre d'ennemis de toutes les salles
	inline int RoomFoes[5][4] = {};        // nombre exact, étage par étage et salle par salle, pour un héros seul ; 0 : la courbe d'ArcBalance
	inline float AliveMul = 1.f;           // ennemis debout en même temps
	inline float FoeLife = 1.f, FoeDamage = 1.f; // ennemis ordinaires et champions

	// Les bandits de l'Ouest (village et grande carte), en plus de ce qui précède ; ceux du train n'en dépendent pas
	inline float WestLife = 1.35f, WestDamage = 0.85f;
	inline float WestAim = 0.5f;           // 0 : ils tirent presque là où l'on est, comme au train ; 1 : là où l'on sera si l'on court tout droit
	/** De combien de secondes un bandit devance celui qu'il vise. */
	inline float Lead(float Dist, float BulletSpeed, float Aim)
	{
		constexpr float Least = 0.12f;
		return Least + std::max(0.f, Dist / std::max(1.f, BulletSpeed) - Least) * std::clamp(Aim, 0.f, 1.f);
	}

	// ----- Héros et récompenses -----
	inline float HeroLife = 1.f, HeroDamage = 1.f;
	inline float SpellCooldown = 1.f;      // attente entre deux sorts ; l'attaque de base n'est pas concernée
	inline float RoomHeal = 0.4f;          // part de la vie rendue à la fin d'une salle
	inline float RespawnTime = 12.f;       // un héros tombé revient après ce temps
	inline bool bRandomStart = true;       // le deuxième sort de départ est tiré au hasard ; faux : toujours le même, celui de la classe
	// Le clerc qui a le sort « Vin de messe » (Drunken Master), tant qu'il est soûl
	inline float DrunkDamage = 1.8f;       // tous ses dégâts sont multipliés par ce nombre
	inline float DrunkTime = 8.f;          // durée d'un verre (s)
	inline float DrunkHeal = 0.5f;         // part des soins qui lui reste
	inline float DrunkScreen = 0.35f;      // mouvement de l'écran, par rapport à un autre héros soûl
	inline int RoomItems = 1;              // objets par héros à la fin d'une salle

	/** Ennemis de la salle, sans l'ogre qui ferme certaines salles. */
	inline int FoeCount(int Round, int Heroes)
	{
		using namespace ArcBalance;
		const int Room = (Round - 1) % RoundsPerFloor;
		const int Fixed = Room < 4 ? RoomFoes[((Round - 1) / RoundsPerFloor) % 5][Room] : 0;
		const int Count = Fixed > 0 ? Fixed + ArcBalance::FoeCount(Round, Heroes) - ArcBalance::FoeCount(Round, 1) : ArcBalance::FoeCount(Round, Heroes);
		return std::clamp(int(std::lround(Count * FoesMul)), 1, 200);
	}

	/** Ennemis debout en même temps, au plus. Au-delà de 20 la salle est pleine : c'est permis, mais le jeu ralentit. */
	inline int MaxAlive(int Round, int Heroes) { return std::clamp(int(std::lround(ArcBalance::MaxAlive(Round, Heroes) * AliveMul)), 1, 40); }
}

namespace ArcLumiere
{
	/** Augmente à chaque réglage changé : l'arène en cours se remet alors à jour. */
	inline int Version = 0;

	inline float Exposure = 0.f;           // luminosité de toute l'image ; +1 double la lumière
	inline float Moon = 1.f, Sky = 1.f, Torches = 1.f, Fog = 1.f; // multiplient les valeurs de l'étage
	inline float Bloom = 0.75f, Vignette = 0.55f, Saturation = 1.12f;

	struct FEtage
	{
		float Flame[3], MoonColor[3], SkyColor[3], FogColor[3];
		float MoonForce, FogDensity;
	};
	/** Égouts, crypte, forge, galerie, sommet. */
	inline FEtage Etages[5] = {
		{ { 1.f, 0.55f, 0.2f }, { 0.62f, 0.72f, 1.f }, { 0.55f, 0.65f, 0.9f }, { 0.08f, 0.11f, 0.16f }, 3.f, 0.035f },
		{ { 1.f, 0.6f, 0.28f }, { 0.75f, 0.85f, 1.f }, { 0.6f, 0.72f, 1.f }, { 0.25f, 0.32f, 0.45f }, 4.f, 0.05f },
		{ { 1.f, 0.4f, 0.1f }, { 1.f, 0.72f, 0.58f }, { 0.6f, 0.42f, 0.36f }, { 0.25f, 0.09f, 0.04f }, 3.f, 0.03f },
		{ { 1.f, 0.62f, 0.27f }, { 0.7f, 0.65f, 1.f }, { 0.6f, 0.55f, 0.85f }, { 0.12f, 0.09f, 0.16f }, 3.f, 0.03f },
		{ { 1.f, 0.5f, 0.18f }, { 0.7f, 0.8f, 1.f }, { 0.5f, 0.62f, 1.f }, { 0.12f, 0.17f, 0.3f }, 5.f, 0.02f },
	};
}
