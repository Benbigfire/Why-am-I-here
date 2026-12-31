// La fiche du personnage : ce que font ses sorts, ses améliorations, ses reliques, ses stats. Croix droite à la manette,
// C ou flèche droite au clavier. Le jeu est en pause tant qu'on lit, comme pour un choix de niveau. Seul à l'écran : tout d'un coup, à la place du compteur d'ennemis. Sur le canapé : une petite
// fiche par joueur au-dessus de son panneau, une page par sort ; le jeu reprend quand tout le monde a refermé la sienne.
// Positions pour un écran de 1080 de haut.
#include "ArcHUD.h"
#include "ArcConfort.h"
#include "ArcForge.h"
#include "ArcAbilities.h"
#include "ArcCouch.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMusic.h"
#include "ArcPistolero.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"
#include "ArcRelics.h"
#include "ArcSkill.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/App.h"

namespace
{
	const FLinearColor FicheBone = FLinearColor::FromSRGBColor(FColor(0xF3, 0xE8, 0xCF));
	const FLinearColor FicheSoft = FLinearColor::FromSRGBColor(FColor(0xE6, 0xDA, 0xC2));
	const FLinearColor FicheGold = FLinearColor::FromSRGBColor(FColor(0xFF, 0xC9, 0x4A));
	const FLinearColor FicheLime = FLinearColor::FromSRGBColor(FColor(0xC3, 0xD6, 0x2F));
	constexpr float FicheW = 540.f;      // seul à l'écran
	constexpr float FicheSmallW = 444.f; // au-dessus d'un panneau du canapé, même largeur que lui

	FString FicheNumber(float V)
	{
		return FMath::IsNearlyEqual(V, FMath::RoundToFloat(V), 0.05f) ? FString::Printf(TEXT("%.0f"), V) : FString::Printf(TEXT("%.1f"), V).Replace(TEXT("."), TEXT(","));
	}

	FString FichePercent(float Mul)
	{
		const int32 P = FMath::RoundToInt32((Mul - 1.f) * 100.f);
		return P == 0 ? FString(TEXT("0 %")) : FString::Printf(TEXT("%s%d %%"), P > 0 ? TEXT("+") : TEXT("-"), FMath::Abs(P));
	}

	FArcSheetLine FicheSkill(const AArcHero& H, bool bPad)
	{
		FArcSheetLine L;
		L.Key = bPad ? ArcPad::Key(Cast<AArcPlayerController>(H.GetController()), TEXT("LT")) : FString(ArcConfort::GuardKey());
		const FName Class = H.GetClassDef()->Id;
		if (Class == TEXT("guerrier"))
		{
			L.Icon = FName(*Arc::StatusIcon(EArcStatus::Shielded));
			L.Name = TEXT("Bouclier");
			L.Desc = TEXT("Maintiens pour bloquer devant toi, contre de la rage. Lève-le juste avant le coup : l'attaquant est sonné et le tir repart.");
			L.Color = FLinearColor(0.7f, 0.75f, 0.85f);
		}
		else if (Class == TEXT("necromancien"))
		{
			L.Icon = TEXT("T_Sort_commander");
			L.Name = TEXT("Commander");
			L.Desc = TEXT("Tes serviteurs attaquent l'ennemi que tu vises. Sans ennemi visé, ils reviennent vers toi.");
			L.Color = FLinearColor(0.2f, 1.f, 0.42f);
		}
		else if (Class == TEXT("musicien"))
		{
			L.Icon = FName(*(TEXT("T_Sort_") + H.GetMusic()->OtherMode().Id.ToString()));
			L.Name = TEXT("Changer de musique");
			L.Desc = TEXT("Ta guitare passe de l'attaque au soutien, et retour.");
			L.Color = FLinearColor(0.05f, 0.62f, 0.5f);
		}
		else if (Class == TEXT("pistolero"))
		{
			L.Icon = UArcForge::IconOf(H.GetPistolero()->OtherId());
			L.Name = TEXT("Changer d'arme");
			L.Desc = H.GetForge()->IsWorn() ? TEXT("Ton arme fabriquée remplace le revolver. Le tromblon reste dans ton dos et se recharge tout seul.")
				: TEXT("Revolver de loin, tromblon de près. L'arme rangée se recharge pendant que tu tires avec l'autre.");
			L.Color = FLinearColor(1.f, 0.5f, 0.1f);
		}
		return L;
	}
}

