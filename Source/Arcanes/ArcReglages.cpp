#include "ArcReglages.h"
#include "ArcBossCore.h"
#include "ArcChampionCore.h"
#include "ArcChocCore.h"
#include "ArcDynamiteCore.h"
#include "ArcForgeCore.h"
#include "ArcJeuCore.h"
#include "ArcMonster.h"
#include "ArcReglagesEnJeu.h"
#include "ArcRideCore.h"
#include "ArcShopCore.h"
#include "ArcVorgathCore.h"

#if WITH_EDITOR
#include "HAL/FileManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/PlatformProcess.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"
#endif

/** Toutes les pages, dans l'ordre où Benjamin les voit. */
static TArray<UArcReglages*> Pages()
{
	return {
		GetMutableDefault<UArcReglagesJournal>(),
		GetMutableDefault<UArcReglagesJeu>(),
		GetMutableDefault<UArcReglagesLumiere>(),
		GetMutableDefault<UArcReglagesTousBoss>(),
		GetMutableDefault<UArcReglagesMatriarche>(),
		GetMutableDefault<UArcReglagesMicacael>(),
		GetMutableDefault<UArcReglagesForgeron>(),
		GetMutableDefault<UArcReglagesPeintre>(),
		GetMutableDefault<UArcReglagesVorgath>(),
		GetMutableDefault<UArcReglagesAnimations>(),
	};
}

void UArcReglages::AppliquerTout()
{
	ArcBossPage::Charger();
	for (const UArcReglages* P : Pages()) P->Appliquer();
#if WITH_EDITOR
	GetMutableDefault<UArcReglagesJournal>()->Resume = MesChangements(false);
#endif
}

/** 100 % : 1. Divise les temps d'un boss ; jamais zéro, même si le fichier a été écrit à la main. */
static float Rythmique(float PourCent) { return FMath::Max(0.1f, PourCent / 100.f); }

static void Copier(const FLinearColor& C, float (&To)[3])
{
	To[0] = C.R; To[1] = C.G; To[2] = C.B;
}

// ------------------------------------------------------------------------------------------------
// Noter ce qui change, et revenir en arrière
// ------------------------------------------------------------------------------------------------

#if WITH_EDITOR
namespace ArcJournal
{
	static FString Dossier() { return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("MesReglages")); }

	/** La valeur telle qu'Unreal l'écrit dans un .ini. */
	static FString Brut(const FProperty* P, const UObject* O)
	{
		FString S;
		P->ExportTextItem_InContainer(S, O, nullptr, nullptr, PPF_None);
		return S;
	}

	/** La même, plus agréable à lire : 8400 au lieu de 8400.000000. */
	static FString Lisible(const FProperty* P, FString S)
	{
		if (P->IsA<FFloatProperty>())
		{
			S = FString::SanitizeFloat(FMath::RoundToDouble(FCString::Atod(*S) * 1000.0) / 1000.0, 0);
			const FString Unit = P->GetMetaData(TEXT("ForceUnits"));
			if (!Unit.IsEmpty()) S += Unit == TEXT("%") ? TEXT(" %") : Unit == TEXT("deg") ? TEXT(" degrés") : *(TEXT(" ") + Unit);
		}
		return S.IsEmpty() ? FString(TEXT("(vide)")) : S;
	}

	static FString Nom(const FProperty* P)
	{
		FString C = P->GetMetaData(TEXT("Category"));
		return FString::Printf(TEXT("%s > %s"), *C, *P->GetDisplayNameText().ToString());
	}
}

void UArcReglages::RetenirDepart()
{
	if (!HasAnyFlags(RF_ClassDefaultObject)) return;
	for (TFieldIterator<FProperty> It(GetClass()); It; ++It)
	{
		if (It->HasAnyPropertyFlags(CPF_Config)) Depart.Add(It->GetFName(), ArcJournal::Brut(*It, this));
	}
}

void UArcReglages::PostInitProperties()
{
	Super::PostInitProperties();
	if (!HasAnyFlags(RF_ClassDefaultObject)) return;
	// ce que Benjamin avait déjà enregistré : le journal ne note que la suite
	for (const TPair<FName, FString>& D : Depart)
	{
		if (const FProperty* P = GetClass()->FindPropertyByName(D.Key)) Connu.Add(D.Key, ArcJournal::Brut(P, this));
	}
}

