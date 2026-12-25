#include "ArcPeintures.h"
#include "ArcMonsterAnim.h"
#include "ArcModel.h"
#include "ArcStatusComponent.h"
#include "ArcRules.h"
#include "ArcArena.h"
#include "ArcGameState.h"
#include "ArcFx.h"
#include "ArcSound.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

/** Nommé : les fichiers sont compilés ensemble, des constantes anonymes gêneraient les autres. */
namespace Toile
{
	const FLinearColor Orange(0.95f, 0.38f, 0.08f);
	const FLinearColor Night(0.1f, 0.2f, 0.5f);
	const FLinearColor Tears(0.45f, 0.75f, 1.f);
	const FLinearColor Alert(1.f, 0.15f, 0.05f);

	constexpr float OutTime = 1.4f;        // le temps de sortir de la toile
	constexpr float Bigger = 1.3f;         // Benjamin, 24 décembre : attaques 30 % plus grosses (alerte, image et zone touchée)
	constexpr float Faster = 1.2f;         // puis, le soir : le cavalier et le Cri attaquent 20 % plus vite

	// ----- Le cavalier -----
	constexpr float AimTime = 1.15f / Faster;
	constexpr float ChargeSpeed = 1250.f;
	constexpr float ChargeMax = 1700.f;
	constexpr float ChargeWidth = 260.f * Bigger;
	constexpr float ChargeDamage = 28.f;
	constexpr float TiredTime = 2.4f / Faster;
	constexpr int32 ConesPerCharge = 2;
	constexpr float ConeRange = 440.f * Bigger;
	constexpr float ConeAngle = 100.f;
	constexpr float ConeSide = 65.f;       // le cône s'ouvre de ce côté du cheval, en degrés
	constexpr float ConeWarning = 0.85f / Faster;
	constexpr float FootAt = 0.5f;         // part de vie où le cheval s'écroule
	constexpr float FallTime = 2.f;
	constexpr float FootConeRange = 360.f * Bigger;
	constexpr float FootConeWarning = 0.95f / Faster;
	constexpr float DizzyChance = 0.25f;   // une fois sur quatre, il s'assomme
	constexpr float DizzyTime = 2.4f;
	constexpr float TearEvery = 75.f;      // une flaque tous les 75 cm de marche
	constexpr float TearRadius = 100.f;

	// ----- Le Cri -----
	constexpr float ScreamWarning = 0.95f / Faster;
	constexpr float ScreamRange = 620.f * Bigger;
	constexpr float ScreamAngle = 75.f;
	constexpr float ScreamEvery = 2.8f / Faster;
	constexpr float ScreamDamage = 18.f;
	// le grand cri : toute la salle est touchée, mais bien moins fort hors du cercle d'alerte
	constexpr float GreatEvery = 14.f;
	constexpr float GreatWarning = 1.8f;
	constexpr float GreatNear = 600.f;
	constexpr float GreatNearDamage = 24.f;
	constexpr float GreatFarDamage = 9.f;
	constexpr float GreatReach = 5000.f;   // plus grand que n'importe quelle salle
	constexpr float GreatShown = 1900.f;   // jusqu'où l'on voit partir les ondes

	// ----- La copie du peintre -----
	// Elle attaque 50 % plus vite : un coup de pinceau toutes les 0,93 s au lieu de 1,4. Les pauses raccourcissent
	// plus que les alertes, sinon personne n'aurait le temps d'esquiver.
	constexpr float CopyPause = 0.43f;
	constexpr float CopyPauseLow = 0.2f;   // sous la moitié de sa vie
	constexpr float BrushWarning = 0.5f;
	constexpr float BrushRange = 270.f * Bigger;
	constexpr float BrushAngle = 120.f;
	constexpr float BrushDamage = 18.f;
	constexpr float JawWarning = 0.8f;
	constexpr float JawRadius = 180.f * Bigger;     // deux fois la taille d'un joueur, d'un bord à l'autre, avant Bigger
	constexpr float JawRange = 1000.f;
	constexpr float JawDamage = 12.f;
	constexpr float JawEvery = 6.5f / 1.5f;
	constexpr float JetWarning = 1.f;      // compte la demi-seconde où les mâchoires ramènent la proie : il faut encore pouvoir sortir du cercle
	constexpr float JetRadius = 85.f * Bigger;
	constexpr float JetDamage = 14.f;
	constexpr float JetCruel = 30.f;       // la cible est seule et presque morte
	constexpr float JetAlone = 600.f;      // personne à moins de 6 m : elle est seule
	constexpr float JetLow = 0.4f;
	constexpr float ShieldTime = 5.f;
	constexpr float ShieldEvery = 15.f;
	// la vague de peinture : elle traverse la salle tout droit, on l'évite sur le côté
	constexpr float WaveEvery = 9.f;
	constexpr float WaveWarning = 0.9f;
	constexpr float WaveSpeed = 1100.f;
	constexpr float WaveMax = 1700.f;
	constexpr float WaveWidth = 420.f;
	constexpr float WaveDamage = 45.f;     // demandé tel quel : ni l'étage ni le réglage des boss ne le changent
	constexpr float WaveShare = 0.03f;     // plus 3 % de la vie maximale de celui qui la prend
	// elle se téléporte sur un héros quand elle perd trop de vie d'un coup
	constexpr float BlinkShare = 0.15f;
	constexpr float BlinkWindow = 12.f;
	constexpr float BlinkWarning = 0.7f;
	constexpr float BlinkRadius = 220.f;
	constexpr float BlinkDamage = 16.f;
}

// =================================================================================================
// Effets de peinture
// =================================================================================================

namespace ArcPeint
{
	constexpr float JetGravity = 900.f;

	/** Une pièce « segment » (longue vers +Z) couchée au sol dans cette direction. */
	FRotator Lying(const FVector& Dir) { return FRotationMatrix::MakeFromZX(Dir, FVector::UpVector).Rotator(); }

	const TArray<FLinearColor>& Palette()
	{
		static const TArray<FLinearColor> P = {
			FLinearColor(0.85f, 0.05f, 0.1f), FLinearColor(1.f, 0.55f, 0.03f), FLinearColor(0.05f, 0.3f, 0.9f),
			FLinearColor(0.1f, 0.6f, 0.2f), FLinearColor(0.55f, 0.1f, 0.7f), FLinearColor(0.95f, 0.9f, 0.8f) };
		return P;
	}

	AArcFx* Secteur(UWorld* W, const FVector& Loc, float Yaw, float Range, float AngleDeg, float Life, const FLinearColor& Color)
	{
		AArcFx* F = AArcFx::Spawn(W, Loc + FVector(0, 0, 4), Life);
		if (!F) return nullptr;
		F->MarkTelegraph();
		F->SetActorRotation(FRotator(0, Yaw, 0));
		const FLinearColor Dark(Color.R * 0.3f, Color.G * 0.15f, Color.B * 0.3f);
		const float Half = AngleDeg * 0.5f;
		auto At = [](float Deg, float R) { return FRotator(0, Deg, 0).Vector() * R; };
		auto Hold = [](FArcFxPart& P) { P.From = 0.9f; P.Grow = 0.08f; P.To = 1.f; P.GlowEnd = 2.5f; };
		// fond sombre : des bandes couchées en éventail, en retrait des bords
		const int32 Strips = FMath::Max(3, FMath::CeilToInt(AngleDeg / 14.f));
		const float Wide = 2.f * Range * FMath::Tan(FMath::DegreesToRadians(AngleDeg / Strips * 0.5f));
		for (int32 i = 0; i < Strips; ++i)
		{
			const float Deg = -Half + AngleDeg * (i + 0.5f) / Strips;
			FArcFxPart& P = F->Add(TEXT("segment"), At(Deg, Range * 0.3f), FVector(0.04f, Wide * 0.85f / 100.f, Range * 0.68f / 100.f), Dark, 0.3f, Life);
			P.Rot = Lying(At(Deg, 1.f)); P.From = 0.85f; P.Grow = 0.1f; P.To = 1.f;
		}
		// les deux bords
		for (int32 S = -1; S <= 1; S += 2)
		{
			FArcFxPart& P = F->Add(TEXT("segment"), FVector(0, 0, 3), FVector(0.12f, 0.12f, Range / 100.f), Color, 1.5f, Life);
			P.Rot = Lying(At(S * Half, 1.f)); Hold(P);
		}
		// l'arc du fond
		const int32 N = FMath::Clamp(FMath::CeilToInt(FMath::DegreesToRadians(AngleDeg) * Range / 90.f), 4, 16);
		for (int32 i = 0; i < N; ++i)
		{
			const FVector A = At(-Half + AngleDeg * i / N, Range), B = At(-Half + AngleDeg * (i + 1) / N, Range);
			FArcFxPart& P = F->Add(TEXT("segment"), A + FVector(0, 0, 3), FVector(0.12f, 0.12f, (B - A).Size() / 100.f), Color, 1.5f, Life);
			P.Rot = Lying((B - A).GetSafeNormal()); Hold(P);
		}
		// les chevrons partent du personnage et atteignent le bord au moment du coup
		for (int32 i = 0; i < 5; ++i)
		{
			const FVector D = At(-Half + AngleDeg * (i + 0.5f) / 5.f, 1.f);
			FArcFxPart& P = F->Add(TEXT("chevron"), D * Range * 0.12f + FVector(0, 0, 6), FVector(0.6f, 0.8f, 0.9f), Color, 1.5f, Life);
			P.Rot = D.Rotation(); P.Velocity = D * Range * 0.8f / Life; P.From = 0.4f; P.Grow = 0.4f; P.To = 1.f;
		}
		return F;
	}

