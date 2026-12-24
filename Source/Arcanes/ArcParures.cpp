#include "ArcParures.h"
#include "ArcAbilities.h"
#include "ArcFx.h"
#include "ArcModel.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"

static TAutoConsoleVariable<int32> CVarArcParures(TEXT("arc.Parures"), 0,
	TEXT("Pièces des améliorations sur le héros : 0 = cachées tant que leur nouveau style n'est pas choisi (les armes élémentaires restent), 1 = visibles."));
static TAutoConsoleVariable<float> CVarArcParuresLueur(TEXT("arc.ParuresLueur"), 6.f,
	TEXT("Lueur des parures et des armes élémentaires (12 = comme les yeux)."));
static TAutoConsoleVariable<float> CVarArcTenuesLueur(TEXT("arc.TenuesLueur"), 2.5f,
	TEXT("Lueur des tenues : braise des capes, des cornes et des chapeaux."));

namespace
{
	constexpr float ParurePopTime = 0.55f;
	constexpr int32 TenueMaxTier = 5; // PALIERS dans Art/source/tenues.py
	constexpr int32 TenuePoints = 3;  // un palier : une carte qui change le jeu, ou trois cartes de dégâts

	UStaticMesh* TenueMesh(const FString& Set, const TCHAR* Piece, FName Spell, int32 Tier)
	{
		return UArcModel::Mesh(Set, FString::Printf(TEXT("%s_%s_%d"), Piece, *Spell.ToString(), Tier));
	}

	struct FParureMove
	{
		const TCHAR* Name;
		float Spin;
		float Bob;
		float Flicker;
	};

	// Ce qui ne figure pas ici suit simplement le morceau du corps qui le porte.
	const FParureMove ParureMoves[] =
	{
		{ TEXT("lames_folles"), 200.f, 4.f, 0.f },
		{ TEXT("cyclone"), 260.f, 0.f, 0.f },
		{ TEXT("eclats_feu"), 110.f, 5.f, 0.f },
		{ TEXT("orbite"), 130.f, 4.f, 0.f },
		{ TEXT("echo_givre"), -80.f, 6.f, 0.f },
		{ TEXT("aspirante"), -220.f, 3.f, 0.f },
		{ TEXT("raz_maree"), 35.f, 0.f, 0.f },
		{ TEXT("ressac"), -50.f, 0.f, 0.f },
		{ TEXT("vague_lumiere"), 25.f, 2.f, 0.f },
		{ TEXT("sanctuaire_errant"), 30.f, 0.f, 0.f },
		{ TEXT("orage"), 0.f, 5.f, 0.f }, // le nuage et ce qui y tient flottent ensemble
		{ TEXT("deluge"), 0.f, 5.f, 0.f },
		{ TEXT("nuage_chasseur"), 0.f, 5.f, 0.f },
		{ TEXT("nuage_fidele"), 0.f, 5.f, 0.f },
		{ TEXT("ricochet"), 0.f, 4.f, 0.f },
		{ TEXT("soleil_lent"), 0.f, 4.f, 0.06f },
		{ TEXT("double_glas"), 0.f, 4.f, 0.f },
		{ TEXT("double_tonnerre"), 90.f, 4.f, 0.f },
		{ TEXT("charge_ardente"), 0.f, 0.f, 0.14f },
		{ TEXT("sol_ardent"), 0.f, 0.f, 0.16f },
		{ TEXT("pas_braise"), 0.f, 0.f, 0.12f },
		{ TEXT("pluie_feu"), 0.f, 0.f, 0.12f },
		{ TEXT("napalm"), 0.f, 0.f, 0.06f },
		{ TEXT("incendiaire"), 0.f, 0.f, 0.05f },
		{ TEXT("danse_errante"), 70.f, 5.f, 0.f },
		{ TEXT("chenille"), 45.f, 0.f, 0.f },
		{ TEXT("piste_folle"), 35.f, 0.f, 0.f },
		{ TEXT("a_tue_tete"), 0.f, 0.f, 0.12f },
		{ TEXT("pinata"), 0.f, 3.f, 0.f },
		{ TEXT("deux_pinatas"), 0.f, 3.f, 0.f },
	};

	/** Les morceaux d'une même amélioration s'appellent id, id_2, id_3. */
	FName ParureFamily(const TCHAR* Piece)
	{
		const FString S(Piece);
		const int32 N = S.Len();
		return N > 2 && S[N - 2] == TEXT('_') && FChar::IsDigit(S[N - 1]) ? FName(*S.Left(N - 2)) : FName(*S);
	}

	/** Grossit, dépasse un peu, puis se pose. */
	float ParurePop(float Age)
	{
		const float T = FMath::Clamp(Age / ParurePopTime, 0.f, 1.f);
		return T >= 1.f ? 1.f : FMath::Max(0.05f, 1.f + 2.7f * FMath::Pow(T - 1.f, 3.f) + 1.7f * FMath::Square(T - 1.f));
	}
}

UArcParures::UArcParures()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

