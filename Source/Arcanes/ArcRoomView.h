// La vue du jeu, seul ou à plusieurs : la caméra se pose devant la salle et suit le groupe à moitié, sans jamais perdre un héros.
// Entre deux salles, elle recule juste assez pour garder tout le groupe à l'image. Calculs dans ArcCouchFrame.h.
#pragma once

#include "CoreMinimal.h"
#include "ArcBossFrame.h"
#include "ArcSoloCore.h"

struct ARCANES_API FArcRoomView
{
	/** Point visé et recul de la caméra, adoucis. */
	FVector Center = FVector::ZeroVector;
	float Dist = 0.f;
	/** Inclinaison : la même partout, sauf à bord du train, où elle laisse voir l'horizon. */
	float Pitch = ArcCouchFrame::PitchDeg;
	/** Toujours le même, sauf pendant le plan éloigné du départ du train. */
	float Yaw = ArcCouchFrame::YawDeg;

	/** Heroes : ceux que cette image doit montrer. */
	void Update(const UWorld* World, const TArray<FVector>& Heroes, float DeltaSeconds);

	/** Le même cadrage, tout de suite. Fight : dans la rue du village, de 0 (promenade) à 1 (combat) ; < 0 : selon la manche. Beside : à bord du train, 1 quand on galope devant lui. OnQuay : en gare, 1 : la vue du quai. */
	static FArcRoomView Frame(const UWorld* World, const TArray<FVector>& Heroes, float Fight = -1.f, float Beside = 0.f, float OnQuay = 0.f);
	static FRotator Rotation();
	/** Stick poussé sur l'écran (droite, haut) -> direction au sol, dans le même ordre (monde +Y, monde +X). */
	static FVector2D StickToWorld(const FVector2D& S);
	FRotator Turned() const { return FRotator(-Pitch, Yaw, 0.f); }
	/** Caméra solo de la grande carte (ArcSoloView.cpp) : 0 celle d'avant, 1 proche, 2 large. */
	static int32 SoloChoice();
	static void ChooseSolo(int32 Choice);
	static const TCHAR* SoloName();
	FVector Eye() const { return Center - Turned().Vector() * Dist; }

private:
	/** La vue du jeu, sans le plan éloigné. */
	void Follow(const UWorld* World, const TArray<FVector>& Heroes, float DeltaSeconds);
	/** Seul sur la grande carte : suit le héros de près. Faux : c'est à la caméra ordinaire. */
	bool FollowSolo(const UWorld* World, const TArray<FVector>& Heroes, float DeltaSeconds);
	ArcSolo::FView Solo;
	FVector GameCenter = FVector::ZeroVector;
	float GameDist = 0.f, GamePitch = ArcCouchFrame::PitchDeg;

	/** Contre un boss : les héros au-dessus de sa barre de vie, et sa tête à l'image. */
	void FrameBoss(const UWorld* World, const TArray<FVector>& Heroes, float DeltaSeconds, FArcRoomView& Want);

	/** Passage à la vue du boss, puis à celle qui montre aussi sa tête. */
	ArcBossFrame::FLift Bar, Head;
	FVector BossHead = FVector::ZeroVector;
	bool bPlaced = false;
	/** Où étaient les héros à l'image d'avant, et depuis combien de temps la caméra a été posée d'un coup. */
	TArray<FVector> Last;
	float Age = 0.f;
	int32 LastRoom = -1;
	float Fight = 0.f; // rue du village : passage de la vue de promenade à celle du combat
	float QuayGo = 0.f, OnQuay = 0.f; // en gare : passage de la vue du train à celle du quai
	float Beside = 0.f, BesideLeft = 0.f; // à bord du train : l'image descend quand des chevaux galopent devant lui
};
