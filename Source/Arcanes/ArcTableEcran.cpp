// L'écran du tapis, sans Unreal : ce que font la souris et la manette, et ce qui se dessine. Voir ArcTableCore.h.
// Le héros est à genoux en bas, de dos ; ses affaires sont étalées devant lui. Il mène la pâte de loin, au bout de son pinceau.
#include "ArcTableCore.h"

#include <algorithm>
#include <cmath>

namespace ArcTable
{
	namespace
	{
		constexpr double Fine = .085, Rough = .13;
		constexpr int MostClay = 12, FirstClay = 5;
		constexpr double FrameX = 3.35, FrameLow = -1.75, FrameHigh = 6.35; // là où l'on dessine, repère de l'arme
		constexpr double MatPi = 3.14159265358979323846;
		constexpr const char* ClayNames[NumClay] = { "grise", "orange", "bleue", "jaune" };
		constexpr const char* ClayTitles[NumClay] = { "Pâte grise", "Pâte orange", "Pâte bleue", "Pâte jaune" };
		constexpr const char* ClaySays[NumClay] = { "", " : brûle", " : mouille", " : électrise" };
		constexpr const char* HandleTitles[4] = { "Petit manche", "Manche", "Long manche", "Ta main nue" };
		constexpr double PileX[NumClay] = { -7.75, -5.05, -7.75, -5.05 }, PileY[NumClay] = { 2.6, 2.6, .05, .05 };
		constexpr double HandleX[4] = { -7.9, -7.45, -6.85, -4.75 }, HandleY[4] = { -2.35, -3.15, -3.95, -3.05 };
		constexpr std::array<float, 4> White{ 1, 1, 1, 1 };

		using FTint = std::array<float, 3>;
		FTint Hex(int V)
		{
			const auto One = [](int B) { const float F = float(B) / 255.f; return F <= .04045f ? F / 12.92f : float(std::pow((F + .055f) / 1.055f, 2.4f)); };
			return { One(V >> 16 & 255), One(V >> 8 & 255), One(V & 255) };
		}
		std::array<float, 4> Solid(int V) { const FTint T = Hex(V); return { T[0], T[1], T[2], 1 }; }
		FTint Dim(const FTint& C, float K) { return { C[0] * K, C[1] * K, C[2] * K }; }
		const FTint& Ink() { static const FTint C = Hex(0x1A1210); return C; }
		const FTint& Wood() { static const FTint C = Hex(0x7A5136); return C; }

		/** Dessine à plat, du fond vers l'avant. */
		struct FBrush
		{
			std::vector<FFront::FV>& To;
			void Tri(double Ax, double Ay, double Bx, double By, double X, double Y, const FTint& C)
			{
				for (const auto& V : { FDotXY{ Ax, Ay }, FDotXY{ Bx, By }, FDotXY{ X, Y } }) To.push_back({ float(V.X), float(V.Y), C[0], C[1], C[2] });
			}
			struct FDotXY { double X, Y; };
			/** Forme bombée ou presque : un éventail depuis son milieu. */
			void Fan(const FPoints& P, const FTint& C)
			{
				double X = 0, Y = 0;
				for (const auto& V : P) { X += V[0]; Y += V[1]; }
				X /= double(P.size()); Y /= double(P.size());
				for (size_t I = 0; I < P.size(); ++I) { const auto &A = P[I], &B = P[(I + 1) % P.size()]; Tri(X, Y, A[0], A[1], B[0], B[1], C); }
			}
			void Oval(double X, double Y, double Rx, double Ry, const FTint& C, int N = 18)
			{
				for (int I = 0; I < N; ++I)
				{
					const double A = 2 * MatPi * I / N, B = 2 * MatPi * (I + 1) / N;
					Tri(X, Y, X + std::cos(A) * Rx, Y + std::sin(A) * Ry, X + std::cos(B) * Rx, Y + std::sin(B) * Ry, C);
				}
			}
			void Disc(double X, double Y, double R, const FTint& C, int N = 18) { Oval(X, Y, R, R, C, N); }
			void Bar(double Ax, double Ay, double Bx, double By, double R, const FTint& C, double R2 = -1)
			{
				if (R2 < 0) R2 = R;
				const double L = std::max(std::hypot(Bx - Ax, By - Ay), 1e-9), Nx = -(By - Ay) / L, Ny = (Bx - Ax) / L;
				Tri(Ax + Nx * R, Ay + Ny * R, Ax - Nx * R, Ay - Ny * R, Bx + Nx * R2, By + Ny * R2, C);
				Tri(Bx + Nx * R2, By + Ny * R2, Ax - Nx * R, Ay - Ny * R, Bx - Nx * R2, By - Ny * R2, C);
			}
			/** Un boudin à bouts ronds. */
			void Roll(double Ax, double Ay, double Bx, double By, double R, const FTint& C, int N = 12) { Bar(Ax, Ay, Bx, By, R, C); Disc(Ax, Ay, R, C, N); Disc(Bx, By, R, C, N); }
			void Way(const FPoints& P, double R, const FTint& C, int N = 8)
			{
				for (size_t I = 0; I < P.size(); ++I) { Disc(P[I][0], P[I][1], R, C, N); if (I) Bar(P[I - 1][0], P[I - 1][1], P[I][0], P[I][1], R, C); }
			}
			/** Une boule de pâte : trait noir, ombre, lumière. */
			void Ball(double X, double Y, double R, const FTint& C, double Edge = .055)
			{
				Disc(X, Y, R + Edge, Ink());
				Disc(X, Y, R, Dim(C, .62f));
				Disc(X - R * .10, Y + R * .11, R * .85, C);
			}
			void Ring(double X, double Y, double R, double Thick, const FTint& C, int N = 28)
			{
				for (int I = 0; I < N; ++I)
				{
					const double A = 2 * MatPi * I / N, B = 2 * MatPi * (I + 1) / N;
					Bar(X + std::cos(A) * R, Y + std::sin(A) * R, X + std::cos(B) * R, Y + std::sin(B) * R, Thick, C);
				}
			}
			/** Une couture, tout le long d'un contour. */
			void Stitch(const FPoints& P, const FTint& C, double Pace = .34, double Long = .19, double R = .03)
			{
				double T = 0;
				for (size_t I = 0; I < P.size(); ++I)
				{
					const auto &A = P[I], &B = P[(I + 1) % P.size()];
					const double L = std::hypot(B[0] - A[0], B[1] - A[1]);
					if (L < 1e-9) continue;
					for (; T < L; T += Pace)
					{
						const double E = std::min(T + Long, L);
						Bar(A[0] + (B[0] - A[0]) * T / L, A[1] + (B[1] - A[1]) * T / L, A[0] + (B[0] - A[0]) * E / L, A[1] + (B[1] - A[1]) * E / L, R, C);
					}
					T -= L;
				}
			}
		};
		/** Rectangle aux coins ronds, tourné de A autour de son milieu. */
		FPoints Plate(double X, double Y, double W, double H, double Round, double A = 0)
		{
			FPoints P;
			for (int Q = 0; Q < 4; ++Q) for (int I = 0; I <= 5; ++I)
			{
				const double T = MatPi / 2 * (Q + I / 5.), Kx = (Q == 0 || Q == 3 ? 1 : -1) * (W / 2 - Round) + std::cos(T) * Round, Ky = (Q < 2 ? 1 : -1) * (H / 2 - Round) + std::sin(T) * Round;
				P.push_back({ X + Kx * std::cos(A) - Ky * std::sin(A), Y + Kx * std::sin(A) + Ky * std::cos(A) });
			}
			return P;
		}
		double Ease(double T) { T = Clip(T, 0., 1.); return T * T * (3 - 2 * T); }
		/** La couleur des mains de chaque héros. */
		FTint HandTint(const std::string& Class)
		{
			return Class == "guerrier" || Class == "archer" ? Hex(0x8A5A3C) : Class == "mage" ? Hex(0x6753C1) : Class == "necromancien" ? Hex(0xD7C7A6) : Class == "pistolero" ? Hex(0x8F5538) : Hex(0xF8EBD0);
		}
	}

	// ------------------------------------------------------------------------------------------------
	// Ouvrir, ranger ses armes
	// ------------------------------------------------------------------------------------------------

