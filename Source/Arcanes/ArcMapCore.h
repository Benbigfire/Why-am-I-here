// Génération des étages : le plan, les obstacles, le décor et les chemins, sans aucune dépendance à Unreal.
// Se compile aussi avec g++ seul (voir Outils/ApercuMap) : les vérifications et les images d'aperçu utilisent
// donc exactement le même code que le jeu. ArcArena ne fait que poser dans le monde ce qui est décrit ici.
//
// Repère Unreal, en centimètres : +X = haut de l'écran, +Y = droite de l'écran.
// Un étage est une suite de salles rectangulaires, chacune fermée par ses propres murs : 4 combats, le boss, puis la
// salle du marchand et du grand escalier. On passe de l'une à l'autre par une petite porte, tout le groupe d'un coup ;
// on ne voit jamais que la salle où l'on est (FItem::Room). Chaque salle a la forme de l'écran, pour que la caméra la montre en entier d'aussi près
// que possible (ArcCouchFrame.h). Elle est plate et presque vide au milieu ; l'eau y est une marche de 24 cm plus bas où l'on a pied partout.
#pragma once

#include <vector>

namespace ArcMap
{
	/** L'anneau de ciel de la grande carte (desert_ciel) : agrandissement en large et en haut, hauteur de son pied. L'entremonde le ferme par le dessus avec ces mêmes nombres. */
	constexpr float SkyWide = 2, SkyTall = 1.6f, SkyFoot = -2500;

	constexpr int N = 84;               // cases par côté
	constexpr float Cell = 100.f;       // côté d'une case
	constexpr int Floors = 5;           // étages de la tour, du fond des égouts jusqu'au dragon
	constexpr int Fights = 4;           // salles de combat avant celle du boss
	constexpr int BossRoom = Fights;
	constexpr int StairRoom = Fights + 1;
	constexpr int Rooms = Fights + 2;
	constexpr float StepH = 80.f;       // d'une salle à la suivante
	constexpr float GrandRise = 240.f;  // du pied du grand escalier à son palier
	constexpr float Half = N * Cell / 2;
	constexpr float WaterZ = -10.f;     // surface, sous le sol de la salle
	constexpr float BedZ = -24.f;       // fond : une petite marche, on entre et on sort en marchant (50 cm bloqueraient)

	enum class ECell : unsigned char { Vide, Sol, Eau, Pont };
	enum class ETint : unsigned char { Blanc, Pierre, Mousse, Argile, Metal, Sombre, Brume };
	enum class EKind : unsigned char { Egouts, Crypte, Forge, Galerie, Sommet, Train, Village, Ouest, Entremonde };
	/** Numéro d'étage de l'attaque du train : hors de la tour, une seule salle, la 0 (ArcTrainCore.h). */
	constexpr int TrainFloor = 100;
	/** Le village western d'où part le train : une rue (salle 0) et cinq bâtiments (ArcVillageCore.h). */
	constexpr int VillageFloor = 101;
	/** La grande carte de l'Ouest, en quartiers : une seule salle, la 0, bien plus grande que la grille des cases (ArcOuestCore.h). */
	constexpr int OuestFloor = 102;
	/** Le passage entre la tour et le désert : un petit plateau rond au milieu des vagues (ArcEntremondeCore.h). */
	constexpr int EntremondeFloor = 103;
	inline EKind KindOf(int Floor) { return Floor == EntremondeFloor ? EKind::Entremonde : Floor == TrainFloor ? EKind::Train : Floor == VillageFloor ? EKind::Village : Floor == OuestFloor ? EKind::Ouest : EKind(((Floor < 1 ? 1 : Floor) - 1) % Floors); }

	/** Z ne sert qu'au train, où deux étages se superposent : la hauteur des pieds. Partout ailleurs, 0. */
	struct FPt { float X = 0, Y = 0, Z = 0; };
	struct FSpot { float X, Y, Z; };
	struct FRect { float X0, X1, Y0, Y1, Z = 0; }; // Z : sol de la salle

