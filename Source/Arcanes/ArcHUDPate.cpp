// ATH en pâte à modeler : héros, sorts, cartes de choix. Images : Art/ath et Art/icones (Outils/ath.ps1).
// Toutes les positions sont données pour un écran de 1080 de haut, puis multipliées par U.
#include "ArcHUD.h"
#include "ArcConfort.h"
#include "ArcForge.h"
#include "ArcHero.h"
#include "ArcCouch.h"
#include "ArcAbilities.h"
#include "ArcGameState.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"
#include "ArcSkill.h"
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
	FCanvasTileItem It(FVector2D(Shift.X(X), Shift.Y(Y)), T->GetResource(), FVector2D(W * Shift.S, H * Shift.S), Uv.Min, Uv.Max, C);
	It.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(It);
}

void AArcHUD::DrawRect(const FLinearColor& C, float X, float Y, float W, float H)
{
	Super::DrawRect(C, Shift.X(X), Shift.Y(Y), W * Shift.S, H * Shift.S);
}

void AArcHUD::DrawLine(float X0, float Y0, float X1, float Y1, const FLinearColor& C, float Thick)
{
	Super::DrawLine(Shift.X(X0), Shift.Y(Y0), Shift.X(X1), Shift.Y(Y1), C, Thick * Shift.S);
}

ArcAth::FScreen AArcHUD::AthScreen() const
{
	ArcAth::FScreen Sc;
	Sc.Wide = ArcAth::High * Canvas->ClipX / Canvas->ClipY; // pas U : les panneaux et les fiches le changent en route
	const UArcCouch* Couch = UArcCouch::Get(this);
	Sc.bCouch = Couch && Couch->IsActive();
	Sc.Seats = Sc.bCouch && !Couch->IsSplit() ? FMath::Max(1, Couch->Controllers().Num()) : 1;
	return Sc;
}

ArcAth::FPlace AArcHUD::PlaceOf(ArcAth::EPiece What, int32 Seat) const
{
	ArcAth::FPlace P = ArcAth::Place(What, ArcAth::Layout().Of[What], AthScreen(), Seat);
	const float Full = Canvas->ClipY / ArcAth::High;
	P.Tx *= Full;
	P.Ty *= Full;
	return P;
}

FBox2D AArcHUD::BoxOf(ArcAth::EPiece What, int32 Seat) const
{
	const ArcAth::FRect R = ArcAth::Box(What, AthScreen(), Seat);
	const float Full = Canvas->ClipY / ArcAth::High;
	return FBox2D(FVector2D(R.X0, R.Y0) * Full, FVector2D(R.X1, R.Y1) * Full);
}

float AArcHUD::KeepInside(float Cx, float Half) const
{
	const float Left = Shift.BackX(0.f) + Half, Right = Shift.BackX(Canvas->ClipX) - Half;
	return Left > Right ? (Left + Right) * 0.5f : FMath::Clamp(Cx, Left, Right);
}

