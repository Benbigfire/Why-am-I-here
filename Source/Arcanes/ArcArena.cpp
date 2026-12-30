#include "ArcArena.h"
#include "ArcJeuCore.h"
#include "Arcanes.h"
#include "ArcClay.h"
#include "ArcGalerie.h"
#include "ArcCasse.h"
#include "ArcCasseCore.h"
#include "ArcShopCore.h"
#include "ArcVivant.h"
#include "ArcTrain.h"
#include "ArcTrainCore.h"
#include "ArcTroupe.h"
#include "ArcFuite.h"
#include "ArcVillage.h"
#include "ArcVillageCore.h"
#include "ArcOuest.h"
#include "ArcPassants.h"
#include "ArcOuestCore.h"
#include "ArcShop.h"
#include "ArcCoffreFort.h"
#include "ArcMapCore.h"
#include "ArcTypes.h"
#include "ArcModel.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ArcWater.h"
#include "ArcPickup.h"
#include "ArcDeck.h"
#include "ArcEncre.h"
#include "ArcFaune.h"
#include "ArcGameState.h"
#include "ArcGens.h"
#include "ArcSound.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace
{
	/** Le flou de vitesse du train : 0 = aucun. Lu quand le train est construit. */
	TAutoConsoleVariable<float> CVarArcTrainBlur(TEXT("arc.TrainFlou"), 0.5f, TEXT("Attaque du train : flou du sol qui file, de 0 a 1"));

	// Plan de l'étage en cours. Le même tirage donne la même map sur toutes les machines.
	ArcMap::FMap GMap;
	ArcMap::FNav GNav;
	int32 GSeed = 0;
	int32 GFloor = 0; // 0 : rien de généré
	TArray<FArcMapRect> GRects;

	const ArcMap::FMap& CurrentMap()
	{
		if (GFloor == 0) AArcArena::SetMap(1, 1);
		return GMap;
	}

	/** Up : au-dessus du sol sec à cet endroit. */
	FVector ToVector(const ArcMap::FPt& P, float Up = 0.f) { return FVector(P.X, P.Y, GMap.FloorAt(P.X, P.Y, P.Z) + Up); }

	/** Room : seulement ceux de cette salle (-1 : tous). */
	TArray<FVector> ToVectors(const std::vector<ArcMap::FPt>& V, float Up, int32 Room = -1)
	{
		TArray<FVector> R;
		for (const ArcMap::FPt& P : V) if (Room < 0 || GMap.RoomAt(P.X, P.Y) == Room) R.Add(ToVector(P, Up));
		return R;
	}
}

AArcArena::AArcArena()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

