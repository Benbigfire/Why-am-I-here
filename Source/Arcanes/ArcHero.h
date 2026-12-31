// Héros joué. Vue isométrique : la caméra est indépendante, le héros se tourne vers sa cible.
// Toutes les capacités passent par ExecuteAbility (serveur), décrites par les données d'ArcAbilities.
#pragma once

#include "CoreMinimal.h"
#include "ArcArbreCore.h"
#include "ArcPerks.h"
#include "ArcCharacterBase.h"
#include "ArcAbilities.h"
#include "ArcJeuCore.h"
#include "ArcRoomView.h"
#include "ArcHero.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UArcRelicBag;
class UArcNecro;
class UArcForge;
struct FArcSavedRun;
namespace ArcConfort { enum class ECombo : uint8; }

/** Un saut hors du train (ArcChuteCore.h). */
USTRUCT()
struct FArcPlongeon
{
	GENERATED_BODY()

	UPROPERTY()
	double At = 0.0;         // heure du départ ; 0 : jamais

	UPROPERTY()
	FVector2D Side = FVector2D::ZeroVector; // vers l'extérieur

	UPROPERTY()
	float Floor = 0.f;       // le sol où il tombe : plus bas au-dessus du canyon
};

UCLASS()
class ARCANES_API AArcHero : public AArcCharacterBase
{
	GENERATED_BODY()

	friend class AArcEssaiAth; // propose les cartes de son choix
	friend class AArcVitrine; // lance les capacités pour la vitrine des effets
	friend class AArcEntremonde; // l'immobilise pendant les scènes entre la tour et le désert
	friend class UArcGuard;   // le bouclier du guerrier : rage, sort interrompu, secousse
	friend class UArcNecro;   // serviteurs comptés dans la ressource, vol, boss dévorés
	friend class UArcMusic;   // la guitare change l'attaque de base
	friend class UArcPistolero; // ses deux armes changent l'attaque de base et sa recharge
	friend class UArcSucre;   // le bonbon magique : vitesse
	friend class UArcVoie;    // les passifs et le grand pouvoir de l'arbre : recharges, vitesse, corps caché dans la boule
	friend class UArcRelicBag; // les reliques changent ses sorts, sa vie et sa roulade

public:
	AArcHero();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual FString GetDisplayName() const override;

