// Magasin entre les étages, à l'écran : la bourse et les reliques de chaque héros, les prix au-dessus de l'étal, et la
// fiche de la relique devant laquelle on s'arrête, à la couleur du joueur et au-dessus de ses propres sorts.
// À quatre sur la même image, chacun lit et achète de son côté. Positions pour un écran de 1080 de haut.
#include "ArcHUD.h"
#include "ArcHero.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"
#include "ArcRelics.h"
#include "ArcShop.h"
#include "ArcShopCard.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace
{
	const FLinearColor ShopBone = FLinearColor::FromSRGBColor(FColor(0xF3, 0xE8, 0xCF));
	const FLinearColor ShopSoft = FLinearColor::FromSRGBColor(FColor(0xE6, 0xDA, 0xC2));
	const FLinearColor ShopNight = FLinearColor::FromSRGBColor(FColor(0x2B, 0x23, 0x38));
	const FLinearColor ShopGold = FLinearColor::FromSRGBColor(FColor(0xFF, 0xC9, 0x4A));
	const FLinearColor ShopRed = FLinearColor::FromSRGBColor(FColor(0xB3, 0x24, 0x1C));
	const FLinearColor ShopLime = FLinearColor::FromSRGBColor(FColor(0xC3, 0xD6, 0x2F));
	constexpr float CardW = ArcShopCard::W, CardH = ArcShopCard::H;

	FName RelicIcon(FName Id) { return FName(*(TEXT("T_Relique_") + Id.ToString())); }
}

void AArcHUD::DrawPurse(AArcHero* H, float Cx, bool bCouch, float Dt)
{
	const UArcRelicBag* Bag = H->GetRelics();
	FPurse& P = Purses.FindOrAdd(H);
	const float Gold = float(Bag->GetGold());
	if (P.Shown < 0.f) P.Shown = Gold;
	if (Gold > P.Shown + 0.5f && P.Pop <= 0.f) P.Pop = 1.f; // la pièce saute quand on en gagne
	P.Pop = FMath::Max(0.f, P.Pop - Dt * 4.f);
	P.Shown = FMath::FInterpConstantTo(P.Shown, Gold, Dt, FMath::Max(30.f, FMath::Abs(Gold - P.Shown) * 4.f));

	const float S = bCouch ? 1.f : 1.35f;
	const float X = bCouch ? Cx - 210.f * U : 268.f * U, Y = bCouch ? Canvas->ClipY - 190.f * U : 54.f * U;
	const float Coin = 30.f * S * U * (1.f + 0.3f * FMath::Sin(P.Pop * PI));
	Icon(TEXT("T_Piece"), X, Y, Coin, ShopGold);
	Say(FString::FromInt(FMath::RoundToInt32(P.Shown)), X + 20.f * S * U, Y, 23.f * S * U, ShopGold, 0.f, true);

	if (bCouch) return; // ses reliques sont sur sa fiche : quatre rangées de plus cacheraient le jeu
	// les reliques en rang, serrées s'il y en a beaucoup ; ternies pendant qu'elles se rechargent
	const TArray<FName>& Owned = Bag->GetOwned();
	const float Size = (bCouch ? 36.f : 44.f) * U, Room = FMath::Clamp(Shift.BackX(Canvas->ClipX) - 262.f * U, Size, 330.f * U); // près du bord droit, elles se serrent
	const float Step = Owned.Num() > 1 ? FMath::Min(Size, (Room - Size) / (Owned.Num() - 1)) : Size;
	const float Rx = bCouch ? Cx - 100.f * U : 254.f * U, Ry = bCouch ? Canvas->ClipY - 218.f * U : 104.f * U;
	for (int32 i = 0; i < Owned.Num(); ++i)
	{
		const FArcRelicDef* D = ArcRelics::Find(Owned[i]);
		if (D) Icon(RelicIcon(D->Id), Rx + Size * 0.5f + i * Step, Ry, Size, D->Color, Bag->IsReady(D->Id) ? 1.f : 0.35f);
	}
}