FString UArcReglages::MesChangements(bool bPourClaude)
{
	FString Texte, Ini;
	int32 Nombre = 0;
	for (const UArcReglages* Page : Pages())
	{
		FString Lignes, Cles;
		for (TFieldIterator<FProperty> It(Page->GetClass()); It; ++It)
		{
			const FString* D = Page->Depart.Find(It->GetFName());
			if (!D || It->GetFName() == GET_MEMBER_NAME_CHECKED(UArcReglagesJournal, Notes)) continue;
			const FString V = ArcJournal::Brut(*It, Page);
			if (V == *D) continue;
			++Nombre;
			Lignes += FString::Printf(TEXT("  %s : %s (au départ : %s)\r\n"), *ArcJournal::Nom(*It), *ArcJournal::Lisible(*It, V), *ArcJournal::Lisible(*It, *D));
			Cles += FString::Printf(TEXT("%s=%s\r\n"), *It->GetName(), *V);
		}
		if (Lignes.IsEmpty()) continue;
		Texte += FString::Printf(TEXT("%s\r\n%s\r\n"), *Page->Titre(), *Lignes);
		Ini += FString::Printf(TEXT("[%s]\r\n%s\r\n"), *Page->GetClass()->GetPathName(), *Cles);
	}
	if (Nombre == 0) Texte = TEXT("Rien n'est changé : le jeu a ses valeurs de départ.\r\n");
	if (!bPourClaude) return Texte;

	const FString& Notes = GetDefault<UArcReglagesJournal>()->Notes;
	FString Tout = FString::Printf(TEXT("WHY AM I HERE : MES RÉGLAGES\r\n%s, %d réglage(s) changé(s)\r\n\r\n%s\r\n"), *FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M")), Nombre, *Texte);
	if (!Notes.IsEmpty()) Tout += FString::Printf(TEXT("MES NOTES\r\n%s\r\n\r\n"), *Notes);
	if (!Ini.IsEmpty()) Tout += TEXT("POUR CLAUDE (à recopier dans Config/DefaultGame.ini de la version suivante)\r\n\r\n") + Ini;
	return Tout;
}

void UArcReglages::Ecrire()
{
	GetMutableDefault<UArcReglagesJournal>()->Resume = MesChangements(false);
	FFileHelper::SaveStringToFile(MesChangements(true), *(ArcJournal::Dossier() / TEXT("mes-reglages.txt")), FFileHelper::EEncodingOptions::ForceUTF8);
}

void UArcReglages::Noter()
{
	FString Lignes;
	for (TFieldIterator<FProperty> It(GetClass()); It; ++It)
	{
		FString* Avant = Connu.Find(It->GetFName());
		if (!Avant) continue;
		const FString V = ArcJournal::Brut(*It, this);
		if (V == *Avant) continue;
		Lignes += FString::Printf(TEXT("%s | %s | %s : %s, avant %s\r\n"), *FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")), *Titre(), *ArcJournal::Nom(*It), *ArcJournal::Lisible(*It, V), *ArcJournal::Lisible(*It, *Avant));
		*Avant = V;
	}
	if (Lignes.IsEmpty()) return;
	FFileHelper::SaveStringToFile(Lignes, *(ArcJournal::Dossier() / TEXT("journal.txt")), FFileHelper::EEncodingOptions::ForceUTF8, &IFileManager::Get(), FILEWRITE_Append);
	Ecrire();
}

void UArcReglages::Garder(const TArray<FName>& Noms)
{
	for (const FName& Nom : Noms)
	{
		if (const FProperty* P = GetClass()->FindPropertyByName(Nom)) UpdateSinglePropertyInConfigFile(P, GetDefaultConfigFilename());
	}
	Noter();
}

void UArcReglages::Remettre()
{
	for (TFieldIterator<FProperty> It(GetClass()); It; ++It)
	{
		const FString* D = Depart.Find(It->GetFName());
		if (!D || ArcJournal::Brut(*It, this) == *D) continue;
		It->ClearValue_InContainer(this); // une liste vide ne s'écrit pas : on repart de rien
		It->ImportText_InContainer(**D, this, this, PPF_None);
		UpdateSinglePropertyInConfigFile(*It, GetDefaultConfigFilename());
	}
}

void UArcReglages::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	Super::PostEditChangeProperty(Event);
	if (bRemettre)
	{
		bRemettre = false;
		Remettre();
	}
	Appliquer();
	if (Event.ChangeType != EPropertyChangeType::Interactive) Noter(); // pas à chaque cran d'un curseur qu'on fait glisser
}

void UArcReglagesJournal::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	Super::PostEditChangeProperty(Event);
	if (bCopier)
	{
		bCopier = false;
		Ecrire();
		FPlatformApplicationMisc::ClipboardCopy(*MesChangements(true));
	}
	if (bOuvrir)
	{
		bOuvrir = false;
		Ecrire();
		FPlatformProcess::ExploreFolder(*ArcJournal::Dossier());
	}
}
#endif

// ------------------------------------------------------------------------------------------------
// Les pages
// ------------------------------------------------------------------------------------------------

UArcReglagesJournal::UArcReglagesJournal()
{
#if WITH_EDITOR
	RetenirDepart();
#endif
}

void UArcReglagesBoss::AppliquerBoss(int32 Etage) const
{
	ArcBalance::Lives[Etage] = FMath::Max(1.f, Vie);
	ArcBalance::Might[Etage] = Force / 100.f;
	ArcBalance::BossArmor[Etage] = Resistance / 100.f;
	++ArcBalance::BossVersion;
}

UArcReglagesJeu::UArcReglagesJeu()
{
#if WITH_EDITOR
	RetenirDepart();
#endif
}

