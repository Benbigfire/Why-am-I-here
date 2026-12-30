// Écran de choix : les grandes cartes de héros, et les petites cartes de capacité (nouveau sort, échange,
// amélioration, variante, bonus). À plusieurs, tout est à la couleur du joueur qui choisit.
// Mêmes outils et mêmes unités que ArcHUDPate.cpp : positions pour un écran de 1080 de haut, multipliées par U.
#include "ArcHUD.h"
#include "ArcConfort.h"
#include "ArcDeblocage.h"
#include "ArcAbilities.h"
#include "ArcCouch.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/PlatformTime.h"

namespace
{
	const FLinearColor ChoixBone = FLinearColor::FromSRGBColor(FColor(0xF3, 0xE8, 0xCF));
	const FLinearColor ChoixSoft = FLinearColor::FromSRGBColor(FColor(0xE6, 0xDA, 0xC2));
	const FLinearColor ChoixNight = FLinearColor::FromSRGBColor(FColor(0x2B, 0x23, 0x38));
	const FLinearColor ChoixGold = FLinearColor::FromSRGBColor(FColor(0xFF, 0xC9, 0x4A));

	/** Couleur d'une case : franche, mais assez foncée pour que l'icône ressorte. */
	FLinearColor ChoixPlate(const FLinearColor& C)
	{
		FLinearColor H = C.LinearRGBToHSV();
		H.G = FMath::Min(0.85f, H.G * 1.1f);
		H.B = FMath::Clamp(H.B * 0.42f, 0.16f, 0.42f);
		FLinearColor Out = H.HSVToLinearRGB();
		Out.A = 1.f;
		return Out;
	}

	FString ChoixSeconds(float S)
	{
		if (FMath::IsNearlyEqual(S, FMath::RoundToFloat(S), 0.05f)) return FString::Printf(TEXT("%.0f %s"), S, S < 1.5f ? TEXT("seconde") : TEXT("secondes"));
		return FString::Printf(TEXT("%.1f %s"), S, S < 2.f ? TEXT("seconde") : TEXT("secondes")).Replace(TEXT("."), TEXT(","));
	}

	struct FChoixType { const TCHAR* Word; const TCHAR* Logo; FLinearColor Color; };

	/** Le type d'une carte se lit de loin : un mot, un logo, une couleur, toujours les mêmes. */
	const FChoixType& ChoixTypeOf(EArcCardType T)
	{
		static const FChoixType Types[] = {
			{ TEXT("NOUVEAU SORT"), TEXT("type_sort"), FLinearColor::FromSRGBColor(FColor(0x2F, 0x9E, 0x6E)) },
			{ TEXT("ÉCHANGE"), TEXT("type_echange"), FLinearColor::FromSRGBColor(FColor(0x2F, 0x7F, 0xC4)) },
			{ TEXT("AMÉLIORATION"), TEXT("type_amelioration"), FLinearColor::FromSRGBColor(FColor(0xD0, 0x7A, 0x1E)) },
			{ TEXT("VARIANTE"), TEXT("type_variante"), FLinearColor::FromSRGBColor(FColor(0x95, 0x4F, 0xD0)) },
			{ TEXT("BONUS"), TEXT("type_bonus"), FLinearColor::FromSRGBColor(FColor(0xC2, 0x45, 0x5E)) },
			{ TEXT("DÉGÂTS"), TEXT("type_amelioration"), FLinearColor::FromSRGBColor(FColor(0xB8, 0x2E, 0x26)) },
		};
		return Types[FMath::Clamp(int32(T), 0, 5)];
	}
}

// ------------------------------------------------------------------------------------------------
// Grandes cartes : choix du héros
// ------------------------------------------------------------------------------------------------

void AArcHUD::DrawEffect(const FArcEffectInfo& E, float X, float Y)
{
	Piece(TEXT("effet"), X, Y, 364.f * U, 88.f * U);
	Icon(E.Icon, X + 46 * U, Y + 44 * U, 74.f * U, E.Color);
	const float Tx = X + 92.f * U, W = 258.f * U;
	if (E.Seconds > 0.f)
	{
		Say(E.Name, Tx, Y + 20 * U, 26.f * U, E.Color, 0.f, false, W);
		Say(E.Text, Tx, Y + 44 * U, 19.f * U, ChoixSoft, 0.f, false, W, true);
		const int32 N = FMath::Clamp(FMath::RoundToInt32(E.Seconds), 1, 10); // une bille = une seconde
		const float D = N > 8 ? 11.f : 14.f;
		Balls(Tx + 2 * U, Y + 68 * U, D * U, N, N, E.Color);
		Say(ChoixSeconds(E.Seconds), Tx + (12 + N * D * 1.28f) * U, Y + 68 * U, 18.f * U, ChoixBone, 0.f, false, W - (12 + N * D * 1.28f) * U, true);
	}
	else
	{
		Say(E.Name, Tx, Y + 21 * U, 26.f * U, E.Color, 0.f, false, W);
		Paragraph(E.Text, Tx, Y + 45 * U, W, 18.f * U, ChoixSoft, 2, 0.f);
	}
}

