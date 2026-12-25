// Classement de fin de partie : une ligne par joueur, le meilleur en tête. Les points sont comptés dans ArcPlayerState.
// Positions pour un écran de 1080 de haut, puis réduites si la vue est trop étroite (écran coupé).
#include "ArcHUD.h"
#include "ArcArena.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMenu.h"
#include "ArcPlayerState.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

namespace
{
	const FLinearColor ScoreBone = FLinearColor::FromSRGBColor(FColor(0xF3, 0xE8, 0xCF));
	const FLinearColor ScoreSoft = FLinearColor::FromSRGBColor(FColor(0xE6, 0xDA, 0xC2));
	const FLinearColor ScoreGold = FLinearColor::FromSRGBColor(FColor(0xFF, 0xC9, 0x4A));
	constexpr float ScoreW = 980.f, ScoreTitleH = 64.f, ScoreHeadH = 34.f, ScoreRowH = 84.f;

	TArray<const AArcPlayerState*> ScoreRanking(const UWorld* W)
	{
		TArray<const AArcPlayerState*> Out;
		const AGameStateBase* G = W ? W->GetGameState() : nullptr;
		if (!G) return Out;
		for (const APlayerState* P : G->PlayerArray)
		{
			if (const AArcPlayerState* S = Cast<AArcPlayerState>(P)) Out.Add(S);
		}
		// à égalité, l'ordre d'arrivée des joueurs : les lignes ne sautent pas d'une image à l'autre
		Out.StableSort([](const AArcPlayerState& A, const AArcPlayerState& B) { return A.GetPoints() > B.GetPoints(); });
		return Out;
	}
}

float AArcHUD::ScoresHeight(float MaxW) const
{
	const float S = FMath::Min(U, MaxW / ScoreW);
	return (ScoreTitleH + ScoreHeadH + ScoreRowH * ScoreRanking(GetWorld()).Num()) * S;
}

void AArcHUD::DrawScores(float Cx, float Y, float MaxW)
{
	const TArray<const AArcPlayerState*> Rank = ScoreRanking(GetWorld());
	if (Rank.Num() == 0) return;
	const float S = FMath::Min(U, MaxW / ScoreW);
	const float W = ScoreW * S, X = Cx - W * 0.5f;
	const int32 Best = Rank[0]->GetPoints();
	const bool bTie = Rank.Num() > 1 && Rank[1]->GetPoints() == Best;

	const FString Title = Rank.Num() == 1 ? FString(TEXT("Ton score"))
		: bTie ? FString(TEXT("Égalité en tête !"))
		: FString::Printf(TEXT("Meilleur joueur : %s"), *Rank[0]->GetPlayerName());
	Say(Title, Cx, Y + ScoreTitleH * 0.5f * S, 44.f * S, ScoreGold, 0.5f, true, W);

	const float Cols[] = { 440.f, 570.f, 690.f, 790.f, 905.f };
	const TCHAR* Heads[] = { TEXT("Dégâts"), TEXT("Éliminations"), TEXT("Soins"), TEXT("Chutes"), TEXT("Score") };
	const float HeadY = Y + (ScoreTitleH + ScoreHeadH * 0.5f) * S;
	for (int32 i = 0; i < UE_ARRAY_COUNT(Cols); ++i) Say(Heads[i], X + Cols[i] * S, HeadY, 21.f * S, ScoreSoft, 0.5f, true, 118.f * S);

	int32 Place = 1;
	for (int32 i = 0; i < Rank.Num(); ++i)
	{
		const AArcPlayerState* P = Rank[i];
		if (i > 0 && P->GetPoints() < Rank[i - 1]->GetPoints()) Place = i + 1; // même score, même place
		const bool bFirst = Place == 1;
		const float Ry = Y + (ScoreTitleH + ScoreHeadH + i * ScoreRowH) * S, Cy = Ry + 38.f * S;
		Piece(TEXT("texte"), X, Ry, W, 76.f * S, bFirst ? FLinearColor(1.5f, 1.3f, 1.1f) : FLinearColor::White);

		const AArcHero* H = P->GetPawn<AArcHero>();
		const FLinearColor Color = H ? H->GetPlayerColor() : ScoreBone;
		Say(FString::FromInt(Place), X + 36.f * S, Cy, 40.f * S, bFirst ? ScoreGold : ScoreSoft, 0.5f, true);
		Piece(TEXT("bille"), X + 66.f * S, Cy - 30.f * S, 60.f * S, 60.f * S, Color);
		if (const FArcClassDef* Def = H ? H->GetClassDef() : nullptr)
		{
			const FString Base = TEXT("T_Portrait_") + Def->Id.ToString();
			UTexture2D* T = bFirst ? Tex(FName(*(Base + TEXT("_content")))) : nullptr;
			if (!T) T = Tex(FName(*Base));
			const float Size = 82.f * S;
			Tile(T, X + 96.f * S - Size * 0.5f, Cy - Size * 0.5f, Size, Size, FLinearColor::White);
		}
		Say(P->GetPlayerName(), X + 144.f * S, Cy, 32.f * S, Color, 0.f, true, 220.f * S);

		const int32 Values[] = { P->GetDamage(), P->GetKills(), P->GetHealing(), P->GetFalls() };
		for (int32 c = 0; c < UE_ARRAY_COUNT(Values); ++c) Say(FString::FromInt(Values[c]), X + Cols[c] * S, Cy, 28.f * S, ScoreBone, 0.5f, true, 100.f * S);
		Say(FString::FromInt(P->GetPoints()), X + Cols[4] * S, Cy, 40.f * S, bFirst ? ScoreGold : ScoreBone, 0.5f, true, 120.f * S);
	}
}

bool AArcHUD::ShouldShowScores() const
{
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (!G) return false;
	if (G->Phase == EArcPhase::Defeat) return UArcMenu::IsTestRun(); // sinon, il est sur l'écran « Tu as échoué »
	// tour vaincue : quelques secondes de gloire, puis on voit de nouveau le butin
	return G->Phase == EArcPhase::Descent && AArcArena::Theme(G->Floor).Kind == 4 && Arc::Now(this) < G->PhaseEnd;
}