void UArcReglagesJeu::Appliquer() const
{
	// Nombre d'ennemis
	ArcJeu::FoesMul = NombreEnnemis / 100.f;
	ArcJeu::AliveMul = EnnemisDebout / 100.f;

	// Ennemis par salle, étage 1 (Égouts)
	ArcJeu::RoomFoes[0][0] = EgoutsSalle1;
	ArcJeu::RoomFoes[0][1] = EgoutsSalle2;
	ArcJeu::RoomFoes[0][2] = EgoutsSalle3;
	ArcJeu::RoomFoes[0][3] = EgoutsSalle4;

	// Ennemis par salle, étage 2 (Crypte)
	ArcJeu::RoomFoes[1][0] = CrypteSalle1;
	ArcJeu::RoomFoes[1][1] = CrypteSalle2;
	ArcJeu::RoomFoes[1][2] = CrypteSalle3;
	ArcJeu::RoomFoes[1][3] = CrypteSalle4;

	// Ennemis par salle, étage 3 (Forge)
	ArcJeu::RoomFoes[2][0] = ForgeSalle1;
	ArcJeu::RoomFoes[2][1] = ForgeSalle2;
	ArcJeu::RoomFoes[2][2] = ForgeSalle3;
	ArcJeu::RoomFoes[2][3] = ForgeSalle4;

	// Ennemis par salle, étage 4 (Galerie)
	ArcJeu::RoomFoes[3][0] = GalerieSalle1;
	ArcJeu::RoomFoes[3][1] = GalerieSalle2;
	ArcJeu::RoomFoes[3][2] = GalerieSalle3;
	ArcJeu::RoomFoes[3][3] = GalerieSalle4;

	// Ennemis par salle, étage 5 (Sommet)
	ArcJeu::RoomFoes[4][0] = SommetSalle1;
	ArcJeu::RoomFoes[4][1] = SommetSalle2;
	ArcJeu::RoomFoes[4][2] = SommetSalle3;
	ArcJeu::RoomFoes[4][3] = SommetSalle4;

	// Force des ennemis
	ArcJeu::FoeLife = VieEnnemis / 100.f;
	ArcJeu::FoeDamage = DegatsEnnemis / 100.f;
	ArcChampion::Game.CountFirst = 0.2f * NombreChampions / 100.f;
	ArcChampion::Game.CountLast = 3.1f * NombreChampions / 100.f;
	ArcChampion::Game.Health[0] = 4.6f * VieChampions / 100.f;
	ArcChampion::Game.Health[1] = 4.9f * VieChampions / 100.f;
	ArcChampion::Game.Health[2] = 2.f * VieChampions / 100.f;
	ArcChampion::Game.Health[3] = 1.3f * VieChampions / 100.f;
	ArcChampion::Game.Damage = 1.4f * DegatsChampions / 100.f;

	// Héros
	ArcJeu::HeroLife = VieHeros / 100.f;
	ArcJeu::HeroDamage = DegatsHeros / 100.f;
	ArcJeu::SpellCooldown = AttenteSorts / 100.f;
	ArcJeu::bRandomStart = DeuxiemeSortAuHasard;
	ArcBalance::Game.LevelDamage = DegatsParNiveau / 100.f;
	ArcBalance::Game.LevelLife = VieParNiveau;
	ArcJeu::RoomHeal = SoinFinSalle / 100.f;
	ArcJeu::RespawnTime = RetourHeros;
	ArcJeu::DrunkDamage = SoulDegats / 100.f;
	ArcJeu::DrunkTime = SoulDuree;
	ArcJeu::DrunkHeal = SoulSoins / 100.f;
	ArcJeu::DrunkScreen = SoulEcran / 100.f;

	// Récompenses
	ArcJeu::RoomItems = ObjetsParSalle;
	ArcShop::CoinRound = PiecesSalle;
	ArcShop::CoinBreak = PiecesCaisses;
	ArcShop::CoinBoss = PiecesBoss;
	ArcShop::CoinChest = PiecesCoffre;
	ArcDyna::SafeHits = CoupsCoffreFort;
	ArcDyna::SafeCoins = PiecesCoffreFort;
	ArcDyna::Fuse = MecheDynamite;
	ArcDyna::KickPower = DegatsRenvoi;
	ArcRide::CartLife = VieChariot;
	ArcRide::CartFire = FeuChariot;
	ArcRide::CartJump = SautChariot * 0.01f;
	ArcJeu::WestLife = VieOuest / 100.f;
	ArcJeu::WestDamage = DegatsOuest / 100.f;
	ArcJeu::WestAim = PrecisionOuest / 100.f;

	AArcMonster::Regler(EArcMonsterKind::Gobelin, VieGobelin, VitesseGobelin, DegatsGobelin);
	AArcMonster::Regler(EArcMonsterKind::Squelette, VieSquelette, VitesseSquelette, DegatsSquelette);
	AArcMonster::Regler(EArcMonsterKind::Armure, VieArmure, VitesseArmure, DegatsArmure);
	AArcMonster::Regler(EArcMonsterKind::Follet, VieFollet, VitesseFollet, DegatsFollet);
	AArcMonster::Regler(EArcMonsterKind::Mutant, VieMutant, VitesseMutant, DegatsMutant);
	AArcMonster::Regler(EArcMonsterKind::Anguille, VieAnguille, VitesseAnguille, DegatsAnguille);
	AArcMonster::Regler(EArcMonsterKind::Ogre, VieOgre, VitesseOgre, DegatsOgre);
}