	constexpr int ByPlace = -1, Always = -2;
	/** Un modèle du décor. Yaw = direction vers laquelle il regarde. Room : la salle d'où on le voit (ByPlace : celle où il est posé ; Always : toutes). */
	struct FItem { const char* Name; float X, Y, Z, Yaw, SX, SY, SZ; ETint Tint; int Room = ByPlace; };

	/** Obstacle rond (pilier, brasero, caisse) : on glisse autour, rien ne reste accroché dans un angle. */
	struct FPost { float X, Y, R, H; };

	/** Mur droit entre deux points, d'épaisseur 2 T et de hauteur H. Bas : on tire par-dessus, on ne le franchit pas. */
	struct FWall { FPt A, B; float T, H, Z; bool bShared = false; short Passage = -1, House = -1; }; // H : au-dessus de Z ; bShared : entre deux salles, chacune y pose ses propres pierres ; Passage : ce mur n'existe plus quand FMap::Passages[Passage] est ouvert ; House : mur de FMap::Houses[House]
	constexpr float ShotH = 120.f;      // plus haut que cela, un mur ou un pilier arrête les tirs

	/** Morceau du mur d'une salle : Long de large, haut de H au-dessus de Z. bShared : sur une cloison, il ne compte que pour ceux qui sont dans Room. */
	struct FRim { FPt C; float Yaw, H, Long, Z; int Room; bool bShared; };

	/** Volée de marches : part de Foot vers Dir (unitaire), monte de Z0 à Z1. */
	struct FRamp { FPt Foot, Dir; float Len, Side, Z0, Z1; float Flat = 0; }; // Flat : palier tout en haut

	/** Petite porte par où l'on quitte une salle, sur la face de son mur. Yaw : vers la salle. Front : où se tenir pour la passer. */
	struct FGate { FPt P; float Yaw, Z; FPt Front; };
	constexpr float GateR = 230.f;      // devant la porte : tout un groupe de quatre y tient

	constexpr float VatR = 205.f;       // rayon d'un bassin de lave, rebord compris

	/** Place contre la face d'un mur, tournée vers la salle : le balcon et les toiles du peintre. */
	struct FCanvas { float X = 0, Y = 0, Yaw = 180, Z = 0; };

	/** Quelqu'un qui vit là, sans jouer aucun rôle dans les combats (ArcGens). Out : jusqu'où il avance quand l'endroit est libéré ; égal à P, il ne bouge pas.
	    bLow : derrière un comptoir, debout sur une caisse (GuestStep) ; il se baisse de GuestDuck pendant le combat, au lieu de se tasser. */
	struct FGuest { const char* Model; FPt P, Out; float Yaw; int Room; bool bLow; int Cell = -1; }; // Cell : enfermé dans cette cellule du shérif
	constexpr float GuestStep = 32.f, GuestDuck = 46.f;

	/** Ce que quelqu'un est en train de faire quand on entre (les gestes sont dans ArcTroupeCore.h). */
	enum class EAct : unsigned char { Cause, Boit, Joue, Soul, Rit, Sac, Vise, Dort, Mine, Guette };
	/** Quelqu'un d'une mise en scène (ArcTroupe). Foe : l'ennemi qui prend sa place quand le combat commence (0 revolver, 1 fusil, 2 dynamite), ou -1.
	    Z : la hauteur où il est assis ; 0, il est debout. */
	struct FActor { const char* Model; FPt P; float Yaw, Z; int Room; EAct Act; int Foe; };
	/** Une table ronde ou un billard : le centre, l'angle, et la hauteur du dessus. */
	struct FTable { FPt P; float Yaw = 0, Top = 0; };

	/** Objet à briser, rangé contre un mur. Kind : ArcCasse::EKind (ArcCasseCore.h). */
	struct FBreak { float X, Y, Z, Yaw; int Kind; };
	/** Cage pendue au plafond, devant le mur du fond : elle ne passe devant personne. Z : son crochet. Model : 1 ou 2. */
	struct FHang { float X, Y, Z, Yaw, Scale; int Model; };
	constexpr float CageTall = 360.f, CageH = 136.f; // du crochet au toit de la cage, puis jusqu'en bas (Art/source/casse.py)

