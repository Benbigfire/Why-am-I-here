// La carte, ouverte en grand : M, Tab ou croix du bas, et l'onglet Carte du carnet (ArcHUDSac.cpp). Seul, le jeu est en pause pendant qu'on la lit.
// Ce qu'elle montre et sa mise en page : ArcCarteCore.h, sans Unreal. Ici : ce qui se passe dans la partie (héros, ennemis, quête suivie), l'image du
// terrain et le dessin. Icônes : T_Carte_<nom> (Art/icones/carte, importées par Outils/ath.ps1 -Importer).
#include "ArcHUD.h"
#include "ArcArena.h"
#include "ArcCouch.h"
#include "ArcEntremonde.h"
#include "ArcGalerie.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMonster.h"
#include "ArcOuest.h"
#include "ArcOuestCore.h"
#include "ArcPad.h"
#include "ArcPlayerController.h"
#include "ArcQuetes.h"
#include "ArcShop.h"
#include "Async/Async.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/PlatformTime.h"
#include "Misc/Crc.h"
#include "TextureResource.h"

namespace
{
	FLinearColor CarteColor(const ArcCarte::FColor& C) { return FLinearColor::FromSRGBColor(FColor(C.R, C.G, C.B, C.A)); }
	std::string CarteUtf(const FString& S) { return std::string(TCHAR_TO_UTF8(*S)); }
	FString CarteText(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
	ArcMap::FPt CartePoint(const FVector& P) { return { float(P.X), float(P.Y) }; }
}

// ------------------------------------------------------------------------------------------------
// Ouvrir, fermer
// ------------------------------------------------------------------------------------------------

void AArcHUD::ToggleMap(AArcHero* H)
{
	if (CloseMap(H)) return;
	// une fiche, des cartes, une scène : la carte ne s'y dessine pas, elle n'arrête donc pas le jeu
	if (!H || H->IsChoosing() || H->NeedsClassChoice() || AnySheetOpen() || GetWorld()->IsPaused() || ShouldShowScores()) return;
	if (AArcArena::IsEntremonde() || AArcEntremonde::Get(GetWorld()) || AArcPeintreCine::Get(GetWorld())) return;
	bBigMap = true;
	const AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>();
	const UArcCouch* Couch = UArcCouch::Get(this);
	if (GM && GM->IsSolo() && !(Couch && Couch->IsActive())) H->ServerSetReading(true); // à plusieurs, on n'arrête pas les autres
}

bool AArcHUD::CloseMap(AArcHero* H)
{
	if (!bBigMap) return false;
	bBigMap = false;
	if (H && H->IsReading() && !IsSheetOpen(H)) H->ServerSetReading(false);
	return true;
}

// ------------------------------------------------------------------------------------------------
// Ce qui a été vu, et l'image du terrain
// ------------------------------------------------------------------------------------------------

const ArcCarte::FSeen& AArcHUD::MapSeen() const
{
	const AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>();
	return GM && AArcArena::IsOuest() ? GM->SeenInWest() : TowerSeen;
}

void AArcHUD::NoteMap()
{
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (!G) return;
	const bool bWest = AArcArena::IsOuest();
	if (TowerFloor != G->Floor || TowerSeed != G->MapSeed)
	{
		TowerFloor = G->Floor;
		TowerSeed = G->MapSeed;
		TowerSeen.Clear(bWest ? 500.f : 150.f);
	}
	if (&MapSeen() == &TowerSeen)
	{
		for (TActorIterator<AArcHero> It(GetWorld()); It; ++It)
		{
			const FVector P = AArcArena::Surface(It->GetActorLocation());
			if (!It->IsDead()) TowerSeen.Look(float(P.X), float(P.Y), bWest ? ArcCarte::SeeAt : ArcCarte::SeeAtTower);
		}
	}

	if (MapJob.IsValid() && MapJob->bReady.load())
	{
		MapPaint = MapJob;
		MapJob.Reset();
		MapSeenDrawn.clear(); // l'image à montrer est à refaire
	}
	// l'étage, les ponts et les portes ouverts, les secrets trouvés : s'ils changent, le terrain est repeint
	const double Real = FPlatformTime::Seconds();
	if (MapJob.IsValid() || Real < MapCheckAt) return;
	MapCheckAt = Real + 0.25;
	const AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>();
	const ArcMap::FMap& Plan = AArcArena::Plan();
	const TArray<FArcMapRect>& Rects = AArcArena::MapRects();
	uint32 Wanted = FCrc::MemCrc32(Rects.GetData(), Rects.Num() * sizeof(FArcMapRect), uint32(G->Floor * 7919 + G->MapSeed));
	for (const ArcMap::FPassage& P : Plan.Passages) Wanted = Wanted * 31u + (P.bOpen ? 1u : 2u);
	const std::vector<std::string> Found = GM && bWest ? GM->SecretsFound() : std::vector<std::string>();
	Wanted = Wanted * 31u + uint32(Found.size());
	if (MapWanted == Wanted && MapPaint.IsValid()) return;
	MapWanted = Wanted;

	std::vector<ArcCarte::FBox> Boxes;
	for (const FArcMapRect& R : Rects) Boxes.push_back({ R.X0, R.X1, R.Y0, R.Y1, int(R.Kind) });
	MapJob = MakeShared<FMapPaint>();
	// le plan est copié : le jeu peut changer d'étage pendant qu'on peint
	AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask, [Job = MapJob, Copy = MakeShared<ArcMap::FMap>(Plan), Boxes = MoveTemp(Boxes), Found, bWest]()
	{
		Job->View = ArcCarte::ViewOf(*Copy, Boxes);
		if (bWest) ArcCarte::PaintWest(*Copy, Job->View, Found, ArcCarte::Picture, Job->Points);
		else ArcCarte::PaintRooms(Boxes, Job->View, ArcCarte::Picture, Job->Points);
		Job->bReady.store(true);
	});
}

