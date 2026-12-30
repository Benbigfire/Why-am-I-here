#include "ArcRoster.h"
#include "ArcCharacterBase.h"
#include "ArcWater.h"
#include "Engine/World.h"

UArcRoster* UArcRoster::Get(const UWorld* W)
{
	return W ? W->GetSubsystem<UArcRoster>() : nullptr;
}

const TArray<TObjectPtr<AArcCharacterBase>>& UArcRoster::Characters(const UWorld* W)
{
	static const TArray<TObjectPtr<AArcCharacterBase>> None;
	const UArcRoster* R = Get(W);
	return R ? R->Everyone : None;
}

const TArray<TObjectPtr<AArcWater>>& UArcRoster::Waters(const UWorld* W)
{
	static const TArray<TObjectPtr<AArcWater>> None;
	const UArcRoster* R = Get(W);
	return R ? R->AllWater : None;
}
