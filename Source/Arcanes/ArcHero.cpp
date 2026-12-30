#include "ArcHero.h"
#include "ArcConfort.h"
#include "ArcRoster.h"
#include "ArcBagarre.h"
#include "ArcCine.h"
#include "ArcCasse.h"
#include "ArcDynamite.h"
#include "ArcDynamiteCore.h"
#include "ArcTrain.h"
#include "ArcVillage.h"
#include "ArcJumpCore.h"
#include "ArcChuteCore.h"
#include "ArcFx.h"
#include "ArcAnge.h"
#include "ArcArena.h"
#include "ArcCouchFrame.h"
#include "ArcBonbon.h"
#include "ArcGuard.h"
#include "ArcMenu.h"
#include "ArcSoulCore.h"
#include "ArcMusic.h"
#include "ArcDeblocage.h"
#include "ArcPetard.h"
#include "ArcPistolero.h"
#include "ArcPinata.h"
#include "ArcStatusComponent.h"
#include "ArcParures.h"
#include "ArcProjectile.h"
#include "ArcRules.h"
#include "ArcPerks.h"
#include "ArcUpgrades.h"
#include "ArcZone.h"
#include "ArcGameState.h"
#include "ArcPlayerState.h"
#include "ArcGameMode.h"
#include "ArcOuest.h"
#include "ArcForge.h"
#include "ArcSound.h"
#include "ArcVoix.h"
#include "ArcEntremonde.h"
#include "ArcPrison.h"
#include "ArcTrappe.h"
#include "ArcIntro.h"
#include "ArcPlayerController.h"
#include "ArcAim.h"
#include "ArcModel.h"
#include "ArcNecro.h"
#include "ArcRelics.h"
#include "ArcSave.h"
#include "ArcWater.h"
#include "HAL/IConsoleManager.h"
#include "EngineUtils.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerState.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "TimerManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

static TAutoConsoleVariable<float> CVarArcShake(TEXT("arc.Shake"), 1.f,
	TEXT("Force des secousses de caméra quand tes coups touchent (0 = aucune)."));

AArcHero::AArcHero()
{
	Team = EArcTeam::Heroes;
	GetCapsuleComponent()->InitCapsuleSize(38.f, 92.f);
	Visual->SetRelativeLocation(FVector(0, 0, -92.f));

	// Caméra fixe, vue de haut : elle ne suit pas le héros, elle montre sa salle (UpdateView).
	CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
	CameraArm->SetupAttachment(GetCapsuleComponent());
	CameraArm->SetUsingAbsoluteRotation(true);
	CameraArm->SetUsingAbsoluteLocation(true);
	CameraArm->SetRelativeRotation(FArcRoomView::Rotation());
	CameraArm->TargetArmLength = 2000.f;
	CameraArm->bDoCollisionTest = false;
	CameraArm->bInheritPitch = false;
	CameraArm->bInheritYaw = false;
	CameraArm->bInheritRoll = false;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraArm, USpringArmComponent::SocketName);
	Camera->SetFieldOfView(ArcCouchFrame::FovDeg);
	Camera->bUsePawnControlRotation = false;

	Guard = CreateDefaultSubobject<UArcGuard>(TEXT("Guard"));
	Necro = CreateDefaultSubobject<UArcNecro>(TEXT("Necro"));
	Music = CreateDefaultSubobject<UArcMusic>(TEXT("Music"));
	Pistolero = CreateDefaultSubobject<UArcPistolero>(TEXT("Pistolero"));
	Sucre = CreateDefaultSubobject<UArcSucre>(TEXT("Sucre"));
	Relics = CreateDefaultSubobject<UArcRelicBag>(TEXT("Relics"));
	Forge = CreateDefaultSubobject<UArcForge>(TEXT("Forge"));

	UCharacterMovementComponent* M = GetCharacterMovement();
	M->bOrientRotationToMovement = true;
	M->RotationRate = FRotator(0, 900, 0);
	M->bConstrainToPlane = false;
	M->MaxAcceleration = 3000.f;
	M->GroundFriction = WalkFriction;
	M->BrakingDecelerationWalking = WalkBrake;
}

void AArcHero::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArcHero, ClassId);
	DOREPLIFETIME(AArcHero, Spells);
	DOREPLIFETIME(AArcHero, BaseElement);
	DOREPLIFETIME(AArcHero, bChoosing);
	DOREPLIFETIME(AArcHero, bReading);
	DOREPLIFETIME(AArcHero, Upgrades);
	DOREPLIFETIME(AArcHero, Equipped);
	DOREPLIFETIME(AArcHero, Level);
	DOREPLIFETIME(AArcHero, Resource);
	DOREPLIFETIME(AArcHero, MaxResource);
	DOREPLIFETIME(AArcHero, CastSlot);
	DOREPLIFETIME(AArcHero, CastCounter);
	DOREPLIFETIME(AArcHero, JumpCounter);
	DOREPLIFETIME(AArcHero, Plongeon);
	DOREPLIFETIME(AArcHero, PlayerSlot);
	DOREPLIFETIME(AArcHero, bClassChosen);
	DOREPLIFETIME_CONDITION(AArcHero, XP, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AArcHero, Offers, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AArcHero, ReadyAt, COND_OwnerOnly);
}

void AArcHero::BeginPlay()
{
	Super::BeginPlay();
	ReadyAt.Init(0.0, ArcData::NumSlots);
	LocalReady.Init(0.0, ArcData::NumSlots);
	RebuildKit();
	if (HasAuthority())
	{
		Health = MaxHealth;
		Resource = MaxResource;
	}
}

FArcCard AArcHero::DescribeOffer(int32 Index) const
{
	if (!Offers.IsValidIndex(Index)) return FArcCard();
	FArcCard Card = ArcData::DescribeOffer(ClassId, Pistolero->Plain(Kit), Offers[Index], ShownDamageScale());
	const FArcOffer O = FArcOffer::Unpack(Offers[Index]);
	if (O.Type == EArcOffer::Spell && O.Replaces.IsNone())
	{
		const FArcClassDef* Home = ArcData::HomeOf(O.Id);
		if (Spells.Contains(O.Id)) Card.Kind = TEXT("Ton sort revient");
		else if (Home && Home->Id != ClassId) Card.Kind = (Home->Id == TEXT("archer") ? TEXT("Sort de l'") : TEXT("Sort du ")) + Home->Name.ToLower();
		if (Spells.Contains(O.Id) || (Home && Home->Id != ClassId)) Card.About = Card.Kind; // écrit à côté de la touche
	}
	return Card;
}

FString AArcHero::GetDisplayName() const
{
	if (const APlayerState* PS = GetPlayerState())
	{
		return PS->GetPlayerName();
	}
	return TEXT("Héros");
}

FLinearColor AArcHero::SlotColor(uint8 Slot)
{
	static const FLinearColor Cols[] = {
		FLinearColor(0.25f, 0.65f, 1.f), FLinearColor(1.f, 0.35f, 0.3f), FLinearColor(0.45f, 1.f, 0.5f), FLinearColor(1.f, 0.85f, 0.3f)
	};
	return Cols[Slot % 4];
}

// ------------------------------------------------------------------------------------------------
// Kit, classe, apparence
// ------------------------------------------------------------------------------------------------

void AArcHero::OnRep_Kit()
{
	RebuildKit();
}

bool AArcHero::IsBareNow() const { return AArcArena::IsBrawl() || AArcEntremonde::IsBare(GetWorld()); }

void AArcHero::SetSpellsAwake(int32 Num)
{
	if (!HasAuthority() || SpellsAwake == Num) return;
	SpellsAwake = Num;
	CancelCast();
	BufferedSlot = INDEX_NONE;
	RebuildKit();
}

FString AArcHero::WakeSpell()
{
	if (SpellsAwake < 0) return FString();
	if (SpellsAwake >= Spells.Num()) { SpellsAwake = -1; return FString(); }
	const FArcAbility* Back = ArcData::FindSpell(ClassId, Spells[SpellsAwake]);
	const FString Name = Back ? Back->Name : FString();
	SetSpellsAwake(SpellsAwake + 1 >= Spells.Num() ? -1 : SpellsAwake + 1);
	return Name;
}

void AArcHero::RebuildKit()
{
	const FArcClassDef* C = ArcData::FindClass(ClassId);
	if (!C) return;
	Kit = ArcData::BuildKit(ClassId, Spells.Num() > 0 ? Spells : C->Start, Upgrades, Equipped, BaseElement);
	Relics->ApplyTo(Kit);
	Music->ApplyTo(Kit);
	Pistolero->Keep(Kit);
	Necro->Prepare();
	Forge->ApplyTo(Kit); // à partir de l'Ouest, l'arme fabriquée remplace l'attaque de base
	// l'entremonde : les sorts reviennent un par un ; les autres emplacements restent vides
	if (SpellsAwake >= 0) for (int32 i = 1 + SpellsAwake; i <= ArcData::MaxSpells; ++i) Kit.Abilities[i] = FArcAbility();
	bRaw = AArcEntremonde::IsRaw(GetWorld());
	Pistolero->ApplyTo(Kit); // après la table : son arme fabriquée prend la place du revolver, il garde le tromblon
	bBare = IsBareNow();
	if (bBare) UArcVillage::BareHands(Kit);
	if (bBare && Held.IsValid()) Held->Arm(Kit);
	if (bRaw) for (int32 i = 1; i < Kit.Abilities.Num(); ++i) Kit.Abilities[i] = FArcAbility(); // plus aucun sort, ni ceux des poings
	BaseSpeed = C->Speed;
	SpeedMul = Kit.SpeedMul;
	DamageMul = Kit.DamageMul;
	if (HasAuthority())
	{
		const float Ratio = MaxHealth > 0 ? Health / MaxHealth : 1.f;
		MaxHealth = FMath::RoundToFloat(ArcBalance::HeroLife(C->Health, Level) * ArcJeu::HeroLife * Kit.MaxHealthMul);
		Health = FMath::Clamp(MaxHealth * Ratio, 1.f, MaxHealth);
		MaxResource = C->Resource;
		Resource = FMath::Min(Resource, MaxResource);
		Armor = Kit.Armor;
		bMetal = Kit.bMetal;
		bFireImmune = Kit.bFireImmune;
		bSwimAlways = Kit.bSwimAlways;
		bStormborn = Kit.bStormborn;
	}
	BuildBody(); // l'équipement change aussi l'apparence (arme élémentaire, armure de métal)
}

void AArcHero::BuildBody()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	for (UStaticMeshComponent* P : BodyParts)
	{
		if (P) P->DestroyComponent();
	}
	BodyParts.Reset();
	Tints.Reset();
	if (WeaponPivot) { WeaponPivot->DestroyComponent(); WeaponPivot = nullptr; }
	BuiltClass = ClassId;

	const FArcClassDef* C = ArcData::FindClass(ClassId);
	if (!C) return;
	const FLinearColor Main = C->Color;
	const FLinearColor Trim = Kit.bMetal ? FLinearColor(0.7f, 0.74f, 0.8f) : C->Trim;
	const FLinearColor Skin(0.85f, 0.68f, 0.55f);
	const FLinearColor Dark(0.08f, 0.07f, 0.06f);
	auto P = [&](const TCHAR* S, FVector L, FVector Sc, FRotator R, FLinearColor Col, float G = 0.f)
	{
		UStaticMeshComponent* M = Part(S, L, Sc, R, Col, G);
		BodyParts.Add(M);
		return M;
	};

	// Anneau de joueur au sol : on se repère immédiatement en vue de haut.
	UStaticMeshComponent* Ring = Arc::AddPart(this, Visual, TEXT("Cylinder"), FVector(0, 0, 4), FVector(1.1f, 1.1f, 0.02f), FRotator::ZeroRotator, GetPlayerColor(), 3.f);
	Ring->SetCastShadow(false);
	Ring->SetVisibility(!bRaw); // seul, et souvent en l'air : l'anneau n'aide personne
	BodyParts.Add(Ring);

	if (bRaw && UArcModel::Mesh(TEXT("neutre"), TEXT("corps")) && BuildModel(TEXT("neutre")))
	{
		// sa première arme, avant qu'il ne retrouve son allure
		RegisterTint(Model->WeaponMID, FLinearColor::White, 0.f);
		UMaterialInstanceDynamic* Forged = nullptr;
		TArray<UStaticMeshComponent*> Mine;
		if (!bBare) Mine = Forge->Dress(*Model, Forged);
		for (UStaticMeshComponent* Gear : Mine) BodyParts.Add(Gear);
		if (Forged) RegisterTint(Forged, FLinearColor::White, 0.f);
		// pas de modèle pour elle : celle de sa classe
		UStaticMeshComponent* Hand = Model->Piece(TEXT("bras_d"));
		if (UStaticMesh* First = bBare || Mine.Num() > 0 ? nullptr : UArcModel::Mesh(ClassId.ToString(), TEXT("arme")); First && Hand)
		{
			UStaticMeshComponent* Gear = NewObject<UStaticMeshComponent>(this);
			Gear->SetStaticMesh(First);
			Gear->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Gear->SetupAttachment(Hand);
			Gear->SetMaterial(0, Model->WeaponMID);
			Gear->RegisterComponent();
			BodyParts.Add(Gear);
		}
		return;
	}
	if (BuildModel(*ClassId.ToString())) // le modèle porte le nom de la classe
	{
		// Chaque amélioration ajoute sa pièce, et l'arme prend la forme de son élément.
		bool bElementWeapon = false;
		if (UMaterialInstanceDynamic* Worn = UArcParures::Dress(this, Model, ClassId, Kit, Upgrades, bElementWeapon)) RegisterTint(Worn, FLinearColor::White, 0.f);
		// Pas encore importée ? L'arme ordinaire prend au moins la couleur.
		const EArcElement El = Kit.Abilities.Num() > 0 ? Kit.Abilities[0].Element : EArcElement::None;
		if (!bElementWeapon && El != EArcElement::None) RegisterTint(Model->WeaponMID, FMath::Lerp(FLinearColor::White, Arc::ElementColor(El), 0.6f), 0.6f);
		else RegisterTint(Model->WeaponMID, FLinearColor::White, 0.f);
		if (bBare && ClassId != TEXT("pistolero")) for (const TCHAR* Left : { TEXT("arme"), TEXT("bouclier") }) if (UStaticMeshComponent* Gear = Model->Piece(Left)) Gear->SetVisibility(false, true);
		if (!bBare)
		{
			UMaterialInstanceDynamic* Forged = nullptr;
			const TArray<UStaticMeshComponent*> Mine = Forge->Dress(*Model, Forged);
			for (UStaticMeshComponent* Extra : Mine) BodyParts.Add(Extra);
			if (Forged) RegisterTint(Forged, FLinearColor::White, 0.f);
			Pistolero->KeepForged(Mine);
		}
		Pistolero->ShowGuns(bBare); // son « bouclier » est son chapeau : il le garde, même sans arme
		return;
	}

	// Silhouette commune : jambes, torse, épaules, tête.
	P(TEXT("Cylinder"), FVector(0, -13, 40), FVector(0.22f, 0.22f, 0.8f), FRotator::ZeroRotator, Dark);
	P(TEXT("Cylinder"), FVector(0, 13, 40), FVector(0.22f, 0.22f, 0.8f), FRotator::ZeroRotator, Dark);
	P(TEXT("Cylinder"), FVector(0, 0, 112), FVector(0.62f, 0.62f, 0.75f), FRotator::ZeroRotator, Main);
	P(TEXT("Cube"), FVector(0, 0, 145), FVector(0.4f, 0.8f, 0.18f), FRotator::ZeroRotator, Trim);
	P(TEXT("Sphere"), FVector(0, 0, 170), FVector(0.36f), FRotator::ZeroRotator, Skin);
	P(TEXT("Cylinder"), FVector(0, -36, 118), FVector(0.17f, 0.17f, 0.6f), FRotator(0, 0, 10), Main);
	P(TEXT("Cylinder"), FVector(0, 36, 118), FVector(0.17f, 0.17f, 0.6f), FRotator(0, 0, -10), Main);

	WeaponPivot = NewObject<USceneComponent>(this);
	WeaponPivot->SetupAttachment(Visual);
	WeaponPivot->SetRelativeLocation(FVector(10, 40, 110));
	WeaponPivot->RegisterComponent();

	auto W = [&](const TCHAR* S, FVector L, FVector Sc, FRotator R, FLinearColor Col, float G = 0.f)
	{
		UStaticMeshComponent* M = Arc::AddPart(this, WeaponPivot, S, L, Sc, R, Col, G);
		if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(M->GetMaterial(0))) RegisterTint(MID, Col, G);
		BodyParts.Add(M);
		return M;
	};

	const FLinearColor WeaponGlow = Kit.Abilities.Num() > 0 && Kit.Abilities[0].Element != EArcElement::None ? Arc::ElementColor(Kit.Abilities[0].Element) : FLinearColor(0.75f, 0.75f, 0.8f);
	const float WGlow = Kit.Abilities.Num() > 0 && Kit.Abilities[0].Element != EArcElement::None ? 4.f : 0.3f;

	if (ClassId == TEXT("guerrier"))
	{
		P(TEXT("Sphere"), FVector(0, 0, 178), FVector(0.4f, 0.4f, 0.3f), FRotator::ZeroRotator, Trim);           // casque
		P(TEXT("Cube"), FVector(18, -48, 110), FVector(0.12f, 0.75f, 0.9f), FRotator::ZeroRotator, Trim);       // bouclier
		P(TEXT("Cube"), FVector(22, -48, 110), FVector(0.05f, 0.3f, 0.35f), FRotator::ZeroRotator, Main, 0.5f);
		W(TEXT("Cube"), FVector(45, 0, 0), FVector(1.1f, 0.08f, 0.16f), FRotator::ZeroRotator, WeaponGlow, WGlow); // épée
		W(TEXT("Cube"), FVector(0, 0, 0), FVector(0.06f, 0.35f, 0.08f), FRotator::ZeroRotator, Trim);
	}
	else if (ClassId == TEXT("mage"))
	{
		P(TEXT("Cone"), FVector(0, 0, 210), FVector(0.55f, 0.55f, 0.8f), FRotator(0, 0, 0), Main);              // chapeau pointu
		P(TEXT("Cylinder"), FVector(0, 0, 188), FVector(0.85f, 0.85f, 0.04f), FRotator::ZeroRotator, Main);     // bord
		P(TEXT("Cone"), FVector(0, 0, 60), FVector(0.8f, 0.8f, 1.0f), FRotator::ZeroRotator, Main);              // robe
		W(TEXT("Cylinder"), FVector(0, 0, 20), FVector(0.07f, 0.07f, 1.9f), FRotator::ZeroRotator, FLinearColor(0.3f, 0.2f, 0.12f)); // bâton
		W(TEXT("Sphere"), FVector(0, 0, 118), FVector(0.24f), FRotator::ZeroRotator, Kit.Abilities.Num() > 0 && Kit.Abilities[0].Element != EArcElement::None ? WeaponGlow : FLinearColor(0.7f, 0.5f, 1.f), 10.f);
	}
	else if (ClassId == TEXT("clerc"))
	{
		P(TEXT("Cylinder"), FVector(0, 0, 200), FVector(0.5f, 0.5f, 0.03f), FRotator::ZeroRotator, FLinearColor(1.f, 0.85f, 0.4f), 6.f); // auréole
		P(TEXT("Cone"), FVector(0, 0, 60), FVector(0.75f, 0.75f, 1.0f), FRotator::ZeroRotator, Main);
		P(TEXT("Cube"), FVector(-25, 0, 115), FVector(0.05f, 0.5f, 0.8f), FRotator::ZeroRotator, Trim);         // tabard
		W(TEXT("Cylinder"), FVector(30, 0, 0), FVector(0.07f, 0.07f, 0.7f), FRotator(-90, 0, 0), FLinearColor(0.4f, 0.3f, 0.2f));
		W(TEXT("Sphere"), FVector(65, 0, 0), FVector(0.3f), FRotator::ZeroRotator, WeaponGlow, WGlow + 1.f);   // masse
	}
	else // archer
	{
		P(TEXT("Cone"), FVector(-4, 0, 186), FVector(0.48f, 0.48f, 0.5f), FRotator(-12, 0, 0), Main);            // capuche
		P(TEXT("Cylinder"), FVector(-28, 12, 140), FVector(0.14f, 0.14f, 0.6f), FRotator(20, 0, 0), FLinearColor(0.4f, 0.28f, 0.15f)); // carquois
		W(TEXT("Cylinder"), FVector(10, 0, 40), FVector(0.05f, 0.05f, 0.85f), FRotator(0, 0, -25), FLinearColor(0.45f, 0.3f, 0.15f));
		W(TEXT("Cylinder"), FVector(10, 0, -40), FVector(0.05f, 0.05f, 0.85f), FRotator(0, 0, 25), FLinearColor(0.45f, 0.3f, 0.15f));
		W(TEXT("Cylinder"), FVector(-6, 0, 0), FVector(0.012f, 0.012f, 1.5f), FRotator::ZeroRotator, WeaponGlow, WGlow + 1.f);   // corde
	}
}