TArray<FArcSheetLine> AArcHUD::SheetLines(const AArcHero& H, bool bPad)
{
	static const TCHAR* const Pads[] = { TEXT("RT"), TEXT("X"), TEXT("Y"), TEXT("B"), TEXT("LB") };
	static_assert(UE_ARRAY_COUNT(Pads) == ArcData::NumSlots, "une touche par emplacement");
	TArray<FArcSheetLine> Out;
	const FArcClassDef* Def = H.GetClassDef();
	if (!Def) return Out;
	const FArcKit& K = H.GetKit();
	for (int32 i = 0; i < FMath::Min(K.Abilities.Num(), int32(ArcData::NumSlots)); ++i)
	{
		const FArcAbility& A = K.Abilities[i];
		if (A.IsValid())
		{
			FArcSheetLine L;
			L.Icon = UArcForge::IconOf(A.Id);
			L.Key = bPad ? ArcPad::Key(Cast<AArcPlayerController>(H.GetController()), Pads[i]) : FString(ArcConfort::KeyOf(i));
			L.Name = A.Name;
			L.Desc = A.Desc;
			L.Numbers = ArcData::Numbers(A, H.ShownDamageScale());
			L.Effects = ArcData::Effects(A);
			L.Color = A.Color;
			if (A.Cooldown > 1.f) L.Price = FString::Printf(TEXT("Recharge %s s"), *FicheNumber(A.Cooldown));
			if (A.Cost > 0.f) L.Price += FString::Printf(TEXT("%s%s %s"), L.Price.IsEmpty() ? TEXT("") : TEXT(", "), *FicheNumber(A.Cost), *Def->ResourceName.ToLower());
			for (const FName& Id : H.GetUpgrades())
			{
				const FArcUpgradeDef* D = ArcData::FindUpgrade(Def->Id, Id);
				if (D && (D->For == A.Id || (i == 0 && D->For == Def->Abilities[0].Id))) L.Upgrades.Add(D); // l'attaque change de nom avec l'arme
			}
			Out.Add(L);
		}
		if (i == 0 && ArcSkill::Has(H)) Out.Add(FicheSkill(H, bPad));
	}
	return Out;
}

bool AArcHUD::IsSheetOpen(const AArcHero* H) const
{
	const FSheet* S = Sheets.Find(const_cast<AArcHero*>(H));
	return S && S->Page != INDEX_NONE;
}

bool AArcHUD::AnySheetOpen() const
{
	for (const auto& Each : Sheets) if (Each.Value.Page != INDEX_NONE) return true;
	return false;
}

void AArcHUD::SetSheetPage(AArcHero* H, int32 Page)
{
	if (!H) return;
	FSheet& S = Sheets.FindOrAdd(H);
	const bool bWas = S.Page != INDEX_NONE, bNow = Page != INDEX_NONE;
	if (bNow && !bWas) S = FSheet();
	S.Page = Page;
	// à chaque changement, sans regarder ce que le serveur en sait : en ligne, sa réponse arrive plus tard
	if (bWas != bNow) H->ServerSetReading(bNow);
}

void AArcHUD::TurnSheet(AArcHero* H, int32 Step)
{
	if (!H || H->NeedsClassChoice() || bBigMap || ShouldShowScores()) return;
	const UArcCouch* Couch = UArcCouch::Get(this);
	const bool bPages = Couch && Couch->IsActive();
	const FSheet* S = Sheets.Find(H);
	if (!S || S->Page == INDEX_NONE)
	{
		if (Step > 0) SetSheetPage(H, 0);
		return;
	}
	// seul : un appui ouvre, le suivant ferme. Canapé : un sort par page, les stats, puis la fiche se ferme
	const int32 Page = S->Page + (bPages ? Step : -1000);
	SetSheetPage(H, Page < 0 || Page > SheetLines(*H, false).Num() ? INDEX_NONE : Page);
}

