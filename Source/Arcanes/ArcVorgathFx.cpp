#include "ArcVorgathFx.h"
#include "ArcBosses.h"
#include "ArcClay.h"
#include "ArcDeck.h"
#include "ArcFx.h"
#include "ArcLisible.h"
#include "ArcSound.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

AArcDragonBreath::AArcDragonBreath()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork; // après la pose du dragon : le jet sort bien de sa gueule
	bReplicates = false;
	SetCanBeDamaged(false);
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}

UInstancedStaticMeshComponent* AArcDragonBreath::Pieces(const TCHAR* Piece, const FLinearColor& Color, float Glow)
{
	UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(this);
	I->SetStaticMesh(ArcClay::Mesh(Piece));
	I->SetMobility(EComponentMobility::Movable);
	I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	I->SetGenerateOverlapEvents(false);
	I->SetCanEverAffectNavigation(false);
	I->SetCastShadow(false);
	I->SetReceivesDecals(false);
	I->SetupAttachment(Root);
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(ArcClay::Material(), I);
	Arc::SetColor(M, Color, Glow);
	I->SetMaterial(0, M);
	I->RegisterComponent();
	return I;
}

AArcFx* AArcDragonBreath::Show(UWorld* World, const FVector& Origin, const std::vector<ArcVorgath::FMark>& Marks, float Late, bool bSettled)
{
	float Longest = 0.f;
	for (const ArcVorgath::FMark& K : Marks) Longest = FMath::Max(Longest, K.Delay + K.Life);
	AArcFx* Fx = Longest > Late ? AArcFx::Spawn(World, Origin, Longest - Late) : nullptr;
	if (!Fx) return nullptr;
	Fx->MarkTelegraph();
	const FLinearColor Color = ArcLisible::Danger, Dark(Color.R * 0.3f, Color.G * 0.15f, Color.B * 0.3f);
	for (const ArcVorgath::FMark& K : Marks)
	{
		const float Delay = FMath::Max(0.f, K.Delay - Late), Life = K.Life + K.Delay - Late - Delay;
		if (Life < 0.05f) continue;
		const FVector At(K.X - Origin.X, K.Y - Origin.Y, K.bChevron ? 5.f : K.bDark ? 0.f : 3.f);
		const FVector Dir = FRotator(0.f, K.Yaw, 0.f).Vector();
		const FVector Size = K.bChevron ? FVector(K.Long / 100.f, K.Width / 100.f, 0.9f) : FVector(K.bDark ? 0.04f : 0.12f, K.Width / 100.f, K.Long / 100.f);
		FArcFxPart& Part = Fx->Add(K.bChevron ? TEXT("chevron") : TEXT("segment"), At, Size, K.bDark ? Dark : Color, K.bDark ? 0.3f : 1.5f, Life, Delay);
		Part.Rot = K.bChevron ? FRotator(0.f, K.Yaw, 0.f) : FRotationMatrix::MakeFromZX(Dir, FVector::UpVector).Rotator();
		Part.From = bSettled ? 1.f : K.bChevron ? 0.4f : 0.88f;
		Part.Grow = FMath::Min(1.f, 0.12f / Life);
		Part.To = 1.f;
		if (!K.bDark) Part.GlowEnd = 2.5f;
	}
	return Fx;
}