	void FTable::Open(const std::string& InClass, const std::vector<FWeapon>& InMine, const std::array<int, NumClay>& InHave, int Now, bool bInFirst, const std::string& InClosed)
	{
		*this = FTable();
		Class = InClass;
		Closed = InClosed;
		bFirst = bInFirst;
		Total = InHave;
		for (size_t I = 0; I < std::min<size_t>(InMine.size(), Slots); ++I) Mine[I] = InMine[I];
		if (bFirst) Total.fill(-1); // la pâte est fournie
		for (size_t C = 0; C < NumClay; ++C) if (Total[C] >= 0) for (const FWeapon& W : Mine) Total[C] += Clay(W.Ps)[C];
		Was = Now >= 0 && Now < Slots && !Mine[size_t(Now)].Ps.empty() ? Now : -1;

		for (int C = 0; C < NumClay; ++C) Objects.push_back({ PileX[C], PileY[C], 1.25, 1.15, EAct::Clay, C });
		for (int T = 0; T < 3; ++T) Objects.push_back({ HandleX[T], HandleY[T], Length(Handle(T)) * .36 + .25, .36, EAct::Handle, T });
		Objects.push_back({ HandleX[3], HandleY[3], .8, .85, EAct::Handle, 3 });
		Objects.push_back({ 5.15, -3.45, .8, 1., EAct::Mirror, 0 });
		if (!bFirst)
		{
			for (int I = 0; I < Slots; ++I) Objects.push_back({ 5.05 + (I % 3) * 1.62, I < 3 ? 1.95 : -.75, .76, 1.3, EAct::Weapon, I });
			Objects.push_back({ 7.85, -3.45, 1.15, 1.1, EAct::Book, 0 });
		}
		ShelfOld.fill(true);
		BuildMat();
		Load(bFirst ? -1 : Was);
		Fx = Cx; Fy = Cy;
		if (!Closed.empty()) Say(Closed, 6);
	}

	namespace
	{
		constexpr double RelicY = 4.02;
		double RelicX(int I) { return 5.05 + I * 1.62; }
		constexpr const char* RelicNames[FTable::Relics] = { "L'oreille de pierre", "L'œil de pierre", "La bouche de pierre" };
	}

	void FTable::SetRelics(const std::array<ERelic, Relics>& In)
	{
		Relic = In;
		Objects.erase(std::remove_if(Objects.begin(), Objects.end(), [](const FObject& O) { return O.Act == EAct::Relic; }), Objects.end());
		for (int I = 0; I < Relics; ++I) if (Relic[size_t(I)] != ERelic::None) Objects.push_back({ RelicX(I), RelicY, .72, .6, EAct::Relic, I });
		BuildRelics();
	}

	/** Chaque morceau est dessiné entier, puis coupé en deux par une cassure ; une moitié qui manque laisse son ombre. */
	void FTable::BuildRelics()
	{
		Bits = FFront();
		using FV = FFront::FV;
		const auto Draw = [](int I, FBrush& B, bool bShade)
		{
			const FTint Edge = bShade ? Hex(0xD3BC87) : Ink(), Rock = bShade ? Edge : Hex(0xD99A62), Deep = bShade ? Edge : Hex(0x9A5638), White1 = bShade ? Edge : Hex(0xFFF3DA), Dark = bShade ? Edge : Hex(0x3F8F86);
			if (I == 0)
			{
				B.Oval(0, 0, .40, .54, Edge, 26); B.Oval(0, 0, .345, .485, Rock, 26);
				B.Way({ { -.12, .22 }, { .06, .30 }, { .17, .12 }, { .08, -.08 }, { -.04, -.20 } }, .05, Deep, 8);
			}
			else if (I == 1)
			{
				B.Oval(0, 0, .58, .40, Edge, 26); B.Oval(0, 0, .525, .345, White1, 26);
				B.Disc(0, 0, .22, Edge, 22); B.Disc(0, 0, .175, Dark, 22); B.Disc(0, 0, .08, bShade ? Edge : Ink(), 14);
			}
			else
			{
				B.Oval(0, 0, .60, .34, Edge, 26); B.Oval(0, 0, .545, .285, bShade ? Edge : Hex(0xA4483A), 26); B.Oval(0, -.02, .40, .13, bShade ? Edge : Hex(0x2B1A20), 24);
				for (int K = -1; K <= 1; ++K) B.Bar(K * .2 - .07, .06, K * .2 + .07, .06, .045, White1);
			}
		};
		// garde ce qui est d'un côté de la cassure, puis l'écarte de Gap
		const auto Keep = [this](const std::vector<FV>& In, int I, int S, double Gap)
		{
			const auto Side = [S](const FV& P) { return S * (double(P.X) - .09 * std::sin(double(P.Y) * 11)); };
			for (size_t K = 0; K + 2 < In.size(); K += 3)
			{
				std::vector<FV> Poly;
				for (size_t V = 0; V < 3; ++V)
				{
					const FV &A = In[K + V], &B = In[K + (V + 1) % 3];
					const double Da = Side(A), Db = Side(B);
					if (Da >= 0) Poly.push_back(A);
					if ((Da >= 0) != (Db >= 0)) { const float T = float(Da / (Da - Db)); Poly.push_back({ A.X + (B.X - A.X) * T, A.Y + (B.Y - A.Y) * T, A.R, A.G, A.B }); }
				}
				for (size_t V = 1; V + 1 < Poly.size(); ++V) for (const FV& P : { Poly[0], Poly[V], Poly[V + 1] }) Bits.Paint.push_back({ float(P.X + S * Gap + RelicX(I)), float(P.Y + RelicY), P.R, P.G, P.B });
			}
		};
		for (int I = 0; I < Relics; ++I)
		{
			const ERelic R = Relic[size_t(I)];
			if (R == ERelic::None) continue;
			FFront Full, Shade;
			{ FBrush B{ Full.Paint }; Draw(I, B, false); }
			{ FBrush B{ Shade.Paint }; Draw(I, B, true); }
			const double Gap = R != ERelic::Whole ? .10 : Gluing == I ? .10 * (1 - Ease(GlueT)) : 0;
			for (const int S : { -1, 1 })
			{
				const bool bHas = R == ERelic::Both || R == ERelic::Whole || (R == ERelic::First) == (S < 0);
				Keep(bHas ? Full.Paint : Shade.Paint, I, S, Gap);
			}
		}
	}

	void FTable::Load(int I)
	{
		At = I;
		bInk = false;
		Moving = -1;
		Undos.clear();
		Forced = Rien;
		Arme = At >= 0 ? Mine[size_t(At)].Ps : FPieces{ Handle(0) };
		bTouched = false;
		Change();
		if (At >= 0 && Guess.Form != Mine[size_t(At)].Form) Forced = Mine[size_t(At)].Form;
		ShelfOld.fill(true);
	}
	void FTable::Fresh() { Load(-1); }

	/** L'arme du milieu retourne à sa place toute seule. Faux : plus de place. */
	bool FTable::Store()
	{
		if (IsBare() || Form() == Rien)
		{
			if (At >= 0 && bTouched) { Mine[size_t(At)] = FWeapon(); New[size_t(At)] = false; } // défaite : sa place se libère
			return true;
		}
		if (At < 0)
		{
			for (int I = 0; I < Slots && At < 0; ++I) if (Mine[size_t(I)].Ps.empty()) At = I;
			if (At < 0) { Say("Six armes, ton tapis est plein. Défais-en une."); return false; }
			bTouched = true;
		}
		if (!bTouched && Mine[size_t(At)].Form == Form()) return true;
		Mine[size_t(At)] = { Arme, Form() };
		New[size_t(At)] = true;
		return true;
	}

	void FTable::PickWeapon(int I)
	{
		if (I < 0 || I >= Slots || Shut()) return;
		DropClay();
		if (I == At) { if (IsBare() || Store()) Fresh(); return; } // il la repose
		const bool bEmpty = Mine[size_t(I)].Ps.empty();
		if (bEmpty && IsBare()) return;
		if (bEmpty && At < 0) { At = I; bTouched = true; }
		if (!Store()) return;
		if (bEmpty) Fresh();
		else { Load(I); Fuse = .5; }
	}

