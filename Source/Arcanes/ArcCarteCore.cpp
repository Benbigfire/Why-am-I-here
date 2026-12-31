#include "ArcCarteCore.h"
#include "ArcOuestCore.h"
#include "ArcVillageCore.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>
#include <utility>

namespace ArcCarte
{
	// ------------------------------------------------------------------------------------------------
	// Ce qui a été vu
	// ------------------------------------------------------------------------------------------------

	bool FSeen::Look(float X, float Y, float Radius)
	{
		bool bNew = false;
		const int I0 = std::max(0, int(std::floor((X - Radius) / Cell)) + Side / 2), I1 = std::min(Side - 1, int(std::floor((X + Radius) / Cell)) + Side / 2);
		const int J0 = std::max(0, int(std::floor((Y - Radius) / Cell)) + Side / 2), J1 = std::min(Side - 1, int(std::floor((Y + Radius) / Cell)) + Side / 2);
		for (int i = I0; i <= I1; ++i) for (int j = J0; j <= J1; ++j)
		{
			unsigned char& C = On[size_t(i) * Side + j];
			if (C || std::hypot((i - Side / 2 + 0.5f) * Cell - X, (j - Side / 2 + 0.5f) * Cell - Y) > Radius) continue;
			C = 1;
			bNew = true;
		}
		return bNew;
	}

	bool FSeen::Has(float X, float Y) const
	{
		const int I = int(std::floor(X / Cell)) + Side / 2, J = int(std::floor(Y / Cell)) + Side / 2;
		return I >= 0 && J >= 0 && I < Side && J < Side && On[size_t(I) * Side + J] != 0;
	}

	float FSeen::Soft(float X, float Y) const
	{
		const float A = X / Cell + Side / 2 - 0.5f, B = Y / Cell + Side / 2 - 0.5f;
		const int I = int(std::floor(A)), J = int(std::floor(B));
		if (I < 0 || J < 0 || I + 1 >= Side || J + 1 >= Side) return 0.f;
		const float S = A - I, T = B - J;
		const unsigned char* P = &On[size_t(I) * Side + J];
		return (P[0] * (1 - T) + P[1] * T) * (1 - S) + (P[Side] * (1 - T) + P[Side + 1] * T) * S;
	}

	std::vector<int> FSeen::Keep() const
	{
		std::vector<int> Out;
		for (size_t k = 0; k < On.size(); ++k) if (On[k]) Out.push_back(int(k));
		return Out;
	}

	void FSeen::Load(const std::vector<int>& Cells)
	{
		On.assign(On.size(), 0);
		for (int K : Cells) if (K >= 0 && K < int(On.size())) On[size_t(K)] = 1;
	}

	// ------------------------------------------------------------------------------------------------
	// Les lieux
	// ------------------------------------------------------------------------------------------------

	struct FKind { const char* Model; const char* Icon; const char* Name; FColor Roof; };
	/** Les bâtiments, par le modèle de leur façade. Sans icône : une maison comme les autres. */
	static const FKind HouseKinds[] = {
		{ "western_saloon", "saloon", "Le saloon", { 0xC8, 0x45, 0x3A } }, { "western_sherif", "sherif", "Le shérif", { 0x4A, 0x78, 0xB0 } }, { "western_hotel", "hotel", "L'hôtel", { 0x86, 0x62, 0xA8 } },
		{ "western_banque", "banque", "La banque", { 0x5F, 0x95, 0x4B } }, { "western_magasin", "magasin", "Le magasin", { 0xE0, 0x9B, 0x2D } }, { "western_barbier", "barbier", "Le barbier", { 0x4F, 0xA3, 0xA0 } },
		{ "western_ecurie", "ecurie", "L'écurie", { 0x95, 0x5E, 0x38 } }, { "western_pompes", "pompes", "Pompes funèbres", { 0x5B, 0x55, 0x66 } }, { "western_eglise", "eglise", "L'église", { 0xEC, 0xE4, 0xD6 } },
		{ "western_distillerie", "distillerie", "La distillerie", { 0xE0, 0x72, 0x9C } }, { "western_magasin_tour", "magasin", "Le magasin", { 0xE0, 0x9B, 0x2D } }, { "mine_entree", "grotte", "La grotte", { 0x9A, 0x8A, 0x86 } },
		{ "western_maison", "", "", { 0xB9, 0x6A, 0x45 } } };
	/** Les décors qui font un lieu. Plusieurs du même genre, proches : un seul lieu, au milieu. */
	static const FKind ItemKinds[] = {
		{ "western_puits", "puits", "Le puits", {} }, { "tombe", "cimetiere", "Le cimetière", {} }, { "western_chateau_eau", "chateau_eau", "Le château d'eau", {} }, { "desert_eolienne", "eolienne", "L'éolienne", {} },
		{ "desert_carcasse", "carcasse", "La grande carcasse", {} }, { "western_tente", "campement", "Le campement", {} } };

	static const FKind& KindOfHouse(const char* Front)
	{
		for (const FKind& K : HouseKinds) if (!std::strcmp(K.Model, Front)) return K;
		return HouseKinds[std::size(HouseKinds) - 1];
	}
	static const char* NameOfIcon(const std::string& Icon)
	{
		for (const FKind& K : HouseKinds) if (Icon == K.Icon) return K.Name;
		for (const FKind& K : ItemKinds) if (Icon == K.Icon) return K.Name;
		return Icon == "entrepot" ? "L'entrepôt" : Icon == "sage" ? "Chez le sage" : "";
	}
	static const char* IconNote(const FMap& M, const char* Id)
	{
		const char* Icon = nullptr;
		for (const ArcMap::FNote& N : M.Notes) if (N.Icon && !std::strcmp(N.Id, Id)) Icon = N.Icon;
		return Icon;
	}
	static bool IsSecret(const FMap& M, const char* Id)
	{
		for (const ArcMap::FNote& N : M.Notes) if (N.bSecret && !std::strcmp(N.Id, Id)) return true;
		return false;
	}
	/** Sans regarder les majuscules : un nom relu de la sauvegarde est passé par un FName, qui les perd dans le jeu empaqueté. */
	static bool Same(const std::string& A, const std::string& B)
	{
		auto Low = [](char C) { return C >= 'A' && C <= 'Z' ? char(C + 32) : C; };
		return A.size() == B.size() && std::equal(A.begin(), A.end(), B.begin(), [&](char X, char Y) { return Low(X) == Low(Y); });
	}
	bool Contains(const std::vector<std::string>& L, const std::string& S) { return std::any_of(L.begin(), L.end(), [&](const std::string& E) { return Same(E, S); }); }

