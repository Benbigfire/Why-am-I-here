#include "ArcRelics.h"
#include "ArcHero.h"
#include "ArcAbilities.h"
#include "ArcGameState.h"
#include "ArcPickup.h"
#include "ArcRules.h"
#include "ArcSave.h"
#include "ArcShop.h"
#include "ArcShopCore.h"
#include "ArcStatusComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

namespace ArcRelics
{
	const TArray<FArcRelicDef>& All()
	{
		using namespace ArcShop;
		static const TArray<FArcRelicDef> List = {
			{ TEXT("Bottes"), TEXT("Botte percée"), TEXT("Ta roulade laisse des flaques d'eau : elles mouillent et conduisent la foudre."), PriceSmall, FLinearColor(0.25f, 0.6f, 1.f) },
			{ TEXT("Braise"), TEXT("Braise de poche"), TEXT("Ta roulade laisse le sol en feu derrière toi."), PriceSmall, FLinearColor(1.f, 0.4f, 0.15f) },
			{ TEXT("Canard"), TEXT("Canard de bain"), TEXT("Mouillé ou les pieds dans l'eau, tu fais 30 % de dégâts en plus."), PriceSmall, FLinearColor(1.f, 0.8f, 0.2f) },
			{ TEXT("Soupe"), TEXT("Soupe tiède"), TEXT("Après 4 secondes sans être touché, ta vie remonte toute seule."), PriceSmall, FLinearColor(0.5f, 0.9f, 0.35f) },
			{ TEXT("Ressorts"), TEXT("Semelles à ressort"), TEXT("Tu cours 10 % plus vite et tu peux rouler deux fois plus souvent."), PriceSmall, FLinearColor(0.7f, 1.f, 0.45f) },
			{ TEXT("Champignon"), TEXT("Gros champignon"), TEXT("Ta vie maximale augmente de 25 %."), PriceSmall, FLinearColor(1.f, 0.35f, 0.4f) },
			{ TEXT("Tirelire"), TEXT("Tirelire"), TEXT("Tu gagnes 15 % de pièces en plus jusqu'à la fin de la partie."), PriceBank, FLinearColor(1.f, 0.55f, 0.7f) },
			{ TEXT("Ficelle"), TEXT("Ficelle de copains"), TEXT("Près d'un allié, tu reçois 25 % de dégâts en moins."), PriceSmall, FLinearColor(1.f, 0.5f, 0.65f), true },
			{ TEXT("Paratonnerre"), TEXT("Paratonnerre"), TEXT("Quand on te frappe, la foudre tombe sur l'attaquant (toutes les 3 secondes)."), PriceMid, FLinearColor(1.f, 0.88f, 0.25f) },
			{ TEXT("Couvercle"), TEXT("Couvercle de casserole"), TEXT("Bloque un coup tout seul, toutes les 12 secondes."), PriceMid, FLinearColor(0.65f, 0.75f, 0.9f) },
			{ TEXT("Petards"), TEXT("Pétards de poche"), TEXT("Un ennemi battu sur trois explose et brûle ses voisins."), PriceMid, FLinearColor(1.f, 0.35f, 0.2f) },
			{ TEXT("Glacon"), TEXT("Glaçon éternel"), TEXT("Un coup sur six refroidit l'ennemi. Mouillé, il gèle."), PriceMid, FLinearColor(0.4f, 0.85f, 1.f) },
			{ TEXT("Sablier"), TEXT("Sablier recollé"), TEXT("Tes sorts se rechargent 15 % plus vite."), PriceMid, FLinearColor(0.75f, 0.55f, 1.f) },
			{ TEXT("Coeur"), TEXT("Cœur de rechange"), TEXT("Une fois par étage, tu te relèves au lieu de tomber, avec la moitié de ta vie."), PriceBig, FLinearColor(1.f, 0.3f, 0.35f) },
			{ TEXT("Dentier"), TEXT("Dentier de vampire"), TEXT("Tes coups te rendent 4 % des dégâts en vie."), PriceBig, FLinearColor(0.9f, 0.2f, 0.35f) },
		};
		return List;
	}

