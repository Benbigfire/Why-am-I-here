// Ce que l'ATH fait pour aider sans déranger : voile de vie basse, flèches vers les derniers ennemis, conseils du début un par un,
// et les explications de la page Confort. Règles et valeurs : ArcConfortCore.h.
#include "ArcHUD.h"
#include "ArcConfort.h"
#include "ArcArena.h"
#include "ArcCharacterBase.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMenu.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"
#include "ArcRoster.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

namespace
{
	const FLinearColor AideBone = FLinearColor::FromSRGBColor(FColor(0xF3, 0xE8, 0xCF));
	const FLinearColor AideNight = FLinearColor::FromSRGBColor(FColor(0x2B, 0x23, 0x38));

	void AideTri(TArray<FCanvasUVTri>& Out, const FVector2D& A, const FLinearColor& Ca, const FVector2D& B, const FLinearColor& Cb, const FVector2D& C, const FLinearColor& Cc)
	{
		FCanvasUVTri& T = Out.AddDefaulted_GetRef();
		T.V0_Pos = A; T.V1_Pos = B; T.V2_Pos = C;
		T.V0_Color = Ca; T.V1_Color = Cb; T.V2_Color = Cc;
	}
}

float AArcHUD::Grown(float Px) const
{
	if (ArcConfort::Now().Text == 0 || !Canvas) return Px;
	const float Unit = FMath::Max(0.1f, Canvas->ClipY / 1080.f);
	return ArcConfort::TextPx(Px / Unit, ArcConfort::Now().Text) * Unit;
}

void AArcHUD::DrawLowLife(const AArcHero* Me)
{
	if (!Me || Me->IsDead() || Me->NeedsClassChoice()) return;
	const float K = ArcConfort::LowGlow(Me->GetHealthPct(), GetWorld()->GetTimeSeconds(), ArcConfort::Now().bCalm);
	if (K <= 0.f) return;
	// seulement les bords : le milieu de l'image, où l'on se bat, reste net
	const float W = Canvas->ClipX, H = Canvas->ClipY, D = 150.f * U;
	const FLinearColor Edge(0.55f, 0.01f, 0.015f, 0.5f * K), Gone(0.55f, 0.01f, 0.015f, 0.f);
	const FVector2D O[4] = { { 0, 0 }, { W, 0 }, { W, H }, { 0, H } }, I[4] = { { D, D }, { W - D, D }, { W - D, H - D }, { D, H - D } };
	TArray<FCanvasUVTri> Tris;
	Tris.Reserve(8);
	for (int32 i = 0; i < 4; ++i)
	{
		const int32 j = (i + 1) % 4;
		AideTri(Tris, O[i], Edge, O[j], Edge, I[i], Gone);
		AideTri(Tris, O[j], Edge, I[j], Gone, I[i], Gone);
	}
	FCanvasTriangleItem Item(Tris, GWhiteTexture);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}

void AArcHUD::DrawStragglers(const AArcHero* Me)
{
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (!ArcConfort::Now().bGuide || !G || !Me || Me->IsDead() || G->Phase != EArcPhase::Fight || G->EnemiesLeft > ArcConfort::ArrowMost) return;
	TArray<const AArcCharacterBase*, TInlineAllocator<4>> Last;
	for (const AArcCharacterBase* C : UArcRoster::Characters(GetWorld()))
	{
		if (C->IsDead() || C->bBoss || C->IsServant() || !Me->IsEnemyOf(C) || FVector::Dist2D(C->GetActorLocation(), Me->GetActorLocation()) > 6000.f) continue;
		if (Last.Num() >= ArcConfort::ArrowMost) return; // des serviteurs, un piège : ce n'est pas la fin
		Last.Add(C);
	}
	const FLinearColor Foe = ArcConfort::Color(ArcConfort::FoeOf(ArcConfort::Now().Vision));
	for (const AArcCharacterBase* C : Last)
	{
		const FVector S = Project(C->GetActorLocation());
		const ArcConfort::FArrow A = ArcConfort::ArrowTo(float(S.X), float(S.Y), S.Z <= 0.f, Canvas->ClipX, Canvas->ClipY, U);
		if (!A.bShow) continue;
		const FVector2D At(A.X, A.Y), Dir(FMath::Cos(A.Angle), FMath::Sin(A.Angle)), Side(-Dir.Y, Dir.X);
		const auto Head = [&](float Grow, const FLinearColor& Col)
		{
			TArray<FCanvasUVTri> Tris;
			AideTri(Tris, At + Dir * (50.f + Grow * 1.6f) * U, Col, At + Dir * (24.f - Grow) * U + Side * (19.f + Grow) * U, Col, At + Dir * (24.f - Grow) * U - Side * (19.f + Grow) * U, Col);
			FCanvasTriangleItem Item(Tris, GWhiteTexture);
			Item.BlendMode = SE_BLEND_Translucent;
			Canvas->DrawItem(Item);
		};
		Head(4.f, AideNight);
		Head(0.f, Foe);
		const float R = 30.f * U, Gw = 46.f * U, Gh = Gw * 70.f / 92.f;
		Piece(TEXT("bille"), A.X - R - 3 * U, A.Y - R - 3 * U, 2 * R + 6 * U, 2 * R + 6 * U, AideNight);
		Piece(TEXT("bille"), A.X - R, A.Y - R, 2 * R, 2 * R, Foe);
		Piece(TEXT("gobelin"), A.X - Gw * 0.5f, A.Y - Gh * 0.5f, Gw, Gh);
	}
}

