#include "ArcModel.h"
#include "ArcDeck.h"
#include "ArcEncre.h"
#include "ArcHero.h"
#include "ArcHeroAnim.h"
#include "ArcMonsterAnim.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"

static TAutoConsoleVariable<int32> CVarArcStopMotion(TEXT("arc.StopMotion"), 0,
	TEXT("Personnages animés image par image, façon stop motion : 1 = activé, 0 = fluide (touche P en jeu)."));
static TAutoConsoleVariable<float> CVarArcHeroHead(TEXT("arc.TeteHeros"), 1.22f,
	TEXT("Taille de la tête des héros jouables, chapeau et visage compris (1 = d'origine). Les zombies et les champions n'y touchent pas."));
static TAutoConsoleVariable<float> CVarArcStopMotionFps(TEXT("arc.StopMotionFps"), 20.f,
	TEXT("Nombre de poses par seconde en stop motion."));

namespace
{
	struct FArcPieceDef
	{
		const TCHAR* Model;
		const TCHAR* Piece;
		const TCHAR* Parent;
		FVector Pivot;
	};

	const FArcPieceDef PieceDefs[] =
	{
#include "ArcModelData.inl"
	};

	const TCHAR* FaceNames[] = { TEXT("visage_neutre"), TEXT("visage_attaque"), TEXT("visage_touche"), TEXT("visage_mort"), TEXT("visage_content"), TEXT("visage_peur") };
	static_assert(UE_ARRAY_COUNT(FaceNames) == int32(EArcFace::Count), "un maillage par expression");

	/** Sans regarder les majuscules : dans le jeu empaqueté, un FName garde celles du premier texte lu (« Pistolero » au lieu de « pistolero »). */
	bool SameModel(const TCHAR* A, const TCHAR* B) { return FCString::Stricmp(A, B) == 0; }

	/** Les maillages importés regardent vers +Y ; les personnages du jeu vers +X. */
	const FQuat& MeshToActor()
	{
		static const FQuat Q = FRotator(0.f, -90.f, 0.f).Quaternion();
		return Q;
	}
}

UStaticMesh* UArcModel::Mesh(const FString& Model, const FString& Piece)
{
	if (ArcEncre::On() && Piece != TEXT("photo")) // la toile d'une photo garde son modèle d'avant : la version BD perd la place de l'image
	{
		// un modèle pas encore passé dans le style « BD » garde sa version d'avant
		const FString Drawn = FString::Printf(TEXT("/Game/Arc/BD/%s/SM_%s"), *Model, *Piece);
		if (FindPackage(nullptr, *Drawn) || FPackageName::DoesPackageExist(Drawn))
		{
			if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("%s.SM_%s"), *Drawn, *Piece), nullptr, LOAD_NoWarn | LOAD_Quiet)) return M;
		}
	}
	const FString Path = FString::Printf(TEXT("/Game/Arc/Modeles/%s/SM_%s.SM_%s"), *Model, *Piece, *Piece);
	return LoadObject<UStaticMesh>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
}

UMaterialInterface* UArcModel::Clay()
{
	if (ArcEncre::On())
	{
		if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Arc/BD/M_ArgileBD.M_ArgileBD"), nullptr, LOAD_NoWarn | LOAD_Quiet)) return M;
	}
	return LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Arc/Modeles/M_Argile.M_Argile"), nullptr, LOAD_NoWarn | LOAD_Quiet);
}

TSharedPtr<FStreamableHandle> UArcModel::Preload(const TCHAR* Model)
{
	TArray<FSoftObjectPath> Paths;
	auto Want = [&](const TCHAR* Piece)
	{
		FString Package = FString::Printf(TEXT("/Game/Arc/BD/%s/SM_%s"), Model, Piece);
		if (!ArcEncre::On() || FCString::Strcmp(Piece, TEXT("photo")) == 0 || !FPackageName::DoesPackageExist(Package)) Package = FString::Printf(TEXT("/Game/Arc/Modeles/%s/SM_%s"), Model, Piece);
		if (FPackageName::DoesPackageExist(Package)) Paths.Add(FSoftObjectPath(FString::Printf(TEXT("%s.SM_%s"), *Package, Piece)));
	};
	for (const FArcPieceDef& D : PieceDefs)
	{
		if (!SameModel(D.Model, Model)) continue;
		if (FCString::Strcmp(D.Piece, TEXT("visage")) != 0) Want(D.Piece);
		else for (const TCHAR* F : FaceNames) Want(F);
	}
	return Paths.Num() > 0 ? UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths) : nullptr;
}