	const FArcRelicDef* Find(FName Id)
	{
		return All().FindByPredicate([Id](const FArcRelicDef& D) { return D.Id == Id; });
	}
}

UArcRelicBag::UArcRelicBag()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bTickEvenWhenPaused = true; // recycler en lisant sa fiche
	SetIsReplicatedByDefault(true);
}

void UArcRelicBag::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UArcRelicBag, Gold);
	DOREPLIFETIME(UArcRelicBag, Owned);
	DOREPLIFETIME(UArcRelicBag, LidReadyAt);
	DOREPLIFETIME(UArcRelicBag, HeartFloor);
}

AArcHero* UArcRelicBag::Hero() const { return Cast<AArcHero>(GetOwner()); }

void UArcRelicBag::Say(const FString& Text, const FLinearColor& Color) const
{
	AArcGameState* G = ArcRules::GS(this);
	if (G && GetOwner()) G->MulticastText(GetOwner()->GetActorLocation() + FVector(0, 0, 130), Text, Color, true);
}

void UArcRelicBag::OnRep_Owned()
{
	if (AArcHero* H = Hero()) H->RebuildKit();
}

bool UArcRelicBag::IsReady(FName Id) const
{
	if (Id == FName(TEXT("Couvercle"))) return Arc::Now(this) >= LidReadyAt;
	if (Id == FName(TEXT("Coeur")))
	{
		const AArcGameState* G = ArcRules::GS(this);
		return !G || HeartFloor != G->Floor;
	}
	return true;
}

// ------------------------------------------------------------------------------------------------
// Pièces et achat
// ------------------------------------------------------------------------------------------------

int32 UArcRelicBag::AddGold(int32 Amount)
{
	Earned += Amount;
	Change += Amount * (Has(TEXT("Tirelire")) ? 1.15f : 1.f);
	const int32 Whole = FMath::FloorToInt32(Change);
	Change -= Whole;
	Gold += Whole;
	return Whole;
}

void UArcRelicBag::PayAll(const UWorld* W, int32 Amount)
{
	if (Amount <= 0) return;
	AArcGameState* G = ArcRules::GS(W);
	for (TActorIterator<AArcHero> It(W); It; ++It)
	{
		const int32 Got = It->GetRelics()->AddGold(Amount);
		// petites sommes : un chiffre, et deux caisses de suite font grossir le même ; grosses sommes : en toutes lettres
		const FString Text = Got < 10 ? FString::Printf(TEXT("+%d"), Got) : FString::Printf(TEXT("+%d pièces"), Got);
		if (G && Got > 0) G->MulticastText(It->GetActorLocation() + FVector(0, 0, 150), Text, FLinearColor(1.f, 0.72f, 0.18f), true);
	}
}

void UArcRelicBag::DebugFill(int32 Count)
{
	const AGameStateBase* GS = GetWorld()->GetGameState();
	const bool bCoop = GS && GS->PlayerArray.Num() > 1;
	TArray<FName> Pool;
	for (const FArcRelicDef& D : ArcRelics::All()) if (bCoop || !D.bCoopOnly) Pool.Add(D.Id);
	Owned.Reset();
	HeartFloor = 0;
	while (Owned.Num() < Count && Pool.Num() > 0)
	{
		const int32 I = FMath::RandRange(0, Pool.Num() - 1);
		Owned.Add(Pool[I]);
		Pool.RemoveAt(I);
	}
}

void UArcRelicBag::StoreTo(FArcSavedRun& Run) const
{
	Run.Relics = Owned;
	Run.Gold = Gold;
	Run.Earned = Earned;
	Run.Change = Change;
}

void UArcRelicBag::RestoreFrom(const FArcSavedRun& Run)
{
	Owned.Reset();
	for (const FName& Id : Run.Relics) if (ArcRelics::Find(Id)) Owned.AddUnique(Id);
	Gold = FMath::Max(0, Run.Gold);
	Earned = FMath::Max(0, Run.Earned);
	Change = Run.Change;
	HeartFloor = 0;
}

