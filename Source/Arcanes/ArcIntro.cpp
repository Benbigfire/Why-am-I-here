#include "ArcIntro.h"
#include "ArcArena.h"
#include "ArcIntroCore.h"
#include "ArcRoomView.h"
#include "ArcGameState.h"
#include "ArcSound.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"

TWeakObjectPtr<AArcIntro> AArcIntro::Active;
bool AArcIntro::bSeenThisSession = false;

namespace ArcIntroText
{
	constexpr float Length = 29.f;
	struct FCaption { float Start, End; const TCHAR* Text; };
	static const FCaption Captions[] = {
		{ 1.2f, 5.2f,  TEXT("Le silence. Puis l'odeur de la pierre mouillée.") },
		{ 6.2f, 10.6f, TEXT("D'autres sont venus ici avant nous.") },
		{ 11.4f, 15.6f, TEXT("Aucun n'est reparti.") },
		{ 17.f, 21.6f, TEXT("Où sommes-nous ? Et pourquoi ?") },
	};

	float Smooth(float X)
	{
		X = FMath::Clamp(X, 0.f, 1.f);
		return X * X * (3.f - 2.f * X);
	}

	float Window(float T, float A, float B, float FadeLen)
	{
		if (T < A || T > B) return 0.f;
		return FMath::Clamp(FMath::Min((T - A) / FadeLen, (B - T) / FadeLen), 0.f, 1.f);
	}
}

AArcIntro::AArcIntro()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	bReplicates = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

AArcIntro* AArcIntro::Start(APlayerController* InPC, bool bForce)
{
	if (!InPC || !InPC->IsLocalController()) return nullptr;
	UWorld* W = InPC->GetWorld();
	if (!W || W->GetNetMode() == NM_DedicatedServer) return nullptr;
	if (!bForce && bSeenThisSession) return nullptr;
	if (AArcIntro* Old = Get(W)) Old->Finish();
	bSeenThisSession = true;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArcIntro* I = W->SpawnActor<AArcIntro>(AArcIntro::StaticClass(), FTransform::Identity, P);
	if (I)
	{
		I->PC = InPC;
		Active = I;
	}
	return I;
}

AArcIntro* AArcIntro::Get(const UWorld* W)
{
	AArcIntro* I = Active.Get();
	return (I && I->GetWorld() == W && !I->bFinished) ? I : nullptr;
}

bool AArcIntro::IsPlaying(const UWorld* W)
{
	return Get(W) != nullptr;
}

float AArcIntro::WakeAlpha(const UWorld* W)
{
	const AArcIntro* I = Get(W);
	if (!I) return 1.f;
	if (I->Ending >= 0.f) return 1.f;
	return ArcIntroText::Smooth((I->Time - 23.5f) / 2.2f);
}

void AArcIntro::BeginPlay()
{
	Super::BeginPlay();
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Cam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, P);
	if (Cam)
	{
		Cam->GetCameraComponent()->bConstrainAspectRatio = false;
		Cam->GetCameraComponent()->SetFieldOfView(50.f);
	}
	BuildShots();
	ArcSound::Play2D(this, EArcSfx::Drone, 0.6f);
}

void AArcIntro::BuildShots()
{
	AArcArena::LockRoom(-1); // la caméra se promène dans tout l'étage
	const ArcMap::FMap& M = AArcArena::Plan();
	// les tas sont au milieu du décor : le trajet autour de chacun est choisi pour que rien ne bouche l'image (Outils/VerifIntro)
	FVector P[3], From[3], To[3];
	for (int32 k = 0; k < 3; ++k)
	{
		const ArcMap::FPt& Pile = M.Piles[k];
		const ArcIntroCore::FPath Path = ArcIntroCore::Around(M, Pile, ArcIntroCore::Turns[k]);
		P[k] = FVector(Pile.X, Pile.Y, ArcMap::FMap::RoomZ(M.RoomAt(Pile.X, Pile.Y)));
		From[k] = FVector(Path.From.X, Path.From.Y, Path.From.Z);
		To[k] = FVector(Path.To.X, Path.To.Y, Path.To.Z);
	}

	// centre du groupe de héros (point de réveil)
	FVector Heroes = (AArcArena::HeroSpawn(0) + AArcArena::HeroSpawn(3)) * 0.5f;
	Heroes.Z = AArcArena::FloorHeight(Heroes);
	// caméra finale = même cadrage que la caméra de jeu
	const FArcRoomView Game = FArcRoomView::Frame(GetWorld(), { Heroes });
	const FVector High(-3000.f, 3000.f, 6900.f);

	Shots = {
		// 1. Au ras du sol, lent travelling le long d'un tas de crânes
		{ 0.f, 6.f, From[0], To[0], P[0] + FVector(0, 0, 25), P[0] + FVector(0, 0, 20), 40.f, 34.f },
		// 2. Un second charnier, la caméra tourne autour
		{ 6.f, 11.f, From[1], To[1], P[1] + FVector(0, 0, 15), P[1] + FVector(0, 0, 25), 45.f, 40.f },
		// 3. On s'élève au-dessus des derniers crânes, sans les quitter des yeux (plus haut, on verrait le vide par-dessus les murets)
		{ 11.f, 16.f, From[2], To[2], P[2] + FVector(0, 0, 20), P[2], 45.f, 55.f },
		// 4. Grand zoom arrière : toute l'arène, perdue dans le noir
		{ 16.f, 22.5f, To[2], High, P[2], FVector(0, 0, -150), 55.f, 62.f },
		// 5. La caméra redescend sur les héros étendus au sol, qui se réveillent
		{ 22.5f, ArcIntroText::Length, High, Game.Eye(), FVector(0, 0, -150), Game.Center, 62.f, 55.f },
	};
}

