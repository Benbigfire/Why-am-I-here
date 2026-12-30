#include "ArcTrain.h"
#include "Arcanes.h"
#include "ArcCharacterBase.h"
#include "ArcDeck.h"
#include "ArcEncre.h"
#include "ArcFx.h"
#include "ArcArena.h"
#include "ArcBandits.h"
#include "ArcCasse.h"
#include "ArcCine.h"
#include "ArcGameState.h"
#include "ArcGens.h"
#include "ArcHero.h"
#include "ArcModel.h"
#include "ArcRideCore.h"
#include "ArcShop.h"
#include "ArcSound.h"
#include "ArcTrainCore.h"
#include "ArcTypes.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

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
	T->Reach = UArcDeck::IsFast() ? ArcTrain::ReachLight : ArcTrain::ReachFar;
	if (Arena->GetNetMode() == NM_DedicatedServer) return T; // les coups seulement
	// les bandits et leurs chevaux arrivent plusieurs à la fois : chargés d'avance, pendant le plan d'ouverture, ils ne figent pas l'image
	for (const TCHAR* Name : { TEXT("bandit_revolver"), TEXT("bandit_revolver_selle"), TEXT("bandit_fusil"), TEXT("bandit_fusil_selle"), TEXT("bandit_dynamite"), TEXT("bandit_dynamite_selle"),
		TEXT("cheval_bai"), TEXT("cheval_creme"), TEXT("cheval_noir"), TEXT("western_chariot") }) T->Ready.Add(UArcModel::Preload(Name));
	T->Land = T->Hook(T, FVector(0, 0, ArcTrain::RailZ), 0.f);
	if (const AArcArena* A = Cast<AArcArena>(Arena)) T->Sun = A->GetSun(); // pas le contre-jour
	if (T->Sun) T->SunYaw = float(T->Sun->GetRelativeRotation().Yaw);
	T->BuildCars();
	UArcGens::Coach(Arena, T->Berths[ArcTrain::CoachCar - 1], T->BerthY[ArcTrain::CoachCar - 1]);
	T->Rim = T->Hook(T, FVector(0, 0, ArcTrain::RimZ), 0.f); // l'horizon est plus bas que la voie : elle longe un plateau
	if (UArcModel* Sky = UArcModel::Build(Arena, T->Rim, TEXT("desert_ciel"), ArcTrain::RimSize))
	{
		if (UStaticMeshComponent* Ring = Sky->Piece(TEXT("corps")))
		{
			Ring->SetCastShadow(false); // il cacherait le soleil
			// sans la matière, l'anneau garde ses couleurs d'avant
			if (UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Arc/Fonds/M_Ciel.M_Ciel"), nullptr, LOAD_NoWarn | LOAD_Quiet))
			{
				T->SkyPaint = UMaterialInstanceDynamic::Create(Paint, Ring);
				for (int32 i = 0; i < Ring->GetNumMaterials(); ++i) Ring->SetMaterial(i, T->SkyPaint);
			}
		}
	}
	T->BuildFonds();
	T->BuildRush();
	T->MoveFocus(0.f);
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
		D.Hold = G->TrainOrder.Hold;
		if (G->TrainOrder.bStation) D.Slow = ArcTrain::StationBrake;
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
	G->TrainOrder.T0 = G->TrainOrder.Began = Arc::Now(W);
	G->TrainOrder.D0 = ArcTrain::StartAt;
}

void UArcTrain::Order(UWorld* W, EArcTrainNotch To)
{
	AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	if (!G || !G->HasAuthority() || G->TrainOrder.Notch == To) return;
	const ArcTrain::FDrive D = Drive(W).To(Arc::Now(W), ArcTrain::Notches[int32(To)]);
	FArcTrainOrder O = G->TrainOrder; // l'heure du départ et la dernière gare restent
	O.T0 = D.T0;
	O.D0 = D.D0;
	O.V0 = D.V0;
	O.Notch = To;
	O.Hold = 0.f;
	O.bStation = false;
	G->TrainOrder = O;
}

void UArcTrain::OrderStation(UWorld* W, float GroupY)
{
	Order(W, EArcTrainNotch::Stop);
	AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	if (!G || !G->HasAuthority()) return;
	FArcTrainOrder O = G->TrainOrder;
	O.V0 = ArcTrain::Speed; // à un cheveu près, il y est déjà
	O.bStation = true;
	O.QuayY = ArcTrain::QuayAt(GroupY);
	O.Hold = ArcTrain::HoldFor(O.D0, O.QuayY);
	O.StationAt = O.D0 + double(ArcTrain::Speed) * O.Hold + ArcTrain::BrakeLong + O.QuayY;
	G->TrainOrder = O;
}

bool UArcTrain::InStation(const UObject* WorldContext)
{
	const UWorld* W = WorldContext ? WorldContext->GetWorld() : nullptr;
	const AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	return G && AArcArena::IsTrain() && G->TrainOrder.bStation && Arc::Now(W) >= Drive(W).Settled();
}

float UArcTrain::Showing(const UObject* WorldContext)
{
	const UWorld* W = WorldContext ? WorldContext->GetWorld() : nullptr;
	const AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	return G && AArcArena::IsTrain() && G->TrainOrder.bStation ? ArcTrain::Showing(Arc::Now(W) - Drive(W).Settled()) : 0.f;
}

float UArcTrain::Opening(const UObject* WorldContext)
{
	const UWorld* W = WorldContext ? WorldContext->GetWorld() : nullptr;
	const AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	return G && AArcArena::IsTrain() ? ArcTrain::Opening(Arc::Now(W) - G->TrainOrder.Began) : 0.f;
}

