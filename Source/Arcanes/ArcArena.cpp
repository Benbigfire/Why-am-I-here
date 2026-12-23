#include "ArcArena.h"
#include "ArcTypes.h"
#include "ArcModel.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ArcWater.h"
#include "ArcGameState.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/World.h"

namespace
{
	constexpr float Ext = 4000.f;     // demi-taille de l'arène (80 m de côté)
	constexpr float Bottom = -800.f;
	constexpr float RampartZ = 400.f;
}

AArcArena::AArcArena()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.05f;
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

void AArcArena::Decor(const TCHAR* Name, const FVector& At, float Yaw, const FVector& Scale, const FLinearColor& Tint)
{
	TObjectPtr<UInstancedStaticMeshComponent>& I = DecorISM.FindOrAdd(FName(*(FString(Name) + Tint.ToFColor(false).ToHex())));
	if (!I)
	{
		UStaticMesh* M = UArcModel::Mesh(Name, TEXT("corps"));
		if (!M) return;
		I = NewObject<UInstancedStaticMeshComponent>(this);
		I->SetStaticMesh(M);
		I->SetMobility(EComponentMobility::Movable);
		I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		I->SetupAttachment(RootComponent);
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(UArcModel::Clay(), I);
		Arc::SetColor(MID, Tint, 0.f);
		I->SetMaterial(0, MID);
		I->RegisterComponent();
	}
	I->AddInstance(FTransform(FRotator(0.f, Yaw - 90.f, 0.f), At, Scale), true); // les modèles regardent vers +Y
}

void AArcArena::Slabs(float X0, float X1, float Y0, float Y1, float Z, const FLinearColor& Tint)
{
	const int32 NX = FMath::Max(1, FMath::RoundToInt((X1 - X0) / 200.f)), NY = FMath::Max(1, FMath::RoundToInt((Y1 - Y0) / 200.f));
	const float DX = (X1 - X0) / NX, DY = (Y1 - Y0) / NY;
	const TCHAR* Names[] = { TEXT("dalle_1"), TEXT("dalle_2"), TEXT("dalle_3") };
	for (int32 i = 0; i < NX; ++i)
	{
		for (int32 j = 0; j < NY; ++j)
		{
			// Générateur à part : la disposition du reste du décor ne change pas. Relief bas, sous les alertes au sol.
			const uint32 H = HashCombine(GetTypeHash(int32(X0) + i * 131), GetTypeHash(int32(Y0) + j * 197 + Floor));
			const int32 Turn = (H >> 4) % 4;
			const FVector S = Turn % 2 ? FVector(DY / 98.f, DX / 98.f, 0.6f) : FVector(DX / 98.f, DY / 98.f, 0.6f);
			Decor(Names[H % 3], FVector(X0 + (i + 0.5f) * DX, Y0 + (j + 0.5f) * DY, Z), 90.f + Turn * 90.f, S, Tint);
		}
	}
}

void AArcArena::WallTiles(const FVector& From, const FVector& To, float Height, float Depth)
{
	const FVector D = To - From;
	const int32 Rows = FMath::Max(1, FMath::RoundToInt(Height / 420.f));
	const float RowH = Height / Rows;
	const int32 N = FMath::Max(1, FMath::RoundToInt(D.Size2D() / (RowH * 0.83f)));
	const float Len = D.Size2D() / N;
	for (int32 r = 0; r < Rows; ++r)
	{
		for (int32 i = 0; i < N; ++i)
		{
			Decor(TEXT("mur"), From + D * ((i + 0.5f) / N) + FVector(0, 0, r * RowH), D.Rotation().Yaw + 90.f, FVector(Len / 199.f, Depth / 88.f, RowH / 240.f), Th.ClayStone());
		}
	}
}

void AArcArena::Stairs(float X0, float X1, float Y0, float Y1, float TopZ, int32 Steps, int32 Axis, int32 Sign)
{
	// Axis 0 = les marches descendent le long de X, 1 = le long de Y. Sign = sens de la descente.
	const float Rise = TopZ / (Steps + 1);
	const float Run = 60.f;
	for (int32 i = 0; i < Steps; ++i)
	{
		const float Top = TopZ - Rise * (i + 1);
		if (Axis == 0)
		{
			const float A = X0 + Sign * Run * i;
			const float B = X0 + Sign * Run * (i + 1);
			Box(Stone, FMath::Min(A, B), FMath::Max(A, B), Y0, Y1, 0.f, Top);
		}
		else
		{
			const float A = Y0 + Sign * Run * i;
			const float B = Y0 + Sign * Run * (i + 1);
			Box(Stone, X0, X1, FMath::Min(A, B), FMath::Max(A, B), 0.f, Top);
		}
	}
}

