// ATH en pâte à modeler : héros, sorts, cartes de choix. Images : Art/ath et Art/icones (Outils/ath.ps1).
// Toutes les positions sont données pour un écran de 1080 de haut, puis multipliées par U.
#include "ArcHUD.h"
#include "ArcGuard.h"
#include "ArcHero.h"
#include "ArcCouch.h"
#include "ArcAbilities.h"
#include "ArcGameState.h"
#include "ArcPlayerController.h"
#include "ArcStatusComponent.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

namespace
{
	constexpr float HudPad = 24.f; // marge d'ombre autour de chaque pièce (Art/source/ath.html)
	const FLinearColor UiBone = FLinearColor::FromSRGBColor(FColor(0xF3, 0xE8, 0xCF));
	const FLinearColor UiSoft = FLinearColor::FromSRGBColor(FColor(0xE6, 0xDA, 0xC2));
	const FLinearColor UiNight = FLinearColor::FromSRGBColor(FColor(0x2B, 0x23, 0x38));
	const FLinearColor UiGold = FLinearColor::FromSRGBColor(FColor(0xFF, 0xC9, 0x4A));
	const FLinearColor UiRed = FLinearColor::FromSRGBColor(FColor(0xE0, 0x38, 0x2C));
	const FLinearColor UiLime = FLinearColor::FromSRGBColor(FColor(0xC3, 0xD6, 0x2F));
	const FLinearColor UiMana = FLinearColor::FromSRGBColor(FColor(0x4F, 0x8C, 0xFF));

	/** Couleur d'une case ou d'une carte : franche, mais assez foncée pour que l'icône ressorte. */
	FLinearColor UiPlate(const FLinearColor& C)
	{
		FLinearColor H = C.LinearRGBToHSV();
		H.G = FMath::Min(0.85f, H.G * 1.1f);
		H.B = FMath::Clamp(H.B * 0.42f, 0.16f, 0.42f);
		FLinearColor Out = H.HSVToLinearRGB();
		Out.A = 1.f;
		return Out;
	}

	FString UiSeconds(float S)
	{
		if (FMath::IsNearlyEqual(S, FMath::RoundToFloat(S), 0.05f)) return FString::Printf(TEXT("%.0f %s"), S, S < 1.5f ? TEXT("seconde") : TEXT("secondes"));
		return FString::Printf(TEXT("%.1f %s"), S, S < 2.f ? TEXT("seconde") : TEXT("secondes")).Replace(TEXT("."), TEXT(","));
	}
}

// ------------------------------------------------------------------------------------------------
// Outils de dessin
// ------------------------------------------------------------------------------------------------

UTexture2D* AArcHUD::Tex(FName Name)
{
	if (const TObjectPtr<UTexture2D>* Found = Textures.Find(Name)) return *Found;
	UTexture2D* T = nullptr;
	for (const TCHAR* Dir : { TEXT("Icones"), TEXT("ATH"), TEXT("Menu"), TEXT("Boss") })
	{
		const FString N = Name.ToString();
		T = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Arc/%s/%s.%s"), Dir, *N, *N), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (T) break;
	}
	Textures.Add(Name, T); // absente aussi : on ne la cherche qu'une fois
	return T;
}

void AArcHUD::Tile(UTexture2D* T, float X, float Y, float W, float H, const FLinearColor& C, const FBox2D& Uv)
{
	if (!T || !T->GetResource() || W <= 0.f || H <= 0.f) return;
	FCanvasTileItem It(FVector2D(X, Y), T->GetResource(), FVector2D(W, H), Uv.Min, Uv.Max, C);
	It.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(It);
}

