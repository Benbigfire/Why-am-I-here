// Interface dessinée en code. Héros, sorts et cartes de choix en pâte à modeler : ArcHUDPate.cpp. Le reste : ArcHUD.cpp.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ArcAbilities.h"
#include "ArcAthCore.h"
#include "ArcBossBarCore.h"
#include "ArcCarteCore.h"
#include <atomic>
#include <vector>
#include "ArcHUD.generated.h"

class AArcHero;
class UTexture2D;
struct FArcCard;
struct FArcEffectInfo;
struct FArcUpgradeDef;

/** Une capacité expliquée sur la fiche du personnage. */
struct FArcSheetLine
{
	FName Icon;
	FString Key;
	FString Name;
	FString Price;   // recharge et coût
	FString Desc;
	FString Numbers;
	FLinearColor Color = FLinearColor::White;
	TArray<FArcEffectInfo> Effects;
	TArray<const FArcUpgradeDef*> Upgrades;
};

UCLASS()
class ARCANES_API AArcHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	void AddWorldText(const FVector& Loc, const FString& Text, const FLinearColor& Color, bool bBig);
	/** Dégâts : un seul chiffre par cible, qui grossit coup après coup. Ceux des coéquipiers en ligne ne s'affichent pas. */
	void AddDamage(class AArcCharacterBase* Victim, const FVector& Loc, float Amount, const FLinearColor& Color, class AArcCharacterBase* By, bool bDot);
	void Announce(const FString& Title, const FString& Sub, const FLinearColor& Color);
	void AddFeed(const FString& Line, const FLinearColor& Color);

	bool bBigMap = false;
	// la carte : ArcHUDCarte.cpp, et tout ce qu'elle montre : ArcCarteCore.h
	/** Seul, le jeu est en pause tant qu'elle est ouverte. */
	void ToggleMap(AArcHero* H);
	/** Aussi par ce qui ferme une fiche (Échap, B). Faux si elle n'était pas ouverte. */
	bool CloseMap(AArcHero* H);

	/** Nouvel étage : fondu au noir et carte à redécouvrir. */
	void OnFloorChanged(int32 NewFloor);

	// fiche du personnage : ArcHUDFiche.cpp
	/** Croix droite (1) ou gauche (-1) : ouvre, tourne la page, ferme. Le jeu est en pause tant qu'une fiche est ouverte. */
	void TurnSheet(AArcHero* H, int32 Step);
	void CloseSheet(AArcHero* H) { SetSheetPage(H, INDEX_NONE); }
	bool IsSheetOpen(const AArcHero* H) const;
	static TArray<FArcSheetLine> SheetLines(const AArcHero& H, bool bPad);

	// le tapis (ArcTable.h) et, par-dessus, le carnet (journal des quêtes, paroles) : ArcHUDSac.cpp
	/** Ouvre le tapis. Faux : pas de sac ici (à plusieurs, ou avant le choix du héros), le bouton garde son autre rôle. */
	bool ToggleBag(AArcHero* H);
	void OpenBook(AArcHero* H);
	/** Ferme le carnet. Faux s'il n'était pas ouvert. */
	bool CloseBag();
	bool IsBagOpen() const { return Satchel.bOpen; }
	void MoveBag(int32 Tabs, int32 Rows);
	/** Le bouton de la page : suivre cette quête. */
	void UseBag();
	void ClickBag();

	/** Écran de choix (héros ou capacité). */
	bool IsMenuOpen() const { return bMenuOpen; }
	/** Faux juste après l'ouverture : un clic de combat ne choisit pas une carte par accident. */
	bool MenuReady() const;
	/** Couch coop : les cartes affichées sont celles de ce héros (chacun son tour sur l'image commune). */
	bool MenuIsFor(const AArcHero* H) const { return !bMenuOpen || MenuOwner.Get() == H; }
	int32 HoveredCard() const { return HoverCard; }
	int32 NumCards() const { return MenuCards.Num(); }
	/** L'arbre, à la manette : la case d'à côté. ArcHUDArbre.cpp. */
	void MoveTree(int32 Dx, int32 Dy);
	/** Choix du héros : celui qui joue déjà cette carte, nul si elle est libre. Relu à chaque image. */
	const AArcHero* CardTakenBy(int32 Index) const;
	/** Essais automatiques : fait comme si la souris était sur cette carte. */
	int32 ForcedCard = INDEX_NONE;

