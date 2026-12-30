// Ce qu'on attrape pendant la bagarre du saloon : bouteilles, chopes, baguettes et boules de billard (règles : ArcBagarreCore.h).
// Un seul acteur par objet, posé, tenu, en vol ou brisé. Son vol ne dépend que de l'heure du serveur, comme celui de la dynamite.
//
// Touche « Renvoyer » (D, LB) : les mains vides, il ramasse ; un objet en main, il le lance ; une baguette en main devant une boule, il la tire.
// L'attaque ordinaire frappe avec ce qu'il tient. Un bandit soûl lance aussi des bouteilles (Give, puis Hurl).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcBagarre.generated.h"

class AArcCharacterBase;
class AArcHero;
class UStaticMeshComponent;
struct FArcKit;

UENUM()
enum class EArcBricoleEtat : uint8
{
	Pose,
	Tenu,
	Vol,
	Brise
};

/** Ce que ferait la touche maintenant. */
enum class EArcBricoleGeste : uint8
{
	Rien,
	Ramasser,
	Lancer,
	Tirer // une boule de billard, à la baguette
};

USTRUCT()
struct FArcBricoleVol
{
	GENERATED_BODY()

	UPROPERTY()
	EArcBricoleEtat Etat = EArcBricoleEtat::Pose;

	/** Posé ou brisé : To. En vol : de From à To. */
	UPROPERTY()
	FVector From = FVector::ZeroVector;

	UPROPERTY()
	FVector To = FVector::ZeroVector;

	UPROPERTY()
	double Start = 0.0;

	UPROPERTY()
	float Time = 0.4f;

	UPROPERTY()
	float Top = 0.f; // hauteur de l'arc

	UPROPERTY()
	float Yaw = 0.f;

	/** Posé : couché de tant de degrés vers Yaw. */
	UPROPERTY()
	float Lean = 0.f;

	/** Tenu : par qui. */
	UPROPERTY()
	TObjectPtr<AArcCharacterBase> Holder = nullptr;

	/** En vol : qui l'a lancé ou tiré. */
	UPROPERTY()
	TObjectPtr<AArcCharacterBase> By = nullptr;

	/** Boule tirée à la baguette : elle file droit, au ras des têtes. */
	UPROPERTY()
	bool bShot = false;

	/** Ce vol commence par un geste de By ; faux pour un rebond. */
	UPROPERTY()
	bool bFresh = false;

	UPROPERTY()
	uint8 Serial = 0;
};

UCLASS()
class ARCANES_API AArcBricole : public AActor
{
	GENERATED_BODY()

public:
	AArcBricole();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Serveur : garnit les tables, le comptoir et le billard du saloon. Ne fait rien si c'est déjà fait. */
	static void Fill(UWorld* W);
	/** Serveur : un objet posé. Kind : ArcBagarre::EKind. */
	static AArcBricole* Spawn(UWorld* W, int32 Kind, const FVector& At, float Yaw, float Lean = 0.f, int32 Tint = 0);
	/** Serveur : une bouteille de plus, dans la main de ce bandit. */
	static AArcBricole* Give(AArcCharacterBase& To, int32 Kind);

	/** Ce que ferait la touche pour ce héros, et avec quoi. */
	static EArcBricoleGeste What(const AArcHero& H, AArcBricole*& Item);
	/** Remplace l'attaque ordinaire par un coup donné avec cet objet. */
	void Arm(FArcKit& Kit) const;

	/** Serveur : ce héros s'en sert, vers Goal. */
	void Use(AArcHero& H, const FVector& Goal);
	/** Serveur : celui qui le tient le lance là. */
	void Hurl(const FVector& Goal);
	/** Serveur : un coup vient d'être donné avec ; bTouched : il a porté. */
	void Struck(bool bTouched, const FVector& Dir);
	/** Serveur : il le lâche. */
	void Drop();

	int32 GetKind() const { return Kind; }
	/** « la bouteille », « la chope »... */
	FString GetLabel() const;
	EArcBricoleEtat GetEtat() const { return Vol.Etat; }
	FVector Where() const;
	/** Point du trajet qu'il ferait d'ici à Goal, K de 0 à 1 (dessin de la visée). */
	FVector PathTo(const FVector& Goal, float K, bool bShoot) const;
	/** Un héros de cette machine peut le prendre : il s'éclaire un instant. */
	void Hint() { HintLeft = 0.15f; }

private:
	UFUNCTION()
	void OnRep_Vol();

	void Changed();
	void FlyTick();
	bool Hits(AArcCharacterBase& C);
	void Arrive();
	void NextShot(const FVector& From, const FVector& Dir);
	void Fall(const FVector& From, const FVector& Dir);
	void Shatter(const FVector& At, const FVector& Dir);
	void SetHolder(AArcCharacterBase* C);
	/** Accroche le modèle à la main de Holder ; son corps peut avoir été refait depuis. */
	void KeepInHand();
	void ShowShards();
	float Force() const;
	FLinearColor Colour() const;

	UPROPERTY(Replicated)
	uint8 Kind = 0;

	UPROPERTY(Replicated)
	uint8 Tint = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Vol)
	FArcBricoleVol Vol;

	UPROPERTY()
	TObjectPtr<USceneComponent> Turn;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> Paint;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Shards;

	/** Celui qui le tient, tel que cette machine l'a montré. */
	TWeakObjectPtr<AArcCharacterBase> Shown;
	uint8 SeenSerial = 0;
	float Age = 0.f, Broken = 0.f, HintLeft = 0.f, Glow = 0.f;

	// serveur
	TArray<TWeakObjectPtr<AArcCharacterBase>> Touched;
	FVector Way = FVector::ForwardVector; // boule tirée : sa direction après ce trajet
	FVector Last = FVector::ZeroVector;
	bool bBank = false;   // ce trajet finit contre un mur
	bool bFalling = false;
	int32 Banks = 0;
	int32 Used = 0;
};