	// ----- Commandes locales (appelées par le PlayerController) -----
	void SetMoveTarget(const FVector& Target);
	void ClearMoveTarget() { bHasMoveTarget = false; }
	/** S'arrête, tourné vers ce point : pour parler à quelqu'un. */
	void StopFacing(const FVector& Point) { bHasMoveTarget = false; FaceTowards(Point); }
	void SetStickMove(const FVector2D& Stick) { StickMove = Stick; }
	void SetAim(const FVector& Point) { AimPoint = Point; bAimRay = false; }
	/** Souris : garde aussi le rayon caméra -> curseur, pour viser le corps qu'on voit et pas le sol derrière. */
	void SetAimRay(const FVector& Point, const FVector& RayO, const FVector& RayD) { AimPoint = Point; AimRayO = RayO; AimRayD = RayD; bAimRay = true; }
	void SetAttackHeld(bool bHeld);
	/** Manette : bAim choisit la cible à la place du joueur, bCast lance aussi l'attaque et les sorts tout seul. */
	void SetPadAssist(bool bAim, bool bCast);
	/** Suit la cible à chaque image, à la place de SetAim. */
	void TickAutoAim();
	bool IsAutoAiming() const { return bAutoAim; }
	bool IsAutoCasting() const { return bAutoCast; }
	/** Ennemi que l'attaque de base va viser (peut être nul). */
	AArcCharacterBase* GetAutoTarget() const { return bAutoAim ? AutoTarget.Get() : nullptr; }
	bool TryCast(int32 Slot);
	/** Lance le sort, ou le garde en mémoire un court instant s'il n'est pas encore prêt. */
	void RequestCast(int32 Slot);
	/** Secousse de caméra en cours (droite, haut), reprise par la caméra du couch coop. */
	FVector2D GetShakeOffset() const { return ShakeOffset; }
	class UArcGuard* GetGuard() const { return Guard; }
	UArcNecro* GetNecro() const { return Necro; }
	/** Assez de ressource, et assez de vie pour les sorts qui en coûtent (jamais mortels). */
	bool CanPay(const FArcAbility& A) const { return Resource >= A.Cost && (A.LifeCost <= 0.f || Health > A.LifeCost * MaxHealth + 1.f); }
	class UArcMusic* GetMusic() const { return Music; }
	class UArcPistolero* GetPistolero() const { return Pistolero; }
	/** Les armes qu'il a fabriquées (à partir de l'Ouest). */
	UArcForge* GetForge() const { return Forge; }
	class UArcSucre* GetSucre() const { return Sucre; }
	/** Les passifs et le grand pouvoir de son arbre. */
	class UArcVoie* GetVoie() const { return Voie; }
	/** Son corps en pâte ; nullptr si les modèles ne sont pas importés. */
	UArcModel* GetBodyModel() const { return Model; }
	bool IsDashing() const { return DashLeft > 0.f; }
	int32 GetLastCastSlot() const { return CastSlot; }
	/** Préparation en cours : le geste est parti, l'effet pas encore. */
	bool IsCasting() const { return CastLeft > 0.f; }
	/** Avancement de la préparation, 0 à 1 (0 si aucun sort ne se prépare). */
	float GetCastAlpha() const { return IsCasting() ? 1.f - CastLeft / FMath::Max(0.01f, CastWindup) : 0.f; }
	/** Durée de cette préparation : celle du sort, ou le temps qu'il reste avant de toucher le sol pour un coup plongeant. */
	float GetCastWindup() const { return CastWindup; }
	/** Le geste en cours est une attaque en saut. */
	bool IsAirCast() const { return bAirCast; }
	/** Dernier sort commencé, et compteur qui change à chaque nouveau geste : lus par les animations sur chaque machine. */
	const FArcAbility& GetCastAbility() const { return CastAbility; }
	int32 GetCastSerial() const { return CastSerial; }
	/** Roulade ; devant un canal ou un obstacle bas, un saut qui le passe (ArcJumpCore.h). */
	void TryDodge();
	/** Saut en cours, sur chaque machine. On peut attaquer et lancer un sort en l'air : le saut n'annule rien. */
	bool IsJumping() const { return bJump; }
	virtual bool IsOverboard() const override;
	/** Saute du train s'il est au bord et pousse vers le vide (joueur local). Faux : rien ne se passe. */
	bool JumpOff(const FVector& Dir);
	/** Avancement du saut, 0 à 1 (0,5 : au sommet). */
	float GetJumpAlpha() const;
	/** Change à chaque nouveau saut. */
	int32 GetJumpSerial() const { return JumpSerial; }
	/** Reste suspendu au sommet ce temps de plus, pour un coup en l'air ; sans effet une fois le sommet passé. À appeler sur chaque machine. */
	void HoldJump(float Seconds);
	void ChooseOffer(int32 Index);
	void ChooseClass(int32 Index);
	/** Le héros d'un autre joueur qui a déjà pris cette classe, nul si elle est libre pour For. Rien n'est mémorisé : une classe
	 *  se libère dès que son joueur part ou en change. Plus de joueurs que de classes : elles redeviennent toutes libres. */
	static const AArcHero* ClassTakenBy(const UWorld* W, FName Class, const AArcHero* For);
	/** Première classe libre à partir de From, dans l'ordre des cartes. */
	static int32 FreeClass(const UWorld* W, int32 From, const AArcHero* For);
	/** Changer d'avis : rendre sa classe tant qu'un autre joueur choisit encore la sienne et que la première manche n'a pas commencé. */
	bool CanReleaseClass() const;
	void ReleaseClass();
	void Zoom(float Delta);

	// ----- Serveur -----
	void Equip(FName ItemId);
	/** Rend une part de la ressource (rage, mana, foi, concentration). */
	void Refill(float Part) { Resource = FMath::Min(MaxResource, Resource + Part * MaxResource); }
	/** Un niveau de plus et ses cartes : à la fin de chaque salle. */
	void ServerLevelUp(bool bCardsNow = true);
	/** L'Ouest, quête : un de ses sorts qui dormaient revient ; s'il les a tous, un point pour l'arbre. */
	void FindSpell();
	/** Un camp de l'Ouest est nettoyé : un sort qui dormait, sinon un niveau une fois sur deux. */
	void CampReward();
	/** Propose les cartes qui attendent, ou ouvre l'arbre s'il y a un point à placer. */
	void OfferPending();