FString AArcHUD::ControlsLine(const AArcPlayerController* PC)
{
	if (PC && PC->IsUsingGamepad())
	{
		const bool bPs = ArcPad::IsPlayStation(PC);
		const auto W = [bPs](const TCHAR* Xbox) { return ArcPad::Word(bPs, Xbox); };
		return TEXT("Stick gauche : bouger · ") + W(TEXT("RT")) + TEXT(" : attaque · ") + W(TEXT("X")) + TEXT(" ") + W(TEXT("Y")) + TEXT(" ") + W(TEXT("B"))
			+ TEXT(" : sorts · ") + W(TEXT("A")) + TEXT(" : roulade · Flèche droite : ta fiche · Flèche bas : la carte · ") + W(TEXT("Vue")) + TEXT(" : ton sac");
	}
	const int32 K = ArcConfort::Now().Keys;
	return FString::Printf(TEXT("%s : bouger · Clic gauche : attaque · %s %s %s : sorts · Espace : roulade · C : ta fiche · M : la carte · I : ton sac"),
		K == ArcConfort::Mouse ? TEXT("Clic droit") : K == ArcConfort::Wasd ? TEXT("W A S D") : TEXT("Z Q S D"), ArcConfort::KeyOf(1), ArcConfort::KeyOf(2), ArcConfort::KeyOf(3));
}

void AArcHUD::DrawLesson(AArcHero* Me, float Dt)
{
	ArcConfort::FLessons& L = ArcConfort::Lessons();
	const uint32 Did = Me->LearnedNow | (IsSheetOpen(Me) ? 1u << ArcConfort::Sheet : 0u);
	Me->LearnedNow = 0;
	if (!ArcConfort::Now().bGuide || L.bAll()) return;
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	const bool bFight = G && (G->Phase == EArcPhase::Fight || G->Phase == EArcPhase::Boss) && G->EnemiesLeft > 0;
	if (L.Step(Dt, Did, bFight) && !UArcMenu::IsTestRun()) ArcConfort::Save();
	const float Al = L.Alpha();
	if (Al <= 0.f || Me->IsDead()) return;

	const AArcPlayerController* PC = Cast<AArcPlayerController>(PlayerOwner);
	const bool bPad = PC && PC->IsUsingGamepad();
	const int32 Kb = ArcConfort::Now().Keys;
	FString Cap, Text;
	switch (L.Shown)
	{
	case ArcConfort::Move: Cap = bPad ? TEXT("Stick") : Kb == ArcConfort::Mouse ? TEXT("Clic D") : Kb == ArcConfort::Wasd ? TEXT("WASD") : TEXT("ZQSD"); Text = !bPad && Kb == ArcConfort::Mouse ? TEXT("Maintiens pour bouger") : TEXT("Pour bouger"); break;
	case ArcConfort::Attack: Cap = bPad ? ArcPad::Key(PC, TEXT("RT")) : FString(ArcConfort::KeyOf(0)); Text = ArcConfort::Now().bToggle ? TEXT("Attaque, puis encore pour arrêter") : TEXT("Maintiens pour attaquer"); break;
	case ArcConfort::Spell: Cap = bPad ? ArcPad::Key(PC, TEXT("X")) : FString(ArcConfort::KeyOf(1)); Text = TEXT("Lance ton sort"); break;
	case ArcConfort::Dodge: Cap = bPad ? ArcPad::Key(PC, TEXT("A")) : FString(TEXT("Espace")); Text = TEXT("Roule juste avant le coup : il passe à travers"); break;
	default: Cap = bPad ? TEXT(">") : TEXT("C"); Text = TEXT("Vois ce que font tes sorts"); break;
	}
	// au-dessus de ce qui occupe le bas de l'écran, là où le joueur l'a mis
	float Y = Canvas->ClipY - 60.f * U;
	for (const ArcAth::EPiece Below : { ArcAth::Sorts, ArcAth::Boss })
	{
		if (Below == ArcAth::Boss && !BossBar.IsVisible()) continue;
		const FBox2D B = BoxOf(Below);
		if (B.Min.Y > Canvas->ClipY * 0.5) Y = FMath::Min(Y, float(B.Min.Y) - 40.f * U);
	}
	const bool bDone = L.Has(L.Shown); // réussi : elle s'efface en montant
	Y -= bDone ? (1.f - Al) * 26.f * U : 0.f;
	const float Px = 26.f * U, Tw = TextWidth(Text, Px), Kw = 92.f * U, W = Tw + Kw + 54.f * U, X = (Canvas->ClipX - W) * 0.5f;
	Piece(TEXT("plaque"), X, Y - 28 * U, W, 56.f * U, FLinearColor(1, 1, 1, 0.92f * Al));
	if (Al > 0.5f) Key(Cap, X + 22 * U + Kw * 0.5f, Y);
	Say(Text, X + 30 * U + Kw, Y, Px, FLinearColor(AideBone.R, AideBone.G, AideBone.B, Al), 0.f, true);
}

