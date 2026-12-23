// Foudre, glace, eau, poison, arcane, lumière sacrée, et alertes au sol, en pâte à modeler.
#include "ArcFx.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace ArcFxElem
{
	const FLinearColor Blanc = FLinearColor::White;
	const FLinearColor Ecume(0.85f, 0.95f, 1.f);

	/** Tourne une pièce longue (qui part vers +Z) dans une direction. */
	FRotator Vers(const FVector& Dir, const FVector& Cote = FVector::UpVector)
	{
		const FVector D = Dir.GetSafeNormal();
		const FVector X = FMath::Abs(D | Cote) > 0.97f ? FVector::ForwardVector : Cote;
		return FRotationMatrix::MakeFromZX(D, X).Rotator();
	}

	/** Pâte mouillée : reflets nets (eau, huile, glace). 1 = pâte ordinaire. */
	void Lustre(const FArcFxPart& P, float Rugosite)
	{
		if (UMaterialInstanceDynamic* M = P.Comp ? Cast<UMaterialInstanceDynamic>(P.Comp->GetMaterial(0)) : nullptr)
		{
			M->SetScalarParameterValue(TEXT("Rugosite"), Rugosite);
		}
	}

	/** Le jaune de la foudre vire à l'olive dans l'ombre : on le réchauffe. */
	FLinearColor Ambre(const FLinearColor& C)
	{
		return FLinearColor(C.R, C.G * 0.86f, C.B * 0.55f);
	}

	float Alea(float A, float B) { return FMath::FRandRange(A, B); }
}

