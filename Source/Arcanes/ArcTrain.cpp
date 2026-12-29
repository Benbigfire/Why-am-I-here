#include "ArcTrain.h"
#include "ArcCharacterBase.h"
#include "ArcDeck.h"
#include "ArcFx.h"
#include "ArcArena.h"
#include "ArcGameState.h"
#include "ArcModel.h"
#include "ArcSound.h"
#include "ArcTrainCore.h"
#include "ArcTypes.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr float SignHero = 0.22f;  // part de sa vie qu'un héros laisse sur un panneau
	constexpr float SignFoe = 0.6f;    // un ennemi y laisse bien plus : c'est une arme pour les joueurs
	constexpr float SignBoss = 0.03f;
	constexpr float SignFling = 1500.f;
	constexpr int32 SmokePuffs = 9;
	constexpr double SmokeLife = 1.5;
	constexpr float LeverReach = 170.f;
	constexpr float SunSwing = 24.f;   // degrés dont le soleil tourne dans un virage
}

UArcTrain::UArcTrain()
{
	PrimaryComponentTick.bCanEverTick = true;
	for (int64& N : Laid) N = MIN_int64;
}

UArcTrain* UArcTrain::Build(AActor* Arena, int32 Seed)
{
	if (!Arena) return nullptr;
	UArcTrain* T = NewObject<UArcTrain>(Arena);
	T->SetupAttachment(Arena->GetRootComponent());
	T->RegisterComponent();
	T->Plan = Seed;
	T->Heard = Notch(Arena);
	if (Arena->GetNetMode() == NM_DedicatedServer) return T; // les coups seulement
	T->Land = T->Hook(T, FVector(0, 0, ArcTrain::RailZ), 0.f);
	T->Sun = Arena->FindComponentByClass<UDirectionalLightComponent>();
	if (T->Sun) T->SunYaw = float(T->Sun->GetRelativeRotation().Yaw);
	T->BuildCars();
	T->Rim = T->Hook(T, FVector(0, 0, ArcTrain::RailZ - 24.f * ArcTrain::Metre), 0.f); // l'horizon est plus bas que la voie : elle longe un plateau
	if (UArcModel* Sky = UArcModel::Build(Arena, T->Rim, TEXT("desert_ciel"), ArcTrain::Size))
	{
		if (UStaticMeshComponent* Ring = Sky->Piece(TEXT("corps"))) Ring->SetCastShadow(false); // il cacherait le soleil
	}
	T->MoveLand(Drive(Arena).DistAt(Arc::Now(Arena)));
	if (!T->Lots.Contains(TEXT("desert_sol"))) Arc::AddPart(Arena, T, TEXT("Cube"), FVector(2000, 0, ArcTrain::RailZ - 60), FVector(90.f, 260.f, 0.6f), FRotator::ZeroRotator, FLinearColor(0.3f, 0.12f, 0.06f)); // pas encore importé
	return T;
}

// ------------------------------------------------------------------------------------------------
// Conduire
// ------------------------------------------------------------------------------------------------

ArcTrain::FDrive UArcTrain::Drive(const UObject* WorldContext)
{
	ArcTrain::FDrive D;
	const UWorld* W = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (const AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr)
	{
		D.T0 = G->TrainOrder.T0;
		D.D0 = G->TrainOrder.D0;
		D.V0 = G->TrainOrder.V0;
		D.Goal = ArcTrain::Notches[int32(G->TrainOrder.Notch)];
	}
	return D;
}

EArcTrainNotch UArcTrain::Notch(const UObject* WorldContext)
{
	const UWorld* W = WorldContext ? WorldContext->GetWorld() : nullptr;
	const AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	return G ? G->TrainOrder.Notch : EArcTrainNotch::Cruise;
}

void UArcTrain::Depart(UWorld* W)
{
	AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	if (!G || !G->HasAuthority()) return;
	G->TrainOrder = FArcTrainOrder();
	G->TrainOrder.T0 = Arc::Now(W);
}

