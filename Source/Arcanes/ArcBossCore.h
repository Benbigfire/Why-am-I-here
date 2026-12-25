// Les réglages des boss qui n'ont pas de fichier de calcul à eux : la Matriarche, Micacaël, les coups du maître de forge et de sa lave,
// le peintre et ses toiles, les coups de Vorgath. Le reste de la forge est dans ArcForgeCore.h, celui de Vorgath dans ArcVorgathCore.h.
// Aucune dépendance à Unreal.
//
// Ce ne sont pas des constantes : ArcReglages y écrit ce que Benjamin a choisi dans Paramètres du projet > Why Am I Here.
// Une valeur de départ changée ici doit l'être aussi dans ArcReglages.h (Outils/VerifReglages le vérifie).
//
// Temps en secondes, distances en centimètres, dégâts avant la force du boss (ArcBalance::Might).
#pragma once

#include "ArcMonsterAnimCore.h"

/** Premier boss de la tour : Benjamin l'a trouvé trop fort (moins de tentacules côte à côte, moins de flaques de poison). */
namespace Matriarche
{
	constexpr float TentacleGap = 450.f;                // distance entre deux tentacules (son bassin fait 620 de rayon)
	inline float DiveEvery = 5.5f, SurfaceEvery = 8.f;  // entre deux invocations
	inline float SurfaceTime = 9.f, DiveTime = 11.f;    // en surface, on la blesse vraiment
	inline float DiveMul = 0.2f;                        // part des dégâts reçue quand elle est sous l'eau
	inline float KillShare = 0.06f;                     // vie qu'elle perd à chaque tentacule tué : ils sont plus rares, chacun compte plus, sinon le combat s'allonge
	inline float TentacleLife = 50.f;                   // pour un héros seul
	inline float RiseDamage = 18.f;                     // un tentacule qui jaillit sous un héros
	inline int TentaclesAlone = 3;                      // debout en même temps, pour un héros seul
	inline int PerCall = 1;                             // tentacules appelés d'un coup, pour un héros seul
	inline float SpitEvery = 2.f, SpitDamage = 16.f, SpitSpeed = 1200.f;
	inline int SpitCount = 1;                           // crachats à la fois
	inline int PuddleEvery = 3;                         // un crachat sur trois empoisonne et laisse une flaque
	inline float InkEvery = 22.f;
	inline float InkRadius = 200.f, InkTime = 5.f;      // les flaques
	inline float AddsEvery = 28.f;
	inline int AddsMax = 2;                             // renforts en vie au plus
	/** Tentacules debout en même temps : 3 seul, 4 à deux ou trois, 5 à quatre. */
	inline int MaxTentacles(int Heroes) { return TentaclesAlone + Heroes / 2; }
}

namespace Mica
{
	inline float WalkMul = 1.f, FuryWalkMul = 1.45f;    // sa marche ; furieux, il va plus vite
	inline float Pause = 0.8f, FuryPause = 0.35f;       // entre deux attaques

	// ----- « Merde ! » ou « Nutella ! » -----
	inline float NutellaChance = 0.2f;   // une fois sur cinq, c'est du chocolat
	inline float NutellaHeal = 0.15f;    // part de la vie du héros
	inline float QuestionTime = 1.4f;    // « Merde ou Nutella ? » ; furieux, il ne demande plus
	inline float ThrowEvery = 4.5f, FuryThrowEvery = 3.f;
	inline int Bombs = 3, FuryBombs = 5; // pour un héros seul
	inline float BombDamage = 14.f, FuryBombDamage = 18.f;
	inline float StinkRadius = 247.f, StinkTime = 5.f;
	constexpr float ThrowRange = 1100.f; // au-delà, il serait hors de l'écran

	// ----- Les poings -----
	inline int Punches = 2, FuryPunches = 3;            // à la suite ; furieux, le dernier est à deux poings
	inline float PunchWarn = 0.65f, NextPunchWarn = 0.5f, SmashWarn = 0.75f;
	inline float PunchDamage = 22.f, FuryPunchDamage = 26.f, SmashDamage = 32.f;
	inline float PunchRadius = 247.f, SmashRadius = 390.f;