FString AArcHUD::OptionNote(const UArcMenu& Menu)
{
	const TArray<FArcMenuItem>& Items = Menu.GetItems();
	if (!Items.IsValidIndex(Menu.GetSelected())) return FString();
	const ArcConfort::FSet& S = ArcConfort::Now();
	switch (Items[Menu.GetSelected()].Action)
	{
	case EArcMenuAction::AutoCast: return TEXT("À la manette, ton héros attaque et lance ses sorts tout seul. En jeu, chacun peut changer avec la flèche du haut.");
	case EArcMenuAction::Interface: return TEXT("Déplace, agrandis ou réduis la barre du boss, tes sorts et le reste de l'écran.");
	case EArcMenuAction::PadButtons: return ArcPad::GetChoice() == 0 ? TEXT("Le jeu reconnaît la manette de chaque joueur. S'il se trompe, choisis ici.") : TEXT("Les mêmes boutons pour toutes les manettes.");
	case EArcMenuAction::Drunk: return TEXT("Quand ton héros est soûl, l'image tangue un peu. Si ça te dérange, réduis cet effet ou coupe-le.");
	case EArcMenuAction::Comfort: return TEXT("Difficulté, touches, vibration, taille du texte, couleurs : le jeu s'adapte à toi.");
	case EArcMenuAction::Help: return S.Help == 0 ? TEXT("Tu reçois les dégâts normaux.") : S.Help == 1 ? TEXT("Tu reçois un quart de dégâts en moins.") : S.Help == 2 ? TEXT("Tu reçois deux fois moins de dégâts.") : S.Help == 3 ? TEXT("Plus dur : tu reçois un quart de dégâts en plus.") : TEXT("Bien plus dur : tu reçois moitié plus de dégâts.");
	case EArcMenuAction::Toggle: return S.bToggle ? TEXT("Un appui lance l'attaque, un autre l'arrête. Rien à garder enfoncé.") : TEXT("L'attaque continue tant que tu gardes le bouton enfoncé.");
	case EArcMenuAction::Keyboard: return S.Keys == ArcConfort::Mouse ? TEXT("Clic droit pour bouger. Sorts : Q, W et E.") : S.Keys == ArcConfort::Wasd ? TEXT("W A S D pour bouger. Sorts : Q, E et R. Relique : F.") : TEXT("Z Q S D pour bouger. Sorts : A, E et R. Relique : F.");
	case EArcMenuAction::Rumble: return TEXT("La manette vibre quand tu frappes fort, quand tu es touché et quand tu réussis un combo.");
	case EArcMenuAction::Shake: return TEXT("L'image bouge un peu à chaque coup donné. À 0 %, elle reste fixe.");
	case EArcMenuAction::Calm: return S.bCalm ? TEXT("Rien ne clignote, et les éclats de lumière sont plus faibles.") : TEXT("Les coups, le feu et la foudre font briller les personnages.");
	case EArcMenuAction::TextSize: return TEXT("Agrandit les petits textes partout dans le jeu. Les titres ne changent pas.");
	case EArcMenuAction::Colors: return S.Vision == ArcConfort::RedGreen ? TEXT("Attaques ennemies en violet, vie des ennemis en orange, vie des alliés en bleu.") : TEXT("Si tu confonds le rouge et le vert, essaie l'autre choix.");
	case EArcMenuAction::Guide: return TEXT("Tes sorts brillent quand ils font un combo, et une flèche montre les derniers ennemis.");
	default: return FString();
	}
}
