#include "ArcElements.h"
#include "ArcRoster.h"
#include "ArcArena.h"
#include "ArcCharacterBase.h"
#include "ArcClay.h"
#include "ArcDeck.h"
#include "ArcGameState.h"
#include "ArcRules.h"
#include "ArcSound.h"
#include "ArcZone.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace ArcElemLook
{
	constexpr int32 MaxFlames = 130;
	constexpr int32 MaxSteam = 28;
	constexpr float FlameSize = 1.f; // à hauteur de genou : on voit toujours les personnages derrière
	constexpr float SteamLife = 1.1f;
	constexpr float BoltLife = 0.24f; // temps pendant lequel un segment reste visible derrière le front

	int16 Cm(double V) { return int16(FMath::Clamp(FMath::RoundToInt(V), -32000, 32000)); }

	FArcElemEvent MakeEvent(EArcElemEvent Type, const FVector& At, float Radius)
	{
		FArcElemEvent E;
		E.Type = Type;
		E.X = Cm(At.X); E.Y = Cm(At.Y); E.R = Cm(Radius);
		return E;
	}

	void Upload(UTexture2D* T, const std::vector<uint8>& Rgba)
	{
		if (!T || Rgba.empty()) return;
		constexpr int32 G = ArcElem::G;
		// le fil de rendu lit ces octets plus tard : ils lui appartiennent, il les rend lui-même
		uint8* Copy = static_cast<uint8*>(FMemory::Malloc(G * G * 4));
		for (int32 i = 0; i < G * G; ++i)
		{
			Copy[i * 4 + 0] = Rgba[i * 4 + 2];
			Copy[i * 4 + 1] = Rgba[i * 4 + 1];
			Copy[i * 4 + 2] = Rgba[i * 4 + 0];
			Copy[i * 4 + 3] = Rgba[i * 4 + 3];
		}
		FUpdateTextureRegion2D* Region = new FUpdateTextureRegion2D(0, 0, 0, 0, G, G);
		T->UpdateTextureRegions(0, 1, Region, G * 4, 4, Copy, [](uint8* Data, const FUpdateTextureRegion2D* R)
		{
			FMemory::Free(Data);
			delete R;
		});
	}

	UTexture2D* MakeTexture(bool bSmooth)
	{
		UTexture2D* T = UTexture2D::CreateTransient(ArcElem::G, ArcElem::G, PF_B8G8R8A8);
		T->SRGB = false;
		T->Filter = bSmooth ? TF_Bilinear : TF_Nearest;
		T->AddressX = TA_Clamp;
		T->AddressY = TA_Clamp;
		T->NeverStream = true;
		T->UpdateResource();
		return T;
	}
}
using namespace ArcElemLook;

AArcElements::AArcElements()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(1.f);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Owners.SetNum(1); // 0 : le décor
}

AArcElements* AArcElements::Get(const UWorld* W)
{
	const AArcGameState* GS = W ? W->GetGameState<AArcGameState>() : nullptr;
	return GS ? GS->Elements.Get() : nullptr;
}

void AArcElements::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() != NM_DedicatedServer) BuildLook();
}

bool AArcElements::EnsureMap()
{
	const AArcGameState* GS = GetWorld()->GetGameState<AArcGameState>();
	if (!GS || !GS->Arena) return false;
	if (BuiltFloor == GS->Arena->Floor && BuiltSeed == GS->Arena->Seed) return true;
	AArcArena::SetMap(GS->Arena->Seed, GS->Arena->Floor);
	if (!AArcArena::IsTrain() && !AArcArena::IsOuest()) Field.MidY = 0.f;
	if (!AArcArena::IsOuest()) Field.MidX = 0.f;
	if (SurfaceMID)
	{
		SurfaceMID->SetScalarParameterValue(TEXT("Milieu"), Field.MidY);
		SurfaceMID->SetScalarParameterValue(TEXT("MilieuX"), Field.MidX);
	}
	Field.Build(AArcArena::Plan());
	BuiltFloor = GS->Arena->Floor;
	BuiltSeed = GS->Arena->Seed;
	Lives.Reset();
	Steam.Reset();
	if (Heights)
	{
		// en centimètres sur deux canaux : un seul canal n'aurait pas la précision d'une flaque
		std::vector<uint8> H(size_t(ArcElem::G) * ArcElem::G * 4, 0);
		for (int32 i = 0; i < ArcElem::G * ArcElem::G; ++i)
		{
			const int32 Z = FMath::Clamp(FMath::RoundToInt(Field.Floor(i)), 0, 65535);
			H[i * 4 + 0] = uint8(Z & 255);
			H[i * 4 + 1] = uint8(Z >> 8);
		}
		Upload(Heights, H);
	}
	return true;
}