void UArcTrain::Order(UWorld* W, EArcTrainNotch To)
{
	AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	if (!G || !G->HasAuthority() || G->TrainOrder.Notch == To) return;
	const ArcTrain::FDrive D = Drive(W).To(Arc::Now(W), ArcTrain::Notches[int32(To)]);
	FArcTrainOrder O;
	O.T0 = D.T0;
	O.D0 = D.D0;
	O.V0 = D.V0;
	O.Notch = To;
	G->TrainOrder = O;
}

EArcTrainNotch UArcTrain::Next(EArcTrainNotch Now)
{
	return Now == EArcTrainNotch::Cruise ? EArcTrainNotch::Full : Now == EArcTrainNotch::Full ? EArcTrainNotch::Slow : EArcTrainNotch::Cruise;
}

const TCHAR* UArcTrain::Verb(EArcTrainNotch To)
{
	return To == EArcTrainNotch::Full ? TEXT("Pleine vapeur") : To == EArcTrainNotch::Cruise ? TEXT("Vitesse normale") : TEXT("Freiner");
}

FVector UArcTrain::LeverSpot() { return FVector(ArcTrain::LeverX, ArcTrain::LeverY, ArcTrain::RoofZ); }

bool UArcTrain::AtLever(const AArcCharacterBase& C)
{
	return AArcArena::IsTrain() && Notch(&C) != EArcTrainNotch::Stop && C.GetFeetZ() > ArcTrain::RoofZ - 60.f && FVector::Dist2D(C.GetActorLocation(), LeverSpot()) < LeverReach;
}

USceneComponent* UArcTrain::Hook(USceneComponent* Under, const FVector& At, float Yaw)
{
	USceneComponent* H = NewObject<USceneComponent>(GetOwner());
	H->SetMobility(EComponentMobility::Movable);
	H->SetupAttachment(Under);
	H->SetRelativeLocationAndRotation(At, FRotator(0.f, Yaw, 0.f));
	H->RegisterComponent();
	return H;
}

UArcModel* UArcTrain::Car(const TCHAR* Model, float Y)
{
	UArcModel* M = UArcModel::Build(GetOwner(), Hook(this, FVector(0, Y, ArcTrain::RailZ), 90.f), Model, ArcTrain::Size);
	if (M)
	{
		Arc::SetColor(M->BodyMID, FLinearColor::White, 0.f);
		Cars.Add(M);
	}
	return M;
}