void AArcArena::Torch(const FVector& At, bool bBrazier)
{
	UArcModel* Fire = bBrazier && bClay ? UArcModel::Build(this, RootComponent, TEXT("brasero"), 1.15f) : nullptr;
	if (Fire)
	{
		Box(Blocker, At.X - 40, At.X + 40, At.Y - 40, At.Y + 40, At.Z, At.Z + 110);
		Fire->SetRelativeLocation(At);
		Arc::SetColor(Fire->BodyMID, Th.Kind == 1 ? FLinearColor(0.6f, 0.9f, 1.6f) : FLinearColor::White, 0.f);
		Braziers.Add(Fire);
	}
	else if (bBrazier)
	{
		Box(Wall, At.X - 40, At.X + 40, At.Y - 40, At.Y + 40, At.Z, At.Z + 110);
		UStaticMeshComponent* F = Arc::AddPart(this, RootComponent, TEXT("Cone"), At + FVector(0, 0, 150), FVector(0.7f, 0.7f, 0.9f), FRotator::ZeroRotator, Th.Flame, 12.f);
		F->SetCastShadow(false);
	}
	else
	{
		UStaticMeshComponent* F = Arc::AddPart(this, RootComponent, TEXT("Cone"), At, FVector(0.25f, 0.25f, 0.4f), FRotator::ZeroRotator, Th.Flame, 15.f);
		F->SetCastShadow(false);
	}
	UPointLightComponent* L = NewObject<UPointLightComponent>(this);
	L->SetupAttachment(RootComponent);
	L->SetMobility(EComponentMobility::Movable);
	L->SetRelativeLocation(At + FVector(0, 0, bBrazier ? 200 : 40));
	L->SetIntensityUnits(ELightUnits::Candelas);
	const float I = bBrazier ? 140.f : 70.f;
	L->SetIntensity(I);
	L->SetAttenuationRadius(bBrazier ? 1500.f : 1000.f);
	L->SetLightColor(Th.Flame);
	L->SetCastShadows(bBrazier);
	L->RegisterComponent();
	Flames.Add(L);
	FlameBase.Add(I);
}

void AArcArena::Tree(const FVector& At, float Scale)
{
	const FLinearColor Bark = Th.Kind == 1 ? FLinearColor(0.22f, 0.22f, 0.25f) : FLinearColor(0.15f, 0.1f, 0.07f);
	const FLinearColor Crown = Th.Kind == 1 ? FLinearColor(0.75f, 0.82f, 0.9f) : (Th.Kind == 2 ? FLinearColor(0.12f, 0.08f, 0.06f) : FLinearColor(0.08f, 0.14f, 0.07f));
	Arc::AddPart(this, RootComponent, TEXT("Cylinder"), At + FVector(0, 0, 220 * Scale), FVector(0.45f, 0.45f, 4.4f) * Scale, FRotator(Rng.FRandRange(-6, 6), 0, Rng.FRandRange(-6, 6)), Bark);
	for (int32 i = 0; i < 4; ++i)
	{
		const float A = Rng.FRand() * 360.f;
		Arc::AddPart(this, RootComponent, TEXT("Cylinder"), At + FVector(0, 0, (300 + i * 40) * Scale), FVector(0.12f, 0.12f, 2.2f) * Scale, FRotator(55, A, 0), Bark);
	}
	Arc::AddPart(this, RootComponent, TEXT("Sphere"), At + FVector(0, 0, 470 * Scale), FVector(2.6f, 2.6f, 1.8f) * Scale, FRotator::ZeroRotator, Crown);
}

