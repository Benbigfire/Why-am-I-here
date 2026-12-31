#include "ArcQuetes.h"
#include "Arcanes.h"
#include "ArcArena.h"
#include "ArcFx.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMapCore.h"
#include "ArcModel.h"
#include "ArcOuestCore.h"
#include "ArcParole.h"
#include "ArcPlayerController.h"
#include "ArcRelics.h"
#include "ArcSave.h"
#include "ArcSound.h"
#include "ArcTypes.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	const FLinearColor QuestGold(1.f, 0.82f, 0.4f);
	const TCHAR* const QuestStandIn = TEXT("western_bagages");
	const TCHAR* const QuestCross = TEXT("quete_croix");
	constexpr float QuestDig = 1.1f; // le temps de creuser (s)

	FString QuestText(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
	std::string QuestStd(const FString& S) { return std::string(TCHAR_TO_UTF8(*S)); }
	/** Les noms de code sont en minuscules, mais un FName garde la première casse vue. */
	std::string QuestId(FName N) { return ArcParole::Lower(QuestStd(N.ToString())); }
	FString QuestFile() { return FPaths::ProjectContentDir() / TEXT("Arc/Textes/quetes.txt"); }

	/** Ce que la partie sait par ailleurs. */
	struct FQuestWorld final : ArcQuete::FWorld
	{
		AArcGameMode& GM;
		const TSet<FName>& Signals;
		FQuestWorld(AArcGameMode& InMode, const TSet<FName>& InSignals) : GM(InMode), Signals(InSignals) {}
		virtual bool HasHeard(const std::string& Talk) const override { return GM.HasHeard(FName(*QuestText(Talk))); }
		virtual bool IsCleared(const std::string& Camp) const override { return GM.IsCampCleared(QuestText(Camp)); }
		virtual void Reopen(const std::string& Camp) override { GM.ReopenCamp(QuestText(Camp)); }
		virtual bool Already(const ArcQuete::FWay& W) const override
		{
			if (W.Do == ArcQuete::EWay::Signal) return Signals.Contains(FName(*QuestText(W.What)));
			if (W.Do != ArcQuete::EWay::Fabriquer) return false;
			const FArcCraft& Table = UArcQuetes::Craft();
			if (Table.Has) return Table.Has(&GM, FName(*QuestText(W.What)));
			return Signals.Contains(FName(*(TEXT("fait.") + QuestText(W.What))));
		}
	};
}

// ------------------------------------------------------------------------------------------------
// L'objet à retrouver
// ------------------------------------------------------------------------------------------------

AArcQueteObjet::AArcQueteObjet()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	Turning = CreateDefaultSubobject<USceneComponent>(TEXT("Tourne"));
	Turning->SetupAttachment(RootComponent);
}

AArcQueteObjet* AArcQueteObjet::Spawn(UWorld* W, const ArcQuete::FThing& What, const FVector& Ground, bool bBuried)
{
	if (!W) return nullptr;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArcQueteObjet* A = W->SpawnActor<AArcQueteObjet>(StaticClass(), FTransform(Ground), P);
	if (!A) return nullptr;
	A->Base = UArcModel::Build(A, A->RootComponent, TEXT("butin_socle"));
	A->Body = UArcModel::Build(A, A->Turning, UTF8_TO_TCHAR(What.Model), What.Scale);
	if (!A->Body)
	{
		UE_LOG(LogArcanes, Display, TEXT("Quetes : modele %s pas importe, des bagages prennent sa place"), UTF8_TO_TCHAR(What.Model));
		A->Body = UArcModel::Build(A, A->Turning, QuestStandIn, 0.6f);
	}
	if (bBuried)
	{
		A->Cross = UArcModel::Build(A, A->RootComponent, QuestCross);
		if (!A->Cross) UE_LOG(LogArcanes, Display, TEXT("Quetes : modele %s pas importe, le X ne se voit pas"), QuestCross);
		A->Dig = QuestDig;
		A->Surface(false);
	}
	return A;
}

void AArcQueteObjet::Surface(bool bOut)
{
	Turning->SetVisibility(bOut, true);
	if (Base) Base->SetVisibility(bOut, true);
	if (Cross) Cross->SetVisibility(!bOut, true);
}