void AArcHUD::Piece(const TCHAR* Name, float X, float Y, float W, float H, const FLinearColor& C, float V0, float V1)
{
	UTexture2D* T = Tex(FName(*(FString(TEXT("T_Ath_")) + Name)));
	if (!T)
	{
		DrawRect(C * FLinearColor(0.5f, 0.5f, 0.5f, 0.8f), X, Y + H * V0, W, H * (V1 - V0)); // images pas encore importées
		return;
	}
	// l'image est deux fois plus grande que la forme, marge comprise
	const float Tw = T->GetSizeX() * 0.5f, Th = T->GetSizeY() * 0.5f;
	const float Px = HudPad * W / (Tw - 2.f * HudPad), Py = HudPad * H / (Th - 2.f * HudPad);
	const float Fw = W + 2.f * Px, Fh = H + 2.f * Py;
	Tile(T, X - Px, Y - Py + Fh * V0, Fw, Fh * (V1 - V0), C, FBox2D(FVector2D(0, V0), FVector2D(1, V1)));
}

void AArcHUD::Fill(float X, float Y, float W, float H, float Pct, const FLinearColor& C)
{
	// boudin à bouts ronds : les deux bouts gardent leur forme, seul le milieu s'étire
	UTexture2D* T = Tex(TEXT("T_Ath_plein"));
	Pct = FMath::Clamp(Pct, 0.f, 1.f);
	if (Pct <= 0.f) return;
	const float Len = FMath::Max(H * 0.9f, W * Pct);
	if (!T) { DrawRect(C, X, Y, Len, H); return; }
	const float Tw = T->GetSizeX() * 0.5f, Th = T->GetSizeY() * 0.5f;
	const float S = H / (Th - 2.f * HudPad);
	const float Cap = FMath::Min(HudPad + 16.f, HudPad + Len * 0.5f / S);
	const float P = HudPad * S, Cw = Cap * S, Mid = Len + 2.f * P - 2.f * Cw;
	const float Uc = Cap / Tw, Hh = H + 2.f * P;
	Tile(T, X - P, Y - P, Cw, Hh, C, FBox2D(FVector2D(0, 0), FVector2D(Uc, 1)));
	if (Mid > 0.f) Tile(T, X - P + Cw, Y - P, Mid, Hh, C, FBox2D(FVector2D(Uc, 0), FVector2D(1.f - Uc, 1)));
	Tile(T, X - P + Cw + FMath::Max(0.f, Mid), Y - P, Cw, Hh, C, FBox2D(FVector2D(1.f - Uc, 0), FVector2D(1, 1)));
}

FVector2D AArcHUD::Say(const FString& S, float X, float CenterY, float Px, const FLinearColor& C, float Align, bool bOutline, float MaxW, bool bLight)
{
	if (S.IsEmpty() || !FSlateApplication::IsInitialized()) return FVector2D::ZeroVector;
	static const FString Heavy = []()
	{
		const FString Own = FPaths::ProjectContentDir() / TEXT("Arc/Police/Titre.ttf");
		return IFileManager::Get().FileExists(*Own) ? Own : FPaths::EngineContentDir() / TEXT("Slate/Fonts/Roboto-Black.ttf");
	}();
	static const FString Light = []()
	{
		const FString Own = FPaths::ProjectContentDir() / TEXT("Arc/Police/Texte.ttf");
		return IFileManager::Get().FileExists(*Own) ? Own : FPaths::EngineContentDir() / TEXT("Slate/Fonts/Roboto-Bold.ttf");
	}();
	static const FString Menu = []()
	{
		const FString Own = FPaths::ProjectContentDir() / TEXT("Arc/Police/Menu.ttf");
		return IFileManager::Get().FileExists(*Own) ? Own : Heavy;
	}();
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	FSlateFontInfo Font(bLight ? Light : bMenuFont ? Menu : Heavy, FMath::Max(6.f, FMath::RoundToFloat(Px * 0.75f)));
	FVector2D Size(Measure->Measure(S, Font));
	if (MaxW > 0.f && Size.X > MaxW)
	{
		Font.Size = FMath::Max(6.f, FMath::FloorToFloat(Font.Size * MaxW / Size.X));
		Size = FVector2D(Measure->Measure(S, Font));
	}
	if (bOutline)
	{
		Font.OutlineSettings.OutlineSize = FMath::Max(1, FMath::RoundToInt32(Px * 0.1f));
		Font.OutlineSettings.OutlineColor = FLinearColor(0.01f, 0.006f, 0.015f, C.A);
	}
	FCanvasTextItem It(FVector2D(FMath::RoundToFloat(X - Size.X * Align), FMath::RoundToFloat(CenterY - Size.Y * 0.5f)), FText::FromString(S), Font, C);
	It.Font = GEngine->GetMediumFont(); // sans lui, Unreal ne dessine rien ; la police affichée reste Font
	It.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(It);
	return Size;
}

