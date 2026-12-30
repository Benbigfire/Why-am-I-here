// Donne ArcSageCore.h à film.py : g++ -O2 -std=c++20 -shared -fPIC -I../../Source/Arcanes pont.cpp -o /tmp/sage.so
#include "ArcSageCore.h"
#include <cstring>
using namespace ArcSage;
typedef void (*FAt)(float, int, float*); // l'instant, quel morceau (0 joint, 1 bouche, 2 langue), la place dans le monde
static FMesh Got;
extern "C"
{
	void pose(float T, float* O) { const FPose P = Pose(T); std::memcpy(O, &P, sizeof(float) * 19); O[19] = float(P.Face); }
	void pointe(float T, float* O) { const FV P = TongueTip(T); O[0] = P.X; O[1] = P.Y; O[2] = P.Z; }
	void forme(float T, int Quoi, FAt At, int* Tailles)
	{
		auto Tip = [&](int k) { return [At, k](float U) { float O[3]; At(U, k, O); return FV{ O[0], O[1], O[2] }; }; };
		Got = Quoi == 0 ? Tongue(T) : Quoi == 1 ? Smoke(T, Tip(0)) : Quoi == 2 ? Rings(T, Tip(1)) : Quoi == 3 ? Halo(T) : Drool(T, Tip(2), 0.f);
		Tailles[0] = int(Got.P.size()); Tailles[1] = int(Got.F.size() / 4);
	}
	void prendre(float* P, float* C, int* F) { std::memcpy(P, Got.P.data(), Got.P.size() * 12); std::memcpy(C, Got.C.data(), Got.C.size() * 4); std::memcpy(F, Got.F.data(), Got.F.size() * 4); }
}