// ------------------------------------------------------------------------------------------------
// Événements
// ------------------------------------------------------------------------------------------------

uint8 AArcElements::OwnerFor(AArcCharacterBase* Src, float Dps)
{
	if (!Src && Dps <= 0.f) return 0;
	for (int32 i = 1; i < Owners.Num(); ++i)
	{
		if (Src && Owners[i].Src.Get() == Src && FMath::IsNearlyEqual(Owners[i].Dps, Dps, 0.5f)) return uint8(i);
	}
	FOwner O;
	O.Src = Src;
	O.Team = Src ? Src->GetTeam() : EArcTeam::Neutral;
	O.bNature = Src == nullptr;
	O.Dps = Dps;
	if (Owners.Num() < 256) { Owners.Add(O); return uint8(Owners.Num() - 1); }
	LastOwner = LastOwner == 255 ? 1 : LastOwner + 1; // les plus anciens feux sont éteints depuis longtemps
	Owners[LastOwner] = O;
	return LastOwner;
}

void AArcElements::Spill(const FVector& At, float Radius, AArcCharacterBase* Src)
{
	if (!HasAuthority() || !EnsureMap()) return;
	FArcElemEvent E = MakeEvent(EArcElemEvent::Spill, At, Radius);
	E.Owner = OwnerFor(Src, 0.f);
	MulticastEvent(E);
}

int32 AArcElements::Ignite(const FVector& At, float Radius, float Dps, AArcCharacterBase* Src, float Extra)
{
	if (!HasAuthority() || !EnsureMap()) return 0;
	FArcElemEvent E = MakeEvent(EArcElemEvent::Ignite, At, Radius);
	E.B = Cm(Extra * 10.f);
	E.Owner = OwnerFor(Src, Dps);
	const int32 Before = Field.NumHot;
	MulticastEvent(E);
	return FMath::Max(0, Field.NumHot - Before);
}

void AArcElements::Spark(const FVector& At, float Radius, AArcCharacterBase* Src)
{
	if (!HasAuthority() || !EnsureMap()) return;
	FArcElemEvent E = MakeEvent(EArcElemEvent::Spark, At, Radius);
	E.Owner = OwnerFor(Src, 10.f);
	MulticastEvent(E);
}

void AArcElements::Freeze(const FVector& At, float Radius)
{
	if (!HasAuthority() || !EnsureMap()) return;
	if (Field.AnyWet(At.X, At.Y, Radius) || Field.AnyBurning(At.X, At.Y, Radius)) MulticastEvent(MakeEvent(EArcElemEvent::Freeze, At, Radius));
}

int32 AArcElements::Cool(const FVector& At, float Radius)
{
	if (!HasAuthority() || !EnsureMap() || !Field.AnyBurning(At.X, At.Y, Radius)) return 0;
	const int32 Before = Field.NumHot;
	MulticastEvent(MakeEvent(EArcElemEvent::Cool, At, Radius));
	return FMath::Max(0, Before - Field.NumHot);
}

void AArcElements::Wind(const FVector& At, const FVector& Dir, float Length, float HalfAngleDeg, bool bInward)
{
	if (!HasAuthority() || !EnsureMap()) return;
	FArcElemEvent E = MakeEvent(EArcElemEvent::Wind, At, Length);
	E.Around = Dir.IsNearlyZero() ? (bInward ? -1 : 1) : 0;
	E.A = Cm(Dir.Rotation().Yaw);
	E.B = Cm(HalfAngleDeg);
	MulticastEvent(E);
}

bool AArcElements::Shock(const FVector& At, float Radius, float Damage, AArcCharacterBase* Src)
{
	if (!HasAuthority() || !EnsureMap()) return false;
	const int32 Cell = ArcElem::FField::At(At.X, At.Y);
	for (const FLive& L : Lives)
	{
		// plusieurs ennemis frappés d'un coup dans la même eau : un seul courant suffit
		if (L.Age < 0.3f && L.Where.Contains(Cell)) return true;
	}
	FArcElemEvent E = MakeEvent(EArcElemEvent::Current, At, Radius);
	E.A = int16(FMath::RandRange(1, 30000));
	E.Owner = OwnerFor(Src, 0.f);
	if (Field.Current(E.X, E.Y, E.R, unsigned(E.A)).empty()) return false;
	PendingDamage = Damage;
	MulticastEvent(E);
	return true;
}