void AArcHero::SetClass(FName NewClass)
{
	if (!HasAuthority() || !ArcData::FindClass(NewClass)) return;
	CastLeft = 0.f;
	ClassId = NewClass;
	bClassChosen = true;
	// les améliorations de l'ancienne classe ne s'appliquent plus ; les génériques restent
	const FArcClassDef* C = ArcData::FindClass(NewClass);
	Upgrades.RemoveAll([C](const FName& U) { return ArcData::FindUpgrade(C->Id, U) == nullptr; });
	const AGameStateBase* Base = GetWorld()->GetGameState();
	Spells = ArcData::StartSpells(C->Id, Base && Base->PlayerArray.Num() > 1);
	PerkState.DropStance();
	RebuildKit();
	Health = MaxHealth;
	Resource = MaxResource;
	ReadyAt.Init(0.0, ArcData::NumSlots);
	// niveaux gagnés avant d'avoir choisi, et 3e sort si le niveau le permet déjà
	if (Offers.Num() > 0) { Offers.Reset(); ++PendingLevels; }
	if (Level >= ArcData::ThirdSpellLevel) PendingLevels = FMath::Max(1, PendingLevels);
	// en plein combat (on rejoint la partie), ils attendent la prochaine porte
	const AArcGameState* GS = ArcRules::GS(this);
	const bool bFighting = GS && (GS->Phase == EArcPhase::Fight || GS->Phase == EArcPhase::Boss);
	if (PendingLevels > 0 && !bFighting) { --PendingLevels; RollOffers(); }
	OffersChanged();
}

void AArcHero::DebugWear(const FString& List)
{
	TArray<FString> Ids;
	List.ToLower().ParseIntoArray(Ids, TEXT("+"));
	const auto Knows = [&Ids](const FArcClassDef& C, bool bAll)
	{
		int32 Found = 0;
		for (const FString& Id : Ids)
		{
			const FArcUpgradeDef* U = ArcData::FindUpgrade(C.Id, FName(*Id));
			if (FName(*Id) == C.Id || (U && !U->For.IsNone())) ++Found;
			else if (bAll && Arc::ParseElement(Id) == EArcElement::None) return false;
		}
		return Found > 0;
	};
	// la classe actuelle si elle connaît tout, sinon la première qui convient
	const FArcClassDef* Now = ArcData::FindClass(ClassId);
	if (!Now || !Knows(*Now, true))
	{
		for (const FArcClassDef& C : ArcData::Classes())
		{
			if (Knows(C, true)) { SetClass(C.Id); break; }
		}
	}
	TArray<FName> Hands;
	Upgrades.Reset();
	for (const FString& Id : Ids)
	{
		const FArcUpgradeDef* U = ArcData::FindUpgrade(ClassId, FName(*Id));
		if (U && !U->For.IsNone())
		{
			Upgrades.AddUnique(U->Id);
			if (ArcData::FindSpell(ClassId, U->For) && Hands.Num() < ArcData::MaxSpells) Hands.AddUnique(U->For);
		}
		else if (Arc::ParseElement(Id) != EArcElement::None) BaseElement = Arc::ParseElement(Id);
	}
	if (Hands.Num() > 0) Spells = Hands;
	RebuildKit();
}

void AArcHero::DebugKit(int32 NewLevel)
{
	if (!HasAuthority()) return;
	const TArray<FArcClassDef>& All = ArcData::Classes();
	if (!bClassChosen) SetClass(All[FreeClass(GetWorld(), FMath::RandRange(0, All.Num() - 1), this)].Id);
	const FArcClassDef* C = ArcData::FindClass(ClassId);
	if (!C) return;

	// héros neuf, avec un objet au hasard par emplacement, butin de boss compris
	CastLeft = 0.f;
	XP = 0;
	Level = 1;
	PendingLevels = 0;
	Upgrades.Reset();
	Equipped.Reset();
	Spells = ArcData::StartSpells(C->Id, false);
	BaseElement = EArcElement::None;
	ReadyAt.Init(0.0, ArcData::NumSlots);
	for (EArcItemSlot Slot : { EArcItemSlot::Weapon, EArcItemSlot::Armor, EArcItemSlot::Relic })
	{
		TArray<const FArcItemDef*> Pool;
		for (const FArcItemDef& D : ArcData::Items()) if (D.Slot == Slot) Pool.Add(&D);
		if (Pool.Num() == 0) continue;
		const FArcItemDef* D = Pool[FMath::RandRange(0, Pool.Num() - 1)];
		Equipped.Add(D->Id);
		if (D->BaseElement != EArcElement::None) BaseElement = D->BaseElement;
	}
	Relics->DebugFill(3);
	RebuildKit(); // le tirage des cartes regarde l'objet magique porté

	// les mêmes tirages qu'en jeu, une carte au hasard à chaque niveau
	while (Level < FMath::Clamp(NewLevel, 1, 50))
	{
		++Level;
		RollOffers();
		if (Offers.Num() > 0) TakeOffer(FName(Offers[FMath::RandRange(0, Offers.Num() - 1)]));
	}
	Offers.Reset();
	RebuildKit();
	if (!bDead)
	{
		Health = MaxHealth;
		Resource = MaxResource;
	}
	OffersChanged();
}

void AArcHero::StoreTo(FArcSavedRun& Run) const
{
	Run.ClassId = ClassId;
	Run.Level = Level;
	Run.Spells = Spells;
	Run.Awake = SpellsAwake;
	Run.Camps = CampsDone;
	Run.Element = BaseElement;
	Run.Upgrades = Upgrades;
	Run.Equipped = Equipped;
	Relics->StoreTo(Run);
	Forge->StoreTo(Run);
}

void AArcHero::RestoreFrom(const FArcSavedRun& Run)
{
	const FArcClassDef* C = ArcData::FindClass(Run.ClassId);
	if (!HasAuthority() || !C) return;
	SetClass(C->Id);
	Level = FMath::Max(1, Run.Level);
	XP = 0;
	PendingLevels = PendingWakes = 0;
	CampsDone = Run.Camps;
	Offers.Reset();
	// ce qui n'existe plus dans cette version du jeu est laissé de côté
	TArray<FName> Known;
	for (const FName& Id : Run.Spells) if (Known.Num() < ArcData::MaxSpells && ArcData::FindSpell(C->Id, Id)) Known.AddUnique(Id);
	if (Known.Num() > 0) Spells = Known; // sinon, les sorts de départ
	Upgrades = Run.Upgrades; // la même carte de dégâts peut y être plusieurs fois
	Upgrades.RemoveAll([C](const FName& Id) { return ArcData::FindUpgrade(C->Id, Id) == nullptr; });
	Equipped = Run.Equipped;
	Equipped.RemoveAll([](const FName& Id) { return ArcData::FindItem(Id) == nullptr; });
	BaseElement = Run.Element;
	SpellsAwake = Run.Awake < 0 || Run.Awake >= Spells.Num() ? -1 : Run.Awake;
	Relics->RestoreFrom(Run);
	Forge->RestoreFrom(Run);
	RebuildKit();
	Health = MaxHealth;
	Resource = MaxResource;
	OffersChanged();
}

// ------------------------------------------------------------------------------------------------
// Commandes locales
// ------------------------------------------------------------------------------------------------

void AArcHero::SetMoveTarget(const FVector& Target)
{
	MoveTarget = Target;
	bHasMoveTarget = true;
}

void AArcHero::Zoom(float Delta)
{
	ZoomIn = FMath::Clamp(ZoomIn + Delta * 0.1f, 0.f, 1.f);
}

