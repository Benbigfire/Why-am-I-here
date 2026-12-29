// Les gestes des monstres et des boss, et ce que Benjamin peut y changer (Paramètres du projet > Why Am I Here > Animations).
// Les noms affichés sont ceux qu'il voit dans les listes.
#pragma once

#include "CoreMinimal.h"
#include "ArcGestes.generated.h"

/** Même ordre que ArcMAnim::EAct. */
UENUM()
enum class EArcMonsterAct : uint8
{
	Aucun UMETA(DisplayName = "(aucun)"),
	Attaque UMETA(DisplayName = "Attaque normale (petits ennemis)"),
	Pouvoir UMETA(DisplayName = "Pouvoir (petits ennemis)"),
	PieuvreInvoque UMETA(DisplayName = "Matriarche : appelle un tentacule"),
	PieuvreEncre UMETA(DisplayName = "Matriarche : lâche son encre"),
	PieuvreCrache UMETA(DisplayName = "Matriarche : crache"),
	DragonSouffleCiel UMETA(DisplayName = "Vorgath : souffle depuis le ciel"),
	DragonMorsure UMETA(DisplayName = "Vorgath : morsure"),
	DragonQueue UMETA(DisplayName = "Vorgath : coup de queue"),
	DragonSouffleSol UMETA(DisplayName = "Vorgath : souffle droit devant (ancien)"),
	MicaMerde UMETA(DisplayName = "Micacaël : lance ses bombes"),
	MicaNutella UMETA(DisplayName = "Micacaël : lance du Nutella"),
	MicaPoingG UMETA(DisplayName = "Micacaël : poing gauche"),
	MicaPoingD UMETA(DisplayName = "Micacaël : poing droit"),
	MicaEcrase UMETA(DisplayName = "Micacaël : les deux poings"),
	MicaCri UMETA(DisplayName = "Micacaël : cri"),
	MicaMue UMETA(DisplayName = "Micacaël : mue"),
	MicaTourbillon UMETA(DisplayName = "Micacaël : tourbillon"),
	CavCharge UMETA(DisplayName = "Cavalier : charge"),
	CavConeG UMETA(DisplayName = "Cavalier : lance à gauche"),
	CavConeD UMETA(DisplayName = "Cavalier : lance à droite"),
	CavChute UMETA(DisplayName = "Cavalier : le cheval s'écroule"),
	CriHurle UMETA(DisplayName = "Le Cri : hurle"),
	PeintrePinceau UMETA(DisplayName = "Peintre : coup de pinceau"),
	PeintreMachoire UMETA(DisplayName = "Peintre : mâchoires"),
	PeintreJet UMETA(DisplayName = "Peintre : jet"),
	PeintreProtege UMETA(DisplayName = "Peintre : bouclier"),
	PeintreAnime UMETA(DisplayName = "Peintre : anime une toile"),
	PeintreColere UMETA(DisplayName = "Peintre : colère"),
	PeintreSaut UMETA(DisplayName = "Peintre : saute du balcon"),
	PeintrePied UMETA(DisplayName = "Peintre : coup de pied"),
	DragonGriffeG UMETA(DisplayName = "Vorgath : griffe gauche"),
	DragonGriffeD UMETA(DisplayName = "Vorgath : griffe droite"),
	DragonBalaieG UMETA(DisplayName = "Vorgath : souffle vers la gauche"),
	DragonBalaieD UMETA(DisplayName = "Vorgath : souffle vers la droite"),
	ForgeBalaieG UMETA(DisplayName = "Maître de forge : balayage vers la gauche"),
	ForgeBalaieD UMETA(DisplayName = "Maître de forge : balayage vers la droite"),
	ForgeEcrase UMETA(DisplayName = "Maître de forge : grand coup de marteau"),
	ForgePied UMETA(DisplayName = "Maître de forge : coup de pied"),
	ForgeEnclume UMETA(DisplayName = "Maître de forge : frappe l'enclume"),
	ForgeColere UMETA(DisplayName = "Maître de forge : prend feu")
};

/** Même ordre que ArcMAnim::EPiece. */
UENUM()
enum class EArcMorceau : uint8
{
	Racine UMETA(DisplayName = "Tout le corps"),
	Corps UMETA(DisplayName = "Corps"),
	Tete UMETA(DisplayName = "Tête"),
	Machoire UMETA(DisplayName = "Mâchoire"),
	Casserole UMETA(DisplayName = "Casserole (gobelin)"),
	Heaume UMETA(DisplayName = "Heaume (armure)"),
	Couronne UMETA(DisplayName = "Couronne"),
	BrasG UMETA(DisplayName = "Bras gauche"),
	BrasD UMETA(DisplayName = "Bras droit"),
	Arme UMETA(DisplayName = "Arme"),
	JambeG UMETA(DisplayName = "Jambe gauche"),
	JambeD UMETA(DisplayName = "Jambe droite"),
	Cou UMETA(DisplayName = "Cou"),
	JambeAvG UMETA(DisplayName = "Patte avant gauche"),
	JambeAvD UMETA(DisplayName = "Patte avant droite"),
	JambeArG UMETA(DisplayName = "Patte arrière gauche"),
	JambeArD UMETA(DisplayName = "Patte arrière droite"),
	Queue1 UMETA(DisplayName = "Queue, début"),
	Queue2 UMETA(DisplayName = "Queue, milieu"),
	Queue3 UMETA(DisplayName = "Queue, bout"),
	AileG UMETA(DisplayName = "Aile gauche"),
	AileGBout UMETA(DisplayName = "Aile gauche, bout"),
	AileD UMETA(DisplayName = "Aile droite"),
	AileDBout UMETA(DisplayName = "Aile droite, bout"),
	Milieu UMETA(DisplayName = "Milieu (tentacule)"),
	Bout UMETA(DisplayName = "Bout (tentacule)"),
	Lunette UMETA(DisplayName = "Lunette (Micacaël)"),
	Mouches UMETA(DisplayName = "Mouches (Micacaël)")
};