UTexture2D* AArcHUD::MapPicture()
{
	constexpr int32 N = ArcCarte::Picture;
	if (!MapPaint.IsValid() || MapPaint->Points.empty()) return nullptr;
	const ArcCarte::FSeen& Seen = MapSeen();
	const double Real = FPlatformTime::Seconds();
	// à plusieurs, on marche pendant que la carte est ouverte : elle se colorie une fois par seconde
	if (MapTexture && (MapSeenDrawn == Seen.On || (!MapSeenDrawn.empty() && Real < MapVeilAt))) return MapTexture;
	MapVeilAt = Real + 1.0;
	MapSeenDrawn = Seen.On;
	if (!MapTexture)
	{
		MapTexture = UTexture2D::CreateTransient(N, N, PF_B8G8R8A8);
		if (!MapTexture) return nullptr;
		MapTexture->SRGB = true;
		MapTexture->Filter = TF_Bilinear;
		MapTexture->AddressX = TA_Clamp;
		MapTexture->AddressY = TA_Clamp;
		MapTexture->NeverStream = true;
		MapTexture->UpdateResource();
	}
	std::vector<unsigned char> Shown;
	ArcCarte::Veil(MapPaint->Points, MapPaint->View, Seen, N, Shown);
	// le fil de rendu lit ces octets plus tard : ils lui appartiennent, il les rend lui-même
	uint8* Copy = static_cast<uint8*>(FMemory::Malloc(Shown.size()));
	FMemory::Memcpy(Copy, Shown.data(), Shown.size());
	FUpdateTextureRegion2D* Region = new FUpdateTextureRegion2D(0, 0, 0, 0, N, N);
	MapTexture->UpdateTextureRegions(0, 1, Region, N * 4, 4, Copy, [](uint8* Data, const FUpdateTextureRegion2D* R)
	{
		FMemory::Free(Data);
		delete R;
	});
	return MapTexture;
}

// ------------------------------------------------------------------------------------------------
// La page
// ------------------------------------------------------------------------------------------------