	void Ondes(UWorld* W, const FVector& Loc, float Yaw, float Range, float AngleDeg, const FLinearColor& A, const FLinearColor& B)
	{
		constexpr float Run = 0.45f;
		AArcFx* F = AArcFx::Spawn(W, Loc, Run);
		if (!F) return;
		F->SetActorRotation(FRotator(0, Yaw, 0));
		const int32 N = FMath::Clamp(FMath::CeilToInt(AngleDeg / 11.f), 5, 24);
		const float Chord = 2.f * Range * FMath::Tan(FMath::DegreesToRadians(AngleDeg / N * 0.5f));
		for (int32 k = 0; k < 4; ++k)
		{
			for (int32 i = 0; i < N; ++i)
			{
				const float Deg = -AngleDeg * 0.5f + AngleDeg * (i + 0.5f) / N;
				const FVector D = FRotator(0, Deg, 0).Vector(), Side = FVector::CrossProduct(FVector::UpVector, D);
				// les traits ondulent comme le ciel du tableau
				const float Wave = 22.f * FMath::Sin(i * 1.4f + k * 1.9f);
				FArcFxPart& P = F->Add(TEXT("goutte"), D * 50.f + FVector(0, 0, Wave), FVector(0.3f, 0.2f, Chord * 1.15f / 100.f), k % 2 ? B : A, 0.5f, Run, k * 0.1f);
				P.Rot = FRotationMatrix::MakeFromZX(Side, FVector::UpVector).Rotator();
				P.Velocity = D * (Range - 60.f) / Run;
				P.From = 0.12f; P.Grow = 0.95f; P.To = 0.5f;
			}
		}
	}

	/** Une toile juste sous le peintre : le jet passe par-dessus la rambarde, puis revient vers le mur. Mid : le point où il tourne. */
	static bool Hooks(const FVector& A, const FVector& B, FVector& Mid)
	{
		const FVector Out = (A - B).GetSafeNormal2D();
		if (Out.IsNearlyZero() || FVector::Dist2D(A, B) > 350.f || A.Z - B.Z < 200.f) return false;
		Mid = B + Out * 430.f + FVector(0, 0, (A.Z - B.Z) * 0.6f);
		return true;
	}

	static FVector Bell(const FVector& A, const FVector& B, float Flight, float T)
	{
		return FMath::Lerp(A, B, T / Flight) + FVector(0, 0, 0.5f * JetGravity * T * (Flight - T));
	}

	FVector JetAt(const FVector& A, const FVector& B, float Flight, float T)
	{
		const float K = FMath::Clamp(T, 0.f, Flight), Half = Flight * 0.5f;
		FVector Mid;
		if (!Hooks(A, B, Mid)) return Bell(A, B, Flight, K);
		return K < Half ? Bell(A, Mid, Half, K) : Bell(Mid, B, Half, K - Half);
	}

	void Jet(UWorld* W, const FVector& A, const FVector& B, float Flight, float Size, const FLinearColor& Color)
	{
		AArcFx* F = AArcFx::Spawn(W, A, Flight + 0.5f);
		if (!F) return;
		F->MarkTelegraph();
		const FLinearColor Light = FMath::Lerp(Color, FLinearColor::White, 0.35f);
		constexpr int32 N = 20;
		auto Leg = [&](const FVector& From, const FVector& To, float Start, float Time)
		{
			const FVector V = (To - From) / Time + FVector(0, 0, 0.5f * JetGravity * Time);
			for (int32 i = 0; i < N; ++i)
			{
				// la tête est grosse, la traîne s'amincit
				const float Scale = Size * (i == 0 ? 1.5f : FMath::Lerp(1.f, 0.35f, float(i) / N));
				FArcFxPart& P = F->Add(i % 3 ? TEXT("boule") : TEXT("goutte"), From - A, FVector(Scale), i % 4 ? Color : Light, 0.35f, Time, Start + i * 0.018f);
				P.Velocity = V; P.Gravity = JetGravity;
				P.Rot = FRotator(i * 47.f, i * 83.f, 0); P.Spin = FRotator(160.f, 90.f, 0);
				P.From = Start > 0.f ? 0.9f : 0.6f; P.Grow = 0.2f; P.To = 0.9f;
			}
		};
		FVector Mid;
		if (Hooks(A, B, Mid))
		{
			Leg(A, Mid, 0.f, Flight * 0.5f);
			Leg(Mid, B, Flight * 0.5f, Flight * 0.5f);
		}
		else Leg(A, B, 0.f, Flight);
		const FVector Back = (A - B).GetSafeNormal();
		for (int32 i = 0; i < 9; ++i)
		{
			const FVector D = (FMath::VRand() + Back * 0.6f).GetSafeNormal();
			FArcFxPart& P = F->Add(TEXT("goutte"), B - A, FVector(Size * FMath::FRandRange(0.35f, 0.8f)), i % 3 ? Color : Light, 0.3f, 0.45f, Flight);
			P.Velocity = D * 420.f * FMath::Max(0.5f, Size); P.Gravity = 1300.f; P.Grow = 0.15f; P.To = 0.2f;
			P.Rot = FRotationMatrix::MakeFromZ(D).Rotator();
		}
	}

	void Couleurs(UWorld* W, const FVector& Loc, float Radius)
	{
		AArcFx* F = AArcFx::Spawn(W, Loc, 1.6f);
		if (!F) return;
		const TArray<FLinearColor>& C = Palette();
		const float S = Radius / 100.f;
		for (int32 i = 0; i < 26; ++i)
		{
			const FVector D = FRotator(FMath::FRandRange(15.f, 80.f), i * 137.5f, 0).Vector();
			FArcFxPart& P = F->Add(i % 3 ? TEXT("goutte") : TEXT("boule"), D * Radius * 0.3f, FVector(S * FMath::FRandRange(0.16f, 0.34f)), C[i % C.Num()], 0.3f, FMath::FRandRange(0.7f, 1.1f));
			P.Velocity = D * Radius * FMath::FRandRange(2.5f, 5.f); P.Gravity = 1300.f; P.Drag = 1.2f;
			P.Rot = FRotationMatrix::MakeFromZ(D).Rotator(); P.Grow = 0.12f; P.To = 0.25f;
		}
		// des taches qui restent un instant par terre
		for (int32 i = 0; i < 7; ++i)
		{
			const FVector D = FRotator(0, i * 51.f + FMath::FRandRange(-15.f, 15.f), 0).Vector();
			const float T = S * FMath::FRandRange(0.35f, 0.7f);
			FArcFxPart& P = F->Add(TEXT("mare"), D * Radius * FMath::FRandRange(0.4f, 1.1f) - FVector(0, 0, Loc.Z - ArcRules::FloorZ(W, Loc) - 3.f - i), FVector(T, T, 0.5f), C[(i * 5 + 1) % C.Num()], 0.15f, 1.4f, 0.15f);
			P.Grow = 0.15f; P.To = 0.f;
		}
	}

