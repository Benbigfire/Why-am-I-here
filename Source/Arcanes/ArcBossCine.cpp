#include "ArcBossCine.h"
#include "ArcArena.h"
#include "ArcBossCineCore.h"
#include "ArcBosses.h"
#include "ArcCine.h"
#include "ArcGameState.h"
#include "ArcMonster.h"
#include "ArcMonsterAnim.h"
#include "ArcRules.h"
#include "Arcanes.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TimerManager.h"

namespace
{
	const FLinearColor BossCineColors[] = {
		FLinearColor(0.75f, 0.35f, 0.95f), FLinearColor(0.85f, 0.55f, 0.25f), FLinearColor(1.f, 0.42f, 0.16f), FLinearColor(1.f, 0.72f, 0.3f), FLinearColor(1.f, 0.4f, 0.12f) };

	FString BossText(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }

	/** Relu à chaque boss : on peut corriger une phrase sans refermer le jeu. */
	ArcCine::FBossBook ReadBossBook(const UObject* Context)
	{
		TArray<uint8> Raw;
		const bool bRead = FFileHelper::LoadFileToArray(Raw, *(FPaths::ProjectContentDir() / TEXT("Arc/Textes/boss.txt")));
		ArcCine::FBossBook Book;
		if (bRead) Book = ArcCine::ReadBosses(std::string(reinterpret_cast<const char*>(Raw.GetData()), size_t(Raw.Num())));
		else Book.Notes.push_back("le fichier est introuvable");
		for (size_t i = 0; i < Book.Notes.size(); ++i)
		{
			const FString Note = TEXT("boss.txt, ") + BossText(Book.Notes[i]);
			UE_LOG(LogArcanes, Warning, TEXT("%s"), *Note);
#if !UE_BUILD_SHIPPING
			if (AArcGameState* G = ArcRules::GS(Context); G && i < 3) G->MulticastFeed(Note, FLinearColor(1.f, 0.6f, 0.35f));
#endif
		}
		return Book;
	}
}

void ArcBossCine::Show(AArcMonster& Boss, int32 Kind)
{
	UWorld* W = Boss.GetWorld();
	if (!W || !Boss.HasAuthority() || Kind < 0 || Kind >= int32(UE_ARRAY_COUNT(Roles))) return;
	const FRole& Role = Roles[Kind];
	AArcBossOctopus* Octopus = Cast<AArcBossOctopus>(&Boss);
	const bool bPerched = Kind == 3; // le peintre reste tourné vers la salle, sur son balcon

	// où il est, et de quel côté le filmer
	ArcCine::FStar S;
	const FVector At = Boss.GetActorLocation();
	const float Feet = Octopus ? ArcMap::FMap::RoomZ(ArcMap::BossRoom) + ArcMap::WaterZ : float(At.Z) - AArcMonster::Def(Boss.Kind).HalfHeight;
	S.Feet = { float(At.X), float(At.Y), Feet };
	S.Yaw = bPerched ? float(Boss.GetActorRotation().Yaw) : 180.f; // l'entrée est de ce côté
	S.Tall = Role.Tall;
	S.Far = Role.Far;
	if (Kind == 4) S.Most = 1e5f; // en plein ciel, rien ne gêne
	Place(AArcArena::Plan(), S, !bPerched);
	if (!bPerched) Boss.SetActorRotation(FRotator(0.f, S.Yaw, 0.f));

	FArcScene Scene;
	Scene.Id = FName(*(TEXT("boss_") + FString(UTF8_TO_TCHAR(Role.Id))));
	for (const ArcCine::FShot& P : ArcCine::Present(S))
	{
		FArcShot& Shot = Scene.Shots.AddDefaulted_GetRef();
		Shot.Time = P.Time;
		Shot.From = FVector(P.From.X, P.From.Y, P.From.Z);
		Shot.To = FVector(P.To.X, P.To.Y, P.To.Z);
		Shot.LookFrom = FVector(P.LookFrom.X, P.LookFrom.Y, P.LookFrom.Z);
		Shot.LookTo = FVector(P.LookTo.X, P.LookTo.Y, P.LookTo.Z);
		Shot.FovFrom = P.FovFrom;
		Shot.FovTo = P.FovTo;
		Shot.Glide = P.Glide;
		Shot.Slow = P.Slow;
		Shot.Shake = P.Shake;
	}

	const ArcCine::FBossBook Book = ReadBossBook(&Boss);
	const ArcCine::FBossCard* Card = Book.Find(Role.Id);
	const FString Name = Card && !Card->Name.empty() ? BossText(Card->Name) : Boss.GetDisplayName();
	if (Card && !Card->Line.empty())
	{
		FArcSceneText& Line = Scene.Texts.AddDefaulted_GetRef();
		Line.At = ArcCine::Reveal + 0.1f;
		Line.Time = ArcCine::Speak - 0.15f;
		Line.Big = BossText(Card->Line);
		Line.Small = Name;
		Line.Color = BossCineColors[Kind];
	}
	FArcSceneText& Plate = Scene.Texts.AddDefaulted_GetRef();
	Plate.At = ArcCine::Reveal + ArcCine::Speak;
	Plate.Time = ArcCine::Card;
	Plate.Big = Name;
	if (Card) Plate.Small = BossText(Card->Nick);
	Plate.Color = BossCineColors[Kind];
	Plate.bCard = true;

	if (Octopus) Octopus->ShowOff(true); // elle sort de l'eau pour se montrer, puis replonge
	const TWeakObjectPtr<AArcMonster> Weak(&Boss);
	const TSharedRef<TArray<FTimerHandle>> Waiting = MakeShared<TArray<FTimerHandle>>();
	const TWeakObjectPtr<UWorld> World(W);
	const AArcCine* Playing = AArcCine::Play(W, Scene, [Weak, World, Waiting](bool)
	{
		if (World.IsValid()) for (FTimerHandle& H : *Waiting) World->GetTimerManager().ClearTimer(H);
		if (AArcBossOctopus* O = Cast<AArcBossOctopus>(Weak.Get())) O->ShowOff(false);
	});
	if (!Playing) return;

	// jusqu'au ralenti, le temps du jeu et celui de la scène vont à la même vitesse
	auto Later = [&](float Wait, TFunction<void(AArcMonster&)> Do)
	{
		W->GetTimerManager().SetTimer(Waiting->AddDefaulted_GetRef(), FTimerDelegate::CreateLambda([Weak, Do = MoveTemp(Do)]() { if (AArcMonster* M = Weak.Get()) Do(*M); }), Wait, false);
	};
	// sa voix, quand elle est enregistrée : mot_matriarche, mot_micacael, mot_forge, mot_peintre, mot_vorgath
	const FName Voice(*(TEXT("mot_") + FString(UTF8_TO_TCHAR(Role.Id))));
	Later(ArcCine::Reveal + 0.1f, [Voice](AArcMonster& M) { if (AArcGameState* G = ArcRules::GS(&M)) G->MulticastCue(Voice, M.GetActorLocation()); });
	const EArcMonsterAct Act = static_cast<EArcMonsterAct>(Role.Act);
	Later(ArcCine::Reveal + ArcCine::Speak - Role.Lead, [Act, Windup = Role.Windup](AArcMonster& M)
	{
		if (UArcMonsterAnim* Anim = M.FindComponentByClass<UArcMonsterAnim>()) Anim->ServerPlay(Act, Windup);
	});
}