void AArcHUD::DrawBigMap(AArcHero* Me)
{
	const float Sw = Canvas->ClipX / U, W = FMath::Min(1250.f, Sw - 40.f), H = 940.f;
	DrawRect(FLinearColor(0.004f, 0.002f, 0.007f, 0.55f), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
	const AArcPlayerController* PC = Cast<AArcPlayerController>(PlayerOwner);
	const bool bPad = PC && PC->IsUsingGamepad();
	DrawChart(Me, (Sw - W) * 0.5f, (1080.f - H) * 0.5f, W, H, false, bPad ? ArcPad::Key(PC, TEXT("B")) : FString(TEXT("M")));
}

FVector2D AArcHUD::DrawChart(AArcHero* Me, float X, float Y, float W, float H, bool bBare, const FString& CloseKey)
{
	FVector2D Close = FVector2D::ZeroVector;
	const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (!G) return Close;
	NoteMap(); // dans le carnet, le jeu est arrêté et rien d'autre ne prépare l'image
	const AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>();
	const ArcMap::FMap& Plan = AArcArena::Plan();
	const ArcCarte::FSeen& Seen = MapSeen();
	const bool bWest = AArcArena::IsOuest(), bVillage = AArcArena::IsVillage(), bTower = !bWest && !bVillage && !AArcArena::IsTrain();
	const std::vector<std::string> Found = GM && bWest ? GM->SecretsFound() : std::vector<std::string>();
	const auto Hidden = [&](const FVector& P) { return bWest && ArcCarte::Hides(Plan, Found, float(P.X), float(P.Y)); };

	ArcCarte::FPage P;
	P.X = X; P.Y = Y; P.W = W; P.H = H;
	P.bBare = bBare;
	P.Seen = &Seen;
	P.CloseKey = CarteUtf(CloseKey);
	P.Title = CarteUtf(AArcArena::FloorName(G->Floor));
	if (MapPaint.IsValid()) P.View = MapPaint->View;
	else
	{
		std::vector<ArcCarte::FBox> Boxes;
		for (const FArcMapRect& R : AArcArena::MapRects()) Boxes.push_back({ R.X0, R.X1, R.Y0, R.Y1, int(R.Kind) });
		P.View = ArcCarte::ViewOf(Plan, Boxes);
	}

	// ----- Les lieux -----
	for (const ArcCarte::FMark& K : ArcCarte::Marks(Plan))
	{
		if (K.bSecret && !ArcCarte::Contains(Found, K.Id)) continue; // un secret ne laisse aucune trace
		P.Marks.push_back(K);
		P.Known.push_back(K.bSecret || Seen.Has(K.P.X, K.P.Y));
		P.bMore |= !P.Known.back();
	}
	const auto Pin = [&P](const char* Sign, const char* Label, const FVector& At)
	{
		P.Marks.push_back({ Sign, Label, Sign, CartePoint(At), true, false });
		P.Known.push_back(true);
	};
	if (!G->bTreasureFound && !bVillage && !bWest && AArcArena::RoomAt(AArcArena::TreasureSpot(G->Floor)) >= G->Room) Pin("tresor", "Trésor", AArcArena::TreasureSpot(G->Floor)); // une salle quittée ne se rouvre pas
	if (G->bStairsOpen)
	{
		Pin("escalier", "L'escalier", AArcArena::StairsSpot(G->Floor));
		P.bWay = true;
		P.Way = CartePoint(AArcArena::StairsSpot(G->Floor));
	}
	else if (G->OpenGate >= 0)
	{
		Pin("porte", "La porte", AArcArena::GateSpot(G->OpenGate));
		P.bWay = true;
		P.Way = CartePoint(AArcArena::GateSpot(G->OpenGate));
	}
	if (const AArcShop* Shop = AArcShop::Find(GetWorld())) Pin("marchand", "Le marchand", Shop->GetActorLocation());
	if (bWest) for (int32 i = 0; i < int32(Plan.Quarters.size()); ++i)
	{
		const ArcMap::FRect& B = Plan.Quarters[i].Box;
		P.Areas.push_back({ CarteUtf(UArcOuest::QuarterName(i)), { (B.X0 + B.X1) * 0.5f, (B.Y0 + B.Y1) * 0.5f }, B });
	}

	// ----- Les héros, et où l'on est -----
	TArray<AArcHero*> Faces;
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It)
	{
		const FVector At = AArcArena::Surface(It->GetActorLocation()), Dir = It->GetActorForwardVector();
		const FColor C = It->GetPlayerColor().ToFColorSRGB();
		ArcCarte::FHero One;
		One.X = float(At.X); One.Y = float(At.Y);
		One.DirX = float(Dir.X); One.DirY = float(Dir.Y);
		One.C = { C.R, C.G, C.B, 255 };
		One.bMe = *It == Me;
		One.bDown = It->IsDead();
		P.Heroes.push_back(One);
		Faces.Add(*It);
	}
	if (Me)
	{
		const FVector At = AArcArena::Surface(Me->GetActorLocation()); // d'une cave, on se voit au-dessus
		if (bWest)
		{
			const int32 Under = AArcArena::CellarAt(Me->GetActorLocation());
			P.Here = Under >= 0 ? std::string(Plan.Cellars[Under].Name) : ArcCarte::PlaceName(Plan, float(At.X), float(At.Y));
			if (P.Here.empty()) P.Here = CarteUtf(UArcOuest::QuarterName(ArcOuest::QuarterAt(Plan, float(At.X), float(At.Y))));
		}
		else if (bTower)
		{
			const int32 Room = AArcArena::RoomAt(At);
			const FString Name = Room > ArcMap::Fights ? FString(TEXT("grand escalier")) : Room == ArcMap::Fights ? FString(TEXT("salle du boss")) : FString::Printf(TEXT("salle %d"), FMath::Max(0, Room) + 1);
			P.Here = CarteUtf(FString::Printf(TEXT("Étage %d, %s"), G->Floor, *Name));
		}
		for (TActorIterator<AArcMonster> It(GetWorld()); It; ++It)
		{
			if (It->IsDead() || It->bLurking || It->IsServant()) continue;
			const FVector L = It->GetActorLocation();
			if ((!It->bBoss && FVector::Dist2D(L, At) > 1800.f) || Hidden(L)) continue;
			if (It->bBoss && bTower) Pin("boss", "Le boss", L);
			else P.Foes.push_back(CartePoint(L));
		}
	}

	// ----- Les quêtes : seulement sur la grande carte -----
	if (const UArcQuetes* Quests = bWest ? UArcQuetes::Get(this) : nullptr)
	{
		if (const ArcQuete::FQuest* Q = Quests->GetFollowed())
		{
			P.Quest = Q->Title;
			P.Task = CarteUtf(Quests->TaskOf(*Q));
			FVector Aim;
			if (Quests->GetAim(Aim) && !Hidden(Aim))
			{
				P.bAim = true;
				P.Aim = CartePoint(Aim);
			}
		}
		for (const FVector& C : Quests->GetCrosses()) if (!Hidden(C)) P.Crosses.push_back(CartePoint(C));
		for (const ArcMap::FFolk& F : Plan.Folks)
		{
			if (!Seen.Has(F.P.X, F.P.Y) || ArcCarte::Hides(Plan, Found, F.P.X, F.P.Y)) continue;
			if (Quests->MarkOf(FName(ANSI_TO_TCHAR(F.Id))) == UArcQuetes::EMark::Offers) P.Askers.push_back({ F.P.X, F.P.Y });
		}
	}

	// ----- Dessiner -----
	using ArcCarte::FDraw;
	for (const FDraw& D : ArcCarte::Draw(P))
	{
		const FLinearColor C = CarteColor(D.C);
		const float Dx = D.X * U, Dy = D.Y * U, Dw = D.W * U, Dh = D.H * U;
		switch (D.What)
		{
		case FDraw::Rect: DrawRect(C, Dx, Dy, Dw, Dh); break;
		case FDraw::Map: Tile(MapPicture(), Dx, Dy, Dw, Dh, FLinearColor::White); break;
		case FDraw::Icon: Icon(FName(*(TEXT("T_Carte_") + CarteText(D.S))), Dx, Dy, Dw, C); break;
		case FDraw::Face: if (Faces.IsValidIndex(D.Index)) DrawFace(Faces[D.Index], Dx, Dy, Dw, C); break;
		case FDraw::Text: Say(CarteText(D.S), Dx, Dy, Dh, C, D.Align, D.bInk, Dw); break;
		case FDraw::Words: Paragraph(CarteText(D.S), Dx, Dy, Dw, Dh, C, D.Index, 0.f); break;
		case FDraw::Line: DrawLine(Dx, Dy, Dw, Dh, C, D.Align * U); break;
		case FDraw::Key:
			Key(CarteText(D.S), Dx, Dy, 0.85f);
			Close = FVector2D(Dx, Dy);
			break;
		}
	}
	return Close;
}