	std::vector<FTable::FKept> FTable::Keep(int& OutHeld)
	{
		DropClay();
		OutHeld = -1;
		if (Closed.empty()) Store();
		const int Take = At >= 0 && !Mine[size_t(At)].Ps.empty() ? At : Was;
		std::vector<FKept> O;
		for (int I = 0; I < Slots; ++I)
		{
			if (Mine[size_t(I)].Ps.empty()) continue;
			if (I == Take) OutHeld = int(O.size());
			O.push_back({ Mine[size_t(I)], New[size_t(I)] });
		}
		return O;
	}

	std::array<int, NumClay> FTable::Rest() const
	{
		std::array<int, NumClay> O = Total;
		for (int I = 0; I < Slots; ++I) for (size_t C = 0; C < NumClay; ++C) if (Total[C] >= 0) O[C] -= Clay(Mine[size_t(I)].Ps)[C];
		return O;
	}

	int FTable::Budget() const { return bFirst ? FirstClay : MostClay; }
	int FTable::Left(int C) const
	{
		if (C < 0 || C >= NumClay) return 0;
		if (Total[size_t(C)] < 0) return Budget() - Cost(Arme);
		int N = Total[size_t(C)] - Clay(Arme)[size_t(C)];
		for (int I = 0; I < Slots; ++I) if (I != At) N -= Clay(Mine[size_t(I)].Ps)[size_t(C)];
		return N;
	}
	/** Ce qu'il peut encore étaler de cette couleur, sans arrondir : la fin d'une boule entamée compte. */
	double FTable::Room(int C) const
	{
		const std::array<int, NumClay> Mix = Clay(Arme);
		double Used = 0;
		for (const FPiece& P : Arme) if (P.C == C) Used += Balls(P);
		int Most = Budget() - Cost(Arme);
		if (Total[size_t(C)] >= 0) Most = std::min(Most, Left(C));
		return double(Mix[size_t(C)] + Most) + .08 - Used;
	}

	bool FTable::Shut()
	{
		if (Closed.empty()) return false;
		Say(Closed, 4);
		return true;
	}

	void FTable::Remember() { Undos.push_back(Arme); if (Undos.size() > 60) Undos.erase(Undos.begin()); bTouched = true; }
	void FTable::Change()
	{
		Hold(Arme);
		Guess = Recognize(Arme, Class);
		if (Forced != Rien)
		{
			const std::vector<int> N = Names();
			if (std::find(N.begin(), N.end(), Forced) == N.end()) Forced = Rien;
		}
		bSkinOld = bHeapsOld = true;
	}

	int FTable::Form() const { return Guess.Form == Rien ? int(Rien) : Forced != Rien ? Forced : Guess.Form; }

	std::vector<int> FTable::Names() const
	{
		std::vector<int> N;
		if (Guess.Form == Rien) return N;
		N.push_back(Guess.Form);
		const double Best = Guess.All.empty() ? 0 : Guess.All[0].second;
		for (size_t I = 0; I < Guess.All.size() && N.size() < 4; ++I)
		{
			const auto& [F, S] = Guess.All[I];
			if (F == Guess.Form || F == Poings) continue;
			if (F == Pioche || S < std::max(Best, .45) * 1.35) N.push_back(F);
		}
		return N;
	}

	// ------------------------------------------------------------------------------------------------
	// Viser
	// ------------------------------------------------------------------------------------------------

	void FTable::Point(double X, double Y)
	{
		Px = X; Py = Y;
		Cx = Clip((X - Wide / 2) / Scale, -10.5, 10.5);
		Cy = Clip((540 - Y) / Scale - .75, -7.6, 6.6);
		if (bInk) Extend();
	}
	void FTable::Nudge(double Dx, double Dy)
	{
		if (Dx == 0 && Dy == 0) return;
		const double K = bInk ? .55 : 1; // plus posé quand il dessine
		Cx = Clip(Cx + Dx * K, -9.3, 9.3);
		Cy = Clip(Cy + Dy * K, -4.6, 4.2);
		if (bInk) Extend();
	}
	void FTable::Jump(int Dx, int Dy)
	{
		if (bInk || Moving >= 0) return;
		double Best = 1e9, X = Cx, Y = Cy;
		const auto Try = [&](double Ox, double Oy)
		{
			const double Ax = Ox - Cx, Ay = Oy - Cy, Along = Ax * Dx + Ay * Dy, Side = std::abs(Ax * Dy) + std::abs(Ay * Dx);
			if (Along < .35 || Side > Along * 2.2) return;
			if (Along + Side * 2 < Best) { Best = Along + Side * 2; X = Ox; Y = Oy; }
		};
		for (const FObject& O : Objects) Try(O.X, O.Y);
		Try(0, HandY + Length(Arme[0]) * .8); // le haut du bois
		Cx = X; Cy = Y;
	}

	int FTable::Over() const
	{
		int B = -1;
		double M = 1;
		for (size_t I = 0; I < Objects.size(); ++I)
		{
			const FObject& O = Objects[I];
			const double Ax = std::abs(Cx - O.X) / O.Rx, Ay = std::abs(Cy - O.Y) / O.Ry, D = O.Act == EAct::Handle || O.Act == EAct::Weapon ? std::max(Ax, Ay) : std::hypot(Ax, Ay);
			if (D < M) { M = D; B = int(I); }
		}
		return B;
	}
	bool FTable::InFrame() const { return std::abs(Cx) <= FrameX + .05 && Cy >= HandY + FrameLow - .05 && Cy <= HandY + FrameHigh + .05; }
	std::array<double, 2> FTable::Here() const { return { Clip(Cx, -FrameX, FrameX), Clip(Cy - HandY, FrameLow, FrameHigh) }; }
	int FTable::Under() const
	{
		const auto [X, Y] = Here();
		for (size_t I = Arme.size(); I-- > 0;) if (Sd(Arme[I], X, Y) < .14) return int(I);
		return -1;
	}

	std::string FTable::Label(const FObject& O) const
	{
		switch (O.Act)
		{
		case EAct::Clay: return std::string(ClayTitles[O.Arg]) + ClaySays[O.Arg];
		case EAct::Handle: return HandleTitles[O.Arg];
		case EAct::Mirror: return bMirror ? "Ranger le miroir" : "Miroir : dessine les deux côtés";
		case EAct::Book: return "Ton carnet";
		case EAct::Relic: return Relic[size_t(O.Arg)] == ERelic::Both ? "Assembler les deux moitiés" : Relic[size_t(O.Arg)] == ERelic::Whole ? RelicNames[O.Arg] : "Une moitié";
		case EAct::Weapon:
			if (O.Arg == At) return "Reposer ici";
			return Mine[size_t(O.Arg)].Ps.empty() ? (IsBare() ? "" : "Ranger ici") : NiceName(Mine[size_t(O.Arg)].Form, Mine[size_t(O.Arg)].Ps);
		default: return "";
		}
	}

	// ------------------------------------------------------------------------------------------------
	// Prendre, dessiner, déplacer
	// ------------------------------------------------------------------------------------------------

	void FTable::Aside()
	{
		if (IsReal(Arme) && Store()) Fresh();
	}

	void FTable::TakeClay(int C)
	{
		if (Shut()) return;
		Aside();
		if (bClay && Color == C) { DropClay(); return; }
		if (Room(C) < .12)
		{
			const bool bFull = Cost(Arme) >= Budget();
			Say(bFull ? (bFirst ? "Plus de pâte. Prends ton arme !" : "Douze boules au maximum sur une arme.") : std::string("Plus de pâte ") + ClayNames[C] + ". Les ennemis en laissent tomber.");
			return;
		}
		DropClay();
		Color = C;
		bClay = true;
		Fx = PileX[C]; Fy = PileY[C]; Fv = 0;
		Tap = 1;
	}
	void FTable::DropClay()
	{
		bInk = false;
		Line.clear();
		if (Moving >= 0) { Moving = -1; bSkinOld = true; }
		if (!bClay) return;
		bClay = false;
		if (Flies.size() < 4) Flies.push_back({ Fx, Fy, PileX[Color], PileY[Color], 0, Color });
	}