void AArcElements::ClearAll()
{
	if (HasAuthority()) MulticastEvent(FArcElemEvent());
}

void AArcElements::MulticastEvent_Implementation(FArcElemEvent E)
{
	if (!EnsureMap()) return;
	switch (E.Type)
	{
	case EArcElemEvent::Clear: Field.Clear(); Lives.Reset(); Steam.Reset(); break;
	case EArcElemEvent::Spill: Field.Spill(E.X, E.Y, E.R, E.Owner); break;
	case EArcElemEvent::Ignite: Field.Ignite(E.X, E.Y, E.R, E.Owner, false, E.B * 0.1f); break;
	case EArcElemEvent::Spark: Field.Ignite(E.X, E.Y, E.R, E.Owner, true); break;
	case EArcElemEvent::Freeze: Field.Freeze(E.X, E.Y, E.R); break;
	case EArcElemEvent::Cool: Field.Cool(E.X, E.Y, E.R); break;
	case EArcElemEvent::Wind:
	{
		const float A = FMath::DegreesToRadians(float(E.A));
		Field.Blow({ float(E.X), float(E.Y), FMath::Cos(A), FMath::Sin(A), float(E.R), FMath::Cos(FMath::DegreesToRadians(float(E.B))), 0.8f, E.Around });
		break;
	}
	case EArcElemEvent::Current: StartCurrent(E); break;
	}
}

// ------------------------------------------------------------------------------------------------
// Courant
// ------------------------------------------------------------------------------------------------

void AArcElements::StartCurrent(const FArcElemEvent& E)
{
	FLive L;
	const std::vector<ArcElem::FNode> Path = Field.Current(E.X, E.Y, E.R, unsigned(E.A));
	if (Path.empty()) return;
	const int32 N = int32(Path.size());
	L.Nodes.Append(Path.data(), N);
	L.Where.Reserve(N);
	for (int32 i = 0; i < N; ++i) L.Where.Add(L.Nodes[i].Cell, i);
	L.End = L.Nodes.Last().At;
	if (HasAuthority())
	{
		L.By = Owners.IsValidIndex(E.Owner) ? Owners[E.Owner] : FOwner();
		L.Damage = PendingDamage;
	}

	// On dessine le chemin jusqu'à chaque personnage qui a les pieds dans l'eau : on voit d'où vient le coup.
	TSet<int32> Shown;
	auto Trace = [&](int32 i)
	{
		for (; i >= 0 && !Shown.Contains(i); i = L.Nodes[i].From) { Shown.Add(i); L.Shown.Add(i); }
	};
	for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
	{
		if (It->IsDead()) continue;
		const int32* At = L.Where.Find(CellOf(*It));
		if (At) Trace(*At);
	}
	// Quelques branches de plus montrent jusqu'où l'eau est dangereuse.
	for (int32 k = 1; k <= 5; ++k) Trace(N - 1 - (N - 1) * (k - 1) / 7);
	if (Lives.Num() >= 4) Lives.RemoveAt(0);
	Lives.Add(MoveTemp(L));
	ArcSound::Play(this, EArcSfx::Zap, FVector(E.X, E.Y, Field.Floor(FMath::Max(0, ArcElem::FField::At(E.X, E.Y)))), 0.8f);
}