AArcDragonBreath* AArcDragonBreath::Start(AArcBossDragon* InDragon, const ArcVorgath::FBreath& InBreath, double FireAt)
{
	UWorld* W = InDragon ? InDragon->GetWorld() : nullptr;
	if (!W || W->GetNetMode() == NM_DedicatedServer) return nullptr;
	const float Late = FMath::Max(0.f, float(Arc::Now(InDragon) - FireAt) + InBreath.Warn()); // retard du réseau
	if (Late > InBreath.Warn() + InBreath.Sweep()) return nullptr;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArcDragonBreath* F = W->SpawnActor<AArcDragonBreath>(AArcDragonBreath::StaticClass(), FTransform::Identity, P);
	if (!F) return nullptr;
	F->Dragon = InDragon;
	F->Breath = InBreath;
	F->FireTime = FireAt;

	// L'annonce : chaque part de la zone s'efface quand le jet l'a dépassée, on voit donc toujours ce qui va encore brûler.
	std::vector<ArcVorgath::FMark> Marks;
	ArcVorgath::Marks(InBreath, Marks);
	const FVector Origin(InBreath.bSky ? InBreath.A.X : InBreath.From.X, InBreath.bSky ? InBreath.A.Y : InBreath.From.Y, InBreath.Ground + 4.f);
	F->Warning = Show(W, Origin, Marks, Late); // le bruit de l'annonce vient de la table des sons

	// même ordre que ArcVorgath::EPuff ; lueur basse : plus forte, elle efface les plis de la pâte
	F->Series.Add(F->Pieces(TEXT("boum"), FLinearColor(1.f, 0.95f, 0.75f), 1.1f));
	F->Series.Add(F->Pieces(TEXT("boum"), FLinearColor(1.f, 1.f, 1.f), 0.8f));
	F->Series.Add(F->Pieces(TEXT("boum"), FLinearColor(1.f, 0.6f, 0.5f), 0.5f));
	F->Series.Add(F->Pieces(TEXT("langue_1"), FLinearColor(1.f, 1.f, 1.f), 0.75f));
	F->Series.Add(F->Pieces(TEXT("volute"), FLinearColor(0.32f, 0.27f, 0.28f), 0.f));
	UPointLightComponent* L = NewObject<UPointLightComponent>(F);
	L->SetupAttachment(F->Root);
	L->SetIntensityUnits(ELightUnits::Candelas);
	L->SetAttenuationRadius(1300.f);
	L->SetLightColor(FLinearColor(1.f, 0.45f, 0.12f));
	L->SetCastShadows(false);
	Arc::SoftLight(L);
	L->SetIntensity(0.f);
	L->RegisterComponent();
	F->Light = L;
	return F;
}

void AArcDragonBreath::Stop()
{
	if (IsValid(Warning)) Warning->Destroy();
	Destroy();
}

void AArcDragonBreath::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AArcBossDragon* D = Dragon.Get();
	if (!D || D->IsDead()) { Stop(); return; }
	const float T = float(Arc::Now(this) - FireTime);
	if (T < 0.f) return;
	if (T > Breath.Sweep() + ArcVorgath::JetFly + ArcVorgath::JetFade) { Destroy(); return; }

	const FVector Mouth = D->GetMouth();
	ArcVorgath::Jet(Breath, T, float(Mouth.X), float(Mouth.Y), float(Mouth.Z), Puffs);
	for (TArray<FTransform>& B : Batch) B.Reset();
	for (const ArcVorgath::FPuff& P : Puffs)
	{
		// les pièces longues poussent vers +Z : couchées dans le sens du jet
		const FQuat Rot = ArcVorgath::IsAlong(P.Kind) ? FRotationMatrix::MakeFromZX(FRotator(P.Pitch, P.Yaw, 0.f).Vector(), FVector::UpVector).ToQuat() : FRotator(P.Pitch, P.Yaw, 0.f).Quaternion();
		Batch[int32(P.Kind)].Add(FTransform(Rot, FVector(P.X, P.Y, P.Z), FVector(P.Size, P.Size, P.Size * P.Long)));
	}
	for (int32 k = 0; k < Series.Num(); ++k)
	{
		UInstancedStaticMeshComponent* I = Series[k];
		const TArray<FTransform>& B = Batch[k];
		for (int32 n = I->GetInstanceCount() - 1; n >= B.Num(); --n) I->RemoveInstance(n);
		const int32 Kept = I->GetInstanceCount();
		for (int32 n = 0; n < B.Num(); ++n)
		{
			if (n < Kept) I->UpdateInstanceTransform(n, B[n], true, false, true);
			else I->AddInstance(B[n], true);
		}
		I->MarkRenderStateDirty();
	}

	const ArcVorgath::FPt E = Breath.End(T);
	const float Fade = FMath::Clamp(T / 0.15f, 0.f, 1.f) * FMath::Clamp((Breath.Sweep() + 0.3f - T) / 0.3f, 0.f, 1.f);
	Light->SetWorldLocation(FMath::Lerp(Mouth, FVector(E.X, E.Y, Breath.Ground), 0.6f) + FVector(0, 0, 220));
	Light->SetIntensity((UArcDeck::IsFast() ? 0.f : 110.f) * Fade * (0.9f + 0.1f * FMath::Sin(T * 47.f)));
	if (NextRoar <= 0.f && ArcSound::Cue(this, TEXT("dragon_feu"), Mouth)) NextRoar = 1000.f; // l'enregistrement dure tout le jet
	if (T >= NextRoar && T < Breath.Sweep())
	{
		// un grondement continu : le même son grave, relancé avant qu'il ne retombe
		ArcSound::Play(this, NextRoar <= 0.f ? EArcSfx::Boom : EArcSfx::Whoosh, FVector(E.X, E.Y, Breath.Ground), 0.9f, 0.6f);
		NextRoar = T + 0.22f;
	}
}