void UArcModel::ForEachDef(const TCHAR* Model, TFunctionRef<void(const TCHAR* Piece, const TCHAR* Parent, const FVector& Pivot)> Fn)
{
	for (const FArcPieceDef& D : PieceDefs)
	{
		if (SameModel(D.Model, Model)) Fn(D.Piece, D.Parent, D.Pivot);
	}
}

UArcModel* UArcModel::Build(AActor* Owner, USceneComponent* Parent, const TCHAR* Model, float InScale)
{
	UMaterialInterface* Mat = Clay();
	if (!Owner || !Parent || !Mat || !Mesh(Model, TEXT("corps"))) return nullptr;

	UArcModel* M = NewObject<UArcModel>(Owner);
	M->SetupAttachment(Parent);
	M->SetRelativeRotation(MeshToActor());
	M->SetRelativeScale3D(FVector(InScale));
	M->RegisterComponent();
	M->BodyMID = UMaterialInstanceDynamic::Create(Mat, M);
	M->WeaponMID = UMaterialInstanceDynamic::Create(Mat, M);
	if (Owner->IsA<AArcCharacterBase>()) // contour plus épais, sans hachures (Art/source/encre.hlsl)
	{
		M->BodyMID->SetScalarParameterValue(TEXT("Perso"), 1.f);
		M->WeaponMID->SetScalarParameterValue(TEXT("Perso"), 1.f);
	}
	M->bBigHead = UArcHeroAnim::IsHeroModel(Model);
	M->Age = FMath::FRand() * 10.f; // les monstres d'un groupe ne respirent pas ensemble

	for (const FArcPieceDef& D : PieceDefs)
	{
		if (!SameModel(D.Model, Model)) continue;
		const bool bFace = FCString::Strcmp(D.Piece, TEXT("visage")) == 0;
		if (bFace)
		{
			for (const TCHAR* F : FaceNames) M->Faces.Add(Mesh(Model, F));
		}
		UStaticMesh* SM = bFace ? M->Faces[0].Get() : Mesh(Model, D.Piece);
		if (!SM) continue;
		USceneComponent* Under = M;
		if (const TObjectPtr<UStaticMeshComponent>* Up = M->Pieces.Find(FName(D.Parent))) Under = *Up;

		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
		C->SetStaticMesh(SM);
		if (!bFace && !Owner->IsA<AArcHero>()) UArcDeck::Simplify(C); // les héros et les visages gardent leur finesse
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetReceivesDecals(false); // l'eau et la suie du sol ne montent pas sur les pieds
		C->SetupAttachment(Under);
		C->SetRelativeLocation(D.Pivot);
		C->SetMaterial(0, FCString::Strcmp(D.Piece, TEXT("arme")) == 0 ? M->WeaponMID : M->BodyMID);
		C->RegisterComponent();
		M->Pieces.Add(FName(D.Piece), C);
		M->Pivots.Add(FName(D.Piece), D.Pivot);
	}
	float Top = 0.f;
	for (const auto& P : M->Pieces)
	{
		const FTransform T = P.Value->GetComponentTransform().GetRelativeTransform(M->GetComponentTransform());
		Top = FMath::Max(Top, float(P.Value->GetStaticMesh()->GetBoundingBox().TransformBy(T).Max.Z));
	}
	M->Size = FMath::Clamp(Top / 220.f, 0.5f, 1.6f);
	M->SetFace(EArcFace::Neutre);
	M->HeroAnim = UArcHeroAnim::For(Owner, Model);
	if (M->bBigHead) M->Pose(TEXT("tete"), FRotator::ZeroRotator);
	if (M->HeroAnim) M->PoseHero(0.f); // corps reconstruit en plein geste : pas d'image au repos
	return M;
}