void AArcArena::BuildGeometry()
{
	Stone = MakeISM(TEXT("Cube"), Th.Stone);
	Wall = MakeISM(TEXT("Cube"), Th.Wall);
	Moss = MakeISM(TEXT("Cube"), Th.Moss);
	Wood = MakeISM(TEXT("Cube"), Th.Wood);
	Metal = MakeISM(TEXT("Cylinder"), FLinearColor(0.5f, 0.52f, 0.56f));
	Columns = MakeISM(TEXT("Cylinder"), Th.Stone * 1.3f);
	Blocker = MakeISM(TEXT("Cube"), FLinearColor::Black);
	Blocker->SetVisibility(false);
	bClay = UArcModel::Clay() && UArcModel::Mesh(TEXT("dalle_1"), TEXT("corps"));

	// ----- Sol (sommet à 0) -----
	struct FR { float X0, X1, Y0, Y1; };
	const FR Ground[] = {
		{1000, Ext, 250, Ext}, {250, 1000, 1000, Ext},               // nord-est
		{-Ext, -1000, 250, Ext}, {-1000, -250, 1000, Ext},           // nord-ouest (jardin)
		{1000, Ext, -Ext, -250}, {250, 1000, -Ext, -1000},           // sud-est
		{-Ext, -1000, -1800, -250}, {-1000, -250, -Ext, -1000},      // sud-ouest autour du marais
		{-1600, -1000, -Ext, -1800}, {-Ext, -1600, -Ext, -3500}, {-Ext, -3800, -3500, -1800},
	};
	for (const FR& R : Ground)
	{
		const bool bGarden = R.X1 <= -250 && R.Y0 >= 250;
		if (bClay)
		{
			Box(Blocker, R.X0, R.X1, R.Y0, R.Y1, Bottom, 0.f);
			Box(Wall, R.X0, R.X1, R.Y0, R.Y1, Bottom, -7.f); // joints sombres entre les dalles
			Slabs(R.X0, R.X1, R.Y0, R.Y1, 0.f, bGarden ? Th.ClayMoss() : Th.ClayStone());
		}
		else Box(bGarden ? Moss : Stone, R.X0, R.X1, R.Y0, R.Y1, Bottom, 0.f);
	}

	// ----- Canaux (fond à -120) et bassin (fond à -600) -----
	Box(Wall, 1000, Ext, -250, 250, Bottom, -120);
	Box(Wall, -Ext, -1000, -250, 250, Bottom, -120);
	Box(Wall, -250, 250, 1000, Ext, Bottom, -120);
	Box(Wall, -250, 250, -Ext, -1000, Bottom, -120);
	Box(Wall, -1000, 1000, -1000, 1000, Bottom, -600);
	// marais (fond à -150)
	Box(Moss, -3800, -1600, -3500, -1800, Bottom, -150);

	// passerelles au ras de l'eau
	Box(Stone, 2300, 2700, -260, 260, -40, 0);
	Box(Stone, -2700, -2300, -260, 260, -40, 0);
	Box(Stone, -260, 260, 2300, 2700, -40, 0);
	Box(Stone, -260, 260, -2700, -2300, -40, 0);

	// ----- Murs extérieurs -----
	Box(Wall, -Ext - 200, Ext + 200, Ext, Ext + 200, Bottom, 900);
	Box(Wall, -Ext - 200, Ext + 200, -Ext - 200, -Ext, Bottom, 900);
	Box(Wall, Ext, Ext + 200, -Ext, Ext, Bottom, 900);
	Box(Wall, -Ext - 200, -Ext, -Ext, Ext, Bottom, 900);

	if (bClay)
	{
		// Les murs sud ne se voient que de dos depuis la caméra : inutile de les habiller.
		WallTiles(FVector(-Ext, Ext - 5, 0), FVector(Ext, Ext - 5, 0), 900.f, 60.f);
		WallTiles(FVector(Ext - 5, Ext, 0), FVector(Ext - 5, -Ext, 0), 900.f, 60.f);
		WallTiles(FVector(-Ext + 5, -Ext, 0), FVector(-Ext + 5, Ext, 0), 900.f, 60.f);
		WallTiles(FVector(Ext, -Ext + 5, 0), FVector(-Ext, -Ext + 5, 0), 900.f, 60.f);
		// tissu accroché aux murs
		for (float T = -2250; T <= 2250; T += 1500)
		{
			Decor(TEXT("banniere"), FVector(T, Ext - 45, 420), -90.f, FVector(1.6f));
			Decor(TEXT("banniere"), FVector(Ext - 45, T, 420), 180.f, FVector(1.6f));
			Decor(TEXT("banniere"), FVector(-Ext + 45, T, 420), 0.f, FVector(1.6f));
		}
	}

	// ----- Remparts nord + chemin de ronde au-dessus du canal nord -----
	Box(Stone, 2600, Ext, 2600, Ext, 0, RampartZ);
	Box(Stone, -Ext, -2600, 2600, Ext, 0, RampartZ);
	Box(Stone, -2600, 2600, 3500, Ext, RampartZ - 50, RampartZ);           // pont de pierre
	for (float X = -2400; X <= 2400; X += 800)
	{
		if (FMath::Abs(X) > 300) Box(Columns, X - 60, X + 60, 3690, 3810, 0, RampartZ - 50); // piliers sous le pont
	}
	Box(Wall, -2600, 2600, 3480, 3500, RampartZ, RampartZ + 90);           // parapet
	Stairs(3300, 3800, 2600, 2600, RampartZ, 15, 1, -1);
	Stairs(-3800, -3300, 2600, 2600, RampartZ, 15, 1, -1);

	// ----- Marais et pont de bois entre deux remparts -----
	Box(Stone, -3200, -2400, -1800, -1100, 0, RampartZ);
	Box(Stone, -3200, -2400, -Ext, -3500, 0, RampartZ);
	Box(Wood, -2950, -2650, -3500, -1800, RampartZ - 40, RampartZ);
	for (float Y = -3400; Y <= -1900; Y += 300)
	{
		Box(Wood, -2970, -2950, Y - 15, Y + 15, RampartZ, RampartZ + 110);
		Box(Wood, -2650, -2630, Y - 15, Y + 15, RampartZ, RampartZ + 110);
		Box(Wood, -2830, -2770, Y - 30, Y + 30, -150, RampartZ - 40);      // pilotis
	}
	Stairs(-2400, -2400, -1700, -1200, RampartZ, 15, 0, 1);
	Stairs(-2400, -2400, -3950, -3550, RampartZ, 15, 0, 1);

	// ----- Salle en ruine au sud-est -----
	UInstancedStaticMeshComponent* Ruin = bClay ? Blocker : Wall;
	Box(Ruin, 1500, 2400, -1560, -1500, 0, 380);
	Box(Ruin, 2800, 3800, -1560, -1500, 0, 380);
	Box(Ruin, 1500, 1560, -2500, -1500, 0, 380);
	Box(Ruin, 1500, 1560, -3800, -2900, 0, 380);
	Box(Ruin, 1500, 3800, -3860, -3800, 0, 380);
	if (bClay)
	{
		WallTiles(FVector(1500, -1530, 0), FVector(2400, -1530, 0), 380.f, 66.f);
		WallTiles(FVector(2800, -1530, 0), FVector(3800, -1530, 0), 380.f, 66.f);
		WallTiles(FVector(1530, -2500, 0), FVector(1530, -1500, 0), 380.f, 66.f);
		WallTiles(FVector(1530, -3800, 0), FVector(1530, -2900, 0), 380.f, 66.f);
		WallTiles(FVector(1500, -3830, 0), FVector(3800, -3830, 0), 380.f, 66.f);
	}
	Box(Stone, 2300, 2500, -2700, -2500, 0, 60);   // muret à escalader
	Box(Stone, 3000, 3400, -3300, -3100, 0, 120);

	// ----- Piliers de métal (relais de foudre) -----
	const FVector MetalAt[] = { FVector(650, 650, 0), FVector(-650, 650, 0), FVector(650, -650, 0), FVector(-650, -650, 0), FVector(2400, -2200, 0), FVector(3200, -2200, 0) };
	AArcGameState* GS = GetWorld()->GetGameState<AArcGameState>();
	if (GS) GS->MetalPoints.Reset();
	for (const FVector& M : MetalAt)
	{
		const float Z0 = (FMath::Abs(M.X) < 1000 && FMath::Abs(M.Y) < 1000) ? -600.f : 0.f;
		Metal->AddInstance(FTransform(FRotator::ZeroRotator, FVector(M.X, M.Y, (Z0 + 420.f) * 0.5f), FVector(1.1f, 1.1f, (420.f - Z0) / 100.f)), true);
		Arc::AddPart(this, RootComponent, TEXT("Sphere"), FVector(M.X, M.Y, 440.f), FVector(0.6f), FRotator::ZeroRotator, FLinearColor(0.4f, 0.8f, 1.f), 4.f);
		if (GS) GS->MetalPoints.Add(FVector(M.X, M.Y, 0));
	}

	// ----- Colonnes autour du bassin -----
	for (int32 i = 0; i < 8; ++i)
	{
		const float A = i * PI / 4.f + PI / 8.f;
		const FVector P(FMath::Cos(A) * 1350.f, FMath::Sin(A) * 1350.f, 0);
		if (FMath::Abs(P.X) < 300 || FMath::Abs(P.Y) < 300) continue;
		const float H = (i % 3 == 0) ? 250.f : 600.f; // certaines sont brisées
		if (bClay)
		{
			Box(Blocker, P.X - 60, P.X + 60, P.Y - 60, P.Y + 60, 0, H);
			if (H < 300.f) Decor(TEXT("pilier_casse"), P, i * 77.f, FVector(1.35f, 1.35f, H / 126.f), Th.ClayStone());
			else Decor(TEXT("pilier"), P, 0.f, FVector(1.35f, 1.35f, H / 341.f), Th.ClayStone());
		}
		else Columns->AddInstance(FTransform(FRotator::ZeroRotator, FVector(P.X, P.Y, H * 0.5f), FVector(1.4f, 1.4f, H / 100.f)), true);
	}

	// ----- Jardin mort au nord-ouest -----
	const FVector Trees[] = { FVector(-3300, 1200, 0), FVector(-2500, 1900, 0), FVector(-1700, 1100, 0), FVector(-3000, 2200, 0), FVector(-1500, 2300, 0), FVector(-2200, 700, 0) };
	for (int32 i = 0; i < UE_ARRAY_COUNT(Trees); ++i)
	{
		Tree(Trees[i], 0.9f + 0.15f * (i % 3));
	}
	for (int32 i = 0; i < 14; ++i)
	{
		const FVector P(Rng.FRandRange(-3800, -1200), Rng.FRandRange(500, 2500), 0);
		if (bClay)
		{
			const float S = Rng.FRandRange(0.9f, 1.9f);
			Decor(TEXT("champignons"), P, Rng.FRandRange(0.f, 360.f), FVector(S), Th.Kind == 1 ? Th.Clay() : FLinearColor::White);
			continue;
		}
		Arc::AddPart(this, RootComponent, TEXT("Sphere"), P + FVector(0, 0, 25), FVector(Rng.FRandRange(0.8f, 1.6f), Rng.FRandRange(0.8f, 1.6f), 0.6f), FRotator::ZeroRotator, Th.Moss * 1.2f);
	}

	// ----- Éboulis -----
	for (int32 i = 0; i < 20; ++i)
	{
		FVector P(Rng.FRandRange(-3700, 3700), Rng.FRandRange(-3700, 3700), 0);
		if (FMath::Abs(P.X) < 1200 && FMath::Abs(P.Y) < 1200) continue;
		if (FMath::Abs(P.X) < 400 || FMath::Abs(P.Y) < 400) continue;
		if (P.X < -1500 && P.X > -3900 && P.Y < -1700 && P.Y > -3600) continue;
		const float S = Rng.FRandRange(0.6f, 1.5f);
		if (bClay)
		{
			// caisses et pots à la place des blocs, avec la même place au sol
			const bool bPot = i % 3 == 0;
			const float K = bPot ? S * 1.3f : S * 0.9f;
			const float R = 40.f * K;
			Box(Blocker, P.X - R, P.X + R, P.Y - R, P.Y + R, 0, (bPot ? 48.f : 80.f) * K);
			Decor(bPot ? TEXT("pot") : TEXT("caisse"), P, Rng.FRandRange(0.f, 360.f), FVector(K));
			if (i % 4 == 1) Decor(TEXT("planche"), P + FVector(R + 60.f, 20.f, 3.f), Rng.FRandRange(0.f, 360.f), FVector(1.2f));
			continue;
		}
		Stone->AddInstance(FTransform(FRotator(Rng.FRandRange(0, 30), Rng.FRandRange(0, 360), Rng.FRandRange(0, 30)), P + FVector(0, 0, 20), FVector(S, S * 0.8f, S * 0.6f)), true);
	}
}

