#include "ArcSageCorps.h"
#include "ArcModel.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
	constexpr float SageSeen = 4500.f; // de la caméra : plus loin, la boucane ne se dessine plus

	// ArcSageCore est en mètres, Y négatif devant ; un maillage du jeu est en centimètres, Y positif devant : c'est un miroir, les angles autour de X et de Z changent de sens
	FVector SagePoint(const ArcSage::FV& P) { return FVector(P.X * 100.f, -P.Y * 100.f, P.Z * 100.f); }
	FQuat SageTurn(float X, float Y, float Z)
	{
		return FQuat(FVector::UnitZ(), FMath::DegreesToRadians(-Z)) * FQuat(FVector::UnitY(), FMath::DegreesToRadians(Y)) * FQuat(FVector::UnitX(), FMath::DegreesToRadians(-X));
	}
}

UArcSageCorps* UArcSageCorps::Wear(UArcModel* InBody)
{
	UStaticMeshComponent* Old = InBody ? InBody->Piece(TEXT("langue")) : nullptr;
	if (!Old || !InBody->Piece(TEXT("fumee"))) return nullptr;
	UArcSageCorps* C = NewObject<UArcSageCorps>(InBody->GetOwner());
	C->RegisterComponent();
	C->Body = InBody;
	C->Tuning.bFixe = true;
	// sa langue et sa fumée figées laissent la place à celles qui bougent
	Old->SetVisibility(false);
	InBody->Piece(TEXT("fumee"))->SetVisibility(false);
	C->Tongue = C->Sheet(Old);
	C->Smoke = C->Sheet(InBody);
	C->Drool = C->Sheet(InBody);
	C->Play(0.f, false);
	return C;
}

UProceduralMeshComponent* UArcSageCorps::Sheet(USceneComponent* Under)
{
	UProceduralMeshComponent* S = NewObject<UProceduralMeshComponent>(GetOwner());
	S->SetupAttachment(Under);
	S->SetMobility(EComponentMobility::Movable);
	S->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	S->SetGenerateOverlapEvents(false);
	S->SetCanEverAffectNavigation(false);
	S->SetReceivesDecals(false);
	S->SetCastShadow(false);
	S->RegisterComponent();
	return S;
}

void UArcSageCorps::Draw(UProceduralMeshComponent& On, int32 Section, const ArcSage::FMesh& M, bool bSameFaces)
{
	const int32 Num = int32(M.P.size());
	if (Num == 0) { On.ClearMeshSection(Section); return; }
	TArray<FVector> Points, Normals;
	TArray<FLinearColor> Colors;
	Points.Reserve(Num);
	Normals.Reserve(Num);
	Colors.Reserve(Num);
	for (int32 i = 0; i < Num; ++i)
	{
		const ArcSage::FV& N = M.N[size_t(i)];
		const float* C = &M.C[size_t(i) * 4];
		Points.Add(SagePoint(M.P[size_t(i)]));
		Normals.Add(FVector(N.X, -N.Y, N.Z));
		Colors.Add(FLinearColor(C[0], C[1], C[2], C[3]));
	}
	const FProcMeshSection* Had = On.GetProcMeshSection(Section);
	if (bSameFaces && Had && Had->ProcVertexBuffer.Num() == Num)
	{
		On.UpdateMeshSection_LinearColor(Section, Points, Normals, TArray<FVector2D>(), Colors, TArray<FProcMeshTangent>(), false);
		return;
	}
	TArray<int32> Faces;
	Faces.Reserve(int32(M.F.size() / 4 * 6));
	for (size_t k = 0; k + 3 < M.F.size(); k += 4) Faces.Append({ M.F[k], M.F[k + 1], M.F[k + 2], M.F[k], M.F[k + 2], M.F[k + 3] });
	On.CreateMeshSection_LinearColor(Section, Points, Faces, Normals, TArray<FVector2D>(), Colors, TArray<FProcMeshTangent>(), false, false);
	On.SetMaterial(Section, Body->BodyMID);
}

void UArcSageCorps::Play(float DeltaSeconds, bool bSpeaks)
{
	if (!Body || !Tongue || !Smoke || !Drool) return;
	Time = FMath::Fmod(Time + DeltaSeconds, ArcSage::Loop);
	const ArcSage::FPose P = ArcSage::Pose(Time, Tuning);
	const FVector Size(P.Wide, P.Wide, P.Tall);
	Body->PoseMesh(TEXT("corps"), SageTurn(P.BodyX, P.BodyY, P.BodyZ), FVector(0.f, 0.f, P.Height * 100.f), Size);
	Body->PoseMesh(TEXT("tete"), SageTurn(P.HeadX, P.HeadY, P.HeadZ));
	Body->PoseMesh(TEXT("bras_g"), SageTurn(P.ArmX, -P.ArmL, 0.f));
	Body->PoseMesh(TEXT("bras_d"), SageTurn(P.ArmX, P.ArmR, 0.f));
	const TCHAR* const Leaves[3] = { TEXT("feuille_haut"), TEXT("feuille_g"), TEXT("feuille_d") };
	for (int32 i = 0; i < 3; ++i) Body->PoseMesh(Leaves[i], SageTurn(P.Leaf[i][0], P.Leaf[i][1], 0.f));
	Body->SetFace(bSpeaks || P.Face ? EArcFace::Content : EArcFace::Neutre);

	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const bool bSeen = !PC || !PC->PlayerCameraManager || FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(), Body->GetComponentLocation()) < SageSeen;
	if (Smoke->IsVisible() != bSeen) { Smoke->SetVisibility(bSeen); Drool->SetVisibility(bSeen); }
	if (!bSeen && Tongue->GetNumSections() > 0) return; // la langue garde sa forme : à cette distance, personne ne la voit bouger
	using ArcSage::EForme;
	Draw(*Tongue, 0, ArcSage::Forme(Time, EForme::Langue, Bones, Tuning), true);
	Draw(*Smoke, 0, ArcSage::Forme(Time, EForme::Boucane, Bones, Tuning), true);
	Draw(*Smoke, 1, ArcSage::Forme(Time, EForme::Ronds, Bones, Tuning), true);
	Draw(*Smoke, 2, ArcSage::Forme(Time, EForme::Anneau, Bones, Tuning), true);
	Draw(*Drool, 0, ArcSage::Forme(Time, EForme::Bave, Bones, Tuning), false);
}
