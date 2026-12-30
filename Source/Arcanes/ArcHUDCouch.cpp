// ATH du couch coop : un panneau compact par joueur, et l'écran où chacun prend sa manette.
// Mêmes pièces en pâte à modeler que l'ATH solo (ArcHUDPate.cpp). Positions pour un écran de 1080 de haut.
#include "ArcHUD.h"
#include "ArcForge.h"
#include "ArcCouch.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcAbilities.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"
#include "ArcSkill.h"
#include "ArcStatusComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace
{
	const FLinearColor CouchBone = FLinearColor::FromSRGBColor(FColor(0xF3, 0xE8, 0xCF));
	const FLinearColor CouchSoft = FLinearColor::FromSRGBColor(FColor(0xE6, 0xDA, 0xC2));
	const FLinearColor CouchGold = FLinearColor::FromSRGBColor(FColor(0xFF, 0xC9, 0x4A));
	const FLinearColor CouchRed = FLinearColor::FromSRGBColor(FColor(0xE0, 0x38, 0x2C));
	const FLinearColor CouchLime = FLinearColor::FromSRGBColor(FColor(0xC3, 0xD6, 0x2F));
	const FLinearColor CouchMana = FLinearColor::FromSRGBColor(FColor(0x4F, 0x8C, 0xFF));

	// mêmes couleurs que AArcHero::GetPlayerColor, avant que les héros existent
	const FLinearColor CouchSeatColors[] = {
		FLinearColor(0.25f, 0.65f, 1.f), FLinearColor(1.f, 0.35f, 0.3f), FLinearColor(0.45f, 1.f, 0.5f), FLinearColor(1.f, 0.85f, 0.3f)
	};
}

AArcPlayerController* AArcHUD::MenuController() const
{
	const AArcHero* H = MenuOwner.Get();
	AArcPlayerController* PC = H ? Cast<AArcPlayerController>(H->GetController()) : nullptr;
	return PC ? PC : Cast<AArcPlayerController>(PlayerOwner);
}

void AArcHUD::DrawHiddenHero(AArcHero* H)
{
	// un mur ou un pilier entre la caméra et le héros : son portrait le montre par-dessus
	if (!PlayerOwner || H->IsDead()) return;
	FVector Eye;
	FRotator Rot;
	PlayerOwner->GetPlayerViewPoint(Eye, Rot);
	const FVector Head = H->GetActorLocation() + FVector(0, 0, 60.f);
	const FCollisionQueryParams Q(SCENE_QUERY_STAT(ArcHidden), false, H);
	if (!GetWorld()->LineTraceTestByObjectType(Eye, Head, FCollisionObjectQueryParams(ECC_WorldStatic), Q)) return;
	FVector S;
	if (!ToView(H->GetActorLocation(), S, 42.f * U)) return;
	const FArcClassDef* Def = H->GetClassDef();
	if (!Def) return;
	const float R = 34.f * U;
	Piece(TEXT("bille"), S.X - R, S.Y - R, 2 * R, 2 * R, H->GetPlayerColor());
	const float P = 84.f * U;
	if (UTexture2D* T = Tex(FName(*(TEXT("T_Portrait_") + Def->Id.ToString())))) Tile(T, S.X - P * 0.5f, S.Y - P * 0.5f, P, P, FLinearColor::White);
}