	std::vector<FMark> Marks(const FMap& M)
	{
		std::vector<FMark> Out;
		if (M.Kind == ArcMap::EKind::Village)
		{
			for (int Room = 1; Room < ArcMap::Rooms; ++Room)
			{
				const FKind& K = KindOfHouse(ArcVillage::Fronts[Room].Model);
				const ArcMap::FRect& B = M.Box[Room];
				if (K.Icon[0]) Out.push_back({ K.Icon, K.Name, K.Icon, { (B.X0 + B.X1) / 2, (B.Y0 + B.Y1) / 2 }, true, false });
			}
			Out.push_back({ "gare", "La gare", "gare", { ArcVillage::Platform, 0 }, true, false });
			return Out;
		}
		if (M.Kind != ArcMap::EKind::Ouest) return Out;

		for (const ArcMap::FHouse& H : M.Houses)
		{
			if (!H.Front[0]) continue; // une cave ne se montre pas
			const FKind& K = KindOfHouse(H.Front);
			const char* Note = IconNote(M, H.Id);
			const std::string Icon = Note ? Note : !std::strncmp(H.Id, "entrepot", 8) ? "entrepot" : K.Icon;
			const FPt C = ArcOuest::At(H, 0, H.Deep / 2);
			const bool bSecret = IsSecret(M, H.Id);
			if (!Icon.empty() || bSecret) Out.push_back({ Icon.empty() ? "lieu" : Icon, NameOfIcon(Icon), H.Id, C, false, bSecret });
		}
		for (const FKind& K : ItemKinds)
		{
			struct FHeap { float X, Y; int Num; };
			std::vector<FHeap> Heaps;
			for (const ArcMap::FQuarter& Q : M.Quarters) for (const ArcMap::FItem& T : Q.Items)
			{
				if (std::strcmp(T.Name, K.Model)) continue;
				FHeap* Near = nullptr;
				for (FHeap& H : Heaps) if (std::hypot(H.X / H.Num - T.X, H.Y / H.Num - T.Y) < 2800.f) Near = &H;
				if (Near) { Near->X += T.X; Near->Y += T.Y; ++Near->Num; }
				else Heaps.push_back({ T.X, T.Y, 1 });
			}
			for (const FHeap& H : Heaps) Out.push_back({ K.Icon, K.Name, K.Icon, { H.X / H.Num, H.Y / H.Num }, false, false });
		}
		for (const ArcMap::FPassage& P : M.Passages) if (P.Kind == ArcMap::EPassage::Pont) Out.push_back({ "pont", P.bOpen ? "Le pont" : "Le ravin", "pont", { (P.A.X + P.B.X) / 2, (P.A.Y + P.B.Y) / 2 }, false, false });
		Out.push_back({ "route", "La route du village", "route", ArcOuest::Trail, false, false });
		Out.push_back({ "etabli", "L'établi", "etabli", ArcOuest::Bench, false, false });
		for (const ArcMap::FLieu& L : M.Lieux)
		{
			const char* Icon = IconNote(M, L.Id);
			const bool bSecret = IsSecret(M, L.Id);
			if (Icon || bSecret) Out.push_back({ Icon ? Icon : "lieu", L.Name, L.Id, L.P, true, bSecret });
		}
		// le nom n'est écrit que sur le premier de chaque genre : les autres ont la même icône
		for (size_t i = 0; i < Out.size(); ++i) if (!Out[i].bMain) Out[i].bMain = std::none_of(Out.begin(), Out.begin() + long(i), [&](const FMark& O) { return O.Icon == Out[i].Icon; });
		return Out;
	}

	/** Un secret : le point, et le bâtiment s'il en est un. */
	template <class FEach> static void EachSecret(const FMap& M, FEach Each)
	{
		for (const ArcMap::FNote& N : M.Notes)
		{
			if (!N.bSecret) continue;
			for (const ArcMap::FHouse& H : M.Houses) if (!std::strcmp(H.Id, N.Id)) Each(N.Id, [&H](float X, float Y) { return ArcOuest::Gap(H, X, Y); });
			for (const ArcMap::FLieu& L : M.Lieux) if (!std::strcmp(L.Id, N.Id)) Each(N.Id, [&L](float X, float Y) { return std::hypot(L.P.X - X, L.P.Y - Y); });
		}
	}

	std::vector<std::string> FindNear(const FMap& M, const std::vector<std::string>& Found, float X, float Y)
	{
		std::vector<std::string> Out;
		EachSecret(M, [&](const char* Id, auto Far) { if (Far(X, Y) < FindAt && !Contains(Found, Id) && !Contains(Out, Id)) Out.push_back(Id); });
		return Out;
	}

	bool Hides(const FMap& M, const std::vector<std::string>& Found, float X, float Y)
	{
		bool bHidden = false;
		EachSecret(M, [&](const char* Id, auto Far) { bHidden |= Far(X, Y) < FindAt && !Contains(Found, Id); });
		return bHidden;
	}

	std::string PlaceName(const FMap& M, float X, float Y)
	{
		for (const ArcMap::FHouse& H : M.Houses) if (ArcOuest::Inside(M, H, X, Y, false)) for (const FMark& K : Marks(M)) if (K.Id == H.Id) return K.Name;
		return std::string();
	}

	FView ViewOf(const FMap& M, const std::vector<FBox>& Boxes)
	{
		ArcMap::FRect R{ 1e9f, -1e9f, 1e9f, -1e9f };
		auto Add = [&R](float X0, float X1, float Y0, float Y1) { R.X0 = std::min(R.X0, X0); R.X1 = std::max(R.X1, X1); R.Y0 = std::min(R.Y0, Y0); R.Y1 = std::max(R.Y1, Y1); };
		if (M.Quarters.empty()) for (const FBox& B : Boxes) Add(B.X0, B.X1, B.Y0, B.Y1);
		else for (const ArcMap::FQuarter& Q : M.Quarters) Add(Q.Box.X0, Q.Box.X1, Q.Box.Y0, Q.Box.Y1);
		if (R.X0 > R.X1) return { -1000, -1000, 2000 };
		const float Side = std::max(R.X1 - R.X0, R.Y1 - R.Y0) * (M.Quarters.empty() ? 1.12f : 1.05f);
		return { (R.X0 + R.X1 - Side) / 2, (R.Y0 + R.Y1 - Side) / 2, Side };
	}

	// ------------------------------------------------------------------------------------------------
	// Peindre : des aplats cernés d'encre, comme une case de bande dessinée
	// ------------------------------------------------------------------------------------------------