float AArcHUD::Paragraph(const FString& S, float CenterX, float Y, float W, float Px, const FLinearColor& C, int32 MaxLines, float Align)
{
	if (!FSlateApplication::IsInitialized()) return Y;
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const FSlateFontInfo Font(FPaths::EngineContentDir() / TEXT("Slate/Fonts/Roboto-Bold.ttf"), FMath::Max(6.f, FMath::RoundToFloat(Px * 0.75f)));
	TArray<FString> Words, Lines;
	S.ParseIntoArray(Words, TEXT(" "));
	for (const FString& Word : Words)
	{
		// « : » et « ? » restent collés au mot d'avant
		const FString Try = Lines.Num() > 0 ? Lines.Last() + TEXT(" ") + Word : Word;
		if (Lines.Num() > 0 && ((Word.Len() == 1 && FChar::IsPunct(Word[0])) || Measure->Measure(Try, Font).X <= W || Lines.Num() >= MaxLines)) Lines.Last() = Try;
		else Lines.Add(Word);
	}
	for (const FString& L : Lines)
	{
		Say(L, CenterX, Y, Px, C, Align, false, W, true);
		Y += Px * 1.2f;
	}
	return Y;
}

void AArcHUD::Icon(FName Name, float Cx, float Cy, float Size, const FLinearColor& Fallback, float Alpha)
{
	const FString N = Name.ToString();
	if (UTexture2D* T = Tex(N.StartsWith(TEXT("T_")) ? Name : FName(*(TEXT("T_Effet_") + N))))
	{
		Tile(T, Cx - Size * 0.5f, Cy - Size * 0.5f, Size, Size, FLinearColor(1, 1, 1, Alpha));
		return;
	}
	const float S = Size * 0.72f;
	FLinearColor C = Fallback;
	C.A = Alpha;
	Piece(TEXT("bille"), Cx - S * 0.5f, Cy - S * 0.5f, S, S, C); // icône pas encore livrée
}

void AArcHUD::Balls(float X, float Cy, float D, int32 Lit, int32 Total, const FLinearColor& C)
{
	for (int32 i = 0; i < Total; ++i)
	{
		Piece(TEXT("bille"), X + i * D * 1.28f, Cy - D * 0.5f, D, D, i < Lit ? C : FLinearColor(0.02f, 0.015f, 0.03f, 0.85f));
	}
}

void AArcHUD::Key(const FString& S, float Cx, float Cy, float Scale)
{
	const bool bWide = S.Len() > 2;
	const float W = (bWide ? 78.f : 44.f) * Scale * U, H = 38.f * Scale * U;
	Piece(bWide ? TEXT("touche_large") : TEXT("touche"), Cx - W * 0.5f, Cy - H * 0.5f, W, H);
	Say(S, Cx, Cy, 24.f * Scale * U, UiNight, 0.5f, false, W * 0.86f);
}

// ------------------------------------------------------------------------------------------------
// En haut à gauche : le héros, sa vie, son expérience, ses effets
// ------------------------------------------------------------------------------------------------