void AArcHero::UpdateView(float Dt)
{
	RoomView.Update(GetWorld(), { GetActorLocation() }, Dt);
	// la molette rapproche la caméra du héros ; par défaut, on voit toute la salle
	const FVector Me(GetActorLocation().X, GetActorLocation().Y, GetActorLocation().Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	CameraArm->SetWorldLocation(FMath::Lerp(RoomView.Center, Me, ZoomIn));
	CameraArm->SetRelativeRotation(RoomView.Turned());
	CameraArm->TargetArmLength = FMath::Lerp(RoomView.Dist, 1600.f, ZoomIn);
	// la secousse garde sa taille à l'écran, quel que soit le recul
	const float Far = CameraArm->TargetArmLength / 2000.f;
	Camera->SetRelativeLocation(FVector(0.f, ShakeOffset.X * Far, ShakeOffset.Y * Far));
}

float AArcHero::GetCooldownLeft(int32 Slot) const
{
	const double T = Arc::Now(this);
	double R = 0.0;
	if (ReadyAt.IsValidIndex(Slot)) R = FMath::Max(R, ReadyAt[Slot]);
	if (LocalReady.IsValidIndex(Slot)) R = FMath::Max(R, LocalReady[Slot]);
	return FMath::Max(0.f, float(R - T));
}

void AArcHero::FaceTowards(const FVector& Point)
{
	FVector D = Point - GetActorLocation();
	D.Z = 0;
	if (D.SizeSquared() > 1.f) SetActorRotation(FRotator(0, D.Rotation().Yaw, 0));
}

bool AArcHero::TryCast(int32 Slot)
{
	if (!Kit.Abilities.IsValidIndex(Slot) || !Kit.Abilities[Slot].IsValid()) return false;
	if (!CanAct() || NeedsClassChoice() || IsCasting() || (bJump && bJumpUsed)) return false;
	const FArcAbility& A = Kit.Abilities[Slot];
	if (GetCooldownLeft(Slot) > 0.f) return false;
	if (!CanPay(A)) return false;
	const float Rest = A.Cooldown * UArcMusic::Pace(*this, Slot);
	LearnedNow |= 1u << (Slot == 0 ? ArcConfort::Attack : ArcConfort::Spell);
	LocalReady[Slot] = Arc::Now(this) + Pistolero->Wait(Slot, Rest); // dernière balle : le temps de recharger en plus
	if (!HasAuthority()) Pistolero->Fired(Slot, Rest);
	if (bAutoAim) AutoAimFor(A);
	FVector Aim = AimPoint;
	AArcCharacterBase* AimTarget = AssistAim(A, Aim);
	if (A.Form != EArcForm::Chord) FaceTowards(Aim);
	if (A.Form == EArcForm::Melee || A.Form == EArcForm::Dash || A.Form == EArcForm::Leap || (Slot == 0 && A.Form != EArcForm::Chord)) bHasMoveTarget = false;
	if (!HasAuthority()) BeginCast(Slot, Aim, AimTarget);
	ServerCast(Slot, Aim, AimTarget);
	return true;
}

void AArcHero::TryHop(int32 Slot)
{
	// Attaque pressée pendant une roulade : elle devient un bond, et le coup part en saut. Jamais avec l'attaque tenue ou
	// automatique : la roulade doit rester une esquive.
	if (GetWorld()->GetTimeSeconds() > RollUntil || bJump || !CanAct() || NeedsClassChoice() || IsCasting()) return;
	if (!Kit.Abilities.IsValidIndex(Slot) || !Kit.Abilities[Slot].IsValid()) return;
	const FArcAbility& A = Kit.Abilities[Slot];
	if (Slot != 0 && A.Form != EArcForm::Melee && A.Form != EArcForm::Projectile) return;
	if (GetCooldownLeft(Slot) > 0.f || !CanPay(A)) return;

	const FVector Me = GetActorLocation();
	FVector D = DashDir;
	float Dist = 240.f;
	if (A.Form == EArcForm::Melee)
	{
		if (bAutoAim) AutoAimFor(A);
		FVector Aim = AimPoint;
		if (const AArcCharacterBase* Target = AssistAim(A, Aim))
		{
			const FVector To = Target->GetActorLocation() - Me;
			D = To.GetSafeNormal2D();
			Dist = FMath::Clamp(float(To.Size2D()) - A.Range * 0.6f, 0.f, HopMax);
		}
	}
	// ni dans l'eau ni dans le vide : il bondit alors sur place
	const FVector Land = Me + D * (Dist + 60.f);
	if (AArcWater::FindAt(GetWorld(), Land) || FMath::Abs(ArcRules::FloorZ(GetWorld(), Land) - GetFeetZ()) > 60.f) Dist = 0.f;
	StartJump(D, Dist);
	if (!HasAuthority()) ServerHop(D, Dist);
	else ++JumpCounter;
	BufferedSlot = Slot; // un appui très court ne doit pas donner un bond sans coup
	BufferedUntil = GetWorld()->GetTimeSeconds() + 0.2;
}

void AArcHero::SetAttackHeld(bool bHeld)
{
	if (bHeld && !bAttackHeld && !Guard->IsWanted()) TryHop(0);
	bAttackHeld = bHeld;
}

void AArcHero::ServerHop_Implementation(FVector Dir, float Dist)
{
	if (!CanAct() || Dir.ContainsNaN() || !FMath::IsFinite(Dist) || GetWorld()->GetTimeSeconds() > RollUntil + 0.3) return;
	StartJump(Dir, FMath::Clamp(Dist, 0.f, HopMax));
	++JumpCounter;
}

void AArcHero::RequestCast(int32 Slot)
{
	if (Pistolero->Detonate(Slot)) return;
	TryHop(Slot);
	if (TryCast(Slot))
	{
		BufferedSlot = INDEX_NONE;
		return;
	}
	// pas prêt, ou pas assez de mana : la case du sort le dit d'un petit geste, sans bruit ni texte
	if (Slot != 0 && Kit.Abilities.IsValidIndex(Slot) && Kit.Abilities[Slot].IsValid() && CanAct() && !IsCasting() && (GetCooldownLeft(Slot) > 0.22f || !CanPay(Kit.Abilities[Slot])))
	{
		RefusedSlot = Slot;
		RefusedAt = GetWorld()->GetTimeSeconds();
	}
	// touche pressée un poil trop tôt : on la garde au lieu de l'ignorer
	BufferedSlot = Slot;
	BufferedUntil = GetWorld()->GetTimeSeconds() + 0.22 + FMath::Max(0.f, CastLeft);
}

AArcCharacterBase* AArcHero::AssistAim(const FArcAbility& A, FVector& InOutAim)
{
	LastCorrectionDeg = 0.f;
	if (FArcAbility E; A.Form == EArcForm::Echo) return Music->Echoed(A, E) ? AssistAim(E, InOutAim) : nullptr;
	const bool bMelee = A.Form == EArcForm::Melee || A.Form == EArcForm::Cone;
	if (!ArcAim::Enabled() || !(bMelee || A.Form == EArcForm::Projectile || A.Form == EArcForm::Chain || A.Form == EArcForm::Drain || A.Form == EArcForm::Hook)) return nullptr;

	FArcAimQuery Q;
	Q.Origin = GetActorLocation() + FVector(0, 0, 25.f);
	Q.AimPoint = AimPoint;
	Q.bHasRay = bAimRay;
	Q.RayOrigin = AimRayO;
	Q.RayDir = AimRayD;
	Q.Speed = A.Form == EArcForm::Projectile ? A.Speed : 0.f;
	Q.Range = A.Form == EArcForm::Projectile ? FMath::Min(2500.f, A.Speed * A.Life) : A.Range + (A.Form == EArcForm::Melee ? 160.f : 0.f);
	const double T = GetWorld()->GetTimeSeconds();

	TArray<FArcAimTarget> Targets;
	TArray<AArcCharacterBase*> Who;
	FCollisionQueryParams P(SCENE_QUERY_STAT(ArcAimLos), false, this);
	const FCollisionObjectQueryParams O(ECC_WorldStatic);
	for (AArcCharacterBase* C : UArcRoster::Characters(GetWorld()))
	{
		if (C->IsDead() || !IsEnemyOf(C)) continue;
		const FVector L = C->GetActorLocation();
		if (FVector::Dist2D(L, Q.Origin) > Q.Range + 100.f || (FMath::Abs(L.Z - Q.Origin.Z) > (bMelee ? 220.f : 450.f) && (bMelee || !C->IsOutboard()))) continue; // le dragon en vol reste hors d'atteinte
		if (!C->IsOutboard() && GetWorld()->LineTraceTestByObjectType(Q.Origin, L, O, P)) continue; // derrière un mur
		FArcAimTarget E;
		E.Id = Who.Num();
		E.Pos = L;
		E.Vel = C->GetVelocity();
		E.Radius = C->GetSimpleCollisionRadius();
		E.HalfHeight = C->GetSimpleCollisionHalfHeight();
		if (C == StickyTarget.Get() && T < StickyUntil) Q.StickyId = E.Id;
		Targets.Add(E);
		Who.Add(C);
	}

	const FArcAimTuning Tuning = bMelee ? ArcAim::MeleeTuning(!bAimRay) : ArcAim::ProjectileTuning(!bAimRay);
	const FArcAimResult R = ArcAim::Solve(Q, Targets, Tuning);
	if (!Who.IsValidIndex(R.TargetId)) return nullptr;
	AArcCharacterBase* C = Who[R.TargetId];
	StickyTarget = C;
	StickyUntil = T + 1.0;
	LastCorrectionDeg = R.CorrectionDeg;
	if (A.Form == EArcForm::Chain) InOutAim = C->GetActorLocation();
	else InOutAim = GetActorLocation() + R.Dir * FMath::Max(100.f, FVector::Dist2D(C->GetActorLocation(), GetActorLocation()));
	return C;
}

// ------------------------------------------------------------------------------------------------
// Visée et sorts automatiques (manette)
// ------------------------------------------------------------------------------------------------

void AArcHero::SetPadAssist(bool bAim, bool bCast)
{
	bAutoAim = bAim;
	bAutoCast = bAim && bCast;
	if (!bAutoAim) AutoTarget = nullptr;
}

FVector AArcHero::StickOrForward() const
{
	const FVector S(StickMove.Y, StickMove.X, 0.f); // déjà ramené au monde
	return S.SizeSquared() > 0.04f ? S.GetSafeNormal() : GetActorForwardVector().GetSafeNormal2D();
}

float AArcHero::AutoReach(const FArcAbility& A) const
{
	if (FArcAbility E; A.Form == EArcForm::Echo) return Music->Echoed(A, E) ? AutoReach(E) : 0.f;
	constexpr float OnScreen = 1400.f; // plus loin, on tirerait sur des ennemis qu'on ne voit pas
	if (A.Perk.bOrbit) return 420.f;       // ces deux-là restent autour du héros
	if (A.Perk.bFollow) return A.Radius;
	switch (A.Form)
	{
	case EArcForm::Melee: return A.Range + 160.f; // le petit pas vers la cible compte dans l'allonge
	case EArcForm::Projectile: return FMath::Min(OnScreen, A.Speed * A.Life);
	case EArcForm::Nova: return A.Radius;
	case EArcForm::Stance: return (A.Perk.bBless || A.Perk.Drunk > 0.f) && Kit.Abilities.IsValidIndex(0) ? Kit.Abilities[0].Range + 160.f : A.Radius;
	case EArcForm::Raise: case EArcForm::Sacrifice: return 1100.f;
	case EArcForm::Fly: return 500.f;
	case EArcForm::BackLeap: return 500.f;
	case EArcForm::Heal:
	case EArcForm::Chord: return 0.f;
	default: return FMath::Min(OnScreen, A.Range);
	}
}

AArcCharacterBase* AArcHero::FindAutoTarget(const FArcAbility& A) const
{
	if (FArcAbility E; A.Form == EArcForm::Echo) return Music->Echoed(A, E) ? FindAutoTarget(E) : nullptr;
	const float Reach = AutoReach(A);
	if (Reach <= 0.f) return nullptr;
	const bool bClose = A.Form == EArcForm::Melee || A.Form == EArcForm::Cone || A.Form == EArcForm::Nova || A.Form == EArcForm::Dash || A.Form == EArcForm::Stance;
	const FVector From = GetActorLocation() + FVector(0, 0, 25.f);
	const FVector Push(StickMove.Y, StickMove.X, 0.f);
	const FCollisionQueryParams P(SCENE_QUERY_STAT(ArcAutoLos), false, this);
	const FCollisionObjectQueryParams O(ECC_WorldStatic);
	AArcCharacterBase* Best = nullptr;
	float BestScore = MAX_flt;
	for (AArcCharacterBase* C : UArcRoster::Characters(GetWorld()))
	{
		if (C->IsDead() || !IsEnemyOf(C) || !C->IsWorthTargeting()) continue;
		const FVector L = C->GetActorLocation();
		const float Gap = FMath::Max(0.f, float(FVector::Dist2D(L, From)) - C->GetSimpleCollisionRadius()); // un boss est large
		if (Gap > Reach || (FMath::Abs(L.Z - From.Z) > (bClose ? 220.f : 450.f) && (bClose || !C->IsOutboard()))) continue;
		if (A.Form == EArcForm::Dash && C->IsOutboard()) continue; // il se jetterait contre la rambarde
		// le plus proche d'abord ; le stick départage, et on garde sa cible plutôt que d'hésiter entre deux ennemis
		float Score = Gap - 250.f * FMath::Max(0.f, float(FVector::DotProduct(Push, (L - From).GetSafeNormal2D())));
		if (C == AutoTarget.Get()) Score -= 150.f;
		if (A.Perk.Execute > 0.f && C->GetHealthPct() <= A.Perk.ExecuteAt) Score -= 500.f; // le coup de grâce cherche un blessé
		if (Score >= BestScore) continue;
		if (!C->bBoss && !C->IsOutboard() && GetWorld()->LineTraceTestByObjectType(From, L, O, P)) continue; // derrière un mur
		BestScore = Score;
		Best = C;
	}
	return Best;
}

AArcCharacterBase* AArcHero::FindHurtAlly(float Radius) const
{
	AArcCharacterBase* Best = nullptr;
	float Low = 0.7f;
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), GetActorLocation(), Radius, 400.f))
	{
		if (C->IsDead() || C->IsServant() || IsEnemyOf(C) || !C->IsWorthTargeting() || C->GetHealthPct() >= Low) continue;
		Low = C->GetHealthPct();
		Best = C;
	}
	return Best;
}

AArcCharacterBase* AArcHero::AutoAimFor(const FArcAbility& A)
{
	if (FArcAbility E; A.Form == EArcForm::Echo && Music->Echoed(A, E)) return AutoAimFor(E);
	const FVector Loc = GetActorLocation();
	const FVector Dir = StickOrForward();
	const bool bPushed = StickMove.Size() > 0.2f;
	bAimRay = false;
	// sans cible : devant soi, ou là où pousse le stick
	const float Far = A.Range > 0.f && A.Form != EArcForm::Melee ? FMath::Min(A.Range, 900.f) : 900.f;
	AimPoint = Loc + Dir * Far - FVector(0, 0, 90.f);

	if (A.Form == EArcForm::Zone && A.Heal > 0.f)
	{
		if (const AArcCharacterBase* Ally = FindHurtAlly(AutoReach(A)))
		{
			AimPoint = FVector(Ally->GetActorLocation().X, Ally->GetActorLocation().Y, Ally->GetFeetZ());
			return nullptr;
		}
	}
	if (A.Form == EArcForm::Blink && bPushed) return nullptr; // se téléporter sert surtout à aller où l'on veut

	AArcCharacterBase* C = FindAutoTarget(A);
	if (!C && Kit.Abilities.IsValidIndex(0) && A.Id == Kit.Abilities[0].Id)
	{
		// personne à frapper : l'attaque de base vise la caisse ou le vase d'à côté, du côté où pousse le stick
		if (const AArcCasse* Box = AArcCasse::Nearest(GetWorld(), Loc, A.Form == EArcForm::Melee ? A.Range : FMath::Min(AutoReach(A), 500.f), bPushed ? Dir : FVector::ZeroVector))
		{
			AimPoint = Box->GetActorLocation();
			return nullptr;
		}
	}
	if (!C) return nullptr;
	const FVector L = C->GetActorLocation();
	// une charge vers l'arrière est une fuite : on suit le stick
	if (A.Form == EArcForm::Dash && bPushed && FVector::DotProduct(Dir, (L - Loc).GetSafeNormal2D()) < 0.f) return nullptr;
	AimPoint = FVector(L.X, L.Y, C->GetFeetZ());
	if (A.Form == EArcForm::Bomb) AimPoint += C->GetVelocity().GetClampedToMaxSize2D(400.f) * (A.GetWindup() + 0.4f);
	if (A.Form == EArcForm::Zone) AimPoint += C->GetVelocity().GetClampedToMaxSize2D(400.f) * (A.GetWindup() + 0.2f); // là où il sera
	return C;
}

void AArcHero::TickAutoAim()
{
	if (!bAutoAim || !Kit.Abilities.IsValidIndex(0)) return;
	const double T = GetWorld()->GetTimeSeconds();
	AArcCharacterBase* C = AutoTarget.Get();
	if (T >= NextAutoLook || (C && C->IsDead()))
	{
		NextAutoLook = T + 0.1;
		C = FindAutoTarget(Kit.Abilities[0]);
		AutoTarget = C;
	}
	AimPoint = C ? FVector(C->GetActorLocation().X, C->GetActorLocation().Y, C->GetFeetZ())
		: GetActorLocation() + StickOrForward() * 900.f - FVector(0, 0, 90.f);
	bAimRay = false;
}

bool AArcHero::IsSafeMove(const FVector& To) const
{
	const FVector From = GetActorLocation();
	FVector D = To - From;
	D.Z = 0.f;
	float Len = D.Size();
	if (Len < 1.f) return true;
	D /= Len;
	FHitResult Wall;
	const FCollisionQueryParams P(SCENE_QUERY_STAT(ArcAutoMove), false, this);
	if (GetWorld()->LineTraceSingleByObjectType(Wall, From, From + D * Len, FCollisionObjectQueryParams(ECC_WorldStatic), P))
	{
		Len = FMath::Max(0.f, Wall.Distance - 60.f); // un mur arrête la course
	}
	for (float S = FMath::Min(200.f, Len); ; S = FMath::Min(S + 200.f, Len))
	{
		if (FMath::Abs(ArcRules::FloorZ(GetWorld(), From + D * S, 60.f) - GetFeetZ()) > 90.f) return false;
		if (S >= Len) break;
	}
	return AArcWater::FindAt(GetWorld(), From + D * Len) == nullptr;
}