	// ----- L'arbre de compétences, dès l'Ouest et seul : ArcHeroArbre.cpp, règles dans ArcArbreCore.h -----
	bool UsesTree() const;
	const ArcArbre::FTree& GetTree() const { return Tree; }
	ArcArbre::FOwned GetOwned() const;
	/** Appris mais pas en main. */
	const TArray<FName>& GetBench() const { return Bench; }
	bool IsTreeOpen() const { return bTreeOpen; }
	/** Le sort qui attend qu'on lui choisisse une place ; vide : aucun. */
	FName GetSwapIn() const { return SwapIn; }
	const TArray<FName>& GetSpells() const { return Spells; }
	/** Faux : pas d'arbre ici, ou un combat. */
	bool OpenTree();
	/** Un pas en arrière, puis la fermeture. */
	void CloseTree();
	/** Une case de l'écran : 7 par voie, puis les sorts en réserve ; pendant un échange, l'emplacement. */
	void ChooseNode(int32 Index);
	/** Essais et menu Debug : des points, et le grand pouvoir chargé. */
	void DebugTree(int32 Points);
	/** Une classe, des cartes ou l'arbre attendent sa réponse. */
	bool HasMenu() const { return !bClassChosen || Offers.Num() > 0 || bTreeOpen; }
	/** Avancée dans la salle, de 0 à 1 : remplit la barre d'expérience. */
	void SetRoomProgress(float Part) { XP = FMath::Clamp(FMath::FloorToInt32(Part * XPToNext()), 0, XPToNext() - 1); }
	void Revive(const FVector& At);
	void SetClass(FName NewClass);
	/** Essais : habille le héros d'améliorations et d'un élément, « belier+elan+feu » ; la classe suit. */
	void DebugWear(const FString& List);
	/** Essais : comme après une vraie partie jusqu'à ce niveau, avec des cartes, des objets et trois reliques au hasard. */
	void DebugKit(int32 NewLevel);
	/** Sauvegarde (ArcSave.h) : tout ce que ce héros a gagné, sans l'état du combat. */
	void StoreTo(FArcSavedRun& Run) const;
	/** Après l'entremonde : combien de ses sorts il a retrouvés, dans l'ordre où il les avait. -1 : tous. */
	void SetSpellsAwake(int32 Num);
	int32 GetSpellsAwake() const { return SpellsAwake; }
	/** Lui rend le sort suivant ; son nom, ou vide s'il les avait déjà tous. Pour les quêtes et les découvertes de l'Ouest. */
	FString WakeSpell();
	/** Reprise : sur un héros tout neuf. */
	void RestoreFrom(const FArcSavedRun& Run);
	/** Classe et cartes choisies : rien n'attend une réponse du joueur. Un point d'arbre pas encore placé n'attend rien : il est
	    sauvegardé, et l'arbre ne s'ouvre qu'au calme dans l'Ouest. Le compter ici bloquait la reprise au milieu de l'entremonde. */
	bool IsSettled() const { return bClassChosen && !bDead && Offers.Num() == 0 && PendingLevels == 0 && !bTreeOpen; }
	/** À plusieurs, quand le temps de choix est écoulé. */
	void ChooseForMe();
	/** Même limite de temps, pour la fiche : elle se referme chez ce joueur. */
	void StopReading();
	void SetPlayerSlot(uint8 InSlot) { PlayerSlot = InSlot; RebuildKit(); }

	// ----- Serveur : pouvoirs des améliorations (ArcPerks) -----
	/** Relevé par un sort, à la moitié de sa vie. */
	void ReviveWeak(const FVector& At) { Revive(At); Health = MaxHealth * 0.5f; }
	/** Change le moment où un sort est prêt, chez le joueur aussi. */
	void SetReady(int32 Slot, double At);
	float GetDamageScale() const { return DamageScale(); }
	FArcPerkState PerkState;