AArcQueteObjet* AArcQueteObjet::Near(const AArcHero& H)
{
	const UWorld* W = H.GetWorld();
	const AArcGameState* G = W ? W->GetGameState<AArcGameState>() : nullptr;
	if (!G || H.IsDead() || !AArcArena::IsOuest() || G->Phase == EArcPhase::Fight || AArcArena::CellarAt(H.GetActorLocation()) >= 0) return nullptr;
	for (TActorIterator<AArcQueteObjet> It(W); It; ++It)
	{
		if (It->Dig >= 0.f && !It->bDigging && FVector::Dist2D(It->GetActorLocation(), H.GetActorLocation()) < ArcQuete::DigAt) return *It;
	}
	return nullptr;
}

bool AArcQueteObjet::Press(AArcHero& H)
{
	AArcQueteObjet* X = Near(H);
	if (!X) return false;
	X->bDigging = true;
	X->NextThump = 0.f;
	H.ClientResetMove();
	return true;
}

void AArcQueteObjet::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Dig >= 0.f)
	{
		if (!bDigging) return;
		Dig -= DeltaSeconds;
		if ((NextThump -= DeltaSeconds) <= 0.f)
		{
			NextThump = 0.34f;
			AArcFx::Burst(GetWorld(), GetActorLocation() + FVector(0.f, 0.f, 15.f), 70.f, FLinearColor(0.85f, 0.78f, 0.62f), 0.4f);
			ArcSound::Play(this, EArcSfx::Thump, GetActorLocation(), 0.4f, 1.2f);
		}
		if (Dig >= 0.f) return;
		Surface(true);
		ArcSound::Play(this, EArcSfx::ChestOpen, GetActorLocation(), 0.6f);
	}
	Age += DeltaSeconds;
	Turning->SetRelativeLocation(FVector(0.f, 0.f, 28.f + 8.f * FMath::Sin(Age * 2.2f)));
	Turning->SetRelativeRotation(FRotator(0.f, Age * 50.f, 0.f));
}

// ------------------------------------------------------------------------------------------------
// Les quêtes
// ------------------------------------------------------------------------------------------------

UArcQuetes* UArcQuetes::Get(const UObject* Context)
{
	const UWorld* W = Context ? Context->GetWorld() : nullptr;
	return W ? W->GetSubsystem<UArcQuetes>() : nullptr;
}

FArcCraft& UArcQuetes::Craft()
{
	static FArcCraft Table;
	return Table;
}

TStatId UArcQuetes::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UArcQuetes, STATGROUP_Tickables);
}

AArcGameMode* UArcQuetes::Mode() const
{
	const UWorld* W = GetWorld();
	AArcGameMode* GM = W ? W->GetAuthGameMode<AArcGameMode>() : nullptr;
	return GM && GM->IsSolo() ? GM : nullptr;
}

void UArcQuetes::Load()
{
	if (bForTests) return;
	const FString File = QuestFile();
	const FDateTime Now = IFileManager::Get().GetTimeStamp(*File);
	if (bLoaded && Now == Stamp && (bChecked || !AArcArena::IsOuest())) return;
	TArray<uint8> Raw;
	const bool bRead = FFileHelper::LoadFileToArray(Raw, *File);
	if (!bRead && bLoaded) return; // en train d'être enregistré : on réessaiera
	Stamp = Now;
	SetBook(std::string(reinterpret_cast<const char*>(Raw.GetData()), size_t(Raw.Num())));
}

void UArcQuetes::SetTextForTests(const FString& Text)
{
	bForTests = true;
	SetBook(QuestStd(Text));
}

void UArcQuetes::SetBook(const std::string& Text)
{
	// ce qui était posé venait de l'ancien texte
	Leave();
	bLoaded = true;
	bChecked = AArcArena::IsOuest();
	Book = ArcQuete::Read(Text);
	if (UArcParole* Talk = UArcParole::Get(this); Talk && bChecked)
	{
		for (const std::string& N : ArcQuete::Verify(Book, AArcArena::Plan(), Talk->GetBook())) Book.Notes.push_back(N);
	}
	UE_LOG(LogArcanes, Display, TEXT("Quetes : %d quetes, %d remarques"), int32(Book.Quests.size()), int32(Book.Notes.size()));
	for (size_t i = 0; i < Book.Notes.size(); ++i)
	{
		const FString Note = QuestText(Book.Notes[i]);
		UE_LOG(LogArcanes, Warning, TEXT("quetes.txt, %s"), *Note);
#if !UE_BUILD_SHIPPING
		AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
		if (G && i < 3) G->MulticastFeed(TEXT("quetes.txt, ") + Note, FLinearColor(1.f, 0.6f, 0.35f));
#endif
	}
}