	void Vague(UWorld* W, const FVector& Loc, float Yaw, float Length, float Width, float Speed, const FLinearColor& Color)
	{
		const float Run = Length / Speed;
		AArcFx* F = AArcFx::Spawn(W, Loc, Run + 1.1f);
		if (!F) return;
		F->SetActorRotation(FRotator(0, Yaw, 0));
		const FLinearColor Light = FMath::Lerp(Color, FLinearColor::White, 0.45f), Deep(Color.R * 0.6f, Color.G * 0.6f, Color.B * 0.6f);
		auto Roll = [&](const TCHAR* Piece, const FVector& Size, const FVector& At, const FLinearColor& C) -> FArcFxPart&
		{
			FArcFxPart& P = F->Add(Piece, At, Size, C, 0.3f, Run);
			P.Velocity = FVector(Speed, 0, 0); P.From = 0.35f; P.Grow = 0.2f; P.To = 0.9f;
			return P;
		};
		// un gros boudin de pâte : des bosses qui se fondent l'une dans l'autre, plus basses sur les bords
		constexpr int32 N = 6;
		for (int32 i = 0; i < N; ++i)
		{
			const float U = float(i) / (N - 1), Y = (Width - 110.f) * (U - 0.5f);
			const float Edge = 1.f - 0.3f * FMath::Square(2.f * U - 1.f), Bump = Edge * (1.f + 0.1f * FMath::Sin(i * 2.3f)), Sway = FMath::Sin(i * 1.9f);
			Roll(TEXT("boule"), FVector(2.6f, 1.5f, Edge), FVector(-105.f, Y, 18.f), Deep);                                     // le dos en pente
			Roll(TEXT("boule"), FVector(1.25f, 1.35f, 1.75f * Bump), FVector(-25.f + 10.f * Sway, Y, 62.f * Edge), Color);      // le rouleau
			Roll(TEXT("boule"), FVector(1.f, 1.2f, 0.5f), FVector(28.f + 8.f * Sway, Y, 128.f * Bump), Color);                  // la crête qui déborde
			Roll(TEXT("boule"), FVector(0.62f, 0.85f, 0.26f), FVector(52.f + 8.f * Sway, Y + 12.f * FMath::Sin(i * 3.1f), 136.f * Bump), Light);
			FArcFxPart& Drop = Roll(TEXT("goutte"), FVector(0.3f, 0.3f, 0.42f), FVector(78.f + 16.f * FMath::Sin(i * 2.6f), (Width - 60.f) * ((i + 0.5f) / N - 0.5f), 92.f + 26.f * Sway), i % 2 ? Color : Light);
			Drop.Grow = 0.3f; Drop.To = 0.5f;
		}
		// toutes les couleurs de la palette restent au sol derrière elle
		const TArray<FLinearColor>& Colors = Palette();
		const int32 Stains = FMath::Clamp(FMath::CeilToInt(Length / 150.f), 3, 12);
		for (int32 i = 0; i < Stains; ++i)
		{
			const float K = (i + 0.5f) / Stains, T = Width / 200.f * FMath::FRandRange(0.75f, 1.f);
			FArcFxPart& P = F->Add(TEXT("mare"), FVector(Length * K, Width * FMath::FRandRange(-0.2f, 0.2f), 3.f + i * 0.5f), FVector(T, T, 0.5f), i % 2 ? Color : Colors[(i / 2) % Colors.Num()], 0.15f, 0.9f, Run * K + 0.16f);
			P.Grow = 0.15f; P.To = 0.f;
		}
	}

	void Machoires(UWorld* W, const FVector& Loc, float Radius, float Delay, const FLinearColor& Color)
	{
		AArcFx* F = AArcFx::Spawn(W, Loc, Delay + 0.5f);
		if (!F) return;
		F->MarkTelegraph();
		// deux rangées de dents se dressent au bord pendant l'alerte, puis se referment sur le centre
		const float S = Radius / 180.f;
		constexpr int32 N = 7;
		for (int32 Row = -1; Row <= 1; Row += 2)
		{
			for (int32 i = 0; i < N; ++i)
			{
				const float Deg = Row * 90.f + (i - (N - 1) * 0.5f) * 21.f;
				const FVector D = FRotator(0, Deg, 0).Vector();
				const float Big = i == N / 2 ? 1.f : i % 2 ? 0.8f : 0.62f;
				const FVector Edge = D * Radius * 0.95f;
				const FVector Lean = (FVector::UpVector * 1.6f + D * 0.5f).GetSafeNormal();
				FArcFxPart& Up = F->Add(TEXT("eclat"), Edge, FVector(1.15f * S * Big, 1.15f * S * Big, 1.15f * S * Big), FLinearColor(0.95f, 0.9f, 0.78f), 0.15f, Delay);
				Up.Rot = FRotationMatrix::MakeFromZ(Lean).Rotator(); Up.From = 0.05f; Up.Grow = 0.75f; Up.To = 1.f;
				FArcFxPart& Shut = F->Add(TEXT("eclat"), Edge, FVector(1.15f * S * Big, 1.15f * S * Big, 1.25f * S * Big), FLinearColor(0.95f, 0.9f, 0.78f), 0.15f, 0.45f, Delay);
				Shut.Rot = FRotationMatrix::MakeFromZ((FVector::UpVector * 0.9f - D).GetSafeNormal()).Rotator();
				Shut.Velocity = -D * Radius * 4.2f; Shut.Drag = 7.f; Shut.From = 1.f; Shut.Grow = 0.2f; Shut.To = 0.05f;
				FArcFxPart& Gum = F->Add(TEXT("boule"), Edge, FVector(0.42f * S, 0.42f * S, 0.3f * S), Color, 0.2f, Delay + 0.2f);
				Gum.From = 0.1f; Gum.Grow = 0.4f; Gum.To = 0.6f;
			}
		}
	}
}

// =================================================================================================
// Ce que toutes les peintures ont en commun
// =================================================================================================

void AArcPeinture::MulticastSecteur_Implementation(FVector Loc, float Yaw, float Range, float AngleDeg, float Seconds)
{
	ArcPeint::Secteur(GetWorld(), Loc, Yaw, Range, AngleDeg, Seconds, Toile::Alert);
}

void AArcPeinture::MulticastOndes_Implementation(FVector Loc, float Yaw, float Range, float AngleDeg, FLinearColor A, FLinearColor B)
{
	ArcPeint::Ondes(GetWorld(), Loc, Yaw, Range, AngleDeg, A, B);
}

void AArcPeinture::MulticastJet_Implementation(FVector A, FVector B, float Flight, float Size, FLinearColor Color)
{
	ArcPeint::Jet(GetWorld(), A, B, Flight, Size, Color);
}

void AArcPeinture::MulticastCouleurs_Implementation(FVector Loc, float Radius)
{
	ArcPeint::Couleurs(GetWorld(), Loc, Radius);
	ArcSound::Cue(this, TEXT("peinture_splash"), Loc);
}

void AArcPeinture::MulticastMachoires_Implementation(FVector Loc, float Radius, float Delay, FLinearColor Color)
{
	ArcPeint::Machoires(GetWorld(), Loc, Radius, Delay, Color);
}

void AArcPeinture::MulticastVague_Implementation(FVector Loc, float Yaw, float Length, float Width, float Speed, FLinearColor Color)
{
	ArcPeint::Vague(GetWorld(), Loc, Yaw, Length, Width, Speed, Color);
}

