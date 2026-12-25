// Pouvoirs des améliorations et des variantes (serveur) : ce qui se passe après un lancer, un coup, une mort, une fin de zone.
// Chaque pouvoir se lit dans FArcPerk ; pour en ajouter un, voir ArcUpgrades.cpp puis le traiter ici.
#pragma once

#include "CoreMinimal.h"
#include "ArcAbilities.h"

class AArcHero;
class AArcCharacterBase;
class AArcZone;

/** Mémoire d'un héros entre deux lancers (serveur). */
struct FArcPerkState
{
	TMap<FName, int32> Misses;     // échos manqués de suite, par sort
	TMap<FName, double> ExtraCast; // lancer gratuit déjà pris, par sort
	FVector DashFrom = FVector::ZeroVector;
	FArcAbility Stance;            // posture en cours (représailles, arme bénie), vide sinon
	double StanceUntil = 0.0;
	float Stored = 0.f;            // dégâts encaissés pendant les représailles
	void DropStance() { Stance = FArcAbility(); Stored = 0.f; }
};

namespace ArcPerks
{
	/** Pendant ce bloc, les coups portés viennent de ce sort (nullptr = d'aucun). */
	class FScope
	{
	public:
		explicit FScope(const FArcAbility* A);
		~FScope();
		FScope(const FScope&) = delete;
		FScope& operator=(const FScope&) = delete;
	private:
		const FArcAbility* Before;
	};
	const FArcAbility* Current();

	/** Fin de ExecuteAbility. CastFrom = où était le héros avant de lancer (téléportation). */
	void AfterCast(AArcHero& H, const FArcAbility& A, const FVector& CastFrom, const FVector& Aim, const FVector& Dir);
	/** Le héros vient de toucher quelqu'un. */
	void OnHit(AArcHero& H, AArcCharacterBase* Victim, bool bKilled);

	/** Frappe tout autour d'un point. */
	void NovaAt(AArcHero& H, const FArcAbility& A, const FVector& Center, float DmgScale);
	/** Éclair qui saute d'ennemi en ennemi ; Hit reçoit ceux qu'il a touchés et qu'il évite. */
	void Bolt(AArcHero& H, const FArcAbility& A, FVector From, AArcCharacterBase* First, float Dmg, TSet<AArcCharacterBase*>& Hit);
	void DashEnd(AArcHero& H, const FArcAbility& A, int32 NumHit);

	/** Ennemis visibles devant le héros, chacun une fois : First, puis les plus proches. */
	TArray<AArcCharacterBase*> InFront(AArcHero& H, const FVector& Dir, float Reach, AArcCharacterBase* First);
	/** Harpon : ramène les ennemis visés, ou tire le héros vers un boss (ou vers n'importe qui, avec le grappin). */
	void Hook(AArcHero& H, const FArcAbility& A, const FVector& Dir, AArcCharacterBase* Aimed);
	/** Posture : début, dégâts encaissés, coup de l'attaque de base, puis fin (appelé à chaque image). */
	void StartStance(AArcHero& H, const FArcAbility& A);
	void Absorb(AArcHero& H, float Amount);
	void BlessedStrike(AArcHero& H, const FVector& Dir, float Reach);
	void TickStance(AArcHero& H);

	/** Attire l'ennemi vers un point ; Part = part de la distance parcourue. */
	void PullTo(AArcCharacterBase* C, const FVector& To, float Part);
	/** Attire tout le monde, puis explose. */
	void Implode(AArcCharacterBase* Src, const FArcAbility& A, const FVector& Loc, float DmgScale);
	/** Petits éclats du même élément vers les ennemis voisins. */
	void Split(AArcCharacterBase* Src, const FArcAbility& A, const FVector& Loc, float DmgScale, const TSet<TWeakObjectPtr<AArcCharacterBase>>& Skip);
	/** Le héros rattrape son projectile. */
	void Caught(AArcHero& H, const FArcAbility& A);

	/** Zone tout juste créée : reçoit les pouvoirs du sort en cours. */
	void TagZone(AArcZone& Z);
	void TickZone(AArcZone& Z, float Dt);
	void EndZone(AArcZone& Z);
}
