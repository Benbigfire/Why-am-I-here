// Animation des monstres et des boss : le calcul des poses, sans aucune dépendance à Unreal.
// Ce fichier se compile aussi avec g++ seul (voir Outils/ApercuMonstres) : l'aperçu vidéo utilise donc
// exactement le même code que le jeu. Le branchement dans Unreal est dans ArcMonsterAnim.h.
//
// Repère du personnage : X = devant, Y = sa droite, Z = haut, en centimètres (comme un acteur Unreal).
// Angles en degrés : Pitch > 0 penche vers l'avant, Yaw > 0 tourne vers sa droite, Roll > 0 penche vers sa droite.
#pragma once

#include <vector>

namespace ArcMAnim
{
	/** Même ordre que EArcMonsterKind ; Danseur, à la fin, n'est pas une espèce : c'est le serviteur de la Danse macabre. */
	enum class EKind : unsigned char { Gobelin, Squelette, Armure, Follet, Mutant, Anguille, Ogre, Tentacule, Pieuvre, Dragon, Micacael, Cavalier, Cri, Copie, Peintre, Forgeron, BanditRevolver, BanditFusil, BanditDynamite, Danseur };

	/** Même ordre que les objets visage_* des .glb. */
	enum class EFace : unsigned char { Neutre, Attaque, Touche, Mort, Content, Peur, Nombre };

	enum class EAct : unsigned char
	{
		Aucun,
		Attaque,           // attaque normale du monstre ; l'impact tombe à la fin de l'armement
		Pouvoir,           // l'anguillard lâche un courant dans l'eau (effet immédiat)
		PieuvreInvoque,    // elle lève les bras et fait sortir un tentacule
		PieuvreEncre,      // elle gonfle puis lâche son encre
		PieuvreCrache,     // crachat d'encre
		DragonSouffleCiel, // souffle depuis le ciel
		DragonMorsure,
		DragonQueue,       // tour complet, queue tendue
		DragonSouffleSol,  // souffle en cône au sol
		MicaMerde,         // Micacaël lance ses bombes puantes
		MicaNutella,       // ... ou ses pots de chocolat, tout content
		MicaPoingG,
		MicaPoingD,
		MicaEcrase,        // les deux poings en même temps
		MicaCri,           // il se remplit d'air puis hurle
		MicaMue,           // il gonfle jusqu'à éclater : passage en phase 2 à l'impact
		MicaTourbillon,    // après l'armement, il tourne pendant WhirlTime secondes
		CavCharge,         // le cheval gratte le sol, tête basse, lance couchée ; la charge part à l'impact
		CavConeG,          // coup de lance à gauche
		CavConeD,          // ... à droite, et devant lui quand il est à pied
		CavChute,          // le cheval s'écroule ; à l'impact il a disparu
		CriHurle,          // il prend son souffle, mains sur les joues, puis hurle
		PeintrePinceau,    // grand coup de pinceau
		PeintreMachoire,   // le pinceau dessine un cercle, et claque
		PeintreJet,        // il lève le pinceau et l'abat
		PeintreProtege,    // il peint une bulle autour de lui
		PeintreAnime,      // il puise dans sa palette et lance un jet vers une toile
		PeintreColere,     // il trépigne pendant TantrumTime secondes
		PeintreSaut,       // il prend son élan, saute du balcon ; il touche le sol à l'impact
		PeintrePied,       // coup de pied
		DragonGriffeG,     // grand coup de patte avant, de sa gauche vers le milieu
		DragonGriffeD,
		DragonBalaieG,     // un seul jet qui balaie de droite à gauche pendant BreathTime secondes
		DragonBalaieD,     // ... de gauche à droite
		ForgeBalaieG,      // le marteau balaie devant lui, de sa droite vers sa gauche ; l'impact tombe au milieu du geste
		ForgeBalaieD,      // ... de sa gauche vers sa droite
		ForgeEcrase,       // marteau levé vers le ciel, puis abattu sur un point
		ForgePied,         // il bondit à côté d'un héros et lui met un coup de pied en pleine face
		ForgeEnclume,      // un coup sur l'enclume
		ForgeColere        // la lave lui tombe dessus ; à l'impact il est en feu
	};