void AArcPeinture::StepOut(const FVector& Dir)
{
	Home = GetActorLocation();
	OutDir = Dir.GetSafeNormal2D();
	OutLeft = Toile::OutTime;
	bControlImmune = true;
	SetActorRotation(FRotator(0, OutDir.Rotation().Yaw, 0));
}

void AArcPeinture::ThinkAI(float Dt)
{
	if (OutLeft > 0.f)
	{
		OutLeft -= Dt;
		AddMovementInput(OutDir, 0.7f);
		if (OutLeft <= 0.f) bControlImmune = false;
		return;
	}
	Fight(Dt);
}

void AArcPeinture::OnDied(AArcCharacterBase* Killer)
{
	Super::OnDied(Killer);
	MulticastCouleurs(GetActorLocation(), 150.f + Def(Kind).Radius);
}

void AArcPeinture::Say(const FString& Words, const FLinearColor& Color) const
{
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastText(GetActorLocation() + FVector(0, 0, GetVisualHeight()), Words, Color, true);
}

FVector AArcPeinture::Feet() const
{
	return ArcRules::GroundPoint(GetWorld(), GetActorLocation());
}

TArray<AArcCharacterBase*> AArcPeinture::LivingHeroes() const
{
	TArray<AArcCharacterBase*> Out;
	for (TActorIterator<AArcCharacterBase> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && It->GetTeam() == EArcTeam::Heroes && !It->IsServant()) Out.Add(*It);
	}
	return Out;
}

AArcCharacterBase* AArcPeinture::Prey(float Dt, float ChangeChance)
{
	if (!Target.IsValid() || Target->IsDead() || FMath::FRand() < Dt * ChangeChance) Target = FindTarget();
	return Target.Get();
}

TArray<AArcCharacterBase*> AArcPeinture::HitSector(float Yaw, float Range, float AngleDeg, const FArcHit& Hit)
{
	TArray<AArcCharacterBase*> Out;
	const FVector Here = GetActorLocation(), Dir = FRotator(0, Yaw, 0).Vector();
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), Here, Range))
	{
		if (!IsEnemyOf(C)) continue;
		const FVector To = (C->GetActorLocation() - Here) * FVector(1, 1, 0);
		// un corps qui dépasse dans la zone est touché, comme on le voit à l'écran
		const float Slack = FMath::RadiansToDegrees(FMath::Atan2(C->GetSimpleCollisionRadius() * 0.5f, FMath::Max(40.f, float(To.Size()))));
		const float Off = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(float(FVector::DotProduct(To.GetSafeNormal(), Dir)), -1.f, 1.f)));
		if (!To.IsNearlyZero(30.f) && Off > AngleDeg * 0.5f + Slack) continue;
		FArcHit H = Hit;
		H.From = Here;
		C->ReceiveHit(H, this);
		Out.Add(C);
	}
	return Out;
}

void AArcPeinture::Approach(const FVector& Goal, float Dt, float Strength)
{
	const FVector Here = GetActorLocation();
	const float Radius = GetSimpleCollisionRadius();
	PathCd -= Dt;
	if (PathCd <= 0.f || FVector::Dist2D(PathAim, Here) < 40.f)
	{
		PathAim = AArcArena::Steer(Here, Goal, Radius);
		PathCd = 0.12f;
	}
	// Coincé loin de son but, ou hors de la map : il revient au point libre voisin.
	StillTime += Dt;
	if (FVector::Dist2D(StillFrom, Here) > 50.f) { StillFrom = Here; StillTime = 0.f; }
	if ((StillTime > 5.f && FVector::Dist2D(Here, Goal) > 450.f) || !AArcArena::IsInside(Here))
	{
		StillTime = 0.f;
		const FVector Out = AArcArena::Safe(FMath::Lerp(Here, PathAim, 0.3f), Radius + 15.f);
		SetActorLocation(FVector(Out.X, Out.Y, AArcArena::FloorHeight(Out) + GetSimpleCollisionHalfHeight() + 5.f), false, nullptr, ETeleportType::TeleportPhysics);
	}
	AddMovementInput((PathAim - Here).GetSafeNormal2D(), Strength);
}

// =================================================================================================
// Le cavalier
// =================================================================================================

AArcCavalier::AArcCavalier()
{
	Kind = EArcMonsterKind::Cavalier;
}

void AArcCavalier::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcCavalier, bOnFoot);
	DOREPLIFETIME(AArcCavalier, Current);
}

float AArcCavalier::GetBodySize() const { return bOnFoot ? 0.7f : 1.f; }

void AArcCavalier::BuildBody()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	Tints.Reset(); // à la chute, l'ancien corps s'en va avec ses matières
	if (BuildModel(bOnFoot ? TEXT("chevalier") : TEXT("cavalier"))) return;

	// Modèle pas encore importé : formes simples.
	const FLinearColor Horse(0.16f, 0.1f, 0.08f), Steel(0.55f, 0.58f, 0.65f);
	const float Up = bOnFoot ? -90.f : 0.f;
	if (!bOnFoot)
	{
		Part(TEXT("Sphere"), FVector(0, 0, 130), FVector(2.3f, 1.05f, 1.1f), FRotator::ZeroRotator, Horse);
		Part(TEXT("Sphere"), FVector(150, 0, 215), FVector(0.85f, 0.45f, 0.5f), FRotator(-20, 0, 0), Horse);
		for (int32 i = 0; i < 4; ++i) Part(TEXT("Cylinder"), FVector(i < 2 ? 75 : -75, i % 2 ? 32 : -32, 45), FVector(0.22f, 0.22f, 0.9f), FRotator::ZeroRotator, Horse);
	}
	Part(TEXT("Cylinder"), FVector(0, 0, 210 + Up), FVector(0.65f, 0.65f, 0.8f), FRotator::ZeroRotator, Steel);
	Part(TEXT("Sphere"), FVector(5, 0, 280 + Up), FVector(0.7f), FRotator::ZeroRotator, Steel);
	Part(TEXT("Cone"), FVector(150, 55, 190 + Up), FVector(0.25f, 0.25f, 3.f), FRotator(-90, 0, 0), FLinearColor(0.75f, 0.2f, 0.12f));
}

void AArcCavalier::OnRep_OnFoot()
{
	if (!bOnFoot || !HasActorBegunPlay()) return;
	const FArcMonsterDef& D = Def(Kind);
	const float Before = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	GetCapsuleComponent()->SetCapsuleSize(D.Radius * GetBodySize(), D.HalfHeight * GetBodySize());
	if (HasAuthority()) SetActorLocation(GetActorLocation() - FVector(0, 0, Before - D.HalfHeight * GetBodySize()), false, nullptr, ETeleportType::TeleportPhysics);
	BuildBody();
}

FString AArcCavalier::GetStateLine() const
{
	switch (Current)
	{
	case EArcCavMove::Vise: case EArcCavMove::Charge: return TEXT("Il charge : écartez-vous !");
	case EArcCavMove::Fatigue: return TEXT("Le cheval souffle : frappez !");
	case EArcCavMove::Chute: return TEXT("Son cheval...");
	case EArcCavMove::Etourdi: return TEXT("Il s'est assommé : frappez !");
	default: return bOnFoot ? TEXT("Inconsolable") : TEXT("Le cavalier et son étalon");
	}
}

float AArcCavalier::IncomingDamageMul(const FArcHit& Hit) const
{
	if (Current == EArcCavMove::Chute) return 0.f;
	return Super::IncomingDamageMul(Hit) * (Current == EArcCavMove::Fatigue || Current == EArcCavMove::Etourdi ? 1.25f : 1.f);
}

void AArcCavalier::StartMove(EArcCavMove M, float Seconds)
{
	Current = M;
	MoveLeft = Seconds;
	SpeedMul = M == EArcCavMove::Charge ? Toile::ChargeSpeed / BaseSpeed : bOnFoot ? 0.42f : 1.f;
	if (M == EArcCavMove::Marche) Pause = (bOnFoot ? 0.9f : 0.6f) / Toile::Faster;
}

