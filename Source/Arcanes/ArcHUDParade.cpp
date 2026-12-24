// Le bouclier du guerrier dans l'interface : un losange et sa touche, qui s'éclaire quand le bouclier est levé.
#include "ArcHUD.h"
#include "ArcGuard.h"
#include "ArcHero.h"
#include "ArcNecro.h"

void AArcHUD::DrawGuard(const AArcHero* H, float Cx, float Cy, float R, bool bPad, float KeyDy, float KeyScale)
{
	if (const UArcNecro* N = H->GetNecro(); N->IsNecro())
	{
		// nécromancien : l'ordre donné aux serviteurs, allumé tant qu'ils ont une proie
		const FLinearColor Soul(0.2f, 1.f, 0.42f);
		FLinearColor Dark = Soul * (N->HasOrder() ? 0.45f : 0.1f);
		Dark.A = 1.f;
		const float Big = N->HasOrder() ? R * 1.08f : R;
		Piece(TEXT("losange"), Cx - Big, Cy - Big, 2 * Big, 2 * Big, Dark);
		Icon(TEXT("T_Sort_commander"), Cx, Cy, Big * 1.35f, Soul, H->GetResource() > 0.f ? 1.f : 0.45f);
		Key(bPad ? TEXT("LT") : TEXT("S"), Cx, Cy + KeyDy, KeyScale);
		return;
	}
	const UArcGuard* G = H->GetGuard();
	if (!G->CanUse()) return;
	const bool bUp = G->IsUp();
	const FLinearColor Steel(0.7f, 0.75f, 0.85f), Gold(1.f, 0.85f, 0.4f);
	FLinearColor Back = (bUp ? Gold : Steel) * (bUp ? 0.55f : 0.22f);
	Back.A = 1.f;
	const float S = bUp ? R * 1.08f : R;
	Piece(TEXT("losange"), Cx - S, Cy - S, 2 * S, 2 * S, Back);
	Icon(FName(*Arc::StatusIcon(EArcStatus::Shielded)), Cx, Cy, S * 1.25f, bUp ? Gold : Steel);
	Key(bPad ? TEXT("LT") : TEXT("S"), Cx, Cy + KeyDy, KeyScale);
}
