// Ce que les améliorations et les variantes ajoutent à un sort. Tout à zéro = sort ordinaire.
// Les comportements sont dans ArcPerks.cpp, la liste des améliorations dans ArcUpgrades.cpp.
#pragma once

#include "CoreMinimal.h"

struct FArcPerk
{
	float Echo = 0.f;          // chance que le sort se répète sur un autre ennemi, ailleurs sur la carte
	float Pull = 0.f;          // part de la distance dont les ennemis sont aspirés (0 à 1)

	// Projectile
	int32 Split = 0;           // éclats lancés vers d'autres ennemis à l'impact
	bool bReturn = false;      // revient au lanceur en frappant, et se recharge plus vite
	bool bImplode = false;     // attire les ennemis avant d'exploser
	bool bOrbit = false;       // tourne autour du lanceur
	float PulseRadius = 0.f;   // brûle tout ce qui l'entoure pendant le vol
	float PulseDamage = 0.f;
	float StrikeDamage = 0.f;  // foudre qui tombe sur chaque ennemi touché

	// Éclair
	float Fork = 0.f;          // force d'un second éclair, lancé vers un autre ennemi (1 = autant que le premier)

	// Ennemi tué par ce sort
	float KillBlast = 0.f;     // dégâts de l'explosion
	float KillBlastRadius = 0.f;
	float KillHeal = 0.f;      // vie rendue aux alliés proches
	float FrenzyKill = 0.f;    // secondes de frénésie gagnées, quel que soit le sort qui tue

	// Fin de la charge ou de la zone
	float EndBlast = 0.f;      // berceuse : éclat de chaque dormeur réveillé
	float EndBlastRadius = 0.f;
	float EndBlastStun = 0.f;
	int32 RechargeHits = 0;    // charge : prête aussitôt si elle percute autant d'ennemis
	bool bTrail = false;       // laisse du feu (charge) ou de la foudre (téléportation) sur le trajet

	// Zone
	bool bFollow = false;      // suit le lanceur
	bool bSeek = false;        // poursuit les ennemis
	bool bBastion = false;     // protège les alliés à l'intérieur
	bool bDanceFloor = false;  // fiesta : les ennemis dansent, les alliés ne frappent plus plus fort

	// Soutien
	float Shield = 0.f;        // bouclier donné aux alliés (s)
	bool bShareStatus = false; // les alliés reçoivent aussi l'effet que le lanceur se donne
	bool bRevive = false;
	bool bFromAlly = false;    // écho : c'est l'allié imité qui rejoue son sort, et il gagne du rythme
	float Backwash = 0.f;      // force d'une seconde vague, qui ramène les ennemis
	int32 Charges = 1;         // lancers de suite avant la recharge

	// Mêlée
	float Execute = 0.f;       // force du coup sur un ennemi affaibli (2 = le double) ; 0 = pas de bonus
	float ExecuteAt = 0.35f;   // ... sous cette part de sa vie
	bool bKillReady = false;   // prêt aussitôt s'il tue

	// Harpon
	bool bZip = false;         // c'est le lanceur qui file vers l'ennemi

	// Posture (forme Stance), pendant SelfStatusDur secondes
	float Riposte = 0.f;       // part des dégâts encaissés, rendue autour de soi à la fin
	bool bRiposteHeal = false; // ... ou reprise en vie, sans rien frapper
	float Lure = 0.f;          // les ennemis à cette distance s'en prennent d'abord au lanceur (cm)
	bool bBless = false;       // chaque attaque de base éclate en lumière et soigne autour

	// Clerc soûl (Drunken Master) : le vin de messe. Force, durée, soins et écran : ArcJeuCore.h
	float Drunk = 0.f;         // part du bonus de dégâts reçue quand il est soûl (1 = tout) ; 0 = ce sort n'est pas à boire
	float DrunkDodge = 0.f;    // soûl : chance qu'un coup le rate
	float DrunkKill = 0.f;     // soûl : secondes gagnées par ennemi tué, sans dépasser la durée d'un verre plein

	// Compagnon (forme Spirit)
	float SpiritEvery = 1.2f;  // secondes entre deux gestes

	// Nécromancien
	float KillLife = 0.f;      // part de sa vie rendue au lanceur par ennemi tué
	bool bHeroes = false;      // un héros tombé avant nous se lève avec les serviteurs
	float RiseAgain = 0.f;     // chance qu'un serviteur sacrifié se relève
	bool bDevour = false;      // le sacrifice rend de la vie au lieu d'exploser

	// Pistolero (Split sert aussi à la dynamite : morceaux qui partent après l'explosion)
	int32 Mag = 0;             // balles de plus dans le revolver
	int32 Blasts = 0;          // coups de plus dans le tromblon, et deux plombs
	bool bAkimbo = false;      // un revolver dans chaque main
	float Recoil = 0.f;        // vitesse du recul qui envoie le lanceur en arrière (cm/s)
	bool bReload = false;      // recharge les deux armes
	bool bStick = false;       // dynamite : colle à l'ennemi touché
	bool bRemote = false;      // dynamite : attend une deuxième pression pour exploser
	bool bDuel = false;        // midi pile : une seule balle, pour le plus gros
};
