// Contrôles façon arène vue de haut : clic droit pour bouger, clic gauche attaque, Q W E sorts, D relique,
// Espace roulade ; ou les touches pour bouger (Options, Confort, Clavier). Manette : stick gauche bouger, RT attaque, X Y B sorts, LB relique, LT bouclier du guerrier, A roulade ; le héros vise tout seul,
// le stick droit permet de viser soi-même, la croix vers le haut met les sorts en automatique, vers la droite ouvre la fiche (C au clavier).
// Share (le petit bouton à gauche) ou I : le sac à dos, seulement seul ; à plusieurs, Share garde l'écran « Qui joue ? » (J au clavier).
// Les touches sont créées en code (Enhanced Input), aucun fichier à configurer.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ArcConfortCore.h"
#include "InputActionValue.h"
#include "ArcPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
class AArcHero;

UCLASS()
class ARCANES_API AArcPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** Referme la carte, ou la fiche de ce joueur. Faux si rien n'était ouvert. */
	bool CloseSheet();
	/** Quitte la conversation en cours. Faux s'il n'y en a pas. */
	bool StopTalk();

	AArcPlayerController();

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void Tick(float DeltaSeconds) override;

	AArcHero* GetHero() const;
	bool IsUsingGamepad() const { return bGamepadAim; }
	/** Un bouton de manette vient de servir (les sticks le signalent eux-mêmes) : l'affichage passe à la manette, même en pause. */
	void NotePad();

	/** Sorts automatiques à la manette, propres à ce joueur (au départ : le réglage du menu Options). */
	void SetAutoCast(bool bOn) { bAutoCast = bOn; }
	bool IsAutoCastOn() const { return bAutoCast; }

	// ----- Confort (ArcConfort.h) -----
	ArcConfort::FBuzzer Buzzer;
	FDynamicForceFeedbackHandle BuzzHandle = 0;
	/** Remet les touches du clavier selon le réglage du joueur. */
	void MapKeyboard();

	/** Carte en surbrillance quand on choisit à la manette. */
	int32 GetPadCard() const { return PadCard; }
	void SetPadCard(int32 At) { PadCard = At; }
	void ResetPadCard(int32 At = 0) { PadCard = At; bStickNav = bStickRise = bStickHeld; } // le stick doit d'abord revenir au centre

	// ----- Commandes console (touche ² ou `) -----
	UFUNCTION(Exec) void Arc_Aide();
	UFUNCTION(Exec) void Arc_Dieu();
	UFUNCTION(Exec) void Arc_Monstre(const FString& Kind);
	UFUNCTION(Exec) void Arc_Champion(const FString& Kind);
	UFUNCTION(Exec) void Arc_Statut(const FString& Name);
	UFUNCTION(Exec) void Arc_Element(const FString& Name);
	UFUNCTION(Exec) void Arc_Niveau();
	UFUNCTION(Exec) void Arc_Manche(int32 Round);
	UFUNCTION(Exec) void Arc_Debug();
	UFUNCTION(Exec) void Arc_Stuff(int32 Level);
	UFUNCTION(Exec) void Arc_Tuer();
	UFUNCTION(Exec) void Arc_Objet(const FString& Id);
	UFUNCTION(Exec) void Arc_Boss(const FString& Which);
	UFUNCTION(Exec) void Arc_Classe(const FString& Id);
	UFUNCTION(Exec) void Arc_Parure(const FString& List);
	UFUNCTION(Exec) void Arc_Heberger();
	UFUNCTION(Exec) void Arc_Rejoindre(const FString& Address);
	UFUNCTION(Exec) void Arc_Intro();
	UFUNCTION(Exec) void Arc_Etage();
	UFUNCTION(Exec) void Arc_Arbre();
	UFUNCTION(Exec) void Arc_Magasin();
	UFUNCTION(Exec) void Arc_Tempete(const FString& Which);
	UFUNCTION(Exec) void Arc_Couch();
	UFUNCTION(Exec) void Arc_CouchTest();
	UFUNCTION(Exec) void Arc_Auto();

	UFUNCTION(Server, Reliable)
	void ServerDebug(const FString& Cmd, const FString& Arg, FVector Aim);

	/** Cette machine veut passer la cinématique (AArcCine::Press). */
	UFUNCTION(Server, Reliable)
	void ServerSkipScene();