bool AArcHero::WantsCast(const FArcAbility& A)
{
	if (FArcAbility E; A.Form == EArcForm::Echo) return Music->Echoed(A, E) && WantsCast(E);
	const FVector Loc = GetActorLocation();
	if (A.LifeCost > 0.f && GetHealthPct() < 0.35f + A.LifeCost) return false; // il garde de quoi survivre
	switch (A.Form)
	{
	case EArcForm::Raise: case EArcForm::Sacrifice: case EArcForm::Fly: case EArcForm::Devour:
		if (!Necro->Wants(A)) return false;
		AutoAimFor(A);
		return true;
	case EArcForm::Heal:
		return FindHurtAlly(A.Radius) != nullptr;
	case EArcForm::Zone:
		if (A.Heal > 0.f && FindHurtAlly(AutoReach(A))) return true;
		return FindAutoTarget(A) != nullptr;
	case EArcForm::Dash:
	{
		if (!AutoAimFor(A)) return false;
		return IsSafeMove(Loc + (AimPoint - Loc).GetSafeNormal2D() * A.Range); // la charge va toujours au bout de sa portée
	}
	case EArcForm::Blink:
	{
		// seulement quand un ennemi est au contact
		const AArcCharacterBase* C = FindAutoTarget(A);
		if (!C || FVector::Dist2D(C->GetActorLocation(), Loc) > A.Radius) return false;
		AutoAimFor(A);
		return IsSafeMove(AimPoint);
	}
	case EArcForm::Leap:
		return AutoAimFor(A) && IsSafeMove(AimPoint);
	case EArcForm::Hook:
	{
		// un ennemi déjà au contact n'a pas besoin d'être ramené
		const AArcCharacterBase* C = AutoAimFor(A);
		return C && FVector::Dist2D(C->GetActorLocation(), Loc) - C->GetSimpleCollisionRadius() > 330.f;
	}
	case EArcForm::Spirit:
		return FindAutoTarget(A) || (A.Heal > 0.f && FindHurtAlly(A.Range));
	case EArcForm::BackLeap:
		return AutoAimFor(A) && IsSafeMove(Loc - (AimPoint - Loc).GetSafeNormal2D() * 700.f);
	case EArcForm::Cone:
		// le grand coup de tromblon l'envoie en arrière : ni dans l'eau ni dans le vide
		return AutoAimFor(A) && (A.Perk.Recoil <= 0.f || IsSafeMove(Loc - (AimPoint - Loc).GetSafeNormal2D() * 700.f));
	default:
		return FindAutoTarget(A) != nullptr;
	}
}

void AArcHero::TickAutoCast()
{
	if (!bAutoCast || Guard->IsWanted() || IsCasting() || DashLeft > 0.f || BufferedSlot != INDEX_NONE || !CanAct() || NeedsClassChoice()) return;
	const double T = GetWorld()->GetTimeSeconds();
	if (T < NextAutoThink) return;
	NextAutoThink = T + 0.1;
	if (Pistolero->AutoDetonate()) return;
	if (T >= NextAutoSpell)
	{
		// chacun son tour : on repart du sort qui suit le dernier lancé
		constexpr int32 NumSpellSlots = ArcData::NumSlots - 1; // la relique compte aussi
		for (int32 k = 0; k < NumSpellSlots; ++k)
		{
			const int32 Slot = 1 + (LastAutoSlot + k) % NumSpellSlots;
			if (!Kit.Abilities.IsValidIndex(Slot) || !Kit.Abilities[Slot].IsValid()) continue;
			const FArcAbility& A = Kit.Abilities[Slot];
			if (GetCooldownLeft(Slot) > 0.f || !CanPay(A) || !WantsCast(A) || !TryCast(Slot)) continue;
			LastAutoSlot = Slot;
			NextAutoSpell = T + 0.7;
			return;
		}
	}
	if (Music->WantsChord())
	{
		TryCast(0);
		return;
	}
	const AArcCharacterBase* C = AutoTarget.Get();
	if (!C || C->IsDead()) return;
	// frapper ralentit : si le joueur s'éloigne de l'ennemi, on le laisse courir
	const FVector Push(StickMove.Y, StickMove.X, 0.f);
	if (FVector::DotProduct(Push, (C->GetActorLocation() - GetActorLocation()).GetSafeNormal2D()) < -0.3f) return;
	TryCast(0);
}

void AArcHero::MeleeStep(const FArcAbility& A, const AArcCharacterBase* AimTarget)
{
	if (!AimTarget || DashLeft > 0.f || !GetCharacterMovement()->IsMovingOnGround()) return;
	const FVector D = AimTarget->GetActorLocation() - GetActorLocation();
	const float Gap = D.Size2D() - A.Range * 0.8f;
	if (Gap < 15.f || Gap > 230.f || FMath::Abs(AimTarget->GetFeetZ() - GetFeetZ()) > 60.f || AimTarget->IsInWater()) return;
	const float Step = FMath::Min(Gap, 130.f);
	// jamais de pas dans le vide ni dans l'eau
	const FVector To = GetActorLocation() + D.GetSafeNormal2D() * (Step + 60.f);
	if (AArcWater::FindAt(GetWorld(), To) || FMath::Abs(ArcRules::FloorZ(GetWorld(), To) - GetFeetZ()) > 60.f) return;
	StartDash(D, Step / 0.1f, 0.1f);
}

void AArcHero::OnDealtHit(AArcCharacterBase* Victim, const FArcHit& Hit, float Amount, bool bKilled)
{
	if (Hit.bProjectile || (bBotAim && Hit.bHeavy)) ++ShotsLanded;
	ClientHitFeedback(Hit.bHeavy, bKilled);
	if (const FArcAbility* A = ArcPerks::Current(); A && A->Leech > 0.f) Heal(Amount * A->Leech, false);
	ArcPerks::OnHit(*this, Victim, bKilled);
	if (const FArcAbility* A = ArcPerks::Current(); A && Victim && UArcForge::IsForged(A->Id)) Forge->Struck(*Victim);
	Relics->OnDealtHit(Victim, Hit, Amount, bKilled);
}

void AArcHero::ClientHitFeedback_Implementation(bool bHeavy, bool bKilled)
{
	const float Add = bKilled ? 0.34f : (bHeavy ? 0.26f : 0.15f);
	Trauma = FMath::Min(0.7f, FMath::Max(Trauma, Add) + Add * 0.25f);
	// la hauteur varie un peu : cent coups d'affilée ne sonnent pas comme une machine
	const float Pitch = FMath::FRandRange(0.92f, 1.08f);
	ArcConfort::Buzz(Cast<AArcPlayerController>(GetController()), bKilled ? ArcConfort::BuzzKill : bHeavy ? ArcConfort::BuzzHeavy : ArcConfort::BuzzHit);
	ArcSound::Play2D(this, bKilled ? EArcSfx::Kill : (bHeavy ? EArcSfx::HitHeavy : EArcSfx::Hit), bKilled ? 0.6f : 0.45f, Pitch);
}

void AArcHero::UpdateShake(float Dt)
{
	// Soûl : l'image glisse tout doucement, sans jamais tourner. Se réduit ou se coupe dans les options.
	ShakeOffset = FVector2D::ZeroVector;
	DrunkSway = ArcSoul::Fade(DrunkSway, IsDrunk() && !IsDead(), Dt);
	if (DrunkSway > 0.f)
	{
		const UArcMenu* Menu = UArcMenu::Get(this);
		const ArcSoul::FSway S = ArcSoul::SwayAt(GetWorld()->GetTimeSeconds(), DrunkSway * DrunkScreen() * (Menu ? Menu->DrunkScale() : 1.f));
		ShakeOffset = FVector2D(S.X, S.Y);
	}
	if (Trauma <= 0.f) return;
	Trauma = FMath::Max(0.f, Trauma - 2.4f * Dt);
	const float K = Trauma * Trauma * 60.f * CVarArcShake.GetValueOnGameThread() * ArcConfort::Now().ShakeScale(); // cm, vu à 20 m : quelques pixels
	const float T = GetWorld()->GetTimeSeconds();
	ShakeOffset += FVector2D(K * FMath::PerlinNoise1D(T * 28.f), K * FMath::PerlinNoise1D(T * 28.f + 57.3f));
}

void AArcHero::TryDodge()
{
	if (!CanAct()) return;
	const double T = GetWorld()->GetTimeSeconds();
	if (T < DodgeReady) return;
	DodgeReady = T + 1.1 * Relics->DodgeDelayMul();
	LearnedNow |= 1u << ArcConfort::Dodge;
	FVector D = GetLastMovementInputVector();
	D.Z = 0;
	if (JumpOff(D.GetSafeNormal())) return; // seulement si le joueur pousse vers le vide, jamais d'après la visée
	if (D.SizeSquared() < 0.01f)
	{
		D = AimPoint - GetActorLocation();
		D.Z = 0;
		// stick au repos et ennemi tout près : on s'écarte de lui au lieu de rouler dedans
		if (GetAutoTarget() && D.Size() < 600.f) D = -D;
	}
	D = D.GetSafeNormal();
	if (D.IsNearlyZero()) D = GetActorForwardVector();
	bHasMoveTarget = false;
	const FVector Me = GetActorLocation();
	if (const float Dist = ArcJump::Reach(AArcArena::Plan(), { float(Me.X), float(Me.Y) }, { float(D.X), float(D.Y) }); Dist > 0.f)
	{
		StartJump(D, Dist);
		ArcSound::Cue(this, TEXT("roulade"), Me);
		if (!HasAuthority()) ServerJump(D, Dist);
		else ServerJump_Implementation(D, Dist);
		return;
	}
	CancelCast();
	StartDash(D, DodgeRange / DodgeTime, DodgeTime);
	RollUntil = T + DodgeTime + 0.12; // un appui un peu tardif compte encore
	ArcSound::Cue(this, TEXT("roulade"), GetActorLocation());
	ServerDodge(D);
}

void AArcHero::ChooseOffer(int32 Index)
{
	if (Offers.IsValidIndex(Index)) ServerChooseOffer(Index);
}

void AArcHero::ChooseClass(int32 Index)
{
	const TArray<FArcClassDef>& C = ArcData::Classes();
	if (C.IsValidIndex(Index)) ServerChooseClass(C[Index].Id);
}

const AArcHero* AArcHero::ClassTakenBy(const UWorld* W, FName Class, const AArcHero* For)
{
	const AArcHero* Holder = nullptr;
	TSet<FName> Taken;
	for (TActorIterator<AArcHero> It(W); It; ++It)
	{
		if (*It == For || It->NeedsClassChoice()) continue;
		Taken.Add(It->ClassId);
		if (It->ClassId == Class) Holder = *It;
	}
	return Taken.Num() < ArcDeblocage::NumOpen(W) ? Holder : nullptr;
}

int32 AArcHero::FreeClass(const UWorld* W, int32 From, const AArcHero* For)
{
	const TArray<FArcClassDef>& C = ArcData::Classes();
	for (int32 i = 0; i < C.Num(); ++i)
	{
		const int32 At = (From + i) % C.Num();
		if (ArcDeblocage::IsOpen(W, C[At].Id) && !ClassTakenBy(W, C[At].Id, For)) return At;
	}
	return 0;
}

bool AArcHero::CanReleaseClass() const
{
	const AArcGameState* GS = GetWorld()->GetGameState<AArcGameState>();
	if (!bClassChosen || Level > 1 || !GS || GS->Round > 0) return false;
	for (TActorIterator<AArcHero> It(GetWorld()); It; ++It) if (*It != this && It->NeedsClassChoice()) return true;
	return false;
}

void AArcHero::ReleaseClass()
{
	if (CanReleaseClass()) ServerReleaseClass();
}

void AArcHero::ServerReleaseClass_Implementation()
{
	if (!CanReleaseClass()) return;
	bClassChosen = false;
	OffersChanged();
}

void AArcHero::ServerChooseClass_Implementation(FName NewClass)
{
	// deux joueurs au même instant : l'hôte sert le premier arrivé, l'autre voit la carte se verrouiller et choisit encore
	if (ClassTakenBy(GetWorld(), NewClass, this) || !ArcDeblocage::IsOpen(GetWorld(), NewClass)) return;
	SetClass(NewClass);
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		if (const FArcClassDef* C = ArcData::FindClass(NewClass))
		{
			GS->MulticastFeed(FString::Printf(TEXT("%s joue %s"), *GetDisplayName(), *C->Name), GetPlayerColor());
		}
	}
}

FVector AArcHero::DynamiteGoal() const
{
	const bool bSteering = StickMove.Size() > 0.2f;
	const FVector Aim = bAutoAim ? GetActorLocation() + StickOrForward() * ArcDyna::Range * 0.8f : AimPoint;
	return AArcDynamite::GoalFor(*this, Aim, bAutoAim, bSteering, GetAutoTarget());
}

bool AArcHero::KickDynamite()
{
	if (IsDead() || !CanAct()) return false;
	AArcDynamite* D = AArcDynamite::Near(*this);
	if (!D) return false;
	ServerKick(D, DynamiteGoal());
	return true;
}

bool AArcHero::PullTrainLever()
{
	if (IsDead() || !CanAct() || !UArcTrain::AtLever(*this)) return false;
	ServerPullLever();
	return true;
}

void AArcHero::ServerPullLever_Implementation()
{
	AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	if (!G || IsDead() || !UArcTrain::AtLever(*this) || Arc::Now(this) - G->TrainOrder.T0 < 0.8) return; // deux joueurs en même temps : un seul cran
	const EArcTrainNotch To = UArcTrain::Next(G->TrainOrder.Notch);
	UArcTrain::Order(GetWorld(), To);
	G->MulticastFeed(FString::Printf(TEXT("Le train : %s"), UArcTrain::Verb(To)), FLinearColor(1.f, 0.8f, 0.35f));
}

AArcBricole* AArcHero::GetHeld() const { return Held.Get(); }

bool AArcHero::UseBricole()
{
	AArcBricole* Item = nullptr;
	if (AArcBricole::What(*this, Item) == EArcBricoleGeste::Rien) return false;
	ServerBricole(Item, DynamiteGoal());
	return true;
}

void AArcHero::ServerBricole_Implementation(AArcBricole* Item, FVector Goal)
{
	if (Item) Item->Use(*this, Goal);
}

void AArcHero::SetHeld(AArcBricole* New, const AArcBricole* Was)
{
	if (!New && Held.Get() != Was) return; // il a déjà autre chose en main
	Held = New;
	if (!bBare || !Kit.Abilities.IsValidIndex(0)) return;
	UArcVillage::BareHands(Kit); // garde la force gagnée
	if (New) New->Arm(Kit);
}

bool AArcHero::TryVillageAct()
{
	if (!CanAct() || IsChoosing()) return false;
	if (AArcTrappe::Press(*this)) return true; // une trappe, ou l'échelle d'une cave
	if (AArcPrison::Press(*this)) return true; // la même chose, sur la grande carte
	if (UArcOuest::AtTrail(*this)) // seul et hors ligne, comme toute la grande carte
	{
		if (AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>()) GM->TakeTrail();
		return true;
	}
	if (UArcVillage::CellNear(*this) < 0 && !UArcVillage::AtBar(*this)) return false;
	ServerVillageAct();
	return true;
}

void AArcHero::ServerVillageAct_Implementation()
{
	const int32 Cell = UArcVillage::CellNear(*this);
	AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>();
	if (GM && Cell >= 0) GM->OpenCell(Cell);
	else if (GM && UArcVillage::AtBar(*this)) GM->OrderBeer(this);
}

void AArcHero::ServerKick_Implementation(AArcDynamite* D, FVector Goal)
{
	if (D) D->Kick(*this, Goal);
}

void AArcHero::ServerDodge_Implementation(FVector Dir)
{
	if (!CanAct()) return;
	CancelCast();
	StartDash(Dir.GetSafeNormal2D(), DodgeRange / DodgeTime, DodgeTime);
	RollUntil = GetWorld()->GetTimeSeconds() + DodgeTime + 0.12;
	InvulnUntil = RollSafe = Arc::Now(this) + 0.3;
	bRollPaid = false;
	Relics->OnDodge(Dir);
}