void AArcFx::BurstElement(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& InColor, float InLife, EArcStyle Style)
{
	AArcFx* F = Spawn(W, Loc, InLife);
	if (!F) return;
	const FLinearColor Color = Style == EArcStyle::Foudre ? ArcFxElem::Ambre(InColor) : InColor;
	const float S = Radius / 100.f;
	const float Tour = FMath::FRand() * 360.f;
	const FLinearColor Clair = FMath::Lerp(Color, ArcFxElem::Blanc, 0.55f);
	const FLinearColor Fonce = Color * 0.55f;
	const float Lum = FMath::Clamp(FMath::Square(Radius / 200.f), 0.1f, 1.f); // un petit impact ne doit pas éblouir sa cible

	switch (Style)
	{
	case EArcStyle::Froid:
	{
		// une touffe de cristaux qui perce d'un coup, puis se rétracte
		for (int32 i = 0; i < 6; ++i)
		{
			const bool bMilieu = i == 0;
			const FVector Dir = bMilieu ? FVector::UpVector : FRotator(ArcFxElem::Alea(18.f, 48.f), Tour + 72.f * i + ArcFxElem::Alea(-14.f, 14.f), 0.f).Vector();
			const float T = S * (bMilieu ? 0.75f : ArcFxElem::Alea(0.6f, 0.95f));
			FArcFxPart& P = F->Add(TEXT("cristaux"), FVector(0, 0, -20.f * FMath::Min(1.f, S)), FVector(T * 0.8f, T * 0.8f, T), ArcFxElem::Blanc, 0.4f, InLife * ArcFxElem::Alea(0.85f, 1.f), bMilieu ? 0.f : ArcFxElem::Alea(0.f, 0.05f));
			P.Rot = ArcFxElem::Vers(Dir);
			P.Grow = 0.22f;
			ArcFxElem::Lustre(P, 0.6f);
		}
		for (int32 i = 0; i < 7; ++i)
		{
			const FVector Dir = FRotator(ArcFxElem::Alea(10.f, 60.f), Tour + 51.f * i, 0.f).Vector();
			FArcFxPart& P = F->Add(TEXT("eclat_double"), Dir * Radius * 0.3f, FVector(FMath::Clamp(S * ArcFxElem::Alea(0.16f, 0.3f), 0.12f, 0.7f)), i % 2 ? ArcFxElem::Blanc : Clair, 0.5f, InLife);
			P.Velocity = Dir * Radius * 2.6f;
			P.Drag = 3.5f;
			P.Gravity = 500.f;
			P.Rot = ArcFxElem::Vers(Dir);
			P.Spin = FRotator(ArcFxElem::Alea(-300.f, 300.f), 0, 0);
			P.From = 0.7f;
		}
		FArcFxPart& G = F->Add(TEXT("couronne_glace"), FVector(0, 0, -45.f), FVector(S * 0.62f, S * 0.62f, S * 0.6f), ArcFxElem::Blanc, 0.4f, InLife);
		G.Grow = 0.35f; G.To = 0.6f;
		F->AddLight(Color, Radius * 3.f, Lum * (7.f + Radius * 0.02f), FVector(0, 0, FMath::Max(150.f, Radius * 0.8f)));
		break;
	}
	case EArcStyle::Foudre:
	{
		// étoile hérissée d'éclairs ; un contre-flash blanc fait clignoter
		FArcFxPart& E = F->Add(TEXT("etoile"), FVector(0, 0, 10), FVector(FMath::Min(S, 2.f) * 0.8f), Color, 1.2f, InLife * 0.62f);
		E.Rot = FRotator(0, Tour, 0); E.Grow = 0.12f; E.From = 0.4f;
		FArcFxPart& B = F->Add(TEXT("etoile"), FVector(0, 0, 16), FVector(FMath::Min(S, 2.f) * 0.62f), ArcFxElem::Blanc, 2.2f, 0.07f, 0.08f);
		B.Rot = FRotator(0, Tour + 20.f, 0); B.From = 0.8f; B.To = 0.9f;
		for (int32 i = 0; i < 8; ++i)
		{
			const FVector Dir = FRotator(ArcFxElem::Alea(8.f, 38.f), Tour + 45.f * i + ArcFxElem::Alea(-12.f, 12.f), 0.f).Vector();
			const float L = FMath::Min(S, 1.9f) * ArcFxElem::Alea(0.55f, 0.95f);
			FArcFxPart& P = F->Add(TEXT("eclair"), Dir * Radius * 0.22f, FVector(L * 0.85f, L * 0.85f, L), i % 3 ? Color : Clair, 1.2f, InLife * ArcFxElem::Alea(0.55f, 0.95f), 0.02f * (i % 3));
			P.Rot = ArcFxElem::Vers(Dir, FVector::CrossProduct(Dir, FVector::UpVector));
			P.Velocity = Dir * Radius * 2.2f;
			P.Drag = 6.f;
			P.Grow = 0.18f;
		}
		F->AddCrumbs(6, Radius * 3.f, FMath::Clamp(Radius / 20.f, 5.f, 11.f), Clair, 1.5f, InLife);
		F->AddLight(Color, Radius * 3.5f, Lum * (13.f + Radius * 0.04f), FVector(0, 0, FMath::Max(150.f, Radius * 0.8f)));
		break;
	}
	case EArcStyle::Eau:
	{
		FArcFxPart& V = F->Add(TEXT("couronne_vague"), FVector(0, 0, -45.f), FVector(S * 0.7f, S * 0.7f, S * 1.1f), ArcFxElem::Blanc, 0.15f, InLife);
		V.Rot = FRotator(0, Tour, 0); V.Grow = 0.45f; V.From = 0.2f; V.To = 0.5f;
		ArcFxElem::Lustre(V, 0.55f);
		for (int32 i = 0; i < 11; ++i)
		{
			const FVector Dir = FRotator(ArcFxElem::Alea(35.f, 78.f), Tour + 33.f * i, 0.f).Vector();
			FArcFxPart& P = F->Add(TEXT("goutte"), Dir * Radius * 0.15f, FVector(S * ArcFxElem::Alea(0.22f, 0.46f)), i % 3 ? Color : Clair, 0.25f, InLife * ArcFxElem::Alea(0.8f, 1.f));
			P.Velocity = Dir * (Radius * 2.2f + 180.f);
			P.Gravity = 1500.f;
			P.Rot = ArcFxElem::Vers(Dir);
			P.From = 0.5f; P.Grow = 0.2f; P.To = 0.25f;
			ArcFxElem::Lustre(P, 0.5f);
		}
		for (int32 i = 0; i < 6; ++i)
		{
			const FVector Dir = FRotator(ArcFxElem::Alea(10.f, 40.f), Tour + 60.f * i, 0.f).Vector();
			FArcFxPart& P = F->Add(TEXT("fumee"), Dir * Radius * 0.2f, FVector(S * ArcFxElem::Alea(0.22f, 0.36f)), ArcFxElem::Ecume, 0.15f, InLife * 0.9f);
			P.Velocity = Dir * Radius * 2.f; P.Drag = 4.f; P.Rot = FRotator(0, 70.f * i, 0);
		}
		F->AddLight(Color, Radius * 2.5f + 150.f, Lum * 8.f, FVector(0, 0, 150));
		break;
	}
	case EArcStyle::Poison:
	{
		// des bulles gonflent, puis éclatent chacune à son tour
		for (int32 i = 0; i < 9; ++i)
		{
			const FVector Dir = FRotator(ArcFxElem::Alea(5.f, 65.f), Tour + 137.5f * i, 0.f).Vector();
			const float Naissance = InLife * 0.35f * i / 9.f;
			const float Vie = InLife * ArcFxElem::Alea(0.4f, 0.55f);
			const float T = S * ArcFxElem::Alea(0.38f, 0.72f);
			const FVector Fin = Dir * Radius * ArcFxElem::Alea(0.35f, 0.7f);
			FArcFxPart& P = F->Add(TEXT("bulle"), Fin * 0.35f, FVector(T), i % 3 == 0 ? Clair : i % 3 == 1 ? Color : Fonce, 0.4f, Vie, Naissance);
			P.Velocity = Fin * 3.2f; P.Drag = 4.f; P.Grow = 0.95f; P.From = 0.15f; P.To = 0.9f;
			P.Rot = FRotator(0, ArcFxElem::Alea(-50.f, 50.f), 0);
			ArcFxElem::Lustre(P, 0.5f);
			if (i % 2 == 0)
			{
				// la peau crevée part en gouttelettes
				for (int32 k = 0; k < 3; ++k)
				{
					const FVector D = (Dir + FRotator(0, 120.f * k + 40.f * i, 0).Vector()).GetSafeNormal();
					FArcFxPart& C = F->Add(TEXT("goutte"), Fin * 1.05f + D * T * 30.f, FVector(T * ArcFxElem::Alea(0.28f, 0.42f)), k ? Color : Clair, 0.5f, InLife * 0.35f, Naissance + Vie);
					C.Velocity = D * Radius * 2.f; C.Gravity = 700.f; C.From = 1.f; C.Grow = 0.05f; C.To = 0.2f; C.Rot = ArcFxElem::Vers(D);
				}
			}
		}
		F->AddCrumbs(6, Radius * 2.2f, FMath::Clamp(Radius / 18.f, 5.f, 12.f), Clair, 0.5f, InLife);
		F->AddLight(Color, Radius * 2.5f + 150.f, Lum * 8.f, FVector(0, 0, 150));
		break;
	}
	case EArcStyle::Huile:
	{
		FArcFxPart& Q = F->Add(TEXT("mare"), FVector(0, 0, -50.f), FVector(S * 0.75f, S * 0.75f, 1.f), Fonce * 0.5f, 0.f, InLife);
		Q.Rot = FRotator(0, Tour, 0); Q.Grow = 0.4f; Q.To = 0.6f; ArcFxElem::Lustre(Q, 0.3f);
		for (int32 i = 0; i < 12; ++i)
		{
			const FVector Dir = FRotator(ArcFxElem::Alea(35.f, 80.f), Tour + 30.f * i, 0.f).Vector();
			FArcFxPart& P = F->Add(i % 4 ? TEXT("goutte") : TEXT("bulle"), Dir * Radius * 0.12f, FVector(S * ArcFxElem::Alea(0.3f, 0.52f)) * FVector(0.85f, 0.85f, 1.2f), i % 3 ? Fonce * 0.7f : Color * 0.8f, 0.05f, InLife);
			P.Velocity = Dir * (Radius * 1.7f + 160.f); P.Gravity = 1400.f; P.Rot = ArcFxElem::Vers(Dir); P.From = 0.6f; P.Grow = 0.2f; P.To = 0.3f;
			ArcFxElem::Lustre(P, 0.3f);
		}
		break;
	}
	case EArcStyle::Sacre:
	{
		FArcFxPart& C = F->Add(TEXT("couronne_sacre"), FVector(0, 0, -30), FVector(S * 0.75f, S * 0.75f, S * 0.8f), ArcFxElem::Blanc, 0.6f, InLife);
		C.Grow = 0.5f; C.To = 0.8f; C.Spin = FRotator(0, 90.f, 0);
		for (int32 i = 0; i < 14; ++i)
		{
			const bool bCroix = i % 2 == 0;
			const FVector Dir = FRotator(ArcFxElem::Alea(15.f, 65.f), Tour + 25.7f * i, 0.f).Vector();
			FArcFxPart& P = F->Add(bCroix ? TEXT("croix_ornee") : TEXT("bulle"), Dir * Radius * 0.2f, FVector(S * (bCroix ? ArcFxElem::Alea(0.28f, 0.4f) : ArcFxElem::Alea(0.1f, 0.17f))), bCroix ? ArcFxElem::Blanc : Clair, 0.6f, InLife);
			P.Velocity = Dir * Radius * 2.6f; P.Drag = 4.f; P.Spin = FRotator(0, 100.f, 0); P.Rot = FRotator(-42.f, ArcFxElem::Alea(-25.f, 0.f), 0);
		}
		F->AddLight(Color, Radius * 3.f + 100.f, Lum * 9.f, FVector(0, 0, 150));
		break;
	}
	default: // arcane : éclats violets autour d'une étoile
	{
		FArcFxPart& E = F->Add(TEXT("etoile"), FVector(0, 0, 0), FVector(S * 0.6f), Clair, 0.8f, InLife * 0.7f);
		E.Rot = FRotator(0, Tour, 0); E.Spin = FRotator(0, 200.f, 0); E.Grow = 0.2f;
		for (int32 i = 0; i < 11; ++i)
		{
			const FVector Dir = FRotator(ArcFxElem::Alea(8.f, 70.f), Tour + 32.7f * i, 0.f).Vector();
			FArcFxPart& P = F->Add(TEXT("eclat_double"), Dir * Radius * 0.2f, FVector(S * ArcFxElem::Alea(0.4f, 0.8f)), i % 3 == 0 ? Clair : i % 3 == 1 ? Color : Fonce, 0.7f, InLife * ArcFxElem::Alea(0.8f, 1.f));
			P.Velocity = Dir * Radius * 2.8f; P.Drag = 4.5f; P.Rot = ArcFxElem::Vers(Dir); P.Spin = FRotator(0, ArcFxElem::Alea(-120.f, 120.f), 0); P.Grow = 0.2f;
		}
		F->AddCrumbs(6, Radius * 2.5f, FMath::Clamp(Radius / 20.f, 5.f, 11.f), Clair, 0.8f, InLife);
		F->AddLight(Color, Radius * 3.f + 100.f, Lum * 8.f, FVector(0, 0, 150));
		break;
	}
	}
}