	/** Situation des boss (Normal pour tous les autres). */
	enum class EBoss : unsigned char { Normal, Immergee, Surface, Ciel, Plonge, Sol, Monte, Colere, Fatigue, APied };

	/** Durée des tourbillons de Micacaël, la même pour les dégâts et pour l'image. */
	constexpr float WhirlTime = 3.2f;
	/** Souffles de Vorgath : durée du jet au sol et depuis le ciel, et angle qu'il balaie de part et d'autre. */
	constexpr float BreathTime = 1.5f;
	constexpr float SkyBreathTime = 1.1f;
	constexpr float BreathHalf = 43.f;
	/** Durée de la colère du peintre, et temps qu'il passe en l'air à la fin de son saut. */
	constexpr float TantrumTime = 1.9f;
	constexpr float LeapTime = 0.9f;

	/** Le bond du maître de forge : il quitte le sol à LeapFrom de l'armement et retombe à LeapTo. */
	constexpr float ForgeLeapFrom = 0.45f, ForgeLeapTo = 0.86f;

	enum class EPiece : unsigned char
	{
		Racine, Corps, Tete, Machoire, Casserole, Heaume, Couronne,
		BrasG, BrasD, Arme, JambeG, JambeD,
		Cou, JambeAvG, JambeAvD, JambeArG, JambeArD, Queue1, Queue2, Queue3,
		AileG, AileGBout, AileD, AileDBout,
		Milieu, Bout,
		Lunette, Mouches,
		Nombre
	};

	constexpr int NbPieces = int(EPiece::Nombre);
	constexpr int NbFaces = int(EFace::Nombre);

	/** Nom de l'objet dans le .glb (« corps », « bras_g »...). */
	const char* PieceName(EPiece P);
	const char* FaceName(EFace F);

	/** Décalage d'un morceau par rapport à sa position de repos. */
	struct FPieceDelta
	{
		float X = 0.f, Y = 0.f, Z = 0.f;
		float QX = 0.f, QY = 0.f, QZ = 0.f, QW = 1.f;
		float SX = 1.f, SY = 1.f, SZ = 1.f;
	};

	struct FPose
	{
		FPieceDelta Pieces[NbPieces];
		EFace Face = EFace::Neutre;
	};

	struct FInput
	{
		float Dt = 0.f;
		float Speed = 0.f;           // vitesse horizontale, cm/s
		float Turn = 0.f;            // vitesse à laquelle il pivote, degrés/s (dragon)
		bool bInWater = false;
		bool bDead = false;
		bool bFrozen = false;
		bool bStunned = false;
		bool bDancing = false;
		bool bAsleep = false;
		bool bDrunk = false;         // il tangue, la tête lourde
		bool bBurning = false;
		bool bShocked = false;
		bool bTargetInSight = true;  // faux : il s'ennuie et fait ses petites manies
		float HealthPct = 1.f;
		EBoss Boss = EBoss::Normal;
		float GroundDist = 0.f;      // hauteur des pieds au-dessus du sol (chute du dragon à sa mort)
		float WaterLevel = 0.f;      // surface de l'eau par rapport au bas de la capsule (pieuvre)
		bool bFlung = false;         // projeté par une explosion : il culbute, retombe, puis se relève
		bool bAirborne = false;
		float FlungLeft = 0.f;       // secondes avant qu'il soit de nouveau debout
		float FlyX = 0.f, FlyY = 0.f; // vitesse dans son propre repère (avant, droite), cm/s
		float DeathTime = 2.5f;      // durée avant la disparition du corps
		bool bBare = false;          // bandit sans arme : il boxe
		bool bRiding = false;        // bandit à cheval : assis, il suit le dos du cheval
		float SeatZ = 0.f, SeatPitch = 0.f; // le dos du cheval, par rapport au repos
		float Twist = 0.f;           // le buste tourné vers sa cible, les jambes restent sur la selle
float Leap = -1.f;           // saut à bord : secondes depuis le départ, jusqu'un peu après l'arrivée ; < 0 : rien (ArcRideCore.h)
		bool bHighBoard = false;     // vrai : il s'agrippe au bord d'un wagon haut ; faux : il atterrit de justesse
		bool bInCart = false;        // debout dans un chariot lancé : SeatZ et SeatPitch sont ceux du plancher
	};

