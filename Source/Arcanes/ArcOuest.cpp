#include "ArcOuest.h"
#include "Arcanes.h"
#include "ArcArena.h"
#include "ArcCasse.h"
#include "ArcDeck.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMapCore.h"
#include "ArcModel.h"
#include "ArcMonster.h"
#include "ArcOuestCore.h"
#include "ArcParole.h"
#include "ArcSoloCore.h"
#include "ArcTypes.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
	constexpr double OuestJump = 700.0;    // cm en une image
	constexpr double OuestBudget = 0.0015; // secondes par image pour construire : au-delà, la suite à l'image d'après

	/** Rien ne voit l'ombre du sol : la dessiner doublait son coût (voir AArcArena::Decor). */
	bool CastsShadow(const FString& Model) { return Model != TEXT("western_trottoir") && Model != TEXT("western_parquet") && Model != TEXT("western_herbe") && Model != TEXT("desert_rocher_1") && Model != TEXT("western_potager") && !Model.StartsWith(TEXT("western_tapis_")); }

	constexpr float OuestFlat = 0.035f;       // hauteur d'un bâtiment aplati, en part de la sienne
	constexpr float OuestFlatTime = 0.22f;   // le temps de s'aplatir ou de se relever
	constexpr float OuestFlatHold = 0.35f;
	constexpr float OuestVeilEvery = 0.1f;   // secondes : ce qui est dans un bâtiment se cache ou se montre
	constexpr float OuestHole = 245.f;       // rayon du rond autour du héros caché ; Benjamin le voulait 40 % plus grand que 175
	constexpr float OuestFoeHole = 170.f;    // et autour d'un ennemi
	const FName OuestHoleNames[4] = { TEXT("Rond0"), TEXT("Rond1"), TEXT("Rond2"), TEXT("Rond3") };
	constexpr float OuestTorso = 110.f;      // du héros : c'est ce qu'on ne doit jamais perdre de vue
	constexpr float OuestFrontsAt = 7200.f;  // de la caméra : plus loin, un bâtiment n'est plus dessiné

	/** Les modèles regardent vers +Y. */
	FTransform OuestSpot(const ArcMap::FItem& I) { return FTransform(FRotator(0.f, I.Yaw - 90.f, 0.f), FVector(I.X, I.Y, I.Z), FVector(I.SX, I.SY, I.SZ)); }
}

UArcOuest::UArcOuest()
{
	PrimaryComponentTick.bCanEverTick = true;
}

UArcOuest* UArcOuest::Build(AActor* Arena)
{
	if (!Arena || Arena->GetNetMode() == NM_DedicatedServer) return nullptr;
	UArcOuest* O = NewObject<UArcOuest>(Arena);
	O->SetupAttachment(Arena->GetRootComponent());
	O->RegisterComponent();
	O->Paint = UMaterialInstanceDynamic::Create(UArcModel::Clay(), O);
	Arc::SetColor(O->Paint, FLinearColor::White, 0.f);
	if (UMaterialInterface* Cut = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Arc/BD/M_ArgileFenetre.M_ArgileFenetre"), nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		O->Window = UMaterialInstanceDynamic::Create(Cut, O);
		Arc::SetColor(O->Window, FLinearColor::White, 0.f);
	}
	else UE_LOG(LogArcanes, Warning, TEXT("Ouest : M_ArgileFenetre absente (Art/importer_bd.py), les batiments s'aplatissent"));
	const int32 Num = int32(AArcArena::Plan().Quarters.size());
	O->Views.SetNum(Num);
	O->Looks.SetNum(Num);
	O->BuildLand();
	O->BuildRivers();
	O->BuildFronts();
	O->BuildCellars();
	return O;
}