void AArcElements::ServerCurrents()
{
	const double Now = GetWorld()->GetTimeSeconds();
	for (int32 k = 0; k < Lives.Num(); ++k)
	{
		if (Lives[k].Age > Lives[k].End + 0.1f) continue;
		TArray<TPair<AArcCharacterBase*, float>> Struck;
		for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
		{
			AArcCharacterBase* C = *It;
			if (C->IsDead() || Lives[k].Hit.Contains(C) || !Harms(Lives[k].By, C)) continue;
			const int32* At = Lives[k].Where.Find(CellOf(C));
			if (!At || Lives[k].Nodes[*At].At > Lives[k].Age) continue;
			Lives[k].Hit.Add(C);
			if (Now < NextShock.FindRef(C)) continue;
			NextShock.Add(C, Now + 0.6);
			// il faiblit en chemin, jamais de plus de moitié
			Struck.Emplace(C, 1.f - 0.5f * Lives[k].Nodes[*At].At * ArcElem::CurrentSpeed / ArcElem::CurrentReach);
		}
		// un coup peut déclencher d'autres courants : la liste peut bouger pendant cette boucle
		const float Damage = Lives[k].Damage;
		AArcCharacterBase* Src = Lives[k].By.Src.Get();
		for (const TPair<AArcCharacterBase*, float>& S : Struck)
		{
			if (!IsValid(S.Key)) continue;
			FArcHit H;
			H.Damage = Damage * 0.7f * S.Value;
			H.Element = EArcElement::Lightning;
			H.bNoChain = true;
			S.Key->ReceiveHit(H, Src);
		}
	}
	if (NextShock.Num() > 200) NextShock.Reset();
}

// ------------------------------------------------------------------------------------------------
// Effets sur les personnages (serveur)
// ------------------------------------------------------------------------------------------------

bool AArcElements::Harms(const FOwner& O, const AArcCharacterBase* C) const
{
	return O.bNature || (C != O.Src.Get() && C->GetTeam() != O.Team);
}

int32 AArcElements::CellOf(const AArcCharacterBase* C) const
{
	const FVector L = C->GetActorLocation();
	const int32 I = ArcElem::FField::At(L.X, L.Y);
	if (I < 0 || BuiltFloor < 0) return -1;
	if (C->bAquatic) return I;
	if (Field.Basin(I)) return C->IsInWater() ? I : -1; // sur un pont ou une plaque de glace, on est au sec
	if (C->bHovering) return C->bFireCreature && C->GetFeetZ() < Field.Floor(I) + 130.f ? I : -1;
	return C->GetFeetZ() < Field.Floor(I) + 50.f ? I : -1;
}

bool AArcElements::IsWet(const FVector& P) const
{
	if (BuiltFloor < 0) return false;
	const int32 I = ArcElem::FField::At(P.X, P.Y);
	return Field.Wet(I) && FMath::Abs(P.Z - Field.Floor(I)) < 200.f;
}

bool AArcElements::TouchesFire(const FVector& P, float Radius) const
{
	return BuiltFloor >= 0 && Field.AnyBurning(P.X, P.Y, Radius);
}

void AArcElements::ServerPulse()
{
	UWorld* W = GetWorld();
	if (Field.NumWet > 0 || Field.NumHot > 0)
	{
		TArray<AArcCharacterBase*> All;
		for (TActorIterator<AArcCharacterBase> It(W); It; ++It) if (!It->IsDead()) All.Add(*It);
		for (AArcCharacterBase* C : All)
		{
			if (!IsValid(C) || C->IsDead()) continue;
			const int32 I = CellOf(C);
			if (I < 0 || Field.Basin(I)) continue;
			const FOwner O = Owners.IsValidIndex(Field.Owner(I)) ? Owners[Field.Owner(I)] : FOwner();
			if (Field.Wet(I)) C->ApplyElement(EArcElement::Water, O.Src.Get());
			else if (Field.Burning(I) && !C->bHovering && O.Dps > 0.f && Harms(O, C))
			{
				FArcHit H;
				H.Damage = O.Dps * 0.5f;
				H.bDot = true;
				H.Element = EArcElement::Fire;
				C->ReceiveHit(H, O.Src.Get());
			}
		}
	}
	// le feu gagne l'huile qu'il touche
	if (Field.NumHot > 0)
	{
		TArray<AArcZone*> Lit;
		TArray<uint8> By;
		for (TActorIterator<AArcZone> It(W); It; ++It)
		{
			const FVector L = It->GetActorLocation();
			int32 Cell = 0;
			if (It->Kind == EArcZoneKind::Oil && Field.AnyBurning(L.X, L.Y, It->Radius, &Cell)) { Lit.Add(*It); By.Add(Field.Owner(Cell)); }
		}
		for (int32 i = 0; i < Lit.Num(); ++i) if (IsValid(Lit[i])) Lit[i]->Ignite(Owners.IsValidIndex(By[i]) ? Owners[By[i]].Src.Get() : nullptr);
	}
	// qui brûle met le feu au bois et au tissu sur lesquels il marche
	TArray<AArcCharacterBase*> Torches;
	for (TActorIterator<AArcCharacterBase> It(W); It; ++It)
	{
		if (It->IsDead() || It->bHovering || !(It->bFireCreature || It->HasStatus(EArcStatus::Burning))) continue;
		const int32 I = CellOf(*It);
		if (Field.Burns(I) && !Field.Burning(I) && !Field.Wet(I)) Torches.Add(*It);
	}
	for (AArcCharacterBase* C : Torches) Spark(C->GetActorLocation(), 40.f, C->bFireCreature ? C : C->LastHitBy.Get());
}

