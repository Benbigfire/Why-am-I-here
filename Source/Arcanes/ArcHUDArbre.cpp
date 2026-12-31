// L'arbre de compétences à l'écran : quatre voies côte à côte, et à droite ce que fait la case visée, avec son petit film.
// Mêmes outils et mêmes unités que ArcHUDPate.cpp : positions pour un écran de 1920 sur 1080, multipliées par U.
// Les règles : ArcArbreCore.h. Les films : Art/icones/films, faits par Outils/ApercuArbre (sans eux, la grande icône à la place).
#include "ArcHUD.h"
#include "ArcArbreCore.h"
#include "ArcAbilities.h"
#include "ArcForge.h"
#include "ArcHero.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"
#include "ArcTelephone.h"
#include "ArcVoie.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "HAL/PlatformTime.h"

namespace
{
	const FLinearColor ArbreBone = FLinearColor::FromSRGBColor(FColor(0xF3, 0xE8, 0xCF));
	const FLinearColor ArbreSoft = FLinearColor::FromSRGBColor(FColor(0xE6, 0xDA, 0xC2));
	const FLinearColor ArbreGold = FLinearColor::FromSRGBColor(FColor(0xFF, 0xC9, 0x4A));
	const FLinearColor ArbreGrey(0.62f, 0.57f, 0.67f);
	const FLinearColor ArbreRope(0.055f, 0.04f, 0.075f);

	constexpr float TreeX = 40.f, TreeW = 226.f, TreeGap = 12.f, TreeRow = 137.f, TreeBase = 916.f;
	constexpr float FilmX = 1030.f, FilmY = 168.f, FilmW = 832.f, FilmH = 468.f;
	constexpr float BenchX = 1200.f, BenchY = 1040.f, BenchGap = 74.f;
	constexpr int32 FilmCols = 8, FilmRows = 6; // 48 images, 12 par seconde

	FLinearColor VoieColor(int32 V, float K = 1.f)
	{
		const ArcArbre::FVoie& Way = ArcArbre::Voie(V);
		return FLinearColor(Way.R * K, Way.G * K, Way.B * K);
	}
	float RowY(int32 Step) { return TreeBase - Step * TreeRow + (Step == ArcArbre::Steps - 1 ? 8.f : 0.f); }
	FVector2D TileAt(int32 V, int32 Tile)
	{
		const int32 Step = ArcArbre::StepOf(Tile);
		const float Side = Step == ArcArbre::Half ? (ArcArbre::ForkOf(Tile) ? 42.f : -42.f) : 0.f;
		return FVector2D(TreeX + V * (TreeW + TreeGap) + TreeW * 0.5f + Side, RowY(Step));
	}
	float TileR(ArcArbre::EKind K) { return K == ArcArbre::Sort ? 43.f : K == ArcArbre::Passif ? 38.f : K == ArcArbre::Choix ? 33.f : 48.f; }
	const TCHAR* TileShape(ArcArbre::EKind K) { return K == ArcArbre::Sort ? TEXT("losange") : K == ArcArbre::Passif ? TEXT("hexa_fond") : K == ArcArbre::Choix ? TEXT("bille") : TEXT("pentagone"); }

	struct FTold { FString Name, Text; FName Icon; };
	/** Le nom, le texte et l'image d'une case : ceux du sort ou de l'amélioration, ou les siens. */
	FTold TellTile(int32 V, int32 Tile, FName Class)
	{
		const ArcArbre::FNode& N = ArcArbre::Voie(V).Node[Tile];
		const FName Id(UTF8_TO_TCHAR(N.Id));
		if (N.Kind == ArcArbre::Sort)
		{
			if (const FArcAbility* A = ArcData::FindSpell(Class, Id)) return { A->Name, A->Desc, UArcForge::IconOf(Id) };
		}
		else if (N.Kind == ArcArbre::Choix)
		{
			if (const FArcUpgradeDef* D = ArcData::FindUpgrade(Class, Id)) return { D->Name, D->Desc, FName(*(TEXT("T_Amel_") + Id.ToString())) };
		}
		return { UTF8_TO_TCHAR(N.Name), UTF8_TO_TCHAR(N.Text), FName(UTF8_TO_TCHAR(N.Icon)) };
	}
}

