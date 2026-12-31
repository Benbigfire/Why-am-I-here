#include "ArcRoomView.h"
#include "ArcRoster.h"
#include "ArcArena.h"
#include "ArcBosses.h"
#include "ArcBossFrame.h"
#include "ArcCouchFrame.h"
#include "ArcForgeron.h"
#include "ArcGameState.h"
#include "ArcMapCore.h"
#include "ArcOuestView.h"
#include "ArcRules.h"
#include "ArcTrain.h"
#include "ArcTrainCore.h"
#include "ArcVillageView.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"

namespace
{
	/** Ce qu'il faut voir d'une salle : tout son sol et le bas du mur du fond. */
	void AddRoom(TArray<ArcCouchFrame::FPoint>& Out, int32 Room)
	{
		for (const ArcMap::FSpot& P : AArcArena::Plan().Shown(Room, ArcCouchFrame::WallShown)) Out.Add({ P.X, P.Y, P.Z });
	}

	/** Dans la rue du village et sur la grande carte : 1 pendant un combat, 0 quand on se promène. */
	float StreetFight(const UWorld* World)
	{
		const AArcGameState* G = World ? World->GetGameState<AArcGameState>() : nullptr;
		return G && G->Phase == EArcPhase::Fight ? 1.f : 0.f;
	}