	/** Allonge le trait jusqu'à la main, tant qu'il reste de la pâte. */
	/** Longueur de trait que sa pâte permet. */
	double FTable::Reach() const
	{
		const double E = StrokeWide[Size];
		return (Room(Color) * BallArea / (bMirror ? 2 : 1) - .785 * E * E) / E;
	}

	void FTable::Extend()
	{
		const std::array<double, 2> P = Here(), A = Line.back();
		const double D = std::hypot(P[0] - A[0], P[1] - A[1]);
		if (D < .1) return;
		const double L = PathLength(Line);
		// sans assez de pâte, le tour continue, mince : refermé, il se remplira quand même
		if (!bDry && L + D > Reach())
		{
			const std::string Why = Total[size_t(Color)] >= 0 && Left(Color) < Budget() - Cost(Arme) ? std::string("Plus de pâte ") + ClayNames[Color] : bFirst ? "C'est toute ta pâte" : "Douze boules au maximum";
			Say(Why + " : referme ton trait, elle s'étalera.", 4);
			bDry = true;
		}
		if (L + D > 40) return;
		const int N = std::max(1, int(std::ceil(D / .3)));
		for (int I = 1; I <= N; ++I) Line.push_back({ A[0] + (P[0] - A[0]) * I / N, A[1] + (P[1] - A[1]) * I / N });
	}

	/** Trop grand pour sa pâte : la forme s'étale, plus mince. Trop grand encore : elle rapetisse, sans quitter ce qu'elle touche. */
	bool FTable::Spread(std::vector<FPiece>& Out, const FPoints& Q) const
	{
		const double Has = Room(Color);
		if (Has < .12 || Q.empty()) return false;
		std::array<double, 2> Hold1 = Q[0];
		double Best = 1e9;
		for (const auto& V : Q) for (const FPiece& P : Arme) if (const double D = Sd(P, V[0], V[1]); D < Best) { Best = D; Hold1 = V; }
		const std::vector<FPiece> Big = Out;
		for (double S = 1; S > .3; S *= .95)
		{
			double Need = 0;
			for (size_t I = 0; I < Out.size(); ++I)
			{
				FPiece& P = Out[I];
				P = Big[I];
				const double Hx1 = Out.size() > 1 && I == 1 ? -Hold1[0] : Hold1[0]; // l'autre côté du miroir
				P.X = Hx1 + (P.X - Hx1) * S;
				P.Y = Hold1[1] + (P.Y - Hold1[1]) * S;
				for (auto& V : P.Pts) { V[0] *= S; V[1] *= S; }
				Rebuild(P);
				Need += Balls(P);
			}
			if (Need * ThinMost > Has) continue;
			for (FPiece& P : Out) P.Thin = std::min(1., Has / Need * .9999);
			return true;
		}
		return false;
	}

	/** Pose ces traits sur l'arme, si la pâte suffit. */
	bool FTable::Lay(const std::vector<FPiece>& Fresh1)
	{
		FPieces Try = Arme;
		for (const FPiece& P : Fresh1) { if (P.Pts.size() < 2) return false; Try.push_back(P); }
		double Need = 0;
		for (const FPiece& P : Fresh1) Need += Balls(P);
		if (Need > Room(Color) + 1e-6) return false;
		Remember();
		Arme = Try;
		Change();
		Fuse = .3;
		return true;
	}

	void FTable::Finish()
	{
		if (!bInk) return;
		FPoints Q = Line;
		bInk = false;
		Line.clear();
		if (Arme.size() + 2 > MostPieces) { Say("Ton arme a assez de traits. Prends-la !"); return; }
		std::vector<FPiece> Out;
		bool bHalf = false;
		if (Q.size() < 2) // un petit coup : une boulette
		{
			const double R = StrokeWide[Size] * .62;
			const std::array<double, 2> M = Q[0];
			Q.clear();
			for (int I = 0; I <= 12; ++I) Q.push_back({ M[0] + std::cos(I / 12. * 2 * MatPi) * R, M[1] + std::sin(I / 12. * 2 * MatPi) * R });
			Out.push_back(MakeStroke(Q, Size, Color, 1));
			if (bMirror && std::abs(M[0]) > .3) Out.push_back(ArcTable::Mirror(Out[0]));
		}
		else
		{
			double X0 = 9, X1 = -9;
			for (const auto& V : Q) { X0 = std::min(X0, V[0]); X1 = std::max(X1, V[0]); }
			if (bMirror && std::abs(Q.front()[0]) < .45 && std::abs(Q.back()[0]) < .45 && PathLength(Q) > 1.2 && std::min(-X0, X1) < .3 && std::abs(Q.front()[1] - Q.back()[1]) > .5)
			{
				FPoints Round = Q; // une moitié, du bas au bout : le miroir ferme la forme
				for (size_t I = Q.size(); I-- > 0;) Round.push_back({ -Q[I][0], Q[I][1] });
				Out.push_back(MakeStroke(Round, Size, Color, 1));
				bHalf = true;
			}
			else
			{
				Out.push_back(MakeStroke(Q, Size, Color));
				if (bMirror && !(X0 < -.35 && X1 > .35)) Out.push_back(ArcTable::Mirror(Out[0]));
			}
		}
		const size_t Before = Arme.size();
		const bool bShort = bDry;
		bDry = false;
		if (Lay(Out)) { if (bShort) NoteLeft = 0; } // refermée, elle tient dans sa pâte : plus rien à dire
		else
		{
			if (Out[0].bFull && Spread(Out, Q) && Lay(Out)) Say("Peu de pâte : elle s'étale, ton arme est plus légère.");
			else
			{
				// un trait ouvert s'arrête où sa pâte s'arrête ; lissé, il peut être un peu plus long que prévu
				const bool bTwo = Out.size() > 1 || bHalf;
				bool bLaid = false;
				for (const double Part : { 1., .96, .9 })
				{
					double Rest1 = Reach() * Part;
					FPoints Cut{ Q[0] };
					for (size_t I = 1; I < Q.size() && Rest1 > 0; ++I)
					{
						const double D = std::hypot(Q[I][0] - Q[I - 1][0], Q[I][1] - Q[I - 1][1]), K = D > Rest1 ? Rest1 / D : 1;
						Cut.push_back({ Q[I - 1][0] + (Q[I][0] - Q[I - 1][0]) * K, Q[I - 1][1] + (Q[I][1] - Q[I - 1][1]) * K });
						Rest1 -= D;
					}
					if (Cut.size() < 2 || PathLength(Cut) < .1) break;
					Out = { MakeStroke(Cut, Size, Color, 0) };
					if (bTwo) Out.push_back(ArcTable::Mirror(Out[0]));
					bLaid = Lay(Out);
					if (bLaid) break;
				}
				if (!bLaid) Say(std::string("Pas assez de pâte ") + ClayNames[Color] + ".");
			}
		}
		if (Arme.size() > Before) Tap = 1;
		if (Room(Color) < .12) DropClay();
	}

	bool FTable::Stroke(const FPoints& Q, int InColor, int InSize)
	{
		if (Q.empty()) return false;
		DropClay();
		Size = Clip(InSize, 0, 2);
		TakeClay(InColor);
		if (!bClay) return false;
		const size_t Before = Undos.size();
		const auto To = [this](const std::array<double, 2>& P) { Cx = P[0]; Cy = P[1] + HandY; };
		To(Q[0]);
		Down();
		for (size_t I = 1; I < Q.size(); ++I) { To(Q[I]); if (bInk) Extend(); }
		Up();
		DropClay();
		return Undos.size() > Before;
	}

	EAsk FTable::Down()
	{
		for (const FButton& B : Buttons) if (!bPad && Px >= B.X && Px <= B.X + B.W && Py >= B.Y && Py <= B.Y + B.H) return Do(B.Act, B.Arg);
		if (const int I = Over(); I >= 0) { Tap = 1; return Do(Objects[size_t(I)].Act, Objects[size_t(I)].Arg); }
		if (!InFrame()) { DropClay(); return EAsk::None; }
		if (Shut()) return EAsk::None;
		if (bClay)
		{
			if (At < 0 && std::none_of(Mine.begin(), Mine.end(), [](const FWeapon& W) { return W.Ps.empty(); })) { Say("Six armes, ton tapis est plein. Défais-en une."); return EAsk::None; }
			Line = { Here() };
			bInk = true;
			bDry = false;
			return EAsk::None;
		}
		if (const int I = Under(); I >= 0) { if (IsReal(Arme)) Lift(0); else if (I > 0 || !IsBare()) Lift(I); else Say("Prends de la pâte d'abord."); }
		else if (IsBare()) Say("Prends de la pâte d'abord.");
		return EAsk::None;
	}