	// ----- Drunken Master : le clerc qui a le vin de messe. L'état soûl lui-même est dans AArcCharacterBase -----
	/** Il a le sort, même quand ses armes sont restées à l'entrée du saloon : là aussi, l'alcool le rend fort. */
	bool IsDrunkMaster() const { return Spells.Contains(FName(TEXT("vin_messe"))); }
	/** Serveur : un ennemi tué, il reste soûl un peu plus longtemps (Encore un verre). */
	void KeepDrinking();
	virtual float DrunkScreen() const override { return IsDrunkMaster() ? ArcJeu::DrunkScreen : 1.f; }
	/** Lui ne rate pas ses coups. */
	virtual float DrunkClumsy() const override { return IsDrunkMaster() ? 0.f : 1.f; }
	/** Distance à laquelle les ennemis s'en prennent d'abord à lui (0 : comme à tout le monde). */
	float GetLure() const { return PerkState.Stance.Perk.Lure; }
	/** Tiré par son harpon ; frappe ce qu'il traverse, sauf Skip, déjà touché. S'arrête au bord s'il tomberait. */
	void Zip(const FArcAbility& A, const FVector& Dir, float Dist, AArcCharacterBase* Skip);

	/** Serveur : un de ses sorts vient de déclencher un combo d'éléments. Ses autres sorts reviennent un peu plus vite (ArcConfortCore.h). */
	void RewardCombo(ArcConfort::ECombo Kind);
	/** Chez son joueur, pour l'ATH : dernier combo ou dernière esquive parfaite, et dernier sort demandé mais pas prêt. */
	double RewardedAt = -10.0;
	double RefusedAt = -10.0;
	int32 RefusedSlot = INDEX_NONE;
	/** Chez son joueur : ce qu'il a déjà fait depuis la dernière lecture (bits d'ArcConfort::ELesson). */
	uint32 LearnedNow = 0;
	bool IsAttackHeld() const { return bAttackHeld; }
	/** L'état de l'ennemi que ses sorts vont viser (ArcConfort::EOn), 0 s'il n'y a personne. Relu quelques fois par seconde. */
	uint32 GetAimedState();

	/** Intouchable encore quelques secondes. */
	void Spare(float Seconds);

	/** Après une téléportation (nouvel étage) : oublie la destination du clic droit. */
	UFUNCTION(Client, Reliable)
	void ClientResetMove();

	// ----- Lecture (ATH) -----
	const FArcKit& GetKit() const { return Kit; }
	/** Pièces et reliques du marchand. */
	UArcRelicBag* GetRelics() const { return Relics; }
	const FArcClassDef* GetClassDef() const { return ArcData::FindClass(ClassId); }
	float GetCooldownLeft(int32 Slot) const;
	float GetResource() const { return Resource; }
	float GetMaxResource() const { return MaxResource; }
	int32 GetLevel() const { return Level; }
	int32 GetXP() const { return XP; }
	float GetXPPct() const { return float(XP) / FMath::Max(1, XPToNext()); }
	const TArray<FName>& GetOffers() const { return Offers; }
	/** Une carte de capacité est à choisir (connu de tous les joueurs). */
	bool IsChoosing() const { return bChoosing && bClassChosen; }
	/** Ce joueur lit sa fiche : le jeu attend, comme pour un choix (connu de tous les joueurs). */
	bool IsReading() const { return bReading; }
	UFUNCTION(Server, Reliable)
	void ServerSetReading(bool bOn);
	int32 NumSpells() const { return Spells.Num(); }
	FArcCard DescribeOffer(int32 Index) const;
	/** Dégâts affichés = dégâts réels du héros. */
	float ShownDamageScale() const { return DamageScale() * Kit.DamageMul; }
	const TArray<FName>& GetEquipped() const { return Equipped; }
	const TArray<FName>& GetUpgrades() const { return Upgrades; }
	bool NeedsClassChoice() const { return !bClassChosen; }
	FLinearColor GetPlayerColor() const { return SlotColor(PlayerSlot); }
	static FLinearColor SlotColor(uint8 Slot);
	FVector GetAimPoint() const { return AimPoint; }
	/** Renvoie la dynamite allumée à portée ; faux s'il n'y en a pas. */
	bool KickDynamite();
	/** Attaque du train : tire le levier de conduite s'il est à portée ; faux sinon. */
	bool PullTrainLever();
	/** Bagarre du saloon : ramasse, lance, ou tire une boule de billard (ArcBagarre). Vrai si l'appui a servi. */
	bool UseBricole();
	/** Ce qu'il tient pendant la bagarre, ou nullptr. */
	class AArcBricole* GetHeld() const;
	/** Appelé par l'objet sur chaque machine. New nul : il ne tient plus Was. */
	void SetHeld(class AArcBricole* New, const class AArcBricole* Was);
	/** Au village : ouvre la cellule du shérif devant laquelle il est, ou demande une bière au comptoir. Vrai si l'appui a servi. */
	bool TryVillageAct();
	/** Où irait celle-ci s'il la renvoyait maintenant. */
	FVector DynamiteGoal() const;
	int32 XPToNext() const { return 100; } // en pour cent de la salle