void AArcArena::BuildLighting()
{
	// Lune froide et brume bleutée ; la chaleur vient des braseros. La lumière soutient l'action sans la dominer.
	UDirectionalLightComponent* Moon = NewObject<UDirectionalLightComponent>(this);
	Moon->SetMobility(EComponentMobility::Movable);
	Moon->SetupAttachment(RootComponent);
	Moon->SetIntensity(Th.MoonIntensity);
	Moon->SetLightColor(Th.Moon);
	Moon->SetRelativeRotation(FRotator(-48.f, 35.f, 0.f));
	Moon->SetAtmosphereSunLight(true);
	Moon->RegisterComponent();

	USkyLightComponent* Sky = NewObject<USkyLightComponent>(this);
	Sky->SetMobility(EComponentMobility::Movable);
	Sky->SetupAttachment(RootComponent);
	Sky->SourceType = ESkyLightSourceType::SLS_CapturedScene;
	Sky->SetIntensity(1.2f);
	Sky->SetLightColor(Th.Sky);
	Sky->SetLowerHemisphereColor(FLinearColor(0.05f, 0.06f, 0.08f));
	Sky->RegisterComponent();

	UExponentialHeightFogComponent* Fog = NewObject<UExponentialHeightFogComponent>(this);
	Fog->SetupAttachment(RootComponent);
	Fog->SetRelativeLocation(FVector(0, 0, -200));
	Fog->SetFogDensity(Th.FogDensity);
	Fog->SetFogHeightFalloff(0.35f);
	Fog->SetFogInscatteringColor(Th.Fog);
	Fog->SetVolumetricFog(true);
	Fog->RegisterComponent();

	UPostProcessComponent* PP = NewObject<UPostProcessComponent>(this);
	PP->SetupAttachment(RootComponent);
	PP->bUnbound = true;
	PP->Settings.bOverride_BloomIntensity = true;
	PP->Settings.BloomIntensity = 1.2f;
	PP->Settings.bOverride_VignetteIntensity = true;
	PP->Settings.VignetteIntensity = 0.55f;
	// Exposition fixe : sinon l'adaptation automatique éclaircit le donjon jusqu'à le rendre pâle.
	PP->Settings.bOverride_AutoExposureMinBrightness = true;
	PP->Settings.AutoExposureMinBrightness = 1.f;
	PP->Settings.bOverride_AutoExposureMaxBrightness = true;
	PP->Settings.AutoExposureMaxBrightness = 1.f;
	PP->Settings.bOverride_AutoExposureBias = true;
	PP->Settings.AutoExposureBias = 0.f;
	// Pas de flou de mouvement : il efface les empreintes de la pâte sur tout ce qui bouge vite.
	PP->Settings.bOverride_MotionBlurAmount = true;
	PP->Settings.MotionBlurAmount = 0.f;
	PP->Settings.bOverride_ColorSaturation = true;
	PP->Settings.ColorSaturation = FVector4(1.12f, 1.12f, 1.12f, 1.f);
	PP->RegisterComponent();

	// braseros autour du bassin et dans les quartiers
	Torch(FVector(1300, 1300, 0), true);
	Torch(FVector(-1300, 1300, 0), true);
	Torch(FVector(1300, -1300, 0), true);
	Torch(FVector(-1300, -1300, 0), true);
	Torch(FVector(3300, 3300, RampartZ), true);
	Torch(FVector(-3300, 3300, RampartZ), true);
	Torch(FVector(2600, -2800, 0), true);
	Torch(FVector(-2800, -1450, RampartZ), true);
	// torches murales
	for (float T = -3000; T <= 3000; T += 1500)
	{
		Torch(FVector(T, Ext - 30, 350), false);
		Torch(FVector(T, -Ext + 30, 350), false);
		Torch(FVector(Ext - 30, T, 350), false);
		Torch(FVector(-Ext + 30, T, 350), false);
	}
}

