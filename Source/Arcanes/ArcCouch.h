// Couch coop : jusqu'à 4 joueurs sur le même PC, une manette chacun (un seul peut prendre le clavier et la souris).
// - UArcCouch : qui joue avec quel appareil, écran d'arrivée (touche J ou menu principal), manette libre + Start en
//   pleine partie. Les manettes sont aiguillées ici, sans dépendre des numéros que Windows leur donne.
// - AArcCouchCamera : une seule image pour tout le monde, qui montre toute la salle.
#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ArcRoomView.h"
#include "ArcCouch.generated.h"

class ULocalPlayer;
class APlayerController;
class AArcHero;
class AArcPlayerController;
struct FKeyEvent;
struct FAnalogInputEvent;

/** Une place sur le canapé. */
struct FArcSeat
{
	bool bKeyboard = false;
	bool bBot = false; // joueur d'essai, sans appareil (Arc_CouchTest)
	FInputDeviceId Pad = INPUTDEVICEID_NONE;
	TWeakObjectPtr<ULocalPlayer> Player;
};

UCLASS()
class ARCANES_API UArcCouch : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxSeats = 4;

	static UArcCouch* Get(const UObject* Context);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Écran « chacun prend sa manette ». Met la partie en pause (hors réseau). À appeler depuis le menu principal. */
	UFUNCTION(BlueprintCallable, Category = "Couch coop")
	void OpenLobby();

	UFUNCTION(BlueprintCallable, Category = "Couch coop")
	void CloseLobby();

	/** Un menu à navigation manette est ouvert : on laisse Unreal recevoir les manettes. */
	UFUNCTION(BlueprintCallable, Category = "Couch coop")
	void SetMenuOpen(bool bOpen);

	/** Retour au menu principal : il ne reste que le premier joueur, sans manette attribuée. */
	void Reset();

	bool IsLobbyOpen() const { return bLobby; }
	const TArray<FArcSeat>& GetLobbySeats() const { return Draft; }

	/** Plusieurs joueurs sur ce PC. */
	bool IsActive() const;
	/** Toujours faux : la caméra montre toute la salle. L'ATH sait encore dessiner un écran coupé, il ne s'en sert plus. */
	bool IsSplit() const { return false; }
	bool IsPadOnly(const ULocalPlayer* Player) const;
	/** Sa manette, INPUTDEVICEID_NONE s'il n'en a pas encore touché une. */
	FInputDeviceId PadOf(const ULocalPlayer* Player) const;
	TArray<AArcPlayerController*> Controllers() const;

	void AddTestPlayer();
	bool bBotsPickHero = true; // faux : l'essai des héros aussi
	bool bBotsChoose = true; // faux : l'essai des cartes choisit à la place des joueurs simulés

	/** Crée la caméra de groupe si ce monde n'en a pas (nouvelle partie, nouveau joueur). */
	void EnsureCamera();

	// ----- Appelé par le préprocesseur d'entrées et la caméra -----
	bool HandleKey(const FKeyEvent& E, bool bDown);
	bool HandleAnalog(const FAnalogInputEvent& E);
	/** Une seule image : sans cela, Unreal coupe l'écran dès qu'un deuxième joueur existe. */
	void KeepOneScreen();
	void DriveBots(float Time);

private:
	bool LobbyKey(const FKeyEvent& E, bool bDown);
	void ConfirmLobby();
	bool JoinWithPad(FInputDeviceId Pad);
	void ApplySeats(TArray<FArcSeat> NewSeats);
	ULocalPlayer* AddLocalPlayer();
	void ReleaseInputs();
	void SetPaused(bool bPause);
	static bool PadLost(const FArcSeat& Seat); // manette éteinte ou débranchée
	FArcSeat* FindSeat(TArray<FArcSeat>& In, FInputDeviceId Pad);
	AArcPlayerController* PrimaryController() const;

	TSharedPtr<class FArcCouchInput> Input;
	TArray<FArcSeat> Seats; // vide = partie solo, Unreal gère tout
	TArray<FArcSeat> Draft;
	FInputDeviceId SoloPad = INPUTDEVICEID_NONE;
	bool bLobby = false;
	bool bMenuOpen = false;
	bool bPausedByLobby = false;
};

UCLASS()
class ARCANES_API AArcCouchCamera : public ACameraActor
{
	GENERATED_BODY()

public:
	AArcCouchCamera();
	virtual void Tick(float DeltaSeconds) override;

private:
	FArcRoomView RoomView;
};