UMaterialInstanceDynamic* UArcParures::Dress(AActor* Owner, UArcModel* Model, FName ClassId, const FArcKit& Kit, const TArray<FName>& Upgrades, bool& bOutWeapon)
{
	bOutWeapon = false;
	if (!Owner || !Model) return nullptr;
	UArcParures* P = Owner->FindComponentByClass<UArcParures>();
	if (!P)
	{
		P = NewObject<UArcParures>(Owner);
		P->RegisterComponent();
	}
	return P->Wear(Model, ClassId, Kit, Upgrades, bOutWeapon);
}

UMaterialInstanceDynamic* UArcParures::Wear(UArcModel* Model, FName ClassId, const FArcKit& Kit, const TArray<FName>& Upgrades, bool& bOutWeapon)
{
	// premier corps, ou nouvelle classe : tout est déjà là, rien n'« apparaît »
	const bool bNews = WornClass == ClassId;
	WornClass = ClassId;
	TMap<FName, float> Ages;
	for (const FPart& P : Parts)
	{
		Ages.Add(P.Name, P.Age);
		if (UStaticMeshComponent* C = P.Mesh.Get()) C->DestroyComponent();
	}
	Parts.Reset();
	SetComponentTickEnabled(false);

	const FString Set = TEXT("parures_") + ClassId.ToString();
	UMaterialInterface* Mat = UArcModel::Clay();
	if (!Mat) return nullptr;
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Mat, Model);
	MID->SetScalarParameterValue(TEXT("LueurModele"), CVarArcParuresLueur.GetValueOnGameThread());

	// L'arme : même pivot, autre forme.
	const EArcElement El = Kit.Abilities.Num() > 0 ? Kit.Abilities[0].Element : EArcElement::None;
	UStaticMeshComponent* Weapon = Model->Piece(TEXT("arme"));
	if (Weapon && El != EArcElement::None)
	{
		if (UStaticMesh* SM = UArcModel::Mesh(Set, TEXT("arme_") + Arc::ElementName(El)))
		{
			Weapon->SetStaticMesh(SM);
			Model->WeaponMID->SetScalarParameterValue(TEXT("LueurModele"), CVarArcParuresLueur.GetValueOnGameThread());
			bOutWeapon = true;
			if (bNews && El != Element) AArcFx::Burst(GetWorld(), Weapon->GetComponentLocation(), 90.f, Arc::ElementColor(El));
		}
	}
	Element = El;

	UMaterialInstanceDynamic* Tenue = WearTenue(Model, ClassId, Kit, Upgrades, bNews);

	// Une amélioration se voit tant que son sort est en main ; la pièce du sort lui-même (marteau, nuage) vient avec la première.
	TSet<FName> Worn;
	for (const FName& Id : Upgrades)
	{
		const FArcUpgradeDef* U = ArcData::FindUpgrade(ClassId, Id);
		if (Tenue || CVarArcParures.GetValueOnGameThread() == 0 || !U || U->bDamage || U->For.IsNone() || !Kit.Abilities.ContainsByPredicate([U](const FArcAbility& A) { return A.Id == U->For; })) continue;
		Worn.Add(Id);
		Worn.Add(U->For);
	}

	bool bNewPart = false;
	UArcModel::ForEachDef(*Set, [&](const TCHAR* Piece, const TCHAR* Parent, const FVector& Pivot)
	{
		const FName Id = ParureFamily(Piece);
		if (!Worn.Contains(Id)) return;
		UStaticMesh* SM = UArcModel::Mesh(Set, Piece);
		UStaticMeshComponent* Joint = Model->Piece(Parent);
		if (!SM || !Joint) return;

		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(GetOwner());
		C->SetStaticMesh(SM);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false); // trop petites pour que leur ombre se remarque, et la Steam Deck compte ses passes
		C->SetupAttachment(Joint);
		C->SetRelativeLocation(Pivot);
		C->SetMaterial(0, MID);
		C->RegisterComponent();

		FPart& P = Parts.AddDefaulted_GetRef();
		P.Mesh = C;
		P.Name = FName(Piece);
		P.Home = Pivot;
		const float* Age = Ages.Find(P.Name);
		P.Age = Age ? *Age : bNews ? 0.f : ParurePopTime;
		bNewPart |= bNews && !Age;
		for (const FParureMove& M : ParureMoves)
		{
			if (Id != FName(M.Name)) continue;
			P.Spin = M.Spin; P.Bob = M.Bob; P.Flicker = M.Flicker;
		}
	});

	// Peu de pièces : grandes. Beaucoup : un peu plus petites, pour qu'on reconnaisse toujours le héros.
	TSet<FName> Shown;
	for (const FPart& P : Parts) Shown.Add(ParureFamily(*P.Name.ToString()));
	Size = FMath::Lerp(1.f, 0.8f, FMath::Clamp((float(Shown.Num()) - 3.f) / 5.f, 0.f, 1.f));

	if (Parts.Num() == 0) return Tenue;
	SetComponentTickEnabled(true);
	Animate(0.f); // bonne pose dès la première image, même si le choix des cartes met le jeu en pause
	if (bNewPart) AArcFx::Burst(GetWorld(), GetOwner()->GetActorLocation() + FVector(0, 0, 40), 120.f, FLinearColor(1.f, 0.85f, 0.4f));
	return MID;
}

