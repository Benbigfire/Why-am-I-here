// Essai automatique de l'ATH et du choix de capacité : joue les étapes, vérifie les règles, photographie les écrans.
// Lancé par Outils/essai_ath.ps1 (-ArcEssaiAth=<classe>, et -ArcEssaiCoop pour deux joueurs). Absent du jeu livré.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcSave.h"
#include "ArcEssaiAth.generated.h"

class AArcHero;
class AArcPlayerController;

UCLASS(NotPlaceable)
class ARCANES_API AArcEssaiAth : public AActor
{
	GENERATED_BODY()

public:
	AArcEssaiAth();
	static void StartIfAsked(UWorld* W);
	virtual void Tick(float DeltaSeconds) override;

private:
	void Check(bool bOk, const FString& What);
	void Photo(const TCHAR* Name);
	void Next(double Wait);
	void Solo(AArcPlayerController* PC, AArcHero* H);
	/** Cartes de capacité et compteur : seul, puis à deux et à quatre sur le canapé. */
	void Choices(AArcPlayerController* PC, AArcHero* H);
	/** Toutes les améliorations, trois par trois (-ArcEssaiAth=icones), dans ArcEssaiIcones.cpp. */
	void Icons(AArcPlayerController* PC, AArcHero* H);
	/** La fiche du personnage (-ArcEssaiAth=fiche1, fiche3, fiche4), dans ArcEssaiFiche.cpp. */
	void Sheets(AArcPlayerController* PC, AArcHero* H);
	/** Un héros pris est verrouillé pour les autres (-ArcEssaiAth=heros2 à heros4). */
	void Picks(AArcPlayerController* PC, AArcHero* H);
	void Bosses(AArcPlayerController* PC, AArcHero* H);
	/** L'interface réglée par le joueur (-ArcEssaiAth=interface). N'enregistre rien. */
	void Interface(AArcPlayerController* PC, AArcHero* H);
	/** Le bouclier du guerrier (-ArcEssaiAth=parade), dans ArcEssaiParade.cpp. */
	void Parade(AArcPlayerController* PC, AArcHero* H);
	/** Sauvegarder, tomber, reprendre (-ArcEssaiAth=sauvegarde), dans ArcEssaiSauvegarde.cpp. Son fichier est à part. */
	void Saves(AArcPlayerController* PC, AArcHero* H);
	/** La grande carte (-ArcEssaiAth=ouest), dans ArcEssaiOuest.cpp : quartiers qui arrivent et partent, sauvegarde, reprise. */
	void West(AArcPlayerController* PC, AArcHero* H);
	/** La distillerie (-ArcEssaiAth=distillerie), dans ArcEssaiDistillerie.cpp : porte, bandits, otage, bonbons, sauvegarde. */
	void Sugar(AArcPlayerController* PC, AArcHero* H);
	/** Entre la tour et le désert (-ArcEssaiAth=entremonde), dans ArcEssaiEntremonde.cpp. */
	void Between(AArcPlayerController* PC, AArcHero* H);
	/** Parler aux habitants (-ArcEssaiAth=paroles), dans ArcEssaiParole.cpp : bulles, mémoire, reprise. */
	void Talks(AArcPlayerController* PC, AArcHero* H);
	void Clay(AArcPlayerController* PC, AArcHero* H);
	/** La table de fabrication et les armes (-ArcEssaiAth=table), dans ArcEssaiTable.cpp. */
	void Craft(AArcPlayerController* PC, AArcHero* H);
	/** Quêtes et sac (-ArcEssaiAth=quetes), dans ArcEssaiQuetes.cpp : donner, ramasser, vagues, trop tard, journal, reprise. */
	void Quests(AArcPlayerController* PC, AArcHero* H);
	/** Le téléphone du sage (-ArcEssaiAth=telephone), dans ArcEssaiTelephone.cpp. */
	void Phone(AArcPlayerController* PC, AArcHero* H);
	/** La quête du sage caché (-ArcEssaiAth=sage), dans ArcEssaiSage.cpp : du désert au dernier socle. */
	void Sage(AArcPlayerController* PC, AArcHero* H);
	void Host(AArcPlayerController* PC, AArcHero* H);
	void Guest(AArcPlayerController* PC, AArcHero* H);
	void Finish();

	FString Folder;
	FString ClassName;
	bool bCoop = false;
	int32 Step = 0;
	double Until = 0.0;
	double Since = 0.0;
	double Frozen = 0.0;
	int32 Failures = 0;
	int32 Players = 1;
	int32 Shot = 0;
	int32 Lap = 0; // une étape qui se répète
	bool bApart = false;
	int32 Trio = 0; // prochaine amélioration à montrer
	bool bSawElement = false;
	bool bSawSwap = false;
	TWeakObjectPtr<class AArcMonster> Foe;
	float FoeLife = 0.f;
	FArcSavedRun Kept;
	int32 Crates = 0;
};