	/**
	 * Une pose ajoutée par-dessus un geste. At : moment, en parts de l'élan (0 : début, 1 : impact, 2 : fin).
	 * Entre deux poses du même morceau, il passe en douceur de l'une à l'autre ; il part de sa place et y revient tout seul.
	 */
	struct FKey
	{
		float At = 0.5f;
		EPiece Piece = EPiece::Corps;
		float Pitch = 0.f, Yaw = 0.f, Roll = 0.f;
		float X = 0.f, Y = 0.f, Z = 0.f;
		float Size = 1.f;
	};

	/** Ce que Benjamin a changé à un geste (page Animations des paramètres). Tel quel, il ne change rien. */
	struct FStyle
	{
		float Reach = 1.f;    // ampleur du geste
		float Back = 1.f;     // vitesse du retour, après l'impact
		int Face = -1;        // expression pendant le geste ; -1 : celle prévue
		std::vector<FKey> Keys;
	};

	/** Ce geste a-t-il été fait pour ce corps ? */
	bool Belongs(EAct Act, EKind Kind);
	/** Un même corps sait-il faire ces deux gestes ? */
	bool SameOwner(EAct A, EAct B);

	/** Le geste joué à la place d'un autre (Aucun : lui-même), et sa façon. ArcReglages y écrit les choix de Benjamin. */
	struct FGesture { EAct Played = EAct::Aucun; FStyle Style; };
	constexpr int NbActs = int(EAct::ForgeColere) + 1, NbKinds = int(EKind::Danseur) + 1;
	inline FGesture Gestures[NbActs];
	/** L'attaque normale est la même action pour tous les petits ennemis : une façon par espèce. */
	inline FStyle Attacks[NbKinds];
	/** Geste que le boss répète en boucle, pour l'essayer (Aucun : rien). */
	inline EAct Rehearsed = EAct::Aucun;
	inline float RehearsedWindup = 1.f;

	class FAnimator
	{
	public:
		/** Seed : un nombre par individu, pour que deux gobelins ne bougent jamais ensemble. */
		void Init(EKind InKind, unsigned int Seed);
		/** Démarre une action. Windup = temps avant l'impact ; Age = temps déjà écoulé (retard du réseau). */
		void Play(EAct Act, float Windup, float Age = 0.f, const FStyle& InStyle = FStyle());
		/** Coup reçu. Strength de 0 à 1. */
		void Hurt(float Strength);
		void Update(const FInput& In);
		/** Vrai si l'impact de l'attaque en cours tombe dans les Dt prochaines secondes. */
		bool ImpactWithin(float Dt) const;
		const FPose& GetPose() const { return Pose; }

	private:
		struct FSpring
		{
			float X = 0.f, V = 0.f;
			void Step(float Target, float Stiffness, float Damping, float Dt);
		};
		struct FLayer
		{
			float X = 0.f, Y = 0.f, Z = 0.f;
			float Pitch = 0.f, Yaw = 0.f, Roll = 0.f;
			float SX = 1.f, SY = 1.f, SZ = 1.f;
			float PivotZ = 0.f; // hauteur du point autour duquel tourne le morceau
			void Move(float InX, float InY, float InZ) { X += InX; Y += InY; Z += InZ; }
			void Rot(float P, float InYaw, float R) { Pitch += P; Yaw += InYaw; Roll += R; }
			/** Écrase (K < 1) ou étire (K > 1) en gardant le volume, comme de la pâte. */
			void Squash(float K);
			void Scale(float K) { SX *= K; SY *= K; SZ *= K; }
		};
		/** Courbe d'une attaque : Arm monte de 0 à 1 pendant l'armement, Hit claque à 1 à l'impact puis redescend. */
		struct FStrike { float Arm = 0.f; float Hit = 0.f; float After = -1.f; };