void AArcHUD::DrawHero(AArcHero* Me, float Dt)
{
	const FArcClassDef* Def = Me->GetClassDef();
	const float X = 38.f * U, Y = 22.f * U, W = 176.f * U, H = 202.f * U;
	Piece(TEXT("hexa_fond"), X, Y, W, H); // blanc plein : le personnage se lit d'un coup d'œil
	Piece(TEXT("hexa_cadre"), X, Y, W, H);
	if (Def)
	{
		// le visage réagit : coup reçu, niveau gagné, mort
		if (PortraitsOf != Def->Id)
		{
			// tous les visages d'avance : chargé au moment de s'en servir, le premier laissait le cadre vide
			PortraitsOf = Def->Id;
			for (const TCHAR* M : { TEXT(""), TEXT("_mort"), TEXT("_touche"), TEXT("_content") }) Tex(FName(*(TEXT("T_Portrait_") + Def->Id.ToString() + M)));
		}
		if (Me->GetLevel() > LastLevel && LastLevel > 0) HappyLeft = 2.f;
		LastLevel = Me->GetLevel();
		HappyLeft = FMath::Max(0.f, HappyLeft - Dt);
		const TCHAR* Mood = Me->IsDead() ? TEXT("_mort") : HurtFlash > 0.f ? TEXT("_touche") : HappyLeft > 0.f ? TEXT("_content") : TEXT("");
		const FString Base = TEXT("T_Portrait_") + Def->Id.ToString();
		UTexture2D* T = Tex(FName(*(Base + Mood)));
		if (!T) T = Tex(FName(*Base));
		// le chapeau dépasse exprès au-dessus du cadre
		const float P = 88.f / 0.364f * U;
		if (T) Tile(T, X + (W - P) * 0.5f, Y + (H - P) * 0.5f, P, P, FLinearColor::White);
		else Say(Def->Name.Left(1), X + W * 0.5f, Y + H * 0.5f, 110.f * U, UiPlate(Def->Color), 0.5f);
	}

	// la barre descend d'un coup, la traînée claire suit : on voit ce qu'on vient de perdre
	const float Hp = Me->GetHealthPct();
	if (Hp < ShownHealth - 0.001f && Hp < LastHealth) HurtFlash = 1.f;
	LastHealth = Hp;
	HurtFlash = FMath::Max(0.f, HurtFlash - Dt * 3.f);
	ShownHealth = Hp > ShownHealth ? Hp : FMath::Max(Hp, ShownHealth - Dt * 0.45f);

	const float Bx = 34.f * U, By = 214.f * U;
	Piece(TEXT("barre_vie"), Bx, By, 300.f * U, 48.f * U);
	Fill(Bx + 9 * U, By + 8 * U, 282.f * U, 32.f * U, ShownHealth, FLinearColor(1.f, 0.8f, 0.7f));
	Fill(Bx + 9 * U, By + 8 * U, 282.f * U, 32.f * U, Hp, UiRed);
	Say(FString::Printf(TEXT("%d / %d"), FMath::CeilToInt(Me->GetHealth()), FMath::CeilToInt(Me->GetMaxHealth())), Bx + 150 * U, By + 24 * U, 25.f * U, UiBone, 0.5f, true);

	const float Ey = By + 54.f * U;
	Piece(TEXT("barre_xp"), Bx, Ey, 300.f * U, 34.f * U);
	Fill(Bx + 7 * U, Ey + 6 * U, 286.f * U, 22.f * U, Me->GetXPPct(), UiLime);
	Say(FString::Printf(TEXT("%d / %d XP"), Me->GetXP(), Me->XPToNext()), Bx + 150 * U, Ey + 17 * U, 19.f * U, UiBone, 0.5f, true);

	Piece(TEXT("niveau"), 184.f * U, 158.f * U, 66.f * U, 66.f * U);
	Say(FString::FromInt(Me->GetLevel()), 217.f * U, 191.f * U, 32.f * U, UiBone, 0.5f, true);

	// effets en cours : logo, nom, une bille par seconde restante
	float Sy = Ey + 62.f * U;
	if (UArcStatusComponent* St = Me->GetStatus())
	{
		for (const FArcStatusEntry& E : St->GetAll())
		{
			const float Rem = St->Remaining(E.Type);
			if (Rem <= 0.f || (E.Type == EArcStatus::Wet && Me->IsInWater())) continue;
			const FLinearColor C = Arc::StatusUiColor(E.Type);
			Icon(FName(*Arc::StatusIcon(E.Type)), 58.f * U, Sy, 46.f * U, C);
			Say(Arc::StatusName(E.Type), 88.f * U, Sy - 11 * U, 21.f * U, C, 0.f, true);
			const int32 Left = FMath::CeilToInt32(Rem);
			Balls(89.f * U, Sy + 13 * U, 13.f * U, FMath::Min(Left, 10), FMath::Min(Left, 10), C);
			Sy += 54.f * U;
		}
	}
	if (Me->IsInDeepWater())
	{
		const bool bSink = Me->IsSinking();
		Say(bSink ? TEXT("Tu coules ! Sors de l'eau") : TEXT("Tu nages"), 38.f * U, Sy, 22.f * U, bSink ? FLinearColor(0.4f, 0.65f, 1.f) : UiSoft, 0.f, true);
		Sy += 34.f * U;
	}
	FeedY = Sy + 6.f * U;
}