void AArcArena::SpawnWaters()
{
	UWorld* W = GetWorld();
	if (!W || W->GetNetMode() == NM_Client) return;
	struct FWDef { float X0, X1, Y0, Y1, Surface, Bed; uint8 Group; bool bMurky; };
	const FWDef Defs[] = {
		{-1000, 1000, -1000, 1000, -60, -600, 1, false},  // bassin
		{1000, Ext, -250, 250, -60, -120, 1, false},       // canaux
		{-Ext, -1000, -250, 250, -60, -120, 1, false},
		{-250, 250, 1000, Ext, -60, -120, 1, false},
		{-250, 250, -Ext, -1000, -60, -120, 1, false},
		{-3800, -1600, -3500, -1800, -80, -150, 2, true},  // marais
	};
	for (const FWDef& D : Defs)
	{
		const FTransform T(FVector((D.X0 + D.X1) * 0.5f, (D.Y0 + D.Y1) * 0.5f, D.Surface));
		AArcWater* Wt = W->SpawnActorDeferred<AArcWater>(AArcWater::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Wt) continue;
		Wt->Min = FVector2D(D.X0, D.Y0);
		Wt->Max = FVector2D(D.X1, D.Y1);
		Wt->SurfaceZ = D.Surface;
		Wt->FloorZ = D.Bed;
		Wt->Group = D.Group;
		Wt->bMurky = D.bMurky;
		Wt->FinishSpawning(T);
	}
}

void AArcArena::BeginPlay()
{
	Super::BeginPlay();
	Th = Theme(Floor);
	Rng.Initialize(7919 * Floor + 17);
	BuildGeometry();
	BuildBones();
	BuildThemeDecor();
	BuildLighting();
	SpawnWaters();
}

void AArcArena::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;
	for (UArcModel* B : Braziers)
	{
		if (B) B->Flicker(Time);
	}
	for (int32 i = 0; i < Flames.Num(); ++i)
	{
		if (Flames[i])
		{
			const float F = 0.85f + 0.1f * FMath::Sin(Time * 9.f + i * 1.3f) + 0.05f * FMath::Sin(Time * 23.f + i);
			Flames[i]->SetIntensity(FlameBase[i] * F);
		}
	}
}

TArray<FVector> AArcArena::MonsterSpawns()
{
	return {
		FVector(3600, 1500, 0), FVector(3600, -1000, 0), FVector(-3600, 1500, 0), FVector(-3500, -800, 0),
		FVector(1500, 3600, 0), FVector(-1500, 3600, 0), FVector(1500, -3600, 0), FVector(-700, -3600, 0),
		FVector(3300, 3300, RampartZ), FVector(-3300, 3300, RampartZ), FVector(2600, -2600, 0), FVector(-2800, -1450, RampartZ),
	};
}

