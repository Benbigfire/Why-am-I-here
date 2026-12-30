#include "ArcSac.h"
#include "ArcSave.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "HAL/PlatformTime.h"

UArcSac::UArcSac()
{
	PrimaryComponentTick.bCanEverTick = false;
}

UArcSac* UArcSac::Of(const APawn* Hero)
{
	const APlayerState* S = Hero ? Hero->GetPlayerState() : nullptr;
	return S ? S->FindComponentByClass<UArcSac>() : nullptr;
}

int32 UArcSac::Total() const
{
	int32 Sum = 0;
	for (int32 N : Balls) Sum += N;
	return Sum;
}

int32 UArcSac::Add(int32 Color, int32 Num)
{
	if (Color < 0 || Color >= ArcPate::Colors || Num <= 0) return 0;
	const int32 In = FMath::Min(Num, Room());
	if (In <= 0) return 0;
	Balls[Color] += In;
	Changed = FPlatformTime::Seconds();
	return In;
}

bool UArcSac::Take(int32 Color, int32 Num)
{
	if (Color < 0 || Color >= ArcPate::Colors || Num < 0 || Balls[Color] < Num) return false;
	Balls[Color] -= Num;
	Changed = FPlatformTime::Seconds();
	return true;
}

bool UArcSac::Pay(const int32 (&Cost)[ArcPate::Colors])
{
	for (int32 c = 0; c < ArcPate::Colors; ++c) if (Cost[c] < 0 || Balls[c] < Cost[c]) return false;
	for (int32 c = 0; c < ArcPate::Colors; ++c) Balls[c] -= Cost[c];
	Changed = FPlatformTime::Seconds();
	return true;
}

void UArcSac::Clear()
{
	for (int32& N : Balls) N = 0;
	Max = ArcPate::BagStart;
}

void UArcSac::StoreTo(FArcSavedRun& Run) const
{
	Run.Clay.Reset();
	for (int32 N : Balls) Run.Clay.Add(N);
	Run.ClayMax = Max;
}

void UArcSac::RestoreFrom(const FArcSavedRun& Run)
{
	Clear();
	Grow(Run.ClayMax); // 0 : une partie d'avant le sac
	for (int32 c = 0; c < ArcPate::Colors && c < Run.Clay.Num(); ++c) Balls[c] = FMath::Clamp(Run.Clay[c], 0, Room());
}