private:
	struct FFloat { FVector Loc; FString Text; FLinearColor Color; bool bBig; float Age; TWeakObjectPtr<AActor> Victim; float Sum = 0.f; double Since = 0.0; float Down = 0.f; };
	/** Joueurs dans la partie : plus ils sont nombreux, moins chaque information prend de place. */
	int32 NumPlayers() const;
	/** Place comptée pour les chiffres : le plus petit cède la sienne. Faux si celui-ci est trop petit pour entrer. */
	bool MakeRoom(float Value);
	struct FLine { FString Text; FLinearColor Color; float Age; };

	void Txt(const FString& S, float X, float Y, const FLinearColor& C, float Size, float Scale = 1.f, bool bCenter = false);
	void Bar(float X, float Y, float W, float H, float Pct, const FLinearColor& C, const FLinearColor& Back = FLinearColor(0, 0, 0, 0.55f));
	/** Place à l'écran d'un point du monde. Faux s'il est hors de cette vue : écran coupé, il s'afficherait chez le voisin. */
	bool ToView(const FVector& World, FVector& Out, float HalfWidth = 0.f);
	bool bSplitView = false;  // écran coupé : cette vue n'est qu'une partie de l'image
	bool bNarrowView = false; // et elle est en colonne, trop étroite pour tout centrer à côté du compteur d'ennemis
	void DrawWorldBars(AArcHero* Me);
	/** Manette : cercle sous l'ennemi que le héros vise tout seul, ou point visé avec le stick droit. */
	void DrawAim(AArcHero* H, const FLinearColor& C);
	void DrawHero(AArcHero* Me, float Dt);
	void DrawSlots(AArcHero* Me, float Dt);
	/** Bouclier du guerrier : losange à gauche des sorts, avec sa touche. Rien pour les autres classes. */
	void DrawGuard(const AArcHero* H, float Cx, float Cy, float R, bool bPad, float KeyDy, float KeyScale);
	void DrawMenus(AArcHero* Me);
	// l'arbre de compétences : ArcHUDArbre.cpp
	struct FArcTileLook { bool bHave = false; bool bNext = false; bool bShut = false; float Over = 0.f; };
	void DrawTree(AArcHero* Me);
	void DrawTreeTile(int32 V, int32 Tile, const FArcTileLook& Look, FName IconName);
	/** Le petit film d'une capacité, ou son icône en grand s'il n'est pas importé. */
	void DrawFilm(FName Id, FName Fallback, float X, float Y, float W, float H, const FLinearColor& C);
	/** Le grand pouvoir, à droite des sorts : sa charge et sa touche. */
	void DrawPower(const AArcHero* Me, float Cx, float Cy, bool bPad);
	bool bMenuTree = false;
	float TreeLeft = 0.f;
	float TreeTop = 0.f;
	int32 TreeSeen = 0; // la dernière case visée
	int32 TreeBack = 0; // où était la manette avant l'échange
	FName TreeSwap;
	FName FilmOf;
	double FilmSince = 0.0;
	bool bFilmAsked = false;

	UPROPERTY()
	TObjectPtr<UTexture2D> Film;

	/** Classement de fin de partie, centré sur Cx à partir de Y : ArcHUDScores.cpp. */
	void DrawScores(float Cx, float Y, float MaxW);
	/** Place que prendra DrawScores, pour poser des boutons dessous. */
	float ScoresHeight(float MaxW) const;
	/** Groupe tombé, ou tour vaincue (quelques secondes). */
	bool ShouldShowScores() const;
	// couch coop : ArcHUDCouch.cpp
	void DrawHiddenHero(AArcHero* H);
	void DrawCouchPanel(AArcHero* H, float Cx);
	void DrawCouchLobby(const class UArcCouch& Couch);
	// magasin entre les étages, pièces et reliques : ArcHUDShop.cpp
	struct FPurse { float Shown = -1.f; float Pop = 0.f; float CardX = -1.f; float CardTo = -1.f; float CardFade = 1.f; }; // CardX < 0 : pas de fiche
	TMap<TWeakObjectPtr<AArcHero>, FPurse> Purses;
	/** Bourse et reliques de chaque héros de cette vue ; près du magasin, les prix et la fiche de ce qu'il regarde. */
	void DrawShop(const TArray<AArcHero*>& Heroes, bool bCouch, bool bChoosing, float Dt);
	/** Butin au sol : ce que c'est et ce que ça change, seulement pour l'objet le plus proche de chaque héros. ArcHUDButin.cpp. */
	void DrawLoot(const TArray<AArcHero*>& Heroes, bool bCouch);
	/** « Parler » à côté d'un habitant, et sa bulle quand il parle. ArcHUDParole.cpp. */
	void DrawTalk(const AArcHero* H);
	void DrawMurmurs(const AArcHero* H);
	struct FBag
	{
		bool bOpen = false;
		int32 Tab = 0, Row = 0, First = 0;
		float Slide = 0.f;
		TArray<FString> Heard;                          // ceux qui ont déjà raconté quelque chose
		int32 OverTab = INDEX_NONE, OverRow = INDEX_NONE; // sous la souris
		bool bOverUse = false, bOverOut = false;
	};
	FBag Satchel;
	TArray<FString> BagRows(TArray<FName>& OutIds) const;
	/** Le carnet, par-dessus le tapis. */
	void DrawBag(bool bPad);
	/** Rend ce que fait le bouton. */
	FString DrawBagQuest(FName Id, float X, float Y, float W, float Bottom);
	void DrawBagWords(FName Id, float X, float Y, float W, float Bottom);
	/** Signes au-dessus des gens, flèche, quête suivie. */
	void DrawQuestGuide(const AArcHero* H);
	bool bTalkBelow = false; // la bulle est sous les pieds de celui qui parle
	/** Le sac de pâte, en bas à gauche, et « Construire » au-dessus d'un tas. ArcHUDPateSac.cpp. */
	void DrawClay(const AArcHero* H);
	/** La table de fabrication, et la touche au-dessus d'un établi. ArcHUDTable.cpp. */
	void DrawTable(class UArcTable& Table);
	void DrawBench(const AArcHero* H);
	/** Le téléphone du sage. ArcHUDTelephone.cpp. */
	void DrawTelephone(class UArcTelephone& Phone);
	void DrawMold(const AArcHero* H);
	void DrawBuild(const AArcHero* H);
	/** Dynamite à renvoyer : la touche, et où elle ira. Coups reçus par le coffre-fort. ArcHUDDynamite.cpp. */
	void DrawDynamites(const TArray<AArcHero*>& Heroes);
	/** Bagarre du saloon : ce que ferait la touche (ramasser, lancer, tirer) et le chemin. ArcHUDBagarre.cpp. */
	void DrawBricoles(const TArray<AArcHero*>& Heroes);
	TMap<TWeakObjectPtr<const AArcHero>, double> HeldSince; // l'étiquette « Lancer » ne reste que le temps de l'apprendre
	struct FLootTag { TWeakObjectPtr<const AActor> Item; int32 Side = -1; FVector2D Shift = FVector2D::ZeroVector; float Fade = 1.f; }; // Shift : écart avec la place « au-dessus »
	TMap<TWeakObjectPtr<const AArcHero>, FLootTag> LootTags;
	void DrawPurse(AArcHero* H, float Cx, bool bCouch, float Dt);
	void DrawRelicCard(AArcHero* H, float Cx, float Y, const struct FArcRelicDef& D, float Fade);
	/** Fait glisser la fiche de ce joueur à côté des héros qu'elle cacherait ; à défaut, son fond devient transparent. */
	void MoveRelicCard(const AArcHero* H, float Home, float Y, float Dt);
	struct FSheet { int32 Page = INDEX_NONE; float Slide = 0.f; float Tall = 0.f; }; // Tall : hauteur mesurée à l'image d'avant
	TMap<TWeakObjectPtr<AArcHero>, FSheet> Sheets;
	void SetSheetPage(AArcHero* H, int32 Page);
	bool AnySheetOpen() const;
	void DrawSheets(const TArray<AArcHero*>& Heroes, bool bCouch, bool bChoosing);
	void DrawBigSheet(AArcHero* H, FSheet& S);
	void DrawSmallSheet(AArcHero* H, FSheet& S, float Cx, float SeatW);
	/** Une capacité, ses effets et ses améliorations. Rend la hauteur où elle finit. bBrief : les améliorations sans leur texte. */
	float DrawSheetLine(const FArcSheetLine& L, float X, float Y, float W, bool bBrief);
	float DrawSheetStats(const AArcHero& H, float X, float Y, float W);
	// menu principal : ArcHUDMenu.cpp
	void DrawMenu(class UArcMenu& Menu);
	void DrawMenuScene(int32 Awake, float Dt);
	/** Menu debug, en trois colonnes. Rend l'entrée sous la souris. */
	int32 DrawDebugPage(const class UArcMenu& Menu, float Mx, float My);
	/** Régler les boss en pleine partie : ArcHUDReglages.cpp. */
	void DrawBossPage(class UArcMenu& Menu, float Mx, float My, bool bMoved);
	/** Pause et défaite : le jeu assombri et le titre. Rend la hauteur où commencent les boutons. */
	float DrawMenuOverlay(const class UArcMenu& Menu);
	void DrawMenuSeats(const class UArcCouch& Couch);
	void DrawFps();
	/** Options, Interface : les vrais éléments, à déplacer et à redimensionner. ArcHUDInterface.cpp. */
	void DrawInterfacePage(class UArcMenu& Menu, float Dt);
	void DrawInterfacePieces(float Dt);
	void DrawInterfacePanel(const class UArcMenu& Menu, float Mx, float My, int32& Over);
	ArcBossBar::ETheme SampleTheme() const;
	ArcBossBar::FBar BossSample; // une barre pour régler sa place, même sans boss
	void MenuPlaque(float X, float Y, float W, float H, bool bOn);
	class AArcPlayerController* MenuController() const;
	int32 DrawCards(const TArray<FArcCard>& Cards, const TArray<FName>& Badges, float Top);
	/** Au-delà de quatre héros : une rangée de portraits, et la fiche de celui qu'on vise dessous. */
	int32 DrawHeroGrid(const TArray<FArcCard>& Cards);
	void DrawCard(const FArcCard& C, float X, float Y, bool bHover, const FString& KeyName, FName Badge);
	void DrawEffect(const FArcEffectInfo& E, float X, float Y);
	// petites cartes de capacité : ArcHUDChoix.cpp
	int32 DrawOffers(const FLinearColor& Tint, float CenterY, float& OutBottom);
	void DrawTallCard(const FArcCard& C, float X, float Y, float H, FName Badge, bool bPad);
	void DrawTypeTab(EArcCardType Type, float X, float Y, float W);
	void DrawAbout(const FArcCard& C, float X, float Y, float W, bool bPad);
	void DrawSmallEffect(const FArcEffectInfo& E, float X, float Y, float W);
	/** Portrait cerclé à la couleur du joueur. */
	void DrawFace(const AArcHero* H, float Cx, float Cy, float Size, const FLinearColor& Ring);
	void DrawChooser(AArcHero* Me, float Top, bool bGroup, const FLinearColor& Tint, const FString& Sub);
	/** Gobelins restants, en haut à droite : ArcHUDCompteur.cpp. */
	void DrawEnemyCount(const class AArcGameState& G, float Right, float Top);
	/** Le compteur, à sa place. bSample : pour la régler, même sans ennemi. */
	void DrawCount(bool bSample);

	// outils : positions en pixels d'écran
	UTexture2D* Tex(FName Name);
	void Tile(UTexture2D* T, float X, float Y, float W, float H, const FLinearColor& C, const FBox2D& Uv = FBox2D(FVector2D(0, 0), FVector2D(1, 1)));
	void Piece(const TCHAR* Name, float X, float Y, float W, float H, const FLinearColor& C = FLinearColor::White, float V0 = 0.f, float V1 = 1.f);
	void Fill(float X, float Y, float W, float H, float Pct, const FLinearColor& C);
	FVector2D Say(const FString& S, float X, float CenterY, float Px, const FLinearColor& C, float Align = 0.f, bool bOutline = false, float MaxW = 0.f, bool bLight = false);
	/** Largeur d'un texte de Say, en gras ou dans la police du menu. */
	float TextWidth(const FString& S, float Px) const;
	float Paragraph(const FString& S, float CenterX, float Y, float W, float Px, const FLinearColor& C, int32 MaxLines, float Align);
	void Icon(FName Name, float Cx, float Cy, float Size, const FLinearColor& Fallback, float Alpha = 1.f);
	void Balls(float X, float Cy, float D, int32 Lit, int32 Total, const FLinearColor& C);
	void Key(const FString& S, float Cx, float Cy, float Scale = 1.f);
	/** Tout ce qui se dessine passe par là, puis par Tile et Say : l'élément en cours va à la place choisie par le joueur (At). */
	void DrawRect(const FLinearColor& C, float X, float Y, float W, float H);
	void DrawLine(float X0, float Y0, float X1, float Y1, const FLinearColor& C, float Thick = 0.f);
	/** L'écran de cette vue, pour ArcAthCore. */
	ArcAth::FScreen AthScreen() const;
	/** Où dessiner un élément réglable, en pixels : TGuardValue<ArcAth::FPlace> At(Shift, PlaceOf(...)). */
	ArcAth::FPlace PlaceOf(ArcAth::EPiece What, int32 Seat = 0) const;
	/** Le rectangle qu'il occupe à l'écran, en pixels. */
	FBox2D BoxOf(ArcAth::EPiece What, int32 Seat = 0) const;
	/** Centre d'un texte de cette demi-largeur, ramené dans l'écran, là où l'élément en cours est dessiné. */
	float KeepInside(float Cx, float Half) const;
	/** Hauteur où commence le fil d'événements. */
	float FeedTop(bool bCouch) const;
	ArcAth::FPlace Shift;
	void DrawTop(float Dt);
	// aide discrète et confort : ArcHUDConfort.cpp
	/** Taille d'un petit texte avec le réglage du joueur, en pixels de l'écran. */
	float Grown(float Px) const;
	/** Vie basse : le bord de l'image rougit. */
	void DrawLowLife(const AArcHero* Me);
	/** Les trois derniers ennemis, quand ils sont hors de l'image. */
	void DrawStragglers(const AArcHero* Me);
	/** Une chose à apprendre à la fois. */
	void DrawLesson(AArcHero* Me, float Dt);
	static FString ControlsLine(const class AArcPlayerController* PC);
	/** L'explication sous les options. */
	static FString OptionNote(const class UArcMenu& Menu);
	void PaintBossBar(ArcBossBar::FBar& Paint, bool& bMissing);
	/** Barre de vie à l'image du boss : ArcHUDBoss.cpp. Faux si elle n'a rien dessiné. */
	bool DrawBossBar(const class AArcGameState& G, float Dt);
	/** Son nom et ce qu'il fait, sous la barre. */
	void DrawBossName(const FString& Name, const class AArcCharacterBase* Boss, float Alpha);
	/** Ce que fait le boss, à côté de son nom. */
	static FString BossStateLine(const class AArcCharacterBase& Boss);
	void LoadBossImages(ArcBossBar::ETheme Theme);
	void DrawIntro(class AArcIntro* Intro);
	/** Cinématiques : ArcHUDCine.cpp. */
	void DrawCine(const class AArcCine& Cine);
	void DrawSceneLine(const struct FArcSceneText& T, float Age, float Bottom);
	void DrawNameCard(const struct FArcSceneText& T, float Age);
	/** Entre la tour et le désert : paupières, voile, phrases. Rien d'autre à l'écran. */
	void DrawEntremonde(const class AArcEntremonde& E);
	/** Retient ce que le groupe voit, et prépare l'image de la carte à l'avance. */
	void NoteMap();
	void DrawBigMap(AArcHero* Me);
	/** La page de la carte, dans ce rectangle (pour un écran de 1080 de haut). bBare : dans le carnet, sans couverture. */
	/** Rend la place de la touche Fermer. */
	FVector2D DrawChart(AArcHero* Me, float X, float Y, float W, float H, bool bBare, const FString& CloseKey);
	const ArcCarte::FSeen& MapSeen() const;
	/** L'image du terrain, refaite seulement si quelque chose a changé. */
	UTexture2D* MapPicture();

	TArray<FFloat> Floats;
	TArray<FLine> Feed;
	FString AnnTitle, AnnSub;
	FLinearColor AnnColor = FLinearColor::White;
	float AnnAge = 100.f;
	float U = 1.f; // échelle de l'écran
	double LastTime = 0.0;
	float HelpAge = 0.f;
	float FloorFade = 0.f;
	float PassageFade = 0.f; // image noire pendant qu'on passe une porte

	// la carte : ce que le groupe a vu de cet étage (la grande carte, elle, est dans AArcGameMode et dans la sauvegarde)
	ArcCarte::FSeen TowerSeen;
	int32 TowerFloor = -1;
	int32 TowerSeed = 0;
	struct FMapPaint { ArcCarte::FView View; std::vector<unsigned char> Points; std::atomic<bool> bReady{ false }; };
	TSharedPtr<FMapPaint> MapJob; // peinte sur un autre fil : cela prend un dixième de seconde
	TSharedPtr<FMapPaint> MapPaint;
	uint32 MapWanted = 0;  // ce que montre la dernière image demandée
	std::vector<unsigned char> MapSeenDrawn; // les cases qui étaient coloriées
	double MapVeilAt = 0.0, MapCheckAt = 0.0;

	UPROPERTY()
	TObjectPtr<UTexture2D> MapTexture;

	UPROPERTY()
	TMap<FName, TObjectPtr<UTexture2D>> Textures;
	TMap<uint32, UTexture2D*> PieceTextures; // les pièces de l'ATH par leur nom : Textures les garde en vie

	// boss
	ArcBossBar::FBar BossBar;
	FString BossBarName;
	int32 BossBarFloor = -1;

	// héros
	float ShownHealth = 1.f;
	float LastHealth = 1.f;
	float HurtFlash = 0.f;
	float HappyLeft = 0.f;
	int32 LastLevel = 0;
	FName PortraitsOf; // classe dont les visages sont déjà chargés
	float FeedY = 0.f;
	TArray<float> ReadyPop;
	TArray<bool> WasReady;

	// menu principal : héros éveillés à l'image, fondu en cours
	int32 MenuAwake = 0;
	float ShownFps = 0.f;
	int32 MenuAwakeOld = 0;
	float MenuBlend = 1.f;
	bool bMenuFont = false; // gros textes dans la police du menu (Content/Arc/Police/Menu.ttf)
	FVector2D MenuMouse = FVector2D(-1.0, -1.0);

	// écran de choix : heure réelle, le jeu est en pause
	bool bMenuOpen = false;
	bool bMenuClass = false;
	TWeakObjectPtr<AArcHero> MenuOwner;
	double MenuSince = 0.0;
	double LastChoosing = 0.0;
	double MenuLast = 0.0;
	float MenuDt = 0.f;
	int32 HoverCard = INDEX_NONE;
	int32 ShownHero = 0; // dernier héros visé : sa fiche reste quand la souris s'éloigne
	TArray<float> HoverLift;
	TArray<FName> MenuOffers;
	TArray<FArcCard> MenuCards;
	TArray<FName> MenuClasses; // choix du héros : la classe de chaque carte
	TArray<FName> MenuBadges;

	// compteur d'ennemis
	int32 WaveRound = -1;
	int32 WaveMost = 0;
	int32 WaveLeft = 0;
	bool bCountSample = false;
	double WavePop = 0.0;
};