void AArcCavalier::Fight(float Dt)
{
	bControlImmune = Current != EArcCavMove::Marche && Current != EArcCavMove::Etourdi && Current != EArcCavMove::Fatigue;
	MoveLeft -= Dt;
	Pause -= Dt;
	if (Current == EArcCavMove::Chute)
	{
		if (MoveLeft <= 0.f) FinishFall();
		return;
	}
	if (!bOnFoot && GetHealthPct() <= Toile::FootAt)
	{
		GetStatus()->Clear();
		DropWarning(); // la chute coupe son coup de lance
		StartMove(EArcCavMove::Chute, Toile::FallTime);
		Anim->ServerPlay(EArcMonsterAct::CavChute, Toile::FallTime);
		return;
	}
	if (bOnFoot) Weep();
	if (!CanAct())
	{
		if (Current == EArcCavMove::Cone) StartMove(EArcCavMove::Marche);
		return;
	}

	AArcCharacterBase* P = Prey(Dt, Current == EArcCavMove::Marche ? 0.3f : 0.f);
	if (!P)
	{
		if (Current != EArcCavMove::Marche) StartMove(EArcCavMove::Marche);
		return;
	}
	const FVector At = P->GetActorLocation();
	const float Dist = FVector::Dist2D(At, GetActorLocation());

	switch (Current)
	{
	case EArcCavMove::Marche:
	{
		Face(At, Dt, bOnFoot ? 4.f : 3.5f);
		const float Reach = bOnFoot ? Toile::FootConeRange : Toile::ConeRange;
		if (Dist > Reach * 0.6f) Approach(At, Dt, 1.f);
		if (Pause > 0.f) break;
		if (bOnFoot) { if (Dist < Reach * 0.85f) StartCone(); }
		else if (ConesLeft <= 0) StartAim(P);
		else if (Dist < Reach * 0.85f) StartCone();
		else if (Pause < -4.f) ConesLeft = 0; // personne ne vient au contact : il recharge
		break;
	}

	case EArcCavMove::Vise:
		if (MoveLeft <= 0.f)
		{
			Trampled.Reset();
			StartMove(EArcCavMove::Charge, Toile::ChargeMax / Toile::ChargeSpeed);
		}
		break;

	case EArcCavMove::Charge:
		Gallop(Dt);
		break;

	case EArcCavMove::Cone:
		if (MoveLeft <= 0.f) LandCone();
		break;

	case EArcCavMove::Fatigue:
	case EArcCavMove::Etourdi:
		if (MoveLeft <= 0.f) StartMove(EArcCavMove::Marche);
		break;

	default:
		break;
	}
}

void AArcCavalier::StartAim(AArcCharacterBase* P)
{
	const FVector Here = GetActorLocation();
	ChargeDir = (P->GetActorLocation() - Here).GetSafeNormal2D();
	if (ChargeDir.IsNearlyZero()) ChargeDir = GetActorForwardVector();
	SetActorRotation(FRotator(0, ChargeDir.Rotation().Yaw, 0));
	// la ligne d'alerte s'arrête au mur, comme lui
	float Len = 300.f;
	while (Len < Toile::ChargeMax && AArcArena::IsInside(Here + ChargeDir * (Len + Def(Kind).Radius + 60.f))) Len += 60.f;
	StartMove(EArcCavMove::Vise, Toile::AimTime);
	Anim->ServerPlay(EArcMonsterAct::CavCharge, Toile::AimTime);
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastTelegraphLine(Feet(), ArcRules::GroundPoint(GetWorld(), Here + ChargeDir * Len), Toile::ChargeWidth, Toile::AimTime);
}

void AArcCavalier::Gallop(float Dt)
{
	const FVector Here = GetActorLocation();
	AddMovementInput(ChargeDir, 1.f);
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), Here + ChargeDir * 60.f, Toile::ChargeWidth * 0.5f))
	{
		if (!IsEnemyOf(C) || Trampled.Contains(C)) continue;
		Trampled.Add(C);
		FArcHit H;
		H.Damage = Toile::ChargeDamage;
		H.bHeavy = true;
		H.Push = 850.f;
		H.From = Here - ChargeDir * 80.f;
		C->ReceiveHit(H, this);
	}
	const bool bWall = !AArcArena::IsInside(Here + ChargeDir * (Def(Kind).Radius + 60.f));
	// parti depuis un instant et presque à l'arrêt : un héros ou un meuble le bloque
	const bool bStuck = MoveLeft < Toile::ChargeMax / Toile::ChargeSpeed - 0.3f && GetVelocity().Size2D() < 200.f;
	if (MoveLeft > 0.f && !bWall && !bStuck) return;
	ConesLeft = Toile::ConesPerCharge;
	StartMove(EArcCavMove::Fatigue, Toile::TiredTime);
	Say(TEXT("Pfff..."), FLinearColor(0.85f, 0.85f, 0.8f));
}

void AArcCavalier::StartCone()
{
	const FVector Here = GetActorLocation();
	const float Yaw = GetActorRotation().Yaw;
	EArcMonsterAct Act = EArcMonsterAct::CavConeD;
	if (bOnFoot) ConeYaw = Target.IsValid() ? (Target->GetActorLocation() - Here).Rotation().Yaw : Yaw;
	else
	{
		// il frappe du côté où il y a le plus de héros à portée ; à égalité, du côté de sa proie
		const FVector Right = GetActorRightVector();
		float Side = 0.f;
		for (const AArcCharacterBase* C : LivingHeroes())
		{
			const FVector To = C->GetActorLocation() - Here;
			if (To.Size2D() < Toile::ConeRange * 1.3f) Side += FVector::DotProduct(To, Right) >= 0.f ? 1.f : -1.f;
		}
		if (Side == 0.f && Target.IsValid()) Side = FVector::DotProduct(Target->GetActorLocation() - Here, Right) >= 0.f ? 1.f : -1.f;
		if (Side < 0.f) Act = EArcMonsterAct::CavConeG;
		ConeYaw = Yaw + (Side < 0.f ? -Toile::ConeSide : Toile::ConeSide);
	}
	const float Warning = bOnFoot ? Toile::FootConeWarning : Toile::ConeWarning;
	StartMove(EArcCavMove::Cone, Warning);
	if (bOnFoot) SetActorRotation(FRotator(0, ConeYaw, 0));
	Anim->ServerPlay(Act, Warning);
	Announced(Feet(), Warning);
	MulticastSecteur(WarnAt, ConeYaw, bOnFoot ? Toile::FootConeRange : Toile::ConeRange, Toile::ConeAngle, Warning);
}

void AArcCavalier::LandCone()
{
	const float Range = bOnFoot ? Toile::FootConeRange : Toile::ConeRange;
	FArcHit H;
	H.Damage = Def(Kind).Damage;
	H.bHeavy = true;
	H.Push = 450.f;
	HitSector(ConeYaw, Range, Toile::ConeAngle, H);
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastSlash(GetActorLocation(), FRotator(0, ConeYaw, 0).Vector(), Range, Toile::ConeAngle, FLinearColor(0.8f, 0.8f, 0.85f));
	--ConesLeft;
	// les yeux pleins de larmes, il ne voit pas où finit sa lance
	if (bOnFoot && FMath::FRand() < Toile::DizzyChance)
	{
		StartMove(EArcCavMove::Etourdi, Toile::DizzyTime);
		Say(TEXT("Aïe !"), Arc::StatusColor(EArcStatus::Stunned));
	}
	else StartMove(EArcCavMove::Marche);
}

void AArcCavalier::FinishFall()
{
	MulticastCouleurs(GetActorLocation(), 260.f);
	bOnFoot = true;
	OnRep_OnFoot();
	StartMove(EArcCavMove::Marche);
	Pause = 1.2f;
	LastTear = GetActorLocation();
	Say(TEXT("Mon cheval ! Bouhouhou !"), Toile::Tears);
}

