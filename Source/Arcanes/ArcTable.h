// La table de fabrication dans le jeu : ouvrir, passer la souris, le clavier et la manette à ArcTable::FTable, payer avec le sac de pâte, rendre l'arme.
// Seul et hors ligne : le jeu est en pause tant qu'elle est ouverte. Ce qu'elle calcule et montre : ArcTableCore.h. Son dessin : ArcHUDTable.cpp.
//
//   UArcTable::Get(this)->Open(PC);                              depuis n'importe où (touche T, établi, sac)
//   UArcTable::Get(this)->Open(PC, EArcTableMode::First);        la toute première arme : pâte fournie, on ne sort pas sans arme
//   AArcEtabli::Spawn(monde, sol, angle);                        un établi : A ou Espace à côté l'ouvre
#pragma once

#include "CoreMinimal.h"
#include "ArcTableCore.h"
#include "GameFramework/Actor.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ArcTable.generated.h"

class AArcHero;
class AArcPlayerController;
class UArcForge;
class UArcSac;
class UBoxComponent;
class UStaticMesh;
class UStaticMeshComponent;
struct FAnalogInputEvent;
struct FKeyEvent;

UENUM()
enum class EArcTableMode : uint8
{
	Normal,
	First
};

UCLASS()
class ARCANES_API UArcTable : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UArcTable* Get(const UObject* Context);
	static bool IsOpen(const UObject* Context);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Faux : pas ici (dans la tour, en plein combat, à plusieurs...). La première arme se fait partout. */
	bool CanOpen(const AArcPlayerController* PC, EArcTableMode Mode = EArcTableMode::Normal) const;
	bool Open(AArcPlayerController* PC, EArcTableMode Mode = EArcTableMode::Normal);
	/** Ouvre, ou dit pourquoi elle ne s'ouvre pas. */
	void Ask(AArcPlayerController* PC);
	void Close();

	/** Appelé par l'ATH à chaque image : avance, puis range l'écran. Mouse : en unités d'un écran de 1080 de haut. Nul : elle vient de se fermer. */
	const ArcTable::FTable* Refresh(const UObject* Context, float Wide, const FVector2D* Mouse);
	bool IsPad() const { return bPad; }
	/** Essais automatiques. */
	ArcTable::FTable& Edit() { return Table; }
	void Answer(ArcTable::EAsk What);

	// ----- Appelé par le préprocesseur d'entrées -----
	bool HandleKey(const FKeyEvent& E);
	bool HandleAnalog(const FAnalogInputEvent& E);
	bool HandleMouse(const FKey& Button, bool bDown);
	bool HandleWheel(float Delta, bool bShift);
	void MouseMoved(const FVector2D& Delta);

private:
	bool Takes() const; // ouverte, et la fenêtre du jeu est devant
	void Load(int32 Now);
	void Press();
	AArcHero* Hero() const { return Who.Get(); }

	TSharedPtr<class FArcTableInput> Input;
	ArcTable::FTable Table;
	TWeakObjectPtr<AArcPlayerController> Player;
	TWeakObjectPtr<AArcHero> Who;
	bool bOpen = false;
	bool bFirst = false;
	bool bPad = false;
	double Last = 0.0;
	FVector2D Stick = FVector2D::ZeroVector;
	FVector2D MouseAt = FVector2D(-1.0, -1.0);
};

/** Un établi : des caisses, une arme en pâte plantée dessus. */
UCLASS()
class ARCANES_API AArcEtabli : public AActor
{
	GENERATED_BODY()

public:
	AArcEtabli();
	/** Ground : le sol. Yaw : de quel côté il regarde. bSolid faux : son obstacle est déjà dans le plan de la carte. */
	static AArcEtabli* Spawn(UWorld* W, const FVector& Ground, float Yaw, bool bSolid = true);
	/** Celui que ce héros peut ouvrir maintenant. */
	static AArcEtabli* Near(const AArcHero& H);
	/** Le bouton. Faux : pas d'établi ici, il garde son rôle habituel. */
	static bool Press(const AArcHero& H);
	FVector GetTop() const { return GetActorLocation() + FVector(0.f, 0.f, 235.f); }

	EArcTableMode Mode = EArcTableMode::Normal;

private:
	UPROPERTY()
	TObjectPtr<UBoxComponent> Block;

	UPROPERTY()
	TObjectPtr<USceneComponent> Turning;

	UPROPERTY()
	TObjectPtr<UStaticMesh> Shown;
};