EArcTrainNotch UArcTrain::Next(EArcTrainNotch Now)
{
	return Now == EArcTrainNotch::Cruise ? EArcTrainNotch::Full : Now == EArcTrainNotch::Full ? EArcTrainNotch::Slow : EArcTrainNotch::Cruise;
}

const TCHAR* UArcTrain::Verb(EArcTrainNotch To)
{
	return To == EArcTrainNotch::Full ? TEXT("Pleine vapeur") : To == EArcTrainNotch::Cruise ? TEXT("Vitesse normale") : TEXT("Freiner");
}

FVector UArcTrain::LeverSpot() { return FVector(ArcTrain::LeverX, ArcTrain::LeverY, ArcTrain::LeverZ); }

bool UArcTrain::AtLever(const AArcCharacterBase& C)
{
	return AArcArena::IsTrain() && Notch(&C) != EArcTrainNotch::Stop && FMath::Abs(C.GetFeetZ() - ArcTrain::LeverZ) < 90.f && FVector::Dist2D(C.GetActorLocation(), LeverSpot()) < LeverReach;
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

USceneComponent* UArcTrain::Berth(float Y)
{
	USceneComponent* H = Hook(this, FVector(0, Y, 0), 0.f);
	Berths.Add(H);
	BerthY.Add(Y);
	return H;
}

UArcModel* UArcTrain::Car(const TCHAR* Model, USceneComponent* Under)
{
	UArcModel* M = UArcModel::Build(GetOwner(), Hook(Under, FVector(0, 0, ArcTrain::RailZ), 90.f), Model, ArcTrain::Size);
	if (M) Arc::SetColor(M->BodyMID, FLinearColor::White, 0.f);
	Cars.Add(M); // vide si le modèle manque : le numéro reste celui du wagon
	return M;
}

void UArcTrain::BuildCars()
{
	using namespace ArcTrain;
	AActor* Own = GetOwner();
	// tout ce qu'un wagon porte est accroché à lui : loin de l'image, il suit la voie qui tourne
	for (const FCar& C : Train)
	{
		const float Mid = C.Rear + C.Long * 0.5f, Deep = FMath::Max(30.f, C.Top);
		USceneComponent* H = Berth(Mid);
		if (Car(UTF8_TO_TCHAR(C.Model), H)) continue;
		// pas encore importé : un bloc nu
		Arc::AddPart(Own, H, TEXT("Cube"), FVector(0, 0, C.Top - Deep * 0.5f), FVector(HalfWide / 50.f, C.Long / 100.f, Deep / 100.f), FRotator::ZeroRotator, FLinearColor(0.25f, 0.12f, 0.07f));
		if (C.bDeck) Arc::AddPart(Own, H, TEXT("Cube"), FVector((DeckX + HalfWide) * 0.5f, 0, RoofZ - DeckThick * 0.5f), FVector((HalfWide - DeckX) / 100.f, C.Long / 100.f, DeckThick / 100.f), FRotator::ZeroRotator, FLinearColor(0.2f, 0.14f, 0.09f));
	}
	Car(TEXT("train_tender"), Berth(TenderY));
	Loco = Car(TEXT("train_locomotive"), Berth(LocoY));

	for (const FRise& R : Rises)
	{
		const float Mid = R.TopY - R.Dir * R.Long * 0.5f, High = R.Z1 - R.Z0;
		const int32 On = CarAt(Mid);
		const float Y = Mid - BerthY[On];
		UArcModel* M = UArcModel::Build(Own, Hook(Berths[On], FVector(R.X, Y, R.Z0), R.Dir * 90.f), UTF8_TO_TCHAR(R.Model), Size);
		if (!M) Arc::AddPart(Own, Berths[On], TEXT("Cube"), FVector(R.X, Y, (R.Z0 + R.Z1) * 0.5f), FVector(RampHalf / 50.f, FMath::Sqrt(R.Long * R.Long + High * High) / 100.f, 0.1f),
			FRotator(0.f, 0.f, -R.Dir * FMath::RadiansToDegrees(FMath::Atan2(High, R.Long))), FLinearColor(0.3f, 0.2f, 0.12f));
	}
	for (int32 i = 1; i < ArcTrain::Cars; ++i)
	{
		// le vide entre deux wagons : une passerelle à la hauteur du plus bas, et une autre là-haut quand l'étage continue
		const FCar& A = Train[i - 1];
		const FCar& B = Train[i];
		const float Y = B.Rear - Gap * 0.5f - BerthY[i];
		UArcModel::Build(Own, Hook(Berths[i], FVector(0, Y, FMath::Min(A.Top, B.Top)), 90.f), TEXT("train_passerelle"), Size);
		if (A.High() && B.High() && (A.bDeck || B.bDeck)) UArcModel::Build(Own, Hook(Berths[i], FVector((DeckX + HalfWide) * 0.5f, Y, RoofZ), 90.f), TEXT("train_passerelle"), Size * 0.75f);
	}
	UArcModel::Build(Own, Hook(Berths[0], FVector(-400.f, Rear(1) + 90.f - BerthY[0], 0), 180.f), TEXT("train_dynamite"), 1.f);
	USceneComponent* Cab = Berths[ArcTrain::Cars - 1];
	const FVector LeverAt = LeverSpot() - FVector(0, BerthY[ArcTrain::Cars - 1], 0);
	Lever = UArcModel::Build(Own, Hook(Cab, LeverAt, 180.f), TEXT("train_levier"), 1.f);
	if (!Lever) Arc::AddPart(Own, Cab, TEXT("Cylinder"), LeverAt + FVector(0, 0, 55), FVector(0.25f, 0.25f, 1.1f), FRotator::ZeroRotator, FLinearColor(0.5f, 0.3f, 0.1f));

	// la gare : une seule, cachée, qu'on place sur la voie à chaque arrêt
	StationHook = Hook(this, FVector::ZeroVector, 0.f);
	if (!UArcModel::Build(Own, Hook(StationHook, FVector(HalfWide, 0, RailZ), 90.f), TEXT("gare_quai"), Size))
		Arc::AddPart(Own, StationHook, TEXT("Cube"), FVector(HalfWide + QuayDeep * 0.5f, 0, -20.f), FVector(QuayDeep / 100.f, QuayHalf / 50.f, 0.4f), FRotator::ZeroRotator, FLinearColor(0.25f, 0.16f, 0.1f));
	UArcModel::Build(Own, Hook(StationHook, FVector(HalfWide + QuayDeep + 10.f, 0, 0), 180.f), TEXT("western_grande_gare"), 1.f); // la même qu'au village
	Carpet = Hook(this, FVector(HalfWide, 0, 0), 90.f);
	UArcModel::Build(Own, Carpet, TEXT("gare_tapis"), Size);
	Carpet->SetVisibility(false, true);
	CallHook = Hook(this, FVector::ZeroVector, 0.f);
	UArcModel::Build(Own, Hook(CallHook, FVector(HalfWide + 190.f, 0, RailZ), 90.f), TEXT("gare_annonce"), Size);
	for (USceneComponent* H : { StationHook.Get(), CallHook.Get() }) H->SetVisibility(false, true);

	for (int32 i = 0; i < MaxBoards; ++i)
	{
		USceneComponent* H = Hook(this, FVector(0, SignFar, RailZ), 0.f);
		USceneComponent* Turned = Hook(H, FVector::ZeroVector, 90.f);
		SignHooks.Add(H);
		for (const TCHAR* Name : { TEXT("train_panneau_1"), TEXT("train_panneau_2") }) Signs.Add(UArcModel::Build(Own, Turned, Name, Size));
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
	UMaterialInterface* Bent = ArcEncre::On() ? LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Arc/BD/M_DesertBD.M_DesertBD"), nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
	if (!Bent) Bent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Arc/Modeles/M_Desert.M_Desert"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Bent ? Bent : UArcModel::Clay(), Outer);
	Arc::SetColor(MID, FLinearColor::White, 0.f);
	MID->SetScalarParameterValue(TEXT("VoileAvant"), Reach.Front() - ArcTrain::VeilEdge);
	MID->SetScalarParameterValue(TEXT("VoileArriere"), Reach.Rear() - ArcTrain::VeilEdge);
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
		if (bWide) WidenMesh(Mesh);
		I->SetStaticMesh(Mesh);
		I->SetMobility(EComponentMobility::Movable);
		I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		I->SetCastShadow(bShadow && !UArcDeck::IsFast());
		I->SetBoundsScale(1.6f); // la matière courbe le décor hors de ses bornes
		UArcDeck::Simplify(I);
		I->SetupAttachment(Land);
		I->SetMaterial(0, LandPaint(I));
		for (int32 k = 0; k < PerTile * Reach.Slots; ++k) I->AddInstance(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector));
		I->RegisterComponent();
	}
	int32& N = Used.FindOrAdd(Key);
	if (N < PerTile) I->UpdateInstanceTransform(Slot * PerTile + N++, At, false, true, true);
}