UInstancedStaticMeshComponent* AArcArena::MakeISM(const TCHAR* Shape, const FLinearColor& Color, bool bCollide)
{
	UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(this);
	I->SetStaticMesh(Arc::Shape(Shape));
	I->SetMobility(EComponentMobility::Movable);
	I->SetupAttachment(RootComponent);
	if (bCollide)
	{
		I->SetCollisionProfileName(TEXT("BlockAll"));
		I->SetCollisionObjectType(ECC_WorldStatic);
	}
	else
	{
		I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	I->RegisterComponent();
	AddInstanceComponent(I);
	Arc::Paint(I, Color, 0.f);
	return I;
}

void AArcArena::Box(UInstancedStaticMeshComponent* ISM, float X0, float X1, float Y0, float Y1, float Z0, float Z1)
{
	const FVector C((X0 + X1) * 0.5f, (Y0 + Y1) * 0.5f, (Z0 + Z1) * 0.5f);
	const FVector S(FMath::Abs(X1 - X0) / 100.f, FMath::Abs(Y1 - Y0) / 100.f, FMath::Abs(Z1 - Z0) / 100.f);
	ISM->AddInstance(FTransform(FRotator::ZeroRotator, C, S), true);
}

void AArcArena::Decor(const TCHAR* Name, const FVector& At, float Yaw, const FVector& Scale, const FLinearColor& Tint, bool bShadow, int32 FromRoom)
{
	// Rien de visible ne reçoit l'ombre du sol ni celle des grands murs : les dessiner pour la lune doublait leur coût.
	const int32 Room = FromRoom == ArcMap::ByPlace ? RoomAt(At) : FromRoom;
	const FString Piece(Name);
	// Cadres à photo (4 à 6) et parodies (7 à 15) : les photos restent hors du dépôt. Sans image importée, un tableau ordinaire prend la place.
	const int32 Pic = Piece.StartsWith(TEXT("tableau_")) ? FCString::Atoi(Name + 8) : 0;
	UMaterialInterface* Photo = nullptr;
	if (Pic >= 4)
	{
		Photo = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Arc/Photos/M_Photo_%d.M_Photo_%d"), Pic, Pic), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Photo || !UArcModel::Mesh(Piece, TEXT("photo"))) { Decor(*FString::Printf(TEXT("tableau_%d"), (Pic - 4) % 3 + 1), At, Yaw, Scale, Tint, bShadow, FromRoom); return; }
	}
	bShadow = bShadow && Piece != TEXT("nuage") && !Piece.StartsWith(TEXT("pave_")) && Piece != TEXT("tapis") && Piece != TEXT("western_rue") && Piece != TEXT("western_place") && Piece != TEXT("western_parquet") && Piece != TEXT("western_carrelage") && Piece != TEXT("western_papiers") && !Piece.StartsWith(TEXT("western_tapis_")) && At.Z > ArcMap::FMap::RoomZ(FMath::Max(0, Room)) - 200.f;
	TObjectPtr<UInstancedStaticMeshComponent>& I = DecorISM.FindOrAdd(FName(*FString::Printf(TEXT("%s%s_%d%s"), Name, *Tint.ToFColor(false).ToHex(), Room, bShadow ? TEXT("") : TEXT("_n")))); // un lot par salle : on ne dessine que celle où l'on est (ShowRoom)
	if (!I)
	{
		const bool bCloud = FCString::Strcmp(Name, TEXT("nuage")) == 0;
		UStaticMesh* M = bCloud ? ArcClay::Mesh(Name) : UArcModel::Mesh(Name, TEXT("corps"));
		if (!M) return;
		I = NewObject<UInstancedStaticMeshComponent>(this);
		I->SetStaticMesh(M);
		I->SetMobility(EComponentMobility::Movable);
		I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		I->SetCastShadow(bShadow);
		UArcDeck::Simplify(I);
		I->SetupAttachment(RootComponent);
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(UArcModel::Clay(), I);
		Arc::SetColor(MID, Tint, bCloud ? 1.f : 0.f); // la brume luit autant que la lune l'éclaire : ni ombre dure ni grain, sinon on croit voir des rochers
		I->SetMaterial(0, MID);
		// les nuages et les grands murs qui ferment la vue n'ont pas à assombrir les salles
		if (bCloud || !bShadow) I->SetCastShadow(false);
		I->RegisterComponent();
		if (Room >= 0) RoomViews.Add(Room, I);
	}
	const FTransform Place(FRotator(0.f, Yaw - 90.f, 0.f), At, Scale); // les modèles regardent vers +Y
	I->AddInstance(Place, true);
	if (!Photo) return;
	TObjectPtr<UInstancedStaticMeshComponent>& Canvas = DecorISM.FindOrAdd(FName(*FString::Printf(TEXT("photo_%d_%d"), Pic, Room)));
	if (!Canvas)
	{
		Canvas = NewObject<UInstancedStaticMeshComponent>(this);
		Canvas->SetStaticMesh(UArcModel::Mesh(Piece, TEXT("photo")));
		Canvas->SetMobility(EComponentMobility::Movable);
		Canvas->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Canvas->SetCastShadow(false);
		Canvas->SetupAttachment(RootComponent);
		Canvas->SetMaterial(0, Photo);
		Canvas->RegisterComponent();
		if (Room >= 0) RoomViews.Add(Room, Canvas);
	}
	Canvas->AddInstance(Place, true);
}

void AArcArena::Fire(const FVector& At, bool bShadow)
{
	UArcModel* Model = bClay ? UArcModel::Build(this, RootComponent, TEXT("brasero"), 1.15f) : nullptr;
	if (Model)
	{
		Model->SetRelativeLocation(At);
		Arc::SetColor(Model->BodyMID, FLinearColor::White, 0.f);
		Braziers.Add(Model);
		// La lumière est juste au-dessus : la vasque dessinait un disque noir au pied de chaque brasero.
		TArray<USceneComponent*> Parts;
		Model->GetChildrenComponents(true, Parts);
		for (USceneComponent* S : Parts)
		{
			if (UPrimitiveComponent* C = Cast<UPrimitiveComponent>(S)) C->SetCastShadow(false);
		}
	}
	else
	{
		Arc::AddPart(this, RootComponent, TEXT("Cube"), At + FVector(0, 0, 55), FVector(0.8f, 0.8f, 1.1f), FRotator::ZeroRotator, Th.Wall);
		Arc::AddPart(this, RootComponent, TEXT("Cone"), At + FVector(0, 0, 150), FVector(0.7f, 0.7f, 0.9f), FRotator::ZeroRotator, Th.Flame, 12.f)->SetCastShadow(false);
	}
	Light(At + FVector(0, 0, 230), Th.Flame, 140.f, UArcDeck::IsFast() ? 1000.f : 1300.f, bShadow, 1.f);
}

void AArcArena::Light(const FVector& At, const FLinearColor& Color, float Intensity, float Radius, bool bShadow, float Flicker)
{
	UPointLightComponent* L = NewObject<UPointLightComponent>(this);
	L->SetupAttachment(RootComponent);
	L->SetMobility(EComponentMobility::Movable);
	L->SetRelativeLocation(At);
	L->SetIntensityUnits(ELightUnits::Candelas);
	L->SetIntensity(Intensity);
	L->SetAttenuationRadius(Radius);
	L->SetLightColor(Color);
	L->SetCastShadows(bShadow);
	L->SetSpecularScale(0.4f); // sinon chaque lumière laisse un point blanc qui glisse sur la pâte
	L->RegisterComponent();
	if (Flicker <= 0.f) return; // lune, relais : lumière fixe
	Flames.Add(L);
	FlameBase.Add(Intensity);
	FlameFlicker.Add(Flicker);
	FlameOfFloor.Add(&Color == &Th.Flame); // les autres ont une couleur à elles
}

void AArcArena::BuildGeometry()
{
	using namespace ArcMap;
	const FMap& M = CurrentMap();
	const bool bTrain = M.Kind == EKind::Train; // le sol se voit dans les wagons (UArcTrain) : ici, seulement de quoi marcher dessus
	const bool bSet = bTrain || M.Kind == EKind::Village || M.Kind == EKind::Ouest || M.Kind == EKind::Entremonde; // la rue et les planchers sont dans le décor
	bClay = UArcModel::Clay() && UArcModel::Mesh(TEXT("pave_1"), TEXT("corps"));

	if (bClay && UArcDeck::IsFast() && UArcModel::Mesh(TEXT("pave_1"), TEXT("corps"))->GetNumLODs() < 2)
	{
		UE_LOG(LogArcanes, Warning, TEXT("Modèles sans version allégée : lancer Art/alleger.py, sinon la Steam Deck perd en fluidité"));
	}

	for (int32 k = 0; k < Rooms; ++k)
	{
		UInstancedStaticMeshComponent* Under = MakeISM(TEXT("Cube"), Th.Wall * 0.25f);
		Under->SetCastShadow(false); // sous les pavés
		Dark.Add(Under);
		RoomViews.Add(k, Under);
		UInstancedStaticMeshComponent* Walls = MakeISM(TEXT("Cube"), FLinearColor::Black);
		Walls->SetVisibility(false);
		Walls->SetCollisionEnabled(ECollisionEnabled::NoCollision); // ShowRoom
		RoomWalls.Add(Walls);
	}
	auto Under = [&](const FRect& R) { return Dark[M.RoomAt((R.X0 + R.X1) * 0.5f, (R.Y0 + R.Y1) * 0.5f)].Get(); };
	Stone = MakeISM(TEXT("Cube"), Th.Stone);
	if (bSet) Stone->SetVisibility(false);
	Blocker = MakeISM(TEXT("Cube"), FLinearColor::Black);
	Blocker->SetVisibility(false);
	BlockerRound = MakeISM(TEXT("Cylinder"), FLinearColor::Black);
	BlockerRound->SetVisibility(false);
	// Barrières : elles arrêtent les personnages, mais ni la souris, ni les projectiles, ni l'escalade automatique.
	Barrier = MakeISM(TEXT("Cube"), FLinearColor::Black);
	Barrier->SetVisibility(false);
	Barrier->SetCollisionObjectType(ECC_WorldDynamic);
	BarrierRound = MakeISM(TEXT("Cylinder"), FLinearColor::Black);
	BarrierRound->SetVisibility(false);
	BarrierRound->SetCollisionObjectType(ECC_WorldDynamic);

	// ----- Le socle, puis chaque salle à sa hauteur, l'eau 24 cm plus bas -----
	// autour et dessous, le vide : devant la caméra, on voit la tranche du sol (ArcMapCore, Enclosure)
	if (M.Kind != EKind::Ouest) for (const FRect& R : M.Ground) // le relief de la grande carte est dans UArcOuest
	{
		if (bClay && !bSet) Box(Under(R), R.X0, R.X1, R.Y0, R.Y1, R.Z - 70, R.Z - 7); // joints sombres entre les pavés
		Box(bClay ? Blocker : Stone, R.X0, R.X1, R.Y0, R.Y1, BedZ - 5, R.Z);
	}
	for (const FRect& R : M.Decks) Box(Blocker, R.X0, R.X1, R.Y0, R.Y1, R.Z - ArcTrain::DeckThick, R.Z);
	if (bTrain)
	{
		// le bord du fond s'ouvre en gare : un cube invisible par morceau, comme les autres barrières
		auto Hidden = [this](const FVector& C, const FVector& S, bool bFloor)
		{
			UStaticMeshComponent* P = Arc::AddPart(this, RootComponent, TEXT("Cube"), C, S / 100.f, FRotator::ZeroRotator, FLinearColor::Black);
			P->SetVisibility(false);
			P->SetCastShadow(false);
			P->SetCollisionProfileName(TEXT("BlockAll"));
			P->SetCollisionObjectType(bFloor ? ECC_WorldStatic : ECC_WorldDynamic);
			return P;
		};
		using namespace ArcTrain;
		// un quai devant le premier ou le dernier wagon plat dépasse du train : le bord continue, fermé
		for (int32 i = -5; i < 35; ++i) TrainSide.Add(Hidden(FVector(HalfWide + 42.f, -HalfLong + (i + 0.5f) * QuayPiece, 1400.f), FVector(84.f, QuayPiece, 3000.f), false));
		const float Mid = HalfWide + QuayDeep * 0.5f;
		QuayParts.Add(Hidden(FVector(Mid + 20.f, 0, -20.f), FVector(QuayDeep + 40.f, 2.f * QuayHalf, 40.f), true));
		QuayParts.Add(Hidden(FVector(HalfWide + QuayDeep + 42.f, 0, 1400.f), FVector(84.f, 2.f * QuayHalf + 160.f, 3000.f), false));
		for (int32 s = -1; s <= 1; s += 2) QuayParts.Add(Hidden(FVector(Mid + 42.f, s * (QuayHalf + 42.f), 1400.f), FVector(QuayDeep, 84.f, 3000.f), false));
		for (UStaticMeshComponent* P : QuayParts) P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		GMap.bQuay = false;
	}
	// le fond des bassins, dans la salle d'entrée aussi : sans lui, un héros étourdi ou en armure tombait sous la tour
	for (const FRect& R : M.Water) Box(Under(R), R.X0, R.X1, R.Y0, R.Y1, R.Z - 70, R.Z + BedZ);
	for (const FRect& R : M.Bridges) Box(Under(R), R.X0, R.X1, R.Y0, R.Y1, R.Z - 70, R.Z + WaterZ - 4);
	for (const FRect& R : M.Bridges) Box(bClay ? Blocker : Stone, R.X0, R.X1, R.Y0, R.Y1, BedZ - 5, R.Z);
	auto Slab = [&](UInstancedStaticMeshComponent* ISM, const FPt& C, float Yaw, float Long, float Wide, float Top)
	{
		const float Deep = Top - (BedZ - 5);
		ISM->AddInstance(FTransform(FRotator(0.f, Yaw, 0.f), FVector(C.X, C.Y, Top - Deep * 0.5f), FVector(Long / 100.f, Wide / 100.f, Deep / 100.f)), true);
	};
	for (const FRamp& R : M.Ramps)
	{
		// les marches sont un décor : on monte une pente douce, puis un palier jusqu'à la grille
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(R.Dir.Y, R.Dir.X)), Rise = R.Z1 - R.Z0;
		const FRotator Tilt(FMath::RadiansToDegrees(FMath::Atan2(Rise, R.Len)), Yaw, 0.f);
		const FVector Mid(R.Foot.X + R.Dir.X * R.Len * 0.5f, R.Foot.Y + R.Dir.Y * R.Len * 0.5f, (R.Z0 + R.Z1) * 0.5f);
		const float Thick = 60.f;
		(bClay ? Blocker : Stone)->AddInstance(FTransform(Tilt, Mid - Tilt.RotateVector(FVector::UpVector) * Thick * 0.5f, FVector(FMath::Sqrt(R.Len * R.Len + Rise * Rise) / 100.f, R.Side / 50.f, Thick / 100.f)), true);
		const float Flat = R.Flat > 0.f ? R.Flat : 46.f; // le palier
		const FPt Top{ R.Foot.X + R.Dir.X * (R.Len + Flat * 0.5f - 1.f), R.Foot.Y + R.Dir.Y * (R.Len + Flat * 0.5f - 1.f) };
		Slab(bClay ? Blocker : Stone, Top, Yaw, Flat, R.Side * 2.f, R.Z1);
		// la rampe du train est pleine dessous : on ne passe pas à travers ses caisses
		if (bTrain) for (int32 k = 1; k < 8; ++k)
		{
			const float A = R.Len * k / 8.f, High = Rise * k / 8.f - 25.f;
			if (High < 5.f) continue;
			Blocker->AddInstance(FTransform(FRotator(0.f, Yaw, 0.f), FVector(R.Foot.X + R.Dir.X * (A + R.Len / 16.f), R.Foot.Y + R.Dir.Y * (A + R.Len / 16.f), R.Z0 + High * 0.5f), FVector(R.Len / 800.f, R.Side / 50.f, High / 100.f)), true);
		}
	}

	// Barrière plus haute que tout héros projeté coup sur coup ; au sommet, elle s'arrête sous Vorgath, qui tourne à 13 m du sol.
	const float BarrierTall = M.Kind == EKind::Sommet ? 1240.f : 3000.f;
	// ----- Murs : une barrière pour les personnages ; les hauts arrêtent aussi les tirs, on vise par-dessus les murets -----
	auto Wall = [&](const FPt& C, float Yaw, float Thick, float Long, float High, float Z)
	{
		const FRotator R(0.f, Yaw, 0.f);
		const FVector S(Thick / 100.f, Long / 100.f, 1.f);
		Barrier->AddInstance(FTransform(R, FVector(C.X, C.Y, Z - 40.f + BarrierTall * 0.5f), FVector(S.X, S.Y, BarrierTall / 100.f)), true);
		if (High > ShotH || !bClay) (bClay ? Blocker : Stone)->AddInstance(FTransform(R, FVector(C.X, C.Y, Z + High * 0.5f), FVector(S.X, S.Y, High / 100.f)), true);
	};
	for (const FRim& R : M.Rim)
	{
		if (!R.bShared) Wall(R.C, R.Yaw, 84.f, R.Long, R.H, R.Z);
		// une cloison : elle arrête déjà les personnages (Inner) ; les tirs, seulement du côté où elle est haute
		else if (R.H > ShotH) RoomWalls[R.Room]->AddInstance(FTransform(FRotator(0.f, R.Yaw, 0.f), FVector(R.C.X, R.C.Y, R.Z + R.H * 0.5f), FVector(0.84f, R.Long / 100.f, R.H / 100.f)), true);
	}
	if (!bTrain) for (const FWall& W : M.Inner) // au train, ils ne servent qu'aux chemins : le toit et la rampe arrêtent déjà les corps, et un héros peut sauter du toit
	{
		const float Long = FMath::Sqrt(FMath::Square(W.B.X - W.A.X) + FMath::Square(W.B.Y - W.A.Y));
		if (W.Passage >= 0)
		{
			// à part : il disparaît quand le passage s'ouvre
			const FRotator R(0.f, FMath::RadiansToDegrees(FMath::Atan2(W.B.Y - W.A.Y, W.B.X - W.A.X)), 0.f);
			for (int32 k = 0; k < (W.H > ShotH ? 2 : 1); ++k)
			{
				const float Tall = k == 0 ? BarrierTall : W.H, Low = k == 0 ? W.Z - 40.f : W.Z;
				UStaticMeshComponent* P = Arc::AddPart(this, RootComponent, TEXT("Cube"), FVector((W.A.X + W.B.X) * 0.5f, (W.A.Y + W.B.Y) * 0.5f, Low + Tall * 0.5f), FVector(Long / 100.f, 2.f * W.T / 100.f, Tall / 100.f), R, FLinearColor::Black);
				P->SetVisibility(false);
				P->SetCastShadow(false);
				P->SetCollisionProfileName(TEXT("BlockAll"));
				P->SetCollisionObjectType(k == 0 ? ECC_WorldDynamic : ECC_WorldStatic);
				if (M.Passages[W.Passage].bOpen) P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				PassageWalls.Add(P);
				PassageOf.Add(W.Passage);
			}
			continue;
		}
		Wall({ (W.A.X + W.B.X) * 0.5f, (W.A.Y + W.B.Y) * 0.5f }, FMath::RadiansToDegrees(FMath::Atan2(W.B.Y - W.A.Y, W.B.X - W.A.X)) + 90.f, 2.f * W.T, Long, W.H, W.Z);
	}

	// ----- Décor -----
	const FLinearColor Tints[] = { FLinearColor::White, Th.ClayStone(), Th.ClayMoss(), Th.Clay(), FLinearColor(1.5f, 1.8f, 2.5f), Th.ClayStone() * 0.68f, (Th.Fog * (Th.Kind == 4 ? 1.6f : 0.8f)).Desaturate(0.5f) }; // la brume, sombre sous les salles : le regard reste sur les héros
	for (const FItem& I : M.Items)
	{
		FLinearColor Tint = Tints[int32(I.Tint)];
		if (Th.Kind == 1 && I.Tint == ETint::Blanc) Tint = Th.Clay();
		Decor(ANSI_TO_TCHAR(I.Name), FVector(I.X, I.Y, I.Z), I.Yaw, FVector(I.SX, I.SY, I.SZ), Tint, I.Tint != ETint::Sombre && I.Room != Always, I.Room);
	}
	for (const FPost& P : M.Posts)
	{
		const float Z = M.FloorAt(P.X, P.Y);
		BarrierRound->AddInstance(FTransform(FRotator::ZeroRotator, FVector(P.X, P.Y, Z + 450.f), FVector(P.R / 50.f, P.R / 50.f, 9.f)), true);
		// Seuls les vrais piliers arrêtent les tirs ; on tire par-dessus les caisses et les braseros.
		if (P.H > ShotH) BlockerRound->AddInstance(FTransform(FRotator::ZeroRotator, FVector(P.X, P.Y, Z + P.H * 0.5f), FVector(P.R / 50.f, P.R / 50.f, P.H / 100.f)), true);
		if (!bClay) Stone->AddInstance(FTransform(FRotator::ZeroRotator, FVector(P.X, P.Y, Z + P.H * 0.5f), FVector(P.R / 50.f, P.R / 50.f, P.H / 100.f)), true);
	}

	// ----- Relais de foudre -----
	AArcGameState* GS = GetWorld()->GetGameState<AArcGameState>();
	if (GS) GS->MetalPoints.Reset();
	const FLinearColor Spark(0.4f, 0.8f, 1.f);
	const bool bCoil = bClay && UArcModel::Mesh(TEXT("relais"), TEXT("corps")); // posé avec le décor, sa boule comprise
	for (const FPt& P : M.Metal)
	{
		if (!bCoil) Arc::AddPart(this, RootComponent, TEXT("Sphere"), ToVector(P, 200), FVector(0.6f), FRotator::ZeroRotator, Spark, 2.f)->SetCastShadow(false);
		Light(ToVector(P, 310), Spark, 26.f, 600.f, false, 0.f); // assez loin de la boule pour ne pas la brûler
		if (GS) GS->MetalPoints.Add(ToVector(P));
	}
}