// ------------------------------------------------------------------------------------------------
// En bas au centre : attaque de base (pentagone), sorts (losanges)
// ------------------------------------------------------------------------------------------------

void AArcHUD::DrawSlots(AArcHero* Me, float Dt)
{
	const TCHAR* Keys[] = { TEXT("Clic"), TEXT("Q"), TEXT("W"), TEXT("E"), TEXT("D") };
	const TCHAR* Pads[] = { TEXT("RT"), TEXT("X"), TEXT("Y"), TEXT("B"), TEXT("LB") };
	static_assert(UE_ARRAY_COUNT(Keys) == ArcData::NumSlots, "une touche par emplacement");
	const AArcPlayerController* PC = Cast<AArcPlayerController>(PlayerOwner);
	const bool bPad = PC && PC->IsUsingGamepad();
	const FArcKit& K = Me->GetKit();
	const bool bRelic = K.Abilities.IsValidIndex(ArcData::RelicSlot) && K.Abilities[ArcData::RelicSlot].IsValid();
	const float Xs[] = { -221.f, -79.f, 71.f, 221.f, 371.f };
	const float Mx = Canvas->ClipX * 0.5f, Cy = Canvas->ClipY - 98.f * U;

	Piece(TEXT("barre_mana"), Mx - 195 * U, Cy - 96 * U, 390.f * U, 18.f * U);
	Fill(Mx - 191 * U, Cy - 93 * U, 382.f * U, 12.f * U, Me->GetResource() / FMath::Max(1.f, Me->GetMaxResource()), UiMana);

	if (bPad)
	{
		const float Rx = Mx - (Me->GetGuard()->CanUse() ? 488.f : 338.f) * U; // le bouclier du guerrier prend la place voisine
		Key(TEXT("A"), Rx, Cy + 72.f * U);
		Say(TEXT("Roulade"), Rx, Cy + 40.f * U, 23.f * U, UiBone, 0.5f, true);
		if (Me->IsAutoCasting()) Say(TEXT("Sorts automatiques"), Mx, Cy - 116 * U, 23.f * U, UiGold, 0.5f, true);
	}

	DrawGuard(Me, Mx - 363 * U, Cy, 74.f * U, bPad, 72.f * U, 1.f);

	ReadyPop.SetNumZeroed(ArcData::NumSlots);
	WasReady.SetNumZeroed(ArcData::NumSlots);
	for (int32 i = 0; i < ArcData::NumSlots; ++i)
	{
		const float Cx = Mx + Xs[i] * U;
		const bool bHas = K.Abilities.IsValidIndex(i) && K.Abilities[i].IsValid();
		if (!bHas)
		{
			if (i == ArcData::RelicSlot && !bRelic) continue;
			Piece(TEXT("losange_verrouille"), Cx - 74 * U, Cy - 74 * U, 148.f * U, 148.f * U);
			Say(FString::Printf(TEXT("Niveau %d"), ArcData::ThirdSpellLevel), Cx, Cy + 72 * U, 23.f * U, UiBone, 0.5f, true);
			continue;
		}
		const FArcAbility& A = K.Abilities[i];
		const float Cd = Me->GetCooldownLeft(i);
		const bool bNoRes = Me->GetResource() < A.Cost;
		const bool bReady = Cd <= 0.f;
		if (bReady && !WasReady[i] && A.Cooldown > 1.f) ReadyPop[i] = 1.f; // le sort revient : la case fait un petit bond
		WasReady[i] = bReady;
		ReadyPop[i] = FMath::Max(0.f, ReadyPop[i] - Dt * 4.f);
		const float S = (1.f + 0.13f * FMath::Sin(ReadyPop[i] * PI)) * U;

		const bool bBase = i == 0;
		const float R = (bBase ? 66.f : 74.f) * S;
		const float Oy = bBase ? 2.f * U : 0.f;
		const FLinearColor Back = bBase && A.Element == EArcElement::None ? FLinearColor(0.1f, 0.075f, 0.14f) : UiPlate(A.Color);
		Piece(bBase ? TEXT("pentagone") : TEXT("losange"), Cx - R, Cy + Oy - R, 2 * R, 2 * R, Back);
		Icon(FName(*(TEXT("T_Sort_") + A.Id.ToString())), Cx, Cy + Oy + (bBase ? 4.f * S : 0.f), (bBase ? 96.f : 100.f) * S, A.Color, bNoRes ? 0.45f : 1.f);

		const TCHAR* Veil = bBase ? TEXT("voile_pentagone") : TEXT("voile");
		if (Cd > 0.12f && A.Cooldown > 1.f)
		{
			// l'ombre se vide vers le bas pendant la recharge
			const float P = FMath::Clamp(Cd / A.Cooldown, 0.f, 1.f);
			const float V0 = 0.18f, V1 = 0.82f;
			Piece(Veil, Cx - R, Cy + Oy - R, 2 * R, 2 * R, FLinearColor(0.006f, 0.004f, 0.01f, 0.3f));
			Piece(Veil, Cx - R, Cy + Oy - R, 2 * R, 2 * R, FLinearColor(0.006f, 0.004f, 0.01f, 0.6f), V1 - (V1 - V0) * P, 1.f);
			Say(Cd >= 1.f ? FString::Printf(TEXT("%.0f"), FMath::CeilToFloat(Cd)) : FString::Printf(TEXT("%.1f"), Cd).Replace(TEXT("."), TEXT(",")), Cx, Cy, 46.f * U, UiBone, 0.5f, true);
		}
		else if (bNoRes) Piece(Veil, Cx - R, Cy + Oy - R, 2 * R, 2 * R, FLinearColor(0.02f, 0.06f, 0.35f, 0.45f)); // pas assez de mana

		// l'élément de l'attaque de base se lit sur son logo
		if (bBase && A.Element != EArcElement::None)
		{
			const TArray<FArcEffectInfo> E = ArcData::Effects(A);
			const int32 At = E.IndexOfByPredicate([](const FArcEffectInfo& X) { return X.Icon != TEXT("Heal"); });
			if (At != INDEX_NONE) Icon(E[At].Icon, Cx + 46 * U, Cy - 44 * U, 46.f * U, E[At].Color);
		}
		Key(bPad ? Pads[i] : Keys[i], Cx, Cy + 72.f * U);
	}
}