void AArcFx::RingElement(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& InColor, float InLife, EArcStyle Style)
{
	AArcFx* F = Spawn(W, Loc + FVector(0, 0, 4), InLife);
	if (!F) return;
	const FLinearColor Color = Style == EArcStyle::Foudre ? ArcFxElem::Ambre(InColor) : InColor;
	const float S = Radius / 100.f;
	const float Tour = FMath::FRand() * 360.f;
	const FLinearColor Clair = FMath::Lerp(Color, ArcFxElem::Blanc, 0.55f);
	if (Radius < 100.f)
	{
		// repère de clic : une seule cordelette
		FArcFxPart& P = F->Add(TEXT("jonc"), FVector::ZeroVector, FVector(S, S, 2.f), Color, 0.9f, InLife);
		P.From = 0.2f; P.Grow = 0.6f; P.To = 0.6f;
		return;
	}
	const float Haut = FMath::Clamp(S * 0.75f, 0.9f, 3.6f);
	// onde : s'élargit pendant presque toute sa vie, puis s'affaisse
	auto Onde = [&](const TCHAR* Piece, const FLinearColor& C, float Glow, float Taille, float Z, float Vie, float Retard) -> FArcFxPart&
	{
		FArcFxPart& P = F->Add(Piece, FVector::ZeroVector, FVector(S * Taille, S * Taille, Z), C, Glow, Vie, Retard);
		P.Rot = FRotator(0, Tour, 0); P.From = 0.12f; P.Grow = 0.75f; P.To = 0.92f;
		return P;
	};
	// pièces emportées par l'onde, juste derrière le bord
	auto Emporte = [&](FArcFxPart& P, const FVector& Dir, float Saut)
	{
		P.Pos = Dir * Radius * 0.12f;
		const float D = 3.2f / (0.75f * InLife);
		P.Velocity = Dir * Radius * 0.84f * D + FVector(0, 0, Saut * D * 0.25f);
		P.Drag = D;
		P.Grow = 0.4f; P.From = 0.3f;
	};

	switch (Style)
	{
	case EArcStyle::Froid:
	{
		ArcFxElem::Lustre(Onde(TEXT("couronne_glace"), ArcFxElem::Blanc, 0.4f, 1.f, Haut, InLife, 0.f), 0.6f);
		Onde(TEXT("jonc"), Clair, 0.5f, 0.72f, 2.f, InLife * 0.85f, 0.05f);
		for (int32 i = 0; i < 9; ++i)
		{
			const FVector Dir = FRotator(0, Tour + 40.f * i + ArcFxElem::Alea(-10.f, 10.f), 0).Vector();
			FArcFxPart& P = F->Add(TEXT("cristaux"), FVector::ZeroVector, FVector(FMath::Clamp(S * ArcFxElem::Alea(0.15f, 0.27f), 0.3f, 1.1f)), ArcFxElem::Blanc, 0.4f, InLife);
			Emporte(P, Dir, 0.f); P.Rot = ArcFxElem::Vers(FVector(Dir.X * 0.7f, Dir.Y * 0.7f, 1.f));
		}
		break;
	}
	case EArcStyle::Eau:
	{
		ArcFxElem::Lustre(Onde(TEXT("couronne_vague"), ArcFxElem::Blanc, 0.15f, 1.f, Haut * 1.1f, InLife, 0.f), 0.55f);
		ArcFxElem::Lustre(Onde(TEXT("jonc"), Color, 0.25f, 0.68f, 2.f, InLife * 0.85f, 0.06f), 0.55f);
		for (int32 i = 0; i < 10; ++i)
		{
			FArcFxPart& P = F->Add(i % 2 ? TEXT("goutte") : TEXT("fumee"), FVector::ZeroVector, FVector(FMath::Clamp(S * ArcFxElem::Alea(0.07f, 0.13f), 0.18f, 0.6f)), i % 2 ? Color : ArcFxElem::Ecume, 0.15f, InLife);
			Emporte(P, FRotator(0, Tour + 36.f * i, 0).Vector(), i % 2 ? 350.f : 60.f);
			P.Gravity = i % 2 ? 900.f : 200.f;
		}
		break;
	}
	case EArcStyle::Foudre:
	{
		Onde(TEXT("couronne_foudre"), Color, 1.1f, 1.f, Haut, InLife, 0.f);
		FArcFxPart& B = Onde(TEXT("couronne_foudre"), ArcFxElem::Blanc, 1.4f, 0.7f, Haut, InLife * 0.7f, 0.06f);
		B.Rot.Yaw += 7.f;
		for (int32 i = 0; i < 8; ++i)
		{
			const FVector Dir = FRotator(0, Tour + 45.f * i + ArcFxElem::Alea(-10.f, 10.f), 0).Vector();
			FArcFxPart& P = F->Add(TEXT("eclair"), FVector::ZeroVector, FVector(FMath::Clamp(S * 0.26f, 0.45f, 1.2f)), i % 2 ? Color : Clair, 1.2f, InLife);
			Emporte(P, Dir, 0.f); P.Rot = ArcFxElem::Vers(Dir + FVector(0, 0, 0.35f), FVector::CrossProduct(Dir, FVector::UpVector));
		}
		break;
	}
	case EArcStyle::Poison: case EArcStyle::Huile:
	{
		const bool bHuile = Style == EArcStyle::Huile;
		const FLinearColor C = bHuile ? Color * 0.5f : Color;
		ArcFxElem::Lustre(Onde(TEXT("couronne_bulles"), C, bHuile ? 0.05f : 0.4f, 1.f, Haut * 1.2f, InLife, 0.f), bHuile ? 0.3f : 0.55f);
		ArcFxElem::Lustre(Onde(TEXT("couronne_bulles"), bHuile ? Color * 0.8f : Clair, bHuile ? 0.05f : 0.4f, 0.66f, Haut, InLife * 0.85f, 0.05f), bHuile ? 0.3f : 0.55f);
		for (int32 i = 0; i < 8; ++i)
		{
			FArcFxPart& P = F->Add(bHuile ? TEXT("goutte") : TEXT("bulle"), FVector::ZeroVector, FVector(FMath::Clamp(S * ArcFxElem::Alea(0.07f, 0.14f), 0.18f, 0.7f)), C, bHuile ? 0.05f : 0.4f, InLife);
			Emporte(P, FRotator(0, Tour + 45.f * i, 0).Vector(), 250.f); P.Gravity = 600.f;
		}
		break;
	}
	case EArcStyle::Sacre:
	{
		if (Radius < 600.f) Onde(TEXT("couronne_sacre"), ArcFxElem::Blanc, 0.6f, 1.f, FMath::Min(Haut, 2.4f), InLife, 0.f);
		else
		{
			// très grande onde : deux cordelettes, pour ne pas barrer l'écran
			Onde(TEXT("jonc"), FLinearColor(1.f, 0.72f, 0.2f), 0.9f, 1.f, 5.f, InLife, 0.f);
			Onde(TEXT("jonc"), Clair, 0.8f, 0.82f, 3.5f, InLife * 0.9f, 0.05f);
		}
		for (int32 i = 0; i < 12; ++i)
		{
			const bool bCroix = i % 3 == 0;
			FArcFxPart& P = F->Add(bCroix ? TEXT("croix_ornee") : TEXT("bulle"), FVector::ZeroVector, FVector(FMath::Clamp(S * (bCroix ? 0.11f : 0.035f), bCroix ? 0.32f : 0.12f, 0.9f)), bCroix ? ArcFxElem::Blanc : Clair, 0.6f, InLife);
			Emporte(P, FRotator(0, Tour + 30.f * i, 0).Vector(), 150.f); P.Rot = FRotator(-42.f, 0, 0);
		}
		break;
	}
	default:
	{
		Onde(TEXT("jonc"), Clair, 0.8f, 1.f, FMath::Max(2.f, S * 0.9f), InLife, 0.f);
		for (int32 i = 0; i < 16; ++i)
		{
			const FVector Dir = FRotator(0, Tour + 22.5f * i, 0).Vector();
			FArcFxPart& P = F->Add(TEXT("eclat_double"), FVector::ZeroVector, FVector(FMath::Clamp(S * ArcFxElem::Alea(0.16f, 0.28f), 0.3f, 1.2f)), i % 2 ? Color : Clair, 0.7f, InLife);
			Emporte(P, Dir, 0.f); P.Rot = ArcFxElem::Vers(Dir + FVector(0, 0, 0.5f));
		}
		break;
	}
	}
	F->AddLight(Color, Radius * 1.8f + 100.f, 9.f, FVector(0, 0, 150));
}

