// Interface discrète dessinée en code : barres compactes en bas, sorts Q W E R, statuts, boss, textes flottants.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ArcHUD.generated.h"

class AArcHero;

UCLASS()
class ARCANES_API AArcHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	void AddWorldText(const FVector& Loc, const FString& Text, const FLinearColor& Color, bool bBig);
	void Announce(const FString& Title, const FString& Sub, const FLinearColor& Color);
	void AddFeed(const FString& Line, const FLinearColor& Color);

	bool bShowArcDebug = false;
	bool bBigMap = false;

	/** Nouvel étage : fondu au noir et carte à redécouvrir. */
	void OnFloorChanged(int32 NewFloor);

private:
	struct FFloat { FVector Loc; FString Text; FLinearColor Color; bool bBig; float Age; };
	struct FLine { FString Text; FLinearColor Color; float Age; };

	void Txt(const FString& S, float X, float Y, const FLinearColor& C, class UFont* F, float Scale = 1.f, bool bCenter = false);
	void Bar(float X, float Y, float W, float H, float Pct, const FLinearColor& C, const FLinearColor& Back = FLinearColor(0, 0, 0, 0.55f));
	void DrawWorldBars(AArcHero* Me);
	void DrawAbilities(AArcHero* Me);
	void DrawTop();
	void DrawClassChoice(AArcHero* Me);
	void DrawOffers(AArcHero* Me);
	void DrawDebug();
	void DrawIntro(class AArcIntro* Intro);
	void DrawMap(AArcHero* Me);
	void DashedLine(const FVector2D& A, const FVector2D& B, const FLinearColor& C, float Thick, float Dash, float Gap);

	TArray<FFloat> Floats;
	TArray<FLine> Feed;
	FString AnnTitle, AnnSub;
	FLinearColor AnnColor = FLinearColor::White;
	float AnnAge = 100.f;
	float U = 1.f; // échelle de l'écran
	double LastTime = 0.0;
	float HelpAge = 0.f;
	float FloorFade = 0.f;

	// brouillard de la carte : cases déjà vues par le groupe
	TArray<uint8> Revealed;
	int32 RevealedFloor = -1;
};