	// ----- La grande carte (ArcOuestCore.h) -----
	/** Un quartier : son terrain, les passages dessinés avec lui, et ce qu'on y voit, qui ne se charge que près du héros. In : où l'on y arrive. */
	struct FQuarter { const char* Id = ""; FRect Box{}; FPt In; std::vector<FRect> Paths; std::vector<FItem> Items; std::vector<FPt> Lamps; int Crowd = 0; }; // Crowd : passants autour du héros, 8 au plus
	/** Une caisse à briser. Id : gardé par la sauvegarde, jamais changé, propre à son quartier. */
	struct FStash { int Id, Quarter; FPt P; float Yaw; int Kind; float Wide = 1.f; }; // Wide : une porte plus large que d'habitude
	/** Un reste de pâte (ArcPateCore.h), dehors ou dans un bâtiment. Id : propre à son quartier, jamais changé. Balls : ce qu'il rend, une couleur par boule. */
	struct FClay { int Id, Quarter; FPt P; bool bBig; int Num; int Balls[3]; };
	/** Une arme à ramasser, posée dans un bâtiment. Shape : un nom de forme d'ArcTableCore.h. Id : comme pour un reste. */
	struct FRelic { int Id, Quarter; FPt P; float Yaw; const char* Shape; };
	/** Un groupe d'ennemis qui vit là. Id : comme pour une caisse. */
	struct FCamp { int Id, Quarter; FPt P; int Revolvers, Rifles, Bombers, Bones; int Door = 0; }; // Door : le numéro de la porte à briser avant qu'il existe, 0 : aucune
	/** Une distillerie (ArcDistillerieCore.h). P : le seuil, Z : son sol, Yaw : où regarde la façade, House : sa place dans Houses. Door, Camp : ses numéros dans la sauvegarde ; ses bonbons suivent celui de la porte. */
	struct FDistil { int Door, Camp, Quarter; FPt P; float Yaw, Z; int House; };
	/** Une cellule de la grande carte : des prisonniers, une grille que le héros ouvre une fois leurs geôliers battus (ArcPrison.h). Id : gardé par la
	    sauvegarde, comme pour une caisse. Camp : leurs geôliers, dans le même quartier. House : le bâtiment, dans Houses. Gate : le milieu de la grille,
	    au sol. Out : où va chacun, une fois sorti. */
	struct FCaptive { const char* Model; FPt P, Out; };
	struct FJail { int Id, Camp, Quarter, House; FPt Gate; float Yaw, Z; std::vector<FCaptive> Captives; };
	/** Ce que quelqu'un fait toute la journée, sans quitter sa place : jouer du piano (assis devant), prêcher. */
	enum class EHabit : unsigned char { Rien, Piano, Preche };
	/** Un cours d'eau peu profond de la grande carte : son milieu, sa demi-largeur, la hauteur de l'eau. */
	struct FRiver { std::vector<FPt> Line; float Half, Z; };
	/** Quelqu'un à qui parler (ArcParole.h). Id : son nom dans les textes. Model : celui d'Art/, ou un bandit s'il n'est pas importé. */
	struct FFolk { const char* Id; const char* Model; int Quarter; FPt P; float Yaw; EHabit Habit = EHabit::Rien; };
	/** Quelqu'un que le jeu pose lui-même, seulement à certains moments (ArcSage.h) : les quêtes le connaissent, sa place reste libre. */
	struct FErrant { const char* Id; FPt P; };
	/** La quête du sage caché (ArcSageQueteCore.h). Meet : où on le croise ; House : la tête de pierre, dans Houses ; Stands, Halves : les socles et les
	    moitiés, dans l'ordre des morceaux. */
	struct FSage { FPt Meet, Home; int House = -1; FPt Stands[3], Halves[3][2]; };
	/** Une place où un passant vient faire quelque chose (ArcPassantCore.h) : prier sur un banc, fleurir une tombe. P, Yaw : où il se tient ; Rise : hauteur
	    du siège, 0 debout. From : d'où il s'y glisse, un endroit où l'on marche. House : dans Houses, ou -1 dehors. */
	enum class EPlace : unsigned char { Priere, Tombe };
	struct FPlace { EPlace Kind; int Quarter, House; FPt P, From; float Yaw, Rise; };
	/** Un endroit fermé tant qu'on ne l'a pas ouvert : une porte à briser, ou un ravin où construire un pont. De A à B : la largeur de la porte, ou
	    la longueur du pont. Half : demi-épaisseur de la porte, ou demi-largeur du pont. Z : le sol, ou le tablier. Id : gardé par la sauvegarde, comme pour
	    une caisse ; celui d'une porte est aussi celui de sa caisse (FStash). bOpen change en jeu (AArcArena::OpenPassage). */
	enum class EPassage : unsigned char { Porte, Pont };
	struct FPassage { int Id, Quarter; EPassage Kind; FPt A, B; float Half, Z; bool bOpen = false; };
	/** Un bâtiment où l'on entre à pied, sans changer d'endroit. Door : le milieu de la façade, au sol. Yaw : où elle regarde (180 : vers la caméra).
	    Front : le modèle vu du dehors, caché quand on est dedans, aplati quand il cache le héros. Items : l'intérieur, visible seulement quand on y est. */
	struct FHouse { const char* Id; int Quarter; FPt Door; float Yaw, Wide, Deep, High, Z; const char* Front; float SX, SY, SZ, DoorU; int Passage = -1; std::vector<FItem> Items; };
	/** Une cave : une pièce de Houses, sans façade, posée loin de la ville, et de la même taille que le bâtiment d'en haut (Top) : l'échelle est donc
	    exactement sous la trappe. Id : gardé par la sauvegarde, neuf dans son quartier, comme une caisse. Trap, Foot : la trappe et le pied de l'échelle.
	    Name : ce que dit le bandeau. Up, Down : où se tient le héros à côté de l'une et de l'autre. */
	struct FCellar { int Id, Quarter, Top, House; FPt Trap, Foot, Up, Down; const char* Name; };
	/** Un endroit qui a un nom : les quêtes y posent un objet, quelqu'un ou des ennemis (ArcQueteCore.h). Id : jamais changé. */
	struct FLieu { const char* Id; const char* Name; int Quarter; FPt P; };
	/** Pour la carte que l'on ouvre (ArcCarteCore.h) : l'icône d'un bâtiment ou d'un lieu, ou un secret qu'elle ne montre pas avant qu'on l'ait trouvé. Id : le leur. */
	struct FNote { const char* Id; const char* Icon; bool bSecret; };
	/** Les obstacles et les murs proches d'une case de quatre mètres. */
	struct FNear { std::vector<short> Posts, Walls; };