private:
	UInputAction* MakeAction(const TCHAR* Name, bool bAxis2D = false, bool bAxis1D = false);
	void MapKey(UInputAction* A, const FKey& K, bool bDeadZone = false);

	void OnMoveHeld(const FInputActionValue& V);
	void OnMoveStarted(const FInputActionValue& V);
	void OnAttackStart(const FInputActionValue& V);
	void OnAttackStop(const FInputActionValue& V);
	void OnPadAttackStart(const FInputActionValue& V);
	void OnStickMove(const FInputActionValue& V);
	void OnStickMoveStop(const FInputActionValue& V);
	void OnStickAim(const FInputActionValue& V);
	void OnKeyMove(const FInputActionValue& V);
	void OnKeyMoveStop(const FInputActionValue& V);
	void OnZoom(const FInputActionValue& V);
	void OnDodge(const FInputActionValue& V);
	void OnDodgeStop(const FInputActionValue& V);
	void CastSlot(int32 Slot);
	void Pick(int32 Index);
	void OnQ() { CastSlot(1); }
	void OnW() { CastSlot(2); }
	void OnE();
	/** La relique ; ou la dynamite allumée à ses pieds, qu'il renvoie ; ou le levier du train. */
	void OnRelic();
	/** Bouclier du guerrier ; à la manette, LT reste la relique pour les autres classes. */
	void OnGuardStart(const FInputActionValue& V);
	void OnGuardStop(const FInputActionValue& V);
	void OnPadGuardStart(const FInputActionValue& V);
	void MovePadCard(int32 Step);
	/** Le sac à dos. Faux : pas de sac ici. */
	bool ToggleBag();
	void OnBag();
	void OnPhone();
	void OnTable();
	void OnPadLeft() { IsMyMenuOpen() ? MovePadCard(-1) : TurnPadSheet(-1); }
	void OnPadRight() { IsMyMenuOpen() ? MovePadCard(1) : TurnPadSheet(1); }
	void TurnPadSheet(int32 Step) { NotePad(); TurnSheet(Step); } // en pause, les touches affichées ne changeraient pas toutes seules
	/** Fiche du personnage : ouvrir, tourner la page, fermer. */
	void TurnSheet(int32 Step);
	void OnSheet();
	bool IsMySheetOpen() const;
	void OnPadUp();
	/** Les cartes affichées attendent le choix de ce joueur. */
	bool IsMyMenuOpen() const;
	/** Les chiffres du clavier ; dans l'arbre, ils ne servent qu'à choisir l'emplacement d'un sort. */
	void PickKey(int32 Index);
	void OnPick1() { PickKey(0); }
	void OnPick2() { PickKey(1); }
	void OnPick3() { PickKey(2); }
	void OnPick4() { PickKey(3); }
	void OnPick5() { PickKey(4); }
	void OnPick6() { PickKey(5); }
	/** L'arbre de compétences est ouvert pour ce joueur. */
	bool IsMyTreeOpen() const;
	void OnTree();
	/** Le grand pouvoir de l'arbre. */
	void OnPower();
	void OnDbgGod() { Debug(TEXT("dieu")); }
	void OnDbgMonster() { Debug(TEXT("monstre")); }
	void OnDbgLevel() { Debug(TEXT("niveau")); }
	void OnDbgRound() { Debug(TEXT("manche")); }
	void OnDbgItem() { Debug(TEXT("objet")); }
	void OnDbgOcto() { Debug(TEXT("boss"), TEXT("pieuvre")); }
	void OnDbgMica() { Debug(TEXT("boss"), TEXT("micacael")); }
	void OnDbgDragon() { Debug(TEXT("boss"), TEXT("dragon")); }
	void ToggleDebug();
	void ToggleMap();
	void ToggleStopMotion();
	void OnSkip();
	/** Start ou Échap : passe la cinématique, sinon menu pause. */
	void OnPause();
	/** Share : le sac quand on est seul ; sinon, comme J, l'écran « Qui joue ? ». */
	void OnCouch();
	/** Le HUD qui dessine pour ce joueur : celui du premier joueur quand tout le monde partage l'image. */
public:
	class AArcHUD* GetSharedHUD() const;
private:
	bool InIntro() const;
	void OnDbgFloor() { Debug(TEXT("etage")); }
	void Debug(FString Cmd, FString Arg = FString());
	bool CursorGround(FVector& Out) const;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> Context;

	UPROPERTY()
	TArray<TObjectPtr<UInputAction>> Actions;

	/** Celles qui changent avec le réglage du clavier : bouger à la souris, bouger aux touches, sorts 1 à 3, relique, compétence. */
	UPROPERTY()
	TArray<TObjectPtr<UInputAction>> Keyed;

	FVector2D AimStick = FVector2D::ZeroVector;
	bool bGamepadAim = false;
	bool bAutoCast = false;
	int32 PadCard = 0;
	bool bStickHeld = false;
	bool bStickRise = false; // la même chose, de haut en bas (l'arbre)
	bool bStickNav = false; // le stick a déjà changé de carte, il doit revenir au centre
	double LastStickAim = -10.0;
	double LastPad = -10.0;   // dernière utilisation d'un stick
	double LastMouse = -10.0; // dernier mouvement de souris
	double LastClickFx = 0.0;
};