void UArcOuest::BuildLand()
{
	const ArcMap::FMap& M = AArcArena::Plan();
	const int32 N = M.ReliefN, Side = FMath::RoundToInt32(ArcOuest::Chunk / M.ReliefStep);
	if (N < 2) return;
	// les couleurs du sable, de la rue tassée et du fond des creux ; l'alpha allume la matière (UArcModel::Clay), il reste à 0
	const FLinearColor Sand = FLinearColor::FromSRGBColor(FColor(0x94, 0x60, 0x3f)), Road = FLinearColor::FromSRGBColor(FColor(0xc2, 0x8c, 0x60)), Deep = FLinearColor::FromSRGBColor(FColor(0x6e, 0x43, 0x2f));
	const auto High = [&M, N](int32 I, int32 J) { return M.Relief[size_t(FMath::Clamp(I, 0, N - 1)) * N + FMath::Clamp(J, 0, N - 1)]; };
	for (int32 A = 0; A + 1 < N; A += Side) for (int32 B = 0; B + 1 < N; B += Side)
	{
		const int32 Ni = FMath::Min(Side, N - 1 - A), Nj = FMath::Min(Side, N - 1 - B);
		// loin de tout quartier, il n'y a que le désert du lointain
		if (ArcOuest::Out(M, M.ReliefFrom + (A + Ni * 0.5f) * M.ReliefStep, M.ReliefFrom + (B + Nj * 0.5f) * M.ReliefStep) > ArcOuest::Margin + ArcOuest::Chunk * 0.7f) continue;
		TArray<FVector> Points, Normals;
		TArray<FVector2D> UVs;
		TArray<FLinearColor> Colors;
		TArray<FProcMeshTangent> Tangents;
		TArray<int32> Faces;
		const FVector Corner(M.ReliefFrom + A * M.ReliefStep, M.ReliefFrom + B * M.ReliefStep, 0.f);
		for (int32 i = 0; i <= Ni; ++i) for (int32 j = 0; j <= Nj; ++j)
		{
			const int32 I = A + i, J = B + j;
			const float H = High(I, J);
			Points.Add(FVector(i * M.ReliefStep, j * M.ReliefStep, H));
			Normals.Add(FVector(High(I - 1, J) - High(I + 1, J), High(I, J - 1) - High(I, J + 1), 2.f * M.ReliefStep).GetSafeNormal());
			UVs.Add(FVector2D(I, J));
			FLinearColor C = FMath::Lerp(FMath::Lerp(Sand, Road, M.Trodden[size_t(I) * N + J] / 255.f), Deep, FMath::Clamp((100.f - H) / 140.f, 0.f, 1.f));
			C.A = 0.f;
			Colors.Add(C);
			Tangents.Add(FProcMeshTangent(1.f, 0.f, 0.f));
		}
		// les deux mêmes triangles par case que FMap::ReliefAt : ce qui est calculé est exactement ce qu'on foule
		for (int32 i = 0; i < Ni; ++i) for (int32 j = 0; j < Nj; ++j)
		{
			const int32 P00 = i * (Nj + 1) + j, P01 = P00 + 1, P10 = P00 + Nj + 1, P11 = P10 + 1;
			Faces.Append({ P00, P01, P11, P00, P11, P10 });
		}
		UProceduralMeshComponent* Land = NewObject<UProceduralMeshComponent>(GetOwner());
		Land->SetupAttachment(this);
		Land->SetMobility(EComponentMobility::Movable);
		Land->bUseAsyncCooking = false; // le héros est posé dessus tout de suite après
		Land->bUseComplexAsSimpleCollision = true;
		Land->SetCollisionProfileName(TEXT("BlockAll"));
		Land->SetCollisionObjectType(ECC_WorldStatic);
		Land->SetCanEverAffectNavigation(false);
		Land->SetCastShadow(false);
		Land->SetRelativeLocation(Corner);
		Land->RegisterComponent();
		Land->CreateMeshSection_LinearColor(0, Points, Faces, Normals, UVs, Colors, Tangents, true, false);
		Land->SetMaterial(0, Paint);
		Lands.Add(Land);
	}
	UE_LOG(LogArcanes, Display, TEXT("Ouest : relief pose, %d morceaux"), Lands.Num());
}