	/** Banc d'essai (ArcAimRange) : visée simulée et compteur de projectiles au but. */
	bool bBotAim = false;
	int32 ShotsLanded = 0;
	float LastCorrectionDeg = 0.f;

	UPROPERTY(ReplicatedUsing = OnRep_Kit)
	uint8 PlayerSlot = 0;

	virtual float ReceiveHit(const FArcHit& Hit, AArcCharacterBase* Source) override;

protected:
	virtual void OnDied(AArcCharacterBase* Killer) override;
	virtual float IncomingDamageMul(const FArcHit& Hit) const override;
	/** L'aide en combat choisie dans Options, Confort. */
	virtual float Endure(float Amount) override;
	// reliques du marchand : ArcRelics.cpp
	virtual float OutgoingDamageMul(EArcElement El) const override;
	virtual void OnHurt(AArcCharacterBase* Source) override;
	virtual bool CheatDeath() override;
	virtual void UpdateMovementSpeed() override;
	virtual bool HoldsFirm() const override; // en pleine charge ou en vol sur le livre
	virtual void OnDealtHit(AArcCharacterBase* Victim, const FArcHit& Hit, float Amount, bool bKilled) override;

private:
	UFUNCTION(Server, Reliable)
	void ServerKick(class AArcDynamite* D, FVector Goal);

	UFUNCTION(Server, Reliable)
	void ServerPullLever();

	UFUNCTION(Server, Reliable)
	void ServerBricole(class AArcBricole* Item, FVector Goal);

	UFUNCTION(Server, Reliable)
	void ServerVillageAct();

	UFUNCTION(Server, Reliable)
	void ServerCast(int32 Slot, FVector Aim, AArcCharacterBase* AimTarget);

	/** Retour de coup, seulement chez le joueur qui a frappé. */
	UFUNCTION(Client, Unreliable)
	void ClientHitFeedback(bool bHeavy, bool bKilled);

	/** Combo ou esquive parfaite : ce que le joueur en voit et en sent. */
	UFUNCTION(Client, Unreliable)
	void ClientReward(bool bDodge);

	/** Course décidée par le serveur (harpon) : le joueur la fait aussi de son côté. */
	UFUNCTION(Client, Reliable)
	void ClientDash(FVector Dir, float Speed, float Duration);

	UFUNCTION(Client, Reliable)
	void ClientSetReady(int32 Slot, double At);

	/** Visée assistée : corrige discrètement la visée et désigne l'ennemi aidé (peut être nul). */
	AArcCharacterBase* AssistAim(const FArcAbility& A, FVector& InOutAim);
	// ----- Visée et sorts automatiques (manette) -----
	/** Distance à laquelle cette capacité peut atteindre un ennemi, sans dépasser ce qu'on voit à l'écran. */
	float AutoReach(const FArcAbility& A) const;
	/** L'ennemi le plus pertinent : proche, visible, plutôt du côté où pousse le stick. */
	AArcCharacterBase* FindAutoTarget(const FArcAbility& A) const;
	/** Place le point visé pour cette capacité. Rend l'ennemi choisi (peut être nul : on vise devant soi). */
	AArcCharacterBase* AutoAimFor(const FArcAbility& A);
	void TickAutoCast();
	/** Sorts automatiques : vrai si ce sort sert à quelque chose maintenant. */
	bool WantsCast(const FArcAbility& A);
	/** Un allié (ou soi-même) a besoin de soins dans ce rayon. */
	AArcCharacterBase* FindHurtAlly(float Radius) const;
	/** Le sol continue jusque-là : pas de charge ni de téléportation automatique dans le vide ou dans l'eau. */
	bool IsSafeMove(const FVector& To) const;
	/** Direction du stick gauche, ou celle du regard s'il est au repos. */
	FVector StickOrForward() const;