UMaterialInstanceDynamic* UArcParures::WearTenue(UArcModel* Model, FName ClassId, const FArcKit& Kit, const TArray<FName>& Upgrades, bool bNews)
{
	const int32 OldTier = Tier;
	const FName OldHead = HeadSpell, OldBody = BodySpell;
	Tier = 0;
	HeadSpell = BodySpell = NAME_None;
	const FString Set = TEXT("tenues_") + ClassId.ToString();

	// Les sorts en main, du plus amélioré au moins amélioré ; à égalité, le premier choisi.
	struct FSpell { FName Id; int32 Num; };
	TArray<FSpell> Best;
	int32 Num = 0;
	for (const FName& Id : Upgrades)
	{
		const FArcUpgradeDef* U = ArcData::FindUpgrade(ClassId, Id);
		if (!U || U->For.IsNone() || !Kit.Abilities.ContainsByPredicate([U](const FArcAbility& A) { return A.Id == U->For; })) continue;
		const int32 Points = U->bDamage ? 1 : TenuePoints;
		Num += Points;
		if (FSpell* S = Best.FindByPredicate([U](const FSpell& It) { return It.Id == U->For; })) S->Num += Points;
		else Best.Add({ U->For, Points });
	}
	if (Num < TenuePoints) return nullptr;
	Best.StableSort([](const FSpell& A, const FSpell& B) { return A.Num > B.Num; });
	// un sort commun fait monter le palier mais n'a pas de couleur : à défaut d'un autre, celle du premier sort de la classe en main
	for (const FArcAbility& A : Kit.Abilities)
	{
		if (!Best.ContainsByPredicate([&A](const FSpell& It) { return It.Id == A.Id; })) Best.Add({ A.Id, 0 });
	}
	const int32 NewTier = FMath::Min(Num / TenuePoints, TenueMaxTier);
	Best.RemoveAll([&](const FSpell& It) { return It.Id.IsNone() || !TenueMesh(Set, TEXT("tete"), It.Id, NewTier); });
	if (Best.Num() == 0) return nullptr; // classe sans tenue, ou modèles pas encore importés

	// La tête prend la couleur du sort préféré, le corps celle du deuxième.
	Tier = NewTier;
	HeadSpell = Best[0].Id;
	BodySpell = Best.Num() > 1 && Best[1].Num > 0 ? Best[1].Id : HeadSpell;

	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(UArcModel::Clay(), Model);
	MID->SetScalarParameterValue(TEXT("LueurModele"), CVarArcTenuesLueur.GetValueOnGameThread());
	const auto PutOn = [&](const TCHAR* Piece, FName Spell)
	{
		UStaticMeshComponent* C = Model->Piece(Piece);
		UStaticMesh* SM = C ? TenueMesh(Set, Piece, Spell, Tier) : nullptr;
		if (!SM) return;
		C->SetStaticMesh(SM); // même pivot : les animations ne changent pas
		C->SetMaterial(0, MID);
	};
	PutOn(TEXT("tete"), HeadSpell);
	PutOn(TEXT("corps"), BodySpell);
	PutOn(TEXT("bouclier"), HeadSpell);

	if (bNews && (Tier > OldTier || HeadSpell != OldHead || BodySpell != OldBody))
	{
		const FArcAbility* A = Kit.Abilities.FindByPredicate([this](const FArcAbility& It) { return It.Id == HeadSpell; });
		AArcFx::Burst(GetWorld(), GetOwner()->GetActorLocation() + FVector(0, 0, 40), 140.f, A ? A->Color : FLinearColor(1.f, 0.85f, 0.4f));
	}
	return MID;
}

void UArcParures::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Animate(DeltaTime);
}

void UArcParures::Animate(float Dt)
{
	Time += Dt;
	bool bMoving = false;
	for (FPart& P : Parts)
	{
		UStaticMeshComponent* C = P.Mesh.Get();
		if (!C) continue;
		const bool bPop = P.Age < ParurePopTime;
		const bool bMoves = P.Spin != 0.f || P.Bob != 0.f || P.Flicker != 0.f;
		bMoving |= bPop || bMoves;
		if (!bPop && !bMoves && Dt > 0.f) continue;
		P.Age += Dt;
		const float S = Size * ParurePop(P.Age);
		const float F = P.Flicker * (0.6f * FMath::Sin(Time * 9.f) + 0.4f * FMath::Sin(Time * 14.3f));
		C->SetRelativeLocationAndRotation(P.Home + FVector(0, 0, P.Bob * FMath::Sin(Time * 2.4f)), FRotator(0.f, FMath::Fmod(P.Spin * Time, 360.f), 0.f));
		C->SetRelativeScale3D(FVector(S * (1.f - 0.4f * F), S * (1.f - 0.4f * F), S * (1.f + F)));
	}
	if (!bMoving) SetComponentTickEnabled(false);
}
