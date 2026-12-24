// Essai automatique du bouclier du guerrier : Outils/essai_ath.ps1 -Classes parade. Chaque règle est jouée une fois.
#include "ArcEssaiAth.h"
#include "ArcAbilities.h"
#include "ArcGuard.h"
#include "ArcHero.h"
#include "ArcMonster.h"
#include "ArcPlayerController.h"
#include "ArcProjectile.h"
#include "ArcStatusComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

void AArcEssaiAth::Parade(AArcPlayerController* PC, AArcHero* H)
{
	UWorld* W = GetWorld();
	UArcGuard* G = H->GetGuard();
	const FVector Here = H->GetActorLocation();
	const auto Hit = [&](const FVector& Side, float Damage) // un coup de corps à corps du gobelin d'essai ; rend les dégâts passés
	{
		if (!Foe.IsValid()) return -1.f;
		Foe->SetActorLocation(Here + Side * 150.f, false, nullptr, ETeleportType::TeleportPhysics);
		FArcHit A;
		A.Damage = Damage;
		A.From = Foe->GetActorLocation();
		A.Element = EArcElement::Fire;
		return H->ReceiveHit(A, Foe.Get());
	};
	const FVector Front = FVector::ForwardVector;
	const auto Shoot = [&]() // une flèche du squelette d'essai vers le héros
	{
		FArcAbility A;
		A.Id = TEXT("monstre");
		A.Damage = 12.f; A.Speed = 1500.f; A.Size = 14.f; A.Life = 3.f; A.bArrow = true;
		A.Color = FLinearColor(0.8f, 0.75f, 0.6f);
		const FVector From = Foe->GetActorLocation() - Front * 70.f;
		AArcProjectile::Launch(W, A, From, (Here - From).GetSafeNormal2D(), Foe.Get());
	};
	H->bBotAim = true; // la souris ne vise plus : le bouclier regarde toujours devant
	H->SetAim(Here + Front * 500.f);
	if (H->GetOffers().Num() > 0) { H->ChooseOffer(0); return; }

	switch (Step)
	{
	case 0:
		H->ChooseClass(0);
		H->bGodMode = true;
		Check(G->CanUse(), TEXT("le guerrier a un bouclier"));
		PC->Arc_Tuer();
		Next(0.6);
		break;
	case 1: // seul le gobelin d'essai reste, étourdi pour ne pas gêner
		Foe = AArcMonster::SpawnMonster(W, EArcMonsterKind::Gobelin, Here + Front * 150.f, 50.f);
		Check(Foe.IsValid(), TEXT("gobelin d'essai"));
		if (Foe.IsValid()) Foe->AddStatus(EArcStatus::Stunned, 60.f);
		Check(Hit(Front, 20.f) > 10.f, TEXT("sans bouclier, le coup passe"));
		H->GetStatus()->Clear();
		G->Press();
		Check(G->IsUp(), TEXT("le bouclier se leve des l'appui"));
		Check(Hit(Front, 20.f) == 0.f, TEXT("juste apres l'appui : pare, aucun degat"));
		Check(Foe.IsValid() && Foe->HasStatus(EArcStatus::Marked) && Foe->HasStatus(EArcStatus::Stunned), TEXT("l'attaquant est sonne et marque"));
		Check(!H->HasStatus(EArcStatus::Burning), TEXT("l'element est arrete aussi"));
		Next(0.08);
		break;
	case 2: Photo(TEXT("1_parade")); Next(0.6); break;
	case 3:
	{
		const float Before = H->GetResource();
		Check(G->IsUp(), TEXT("le bouclier reste leve"));
		Check(FVector::DotProduct(Front, H->GetActorForwardVector()) > 0.9f, TEXT("le heros fait face la ou il vise"));
		Check(Hit(Front, 20.f) <= 20.f * G->Tuning.Leak + 1.f && H->GetResource() < Before, FString::Printf(TEXT("tenu : bloque contre %.0f de rage"), Before - H->GetResource()));
		Next(0.1);
		break;
	}
	case 4: Photo(TEXT("2_bloque")); Next(0.5); break;
	case 5:
		Check(Hit(-Front, 20.f) > 10.f, TEXT("dans le dos, le coup passe"));
		H->GetStatus()->Clear();
		G->Release();
		Check(!G->IsUp(), TEXT("relache : bouclier baisse"));
		if (Foe.IsValid()) Foe->Destroy();
		Next(0.8);
		break;
	case 6: // un vrai tir de squelette, renvoyé
	{
		// SpawnMonster ajoute déjà la demi-hauteur, d'où les 90 en moins
		Foe = AArcMonster::SpawnMonster(W, EArcMonsterKind::Squelette, Here + Front * 600.f - FVector(0, 0, 90.f), 50.f);
		if (!Foe.IsValid()) { Check(false, TEXT("squelette d'essai")); Next(0.1); break; }
		Foe->AddStatus(EArcStatus::Stunned, 60.f);
		FoeLife = Foe->GetHealth();
		Shoot();
		Next(0.0);
		break;
	}
	case 7: // appuie quand la flèche est à moins d'un dixième de seconde
	{
		bool bFlying = false;
		for (TActorIterator<AArcProjectile> It(W); It; ++It)
		{
			if (!It->IsHostileTo(H)) continue;
			bFlying = true;
			if (FVector::Dist2D(It->GetActorLocation(), Here) < 260.f) { G->Press(); Next(0.12); return; }
		}
		if (!bFlying) { Check(false, TEXT("la fleche a disparu avant d'arriver")); Next(0.1); }
		break;
	}
	case 8: Photo(TEXT("3_renvoi")); Next(0.9); break;
	case 9:
		Check(Foe.IsValid() && Foe->GetHealth() < FoeLife, FString::Printf(TEXT("la fleche renvoyee blesse le tireur (%.0f)"), Foe.IsValid() ? FoeLife - Foe->GetHealth() : 0.f));
		if (!Foe.IsValid()) { Finish(); break; }
		Shoot(); // il tient toujours : celle-ci est bloquée
		FoeLife = H->GetResource();
		Next(0.0);
		break;
	case 10: // la rage remonte toute seule : seul un blocage la fait baisser d'une image à l'autre
	{
		const float Rage = H->GetResource();
		bool bFlying = false;
		for (TActorIterator<AArcProjectile> It(W); It; ++It) bFlying |= It->IsHostileTo(H);
		if (Rage >= FoeLife && bFlying) { FoeLife = Rage; return; }
		Check(Rage < FoeLife && G->IsUp(), TEXT("tenu : la fleche est bloquee contre de la rage"));
		Next(0.3);
		break;
	}
	case 11: // un choc énorme vide la rage
		Hit(Front, H->GetMaxHealth() * 2.f);
		Check(!G->IsUp() && H->HasStatus(EArcStatus::Stunned), TEXT("plus de rage : garde brisee, heros sonne"));
		Next(0.1);
		break;
	case 12: Photo(TEXT("4_garde_brisee")); Next(1.2); break;
	case 13:
		G->Release();
		H->ChooseClass(1);
		G->Press();
		Check(!G->CanUse() && !G->IsUp(), TEXT("les autres classes n'ont pas de bouclier"));
		Next(0.1);
		break;
	default: Finish(); break;
	}
}