float AArcHUD::DrawSheetLine(const FArcSheetLine& L, float X, float Y, float W, bool bBrief)
{
	const float I = 62.f * U, Tx = X + I + 14.f * U, Tw = W - I - 14.f * U;
	FLinearColor Back = L.Color * 0.22f;
	Back.A = 1.f;
	Piece(TEXT("losange"), X, Y, I, I, Back);
	Icon(L.Icon, X + I * 0.5f, Y + I * 0.5f, 46.f * U, L.Color);
	Key(L.Key, X + I * 0.5f, Y + I + 8.f * U, 0.62f);

	const float Pw = L.Price.IsEmpty() ? 0.f : Say(L.Price, X + W, Y + 13.f * U, 19.f * U, FicheSoft, 1.f, false, Tw * 0.5f, true).X + 10.f * U;
	Say(L.Name, Tx, Y + 12.f * U, 25.f * U, FicheBone, 0.f, true, Tw - Pw);
	float Ty = Paragraph(L.Desc, Tx, Y + 37.f * U, Tw, 20.f * U, FicheSoft, 3, 0.f);
	if (!L.Numbers.IsEmpty())
	{
		Say(L.Numbers, Tx, Ty + 1.f * U, 22.f * U, FicheGold, 0.f, false, Tw);
		Ty += 27.f * U;
	}
	float Ex = Tx;
	for (const FArcEffectInfo& E : L.Effects)
	{
		const FString Text = E.Seconds > 0.f ? FString::Printf(TEXT("%s %s s"), *E.Name, *FicheNumber(E.Seconds)) : E.Name;
		if (Ex > Tx && Ex + (30.f + Text.Len() * 10.f) * U > X + W) { Ex = Tx; Ty += 28.f * U; }
		Icon(E.Icon, Ex + 13.f * U, Ty + 3.f * U, 28.f * U, E.Color);
		Ex += 30.f * U + Say(Text, Ex + 30.f * U, Ty + 3.f * U, 20.f * U, E.Color, 0.f, false, X + W - Ex - 30.f * U).X + 14.f * U;
	}
	if (L.Effects.Num() > 0) Ty += 29.f * U;
	float Ux = Tx;
	for (const FArcUpgradeDef* D : L.Upgrades)
	{
		const FName Own(*(TEXT("T_Amel_") + D->Id.ToString()));
		const FName UpIcon = Tex(Own) ? Own : L.Icon;
		if (bBrief)
		{
			// côte à côte, tant qu'il y a la place
			if (Ux > Tx && Ux + (32.f + D->Name.Len() * 10.5f) * U > X + W) { Ux = Tx; Ty += 28.f * U; }
			Icon(UpIcon, Ux + 13.f * U, Ty + 5.f * U, 28.f * U, L.Color);
			Ux += 30.f * U + Say(D->Name, Ux + 30.f * U, Ty + 4.f * U, 19.f * U, FicheLime, 0.f, false, X + W - Ux - 30.f * U).X + 12.f * U;
		}
		else
		{
			Icon(UpIcon, Tx + 13.f * U, Ty + 5.f * U, 28.f * U, L.Color);
			Ty = Paragraph(D->Name + TEXT(" : ") + D->Desc, Tx + 32.f * U, Ty + 3.f * U, Tw - 32.f * U, 19.f * U, FicheLime, 2, 0.f) + 5.f * U;
		}
	}
	if (Ux > Tx) Ty += 28.f * U;
	return FMath::Max(Ty, Y + I + 26.f * U);
}

