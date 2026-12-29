// Le comportement de groupe des monstres : qui voit qui, qui passe devant, où chacun se place, comment il y va.
// Aucune dépendance à Unreal : se compile avec g++ seul (Outils/ApercuIA), l'essai mesure donc le code du jeu.
//
// Idée : autour de chaque héros, quelques monstres se battent au contact (le premier rang), répartis tout autour ;
// les autres tournent un peu plus loin et prennent la place dès qu'elle se libère ; les tireurs s'étalent en arc.
#pragma once

#include "ArcMapCore.h"
#include <vector>

namespace ArcPack
{
	enum class EMood : unsigned char
	{
		Chasse,    // sait où sont les héros et vient
		Distrait,  // ne les a pas encore vus : flâne près de son arrivée
		Cache      // très rare : reste dans son coin, il faut le trouver
	};

	/** Caractère tiré à la naissance. */
	struct FTemper
	{
		EMood Mood = EMood::Chasse;
		float Speed = 1.f;     // 0,96 à 1,04
		float Nerve = 0.5f;    // 0 prudent, 1 agressif
		float Cooldown = 1.f;  // temps entre deux coups, 0,8 (agressif) à 1,3 (prudent)
		float Side = 1.f;      // côté par lequel il contourne les autres
		float Lane = 0.f;      // -1 à 1 : place dans la largeur du chemin
		float Phase = 0.f;
	};
	FTemper RollTemper(unsigned Seed);

	/** Un héros debout. */
	struct FPrey
	{
		int Id = -1;
		ArcMap::FPt Pos;
		float Shy = 0.f;  // distance ajoutée, moins tentant qu'un autre
		float Lure = 0.f; // leurre, préféré à tous les héros jusqu'à cette distance
	};

	struct FBody
	{
		// ----- à remplir avant Plan -----
		ArcMap::FPt Pos;
		float Yaw = 0.f;       // radians, là où il regarde
		float R = 34.f;
		float Keep = 150.f;    // distance de combat voulue
		bool bRanged = false;
		bool bBusy = false;    // arme un coup, étourdi, gelé : ne change pas de cible
		bool bLeader = false;  // gardien d'étage : toujours au premier rang
		bool bHurt = false;    // déjà blessé : il sait qu'on est là
		bool bCalled = false;  // la partie a besoin de lui : il vient, même s'il n'a rien vu
		FTemper T;

		// ----- décidé par Plan -----
		int Prey = -1;         // Id du héros visé, -1 : aucun
		ArcMap::FPt PreyPos;
		ArcMap::FPt Goal;      // où se tenir
		ArcMap::FPt Push;      // écart aux voisins
		bool bFront = false;   // premier rang
		bool bSpotted = false; // vient tout juste de voir un héros : à lire puis remettre à faux
		float Rest = 0.f;      // recule et laisse sa place pendant ce temps

		// ----- interne -----
		ArcMap::FPt Home, Aim;
		bool bHome = false;
		float Idle = 0.f, Think = 0.f, Alert = -1.f;
		ArcMap::FPt From;      // dernière position où il avançait encore
		float Jam = 0.f;       // depuis quand il n'avance plus
		float Force = 0.f;     // se dégage : ignore les voisins pendant ce temps
	};

	/** Place tout le monde ; une dizaine de fois par seconde suffit. */
	void Plan(const std::vector<FBody*>& Pack, const std::vector<FPrey>& Preys, const ArcMap::FMap& Map, float Time, float Dt);

	/** Direction et allure (0 à 1) du moment. Longueur nulle : il reste où il est. */
	ArcMap::FPt Move(FBody& B, const ArcMap::FMap& Map, ArcMap::FNav& Nav, float Dt);

	/** Il vient de frapper : les prudents cèdent un moment leur place. */
	void Struck(FBody& B);

	/** Rien d'assez haut entre les deux pour arrêter un tir ou un regard. */
	bool Clear(const ArcMap::FMap& Map, ArcMap::FPt A, ArcMap::FPt B);

	/** Coin tranquille, contre un mur et loin des héros, pour un monstre caché. */
	ArcMap::FPt HideSpot(const ArcMap::FMap& Map, const std::vector<FPrey>& Preys, float R, unsigned Seed);
}