void AArcFx::Beam(UWorld* W, const FVector& A, const FVector& B, const FLinearColor& InColor, float InLife, bool bZigzag, float Thickness)
{
	AArcFx* F = Spawn(W, A, InLife);
	if (!F) return;
	const EArcStyle Style = ArcClay::StyleOf(InColor);
	const FLinearColor Color = Style == EArcStyle::Foudre ? ArcFxElem::Ambre(InColor) : InColor;
	const FVector AB = B - A;
	const float Len = FMath::Max(1.f, AB.Size());
	const FVector Dir = AB / Len;
	const float Epais = Thickness * 1.6f / 100.f; // les pièces « segment » et « troncon » ont un rayon de 0,5

	if (!bZigzag)
	{
		// rayon droit : une torsade claire, avec des pièces du même élément qui filent dessus
		const bool bFeu = Style == EArcStyle::Feu;
		const int32 N = FMath::Clamp(int32(Len / 110.f), 4, 13);
		for (int32 i = 0; i < 2; ++i)
		{
			FArcFxPart& R = F->Add(TEXT("troncon"), Dir * Len * 0.5f * i, FVector(Epais * 0.8f, Epais * 0.8f, Len / 200.f), FMath::Lerp(Color, FLinearColor(1.f, 0.9f, 0.6f), 0.5f), 1.2f, InLife);
			R.Rot = ArcFxElem::Vers(Dir); R.From = 0.95f; R.Grow = 0.1f; R.To = 0.95f;
		}
		for (int32 i = 0; i < N; ++i)
		{
			const float T = Epais * ArcFxElem::Alea(1.3f, 2.f);
			FArcFxPart& P = F->Add(bFeu ? TEXT("langue_1") : TEXT("eclat_double"), Dir * Len * (i + 0.2f) / N, FVector(T * 1.6f, T * 1.6f, T * 2.4f), bFeu ? ArcFxElem::Blanc : i % 2 ? Color : FMath::Lerp(Color, ArcFxElem::Blanc, 0.3f), 0.9f, InLife);
			P.Rot = ArcFxElem::Vers(Dir + FMath::VRand() * 0.35f); P.Velocity = Dir * 500.f; P.From = 0.6f; P.Grow = 0.3f;
		}
		FArcFxPart& E = F->Add(TEXT("etoile"), AB, FVector(Epais * 2.6f), Color, 1.2f, InLife); E.Grow = 0.3f;
		F->AddLight(Color, FMath::Max(500.f, Len * 0.7f), 40.f, AB * 0.5f + FVector(0, 0, 80));
		return;
	}

	// Le jeu envoie deux appels à la suite : l'éclair coloré, puis un coeur blanc plus fin. Le tirage dépend des extrémités
	// et de l'image en cours : les deux suivent le même tracé, et le blanc recouvre l'éclair un bref instant (double flash).
	FRandomStream R(int32(HashCombine(HashCombine(GetTypeHash(A), GetTypeHash(B)), GetTypeHash(GFrameCounter))));
	const bool bCoeur = Thickness < 9.f;
	const float Gros = bCoeur ? 0.26f : Epais;
	const int32 Segs = FMath::Clamp(FMath::RoundToInt(Len / 105.f), 3, 8);
	const float Ecart = FMath::Clamp(Len * 0.1f, 16.f, 58.f);
	const FVector Cote = FVector::CrossProduct(Dir, FMath::Abs(Dir.Z) > 0.8f ? FVector::ForwardVector : FVector::UpVector).GetSafeNormal();
	const FVector Autre = FVector::CrossProduct(Cote, Dir);
	const float Sens = R.FRand() < 0.5f ? 1.f : -1.f;
	TArray<FVector> Pts;
	Pts.Add(FVector::ZeroVector);
	for (int32 i = 1; i < Segs; ++i)
	{
		const float K = (i + R.FRandRange(-0.22f, 0.22f)) / Segs;
		Pts.Add(AB * K + Cote * Sens * (i % 2 ? 1.f : -1.f) * Ecart * R.FRandRange(0.6f, 1.15f) + Autre * Ecart * R.FRandRange(-0.3f, 0.4f));
	}
	Pts.Add(AB);

	const float Debut = bCoeur ? 0.07f : 0.f;
	const float Vie = bCoeur ? 0.06f : InLife;
	const FLinearColor Clair = FMath::Lerp(Color, ArcFxElem::Blanc, 0.35f);
	for (int32 i = 0; i < Segs; ++i)
	{
		const FVector D = Pts[i + 1] - Pts[i];
		const float G = Gros * FMath::Lerp(1.5f, 0.75f, float(i) / Segs);
		FArcFxPart& P = F->Add(bCoeur ? TEXT("segment") : TEXT("troncon"), Pts[i], FVector(G, G, D.Size() / 100.f), Color, bCoeur ? 3.f : 2.6f, Vie, Debut);
		P.Rot = ArcFxElem::Vers(D); P.From = 1.f; P.Grow = 0.65f; P.To = bCoeur ? 1.f : 0.45f;
		if (bCoeur) continue;
		FArcFxPart& J = F->Add(TEXT("bulle"), Pts[i], FVector(G * (i == 0 ? 1.15f : 1.f)), Color, 2.4f, Vie);
		J.From = 1.f; J.Grow = 0.65f; J.To = 0.45f;
	}
	if (bCoeur) return;
	for (int32 i = 0; i < 2; ++i)
	{
		// petites fourches qui partent des coudes
		const int32 K = FMath::Clamp(1 + i * 2 + int32(R.FRand() * 2.f), 1, Segs - 1);
		const FVector Out = (Pts[K] - (Pts[K - 1] + Pts[K + 1]) * 0.5f).GetSafeNormal();
		const FVector D = (Out + Dir * 0.8f).GetSafeNormal();
		const float T = FMath::Clamp(Len / 480.f, 0.6f, 1.3f) * R.FRandRange(0.8f, 1.15f);
		FArcFxPart& P = F->Add(TEXT("eclair"), Pts[K], FVector(T * 0.8f, T * 0.8f, T), Color, 2.4f, InLife * 0.8f, 0.02f);
		P.Rot = ArcFxElem::Vers(D, FVector::CrossProduct(D, FVector::UpVector)); P.Grow = 0.25f;
	}
	FArcFxPart& E = F->Add(TEXT("etoile"), AB, FVector(Epais * 3.8f), Color, 1.8f, InLife);
	E.Rot = FRotator(0, R.FRand() * 360.f, 0); E.Grow = 0.2f; E.From = 0.3f;
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector D = (FMath::VRand() * FVector(1, 1, 0.4f) + FVector(0, 0, 0.7f)).GetSafeNormal();
		FArcFxPart& P = F->Add(TEXT("miette"), AB, FVector(ArcFxElem::Alea(0.07f, 0.13f)), Clair, 1.5f, InLife * 1.3f);
		P.Velocity = D * 420.f; P.Gravity = 900.f; P.From = 1.f; P.Grow = 0.01f;
	}
	F->AddLight(Color, FMath::Clamp(Len * 0.8f, 450.f, 900.f), 34.f, AB * 0.6f + FVector(0, 0, 90));
}

