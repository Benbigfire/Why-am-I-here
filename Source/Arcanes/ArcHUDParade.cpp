// La compétence de classe dans l'interface, un losange et sa touche : le bouclier du guerrier, qui s'éclaire quand il est levé,
// ou l'autre mode de la guitare du musicien.
#include "ArcHUD.h"
#include "ArcGuard.h"
#include "ArcHero.h"
#include "ArcMusic.h"
#include "ArcNecro.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"

void AArcHUD::DrawGuard(const AArcHero* H, float Cx, float Cy, float R, bool bPad, float KeyDy, float KeyScale)
{
	const FString KeyName = bPad ? ArcPad::Key(Cast<AArcPlayerController>(H->GetController()), TEXT("LT")) : FString(TEXT("S"));
	if (const UArcNecro* N = H->GetNecro(); N->IsNecro())
	{
		// nécromancien : l'ordre donné aux serviteurs, allumé tant qu'ils ont une proie
		const FLinearColor Soul(0.2f, 1.f, 0.42f);
		FLinearColor Dark = Soul * (N->HasOrder() ? 0.45f : 0.1f);
		Dark.A = 1.f;
		const float Big = N->HasOrder() ? R * 1.08f : R;
		Piece(TEXT("losange"), Cx - Big, Cy - Big, 2 * Big, 2 * Big, Dark);
		Icon(TEXT("T_Sort_commander"), Cx, Cy, Big * 1.35f, Soul, H->GetResource() > 0.f ? 1.f : 0.45f);
		Key(KeyName, Cx, Cy + KeyDy, KeyScale);
		return;
	}
	if (H->GetMusic()->CanUse())
	{
		// l'attaque de base montre le mode en cours ; ici, celui que la touche va donner
		const FLinearColor Tone = H->GetMusic()->IsAttacking() ? FLinearColor(0.05f, 0.62f, 0.5f) : FLinearColor(0.9f, 0.1f, 0.22f);
		FLinearColor Base = Tone * 0.4f;
		Base.A = 1.f;
		Piece(TEXT("losange"), Cx - R, Cy - R, 2 * R, 2 * R, Base);
		Icon(FName(*(TEXT("T_Sort_") + H->GetMusic()->OtherMode().Id.ToString())), Cx, Cy, R * 1.3f, Tone);
		Key(KeyName, Cx, Cy + KeyDy, KeyScale);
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
	Key(KeyName, Cx, Cy + KeyDy, KeyScale);
}