void AArcArena::BuildDoors()
{
	if (Th.Kind >= 5) return; // le train et la grande carte n'ont pas de portes ; celles du village sont dans ses façades
	// L'arche est dans le décor (ArcMapCore, Doors). Ici, le battant, et la lumière qui dit « c'est ouvert ».
	constexpr float Half = 69.f; // demi-largeur du battant
	const ArcMap::FMap& M = CurrentMap();
	const FLinearColor Warm(1.f, 0.72f, 0.3f);
	UStaticMesh* Mesh = bClay ? UArcModel::Mesh(TEXT("porte"), TEXT("corps")) : nullptr;
	for (int32 k = 0; k < ArcMap::Rooms - 1; ++k)
	{
		const ArcMap::FGate& G = M.Gates[k];
		const FRotator R(0.f, G.Yaw, 0.f);
		const FVector At(G.P.X, G.P.Y, G.Z);
		USceneComponent* Hinge = NewObject<USceneComponent>(this);
		Hinge->SetupAttachment(RootComponent);
		Hinge->SetRelativeLocationAndRotation(At + R.RotateVector(FVector(10.f, -Half, 0.f)), R);
		Hinge->RegisterComponent();
		if (Mesh)
		{
			UStaticMeshComponent* Leaf = NewObject<UStaticMeshComponent>(this);
			Leaf->SetStaticMesh(Mesh);
			Leaf->SetMobility(EComponentMobility::Movable);
			Leaf->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Leaf->SetupAttachment(Hinge);
			Leaf->SetRelativeTransform(FTransform(FRotator(0.f, -90.f, 0.f), FVector(0.f, Half, 0.f), FVector(0.85f, 1.f, 0.86f))); // les modèles regardent vers +Y
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(UArcModel::Clay(), Leaf);
			Arc::SetColor(MID, Th.ClayStone(), 0.f);
			Leaf->SetMaterial(0, MID);
			Leaf->RegisterComponent();
		}
		else Arc::AddPart(this, Hinge, TEXT("Cube"), FVector(0.f, Half, 100.f), FVector(0.1f, 1.38f, 2.f), FRotator::ZeroRotator, Th.Wood);
		UStaticMeshComponent* Glow = Arc::AddPart(this, RootComponent, TEXT("Cube"), At + R.RotateVector(FVector(5.f, 0.f, 98.f)), FVector(0.05f, 1.34f, 1.94f), R, Warm, 2.f);
		Glow->SetCastShadow(false);
		Glow->SetVisibility(false);
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(RootComponent);
		L->SetMobility(EComponentMobility::Movable);
		L->SetRelativeLocation(At + R.RotateVector(FVector(170.f, 0.f, 190.f)));
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(0.f);
		L->SetAttenuationRadius(900.f);
		L->SetLightColor(Warm);
		L->SetCastShadows(false);
		L->SetSpecularScale(0.4f);
		L->RegisterComponent();
		DoorLeaves.Add(Hinge);
		DoorGlows.Add(Glow);
		DoorLights.Add(L);
		DoorOpen.Add(0.f);
		RoomViews.Add(k, Hinge);
		RoomViews.Add(k, Glow);
	}
}