void AArcFx::Telegraph(UWorld* W, const FVector& Loc, float Radius, float InLife, const FLinearColor& Color)
{
	AArcFx* F = Spawn(W, Loc + FVector(0, 0, 3), InLife);
	if (!F) return;
	const float S = Radius / 100.f;
	// bord net posé tout de suite : il montre la zone exacte
	FArcFxPart& Rim = F->Add(TEXT("jonc"), FVector(0, 0, 3), FVector(S, S, 2.4f), Color, 1.5f, InLife);
	Rim.From = 0.9f; Rim.Grow = 0.08f; Rim.To = 1.f; Rim.GlowEnd = 2.5f;
	// le remplissage part du centre et touche le bord au moment du coup (To compte à partir d'une pièce minuscule)
	constexpr float Mini = 0.04f;
	FArcFxPart& Fill = F->Add(TEXT("mare"), FVector::ZeroVector, FVector(S, S, 0.6f) * Mini, FLinearColor(Color.R * 0.85f, Color.G * 0.5f, Color.B * 0.85f), 0.5f, InLife);
	Fill.From = 1.f; Fill.Grow = 0.01f; Fill.To = 1.f / Mini; Fill.GlowEnd = 1.1f;
	FArcFxPart& Front = F->Add(TEXT("jonc"), FVector(0, 0, 3), FVector(S, S, 2.4f) * Mini, Color, 1.2f, InLife);
	Front.From = 1.f; Front.Grow = 0.01f; Front.To = 1.f / Mini; Front.GlowEnd = 2.f;
	// chevrons tournés vers le centre, collés au bord
	const int32 N = 8;
	for (int32 i = 0; i < N; ++i)
	{
		const FRotator Rot(0, 360.f * i / N + 22.5f, 0);
		const float T = FMath::Clamp(S * 0.25f, 0.4f, 1.4f);
		FArcFxPart& P = F->Add(TEXT("chevron"), Rot.Vector() * Radius * 0.84f + FVector(0, 0, 5), FVector(T, T, T * 0.8f), Color, 1.3f, InLife);
		P.Rot = Rot + FRotator(0, 180, 0); P.Velocity = Rot.Vector() * -Radius * 0.1f / InLife; P.Grow = 0.12f; P.To = 1.f; P.GlowEnd = 2.f;
	}
}

