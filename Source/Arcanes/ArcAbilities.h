// Données de jeu : classes, capacités, améliorations, objets.
// Pour ajouter une capacité, une classe ou un objet : ajoute une entrée dans ArcAbilities.cpp. Rien d'autre à toucher.
#pragma once

#include "CoreMinimal.h"
#include "ArcTypes.h"
#include "ArcPerkData.h"

struct FArcAbility
{
	FName Id;
	FString Name;
	FString Desc;
	EArcForm Form = EArcForm::Projectile;

	float Cooldown = 1.f;
	float Windup = 0.25f;    // préparation : le héros arme son geste, l'effet et les dégâts partent à la fin (s)
	float Cost = 0.f;
	float Damage = 0.f;
	float Range = 0.f;       // portée (mêlée, cône, chaîne, distance de charge, portée de pose de zone)
	float AngleDeg = 90.f;   // ouverture (mêlée, cône)
	float Radius = 0.f;      // rayon (nova, soin, zone)
	int32 Hits = 1;          // nombre de frappes (tourbillon x3...)
	float Crescendo = 0.f;   // boléro : force gagnée à chaque frappe ; la dernière est le grand coup
	float FinalBlow = 1.f;   // boléro : le grand coup, en plus du crescendo
	/** Boléro : secondes entre deux frappes, calées sur la musique (Art/musique/source/musiques.py). Le grand coup tombe toujours à 3 s :
	    un morceau ne dure jamais plus de 4 s, donc des notes de plus se jouent plus vite. */
	float BeatTime() const { return 3.f / FMath::Max(1, Hits - 1); }

	// Projectile
	float Speed = 3000.f;
	float Size = 20.f;       // rayon visuel et de collision en cm
	float Life = 2.5f;
	float Gravity = 0.f;
	bool bArrow = false;
	int32 Count = 1;
	float SpreadDeg = 0.f;
	bool bPierce = false;
	int32 Bounces = 0;
	float ExplodeRadius = 0.f;
	float ExplodeDamage = 0.f;
	int32 IgniteEvery = 0;   // un tir sur N s'enflamme
	float Homing = 0.f;      // cherche un ennemi tout seul : virage le plus serré (degrés par seconde)

	// Effets
	EArcElement Element = EArcElement::None;
	float Stun = 0.f;
	float Bleed = 0.f;
	float Push = 0.f;
	float Mark = 0.f;
	float Dance = 0.f;       // fait danser (nova)
	float Sleep = 0.f;       // endort (nova) : pas les boss
	float SleepBlow = 2.f;   // force du coup qui réveille
	float Heal = 0.f;
	bool bHealPct = false;   // Heal est en % de la vie maximale de chacun (piñata, fiesta)
	float SelfHeal = 0.f;
	float Leech = 0.f;       // part des dégâts rendue en vie au lanceur
	float LifeCost = 0.f;    // prix en vie, en part de la vie maximale (jamais mortel)
	float LifeGain = 0.f;    // vie rendue au lanceur, en part de sa vie maximale (par seconde et par ennemi, ou par serviteur)
	bool bHeavy = false;
	bool bCleanse = false;
	bool bHasSelfStatus = false;
	EArcStatus SelfStatus = EArcStatus::Frenzy; // statut que le lanceur se donne
	float SelfStatusDur = 0.f;

	// Zone laissée à l'impact
	bool bLeaveZone = false;
	EArcZoneKind LeaveKind = EArcZoneKind::Oil;
	float LeaveRadius = 0.f;
	float LeaveDuration = 0.f;
	float LeaveDps = 0.f;

	// Zone posée (forme Zone)
	EArcZoneKind ZoneKind = EArcZoneKind::ArrowRain;
	float ZoneDuration = 0.f; // aussi : durée d'une glissade (Dash, 0 = 0,3 s) ou d'un compagnon (Spirit)
	float ZoneDps = 0.f;