void AArcArena::MoveDoors(float DeltaSeconds)
{
	const AArcGameState* GS = GetWorld()->GetGameState<AArcGameState>();
	if (!GS) return;
	if (GFloor == Floor && GSeed == Seed && GS->Floor == Floor)
	{
		LockRoom(GS->Room); // les invités apprennent ici dans quelle salle on est
		if (ShownRoom != GS->Room) ShowRoom(GS->Room);
	}
	// Ce qui est posé par terre dans une autre salle ne doit pas flotter dans le vide : le coffre pas encore atteint, un bassin.
	SortWait -= DeltaSeconds;
	if (SortWait <= 0.f && ShownRoom >= 0)
	{
		SortWait = 0.2f;
		const auto Sort = [this](AActor* A) { const bool bAway = RoomAt(A->GetActorLocation()) != ShownRoom; if (A->IsHidden() != bAway) A->SetActorHiddenInGame(bAway); };
		for (TActorIterator<AArcPickup> It(GetWorld()); It; ++It) Sort(*It);
		for (TActorIterator<AArcWater> It(GetWorld()); It; ++It) Sort(*It);
		if (IsVillage())
		{
			for (TActorIterator<AArcShop> It(GetWorld()); It; ++It) Sort(*It);
			for (TActorIterator<AArcCoffreFort> It(GetWorld()); It; ++It) Sort(*It);
		}
		if (!IsOuest()) for (TActorIterator<AArcCasse> It(GetWorld()); It; ++It) Sort(*It); // là-bas, UArcOuest::Veil s'en charge
	}
	for (int32 k = 0; k < DoorOpen.Num(); ++k)
	{
		const float Goal = GS->OpenGate == k ? 1.f : 0.f;
		if (DoorOpen[k] == Goal) continue;
		if (DoorOpen[k] == 0.f) ArcSound::Play(this, EArcSfx::Thump, GateSpot(k), 1.f);
		DoorOpen[k] = Goal > 0.f ? FMath::FInterpConstantTo(DoorOpen[k], Goal, DeltaSeconds, 1.4f) : 0.f; // elle se referme dans le noir, quand tout le monde est passé
		const float Swing = FMath::InterpEaseOut(0.f, 1.f, DoorOpen[k], 2.f);
		DoorLeaves[k]->SetRelativeRotation(FRotator(0.f, CurrentMap().Gates[k].Yaw - 100.f * Swing, 0.f));
		DoorGlows[k]->SetVisibility(DoorOpen[k] > 0.f);
		DoorLights[k]->SetIntensity(90.f * Swing);
	}
}

