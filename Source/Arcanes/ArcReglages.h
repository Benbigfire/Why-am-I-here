// Les réglages que Benjamin change lui-même, sans code : dans Unreal, Modifier > Paramètres du projet > Why Am I Here.
//
//   - une page par sujet ; chaque valeur de départ est celle du jeu, et la bulle d'aide la rappelle ;
//   - Appliquer() écrit la page dans les variables des fichiers *Core.h, que le reste du jeu lit : un changement vaut tout de suite, même en jouant ;
//   - Unreal enregistre ce qui a changé dans Config/DefaultGame.ini, qui part avec le jeu : une valeur écrite là l'emporte sur celle du code ;
//   - chaque changement est aussi noté en clair dans MesReglages/ (voir UArcReglages::Noter), pour le reprendre dans la version suivante.
//
// Nouveau réglage : une variable « inline » dans un *Core.h, une propriété ici, une ligne dans Appliquer(). Outils/VerifReglages vérifie les valeurs de départ.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "ArcGestes.h"
#include "ArcReglages.generated.h"

/** Ce que toutes les pages ont en commun. */
UCLASS(Abstract, config = Game, defaultconfig)
class ARCANES_API UArcReglages : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetContainerName() const override { return TEXT("Project"); }
	virtual FName GetCategoryName() const override { return TEXT("Why Am I Here"); }

	/** Écrit cette page dans les variables du jeu. */
	virtual void Appliquer() const {}
	/** Toutes les pages : au début d'une partie, sur chaque machine. */
	static void AppliquerTout();

	/** Le nom de la page, dans la liste et dans le journal. */
	virtual FString Titre() const { return FString(); }

#if WITH_EDITOR
	virtual FText GetSectionText() const override { return FText::FromString(Titre()); }
	virtual FText GetSectionDescription() const override { return FText::FromString(Aide()); }
	virtual void PostInitProperties() override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;

	/** Tout ce qui diffère des valeurs de départ, prêt à lire ; bPourClaude : avec le bloc à recopier dans DefaultGame.ini. */
	static FString MesChangements(bool bPourClaude);
	/** Changés dans le jeu (ArcReglagesEnJeu) : les enregistre et les note, comme si Benjamin les avait changés dans Unreal. */
	void Garder(const TArray<FName>& Noms);
	/** Réécrit MesReglages/mes-reglages.txt. */
	static void Ecrire();
#endif

	/** Coche cette case pour remettre toute cette page comme au départ. Elle se décoche toute seule. */
	UPROPERTY(EditAnywhere, Transient, Category = "0. Remise à zéro", meta = (DisplayName = "Tout remettre comme au départ"))
	bool bRemettre = false;

protected:
	virtual FString Aide() const { return FString(); }

#if WITH_EDITOR
	/** À appeler à la fin du constructeur de chaque page : à ce moment, Unreal n'a pas encore lu ce que Benjamin a enregistré. */
	void RetenirDepart();
	/** Ajoute à MesReglages/journal.txt ce qui vient de changer sur cette page. */
	void Noter();
	void Remettre();

	TMap<FName, FString> Depart, Connu;
#endif
};

/** Vie, force, résistance et vitesse : le haut de la page de chaque boss. */
UCLASS(Abstract, config = Game, defaultconfig)
class ARCANES_API UArcReglagesBoss : public UArcReglages
{
	GENERATED_BODY()

public:
	/** Pour un joueur seul, au premier passage dans la tour. */
	UPROPERTY(EditAnywhere, config, Category = "1. Vie et résistance", meta = (DisplayName = "Vie", ClampMin = "1", ClampMax = "1000000"))
	float Vie = 1.f;

	/** Part des dégâts qu'il ne reçoit pas. 0 : il prend tout. 50 : il n'en prend que la moitié. */
	UPROPERTY(EditAnywhere, config, Category = "1. Vie et résistance", meta = (DisplayName = "Résistance", ClampMin = "0", ClampMax = "95", ForceUnits = "%"))
	float Resistance = 0.f;

	/** Multiplie les dégâts de toutes ses attaques. */
	UPROPERTY(EditAnywhere, config, Category = "1. Vie et résistance", meta = (DisplayName = "Force de ses coups", ClampMin = "0", ClampMax = "2000", ForceUnits = "%"))
	float Force = 100.f;

	/** 100 : comme prévu. 150 : une fois et demie plus vite. Raccourcit d'un coup toutes les alertes, les repos et les attentes de cette page. */
	UPROPERTY(EditAnywhere, config, Category = "1. Vie et résistance", meta = (DisplayName = "Vitesse des attaques", ClampMin = "25", ClampMax = "400", ForceUnits = "%"))
	float Rythme = 100.f;

protected:
	void AppliquerBoss(int32 Etage) const;
};

/** La première page : ce que Benjamin a changé, à envoyer à Claude. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Mes changements"))
class ARCANES_API UArcReglagesJournal : public UArcReglages
{
	GENERATED_BODY()

public:
	UArcReglagesJournal();
	virtual FString Titre() const override { return TEXT("01. Mes changements"); }

	/** Coche cette case, puis colle dans la conversation avec Claude (Ctrl + V). Elle se décoche toute seule. */
	UPROPERTY(EditAnywhere, Transient, Category = "1. Envoyer à Claude", meta = (DisplayName = "Copier mes changements pour Claude"))
	bool bCopier = false;

	/** Ouvre le dossier MesReglages, où se trouvent mes-reglages.txt et journal.txt. */
	UPROPERTY(EditAnywhere, Transient, Category = "1. Envoyer à Claude", meta = (DisplayName = "Ouvrir le dossier des fichiers"))
	bool bOuvrir = false;

	/** Écris ici ce que tu veux dire à Claude : ce qui te plaît, ce qui reste à faire. C'est ajouté au fichier. */
	UPROPERTY(EditAnywhere, config, Category = "1. Envoyer à Claude", meta = (DisplayName = "Mes notes", MultiLine = true))
	FString Notes;

	/** Se remplit tout seul. */
	UPROPERTY(VisibleAnywhere, Transient, Category = "2. Ce que j'ai changé", meta = (DisplayName = "Mes changements", MultiLine = true))
	FString Resume;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
#endif

protected:
	virtual FString Aide() const override { return TEXT("Tout ce que tu changes sur les autres pages est noté ici et dans un fichier texte."); }
};

UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Jeu et ennemis"))
class ARCANES_API UArcReglagesJeu : public UArcReglages
{
	GENERATED_BODY()

public:
	UArcReglagesJeu();
	virtual void Appliquer() const override;
	virtual FString Titre() const override { return TEXT("02. Jeu et ennemis"); }

	/** Pour toutes les salles à la fois. 200 : deux fois plus. Valeur de départ : 100 %. */
	UPROPERTY(EditAnywhere, config, Category = "1. Nombre d'ennemis", meta = (DisplayName = "Nombre d'ennemis", ClampMin = "10", ClampMax = "500", ForceUnits = "%"))
	float NombreEnnemis = 100.f;

	/** Le reste attend son tour. Beaucoup d'ennemis ensemble ralentissent le jeu, surtout sur Steam Deck. Valeur de départ : 100 %. */
	UPROPERTY(EditAnywhere, config, Category = "1. Nombre d'ennemis", meta = (DisplayName = "Ennemis présents en même temps", ClampMin = "25", ClampMax = "300", ForceUnits = "%"))
	float EnnemisDebout = 100.f;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 4. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 1 (Égouts)", meta = (DisplayName = "Salle 1", ClampMin = "0", ClampMax = "60"))
	int32 EgoutsSalle1 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 5. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 1 (Égouts)", meta = (DisplayName = "Salle 2", ClampMin = "0", ClampMax = "60"))
	int32 EgoutsSalle2 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 6. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 1 (Égouts)", meta = (DisplayName = "Salle 3", ClampMin = "0", ClampMax = "60"))
	int32 EgoutsSalle3 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 7. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 1 (Égouts)", meta = (DisplayName = "Salle 4", ClampMin = "0", ClampMax = "60"))
	int32 EgoutsSalle4 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 9. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 2 (Crypte)", meta = (DisplayName = "Salle 1", ClampMin = "0", ClampMax = "60"))
	int32 CrypteSalle1 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 9. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 2 (Crypte)", meta = (DisplayName = "Salle 2", ClampMin = "0", ClampMax = "60"))
	int32 CrypteSalle2 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 10. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 2 (Crypte)", meta = (DisplayName = "Salle 3", ClampMin = "0", ClampMax = "60"))
	int32 CrypteSalle3 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 11. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 2 (Crypte)", meta = (DisplayName = "Salle 4", ClampMin = "0", ClampMax = "60"))
	int32 CrypteSalle4 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 12. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 3 (Forge)", meta = (DisplayName = "Salle 1", ClampMin = "0", ClampMax = "60"))
	int32 ForgeSalle1 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 13. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 3 (Forge)", meta = (DisplayName = "Salle 2", ClampMin = "0", ClampMax = "60"))
	int32 ForgeSalle2 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 13. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 3 (Forge)", meta = (DisplayName = "Salle 3", ClampMin = "0", ClampMax = "60"))
	int32 ForgeSalle3 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 14. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 3 (Forge)", meta = (DisplayName = "Salle 4", ClampMin = "0", ClampMax = "60"))
	int32 ForgeSalle4 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 15. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 4 (Galerie)", meta = (DisplayName = "Salle 1", ClampMin = "0", ClampMax = "60"))
	int32 GalerieSalle1 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 16. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 4 (Galerie)", meta = (DisplayName = "Salle 2", ClampMin = "0", ClampMax = "60"))
	int32 GalerieSalle2 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 16. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 4 (Galerie)", meta = (DisplayName = "Salle 3", ClampMin = "0", ClampMax = "60"))
	int32 GalerieSalle3 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 17. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 4 (Galerie)", meta = (DisplayName = "Salle 4", ClampMin = "0", ClampMax = "60"))
	int32 GalerieSalle4 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 18. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 5 (Sommet)", meta = (DisplayName = "Salle 1", ClampMin = "0", ClampMax = "60"))
	int32 SommetSalle1 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 19. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 5 (Sommet)", meta = (DisplayName = "Salle 2", ClampMin = "0", ClampMax = "60"))
	int32 SommetSalle2 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 19. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 5 (Sommet)", meta = (DisplayName = "Salle 3", ClampMin = "0", ClampMax = "60"))
	int32 SommetSalle3 = 0;

	/** Pour un joueur seul ; il en vient un peu plus avec des amis. 0 : le jeu décide, et il en met 20. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ennemis par salle, étage 5 (Sommet)", meta = (DisplayName = "Salle 4", ClampMin = "0", ClampMax = "60"))
	int32 SommetSalle4 = 0;

	/** 200 : deux fois plus résistants. Valeur de départ : 100 %. */
	UPROPERTY(EditAnywhere, config, Category = "3. Force des ennemis", meta = (DisplayName = "Vie de tous les petits ennemis", ClampMin = "10", ClampMax = "1000", ForceUnits = "%"))
	float VieEnnemis = 100.f;

	/** Valeur de départ : 100 %. */
	UPROPERTY(EditAnywhere, config, Category = "3. Force des ennemis", meta = (DisplayName = "Dégâts de tous les petits ennemis", ClampMin = "0", ClampMax = "1000", ForceUnits = "%"))
	float DegatsEnnemis = 100.f;

	/** Les grands ennemis avec une cape et une épée. Valeur de départ : 100 %. */
	UPROPERTY(EditAnywhere, config, Category = "3. Force des ennemis", meta = (DisplayName = "Nombre de champions", ClampMin = "0", ClampMax = "500", ForceUnits = "%"))
	float NombreChampions = 100.f;

	/** Valeur de départ : 100 %. */
	UPROPERTY(EditAnywhere, config, Category = "3. Force des ennemis", meta = (DisplayName = "Vie des champions", ClampMin = "10", ClampMax = "1000", ForceUnits = "%"))
	float VieChampions = 100.f;

	/** Valeur de départ : 100 %. */
	UPROPERTY(EditAnywhere, config, Category = "3. Force des ennemis", meta = (DisplayName = "Dégâts des champions", ClampMin = "0", ClampMax = "1000", ForceUnits = "%"))
	float DegatsChampions = 100.f;

	/** À la première salle. Elle monte ensuite d'étage en étage. Valeur de départ : 60. */
	UPROPERTY(EditAnywhere, config, Category = "4. Gobelin", meta = (DisplayName = "Vie", ClampMin = "1", ClampMax = "10000"))
	float VieGobelin = 60.f;

	/** Un héros court à 600 environ. Valeur de départ : 470 cm par seconde. */
	UPROPERTY(EditAnywhere, config, Category = "4. Gobelin", meta = (DisplayName = "Vitesse", ClampMin = "0", ClampMax = "1500", ForceUnits = "cm/s"))
	float VitesseGobelin = 470.f;

	/** Valeur de départ : 10. */
	UPROPERTY(EditAnywhere, config, Category = "4. Gobelin", meta = (DisplayName = "Dégâts", ClampMin = "0", ClampMax = "1000"))
	float DegatsGobelin = 10.f;

	/** À la première salle. Elle monte ensuite d'étage en étage. Valeur de départ : 50. */
	UPROPERTY(EditAnywhere, config, Category = "4. Squelette archer", meta = (DisplayName = "Vie", ClampMin = "1", ClampMax = "10000"))
	float VieSquelette = 50.f;

