#include "ArcEmpreinte.h"
#include "ArcArena.h"
#include "ArcForge.h"
#include "ArcFx.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcModel.h"
#include "ArcOuest.h"
#include "ArcParole.h"
#include "ArcPate.h"
#include "ArcPlayerController.h"
#include "ArcSac.h"
#include "ArcSound.h"
#include "ArcTable.h"
#include "ArcTableCore.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	// lancer, sortir de l'objet, revenir dans sa main : en secondes, depuis le début
	constexpr float MoldHit = 0.32f, MoldOut = 0.95f, MoldBack = 1.35f;

	FLinearColor MoldColor(int32 Color)
	{
		const std::array<float, 3> C = ArcTable::ClayColor(Color);
		return FLinearColor(C[0], C[1], C[2]);
	}
	std::string MoldModel(const char* Name) { return std::string(TCHAR_TO_UTF8(*FString(ANSI_TO_TCHAR(Name)).ToLower())); }
	/** Jusqu'où il peut s'en tenir : le plus loin de son obstacle, puis un pas. */
	float MoldReach(int32 Mold, bool bHouse, const std::string& Model = std::string())
	{
		if (Model.rfind("desert_carcasse", 0) == 0) return 320.f; // longue de 13 m : son milieu est à plus de 2 m de tout bord
		switch (Mold)
		{
		case ArcTable::Roue: case ArcTable::Helice: return 310.f;
		case ArcTable::Cornes: return 200.f;
		case ArcTable::Piano: case ArcTable::Fer: return 240.f;
		case ArcTable::Cloche: return 270.f;
		default: return bHouse ? 180.f : 205.f;
		}
	}
}

// ------------------------------------------------------------------------------------------------
// La pâte qui vole
// ------------------------------------------------------------------------------------------------

AArcEmpreinte::AArcEmpreinte()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	Turning = CreateDefaultSubobject<USceneComponent>(TEXT("Tourne"));
	Turning->SetupAttachment(RootComponent);
}

AArcEmpreinte* AArcEmpreinte::Throw(AArcHero& H, int32 InMold, int32 InColor, const FVector& Top)
{
	const ArcTable::FWeapon W{ ArcTable::Molded(InMold, InColor), ArcTable::MoldForm(InMold) };
	if (W.Ps.empty()) return nullptr;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Hand = H.GetActorLocation() + FVector(0.f, 0.f, 40.f);
	AArcEmpreinte* A = H.GetWorld()->SpawnActor<AArcEmpreinte>(StaticClass(), FTransform(Hand), P);
	if (!A) return nullptr;
	A->Who = &H;
	A->From = Hand;
	A->To = Top;
	A->Mold = InMold;
	A->Color = InColor;

	const auto Show = [A](UStaticMesh* Mesh, float Scale)
	{
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(A);
		M->SetStaticMesh(Mesh);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetGenerateOverlapEvents(false);
		M->SetCanEverAffectNavigation(false);
		M->SetupAttachment(A->Turning);
		M->SetRelativeScale3D(FVector(Scale));
		if (Mesh)
		{
			M->SetRelativeLocation(-Mesh->GetBoundingBox().GetCenter() * Scale); // tourne sur elle-même
			M->SetMaterial(0, UMaterialInstanceDynamic::Create(UArcModel::Clay(), M));
		}
		M->RegisterComponent();
		return M;
	};
	ArcTable::FPiece Lump;
	Lump.K = ArcTable::Boule;
	Lump.T = 1;
	Lump.C = uint8(InColor);
	const ArcTable::FMesh Skin = ArcTable::Finish(W, 0.085);
	A->Size = float(ArcTable::Fit(Skin, W.Form));
	A->BallMesh = UArcForge::BuildMesh(A, ArcTable::Melt({ Lump }, 0.12));
	A->ArmMesh = UArcForge::BuildMesh(A, Skin);
	A->Ball = Show(A->BallMesh, 1.f);
	A->Arm = Show(A->ArmMesh, A->Size);
	A->Arm->SetVisibility(false);
	return A;
}

