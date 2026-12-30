// La carte que l'on ouvre (M, croix du bas, ou l'onglet Carte du carnet) : ce qu'elle montre, calculé depuis le plan du jeu, sans aucune dépendance à
// Unreal. Outils/ApercuCarte dessine exactement la même page. Dans le jeu : ArcHUDCarte.cpp.
//
// RIEN N'EST ÉCRIT À LA MAIN ICI : un bâtiment ou un décor ajouté dans ArcVilleCore.h arrive tout seul sur la carte, avec l'icône de son genre.
//   P.Icone("lieu", "campement")   donne une icône à un lieu (P.Lieu) ou change celle d'un bâtiment (P.House). Image : T_Carte_campement (Art/icones/carte).
//   P.Secret("lieu")               ce lieu ou ce bâtiment n'existe pas sur la carte (ni icône, ni « ? », ni toit) tant que le héros n'est pas allé tout près.
// Ce que le héros a vu est colorié ; le reste n'est qu'au crayon, avec un « ? » à la place des icônes. La sauvegarde garde les deux (FArcSavedRun).
#pragma once

#include "ArcMapCore.h"

#include <string>
#include <vector>

namespace ArcCarte
{
	using ArcMap::FMap;
	using ArcMap::FPt;

	constexpr float SeeAt = 2200.f;     // sur la grande carte, ce qui est à cette distance du héros est vu
	constexpr float SeeAtTower = 1100.f;
	constexpr float FindAt = 450.f;     // un lieu secret se découvre d'aussi près
	constexpr int Picture = 1024;       // côté de l'image du terrain

	/** Ce qui a été vu, en cases. Une case ne dépend que de sa place dans le monde : la ville peut grandir sans abîmer une sauvegarde. */
	struct FSeen
	{
		static constexpr int Side = 128;
		float Cell = 500.f;
		std::vector<unsigned char> On = std::vector<unsigned char>(size_t(Side) * Side, 0);

		void Clear(float Size) { Cell = Size; On.assign(On.size(), 0); }
		/** Vrai si quelque chose de nouveau a été vu. */
		bool Look(float X, float Y, float Radius);
		bool Has(float X, float Y) const;
		/** De 0 à 1, sans marches entre les cases. */
		float Soft(float X, float Y) const;
		std::vector<int> Keep() const;
		void Load(const std::vector<int>& Cells);
	};

	/** Le carré du monde que montre l'image. Le haut de l'image est +X, sa droite +Y. */
	struct FView
	{
		float X0 = 0, Y0 = 0, Side = 1;
		float U(float Y) const { return (Y - Y0) / Side; }
		float V(float X) const { return 1.f - (X - X0) / Side; }
	};

	/** Un endroit marqué d'une icône. bMain : son nom est écrit (le premier de son genre). */
	struct FMark { std::string Icon, Name, Id; FPt P; bool bMain = false, bSecret = false; };

	struct FBox { float X0, X1, Y0, Y1; int Kind; }; // Kind : comme FArcMapRect

	/** Tous les lieux de la grande carte, ou du village. Les lieux secrets aussi, avec bSecret : à l'appelant de les cacher. */
	std::vector<FMark> Marks(const FMap& M);
	bool Contains(const std::vector<std::string>& L, const std::string& S);
	/** Les secrets que ce point découvre, et qui ne sont pas encore dans Found. */
	std::vector<std::string> FindNear(const FMap& M, const std::vector<std::string>& Found, float X, float Y);
	/** Ce point est-il dans un lieu secret pas encore découvert ? */
	bool Hides(const FMap& M, const std::vector<std::string>& Found, float X, float Y);

	/** Le bâtiment où est ce point, s'il a un nom. */
	std::string PlaceName(const FMap& M, float X, float Y);

	FView ViewOf(const FMap& M, const std::vector<FBox>& Boxes);
	/** L'image en couleurs, N x N points B, V, R, trait. Le quatrième : les traits qui restent au crayon là où l'on n'est pas allé. */
	void PaintWest(const FMap& M, const FView& V, const std::vector<std::string>& Found, int N, std::vector<unsigned char>& Out);
	void PaintRooms(const std::vector<FBox>& Boxes, const FView& V, int N, std::vector<unsigned char>& Out);
	/** L'image à montrer : en couleurs où l'on est allé, au crayon ailleurs. */
	void Veil(const std::vector<unsigned char>& Paint, const FView& V, const FSeen& Seen, int N, std::vector<unsigned char>& Out);

	// ----- La page -----
	struct FColor { unsigned char R = 0, G = 0, B = 0, A = 255; };
	/** Un trait à dessiner. X, Y, W, H en points d'un écran de 1080 de haut. Icon, Face : centre et taille W. Text : X et le milieu en Y, H de haut, W au plus. */
	struct FDraw
	{
		enum EWhat { Rect, Map, Icon, Face, Text, Words, Line, Key } What = Rect;
		float X = 0, Y = 0, W = 0, H = 0;
		FColor C;
		std::string S;
		float Align = 0;   // Text : 0 à gauche, 0,5 au milieu, 1 à droite
		bool bInk = false; // Text : cerné
		int Index = 0;     // Face : quel héros ; Words : nombre de lignes
	};

	struct FHero { float X = 0, Y = 0, DirX = 1, DirY = 0; FColor C; bool bMe = false, bDown = false; };
	struct FArea { std::string Name; FPt Mid; ArcMap::FRect Box; };

	struct FPage
	{
		float X = 0, Y = 0, W = 1250, H = 940; // où la poser
		FView View;
		std::vector<FMark> Marks;     // déjà triés : ni secrets cachés, ni ce qui n'a pas lieu d'être
		std::vector<bool> Known;      // un par lieu ; faux : un « ? »
		std::vector<FArea> Areas;     // les quartiers
		std::vector<FHero> Heroes;
		std::vector<FPt> Foes, Askers; // ennemis proches ; ceux qui ont une quête à donner
		bool bAim = false;            // la quête suivie mène là
		FPt Aim;
		std::vector<FPt> Crosses;     // les quêtes venues du téléphone : une zone et un X
		bool bWay = false;            // pointillés du héros jusqu'ici : la porte ouverte, l'escalier
		FPt Way;
		std::string Title, Here, Quest, Task, CloseKey;
		const FSeen* Seen = nullptr;
		bool bBare = false;           // sans sa couverture : une page du carnet
		bool bMore = false;           // il reste des lieux à découvrir
	};
	/** La colonne de droite disparaît quand la place manque (écran coupé). */
	std::vector<FDraw> Draw(const FPage& P);
}