void AArcHUD::MoveTree(int32 Dx, int32 Dy)
{
	AArcPlayerController* PC = MenuController();
	const AArcHero* H = MenuOwner.Get();
	if (!PC || !H || !H->IsTreeOpen()) return;
	if (!H->GetSwapIn().IsNone())
	{
		const int32 N = FMath::Max(1, H->GetSpells().Num());
		PC->SetPadCard((FMath::Clamp(PC->GetPadCard(), 0, N - 1) + Dx + N) % N);
	}
	else PC->SetPadCard(ArcArbre::Walk(PC->GetPadCard(), Dx, Dy, H->GetBench().Num()));
}

void AArcHUD::DrawFilm(FName Id, FName Fallback, float X, float Y, float W, float H, const FLinearColor& C)
{
	const double Real = FPlatformTime::Seconds();
	if (Id != FilmOf)
	{
		// un seul film en mémoire à la fois ; un court instant avant de le charger, pour qu'on puisse balayer l'arbre sans à-coups
		FilmOf = Id;
		FilmSince = Real;
		Film = nullptr;
		bFilmAsked = false;
	}
	if (!bFilmAsked && Real - FilmSince > 0.12)
	{
		bFilmAsked = true;
		const FString N = TEXT("T_Film_") + Id.ToString().ToLower();
		Film = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Arc/Icones/%s.%s"), *N, *N), nullptr, LOAD_NoWarn | LOAD_Quiet);
		FilmSince = Real;
	}
	DrawRect(FLinearColor(0.01f, 0.007f, 0.014f, 1.f), X, Y, W, H);
	if (Film)
	{
		const int32 At = int32((Real - FilmSince) * 12.0) % (FilmCols * FilmRows);
		// un demi-point de marge : sinon le bord de l'image voisine apparaît
		const FVector2D Cell(1.0 / FilmCols, 1.0 / FilmRows), Edge(1.0 / FMath::Max(1, Film->GetSizeX()), 1.0 / FMath::Max(1, Film->GetSizeY()));
		const FVector2D From(At % FilmCols * Cell.X, At / FilmCols * Cell.Y);
		Tile(Film, X, Y, W, H, FLinearColor::White, FBox2D(From + Edge, From + Cell - Edge));
		return;
	}
	const float Glow = H * 0.62f;
	FLinearColor Back = C * 0.35f;
	Back.A = 1.f;
	Piece(TEXT("bille"), X + (W - Glow) * 0.5f, Y + (H - Glow) * 0.5f, Glow, Glow, Back);
	Icon(Fallback, X + W * 0.5f, Y + H * 0.5f, H * 0.6f, C);
}

void AArcHUD::DrawTreeTile(int32 V, int32 Tile, const FArcTileLook& Look, FName IconName)
{
	const ArcArbre::EKind K = ArcArbre::Voie(V).Node[Tile].Kind;
	const FVector2D At = TileAt(V, Tile);
	const float Cx = TreeLeft + float(At.X) * U, Cy = TreeTop + float(At.Y) * U, R = TileR(K) * (1.f + 0.07f * Look.Over) * U;
	const TCHAR* Shape = TileShape(K);
	const float Pulse = 0.75f + 0.25f * FMath::Sin(float(FPlatformTime::Seconds()) * 5.f);
	const float Rim = Look.Over > 0.f ? 11.f : Look.bHave ? 5.f : Look.bNext ? 6.f : 0.f;
	if (Rim > 0.f)
	{
		const float B = R + Rim * U;
		const FLinearColor Edge = Look.Over > 0.f ? FLinearColor(4.5f, 3.6f, 1.6f) : Look.bHave ? FLinearColor(1.f, 0.6f, 0.1f) : FLinearColor(1.f, 1.f, 1.f, Pulse);
		Piece(Shape, Cx - B, Cy - B, 2 * B, 2 * B, Edge);
	}
	const bool bLit = Look.bHave || Look.bNext;
	FLinearColor Back = VoieColor(V, Look.bHave ? 0.75f : Look.bNext ? 0.5f : 0.16f);
	if (!bLit) Back += FLinearColor(0.05f, 0.045f, 0.06f, 0.f);
	if (Look.bShut) Back = FLinearColor(0.05f, 0.045f, 0.06f);
	Back.A = 1.f;
	Piece(Shape, Cx - R, Cy - R, 2 * R, 2 * R, Back);
	Icon(IconName, Cx, Cy, R * 1.45f, VoieColor(V), Look.bShut ? 0.25f : bLit ? 1.f : 0.6f);
}