void AArcHUD::DrawCard(const FArcCard& C, float X, float Y, bool bHover, const FString& KeyName, FName Badge)
{
	const float W = 440.f * U, Mx = X + W * 0.5f;
	if (bHover) Piece(TEXT("carte_or"), X - 14 * U, Y - 14 * U, 468.f * U, 748.f * U);
	Piece(TEXT("carte"), X, Y, W, 720.f * U);
	Piece(TEXT("illustration"), X + 24 * U, Y + 24 * U, 392.f * U, 200.f * U, ChoixPlate(C.Color));
	const bool bPortrait = C.Icon.ToString().StartsWith(TEXT("T_Portrait_"));
	Icon(C.Icon, Mx, Y + 124 * U, (bPortrait ? 268.f : 186.f) * U, C.Color);
	if (!Badge.IsNone()) Icon(Badge, Mx + 84 * U, Y + 176 * U, 84.f * U, C.Color);

	Piece(TEXT("texte"), X + 20 * U, Y + 240 * U, 400.f * U, 402.f * U);
	Say(C.Name, Mx, Y + 280 * U, 38.f * U, ChoixBone, 0.5f, false, 366.f * U);
	Say(C.Kind, Mx, Y + 314 * U, 22.f * U, ChoixGold, 0.5f, false, 366.f * U);
	if (C.Numbers.IsEmpty() && C.Effects.Num() == 0) Paragraph(C.Desc, Mx, Y + 440 * U, 340.f * U, 34.f * U, ChoixBone, 3, 0.5f); // simple bonus : une phrase, en grand
	else Paragraph(C.Desc, Mx, Y + 350 * U, 362.f * U, 23.f * U, ChoixSoft, 2, 0.5f);
	Say(C.Numbers, Mx, Y + 412 * U, 23.f * U, ChoixBone, 0.5f, false, 366.f * U);
	const int32 N = FMath::Min(2, C.Effects.Num());
	for (int32 i = 0; i < N; ++i) DrawEffect(C.Effects[i], X + 38 * U, Y + (N == 1 ? 484.f : 438.f + i * 98.f) * U);
	if (!KeyName.IsEmpty()) Key(KeyName, Mx, Y + 680 * U, 1.15f);
}

int32 AArcHUD::DrawCards(const TArray<FArcCard>& Cards, const TArray<FName>& Badges, float Top)
{
	const AArcPlayerController* PC = MenuController();
	const bool bPad = PC && PC->IsUsingGamepad();
	const int32 N = Cards.Num();
	// quatre cartes tiennent aussi sur un écran 16:9 : elles sont alors un peu plus petites
	const float Full = N * 440.f + (N - 1) * 50.f;
	const float Fit = FMath::Min(1.f, (Canvas->ClipX / U - 60.f) / Full);
	const float OldU = U;
	U *= Fit;
	const float Y0 = Top * OldU + (1.f - Fit) * 360.f * OldU;

	float Mx = -1.f, My = -1.f;
	if (PlayerOwner && !bPad) PlayerOwner->GetMousePosition(Mx, My);
	int32 Over = INDEX_NONE;
	HoverLift.SetNumZeroed(N);
	const float Age = float(FPlatformTime::Seconds() - MenuSince);
	if (bPad) Over = FMath::Clamp(PC->GetPadCard(), 0, FMath::Max(0, N - 1));
	for (int32 i = 0; i < N; ++i)
	{
		const float X = Canvas->ClipX * 0.5f + (-Full * 0.5f + i * 490.f) * U;
		if (Mx >= X && Mx <= X + 440 * U && My >= Y0 && My <= Y0 + 720 * U) Over = i;
		if (ForcedCard == i) Over = i;
	}
	for (int32 i = 0; i < N; ++i)
	{
		const float X = Canvas->ClipX * 0.5f + (-Full * 0.5f + i * 490.f) * U;
		HoverLift[i] = FMath::FInterpTo(HoverLift[i], Over == i ? 1.f : 0.f, MenuDt, 14.f);
		// arrivée : chaque carte monte et dépasse un peu avant de se poser
		const float T = FMath::Clamp((Age - i * 0.07f) / 0.38f, 0.f, 1.f);
		const float Back = 1.f + 2.2f * FMath::Pow(T - 1.f, 3.f) + 1.2f * FMath::Pow(T - 1.f, 2.f);
		const float Y = Y0 + (1.f - Back) * 760.f * U - HoverLift[i] * 16.f * U;
		DrawCard(Cards[i], X, Y, Over == i, !bPad ? FString::FromInt(i + 1) : Over == i ? ArcPad::Key(PC, TEXT("A")) : FString(), Badges.IsValidIndex(i) ? Badges[i] : NAME_None);
	}
	U = OldU;
	return Over;
}

const AArcHero* AArcHUD::CardTakenBy(int32 Index) const
{
	return bMenuClass && MenuClasses.IsValidIndex(Index) ? AArcHero::ClassTakenBy(GetWorld(), MenuClasses[Index], MenuOwner.Get()) : nullptr;
}

