#include "ArcRoomView.h"
#include "ArcArena.h"
#include "ArcBosses.h"
#include "ArcBossFrame.h"
#include "ArcCouchFrame.h"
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
		const ArcMap::FMap& M = AArcArena::Plan();
		const float Z = ArcMap::FMap::RoomZ(Room);
		// le peintre se tient sur un balcon
		const bool bBalcony = M.Kind == ArcMap::EKind::Galerie && Room == ArcMap::BossRoom;
		for (const ArcMap::FPt& P : M.Outline(Room))
		{
			Out.Add({ P.X, P.Y, Z });
			if (P.X > M.Box[Room].X1 - 1.f) Out.Add({ P.X, P.Y, Z + ArcCouchFrame::WallShown });
		}
		if (bBalcony) Out.Add({ M.Balcony.X, M.Balcony.Y, M.Balcony.Z + 220.f });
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
	FVector2D View(1920.f, 1080.f);
	if (const UGameViewportClient* VC = World ? World->GetGameViewport() : nullptr) VC->GetViewportSize(View);
	const float Aspect = View.X > 1.f && View.Y > 1.f ? float(View.X / View.Y) : 16.f / 9.f;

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
	V.Center = FVector(F.Center.X, F.Center.Y, F.Center.Z);
	V.Dist = F.Dist;
	V.bPlaced = true;
	// Vorgath, posé au fond de la salle : sa tête reste sous sa barre de vie
	const AArcGameState* G = World ? World->GetGameState<AArcGameState>() : nullptr;
	const AArcBossDragon* Dragon = G ? Cast<AArcBossDragon>(G->Boss.Get()) : nullptr;
	if (Dragon && !Dragon->IsDead() && Dragon->GetDragonState() == EArcDragonState::Ground && AArcArena::RoomAt(Dragon->GetActorLocation()) == Room)
	{
		const FVector Top = Dragon->GetActorLocation() + Dragon->GetActorForwardVector() * ArcVorgath::HeadAhead;
		TArray<ArcCouchFrame::FPoint> Feet;
		for (const FVector& P : Heroes) Feet.Add({ float(P.X), float(P.Y), AArcArena::FloorHeight(P) });
		F = ArcBossFrame::UnderBar(F, { float(Top.X), float(Top.Y), AArcArena::FloorHeight(Dragon->GetActorLocation()) + ArcVorgath::HeadTop }, Feet.GetData(), Feet.Num(), Aspect);
		V.Center = FVector(F.Center.X, F.Center.Y, F.Center.Z);
		V.Dist = F.Dist;
	}
	return V;
}

void FArcRoomView::Update(const UWorld* World, const TArray<FVector>& Heroes, float DeltaSeconds)
{
	const FArcRoomView Want = Frame(World, Heroes);
	if (!Want.bPlaced) return;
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