void AArcCavalier::Weep()
{
	const FVector Here = GetActorLocation();
	if (FVector::Dist2D(Here, LastTear) < Toile::TearEvery) return;
	LastTear = Here;
	// une vraie flaque d'eau : elle mouille, éteint le feu et conduit la foudre, comme partout ailleurs
	FArcZoneSpec Z;
	Z.Kind = EArcZoneKind::Puddle;
	Z.Element = EArcElement::Water;
	Z.Radius = Toile::TearRadius;
	Z.Duration = 15.f;
	ArcRules::SpawnZone(GetWorld(), Feet(), Z, this);
}

void AArcCavalier::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bOnFoot || IsDead() || GetNetMode() == NM_DedicatedServer) return;
	// deux jets de larmes, comme dans un dessin animé
	TearFx -= DeltaSeconds;
	if (TearFx > 0.f) return;
	TearFx = 0.16f;
	AArcFx* F = AArcFx::Spawn(GetWorld(), GetActorLocation() + GetActorForwardVector() * 38.f + FVector(0, 0, 45), 0.6f);
	if (!F) return;
	const FVector Fwd = GetActorForwardVector(), Right = GetActorRightVector();
	for (int32 S = -1; S <= 1; S += 2)
	{
		const FVector V = Right * S * FMath::FRandRange(110.f, 170.f) + Fwd * 70.f + FVector(0, 0, 170.f);
		FArcFxPart& P = F->Add(TEXT("goutte"), Right * S * 14.f, FVector(FMath::FRandRange(0.13f, 0.2f)), Toile::Tears, 0.3f, 0.6f);
		P.Velocity = V; P.Gravity = 900.f; P.Grow = 0.2f; P.To = 0.6f;
		P.Rot = FRotationMatrix::MakeFromZ(V).Rotator();
	}
}

// =================================================================================================
// Le Cri
// =================================================================================================

AArcCri::AArcCri()
{
	Kind = EArcMonsterKind::Cri;
}

void AArcCri::BuildBody()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	if (BuildModel(TEXT("cri"))) return;
	const FLinearColor Skin(0.75f, 0.66f, 0.42f), Robe(0.05f, 0.06f, 0.1f);
	Part(TEXT("Cone"), FVector(0, 0, 75), FVector(0.95f, 0.95f, 1.7f), FRotator::ZeroRotator, Robe);
	Part(TEXT("Sphere"), FVector(5, 0, 185), FVector(0.62f, 0.6f, 0.9f), FRotator::ZeroRotator, Skin);
	Part(TEXT("Sphere"), FVector(32, 0, 162), FVector(0.14f, 0.2f, 0.32f), FRotator::ZeroRotator, Robe);
	for (int32 S = -1; S <= 1; S += 2)
	{
		Part(TEXT("Sphere"), FVector(30, S * 12, 200), FVector(0.12f, 0.17f, 0.2f), FRotator::ZeroRotator, FLinearColor::White, 1.f);
		Part(TEXT("Sphere"), FVector(18, S * 34, 175), FVector(0.2f, 0.14f, 0.42f), FRotator::ZeroRotator, Skin);
	}
}

FString AArcCri::GetStateLine() const { return TEXT("Crise existentielle"); }

void AArcCri::Fight(float Dt)
{
	bControlImmune = MoveLeft > 0.f;
	ScreamCd -= Dt;
	GreatCd -= Dt;
	RunLeft -= Dt;
	if (!CanAct())
	{
		MoveLeft = 0.f;
		return;
	}
	if (MoveLeft > 0.f)
	{
		MoveLeft -= Dt;
		if (MoveLeft <= 0.f) { if (bGreat) GreatScream(); else Scream(); }
		return;
	}
	if (AfterLeft > 0.f) { AfterLeft -= Dt; return; }

	const FVector Here = GetActorLocation();
	AArcCharacterBase* P = Prey(Dt, 0.5f);
	if (P && GreatCd <= 0.f)
	{
		GreatCd = Toile::GreatEvery;
		ScreamCd = Toile::GreatWarning + Toile::ScreamEvery * 0.5f;
		bGreat = true;
		MoveLeft = Toile::GreatWarning;
		GetCharacterMovement()->StopMovementImmediately();
		Anim->ServerPlay(EArcMonsterAct::CriHurle, Toile::GreatWarning);
		if (AArcGameState* GS = ArcRules::GS(this))
		{
			Announced(Feet(), Toile::GreatWarning);
			GS->MulticastTelegraph(WarnAt, Toile::GreatNear, Toile::GreatWarning);
			if (!bToldGreat) GS->MulticastAnnounce(TEXT("Le grand cri !"), TEXT("Toute la salle l'entend : sortez du cercle pour avoir moins mal"), Toile::Orange);
		}
		bToldGreat = true;
		return;
	}
	if (P && ScreamCd <= 0.f && FVector::Dist2D(P->GetActorLocation(), Here) < Toile::ScreamRange * 0.8f)
	{
		ScreamYaw = (P->GetActorLocation() - Here).Rotation().Yaw;
		SetActorRotation(FRotator(0, ScreamYaw, 0));
		GetCharacterMovement()->StopMovementImmediately();
		bGreat = false;
		MoveLeft = Toile::ScreamWarning;
		ScreamCd = Toile::ScreamEvery;
		Anim->ServerPlay(EArcMonsterAct::CriHurle, Toile::ScreamWarning);
		Announced(Feet(), Toile::ScreamWarning);
		MulticastSecteur(WarnAt, ScreamYaw, Toile::ScreamRange, Toile::ScreamAngle, Toile::ScreamWarning);
		return;
	}
	// il court n'importe où, mais finit toujours par passer près de quelqu'un
	if (RunLeft <= 0.f || FVector::Dist2D(RunTo, Here) < 120.f)
	{
		RunLeft = FMath::FRandRange(0.6f, 1.3f);
		const FVector Around = P && (ScreamCd < 0.6f || FMath::FRand() < 0.35f) ? P->GetActorLocation() : Here;
		RunTo = AArcArena::Safe(Around + FRotator(0, FMath::FRandRange(0.f, 360.f), 0).Vector() * FMath::FRandRange(250.f, 750.f), Def(Kind).Radius + 20.f);
	}
	Approach(RunTo, Dt, 1.f);
	if (GetVelocity().Size2D() > 50.f) Face(Here + GetVelocity(), Dt, 11.f);
}

void AArcCri::Scream()
{
	FArcHit H;
	H.Damage = Toile::ScreamDamage;
	H.Push = 600.f;
	for (AArcCharacterBase* C : HitSector(ScreamYaw, Toile::ScreamRange, Toile::ScreamAngle, H)) C->AddStatus(EArcStatus::Slowed, 1.5f);
	MulticastOndes(GetActorLocation() + FVector(0, 0, 55), ScreamYaw, Toile::ScreamRange, Toile::ScreamAngle, Toile::Orange, Toile::Night);
	AfterLeft = 0.5f;
}

void AArcCri::GreatScream()
{
	const FVector Here = GetActorLocation();
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), Here, Toile::GreatReach))
	{
		if (!IsEnemyOf(C)) continue;
		const bool bNear = FVector::Dist2D(C->GetActorLocation(), Here) < Toile::GreatNear;
		FArcHit H;
		H.Damage = bNear ? Toile::GreatNearDamage : Toile::GreatFarDamage;
		H.Push = bNear ? 700.f : 0.f;
		H.From = Here;
		C->ReceiveHit(H, this);
		if (bNear) C->AddStatus(EArcStatus::Slowed, 1.5f);
	}
	MulticastOndes(Here + FVector(0, 0, 55), GetActorRotation().Yaw, Toile::GreatShown, 360.f, Toile::Orange, Toile::Night);
	AfterLeft = 0.7f;
}

// =================================================================================================
// La copie du peintre
// =================================================================================================

AArcCopie::AArcCopie()
{
	Kind = EArcMonsterKind::Copie;
}

void AArcCopie::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcCopie, Current);
	DOREPLIFETIME(AArcCopie, Brush);
}

