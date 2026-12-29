// Magasin entre les étages : la place du marchand, ce qu'il vend et ce que rapporte un étage, sans aucune dépendance
// à Unreal. Se compile aussi avec g++ seul (Outils/ApercuMagasin), donc le jeu et les vérifications ont les mêmes règles.
#pragma once

#include "ArcMapCore.h"

#include <vector>

namespace ArcShop
{
	// ----- L'étal : le marchand au fond, quatre socles devant lui en arc de cercle -----
	constexpr int Stands = 4;
	constexpr float MerchantR = 105.f; // collision du marchand et de sa coquille
	constexpr float StandR = 34.f;     // collision d'un socle
	constexpr float Reach = 125.f;     // un héros à cette distance d'un socle regarde ce qu'il porte

	/** Position d'un socle par rapport au centre du magasin (repère Unreal : -X = vers la caméra). */
	ArcMap::FPt StandAt(int I);
	ArcMap::FPt MerchantAt();

	/** Où poser le magasin : dans la dernière salle, au sec, dégagé, à côté du grand escalier. */
	ArcMap::FPt FindPlace(const ArcMap::FMap& M);
	/** Vrai si tout le magasin tient ici avec de quoi circuler autour. */
	bool Fits(const ArcMap::FMap& M, ArcMap::FPt P);
	/** Vrai si l'entrée de la salle et chaque socle restent accessibles depuis l'escalier, magasin posé. */
	bool KeepsOpen(const ArcMap::FMap& M, ArcMap::FPt P);

	// ----- Les pièces : chaque héros reçoit la même somme, personne ne se dispute le butin -----
	// Chaque étage rapporte la même chose, quel que soit le nombre d'ennemis ou de joueurs : 140, plus le coffre.
	// Payer chaque monstre faisait presque doubler la bourse en haut de la tour (7 ou 8 reliques au lieu de 5).
	constexpr int CoinKill = 0;    // un monstre, quel que soit celui qui l'a battu
	constexpr int CoinBig = 0;     // un ogre
	inline int CoinRound = 20;     // une salle terminée
	inline int CoinBreak = 10;     // dont : cachées dans les caisses et les vases de la salle (donjon). On les perd si on n'y touche pas
	inline int CoinBoss = 60;      // le maître de l'étage
	inline int CoinChest = 10;     // le coffre marqué d'un X

	/** Pièces à trouver dans les objets à briser d'une salle, puis pièces reçues quand elle est nettoyée. */
	inline int HiddenCoins() { return CoinBreak < 0 ? 0 : CoinBreak > CoinRound ? CoinRound : CoinBreak; }
	inline int ClearedCoins() { return CoinRound - HiddenCoins(); }

	// Un objet qu'on porte déjà se recycle : cinq bottes en double valent à peu près une petite relique.
	constexpr int RecycleItem = 30;
	constexpr int RecycleBoss = 60; // butin de boss : autant que le boss lui-même

	constexpr int PriceSmall = 140; // une par étage environ : la première est à la portée de tous dès le premier magasin
	constexpr int PriceMid = 200;
	constexpr int PriceBig = 280;
	constexpr int PriceBank = 60;  // la tirelire : 15 % de pièces en plus, elle doit pouvoir se rembourser
	constexpr int BankFloors = 4;  // à partir de cet étage de la tour, elle ne se rembourse plus : on ne la propose plus

	/** Ce que le marchand propose à cet étage : des numéros dans le catalogue, sans répétition d'un étage à l'autre
	    tant qu'il reste du neuf. Skip[i] : relique inutile (déjà chez tout le monde, ou à plusieurs seulement). */
	std::vector<int> PickStock(const std::vector<int>& Prices, const std::vector<bool>& Skip, unsigned Seed, int Floor, int Small = PriceSmall);
}