void AArcHero::ServerJump_Implementation(FVector Dir, float Dist)
{
	if (!CanAct() || Dir.ContainsNaN() || !FMath::IsFinite(Dist)) return;
	if (!IsLocallyControlled()) StartJump(Dir, FMath::Clamp(Dist, ArcJump::Shortest, ArcJump::Longest));
	++JumpCounter;
	InvulnUntil = RollSafe = Arc::Now(this) + 0.3; // comme une roulade
	bRollPaid = false;
	Relics->OnDodge(Dir);
}

void AArcHero::OnRep_Jump()
{
	if (IsLocallyControlled()) return; // il a déjà sauté
	// la position vient du serveur : ici, seulement le geste
	bJump = true;
	JumpLeft = ArcJump::Time;
	JumpHold = JumpHeld = 0.f;
	bJumpUsed = false;
	++JumpSerial;
	if (IsCasting() && !bAirCast && CastLeft == CastWindup) BeginCast(PreparedSlot, CastAim, nullptr); // le sort est arrivé avant le saut, dans le même message
}

void AArcHero::StartJump(const FVector& Dir, float Dist)
{
	StartDash(Dir, Dist / ArcJump::Time, ArcJump::Time);
	bJump = true;
	JumpLeft = ArcJump::Time;
	JumpHold = JumpHeld = 0.f;
	bJumpUsed = false;
	++JumpSerial;
	if (UPrimitiveComponent* Low = AArcArena::PostBarrier(GetWorld())) GetCapsuleComponent()->IgnoreComponentWhenMoving(Low, true);
	GetCharacterMovement()->SetMovementMode(MOVE_Falling); // sinon la marche le garderait au sol
}

bool AArcHero::IsOverboard() const
{
	return Plongeon.At > 0.0 && !IsDead() && AArcArena::IsTrain() && Arc::Now(this) < Plongeon.At + ArcChute::Total;
}

bool AArcHero::PlanJumpOff(const FVector& Dir, FArcPlongeon& Out) const
{
	if (!AArcArena::IsTrain() || !CanAct() || bJump || Necro->IsFlying() || !GetCharacterMovement()->IsMovingOnGround()) return false;
	const FVector Me = GetActorLocation();
	const ArcChute::FSide S = ArcChute::Leaves(float(Me.X), float(Me.Y), float(Dir.X), float(Dir.Y), AArcArena::AtQuay());
	if (!S.Any()) return false;
	Out.At = Arc::Now(this);
	Out.Side = FVector2D(S.X, S.Y);
	Out.Floor = ArcChute::FloorFor(UArcTrain::Drive(this), Out.At, float(Me.X), float(Me.Y), GetFeetZ(), S);
	return true;
}

bool AArcHero::JumpOff(const FVector& Dir)
{
	FArcPlongeon P;
	if (!PlanJumpOff(Dir, P)) return false;
	Plongeon = P;
	if (!HasAuthority()) ServerJumpOff(P); // tout de suite chez lui ; le serveur garde la même heure
	TickOverboard();
	return true;
}

void AArcHero::ServerJumpOff_Implementation(FArcPlongeon Jump)
{
	FArcPlongeon P;
	if (!FMath::IsFinite(Jump.At) || Jump.Side.ContainsNaN() || !PlanJumpOff(FVector(Jump.Side.X, Jump.Side.Y, 0.0).GetSafeNormal2D(), P)) return;
	P.At = FMath::Clamp(Jump.At, P.At - 0.4, P.At + 0.1);
	P.Floor = Jump.Floor;
	Plongeon = P;
	ForceNetUpdate();
	TickOverboard();
}

void AArcHero::TickOverboard()
{
	if (!IsOverboard())
	{
		if (bOff) EndOverboard();
		return;
	}
	UWorld* W = GetWorld();
	const float T = FMath::Max(0.f, float(Arc::Now(this) - Plongeon.At));
	const double Dist = UArcTrain::Drive(this).DistAt(Arc::Now(this));
	if (!bOff)
	{
		bOff = true;
		bOffLanded = ArcChute::LandAt(GetFeetZ(), Plongeon.Floor) > ArcChute::Gone;
		OffDist = Dist;
		CancelCast();
		EndJump();
		DashLeft = 0.f;
		bDashHits = bLeap = false;
		bHasMoveTarget = false;
		BufferedSlot = INDEX_NONE;
		++JumpSerial; // le geste du saut
		GetCharacterMovement()->StopMovementImmediately();
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		SetActorRotation(FRotator(0.f, FVector(Plongeon.Side.X, Plongeon.Side.Y, 0.0).Rotation().Yaw, 0.f));
		ArcSound::Cue(this, TEXT("roulade"), GetActorLocation());
	}
	if (!Visual) return;
	const FVector Me = GetActorLocation(), Side(Plongeon.Side.X, Plongeon.Side.Y, 0.0);
	const float Feet = GetFeetZ();
	const float Gap = Side.X != 0.0 ? ArcTrain::HalfWide - FMath::Abs(float(Me.X)) : float(Me.Y) + ArcTrain::HalfLong;
	const ArcChute::FPose P = ArcChute::At(T, Feet, Gap, Plongeon.Floor);
	const FVector At = FVector(Me.X, Me.Y - (Dist - OffDist) * P.Behind, P.Z) + Side * P.Away;
	// en remontant, il regarde vers le train ; il roule autour de son ventre, pas de ses pieds
	const FQuat Face = (T >= ArcChute::Climb ? -Side : Side).Rotation().Quaternion() * FRotator(-360.f * P.Spin, 0.f, 0.f).Quaternion();
	const FVector Belly(0.0, 0.0, 85.0);
	Visual->SetWorldLocationAndRotation(At + Belly - Face.RotateVector(Belly), Face);
	if (bOffHidden == P.bShown) { bOffHidden = !P.bShown; Visual->SetHiddenInGame(bOffHidden, true); }
	if (!bOffLanded && T >= ArcChute::LandAt(Feet, Plongeon.Floor))
	{
		bOffLanded = true;
		if (GetNetMode() != NM_DedicatedServer) AArcFx::Burst(W, At + FVector(0, 0, 30), 130.f, FLinearColor(0.75f, 0.5f, 0.3f));
	}
}

void AArcHero::EndOverboard()
{
	bOff = bOffHidden = false;
	if (!Plongeon.Side.IsNearlyZero()) SetActorRotation(FRotator(0.f, FVector(-Plongeon.Side.X, -Plongeon.Side.Y, 0.0).Rotation().Yaw, 0.f)); // il est remonté face au train
	if (Visual)
	{
		Visual->SetRelativeLocation(FVector(0, 0, -92.f));
		Visual->SetRelativeRotation(FRotator::ZeroRotator);
		Visual->SetHiddenInGame(false, true);
	}
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, IsDead() || Necro->IsFlying() ? ECR_Ignore : ECR_Block);
	if (!HasAuthority() || IsDead() || !AArcArena::IsTrain()) return;
	// ce que coûte la chute (ArcChuteCore.h)
	InvulnUntil = Arc::Now(this) + ArcChute::Safe;
	const float Loss = bGodMode ? 0.f : FMath::Min(Health - 1.f, MaxHealth * ArcChute::Cost);
	if (Loss < 1.f) return;
	Health -= Loss;
	FloatText(FString::Printf(TEXT("-%d"), FMath::RoundToInt32(Loss)), FLinearColor(1.f, 0.45f, 0.4f), true);
}

void AArcHero::EndJump()
{
	if (!bJump) return;
	bJump = false;
	JumpLeft = JumpHold = 0.f;
	if (!HasAuthority() && !IsLocallyControlled()) return;
	if (UPrimitiveComponent* Low = AArcArena::PostBarrier(GetWorld())) GetCapsuleComponent()->IgnoreComponentWhenMoving(Low, false);
	// arrêté en chemin au-dessus d'un brasero ou d'une caisse : le point libre voisin
	const FVector L = GetActorLocation();
	if (!HasAuthority() || AArcArena::Plan().Free(float(L.X), float(L.Y), 30.f, AArcArena::Foot(L).Z)) return;
	const FVector Out = AArcArena::Safe(L, GetSimpleCollisionRadius() + 5.f);
	SetActorLocation(FVector(Out.X, Out.Y, FMath::Max(L.Z, AArcArena::FloorHeight(Out) + GetSimpleCollisionHalfHeight() + 5.f)), false, nullptr, ETeleportType::TeleportPhysics);
}

float AArcHero::GetJumpAlpha() const
{
	return bJump ? 1.f - FMath::Clamp(JumpLeft / ArcJump::Time, 0.f, 1.f) : 0.f;
}

void AArcHero::HoldJump(float Seconds)
{
	if (!bJump || GetJumpAlpha() > 0.55f) return;
	const float More = FMath::Clamp(Seconds, 0.f, ArcJump::HoldMax - JumpHeld);
	JumpHeld += More;
	JumpHold += More;
}

float AArcHero::ReceiveHit(const FArcHit& Hit, AArcCharacterBase* Source)
{
	if (HasAuthority() && Sucre->IsOn()) return 0.f; // bonbon magique : rien ne l'atteint
	FArcHit H = Hit;
	// Esquive parfaite : le coup traverse pour de vrai. Avant, il ne blessait pas mais gelait, poussait ou étourdissait quand même.
	if (HasAuthority() && !IsDead() && !H.bDot && H.Damage > 0.f && Source && Source->IsEnemyOf(this) && Arc::Now(this) < RollSafe)
	{
		if (!bRollPaid)
		{
			bRollPaid = true;
			const double T = Arc::Now(this);
			for (int32 i = 1; i < ReadyAt.Num(); ++i) if (ReadyAt[i] > T) SetReady(i, ArcConfort::AfterDodge(T, ReadyAt[i]));
			Resource = FMath::Min(MaxResource, Resource + ArcConfort::DodgeMana * MaxResource);
			FloatText(TEXT("Esquivé !"), FLinearColor(1.f, 0.86f, 0.45f), true);
			ClientReward(true);
		}
		return 0.f;
	}
	if (HasAuthority() && !IsDead() && Guard->Stop(H, Source)) return 0.f; // paré
	if (HasAuthority() && !IsDead() && !H.bDot && Source && Source->IsEnemyOf(this) && IsDrunk())
	{
		const FArcAbility* W = Wine();
		if (W && FMath::FRand() < W->Perk.DrunkDodge)
		{
			FloatText(TEXT("Raté !"), W->Color, true);
			return 0.f;
		}
	}
	const float Taken = Super::ReceiveHit(H, Source);
	ArcPerks::Absorb(*this, Taken);
	return Taken;
}

float AArcHero::Endure(float Amount)
{
	const float Scale = ArcConfort::Now().HurtScale();
	return Amount <= 0.f || Scale == 1.f ? Amount : FMath::Max(1.f, FMath::RoundToFloat(Amount * Scale));
}

void AArcHero::RewardCombo()
{
	const double T = Arc::Now(this);
	if (!HasAuthority() || IsDead() || T < NextCombo) return;
	NextCombo = T + ArcConfort::ComboDelay;
	// le sort qui vient de partir compte aussi : sa recharge a commencé avec le geste
	for (int32 i = 1; i < ReadyAt.Num(); ++i) if (ReadyAt[i] > T) SetReady(i, ArcConfort::AfterCombo(T, ReadyAt[i]));
	ClientReward(false);
}

void AArcHero::ClientReward_Implementation(bool bDodge)
{
	const double T = GetWorld()->GetTimeSeconds();
	RewardedAt = T;
	if (bDodge) DodgeReady = FMath::Min(DodgeReady, T + ArcConfort::DodgeRest);
	else Trauma = FMath::Min(0.7f, FMath::Max(Trauma, 0.4f));
	ArcConfort::Buzz(Cast<AArcPlayerController>(GetController()), bDodge ? ArcConfort::BuzzDodge : ArcConfort::BuzzCombo);
}

uint32 AArcHero::GetAimedState()
{
	const double T = GetWorld()->GetTimeSeconds();
	if (T < NextAimedRead && NextAimedRead - T < 1.0) return AimedState;
	NextAimedRead = T + 0.12;
	// la cible des sorts automatiques, sinon l'ennemi tout près du point visé, sinon le dernier frappé
	const AArcCharacterBase* Best = IsAutoAiming() ? AutoTarget.Get() : nullptr;
	if (!Best)
	{
		float Near = 260.f;
		for (const AArcCharacterBase* C : UArcRoster::Characters(GetWorld()))
		{
			if (C->IsDead() || !IsEnemyOf(C) || !C->IsWorthTargeting()) continue;
			const float D = FMath::Max(0.f, float(FVector::Dist2D(C->GetActorLocation(), AimPoint)) - C->GetSimpleCollisionRadius());
			if (D < Near) { Near = D; Best = C; }
		}
	}
	if (!Best && T < StickyUntil) Best = StickyTarget.Get();
	AimedState = Best && !Best->IsDead() ? Best->GetComboState() : 0u;
	return AimedState;
}

bool AArcHero::HoldsFirm() const
{
	return Super::HoldsFirm() || Sucre->IsOn() || IsDashing() || Necro->IsFlying() || HasStatus(EArcStatus::Shielded);
}

float AArcHero::IncomingDamageMul(const FArcHit& Hit) const
{
	return Arc::Now(this) < InvulnUntil || IsOverboard() || AArcCine::IsPlaying(GetWorld()) ? 0.f : Relics->IncomingMul(Hit);
}

void AArcHero::StartDash(const FVector& Dir, float Speed, float Duration)
{
	EndJump(); // une charge ou un bond lancé en l'air prend la suite
	RollUntil = 0.0;
	DashDir = Dir.GetSafeNormal2D();
	DashSpeed = Speed;
	DashLeft = Duration;
	LeapTime = 0.f;
	DashHit.Reset();
}

void AArcHero::StartLeap(const FArcAbility& A, const FVector& To)
{
	constexpr float Flight = 0.5f;
	FVector D = To - GetActorLocation();
	D.Z = 0.f;
	StartDash(D.IsNearlyZero() ? GetActorForwardVector() : D, FMath::Min(float(D.Size()), A.Range) / Flight, Flight);
	LeapTime = Flight;
	DashAbility = A;
	bLeap = true;
	GetCharacterMovement()->SetMovementMode(MOVE_Falling); // sinon la marche le garderait au sol
}

void AArcHero::Zip(const FArcAbility& A, const FVector& Dir, float Dist, AArcCharacterBase* Skip)
{
	if (!HasAuthority() || Dir.IsNearlyZero()) return;
	// un bassin ou un vide sur le chemin : il s'arrête un peu avant le bord
	const FVector Me = GetActorLocation();
	if (!IsSafeMove(Me + Dir * Dist))
	{
		do Dist -= 40.f; while (Dist >= 80.f && !IsSafeMove(Me + Dir * (Dist + 60.f)));
	}
	if (Dist < 80.f) return;
	const float Speed = 3200.f;
	StartDash(Dir, Speed, Dist / Speed);
	if (!IsLocallyControlled()) ClientDash(Dir, Speed, Dist / Speed);
	DashAbility = A;
	DashAbility.Radius = 200.f;
	bDashHits = true;
	DashHit.Add(Skip);
}

void AArcHero::ClientDash_Implementation(FVector Dir, float Speed, float Duration)
{
	if (!HasAuthority()) StartDash(Dir, Speed, Duration);
}

void AArcHero::ServerChooseOffer_Implementation(int32 Index)
{
	if (!Offers.IsValidIndex(Index)) return;
	const FArcCard Card = DescribeOffer(Index);
	TakeOffer(Offers[Index]);
	Offers.Reset();
	RebuildKit();
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastText(GetActorLocation() + FVector(0, 0, 220), Card.Name, FLinearColor(1.f, 0.85f, 0.4f), true);
	}
	RollNext();
	OffersChanged();
}

