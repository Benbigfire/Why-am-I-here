// Place et taille des éléments de l'interface, réglées par le joueur (Options, Interface). Calcul en C++ pur, sans Unreal :
// Outils/VerifAth le vérifie avec exactement le même code. Dessin : ArcHUD*.cpp ; caméra : ArcRoomView.cpp ; menu : ArcMenu.cpp.
// Unité : un pixel d'un écran de 1080 de haut, depuis le coin en haut à gauche. La largeur suit l'écran (1920 en 16/9).
#pragma once

#include <cmath>

namespace ArcAth
{
	/** Heros et Sorts : seul ou en ligne. Panneaux : à plusieurs sur le même écran, un par joueur. */
	enum EPiece : int { Heros, Sorts, Panneaux, Boss, Carte, Etage, Annonce, Journal, NumPieces };

	// La barre du boss, depuis le bas : son nom juste au-dessus du mana, le centre de la barre au-dessus du nom.
	constexpr float BossNameY = 212.f, BossBarY = 247.f;
	constexpr float BossArt = 0.65f;          // taille des images de la barre
	constexpr float BossTop = 312.f;          // haut du cadre, depuis le bas

	constexpr float High = 1080.f;
	constexpr float MinSize = 0.5f, MaxSize = 1.6f;
	constexpr float PanelW = 464.f, PanelH = 190.f;
	constexpr float FeedW = 430.f;

	struct FScreen
	{
		float Wide = 1920.f;
		int Seats = 1;        // joueurs sur ce même écran
		bool bCouch = false;
	};

	struct FRect
	{
		float X0 = 0, Y0 = 0, X1 = 0, Y1 = 0;
		bool Has(float X, float Y) const { return X >= X0 && X <= X1 && Y >= Y0 && Y <= Y1; }
		bool Touches(const FRect& O) const { return X0 < O.X1 && O.X0 < X1 && Y0 < O.Y1 && O.Y0 < Y1; }
	};

	/** Ce que le joueur a choisi : déplacement depuis la place de départ, et taille (1 : celle de départ). */
	struct FSet
	{
		float Dx = 0, Dy = 0, Size = 1;
		bool IsDefault() const { return Dx == 0.f && Dy == 0.f && Size == 1.f; }
	};

	/** Fait passer de la place de départ à la place choisie : x * S + Tx. */
	struct FPlace
	{
		float S = 1, Tx = 0, Ty = 0;
		float X(float V) const { return V * S + Tx; }
		float Y(float V) const { return V * S + Ty; }
		/** Et l'inverse. */
		float BackX(float V) const { return (V - Tx) / S; }
		FRect Of(const FRect& R) const { return { X(R.X0), Y(R.Y0), X(R.X1), Y(R.Y1) }; }
	};

	struct FLayout { FSet Of[NumPieces]; };

	/** Le réglage en cours, commun à l'interface, à la caméra et au menu. */
	inline FLayout& Layout() { static FLayout L; return L; }

	inline bool IsUsed(int Piece, bool bCouch)
	{
		return Piece == Panneaux ? bCouch : bCouch ? Piece != Heros && Piece != Sorts : true;
	}

	/** À quatre sur un petit écran, les panneaux rétrécissent au lieu de se chevaucher (ArcHUDCouch.cpp). */
	inline float PanelScale(const FScreen& Sc) { return std::fmin(1.f, Sc.Wide / Sc.Seats / PanelW); }