TArray<FVector> AArcArena::WaterSpawns()
{
	return { FVector(3600, 0, -60), FVector(-3600, 0, -60), FVector(0, 3600, -60), FVector(0, -3600, -60), FVector(-2700, -2600, -80) };
}

TArray<FVector> AArcArena::OilSpots()
{
	return { FVector(2600, -2400, 0), FVector(3300, -2900, 0), FVector(2000, -3300, 0), FVector(-1700, 1500, 0), FVector(1800, 2900, 0) };
}

FVector AArcArena::HeroSpawn(int32 Index)
{
	return FVector(1900 + (Index % 2) * 250.f, 1500 + (Index / 2) * 250.f, 150.f);
}

// ------------------------------------------------------------------------------------------------
// Étages : ambiance, trésor, escalier
// ------------------------------------------------------------------------------------------------

FArcFloorTheme AArcArena::Theme(int32 InFloor)
{
	FArcFloorTheme R;
	R.Kind = (FMath::Max(1, InFloor) - 1) % 3;
	switch (R.Kind)
	{
	case 1: // Crypte gelée : pierre pâle, givre, feux bleus
		R.Name = TEXT("La Crypte gelée");
		R.Stone = FLinearColor(0.32f, 0.36f, 0.42f); R.Wall = FLinearColor(0.12f, 0.14f, 0.2f);
		R.Moss = FLinearColor(0.7f, 0.76f, 0.82f); R.Wood = FLinearColor(0.25f, 0.22f, 0.22f);
		R.Bone = FLinearColor(0.85f, 0.88f, 0.9f);
		R.Fog = FLinearColor(0.25f, 0.32f, 0.45f); R.Flame = FLinearColor(0.45f, 0.75f, 1.f);
		R.Moon = FLinearColor(0.75f, 0.85f, 1.f); R.Sky = FLinearColor(0.6f, 0.72f, 1.f);
		R.FogDensity = 0.05f; R.MoonIntensity = 4.f;
		break;
	case 2: // Forge noyée : roche brûlée, braises, brume rouge
		R.Name = TEXT("La Forge noyée");
		R.Stone = FLinearColor(0.16f, 0.11f, 0.09f); R.Wall = FLinearColor(0.08f, 0.05f, 0.04f);
		R.Moss = FLinearColor(0.18f, 0.16f, 0.15f); R.Wood = FLinearColor(0.2f, 0.12f, 0.07f);
		R.Bone = FLinearColor(0.7f, 0.6f, 0.48f);
		R.Fog = FLinearColor(0.25f, 0.09f, 0.04f); R.Flame = FLinearColor(1.f, 0.4f, 0.1f);
		R.Moon = FLinearColor(1.f, 0.6f, 0.4f); R.Sky = FLinearColor(0.6f, 0.35f, 0.25f);
		R.FogDensity = 0.04f; R.MoonIntensity = 2.f;
		break;
	default: // Égouts engloutis
		R.Name = TEXT("Les Égouts engloutis");
		R.Stone = FLinearColor(0.15f, 0.15f, 0.16f); R.Wall = FLinearColor(0.09f, 0.085f, 0.09f);
		R.Moss = FLinearColor(0.11f, 0.16f, 0.07f); R.Wood = FLinearColor(0.32f, 0.2f, 0.1f);
		R.Bone = FLinearColor(0.78f, 0.72f, 0.6f);
		R.Fog = FLinearColor(0.08f, 0.11f, 0.16f); R.Flame = FLinearColor(1.f, 0.55f, 0.2f);
		R.Moon = FLinearColor(0.62f, 0.72f, 1.f); R.Sky = FLinearColor(0.55f, 0.65f, 0.9f);
		R.FogDensity = 0.035f; R.MoonIntensity = 3.f;
		break;
	}
	return R;
}

FString AArcArena::FloorName(int32 InFloor)
{
	const FString Base = Theme(InFloor).Name;
	return InFloor > 3 ? FString::Printf(TEXT("%s, profondeur %d"), *Base, InFloor) : Base;
}

FVector AArcArena::TreasureSpot(int32 InFloor)
{
	static const FVector Spots[] = {
		FVector(-3400, 2000, 0), FVector(3400, -3400, 0), FVector(-3400, 3400, RampartZ), FVector(3400, 3400, RampartZ),
		FVector(-3500, -1000, 0), FVector(1800, -2000, 0), FVector(-2800, -2650, RampartZ), FVector(3600, -600, 0),
	};
	return Spots[(FMath::Max(1, InFloor) * 5 + 2) % UE_ARRAY_COUNT(Spots)];
}

FVector AArcArena::StairsSpot(int32 InFloor)
{
	static const FVector Spots[] = { FVector(-2900, 1600, 0), FVector(-1300, -2600, 0), FVector(1600, 3000, 0), FVector(3300, 700, 0) };
	return Spots[(FMath::Max(1, InFloor) * 3) % UE_ARRAY_COUNT(Spots)];
}

TArray<FVector> AArcArena::SkullPiles()
{
	return {
		FVector(2350, 1250, 0), FVector(1500, 2150, 0), FVector(1200, 1550, 0), FVector(-2800, -2600, RampartZ),
		FVector(2700, -3100, 0), FVector(-2500, 1500, 0), FVector(-3300, 3100, RampartZ), FVector(600, -1300, 0),
	};
}

