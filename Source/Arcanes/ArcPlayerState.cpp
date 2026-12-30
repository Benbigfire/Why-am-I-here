#include "ArcPlayerState.h"
#include "ArcHero.h"
#include "ArcSac.h"
#include "ArcSave.h"
#include "Net/UnrealNetwork.h"

AArcPlayerState::AArcPlayerState()
{
	Sac = CreateDefaultSubobject<UArcSac>(TEXT("Sac"));
}

void AArcPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcPlayerState, Damage);
	DOREPLIFETIME(AArcPlayerState, Healing);
	DOREPLIFETIME(AArcPlayerState, Kills);
	DOREPLIFETIME(AArcPlayerState, Falls);
}

AArcPlayerState* AArcPlayerState::Of(const AArcCharacterBase* C)
{
	const AArcHero* H = C && C->IsServant() ? C->GetMaster() : Cast<AArcHero>(C); // ce que fait un serviteur revient à son maître
	return H ? H->GetPlayerState<AArcPlayerState>() : nullptr;
}

void AArcPlayerState::CreditDamage(const AArcCharacterBase* Source, const AArcCharacterBase* Victim, float Amount)
{
	if (Amount <= 0.f || !Source || !Victim || !Source->IsEnemyOf(Victim)) return;
	if (AArcPlayerState* S = Of(Source)) S->Damage += Amount;
}

void AArcPlayerState::CreditHeal(const AArcCharacterBase* Source, const AArcCharacterBase* Target, float Amount)
{
	if (Amount <= 0.f || Source == Target || !Target || Target->IsServant() || !Of(Target)) return;
	if (AArcPlayerState* S = Of(Source)) S->Healing += Amount;
}

void AArcPlayerState::ResetScore()
{
	Damage = Healing = 0.f;
	Kills = Falls = 0;
	Sac->Clear();
}

void AArcPlayerState::StoreTo(FArcSavedRun& Run) const
{
	Run.Damage = Damage;
	Run.Healing = Healing;
	Run.Kills = Kills;
	Run.Falls = Falls;
	Sac->StoreTo(Run);
}

void AArcPlayerState::RestoreFrom(const FArcSavedRun& Run)
{
	Damage = Run.Damage;
	Healing = Run.Healing;
	Kills = Run.Kills;
	Falls = Run.Falls;
	Sac->RestoreFrom(Run);
}