	/** Petit pas vers un ennemi juste hors de portée de mêlée. */
	void MeleeStep(const FArcAbility& A, const AArcCharacterBase* AimTarget);
	void UpdateShake(float Dt);
	void UpdateView(float Dt);

	UFUNCTION(Server, Reliable)
	void ServerDodge(FVector Dir);

	UFUNCTION(Server, Reliable)
	void ServerJump(FVector Dir, float Dist);

	/** Bond d'attaque : une roulade transformée en saut, sans nouvelle invulnérabilité. */
	UFUNCTION(Server, Reliable)
	void ServerHop(FVector Dir, float Dist);
	void TryHop(int32 Slot);

	UFUNCTION()
	void OnRep_Jump();

	void StartJump(const FVector& Dir, float Dist);
	UFUNCTION(Server, Reliable)
	void ServerJumpOff(FArcPlongeon Jump);
	/** Un saut possible depuis ici ? */
	bool PlanJumpOff(const FVector& Dir, FArcPlongeon& Out) const;
	void TickOverboard();
	void EndOverboard();
	void EndJump();

	UFUNCTION(Server, Reliable)
	void ServerChooseOffer(int32 Index);

	UFUNCTION(Server, Reliable)
	void ServerChooseClass(FName NewClass);

	UFUNCTION(Server, Reliable)
	void ServerReleaseClass();

	UFUNCTION()
	void OnRep_Kit();

	UFUNCTION()
	void OnRep_Cast();

	void RebuildKit();
	void BuildBody();
	/** Le héros arme son geste, sur chaque machine. L'effet part à la fin, dans ReleaseCast. */
	void BeginCast(int32 Slot, const FVector& Aim, AArcCharacterBase* AimTarget);
	void ReleaseCast();
	/** Geste interrompu (étourdi, gelé, roulade) : le sort n'est pas perdu, sa recharge et son coût sont rendus. */
	void CancelCast();
	void TickCast(float Dt);
	void ExecuteAbility(const FArcAbility& A, const FVector& Aim, AArcCharacterBase* AimTarget = nullptr);
	/** Boit le vin de messe, et le recrache en flammes avec Cracheur de feu. */
	void Drink(const FArcAbility& A, const FVector& Aim, AArcCharacterBase* AimTarget);
	/** Sur chaque machine : la bouteille dans sa main gauche, à la place de son livre, le temps de boire. */
	void TickFlask(float Dt);
	/** Le vin de messe tel qu'il l'a en main ; nul au saloon, où les sorts sont remplacés par les poings. */
	const FArcAbility* Wine() const { return Kit.Abilities.FindByPredicate([](const FArcAbility& A) { return A.Perk.Drunk > 0.f; }); }
	/** Ce que l'ivresse ajoute à ses coups (1 : rien). */
	float DrunkMul() const;
	void MeleeStrike(const FArcAbility& A, const FVector& Dir, AArcCharacterBase* AimTarget);
	/** Vrai si quelqu'un a été touché. */
	bool MeleeHit(const FArcAbility& A, const FVector& Dir, float Reach, float AngleDeg);
	void NovaHit(const FArcAbility& A, float DmgScale) { ArcPerks::NovaAt(*this, A, GetActorLocation(), DmgScale); }
	/** Course en ligne droite : exactement Speed * Duration cm, sans mur sur le chemin. */
	void StartDash(const FVector& Dir, float Speed, float Duration);
	static constexpr float WalkFriction = 8.f;    // remis après chaque course
	static constexpr float WalkBrake = 3000.f;
	// roulade
	static constexpr float DodgeRange = 340.f;
	static constexpr float DodgeTime = 0.22f;
	static constexpr float HopMax = 420.f; // bond d'attaque le plus long
	/** Bond en cloche vers ce point (serveur et joueur local) ; l'atterrissage frappe, dans Tick. */
	void StartLeap(const FArcAbility& A, const FVector& To);
	static float DashTime(const FArcAbility& A) { return A.ZoneDuration > 0.f ? A.ZoneDuration : 0.3f; }
	void RollOffers();
	void RollNext();
	/** L'arbre a un point à placer : vrai s'il s'est ouvert, ou s'il attend la fin du combat. */
	bool OfferTree();
	void GivePoint();
	void SpendRest();
	void PutSpell(FName Id, int32 At);
	void ForgetTree();
	void StoreTree(FArcSavedRun& Run) const;
	void RestoreTree(const FArcSavedRun& Run);
	bool IsBareHanded() const { return bBare || bRaw; }
	/** Applique une carte, sans refaire le kit. */
	void TakeOffer(FName Packed);
	void OffersChanged();
	float DamageScale() const { return ArcBalance::LevelDamage(Level) * ArcJeu::HeroDamage; }
	FVector ClampToRange(const FVector& Aim, float Range) const;
	void FaceTowards(const FVector& Point);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USpringArmComponent> CameraArm;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<class UArcGuard> Guard;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UArcNecro> Necro;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<class UArcMusic> Music;