bool UArcQuetes::Locate(const std::string& Id, FVector& Out) const
{
	ArcMap::FPt P;
	if (Id.empty() || !AArcArena::IsOuest() || !ArcQuete::Locate(AArcArena::Plan(), Book, Id, P)) return false;
	Out = FVector(P.X, P.Y, AArcArena::Plan().FloorAt(P.X, P.Y));
	return true;
}

void UArcQuetes::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	NextLook -= DeltaTime;
	if (NextLook > 0.f) return;
	NextLook = 0.1f;
	AArcGameMode* GM = Mode();
	if (!GM || !AArcArena::IsOuest())
	{
		if (bPosed) Leave();
		return;
	}
	NextLoad -= 0.1f;
	if (NextLoad <= 0.f) { NextLoad = 1.f; Load(); }
	const AArcPlayerController* PC = Cast<AArcPlayerController>(GetWorld()->GetFirstPlayerController());
	const AArcHero* H = PC ? PC->GetHero() : nullptr;
	if (!H || H->IsDead() || H->NeedsClassChoice()) return;
	const FVector At = H->GetActorLocation(), Over = AArcArena::Surface(At); // d'une cave, ce qui est en ville reste posé, mais on n'y ramasse rien
	Pose(Over);
	PoseFoes(Over);
	Watch(At);
}

void UArcQuetes::Pose(const FVector& At)
{
	UWorld* W = GetWorld();
	if (!bPosed)
	{
		bPosed = true;
		TSet<FString> Names;
		for (const ArcQuete::FQuest& Q : Book.Quests)
		{
			for (const ArcQuete::FPerson& P : Q.Cast) if (const ArcQuete::FBankPerson* B = ArcQuete::Known(ArcQuete::Bank, P.Bank)) Names.Add(FString(UTF8_TO_TCHAR(B->Model)));
			for (const ArcQuete::FStep& S : Q.Steps) for (const ArcQuete::FWay& Y : S.Ways)
			{
				if (const ArcQuete::FThing* T = Y.Do == ArcQuete::EWay::Ramasser || Y.Do == ArcQuete::EWay::Creuser ? ArcQuete::Known(ArcQuete::Things, Y.What) : nullptr) Names.Add(FString(UTF8_TO_TCHAR(T->Model)));
				if (Y.Do == ArcQuete::EWay::Creuser) Names.Add(QuestCross);
				for (const std::vector<ArcQuete::FPack>& Wave : Y.Waves) for (const ArcQuete::FPack& P : Wave) Names.Add(FString(UTF8_TO_TCHAR(ArcQuete::Known(ArcQuete::Foes, P.Kind)->Model)));
			}
		}
		for (const FString& N : Names) Models.Add(UArcModel::Preload(*N));
	}

	// ----- Les gens des quêtes, toujours là ; ceux du téléphone, à partir du moment où l'on suit la piste -----
	TMap<FString, int32> Crowd; // plusieurs au même endroit : en rond
	for (const ArcQuete::FQuest& Q : Book.Quests) for (const ArcQuete::FPerson& P : Q.Cast)
	{
		FVector Mid;
		if (Q.ByPhone() && !Board.IsActive(Q) && !Board.IsDone(Q.Id)) continue;
		if (!Locate(P.Where, Mid)) continue;
		const int32 Rank = Crowd.FindOrAdd(QuestText(P.Where))++;
		const FString Key = QuestText(P.Id);
		const float D = float(FVector::Dist2D(Mid, At));
		const TWeakObjectPtr<AArcHabitant>* Have = People.Find(Key);
		if (Have && D > ArcOuest::DropAt)
		{
			if (Have->IsValid()) (*Have)->Destroy();
			People.Remove(Key);
		}
		else if (!Have && D < ArcOuest::LoadAt)
		{
			// à côté du lieu lui-même, où l'on trouve les objets ; il regarde la caméra
			FVector Spot = AArcArena::Safe(Mid + FRotator(0.f, Rank * 75.f, 0.f).Vector() * 190.f, 45.f);
			Spot.Z = AArcArena::FloorHeight(Spot);
			const ArcQuete::FBankPerson* B = ArcQuete::Known(ArcQuete::Bank, P.Bank);
			People.Add(Key, AArcHabitant::Spawn(W, FName(*Key), UTF8_TO_TCHAR(B ? B->Model : ArcQuete::Bank[0].Model), Spot, 180.f));
		}
	}

	// ----- Les objets, seulement pendant leur étape -----
	TSet<FString> Wanted;
	for (const ArcQuete::FQuest& Q : Book.Quests)
	{
		const ArcQuete::FStep* S = ArcQuete::FBoard::StepOf(Q, Board.Find(Q.Id));
		if (S) for (size_t w = 0; w < S->Ways.size(); ++w)
		{
			const ArcQuete::FWay& Y = S->Ways[w];
			FVector Mid;
			const bool bBuried = Y.Do == ArcQuete::EWay::Creuser;
			if ((Y.Do != ArcQuete::EWay::Ramasser && !bBuried) || !Locate(Y.Where, Mid) || FVector::Dist2D(Mid, At) > ArcOuest::LoadAt) continue;
			const FString Key = QuestText(Q.Id) + TEXT("|") + QuestText(Y.What) + TEXT("|") + QuestText(Y.Where);
			Wanted.Add(Key);
			if (Items.Contains(Key)) continue;
			const ArcQuete::FThing* T = ArcQuete::Known(ArcQuete::Things, Y.What);
			static constexpr ArcQuete::FThing Bags{ "bagages", "western_bagages", "Les bagages", 0.6f };
			FVector Spot = AArcArena::Safe(Mid, 60.f);
			Spot.Z = AArcArena::FloorHeight(Spot);
			Items.Add(Key, AArcQueteObjet::Spawn(W, T ? *T : Bags, Spot, bBuried));
		}
	}
	for (auto It = Items.CreateIterator(); It; ++It)
	{
		if (Wanted.Contains(It.Key())) continue;
		if (It.Value().IsValid()) It.Value()->Destroy();
		It.RemoveCurrent();
	}
}