void AArcElements::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (AArcArena::IsTrain())
	{
		// le train est plus long que la grille : elle suit le groupe, et repart à sec quand elle bouge (loin derrière, plus personne ne voit les flaques)
		float Mid = 0.f;
		int32 Num = 0;
		for (const AArcCharacterBase* It : UArcRoster::Characters(GetWorld())) if (It->GetTeam() == EArcTeam::Heroes) { Mid += float(It->GetActorLocation().Y); ++Num; }
		if (Num > 0 && FMath::Abs(Mid / Num - Field.MidY) > (Field.NumWet + Field.NumHot > 0 ? 2600.f : 1500.f))
		{
			Field.MidY = FMath::RoundToFloat(Mid / Num / ArcMap::Cell) * ArcMap::Cell;
			BuiltFloor = -1;
		}
	}
	if (AArcArena::IsOuest())
	{
		// la même chose dans les deux sens
		FVector Mid = FVector::ZeroVector;
		int32 Num = 0;
		for (const AArcCharacterBase* It : UArcRoster::Characters(GetWorld())) if (It->GetTeam() == EArcTeam::Heroes && !It->IsServant()) { Mid += It->GetActorLocation(); ++Num; }
		if (Num > 0) Mid /= Num;
		if (Num > 0 && FMath::Max(FMath::Abs(float(Mid.X) - Field.MidX), FMath::Abs(float(Mid.Y) - Field.MidY)) > (Field.NumWet + Field.NumHot > 0 ? 2600.f : 1500.f))
		{
			Field.MidX = FMath::RoundToFloat(float(Mid.X) / ArcMap::Cell) * ArcMap::Cell;
			Field.MidY = FMath::RoundToFloat(float(Mid.Y) / ArcMap::Cell) * ArcMap::Cell;
			BuiltFloor = -1;
		}
	}
	if (!EnsureMap()) return;
	Time += DeltaSeconds;
	Field.Advance(DeltaSeconds);
	for (FLive& L : Lives) L.Age += DeltaSeconds;
	if (HasAuthority())
	{
		if (Lives.Num() > 0) ServerCurrents();
		Pulse += DeltaSeconds;
		if (Pulse >= 0.5f)
		{
			Pulse = FMath::Fmod(Pulse, 0.5f);
			ServerPulse();
		}
	}
	Lives.RemoveAll([](const FLive& L) { return L.Age > L.End + BoltLife; });
	if (GetNetMode() == NM_DedicatedServer) return;
	if (Field.Version != Painted)
	{
		Painted = Field.Version;
		UpdateSurface();
	}
	UpdatePieces(DeltaSeconds);
}

// ------------------------------------------------------------------------------------------------
// Image
// ------------------------------------------------------------------------------------------------

UInstancedStaticMeshComponent* AArcElements::Pieces(const TCHAR* Piece, const FLinearColor& Color, float Glow)
{
	UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(this);
	I->SetStaticMesh(ArcClay::Mesh(Piece));
	UArcDeck::Simplify(I);
	I->SetMobility(EComponentMobility::Movable);
	I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	I->SetGenerateOverlapEvents(false);
	I->SetCanEverAffectNavigation(false);
	I->SetCastShadow(false);
	I->SetReceivesDecals(false);
	I->SetupAttachment(RootComponent);
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(ArcClay::Material(), I);
	Arc::SetColor(M, Color, Glow);
	I->SetMaterial(0, M);
	I->RegisterComponent();
	return I;
}