void AArcCopie::BuildBody()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	Shown = EArcElement::None;
	if (BuildModel(TEXT("peintre_copie"))) return;
	const FLinearColor Smock(0.25f, 0.4f, 0.65f), Skin(0.85f, 0.6f, 0.45f);
	Part(TEXT("Cone"), FVector(0, 0, 90), FVector(1.5f, 1.5f, 1.9f), FRotator::ZeroRotator, Smock);
	Part(TEXT("Sphere"), FVector(5, 0, 205), FVector(0.95f), FRotator::ZeroRotator, Skin);
	Part(TEXT("Cylinder"), FVector(0, 0, 255), FVector(1.f, 1.f, 0.18f), FRotator(0, 0, 12), FLinearColor(0.5f, 0.05f, 0.1f));
	Part(TEXT("Cylinder"), FVector(50, 75, 130), FVector(0.1f, 0.1f, 1.8f), FRotator(-25, 0, 0), FLinearColor(0.45f, 0.28f, 0.12f));
}

FString AArcCopie::GetStateLine() const
{
	if (HasStatus(EArcStatus::Shielded)) return TEXT("Protégé : la moitié des dégâts");
	if (Current == EArcCopieMove::Machoires) return TEXT("Mâchoires : sortez du cercle !");
	if (Current == EArcCopieMove::Vague) return TEXT("Vague de peinture : écartez-vous !");
	if (Current == EArcCopieMove::Disparait) return TEXT("Il change de place !");
	switch (Brush)
	{
	case EArcElement::Fire: return TEXT("Pinceau de feu");
	case EArcElement::Cold: return TEXT("Pinceau de glace");
	case EArcElement::Lightning: return TEXT("Pinceau de foudre");
	case EArcElement::Water: return TEXT("Pinceau d'eau");
	case EArcElement::Poison: return TEXT("Pinceau de poison");
	default: return TEXT("Autoportrait");
	}
}

void AArcCopie::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// le pinceau annonce l'élément du prochain coup
	if (Shown == Brush || !Model || !Model->WeaponMID) return;
	Shown = Brush;
	const FLinearColor C = Arc::ElementColor(Brush);
	Arc::SetColor(Model->WeaponMID, FLinearColor(0.4f + 1.4f * C.R, 0.4f + 1.4f * C.G, 0.4f + 1.4f * C.B), 0.5f);
}

void AArcCopie::StartMove(EArcCopieMove M, float Seconds)
{
	Current = M;
	MoveLeft = Seconds;
	if (M == EArcCopieMove::Marche) Pause = GetHealthPct() < 0.5f ? Toile::CopyPauseLow : Toile::CopyPause;
}

void AArcCopie::NextColor()
{
	static const EArcElement Order[] = { EArcElement::Fire, EArcElement::Water, EArcElement::Lightning, EArcElement::Cold, EArcElement::Poison };
	int32 i = 0;
	while (i < int32(UE_ARRAY_COUNT(Order)) - 1 && Order[i] != Brush) ++i;
	Brush = Order[(i + 1) % UE_ARRAY_COUNT(Order)];
}

void AArcCopie::Fight(float Dt)
{
	bControlImmune = Current == EArcCopieMove::Protege || Current == EArcCopieMove::Disparait;
	CountLosses();
	RollWave(Dt); // une fois partie, la vague ne dépend plus d'elle
	MoveLeft -= Dt;
	Pause -= Dt;
	JawCd -= Dt;
	ShieldCd -= Dt;
	WaveCd -= Dt;
	if (!CanAct())
	{
		if (Current != EArcCopieMove::Marche) StartMove(EArcCopieMove::Marche);
		return;
	}
	AArcCharacterBase* P = Prey(Dt, Current == EArcCopieMove::Marche ? 0.35f : 0.f);
	if (!P)
	{
		if (Current != EArcCopieMove::Marche) StartMove(EArcCopieMove::Marche);
		return;
	}
	const FVector At = P->GetActorLocation();
	const float Dist = FVector::Dist2D(At, GetActorLocation());

	switch (Current)
	{
	case EArcCopieMove::Marche:
		Face(At, Dt, 7.f);
		if (bHurtBadly) { StartBlink(); break; }
		if (Dist > Toile::BrushRange * 0.6f) Approach(At, Dt, 1.f);
		if (Pause > 0.f) break;
		if (ShieldCd <= 0.f && GetHealthPct() < 0.85f)
		{
			ShieldCd = Toile::ShieldEvery;
			StartMove(EArcCopieMove::Protege, 0.7f);
			Anim->ServerPlay(EArcMonsterAct::PeintreProtege, 0.7f);
		}
		else if (JawCd <= 0.f && Dist < Toile::JawRange)
		{
			JawCd = Toile::JawEvery;
			JawAt = ArcRules::GroundPoint(GetWorld(), At);
			StartMove(EArcCopieMove::Machoires, Toile::JawWarning);
			Anim->ServerPlay(EArcMonsterAct::PeintreMachoire, Toile::JawWarning);
			Announced(JawAt, Toile::JawWarning);
			if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastTelegraph(JawAt, Toile::JawRadius, Toile::JawWarning);
			MulticastMachoires(JawAt, Toile::JawRadius, Toile::JawWarning, Arc::ElementColor(Brush));
		}
		else if (WaveCd <= 0.f && Dist < Toile::WaveMax * 0.8f) AimWave(At);
		else if (Dist < Toile::BrushRange * 0.85f)
		{
			StrikeYaw = (At - GetActorLocation()).Rotation().Yaw;
			SetActorRotation(FRotator(0, StrikeYaw, 0));
			StartMove(EArcCopieMove::Pinceau, Toile::BrushWarning);
			Anim->ServerPlay(EArcMonsterAct::PeintrePinceau, Toile::BrushWarning);
			Announced(Feet(), Toile::BrushWarning);
			MulticastSecteur(WarnAt, StrikeYaw, Toile::BrushRange, Toile::BrushAngle, Toile::BrushWarning);
		}
		break;

	case EArcCopieMove::Pinceau:
		if (MoveLeft <= 0.f) { LandBrush(); StartMove(EArcCopieMove::Marche); }
		break;

	case EArcCopieMove::Machoires:
		Face(JawAt, Dt, 7.f);
		if (MoveLeft <= 0.f)
		{
			SnapJaws();
			if (Bitten.Num() > 0) AimJet();
			else StartMove(EArcCopieMove::Marche);
		}
		break;

	case EArcCopieMove::Jet:
		if (MoveLeft <= 0.f) { LandJet(); StartMove(EArcCopieMove::Marche); }
		break;

	case EArcCopieMove::Vague:
		if (MoveLeft <= 0.f) { LaunchWave(); StartMove(EArcCopieMove::Marche); }
		break;

	case EArcCopieMove::Disparait:
		if (MoveLeft <= 0.f) { LandBlink(); StartMove(EArcCopieMove::Marche); }
		break;

	case EArcCopieMove::Protege:
		if (MoveLeft <= 0.f)
		{
			AddStatus(EArcStatus::Shielded, Toile::ShieldTime);
			if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastRing(Feet(), 170.f, Arc::StatusColor(EArcStatus::Shielded));
			StartMove(EArcCopieMove::Marche);
		}
		break;
	}
}

void AArcCopie::LandBrush()
{
	FArcHit H;
	H.Damage = Toile::BrushDamage;
	H.Element = Brush;
	H.Push = 250.f;
	HitSector(StrikeYaw, Toile::BrushRange, Toile::BrushAngle, H);
	const FVector Dir = FRotator(0, StrikeYaw, 0).Vector();
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastSlash(GetActorLocation(), Dir, Toile::BrushRange, Toile::BrushAngle, Arc::ElementColor(Brush));
	// la peinture touche aussi le sol : elle allume l'huile, gèle l'eau, électrifie une flaque
	ArcRules::ElementAt(GetWorld(), ArcRules::GroundPoint(GetWorld(), GetActorLocation() + Dir * Toile::BrushRange * 0.6f), 110.f * Toile::Bigger, Brush, this, Toile::BrushDamage * 0.5f);
	NextColor();
}