	struct FMap
	{
		ECell Cells[N][N];
		EKind Kind = EKind::Egouts;
		float Hx = 0, Hy = 0;          // demi-côtés intérieurs de la tour
		float Cut = 0;                 // coins coupés de la tour, en biais
		FRect Box[Rooms];              // les salles : elles pavent la tour, d'axe en axe des cloisons
		std::vector<FRect> Decks;      // train : les étages des galeries, au-dessus d'un plancher
		bool bQuay = false;            // train : en gare, un quai longe le côté du fond ; QuayY : son milieu
		float QuayY = 0;
		int Only = -1;                 // salle fermée : Safe ne sort plus de là (-1 : toutes ouvertes)
		std::vector<FWall> Inner;      // cloisons entre les salles, sans passage
		std::vector<FRim> Rim;
		std::vector<FPt> Windows;      // clair de lune sous les grillages
		std::vector<FItem> Items;
		std::vector<FPost> Posts;
		std::vector<FPt> Metal;        // relais de foudre (déjà dans Posts)
		std::vector<FPt> Fires;        // braseros (déjà dans Posts)
		std::vector<FPt> Candles;
		std::vector<FPt> Oil, Piles, Spawns;
		std::vector<FPt> WaterSpawns;  // vide là où il n'y a que des fontaines
		std::vector<FRect> Ground, Water, Bridges;
		std::vector<FRamp> Ramps;
		std::vector<FBreak> Breaks;    // caisses, tonneaux, vases, urnes : dans les salles de combat seulement
		std::vector<FHang> Hangs;
		std::vector<FGuest> Guests;     // village : les citoyens et les shérifs
		std::vector<FActor> Cast;      // village : ceux qu'on surprend en entrant dans un bâtiment
		std::vector<FTable> Tables;    // les tables rondes du saloon
		FTable Billard;                // sa longueur suit l'axe X du modèle
		FPt Bar[2];                    // les deux bouts du comptoir du saloon ; dessus : 110 cm
		std::vector<FPt> Flies;        // étrons autour desquels tournent des mouches (déjà dans Items)
		FGate Gates[Rooms - 1];
		FPt Enter[Rooms];              // où l'on arrive dans chaque salle
		FPt Prize[Rooms];              // où tombe le butin de chaque salle, sur le chemin de sa porte
		FCanvas Balcony, Canvas[4];    // salle du peintre : 0 cavalier, 1 Cri, 2 vagues, 3 portrait ; la place n'est gardée libre que dans la galerie
		FPt Anvil, Vats[4];            // salle du maître de forge : son enclume, les bassins de lave (devant gauche, devant droite, fond gauche, fond droite)
		FCanvas Furnace;               // et son fourneau ; vides aux autres étages
		FPt Pool, Boss, Hero, Loot, Chest, Stairs, Exit; // Hero : entrée de la salle 1 ; Loot : butin du boss ; Stairs : au pied du grand escalier ; Exit : en haut, devant la porte
		int Lots[2][3] = {};           // village : la salle derrière chaque terrain, à gauche puis à droite de la rue (0 : aucune)
		struct { FPt P; float Yaw = 180; } Vault; // village : la grande porte ronde de la banque, au ras du sol
		std::vector<FPt> Safes;        // village : les petits coffres, dans la salle derrière cette porte
		int Sealed = -1;               // et ce qui remplit cette salle (dans Inner) tant que la porte est fermée ; -1 : on y entre
		void Unseal() { if (Sealed >= 0) Inner.erase(Inner.begin() + Sealed); Sealed = -1; }
		std::vector<FPt> Nooks;        // village : les ruelles entre deux façades
		std::vector<FQuarter> Quarters; // grande carte : tout ce qui suit est vide ailleurs
		std::vector<FStash> Stashes;
		std::vector<FClay> Clays;
		std::vector<FRelic> Relics;
		std::vector<FCamp> Camps;
		std::vector<FFolk> Folks;      // leur place est déjà dans Posts
		std::vector<FErrant> Errants;  // leur place est déjà dans Posts
		std::vector<FSage> Sages;      // une au plus ; les socles et les murs sont déjà dans Posts et Inner
		std::vector<FPlace> Places;    // les bancs de l'église, les tombes
		std::vector<FLieu> Lieux;
		std::vector<FNote> Notes;      // ce que la carte dit, ou tait, de ces lieux et des bâtiments
		std::vector<FJail> Jails;      // les barreaux sont déjà dans Inner
		std::vector<FDistil> Distils;  // murs, meubles, porte et bandits sont déjà dans les listes ci-dessus
		std::vector<FNear> Near;
		std::vector<FPassage> Passages;
		std::vector<FHouse> Houses;    // leurs murs sont déjà dans Inner, leurs meubles dans Posts
		std::vector<FCellar> Cellars;  // leurs pièces sont dans Houses, après tous les bâtiments
		std::vector<float> Relief;     // hauteur du sol, un point tous les ReliefStep, ligne par ligne vers +X ; toujours positive (ArcElements)
		std::vector<FRiver> Rivers;    // les cours d'eau, où l'on marche
		std::vector<FWall> Gulfs;      // les ravins : personne dedans, sauf sur un pont construit
		std::vector<unsigned char> Trodden; // au même endroit, 0 : le sable, 255 : une rue
		int ReliefN = 0;               // points par côté
		float ReliefStep = 100, ReliefFrom = 0; // écart, et coordonnée du premier point
		float MidX = 0, MidY = 0;      // où est centrée la grille des chemins : 0 partout, sauf sur la grande carte où elle suit le héros
		float ExitX = 0, ExitY = 0;    // demi-côtés du palier autour de Exit : tout le groupe y tient