	/** Un héros court à 600 environ. Valeur de départ : 380 cm par seconde. */
	UPROPERTY(EditAnywhere, config, Category = "4. Squelette archer", meta = (DisplayName = "Vitesse", ClampMin = "0", ClampMax = "1500", ForceUnits = "cm/s"))
	float VitesseSquelette = 380.f;

	/** Valeur de départ : 12. */
	UPROPERTY(EditAnywhere, config, Category = "4. Squelette archer", meta = (DisplayName = "Dégâts", ClampMin = "0", ClampMax = "1000"))
	float DegatsSquelette = 12.f;

	/** À la première salle. Elle monte ensuite d'étage en étage. Valeur de départ : 170. */
	UPROPERTY(EditAnywhere, config, Category = "4. Armure creuse", meta = (DisplayName = "Vie", ClampMin = "1", ClampMax = "10000"))
	float VieArmure = 170.f;

	/** Un héros court à 600 environ. Valeur de départ : 340 cm par seconde. */
	UPROPERTY(EditAnywhere, config, Category = "4. Armure creuse", meta = (DisplayName = "Vitesse", ClampMin = "0", ClampMax = "1500", ForceUnits = "cm/s"))
	float VitesseArmure = 340.f;

	/** Valeur de départ : 18. */
	UPROPERTY(EditAnywhere, config, Category = "4. Armure creuse", meta = (DisplayName = "Dégâts", ClampMin = "0", ClampMax = "1000"))
	float DegatsArmure = 18.f;

	/** À la première salle. Elle monte ensuite d'étage en étage. Valeur de départ : 40. */
	UPROPERTY(EditAnywhere, config, Category = "4. Feu follet", meta = (DisplayName = "Vie", ClampMin = "1", ClampMax = "10000"))
	float VieFollet = 40.f;

	/** Un héros court à 600 environ. Valeur de départ : 420 cm par seconde. */
	UPROPERTY(EditAnywhere, config, Category = "4. Feu follet", meta = (DisplayName = "Vitesse", ClampMin = "0", ClampMax = "1500", ForceUnits = "cm/s"))
	float VitesseFollet = 420.f;

	/** Valeur de départ : 10. */
	UPROPERTY(EditAnywhere, config, Category = "4. Feu follet", meta = (DisplayName = "Dégâts", ClampMin = "0", ClampMax = "1000"))
	float DegatsFollet = 10.f;

	/** À la première salle. Elle monte ensuite d'étage en étage. Valeur de départ : 95. */
	UPROPERTY(EditAnywhere, config, Category = "4. Mutant toxique", meta = (DisplayName = "Vie", ClampMin = "1", ClampMax = "10000"))
	float VieMutant = 95.f;

	/** Un héros court à 600 environ. Valeur de départ : 430 cm par seconde. */
	UPROPERTY(EditAnywhere, config, Category = "4. Mutant toxique", meta = (DisplayName = "Vitesse", ClampMin = "0", ClampMax = "1500", ForceUnits = "cm/s"))
	float VitesseMutant = 430.f;

	/** Valeur de départ : 12. */
	UPROPERTY(EditAnywhere, config, Category = "4. Mutant toxique", meta = (DisplayName = "Dégâts", ClampMin = "0", ClampMax = "1000"))
	float DegatsMutant = 12.f;

	/** À la première salle. Elle monte ensuite d'étage en étage. Valeur de départ : 85. */
	UPROPERTY(EditAnywhere, config, Category = "4. Anguillard", meta = (DisplayName = "Vie", ClampMin = "1", ClampMax = "10000"))
	float VieAnguille = 85.f;

	/** Un héros court à 600 environ. Valeur de départ : 520 cm par seconde. */
	UPROPERTY(EditAnywhere, config, Category = "4. Anguillard", meta = (DisplayName = "Vitesse", ClampMin = "0", ClampMax = "1500", ForceUnits = "cm/s"))
	float VitesseAnguille = 520.f;

	/** Valeur de départ : 14. */
	UPROPERTY(EditAnywhere, config, Category = "4. Anguillard", meta = (DisplayName = "Dégâts", ClampMin = "0", ClampMax = "1000"))
	float DegatsAnguille = 14.f;

	/** À la première salle. Elle monte ensuite d'étage en étage. Valeur de départ : 360. */
	UPROPERTY(EditAnywhere, config, Category = "4. Ogre", meta = (DisplayName = "Vie", ClampMin = "1", ClampMax = "10000"))
	float VieOgre = 360.f;

	/** Un héros court à 600 environ. Valeur de départ : 330 cm par seconde. */
	UPROPERTY(EditAnywhere, config, Category = "4. Ogre", meta = (DisplayName = "Vitesse", ClampMin = "0", ClampMax = "1500", ForceUnits = "cm/s"))
	float VitesseOgre = 330.f;

	/** Valeur de départ : 34. */
	UPROPERTY(EditAnywhere, config, Category = "4. Ogre", meta = (DisplayName = "Dégâts", ClampMin = "0", ClampMax = "1000"))
	float DegatsOgre = 34.f;

	/** Prend effet au prochain niveau, objet ou nouvelle partie. Valeur de départ : 100 %. */
	UPROPERTY(EditAnywhere, config, Category = "5. Héros", meta = (DisplayName = "Vie des héros", ClampMin = "10", ClampMax = "1000", ForceUnits = "%"))
	float VieHeros = 100.f;

	/** Valeur de départ : 100 %. */
	UPROPERTY(EditAnywhere, config, Category = "5. Héros", meta = (DisplayName = "Dégâts des héros", ClampMin = "10", ClampMax = "1000", ForceUnits = "%"))
	float DegatsHeros = 100.f;

	/** 50 : les sorts reviennent deux fois plus vite. L'attaque de base ne change pas. Prend effet au prochain niveau, objet ou nouvelle partie. Valeur de départ : 100 %. */
	UPROPERTY(EditAnywhere, config, Category = "5. Héros", meta = (DisplayName = "Attente entre deux sorts", ClampMin = "10", ClampMax = "500", ForceUnits = "%"))
	float AttenteSorts = 100.f;

	/** Valeur de départ : 6 %. */
	UPROPERTY(EditAnywhere, config, Category = "5. Héros", meta = (DisplayName = "Dégâts gagnés à chaque niveau", ClampMin = "0", ClampMax = "100", ForceUnits = "%"))
	float DegatsParNiveau = 6.f;

	/** Valeur de départ : 18. */
	UPROPERTY(EditAnywhere, config, Category = "5. Héros", meta = (DisplayName = "Vie gagnée à chaque niveau", ClampMin = "0", ClampMax = "500"))
	float VieParNiveau = 18.f;

	/** Coché : chaque partie commence avec le premier sort de la classe et un autre au hasard. Décoché : toujours les deux mêmes. Prend effet au prochain choix de classe. Valeur de départ : coché. */
	UPROPERTY(EditAnywhere, config, Category = "5. Héros", meta = (DisplayName = "Deuxième sort de départ au hasard"))
	bool DeuxiemeSortAuHasard = true;

	/** Part de la vie maximale. Valeur de départ : 40 %. */
	UPROPERTY(EditAnywhere, config, Category = "5. Héros", meta = (DisplayName = "Vie rendue à la fin d'une salle", ClampMin = "0", ClampMax = "100", ForceUnits = "%"))
	float SoinFinSalle = 40.f;

	/** Valeur de départ : 12 s. */
	UPROPERTY(EditAnywhere, config, Category = "5. Héros", meta = (DisplayName = "Temps avant de revenir après être tombé", ClampMin = "0", ClampMax = "120", ForceUnits = "s"))
	float RetourHeros = 12.f;

	/** Le clerc qui a le sort « Vin de messe », tant qu'il est soûl. 100 : rien de plus. 300 : trois fois plus de dégâts. Valeur de départ : 180 %. */
	UPROPERTY(EditAnywhere, config, Category = "5. Héros, clerc soûl (Drunken Master)", meta = (DisplayName = "Dégâts quand il est soûl", ClampMin = "100", ClampMax = "1000", ForceUnits = "%"))
	float SoulDegats = 180.f;

	/** Valeur de départ : 8 s. */
	UPROPERTY(EditAnywhere, config, Category = "5. Héros, clerc soûl (Drunken Master)", meta = (DisplayName = "Durée d'un verre", ClampMin = "1", ClampMax = "60", ForceUnits = "s"))
	float SoulDuree = 8.f;

	/** 100 : il soigne aussi bien soûl que sobre. Valeur de départ : 50 %. */
	UPROPERTY(EditAnywhere, config, Category = "5. Héros, clerc soûl (Drunken Master)", meta = (DisplayName = "Soins quand il est soûl", ClampMin = "0", ClampMax = "200", ForceUnits = "%"))
	float SoulSoins = 50.f;

	/** 100 : l'écran bouge autant que pour un autre héros soûl. 0 : il ne bouge pas. Valeur de départ : 35 %. */
	UPROPERTY(EditAnywhere, config, Category = "5. Héros, clerc soûl (Drunken Master)", meta = (DisplayName = "Mouvement de l'écran", ClampMin = "0", ClampMax = "200", ForceUnits = "%"))
	float SoulEcran = 35.f;

	/** Valeur de départ : 1. */
	UPROPERTY(EditAnywhere, config, Category = "6. Récompenses", meta = (DisplayName = "Objets par héros à la fin d'une salle", ClampMin = "0", ClampMax = "5"))
	int32 ObjetsParSalle = 1;

	/** Valeur de départ : 20. */
	UPROPERTY(EditAnywhere, config, Category = "6. Récompenses", meta = (DisplayName = "Pièces pour une salle terminée", ClampMin = "0", ClampMax = "1000"))
	int32 PiecesSalle = 20;

	/** Valeur de départ : 10. Elles font partie des pièces de la salle : on les perd si on ne brise rien. */
	UPROPERTY(EditAnywhere, config, Category = "6. Récompenses", meta = (DisplayName = "Dont : pièces cachées dans les caisses et les vases", ClampMin = "0", ClampMax = "1000"))
	int32 PiecesCaisses = 10;

	/** Valeur de départ : 60. */
	UPROPERTY(EditAnywhere, config, Category = "6. Récompenses", meta = (DisplayName = "Pièces pour un boss battu", ClampMin = "0", ClampMax = "1000"))
	int32 PiecesBoss = 60;

	/** Valeur de départ : 10. */
	UPROPERTY(EditAnywhere, config, Category = "6. Récompenses", meta = (DisplayName = "Pièces dans le coffre marqué d'un X", ClampMin = "0", ClampMax = "1000"))
	int32 PiecesCoffre = 10;

	/** Valeur de départ : 3. */
	UPROPERTY(EditAnywhere, config, Category = "7. Train", meta = (DisplayName = "Explosions pour ouvrir le coffre-fort", ClampMin = "1", ClampMax = "9"))
	int32 CoupsCoffreFort = 3;

	/** Valeur de départ : 90. */
	UPROPERTY(EditAnywhere, config, Category = "7. Train", meta = (DisplayName = "Pièces dans le coffre-fort", ClampMin = "0", ClampMax = "1000"))
	int32 PiecesCoffreFort = 90;

	/** Valeur de départ : 3 s. */
	UPROPERTY(EditAnywhere, config, Category = "7. Train", meta = (DisplayName = "Temps avant qu'une dynamite au sol explose", ClampMin = "1", ClampMax = "15", ForceUnits = "s"))
	float MecheDynamite = 3.f;

	/** Valeur de départ : 90. */
	UPROPERTY(EditAnywhere, config, Category = "7. Train", meta = (DisplayName = "Dégâts d'une dynamite renvoyée", ClampMin = "0", ClampMax = "1000"))
	float DegatsRenvoi = 90.f;

	/** Pour un joueur seul. Valeur de départ : 260. */
	UPROPERTY(EditAnywhere, config, Category = "7. Train", meta = (DisplayName = "Vie du chariot des bandits", ClampMin = "1", ClampMax = "10000"))
	float VieChariot = 260.f;

	/** Il est en bois. 1 : le feu ne lui fait rien de plus. Valeur de départ : 2. */
	UPROPERTY(EditAnywhere, config, Category = "7. Train", meta = (DisplayName = "Le feu fait au chariot autant de fois plus de dégâts", ClampMin = "0", ClampMax = "10"))
	float FeuChariot = 2.f;

	/** Village et grande carte ; s'ajoute à la force de tous les ennemis. Le train n'en dépend pas. Valeur de départ : 135 %. */
	UPROPERTY(EditAnywhere, config, Category = "8. Bandits de l'Ouest (village et grande carte)", meta = (DisplayName = "Vie", ClampMin = "10", ClampMax = "1000", ForceUnits = "%"))
	float VieOuest = 135.f;

	/** Valeur de départ : 85 %. */
	UPROPERTY(EditAnywhere, config, Category = "8. Bandits de l'Ouest (village et grande carte)", meta = (DisplayName = "Dégâts", ClampMin = "0", ClampMax = "1000", ForceUnits = "%"))
	float DegatsOuest = 85.f;

	/** 0 : ils tirent presque là où l'on est. 100 : là où l'on sera si l'on court tout droit. Changer de direction ou rouler fait toujours rater. Valeur de départ : 50 %. */
	UPROPERTY(EditAnywhere, config, Category = "8. Bandits de l'Ouest (village et grande carte)", meta = (DisplayName = "Précision des tirs", ClampMin = "0", ClampMax = "100", ForceUnits = "%"))
	float PrecisionOuest = 50.f;