void AArcFx::TelegraphLine(UWorld* W, const FVector& A, const FVector& B, float Width, float InLife, const FLinearColor& Color)
{
	const FVector D = B - A;
	const float Len = FMath::Max(50.f, D.Size2D());
	AArcFx* F = Spawn(W, A + FVector(0, 0, 4), InLife);
	if (!F) return;
	F->SetActorRotation(FRotator(0, D.Rotation().Yaw, 0));
	const FRotator Couche = FRotationMatrix::MakeFromZX(FVector::ForwardVector, FVector::UpVector).Rotator(); // la longueur suit X
	const FLinearColor Sombre(Color.R * 0.3f, Color.G * 0.15f, Color.B * 0.3f);
	FArcFxPart& Fond = F->Add(TEXT("segment"), FVector::ZeroVector, FVector(0.04f, Width / 100.f, Len / 100.f), Sombre, 0.3f, InLife);
	Fond.Rot = Couche; Fond.From = 0.85f; Fond.Grow = 0.1f; Fond.To = 1.f;
	for (int32 i = 0; i < 4; ++i)
	{
		// deux rails et deux bouts
		const bool bRail = i < 2;
		const float C = i % 2 ? 1.f : -1.f;
		FArcFxPart& P = F->Add(TEXT("segment"), bRail ? FVector(0, C * Width * 0.5f, 3) : FVector(i == 2 ? 0.f : Len, -Width * 0.5f, 3), FVector(0.12f, 0.12f, (bRail ? Len : Width) / 100.f), Color, 1.5f, InLife);
		P.Rot = bRail ? Couche : FRotationMatrix::MakeFromZX(FVector::RightVector, FVector::UpVector).Rotator();
		P.From = 0.9f; P.Grow = 0.08f; P.To = 1.f; P.GlowEnd = 2.5f;
	}
	// les chevrons se posent l'un après l'autre et atteignent le bout au moment du coup
	const int32 N = FMath::Clamp(FMath::RoundToInt(Len / FMath::Max(70.f, Width * 0.5f)), 3, 18);
	const float T = FMath::Min(Width * 0.72f, Len / N * 1.35f) / 100.f;
	for (int32 i = 0; i < N; ++i)
	{
		const float Delay = InLife * 0.88f * i / N;
		FArcFxPart& P = F->Add(TEXT("chevron"), FVector(Len * (i + 0.5f) / N, 0, 5), FVector(T * 0.9f, Width * 0.72f / 100.f, 0.9f), Color, 1.5f, InLife - Delay, Delay);
		P.From = 0.4f; P.Grow = FMath::Min(1.f, 0.1f * InLife / (InLife - Delay)); P.To = 1.f; P.GlowEnd = 1.5f;
	}
}