void UArcTrain::WidenMesh(UStaticMesh* Mesh)
{
	if (!Mesh || TrueBounds.Contains(Mesh)) return;
	const FVector More(9500.f);
	TrueBounds.Add(Mesh, MakeTuple(FVector(Mesh->GetPositiveBoundsExtension()), FVector(Mesh->GetNegativeBoundsExtension())));
	Mesh->SetPositiveBoundsExtension(Mesh->GetPositiveBoundsExtension() + More);
	Mesh->SetNegativeBoundsExtension(Mesh->GetNegativeBoundsExtension() + More);
	Mesh->CalculateExtendedBounds();
}

void UArcTrain::ShowWide(bool bOn)
{
	if (bOn == bWide) return;
	bWide = bOn;
	// Unreal décide si une chose est à l'image d'après sa place sur la voie droite. Dans un virage vu de loin, les rails et les poteaux disparaissaient donc à plus de 200 m :
	// le temps du plan large, on lui donne des bornes assez grandes pour contenir la courbe. En jeu, les vraies bornes reviennent : rien de caché n'est dessiné pour rien.
	if (bOn) for (const auto& L : Lots) { if (L.Value) WidenMesh(L.Value->GetStaticMesh()); }
	else
	{
		for (const auto& B : TrueBounds) if (UStaticMesh* Mesh = B.Key)
		{
			Mesh->SetPositiveBoundsExtension(B.Value.Key);
			Mesh->SetNegativeBoundsExtension(B.Value.Value);
			Mesh->CalculateExtendedBounds();
		}
		TrueBounds.Reset();
	}
	for (const auto& L : Lots) if (L.Value)
	{
		L.Value->UpdateBounds();
		L.Value->MarkRenderStateDirty();
	}
}

