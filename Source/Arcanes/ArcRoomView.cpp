#include "ArcRoomView.h"
#include "ArcArena.h"
#include "ArcBosses.h"
#include "ArcBossFrame.h"
#include "ArcCouchFrame.h"
#include "ArcForgeron.h"
#include "ArcGameState.h"
#include "ArcMapCore.h"
#include "ArcRules.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"

namespace
{
	/** Ce qu'il faut voir d'une salle : tout son sol et le bas du mur du fond. */
	void AddRoom(TArray<ArcCouchFrame::FPoint>& Out, int32 Room)
	{
		for (const ArcMap::FSpot& P : AArcArena::Plan().Shown(Room, ArcCouchFrame::WallShown)) Out.Add({ P.X, P.Y, P.Z });
	}

	float AspectOf(const UWorld* World)
	{
		FVector2D View(1920.f, 1080.f);
		if (const UGameViewportClient* VC = World ? World->GetGameViewport() : nullptr) VC->GetViewportSize(View);
		return View.X > 1.f && View.Y > 1.f ? float(View.X / View.Y) : 16.f / 9.f;
	}
}

FRotator FArcRoomView::Rotation() { return FRotator(-ArcCouchFrame::PitchDeg, ArcCouchFrame::YawDeg, 0.f); }

FVector2D FArcRoomView::StickToWorld(const FVector2D& S)
{
	const double C = FMath::Cos(FMath::DegreesToRadians(double(ArcCouchFrame::YawDeg))), N = FMath::Sin(FMath::DegreesToRadians(double(ArcCouchFrame::YawDeg)));
	return FVector2D(S.X * C + S.Y * N, S.Y * C - S.X * N);
}

FArcRoomView FArcRoomView::Frame(const UWorld* World, const TArray<FVector>& Heroes)
{
	FArcRoomView V;
	if (Heroes.Num() == 0) return V;
	const float Aspect = AspectOf(World);

	const int32 Room = AArcArena::RoomAt(Heroes[0]);
	TArray<ArcCouchFrame::FPoint> Pts;
	AddRoom(Pts, Room);
	ArcCouchFrame::FFrame F = ArcCouchFrame::Fit(Pts.GetData(), Pts.Num(), Aspect);
	if (Heroes.ContainsByPredicate([Room](const FVector& P) { return AArcArena::RoomAt(P) != Room; }))
	{
		// le groupe passe d'une salle à l'autre
		const float RoomDist = F.Dist, Pad = ArcCouchFrame::HeroRoom;
		Pts.Reset();
		for (const FVector& P : Heroes)
		{
			const float Z = AArcArena::FloorHeight(P);
			for (int32 s = -1; s <= 1; s += 2) for (int32 t = -1; t <= 1; t += 2) Pts.Add({ float(P.X) + s * Pad, float(P.Y) + t * Pad, Z });
		}
		F = ArcCouchFrame::Fit(Pts.GetData(), Pts.Num(), Aspect);
		F.Dist = FMath::Max(F.Dist, RoomDist);
	}
	else
	{
		Pts.Reset();
		for (const FVector& P : Heroes) Pts.Add({ float(P.X), float(P.Y), AArcArena::FloorHeight(P) });
		F = ArcCouchFrame::Near(F, Pts.GetData(), Pts.Num(), Aspect);
	}
	Pts.Reset();
	for (const FVector& P : Heroes) Pts.Add({ float(P.X), float(P.Y), AArcArena::FloorHeight(P) });
	F = ArcCouchFrame::UnderBanner(F, Pts.GetData(), Pts.Num(), Aspect);
	V.Center = FVector(F.Center.X, F.Center.Y, F.Center.Z);
	V.Dist = F.Dist;
	V.bPlaced = true;
	return V;
}

void FArcRoomView::ClearBossBar(const UWorld* World, const TArray<FVector>& Heroes, float DeltaSeconds, FArcRoomView& Want)
{
	// Vorgath, posé au fond de la salle : sa tête reste sous sa barre de vie
	const AArcGameState* G = World ? World->GetGameState<AArcGameState>() : nullptr;
	const AArcBossDragon* Dragon = G ? Cast<AArcBossDragon>(G->Boss.Get()) : nullptr;
	// le maître de forge aussi, quand il frappe son enclume au fond de la sienne
	const AArcBossForgeron* Smith = G ? Cast<AArcBossForgeron>(G->Boss.Get()) : nullptr;
	const bool bSmith = Smith && !Smith->IsDead() && AArcArena::RoomAt(Smith->GetActorLocation()) == AArcArena::RoomAt(Heroes[0]);
	const bool bUp = bSmith || (Dragon && !Dragon->IsDead() && Dragon->GetDragonState() == EArcDragonState::Ground && AArcArena::RoomAt(Dragon->GetActorLocation()) == AArcArena::RoomAt(Heroes[0]));
	if (bSmith)
	{
		BossHead = Smith->GetActorLocation();
		BossHead.Z = AArcArena::FloorHeight(BossHead) + ArcForge::HeadTop;
	}
	else if (bUp)
	{
		BossHead = Dragon->GetActorLocation() + Dragon->GetActorForwardVector() * ArcVorgath::HeadAhead;
		BossHead.Z = AArcArena::FloorHeight(Dragon->GetActorLocation()) + ArcVorgath::HeadTop;
	}
	// envolé, on garde sa dernière place le temps de redescendre
	Lift.Step(bUp, DeltaSeconds);
	if (!Lift.IsOn()) return;
	TArray<ArcCouchFrame::FPoint> Feet;
	for (const FVector& P : Heroes) Feet.Add({ float(P.X), float(P.Y), AArcArena::FloorHeight(P) });
	const ArcCouchFrame::FFrame Low{ { float(Want.Center.X), float(Want.Center.Y), float(Want.Center.Z) }, Want.Dist };
	const ArcCouchFrame::FFrame High = ArcBossFrame::UnderBar(Low, { float(BossHead.X), float(BossHead.Y), float(BossHead.Z) }, Feet.GetData(), Feet.Num(), AspectOf(World));
	const ArcCouchFrame::FFrame F = ArcBossFrame::Mix(Low, High, Lift.Way);
	Want.Center = FVector(F.Center.X, F.Center.Y, F.Center.Z);
	Want.Dist = F.Dist;
}

void FArcRoomView::Update(const UWorld* World, const TArray<FVector>& Heroes, float DeltaSeconds)
{
	FArcRoomView Want = Frame(World, Heroes);
	if (!Want.bPlaced) return;
	ClearBossBar(World, Heroes, DeltaSeconds, Want);
	// Partie lancée, étage changé, tout le groupe déplacé d'un coup : la caméra se pose, sans traverser la tour.
	bool bJump = !bPlaced || (Age < 3.f && Heroes.Num() != Last.Num());
	if (!bJump && Heroes.Num() == Last.Num())
	{
		bJump = true;
		for (int32 i = 0; i < Heroes.Num(); ++i) bJump &= FVector::DistSquared2D(Heroes[i], Last[i]) > FMath::Square(800.f);
	}
	Last = Heroes;
	Age += DeltaSeconds;
	if (bJump)
	{
		Center = Want.Center;
		Dist = Want.Dist;
		bPlaced = true;
		Age = 0.f;
		return;
	}
	Center = FMath::VInterpTo(Center, Want.Center, DeltaSeconds, 3.5f);
	// on recule vite pour ne perdre personne, on se rapproche doucement
	Dist = FMath::FInterpTo(Dist, Want.Dist, DeltaSeconds, Want.Dist > Dist ? 6.f : 2.5f);
}
