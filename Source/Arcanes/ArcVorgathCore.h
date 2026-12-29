// Vorgath au sol et ses souffles : où il marche, quelle attaque il choisit, ce que son jet de feu touche et à quoi il ressemble.
// Aucune dépendance à Unreal : Outils/ApercuVorgath joue et filme le combat avec exactement le même code.
//
// Repère Unreal, en centimètres et en degrés : lacet 0 = +X, lacet 90 = +Y.
#pragma once

#include "ArcMapCore.h"
#include "ArcMonsterAnimCore.h"
#include <vector>

namespace ArcVorgath
{
	using ArcMap::FPt;

	// ----- Rythme du combat -----
	inline float GroundTime = 26.f;      // temps au sol : c'est là qu'on le blesse (il y passe les trois quarts du combat)
	inline float SkyMin = 5.f, SkyMax = 7.f;
	inline float TiredMul = 1.3f;        // dégâts reçus à bout de souffle
	constexpr float LandPause = 1.6f;       // le temps d'accourir
	inline float Pause = 1.1f;           // entre deux attaques ; il marche pendant ce temps
	inline float PauseHurt = 0.7f;       // sous la moitié de sa vie

	inline int BlowsInRow = 1;              // coups de gueule, de griffes ou de queue à la suite, avant de souffler
	inline float RowPause = 0.12f;          // entre deux coups d'une même suite

	// ----- Déplacement au sol -----
	inline float WalkSpeed = 330.f;      // un héros court à 560-620
	inline float TrotSpeed = 480.f;      // sa proie est loin
	constexpr float TrotFrom = 900.f;
	constexpr float TurnRate = 100.f;       // degrés par seconde
	constexpr float Body = 200.f;           // rayon de sa capsule
	constexpr float HeadAhead = 300.f, HeadTop = 580.f; // le haut de sa tête, debout : la caméra le garde à l'image
	constexpr float Close = 440.f;          // il s'arrête quand sa gueule touche sa proie

	// ----- Attaques au contact -----
	inline float BiteAhead = 420.f, BiteRadius = 390.f, BiteWarn = 0.8f, BiteRest = 0.6f;
	inline float ClawRange = 832.f, ClawAngle = 110.f, ClawSide = 28.f, ClawWarn = 0.75f, ClawRest = 0.45f;
	inline float TailRadius = 806.f, TailWarn = 1.1f, TailRest = 0.7f;

	// ----- Souffles : un seul jet, qui parcourt toute la zone annoncée -----
	inline float BreathWarn = 1.1f, BreathRest = 1.4f; // après, il reprend son souffle sans bouger : c'est le moment de frapper
	inline float BreathRange = 1625.f, BreathNear = 150.f, BreathAngle = 100.f;
	constexpr float BreathRoom = 460.f;     // il ne crache pas le nez contre un mur
	constexpr float BreathIdle = 1.2f;      // proie hors d'atteinte derrière un obstacle : il crache au lieu d'attendre
	inline float BreathEvery = 7.f, BreathEveryHurt = 5.f;
	inline float SkyWarn = 1.3f, SkyLength = 1400.f, SkyWidth = 442.f;
	inline float LandRadius = 780.f;     // la chute, quand il se pose

	enum class EMove : unsigned char { Rien, Morsure, GriffeG, GriffeD, Queue, BalaieG, BalaieD };

	inline bool IsBreath(EMove M) { return M == EMove::BalaieG || M == EMove::BalaieD; }
	float WarnOf(EMove M);

	/** Différence d'angle ramenée entre -180 et 180. */
	float Turn(float From, float To);

	/** Vrai si une attaque au contact, armée à cette place et dans cette direction, touche ce corps. */
	bool Reaches(EMove M, FPt Here, float Yaw, FPt P, float R);

	struct FBreath
	{
		bool bSky = false;
		FPt From;               // au sol : sa place
		float Yaw = 0.f;        // au sol : milieu de la zone
		float Side = 1.f;       // au sol : 1 = de sa gauche vers sa droite
		FPt A, B;               // dans le ciel : début et fin de la bande
		float Ground = 0.f;     // hauteur du sol

		// Les murs autour, mesurés par Fence : ni l'annonce ni le feu ne passent dans la salle voisine.
		static constexpr int Rays = 40;
		float Reach[Rays + 1];          // au sol : portée du jet, d'un bord de la zone à l'autre (lacets croissants)
		float SideG[Rays + 1], SideD[Rays + 1]; // dans le ciel : demi-largeurs de chaque côté de l'axe, de A à B

		float Warn() const { return bSky ? SkyWarn : BreathWarn; }
		float Sweep() const { return bSky ? ArcMAnim::SkyBreathTime : ArcMAnim::BreathTime; }
		/** Portée au sol dans cette direction. */
		float ReachAt(float Toward) const;
		/** Demi-largeur de la bande du ciel à K (0 à 1) de sa longueur ; Side : -1 ou 1. */
		float SideAt(float K, float Side) const;
		/** Bout du jet, T secondes après le début du feu. */
		FPt End(float T) const;
		/** Le jet a-t-il touché ce corps entre les instants T0 et T1 ? */
		bool Touches(float T0, float T1, FPt P, float R) const;
	};