void UArcRelicBag::CatchUp(const UWorld* W)
{
	int32 Most = 0;
	for (TActorIterator<AArcHero> It(W); It; ++It) Most = FMath::Max(Most, It->GetRelics()->Earned);
	for (TActorIterator<AArcHero> It(W); It; ++It)
	{
		UArcRelicBag* B = It->GetRelics();
		if (B->Earned < Most) B->AddGold(Most - B->Earned);
	}
}

bool UArcRelicBag::PressBuy(bool bShop)
{
	const AArcHero* H = Hero();
	const AArcShop* Shop = bShop ? AArcShop::Find(GetWorld()) : nullptr;
	if (!H || H->IsDead() || H->IsChoosing()) return false;
	const int32 I = Shop ? Shop->StandNear(*H) : INDEX_NONE;
	const FArcRelicDef* D = Shop ? Shop->RelicAt(I) : nullptr;
	if (!D || Has(D->Id)) // rien à acheter ici : un objet en double, sinon le bouton redevient une roulade
	{
		Recycling = Recyclable();
		Held = 0.f;
		return Recycling.IsValid();
	}
	Holding = I;
	Held = 0.f;
	return true;
}

bool UArcRelicBag::IsCalm() const
{
	const AArcGameState* G = ArcRules::GS(this);
	return G && (G->Phase == EArcPhase::Intermission || G->Phase == EArcPhase::Descent);
}

const AArcPickup* UArcRelicBag::GetRecycling() const { return Recycling.Get(); }

AArcPickup* UArcRelicBag::Recyclable() const
{
	const AArcHero* H = Hero();
	AArcPickup* P = H && !H->IsDead() && IsCalm() ? AArcPickup::NearestItem(*H, RecycleReach) : nullptr;
	return P && P->IsOwnedBy(*H) ? P : nullptr;
}

void UArcRelicBag::ServerRecycle_Implementation(AArcPickup* Item)
{
	AArcHero* H = Hero();
	if (!H || H->IsDead() || !IsCalm() || !IsValid(Item) || Item->IsActorBeingDestroyed() || !Item->IsOwnedBy(*H)) return;
	if (FVector::Dist(H->GetActorLocation(), Item->GetActorLocation()) > RecycleReach + 80.f) return; // petite tolérance réseau
	const int32 Price = Item->RecyclePrice();
	Gold += Price; // hors de Earned : CatchUp ne doit pas payer les autres pour ça
	H->ForceNetUpdate();
	const FVector At = Item->GetActorLocation();
	Item->Destroy();
	if (AArcGameState* G = ArcRules::GS(this)) G->MulticastSound(EArcSfx::Chest, At, 0.5f, false);
	Say(FString::Printf(TEXT("+%d pièces"), Price), FLinearColor(1.f, 0.72f, 0.15f));
}

void UArcRelicBag::ServerBuy_Implementation(uint8 Stand)
{
	AArcHero* H = Hero();
	AArcShop* Shop = AArcShop::Find(GetWorld());
	const FArcRelicDef* D = Shop ? Shop->RelicAt(Stand) : nullptr;
	if (!H || !D || H->IsDead() || Has(D->Id) || Gold < D->Price) return;
	if (FVector::Dist2D(H->GetActorLocation(), Shop->StandLocation(Stand)) > ArcShop::Reach + 80.f) return; // petite tolérance réseau
	Gold -= D->Price;
	Owned.Add(D->Id);
	H->RebuildKit();
	H->ForceNetUpdate();
	Shop->MulticastSold(Stand);
	if (AArcGameState* G = ArcRules::GS(this))
	{
		G->MulticastBurst(Shop->StandLocation(Stand) + FVector(0, 0, 90), 110.f, D->Color);
		G->MulticastPillar(H->GetActorLocation(), 60.f, D->Color);
		G->MulticastFeed(FString::Printf(TEXT("%s achète : %s"), *H->GetDisplayName(), *D->Name), H->GetPlayerColor());
	}
}