	/** Place de départ. Seat : le joueur, pour les panneaux. */
	inline FRect Base(int Piece, const FScreen& Sc, int Seat = 0)
	{
		const float W = Sc.Wide, M = W * 0.5f;
		switch (Piece)
		{
		case Heros: return { 5, 2, 390, 346 };
		case Sorts: return { M - 440, High - 194, M + 448, High - 4 };
		case Panneaux:
		{
			const float K = PanelScale(Sc), Cx = W * (Seat + 0.5f) / Sc.Seats;
			return { Cx - 228 * K, High - PanelH * K, Cx + 228 * K, High };
		}
		case Boss: return { M - 325, High - BossTop, M + 325, High - 194 };
		case Carte: return { W - 196, 8, W - 6, 104 }; // les ennemis restants ; la carte elle-même s'ouvre en grand (ArcHUDCarte.cpp)
		case Etage: return { M - 215, 5, M + 215, 46 };
		case Annonce: return { M - 300, 158, M + 300, 236 };
		default: { const float Y = Sc.bCouch ? 56.f : 326.f; return { 34, Y, 34 + FeedW, Y + 84 }; }
		}
	}

	/** Le point qui ne bouge pas quand on change la taille : le bord d'écran le plus proche. */
	inline void Pivot(int Piece, const FRect& R, float& X, float& Y)
	{
		X = Piece == Heros || Piece == Journal ? R.X0 : Piece == Carte ? R.X1 : (R.X0 + R.X1) * 0.5f;
		Y = Piece == Sorts || Piece == Panneaux || Piece == Boss ? R.Y1 : R.Y0;
	}

	inline float Clamp(float V, float Lo, float Hi) { return std::fmin(std::fmax(V, Lo), Hi); }

	/** Le même réglage, ramené à ce que l'écran permet : rien ne sort de l'image, et les panneaux ne se chevauchent pas. */
	inline FSet Settle(int Piece, FSet Set, const FScreen& Sc)
	{
		Set.Size = Clamp(Set.Size, MinSize, MaxSize);
		const FRect R = Base(Piece, Sc);
		if (Piece == Panneaux) Set.Size = std::fmin(Set.Size, std::fmax(1.f, Sc.Wide / Sc.Seats / (R.X1 - R.X0)));
		const float Last = Piece == Panneaux ? Sc.Wide * (Sc.Seats - 1) / Sc.Seats : 0.f; // du premier au dernier panneau
		float Px, Py;
		Pivot(Piece, R, Px, Py);
		Set.Dx = Clamp(Set.Dx, -(Px + (R.X0 - Px) * Set.Size), Sc.Wide - Last - (Px + (R.X1 - Px) * Set.Size));
		Set.Dy = Clamp(Set.Dy, -(Py + (R.Y0 - Py) * Set.Size), High - (Py + (R.Y1 - Py) * Set.Size));
		return Set;
	}

	/** Où dessiner cet élément sur cet écran. */
	inline FPlace Place(int Piece, const FSet& Wanted, const FScreen& Sc, int Seat = 0)
	{
		if (Wanted.IsDefault()) return {};
		const FSet Set = Settle(Piece, Wanted, Sc);
		float Px, Py;
		Pivot(Piece, Base(Piece, Sc, Seat), Px, Py);
		return { Set.Size, Px * (1.f - Set.Size) + Set.Dx, Py * (1.f - Set.Size) + Set.Dy };
	}

	/** Le rectangle qu'il occupe. */
	inline FRect Box(int Piece, const FScreen& Sc, int Seat = 0)
	{
		return Place(Piece, Layout().Of[Piece], Sc, Seat).Of(Base(Piece, Sc, Seat));
	}

	/** Ce que la caméra garde libre contre un boss, de -1 (bas de l'image) à 1 : les pieds des héros au-dessus de Feet, sa tête sous Head. */
	struct FBand { float Feet, Head; };

	inline FBand BossBand(const FRect& Bar, float UsualFeet, float UsualHead)
	{
		const float Top = 1.f - 2.f * (Bar.Y0 - 8.f) / High, Bottom = 1.f - 2.f * (Bar.Y1 + 8.f) / High;
		// en bas, les héros passent au-dessus ; en haut, la tête du boss passe dessous ; au milieu, c'est le choix du joueur
		if (Top < -0.2f) return { std::fmin(UsualFeet, -Top), UsualHead };
		if (Bottom > 0.35f) return { UsualFeet, std::fmin(UsualHead, Bottom) };
		return { UsualFeet, UsualHead };
	}
}
