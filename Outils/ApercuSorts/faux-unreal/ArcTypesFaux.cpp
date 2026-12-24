// Les noms et couleurs d'ArcTypes.cpp dépendent du moteur : ici, des valeurs neutres.
#include "ArcTypes.h"
namespace Arc
{
	FString StatusName(EArcStatus S) { return FString::Printf("statut%d", int(S)); }
	FLinearColor StatusColor(EArcStatus) { return FLinearColor::White; }
	FString StatusIcon(EArcStatus S) { return FString::Printf("T_Effet_%d", int(S)); }
	FLinearColor StatusUiColor(EArcStatus) { return FLinearColor::White; }
	FLinearColor ElementColor(EArcElement E) { return FLinearColor(float(E), 0, 0); }
	FString ElementName(EArcElement E) { static const char* N[] = { "aucun", "feu", "froid", "foudre", "eau", "huile", "poison" }; return N[int(E)]; }
	EArcElement ParseElement(const FString& S) { for (int i = 0; i < 7; ++i) if (ElementName(EArcElement(i)) == S) return EArcElement(i); return EArcElement::None; }
}