void AArcHUD::DrawTree(AArcHero* Me)
{
	const double Real = FPlatformTime::Seconds();
	AArcPlayerController* PC = MenuController();
	const ArcArbre::FTree& Tree = Me->GetTree();
	const ArcArbre::FOwned Own = Me->GetOwned();
	const FName Class = Me->GetClassDef() ? Me->GetClassDef()->Id : NAME_None;
	const FName Coming = Me->GetSwapIn();
	if (!bMenuOpen || !bMenuTree || MenuOwner.Get() != Me)
	{
		MenuOwner = Me;
		MenuSince = Real;
		MenuOffers.Reset();
		MenuCards.Reset();
		bMenuClass = false;
		TreeSwap = NAME_None;
		// la manette commence sur ce qu'il peut prendre, dans sa voie d'abord
		int32 First = 0;
		for (int32 V = ArcArbre::NumVoies - 1; V >= 0; --V) if (Tree.CanTake(V, Tree.Have(V, Own), Own) && (Tree.Main() < 0 || Tree.Main() == V)) First = V * ArcArbre::Tiles + ArcArbre::TileOf(Tree.Have(V, Own), 0);
		if (PC) PC->ResetPadCard(First);
		TreeSeen = First;
	}
	bMenuOpen = bMenuTree = true;
	if (Coming != TreeSwap)
	{
		// l'échange a ses propres cases : la manette repart de la première, puis revient où elle était
		if (PC && !Coming.IsNone()) { TreeBack = PC->GetPadCard(); PC->ResetPadCard(0); }
		else if (PC) PC->ResetPadCard(TreeBack);
		TreeSwap = Coming;
	}
	HoverCard = INDEX_NONE;
	const float Fade = FMath::Clamp(float(Real - MenuSince) * 5.f, 0.f, 1.f);
	DrawRect(FLinearColor(0.004f, 0.002f, 0.007f, 0.86f * Fade), 0, 0, Canvas->ClipX, Canvas->ClipY);

	// un écran moins large que 16/9 (Steam Deck) : tout rétrécit ensemble
	const TGuardValue<float> KeepU(U, FMath::Min(Canvas->ClipX / 1920.f, Canvas->ClipY / 1080.f));
	TreeLeft = (Canvas->ClipX - 1920.f * U) * 0.5f;
	TreeTop = (Canvas->ClipY - 1080.f * U) * 0.5f;
	const auto X = [this](float V) { return TreeLeft + V * U; };
	const auto Y = [this](float V) { return TreeTop + V * U; };
	const bool bPad = PC && PC->IsUsingGamepad();
	float Mx = -1.f, My = -1.f;
	if (PlayerOwner && !bPad) PlayerOwner->GetMousePosition(Mx, My);
	const auto Near = [&](float Cx, float Cy, float R) { return FMath::Abs(Mx - X(Cx)) < R * U && FMath::Abs(My - Y(Cy)) < R * U; };
	const TArray<FName>& Bench = Me->GetBench();

	int32 Over = bPad && Coming.IsNone() ? PC->GetPadCard() : INDEX_NONE;
	if (Coming.IsNone())
	{
		for (int32 i = 0; i < ArcArbre::NumNodes; ++i)
		{
			const FVector2D At = TileAt(i / ArcArbre::Tiles, i % ArcArbre::Tiles);
			const bool bFork = ArcArbre::StepOf(i % ArcArbre::Tiles) == ArcArbre::Half;
			if (Near(float(At.X), float(At.Y), bFork ? 40.f : 60.f)) Over = i;
		}
		for (int32 k = 0; k < Bench.Num(); ++k) if (Near(BenchX + k * BenchGap, BenchY, 34.f)) Over = ArcArbre::NumNodes + k;
		if (ForcedCard != INDEX_NONE) Over = ForcedCard;
		if (Over != INDEX_NONE) TreeSeen = Over;
	}
	const bool bFading = Coming.IsNone() && Over == INDEX_NONE; // la souris est ailleurs : on garde la dernière fiche

	// ----- Les quatre voies -----
	Say(TEXT("Choisis ta voie"), X(40), Y(62), 56.f * U, ArbreBone, 0.f, true);
	const FString Left = Tree.Points <= 0 ? FString(TEXT("Gagne un niveau pour avoir un point")) : Tree.Points == 1 ? FString(TEXT("1 point à placer")) : FString::Printf(TEXT("%d points à placer"), Tree.Points);
	Say(Left, X(976), Y(66), (Tree.Points > 0 ? 28.f : 21.f) * U, Tree.Points > 0 ? ArbreGold : ArbreSoft, 1.f, true);
	for (int32 V = 0; V < ArcArbre::NumVoies; ++V)
	{
		const ArcArbre::FVoie& Way = ArcArbre::Voie(V);
		const float Vx = TreeX + V * (TreeW + TreeGap), Cx = Vx + TreeW * 0.5f;
		const int32 Have = Tree.Have(V, Own);
		const bool bShutAll = !Tree.Open(V, 0) && Tree.Done[V] == 0;
		Piece(TEXT("choix"), X(Vx), Y(112), TreeW * U, 900.f * U, bShutAll ? FLinearColor(0.55f, 0.55f, 0.55f) : FLinearColor::White);
		Piece(TEXT("onglet"), X(Vx + 14), Y(126), (TreeW - 28.f) * U, 46.f * U, VoieColor(V, bShutAll ? 0.18f : 0.55f));
		Say(UTF8_TO_TCHAR(Way.Name), X(Cx), Y(149), 27.f * U, bShutAll ? ArbreGrey : FLinearColor::White, 0.5f, true, (TreeW - 40.f) * U);
		// la corde, dorée jusqu'où il est rendu
		DrawRect(ArbreRope, X(Cx) - 4 * U, Y(RowY(5)), 8.f * U, 5.f * TreeRow * U);
		if (Have > 1) DrawRect(ArbreGold, X(Cx) - 4 * U, Y(RowY(Have - 1)), 8.f * U, (RowY(0) - RowY(Have - 1)) * U);
		for (int32 T = 0; T < ArcArbre::Tiles; ++T)
		{
			const int32 Step = ArcArbre::StepOf(T), Fork = ArcArbre::ForkOf(T);
			FArcTileLook Look;
			Look.bHave = Step < Have && (Step != ArcArbre::Half || Tree.Fork[V] == Fork);
			Look.bNext = Tree.CanTake(V, Step, Own);
			Look.bShut = !Look.bHave && (!Tree.Open(V, Step) || (Step == ArcArbre::Half && Step < Have));
			Look.Over = TreeSeen == V * ArcArbre::Tiles + T && Coming.IsNone() ? (bFading ? 0.5f : 1.f) : 0.f;
			const FTold Told = TellTile(V, T, Class);
			DrawTreeTile(V, T, Look, Told.Icon);
			if (Step == ArcArbre::Half && Fork == 1) continue;
			const FString Label = Step == ArcArbre::Half ? (Step < Have ? TellTile(V, ArcArbre::TileOf(Step, Tree.Fork[V]), Class).Name : FString(TEXT("L'un ou l'autre"))) : Told.Name;
			Say(Label, X(Cx), Y(RowY(Step) + (Step == ArcArbre::Steps - 1 ? 72.f : 58.f)), 18.f * U, Look.bShut ? ArbreGrey : Step < Have || Look.bNext ? ArbreBone : ArbreSoft, 0.5f, true, (TreeW - 16.f) * U);
		}
	}

	// ----- À droite : la légende, et la fiche -----
	const struct { const TCHAR* Shape; const TCHAR* Word; float Dx; } Legend[] = { { TEXT("losange"), TEXT("Sort"), 0.f }, { TEXT("hexa_fond"), TEXT("Passif"), 150.f }, { TEXT("bille"), TEXT("Au choix"), 318.f }, { TEXT("pentagone"), TEXT("Grand pouvoir"), 510.f } };
	for (const auto& L : Legend)
	{
		Piece(L.Shape, X(1030 + L.Dx), Y(72), 34.f * U, 34.f * U, ArbreGrey);
		Say(L.Word, X(1076 + L.Dx), Y(90), 23.f * U, ArbreSoft);
	}
	Piece(TEXT("choix"), X(1004), Y(142), 884.f * U, 870.f * U);

	const FString Act = bPad ? ArcPad::Key(PC, TEXT("A")) : FString(TEXT("Clic")), Back = bPad ? ArcPad::Key(PC, TEXT("B")) : FString(TEXT("Échap"));
	const auto Leave = [&](float Kx, const TCHAR* Word)
	{
		Key(Back, X(Kx), Y(956));
		Say(Word, X(Kx + (Back.Len() > 2 ? 52.f : 36.f)), Y(956), 25.f * U, ArbreBone);
		if (Mx > X(Kx - 40) && Mx < X(Kx + 170) && FMath::Abs(My - Y(956)) < 30.f * U) HoverCard = ArcArbre::Leave;
	};

	if (!Coming.IsNone())
	{
		// ----- Sa main est pleine : quel sort laisse sa place ? -----
		const FArcAbility* New = ArcData::FindSpell(Class, Coming);
		Say(TEXT("Tu as déjà trois sorts en main"), X(1446), Y(196), 38.f * U, ArbreBone, 0.5f, true, 820.f * U);
		if (New)
		{
			FLinearColor Plate = New->Color * 0.35f;
			Plate.A = 1.f;
			Piece(TEXT("losange"), X(1446 - 78), Y(236), 156.f * U, 156.f * U, Plate);
			Icon(UArcForge::IconOf(Coming), X(1446), Y(314), 112.f * U, New->Color);
			Say(New->Name, X(1446), Y(424), 34.f * U, ArbreGold, 0.5f, true, 800.f * U);
		}
		Say(TEXT("Il prend la place duquel ? L'autre reste en réserve, tu pourras le reprendre."), X(1446), Y(470), 22.f * U, ArbreSoft, 0.5f, false, 820.f * U);
		const TArray<FName>& Hand = Me->GetSpells();
		int32 Pick = bPad ? FMath::Clamp(PC->GetPadCard(), 0, FMath::Max(0, Hand.Num() - 1)) : INDEX_NONE;
		const float Bw = 264.f;
		for (int32 i = 0; i < Hand.Num(); ++i)
		{
			const float Bx = 1446.f - Hand.Num() * Bw * 0.5f + i * Bw + 6.f;
			if (Mx > X(Bx) && Mx < X(Bx + Bw - 12.f) && My > Y(520) && My < Y(890)) Pick = i;
			if (ForcedCard == i) Pick = i;
		}
		for (int32 i = 0; i < Hand.Num(); ++i)
		{
			const float Bx = 1446.f - Hand.Num() * Bw * 0.5f + i * Bw + 6.f, W = Bw - 12.f, Cx = Bx + W * 0.5f;
			const float B = Pick == i ? 9.f : 3.f;
			Piece(TEXT("choix_bord"), X(Bx - B), Y(520 - B), (W + 2 * B) * U, (370.f + 2 * B) * U, Pick == i ? ArbreGold : ArbreGrey);
			Piece(TEXT("choix"), X(Bx), Y(520), W * U, 370.f * U);
			const FArcAbility* A = ArcData::FindSpell(Class, Hand[i]);
			if (!A) continue;
			Icon(UArcForge::IconOf(Hand[i]), X(Cx), Y(610), 116.f * U, A->Color);
			Say(A->Name, X(Cx), Y(696), 25.f * U, ArbreBone, 0.5f, true, (W - 24.f) * U);
			Paragraph(A->Desc, X(Cx), Y(736), (W - 32.f) * U, 19.f * U, ArbreSoft, 4, 0.5f);
			Key(bPad ? (Pick == i ? Act : FString()) : FString::FromInt(i + 1), X(Cx), Y(890));
		}
		if (HoverCard != ArcArbre::Leave) HoverCard = Pick;
		Leave(1070.f, TEXT("Plus tard"));
		if (HoverCard == ArcArbre::Leave && bPad) HoverCard = Pick;
		return;
	}

	FString Tag, Note, Verb;
	FTold Told;
	FName Id;
	FLinearColor Col = ArbreGold;
	bool bBig = false;
	if (TreeSeen >= ArcArbre::NumNodes)
	{
		if (!Bench.IsValidIndex(TreeSeen - ArcArbre::NumNodes)) TreeSeen = 0;
		else
		{
			Id = Bench[TreeSeen - ArcArbre::NumNodes];
			if (const FArcAbility* A = ArcData::FindSpell(Class, Id)) { Told = { A->Name, A->Desc, UArcForge::IconOf(Id) }; Col = A->Color; }
			Tag = TEXT("En réserve");
			Note = TEXT("Tu le connais déjà. Remets-le en main quand tu veux.");
			Verb = TEXT("Remettre en main");
		}
	}
	if (TreeSeen < ArcArbre::NumNodes)
	{
		const int32 V = TreeSeen / ArcArbre::Tiles, T = TreeSeen % ArcArbre::Tiles, Step = ArcArbre::StepOf(T), Have = Tree.Have(V, Own);
		const ArcArbre::FVoie& Way = ArcArbre::Voie(V);
		const ArcArbre::EKind K = Way.Node[T].Kind;
		Told = TellTile(V, T, Class);
		Id = FName(UTF8_TO_TCHAR(Way.Node[T].Id));
		Col = VoieColor(V);
		bBig = K == ArcArbre::Pouvoir;
		Tag = K == ArcArbre::Sort ? TEXT("Sort") : K == ArcArbre::Passif ? TEXT("Passif, toujours actif") : K == ArcArbre::Choix ? TEXT("L'un ou l'autre") : TEXT("Grand pouvoir");
		const bool bMine = Step < Have && (Step != ArcArbre::Half || Tree.Fork[V] == ArcArbre::ForkOf(T));
		if (bMine)
		{
			const bool bSpare = K == ArcArbre::Sort && Bench.Contains(Id);
			Note = bSpare ? TEXT("Tu le connais, mais il n'est pas dans ta main.") : TEXT("C'est à toi.");
			if (bSpare) Verb = TEXT("Remettre en main");
		}
		else if (Step < Have) Note = TEXT("Tu as pris l'autre.");
		else if (!Tree.Open(V, Step)) Note = Tree.Done[V] == 0 ? FString(TEXT("Deux voies, pas plus : tu as déjà choisi les tiennes.")) : FString::Printf(TEXT("Tu vas au bout d'une seule voie : %s."), UTF8_TO_TCHAR(ArcArbre::Voie(Tree.Main()).Name));
		else if (Tree.CanTake(V, Step, Own))
		{
			Verb = TEXT("Prendre");
			if (Step == ArcArbre::Half && Tree.Main() < 0) Note = TEXT("Attention : à partir d'ici, c'est cette voie que tu finiras.");
		}
		else if (Step > Have) Note = TEXT("Prends d'abord ce qui est en dessous.");
		else Note = TEXT("Il te faut un point.");
		if (Note.IsEmpty())
		{
			static const TCHAR* Fuel[] = { TEXT("Se charge avec tes combos eau et foudre."), TEXT("Se charge avec tes combos huile et feu."), TEXT("Se charge avec tes coups de près."), TEXT("Se charge quand tes serviteurs frappent.") };
			if (bBig) Note = Fuel[V];
		}
		// le cadeau de la moitié se lit sur la case du deuxième sort
		if (Step == ArcArbre::Half - 1) Told.Text += FString::Printf(TEXT(" Et pour explorer, %s : %s"), *FString(UTF8_TO_TCHAR(Way.Explore)).ToLower(), UTF8_TO_TCHAR(Way.ExploreText));
	}
	DrawFilm(Id, Told.Icon, X(FilmX), Y(FilmY), FilmW * U, FilmH * U, Col);
	const float Tw = TextWidth(Tag, 23.f * U) + 44.f * U;
	Say(Told.Name, X(FilmX + 4), Y(688), 50.f * U, ArbreBone, 0.f, true, FilmW * U - Tw - 24.f * U);
	Piece(TEXT("onglet"), X(FilmX + FilmW) - Tw, Y(666), Tw, 44.f * U, bBig ? FLinearColor(0.7f, 0.32f, 0.02f) : FLinearColor(Col.R * 0.5f, Col.G * 0.5f, Col.B * 0.5f));
	Say(Tag, X(FilmX + FilmW) - Tw * 0.5f, Y(688), 23.f * U, FLinearColor::White, 0.5f, true);
	Paragraph(Told.Text, X(FilmX + 4), Y(748), (FilmW - 8.f) * U, 27.f * U, ArbreBone, 3, 0.f);
	if (!Note.IsEmpty())
	{
		Piece(TEXT("bandeau"), X(FilmX), Y(862), FilmW * U, 50.f * U);
		Say(Note, X(FilmX + 24), Y(887), 24.f * U, ArbreGold, 0.f, false, (FilmW - 48.f) * U);
	}
	if (!Verb.IsEmpty())
	{
		Key(Act, X(FilmX + 34), Y(956));
		Say(Verb, X(FilmX + 34 + (Act.Len() > 2 ? 52.f : 36.f)), Y(956), 25.f * U, ArbreBone);
	}
	if (Bench.Num() > 0)
	{
		Say(TEXT("En réserve"), X(BenchX - 50), Y(BenchY), 21.f * U, ArbreSoft, 1.f, true);
		for (int32 k = 0; k < Bench.Num() && BenchX + k * BenchGap < 1880.f; ++k)
		{
			const FArcAbility* A = ArcData::FindSpell(Class, Bench[k]);
			const bool bOn = TreeSeen == ArcArbre::NumNodes + k;
			const float R = bOn ? 35.f : 30.f;
			Piece(TEXT("losange"), X(BenchX + k * BenchGap - R), Y(BenchY - R), 2 * R * U, 2 * R * U, bOn ? ArbreGold : ArbreRope * 2.f);
			Icon(UArcForge::IconOf(Bench[k]), X(BenchX + k * BenchGap), Y(BenchY), 44.f * U, A ? A->Color : ArbreGrey);
		}
	}
	HoverCard = Over;
	Leave(Verb.IsEmpty() ? FilmX + 34.f : FilmX + 420.f, TEXT("Fermer"));
	if (bPad) HoverCard = Over;
}