int32 AArcHUD::DrawHeroGrid(const TArray<FArcCard>& Cards)
{
	const AArcPlayerController* PC = MenuController();
	const bool bPad = PC && PC->IsUsingGamepad();
	const int32 N = Cards.Num();
	constexpr float W = 270.f, H = 336.f, Gap = 26.f, Top = 172.f, Sheet = 1240.f;
	const float Full = N * W + (N - 1) * Gap;
	const float OldU = U;
	U *= FMath::Min(1.f, (Canvas->ClipX / U - 70.f) / Full);
	const float X0 = Canvas->ClipX * 0.5f - Full * 0.5f * U, Y0 = Top * OldU;

	float Mx = -1.f, My = -1.f;
	if (PlayerOwner && !bPad) PlayerOwner->GetMousePosition(Mx, My);
	int32 Over = bPad ? FMath::Clamp(PC->GetPadCard(), 0, FMath::Max(0, N - 1)) : INDEX_NONE;
	for (int32 i = 0; i < N; ++i)
	{
		const float X = X0 + i * (W + Gap) * U;
		if (Mx >= X && Mx <= X + W * U && My >= Y0 && My <= Y0 + H * U) Over = i;
		if (ForcedCard == i) Over = i;
	}
	if (Over != INDEX_NONE) ShownHero = Over;
	ShownHero = FMath::Clamp(ShownHero, 0, FMath::Max(0, N - 1));

	HoverLift.SetNumZeroed(N);
	const float Age = float(FPlatformTime::Seconds() - MenuSince);
	for (int32 i = 0; i < N; ++i)
	{
		const FArcCard& C = Cards[i];
		HoverLift[i] = FMath::FInterpTo(HoverLift[i], ShownHero == i ? 1.f : 0.f, MenuDt, 14.f);
		const float T = FMath::Clamp((Age - i * 0.05f) / 0.32f, 0.f, 1.f);
		const float Back = 1.f + 2.2f * FMath::Pow(T - 1.f, 3.f) + 1.2f * FMath::Pow(T - 1.f, 2.f);
		const float X = X0 + i * (W + Gap) * U, Y = Y0 - (1.f - Back) * 600.f * U - HoverLift[i] * 12.f * U;
		const float B = FMath::Lerp(4.f, 12.f, HoverLift[i]) * U;
		FLinearColor Edge = ChoixGold * FMath::Lerp(0.35f, 1.f, HoverLift[i]);
		Edge.A = 1.f;
		Piece(TEXT("choix_bord"), X - B, Y - B, W * U + 2 * B, H * U + 2 * B, Edge);
		Piece(TEXT("choix"), X, Y, W * U, H * U);
		Piece(TEXT("illustration"), X + 16 * U, Y + 16 * U, (W - 32.f) * U, 232.f * U, ChoixPlate(C.Color));
		Icon(C.Icon, X + W * 0.5f * U, Y + 132 * U, 262.f * U, C.Color);
		Say(C.Name, X + W * 0.5f * U, Y + 280 * U, 34.f * U, ChoixBone, 0.5f, false, (W - 26.f) * U);
		if (const AArcHero* Holder = CardTakenBy(i))
		{
			// déjà pris : carte éteinte, cadenas, et le nom du joueur à sa couleur
			const float Cx = X + W * 0.5f * U;
			Piece(TEXT("choix"), X, Y, W * U, H * U, FLinearColor(0.012f, 0.009f, 0.016f, 0.6f));
			Piece(TEXT("losange_verrouille"), Cx - 62 * U, Y + 44 * U, 124.f * U, 124.f * U);
			Piece(TEXT("bandeau"), X - 4 * U, Y + 180 * U, (W + 8.f) * U, 84.f * U);
			Say(TEXT("Déjà pris"), Cx, Y + 205 * U, 25.f * U, ChoixBone, 0.5f, false, (W - 40.f) * U);
			Say(Holder->GetDisplayName(), Cx, Y + 237 * U, 30.f * U, Holder->GetPlayerColor(), 0.5f, true, (W - 40.f) * U);
			continue;
		}
		if (MenuClasses.IsValidIndex(i) && !ArcDeblocage::IsOpen(GetWorld(), MenuClasses[i]))
		{
			// pas encore gagné : on devine sa silhouette, et ce qu'il faut faire
			const float Cx = X + W * 0.5f * U;
			Piece(TEXT("choix"), X, Y, W * U, H * U, FLinearColor(0.012f, 0.009f, 0.016f, 0.72f));
			Piece(TEXT("losange_verrouille"), Cx - 62 * U, Y + 44 * U, 124.f * U, 124.f * U);
			Piece(TEXT("bandeau"), X - 4 * U, Y + 180 * U, (W + 8.f) * U, 84.f * U);
			Say(TEXT("Verrouillé"), Cx, Y + 205 * U, 30.f * U, ChoixBone, 0.5f, true, (W - 40.f) * U);
			Say(ArcDeblocage::How(MenuClasses[i]), Cx, Y + 237 * U, 24.f * U, ChoixGold, 0.5f, false, (W - 40.f) * U);
			continue;
		}
		const FString KeyName = !bPad ? FString::FromInt(i + 1) : Over == i ? ArcPad::Key(PC, TEXT("A")) : FString();
		if (!KeyName.IsEmpty()) Key(KeyName, X + W * 0.5f * U, Y + H * U, 1.1f);
	}
	U = OldU;

	if (Cards.IsValidIndex(ShownHero))
	{
		const FArcCard& C = Cards[ShownHero];
		const float Sw = FMath::Min(Sheet * U, Canvas->ClipX - 30 * U);
		U *= Sw / (Sheet * U); // écran étroit : toute la fiche rétrécit
		const float X = Canvas->ClipX * 0.5f - Sw * 0.5f, Y = 566.f * OldU;
		Piece(TEXT("texte"), X, Y, Sw, 366.f * U);
		Say(C.Name, X + 270 * U, Y + 62 * U, 54.f * U, ChoixBone, 0.5f, false, 440.f * U);
		if (const AArcHero* Holder = CardTakenBy(ShownHero)) Say(TEXT("Déjà pris par ") + Holder->GetDisplayName(), X + 270 * U, Y + 112 * U, 27.f * U, Holder->GetPlayerColor(), 0.5f, true, 440.f * U);
		else if (MenuClasses.IsValidIndex(ShownHero) && !ArcDeblocage::IsOpen(GetWorld(), MenuClasses[ShownHero])) Say(FString(TEXT("Se débloque : ")) + FString(ArcDeblocage::How(MenuClasses[ShownHero])).ToLower(), X + 270 * U, Y + 112 * U, 27.f * U, ChoixGold, 0.5f, true, 440.f * U);
		else Say(C.Kind, X + 270 * U, Y + 112 * U, 27.f * U, ChoixGold, 0.5f, false, 440.f * U);
		Paragraph(C.Desc, X + 270 * U, Y + 172 * U, 420.f * U, 30.f * U, ChoixSoft, 4, 0.5f);
		Say(C.Numbers, X + 860 * U, Y + 50 * U, 28.f * U, ChoixGold, 0.5f, false, 640.f * U);
		for (int32 i = 0; i < FMath::Min(2, C.Effects.Num()); ++i)
		{
			const FArcEffectInfo& E = C.Effects[i];
			const float Ey = Y + (84.f + i * 132.f) * U;
			Piece(TEXT("effet"), X + 520 * U, Ey, 680.f * U, 120.f * U);
			Icon(E.Icon, X + 584 * U, Ey + 60 * U, 104.f * U, E.Color);
			Say(E.Name, X + 654 * U, Ey + 32 * U, 32.f * U, E.Color, 0.f, false, 530.f * U);
			Paragraph(E.Text, X + 654 * U, Ey + 66 * U, 530.f * U, 24.f * U, ChoixSoft, 2, 0.f);
		}
		U = OldU;
	}
	return Over;
}

