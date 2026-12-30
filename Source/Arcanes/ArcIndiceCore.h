// « Il y a de la pâte au sud » : les indices des habitants, sans dépendance à Unreal. Toujours vrais : ils sont calculés à partir des restes
// de pâte de la carte (ArcPate::Restes) qui n'ont pas encore été brisés, et de l'endroit où l'on se tient quand on pose la question.
#pragma once

#include "ArcOuestCore.h"
#include "ArcPateCore.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

namespace ArcIndice
{
	constexpr float Here = 700.f;       // plus près : « tout près d'ici »
	constexpr float ByHouse = 900.f, ByLieu = 1700.f;
	constexpr int Known = 6;            // chacun parle d'un des plus proches, pas d'un tas à l'autre bout de la carte

	/** « au nord », en haut de l'écran ; « à l'est », à droite. */
	inline const char* Way(float Dx, float Dy)
	{
		static const char* const Names[] = { "au nord", "au nord-est", "à l'est", "au sud-est", "au sud", "au sud-ouest", "à l'ouest", "au nord-ouest" };
		return Names[(int(std::floor(std::atan2(Dy, Dx) / 0.7853982f + 0.5f)) + 8) % 8];
	}
	/** « Le puits » donne « le puits ». « De l'autre côté » n'a pas d'article : tel quel aussi. */
	inline std::string Lowered(std::string S)
	{
		if (!S.empty() && S[0] >= 'A' && S[0] <= 'Z') S[0] = char(S[0] - 'A' + 'a');
		return S;
	}
	/** « le puits » donne « du puits » ; « l'église », « de l'église ». */
	inline std::string Of(const std::string& S)
	{
		if (S.compare(0, 3, "le ") == 0) return "du " + S.substr(3);
		if (S.compare(0, 4, "les ") == 0) return "des " + S.substr(4);
		return "de " + S;
	}
	struct FFrontName { const char* Front; const char* Name; bool bWell; }; // bWell : il n'y en a pas dix pareils
	inline const FFrontName* NameOf(const char* Front)
	{
		static constexpr FFrontName Names[] = {
			{ "western_saloon", "le saloon", true }, { "western_sherif", "le bureau du shérif", true }, { "western_banque", "la banque", true }, { "western_eglise", "l'église", true },
			{ "western_hotel", "l'hôtel", true }, { "western_distillerie", "la distillerie", true }, { "distillerie", "la distillerie", true }, { "western_pompes", "les pompes funèbres", true },
			{ "western_magasin", "le magasin", false }, { "western_barbier", "le barbier", false }, { "western_ecurie", "l'écurie", false }, { "western_maison", "une maison", false } };
		for (const FFrontName& N : Names) if (!std::strcmp(N.Front, Front)) return &N;
		return nullptr;
	}
	inline const char* Color(int Ball)
	{
		return Ball == ArcPate::Orange ? "orange" : Ball == ArcPate::Bleue ? "bleue" : Ball == ArcPate::Jaune ? "jaune" : "grise";
	}

	/**
	 * Ce qu'il dit à la place de {pate} : « de la pâte bleue, au sud, près de l'église ». Vide : il n'en reste plus.
	 * Gone(i) : ce reste-là (sa place dans ArcPate::Restes) est déjà brisé. Nth : le numéro de l'habitant, pour qu'ils ne disent pas tous la même chose.
	 */
	template <class FGone> std::string Clay(const ArcMap::FMap& M, float X, float Y, FGone Gone, int Nth)
	{
		std::vector<std::pair<float, int>> Left;
		int Row = 0;
		for (const ArcPate::FResteSpot& S : ArcPate::Restes) { if (!Gone(Row)) Left.push_back({ std::hypot(S.X - X, S.Y - Y), Row }); ++Row; }
		if (Left.empty()) return {};
		std::sort(Left.begin(), Left.end());
		const auto [D, Which] = Left[size_t(std::max(0, Nth)) % std::min(Left.size(), size_t(Known))];
		const ArcPate::FResteSpot& S = ArcPate::Restes[Which];
		std::string Out = std::string(S.bBig ? "un gros tas de pâte " : "de la pâte ") + Color(S.Balls[0]);
		Out += D < Here ? std::string(", tout près d'ici") : std::string(", ") + Way(S.X - X, S.Y - Y);

		// le repère : dedans, à côté d'un bâtiment, près d'un lieu
		const FFrontName* Best = nullptr; float BestD = ByHouse;
		for (const ArcMap::FHouse& H : M.Houses)
		{
			const FFrontName* N = NameOf(H.Front);
			const float G = ArcOuest::Gap(H, S.X, S.Y);
			if (N && G <= 0.f) return Out + ", dans " + (std::strcmp(N->Name, "une maison") && !N->bWell ? (N->Name[1] == '\'' ? std::string("une ") + (N->Name + 2) : std::string("un ") + (N->Name + 3)) : std::string(N->Name));
			if (N && N->bWell && G < BestD) { BestD = G; Best = N; }
		}
		if (Best) return Out + ", près " + Of(Best->Name);
		const ArcMap::FLieu* Spot = nullptr; BestD = ByLieu;
		for (const ArcMap::FLieu& L : M.Lieux) if (const float A = std::hypot(L.P.X - S.X, L.P.Y - S.Y); A < BestD) { BestD = A; Spot = &L; }
		if (!Spot) return Out;
		const std::string Name = Lowered(Spot->Name);
		return Out + ", " + (Name.compare(0, 3, "de ") == 0 ? Name : "près " + Of(Name));
	}
}