void AArcArena::ShowRoom(int32 Room)
{
	ShownRoom = Room;
	SortWait = 0.f;
	for (const TPair<int32, TWeakObjectPtr<USceneComponent>>& V : RoomViews)
	{
		USceneComponent* C = V.Value.Get();
		if (!C) continue;
		// les lampes par la visibilité : rien d'autre ne la change ; le reste par « caché en jeu », sans toucher à ce qui s'allume et s'éteint
		if (Cast<ULightComponent>(C)) C->SetVisibility(V.Key == Room);
		else C->SetHiddenInGame(V.Key != Room, true);
	}
	if (Galerie.IsValid()) Galerie->Show(Room == ArcMap::BossRoom);
	if (Vivant.IsValid()) Vivant->Show(Room);
	for (int32 k = 0; k < RoomWalls.Num(); ++k) RoomWalls[k]->SetCollisionEnabled(k == Room ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
}

void AArcArena::BuildThemeDecor()
{
	if (Th.Kind != 1) return;
	// Crypte : cristaux de givre au pied des murs. Sans collision.
	const ArcMap::FMap& M = CurrentMap();
	for (int32 i = 0, Placed = 0; i < 600 && Placed < 24; ++i)
	{
		const float X = Rng.FRandRange(-ArcMap::Half, ArcMap::Half), Y = Rng.FRandRange(-ArcMap::Half, ArcMap::Half);
		if (M.At(X, Y) != ArcMap::ECell::Sol || !M.Free(X, Y, 30.f) || M.WallGap(X, Y) > 70.f) continue;
		const float H = Rng.FRandRange(0.5f, 1.2f);
		ArcClay::Add(this, RootComponent, TEXT("cristaux"), FVector(X, Y, M.FloorAt(X, Y)), FRotator(0, Rng.FRandRange(0, 360), 0), FVector(H), FLinearColor(0.4f, 0.68f, 0.9f), 0.25f)->SetCastShadow(false);
		++Placed;
	}
}

/** Ce que Benjamin règle : à la construction de l'étage, puis dès qu'un réglage change pendant la partie. */
void AArcArena::ApplyLight()
{
	LightVersion = ArcLumiere::Version;
	const FArcFloorTheme T = Theme(Floor);
	Th.Flame = T.Flame; Th.Moon = T.Moon; Th.Sky = T.Sky; Th.Fog = T.Fog;
	Moon->SetIntensity(T.MoonIntensity * 1.35f * ArcLumiere::Moon * (bCellar ? 0.05f : 1.f)); // le milieu des salles est loin des braseros : la lune et le ciel l'éclairent
	Moon->SetLightColor(T.Moon);
	Sky->SetIntensity(1.6f * ArcLumiere::Sky * (bCellar ? 0.4f : 1.f));
	Sky->SetLightColor(T.Sky);
	Fog->SetFogDensity(bCellar ? 0.f : T.FogDensity * 0.55f * ArcLumiere::Fog); // la caméra est presque deux fois plus loin : la même brume à l'image
	Fog->SetFogInscatteringColor(T.Fog);
	PP->Settings.BloomIntensity = ArcLumiere::Bloom;
	PP->Settings.VignetteIntensity = ArcLumiere::Vignette;
	PP->Settings.AutoExposureBias = ArcLumiere::Exposure;
	PP->Settings.ColorSaturation = FVector4(ArcLumiere::Saturation, ArcLumiere::Saturation, ArcLumiere::Saturation, 1.f);
	for (int32 i = 0; i < Flames.Num(); ++i) if (Flames[i] && FlameOfFloor[i]) Flames[i]->SetLightColor(T.Flame);
}

UDirectionalLightComponent* AArcArena::GetSun() const { return Moon; }

void AArcArena::BuildLighting()
{
	bCellar = false;
	// Lune froide et brume bleutée ; la chaleur vient des braseros. La lumière soutient l'action sans la dominer.
	Moon = NewObject<UDirectionalLightComponent>(this);
	Moon->SetMobility(EComponentMobility::Movable);
	Moon->SetupAttachment(RootComponent);
	Moon->SetRelativeRotation(FRotator(-48.f, 35.f, 0.f));
	Moon->SetAtmosphereSunLight(true);
	if (Th.Kind == 5) Moon->SetRelativeRotation(FRotator(ArcTrain::KeyPitch, ArcTrain::KeyYaw, 0.f)); // au train, le soleil se couche : ombres longues
	if (UArcDeck::IsFast()) Moon->SetDynamicShadowDistanceMovableLight(6500.f); // la salle et sa voisine, pas toute la tour ; ombres plus nettes
	Moon->SetShadowAmount(0.65f); // l'ombre d'un mur ne doit pas faire un trou noir dans le sol

	Sky = NewObject<USkyLightComponent>(this);
	Sky->SetMobility(EComponentMobility::Movable);
	Sky->SetupAttachment(RootComponent);
	Sky->SourceType = ESkyLightSourceType::SLS_CapturedScene;
	Sky->SetLowerHemisphereColor(FLinearColor(0.05f, 0.06f, 0.08f));

	Fog = NewObject<UExponentialHeightFogComponent>(this);
	Fog->SetupAttachment(RootComponent);
	Fog->SetRelativeLocation(FVector(0, 0, -200));
	Fog->SetFogHeightFalloff(0.35f);
	Fog->SetVolumetricFog(Th.Kind != 5);
	if (Th.Kind == 5)
	{
		// au train, la brume commence derrière lui : le combat reste net, la vallée se perd dans le soir
		Fog->SetStartDistance(3200.f);
		Fog->SetFogMaxOpacity(0.55f);
		Fog->SetFogCutoffDistance(ArcTrain::FogEnd); // la vallée et le ciel sont peints avec leur brume : une deuxième les délaverait
		// et le soleil couchant, derrière la vallée, dore les silhouettes : un contre-jour sans ombre, donc presque gratuit
		UDirectionalLightComponent* Back = NewObject<UDirectionalLightComponent>(this);
		Back->SetMobility(EComponentMobility::Movable);
		Back->SetupAttachment(RootComponent);
		Back->SetRelativeRotation(FRotator(ArcTrain::GlowPitch, ArcTrain::GlowYaw, 0.f));
		Back->SetIntensity(2.6f);
		Back->SetLightColor(FLinearColor(1.f, 0.5f, 0.2f));
		Back->SetCastShadows(false);
		Back->SetAtmosphereSunLight(false);
		Back->ForwardShadingPriority = -1; // le soleil garde la première place
		Back->ComponentTags.Add(TEXT("ContreJour"));
		Back->RegisterComponent();
	}

	PP = NewObject<UPostProcessComponent>(this);
	PP->SetupAttachment(RootComponent);
	PP->bUnbound = true;
	PP->Settings.bOverride_BloomIntensity = true;
	PP->Settings.bOverride_VignetteIntensity = true;
	// Exposition fixe : sinon l'adaptation automatique éclaircit le donjon jusqu'à le rendre pâle.
	PP->Settings.bOverride_AutoExposureMinBrightness = true;
	PP->Settings.AutoExposureMinBrightness = 1.f;
	PP->Settings.bOverride_AutoExposureMaxBrightness = true;
	PP->Settings.AutoExposureMaxBrightness = 1.f;
	PP->Settings.bOverride_AutoExposureBias = true;
	// Pas de flou de mouvement : il efface les empreintes de la pâte sur tout ce qui bouge vite.
	PP->Settings.bOverride_MotionBlurAmount = true;
	PP->Settings.MotionBlurAmount = 0.f;
	if (Th.Kind == 5)
	{
		// sauf au train : le sol file dessous à 27 m/s, et c'est son flou qui donne la vitesse. Court et borné : ceux qui se battent ne bougent presque pas à l'image, ils restent nets
		PP->Settings.MotionBlurAmount = FMath::Clamp(CVarArcTrainBlur.GetValueOnGameThread(), 0.f, 1.f);
		PP->Settings.bOverride_MotionBlurMax = true;
		PP->Settings.MotionBlurMax = 3.f;
		PP->Settings.bOverride_MotionBlurTargetFPS = true;
		PP->Settings.MotionBlurTargetFPS = 30;
	}
	PP->Settings.bOverride_ColorSaturation = true;
	ApplyLight();
	ArcEncre::Attach(PP);
	PP->RegisterComponent();
	Sky->RegisterComponent();
	Fog->RegisterComponent();
	Moon->RegisterComponent();

	// Les braseros éclairent la map ; seuls les deux premiers de chaque salle projettent des ombres (coût : on ne voit qu'une salle ou deux).
	// En éclairage allégé (Steam Deck) aucun : chacun redessine tout ce qui l'entoure, dans six directions, à chaque image.
	const bool bFast = UArcDeck::IsFast();
	const int32 MaxShadows = bFast ? 0 : 2;
	const ArcMap::FMap& M = CurrentMap();
	int32 Shadows[ArcMap::Rooms] = {};
	for (const ArcMap::FPt& P : M.Fires) Fire(ToVector(P), Shadows[M.RoomAt(P.X, P.Y)]++ < MaxShadows);
	// une seule grande lumière douce par bâtiment du village : dedans, tout doit se lire, sur Deck aussi
	if (Th.Kind == 6) for (int32 k = 1; k < ArcMap::Rooms; ++k) Light(FVector((M.Box[k].X0 + M.Box[k].X1) * 0.5f - 250.f, (M.Box[k].Y0 + M.Box[k].Y1) * 0.5f, 420.f), FLinearColor(1.f, 0.72f, 0.42f), 60.f, 2400.f, false, 0.f);
	// la façade de la gare et la locomotive, éclairées comme une scène au bout de la rue
	if (Th.Kind == 6) Light(FVector(ArcVillage::RailX - 700.f, ArcVillage::HallY + 300.f, 750.f), FLinearColor(1.f, 0.7f, 0.4f), 90.f, 2600.f, false, 0.f);
	if (bFast) return; // les bougies et les grillages brillent encore, sans éclairer autour
	for (const ArcMap::FPt& P : M.Candles) Light(ToVector(P, 90) + FVector(-75, -60, 0), Th.Flame, 12.f, 450.f, false, 0.5f);
	// clair de lune au pied des grillages
	for (const ArcMap::FPt& P : M.Windows) Light(ToVector(P, 130), FLinearColor(0.45f, 0.6f, 1.f), 14.f, 500.f, false, 0.f);
	// le grand fourneau du maître de forge rougeoie sur toute sa salle
	if (Th.Kind == 2) Light(FVector(M.Furnace.X - 230.f, M.Furnace.Y, ArcMap::FMap::RoomZ(ArcMap::BossRoom) + 230.f), FLinearColor(1.f, 0.4f, 0.1f), 55.f, 1500.f, false, 0.25f);
}

void AArcArena::SpawnWaters()
{
	UWorld* W = GetWorld();
	if (!W || W->GetNetMode() == NM_Client) return;
	// Les nappes qui se touchent forment un seul plan d'eau : la foudre et le poison y courent, pas d'une fontaine à l'autre.
	const std::vector<ArcMap::FRect>& Rects = CurrentMap().Water;
	TArray<int32> Group;
	for (int32 i = 0; i < int32(Rects.size()); ++i) Group.Add(i + 1);
	for (bool bAgain = true; bAgain;)
	{
		bAgain = false;
		for (int32 i = 0; i < Group.Num(); ++i) for (int32 j = 0; j < i; ++j)
		{
			const ArcMap::FRect& A = Rects[i];
			const ArcMap::FRect& B = Rects[j];
			if (Group[i] == Group[j] || A.X0 > B.X1 || B.X0 > A.X1 || A.Y0 > B.Y1 || B.Y0 > A.Y1) continue;
			Group[i] = Group[j] = FMath::Min(Group[i], Group[j]);
			bAgain = true;
		}
	}
	for (int32 k = 0; k < Group.Num(); ++k)
	{
		const ArcMap::FRect& D = Rects[k];
		const FTransform T(FVector((D.X0 + D.X1) * 0.5f, (D.Y0 + D.Y1) * 0.5f, D.Z + ArcMap::WaterZ));
		AArcWater* Wt = W->SpawnActorDeferred<AArcWater>(AArcWater::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Wt) continue;
		Wt->Min = FVector2D(D.X0, D.Y0);
		Wt->Max = FVector2D(D.X1, D.Y1);
		Wt->SurfaceZ = D.Z + ArcMap::WaterZ;
		Wt->FloorZ = D.Z + ArcMap::BedZ;
		Wt->Group = Group[k];
		Wt->FinishSpawning(T);
	}
}

void AArcArena::SpawnBreaks()
{
	UWorld* W = GetWorld();
	if (!W || W->GetNetMode() == NM_Client) return;
	const std::vector<ArcMap::FBreak>& All = CurrentMap().Breaks;
	int32 Count[ArcMap::Rooms] = {}, Next[ArcMap::Rooms] = {};
	for (const ArcMap::FBreak& B : All) ++Count[RoomAt(FVector(B.X, B.Y, B.Z))];
	for (const ArcMap::FBreak& B : All)
	{
		// la salle cache toujours la même somme, quel que soit le nombre d'objets
		const int32 Room = RoomAt(FVector(B.X, B.Y, B.Z));
		AArcCasse::Spawn(W, FVector(B.X, B.Y, B.Z), B.Yaw, EArcCasse(B.Kind), ArcCasse::Share(ArcShop::HiddenCoins(), Count[Room], Next[Room]++));
	}
}

void AArcArena::BeginPlay()
{
	Super::BeginPlay();
	SetMap(Seed, Floor);
	Th = Theme(Floor);
	Rng.Initialize(7919 * Floor + Seed);
	BuildGeometry();
	BuildDoors();
	BuildThemeDecor();
	if (Th.Kind == 3) Galerie = UArcGalerie::Build(this);
	if (Th.Kind == 5) UArcTrain::Build(this, Seed);
	if (Th.Kind == 6) UArcVillage::Build(this, Seed); // posé en salle 0 : ShowRoom le cache avec la rue
	if (Th.Kind == 6) UArcGens::Village(this);
	if (Th.Kind == 6) UArcTroupe::Build(this);
	if (Th.Kind == 6) UArcFuite::Build(this);
	if (Th.Kind == 7)
	{
		UArcOuest::Build(this);
		UArcPassants::Build(this);
		UArcFaune::Build(this);
	}
	BuildLighting();
	SpawnWaters();
	SpawnBreaks();
	Vivant = UArcVivant::Build(this);
	// le reste (braseros, lampes, cristaux) se voit depuis la salle où il est posé
	TSet<USceneComponent*> Known;
	for (const TPair<int32, TWeakObjectPtr<USceneComponent>>& V : RoomViews) Known.Add(V.Value.Get());
	for (const TObjectPtr<USceneComponent>& C : RootComponent->GetAttachChildren())
	{
		if (!C || Known.Contains(C) || C->IsA<UInstancedStaticMeshComponent>() || C->IsA<UDirectionalLightComponent>() || C->IsA<USkyLightComponent>()
			|| C->IsA<UExponentialHeightFogComponent>() || C->IsA<UPostProcessComponent>() || C->IsA<UArcGalerie>() || C->IsA<UArcVivant>() || C->IsA<UArcTrain>()) continue;
		RoomViews.Add(RoomAt(C->GetComponentLocation()), C);
	}
	const AArcGameState* GS = GetWorld()->GetGameState<AArcGameState>();
	ShowRoom(GS ? GS->Room : 0);
}

void AArcArena::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;
	if (LightVersion != ArcLumiere::Version && PP) ApplyLight();
	ArcEncre::Update(PP);
	MoveDoors(DeltaSeconds);
	// la flamme garde ses 20 poses par seconde ; la lumière, elle, varie à chaque image, sans marches
	PoseWait -= DeltaSeconds;
	if (PoseWait <= 0.f)
	{
		PoseWait = 0.05f;
		for (UArcModel* B : Braziers)
		{
			if (B) B->Flicker(Time);
		}
	}
	for (int32 i = 0; i < Flames.Num(); ++i)
	{
		if (Flames[i])
		{
			// lent, faible, et jamais deux feux ensemble : plusieurs lumières rapides se recouvraient et tout le sol papillotait
			const float F = 0.05f * FMath::Sin(Time * (2.1f + 0.13f * (i % 7)) + i * 2.4f) + 0.025f * FMath::Sin(Time * (5.3f + 0.21f * (i % 5)) + i * 4.1f);
			Flames[i]->SetIntensity(ArcLumiere::Torches * FlameBase[i] * (0.9f + F * FlameFlicker[i]));
		}
	}
}

