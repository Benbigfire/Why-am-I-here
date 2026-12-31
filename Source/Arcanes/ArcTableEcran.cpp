// L'écran du tapis, sans Unreal : ce que font la souris et la manette, et ce qui se dessine. Voir ArcTableCore.h.
// Le héros est à genoux en bas, de dos ; ses affaires sont étalées devant lui. Il attrape la pâte de loin et l'étire : son geste choisit l'arme.
#include "ArcTableCore.h"

#include <algorithm>
#include <cmath>
#include <tuple>

namespace ArcTable
{
	namespace
	{
		constexpr double Fine = .085, Rough = .13;
		constexpr int MostClay = 12, FirstClay = 5;
		constexpr double FrameX = 3.35, FrameLow = -1.75, FrameHigh = 6.35; // là où l'on étire, repère de l'arme
		constexpr double MatPi = 3.14159265358979323846;
		constexpr const char* ClayNames[NumClay] = { "grise", "orange", "bleue", "jaune" };
		constexpr const char* ClayTitles[NumClay] = { "Pâte grise", "Pâte orange", "Pâte bleue", "Pâte jaune" };
		constexpr const char* ClaySays[NumClay] = { "", " : brûle", " : mouille", " : électrise" };
		constexpr double PileX[NumClay] = { -7.75, -5.05, -7.75, -5.05 }, PileY[NumClay] = { 2.6, 2.6, .05, .05 };
		constexpr double HandX = 5.35, HandAt = -3.35, GaugeY = 4.15, BallY = 1.3; // la main nue ; les jauges ; le milieu de la boule
		double SlotX(int I) { return 5.05 + (I % 3) * 1.62; }
		double SlotY(int I) { return I < 3 ? 1.55 : -1.1; }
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
		if (Was >= 0) { bHeld = true; Before = Stats(Mine[size_t(Was)].Ps, Mine[size_t(Was)].Form, Class); }

		for (int C = 0; C < NumClay; ++C) if (!bFirst || C == Orange) Objects.push_back({ PileX[C], PileY[C], 1.25, 1.15, EAct::Clay, C });
		if (!bFirst)
		{
			if (Closed.empty() && (Class == "clerc" || InMine.size() > 1)) Objects.push_back({ HandX, HandAt, .85, .95, EAct::Hand, 0 });
			for (int I = 0; I < Slots; ++I) Objects.push_back({ SlotX(I), SlotY(I), .76, 1.3, EAct::Weapon, I });
			Objects.push_back({ 7.85, -3.45, 1.15, 1.1, EAct::Book, 0 });
		}
		BuildMat();
		BuildGhosts();
		Load(bFirst ? -1 : Was);
		if (!Closed.empty()) Say(Closed, 6);
	}