	static constexpr FColor Ink{ 0x2A, 0x1B, 0x22 }, Paper{ 0xF6, 0xEC, 0xD2 }, Shade{ 0xE3, 0xD0, 0xA4 }, Brown{ 0x6B, 0x52, 0x3C }, Red{ 0xA8, 0x32, 0x20 }, Gold{ 0xFF, 0xC9, 0x4A }, White{ 0xFF, 0xFF, 0xFF };

	struct FBrush
	{
		std::vector<unsigned char>& P;
		const FView& V;
		const int N;
		const float K; // points par centimètre

		FBrush(std::vector<unsigned char>& Out, const FView& View, int Size) : P(Out), V(View), N(Size), K(Size / View.Side) { P.assign(size_t(N) * N * 4, 0); }
		float Px(float Y) const { return V.U(Y) * N; }
		float Py(float X) const { return V.V(X) * N; }
		void Dot(int I, int J, const FColor& C, float A, float Pencil = 0.f)
		{
			if (A <= 0.f) return;
			A = std::min(1.f, A);
			unsigned char* T = &P[(size_t(J) * N + I) * 4];
			const unsigned char To[3] = { C.B, C.G, C.R };
			for (int c = 0; c < 3; ++c) T[c] = (unsigned char)(T[c] + (To[c] - T[c]) * A + 0.5f);
			// un aplat efface le crayon qui était dessous, un trait en laisse
			T[3] = (unsigned char)(T[3] * (1.f - A) + 255.f * A * Pencil + 0.5f);
		}
		/** Remplit là où Far(px, py) est négatif : la distance au bord, en points de l'image. */
		template <class FFar> void Shape(float X0, float Y0, float X1, float Y1, const FColor& C, float A, float Pencil, FFar Far)
		{
			const int I0 = std::max(0, int(X0) - 1), I1 = std::min(N - 1, int(X1) + 2), J0 = std::max(0, int(Y0) - 1), J1 = std::min(N - 1, int(Y1) + 2);
			for (int j = J0; j <= J1; ++j) for (int i = I0; i <= I1; ++i) Dot(i, j, C, A * std::min(1.f, 0.5f - Far(i + 0.5f, j + 0.5f)), Pencil);
		}
		/** Un trait entre deux points du monde. Half : demi-épaisseur, en points de l'image. */
		void Line(FPt A, FPt B, float Half, const FColor& C, float Alpha = 1.f, float Pencil = 0.f)
		{
			const FPt Q0{ Px(A.Y), Py(A.X) }, Q1{ Px(B.Y), Py(B.X) };
			Shape(std::min(Q0.X, Q1.X) - Half, std::min(Q0.Y, Q1.Y) - Half, std::max(Q0.X, Q1.X) + Half, std::max(Q0.Y, Q1.Y) + Half, C, Alpha, Pencil,
				[&](float X, float Y) { return ArcOuest::SegDist({ X, Y }, Q0, Q1) - Half; });
		}
		void Disc(float X, float Y, float Rad, const FColor& C, float Alpha = 1.f, float Pencil = 0.f) { Line({ X, Y }, { X, Y }, Rad, C, Alpha, Pencil); }
		/** Un polygone dont les coins tournent, dans le monde ; Grow : l'élargit, en points de l'image. */
		void Poly(const std::vector<FPt>& W, float Grow, const FColor& C, float Alpha = 1.f, float Pencil = 0.f, float Dx = 0.f, float Dy = 0.f)
		{
			std::vector<FPt> Q;
			float X0 = 1e9f, Y0 = 1e9f, X1 = -1e9f, Y1 = -1e9f;
			for (const FPt& O : W) { Q.push_back({ Px(O.Y) + Dx, Py(O.X) + Dy }); X0 = std::min(X0, Q.back().X); X1 = std::max(X1, Q.back().X); Y0 = std::min(Y0, Q.back().Y); Y1 = std::max(Y1, Q.back().Y); }
			Shape(X0 - Grow, Y0 - Grow, X1 + Grow, Y1 + Grow, C, Alpha, Pencil, [&](float X, float Y)
			{
				float Best = 1e9f;
				bool bIn = false;
				for (size_t a = 0, b = Q.size() - 1; a < Q.size(); b = a++)
				{
					Best = std::min(Best, ArcOuest::SegDist({ X, Y }, Q[a], Q[b]));
					if ((Q[a].Y > Y) != (Q[b].Y > Y) && X < (Q[b].X - Q[a].X) * (Y - Q[a].Y) / (Q[b].Y - Q[a].Y) + Q[a].X) bIn = !bIn;
				}
				return (bIn ? -Best : Best) - Grow;
			});
		}
	};

	/** Un nombre tranquille entre -1 et 1, pour que les bords aient l'air faits à la main. */
	static float Wobble(float X, float Y) { return 0.5f * std::sin(X * 0.0061f + 2.f * std::sin(Y * 0.0033f)) + 0.5f * std::sin(Y * 0.0072f + 1.7f * std::sin(X * 0.0041f)); }

	static FColor Darker(const FColor& C, float K) { return { (unsigned char)(C.R * K), (unsigned char)(C.G * K), (unsigned char)(C.B * K) }; }