	// ----- Le cri -----
	inline float ScreamWarning = 1.7f;   // assez pour sortir du cercle en courant depuis son centre
	inline float ScreamEvery = 12.f, FuryScreamEvery = 9.f;
	inline float ScreamRadius = 780.f, FuryScreamRadius = 884.f;
	inline float ScreamDamage = 8.f, ScreamStun = 1.2f, FuryScreamStun = 1.6f;

	// ----- La mue et les tourbillons -----
	inline float FuryAt = 0.5f;          // part de vie où il mue
	inline float MoltTime = 2.2f, MoltDamage = 20.f, MoltRadius = 546.f;
	inline float WhirlWarning = 1.f, WhirlEvery = 9.f;
	inline float WhirlRadius = 299.f, WhirlDamage = 14.f;
	inline float WhirlSpeed = 1.8f;      // 540 : un héros qui court (560) lui échappe de peu
	inline float DizzyTime = 2.f, DizzyMul = 1.3f; // ensuite la tête lui tourne : il ne fait rien et prend plus de dégâts
}

/** Dégâts du maître de forge (rythme, portées et phases : ArcForgeCore.h). */
namespace Forgeron
{
	inline float SweepDamage = 24.f, SweepPush = 420.f;
	inline float SlamDamage = 34.f, SlamStun = 1.2f;
	inline float KickDamage = 42.f, KickPush = 1600.f;
	inline float FireMul = 1.35f; // en feu, il frappe plus fort
}

namespace Lave
{
	constexpr float BurnEvery = 0.5f;
	inline float BurnDamage = 9.f;       // à chaque demi-seconde les pieds dedans
	inline float WindDamage = 8.f, WindPush = 900.f;
	inline float FireDamage = 20.f, FirePush = 350.f;
	constexpr float JumpOver = 90.f;     // au-dessus de l'onde, elle passe dessous
}

/** Les toiles du peintre. */
namespace Toile
{
	constexpr float OutTime = 1.4f;      // le temps de sortir de la toile
	constexpr float Bigger = 1.3f;       // Benjamin, 24 décembre : attaques 30 % plus grosses (déjà compté dans les portées)
	constexpr float Faster = 1.2f;       // puis, le soir : le cavalier et le Cri attaquent 20 % plus vite (déjà compté dans les temps)

	// ----- Le cavalier -----
	inline float AimTime = 1.15f / Faster;
	inline float ChargeSpeed = 1250.f;
	constexpr float ChargeMax = 1700.f;
	inline float ChargeWidth = 260.f * Bigger;
	inline float ChargeDamage = 28.f;
	inline float TiredTime = 2.4f / Faster;
	inline int ConesPerCharge = 2;
	inline float CavPause = 0.6f / Faster, FootPause = 0.9f / Faster; // entre deux gestes, à cheval et à pied
	inline float ConeDamage = 20.f;
	inline float ConeRange = 440.f * Bigger;
	inline float ConeAngle = 100.f;
	constexpr float ConeSide = 65.f;     // le cône s'ouvre de ce côté du cheval, en degrés
	inline float ConeWarning = 0.85f / Faster;
	inline float FootAt = 0.5f;          // part de vie où le cheval s'écroule
	constexpr float FallTime = 2.f;
	inline float FootConeRange = 360.f * Bigger;
	inline float FootConeWarning = 0.95f / Faster;
	inline float DizzyChance = 0.25f;    // une fois sur quatre, il s'assomme
	inline float DizzyTime = 2.4f;
	constexpr float TearEvery = 75.f;    // une flaque tous les 75 cm de marche
	constexpr float TearRadius = 100.f;

	// ----- Le Cri -----
	inline float ScreamWarning = 0.95f / Faster;
	inline float ScreamRange = 620.f * Bigger;
	inline float ScreamAngle = 75.f;
	inline float ScreamEvery = 2.8f / Faster;
	inline float ScreamDamage = 18.f;
	// le grand cri : toute la salle est touchée, mais bien moins fort hors du cercle d'alerte
	inline float GreatEvery = 14.f;
	inline float GreatWarning = 1.8f;
	inline float GreatNear = 600.f;
	inline float GreatNearDamage = 24.f;
	inline float GreatFarDamage = 9.f;
	constexpr float GreatReach = 5000.f; // plus grand que n'importe quelle salle
	constexpr float GreatShown = 1900.f; // jusqu'où l'on voit partir les ondes