void UArcQuetes::FillGang(FGang& G, const ArcQuete::FWay& W)
{
	G.ToCome.Reset();
	G.Foes.Reset();
	G.bLost = false;
	if (W.Waves.size() > size_t(G.Wave)) for (const ArcQuete::FPack& P : W.Waves[size_t(G.Wave)])
	{
		EArcMonsterKind Kind;
		if (AArcMonster::ParseKind(QuestText(P.Kind), Kind)) for (int32 i = 0; i < P.Num; ++i) G.ToCome.Add(Kind);
	}
	G.Size = G.ToCome.Num();
}

void UArcQuetes::DropGang(FGang& G)
{
	for (const TWeakObjectPtr<AArcMonster>& F : G.Foes) if (F.IsValid() && !F->IsDead()) F->Destroy();
	G.Foes.Reset();
}

void UArcQuetes::PoseFoes(const FVector& At)
{
	AArcGameMode* GM = Mode();
	if (!GM) return;
	const auto WayOf = [this](const FGang& G) -> const ArcQuete::FWay*
	{
		const ArcQuete::FQuest* Q = Book.Find(G.Quest);
		return Q && size_t(G.Step) < Q->Steps.size() && size_t(G.Way) < Q->Steps[size_t(G.Step)].Ways.size() ? &Q->Steps[size_t(G.Step)].Ways[size_t(G.Way)] : nullptr;
	};

	// ----- Ceux qui sont là -----
	for (int32 k = Gangs.Num() - 1; k >= 0; --k)
	{
		FGang& G = Gangs[k];
		const ArcQuete::FWay* Y = WayOf(G);
		bool bNear = FVector::Dist2D(G.Mid, At) <= ArcOuest::DropAt;
		for (int32 i = G.Foes.Num() - 1; i >= 0; --i)
		{
			const AArcMonster* F = G.Foes[i].Get();
			if (F && !F->IsDead()) { bNear |= FVector::Dist2D(F->GetActorLocation(), At) <= ArcOuest::DropAt; continue; }
			G.bLost |= F == nullptr;
			G.Foes.RemoveAt(i);
		}
		const ArcQuete::FQuest* Q = Book.Find(G.Quest);
		const ArcQuete::FState* S = Q ? Board.Find(G.Quest) : nullptr;
		// l'étape des vagues a été réussie autrement : elles s'arrêtent
		const bool bOver = !Y || (G.bWaves && (!S || S->Stage != G.Step + 1));
		if (bOver || !bNear)
		{
			DropGang(G);
			Gangs.RemoveAt(k);
			continue;
		}
		if (G.ToCome.Num() > 0)
		{
			// un à la fois : dix ennemis d'un coup feraient sauter l'image
			const float Turn = G.ToCome.Num() * 360.f / FMath::Max(1, G.Size);
			const EArcMonsterKind Kind = G.ToCome.Pop();
			const FVector Spot = G.Mid + FRotator(0.f, Turn, 0.f).Vector() * (G.bWaves ? 420.f : 210.f);
			if (AArcMonster* F = GM->SpawnQuestFoe(Kind, Spot, G.bWaves)) G.Foes.Add(F);
			else G.bLost = true;
			continue;
		}
		if (G.Foes.Num() > 0) continue;
		if (G.bLost) { Gangs.RemoveAt(k); continue; }
		if (G.bWaves && size_t(G.Wave + 1) < Y->Waves.size())
		{
			++G.Wave;
			FillGang(G, *Y);
			if (AArcGameState* State = GetWorld()->GetGameState<AArcGameState>()) State->MulticastFeed(FString::Printf(TEXT("Vague %d sur %d"), G.Wave + 1, int32(Y->Waves.size())), QuestGold);
			continue;
		}
		const int32 Step = G.Step, Way = G.Way;
		Gangs.RemoveAt(k);
		FQuestWorld World(*GM, Signals);
		const ArcQuete::FBoard::EChange What = Board.Beaten(*Q, size_t(Step), size_t(Way), World);
		Changed(*Q, What);
		if (What == ArcQuete::FBoard::EChange::None) GM->KeepWest(); // battus avant d'avoir la quête : à retenir aussi
		break; // Gangs a pu changer
	}

	// ----- Ceux qui arrivent -----
	for (const ArcQuete::FQuest& Q : Book.Quests)
	{
		const ArcQuete::FState* S = Board.Find(Q.Id);
		if (S && S->Stage == ArcQuete::Done) continue;
		if (Q.ByPhone() && !Board.IsActive(Q)) continue; // tant qu'on n'a pas vu la publication, il n'y a personne
		for (size_t s = 0; s < Q.Steps.size(); ++s) for (size_t w = 0; w < Q.Steps[s].Ways.size(); ++w)
		{
			const ArcQuete::FWay& Y = Q.Steps[s].Ways[w];
			const bool bWaves = Y.Do == ArcQuete::EWay::Vagues;
			if (!bWaves && Y.Do != ArcQuete::EWay::Groupe) continue;
			const int32 Stage = S ? S->Stage : 0;
			// des vagues : pendant leur étape. Un groupe : depuis toujours, jusqu'à ce qu'on le batte
			if (bWaves ? Stage != int32(s) + 1 : Stage > int32(s) + 1 || (S && S->Dead.count(ArcQuete::GroupKey(s, w)) > 0)) continue;
			FVector Mid;
			if (!Locate(Y.Where, Mid) || FVector::Dist2D(Mid, At) > (bWaves ? ArcQuete::AmbushAt : ArcOuest::LoadAt)) continue;
			if (Gangs.ContainsByPredicate([&](const FGang& G) { return G.Quest == Q.Id && G.Step == int32(s) && G.Way == int32(w); })) continue;
			FGang& G = Gangs.AddDefaulted_GetRef();
			G.Quest = Q.Id;
			G.Step = int32(s);
			G.Way = int32(w);
			G.bWaves = bWaves;
			G.Mid = Mid;
			FillGang(G, Y);
			if (AArcGameState* State = bWaves ? GetWorld()->GetGameState<AArcGameState>() : nullptr)
			{
				State->MulticastAnnounce(TEXT("Ils arrivent !"), Y.Waves.size() > 1 ? FString::Printf(TEXT("Vague 1 sur %d"), int32(Y.Waves.size())) : FString(), QuestGold);
			}
		}
	}
}