void AArcHUD::DrawPower(const AArcHero* Me, float Cx, float Cy, bool bPad)
{
	// le grand pouvoir : un pentagone qui se remplit par le bas, et brille quand il est prêt
	const UArcVoie* V = Me->GetVoie();
	const int32 Mine = V->PowerOf();
	if (Mine < 0) return;
	const ArcArbre::FNode& N = ArcArbre::Voie(Mine).Node[ArcArbre::Tiles - 1];
	const float Part = FMath::Clamp(V->GetCharge(), 0.f, 1.f), R = 70.f * U;
	const bool bFull = V->IsFull();
	if (bFull || V->IsOn())
	{
		const float B = R + (bFull ? 10.f + 3.f * FMath::Sin(float(GetWorld()->GetTimeSeconds()) * 5.f) : 7.f) * U;
		Piece(TEXT("pentagone"), Cx - B, Cy - B, 2 * B, 2 * B, FLinearColor(4.5f, 3.3f, 1.1f));
	}
	Piece(TEXT("pentagone"), Cx - R, Cy - R, 2 * R, 2 * R, VoieColor(Mine, 0.12f) + FLinearColor(0.02f, 0.018f, 0.03f, 0.f));
	Piece(TEXT("pentagone"), Cx - R, Cy - R, 2 * R, 2 * R, VoieColor(Mine, 0.6f), 1.f - Part * 0.86f - 0.07f, 1.f);
	Icon(FName(UTF8_TO_TCHAR(N.Icon)), Cx, Cy + 4.f * U, 96.f * U, VoieColor(Mine), bFull || V->IsOn() ? 1.f : 0.55f);
	if (bFull && !(bPad && UArcTelephone::TakesStick(this))) Key(bPad ? TEXT("R3") : TEXT("V"), Cx, Cy + 72.f * U);
}
