#include "ArcStatusComponent.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/Actor.h"

UArcStatusComponent::UArcStatusComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f;
	SetIsReplicatedByDefault(true);
}

void UArcStatusComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UArcStatusComponent, Statuses);
}

void UArcStatusComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!GetOwner() || !GetOwner()->HasAuthority()) return;
	if (Statuses.Num() == 0) return;
	const double T = Arc::Now(this);
	Statuses.RemoveAll([T](const FArcStatusEntry& E) { return E.EndTime <= T; });
}

bool UArcStatusComponent::Has(EArcStatus S) const
{
	return Remaining(S) > 0.f;
}

float UArcStatusComponent::Remaining(EArcStatus S) const
{
	const double T = Arc::Now(this);
	for (const FArcStatusEntry& E : Statuses)
	{
		if (E.Type == S) return FMath::Max(0.f, float(E.EndTime - T));
	}
	return 0.f;
}

uint32 UArcStatusComponent::Mask() const
{
	static_assert(uint32(EArcStatus::MAX) <= 32, "un bit par statut");
	if (Statuses.Num() == 0) return 0;
	const double T = Arc::Now(this);
	uint32 Out = 0;
	for (const FArcStatusEntry& E : Statuses) if (E.EndTime > T) Out |= 1u << uint32(E.Type);
	return Out;
}

void UArcStatusComponent::Add(EArcStatus S, float Duration)
{
	if (Duration <= 0.f) return;
	const double End = Arc::Now(this) + Duration;
	for (FArcStatusEntry& E : Statuses)
	{
		if (E.Type == S)
		{
			E.EndTime = FMath::Max(E.EndTime, End);
			return;
		}
	}
	FArcStatusEntry N;
	N.Type = S;
	N.EndTime = End;
	Statuses.Add(N);
}

void UArcStatusComponent::Remove(EArcStatus S)
{
	Statuses.RemoveAll([S](const FArcStatusEntry& E) { return E.Type == S; });
}

void UArcStatusComponent::Clear()
{
	Statuses.Reset();
}