void AArcElements::SetPieces(UInstancedStaticMeshComponent* I, const TArray<FTransform>& T)
{
	if (!I) return;
	const int32 Had = I->GetInstanceCount();
	if (T.Num() == 0)
	{
		if (Had > 0) I->ClearInstances();
		return;
	}
	for (int32 k = Had - 1; k >= T.Num(); --k) I->RemoveInstance(k);
	const int32 Kept = FMath::Min(Had, T.Num());
	for (int32 k = 0; k < Kept; ++k) I->UpdateInstanceTransform(k, T[k], true, k == Kept - 1 && T.Num() == Kept, true);
	for (int32 k = Kept; k < T.Num(); ++k) I->AddInstance(T[k], true);
	I->MarkRenderStateDirty();
}

void AArcElements::BuildLook()
{
	FlameISM = Pieces(TEXT("flamme_sol"), FLinearColor::White, 1.4f);
	SteamISM = Pieces(TEXT("fumee"), FLinearColor(0.8f, 0.86f, 0.9f), 0.12f);
	BoltISM = Pieces(TEXT("segment"), FLinearColor(1.f, 0.62f, 0.07f), 1.6f);

	UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Arc/Effets/M_Elements.M_Elements"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!M)
	{
		UE_LOG(LogTemp, Warning, TEXT("Eau simplifiée : M_Elements absent, lancer Art/importer_elements.py"));
		PlainISM = Pieces(TEXT("flaque"), FLinearColor(0.12f, 0.42f, 0.85f), 0.12f);
	}
	else
	{
		Ground = MakeTexture(true);
		Heights = MakeTexture(false);
		SurfaceMID = UMaterialInstanceDynamic::Create(M, this);
		SurfaceMID->SetTextureParameterValue(TEXT("Sol"), Ground);
		SurfaceMID->SetTextureParameterValue(TEXT("Hauteurs"), Heights);
		SurfaceMID->SetScalarParameterValue(TEXT("Demi"), ArcMap::Half);
		Surface = NewObject<UDecalComponent>(this);
		Surface->SetupAttachment(RootComponent);
		Surface->SetDecalMaterial(SurfaceMID);
		Surface->DecalSize = FVector(100.f);
		Surface->FadeScreenSize = 0.f;
		Surface->SetVisibility(false);
		Surface->RegisterComponent();
	}
	// Une lueur par foyer, deux au plus ; aucune en éclairage allégé (Steam Deck) : les flammes brillent déjà.
	for (int32 i = 0; i < 2; ++i)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(RootComponent);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetAttenuationRadius(750.f);
		L->SetLightColor(FLinearColor(1.f, 0.45f, 0.1f));
		L->SetCastShadows(false);
		Arc::SoftLight(L);
		L->SetIntensity(0.f);
		L->RegisterComponent();
		Lights.Add(L);
	}
}

void AArcElements::UpdateSurface()
{
	Field.Flames(Flames);
	for (const ArcElem::FPuff& P : Field.TakePuffs())
	{
		if (Steam.Num() >= MaxSteam) break;
		FSteam S;
		S.P = FVector(P.X, P.Y, P.Z + 20.f);
		S.Size = FMath::FRandRange(0.45f, 0.8f);
		Steam.Add(S);
	}
	ArcMap::FRect B;
	const bool bAny = Field.Bounds(B);
	if (PlainISM)
	{
		TArray<FTransform> T;
		for (int32 R = 0; bAny && R < ArcElem::G; R += 2) for (int32 C = 0; C < ArcElem::G; C += 2)
		{
			const int32 I = R * ArcElem::G + C;
			if (Field.Wet(I) || Field.Iced(I)) T.Add(FTransform(FRotator(0, 37.f * I, 0), FVector(Field.CX(I) + 25.f, Field.CY(I) + 25.f, Field.Floor(I) + 1.f), FVector(1.3f, 1.3f, 0.3f)));
		}
		SetPieces(PlainISM, T);
	}
	if (!Surface) return;
	Surface->SetVisibility(bAny);
	if (!bAny) return;
	Field.Paint(Pixels);
	Upload(Ground, Pixels);
	// L'autocollant ne couvre que ce qui est mouillé ou brûlant : au sec, il ne coûte rien.
	const float Top = ArcMap::Rooms * ArcMap::StepH + 40.f;
	Surface->SetWorldLocationAndRotation(FVector((B.X0 + B.X1) * 0.5f, (B.Y0 + B.Y1) * 0.5f, Top * 0.5f - 20.f), FRotator(-90.f, 0.f, 0.f));
	Surface->SetWorldScale3D(FVector(Top * 0.5f + 20.f, (B.Y1 - B.Y0) * 0.5f, (B.X1 - B.X0) * 0.5f) / 100.f);
}

