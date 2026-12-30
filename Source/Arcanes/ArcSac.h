// Le sac de pâte du héros : des boules de quatre couleurs. Tout ce qui ramasse, construit ou fabrique passe par ici.
// Il vit sur AArcPlayerState, donc il survit à une chute, et la sauvegarde le garde (champs Clay et ClayMax d'ArcSave.h).
// Seul et hors ligne seulement, comme la grande carte : rien ne passe par le réseau.
//
//   if (UArcSac* Sac = UArcSac::Of(Hero)) { Sac->Add(ArcPate::Orange, 2); if (Sac->Take(ArcPate::Grise, 3)) ... }
//
// Poser des boules à ramasser par terre : AArcPate::Drop (ArcPate.h).
#pragma once

#include "CoreMinimal.h"
#include "ArcPateCore.h"
#include "Components/ActorComponent.h"
#include "ArcSac.generated.h"

class APawn;
struct FArcSavedRun;

UCLASS()
class ARCANES_API UArcSac : public UActorComponent
{
	GENERATED_BODY()

public:
	UArcSac();
	/** Le sac de ce héros ; nul pour un héros sans joueur. */
	static UArcSac* Of(const APawn* Hero);

	int32 Count(int32 Color) const { return Color >= 0 && Color < ArcPate::Colors ? Balls[Color] : 0; }
	int32 Total() const;
	int32 GetMax() const { return Max; }
	int32 Room() const { return FMath::Max(0, Max - Total()); }

	/** Met des boules dans le sac. Rend ce qui est vraiment entré : le reste ne tient pas. */
	int32 Add(int32 Color, int32 Num);
	/** Retire des boules de cette couleur. Faux, et rien n'est pris, s'il en manque. */
	bool Take(int32 Color, int32 Num);
	/** Retire tout un prix d'un coup, une quantité par couleur. Faux, et rien n'est pris, s'il en manque. */
	bool Pay(const int32 (&Cost)[ArcPate::Colors]);
	/** Un sac plus grand, jusqu'à ArcPate::BagMost. */
	void Grow(int32 NewMax) { Max = FMath::Clamp(FMath::Max(Max, NewMax), ArcPate::BagStart, ArcPate::BagMost); }
	/** Partie neuve. */
	void Clear();

	void StoreTo(FArcSavedRun& Run) const;
	void RestoreFrom(const FArcSavedRun& Run);

	/** Quand il a changé pour la dernière fois, en secondes réelles : l'affichage sursaute. */
	double GetChanged() const { return Changed; }

private:
	int32 Balls[ArcPate::Colors] = {};
	int32 Max = ArcPate::BagStart;
	double Changed = -10.0;
};
