// Animation des quatre héros : calcul pur des poses, sans aucun type d'Unreal.
// Les personnages sont en morceaux séparés, sans squelette : on calcule ici le décalage de chaque morceau
// par rapport à sa position de repos. ArcHeroAnim.h applique ensuite le résultat aux composants du jeu.
// Ce fichier compile seul (g++, clang, MSVC), ce qui permet de vérifier les animations sans ouvrir Unreal.
//
// Repère du héros : X = devant, Y = sa droite, Z = haut, en centimètres. Angles en degrés :
//   P (tangage) > 0 = se penche en avant, W (lacet) > 0 = tourne à droite, R (roulis) > 0 = penche à droite.
#pragma once

#include <string>
#include <vector>

namespace ArcHeroPose
{
	enum EJoint { Racine, Corps, Tete, Visage, BrasG, BrasD, Arme, Bouclier, JambeG, JambeD, NumJoints };
	enum EFace { Neutre, Attaque, Touche, Mort, Content, Peur, NumFaces, FaceAuto = -1 };
	enum EHero { Guerrier, Mage, Clerc, Archer, Necromancien, Musicien, Pistolero, NumHeros };
	/** Styles de mouvement à comparer. Actuel = le jeu tel qu'il est. */
	enum EStyle { Actuel, Moelleux, Nerveux, Comedien, NumStyles };
	enum EEase { Lineaire, Accelere, Freine, Doux, Depasse };

	struct FVec { float X = 0.f, Y = 0.f, Z = 0.f; };
	struct FRot { float X = 0.f, Y = 0.f, Z = 0.f, W = 1.f; };

	/** Décalage d'un morceau. S = écrasement (-) ou étirement (+) à volume à peu près constant. */
	struct FJoint { float X = 0.f, Y = 0.f, Z = 0.f, P = 0.f, W = 0.f, R = 0.f, S = 0.f; };

	/** Pose complète, additionnable. */
	struct FPose
	{
		FJoint J[NumJoints];
		float Pivot = 0.f;   // hauteur autour de laquelle la racine tourne (0 = pieds, 75 = ventre)
		float Shake = 0.f;   // tremblement (cm)
		float Weight = 0.f;  // part de la pose prise par le geste (1 = remplace l'attente et la course)
	};

	struct FKey { float T = 0.f; EEase Ease = Doux; EFace Face = FaceAuto; FPose Pose; };

	struct FClip
	{
		std::vector<FKey> Keys;
		bool bHold = false;       // garde la dernière pose (mort)
		float LegsEnd = 1.e9f;    // avec bUsesLegs : instant où les jambes sont rendues à la course
		bool bUsesLegs = false;   // prend les jambes même en courant (roulade, charge...)
		float Strike = -1.f;      // instant de l'impact, pour la secousse de pâte
		float Duration() const { return Keys.empty() ? 0.f : Keys.back().T; }
		/** Instant de la dernière pose d'élan, juste avant l'impact. */
		float ArmedTime() const;
	};

	/** Ce que le jeu dit au héros à chaque image. */
	struct FInput
	{
		float VelForward = 0.f;   // cm/s, dans le repère du héros
		float VelRight = 0.f;
		float VelUp = 0.f;
		float MaxSpeed = 600.f;
		float TurnRate = 0.f;     // degrés/s, > 0 = vers la droite
		float Health = 1.f;       // 0 à 1
		float Wake = 1.f;         // cinématique d'ouverture : 0 = étendu au sol, 1 = debout
		float Float = 0.f;        // entremonde : il flotte, bras et jambes à la dérive, 0 à 1
		float Raise = 0.f;        // entremonde : il lève lentement son arme, 0 à 1
		bool bBliss = false;      // entremonde : il est bien, il sourit, même endormi
		bool bAirborne = false;
		bool bSwimming = false;
		bool bSinking = false;
		bool bStunned = false;
		bool bDrunk = false;      // il tangue un peu, sans rien perdre de ses gestes
		bool bFrozen = false;
		bool bFrenzy = false;
		bool bGuard = false;      // bouclier levé (guerrier)
		bool bRide = false;       // debout sur son livre volant (nécromancien)
		bool bDead = false;
		// Lus par les nouveaux styles seulement.
		bool bWading = false;     // marche dans l'eau peu profonde
		float Push = 0.f;         // pousse un objet, 0 à 1
		float Edge = 0.f;         // au bord du vide, 0 à 1
		float LookYaw = 0.f;      // direction de ce qui l'intéresse, en degrés, > 0 = à droite
		float LookK = 0.f;        // à quel point ça l'intéresse, 0 à 1
	};

