// Kit des effets en pâte à modeler : pièces importées de Art/effets/ (voir Art/importer_effets.py), teintées par le jeu.
// Si le kit n'est pas importé, chaque pièce retombe sur une forme de base du moteur.
#pragma once

#include "CoreMinimal.h"

class AActor;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;

/** Famille visuelle d'un effet, déduite de sa couleur (les relais réseau ne portent que la couleur). */
enum class EArcStyle : uint8
{
	Neutre,   // acier, crème : coups d'arme
	Feu,
	Froid,
	Foudre,
	Eau,
	Poison,
	Huile,
	Arcane,
	Sacre,
	Sang,
	Fumee,
	Danger    // tout ce qui vient d'un ennemi (ArcLisible::Danger)
};

namespace ArcClay
{
	/** Pièces : flamme_1..3, boule, fumee, miette, eclat, eclat_double, goutte, segment, etoile, vague,
	 *  croissant, filet, hampe, pointe, plumes, marteau_tete, marteau_manche, croix, anneau, flaque, nuage. */
	ARCANES_API UStaticMesh* Mesh(const TCHAR* Piece);
	ARCANES_API UMaterialInterface* Material();
	/** Trait d'encre : uni, sans lumière, visible d'un seul côté. Sur une coque retournée, il cerne une pièce. nullptr s'il n'est pas importé. */
	ARCANES_API UMaterialInterface* Ink();

	/** Ajoute une pièce sans collision ni ombre. Glow 0 = pâte mate, 1-4 = lueur intérieure. */
	ARCANES_API UStaticMeshComponent* Add(AActor* Owner, USceneComponent* Parent, const TCHAR* Piece, const FVector& Loc,
		const FRotator& Rot, const FVector& Scale, const FLinearColor& Color, float Glow = 0.f);
	ARCANES_API void Tint(UStaticMeshComponent* C, const FLinearColor& Color, float Glow);

	ARCANES_API EArcStyle StyleOf(const FLinearColor& Color);

	/** Temps d'animation : par paliers (12 poses par seconde) si arc.StopMotion est activé, sinon inchangé. */
	ARCANES_API float Step(float Time);
}