	void PaintWest(const FMap& M, const FView& V, const std::vector<std::string>& Found, int N, std::vector<unsigned char>& Out)
	{
		FBrush B(Out, V, N);
		const float Big = N / 1024.f; // épaisseur des traits
		auto Hidden = [&](const char* Id) { return IsSecret(M, Id) && !Contains(Found, Id); };

		// ----- Le sol : trois tons selon la hauteur, les rues, et des rochers tout autour -----
		static const FColor Sand[4] = { { 0xD9, 0x9D, 0x5C }, { 0xE8, 0xB4, 0x70 }, { 0xF1, 0xC7, 0x88 }, { 0xF8, 0xD9, 0xA4 } };
		static const FColor Wild[4] = { { 0xC8, 0x7A, 0x48 }, { 0xDE, 0x94, 0x58 }, { 0xE9, 0xA8, 0x68 }, { 0xF3, 0xBE, 0x80 } }; // hors de la ville : là où personne ne se promène
		static const FColor Street{ 0xFC, 0xEB, 0xC6 }, Rock{ 0xB4, 0x5E, 0x3A };
		std::vector<unsigned char> Zone(size_t(N) * N);
		for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i)
		{
			const float X = V.X0 + (1.f - (j + 0.5f) / N) * V.Side, Y = V.Y0 + (i + 0.5f) / N * V.Side, W = Wobble(X, Y);
			float Out2 = 1e9f, Near = 1e9f;
			bool bWild = false;
			for (const ArcMap::FQuarter& Q : M.Quarters)
			{
				const ArcMap::FRect& R = Q.Box;
				Out2 = std::min(Out2, std::max({ R.X0 - X, X - R.X1, R.Y0 - Y, Y - R.Y1 }));
				const float To = std::max({ R.X0 - X, X - R.X1, R.Y0 - Y, Y - R.Y1 }) + (Q.Crowd > 2 ? 500.f * W + 330.f * std::sin((X + Y) * 0.0016f) : 0.f); // la limite ondule
				if (To < Near) { Near = To; bWild = Q.Crowd <= 2; }
			}
			float Trod = 0;
			if (M.ReliefN > 1)
			{
				const float A = (X - M.ReliefFrom) / M.ReliefStep, C = (Y - M.ReliefFrom) / M.ReliefStep;
				const int I = std::min(M.ReliefN - 2, std::max(0, int(A))), J = std::min(M.ReliefN - 2, std::max(0, int(C)));
				const float S = std::min(1.f, std::max(0.f, A - I)), T = std::min(1.f, std::max(0.f, C - J));
				const unsigned char* P = &M.Trodden[size_t(I) * M.ReliefN + J];
				Trod = (P[0] * (1 - T) + P[1] * T) * (1 - S) + (P[M.ReliefN] * (1 - T) + P[M.ReliefN + 1] * T) * S;
			}
			const float High = M.ReliefAt(X, Y) - ArcOuest::Base;
			const int Tone = High < -28 ? 0 : High < 22 ? 1 : High < 62 ? 2 : 3;
			const int Z = Trod > 120.f + 25.f * W ? 5 : Out2 > 70.f + 60.f * W ? 4 : Tone;
			Zone[size_t(j) * N + i] = (unsigned char)Z;
			// au loin, la roche monte par marches, comme un canyon
			const float Step = (Out2 + 90.f * W + 260.f * std::sin(X * 0.0011f + Y * 0.0007f)) / 1300.f, Part = Step - std::floor(Step);
			const FColor Far = Darker(Rock, (int(std::floor(Step)) % 2 ? 0.9f : 1.f) * (Part < 0.05f ? 0.72f : 1.f));
			B.Dot(i, j, Z == 5 ? Street : Z == 4 ? Far : (bWild ? Wild : Sand)[Z], 1.f);
		}
		for (int j = 1; j < N - 1; ++j) for (int i = 1; i < N - 1; ++i)
		{
			const unsigned char Z = Zone[size_t(j) * N + i], R = Zone[size_t(j) * N + i + 1], D = Zone[size_t(j + 1) * N + i];
			if (Z == R && Z == D) continue;
			const int Top = std::max({ Z, R, D });
			const float X = V.X0 + (1.f - (j + 0.5f) / N) * V.Side, Y = V.Y0 + (i + 0.5f) / N * V.Side;
			// le bord d'une rue : un trait ; un changement de hauteur : à peine
			if (Top == 5) B.Disc(X, Y, 0.8f * Big, Brown, 0.55f, 0.8f);
			else if (Top == 4) B.Disc(X, Y, 1.5f * Big, Ink, 0.9f, 0.8f);
			else B.Disc(X, Y, 0.6f * Big, Brown, 0.22f);
		}

		// ----- Les petites choses du décor, qui font vivre la carte -----
		struct FBit { const char* Start; float Rad; FColor C; };
		static const FBit Bits[] = { { "desert_cactus", 75, { 0x6E, 0x9B, 0x48 } }, { "desert_rocher_1", 0, {} }, { "desert_rocher", 95, { 0xB8, 0x7A, 0x56 } }, { "western_foin", 85, { 0xF2, 0xCB, 0x4C } }, { "western_abreuvoir", 85, { 0x6F, 0xB2, 0xC9 } },
			{ "western_chariot", 130, { 0xF3, 0xE8, 0xCF } }, { "western_tente", 170, { 0xF3, 0xE8, 0xCF } }, { "western_potager", 150, { 0x7C, 0x9E, 0x4A } }, { "western_caisses", 70, { 0xB1, 0x7A, 0x48 } }, { "western_treteaux", 100, { 0xC8, 0x45, 0x3A } }, { "arbre_mort", 60, { 0x6B, 0x52, 0x3C } } };
		auto Inside = [&](float X, float Y) { for (const ArcMap::FQuarter& Q : M.Quarters) if (ArcOuest::Gap(Q.Box, X, Y) <= 0) return true; return false; };
		for (int Pass = 0; Pass < 2; ++Pass) for (const ArcMap::FQuarter& Q : M.Quarters) for (const ArcMap::FItem& T : Q.Items)
		{
			if (!Inside(T.X, T.Y)) continue;
			if (!std::strcmp(T.Name, "western_palissade"))
			{
				const float A = (T.Yaw - 90.f) * 0.0174533f, L = 150.f * T.SX;
				B.Line({ T.X - std::cos(A) * L, T.Y - std::sin(A) * L }, { T.X + std::cos(A) * L, T.Y + std::sin(A) * L }, (Pass ? 0.7f : 1.9f) * Big, Pass ? FColor{ 0xC9, 0x8F, 0x57 } : Ink, 1.f, Pass ? 0.f : 0.7f);
				continue;
			}
			if (!std::strcmp(T.Name, "tombe"))
			{
				const FColor C = Pass ? FColor{ 0xD6, 0xD3, 0xD0 } : Ink;
				B.Line({ T.X - 70, T.Y }, { T.X + 90, T.Y }, (Pass ? 1.f : 2.2f) * Big, C); B.Line({ T.X + 30, T.Y - 60 }, { T.X + 30, T.Y + 60 }, (Pass ? 1.f : 2.2f) * Big, C);
				continue;
			}
			for (const FBit& D : Bits)
			{
				if (std::strncmp(T.Name, D.Start, std::strlen(D.Start))) continue;
				if (D.Rad > 0) B.Disc(T.X, T.Y, D.Rad * T.SX * B.K + (Pass ? -0.3f : 1.f) * Big, Pass ? D.C : Ink, Pass ? 1.f : 0.85f);
				break;
			}
		}