void UArcTrain::BuildCars()
{
	using namespace ArcTrain;
	AActor* Own = GetOwner();
	for (const FCar& C : Train)
	{
		const float Mid = C.Rear + C.Long * 0.5f, Deep = FMath::Max(30.f, C.Top);
		if (!Car(UTF8_TO_TCHAR(C.Model), Mid)) // pas encore importé : un bloc nu
			Arc::AddPart(Own, this, TEXT("Cube"), FVector(0, Mid, C.Top - Deep * 0.5f), FVector(HalfWide / 50.f, C.Long / 100.f, Deep / 100.f), FRotator::ZeroRotator, FLinearColor(0.25f, 0.12f, 0.07f));
	}
	Car(TEXT("train_tender"), TenderY);
	if (Cars.Num() > 0) TenderHook = Cars.Last()->GetAttachParent();
	Loco = Car(TEXT("train_locomotive"), LocoY);
	if (Loco) LocoHook = Loco->GetAttachParent();

	for (const FRise& R : Rises)
	{
		const float Mid = R.TopY - R.Dir * R.Long * 0.5f, High = R.Z1 - R.Z0;
		UArcModel* M = UArcModel::Build(Own, Hook(this, FVector(RampX, Mid, R.Z0), R.Dir * 90.f), UTF8_TO_TCHAR(R.Model), Size);
		if (!M) Arc::AddPart(Own, this, TEXT("Cube"), FVector(RampX, Mid, (R.Z0 + R.Z1) * 0.5f), FVector(RampHalf / 50.f, FMath::Sqrt(R.Long * R.Long + High * High) / 100.f, 0.1f),
			FRotator(0.f, 0.f, -R.Dir * FMath::RadiansToDegrees(FMath::Atan2(High, R.Long))), FLinearColor(0.3f, 0.2f, 0.12f));
	}
	// le vide entre deux wagons : une passerelle, à la hauteur du plus bas
	for (int32 i = 1; i < ArcTrain::Cars; ++i) UArcModel::Build(Own, Hook(this, FVector(0, Train[i].Rear - Gap * 0.5f, FMath::Min(Train[i - 1].Top, Train[i].Top)), 90.f), TEXT("train_passerelle"), Size);
	UArcModel::Build(Own, Hook(this, FVector(255, Rear1 + 90, 0), 180.f), TEXT("train_dynamite"), 1.f);
	Lever = UArcModel::Build(Own, Hook(this, LeverSpot(), 180.f), TEXT("train_levier"), 1.f);
	if (!Lever) Arc::AddPart(Own, this, TEXT("Cylinder"), LeverSpot() + FVector(0, 0, 55), FVector(0.25f, 0.25f, 1.1f), FRotator::ZeroRotator, FLinearColor(0.5f, 0.3f, 0.1f));

	for (int32 i = 0; i < MaxBoards; ++i)
	{
		USceneComponent* H = Hook(this, FVector(0, SignFar, RailZ), 90.f);
		SignHooks.Add(H);
		for (const TCHAR* Name : { TEXT("train_panneau_1"), TEXT("train_panneau_2") }) Signs.Add(UArcModel::Build(Own, H, Name, Size));
		H->SetHiddenInGame(true, true);
	}

	// la fumée de la cheminée : des boules de pâte qui grossissent, partent vers le fond et ne passent pas devant les toits
	UStaticMesh* Puff = UArcModel::Mesh(TEXT("train_volute"), TEXT("corps"));
	for (int32 i = 0; Puff && i < SmokePuffs; ++i)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Own);
		C->SetStaticMesh(Puff);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		UArcDeck::Simplify(C);
		C->SetupAttachment(this);
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(UArcModel::Clay(), C);
		Arc::SetColor(MID, FLinearColor(1.5f, 1.35f, 1.3f), 0.f);
		C->SetMaterial(0, MID);
		C->RegisterComponent();
		Smoke.Add(C);
	}
}

// ------------------------------------------------------------------------------------------------
// Le paysage : des dalles de 28 m, refaites l'une après l'autre quand elles arrivent devant
// ------------------------------------------------------------------------------------------------

UMaterialInstanceDynamic* UArcTrain::LandPaint(UObject* Outer)
{
	UMaterialInterface* Bent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Arc/Modeles/M_Desert.M_Desert"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Bent ? Bent : UArcModel::Clay(), Outer);
	Arc::SetColor(MID, FLinearColor::White, 0.f);
	LandPaints.Add(MID);
	return MID;
}

void UArcTrain::PutLot(const TCHAR* Model, int32 PerTile, int32 Slot, const FTransform& At, bool bShadow)
{
	const FName Key(Model);
	TObjectPtr<UInstancedStaticMeshComponent>& I = Lots.FindOrAdd(Key);
	if (!I)
	{
		UStaticMesh* Mesh = UArcModel::Mesh(Model, TEXT("corps"));
		if (!Mesh) { Lots.Remove(Key); return; }
		I = NewObject<UInstancedStaticMeshComponent>(GetOwner());
		I->SetStaticMesh(Mesh);
		I->SetMobility(EComponentMobility::Movable);
		I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		I->SetCastShadow(bShadow && !UArcDeck::IsFast());
		I->SetBoundsScale(1.6f); // la matière courbe le décor hors de ses bornes
		UArcDeck::Simplify(I);
		I->SetupAttachment(Land);
		I->SetMaterial(0, LandPaint(I));
		for (int32 k = 0; k < PerTile * Slots; ++k) I->AddInstance(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector));
		I->RegisterComponent();
	}
	int32& N = Used.FindOrAdd(Key);
	if (N < PerTile) I->UpdateInstanceTransform(Slot * PerTile + N++, At, false, true, true);
}

