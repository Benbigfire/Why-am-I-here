// Le maître de forge : ses décisions, la forme de ses attaques, ses trois changements de phase et la lave de son arène.
// Aucune dépendance à Unreal : Outils/ApercuForge joue et filme le combat avec exactement le même code.
// Tous les réglages du combat sont ici, sauf les dégâts (ArcBossCore.h).
//
// Repère Unreal, en centimètres et en degrés : lacet 0 = +X, lacet 90 = +Y.
#pragma once

#include "ArcMapCore.h"
#include <vector>

namespace ArcForge
{
	using ArcMap::FPt;

	// ----- Phases (demande de Benjamin) -----
	constexpr int Changes = 3;
	inline float PhaseAt[Changes] = { 0.75f, 0.5f, 0.25f }; // part de vie où il part vers son enclume
	constexpr float DamageUntil[Changes] = { 0.f, 0.1f, 0.1f }; // dégâts reçus tant qu'il ne l'a pas frappée : intouchable, puis 90 % de moins
	constexpr int BlowsAt[Changes] = { 1, 1, 3 };               // coups de marteau sur l'enclume
	constexpr float BlowWarn = 1.05f, NextBlow = 0.8f;          // le premier coup, puis les suivants
	constexpr float RageWarn = 1.7f;                            // la lave lui tombe dessus ; à la fin il est en feu
	constexpr float WalkMax = 7.f;                              // au-delà, il frappe d'où il est (jamais bloqué)

	// ----- Lave -----
	inline float LavaLife = 13.f;        // une flaque brûle 13 s, puis refroidit
	inline float LavaEvery = 20.f;       // les bassins jaillissent toutes les 20 s
	inline int DropsPerVat = 4;          // flaques par bassin et par jaillissement
	constexpr float PoolMin = 115.f, PoolMax = 150.f;
	constexpr float DropFlight = 1.5f;      // temps en l'air : c'est aussi l'annonce au sol
	constexpr float VatZ = 44.f;            // surface de la lave dans un bassin plein
	constexpr float CoolTime = 1.4f;        // la croûte noire s'efface
	constexpr float TrailLife = 5.f, TrailR = 92.f; // en feu, ce que chaque attaque laisse par terre
	constexpr int MaxPools = 40;            // brûlantes à la fois ; au-delà, la plus ancienne fige

	// ----- Rythme et déplacement -----
	inline float WalkSpeed = 300.f, FireSpeed = 528.f; // un héros court à 560-620 ; en feu : 455, plus 16 % (demande de Benjamin)
	inline float Pause = 1.0f, FirePause = 0.45f;       // entre deux attaques
	inline float FireRate = 1.12f;                      // en feu, tout son rythme d'attaque accélère encore de 12 % (demande de Benjamin)
	inline float FireHaste() { return 0.72f / FireRate; }  // en feu, ses alertes sont plus courtes
	inline int SweepsInRow = 2;                            // balayages à la suite, un côté puis l'autre
	constexpr float Close = 270.f;
	constexpr float Body = 95.f;
	constexpr float HeadTop = 385.f;                       // le haut de sa tête, flammes comprises : la caméra le garde à l'image

	// ----- Attaques -----
	inline float SweepRange = 572.f, SweepHalf = 78.f, SweepWarn = 1.05f, SweepRest = 0.75f;
	inline float SlamAhead = 340.f, SlamRadius = 300.f, SlamWarn = 1.2f, SlamRest = 1.1f, SlamEvery = 6.5f;
	constexpr float WaveReach = 1066.f, WaveSpeed = 760.f, WaveThick = 70.f;
	inline float KickWarn = 1.15f, KickReach = 273.f, KickRest = 1.1f, KickEvery = 26.f; // super rare
	inline float KickNear = 380.f, KickFar = 1300.f, KickChance = 0.25f;

	// ----- Suivi : pendant qu'il arme son coup, il corrige un peu sa visée, puis elle se fige pour laisser le temps d'esquiver -----
	constexpr float FollowPart = 0.6f;      // part de l'alerte pendant laquelle il suit
	constexpr float FollowTurn = 40.f;      // degrés par seconde
	constexpr float FollowSlide = 160.f;    // le point visé (marteau, coup de pied) glisse de tant de cm par seconde

	enum class EMove : unsigned char { Marche, BalaieG, BalaieD, Ecrase, Pied, VersEnclume, Enclume, Colere };

	inline bool IsSweep(EMove M) { return M == EMove::BalaieG || M == EMove::BalaieD; }
	float WarnOf(EMove M, bool bFire);
	float Turn(float From, float To);

	/** Un coup annoncé : d'où, dans quel sens, et le point visé (marteau, atterrissage du bond). */
	struct FStrike { EMove M = EMove::Marche; FPt Here, At; float Yaw = 0.f; };
	/** Vrai si le coup touche ce corps, à l'instant de l'impact (sans l'onde). */
	bool Reaches(const FStrike& S, FPt P, float R);

