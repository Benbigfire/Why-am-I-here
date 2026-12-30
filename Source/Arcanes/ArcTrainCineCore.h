// Les tout premiers cavaliers du train : trois plans qui ne quittent pas celui de tête, au ras du sable. Sans Unreal ; Outils/ApercuCine le dessine.
// Points comptés depuis le cavalier assis : X devant lui, Y à sa droite (le train est à sa gauche), Z depuis la selle.
#pragma once

#include "ArcCineCore.h"
#include "ArcDynamiteCore.h"

namespace ArcTrainCine
{
	constexpr float Late = 1.6f;   // il part de plus loin que les autres : on le voit remonter tout le train
	constexpr float Wait = 8.f;    // pas de place à côté du train (pont) : passé ce temps, on se passe de la scène
	constexpr float Sand = -ArcGalop::Seat;

	inline std::vector<ArcCine::FShot> Shots()
	{
		std::vector<ArcCine::FShot> Out(3);
		// il fonce sur nous, la caméra recule devant ses sabots
		ArcCine::FShot& A = Out[0];
		A.Time = 1.7f;
		A.From = { 930.f, 390.f, Sand + 55.f }; A.To = { 640.f, 260.f, Sand + 75.f };
		A.LookFrom = { 0.f, 0.f, 10.f }; A.LookTo = { 40.f, 0.f, 45.f };
		A.FovFrom = 52.f; A.FovTo = 58.f;
		// de côté, des sabots jusqu'à son visage : presque suspendu, le temps d'une demi-foulée
		ArcCine::FShot& B = Out[1];
		B.Time = 1.5f;
		B.From = { 230.f, 400.f, Sand + 50.f }; B.To = { 330.f, 470.f, Sand + 190.f };
		B.LookFrom = { 60.f, 0.f, -60.f }; B.LookTo = { 50.f, 0.f, 50.f };
		B.FovFrom = 56.f; B.FovTo = 50.f;
		B.Slow = 0.3f;
		// derrière lui : la vitesse revient d'un coup, et le train est droit devant
		ArcCine::FShot& C = Out[2];
		C.Time = 1.9f;
		C.From = { -560.f, 150.f, 60.f }; C.To = { -400.f, 210.f, 95.f };
		C.LookFrom = { 500.f, -120.f, 10.f }; C.LookTo = { 700.f, -260.f, 40.f };
		C.FovFrom = 62.f; C.FovTo = 78.f;
		C.Shake = 10.f;
		return Out;
	}
}