void UArcQuetes::Watch(const FVector& At)
{
	AArcGameMode* GM = Mode();
	if (!GM) return;
	FQuestWorld World(*GM, Signals);
	for (const ArcQuete::FQuest& Q : Book.Quests)
	{
		const ArcQuete::FStep* S = ArcQuete::FBoard::StepOf(Q, Board.Find(Q.Id));
		if (S) for (const ArcQuete::FWay& Y : S->Ways)
		{
			FVector Mid;
			bool bDone = false;
			if (Y.Do == ArcQuete::EWay::Aller) bDone = Locate(Y.Where, Mid) && FVector::Dist2D(Mid, At) < ArcQuete::ReachAt;
			else if (Y.Do == ArcQuete::EWay::Ramasser || Y.Do == ArcQuete::EWay::Creuser)
			{
				const TWeakObjectPtr<AArcQueteObjet>* Have = Items.Find(QuestText(Q.Id) + TEXT("|") + QuestText(Y.What) + TEXT("|") + QuestText(Y.Where));
				bDone = Have && Have->IsValid() && (Y.Do == ArcQuete::EWay::Ramasser || (*Have)->IsOut()) && FVector::Dist2D((*Have)->GetActorLocation(), At) < ArcQuete::PickAt;
				if (bDone) AArcFx::Ring(GetWorld(), (*Have)->GetActorLocation() + FVector(0, 0, 6), 160.f, QuestGold, 0.5f);
			}
			else bDone = World.Already(Y); // fabriqué, ou signalé
			if (!bDone) continue;
			Changed(Q, Board.Did(Q, Y.Do, Y.Do == ArcQuete::EWay::Aller ? Y.Where : Y.What, World));
			return; // l'étape n'est plus la même : la suite au prochain coup d'œil
		}
	}
}

