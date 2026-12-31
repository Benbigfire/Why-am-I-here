// Le téléphone du sage : on fait défiler sans fin des photos et des messages. Seul et hors ligne, hors combat : le jeu est en pause tant qu'il est sorti.
// Le fil et ce qu'il dessine : ArcTelephoneCore.h. Son dessin : ArcHUDTelephone.cpp. Les textes : Content/Arc/Textes/telephone.txt, relu à chaque ouverture.
// Les images : Content/Arc/Telephone, de simples fichiers, rien à importer. Seules celles autour de l'écran sont en mémoire.
//
//   UArcTelephone::Get(this)->Give();        le sage le donne (sauvegardé avec la partie ; sans effet la deuxième fois)
// Une publication avec une ligne « piste : » fait commencer une quête de quetes.txt « donnée par : téléphone » (UArcQuetes::Start) : X ou E.
//
//   UArcTelephone::Get(this)->Open(PC);      le sortir : O, ou clic du stick droit
#pragma once

#include "CoreMinimal.h"
#include "ArcTelephoneCore.h"
#include "Async/Future.h"
#include "ImageCore.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ArcTelephone.generated.h"

class AArcHero;
class AArcPlayerController;
class UTexture2D;
struct FAnalogInputEvent;
struct FArcSavedRun;
struct FKeyEvent;

UCLASS()
class ARCANES_API UArcTelephone : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UArcTelephone* Get(const UObject* Context);
	static bool IsOpen(const UObject* Context);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Il est à lui, pour toute la partie. */
	void Give();
	bool Has() const { return bHas; }
	/** Le clic du stick droit est à lui : il l'a, et ce n'est pas un combat. Sinon ce bouton lance le pouvoir de l'arbre (UArcVoie). */
	static bool TakesStick(const UObject* Context);
	/** Faux : pas de téléphone, un combat, à plusieurs... Il garde sa place dans la poche. */
	bool Open(AArcPlayerController* PC);
	void Close();

	/** Sauvegarde. Restore(nul) : une partie neuve. */
	void StoreTo(FArcSavedRun& Run) const;
	void Restore(const FArcSavedRun* From);

	/** Appelé par l'ATH à chaque image. Nul : il vient d'être rangé. Wide et Mouse : pour un écran de 1080 de haut. */
	const ArcTel::FFeed* Refresh(const UObject* Context, float Wide, const FVector2D* Mouse, const ArcTel::FMeasure& Measure, float MeasureKey);
	/** Nul : pas encore arrivée. */
	UTexture2D* Picture(const std::string& File) const;
	bool IsPad() const { return bPad; }
	/** Suivre la piste d'une publication : sa quête commence. */
	void Trail(int32 Item);
	/** Essais automatiques. */
	ArcTel::FFeed& Edit() { return Feed; }
	int32 NumPictures() const { return Pictures.Num(); }

	// ----- Appelé par le préprocesseur d'entrées -----
	bool HandleKey(const FKeyEvent& E);
	bool HandleAnalog(const FAnalogInputEvent& E);
	bool HandleMouse(const FKey& Button, bool bDown);
	bool HandleWheel(float Delta);
	void MouseMoved(const FVector2D& Delta);

private:
	bool Takes() const; // sorti, et la fenêtre du jeu est devant
	void Like(int32 Item);
	void Away(); // le joueur le range
	void Keep();
	/** Fait venir les images voulues, une lecture à la fois par image, et rend les autres. */
	void Fetch();

	TSharedPtr<class FArcTelephoneInput> Input;
	ArcTel::FFeed Feed;
	std::set<std::string> Liked;
	TWeakObjectPtr<AArcPlayerController> Player;
	TWeakObjectPtr<AArcHero> Who;

	UPROPERTY()
	TMap<FString, TObjectPtr<UTexture2D>> Pictures;
	TMap<FString, TFuture<TSharedPtr<FImage>>> Coming;
	TSet<FString> Missing;

	int32 Dark = 0; // combien de fois le carré noir est venu
	bool bHas = false;
	bool bOpen = false;
	bool bPad = false;
	double Last = 0.0;
	float Stick[2] = { 0.f, 0.f }; // le gauche, le droit
	FVector2D MouseAt = FVector2D(-1.0, -1.0);
	float LastWide = 1920.f;
};