// ------------------------------------------------------------------------------------------------
// Cartes
// ------------------------------------------------------------------------------------------------

void AArcHUD::DrawEffect(const FArcEffectInfo& E, float X, float Y)
{
	Piece(TEXT("effet"), X, Y, 364.f * U, 88.f * U);
	Icon(E.Icon, X + 46 * U, Y + 44 * U, 74.f * U, E.Color);
	const float Tx = X + 92.f * U, W = 258.f * U;
	if (E.Seconds > 0.f)
	{
		Say(E.Name, Tx, Y + 20 * U, 26.f * U, E.Color, 0.f, false, W);
		Say(E.Text, Tx, Y + 44 * U, 19.f * U, UiSoft, 0.f, false, W, true);
		const int32 N = FMath::Clamp(FMath::RoundToInt32(E.Seconds), 1, 10); // une bille = une seconde
		const float D = N > 8 ? 11.f : 14.f;
		Balls(Tx + 2 * U, Y + 68 * U, D * U, N, N, E.Color);
		Say(UiSeconds(E.Seconds), Tx + (12 + N * D * 1.28f) * U, Y + 68 * U, 18.f * U, UiBone, 0.f, false, W - (12 + N * D * 1.28f) * U, true);
	}
	else
	{
		Say(E.Name, Tx, Y + 21 * U, 26.f * U, E.Color, 0.f, false, W);
		Paragraph(E.Text, Tx, Y + 45 * U, W, 18.f * U, UiSoft, 2, 0.f);
	}
}