void UArcTrain::OnUnregister()
{
	ShowWide(false); // les modèles servent aussi ailleurs : ils ne gardent pas ces bornes
	Super::OnUnregister();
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
	const bool bStation = StationAt >= 0.0;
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
	for (int32 i = 0; i < 12; ++i) Stand(Cactus[i % 3], 4, bSand && (Zone == EZone::Cactus ? i < 9 + Here % 4 : i == Here % 5), R.FRandRange(-13.f, 13.f), i < 5 ? R.FRandRange(11.f, 19.f) : R.FRandRange(17.f, 22.f), 0.f, FRotator(0.f, R.FRandRange(90.f, 270.f), 0.f), R.FRandRange(0.8f, Zone == EZone::Cactus ? 1.7f : 1.2f), true);
	for (int32 i = 0; i < 9; ++i) Stand(Rock[i % 3], 7, bSand && (i < 6 || Zone == EZone::Buttes), R.FRandRange(-13.f, 13.f), i % 3 == 2 ? R.FRandRange(-16.f, -11.f) : R.FRandRange(11.f, 21.5f), 0.f, Yaw(), R.FRandRange(0.35f, Zone == EZone::Buttes ? 1.6f : 1.f), false);
	for (int32 i = 0; i < 12; ++i) Stand(Rock[i % 3], 7, bSand, R.FRandRange(-13.f, 13.f), (i % 2 ? 1.f : -1.f) * R.FRandRange(4.8f, 10.f), 0.f, Yaw(), R.FRandRange(0.1f, 0.2f), false); // des cailloux : ce sont eux qui filent
	// au bord du plateau, dans leur vallée, une petite butte une dalle sur deux ; les grandes sont peintes, plus loin (Fonds)
	for (int32 i = 0; i < 3; ++i)
	{
		const float Along = R.FRandRange(-6.f, 6.f), Turned = R.FRandRange(0.f, 360.f), K = R.FRand();
		Stand(Butte[i], 1, bSand && Zone == EZone::Buttes && Here % 2 == 0 && i == Here / 2 % 3, Along, 18.5f + 2.f * K, 0.f, FRotator(0.f, Turned, 0.f), 0.42f + 0.2f * K, false);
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

void UArcTrain::BuildFonds()
{
	UMaterialInterface* Flat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Arc/Fonds/M_Fond.M_Fond"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Flat) { UE_LOG(LogArcanes, Warning, TEXT("Train : pas de vallee, lancer Art/importer_fonds.py")); return; }
	for (const ArcTrain::FFond& F : ArcTrain::Fonds)
	{
		const FString Name = UTF8_TO_TCHAR(F.Image);
		UTexture2D* Image = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Arc/Fonds/%s.%s"), *Name, *Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
		UMaterialInstanceDynamic* MID = Image ? UMaterialInstanceDynamic::Create(Flat, this) : nullptr;
		UProceduralMeshComponent* C = nullptr;
		if (MID)
		{
			const int32 Rank = Fonds.Num();
			const bool bRing = Rank < ArcTrain::NumRings; // nuages et montagnes font le tour de l'horizon ; le reste longe la voie et la suit
			const float High = bRing ? ArcTrain::RingZ(Rank, F.High) : F.High, Low = bRing ? ArcTrain::RingZ(Rank, F.Low) : F.Low;
			MID->SetTextureParameterValue(TEXT("Image"), Image);
			MID->SetScalarParameterValue(TEXT("Long"), F.Long);
			MID->SetScalarParameterValue(TEXT("Haut"), High);
			MID->SetScalarParameterValue(TEXT("Bas"), Low);
			if (bRing)
			{
				MID->SetScalarParameterValue(TEXT("Rond"), float(ArcTrain::RingTurns));
				if (Rank > 0) // le pied des montagnes se perd dans la brume, là où la terre finit ; les nuages restent nets
				{
					MID->SetScalarParameterValue(TEXT("PiedHaut"), ArcTrain::FootHigh);
					MID->SetScalarParameterValue(TEXT("PiedBas"), ArcTrain::FootLow);
				}
				const float Round = ArcTrain::RingAt[Rank];
				C = AddFond(ArcTrain::RingSides, 1, [&](int32 U, int32 V)
				{
					const float A = 2.f * PI * float(U) / float(ArcTrain::RingSides);
					return FVector(-Round * FMath::Cos(A), -Round * FMath::Sin(A), V ? High : Low); // le raccord est dans le dos de la caméra
				}, MID);
			}
			else
			{
				MID->SetScalarParameterValue(TEXT("Bord"), ArcTrain::FondEdge);
				MID->SetScalarParameterValue(TEXT("VoileAvant"), Reach.Front() - ArcTrain::VeilEdge); // la vallée peinte se perd dans la même brume que la terre
				MID->SetScalarParameterValue(TEXT("VoileArriere"), Reach.Rear() - ArcTrain::VeilEdge);
				const float Back = -Reach.Rear();
				C = AddFond(FMath::CeilToInt32((Reach.Front() + Reach.Rear()) / ArcTrain::FondStep), 1, [&](int32 U, int32 V) { return FVector(F.X, Back + float(U) * ArcTrain::FondStep, V ? High : Low); }, MID);
			}
		}
		Fonds.Add(C); // vide si l'image manque : le numéro reste le même
		FondPaints.Add(MID);
	}
	if (UMaterialInterface* Sand = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Arc/Fonds/M_Plaine.M_Plaine"), nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		PlainPaint = UMaterialInstanceDynamic::Create(Sand, this);
		PlainPaint->SetScalarParameterValue(TEXT("Pres"), ArcTrain::PlainNear);
		PlainPaint->SetScalarParameterValue(TEXT("Loin"), ArcTrain::PlainFar);
		// un demi-disque, coupé tout droit derrière les falaises
		const float Wide = FMath::Acos(ArcTrain::PlainFrom / ArcTrain::PlainFar);
		Plain = AddFond(48, 6, [&](int32 U, int32 V)
		{
			const float A = Wide * (float(U) / 24.f - 1.f), Near = ArcTrain::PlainFrom / FMath::Cos(A), R = FMath::Lerp(Near, ArcTrain::PlainFar, float(V) / 6.f);
			return FVector(R * FMath::Cos(A), R * FMath::Sin(A), ArcTrain::PlainZ);
		}, PlainPaint);
	}
}

UProceduralMeshComponent* UArcTrain::AddFond(int32 Nu, int32 Nv, TFunctionRef<FVector(int32, int32)> At, UMaterialInterface* Look)
{
	TArray<FVector> Points, Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	TArray<FProcMeshTangent> Tangents;
	TArray<int32> Faces;
	for (int32 V = 0; V <= Nv; ++V) for (int32 U = 0; U <= Nu; ++U)
	{
		Points.Add(At(U, V));
		Normals.Add(FVector::UpVector);
		UVs.Add(FVector2D(float(U) / float(Nu), float(V) / float(Nv)));
	}
	for (int32 V = 0; V < Nv; ++V) for (int32 U = 0; U < Nu; ++U)
	{
		const int32 A = V * (Nu + 1) + U, B = A + Nu + 1;
		Faces.Append({ A, B, A + 1, A + 1, B, B + 1 });
	}
	UProceduralMeshComponent* C = NewObject<UProceduralMeshComponent>(GetOwner());
	C->SetupAttachment(this);
	C->SetMobility(EComponentMobility::Movable);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	C->SetCastShadow(false);
	C->SetAffectDistanceFieldLighting(false);
	C->bAffectDynamicIndirectLighting = false;
	C->SetBoundsScale(3.f); // la matière la courbe hors de ses bornes
	C->RegisterComponent();
	C->CreateMeshSection_LinearColor(0, Points, Faces, Normals, UVs, Colors, Tangents, false, false);
	C->SetMaterial(0, Look);
	return C;
}

void UArcTrain::MoveFonds(double Dist)
{
	if (SkyPaint) SkyPaint->SetVectorParameterValue(TEXT("Soleil"), FLinearColor(ArcTrain::SunSide - ArcTrain::SunSlide * Way, ArcTrain::SunUp, ArcTrain::SunSize, 0.f)); // il glisse un peu dans les virages, sans jamais quitter l'image
	for (int32 i = 0; i < Fonds.Num(); ++i)
	{
		if (!Fonds[i] || !FondPaints[i]) continue;
		Fonds[i]->SetRelativeLocation(FVector(0, Focus, 0));
		FondPaints[i]->SetScalarParameterValue(TEXT("Foyer"), Focus);
		if (i >= ArcTrain::NumRings) FondPaints[i]->SetScalarParameterValue(TEXT("Virage"), Way);
		FondPaints[i]->SetScalarParameterValue(TEXT("Plat"), Plat - 3.f);
		FondPaints[i]->SetScalarParameterValue(TEXT("Glisse"), ArcTrain::FondAt(i, Dist, Focus));
	}
	if (Plain && PlainPaint)
	{
		Plain->SetRelativeLocation(FVector(0, Focus, 0));
		PlainPaint->SetScalarParameterValue(TEXT("Foyer"), Focus);
		PlainPaint->SetScalarParameterValue(TEXT("Glisse"), float(ArcTrain::PlainRate * Dist));
	}
}

void UArcTrain::BuildRush()
{
	struct FLot { const TCHAR* Model; int32 Num; FLinearColor Color; };
	const FLot All[] = { { TEXT("train_volute"), ArcTrain::NumPlumeWide, FLinearColor(1.5f, 1.35f, 1.3f) }, { TEXT("train_volute"), ArcTrain::NumDust, FLinearColor(1.35f, 0.72f, 0.4f) }, { TEXT("desert_rocher_1"), ArcTrain::NumGrit, FLinearColor::White } };
	for (const FLot& L : All)
	{
		UStaticMesh* Mesh = UArcModel::Mesh(L.Model, TEXT("corps"));
		UInstancedStaticMeshComponent* I = nullptr;
		if (Mesh)
		{
			I = NewObject<UInstancedStaticMeshComponent>(GetOwner());
			I->SetStaticMesh(Mesh);
			I->SetMobility(EComponentMobility::Movable);
			I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			I->SetCastShadow(false);
			UArcDeck::Simplify(I);
			I->SetupAttachment(this);
			UMaterialInstanceDynamic* MID = LandPaint(I); // elle se courbe avec la voie
			Arc::SetColor(MID, L.Color, 0.f);
			I->SetMaterial(0, MID);
			for (int32 k = 0; k < L.Num; ++k) I->AddInstance(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector));
			I->RegisterComponent();
		}
		Rush.Add(I);
	}
}

void UArcTrain::MoveRush(double Dist, float Pace)
{
	const bool bStill = Pace < 0.02f; // à quai, plus rien ne vole : on les range une fois, puis on n'y touche plus
	if (bStill && bRushed) return;
	bRushed = bStill;
	const float Chimney = ArcTrain::AlongCurve(Way, ArcTrain::PipeY, Focus, Plat);
	for (int32 k = 0; k < Rush.Num(); ++k)
	{
		UInstancedStaticMeshComponent* I = Rush[k];
		if (!I) continue;
		RushAt.Reset();
		for (int32 i = 0; i < I->GetInstanceCount(); ++i)
		{
			const int32 Plumes = bWide ? ArcTrain::NumPlumeWide : ArcTrain::NumPlume; // de loin, on voit tout le panache
			if (k == 0 && i >= Plumes) { RushAt.Emplace(FRotator::ZeroRotator, FVector::ZeroVector, FVector::ZeroVector); continue; }
			ArcTrain::FPuff P = k == 0 ? ArcTrain::Plume(i, Dist, Focus, Pace, Plumes, Chimney) : k == 1 ? ArcTrain::Dust(i, Dist, Focus, Pace) : ArcTrain::Grit(i, Dist, Focus, Pace);
			const bool bOver = k > 0 && ArcTrain::GorgeAt(Dist + P.Y, P.X) > 60.f; // au-dessus du vide, ni poussière ni cailloux
			ArcTrain::Curve(Way, P.X, P.Y, Focus, Plat); // le panache suit la voie qui tourne
			const float Tall = k == 0 ? 0.8f : 1.f, Drawn = k == 0 ? 1.35f : 1.f; // la fumée s'étire dans le sens de la marche
			RushAt.Emplace(k == 0 ? FRotator(P.Yaw * 0.2f, 0.f, 0.f) : FRotator(0.f, P.Yaw, 0.f), FVector(P.X, P.Y, P.Z), bStill || bOver ? FVector::ZeroVector : FVector(P.Scale, P.Scale * Drawn, P.Scale * Tall));
		}
		I->BatchUpdateInstancesTransforms(0, RushAt, false, true, true);
	}
}

void UArcTrain::MoveLand(double Dist)
{
	using namespace ArcTrain;
	if (!Land) return;
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (G && G->TrainOrder.StationAt != StationAt)
	{
		// une gare à venir : on libère sa place, bien avant qu'elle soit en vue
		const double Old = StationAt;
		StationAt = G->TrainOrder.StationAt;
		for (int64& N : Laid) for (const double At : { Old, StationAt })
			if (N != MIN_int64 && At >= 0.0 && FMath::Abs(double(N) * Tile - At) < QuayHalf + 350.f + Tile) { N = MIN_int64; break; }
	}
	const int64 First = int64(FMath::FloorToDouble((Dist + Focus) / Tile + 0.5)) - Reach.Behind;
	const int64 Trip = int64(FMath::FloorToDouble(Dist / (Tile * Loop)));
	if (Trip != Epoch)
	{
		Epoch = Trip; // compté depuis le départ du voyage : les nombres restent petits, donc précis
		for (int64& N : Laid) N = MIN_int64;
	}
	for (int64 N = First; N < First + Reach.Slots; ++N)
	{
		const int32 Slot = int32(((N % Reach.Slots) + Reach.Slots) % Reach.Slots);
		if (Laid[Slot] == N) continue;
		Laid[Slot] = N;
		LayTile(N, Slot);
	}
	Land->SetRelativeLocation(FVector(0, -(Dist - double(Epoch) * Tile * Loop), RailZ));

	Way = Bend(Dist + Focus);
	MoveFonds(Dist);
	for (UMaterialInstanceDynamic* P : LandPaints) if (P)
	{
		P->SetScalarParameterValue(TEXT("Virage"), Way);
		P->SetScalarParameterValue(TEXT("Foyer"), Focus);
		P->SetScalarParameterValue(TEXT("Plat"), Plat - 3.f);
	}
	{
		if (Sun) Sun->SetRelativeRotation(FRotator(Sun->GetRelativeRotation().Pitch, SunYaw + SunSwing * Way, 0.f)); // les ombres tournent : c'est ce qui fait croire au virage
	}
	if (Rim) Rim->SetRelativeLocationAndRotation(FVector(0, Focus, RimZ), FRotator(0.f, Heading(Dist + Focus), 0.f));
	for (int32 i = 0; i < Berths.Num(); ++i) OnRail(Berths[i], AlongCurve(Way, BerthY[i], Focus, Plat), 0.f);
}

void UArcTrain::OnRail(USceneComponent* H, float Y, float Z) const
{
	if (!H) return;
	float X0 = 0.f, Y0 = Y - 50.f, X1 = 0.f, Y1 = Y + 50.f;
	ArcTrain::Curve(Way, X0, Y0, Focus, Plat);
	ArcTrain::Curve(Way, X1, Y1, Focus, Plat);
	H->SetRelativeLocationAndRotation(FVector((X0 + X1) * 0.5f, (Y0 + Y1) * 0.5f, Z), FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(Y1 - Y0, X1 - X0)) - 90.f, 0.f));
}

