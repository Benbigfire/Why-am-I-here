// La lave de la forge : bassins, coulées, flaques et onde du maître de forge (ArcForgeCore pour les formes et les durées).
// Le serveur tient la liste des flaques et brûle ; chaque joueur dessine tout à partir de cette liste, sans un acteur par flaque.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcForgeCore.h"
#include "ArcLave.generated.h"

class AArcCharacterBase;
class UInstancedStaticMeshComponent;
class UPointLightComponent;

USTRUCT()
struct FArcLavePool
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Id = 0;

	UPROPERTY()
	FVector_NetQuantize From = FVector::ZeroVector;

	UPROPERTY()
	FVector_NetQuantize At = FVector::ZeroVector;

	UPROPERTY()
	float Radius = 100.f;

	UPROPERTY()
	float Flight = 0.f; // 0 : elle apparaît sur place

	UPROPERTY()
	float Life = 13.f;

	UPROPERTY()
	double Land = 0.0; // heure du serveur où elle touche le sol
};

USTRUCT()
struct FArcForgeWave
{
	GENERATED_BODY()

	UPROPERTY()
	FVector_NetQuantize At = FVector::ZeroVector;

	UPROPERTY()
	double Start = -100.0;

	UPROPERTY()
	bool bFire = false;
};

UCLASS()
class ARCANES_API AArcLave : public AActor
{
	GENERATED_BODY()

public:
	AArcLave();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// ----- Serveur -----
	static AArcLave* Open(AArcCharacterBase* Boss);
	/** La lave coule des gueules et remplit les bassins. */
	void Pour();
	/** Les bassins jaillissent dans toute la salle. */
	void Erupt();
	/** Ce que ses coups laissent par terre. */
	void Put(const std::vector<ArcForge::FDrop>& Drops);
	void Wave(const FVector& At, bool bFire);
	/** Une coulée lui tombe dessus pendant Seconds. */
	void Rain(const FVector& At, float Seconds);
	/** Le combat est fini : les flaques figent, les bassins se vident, puis tout disparaît. */
	void Cool();

private:
	/** Trop de flaques : la plus ancienne fige pour laisser la place. */
	void MakeRoom(double Now);
	void AddPools(const std::vector<ArcForge::FDrop>& Drops, float Life);
	void Burn(double Now);
	void PushWave(double Now, float Dt);
	void Draw(double Now, float Dt);
	UInstancedStaticMeshComponent* Series(UStaticMesh* Mesh, const FLinearColor& Color, float Glow);
	UPointLightComponent* Lamp(const FVector& At, float Reach);

	UPROPERTY(Replicated)
	TArray<FArcLavePool> Pools;

	UPROPERTY(Replicated)
	FArcForgeWave Ring;

	UPROPERTY(Replicated)
	double PourAt = 0.0;

	UPROPERTY(Replicated)
	double EruptAt = 0.0;

	UPROPERTY(Replicated)
	double CoolAt = 0.0;

	UPROPERTY(Replicated)
	double RainUntil = 0.0;

	UPROPERTY(Replicated)
	FVector_NetQuantize RainAt = FVector::ZeroVector;

	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Pieces;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> Lamps;

	TWeakObjectPtr<AArcCharacterBase> Boss;
	TArray<TWeakObjectPtr<AArcCharacterBase>> Pushed; // déjà touchés par l'onde en cours
	int32 NextId = 1;
	float BurnIn = 0.f;
	int32 Announced = 0;  // local : dernière flaque dont on a dessiné l'annonce
	double Drawn = 0.0;   // local : heure de la dernière image
};