	/** Mesure les murs autour d'un souffle. À refaire chez chaque joueur : seules sa place et sa direction voyagent sur le réseau. */
	void Fence(FBreath& B, const ArcMap::FMap& Map);
	FBreath GroundBreath(const ArcMap::FMap& Map, FPt Here, float Yaw, EMove Side, float Ground);
	/** Bande au sol qui s'éloigne du dragon, passe par le héros et reste dans la salle. */
	FBreath SkyBreath(const ArcMap::FMap& Map, FPt Here, float Yaw, FPt Hero, float Ground);

	/** Un morceau de l'annonce au sol. Chacun s'efface quand le jet l'a dépassé. */
	struct FMark { bool bChevron, bDark; float X, Y, Yaw, Width, Long, Delay, Life; };
	void Marks(const FBreath& B, std::vector<FMark>& Out);
	/** Annonce d'un coup au contact (morsure, griffes, queue), coupée aux murs de la salle. Faux : aucun mur ne la touche. */
	bool StrikeMarks(const ArcMap::FMap& Map, EMove M, FPt Here, float Yaw, std::vector<FMark>& Out);
	/** Annonce ronde : là où il va se poser. */
	bool RoundMarks(const ArcMap::FMap& Map, FPt Here, float Radius, float Life, std::vector<FMark>& Out);

	/** Annonce en part de tarte, coupée aux murs : pour les autres boss aussi (le maître de forge). */
	bool SliceMarks(const ArcMap::FMap& Map, FPt Here, float Yaw, float Range, float Angle, float Life, std::vector<FMark>& Out);

	/** Un feu laissé au sol, At secondes après le début du jet, une fois qu'il est passé. */
	struct FEmber { FPt P; float R, At; };
	void Embers(const FBreath& B, const ArcMap::FMap& Map, std::vector<FEmber>& Out);

	enum class EPuff : unsigned char { Vif, Orange, Rouge, Langue, Fumee, Nombre };
	/** Un morceau du jet. Vif et Langue : dressés (+Z) dans le sens (Yaw, Pitch), Long fois plus longs ; les autres roulent sur eux-mêmes. */
	struct FPuff { EPuff Kind; float X, Y, Z, Size, Yaw, Pitch, Long; };
	inline bool IsAlong(EPuff K) { return K == EPuff::Vif || K == EPuff::Langue; }
	/** Le jet, T secondes après le début du feu, depuis la gueule. Vide quand tout est retombé. */
	void Jet(const FBreath& B, float T, float MouthX, float MouthY, float MouthZ, std::vector<FPuff>& Out);
	/** Temps que met le feu à retomber une fois la gueule fermée. */
	constexpr float JetFly = 0.3f, JetFade = 0.28f;

	struct FOrder
	{
		FPt Dir;                // où marcher (longueur 0 ou 1)
		float Speed = 0.f;
		float Yaw = 0.f;        // nouvelle direction du corps
		EMove Start = EMove::Rien;
	};

	/** Là où son gros corps tient dans une salle, et d'où l'on va où. */
	struct FGround
	{
		std::vector<FPt> Spots;
		std::vector<int> Grid;  // numéro de l'endroit dans chaque case, -1 s'il n'y tient pas
		std::vector<int> From;  // après Spread : d'où l'on arrive à cet endroit, -1 s'il est hors d'atteinte
		std::vector<int> Queue; // après Spread : les endroits atteints, du plus proche au plus loin

		void Build(const ArcMap::FMap& Map, int Room);
		/** De proche en proche depuis l'endroit le plus près de P. */
		void Spread(FPt P);
	};

	/** Où se poser près de P : jamais dans un recoin d'où il ne pourrait pas sortir en marchant. */
	FPt Landing(const ArcMap::FMap& Map, FPt P);

	/** Le dragon au sol : il se tourne, marche vers sa proie et attaque dès qu'elle est à portée. */
	class FBrain
	{
	public:
		void Land(unsigned Seed);
		/** Étourdi ou gelé : l'attaque en cours est perdue. */
		void Cancel();
		bool IsBusy() const { return Busy > 0.f; }
		/** Il vient de cracher son feu et reprend son souffle. */
		bool IsTired() const { return Busy > 0.f && Busy <= BreathRest && IsBreath(Last); }
		/** SpeedMul : ralentissements. Heroes : tous les héros debout, la proie comprise. */
		FOrder Step(float Dt, FPt Here, float Yaw, FPt Prey, const std::vector<FPt>& Heroes, float Health, float SpeedMul, const ArcMap::FMap& Map);

	private:
		EMove Choose(FPt Here, float Yaw, FPt Prey, const std::vector<FPt>& Heroes, const ArcMap::FMap& Map);
		float Random();
		/** Prochain point à rejoindre pour s'approcher au mieux de sa proie, en contournant les obstacles. */
		FPt Route(FPt Here, FPt Prey, const ArcMap::FMap& Map);

		EMove Last = EMove::Rien;
		float Busy = 0.f, Wait = 0.f, BreathCd = 0.f, Pace = 0.f, GoalCd = 0.f;
		int Row = 0;            // coups déjà donnés dans la suite en cours
		float Idle = 0.f;       // depuis combien de temps il ne peut ni avancer ni frapper
		FPt Goal;
		FGround Ground;
		bool bWalking = true;
		unsigned Rng = 1;
	};
}