void UArcTrain::MoveFocus(float Dt)
{
	// les héros que montre cet écran : la caméra les suit, avec la même douceur
	float Low = 1e9f, High = -1e9f;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		const APawn* P = PC && PC->IsLocalController() ? PC->GetPawn() : nullptr;
		if (!P) continue;
		Low = FMath::Min(Low, float(P->GetActorLocation().Y));
		High = FMath::Max(High, float(P->GetActorLocation().Y));
	}
	// une cinématique qui suit quelqu'un le long du train : c'est là que la voie doit être droite
	if (const AArcCine* Cine = AArcCine::Get(GetWorld()); Cine && Cine->GetScene().Shots.Num() > 0)
	{
		if (const AActor* Star = Cine->GetScene().Shots[0].On.Get()) Low = High = float(Star->GetActorLocation().Y);
	}
	if (Low > High) return;
	const float Want = FMath::Clamp((Low + High) * 0.5f, -ArcTrain::HalfLong, ArcTrain::HalfLong), Wide = ArcTrain::BendFrom + (High - Low) * 0.5f;
	const bool bJump = !bFocused || FMath::Abs(Want - Focus) > 1500.f;
	Focus = bJump ? Want : FMath::FInterpTo(Focus, Want, Dt, 3.5f);
	Plat = bJump ? Wide : FMath::FInterpTo(Plat, Wide, Dt, 3.5f);
	bFocused = true;
}