/** ArcMAnim::EFace, décalé d'un. */
UENUM()
enum class EArcExpression : uint8
{
	Prevue UMETA(DisplayName = "Celle prévue"),
	Neutre UMETA(DisplayName = "Neutre"),
	Attaque UMETA(DisplayName = "En colère"),
	Touche UMETA(DisplayName = "Touché"),
	Mort UMETA(DisplayName = "Mort"),
	Content UMETA(DisplayName = "Content"),
	Peur UMETA(DisplayName = "Peur")
};

/** Une pose ajoutée par-dessus un geste. */
USTRUCT()
struct FArcPoseAjoutee
{
	GENERATED_BODY()

	/** Quand le morceau atteint cette pose. 0 : début du geste. 100 : le coup tombe. 200 : fin. Il revient tout seul à sa place. */
	UPROPERTY(EditAnywhere, Category = "Pose", meta = (DisplayName = "Moment", ClampMin = "0", ClampMax = "200", ForceUnits = "%"))
	float Moment = 50.f;

	/** La partie du corps à bouger. Si ce boss n'a pas ce morceau, il ne se passe rien. */
	UPROPERTY(EditAnywhere, Category = "Pose", meta = (DisplayName = "Partie du corps"))
	EArcMorceau Morceau = EArcMorceau::Corps;

	/** Positif : vers l'avant. */
	UPROPERTY(EditAnywhere, Category = "Pose", meta = (DisplayName = "Pencher", ClampMin = "-360", ClampMax = "360", ForceUnits = "deg"))
	float Pencher = 0.f;

	/** Positif : vers sa droite. */
	UPROPERTY(EditAnywhere, Category = "Pose", meta = (DisplayName = "Tourner", ClampMin = "-360", ClampMax = "360", ForceUnits = "deg"))
	float Tourner = 0.f;

	/** Positif : bascule sur sa droite. */
	UPROPERTY(EditAnywhere, Category = "Pose", meta = (DisplayName = "Incliner sur le côté", ClampMin = "-360", ClampMax = "360", ForceUnits = "deg"))
	float Incliner = 0.f;

	UPROPERTY(EditAnywhere, Category = "Pose", meta = (DisplayName = "Avancer", ClampMin = "-500", ClampMax = "500", ForceUnits = "cm"))
	float Avancer = 0.f;

	/** Positif : vers sa droite. */
	UPROPERTY(EditAnywhere, Category = "Pose", meta = (DisplayName = "Décaler sur le côté", ClampMin = "-500", ClampMax = "500", ForceUnits = "cm"))
	float Decaler = 0.f;

	UPROPERTY(EditAnywhere, Category = "Pose", meta = (DisplayName = "Monter", ClampMin = "-500", ClampMax = "500", ForceUnits = "cm"))
	float Monter = 0.f;

	/** 100 : taille normale. */
	UPROPERTY(EditAnywhere, Category = "Pose", meta = (DisplayName = "Taille", ClampMin = "10", ClampMax = "400", ForceUnits = "%"))
	float Taille = 100.f;
};

/** Ce que Benjamin peut changer à l'attaque d'un petit ennemi. */
USTRUCT()
struct FArcAllure
{
	GENERATED_BODY()

	/** 100 : comme prévu. 150 : des mouvements une fois et demie plus grands. 50 : tout en retenue. */
	UPROPERTY(EditAnywhere, Category = "Geste", meta = (DisplayName = "Ampleur", ClampMin = "0", ClampMax = "300", ForceUnits = "%"))
	float Ampleur = 100.f;

	/** Vitesse à laquelle il se remet en place, une fois le coup tombé. La vitesse avant le coup se règle sur la page du boss. */
	UPROPERTY(EditAnywhere, Category = "Geste", meta = (DisplayName = "Vitesse du retour", ClampMin = "25", ClampMax = "400", ForceUnits = "%"))
	float Retour = 100.f;

	UPROPERTY(EditAnywhere, Category = "Geste", meta = (DisplayName = "Expression du visage"))
	EArcExpression Expression = EArcExpression::Prevue;

	/** Appuie sur + pour ajouter une pose : à tel moment, telle partie du corps se place comme ceci. */
	UPROPERTY(EditAnywhere, Category = "Geste", meta = (DisplayName = "Poses ajoutées", TitleProperty = "Morceau"))
	TArray<FArcPoseAjoutee> Poses;
};

/** Pareil pour un boss, dont on peut aussi remplacer le geste par un autre des siens. */
USTRUCT()
struct FArcGeste : public FArcAllure
{
	GENERATED_BODY()

	FArcGeste() {}
	FArcGeste(EArcMonsterAct InJoue) : Joue(InJoue) {}

	/** L'animation jouée. Choisis un autre geste du même boss ; celui d'un autre boss est ignoré. */
	UPROPERTY(EditAnywhere, Category = "Geste", meta = (DisplayName = "Animation jouée"))
	EArcMonsterAct Joue = EArcMonsterAct::Aucun;
};