void UArcOuest::BuildRivers()
{
	// les mêmes carreaux d'eau d'un mètre que les canaux de la tour (ArcWater.cpp) ; ce qui dépasse passe sous la berge
	const ArcMap::FMap& M = AArcArena::Plan();
	UMaterialInterface* Mat = UArcModel::Clay();
	if (!Mat || !UArcModel::Mesh(TEXT("eau"), TEXT("eau_11"))) { UE_LOG(LogArcanes, Warning, TEXT("Ouest : modele eau absent, la riviere est a sec")); return; }
	UMaterialInstanceDynamic* Tint = UMaterialInstanceDynamic::Create(Mat, this);
	Arc::SetColor(Tint, FLinearColor::White, 0.f);
	for (const ArcMap::FRiver& R : M.Rivers)
	{
		const auto Layer = [&](UStaticMesh* Mesh)
		{
			UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(GetOwner());
			I->SetStaticMesh(Mesh);
			I->SetupAttachment(this);
			I->SetMobility(EComponentMobility::Movable);
			I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			I->SetCanEverAffectNavigation(false);
			I->SetCastShadow(false);
			I->SetMaterial(0, Tint);
			I->RegisterComponent();
			Rivers.Add(I);
			return I;
		};
		UInstancedStaticMeshComponent* Tiles[2][2];
		for (int32 i = 0; i < 2; ++i) for (int32 j = 0; j < 2; ++j) Tiles[i][j] = Layer(UArcModel::Mesh(TEXT("eau"), *FString::Printf(TEXT("eau_%d%d"), i, j)));
		UStaticMesh* Curl = UArcModel::Mesh(TEXT("ecume"), TEXT("corps"));
		UInstancedStaticMeshComponent* Foam = Curl ? Layer(Curl) : nullptr;
		FBox2D Box(ForceInit);
		for (const ArcMap::FPt& P : R.Line) Box += FVector2D(P.X, P.Y);
		int32 Num = 0;
		for (int32 x = FMath::FloorToInt32((Box.Min.X - R.Half) / 100.f); x * 100.f < Box.Max.X + R.Half; ++x) for (int32 y = FMath::FloorToInt32((Box.Min.Y - R.Half) / 100.f); y * 100.f < Box.Max.Y + R.Half; ++y)
		{
			const ArcMap::FPt P{ x * 100.f + 50.f, y * 100.f + 50.f };
			float Gap = 1e9f;
			for (size_t k = 1; k < R.Line.size(); ++k) Gap = FMath::Min(Gap, ArcOuest::SegDist(P, R.Line[k - 1], R.Line[k]) - R.Half);
			if (Gap > 95.f || M.ReliefAt(P.X, P.Y) > R.Z + 25.f) continue;
			const FVector At(P.X, P.Y, R.Z);
			Tiles[x & 1][y & 1]->AddInstance(FTransform(At));
			++Num;
			const uint32 Dice = (uint32(x) * 73856093u ^ uint32(y) * 19349663u) >> 4;
			if (Foam && Gap < -20.f && Dice % 3 == 0) Foam->AddInstance(FTransform(FRotator(0, (Dice % 5) * 9.f - 18.f, 0), At, FVector(0.75f + 0.1f * (Dice % 4))));
		}
		UE_LOG(LogArcanes, Display, TEXT("Ouest : riviere posee, %d carreaux"), Num);
	}
}

void UArcOuest::BuildFronts()
{
	const ArcMap::FMap& M = AArcArena::Plan();
	Homes.SetNum(int32(M.Houses.size()));
	Rooms.SetNum(Homes.Num());
	for (const ArcMap::FHouse& H : M.Houses)
	{
		UStaticMesh* Mesh = H.Front[0] ? UArcModel::Mesh(ANSI_TO_TCHAR(H.Front), TEXT("corps")) : nullptr; // une cave n'a pas de façade
		if (!Mesh && H.Front[0]) UE_LOG(LogArcanes, Warning, TEXT("Ouest : modele absent, %s"), ANSI_TO_TCHAR(H.Front));
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(GetOwner());
		C->SetStaticMesh(Mesh);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetCullDistance(OuestFrontsAt);
		UArcDeck::Simplify(C);
		C->SetupAttachment(this);
		C->SetRelativeTransform(FTransform(FRotator(0.f, H.Yaw - 90.f, 0.f), FVector(H.Door.X, H.Door.Y, H.Z), FVector(H.SX, H.SY, H.SZ)));
		if (Mesh) C->SetMaterial(0, Paint);
		C->RegisterComponent();
		Fronts.Add(C);
	}
}

void UArcOuest::SetFront(int32 House, const TCHAR* Model)
{
	UStaticMesh* Mesh = Fronts.IsValidIndex(House) && Fronts[House] ? UArcModel::Mesh(Model, TEXT("corps")) : nullptr;
	if (!Mesh || Fronts[House]->GetStaticMesh() == Mesh) return;
	UMaterialInterface* Now = Fronts[House]->GetMaterial(0); // la peinture commune, ou la matière percée
	Fronts[House]->SetStaticMesh(Mesh);
	Fronts[House]->SetMaterial(0, Now ? Now : Paint.Get());
}

