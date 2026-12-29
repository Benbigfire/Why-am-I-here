// Relie ArcHeroPose (le code du jeu) à la page d'essai.
#include "../../Source/Arcanes/ArcHeroPose.h"
#include <emscripten.h>
using namespace ArcHeroPose;
static FAnimator A[NumStyles];
static FInput In;
static float Out[NumJoints * 10 + 1];
extern "C"
{
	EMSCRIPTEN_KEEPALIVE void reset(int Hero) { for (int i = 0; i < NumStyles; ++i) A[i].Reset(EHero(Hero), EStyle(i)); }
	EMSCRIPTEN_KEEPALIVE int play(int S, const char* Id, float Windup) { return A[S].Play(Id, Windup); }
	EMSCRIPTEN_KEEPALIVE void input(float F, float R, float U, float Turn, int Air, int Wade, float Push, float Edge, float LookYaw, float LookK)
	{
		In.VelForward = F; In.VelRight = R; In.VelUp = U; In.TurnRate = Turn; In.bAirborne = Air; In.bWading = Wade;
		In.Push = Push; In.Edge = Edge; In.LookYaw = LookYaw; In.LookK = LookK; In.MaxSpeed = 460.f;
	}
	EMSCRIPTEN_KEEPALIVE float* update(int S, float Dt)
	{
		const FResult& R = A[S].Update(Dt, In);
		float* O = Out;
		for (const FPart& P : R.Parts)
			for (float V : { P.Loc.X, P.Loc.Y, P.Loc.Z, P.Rot.X, P.Rot.Y, P.Rot.Z, P.Rot.W, P.Scale.X, P.Scale.Y, P.Scale.Z }) *O++ = V;
		*O = float(R.Face);
		return Out;
	}
}