void AArcHero::TakeOffer(FName Packed)
{
	const FArcOffer Pick = FArcOffer::Unpack(Packed);
	if (Pick.Type == EArcOffer::Element) BaseElement = Pick.Element;
	else if (Pick.Type == EArcOffer::Upgrade) Upgrades.Add(Pick.Id);
	else
	{
		int32 At = Spells.Find(Pick.Id);
		if (At != INDEX_NONE && (SpellsAwake < 0 || At < SpellsAwake)) return; // il l'a déjà en main
		if (At == INDEX_NONE) At = Spells.Find(Pick.Replaces);
		if (At == INDEX_NONE && Spells.Num() < ArcData::MaxSpells) At = Spells.AddDefaulted();
		if (At == INDEX_NONE && SpellsAwake >= 0) At = SpellsAwake; // choisi à la place du sort qui dormait là
		if (Spells.IsValidIndex(At))
		{
			Spells[At] = Pick.Id;
			// un sort appris maintenant est éveillé tout de suite, devant ceux qui dorment encore
			if (SpellsAwake >= 0 && At >= SpellsAwake)
			{
				Spells.Swap(At, SpellsAwake);
				At = SpellsAwake++;
				if (SpellsAwake >= Spells.Num()) SpellsAwake = -1; // plus rien ne dort
			}
			ReadyAt[1 + At] = 0.0; // un sort neuf est prêt tout de suite
		}
	}
}

void AArcHero::ChooseForMe()
{
	if (HasAuthority() && Offers.Num() > 0) ServerChooseOffer_Implementation(0);
}

void AArcHero::ServerSetReading_Implementation(bool bOn)
{
	if (bReading == bOn) return;
	bReading = bOn;
	ForceNetUpdate(); // comme pour un choix : le temps du jeu va s'arrêter
	if (AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>()) GM->UpdateChoicePause();
}

void AArcHero::StopReading()
{
	if (!HasAuthority() || !bReading) return;
	bReading = false; // UpdateChoicePause rendra la main à l'image suivante
	ForceNetUpdate();
	ClientStopReading();
}

void AArcHero::ClientStopReading_Implementation()
{
	if (AArcPlayerController* PC = Cast<AArcPlayerController>(GetController())) PC->CloseSheet();
}

void AArcHero::OffersChanged()
{
	bChoosing = Offers.Num() > 0;
	ForceNetUpdate(); // le temps du jeu peut être arrêté : on n'attend pas le prochain envoi
	if (AArcGameMode* GM = GetWorld()->GetAuthGameMode<AArcGameMode>()) GM->UpdateChoicePause();
}

// ------------------------------------------------------------------------------------------------
// Serveur : niveaux, butin, résurrection
// ------------------------------------------------------------------------------------------------

int32 AArcHero::SpellsOwed() const
{
	const int32 Asleep = SpellsAwake >= 0 ? FMath::Max(0, Spells.Num() - SpellsAwake) : 0;
	return Asleep + ArcData::MaxSpells - Spells.Num() - PendingWakes;
}

void AArcHero::CampReward()
{
	if (!HasAuthority()) return;
	if (SpellsOwed() > 0) FindSpell();
	else if (++CampsDone % 2 == 1) ServerLevelUp(false);
}

void AArcHero::RollNext()
{
	if (PendingWakes > 0)
	{
		--PendingWakes;
		RollSpell();
	}
	if (Offers.Num() == 0 && PendingLevels > 0)
	{
		--PendingLevels;
		RollOffers();
	}
}

void AArcHero::RollSpell()
{
	Offers.Reset();
	const FArcClassDef* C = ArcData::FindClass(ClassId);
	if (!C || (SpellsAwake < 0 && Spells.Num() >= ArcData::MaxSpells)) return;
	const auto Put = [this](FName Id)
	{
		FArcOffer O;
		O.Type = EArcOffer::Spell;
		O.Id = Id;
		Offers.Add(O.Pack());
	};
	// la première carte est toujours un sort qu'il connaît : le sien qui dort, sinon un autre de sa classe
	if (Spells.IsValidIndex(SpellsAwake)) Put(Spells[SpellsAwake]);
	else
	{
		TArray<FName> Own;
		for (int32 i = 1; i < C->Abilities.Num(); ++i) if (!C->Abilities[i].bCoop && !C->Abilities[i].bRare && !Spells.Contains(C->Abilities[i].Id)) Own.Add(C->Abilities[i].Id);
		if (Own.Num() > 0) Put(Own[FMath::RandRange(0, Own.Num() - 1)]);
	}

	// les deux autres viennent de deux autres classes ; l'une apporte un élément qu'il n'a pas, pour les combos
	TArray<EArcElement> Known = { EArcElement::None };
	for (int32 i = 0; i < Spells.Num(); ++i) if (SpellsAwake < 0 || i < SpellsAwake) if (const FArcAbility* A = ArcData::FindSpell(ClassId, Spells[i])) Known.AddUnique(A->Element);
	TArray<FName> Others = ArcData::MixSpells(ClassId);
	const bool bRare = FMath::FRand() < 0.3f; // comme aux niveaux : un sort rare n'est dans le chapeau que trois fois sur dix
	Others.RemoveAll([this, bRare](const FName& Id) { const FArcAbility* A = ArcData::FindSpell(ClassId, Id); return Spells.Contains(Id) || !A || (A->bRare && !bRare); });
	for (const bool bElement : { true, false })
	{
		TArray<FName> Hat = Others;
		if (bElement) Hat.RemoveAll([this, &Known](const FName& Id) { return Known.Contains(ArcData::FindSpell(ClassId, Id)->Element); });
		if (Hat.Num() == 0) Hat = Others;
		if (Hat.Num() == 0) break;
		const FName Id = Hat[FMath::RandRange(0, Hat.Num() - 1)];
		const FArcClassDef* Home = ArcData::HomeOf(Id);
		Put(Id);
		Others.RemoveAll([Home](const FName& O) { return ArcData::HomeOf(O) == Home; });
	}
}

void AArcHero::ServerLevelUp(bool bCardsNow)
{
	if (!HasAuthority()) return;
	XP = 0;
	++Level;
	RebuildKit();
	if (!bDead) Heal(MaxHealth * 0.3f, false);
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastPillar(GetActorLocation(), 70.f, FLinearColor(1.f, 0.85f, 0.4f));
		GS->MulticastText(GetActorLocation() + FVector(0, 0, 260), FString::Printf(TEXT("Niveau %d"), Level), FLinearColor(1.f, 0.85f, 0.4f), true);
	}
	++PendingLevels;
	if (bCardsNow) OfferPending();
}

void AArcHero::OfferPending()
{
	if (!HasAuthority() || !bClassChosen || Offers.Num() > 0 || (PendingLevels == 0 && PendingWakes == 0)) return;
	RollNext();
	OffersChanged();
}

void AArcHero::RollOffers()
{
	const FArcClassDef* C = ArcData::FindClass(ClassId);
	if (!C) return;
	constexpr int32 NumCards = 3;
	Offers.Reset();
	auto Take = [](TArray<FName>& From)
	{
		const int32 I = FMath::RandRange(0, From.Num() - 1);
		const FName Out = From[I];
		From.RemoveAt(I);
		return Out;
	};

	const AGameStateBase* GS = GetWorld()->GetGameState();
	const bool bCoop = GS && GS->PlayerArray.Num() > 1;
	TArray<FName> New = ArcData::LearnableSpells(ClassId, bCoop); // seul, jamais l'Écho
	// dès l'Ouest, seul, les sorts de toutes les classes ; la tour et les parties à plusieurs gardent les classes
	const bool bMixed = Spells.ContainsByPredicate([this](const FName& Id) { const FArcClassDef* Home = ArcData::HomeOf(Id); return Home && Home->Id != ClassId; });
	if (!bCoop && (AArcArena::IsOuest() || bMixed)) New.Append(ArcData::MixSpells(ClassId));
	const FName Relic = Kit.Abilities.IsValidIndex(ArcData::RelicSlot) ? Kit.Abilities[ArcData::RelicSlot].Id : FName();
	New.RemoveAll([this, Relic](const FName& Id) { return Spells.Contains(Id) || Id == Relic; });
	if (New.Num() > NumCards && FMath::FRand() < 0.7f)
	{
		// un sort rare n'est dans le chapeau que trois fois sur dix
		New.RemoveAll([this](const FName& Id) { const FArcAbility* A = ArcData::FindSpell(ClassId, Id); return A && A->bRare; });
	}

	// niveau 5 : le 3e emplacement s'ouvre, les trois cartes sont des sorts (d'abord ceux de la classe)
	if (Level >= ArcData::ThirdSpellLevel && Spells.Num() < ArcData::MaxSpells)
	{
		TArray<FName> Own, Common;
		for (const FName& Id : New)
		{
			const bool bOwn = C->Abilities.ContainsByPredicate([Id](const FArcAbility& A) { return A.Id == Id; });
			(bOwn ? Own : Common).Add(Id);
		}
		while (Offers.Num() < NumCards && Own.Num() + Common.Num() > 0)
		{
			FArcOffer O;
			O.Type = EArcOffer::Spell;
			O.Id = Take(Own.Num() > 0 ? Own : Common);
			Offers.Add(O.Pack());
		}
		return;
	}

	Offers = ArcUpgrades::Roll(*C, Spells, Upgrades, BaseElement, New, bCoop, NumCards);
}

void AArcHero::Equip(FName ItemId)
{
	const FArcItemDef* D = ArcData::FindItem(ItemId);
	if (!HasAuthority() || !D) return;
	Equipped.RemoveAll([D](const FName& Id)
	{
		const FArcItemDef* O = ArcData::FindItem(Id);
		return O && O->Slot == D->Slot;
	});
	Equipped.Add(ItemId);
	if (D->BaseElement != EArcElement::None) BaseElement = D->BaseElement;
	RebuildKit();
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastPillar(GetActorLocation(), 60.f, D->Color);
		GS->MulticastText(GetActorLocation() + FVector(0, 0, 240), D->Name, D->Color, true);
	}
}

void AArcHero::Revive(const FVector& At)
{
	if (!HasAuthority()) return;
	bDead = false;
	OnRep_Dead();
	Status->Clear();
	Health = MaxHealth;
	Resource = MaxResource;
	SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	InvulnUntil = Arc::Now(this) + 2.0;
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastPillar(At, 60.f, GetPlayerColor());
	}
}

void AArcHero::SetReady(int32 Slot, double At)
{
	if (!HasAuthority() || !ReadyAt.IsValidIndex(Slot)) return;
	ReadyAt[Slot] = At;
	ClientSetReady(Slot, At);
}

void AArcHero::ClientSetReady_Implementation(int32 Slot, double At)
{
	// le joueur garde sa propre copie de la recharge : sans ça, il ne verrait pas le sort prêt plus tôt
	if (LocalReady.IsValidIndex(Slot)) LocalReady[Slot] = At;
	if (!HasAuthority() && ReadyAt.IsValidIndex(Slot)) ReadyAt[Slot] = At;
}

void AArcHero::OnDied(AArcCharacterBase* Killer)
{
	PerkState.DropStance();
	bLeap = false;
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastFeed(FString::Printf(TEXT("%s est tombé"), *GetDisplayName()), FLinearColor(1.f, 0.4f, 0.35f));
		GS->MulticastCue(TEXT("heros_tombe"), GetActorLocation());
	}
}

// ------------------------------------------------------------------------------------------------
// Capacités (serveur)
// ------------------------------------------------------------------------------------------------

void AArcHero::ServerCast_Implementation(int32 Slot, FVector Aim, AArcCharacterBase* AimTarget)
{
	if (!Kit.Abilities.IsValidIndex(Slot) || !Kit.Abilities[Slot].IsValid() || !CanAct()) return;
	const FArcAbility& A = Kit.Abilities[Slot];
	const double T = Arc::Now(this);
	if (ReadyAt[Slot] > T + 0.1) return; // petite tolérance réseau
	if (!CanPay(A)) return;
	if (IsCasting()) ReleaseCast(); // message arrivé en avance : le geste précédent se termine d'abord
	Resource -= A.Cost;
	if (A.LifeCost > 0.f) // un prix, pas une blessure : ni sursaut ni bouclier
	{
		const float Price = FMath::RoundToFloat(A.LifeCost * MaxHealth);
		Health = FMath::Max(1.f, Health - Price);
		FloatText(FString::Printf(TEXT("-%d"), int32(Price)), FLinearColor(0.75f, 0.05f, 0.08f));
	}
	const float Rest = A.Cooldown * UArcMusic::Pace(*this, Slot);
	ReadyAt[Slot] = T + Pistolero->Wait(Slot, Rest);
	Pistolero->Fired(Slot, Rest);
	if (A.Form != EArcForm::Chord) FaceTowards(Aim);
	CastSlot = uint8(Slot);
	++CastCounter;
	BeginCast(Slot, Aim, AimTarget);
}

void AArcHero::BeginCast(int32 Slot, const FVector& Aim, AArcCharacterBase* AimTarget)
{
	CastAbility = Kit.Abilities[Slot];
	PreparedSlot = Slot;
	CastAim = Aim;
	CastTarget = AimTarget;
	CastTargetFrom = AimTarget ? AimTarget->GetActorLocation() : FVector::ZeroVector;
	++CastSerial;
	CastAnim = 0.25f;
	CastWindup = CastAbility.GetWindup();
	bAirCast = false;
	if (bJump && !bBotAim)
	{
		// Attaque en saut : au corps à corps il plonge et frappe en touchant le sol, de loin il reste suspendu et tire de là-haut.
		bJumpUsed = true;
		const float Land = JumpLeft + JumpHold;
		if (CastAbility.Form == EArcForm::Melee)
		{
			bAirCast = Land > 0.12f;
			if (bAirCast) CastWindup = Land;
		}
		else if (Land > CastWindup && (Slot == 0 || CastAbility.Form == EArcForm::Projectile))
		{
			bAirCast = true;
			HoldJump(CastWindup);
		}
	}
	CastLeft = CastWindup;
	SipLeft = CastAbility.Perk.Drunk > 0.f ? CastWindup + 0.2f : 0.f;
	if (bBotAim) ReleaseCast(); // le banc d'essai compte les coups dès l'appui
}

void AArcHero::ReleaseCast()
{
	CastLeft = 0.f;
	const FArcAbility A = CastAbility;
	AArcCharacterBase* Target = CastTarget.Get();
	if (Target && (Target->IsDead() || !IsEnemyOf(Target))) Target = nullptr;
	ArcVoix::Release(*this, A);
	Music->Remember(PreparedSlot, A);
	// La cible visée a bougé pendant le geste : la visée la suit, sinon la préparation ferait rater des coups bien visés.
	FVector Aim = CastAim;
	if (Target) Aim += (Target->GetActorLocation() - CastTargetFrom).GetClampedToMaxSize(400.f);

	if (HasAuthority())
	{
		if (A.Form != EArcForm::Chord) FaceTowards(Aim);
		ExecuteAbility(A, Aim, Target);
	}
	else if (!IsLocallyControlled()) return; // héros d'un autre joueur : le serveur s'occupe du reste
	else if (A.Form == EArcForm::Dash)
	{
		StartDash(Aim - GetActorLocation(), A.Range / DashTime(A), DashTime(A));
	}
	else if (A.Form == EArcForm::Leap) StartLeap(A, Aim);
	if (A.Form == EArcForm::Melee) MeleeStep(A, Target);
	if (bAirCast && A.Form == EArcForm::Melee && HasAuthority())
	{
		if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastBurst(ArcRules::GroundPoint(GetWorld(), GetActorLocation() + GetActorForwardVector() * 90.f) + FVector(0, 0, 30.f), 110.f, A.Color);
	}
}