void UArcRelicBag::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	AArcHero* H = Hero();
	const bool bPaused = GetWorld()->IsPaused();
	if (!H || (bPaused && !H->IsReading())) return;

	if (Holding != INDEX_NONE)
	{
		const AArcShop* Shop = AArcShop::Find(GetWorld());
		const FArcRelicDef* D = Shop && !H->IsDead() && Shop->StandNear(*H) == Holding ? Shop->RelicAt(Holding) : nullptr;
		if (!D || Has(D->Id) || H->IsChoosing()) ReleaseBuy();
		else if (Gold >= D->Price) // sinon l'appui ne se remplit pas : la fiche dit combien il manque
		{
			Held += DeltaTime;
			if (Held >= HoldTime)
			{
				ServerBuy(uint8(Holding));
				ReleaseBuy();
			}
		}
	}

	if (Recycling.IsValid())
	{
		if (H->IsChoosing() || Recyclable() != Recycling.Get()) ReleaseBuy(); // parti plus loin, ou le combat commence
		else if ((Held += DeltaTime) >= HoldTime)
		{
			ServerRecycle(Recycling.Get());
			ReleaseBuy();
		}
	}

	if (bPaused || !H->HasAuthority()) return;
	// toute perte de vie compte comme un coup, brûlure et poison compris
	const double Now = Arc::Now(this);
	if (H->GetHealth() < LastHealth - 0.01f) LastHurt = Now;
	if (Has(TEXT("Soupe")) && !H->IsDead() && Now - LastHurt > 4.0) H->Heal(H->GetMaxHealth() * 0.02f * DeltaTime, false);
	LastHealth = H->GetHealth();
}

// ------------------------------------------------------------------------------------------------
// Effets
// ------------------------------------------------------------------------------------------------

void UArcRelicBag::ApplyTo(FArcKit& Kit) const
{
	if (Has(TEXT("Champignon"))) Kit.MaxHealthMul *= 1.25f;
	if (Has(TEXT("Ressorts"))) Kit.SpeedMul *= 1.1f;
	if (Has(TEXT("Sablier")))
	{
		for (int32 i = 1; i < Kit.Abilities.Num(); ++i) Kit.Abilities[i].Cooldown *= 0.85f; // pas l'attaque de base
	}
}

float UArcRelicBag::IncomingMul(const FArcHit& Hit)
{
	const AArcHero* H = Hero();
	if (!H || Hit.Damage <= 0.f) return 1.f;
	if (!Hit.bDot && Has(TEXT("Couvercle")) && Arc::Now(this) >= LidReadyAt)
	{
		LidReadyAt = Arc::Now(this) + LidDelay;
		Say(TEXT("Bloqué !"), FLinearColor(0.75f, 0.85f, 1.f));
		if (AArcGameState* G = ArcRules::GS(this))
		{
			G->MulticastBurst(H->GetActorLocation(), 110.f, FLinearColor(0.7f, 0.8f, 1.f));
			G->MulticastSound(EArcSfx::Anvil, H->GetActorLocation(), 0.6f, false);
		}
		return 1.e-6f; // et pas 0, qui afficherait aussi « Immunisé »
	}
	if (Has(TEXT("Ficelle")))
	{
		for (TActorIterator<AArcHero> It(GetWorld()); It; ++It)
		{
			if (*It != H && !It->IsDead() && FVector::Dist2D(It->GetActorLocation(), H->GetActorLocation()) < 700.f) return 0.75f;
		}
	}
	return 1.f;
}

float UArcRelicBag::OutgoingMul() const
{
	const AArcHero* H = Hero();
	return H && Has(TEXT("Canard")) && (H->IsInWater() || H->HasStatus(EArcStatus::Wet)) ? 1.3f : 1.f;
}

void UArcRelicBag::OnDodge(const FVector& Dir)
{
	AArcHero* H = Hero();
	const bool bWet = Has(TEXT("Bottes")), bFire = Has(TEXT("Braise"));
	if (!H || (!bWet && !bFire)) return;
	// les deux à la fois s'annuleraient : une roulade mouille, la suivante brûle
	const bool bPuddle = bWet && (!bFire || bPuddleNext);
	bPuddleNext = !bPuddle;
	FArcZoneSpec Z;
	Z.Kind = bPuddle ? EArcZoneKind::Puddle : EArcZoneKind::Fire;
	Z.Radius = bPuddle ? 170.f : 150.f;
	Z.Duration = bPuddle ? 6.f : 2.5f;
	if (!bPuddle)
	{
		Z.Element = EArcElement::Fire;
		Z.Dps = 10.f * H->DamageScale();
	}
	ArcRules::SpawnZone(GetWorld(), H->GetActorLocation(), Z, H);
	ArcRules::SpawnZone(GetWorld(), H->GetActorLocation() + Dir.GetSafeNormal2D() * 230.f, Z, H);
}