void UArcOuest::BuildCellars()
{
	const ArcMap::FMap& M = AArcArena::Plan();
	UMaterialInstanceDynamic* Black = UMaterialInstanceDynamic::Create(UArcModel::Clay(), this);
	Arc::SetColor(Black, FLinearColor(0.004f, 0.003f, 0.004f), 0.f);
	Depths.SetNum(int32(M.Cellars.size()));
	for (int32 k = 0; k < Depths.Num(); ++k)
	{
		const ArcMap::FHouse& H = M.Houses[M.Cellars[k].House];
		const ArcMap::FPt Mid = ArcOuest::At(H, 0.f, H.Deep * 0.5f);
		// un sol étroit qui porte le héros (il n'y a pas de terrain dans ces coins de la carte), et du noir aussi loin que voit la caméra
		for (const bool bSolid : { true, false })
		{
			UStaticMeshComponent* Floor = NewObject<UStaticMeshComponent>(GetOwner());
			Floor->SetStaticMesh(Arc::Shape(TEXT("Cube")));
			Floor->SetMobility(EComponentMobility::Movable);
			if (bSolid)
			{
				Floor->SetCollisionProfileName(TEXT("BlockAll"));
				Floor->SetCollisionObjectType(ECC_WorldStatic);
			}
			else Floor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Floor->SetCanEverAffectNavigation(false);
			Floor->SetCastShadow(false);
			Floor->SetupAttachment(this);
			Floor->SetRelativeLocation(FVector(Mid.X, Mid.Y, H.Z - 50.f - (bSolid ? 0.f : 2.f)));
			Floor->SetRelativeScale3D(bSolid ? FVector(26.f, 26.f, 1.f) : FVector(140.f, 140.f, 1.f));
			Floor->SetMaterial(0, Black);
			Floor->SetVisibility(false);
			Floor->RegisterComponent();
			Depths[k].Parts.Add(Floor);
		}
		// sans ombres, donc presque gratuites : elles restent même en éclairage allégé, la cave serait noire
		for (const FVector2D& P : { FVector2D(-0.27, 0.6), FVector2D(0.27, 0.45) })
		{
			const ArcMap::FPt At = ArcOuest::At(H, float(P.X) * H.Wide, float(P.Y) * H.Deep);
			UPointLightComponent* L = NewObject<UPointLightComponent>(GetOwner());
			L->SetupAttachment(this);
			L->SetMobility(EComponentMobility::Movable);
			L->SetRelativeLocation(FVector(At.X, At.Y, H.Z + 300.f));
			L->SetIntensityUnits(ELightUnits::Candelas);
			L->SetIntensity(34.f);
			L->SetAttenuationRadius(1100.f);
			L->SetLightColor(FLinearColor(1.f, 0.62f, 0.3f));
			L->SetCastShadows(false);
			L->SetSpecularScale(0.4f);
			L->SetVisibility(false);
			L->RegisterComponent();
			Depths[k].Parts.Add(L);
		}
	}
}

void UArcOuest::Descend(int32 Cellar)
{
	if (Cellar == Below) return;
	Below = Cellar;
	for (int32 k = 0; k < Depths.Num(); ++k) for (const TObjectPtr<USceneComponent>& C : Depths[k].Parts) if (C) C->SetVisibility(k == Below);
	for (const TObjectPtr<UProceduralMeshComponent>& C : Lands) if (C) C->SetVisibility(Below == INDEX_NONE); // on marche encore dessus, on ne le voit plus
	for (const TObjectPtr<UInstancedStaticMeshComponent>& C : Rivers) if (C) C->SetVisibility(Below == INDEX_NONE);
	if (AArcArena* Arena = Cast<AArcArena>(GetOwner())) Arena->SetCellar(Below != INDEX_NONE);
}

UArcOuest* UArcOuest::Get(const UWorld* W)
{
	if (W && AArcArena::IsOuest()) for (TActorIterator<AArcArena> It(W); It; ++It) if (UArcOuest* O = It->FindComponentByClass<UArcOuest>()) return O;
	return nullptr;
}

void UArcOuest::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		if (const APawn* P = PC && PC->IsLocalController() ? PC->GetPawn() : nullptr)
		{
			Stream(P->GetActorLocation(), false);
			MoveHouses(P->GetActorLocation(), DeltaTime, false);
			return;
		}
	}
}