// ------------------------------------------------------------------------------------------------
// Le plan de l'étage en cours, vu par le reste du jeu
// ------------------------------------------------------------------------------------------------

void AArcArena::SetMap(int32 InSeed, int32 InFloor)
{
	InFloor = FMath::Max(1, InFloor);
	if (InSeed == GSeed && InFloor == GFloor) return;
	GSeed = InSeed;
	GFloor = InFloor;
	ArcMap::Generate(GMap, uint32(InSeed), InFloor);
	GNav.Build(GMap);
	GRects.Reset();
	if (GMap.Kind == ArcMap::EKind::Train)
	{
		// la carte : chaque wagon, les plus hauts et les étages en plus foncé
		for (const ArcTrain::FCar& C : ArcTrain::Train)
		{
			GRects.Add({ -ArcTrain::HalfWide, ArcTrain::HalfWide, C.Rear, C.Front(), 0 });
			if (C.High()) GRects.Add({ C.bDeck ? ArcTrain::DeckX : -ArcTrain::HalfWide, ArcTrain::HalfWide, C.Rear, C.Front(), 4 });
		}
		return;
	}
	if (GMap.Kind == ArcMap::EKind::Ouest)
	{
		// la carte : le terrain et les bâtiments, en rectangles droits ; ils sont peu tournés, et de si loin cela ne se voit pas. Puis le ravin
		for (const ArcMap::FQuarter& Q : GMap.Quarters) GRects.Add({ Q.Box.X0, Q.Box.X1, Q.Box.Y0, Q.Box.Y1, 0 });
		for (const ArcMap::FRiver& R : GMap.Rivers) for (size_t k = 1; k < R.Line.size(); ++k)
		{
			const ArcMap::FPt A = R.Line[k - 1], B = R.Line[k];
			const int32 K = FMath::Max(1, FMath::CeilToInt(FMath::Sqrt(FMath::Square(B.X - A.X) + FMath::Square(B.Y - A.Y)) / R.Half));
			for (int32 i = 0; i <= K; ++i)
			{
				const float T = float(i) / K, X = FMath::Lerp(A.X, B.X, T), Y = FMath::Lerp(A.Y, B.Y, T);
				if (ArcOuest::Within(GMap, X, Y)) GRects.Add({ X - R.Half, X + R.Half, Y - R.Half, Y + R.Half, 1 });
			}
		}
		for (const ArcMap::FHouse& H : GMap.Houses)
		{
			if (!H.Front[0]) continue; // une cave ne se montre pas sur la carte
			const ArcMap::FPt C = ArcOuest::At(H, 0.f, H.Deep * 0.5f), I = ArcOuest::Into(H.Yaw);
			const bool bSide = FMath::Abs(I.Y) > FMath::Abs(I.X);
			const float X = 0.5f * (bSide ? H.Wide : H.Deep), Y = 0.5f * (bSide ? H.Deep : H.Wide);
			GRects.Add({ C.X - X, C.X + X, C.Y - Y, C.Y + Y, 5 });
		}
		for (const ArcMap::FWall& W : GMap.Inner)
		{
			if (W.House >= 0 || W.H > 45.f || !ArcOuest::Within(GMap, (W.A.X + W.B.X) * 0.5f, (W.A.Y + W.B.Y) * 0.5f)) continue; // seulement les rives
			const int32 K = FMath::Max(1, FMath::CeilToInt(FMath::Sqrt(FMath::Square(W.B.X - W.A.X) + FMath::Square(W.B.Y - W.A.Y)) / 150.f));
			for (int32 k = 0; k <= K; ++k)
			{
				const float T = float(k) / K, X = FMath::Lerp(W.A.X, W.B.X, T), Y = FMath::Lerp(W.A.Y, W.B.Y, T);
				GRects.Add({ X - 80.f, X + 80.f, Y - 80.f, Y + 80.f, 5 });
			}
		}
		return;
	}
	for (int32 i = 0; i < ArcMap::N; ++i) for (int32 j = 0; j < ArcMap::N; ++j)
	{
		// le sol par rangées de cases dont le centre est dans l'enceinte
		auto Floored = [i](int32 J) { return GMap.At((i + 0.5f) * ArcMap::Cell - ArcMap::Half, (J + 0.5f) * ArcMap::Cell - ArcMap::Half) != ArcMap::ECell::Vide; };
		if (!Floored(j)) continue;
		const int32 First = j;
		while (j + 1 < ArcMap::N && Floored(j + 1)) ++j;
		const float X0 = i * ArcMap::Cell - ArcMap::Half;
		GRects.Add({ X0, X0 + ArcMap::Cell, First * ArcMap::Cell - ArcMap::Half, (j + 1) * ArcMap::Cell - ArcMap::Half, 0 });
	}
	for (const ArcMap::FRect& R : GMap.Water) GRects.Add({ R.X0, R.X1, R.Y0, R.Y1, 1 });
	for (const ArcMap::FRect& R : GMap.Bridges) GRects.Add({ R.X0, R.X1, R.Y0, R.Y1, 4 });
	for (const ArcMap::FRamp& R : GMap.Ramps)
	{
		// trois traits par volée de marches
		for (int32 k = 0; k < 3; ++k) for (float S = -R.Side + 20.f; S < R.Side; S += 40.f)
		{
			const float T = R.Len * (k + 0.5f) / 3.f, X = R.Foot.X + R.Dir.X * T - R.Dir.Y * S, Y = R.Foot.Y + R.Dir.Y * T + R.Dir.X * S;
			GRects.Add({ X - 20.f, X + 20.f, Y - 20.f, Y + 20.f, 4 });
		}
	}
	for (const ArcMap::FWall& W : GMap.Inner)
	{
		// une cloison : une ligne de petits carrés sur la mini-carte
		const int32 K = FMath::Max(1, FMath::CeilToInt((FMath::Abs(W.B.X - W.A.X) + FMath::Abs(W.B.Y - W.A.Y)) / 70.f));
		for (int32 k = 0; k <= K; ++k)
		{
			const float T = float(k) / K, X = FMath::Lerp(W.A.X, W.B.X, T), Y = FMath::Lerp(W.A.Y, W.B.Y, T);
			GRects.Add({ X - W.T, X + W.T, Y - W.T, Y + W.T, 5 });
		}
	}
}