void AArcHUD::DrawCouchPanel(AArcHero* H, float Cx)
{
	const TCHAR* Keys[] = { TEXT("Clic"), TEXT("Q"), TEXT("W"), TEXT("E"), TEXT("D") };
	const TCHAR* Pads[] = { TEXT("RT"), TEXT("X"), TEXT("Y"), TEXT("B"), TEXT("LB") };
	const AArcPlayerController* PC = Cast<AArcPlayerController>(H->GetController());
	const bool bPad = PC && PC->IsUsingGamepad();
	const FArcClassDef* Def = H->GetClassDef();
	// à quatre sur un petit écran, les panneaux rétrécissent au lieu de se chevaucher
	const UArcCouch* Couch = UArcCouch::Get(this);
	const int32 Seats = Couch && !Couch->IsSplit() ? FMath::Max(1, Couch->Controllers().Num()) : 1;
	const TGuardValue<float> KeepU(U, FMath::Min(U, Canvas->ClipX / Seats / 464.f));
	const float X = Cx - 222.f * U, Y = Canvas->ClipY - 196.f * U;

	// portrait sur fond blanc, cerclé à la couleur du joueur, et niveau
	const float Hw = 104.f * U, Hh = 119.f * U, Hy = Y + 26.f * U;
	Piece(TEXT("hexa_fond"), X - 6 * U, Hy - 6 * U, Hw + 12 * U, Hh + 12 * U, H->GetPlayerColor());
	Piece(TEXT("hexa_fond"), X, Hy, Hw, Hh);
	if (Def)
	{
		const FString Base = TEXT("T_Portrait_") + Def->Id.ToString();
		UTexture2D* T = H->IsDead() ? Tex(FName(*(Base + TEXT("_mort")))) : nullptr;
		if (!T) T = Tex(FName(*Base));
		const float P = 143.f * U;
		Tile(T, X + (Hw - P) * 0.5f, Hy + (Hh - P) * 0.5f, P, P, FLinearColor::White);
	}
	Piece(TEXT("niveau"), X + 72 * U, Hy + 82 * U, 40.f * U, 40.f * U);
	Say(FString::FromInt(H->GetLevel()), X + 92 * U, Hy + 102 * U, 21.f * U, CouchBone, 0.5f, true);

	// sa couleur est autour du portrait, la même que l'anneau sous le héros ; ses effets sont au-dessus de sa tête
	const float Bx = X + 122.f * U, Bw = 322.f * U;
	if (H->IsAutoCasting()) Say(TEXT("AUTO"), Bx + Bw, Y + 17 * U, 18.f * U, CouchGold, 1.f, true);

	if (!IsSheetOpen(H))
	{
		Key(bPad ? TEXT(">") : TEXT("C"), Bx + 42 * U, Y + 15 * U, 0.55f);
		Say(TEXT("Ta fiche"), Bx + 59 * U, Y + 15 * U, 16.f * U, CouchBone, 0.f, true);
	}

	Piece(TEXT("barre_vie"), Bx, Y + 30 * U, Bw, 36.f * U);
	Fill(Bx + 7 * U, Y + 36 * U, Bw - 14 * U, 24.f * U, H->GetHealthPct(), CouchRed);
	Say(FString::Printf(TEXT("%d / %d"), FMath::CeilToInt(H->GetHealth()), FMath::CeilToInt(H->GetMaxHealth())), Bx + Bw * 0.5f, Y + 48 * U, 20.f * U, CouchBone, 0.5f, true);
	Piece(TEXT("barre_mana"), Bx, Y + 71 * U, Bw, 14.f * U);
	Fill(Bx + 4 * U, Y + 73 * U, Bw - 8 * U, 10.f * U, H->GetResource() / FMath::Max(1.f, H->GetMaxResource()), CouchMana);
	Fill(X, Hy + Hh + 8 * U, Hw, 8.f * U, H->GetXPPct(), CouchLime);

	if (H->IsDead())
	{
		const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
		Say(G && G->Phase == EArcPhase::Defeat ? TEXT("Tombé") : TEXT("Revient dans quelques secondes"), Bx + Bw * 0.5f, Y + 126 * U, 22.f * U, FLinearColor(1.f, 0.45f, 0.4f), 0.5f, true, Bw);
		return;
	}

	const FArcKit& K = H->GetKit();
	// le bouclier du guerrier est à gauche de l'attaque, comme en solo ; le reste se décale d'une place
	const float First = ArcSkill::Has(*H) ? 98.f : 34.f;
	DrawGuard(H, Bx + 34.f * U, Y + 122.f * U, 32.f * U, bPad, 42.f * U, 0.6f);
	for (int32 i = 0; i < ArcData::NumSlots; ++i)
	{
		const float Sx = Bx + (First + i * 64.f) * U, Sy = Y + 122.f * U, R = 32.f * U;
		if (!K.Abilities.IsValidIndex(i) || !K.Abilities[i].IsValid())
		{
			if (i != ArcData::RelicSlot) Piece(TEXT("losange_verrouille"), Sx - R, Sy - R, 2 * R, 2 * R);
			continue;
		}
		const FArcAbility& A = K.Abilities[i];
		const float Cd = H->GetCooldownLeft(i);
		const bool bNoRes = !H->CanPay(A);
		FLinearColor Back = A.Color * 0.3f;
		Back.A = 1.f;
		Piece(i == 0 ? TEXT("pentagone") : TEXT("losange"), Sx - R, Sy - R, 2 * R, 2 * R, Back);
		Icon(UArcForge::IconOf(A.Id), Sx, Sy, 46.f * U, A.Color, bNoRes ? 0.45f : 1.f);
		if (Cd > 0.12f && A.Cooldown > 1.f)
		{
			Piece(i == 0 ? TEXT("voile_pentagone") : TEXT("voile"), Sx - R, Sy - R, 2 * R, 2 * R, FLinearColor(0.006f, 0.004f, 0.01f, 0.75f));
			Say(FString::FromInt(FMath::CeilToInt32(Cd)), Sx, Sy, 27.f * U, CouchBone, 0.5f, true);
		}
		Key(bPad ? ArcPad::Key(PC, Pads[i]) : FString(Keys[i]), Sx, Y + 164 * U, 0.6f);
	}
}

