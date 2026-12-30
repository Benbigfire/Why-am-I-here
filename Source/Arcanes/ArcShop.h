// Le magasin entre les étages : un marchand escargot et quatre reliques, posés près de l'escalier quand le maître de
// l'étage tombe. Rien n'est en pause : chacun va voir ce qui l'intéresse et achète pour lui, sans vider l'étal.
// Place et stock : ArcShopCore (sans Unreal). Reliques et achat : ArcRelics. Affichage : ArcHUDShop.cpp.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcRelics.h"
#include "ArcShop.generated.h"

class UArcModel;
class UCapsuleComponent;
class UPointLightComponent;
class UStaticMesh;

UCLASS()
class ARCANES_API AArcShop : public AActor
{
	GENERATED_BODY()

public:
	AArcShop();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Le magasin ouvert, ou nullptr. */
	static AArcShop* Find(const UWorld* W);
	/** Serveur : installe le magasin de l'étage en cours (remplace celui d'avant). */
	static AArcShop* Open(UWorld* W);
	/** Serveur : la même chose à un endroit choisi, le quai d'une gare par exemple. Visit : le stock change à chaque arrêt. */
	static AArcShop* OpenAt(UWorld* W, const FVector& Place, int32 Visit);
	static void Close(UWorld* W);

	int32 NumStands() const { return Stock.Num(); }
	/** Au sol, devant quoi le héros s'arrête. */
	FVector StandLocation(int32 I) const;
	FVector MerchantLocation() const;
	/** Le socle que ce héros regarde, ou INDEX_NONE. */
	int32 StandNear(const AArcHero& H) const;
	const FArcRelicDef* RelicAt(int32 I) const;
	/** Ce que dit le marchand en ce moment ; vide la plupart du temps. */
	FString GetLine() const { return Age < LineUntil ? Line : FString(); }
	/** Taille de la relique au-dessus du socle : petit bond quand on vient de l'acheter. */
	float StandPop(int32 I) const;

	UFUNCTION(NetMulticast, Reliable)
	void MulticastSold(uint8 Stand);

private:
	void Speak(const FString& What, float Seconds);
	/** Le butin tombé sous le marchand serait caché : il roule devant. */
	void FreePickups();
	void TryBlock();
	void AnimateMerchant(float Dt);

	UPROPERTY(Replicated)
	TArray<FName> Stock;

	UPROPERTY()
	TObjectPtr<USceneComponent> Merchant = nullptr;

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Stands;

	UPROPERTY()
	TArray<TObjectPtr<UCapsuleComponent>> Blocks;

	UPROPERTY()
	TObjectPtr<UArcModel> Body = nullptr;

	UPROPERTY()
	TObjectPtr<UStaticMesh> FaceCalm = nullptr;

	UPROPERTY()
	TObjectPtr<UStaticMesh> FaceHappy = nullptr;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light = nullptr;

	FString Line;
	float LineUntil = 0.f;
	float Age = 0.f;
	float Happy = 0.f;
	float Look = 0.f;
	float Pop[4] = {};
	bool bFreed = false;
	bool bGreeted = false; // il a déjà salué son premier client, sur cette machine
};
