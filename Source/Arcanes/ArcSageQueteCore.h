// La quête du sage caché, sans Unreal : où tout est posé dans la ville, ce qui a été trouvé, assemblé, posé, et ce que le bouton fait devant un socle.
// Dans le jeu : ArcSage.h. Ses phrases : [sage] dans Content/Arc/Textes/quetes.txt, [sage_desert] et [sage] dans dialogues.txt. Contrôle : Outils/VerifSage.
//
// Tout ce qui est retenu est un signal de quête (UArcQuetes::Signal), donc déjà dans la sauvegarde. Ces noms ne changent jamais :
//   sage_oreille_1, sage_oreille_2   une moitié trouvée      sage_oreille_colle   assemblée sur le tapis      sage_oreille_pose   sur son socle
//   (de même pour oeil et bouche)    sage_ouvert   la tête a ouvert la bouche    sage_dedans   on est entré    sage_offert   le dernier socle est servi
#pragma once

#include "ArcMapCore.h"

#include <cmath>
#include <string>

namespace ArcSageQuete
{
	constexpr int Parts = 3;
	struct FPart { const char* Id; const char* Name; const char* Half; const char* Wakes; };
	constexpr FPart Part[Parts] = {
		{ "oreille", "l'oreille", "une moitié d'oreille en pierre", "La tête entend." },
		{ "oeil", "l'œil", "une moitié d'œil en pierre", "La tête voit." },
		{ "bouche", "la bouche", "une moitié de bouche en pierre", "La tête a quelque chose à dire." } };
	constexpr const char *Open = "sage_ouvert", *Entered = "sage_dedans", *Given = "sage_offert";
	constexpr const char *InDesert = "sage_desert", *AtHome = "sage"; // le même, à deux endroits : ses deux noms dans les textes
	constexpr const char *Met = "sage_desert.rencontre";              // la conversation du désert

	constexpr float PickAt = 120.f;   // on ramasse une moitié en passant dessus
	constexpr float PressAt = 190.f;  // d'où l'on sert un socle, d'un milieu à l'autre
	constexpr float GoneAt = 2600.f;  // il disparaît du désert quand on est au moins à cette distance : jamais sous nos yeux
	constexpr float StandR = 58.f;

	inline std::string HalfOf(int P, int K) { return std::string("sage_") + Part[P].Id + (K ? "_2" : "_1"); }
	inline std::string GluedOf(int P) { return std::string("sage_") + Part[P].Id + "_colle"; }
	inline std::string PlacedOf(int P) { return std::string("sage_") + Part[P].Id + "_pose"; }

	// ----- Dans la tête. U : à droite quand on entre ; D : de la bouche vers le fond, en cm -----
	constexpr float HeadWide = 1140.f, HeadDeep = 720.f, HeadHigh = 720.f, MouthFree = 230.f;
	struct FIn { float U, D; };
	constexpr FIn LastStand = { 0, 470 }, Sits = { -285, 400 }, Bed = { 300, 395 };
	constexpr float BedAt = 170.f;

	/** Les murs ronds de l'antre : FInside::Bar entre deux de ces points. */
	inline FIn Curve(float T) { const float A = 3.14159265f * T; return { 545.f * std::cos(A), 120.f + 545.f * std::sin(A) }; }

	template <class FRoom> void Lay(FRoom& I)
	{
		constexpr int N = 12;
		for (int k = 0; k < N; ++k) { const FIn A = Curve(float(k) / N), B = Curve(float(k + 1) / N); I.Bar(A.U, A.D, B.U, B.D, 22, 260); }
		// entre l'arrondi et les coins, personne ne va
		for (const float S : { -1.f, 1.f }) { I.Post(S * 490, 640, 95, 260); I.Post(S * 390, 660, 70, 260); I.Post(S * 520, 510, 60, 260); }
		I.Post(LastStand.U, LastStand.D, StandR, 105);
		I.Post(Sits.U, Sits.D, 42, 175);
		I.Put("western_foin", Bed.U, Bed.D, 20, .9f); I.Post(Bed.U, Bed.D, 88, 90);
		auto& M = I.P.M;
		const auto L = I.To(0, 300); M.Quarters[size_t(I.P.Q)].Lamps.push_back({ L.X + I.P.Ox, L.Y + I.P.Oy, 230.f });
	}

	// ----- Ce qui se passe -----
	/** Has : ce signal est-il acquis ? */
	template <class FHas> bool Wakes(const FHas& Has) { for (int p = 0; p < Parts; ++p) if (!Has(PlacedOf(p))) return false; return true; }
	/** Les deux moitiés sont dans le sac, pas encore assemblées. */
	template <class FHas> bool CanGlue(int P, const FHas& Has) { return Has(HalfOf(P, 0)) && Has(HalfOf(P, 1)) && !Has(GluedOf(P)); }

	enum class EDo { Rien, Poser, Cracher, Manque };
	struct FAct { EDo Do = EDo::Rien; int What = -1; };
	/** Devant le socle S. Poser : c'est son morceau. Cracher : on n'en a qu'un autre, il n'en veut pas. Manque : les deux moitiés sont là, mais séparées. */
	template <class FHas> FAct At(int S, const FHas& Has)
	{
		if (Has(PlacedOf(S))) return {};
		if (Has(GluedOf(S))) return { EDo::Poser, S };
		if (CanGlue(S, Has)) return { EDo::Manque, S };
		for (int p = 0; p < Parts; ++p) if (p != S && Has(GluedOf(p)) && !Has(PlacedOf(p))) return { EDo::Cracher, p };
		return {};
	}
}