// ------------------------------------------------------------------------------------------------
// Petites cartes : choix d'une capacité
// ------------------------------------------------------------------------------------------------

void AArcHUD::DrawTypeTab(EArcCardType Type, float X, float Y, float W)
{
	const FChoixType& T = ChoixTypeOf(Type);
	Piece(TEXT("onglet"), X, Y, W, 44.f * U, T.Color);
	Piece(T.Logo, X + 14 * U, Y + 7 * U, 30.f * U, 30.f * U);
	Say(T.Word, X + W * 0.5f + 14 * U, Y + 22 * U, 25.f * U, FLinearColor::White, 0.5f, true, W - 72 * U);
}

void AArcHUD::DrawAbout(const FArcCard& C, float X, float Y, float W, bool bPad)
{
	// de quel sort on parle, et sur quelle touche
	static const TCHAR* const Pads[] = { TEXT("RT"), TEXT("X"), TEXT("Y"), TEXT("B"), TEXT("LB") };
	const float H = 44.f * U, Cy = Y + H * 0.5f;
	Piece(TEXT("puce"), X, Y, W, H);
	FString Text = C.About;
	if (C.Type == EArcCardType::Bonus) Text = TEXT("Pour ton héros");
	else if (C.Type == EArcCardType::Spell && Text.IsEmpty()) Text = TEXT("Va sur la touche"); // sinon, d'où vient ce sort
	else if (C.Type == EArcCardType::Swap) Text = TEXT("Remplace ") + C.About;
	const bool bKey = C.Slot >= 0 && C.Slot < int32(UE_ARRAY_COUNT(Pads));
	const FString KeyName = bKey ? (bPad ? ArcPad::Key(MenuController(), Pads[C.Slot]) : FString(ArcConfort::KeyOf(C.Slot))) : FString();
	const float Left = C.AboutIcon.IsNone() ? 14.f * U : 50.f * U, Right = bKey ? (KeyName.Len() > 2 ? 72.f : 46.f) * U : 12.f * U;
	if (!C.AboutIcon.IsNone()) Icon(C.AboutIcon, X + 28 * U, Cy, 42.f * U, C.Color);
	Say(Text, X + Left + (W - Left - Right) * 0.5f, Cy, 21.f * U, ChoixBone, 0.5f, false, W - Left - Right);
	if (bKey) Key(KeyName, X + W - Right * 0.5f - 2 * U, Cy, 0.76f);
}

