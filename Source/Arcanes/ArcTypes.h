// Types communs : éléments, statuts, paramètres de coups.
#pragma once

#include "CoreMinimal.h"
#include "ArcTypes.generated.h"

class UObject;
class UWorld;
class AActor;
class USceneComponent;
class UMeshComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UStaticMesh;
class UMaterialInterface;
class UMaterialInstanceDynamic;

UENUM(BlueprintType)
enum class EArcElement : uint8
{
	None,
	Fire,
	Cold,
	Lightning,
	Water,
	Oil,
	Poison,
	Wind      // à part : il ne laisse rien, il pousse ce qu'il trouve
};

UENUM(BlueprintType)
enum class EArcStatus : uint8
{
	Wet,        // Mouillé
	Burning,    // En feu
	Chilled,    // Refroidi
	Frozen,     // Gelé
	Shocked,    // Électrifié
	Stunned,    // Étourdi
	Oiled,      // Huilé
	Poisoned,   // Empoisonné
	Bleeding,   // Saignement
	Marked,     // Marqué
	Slowed,     // Ralenti
	Drowning,   // Coule
	Shielded,   // Bouclier / bulle
	Frenzy,     // Frénésie
	Haste,      // Rythme : avance et attaque plus vite
	Dancing,    // Danse : ne peut rien faire d'autre
	Asleep,     // Endormi : ne fait rien ; le premier coup le réveille et fait bien plus mal
	Staggered,  // Déséquilibré : un coup vient d'arrêter son geste, un instant (ArcChocCore)
	Flung,      // Projeté par une explosion : il vole, retombe, puis se relève
	Drunk,      // Soûl : l'image d'un héros tangue un peu ; un ennemi titube et rate des coups (ArcSoulCore)
	MAX UMETA(Hidden)
};

UENUM()
enum class EArcTeam : uint8
{
	Heroes,
	Monsters,
	Neutral
};

/** Comment une capacité se manifeste. Ajouter une forme = un case dans AArcHero::ExecuteAbility. */
UENUM()
enum class EArcForm : uint8
{
	Melee,       // arc de frappe devant soi
	Projectile,  // projectile (flèche, boule de feu...)
	Cone,        // souffle / vague devant soi
	Nova,        // zone autour de soi
	Dash,        // charge vers l'avant
	Chain,       // éclair qui rebondit de cible en cible
	Zone,        // zone posée au réticule (nuage, pluie de flèches, tentacules)
	Heal,        // soin de zone sur les alliés
	Leap,        // bond vers le réticule
	BackLeap,    // saut arrière
	Blink,       // téléportation au réticule
	Drain,       // rayon qui prend la vie d'un ennemi (nécromancien)
	Raise,       // relève des serviteurs
	Sacrifice,   // fait éclater ses serviteurs
	Fly,         // vol sur le livre, au-dessus des ennemis et de l'eau
	Devour,      // le livre dévore un ennemi affaibli, même un boss
	Chord,       // accord de guitare : du rythme pour les alliés autour
	Decoy,       // piñata posée au réticule, qui attire les ennemis puis éclate
	Echo,        // rejoue le dernier sort d'un allié, en plus faible
	Hook,        // harpon : ramène un ennemi, ou tire le lanceur vers un boss
	Stance,      // quelques secondes où le lanceur se bat autrement (représailles, arme bénie)
	Spirit,      // petit compagnon qui suit le lanceur, soigne et tire tout seul
	Bomb,        // bâton de dynamite lancé au réticule (ArcPetard)
	Noon         // une balle pour chaque ennemi visible autour de soi
};

UENUM()
enum class EArcZoneKind : uint8
{
	Oil,        // flaque d'huile (s'enflamme)
	Fire,       // sol en feu : confié à AArcElements, jamais un AArcZone
	Puddle,     // eau versée : confiée à AArcElements, jamais un AArcZone
	Ice,        // plaque de glace (marchable sur l'eau)
	Toxic,      // boue toxique
	StormCloud, // nuage d'orage : pluie + foudre
	ArrowRain,  // pluie de flèches
	Sanctuary,  // zone sacrée : soigne les alliés, brûle les ennemis
	Tentacles,  // tentacules qui frappent
	FireLine,   // traînée de feu du dragon (télégraphiée)
	Blood,      // mare de sang : blesse les ennemis, rend la vie à celui qui l'a versée
	Fiesta      // piste de danse : les alliés y frappent plus fort et vont plus vite
};