void AArcHero::CancelCast()
{
	if (!IsCasting()) return;
	CastLeft = 0.f;
	if (HasAuthority() || IsLocallyControlled()) Pistolero->Refund(PreparedSlot);
	SipLeft = 0.f;
	if (LocalReady.IsValidIndex(PreparedSlot)) LocalReady[PreparedSlot] = 0.0;
	if (HasAuthority())
	{
		if (ReadyAt.IsValidIndex(PreparedSlot)) ReadyAt[PreparedSlot] = 0.0;
		Resource = FMath::Min(MaxResource, Resource + CastAbility.Cost);
		if (!IsDead()) Health = FMath::Min(MaxHealth, Health + FMath::RoundToFloat(CastAbility.LifeCost * MaxHealth));
	}
}

void AArcHero::TickCast(float Dt)
{
	if (!IsCasting()) return;
	if (!CanAct())
	{
		CancelCast();
		return;
	}
	if ((DashLeft <= 0.f || bJump) && !Music->IsStrolling() && (HasAuthority() || IsLocallyControlled())) FaceTowards(CastAim);
	CastLeft -= Dt;
	if (CastLeft <= 0.f) ReleaseCast();
}

void AArcHero::UpdateMovementSpeed()
{
	Super::UpdateMovementSpeed();
	// On prend appui pour frapper : le héros avance encore, mais au ralenti.
	if (IsCasting() && !Music->IsStrolling())
	{
		GetCharacterMovement()->MaxWalkSpeed *= 0.4f;
		GetCharacterMovement()->MaxFlySpeed *= 0.6f;
	}
	GetCharacterMovement()->MaxWalkSpeed *= Guard->MoveScale() * Sucre->MoveScale();
	GetCharacterMovement()->MaxFlySpeed *= Necro->FlySpeed();
	GetCharacterMovement()->bOrientRotationToMovement = (!IsCasting() || Music->IsStrolling()) && !Guard->IsUp();
}

FVector AArcHero::ClampToRange(const FVector& Aim, float Range) const
{
	FVector D = Aim - GetActorLocation();
	D.Z = 0;
	if (D.Size() > Range) D = D.GetSafeNormal() * Range;
	return ArcRules::GroundPoint(GetWorld(), GetActorLocation() + D + FVector(0, 0, 200));
}

void AArcHero::MeleeStrike(const FArcAbility& A, const FVector& Dir, AArcCharacterBase* AimTarget)
{
	const ArcPerks::FScope Scope(&A);
	const bool bTouched = MeleeHit(A, Dir, A.Range + (AimTarget ? 80.f : 0.f), A.AngleDeg); // le petit pas vers la cible compte dans l'allonge
	if (A.Id == TEXT("morsure")) Necro->MulticastBite(GetActorLocation() + Dir * A.Range * 0.65f, float(Dir.Rotation().Yaw), 2.4f);
	else if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastSlash(GetActorLocation(), Dir, A.Range, A.AngleDeg, A.Color);
	if (A.Element != EArcElement::None) ArcRules::ElementAt(GetWorld(), GetActorLocation() + Dir * A.Range * 0.6f, A.Range * 0.4f, A.Element, this, A.Damage);
	if (bTouched && A.Id == Kit.Abilities[0].Id) ArcPerks::BlessedStrike(*this, Dir, A.Range);
	if (Held.IsValid() && A.Id == Kit.Abilities[0].Id) Held->Struck(bTouched, Dir); // une bouteille ne sert qu'une fois ; à la fin, car l'attaque de base change
}

bool AArcHero::MeleeHit(const FArcAbility& A, const FVector& Dir, float Reach, float AngleDeg)
{
	const float CosHalf = FMath::Cos(FMath::DegreesToRadians(AngleDeg * 0.5f));
	bool bAny = false;
	AArcCasse::Smash(GetWorld(), GetActorLocation(), Reach, Dir, CosHalf);
	for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), GetActorLocation(), Reach, 220.f))
	{
		if (!IsEnemyOf(C)) continue;
		FVector To = C->GetActorLocation() - GetActorLocation();
		To.Z = 0;
		if (To.Size() > 60.f && FVector::DotProduct(To.GetSafeNormal(), Dir) < CosHalf) continue;
		FArcHit H;
		H.Damage = A.Damage * DamageScale();
		if (A.Perk.Execute > 0.f && C->GetHealthPct() <= A.Perk.ExecuteAt) H.Damage *= A.Perk.Execute;
		H.Element = A.Element;
		H.bHeavy = A.bHeavy;
		H.Stun = A.Stun;
		H.Bleed = A.Bleed;
		H.Push = A.Push;
		H.Mark = A.Mark;
		H.From = GetActorLocation();
		C->ReceiveHit(H, this);
		bAny = true;
	}
	if (bAny && A.SelfHeal > 0.f) Heal(A.SelfHeal, false);
	return bAny;
}

float AArcHero::DrunkMul() const
{
	if (!IsDrunk() || !IsDrunkMaster()) return 1.f;
	const FArcAbility* W = Wine();
	return ArcData::DrunkPower(W ? W->Perk.Drunk : 1.f);
}

void AArcHero::Drink(const FArcAbility& A, const FVector& Aim, AArcCharacterBase* AimTarget)
{
	SetDrunk(ArcJeu::DrunkTime);
	if (AArcGameState* GS = ArcRules::GS(this))
	{
		GS->MulticastBurst(GetActorLocation() + FVector(0, 0, 40.f), 110.f, A.Color);
		GS->MulticastText(GetActorLocation() + FVector(0, 0, GetVisualHeight()), TEXT("Santé !"), A.Color, true);
	}
	if (A.Damage <= 0.f) return;
	FArcAbility Fire = A;
	Fire.Form = EArcForm::Cone;
	Fire.Perk = FArcPerk();
	ExecuteAbility(Fire, Aim, AimTarget);
}

void AArcHero::TickFlask(float Dt)
{
	SipLeft = FMath::Max(0.f, SipLeft - Dt);
	UStaticMeshComponent* Arm = Model ? Model->Piece(TEXT("bras_g")) : nullptr;
	const bool bShow = SipLeft > 0.f && !IsDead() && Arm;
	const bool bUp = IsValid(Flask) && Arm && Flask->GetAttachParent() == Arm; // BuildBody a pu refaire le corps entre-temps
	if (bShow == bUp && (bShow || !Flask)) return;

	for (TObjectPtr<UStaticMeshComponent>* C : { &Flask, &FlaskHand })
	{
		if (IsValid(*C)) (*C)->DestroyComponent();
		*C = nullptr;
	}
	if (Arm) Arm->SetVisibility(true);
	if (!bShow) return;

	// son bras gauche tient le livre d'un seul morceau : une main nue, celle de droite, le remplace un instant
	auto Hold = [this, Arm](const TCHAR* Of, const TCHAR* Piece, const FVector& At) -> UStaticMeshComponent*
	{
		UStaticMesh* SM = UArcModel::Mesh(Of, Piece);
		if (!SM) return nullptr;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh(SM);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);
		C->SetupAttachment(Arm);
		C->SetRelativeLocation(At);
		if (UMaterialInterface* M = UArcModel::Clay()) C->SetMaterial(0, M);
		C->RegisterComponent();
		return C;
	};
	Flask = Hold(TEXT("western_bouteille"), TEXT("corps"), FVector(0, 0, -20.f));
	if (!Flask)
	{
		SipLeft = 0.f; // bouteille pas encore importée : il garde son livre
		return;
	}
	FlaskHand = Hold(TEXT("clerc"), TEXT("bras_d"), FVector::ZeroVector);
	if (FlaskHand) Arm->SetVisibility(false);
}

void AArcHero::KeepDrinking()
{
	const FArcAbility* W = Wine();
	const float Left = Status->Remaining(EArcStatus::Drunk);
	if (!W || W->Perk.DrunkKill <= 0.f || Left <= 0.f || Left >= ArcJeu::DrunkTime) return;
	SetDrunk(FMath::Min(W->Perk.DrunkKill, ArcJeu::DrunkTime - Left)); // s'ajoute à ce qu'il reste
}

void AArcHero::ExecuteAbility(const FArcAbility& Asked, const FVector& Aim, AArcCharacterBase* AimTarget)
{
	FArcAbility Tipsy;
	const bool bTipsy = IsDrunk() && IsDrunkMaster();
	if (bTipsy) // soûl, il soigne moins bien : le prix de sa force
	{
		Tipsy = Asked;
		Tipsy.Heal *= ArcJeu::DrunkHeal;
		Tipsy.SelfHeal *= ArcJeu::DrunkHeal;
	}
	const FArcAbility& A = bTipsy ? Tipsy : Asked;
	UWorld* W = GetWorld();
	AArcGameState* GS = ArcRules::GS(this);
	FVector Dir = Aim - GetActorLocation();
	Dir.Z = 0;
	Dir = Dir.IsNearlyZero() ? GetActorForwardVector() : Dir.GetSafeNormal();
	// un allié qui rejoue un sort regarde souvent ailleurs : le tir part quand même du côté de sa cible
	FVector Origin = GetActorLocation() + (Music->IsEchoing() ? Dir : GetActorForwardVector()) * 50.f + FVector(0, 0, 25.f);
	if (bJump && !AimTarget) Origin.Z = AArcArena::FloorHeight(GetActorLocation()) + GetSimpleCollisionHalfHeight() + 25.f; // en l'air, un tir droit passerait au-dessus des petits ennemis
	const float DS = DamageScale();
	const FVector CastFrom = GetActorLocation();
	const ArcPerks::FScope Scope(&A);

	switch (A.Form)
	{
	case EArcForm::Melee:
	{
		MeleeStrike(A, Dir, AimTarget);
		for (int32 i = 1; i < A.Hits; ++i)
		{
			FTimerHandle H;
			W->GetTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [this, A]() { if (CanAct()) MeleeStrike(A, GetActorForwardVector(), nullptr); }), 0.22f * i, false);
		}
		break;
	}
	case EArcForm::Projectile:
	{
		bool bIgnite = false;
		if (A.IgniteEvery > 0)
		{
			++OilShots;
			bIgnite = (OilShots % A.IgniteEvery) == 0;
		}
		if (Pistolero->Shoot(A, Origin, Dir, AimTarget)) break; // tromblon, akimbo, vide-barillet
		if (A.Id == TEXT("bulles"))
		{
			// une bulle par ennemi, celui qu'on vise d'abord ; celles en trop partent en éventail et cherchent seules
			const TArray<AArcCharacterBase*> Foes = ArcPerks::InFront(*this, Dir, A.Speed * A.Life * 0.8f, AimTarget);
			for (int32 i = 0; i < FMath::Max(1, A.Count); ++i)
			{
				AArcCharacterBase* C = Foes.IsValidIndex(i) ? Foes[i] : nullptr;
				FVector D = C ? (C->GetActorLocation() - Origin).GetSafeNormal() : Dir.RotateAngleAxis((i - (A.Count - 1) * 0.5f) * A.SpreadDeg, FVector::UpVector);
				if (D.IsNearlyZero()) D = Dir;
				AArcProjectile::Launch(W, A, Origin, D, this, DS, bIgnite, C, 0.f);
			}
			break;
		}
		for (int32 i = 0; i < FMath::Max(1, A.Count); ++i)
		{
			const float Off = (i - (A.Count - 1) * 0.5f) * A.SpreadDeg;
			FVector D = Dir.RotateAngleAxis(Off, FVector::UpVector);
			// une note au moins va vers l'ennemi visé ; les autres trouvent le leur (ArcMusic)
			const bool bAided = AimTarget && (FMath::IsNearlyZero(Off) || (A.Homing > 0.f && i == 0));
			if (AimTarget)
			{
				// ennemi plus haut ou plus bas (rempart, bassin) : le tir suit la pente
				const float HH = AimTarget->GetSimpleCollisionHalfHeight() * 0.5f;
				const float Z = AimTarget->GetActorLocation().Z;
				const float Dz = FMath::Clamp(Origin.Z, Z - HH, Z + HH) - Origin.Z;
				const float Flat = FMath::Max(80.f, FVector::Dist2D(AimTarget->GetActorLocation(), Origin));
				D.Z = FMath::Clamp(Dz / Flat, AimTarget->IsOutboard() ? -3.f : -0.7f, 0.7f); // un cavalier vu du toit est presque à pic
				D.Normalize();
			}
			AArcProjectile::Launch(W, A, Origin, D, this, DS, bIgnite, bAided ? AimTarget : nullptr, bAided ? FArcAimTuning().BendDegPerSec : 0.f);
		}
		break;
	}
	case EArcForm::Cone:
	{
		MeleeHit(A, Dir, A.Range, A.AngleDeg);
		if (GS)
		{
			GS->MulticastCone(GetActorLocation(), Dir, A.Range, A.AngleDeg, A.Color);
		}
		const FVector Mid = GetActorLocation() + Dir * A.Range * 0.55f;
		if (A.bLeaveZone) // avant l'effet de l'élément : le feu sécherait la flaque censée l'arrêter
		{
			FArcZoneSpec Z;
			Z.Kind = A.LeaveKind; Z.Radius = A.LeaveRadius; Z.Duration = A.LeaveDuration; Z.Dps = A.LeaveDps;
			Z.Element = A.LeaveKind == EArcZoneKind::Fire ? EArcElement::Fire : EArcElement::None;
			ArcRules::SpawnZone(W, Mid, Z, this);
			ArcRules::SpawnZone(W, GetActorLocation() + Dir * A.Range * 0.9f, Z, this);
		}
		ArcRules::ElementAt(W, Mid, A.Range * 0.45f, A.Element, this, A.Damage);
		if (A.Perk.Recoil > 0.f || A.Perk.bReload) Pistolero->Kickback(A, Dir);
		break;
	}
	case EArcForm::Nova:
	{
		if (A.Crescendo > 0.f)
		{
			for (int32 i = 0; i < A.Hits; ++i)
			{
				const FArcAbility B = A.Beat(i);
				const bool bLast = i == A.Hits - 1;
				auto Strike = [this, B, bLast]()
				{
					if (IsDead()) return; // la musique s'arrête avec lui
					NovaHit(B, DamageScale());
					if (!bLast) return;
					if (AArcGameState* State = ArcRules::GS(this))
					{
						State->MulticastBurst(GetActorLocation(), 170.f, B.Color);
						State->MulticastText(GetActorLocation() + FVector(0, 0, GetVisualHeight()), TEXT("¡Olé!"), B.Color, true);
					}
					if (!B.bLeaveZone) return;
					FArcZoneSpec Z;
					Z.Kind = B.LeaveKind; Z.Radius = B.LeaveRadius; Z.Duration = B.LeaveDuration; Z.Dps = B.LeaveDps; Z.Element = B.Element;
					ArcRules::SpawnZone(GetWorld(), ArcRules::GroundPoint(GetWorld(), GetActorLocation()), Z, this);
				};
				if (i == 0) Strike();
				else
				{
					FTimerHandle H;
					W->GetTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [Strike]() { Strike(); }), A.BeatTime() * i, false);
				}
			}
			break;
		}
		NovaHit(A, DS);
		if (A.ServantLife > 0.f) Necro->RaiseDancers(A);
		for (int32 i = 1; i < A.Hits; ++i)
		{
			FTimerHandle H;
			const FArcAbility Copy = A;
			W->GetTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [this, Copy, DS]() { if (!IsDead()) NovaHit(Copy, DS); }), 0.35f * i, false);
		}
		break;
	}
	case EArcForm::Dash:
	{
		StartDash(Dir, A.Range / DashTime(A), DashTime(A));
		DashAbility = A;
		bDashHits = true;
		if (GS && A.ZoneDuration > 0.f) GS->MulticastSurf(GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()), Dir, A.Range, DashTime(A), A.Radius, A.Color);
		break;
	}
	case EArcForm::Chain:
	{
		// première cible : l'ennemi le plus proche du curseur, sinon celui le plus proche de l'axe de visée
		TSet<AArcCharacterBase*> Hit;
		AArcCharacterBase* Cur = nullptr;
		float Best = 600.f;
		for (TActorIterator<AArcCharacterBase> It(W); It; ++It)
		{
			AArcCharacterBase* C = *It;
			if (C->IsDead() || !IsEnemyOf(C)) continue;
			if (FVector::Dist2D(C->GetActorLocation(), GetActorLocation()) > A.Range) continue;
			const float D = FVector::Dist2D(C->GetActorLocation(), Aim);
			if (D < Best) { Best = D; Cur = C; }
		}
		FVector From = Origin + FVector(0, 0, 40);
		float Dmg = A.Damage * DS;
		if (!Cur)
		{
			const FVector To = ClampToRange(Aim, A.Range);
			if (GS) GS->MulticastBeam(From, To + FVector(0, 0, 30), A.Color, true);
			ArcRules::ElementAt(W, To, 200.f, A.Element, this, Dmg);
			AArcCasse::Smash(W, To, 120.f);
			break;
		}
		ArcPerks::Bolt(*this, A, From, Cur, Dmg, Hit);
		if (A.Perk.Fork > 0.f)
		{
			// le second éclair évite ceux du premier ; s'il ne reste personne, il refrappe la même cible
			AArcCharacterBase* Second = nullptr;
			float Near = A.Range;
			for (TActorIterator<AArcCharacterBase> It(W); It; ++It)
			{
				if (It->IsDead() || !IsEnemyOf(*It) || Hit.Contains(*It)) continue;
				const float D = FVector::Dist2D(It->GetActorLocation(), GetActorLocation());
				if (D < Near) { Near = D; Second = *It; }
			}
			if (!Second && !Cur->IsDead()) Second = Cur;
			if (Second) ArcPerks::Bolt(*this, A, From, Second, Dmg * A.Perk.Fork, Hit);
		}
		break;
	}
	case EArcForm::Zone:
	{
		const FVector At = ClampToRange(Aim, A.Perk.bFollow ? 0.f : A.Range);
		FArcZoneSpec Z;
		Z.Kind = A.ZoneKind;
		Z.Radius = A.Radius;
		Z.Duration = A.ZoneDuration;
		Z.Damage = A.Damage * DS;
		Z.Dps = A.ZoneDps * DS;
		Z.Heal = A.Heal + A.LifeGain * MaxHealth;
		Z.Stun = A.Stun;
		Z.Element = A.Element;
		ArcRules::SpawnZone(W, At, Z, this);
		if (A.bLeaveZone)
		{
			FArcZoneSpec L;
			L.Kind = A.LeaveKind; L.Radius = A.LeaveRadius; L.Duration = A.LeaveDuration; L.Dps = A.LeaveDps;
			ArcRules::SpawnZone(W, At, L, this);
		}
		// rien au sol : le sort se voit sur ceux qu'il tient (AArcZone::Held)
		break;
	}
	case EArcForm::Heal:
	{
		for (AArcCharacterBase* C : ArcRules::CharactersIn(W, GetActorLocation(), A.Radius, 400.f))
		{
			if (IsEnemyOf(C)) continue;
			AArcPlayerState::CreditHeal(this, C, C->Heal(A.Heal));
			if (A.bCleanse)
			{
				for (EArcStatus S : { EArcStatus::Burning, EArcStatus::Poisoned, EArcStatus::Frozen, EArcStatus::Stunned, EArcStatus::Chilled, EArcStatus::Bleeding })
				{
					C->GetStatus()->Remove(S);
				}
			}
			if (GS) GS->MulticastPillar(C->GetActorLocation() - FVector(0, 0, 90), 45.f, A.Color);
		}
		break; // chaque allié soigné a sa colonne : elle suffit
	}
	case EArcForm::Blink:
	{
		const FVector Start = GetActorLocation();
		const FVector To = ClampToRange(Aim, A.Range) + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 10.f);
		ArcRules::Explode(W, Start - FVector(0, 0, 80), A.Radius, A.Damage * DS, A.Element, this, A.Stun);
		SetActorLocation(To, false, nullptr, ETeleportType::TeleportPhysics);
		if (GS) GS->MulticastBeam(Start, To, A.Color, true);
		ArcRules::Explode(W, To - FVector(0, 0, 80), A.Radius, A.Damage * DS, A.Element, this, A.Stun);
		break;
	}
	case EArcForm::Leap:
	{
		StartLeap(A, Aim);
		break;
	}
	case EArcForm::Chord:
		Music->Strum(A);
		break;
	case EArcForm::Decoy:
		AArcPinata::Hang(*this, A, ClampToRange(Aim, A.Range));
		break;
	case EArcForm::Echo:
		if (!Music->Echo(A, Aim, AimTarget)) return; // rien à rejouer : tout lui est rendu
		break;
	case EArcForm::BackLeap:
	{
		LaunchCharacter(-Dir * 900.f + FVector(0, 0, 450.f), true, true);
		break;
	}
	case EArcForm::Bomb: AArcPetard::Throw(*this, A, Origin + FVector(0, 0, 30.f), ClampToRange(Aim, A.Range)); break;
	case EArcForm::Noon: Pistolero->HighNoon(A); break;
	case EArcForm::Hook: ArcPerks::Hook(*this, A, Dir, AimTarget); break;
	case EArcForm::Stance:
		if (A.Perk.Drunk > 0.f) Drink(A, Aim, AimTarget); // pas une posture : l'arme bénie continue
		else ArcPerks::StartStance(*this, A);
		break;
	case EArcForm::Spirit: AArcAnge::Call(*this, A); break;
	case EArcForm::Drain: Necro->Drain(A, Dir, AimTarget); break;
	case EArcForm::Raise: Necro->Raise(A, Dir); break;
	case EArcForm::Sacrifice: Necro->Sacrifice(A); break;
	case EArcForm::Fly: Necro->Fly(A); break;
	case EArcForm::Devour: Necro->Devour(A, Dir); break;
	}

	if (A.bHasSelfStatus)
	{
		AddStatus(A.SelfStatus, A.SelfStatusDur);
	}
	Music->Accompany(A);
	ArcPerks::AfterCast(*this, A, CastFrom, Aim, Dir);
}