float AArcHUD::DrawSheetStats(const AArcHero& H, float X, float Y, float W)
{
	const FArcClassDef* Def = H.GetClassDef();
	const FArcKit& K = H.GetKit();
	struct FStat { FName Icon; FString Name, Value; FLinearColor Color; };
	const FStat All[] = {
		{ TEXT("T_Bonus_vigueur"), TEXT("Vie"), FString::Printf(TEXT("%.0f"), H.GetMaxHealth()), FLinearColor(0.9f, 0.15f, 0.1f) },
		{ TEXT("T_Bonus_puissance"), TEXT("Dégâts"), FichePercent(H.ShownDamageScale()), FLinearColor(1.f, 0.5f, 0.1f) },
		{ TEXT("T_Bonus_celerite"), TEXT("Vitesse"), FicheNumber(Def->Speed * K.SpeedMul / 100.f) + TEXT(" m/s"), FLinearColor(0.3f, 0.8f, 1.f) },
		{ TEXT("T_Bonus_vivacite"), TEXT("Recharges"), FichePercent(K.CooldownMul), FLinearColor(0.6f, 0.4f, 1.f) },
		{ FName(*Arc::StatusIcon(EArcStatus::Shielded)), TEXT("Protection"), FString::Printf(TEXT("%.0f %%"), K.Armor * 100.f), FLinearColor(0.7f, 0.75f, 0.85f) },
		{ TEXT("Reserve"), Def->ResourceName, FString::Printf(TEXT("%.0f"), H.GetMaxResource()), FLinearColor(0.08f, 0.26f, 1.f) },
	};
	const float Cw = W * 0.5f;
	for (int32 i = 0; i < int32(UE_ARRAY_COUNT(All)); ++i)
	{
		const float Sx = X + (i % 2) * Cw, Sy = Y + (18.f + (i / 2) * 38.f) * U;
		Icon(All[i].Icon, Sx + 16.f * U, Sy, 34.f * U, All[i].Color);
		const float Vw = Say(All[i].Value, Sx + Cw - 14.f * U, Sy, 23.f * U, FicheBone, 1.f, true, Cw * 0.4f).X;
		Say(All[i].Name, Sx + 40.f * U, Sy, 20.f * U, FicheSoft, 0.f, false, Cw - 62.f * U - Vw, true);
	}
	Y += 122.f * U;

	TArray<FString> Gifts;
	const TArray<FName>& Worn = H.GetEquipped();
	for (const FName& Id : Worn)
	{
		// ce qu'il porte : arme, armure, pouvoir
		const FArcItemDef* D = ArcData::FindItem(Id);
		if (!D) continue;
		Piece(TEXT("bille"), X + 8.f * U, Y - 1.f * U, 16.f * U, 16.f * U, D->Color);
		Y = Paragraph(D->Name + TEXT(" : ") + D->Desc, X + 34.f * U, Y + 7.f * U, W - 38.f * U, 18.f * U, FicheBone, 2, 0.f) + 4.f * U;
	}
	if (K.bFireImmune && !Worn.Contains(FName(TEXT("ecailles")))) Gifts.Add(TEXT("Le feu ne te brûle pas"));
	if (K.bStormborn && !Worn.Contains(FName(TEXT("robe_orage")))) Gifts.Add(TEXT("Ta foudre fait 30 % de plus"));
	for (const FString& G : Gifts) { Say(G, X + 4.f * U, Y + 6.f * U, 18.f * U, FicheLime, 0.f, false, W); Y += 26.f * U; }
	for (const FName& Id : H.GetUpgrades())
	{
		// les bonus répétables sont déjà dans les chiffres
		const FArcUpgradeDef* D = ArcData::FindUpgrade(Def->Id, Id);
		if (D && D->For.IsNone() && !D->bRepeatable) Y = Paragraph(D->Name + TEXT(" : ") + D->Desc, X + 4.f * U, Y + 6.f * U, W - 8.f * U, 17.f * U, FicheLime, 2, 0.f);
	}

	const TArray<FName>& Owned = H.GetRelics()->GetOwned();
	for (int32 i = 0; i < Owned.Num(); ++i)
	{
		const FArcRelicDef* D = ArcRelics::Find(Owned[i]);
		if (!D) continue;
		const FName RelicIcon(*(TEXT("T_Relique_") + D->Id.ToString()));
		if (Owned.Num() <= 3)
		{
			Icon(RelicIcon, X + 20.f * U, Y + 18.f * U, 38.f * U, D->Color);
			Y = FMath::Max(Y + 40.f * U, Paragraph(D->Name + TEXT(" : ") + D->Desc, X + 46.f * U, Y + 9.f * U, W - 46.f * U, 17.f * U, FicheGold, 2, 0.f));
			continue;
		}
		const float Rx = X + (i % 2) * Cw;
		Icon(RelicIcon, Rx + 16.f * U, Y + 14.f * U, 32.f * U, D->Color);
		Say(D->Name, Rx + 38.f * U, Y + 14.f * U, 18.f * U, FicheGold, 0.f, false, Cw - 44.f * U);
		if (i % 2 == 1 || i == Owned.Num() - 1) Y += 34.f * U;
	}
	return Y;
}