void UArcQuetes::Did(ArcQuete::EWay Do, const std::string& What)
{
	AArcGameMode* GM = Mode();
	if (!GM) return;
	FQuestWorld World(*GM, Signals);
	for (const ArcQuete::FQuest& Q : Book.Quests) Changed(Q, Board.Did(Q, Do, What, World));
}

void UArcQuetes::Signal(FName What)
{
	bool bKnown = false;
	Signals.Add(What, &bKnown);
	if (AArcGameMode* GM = bKnown ? nullptr : Mode()) GM->KeepWest(); // Watch fait avancer les quêtes au prochain coup d'œil
}

void UArcQuetes::Made(FName Form)
{
	if (!Craft().Has) Signal(FName(*(TEXT("fait.") + Form.ToString())));
}

void UArcQuetes::CampCleared(const FString& Camp)
{
	Did(ArcQuete::EWay::Camp, QuestStd(Camp));
}

void UArcQuetes::Told(FName Quest, ArcQuete::EMoment Moment, FName Who)
{
	AArcGameMode* GM = Mode();
	const ArcQuete::FQuest* Q = Book.Find(QuestId(Quest));
	if (!GM || !Q) return;
	FQuestWorld World(*GM, Signals);
	const ArcQuete::FBoard::EChange What = Board.Told(*Q, Moment, QuestId(Who), World);
	Changed(*Q, What);
	if (Moment == ArcQuete::EMoment::TropTard) GM->KeepWest();
}

bool UArcQuetes::CanStart(FName Quest) const
{
	AArcGameMode* GM = Mode();
	const ArcQuete::FQuest* Q = Book.Find(QuestId(Quest));
	return GM && AArcArena::IsOuest() && Q && Q->ByPhone() && Board.IsReady(*Q, FQuestWorld(*GM, Signals));
}

void UArcQuetes::Start(FName Quest)
{
	if (CanStart(Quest)) Told(Quest, ArcQuete::EMoment::Proposer, NAME_None);
}

void UArcQuetes::Changed(const ArcQuete::FQuest& Q, ArcQuete::FBoard::EChange What)
{
	using EChange = ArcQuete::FBoard::EChange;
	if (What == EChange::None) return;
	AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
	const FName Id(*QuestText(Q.Id));
	if (What == EChange::Started) Followed = Id;
	if (What == EChange::Finished)
	{
		Reward(Q);
		if (Followed == Id)
		{
			// la flèche passe à une autre quête en cours, s'il y en a une
			Followed = NAME_None;
			for (const ArcQuete::FQuest& O : Book.Quests) if (Board.IsActive(O)) Followed = FName(*QuestText(O.Id));
		}
	}
	if (G)
	{
		if (What == EChange::Started) G->MulticastAnnounce(QuestText(Q.Title), TaskOf(Q), QuestGold);
		else if (What == EChange::Finished) G->MulticastAnnounce(TEXT("Quête terminée"), QuestText(Q.Title), QuestGold);
		else G->MulticastFeed(QuestText(Q.Title) + TEXT(" : ") + TaskOf(Q), QuestGold);
	}
	if (AArcGameMode* GM = Mode()) GM->KeepWest();
}