void AArcHUD::MoveRelicCard(const AArcHero* H, float Home, float Y, float Dt)
{
	std::vector<ArcShopCard::FSpan> Bodies, Cards;
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It)
	{
		if (It->IsDead()) continue;
		// des pieds au chapeau
		const FVector At = It->GetActorLocation();
		const FVector Feet = Project(At - FVector(0, 0, 95.f)), Hat = Project(At + FVector(0, 0, 105.f)), Side = Project(At + FVector(0, 55.f, 0));
		if (Feet.Z <= 0 || Hat.Z <= 0 || Feet.Y < Y + 12.f * U || Hat.Y > Y + CardH * U) continue;
		const float Mid = float(Feet.X), Wide = FMath::Abs(float(Side.X) - Mid);
		Bodies.push_back({ Mid - Wide, Mid + Wide });
	}
	const float Half = CardW * 0.5f * U;
	for (const auto& Other : Purses)
	{
		if (Other.Key.Get() != H && Other.Value.CardX >= 0.f) Cards.push_back({ Other.Value.CardTo - Half, Other.Value.CardTo + Half });
	}
	FPurse& P = Purses.FindOrAdd(const_cast<AArcHero*>(H));
	const bool bNew = P.CardX < 0.f;
	P.CardTo = ArcShopCard::Place(Home, bNew ? Home : P.CardTo, Canvas->ClipX, U, Bodies, Cards);
	P.CardX = bNew ? P.CardTo : FMath::FInterpTo(P.CardX, P.CardTo, Dt, 9.f);
	const float Fade = ArcShopCard::Hidden(P.CardX, Half, Bodies) > 25.f * U ? ArcShopCard::Clear : 1.f;
	P.CardFade = bNew ? Fade : FMath::FInterpTo(P.CardFade, Fade, Dt, 10.f);
}

void AArcHUD::DrawRelicCard(AArcHero* H, float Cx, float Y, const FArcRelicDef& D, float Fade)
{
	const UArcRelicBag* Bag = H->GetRelics();
	const AArcPlayerController* PC = Cast<AArcPlayerController>(H->GetController());
	const bool bPad = PC && PC->IsUsingGamepad();
	const float W = CardW * U, Ht = CardH * U, X = Cx - W * 0.5f, B = 6.f * U;
	Piece(TEXT("fiche_bord"), X - B, Y - B, W + 2 * B, Ht + 2 * B, H->GetPlayerColor().CopyWithNewOpacity(Fade));
	Piece(TEXT("fiche"), X, Y, W, Ht, FLinearColor(1.f, 1.f, 1.f, Fade));
	Icon(RelicIcon(D.Id), X + 64.f * U, Y + 62.f * U, 112.f * U, D.Color, FMath::Max(Fade, 0.6f));

	const float Tx = X + 128.f * U, Tw = W - 146.f * U;
	Say(D.Name, Tx, Y + 25.f * U, 27.f * U, ShopBone, 0.f, true, Tw);
	Paragraph(D.Desc, Tx, Y + 53.f * U, Tw, 19.f * U, ShopSoft, 3, 0.f);

	const float Fy = Y + 131.f * U;
	Icon(TEXT("T_Piece"), X + 42.f * U, Fy, 28.f * U, ShopGold);
	Say(FString::FromInt(D.Price), X + 61.f * U, Fy, 25.f * U, ShopGold, 0.f, true);
	const int32 Missing = D.Price - Bag->GetGold();
	if (Bag->Has(D.Id)) Say(TEXT("Déjà à toi"), Tx, Fy, 23.f * U, ShopLime, 0.f, true, Tw);
	else if (Missing > 0) Say(FString::Printf(TEXT("Il te manque %d %s"), Missing, Missing > 1 ? TEXT("pièces") : TEXT("pièce")), Tx, Fy, 23.f * U, FLinearColor(1.f, 0.45f, 0.4f), 0.f, true, Tw);
	else
	{
		const float Kw = bPad ? 44.f : 78.f;
		Key(bPad ? ArcPad::Key(PC, TEXT("A")) : FString(TEXT("Espace")), Tx + Kw * 0.45f * U, Fy, 0.9f);
		const float Gx = Tx + (Kw + 6.f) * U, Gw = Tw - (Kw + 6.f) * U;
		Fill(Gx, Fy - 14.f * U, Gw, 28.f * U, 1.f, FLinearColor(0.02f, 0.015f, 0.03f, 0.9f));
		if (Bag->GetHold() > 0.f) Fill(Gx + 3.f * U, Fy - 11.f * U, Gw - 6.f * U, 22.f * U, Bag->GetHold(), ShopGold);
		Say(TEXT("Maintiens pour acheter"), Gx + Gw * 0.5f, Fy, 19.f * U, ShopBone, 0.5f, true, Gw - 16.f * U);
	}
}