void UArcOuest::Stream(const FVector& Hero, bool bNow)
{
	const ArcMap::FMap& M = AArcArena::Plan();
	const FVector At = AArcArena::Surface(Hero); // dans une cave, la ville du dessus reste en place
	if (!AArcArena::IsOuest() || Views.Num() != int32(M.Quarters.size())) return; // la carte vient de changer : cette arène va disparaître
	const bool bJump = FVector::Dist2D(At, LastAt) > OuestJump; // téléporté : l'image attend, et c'est normal
	LastAt = At;
	const double Until = FPlatformTime::Seconds() + OuestBudget;
	// le plus proche d'abord : c'est lui qui sera à l'image
	TArray<int32, TInlineAllocator<16>> Order;
	for (int32 k = 0; k < Views.Num(); ++k) Order.Add(k);
	Order.Sort([&M, &At](int32 A, int32 B) { return ArcOuest::Gap(M.Quarters[A], float(At.X), float(At.Y)) < ArcOuest::Gap(M.Quarters[B], float(At.X), float(At.Y)); });
	bool bSpent = false;
	for (const int32 k : Order)
	{
		FView& V = Views[k];
		const float Gap = ArcOuest::Gap(M.Quarters[k], float(At.X), float(At.Y));
		if (Gap > ArcOuest::LeaveAt)
		{
			if (V.bAsked) Drop(k);
			continue;
		}
		if (V.bDone || (!V.bAsked && Gap > ArcOuest::AskAt)) continue;
		if (!V.bAsked) Ask(k);
		// assez près pour être à l'image, et pas encore fini : l'image attend, plutôt qu'un trou
		const bool bLate = !bNow && Gap < ArcOuest::MustAt;
		const bool bFinish = bNow || bLate;
		if (bLate && !bJump) UE_LOG(LogArcanes, Warning, TEXT("Ouest : %s n'etait pas pret a temps, l'image a attendu"), ANSI_TO_TCHAR(M.Quarters[k].Id));
		if (bSpent && !bFinish) continue;
		bool bReady = true;
		for (const TSharedPtr<FStreamableHandle>& H : V.Wait)
		{
			if (!H.IsValid() || H->HasLoadCompleted()) continue;
			if (bFinish) H->WaitUntilComplete();
			else { bReady = false; break; }
		}
		if (!bReady) continue;
		while (V.Next <= V.Lots.Num())
		{
			AddNext(k);
			if (!bFinish && FPlatformTime::Seconds() > Until) break;
		}
		if (V.Next <= V.Lots.Num()) { bSpent = true; continue; }
		V.bDone = true;
		UE_LOG(LogArcanes, Display, TEXT("Ouest : %s est la, %d lots"), ANSI_TO_TCHAR(M.Quarters[k].Id), V.Lots.Num());
	}
}