	namespace
	{
		constexpr double RelicY = 4.1; // au-dessus des tas de pâte : à droite, il y a les jauges
		double RelicX(int I) { return -7.95 + I * 1.5; }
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
			const auto Cut = [S](const FV& P) { return S * (double(P.X) - .09 * std::sin(double(P.Y) * 11)); };
			for (size_t K = 0; K + 2 < In.size(); K += 3)
			{
				std::vector<FV> Poly;
				for (size_t V = 0; V < 3; ++V)
				{
					const FV &A = In[K + V], &B = In[K + (V + 1) % 3];
					const double Da = Cut(A), Db = Cut(B);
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
		bPull = false;
		Undos.clear();
		Arme = At >= 0 ? Mine[size_t(At)].Ps : FPieces{ Handle(0) };
		Kind = At >= 0 ? Mine[size_t(At)].Form : int(Rien);
		Pull = IsPulled(Arme) ? PullFrom(Arme[0].Pull) : FPull();
		bTouched = false;
		if (IsBare())
		{
			// la couleur dont il a le plus
			Color = Orange;
			if (!bFirst) for (int C = 0; C < NumClay; ++C) if (Room(C) > Room(Color)) Color = C;
		}
		else Color = MainColor();
		Settle();
		Change();
		ShelfOld.fill(true);
	}
	void FTable::Fresh() { Load(-1); }

	int FTable::MainColor() const
	{
		const std::array<int, NumClay> Mix = Clay(Arme);
		return int(std::max_element(Mix.begin(), Mix.end()) - Mix.begin());
	}

	/** L'arme du milieu retourne à sa place toute seule. Faux : plus de place. */
	bool FTable::Store()
	{
		if (IsBare())
		{
			if (At >= 0 && bTouched) { Mine[size_t(At)] = FWeapon(); New[size_t(At)] = false; } // refondue : sa place se libère
			return true;
		}
		if (At < 0)
		{
			At = Free();
			if (At < 0) { Say("Six armes, ton tapis est plein. Refonds-en une."); return false; }
			bTouched = true;
		}
		if (!bTouched) return true;
		Mine[size_t(At)] = { Arme, Kind };
		New[size_t(At)] = true;
		return true;
	}
	/** La première place vide, -1 : aucune. */
	int FTable::Free() const
	{
		for (int I = 0; I < Slots; ++I) if (Mine[size_t(I)].Ps.empty() && I != At) return I;
		return -1;
	}
	/** Ses armes, et une seule place vide. */
	bool FTable::IsSlotShown(int I) const { return !Mine[size_t(I)].Ps.empty() || I == At || (I == Free() && (I > 0 || !IsBare())); }

	void FTable::PickWeapon(int I)
	{
		if (I < 0 || I >= Slots || Shut()) return;
		if (I == At) { if (Store()) Fresh(); return; } // il la repose
		const bool bEmpty = Mine[size_t(I)].Ps.empty();
		if (bEmpty && IsBare()) return;
		if (bEmpty && At < 0) { At = I; bTouched = true; }
		if (!Store()) return;
		if (bEmpty) Fresh();
		else { Load(I); Fuse = .5; }
	}

	std::vector<FTable::FKept> FTable::Keep(int& OutHeld)
	{
		Up();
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
	/** Boules de cette couleur que l'arme du milieu peut avoir, si elle est toute de cette couleur. */
	int FTable::Room(int C) const
	{
		if (Total[size_t(C)] < 0) return Budget();
		int N = Total[size_t(C)];
		for (int I = 0; I < Slots; ++I) if (I != At) N -= Clay(Mine[size_t(I)].Ps)[size_t(C)];
		return std::min(N, Budget());
	}

	bool FTable::Shut()
	{
		if (Closed.empty()) return false;
		Say(Closed, 4);
		return true;
	}

	void FTable::Remember() { Undos.push_back({ Arme, Kind }); if (Undos.size() > 60) Undos.erase(Undos.begin()); bTouched = true; }
	void FTable::Change()
	{
		bSkinOld = bHeapsOld = true;
		if (!IsBare()) Now1 = Stats(Arme, Kind, Class);
	}

	// ------------------------------------------------------------------------------------------------
	// Viser
	// ------------------------------------------------------------------------------------------------

	void FTable::Point(double X, double Y)
	{
		Px = X; Py = Y;
		Cx = Clip((X - Wide / 2) / Scale, -10.5, 10.5);
		Cy = Clip((540 - Y) / Scale - .75, -7.6, 6.6);
		if (bPull) Drag();
	}
	void FTable::Nudge(double Dx, double Dy)
	{
		if (Dx == 0 && Dy == 0) return;
		const double K = bPull ? .7 : 1; // plus posé quand il étire
		Cx = Clip(Cx + Dx * K, -9.3, 9.3);
		Cy = Clip(Cy + Dy * K, bPull ? -7.2 : -4.6, bPull ? 6.2 : 4.2);
		if (bPull) Drag();
	}
	void FTable::Jump(int Dx, int Dy)
	{
		if (bPull) return;
		double Best = 1e9, X = Cx, Y = Cy;
		const auto Try = [&](double Ox, double Oy)
		{
			const double Ax = Ox - Cx, Ay = Oy - Cy, Along = Ax * Dx + Ay * Dy, Off = std::abs(Ax * Dy) + std::abs(Ay * Dx);
			if (Along < .35 || Off > Along * 2.2) return;
			if (Along + Off * 2 < Best) { Best = Along + Off * 2; X = Ox; Y = Oy; }
		};
		for (const FObject& O : Objects) if (IsShown(O)) Try(O.X, O.Y);
		Try(0, HandY + BallY);
		Cx = X; Cy = Y;
	}

	bool FTable::IsShown(const FObject& O) const
	{
		return O.Act == EAct::Weapon ? IsSlotShown(O.Arg) : O.Act != EAct::Clay || Left(O.Arg) > 0 || Clay(Arme)[size_t(O.Arg)] > 0;
	}
	int FTable::Over() const
	{
		int B = -1;
		double M = 1;
		for (size_t I = 0; I < Objects.size(); ++I)
		{
			const FObject& O = Objects[I];
			if (!IsShown(O)) continue;
			const double Ax = std::abs(Cx - O.X) / O.Rx, Ay = std::abs(Cy - O.Y) / O.Ry, D = O.Act == EAct::Weapon ? std::max(Ax, Ay) : std::hypot(Ax, Ay);
			if (D < M) { M = D; B = int(I); }
		}
		return B;
	}
	bool FTable::InFrame() const { return std::abs(Cx) <= FrameX + .05 && Cy >= HandY + FrameLow - .05 && Cy <= HandY + FrameHigh + .05; }

	std::string FTable::Label(const FObject& O) const
	{
		switch (O.Act)
		{
		case EAct::Clay: return std::string(ClayTitles[O.Arg]) + ClaySays[O.Arg];
		case EAct::Hand: return Pull.bHand ? "Revenir au manche" : "À main nue : de grosses mains";
		case EAct::Book: return "Ton carnet";
		case EAct::Relic: return Relic[size_t(O.Arg)] == ERelic::Both ? "Assembler les deux moitiés" : Relic[size_t(O.Arg)] == ERelic::Whole ? RelicNames[O.Arg] : "Une moitié";
		case EAct::Weapon:
			if (O.Arg == At) return "Reposer ici";
			return Mine[size_t(O.Arg)].Ps.empty() ? (IsBare() ? "" : "Une autre arme") : NiceName(Mine[size_t(O.Arg)].Form, Mine[size_t(O.Arg)].Ps);
		default: return "";
		}
	}

	// ------------------------------------------------------------------------------------------------
	// Étirer
	// ------------------------------------------------------------------------------------------------

	/** Toute l'arme change de couleur ; sans arme, celle de la boule. */
	void FTable::Paint(int C)
	{
		if (Shut() || (bFirst && C != Orange)) return;
		if (IsReal(Arme)) { Say("Celle-là est vraie : pas de pâte dessus."); return; }
		FPieces Next = Arme;
		for (FPiece& P : Next) P.C = uint8_t(C);
		const int Need = IsBare() ? 2 : Cost(Next);
		if (Room(C) < Need) { Say("Il te faut " + std::to_string(Need) + " boules " + ClayPlural(C) + ". Les ennemis en laissent tomber."); return; }
		Tap = 1;
		for (int I = 0; I < 3; ++I) if (Flies.size() < 9) Flies.push_back({ PileX[C] + I * .3 - .3, PileY[C], 0, HandY + BallY + I * .4, -.25 * I, C });
		if (!IsBare()) { if (C == Color && MainColor() == C && Clay(Arme)[size_t(C)] == Cost(Arme)) return; Remember(); Arme = Next; }
		Color = C;
		Pop = 1;
		Change();
	}

	/** Attrape la pâte, n'importe où sur la feuille. */
	void FTable::Grab()
	{
		if (IsReal(Arme)) { Say("Une vraie arme ne s'étire pas. Prends une autre place pour en faire une."); return; }
		if (IsMolded(Arme)) { Say("Elle garde la forme de son objet. Change sa couleur, ou refonds-la."); return; }
		if (At < 0 && Free() < 0) { Say("Six armes, ton tapis est plein. Refonds-en une."); return; }
		if (Room(Color) < 2) { Say("Plus assez de pâte. Les ennemis en laissent tomber."); return; }
		bPull = true;
		bDry = false;
		Undos.push_back({ Arme, Kind }); // Remember, seulement s'il a vraiment changé quelque chose : voir Up
		// une arme d'avant, dessinée : la même, bien faite
		if (!IsBare() && !IsPulled(Arme)) Pull = PullOf(Kind);
		Start = Pull;
		From = { Cx, Cy };
		Side = std::abs(Cx) > .75 ? (Cx > 0 ? 1 : -1) : 0;
		Way = 0;
		Turn = 0;
		bAngle = false;
		Tap = 1;
	}

	/** Ce que donne sa main, depuis qu'il a attrapé la pâte. */
	void FTable::Drag()
	{
		const double Dx = Cx - From[0], Dy = Cy - From[1], Ax = Cx, Ay = Cy - HandY - 1.6;
		if (std::hypot(Ax, Ay) > .45)
		{
			const double A = std::atan2(Ay, Ax);
			if (bAngle) { double Q = A - Angle; if (Q > MatPi) Q -= 2 * MatPi; if (Q < -MatPi) Q += 2 * MatPi; Turn += Q; }
			Angle = A;
			bAngle = true;
		}
		FPull P = Start;
		const double Round = std::abs(Turn);
		if (!P.bHand && Round > 5)
		{
			const bool bLong = PullForm(Start) == Lance || Start.R == 3;
			P = FPull();
			P.R = bLong ? 3 : Clip((Start.R == 1 ? 2 : 1) + (Round > 11 ? 1 : 0), 1, 2);
			P.U = bLong ? std::min(Start.U, 3.4) : .8;
			Fit1(P);
			return;
		}
		if (!P.bHand && Round > 3.7) { Fit1(P); return; } // il est en train de tourner : la pâte attend
		if (Way == 0 && std::hypot(Dx, Dy) > .35) Way = std::abs(Dx) > std::abs(Dy) ? 1 : 2;
		if (Way == 0) return;
		if (Side == 0 && std::abs(Dx) > .2) Side = Dx > 0 ? 1 : -1;
		const double Out = Dx * (Side ? Side : 1);
		if (P.bHand || P.R > 0) P.U = Clip(Start.U + (Way == 1 ? Out : Dy) * .8, P.bHand ? 0. : P.R == 3 ? 3.3 : .1, MostUp);
		else if (Way == 1)
		{
			double& K = Side > 0 ? P.A : P.B;
			K = Clip(K + Out * .75, 0., MostSide);
			P.D = P.A > .5 && P.B > .5 ? Clip(Start.D * .6 + Dy * .8, -1.5, 1.5) : 0;
		}
		else if (Start.E > .5 || (Dy < 0 && Start.U < .5 && Start.A < .5 && Start.B < .5)) P.E = Clip(Start.E - Dy, 0., MostDown);
		else P.U = Clip(Start.U + Dy * .95, 0., MostUp);
		Fit1(P);
	}

	/** Va jusqu'à cette forme, ou aussi loin que sa pâte le permet. */
	void FTable::Fit1(const FPull& P)
	{
		const auto Mix = [&](double T)
		{
			FPull O = P;
			const auto One = [T](double A, double B) { return A + (B - A) * T; };
			O.U = One(Start.U, P.U); O.A = One(Start.A, P.A); O.B = One(Start.B, P.B); O.D = One(Start.D, P.D); O.E = One(Start.E, P.E);
			return O;
		};
		const double Has = Room(Color) + .05;
		FPull Next = P;
		if (PullCost(P) > Has)
		{
			double Lo = 0, Hi = 1;
			if (PullCost(Mix(0)) > Has) Next = Start;
			else
			{
				for (int I = 0; I < 12; ++I) (PullCost(Mix((Lo + Hi) / 2)) > Has ? Hi : Lo) = (Lo + Hi) / 2;
				Next = Mix(Lo);
			}
			if (!bDry) Say(Room(Color) >= Budget() ? (bFirst ? "C'est toute ta pâte !" : "Douze boules au maximum sur une arme.") : std::string("Plus de pâte ") + ClayNames[Color] + ".");
			bDry = true;
		}
		else bDry = false;
		Pull = Next;
		const int F = PullForm(Pull);
		if (F != Kind) { Pop = 1; bHeapsOld = true; }
		Kind = F;
		if (F == Rien) Arme = { Pull.bHand ? Hand() : Handle(0) };
		else Arme = Pulled(Pull, Color);
		Change();
	}

	EAsk FTable::Down()
	{
		if (bPull) return EAsk::None;
		for (const FButton& B : Buttons) if (!bPad && Px >= B.X && Px <= B.X + B.W && Py >= B.Y && Py <= B.Y + B.H) return Do(B.Act, B.Arg);
		if (const int I = Over(); I >= 0) { Tap = 1; return Do(Objects[size_t(I)].Act, Objects[size_t(I)].Arg); }
		if (InFrame() && !Shut()) Grab();
		return EAsk::None;
	}

	void FTable::Up()
	{
		if (!bPull) return;
		bPull = false;
		if (Kind == Rien) { const bool bWas = Pull.bHand; Pull = FPull(); Pull.bHand = bWas; } // trop peu : elle redevient une boule
		const FPull &A = Pull, &B = Start;
		if (Undos.back().Form == Kind && std::abs(A.U - B.U) + std::abs(A.A - B.A) + std::abs(A.B - B.B) + std::abs(A.D - B.D) + std::abs(A.E - B.E) < 1e-6 && A.R == B.R)
		{
			Arme = Undos.back().Ps; // seulement touchée
			Undos.pop_back();
		}
		else { bTouched = true; Pop = std::max(Pop, .6); }
		Change();
	}

	void FTable::RightClick()
	{
		if (bPull) { bPull = false; Take(Undos.back()); Undos.pop_back(); return; }
		if (InFrame() && !IsBare()) Do(EAct::Melt);
	}
	/** Remet cette arme au milieu. */
	void FTable::Take(const FWeapon& W)
	{
		const bool bWas = Pull.bHand;
		Arme = W.Ps;
		Kind = W.Form;
		Pull = IsPulled(Arme) ? PullFrom(Arme[0].Pull) : FPull();
		if (IsBare()) Pull.bHand = !Arme.empty() && Arme[0].K == Paume && bWas;
		else if (!IsReal(Arme)) Color = MainColor();
		Change();
	}

	EAsk FTable::Back()
	{
		if (bPull) { RightClick(); return EAsk::None; }
		if (!Undos.empty()) return Do(EAct::Undo);
		return Do(EAct::Leave);
	}

	bool FTable::Shape(int Form, int InColor)
	{
		if (Shut() || (At < 0 && Free() < 0) || Room(InColor) < 2) return false;
		if (bFirst) InColor = Orange;
		Up();
		if (IsReal(Arme)) { if (!Store()) return false; Fresh(); }
		Remember();
		Color = InColor;
		Start = FPull();
		Start.bHand = Form == Poings;
		Fit1(PullOf(Form));
		Settle();
		return Kind == Form;
	}

	EAsk FTable::Do(EAct A, int Arg)
	{
		if (bPull) RightClick();
		switch (A)
		{
		case EAct::Clay:
			if (Arg >= 50) // 99 et 101 : la précédente, la suivante, parmi celles qui suffisent
			{
				const int Need = IsBare() ? 2 : Cost(Arme);
				for (int I = 1; I < NumClay; ++I) if (const int C = (Color + I * (Arg - 100) + NumClay * 2) % NumClay; Room(C) >= Need) { Paint(C); break; }
			}
			else Paint(Clip(Arg, 0, NumClay - 1));
			break;
		case EAct::Hand:
		{
			if (Shut()) break;
			const bool bNext = !Pull.bHand;
			if (!IsBare()) { if (!Store()) break; Fresh(); } // l'arme en cours est gardée
			Undos.clear();
			Pull = FPull();
			Pull.bHand = bNext;
			Arme = { bNext ? Hand() : Handle(0) };
			Pop = 1;
			Settle();
			Change();
			break;
		}
		case EAct::Melt:
			if (IsBare() || Shut()) break;
			Remember();
			if (IsReal(Arme)) Say("Elle retourne là où tu l'as trouvée.");
			else
			{
				Say("La pâte retourne dans tes tas.");
				const std::array<int, NumClay> Mix = Clay(Arme);
				for (int C = 0; C < NumClay; ++C) for (int I = 0; I < Mix[size_t(C)]; ++I) if (Flies.size() < 12) Flies.push_back({ .3 * (I % 3 - 1), HandY + 1 + I * .5, PileX[C], PileY[C], -.12 * I, C });
			}
			Kind = Rien;
			Arme = { Handle(0) };
			Pull = FPull();
			Tap = 1;
			Settle();
			Change();
			break;
		case EAct::Book: if (bFirst) break; return EAsk::Book;
		case EAct::Weapon: if (!bFirst) PickWeapon(Arg); break;
		case EAct::Relic:
			if (Arg < 0 || Arg >= Relics) break;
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
			Take(Undos.back());
			Undos.pop_back();
			bTouched = true;
			break;
		case EAct::Press:
			if (!Closed.empty()) return EAsk::Leave;
			if (!IsBare()) return EAsk::Press;
			if (!bFirst) return EAsk::Leave;
			Say("Attrape la pâte et tire dessus.");
			break;
		case EAct::Leave:
			if (!bFirst) return EAsk::Leave;
			Say("Il te faut une arme pour la suite.");
			break;
		default: break;
		}
		return EAsk::None;
	}

	/** La forme montrée rejoint la vraie d'un coup. */
	void FTable::Settle()
	{
		const double To[6] = { Pull.U, Pull.A, Pull.B, Pull.D, Pull.E, Kind == Arc ? std::min(1.9, Pull.E * .56) : 0 };
		for (size_t I = 0; I < 6; ++I) Soft[I] = { To[I], 0 };
	}

	void FTable::Tick(double Dt)
	{
		Age += Dt;
		NoteLeft = std::max(0., NoteLeft - Dt);
		Tap = std::max(0., Tap - Dt * 4.5);
		if (Gluing >= 0) { GlueT += Dt * 3.2; if (GlueT >= 1) { GlueT = 1; Gluing = -1; } BuildRelics(); }
		Pop *= std::exp(-7 * Dt);
		if (Fuse < 1) { Fuse = std::min(1., Fuse + Dt * 2.6); bSkinOld = true; }
		// la pâte suit sa main comme un ressort mou
		const double To[6] = { Pull.U, Pull.A, Pull.B, Pull.D, Pull.E, Kind == Arc ? std::min(1.9, Pull.E * .56) : 0 };
		bMoves = false;
		for (size_t I = 0; I < 6; ++I)
		{
			FSpring& S = Soft[I];
			for (double Left1 = std::min(Dt, .1); Left1 > 0; Left1 -= .008) { const double H = std::min(Left1, .008); S.V += ((To[I] - S.X) * 190 - S.V * 15) * H; S.X += S.V * H; }
			if (std::abs(S.X - To[I]) + std::abs(S.V) * .05 < .004) { if (S.X != To[I]) bSkinOld = true; S = { To[I], 0 }; }
			else bMoves = true;
		}
		if (bMoves) bSkinOld = true;
		const bool bRest = bPull || InFrame(); // au repos, elle ne cache pas l'arme
		const double Tx = bRest ? Clip(Cx * .42 + 2.3, -.8, 4.6) : Clip(Cx, -9., 9.), Ty = bRest ? -5 + Clip(Cy * .1, -.3, .4) : Clip(Cy, -5.4, 5.), Kh = 1 - std::exp(-Dt * 26);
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
		const FTint Sand = Hex(0xE2A55E), Dune = Hex(0xC98A4B), Cloth = Hex(0xEFE0BD), Thread = Hex(0xC2543A), Page = Hex(0xFBF1D8);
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
		// la feuille où l'on étire
		const FPoints Sheet = Plate(0, HandY + 2.3, 6.9, 8.35, .5);
		B.Fan(Sheet, Page);
		B.Stitch(Sheet, Hex(0xCBB27C));
		if (bFirst) return;
		// la main nue, le carnet
		if (std::any_of(Objects.begin(), Objects.end(), [](const FObject& O) { return O.Act == EAct::Hand; }))
		{
			FPiece P = Hand();
			P.E = 2;
			const FFront F = Front(Melt({ P }, .1), .1);
			for (const auto* L : { &F.Ink, &F.Paint }) for (const FFront::FV& V : *L)
			{
				const double X = V.X * .5, Y = V.Y * .5 - .35, C = std::cos(-.25), S = std::sin(-.25);
				Mat.Paint.push_back({ float(HandX + X * C - Y * S), float(HandAt + X * S + Y * C), V.R, V.G, V.B });
			}
		}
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

	/** Ce que chaque geste donne, en pâle, tant que la boule est neuve. */
	void FTable::BuildGhosts()
	{
		Ghosts = FFront();
		if (!Closed.empty()) return;
		for (const auto& [F, X, Y, S, Flip] : { std::tuple<int, double, double, double, int>{ Epee, 0, 3.75, .5, 1 }, { Hache, 2.05, .75, .42, 1 }, { Hache, -2.05, .75, .42, -1 }, { Arc, 0, -1.05, .36, 1 }, { Guitare, 2.2, 3.95, .36, 1 } })
		{
			const FPull P = PullOf(F);
			FFront G = Front(Melt(Pulled(P, Grise), .1), .09);
			for (auto* L : { &G.Ink, &G.Paint }) for (size_t I = 0; I + 2 < L->size(); I += 3) for (size_t K : { 0, Flip > 0 ? 1 : 2, Flip > 0 ? 2 : 1 })
			{
				FFront::FV V = (*L)[I + K];
				const FTint C = L == &G.Ink ? Hex(0xB79A63) : Hex(0xE9D7A8);
				Ghosts.Paint.push_back({ float(X + V.X * S * Flip), float(HandY + Y + V.Y * S), C[0], C[1], C[2] });
			}
		}
	}

	void FTable::BuildHeaps()
	{
		static constexpr double Lay1[12][2] = { { 0, .42 }, { -.52, .06 }, { .5, .1 }, { -.8, -.38 }, { .8, -.36 }, { -.28, -.46 }, { .3, -.46 }, { -.22, .02 }, { .26, .0 }, { .02, -.28 }, { .02, .3 }, { .03, -.02 } };
		Heaps = FFront();
		FBrush B{ Heaps.Paint };
		const FTint Pad = Hex(0xDCC795);
		for (const FObject& O : Objects)
		{
			if (!IsShown(O)) continue;
			const int C = O.Arg;
			if (O.Act == EAct::Weapon)
			{
				B.Fan(Plate(O.X, O.Y, 1.42, 2.5, .2), Pad);
				if (Mine[size_t(C)].Ps.empty() && C != At) for (const int S : { 0, 1 }) B.Roll(O.X - (S ? .3 : 0), O.Y - (S ? 0 : .3), O.X + (S ? .3 : 0), O.Y + (S ? 0 : .3), .07, Hex(0xB79A63)); // une place de plus
			}
			if (O.Act != EAct::Clay) continue;
			B.Oval(PileX[C], PileY[C] - .08, 1.15, .95, Pad, 26);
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

	/** En bas à gauche : son coup, sur un bonhomme de paille. */
	void FTable::BuildShow()
	{
		Show = FFront();
		if (IsBare()) return;
		FBrush B{ Show.Paint };
		const double Gx = -8.3, Ground1 = -4.25;
		B.Fan(Plate(-6.45, -2.95, 5.6, 3.1, .3), Ink());
		B.Fan(Plate(-6.45, -2.95, 5.46, 2.96, .26), Hex(0xBFE3EA));
		B.Fan(Plate(-6.45, -4.05, 5.46, .76, .2), Hex(0xE2A55E));
		const int M = Arme[0].Mold;
		const bool bShot = Kind == Arc || Kind == Arbalete || Kind == Lancepierre || Kind == Baton, bAll = Kind == Guitare || Now1.Angle >= 330;
		const double Beat = std::max(1.15, Now1.Period + .35), T = std::fmod(Age, Beat) / Beat, Hit = bShot ? .62 : .34, Hits = std::max(0., T - Hit) * Beat;
		double Y1 = .5, X1 = .5;
		for (const auto& V : Skin.Paint) { Y1 = std::max(Y1, double(std::abs(V.Y))); X1 = std::max(X1, double(std::abs(V.X))); }
		const double S = std::min({ 1.75 / Y1, 1.05 / X1, .42 });
		// le bonhomme de paille
		const double Shove = T > Hit ? Clip(Now1.Push / 700, .15, 1.) * .75 * std::sin(std::min(1., Hits * 3.2) * MatPi) : 0, Lean = Shove * .5, Dx = bShot ? -4.55 : Gx + .62 + (Kind == Bouclier ? X1 * S + .95 : Y1 * S + (Kind == Poings ? .85 : Kind == Lance ? .35 : 0)), Top1 = Ground1 + 1.55;
		const auto Doll = [&](double X)
		{
			const double Hx1 = X + Shove + Lean * .6;
			for (const bool bUnder : { true, false })
			{
				const double E = bUnder ? .055 : 0;
				const FTint Straw = bUnder ? Ink() : Hits > 0 && Hits < .09 ? Hex(0xFFFFFF) : Hex(0xE8BE55);
				B.Roll(X, Ground1 + .1, X + Shove * .6, Ground1 + .7, .07 + E, bUnder ? Ink() : Wood());
				B.Roll(X + Shove * .5 - .4, Ground1 + 1.02, X + Shove * .5 + .4, Ground1 + 1.02, .08 + E, Straw);
				B.Oval(X + Shove * .5, Ground1 + .85, .27 + E, .42 + E, Straw);
				B.Disc(Hx1, Top1, .25 + E, Straw);
			}
			B.Disc(Hx1 - .1, Top1 + .03, .035, Ink(), 8); B.Disc(Hx1 + .08, Top1 + .03, .035, Ink(), 8);
			if (Hits > 0 && Now1.Stun > .25) for (int I = 0; I < 3; ++I) { const double A = Age * 5 + I * 2.1; B.Disc(Hx1 + std::cos(A) * .36, Top1 + .36 + std::sin(A) * .1, .075, Ink(), 8); B.Disc(Hx1 + std::cos(A) * .36, Top1 + .36 + std::sin(A) * .1, .045, Hex(0xFFD84A), 8); }
			if (Hits > 0 && Hits < .7 && (MainColor() != Grise || M == Cactus)) for (int I = 0; I < 5; ++I) { const double A = I * 1.26 + .4, R = .25 + Hits * 1.1; B.Ball(Hx1 + std::cos(A) * R, Ground1 + .95 + std::sin(A) * R - Hits * Hits, .1 * (1 - Hits), M == Cactus ? Hex(0x4FA04A) : ClayColor(MainColor()), .03); }
			if (M == Fer && Hits > 0 && Hits < .8 && int(Age / Beat) % 5 == 0) B.Ball(X + .2 + Hits, Ground1 + 1.5 + 2.2 * Hits - 4.2 * Hits * Hits, .13, Hex(0xF0BD2E), .04);
		};
		// lui, tout petit
		const FTint Coat = Class == "guerrier" ? Hex(0xB3402E) : Class == "mage" ? Hex(0x4B63C9) : Class == "archer" ? Hex(0x4F8A3C) : Class == "clerc" ? Hex(0xE9E2CF) : Hex(0x5C4636);
		const double Mid = bAll ? -6.45 : Gx;
		if (bAll) { Doll(Mid - 1.9); Doll(Mid + 1.9); } else Doll(Dx);
		B.Fan(Plate(Mid, Ground1 + .5, .62, .86, .26), Ink());
		B.Fan(Plate(Mid, Ground1 + .5, .52, .76, .22), Coat);
		B.Ball(Mid, Ground1 + 1.15, .27, HandTint(Class), .05);
		for (const double E : { .06, .19 }) B.Disc(Mid + (bAll ? E - .12 : E), Ground1 + 1.18, .035, Ink(), 8);
		// son arme
		const double Go = T < Hit ? Ease(std::max(0., T / Hit - .55) / .45) : 1 - Ease((T - Hit) / (1 - Hit) * 1.6 - .5);
		double A = 0, Hx1 = Mid + .42, Hy1 = Ground1 + .62;
		if (Now1.Angle >= 330 && Kind != Guitare) A = -2 * MatPi * Ease((T - .15) / .5);
		else if (Kind == Guitare) A = -.5 + .25 * std::sin(Age * 14) * Go;
		else if (Kind == Lance) { A = -MatPi / 2; Hx1 += -.35 + .75 * Go; }
		else if (Kind == Poings) { A = -MatPi / 2; Hx1 += .9 * Go; }
		else if (Kind == Bouclier) { A = -.12; Hx1 += .1 + .7 * Go; }
		else if (Kind == Arc) { A = 0; Hy1 += .1; Hx1 += .15; }
		else if (Kind == Arbalete && !M) A = -MatPi / 2;
		else if (Kind == Lancepierre || Kind == Baton || M == Roue) { A = -.15 - .5 * Go; Hx1 += .1; }
		else A = .28 - 1.85 * Go;
		const double C1 = std::cos(A) * S, S1 = std::sin(A) * S;
		if (!(M == Roue && T > Hit - .3 && T < .97))
			for (const FFront* F : { &Skin, &Strings }) for (const auto* L : { &F->Ink, &F->Paint }) for (const FFront::FV& V : *L) Show.Paint.push_back({ float(Hx1 + V.X * C1 - V.Y * S1), float(Hy1 + V.X * S1 + V.Y * C1), V.R, V.G, V.B });
		B.Ball(Hx1, Hy1, .11, HandTint(Class), .04);
		// ce qui part de l'arme
		if (Kind == Guitare && T > Hit) for (const double Late : { 0., .12 }) if (const double R = .5 + (Hits - Late) * 4; Hits > Late && R < 2.3) B.Ring(Mid, Ground1 + .75, std::min(R, 1.45), .05, ClayColor(MainColor()));
		if (bShot)
		{
			const double U = (T - (Hit - .3)) / .3;
			if (M == Roue) { const double K = T > Hit ? 1 - Ease((T - Hit) / (.97 - Hit)) : Ease(U), X = Mid + .7 + (Dx - Mid - .4) * K; if (T > Hit - .3 && T < .97) { B.Ring(X, Hy1 + .3, .34, .09, Ink()); B.Ring(X, Hy1 + .3, .34, .05, ClayColor(MainColor())); for (int I = 0; I < 3; ++I) { const double Q = Age * 12 + I * MatPi / 3; B.Bar(X - .3 * std::cos(Q), Hy1 + .3 - .3 * std::sin(Q), X + .3 * std::cos(Q), Hy1 + .3 + .3 * std::sin(Q), .035, Ink()); } } }
			else if (U > 0 && U < 1)
			{
				const double X = Mid + .8 + (Dx - Mid - 1) * U, Y = Hy1 + .3 + (Kind == Lancepierre ? .7 * std::sin(U * MatPi) : 0);
				if (Kind == Arc || Kind == Arbalete) { B.Bar(X - .55, Y, X, Y, .075, Ink()); B.Bar(X - .52, Y, X, Y, .035, Wood()); B.Tri(X, Y + .15, X, Y - .15, X + .28, Y, Ink()); }
				else B.Ball(X, Y, .14, ClayColor(MainColor()));
			}
		}
	}

	/** Par-dessus tout : ses mains, le fil de pâte, ce qui vole. */
	void FTable::BuildOver()
	{
		Top = FFront();
		FBrush B{ Top.Paint };
		if (IsBare() && !bPull && Closed.empty() && !bFull())
		{
			// les gestes
			const double D = .12 * std::sin(Age * 3.5);
			const FTint C = Hex(0xA5814B);
			const auto Go = [&](double X, double Y, double Ux, double Uy)
			{
				X += Ux * D; Y += Uy * D + HandY;
				B.Roll(X, Y, X + Ux * .5, Y + Uy * .5, .05, C, 8);
				for (const int S : { -1, 1 }) B.Roll(X + Ux * .5, Y + Uy * .5, X + Ux * .3 - Uy * S * .18, Y + Uy * .3 + Ux * S * .18, .05, C, 8);
			};
			Go(0, Pull.bHand ? 1.7 : 2.35, 0, 1);
			if (!Pull.bHand)
			{
				Go(.95, 1.3, 1, 0); Go(-.95, 1.3, -1, 0); Go(-.6, -.35, 0, -1);
				FPoints Q; // autour
				for (int I = 0; I <= 14; ++I) { const double A = .2 + I * .36 + Age * .8; Q.push_back({ 2.2 + .98 * std::cos(A), HandY + 4.75 + .98 * std::sin(A) }); }
				B.Way(Q, .05, C, 6);
				const double A = .2 + 14 * .36 + Age * .8;
				for (const double R : { .8, 1.2 }) B.Roll(Q.back()[0], Q.back()[1], 2.2 + R * std::cos(A - .28), HandY + 4.75 + R * std::sin(A - .28), .05, C, 6);
			}
		}
		for (const FFly& F : Flies)
		{
			if (F.T < 0) continue;
			const double K = Ease(F.T);
			B.Ball(F.X + (F.Tx - F.X) * K, F.Y + (F.Ty - F.Y) * K + .9 * std::sin(K * MatPi), .23, ClayColor(F.C));
		}
		const FTint Skin1 = HandTint(Class), Rgb = ClayColor(Color);
		B.Ball(-3.1 + (bPull ? .5 : 0), -5.6 + (bPull ? .12 * std::sin(Age * 3.2) : 0), .33, Skin1, .06);
		if (bPull)
		{
			for (int I = 0; I < 9; ++I) // un filet de petites boules relie sa main à la pâte
			{
				const double U = std::fmod(I / 9. + Age * 1.2, 1.), A = U * 7 + Age * 5, W = .13 * std::sin(U * MatPi);
				B.Ball(Hx + (Cx - Hx) * U + std::cos(A) * W, Hy + (Cy - Hy) * U + std::sin(A) * W, .03 + .075 * std::sin(U * MatPi), Rgb, .035);
			}
			B.Ring(Cx, Cy, .24, .075, Ink(), 20); B.Ring(Cx, Cy, .24, .035, bDry ? Hex(0xE5412E) : Hex(0xFFFFFF), 20);
		}
		else if (bPad) { B.Ring(Cx, Cy, .24, .075, Ink(), 20); B.Ring(Cx, Cy, .24, .035, Hex(0xFFFFFF), 20); }
		B.Ball(Hx, Hy - .3 * std::sin(Tap * MatPi) - (bPull ? 0 : .3), .36, Skin1, .06);
		// les jauges
		if (!IsBare()) for (int I = 0; I < 3; ++I)
		{
			const double Y = GaugeY - I * .47, X = 6.6, L = 2.35, V = Gauge(Now1, I), W = Gauge(Before, I);
			const bool bTell = bHeld && std::abs(V - W) > .015;
			B.Roll(X, Y, X + L, Y, .16, Ink(), 14);
			B.Roll(X, Y, X + L, Y, .11, Hex(0xC9B27C), 14);
			B.Roll(X, Y, X + L * V, Y, .11, !bTell ? Hex(0xF2843C) : V > W ? Hex(0x3FA34D) : Hex(0xD5432F), 14);
			if (bTell) B.Bar(X + L * W, Y - .22, X + L * W, Y + .22, .04, Ink());
		}
	}
	/** De 0 à 1 : force, vitesse, portée. */
	double FTable::Gauge(const FStats& S, int I)
	{
		return Clip(I == 0 ? S.Damage / 62 : I == 1 ? std::pow(.32 / std::max(S.Period, .1), .8) : std::sqrt(S.Range / 2700), .04, 1.);
	}
	bool FTable::bFull() const { return At < 0 && Free() < 0; }

	/** Le geste suivant, tant que sa pâte suffit. */
	std::string FTable::Next() const
	{
		if (bPull || !IsPulled(Arme) || !Closed.empty()) return "";
		const bool bOdd = std::fmod(Age, 7) > 3.5;
		FPull P = Pull;
		const char* S = "";
		switch (Kind)
		{
		case Epee: P.U = 3.3; S = "Continue vers le haut : une lance"; break;
		case Hache: P.A = std::max(P.A, .6); P.B = std::max(P.B, .6); S = "Tire aussi l'autre côté : un marteau"; break;
		case Marteau: P.D = 1; S = bOdd ? "Tire un côté en montant : un lance-pierre" : "Tire un côté en descendant : une pioche"; break;
		case Arc: P.A = .6; S = "Tire aussi un côté : une arbalète"; break;
		case Lance: P.R = 3; S = "Tourne autour : un bâton"; break;
		case Guitare: P.R = 2; S = "Fais encore un tour : un bouclier"; break;
		default: return "";
		}
		return PullCost(P) <= Room(Color) + .05 ? S : "";
	}

	void FTable::Layout(double InWide, bool bInPad)
	{
		Wide = InWide;
		bPad = bInPad;
		Scale = std::min(74., Wide / 21.4);
		if (bSkinOld)
		{
			// étirée : elle suit ses ressorts ; les autres sont comme elles sont
			const bool bSoft = Kind == Rien || IsPulled(Arme);
			FPieces Look = Arme;
			if (bSoft)
			{
				FPull P = Pull;
				P.U = Soft[0].X; P.A = Soft[1].X; P.B = Soft[2].X; P.D = Soft[3].X; P.E = Soft[4].X;
				Look = Pulled(P, Color, Kind);
				if (Kind == Rien && Pull.bHand) { Look = { Hand() }; Look[0].E = 1.7 + .3 * std::max(P.U, 0.); Look[0].Y = .5; }
			}
			const bool bNone = Kind == Rien && (!Closed.empty() || Room(Color) < 2 || bFull());
			Skin = bNone ? FFront() : Front(Melt(Look, Fuse < 1 || bMoves ? Rough : Fine, Fuse), .062);
			Strings = FFront();
			if (Kind != Rien)
			{
				FBrush B{ Strings.Paint };
				const FPieces Held = Grip(Look, Kind);
				const bool bTurned = Held[1 % Held.size()].R != Look[1 % Look.size()].R;
				for (const bool bUnder : { true, false }) for (FCord C : Cords(Kind, Held))
				{
					if (bTurned) for (auto* E : { &C.A, &C.B }) { (*E)[0] = 2 * Look[0].X - (*E)[0]; (*E)[1] = 2 * Look[0].Y - (*E)[1]; } // dessinée tête en bas : les cordes aussi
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
			ShelfAt[I] = { SlotX(int(I)), SlotY(int(I)) - (Y0 + Y1) / 2 * S, S };
		}
		BuildShow();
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
		for (const FObject& O : Objects) if (O.Act == EAct::Clay && IsShown(O) && Total[size_t(O.Arg)] >= 0) Text(std::to_string(Left(O.Arg)), Sx(O.X + .98), Sy(O.Y - .86), 44, Cream, .5);
		Mesh(Show, 0, 0, 1);
		if (IsBare() && !bPull && !Pull.bHand && Room(Color) >= 2 && !bFull())
		{
			Mesh(Ghosts, 0, 0, 1);
			if (!Ghosts.Paint.empty()) for (const auto& [S, X, Y] : { std::tuple<const char*, double, double>{ "Épée", -1.05, 4.7 }, { "Hache", 2.45, .35 }, { "Hache", -2.45, .35 }, { "Arc", 1., -1.1 }, { "Guitare", 2.25, 3.4 } }) Text(S, Sx(X), Sy(HandY + Y), 27, Cream, .5);
		}
		const double Lift = Soft[5].X, Big = 1 + .07 * Pop + (IsBare() && !bPull ? .025 * std::sin(Age * 3) : 0);
		Mesh(Skin, 0, HandY + Lift, Big);
		Mesh(Strings, 0, HandY + Lift, Big);
		Box("dos_" + Class, Ox - 121 + (bPull ? Cx : Hx) * 2.2, 852 + 3 * std::sin(Age * 2), 242, 300);

		// ce qu'il vise
		const int Seen = bPull ? -1 : Over();
		if (Seen >= 0)
		{
			const FObject& O = Objects[size_t(Seen)];
			FBrush B{ Top.Paint };
			const std::vector<FFront::FV> Hands = std::move(Top.Paint);
			Top.Paint.clear();
			const FPoints Edge = O.Act == EAct::Weapon ? Plate(O.X, O.Y, 1.5, 2.58, .22) : Plate(O.X, O.Y, O.Rx * 2.05, O.Ry * 2.05, std::min(O.Rx, O.Ry));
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
		if (!IsBare()) for (int I = 0; I < 3; ++I) Text(I == 0 ? "Force" : I == 1 ? "Vitesse" : "Portée", Sx(6.3), Sy(GaugeY - I * .47), 28, Cream, 1);

		// son nom, et ce qu'elle fait
		const bool bBare = IsBare(), bWarn = NoteLeft > 0;
		std::string Sub = Note;
		if (NoteLeft <= 0) Sub = !bBare ? Says(Kind, Arme)
			: !Closed.empty() ? "" : bFull() ? "Six armes, ton tapis est plein." : Room(Color) < 2 ? "Plus de pâte. Les ennemis en laissent tomber." : "";
		if (!bBare) Text(NiceName(Kind, Arme), Ox, 46, 58, Cream, .5, 700);
		else if (Sub.empty() && Closed.empty()) Text(Pull.bHand ? "Attrape ta main et tire" : "Attrape la pâte et tire", Ox, 58, 50, Cream, .5, 700);
		if (!Sub.empty())
		{
			// ce qui prévient se lit sur une plaque foncée
			const double Y = !bBare ? (bWarn ? 104 : 97) : 72, H = !bBare ? 31 : 38, W = Letters(Sub) * H * .5 + 60;
			if (bWarn) Box("plaque", Ox - W / 2, Y - H * .5 - 9, W, H + 18);
			Text(Sub, Ox, Y, H, Cream, .5, bWarn ? W - 40 : Wide - 80);
		}
		if (const std::string S = Next(); !S.empty()) Text(S, Ox, Sy(HandY - 1.5), 27, Cream, .5, 6.4 * Scale);

		// en bas : seulement ce qui sert maintenant
		struct FHint { const char* K; const char* S; };
		std::vector<FHint> Hints;
		if (!Closed.empty()) { if (!bFirst) Hints.push_back({ bPad ? "Start" : "J", "Carnet" }); }
		else
		{
			int Colors = 0;
			for (int C = 0; C < NumClay; ++C) Colors += !bFirst && Room(C) >= (bBare ? 2 : Cost(Arme));
			if (bPad && (Seen >= 0 || (!IsReal(Arme) && !IsMolded(Arme)))) Hints.push_back({ "A", Seen >= 0 ? "Prendre" : "Étirer" });
			if (bPad && Colors > 1 && !IsReal(Arme)) { Hints.push_back({ "LB", "" }); Hints.push_back({ "RB", "Couleur" }); }
			if (!bBare) Hints.push_back({ bPad ? "X" : "Suppr", IsReal(Arme) ? "Remettre à sa place" : "Refondre" });
			if (!Undos.empty()) Hints.push_back({ bPad ? "B" : "Z", "Annuler" });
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
			const bool bTake = Closed.empty() && !bBare;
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