UArcReglagesLumiere::UArcReglagesLumiere()
{
#if WITH_EDITOR
	RetenirDepart();
#endif
}

void UArcReglagesLumiere::Appliquer() const
{
	// Toute l'image
	ArcLumiere::Exposure = Luminosite;
	ArcLumiere::Saturation = Saturation / 100.f;
	ArcLumiere::Bloom = Halo;
	ArcLumiere::Vignette = BordsSombres;

	// Tous les étages
	ArcLumiere::Moon = Lune / 100.f;
	ArcLumiere::Sky = Ciel / 100.f;
	ArcLumiere::Torches = Torches / 100.f;
	ArcLumiere::Fog = Brume / 100.f;

	// Étage 1 (Égouts)
	Copier(TorchesEgouts, ArcLumiere::Etages[0].Flame);
	Copier(CouleurLuneEgouts, ArcLumiere::Etages[0].MoonColor);
	ArcLumiere::Etages[0].MoonForce = ForceLuneEgouts;
	Copier(CouleurCielEgouts, ArcLumiere::Etages[0].SkyColor);
	Copier(CouleurBrumeEgouts, ArcLumiere::Etages[0].FogColor);
	ArcLumiere::Etages[0].FogDensity = BrumeEgouts / 100.f;

	// Étage 2 (Crypte)
	Copier(TorchesCrypte, ArcLumiere::Etages[1].Flame);
	Copier(CouleurLuneCrypte, ArcLumiere::Etages[1].MoonColor);
	ArcLumiere::Etages[1].MoonForce = ForceLuneCrypte;
	Copier(CouleurCielCrypte, ArcLumiere::Etages[1].SkyColor);
	Copier(CouleurBrumeCrypte, ArcLumiere::Etages[1].FogColor);
	ArcLumiere::Etages[1].FogDensity = BrumeCrypte / 100.f;

	// Étage 3 (Forge)
	Copier(TorchesForge, ArcLumiere::Etages[2].Flame);
	Copier(CouleurLuneForge, ArcLumiere::Etages[2].MoonColor);
	ArcLumiere::Etages[2].MoonForce = ForceLuneForge;
	Copier(CouleurCielForge, ArcLumiere::Etages[2].SkyColor);
	Copier(CouleurBrumeForge, ArcLumiere::Etages[2].FogColor);
	ArcLumiere::Etages[2].FogDensity = BrumeForge / 100.f;

	// Étage 4 (Galerie)
	Copier(TorchesGalerie, ArcLumiere::Etages[3].Flame);
	Copier(CouleurLuneGalerie, ArcLumiere::Etages[3].MoonColor);
	ArcLumiere::Etages[3].MoonForce = ForceLuneGalerie;
	Copier(CouleurCielGalerie, ArcLumiere::Etages[3].SkyColor);
	Copier(CouleurBrumeGalerie, ArcLumiere::Etages[3].FogColor);
	ArcLumiere::Etages[3].FogDensity = BrumeGalerie / 100.f;

	// Étage 5 (Sommet)
	Copier(TorchesSommet, ArcLumiere::Etages[4].Flame);
	Copier(CouleurLuneSommet, ArcLumiere::Etages[4].MoonColor);
	ArcLumiere::Etages[4].MoonForce = ForceLuneSommet;
	Copier(CouleurCielSommet, ArcLumiere::Etages[4].SkyColor);
	Copier(CouleurBrumeSommet, ArcLumiere::Etages[4].FogColor);
	ArcLumiere::Etages[4].FogDensity = BrumeSommet / 100.f;

	++ArcLumiere::Version; // l'arène en cours se remet à jour
}

UArcReglagesTousBoss::UArcReglagesTousBoss()
{
#if WITH_EDITOR
	RetenirDepart();
#endif
}

void UArcReglagesTousBoss::Appliquer() const
{
	// Tous les boss
	ArcBalance::LifePerMate = VieParJoueur / 100.f;
	ArcBalance::LifePerTower = VieParTour / 100.f;
	ArcBalance::BossSteady = Insensible;
	ArcChoc::Boss.Steady = Insensible;
	ArcBalance::BossHold = DureeEtourdi / 100.f;
	ArcChoc::Boss.Need = JaugeEquilibre / 100.f;
	ArcChoc::Boss.Time = DureeEquilibre;
	ArcBalance::BossMinions = Sbires;
}

UArcReglagesMatriarche::UArcReglagesMatriarche()
{
	Vie = 8400.f;
	Force = 70.f;
	Resistance = 0.f;
#if WITH_EDITOR
	RetenirDepart();
#endif
}