void AArcHUD::DrawCard(const FArcCard& C, float X, float Y, bool bHover, const FString& KeyName, FName Badge)
{
	const float W = 440.f * U, Mx = X + W * 0.5f;
	if (bHover) Piece(TEXT("carte_or"), X - 14 * U, Y - 14 * U, 468.f * U, 748.f * U);
	Piece(TEXT("carte"), X, Y, W, 720.f * U);
	Piece(TEXT("illustration"), X + 24 * U, Y + 24 * U, 392.f * U, 200.f * U, UiPlate(C.Color));
	const bool bPortrait = C.Icon.ToString().StartsWith(TEXT("T_Portrait_"));
	Icon(C.Icon, Mx, Y + 124 * U, (bPortrait ? 268.f : 186.f) * U, C.Color);
	if (!Badge.IsNone()) Icon(Badge, Mx + 84 * U, Y + 176 * U, 84.f * U, C.Color);

	Piece(TEXT("texte"), X + 20 * U, Y + 240 * U, 400.f * U, 402.f * U);
	Say(C.Name, Mx, Y + 280 * U, 38.f * U, UiBone, 0.5f, false, 366.f * U);
	Say(C.Kind, Mx, Y + 314 * U, 22.f * U, UiGold, 0.5f, false, 366.f * U);
	if (C.Numbers.IsEmpty() && C.Effects.Num() == 0) Paragraph(C.Desc, Mx, Y + 440 * U, 340.f * U, 34.f * U, UiBone, 3, 0.5f); // simple bonus : une phrase, en grand
	else Paragraph(C.Desc, Mx, Y + 350 * U, 362.f * U, 23.f * U, UiSoft, 2, 0.5f);
	Say(C.Numbers, Mx, Y + 412 * U, 23.f * U, UiBone, 0.5f, false, 366.f * U);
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
		DrawCard(Cards[i], X, Y, Over == i, !bPad ? FString::FromInt(i + 1) : Over == i ? FString(TEXT("A")) : FString(), Badges.IsValidIndex(i) ? Badges[i] : NAME_None);
	}
	U = OldU;
	return Over;
}