void AArcHUD::DrawCouchLobby(const UArcCouch& Couch)
{
	const float Mx = Canvas->ClipX * 0.5f;
	const bool bPs = ArcPad::IsLastPlayStation();
	DrawRect(FLinearColor(0.004f, 0.002f, 0.007f, 0.86f), 0, 0, Canvas->ClipX, Canvas->ClipY);
	Say(TEXT("Qui joue ?"), Mx, 130 * U, 72.f * U, CouchBone, 0.5f, true);
	Say(TEXT("Une manette par joueur. Un seul peut prendre le clavier et la souris."), Mx, 200 * U, 28.f * U, CouchSoft, 0.5f, true, 0.f, true);

	const TArray<FArcSeat>& Seats = Couch.GetLobbySeats();
	const float W = 340.f * U, H = 460.f * U, Gap = 40.f * U, Y = 280.f * U;
	const float X0 = Mx - (4 * W + 3 * Gap) * 0.5f;
	bool bKeyboardTaken = false;
	for (const FArcSeat& S : Seats) bKeyboardTaken |= S.bKeyboard;
	for (int32 i = 0; i < UArcCouch::MaxSeats; ++i)
	{
		const float X = X0 + i * (W + Gap), Cx = X + W * 0.5f;
		const bool bTaken = Seats.IsValidIndex(i);
		Piece(TEXT("carte"), X, Y, W, H, bTaken ? FLinearColor::White : FLinearColor(0.45f, 0.45f, 0.45f, 0.8f));
		if (bTaken)
		{
			Piece(TEXT("bille"), Cx - 60 * U, Y + 60 * U, 120.f * U, 120.f * U, CouchSeatColors[i]);
			Say(FString::FromInt(i + 1), Cx, Y + 120 * U, 70.f * U, CouchBone, 0.5f, true);
			Say(FString::Printf(TEXT("Joueur %d"), i + 1), Cx, Y + 240 * U, 40.f * U, CouchBone, 0.5f, true, W * 0.86f);
			const bool bSeatPs = !Seats[i].bKeyboard && ArcPad::IsPlayStation(Seats[i].Pad);
			Say(Seats[i].bKeyboard ? TEXT("Clavier et souris") : bSeatPs ? TEXT("Manette PlayStation") : TEXT("Manette Xbox"), Cx, Y + 292 * U, 27.f * U, CouchGold, 0.5f, true, W * 0.86f);
			if (!Seats[i].bKeyboard && !Seats[i].bBot)
			{
				// la manette n'est pas la bonne ? un bouton la corrige
				Key(ArcPad::Key(bSeatPs, TEXT("Y")), Cx - 74 * U, Y + 330 * U, 0.62f);
				Say(bSeatPs ? TEXT("Boutons Xbox") : TEXT("Boutons PlayStation"), Cx - 52 * U, Y + 330 * U, 19.f * U, CouchSoft, 0.f, false, 170.f * U, true);
			}
			Say(TEXT("Prêt"), Cx, Y + 380 * U, 34.f * U, CouchLime, 0.5f, true);
		}
		else if (i == Seats.Num())
		{
			Say(TEXT("Place libre"), Cx, Y + 120 * U, 34.f * U, CouchBone, 0.5f, true);
			Say(TEXT("Sur ta manette"), Cx, Y + 200 * U, 25.f * U, CouchSoft, 0.5f, true, W * 0.86f);
			Key(ArcPad::Key(bPs, TEXT("A")), Cx, Y + 246 * U, 1.2f);
			if (!bKeyboardTaken)
			{
				Say(TEXT("Au clavier"), Cx, Y + 320 * U, 25.f * U, CouchSoft, 0.5f, true, W * 0.86f);
				Key(TEXT("Espace"), Cx, Y + 366 * U, 1.2f);
			}
		}
	}

	Say(Seats.Num() > 0 ? ArcPad::Word(bPs, TEXT("Start")) + TEXT(" ou Entrée : jouer") : FString(TEXT("Prenez vos places")), Mx, 830 * U, 40.f * U, CouchGold, 0.5f, true);
	Say(ArcPad::Word(bPs, TEXT("B")) + TEXT(" ou Échap : rendre sa place, ou revenir au jeu"), Mx, 890 * U, 26.f * U, CouchSoft, 0.5f, true, 0.f, true);
}