void UArcTrain::MoveStation(double Dist)
{
	using namespace ArcTrain;
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (!G) return;
	const FArcTrainOrder& O = G->TrainOrder;
	const bool bIn = InStation(this);
	AArcArena::SetQuay(GetWorld(), bIn, O.QuayY); // le même plan pour les chemins, les corps et les tirs, sur chaque machine
	const float Quay = O.StationAt < 0.0 ? 1e9f : float(O.StationAt - Dist);
	// le marchand et les caisses du quai restent sur le quai quand le train repart
	const float Step = Quay - LastQuay;
	if (!bIn && !O.bStation && O.StationAt >= 0.0 && Step < 0.f && Step > -2000.f)
	{
		for (TActorIterator<AArcShop> It(GetWorld()); It; ++It) It->AddActorWorldOffset(FVector(0, Step, 0));
		for (TActorIterator<AArcCasse> It(GetWorld()); It; ++It) if (It->GetActorLocation().X > HalfWide) It->AddActorWorldOffset(FVector(0, Step, 0));
	}
	LastQuay = Quay;
	if (Carpet)
	{
		Rolled = FMath::Clamp(Rolled + (bIn ? 1.6f : -4.f) * GetWorld()->GetDeltaSeconds(), 0.f, 1.f);
		const bool bShow = Rolled > 0.02f;
		if (Carpet->IsVisible() != bShow) Carpet->SetVisibility(bShow, true);
		if (bIn) Carpet->SetRelativeLocation(FVector(HalfWide, O.QuayY, 0.f));
		const float K = Rolled * Rolled * (3.f - 2.f * Rolled);
		Carpet->SetRelativeScale3D(FVector(FMath::Max(0.02f, K), FMath::Max(0.02f, K), 1.f));
	}
	auto Place = [this](USceneComponent* H, float Y)
	{
		if (!H) return;
		const bool bShow = FMath::Abs(Y - Focus) < 26000.f;
		if (H->IsVisible() != bShow) H->SetVisibility(bShow, true);
		if (!bShow) return;
		OnRail(H, Y, 0.f);
		H->SetRelativeScale3D(FVector(FMath::Max(0.01f, ArcTrain::RowEnd(Y - Focus, 26000.f, 4000.f)))); // elle grandit au loin, au lieu de surgir
	};
	Place(StationHook, Quay);
	Place(CallHook, O.StationAt < 0.0 ? 1e9f : float(CallAt(O.StationAt) - Dist));
}