float AArcArena::MapExtent() { return IsTrain() ? ArcTrain::HalfLong + 100.f : IsOuest() ? ArcOuest::Extent : ArcMap::Half; }
UPrimitiveComponent* AArcArena::PostBarrier(const UWorld* W)
{
	for (TActorIterator<AArcArena> It(W); It; ++It) if (It->BarrierRound) return It->BarrierRound;
	return nullptr;
}
bool AArcArena::IsInside(const FVector& P) { return CurrentMap().Walkable(P.X, P.Y); }

FVector AArcArena::Safe(const FVector& P, float Radius)
{
	const ArcMap::FPt S = CurrentMap().Safe(Foot(P), Radius);
	return FVector(S.X, S.Y, FMath::Max(P.Z, double(S.Z))); // S.Z : 0 hors du train
}

ArcMap::FPt AArcArena::Foot(const FVector& P)
{
	return { float(P.X), float(P.Y), IsTrain() ? CurrentMap().FloorAt(float(P.X), float(P.Y), float(P.Z)) : 0.f };
}

void AArcArena::SetQuay(const UWorld* W, bool bOpen, float Y)
{
	using namespace ArcTrain;
	if (!IsTrain() || (GMap.bQuay == bOpen && (!bOpen || GMap.QuayY == Y))) return;
	GMap.bQuay = bOpen;
	GMap.QuayY = Y;
	for (TActorIterator<AArcArena> It(W); It; ++It)
	{
		for (UStaticMeshComponent* P : It->TrainSide)
		{
			const float At = float(P->GetRelativeLocation().Y);
			const bool bGap = bOpen && FMath::Abs(At - Y) + QuayPiece * 0.5f <= QuayHalf && FMath::Abs(At) + QuayPiece * 0.5f <= HalfLong + 1.f;
			P->SetCollisionEnabled(bGap ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
		}
		for (int32 i = 0; i < It->QuayParts.Num(); ++i)
		{
			UStaticMeshComponent* P = It->QuayParts[i];
			FVector At = P->GetRelativeLocation();
			At.Y = Y + (i == 2 ? -1.f : i == 3 ? 1.f : 0.f) * (QuayHalf + 42.f);
			P->SetRelativeLocation(At);
			P->SetCollisionEnabled(bOpen ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		}
	}
}
bool AArcArena::AtQuay() { return IsTrain() && GMap.bQuay; }

FVector AArcArena::Steer(const FVector& From, const FVector& To, float Radius)
{
	CurrentMap();
	const ArcMap::FPt S = GNav.Steer(Foot(From), Foot(To), Radius);
	return FVector(S.X, S.Y, From.Z);
}

const ArcMap::FMap& AArcArena::Plan() { return CurrentMap(); }

ArcMap::FNav& AArcArena::Nav()
{
	CurrentMap();
	return GNav;
}

int32 AArcArena::RoomOf(int32 Round) { return (FMath::Max(1, Round) - 1) % (ArcMap::Fights + 1); }
int32 AArcArena::RoomAt(const FVector& P) { return CurrentMap().RoomAt(P.X, P.Y); }
void AArcArena::LockRoom(int32 Room) { CurrentMap(); GMap.Only = Room; }
int32 AArcArena::LockedRoom() { return CurrentMap().Only; }
bool AArcArena::Holds(int32 Room, const FVector& P, float Radius) { return CurrentMap().Holds(Room, P.X, P.Y, Radius); }
float AArcArena::FloorHeight(const FVector& P) { return CurrentMap().FloorAt(P.X, P.Y, P.Z); }
TArray<FVector> AArcArena::MonsterSpawns(int32 Room) { return ToVectors(CurrentMap().Spawns, 0.f, Room); }
TArray<FVector> AArcArena::WaterSpawns(int32 Room) { return ToVectors(CurrentMap().WaterSpawns, ArcMap::WaterZ, Room); }
TArray<FVector> AArcArena::OilSpots() { return ToVectors(CurrentMap().Oil, 0.f); }
TArray<FVector> AArcArena::SkullPiles() { return ToVectors(CurrentMap().Piles, 0.f); }
const TArray<FArcMapRect>& AArcArena::MapRects() { CurrentMap(); return GRects; }
FVector AArcArena::PoolCenter() { return ToVector(CurrentMap().Pool, ArcMap::WaterZ); }
FVector AArcArena::LootCenter(int32 Room) { return ToVector(CurrentMap().Prize[FMath::Clamp(Room, 0, ArcMap::Rooms - 1)]); }
FVector AArcArena::BossSpot() { return ToVector(CurrentMap().Boss); }
namespace
{
	FTransform OnWall(const ArcMap::FCanvas& C) { return FTransform(FRotator(0.f, C.Yaw, 0.f), FVector(C.X, C.Y, C.Z)); }
}
bool AArcArena::IsTrain() { return CurrentMap().Kind == ArcMap::EKind::Train; }
bool AArcArena::IsVillage() { return CurrentMap().Kind == ArcMap::EKind::Village; }
bool AArcArena::IsOuest() { return CurrentMap().Kind == ArcMap::EKind::Ouest; }
int32 AArcArena::CellarAt(const FVector& P) { return IsOuest() ? GMap.CellarAt(float(P.X), float(P.Y)) : INDEX_NONE; }
FVector AArcArena::Surface(const FVector& P)
{
	if (CellarAt(P) < 0) return P;
	const ArcMap::FPt On = GMap.Surface(float(P.X), float(P.Y));
	return FVector(On.X, On.Y, P.Z);
}
void AArcArena::SetCellar(bool bIn)
{
	if (bCellar == bIn) return;
	bCellar = bIn;
	if (Moon && Sky && Fog && PP) ApplyLight();
}
bool AArcArena::IsEntremonde() { return CurrentMap().Kind == ArcMap::EKind::Entremonde; }
void AArcArena::Follow(const FVector& P)
{
	if (!IsOuest() || FMath::Max(FMath::Abs(float(P.X) - GMap.MidX), FMath::Abs(float(P.Y) - GMap.MidY)) < ArcOuest::NavStep) return;
	GMap.MidX = FMath::RoundToFloat(float(P.X) / ArcMap::Cell) * ArcMap::Cell;
	GMap.MidY = FMath::RoundToFloat(float(P.Y) / ArcMap::Cell) * ArcMap::Cell;
	GNav.Build(GMap);
}
void AArcArena::OpenPassage(const UWorld* W, int32 Index, bool bOpen)
{
	if (!IsOuest() || Index < 0 || Index >= int32(GMap.Passages.size())) return;
	if (GMap.Passages[Index].bOpen != bOpen)
	{
		GMap.Passages[Index].bOpen = bOpen;
		GNav.Build(GMap);
	}
	if (W) for (TActorIterator<AArcArena> It(W); It; ++It)
	{
		for (int32 i = 0; i < It->PassageWalls.Num(); ++i) if (It->PassageOf[i] == Index && It->PassageWalls[i]) It->PassageWalls[i]->SetCollisionEnabled(bOpen ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	}
}
int32 AArcArena::PassageAt(const FVector& P)
{
	int32 Best = INDEX_NONE;
	float Near = 300.f;
	if (IsOuest()) for (int32 i = 0; i < int32(GMap.Passages.size()); ++i)
	{
		const ArcMap::FPassage& K = GMap.Passages[i];
		const float D = ArcOuest::SegDist({ float(P.X), float(P.Y) }, K.A, K.B);
		if (D < Near) { Near = D; Best = i; }
	}
	return Best;
}
bool AArcArena::IsBrawl() { return IsVillage() && LockedRoom() == ArcVillage::Saloon; }
FTransform AArcArena::VaultSpot() { return FTransform(FRotator(0.f, 152.f, 0.f), FVector(ArcTrain::VaultX, ArcTrain::VaultY, 0.f)); }
FTransform AArcArena::BalconySpot() { return OnWall(CurrentMap().Balcony); }
FTransform AArcArena::CanvasSpot(int32 I) { return OnWall(CurrentMap().Canvas[FMath::Clamp(I, 0, 3)]); }
FVector AArcArena::GateSpot(int32 Gate)
{
	if (IsVillage() && LockedRoom() > 0) return ToVector(ArcVillage::Threshold(CurrentMap(), LockedRoom())); // dedans : la porte par où l'on ressort
	return ToVector(CurrentMap().Gates[FMath::Clamp(Gate, 0, ArcMap::Rooms - 2)].Front);
}
FVector AArcArena::GateSide(int32 Gate) { return FRotator(0.f, CurrentMap().Gates[FMath::Clamp(Gate, 0, ArcMap::Rooms - 2)].Yaw, 0.f).Vector(); }
bool AArcArena::AtGate(int32 Gate, const FVector& P) { return RoomAt(P) == Gate && FVector::Dist2D(P, GateSpot(Gate)) < ArcMap::GateR; }
FVector AArcArena::TreasureSpot(int32) { return ToVector(CurrentMap().Chest); }
FVector AArcArena::StairsSpot(int32) { return ToVector(CurrentMap().Exit); }
bool AArcArena::AtExit(const FVector& P) { return CurrentMap().AtExit(P.X, P.Y); }

FVector AArcArena::HeroSpawn(int32 Index, int32 Room)
{
	return ToVector(CurrentMap().Enter[FMath::Clamp(Room, 0, ArcMap::Rooms - 1)], 150.f) + FVector(Index / 2 ? 100.f : -100.f, Index % 2 ? 100.f : -100.f, 0.f);
}

// ------------------------------------------------------------------------------------------------
// Ambiances
// ------------------------------------------------------------------------------------------------

FArcFloorTheme AArcArena::Theme(int32 InFloor)
{
	FArcFloorTheme R;
	R.Kind = int32(ArcMap::KindOf(InFloor));
	if (R.Kind == 5)
	{
		// L'attaque du train : fin de journée dans le désert, soleil bas et chaud, ombres violettes
		R.Name = TEXT("L'Attaque du train");
		R.Stone = FLinearColor(0.3f, 0.2f, 0.12f); R.Wall = FLinearColor(0.12f, 0.07f, 0.05f);
		R.Moss = FLinearColor(0.3f, 0.2f, 0.12f); R.Wood = FLinearColor(0.32f, 0.2f, 0.1f);
		R.Bone = FLinearColor(0.85f, 0.75f, 0.6f);
		R.Flame = FLinearColor(1.f, 0.6f, 0.25f); R.Moon = FLinearColor(1.f, 0.69f, 0.38f); R.Sky = FLinearColor(0.64f, 0.54f, 1.f);
		R.Fog = FLinearColor(0.46f, 0.2f, 0.24f);
		R.FogDensity = 0.022f; R.MoonIntensity = 7.2f;
		return R;
	}
	if (R.Kind == 6)
	{
		// Le village, juste avant : le même soir, un peu plus clair et plus doré
		R.Name = UTF8_TO_TCHAR(ArcVillage::TownName);
		R.Stone = FLinearColor(0.34f, 0.23f, 0.14f); R.Wall = FLinearColor(0.12f, 0.07f, 0.05f);
		R.Moss = FLinearColor(0.3f, 0.2f, 0.12f); R.Wood = FLinearColor(0.32f, 0.2f, 0.1f);
		R.Bone = FLinearColor(0.85f, 0.75f, 0.6f);
		R.Flame = FLinearColor(1.f, 0.62f, 0.28f); R.Moon = FLinearColor(1.f, 0.78f, 0.5f); R.Sky = FLinearColor(0.66f, 0.55f, 0.82f);
		R.Fog = FLinearColor(0.46f, 0.25f, 0.2f);
		R.FogDensity = 0.008f; R.MoonIntensity = 5.5f;
		return R;
	}
	if (R.Kind == 7)
	{
		// La grande carte : pour l'instant, la lumière du village
		R = Theme(ArcMap::VillageFloor);
		R.Kind = 7;
		R.Name = TEXT("L'Ouest");
		return R;
	}
	if (R.Kind == 8)
	{
		// L'entremonde : plein jour sans soleil, tout est clair et rose, les couleurs viennent des vagues
		R.Name = TEXT("L'Entremonde");
		R.Stone = FLinearColor(0.35f, 0.29f, 0.66f); R.Wall = FLinearColor(0.2f, 0.13f, 0.4f);
		R.Moss = R.Stone; R.Wood = R.Stone; R.Bone = FLinearColor(0.9f, 0.8f, 0.65f);
		R.Flame = FLinearColor(1.f, 0.55f, 0.75f); R.Moon = FLinearColor(1.f, 0.93f, 0.84f); R.Sky = FLinearColor(1.f, 0.84f, 0.86f);
		R.Fog = FLinearColor(0.85f, 0.55f, 0.55f);
		R.FogDensity = 0.002f; R.MoonIntensity = 5.5f;
		return R;
	}
	switch (R.Kind)
	{
	case 1: // Crypte gelée : pierre pâle, givre, feux chauds sur la pierre froide
		R.Name = TEXT("La Crypte gelée");
		R.Stone = FLinearColor(0.32f, 0.36f, 0.42f); R.Wall = FLinearColor(0.12f, 0.14f, 0.2f);
		R.Moss = FLinearColor(0.7f, 0.76f, 0.82f); R.Wood = FLinearColor(0.25f, 0.22f, 0.22f);
		R.Bone = FLinearColor(0.85f, 0.88f, 0.9f);
		break;
	case 2: // Forge noyée : roche brûlée, braises, brume rouge
		R.Name = TEXT("La Forge noyée");
		R.Stone = FLinearColor(0.16f, 0.11f, 0.09f); R.Wall = FLinearColor(0.08f, 0.05f, 0.04f);
		R.Moss = FLinearColor(0.18f, 0.16f, 0.15f); R.Wood = FLinearColor(0.2f, 0.12f, 0.07f);
		R.Bone = FLinearColor(0.7f, 0.6f, 0.48f);
		break;
	case 3: // Galerie des portraits : tapis, bougies, lune par les grillages
		R.Name = TEXT("La Galerie des portraits");
		R.Stone = FLinearColor(0.2f, 0.17f, 0.18f); R.Wall = FLinearColor(0.12f, 0.09f, 0.11f);
		R.Moss = FLinearColor(0.2f, 0.18f, 0.2f); R.Wood = FLinearColor(0.3f, 0.18f, 0.1f);
		R.Bone = FLinearColor(0.82f, 0.75f, 0.62f);
		break;
	case 4: // Sommet : à ciel ouvert, pleine lune
		R.Name = TEXT("Le Sommet de la tour");
		R.Stone = FLinearColor(0.18f, 0.19f, 0.23f); R.Wall = FLinearColor(0.1f, 0.1f, 0.13f);
		R.Moss = FLinearColor(0.15f, 0.18f, 0.18f); R.Wood = FLinearColor(0.32f, 0.2f, 0.1f);
		R.Bone = FLinearColor(0.85f, 0.8f, 0.7f);
		break;
	default: // Égouts engloutis
		R.Name = TEXT("Les Égouts engloutis");
		R.Stone = FLinearColor(0.15f, 0.15f, 0.16f); R.Wall = FLinearColor(0.09f, 0.085f, 0.09f);
		R.Moss = FLinearColor(0.11f, 0.16f, 0.07f); R.Wood = FLinearColor(0.32f, 0.2f, 0.1f);
		R.Bone = FLinearColor(0.78f, 0.72f, 0.6f);
		break;
	}
	// la lumière de chaque étage est dans ArcJeuCore.h : Benjamin peut la changer dans Unreal
	const ArcLumiere::FEtage& E = ArcLumiere::Etages[R.Kind];
	auto Color = [](const float (&C)[3]) { return FLinearColor(C[0], C[1], C[2]); };
	R.Fog = Color(E.FogColor); R.Flame = Color(E.Flame); R.Moon = Color(E.MoonColor); R.Sky = Color(E.SkyColor);
	R.FogDensity = E.FogDensity; R.MoonIntensity = E.MoonForce;
	return R;
}

FString AArcArena::FloorName(int32 InFloor)
{
	const FString Base = Theme(InFloor).Name;
	return InFloor > ArcMap::Floors && InFloor < ArcMap::TrainFloor ? FString::Printf(TEXT("%s, tour %d"), *Base, (InFloor - 1) / ArcMap::Floors + 1) : Base;
}