	void FTable::Lift(int I)
	{
		Moving = I;
		From = Here();
		Tap = 1;
		FPieces One = I > 0 ? FPieces{ Arme[size_t(I)] } : Arme;
		Lifted = Front(Melt(One, Fine), .05);
		bSkinOld = true;
	}

	void FTable::Loose()
	{
		if (bInk) Finish();
		else if (Moving >= 0) { Moving = -1; bSkinOld = true; }
	}

	void FTable::Up()
	{
		if (bInk) { Finish(); return; }
		if (Moving < 0) return;
		const int I = Moving;
		Moving = -1;
		bSkinOld = true;
		const std::array<double, 2> P = Here();
		const double Dx = P[0] - From[0], Dy = P[1] - From[1];
		if (!InFrame())
		{
			Remember();
			if (I > 0) Arme.erase(Arme.begin() + I);
			else
			{
				Say(IsReal(Arme) ? "Elle retourne là où tu l'as trouvée." : "La pâte retourne sur le tapis.");
				Arme = { IsReal(Arme) ? Handle(0) : Arme[0].K == Paume ? Hand() : Arme[0] };
			}
			Tap = 1;
			Change();
			return;
		}
		if (I == 0 || std::hypot(Dx, Dy) < .12) return; // seulement touché
		Remember();
		Arme[size_t(I)].X += Dx;
		Arme[size_t(I)].Y += Dy;
		Change();
		Fuse = .4;
	}

	void FTable::RightClick()
	{
		if (bInk) { bInk = false; Line.clear(); return; }
		if (Moving >= 0) { Moving = -1; bSkinOld = true; return; }
		const int I = InFrame() ? Under() : -1;
		if (I <= 0 || IsReal(Arme)) { DropClay(); return; }
		if (Shut()) return;
		Remember();
		Arme.erase(Arme.begin() + I);
		Tap = 1;
		Change();
	}

	EAsk FTable::Back()
	{
		if (bInk || Moving >= 0) { RightClick(); return EAsk::None; }
		if (bClay) { DropClay(); return EAsk::None; }
		if (!Undos.empty()) return Do(EAct::Undo);
		return Do(EAct::Leave);
	}

	void FTable::SetHandle(int T)
	{
		T = Clip(T, 0, 3);
		const bool bHand = Arme[0].K == Paume;
		if (T == (bHand ? 3 : int(Arme[0].T)) || Shut()) return;
		if (IsReal(Arme)) { Aside(); SetHandle(T); return; }
		Remember();
		if (T == 3 || bHand)
		{
			const FPiece Next = T == 3 ? Hand() : Handle(T);
			const double Move = (T == 3 ? 1 : Length(Next) - .5) - (bHand ? .75 : Length(Arme[0]) - .5);
			Arme[0] = Next;
			for (size_t I = 1; I < Arme.size(); ++I) Arme[I].Y += Move;
		}
		else
		{
			const double High = Length(Arme[0]) - .5;
			const FPiece Next = Handle(T);
			const double Move = Length(Next) - Length(Arme[0]);
			Arme[0] = Next;
			for (size_t I = 1; I < Arme.size(); ++I) if (Arme[I].Y > High * .55) Arme[I].Y += Move; // ce qui était en haut y reste
		}
		Change();
	}

	EAsk FTable::Do(EAct A, int Arg)
	{
		if (bInk && A != EAct::Size) { if (A == EAct::Undo) RightClick(); return EAsk::None; }
		if (Moving >= 0) RightClick();
		switch (A)
		{
		case EAct::Clay:
			if (Arg >= 50) // 99 et 101 : la précédente, la suivante, parmi celles qu'il a
			{
				int C = Color;
				for (int I = bClay ? 1 : 0; I < NumClay; ++I) { C = (Color + I * (Arg - 100) + NumClay * 2) % NumClay; if (Room(C) >= .12) break; }
				if (!bClay || C != Color) TakeClay(C);
			}
			else TakeClay(Clip(Arg, 0, NumClay - 1));
			break;
		case EAct::Size: Size = Arg >= 50 ? Clip(Size + Arg - 100, 0, 2) : Clip(Arg, 0, 2); break;
		case EAct::Handle: SetHandle(Arg); break;
		case EAct::Mirror: bMirror = !bMirror; break;
		case EAct::Book: if (bFirst) break; DropClay(); return EAsk::Book;
		case EAct::Weapon: if (!bFirst) PickWeapon(Arg); break;
		case EAct::Relic:
			if (Arg < 0 || Arg >= Relics) break;
			DropClay();
			if (Relic[size_t(Arg)] == ERelic::Whole) Say("Il cherche son socle.");
			else if (Relic[size_t(Arg)] == ERelic::Both)
			{
				Relic[size_t(Arg)] = ERelic::Whole;
				Gluing = Arg; GlueT = 0;
				Say(std::string(RelicNames[Arg]) + " est en un seul morceau.");
				return EAsk::Glue;
			}
			else Say("Il manque l'autre moitié.");
			break;
		case EAct::Undo:
			if (Undos.empty()) break;
			Arme = Undos.back();
			Undos.pop_back();
			bTouched = true;
			Change();
			break;
		case EAct::Name:
		{
			const std::vector<int> N = Names();
			if (N.size() < 2 || Shut()) break;
			const auto It = std::find(N.begin(), N.end(), Form());
			Forced = N[size_t(It - N.begin() + 1) % N.size()];
			bTouched = bSkinOld = true;
			break;
		}
		case EAct::Press:
			if (!Closed.empty()) return EAsk::Leave;
			if (!IsBare() && Form() != Rien) return EAsk::Press;
			if (!bFirst) return EAsk::Leave;
			Say("Prends de la pâte, et dessine ton arme sur le bois.");
			break;
		case EAct::Leave:
			if (!bFirst) return EAsk::Leave;
			Say("Il te faut une arme pour la suite.");
			break;
		default: break;
		}
		return EAsk::None;
	}

	void FTable::Tick(double Dt)
	{
		Age += Dt;
		NoteLeft = std::max(0., NoteLeft - Dt);
		Tap = std::max(0., Tap - Dt * 4.5);
		if (Gluing >= 0) { GlueT += Dt * 3.2; if (GlueT >= 1) { GlueT = 1; Gluing = -1; } BuildRelics(); }
		if (Fuse < 1) { Fuse = std::min(1., Fuse + Dt * 2.6); bSkinOld = true; }
		// la boule suit la main, en retard d'un souffle ; elle la rattrape quand il dessine
		Fv += Dt;
		const double K = 1 - std::exp(-Dt * (bInk ? 60 : 8 + Fv * 60));
		Fx += (Cx - Fx) * K; Fy += (Cy - Fy) * K;
		const double Tx = bClay ? Clip(Cx * .42 + 2.3, -.8, 4.6) : Clip(Cx, -9., 9.), Ty = bClay ? -5 + Clip(Cy * .1, -.3, .4) : Clip(Cy, -5.4, 5.), Kh = 1 - std::exp(-Dt * 26);
		Hx += (Tx - Hx) * Kh; Hy += (Ty - Hy) * Kh;
		for (FFly& F : Flies) F.T += Dt / .3;
		Flies.erase(std::remove_if(Flies.begin(), Flies.end(), [](const FFly& F) { return F.T >= 1; }), Flies.end());
	}

	// ------------------------------------------------------------------------------------------------
	// Ce qu'on voit : le tapis, d'un seul coup à l'ouverture
	// ------------------------------------------------------------------------------------------------

