// Règles du monde (serveur) : propagation de la foudre, explosions d'huile, effets des éléments sur le décor.
#pragma once

#include "CoreMinimal.h"
#include "ArcTypes.h"

class AArcCharacterBase;
class AArcZone;
class AArcGameState;
class UWorld;
class UObject;

struct FArcZoneSpec
{
	EArcZoneKind Kind = EArcZoneKind::Oil;
	float Radius = 300.f;
	float Duration = 5.f;    // 0 = permanent
	float Dps = 0.f;
	float Damage = 0.f;      // dégât par impact (orage, tentacules)
	float Stun = 0.f;
	float Heal = 0.f;
	EArcElement Element = EArcElement::None;
	bool bMetal = false;
	float Delay = 0.f;       // la zone ne fait rien avant ce délai (alerte)
};

namespace ArcRules
{
	AArcGameState* GS(const UObject* Ctx);

	TArray<AArcCharacterBase*> CharactersIn(const UWorld* W, const FVector& Center, float Radius, float HeightTol = 260.f);
	/** Src nul = danger de l'environnement : touche tout le monde. */
	bool IsHostile(const AArcCharacterBase* Src, const AArcCharacterBase* Target);

	/** Hauteur du sol (décor statique, glace comprise) sous un point. */
	float FloorZ(const UWorld* W, const FVector& At, float Up = 400.f, float Down = 4000.f);
	/** Point au sol, posé sur l'eau s'il y en a. */
	FVector GroundPoint(const UWorld* W, const FVector& At);

	void LightningChain(AArcCharacterBase* From, AArcCharacterBase* Src, float Damage);
	void OilBlast(UWorld* W, const FVector& Loc, AArcCharacterBase* Src);
	/** Ce qu'un élément fait au décor à cet endroit : huile, eau, glace, métal. */
	void ElementAt(UWorld* W, const FVector& Loc, float Radius, EArcElement El, AArcCharacterBase* Src, float Damage);
	/** Explosion : dégâts de zone + effet sur le décor + effet visuel. */
	void Explode(UWorld* W, const FVector& Loc, float Radius, float Damage, EArcElement El, AArcCharacterBase* Src, float Stun = 0.f);
	AArcZone* SpawnZone(UWorld* W, const FVector& Loc, const FArcZoneSpec& Spec, AArcCharacterBase* Src);
}