void UArcRelicBag::OnHurt(AArcCharacterBase* Source)
{
	AArcHero* H = Hero();
	if (!H || !Source || !Has(TEXT("Paratonnerre")) || Arc::Now(this) < ThunderReadyAt || !H->IsEnemyOf(Source)) return;
	ThunderReadyAt = Arc::Now(this) + 3.0;
	// à l'image suivante : l'attaquant est encore en train de donner son coup
	const TWeakObjectPtr<AArcCharacterBase> Foe = Source;
	GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(H, [H, Foe]()
	{
		if (!Foe.IsValid() || Foe->IsDead()) return;
		if (AArcGameState* G = ArcRules::GS(H))
		{
			G->MulticastBeam(H->GetCenter(), Foe->GetCenter(), Arc::ElementColor(EArcElement::Lightning), true);
			G->MulticastSound(EArcSfx::Zap, Foe->GetActorLocation(), 0.7f, false);
		}
		FArcHit Hit;
		Hit.Damage = 20.f * H->DamageScale();
		Hit.Element = EArcElement::Lightning;
		Hit.From = H->GetActorLocation();
		Foe->ReceiveHit(Hit, H);
	}));
}

void UArcRelicBag::OnDealtHit(AArcCharacterBase* Victim, const FArcHit& Hit, float Amount, bool bKilled)
{
	AArcHero* H = Hero();
	if (!H || !Victim) return;
	if (Has(TEXT("Dentier"))) H->Heal(Amount * 0.04f, false);
	if (Has(TEXT("Glacon")) && !bKilled && ++Hits % 6 == 0) Victim->ApplyElement(EArcElement::Cold, H);
	if (bKilled && Has(TEXT("Petards")) && FMath::FRand() < 1.f / 3.f)
	{
		const FVector At = Victim->GetActorLocation();
		FTimerHandle T;
		GetWorld()->GetTimerManager().SetTimer(T, FTimerDelegate::CreateWeakLambda(H, [H, At]()
		{
			ArcRules::Explode(H->GetWorld(), At, 260.f, 22.f * H->DamageScale(), EArcElement::Fire, H);
		}), 0.18f, false);
	}
}

bool UArcRelicBag::CheatDeath()
{
	AArcHero* H = Hero();
	if (!H || !Has(TEXT("Coeur")) || !IsReady(TEXT("Coeur"))) return false;
	AArcGameState* G = ArcRules::GS(this);
	HeartFloor = G ? G->Floor : 0;
	H->GetStatus()->Clear();
	H->Health = FMath::RoundToFloat(H->GetMaxHealth() * 0.5f);
	H->InvulnUntil = Arc::Now(this) + 2.0;
	Say(TEXT("Pas encore !"), FLinearColor(1.f, 0.4f, 0.45f));
	if (G)
	{
		G->MulticastPillar(H->GetActorLocation(), 80.f, FLinearColor(1.f, 0.35f, 0.4f));
		G->MulticastSound(EArcSfx::Summon, H->GetActorLocation(), 0.8f, false);
	}
	return true;
}

// ------------------------------------------------------------------------------------------------
// Ce que le héros demande à son sac
// ------------------------------------------------------------------------------------------------

float AArcHero::OutgoingDamageMul(EArcElement El) const { return Super::OutgoingDamageMul(El) * Relics->OutgoingMul() * DrunkMul(); }
void AArcHero::OnHurt(AArcCharacterBase* Source) { Relics->OnHurt(Source); }
bool AArcHero::CheatDeath() { return Relics->CheatDeath(); }