void AArcElements::UpdatePieces(float DeltaSeconds)
{
	for (FSteam& S : Steam) S.Age += DeltaSeconds;
	Steam.RemoveAll([](const FSteam& S) { return S.Age >= SteamLife; });
	const float T = ArcClay::Step(Time);
	if (T == LastPose) return; // même pose que l'image d'avant
	LastPose = T;
	TArray<FTransform> X;

	const FQuat Lean = FRotator(-26.f, 0, 0).Quaternion(); // vers le haut de l'écran : la silhouette reste celle d'une flamme
	const int32 Step = FMath::Max(1, FMath::DivideAndRoundUp(int32(Flames.size()), MaxFlames));
	for (size_t i = 0; i < Flames.size(); i += Step)
	{
		const ArcElem::FFlame& F = Flames[i];
		float VX = 0.f, VY = 0.f;
		Field.WindAt(F.X, F.Y, VX, VY);
		const float Ph = F.Seed * 0.618f, V = FMath::Sin((T * (1.6f + FMath::Frac(Ph)) + Ph) * 2.f * PI);
		const FVector S = FVector(1.f - 0.12f * V, 1.f - 0.12f * V, 1.f + 0.24f * V) * (FlameSize * F.H);
		const FQuat R = FRotator(-55.f * VX, 0, 55.f * VY).Quaternion() * Lean * FRotator(9.f * V, FMath::Frac(Ph * 7.f) * 360.f, 0).Quaternion();
		X.Add(FTransform(R, FVector(F.X, F.Y, F.Z + 2.f), S));
	}
	SetPieces(FlameISM, X);

	X.Reset();
	for (const FSteam& S : Steam)
	{
		const float K = S.Age / SteamLife;
		X.Add(FTransform(FRotator(0, S.P.X + 60.f * K, 0), S.P + FVector(0, 0, 110.f * K), FVector(S.Size * (0.35f + 0.9f * FMath::Sin(K * PI)))));
	}
	SetPieces(SteamISM, X);

	X.Reset();
	for (const FLive& L : Lives) for (const int32 i : L.Shown)
	{
		const ArcElem::FNode& N = L.Nodes[i];
		const float Since = L.Age - N.At;
		if (N.From < 0 || Since < 0.f || Since > BoltLife) continue;
		auto Joint = [&](int32 k)
		{
			// chaque case décale son point, toujours le même : le tracé zigzague sans se rompre
			const int32 C = L.Nodes[k].Cell;
			return FVector(Field.CX(C) + 34.f * (FMath::Frac(C * 0.7548777f) - 0.5f), Field.CY(C) + 34.f * (FMath::Frac(C * 0.5698403f) - 0.5f), Field.Floor(C) + (Field.Basin(C) ? 2.f : 12.f));
		};
		const FVector A = Joint(N.From), B = Joint(i), D = B - A;
		const float Thick = 0.115f * (1.f - 0.7f * Since / BoltLife);
		X.Add(FTransform(FRotationMatrix::MakeFromZ(D).ToQuat(), A, FVector(Thick, Thick, D.Size() / 100.f * 1.05f)));
	}
	SetPieces(BoltISM, X);

	// ----- Lueur des foyers -----
	FVector At[2];
	int32 Num[2] = { 0, 0 };
	for (const ArcElem::FFlame& F : Flames)
	{
		const FVector P(F.X, F.Y, F.Z);
		for (int32 k = 0; k < 2; ++k)
		{
			if (Num[k] > 0 && FVector::Dist2D(P, At[k]) > 550.f) continue;
			At[k] = Num[k] == 0 ? P : FMath::Lerp(At[k], P, 1.f / (Num[k] + 1));
			++Num[k];
			break;
		}
	}
	const bool bFast = UArcDeck::IsFast();
	for (int32 k = 0; k < Lights.Num(); ++k)
	{
		const float Want = bFast ? 0.f : FMath::Min(28.f, 5.f * Num[k]) * (1.f + 0.08f * FMath::Sin(T * 5.f + k));
		if (Num[k] > 0) Lights[k]->SetWorldLocation(At[k] + FVector(0, 0, 190.f));
		Lights[k]->SetIntensity(Want);
	}
}
