// Données de jeu : classes, capacités, améliorations, objets.
// Pour ajouter une capacité, une classe ou un objet : ajoute une entrée dans ArcAbilities.cpp. Rien d'autre à toucher.
#pragma once

#include "CoreMinimal.h"
#include "ArcTypes.h"

struct FArcAbility
{
	FName Id;
	FString Name;
	FString Desc;
	EArcForm Form = EArcForm::Projectile;

	float Cooldown = 1.f;
	float Cost = 0.f;
	float Damage = 0.f;
	float Range = 0.f;       // portée (mêlée, cône, chaîne, distance de charge, portée de pose de zone)
	float AngleDeg = 90.f;   // ouverture (mêlée, cône)
	float Radius = 0.f;      // rayon (nova, soin, zone)
	int32 Hits = 1;          // nombre de frappes (tourbillon x3...)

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

	// Effets
	EArcElement Element = EArcElement::None;
	float Stun = 0.f;
	float Bleed = 0.f;
	float Push = 0.f;
	float Mark = 0.f;
	float Heal = 0.f;
	float SelfHeal = 0.f;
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
	float ZoneDuration = 0.f;
	float ZoneDps = 0.f;

	FLinearColor Color = FLinearColor::White;

	bool IsValid() const { return !Id.IsNone(); }
};

/** Ce qu'un héros a réellement en main, recalculé à partir de sa classe, de ses améliorations et de son équipement. */
struct FArcKit
{
	TArray<FArcAbility> Abilities; // 0 = attaque de base, 1..4 = sorts (Q W E R), 5 = relique (D, peut être vide)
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
	TArray<FArcAbility> Abilities; // 5 entrées : attaque de base + 4 sorts (Q W E R)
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
	TFunction<void(FArcKit&)> Apply;
};

namespace ArcData
{
	constexpr int32 NumSlots = 6; // base + QWER + relique
	constexpr int32 RelicSlot = 5;

	const TArray<FArcClassDef>& Classes();
	const FArcClassDef* FindClass(FName Id);
	const TArray<FArcUpgradeDef>& GenericUpgrades();
	const FArcUpgradeDef* FindUpgrade(FName ClassId, FName UpgradeId);
	const TArray<FArcItemDef>& Items();
	const FArcItemDef* FindItem(FName Id);
	FArcKit BuildKit(FName ClassId, const TArray<FName>& Upgrades, const TArray<FName>& Items);
	FString SlotName(EArcItemSlot S);
}