void AArcIntro::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bFinished) return;
	// D'abord quelques images de tout l'étage, sous le voile noir : la carte graphique prépare tout ici
	// au lieu de saccader au début du zoom arrière. Le film ne commence qu'après.
	constexpr int32 WarmFrames = 8;
	if (Warm < WarmFrames && Ending < 0.f && Shots.Num() > 3)
	{
		const FShot& Zoom = Shots[3];
		const FVector Pos = FMath::Lerp(Zoom.From, Zoom.To, Warm < WarmFrames / 2 ? 0.3f : 1.f);
		const FVector Look = FMath::Lerp(Zoom.LookFrom, Zoom.LookTo, Warm < WarmFrames / 2 ? 0.3f : 1.f);
		if (Cam)
		{
			Cam->SetActorLocationAndRotation(Pos, (Look - Pos).Rotation());
			Cam->GetCameraComponent()->SetFieldOfView(Zoom.FovTo);
			if (PC && PC->GetViewTarget() != Cam.Get()) PC->SetViewTarget(Cam.Get());
		}
		++Warm;
		return;
	}
	Time += DeltaSeconds;

	// partie déjà lancée (on rejoint des amis en pleine manche) : pas de cinématique
	if (Time < 0.2f)
	{
		const AArcGameState* G = GetWorld()->GetGameState<AArcGameState>();
		if (G && G->Round > 0) { Finish(); return; }
	}

	if (Ending >= 0.f)
	{
		Ending += DeltaSeconds;
		if (Ending > 0.6f) Finish();
		return;
	}
	if (Time >= ArcIntroText::Length)
	{
		Finish();
		return;
	}

	// plan courant
	const FShot* S = &Shots.Last();
	for (const FShot& Sh : Shots)
	{
		if (Time >= Sh.Start && Time < Sh.End) { S = &Sh; break; }
	}
	const float A = ArcIntroText::Smooth((Time - S->Start) / FMath::Max(0.01f, S->End - S->Start));
	const FVector Pos = FMath::Lerp(S->From, S->To, A);
	const FVector Look = FMath::Lerp(S->LookFrom, S->LookTo, A);
	if (Cam)
	{
		Cam->SetActorLocationAndRotation(Pos, (Look - Pos).Rotation());
		Cam->GetCameraComponent()->SetFieldOfView(FMath::Lerp(S->FovFrom, S->FovTo, A));
		// la possession du héros peut reprendre la vue : on la garde sur la caméra de la cinématique
		if (PC && PC->GetViewTarget() != Cam.Get()) PC->SetViewTarget(Cam.Get());
	}

	// un battement sourd au moment du titre
	static const float Beats[] = { 23.2f };
	for (float B : Beats)
	{
		if (Time - DeltaSeconds < B && Time >= B) ArcSound::Play2D(this, EArcSfx::Gong, 0.8f);
	}
}

void AArcIntro::Skip()
{
	if (Ending < 0.f && !bFinished) Ending = 0.f;
}

void AArcIntro::Finish()
{
	if (bFinished) return;
	bFinished = true;
	if (PC)
	{
		if (APawn* P = PC->GetPawn()) PC->SetViewTargetWithBlend(P, 1.2f, VTBlend_Cubic);
		else PC->SetViewTarget(PC);
	}
	SetLifeSpan(0.1f);
}

void AArcIntro::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Cam) Cam->Destroy();
	if (Active.Get() == this) Active.Reset();
	Super::EndPlay(Reason);
}

float AArcIntro::GetFade() const
{
	if (Ending >= 0.f) return FMath::Clamp(1.f - FMath::Abs(Ending - 0.3f) / 0.3f, 0.f, 1.f);
	float F = 1.f - FMath::Clamp(Time / 2.f, 0.f, 1.f);                 // sortie du noir
	F = FMath::Max(F, ArcIntroText::Window(Time, 5.6f, 6.4f, 0.4f));     // fondus entre les plans
	F = FMath::Max(F, ArcIntroText::Window(Time, 10.6f, 11.4f, 0.4f));
	return F;
}

float AArcIntro::GetLetterbox() const
{
	if (Ending >= 0.f) return FMath::Clamp(1.f - Ending / 0.6f, 0.f, 1.f);
	return 1.f - ArcIntroText::Smooth((Time - (ArcIntroText::Length - 1.5f)) / 1.5f);
}

bool AArcIntro::GetCaption(FString& Out, float& Alpha) const
{
	if (Ending >= 0.f) return false;
	for (const ArcIntroText::FCaption& C : ArcIntroText::Captions)
	{
		const float A = ArcIntroText::Window(Time, C.Start, C.End, 0.8f);
		if (A > 0.f)
		{
			Out = C.Text;
			Alpha = A;
			return true;
		}
	}
	return false;
}

float AArcIntro::GetTitleAlpha() const
{
	if (Ending >= 0.f) return 0.f;
	return ArcIntroText::Window(Time, 23.2f, 28.4f, 1.f);
}
