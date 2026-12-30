// Caisse, tonneau, vase ou urne : un coup le brise, et chaque héros reçoit ses pièces. Mesures et mouvements : ArcCasseCore.h.
//
// Pour en poser ailleurs que dans le donjon (train, caravanes, village) : AArcCasse::Spawn, sur le serveur, au niveau du sol.
// Tout le reste est compris : collision, attaques des héros et des ennemis, roulade, feu, argent, sons, joueurs en ligne.
// Changer d'étage les efface tous (AArcGameState::RebuildArena) : les poser après.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcCasse.generated.h"

class AArcHero;
class UArcModel;
class UBoxComponent;
class UStaticMeshComponent;

UENUM()
enum class EArcCasse : uint8 // le même ordre que ArcCasse::EKind
{
	Caisse,
	Tonneau,
	Vase,
	Urne,
	Porte, // une porte barrée de la grande carte : la briser ouvre son passage
	Reste = 5, // un reste de pâte, posé par SpawnClay
	Gros = 6,
	Savonnerie = 7, // la porte de la distillerie : plusieurs coups
	Eboulis = 8, // des rochers dans un passage : à la pioche, ou à l'explosif
	Filon = 9 // de l'or dans la roche
};

UCLASS()
class ARCANES_API AArcCasse : public AActor
{
	GENERATED_BODY()

public:
	AArcCasse();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Serveur : le pose, sa face vers Yaw (180 : vers la caméra). Coins : ce que chaque héros recevra. */
	static AArcCasse* Spawn(UWorld* W, const FVector& Ground, float Yaw, EArcCasse Kind, int32 Coins = 2);
	/** Un reste de pâte : un coup le brise et rend ces boules (ArcPate::EColor, une par boule), dont on voit les couleurs. Seul et hors ligne. */
	static AArcCasse* SpawnClay(UWorld* W, const FVector& Ground, const TArray<int32>& Balls, bool bBig = false);
	bool IsDoor() const { return Kind == EArcCasse::Porte || Kind == EArcCasse::Savonnerie || Kind == EArcCasse::Eboulis; }
	bool IsClay() const { return Clay.Num() > 0; }
	/** Serveur : une attaque a touché ce rond, ou seulement la part de ce rond tournée vers Dir. Rend le nombre d'objets brisés. */
	static int32 Smash(const UWorld* W, const FVector& At, float Radius, const FVector& Dir = FVector::ZeroVector, float CosHalf = -1.f);
	/** Serveur : une explosion. La même chose, et elle ouvre aussi les éboulis. */
	static int32 Blast(const UWorld* W, const FVector& At, float Radius);
	/** Serveur : la même chose tout le long d'un trajet. */
	static int32 SmashLine(const UWorld* W, const FVector& From, const FVector& To, float Radius);
	/** L'objet intact le plus proche, à moins de Range du bord ; avec Dir, seulement de ce côté. */
	static AArcCasse* Nearest(const UWorld* W, const FVector& At, float Range, const FVector& Dir = FVector::ZeroVector);

	/** Serveur : le brise. Dir : dans quel sens on a frappé. */
	void Break(const FVector& Dir);
	bool IsBroken() const { return bBroken; }
	EArcCasse GetKind() const { return Kind; }

private:
	UFUNCTION()
	void OnRep_Broken();

	/** Encore entier, et dans la salle où l'on se bat. */
	bool IsUp() const { return !bBroken && !IsHidden() && !IsActorBeingDestroyed(); }
	/** Un éboulis ne cède qu'à une explosion, ou au coup d'un héros qui a une pioche en main. */
	bool Yields() const;
	bool IsMined() const;
	void Pay();
	void Shatter();
	void PoseBits();
	void Mould();
	UStaticMeshComponent* AddBit(const TCHAR* Model, const FLinearColor& Tint);

	UPROPERTY(Replicated)
	EArcCasse Kind = EArcCasse::Caisse;

	UPROPERTY(Replicated)
	int32 Coins = 2;

	UPROPERTY(Replicated)
	FVector Push = FVector::ZeroVector;

	UPROPERTY(ReplicatedUsing = OnRep_Broken)
	bool bBroken = false;

	UPROPERTY()
	TObjectPtr<UBoxComponent> Block;

	UPROPERTY()
	TObjectPtr<USceneComponent> Shake;

	UPROPERTY()
	TObjectPtr<UArcModel> Body;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Chunks;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Gold;

	TArray<int32> Clay; // ce qu'un reste de pâte rendra, une couleur par boule
	TArray<TWeakObjectPtr<AArcHero>> Takers; // à qui va chaque pièce de Gold
	TArray<FVector> LastSeen;

	float Since = 0.f;    // depuis qu'il est brisé
	static bool bBlasting;
	float ToldAt = -99.f; // un éboulis vient de dire ce qu'il lui faut
	int32 Struck = 0;     // coups déjà encaissés (Porte)
	float StruckAge = 9.f;
	float Wobbling = 9.f; // depuis qu'un voisin s'est brisé
	float Ghost = 0.f;    // en ligne : le temps que le serveur réponde, on passe déjà à travers
	float Check = 0.f;
	bool bPaid = false;
	bool bChimed = false;
};