	void FTable::BuildMat()
	{
		Mat = FFront();
		FBrush B{ Mat.Paint };
		const FTint Sand = Hex(0xE2A55E), Dune = Hex(0xC98A4B), Cloth = Hex(0xEFE0BD), Thread = Hex(0xC2543A), Page = Hex(0xFBF1D8), Pad = Hex(0xDCC795), Gold = Hex(0xC98A2B);
		// le sable, ses cailloux et ses rides
		B.Bar(-40, 0, 40, 0, 12, Sand);
		const double Stones[][4] = { { -10.9, 4.9, .55, .33 }, { -9.8, 5.35, .8, .3 }, { 10.6, 5.5, .7, .34 }, { 11.4, 3.6, .6, .34 }, { 12.3, -2.2, .8, .4 }, { -11.6, -1.2, .7, .36 }, { -12.4, 2.2, .5, .3 }, { 10.9, -6.3, .5, .28 } };
		int N = 0;
		for (const auto& S : Stones)
		{
			B.Oval(S[0], S[1], S[2] + .07, S[3] + .07, Ink());
			B.Oval(S[0], S[1], S[2], S[3], Dim(Dune, N % 2 ? .62f : .72f));
			B.Oval(S[0] - .05, S[1] + .05, S[2] * .84, S[3] * .78, N++ % 2 ? Dune : Hex(0xB97A44));
		}
		for (const auto& [X, Y] : { std::array<double, 2>{ -8.6, -6.35 }, { 6.8, -5.75 }, { -7.2, 5.6 } })
		{
			FPoints Wave;
			for (int I = 0; I <= 16; ++I) Wave.push_back({ X + I * .24 - 2, Y + .08 * std::sin(I * .6 + X) });
			B.Way(Wave, .035, Dune, 5);
		}
		// le tapis, roulé aux deux bouts
		B.Fan(Plate(.12, -.2, 19.6, 9.9, .7), Dim(Sand, .6f));
		B.Fan(Plate(0, 0, 19.58, 9.88, .75), Ink());
		B.Fan(Plate(0, 0, 19.4, 9.7, .7), Cloth);
		B.Stitch(Plate(0, 0, 18.5, 9.1, .6), Thread);
		for (const int S : { -1, 1 })
		{
			const double X = S * 9.75;
			B.Roll(X, -4.75, X, 4.75, .40, Ink(), 16);
			B.Roll(X, -4.75, X, 4.75, .31, Hex(0xB9A06E), 16);
			B.Roll(X - .06, -4.72, X - .06, 4.75, .22, Hex(0xD9C491), 16);
			for (const double Y : { -2.6, 2.6 }) { B.Bar(X - .42, Y, X + .42, Y, .13, Ink()); B.Bar(X - .38, Y, X + .38, Y, .075, Thread); }
		}
		// la feuille où l'on dessine
		const FPoints Sheet = Plate(0, HandY + 2.3, 6.9, 8.35, .5);
		B.Fan(Sheet, Page);
		B.Stitch(Sheet, Hex(0xCBB27C));
		for (int C = 0; C < NumClay; ++C) B.Oval(PileX[C], PileY[C] - .08, 1.15, .95, Pad, 26);
		// les manches et la main
		for (int T = 0; T < 3; ++T)
		{
			const double L = Length(Handle(T)) * .36, X = HandleX[T], Y = HandleY[T];
			B.Roll(X - L + .1, Y - .02, X + L - .1, Y + .03, .19, Ink());
			B.Roll(X - L + .1, Y - .02, X + L - .1, Y + .03, .135, Dim(Wood(), .62f));
			B.Roll(X - L + .1, Y + .02, X + L - .1, Y + .07, .085, Wood());
		}
		{
			FPiece P = Hand();
			P.E = 2;
			const FFront F = Front(Melt({ P }, .1), .1);
			for (const auto* L : { &F.Ink, &F.Paint }) for (const FFront::FV& V : *L)
			{
				const double X = V.X * .5, Y = V.Y * .5 - .35, C = std::cos(-.25), S = std::sin(-.25);
				Mat.Paint.push_back({ float(HandleX[3] + X * C - Y * S), float(HandleY[3] + X * S + Y * C), V.R, V.G, V.B });
			}
		}
		// le miroir
		B.Roll(5.15, -4.35, 5.15, -3.9, .17, Ink());
		B.Roll(5.15, -4.35, 5.15, -3.9, .11, Gold);
		B.Disc(5.15, -3.25, .73, Ink(), 28);
		B.Disc(5.15, -3.25, .67, Gold, 28);
		B.Disc(5.15, -3.25, .49, Ink(), 28);
		B.Disc(5.15, -3.25, .45, Hex(0xBFE6EE), 28);
		B.Bar(4.9, -3.4, 5.2, -2.98, .055, Hex(0xFFFFFF));
		B.Bar(5.13, -3.42, 5.35, -3.1, .028, Hex(0xFFFFFF));
		if (bFirst) return;
		// les places des armes, le carnet
		for (int I = 0; I < Slots; ++I) B.Fan(Plate(5.05 + (I % 3) * 1.62, I < 3 ? 1.95 : -.75, 1.42, 2.5, .2), Pad);
		B.Fan(Plate(7.9, -3.5, 1.96, 2.2, .14, -.12), Ink());
		B.Fan(Plate(7.93, -3.52, 1.84, 2.06, .08, -.12), Hex(0xFFF6E0));
		B.Fan(Plate(7.82, -3.45, 1.78, 2.06, .1, -.12), Hex(0x8A3F2C));
		B.Fan(Plate(8.35, -3.51, .17, 2.14, .03, -.12), Hex(0x2F6F8F));
		for (const bool bUnder : { true, false }) for (int I = 0; I < 5; ++I)
		{
			const double A = I * 2 * MatPi / 5 + MatPi / 2 + .2, R = bUnder ? .46 : .37, D = MatPi / 5;
			const FTint C = bUnder ? Ink() : Hex(0xF0BD2E);
			for (const int S : { -1, 1 }) B.Tri(7.65, -3.35, 7.65 + std::cos(A) * R, -3.35 + std::sin(A) * R, 7.65 + std::cos(A + S * D) * R * .5, -3.35 + std::sin(A + S * D) * R * .5, C);
		}
		B.Roll(8.98, -4.1, 9.02, -2.95, .13, Ink());
		B.Roll(8.98, -4.1, 9.02, -2.95, .08, Hex(0xF0BD2E));
	}

	void FTable::BuildHeaps()
	{
		static constexpr double Lay1[12][2] = { { 0, .42 }, { -.52, .06 }, { .5, .1 }, { -.8, -.38 }, { .8, -.36 }, { -.28, -.46 }, { .3, -.46 }, { -.22, .02 }, { .26, .0 }, { .02, -.28 }, { .02, .3 }, { .03, -.02 } };
		Heaps = FFront();
		FBrush B{ Heaps.Paint };
		for (int C = 0; C < NumClay; ++C)
		{
			const int N = Clip(Left(C), 0, 12);
			const auto Rgb = ClayColor(C);
			for (int I = 0; I < N; ++I) B.Ball(PileX[C] + (N < 3 ? Lay1[I][0] * .8 : Lay1[I][0]), PileY[C] + (N < 3 ? Lay1[I][1] - .3 : Lay1[I][1]), .33, Rgb);
			if (Total[size_t(C)] < 0) continue;
			// son nombre, clair sur une pastille foncée ; rouge quand il n'y en a plus
			B.Disc(PileX[C] + .98, PileY[C] - .86, .46, Ink(), 28);
			B.Disc(PileX[C] + .98, PileY[C] - .86, .40, N > 0 ? Hex(0x4A2E22) : Hex(0xB3261E), 28);
		}
		bHeapsOld = false;
	}

	/** Le trait en cours, posé sur la feuille. */
	void FTable::BuildLive()
	{
		Live = FFront();
		FBrush B{ Live.Paint };
		if (bMirror) { const FTint C = Hex(0x3AA3B8); for (double Y = FrameLow + .2; Y < FrameHigh - .1; Y += .32) B.Bar(0, HandY + Y, 0, HandY + Y + .18, .035, C); }
		if (!bInk) return;
		const double R = StrokeWide[Size] / 2;
		for (const bool bUnder : { true, false }) for (const int S : { 1, -1 })
		{
			if (S < 0 && !bMirror) continue;
			FPoints P;
			for (const auto& V : Line) P.push_back({ V[0] * S, V[1] + HandY });
			// ce que sa pâte couvre, puis le reste du tour, mince
			size_t N = P.size();
			if (bDry) { double L = Reach(); for (N = 1; N < P.size() && L > 0; ++N) L -= std::hypot(P[N][0] - P[N - 1][0], P[N][1] - P[N - 1][1]); }
			if (N < P.size()) B.Way(FPoints(P.begin() + std::ptrdiff_t(N) - 1, P.end()), bUnder ? .1 : .05, bUnder ? Ink() : FTint(ClayColor(Color)));
			P.resize(N);
			B.Way(P, bUnder ? R + .06 : R, bUnder ? Ink() : FTint(ClayColor(Color)));
		}
		if (Line.size() > 8) { const bool bLoop = Closes(Line); B.Ring(Line[0][0], Line[0][1] + HandY, bLoop ? .42 : .26, .035, bLoop ? Hex(0x2F9E4F) : Ink()); }
	}