void AArcHUD::DrawSmallEffect(const FArcEffectInfo& E, float X, float Y, float W)
{
	Icon(E.Icon, X + 22 * U, Y + 22 * U, 46.f * U, E.Color);
	const float Tx = X + 50 * U, Tw = W - 50 * U;
	const FString Title = E.Seconds > 0.f ? E.Name + TEXT(", ") + ChoixSeconds(E.Seconds) : E.Name;
	Say(Title, Tx, Y + 12 * U, 21.f * U, E.Color, 0.f, false, Tw);
	Say(E.Text, Tx, Y + 34 * U, 18.f * U, ChoixSoft, 0.f, false, Tw, true);
}

void AArcHUD::DrawTallCard(const FArcCard& C, float X, float Y, float H, FName Badge, bool bPad)
{
	const float W = 320.f * U, Mx = X + W * 0.5f, In = 284.f * U, Ix = X + 18 * U;
	Piece(TEXT("choix"), X, Y, W, H * U);
	DrawTypeTab(C.Type, X + 16 * U, Y + 14 * U, 288.f * U);
	float Ty = Y + 66 * U;
	Piece(TEXT("illustration"), Ix, Ty, In, 118.f * U, ChoixPlate(C.Color) * FLinearColor(0.45f, 0.45f, 0.45f, 1.f)); // foncé : les icônes dorées ressortent aussi
	Icon(Tex(C.Icon) || C.AboutIcon.IsNone() ? C.Icon : C.AboutIcon, Mx, Ty + 59 * U, 122.f * U, C.Color);
	if (!Badge.IsNone()) Icon(Badge, Mx + 58 * U, Ty + 90 * U, 56.f * U, C.Color);
	Ty += 146 * U;
	Say(C.Name, Mx, Ty, 32.f * U, ChoixBone, 0.5f, false, In);
	DrawAbout(C, Ix, Ty + 24 * U, In, bPad);
	Ty += 88 * U;
	if (C.Type == EArcCardType::Damage && !C.Numbers.IsEmpty())
	{
		// se lit d'un coup d'œil : avant, après, rien d'autre
		Say(C.Before, Mx, Ty + 26 * U, 21.f * U, ChoixSoft * FLinearColor(0.7f, 0.7f, 0.7f, 1.f), 0.5f, false, In, true);
		Say(TEXT("devient"), Mx, Ty + 54 * U, 17.f * U, ChoixSoft * FLinearColor(0.5f, 0.5f, 0.5f, 1.f), 0.5f, false, In, true);
		Say(C.Numbers, Mx, Ty + 86 * U, 28.f * U, ChoixGold, 0.5f, false, In);
		return;
	}
	if (C.Numbers.IsEmpty() && (C.Type == EArcCardType::Damage || C.Type == EArcCardType::Bonus || C.Type == EArcCardType::Upgrade || C.Type == EArcCardType::Variant))
	{
		// aucun chiffre à comparer : la description en grand, puis l'effet nouveau s'il y en a un
		const bool bEffect = C.Effects.Num() > 0;
		Paragraph(C.Desc, Mx, Ty + (bEffect ? 6.f : 26.f) * U, In, (bEffect ? 24.f : 27.f) * U, ChoixBone, bEffect ? 3 : 4, 0.5f);
		if (bEffect) DrawSmallEffect(C.Effects[0], Ix, Ty + 106 * U, In);
		return;
	}
	Paragraph(C.Desc, Mx, Ty, In, 20.f * U, ChoixSoft, 2, 0.5f);
	Ty += 54 * U;
	if (!C.Before.IsEmpty())
	{
		// la même durée des deux côtés n'apprend rien : sans elle, les chiffres restent grands
		FString Was = C.Before, Now = C.Numbers;
		const int32 WasAt = Was.Find(TEXT(" pendant ")), NowAt = Now.Find(TEXT(" pendant "));
		if (WasAt != INDEX_NONE && NowAt != INDEX_NONE && Was.Mid(WasAt) == Now.Mid(NowAt))
		{
			Was.LeftInline(WasAt);
			Now.LeftInline(NowAt);
		}
		Say(TEXT("Avant : ") + Was, Mx, Ty - 4 * U, 18.f * U, ChoixSoft * FLinearColor(0.6f, 0.6f, 0.6f, 1.f), 0.5f, false, In, true);
		Say(TEXT("Après : ") + Now, Mx, Ty + 18 * U, 21.f * U, ChoixGold, 0.5f, false, In);
	}
	else Say(C.Numbers, Mx, Ty + 8 * U, 22.f * U, ChoixGold, 0.5f, false, In);
	const int32 N = FMath::Min(2, C.Effects.Num());
	for (int32 i = 0; i < N; ++i) DrawSmallEffect(C.Effects[i], Ix, Ty + (N == 1 ? 44.f : 36.f + i * 48.f) * U, In);
}