	/** Les autres tombent avec lui. Valeur de départ : 50 %. */
	UPROPERTY(EditAnywhere, config, Category = "7. Train", meta = (DisplayName = "Chariot détruit : chance de chaque passager de sauter à bord", ClampMin = "0", ClampMax = "100", ForceUnits = "%"))
	float SautChariot = 50.f;

protected:
	virtual FString Aide() const override { return TEXT("Ennemis, héros et récompenses. Les ennemis déjà là gardent leurs valeurs : le changement se voit à partir des suivants."); }
};

UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Lumière"))
class ARCANES_API UArcReglagesLumiere : public UArcReglages
{
	GENERATED_BODY()

public:
	UArcReglagesLumiere();
	virtual void Appliquer() const override;
	virtual FString Titre() const override { return TEXT("03. Lumière"); }

	/** 0 : comme prévu. 1 : deux fois plus clair. -1 : deux fois plus sombre. Valeur de départ : 0. */
	UPROPERTY(EditAnywhere, config, Category = "1. Toute l'image", meta = (DisplayName = "Luminosité", ClampMin = "-5", ClampMax = "5"))
	float Luminosite = 0.f;

	/** 0 : noir et blanc. 100 : naturelles. Valeur de départ : 112 %. */
	UPROPERTY(EditAnywhere, config, Category = "1. Toute l'image", meta = (DisplayName = "Couleurs", ClampMin = "0", ClampMax = "250", ForceUnits = "%"))
	float Saturation = 112.f;

	/** Valeur de départ : 0,75. */
	UPROPERTY(EditAnywhere, config, Category = "1. Toute l'image", meta = (DisplayName = "Halo autour de ce qui brille", ClampMin = "0", ClampMax = "5"))
	float Halo = 0.75f;

	/** Valeur de départ : 0,55. */
	UPROPERTY(EditAnywhere, config, Category = "1. Toute l'image", meta = (DisplayName = "Bords sombres de l'écran", ClampMin = "0", ClampMax = "2"))
	float BordsSombres = 0.55f;

	/** Valeur de départ : 100 %. */
	UPROPERTY(EditAnywhere, config, Category = "2. Tous les étages", meta = (DisplayName = "Lumière de la lune", ClampMin = "0", ClampMax = "1000", ForceUnits = "%"))
	float Lune = 100.f;

	/** Valeur de départ : 100 %. */
	UPROPERTY(EditAnywhere, config, Category = "2. Tous les étages", meta = (DisplayName = "Lumière du ciel (éclaire les ombres)", ClampMin = "0", ClampMax = "1000", ForceUnits = "%"))
	float Ciel = 100.f;

	/** Les torches n'éclairent pas autour d'elles sur Steam Deck. Valeur de départ : 100 %. */
	UPROPERTY(EditAnywhere, config, Category = "2. Tous les étages", meta = (DisplayName = "Lumière des torches et des braseros", ClampMin = "0", ClampMax = "1000", ForceUnits = "%"))
	float Torches = 100.f;

	/** Valeur de départ : 100 %. */
	UPROPERTY(EditAnywhere, config, Category = "2. Tous les étages", meta = (DisplayName = "Brume", ClampMin = "0", ClampMax = "1000", ForceUnits = "%"))
	float Brume = 100.f;

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 1 (Égouts)", meta = (DisplayName = "Couleur des torches", HideAlphaChannel))
	FLinearColor TorchesEgouts = FLinearColor(1.f, 0.55f, 0.2f);

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 1 (Égouts)", meta = (DisplayName = "Couleur de la lune", HideAlphaChannel))
	FLinearColor CouleurLuneEgouts = FLinearColor(0.62f, 0.72f, 1.f);

	/** Valeur de départ : 3. */
	UPROPERTY(EditAnywhere, config, Category = "3. Étage 1 (Égouts)", meta = (DisplayName = "Force de la lune", ClampMin = "0", ClampMax = "50"))
	float ForceLuneEgouts = 3.f;

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 1 (Égouts)", meta = (DisplayName = "Couleur du ciel", HideAlphaChannel))
	FLinearColor CouleurCielEgouts = FLinearColor(0.55f, 0.65f, 0.9f);

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 1 (Égouts)", meta = (DisplayName = "Couleur de la brume", HideAlphaChannel))
	FLinearColor CouleurBrumeEgouts = FLinearColor(0.08f, 0.11f, 0.16f);

	/** Valeur de départ : 3,5 %. */
	UPROPERTY(EditAnywhere, config, Category = "3. Étage 1 (Égouts)", meta = (DisplayName = "Épaisseur de la brume", ClampMin = "0", ClampMax = "100", ForceUnits = "%"))
	float BrumeEgouts = 3.5f;

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 2 (Crypte)", meta = (DisplayName = "Couleur des torches", HideAlphaChannel))
	FLinearColor TorchesCrypte = FLinearColor(1.f, 0.6f, 0.28f);

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 2 (Crypte)", meta = (DisplayName = "Couleur de la lune", HideAlphaChannel))
	FLinearColor CouleurLuneCrypte = FLinearColor(0.75f, 0.85f, 1.f);

	/** Valeur de départ : 4. */
	UPROPERTY(EditAnywhere, config, Category = "3. Étage 2 (Crypte)", meta = (DisplayName = "Force de la lune", ClampMin = "0", ClampMax = "50"))
	float ForceLuneCrypte = 4.f;

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 2 (Crypte)", meta = (DisplayName = "Couleur du ciel", HideAlphaChannel))
	FLinearColor CouleurCielCrypte = FLinearColor(0.6f, 0.72f, 1.f);

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 2 (Crypte)", meta = (DisplayName = "Couleur de la brume", HideAlphaChannel))
	FLinearColor CouleurBrumeCrypte = FLinearColor(0.25f, 0.32f, 0.45f);

	/** Valeur de départ : 5 %. */
	UPROPERTY(EditAnywhere, config, Category = "3. Étage 2 (Crypte)", meta = (DisplayName = "Épaisseur de la brume", ClampMin = "0", ClampMax = "100", ForceUnits = "%"))
	float BrumeCrypte = 5.f;

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 3 (Forge)", meta = (DisplayName = "Couleur des torches", HideAlphaChannel))
	FLinearColor TorchesForge = FLinearColor(1.f, 0.4f, 0.1f);

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 3 (Forge)", meta = (DisplayName = "Couleur de la lune", HideAlphaChannel))
	FLinearColor CouleurLuneForge = FLinearColor(1.f, 0.72f, 0.58f);

	/** Valeur de départ : 3. */
	UPROPERTY(EditAnywhere, config, Category = "3. Étage 3 (Forge)", meta = (DisplayName = "Force de la lune", ClampMin = "0", ClampMax = "50"))
	float ForceLuneForge = 3.f;

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 3 (Forge)", meta = (DisplayName = "Couleur du ciel", HideAlphaChannel))
	FLinearColor CouleurCielForge = FLinearColor(0.6f, 0.42f, 0.36f);

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 3 (Forge)", meta = (DisplayName = "Couleur de la brume", HideAlphaChannel))
	FLinearColor CouleurBrumeForge = FLinearColor(0.25f, 0.09f, 0.04f);

	/** Valeur de départ : 3 %. */
	UPROPERTY(EditAnywhere, config, Category = "3. Étage 3 (Forge)", meta = (DisplayName = "Épaisseur de la brume", ClampMin = "0", ClampMax = "100", ForceUnits = "%"))
	float BrumeForge = 3.f;

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 4 (Galerie)", meta = (DisplayName = "Couleur des torches", HideAlphaChannel))
	FLinearColor TorchesGalerie = FLinearColor(1.f, 0.62f, 0.27f);

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 4 (Galerie)", meta = (DisplayName = "Couleur de la lune", HideAlphaChannel))
	FLinearColor CouleurLuneGalerie = FLinearColor(0.7f, 0.65f, 1.f);

	/** Valeur de départ : 3. */
	UPROPERTY(EditAnywhere, config, Category = "3. Étage 4 (Galerie)", meta = (DisplayName = "Force de la lune", ClampMin = "0", ClampMax = "50"))
	float ForceLuneGalerie = 3.f;

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 4 (Galerie)", meta = (DisplayName = "Couleur du ciel", HideAlphaChannel))
	FLinearColor CouleurCielGalerie = FLinearColor(0.6f, 0.55f, 0.85f);

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 4 (Galerie)", meta = (DisplayName = "Couleur de la brume", HideAlphaChannel))
	FLinearColor CouleurBrumeGalerie = FLinearColor(0.12f, 0.09f, 0.16f);

	/** Valeur de départ : 3 %. */
	UPROPERTY(EditAnywhere, config, Category = "3. Étage 4 (Galerie)", meta = (DisplayName = "Épaisseur de la brume", ClampMin = "0", ClampMax = "100", ForceUnits = "%"))
	float BrumeGalerie = 3.f;

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 5 (Sommet)", meta = (DisplayName = "Couleur des torches", HideAlphaChannel))
	FLinearColor TorchesSommet = FLinearColor(1.f, 0.5f, 0.18f);

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 5 (Sommet)", meta = (DisplayName = "Couleur de la lune", HideAlphaChannel))
	FLinearColor CouleurLuneSommet = FLinearColor(0.7f, 0.8f, 1.f);

	/** Valeur de départ : 5. */
	UPROPERTY(EditAnywhere, config, Category = "3. Étage 5 (Sommet)", meta = (DisplayName = "Force de la lune", ClampMin = "0", ClampMax = "50"))
	float ForceLuneSommet = 5.f;

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 5 (Sommet)", meta = (DisplayName = "Couleur du ciel", HideAlphaChannel))
	FLinearColor CouleurCielSommet = FLinearColor(0.5f, 0.62f, 1.f);

	UPROPERTY(EditAnywhere, config, Category = "3. Étage 5 (Sommet)", meta = (DisplayName = "Couleur de la brume", HideAlphaChannel))
	FLinearColor CouleurBrumeSommet = FLinearColor(0.12f, 0.17f, 0.3f);

	/** Valeur de départ : 2 %. */
	UPROPERTY(EditAnywhere, config, Category = "3. Étage 5 (Sommet)", meta = (DisplayName = "Épaisseur de la brume", ClampMin = "0", ClampMax = "100", ForceUnits = "%"))
	float BrumeSommet = 2.f;

protected:
	virtual FString Aide() const override { return TEXT("La lumière change tout de suite, même pendant que tu joues."); }
};

UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Tous les boss"))
class ARCANES_API UArcReglagesTousBoss : public UArcReglages
{
	GENERATED_BODY()

public:
	UArcReglagesTousBoss();
	virtual void Appliquer() const override;
	virtual FString Titre() const override { return TEXT("04. Tous les boss"); }

	/** À deux, un boss a donc 145 % de sa vie. Valeur de départ : 45 %. */
	UPROPERTY(EditAnywhere, config, Category = "1. Tous les boss", meta = (DisplayName = "Vie en plus par joueur", ClampMin = "0", ClampMax = "500", ForceUnits = "%"))
	float VieParJoueur = 45.f;

	/** Une fois Vorgath battu, la tour recommence, plus dure. Valeur de départ : 60 %. */
	UPROPERTY(EditAnywhere, config, Category = "1. Tous les boss", meta = (DisplayName = "Vie en plus à chaque nouvelle tour", ClampMin = "0", ClampMax = "500", ForceUnits = "%"))
	float VieParTour = 60.f;

	/** Pendant ce temps, on ne peut plus l'étourdir, le geler ni le faire danser. Valeur de départ : 7 s. */
	UPROPERTY(EditAnywhere, config, Category = "1. Tous les boss", meta = (DisplayName = "Temps insensible après avoir été étourdi", ClampMin = "0", ClampMax = "60", ForceUnits = "s"))
	float Insensible = 7.f;

	/** 100 : aussi longtemps que sur un petit ennemi. Valeur de départ : 40 %. */
	UPROPERTY(EditAnywhere, config, Category = "1. Tous les boss", meta = (DisplayName = "Durée des étourdissements sur un boss", ClampMin = "0", ClampMax = "100", ForceUnits = "%"))
	float DureeEtourdi = 40.f;

	/** La jauge sous son nom. Plus petit : il tombe plus souvent. Valeur de départ : 12 %. */
	UPROPERTY(EditAnywhere, config, Category = "1. Tous les boss", meta = (DisplayName = "Vie à enlever pour lui faire perdre l'équilibre", ClampMin = "1", ClampMax = "100", ForceUnits = "%"))
	float JaugeEquilibre = 12.f;

	/** Valeur de départ : 1,6 s. */
	UPROPERTY(EditAnywhere, config, Category = "1. Tous les boss", meta = (DisplayName = "Temps où il reste sonné", ClampMin = "0", ClampMax = "20", ForceUnits = "s"))
	float DureeEquilibre = 1.6f;

	/** Plus un par joueur. Valeur de départ : 4. */
	UPROPERTY(EditAnywhere, config, Category = "1. Tous les boss", meta = (DisplayName = "Gobelins qui l'accompagnent", ClampMin = "0", ClampMax = "30"))
	int32 Sbires = 4;

protected:
	virtual FString Aide() const override { return TEXT("Ce que tous les boss ont en commun. Chaque boss a ensuite sa page."); }
};

UCLASS(config = Game, defaultconfig, meta = (DisplayName = "La Matriarche"))
class ARCANES_API UArcReglagesMatriarche : public UArcReglagesBoss
{
	GENERATED_BODY()

public:
	UArcReglagesMatriarche();
	virtual void Appliquer() const override;
	virtual FString Titre() const override { return TEXT("05. La Matriarche"); }

	/** Pour un joueur seul ; un de plus tous les deux joueurs. Valeur de départ : 3. */
	UPROPERTY(EditAnywhere, config, Category = "2. Tentacules", meta = (DisplayName = "Tentacules en même temps", ClampMin = "0", ClampMax = "12"))
	int32 TentaculesMax = 3;