void AArcCopie::SnapJaws()
{
	Bitten.Reset();
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), JawAt, Toile::JawRadius))
	{
		if (!IsEnemyOf(C)) continue;
		FArcHit H;
		H.Damage = Toile::JawDamage;
		C->ReceiveHit(H, this);
		if (C->IsDead()) continue;
		if (!C->IsServant()) Bitten.Add(C);
		// ramené au centre des mâchoires : un petit saut d'une demi-seconde, juste de la bonne longueur
		const FVector To = (JawAt - C->GetActorLocation()) * FVector(1, 1, 0);
		if (C->BaseSpeed > 0.f && !C->bBoss) C->LaunchCharacter(To * 2.f + FVector(0, 0, 240), true, true);
	}
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastBurst(JawAt + FVector(0, 0, 40), 110.f * Toile::Bigger, Arc::ElementColor(Brush));
}

void AArcCopie::AimJet()
{
	JetPrey = Bitten[FMath::RandRange(0, Bitten.Num() - 1)];
	JetAt = JawAt; // elle vient d'être ramenée au centre : il peint là, et on peut encore s'écarter
	StartMove(EArcCopieMove::Jet, Toile::JetWarning);
	Anim->ServerPlay(EArcMonsterAct::PeintreJet, Toile::JetWarning);
	Announced(JetAt, Toile::JetWarning);
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastTelegraph(JetAt, Toile::JetRadius, Toile::JetWarning);
	MulticastJet(JetAt + FVector(0, 0, 950), JetAt, Toile::JetWarning, 0.24f * Toile::Bigger, Arc::ElementColor(Brush));
}

void AArcCopie::LandJet()
{
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), JetAt, Toile::JetRadius))
	{
		if (!IsEnemyOf(C)) continue;
		// cruel : bien plus de dégâts si la cible est seule et a peu de vie
		const bool bAlone = !LivingHeroes().ContainsByPredicate([C](const AArcCharacterBase* O) { return O != C && FVector::Dist2D(O->GetActorLocation(), C->GetActorLocation()) < Toile::JetAlone; });
		FArcHit H;
		H.Damage = C == JetPrey.Get() && bAlone && C->GetHealthPct() < Toile::JetLow ? Toile::JetCruel : Toile::JetDamage;
		H.Element = Brush;
		C->ReceiveHit(H, this);
	}
	ArcRules::ElementAt(GetWorld(), JetAt, Toile::JetRadius, Brush, this, Toile::JetDamage * 0.5f);
	NextColor();
}

void AArcCopie::AimWave(const FVector& At)
{
	const FVector Here = GetActorLocation();
	WaveCd = Toile::WaveEvery;
	WaveDir = (At - Here).GetSafeNormal2D();
	if (WaveDir.IsNearlyZero()) WaveDir = GetActorForwardVector();
	SetActorRotation(FRotator(0, WaveDir.Rotation().Yaw, 0));
	GetCharacterMovement()->StopMovementImmediately();
	WaveFrom = Feet();
	// la bande d'alerte s'arrête au mur, comme la vague
	WaveLength = 300.f;
	while (WaveLength < Toile::WaveMax && AArcArena::IsInside(Here + WaveDir * (WaveLength + 60.f))) WaveLength += 60.f;
	StartMove(EArcCopieMove::Vague, Toile::WaveWarning);
	Anim->ServerPlay(EArcMonsterAct::PeintreJet, Toile::WaveWarning);
	Announced(WaveFrom, Toile::WaveWarning); // une fois partie, la vague continue sans elle
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastTelegraphLine(WaveFrom, WaveFrom + WaveDir * WaveLength, Toile::WaveWidth, Toile::WaveWarning + WaveLength / Toile::WaveSpeed);
}

void AArcCopie::LaunchWave()
{
	WaveFront = 0.f;
	WaveElement = Brush;
	Soaked.Reset();
	MulticastVague(WaveFrom, WaveDir.Rotation().Yaw, WaveLength, Toile::WaveWidth, Toile::WaveSpeed, Arc::ElementColor(WaveElement));
	NextColor();
}

void AArcCopie::RollWave(float Dt)
{
	if (WaveFront < 0.f) return;
	const float Before = WaveFront;
	WaveFront += Toile::WaveSpeed * Dt;
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), WaveFrom + WaveDir * WaveFront, Toile::WaveWidth))
	{
		if (!IsEnemyOf(C) || Soaked.Contains(C)) continue;
		const FVector To = (C->GetActorLocation() - WaveFrom) * FVector(1, 1, 0);
		const float Along = FVector::DotProduct(To, WaveDir), Body = C->GetSimpleCollisionRadius();
		// tout ce que le rouleau a balayé depuis l'image d'avant
		if (Along < Before - 60.f - Body || Along > FMath::Min(WaveFront, WaveLength) + Body) continue;
		if ((To - WaveDir * Along).Size() > Toile::WaveWidth * 0.5f + Body * 0.5f) continue;
		Soaked.Add(C);
		FArcHit H;
		// divisé par ce que ReceiveHit va multiplier : les dégâts demandés sont exacts
		H.Damage = (Toile::WaveDamage + Toile::WaveShare * C->GetMaxHealth()) / FMath::Max(0.01f, OutgoingDamageMul(WaveElement));
		H.Element = WaveElement;
		H.Push = 500.f;
		H.From = C->GetActorLocation() - WaveDir * 100.f;
		C->ReceiveHit(H, this);
	}
	if (WaveFront >= WaveLength) WaveFront = -1.f;
}

void AArcCopie::CountLosses()
{
	const double Now = GetWorld()->GetTimeSeconds();
	const float Left = GetHealth();
	if (LastLife > Left) Losses.Add(FVector2D(Now, LastLife - Left));
	LastLife = Left;
	double Lost = 0.0;
	for (int32 i = Losses.Num() - 1; i >= 0; --i)
	{
		if (Now - Losses[i].X > Toile::BlinkWindow) Losses.RemoveAt(i);
		else Lost += Losses[i].Y;
	}
	if (Lost > GetMaxHealth() * Toile::BlinkShare) bHurtBadly = true;
}

void AArcCopie::StartBlink()
{
	bHurtBadly = false;
	Losses.Reset(); // le compte repart de zéro
	// elle réapparaît contre un héros au hasard, de préférence loin d'ici
	const FVector Here = GetActorLocation();
	const TArray<AArcCharacterBase*> All = LivingHeroes();
	const FVector Near = All.Num() > 0 ? All[FMath::RandRange(0, All.Num() - 1)]->GetActorLocation() : AArcArena::BossSpot();
	BlinkAt = Here;
	float Best = -1.f;
	for (int32 i = 0; i < 8; ++i)
	{
		const FVector Spot = AArcArena::Safe(Near + FRotator(0, i * 45.f, 0).Vector() * 170.f, GetSimpleCollisionRadius() + 20.f);
		const float Far = FVector::Dist2D(Spot, Here) + FMath::FRandRange(0.f, 100.f);
		if (Far > Best) { Best = Far; BlinkAt = Spot; }
	}
	BlinkAt.Z = AArcArena::FloorHeight(BlinkAt);
	GetCharacterMovement()->StopMovementImmediately();
	StartMove(EArcCopieMove::Disparait, Toile::BlinkWarning);
	Anim->ServerPlay(EArcMonsterAct::PeintreProtege, Toile::BlinkWarning);
	Announced(BlinkAt, Toile::BlinkWarning);
	if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastTelegraph(BlinkAt, Toile::BlinkRadius, Toile::BlinkWarning);
}

void AArcCopie::LandBlink()
{
	MulticastCouleurs(GetActorLocation(), 170.f);
	SetActorLocation(BlinkAt + FVector(0, 0, GetSimpleCollisionHalfHeight() + 5.f), false, nullptr, ETeleportType::TeleportPhysics);
	MulticastCouleurs(GetActorLocation(), 200.f);
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), BlinkAt, Toile::BlinkRadius))
	{
		if (!IsEnemyOf(C)) continue;
		FArcHit H;
		H.Damage = Toile::BlinkDamage;
		H.Push = 450.f;
		H.From = BlinkAt;
		C->ReceiveHit(H, this);
	}
	Target = FindTarget();
}