void UArcQuetes::Reward(const ArcQuete::FQuest& Q)
{
	UWorld* W = GetWorld();
	AArcGameState* G = W->GetGameState<AArcGameState>();
	const AArcPlayerController* PC = Cast<AArcPlayerController>(W->GetFirstPlayerController());
	AArcHero* H = PC ? PC->GetHero() : nullptr;

	// l'objet fabriqué pour quelqu'un est à lui maintenant
	const ArcQuete::FState* S = Board.Find(Q.Id);
	const std::vector<ArcQuete::FWay>& Last = Q.Steps.back().Ways;
	if (S && !Q.Back.empty() && S->Way > 0 && size_t(S->Way) <= Last.size() && Last[size_t(S->Way - 1)].Do == ArcQuete::EWay::Fabriquer)
	{
		const FName Form(*QuestText(Last[size_t(S->Way - 1)].What));
		if (Craft().Take) Craft().Take(this, Form);
		Signals.Remove(FName(*(TEXT("fait.") + Form.ToString())));
	}
	if (Q.Gold > 0)
	{
		UArcRelicBag::PayAll(W, Q.Gold);
		if (G) G->MulticastFeed(FString::Printf(TEXT("+%d pièces"), Q.Gold), QuestGold);
	}
	if (!H) return;
	for (int32 i = 0; i < Q.Spells; ++i)
	{
		const FString Spell = H->GiveBackSpell();
		if (Spell.IsEmpty()) break; // il les a déjà tous
		if (G) G->MulticastFeed(TEXT("Sort retrouvé : ") + Spell, QuestGold);
	}
	for (int32 i = 0; i < Q.Levels; ++i) H->ServerLevelUp();
}

void UArcQuetes::ForgetFoes()
{
	for (FGang& G : Gangs) DropGang(G);
	Gangs.Reset();
}

void UArcQuetes::Leave()
{
	ForgetFoes();
	for (const TPair<FString, TWeakObjectPtr<AArcHabitant>>& P : People) if (P.Value.IsValid()) P.Value->Destroy();
	People.Reset();
	for (const TPair<FString, TWeakObjectPtr<AArcQueteObjet>>& I : Items) if (I.Value.IsValid()) I.Value->Destroy();
	Items.Reset();
	Models.Reset();
	bPosed = false;
}

void UArcQuetes::StoreTo(FArcSavedRun& Run) const
{
	Run.Quests.Reset();
	for (const ArcQuete::FState& S : Board.States)
	{
		if (S.Stage == 0 && S.Dead.empty() && !S.bTold) continue; // rien à retenir
		FArcSavedQuest& Out = Run.Quests.AddDefaulted_GetRef();
		Out.Id = FName(*QuestText(S.Id));
		Out.Stage = S.Stage;
		Out.Way = S.Way;
		Out.bTold = S.bTold;
		for (const std::string& D : S.Dead) Out.Dead.Add(FName(*QuestText(D)));
	}
	Run.Followed = Followed;
	Run.Signals = Signals.Array();
}

void UArcQuetes::Restore(const FArcSavedRun* From)
{
	Leave();
	Board = ArcQuete::FBoard();
	Signals.Reset();
	Followed = NAME_None;
	if (!From) return;
	for (const FArcSavedQuest& Q : From->Quests)
	{
		if (Q.Id.IsNone()) continue;
		ArcQuete::FState& S = Board.Of(QuestId(Q.Id));
		S.Stage = FMath::Max(Q.Stage, ArcQuete::Done);
		S.Way = FMath::Max(Q.Way, 0);
		S.bTold = Q.bTold;
		for (const FName& D : Q.Dead) S.Dead.insert(QuestStd(D.ToString()));
	}
	Followed = From->Followed;
	Signals.Append(From->Signals);
}

// ------------------------------------------------------------------------------------------------
// Ce que les autres demandent
// ------------------------------------------------------------------------------------------------

ArcQuete::FCue UArcQuetes::CueFor(FName Who, bool bUrgent) const
{
	AArcGameMode* GM = Mode();
	if (!GM || !AArcArena::IsOuest()) return {};
	const FQuestWorld World(*GM, Signals);
	return Board.CueFor(Book, QuestId(Who), World, bUrgent);
}

bool UArcQuetes::HasWords(FName Who) const
{
	return CueFor(Who, true).Quest || CueFor(Who, false).Quest;
}

FString UArcQuetes::NameOf(FName Who) const
{
	const ArcQuete::FPerson* P = Book.Person(QuestId(Who));
	if (P) return QuestText(P->Name);
	UArcParole* Talk = UArcParole::Get(this);
	const ArcParole::FSpeaker* S = Talk ? Talk->GetBook().Find(QuestId(Who)) : nullptr;
	return S ? QuestText(S->Name) : FString();
}