	/** Par-dessus tout : ses mains, le pinceau, la boule qui flotte. */
	void FTable::BuildOver()
	{
		Top = FFront();
		FBrush B{ Top.Paint };
		for (const FFly& F : Flies)
		{
			const double K = Ease(F.T);
			B.Ball(F.X + (F.Tx - F.X) * K, F.Y + (F.Ty - F.Y) * K + .9 * std::sin(K * MatPi), .23, ClayColor(F.C));
		}
		const FTint Skin1 = HandTint(Class), Paint = ClayColor(Color);
		const double Down1 = .3 * std::sin(Tap * MatPi);
		B.Ball(-3.1 + (bClay ? .5 : 0), -5.6 + (bClay ? .12 * std::sin(Age * 3.2) : 0), .33, Skin1, .06);
		if (bClay)
		{
			const double R[3] = { .19, .28, .4 }, Bob = bInk ? 0 : .07 * std::sin(Age * 3.2), L = std::max(std::hypot(Fx - Hx, Fy - Hy), 1e-6), Ux = (Fx - Hx) / L, Uy = (Fy - Hy) / L;
			const double Reach = std::min(1.45, std::max(.5, L - .8));
			const auto Pt = [&](double T, double S) { return std::array<double, 2>{ Hx + Ux * T * Reach - Uy * S, Hy + Uy * T * Reach + Ux * S }; };
			const auto P0 = Pt(-.45, 0), P1 = Pt(.6, 0), P2 = Pt(.78, 0), Tip = Pt(1.18, 0);
			B.Bar(P0[0], P0[1], P1[0], P1[1], .13, Ink()); B.Disc(P0[0], P0[1], .13, Ink(), 8);
			B.Bar(P1[0], P1[1], P2[0], P2[1], .18, Ink());
			B.Bar(P0[0], P0[1], P1[0], P1[1], .075, Wood());
			B.Bar(P1[0], P1[1], P2[0], P2[1], .125, Hex(0xF2C14E));
			for (const bool bUnder : { true, false })
			{
				const double E = bUnder ? .06 : 0;
				const auto Fat = Pt(.93, 0), End = Pt(1.18 + E * .8, 0);
				B.Bar(P2[0], P2[1], Fat[0], Fat[1], .10 + E, bUnder ? Ink() : Paint, .17 + E);
				B.Bar(Fat[0], Fat[1], End[0], End[1], .17 + E, bUnder ? Ink() : Paint, .01);
			}
			if (L > 2.4) for (int I = 0; I < 8; ++I) // un filet de petites boules les relie
			{
				const double U = std::fmod(I / 8. + Age * (bInk ? 1.5 : .6), 1.), A = U * 7 + Age * 5, W = .13 * std::sin(U * MatPi);
				B.Ball(Tip[0] + (Fx - Tip[0]) * U + std::cos(A) * W, Tip[1] + (Fy + Bob - Tip[1]) * U + std::sin(A) * W, .03 + .075 * std::sin(U * MatPi), Paint, .035);
			}
			B.Ball(Fx, Fy + Bob, R[Size], Paint);
			if (!bInk && InFrame()) B.Ring(Cx, Cy, StrokeWide[Size] / 2 + .05, .02, Ink(), 20);
		}
		else if (bPad) { B.Ring(Cx, Cy, .24, .075, Ink(), 20); B.Ring(Cx, Cy, .24, .035, Hex(0xFFFFFF), 20); }
		B.Ball(Hx, Hy - Down1 - (bClay ? 0 : .3), .36, Skin1, .06);
	}