	/** Valeur de départ : 1. */
	UPROPERTY(EditAnywhere, config, Category = "2. Tentacules", meta = (DisplayName = "Tentacules appelés d'un coup", ClampMin = "1", ClampMax = "8"))
	int32 TentaculesAppel = 1;

	/** Valeur de départ : 50. */
	UPROPERTY(EditAnywhere, config, Category = "2. Tentacules", meta = (DisplayName = "Vie d'un tentacule", ClampMin = "1", ClampMax = "5000"))
	float VieTentacule = 50.f;

	/** Valeur de départ : 18. */
	UPROPERTY(EditAnywhere, config, Category = "2. Tentacules", meta = (DisplayName = "Dégâts quand il jaillit", ClampMin = "0", ClampMax = "500"))
	float DegatsTentacule = 18.f;

	/** Valeur de départ : 6 %. */
	UPROPERTY(EditAnywhere, config, Category = "2. Tentacules", meta = (DisplayName = "Vie qu'elle perd à chaque tentacule tué", ClampMin = "0", ClampMax = "100", ForceUnits = "%"))
	float PerteTentacule = 6.f;

	/** Valeur de départ : 5,5 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Tentacules", meta = (DisplayName = "Attente entre deux appels, sous l'eau", ClampMin = "0.5", ClampMax = "60", ForceUnits = "s"))
	float AppelSousEau = 5.5f;

	/** Valeur de départ : 8 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Tentacules", meta = (DisplayName = "Attente entre deux appels, en surface", ClampMin = "0.5", ClampMax = "60", ForceUnits = "s"))
	float AppelSurface = 8.f;

	/** C'est là qu'on la blesse vraiment. Valeur de départ : 9 s. */
	UPROPERTY(EditAnywhere, config, Category = "3. Plongée", meta = (DisplayName = "Temps en surface", ClampMin = "1", ClampMax = "120", ForceUnits = "s"))
	float TempsSurface = 9.f;

	/** Valeur de départ : 11 s. */
	UPROPERTY(EditAnywhere, config, Category = "3. Plongée", meta = (DisplayName = "Temps sous l'eau", ClampMin = "1", ClampMax = "120", ForceUnits = "s"))
	float TempsSousEau = 11.f;

	/** Valeur de départ : 20 %. */
	UPROPERTY(EditAnywhere, config, Category = "3. Plongée", meta = (DisplayName = "Dégâts qu'elle reçoit sous l'eau", ClampMin = "0", ClampMax = "100", ForceUnits = "%"))
	float DegatsSousEau = 20.f;

	/** Valeur de départ : 1. */
	UPROPERTY(EditAnywhere, config, Category = "4. Crachats et poison", meta = (DisplayName = "Nombre de crachats à la fois", ClampMin = "1", ClampMax = "12"))
	int32 Crachats = 1;

	/** Valeur de départ : 2 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. Crachats et poison", meta = (DisplayName = "Attente entre deux crachats", ClampMin = "0.2", ClampMax = "60", ForceUnits = "s"))
	float AttenteCrachat = 2.f;

	/** Valeur de départ : 16. */
	UPROPERTY(EditAnywhere, config, Category = "4. Crachats et poison", meta = (DisplayName = "Dégâts d'un crachat", ClampMin = "0", ClampMax = "500"))
	float DegatsCrachat = 16.f;

	/** Valeur de départ : 1200 cm par seconde. */
	UPROPERTY(EditAnywhere, config, Category = "4. Crachats et poison", meta = (DisplayName = "Vitesse d'un crachat", ClampMin = "200", ClampMax = "5000", ForceUnits = "cm/s"))
	float VitesseCrachat = 1200.f;

	/** 3 : un sur trois laisse une flaque de poison. Valeur de départ : 3. */
	UPROPERTY(EditAnywhere, config, Category = "4. Crachats et poison", meta = (DisplayName = "Un crachat empoisonné sur...", ClampMin = "1", ClampMax = "50"))
	int32 CrachatPoison = 3;

	/** Valeur de départ : 22 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. Crachats et poison", meta = (DisplayName = "Attente entre deux nuages d'encre", ClampMin = "1", ClampMax = "120", ForceUnits = "s"))
	float AttenteEncre = 22.f;

	/** Valeur de départ : 200 cm. */
	UPROPERTY(EditAnywhere, config, Category = "4. Crachats et poison", meta = (DisplayName = "Rayon des flaques", ClampMin = "50", ClampMax = "1000", ForceUnits = "cm"))
	float TailleFlaque = 200.f;

	/** Valeur de départ : 5 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. Crachats et poison", meta = (DisplayName = "Durée des flaques", ClampMin = "0.5", ClampMax = "60", ForceUnits = "s"))
	float DureeFlaque = 5.f;

	/** Des mutants et des anguillards. Valeur de départ : 2. */
	UPROPERTY(EditAnywhere, config, Category = "5. Renforts", meta = (DisplayName = "Renforts en même temps", ClampMin = "0", ClampMax = "12"))
	int32 RenfortsMax = 2;

	/** Valeur de départ : 28 s. */
	UPROPERTY(EditAnywhere, config, Category = "5. Renforts", meta = (DisplayName = "Attente entre deux renforts", ClampMin = "1", ClampMax = "300", ForceUnits = "s"))
	float AttenteRenforts = 28.f;

protected:
	virtual FString Aide() const override { return TEXT("Le boss de l'étage 1."); }
};

UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Micacaël"))
class ARCANES_API UArcReglagesMicacael : public UArcReglagesBoss
{
	GENERATED_BODY()

public:
	UArcReglagesMicacael();
	virtual void Appliquer() const override;
	virtual FString Titre() const override { return TEXT("06. Micacaël"); }

	/** Valeur de départ : 2. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ses poings", meta = (DisplayName = "Coups de poing à la suite", ClampMin = "1", ClampMax = "12"))
	int32 Coups = 2;

	/** Le dernier est à deux poings. Valeur de départ : 3. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ses poings", meta = (DisplayName = "Coups à la suite, furieux", ClampMin = "1", ClampMax = "12"))
	int32 CoupsFurieux = 3;

	/** Le temps qu'on a pour esquiver. Plus petit : attaque plus rapide. Valeur de départ : 0,65 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ses poings", meta = (DisplayName = "Alerte avant le premier coup", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float AlertePoing = 0.65f;

	/** Valeur de départ : 0,5 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ses poings", meta = (DisplayName = "Alerte avant les coups suivants", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float AlertePoingSuivant = 0.5f;

	/** Valeur de départ : 0,75 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ses poings", meta = (DisplayName = "Alerte avant les deux poings", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float AlerteDeuxPoings = 0.75f;

	/** Valeur de départ : 22. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ses poings", meta = (DisplayName = "Dégâts d'un poing", ClampMin = "0", ClampMax = "500"))
	float DegatsPoing = 22.f;

	/** Valeur de départ : 26. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ses poings", meta = (DisplayName = "Dégâts d'un poing, furieux", ClampMin = "0", ClampMax = "500"))
	float DegatsPoingFurieux = 26.f;

	/** Valeur de départ : 32. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ses poings", meta = (DisplayName = "Dégâts des deux poings", ClampMin = "0", ClampMax = "500"))
	float DegatsDeuxPoings = 32.f;

	/** Valeur de départ : 247 cm. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ses poings", meta = (DisplayName = "Rayon d'un poing", ClampMin = "50", ClampMax = "1500", ForceUnits = "cm"))
	float RayonPoing = 247.f;

	/** Valeur de départ : 390 cm. */
	UPROPERTY(EditAnywhere, config, Category = "2. Ses poings", meta = (DisplayName = "Rayon des deux poings", ClampMin = "50", ClampMax = "1500", ForceUnits = "cm"))
	float RayonDeuxPoings = 390.f;

	/** Un peu plus à plusieurs. Valeur de départ : 3. */
	UPROPERTY(EditAnywhere, config, Category = "3. Bombes et Noupila", meta = (DisplayName = "Nombre de bombes", ClampMin = "0", ClampMax = "20"))
	int32 Bombes = 3;

	/** Valeur de départ : 5. */
	UPROPERTY(EditAnywhere, config, Category = "3. Bombes et Noupila", meta = (DisplayName = "Nombre de bombes, furieux", ClampMin = "0", ClampMax = "20"))
	int32 BombesFurieux = 5;

	/** Valeur de départ : 4,5 s. */
	UPROPERTY(EditAnywhere, config, Category = "3. Bombes et Noupila", meta = (DisplayName = "Attente entre deux lancers", ClampMin = "0.5", ClampMax = "60", ForceUnits = "s"))
	float AttenteBombes = 4.5f;

	/** Valeur de départ : 3 s. */
	UPROPERTY(EditAnywhere, config, Category = "3. Bombes et Noupila", meta = (DisplayName = "Attente entre deux lancers, furieux", ClampMin = "0.5", ClampMax = "60", ForceUnits = "s"))
	float AttenteBombesFurieux = 3.f;

	/** Valeur de départ : 14. */
	UPROPERTY(EditAnywhere, config, Category = "3. Bombes et Noupila", meta = (DisplayName = "Dégâts d'une bombe", ClampMin = "0", ClampMax = "500"))
	float DegatsBombe = 14.f;

	/** Valeur de départ : 18. */
	UPROPERTY(EditAnywhere, config, Category = "3. Bombes et Noupila", meta = (DisplayName = "Dégâts d'une bombe, furieux", ClampMin = "0", ClampMax = "500"))
	float DegatsBombeFurieux = 18.f;

	/** Valeur de départ : 247 cm. */
	UPROPERTY(EditAnywhere, config, Category = "3. Bombes et Noupila", meta = (DisplayName = "Rayon d'une bombe", ClampMin = "50", ClampMax = "1500", ForceUnits = "cm"))
	float RayonBombe = 247.f;

	/** Valeur de départ : 5 s. */
	UPROPERTY(EditAnywhere, config, Category = "3. Bombes et Noupila", meta = (DisplayName = "Durée du nuage puant", ClampMin = "0.5", ClampMax = "60", ForceUnits = "s"))
	float DureeNuage = 5.f;

	/** Valeur de départ : 1,4 s. */
	UPROPERTY(EditAnywhere, config, Category = "3. Bombes et Noupila", meta = (DisplayName = "Temps de la question « Merde ou Noupila ? »", ClampMin = "0.1", ClampMax = "10", ForceUnits = "s"))
	float TempsQuestion = 1.4f;

	/** Valeur de départ : 20 %. */
	UPROPERTY(EditAnywhere, config, Category = "3. Bombes et Noupila", meta = (DisplayName = "Chance que ce soit du Noupila", ClampMin = "0", ClampMax = "100", ForceUnits = "%"))
	float ChanceNutella = 20.f;

	/** Valeur de départ : 15 %. */
	UPROPERTY(EditAnywhere, config, Category = "3. Bombes et Noupila", meta = (DisplayName = "Vie rendue par le Noupila", ClampMin = "0", ClampMax = "100", ForceUnits = "%"))
	float SoinNutella = 15.f;

	/** Valeur de départ : 1,7 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. Son cri", meta = (DisplayName = "Alerte avant le cri", ClampMin = "0.2", ClampMax = "10", ForceUnits = "s"))
	float AlerteCri = 1.7f;

	/** Valeur de départ : 12 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. Son cri", meta = (DisplayName = "Attente entre deux cris", ClampMin = "1", ClampMax = "120", ForceUnits = "s"))
	float AttenteCri = 12.f;

	/** Valeur de départ : 9 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. Son cri", meta = (DisplayName = "Attente entre deux cris, furieux", ClampMin = "1", ClampMax = "120", ForceUnits = "s"))
	float AttenteCriFurieux = 9.f;

	/** Valeur de départ : 780 cm. */
	UPROPERTY(EditAnywhere, config, Category = "4. Son cri", meta = (DisplayName = "Rayon du cri", ClampMin = "100", ClampMax = "3000", ForceUnits = "cm"))
	float RayonCri = 780.f;

	/** Valeur de départ : 884 cm. */
	UPROPERTY(EditAnywhere, config, Category = "4. Son cri", meta = (DisplayName = "Rayon du cri, furieux", ClampMin = "100", ClampMax = "3000", ForceUnits = "cm"))
	float RayonCriFurieux = 884.f;

	/** Valeur de départ : 8. */
	UPROPERTY(EditAnywhere, config, Category = "4. Son cri", meta = (DisplayName = "Dégâts du cri", ClampMin = "0", ClampMax = "500"))
	float DegatsCri = 8.f;

	/** Valeur de départ : 1,2 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. Son cri", meta = (DisplayName = "Durée où l'on est étourdi", ClampMin = "0", ClampMax = "10", ForceUnits = "s"))
	float EtourdiCri = 1.2f;

	/** Valeur de départ : 1,6 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. Son cri", meta = (DisplayName = "Durée où l'on est étourdi, furieux", ClampMin = "0", ClampMax = "10", ForceUnits = "s"))
	float EtourdiCriFurieux = 1.6f;

	/** Valeur de départ : 50 %. */
	UPROPERTY(EditAnywhere, config, Category = "5. Sa fureur et ses tourbillons", meta = (DisplayName = "Vie où il devient furieux", ClampMin = "0", ClampMax = "99", ForceUnits = "%"))
	float SeuilFureur = 50.f;

	/** Valeur de départ : 2,2 s. */
	UPROPERTY(EditAnywhere, config, Category = "5. Sa fureur et ses tourbillons", meta = (DisplayName = "Temps de sa mue", ClampMin = "0.3", ClampMax = "10", ForceUnits = "s"))
	float TempsMue = 2.2f;

