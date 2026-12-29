// Branche les animations des monstres et des boss (ArcMonsterAnimCore) sur les corps UArcModel.
// Le composant lit l'état du monstre (vitesse, vie, statuts, phase du boss) et réplique les attaques :
// tous les joueurs voient l'élan du coup, et l'impact tombe au même moment que les dégâts du serveur.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ArcGestes.h"
#include "ArcMonsterAnimCore.h"
#include "ArcVoix.h"
#include "ArcMonsterAnim.generated.h"

class AArcMonster;
class USceneComponent;

USTRUCT()
struct FArcMonsterActRep
{
	GENERATED_BODY()

	UPROPERTY()
	uint8 Serial = 0;        // change à chaque action, même si c'est deux fois la même

	UPROPERTY()
	EArcMonsterAct Act = EArcMonsterAct::Aucun;

	UPROPERTY()
	float Windup = 0.f;

	UPROPERTY()
	double Start = 0.0;      // heure du serveur
};

UCLASS()
class ARCANES_API UArcMonsterAnim : public UActorComponent
{
	GENERATED_BODY()

public:
	UArcMonsterAnim();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Serveur : à appeler au moment où le monstre arme son coup. Windup = secondes avant les dégâts. */
	void ServerPlay(EArcMonsterAct Act, float Windup);

	/** Un moment fort (coup reçu, début d'attaque, impact, mort) tombe dans les Dt secondes : le stop motion doit poser une image. */
	bool HasCue(float Dt) const;

	/** Avance l'animation. Root = composant qui porte le modèle (Visual) ; Scale = échelle du modèle. */
	void Step(float Dt, USceneComponent* Root, float Scale);

	/** Expression du moment, même ordre que EArcFace. */
	uint8 GetFace() const { return uint8(Animator.GetPose().Face); }

	/** Appelle Fn(nom, rotation, décalage, échelle) pour chaque morceau, dans le repère du personnage : fait pour UArcModel::Pose. */
	template <typename FuncType>
	void ForEachPiece(FuncType&& Fn) const
	{
		const ArcMAnim::FPose& P = Animator.GetPose();
		for (int32 i = 1; i < ArcMAnim::NbPieces; ++i) // 0 = racine, posée par TickComponent
		{
			const ArcMAnim::FPieceDelta& D = P.Pieces[i];
			Fn(PieceNames()[i], FQuat(D.QX, D.QY, D.QZ, D.QW).Rotator(), FVector(D.X, D.Y, D.Z), FVector(D.SX, D.SY, D.SZ));
		}
	}

private:
	UFUNCTION()
	void OnRep_Act();

	/** Répète-t-il le geste que Benjamin essaie ? */
	bool IsRehearsing() const;
	/** Lance un geste comme Benjamin l'a réglé ; seule l'image change, pas les dégâts. */
	void PlayStyled(ArcMAnim::EAct Act, float Windup, float Age);

	static const TCHAR* const* PieceNames();
	void ReadState(float Dt, float Scale, ArcMAnim::FInput& In);

	UPROPERTY(ReplicatedUsing = OnRep_Act)
	FArcMonsterActRep ActRep;

	UPROPERTY()
	TObjectPtr<USceneComponent> RootComp;

	ArcMAnim::FAnimator Animator;
	ArcVoix::FState Voice;
	bool bReady = false;
	bool bCue = false;
	bool bWasDead = false;
	float RehearseWait = 0.f; // avant de recommencer le geste à l'essai
	float LastHealth = 0.f;
	float FallDist = 0.f;
	float LastYaw = 0.f;
	float ModelScale = 1.f;
};