void UArcReglagesMatriarche::Appliquer() const
{
	AppliquerBoss(0);
	const float R = Rythmique(Rythme);

	// Tentacules
	Matriarche::TentaclesAlone = TentaculesMax;
	Matriarche::PerCall = TentaculesAppel;
	Matriarche::TentacleLife = VieTentacule;
	Matriarche::RiseDamage = DegatsTentacule;
	Matriarche::KillShare = PerteTentacule / 100.f;
	Matriarche::DiveEvery = AppelSousEau / R;
	Matriarche::SurfaceEvery = AppelSurface / R;

	// Plongée
	Matriarche::SurfaceTime = TempsSurface;
	Matriarche::DiveTime = TempsSousEau;
	Matriarche::DiveMul = DegatsSousEau / 100.f;

	// Crachats et poison
	Matriarche::SpitCount = Crachats;
	Matriarche::SpitEvery = AttenteCrachat / R;
	Matriarche::SpitDamage = DegatsCrachat;
	Matriarche::SpitSpeed = VitesseCrachat;
	Matriarche::PuddleEvery = CrachatPoison;
	Matriarche::InkEvery = AttenteEncre / R;
	Matriarche::InkRadius = TailleFlaque;
	Matriarche::InkTime = DureeFlaque;

	// Renforts
	Matriarche::AddsMax = RenfortsMax;
	Matriarche::AddsEvery = AttenteRenforts / R;
}

UArcReglagesMicacael::UArcReglagesMicacael()
{
	Vie = 8400.f;
	Force = 250.f;
	Resistance = 15.f;
#if WITH_EDITOR
	RetenirDepart();
#endif
}

void UArcReglagesMicacael::Appliquer() const
{
	AppliquerBoss(1);
	const float R = Rythmique(Rythme);

	// Ses poings
	Mica::Punches = Coups;
	Mica::FuryPunches = CoupsFurieux;
	Mica::PunchWarn = AlertePoing / R;
	Mica::NextPunchWarn = AlertePoingSuivant / R;
	Mica::SmashWarn = AlerteDeuxPoings / R;
	Mica::PunchDamage = DegatsPoing;
	Mica::FuryPunchDamage = DegatsPoingFurieux;
	Mica::SmashDamage = DegatsDeuxPoings;
	Mica::PunchRadius = RayonPoing;
	Mica::SmashRadius = RayonDeuxPoings;

	// Bombes et Noupila
	Mica::Bombs = Bombes;
	Mica::FuryBombs = BombesFurieux;
	Mica::ThrowEvery = AttenteBombes / R;
	Mica::FuryThrowEvery = AttenteBombesFurieux / R;
	Mica::BombDamage = DegatsBombe;
	Mica::FuryBombDamage = DegatsBombeFurieux;
	Mica::StinkRadius = RayonBombe;
	Mica::StinkTime = DureeNuage;
	Mica::QuestionTime = TempsQuestion / R;
	Mica::NutellaChance = ChanceNutella / 100.f;
	Mica::NutellaHeal = SoinNutella / 100.f;

	// Son cri
	Mica::ScreamWarning = AlerteCri / R;
	Mica::ScreamEvery = AttenteCri / R;
	Mica::FuryScreamEvery = AttenteCriFurieux / R;
	Mica::ScreamRadius = RayonCri;
	Mica::FuryScreamRadius = RayonCriFurieux;
	Mica::ScreamDamage = DegatsCri;
	Mica::ScreamStun = EtourdiCri;
	Mica::FuryScreamStun = EtourdiCriFurieux;

	// Sa fureur et ses tourbillons
	Mica::FuryAt = SeuilFureur / 100.f;
	Mica::MoltTime = TempsMue / R;
	Mica::MoltDamage = DegatsMue;
	Mica::MoltRadius = RayonMue;
	Mica::WhirlWarning = AlerteTourbillon / R;
	Mica::WhirlEvery = AttenteTourbillon / R;
	Mica::WhirlRadius = RayonTourbillon;
	Mica::WhirlDamage = DegatsTourbillon;
	Mica::WhirlSpeed = VitesseTourbillon / 100.f;
	Mica::DizzyTime = TempsTournis;
	Mica::DizzyMul = DegatsTournis / 100.f;

	// Déplacement et pauses
	Mica::WalkMul = Marche / 100.f;
	Mica::FuryWalkMul = MarcheFurieux / 100.f;
	Mica::Pause = Repos / R;
	Mica::FuryPause = ReposFurieux / R;
}

UArcReglagesForgeron::UArcReglagesForgeron()
{
	Vie = 13600.f;
	Force = 200.f;
	Resistance = 15.f;
#if WITH_EDITOR
	RetenirDepart();
#endif
}