void AArcHUD::DrawShop(const TArray<AArcHero*>& Heroes, bool bCouch, bool bChoosing, float Dt)
{
	const int32 N = Heroes.Num();
	const auto CenterOf = [this, N](int32 i) { return Canvas->ClipX * (i + 0.5f) / N; };
	for (int32 i = 0; i < N; ++i)
	{
		const TGuardValue<float> KeepU(U, bCouch ? FMath::Min(U, Canvas->ClipX / N / 464.f) : U); // suit le panneau, plus petit à quatre
		const TGuardValue<ArcAth::FPlace> At(Shift, PlaceOf(bCouch ? ArcAth::Panneaux : ArcAth::Heros, bCouch ? i : 0));
		if (Heroes[i]) DrawPurse(Heroes[i], CenterOf(i), bCouch, Dt);
	}

	// les cartes de niveau et le classement d'abord : jamais deux choix à l'écran
	const AArcShop* Shop = AArcShop::Find(GetWorld());
	const bool bShow = Shop && !bChoosing && !bBigMap && !ShouldShowScores();
	for (auto& Each : Purses)
	{
		// la prochaine fiche apparaîtra directement à sa place
		const AArcHero* H = Each.Key.Get();
		if (!bShow || !H || H->IsDead() || !Shop->RelicAt(Shop->StandNear(*H))) Each.Value.CardX = -1.f;
	}
	if (!bShow) return;

	for (int32 s = 0; s < Shop->NumStands(); ++s)
	{
		const FArcRelicDef* D = Shop->RelicAt(s);
		if (!D) continue;
		int32 Owners = 0, Clients = 0;
		bool bRich = false, bWatched = false;
		for (const AArcHero* H : Heroes)
		{
			if (!H) continue;
			++Clients;
			const bool bHas = H->GetRelics()->Has(D->Id);
			Owners += bHas ? 1 : 0;
			bRich |= !bHas && H->GetRelics()->GetGold() >= D->Price;
			bWatched |= !H->IsDead() && Shop->StandNear(*H) == s;
		}
		const bool bAll = Clients > 0 && Owners == Clients;

		// la relique flotte au-dessus de son coussin, à l'échelle du monde
		const float Bob = 6.f * FMath::Sin(GetWorld()->GetTimeSeconds() * 2.f + s * 1.4f);
		const FVector At = Shop->StandLocation(s) + FVector(0, 0, 122.f + Bob);
		FVector P, Q;
		if (!ToView(At, P, 40.f * U)) continue;
		Q = Project(At + FVector(0, 100.f, 0));
		const float Cm = FMath::Abs(float(Q.X - P.X)) / 100.f;
		const float Size = FMath::Clamp(92.f * Cm, 58.f * U, 150.f * U) * (bWatched ? 1.18f : 1.f) * Shop->StandPop(s);
		Icon(RelicIcon(D->Id), P.X, P.Y, Size, D->Color, bAll ? 0.35f : 1.f);

		// l'étiquette au-dessus : dessous, elle couvrirait le client arrêté devant
		const float Tw = 88.f * U, Th = 34.f * U, Ty = P.Y - Size * 0.5f - 20.f * U;
		Piece(TEXT("touche_large"), P.X - Tw * 0.5f, Ty - Th * 0.5f, Tw, Th);
		if (bAll) Say(Clients > 1 ? TEXT("À vous") : TEXT("À toi"), P.X, Ty, 21.f * U, ShopNight, 0.5f);
		else
		{
			Icon(TEXT("T_Piece"), P.X - 25.f * U, Ty, 27.f * U, ShopGold);
			Say(FString::FromInt(D->Price), P.X + 13.f * U, Ty, 23.f * U, bRich ? ShopNight : ShopRed, 0.5f);
		}

		// qui l'a déjà : une bille à la couleur de chaque joueur
		float Dx = P.X - (Owners - 1) * 11.f * U;
		for (const AArcHero* H : Heroes)
		{
			if (!H || Clients < 2 || !H->GetRelics()->Has(D->Id)) continue;
			Piece(TEXT("bille"), Dx - 8.f * U, Ty - 38.f * U, 16.f * U, 16.f * U, H->GetPlayerColor());
			Dx += 22.f * U;
		}
	}

	const FString Line = Shop->GetLine();
	FVector P;
	if (!Line.IsEmpty() && ToView(Shop->MerchantLocation() + FVector(60.f, 0, 300.f), P, 200.f * U)) Say(Line, P.X, P.Y, 25.f * U, ShopBone, 0.5f, true, 420.f * U);

	for (int32 i = 0; i < N; ++i)
	{
		AArcHero* H = Heroes[i];
		if (!H || H->IsDead() || (bCouch && IsSheetOpen(H))) continue; // la fiche du personnage a pris la place
		if (const FArcRelicDef* D = Shop->RelicAt(Shop->StandNear(*H)))
		{
			const float Y = Canvas->ClipY - (bCouch ? 404.f : 412.f) * U;
			MoveRelicCard(H, CenterOf(i), Y, Dt);
			const FPurse Card = Purses.FindRef(H);
			DrawRelicCard(H, Card.CardX, Y, *D, Card.CardFade);
		}
	}
}