void AArcHUD::Piece(const TCHAR* Name, float X, float Y, float W, float H, const FLinearColor& C, float V0, float V1)
{
	// une centaine de pièces par image : ni texte fabriqué, ni nom cherché quand on la connaît déjà
	UTexture2D*& T = PieceTextures.FindOrAdd(FCrc::StrCrc32(Name));
	if (!T) T = Tex(FName(*(FString(TEXT("T_Ath_")) + Name)));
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

/** La police d'un texte : celle de Content/Arc/Police quand elle existe. */
static const FString& FontFile(bool bLight, bool bMenu)
{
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
	return bLight ? Light : bMenu ? Menu : Heavy;
}

float AArcHUD::TextWidth(const FString& S, float Px) const
{
	if (S.IsEmpty() || !FSlateApplication::IsInitialized()) return 0.f;
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	return float(Measure->Measure(S, FSlateFontInfo(FontFile(false, bMenuFont), FMath::Max(6.f, FMath::RoundToFloat(Grown(Px) * 0.75f)))).X);
}

FVector2D AArcHUD::Say(const FString& S, float X, float CenterY, float Px, const FLinearColor& C, float Align, bool bOutline, float MaxW, bool bLight)
{
	if (S.IsEmpty() || !FSlateApplication::IsInitialized()) return FVector2D::ZeroVector;
	// agrandi ou réduit par le joueur : la police change de corps, le texte reste net
	X = Shift.X(X);
	CenterY = Shift.Y(CenterY);
	Px = Grown(Px) * Shift.S;
	MaxW *= Shift.S;
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	FSlateFontInfo Font(FontFile(bLight, bMenuFont), FMath::Max(6.f, FMath::RoundToFloat(Px * 0.75f)));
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
	return Size / Shift.S;
}

float AArcHUD::Paragraph(const FString& S, float CenterX, float Y, float W, float Px, const FLinearColor& C, int32 MaxLines, float Align)
{
	if (!FSlateApplication::IsInitialized()) return Y;
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const float Big = Grown(Px); // Say agrandit lui-même : ici, seulement pour couper les lignes et les espacer
	const FSlateFontInfo Font(FPaths::EngineContentDir() / TEXT("Slate/Fonts/Roboto-Bold.ttf"), FMath::Max(6.f, FMath::RoundToFloat(Big * 0.75f)));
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
		Y += Big * 1.2f;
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
	const TCHAR* Drawn = nullptr;
	const TCHAR* Spelled = nullptr;
	if (ArcPad::Symbol(S, Drawn, Spelled))
	{
		// croix, rond, carré, triangle ; en toutes lettres tant que les images ne sont pas importées
		const float D = 46.f * Scale * U;
		if (Tex(FName(*(FString(TEXT("T_Ath_")) + Drawn)))) Piece(Drawn, Cx - D * 0.5f, Cy - D * 0.5f, D, D);
		else Key(Spelled, Cx, Cy, Scale);
		return;
	}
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
	Piece(TEXT("barre_xp"), Bx, Ey, 300.f * U, 20.f * U);
	Fill(Bx + 5 * U, Ey + 4 * U, 290.f * U, 12.f * U, Me->GetXPPct(), UiLime);

	Piece(TEXT("niveau"), 184.f * U, 158.f * U, 66.f * U, 66.f * U);
	Say(FString::FromInt(Me->GetLevel()), 217.f * U, 191.f * U, 32.f * U, UiBone, 0.5f, true);

	// sous les reliques, toujours là : la touche qui dit ce qu'on porte et ce que font ses sorts
	if (!IsSheetOpen(Me))
	{
		const AArcPlayerController* PC = Cast<AArcPlayerController>(PlayerOwner);
		Key(PC && PC->IsUsingGamepad() ? TEXT(">") : TEXT("C"), 276.f * U, 176.f * U, 0.66f);
		Say(TEXT("Ta fiche"), 297.f * U, 176.f * U, 19.f * U, UiSoft, 0.f, true);
		if (Me->UsesTree())
		{
			// un point qui attend se voit, sans rien cacher du jeu
			const bool bPoint = Me->GetTree().Points > 0, bStick = PC && PC->IsUsingGamepad();
			const float Tx = 276.f * U + 21.f * U + TextWidth(TEXT("Ta fiche"), Grown(19.f * U)) + 40.f * U;
			if (!bStick) Key(TEXT("K"), Tx, 176.f * U, 0.66f);
			if (!bStick || bPoint) Say(bPoint ? TEXT("Un point à placer") : TEXT("Ton arbre"), Tx + (bStick ? -16.f : 21.f) * U, 176.f * U, 19.f * U, bPoint ? UiGold : UiSoft, 0.f, true);
		}
	}

	// effets en cours : un logo et ses secondes, côte à côte
	float Sy = Ey + 52.f * U;
	float Sx = 58.f * U;
	if (UArcStatusComponent* St = Me->GetStatus())
	{
		for (const FArcStatusEntry& E : St->GetAll())
		{
			const float Rem = St->Remaining(E.Type);
			if (Rem <= 0.f || !Arc::HasIcon(E.Type) || (E.Type == EArcStatus::Wet && Me->IsInWater())) continue;
			const FLinearColor C = Arc::StatusUiColor(E.Type);
			Icon(FName(*Arc::StatusIcon(E.Type)), Sx, Sy, 46.f * U, C);
			Say(FString::FromInt(FMath::CeilToInt32(Rem)), Sx + 17 * U, Sy + 17 * U, 21.f * U, UiBone, 0.5f, true);
			Sx += 54.f * U;
		}
		if (Sx > 60.f * U) Sy += 48.f * U;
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
	const TCHAR* Pads[] = { TEXT("RT"), TEXT("X"), TEXT("Y"), TEXT("B"), TEXT("LB") };
	static_assert(UE_ARRAY_COUNT(Pads) == ArcData::NumSlots, "une touche par emplacement");
	const AArcPlayerController* PC = Cast<AArcPlayerController>(PlayerOwner);
	const bool bPad = PC && PC->IsUsingGamepad();
	const FArcKit& K = Me->GetKit();
	const bool bRelic = K.Abilities.IsValidIndex(ArcData::RelicSlot) && K.Abilities[ArcData::RelicSlot].IsValid();
	const float Xs[] = { -221.f, -79.f, 71.f, 221.f, 371.f };
	const float Mx = Canvas->ClipX * 0.5f, Cy = Canvas->ClipY - 98.f * U;
	const double T = GetWorld()->GetTimeSeconds();
	const bool bCalm = ArcConfort::Now().bCalm;
	const uint32 Aimed = ArcConfort::Now().bGuide && !Me->IsDead() ? Me->GetAimedState() : 0u;
	const float Won = FMath::Clamp(1.f - float(T - Me->RewardedAt) / 0.45f, 0.f, 1.f); // un combo ou une esquive parfaite vient de rendre du temps
	const float No = Me->RefusedAt <= T ? FMath::Clamp(1.f - float(T - Me->RefusedAt) / 0.28f, 0.f, 1.f) : 0.f;

	Piece(TEXT("barre_mana"), Mx - 195 * U, Cy - 96 * U, 390.f * U, 18.f * U);
	Fill(Mx - 191 * U, Cy - 93 * U, 382.f * U, 12.f * U, Me->GetResource() / FMath::Max(1.f, Me->GetMaxResource()), UiMana);
	// c'est la ressource qui manque : sa barre s'éclaire
	if (No > 0.f && K.Abilities.IsValidIndex(Me->RefusedSlot) && !Me->CanPay(K.Abilities[Me->RefusedSlot])) Fill(Mx - 191 * U, Cy - 93 * U, 382.f * U, 12.f * U, 1.f, FLinearColor(1.f, 0.35f, 0.3f, 0.75f * No));

	if (bPad)
	{
		const float Rx = Mx - (ArcSkill::Has(*Me) ? 488.f : 338.f) * U; // la compétence de classe prend la place voisine
		if (HelpAge < 30.f)
		{
			// le temps de l'apprendre
			Key(ArcPad::Key(PC, TEXT("A")), Rx, Cy + 72.f * U);
			Say(TEXT("Roulade"), Rx, Cy + 40.f * U, 23.f * U, UiBone, 0.5f, true);
		}
		if (Me->IsAutoCasting()) Say(TEXT("AUTO"), Mx + 204 * U, Cy - 87 * U, 19.f * U, UiGold, 0.f, true);
	}

	DrawGuard(Me, Mx - 363 * U, Cy, 74.f * U, bPad, 72.f * U, 1.f);

	ReadyPop.SetNumZeroed(ArcData::NumSlots);
	WasReady.SetNumZeroed(ArcData::NumSlots);
	for (int32 i = 0; i < ArcData::NumSlots; ++i)
	{
		const float Cx = Mx + Xs[i] * U + (No > 0.f && Me->RefusedSlot == i ? 8.f * U * No * FMath::Sin(No * 18.f) : 0.f); // pas prêt : la case dit non de la tête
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
		const bool bNoRes = !Me->CanPay(A);
		const bool bReady = Cd <= 0.f;
		if (bReady && !WasReady[i] && A.Cooldown > 1.f) ReadyPop[i] = 1.f; // le sort revient : la case fait un petit bond
		WasReady[i] = bReady;
		ReadyPop[i] = FMath::Max(0.f, ReadyPop[i] - Dt * 4.f);
		const float S = (1.f + 0.13f * FMath::Sin(ReadyPop[i] * PI)) * U;

		const bool bBase = i == 0;
		const float R = (bBase ? 66.f : 74.f) * S;
		const float Oy = bBase ? 2.f * U : 0.f;
		const FLinearColor Back = bBase && A.Element == EArcElement::None ? FLinearColor(0.1f, 0.075f, 0.14f) : UiPlate(A.Color);
		// ce sort fera un combo sur l'ennemi visé : il est cerclé d'or. Quand un combo vient d'aider les recharges, elles brillent un instant
		const bool bCombo = !bBase && bReady && !bNoRes && ArcConfort::IsCombo(ArcConfort::Of(A.Element), A.bHeavy, Aimed);
		const float Shine = bCombo ? (bCalm ? 1.f : 0.82f + 0.18f * FMath::Sin(float(T) * 6.f)) : !bBase && !bReady ? Won : 0.f;
		if (Shine > 0.f)
		{
			// clair et large : la case de foudre est déjà jaune, un simple bord doré ne s'y voyait pas
			const float Rim = R + (bCombo ? 15.f : 8.f) * U, Halo = Rim + 13.f * U;
			if (bCombo) Piece(TEXT("voile"), Cx - Halo, Cy + Oy - Halo, 2 * Halo, 2 * Halo, FLinearColor(1.f, 0.62f, 0.1f, 0.5f * Shine));
			Piece(TEXT("losange"), Cx - Rim, Cy + Oy - Rim, 2 * Rim, 2 * Rim, FLinearColor(4.5f, 3.3f, 1.1f, Shine));
		}
		Piece(bBase ? TEXT("pentagone") : TEXT("losange"), Cx - R, Cy + Oy - R, 2 * R, 2 * R, Back);
		Icon(UArcForge::IconOf(A.Id), Cx, Cy + Oy + (bBase ? 4.f * S : 0.f), (bBase ? 96.f : 100.f) * S, A.Color, bNoRes ? 0.45f : 1.f);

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
		Key(bPad ? ArcPad::Key(PC, Pads[i]) : FString(ArcConfort::KeyOf(i)), Cx, Cy + 72.f * U);
	}
	DrawPower(Me, Mx + (bRelic ? 521.f : 371.f) * U, Cy, bPad);
}