void UArcReglagesForgeron::Appliquer() const
{
	AppliquerBoss(2);
	const float R = Rythmique(Rythme);

	// Balayage du marteau
	ArcForge::SweepsInRow = Balayages;
	ArcForge::SweepWarn = AlerteBalayage / R;
	ArcForge::SweepRest = ReposBalayage / R;
	Forgeron::SweepDamage = DegatsBalayage;
	Forgeron::SweepPush = PousseeBalayage;
	ArcForge::SweepRange = PorteeBalayage;
	ArcForge::SweepHalf = AngleBalayage;

	// Grand coup de marteau
	ArcForge::SlamEvery = AttenteEcrase / R;
	ArcForge::SlamWarn = AlerteEcrase / R;
	ArcForge::SlamRest = ReposEcrase / R;
	Forgeron::SlamDamage = DegatsEcrase;
	Forgeron::SlamStun = EtourdiEcrase;
	ArcForge::SlamRadius = RayonEcrase;
	Lave::WindDamage = DegatsOnde;
	Lave::WindPush = PousseeOnde;

	// Coup de pied
	ArcForge::KickChance = ChancePied / 100.f;
	ArcForge::KickEvery = AttentePied / R;
	ArcForge::KickWarn = AlertePied / R;
	ArcForge::KickRest = ReposPied / R;
	Forgeron::KickDamage = DegatsPied;
	Forgeron::KickPush = PousseePied;

	// Lave
	ArcForge::LavaEvery = AttenteLave / R;
	ArcForge::DropsPerVat = GouttesLave;
	ArcForge::LavaLife = DureeLave;
	Lave::BurnDamage = DegatsLave;
	Lave::FireDamage = DegatsGoutte;
	Lave::FirePush = PousseeGoutte;

	// Phases, déplacement et pauses
	ArcForge::PhaseAt[0] = Phase1 / 100.f;
	ArcForge::PhaseAt[1] = Phase2 / 100.f;
	ArcForge::PhaseAt[2] = Phase3 / 100.f;
	ArcForge::WalkSpeed = MarcheVitesse;
	ArcForge::FireSpeed = MarcheFeu;
	ArcForge::Pause = Repos / R;
	ArcForge::FirePause = ReposFeu / R;
	ArcForge::FireRate = RythmeFeu / 100.f;
	Forgeron::FireMul = DegatsFeu / 100.f;
}

UArcReglagesPeintre::UArcReglagesPeintre()
{
#if WITH_EDITOR
	RetenirDepart();
#endif
}

void UArcReglagesPeintre::Appliquer() const
{
	const float R = Rythmique(Rythme);

	// Vie et résistance
	Peintre::RiderLife = VieCavalier;
	Peintre::CriLife = VieCri;
	Peintre::CopyLife = VieCopie;
	Peintre::OwnLife = ViePeintre;
	ArcBalance::CanvasArmor = ResistanceToiles / 100.f;
	ArcBalance::BossArmor[3] = ResistancePeintre / 100.f;
	ArcBalance::Might[3] = Force / 100.f;

	// Le Cavalier
	Toile::AimTime = AlerteCharge / R;
	Toile::ChargeSpeed = VitesseCharge;
	Toile::ChargeWidth = LargeurCharge;
	Toile::ChargeDamage = DegatsCharge;
	Toile::TiredTime = FatigueCharge / R;
	Toile::ConesPerCharge = CoupsLance;
	Toile::ConeWarning = AlerteLance / R;
	Toile::ConeDamage = DegatsLance;
	Toile::ConeRange = PorteeLance;
	Toile::ConeAngle = AngleLance;
	Toile::CavPause = PauseCavalier / R;
	Toile::FootAt = SeuilPied / 100.f;
	Toile::FootPause = PausePied / R;
	Toile::FootConeWarning = AlertePied / R;
	Toile::FootConeRange = PorteePied;
	Toile::DizzyChance = ChanceAssomme / 100.f;
	Toile::DizzyTime = TempsAssomme;

	// Le Cri
	Toile::ScreamEvery = AttenteCri / R;
	Toile::ScreamWarning = AlerteCri / R;
	Toile::ScreamDamage = DegatsCri;
	Toile::ScreamRange = PorteeCri;
	Toile::ScreamAngle = AngleCri;
	Toile::GreatEvery = AttenteGrandCri / R;
	Toile::GreatWarning = AlerteGrandCri / R;
	Toile::GreatNear = RayonGrandCri;
	Toile::GreatNearDamage = DegatsGrandCriPres;
	Toile::GreatFarDamage = DegatsGrandCriLoin;

	// L'autoportrait
	Toile::CopyPause = PauseCopie / R;
	Toile::CopyPauseLow = PauseCopieBlesse / R;
	Toile::BrushWarning = AlertePinceau / R;
	Toile::BrushDamage = DegatsPinceau;
	Toile::BrushRange = PorteePinceau;
	Toile::BrushAngle = AnglePinceau;
	Toile::JawEvery = AttenteMachoires / R;
	Toile::JawWarning = AlerteMachoires / R;
	Toile::JawRadius = RayonMachoires;
	Toile::JawDamage = DegatsMachoires;
	Toile::JetWarning = AlerteJet / R;
	Toile::JetRadius = RayonJet;
	Toile::JetDamage = DegatsJet;
	Toile::JetCruel = DegatsJetCruel;
	Toile::WaveEvery = AttenteVague / R;
	Toile::WaveWarning = AlerteVague / R;
	Toile::WaveSpeed = VitesseVague;
	Toile::WaveWidth = LargeurVague;
	Toile::WaveDamage = DegatsVague;
	Toile::WaveShare = PartVague / 100.f;
	Toile::ShieldEvery = AttenteBouclier / R;
	Toile::ShieldTime = DureeBouclier;
	Toile::BlinkShare = SeuilTeleport / 100.f;
	Toile::BlinkWarning = AlerteTeleport / R;
	Toile::BlinkRadius = RayonTeleport;
	Toile::BlinkDamage = DegatsTeleport;

	// La Foule
	Peintre::Goblins = FouleGobelins;
	Peintre::Archers = FouleArchers;
	Peintre::Mutants = FouleMutants;
	Peintre::Wisps = FouleFollets;
	Peintre::Armors = FouleArmures;

	// Le Peintre lui-même
	Peintre::HitMin = CoupMin;
	Peintre::HitMax = FMath::Max(CoupMin, CoupMax);
	Peintre::StrikeWarning = AlertePeintre / R;
	Peintre::StrikeRest = ReposPeintre / R;

	++ArcBalance::BossVersion;
}