void UArcTrain::LayTile(int64 N, int32 Slot)
{
	using namespace ArcTrain;
	const float Mid = float(N - Epoch * Loop) * Tile;
	const int32 Here = Wrap(N), Gorge = Canyon(N);
	const FTransform Gone(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
	Used.Reset();
	// Along et Away : en mètres de modèle, depuis le milieu de la dalle ; les modèles regardent vers +Y
	auto Put = [&](const TCHAR* Model, int32 PerTile, bool bThere, float Along, float Away, float Up, const FRotator& Turn, float Scale, bool bShadow)
	{
		PutLot(Model, PerTile, Slot, bThere ? FTransform(Turn + FRotator(0.f, -90.f, 0.f), FVector(Away * Metre, Mid + Along * Metre, Up * Metre), FVector(Size * Scale)) : Gone, bShadow);
	};
	const FRotator Rail(0.f, 90.f, 0.f);
	const int32 Edge = Ledge(N);
	const EZone Zone = ZoneOf(N);
	Put(TEXT("desert_sol"), 1, Gorge == 0 && Edge == 0, 0.f, 0.f, 0.f, Rail, 1.f, false);
	Put(TEXT("desert_avant"), 1, Gorge == 0, 0.f, 0.f, 0.f, Rail, 1.f, false);
	static const TCHAR* Ledges[3] = { TEXT("desert_corniche_1"), TEXT("desert_corniche_2"), TEXT("desert_corniche_3") };
	for (int32 k = 0; k < 3; ++k) Put(Ledges[k], 1, Edge == k + 1, 0.f, 0.f, 0.f, Rail, 1.f, false);
	static const TCHAR* Gorges[CanyonLong] = { TEXT("desert_canyon_1"), TEXT("desert_canyon_2"), TEXT("desert_canyon_3"), TEXT("desert_canyon_4"), TEXT("desert_canyon_5") };
	for (int32 k = 0; k < CanyonLong; ++k) Put(Gorges[k], 1, Gorge == k + 1, 0.f, 0.f, 0.f, Rail, 1.f, false);
	for (int32 k = 0; k < 4; ++k) Put(TEXT("train_pont"), 4, Gorge != 0, -10.5f + 7.f * k, 0.f, 0.f, Rail, 1.f, true);
	for (int32 k = 0; k < 7; ++k) Put(TEXT("train_voie"), 7, true, (k - 3) * 4.f, 0.f, 0.f, Rail, 1.f, false);

	// au voyage suivant, les mêmes lieux, mais rien n'y est à la même place
	FRandomStream R(Plan * 31 + int32(N % 100000) * 977 + 5);
	const bool bSand = Gorge == 0, bCliff = Edge != 0;
	/** Une chose posée sur la terre de cette dalle. Rien dans les couloirs des chevaux (de 4,1 à 10,2 m de la voie), ni là où sera le quai. */
	auto Stand = [&](const TCHAR* Model, int32 PerTile, bool bThere, float Along, float Away, float Up, const FRotator& Turn, float Scale, bool bShadow)
	{
		const bool bQuay = bStation && Away > 3.f && Away < 19.f && FMath::Abs(double(N) * Tile + Along * Metre - StationAt) < QuayHalf + 350.f;
		Put(Model, PerTile, bThere && !bQuay && !(bCliff && Away > 10.9f), Along, Away, ArcTrain::Ground(Along, Away) + Up, Turn, Scale, bShadow);
	};
	auto Yaw = [&R] { return FRotator(0.f, R.FRandRange(0.f, 360.f), 0.f); };
	// peu de choses, mais à des distances bien séparées : le bord de la voie file, les buttes glissent à peine
	for (int32 k = 0; k < 2; ++k) Stand(TEXT("desert_poteau"), 2, bSand, -7.f + 14.f * k, 10.8f, 0.f, FRotator(0.f, 90.f + R.FRandRange(-5.f, 5.f), 0.f), 1.f, true);
	Stand(TEXT("desert_vautour"), 1, bSand && Here % 7 == 1, 7.f, 10.8f, 5.27f, FRotator(0.f, 180.f + R.FRandRange(-30.f, 30.f), 0.f), 1.3f, true);
	static const TCHAR* Cactus[] = { TEXT("desert_cactus_1"), TEXT("desert_cactus_2"), TEXT("desert_cactus_3") };
	static const TCHAR* Butte[] = { TEXT("desert_butte_1"), TEXT("desert_butte_2"), TEXT("desert_butte_3") };
	static const TCHAR* Rock[] = { TEXT("desert_rocher_1"), TEXT("desert_rocher_2"), TEXT("desert_rocher_3") };
	// une forêt de cactus, puis presque plus rien
	for (int32 i = 0; i < 12; ++i) Stand(Cactus[i % 3], 4, bSand && (Zone == EZone::Cactus ? i < 9 + Here % 4 : i == Here % 5), R.FRandRange(-13.f, 13.f), i < 5 ? R.FRandRange(11.f, 19.f) : R.FRandRange(18.f, 42.f), 0.f, FRotator(0.f, R.FRandRange(90.f, 270.f), 0.f), R.FRandRange(0.8f, Zone == EZone::Cactus ? 1.7f : 1.2f), true);
	for (int32 i = 0; i < 9; ++i) Stand(Rock[i % 3], 7, bSand && (i < 6 || Zone == EZone::Buttes), R.FRandRange(-13.f, 13.f), i % 3 == 2 ? R.FRandRange(-16.f, -11.f) : R.FRandRange(11.f, 34.f), 0.f, Yaw(), R.FRandRange(0.35f, Zone == EZone::Buttes ? 1.6f : 1.f), false);
	for (int32 i = 0; i < 12; ++i) Stand(Rock[i % 3], 7, bSand, R.FRandRange(-13.f, 13.f), (i % 2 ? 1.f : -1.f) * R.FRandRange(4.8f, 10.f), 0.f, Yaw(), R.FRandRange(0.1f, 0.2f), false); // des cailloux : ce sont eux qui filent
	// les buttes : au loin dans la plaine, avec des trous pour voir le ciel ; serrées et proches dans leur vallée ; debout au fond du canyon
	for (int32 i = 0; i < 3; ++i)
	{
		const bool bFar = i == Here % 3, bValley = Zone == EZone::Buttes;
		const float Along = R.FRandRange(-9.f, 9.f), Turned = R.FRandRange(0.f, 360.f), K = R.FRand();
		if (bCliff) Put(Butte[i], 1, Edge == 2 && bFar && Here % 2 == 0, Along, 44.f + 9.f * K, -26.5f, FRotator(0.f, Turned, 0.f), 1.5f + 0.5f * K, false);
		else if (bValley) Stand(Butte[i], 1, bSand && (bFar || i == (Here + 1) % 3), Along, bFar ? 38.f + 9.f * K : 23.f + 5.f * K, 0.f, FRotator(0.f, Turned, 0.f), bFar ? 1.4f + 0.6f * K : 0.7f + 0.35f * K, false);
		else Stand(Butte[i], 1, bSand && bFar && Here % 4 != 0, Along, 39.f + 8.f * K, 0.f, FRotator(0.f, Turned, 0.f), 1.f + 0.5f * K, false);
	}
	Stand(TEXT("desert_crane_vache"), 1, bSand && Here % 9 == 3, 4.f, -11.2f, 0.f, FRotator(0.f, 200.f, 0.f), 1.5f, false);
	Stand(TEXT("desert_virevoltant"), 1, bSand && Here % 4 == 2, R.FRandRange(-8.f, 8.f), Here % 8 == 2 ? -11.f : 10.9f, 0.f, Yaw(), 1.1f, true);
	for (const TCHAR* Model : { TEXT("brique_1x1"), TEXT("brique_2x2"), TEXT("brique_4x4"), TEXT("brique_4x8"), TEXT("desert_arche"), TEXT("desert_eolienne"), TEXT("desert_carcasse") })
	{
		const FLandmark* L = nullptr;
		for (const FLandmark& Each : Landmarks) if (Each.Tile == Here && FCString::Strcmp(UTF8_TO_TCHAR(Each.Model), Model) == 0) L = &Each;
		if (!L) Put(Model, 1, false, 0.f, 0.f, 0.f, Rail, 1.f, true);
		else if (L->bOnGround) Stand(Model, 1, true, L->Along, L->Away, L->Up, FRotator(L->Pitch, L->Yaw + 90.f, L->Roll), L->Scale, true);
		else Put(Model, 1, true, L->Along, L->Away, L->Up, FRotator(L->Pitch, L->Yaw + 90.f, L->Roll), L->Scale, true);
	}
}

void UArcTrain::MoveLand(double Dist)
{
	using namespace ArcTrain;
	if (!Land) return;
	const int64 First = int64(FMath::FloorToDouble(Dist / Tile + 0.5)) - 4;
	const int64 Trip = int64(FMath::FloorToDouble(Dist / (Tile * Loop)));
	if (Trip != Epoch)
	{
		Epoch = Trip; // compté depuis le départ du voyage : les nombres restent petits, donc précis
		for (int64& N : Laid) N = MIN_int64;
	}
	for (int64 N = First; N < First + Slots; ++N)
	{
		const int32 Slot = int32(((N % Slots) + Slots) % Slots);
		if (Laid[Slot] == N) continue;
		Laid[Slot] = N;
		LayTile(N, Slot);
	}
	Land->SetRelativeLocation(FVector(0, -(Dist - double(Epoch) * Tile * Loop), RailZ));

	const float Was = Way;
	Way = Bend(Dist);
	if (Way != Was)
	{
		for (UMaterialInstanceDynamic* P : LandPaints) if (P) P->SetScalarParameterValue(TEXT("Virage"), Way);
		if (Sun) Sun->SetRelativeRotation(FRotator(Sun->GetRelativeRotation().Pitch, SunYaw + SunSwing * Way, 0.f)); // les ombres tournent : c'est ce qui fait croire au virage
	}
	if (Rim) Rim->SetRelativeRotation(FRotator(0.f, Heading(Dist), 0.f));
	OnRail(LocoHook, LocoY);
	OnRail(TenderHook, TenderY);
}

void UArcTrain::OnRail(USceneComponent* H, float Y) const
{
	if (!H) return;
	float X0 = 0.f, Y0 = Y - 50.f, X1 = 0.f, Y1 = Y + 50.f;
	ArcTrain::Curve(Way, X0, Y0);
	ArcTrain::Curve(Way, X1, Y1);
	H->SetRelativeLocationAndRotation(FVector((X0 + X1) * 0.5f, (Y0 + Y1) * 0.5f, ArcTrain::RailZ), FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(Y1 - Y0, X1 - X0)), 0.f));
}