void AArcHero::OnRep_Cast()
{
	if (IsLocallyControlled() || !Kit.Abilities.IsValidIndex(CastSlot)) return; // le joueur a déjà commencé son geste
	BeginCast(CastSlot, GetActorLocation() + GetActorForwardVector() * 300.f, nullptr);
}

// ------------------------------------------------------------------------------------------------
// Tick
// ------------------------------------------------------------------------------------------------

void AArcHero::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TickFlask(DeltaSeconds);
	if (IsDead())
	{
		CastLeft = 0.f;
		EndJump();
		if (bOff) EndOverboard();
		return;
	}
	TickOverboard();
	TickCast(DeltaSeconds);

	// entré au saloon ou ressorti : pendant l'image noire, il pose ses armes ou les reprend ; ou bien il vient de changer d'arme à la table
	if (bBare != IsBareNow() || bRaw != AArcEntremonde::IsRaw(GetWorld()) || Forge->IsStale())
	{
		CancelCast();
		BufferedSlot = INDEX_NONE;
		LocalReady.Init(0.0, ArcData::NumSlots);
		if (HasAuthority()) ReadyAt.Init(0.0, ArcData::NumSlots);
		RebuildKit();
	}

	if (HasAuthority() && bBarFilled != bBare)
	{
		bBarFilled = bBare;
		if (bBare) AArcBricole::Fill(GetWorld());
	}

	// Cinématique d'ouverture : les héros sont étendus au sol, inconscients, puis se relèvent.
	const float Wake = FMath::Min(AArcIntro::WakeAlpha(GetWorld()), AArcEntremonde::WakeAlpha(GetWorld()));
	if (Wake < 1.f && Visual)
	{
		const float Lie = 1.f - Wake;
		Visual->SetRelativeRotation(FRotator(-85.f * Lie, 0.f, 8.f * FMath::Sin(Wake * PI)));
		bLyingForIntro = true;
	}
	else if (bLyingForIntro && Visual)
	{
		Visual->SetRelativeRotation(FRotator::ZeroRotator);
		bLyingForIntro = false;
	}

	// bruits de pas (sur chaque machine, ils résonnent dans le donjon)
	if (GetCharacterMovement()->IsMovingOnGround() && GetVelocity().Size2D() > 150.f)
	{
		StepTimer -= DeltaSeconds;
		if (StepTimer <= 0.f)
		{
			StepTimer = FMath::Clamp(200.f / float(GetVelocity().Size2D()), 0.24f, 0.55f); // une foulée de 2 m
			ArcSound::Step(this, GetActorLocation() - FVector(0, 0, 90), IsInWater(), IsLocallyControlled() ? 1.f : 0.6f);
		}
	}

	if (HasAuthority())
	{
		if (const FArcClassDef* C = ArcData::FindClass(ClassId))
		{
			Resource = FMath::Min(MaxResource, Resource + C->Regen * DeltaSeconds);
		}
		ArcPerks::TickStance(*this);
	}

	// Le saut : suspendu un instant au sommet si un coup part en l'air
	const bool bHang = bJump && JumpHold > 0.f && JumpLeft <= ArcJump::Time * 0.5f;
	if (bHang) JumpHold -= DeltaSeconds;
	else if (bJump) JumpLeft -= DeltaSeconds;
	if (bJump && JumpLeft <= 0.f && DashLeft <= 0.f) EndJump(); // héros d'un autre joueur

	// Charge / roulade : vitesse imposée des deux côtés (serveur et joueur local)
	if (bHang && DashLeft > 0.f) GetCharacterMovement()->Velocity = FVector::ZeroVector;
	else if (DashLeft > 0.f)
	{
		// la dernière image ne compte que pour sa part : la course a la même longueur à 30 comme à 190 images par seconde
		constexpr float Over = 1e-4f;
		const float Part = FMath::Min(1.f, DashLeft / FMath::Max(Over, DeltaSeconds));
		DashLeft = DashLeft <= Over ? 0.f : FMath::Max(Over, DashLeft - DeltaSeconds);
		UCharacterMovementComponent* M = GetCharacterMovement();
		// un bond monte puis redescend de deux mètres, quelle que soit la distance
		const float Up = LeapTime > 0.f ? 4.f * 200.f / LeapTime * (2.f * FMath::Clamp(DashLeft / LeapTime, 0.f, 1.f) - 1.f) : bJump ? ArcJump::Rise(DashLeft) : M->Velocity.Z;
		M->Velocity = FVector(DashDir.X * DashSpeed * Part, DashDir.Y * DashSpeed * Part, Up);
		if (!bJump || !IsCasting()) SetActorRotation(FRotator(0, DashDir.Rotation().Yaw, 0)); // en l'air, il se tourne vers ce qu'il attaque
		if (HasAuthority() && bDashHits)
		{
			const ArcPerks::FScope Scope(&DashAbility);
			for (AArcCharacterBase* C : ArcRules::CharactersIn(GetWorld(), GetActorLocation(), DashAbility.Radius, 200.f))
			{
				if (DashHit.Contains(C)) continue;
				if (!IsEnemyOf(C))
				{
					if (DashAbility.Heal <= 0.f) continue;
					DashHit.Add(C); // la vague soigne ceux qu'elle croise, et celui qu'elle porte
					AArcPlayerState::CreditHeal(this, C, C->Heal(DashAbility.Heal));
					continue;
				}
				DashHit.Add(C);
				FArcHit H;
				H.Damage = DashAbility.Damage * DamageScale();
				H.Element = DashAbility.Element;
				H.Stun = DashAbility.Stun;
				H.Bleed = DashAbility.Bleed;
				H.Mark = DashAbility.Mark;
				H.Push = DashAbility.Push > 0.f ? DashAbility.Push : 500.f;
				H.bHeavy = true;
				H.From = GetActorLocation() - DashDir * 100.f;
				C->ReceiveHit(H, this);
				if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastBurst(C->GetActorLocation(), 70.f, DashAbility.Color);
			}
		}
		if (DashLeft <= 0.f)
		{
			if (HasAuthority() && bDashHits) ArcPerks::DashEnd(*this, DashAbility, DashHit.Num());
			if (HasAuthority() && bLeap)
			{
				NovaHit(DashAbility, DamageScale());
				const FVector Ground = ArcRules::GroundPoint(GetWorld(), GetActorLocation());
				if (AArcGameState* GS = ArcRules::GS(this)) GS->MulticastBurst(Ground + FVector(0, 0, 40.f), 150.f, DashAbility.Color);
				if (DashAbility.bLeaveZone)
				{
					FArcZoneSpec Z;
					Z.Kind = DashAbility.LeaveKind; Z.Radius = DashAbility.LeaveRadius; Z.Duration = DashAbility.LeaveDuration; Z.Dps = DashAbility.LeaveDps; Z.Element = DashAbility.Element;
					ArcRules::SpawnZone(GetWorld(), Ground, Z, this);
				}
			}
			bDashHits = false;
			bLeap = false;
			LeapTime = 0.f;
			M->Velocity = FVector(0, 0, M->Velocity.Z);
			EndJump();
		}
	}
	// le frottement du sol raccourcirait la course, et plus encore quand les images sont longues
	GetCharacterMovement()->GroundFriction = DashLeft > 0.f ? 0.f : WalkFriction;
	GetCharacterMovement()->BrakingDecelerationWalking = DashLeft > 0.f ? 0.f : WalkBrake;

	if (IsLocallyControlled() && !AArcIntro::IsPlaying(GetWorld()) && !AArcEntremonde::IsWatching(GetWorld()) && !AArcCine::IsPlaying(GetWorld()))
	{
		// déplacement : stick prioritaire, sinon clic droit
		if (!StickMove.IsNearlyZero(0.15f))
		{
			bHasMoveTarget = false;
			AddMovementInput(FVector(StickMove.Y, StickMove.X, 0.f), StickMove.Size());
		}
		else if (bHasMoveTarget && CanAct())
		{
			FVector D = MoveTarget - GetActorLocation();
			D.Z = 0;
			if (D.Size() < 40.f) bHasMoveTarget = false;
			else AddMovementInput(D.GetSafeNormal(), 1.f);
		}
		if (GetVelocity().SizeSquared2D() > 1.e4f) LearnedNow |= 1u << ArcConfort::Move;
		if (BufferedSlot != INDEX_NONE)
		{
			if (GetWorld()->GetTimeSeconds() > BufferedUntil || TryCast(BufferedSlot)) BufferedSlot = INDEX_NONE;
		}
		if (bAttackHeld && !Guard->IsWanted())
		{
			TryCast(0);
		}
		TickAutoCast();
		UpdateShake(DeltaSeconds);
	}
	if (IsLocallyControlled()) UpdateView(DeltaSeconds);

	// petite animation de lancer
	CastAnim = FMath::Max(0.f, CastAnim - DeltaSeconds);
	if (Model)
	{
		const float T = CastAnim > 0.f ? 1.f - CastAnim / 0.25f : 1.f;
		const float Back = T < 0.2f ? T / 0.2f : 0.f;                                  // le sort est déjà parti : élan très court
		const float Strike = T < 0.2f || T >= 1.f ? 0.f : FMath::Min(1.f, (1.f - T) / 0.5f); // frappe, tient la pose, revient
		AnimateModel(DeltaSeconds, Back, Strike, 0.f, Wake < 0.5f);
	}
	if (WeaponPivot)
	{
		const float K = FMath::Sin((CastAnim / 0.25f) * PI);
		WeaponPivot->SetRelativeRotation(FRotator(-60.f * K, -40.f * K, 0));
	}
}

void AArcHero::Spare(float Seconds)
{
	InvulnUntil = FMath::Max(InvulnUntil, Arc::Now(this) + Seconds);
}

void AArcHero::ClientResetMove_Implementation()
{
	bHasMoveTarget = false;
	StickMove = FVector2D::ZeroVector;
	DashLeft = 0.f;
	EndJump();
}
