// Essai de la table de fabrication (-ArcEssaiAth=table) : la tour ne change pas, l'établi, fabriquer et payer, l'arme en main et ses coups,
// changer d'arme, la défaire, la première arme, la reprise de la partie, et les vraies armes trouvées dans les bâtiments. Son fichier de sauvegarde est à part.
// Les gestes de la souris et de la manette sont vérifiés sans Unreal : Outils/VerifTable.
#include "ArcEssaiAth.h"
#include "ArcArena.h"
#include "ArcEmpreinte.h"
#include "ArcForge.h"
#include "ArcGameMode.h"
#include "ArcHero.h"
#include "ArcMonster.h"
#include "ArcOuestCore.h"
#include "ArcPateCore.h"
#include "ArcPlayerController.h"
#include "ArcSac.h"
#include "ArcSave.h"
#include "ArcTable.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"

void AArcEssaiAth::Craft(AArcPlayerController* PC, AArcHero* H)
{
	using ArcTable::EAct;
	UWorld* W = GetWorld();
	AArcGameMode* GM = W->GetAuthGameMode<AArcGameMode>();
	UArcTable* Table = UArcTable::Get(W);
	UArcForge* Forge = H->GetForge();
	UArcSac* Sac = UArcSac::Of(H);
	if (!GM || !Table || !Forge || !Sac) { Check(false, TEXT("pas de table")); Finish(); return; }
	const auto Go = [H](float X, float Y) { H->TeleportTo(FVector(X, Y, AArcArena::FloorHeight(FVector(X, Y, 0.f)) + 150.f), FRotator(0.f, 180.f, 0.f)); H->ClientResetMove(); }; // face à la caméra
	const auto Basic = [H]() { return H->GetKit().Abilities.Num() > 0 ? H->GetKit().Abilities[0] : FArcAbility(); };
	/** Une épée étirée à la manette : il attrape la boule et tire vers le haut. */
	const auto Sword = [Table](int32 Color)
	{
		ArcTable::FTable& T = Table->Edit();
		T.Layout(1920.0, true);
		if (!T.IsFirst()) T.Do(EAct::Clay, Color);
		T.Nudge(-30.0, -30.0); // au coin, puis sur la boule
		T.Nudge(9.3, 4.6 + ArcTable::FTable::HandY + 1.3);
		T.Down();
		T.Nudge(0.0, 2.7);
		T.Up();
	};

	switch (Step)
	{
	case 0:
		UArcSave::bInTests = true;
		IFileManager::Get().Delete(*UArcSave::File());
		IFileManager::Get().Delete(*UArcSave::Backup());
		H->ChooseClass(0);
		H->bGodMode = true;
		Next(1.0);
		break;
	case 1:
		Check(Forge->PutExample(TEXT("epee")) && Forge->Num() == 1 && Forge->InHand() == 0, TEXT("une arme existe"));
		Next(0.5);
		break;
	case 2:
		Check(!Forge->IsWorn() && !UArcForge::IsForged(Basic().Id), TEXT("dans la tour, l'attaque de la classe ne change pas"));
		Check(Table->Open(PC) && Table->Edit().IsClosed(), TEXT("le tapis s'y regarde, sans rien fabriquer"));
		Table->Answer(Table->Edit().Do(EAct::Leave));
		Check(!UArcTable::IsOpen(W) && Forge->Num() == 1, TEXT("et rien n'a change"));
		Forge->Remove(0);
		GM->HandleDebug(PC, TEXT("ouest"), TEXT("0"), FVector::ZeroVector);
		Next(2.5);
		break;
	case 3:
		Check(Forge->Num() == 0 && !Forge->IsWorn(), TEXT("sans arme fabriquee, il garde celle de sa classe"));
		for (int32 c = 0; c < ArcPate::Colors; ++c) Sac->Add(c, 3);
		Go(ArcOuest::Bench.X - 210.f, ArcOuest::Bench.Y);
		Next(1.0);
		break;
	case 4:
		Check(AArcEtabli::Near(*H) != nullptr, TEXT("l'etabli est la"));
		Photo(TEXT("1_etabli"));
		Next(0.5);
		break;
	case 5:
		Check(AArcEtabli::Press(*H) && UArcTable::IsOpen(W) && W->IsPaused(), TEXT("il ouvre le tapis, le jeu attend"));
		Next(0.6);
		break;
	case 6:
		Sword(ArcTable::Orange);
		Next(1.0);
		break;
	case 7:
		Check(Table->Edit().Form() == ArcTable::Epee, TEXT("une epee reconnue"));
		Photo(TEXT("2_epee_table"));
		Next(0.5);
		break;
	case 8:
	{
		const std::array<int, ArcTable::NumClay> Mix = ArcTable::Clay(Table->Edit().Weapon());
		Table->Answer(Table->Edit().Do(EAct::Press));
		Check(!UArcTable::IsOpen(W) && !W->IsPaused(), TEXT("pressee : le jeu reprend"));
		Check(Forge->Num() == 1 && Forge->InHand() == 0 && Forge->Find(TEXT("epee")) == 0, TEXT("elle est en main"));
		bool bPaid = true;
		for (int32 c = 0; c < ArcPate::Colors; ++c) bPaid &= Sac->Count(c) == 3 - Mix[size_t(c)];
		Check(bPaid, TEXT("payee avec la pate du sac"));
		Next(0.8);
		break;
	}
	case 9:
		Check(Forge->IsWorn() && !Forge->IsStale() && Basic().Id == FName(TEXT("forge_epee")) && Basic().Element == EArcElement::Fire && Basic().Damage > 5.f, TEXT("elle remplace l'attaque de base"));
		Photo(TEXT("3_epee_main"));
		Next(0.5);
		break;
	case 10:
		Foe = AArcMonster::SpawnMonster(W, EArcMonsterKind::Ogre, H->GetActorLocation() + FVector(-190.f, 0.f, 0.f), 1.f, 0.01f);
		FoeLife = Foe.IsValid() ? Foe->GetHealth() : 0.f;
		if (Foe.IsValid()) H->SetAim(Foe->GetActorLocation());
		Check(H->TryCast(0), TEXT("il frappe"));
		Next(0.13);
		break;
	case 11:
		Photo(TEXT("4_epee_coup"));
		Next(0.6);
		break;
	case 12:
		Check(Foe.IsValid() && Foe->GetHealth() < FoeLife, TEXT("le coup porte"));
		if (Foe.IsValid()) Foe->Destroy();
		Trio = 0;
		Next(4.0); // le calme revient
		break;
	case 13:
	{
		// toutes les formes, en main, l'une apres l'autre
		static const TCHAR* const All[] = { TEXT("marteau"), TEXT("lance"), TEXT("hache"), TEXT("arc"), TEXT("bouclier"), TEXT("arbalete"), TEXT("lancepierre"), TEXT("guitare"), TEXT("baton"), TEXT("poings"), TEXT("pioche"), TEXT("truc") };
		if (Shot == 0)
		{
			if (Trio >= int32(UE_ARRAY_COUNT(All))) { Next(0.5); break; }
			Check(Forge->PutExample(All[Trio]), FString(TEXT("une arme de plus : ")) + All[Trio]);
			Shot = 1;
			Until = FPlatformTime::Seconds() + 0.6;
		}
		else if (Shot == 1)
		{
			Check(Basic().Id == FName(*(FString(TEXT("forge_")) + All[Trio])), FString(TEXT("en main : ")) + All[Trio]);
			H->SetAim(H->GetActorLocation() + FVector(-600.f, 0.f, 0.f));
			H->TryCast(0);
			Shot = 2;
			Until = FPlatformTime::Seconds() + 0.14;
		}
		else
		{
			Photo(*(FString(TEXT("5_")) + All[Trio]));
			Shot = 0;
			++Trio;
			Until = FPlatformTime::Seconds() + 0.9;
		}
		break;
	}
	case 14:
		while (Forge->Num() > 1) Forge->Remove(Forge->Num() - 1);
		Check(Forge->InHand() == 0, TEXT("il reprend celle qui reste"));
		Next(0.6);
		break;
	case 15:
	{
		// défaire : l'arme refondue, tout revient dans le sac
		const int32 Was = Sac->Total(), Worth = ArcTable::Cost(Forge->Weapon(0).Ps);
		Check(Table->Open(PC) && !Table->Edit().IsClosed() && !Table->Edit().IsBare(), TEXT("le tapis montre l'arme en main"));
		ArcTable::FTable& T = Table->Edit();
		T.Do(EAct::Melt);
		Check(T.IsBare(), TEXT("elle est defaite"));
		Table->Answer(T.Do(EAct::Leave));
		Check(!UArcTable::IsOpen(W) && Forge->Num() == 0 && Sac->Total() == FMath::Min(Sac->GetMax(), Was + Worth), TEXT("la pate revient dans le sac"));
		Next(0.6);
		break;
	}
	case 16:
	{
		Check(!Forge->IsWorn() && !UArcForge::IsForged(Basic().Id), TEXT("sans arme, l'attaque de la classe revient"));
		const int32 Was = Sac->Total();
		Check(Table->Open(PC, EArcTableMode::First), TEXT("la premiere arme"));
		Table->Answer(Table->Edit().Do(EAct::Leave));
		Check(UArcTable::IsOpen(W), TEXT("on ne la quitte pas sans arme"));
		Sword(ArcTable::Orange);
		Table->Answer(Table->Edit().Do(EAct::Press));
		Check(Forge->Num() == 1 && Sac->Total() == Was, TEXT("sa pate est fournie"));
		Next(2.0);
		break;
	}
	case 17:
		Check(UArcSave::Read(Kept) && Kept.Forged.Num() == 1 && Kept.ForgedInHand == 0 && Kept.Forged[0].Pull.Num() == 7, TEXT("elle est dans la sauvegarde"));
		Check(GM->ResumeRun(), TEXT("reprise de la partie"));
		Next(2.5);
		break;
	case 18:
		Check(Forge->Num() == 1 && Forge->InHand() == 0 && Forge->IsWorn() && Forge->Get(0).Form == Kept.Forged[0].Form, TEXT("la partie reprise l'a en main"));
		Photo(TEXT("6_reprise"));
		Trio = 0;
		Shot = 0;
		Next(0.5);
		break;
	case 19:
	{
		// les vraies armes, dans leurs batiments : une par passage, puis la reprise
		const std::vector<ArcMap::FRelic>& All = AArcArena::Plan().Relics;
		if (size_t(Trio) >= All.size()) { Check(!All.empty(), TEXT("des armes sont posees dans l'Ouest")); Shot = 0; Next(1.5); break; }
		const ArcMap::FRelic& R = All[size_t(Trio)];
		const FName Form(ANSI_TO_TCHAR(R.Shape));
		if (Shot == 0)
		{
			// d'abord a six metres : posee sous ses pieds, le jeu croit qu'il vient de la remettre en place
			while (Forge->Num() > 1) Forge->Remove(Forge->Num() - 1);
			H->TeleportTo(AArcArena::Safe(FVector(R.P.X - 600.f, R.P.Y, AArcArena::FloorHeight(FVector(R.P.X - 600.f, R.P.Y, 0.f)) + 150.f), 45.f), FRotator::ZeroRotator);
			H->ClientResetMove();
			Shot = 4;
			Until = FPlatformTime::Seconds() + 1.0;
		}
		else if (Shot == 4)
		{
			H->TeleportTo(AArcArena::Safe(FVector(R.P.X - 150.f, R.P.Y, AArcArena::FloorHeight(FVector(R.P.X, R.P.Y, 0.f)) + 150.f), 45.f), FRotator(0.f, 180.f, 0.f));
			H->ClientResetMove();
			Shot = 1;
			Until = FPlatformTime::Seconds() + 1.5;
		}
		else if (Shot == 1)
		{
			Photo(*(FString(TEXT("7_trouve_")) + R.Shape));
			Shot = 2;
			Until = FPlatformTime::Seconds() + 0.4;
		}
		else if (Shot == 2)
		{
			Go(R.P.X, R.P.Y);
			Shot = 3;
			Until = FPlatformTime::Seconds() + 1.2;
		}
		else
		{
			Check(Forge->HasPicked(Form) && Forge->Num() == 2 && Forge->InHand() == 1 && Forge->Get(1).Form == Form && Forge->IsWorn() && ArcTable::IsReal(Forge->Weapon(1).Ps), FString(TEXT("ramassee, en main : ")) + R.Shape);
			Photo(*(FString(TEXT("8_en_main_")) + R.Shape));
			Shot = 0;
			++Trio;
			Until = FPlatformTime::Seconds() + 0.6;
		}
		break;
	}
	case 20:
		Check(UArcSave::Read(Kept) && Kept.FoundArms.Num() == int32(AArcArena::Plan().Relics.size()) && Kept.Forged.Num() == 2 && Kept.Forged[1].bFound, TEXT("les armes prises sont dans la sauvegarde"));
		Check(GM->ResumeRun(), TEXT("reprise avec une vraie arme"));
		Next(2.5);
		break;
	case 21:
	{
		Check(Forge->Num() == 2 && ArcTable::IsReal(Forge->Weapon(1).Ps) && Forge->HasPicked(Forge->Get(1).Form), TEXT("elle est toujours la, et plus a sa place"));
		// refondue : elle retourne ou elle etait
		const FName Form = Forge->Get(1).Form;
		const int32 Was = Sac->Total();
		Check(Table->Open(PC), TEXT("le tapis avec une vraie arme"));
		ArcTable::FTable& T = Table->Edit();
		T.Do(EAct::Melt);
		Table->Answer(T.Do(EAct::Leave));
		Check(Forge->Num() == 1 && !Forge->HasPicked(Form) && Sac->Total() == Was, TEXT("elle retourne a sa place, sans pate en echange"));
		Trio = 1;
		Shot = 0;
		Lap = 0;
		Next(0.5);
		break;
	}
	case 22:
	{
		// les empreintes : un objet de chaque sorte, le bouton, l'arme en main, un coup
		if (Trio >= ArcTable::NumMolds) { Shot = 0; Next(1.0); break; }
		UArcEmpreintes* Molds = UArcEmpreintes::Get(this);
		const FString Name = ANSI_TO_TCHAR(ArcTable::MoldId(Trio));
		if (!Molds) { Check(false, TEXT("pas d'empreintes")); Finish(); return; }
		if (Shot == 0)
		{
			// ou se tenir : une place libre, dans la bonne maison ou loin des murs, ou cet objet est nettement le plus proche. Une par objet, puis les suivantes.
			struct FStand { FVector At, Face; int32 Rank; };
			TArray<FStand> Stands;
			const ArcMap::FMap& Town = AArcArena::Plan();
			for (const UArcEmpreintes::FSpot& S : Molds->All())
			{
				if (S.Mold != Trio) continue;
				int32 Rank = 0;
				for (int32 a = 0; a < 48; ++a)
				{
					const float Off = a < 16 ? 35.f : a < 32 ? 20.f : 60.f;
					const FVector Want = S.P + FRotator(0.f, (a * 5 % 16) * 22.5f, 0.f).Vector() * (S.Reach - Off);
					const float X = float(Want.X), Y = float(Want.Y);
					if (!Town.Free(X, Y, 45.f)) continue;
					bool bGood = S.House == INDEX_NONE || ArcOuest::Inside(Town, Town.Houses[size_t(S.House)], X, Y, false);
					for (size_t h = 0; h < Town.Houses.size() && bGood; ++h) if (int32(h) != S.House) bGood = Trio == ArcTable::Cloche ? !ArcOuest::Inside(Town, Town.Houses[h], X, Y, false) : ArcOuest::Gap(Town.Houses[h], X, Y) > 60.f;
					for (const UArcEmpreintes::FSpot& O : Molds->All()) if (&O != &S && (O.House == INDEX_NONE || O.House == S.House) && FVector::Dist2D(O.P, Want) / O.Reach <= (S.Reach - Off) / S.Reach + 0.05f) bGood = false;
					if (bGood) Stands.Add({ Want, S.P, Rank++ });
				}
			}
			Stands.StableSort([](const FStand& A, const FStand& B) { return A.Rank < B.Rank; });
			if (!Stands.IsValidIndex(Lap)) { Check(false, TEXT("aucune place pour l'empreinte : ") + Name); Lap = 0; ++Trio; break; }
			while (Forge->Num() > 1) Forge->Remove(Forge->Num() - 1);
			Sac->Clear();
			Sac->Add(Trio % ArcPate::Colors, 4);
			FVector Best = Stands[Lap].At;
			Best.Z = AArcArena::FloorHeight(Best) + 150.f;
			H->TeleportTo(Best, (Stands[Lap].Face - Best).GetSafeNormal2D().Rotation());
			H->ClientResetMove();
			Shot = 1;
			Until = FPlatformTime::Seconds() + 2.5;
		}
		else if (Shot == 1)
		{
			const UArcEmpreintes::FSpot* Seen = Molds->Near(*H);
			if ((!Seen || Seen->Mold != Trio) && Lap < 7) { ++Lap; Shot = 0; break; } // quelqu'un a qui parler, un combat tout pres : une autre place
			Lap = 0;
			Check(Seen && Seen->Mold == Trio, TEXT("on peut en prendre l'empreinte : ") + Name);
			Photo(*(TEXT("9_objet_") + Name));
			Shot = 2;
			Until = FPlatformTime::Seconds() + 0.4;
		}
		else if (Shot == 2)
		{
			Check(Molds->Press(*H), TEXT("il lance sa pate : ") + Name);
			Shot = 3;
			Until = FPlatformTime::Seconds() + 0.8;
		}
		else if (Shot == 3)
		{
			Photo(*(TEXT("10_empreinte_") + Name));
			Shot = 4;
			Until = FPlatformTime::Seconds() + 1.2;
		}
		else if (Shot == 4)
		{
			Check(Forge->Num() == 2 && Forge->InHand() == 1 && ArcTable::IsMolded(Forge->Weapon(1).Ps) && Forge->IsWorn() && Sac->Total() == 1, TEXT("elle est en main, trois boules payees : ") + Name);
			const UArcEmpreintes::FSpot* Seen = Molds->Near(*H);
			Check(!Seen || Seen->Mold != Trio, TEXT("une seule fois : ") + Name);
			H->TryCast(0);
			Shot = 5;
			Until = FPlatformTime::Seconds() + 0.25;
		}
		else
		{
			Photo(*(TEXT("11_coup_") + Name));
			Shot = 0;
			++Trio;
			Until = FPlatformTime::Seconds() + 0.8;
		}
		break;
	}
	case 23:
		Check(UArcSave::Read(Kept) && Kept.Forged.Num() == 2 && Kept.Forged[1].Mold == FName(TEXT("fer")), TEXT("l'empreinte est dans la sauvegarde"));
		Check(GM->ResumeRun(), TEXT("reprise avec une empreinte"));
		Next(2.5);
		break;
	case 24:
		Check(Forge->Num() == 2 && ArcTable::IsMolded(Forge->Weapon(1).Ps), TEXT("elle est toujours la"));
		IFileManager::Get().Delete(*UArcSave::File());
		IFileManager::Get().Delete(*UArcSave::Backup());
		Next(0.5);
		break;
	case 25: Finish(); break;
	default: break;
	}
}