	/** Valeur de départ : 20. */
	UPROPERTY(EditAnywhere, config, Category = "5. Sa fureur et ses tourbillons", meta = (DisplayName = "Dégâts de sa mue", ClampMin = "0", ClampMax = "500"))
	float DegatsMue = 20.f;

	/** Valeur de départ : 546 cm. */
	UPROPERTY(EditAnywhere, config, Category = "5. Sa fureur et ses tourbillons", meta = (DisplayName = "Rayon de sa mue", ClampMin = "100", ClampMax = "3000", ForceUnits = "cm"))
	float RayonMue = 546.f;

	/** Valeur de départ : 1 s. */
	UPROPERTY(EditAnywhere, config, Category = "5. Sa fureur et ses tourbillons", meta = (DisplayName = "Alerte avant les tourbillons", ClampMin = "0.1", ClampMax = "10", ForceUnits = "s"))
	float AlerteTourbillon = 1.f;

	/** Valeur de départ : 9 s. */
	UPROPERTY(EditAnywhere, config, Category = "5. Sa fureur et ses tourbillons", meta = (DisplayName = "Attente entre deux tourbillons", ClampMin = "1", ClampMax = "120", ForceUnits = "s"))
	float AttenteTourbillon = 9.f;

	/** Valeur de départ : 299 cm. */
	UPROPERTY(EditAnywhere, config, Category = "5. Sa fureur et ses tourbillons", meta = (DisplayName = "Rayon des tourbillons", ClampMin = "50", ClampMax = "1500", ForceUnits = "cm"))
	float RayonTourbillon = 299.f;

	/** À chaque passage. Valeur de départ : 14. */
	UPROPERTY(EditAnywhere, config, Category = "5. Sa fureur et ses tourbillons", meta = (DisplayName = "Dégâts des tourbillons", ClampMin = "0", ClampMax = "500"))
	float DegatsTourbillon = 14.f;

	/** Valeur de départ : 180 %. */
	UPROPERTY(EditAnywhere, config, Category = "5. Sa fureur et ses tourbillons", meta = (DisplayName = "Vitesse pendant les tourbillons", ClampMin = "10", ClampMax = "500", ForceUnits = "%"))
	float VitesseTourbillon = 180.f;

	/** C'est le moment de le frapper. Valeur de départ : 2 s. */
	UPROPERTY(EditAnywhere, config, Category = "5. Sa fureur et ses tourbillons", meta = (DisplayName = "Temps où la tête lui tourne", ClampMin = "0", ClampMax = "20", ForceUnits = "s"))
	float TempsTournis = 2.f;

	/** Valeur de départ : 130 %. */
	UPROPERTY(EditAnywhere, config, Category = "5. Sa fureur et ses tourbillons", meta = (DisplayName = "Dégâts qu'il reçoit alors", ClampMin = "0", ClampMax = "1000", ForceUnits = "%"))
	float DegatsTournis = 130.f;

	/** Valeur de départ : 100 %. */
	UPROPERTY(EditAnywhere, config, Category = "6. Déplacement et pauses", meta = (DisplayName = "Vitesse de marche", ClampMin = "10", ClampMax = "400", ForceUnits = "%"))
	float Marche = 100.f;

	/** Valeur de départ : 145 %. */
	UPROPERTY(EditAnywhere, config, Category = "6. Déplacement et pauses", meta = (DisplayName = "Vitesse de marche, furieux", ClampMin = "10", ClampMax = "400", ForceUnits = "%"))
	float MarcheFurieux = 145.f;

	/** Valeur de départ : 0,8 s. */
	UPROPERTY(EditAnywhere, config, Category = "6. Déplacement et pauses", meta = (DisplayName = "Pause entre deux attaques", ClampMin = "0", ClampMax = "20", ForceUnits = "s"))
	float Repos = 0.8f;

	/** Valeur de départ : 0,35 s. */
	UPROPERTY(EditAnywhere, config, Category = "6. Déplacement et pauses", meta = (DisplayName = "Pause entre deux attaques, furieux", ClampMin = "0", ClampMax = "20", ForceUnits = "s"))
	float ReposFurieux = 0.35f;

protected:
	virtual FString Aide() const override { return TEXT("Le boss de l'étage 2."); }
};

UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Le Maître de forge"))
class ARCANES_API UArcReglagesForgeron : public UArcReglagesBoss
{
	GENERATED_BODY()

public:
	UArcReglagesForgeron();
	virtual void Appliquer() const override;
	virtual FString Titre() const override { return TEXT("07. Le Maître de forge"); }

	/** Un côté, puis l'autre. Valeur de départ : 2. */
	UPROPERTY(EditAnywhere, config, Category = "2. Balayage du marteau", meta = (DisplayName = "Balayages à la suite", ClampMin = "1", ClampMax = "12"))
	int32 Balayages = 2;

	/** Le temps qu'on a pour esquiver. Plus petit : attaque plus rapide. Valeur de départ : 1,05 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Balayage du marteau", meta = (DisplayName = "Alerte avant un balayage", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float AlerteBalayage = 1.05f;

	/** Valeur de départ : 0,75 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Balayage du marteau", meta = (DisplayName = "Repos après un balayage", ClampMin = "0", ClampMax = "10", ForceUnits = "s"))
	float ReposBalayage = 0.75f;

	/** Valeur de départ : 24. */
	UPROPERTY(EditAnywhere, config, Category = "2. Balayage du marteau", meta = (DisplayName = "Dégâts", ClampMin = "0", ClampMax = "500"))
	float DegatsBalayage = 24.f;

	/** Valeur de départ : 420. */
	UPROPERTY(EditAnywhere, config, Category = "2. Balayage du marteau", meta = (DisplayName = "Force qui repousse", ClampMin = "0", ClampMax = "5000"))
	float PousseeBalayage = 420.f;

	/** Valeur de départ : 572 cm. */
	UPROPERTY(EditAnywhere, config, Category = "2. Balayage du marteau", meta = (DisplayName = "Portée", ClampMin = "100", ClampMax = "2000", ForceUnits = "cm"))
	float PorteeBalayage = 572.f;

	/** 180 : tout autour de lui. Valeur de départ : 78 degrés. */
	UPROPERTY(EditAnywhere, config, Category = "2. Balayage du marteau", meta = (DisplayName = "Largeur (demi-angle)", ClampMin = "10", ClampMax = "180", ForceUnits = "deg"))
	float AngleBalayage = 78.f;

	/** Valeur de départ : 6,5 s. */
	UPROPERTY(EditAnywhere, config, Category = "3. Grand coup de marteau", meta = (DisplayName = "Attente entre deux grands coups", ClampMin = "0.5", ClampMax = "120", ForceUnits = "s"))
	float AttenteEcrase = 6.5f;