	/** À bord du train : quelqu'un galope du côté de la caméra, assez près pour être à l'image. */
	bool IsBeside(const UWorld* World, const TArray<FVector>& Heroes)
	{
		if (!World || !AArcArena::IsTrain() || Heroes.Num() == 0) return false;
		double Mid = 0.0;
		for (const FVector& P : Heroes) Mid += P.Y / Heroes.Num();
		for (const AArcCharacterBase* It : UArcRoster::Characters(World))
		{
			const FVector L = It->GetActorLocation();
			if (It->IsOverboard() && L.X < 0.0) return true; // un héros saute de ce côté : on le voit tomber
			if (It->IsDead() || !It->IsOutboard()) continue;
			if (L.X < -ArcTrain::HalfWide - 100.f && FMath::Abs(L.Y - Mid) < 2000.0) return true;
		}
		return false;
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

FArcRoomView FArcRoomView::Frame(const UWorld* World, const TArray<FVector>& Heroes, float InFight, float InBeside, float InQuay)
{
	FArcRoomView V;
	if (Heroes.Num() == 0) return V;
	const float Aspect = AspectOf(World);

	const int32 Room = AArcArena::RoomAt(Heroes[0]);
	TArray<ArcCouchFrame::FPoint> Pts;
	ArcCouchFrame::FAngle View;
	if (AArcArena::IsOuest())
	{
		for (const FVector& P : Heroes) Pts.Add({ float(P.X), float(P.Y), AArcArena::FloorHeight(P) });
		const ArcCouchFrame::FFrame Open = ArcOuest::Frame(Pts.GetData(), Pts.Num(), Aspect, InFight >= 0.f ? InFight : StreetFight(World));
		V.Center = FVector(Open.Center.X, Open.Center.Y, Open.Center.Z);
		V.Dist = Open.Dist;
		V.bPlaced = true;
		return V;
	}
	if (AArcArena::IsVillage() && Room == ArcVillage::Street)
	{
		for (const FVector& P : Heroes) Pts.Add({ float(P.X), float(P.Y), AArcArena::FloorHeight(P) });
		const ArcCouchFrame::FFrame Road = ArcVillage::StreetFrame(Pts.GetData(), Pts.Num(), Aspect, InFight >= 0.f ? InFight : StreetFight(World), View);
		V.Pitch = View.Pitch;
		V.Center = FVector(Road.Center.X, Road.Center.Y, Road.Center.Z);
		V.Dist = Road.Dist;
		V.bPlaced = true;
		return V;
	}
	float Edge = 0.f;
	if (AArcArena::IsTrain())
	{
		// Le train est bien plus long que l'image : on en montre un morceau qui suit le groupe, sans dépasser la locomotive ni la queue
		constexpr float Half = 1400.f, High = 260.f;
		float Mid = 0.f;
		for (const FVector& P : Heroes) Mid += float(P.Y) / Heroes.Num();
		const float Bridge = ArcTrain::OnBridge(UArcTrain::Drive(World).DistAt(Arc::Now(World)) + Mid);
		View.Pitch = FMath::Lerp(ArcTrain::ViewPitch, ArcTrain::ViewBridge, Bridge);
		Edge = FMath::Lerp(ArcTrain::ViewEdge, ArcTrain::ViewEdgeBridge, Bridge); // sur le pont, on voit aussi ce qu'il y a dessous
		Mid = FMath::Clamp(Mid, -ArcTrain::HalfLong + Half - 250.f, ArcTrain::HalfLong - Half + 350.f);
		float Back = ArcTrain::HalfWide; // en gare, l'image recule pour garder ceux qui sont sur le quai
		for (const FVector& P : Heroes) Back = FMath::Max(Back, float(P.X) + 150.f);
		for (int32 s = -1; s <= 1; s += 2)
		{
			Pts.Add({ -ArcTrain::HalfWide - 60.f, Mid + s * Half, ArcTrain::RailZ });
			Pts.Add({ Back, Mid + s * Half, ArcTrain::RoofZ + High });
		}
	}
	else AddRoom(Pts, Room);
	const TArray<ArcCouchFrame::FPoint> Whole = Pts;
	ArcCouchFrame::FFrame F = ArcCouchFrame::Fit(Pts.GetData(), Pts.Num(), Aspect, View);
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
		// à bord du train, la vue reste large quel que soit le réglage de la tour : c'est là qu'est le paysage
		F = Edge > 0.f ? ArcCouchFrame::Near(F, Pts.GetData(), Pts.Num(), Aspect, View, ArcTrain::ViewTight, ArcTrain::ViewShare) : ArcCouchFrame::Near(F, Pts.GetData(), Pts.Num(), Aspect, View);
	}
	if (Edge > 0.f) F = ArcCouchFrame::Lower(F, Whole.GetData(), Whole.Num(), Aspect, Edge, View);
	if (Edge > 0.f && InBeside > 0.f)
	{
		// des chevaux ou un chariot devant le train : l'image descend jusqu'à leurs sabots, au-dessus des sorts
		const ArcCouchFrame::FPoint Hoof{ -ArcTrain::LaneX - 130.f, F.Center.Y, ArcTrain::RailZ - 20.f };
		const ArcCouchFrame::FFrame Low = ArcCouchFrame::Lower(F, &Hoof, 1, Aspect, ArcTrain::ViewHoof, View);
		F.Center.X = FMath::Lerp(F.Center.X, FMath::Min(F.Center.X, Low.Center.X), InBeside);
	}
	Pts.Reset();
	for (const FVector& P : Heroes) Pts.Add({ float(P.X), float(P.Y), AArcArena::FloorHeight(P) });
	F = ArcCouchFrame::UnderBanner(F, Pts.GetData(), Pts.Num(), Aspect, View);
	const AArcGameState* G = World ? World->GetGameState<AArcGameState>() : nullptr;
	if (G && Edge > 0.f && InQuay > 0.f)
	{
		// la caméra passe au-dessus du train : entre les deux vues, l'œil et son angle glissent ensemble
		ArcCouchFrame::FAngle Low;
		const ArcCouchFrame::FFrame Q = ArcTrain::QuayFrame(Pts.GetData(), Pts.Num(), G->TrainOrder.QuayY, Aspect, Low);
		F = ArcBossFrame::Mix(F, Q, InQuay);
		View.Pitch = FMath::Lerp(View.Pitch, Low.Pitch, InQuay);
	}
	V.Pitch = View.Pitch;
	V.Center = FVector(F.Center.X, F.Center.Y, F.Center.Z);
	V.Dist = F.Dist;
	V.bPlaced = true;
	return V;
}

void FArcRoomView::FrameBoss(const UWorld* World, const TArray<FVector>& Heroes, float DeltaSeconds, FArcRoomView& Want)
{
	const AArcGameState* G = World ? World->GetGameState<AArcGameState>() : nullptr;
	const AArcCharacterBase* Boss = G ? Cast<AArcCharacterBase>(G->Boss.Get()) : nullptr;
	const bool bBoss = Boss && !Boss->IsDead();
	// Vorgath en vol passe au-dessus de l'image, et un boss dans une autre salle attend
	const AArcBossDragon* Dragon = Cast<AArcBossDragon>(Boss);
	const bool bHead = bBoss && (!Dragon || Dragon->GetDragonState() == EArcDragonState::Ground) && AArcArena::RoomAt(Boss->GetActorLocation()) == AArcArena::RoomAt(Heroes[0]);
	if (bHead)
	{
		BossHead = Boss->GetActorLocation();
		if (Dragon)
		{
			const double Floor = AArcArena::FloorHeight(BossHead);
			BossHead += Dragon->GetActorForwardVector() * ArcVorgath::HeadAhead;
			BossHead.Z = Floor + ArcVorgath::HeadTop;
		}
		else if (Boss->IsA<AArcBossForgeron>()) BossHead.Z = AArcArena::FloorHeight(BossHead) + ArcForge::HeadTop;
		else BossHead.Z += Boss->GetSimpleCollisionHalfHeight() + 60.f;
	}
	// parti, on garde sa dernière place le temps de revenir
	Bar.Step(bBoss, DeltaSeconds);
	Head.Step(bHead, DeltaSeconds);
	if (!Bar.IsOn()) return;
	const float Aspect = AspectOf(World);
	TArray<ArcCouchFrame::FPoint> Feet;
	for (const FVector& P : Heroes) Feet.Add({ float(P.X), float(P.Y), AArcArena::FloorHeight(P) });
	const ArcCouchFrame::FFrame Usual{ { float(Want.Center.X), float(Want.Center.Y), float(Want.Center.Z) }, Want.Dist };
	const ArcAth::FBand Free = ArcBossFrame::Band(Aspect); // la barre est là où le joueur l'a mise
	ArcCouchFrame::FFrame F = ArcBossFrame::OverBar(Usual, Feet.GetData(), Feet.Num(), Aspect, Free.Feet);
	if (Head.IsOn()) F = ArcBossFrame::Mix(F, ArcBossFrame::ShowHead(F, { float(BossHead.X), float(BossHead.Y), float(BossHead.Z) }, Feet.GetData(), Feet.Num(), Aspect, Free), Head.Way);
	F = ArcBossFrame::Mix(Usual, F, Bar.Way);
	Want.Center = FVector(F.Center.X, F.Center.Y, F.Center.Z);
	Want.Dist = F.Dist;
}

void FArcRoomView::Update(const UWorld* World, const TArray<FVector>& Heroes, float DeltaSeconds)
{
	Center = GameCenter;
	Dist = GameDist;
	Pitch = GamePitch;
	Yaw = ArcCouchFrame::YawDeg;
	Follow(World, Heroes, DeltaSeconds);
	GameCenter = Center;
	GameDist = Dist;
	GamePitch = Pitch;
	if (!bPlaced) return;
	auto Toward = [this](const FVector& To, float InPitch, float InYaw, float Share)
	{
		const FVector At = FMath::Lerp(Eye(), To, Share);
		Pitch = FMath::Lerp(Pitch, InPitch, Share);
		Yaw = FMath::Lerp(Yaw, InYaw, Share);
		Center = At + Turned().Vector() * Dist;
	};
	// le départ du train : vu de loin, tout entier dans sa courbe, puis la caméra revient sur les héros
	const float Far = UArcTrain::Opening(World);
	if (Far > 0.f) Toward(FVector(ArcTrain::OpenX, ArcTrain::OpenY, ArcTrain::OpenZ), ArcTrain::OpenPitch, ArcTrain::OpenYaw, Far);
	// l'arrivée en gare : le bâtiment entier, avec le train devant
	const AArcGameState* G = World ? World->GetGameState<AArcGameState>() : nullptr;
	const float Show = UArcTrain::Showing(World);
	if (G && Show > 0.f) Toward(FVector(ArcTrain::ShowX, G->TrainOrder.QuayY + ArcTrain::ShowY, ArcTrain::ShowZ), ArcTrain::ShowPitch, ArcTrain::ShowYaw, Show);
}

void FArcRoomView::Follow(const UWorld* World, const TArray<FVector>& Heroes, float DeltaSeconds)
{
	if (FollowSolo(World, Heroes, DeltaSeconds)) return;
	const float Goal = StreetFight(World);
	Fight = bPlaced ? FMath::FInterpTo(Fight, Goal, DeltaSeconds, 1.4f) : Goal; // l'horizon se baisse en douceur quand les bandits arrivent
	BesideLeft = IsBeside(World, Heroes) ? 3.f : BesideLeft - DeltaSeconds; // elle ne remonte pas entre deux cavaliers
	Beside = FMath::FInterpTo(Beside, BesideLeft > 0.f ? 1.f : 0.f, DeltaSeconds, 2.f);
	const AArcGameState* G = World ? World->GetGameState<AArcGameState>() : nullptr;
	const bool bQuay = G && UArcTrain::InStation(World) && Heroes.ContainsByPredicate([G](const FVector& P) { return ArcTrain::AtDoor(float(P.X), float(P.Y), G->TrainOrder.QuayY); });
	const float Reach = ArcTrain::QuayLost + (QuayGo > 0.5f ? 400.f : 0.f); // sans va-et-vient à la limite
	const bool bLost = bQuay && Heroes.ContainsByPredicate([G, Reach](const FVector& P) { return FMath::Abs(float(P.Y) - G->TrainOrder.QuayY) > Reach; });
	QuayGo = FMath::FInterpConstantTo(QuayGo, bQuay && !bLost ? 1.f : 0.f, DeltaSeconds, 1.1f); // moins d'une seconde
	OnQuay = QuayGo * QuayGo * (3.f - 2.f * QuayGo);
	FArcRoomView Want = Frame(World, Heroes, Fight, Beside, OnQuay);
	if (!Want.bPlaced) return;
	FrameBoss(World, Heroes, DeltaSeconds, Want);
	// Partie lancée, étage changé, tout le groupe déplacé d'un coup : la caméra se pose, sans traverser la tour.
	bool bJump = !bPlaced || (Age < 3.f && Heroes.Num() != Last.Num());
	if (!bJump && Heroes.Num() == Last.Num())
	{
		bJump = true;
		for (int32 i = 0; i < Heroes.Num(); ++i) bJump &= FVector::DistSquared2D(Heroes[i], Last[i]) > FMath::Square(800.f);
	}
	// de l'autre côté d'une porte, aussi : les deux salles ne se touchent pas pour le joueur
	const int32 Room = AArcArena::RoomAt(Heroes[0]);
	bJump |= Room != LastRoom || FMath::Abs(Pitch - Want.Pitch) > 5.f; // monté à bord, ou descendu du train
	Pitch = Want.Pitch;
	LastRoom = Room;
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