void AArcFx::Splash(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color)
{
	AArcFx* F = Spawn(W, Loc, 0.7f);
	if (!F) return;
	const float G = FMath::Clamp(Radius / 180.f, 0.7f, 1.8f);
	for (int32 i = 0; i < 12; ++i)
	{
		const FVector Dir = FRotator(ArcFxElem::Alea(48.f, 78.f), i * 30.f + ArcFxElem::Alea(-8.f, 8.f), 0.f).Vector();
		FArcFxPart& P = F->Add(TEXT("goutte"), Dir * 10.f, FVector(G * ArcFxElem::Alea(0.22f, 0.44f)), i % 3 ? FLinearColor(0.12f, 0.42f, 0.85f) : Color, 0.15f, 0.7f);
		P.Velocity = Dir * (Radius * 1.3f + 330.f);
		P.Gravity = 1500.f;
		P.Rot = ArcFxElem::Vers(Dir);
		P.Grow = 0.15f; P.To = 0.2f;
		ArcFxElem::Lustre(P, 0.5f);
	}
	for (int32 i = 0; i < 6; ++i)
	{
		const FVector Dir = FRotator(20.f, i * 60.f + 20.f, 0.f).Vector();
		FArcFxPart& P = F->Add(TEXT("fumee"), Dir * 20.f, FVector(G * ArcFxElem::Alea(0.3f, 0.5f)), ArcFxElem::Ecume, 0.12f, 0.55f);
		P.Velocity = Dir * Radius * 2.4f; P.Drag = 4.f;
	}
	RingElement(W, Loc, Radius, FLinearColor(0.15f, 0.55f, 1.f), 0.5f, EArcStyle::Eau);
}

void AArcFx::Pillar(UWorld* W, const FVector& Loc, float Radius, const FLinearColor& Color, float InLife)
{
	AArcFx* F = Spawn(W, Loc, InLife);
	if (!F) return;
	const bool bSacre = ArcClay::StyleOf(Color) == EArcStyle::Sacre;
	const FLinearColor Clair = FMath::Lerp(Color, ArcFxElem::Blanc, 0.5f);
	FArcFxPart& R = F->Add(TEXT("jonc"), FVector(0, 0, 5), FVector(Radius / 80.f, Radius / 80.f, 2.4f), Color, 0.9f, InLife * 0.7f);
	R.Grow = 0.4f; R.To = 0.4f;
	// deux colliers en hélice qui montent en se resserrant
	const int32 N = 22;
	for (int32 i = 0; i < N; ++i)
	{
		const float K = float(i) / N;
		const float A = (i % 2) * PI + i * 0.42f;
		const bool bBijou = i % 4 < 2;
		const FVector Dir(FMath::Cos(A), FMath::Sin(A), 0);
		FArcFxPart& P = F->Add(!bBijou ? TEXT("bulle") : bSacre ? TEXT("croix_ornee") : TEXT("eclat_double"), Dir * Radius * (1.05f - 0.3f * K) + FVector(0, 0, 8.f + 60.f * K),
			FVector(bBijou ? ArcFxElem::Alea(0.3f, 0.4f) : ArcFxElem::Alea(0.11f, 0.17f)), !bBijou ? Clair : bSacre ? ArcFxElem::Blanc : Color, 0.7f, InLife * 0.62f, InLife * 0.38f * K);
		P.Velocity = FVector(-Dir.Y * Radius * 0.9f, Dir.X * Radius * 0.9f, 250.f);
		P.Drag = 1.2f; P.Grow = 0.25f;
		P.Rot = FRotator(-35.f, -30.f, 0); P.Spin = FRotator(0, 80.f, 0);
	}
	F->AddLight(Color, 400.f, 6.f, FVector(0, 0, 190));
}