const TArray<FArcMapRect>& AArcArena::MapRects()
{
	static TArray<FArcMapRect> R;
	if (R.Num() == 0)
	{
		auto Add = [](float X0, float X1, float Y0, float Y1, uint8 K) { R.Add({ X0, X1, Y0, Y1, K }); };
		// sol
		Add(1000, Ext, 250, Ext, 0); Add(250, 1000, 1000, Ext, 0);
		Add(-Ext, -1000, 250, Ext, 0); Add(-1000, -250, 1000, Ext, 0);
		Add(1000, Ext, -Ext, -250, 0); Add(250, 1000, -Ext, -1000, 0);
		Add(-Ext, -1000, -1800, -250, 0); Add(-1000, -250, -Ext, -1000, 0);
		Add(-1600, -1000, -Ext, -1800, 0); Add(-Ext, -1600, -Ext, -3500, 0); Add(-Ext, -3800, -3500, -1800, 0);
		// eau
		Add(-1000, 1000, -1000, 1000, 1);
		Add(1000, Ext, -250, 250, 1); Add(-Ext, -1000, -250, 250, 1);
		Add(-250, 250, 1000, Ext, 1); Add(-250, 250, -Ext, -1000, 1);
		Add(-3800, -1600, -3500, -1800, 3);
		// remparts
		Add(2600, Ext, 2600, Ext, 2); Add(-Ext, -2600, 2600, Ext, 2); Add(-2600, 2600, 3500, Ext, 2);
		Add(-3200, -2400, -1800, -1100, 2); Add(-3200, -2400, -Ext, -3500, 2);
		// ponts et passerelles
		Add(-2950, -2650, -3500, -1800, 4);
		Add(2300, 2700, -260, 260, 4); Add(-2700, -2300, -260, 260, 4); Add(-260, 260, 2300, 2700, 4); Add(-260, 260, -2700, -2300, 4);
		// murs de la salle en ruine
		Add(1500, 2400, -1560, -1500, 5); Add(2800, 3800, -1560, -1500, 5); Add(1500, 1560, -2500, -1500, 5);
		Add(1500, 1560, -3800, -2900, 5); Add(1500, 3800, -3860, -3800, 5);
	}
	return R;
}

// ------------------------------------------------------------------------------------------------
// Crânes et ossements : ceux qui sont arrivés ici avant nous
// ------------------------------------------------------------------------------------------------

void AArcArena::Skull(const FVector& At, float Yaw, float S, float Tilt)
{
	if (bClay)
	{
		Decor(TEXT("crane"), At, Yaw, FVector(0.5f * S), Th.Kind == 1 ? Th.Clay() : FLinearColor::White);
		return;
	}
	const FQuat Q = FRotator(Tilt, Yaw, 0.f).Quaternion();
	const FRotator R = Q.Rotator();
	auto Put = [&](UInstancedStaticMeshComponent* ISM, const FVector& Local, const FVector& Scale)
	{
		ISM->AddInstance(FTransform(R, At + Q.RotateVector(Local * S), Scale * S), true);
	};
	Put(BoneSpheres, FVector(0, 0, 17), FVector(0.30f, 0.26f, 0.27f));   // crâne
	Put(BoneSpheres, FVector(9, 0, 9), FVector(0.20f, 0.22f, 0.16f));    // face
	Put(BoneJaws, FVector(11, 0, 2), FVector(0.12f, 0.18f, 0.05f));      // mâchoire
	Put(Sockets, FVector(16, 6, 15), FVector(0.08f));                    // orbites
	Put(Sockets, FVector(16, -6, 15), FVector(0.08f));
	Put(Sockets, FVector(19, 0, 9), FVector(0.03f, 0.04f, 0.05f));       // nez
}

void AArcArena::SkullPile(const FVector& At, int32 Count)
{
	const float Spread = 60.f * FMath::Sqrt(float(Count));
	if (bClay)
	{
		Decor(TEXT("tas_de_cranes"), At, Rng.FRandRange(0.f, 360.f), FVector(1.1f));
		Decor(TEXT("bougies"), At + FVector(-95.f, 60.f, 0.f), 0.f, FVector(1.3f));
		for (int32 i = 0; i < Count; ++i)
		{
			const FVector Dir = FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f).Vector();
			if (i % 2) Skull(At + Dir * Rng.FRandRange(110.f, 190.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(0.8f, 1.1f));
			else Decor(TEXT("os"), At + Dir * Rng.FRandRange(100.f, 200.f), Rng.FRandRange(0.f, 360.f), FVector(1.1f));
		}
		return;
	}
	for (int32 i = 0; i < Count; ++i)
	{
		const float A = Rng.FRand() * 2.f * PI;
		const float D = Rng.FRand() * Spread;
		const bool bStack = i > 2 && Rng.FRand() < 0.35f;
		const FVector P = At + FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, bStack ? 26.f : 0.f);
		Skull(P, Rng.FRandRange(0, 360), Rng.FRandRange(0.9f, 1.25f), Rng.FRandRange(-25, 25));
	}
	for (int32 i = 0; i < Count * 2; ++i)
	{
		const float A = Rng.FRand() * 2.f * PI;
		const float D = Rng.FRand() * Spread * 1.3f;
		const FVector P = At + FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 5.f);
		const float Yaw = Rng.FRandRange(0, 360);
		const float Len = Rng.FRandRange(0.35f, 0.6f);
		BoneSticks->AddInstance(FTransform(FRotator(90.f, Yaw, 0.f), P, FVector(0.07f, 0.07f, Len)), true);
		const FVector Dir = FRotator(0.f, Yaw, 0.f).Vector();
		BoneSpheres->AddInstance(FTransform(FRotator::ZeroRotator, P + Dir * Len * 50.f, FVector(0.1f)), true);
		BoneSpheres->AddInstance(FTransform(FRotator::ZeroRotator, P - Dir * Len * 50.f, FVector(0.1f)), true);
	}
}