void UArcTrain::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const double Now = Arc::Now(this);
	const ArcTrain::FDrive D = Drive(this);
	const double Dist = D.DistAt(Now);
	const float V = D.SpeedAt(Now);
	MoveLand(Dist);
	MoveWheels(Now, Dist);
	MoveSmoke(Now, V / ArcTrain::Speed);
	MoveSigns(Now, Dist, V);
	MoveLever(DeltaTime);
}

void UArcTrain::MoveLever(float Dt)
{
	const EArcTrainNotch To = Notch(this);
	if (GetOwner()->GetNetMode() == NM_DedicatedServer) return;
	if (To != Heard)
	{
		const bool bBrake = To < Heard;
		Heard = To;
		const FVector Pipe(0.f, ArcTrain::LocoY, ArcTrain::RoofZ);
		if (!ArcSound::Cue2D(this, bBrake ? TEXT("train_frein") : TEXT("train_sifflet"))) ArcSound::Play2D(this, bBrake ? EArcSfx::Anvil : EArcSfx::Gong, 0.7f, bBrake ? 1.6f : 1.9f);
		if (!bBrake) AArcFx::Burst(GetWorld(), Pipe, 220.f, FLinearColor(0.9f, 0.85f, 0.8f));
	}
	if (!Lever) return;
	static constexpr float Lean[] = { -38.f, -22.f, 0.f, 30.f };
	LeverPitch = FMath::FInterpTo(LeverPitch, Lean[int32(To)], Dt, 9.f);
	Lever->Pose(TEXT("manche"), FRotator(LeverPitch, 0.f, 0.f));
}