	void FTable::Layout(double InWide, bool bInPad)
	{
		Wide = InWide;
		bPad = bInPad;
		Scale = std::min(74., Wide / 21.4);
		if (bSkinOld)
		{
			FPieces Show = Arme;
			if (Moving > 0) Show.erase(Show.begin() + Moving);
			Skin = Moving == 0 ? FFront() : Front(Melt(Show, Fuse < 1 ? Rough : Fine, Fuse), .062);
			Strings = FFront();
			if (Moving < 0)
			{
				FBrush B{ Strings.Paint };
				const bool bTurned = Grip(Arme, Form())[1 % Arme.size()].R != Arme[1 % Arme.size()].R;
				for (const bool bUnder : { true, false }) for (FCord C : Cords(Form(), Grip(Arme, Form())))
				{
					if (bTurned) for (auto* E : { &C.A, &C.B }) { (*E)[0] = 2 * Arme[0].X - (*E)[0]; (*E)[1] = 2 * Arme[0].Y - (*E)[1]; } // dessinée tête en bas : les cordes aussi
					const FTint T = C.Tint < 0 ? Hex(0xFFF3DA) : C.Tint ? Wood() : Ink();
					if (C.Tint == 0) { B.Disc(C.A[0], C.A[1], C.R, T, 24); continue; }
					B.Roll(C.A[0], C.A[1], C.B[0], C.B[1], C.R + (bUnder ? C.R > .03 ? .035 : .012 : 0), bUnder ? Ink() : T, 8);
				}
			}
			bSkinOld = false;
		}
		if (bHeapsOld) BuildHeaps();
		for (size_t I = 0; I < Slots; ++I) if (ShelfOld[I])
		{
			ShelfOld[I] = false;
			Shelf[I] = FFront();
			const FPieces& Ps = Mine[I].Ps;
			if (Ps.empty() || int(I) == At) continue;
			double Y0 = 9, Y1 = -9, X = .1;
			const FPieces Held = Grip(Ps, Mine[I].Form); // rangée tête en haut
			for (const FPiece& P : Held) for (const auto& V : Contour(P)) { Y0 = std::min(Y0, V[1]); Y1 = std::max(Y1, V[1]); X = std::max(X, std::abs(V[0])); }
			const double S = std::min(2.3 / (Y1 - Y0), .64 / X);
			Shelf[I] = Front(ArcTable::Finish(Mine[I], Fine), .045 / S);
			ShelfAt[I] = { 5.05 + double(I % 3) * 1.62, (I < 3 ? 1.95 : -.75) - (Y0 + Y1) / 2 * S, S };
		}
		BuildLive();
		BuildOver();

		Drawn.clear();
		Buttons.clear();
		const double Ox = Wide / 2, Oy = 540 - .75 * Scale;
		const auto Sx = [&](double X) { return Ox + X * Scale; };
		const auto Sy = [&](double Y) { return Oy - Y * Scale; };
		const auto Mesh = [&](const FFront& F, double X, double Y, double S) { if (F.Paint.empty()) return; FDraw D; D.What = FDraw::Mesh; D.Front = &F; D.X = Sx(X); D.Y = Sy(Y); D.W = S * Scale; Drawn.push_back(D); };
		const auto Box = [this](const std::string& Image, double X, double Y, double W, double H, std::array<float, 4> C = White) { FDraw D; D.What = FDraw::Piece; D.S = Image; D.X = X; D.Y = Y; D.W = W; D.H = H; D.C = C; Drawn.push_back(D); };
		const auto Text = [this](const std::string& S, double X, double Y, double Size0, std::array<float, 4> C, double Align = 0, double MaxW = 0) { FDraw D; D.What = FDraw::Text; D.S = S; D.X = X; D.Y = Y; D.H = Size0; D.W = MaxW; D.C = C; D.Align = Align; D.bInk = true; Drawn.push_back(D); };
		const auto Key = [this](const std::string& S, double X, double Y, double Size0 = 1) { FDraw D; D.What = FDraw::Key; D.S = S; D.X = X; D.Y = Y; D.H = Size0; D.bPadKey = bPad; Drawn.push_back(D); };
		const auto Letters = [](const std::string& S) { return double(std::count_if(S.begin(), S.end(), [](char C) { return (C & 0xC0) != 0x80; })); };
		const std::array<float, 4> Cream = Solid(0xFFF8E6);

		FDraw Ground;
		Ground.W = Wide; Ground.H = 1080; Ground.C = Solid(0xE2A55E);
		Drawn.push_back(Ground);
		Mesh(Mat, 0, 0, 1);
		Mesh(Bits, 0, 0, 1);
		Mesh(Heaps, 0, 0, 1);
		for (size_t I = 0; I < Slots; ++I) Mesh(Shelf[I], ShelfAt[I][0], ShelfAt[I][1], ShelfAt[I][2]);
		for (int C = 0; C < NumClay; ++C) if (Total[size_t(C)] >= 0)
		{
			const int N = Left(C);
			Text(std::to_string(N), Sx(PileX[C] + .98), Sy(PileY[C] - .86), 44, Cream, .5);
		}
		Mesh(Skin, 0, HandY, 1);
		Mesh(Strings, 0, HandY, 1);
		if (bInk || bMirror) Mesh(Live, 0, 0, 1);
		if (Moving >= 0) Mesh(Lifted, Cx - From[0], Cy - From[1], 1.04);
		Box("dos_" + Class, Ox - 121 + (bClay ? Fx : Hx) * 2.2, 852 + 3 * std::sin(Age * 2), 242, 300);

		// ce qu'il vise
		const int Seen = bInk || Moving >= 0 ? -1 : Over();
		if (Seen >= 0)
		{
			const FObject& O = Objects[size_t(Seen)];
			FBrush B{ Top.Paint };
			const std::vector<FFront::FV> Hands = std::move(Top.Paint);
			Top.Paint.clear();
			const FPoints Edge = O.Act == EAct::Weapon ? Plate(O.X, O.Y, 1.5, 2.58, .22) : O.Act == EAct::Handle && O.Arg < 3 ? Plate(O.X, O.Y, O.Rx * 2, .74, .36) : Plate(O.X, O.Y, O.Rx * 2.05, O.Ry * 2.05, std::min(O.Rx, O.Ry));
			for (const bool bUnder : { true, false }) for (size_t I = 0; I < Edge.size(); ++I) B.Roll(Edge[I][0], Edge[I][1], Edge[(I + 1) % Edge.size()][0], Edge[(I + 1) % Edge.size()][1], bUnder ? .075 : .038, bUnder ? Ink() : Hex(0xFFF8E6), 5);
			Top.Paint.insert(Top.Paint.end(), Hands.begin(), Hands.end());
		}
		Mesh(Top, 0, 0, 1);
		if (Seen >= 0)
		{
			const std::string S = Label(Objects[size_t(Seen)]);
			const double W = Letters(S) * 14 + 20, X = Clip(Sx(Objects[size_t(Seen)].X), W / 2 + 14, Wide - W / 2 - 14);
			if (!S.empty()) Text(S, X, Sy(Objects[size_t(Seen)].Y - Objects[size_t(Seen)].Ry) + 20, 30, Cream, .5);
		}

		// son nom, et ce qu'elle fait
		const int F = IsBare() ? int(Rien) : Form();
		std::string Sub = Note;
		if (NoteLeft <= 0) Sub = F != Rien ? (Likes(Class, F) ? Gesture(F) : "Pas une arme de ta classe : elle frappera moins fort.")
			: !Closed.empty() ? "" : bFirst && !bClay ? "Prends de la pâte. Tu en as cinq boules." : bClay ? "Dessine sur le bois. Un trait qui se referme se remplit." : "Prends de la pâte.";
		if (F != Rien) Text(NiceName(F, Arme), Ox, 46, 58, Cream, .5, 700);
		if (!Sub.empty())
		{
			// ce qui prévient se lit sur une plaque foncée
			const bool bWarn = NoteLeft > 0 || (F != Rien && !Likes(Class, F));
			const double Y = F != Rien ? (bWarn ? 104 : 97) : 72, H = F != Rien ? 31 : 38, W = Letters(Sub) * H * .5 + 60;
			if (bWarn) Box("plaque", Ox - W / 2, Y - H * .5 - 9, W, H + 18);
			Text(Sub, Ox, Y, H, Cream, .5, bWarn ? W - 40 : Wide - 80);
		}
		const std::vector<int> N = Names();
		if (F != Rien && N.size() > 1 && Closed.empty() && !bInk)
		{
			const auto It = std::find(N.begin(), N.end(), F);
			const int Next = N[size_t(It - N.begin() + 1) % N.size()];
			const std::string S = "ou " + std::string(NiceName(Next, Arme)) + " ?";
			const double W = Letters(S) * 14.5 + 108, X = std::min(Ox + 330, Wide - W - 24);
			Box("plaque", X, 22, W, 52);
			Key(bPad ? "R3" : "N", X + 40, 48, .8);
			Text(S, X + 84, 48, 28, Cream, 0, W - 100);
			Buttons.push_back({ X, 22, W, 52, EAct::Name, 0 });
		}

		// en bas : seulement ce qui sert maintenant
		struct FHint { const char* K; const char* S; };
		std::vector<FHint> Hints;
		if (!Closed.empty()) { if (!bFirst) Hints.push_back({ bPad ? "Start" : "J", "Carnet" }); }
		else
		{
			Hints.push_back({ bPad ? "A" : "Clic", bClay ? "Dessiner" : "Prendre" });
			if (bClay) { if (bPad) Hints.push_back({ "LT", "" }); Hints.push_back({ bPad ? "RT" : "Molette", "Épaisseur" }); }
			if (bPad) { Hints.push_back({ "LB", "" }); Hints.push_back({ "RB", "Couleur" }); }
			if (bPad ? bClay || bInk || !Undos.empty() : !Undos.empty()) Hints.push_back({ bPad ? "B" : "Z", bClay && bPad ? "Ranger" : "Annuler" });
		}
		// deux rangées quand une seule irait jusque sur le héros
		const auto HintWide = [&](const FHint& H) { return (Letters(H.K) > 2 ? 78 : 44) + 10 + (*H.S ? Letters(H.S) * 15 + 26 : 0); };
		double X = 34, Y = 1036, Long = X;
		for (const FHint& H : Hints) Long += HintWide(H);
		const double Edge = Ox - 190;
		if (Long > Edge) Y = 978;
		for (size_t I = 0; I < Hints.size(); ++I)
		{
			const FHint& H = Hints[I];
			// deux touches pour un seul mot restent ensemble
			const double Need = HintWide(H) + (!*H.S && I + 1 < Hints.size() ? HintWide(Hints[I + 1]) : 0);
			if (Y < 1000 && X > 34 && X + Need > Edge) { X = 34; Y = 1036; }
			const double Kw = Letters(H.K) > 2 ? 78 : 44;
			Key(H.K, X + Kw / 2, Y);
			if (*H.S) Text(H.S, X + Kw + 10, Y, 29, Cream);
			X += HintWide(H);
		}
		// à droite : partir
		{
			const bool bTake = Closed.empty() && F != Rien;
			const char* S = bTake ? "Prendre l'arme" : "Refermer";
			const char* K = bTake || (bFirst && !bTake) ? (bPad ? "Y" : "Entrée") : bPad ? "Y" : "Échap";
			if (bTake || !bFirst)
			{
				const double W = bTake ? 356 : 262, X0 = Wide - W - 26, Kw = bPad ? 44 : 78;
				const bool bOver = !bPad && Px >= X0 && Px <= X0 + W && Py >= 996 && Py <= 1062;
				Box("plaque", X0, 996, W, 66, bTake ? (bOver ? White : Solid(0xF2843C)) : White);
				Key(K, X0 + 22 + Kw / 2, 1029);
				Text(S, X0 + 36 + Kw, 1029, 33, Cream, 0, W - Kw - 50);
				Buttons.push_back({ X0, 996, W, 66, bTake ? EAct::Press : EAct::Leave, 0 });
			}
		}
	}
}