void UArcTrain::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const double Now = Arc::Now(this);
	const ArcTrain::FDrive D = Drive(this);
	const double Dist = D.DistAt(Now);
	const float V = D.SpeedAt(Now);
	MoveFocus(DeltaTime);
	ShowWide(Opening(this) > 0.f || AArcCine::Get(GetWorld()) != nullptr);
	MoveLand(Dist);
	MoveStation(Dist);
	MoveWheels(Now, Dist);
	MoveSmoke(Now, V / ArcTrain::Speed);
	MoveRush(Dist, V / ArcTrain::Speed);
	MoveSigns(Now, Dist, V);
	MoveLever(DeltaTime);
}

void UArcTrain::MoveLever(float Dt)
{
	EArcTrainNotch To = Notch(this);
	if (const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>(); G && G->TrainOrder.bStation)
	{
		// la gare est annoncée d'un coup de sifflet, puis le train freine
		const double Until = G->TrainOrder.T0 + G->TrainOrder.Hold - Arc::Now(this);
		if (Until > 0.0) To = EArcTrainNotch::Cruise;
		if (Until < ArcTrain::CallTime && Called != G->TrainOrder.StationAt)
		{
			Called = G->TrainOrder.StationAt;
			if (GetOwner()->GetNetMode() != NM_DedicatedServer && !ArcSound::Cue2D(this, TEXT("train_sifflet"))) ArcSound::Play2D(this, EArcSfx::Gong, 0.7f, 1.9f);
		}
	}
	if (GetOwner()->GetNetMode() == NM_DedicatedServer) return;
	if (To != Heard)
	{
		const bool bBrake = To < Heard;
		Heard = To;
		const FVector Pipe(0.f, ArcTrain::LocoY, ArcTrain::RoofZ + 200.f);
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
	static const TCHAR* Wheels[] = { TEXT("roue_1"), TEXT("roue_3"), TEXT("roue_5"), TEXT("roue_7") };
	const float Seen = Opening(this) > 0.f ? 1e9f : Plat + 1500.f; // hors de l'image, elles ne tournent pas
	for (int32 i = 0; i < Cars.Num(); ++i)
	{
		UArcModel* C = Cars[i];
		if (!C || C == Loco || FMath::Abs(BerthY[i] - Focus) > Seen) continue;
		const float Small = Turn(i < ArcTrain::Cars ? 0.44f : 0.44f * ArcTrain::LocoSize);
		for (const TCHAR* W : Wheels) C->Pose(W, FRotator(-FMath::RadiansToDegrees(Small), 0.f, 0.f));
	}
	// la petite porte s'ouvre devant le bandit qui sort, puis se referme
	if (UArcModel* Jail = Cars.IsValidIndex(ArcTrain::ExitCar - 1) ? Cars[ArcTrain::ExitCar - 1].Get() : nullptr)
	{
		const float Want = AArcBandit::IsAtDoor(GetWorld()) ? 1.f : 0.f;
		if (Ajar != Want)
		{
			Ajar = FMath::FInterpConstantTo(Ajar, Want, GetWorld()->GetDeltaSeconds(), Want > 0.f ? 1.f / ArcRide::DoorSwing : 2.f);
			Jail->Pose(TEXT("porte"), FRotator(0.f, -98.f * Ajar * (2.f - Ajar), 0.f)); // vers le fond : son battant ne cache personne
		}
	}
	if (!Loco || FMath::Abs(ArcTrain::LocoY - Focus) > Seen + 1000.f) return;
	const float Big = Turn(0.82f * ArcTrain::LocoSize), Rod = 22.f * ArcTrain::LocoSize;
	const FRotator Crank(-FMath::RadiansToDegrees(Big), 0.f, 0.f);
	Loco->Pose(TEXT("motrice_d1"), Crank);
	Loco->Pose(TEXT("motrice_d2"), Crank);
	Loco->Pose(TEXT("porteuse_d"), FRotator(-FMath::RadiansToDegrees(Turn(0.42f * ArcTrain::LocoSize)), 0.f, 0.f));
	Loco->Pose(TEXT("bielle_d"), FRotator::ZeroRotator, FVector(Rod * FMath::Cos(Big), 0.f, Rod - Rod * FMath::Sin(Big)));
	Loco->Pose(TEXT("cloche"), FRotator(26.f * FMath::Sin(float(FMath::Fmod(Now, 600.0)) * 9.4f), 0.f, 0.f));
}

void UArcTrain::MoveSmoke(double Now, float Pace)
{
	float PipeX = 0.f, PipeY = ArcTrain::AlongCurve(Way, ArcTrain::LocoY, Focus, Plat) + 1.98f * ArcTrain::LocoSize * ArcTrain::Metre;
	ArcTrain::Curve(Way, PipeX, PipeY, Focus, Plat);
	const bool bSeen = Opening(this) > 0.f || PipeY - Focus < 7000.f;
	const FVector Pipe(PipeX, PipeY, ArcTrain::RailZ + 5.f * ArcTrain::LocoSize * ArcTrain::Metre);
	for (int32 i = 0; i < Smoke.Num(); ++i)
	{
		if (Smoke[i]->IsVisible() != bSeen) Smoke[i]->SetVisibility(bSeen);
		if (!bSeen) continue;
		const double Age = FMath::Fmod(Now + i * SmokeLife / SmokePuffs, SmokeLife);
		const float T = float(Age / SmokeLife);
		const float Side = 60.f * FMath::Sin(i * 2.4f);
		Smoke[i]->SetRelativeLocation(Pipe + FVector(1500.f * T * T + 250.f * T + Side * T, -1900.f * Pace * T, (820.f - 400.f * Pace) * T));
		Smoke[i]->SetRelativeRotation(FRotator(0.f, i * 77.f + 90.f * T, 0.f));
		Smoke[i]->SetRelativeScale3D(FVector(FMath::Max(0.02f, 2.f * ArcTrain::LocoSize * FMath::Sin(PI * FMath::Pow(T, 0.6f)))));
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
		// chaque toit est averti à son tour : le même délai pour tous, de la tête à la queue
		for (int32 c = ArcTrain::Cars - 1; c >= 0; --c)
		{
			if ((B.Told >> c) & 1u || !Warns(S, Dist, V, c)) continue;
			// arrivé en retard, ou aucun combat : celui-ci passera sans rien faire
			if (!B.Told) B.bArmed = Y > HalfLong + (SignWarn - 0.5f) * V && V > 0.2f * Speed && G && (G->Phase == EArcPhase::Fight || G->Phase == EArcPhase::Boss);
			B.Told |= 1u << c;
			const FCar& C = Train[c];
			if (!B.bArmed || Y < C.Rear || !Sweeps(S, c) || GetOwner()->GetNetMode() == NM_DedicatedServer) continue;
			AArcFx::TelegraphLine(GetWorld(), FVector(S.Side * SignX, C.Front(), RoofZ + 6.f), FVector(S.Side * SignX, C.Rear, RoofZ + 6.f), 2.f * SignHalf - 40.f, (Y - C.Rear) / V);
			if (FMath::Abs(C.Rear + C.Long * 0.5f - Focus) < 1600.f) ArcSound::Play2D(this, EArcSfx::Warn, 0.8f);
		}
		const int32 Slot = int32(K & 1);
		if (SignHooks.IsValidIndex(Slot))
		{
			const bool bShow = B.bArmed;
			USceneComponent* H = SignHooks[Slot];
			OnRail(H, Y, RailZ);
			H->SetRelativeScale3D(FVector(FMath::Max(0.01f, RowEnd(Y, SignFar, 3000.f)))); // il grandit au loin, au lieu de surgir
			for (int32 Look = 0; Look < 2; ++Look)
			{
				UArcModel* M = Signs[Slot * 2 + Look];
				if (!M) continue;
				M->SetHiddenInGame(!bShow || Look + 1 != S.Look, true);
				// l'enseigne glisse le long de son bras, au-dessus du côté qu'elle balaie. Elle reste droite et à la même hauteur (Benjamin) : juste une secousse quand elle a frappé
				const float Since = float(Now - B.HitAt);
				const float Swing = Since < 0.6f ? 6.f * FMath::Exp(-7.f * Since) * FMath::Cos(26.f * Since) : 0.f;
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