	UPROPERTY()
	TObjectPtr<class UArcPistolero> Pistolero;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UArcForge> Forge;

	UPROPERTY()
	TObjectPtr<class UArcVoie> Voie;

	UPROPERTY()
	TObjectPtr<class UArcSucre> Sucre;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UArcRelicBag> Relics;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> BodyParts;

	UPROPERTY()
	TObjectPtr<USceneComponent> WeaponPivot;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Flask;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> FlaskHand;

	float SipLeft = 0.f; // la bouteille reste visible ce temps-là

	UPROPERTY(ReplicatedUsing = OnRep_Kit)
	FName ClassId = TEXT("mage");

	/** Sorts appris, dans l'ordre des touches Q W E (3 au plus). */
	UPROPERTY(ReplicatedUsing = OnRep_Kit)
	TArray<FName> Spells;

	/** Élément de l'attaque de base : le dernier obtenu, par une carte ou une arme. */
	UPROPERTY(ReplicatedUsing = OnRep_Kit)
	EArcElement BaseElement = EArcElement::None;

	UPROPERTY(ReplicatedUsing = OnRep_Kit)
	TArray<FName> Upgrades;

	UPROPERTY(ReplicatedUsing = OnRep_Kit)
	TArray<FName> Equipped;

	UPROPERTY(Replicated)
	bool bClassChosen = false;

	UPROPERTY(Replicated)
	bool bChoosing = false;

	UPROPERTY(Replicated)
	bool bReading = false;

	UFUNCTION(Client, Reliable)
	void ClientStopReading();

	UPROPERTY(Replicated)
	int32 Level = 1;

	UPROPERTY(Replicated)
	int32 XP = 0;

	UPROPERTY(Replicated)
	float Resource = 100.f;

	UPROPERTY(Replicated)
	float MaxResource = 100.f;

	UPROPERTY(Replicated)
	TArray<FName> Offers;

	UPROPERTY(Replicated)
	TArray<double> ReadyAt;