	/** Transformation relative au repos, prête à composer avec le pivot d'un morceau. */
	struct FPart { FVec Loc; FRot Rot; FVec Scale{ 1.f, 1.f, 1.f }; };
	struct FResult { FPart Parts[NumJoints]; EFace Face = Neutre; };

	class FAnimator
	{
	public:
		void Reset(EHero InHero, EStyle InStyle = Actuel);
		/** Lance un geste par l'identifiant de la capacité (« taille », « boule_feu »...). Faux si inconnu.
		 *  Windup > 0 : l'élan est étiré pour que l'impact tombe exactement à cet instant. */
		bool Play(const std::string& Id, float Windup = 0.f);
		/** Coupe le geste en cours. */
		void Stop();
		void Hurt(float Strength);
		/** Toujours fluide : pour le rendu image par image, l'appelant espace ses appels et passe le temps cumulé. */
		const FResult& Update(float Dt, const FInput& In);
		/** Vrai une seule fois à chaque pied posé : à brancher sur le bruit de pas. */
		bool ConsumeStep() { const bool b = bStep; bStep = false; return b; }
		EHero GetHero() const { return Hero; }

	private:
		struct FSpring { float X = 0.f, V = 0.f; void Step(float Target, float Hz, float Damp, float Dt); };

		void Start(const FClip* C, float Blend, bool bFidget);
		void Advance(float Dt, const FInput& In);
		void AddIdle(FPose& O, float K) const;
		void AddMove(FPose& O, const FInput& In, float K) const;
		float ClipTime(float At) const;
		void AddStyleMove(FPose& O, const FInput& In, float K) const;
		void Inertia(FPose& P, const FInput& In, float Dt);
		void AddStates(FPose& O, const FInput& In) const;
		EFace PickFace(const FInput& In, EFace ClipFace) const;
		void Bake(const FPose& P);

		EHero Hero = Guerrier;
		EStyle Look = Actuel;
		FResult Out;
		FPose Last, From, FromLegs;
		const FClip* Clip = nullptr;
		float ClipT = 0.f, ClipWindup = 0.f, BlendT = 1.f, BlendLen = 0.f;
		bool bClipFidget = false, bStruck = false;
		int Combo = 0, FidgetIndex = 0;

		double Time = 0.0;
		float Phase = 0.f, Move = 0.f, Stance = 0.f, StanceHold = 0.f, Idle = 0.f;
		float DirF = 1.f, DirR = 0.f, Air = 0.f, Swim = 0.f, Stun = 0.f, Drunk = 0.f, Guard = 0.f, Ride = 0.f, HurtT = 9.f, LandSpeed = 0.f;
		bool bStep = false, bWasAir = false, bWasDead = false;
		int StepSide = 0;
		FSpring HeadP, HeadW, HeadR, Clay, Turn, Lean;
		// Styles : inertie de chaque morceau, arrêt à l'impact, regard, dérapage.
		struct FChannel { float X = 0.f, V = 0.f, Target = 0.f; } Chan[NumJoints][7];
		float Freeze = 0.f, LookW = 0.f, LookAmount = 0.f, Skid = 0.f, Wade = 0.f, Push = 0.f, Edge = 0.f, OldForward = 0.f, OldRight = 0.f, SideLean = 0.f;
		bool bBigClip = false;
	};

	/** Pivot des morceaux posés directement sur la racine (corps, jambes), en cm dans le repère du héros. */
	FVec RootPivot(EHero Hero, int Joint);
}
