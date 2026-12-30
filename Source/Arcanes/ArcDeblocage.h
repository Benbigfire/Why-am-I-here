// Les classes à débloquer. Le pistolero s'ouvre à la fin de la zone 2 : le lieu qui la terminera n'aura qu'à appeler
// ArcDeblocage::EndOfZone2(World). En attendant, le menu Debug (« Pistolero ») l'ouvre et le referme.
// L'hôte décide avec son propre fichier, à part de la partie sauvegardée : recommencer une partie ne reverrouille rien.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ArcDeblocage.generated.h"

/** Ce que le joueur a gagné pour de bon. Mêmes règles que UArcSave : ajouter des champs, ne jamais les renommer. */
UCLASS()
class ARCANES_API UArcProgres : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 Current = 1;

	UPROPERTY() int32 Version = 0;
	UPROPERTY() TArray<FName> Classes; // classes débloquées
};

namespace ArcDeblocage
{
	/** Cette classe demande d'avoir avancé dans le jeu. */
	bool IsLockedAtFirst(FName Class);
	/** On peut la choisir dans cette partie. Toujours vrai dans les essais automatiques. */
	bool IsOpen(const UWorld* W, FName Class);
	/** Ce qu'il faut faire pour l'ouvrir, en quelques mots. */
	const TCHAR* How(FName Class);
	int32 NumOpen(const UWorld* W);

	/** Hôte : ouvre ou referme, pour tous les joueurs, et le garde. */
	void Set(UWorld* W, FName Class, bool bOpen);
	/** Hôte : la zone 2 est finie. */
	void EndOfZone2(UWorld* W);
	/** Ce que garde cet ordinateur. */
	TArray<FName> Read();
}
