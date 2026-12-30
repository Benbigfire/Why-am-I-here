// Chargeurs du pistolero (Source/Arcanes/ArcPistoleroCore.h), sans Unreal :
//   g++ -std=c++20 -Wall Outils/VerifPistolero/verif.cpp -o /tmp/vp && /tmp/vp
#include "../../Source/Arcanes/ArcPistoleroCore.h"
#include <cstdio>

static int Bad = 0;
static void Check(bool bOk, const char* What) { std::printf("%s  %s\n", bOk ? "ok " : "NON", What); Bad += !bOk; }
static bool Near(double A, double B) { return A - B < 0.01 && B - A < 0.01; }

using namespace ArcPisto;

int main()
{
	const float Rev = 0.31f, Trom = 0.71f;
	{
		FGuns G; G.SetMags(Bullets, Blasts);
		double T = 10; int Shots = 0; float W = 0;
		do { W = G.Wait(T, Rev); ++Shots; if (G.Fire(T, Rev)) break; T += W; } while (Shots < 20);
		Check(Shots == 6, "six balles avant de recharger");
		Check(Near(W, Rev + ReloadHere), "la sixieme balle fait attendre la recharge");
		Check(G.Loaded(0, T + W - 0.05) == 0 && G.Loaded(0, T + W + 0.001) == 6, "plein quand l'attente finit");
		const double R = G.Take(1, T);
		Check(Near(R, T + Draw) && G.Loaded(1, T) == 2, "vide : le tromblon est pret tout de suite");
		T = R; G.Fire(T, Trom); T += Trom; G.Fire(T, Trom);
		Check(G.Loaded(0, T + Trom) == 6, "le revolver s'est recharge pendant les deux coups de tromblon");
		Check(Near(G.Take(0, T + 0.1), T + 0.1 + Draw), "retour au revolver sans attendre");
	}
	{
		FGuns G; G.SetMags(Bullets, Blasts);
		G.Take(1, 0); G.Fire(1, Trom);
		G.Take(0, 1.05);
		Check(G.Take(1, 1.1) >= 1 + Trom - 0.001, "changer deux fois d'arme ne saute pas le repos du tromblon");
	}
	{
		FGuns G; G.SetMags(Bullets, Blasts);
		G.Fire(0, Rev); G.Refund(0);
		Check(G.Loaded(0, 0.1) == 6, "geste interrompu : balle rendue");
		G.Fire(1, Rev); G.Fire(1.4, Rev);
		Check(G.Loaded(0, 3) == 4 && G.Loaded(0, 1.4 + Rev + ReloadIdle + 0.01) == 6, "sans tirer deux secondes, il se recharge aussi");
		G.SetMags(9, 3);
		Check(G.Loaded(0, 5) == 9 && G.Loaded(1, 5) == 3, "gros barillet et triple canon : pleins aussitot");
	}
	{
		// degats par seconde contre une seule cible, en changeant d'arme ou non (tous les plombs touchent)
		auto Dps = [&](bool bSwap)
		{
			FGuns G; G.SetMags(Bullets, Blasts);
			double T = 0, Dmg = 0;
			while (T < 60)
			{
				const bool bTrom = G.Now == 1; const float Rest = bTrom ? Trom : Rev;
				Dmg += bTrom ? 13 * 0.45 * 7 : 13;
				const float W = G.Wait(T, Rest);
				const bool bEmpty = G.Fire(T, Rest);
				T = bEmpty && bSwap ? std::max(T + 0.05, G.Take(1 - G.Now, T + 0.05)) : T + W;
			}
			return Dmg / 60;
		};
		std::printf("     revolver seul : %.0f par seconde ; en alternant, de pres : %.0f\n", Dps(false), Dps(true));
		Check(Dps(true) > Dps(false) * 1.2, "alterner vaut la peine");
	}
	std::printf(Bad ? "%d a corriger\n" : "Tout est bon.\n", Bad);
	return Bad;
}