void AArcFx::ConeElement(UWorld* W, const FVector& Loc, const FVector& Dir, float Range, float AngleDeg, const FLinearColor& InColor, EArcStyle Style)
{
	const FVector Sol = Loc - FVector(0, 0, 84);
	const float Cap = Dir.Rotation().Yaw;
	const FLinearColor Color = Style == EArcStyle::Foudre ? ArcFxElem::Ambre(InColor) : InColor;
	const FLinearColor Clair = FMath::Lerp(Color, ArcFxElem::Blanc, 0.5f);

	if (Style == EArcStyle::Eau)
	{
		constexpr float Vie = 0.8f, Frein = 2.2f;
		AArcFx* F = Spawn(W, Sol, Vie);
		if (!F) return;
		const float Course = (1.f - FMath::Exp(-Frein * Vie)) / Frein;
		// la vague : des rouleaux côte à côte, chacun avance sur son rayon et s'élargit pour rester collé aux voisins
		const int32 N = FMath::Clamp(FMath::RoundToInt(AngleDeg / 28.f), 3, 5);
		const float Pas = AngleDeg / N;
		for (int32 i = 0; i < N; ++i)
		{
			const FRotator Rot(0, Cap + Pas * (i + 0.5f - N * 0.5f), 0);
			const float Large = 2.f * Range * 0.86f * FMath::Tan(FMath::DegreesToRadians(Pas * 0.5f)) / 200.f * 1.25f;
			FArcFxPart& P = F->Add(TEXT("rouleau"), Rot.Vector() * 60.f, FVector(1.25f, Large, 1.35f * (i % 2 ? 0.9f : 1.05f)), ArcFxElem::Blanc, 0.12f, Vie);
			P.Rot = Rot; P.Velocity = Rot.Vector() * (Range * 0.9f - 60.f) / Course; P.Drag = Frein;
			P.From = 0.22f; P.Grow = 0.68f; P.To = 0.15f;
			ArcFxElem::Lustre(P, 0.55f);
		}
		// nappe d'eau laissée derrière
		FArcFxPart& Q = F->Add(TEXT("mare"), Dir * 60.f, FVector(Range / 215.f, Range * FMath::Sin(FMath::DegreesToRadians(FMath::Min(AngleDeg, 150.f) * 0.5f)) / 125.f, 0.6f), FLinearColor(0.1f, 0.4f, 0.85f), 0.12f, Vie, 0.05f);
		Q.Rot = FRotator(0, Cap, 0); Q.Velocity = Dir * Range * 0.42f / Course; Q.Drag = Frein; Q.From = 0.1f; Q.Grow = 0.65f; Q.To = 0.4f;
		ArcFxElem::Lustre(Q, 0.4f);
		for (int32 i = 0; i < 18; ++i)
		{
			const bool bMousse = i % 2 == 0;
			const FVector D = FRotator(0, Cap + AngleDeg * ((i + 0.5f) / 18.f - 0.5f), 0).Vector();
			const float V = (Range * ArcFxElem::Alea(0.5f, 0.85f) - 60.f) / Course;
			FArcFxPart& P = F->Add(bMousse ? TEXT("fumee") : TEXT("goutte"), D * 60.f + FVector(0, 0, bMousse ? 14.f : 50.f), FVector(Range / 900.f * (bMousse ? ArcFxElem::Alea(0.35f, 0.6f) : ArcFxElem::Alea(0.3f, 0.46f))), bMousse ? ArcFxElem::Ecume : Color, 0.12f, Vie * ArcFxElem::Alea(0.8f, 1.f), 0.03f * (i % 3));
			P.Velocity = D * V + FVector(0, 0, bMousse ? 0.f : ArcFxElem::Alea(300.f, 520.f)); P.Drag = Frein;
			P.Gravity = bMousse ? 0.f : 900.f; P.FloorZ = 8.f; P.Rot = bMousse ? FRotator(0, 77.f * i, 0) : ArcFxElem::Vers(D + FVector(0, 0, 0.6f));
			P.From = 0.3f; P.Grow = 0.5f;
		}
		F->AddLight(Color, Range, 14.f, Dir * Range * 0.5f + FVector(0, 0, 120));
		return;
	}

	// les autres éléments jaillissent du sol par rangées, de plus en plus loin
	constexpr float Vie = 0.65f;
	AArcFx* F = Spawn(W, Sol, Vie);
	if (!F) return;
	const TCHAR* Piece = Style == EArcStyle::Froid ? TEXT("cristaux") : Style == EArcStyle::Foudre ? TEXT("eclair") : Style == EArcStyle::Poison ? TEXT("bulle")
		: Style == EArcStyle::Huile ? TEXT("goutte") : Style == EArcStyle::Sacre ? TEXT("croix_ornee") : Style == EArcStyle::Arcane ? TEXT("eclat_double") : TEXT("fumee");
	for (int32 L = 0; L < 5; ++L)
	{
		const int32 N = 2 + L;
		for (int32 i = 0; i < N; ++i)
		{
			const FVector D = FRotator(0, Cap + AngleDeg * 0.92f * ((i + 0.5f + ArcFxElem::Alea(-0.15f, 0.15f)) / N - 0.5f), 0).Vector();
			const float T = Range / 700.f * FMath::Lerp(0.45f, 1.05f, L / 4.f) * ArcFxElem::Alea(0.8f, 1.2f);
			const FLinearColor C = Style == EArcStyle::Froid || Style == EArcStyle::Sacre ? ArcFxElem::Blanc : Style == EArcStyle::Huile ? Color * 0.5f : i % 2 ? Clair : Color;
			FArcFxPart& P = F->Add(Piece, D * Range * (0.16f + 0.19f * L), FVector(T), C, Style == EArcStyle::Foudre ? 1.2f : 0.4f, Vie - 0.05f * L, 0.05f * L);
			P.Grow = 0.2f; P.Velocity = D * 60.f;
			P.Rot = ArcFxElem::Vers(D * (Style == EArcStyle::Foudre ? 1.6f : 0.7f) + FVector::UpVector, FVector::CrossProduct(D, FVector::UpVector));
			if (Style == EArcStyle::Huile || Style == EArcStyle::Poison) ArcFxElem::Lustre(P, 0.4f);
		}
	}
	F->AddLight(Color, Range, 16.f, Dir * Range * 0.5f + FVector(0, 0, 120));
}