UArcReglagesVorgath::UArcReglagesVorgath()
{
	Vie = 24600.f;
	Force = 200.f;
	Resistance = 15.f;
#if WITH_EDITOR
	RetenirDepart();
#endif
}

void UArcReglagesVorgath::Appliquer() const
{
	AppliquerBoss(4);
	const float R = Rythmique(Rythme);

	// Gueule, griffes et queue
	ArcVorgath::BlowsInRow = Coups;
	ArcVorgath::BiteWarn = AlerteMorsure / R;
	ArcVorgath::BiteRest = ReposMorsure / R;
	Vorgath::BiteDamage = DegatsMorsure;
	ArcVorgath::BiteRadius = RayonMorsure;
	ArcVorgath::ClawWarn = AlerteGriffes / R;
	ArcVorgath::ClawRest = ReposGriffes / R;
	Vorgath::ClawDamage = DegatsGriffes;
	ArcVorgath::ClawRange = PorteeGriffes;
	ArcVorgath::ClawAngle = AngleGriffes;
	ArcVorgath::TailWarn = AlerteQueue / R;
	ArcVorgath::TailRest = ReposQueue / R;
	Vorgath::TailDamage = DegatsQueue;
	ArcVorgath::TailRadius = RayonQueue;

	// Souffle au sol
	ArcVorgath::BreathEvery = AttenteSouffle / R;
	ArcVorgath::BreathEveryHurt = AttenteSouffleBlesse / R;
	ArcVorgath::BreathWarn = AlerteSouffle / R;
	ArcVorgath::BreathRest = ReposSouffle / R;
	Vorgath::BreathDamage = DegatsSouffle;
	ArcVorgath::BreathRange = PorteeSouffle;
	Vorgath::GroundFire = DegatsFeuSol;

	// Dans le ciel
	ArcVorgath::GroundTime = TempsSol;
	ArcVorgath::SkyMin = CielMin;
	ArcVorgath::SkyMax = FMath::Max(CielMin, CielMax);
	Vorgath::SkyEveryMin = AttenteCielMin / R;
	Vorgath::SkyEveryMax = FMath::Max(AttenteCielMin, AttenteCielMax / R);
	ArcVorgath::SkyWarn = AlerteCiel / R;
	Vorgath::SkyDamage = DegatsCiel;
	ArcVorgath::SkyLength = LongueurCiel;
	ArcVorgath::SkyWidth = LargeurCiel;
	Vorgath::LandWarn = AlerteAtterrit / R;
	Vorgath::LandDamage = DegatsAtterrit;
	ArcVorgath::LandRadius = RayonAtterrit;

	// Déplacement, pauses et renforts
	ArcVorgath::WalkSpeed = MarcheVitesse;
	ArcVorgath::TrotSpeed = Trot;
	ArcVorgath::Pause = Repos / R;
	ArcVorgath::PauseHurt = ReposBlesse / R;
	ArcVorgath::TiredMul = DegatsFatigue / 100.f;
	Vorgath::Adds = Renforts;
	Vorgath::AddsEvery = AttenteRenforts / R;
}

static_assert(uint8(EArcMorceau::Mouches) + 1 == ArcMAnim::NbPieces, "EArcMorceau doit suivre ArcMAnim::EPiece");
static_assert(uint8(EArcExpression::Peur) == ArcMAnim::NbFaces, "EArcExpression doit suivre ArcMAnim::EFace, après « Celle prévue »");

/** Ce que Benjamin a choisi, dans la langue du calcul des poses. */
static void Habiller(ArcMAnim::FStyle& S, const FArcAllure& A)
{
	S = ArcMAnim::FStyle();
	S.Reach = A.Ampleur / 100.f;
	S.Back = FMath::Max(0.1f, A.Retour / 100.f);
	S.Face = int32(A.Expression) - 1;
	for (const FArcPoseAjoutee& P : A.Poses)
	{
		ArcMAnim::FKey K;
		K.At = P.Moment / 100.f;
		K.Piece = ArcMAnim::EPiece(uint8(P.Morceau));
		K.Pitch = P.Pencher; K.Yaw = P.Tourner; K.Roll = P.Incliner;
		K.X = P.Avancer; K.Y = P.Decaler; K.Z = P.Monter;
		K.Size = P.Taille / 100.f;
		S.Keys.push_back(K);
	}
}