void UArcOuest::MoveHouses(const FVector& At, float DeltaSeconds, bool bNow)
{
	const ArcMap::FMap& M = AArcArena::Plan();
	if (!AArcArena::IsOuest() || Homes.Num() != int32(M.Houses.size())) return;
	const float X = float(At.X), Y = float(At.Y);
	const ArcMap::FPt On = M.Surface(X, Y);
	Descend(M.CellarAt(X, Y));

	// ----- Qui ne doit pas être caché : le héros, et ceux qui l'attaquent -----
	TArray<ArcMap::FSpot> Seen;
	TArray<AActor*> Who;
	for (FHole& O : Holes) O.bWanted = false;
	Seen.Add({ X, Y, AArcArena::FloorHeight(At) + OuestTorso });
	Who.Add(nullptr);
	Holes[0].At = FVector(X, Y, Seen[0].Z);
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (G && G->Phase == EArcPhase::Fight) for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It)
	{
		const FVector P = It->GetActorLocation();
		if (!It->IsDead() && !It->IsServant() && It->Pack.T.Mood == ArcPack::EMood::Chasse && FVector::Dist2D(P, At) < ArcSolo::FoeNear)
		{
			Seen.Add({ float(P.X), float(P.Y), AArcArena::FloorHeight(P) + OuestTorso });
			Who.Add(*It);
		}
	}
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const FVector Look = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : At + FVector(-1450.f, 0.f, 800.f);
	const ArcMap::FSpot Eye{ float(Look.X), float(Look.Y), float(Look.Z) };

	for (int32 k = 0; k < Homes.Num(); ++k)
	{
		const ArcMap::FHouse& H = M.Houses[k];
		FHome& Home = Homes[k];
		// une cave se prépare dès qu'on est dans le bâtiment du dessus, ou tout près
		const bool bCave = !H.Front[0];
		int32 Top = k;
		if (bCave) for (const ArcMap::FCellar& C : M.Cellars) if (C.House == k) Top = C.Top;
		const float Gap = ArcOuest::Gap(M.Houses[Top], On.X, On.Y), Soon = bCave ? 500.f : ArcOuest::InsideAt;
		if (Gap > ArcOuest::DropAt && !Home.In.bAsked && Home.Flat <= 0.f && !Home.bInside) continue;

		// ----- Dedans ou dehors -----
		const bool bInside = ArcOuest::Inside(M, H, X, Y, Home.bInside);
		if (Gap < Soon || bInside) { if (!Home.In.bDone) Furnish(k, bInside || bNow); }
		else if (Gap > Soon + 600.f && Home.In.bAsked) Empty(k);
		if (bInside != Home.bInside)
		{
			Home.bInside = bInside;
			VeilWait = 0.f;
			Fronts[k]->SetVisibility(!bInside);
			for (const TObjectPtr<USceneComponent>& C : Rooms[k].Parts) if (C) C->SetVisibility(bInside);
		}

		// ----- Aplati s'il cache quelqu'un. Ceux qui sont dedans ne comptent pas : on ne les voit qu'en entrant -----
		bool bCovers = false;
		if (!bInside && ArcOuest::Gap(H, X, Y) < ArcSolo::FoeNear * 2.f) for (int32 i = 0; i < Seen.Num() && (Window || !bCovers); ++i)
		{
			const bool bThis = (i == 0 || ArcOuest::Gap(H, Seen[i].X, Seen[i].Y) > 0.f) && ArcOuest::Covers(H, Seen[i], Eye, H.High, Home.Goal > 0.f ? 90.f : 60.f);
			bCovers |= bThis;
			if (!bThis || !Window) continue;
			// son rond : la place 0 est au héros, un ennemi garde la sienne tant qu'il est caché
			int32 Slot = i == 0 ? 0 : INDEX_NONE;
			for (int32 o = 1; o < 4 && Slot == INDEX_NONE; ++o) if (Holes[o].Who == Who[i]) Slot = o;
			for (int32 o = 1; o < 4 && Slot == INDEX_NONE; ++o) if (!Holes[o].bWanted && Holes[o].Open <= 0.f) Slot = o;
			if (Slot == INDEX_NONE) continue;
			Holes[Slot].Who = Who[i];
			Holes[Slot].At = FVector(Seen[i].X, Seen[i].Y, Seen[i].Z);
			Holes[Slot].bWanted = true;
		}
		Home.Hold = bCovers ? OuestFlatHold : Home.Hold - DeltaSeconds;
		const float Goal = Home.Hold > 0.f ? 1.f : 0.f;
		if (Goal != Home.Goal && !Window)
		{
			// celui qui vit là ne dépasse pas du toit posé par terre
			for (TActorIterator<AArcHabitant> It(GetWorld()); It; ++It) if (ArcOuest::Gap(H, float(It->GetActorLocation().X), float(It->GetActorLocation().Y)) <= 0.f) It->SetActorHiddenInGame(Goal > 0.f);
		}
		if (Goal != Home.Goal) VeilWait = 0.f;
		Home.Goal = Goal;
		if (Home.Flat == Home.Goal) continue;
		Home.Flat = bNow ? Home.Goal : FMath::FInterpConstantTo(Home.Flat, Home.Goal, DeltaSeconds, 1.f / OuestFlatTime);
		if (Window)
		{
			// la matière découpée seulement le temps qu'il cache quelqu'un, et que le rond se referme
			UMaterialInterface* Want = Home.Flat > 0.f ? Window.Get() : Paint.Get();
			if (Fronts[k]->GetMaterial(0) != Want) Fronts[k]->SetMaterial(0, Want);
			continue;
		}
		Fronts[k]->SetRelativeScale3D(FVector(H.SX, H.SY, H.SZ * FMath::Lerp(1.f, OuestFlat, FMath::SmoothStep(0.f, 1.f, Home.Flat))));
	}
	Pierce(DeltaSeconds, bNow);
	VeilWait -= DeltaSeconds;
	if (bNow || VeilWait <= 0.f) { VeilWait = OuestVeilEvery; Veil(); }
}

void UArcOuest::Pierce(float DeltaSeconds, bool bNow)
{
	if (!Window) return;
	for (int32 o = 0; o < 4; ++o)
	{
		FHole& O = Holes[o];
		const float Goal = O.bWanted ? 1.f : 0.f;
		if (O.Open <= 0.f && Goal <= 0.f) continue;
		// un ennemi qui sort de derrière garde son rond autour de lui pendant qu'il se referme
		if (const AActor* A = o > 0 ? O.Who.Get() : nullptr) O.At = FVector(A->GetActorLocation().X, A->GetActorLocation().Y, AArcArena::FloorHeight(A->GetActorLocation()) + OuestTorso);
		O.Open = bNow ? Goal : FMath::FInterpConstantTo(O.Open, Goal, DeltaSeconds, 1.f / (OuestFlatTime * 0.9f));
		const float Wide = (o == 0 ? OuestHole : OuestFoeHole) * FMath::SmoothStep(0.f, 1.f, O.Open);
		Window->SetVectorParameterValue(OuestHoleNames[o], FLinearColor(float(O.At.X), float(O.At.Y), float(O.At.Z), Wide));
	}
}