		/** Salle de ce point : 0 à 3 les combats, 4 le boss, 5 le grand escalier. */
		int RoomAt(float X, float Y) const;
		/** Ce héros est-il arrivé en haut du grand escalier ? */
		bool AtExit(float X, float Y) const { return X > Exit.X - ExitX && Y > Exit.Y - ExitY && Y < Exit.Y + ExitY; }
		/** Grande carte : hauteur du terrain, sans les ponts ; la même que les triangles affichés. */
		float ReliefAt(float X, float Y) const;
		static float RoomZ(int Room) { return Room * StepH; }
		/** Hauteur du sol plat ici, sans les marches ni les rampes. */
		float LevelAt(float X, float Y) const;
		/** Hauteur du sol sec, marches comprises. */
		float FloorAt(float X, float Y) const { return FloorAt(X, Y, 1e9f); }
		/** Au train : le sol sous un corps qui est à la hauteur Z. L'étage d'une galerie ne compte que pour qui est dessus. */
		float FloorAt(float X, float Y, float Z) const;

		/** La cave où est ce point (sa place dans Cellars), ou -1. */
		int CellarAt(float X, float Y) const;
		/** Ce point vu de la ville : dans une cave, l'endroit juste au-dessus. Tout ce qui dépend de la distance au héros s'en sert. */
		FPt Surface(float X, float Y) const;