void UArcTrain::MoveWheels(double Now, double Dist)
{
	auto Turn = [Dist](float Radius) { return float(FMath::Fmod(Dist / (Radius * ArcTrain::Metre), 2.0 * PI)); };
	// les roues du fond ne se voient pas : seules celles de devant tournent (roue_1, 3, 5, 7 : côté caméra)
	const float Small = Turn(0.44f);
	static const TCHAR* Wheels[] = { TEXT("roue_1"), TEXT("roue_3"), TEXT("roue_5"), TEXT("roue_7") };
	for (UArcModel* C : Cars)
	{
		if (!C || C == Loco) continue;
		for (const TCHAR* W : Wheels) C->Pose(W, FRotator(-FMath::RadiansToDegrees(Small), 0.f, 0.f));
	}
	if (!Loco) return;
	const float Big = Turn(0.82f);
	const FRotator Crank(-FMath::RadiansToDegrees(Big), 0.f, 0.f);
	Loco->Pose(TEXT("motrice_d1"), Crank);
	Loco->Pose(TEXT("motrice_d2"), Crank);
	Loco->Pose(TEXT("porteuse_d"), FRotator(-FMath::RadiansToDegrees(Turn(0.42f)), 0.f, 0.f));
	Loco->Pose(TEXT("bielle_d"), FRotator::ZeroRotator, FVector(22.f * FMath::Cos(Big), 0.f, 22.f - 22.f * FMath::Sin(Big)));
	Loco->Pose(TEXT("cloche"), FRotator(26.f * FMath::Sin(float(FMath::Fmod(Now, 600.0)) * 9.4f), 0.f, 0.f));
}