void UArcOuest::Veil()
{
	const ArcMap::FMap& M = AArcArena::Plan();
	const auto HouseAt = [&M](const FVector& P, float Near)
	{
		for (int32 k = 0; k < int32(M.Houses.size()); ++k) if (ArcOuest::Gap(M.Houses[k], float(P.X), float(P.Y)) <= Near) return k;
		return int32(INDEX_NONE);
	};
	const auto Show = [](AActor* A, bool bShown) { if (A->IsHidden() == bShown) A->SetActorHiddenInGame(!bShown); };
	// un bandit qui attaque se voit toujours, même s'il est encore à l'intérieur
	for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It)
	{
		const int32 k = It->IsServant() || It->Pack.T.Mood == ArcPack::EMood::Chasse ? INDEX_NONE : HouseAt(It->GetActorLocation(), 0.f);
		Show(*It, k == INDEX_NONE || Homes[k].bInside);
	}
	// une porte barrée se voit de dehors, sauf quand son bâtiment s'est baissé
	for (TActorIterator<AArcCasse> It(GetWorld()); It; ++It)
	{
		const int32 k = HouseAt(It->GetActorLocation(), It->IsDoor() ? 60.f : 0.f);
		Show(*It, k == INDEX_NONE || Homes[k].bInside || (It->IsDoor() && It->GetKind() != EArcCasse::Eboulis && !IsFlat(k)));
	}
}

void UArcOuest::Furnish(int32 House, bool bFinish)
{
	FView& V = Homes[House].In;
	if (!V.bAsked) Sort(V, AArcArena::Plan().Houses[House].Items);
	for (const TSharedPtr<FStreamableHandle>& H : V.Wait)
	{
		if (!H.IsValid() || H->HasLoadCompleted()) continue;
		if (!bFinish) return;
		H->WaitUntilComplete();
	}
	const double Until = FPlatformTime::Seconds() + OuestBudget * 0.5;
	while (V.Next < V.Lots.Num())
	{
		const FLot& Lot = V.Lots[V.Next++];
		AddLot(Lot.Model, Lot.At, Rooms[House].Parts, Homes[House].bInside);
		if (!bFinish && FPlatformTime::Seconds() > Until) break;
	}
	V.bDone = V.Next >= V.Lots.Num();
}

void UArcOuest::Empty(int32 House)
{
	for (const TObjectPtr<USceneComponent>& C : Rooms[House].Parts) if (C) C->DestroyComponent();
	Rooms[House].Parts.Reset();
	Homes[House].In = FView();
}

void UArcOuest::Ask(int32 Quarter) { Sort(Views[Quarter], AArcArena::Plan().Quarters[Quarter].Items); }

void UArcOuest::Sort(FView& V, const std::vector<ArcMap::FItem>& Items)
{
	V.bAsked = true;
	V.Next = 0;
	V.Lots.Reset();
	TMap<FString, int32> Known;
	for (const ArcMap::FItem& I : Items)
	{
		const FString Model = ANSI_TO_TCHAR(I.Name);
		int32* Lot = Known.Find(Model);
		if (!Lot)
		{
			Lot = &Known.Add(Model, V.Lots.AddDefaulted());
			V.Lots.Last().Model = Model;
			V.Wait.Add(UArcModel::Preload(*Model));
		}
		V.Lots[*Lot].At.Add(OuestSpot(I));
	}
}

void UArcOuest::AddNext(int32 Quarter)
{
	FView& V = Views[Quarter];
	TArray<TObjectPtr<USceneComponent>>& Parts = Looks[Quarter].Parts;
	const int32 At = V.Next++;
	if (At >= V.Lots.Num())
	{
		// les lampes en dernier ; en éclairage allégé (Steam Deck), leur flamme brille sans éclairer autour
		if (UArcDeck::IsFast()) return;
		for (const ArcMap::FPt& P : AArcArena::Plan().Quarters[Quarter].Lamps)
		{
			UPointLightComponent* L = NewObject<UPointLightComponent>(GetOwner());
			L->SetupAttachment(this);
			L->SetMobility(EComponentMobility::Movable);
			L->SetRelativeLocation(FVector(P.X, P.Y, P.Z));
			L->SetIntensityUnits(ELightUnits::Candelas);
			L->SetIntensity(26.f);
			L->SetAttenuationRadius(700.f);
			L->SetLightColor(FLinearColor(1.f, 0.62f, 0.28f));
			L->SetCastShadows(false);
			L->SetSpecularScale(0.4f);
			L->RegisterComponent();
			Parts.Add(L);
		}
		return;
	}
	AddLot(V.Lots[At].Model, V.Lots[At].At, Parts);
}