int32 AArcHUD::DrawOffers(const FLinearColor& Tint, float CenterY, float& OutBottom)
{
	const AArcPlayerController* PC = MenuController();
	const bool bPad = PC && PC->IsUsingGamepad();
	const int32 N = MenuCards.Num();
	// plus hautes seulement si une carte a deux effets à montrer
	const float H = MenuCards.ContainsByPredicate([](const FArcCard& C) { return C.Effects.Num() > 1; }) ? 510.f : 472.f;
	const float W = 320.f, Gap = 34.f, FullW = N * W + (N - 1) * Gap;
	const float OldU = U;
	U *= FMath::Min(1.f, (Canvas->ClipX / U - 40.f) / FullW); // écran coupé : les cartes rétrécissent ensemble
	const float X0 = Canvas->ClipX * 0.5f - FullW * 0.5f * U, Y0 = CenterY - H * 0.5f * U;
	const auto At = [&](int32 i) { return FVector2D(X0 + i * (W + Gap) * U, Y0); };

	float Mx = -1.f, My = -1.f;
	if (PlayerOwner && !bPad) PlayerOwner->GetMousePosition(Mx, My);
	int32 Over = bPad ? FMath::Clamp(PC->GetPadCard(), 0, FMath::Max(0, N - 1)) : INDEX_NONE;
	for (int32 i = 0; i < N; ++i)
	{
		const FVector2D P = At(i);
		if (Mx >= P.X && Mx <= P.X + W * U && My >= P.Y && My <= P.Y + H * U) Over = i;
		if (ForcedCard == i) Over = i;
	}
	HoverLift.SetNumZeroed(N);
	const float Age = float(FPlatformTime::Seconds() - MenuSince);
	for (int32 i = 0; i < N; ++i)
	{
		HoverLift[i] = FMath::FInterpTo(HoverLift[i], Over == i ? 1.f : 0.f, MenuDt, 14.f);
		// arrivée : chaque carte monte et dépasse un peu avant de se poser
		const float T = FMath::Clamp((Age - i * 0.06f) / 0.32f, 0.f, 1.f);
		const float Back = 1.f + 2.2f * FMath::Pow(T - 1.f, 3.f) + 1.2f * FMath::Pow(T - 1.f, 2.f);
		const FVector2D P = At(i) + FVector2D(0, (1.f - Back) * 600.f * U - HoverLift[i] * 12.f * U);
		// liseré à la couleur de celui qui choisit : fin au repos, épais sur la carte visée
		const float B = FMath::Lerp(5.f, 12.f, HoverLift[i]) * U;
		FLinearColor Edge = Tint * FMath::Lerp(0.5f, 1.f, HoverLift[i]);
		Edge.A = 1.f;
		Piece(TEXT("choix_bord"), P.X - B, P.Y - B, W * U + 2 * B, H * U + 2 * B, Edge);
		const FName Badge = MenuBadges.IsValidIndex(i) ? MenuBadges[i] : NAME_None;
		DrawTallCard(MenuCards[i], P.X, P.Y, H, Badge, bPad);
		const FString KeyName = !bPad ? FString::FromInt(i + 1) : Over == i ? ArcPad::Key(PC, TEXT("A")) : FString();
		if (!KeyName.IsEmpty()) Key(KeyName, P.X + W * 0.5f * U, P.Y + H * U, 1.1f);
	}
	OutBottom = Y0 + H * U;
	U = OldU;
	return Over;
}

void AArcHUD::DrawFace(const AArcHero* H, float Cx, float Cy, float Size, const FLinearColor& Ring)
{
	// portrait cerclé à la couleur du joueur, la même que l'anneau sous ses pieds
	const float W = Size, Hh = Size * 202.f / 176.f, R = Size * 0.09f;
	Piece(TEXT("hexa_fond"), Cx - W * 0.5f - R, Cy - Hh * 0.5f - R, W + 2 * R, Hh + 2 * R, Ring);
	Piece(TEXT("hexa_fond"), Cx - W * 0.5f, Cy - Hh * 0.5f, W, Hh);
	const FArcClassDef* Def = H->GetClassDef();
	if (!Def || H->NeedsClassChoice()) return;
	const float P = Size * 88.f / 0.364f / 176.f;
	Tile(Tex(FName(*(TEXT("T_Portrait_") + Def->Id.ToString()))), Cx - P * 0.5f, Cy - P * 0.5f, P, P, FLinearColor::White);
}

void AArcHUD::DrawChooser(AArcHero* Me, float Top, bool bGroup, const FLinearColor& Tint, const FString& Sub)
{
	// à qui le tour : visage, nom et couleur du joueur
	const float Mx = Canvas->ClipX * 0.5f, W = FMath::Min(640.f * U, Canvas->ClipX - 30 * U), H = 100.f * U, Cy = Top + H * 0.5f;
	Piece(TEXT("bandeau"), Mx - W * 0.5f, Top, W, H);
	DrawFace(Me, Mx - W * 0.5f + 62 * U, Cy, 104.f * U, Tint);
	const float Tx = Mx + 56 * U, Tw = W - 150 * U;
	const FString Title = Me->NeedsClassChoice() ? TEXT("Sélectionne ton héros") : TEXT("Sélectionne ta capacité");
	Say(bGroup ? Me->GetDisplayName() : Title, Tx, Cy - 18 * U, 38.f * U, bGroup ? Me->GetPlayerColor() : ChoixBone, 0.5f, true, Tw);
	Say(bGroup ? (Sub.IsEmpty() ? Title : Title + TEXT("  ·  ") + Sub) : Sub, Tx, Cy + 22 * U, 23.f * U, bGroup ? ChoixBone : ChoixGold, 0.5f, false, Tw);

	// les suivants
	TArray<const AArcHero*> Waiting;
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It) if (*It != Me && It->IsChoosing()) Waiting.Add(*It);
	const float Nx = Mx + W * 0.5f + 60 * U;
	if (Waiting.Num() == 0 || Nx + (Waiting.Num() * 70.f + 10.f) * U > Canvas->ClipX) return;
	Say(TEXT("Encore à choisir"), Nx - 26 * U, Cy - 50 * U, 19.f * U, ChoixSoft, 0.f, true, 0.f, true);
	for (int32 i = 0; i < Waiting.Num(); ++i) DrawFace(Waiting[i], Nx + (i * 70.f + 10.f) * U, Cy + 6 * U, 54.f * U, Waiting[i]->GetPlayerColor());
}