void UArcTrain::MoveSmoke(double Now, float Pace)
{
	float PipeX = 0.f, PipeY = ArcTrain::LocoY + 1.98f * ArcTrain::Metre;
	ArcTrain::Curve(Way, PipeX, PipeY);
	const FVector Pipe(PipeX, PipeY, ArcTrain::RailZ + 5.f * ArcTrain::Metre);
	for (int32 i = 0; i < Smoke.Num(); ++i)
	{
		const double Age = FMath::Fmod(Now + i * SmokeLife / SmokePuffs, SmokeLife);
		const float T = float(Age / SmokeLife);
		const float Side = 60.f * FMath::Sin(i * 2.4f);
		Smoke[i]->SetRelativeLocation(Pipe + FVector(1500.f * T * T + 250.f * T + Side * T, -1900.f * Pace * T, (820.f - 400.f * Pace) * T));
		Smoke[i]->SetRelativeRotation(FRotator(0.f, i * 77.f + 90.f * T, 0.f));
		Smoke[i]->SetRelativeScale3D(FVector(FMath::Max(0.02f, 2.f * FMath::Sin(PI * FMath::Pow(T, 0.6f)))));
	}
}

void UArcTrain::MoveSigns(double Now, double Dist, float V)
{
	using namespace ArcTrain;
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	const int64 First = int64(FMath::FloorToDouble((Dist - SignFar) / SignEvery));
	for (int64 K = First; K <= First + 2; ++K)
	{
		const FSign S = Sign(K, uint32(Plan));
		const float Y = float(S.At - Dist);
		FBoard& B = Boards[K & 1];
		if (!S.bThere || Y < -SignFar || (Y > SignFar && !Warns(S, Dist, V))) continue;
		if (B.K != K)
		{
			B = FBoard();
			B.K = K;
			B.LastY = Y;
		}
		if (!B.bWarned && Warns(S, Dist, V))
		{
			B.bWarned = true;
			// arrivé en retard, ou aucun combat : celui-ci passera sans rien faire
			B.bArmed = Y > HalfLong + (SignWarn - 0.5f) * V && V > 0.2f * Speed && G && (G->Phase == EArcPhase::Fight || G->Phase == EArcPhase::Boss);
			if (B.bArmed && GetOwner()->GetNetMode() != NM_DedicatedServer)
			{
				for (const FCar& C : Train) if (C.Top >= RoofZ)
					AArcFx::TelegraphLine(GetWorld(), FVector(S.Side * SignX, C.Rear + C.Long, RoofZ + 6.f), FVector(S.Side * SignX, C.Rear, RoofZ + 6.f), 2.f * SignHalf - 40.f, (Y - C.Rear) / V);
				ArcSound::Play2D(this, EArcSfx::Warn, 0.8f);
			}
		}
		const int32 Slot = int32(K & 1);
		if (SignHooks.IsValidIndex(Slot))
		{
			const bool bShow = B.bArmed;
			USceneComponent* H = SignHooks[Slot];
			OnRail(H, Y);
			for (int32 Look = 0; Look < 2; ++Look)
			{
				UArcModel* M = Signs[Slot * 2 + Look];
				if (!M) continue;
				M->SetHiddenInGame(!bShow || Look + 1 != S.Look, true);
				// l'enseigne glisse le long de son bras, au-dessus du côté qu'elle balaie ; elle se balance quand elle a frappé
				const float Since = float(Now - B.HitAt);
				const float Swing = Since < 2.f ? 38.f * FMath::Exp(-2.2f * Since) * FMath::Cos(9.f * Since) : 3.f * FMath::Sin(float(FMath::Fmod(Now, 600.0)) * 5.f);
				M->Pose(TEXT("enseigne"), FRotator(Swing, 0.f, 0.f), FVector(0.f, -S.Side * SignX / Size, 0.f));
			}
			H->SetHiddenInGame(!bShow, false);
		}
		if (B.bArmed && GetWorld()->GetNetMode() != NM_Client)
		{
			for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
			{
				if (It->IsDead()) continue;
				const FVector L = It->GetActorLocation();
				if (!Hits(S, B.LastY, Y, float(L.X), float(L.Y), It->GetFeetZ())) continue;
				const double* Before = Struck.Find(*It);
				if (Before && Now - *Before < 2.0) continue; // projeté vers l'arrière, il ne doit pas être repris par le même
				Struck.Add(*It, Now);
				Strike(S.Side, **It);
				B.HitAt = Now;
			}
		}
		B.LastY = Y;
	}
}

void UArcTrain::Strike(int32 Side, AArcCharacterBase& C)
{
	const FVector L = C.GetActorLocation();
	const bool bHero = C.GetTeam() == EArcTeam::Heroes;
	FArcHit H;
	H.Damage = C.GetMaxHealth() * (bHero ? SignHero : C.bBoss ? SignBoss : SignFoe);
	H.bHeavy = true;
	H.From = L + FVector(Side * 60.f, 300.f, 0.f); // vers l'arrière du train, et un peu vers le côté libre du toit
	if (!bHero) H.Blast = SignFling;
	if (C.ReceiveHit(H, nullptr) <= 0.f && bHero) return; // une roulade au bon moment : le panneau passe au-dessus
	if (bHero && !C.IsDead()) C.LaunchCharacter(FVector(-Side * 200.f, -900.f, 260.f), true, true);
	if (AArcGameState* G = GetWorld()->GetGameState<AArcGameState>())
	{
		G->MulticastSound(EArcSfx::HitHeavy, L, 1.f, false);
		G->MulticastText(L + FVector(0, 0, 150), bHero ? TEXT("Bong !") : TEXT("BONG !"), FLinearColor(1.f, 0.82f, 0.4f), !bHero);
	}
}
