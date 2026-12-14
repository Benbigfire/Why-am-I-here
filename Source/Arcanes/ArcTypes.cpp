#include "ArcTypes.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"

namespace Arc
{
	FString StatusName(EArcStatus S)
	{
		switch (S)
		{
		case EArcStatus::Wet: return TEXT("Mouillé");
		case EArcStatus::Burning: return TEXT("En feu");
		case EArcStatus::Chilled: return TEXT("Refroidi");
		case EArcStatus::Frozen: return TEXT("Gelé");
		case EArcStatus::Shocked: return TEXT("Électrifié");
		case EArcStatus::Stunned: return TEXT("Étourdi");
		case EArcStatus::Oiled: return TEXT("Huilé");
		case EArcStatus::Poisoned: return TEXT("Empoisonné");
		case EArcStatus::Bleeding: return TEXT("Saignement");
		case EArcStatus::Marked: return TEXT("Marqué");
		case EArcStatus::Slowed: return TEXT("Ralenti");
		case EArcStatus::Drowning: return TEXT("Coule");
		case EArcStatus::Shielded: return TEXT("Bouclier");
		case EArcStatus::Frenzy: return TEXT("Frénésie");
		default: return TEXT("?");
		}
	}

	FLinearColor StatusColor(EArcStatus S)
	{
		switch (S)
		{
		case EArcStatus::Wet: return FLinearColor(0.2f, 0.55f, 1.f);
		case EArcStatus::Burning: return FLinearColor(1.f, 0.4f, 0.08f);
		case EArcStatus::Chilled: return FLinearColor(0.5f, 0.9f, 1.f);
		case EArcStatus::Frozen: return FLinearColor(0.85f, 0.97f, 1.f);
		case EArcStatus::Shocked: return FLinearColor(1.f, 0.95f, 0.35f);
		case EArcStatus::Stunned: return FLinearColor(0.95f, 0.9f, 0.8f);
		case EArcStatus::Oiled: return FLinearColor(0.6f, 0.42f, 0.2f);
		case EArcStatus::Poisoned: return FLinearColor(0.5f, 1.f, 0.2f);
		case EArcStatus::Bleeding: return FLinearColor(0.9f, 0.2f, 0.15f);
		case EArcStatus::Marked: return FLinearColor(1.f, 0.8f, 0.25f);
		case EArcStatus::Slowed: return FLinearColor(0.6f, 0.6f, 0.7f);
		case EArcStatus::Drowning: return FLinearColor(0.1f, 0.3f, 0.8f);
		case EArcStatus::Shielded: return FLinearColor(0.5f, 0.85f, 1.f);
		case EArcStatus::Frenzy: return FLinearColor(1.f, 0.25f, 0.2f);
		default: return FLinearColor::White;
		}
	}

	FLinearColor ElementColor(EArcElement E)
	{
		switch (E)
		{
		case EArcElement::Fire: return FLinearColor(1.f, 0.32f, 0.04f);
		case EArcElement::Cold: return FLinearColor(0.35f, 0.88f, 1.f);
		case EArcElement::Lightning: return FLinearColor(1.f, 0.95f, 0.3f);
		case EArcElement::Water: return FLinearColor(0.15f, 0.55f, 1.f);
		case EArcElement::Oil: return FLinearColor(0.55f, 0.36f, 0.12f);
		case EArcElement::Poison: return FLinearColor(0.42f, 1.f, 0.2f);
		default: return FLinearColor(1.f, 0.85f, 0.65f);
		}
	}

	FString ElementName(EArcElement E)
	{
		switch (E)
		{
		case EArcElement::Fire: return TEXT("feu");
		case EArcElement::Cold: return TEXT("froid");
		case EArcElement::Lightning: return TEXT("foudre");
		case EArcElement::Water: return TEXT("eau");
		case EArcElement::Oil: return TEXT("huile");
		case EArcElement::Poison: return TEXT("poison");
		default: return TEXT("aucun");
		}
	}

	EArcElement ParseElement(const FString& S)
	{
		const FString L = S.ToLower();
		if (L == TEXT("feu")) return EArcElement::Fire;
		if (L == TEXT("froid") || L == TEXT("glace")) return EArcElement::Cold;
		if (L == TEXT("foudre")) return EArcElement::Lightning;
		if (L == TEXT("eau")) return EArcElement::Water;
		if (L == TEXT("huile")) return EArcElement::Oil;
		if (L == TEXT("poison")) return EArcElement::Poison;
		return EArcElement::None;
	}

	bool ParseStatus(const FString& S, EArcStatus& Out)
	{
		const FString L = S.ToLower();
		struct FPair { const TCHAR* N; EArcStatus St; };
		static const FPair Pairs[] = {
			{TEXT("mouille"), EArcStatus::Wet}, {TEXT("feu"), EArcStatus::Burning}, {TEXT("froid"), EArcStatus::Chilled},
			{TEXT("gele"), EArcStatus::Frozen}, {TEXT("elec"), EArcStatus::Shocked}, {TEXT("etourdi"), EArcStatus::Stunned},
			{TEXT("huile"), EArcStatus::Oiled}, {TEXT("poison"), EArcStatus::Poisoned}, {TEXT("saigne"), EArcStatus::Bleeding},
			{TEXT("marque"), EArcStatus::Marked}, {TEXT("lent"), EArcStatus::Slowed}, {TEXT("bouclier"), EArcStatus::Shielded},
		};
		for (const FPair& P : Pairs)
		{
			if (L == P.N) { Out = P.St; return true; }
		}
		return false;
	}

	UStaticMesh* Shape(const TCHAR* Name)
	{
		const FString Path = FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Name, Name);
		return LoadObject<UStaticMesh>(nullptr, *Path);
	}

	UMaterialInterface* BaseMaterial()
	{
		static TWeakObjectPtr<UMaterialInterface> Cached;
		if (!Cached.IsValid())
		{
			UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Arc/M_Arc.M_Arc"), nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (!M)
			{
				M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
			}
			Cached = M;
		}
		return Cached.Get();
	}

	void SetColor(UMaterialInstanceDynamic* MID, const FLinearColor& Color, float Glow)
	{
		if (!MID) return;
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		MID->SetScalarParameterValue(TEXT("Glow"), Glow);
	}

	UMaterialInstanceDynamic* Paint(UMeshComponent* Comp, const FLinearColor& Color, float Glow)
	{
		if (!Comp) return nullptr;
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMaterial(), Comp);
		SetColor(MID, Color, Glow);
		Comp->SetMaterial(0, MID);
		return MID;
	}

	UStaticMeshComponent* AddPart(AActor* Owner, USceneComponent* Parent, const TCHAR* ShapeName,
		const FVector& Loc, const FVector& Scale, const FRotator& Rot, const FLinearColor& Color, float Glow)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
		C->SetStaticMesh(Shape(ShapeName));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetupAttachment(Parent);
		C->SetRelativeLocation(Loc);
		C->SetRelativeRotation(Rot);
		C->SetRelativeScale3D(Scale);
		C->RegisterComponent();
		Owner->AddInstanceComponent(C);
		Paint(C, Color, Glow);
		return C;
	}

	double Now(const UObject* WorldContext)
	{
		const UWorld* W = WorldContext ? WorldContext->GetWorld() : nullptr;
		if (!W) return 0.0;
		if (const AGameStateBase* GS = W->GetGameState())
		{
			return GS->GetServerWorldTimeSeconds();
		}
		return W->GetTimeSeconds();
	}
}