void AArcHUD::DrawBigSheet(AArcHero* H, FSheet& S)
{
	const AArcPlayerController* PC = Cast<AArcPlayerController>(H->GetController());
	const bool bPad = PC && PC->IsUsingGamepad();
	const TArray<FArcSheetLine> Lines = SheetLines(*H, bPad);
	int32 Ups = 0;
	for (const FArcSheetLine& L : Lines) Ups += L.Upgrades.Num();

	const float W = FMath::Min(FicheW * U, Canvas->ClipX - 40.f * U);
	const float Home = Canvas->ClipX - W - 20.f * U, Top = 20.f * U;
	// les sorts restent visibles : la fiche s'arrête au-dessus d'eux quand elle les toucherait
	const bool bRelic = H->GetKit().Abilities.IsValidIndex(ArcData::RelicSlot) && H->GetKit().Abilities[ArcData::RelicSlot].IsValid();
	const float SlotsEnd = Canvas->ClipX * 0.5f + (bRelic ? 455.f : 305.f) * U;
	const float Room = (Home < SlotsEnd ? Canvas->ClipY - 206.f * U : Canvas->ClipY - 20.f * U) - Top;
	// trop de choses à dire : tout rétrécit ensemble, d'après la hauteur mesurée à l'image d'avant
	const float Fit = S.Tall > 0.f ? FMath::Clamp(Room / (S.Tall * U), 0.6f, 1.f) : 1.f;
	const float Box = S.Tall > 0.f ? FMath::Min(Room, S.Tall * U) : Room;
	const float X = Home + (1.f - S.Slide) * (W + 40.f * U);
	Piece(TEXT("choix_bord"), X - 5.f * U, Top - 5.f * U, W + 10.f * U, Box + 10.f * U, H->GetPlayerColor());
	Piece(TEXT("texte"), X, Top, W, Box);

	const float KeepMargin = U;
	const TGuardValue<float> KeepU(U, U * Fit);
	const float Ix = X + 24.f * KeepMargin, Iw = W - 50.f * KeepMargin;
	DrawFace(H, Ix + 32.f * U, Top + 56.f * U, 58.f * U, H->GetPlayerColor());
	Say(H->GetClassDef()->Name, Ix + 78.f * U, Top + 42.f * U, 34.f * U, FicheBone, 0.f, true, Iw - 90.f * U);
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	FString Level = FString::Printf(TEXT("Niveau %d"), H->GetLevel());
	if (G && G->ChoiceSeconds > 0) Level += FString::Printf(TEXT("  ·  encore %d s"), G->ChoiceSeconds); // en ligne, les autres attendent
	Say(Level, Ix + 78.f * U, Top + 74.f * U, 20.f * U, FicheGold, 0.f, false, Iw - 90.f * U);
	Key(bPad ? TEXT(">") : TEXT("C"), X + W - 48.f * U, Top + 46.f * U, 0.75f);
	Say(TEXT("fermer"), X + W - 48.f * U, Top + 74.f * U, 16.f * U, FicheSoft, 0.5f, false, 0.f, true);
	if (H->UsesTree())
	{
		const bool bPoint = H->GetTree().Points > 0;
		Key(bPad ? TEXT("^") : TEXT("K"), X + W - 134.f * U, Top + 46.f * U, 0.75f);
		Say(bPoint ? TEXT("un point !") : TEXT("ton arbre"), X + W - 134.f * U, Top + 74.f * U, 16.f * U, bPoint ? FicheGold : FicheSoft, 0.5f, false, 0.f, true);
	}
	float Y = DrawSheetStats(*H, Ix, Top + 104.f * U, Iw) + 14.f * U;
	for (const FArcSheetLine& L : Lines) Y = DrawSheetLine(L, Ix, Y, Iw, Ups > 4) + 12.f * U;
	S.Tall = (Y - Top + 14.f * U) / U;
}