		void Simulate(const FInput& In);
		void Evaluate(const FInput& In);
		void Gesture(const FInput& In);
		void Restyle(const FInput& In);
		void Finish();
		FLayer& L(EPiece P) { return Layers[int(P)]; }
		FStrike Strike(EAct Act, float Hold, float Recover) const;
		float Noise(float Speed, float Offset) const;
		float Gag(float Period, float Length, float Offset) const;

		struct FGait { float Stride, Lift, Lean, Bounce, Sway, Twist; };
		void Biped(const FGait& G, float W);
		void HurtLayer(float W, float Power);
		void Melt(const FInput& In, float Length);
		void Breathe(float Amount, float Speed, float W);
		void SimulateFling(const FInput& In);
		void FlingLayer();

		void Gobelin(const FInput& In);
		void Squelette(const FInput& In);
		void Armure(const FInput& In);
		void Follet(const FInput& In);
		void Mutant(const FInput& In);
		void Anguille(const FInput& In);
		void Ogre(const FInput& In);
		void Tentacule(const FInput& In);
		void Pieuvre(const FInput& In);
		void Dragon(const FInput& In);
		void Micacael(const FInput& In);
		void Cavalier(const FInput& In);
		void Cri(const FInput& In);
		void Peintre(const FInput& In);
		void Forgeron(const FInput& In);
		void Bandit(const FInput& In);
		void Boarding(const FInput& In);
		void Danseur(const FInput& In);

		EKind Kind = EKind::Gobelin;
		FPose Pose;
		FLayer Layers[NbPieces];
		EFace Face = EFace::Neutre;

		float Time = 0.f;      // horloge personnelle, décalée par individu
		float Life = 0.f;      // depuis l'apparition
		float SeedA = 0.f, SeedB = 0.f;
		float Phase = 0.f;     // cycle de marche, en tours
		float Move = 0.f;      // 0 immobile, 1 en marche
		float TurnW = 0.f;     // dragon : 1 quand il pivote sur place
		float Dead = -1.f;     // temps depuis la mort, < 0 vivant
		float FallFrom = 0.f;
		EAct Act = EAct::Aucun;
		float ActAge = 0.f, ActWindup = 0.5f;
		FStyle Style;
		bool bNoGag = false;   // pendant la mesure d'un geste : pas de petites manies
		float HurtAge = 100.f, HurtPower = 0.f;
		float StunAge = 0.f, StunW = 0.f, DanceAge = 0.f, DanceW = 0.f, SleepW = 0.f, DrunkW = 0.f, BurnW = 0.f, ShockW = 0.f, Water = 0.f;
		EBoss Boss = EBoss::Normal;
		float BossAge = 0.f;
		float Emerge = 0.f;    // pieuvre : 0 sous l'eau, 1 en surface
		float AirW = 1.f;      // dragon : 1 en vol, 0 posé
		float FlapPhase = 0.f;
		FSpring Hat, HatTilt, HeadLag, Jelly;

		// Corps projeté
		bool bFling = false, bFlingAir = false, bFlingRoll = false; // bFlingRoll : il tourne sur le côté au lieu de basculer
		float FlingAge = 0.f, FlingGround = 0.f; // depuis le départ, depuis la retombée
		float FlingW = 0.f;      // 1 pendant la culbute, revient à 0 quand il se relève
		float FlingRate = 0.f;   // degrés/s, le signe suit la direction du vol
		FSpring FlingTurn;       // angle de la culbute
	};
}