void UArcOuest::AddLot(const FString& Model, const TArray<FTransform>& Spots, TArray<TObjectPtr<USceneComponent>>& Parts, bool bShown)
{
	// presque tous tiennent en une pièce ; le virevoltant (une boule sur un pied vide) et le coffre-fort (sa porte, son volant) en ont plusieurs
	TMap<FString, FVector> Pivots;
	bool bAny = false;
	UArcModel::ForEachDef(*Model, [&](const TCHAR* Piece, const TCHAR* Up, const FVector& Pivot)
	{
		const FVector* Base = Pivots.Find(Up);
		const FVector At = Base ? *Base + Pivot : Pivot;
		Pivots.Add(Piece, At);
		UStaticMesh* Mesh = UArcModel::Mesh(Model, Piece);
		if (!Mesh) return;
		bAny = true;
		TArray<FTransform> Moved;
		Moved.Reserve(Spots.Num());
		for (const FTransform& Spot : Spots) Moved.Add(FTransform(At) * Spot);
		UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(GetOwner());
		I->SetStaticMesh(Mesh);
		I->SetMobility(EComponentMobility::Movable);
		I->SetCollisionEnabled(ECollisionEnabled::NoCollision); // les obstacles sont dans l'arène
		I->SetCastShadow(CastsShadow(Model));
		UArcDeck::Simplify(I);
		I->SetupAttachment(this);
		I->SetMaterial(0, Paint);
		I->RegisterComponent();
		I->AddInstances(Moved, false);
		I->SetVisibility(bShown);
		Parts.Add(I);
	});
	if (!bAny) UE_LOG(LogArcanes, Warning, TEXT("Ouest : modele absent, %s"), *Model);
}

void UArcOuest::Drop(int32 Quarter)
{
	for (const TObjectPtr<USceneComponent>& C : Looks[Quarter].Parts) if (C) C->DestroyComponent();
	Looks[Quarter].Parts.Reset();
	Views[Quarter] = FView(); // rend aussi les modèles : la mémoire se libère au prochain ménage d'Unreal
	UE_LOG(LogArcanes, Display, TEXT("Ouest : %s est parti"), ANSI_TO_TCHAR(AArcArena::Plan().Quarters[Quarter].Id));
}

const TCHAR* UArcOuest::QuarterName(int32 Quarter)
{
	switch (Quarter)
	{
	case ArcOuest::Desert: return TEXT("Le désert");
	case ArcOuest::Camp: return TEXT("Le campement");
	case ArcOuest::Stables: return TEXT("Les écuries");
	case ArcOuest::Church: return TEXT("L'église");
	case ArcOuest::Suburb: return TEXT("Le faubourg");
	case ArcOuest::LowStreet: return TEXT("La rue basse");
	case ArcOuest::Stores: return TEXT("Les entrepôts");
	case ArcOuest::Ravine: return TEXT("Le ravin");
	case ArcOuest::Quarry: return TEXT("La carrière");
	case ArcOuest::River: return TEXT("La rivière");
	case ArcOuest::Ranch: return TEXT("Le ranch");
	case ArcOuest::Heights: return TEXT("Les hauteurs");
	default: return TEXT("La grand-place");
	}
}

int32 UArcOuest::QuarterOf(FName Id)
{
	for (int32 k = 0; k < ArcOuest::Quarters; ++k) if (Id == FName(ANSI_TO_TCHAR(ArcOuest::Ids[k]))) return k;
	return INDEX_NONE;
}

bool UArcOuest::AtTrail(const AArcHero& H)
{
	const UWorld* W = H.GetWorld();
	const AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	return G && !H.IsDead() && AArcArena::IsOuest() && G->Phase != EArcPhase::Fight && !G->bPassage
		&& FVector::Dist2D(H.GetActorLocation(), FVector(ArcOuest::Trail.X, ArcOuest::Trail.Y, 0.f)) < ArcOuest::TrailReach;
}

FString UArcOuest::Status(const AArcGameState& G, const FVector& Me)
{
	const int32 Under = AArcArena::CellarAt(Me);
	const FString Name = Under >= 0 ? FString(UTF8_TO_TCHAR(AArcArena::Plan().Cellars[Under].Name)) : FString(QuarterName(ArcOuest::QuarterAt(AArcArena::Plan(), float(Me.X), float(Me.Y))));
	return G.Phase == EArcPhase::Fight ? Name + TEXT("  ·  on vous a repéré") : Name;
}