/** Qui répond à l'appel du nécromancien. */
UENUM()
enum class EArcServant : uint8
{
	Corps,    // les ennemis tombés tout près, sinon des morts sortis de terre
	Archers,  // seulement des squelettes archers
	Titan     // un boss dévoré
};

/** Boss déjà dévoré par le livre : le Festin fait revenir le dernier. */
UENUM()
enum class EArcTitan : uint8
{
	Aucun,
	Matriarche,
	Micacael,
	Forge,
	Conservateur,
	Vorgath
};

UENUM()
enum class EArcItemSlot : uint8
{
	Weapon,
	Armor,
	Relic   // capacité supplémentaire (touche 4)
};

/** Paramètres d'un coup. Tout passe par AArcCharacterBase::ReceiveHit. */
USTRUCT()
struct FArcHit
{
	GENERATED_BODY()

	float Damage = 0.f;
	EArcElement Element = EArcElement::None;
	bool bHeavy = false;       // coup lourd : brise la glace
	bool bProjectile = false;
	bool bDot = false;         // dégât sur la durée (pas de recul, pas de gros chiffre)
	bool bNoChain = false;     // la foudre ne rebondit plus
	bool bNoStagger = false;   // n'arrête pas le geste de la victime
	float Blast = 0.f;         // souffle d'une explosion : vitesse à laquelle un ennemi est projeté
	float Stun = 0.f;
	float Bleed = 0.f;
	float Push = 0.f;
	float Mark = 0.f;
	FVector From = FVector::ZeroVector;
};

namespace Arc
{
	FString StatusName(EArcStatus S);
	FLinearColor StatusColor(EArcStatus S);
	/** Nom du logo de l'effet (T_Effet_<nom>). */
	FString StatusIcon(EArcStatus S);
	/** Couleur de l'effet dans l'interface (logo, texte, billes) : bien distincte pour chacun. */
	FLinearColor StatusUiColor(EArcStatus S);
	FLinearColor ElementColor(EArcElement E);
	FString ElementName(EArcElement E);
	EArcElement ParseElement(const FString& S);
	bool ParseStatus(const FString& S, EArcStatus& Out);
	/** Trop bref pour un logo : cela se lit sur le corps. */
	inline bool HasIcon(EArcStatus S) { return S != EArcStatus::Staggered && S != EArcStatus::Flung; }

	/** Charge une forme de base du moteur : Cube, Sphere, Cylinder, Cone, Plane. */
	UStaticMesh* Shape(const TCHAR* Name);
	/** Matériau de base : /Game/Arc/M_Arc s'il existe (paramètres Color + Glow), sinon BasicShapeMaterial. */
	UMaterialInterface* BaseMaterial();
	/** Crée un matériau dynamique coloré sur un composant (slot 0). Glow > 0 = lumineux si M_Arc existe. */
	UMaterialInstanceDynamic* Paint(UMeshComponent* Comp, const FLinearColor& Color, float Glow = 0.f);
	void SetColor(UMaterialInstanceDynamic* MID, const FLinearColor& Color, float Glow = 0.f);
	/** Lumière d'effet, brève ou mobile : ni reflet blanc, ni rebond calculé avec retard (il laissait des traînées). */
	void SoftLight(UPointLightComponent* L);
	/** Ajoute un morceau de mesh visuel (sans collision) attaché à Parent. Utilisé pour bâtir les personnages. */
	UStaticMeshComponent* AddPart(AActor* Owner, USceneComponent* Parent, const TCHAR* ShapeName,
		const FVector& Loc, const FVector& Scale, const FRotator& Rot, const FLinearColor& Color, float Glow = 0.f);

	/** Heure serveur partagée (statuts, recharges). */
	double Now(const UObject* WorldContext);
}