static void Regler(EArcMonsterAct Act, const FArcGeste& G)
{
	ArcMAnim::FGesture& To = ArcMAnim::Gestures[int32(Act)];
	const bool bKnown = G.Joue != EArcMonsterAct::Aucun && ArcMAnim::SameOwner(ArcMAnim::EAct(uint8(G.Joue)), ArcMAnim::EAct(uint8(Act)));
	To.Played = ArcMAnim::EAct(uint8(bKnown ? G.Joue : Act));
	Habiller(To.Style, G);
}

UArcReglagesAnimations::UArcReglagesAnimations()
{
#if WITH_EDITOR
	RetenirDepart();
#endif
}

void UArcReglagesAnimations::Appliquer() const
{
	ArcMAnim::Rehearsed = ArcMAnim::EAct(uint8(Essai));
	ArcMAnim::RehearsedWindup = FMath::Max(0.1f, ElanEssai);

	Regler(EArcMonsterAct::PieuvreInvoque, PieuvreInvoque);
	Regler(EArcMonsterAct::PieuvreEncre, PieuvreEncre);
	Regler(EArcMonsterAct::PieuvreCrache, PieuvreCrache);
	Regler(EArcMonsterAct::MicaPoingG, MicaPoingG);
	Regler(EArcMonsterAct::MicaPoingD, MicaPoingD);
	Regler(EArcMonsterAct::MicaEcrase, MicaEcrase);
	Regler(EArcMonsterAct::MicaMerde, MicaMerde);
	Regler(EArcMonsterAct::MicaNutella, MicaNutella);
	Regler(EArcMonsterAct::MicaCri, MicaCri);
	Regler(EArcMonsterAct::MicaMue, MicaMue);
	Regler(EArcMonsterAct::MicaTourbillon, MicaTourbillon);
	Regler(EArcMonsterAct::ForgeBalaieG, ForgeBalaieG);
	Regler(EArcMonsterAct::ForgeBalaieD, ForgeBalaieD);
	Regler(EArcMonsterAct::ForgeEcrase, ForgeEcrase);
	Regler(EArcMonsterAct::ForgePied, ForgePied);
	Regler(EArcMonsterAct::ForgeEnclume, ForgeEnclume);
	Regler(EArcMonsterAct::ForgeColere, ForgeColere);
	Regler(EArcMonsterAct::CavCharge, CavCharge);
	Regler(EArcMonsterAct::CavConeG, CavConeG);
	Regler(EArcMonsterAct::CavConeD, CavConeD);
	Regler(EArcMonsterAct::CavChute, CavChute);
	Regler(EArcMonsterAct::CriHurle, CriHurle);
	Regler(EArcMonsterAct::PeintrePinceau, PeintrePinceau);
	Regler(EArcMonsterAct::PeintreMachoire, PeintreMachoire);
	Regler(EArcMonsterAct::PeintreJet, PeintreJet);
	Regler(EArcMonsterAct::PeintreProtege, PeintreProtege);
	Regler(EArcMonsterAct::PeintreAnime, PeintreAnime);
	Regler(EArcMonsterAct::PeintreColere, PeintreColere);
	Regler(EArcMonsterAct::PeintreSaut, PeintreSaut);
	Regler(EArcMonsterAct::PeintrePied, PeintrePied);
	Regler(EArcMonsterAct::DragonMorsure, DragonMorsure);
	Regler(EArcMonsterAct::DragonGriffeG, DragonGriffeG);
	Regler(EArcMonsterAct::DragonGriffeD, DragonGriffeD);
	Regler(EArcMonsterAct::DragonQueue, DragonQueue);
	Regler(EArcMonsterAct::DragonBalaieG, DragonBalaieG);
	Regler(EArcMonsterAct::DragonBalaieD, DragonBalaieD);
	Regler(EArcMonsterAct::DragonSouffleCiel, DragonSouffleCiel);

	Habiller(ArcMAnim::Attacks[int32(ArcMAnim::EKind::Gobelin)], AttaqueGobelin);
	Habiller(ArcMAnim::Attacks[int32(ArcMAnim::EKind::Squelette)], AttaqueSquelette);
	Habiller(ArcMAnim::Attacks[int32(ArcMAnim::EKind::Armure)], AttaqueArmure);
	Habiller(ArcMAnim::Attacks[int32(ArcMAnim::EKind::Follet)], AttaqueFollet);
	Habiller(ArcMAnim::Attacks[int32(ArcMAnim::EKind::Mutant)], AttaqueMutant);
	Habiller(ArcMAnim::Attacks[int32(ArcMAnim::EKind::Anguille)], AttaqueAnguille);
	Habiller(ArcMAnim::Attacks[int32(ArcMAnim::EKind::Ogre)], AttaqueOgre);
	Habiller(ArcMAnim::Attacks[int32(ArcMAnim::EKind::Tentacule)], AttaqueTentacule);
}