void AArcHUD::DrawMenus(AArcHero* Me)
{
	const double Real = FPlatformTime::Seconds();
	MenuDt = MenuLast > 0.0 ? FMath::Min(0.1f, float(Real - MenuLast)) : 0.f;
	MenuLast = Real;
	if (Me->IsTreeOpen())
	{
		DrawTree(Me);
		return;
	}
	bMenuTree = false;
	Film = nullptr; // les petits films ne restent pas en mémoire pendant le jeu
	FilmOf = NAME_None;
	const TArray<FName>& Offers = Me->GetOffers();
	const bool bClass = Me->NeedsClassChoice();
	const bool bOpen = bClass || Offers.Num() > 0;
	if (bOpen && (!bMenuOpen || Offers != MenuOffers || bClass != bMenuClass || MenuOwner.Get() != Me))
	{
		MenuOwner = Me;
		MenuSince = Real;
		ShownHero = bClass ? AArcHero::FreeClass(GetWorld(), 0, Me) : 0; // jamais sur un héros déjà pris
		if (AArcPlayerController* Chooser = MenuController()) Chooser->ResetPadCard(ShownHero);
		MenuOffers = Offers;
		bMenuClass = bClass;
		MenuCards.Reset();
		MenuClasses.Reset();
		MenuBadges.Reset();
		if (bClass)
		{
			for (const FArcClassDef& C : ArcData::Classes())
			{
				FArcCard Card;
				Card.Name = C.Name;
				Card.Kind = FString::Printf(TEXT("%.0f vie, %.0f %s"), C.Health, C.Resource, *C.ResourceName.ToLower());
				Card.Desc = C.Desc;
				Card.Numbers = TEXT("Tes deux premiers sorts");
				Card.Icon = FName(*(TEXT("T_Portrait_") + C.Id.ToString()));
				Card.Color = C.Color;
				for (const FName& Id : C.Start)
				{
					if (ArcJeu::bRandomStart && Id != C.Start[0])
					{
						Card.Effects.Add({ TEXT("T_Sort_hasard"), TEXT("Un sort au hasard"), TEXT("Un autre à chaque partie"), FLinearColor(0.85f, 0.7f, 0.4f), 0.f });
						continue;
					}
					if (const FArcAbility* A = ArcData::FindSpell(C.Id, Id)) Card.Effects.Add({ FName(*(TEXT("T_Sort_") + Id.ToString())), A->Name, A->Desc, A->Color, 0.f });
				}
				MenuCards.Add(Card);
				MenuClasses.Add(C.Id);
			}
		}
		else
		{
			for (int32 i = 0; i < Offers.Num(); ++i)
			{
				MenuCards.Add(Me->DescribeOffer(i));
				const bool bElement = FArcOffer::Unpack(Offers[i]).Type == EArcOffer::Element;
				MenuBadges.Add(bElement && MenuCards.Last().Effects.Num() > 0 ? MenuCards.Last().Effects[0].Icon : NAME_None);
			}
		}
	}
	bMenuOpen = bOpen;
	HoverCard = INDEX_NONE;
	const float Mx = Canvas->ClipX * 0.5f;
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (!bOpen)
	{
		// un autre joueur choisit : on sait qui, et pourquoi le jeu est arrêté
		TArray<const AArcHero*> Who;
		for (TActorIterator<AArcHero> It(GetWorld()); It; ++It)
		{
			const bool bReads = It->IsReading() && !It->IsLocallyControlled() && !AnySheetOpen();
			if (*It != Me && (It->IsChoosing() || bReads)) Who.Add(*It);
		}
		if (Who.Num() == 0 || !GetWorld()->IsPaused()) return;
		const float Faces = Who.Num() * 84.f, W = 560.f + Faces, X = Mx - W * 0.5f * U, Cy = 290.f * U;
		Piece(TEXT("bandeau"), X, Cy - 50 * U, W * U, 100.f * U);
		for (int32 i = 0; i < Who.Num(); ++i) DrawFace(Who[i], X + (56.f + i * 84.f) * U, Cy, 76.f * U, Who[i]->GetPlayerColor());
		const float Tx = X + (Faces + 20.f + (W - Faces - 40.f) * 0.5f) * U;
		Say(Who.Num() > 1 ? FString::Printf(TEXT("%d joueurs"), Who.Num()) : Who[0]->GetDisplayName(), Tx, Cy - 18 * U, 34.f * U, Who.Num() > 1 ? ChoixBone : Who[0]->GetPlayerColor(), 0.5f, true, 510.f * U);
		const bool bAllRead = !Who.ContainsByPredicate([](const AArcHero* H) { return H->IsChoosing(); });
		FString Wait = bAllRead ? (Who.Num() > 1 ? TEXT("lisent leur fiche") : TEXT("lit sa fiche")) : (Who.Num() > 1 ? TEXT("choisissent leur capacité") : TEXT("choisit sa capacité"));
		if (G && G->ChoiceSeconds > 0) Wait += FString::Printf(TEXT("  ·  encore %d s"), G->ChoiceSeconds);
		Say(Wait, Tx, Cy + 21 * U, 23.f * U, ChoixSoft, 0.5f, false, 510.f * U, true);
		return;
	}

	const UArcCouch* Couch = UArcCouch::Get(this);
	const bool bCouch = Couch && Couch->IsActive();
	int32 Heroes = 0;
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It) ++Heroes;
	const bool bGroup = Heroes > 1;
	const float A = FMath::Clamp(float(Real - MenuSince) * 5.f, 0.f, 1.f);
	// le choix d'une capacité laisse deviner le jeu derrière ; celui du héros est un vrai écran
	DrawRect(FLinearColor(0.004f, 0.002f, 0.007f, (bClass ? 0.8f : 0.55f) * A), 0, 0, Canvas->ClipX, Canvas->ClipY);
	const FLinearColor Tint = bGroup ? Me->GetPlayerColor() : ChoixGold;
	if (bCouch && !bClass)
	{
		// son panneau reste allumé, celui des autres est assombri avec le jeu
		const TArray<AArcPlayerController*> PCs = Couch->Controllers();
		const int32 Seat = PCs.IndexOfByPredicate([Me](const AArcPlayerController* P) { return P->GetHero() == Me; });
		if (!Couch->IsSplit() && Seat != INDEX_NONE) DrawCouchPanel(Me, Canvas->ClipX * (Seat + 0.5f) / PCs.Num());
	}

	FString Sub;
	if (!bClass)
	{
		Sub = Me->GetLevel() >= ArcData::ThirdSpellLevel && Me->NumSpells() < ArcData::MaxSpells
			? FString(TEXT("Ton 3e sort est débloqué !")) : FString::Printf(TEXT("Niveau %d"), Me->GetLevel());
		if (G && G->ChoiceSeconds > 0) Sub += FString::Printf(TEXT("  ·  encore %d s"), G->ChoiceSeconds);
	}
	const AArcPlayerController* PC = MenuController();
	FString Keys = TEXT("1");
	for (int32 i = 2; i <= MenuCards.Num(); ++i) Keys += FString::Printf(TEXT("%s%d"), i == MenuCards.Num() ? TEXT(" ou ") : TEXT(", "), i);
	const FString Help = PC && PC->IsUsingGamepad() ? TEXT("Stick gauche : changer de carte    ") + ArcPad::Word(ArcPad::IsPlayStation(PC), TEXT("A")) + TEXT(" : choisir")
		: FString::Printf(TEXT("Clique sur une carte ou appuie sur %s"), *Keys);
	float HelpY = Canvas->ClipY - 74 * U;
	if (bClass)
	{
		if (bGroup) Say(Me->GetDisplayName(), Mx, 38 * U, 40.f * U, Me->GetPlayerColor(), 0.5f, true);
		Say(TEXT("Sélectionne ton héros"), Mx, 96 * U, 68.f * U, ChoixBone, 0.5f, true);
		HoverCard = MenuCards.Num() > 4 ? DrawHeroGrid(MenuCards) : DrawCards(MenuCards, MenuBadges, 206.f);
	}
	else
	{
		DrawChooser(Me, 112 * U, bGroup, Tint, Sub);
		HoverCard = DrawOffers(Tint, 504 * U, HelpY);
		HelpY += 46 * U;
	}
	Say(Help, Mx, HelpY, 23.f * U, ChoixBone, 0.5f, true, Canvas->ClipX - 20 * U, true);
	FString Release; // le bouton de ceux qui ont déjà choisi : « Rond », « B » ou les deux
	bool bRelease = false;
	for (const AArcPlayerController* P : bClass && bCouch ? Couch->Controllers() : TArray<AArcPlayerController*>())
	{
		if (!P->GetHero() || !P->GetHero()->CanReleaseClass()) continue;
		bRelease = true;
		const FString Button = ArcPad::Word(ArcPad::IsPlayStation(P), TEXT("B"));
		if (P->IsUsingGamepad() && !Release.Contains(Button, ESearchCase::CaseSensitive)) Release += (Release.IsEmpty() ? TEXT("") : TEXT(" ou ")) + Button;
	}
	if (bRelease)
	{
		Say(TEXT("Déjà choisi ? ") + (Release.IsEmpty() ? FString() : Release + TEXT(" à la manette ou ")) + TEXT("E au clavier pour changer de héros"), Mx, HelpY + 34 * U, 21.f * U, ChoixSoft, 0.5f, true, Canvas->ClipX - 20 * U, true);
	}
}

bool AArcHUD::MenuReady() const
{
	return !bMenuOpen || FPlatformTime::Seconds() - MenuSince > 0.6;
}