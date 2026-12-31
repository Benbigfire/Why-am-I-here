// Le tapis où l'on dessine son arme, sans Unreal : les morceaux et les traits de pâte, leur collage, la forme reconnue, le fondu en une seule peau,
// les chiffres de l'arme, et tout l'écran (ce qu'il montre, ce que font ses boutons). ArcTable.cpp lui passe les entrées, ArcHUDTable.cpp le dessine.
// Les traits dessinés : ArcTableTrait.cpp. L'écran : ArcTableEcran.cpp. Contrôle et image sans Unreal : Outils/VerifTable.
//
// Repère de l'arme : la main est en (0,0), l'axe du manche monte vers +Y. Une unité = UnitCm centimètres dans le jeu.
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace ArcTable
{
	constexpr double UnitCm = 30.0;
	template<class V> V Clip(V X, V A, V B) { return std::max(A, std::min(B, X)); }

	// ----- Les morceaux -----

	/** Numéros gardés dans la sauvegarde : n'en ajouter qu'à la fin. Doigt ne sert qu'à dessiner la main. Trait : dessiné au pinceau. */
	enum EKind : uint8_t { Manche, Paume, Boudin, Boule, Plaque, Pointe, Croissant, Doigt, Trait };
	/** Mêmes couleurs, dans le même ordre, que le sac de pâte. */
	enum EClay : uint8_t { Grise, Orange, Bleue, Jaune, NumClay };

	struct FPiece
	{
		uint8_t K = Boudin;
		uint8_t T = 1;       // 0 petit, 1 moyen, 2 grand ; manche : court, moyen, long
		uint8_t C = Grise;
		double X = 0, Y = 0, R = 0; // R en radians
		double E = 1;        // la main grossit avec la pâte qu'on y met
		double L = 0, W = 0; // taille imposée ; 0 : celle du tableau
		// un trait : ses points autour de (X, Y), et s'il est rempli ; le reste se calcule (MakeStroke)
		std::vector<std::array<double, 2>> Pts, Edge;
		bool bFull = false;
		double Thin = 1;     // forme remplie avec moins de pâte qu'il n'en faudrait : même forme, étalée plus mince (ThinMost à 1)
		double B = 0, Flat = 0, Round = 0, Hx = 0, Hy = 0; // demi-épaisseur, surface, rondeur, demi-boîte
		uint8_t Found = 0;   // d'une vraie arme trouvée : sa forme + 1. Ni pâte à payer, ni trait à ajouter (ArcTableVraie.cpp)
		// étirée ou moulée (ArcTableTirer.cpp)
		uint8_t Shape = 0, Mold = 0;   // sa forme + 1, connue d'avance ; l'objet dont elle a l'empreinte
		double Pay = -1;               // boules qu'il coûte ; négatif : d'après sa surface
		std::array<double, 7> Pull{};  // sur le premier morceau : FPull
	};
	using FPieces = std::vector<FPiece>;

	FPiece Handle(int T);
	FPiece Hand();
	double Length(const FPiece& P);
	double Width(const FPiece& P);
	/** Distance signée au bord du morceau, à plat (négatif : dedans). */
	double Sd(const FPiece& P, double X, double Y);
	std::vector<std::array<double, 2>> Contour(const FPiece& P);
	/** Rapproche le morceau de la surface la plus proche. Rend la distance parcourue. */
	double Stick(FPiece& P, const FPieces& To);
	/** Tout doit tenir au manche : ce qui flotte se recolle. */
	void Hold(FPieces& Ps);
	/** Pâte d'un morceau, en boules, sans arrondir ; le manche et la main n'en coûtent pas. */
	double Balls(const FPiece& P);
	/** Boules entières d'une arme : chaque couleur est arrondie au-dessus. */
	int Cost(const FPieces& Ps);
	std::array<int, NumClay> Clay(const FPieces& Ps);

	// ----- Les traits dessinés (ArcTableTrait.cpp) -----

	using FPoints = std::vector<std::array<double, 2>>;
	constexpr double BallArea = 1.3;                      // surface de pâte d'une boule
	constexpr double StrokeWide[3] = { .24, .42, .7 };    // épaisseur du pinceau : fin, moyen, gros
	constexpr double ThinMost = .35;                      // une forme s'étale jusqu'à ce tiers de sa pâte ; en dessous, elle rapetisse
	constexpr size_t MostPieces = 25, MostPoints = 160;   // une arme gardée ne dépasse pas ça
	/** Le trait d'une main, dans le repère de l'arme. Full : -1 il se remplit s'il se referme, 0 jamais, 1 toujours. */
	FPiece MakeStroke(const FPoints& Q, int Size, int Color, int Full = -1);
	/** Refait ce qui se calcule, d'après Pts, T et bFull. Faux : ce trait ne vaut rien. */
	bool Rebuild(FPiece& P);
	bool Closes(const FPoints& Q);
	double PathLength(const FPoints& Q);
	FPiece Mirror(const FPiece& P);
	double SdStroke(const FPiece& P, double X, double Y); // X, Y : repère du trait
	bool IsDrawn(const FPieces& Ps);
	/** Une arme dessinée tête en bas se prend par l'autre bout du bois : l'arme comme il la tient. */
	FPieces Grip(const FPieces& Ps, int Form);
	/** Dessin tremblé d'une forme, fait par un programme : pour apprendre, et pour les contrôles. */
	FPieces Sketch(int Form, uint32_t& Seed, double Noise = .06);
	/** Corde de l'arc, élastique, cordes de guitare : l'arme les reçoit toute seule. Tint négatif : corde claire, 0 noir, 1 bois. */
	struct FCord { std::array<double, 3> A, B; double R; int Tint; };
	std::vector<FCord> Cords(int Form, const FPieces& Held);

	// ----- La forme reconnue -----

	enum EForm { Epee, Marteau, Lance, Hache, Arc, Bouclier, Arbalete, Lancepierre, Guitare, Baton, Poings, Pioche, Truc, NumForms, Rien = -1 };
	/** Nom gardé dans la sauvegarde et attendu par les quêtes : « epee », « pioche »... */
	const char* FormId(int F);
	int FindForm(const std::string& Id);
	/** Nom affiché, « Dague », « Faux », « Guitare électrique »... */
	std::string NiceName(int F, const FPieces& Ps);
	const char* Gesture(int F);
	/** Les armes de cette classe : ses dégâts sont entiers. */
	bool Likes(const std::string& Class, int F);

	struct FGuess
	{
		int Form = Rien;
		std::vector<std::pair<int, double>> All; // de la plus proche à la plus lointaine
		bool bDoubt = false; // une autre est presque aussi proche
	};
	FGuess Recognize(const FPieces& Ps, const std::string& Class);

	// ----- Étirer la pâte, et prendre l'empreinte d'un objet (ArcTableTirer.cpp) -----

	/** Ce qu'il a tiré depuis la boule : U vers le haut, A à droite, B à gauche, D les côtés qui tombent (négatif) ou montent, E vers le bas.
	 *  R : il en a fait le tour ; 1 guitare, 2 bouclier, 3 bâton (sur une lance). bHand : à main nue. */
	struct FPull { double U = 0, A = 0, B = 0, D = 0, E = 0; int R = 0; bool bHand = false; };
	constexpr double MostUp = 4.6, MostSide = 2.4, MostDown = 3.4;
	/** Rien : encore une boule. */
	int PullForm(const FPull& P);
	/** En boules, sans arrondir. */
	double PullCost(const FPull& P);
	/** Form : pour montrer une forme pendant qu'elle bouge ; Rien : la sienne. Sans forme, une boule qui ne compte pas encore. */
	FPieces Pulled(const FPull& P, int Color, int Form = Rien);
	bool IsPulled(const FPieces& Ps);
	/** Relit FPiece::Pull, sans croire un fichier abîmé. */
	FPull PullFrom(const std::array<double, 7>& V);
	/** Un étirement ordinaire de cette forme. */
	FPull PullOf(int Form);

	enum EMold : uint8_t { NoMold, Cactus, Roue, Cornes, Echelle, Tonneau, Piano, Helice, Cloche, Fer, NumMolds };
	constexpr int MoldClay = 3;
	/** Nom gardé dans la sauvegarde. */
	const char* MoldId(int M);
	int FindMold(const std::string& Id);
	/** L'empreinte que donne ce modèle du décor, en minuscules. */
	int MoldFrom(const std::string& Model);
	const char* MoldName(int M);
	const char* MoldObject(int M);
	const char* MoldSays(int M);
	int MoldForm(int M);
	FPieces Molded(int M, int Color);
	bool IsMolded(const FPieces& Ps);
	/** Ce qu'elle fait, en une phrase. */
	std::string Says(int Form, const FPieces& Ps);

	// ----- Les vraies armes, trouvées et pas en pâte (ArcTableVraie.cpp) -----

	bool IsReal(const FPieces& Ps);
	/** Epee, Marteau, Lance, Hache, Arc, Pioche ou Guitare ; vide : il n'y en a pas de cette forme. */
	FPieces Real(int Form);
	const char* RealName(int Form);
	struct FMesh RealMesh(int Form);

	/** L'établi posé dans le monde : une table en bois, deux boules et un marteau debout. Son origine est au sol. */
	FPieces Bench();
	/** Exemple tiré au hasard d'une forme, pour les contrôles. */
	FPieces Example(int Form, uint32_t& Seed);
	void Shake(FPieces& Ps, uint32_t& Seed, double Pos, double Angle);

	// ----- Les chiffres -----

	struct FWeapon { FPieces Ps; int Form = Rien; };

	struct FStats
	{
		int Form = Rien, Level = 1, Color = Grise;
		bool bFar = false, bPierce = false, bLiked = true;
		double Period = 0.6;  // secondes entre deux coups
		double Damage = 20;   // par coup, avant le niveau du héros
		double Range = 250;   // cm ; à distance : où le tir s'arrête
		double Angle = 100;   // degrés, au corps à corps
		double Push = 0;      // recul
		double Stun = 0;      // secondes
		double Long = 1;      // longueur de l'arme
	};
	int Level(const FPieces& Ps);
	FStats Stats(const FPieces& Ps, int Form, const std::string& Class);

	// ----- La peau -----

	struct FMesh
	{
		std::vector<std::array<float, 3>> Pos, Nor, Col; // couleurs linéaires
		std::vector<uint32_t> Tri;
	};
	std::array<float, 3> ClayColor(int C);
	/** « grises », « orange »... pour « trois boules ... ». */
	const char* ClayPlural(int C);
	/** Fond les morceaux. Step : finesse (0,085 pour l'arme du jeu). Force : 0 morceaux séparés, 1 fondus. */
	FMesh Melt(const FPieces& Ps, double Step, double Force = 1);
	/** L'arme finie, comme il la tient : fondue, avec ses cordes. */
	FMesh Finish(const FWeapon& W, double Step);
	/** Tailles montrées sur le héros, en fois sa hauteur : chaque grosse main, et toute autre arme. Les deux mains et lui font alors 1,5 fois le personnage. */
	constexpr double HeroCm = 184.0, MaxFist = 0.6, MaxWeapon = 1.5;
	/** Réduction du modèle pour ne pas dépasser ces tailles : 1 s'il est déjà assez petit. La force et la portée ne changent pas. */
	double Fit(const FMesh& M, int Form);

	/** Le maillage vu de face, prêt à peindre du fond vers l'avant : trois sommets par triangle, trait noir puis couleurs. */
	struct FFront
	{
		struct FV { float X, Y, R, G, B; };
		std::vector<FV> Ink, Paint;
	};
	FFront Front(const FMesh& M, double Ink);

	// ----- L'écran : le tapis étalé par terre, vu de dessus, avec toutes ses affaires -----

	enum class EAct { None, Clay, Hand, Melt, Book, Undo, Weapon, Relic, Press, Leave };
	/** Ce que l'écran demande au jeu. Press : il prend l'arme et part. Leave : il part. Book : ouvrir le carnet. Glue : deux moitiés trouvées viennent d'être assemblées. */
	enum class EAsk { None, Press, Leave, Book, Glue };

	struct FDraw
	{
		enum EWhat { Rect, Piece, Text, Key, Mesh } What = Rect;
		double X = 0, Y = 0, W = 0, H = 0;  // Text : X et le milieu en hauteur, W la largeur au plus, H la taille des lettres. Key : le centre
		std::array<float, 4> C{ 1, 1, 1, 1 };
		std::string S;      // texte, touche (nom Xbox pour la manette) ou image T_Ath_...
		double Align = 0;   // 0 gauche, 0.5 centré, 1 droite
		bool bInk = false;  // texte bordé
		bool bPadKey = false;
		const FFront* Front = nullptr; // Mesh : X, Y l'origine, W les pixels par unité
	};
	struct FButton { double X, Y, W, H; EAct Act; int Arg; };

	/** Le tapis ouvert. Pixels : ceux d'un écran de 1080 de haut. Unités du tapis : x à droite, y vers le haut, l'arme tenue en (0, HandY). */
	class FTable
	{
	public:
		static constexpr int Slots = 6;
		static constexpr double HandY = -2.7;

		/** Have : boules dans le sac, par couleur ; négatif : sans limite. Now : l'arme en main, -1 : aucune.
		 *  InClosed : pourquoi on ne peut pas fabriquer ici ; vide : on peut. Le tapis se regarde quand même. */
		void Open(const std::string& InClass, const std::vector<FWeapon>& InMine, const std::array<int, NumClay>& InHave, int Now, bool bInFirst, const std::string& InClosed = "");
		/** Les morceaux de la tête du sage (ArcSageQueteCore.h), en haut à gauche du tapis : oreille, œil, bouche. À appeler juste après Open. */
		enum class ERelic : uint8_t { None, First, Second, Both, Whole };
		static constexpr int Relics = 3;
		void SetRelics(const std::array<ERelic, Relics>& In);
		const std::array<ERelic, Relics>& GetRelics() const { return Relic; }
		void Tick(double Dt);
		/** Où l'on vise, en pixels de l'écran de 1080 de haut. */
		void Point(double X, double Y);
		void Nudge(double Dx, double Dy); // manette : en unités du tapis
		/** Croix : saute à l'objet suivant dans cette direction. */
		void Jump(int Dx, int Dy);
		/** Clic gauche ou A, enfoncé puis relâché : prendre, étirer. */
		EAsk Down();
		void Up();
		/** La fenêtre n'est plus devant : il lâche la pâte. */
		void Loose() { Up(); }
		/** Clic droit : lâche sans rien changer, ou refond l'arme visée. */
		void RightClick();
		/** B : annule, puis quitte. */
		EAsk Back();
		EAsk Do(EAct A, int Arg = 0);
		/** Une arme ordinaire de cette forme, à la place de celle du milieu (essais). Faux : pas assez de pâte. */
		bool Shape(int Form, int InColor);

		/** Range l'écran pour cette largeur (hauteur 1080). À appeler à chaque image, avant Draws. */
		void Layout(double InWide, bool bInPad);
		const std::vector<FDraw>& Draws() const { return Drawn; }

		const FPieces& Weapon() const { return Arme; }
		int Form() const { return Kind; }
		/** Rien sur le bois. */
		bool IsBare() const { return Kind == Rien; }
		bool IsFirst() const { return bFirst; }
		bool IsClosed() const { return !Closed.empty(); }
		bool IsPulling() const { return bPull; }
		void Say(const std::string& S, double For = 3) { Note = S; NoteLeft = For; }
		int Budget() const;
		/** Boules de cette couleur encore sur le tapis. */
		int Left(int C) const;

		// ----- En partant : ce que le jeu doit garder -----
		struct FKept { FWeapon W; bool bNew = false; };
		/** Range l'arme du milieu, puis rend toutes ses armes, sans trou. OutHeld : celle qu'il prend en main, -1 : aucune. */
		std::vector<FKept> Keep(int& OutHeld);
		/** Ce que le sac doit contenir, par couleur ; négatif : sans limite. */
		std::array<int, NumClay> Rest() const;

	private:
		struct FObject { double X, Y, Rx, Ry; EAct Act; int Arg; };
		struct FSpring { double X = 0, V = 0; };
		void Load(int I);
		void Fresh();
		bool Store();
		int Free() const;
		bool IsSlotShown(int I) const;
		bool bFull() const; // six armes, et rien au milieu
		void PickWeapon(int I);
		void Remember();
		void Change();
		void Take(const FWeapon& W);
		bool Shut(); // dit pourquoi, si l'on ne peut pas fabriquer ici
		int Room(int C) const;
		int MainColor() const;
		void Paint(int C);
		void Grab();
		void Drag();
		void Fit1(const FPull& P);
		void Settle();
		bool IsShown(const FObject& O) const;
		int Over() const; // l'objet visé, -1 : aucun
		std::string Label(const FObject& O) const;
		std::string Next() const;
		bool InFrame() const;
		static double Gauge(const FStats& S, int I);
		void BuildMat();
		void BuildRelics();
		void BuildGhosts();
		void BuildHeaps();
		void BuildShow();
		void BuildOver();

		std::string Class, Closed;
		std::array<FWeapon, Slots> Mine;
		std::array<bool, Slots> New{};
		std::array<int, NumClay> Total{}; // toute sa pâte : dans le sac et dans ses armes ; négatif : sans limite
		int At = -1, Was = -1;            // la place de l'arme du milieu ; celle qu'il avait en main en ouvrant
		bool bFirst = false;

		FPieces Arme;
		int Kind = Rien;            // la forme de l'arme du milieu ; Rien : une boule de pâte
		std::vector<FWeapon> Undos;
		FStats Now1, Before;        // ses chiffres, et ceux de l'arme qu'il avait en main
		bool bHeld = false;
		int Color = Orange;
		bool bPull = false, bDry = false, bPad = false, bTouched = false, bMoves = false;

		// ----- Le geste en cours -----
		FPull Pull, Start;
		std::array<double, 2> From{};
		int Side = 0, Way = 0;      // côté attrapé ; 1 : à plat, 2 : debout
		double Turn = 0, Angle = 0; // tours faits autour de l'arme
		bool bAngle = false;
		std::array<FSpring, 6> Soft; // U, A, B, D, E, et la hauteur de l'arc

		double Px = 0, Py = 0;        // la souris, en pixels
		double Cx = 0, Cy = 0;        // la visée, en unités du tapis
		double Hx = 2.4, Hy = -5, Tap = 0; // sa main
		struct FFly { double X, Y, Tx, Ty, T; int C; };
		std::vector<FFly> Flies;
		double Fuse = 1, Pop = 0, Wide = 1920, Scale = 74, Age = 0;
		std::string Note;
		double NoteLeft = 0;

		std::vector<FObject> Objects;
		std::array<ERelic, Relics> Relic{};
		int Gluing = -1;     // celui dont les moitiés se rejoignent
		double GlueT = 1;
		FFront Bits, Mat, Ghosts, Heaps, Skin, Strings, Show, Top;
		std::array<FFront, Slots> Shelf;
		std::array<std::array<double, 3>, Slots> ShelfAt{};
		std::array<bool, Slots> ShelfOld{};
		bool bSkinOld = true, bHeapsOld = true;
		std::vector<FDraw> Drawn;
		std::vector<FButton> Buttons;
	};
}
