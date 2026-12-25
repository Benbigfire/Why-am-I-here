// Les réglages des boss, changés en pleine partie : menu pause ou F2, « Régler les boss » (UArcMenu, ArcHUDReglages.cpp).
// Ce sont les mêmes valeurs que dans les pages 04 à 09 d'Unreal (ArcReglages.h) ; ici on les lit et on les écrit par leur nom.
//
//   - sur le PC de Benjamin, un changement s'enregistre où Unreal l'enregistre (Config/DefaultGame.ini) et se note dans MesReglages/ ;
//   - dans le jeu empaqueté (Steam Deck), il va dans les options du joueur, et le texte pour Claude dans Saved/MesReglages/.
//     Une version suivante qui livre une autre valeur pour ce réglage l'emporte : ce qu'il a changé là a servi de brouillon.
//
// Noms, bulles et bornes : ArcReglagesTable.inl, écrit par Outils/VerifReglages/table.py.
#pragma once

#include "CoreMinimal.h"

namespace ArcBossPage
{
	constexpr int32 NumPages = 6; // tous les boss, puis un par étage

	struct FLigne
	{
		int32 Page;
		const TCHAR* Id;
		const TCHAR* Section;
		const TCHAR* Nom;
		const TCHAR* Aide;
		float Depart, Min, Max;
		const TCHAR* Unite;
		bool bEntier;
	};
	const TArray<FLigne>& Lignes();
	const TCHAR* NomPage(int32 Page);
	/** Commande de AArcGameMode::HandleDebug qui mène à ce boss. */
	const TCHAR* Commande(int32 Page);

	float Lire(int32 Ligne);
	/** Écrit la valeur (gardée entre ses bornes) et la met dans le jeu tout de suite. */
	void Ecrire(int32 Ligne, float Valeur);
	/** Un cran de plus ou de moins ; Crans : combien, avec son signe. */
	float Suivante(int32 Ligne, int32 Crans);
	bool EstChange(int32 Ligne);
	/** « 8 400 », « 1,05 s », « 70 % ». */
	FString Affiche(int32 Ligne, float Valeur);

	/** Enregistre ce qui a changé depuis la dernière fois. À appeler quand on quitte la page : pas à chaque cran. */
	void Garder();
	/** Jeu empaqueté : reprend ce que le joueur avait enregistré. Une seule fois. */
	void Charger();
	/** Ce qui diffère du départ, prêt à coller dans la conversation avec Claude. */
	FString Texte();

	/** En ligne, l'hôte décide : ses valeurs, ligne par ligne. */
	TArray<float> Toutes();
	/** Chez un invité : prend celles de l'hôte, sans rien enregistrer. */
	void Recevoir(const TArray<float>& Valeurs);
	/** De retour dans sa propre partie : reprend les siennes. */
	void Rendre();
}