void AArcEmpreinte::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	AArcHero* H = Who.Get();
	if (!H || H->IsDead() || !AArcArena::IsOuest()) { Destroy(); return; } // la pâte n'a pas quitté son sac

	if (Age < MoldHit)
	{
		const float K = Age / MoldHit;
		SetActorLocation(FMath::Lerp(From, To, K) + FVector(0.f, 0.f, 70.f * FMath::Sin(K * PI)));
		return;
	}
	if (!bTouched)
	{
		bTouched = true;
		Ball->SetVisibility(false);
		Arm->SetVisibility(true);
		AArcFx::Burst(GetWorld(), To, 110.f, MoldColor(Color), 0.45f);
		ArcSound::Play(this, EArcSfx::HitHeavy, To, 0.5f, 0.85f);
	}
	const FVector Up = To + FVector(0.f, 0.f, 120.f);
	if (Age < MoldOut)
	{
		// elle sort de l'objet et grandit, en rebondissant un peu
		const float K = (Age - MoldHit) / (MoldOut - MoldHit), Grow = 1.f - FMath::Exp(-6.f * K) * FMath::Cos(14.f * K);
		SetActorLocation(FMath::Lerp(To, Up, FMath::InterpEaseOut(0.f, 1.f, K, 2.f)));
		Turning->SetRelativeScale3D(FVector(FMath::Max(0.1f, Grow)));
		Turning->SetRelativeRotation(FRotator(0.f, 360.f * K, 0.f));
		return;
	}
	if (Age < MoldBack)
	{
		const float K = FMath::InterpEaseIn(0.f, 1.f, (Age - MoldOut) / (MoldBack - MoldOut), 2.f);
		SetActorLocation(FMath::Lerp(Up, H->GetActorLocation() + FVector(0.f, 0.f, 20.f), K));
		Turning->SetRelativeRotation(FRotator(0.f, 360.f * K, 0.f));
		return;
	}
	Give(*H);
	Destroy();
}

void AArcEmpreinte::Give(AArcHero& H)
{
	UArcForge* Forge = H.GetForge();
	UArcSac* Sac = UArcSac::Of(&H);
	if (!Forge || !Sac || !UArcEmpreintes::HasRoom(H) || !Sac->Take(Color, ArcTable::MoldClay)) return;
	ArcTable::FWeapon W;
	W.Form = ArcTable::MoldForm(Mold);
	W.Ps = ArcTable::Molded(Mold, Color);
	Forge->Put(INDEX_NONE, W);
	AArcFx::Ring(GetWorld(), H.GetActorLocation() - FVector(0.f, 0.f, 80.f), 160.f, MoldColor(Color), 0.5f);
	ArcSound::Play2D(&H, EArcSfx::Anvil, 0.45f);
	if (AArcGameState* G = GetWorld()->GetGameState<AArcGameState>())
	{
		G->MulticastFeed(FString::Printf(TEXT("%s : %s"), UTF8_TO_TCHAR(ArcTable::MoldName(Mold)), UTF8_TO_TCHAR(ArcTable::MoldSays(Mold))), FLinearColor(1.f, 0.85f, 0.4f));
	}
}

// ------------------------------------------------------------------------------------------------
// Les objets
// ------------------------------------------------------------------------------------------------

UArcEmpreintes* UArcEmpreintes::Get(const UObject* Context)
{
	const UWorld* W = Context ? Context->GetWorld() : nullptr;
	return W ? W->GetSubsystem<UArcEmpreintes>() : nullptr;
}