void AArcArena::BuildBones()
{
	BoneSpheres = MakeISM(TEXT("Sphere"), Th.Bone, false);
	BoneSticks = MakeISM(TEXT("Cylinder"), Th.Bone * 0.9f, false);
	BoneJaws = MakeISM(TEXT("Cube"), Th.Bone * 0.85f, false);
	Sockets = MakeISM(TEXT("Sphere"), FLinearColor(0.01f, 0.01f, 0.01f), false);
	for (UInstancedStaticMeshComponent* I : { BoneSpheres.Get(), BoneSticks.Get(), BoneJaws.Get(), Sockets.Get() })
	{
		I->SetCastShadow(true);
	}

	const int32 Counts[] = { 7, 9, 6, 4, 6, 5, 4, 5 };
	const TArray<FVector> Piles = SkullPiles();
	for (int32 i = 0; i < Piles.Num(); ++i)
	{
		SkullPile(Piles[i], Counts[i % UE_ARRAY_COUNT(Counts)]);
	}

	// crânes isolés, différents à chaque étage
	int32 Placed = 0;
	for (int32 Try = 0; Try < 200 && Placed < 26; ++Try)
	{
		const FVector P(Rng.FRandRange(-3800, 3800), Rng.FRandRange(-3800, 3800), 0.f);
		bool bGround = false, bBlocked = false;
		for (const FArcMapRect& R : MapRects())
		{
			const bool bIn = P.X > R.X0 + 60 && P.X < R.X1 - 60 && P.Y > R.Y0 + 60 && P.Y < R.Y1 - 60;
			if (!bIn) continue;
			if (R.Kind == 0) bGround = true;
			else bBlocked = true;
		}
		if (!bGround || bBlocked) continue;
		Skull(P, Rng.FRandRange(0, 360), Rng.FRandRange(0.85f, 1.15f), Rng.FRandRange(-40, 40));
		++Placed;
	}
}

void AArcArena::BuildThemeDecor()
{
	if (Th.Kind == 1)
	{
		// Crypte : sarcophages alignés et cristaux de givre
		for (int32 i = 0; i < 5; ++i)
		{
			const float Y = 1400.f + i * 550.f;
			Box(Stone, 520, 740, Y - 110, Y + 110, 0, 75);
			Box(Wall, 500, 760, Y - 125, Y + 125, 75, 95);
		}
		for (int32 i = 0; i < 30; ++i)
		{
			const FVector P(Rng.FRandRange(-3800, 3800), Rng.FRandRange(-3800, 3800), 0.f);
			if (FMath::Abs(P.X) < 1100 && FMath::Abs(P.Y) < 1100) continue;
			if (FMath::Abs(P.X) < 300 || FMath::Abs(P.Y) < 300) continue;
			const float H = Rng.FRandRange(0.6f, 1.6f);
			UStaticMeshComponent* C = Arc::AddPart(this, RootComponent, TEXT("Cone"), P + FVector(0, 0, 50 * H),
				FVector(0.35f, 0.35f, H), FRotator(Rng.FRandRange(-15, 15), 0, Rng.FRandRange(-15, 15)), FLinearColor(0.6f, 0.85f, 1.f), 2.5f);
			C->SetCastShadow(false);
		}
	}
	else if (Th.Kind == 2)
	{
		// Forge : fissures de braise au sol et enclumes
		for (int32 i = 0; i < 28; ++i)
		{
			const FVector P(Rng.FRandRange(-3800, 3800), Rng.FRandRange(-3800, 3800), 0.f);
			if (FMath::Abs(P.X) < 1100 && FMath::Abs(P.Y) < 1100) continue;
			if (FMath::Abs(P.X) < 300 || FMath::Abs(P.Y) < 300) continue;
			UStaticMeshComponent* C = Arc::AddPart(this, RootComponent, TEXT("Cube"), P + FVector(0, 0, 3),
				FVector(Rng.FRandRange(1.5f, 4.f), Rng.FRandRange(0.06f, 0.15f), 0.02f), FRotator(0, Rng.FRandRange(0, 180), 0), FLinearColor(1.f, 0.35f, 0.05f), 10.f);
			C->SetCastShadow(false);
		}
		const FVector Anvils[] = { FVector(2100, -2300, 0), FVector(3300, -1900, 0), FVector(-1800, 3000, 0) };
		for (const FVector& A : Anvils)
		{
			Box(Wall, A.X - 50, A.X + 50, A.Y - 40, A.Y + 40, 0, 70);
			Box(Wall, A.X - 90, A.X + 90, A.Y - 45, A.Y + 45, 70, 100);
		}
	}
	else
	{
		// Égouts : grilles rouillées dans les murs du bassin (décor sans collision)
		const FVector Grates[] = { FVector(1000, 600, -90), FVector(-1000, -600, -90), FVector(600, -1000, -90), FVector(-600, 1000, -90) };
		for (const FVector& G : Grates)
		{
			const bool bAlongY = FMath::Abs(G.X) > 900.f;
			for (int32 b = -3; b <= 3; ++b)
			{
				const FVector Off = bAlongY ? FVector(0, b * 35.f, 0) : FVector(b * 35.f, 0, 0);
				Arc::AddPart(this, RootComponent, TEXT("Cylinder"), G + Off, FVector(0.07f, 0.07f, 1.4f), FRotator::ZeroRotator, FLinearColor(0.35f, 0.2f, 0.12f));
			}
		}
	}
}