	/** Dernier sort lancé, pour que les autres joueurs voient le bon geste. */
	UPROPERTY(Replicated)
	uint8 CastSlot = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Cast)
	uint8 CastCounter = 0;

	/** Pour que les autres joueurs voient le saut. */
	UPROPERTY(ReplicatedUsing = OnRep_Jump)
	uint8 JumpCounter = 0;

	/** Le dernier saut hors du train ; chaque machine en déduit la même chute. */
	UPROPERTY(Replicated)
	FArcPlongeon Plongeon;
	bool bOff = false;      // la chute est montrée en ce moment
	bool bOffLanded = false, bOffHidden = false;
	double OffDist = 0.0;   // la distance du train au moment du saut

	FArcKit Kit;
	bool bBare = false;     // au saloon, ou dans l'entremonde : pas d'armes, les poings remplacent les sorts
	bool bBarFilled = false; // serveur : le saloon est garni (AArcBricole::Fill)
	TWeakObjectPtr<class AArcBricole> Held; // ce qu'il a attrapé pendant la bagarre
	bool IsBareNow() const;
	bool bRaw = false;      // dans l'entremonde : une ébauche de pâte, sans rien de sa classe (ArcEntremonde.h)
	int32 SpellsAwake = -1; // sorts revenus depuis l'entremonde ; -1 : tous. Solo seulement, donc pas répliqué
	FName BuiltClass;
	TArray<double> LocalReady;
	int32 PendingLevels = 0;
	int32 CampsDone = 0;    // depuis qu'il a tous ses sorts
	ArcArbre::FTree Tree;   // solo seulement, donc pas répliqué, comme tout ce qui suit
	TArray<FName> Bench;    // sorts appris, mais pas en main
	FName SwapIn;           // celui-ci attend qu'on lui choisisse une place
	bool bTreeOpen = false;
	bool bTreeAuto = false; // ouvert tout seul par un point gagné : il se refermera tout seul
	bool bTreeNews = false; // un point neuf : l'arbre s'ouvre dès que c'est calme
	int32 OilShots = 0;

	// Préparation d'un sort
	FArcAbility CastAbility;
	int32 PreparedSlot = 0;
	int32 CastSerial = 0;
	float CastLeft = 0.f;
	float CastWindup = 0.f;
	bool bAirCast = false;  // attaque en saut
	bool bJumpUsed = false; // un seul coup ou sort par saut
	FVector CastAim = FVector::ZeroVector;
	TWeakObjectPtr<AArcCharacterBase> CastTarget;
	FVector CastTargetFrom = FVector::ZeroVector; // où était la cible au début du geste

	// Déplacement local
	bool bHasMoveTarget = false;
	FVector MoveTarget = FVector::ZeroVector;
	FVector2D StickMove = FVector2D::ZeroVector;
	FVector AimPoint = FVector::ZeroVector;
	bool bAimRay = false;
	FVector AimRayO = FVector::ZeroVector;
	FVector AimRayD = FVector::ZeroVector;
	TWeakObjectPtr<AArcCharacterBase> StickyTarget;
	double StickyUntil = 0.0;
	int32 BufferedSlot = INDEX_NONE;
	double BufferedUntil = 0.0;
	float Trauma = 0.f; // secousse de caméra, 0 à 1
	FVector2D ShakeOffset = FVector2D::ZeroVector;
	float DrunkSway = 0.f; // tangage de l'image, 0 à 1
	FArcRoomView RoomView;
	float ZoomIn = 0.f; // 0 : toute la salle, 1 : tout près du héros
	bool bAttackHeld = false;
	bool bAutoAim = false;
	bool bAutoCast = false;
	TWeakObjectPtr<AArcCharacterBase> AutoTarget;
	double NextAutoLook = 0.0;
	double NextAutoThink = 0.0;
	double NextAutoSpell = 0.0;
	int32 LastAutoSlot = 0;
	double DodgeReady = 0.0;
	double InvulnUntil = 0.0;
	double RollSafe = 0.0;      // serveur : jusque-là, un coup est esquivé par la roulade
	bool bRollPaid = false;     // cette roulade a déjà été récompensée
	double NextCombo = 0.0;
	double NextAimedRead = 0.0;
	uint32 AimedState = 0;

	// Charge / roulade
	float DashLeft = 0.f;
	FVector DashDir = FVector::ZeroVector;
	float DashSpeed = 0.f;
	FArcAbility DashAbility;
	bool bDashHits = false;
	bool bLeap = false;     // bond en cours : l'atterrissage frappe
	float LeapTime = 0.f;   // durée du bond, 0 = course au sol
	bool bJump = false;     // petit saut en cours
	double RollUntil = 0.0; // roulade en cours : attaquer la change en bond
	float JumpLeft = 0.f;   // ce qu'il en reste
	float JumpHold = 0.f;   // temps suspendu au sommet, pas encore pris
	float JumpHeld = 0.f;   // demandé en tout depuis le départ
	int32 JumpSerial = 0;
	TSet<TWeakObjectPtr<AArcCharacterBase>> DashHit;

	float CastAnim = 0.f;
	float StepTimer = 0.f;
	bool bLyingForIntro = false;
};
