#include "ArcClay.h"
#include "ArcEncre.h"
#include "ArcDeck.h"
#include "ArcLisible.h"
#include "ArcTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace ArcClay
{
	UStaticMesh* Mesh(const TCHAR* Piece)
	{
		// l'absence est aussi retenue : pas de recherche sur disque à chaque étincelle
		static TMap<FName, TWeakObjectPtr<UStaticMesh>> Cache;
		static TSet<FName> Missing;
		const FName Key(Piece);
		if (const TWeakObjectPtr<UStaticMesh>* Hit = Cache.Find(Key)) if (Hit->IsValid()) return Hit->Get();
		UStaticMesh* M = nullptr;
		if (!Missing.Contains(Key))
		{
			const FString Path = FString::Printf(TEXT("/Game/Arc/Effets/SM_%s.SM_%s"), Piece, Piece);
			M = LoadObject<UStaticMesh>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (!M) Missing.Add(Key);
		}
		if (!M)
		{
			const FString N(Piece);
			const TCHAR* Shape = N.StartsWith(TEXT("flamme")) || N == TEXT("eclat") || N == TEXT("pointe") ? TEXT("Cone")
				: N == TEXT("segment") || N == TEXT("anneau") || N == TEXT("flaque") ? TEXT("Cylinder") : TEXT("Sphere");
			return Arc::Shape(Shape);
		}
		Cache.Add(Key, M);
		return M;
	}

	UMaterialInterface* Material()
	{
		static TWeakObjectPtr<UMaterialInterface> Cached;
		if (!Cached.IsValid())
		{
			UMaterialInterface* M = ArcEncre::On() ? LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Arc/BD/M_ArgileFxBD.M_ArgileFxBD"), nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
			if (!M) M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Arc/Effets/M_ArgileFx.M_ArgileFx"), nullptr, LOAD_NoWarn | LOAD_Quiet);
			Cached = M ? M : Arc::BaseMaterial();
		}
		return Cached.Get();
	}

	UMaterialInterface* Ink()
	{
		static TWeakObjectPtr<UMaterialInterface> Cached;
		static bool bMissing = false;
		if (!Cached.IsValid() && !bMissing)
		{
			Cached = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Arc/Effets/M_Contour.M_Contour"), nullptr, LOAD_NoWarn | LOAD_Quiet);
			bMissing = !Cached.IsValid();
		}
		return Cached.Get();
	}

	UStaticMeshComponent* Add(AActor* Owner, USceneComponent* Parent, const TCHAR* Piece, const FVector& Loc,
		const FRotator& Rot, const FVector& Scale, const FLinearColor& Color, float Glow)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
		C->SetStaticMesh(Mesh(Piece));
		UArcDeck::Simplify(C);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);
		C->SetupAttachment(Parent);
		C->SetRelativeLocationAndRotation(Loc, Rot);
		C->SetRelativeScale3D(Scale);
		C->SetMaterial(0, UMaterialInstanceDynamic::Create(Material(), C));
		Tint(C, Color, Glow);
		C->RegisterComponent();
		Owner->AddInstanceComponent(C);
		return C;
	}

	void Tint(UStaticMeshComponent* C, const FLinearColor& Color, float Glow)
	{
		if (C) Arc::SetColor(Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)), Color, Glow);
	}

	EArcStyle StyleOf(const FLinearColor& Color)
	{
		struct FRef { FLinearColor C; EArcStyle S; };
		static const FRef Refs[] = {
			{ FLinearColor(1.f, 0.32f, 0.04f), EArcStyle::Feu }, { FLinearColor(1.f, 0.55f, 0.15f), EArcStyle::Feu },
			{ FLinearColor(0.35f, 0.88f, 1.f), EArcStyle::Froid },
			{ FLinearColor(1.f, 0.95f, 0.3f), EArcStyle::Foudre },
			{ FLinearColor(0.15f, 0.55f, 1.f), EArcStyle::Eau }, { FLinearColor(0.1f, 0.8f, 0.75f), EArcStyle::Eau }, { FLinearColor(0.5f, 0.75f, 1.f), EArcStyle::Eau },
			{ FLinearColor(0.42f, 1.f, 0.2f), EArcStyle::Poison },
			{ FLinearColor(0.55f, 0.36f, 0.12f), EArcStyle::Huile },
			{ FLinearColor(0.65f, 0.45f, 1.f), EArcStyle::Arcane }, { FLinearColor(0.5f, 0.15f, 0.6f), EArcStyle::Arcane },
			{ FLinearColor(1.f, 0.9f, 0.5f), EArcStyle::Sacre }, { FLinearColor(1.f, 0.8f, 0.25f), EArcStyle::Sacre },
			{ FLinearColor(1.f, 0.85f, 0.62f), EArcStyle::Neutre }, { FLinearColor(0.85f, 0.78f, 0.62f), EArcStyle::Neutre }, { FLinearColor(0.7f, 0.75f, 0.85f), EArcStyle::Neutre },
			{ FLinearColor(0.9f, 0.8f, 0.6f), EArcStyle::Neutre },
			{ FLinearColor(1.f, 0.3f, 0.25f), EArcStyle::Sang },
			{ FLinearColor(0.8f, 0.85f, 0.9f), EArcStyle::Fumee }, { FLinearColor(0.72f, 0.96f, 0.88f), EArcStyle::Fumee }, // vapeur, vent
		};
		const float Max = FMath::Max3(Color.R, Color.G, Color.B);
		if (Max < 0.02f) return EArcStyle::Fumee;
		if (Color.Equals(ArcLisible::Danger, 0.02f)) return EArcStyle::Danger;
		float Best = 1e9f;
		EArcStyle Out = EArcStyle::Neutre;
		for (const FRef& R : Refs)
		{
			const float RM = FMath::Max3(R.C.R, R.C.G, R.C.B);
			// teinte d'abord ; l'intensité ne sert qu'à départager (acier contre fumée, huile contre feu)
			const FVector D(Color.R / Max - R.C.R / RM, Color.G / Max - R.C.G / RM, Color.B / Max - R.C.B / RM);
			const float Dist = D.SizeSquared() + 0.15f * FMath::Square(FMath::Min(Max, 1.f) - RM);
			if (Dist < Best) { Best = Dist; Out = R.S; }
		}
		return Out;
	}

	float Step(float Time)
	{
		// ces réglages sont déclarés avec l'animation des personnages ; sans eux, tout reste fluide
		static IConsoleVariable* On = nullptr;
		static IConsoleVariable* Fps = nullptr;
		if (!On) On = IConsoleManager::Get().FindConsoleVariable(TEXT("arc.StopMotion"));
		if (!Fps) Fps = IConsoleManager::Get().FindConsoleVariable(TEXT("arc.StopMotionFps"));
		if (!On || On->GetInt() == 0) return Time;
		const float F = Fps ? FMath::Clamp(Fps->GetFloat(), 4.f, 60.f) : 12.f;
		return FMath::FloorToFloat(Time * F + 0.001f) / F;
	}
}