	// ----- La copie du peintre -----
	// Elle attaque 50 % plus vite : un coup de pinceau toutes les 0,93 s au lieu de 1,4. Les pauses raccourcissent
	// plus que les alertes, sinon personne n'aurait le temps d'esquiver.
	inline float CopyPause = 0.43f;
	inline float CopyPauseLow = 0.2f;    // sous la moitié de sa vie
	inline float BrushWarning = 0.5f;
	inline float BrushRange = 270.f * Bigger;
	inline float BrushAngle = 120.f;
	inline float BrushDamage = 18.f;
	inline float JawWarning = 0.8f;
	inline float JawRadius = 180.f * Bigger; // deux fois la taille d'un joueur, d'un bord à l'autre, avant Bigger
	constexpr float JawRange = 1000.f;
	inline float JawDamage = 12.f;
	inline float JawEvery = 6.5f / 1.5f;
	inline float JetWarning = 1.f;       // compte la demi-seconde où les mâchoires ramènent la proie : il faut encore pouvoir sortir du cercle
	inline float JetRadius = 85.f * Bigger;
	inline float JetDamage = 14.f;
	inline float JetCruel = 30.f;        // la cible est seule et presque morte
	constexpr float JetAlone = 600.f;    // personne à moins de 6 m : elle est seule
	constexpr float JetLow = 0.4f;
	inline float ShieldTime = 5.f;
	inline float ShieldEvery = 15.f;
	// la vague de peinture : elle traverse la salle tout droit, on l'évite sur le côté
	inline float WaveEvery = 9.f;
	inline float WaveWarning = 0.9f;
	inline float WaveSpeed = 1100.f;
	constexpr float WaveMax = 1700.f;
	inline float WaveWidth = 420.f;
	inline float WaveDamage = 45.f;      // demandé tel quel : ni l'étage ni le réglage des boss ne le changent
	inline float WaveShare = 0.03f;      // plus 3 % de la vie maximale de celui qui la prend
	// elle se téléporte sur un héros quand elle perd trop de vie d'un coup
	inline float BlinkShare = 0.15f;
	constexpr float BlinkWindow = 12.f;
	inline float BlinkWarning = 0.7f;
	inline float BlinkRadius = 220.f;
	inline float BlinkDamage = 16.f;
}

namespace Peintre
{
	// ----- Réglages demandés par Benjamin -----
	inline float RiderLife = 2800.f, CriLife = 2800.f;  // les deux tiers de la vie de la pieuvre d'avant, pour un héros seul
	inline float CopyLife = 5880.f;
	inline float OwnLife = 148.f;                       // lui, quel que soit le groupe
	inline int HitMin = 1, HitMax = 3;                  // et des coups de 1 à 3

	// ----- La Foule, pour un héros seul -----
	inline int Goblins = 6, Archers = 2;                // première vague
	inline int Mutants = 1, Wisps = 2, Armors = 2;      // deuxième

	constexpr float HelloTime = 2.2f;
	constexpr float AngryTime = 2.6f;
	constexpr float BetweenWaves = 1.8f;
	constexpr float LeapWarning = 0.9f;
	constexpr float LeapTime = ArcMAnim::LeapTime;
	constexpr float Bigger = 1.3f;                      // ses coups aussi : 30 % plus gros
	constexpr float KickRange = 170.f * Bigger, KickAngle = 70.f;
	constexpr float StrokeRange = 190.f * Bigger, StrokeAngle = 90.f;
	inline float StrikeWarning = 0.5f;
	inline float StrikeRest = 0.7f;
}

/** Dégâts de Vorgath (rythme et portées : ArcVorgathCore.h). */
namespace Vorgath
{
	inline float BiteDamage = 60.f, ClawDamage = 44.f, TailDamage = 41.f;
	inline float BreathDamage = 56.f, SkyDamage = 53.f, LandDamage = 63.f;
	inline float GroundFire = 22.f;                     // par seconde, dans les feux qu'il laisse au sol
	inline float SkyEveryMin = 2.8f, SkyEveryMax = 4.2f; // entre deux souffles du ciel ; 30 % de moins sous la moitié de sa vie
	inline float LandWarn = 1.8f;
	inline float AddsEvery = 22.f;
	inline int Adds = 3;                                // follets appelés d'un coup
}