UArcQuetes::EMark UArcQuetes::MarkOf(FName Who) const
{
	const ArcQuete::FCue Urgent = CueFor(Who, true);
	if (Urgent.Quest) return Urgent.Quest->bSecret ? EMark::None : EMark::Waits;
	const ArcQuete::FCue Cue = CueFor(Who, false);
	return Cue.Quest && !Cue.Quest->bSecret && Cue.Moment == ArcQuete::EMoment::Proposer ? EMark::Offers : EMark::None;
}

const ArcQuete::FQuest* UArcQuetes::GetFollowed() const
{
	const ArcQuete::FQuest* Q = Followed.IsNone() ? nullptr : Book.Find(QuestId(Followed));
	return Q && Board.IsActive(*Q) ? Q : nullptr;
}

void UArcQuetes::Follow(FName Quest)
{
	Followed = Followed == Quest ? FName(NAME_None) : Quest; // une deuxième fois : plus de flèche
	if (AArcGameMode* GM = Mode()) GM->KeepWest();
}

bool UArcQuetes::GetAim(FVector& Out) const
{
	const ArcQuete::FQuest* Q = GetFollowed();
	return Q && !Q->bSecret && Locate(ArcQuete::Aim(*Q, Board.Find(Q->Id)), Out);
}

TArray<FVector> UArcQuetes::GetCrosses() const
{
	TArray<FVector> Out;
	for (const ArcQuete::FQuest& Q : Book.Quests)
	{
		FVector At;
		if (Q.ByPhone() && Board.IsActive(Q) && Locate(ArcQuete::Aim(Q, Board.Find(Q.Id)), At)) Out.Add(At);
	}
	return Out;
}

FString UArcQuetes::TaskOf(const ArcQuete::FQuest& Q) const
{
	const ArcQuete::FState* S = Board.Find(Q.Id);
	if (const ArcQuete::FStep* E = ArcQuete::FBoard::StepOf(Q, S)) return QuestText(E->Text);
	if (!ArcQuete::FBoard::IsToReturn(Q, S)) return FString();
	const FString Name = NameOf(FName(*QuestText(Q.Back)));
	return TEXT("Retourner voir : ") + (Name.IsEmpty() ? QuestText(Q.Back) : Name);
}

TArray<FString> UArcQuetes::WaysOf(const ArcQuete::FQuest& Q) const
{
	TArray<FString> Out;
	UArcParole* Talk = UArcParole::Get(this);
	const ArcQuete::FStep* E = ArcQuete::FBoard::StepOf(Q, Board.Find(Q.Id));
	if (E && Talk) for (const ArcQuete::FWay& W : E->Ways)
	{
		const FString Line = QuestText(ArcQuete::Describe(W, Book, AArcArena::Plan(), Talk->GetBook()));
		if (!Line.IsEmpty()) Out.Add(Line);
	}
	if (E) for (const ArcQuete::FHint& H : E->Hints) if (!Signals.Contains(FName(*QuestText(H.Until)))) Out.Add(QuestText(H.Text));
	return Out;
}

FString UArcQuetes::RewardOf(const ArcQuete::FQuest& Q) const
{
	TArray<FString> Out;
	if (Q.Gold > 0) Out.Add(FString::Printf(TEXT("%d pièces"), Q.Gold));
	if (Q.Levels > 0) Out.Add(Q.Levels > 1 ? FString::Printf(TEXT("%d niveaux"), Q.Levels) : FString(TEXT("1 niveau")));
	if (Q.Spells > 0) Out.Add(Q.Spells > 1 ? FString::Printf(TEXT("%d sorts retrouvés"), Q.Spells) : FString(TEXT("1 sort retrouvé")));
	return FString::Join(Out, TEXT(", "));
}

int32 UArcQuetes::CountAwake(const FVector& At) const
{
	int32 Num = 0;
	for (const FGang& G : Gangs)
	{
		if (G.bWaves) Num += G.ToCome.Num(); // entre deux vagues, le combat continue
		for (const TWeakObjectPtr<AArcMonster>& F : G.Foes)
		{
			if (F.IsValid() && !F->IsDead() && F->Pack.T.Mood == ArcPack::EMood::Chasse && FVector::Dist2D(F->GetActorLocation(), At) < ArcOuest::Awake) ++Num;
		}
	}
	return Num;
}