void AArcHUD::DrawMenus(AArcHero* Me)
{
	const double Real = FPlatformTime::Seconds();
	MenuDt = MenuLast > 0.0 ? FMath::Min(0.1f, float(Real - MenuLast)) : 0.f;
	MenuLast = Real;
	const TArray<FName>& Offers = Me->GetOffers();
	const bool bClass = Me->NeedsClassChoice();
	const bool bOpen = bClass || Offers.Num() > 0;
	if (bOpen && (!bMenuOpen || Offers != MenuOffers || bClass != bMenuClass || MenuOwner.Get() != Me))
	{
		MenuOwner = Me;
		MenuSince = Real;
		if (AArcPlayerController* Chooser = MenuController()) Chooser->ResetPadCard();
		MenuOffers = Offers;
		bMenuClass = bClass;
		MenuCards.Reset();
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
					if (const FArcAbility* A = ArcData::FindSpell(C.Id, Id)) Card.Effects.Add({ FName(*(TEXT("T_Sort_") + Id.ToString())), A->Name, A->Desc, A->Color, 0.f });
				}
				MenuCards.Add(Card);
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
		// un autre joueur choisit : on sait pourquoi le jeu est arrêté
		TArray<FString> Who;
		for (TActorIterator<AArcHero> It(GetWorld()); It; ++It) if (*It != Me && It->IsChoosing()) Who.Add(It->GetDisplayName());
		if (Who.Num() == 0 || !GetWorld()->IsPaused()) return;
		Piece(TEXT("bandeau"), Mx - 380 * U, 250 * U, 760.f * U, 96.f * U);
		const FString S = FString::Join(Who, TEXT(", ")) + (Who.Num() > 1 ? TEXT(" choisissent leur capacité") : TEXT(" choisit sa capacité"));
		Say(S, Mx, 285 * U, 32.f * U, UiBone, 0.5f, false, 700.f * U);
		if (G && G->ChoiceSeconds > 0) Say(FString::Printf(TEXT("Le jeu reprend dans %d s au plus tard"), G->ChoiceSeconds), Mx, 320 * U, 21.f * U, UiSoft, 0.5f, false, 700.f * U, true);
		return;
	}

	const float A = FMath::Clamp(float(Real - MenuSince) * 5.f, 0.f, 1.f);
	DrawRect(FLinearColor(0.004f, 0.002f, 0.007f, 0.8f * A), 0, 0, Canvas->ClipX, Canvas->ClipY);
	const UArcCouch* Couch = UArcCouch::Get(this);
	if (Couch && Couch->IsActive()) Say(Me->GetDisplayName(), Mx, 38 * U, 40.f * U, Me->GetPlayerColor(), 0.5f, true); // chacun son tour
	Say(bClass ? TEXT("Sélectionne ton héros") : TEXT("Sélectionne ta capacité"), Mx, 96 * U, 68.f * U, UiBone, 0.5f, true);
	FString Sub;
	if (!bClass)
	{
		Sub = Me->GetLevel() >= ArcData::ThirdSpellLevel && Me->NumSpells() < ArcData::MaxSpells
			? FString(TEXT("Ton 3e sort est débloqué !")) : FString::Printf(TEXT("Niveau %d"), Me->GetLevel());
		if (G && G->ChoiceSeconds > 0) Sub += FString::Printf(TEXT("  Encore %d s pour choisir"), G->ChoiceSeconds);
	}
	Say(Sub, Mx, 154 * U, 29.f * U, UiGold, 0.5f, true);
	HoverCard = DrawCards(MenuCards, MenuBadges, 206.f);
	const AArcPlayerController* PC = MenuController();
	const FString Help = PC && PC->IsUsingGamepad() ? FString(TEXT("Stick gauche : changer de carte    A : choisir"))
		: FString::Printf(TEXT("Clique sur une carte ou appuie sur %s"), MenuCards.Num() > 3 ? TEXT("1, 2, 3 ou 4") : TEXT("1, 2 ou 3"));
	Say(Help, Mx, Canvas->ClipY - 74 * U, 27.f * U, UiBone, 0.5f, true, 0.f, true);
}

bool AArcHUD::MenuReady() const
{
	return !bMenuOpen || FPlatformTime::Seconds() - MenuSince > 0.6;
}