	// Serviteurs (formes Raise et Devour)
	EArcServant Servant = EArcServant::Corps;
	float ServantLife = 0.f;   // secondes avant qu'ils retombent en poussière
	float DevourBoss = 0.f;    // un boss sous cette part de vie est dévoré
	EArcTitan Titan = EArcTitan::Aucun;

	bool bRare = false;        // proposé moins souvent
	bool bCoop = false;        // proposé seulement à plusieurs
	float EchoPower = 0.f;     // Écho : part de la force du sort rejoué (les cartes de dégâts s'y ajoutent)

	FArcPerk Perk; // pouvoirs ajoutés par les améliorations et les variantes

	float Boost = 1.f;         // force gagnée par les cartes de dégâts, déjà comptée dans les chiffres (sauf ceux des serviteurs)
	/** Change la force : tous les dégâts du sort suivent, et les soins d'un sort de soin. */
	void SetBoost(float NewBoost);

	FLinearColor Color = FLinearColor::White;

	bool IsValid() const { return !Id.IsNone(); }
	/** La frappe I d'un crescendo : plus forte et plus large que la précédente ; seule la dernière repousse, étourdit et laisse une zone. */
	FArcAbility Beat(int32 I) const;
	/** La préparation raccourcit avec les recharges, pour ne jamais ralentir la cadence. */
	float GetWindup() const { return FMath::Min(Windup, 0.5f * Cooldown); }
};

/** Ce qu'un héros a réellement en main, recalculé à partir de sa classe, de ses améliorations et de son équipement. */
struct FArcKit
{
	TArray<FArcAbility> Abilities; // 0 = attaque de base, 1..3 = sorts (Q W E), 4 = relique (D, peut être vide)
	float MaxHealthMul = 1.f;
	float Armor = 0.f;
	float DamageMul = 1.f;
	float SpeedMul = 1.f;
	float CooldownMul = 1.f;
	bool bMetal = false;
	bool bFireImmune = false;
	bool bSwimAlways = false;
	bool bStormborn = false;
};

struct FArcUpgradeDef
{
	FName Id;
	FString Name;
	FString Desc;
	bool bRepeatable = false;
	bool bVariant = false; // faux = le même sort en mieux, vrai = le sort marche autrement
	bool bCoop = false;    // proposée seulement à plusieurs
	bool bDamage = false;  // plus de dégâts et rien d'autre, autant de fois qu'on veut (« degats.<sort> »)
	bool bTrophy = false;  // jamais sur une carte : gagnée en dévorant un boss
	FName For;     // le sort amélioré ; vide = bonus général
	FName After;   // à prendre d'abord
	FName Without; // incompatible avec
	TFunction<void(FArcKit&)> Apply;
};

struct FArcClassDef
{
	FName Id;
	FString Name;
	FString Desc;
	FString ResourceName;
	float Health = 150.f;
	float Resource = 100.f;
	float Regen = 15.f;
	float Speed = 600.f;
	FLinearColor Color = FLinearColor::White;
	FLinearColor Trim = FLinearColor::White;
	TArray<FArcAbility> Abilities; // attaque de base, puis les sorts que la classe peut apprendre
	TArray<FName> Start;           // les 2 sorts connus au départ ; le deuxième change à chaque partie (ArcData::StartSpells)
	TArray<FArcUpgradeDef> Upgrades;
};

struct FArcItemDef
{
	FName Id;
	FString Name;
	FString Desc;
	EArcItemSlot Slot = EArcItemSlot::Weapon;
	FLinearColor Color = FLinearColor::White;
	bool bBossOnly = false;
	EArcElement BaseElement = EArcElement::None; // arme : élément donné à l'attaque de base
	TFunction<void(FArcKit&)> Apply;
};

/** Un effet tel qu'on le montre au joueur : toujours le même logo et la même couleur. */
struct FArcEffectInfo
{
	FName Icon;
	FString Name;
	FString Text;
	FLinearColor Color = FLinearColor::White;
	float Seconds = 0.f; // 0 = immédiat
};