		// ----- Les rivières : l'eau, un reflet au milieu ; elles s'arrêtent au bord de la carte -----
		for (int Pass = 0; Pass < 3; ++Pass) for (const ArcMap::FRiver& R : M.Rivers) for (size_t k = 1; k < R.Line.size(); ++k)
		{
			const FPt From = R.Line[k - 1], To = R.Line[k];
			const int Num = std::max(1, int(std::hypot(To.X - From.X, To.Y - From.Y) / 150.f + 0.5f));
			for (int i = 0; i < Num; ++i)
			{
				auto On = [&](float T) { return FPt{ From.X + (To.X - From.X) * T / Num, From.Y + (To.Y - From.Y) * T / Num }; };
				const FPt P0 = On(float(i)), P1 = On(float(i + 1));
				if (!Inside(P0.X, P0.Y) || !Inside(P1.X, P1.Y) || (Pass == 2 && (i + int(k)) % 3 == 0)) continue;
				B.Line(P0, P1, Pass == 2 ? 0.22f * R.Half * B.K : R.Half * B.K + (Pass ? 0.f : 2.2f * Big), Pass == 0 ? Ink : Pass == 1 ? FColor{ 0x58, 0xAE, 0xD0 } : FColor{ 0x9C, 0xD8, 0xE8 }, 1.f, Pass == 0 ? 0.7f : 0.f);
			}
		}

		// ----- Le ravin, et ses ponts -----
		for (int Pass = 0; Pass < 3; ++Pass) for (const ArcMap::FWall& W : M.Gulfs)
		{
			const float Half = (W.T - 52.f) * B.K;
			B.Line(W.A, W.B, Half + (Pass == 0 ? 2.5f : Pass == 1 ? 0.f : -4.f) * Big, Pass == 0 ? Ink : Pass == 1 ? FColor{ 0x8E, 0x4B, 0x35 } : FColor{ 0x5A, 0x2E, 0x2C }, 1.f, Pass == 0 ? 0.9f : 0.f);
		}
		for (const ArcMap::FPassage& P : M.Passages)
		{
			if (P.Kind != ArcMap::EPassage::Pont || !P.bOpen) continue;
			const float L = std::hypot(P.B.X - P.A.X, P.B.Y - P.A.Y);
			const FPt D{ (P.B.X - P.A.X) / L * P.Half, (P.B.Y - P.A.Y) / L * P.Half };
			const std::vector<FPt> Deck{ { P.A.X - D.Y, P.A.Y + D.X }, { P.B.X - D.Y, P.B.Y + D.X }, { P.B.X + D.Y, P.B.Y - D.X }, { P.A.X + D.Y, P.A.Y - D.X } };
			B.Poly(Deck, 2.f * Big, Ink); B.Poly(Deck, 0.f, { 0xE0, 0xA8, 0x68 });
			for (int k = 1; k < 6; ++k) { const float T = k / 6.f, X = P.A.X + (P.B.X - P.A.X) * T, Y = P.A.Y + (P.B.Y - P.A.Y) * T; B.Line({ X - D.Y, Y + D.X }, { X + D.Y, Y - D.X }, 0.6f * Big, Ink); }
		}