	/** Valeur de départ : 1,2 s. */
	UPROPERTY(EditAnywhere, config, Category = "3. Grand coup de marteau", meta = (DisplayName = "Alerte", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float AlerteEcrase = 1.2f;

	/** Valeur de départ : 1,1 s. */
	UPROPERTY(EditAnywhere, config, Category = "3. Grand coup de marteau", meta = (DisplayName = "Repos après", ClampMin = "0", ClampMax = "10", ForceUnits = "s"))
	float ReposEcrase = 1.1f;

	/** Valeur de départ : 34. */
	UPROPERTY(EditAnywhere, config, Category = "3. Grand coup de marteau", meta = (DisplayName = "Dégâts", ClampMin = "0", ClampMax = "500"))
	float DegatsEcrase = 34.f;

	/** Valeur de départ : 1,2 s. */
	UPROPERTY(EditAnywhere, config, Category = "3. Grand coup de marteau", meta = (DisplayName = "Durée où l'on est étourdi", ClampMin = "0", ClampMax = "10", ForceUnits = "s"))
	float EtourdiEcrase = 1.2f;

	/** Valeur de départ : 300 cm. */
	UPROPERTY(EditAnywhere, config, Category = "3. Grand coup de marteau", meta = (DisplayName = "Rayon", ClampMin = "50", ClampMax = "1500", ForceUnits = "cm"))
	float RayonEcrase = 300.f;

	/** Valeur de départ : 8. */
	UPROPERTY(EditAnywhere, config, Category = "3. Grand coup de marteau", meta = (DisplayName = "Dégâts de l'onde", ClampMin = "0", ClampMax = "500"))
	float DegatsOnde = 8.f;

	/** Valeur de départ : 900. */
	UPROPERTY(EditAnywhere, config, Category = "3. Grand coup de marteau", meta = (DisplayName = "Force de l'onde", ClampMin = "0", ClampMax = "5000"))
	float PousseeOnde = 900.f;

	/** Valeur de départ : 25 %. */
	UPROPERTY(EditAnywhere, config, Category = "4. Coup de pied", meta = (DisplayName = "Chance qu'il le tente", ClampMin = "0", ClampMax = "100", ForceUnits = "%"))
	float ChancePied = 25.f;

	/** Valeur de départ : 26 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. Coup de pied", meta = (DisplayName = "Attente entre deux coups de pied", ClampMin = "1", ClampMax = "300", ForceUnits = "s"))
	float AttentePied = 26.f;

	/** Valeur de départ : 1,15 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. Coup de pied", meta = (DisplayName = "Alerte", ClampMin = "0.2", ClampMax = "5", ForceUnits = "s"))
	float AlertePied = 1.15f;

	/** Valeur de départ : 1,1 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. Coup de pied", meta = (DisplayName = "Repos après", ClampMin = "0", ClampMax = "10", ForceUnits = "s"))
	float ReposPied = 1.1f;

	/** Valeur de départ : 42. */
	UPROPERTY(EditAnywhere, config, Category = "4. Coup de pied", meta = (DisplayName = "Dégâts", ClampMin = "0", ClampMax = "500"))
	float DegatsPied = 42.f;

	/** Valeur de départ : 1600. */
	UPROPERTY(EditAnywhere, config, Category = "4. Coup de pied", meta = (DisplayName = "Force qui repousse", ClampMin = "0", ClampMax = "8000"))
	float PousseePied = 1600.f;

	/** Valeur de départ : 20 s. */
	UPROPERTY(EditAnywhere, config, Category = "5. Lave", meta = (DisplayName = "Attente entre deux jaillissements", ClampMin = "2", ClampMax = "300", ForceUnits = "s"))
	float AttenteLave = 20.f;

	/** Il y a quatre bassins. Valeur de départ : 4. */
	UPROPERTY(EditAnywhere, config, Category = "5. Lave", meta = (DisplayName = "Flaques par bassin", ClampMin = "0", ClampMax = "10"))
	int32 GouttesLave = 4;

	/** Valeur de départ : 13 s. */
	UPROPERTY(EditAnywhere, config, Category = "5. Lave", meta = (DisplayName = "Durée d'une flaque", ClampMin = "1", ClampMax = "120", ForceUnits = "s"))
	float DureeLave = 13.f;

	/** À chaque demi-seconde. Valeur de départ : 9. */
	UPROPERTY(EditAnywhere, config, Category = "5. Lave", meta = (DisplayName = "Dégâts les pieds dedans", ClampMin = "0", ClampMax = "500"))
	float DegatsLave = 9.f;

	/** Valeur de départ : 20. */
	UPROPERTY(EditAnywhere, config, Category = "5. Lave", meta = (DisplayName = "Dégâts d'un paquet qui tombe", ClampMin = "0", ClampMax = "500"))
	float DegatsGoutte = 20.f;

	/** Valeur de départ : 350. */
	UPROPERTY(EditAnywhere, config, Category = "5. Lave", meta = (DisplayName = "Force d'un paquet qui tombe", ClampMin = "0", ClampMax = "5000"))
	float PousseeGoutte = 350.f;

	/** Garde les trois dans l'ordre, du plus grand au plus petit. Valeur de départ : 75 %. */
	UPROPERTY(EditAnywhere, config, Category = "6. Phases, déplacement et pauses", meta = (DisplayName = "Vie où il va à son enclume, première fois", ClampMin = "0", ClampMax = "99", ForceUnits = "%"))
	float Phase1 = 75.f;

	/** Valeur de départ : 50 %. */
	UPROPERTY(EditAnywhere, config, Category = "6. Phases, déplacement et pauses", meta = (DisplayName = "Deuxième fois", ClampMin = "0", ClampMax = "99", ForceUnits = "%"))
	float Phase2 = 50.f;

	/** Valeur de départ : 25 %. */
	UPROPERTY(EditAnywhere, config, Category = "6. Phases, déplacement et pauses", meta = (DisplayName = "Troisième fois : il prend feu", ClampMin = "0", ClampMax = "99", ForceUnits = "%"))
	float Phase3 = 25.f;

	/** Un héros court à 600 environ. Valeur de départ : 300 cm par seconde. */
	UPROPERTY(EditAnywhere, config, Category = "6. Phases, déplacement et pauses", meta = (DisplayName = "Vitesse de marche", ClampMin = "0", ClampMax = "1500", ForceUnits = "cm/s"))
	float MarcheVitesse = 300.f;

	/** Valeur de départ : 528 cm par seconde. */
	UPROPERTY(EditAnywhere, config, Category = "6. Phases, déplacement et pauses", meta = (DisplayName = "Vitesse de marche, en feu", ClampMin = "0", ClampMax = "1500", ForceUnits = "cm/s"))
	float MarcheFeu = 528.f;

	/** Valeur de départ : 1 s. */
	UPROPERTY(EditAnywhere, config, Category = "6. Phases, déplacement et pauses", meta = (DisplayName = "Pause entre deux attaques", ClampMin = "0", ClampMax = "20", ForceUnits = "s"))
	float Repos = 1.f;

	/** Valeur de départ : 0,45 s. */
	UPROPERTY(EditAnywhere, config, Category = "6. Phases, déplacement et pauses", meta = (DisplayName = "Pause entre deux attaques, en feu", ClampMin = "0", ClampMax = "20", ForceUnits = "s"))
	float ReposFeu = 0.45f;

	/** Valeur de départ : 112 %. */
	UPROPERTY(EditAnywhere, config, Category = "6. Phases, déplacement et pauses", meta = (DisplayName = "Vitesse de ses attaques, en feu", ClampMin = "20", ClampMax = "400", ForceUnits = "%"))
	float RythmeFeu = 112.f;

	/** Valeur de départ : 135 %. */
	UPROPERTY(EditAnywhere, config, Category = "6. Phases, déplacement et pauses", meta = (DisplayName = "Force de ses coups, en feu", ClampMin = "0", ClampMax = "1000", ForceUnits = "%"))
	float DegatsFeu = 135.f;

protected:
	virtual FString Aide() const override { return TEXT("Le boss de l'étage 3."); }
};

UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Le Peintre et ses toiles"))
class ARCANES_API UArcReglagesPeintre : public UArcReglages
{
	GENERATED_BODY()

public:
	UArcReglagesPeintre();
	virtual void Appliquer() const override;
	virtual FString Titre() const override { return TEXT("08. Le Peintre et ses toiles"); }

	/** Valeur de départ : 2800. */
	UPROPERTY(EditAnywhere, config, Category = "1. Vie et résistance", meta = (DisplayName = "Vie du Cavalier", ClampMin = "1", ClampMax = "1000000"))
	float VieCavalier = 2800.f;

	/** Valeur de départ : 2800. */
	UPROPERTY(EditAnywhere, config, Category = "1. Vie et résistance", meta = (DisplayName = "Vie du Cri", ClampMin = "1", ClampMax = "1000000"))
	float VieCri = 2800.f;

	/** Valeur de départ : 5880. */
	UPROPERTY(EditAnywhere, config, Category = "1. Vie et résistance", meta = (DisplayName = "Vie de l'autoportrait", ClampMin = "1", ClampMax = "1000000"))
	float VieCopie = 5880.f;

	/** Valeur de départ : 148. */
	UPROPERTY(EditAnywhere, config, Category = "1. Vie et résistance", meta = (DisplayName = "Vie du Peintre lui-même", ClampMin = "1", ClampMax = "1000000"))
	float ViePeintre = 148.f;

	/** Part des dégâts qu'elles ne reçoivent pas. Valeur de départ : 27 %. */
	UPROPERTY(EditAnywhere, config, Category = "1. Vie et résistance", meta = (DisplayName = "Résistance des toiles", ClampMin = "0", ClampMax = "95", ForceUnits = "%"))
	float ResistanceToiles = 27.f;

	/** Valeur de départ : 15 %. */
	UPROPERTY(EditAnywhere, config, Category = "1. Vie et résistance", meta = (DisplayName = "Résistance du Peintre", ClampMin = "0", ClampMax = "95", ForceUnits = "%"))
	float ResistancePeintre = 15.f;

	/** Multiplie tous les dégâts des toiles. Valeur de départ : 250 %. */
	UPROPERTY(EditAnywhere, config, Category = "1. Vie et résistance", meta = (DisplayName = "Force des coups des toiles", ClampMin = "0", ClampMax = "2000", ForceUnits = "%"))
	float Force = 250.f;

	/** 150 : une fois et demie plus vite. Raccourcit les alertes, les repos et les attentes de cette page. Valeur de départ : 100 %. */
	UPROPERTY(EditAnywhere, config, Category = "1. Vie et résistance", meta = (DisplayName = "Vitesse des attaques", ClampMin = "25", ClampMax = "400", ForceUnits = "%"))
	float Rythme = 100.f;

	/** Valeur de départ : 0,958 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Le Cavalier", meta = (DisplayName = "Alerte avant la charge", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float AlerteCharge = 0.958333f;

	/** Valeur de départ : 1250 cm par seconde. */
	UPROPERTY(EditAnywhere, config, Category = "2. Le Cavalier", meta = (DisplayName = "Vitesse de la charge", ClampMin = "200", ClampMax = "5000", ForceUnits = "cm/s"))
	float VitesseCharge = 1250.f;

	/** Valeur de départ : 338 cm. */
	UPROPERTY(EditAnywhere, config, Category = "2. Le Cavalier", meta = (DisplayName = "Largeur de la charge", ClampMin = "50", ClampMax = "2000", ForceUnits = "cm"))
	float LargeurCharge = 338.f;

	/** Valeur de départ : 28. */
	UPROPERTY(EditAnywhere, config, Category = "2. Le Cavalier", meta = (DisplayName = "Dégâts de la charge", ClampMin = "0", ClampMax = "500"))
	float DegatsCharge = 28.f;

	/** Valeur de départ : 2 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Le Cavalier", meta = (DisplayName = "Repos après la charge", ClampMin = "0", ClampMax = "20", ForceUnits = "s"))
	float FatigueCharge = 2.f;

	/** Valeur de départ : 2. */
	UPROPERTY(EditAnywhere, config, Category = "2. Le Cavalier", meta = (DisplayName = "Coups de lance entre deux charges", ClampMin = "0", ClampMax = "12"))
	int32 CoupsLance = 2;

	/** Valeur de départ : 0,708 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Le Cavalier", meta = (DisplayName = "Alerte avant un coup de lance", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float AlerteLance = 0.708333f;

	/** Valeur de départ : 20. */
	UPROPERTY(EditAnywhere, config, Category = "2. Le Cavalier", meta = (DisplayName = "Dégâts d'un coup de lance", ClampMin = "0", ClampMax = "500"))
	float DegatsLance = 20.f;

	/** Valeur de départ : 572 cm. */
	UPROPERTY(EditAnywhere, config, Category = "2. Le Cavalier", meta = (DisplayName = "Portée de la lance", ClampMin = "50", ClampMax = "2000", ForceUnits = "cm"))
	float PorteeLance = 572.f;

	/** Valeur de départ : 100 degrés. */
	UPROPERTY(EditAnywhere, config, Category = "2. Le Cavalier", meta = (DisplayName = "Largeur du coup de lance", ClampMin = "10", ClampMax = "360", ForceUnits = "deg"))
	float AngleLance = 100.f;

	/** Valeur de départ : 0,5 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Le Cavalier", meta = (DisplayName = "Pause entre deux gestes, à cheval", ClampMin = "0", ClampMax = "20", ForceUnits = "s"))
	float PauseCavalier = 0.5f;

	/** Valeur de départ : 50 %. */
	UPROPERTY(EditAnywhere, config, Category = "2. Le Cavalier", meta = (DisplayName = "Vie où il perd son cheval", ClampMin = "0", ClampMax = "99", ForceUnits = "%"))
	float SeuilPied = 50.f;

	/** Valeur de départ : 0,75 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Le Cavalier", meta = (DisplayName = "Pause entre deux gestes, à pied", ClampMin = "0", ClampMax = "20", ForceUnits = "s"))
	float PausePied = 0.75f;

	/** Valeur de départ : 0,792 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Le Cavalier", meta = (DisplayName = "Alerte de sa lance, à pied", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float AlertePied = 0.791667f;

	/** Valeur de départ : 468 cm. */
	UPROPERTY(EditAnywhere, config, Category = "2. Le Cavalier", meta = (DisplayName = "Portée de sa lance, à pied", ClampMin = "50", ClampMax = "2000", ForceUnits = "cm"))
	float PorteePied = 468.f;

	/** Valeur de départ : 25 %. */
	UPROPERTY(EditAnywhere, config, Category = "2. Le Cavalier", meta = (DisplayName = "Chance qu'il s'assomme, à pied", ClampMin = "0", ClampMax = "100", ForceUnits = "%"))
	float ChanceAssomme = 25.f;

	/** Valeur de départ : 2,4 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Le Cavalier", meta = (DisplayName = "Temps où il reste assommé", ClampMin = "0", ClampMax = "20", ForceUnits = "s"))
	float TempsAssomme = 2.4f;

	/** Valeur de départ : 2,333 s. */
	UPROPERTY(EditAnywhere, config, Category = "3. Le Cri", meta = (DisplayName = "Attente entre deux cris", ClampMin = "0.2", ClampMax = "60", ForceUnits = "s"))
	float AttenteCri = 2.333333f;

	/** Valeur de départ : 0,792 s. */
	UPROPERTY(EditAnywhere, config, Category = "3. Le Cri", meta = (DisplayName = "Alerte avant un cri", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float AlerteCri = 0.791667f;

	/** Valeur de départ : 18. */
	UPROPERTY(EditAnywhere, config, Category = "3. Le Cri", meta = (DisplayName = "Dégâts d'un cri", ClampMin = "0", ClampMax = "500"))
	float DegatsCri = 18.f;

	/** Valeur de départ : 806 cm. */
	UPROPERTY(EditAnywhere, config, Category = "3. Le Cri", meta = (DisplayName = "Portée d'un cri", ClampMin = "50", ClampMax = "3000", ForceUnits = "cm"))
	float PorteeCri = 806.f;

	/** Valeur de départ : 75 degrés. */
	UPROPERTY(EditAnywhere, config, Category = "3. Le Cri", meta = (DisplayName = "Largeur d'un cri", ClampMin = "10", ClampMax = "360", ForceUnits = "deg"))
	float AngleCri = 75.f;

	/** Valeur de départ : 14 s. */
	UPROPERTY(EditAnywhere, config, Category = "3. Le Cri", meta = (DisplayName = "Attente entre deux grands cris", ClampMin = "1", ClampMax = "120", ForceUnits = "s"))
	float AttenteGrandCri = 14.f;

	/** Valeur de départ : 1,8 s. */
	UPROPERTY(EditAnywhere, config, Category = "3. Le Cri", meta = (DisplayName = "Alerte avant le grand cri", ClampMin = "0.2", ClampMax = "10", ForceUnits = "s"))
	float AlerteGrandCri = 1.8f;

	/** Valeur de départ : 600 cm. */
	UPROPERTY(EditAnywhere, config, Category = "3. Le Cri", meta = (DisplayName = "Rayon où le grand cri fait le plus mal", ClampMin = "50", ClampMax = "3000", ForceUnits = "cm"))
	float RayonGrandCri = 600.f;

	/** Valeur de départ : 24. */
	UPROPERTY(EditAnywhere, config, Category = "3. Le Cri", meta = (DisplayName = "Dégâts du grand cri, de près", ClampMin = "0", ClampMax = "500"))
	float DegatsGrandCriPres = 24.f;

	/** Valeur de départ : 9. */
	UPROPERTY(EditAnywhere, config, Category = "3. Le Cri", meta = (DisplayName = "Dégâts du grand cri, de loin", ClampMin = "0", ClampMax = "500"))
	float DegatsGrandCriLoin = 9.f;

	/** Valeur de départ : 0,43 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Pause entre deux attaques", ClampMin = "0", ClampMax = "20", ForceUnits = "s"))
	float PauseCopie = 0.43f;

	/** Sous la moitié de sa vie. Valeur de départ : 0,2 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Pause entre deux attaques, blessé", ClampMin = "0", ClampMax = "20", ForceUnits = "s"))
	float PauseCopieBlesse = 0.2f;

	/** Valeur de départ : 0,5 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Alerte du coup de pinceau", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float AlertePinceau = 0.5f;

	/** Valeur de départ : 18. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Dégâts du coup de pinceau", ClampMin = "0", ClampMax = "500"))
	float DegatsPinceau = 18.f;

	/** Valeur de départ : 351 cm. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Portée du coup de pinceau", ClampMin = "50", ClampMax = "2000", ForceUnits = "cm"))
	float PorteePinceau = 351.f;

	/** Valeur de départ : 120 degrés. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Largeur du coup de pinceau", ClampMin = "10", ClampMax = "360", ForceUnits = "deg"))
	float AnglePinceau = 120.f;

	/** Valeur de départ : 4,333 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Attente entre deux mâchoires", ClampMin = "0.3", ClampMax = "60", ForceUnits = "s"))
	float AttenteMachoires = 4.333333f;

	/** Valeur de départ : 0,8 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Alerte des mâchoires", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float AlerteMachoires = 0.8f;

	/** Valeur de départ : 234 cm. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Rayon des mâchoires", ClampMin = "50", ClampMax = "1500", ForceUnits = "cm"))
	float RayonMachoires = 234.f;

	/** Valeur de départ : 12. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Dégâts des mâchoires", ClampMin = "0", ClampMax = "500"))
	float DegatsMachoires = 12.f;

	/** Valeur de départ : 1 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Alerte du jet de peinture", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float AlerteJet = 1.f;

	/** Valeur de départ : 110,5 cm. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Rayon du jet", ClampMin = "20", ClampMax = "1000", ForceUnits = "cm"))
	float RayonJet = 110.5f;

	/** Valeur de départ : 14. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Dégâts du jet", ClampMin = "0", ClampMax = "500"))
	float DegatsJet = 14.f;

	/** Valeur de départ : 30. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Dégâts du jet sur un héros seul et presque mort", ClampMin = "0", ClampMax = "500"))
	float DegatsJetCruel = 30.f;

	/** Valeur de départ : 9 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Attente entre deux vagues de peinture", ClampMin = "1", ClampMax = "120", ForceUnits = "s"))
	float AttenteVague = 9.f;

	/** Valeur de départ : 0,9 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Alerte de la vague", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float AlerteVague = 0.9f;

	/** Valeur de départ : 1100 cm par seconde. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Vitesse de la vague", ClampMin = "200", ClampMax = "5000", ForceUnits = "cm/s"))
	float VitesseVague = 1100.f;

	/** Valeur de départ : 420 cm. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Largeur de la vague", ClampMin = "50", ClampMax = "2000", ForceUnits = "cm"))
	float LargeurVague = 420.f;

	/** La force des coups ne les change pas. Valeur de départ : 45. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Dégâts de la vague", ClampMin = "0", ClampMax = "1000"))
	float DegatsVague = 45.f;

	/** Valeur de départ : 3 %. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Part de la vie enlevée en plus par la vague", ClampMin = "0", ClampMax = "100", ForceUnits = "%"))
	float PartVague = 3.f;

	/** Valeur de départ : 15 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Attente entre deux boucliers", ClampMin = "1", ClampMax = "120", ForceUnits = "s"))
	float AttenteBouclier = 15.f;

	/** Valeur de départ : 5 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Durée du bouclier", ClampMin = "0", ClampMax = "60", ForceUnits = "s"))
	float DureeBouclier = 5.f;

	/** Valeur de départ : 15 %. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Vie perdue d'un coup avant de se téléporter", ClampMin = "1", ClampMax = "100", ForceUnits = "%"))
	float SeuilTeleport = 15.f;

	/** Valeur de départ : 0,7 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Alerte de la téléportation", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float AlerteTeleport = 0.7f;

	/** Valeur de départ : 220 cm. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Rayon à l'arrivée", ClampMin = "50", ClampMax = "1500", ForceUnits = "cm"))
	float RayonTeleport = 220.f;

	/** Valeur de départ : 16. */
	UPROPERTY(EditAnywhere, config, Category = "4. L'autoportrait", meta = (DisplayName = "Dégâts à l'arrivée", ClampMin = "0", ClampMax = "500"))
	float DegatsTeleport = 16.f;

	/** Pour un joueur seul. Valeur de départ : 6. */
	UPROPERTY(EditAnywhere, config, Category = "5. La Foule", meta = (DisplayName = "Gobelins, première vague", ClampMin = "0", ClampMax = "30"))
	int32 FouleGobelins = 6;

	/** Valeur de départ : 2. */
	UPROPERTY(EditAnywhere, config, Category = "5. La Foule", meta = (DisplayName = "Squelettes archers, première vague", ClampMin = "0", ClampMax = "30"))
	int32 FouleArchers = 2;

	/** Valeur de départ : 1. */
	UPROPERTY(EditAnywhere, config, Category = "5. La Foule", meta = (DisplayName = "Mutants, deuxième vague", ClampMin = "0", ClampMax = "30"))
	int32 FouleMutants = 1;

	/** Valeur de départ : 2. */
	UPROPERTY(EditAnywhere, config, Category = "5. La Foule", meta = (DisplayName = "Feux follets, deuxième vague", ClampMin = "0", ClampMax = "30"))
	int32 FouleFollets = 2;

	/** Valeur de départ : 2. */
	UPROPERTY(EditAnywhere, config, Category = "5. La Foule", meta = (DisplayName = "Armures, deuxième vague", ClampMin = "0", ClampMax = "30"))
	int32 FouleArmures = 2;

	/** Valeur de départ : 1. */
	UPROPERTY(EditAnywhere, config, Category = "6. Le Peintre lui-même", meta = (DisplayName = "Dégâts d'un coup, au moins", ClampMin = "0", ClampMax = "500"))
	int32 CoupMin = 1;

	/** Valeur de départ : 3. */
	UPROPERTY(EditAnywhere, config, Category = "6. Le Peintre lui-même", meta = (DisplayName = "Dégâts d'un coup, au plus", ClampMin = "0", ClampMax = "500"))
	int32 CoupMax = 3;

	/** Valeur de départ : 0,5 s. */
	UPROPERTY(EditAnywhere, config, Category = "6. Le Peintre lui-même", meta = (DisplayName = "Alerte avant un coup", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float AlertePeintre = 0.5f;

	/** Valeur de départ : 0,7 s. */
	UPROPERTY(EditAnywhere, config, Category = "6. Le Peintre lui-même", meta = (DisplayName = "Repos après un coup", ClampMin = "0", ClampMax = "20", ForceUnits = "s"))
	float ReposPeintre = 0.7f;

protected:
	virtual FString Aide() const override { return TEXT("Le boss de l'étage 4."); }
};

UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Vorgath"))
class ARCANES_API UArcReglagesVorgath : public UArcReglagesBoss
{
	GENERATED_BODY()

public:
	UArcReglagesVorgath();
	virtual void Appliquer() const override;
	virtual FString Titre() const override { return TEXT("09. Vorgath"); }

	/** Gueule, griffes ou queue, sans pause entre les coups. Valeur de départ : 1. */
	UPROPERTY(EditAnywhere, config, Category = "2. Gueule, griffes et queue", meta = (DisplayName = "Coups à la suite", ClampMin = "1", ClampMax = "12"))
	int32 Coups = 1;

	/** Le temps qu'on a pour esquiver. Plus petit : attaque plus rapide. Valeur de départ : 0,8 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Gueule, griffes et queue", meta = (DisplayName = "Alerte de la morsure", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float AlerteMorsure = 0.8f;

	/** Valeur de départ : 0,6 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Gueule, griffes et queue", meta = (DisplayName = "Repos après la morsure", ClampMin = "0", ClampMax = "10", ForceUnits = "s"))
	float ReposMorsure = 0.6f;

	/** Valeur de départ : 60. */
	UPROPERTY(EditAnywhere, config, Category = "2. Gueule, griffes et queue", meta = (DisplayName = "Dégâts de la morsure", ClampMin = "0", ClampMax = "1000"))
	float DegatsMorsure = 60.f;

	/** Valeur de départ : 390 cm. */
	UPROPERTY(EditAnywhere, config, Category = "2. Gueule, griffes et queue", meta = (DisplayName = "Rayon de la morsure", ClampMin = "50", ClampMax = "2000", ForceUnits = "cm"))
	float RayonMorsure = 390.f;

	/** Valeur de départ : 0,75 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Gueule, griffes et queue", meta = (DisplayName = "Alerte des griffes", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float AlerteGriffes = 0.75f;

	/** Valeur de départ : 0,45 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Gueule, griffes et queue", meta = (DisplayName = "Repos après les griffes", ClampMin = "0", ClampMax = "10", ForceUnits = "s"))
	float ReposGriffes = 0.45f;

	/** Valeur de départ : 44. */
	UPROPERTY(EditAnywhere, config, Category = "2. Gueule, griffes et queue", meta = (DisplayName = "Dégâts des griffes", ClampMin = "0", ClampMax = "1000"))
	float DegatsGriffes = 44.f;

	/** Valeur de départ : 832 cm. */
	UPROPERTY(EditAnywhere, config, Category = "2. Gueule, griffes et queue", meta = (DisplayName = "Portée des griffes", ClampMin = "50", ClampMax = "3000", ForceUnits = "cm"))
	float PorteeGriffes = 832.f;

	/** Valeur de départ : 110 degrés. */
	UPROPERTY(EditAnywhere, config, Category = "2. Gueule, griffes et queue", meta = (DisplayName = "Largeur des griffes", ClampMin = "10", ClampMax = "360", ForceUnits = "deg"))
	float AngleGriffes = 110.f;

	/** Valeur de départ : 1,1 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Gueule, griffes et queue", meta = (DisplayName = "Alerte de la queue", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float AlerteQueue = 1.1f;

	/** Valeur de départ : 0,7 s. */
	UPROPERTY(EditAnywhere, config, Category = "2. Gueule, griffes et queue", meta = (DisplayName = "Repos après la queue", ClampMin = "0", ClampMax = "10", ForceUnits = "s"))
	float ReposQueue = 0.7f;

	/** Valeur de départ : 41. */
	UPROPERTY(EditAnywhere, config, Category = "2. Gueule, griffes et queue", meta = (DisplayName = "Dégâts de la queue", ClampMin = "0", ClampMax = "1000"))
	float DegatsQueue = 41.f;

	/** Valeur de départ : 806 cm. */
	UPROPERTY(EditAnywhere, config, Category = "2. Gueule, griffes et queue", meta = (DisplayName = "Rayon de la queue", ClampMin = "50", ClampMax = "3000", ForceUnits = "cm"))
	float RayonQueue = 806.f;

	/** Valeur de départ : 7 s. */
	UPROPERTY(EditAnywhere, config, Category = "3. Souffle au sol", meta = (DisplayName = "Attente entre deux souffles", ClampMin = "0.5", ClampMax = "120", ForceUnits = "s"))
	float AttenteSouffle = 7.f;

	/** Sous la moitié de sa vie. Valeur de départ : 5 s. */
	UPROPERTY(EditAnywhere, config, Category = "3. Souffle au sol", meta = (DisplayName = "Attente entre deux souffles, blessé", ClampMin = "0.5", ClampMax = "120", ForceUnits = "s"))
	float AttenteSouffleBlesse = 5.f;

	/** Valeur de départ : 1,1 s. */
	UPROPERTY(EditAnywhere, config, Category = "3. Souffle au sol", meta = (DisplayName = "Alerte du souffle", ClampMin = "0.2", ClampMax = "5", ForceUnits = "s"))
	float AlerteSouffle = 1.1f;

	/** C'est le moment de le frapper. Valeur de départ : 1,4 s. */
	UPROPERTY(EditAnywhere, config, Category = "3. Souffle au sol", meta = (DisplayName = "Repos après le souffle", ClampMin = "0", ClampMax = "10", ForceUnits = "s"))
	float ReposSouffle = 1.4f;

	/** Valeur de départ : 56. */
	UPROPERTY(EditAnywhere, config, Category = "3. Souffle au sol", meta = (DisplayName = "Dégâts du souffle", ClampMin = "0", ClampMax = "1000"))
	float DegatsSouffle = 56.f;

	/** Valeur de départ : 1625 cm. */
	UPROPERTY(EditAnywhere, config, Category = "3. Souffle au sol", meta = (DisplayName = "Portée du souffle", ClampMin = "200", ClampMax = "4000", ForceUnits = "cm"))
	float PorteeSouffle = 1625.f;

	/** Par seconde. Valeur de départ : 22. */
	UPROPERTY(EditAnywhere, config, Category = "3. Souffle au sol", meta = (DisplayName = "Dégâts du feu laissé au sol", ClampMin = "0", ClampMax = "500"))
	float DegatsFeuSol = 22.f;

	/** C'est là qu'on le blesse. Valeur de départ : 26 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. Dans le ciel", meta = (DisplayName = "Temps au sol", ClampMin = "2", ClampMax = "300", ForceUnits = "s"))
	float TempsSol = 26.f;

	/** Valeur de départ : 5 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. Dans le ciel", meta = (DisplayName = "Temps dans le ciel, au moins", ClampMin = "1", ClampMax = "120", ForceUnits = "s"))
	float CielMin = 5.f;

	/** Valeur de départ : 7 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. Dans le ciel", meta = (DisplayName = "Temps dans le ciel, au plus", ClampMin = "1", ClampMax = "120", ForceUnits = "s"))
	float CielMax = 7.f;

	/** Valeur de départ : 2,8 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. Dans le ciel", meta = (DisplayName = "Attente entre deux souffles du ciel, au moins", ClampMin = "0.3", ClampMax = "60", ForceUnits = "s"))
	float AttenteCielMin = 2.8f;

	/** Valeur de départ : 4,2 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. Dans le ciel", meta = (DisplayName = "Attente entre deux souffles du ciel, au plus", ClampMin = "0.3", ClampMax = "60", ForceUnits = "s"))
	float AttenteCielMax = 4.2f;

	/** Valeur de départ : 1,3 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. Dans le ciel", meta = (DisplayName = "Alerte du souffle du ciel", ClampMin = "0.2", ClampMax = "5", ForceUnits = "s"))
	float AlerteCiel = 1.3f;

	/** Valeur de départ : 53. */
	UPROPERTY(EditAnywhere, config, Category = "4. Dans le ciel", meta = (DisplayName = "Dégâts du souffle du ciel", ClampMin = "0", ClampMax = "1000"))
	float DegatsCiel = 53.f;

	/** Valeur de départ : 1400 cm. */
	UPROPERTY(EditAnywhere, config, Category = "4. Dans le ciel", meta = (DisplayName = "Longueur de la bande de feu", ClampMin = "200", ClampMax = "4000", ForceUnits = "cm"))
	float LongueurCiel = 1400.f;

	/** Valeur de départ : 442 cm. */
	UPROPERTY(EditAnywhere, config, Category = "4. Dans le ciel", meta = (DisplayName = "Largeur de la bande de feu", ClampMin = "50", ClampMax = "2000", ForceUnits = "cm"))
	float LargeurCiel = 442.f;

	/** Valeur de départ : 1,8 s. */
	UPROPERTY(EditAnywhere, config, Category = "4. Dans le ciel", meta = (DisplayName = "Alerte avant qu'il se pose", ClampMin = "0.3", ClampMax = "10", ForceUnits = "s"))
	float AlerteAtterrit = 1.8f;

	/** Valeur de départ : 63. */
	UPROPERTY(EditAnywhere, config, Category = "4. Dans le ciel", meta = (DisplayName = "Dégâts quand il se pose", ClampMin = "0", ClampMax = "1000"))
	float DegatsAtterrit = 63.f;

	/** Valeur de départ : 780 cm. */
	UPROPERTY(EditAnywhere, config, Category = "4. Dans le ciel", meta = (DisplayName = "Rayon quand il se pose", ClampMin = "50", ClampMax = "3000", ForceUnits = "cm"))
	float RayonAtterrit = 780.f;

	/** Un héros court à 600 environ. Valeur de départ : 330 cm par seconde. */
	UPROPERTY(EditAnywhere, config, Category = "5. Déplacement, pauses et renforts", meta = (DisplayName = "Vitesse de marche", ClampMin = "0", ClampMax = "1500", ForceUnits = "cm/s"))
	float MarcheVitesse = 330.f;

	/** Valeur de départ : 480 cm par seconde. */
	UPROPERTY(EditAnywhere, config, Category = "5. Déplacement, pauses et renforts", meta = (DisplayName = "Vitesse quand sa proie est loin", ClampMin = "0", ClampMax = "1500", ForceUnits = "cm/s"))
	float Trot = 480.f;

	/** Valeur de départ : 1,1 s. */
	UPROPERTY(EditAnywhere, config, Category = "5. Déplacement, pauses et renforts", meta = (DisplayName = "Pause entre deux attaques", ClampMin = "0", ClampMax = "20", ForceUnits = "s"))
	float Repos = 1.1f;

	/** Sous la moitié de sa vie. Valeur de départ : 0,7 s. */
	UPROPERTY(EditAnywhere, config, Category = "5. Déplacement, pauses et renforts", meta = (DisplayName = "Pause entre deux attaques, blessé", ClampMin = "0", ClampMax = "20", ForceUnits = "s"))
	float ReposBlesse = 0.7f;

	/** Valeur de départ : 130 %. */
	UPROPERTY(EditAnywhere, config, Category = "5. Déplacement, pauses et renforts", meta = (DisplayName = "Dégâts qu'il reçoit à bout de souffle", ClampMin = "0", ClampMax = "1000", ForceUnits = "%"))
	float DegatsFatigue = 130.f;

	/** Valeur de départ : 3. */
	UPROPERTY(EditAnywhere, config, Category = "5. Déplacement, pauses et renforts", meta = (DisplayName = "Feux follets appelés d'un coup", ClampMin = "0", ClampMax = "20"))
	int32 Renforts = 3;

	/** Valeur de départ : 22 s. */
	UPROPERTY(EditAnywhere, config, Category = "5. Déplacement, pauses et renforts", meta = (DisplayName = "Attente entre deux renforts", ClampMin = "1", ClampMax = "300", ForceUnits = "s"))
	float AttenteRenforts = 22.f;

protected:
	virtual FString Aide() const override { return TEXT("Le boss de l'étage 5, au sommet."); }
};

/** Les animations. Le détail d'un geste : ArcGestes.h. */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Animations"))
class ARCANES_API UArcReglagesAnimations : public UArcReglages
{
	GENERATED_BODY()

public:
	UArcReglagesAnimations();
	virtual void Appliquer() const override;
	virtual FString Titre() const override { return TEXT("10. Animations"); }

	/** Choisis un geste, lance le jeu et va voir ce boss (F2) : il le répète sans arrêt, pour que tu voies tes changements. Remets (aucun) à la fin. */
	UPROPERTY(EditAnywhere, Transient, Category = "1. Essayer un geste", meta = (DisplayName = "Geste à répéter en boucle"))
	EArcMonsterAct Essai = EArcMonsterAct::Aucun;

	/** Le temps d'élan pendant l'essai, avant que le coup tombe. */
	UPROPERTY(EditAnywhere, Transient, Category = "1. Essayer un geste", meta = (DisplayName = "Temps d'élan de l'essai", ClampMin = "0.1", ClampMax = "5", ForceUnits = "s"))
	float ElanEssai = 1.f;

	UPROPERTY(EditAnywhere, config, Category = "2. La Matriarche", meta = (DisplayName = "Appelle un tentacule"))
	FArcGeste PieuvreInvoque = EArcMonsterAct::PieuvreInvoque;

	UPROPERTY(EditAnywhere, config, Category = "2. La Matriarche", meta = (DisplayName = "Lâche son encre"))
	FArcGeste PieuvreEncre = EArcMonsterAct::PieuvreEncre;

	UPROPERTY(EditAnywhere, config, Category = "2. La Matriarche", meta = (DisplayName = "Crache"))
	FArcGeste PieuvreCrache = EArcMonsterAct::PieuvreCrache;

	UPROPERTY(EditAnywhere, config, Category = "3. Micacaël", meta = (DisplayName = "Poing gauche"))
	FArcGeste MicaPoingG = EArcMonsterAct::MicaPoingG;

	UPROPERTY(EditAnywhere, config, Category = "3. Micacaël", meta = (DisplayName = "Poing droit"))
	FArcGeste MicaPoingD = EArcMonsterAct::MicaPoingD;

	UPROPERTY(EditAnywhere, config, Category = "3. Micacaël", meta = (DisplayName = "Les deux poings"))
	FArcGeste MicaEcrase = EArcMonsterAct::MicaEcrase;

	UPROPERTY(EditAnywhere, config, Category = "3. Micacaël", meta = (DisplayName = "Lance ses bombes"))
	FArcGeste MicaMerde = EArcMonsterAct::MicaMerde;

	UPROPERTY(EditAnywhere, config, Category = "3. Micacaël", meta = (DisplayName = "Lance du Noupila"))
	FArcGeste MicaNutella = EArcMonsterAct::MicaNutella;

	UPROPERTY(EditAnywhere, config, Category = "3. Micacaël", meta = (DisplayName = "Cri"))
	FArcGeste MicaCri = EArcMonsterAct::MicaCri;

	UPROPERTY(EditAnywhere, config, Category = "3. Micacaël", meta = (DisplayName = "Mue"))
	FArcGeste MicaMue = EArcMonsterAct::MicaMue;

	UPROPERTY(EditAnywhere, config, Category = "3. Micacaël", meta = (DisplayName = "Tourbillon"))
	FArcGeste MicaTourbillon = EArcMonsterAct::MicaTourbillon;

	UPROPERTY(EditAnywhere, config, Category = "4. Le Maître de forge", meta = (DisplayName = "Balayage vers la gauche"))
	FArcGeste ForgeBalaieG = EArcMonsterAct::ForgeBalaieG;

	UPROPERTY(EditAnywhere, config, Category = "4. Le Maître de forge", meta = (DisplayName = "Balayage vers la droite"))
	FArcGeste ForgeBalaieD = EArcMonsterAct::ForgeBalaieD;

	UPROPERTY(EditAnywhere, config, Category = "4. Le Maître de forge", meta = (DisplayName = "Grand coup de marteau"))
	FArcGeste ForgeEcrase = EArcMonsterAct::ForgeEcrase;

	UPROPERTY(EditAnywhere, config, Category = "4. Le Maître de forge", meta = (DisplayName = "Coup de pied"))
	FArcGeste ForgePied = EArcMonsterAct::ForgePied;

	UPROPERTY(EditAnywhere, config, Category = "4. Le Maître de forge", meta = (DisplayName = "Frappe l'enclume"))
	FArcGeste ForgeEnclume = EArcMonsterAct::ForgeEnclume;

	UPROPERTY(EditAnywhere, config, Category = "4. Le Maître de forge", meta = (DisplayName = "Prend feu"))
	FArcGeste ForgeColere = EArcMonsterAct::ForgeColere;

	UPROPERTY(EditAnywhere, config, Category = "5. Le Cavalier et le Cri", meta = (DisplayName = "Cavalier : charge"))
	FArcGeste CavCharge = EArcMonsterAct::CavCharge;

	UPROPERTY(EditAnywhere, config, Category = "5. Le Cavalier et le Cri", meta = (DisplayName = "Cavalier : lance à gauche"))
	FArcGeste CavConeG = EArcMonsterAct::CavConeG;

	UPROPERTY(EditAnywhere, config, Category = "5. Le Cavalier et le Cri", meta = (DisplayName = "Cavalier : lance à droite"))
	FArcGeste CavConeD = EArcMonsterAct::CavConeD;

	UPROPERTY(EditAnywhere, config, Category = "5. Le Cavalier et le Cri", meta = (DisplayName = "Cavalier : le cheval s'écroule"))
	FArcGeste CavChute = EArcMonsterAct::CavChute;

	UPROPERTY(EditAnywhere, config, Category = "5. Le Cavalier et le Cri", meta = (DisplayName = "Le Cri : hurle"))
	FArcGeste CriHurle = EArcMonsterAct::CriHurle;

	UPROPERTY(EditAnywhere, config, Category = "6. Le Peintre et son autoportrait", meta = (DisplayName = "Coup de pinceau"))
	FArcGeste PeintrePinceau = EArcMonsterAct::PeintrePinceau;

	UPROPERTY(EditAnywhere, config, Category = "6. Le Peintre et son autoportrait", meta = (DisplayName = "Mâchoires"))
	FArcGeste PeintreMachoire = EArcMonsterAct::PeintreMachoire;

	UPROPERTY(EditAnywhere, config, Category = "6. Le Peintre et son autoportrait", meta = (DisplayName = "Jet"))
	FArcGeste PeintreJet = EArcMonsterAct::PeintreJet;

	UPROPERTY(EditAnywhere, config, Category = "6. Le Peintre et son autoportrait", meta = (DisplayName = "Bouclier"))
	FArcGeste PeintreProtege = EArcMonsterAct::PeintreProtege;

	UPROPERTY(EditAnywhere, config, Category = "6. Le Peintre et son autoportrait", meta = (DisplayName = "Anime une toile"))
	FArcGeste PeintreAnime = EArcMonsterAct::PeintreAnime;

	UPROPERTY(EditAnywhere, config, Category = "6. Le Peintre et son autoportrait", meta = (DisplayName = "Colère"))
	FArcGeste PeintreColere = EArcMonsterAct::PeintreColere;

	UPROPERTY(EditAnywhere, config, Category = "6. Le Peintre et son autoportrait", meta = (DisplayName = "Saute du balcon"))
	FArcGeste PeintreSaut = EArcMonsterAct::PeintreSaut;

	UPROPERTY(EditAnywhere, config, Category = "6. Le Peintre et son autoportrait", meta = (DisplayName = "Coup de pied"))
	FArcGeste PeintrePied = EArcMonsterAct::PeintrePied;

	UPROPERTY(EditAnywhere, config, Category = "7. Vorgath", meta = (DisplayName = "Morsure"))
	FArcGeste DragonMorsure = EArcMonsterAct::DragonMorsure;

	UPROPERTY(EditAnywhere, config, Category = "7. Vorgath", meta = (DisplayName = "Griffe gauche"))
	FArcGeste DragonGriffeG = EArcMonsterAct::DragonGriffeG;

	UPROPERTY(EditAnywhere, config, Category = "7. Vorgath", meta = (DisplayName = "Griffe droite"))
	FArcGeste DragonGriffeD = EArcMonsterAct::DragonGriffeD;

	UPROPERTY(EditAnywhere, config, Category = "7. Vorgath", meta = (DisplayName = "Coup de queue"))
	FArcGeste DragonQueue = EArcMonsterAct::DragonQueue;

	UPROPERTY(EditAnywhere, config, Category = "7. Vorgath", meta = (DisplayName = "Souffle vers la gauche"))
	FArcGeste DragonBalaieG = EArcMonsterAct::DragonBalaieG;

	UPROPERTY(EditAnywhere, config, Category = "7. Vorgath", meta = (DisplayName = "Souffle vers la droite"))
	FArcGeste DragonBalaieD = EArcMonsterAct::DragonBalaieD;

	UPROPERTY(EditAnywhere, config, Category = "7. Vorgath", meta = (DisplayName = "Souffle depuis le ciel"))
	FArcGeste DragonSouffleCiel = EArcMonsterAct::DragonSouffleCiel;

	UPROPERTY(EditAnywhere, config, Category = "8. Attaque des petits ennemis", meta = (DisplayName = "Gobelin"))
	FArcAllure AttaqueGobelin;

	UPROPERTY(EditAnywhere, config, Category = "8. Attaque des petits ennemis", meta = (DisplayName = "Squelette archer"))
	FArcAllure AttaqueSquelette;

	UPROPERTY(EditAnywhere, config, Category = "8. Attaque des petits ennemis", meta = (DisplayName = "Armure creuse"))
	FArcAllure AttaqueArmure;

	UPROPERTY(EditAnywhere, config, Category = "8. Attaque des petits ennemis", meta = (DisplayName = "Feu follet"))
	FArcAllure AttaqueFollet;

	UPROPERTY(EditAnywhere, config, Category = "8. Attaque des petits ennemis", meta = (DisplayName = "Mutant toxique"))
	FArcAllure AttaqueMutant;

	UPROPERTY(EditAnywhere, config, Category = "8. Attaque des petits ennemis", meta = (DisplayName = "Anguillard"))
	FArcAllure AttaqueAnguille;

	UPROPERTY(EditAnywhere, config, Category = "8. Attaque des petits ennemis", meta = (DisplayName = "Ogre"))
	FArcAllure AttaqueOgre;

	UPROPERTY(EditAnywhere, config, Category = "8. Attaque des petits ennemis", meta = (DisplayName = "Tentacule"))
	FArcAllure AttaqueTentacule;

protected:
	virtual FString Aide() const override { return TEXT("Ces réglages changent ce qu'on voit. Le moment, la taille et les dégâts d'un coup se règlent sur la page du boss."); }
};