void UArcModel::Clear()
{
	for (auto& P : Pieces)
	{
		if (P.Value) P.Value->DestroyComponent();
	}
	Pieces.Reset();
	DestroyComponent();
}

UStaticMeshComponent* UArcModel::Piece(const TCHAR* Name) const
{
	const TObjectPtr<UStaticMeshComponent>* P = Pieces.Find(FName(Name));
	return P ? P->Get() : nullptr;
}

void UArcModel::SetFace(EArcFace F)
{
	if (F == Face) return;
	Face = F;
	UStaticMeshComponent* C = Piece(TEXT("visage"));
	if (C && Faces.IsValidIndex(int32(F)) && Faces[int32(F)]) C->SetStaticMesh(Faces[int32(F)]);
}

void UArcModel::Pose(const TCHAR* Name, const FRotator& Rot, const FVector& Offset, const FVector& Scale)
{
	UStaticMeshComponent* C = Piece(Name);
	if (!C) return;
	// Rot et Offset sont donnés dans le repère du personnage (+X avant, +Y droite), puis ramenés dans celui du maillage.
	const FQuat& Q = MeshToActor();
	FVector Home = Pivots.FindRef(FName(Name));
	FVector Size3 = Scale;
	if (bBigHead && FCString::Strcmp(Name, TEXT("tete")) == 0)
	{
		// Le visage et le chapeau sont attachés à la tête : ils grandissent avec elle. Le pivot monte un peu, pour que le menton
		// n'entre pas dans les épaules.
		const float Head = FMath::Clamp(CVarArcHeroHead.GetValueOnGameThread(), 0.5f, 2.f);
		Home.Z += 27.f * (Head - 1.f);
		Size3 *= Head;
	}
	// en un seul appel : chaque déplacement recalcule aussi toutes les pièces attachées dessous
	C->SetRelativeLocationAndRotation(Home + Q.UnrotateVector(Offset), Q.Inverse() * Rot.Quaternion() * Q);
	C->SetRelativeScale3D(Size3);
}

void UArcModel::PoseMesh(const TCHAR* Name, const FQuat& Rot, const FVector& Offset, const FVector& Scale)
{
	UStaticMeshComponent* C = Piece(Name);
	if (!C) return;
	C->SetRelativeLocationAndRotation(Pivots.FindRef(FName(Name)) + Offset, Rot);
	C->SetRelativeScale3D(Scale);
}

void UArcModel::PoseHero(float Dt)
{
	for (const FArcHeroPiece& H : HeroAnim->Evaluate(Dt)) Pose(H.Name, H.Rot, H.Offset, H.Scale);
	SetFace(EArcFace(HeroAnim->GetFace()));
}

