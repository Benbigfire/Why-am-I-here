// Les deux armes du pistolero : ce qui reste dans chacune et quand elle se recharge. Sans Unreal ; Outils/VerifPistolero le vérifie.
//
// La règle : l'arme rangée se recharge toute seule pendant qu'il tire avec l'autre. Vide et sans changer d'arme, il recharge sur place,
// et ne tire plus pendant ce temps. Aucun bouton pour recharger.
#pragma once

#include <algorithm>

namespace ArcPisto
{
	// ----- Réglages -----
	constexpr int Bullets = 6;           // balles du revolver
	constexpr int Blasts = 2;            // coups du tromblon
	constexpr float ReloadHere = 1.1f;   // vide, arme en main : secondes sans tirer
	constexpr float ReloadAway = 1.f;   // rangée : secondes avant d'être pleine
	constexpr float ReloadIdle = 2.f;    // en main, sans tirer pendant ce temps : pleine aussi
	constexpr float Draw = 0.18f;        // changer d'arme

	struct FGun
	{
		int Left = 0;
		int Mag = 0;
		double FullAt = 0.0;    // heure où elle sera pleine ; 0 = ne se recharge pas
		double CoolUntil = 0.0; // repos après son dernier coup : changer deux fois d'arme ne le saute pas
	};

	struct FGuns
	{
		FGun Gun[2]; // 0 = revolver, 1 = tromblon
		int Now = 0;

		FGun& Held() { return Gun[Now]; }
		const FGun& Held() const { return Gun[Now]; }

		/** Taille des chargeurs ; une taille qui change remplit l'arme. */
		void SetMags(int Revolver, int Blunder)
		{
			const int Mags[2] = { Revolver, Blunder };
			for (int i = 0; i < 2; ++i)
			{
				if (Gun[i].Mag == Mags[i]) continue;
				Gun[i].Mag = Gun[i].Left = Mags[i];
				Gun[i].FullAt = 0.0;
			}
		}
		void Fill()
		{
			for (FGun& G : Gun) { G.Left = G.Mag; G.FullAt = G.CoolUntil = 0.0; }
		}

		static int Loaded(const FGun& G, double T) { return G.FullAt > 0.0 && T >= G.FullAt ? G.Mag : G.Left; }
		int Loaded(int Which, double T) const { return Loaded(Gun[Which], T); }
		void Refresh(double T)
		{
			for (FGun& G : Gun)
			{
				if (G.FullAt <= 0.0 || T < G.FullAt) continue;
				G.Left = G.Mag;
				G.FullAt = 0.0;
			}
		}

		/** Attente après un coup tiré à T : le repos, plus la recharge si c'était le dernier. */
		float Wait(double T, float Rest) const { return Rest + (Loaded(Now, T) <= 1 ? ReloadHere : 0.f); }

		/** Rend vrai si l'arme est vide après ce coup. */
		bool Fire(double T, float Rest)
		{
			Refresh(T);
			FGun& G = Held();
			G.Left = std::max(0, G.Left - 1);
			G.CoolUntil = T + Rest;
			G.FullAt = T + Rest + (G.Left == 0 ? ReloadHere : ReloadIdle);
			return G.Left == 0;
		}

		/** Geste interrompu avant le coup : la balle est rendue. */
		void Refund(int Which)
		{
			FGun& G = Gun[Which];
			G.Left = std::min(G.Mag, G.Left + 1);
			G.CoolUntil = 0.0;
		}

		/** Prend l'arme To. Rend l'heure où elle peut tirer. */
		double Take(int To, double T)
		{
			Refresh(T);
			if (To != Now)
			{
				FGun& Old = Held();
				if (Old.Left < Old.Mag) Old.FullAt = Old.FullAt > 0.0 ? std::min(Old.FullAt, T + ReloadAway) : T + ReloadAway;
				Now = To;
				if (Held().Left > 0 && Held().FullAt > 0.0) Held().FullAt = T + ReloadIdle;
			}
			const FGun& G = Held();
			return std::max({ T + Draw, G.CoolUntil, G.Left > 0 ? 0.0 : G.FullAt });
		}
	};
}
