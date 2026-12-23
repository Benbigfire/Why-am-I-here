// Visée assistée discrète. Calcul pur (aucun acteur) : le jeu et le banc d'essai (ArcAimBench) utilisent exactement le même code.
// Idée : on ne vise jamais à la place du joueur. On corrige seulement un tir qui passerait tout près d'un ennemi,
// on anticipe son déplacement, et on laisse tranquille un tir envoyé volontairement ailleurs.
#pragma once

#include "CoreMinimal.h"

struct FArcAimTarget
{
	int32 Id = INDEX_NONE;
	FVector Pos = FVector::ZeroVector; // centre du corps
	FVector Vel = FVector::ZeroVector;
	float Radius = 34.f;
	float HalfHeight = 80.f;
};

struct FArcAimQuery
{
	FVector Origin = FVector::ZeroVector;
	FVector AimPoint = FVector::ZeroVector; // point au sol sous le curseur
	/** Rayon caméra -> curseur : permet de viser le corps qu'on voit sous le curseur, pas le sol derrière lui. */
	bool bHasRay = false;
	FVector RayOrigin = FVector::ZeroVector;
	FVector RayDir = FVector::ZeroVector;
	float Speed = 0.f;      // 0 = instantané, pas d'anticipation
	float Range = 2500.f;
	int32 StickyId = INDEX_NONE; // dernière cible aidée : évite d'hésiter entre deux ennemis
};

struct FArcAimTuning
{
	float MaxAngleDeg = 5.7f;   // correction maximale
	float CatchCm = 82.f;       // un tir qui frôle l'ennemi à moins de cette distance est aidé
	float Strength = 0.96f;     // part de l'erreur corrigée
	float Lead = 0.63f;         // part du déplacement de la cible anticipée
	float DistWeight = 0.25f;   // à visée égale, préfère l'ennemi proche
	float BendDegPerSec = 5.f;  // légère courbure du projectile en vol
};

struct FArcAimResult
{
	int32 TargetId = INDEX_NONE;
	FVector Dir = FVector::ForwardVector; // direction horizontale corrigée
	float CorrectionDeg = 0.f;            // écart avec la visée du joueur
	float AimZ = 0.f;                     // hauteur à viser sur la cible
};

namespace ArcAim
{
	/** Réglages retenus par le banc d'essai. Manette : aide plus large, car le stick est moins précis. */
	FArcAimTuning ProjectileTuning(bool bGamepad);
	/** Attaques au corps à corps : on tourne le héros vers l'ennemi, sans anticipation. */
	FArcAimTuning MeleeTuning(bool bGamepad);

	FArcAimResult Solve(const FArcAimQuery& Q, const TArray<FArcAimTarget>& Targets, const FArcAimTuning& T);

	/** Point où tirer pour croiser une cible en mouvement (Amount : part de l'anticipation, 0 à 1). */
	FVector LeadPoint(const FVector& From, const FVector& Pos, const FVector& Vel, float Speed, float Amount);

	/** Fait tourner une vitesse vers un point, d'un angle limité. Ne revient jamais en arrière. */
	FVector Bend(const FVector& Velocity, const FVector& From, const FVector& To, float MaxDeg);

	/** 1 = aide active, 0 = désactivée (console : arc.AimAssist 0). */
	bool Enabled();
}
