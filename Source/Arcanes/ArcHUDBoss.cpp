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
	// Pour un écran de 1080, depuis le bas : le nom juste au-dessus du mana et des panneaux du couch coop, la barre sur le nom.
	// Les places sont dans ArcAthCore.h : la caméra s'en sert aussi, pour garder les pieds des héros au-dessus.
	constexpr float NameY = ArcAth::BossNameY, BarY = ArcAth::BossBarY;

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

ETheme AArcHUD::SampleTheme() const
{
	return ThemeOfFloor(BossBarFloor); // ses images sont déjà chargées par DrawBossBar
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

void AArcHUD::DrawBossName(const FString& Name, const AArcCharacterBase* Boss, float Alpha)
{
	// plaque sombre : lisible sur l'eau électrifiée comme sur la lave
	const float Cx = Canvas->ClipX * 0.5f, Y = Canvas->ClipY - NameY * U, Px = 18.f * U;
	const FString State = Boss && !Boss->IsDead() ? BossStateLine(*Boss) : FString();
	const FString Line = State.IsEmpty() ? Name : Name + TEXT("  ·  ") + State;
	const float W = FMath::Min(Canvas->ClipX - 12.f * U, Line.Len() * Px * 0.56f + 48.f * U);
	Piece(TEXT("barre_boss"), Cx - W * 0.5f, Y - 13.f * U, W, 26.f * U, FLinearColor(1.f, 1.f, 1.f, Alpha));
	Say(Line, Cx, Y, Px, FLinearColor(1.f, 0.8f, 0.52f, Alpha), 0.5f, true, W - 20.f * U);

	// son équilibre : un filet sous la plaque, qui se remplit du milieu vers les bords (ArcChocCore)
	const float Shaken = Boss && !Boss->IsDead() ? Boss->GetShaken() : 0.f;
	if (Shaken <= 0.01f) return;
	const float Full = FMath::Min(W, 340.f * U), Part = Full * Shaken, Ly = Y + 14.f * U;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f * Alpha), Cx - Full * 0.5f - U, Ly - U, Full + 2.f * U, 5.f * U);
	DrawRect(Shaken > 0.75f ? FLinearColor(1.f, 0.95f, 0.75f, Alpha) : FLinearColor(0.95f, 0.65f, 0.2f, Alpha), Cx - Part * 0.5f, Ly, Part, 3.f * U);
}

void AArcHUD::PaintBossBar(ArcBossBar::FBar& Paint, bool& bMissing)
{
	bMissing = false;
	Paint.Draw();
	const float S = FMath::Min(U * ArcAth::BossArt, Canvas->ClipX / (2.f * ArcBossBar::HalfWidth)); // vue étroite : toute la barre rapetisse
	const float Cx = Canvas->ClipX * 0.5f, Cy = Canvas->ClipY - BarY * U;
	for (int32 i = 0; i < Paint.Num; ++i)
	{
		const ArcBossBar::FQuad& Q = Paint.Quads[i];
		UTexture2D* T = Tex(ImageNames()[Q.Image]);
		if (!T) { bMissing = true; return; }
		if (!T->GetResource()) continue;
		const float K = S * Shift.S;
		FCanvasTileItem It(FVector2D(Shift.X(Cx + Q.X * S), Shift.Y(Cy + Q.Y * S)), T->GetResource(), FVector2D(Q.W * K, Q.H * K), FVector2D(Q.U0, Q.V0), FVector2D(Q.U1, Q.V1), FLinearColor(Q.R, Q.G, Q.B, Q.A));
		It.BlendMode = SE_BLEND_Translucent;
		It.Rotation = FRotator(0.f, Q.Angle, 0.f);
		It.PivotPoint = FVector2D(Q.Px, Q.Py);
		Canvas->DrawItem(It);
	}
}

bool AArcHUD::DrawBossBar(const AArcGameState& G, float Dt)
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

	bool bMissing = false;
	PaintBossBar(BossBar, bMissing);
	if (bMissing) return false; // images pas encore importées : l'ancienne barre
	DrawBossName(BossBarName, Boss, BossBar.Alpha());
	return true;
}
