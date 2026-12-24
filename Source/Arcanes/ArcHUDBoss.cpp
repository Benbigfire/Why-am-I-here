// Barres de vie à l'image des boss. Images : Art/barres_boss (source/barres.py). Mouvements : ArcBossBarCore.cpp.
#include "ArcHUD.h"
#include "ArcArena.h"
#include "ArcBosses.h"
#include "ArcGameState.h"
#include "ArcMicacael.h"
#include "ArcForgeron.h"
#include "ArcPeintures.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

using ArcBossBar::ETheme;

namespace
{
	constexpr float BarY = 152.f; // centre de la barre, pour un écran de 1080 : sous la ligne de l'étage

	/** Le boss de cet étage, comme AArcGameMode::StartBoss. */
	ETheme ThemeOfFloor(int32 Floor)
	{
		switch (AArcArena::Theme(Floor).Kind)
		{
		case 0: return ETheme::Matriarche;
		case 1: return ETheme::Micacael;
		case 2: return ETheme::Forge;
		case 3: return ETheme::Conservateur;
		case 4: return ETheme::Vorgath;
		default: return ETheme::Aucun;
		}
	}

	const TArray<FName>& ImageNames()
	{
		static const TArray<FName> Names = []()
		{
			TArray<FName> Out;
			for (int32 i = 0; i < ArcBossBar::NumImages(); ++i) Out.Add(FName(ANSI_TO_TCHAR(ArcBossBar::ImageName(i))));
			return Out;
		}();
		return Names;
	}
}

void AArcHUD::LoadBossImages(ETheme Theme)
{
	// un seul boss en mémoire à la fois
	for (int32 i = 0; i < ImageNames().Num(); ++i)
	{
		if (ArcBossBar::ImageBelongsTo(i, Theme)) Tex(ImageNames()[i]);
		else Textures.Remove(ImageNames()[i]);
	}
}

bool AArcHUD::DrawBossBar(const AArcGameState& G, float Cx, float Room, float Dt)
{
	// chargées à l'arrivée sur l'étage, pas à l'apparition du boss : pas d'à-coup en plein combat
	if (BossBarFloor != G.Floor)
	{
		BossBarFloor = G.Floor;
		BossBar.Reset();
		LoadBossImages(ThemeOfFloor(G.Floor));
	}

	const AArcMonster* Boss = Cast<AArcMonster>(G.Boss.Get());
	if (Boss && !Boss->IsDead())
	{
		ArcBossBar::FInput In;
		In.Theme = ThemeOfFloor(G.Floor);
		In.Pct = Boss->GetHealthPct();
		bool bKnown = false;
		if (const AArcBossOctopus* O = Cast<AArcBossOctopus>(Boss)) { bKnown = In.Theme == ETheme::Matriarche; In.bExposed = O->IsSurfaced(); }
		else if (const AArcBossDragon* D = Cast<AArcBossDragon>(Boss)) { bKnown = In.Theme == ETheme::Vorgath; In.bExposed = D->GetDragonState() == EArcDragonState::Ground; }
		else if (const AArcBossMicacael* Mi = Cast<AArcBossMicacael>(Boss)) { bKnown = In.Theme == ETheme::Micacael; In.bFury = Mi->IsFurious(); }
		else if (Boss->IsA<AArcPeinture>()) bKnown = In.Theme == ETheme::Conservateur; // le cadre et la palette : une barre pour toutes ses toiles
		else if (const AArcBossForgeron* Fo = Cast<AArcBossForgeron>(Boss)) { bKnown = In.Theme == ETheme::Forge; In.bFury = Fo->IsOnFire(); }
		if (!bKnown) { BossBar.Reset(); return false; }
		BossBar.Update(In, Dt);
		BossBarName = G.BossName;
	}
	else if (BossBar.IsVisible())
	{
		// il vient de tomber, sauf si c'est la partie qui recommence
		if (G.Phase == EArcPhase::Defeat || G.Phase == EArcPhase::Intermission) BossBar.Reset();
		else if (!BossBar.IsDying()) BossBar.Die();
		else BossBar.UpdateDeath(Dt);
	}
	if (!BossBar.IsVisible()) return false;

	BossBar.Draw();
	const float S = U * FMath::Min(1.f, Room / (2.f * ArcBossBar::HalfWidth * U)); // écran coupé : toute la barre rapetisse
	const float Cy = 40.f * U + (BarY - 40.f) * S;
	for (int32 i = 0; i < BossBar.Num; ++i)
	{
		const ArcBossBar::FQuad& Q = BossBar.Quads[i];
		UTexture2D* T = Tex(ImageNames()[Q.Image]);
		if (!T) return false; // images pas encore importées : l'ancienne barre
		if (!T->GetResource()) continue;
		FCanvasTileItem It(FVector2D(Cx + Q.X * S, Cy + Q.Y * S), T->GetResource(), FVector2D(Q.W * S, Q.H * S), FVector2D(Q.U0, Q.V0), FVector2D(Q.U1, Q.V1), FLinearColor(Q.R, Q.G, Q.B, Q.A));
		It.BlendMode = SE_BLEND_Translucent;
		It.Rotation = FRotator(0.f, Q.Angle, 0.f);
		It.PivotPoint = FVector2D(Q.Px, Q.Py);
		Canvas->DrawItem(It);
	}

	// une annonce prend cette place pendant quelques secondes, et dit déjà le nom du boss
	if (AnnAge >= 4.f)
	{
		const float A = BossBar.Alpha();
		// plaque sombre : le nom reste lisible sur l'eau électrifiée comme sur la lave
		const float Px = 23.f * U, Ny = Cy + 36.f * S + 14.f * U;
		const float W = FMath::Min(Room - 12.f * U, BossBarName.Len() * Px * 0.56f + 56.f * U);
		Piece(TEXT("barre_boss"), Cx - W * 0.5f, Ny - 17.f * U, W, 34.f * U, FLinearColor(1.f, 1.f, 1.f, A));
		Say(BossBarName, Cx, Ny, Px, FLinearColor(1.f, 0.8f, 0.52f, A), 0.5f, true, W - 24.f * U);
		if (Boss && !Boss->IsDead()) Txt(BossStateLine(*Boss), Cx, Cy + 36.f * S + 34.f * U, FLinearColor(0.92f, 0.86f, 0.74f, A), 17.f, U, true);
	}
	return true;
}
