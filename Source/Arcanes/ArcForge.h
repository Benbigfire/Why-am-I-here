// Les armes fabriquées par le héros : celles qu'il a, celle qu'il tient, ce qu'elle change à son attaque de base, et son modèle dans la main.
// À partir de l'Ouest seulement (étage TrainFloor et après), seul et hors ligne : la tour ne change pas, et rien ne passe par le réseau.
// L'arme remplace SEULEMENT l'attaque de base. Les sorts, les reliques et les cartes de dégâts gardent leur effet.
//
//   if (UArcForge* Forge = Hero->GetForge()) { if (Forge->Find(TEXT("pioche")) != INDEX_NONE) ... Forge->Equip(0); }
//
// La table qui les fabrique : ArcTable.h. Les formes et les chiffres : ArcTableCore.cpp.
#pragma once

#include "CoreMinimal.h"
#include "ArcTableCore.h"
#include "Components/ActorComponent.h"
#include "ArcForge.generated.h"

class AArcHero;
class UArcModel;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;
struct FArcAbility;
struct FArcKit;
struct FArcForged;
struct FArcSavedRun;

DECLARE_MULTICAST_DELEGATE_OneParam(FArcMade, FName);

UCLASS()
class ARCANES_API UArcForge : public UActorComponent
{
	GENERATED_BODY()

public:
	static constexpr int32 Most = 6; // armes gardées à la fois

	struct FItem
	{
		FName Form;   // « epee », « pioche »... : noms gardés dans la sauvegarde
		FString Name; // affiché
		int32 Level = 1;
	};

	UArcForge();

	// ----- Ce qu'il a -----
	int32 Num() const { return Made.Num(); }
	FItem Get(int32 Index) const;
	const ArcTable::FWeapon& Weapon(int32 Index) const { return Made[Index]; }
	/** INDEX_NONE : aucune, il a l'attaque de sa classe. */
	int32 InHand() const { return Held; }
	/** La première de cette forme, ou INDEX_NONE. */
	int32 Find(FName Form) const;

	// ----- Ce qui change -----
	/** INDEX_NONE : il range son arme. */
	void Equip(int32 Index);
	void Remove(int32 Index);
	/** Pose une arme finie à cette place (INDEX_NONE : une de plus) et la met en main. Rend sa place, INDEX_NONE s'il en a trop. */
	int32 Put(int32 Index, const ArcTable::FWeapon& W);
	/** Le tapis se referme : toutes ses armes d'un coup, dans l'ordre, et celle qu'il a en main. */
	void Refill(const std::vector<ArcTable::FTable::FKept>& All, int32 Hand);
	/** Menu Debug et essais : une arme de cette forme, comme si la table venait de la finir. */
	bool PutExample(FName Form);
	/** Il ramasse la vraie arme de cette forme et la prend en main. Faux : il a déjà toutes ses armes, ou elle n'existe pas. */
	bool PickUp(FName Form);
	/** Elle n'est plus à sa place dans l'Ouest. */
	bool HasPicked(FName Form) const { return Picked.Contains(Form); }
	/** Une arme vient d'être fabriquée ou refaite. */
	FArcMade OnMade;

	void StoreTo(FArcSavedRun& Run) const;
	/** Une arme, telle que la sauvegarde la garde. Unpack : faux si elle ne vaut rien. */
	static FArcForged Pack(const ArcTable::FWeapon& W);
	static bool Unpack(const FArcForged& F, ArcTable::FWeapon& W);
	void RestoreFrom(const FArcSavedRun& Run);

	// ----- Pour AArcHero -----
	/** Change l'attaque de base du kit. À appeler après tout ce qui la change, et avant les mains nues du saloon. */
	void ApplyTo(FArcKit& Kit);
	/** L'attaque de base du kit est celle de l'arme. */
	bool IsWorn() const { return Applied != 0; }
	/** Change à chaque arme prise en main ; 0 : aucune. */
	int32 WornSerial() const { return Applied; }
	/** Son attaque vient de toucher : un fer porte-bonheur fait tomber une pièce une fois sur cinq. */
	void Struck(const AActor& Victim);
	/** L'arme, le lieu ou le mode a changé depuis : le kit est à refaire. */
	bool IsStale() const { return Applied != Wanted(); }
	/** Met l'arme dans la main de ce corps et cache celle de la classe. Rend ce qui a été ajouté, et la matière à teinter avec le reste. */
	TArray<UStaticMeshComponent*> Dress(UArcModel& Model, UMaterialInstanceDynamic*& OutMID);

	/** Image du sort à montrer pour une attaque ; celle du même nom pour les sorts ordinaires. */
	static FName IconOf(FName Ability);
	static bool IsForged(FName Ability);
	/** Un objet de pâte à montrer, dans le repère des modèles (il regarde vers +Y, Z en haut), à la taille du jeu. */
	static UStaticMesh* BuildMesh(UObject* Outer, const ArcTable::FMesh& Skin, bool bMirror = false);

private:
	AArcHero* Hero() const;
	/** 0 : pas d'arme en main ici. Sinon un numéro qui change avec elle. */
	int32 Wanted() const;
	void Changed();

	TArray<ArcTable::FWeapon> Made;
	TArray<FName> Picked; // les vraies armes prises, même si une quête les a gardées depuis
	int32 Held = INDEX_NONE;
	int32 Serial = 1;
	int32 Applied = 0;
	int32 Lucky = 0; // coups du fer porte-bonheur

	// le modèle, gardé d'un corps à l'autre
	UPROPERTY()
	TObjectPtr<UStaticMesh> Skin;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SkinLeft; // gros poings : l'autre main

	int32 SkinOf = 0;
	float SkinScale = 1.f; // jamais plus grand que 1,5 fois le héros
};
