// La table de fabrication, sans Unreal : les morceaux de pâte, leur collage, la forme reconnue, le fondu en une seule peau, les chiffres de
// l'arme, et tout l'écran (ce qu'il montre, ce que font ses boutons). ArcTable.cpp lui passe les entrées, ArcHUDTable.cpp le dessine.
// Contrôle et image sans Unreal : Outils/VerifTable. Même calcul que le prototype du navigateur.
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

	/** Numéros gardés dans la sauvegarde : n'en ajouter qu'à la fin. Doigt ne sert qu'à dessiner la main. */
	enum EKind : uint8_t { Manche, Paume, Boudin, Boule, Plaque, Pointe, Croissant, Doigt };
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
	/** Boules de pâte d'un morceau ; le manche et la main n'en coûtent pas. */
	int Cost(const FPiece& P);
	int Cost(const FPieces& Ps);
	std::array<int, NumClay> Clay(const FPieces& Ps);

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
	/** L'établi posé dans le monde : une table en bois, deux boules et un marteau debout. Son origine est au sol. */
	FPieces Bench();
	/** Exemple tiré au hasard d'une forme, pour les contrôles. */
	FPieces Example(int Form, uint32_t& Seed);
	void Shake(FPieces& Ps, uint32_t& Seed, double Pos, double Angle);

	// ----- Les chiffres -----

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
	/** Fond les morceaux. Step : finesse (0,085 pour l'arme du jeu). Force : 0 morceaux séparés, 1 fondus. */
	FMesh Melt(const FPieces& Ps, double Step, double Force = 1);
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

	// ----- L'écran -----

	enum class EAct { None, Take, Color, Size, Handle, Turn, Remove, Undo, Clear, Name, Weapon, Press, Leave };
	/** Ce que l'écran demande au jeu. */
	enum class EAsk { None, Press, Leave };

	struct FDraw
	{
		enum EWhat { Rect, Piece, Text, Key, Mesh } What = Rect;
		double X = 0, Y = 0, W = 0, H = 0;  // Text : X et le milieu en hauteur, W la largeur au plus, H la taille des lettres. Key : le centre
		std::array<float, 4> C{ 1, 1, 1, 1 };
		std::string S;      // texte, touche (nom Xbox pour la manette) ou image T_Ath_...
		double Align = 0;   // 0 gauche, 0.5 centré, 1 droite
		bool bInk = false;  // texte bordé
		bool bPadKey = false;
		const FFront* Front = nullptr; // Mesh : X, Y l'origine de l'arme, W les pixels par unité
	};
	struct FButton { double X, Y, W, H; EAct Act; int Arg; };

	struct FWeapon { FPieces Ps; int Form = Rien; };

	/** La table ouverte. Toutes les positions sont pour un écran de 1080 de haut. */
	class FTable
	{
	public:
		/** Have : boules dans le sac, par couleur ; négatif : sans limite. Now : l'arme à reprendre (-1 : une nouvelle). */
		void Open(const std::string& InClass, const std::vector<FWeapon>& InMine, const std::array<int, NumClay>& InHave, int Now, bool bInFirst);
		void Tick(double Dt);
		/** Où l'on vise, en pixels de l'écran de 1080 de haut. */
		void Point(double X, double Y);
		void Nudge(double Dx, double Dy); // manette : en unités de la table
		EAsk Do(EAct A, int Arg = 0);
		/** Clic gauche : un bouton, ou poser et prendre sur la table. Relâché loin de là : posé aussi. */
		EAsk Click();
		void Release();
		void RightClick();
		/** Manette : A pose ou prend ; B range le morceau, puis quitte. */
		EAsk PadA();
		EAsk PadB();
		void PadPiece(int Way);

		/** Range l'écran pour cette largeur (hauteur 1080). À appeler à chaque image, avant Draws. */
		void Layout(double InWide, bool bInPad);
		const std::vector<FDraw>& Draws() const { return Drawn; }

		const FPieces& Weapon() const { return Arme; }
		int Form() const;
		bool CanPress() const;
		/** Elle n'a plus de pâte : la presser, c'est la refondre. */
		bool IsMelting() const { return At >= 0 && Cost(Arme) == 0 && Arme[0].K != Paume; }
		/** L'arme reprise n'a pas changé : la presser, c'est la prendre en main. */
		bool IsSame() const;
		/** L'arme reprise, -1 pour une nouvelle. */
		int Which() const { return At; }
		bool IsFirst() const { return bFirst; }
		bool IsHolding() const { return bHeld; }
		void Say(const std::string& S, double For = 2.6) { Note = S; NoteLeft = For; }
		int Budget() const;
		int Left(int C) const;

	private:
		void Load(int I);
		void Remember();
		void Change(bool bMelt = true);
		void Pick(int NewKind);
		void PutBack();
		void Drop();
		void Follow();
		int Under() const;
		/** Tourne, grossit ou recolore : le morceau tenu, sinon le dernier touché. */
		void Edit(EAct A, int Arg);
		std::vector<int> Names() const;
		bool Fits(const FPieces& Ps);
		void SetHandle(int T);
		void ToTable(double X, double Y, double& Ox, double& Oy) const;
		void Center(double& Ox, double& Oy) const { Ox = (330 + Wide - 450) / 2; Oy = 560; }

		std::string Class;
		std::vector<FWeapon> Mine;
		std::array<int, NumClay> Have{}; // avec la pâte de l'arme reprise ; négatif : sans limite
		std::array<int, NumClay> Bag{};
		int At = -1;
		bool bFirst = false;

		FPieces Arme;
		std::vector<FPieces> Undos;
		FGuess Guess;
		int Forced = Rien;
		FPiece Held, Shown; // Shown : là où il se collerait
		FPieces Before;     // l'arme avant d'avoir décollé ce morceau
		bool bHeld = false, bNew = true, bStuck = false, bDrag = false, bTray = false, bPad = false;
		int Kind = Boudin, Size = 1, Color = Grise, Chosen = -1;
		double Mx = 0, My = 0, Cx = 0, Cy = 2, DownX = 0, DownY = 0;
		double Fuse = 1, Mid = 2, Scale = 88, Wide = 1920;
		std::string Note;
		double NoteLeft = 0, Age = 0;

		FFront Skin, HeldSkin;
		std::array<FFront, 5> Icons;
		std::array<FFront, NumClay> Balls;
		bool bDirty = true, bHeldDirty = true;
		std::vector<FDraw> Drawn;
		std::vector<FButton> Buttons;
	};
}