		/** Coins du sol d'une salle. */
		std::vector<FPt> Outline(int Room) const;
		/** Ce que la caméra doit montrer d'une salle : son sol, High de haut du mur du fond, le balcon du peintre, le palier du grand escalier. */
		std::vector<FSpot> Shown(int Room, float High) const;

		ECell At(float X, float Y) const;
		bool Walkable(float X, float Y) const { return At(X, Y) != ECell::Vide; }
		/** Distance au mur le plus proche, enceinte ou cloison (négative : dedans). */
		float WallGap(float X, float Y) const;
		float OuterGap(float X, float Y) const;
		/** Un corps rond de rayon R tient-il ici ? */
		bool Free(float X, float Y, float R, float Z = 0) const;
		/** Un corps de rayon R, centré ici, est-il tout entier du côté de cette salle ? (portes comprises : il ne dépasse pas le seuil) */
		bool Holds(int Room, float X, float Y, float R) const;
		/** Point libre le plus proche (dans la salle Only s'il y en a une). */
		FPt Safe(FPt P, float R) const;
		bool LineFree(FPt A, FPt B, float R) const;
		/** Train : ce point est-il à bord, ou sur le quai ? */
		bool Aboard(float X, float Y) const;
		/** Train : cette hauteur est-elle dans la matière d'un wagon ? (tirs et regards) */
		bool Solid(float X, float Y, float Z) const;
	};

	void Generate(FMap& Out, unsigned Seed, int Floor);

	/** Chemins vers une cible : direct si la voie est libre, sinon en contournant murs et piliers. */
	class FNav
	{
	public:
		void Build(const FMap& Map);
		/** Point vers lequel marcher tout de suite pour aller de From à To. */
		FPt Steer(FPt From, FPt To, float Radius);

	private:
		struct FField { int Goal = -1; unsigned Used = 0; std::vector<short> Next; };
		const FField& Field(int Goal);
		int Nearest(FPt P) const;
		FPt Place(int I) const;
		FPt Center(int I) const { return Spots[size_t(I)]; }
		int Num() const { return Nx * Ny * Nl; }
		/** Peut-on passer d'une case à sa voisine ? */
		bool Joined(int From, int To, int A, int B) const;

		// la tour : N x N cases d'un mètre ; le train : une longue bande, sur deux étages
		int Nx = N, Ny = N, Nl = 1;
		float Step = Cell, X0 = -Half, Y0 = -Half;
		std::vector<FPt> Spots;
		std::vector<unsigned> Links;    // train : un bit par voisine
		const FMap* M = nullptr;
		std::vector<unsigned char> Open;
		FField Cache[8];
		unsigned Clock = 0;
	};
}