const TArray<UArcEmpreintes::FSpot>& UArcEmpreintes::All() const
{
	if (!AArcArena::IsOuest()) { Spots.Reset(); return Spots; }
	if (Spots.Num() > 0) return Spots;
	const ArcMap::FMap& Map = AArcArena::Plan();
	const auto Add = [this](const ArcMap::FItem& I, int32 House)
	{
		const std::string Model = MoldModel(I.Name);
		const int32 Mold = ArcTable::MoldFrom(Model);
		if (Mold != ArcTable::NoMold) Spots.Add({ Mold, FVector(I.X, I.Y, AArcArena::FloorHeight(FVector(I.X, I.Y, 0.f))), MoldReach(Mold, House != INDEX_NONE, Model), House });
	};
	for (const ArcMap::FQuarter& Q : Map.Quarters) for (const ArcMap::FItem& I : Q.Items) Add(I, INDEX_NONE);
	for (size_t h = 0; h < Map.Houses.size(); ++h)
	{
		const ArcMap::FHouse& B = Map.Houses[h];
		for (const ArcMap::FItem& I : B.Items) Add(I, int32(h));
		if (const int32 Mold = ArcTable::MoldFrom(MoldModel(B.Front)); Mold != ArcTable::NoMold) Spots.Add({ Mold, FVector(B.Door.X, B.Door.Y, B.Z), MoldReach(Mold, false), INDEX_NONE }); // la cloche, depuis le seuil
	}
	return Spots;
}

int32 UArcEmpreintes::ColorOf(const AArcHero& H)
{
	const UArcSac* Sac = UArcSac::Of(&H);
	int32 Best = INDEX_NONE;
	for (int32 c = 0; Sac && c < ArcTable::NumClay; ++c) if (Sac->Count(c) >= ArcTable::MoldClay && (Best == INDEX_NONE || Sac->Count(c) > Sac->Count(Best))) Best = c;
	return Best;
}

bool UArcEmpreintes::HasRoom(const AArcHero& H)
{
	const UArcForge* Forge = H.GetForge();
	return Forge && Forge->Num() < UArcForge::Most;
}

const UArcEmpreintes::FSpot* UArcEmpreintes::Near(const AArcHero& H) const
{
	if (Flying.IsValid() || H.GetVelocity().SizeSquared2D() > 90.f * 90.f) return nullptr; // en marchant, le bouton reste la roulade
	const UArcTable* Table = UArcTable::Get(&H);
	const UArcForge* Forge = H.GetForge();
	if (!Forge || !AArcArena::IsOuest() || !Table || !Table->CanOpen(Cast<AArcPlayerController>(H.GetController()))) return nullptr;
	const UArcParole* Talk = UArcParole::Get(&H);
	if ((Talk && Talk->GetNear()) || AArcOuvrage::Near(H) || AArcEtabli::Near(H)) return nullptr; // le même bouton sert déjà à autre chose
	const UArcOuest* West = UArcOuest::Get(H.GetWorld());
	const FVector At = H.GetActorLocation();
	const FSpot* Best = nullptr;
	double Closest = MAX_dbl;
	for (const FSpot& S : All())
	{
		const double D = FVector::Dist2D(S.P, At);
		if (D > S.Reach || D / S.Reach >= Closest || FMath::Abs(S.P.Z - H.GetFeetZ()) > 170.f) continue;
		if (S.House != INDEX_NONE && !(West && West->IsInside(S.House))) continue;
		bool bHas = false;
		for (int32 i = 0; i < Forge->Num(); ++i) { const ArcTable::FPieces& Ps = Forge->Weapon(i).Ps; bHas |= ArcTable::IsMolded(Ps) && Ps[0].Mold == S.Mold; }
		if (bHas) continue;
		Closest = D / S.Reach;
		Best = &S;
	}
	return Best;
}

bool UArcEmpreintes::Press(AArcHero& H)
{
	const FSpot* S = Near(H);
	const int32 Color = S ? ColorOf(H) : INDEX_NONE;
	if (Color == INDEX_NONE || !HasRoom(H)) return false;
	Flying = AArcEmpreinte::Throw(H, S->Mold, Color, S->P + FVector(0.f, 0.f, S->Mold == ArcTable::Cloche ? 330.f : 100.f));
	if (!Flying.IsValid()) return false;
	ArcSound::Play2D(&H, EArcSfx::Whoosh, 0.4f);
	return true;
}