void AArcHUD::DrawSmallSheet(AArcHero* H, FSheet& S, float Cx, float SeatW)
{
	const AArcPlayerController* PC = Cast<AArcPlayerController>(H->GetController());
	const bool bPad = PC && PC->IsUsingGamepad();
	const TArray<FArcSheetLine> Lines = SheetLines(*H, bPad);
	// au-dessus du panneau, même agrandi ; s'il n'est plus en bas, la fiche garde sa place
	const float PanelTop = float(BoxOf(ArcAth::Panneaux).Min.Y);
	const float Usual = Canvas->ClipY - 220.f * FMath::Min(U, SeatW / 464.f), Bottom = PanelTop > Canvas->ClipY * 0.6f ? FMath::Min(Usual, PanelTop - 24.f * U) : Usual;
	const TGuardValue<float> KeepU(U, FMath::Min(bSplitView ? U * 1.6f : U, SeatW / 464.f)); // écran coupé : assez grande pour être lue
	const float W = FicheSmallW * U, X = Cx - W * 0.5f, Box = (S.Tall > 0.f ? S.Tall : 230.f) * U;
	const float Top = Bottom - Box + (1.f - S.Slide) * 60.f * U;

	const float A = S.Slide;
	Piece(TEXT("fiche_bord"), X - 5.f * U, Top - 5.f * U, W + 10.f * U, Box + 10.f * U, H->GetPlayerColor().CopyWithNewOpacity(A));
	Piece(TEXT("texte"), X, Top, W, Box, FLinearColor(1.f, 1.f, 1.f, A));

	const float Ix = X + 20.f * U, Iw = W - 40.f * U;
	const bool bStats = !Lines.IsValidIndex(S.Page);
	float Y = Top + 20.f * U;
	Y = bStats ? DrawSheetStats(*H, Ix, Y, Iw) : DrawSheetLine(Lines[S.Page], Ix, Y, Iw, false);
	Key(bPad ? TEXT(">") : TEXT("C"), Ix + Iw - 22.f * U, Y + 14.f * U, 0.6f);
	Say(bStats ? TEXT("fermer") : TEXT("suite"), Ix + Iw - 42.f * U, Y + 14.f * U, 17.f * U, FicheSoft, 1.f, false, 0.f, true);
	if (!bStats)
	{
		// tout le monde attend : pas besoin de tourner toutes les pages pour sortir
		Key(bPad ? ArcPad::Key(PC, TEXT("B")) : FString(TEXT("Échap")), Ix + Iw * 0.42f, Y + 14.f * U, 0.6f);
		Say(TEXT("fermer"), Ix + Iw * 0.42f + 32.f * U, Y + 14.f * U, 17.f * U, FicheSoft, 0.f, false, 0.f, true);
	}
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	FString Count = FString::Printf(TEXT("%d / %d"), S.Page + 1, Lines.Num() + 1);
	if (G && G->ChoiceSeconds > 0) Count += FString::Printf(TEXT(" · %d s"), G->ChoiceSeconds);
	Say(Count, Ix, Y + 14.f * U, 17.f * U, FicheSoft, 0.f, false, 0.f, true);
	S.Tall = (Y - Top) / U + 38.f;
}

void AArcHUD::DrawSheets(const TArray<AArcHero*>& Heroes, bool bCouch, bool bChoosing)
{
	// une fiche qu'on ne dessine pas ne doit pas retenir le jeu
	const bool bAway = bChoosing || bBigMap || ShouldShowScores();
	for (auto& Each : Sheets)
	{
		AArcHero* H = Each.Key.Get();
		if (!H) Each.Value.Page = INDEX_NONE;
		else if (Each.Value.Page != INDEX_NONE && (bAway || !Heroes.Contains(H))) CloseSheet(H);
	}
	if (bAway) return;
	for (int32 i = 0; i < Heroes.Num(); ++i)
	{
		AArcHero* H = Heroes[i];
		FSheet* S = H ? Sheets.Find(H) : nullptr;
		if (!S || S->Page == INDEX_NONE || !H->GetClassDef()) continue;
		S->Slide = FMath::FInterpTo(S->Slide, 1.f, float(FApp::GetDeltaTime()), 16.f); // au temps réel : le jeu est en pause
		const float Seat = Canvas->ClipX / Heroes.Num();
		if (bCouch) DrawSmallSheet(H, *S, Seat * (i + 0.5f), Seat);
		else DrawBigSheet(H, *S);
	}
}