void UArcModel::Animate(float Dt, const FArcPose& P)
{
	// Stop motion : la pose reste figée entre deux images. Seule l'image est saccadée, jamais le déplacement ni les coups.
	// Un changement d'expression ou le départ d'une frappe tombe toujours sur une nouvelle image, pour rester lisible.
	Held += Dt;
	if (UArcMonsterAnim* Anim = GetOwner() ? GetOwner()->FindComponentByClass<UArcMonsterAnim>() : nullptr)
	{
		// Monstres et boss : animations détaillées (ArcMonsterAnimCore), même réglage de stop motion.
		if (CVarArcStopMotion.GetValueOnGameThread() != 0 && !Anim->HasCue(Dt) && Held < 1.f / FMath::Clamp(CVarArcStopMotionFps.GetValueOnGameThread(), 2.f, 60.f)) return;
		Anim->Step(Held, GetAttachParent(), float(GetRelativeScale3D().X));
		Held = 0.f;
		SetFace(EArcFace(Anim->GetFace()));
		Anim->ForEachPiece([this](const TCHAR* Name, const FRotator& Rot, const FVector& Offset, const FVector& Scale) { Pose(Name, Rot, Offset, Scale); });
		return;
	}
	bool bCue = P.Face != Face || (P.Strike > 0.f && !bStriking);
	if (HeroAnim)
	{
		bCue = HeroAnim->Watch(Dt, P);
		// Les héros ont leur propre chute et leur propre réveil : on annule la bascule d'un bloc.
		if (USceneComponent* Up = GetAttachParent()) Up->SetRelativeRotation(FRotator::ZeroRotator);
	}
	if (CVarArcStopMotion.GetValueOnGameThread() != 0 && !bCue && Held < 1.f / FMath::Clamp(CVarArcStopMotionFps.GetValueOnGameThread(), 2.f, 60.f)) return;
	Dt = Held;
	Held = 0.f;
	bStriking = P.Strike > 0.f;

	if (HeroAnim)
	{
		PoseHero(Dt);
		return;
	}

	SetFace(P.Face);
	if (P.Face == EArcFace::Mort) return; // la chute est faite par la racine du personnage
	Age += Dt;
	Walk = FMath::FInterpTo(Walk, P.Speed > 30.f ? 1.f : 0.f, Dt, 10.f);
	Stride += Dt * FMath::Clamp(P.Speed / (55.f * Size), 5.f, 13.f);

	const float Hit = P.Strike;
	const float Wind = P.Back;
	const float S = FMath::Sin(Stride);
	const float Breath = 0.015f * FMath::Sin(Age * 2.2f);
	const float Squash = 0.09f * Hit;

	if (Piece(TEXT("milieu"))) // tentacule : trois morceaux qui ondulent avec du retard
	{
		Pose(TEXT("corps"), FRotator(5.f * FMath::Sin(Age * 1.7f), 0.f, 5.f * FMath::Cos(Age * 1.3f)));
		Pose(TEXT("milieu"), FRotator(9.f * FMath::Sin(Age * 1.7f - 0.7f) + 25.f * Wind - 55.f * Hit, 0.f, 9.f * FMath::Cos(Age * 1.3f - 0.7f)));
		Pose(TEXT("bout"), FRotator(16.f * FMath::Sin(Age * 1.7f - 1.4f) + 30.f * Wind - 45.f * Hit, 0.f, 14.f * FMath::Cos(Age * 1.3f - 1.4f)));
		return;
	}

	if (Piece(TEXT("aile_g"))) // dragon : ailes déployées en vol, relevées et repliées au sol
	{
		Air = FMath::FInterpTo(Air, P.Fly, Dt, 4.f);
		Flap += Dt * FMath::Lerp(1.5f, 5.f, Air);
		const float Up = FMath::Lerp(28.f + 4.f * FMath::Sin(Flap), 32.f * FMath::Sin(Flap), Air);
		const float Tip = FMath::Lerp(-30.f, 26.f * FMath::Sin(Flap - 0.8f), Air);
		const float Sweep = FMath::Lerp(38.f, 4.f, Air);
		Pose(TEXT("aile_g"), FRotator(0.f, -Sweep, Up));
		Pose(TEXT("aile_d"), FRotator(0.f, Sweep, -Up));
		Pose(TEXT("aile_g_bout"), FRotator(0.f, -Sweep, Tip));
		Pose(TEXT("aile_d_bout"), FRotator(0.f, Sweep, -Tip));
		Pose(TEXT("corps"), FRotator(6.f * Wind - 7.f * Hit, 0.f, 0.f), FVector(0.f, 0.f, -10.f * Air * FMath::Sin(Flap)),
			FVector(1.f, 1.f, 1.f + Breath - 0.4f * Squash));
		Pose(TEXT("cou"), FRotator(22.f * Wind - 30.f * Hit - 18.f * Air + 3.f * FMath::Sin(Age * 1.3f), 5.f * FMath::Sin(Age * 0.7f), 0.f));
		Pose(TEXT("tete"), FRotator(-12.f * Wind + 14.f * Hit + 14.f * Air + 3.f * FMath::Sin(Age * 1.3f - 0.8f), 0.f, 0.f));
		const TCHAR* Tail[] = { TEXT("queue_1"), TEXT("queue_2"), TEXT("queue_3") };
		for (int32 i = 0; i < 3; ++i) Pose(Tail[i], FRotator(4.f * FMath::Sin(Age * 1.1f - i * 0.6f), (8.f + 5.f * i) * FMath::Sin(Age * 1.6f - i * 0.8f), 0.f));
		const float G = 14.f * Walk * (1.f - Air);
		Pose(TEXT("jambe_avg"), FRotator(G * S - 45.f * Air, 0.f, 0.f));
		Pose(TEXT("jambe_ard"), FRotator(G * S - 55.f * Air, 0.f, 0.f));
		Pose(TEXT("jambe_avd"), FRotator(-G * S - 45.f * Air, 0.f, 0.f));
		Pose(TEXT("jambe_arg"), FRotator(-G * S - 55.f * Air, 0.f, 0.f));
		return;
	}

	const bool bLegs = Piece(TEXT("jambe_g")) != nullptr;
	const float Lean = -13.f * Walk + 14.f * Wind - 16.f * Hit;
	const float Sway = bLegs ? 0.f : 7.f * FMath::Sin(Age * 3.f); // anguille, follet, pieuvre
	const float Rise = bLegs ? 9.f * Size * Walk * FMath::Abs(S) : 0.f;
	Pose(TEXT("corps"), FRotator(Lean, 0.f, bLegs ? 4.f * Walk * S : Sway), FVector(0.f, 0.f, Rise),
		FVector(1.f - Breath * 0.5f + Squash, 1.f - Breath * 0.5f + Squash, 1.f + Breath - Squash));

	// La tête reste levée vers la caméra du haut et suit le corps avec un quart de temps de retard.
	Pose(TEXT("tete"), FRotator(16.f - Lean * 0.5f + 5.f * Walk * FMath::Sin(Stride * 2.f - HALF_PI), 0.f, 4.f * FMath::Sin(Age * 1.1f)));
	Pose(TEXT("machoire"), FRotator(-10.f * FMath::Max(Wind, Hit) - 3.f * Walk * FMath::Abs(S), 0.f, 0.f));
	Pose(TEXT("casserole"), FRotator(4.f * Walk * FMath::Sin(Stride * 2.f), 0.f, 3.f * FMath::Sin(Age * 1.4f)));
	Pose(TEXT("couronne"), FRotator(2.f * FMath::Sin(Age * 0.9f), 0.f, 3.f * FMath::Sin(Age * 1.1f)));

	const UStaticMeshComponent* Weapon = Piece(TEXT("arme"));
	const bool bLeftWeapon = Weapon && Weapon->GetAttachParent() == Piece(TEXT("bras_g")); // l'archer tient son arc à gauche
	const float Swing = 55.f * Wind - 85.f * Hit;
	const float Reach = 22.f * Size * Hit;
	const float Idle = 18.f * Walk * S + 3.f * FMath::Sin(Age * 2.2f);
	Pose(TEXT("bras_d"), FRotator(bLeftWeapon ? Idle : Swing + Idle * 0.4f, 0.f, 0.f), FVector(bLeftWeapon ? -14.f * Wind : Reach, 0.f, 0.f));
	Pose(TEXT("bras_g"), FRotator(bLeftWeapon ? 6.f * Hit : -Idle, 0.f, 0.f), FVector(bLeftWeapon ? 12.f * Size * FMath::Max(Wind, Hit) : 0.f, 0.f, 0.f));

	const float Step = 17.f * Size * Walk;
	const float Lift = 15.f * Size * Walk;
	const float C = FMath::Cos(Stride);
	Pose(TEXT("jambe_g"), FRotator(12.f * Walk * C, 0.f, 0.f), FVector(Step * S, 0.f, Lift * FMath::Max(0.f, C)));
	Pose(TEXT("jambe_d"), FRotator(-12.f * Walk * C, 0.f, 0.f), FVector(-Step * S, 0.f, Lift * FMath::Max(0.f, -C)));
}

void UArcModel::Flicker(float Time)
{
	const float A = FMath::Sin(Time * 9.f + Age), B = FMath::Sin(Time * 13.f + Age * 2.f);
	Pose(TEXT("flamme_1"), FRotator(4.f * B, 0.f, 5.f * A), FVector::ZeroVector, FVector(1.f, 1.f, 1.f + 0.14f * A));
	Pose(TEXT("flamme_2"), FRotator(6.f * A, 0.f, 6.f * B), FVector::ZeroVector, FVector(1.f, 1.f, 1.f + 0.2f * B));
}