/** Ce qu'une carte propose : chaque type a son mot, son logo et sa couleur (ArcHUDChoix.cpp). */
enum class EArcCardType : uint8 { Spell, Swap, Upgrade, Variant, Bonus, Damage };

/** Contenu d'une carte de l'écran de choix. */
struct FArcCard
{
	FString Kind;    // « Nouveau sort », « Remplace Charge »...
	FString Name;
	FString Desc;
	FString Numbers;
	FName Icon;
	FLinearColor Color = FLinearColor::White;
	TArray<FArcEffectInfo> Effects;
	EArcCardType Type = EArcCardType::Bonus;
	FString About;            // le sort concerné : amélioré, remplacé...
	FName AboutIcon;
	int32 Slot = INDEX_NONE;  // son emplacement, pour montrer sa touche
	FString Before;           // chiffres avant, s'ils changent
};

enum class EArcOffer : uint8 { Spell, Element, Upgrade };

/** Proposition de niveau, transmise en ligne sous forme de nom : sort.<id>, sort.<id>.<remplacé>, element.<nom>, ou l'id d'une amélioration. */
struct FArcOffer
{
	EArcOffer Type = EArcOffer::Upgrade;
	FName Id;
	FName Replaces;
	EArcElement Element = EArcElement::None;

	FName Pack() const;
	static FArcOffer Unpack(FName Packed);
};

namespace ArcData
{
	constexpr int32 NumSlots = 5; // base + Q W E + relique
	constexpr int32 RelicSlot = 4;
	constexpr int32 MaxSpells = 3;
	constexpr int32 ThirdSpellLevel = 5;

	const TArray<FArcClassDef>& Classes();
	const FArcClassDef* FindClass(FName Id);
	const TArray<FArcUpgradeDef>& GenericUpgrades();
	const FArcUpgradeDef* FindUpgrade(FName ClassId, FName UpgradeId);
	const TArray<FArcItemDef>& Items();
	const FArcItemDef* FindItem(FName Id);
	/** Un sort de la classe, ou un sort commun à tous. */
	const FArcAbility* FindSpell(FName ClassId, FName SpellId);
	/** Ce que le livre apprend en dévorant ce boss. */
	FName TrophyFor(EArcTitan Titan);
	/** Les deux sorts d'une nouvelle partie : le premier de la classe, et un autre tiré au hasard (réglage ArcJeu::bRandomStart). */
	TArray<FName> StartSpells(FName ClassId, bool bCoop);
	/** Tous les sorts que cette classe peut apprendre. */
	/** bCoop faux = seul : sans les sorts qui demandent un allié. */
	TArray<FName> LearnableSpells(FName ClassId, bool bCoop = true);
	/** Sorts des autres classes que ce héros peut apprendre dès l'Ouest (Benjamin, 30 décembre) : sans ceux qui ne marchent pas hors de leur classe. */
	TArray<FName> MixSpells(FName ClassId);
	/** La classe d'où vient ce sort ; nullptr : il est commun à toutes. */
	const FArcClassDef* HomeOf(FName SpellId);
	FArcKit BuildKit(FName ClassId, const TArray<FName>& Spells, const TArray<FName>& Upgrades, const TArray<FName>& Items, EArcElement BaseElement = EArcElement::None);
	/** Effets d'une capacité, déduits de ses vrais chiffres. */
	TArray<FArcEffectInfo> Effects(const FArcAbility& A);
	FString Numbers(const FArcAbility& A, float Scale = 1.f);
	FArcCard DescribeOffer(FName ClassId, const FArcKit& Kit, FName Packed, float Scale = 1.f);
	FString SlotName(EArcItemSlot S);
	/** Par combien le clerc soûl multiplie ses dégâts ; Part = FArcPerk::Drunk. */
	float DrunkPower(float Part);
}