	/** L'onde du grand coup : un anneau qui grandit et pousse. */
	inline float WaveRadius(float Age) { return SlamRadius * 0.5f + WaveSpeed * Age; }
	inline float WaveTime() { return (WaveReach - SlamRadius * 0.5f) / WaveSpeed; }
	/** L'anneau est-il passé sur ce corps entre les âges A et B ? */
	bool WaveTouches(FPt At, float A, float B, FPt P, float R);

	/** Un paquet de lave lancé : il part de From, arrive en To après Flight secondes. */
	struct FDrop { FPt From, To; float R, Flight; int Vat; };
	/** Un jaillissement des quatre bassins : une goutte sur quatre vise un héros, les autres se répartissent dans la salle. Rnd : tirage entre 0 et 1. */
	std::vector<FDrop> Spray(const ArcMap::FMap& M, const std::vector<FPt>& Heroes, float (*Rnd)());
	/** Le feu que ses attaques laissent, une fois en flammes. */
	std::vector<FDrop> Trail(const ArcMap::FMap& M, const FStrike& S);

	/** Taille d'une flaque (0 à 1) selon son âge depuis l'impact. */
	float PoolSize(float Age, float Life);

	/** Hauteur d'un paquet de lave en vol, K de 0 à 1 : il monte bien plus haut qu'un héros. */
	inline float DropZ(float K, float FromZ, float ToZ) { return FromZ + (ToZ - FromZ) * K + 4.f * 430.f * K * (1.f - K); }
	/** Remplissage d'un bassin (0 à 1), Age secondes après le premier coup d'enclume ; la lave gonfle quand elle vient de jaillir. */
	float VatLevel(float Age, float SinceErupt);
	/** Largeur de la coulée qui tombe de la gueule (0 : rien). */
	float StreamWidth(float Age, float SinceErupt);
	constexpr float SpoutZ = 236.f; // bas de la gueule, au milieu du bassin

	/** Où il se tient pour frapper l'enclume : derrière elle, face à la salle. */
	FPt AnvilSpot(const ArcMap::FMap& M);

	struct FOrder
	{
		EMove Start = EMove::Marche; // autre que Marche : ce geste commence, l'impact tombe dans Warn secondes
		float Warn = 0.f;
		bool bHit = false;           // l'impact de Strike tombe maintenant
		FPt Goal;                    // où marcher ; Speed = 0 : il reste là
		float Speed = 0.f;
		float Yaw = 0.f;
		bool bLeap = false;          // pendant le bond, sa place est Put
		FPt Put;
		int Blow = 0;                // coup sur l'enclume qui vient de tomber (1, 2, 3), pour le changement Change
		int Change = -1;
		bool bIgnite = false;        // il prend feu maintenant
		bool bErupt = false;         // les bassins jaillissent maintenant
	};

	class FBrain
	{
	public:
		void Reset(unsigned Seed);
		/** Une étape. bPrey : il a une cible. Health : part de vie. */
		FOrder Step(float Dt, FPt Here, float Yaw, bool bPrey, FPt Prey, float Health, const ArcMap::FMap& M);
		/** Étourdi, gelé : le geste est perdu. Sans effet pendant un changement de phase. */
		void Interrupt();

		EMove GetMove() const { return Move; }
		const FStrike& GetStrike() const { return Strike; }
		/** Changements déjà accomplis : 0 à 3. */
		int GetPhase() const { return Phase; }
		bool OnFire() const { return Phase >= Changes; }
		/** Il va vers son enclume ou la frappe : rien ne l'arrête. */
		bool Changing() const { return Move == EMove::VersEnclume || Move == EMove::Enclume || Move == EMove::Colere; }
		/** Dégâts reçus : baisse dès que le seuil est franchi, même s'il finit son geste. */
		float DamageMul(float Health) const { return Changing() ? DamageUntil[Phase < Changes ? Phase : Changes - 1] : Phase < Changes && Health <= PhaseAt[Phase] ? DamageUntil[Phase] : 1.f; }

	private:
		void Begin(EMove M, float Warn, FOrder& O);
		void Follow(float Dt, FPt Here, FPt Prey, const ArcMap::FMap& M);
		void Choose(float Dist, FPt Here, FPt Prey, const ArcMap::FMap& M, FOrder& O);
		float Rnd();

		EMove Move = EMove::Marche;
		FStrike Strike;
		int Phase = 0, Blows = 0, Combo = 0;
		float Age = 0.f, Warn = 0.f, Rest = 0.f, Wait = 1.5f, SlamCd = 4.f, KickCd = 14.f, ErupCd = 0.f;
		bool bHit = false, bLastG = false;
		FPt LeapFrom, LeapTo;
		unsigned S = 1;
	};
}