		// ----- Les bâtiments : leur ombre, puis deux pans de toit à la couleur de leur genre -----
		for (const ArcMap::FHouse& H : M.Houses)
		{
			if (Hidden(H.Id) || !H.Front[0]) continue; // une cave non plus
			const float W = H.Wide / 2, D = H.Deep;
			const std::vector<FPt> All{ ArcOuest::At(H, -W, 0), ArcOuest::At(H, W, 0), ArcOuest::At(H, W, D), ArcOuest::At(H, -W, D) };
			const std::vector<FPt> Back{ ArcOuest::At(H, -W, D / 2), ArcOuest::At(H, W, D / 2), All[2], All[3] };
			const std::vector<FPt> Porch{ ArcOuest::At(H, -W, -170), ArcOuest::At(H, W, -170), All[1], All[0] };
			const FColor Roof = KindOfHouse(H.Front).Roof;
			B.Poly(All, 1.f, { 0x5B, 0x35, 0x2C }, 0.45f, 0.f, 4.f * Big, 5.f * Big);
			B.Poly(Porch, 1.2f * Big, Ink); B.Poly(Porch, 0.f, { 0xC9, 0x8F, 0x57 });
			B.Poly(All, 1.9f * Big, Ink, 1.f, 1.f); B.Poly(All, 0.f, Roof); B.Poly(Back, 0.f, Darker(Roof, 0.76f));
			B.Line(Back[0], Back[1], 0.8f * Big, Ink);
			for (int k = 1; k < 5; ++k) { const float U = -W + 2 * W * k / 5; B.Line(ArcOuest::At(H, U, 40), ArcOuest::At(H, U, D / 2 - 60), 0.5f * Big, Ink, 0.35f); }
		}
	}

	void PaintRooms(const std::vector<FBox>& Boxes, const FView& V, int N, std::vector<unsigned char>& Out)
	{
		static const FColor Of[6] = { { 0xE8, 0xC9, 0x93 }, { 0x6F, 0xB2, 0xC9 }, { 0xD0, 0x9A, 0x5F }, { 0x8F, 0xA8, 0x5C }, { 0xB9, 0x7E, 0x4A }, { 0x6A, 0x58, 0x66 } };
		FBrush B(Out, V, N);
		std::vector<unsigned char> Zone(size_t(N) * N, 9);
		for (const FBox& R : Boxes)
		{
			const int I0 = std::max(0, int(B.Px(R.Y0) + 0.5f)), I1 = std::min(N, int(B.Px(R.Y1) + 0.5f)), J0 = std::max(0, int(B.Py(R.X1) + 0.5f)), J1 = std::min(N, int(B.Py(R.X0) + 0.5f));
			for (int j = J0; j < J1; ++j) for (int i = I0; i < I1; ++i) Zone[size_t(j) * N + i] = (unsigned char)std::min(5, std::max(0, R.Kind));
		}
		const float Big = N / 1024.f;
		for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i) { const int Z = Zone[size_t(j) * N + i]; B.Dot(i, j, Z == 9 ? Paper : Of[Z], 1.f); }
		for (int j = 0; j < N - 1; ++j) for (int i = 0; i < N - 1; ++i)
		{
			const unsigned char Z = Zone[size_t(j) * N + i], R = Zone[size_t(j) * N + i + 1], D = Zone[size_t(j + 1) * N + i];
			if (Z == R && Z == D) continue;
			const bool bEdge = Z == 9 || R == 9 || D == 9;
			B.Disc(V.X0 + (1.f - (j + 1.f) / N) * V.Side, V.Y0 + (i + 1.f) / N * V.Side, (bEdge ? 2.6f : 1.4f) * Big, Ink);
		}
	}

	void Veil(const std::vector<unsigned char>& Paint, const FView& V, const FSeen& Seen, int N, std::vector<unsigned char>& Out)
	{
		Out.resize(Paint.size());
		const unsigned char Page[3] = { Paper.B, Paper.G, Paper.R }, Lead[3] = { 0x8E, 0xA6, 0xB8 };
		// ce qui est lent se calcule un point sur quatre
		constexpr int Skip = 4;
		const int G = N / Skip + 2;
		std::vector<float> Lit(size_t(G) * G);
		for (int j = 0; j < G; ++j) for (int i = 0; i < G; ++i)
		{
			const float X = V.X0 + (1.f - (j * Skip + 0.5f) / N) * V.Side, Y = V.Y0 + (i * Skip + 0.5f) / N * V.Side;
			Lit[size_t(j) * G + i] = Seen.Soft(X, Y) + 0.16f * Wobble(X * 2.f, Y * 2.f);
		}
		for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i)
		{
			const size_t K = (size_t(j) * N + i) * 4;
			const float* L = &Lit[size_t(j / Skip) * G + i / Skip];
			const float A = float(i % Skip) / Skip, B = float(j % Skip) / Skip, Soft = (L[0] * (1 - A) + L[1] * A) * (1 - B) + (L[G] * (1 - A) + L[G + 1] * A) * B;
			const float S = std::min(1.f, std::max(0.f, (Soft - 0.42f) / 0.10f));
			// au bord de ce qui est colorié, un liseré plus sombre, comme de la peinture qui a séché
			const bool bBlank = Paint[K] == Page[0] && Paint[K + 1] == Page[1] && Paint[K + 2] == Page[2];
			const float Rim = 1.f - 0.22f * (S > 0.f && S < 1.f && !bBlank ? 1.f : 0.f), Pen = Paint[K + 3] / 255.f * 0.75f;
			for (size_t c = 0; c < 3; ++c)
			{
				const float Faint = Page[c] + (Lead[c] - Page[c]) * Pen;
				Out[K + c] = (unsigned char)((Faint + (Paint[K + c] - Faint) * S) * Rim + 0.5f);
			}
			Out[K + 3] = 255;
		}
	}

	// ------------------------------------------------------------------------------------------------
	// La page
	// ------------------------------------------------------------------------------------------------

	static int Letters(const std::string& S) { int K = 0; for (char C : S) K += (C & 0xC0) != 0x80; return K; }

	std::vector<FDraw> Draw(const FPage& P)
	{
		std::vector<FDraw> Out;
		auto Rect = [&](float X, float Y, float W, float H, FColor C) { FDraw D; D.X = X; D.Y = Y; D.W = W; D.H = H; D.C = C; Out.push_back(D); };
		auto Sheet = [&](float X, float Y, float W, float H, FColor C, float L) { Rect(X - L, Y - L, W + 2 * L, H + 2 * L, Ink); Rect(X, Y, W, H, C); };
		auto Text = [&](const std::string& S, float X, float Y, float Px, FColor C, float Align, float W, bool bInk = false) { FDraw D; D.What = FDraw::Text; D.X = X; D.Y = Y; D.W = W; D.H = Px; D.C = C; D.S = S; D.Align = Align; D.bInk = bInk; Out.push_back(D); };
		auto Words = [&](const std::string& S, float X, float Y, float Px, FColor C, float W, int Lines) { FDraw D; D.What = FDraw::Words; D.X = X; D.Y = Y; D.W = W; D.H = Px; D.C = C; D.S = S; D.Index = Lines; Out.push_back(D); };
		auto Icon = [&](const std::string& S, float X, float Y, float W) { FDraw D; D.What = FDraw::Icon; D.X = X; D.Y = Y; D.W = D.H = W; D.S = S; D.C = Red; Out.push_back(D); };
		auto Line = [&](FPt A, FPt B, float Thick, FColor C) { FDraw D; D.What = FDraw::Line; D.X = A.X; D.Y = A.Y; D.W = B.X; D.H = B.Y; D.Align = Thick; D.C = C; Out.push_back(D); };

		constexpr float Edge = 22.f, Panel = 290.f;
		const bool bPanel = P.W - P.H > Panel - 60.f;
		const float S = bPanel ? P.H - 2 * Edge : std::min(P.W - 2 * Edge, P.H - 2 * Edge - 44.f);
		const float Mx = bPanel ? P.X + Edge : P.X + (P.W - S) / 2, My = P.Y + Edge;
		auto At = [&](const FPt& W) { return FPt{ Mx + P.View.U(W.Y) * S, My + P.View.V(W.X) * S }; };
		auto OnMap = [&](FPt& Q, float M) { Q.X = std::min(Mx + S - M, std::max(Mx + M, Q.X)); Q.Y = std::min(My + S - M, std::max(My + M, Q.Y)); };

		if (!P.bBare)
		{
			Sheet(P.X - 12, P.Y - 12, P.W + 24, P.H + 24, { 0xB5, 0x4A, 0x36 }, 5);
			Sheet(P.X, P.Y, P.W, P.H, Paper, 3);
		}
		Rect(Mx - 4, My - 4, S + 8, S + 8, Ink);
		{ FDraw D; D.What = FDraw::Map; D.X = Mx; D.Y = My; D.W = D.H = S; D.C = White; Out.push_back(D); }

		// ----- Où va chaque icône : à sa place, en s'écartant un peu de ses voisines -----
		const float Kz = S / 896.f, Main = 58.f * std::sqrt(Kz), Side2 = 44.f * std::sqrt(Kz), Px = std::max(20.f, 23.f * Kz);
		struct FPin { FPt O, Q; float W; };
		std::vector<FPin> Pins;
		for (size_t k = 0; k < P.Marks.size(); ++k) { const FPt Q = At(P.Marks[k].P); Pins.push_back({ Q, Q, !P.Known[k] ? Side2 * 0.8f : P.Marks[k].bMain ? Main : Side2 }); }
		for (int Turn = 0; Turn < 60; ++Turn)
		{
			for (size_t a = 0; a < Pins.size(); ++a) for (size_t b = a + 1; b < Pins.size(); ++b)
			{
				float Dx = Pins[b].Q.X - Pins[a].Q.X, Dy = Pins[b].Q.Y - Pins[a].Q.Y;
				const float D = std::hypot(Dx, Dy), Want = (Pins[a].W + Pins[b].W) * 0.5f + 3.f;
				if (D >= Want) continue;
				if (D < 0.5f) { Dx = 1; Dy = 0; } else { Dx /= D; Dy /= D; }
				const float Go = (Want - D) * 0.5f;
				Pins[a].Q.X -= Dx * Go; Pins[a].Q.Y -= Dy * Go; Pins[b].Q.X += Dx * Go; Pins[b].Q.Y += Dy * Go;
			}
			for (FPin& A : Pins) { A.Q.X += (A.O.X - A.Q.X) * 0.06f; A.Q.Y += (A.O.Y - A.Q.Y) * 0.06f; OnMap(A.Q, A.W * 0.5f + 2.f); }
		}

		// ----- Les noms : dessous, sinon à côté, sinon dessus ; jamais sur une icône ni sur un autre nom -----
		struct FZone { float X0, Y0, X1, Y1; bool Hits(const FZone& O) const { return X0 < O.X1 && O.X0 < X1 && Y0 < O.Y1 && O.Y0 < Y1; } };
		std::vector<FZone> Taken;
		for (const FPin& A : Pins) Taken.push_back({ A.Q.X - A.W * 0.46f, A.Q.Y - A.W * 0.46f, A.Q.X + A.W * 0.46f, A.Q.Y + A.W * 0.46f });
		// la place du héros aussi : c'est ce qu'on cherche en premier
		for (const FHero& H : P.Heroes) { FPt Q = At({ H.X, H.Y }); OnMap(Q, 20); Taken.push_back({ Q.X - 24, Q.Y - 27, Q.X + 24, Q.Y + 27 }); }
		const FZone Whole{ Mx + 4, My + 4, Mx + S - 4, My + S - 4 };
		auto Fits = [&](const FZone& Z) { return Z.X0 > Whole.X0 && Z.Y0 > Whole.Y0 && Z.X1 < Whole.X1 && Z.Y1 < Whole.Y1 && std::none_of(Taken.begin(), Taken.end(), [&](const FZone& O) { return O.Hits(Z); }); };
		struct FWord { std::string S; float X, Y, Px, W; };
		std::vector<FWord> Names;
		std::vector<std::string> Written, OnIt; // OnIt : écrit sur la carte ; les autres iront dans la colonne de droite
		for (size_t k = 0; k < P.Marks.size(); ++k)
		{
			const FMark& M = P.Marks[k];
			if (!P.Known[k] || !M.bMain || M.Name.empty()) continue;
			const float R = Pins[k].W * 0.5f;
			const FPt Q = Pins[k].Q;
			bool bDone = false;
			// de plus en plus loin, puis un peu plus petit
			for (int Try = 0; Try < 6 && !bDone; ++Try)
			{
				const float High = Px * (Try < 3 ? 1.f : 0.86f), W = Letters(M.Name) * High * 0.5f + 10.f, Off = R + (Try % 3) * 9.f;
				const FPt Tries[] = { { 0, Off + High * 0.55f }, { Off + W * 0.5f + 5, 0 }, { -Off - W * 0.5f - 5, 0 }, { 0, -Off - High * 0.55f }, { W * 0.35f, Off + High * 0.55f }, { -W * 0.35f, Off + High * 0.55f }, { W * 0.35f, -Off - High * 0.55f }, { -W * 0.35f, -Off - High * 0.55f } };
				for (const FPt& T : Tries)
				{
					const float Cx = std::min(Whole.X1 - W * 0.5f - 2, std::max(Whole.X0 + W * 0.5f + 2, Q.X + T.X)), Cy = Q.Y + T.Y;
					const FZone Z{ Cx - W * 0.5f, Cy - High * 0.6f, Cx + W * 0.5f, Cy + High * 0.6f };
					if (!Fits(Z)) continue;
					Taken.push_back(Z);
					Names.push_back({ M.Name, Cx, Cy, High, W });
					OnIt.push_back(M.Name);
					bDone = true;
					break;
				}
			}
			Written.push_back(M.Name);
		}
		// le nom des quartiers, là où il reste de la place ; pas « L'église » deux fois
		for (const FArea& A : P.Areas)
		{
			if (Contains(Written, A.Name)) continue;
			const float Wp = 21.f * std::max(0.9f, Kz), W = Letters(A.Name) * Wp * 0.56f + 8.f;
			FPt Best{};
			float Far = 1e9f;
			for (int i = 0; i <= 10; ++i) for (int j = 0; j <= 10; ++j)
			{
				const FPt T = At({ A.Box.X0 + (A.Box.X1 - A.Box.X0) * (0.1f + 0.08f * i), A.Box.Y0 + (A.Box.Y1 - A.Box.Y0) * (0.2f + 0.06f * j) }), Mid = At(A.Mid);
				const float D = std::hypot(T.X - Mid.X, T.Y - Mid.Y);
				if (D < Far && Fits({ T.X - W * 0.5f, T.Y - Wp * 0.6f, T.X + W * 0.5f, T.Y + Wp * 0.6f })) { Far = D; Best = T; }
			}
			if (Far > 1e8f) continue;
			Taken.push_back({ Best.X - W * 0.5f, Best.Y - Wp * 0.6f, Best.X + W * 0.5f, Best.Y + Wp * 0.6f });
			if (P.Seen && P.Seen->Has(P.View.X0 + (1.f - (Best.Y - My) / S) * P.View.Side, P.View.Y0 + (Best.X - Mx) / S * P.View.Side)) Names.push_back({ A.Name, Best.X, Best.Y, -Wp, W });
			else Text(A.Name, Best.X, Best.Y, Wp, Brown, 0.5f, 0);
		}

		// ----- Le chemin à suivre -----
		const FHero* Me = nullptr;
		for (const FHero& H : P.Heroes) if (H.bMe) Me = &H;
		auto Dashes = [&](FPt To, FColor C, float Stop)
		{
			if (!Me) return;
			const FPt A = At({ Me->X, Me->Y });
			const float L = std::hypot(To.X - A.X, To.Y - A.Y);
			for (float T = 26; T < L - Stop; T += 20)
			{
				const float E = std::min(L - Stop, T + 11);
				const FPt F{ A.X + (To.X - A.X) * T / L, A.Y + (To.Y - A.Y) * T / L }, G{ A.X + (To.X - A.X) * E / L, A.Y + (To.Y - A.Y) * E / L };
				Line(F, G, 8, White); Line(F, G, 4.5f, C);
			}
		};
		FPt Goal = At(P.Aim);
		OnMap(Goal, 20);
		if (P.bWay) Dashes(At(P.Way), { 0x2E, 0x62, 0x9C }, 18.f);
		const bool bCross = std::any_of(P.Crosses.begin(), P.Crosses.end(), [&P](const FPt& C) { return std::hypot(C.X - P.Aim.X, C.Y - P.Aim.Y) < 1.f; });
		if (P.bAim) Dashes(Goal, Red, bCross ? 44.f : 18.f);

		// ----- Les icônes, puis les noms par-dessus -----
		for (size_t k = 0; k < Pins.size(); ++k) Icon(P.Known[k] ? P.Marks[k].Icon : "inconnu", Pins[k].Q.X, Pins[k].Q.Y, Pins[k].W);
		for (const FPt& F : P.Foes) { FPt Q = At(F); OnMap(Q, 6); Icon("ennemi", Q.X, Q.Y, 20); }
		for (const FPt& F : P.Askers) { FPt Q = At(F); OnMap(Q, 20); Icon("demande", Q.X, Q.Y - 14, 38); }
		if (P.bAim && !bCross) Icon("quete", Goal.X, Goal.Y - 16, 46);
		// une zone en pointillés, et un X au crayon rouge
		for (const FPt& C : P.Crosses)
		{
			FPt Q = At(C);
			OnMap(Q, 34);
			constexpr int Parts = 14;
			constexpr float Turn = 6.2831853f / Parts, Zone = 34.f, Arm = 12.f;
			for (int Pass = 0; Pass < 2; ++Pass)
			{
				const float Thick = Pass ? 4.5f : 8.5f;
				const FColor K = Pass ? Red : White;
				for (int i = 0; i < Parts; ++i)
				{
					const float A = Turn * float(i), B = A + Turn * 0.6f;
					Line({ Q.X + Zone * std::cos(A), Q.Y + Zone * std::sin(A) }, { Q.X + Zone * std::cos(B), Q.Y + Zone * std::sin(B) }, Thick, K);
				}
				Line({ Q.X - Arm, Q.Y - Arm }, { Q.X + Arm, Q.Y + Arm }, Thick + 2.f, K);
				Line({ Q.X + Arm, Q.Y - Arm }, { Q.X - Arm, Q.Y + Arm }, Thick + 2.f, K);
			}
		}
		// à l'encre sur une étiquette de papier : lisible sur le sol peint comme sur la page encore blanche
		for (const FWord& N : Names)
		{
			const float High = std::fabs(N.Px) * 1.2f;
			Sheet(N.X - N.W * 0.5f, N.Y - High * 0.5f, N.W, High, Paper, 1.5f);
			Text(N.S, N.X, N.Y, std::fabs(N.Px), N.Px < 0 ? Brown : Ink, 0.5f, N.W - 6); // un quartier : en brun
		}
		for (int Pass = 0; Pass < 2; ++Pass) for (size_t k = 0; k < P.Heroes.size(); ++k)
		{
			const FHero& H = P.Heroes[k];
			if (H.bMe != (Pass == 1)) continue; // le sien par-dessus les autres
			FPt Q = At({ H.X, H.Y });
			OnMap(Q, 22);
			if (H.bMe && !H.bDown)
			{
				// une flèche, du côté où il regarde
				const FPt D{ H.DirY, -H.DirX }, T{ Q.X + D.X * 42, Q.Y + D.Y * 42 }, L{ Q.X + D.X * 27 - D.Y * 13, Q.Y + D.Y * 27 + D.X * 13 }, R{ Q.X + D.X * 27 + D.Y * 13, Q.Y + D.Y * 27 - D.X * 13 };
				for (int In = 0; In < 2; ++In) for (const auto& E : { std::pair{ L, T }, std::pair{ R, T }, std::pair{ L, R } }) Line(E.first, E.second, In ? 8.f : 15.f, In ? H.C : Ink);
			}
			FDraw F; F.What = FDraw::Face; F.X = Q.X; F.Y = Q.Y; F.W = F.H = H.bMe ? 42.f : 34.f; F.C = H.C; F.Index = int(k); if (H.bDown) F.C.A = 110;
			Out.push_back(F);
		}

		// ----- À droite : où l'on est, la quête suivie, ce que veulent dire les signes -----
		if (!bPanel)
		{
			Text(P.Here, Mx + 4, My + S + Edge + 16, 24, Ink, 0, S * 0.6f);
			Text(P.CloseKey + " : fermer", Mx + S - 4, My + S + Edge + 16, 20, Brown, 1, S * 0.38f);
			return Out;
		}
		const float X = Mx + S + 28, W = P.X + P.W - 22 - X;
		float Y = My + 22;
		Text(P.Title, X, Y, 38, Ink, 0, W);
		Y += 48;
		if (!P.Here.empty())
		{
			Text("Tu es ici", X, Y, 20, Brown, 0, W);
			Y += 29;
			Text(P.Here, X, Y, 28, Red, 0, W);
			Y += 34;
		}
		Rect(X, Y, W, 3, Shade);
		Y += 32;
		if (!P.Quest.empty())
		{
			Icon("quete", X + 17, Y, 36);
			Text(P.Quest, X + 42, Y, 24, Ink, 0, W - 42);
			Y += 32;
			Words(P.Task, X, Y, 21, Brown, W, 5);
			Y += std::min(5, 1 + int(Letters(P.Task) * 21 * 0.56f / W)) * 26 + 14;
			Rect(X, Y, W, 3, Shade);
			Y += 32;
		}
		auto Sign = [&](const char* Name, const char* What) { Icon(Name, X + 17, Y, 34); Text(What, X + 44, Y, 21, Ink, 0, W - 44); Y += 42; };
		if (!P.Askers.empty()) Sign("demande", "Quelqu'un a une quête");
		if (P.bMore) Sign("inconnu", "Pas encore visité");
		if (!P.Foes.empty()) Sign("ennemi", "Un ennemi tout près");
		// ce que veulent dire les icônes dont le nom n'est pas écrit sur la carte : jamais le même nom deux fois
		std::vector<std::string> Told;
		for (size_t k = 0; k < P.Marks.size() && Y < My + S - 90; ++k)
		{
			const FMark& M = P.Marks[k];
			if (!P.Known[k] || M.Name.empty() || Contains(OnIt, M.Name) || Contains(Told, M.Name)) continue;
			Told.push_back(M.Name);
			Sign(M.Icon.c_str(), M.Name.c_str());
		}
		const float Wide = Letters(P.CloseKey) > 2 ? 40.f : 26.f; // Échap : une touche large
		{ FDraw D; D.What = FDraw::Key; D.X = X + Wide; D.Y = My + S - 22; D.S = P.CloseKey; Out.push_back(D); }
		Text("Fermer", X + 2 * Wide + 10, My + S - 22, 23, Brown, 0, W - 2 * Wide - 10);
		return Out;
	}
}
