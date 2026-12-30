// La caméra solo dans le jeu : calculs dans ArcSoloCore.h. Pour l'instant, seulement sur la grande carte, seul ; partout ailleurs,
// FArcRoomView::Follow garde la caméra d'avant. À essayer : menu Debug « Caméra solo », ou arc.CameraSolo.
#include "ArcRoomView.h"
#include "ArcArena.h"
#include "ArcGameState.h"
#include "ArcMonster.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarArcCameraSolo(TEXT("arc.CameraSolo"), 1,
	TEXT("Caméra de la grande carte, seul : 0 celle d'avant, 1 proche, 2 large"));

int32 FArcRoomView::SoloChoice() { return FMath::Clamp(CVarArcCameraSolo.GetValueOnGameThread(), 0, 2); }
void FArcRoomView::ChooseSolo(int32 Choice) { CVarArcCameraSolo->Set(FMath::Clamp(Choice, 0, 2), ECVF_SetByConsole); }

const TCHAR* FArcRoomView::SoloName()
{
	switch (SoloChoice())
	{
	case 0: return TEXT("Ancienne");
	case 1: return TEXT("Proche");
	default: return TEXT("Large");
	}
}

bool FArcRoomView::FollowSolo(const UWorld* World, const TArray<FVector>& Heroes, float DeltaSeconds)
{
	const int32 Choice = SoloChoice();
	if (!World || Choice == 0 || Heroes.Num() != 1 || !AArcArena::IsOuest())
	{
		Solo.bOn = false;
		return false;
	}
	const FVector Me = Heroes[0];
	FVector Speed = FVector::ZeroVector;
	if (!bPlaced || Last.Num() != 1 || FVector::DistSquared2D(Me, Last[0]) > FMath::Square(800.f)) Solo.bOn = false; // déplacé d'un coup : elle se pose
	else if (DeltaSeconds > 1e-4f) Speed = (Me - Last[0]) / DeltaSeconds;

	TArray<ArcCouchFrame::FPoint> Foes;
	const AArcGameState* G = World->GetGameState<AArcGameState>();
	const bool bFight = G && G->Phase == EArcPhase::Fight;
	if (bFight) for (TActorIterator<AArcMonster> It(World); It; ++It)
	{
		const FVector At = It->GetActorLocation();
		if (It->IsDead() || It->IsServant() || It->Pack.T.Mood != ArcPack::EMood::Chasse || FVector::Dist2D(At, Me) > ArcSolo::FoeFar) continue;
		Foes.Add({ float(At.X), float(At.Y), AArcArena::FloorHeight(At) });
	}

	FVector2D View(1920.f, 1080.f);
	if (const UGameViewportClient* VC = World->GetGameViewport()) VC->GetViewportSize(View);
	const float Aspect = View.X > 1.f && View.Y > 1.f ? float(View.X / View.Y) : 16.f / 9.f;
	const ArcCouchFrame::FFrame F = Solo.Step({ float(Me.X), float(Me.Y), AArcArena::FloorHeight(Me) }, float(Speed.X), float(Speed.Y), Foes.GetData(), Foes.Num(), bFight, Aspect,
		Choice == 1 ? ArcSolo::Close : ArcSolo::Wide, DeltaSeconds, Pitch);
	Center = FVector(F.Center.X, F.Center.Y, F.Center.Z);
	Dist = F.Dist;
	bPlaced = true;
	Last = Heroes;
	LastRoom = AArcArena::RoomAt(Me);
	return true;
}
